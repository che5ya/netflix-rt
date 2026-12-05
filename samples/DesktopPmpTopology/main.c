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
typedef HRESULT (WINAPI *CreateSessionFn)(IMFAttributes *, IMFMediaSession **);
typedef HRESULT (WINAPI *CreateTopologyFn)(IMFTopology **);
typedef HRESULT (WINAPI *CreateNodeFn)(MF_TOPOLOGY_TYPE, IMFTopologyNode **);
typedef HRESULT (WINAPI *CreateVideoRendererFn)(HWND, IMFActivate **);
typedef HRESULT (WINAPI *CreateAudioRendererFn)(IMFActivate **);
typedef HRESULT (WINAPI *CreateResultFn)(IUnknown *, IMFAsyncCallback *, IUnknown *, IMFAsyncResult **);
typedef HRESULT (WINAPI *InvokeCallbackFn)(IMFAsyncResult *);
typedef enum { STANDARD_SESSION, LOCAL_PMP_SESSION, REMOTE_PMP_SESSION } SessionMode;
typedef enum { VIDEO_TRACK, AUDIO_TRACK } PlaybackTrack;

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

static const WCHAR title[] = L"NetflixRT · 보호 프로세스 출력 진단 (PMP Remote Outputs)";
static WCHAR path[MAX_PATH], report[3600];
static unsigned report_length;
static OPENFILENAMEW picker;
static WNDCLASSEXW window_class;
static ATOM video_class;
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
#include "fixture_download.h"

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

static HWND CreatePlaybackWindow(BOOL protected_session, PlaybackTrack track)
{
    if (!video_class) {
        window_class.cbSize = sizeof(window_class);
        window_class.hInstance = GetModuleHandleW(NULL);
        window_class.lpfnWndProc = VideoWindowProc;
        window_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
        window_class.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        window_class.lpszClassName = L"NetflixRT.ProtectedTopology";
        video_class = RegisterClassExW(&window_class);
        if (!video_class) return NULL;
    }
    const WCHAR *caption = protected_session ? L"NetflixRT · 보호 미디어 세션" : L"NetflixRT · 일반 미디어 세션";
    if (track == AUDIO_TRACK) caption = L"NetflixRT · 보호 AAC 음성 시험";
    return CreateWindowExW(0, window_class.lpszClassName, caption, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                           CW_USEDEFAULT, CW_USEDEFAULT, 448, 320, NULL, NULL, window_class.hInstance, NULL);
}

static HRESULT SelectTrack(IMFPresentationDescriptor *descriptor, const GUID *major_type, IMFStreamDescriptor **track)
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
            if (!*track && InlineIsEqualGUID(&major, major_type)) {
                hr = IMFPresentationDescriptor_SelectStream(descriptor, index);
                if (SUCCEEDED(hr)) {
                    *track = stream;
                    stream = NULL;
                }
            } else if (selected) hr = IMFPresentationDescriptor_DeselectStream(descriptor, index);
        }
        if (stream) IMFStreamDescriptor_Release(stream);
        if (FAILED(hr)) return hr;
    }
    return *track ? S_OK : MF_E_INVALIDMEDIATYPE;
}

static BOOL CreateOutputRenderer(HMODULE foundation, HWND window, PlaybackTrack track, IMFActivate **renderer)
{
    if (track == AUDIO_TRACK) {
        CreateAudioRendererFn create = (CreateAudioRendererFn)GetProcAddress(foundation, "MFCreateAudioRendererActivate");
        if (!create) return Record(L"AUDIO_RENDERER_EXPORT", HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND));
        return Record(L"CREATE_AUDIO_RENDERER", create(renderer));
    }
    CreateVideoRendererFn create = (CreateVideoRendererFn)GetProcAddress(foundation, "MFCreateVideoRendererActivate");
    if (!create) return Record(L"VIDEO_RENDERER_EXPORT", HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND));
    return Record(L"CREATE_VIDEO_RENDERER", create(window, renderer));
}

