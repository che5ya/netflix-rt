#ifndef NETFLIXRT_EME81_H
#define NETFLIXRT_EME81_H

#include "../shared/content_protection.h"

/* These Windows 8.1 desktop interfaces are absent from the MinGW header.
   The IIDs and vtable order were checked against Microsoft's mfmediaengine.h. */
static const IID media_engine_eme_id = {
    0x50dc93e4, 0xba4f, 0x4275, {0xae, 0x66, 0x83, 0xe8, 0x36, 0xe5, 0x74, 0x69}
};
static const IID need_key_notify_id = {
    0x46a30204, 0xa696, 0x4b18, {0x88, 0x04, 0x24, 0x6b, 0x8f, 0x03, 0x1b, 0xb1}
};
typedef struct MediaEngineEme MediaEngineEme;
typedef struct {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(MediaEngineEme *, REFIID, void **);
    ULONG (STDMETHODCALLTYPE *AddRef)(MediaEngineEme *);
    ULONG (STDMETHODCALLTYPE *Release)(MediaEngineEme *);
    HRESULT (STDMETHODCALLTYPE *GetKeys)(MediaEngineEme *, IMFMediaKeys **);
    HRESULT (STDMETHODCALLTYPE *SetMediaKeys)(MediaEngineEme *, IMFMediaKeys *);
} MediaEngineEmeVtbl;
struct MediaEngineEme { const MediaEngineEmeVtbl *lpVtbl; };

typedef struct NeedKeyNotify NeedKeyNotify;
typedef struct {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(NeedKeyNotify *, REFIID, void **);
    ULONG (STDMETHODCALLTYPE *AddRef)(NeedKeyNotify *);
    ULONG (STDMETHODCALLTYPE *Release)(NeedKeyNotify *);
    void (STDMETHODCALLTYPE *NeedKey)(NeedKeyNotify *, const BYTE *, DWORD);
} NeedKeyNotifyVtbl;
struct NeedKeyNotify { const NeedKeyNotifyVtbl *lpVtbl; };

/* MF_MEDIA_ENGINE_PROTECTION_FLAGS from the Windows SDK mfmediaengine.h. */
enum { MEDIA_ENGINE_ENABLE_PROTECTED_CONTENT = 1, MEDIA_ENGINE_USE_PMP_FOR_ALL_CONTENT = 2 };

#endif
