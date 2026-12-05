#ifndef NETFLIXRT_TEARS_VIDEO_FIXTURE_H
#define NETFLIXRT_TEARS_VIDEO_FIXTURE_H

enum { CENC_BYTES = 30529 };
static const TestFixture tears_fixture = {
    L"FIXTURE_TEARS_OF_STEEL_CENC", CENC_BYTES, TRUE,
    {0x6a, 0x52, 0xf2, 0x59, 0x86, 0xa0, 0xcb, 0xa5, 0x2f, 0xc0, 0xda, 0xb8, 0xfb, 0xb6, 0x1e, 0x24,
     0x4e, 0x23, 0xcb, 0xde, 0xc0, 0x57, 0x85, 0x45, 0x74, 0x8f, 0x46, 0x90, 0xaf, 0x99, 0xf2, 0xf5}
};

#define TEARS_REPRESENTATION L"/media/profficialsite/tearsofsteel_4k.ism/QualityLevels(970010)/"
static const FixturePart tears_parts[] = {
    { TEARS_REPRESENTATION L"Fragments(video=i,format=mpd-time-csf)", 1894 },
    { TEARS_REPRESENTATION L"Fragments(video=0,format=mpd-time-csf)", 7521 },
    { TEARS_REPRESENTATION L"Fragments(video=20000000,format=mpd-time-csf)", 6427 },
    { TEARS_REPRESENTATION L"Fragments(video=40000000,format=mpd-time-csf)", 14687 }
};
#undef TEARS_REPRESENTATION

#endif
