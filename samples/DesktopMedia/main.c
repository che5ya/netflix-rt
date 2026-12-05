#define UNICODE
#define _UNICODE
#define WINVER 0x0603
#define _WIN32_WINNT 0x0603
#define COBJMACROS
#include <windows.h>
#include <commdlg.h>
#include <mfapi.h>
#include <initguid.h>
#include <mfplay.h>

#if !defined(__arm__) || defined(__aarch64__) || WINAPI_FAMILY != WINAPI_FAMILY_DESKTOP_APP
#error Windows ARM32 desktop required
#endif
_Static_assert(sizeof(void *) == 4, "ARM32 pointers required");

enum { OPEN = 100, TOGGLE, STOP, STATUS, TIMER_ID = 1, TIMEOUT_MS = 30000, RELEASE_FAILED_PLAYER = WM_APP + 1 };
typedef enum { EMPTY, OPENING, STARTING, PLAYING, PAUSING, PAUSED, STOPPING, STOPPED, ENDED, FAILED } PlayState;
typedef HRESULT (WINAPI *StartupFn)(ULONG, DWORD);
typedef HRESULT (WINAPI *ShutdownFn)(void);
typedef HRESULT (WINAPI *CreatePlayerFn)(LPCWSTR, BOOL, MFP_CREATION_OPTIONS,
                                       IMFPMediaPlayerCallback *, HWND, IMFPMediaPlayer **);

static HINSTANCE instance;
static HWND window, video, status, toggle, stop;
static HMODULE platform_module, player_module;
static ShutdownFn shutdown_platform;
static CreatePlayerFn create_player;
static BOOL com_started, mf_started;
static IMFPMediaPlayer *player;
static PlayState state;
static DWORD operation_start;
static const WCHAR *operation;
static WCHAR path[MAX_PATH];
static WNDCLASSEXW window_class, video_class;
static OPENFILENAMEW picker;

static BOOL CanToggle(void)
{
    return state == PLAYING || state == PAUSED || state == STOPPED || state == ENDED;
}

static void SetState(PlayState next, const WCHAR *text)
{
    KillTimer(window, TIMER_ID);
    operation = NULL;
    state = next;
    SetWindowTextW(status, text);
    SetWindowTextW(toggle, next == PLAYING ? L"일시정지" : L"재생");
    EnableWindow(toggle, CanToggle());
    EnableWindow(stop, next != EMPTY && next != FAILED && next != STOPPED && next != STOPPING);
}

static void Fail(const WCHAR *stage, HRESULT hr)
{
    static const WCHAR digits[] = L"0123456789ABCDEF";
    WCHAR text[80];
    unsigned length = 0;
    int shift;
    while (*stage && length < 64) text[length++] = *stage++;
    text[length++] = L' ';
    text[length++] = L'0';
    text[length++] = L'x';
    for (shift = 28; shift >= 0; shift -= 4) text[length++] = digits[((DWORD)hr >> shift) & 15];
    text[length] = 0;
    SetState(FAILED, text);
    /* Shut down from the message loop after the MFPlay callback has returned. */
    if (player) PostMessageW(window, RELEASE_FAILED_PLAYER, 0, 0);
}

static void DropPlayer(void)
{
    if (player) {
        IMFPMediaPlayer *old = player;
        player = NULL; /* Also reject any event delivered while shutting down. */
        IMFPMediaPlayer_Shutdown(old);
        IMFPMediaPlayer_Release(old);
        InvalidateRect(video, NULL, TRUE);
    }
}

static BOOL BeginWait(PlayState next, const WCHAR *stage, const WCHAR *text)
{
    SetState(next, text);
    operation = stage;
    operation_start = GetTickCount();
    if (SetTimer(window, TIMER_ID, TIMEOUT_MS, NULL)) return TRUE;
    Fail(L"TIMER_START", E_FAIL);
    return FALSE;
}

static void StartPlayback(void)
{
    if (!BeginWait(STARTING, L"PLAY", L"STARTING · 재생을 시작하는 중")) return;
    HRESULT hr = IMFPMediaPlayer_Play(player);
    if (FAILED(hr)) Fail(L"PLAY", hr);
}

