#ifndef NETFLIXRT_FIXTURE_DOWNLOAD_H
#define NETFLIXRT_FIXTURE_DOWNLOAD_H

#include "../shared/verified_download.h"

enum { CENC_BYTES = 30529, CENC_AUDIO_BYTES = 103667, CLEAR_BYTES = 2736495 };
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

#endif
