#ifndef NETFLIXRT_LICENSE_MESSAGE_H
#define NETFLIXRT_LICENSE_MESSAGE_H

#include <stdint.h>

typedef struct {
    const uint8_t *data;
    uint32_t bytes, stride;
} TextView;

static TextView View(const uint8_t *data, uint32_t bytes)
{
    TextView view = { data, bytes, 1 };
    if (bytes >= 2 && ((data[0] == 0xff && data[1] == 0xfe) || data[1] == 0)) view.stride = 2;
    return view;
}

static uint32_t Find(TextView view, uint32_t from, const char *token)
{
    uint32_t length = 0;
    while (token[length]) ++length;
    for (uint32_t i = from; i <= view.bytes && view.bytes - i >= length * view.stride; i += view.stride) {
        uint32_t j = 0;
        for (; j < length; ++j) {
            const uint8_t *unit = view.data + i + j * view.stride;
            if (unit[0] != (uint8_t)token[j] || (view.stride == 2 && unit[1])) break;
        }
        if (j == length) return i;
    }
    return view.bytes;
}

static int IsAcquireLicense(TextView view)
{
    if (Find(view, 0, "Envelope") == view.bytes) return 0;
    uint32_t tag = Find(view, 0, "<AcquireLicense");
    if (tag == view.bytes) tag = Find(view, 0, ":AcquireLicense");
    if (tag == view.bytes) return 0;
    uint32_t end = tag + (sizeof("<AcquireLicense") - 1) * view.stride;
    if (end >= view.bytes) return 0;
    uint8_t delimiter = view.data[end];
    return delimiter == ' ' || delimiter == '\t' || delimiter == '\r' || delimiter == '\n' ||
           delimiter == '>' || delimiter == '/';
}

static int FindWrappedChallenge(TextView view, uint32_t *first, uint32_t *characters)
{
    const char name[] = "<Challenge";
    uint32_t tag = Find(view, 0, name);
    if (tag == view.bytes) return 0;
    uint32_t after_name = tag + (sizeof(name) - 1) * view.stride;
    if (after_name >= view.bytes) return 0;
    uint8_t delimiter = view.data[after_name];
    if (delimiter != ' ' && delimiter != '\t' && delimiter != '\r' && delimiter != '\n' && delimiter != '>') return 0;
    uint32_t opening_end = Find(view, after_name, ">");
    if (opening_end == view.bytes) return 0;
    *first = opening_end + view.stride;
    uint32_t last = Find(view, *first, "</Challenge>");
    if (last == view.bytes || last <= *first) return 0;
    *characters = (last - *first) / view.stride;
    for (uint32_t i = *first; i < last; i += view.stride)
        if (view.stride == 2 && view.data[i + 1]) return 0;
    return 1;
}

#endif