static void SetClearItem(IMFPMediaItem *item)
{
    BOOL protected_content = TRUE, has_video = FALSE, has_audio = FALSE, selected;
    HRESULT hr;
    if (!item) { Fail(L"OPEN_ITEM", E_UNEXPECTED); return; }
    hr = IMFPMediaItem_IsProtected(item, &protected_content);
    if (FAILED(hr)) { Fail(L"CHECK_PROTECTION", hr); return; }
    if (protected_content) { Fail(L"PROTECTED_MEDIA", E_ACCESSDENIED); return; }
    hr = IMFPMediaItem_HasVideo(item, &has_video, &selected);
    if (SUCCEEDED(hr)) hr = IMFPMediaItem_HasAudio(item, &has_audio, &selected);
    if (FAILED(hr)) { Fail(L"CHECK_STREAMS", hr); return; }
    if (!has_video || !has_audio) { Fail(L"NEED_VIDEO_AND_AUDIO", E_INVALIDARG); return; }
    if (!BeginWait(OPENING, L"SET_ITEM", L"OPENING · 미디어를 준비하는 중")) return;
    hr = IMFPMediaPlayer_SetMediaItem(player, item);
    if (FAILED(hr)) Fail(L"SET_ITEM", hr);
}

/* MFPlay delivers MFP_OPTION_NONE callbacks on the creating GUI thread. */
static void STDMETHODCALLTYPE OnEvent(IMFPMediaPlayerCallback *self, MFP_EVENT_HEADER *event)
{
    (void)self;
    if (event->eEventType == MFP_EVENT_TYPE_ACQUIRE_USER_CREDENTIAL) {
        MFP_GET_ACQUIRE_USER_CREDENTIAL_EVENT(event)->fProceedWithAuthentication = FALSE;
        return;
    }
    if (!player || event->pMediaPlayer != player || state == FAILED) return;
    if (FAILED(event->hrEvent)) {
        Fail(operation ? operation : L"PLAYBACK_EVENT", event->hrEvent);
        return;
    }
    switch (event->eEventType) {
    case MFP_EVENT_TYPE_MEDIAITEM_CREATED:
        if (state == OPENING) SetClearItem(MFP_GET_MEDIAITEM_CREATED_EVENT(event)->pMediaItem);
        break;
    case MFP_EVENT_TYPE_MEDIAITEM_SET:
        if (state == OPENING) StartPlayback();
        break;
    case MFP_EVENT_TYPE_PLAY:
        if (state == STARTING) SetState(PLAYING, L"PLAYING · 화면과 소리를 확인하세요");
        break;
    case MFP_EVENT_TYPE_PAUSE:
        if (state == PAUSING) SetState(PAUSED, L"PAUSED · 일시정지");
        break;
    case MFP_EVENT_TYPE_STOP:
        if (state == STOPPING) SetState(STOPPED, L"STOPPED · 중지됨");
        break;
    case MFP_EVENT_TYPE_PLAYBACK_ENDED:
        if (state == PLAYING || state == PAUSING || state == STARTING)
            SetState(ENDED, L"ENDED · 재생 종료");
        break;
    case MFP_EVENT_TYPE_ERROR:
        Fail(operation ? operation : L"PLAYBACK_EVENT", E_FAIL);
        break;
    default: break;
    }
}

/* The callback belongs to the process. The initial reference keeps it alive. */
static LONG callback_refs = 1;
static ULONG STDMETHODCALLTYPE AddRef(IMFPMediaPlayerCallback *self)
{
    (void)self;
    return (ULONG)InterlockedIncrement(&callback_refs);
}

static ULONG STDMETHODCALLTYPE Release(IMFPMediaPlayerCallback *self)
{
    (void)self;
    return (ULONG)InterlockedDecrement(&callback_refs);
}

static HRESULT STDMETHODCALLTYPE QueryInterface(IMFPMediaPlayerCallback *self, REFIID iid, void **object)
{
    if (!object) return E_POINTER;
    *object = NULL;
    if (!InlineIsEqualGUID(iid, &IID_IUnknown) && !InlineIsEqualGUID(iid, &IID_IMFPMediaPlayerCallback))
        return E_NOINTERFACE;
    *object = self;
    AddRef(self);
    return S_OK;
}

static IMFPMediaPlayerCallbackVtbl callback_vtable = { QueryInterface, AddRef, Release, OnEvent };
static IMFPMediaPlayerCallback callback = { &callback_vtable };

