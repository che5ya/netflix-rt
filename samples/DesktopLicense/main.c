#define UNICODE
#define _UNICODE
#define WINVER 0x0603
#define _WIN32_WINNT 0x0603
#define COBJMACROS
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#include <wincrypt.h>
#include <winhttp.h>
#include <mfapi.h>
#include <mferror.h>
#include <mfmediaengine.h>
#include "eme81.h"
#include "message.h"

#if !defined(__arm__) || defined(__aarch64__) || WINAPI_FAMILY != WINAPI_FAMILY_DESKTOP_APP
#error Windows ARM32 desktop required
#endif
_Static_assert(sizeof(void *) == 4, "ARM32 pointers required");

enum { FIXTURE_BYTES = 5522519, MAX_MESSAGE = 262144, MAX_INIT_DATA = 65536,
       MAX_RESPONSE = 524288, WAIT_MS = 30000 };
static const BYTE fixture_sha256[] = {
    0x7a, 0x7a, 0x9b, 0x73, 0x84, 0xcd, 0x71, 0x07, 0xcc, 0xac, 0x2d, 0xf6, 0x2c, 0x0c, 0x99, 0xbd,
    0x3d, 0xcf, 0x3a, 0xfd, 0x73, 0xba, 0xf2, 0xf8, 0xaf, 0xc5, 0xbf, 0x99, 0x61, 0x0c, 0xf6, 0x9d
};
static const WCHAR title[] = L"NetflixRT · PlayReady 라이선스 (Resolved Source)";
static const WCHAR source_id[] = L"netflixrt-test://local/superspeedway.ismv";
static const WCHAR license_host[] = L"test.playready.microsoft.com";
static const WCHAR license_path[] = L"/service/rightsmanager.asmx?cfg=(persist:false,sl:150)";
static const WCHAR store_suffix[] = L"\\NetflixRT-PlayReady-Test";
static WCHAR report[1536], path[MAX_PATH], store_path[MAX_PATH];
static unsigned report_length;
static OPENFILENAMEW picker;
static HANDLE heap;

typedef HRESULT (WINAPI *StartupFn)(ULONG, DWORD);
typedef HRESULT (WINAPI *ShutdownFn)(void);
typedef HRESULT (WINAPI *CreateAttributesFn)(IMFAttributes **, UINT32);
typedef HRESULT (WINAPI *CreateFileStreamFn)(MF_FILE_ACCESSMODE, MF_FILE_OPENMODE, MF_FILE_FLAGS, LPCWSTR,
                                             IMFByteStream **);
typedef HRESULT (WINAPI *CreateResolverFn)(IMFSourceResolver **);
typedef HRESULT (WINAPI *RequireProtectedFn)(IMFPresentationDescriptor *);
typedef HRESULT (WINAPI *CreateAsyncResultFn)(IUnknown *, IMFAsyncCallback *, IUnknown *, IMFAsyncResult **);
typedef HRESULT (WINAPI *InvokeCallbackFn)(IMFAsyncResult *);

typedef struct {
    BYTE *message;
    BYTE *init_data;
    DWORD bytes, system_code;
    DWORD init_bytes, engine_code, engine_hresult;
    USHORT key_code;
    HRESULT failure;
    BOOL added, key_error, engine_error, enable_requested;
} NotifyResult;

typedef enum { WAIT_METADATA, WAIT_NEED_KEY, WAIT_KEY_EVENT } WaitKind;

static CRITICAL_SECTION notify_lock;
static HANDLE notify_event;
static NotifyResult pending;
static LONG callback_refs = 1;
static BOOL accepting_events;
static BOOL accepting_init_data;
static BOOL loaded_metadata;
static WNDCLASSEXW window_class;
static IMFMediaSource *resolved_source;
static CreateAsyncResultFn create_async_result;
static InvokeCallbackFn invoke_callback;
static BOOL source_handed_off;

static void Append(const WCHAR *text)
{
    while (*text && report_length + 1 < ARRAYSIZE(report)) report[report_length++] = *text++;
    report[report_length] = L'\0';
}

static BOOL Record(const WCHAR *stage, HRESULT hr)
{
    static const WCHAR digits[] = L"0123456789ABCDEF";
    WCHAR code[9];
    for (unsigned i = 0; i < 8; ++i) code[i] = digits[((DWORD)hr >> (28 - i * 4)) & 15];
    code[8] = L'\0';
    Append(stage);
    Append(L" 0x");
    Append(code);
    Append(L"\r\n");
    return SUCCEEDED(hr);
}

static BOOL Require(const WCHAR *stage, HRESULT hr)
{
    return SUCCEEDED(hr) || Record(stage, hr);
}

static HRESULT LastErrorCode(void)
{
    DWORD error = GetLastError();
    return error ? HRESULT_FROM_WIN32(error) : E_FAIL;
}

static void ClearBytes(void *buffer, DWORD bytes)
{
    if (!buffer) return;
    SecureZeroMemory(buffer, bytes);
    HeapFree(heap, 0, buffer);
}

