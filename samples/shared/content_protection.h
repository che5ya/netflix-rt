#ifndef NETFLIXRT_CONTENT_PROTECTION_H
#define NETFLIXRT_CONTENT_PROTECTION_H

/* IMFContentProtectionManager ABI from the Windows SDK mfidl.h. */
static const IID protection_manager_id = {
    0xacf92459, 0x6a61, 0x42bd, {0xb5, 0x7c, 0xb4, 0x3e, 0x51, 0x20, 0x3c, 0xb0}
};

typedef struct ProtectionManager ProtectionManager;
typedef struct {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(ProtectionManager *, REFIID, void **);
    ULONG (STDMETHODCALLTYPE *AddRef)(ProtectionManager *);
    ULONG (STDMETHODCALLTYPE *Release)(ProtectionManager *);
    HRESULT (STDMETHODCALLTYPE *BeginEnableContent)(ProtectionManager *, IMFActivate *, IMFTopology *,
                                                    IMFAsyncCallback *, IUnknown *);
    HRESULT (STDMETHODCALLTYPE *EndEnableContent)(ProtectionManager *, IMFAsyncResult *);
} ProtectionManagerVtbl;
struct ProtectionManager { const ProtectionManagerVtbl *lpVtbl; };

#endif
