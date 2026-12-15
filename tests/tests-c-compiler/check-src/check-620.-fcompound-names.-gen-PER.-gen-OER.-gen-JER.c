#undef NDEBUG
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <SLocal.h>
#include <SZ.h>
#include <SUTC.h>
#include <SetT.h>
#include <SeqOfT.h>
#include <SetOfT.h>
#include <ChT.h>
#include <ExtT.h>
#include <asn_application.h>

static void
set_zone(const char *zone) {
    int ret;
#ifdef _WIN32
    ret = _putenv_s("TZ", zone);
    _tzset();
#else
    ret = setenv("TZ", zone, 1);
    tzset();
#endif
    assert(ret == 0);
    (void)ret;
}

static size_t
encode_size(enum asn_transfer_syntax syn, const asn_TYPE_descriptor_t *td,
            const void *sptr) {
    asn_encode_to_new_buffer_result_t er;
    size_t n;
    er = asn_encode_to_new_buffer(NULL, syn, td, sptr);
    assert(er.result.encoded > 0 && er.buffer != NULL);
    n = (size_t)er.result.encoded;
    FREEMEM(er.buffer);
    return n;
}

static void
check_omitted_all_codecs(const asn_TYPE_descriptor_t *td, const void *sptr,
                         const void *absent_sptr, int expect_omitted) {
    static const enum asn_transfer_syntax syns[] = {
        ATS_DER,
        ATS_UNALIGNED_CANONICAL_PER,
        ATS_ALIGNED_CANONICAL_PER,
        ATS_CANONICAL_OER,
        ATS_JER
    };
    size_t i;

    for(i = 0; i < sizeof(syns) / sizeof(syns[0]); i++) {
        size_t sz_present = encode_size(syns[i], td, sptr);
        size_t sz_absent = encode_size(syns[i], td, absent_sptr);
        if(expect_omitted) {
            assert(sz_present == sz_absent);
        } else {
            assert(sz_present > sz_absent);
        }
    }

    /* Basic and Canonical XER still write DEFAULT members */
    {
        asn_encode_to_new_buffer_result_t bx =
            asn_encode_to_new_buffer(NULL, ATS_BASIC_XER, td, sptr);
        asn_encode_to_new_buffer_result_t cx =
            asn_encode_to_new_buffer(NULL, ATS_CANONICAL_XER, td, sptr);
        assert(bx.result.encoded > 0 && bx.buffer != NULL);
        assert(cx.result.encoded > 0 && cx.buffer != NULL);
        /* The encoded XER contains more than just <a>7</a> */
        assert((size_t)bx.result.encoded > 30);
        assert((size_t)cx.result.encoded > 20);
        FREEMEM(bx.buffer);
        FREEMEM(cx.buffer);
    }
}

static void
test_slocal_in_zone(const char *zone) {
    SLocal_t absent, v;
    In_t in;

    set_zone(zone);

    memset(&absent, 0, sizeof(absent));
    absent.a = 7;

    memset(&v, 0, sizeof(v));
    memset(&in, 0, sizeof(in));
    v.a = 7;
    v.d = &in;

    /* Case 1: same local text -> equal (omitted) */
    assert(OCTET_STRING_fromBuf(&in.t, "20240101120000", -1) == 0);
    check_omitted_all_codecs(&asn_DEF_SLocal, &v, &absent, 1);

    /* Case 4a: local with equivalent fraction -> equal (omitted) */
    assert(OCTET_STRING_fromBuf(&in.t, "20240101120000.0", -1) == 0);
    check_omitted_all_codecs(&asn_DEF_SLocal, &v, &absent, 1);

    /* Case 4b: Z or offset vs local R -> NOT equal even in UTC */
    assert(OCTET_STRING_fromBuf(&in.t, "20240101120000Z", -1) == 0);
    check_omitted_all_codecs(&asn_DEF_SLocal, &v, &absent, 0);

    assert(OCTET_STRING_fromBuf(&in.t, "20240101120000+0000", -1) == 0);
    check_omitted_all_codecs(&asn_DEF_SLocal, &v, &absent, 0);

    /* Case 2: invalid time -> not equal */
    assert(OCTET_STRING_fromBuf(&in.t, "bad-time", -1) == 0);
    assert(asn_DEF_SLocal.elements[1].default_value_cmp(&in) != 0);

    FREEMEM(in.t.buf);
}

