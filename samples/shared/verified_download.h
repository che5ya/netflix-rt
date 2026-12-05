#ifndef NETFLIXRT_VERIFIED_DOWNLOAD_H
#define NETFLIXRT_VERIFIED_DOWNLOAD_H

/* Fetch only the fixture parts selected by the caller, then verify all assembled bytes. */
enum { FIXTURE_DOWNLOAD_MS = 60000 };

typedef struct {
    const WCHAR *path;
    DWORD bytes;
} FixturePart;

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
        Record(L"FIXTURE_HTTP_STATUS", (HRESULT)status);
        hr = HRESULT_FROM_WIN32(ERROR_BAD_NET_RESP);
        goto done;
    }

    DWORD received = 0;
    BYTE extra;
    for (;;) {
        if (GetTickCount() - started >= FIXTURE_DOWNLOAD_MS) {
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

static HRESULT DownloadFixture(const WCHAR *host, const TestFixture *fixture, const FixturePart *parts,
                               size_t part_count, BYTE *data)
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
    connection = WinHttpConnect(internet, host, INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!connection) goto winhttp_error;

    DWORD offset = 0;
    for (size_t i = 0; i < part_count; ++i) {
        if (parts[i].bytes > fixture->bytes - offset) { hr = E_UNEXPECTED; goto done; }
        hr = DownloadPart(connection, &parts[i], data + offset, started);
        if (FAILED(hr)) {
            Record(L"FIXTURE_FAILED_PART", (HRESULT)(i + 1));
            goto done;
        }
        offset += parts[i].bytes;
    }
    hr = offset == fixture->bytes ? VerifyFixtureBytes(fixture, data) : E_UNEXPECTED;
    goto done;

winhttp_error:
    hr = LastErrorCode();
done:
    if (connection) WinHttpCloseHandle(connection);
    WinHttpCloseHandle(internet);
    return hr;
}

#endif
