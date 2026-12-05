#define UNICODE
#define _UNICODE
#define WINVER 0x0603
#define _WIN32_WINNT 0x0603
#define COBJMACROS
#include <windows.h>
#include <commdlg.h>
#include <oleauto.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfmediaengine.h>

#if !defined(__arm__) || defined(__aarch64__) || WINAPI_FAMILY != WINAPI_FAMILY_DESKTOP_APP
#error Windows ARM32 desktop required
#endif
_Static_assert(sizeof(void *) == 4, "ARM32 pointers required");

typedef HRESULT (WINAPI *MFStartupFn)(ULONG, DWORD);
typedef HRESULT (WINAPI *MFShutdownFn)(void);
typedef HRESULT (WINAPI *MFCreateFileFn)(MF_FILE_ACCESSMODE, MF_FILE_OPENMODE, MF_FILE_FLAGS, LPCWSTR, IMFByteStream **);
typedef HRESULT (WINAPI *MFCreateResolverFn)(IMFSourceResolver **);
typedef HRESULT (WINAPI *MFRequireProtectionFn)(IMFPresentationDescriptor *);

static WCHAR path[MAX_PATH], report[1024];
static unsigned length;
static OPENFILENAMEW picker;
static const WCHAR title[] = L"NetflixRT · PlayReady 호환성 확인";

static void Append(const WCHAR *text)
{
    while (*text && length + 1 < ARRAYSIZE(report)) report[length++] = *text++;
    report[length] = L'\0';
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

static void CheckKeySystem(void)
{
    IMFMediaEngineClassFactoryEx *factory = NULL;
    HRESULT hr = CoCreateInstance(&CLSID_MFMediaEngineClassFactory, NULL, CLSCTX_INPROC_SERVER,
                                  &IID_IMFMediaEngineClassFactoryEx, (void **)&factory);
    if (!Record(L"MEDIA_ENGINE_FACTORY_EX", hr)) return;

    BSTR type = SysAllocString(L"video/mp4; codecs=\"avc1.64400D,mp4a.40.2\"");
    BSTR key_system = SysAllocString(L"com.microsoft.playready");
    BOOL supported = FALSE;
    hr = type && key_system ? IMFMediaEngineClassFactoryEx_IsTypeSupported(factory, type, key_system, &supported)
                            : E_OUTOFMEMORY;
    if (Record(L"PLAYREADY_IS_TYPE_SUPPORTED", hr))
        Append(supported ? L"PLAYREADY_TYPE: YES\r\n" : L"PLAYREADY_TYPE: NO\r\n");
    SysFreeString(key_system);
    SysFreeString(type);
    IMFMediaEngineClassFactoryEx_Release(factory);
}

static void CheckSource(HMODULE platform, HMODULE foundation)
{
    IMFByteStream *stream = NULL;
    IMFAttributes *attributes = NULL;
    IMFSourceResolver *resolver = NULL;
    IUnknown *object = NULL;
    IMFMediaSource *source = NULL;
    IMFPresentationDescriptor *descriptor = NULL;
    MF_OBJECT_TYPE object_type = MF_OBJECT_INVALID;

    MFCreateFileFn create_file = (MFCreateFileFn)GetProcAddress(platform, "MFCreateFile");
    MFCreateResolverFn create_resolver = (MFCreateResolverFn)GetProcAddress(platform, "MFCreateSourceResolver");
    MFRequireProtectionFn require = (MFRequireProtectionFn)GetProcAddress(foundation, "MFRequireProtectedEnvironment");
    if (!create_file || !create_resolver || !require) {
        Record(L"SOURCE_EXPORT", HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND));
        return;
    }

    HRESULT hr = create_file(MF_ACCESSMODE_READ, MF_OPENMODE_FAIL_IF_NOT_EXIST, MF_FILEFLAGS_NONE, path, &stream);
    if (!Record(L"FILE_STREAM", hr)) goto cleanup;
    hr = IMFByteStream_QueryInterface(stream, &IID_IMFAttributes, (void **)&attributes);
    if (!Record(L"STREAM_ATTRIBUTES", hr)) goto cleanup;
    hr = IMFAttributes_SetString(attributes, &MF_BYTESTREAM_CONTENT_TYPE, L"video/mp4");
    if (!Record(L"STREAM_MIME", hr)) goto cleanup;
    hr = create_resolver(&resolver);
    if (!Record(L"SOURCE_RESOLVER", hr)) goto cleanup;

    /* Apply the documented MIME hint to the original local ISO BMFF stream. */
    hr = IMFSourceResolver_CreateObjectFromByteStream(resolver, stream, NULL, MF_RESOLUTION_MEDIASOURCE,
                                                      NULL, &object_type, &object);
    if (SUCCEEDED(hr) && (object_type != MF_OBJECT_MEDIASOURCE || !object)) hr = E_UNEXPECTED;
    if (!Record(L"RESOLVE_MEDIA_SOURCE", hr)) goto cleanup;
    hr = IUnknown_QueryInterface(object, &IID_IMFMediaSource, (void **)&source);
    if (!Record(L"MEDIA_SOURCE", hr)) goto cleanup;
    hr = IMFMediaSource_CreatePresentationDescriptor(source, &descriptor);
    if (!Record(L"PRESENTATION_DESCRIPTOR", hr)) goto cleanup;
    hr = require(descriptor);
    Record(L"REQUIRE_PROTECTED_ENVIRONMENT", hr);
    if (hr == S_OK) Append(L"SOURCE_PROTECTION: REQUIRED\r\n");
    if (hr == S_FALSE) Append(L"SOURCE_PROTECTION: NOT_REQUIRED\r\n");

cleanup:
    if (descriptor) IMFPresentationDescriptor_Release(descriptor);
    if (source) {
        Record(L"SOURCE_SHUTDOWN", IMFMediaSource_Shutdown(source));
        IMFMediaSource_Release(source);
    }
    if (object) IUnknown_Release(object);
    if (resolver) IMFSourceResolver_Release(resolver);
    if (attributes) IMFAttributes_Release(attributes);
    if (stream) IMFByteStream_Release(stream);
}