static void
test_sz_in_zone(const char *zone, const char *matching_local,
                const char *nonmatching_local) {
    SZ_t absent, v;
    In_t in;

    set_zone(zone);

    memset(&absent, 0, sizeof(absent));
    absent.a = 7;

    memset(&v, 0, sizeof(v));
    memset(&in, 0, sizeof(in));
    v.a = 7;
    v.d = &in;

    /* Case 1: same Z text -> equal */
    assert(OCTET_STRING_fromBuf(&in.t, "20240101120000Z", -1) == 0);
    check_omitted_all_codecs(&asn_DEF_SZ, &v, &absent, 1);

    /* Case 3a: offset spelling of same instant -> equal */
    assert(OCTET_STRING_fromBuf(&in.t, "20240101130000+0100", -1) == 0);
    check_omitted_all_codecs(&asn_DEF_SZ, &v, &absent, 1);

    /* Case 3b: local time matching R in this TZ -> equal */
    assert(OCTET_STRING_fromBuf(&in.t, matching_local, -1) == 0);
    check_omitted_all_codecs(&asn_DEF_SZ, &v, &absent, 1);

    /* Case 3c: local time NOT matching R in this TZ -> not equal */
    assert(OCTET_STRING_fromBuf(&in.t, nonmatching_local, -1) == 0);
    check_omitted_all_codecs(&asn_DEF_SZ, &v, &absent, 0);

    FREEMEM(in.t.buf);
}

static void
test_sutc_in_zone(const char *zone) {
    SUTC_t absent, v;
    InU_t inu;

    set_zone(zone);

    memset(&absent, 0, sizeof(absent));
    absent.a = 3;

    memset(&v, 0, sizeof(v));
    memset(&inu, 0, sizeof(inu));
    v.a = 3;
    v.du = &inu;

    /* Case 1: same text -> equal */
    assert(OCTET_STRING_fromBuf(&inu.u, "240101120000Z", -1) == 0);
    check_omitted_all_codecs(&asn_DEF_SUTC, &v, &absent, 1);

    /* Case 3: offset spelling of same instant -> equal */
    assert(OCTET_STRING_fromBuf(&inu.u, "240101130000+0100", -1) == 0);
    check_omitted_all_codecs(&asn_DEF_SUTC, &v, &absent, 1);

    /* Case 3: different instant -> not equal */
    assert(OCTET_STRING_fromBuf(&inu.u, "240101140000+0100", -1) == 0);
    check_omitted_all_codecs(&asn_DEF_SUTC, &v, &absent, 0);

    /* Case 2: invalid UTCTime (no Z or offset, X.680 47.3) -> not equal */
    assert(OCTET_STRING_fromBuf(&inu.u, "240101120000", -1) == 0);
    assert(asn_DEF_SUTC.elements[1].default_value_cmp(&inu) != 0);

    FREEMEM(inu.u.buf);
}