static BOOL BuildTopology(HMODULE foundation, HWND window, IMFMediaSource *source, BOOL protected_content,
                          PlaybackTrack track, IMFTopology **topology)
{
    CreateTopologyFn create_topology = (CreateTopologyFn)GetProcAddress(foundation, "MFCreateTopology");
    CreateNodeFn create_node = (CreateNodeFn)GetProcAddress(foundation, "MFCreateTopologyNode");
    RequireProtectedFn require_protected = (RequireProtectedFn)GetProcAddress(foundation, "MFRequireProtectedEnvironment");
    if (!create_topology || !create_node || !require_protected)
        return Record(L"TOPOLOGY_EXPORT", HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND));

    BOOL ok = FALSE;
    IMFPresentationDescriptor *descriptor = NULL;
    IMFStreamDescriptor *stream = NULL;
    IMFActivate *renderer = NULL;
    IMFTopologyNode *input = NULL, *output = NULL;
    if (!Require(L"SOURCE_PRESENTATION", IMFMediaSource_CreatePresentationDescriptor(source, &descriptor)))
        goto done;
    const BOOL audio = track == AUDIO_TRACK;
    const GUID *major_type = audio ? &MFMediaType_Audio : &MFMediaType_Video;
    if (!Record(audio ? L"SELECT_AUDIO_STREAM" : L"SELECT_VIDEO_STREAM", SelectTrack(descriptor, major_type, &stream)))
        goto done;
    const WCHAR *stage = protected_content ? L"TRACK_REQUIRES_PMP" : L"VERIFY_CLEAR_TRACK";
    if (!CheckFixtureProtection(require_protected, descriptor, protected_content, stage)) goto done;
    if (!CreateOutputRenderer(foundation, window, track, &renderer)) goto done;
    if (!Require(L"CREATE_TOPOLOGY", create_topology(topology))) goto done;
    if (!Require(L"CREATE_SOURCE_NODE", create_node(MF_TOPOLOGY_SOURCESTREAM_NODE, &input))) goto done;
    if (!Require(L"SET_SOURCE_NODE", IMFTopologyNode_SetUnknown(input, &MF_TOPONODE_SOURCE, (IUnknown *)source)))
        goto done;
    if (!Require(L"SET_PRESENTATION", IMFTopologyNode_SetUnknown(input, &MF_TOPONODE_PRESENTATION_DESCRIPTOR,
                                                                (IUnknown *)descriptor))) goto done;
    if (!Require(L"SET_STREAM_DESCRIPTOR", IMFTopologyNode_SetUnknown(input, &MF_TOPONODE_STREAM_DESCRIPTOR,
                                                                    (IUnknown *)stream))) goto done;
    if (!Require(L"CREATE_RENDERER_NODE", create_node(MF_TOPOLOGY_OUTPUT_NODE, &output))) goto done;
    if (!Require(L"SET_RENDERER_NODE", IMFTopologyNode_SetObject(output, (IUnknown *)renderer))) goto done;
    if (!Require(L"SET_RENDERER_STREAM_ID", IMFTopologyNode_SetUINT32(output, &MF_TOPONODE_STREAMID, 0))) goto done;
    if (!Require(L"ADD_SOURCE_NODE", IMFTopology_AddNode(*topology, input))) goto done;
    if (!Require(L"ADD_RENDERER_NODE", IMFTopology_AddNode(*topology, output))) goto done;
    ok = Record(audio ? L"CONNECT_AUDIO" : L"CONNECT_VIDEO", IMFTopologyNode_ConnectOutput(input, 0, output, 0));

