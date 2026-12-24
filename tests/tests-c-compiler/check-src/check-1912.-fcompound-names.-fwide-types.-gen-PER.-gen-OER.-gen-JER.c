/*
 * ENUMERATED kept as ENUMERATED_t (-fwide-types) and an output callback that
 * fails (1912-failed-result-wide-enumerated-OK). The callback fails at its
 * n-th call, for every n: structure_ptr is NULL or inside the application's
 * value, not the encoder's temporary integer.
 */
#undef  NDEBUG
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include <jer_encoder.h>
#include "Painted.h"

struct sink {
    unsigned char buf[512];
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

/* Where structure_ptr may point: the parts of the application's value */
struct part {
    const void *ptr;
    size_t size;
};

static int
in_value(const void *ptr, const struct part *parts) {
    const char *p = ptr;

    if(!p) return 1;
    for(; parts->ptr; parts++) {
        const char *from = parts->ptr;
        if(p >= from && p < from + parts->size) return 1;
    }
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
    case ATS_BASIC_XER:
        return xer_encode(td, value, XER_F_BASIC, sink_cb, s);
    case ATS_CANONICAL_XER:
        return xer_encode(td, value, XER_F_CANONICAL, sink_cb, s);
    case ATS_JER:
        return jer_encode(td, value, JER_F, sink_cb, s);
    default:
        return jer_encode(td, value, JER_F_MINIFIED, sink_cb, s);
    }
}

/*
 * The callback fails at its n-th call, for every n until the encoder succeeds
 * without reaching it, with the encoder of the codec and with asn_encode().
 * want may be 0: then only the failures are checked.
 */
static void
check(enum asn_transfer_syntax how, const asn_TYPE_descriptor_t *td,
      const void *value, const struct part *parts, const void *want,
      size_t want_len) {
    static struct sink s;
    int through_asn_encode;
    int n;

    fprintf(stderr, "%s, syntax %d\n", td->name, (int)how);
    for(through_asn_encode = 0; through_asn_encode < 2; through_asn_encode++) {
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
                if(want) {
                    assert(s.len == want_len);
                    assert(memcmp(s.buf, want, want_len) == 0);
                }
                break;
            }
            assert(er.encoded == -1);
            if(through_asn_encode) {
                assert(errno == EIO);
            } else {
                assert(er.failed_type);
                assert(strlen(er.failed_type->name) > 0);
                assert(in_value(er.structure_ptr, parts));
            }
        }
        assert(n > 1);
    }
}

/* Every codec; want of the codec, or 0 */
static void
all_codecs(const asn_TYPE_descriptor_t *td, const void *value,
           const struct part *parts) {
    static const enum asn_transfer_syntax how[] = {
        ATS_DER, ATS_CANONICAL_OER, ATS_UNALIGNED_CANONICAL_PER,
        ATS_ALIGNED_CANONICAL_PER, ATS_BASIC_XER, ATS_CANONICAL_XER,
        ATS_JER, ATS_JER_MINIFIED
    };
    size_t i;

    for(i = 0; i < sizeof(how) / sizeof(how[0]); i++) {
        check(how[i], td, value, parts, 0, 0);
    }
}

#define WANT(how, type, value, parts, octets) \
    check(how, &asn_DEF_##type, value, parts, octets, sizeof(octets) - 1)

#define WHOLE(value) { &(value), sizeof(value) }

/* 31 zero octets */
#define Z10 "\0\0\0\0\0\0\0\0\0\0"
#define Z31 Z10 Z10 Z10 "\0"
#define H10 "00000000000000000000"
#define H31 H10 H10 H10 "00"

int
main(void) {
    static uint8_t zeros[32];
    static uint8_t two[] = { 2 };
    static Painted_t v;
    const struct part parts[] = { WHOLE(v), WHOLE(zeros), WHOLE(two),
                                  { 0, 0 } };

    v.p.buf = zeros;
    v.p.size = sizeof(zeros);
    v.c.buf = two;    /* blue */
    v.c.size = sizeof(two);

    all_codecs(&asn_DEF_Painted, &v, parts);
    /* X.696 11 */
    WANT(ATS_CANONICAL_OER, Painted, &v, parts, Z31 "\0\x02");
    /* X.691 14: extension bit 0, index 2 of three in two bits */
    WANT(ATS_UNALIGNED_CANONICAL_PER, Painted, &v, parts, Z31 "\0\x40");
    WANT(ATS_ALIGNED_CANONICAL_PER, Painted, &v, parts, Z31 "\0\x40");
    WANT(ATS_CANONICAL_XER, Painted, &v, parts,
         "<Painted><p>" H31 "00" "</p><c><blue/></c></Painted>");
    return 0;
}