static HRESULT VerifyFixture(IMFByteStream *stream)
{
    QWORD bytes = 0;
    HRESULT hr = IMFByteStream_GetLength(stream, &bytes);
    if (FAILED(hr)) return hr;
    if (bytes != FIXTURE_BYTES) return E_INVALIDARG;
    BYTE *data = HeapAlloc(heap, 0, FIXTURE_BYTES);
    if (!data) return E_OUTOFMEMORY;
    for (ULONG offset = 0; offset < FIXTURE_BYTES;) {
        ULONG remaining = FIXTURE_BYTES - offset, read = 0;
        hr = IMFByteStream_Read(stream, data + offset, remaining, &read);
        if (FAILED(hr)) goto done;
        if (!read || read > remaining) { hr = E_INVALIDARG; goto done; }
        offset += read;
    }
    BYTE actual[sizeof(fixture_sha256)];
    DWORD actual_bytes = sizeof(actual);
    if (!CryptHashCertificate2(L"SHA256", 0, NULL, data, FIXTURE_BYTES, actual, &actual_bytes)) {
        hr = LastErrorCode();
        goto done;
    }
    hr = E_INVALIDARG;
    if (actual_bytes != sizeof(fixture_sha256)) goto done;
    for (unsigned i = 0; i < sizeof(fixture_sha256); ++i) if (actual[i] != fixture_sha256[i]) goto done;
    hr = IMFByteStream_SetCurrentPosition(stream, 0);

done:
    HeapFree(heap, 0, data);
    return hr;
}

static ULONG STDMETHODCALLTYPE AddRef(IMFMediaKeySessionNotify *self)
{
    (void)self;
    return (ULONG)InterlockedIncrement(&callback_refs);
}

static ULONG STDMETHODCALLTYPE Release(IMFMediaKeySessionNotify *self)
{
    (void)self;
    return (ULONG)InterlockedDecrement(&callback_refs);
}

static HRESULT STDMETHODCALLTYPE QueryInterface(IMFMediaKeySessionNotify *self, REFIID iid, void **object)
{
    if (!object) return E_POINTER;
    *object = NULL;
    if (!InlineIsEqualGUID(iid, &IID_IUnknown) && !InlineIsEqualGUID(iid, &IID_IMFMediaKeySessionNotify))
        return E_NOINTERFACE;
    *object = self;
    AddRef(self);
    return S_OK;
}

static void STDMETHODCALLTYPE KeyMessage(IMFMediaKeySessionNotify *self, BSTR destination, const BYTE *message, DWORD bytes)
{
    (void)self;
    (void)destination; /* This test always uses Microsoft's documented server for the verified fixture. */
    EnterCriticalSection(&notify_lock);
    if (accepting_events) {
        if (!message || !bytes || bytes > MAX_MESSAGE || pending.message) pending.failure = E_INVALIDARG;
        else {
            pending.message = HeapAlloc(heap, 0, bytes);
            if (!pending.message) pending.failure = E_OUTOFMEMORY;
            else {
                for (DWORD i = 0; i < bytes; ++i) pending.message[i] = message[i];
                pending.bytes = bytes;
            }
        }
        SetEvent(notify_event);
    }
    LeaveCriticalSection(&notify_lock);
}

static void STDMETHODCALLTYPE KeyAdded(IMFMediaKeySessionNotify *self)
{
    (void)self;
    EnterCriticalSection(&notify_lock);
    if (accepting_events) { pending.added = TRUE; SetEvent(notify_event); }
    LeaveCriticalSection(&notify_lock);
}

static void STDMETHODCALLTYPE KeyError(IMFMediaKeySessionNotify *self, USHORT code, DWORD system_code)
{
    (void)self;
    EnterCriticalSection(&notify_lock);
    if (accepting_events) {
        pending.key_error = TRUE;
        pending.key_code = code;
        pending.system_code = system_code;
        SetEvent(notify_event);
    }
    LeaveCriticalSection(&notify_lock);
}

static IMFMediaKeySessionNotifyVtbl notify_vtable = { QueryInterface, AddRef, Release, KeyMessage, KeyAdded, KeyError };
static IMFMediaKeySessionNotify notify = { &notify_vtable };

