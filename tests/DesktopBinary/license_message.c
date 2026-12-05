#include <assert.h>
#include <string.h>
#include "../../samples/DesktopLicense/message.h"

static TextView Utf8(const char *text)
{
    return View((const uint8_t *)text, (uint32_t)strlen(text));
}

static TextView Utf16(const char *text, uint8_t *buffer, size_t capacity)
{
    size_t length = strlen(text);
    assert(length * 2 + 2 <= capacity);
    buffer[0] = 0xff;
    buffer[1] = 0xfe;
    for (size_t i = 0; i < length; ++i) {
        buffer[2 + i * 2] = (uint8_t)text[i];
        buffer[3 + i * 2] = 0;
    }
    return View(buffer, (uint32_t)(length * 2 + 2));
}

int main(void)
{
    const char *soap = "<s:Envelope><s:Body><AcquireLicense xmlns=\"urn:test\"/></s:Body></s:Envelope>";
    const char *wrapped = "<PlayReadyKeyMessage><Challenge encoding=\"base64encoded\">QUJD</Challenge></PlayReadyKeyMessage>";
    uint8_t buffer[256];
    uint32_t first, count;
    assert(IsAcquireLicense(Utf8(soap)));
    assert(IsAcquireLicense(Utf16(soap, buffer, sizeof(buffer))));
    assert(!IsAcquireLicense(Utf8("<Envelope><Individualize/></Envelope>")));
    assert(!IsAcquireLicense(Utf8("<Envelope><AcquireLicenseResponse/></Envelope>")));
    assert(FindWrappedChallenge(Utf8(wrapped), &first, &count) && count == 4);
    assert(!memcmp(wrapped + first, "QUJD", count));
    assert(FindWrappedChallenge(Utf16(wrapped, buffer, sizeof(buffer)), &first, &count) && count == 4);
    assert(buffer[first] == 'Q' && buffer[first + 6] == 'D');
    assert(!FindWrappedChallenge(Utf8("<ChallengeOther>QUJD</Challenge>"), &first, &count));
    assert(!FindWrappedChallenge(Utf8("<Challenge>QUJD"), &first, &count));
}
