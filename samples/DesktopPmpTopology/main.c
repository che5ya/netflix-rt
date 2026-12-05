#define UNICODE
#define _UNICODE
#define WINVER 0x0603
#define _WIN32_WINNT 0x0603
#define COBJMACROS
#include <windows.h>
#include <commdlg.h>
#include <wincrypt.h>
#include <winhttp.h>
#include <mfapi.h>
#include <mferror.h>
#include <mfidl.h>
#include "../shared/content_protection.h"

#if !defined(__arm__) || defined(__aarch64__) || WINAPI_FAMILY != WINAPI_FAMILY_DESKTOP_APP
#error Windows ARM32 desktop required
#endif
_Static_assert(sizeof(void *) == 4, "ARM32 pointers required");

typedef HRESULT (WINAPI *StartupFn)(ULONG, DWORD);
typedef HRESULT (WINAPI *ShutdownFn)(void);
typedef HRESULT (WINAPI *CreateAttributesFn)(IMFAttributes **, UINT32);
typedef HRESULT (WINAPI *CreatePmpFn)(DWORD, IMFAttributes *, IMFMediaSession **, IMFActivate **);
typedef HRESULT (WINAPI *CreateTopologyFn)(IMFTopology **);
typedef HRESULT (WINAPI *CreateNodeFn)(MF_TOPOLOGY_TYPE, IMFTopologyNode **);
typedef HRESULT (WINAPI *CreateRendererFn)(HWND, IMFActivate **);
typedef HRESULT (WINAPI *CreateResultFn)(IUnknown *, IMFAsyncCallback *, IUnknown *, IMFAsyncResult **);
typedef HRESULT (WINAPI *InvokeCallbackFn)(IMFAsyncResult *);

static const GUID session_protection_manager = {
    0x1e83d482, 0x1f1c, 0x4571, {0x84, 0x05, 0x88, 0xf4, 0xb2, 0x18, 0x1f, 0x74}
};
static const IID content_enabler_id = {
    0xd3c4ef59, 0x49ce, 0x4381, {0x90, 0x71, 0xd5, 0xbc, 0xd0, 0x44, 0xc7, 0x70}
};

typedef struct ContentEnabler ContentEnabler;
typedef struct {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(ContentEnabler *, REFIID, void **);
    ULONG (STDMETHODCALLTYPE *AddRef)(ContentEnabler *);
    ULONG (STDMETHODCALLTYPE *Release)(ContentEnabler *);
    HRESULT (STDMETHODCALLTYPE *GetEnableType)(ContentEnabler *, GUID *);
    HRESULT (STDMETHODCALLTYPE *GetEnableURL)(ContentEnabler *, WCHAR **, DWORD *, MF_URL_TRUST_STATUS *);
    HRESULT (STDMETHODCALLTYPE *GetEnableData)(ContentEnabler *, BYTE **, DWORD *);
    HRESULT (STDMETHODCALLTYPE *IsAutomaticSupported)(ContentEnabler *, BOOL *);
} ContentEnablerVtbl;
struct ContentEnabler { const ContentEnablerVtbl *lpVtbl; };

static const WCHAR title[] = L"NetflixRT · PlayReady 보호 세션 (PMP CENC)";
static WCHAR path[MAX_PATH], report[1600];
static unsigned report_length;
static OPENFILENAMEW picker;
static WNDCLASSEXW window_class;
static BOOL cancelled;

static SRWLOCK enable_lock = SRWLOCK_INIT;
static BOOL accepting_enable;
static IMFActivate *pending_enabler;
static IMFAsyncResult *pending_result;
static CreateResultFn create_result;
static InvokeCallbackFn invoke_callback;
static LONG manager_refs = 1;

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

#include "../shared/protected_fixture.h"
#include "cenc_download.h"

static ULONG STDMETHODCALLTYPE ManagerAddRef(ProtectionManager *self)
{
    (void)self;
    return (ULONG)InterlockedIncrement(&manager_refs);
}

static ULONG STDMETHODCALLTYPE ManagerRelease(ProtectionManager *self)
{
    (void)self;
    return (ULONG)InterlockedDecrement(&manager_refs);
}