static HRESULT QueryCallback(void *self, REFIID iid, REFIID callback_iid, void **object)
{
    if (!object) return E_POINTER;
    *object = NULL;
    if (!InlineIsEqualGUID(iid, &IID_IUnknown) && !InlineIsEqualGUID(iid, callback_iid)) return E_NOINTERFACE;
    *object = self;
    InterlockedIncrement(&callback_refs);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE NeedKeyQuery(NeedKeyNotify *self, REFIID iid, void **object)
{
    return QueryCallback(self, iid, &need_key_notify_id, object);
}

static ULONG STDMETHODCALLTYPE NeedKeyAddRef(NeedKeyNotify *self)
{
    (void)self;
    return (ULONG)InterlockedIncrement(&callback_refs);
}

static ULONG STDMETHODCALLTYPE NeedKeyRelease(NeedKeyNotify *self)
{
    (void)self;
    return (ULONG)InterlockedDecrement(&callback_refs);
}

static void STDMETHODCALLTYPE NeedKey(NeedKeyNotify *self, const BYTE *data, DWORD bytes)
{
    (void)self;
    EnterCriticalSection(&notify_lock);
    if (accepting_events && accepting_init_data) {
        accepting_init_data = FALSE;
        if (!data || !bytes || bytes > MAX_INIT_DATA) pending.failure = E_INVALIDARG;
        else {
            pending.init_data = HeapAlloc(heap, 0, bytes);
            if (!pending.init_data) pending.failure = E_OUTOFMEMORY;
            else {
                for (DWORD i = 0; i < bytes; ++i) pending.init_data[i] = data[i];
                pending.init_bytes = bytes;
            }
        }
        SetEvent(notify_event);
    }
    LeaveCriticalSection(&notify_lock);
}

static const NeedKeyNotifyVtbl need_key_vtable = { NeedKeyQuery, NeedKeyAddRef, NeedKeyRelease, NeedKey };
static NeedKeyNotify need_key_notify = { &need_key_vtable };

static HRESULT STDMETHODCALLTYPE EngineQuery(IMFMediaEngineNotify *self, REFIID iid, void **object)
{
    return QueryCallback(self, iid, &IID_IMFMediaEngineNotify, object);
}

static ULONG STDMETHODCALLTYPE EngineAddRef(IMFMediaEngineNotify *self)
{
    (void)self;
    return (ULONG)InterlockedIncrement(&callback_refs);
}

static ULONG STDMETHODCALLTYPE EngineRelease(IMFMediaEngineNotify *self)
{
    (void)self;
    return (ULONG)InterlockedDecrement(&callback_refs);
}

static HRESULT STDMETHODCALLTYPE EngineEvent(IMFMediaEngineNotify *self, DWORD event, DWORD_PTR param1, DWORD param2)
{
    (void)self;
    if (event != MF_MEDIA_ENGINE_EVENT_ERROR && event != MF_MEDIA_ENGINE_EVENT_LOADEDMETADATA) return S_OK;
    EnterCriticalSection(&notify_lock);
    if (accepting_events) {
        if (event == MF_MEDIA_ENGINE_EVENT_LOADEDMETADATA) loaded_metadata = TRUE;
        else {
            pending.engine_error = TRUE;
            pending.engine_code = (DWORD)param1;
            pending.engine_hresult = param2;
        }
        SetEvent(notify_event);
    }
    LeaveCriticalSection(&notify_lock);
    return S_OK;
}

static IMFMediaEngineNotifyVtbl engine_vtable = { EngineQuery, EngineAddRef, EngineRelease, EngineEvent };
static IMFMediaEngineNotify engine_notify = { &engine_vtable };

static HRESULT STDMETHODCALLTYPE ManagerQuery(ProtectionManager *self, REFIID iid, void **object)
{
    return QueryCallback(self, iid, &protection_manager_id, object);
}

static ULONG STDMETHODCALLTYPE ManagerAddRef(ProtectionManager *self)
{
    (void)self;
    return (ULONG)InterlockedIncrement(&callback_refs);
}

static ULONG STDMETHODCALLTYPE ManagerRelease(ProtectionManager *self)
{
    (void)self;
    return (ULONG)InterlockedDecrement(&callback_refs);
}

static HRESULT STDMETHODCALLTYPE BeginEnable(ProtectionManager *self, IMFActivate *enabler, IMFTopology *topology,
                                              IMFAsyncCallback *callback, IUnknown *state)
{
    (void)self;
    (void)enabler;
    (void)topology;
    (void)callback;
    (void)state;
    /* This diagnostic exchanges licenses through EME. Surface any legacy request
       without completing it or following URLs supplied by the media source. */
    EnterCriticalSection(&notify_lock);
    if (accepting_events) { pending.enable_requested = TRUE; SetEvent(notify_event); }
    LeaveCriticalSection(&notify_lock);
    return E_NOTIMPL;
}

static HRESULT STDMETHODCALLTYPE EndEnable(ProtectionManager *self, IMFAsyncResult *result)
{
    (void)self;
    return result ? IMFAsyncResult_GetStatus(result) : E_POINTER;
}

static const ProtectionManagerVtbl manager_vtable = { ManagerQuery, ManagerAddRef, ManagerRelease,
                                                       BeginEnable, EndEnable };
static ProtectionManager protection_manager = { &manager_vtable };

static HRESULT STDMETHODCALLTYPE SourceQuery(IMFMediaEngineExtension *self, REFIID iid, void **object)
{
    return QueryCallback(self, iid, &IID_IMFMediaEngineExtension, object);
}

static ULONG STDMETHODCALLTYPE SourceAddRef(IMFMediaEngineExtension *self)
{
    (void)self;
    return (ULONG)InterlockedIncrement(&callback_refs);
}

static ULONG STDMETHODCALLTYPE SourceRelease(IMFMediaEngineExtension *self)
{
    (void)self;
    return (ULONG)InterlockedDecrement(&callback_refs);
}

static HRESULT STDMETHODCALLTYPE SourceCanPlay(IMFMediaEngineExtension *self, BOOL audio_only, BSTR type,
                                               MF_MEDIA_ENGINE_CANPLAY *answer)
{
    (void)self;
    (void)audio_only;
    (void)type;
    if (!answer) return E_POINTER;
    /* The extension handles one already-resolved source and advertises no MIME types. */
    *answer = MF_MEDIA_ENGINE_CANPLAY_NOT_SUPPORTED;
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE SourceBegin(IMFMediaEngineExtension *self, BSTR url, IMFByteStream *stream,
                                             MF_OBJECT_TYPE type, IUnknown **cancel, IMFAsyncCallback *callback,
                                             IUnknown *state)
{
    (void)self;
    (void)stream;
    if (cancel) *cancel = NULL;
    if (type != MF_OBJECT_MEDIASOURCE || !url || lstrcmpW(url, source_id)) return MF_E_UNSUPPORTED_SCHEME;
    if (!callback) return E_POINTER;

    EnterCriticalSection(&notify_lock);
    IMFMediaSource *source = accepting_events ? resolved_source : NULL;
    if (source) IMFMediaSource_AddRef(source);
    LeaveCriticalSection(&notify_lock);
    if (!source) return MF_E_SHUTDOWN;

    IMFAsyncResult *result = NULL;
    HRESULT hr = create_async_result((IUnknown *)source, callback, state, &result);
    if (SUCCEEDED(hr)) {
        hr = IMFAsyncResult_SetStatus(result, S_OK);
        if (SUCCEEDED(hr)) hr = invoke_callback(result);
        IMFAsyncResult_Release(result);
    }
    IMFMediaSource_Release(source);
    return hr;
}

static HRESULT STDMETHODCALLTYPE SourceCancel(IMFMediaEngineExtension *self, IUnknown *cancel)
{
    (void)self;
    (void)cancel;
    return E_NOTIMPL;
}

static HRESULT STDMETHODCALLTYPE SourceEnd(IMFMediaEngineExtension *self, IMFAsyncResult *result, IUnknown **object)
{
    (void)self;
    if (!result || !object) return E_POINTER;
    *object = NULL;
    HRESULT hr = IMFAsyncResult_GetStatus(result);
    if (FAILED(hr)) return hr;
    hr = IMFAsyncResult_GetObject(result, object);
    if (FAILED(hr)) return hr;
    if (!*object) return E_UNEXPECTED;
    EnterCriticalSection(&notify_lock);
    BOOL active = accepting_events;
    if (active) source_handed_off = TRUE;
    LeaveCriticalSection(&notify_lock);
    if (!active) {
        IUnknown_Release(*object);
        *object = NULL;
        return MF_E_SHUTDOWN;
    }
    return S_OK;
}

static IMFMediaEngineExtensionVtbl source_vtable = { SourceQuery, SourceAddRef, SourceRelease, SourceCanPlay,
                                                      SourceBegin, SourceCancel, SourceEnd };
static IMFMediaEngineExtension source_extension = { &source_vtable };

static BOOL WaitForCdm(const WCHAR *stage, WaitKind kind, NotifyResult *result)
{
    DWORD started = GetTickCount();
    for (;;) {
        EnterCriticalSection(&notify_lock);
        BOOL failed = pending.key_error || pending.engine_error || pending.enable_requested || FAILED(pending.failure);
        BOOL ready = kind == WAIT_METADATA ? loaded_metadata :
                     kind == WAIT_NEED_KEY ? pending.init_data != NULL : pending.message != NULL || pending.added;
        if (failed || ready) {
            /* NeedKey can precede metadata. Keep its buffer for the next wait. */
            if (ready && !failed && kind == WAIT_METADATA) {
                LeaveCriticalSection(&notify_lock);
                return Record(stage, S_OK);
            }
            *result = pending;
            SecureZeroMemory(&pending, sizeof(pending));
            LeaveCriticalSection(&notify_lock);
            break;
        }
        LeaveCriticalSection(&notify_lock);

        DWORD elapsed = GetTickCount() - started;
        if (elapsed >= WAIT_MS) return Record(stage, HRESULT_FROM_WIN32(ERROR_TIMEOUT));
        /* Keep the STA and playback window responsive while waiting for callbacks. */
        DWORD wait = MsgWaitForMultipleObjectsEx(1, &notify_event, WAIT_MS - elapsed, QS_ALLINPUT,
                                                MWMO_INPUTAVAILABLE);
        switch (wait) {
        case WAIT_OBJECT_0:
            break;
        case WAIT_OBJECT_0 + 1: {
            MSG message;
            if (PeekMessageW(&message, NULL, 0, 0, PM_REMOVE)) {
                if (message.message == WM_QUIT) return Record(stage, HRESULT_FROM_WIN32(ERROR_CANCELLED));
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }
            break;
        }
        case WAIT_TIMEOUT:
            return Record(stage, HRESULT_FROM_WIN32(ERROR_TIMEOUT));
        case WAIT_FAILED:
            return Record(L"WIN32_NOTIFY_WAIT", LastErrorCode());
        default:
            return Record(L"WIN32_NOTIFY_WAIT", E_UNEXPECTED);
        }
    }
    if (result->enable_requested) return Record(L"PMP_ENABLE_CALLBACK", E_NOTIMPL);
    if (result->key_error) {
        Record(L"CDM_KEY_ERROR", (HRESULT)result->key_code);
        Record(L"CDM_SYSTEM_CODE", (HRESULT)result->system_code);
        return FALSE;
    }
    if (result->engine_error) {
        Record(L"MEDIA_ENGINE_ERROR", (HRESULT)result->engine_code);
        Record(L"MEDIA_ENGINE_HRESULT", (HRESULT)result->engine_hresult);
        return FALSE;
    }
    return Record(stage, result->failure);
}

static HRESULT GetSoap(NotifyResult *result, BYTE **body, DWORD *length)
{
    TextView view = View(result->message, result->bytes);
    *body = result->message;
    *length = result->bytes;
    if (Find(view, 0, "<PlayReadyKeyMessage") != view.bytes) {
        uint32_t first = 0, ascii_bytes = 0;
        if (!FindWrappedChallenge(view, &first, &ascii_bytes)) return E_INVALIDARG;
        char *ascii = HeapAlloc(heap, 0, ascii_bytes);
        if (!ascii) return E_OUTOFMEMORY;
        HRESULT hr = E_INVALIDARG;
        DWORD decoded = 0;
        for (DWORD i = 0; i < ascii_bytes; ++i) ascii[i] = (char)view.data[first + i * view.stride];
        if (CryptStringToBinaryA(ascii, ascii_bytes, CRYPT_STRING_BASE64, NULL, &decoded, NULL, NULL) && decoded) {
            DWORD capacity = decoded;
            BYTE *data = HeapAlloc(heap, 0, capacity);
            if (!data) hr = E_OUTOFMEMORY;
            else if (CryptStringToBinaryA(ascii, ascii_bytes, CRYPT_STRING_BASE64, data, &decoded, NULL, NULL)) {
                *body = data;
                *length = decoded;
                hr = S_OK;
            } else ClearBytes(data, capacity);
        }
        ClearBytes(ascii, ascii_bytes);
        if (FAILED(hr)) return hr;
        view = View(*body, *length);
    }
    /* Only the documented acquisition operation is sent to the fixture's test endpoint. */
    if (!IsAcquireLicense(view))
        return HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED);
    return S_OK;
}

static HRESULT RequestLicense(const BYTE *body, DWORD bytes, BYTE **response, DWORD *response_bytes)
{
    HINTERNET connection = NULL, request = NULL;
    HRESULT hr = E_FAIL;
    HINTERNET internet = WinHttpOpen(L"NetflixRT-PublicPlayReadyTest/1", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                     WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!internet) return LastErrorCode();
    DWORD protocols = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2;
    if (!WinHttpSetTimeouts(internet, 5000, 5000, 10000, 10000) ||
        !WinHttpSetOption(internet, WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols, sizeof(protocols))) goto error;
    connection = WinHttpConnect(internet, license_host, INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!connection) goto error;
    request = WinHttpOpenRequest(connection, L"POST", license_path, NULL, WINHTTP_NO_REFERER,
                                 WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!request) goto error;
    DWORD disabled = WINHTTP_DISABLE_REDIRECTS | WINHTTP_DISABLE_COOKIES | WINHTTP_DISABLE_AUTHENTICATION;
    if (!WinHttpSetOption(request, WINHTTP_OPTION_DISABLE_FEATURE, &disabled, sizeof(disabled))) goto error;
    const WCHAR *headers = View(body, bytes).stride == 2
        ? L"Content-Type: text/xml; charset=utf-16\r\nSOAPAction: \"http://schemas.microsoft.com/DRM/2007/03/protocols/AcquireLicense\"\r\n"
        : L"Content-Type: text/xml; charset=utf-8\r\nSOAPAction: \"http://schemas.microsoft.com/DRM/2007/03/protocols/AcquireLicense\"\r\n";
    if (!WinHttpSendRequest(request, headers, (DWORD)-1, (void *)body, bytes, bytes, 0) ||
        !WinHttpReceiveResponse(request, NULL)) goto error;
    DWORD status = 0, size = sizeof(status);
    if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX)) goto error;
    Record(L"HTTP_STATUS", (HRESULT)status);
    if (status != 200) { hr = E_FAIL; goto done; }
    *response = HeapAlloc(heap, 0, MAX_RESPONSE);
    if (!*response) { hr = E_OUTOFMEMORY; goto done; }
    DWORD started = GetTickCount();
    for (;;) {
        DWORD got = 0, space = MAX_RESPONSE - *response_bytes;
        if (!space) { hr = HRESULT_FROM_WIN32(ERROR_FILE_TOO_LARGE); goto done; }
        if (GetTickCount() - started >= WAIT_MS) { hr = HRESULT_FROM_WIN32(ERROR_TIMEOUT); goto done; }
        if (!WinHttpReadData(request, *response + *response_bytes, space, &got)) goto error;
        if (!got) break;
        *response_bytes += got;
    }
    hr = *response_bytes ? S_OK : E_UNEXPECTED;
    goto done;

