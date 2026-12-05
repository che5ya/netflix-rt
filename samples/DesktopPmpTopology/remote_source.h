#ifndef NETFLIXRT_REMOTE_SOURCE_H
#define NETFLIXRT_REMOTE_SOURCE_H

/* IMFPMPHost and the remote-source attribute are from the Windows SDK mfidl.h. */
static const GUID remote_source_mode = {
    0xf4033ef4, 0x9bb3, 0x4378, {0x94, 0x1f, 0x85, 0xa0, 0x85, 0x6b, 0xc2, 0x44}
};
static const GUID pmp_service = {
    0x2f00c90c, 0xd2cf, 0x4278, {0x8b, 0x6a, 0xd0, 0x77, 0xfa, 0xc3, 0xa2, 0x5f}
};
static const IID pmp_host_id = {
    0xf70ca1a9, 0xfdc7, 0x4782, {0xb9, 0x94, 0xad, 0xff, 0xb1, 0xc9, 0x86, 0x06}
};

typedef struct PmpHost PmpHost;
typedef struct {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(PmpHost *, REFIID, void **);
    ULONG (STDMETHODCALLTYPE *AddRef)(PmpHost *);
    ULONG (STDMETHODCALLTYPE *Release)(PmpHost *);
    HRESULT (STDMETHODCALLTYPE *LockProcess)(PmpHost *);
    HRESULT (STDMETHODCALLTYPE *UnlockProcess)(PmpHost *);
    HRESULT (STDMETHODCALLTYPE *CreateObjectByCLSID)(PmpHost *, REFCLSID, IStream *, REFIID, void **);
} PmpHostVtbl;
struct PmpHost { const PmpHostVtbl *lpVtbl; };

typedef HRESULT (WINAPI *GetServiceFn)(IUnknown *, REFGUID, REFIID, void **);

static SRWLOCK resolve_lock = SRWLOCK_INIT;
static LONG resolve_refs = 1;
static BOOL accepting_resolve, resolve_complete;
static IStream *resolver_packet, *source_packet;
static HRESULT resolve_status;
static const WCHAR *resolve_stage;

static ULONG STDMETHODCALLTYPE ResolveAddRef(IMFAsyncCallback *self)
{
    (void)self;
    return (ULONG)InterlockedIncrement(&resolve_refs);
}

static ULONG STDMETHODCALLTYPE ResolveRelease(IMFAsyncCallback *self)
{
    (void)self;
    return (ULONG)InterlockedDecrement(&resolve_refs);
}

static HRESULT STDMETHODCALLTYPE ResolveQuery(IMFAsyncCallback *self, REFIID iid, void **object)
{
    if (!object) return E_POINTER;
    *object = NULL;
    if (!InlineIsEqualGUID(iid, &IID_IUnknown) && !InlineIsEqualGUID(iid, &IID_IMFAsyncCallback))
        return E_NOINTERFACE;
    *object = self;
    ResolveAddRef(self);
    return S_OK;
}

static HRESULT STDMETHODCALLTYPE ResolveParameters(IMFAsyncCallback *self, DWORD *flags, DWORD *queue)
{
    (void)self;
    (void)flags;
    (void)queue;
    return E_NOTIMPL;
}

static void DiscardPacket(IStream *packet, REFIID iid)
{
    if (!packet) return;
    IUnknown *object = NULL;
    if (SUCCEEDED(CoGetInterfaceAndReleaseStream(packet, iid, (void **)&object)) && object)
        IUnknown_Release(object);
}

static HRESULT STDMETHODCALLTYPE ResolveInvoke(IMFAsyncCallback *self, IMFAsyncResult *result)
{
    (void)self;
    AcquireSRWLockExclusive(&resolve_lock);
    IStream *resolver_stream = resolver_packet;
    resolver_packet = NULL;
    ReleaseSRWLockExclusive(&resolve_lock);
    if (!resolver_stream) return S_OK;

    IMFSourceResolver *resolver = NULL;
    IUnknown *object = NULL;
    IStream *source_stream = NULL;
    MF_OBJECT_TYPE type = MF_OBJECT_INVALID;
    const WCHAR *stage = L"UNMARSHAL_PMP_RESOLVER";
    HRESULT hr = CoGetInterfaceAndReleaseStream(resolver_stream, &IID_IMFSourceResolver, (void **)&resolver);
    if (SUCCEEDED(hr) && !resolver) hr = E_UNEXPECTED;
    if (SUCCEEDED(hr)) {
        stage = L"REMOTE_RESOLVE_MEDIA_SOURCE";
        hr = IMFSourceResolver_EndCreateObjectFromURL(resolver, result, &type, &object);
        if (SUCCEEDED(hr) && (type != MF_OBJECT_MEDIASOURCE || !object)) hr = E_UNEXPECTED;
        IMFSourceResolver_Release(resolver);
    }
    if (SUCCEEDED(hr)) {
        hr = CoMarshalInterThreadInterfaceInStream(&IID_IMFMediaSource, object, &source_stream);
        if (FAILED(hr)) stage = L"MARSHAL_PMP_SOURCE";
    }
    if (object) IUnknown_Release(object);

    AcquireSRWLockExclusive(&resolve_lock);
    if (accepting_resolve) {
        resolve_stage = stage;
        resolve_status = hr;
        resolve_complete = TRUE;
        source_packet = source_stream;
        source_stream = NULL;
    }
    ReleaseSRWLockExclusive(&resolve_lock);
    DiscardPacket(source_stream, &IID_IMFMediaSource);
    return S_OK;
}