static HRESULT STDMETHODCALLTYPE ManagerQuery(ProtectionManager *self, REFIID iid, void **object)
{
    if (!object) return E_POINTER;
    *object = NULL;
    if (!InlineIsEqualGUID(iid, &IID_IUnknown) && !InlineIsEqualGUID(iid, &protection_manager_id))
        return E_NOINTERFACE;
    *object = self;
    ManagerAddRef(self);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE BeginEnable(ProtectionManager *self, IMFActivate *enabler, IMFTopology *topology,
                                              IMFAsyncCallback *callback, IUnknown *state)
{
    (void)self;
    (void)topology;
    if (!enabler || !callback) return E_POINTER;

    IMFAsyncResult *result = NULL;
    HRESULT hr = create_result(NULL, callback, state, &result);
    if (FAILED(hr)) return hr;
    AcquireSRWLockExclusive(&enable_lock);
    if (accepting_enable && !pending_result) {
        IMFActivate_AddRef(enabler);
        pending_enabler = enabler;
        pending_result = result;
        result = NULL;
    }
    ReleaseSRWLockExclusive(&enable_lock);
    if (!result) return S_OK;
    IMFAsyncResult_Release(result);
    return MF_E_NOTACCEPTING;
}

static HRESULT STDMETHODCALLTYPE EndEnable(ProtectionManager *self, IMFAsyncResult *result)
{
    (void)self;
    return result ? IMFAsyncResult_GetStatus(result) : E_POINTER;
}

static const ProtectionManagerVtbl manager_vtable = {
    ManagerQuery, ManagerAddRef, ManagerRelease, BeginEnable, EndEnable
};
static ProtectionManager protection_manager = { &manager_vtable };

static void InspectEnabler(IMFActivate *activation)
{
    ContentEnabler *enabler = NULL;
    HRESULT hr = IMFActivate_ActivateObject(activation, &content_enabler_id, (void **)&enabler);
    if (SUCCEEDED(hr) && !enabler) hr = E_UNEXPECTED;
    if (!Record(L"ACTIVATE_CONTENT_ENABLER", hr)) return;

    BOOL automatic = FALSE;
    hr = enabler->lpVtbl->IsAutomaticSupported(enabler, &automatic);
    if (Record(L"ENABLER_AUTOMATIC_SUPPORTED", hr))
        Append(automatic ? L"ENABLER_AUTOMATIC: YES\r\n" : L"ENABLER_AUTOMATIC: NO\r\n");
    enabler->lpVtbl->Release(enabler);
}

/* Take ownership of an asynchronous enabling request and complete it after inspection. */
static BOOL FinishEnable(BOOL inspect)
{
    AcquireSRWLockExclusive(&enable_lock);
    IMFAsyncResult *result = pending_result;
    IMFActivate *enabler = pending_enabler;
    if (result || !inspect) accepting_enable = FALSE;
    pending_result = NULL;
    pending_enabler = NULL;
    ReleaseSRWLockExclusive(&enable_lock);
    if (!result) return FALSE;

    Record(L"PMP_ENABLE_REQUEST", S_OK);
    if (inspect) InspectEnabler(enabler);
    HRESULT hr = IMFAsyncResult_SetStatus(result, HRESULT_FROM_WIN32(ERROR_CANCELLED));
    if (SUCCEEDED(hr)) hr = invoke_callback(result);
    Record(L"CANCEL_ENABLE_PROBE", hr);
    IMFAsyncResult_Release(result);
    IMFActivate_Release(enabler);
    return TRUE;
}

static LRESULT CALLBACK VideoWindowProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_CLOSE) {
        cancelled = TRUE;
        ShowWindow(hwnd, SW_HIDE);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
}

static HWND CreateVideoWindow(void)
{
    window_class.cbSize = sizeof(window_class);
    window_class.hInstance = GetModuleHandleW(NULL);
    window_class.lpfnWndProc = VideoWindowProc;
    window_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
    window_class.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    window_class.lpszClassName = L"NetflixRT.ProtectedTopology";
    if (!RegisterClassExW(&window_class)) return NULL;
    return CreateWindowExW(0, window_class.lpszClassName, title, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                           CW_USEDEFAULT, CW_USEDEFAULT, 448, 320, NULL, NULL, window_class.hInstance, NULL);
}

