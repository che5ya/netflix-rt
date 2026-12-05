#ifndef NETFLIXRT_CENC_DOWNLOAD_H
#define NETFLIXRT_CENC_DOWNLOAD_H

enum { CENC_BYTES = 30529, CENC_DOWNLOAD_MS = 60000 };
static const ProtectedFixture tears_fixture = {
    L"FIXTURE_TEARS_OF_STEEL_CENC", CENC_BYTES,
    {0x6a, 0x52, 0xf2, 0x59, 0x86, 0xa0, 0xcb, 0xa5, 0x2f, 0xc0, 0xda, 0xb8, 0xfb, 0xb6, 0x1e, 0x24,
     0x4e, 0x23, 0xcb, 0xde, 0xc0, 0x57, 0x85, 0x45, 0x74, 0x8f, 0x46, 0x90, 0xaf, 0x99, 0xf2, 0xf5}
};

typedef struct {
    const WCHAR *path;
    DWORD bytes;
} FixturePart;

#define TEARS_REPRESENTATION L"/media/profficialsite/tearsofsteel_4k.ism/QualityLevels(970010)/"
static const FixturePart tears_parts[] = {
    { TEARS_REPRESENTATION L"Fragments(video=i,format=mpd-time-csf)", 1894 },
    { TEARS_REPRESENTATION L"Fragments(video=0,format=mpd-time-csf)", 7521 },
    { TEARS_REPRESENTATION L"Fragments(video=20000000,format=mpd-time-csf)", 6427 },
    { TEARS_REPRESENTATION L"Fragments(video=40000000,format=mpd-time-csf)", 14687 }
};
#undef TEARS_REPRESENTATION

static HRESULT DownloadPart(HINTERNET connection, const FixturePart *part, BYTE *data, DWORD started)
{
    HINTERNET request = WinHttpOpenRequest(connection, L"GET", part->path, NULL, WINHTTP_NO_REFERER,
                                           WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE | WINHTTP_FLAG_ESCAPE_DISABLE);
    if (!request) return LastErrorCode();
    HRESULT hr;
    DWORD disabled = WINHTTP_DISABLE_REDIRECTS | WINHTTP_DISABLE_COOKIES | WINHTTP_DISABLE_AUTHENTICATION;
    if (!WinHttpSetOption(request, WINHTTP_OPTION_DISABLE_FEATURE, &disabled, sizeof(disabled)) ||
        !WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
        !WinHttpReceiveResponse(request, NULL)) goto winhttp_error;

    DWORD status = 0, status_bytes = sizeof(status);
    if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &status, &status_bytes, WINHTTP_NO_HEADER_INDEX))
        goto winhttp_error;
    if (status != 200) {
        Record(L"CENC_HTTP_STATUS", (HRESULT)status);
        hr = HRESULT_FROM_WIN32(ERROR_BAD_NET_RESP);
        goto done;
    }

    DWORD received = 0;
    BYTE extra;
    for (;;) {
        if (GetTickCount() - started >= CENC_DOWNLOAD_MS) {
            hr = HRESULT_FROM_WIN32(ERROR_TIMEOUT);
            goto done;
        }
        DWORD read = 0, remaining = part->bytes - received;
        if (!WinHttpReadData(request, remaining ? data + received : &extra, remaining ? remaining : 1, &read))
            goto winhttp_error;
        if (!read || read > remaining) {
            hr = !read && !remaining ? S_OK : HRESULT_FROM_WIN32(ERROR_BAD_LENGTH);
            goto done;
        }
        received += read;
    }

winhttp_error:
    hr = LastErrorCode();
done:
    WinHttpCloseHandle(request);
    return hr;
}

static HRESULT DownloadFixture(BYTE *data)
{
    DWORD started = GetTickCount();
    HINTERNET connection = NULL;
    HINTERNET internet = WinHttpOpen(L"NetflixRT-PublicPlayReadyTest/1", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                     WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!internet) return LastErrorCode();
    HRESULT hr;
    DWORD protocols = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2;
    if (!WinHttpSetTimeouts(internet, 5000, 5000, 10000, 10000) ||
        !WinHttpSetOption(internet, WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols, sizeof(protocols))) goto winhttp_error;
    connection = WinHttpConnect(internet, L"test.playready.microsoft.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!connection) goto winhttp_error;

    DWORD offset = 0;
    for (size_t i = 0; i < ARRAYSIZE(tears_parts); ++i) {
        if (tears_parts[i].bytes > CENC_BYTES - offset) { hr = E_UNEXPECTED; goto done; }
        hr = DownloadPart(connection, &tears_parts[i], data + offset, started);
        if (FAILED(hr)) {
            Record(L"CENC_FAILED_PART", (HRESULT)(i + 1));
            goto done;
        }
        offset += tears_parts[i].bytes;
    }
    hr = offset == CENC_BYTES ? VerifyFixtureBytes(&tears_fixture, data) : E_UNEXPECTED;
    goto done;

winhttp_error:
    hr = LastErrorCode();
done:
    if (connection) WinHttpCloseHandle(connection);
    WinHttpCloseHandle(internet);
    return hr;
}

#endif