static IMFAsyncCallbackVtbl resolve_vtable = {
    ResolveQuery, ResolveAddRef, ResolveRelease, ResolveParameters, ResolveInvoke
};
static IMFAsyncCallback resolve_callback = { &resolve_vtable };

static BOOL WaitForRemoteSource(IMFMediaSource **source, BOOL *completed)
{
    DWORD start = GetTickCount();
    while (!cancelled) {
        AcquireSRWLockExclusive(&resolve_lock);
        *completed = resolve_complete;
        IStream *packet = source_packet;
        source_packet = NULL;
        HRESULT hr = resolve_status;
        const WCHAR *stage = resolve_stage;
        ReleaseSRWLockExclusive(&resolve_lock);

        if (*completed) {
            if (!Record(stage, hr)) return FALSE;
            if (!packet) return Record(L"UNMARSHAL_PMP_SOURCE", E_UNEXPECTED);
            hr = CoGetInterfaceAndReleaseStream(packet, &IID_IMFMediaSource, (void **)source);
            return Record(L"UNMARSHAL_PMP_SOURCE", SUCCEEDED(hr) && !*source ? E_UNEXPECTED : hr);
        }
        if (GetTickCount() - start >= 30000) return Record(L"WAIT_PMP_SOURCE", HRESULT_FROM_WIN32(ERROR_TIMEOUT));
        if (!Require(L"PMP_SOURCE_MESSAGE_WAIT", PumpMessages(50))) return FALSE;
    }
    return Record(L"WAIT_PMP_SOURCE", HRESULT_FROM_WIN32(ERROR_CANCELLED));
}

static BOOL ResolveRemoteSource(HMODULE foundation, IMFMediaSession *session, const WCHAR *path, IMFMediaSource **source)
{
    GetServiceFn get_service = (GetServiceFn)GetProcAddress(foundation, "MFGetService");
    if (!get_service) return Record(L"GET_PMP_HOST_EXPORT", HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND));

    PmpHost *host = NULL;
    IMFSourceResolver *resolver = NULL;
    IUnknown *cookie = NULL;
    BOOL ok = FALSE, completed = FALSE, begun = FALSE;
    HRESULT hr = get_service((IUnknown *)session, &pmp_service, &pmp_host_id, (void **)&host);
    if (!Record(L"GET_PMP_HOST", SUCCEEDED(hr) && !host ? E_UNEXPECTED : hr)) goto done;
    hr = host->lpVtbl->CreateObjectByCLSID(host, &CLSID_MFSourceResolver, NULL, &IID_IMFSourceResolver,
                                          (void **)&resolver);
    if (!Record(L"CREATE_PMP_RESOLVER", SUCCEEDED(hr) && !resolver ? E_UNEXPECTED : hr)) goto done;

    IStream *packet = NULL;
    hr = CoMarshalInterThreadInterfaceInStream(&IID_IMFSourceResolver, (IUnknown *)resolver, &packet);
    if (!Require(L"MARSHAL_PMP_RESOLVER", SUCCEEDED(hr) && !packet ? E_UNEXPECTED : hr)) goto done;
    AcquireSRWLockExclusive(&resolve_lock);
    accepting_resolve = TRUE;
    resolve_complete = FALSE;
    resolver_packet = packet;
    ReleaseSRWLockExclusive(&resolve_lock);
    hr = IMFSourceResolver_BeginCreateObjectFromURL(resolver, path, MF_RESOLUTION_MEDIASOURCE, NULL,
                                                    &cookie, &resolve_callback, NULL);
    begun = Record(L"BEGIN_PMP_RESOLVE", hr);
    if (begun) ok = WaitForRemoteSource(source, &completed);

done:
    AcquireSRWLockExclusive(&resolve_lock);
    accepting_resolve = FALSE;
    IStream *unused_resolver = resolver_packet, *unused_source = source_packet;
    resolver_packet = NULL;
    source_packet = NULL;
    ReleaseSRWLockExclusive(&resolve_lock);
    if (begun && !completed && cookie)
        Record(L"CANCEL_PMP_RESOLVE", IMFSourceResolver_CancelObjectCreation(resolver, cookie));
    DiscardPacket(unused_resolver, &IID_IMFSourceResolver);
    DiscardPacket(unused_source, &IID_IMFMediaSource);
    if (cookie) IUnknown_Release(cookie);
    if (resolver) IMFSourceResolver_Release(resolver);
    if (host) host->lpVtbl->Release(host);
    return ok;
}

#endif