static HRESULT SelectVideo(IMFPresentationDescriptor *descriptor, IMFStreamDescriptor **video)
{
    DWORD count = 0;
    HRESULT hr = IMFPresentationDescriptor_GetStreamDescriptorCount(descriptor, &count);
    if (FAILED(hr)) return hr;
    for (DWORD index = 0; index < count; ++index) {
        IMFStreamDescriptor *stream = NULL;
        IMFMediaTypeHandler *handler = NULL;
        BOOL selected = FALSE;
        GUID major;
        hr = IMFPresentationDescriptor_GetStreamDescriptorByIndex(descriptor, index, &selected, &stream);
        if (FAILED(hr)) return hr;
        hr = IMFStreamDescriptor_GetMediaTypeHandler(stream, &handler);
        if (SUCCEEDED(hr)) {
            hr = IMFMediaTypeHandler_GetMajorType(handler, &major);
            IMFMediaTypeHandler_Release(handler);
        }
        if (SUCCEEDED(hr)) {
            if (!*video && InlineIsEqualGUID(&major, &MFMediaType_Video)) {
                hr = IMFPresentationDescriptor_SelectStream(descriptor, index);
                if (SUCCEEDED(hr)) {
                    *video = stream;
                    stream = NULL;
                }
            } else if (selected) hr = IMFPresentationDescriptor_DeselectStream(descriptor, index);
        }
        if (stream) IMFStreamDescriptor_Release(stream);
        if (FAILED(hr)) return hr;
    }
    return *video ? S_OK : MF_E_INVALIDMEDIATYPE;
}

static BOOL BuildVideoTopology(HMODULE foundation, HWND window, IMFMediaSource *source,
                              IMFTopology **topology)
{
    CreateTopologyFn create_topology = (CreateTopologyFn)GetProcAddress(foundation, "MFCreateTopology");
    CreateNodeFn create_node = (CreateNodeFn)GetProcAddress(foundation, "MFCreateTopologyNode");
    RequireProtectedFn require_protected = (RequireProtectedFn)GetProcAddress(foundation, "MFRequireProtectedEnvironment");
    CreateRendererFn create_renderer = (CreateRendererFn)GetProcAddress(foundation, "MFCreateVideoRendererActivate");
    if (!create_topology || !create_node || !require_protected || !create_renderer)
        return Record(L"TOPOLOGY_EXPORT", HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND));

    BOOL ok = FALSE;
    IMFPresentationDescriptor *descriptor = NULL;
    IMFStreamDescriptor *video = NULL;
    IMFActivate *renderer = NULL;
    IMFTopologyNode *input = NULL, *output = NULL;
    if (!Require(L"VIDEO_PRESENTATION", IMFMediaSource_CreatePresentationDescriptor(source, &descriptor)))
        goto done;
    if (!Record(L"SELECT_VIDEO_STREAM", SelectVideo(descriptor, &video))) goto done;
    HRESULT hr = require_protected(descriptor);
    if (!Record(L"VIDEO_REQUIRES_PMP", hr == S_FALSE ? E_UNEXPECTED : hr)) goto done;
    if (!Record(L"CREATE_VIDEO_RENDERER", create_renderer(window, &renderer))) goto done;
    if (!Require(L"CREATE_TOPOLOGY", create_topology(topology))) goto done;
    if (!Require(L"CREATE_SOURCE_NODE", create_node(MF_TOPOLOGY_SOURCESTREAM_NODE, &input))) goto done;
    if (!Require(L"SET_SOURCE_NODE", IMFTopologyNode_SetUnknown(input, &MF_TOPONODE_SOURCE, (IUnknown *)source)))
        goto done;
    if (!Require(L"SET_PRESENTATION", IMFTopologyNode_SetUnknown(input, &MF_TOPONODE_PRESENTATION_DESCRIPTOR,
                                                                (IUnknown *)descriptor))) goto done;
    if (!Require(L"SET_STREAM_DESCRIPTOR", IMFTopologyNode_SetUnknown(input, &MF_TOPONODE_STREAM_DESCRIPTOR,
                                                                    (IUnknown *)video))) goto done;
    if (!Require(L"CREATE_RENDERER_NODE", create_node(MF_TOPOLOGY_OUTPUT_NODE, &output))) goto done;
    if (!Require(L"SET_RENDERER_NODE", IMFTopologyNode_SetObject(output, (IUnknown *)renderer))) goto done;
    if (!Require(L"SET_RENDERER_STREAM_ID", IMFTopologyNode_SetUINT32(output, &MF_TOPONODE_STREAMID, 0))) goto done;
    if (!Require(L"ADD_SOURCE_NODE", IMFTopology_AddNode(*topology, input))) goto done;
    if (!Require(L"ADD_RENDERER_NODE", IMFTopology_AddNode(*topology, output))) goto done;
    ok = Record(L"CONNECT_PROTECTED_VIDEO", IMFTopologyNode_ConnectOutput(input, 0, output, 0));

