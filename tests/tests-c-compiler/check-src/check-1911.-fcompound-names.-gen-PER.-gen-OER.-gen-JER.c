/*
 * Encoders that write a value through a temporary and an output callback that
 * fails (1911-failed-result-temporary-OK). The callback fails at its n-th
 * call, for every n until the encoder succeeds without reaching it. Every
 * failing n must give encoded == -1, the failed type, and a structure_ptr
 * which is NULL or inside the application's value: not the temporary.
 */
#undef  NDEBUG
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include <jer_encoder.h>
#include "Numbers.h"
#include "Wrapped.h"
#include "Times.h"
#include "Calendar.h"
#include "Defaults.h"
#include "DefaultSet.h"
#include "Grouped.h"
#include "InSequence.h"
#include "InSet.h"
#include "InChoice.h"
#include "InList.h"
#include "InUnwrapped.h"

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

static void
numbers(void) {
    static uint8_t zeros[31];
    static Numbers_t v;
    const struct part parts[] = { WHOLE(v), WHOLE(zeros), { 0, 0 } };
    static const char xml[] =
        "<Numbers><p>" H31 "</p><n>200</n><w>1000</w><c><blue/></c></Numbers>";
    static const char json[] =
        "{\"p\":\"" H31 "\",\"n\":200,\"w\":1000,\"c\":\"blue\"}";

    v.p.buf = zeros;
    v.p.size = sizeof(zeros);
    v.n = 200;
    v.w = 1000;
    v.c = Numbers__c_blue;

    all_codecs(&asn_DEF_Numbers, &v, parts);
    /* X.690 8.3 */
    WANT(ATS_DER, Numbers, &v, parts,
         "\x30\x2c\x80\x1f" Z31
         "\x81\x02\x00\xc8" "\x82\x02\x03\xe8" "\x83\x01\x02");
    /* X.696 10.3, 10.4, 11 */
    WANT(ATS_CANONICAL_OER, Numbers, &v, parts,
         Z31 "\xc8" "\x02\x03\xe8" "\x02");
    /* X.691 17 (31 octets, no length), 13, 14: extension bit 0, index 2 */
    WANT(ATS_UNALIGNED_CANONICAL_PER, Numbers, &v, parts,
         Z31 "\xc8" "\x02\x03\xe8" "\x40");
    WANT(ATS_ALIGNED_CANONICAL_PER, Numbers, &v, parts,
         Z31 "\xc8" "\x02\x03\xe8" "\x40");
    WANT(ATS_CANONICAL_XER, Numbers, &v, parts, xml);
    WANT(ATS_JER_MINIFIED, Numbers, &v, parts, json);
}

/* ANY in JSON: its octets in hexadecimal */
static void
wrapped(void) {
    static uint8_t any[] = { 0x05, 0x00 };
    static Wrapped_t v;
    const struct part parts[] = { WHOLE(v), WHOLE(any), { 0, 0 } };

    v.a = 5;
    v.b.buf = any;
    v.b.size = sizeof(any);

    check(ATS_JER, &asn_DEF_Wrapped, &v, parts, 0, 0);
    WANT(ATS_JER_MINIFIED, Wrapped, &v, parts, "{\"a\":5,\"b\":\"0500\"}");
}

/* The canonical form of a time is a copy (X.690 11.7, 11.8; X.693 9) */
static void
times(void) {
    static uint8_t utc[] = "240102030405+0100";
    static uint8_t gt[] = "20240102030405.500+0100";
    static Times_t v;
    const struct part parts[] = { WHOLE(v), WHOLE(utc), WHOLE(gt), { 0, 0 } };

    v.u.buf = utc;
    v.u.size = sizeof(utc) - 1;
    v.g.buf = gt;
    v.g.size = sizeof(gt) - 1;

    all_codecs(&asn_DEF_Times, &v, parts);
    /* each on its own: a SEQUENCE names itself in a DER failure */
    all_codecs(&asn_DEF_UTCTime, &v.u, parts);
    all_codecs(&asn_DEF_GeneralizedTime, &v.g, parts);
    WANT(ATS_DER, UTCTime, &v.u, parts, "\x17\x0d" "240102020405Z");
    WANT(ATS_DER, GeneralizedTime, &v.g, parts,
         "\x18\x11" "20240102020405.5Z");
    WANT(ATS_DER, Times, &v, parts,
         "\x30\x22\x80\x0d" "240102020405Z"
         "\x81\x11" "20240102020405.5Z");
    WANT(ATS_CANONICAL_XER, Times, &v, parts,
         "<Times><u>240102020405Z</u><g>20240102020405.5Z</g></Times>");
}

static void
text(OCTET_STRING_t *st, const char *s) {
    st->buf = (uint8_t *)(uintptr_t)s;
    st->size = strlen(s);
}

static void
calendar(void) {
    static const char d[] = "2024-01-02", t[] = "01:02:03";
    static const char dt[] = "2024-01-02T01:02:03", du[] = "P1Y2M";
    static const char ti[] = "2024-01-02";
    static Calendar_t v;
    const struct part parts[] = { WHOLE(v), WHOLE(d), WHOLE(t), WHOLE(dt),
                                  WHOLE(du), WHOLE(ti), { 0, 0 } };

    text(&v.d, d);
    text(&v.t, t);
    text(&v.dt, dt);
    text(&v.du, du);
    text(&v.ti, ti);

    all_codecs(&asn_DEF_Calendar, &v, parts);
    WANT(ATS_CANONICAL_XER, Calendar, &v, parts,
         "<Calendar><d>2024-01-02</d><t>01:02:03</t>"
         "<dt>2024-01-02T01:02:03</dt><du>P1Y2M</du>"
         "<ti>2024-01-02</ti></Calendar>");
}