done:
    if (output) IMFTopologyNode_Release(output);
    if (input) IMFTopologyNode_Release(input);
    if (renderer) IMFActivate_Release(renderer);
    if (stream) IMFStreamDescriptor_Release(stream);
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
        Record(L"SESSION_FAILED_EVENT", (HRESULT)type);
        return Record(L"SESSION_EVENT_STATUS", FAILED(status) ? status : E_FAIL);
    }

    if (type == MESessionTopologySet) Record(L"SESSION_TOPOLOGY_SET", status);
    if (topology_status == MF_TOPOSTATUS_READY && !progress->start_requested) {
        static const PROPVARIANT start = {0};
        Record(L"SESSION_TOPOLOGY_READY", S_OK);
        progress->start_requested = TRUE;
        return Record(L"SESSION_START", IMFMediaSession_Start(session, NULL, &start));
    }
    if (type == MESessionStarted && !progress->started) {
        Record(L"SESSION_STARTED", status);
        progress->playback_start = GetTickCount();
        progress->started = TRUE;
    }
    if (type == MEEndOfPresentation || type == MESessionEnded) {
        Record(L"SESSION_PRESENTATION_ENDED", status);
        return FALSE;
    }
    return TRUE;
}

static HRESULT PumpMessages(DWORD timeout)
{
    DWORD wait = MsgWaitForMultipleObjectsEx(0, NULL, timeout, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
    if (wait == WAIT_FAILED) return LastErrorCode();
    MSG message;
    if (wait == WAIT_OBJECT_0 && PeekMessageW(&message, NULL, 0, 0, PM_REMOVE)) {
        if (message.message == WM_QUIT) cancelled = TRUE;
        else {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    return S_OK;
}

#include "remote_source.h"

static void WatchSession(IMFMediaSession *session)
{
    DWORD deadline_start = GetTickCount();
    SessionProgress progress = {0};
    for (;;) {
        if (cancelled) { Record(L"SESSION_WAIT", HRESULT_FROM_WIN32(ERROR_CANCELLED)); return; }
        if (FinishEnable(TRUE)) return;
        if (!PollSession(session, &progress)) return;
        DWORD now = GetTickCount();
        if (progress.started && now - progress.playback_start >= 5000) {
            Record(L"SESSION_OBSERVATION_COMPLETED", S_OK);
            return;
        }
        if (now - deadline_start >= 30000) { Record(L"SESSION_WAIT", HRESULT_FROM_WIN32(ERROR_TIMEOUT)); return; }

        if (!Require(L"SESSION_WINDOW_WAIT", PumpMessages(50))) return;
    }
}

static BOOL OpenSession(HMODULE platform, HMODULE foundation, SessionMode mode, IMFMediaSession **session)
{
    if (mode == STANDARD_SESSION) {
        CreateSessionFn create = (CreateSessionFn)GetProcAddress(foundation, "MFCreateMediaSession");
        if (!create) return Record(L"SESSION_EXPORT", HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND));
        HRESULT hr = create(NULL, session);
        return Record(L"STANDARD_SESSION_CREATE", SUCCEEDED(hr) && !*session ? E_UNEXPECTED : hr);
    }

    CreateAttributesFn create_attributes = (CreateAttributesFn)GetProcAddress(platform, "MFCreateAttributes");
    CreatePmpFn create_pmp = (CreatePmpFn)GetProcAddress(foundation, "MFCreatePMPMediaSession");
    create_result = (CreateResultFn)GetProcAddress(platform, "MFCreateAsyncResult");
    invoke_callback = (InvokeCallbackFn)GetProcAddress(platform, "MFInvokeCallback");
    if (!create_attributes || !create_pmp || !create_result || !invoke_callback)
        return Record(L"PMP_EXPORT", HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND));

    IMFAttributes *attributes = NULL;
    if (!Require(L"PMP_ATTRIBUTES", create_attributes(&attributes, 2))) return FALSE;
    BOOL ok = Require(L"PMP_PROTECTION_MANAGER", IMFAttributes_SetUnknown(attributes, &session_protection_manager,
                                                                        (IUnknown *)&protection_manager));
    if (ok && mode == REMOTE_PMP_SESSION)
        ok = Record(L"PMP_REMOTE_SOURCE_MODE", IMFAttributes_SetUINT32(attributes, &remote_source_mode, TRUE));
    if (ok) {
        IMFActivate *startup_enabler = NULL;
        AcquireSRWLockExclusive(&enable_lock);
        accepting_enable = TRUE;
        ReleaseSRWLockExclusive(&enable_lock);
        HRESULT hr = create_pmp(0, attributes, session, &startup_enabler);
        if (startup_enabler) {
            Record(L"PMP_STARTUP_ENABLER", S_OK);
            InspectEnabler(startup_enabler);
            IMFActivate_Release(startup_enabler);
        }
        ok = Record(L"PMP_CREATE", SUCCEEDED(hr) && !*session ? E_UNEXPECTED : hr);
    }
    IMFAttributes_Release(attributes);
    return ok;
}

static void RunProbe(const TestFixture *const *allowed, size_t allowed_count, SessionMode mode, PlaybackTrack track)
{
    HMODULE platform = NULL, foundation = NULL;
    IMFMediaSource *source = NULL;
    IMFByteStream *verified_stream = NULL;
    const TestFixture *verified = NULL;
    IMFTopology *topology = NULL;
    IMFMediaSession *session = NULL;
    HWND window = NULL;
    ShutdownFn shutdown = NULL;
    BOOL mf_started = FALSE;
    cancelled = FALSE;

    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (!Record(L"COM_INIT_STA", hr)) return;
    platform = LoadLibraryExW(L"mfplat.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!platform) { Record(L"LOAD_MFPLAT", LastErrorCode()); goto done; }
    foundation = LoadLibraryExW(L"mf.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!foundation) { Record(L"LOAD_MF", LastErrorCode()); goto done; }

    StartupFn startup = (StartupFn)GetProcAddress(platform, "MFStartup");
    shutdown = (ShutdownFn)GetProcAddress(platform, "MFShutdown");
    if (!startup || !shutdown) {
        Record(L"MF_EXPORT", HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND));
        goto done;
    }
    if (!Record(L"MF_STARTUP", startup(MF_VERSION, MFSTARTUP_FULL))) goto done;
    mf_started = TRUE;
    if (mode == REMOTE_PMP_SESSION) {
        /* Keep the read-only file open while the protected process resolves its local path. */
        if (!OpenVerifiedFixture(platform, path, GetProcessHeap(), allowed, allowed_count, &verified_stream, &verified))
            goto done;
    } else if (!ResolveFixture(platform, foundation, path, GetProcessHeap(), allowed, allowed_count, &source, &verified))
        goto done;
    window = CreatePlaybackWindow(mode != STANDARD_SESSION, track);
    if (!Record(L"PLAYBACK_WINDOW", window ? S_OK : LastErrorCode())) goto done;
    if (mode == REMOTE_PMP_SESSION) {
        if (!OpenSession(platform, foundation, mode, &session)) goto done;
        if (!ResolveRemoteSource(foundation, session, path, &source)) goto done;
    }
    if (!BuildTopology(foundation, window, source, verified->protected_content, track, &topology)) goto done;
    if (!session && !OpenSession(platform, foundation, mode, &session)) goto done;
    if (!Record(L"SESSION_SUBMIT_TOPOLOGY", IMFMediaSession_SetTopology(session, 0, topology))) goto done;
    WatchSession(session);

done:
    FinishEnable(FALSE);
    if (session) {
        Record(L"SESSION_SHUTDOWN", IMFMediaSession_Shutdown(session));
        IMFMediaSession_Release(session);
    }
    if (topology) IMFTopology_Release(topology);
    if (source) {
        hr = IMFMediaSource_Shutdown(source);
        Record(L"SOURCE_SHUTDOWN", hr == MF_E_SHUTDOWN ? S_OK : hr);
        IMFMediaSource_Release(source);
    }
    if (verified_stream) IMFByteStream_Release(verified_stream);
    if (window) DestroyWindow(window);
    if (mf_started) Record(L"MF_SHUTDOWN", shutdown());
    CoUninitialize();
    if (foundation) FreeLibrary(foundation);
    if (platform) FreeLibrary(platform);
}

static HRESULT PickSample(BOOL clear)
{
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (FAILED(hr)) return hr;
    picker.lStructSize = sizeof(picker);
    picker.lpstrTitle = clear ? L"비보호 LadyWashington_MultiLang.mp4 선택" : L"Microsoft 공식 보호 시험 파일 선택";
    picker.lpstrFilter = clear ? L"비보호 시험 파일 (*.mp4)\0*.mp4\0"
                               : L"공식 보호 시험 파일 (*.mp4, *.ismv)\0*.mp4;*.ismv\0";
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

static HRESULT WriteTemporaryFixture(const BYTE *data, DWORD bytes, WCHAR *filename)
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
    if (!WriteFile(file, data, bytes, &written, NULL)) hr = LastErrorCode();
    else hr = written == bytes ? S_OK : HRESULT_FROM_WIN32(ERROR_WRITE_FAULT);
    if (!CloseHandle(file) && SUCCEEDED(hr)) hr = LastErrorCode();
    if (FAILED(hr)) {
        if (!DeleteFileW(filename)) Record(L"DELETE_TEMP_FIXTURE", LastErrorCode());
        filename[0] = L'\0';
    }
    return hr;
}

static BOOL PrepareFixture(const WCHAR *host, const TestFixture *fixture, const FixturePart *parts, size_t count)
{
    HANDLE heap = GetProcessHeap();
    BYTE *data = HeapAlloc(heap, 0, fixture->bytes);
    if (!data) return Record(L"DOWNLOAD_FIXTURE", E_OUTOFMEMORY);
    BOOL ready = Record(L"DOWNLOAD_FIXTURE", DownloadFixture(host, fixture, parts, count, data)) &&
                 Record(L"CREATE_TEMP_FIXTURE", WriteTemporaryFixture(data, fixture->bytes, path));
    HeapFree(heap, 0, data);
    return ready;
}

static void RunClearComparison(void)
{
    const TestFixture *const allowed[] = { &lady_washington_fixture };
    BOOL temporary = PrepareFixture(L"raw.githubusercontent.com", &lady_washington_fixture,
                                    lady_washington_parts, ARRAYSIZE(lady_washington_parts));
    if (!temporary) {
        HRESULT hr = PickSample(TRUE);
        if (hr == S_FALSE || !Record(L"PICK_LOCAL_CLEAR_FIXTURE", hr)) return;
    }

    Append(L"\r\n[CLEAR_STANDARD_SESSION]\r\n");
    RunProbe(allowed, ARRAYSIZE(allowed), STANDARD_SESSION, VIDEO_TRACK);
    if (!cancelled) {
        Append(L"\r\n[CLEAR_PMP_SESSION]\r\n");
        RunProbe(allowed, ARRAYSIZE(allowed), LOCAL_PMP_SESSION, VIDEO_TRACK);
    }
    if (temporary && !DeleteFileW(path)) Record(L"DELETE_TEMP_FIXTURE", LastErrorCode());
}

static void RunProtectedCheck(void)
{
    const TestFixture *const allowed[] = { &speedway_fixture, &tears_fixture };
    int answer = MessageBoxW(NULL, L"Microsoft의 Tears of Steel 보호 시험 영상(약 30KB)을 내려받을까요?\r\n"
                                  L"이미 받은 파일을 선택하려면 ‘아니요’를 누르세요.", title,
                             MB_YESNOCANCEL | MB_ICONQUESTION);
    if (answer == IDYES) {
        if (PrepareFixture(L"test.playready.microsoft.com", &tears_fixture, tears_parts, ARRAYSIZE(tears_parts))) {
            RunProbe(allowed, ARRAYSIZE(allowed), LOCAL_PMP_SESSION, VIDEO_TRACK);
            if (!DeleteFileW(path)) Record(L"DELETE_TEMP_FIXTURE", LastErrorCode());
        }
    } else if (answer == IDNO) {
        HRESULT hr = PickSample(FALSE);
        if (hr != S_FALSE && Record(L"PICK_FIXTURE", hr))
            RunProbe(allowed, ARRAYSIZE(allowed), LOCAL_PMP_SESSION, VIDEO_TRACK);
    }
}

static void RunRemoteAudioAndClear(void)
{
    Append(L"[REMOTE_PMP_CLEAR_VIDEO]\r\n");
    const TestFixture *const clear[] = { &lady_washington_fixture };
    if (PrepareFixture(L"raw.githubusercontent.com", &lady_washington_fixture,
                       lady_washington_parts, ARRAYSIZE(lady_washington_parts))) {
        RunProbe(clear, ARRAYSIZE(clear), REMOTE_PMP_SESSION, VIDEO_TRACK);
        if (!DeleteFileW(path)) Record(L"DELETE_TEMP_FIXTURE", LastErrorCode());
    } else {
        HRESULT hr = PickSample(TRUE);
        if (hr != S_FALSE && Record(L"PICK_LOCAL_CLEAR_FIXTURE", hr))
            RunProbe(clear, ARRAYSIZE(clear), REMOTE_PMP_SESSION, VIDEO_TRACK);
    }

    if (cancelled) return;
    Append(L"\r\n[REMOTE_PMP_CENC_AUDIO]\r\n");
    const TestFixture *const audio[] = { &tears_audio_fixture };
    if (PrepareFixture(L"test.playready.microsoft.com", &tears_audio_fixture,
                       tears_audio_parts, ARRAYSIZE(tears_audio_parts))) {
        RunProbe(audio, ARRAYSIZE(audio), REMOTE_PMP_SESSION, AUDIO_TRACK);
        if (!DeleteFileW(path)) Record(L"DELETE_TEMP_FIXTURE", LastErrorCode());
    }
}

static void RunPreviousTests(void)
{
    int answer = MessageBoxW(NULL, L"이전 CENC 보호 영상 시험을 실행할까요?\r\n"
                                  L"다른 대조 시험을 실행하려면 ‘아니요’를 누르세요.", title,
                             MB_YESNOCANCEL | MB_ICONQUESTION);
    if (answer == IDYES) {
        const TestFixture *const allowed[] = { &tears_fixture };
        Append(L"[REMOTE_PMP_CENC]\r\n");
        if (PrepareFixture(L"test.playready.microsoft.com", &tears_fixture, tears_parts, ARRAYSIZE(tears_parts))) {
            RunProbe(allowed, ARRAYSIZE(allowed), REMOTE_PMP_SESSION, VIDEO_TRACK);
            if (!DeleteFileW(path)) Record(L"DELETE_TEMP_FIXTURE", LastErrorCode());
        }
    } else if (answer == IDNO) {
        int control = MessageBoxW(NULL, L"비보호 영상으로 일반 세션과 보호 세션을 비교할까요?\r\n"
                                       L"기존 보호 영상 시험은 ‘아니요’를 누르세요.", title,
                                  MB_YESNOCANCEL | MB_ICONQUESTION);
        if (control == IDYES) RunClearComparison();
        else if (control == IDNO) RunProtectedCheck();
    }
}

void WINAPI PmpTopologyEntry(void)
{
    int answer = MessageBoxW(NULL, L"보호 프로세스에서 비보호 영상과 보호 AAC 음성을 차례로 시험할까요?\r\n"
                                  L"이전 시험을 실행하려면 ‘아니요’를 누르세요.", title,
                             MB_YESNOCANCEL | MB_ICONQUESTION);
    if (answer == IDYES) RunRemoteAudioAndClear();
    else if (answer == IDNO) RunPreviousTests();
    if (!report_length) ExitProcess(0);
    Append(L"\r\nCtrl+C로 진단 결과를 복사할 수 있습니다.");
    MessageBoxW(NULL, report, title, MB_OK | MB_ICONINFORMATION);
    ExitProcess(0);
}