done:
    if (output) IMFTopologyNode_Release(output);
    if (input) IMFTopologyNode_Release(input);
    if (renderer) IMFActivate_Release(renderer);
    if (video) IMFStreamDescriptor_Release(video);
    if (descriptor) IMFPresentationDescriptor_Release(descriptor);
    return ok;
}

typedef struct {
    BOOL start_requested, started;
    DWORD playback_start;
} SessionProgress;

static BOOL PollSession(IMFMediaSession *session, SessionProgress *progress)
{
    IMFMediaEvent *event = NULL;
    HRESULT hr = IMFMediaSession_GetEvent(session, MF_EVENT_FLAG_NO_WAIT, &event);
    if (hr == MF_E_NO_EVENTS_AVAILABLE) return TRUE;
    if (!Require(L"GET_SESSION_EVENT", hr)) return FALSE;

    MediaEventType type = MEUnknown;
    HRESULT status = S_OK;
    UINT32 topology_status = 0;
    hr = IMFMediaEvent_GetType(event, &type);
    if (SUCCEEDED(hr)) hr = IMFMediaEvent_GetStatus(event, &status);
    if (SUCCEEDED(hr) && SUCCEEDED(status) && type == MESessionTopologyStatus)
        hr = IMFMediaEvent_GetUINT32(event, &MF_EVENT_TOPOLOGY_STATUS, &topology_status);
    IMFMediaEvent_Release(event);
    if (!Require(L"READ_SESSION_EVENT", hr)) return FALSE;
    if (FAILED(status) || type == MEError) {
        Record(L"PMP_FAILED_EVENT", (HRESULT)type);
        return Record(L"PMP_EVENT_STATUS", FAILED(status) ? status : E_FAIL);
    }

    if (type == MESessionTopologySet) Record(L"PMP_TOPOLOGY_SET", status);
    if (topology_status == MF_TOPOSTATUS_READY && !progress->start_requested) {
        static const PROPVARIANT start = {0};
        Record(L"PMP_TOPOLOGY_READY", S_OK);
        progress->start_requested = TRUE;
        return Record(L"PMP_START", IMFMediaSession_Start(session, NULL, &start));
    }
    if (type == MESessionStarted && !progress->started) {
        Record(L"PMP_SESSION_STARTED", status);
        progress->playback_start = GetTickCount();
        progress->started = TRUE;
    }
    if (type == MEEndOfPresentation || type == MESessionEnded) {
        Record(L"PMP_PRESENTATION_ENDED", status);
        return FALSE;
    }
    return TRUE;
}