static void
test_other_constructs(void) {
    set_zone("UTC");

    /* SET */
    {
        SetT_t absent, v;
        In_t in;
        memset(&absent, 0, sizeof(absent));
        absent.a = 1;
        memset(&v, 0, sizeof(v));
        memset(&in, 0, sizeof(in));
        v.a = 1;
        v.d = &in;
        assert(OCTET_STRING_fromBuf(&in.t, "20240101120000", -1) == 0);
        check_omitted_all_codecs(&asn_DEF_SetT, &v, &absent, 1);
        assert(OCTET_STRING_fromBuf(&in.t, "20240101120000Z", -1) == 0);
        check_omitted_all_codecs(&asn_DEF_SetT, &v, &absent, 0);
        FREEMEM(in.t.buf);
    }

    /* SEQUENCE OF */
    {
        SeqOfT_t absent, v;
        GeneralizedTime_t t1, t2;
        struct SeqOfT__l list;
        memset(&absent, 0, sizeof(absent));
        absent.a = 1;
        memset(&v, 0, sizeof(v));
        memset(&t1, 0, sizeof(t1));
        memset(&t2, 0, sizeof(t2));
        memset(&list, 0, sizeof(list));
        v.a = 1;
        v.l = &list;

        assert(OCTET_STRING_fromBuf(&t1, "20240101120000", -1) == 0);
        assert(OCTET_STRING_fromBuf(&t2, "20240101130000Z", -1) == 0);
        assert(ASN_SEQUENCE_ADD(&list, &t1) == 0);
        assert(ASN_SEQUENCE_ADD(&list, &t2) == 0);
        check_omitted_all_codecs(&asn_DEF_SeqOfT, &v, &absent, 1);

        /* Swapped order -> NOT equal */
        list.list.array[0] = &t2;
        list.list.array[1] = &t1;
        check_omitted_all_codecs(&asn_DEF_SeqOfT, &v, &absent, 0);

        /* Local vs Z in first element -> NOT equal */
        list.list.array[0] = &t1;
        list.list.array[1] = &t2;
        assert(OCTET_STRING_fromBuf(&t1, "20240101120000Z", -1) == 0);
        check_omitted_all_codecs(&asn_DEF_SeqOfT, &v, &absent, 0);

        FREEMEM(list.list.array);
        FREEMEM(t1.buf);
        FREEMEM(t2.buf);
    }

    /* SET OF (order-independent) */
    {
        SetOfT_t absent, v;
        GeneralizedTime_t t1, t2;
        struct SetOfT__s list;
        memset(&absent, 0, sizeof(absent));
        absent.a = 1;
        memset(&v, 0, sizeof(v));
        memset(&t1, 0, sizeof(t1));
        memset(&t2, 0, sizeof(t2));
        memset(&list, 0, sizeof(list));
        v.a = 1;
        v.s = &list;

        assert(OCTET_STRING_fromBuf(&t1, "20240101120000", -1) == 0);
        assert(OCTET_STRING_fromBuf(&t2, "20240101130000Z", -1) == 0);
        assert(ASN_SET_ADD(&list, &t2) == 0);
        assert(ASN_SET_ADD(&list, &t1) == 0);
        check_omitted_all_codecs(&asn_DEF_SetOfT, &v, &absent, 1);

        /* Local vs Z -> NOT equal */
        assert(OCTET_STRING_fromBuf(&t1, "20240101120000Z", -1) == 0);
        check_omitted_all_codecs(&asn_DEF_SetOfT, &v, &absent, 0);

        FREEMEM(list.list.array);
        FREEMEM(t1.buf);
        FREEMEM(t2.buf);
    }

    /* CHOICE */
    {
        ChT_t absent, v;
        Ch_t ch;
        memset(&absent, 0, sizeof(absent));
        absent.a = 1;
        memset(&v, 0, sizeof(v));
        memset(&ch, 0, sizeof(ch));
        v.a = 1;
        v.c = &ch;
        ch.present = Ch_PR_g;

        assert(OCTET_STRING_fromBuf(&ch.choice.g, "20240101120000", -1) == 0);
        check_omitted_all_codecs(&asn_DEF_ChT, &v, &absent, 1);

        assert(OCTET_STRING_fromBuf(&ch.choice.g, "20240101120000Z", -1) == 0);
        check_omitted_all_codecs(&asn_DEF_ChT, &v, &absent, 0);
        FREEMEM(ch.choice.g.buf);

        ch.present = Ch_PR_i;
        ch.choice.i = 42;
        check_omitted_all_codecs(&asn_DEF_ChT, &v, &absent, 0);
    }

    /* Extension group */
    {
        ExtT_t absent, v;
        struct ExtT__ext1 ext1;
        In_t in;
        memset(&absent, 0, sizeof(absent));
        absent.a = 1;
        memset(&v, 0, sizeof(v));
        memset(&ext1, 0, sizeof(ext1));
        memset(&in, 0, sizeof(in));
        v.a = 1;
        v.ext1 = &ext1;
        ext1.e = &in;

        assert(OCTET_STRING_fromBuf(&in.t, "20240101120000", -1) == 0);
        check_omitted_all_codecs(&asn_DEF_ExtT, &v, &absent, 1);

        assert(OCTET_STRING_fromBuf(&in.t, "20240101120000Z", -1) == 0);
        check_omitted_all_codecs(&asn_DEF_ExtT, &v, &absent, 0);
        FREEMEM(in.t.buf);
    }
}

int
main(void) {
    static const char *zones[] = { "UTC", "ICT-7", "EST5EDT" };
    size_t i;

    for(i = 0; i < sizeof(zones) / sizeof(zones[0]); i++) {
        test_slocal_in_zone(zones[i]);
        test_sutc_in_zone(zones[i]);
    }

    test_sz_in_zone("UTC", "20240101120000", "20240101190000");
    test_sz_in_zone("ICT-7", "20240101190000", "20240101120000");
    test_sz_in_zone("EST5EDT", "20240101070000", "20240101120000");

    test_other_constructs();
    return 0;
}