error:
    hr = LastErrorCode();
done:
    if (request) WinHttpCloseHandle(request);
    if (connection) WinHttpCloseHandle(connection);
    WinHttpCloseHandle(internet);
    return hr;
}

static HRESULT PrepareStore(BSTR *store)
{
    HRESULT hr = SHGetFolderPathW(NULL, CSIDL_LOCAL_APPDATA, NULL, SHGFP_TYPE_CURRENT, store_path);
    if (FAILED(hr)) return hr;
    int chars = lstrlenW(store_path);
    if (chars < 3 || (unsigned)chars + ARRAYSIZE(store_suffix) > ARRAYSIZE(store_path))
        return E_INVALIDARG;
    for (unsigned i = 0; i < ARRAYSIZE(store_suffix); ++i) store_path[chars + i] = store_suffix[i];
    if (!CreateDirectoryW(store_path, NULL) && GetLastError() != ERROR_ALREADY_EXISTS) return LastErrorCode();
    *store = SysAllocString(store_path);
    return *store ? S_OK : E_OUTOFMEMORY;
}

static void ExchangeLicense(IMFMediaKeySession *session)
{
    NotifyResult initial, completed;
    SecureZeroMemory(&initial, sizeof(initial));
    SecureZeroMemory(&completed, sizeof(completed));
    BYTE *body = NULL, *response = NULL;
    DWORD body_bytes = 0, response_bytes = 0;
    if (!WaitForCdm(L"WAIT_LICENSE_CHALLENGE", WAIT_KEY_EVENT, &initial)) goto done;
    if (initial.added && !initial.message) {
        Append(L"LICENSE_ALREADY_AVAILABLE\r\n");
        goto done;
    }
    if (!initial.message) { Record(L"CDM_MESSAGE", E_UNEXPECTED); goto done; }
    if (!Record(L"ACQUISITION_SOAP", GetSoap(&initial, &body, &body_bytes))) goto done;
    if (!Record(L"TEST_LICENSE_HTTPS", RequestLicense(body, body_bytes, &response, &response_bytes))) goto done;
    if (!Record(L"CDM_UPDATE", IMFMediaKeySession_Update(session, response, response_bytes))) goto done;
    if (!WaitForCdm(L"WAIT_KEY_ADDED", WAIT_KEY_EVENT, &completed)) goto done;
    if (completed.added && !completed.message) Append(L"LICENSE_ACCEPTED\r\n");
    else Record(L"CDM_ADDITIONAL_MESSAGE", HRESULT_FROM_WIN32(ERROR_NOT_SUPPORTED));

done:
    if (body != initial.message) ClearBytes(body, body_bytes);
    ClearBytes(initial.message, initial.bytes);
    ClearBytes(completed.message, completed.bytes);
    /* The entire allocation is erased, including any incomplete response. */
    ClearBytes(response, MAX_RESPONSE);
}

