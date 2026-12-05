#ifndef NETFLIXRT_PROTECTED_FIXTURE_H
#define NETFLIXRT_PROTECTED_FIXTURE_H

/* The caller provides Record, Require and LastErrorCode for its diagnostic report. */
typedef struct {
    const WCHAR *stage;
    DWORD bytes;
    BOOL protected_content;
    BYTE sha256[32];
} TestFixture;

static const TestFixture speedway_fixture = {
    L"FIXTURE_SUPERSPEEDWAY", 5522519, TRUE,
    {0x7a, 0x7a, 0x9b, 0x73, 0x84, 0xcd, 0x71, 0x07, 0xcc, 0xac, 0x2d, 0xf6, 0x2c, 0x0c, 0x99, 0xbd,
     0x3d, 0xcf, 0x3a, 0xfd, 0x73, 0xba, 0xf2, 0xf8, 0xaf, 0xc5, 0xbf, 0x99, 0x61, 0x0c, 0xf6, 0x9d}
};

typedef HRESULT (WINAPI *CreateFileStreamFn)(MF_FILE_ACCESSMODE, MF_FILE_OPENMODE, MF_FILE_FLAGS, LPCWSTR,
                                             IMFByteStream **);
typedef HRESULT (WINAPI *CreateResolverFn)(IMFSourceResolver **);
typedef HRESULT (WINAPI *RequireProtectedFn)(IMFPresentationDescriptor *);

static BOOL CheckFixtureProtection(RequireProtectedFn require_protected, IMFPresentationDescriptor *descriptor,
                                   BOOL protected_content, const WCHAR *stage)
{
    HRESULT hr = require_protected(descriptor);
    if (FAILED(hr)) return Record(stage, hr);
    HRESULT expected = protected_content ? S_OK : S_FALSE;
    return Record(stage, hr == expected ? S_OK : E_UNEXPECTED);
}

static HRESULT VerifyFixtureBytes(const TestFixture *fixture, const BYTE *data)
{
    BYTE actual[sizeof(fixture->sha256)];
    DWORD actual_bytes = sizeof(actual);
    if (!CryptHashCertificate2(L"SHA256", 0, NULL, data, fixture->bytes, actual, &actual_bytes))
        return LastErrorCode();
    if (actual_bytes != sizeof(actual)) return E_INVALIDARG;
    for (DWORD i = 0; i < actual_bytes; ++i) if (actual[i] != fixture->sha256[i]) return E_INVALIDARG;
    return S_OK;
}

static HRESULT VerifyFixture(IMFByteStream *stream, HANDLE heap, const TestFixture *const *allowed,
                             size_t allowed_count, const TestFixture **verified)
{
    QWORD bytes = 0;
    HRESULT hr = IMFByteStream_GetLength(stream, &bytes);
    if (FAILED(hr)) return hr;
    const TestFixture *fixture = NULL;
    for (size_t i = 0; i < allowed_count; ++i) {
        if (bytes == allowed[i]->bytes) { fixture = allowed[i]; break; }
    }
    if (!fixture) return E_INVALIDARG;
    BYTE *data = HeapAlloc(heap, 0, fixture->bytes);
    if (!data) return E_OUTOFMEMORY;
    for (ULONG offset = 0; offset < fixture->bytes;) {
        ULONG remaining = fixture->bytes - offset, read = 0;
        hr = IMFByteStream_Read(stream, data + offset, remaining, &read);
        if (FAILED(hr)) goto done;
        if (!read || read > remaining) { hr = E_INVALIDARG; goto done; }
        offset += read;
    }
    hr = VerifyFixtureBytes(fixture, data);
    if (SUCCEEDED(hr)) hr = IMFByteStream_SetCurrentPosition(stream, 0);
    if (SUCCEEDED(hr)) *verified = fixture;

done:
    HeapFree(heap, 0, data);
    return hr;
}

static BOOL OpenVerifiedFixture(HMODULE platform, const WCHAR *path, HANDLE heap,
                                const TestFixture *const *allowed, size_t allowed_count,
                                IMFByteStream **stream, const TestFixture **verified)
{
    WCHAR root[] = {path[0], L':', L'\\', L'\0'};
    if (path[1] != L':' || path[2] != L'\\') return Record(L"LOCAL_FIXTURE", E_INVALIDARG);
    UINT drive = GetDriveTypeW(root);
    if (drive != DRIVE_FIXED && drive != DRIVE_REMOVABLE && drive != DRIVE_CDROM)
        return Record(L"LOCAL_FIXTURE", E_INVALIDARG);

    CreateFileStreamFn create_file = (CreateFileStreamFn)GetProcAddress(platform, "MFCreateFile");
    if (!create_file) return Record(L"FILE_STREAM_EXPORT", HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND));

    IMFByteStream *opened = NULL;
    HRESULT hr = create_file(MF_ACCESSMODE_READ, MF_OPENMODE_FAIL_IF_NOT_EXIST, MF_FILEFLAGS_NONE, path, &opened);
    if (!Record(L"FILE_STREAM", hr)) return FALSE;
    if (!Record(L"VERIFY_MICROSOFT_FIXTURE", VerifyFixture(opened, heap, allowed, allowed_count, verified))) {
        IMFByteStream_Release(opened);
        return FALSE;
    }
    Record((*verified)->stage, S_OK);
    *stream = opened;
    return TRUE;
}

static BOOL ResolveFixture(HMODULE platform, HMODULE foundation, const WCHAR *path, HANDLE heap,
                           const TestFixture *const *allowed, size_t allowed_count,
                           IMFMediaSource **source, const TestFixture **verified)
{
    CreateResolverFn create_resolver = (CreateResolverFn)GetProcAddress(platform, "MFCreateSourceResolver");
    RequireProtectedFn require_protected = (RequireProtectedFn)GetProcAddress(foundation, "MFRequireProtectedEnvironment");
    if (!create_resolver || !require_protected)
        return Record(L"MEDIA_SOURCE_EXPORT", HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND));

    BOOL result = FALSE;
    IMFByteStream *stream = NULL;
    IMFAttributes *attributes = NULL;
    IMFSourceResolver *resolver = NULL;
    IMFMediaSource *candidate = NULL;
    IMFPresentationDescriptor *descriptor = NULL;
    IUnknown *object = NULL;
    MF_OBJECT_TYPE type = MF_OBJECT_INVALID;
    const TestFixture *fixture = NULL;

    if (!OpenVerifiedFixture(platform, path, heap, allowed, allowed_count, &stream, &fixture)) goto done;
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
    const WCHAR *stage = fixture->protected_content ? L"REQUIRE_PROTECTED_ENVIRONMENT" : L"VERIFY_CLEAR_SOURCE";
    if (!CheckFixtureProtection(require_protected, descriptor, fixture->protected_content, stage)) goto done;
    *source = candidate;
    if (verified) *verified = fixture;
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

#endif