static void WatchSession(IMFMediaSession *session)
{
    DWORD deadline_start = GetTickCount();
    SessionProgress progress = {0};
    for (;;) {
        if (cancelled) { Record(L"PMP_WAIT", HRESULT_FROM_WIN32(ERROR_CANCELLED)); return; }
        if (FinishEnable(TRUE)) return;
        if (!PollSession(session, &progress)) return;
        DWORD now = GetTickCount();
        if (progress.started && now - progress.playback_start >= 5000) {
            Record(L"PMP_OBSERVATION_COMPLETED", S_OK);
            return;
        }
        if (now - deadline_start >= 30000) { Record(L"PMP_WAIT", HRESULT_FROM_WIN32(ERROR_TIMEOUT)); return; }

        DWORD wait = MsgWaitForMultipleObjectsEx(0, NULL, 50, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
        if (wait == WAIT_FAILED) { Record(L"PMP_WINDOW_WAIT", LastErrorCode()); return; }
        MSG message;
        if (wait == WAIT_OBJECT_0 && PeekMessageW(&message, NULL, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) {
                Record(L"PMP_WAIT", HRESULT_FROM_WIN32(ERROR_CANCELLED));
                return;
            }
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
}

static void RunProbe(void)
{
    HMODULE platform = NULL, foundation = NULL;
    IMFAttributes *attributes = NULL;
    IMFMediaSource *source = NULL;
    IMFTopology *topology = NULL;
    IMFMediaSession *session = NULL;
    IMFActivate *startup_enabler = NULL;
    HWND window = NULL;
    ShutdownFn shutdown = NULL;
    BOOL mf_started = FALSE;

    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (!Record(L"COM_INIT_STA", hr)) return;
    platform = LoadLibraryExW(L"mfplat.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!platform) { Record(L"LOAD_MFPLAT", LastErrorCode()); goto done; }
    foundation = LoadLibraryExW(L"mf.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!foundation) { Record(L"LOAD_MF", LastErrorCode()); goto done; }

    StartupFn startup = (StartupFn)GetProcAddress(platform, "MFStartup");
    shutdown = (ShutdownFn)GetProcAddress(platform, "MFShutdown");
    CreateAttributesFn create_attributes = (CreateAttributesFn)GetProcAddress(platform, "MFCreateAttributes");
    CreatePmpFn create_pmp = (CreatePmpFn)GetProcAddress(foundation, "MFCreatePMPMediaSession");
    create_result = (CreateResultFn)GetProcAddress(platform, "MFCreateAsyncResult");
    invoke_callback = (InvokeCallbackFn)GetProcAddress(platform, "MFInvokeCallback");
    if (!startup || !shutdown || !create_attributes || !create_pmp || !create_result || !invoke_callback) {
        Record(L"PMP_EXPORT", HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND));
        goto done;
    }
    if (!Record(L"MF_STARTUP", startup(MF_VERSION, MFSTARTUP_FULL))) goto done;
    mf_started = TRUE;
    static const ProtectedFixture *const allowed[] = { &speedway_fixture, &tears_fixture };
    if (!ResolveFixture(platform, foundation, path, GetProcessHeap(), allowed, ARRAYSIZE(allowed), &source)) goto done;
    window = CreateVideoWindow();
    if (!Record(L"VIDEO_WINDOW", window ? S_OK : LastErrorCode())) goto done;
    if (!BuildVideoTopology(foundation, window, source, &topology)) goto done;

    if (!Require(L"PMP_ATTRIBUTES", create_attributes(&attributes, 1))) goto done;
    if (!Require(L"PMP_PROTECTION_MANAGER", IMFAttributes_SetUnknown(attributes, &session_protection_manager,
                                                                    (IUnknown *)&protection_manager))) goto done;
    AcquireSRWLockExclusive(&enable_lock);
    accepting_enable = TRUE;
    ReleaseSRWLockExclusive(&enable_lock);
    hr = create_pmp(0, attributes, &session, &startup_enabler);
    if (startup_enabler) {
        Record(L"PMP_STARTUP_ENABLER", S_OK);
        InspectEnabler(startup_enabler);
    }
    if (SUCCEEDED(hr) && !session) hr = E_UNEXPECTED;
    if (!Record(L"PMP_CREATE", hr)) goto done;
    if (!Record(L"PMP_SET_TOPOLOGY", IMFMediaSession_SetTopology(session, 0, topology))) goto done;
    WatchSession(session);

done:
    FinishEnable(FALSE);
    if (session) {
        Record(L"PMP_SHUTDOWN", IMFMediaSession_Shutdown(session));
        IMFMediaSession_Release(session);
    }
    if (startup_enabler) IMFActivate_Release(startup_enabler);
    if (attributes) IMFAttributes_Release(attributes);
    if (topology) IMFTopology_Release(topology);
    if (source) {
        hr = IMFMediaSource_Shutdown(source);
        Record(L"SOURCE_SHUTDOWN", hr == MF_E_SHUTDOWN ? S_OK : hr);
        IMFMediaSource_Release(source);
    }
    if (window) DestroyWindow(window);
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
    picker.lpstrTitle = L"Microsoft 공식 보호 시험 파일 선택";
    picker.lpstrFilter = L"공식 보호 시험 파일 (*.mp4, *.ismv)\0*.mp4;*.ismv\0";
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

static HRESULT WriteTemporaryFixture(const BYTE *data, WCHAR *filename)
{
    WCHAR unique[39];
    static const WCHAR extension[] = L".mp4";
    DWORD length = GetTempPathW(MAX_PATH, filename);
    if (!length) return LastErrorCode();
    if (length > MAX_PATH - (ARRAYSIZE(unique) - 1) - ARRAYSIZE(extension))
        return HRESULT_FROM_WIN32(ERROR_BUFFER_OVERFLOW);
    WCHAR root[] = {filename[0], L':', L'\\', L'\0'};
    if (filename[1] != L':' || filename[2] != L'\\' || GetDriveTypeW(root) != DRIVE_FIXED) return E_INVALIDARG;

    GUID id;
    HRESULT hr = CoCreateGuid(&id);
    if (FAILED(hr)) return hr;
    if (StringFromGUID2(&id, unique, ARRAYSIZE(unique)) != ARRAYSIZE(unique)) return E_FAIL;
    for (size_t i = 0; i + 1 < ARRAYSIZE(unique); ++i) filename[length++] = unique[i];
    for (size_t i = 0; i < ARRAYSIZE(extension); ++i) filename[length++] = extension[i];

    HANDLE file = CreateFileW(filename, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_TEMPORARY, NULL);
    if (file == INVALID_HANDLE_VALUE) return LastErrorCode();
    DWORD written = 0;
    if (!WriteFile(file, data, CENC_BYTES, &written, NULL)) hr = LastErrorCode();
    else hr = written == CENC_BYTES ? S_OK : HRESULT_FROM_WIN32(ERROR_WRITE_FAULT);
    if (!CloseHandle(file) && SUCCEEDED(hr)) hr = LastErrorCode();
    if (FAILED(hr)) {
        if (!DeleteFileW(filename)) Record(L"DELETE_TEMP_FIXTURE", LastErrorCode());
        filename[0] = L'\0';
    }
    return hr;
}

void WINAPI PmpTopologyEntry(void)
{
    int answer = MessageBoxW(NULL, L"Microsoft의 Tears of Steel 시험 영상(약 30KB)을 내려받아 검사할까요?\r\n"
                                  L"이미 받은 파일을 선택하려면 ‘아니요’를 누르세요.", title,
                             MB_YESNOCANCEL | MB_ICONQUESTION);
    if (answer == IDYES) {
        static BYTE data[CENC_BYTES];
        if (Record(L"DOWNLOAD_MICROSOFT_CENC", DownloadFixture(data)) &&
            Record(L"CREATE_TEMP_FIXTURE", WriteTemporaryFixture(data, path))) {
            RunProbe();
            if (!DeleteFileW(path)) Record(L"DELETE_TEMP_FIXTURE", LastErrorCode());
        }
    } else if (answer == IDNO) {
        HRESULT hr = PickSample();
        if (hr == S_FALSE) ExitProcess(0);
        if (Record(L"PICK_FIXTURE", hr)) RunProbe();
    } else ExitProcess(0);
    Append(L"\r\nCtrl+C로 진단 결과를 복사할 수 있습니다.");
    MessageBoxW(NULL, report, title, MB_OK | MB_ICONINFORMATION);
    ExitProcess(0);
}
