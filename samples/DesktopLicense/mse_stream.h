#ifndef NETFLIXRT_MSE_STREAM_H
#define NETFLIXRT_MSE_STREAM_H

/* MF_MSE_CALLBACK from the Windows SDK mfmediaengine.h. */
static const GUID mse_callback_attribute = {
    0x9063a7c0, 0x42c5, 0x4ffd, {0xa8, 0xa8, 0x6f, 0xcf, 0x9e, 0xa3, 0xd0, 0x0c}
};

static void NotifyMse(BOOL *ready, HRESULT failure)
{
    EnterCriticalSection(&notify_lock);
    if (accepting_events) {
        if (ready) *ready = TRUE;
        if (FAILED(failure) && SUCCEEDED(pending.failure)) pending.failure = failure;
        SetEvent(notify_event);
    }
    LeaveCriticalSection(&notify_lock);
}

static HRESULT STDMETHODCALLTYPE MseQuery(IMFMediaSourceExtensionNotify *self, REFIID iid, void **object)
{
    return QueryCallback(self, iid, &IID_IMFMediaSourceExtensionNotify, object);
}

static ULONG STDMETHODCALLTYPE MseAddRef(IMFMediaSourceExtensionNotify *self)
{
    (void)self;
    return (ULONG)InterlockedIncrement(&callback_refs);
}

static ULONG STDMETHODCALLTYPE MseRelease(IMFMediaSourceExtensionNotify *self)
{
    (void)self;
    return (ULONG)InterlockedDecrement(&callback_refs);
}

static void STDMETHODCALLTYPE MseOpen(IMFMediaSourceExtensionNotify *self)
{
    (void)self;
    NotifyMse(&mse_open, S_OK);
}

static void STDMETHODCALLTYPE MseEnded(IMFMediaSourceExtensionNotify *self)
{
    (void)self;
}

static void STDMETHODCALLTYPE MseClose(IMFMediaSourceExtensionNotify *self)
{
    (void)self;
    NotifyMse(NULL, MF_E_SHUTDOWN);
}

static IMFMediaSourceExtensionNotifyVtbl mse_vtable = {
    MseQuery, MseAddRef, MseRelease, MseOpen, MseEnded, MseClose
};
static IMFMediaSourceExtensionNotify mse_notify = { &mse_vtable };

static HRESULT STDMETHODCALLTYPE BufferQuery(IMFSourceBufferNotify *self, REFIID iid, void **object)
{
    return QueryCallback(self, iid, &IID_IMFSourceBufferNotify, object);
}

static ULONG STDMETHODCALLTYPE BufferAddRef(IMFSourceBufferNotify *self)
{
    (void)self;
    return (ULONG)InterlockedIncrement(&callback_refs);
}

static ULONG STDMETHODCALLTYPE BufferRelease(IMFSourceBufferNotify *self)
{
    (void)self;
    return (ULONG)InterlockedDecrement(&callback_refs);
}

static void STDMETHODCALLTYPE BufferUpdate(IMFSourceBufferNotify *self)
{
    (void)self;
}

static void STDMETHODCALLTYPE BufferAbort(IMFSourceBufferNotify *self)
{
    (void)self;
    NotifyMse(NULL, E_ABORT);
}

static void STDMETHODCALLTYPE BufferError(IMFSourceBufferNotify *self, HRESULT hr)
{
    (void)self;
    NotifyMse(NULL, FAILED(hr) ? hr : E_FAIL);
}

static void STDMETHODCALLTYPE BufferEnd(IMFSourceBufferNotify *self)
{
    (void)self;
    NotifyMse(&mse_update_end, S_OK);
}

static IMFSourceBufferNotifyVtbl buffer_vtable = {
    BufferQuery, BufferAddRef, BufferRelease, BufferUpdate, BufferAbort, BufferError, BufferUpdate, BufferEnd
};
static IMFSourceBufferNotify buffer_notify = { &buffer_vtable };

static BOOL CreateMseSource(HMODULE platform, IMFMediaEngineClassFactoryEx *factory, IMFMediaSourceExtension **mse)
{
    CreateAttributesFn create_attributes = (CreateAttributesFn)GetProcAddress(platform, "MFCreateAttributes");
    if (!create_attributes) return Record(L"MSE_ATTRIBUTES_EXPORT", HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND));
    IMFAttributes *config = NULL;
    if (!Require(L"MSE_ATTRIBUTES", create_attributes(&config, 1))) return FALSE;
    BOOL ok = Require(L"MSE_CALLBACK", IMFAttributes_SetUnknown(config, &mse_callback_attribute,
                                                               (IUnknown *)&mse_notify));
    if (ok) {
        HRESULT hr = IMFMediaEngineClassFactoryEx_CreateMediaSourceExtension(factory, 0, config, mse);
        ok = Record(L"CREATE_MSE_SOURCE", SUCCEEDED(hr) && !*mse ? E_UNEXPECTED : hr);
    }
    IMFAttributes_Release(config);
    return ok;
}

static BOOL AppendCencFragments(IMFMediaSourceExtension *mse, const BYTE *data, NotifyResult *result)
{
    BSTR type = SysAllocString(L"video/mp4; codecs=\"avc1.640015\"");
    if (!type) return Record(L"MSE_VIDEO_TYPE", E_OUTOFMEMORY);
    IMFSourceBuffer *buffer = NULL;
    HRESULT hr = IMFMediaSourceExtension_AddSourceBuffer(mse, type, &buffer_notify, &buffer);
    SysFreeString(type);
    if (!Record(L"MSE_ADD_VIDEO_BUFFER", SUCCEEDED(hr) && !buffer ? E_UNEXPECTED : hr)) return FALSE;

    BOOL ok = FALSE;
    DWORD offset = 0;
    for (size_t i = 0; i < ARRAYSIZE(tears_parts); ++i) {
        DWORD bytes = tears_parts[i].bytes;
        if (bytes > CENC_BYTES - offset) { Record(L"MSE_FRAGMENT_SIZE", E_UNEXPECTED); goto done; }
        EnterCriticalSection(&notify_lock);
        mse_update_end = FALSE;
        LeaveCriticalSection(&notify_lock);
        if (!Record(i ? L"MSE_APPEND_MEDIA_FRAGMENT" : L"MSE_APPEND_INITIALIZATION",
                    IMFSourceBuffer_Append(buffer, data + offset, bytes))) goto done;
        if (!WaitForCdm(L"MSE_WAIT_UPDATE_END", WAIT_MSE_UPDATE, result)) goto done;
        offset += bytes;
    }
    ok = Record(L"MSE_FRAGMENTS_READY", offset == CENC_BYTES ? S_OK : E_UNEXPECTED);

done:
    IMFSourceBuffer_Release(buffer);
    return ok;
}

#endif
