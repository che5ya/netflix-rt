/* Native desktop launch/component probe. No CRT, .NET, Store activation or DRM. */
#define UNICODE
#define _UNICODE
#define WINVER 0x0603
#define _WIN32_WINNT 0x0603
#include <windows.h>

#if !defined(__arm__) || defined(__aarch64__)
#error This probe must be compiled for Windows ARM32.
#endif
#if WINAPI_FAMILY != WINAPI_FAMILY_DESKTOP_APP
#error This is a desktop application, not an AppContainer application.
#endif
_Static_assert(sizeof(void *) == 4, "ARM32 pointers required");
_Static_assert(sizeof(WCHAR) == 2, "Windows UTF-16 ABI required");

enum { ID_COMPONENTS = 101, ID_CLOSE = 102, REPORT_CAPACITY = 1024 };
static HINSTANCE instance;
static WNDCLASSEXW window_class;
static WCHAR report[REPORT_CAPACITY];
static unsigned report_length;
static const WCHAR hex_digits[] = L"0123456789ABCDEF";

static void Append(const WCHAR *text)
{
    while (*text && report_length + 1 < REPORT_CAPACITY)
        report[report_length++] = *text++;
    report[report_length] = 0;
}

static void AppendHex(DWORD value)
{
    int shift;
    Append(L"0x");
    for (shift = 28; shift >= 0 && report_length + 1 < REPORT_CAPACITY; shift -= 4)
        report[report_length++] = hex_digits[(value >> shift) & 15];
    report[report_length] = 0;
}

static void ShowError(const WCHAR *stage, DWORD error)
{
    report_length = 0;
    Append(L"Win32 error: ");
    AppendHex(error);
    MessageBoxW(NULL, report, stage, MB_OK | MB_ICONERROR);
}

static void ProbeModule(const WCHAR *name, const char *export_name)
{
    /* System32 only: do not load an adjacent DLL from the downloaded folder. */
    HMODULE module = LoadLibraryExW(name, NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    DWORD error = module ? ERROR_SUCCESS : GetLastError();
    Append(name);
    if (!module) {
        Append(L": LOAD_FAILED; win32=");
        AppendHex(error);
    } else {
        FARPROC symbol = GetProcAddress(module, export_name);
        error = symbol ? ERROR_SUCCESS : GetLastError();
        Append(symbol ? L": LOAD_OK; EXPORT_FOUND" : L": EXPORT_MISSING; win32=");
        if (!symbol) AppendHex(error);
        FreeLibrary(module);
    }
    Append(L"\r\n");
}

static void ShowComponents(HWND parent)
{
    report_length = 0;
    Append(L"NetflixRT DesktopProbe / ARM32 / Windows RT 8.1\r\n\r\n");
    ProbeModule(L"mfplat.dll", "MFStartup");
    ProbeModule(L"mf.dll", "MFCreateMediaSession");
    ProbeModule(L"evr.dll", "DllGetClassObject");
    ProbeModule(L"mfplay.dll", "MFPCreateMediaPlayer");
    Append(L"\r\n구성요소 로드 검사입니다. 영상·음성·DRM 재생 성공을 뜻하지 않습니다.\r\n");
    Append(L"이 창에서 Ctrl+C를 누르면 진단 문구를 복사할 수 있습니다.");
    MessageBoxW(parent, report, L"NetflixRT · 미디어 구성요소", MB_OK | MB_ICONINFORMATION);
}

static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_CREATE) {
        HFONT font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
        HWND label = CreateWindowExW(0, L"STATIC",
            L"ARM32 데스크톱 창 실행 확인\r\n\r\nWindows RT 8.1용 네이티브 EXE입니다.\r\n"
            L"영상 재생과 Netflix·PlayReady 기능은 아직 포함되지 않았습니다.",
            WS_CHILD | WS_VISIBLE, 24, 24, 590, 110, window, NULL, instance, NULL);
        HWND components = CreateWindowExW(0, L"BUTTON", L"미디어 구성요소 확인",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 24, 158, 220, 40,
            window, (HMENU)(UINT_PTR)ID_COMPONENTS, instance, NULL);
        HWND close_button = CreateWindowExW(0, L"BUTTON", L"닫기",
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 264, 158, 110, 40,
            window, (HMENU)(UINT_PTR)ID_CLOSE, instance, NULL);
        if (!label || !components || !close_button) return -1;
        SendMessageW(label, WM_SETFONT, (WPARAM)font, TRUE);
        SendMessageW(components, WM_SETFONT, (WPARAM)font, TRUE);
        SendMessageW(close_button, WM_SETFONT, (WPARAM)font, TRUE);
        return 0;
    }
    if (message == WM_COMMAND) {
        if (LOWORD(wparam) == ID_COMPONENTS) { ShowComponents(window); return 0; }
        if (LOWORD(wparam) == ID_CLOSE) { DestroyWindow(window); return 0; }
    }
    if (message == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(window, message, wparam, lparam);
}

/* A deliberate native entry point: no CRT startup, constructors or runtime DLLs. */
void WINAPI ProbeEntry(void)
{
    HWND window;
    MSG message;
    BOOL result;
    instance = GetModuleHandleW(NULL);
    window_class.cbSize = sizeof(window_class);
    window_class.lpfnWndProc = WindowProc;
    window_class.hInstance = instance;
    window_class.hCursor = LoadCursorW(NULL, IDC_ARROW);
    window_class.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    window_class.lpszClassName = L"NetflixRT.DesktopProbe.Window";
    if (!RegisterClassExW(&window_class)) {
        ShowError(L"NetflixRT / RegisterClassExW", GetLastError());
        ExitProcess(10);
    }
    window = CreateWindowExW(0, window_class.lpszClassName, L"NetflixRT · ARM32 Desktop Probe",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 660, 280, NULL, NULL, instance, NULL);
    if (!window) {
        ShowError(L"NetflixRT / CreateWindowExW", GetLastError());
        ExitProcess(11);
    }
    ShowWindow(window, SW_SHOWNORMAL);
    UpdateWindow(window);
    while ((result = GetMessageW(&message, NULL, 0, 0)) > 0) {
        if (!IsDialogMessageW(window, &message)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    if (result == -1) {
        ShowError(L"NetflixRT / GetMessageW", GetLastError());
        ExitProcess(12);
    }
    ExitProcess(0);
}
