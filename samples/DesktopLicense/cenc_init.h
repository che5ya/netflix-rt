#ifndef NETFLIXRT_LICENSE_CENC_INIT_H
#define NETFLIXRT_LICENSE_CENC_INIT_H

enum { TEARS_INIT_BYTES = 1894, TEARS_PSSH_OFFSET = 1002, TEARS_PSSH_BYTES = 892 };
_Static_assert(TEARS_PSSH_OFFSET + TEARS_PSSH_BYTES <= TEARS_INIT_BYTES, "PSSH must fit in the verified segment");

static const TestFixture tears_video_init = {
    L"DOWNLOAD_VERIFIED_CENC_INIT", TEARS_INIT_BYTES, TRUE,
    {0x2f, 0xa9, 0x5b, 0x2d, 0x4e, 0x8f, 0xc3, 0x25, 0x76, 0xe2, 0x73, 0xf6, 0xa4, 0x6d, 0x6f, 0x82,
     0x48, 0xe6, 0xb5, 0x58, 0xa0, 0xc2, 0xd5, 0x7e, 0xd7, 0x12, 0x39, 0xb3, 0xe1, 0xef, 0x45, 0xcc}
};

static const FixturePart tears_video_init_parts[] = {
    { L"/media/profficialsite/tearsofsteel_4k.ism/QualityLevels(970010)/Fragments(video=i,format=mpd-time-csf)",
      TEARS_INIT_BYTES }
};

#endif
