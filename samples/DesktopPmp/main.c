#define UNICODE
#define _UNICODE
#define WINVER 0x0603
#define _WIN32_WINNT 0x0603
#define COBJMACROS
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>

#if !defined(__arm__) || defined(__aarch64__) || WINAPI_FAMILY != WINAPI_FAMILY_DESKTOP_APP
#error Windows ARM32 desktop required
#endif
_Static_assert(sizeof(void *) == 4, "ARM32 pointers required");

typedef HRESULT (WINAPI *MFStartupFn)(ULONG, DWORD);
typedef HRESULT (WINAPI *MFShutdownFn)(void);
typedef HRESULT (WINAPI *CreatePmpSessionFn)(DWORD, IMFAttributes *, IMFMediaSession **, IMFActivate **);

static WCHAR report[768];
static unsigned length;
static const WCHAR title[] = L"NetflixRT · 보호 미디어 세션 확인";

static void Append(const WCHAR *text)
{
    while (*text && length + 1 < ARRAYSIZE(report)) report[length++] = *text++;
    report[length] = L'\0';
}

static void Record(const WCHAR *stage, HRESULT hr)
{
    static const WCHAR digits[] = L"0123456789ABCDEF";
    WCHAR code[9];
    for (unsigned i = 0; i < 8; ++i) code[i] = digits[((DWORD)hr >> (28 - i * 4)) & 15];
    code[8] = L'\0';
    Append(stage);
    Append(L" 0x");
    Append(code);
    Append(L"\r\n");
}

static BOOL CheckProtectedSession(void)
{
    HMODULE platform = NULL, foundation = NULL;
    MFShutdownFn shutdown = NULL;
    IMFMediaSession *session = NULL;
    IMFActivate *enabler = NULL;
    BOOL passed = FALSE, started = FALSE;
    HRESULT hr = CoInitializeEx(NULL, COINIT_MULTITHREADED | COINIT_DISABLE_OLE1DDE);
    Record(L"COM_INIT", hr);
    if (FAILED(hr)) return FALSE;

    platform = LoadLibraryExW(L"mfplat.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!platform) { Record(L"LOAD_MFPLAT", HRESULT_FROM_WIN32(GetLastError())); goto cleanup; }
    foundation = LoadLibraryExW(L"mf.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!foundation) { Record(L"LOAD_MF", HRESULT_FROM_WIN32(GetLastError())); goto cleanup; }

    MFStartupFn startup = (MFStartupFn)GetProcAddress(platform, "MFStartup");
    shutdown = (MFShutdownFn)GetProcAddress(platform, "MFShutdown");
    CreatePmpSessionFn create = (CreatePmpSessionFn)GetProcAddress(foundation, "MFCreatePMPMediaSession");
    if (!startup || !shutdown) { Record(L"MF_EXPORT", HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND)); goto cleanup; }
    if (!create) { Record(L"PMP_EXPORT", HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND)); goto cleanup; }

    hr = startup(MF_VERSION, MFSTARTUP_FULL);
    Record(L"MF_STARTUP", hr);
    if (FAILED(hr)) goto cleanup;
    started = TRUE;

    /* Zero requests the default out-of-process protected session. */
    hr = create(0, NULL, &session, &enabler);
    Record(L"PMP_CREATE", SUCCEEDED(hr) && !session ? E_UNEXPECTED : hr);
    if (enabler) Append(L"PMP_CONTENT_ENABLER_PRESENT\r\n");
    if (session) {
        HRESULT closed = IMFMediaSession_Shutdown(session);
        Record(L"PMP_SHUTDOWN", closed);
        IMFMediaSession_Release(session);
        passed = SUCCEEDED(hr) && SUCCEEDED(closed);
    }

cleanup:
    if (enabler) IMFActivate_Release(enabler);
    if (started) {
        hr = shutdown();
        Record(L"MF_SHUTDOWN", hr);
        if (FAILED(hr)) passed = FALSE;
    }
    CoUninitialize();
    if (foundation) FreeLibrary(foundation);
    if (platform) FreeLibrary(platform);
    return passed;
}

void WINAPI PmpEntry(void)
{
    int answer = MessageBoxW(NULL, L"Windows의 보호 미디어 세션을 열고 닫아 봅니다.\r\n"
        L"검사를 시작할까요?", title, MB_YESNO | MB_ICONQUESTION);
    if (answer != IDYES) ExitProcess(0);
    BOOL passed = CheckProtectedSession();
    Append(passed ? L"\r\nPMP_SESSION: PASS\r\n" : L"\r\nPMP_SESSION: FAIL\r\n");
    Append(L"재생 및 라이선스 검사는 별도입니다. Ctrl+C로 결과를 복사할 수 있습니다.");
    MessageBoxW(NULL, report, title, MB_OK | (passed ? MB_ICONINFORMATION : MB_ICONWARNING));
    ExitProcess(passed ? 0 : 1);
}
