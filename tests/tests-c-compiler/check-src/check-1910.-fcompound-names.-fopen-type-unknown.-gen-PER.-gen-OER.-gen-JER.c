/*
 * An unknown CHOICE alternative and an output callback that fails
 * (1910-choice-unknown-failed-result-OK). The callback fails at its n-th
 * call, for every n until the encoder succeeds without reaching it. Every
 * failing n must give encoded == -1, the failed type, and a structure_ptr
 * which is NULL or inside the application's value.
 *
 * Pick ::= CHOICE { a NULL, b INTEGER, ..., c OCTET STRING } holds here the
 * alternative of a later version: context tag 3, the extension addition
 * number 1, forty octets. Forty octets do not fit the PER output buffer, so
 * the callback is called while they are written.
 *
 * The expected octets: X.690 8.1 (identifier 0x83, length 0x28); X.696 20.1
 * (tag 0x83, then the open type: length 0x28 and the octets); X.691 23.8
 * (extension bit 1, the addition number 1 as a normally small whole number
 * 0000001, 11.6, together 0x81, then the open type field: length 0x28 and the
 * octets, 11.2). JSON and XML are written as they were received.
 */
#undef  NDEBUG
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include <jer_encoder.h>
#include "Pick.h"

#define A10 "AAAAAAAAAA"
#define A40 A10 A10 A10 A10

struct sink {
    unsigned char buf[256];
    size_t len;
    int calls;
    int fail_at;    /* 0: never */
};

static int
sink_cb(const void *data, size_t size, void *key) {
    struct sink *s = key;

    s->calls++;
    if(s->calls == s->fail_at) return -1;
    assert(size <= sizeof(s->buf) - s->len);
    if(size) memcpy(s->buf + s->len, data, size);
    s->len += size;
    return 0;
}

static asn_enc_rval_t
encode(enum asn_transfer_syntax how, const asn_TYPE_descriptor_t *td,
       const void *value, struct sink *s) {
    switch(how) {
    case ATS_DER:
        return der_encode(td, value, sink_cb, s);
    case ATS_CANONICAL_OER:
        return oer_encode(td, value, sink_cb, s);
    case ATS_UNALIGNED_CANONICAL_PER:
        return uper_encode(td, 0, value, sink_cb, s);
    case ATS_ALIGNED_CANONICAL_PER:
        return aper_encode(td, 0, value, sink_cb, s);
    case ATS_CANONICAL_XER:
        return xer_encode(td, value, XER_F_CANONICAL, sink_cb, s);
    case ATS_JER_MINIFIED:
        return jer_encode(td, value, JER_F_MINIFIED, sink_cb, s);
    default:
        assert(!"syntax");
    }
    return der_encode(td, value, sink_cb, s);
}

/*
 * The encoder of the codec (through_asn_encode 0) or asn_encode(). value has
 * size octets: where structure_ptr may point.
 */
static void
fail_every_call(enum asn_transfer_syntax how, int through_asn_encode,
                const asn_TYPE_descriptor_t *td, const void *value,
                size_t size, const void *want, size_t want_len) {
    static struct sink s;
    int n;

    for(n = 1;; n++) {
        asn_enc_rval_t er;

        s.len = 0;
        s.calls = 0;
        s.fail_at = n;
        errno = 0;
        if(through_asn_encode) {
            er = asn_encode(0, how, td, value, sink_cb, &s);
        } else {
            er = encode(how, td, value, &s);
        }
        if(s.calls < n) {
            /* The callback did not get as far as its failing call */
            assert(er.encoded >= 0);
            assert(s.len == want_len);
            assert(memcmp(s.buf, want, want_len) == 0);
            break;
        }
        assert(er.encoded == -1);
        if(through_asn_encode) {
            assert(errno == EIO);
        } else {
            const char *p = er.structure_ptr;
            assert(er.failed_type);
            assert(strlen(er.failed_type->name) > 0);
            assert(!p || (p >= (const char *)value
                          && p < (const char *)value + size));
        }
    }
    assert(n > 1);
}

static void
check(enum asn_transfer_syntax how, const asn_TYPE_descriptor_t *td,
      const void *value, size_t size, const void *want, size_t want_len) {
    fprintf(stderr, "%s, syntax %d, %d octets\n", td->name, (int)how,
            (int)want_len);
    fail_every_call(how, 0, td, value, size, want, want_len);
    fail_every_call(how, 1, td, value, size, want, want_len);
}

static Pick_t pick;

static void
set_unknown(asn_int_t codec, const char *octets, size_t size) {
    static uint8_t buf[128];

    assert(size <= sizeof(buf));
    memcpy(buf, octets, size);
    memset(&pick, 0, sizeof(pick));
    pick.present = Pick_PR_unknown;
    pick.choice.unknown.codec = codec;
    pick.choice.unknown.index = 1;
    pick.choice.unknown.raw.buf = buf;
    pick.choice.unknown.raw.size = size;
}

/* The CHOICE, and the unknown alternative on its own */
#define BOTH(how, want_choice, want_alone) do {                             \
        check(how, &asn_DEF_Pick, &pick, sizeof(pick),                      \
              want_choice, sizeof(want_choice) - 1);                        \
        check(how, &asn_DEF_CHOICE_unknown, &pick.choice.unknown,           \
              sizeof(pick.choice.unknown),                                  \
              want_alone, sizeof(want_alone) - 1);                          \
    } while(0)

int
main(void) {
    /* The encoding of the alternative: what CHOICE_unknown keeps */
    static const char tlv[] = "\x83\x28" A40;
    static const char per_choice[] = "\x81\x28" A40;
    static const char octets[] = A40;
    static const char json[] = "{\"zz\":\"" A40 "\"}";
    static const char xml[] = "<zz>" A40 "</zz>";
    static const char xml_choice[] = "<Pick><zz>" A40 "</zz></Pick>";
    static const char xml_alone[] =
        "<CHOICE_unknown><zz>" A40 "</zz></CHOICE_unknown>";

    set_unknown(CHOICE_UNKNOWN_BER, tlv, sizeof(tlv) - 1);
    BOTH(ATS_DER, tlv, tlv);

    set_unknown(CHOICE_UNKNOWN_OER, tlv, sizeof(tlv) - 1);
    BOTH(ATS_CANONICAL_OER, tlv, tlv);

    /* PER keeps the contents of the open type; the CHOICE writes the rest */
    set_unknown(CHOICE_UNKNOWN_UPER, octets, sizeof(octets) - 1);
    BOTH(ATS_UNALIGNED_CANONICAL_PER, per_choice, octets);

    set_unknown(CHOICE_UNKNOWN_APER, octets, sizeof(octets) - 1);
    BOTH(ATS_ALIGNED_CANONICAL_PER, per_choice, octets);

    set_unknown(CHOICE_UNKNOWN_JER, json, sizeof(json) - 1);
    BOTH(ATS_JER_MINIFIED, json, json);

    set_unknown(CHOICE_UNKNOWN_XER, xml, sizeof(xml) - 1);
    BOTH(ATS_CANONICAL_XER, xml_choice, xml_alone);

    return 0;
}
