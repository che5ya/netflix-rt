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

typedef struct {
    IMFAsyncCallback callback;
    LONG refs;
    SRWLOCK lock;
    BOOL accepting, complete;
    IStream *resolver_packet, *source_packet;
    HRESULT status;
    const WCHAR *stage;
} ResolveRequest;

static ULONG STDMETHODCALLTYPE ResolveAddRef(IMFAsyncCallback *self)
{
    ResolveRequest *request = (ResolveRequest *)self;
    return (ULONG)InterlockedIncrement(&request->refs);
}

static ULONG STDMETHODCALLTYPE ResolveRelease(IMFAsyncCallback *self)
{
    ResolveRequest *request = (ResolveRequest *)self;
    ULONG refs = (ULONG)InterlockedDecrement(&request->refs);
    if (!refs) HeapFree(GetProcessHeap(), 0, request);
    return refs;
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
    ResolveRequest *request = (ResolveRequest *)self;
    AcquireSRWLockExclusive(&request->lock);
    IStream *resolver_stream = request->resolver_packet;
    request->resolver_packet = NULL;
    ReleaseSRWLockExclusive(&request->lock);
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

    AcquireSRWLockExclusive(&request->lock);
    if (request->accepting) {
        request->stage = stage;
        request->status = hr;
        request->complete = TRUE;
        request->source_packet = source_stream;
        source_stream = NULL;
    }
    ReleaseSRWLockExclusive(&request->lock);
    DiscardPacket(source_stream, &IID_IMFMediaSource);
    return S_OK;
}

static IMFAsyncCallbackVtbl resolve_vtable = {
    ResolveQuery, ResolveAddRef, ResolveRelease, ResolveParameters, ResolveInvoke
};

static BOOL WaitForRemoteSource(ResolveRequest *request, IMFMediaSource **source, BOOL *completed)
{
    DWORD start = GetTickCount();
    while (!cancelled) {
        AcquireSRWLockExclusive(&request->lock);
        *completed = request->complete;
        IStream *packet = request->source_packet;
        request->source_packet = NULL;
        HRESULT hr = request->status;
        const WCHAR *stage = request->stage;
        ReleaseSRWLockExclusive(&request->lock);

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
    ResolveRequest *request = NULL;
    BOOL ok = FALSE, completed = FALSE, begun = FALSE;
    HRESULT hr = get_service((IUnknown *)session, &pmp_service, &pmp_host_id, (void **)&host);
    if (!Record(L"GET_PMP_HOST", SUCCEEDED(hr) && !host ? E_UNEXPECTED : hr)) goto done;
    hr = host->lpVtbl->CreateObjectByCLSID(host, &CLSID_MFSourceResolver, NULL, &IID_IMFSourceResolver,
                                          (void **)&resolver);
    if (!Record(L"CREATE_PMP_RESOLVER", SUCCEEDED(hr) && !resolver ? E_UNEXPECTED : hr)) goto done;

    request = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(*request));
    if (!Require(L"PMP_RESOLVE_REQUEST", request ? S_OK : E_OUTOFMEMORY)) goto done;
    request->callback.lpVtbl = &resolve_vtable;
    request->refs = 1;
    InitializeSRWLock(&request->lock);
    hr = CoMarshalInterThreadInterfaceInStream(&IID_IMFSourceResolver, (IUnknown *)resolver,
                                               &request->resolver_packet);
    if (!Require(L"MARSHAL_PMP_RESOLVER", SUCCEEDED(hr) && !request->resolver_packet ? E_UNEXPECTED : hr))
        goto done;
    request->accepting = TRUE;
    hr = IMFSourceResolver_BeginCreateObjectFromURL(resolver, path, MF_RESOLUTION_MEDIASOURCE, NULL,
                                                    &cookie, &request->callback, NULL);
    begun = Record(L"BEGIN_PMP_RESOLVE", hr);
    if (begun) ok = WaitForRemoteSource(request, source, &completed);

done:
    if (request) {
        AcquireSRWLockExclusive(&request->lock);
        request->accepting = FALSE;
        IStream *unused_resolver = request->resolver_packet, *unused_source = request->source_packet;
        request->resolver_packet = NULL;
        request->source_packet = NULL;
        ReleaseSRWLockExclusive(&request->lock);
        if (begun && !completed && cookie)
            Record(L"CANCEL_PMP_RESOLVE", IMFSourceResolver_CancelObjectCreation(resolver, cookie));
        DiscardPacket(unused_resolver, &IID_IMFSourceResolver);
        DiscardPacket(unused_source, &IID_IMFMediaSource);
        IMFAsyncCallback_Release(&request->callback);
    }
    if (cookie) IUnknown_Release(cookie);
    if (resolver) IMFSourceResolver_Release(resolver);
    if (host) host->lpVtbl->Release(host);
    return ok;
}

#endif