static BOOL StartMediaSystem(void)
{
    HRESULT hr;
    if (!com_started) {
        hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        if (FAILED(hr)) { Fail(L"COM_INIT", hr); return FALSE; }
        com_started = TRUE;
    }
    if (!platform_module)
        platform_module = LoadLibraryExW(L"mfplat.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!platform_module) { Fail(L"LOAD_MFPLAT", HRESULT_FROM_WIN32(GetLastError())); return FALSE; }
    if (!player_module)
        player_module = LoadLibraryExW(L"mfplay.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!player_module) { Fail(L"LOAD_MFPLAY", HRESULT_FROM_WIN32(GetLastError())); return FALSE; }
    if (!mf_started) {
        StartupFn startup = (StartupFn)GetProcAddress(platform_module, "MFStartup");
        shutdown_platform = (ShutdownFn)GetProcAddress(platform_module, "MFShutdown");
        if (!startup || !shutdown_platform) { Fail(L"MF_EXPORT", HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND)); return FALSE; }
        hr = startup(MF_VERSION, MFSTARTUP_FULL);
        if (FAILED(hr)) { Fail(L"MF_STARTUP", hr); return FALSE; }
        mf_started = TRUE;
    }
    if (!create_player) create_player = (CreatePlayerFn)GetProcAddress(player_module, "MFPCreateMediaPlayer");
    if (!create_player) { Fail(L"MFP_EXPORT", HRESULT_FROM_WIN32(GetLastError())); return FALSE; }
    return TRUE;
}

static BOOL IsLocalMp4(void)
{
    WCHAR root[] = {path[0], L':', L'\\', 0};
    int length = lstrlenW(path);
    if (length < 8 || path[1] != L':' || path[2] != L'\\' || lstrcmpiW(path + length - 4, L".mp4") != 0)
        return FALSE;
    UINT type = GetDriveTypeW(root);
    return type == DRIVE_FIXED || type == DRIVE_REMOVABLE || type == DRIVE_CDROM || type == DRIVE_RAMDISK;
}

static void OpenLocalMedia(void)
{
    path[0] = 0;
    picker.lStructSize = sizeof(picker);
    picker.hwndOwner = window;
    picker.lpstrFilter = L"MP4 동영상 (*.mp4)\0*.mp4\0";
    picker.lpstrFile = path;
    picker.nMaxFile = ARRAYSIZE(path);
    picker.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&picker)) {
        DWORD code = CommDlgExtendedError();
        if (code) { DropPlayer(); Fail(L"OPEN_DIALOG", (HRESULT)code); }
        return; /* Cancelling the dialog keeps the current playback. */
    }
    DropPlayer();
    if (!IsLocalMp4()) { Fail(L"LOCAL_MP4_REQUIRED", E_INVALIDARG); return; }
    if (!StartMediaSystem()) return;
    HRESULT hr = create_player(NULL, FALSE, MFP_OPTION_NONE, &callback, video, &player);
    if (FAILED(hr) || !player) { DropPlayer(); Fail(L"MFP_CREATE", FAILED(hr) ? hr : E_UNEXPECTED); return; }
    if (!BeginWait(OPENING, L"OPEN_ITEM", L"OPENING · MP4 파일을 여는 중")) { DropPlayer(); return; }
    hr = IMFPMediaPlayer_CreateMediaItemFromURL(player, path, FALSE, 0, NULL);
    if (FAILED(hr)) { DropPlayer(); Fail(L"OPEN_ITEM", hr); }
}

static LRESULT CALLBACK VideoProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_PAINT) {
        PAINTSTRUCT paint;
        HDC dc = BeginPaint(hwnd, &paint);
        if (!player || state == EMPTY || state == OPENING || state == FAILED || FAILED(IMFPMediaPlayer_UpdateVideo(player)))
            FillRect(dc, &paint.rcPaint, (HBRUSH)GetStockObject(BLACK_BRUSH));
        EndPaint(hwnd, &paint);
        return 0;
    }
    if (message == WM_SIZE && player && state != OPENING && state != FAILED)
        IMFPMediaPlayer_UpdateVideo(player);
    return DefWindowProcW(hwnd, message, wparam, lparam);
}