static LRESULT CALLBACK PlaybackWindowProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_CLOSE) {
        EnterCriticalSection(&notify_lock);
        if (accepting_events) {
            pending.failure = HRESULT_FROM_WIN32(ERROR_CANCELLED);
            SetEvent(notify_event);
        }
        LeaveCriticalSection(&notify_lock);
        ShowWindow(hwnd, SW_HIDE);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
}

static HWND CreatePlaybackWindow(void)
{
    window_class.cbSize = sizeof(window_class);
    window_class.hInstance = GetModuleHandleW(NULL);
    window_class.lpfnWndProc = PlaybackWindowProc;
    window_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
    window_class.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    window_class.lpszClassName = L"NetflixRT.ProtectedSample";
    if (!RegisterClassExW(&window_class)) return NULL;
    return CreateWindowExW(0, window_class.lpszClassName, L"NetflixRT · 라이선스 시험 진행 중",
                           WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                           CW_USEDEFAULT, CW_USEDEFAULT, 448, 320, NULL, NULL,
                           window_class.hInstance, NULL);
}

static BOOL ResolveFixture(HMODULE platform, HMODULE foundation, IMFMediaSource **source)
{
    WCHAR root[] = {path[0], L':', L'\\', L'\0'};
    if (path[1] != L':' || path[2] != L'\\') return Record(L"LOCAL_FIXTURE", E_INVALIDARG);
    UINT drive = GetDriveTypeW(root);
    if (drive != DRIVE_FIXED && drive != DRIVE_REMOVABLE && drive != DRIVE_CDROM)
        return Record(L"LOCAL_FIXTURE", E_INVALIDARG);

    CreateFileStreamFn create_file = (CreateFileStreamFn)GetProcAddress(platform, "MFCreateFile");
    CreateResolverFn create_resolver = (CreateResolverFn)GetProcAddress(platform, "MFCreateSourceResolver");
    RequireProtectedFn require_protected = (RequireProtectedFn)GetProcAddress(foundation, "MFRequireProtectedEnvironment");
    if (!create_file || !create_resolver || !require_protected)
        return Record(L"MEDIA_SOURCE_EXPORT", HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND));

    BOOL result = FALSE;
    IMFByteStream *stream = NULL;
    IMFAttributes *attributes = NULL;
    IMFSourceResolver *resolver = NULL;
    IMFMediaSource *candidate = NULL;
    IMFPresentationDescriptor *descriptor = NULL;
    IUnknown *object = NULL;
    MF_OBJECT_TYPE type = MF_OBJECT_INVALID;

    if (!Record(L"FILE_STREAM", create_file(MF_ACCESSMODE_READ, MF_OPENMODE_FAIL_IF_NOT_EXIST, MF_FILEFLAGS_NONE,
                                             path, &stream))) goto done;
    if (!Record(L"VERIFY_MICROSOFT_FIXTURE", VerifyFixture(stream))) goto done;
    if (!Require(L"STREAM_ATTRIBUTES", IMFByteStream_QueryInterface(stream, &IID_IMFAttributes,
                                                                 (void **)&attributes))) goto done;
    if (!Require(L"STREAM_MIME", IMFAttributes_SetString(attributes, &MF_BYTESTREAM_CONTENT_TYPE,
                                                        L"video/mp4"))) goto done;
    if (!Require(L"SOURCE_RESOLVER", create_resolver(&resolver))) goto done;
    /* Resolve the same read-only stream that was verified, using the MIME hint from DesktopPlayReady. */
    HRESULT hr = IMFSourceResolver_CreateObjectFromByteStream(resolver, stream, NULL, MF_RESOLUTION_MEDIASOURCE,
                                                              NULL, &type, &object);
    if (SUCCEEDED(hr) && (type != MF_OBJECT_MEDIASOURCE || !object)) hr = E_UNEXPECTED;
    if (!Record(L"RESOLVE_MEDIA_SOURCE", hr)) goto done;
    if (!Require(L"MEDIA_SOURCE", IUnknown_QueryInterface(object, &IID_IMFMediaSource, (void **)&candidate))) goto done;
    if (!Require(L"PRESENTATION_DESCRIPTOR", IMFMediaSource_CreatePresentationDescriptor(candidate, &descriptor)))
        goto done;
    hr = require_protected(descriptor);
    if (!Record(L"REQUIRE_PROTECTED_ENVIRONMENT", hr == S_FALSE ? E_UNEXPECTED : hr)) goto done;
    *source = candidate;
    candidate = NULL;
    result = TRUE;