static void InspectSelection(void)
{
    WCHAR root[] = {path[0], L':', L'\\', L'\0'};
    if (path[1] != L':' || path[2] != L'\\') {
        Record(L"LOCAL_FILE_REQUIRED", E_INVALIDARG);
        return;
    }
    UINT drive = GetDriveTypeW(root);
    if (drive != DRIVE_FIXED && drive != DRIVE_REMOVABLE && drive != DRIVE_CDROM) {
        Record(L"LOCAL_FILE_REQUIRED", E_INVALIDARG);
        return;
    }
    HMODULE platform = LoadLibraryExW(L"mfplat.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    HMODULE foundation = NULL;
    if (!platform) { Record(L"LOAD_MFPLAT", HRESULT_FROM_WIN32(GetLastError())); return; }
    foundation = LoadLibraryExW(L"mf.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!foundation) { Record(L"LOAD_MF", HRESULT_FROM_WIN32(GetLastError())); goto cleanup; }
    MFStartupFn startup = (MFStartupFn)GetProcAddress(platform, "MFStartup");
    MFShutdownFn shutdown = (MFShutdownFn)GetProcAddress(platform, "MFShutdown");
    if (!startup || !shutdown) { Record(L"MF_EXPORT", HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND)); goto cleanup; }
    if (!Record(L"MF_STARTUP", startup(MF_VERSION, MFSTARTUP_FULL))) goto cleanup;
    CheckKeySystem();
    CheckSource(platform, foundation);
    Record(L"MF_SHUTDOWN", shutdown());

cleanup:
    if (foundation) FreeLibrary(foundation);
    FreeLibrary(platform);
}

void WINAPI PlayReadyEntry(void)
{
    HRESULT hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    if (Record(L"COM_INIT", hr)) {
        picker.lStructSize = sizeof(picker);
        picker.lpstrTitle = L"Microsoft PlayReady 2.x 시험 파일 선택";
        picker.lpstrFilter = L"PlayReady 시험 파일 (*.ismv;*.mp4)\0*.ismv;*.mp4\0";
        picker.lpstrFile = path;
        picker.nMaxFile = ARRAYSIZE(path);
        picker.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
        if (GetOpenFileNameW(&picker)) InspectSelection();
        else {
            DWORD error = CommDlgExtendedError();
            CoUninitialize();
            if (!error) ExitProcess(0);
            Record(L"FILE_PICKER", (HRESULT)error);
            MessageBoxW(NULL, report, title, MB_OK | MB_ICONWARNING);
            ExitProcess(1);
        }
        CoUninitialize();
    }
    Append(L"\r\n지원 조회와 파일 인식 결과입니다. Ctrl+C로 복사할 수 있습니다.");
    MessageBoxW(NULL, report, title, MB_OK | MB_ICONINFORMATION);
    ExitProcess(0);
}