static HWND Control(HWND parent, const WCHAR *kind, const WCHAR *label, DWORD style,
                    int x, int y, int width, int height, UINT id)
{
    HWND control = CreateWindowExW(0, kind, label, WS_CHILD | WS_VISIBLE | style, x, y, width, height,
                                   parent, (HMENU)(UINT_PTR)id, instance, NULL);
    if (control) SendMessageW(control, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    return control;
}

static LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
{
    switch (message) {
    case WM_CREATE:
        window = hwnd;
        video = Control(hwnd, L"NetflixRT.Video", L"", 0, 12, 12, 620, 300, 0);
        HWND open = Control(hwnd, L"BUTTON", L"MP4 열기…", WS_TABSTOP, 12, 324, 130, 34, OPEN);
        toggle = Control(hwnd, L"BUTTON", L"재생", WS_TABSTOP, 150, 324, 116, 34, TOGGLE);
        stop = Control(hwnd, L"BUTTON", L"중지", WS_TABSTOP, 274, 324, 104, 34, STOP);
        status = Control(hwnd, L"EDIT", L"", WS_BORDER | WS_TABSTOP | ES_READONLY | ES_AUTOHSCROLL,
                         12, 370, 620, 27, STATUS);
        if (!video || !open || !toggle || !stop || !status) return -1;
        SetState(EMPTY, L"READY · 비보호 MP4 파일을 선택하세요");
        return 0;
    case WM_COMMAND:
        if (HIWORD(wparam) != BN_CLICKED) break;
        if (LOWORD(wparam) == OPEN) { OpenLocalMedia(); return 0; }
        if (LOWORD(wparam) == TOGGLE && player && CanToggle()) {
            if (state == PLAYING) {
                if (BeginWait(PAUSING, L"PAUSE", L"PAUSING · 일시정지하는 중")) {
                    HRESULT hr = IMFPMediaPlayer_Pause(player);
                    if (FAILED(hr)) Fail(L"PAUSE", hr);
                }
            } else StartPlayback();
            return 0;
        }
        if (LOWORD(wparam) == STOP && player && state != FAILED && state != STOPPING) {
            if (state == OPENING || state == STARTING || state == PAUSING) {
                DropPlayer();
                SetState(EMPTY, L"CANCELLED · MP4를 다시 열 수 있습니다");
            } else if (BeginWait(STOPPING, L"STOP", L"STOPPING · 중지하는 중")) {
                HRESULT hr = IMFPMediaPlayer_Stop(player);
                if (FAILED(hr)) Fail(L"STOP", hr);
            }
            return 0;
        }
        break;
    case WM_TIMER:
        if (wparam == TIMER_ID && operation && GetTickCount() - operation_start >= TIMEOUT_MS) {
            const WCHAR *stage = operation;
            DropPlayer();
            Fail(stage, HRESULT_FROM_WIN32(ERROR_TIMEOUT));
        }
        return 0;
    case RELEASE_FAILED_PLAYER:
        if (state == FAILED) DropPlayer();
        return 0;
    case WM_CLOSE:
        DropPlayer();
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        KillTimer(hwnd, TIMER_ID);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, message, wparam, lparam);
}

void WINAPI MediaEntry(void)
{
    MSG message;
    BOOL result;
    instance = GetModuleHandleW(NULL);
    video_class.cbSize = sizeof(video_class);
    video_class.lpfnWndProc = VideoProc;
    video_class.hInstance = instance;
    video_class.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    video_class.lpszClassName = L"NetflixRT.Video";
    window_class.cbSize = sizeof(window_class);
    window_class.lpfnWndProc = WindowProc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
    window_class.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    window_class.lpszClassName = L"NetflixRT.DesktopMedia";
    if (RegisterClassExW(&video_class) && RegisterClassExW(&window_class)) {
        window = CreateWindowExW(0, window_class.lpszClassName, L"NetflixRT · ARM32 비보호 MP4 테스트",
            WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN,
            CW_USEDEFAULT, CW_USEDEFAULT, 662, 445, NULL, NULL, instance, NULL);
    }
    if (!window) {
        MessageBoxW(NULL, L"WINDOW_CREATE", L"NetflixRT", MB_OK | MB_ICONERROR);
        ExitProcess(1);
    }
    ShowWindow(window, SW_SHOWNORMAL);
    UpdateWindow(window);
    while ((result = GetMessageW(&message, NULL, 0, 0)) > 0) {
        if (!IsDialogMessageW(window, &message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    DropPlayer();
    if (mf_started) shutdown_platform();
    if (com_started) CoUninitialize();
    if (player_module) FreeLibrary(player_module);
    if (platform_module) FreeLibrary(platform_module);
    ExitProcess(result == -1 ? 2 : 0);
}