done:
    if (descriptor) IMFPresentationDescriptor_Release(descriptor);
    if (candidate) {
        IMFMediaSource_Shutdown(candidate);
        IMFMediaSource_Release(candidate);
    }
    if (object) IUnknown_Release(object);
    if (resolver) IMFSourceResolver_Release(resolver);
    if (attributes) IMFAttributes_Release(attributes);
    if (stream) IMFByteStream_Release(stream);
    return result;
}

static BOOL OpenProtectedSource(HMODULE platform, IMFMediaEngineClassFactoryEx *factory, HWND playback_window,
                                IMFMediaEngine **engine)
{
    BOOL result = FALSE;
    IMFAttributes *config = NULL;
    BSTR source_name = NULL;
    CreateAttributesFn create_attributes = (CreateAttributesFn)GetProcAddress(platform, "MFCreateAttributes");
    create_async_result = (CreateAsyncResultFn)GetProcAddress(platform, "MFCreateAsyncResult");
    invoke_callback = (InvokeCallbackFn)GetProcAddress(platform, "MFInvokeCallback");
    if (!create_attributes || !create_async_result || !invoke_callback)
        return Record(L"MEDIA_ENGINE_EXPORT", HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND));

    if (!Require(L"MEDIA_ENGINE_ATTRIBUTES", create_attributes(&config, 6))) goto done;
    if (!Require(L"MEDIA_ENGINE_NOTIFY", IMFAttributes_SetUnknown(config, &MF_MEDIA_ENGINE_CALLBACK,
                                                                (IUnknown *)&engine_notify))) goto done;
    if (!Require(L"NEED_KEY_NOTIFY", IMFAttributes_SetUnknown(config, &MF_MEDIA_ENGINE_NEEDKEY_CALLBACK,
                                                            (IUnknown *)&need_key_notify))) goto done;
    if (!Require(L"ENABLE_PROTECTED_CONTENT", IMFAttributes_SetUINT32(config, &MF_MEDIA_ENGINE_CONTENT_PROTECTION_FLAGS,
                                                                    MEDIA_ENGINE_ENABLE_PROTECTED_CONTENT))) goto done;
    if (!Require(L"SET_PROTECTION_MANAGER", IMFAttributes_SetUnknown(config, &MF_MEDIA_ENGINE_CONTENT_PROTECTION_MANAGER,
                                                                    (IUnknown *)&protection_manager))) goto done;
    if (!Require(L"SET_PLAYBACK_WINDOW", IMFAttributes_SetUINT64(config, &MF_MEDIA_ENGINE_PLAYBACK_HWND,
                                                                 (UINT64)(UINT_PTR)playback_window))) goto done;
    if (!Require(L"SET_SOURCE_EXTENSION", IMFAttributes_SetUnknown(config, &MF_MEDIA_ENGINE_EXTENSION,
                                                                  (IUnknown *)&source_extension))) goto done;
    if (!Record(L"CREATE_PROTECTED_ENGINE", IMFMediaEngineClassFactoryEx_CreateInstance(
            factory, MF_MEDIA_ENGINE_FORCEMUTE, config, engine))) goto done;
    source_name = SysAllocString(source_id);
    if (!source_name) { Record(L"SOURCE_NAME", E_OUTOFMEMORY); goto done; }
    if (!Require(L"MEDIA_PRELOAD", IMFMediaEngine_SetPreload(*engine, MF_MEDIA_ENGINE_PRELOAD_AUTOMATIC))) goto done;
    result = Record(L"SET_PROTECTED_SOURCE", IMFMediaEngine_SetSource(*engine, source_name));