/* Absent DEFAULT components: XML has their values (X.693 9.6.3) */
static void
defaults(void) {
    static Defaults_t v;
    static DefaultSet_t s;
    static Grouped_t g;
    const struct part vp[] = { WHOLE(v), { 0, 0 } };
    const struct part sp[] = { WHOLE(s), { 0, 0 } };
    const struct part gp[] = { WHOLE(g), { 0, 0 } };

    all_codecs(&asn_DEF_Defaults, &v, vp);
    WANT(ATS_DER, Defaults, &v, vp, "\x30\x00");
    WANT(ATS_CANONICAL_OER, Defaults, &v, vp, "\x00");
    WANT(ATS_UNALIGNED_CANONICAL_PER, Defaults, &v, vp, "\x00");
    WANT(ATS_CANONICAL_XER, Defaults, &v, vp,
         "<Defaults><a>5</a><b><true/></b></Defaults>");

    all_codecs(&asn_DEF_DefaultSet, &s, sp);
    WANT(ATS_DER, DefaultSet, &s, sp, "\x31\x00");
    WANT(ATS_CANONICAL_XER, DefaultSet, &s, sp,
         "<DefaultSet><a>5</a><b><true/></b></DefaultSet>");

    all_codecs(&asn_DEF_Grouped, &g, gp);
    WANT(ATS_DER, Grouped, &g, gp, "\x30\x03\x80\x01\x00");
    WANT(ATS_CANONICAL_XER, Grouped, &g, gp,
         "<Grouped><z><false/></z><g>7</g></Grouped>");
}

/*
 * A member typed by the id of an enclosing type: the JSON encoder works on a
 * copy that knows where the id is. OER: the open type has a length
 * determinant, then the INTEGER (01 05).
 */
#define OPEN_TYPE(type, value, parts, oer, json) do {                  \
        all_codecs(&asn_DEF_##type, &value, parts);                    \
        WANT(ATS_CANONICAL_OER, type, &value, parts, oer);             \
        WANT(ATS_JER_MINIFIED, type, &value, parts, json);             \
    } while(0)

static void
open_types(void) {
    static InSequence_t seq;
    static InSet_t set;
    static InChoice_t choice;
    static InList_t list;
    static InList__in__Member item;
    static InList__in__Member *items[1] = { &item };
    static InUnwrapped_t unwrapped;
    const struct part seqp[] = { WHOLE(seq), { 0, 0 } };
    const struct part setp[] = { WHOLE(set), { 0, 0 } };
    const struct part choicep[] = { WHOLE(choice), { 0, 0 } };
    const struct part listp[] = { WHOLE(list), WHOLE(item), WHOLE(items),
                                  { 0, 0 } };
    const struct part unwrappedp[] = { WHOLE(unwrapped), { 0, 0 } };

    seq.id = 2;
    seq.in.v.present = InSequence__in__v_PR_INTEGER;
    seq.in.v.choice.INTEGER = 5;
    OPEN_TYPE(InSequence, seq, seqp, "\x02\x02\x01\x05",
              "{\"id\":2,\"in\":{\"v\":5,\"w\":null}}");

    set.id = 2;
    set.in.v.present = InSet__in__v_PR_INTEGER;
    set.in.v.choice.INTEGER = 5;
    set._presence_map[0] = 0xc0;    /* both components are there */
    OPEN_TYPE(InSet, set, setp, "\x02\x02\x01\x05",
              "{\"id\":2,\"in\":{\"v\":5,\"w\":null}}");

    choice.id = 2;
    choice.in.present = InChoice__in_PR_v;
    choice.in.choice.v.v.present = InChoice__in__v__v_PR_INTEGER;
    choice.in.choice.v.v.choice.INTEGER = 5;
    OPEN_TYPE(InChoice, choice, choicep, "\x02\x80\x02\x01\x05",
              "{\"id\":2,\"in\":{\"v\":{\"v\":5}}}");

    list.id = 2;
    item.v.present = InList__in__Member__v_PR_INTEGER;
    item.v.choice.INTEGER = 5;
    list.in.list.array = items;
    list.in.list.count = 1;
    list.in.list.size = 1;
    OPEN_TYPE(InList, list, listp, "\x02\x01\x01\x02\x01\x05",
              "{\"id\":2,\"in\":[{\"v\":5}]}");

    unwrapped.id = 2;
    unwrapped.in.present = InUnwrapped__in_PR_v;
    unwrapped.in.choice.v.v.present = InUnwrapped__in__v__v_PR_INTEGER;
    unwrapped.in.choice.v.v.choice.INTEGER = 5;
    OPEN_TYPE(InUnwrapped, unwrapped, unwrappedp, "\x02\x80\x02\x01\x05",
              "{\"id\":2,\"in\":{\"v\":5}}");
}

int
main(void) {
    numbers();
    wrapped();
    times();
    calendar();
    defaults();
    open_types();
    return 0;
}
