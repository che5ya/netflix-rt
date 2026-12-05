#ifndef NETFLIXRT_FIXTURE_DOWNLOAD_H
#define NETFLIXRT_FIXTURE_DOWNLOAD_H

enum { CENC_BYTES = 30529, CENC_AUDIO_BYTES = 103667, CLEAR_BYTES = 2736495, FIXTURE_DOWNLOAD_MS = 60000 };
static const TestFixture tears_fixture = {
    L"FIXTURE_TEARS_OF_STEEL_CENC", CENC_BYTES, TRUE,
    {0x6a, 0x52, 0xf2, 0x59, 0x86, 0xa0, 0xcb, 0xa5, 0x2f, 0xc0, 0xda, 0xb8, 0xfb, 0xb6, 0x1e, 0x24,
     0x4e, 0x23, 0xcb, 0xde, 0xc0, 0x57, 0x85, 0x45, 0x74, 0x8f, 0x46, 0x90, 0xaf, 0x99, 0xf2, 0xf5}
};
static const TestFixture lady_washington_fixture = {
    L"FIXTURE_LADY_WASHINGTON_CLEAR", CLEAR_BYTES, FALSE,
    {0x8a, 0xe5, 0xba, 0x57, 0x9f, 0xd2, 0xc3, 0x3d, 0x88, 0x19, 0x90, 0x3c, 0x96, 0xe7, 0x2c, 0x72,
     0xd2, 0x1a, 0x58, 0xca, 0x12, 0x8c, 0x49, 0xa2, 0x0d, 0x49, 0x3d, 0x43, 0x21, 0x1a, 0x5e, 0x5c}
};
static const TestFixture tears_audio_fixture = {
    L"FIXTURE_TEARS_OF_STEEL_CENC_AUDIO", CENC_AUDIO_BYTES, TRUE,
    {0x7b, 0xc6, 0x29, 0x84, 0x5d, 0x06, 0xb9, 0x66, 0xfc, 0xbd, 0x5d, 0x83, 0x62, 0xa2, 0xe9, 0xac,
     0x34, 0x29, 0xea, 0xdb, 0xe1, 0xcb, 0xfb, 0x1a, 0x8e, 0x67, 0x98, 0x4a, 0xc6, 0x7c, 0x51, 0x25}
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

#define TEARS_AUDIO_REPRESENTATION L"/media/profficialsite/tearsofsteel_4k.ism/QualityLevels(128003)/"
static const FixturePart tears_audio_parts[] = {
    { TEARS_AUDIO_REPRESENTATION L"Fragments(aac_UND_2_128=i,format=mpd-time-csf)", 1818 },
    { TEARS_AUDIO_REPRESENTATION L"Fragments(aac_UND_2_128=0,format=mpd-time-csf)", 34271 },
    { TEARS_AUDIO_REPRESENTATION L"Fragments(aac_UND_2_128=20053333,format=mpd-time-csf)", 33600 },
    { TEARS_AUDIO_REPRESENTATION L"Fragments(aac_UND_2_128=40106666,format=mpd-time-csf)", 33978 }
};
#undef TEARS_AUDIO_REPRESENTATION

static const FixturePart lady_washington_parts[] = {
    { L"/microsoftarchive/msdn-code-gallery-microsoft/21cb9b6bc0da3b234c5854ecac449cb3bd261f29/"
      L"Official%20Windows%20Platform%20Sample/Windows%208.1%20Store%20app%20samples/"
      L"99866-Windows%208.1%20Store%20app%20samples/HTML%20media%20playback%20sample/"
      L"JavaScript/media/LadyWashington_MultiLang.mp4", CLEAR_BYTES }
};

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