done:
    SysFreeString(source_name);
    if (config) IMFAttributes_Release(config);
    return result;
}

static void RunTest(void)
{
    HMODULE platform = NULL, foundation = NULL;
    ShutdownFn shutdown = NULL;
    IMFMediaEngineClassFactoryEx *factory = NULL;
    IMFMediaEngine *engine = NULL;
    MediaEngineEme *eme = NULL;
    IMFMediaKeys *keys = NULL;
    IMFMediaKeySession *session = NULL;
    BSTR store = NULL, key_system = NULL, mime_type = NULL;
    BOOL mf_started = FALSE;
    HWND playback_window = NULL;
    NotifyResult need_key;
    SecureZeroMemory(&need_key, sizeof(need_key));

    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (!Record(L"COM_INIT_STA", hr)) return;
    platform = LoadLibraryExW(L"mfplat.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!platform) { Record(L"LOAD_MFPLAT", LastErrorCode()); goto cleanup; }
    StartupFn startup = (StartupFn)GetProcAddress(platform, "MFStartup");
    shutdown = (ShutdownFn)GetProcAddress(platform, "MFShutdown");
    if (!startup || !shutdown) { Record(L"MF_EXPORT", HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND)); goto cleanup; }
    if (!Record(L"MF_STARTUP", startup(MF_VERSION, MFSTARTUP_FULL))) goto cleanup;
    mf_started = TRUE;
    foundation = LoadLibraryExW(L"mf.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!foundation) { Record(L"LOAD_MF", LastErrorCode()); goto cleanup; }
    if (!ResolveFixture(platform, foundation, &resolved_source)) goto cleanup;
    hr = CoCreateInstance(&CLSID_MFMediaEngineClassFactory, NULL, CLSCTX_INPROC_SERVER,
                          &IID_IMFMediaEngineClassFactoryEx, (void **)&factory);
    if (!Record(L"MEDIA_ENGINE_FACTORY_EX", hr)) goto cleanup;
    if (!Record(L"CDM_STORE", PrepareStore(&store))) goto cleanup;
    key_system = SysAllocString(L"com.microsoft.playready");
    mime_type = SysAllocString(L"video/mp4");
    if (!key_system || !mime_type) { Record(L"CREATE_BSTR", E_OUTOFMEMORY); goto cleanup; }
    if (!Record(L"CREATE_MEDIA_KEYS", IMFMediaEngineClassFactoryEx_CreateMediaKeys(factory, key_system, store, &keys)))
        goto cleanup;

    notify_event = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (!notify_event) { Record(L"CDM_EVENT", LastErrorCode()); goto cleanup; }
    InitializeCriticalSection(&notify_lock);
    accepting_events = TRUE;
    accepting_init_data = TRUE;
    playback_window = CreatePlaybackWindow();
    if (!Record(L"PROTECTED_PLAYBACK_WINDOW", playback_window ? S_OK : LastErrorCode())) goto cleanup;
    if (!OpenProtectedSource(platform, factory, playback_window, &engine)) goto cleanup;
    if (!WaitForCdm(L"WAIT_LOADED_METADATA", WAIT_METADATA, &need_key)) goto cleanup;
    USHORT ready = IMFMediaEngine_GetReadyState(engine);
    Record(L"MEDIA_ENGINE_READY_STATE", (HRESULT)ready);
    if (ready < MF_MEDIA_ENGINE_READY_HAVE_METADATA) {
        Record(L"SET_MEDIA_KEYS_STATE", E_UNEXPECTED);
        goto cleanup;
    }
    if (!Record(L"MEDIA_ENGINE_EME", IMFMediaEngine_QueryInterface(engine, &media_engine_eme_id,
                                                                 (void **)&eme))) goto cleanup;
    if (!Record(L"SET_MEDIA_KEYS", eme->lpVtbl->SetMediaKeys(eme, keys))) goto cleanup;
    if (!Record(L"START_PROTECTED_SOURCE", IMFMediaEngine_Play(engine))) goto cleanup;
    if (!WaitForCdm(L"WAIT_ENGINE_NEED_KEY", WAIT_NEED_KEY, &need_key)) goto cleanup;
    if (!need_key.init_data) { Record(L"ENGINE_INIT_DATA", E_UNEXPECTED); goto cleanup; }
    Record(L"ENGINE_INIT_DATA_BYTES", (HRESULT)need_key.init_bytes);
    hr = IMFMediaKeys_CreateSession(keys, mime_type, need_key.init_data, need_key.init_bytes, NULL, 0, &notify, &session);
    if (SUCCEEDED(hr) && !session) hr = E_UNEXPECTED;
    if (Record(L"CREATE_KEY_SESSION", hr)) ExchangeLicense(session);

cleanup:
    if (notify_event) {
        EnterCriticalSection(&notify_lock);
        accepting_events = FALSE;
        BOOL handed_off = source_handed_off;
        ClearBytes(pending.message, pending.bytes);
        ClearBytes(pending.init_data, pending.init_bytes);
        pending.message = NULL;
        pending.init_data = NULL;
        LeaveCriticalSection(&notify_lock);
        if (engine) Record(L"RESOLVED_SOURCE_HANDOFF", handed_off ? S_OK : S_FALSE);
    }
    if (session) {
        Record(L"KEY_SESSION_CLOSE", IMFMediaKeySession_Close(session));
        IMFMediaKeySession_Release(session);
    }
    if (eme) eme->lpVtbl->Release(eme);
    if (engine) {
        Record(L"MEDIA_ENGINE_SHUTDOWN", IMFMediaEngine_Shutdown(engine));
        IMFMediaEngine_Release(engine);
    }
    if (resolved_source) {
        hr = IMFMediaSource_Shutdown(resolved_source);
        Record(L"SOURCE_SHUTDOWN", hr == MF_E_SHUTDOWN ? S_OK : hr);
        IMFMediaSource_Release(resolved_source);
    }
    if (playback_window) DestroyWindow(playback_window);
    if (keys) {
        Record(L"MEDIA_KEYS_SHUTDOWN", IMFMediaKeys_Shutdown(keys));
        IMFMediaKeys_Release(keys);
    }
    if (notify_event) CloseHandle(notify_event);
    ClearBytes(need_key.init_data, need_key.init_bytes);
    ClearBytes(need_key.message, need_key.bytes);
    /* The callback and its lock live until process exit. */
    if (factory) IMFMediaEngineClassFactoryEx_Release(factory);
    SysFreeString(mime_type);
    SysFreeString(key_system);
    SysFreeString(store);
    if (mf_started) Record(L"MF_SHUTDOWN", shutdown());
    CoUninitialize();
    if (foundation) FreeLibrary(foundation);
    if (platform) FreeLibrary(platform);
}

static HRESULT PickSample(void)
{
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (FAILED(hr)) return hr;
    picker.lStructSize = sizeof(picker);
    picker.lpstrTitle = L"Microsoft SuperSpeedway_720_230.ismv 선택";
    picker.lpstrFilter = L"공식 보호 시험 파일 (*.ismv)\0*.ismv\0";
    picker.lpstrFile = path;
    picker.nMaxFile = ARRAYSIZE(path);
    picker.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&picker)) {
        DWORD error = CommDlgExtendedError();
        hr = error ? HRESULT_FROM_WIN32(error) : S_FALSE;
    } else hr = S_OK;
    CoUninitialize();
    return hr;
}

void WINAPI LicenseEntry(void)
{
    heap = GetProcessHeap();
    HRESULT hr = PickSample();
    if (hr == S_FALSE) ExitProcess(0);
    if (Record(L"PICK_FIXTURE", hr)) {
        int answer = MessageBoxW(NULL, L"공식 샘플을 확인한 뒤 Microsoft 테스트 서버에 라이선스를 요청합니다.\r\n"
            L"응답이 올 때까지 잠시 기다려 주세요. 검사를 시작할까요?", title, MB_YESNO | MB_ICONQUESTION);
        if (answer != IDYES) ExitProcess(0);
        RunTest();
    }
    Append(L"\r\nCtrl+C로 진단 결과를 복사할 수 있습니다.");
    MessageBoxW(NULL, report, title, MB_OK | MB_ICONINFORMATION);
    ExitProcess(0);
}
