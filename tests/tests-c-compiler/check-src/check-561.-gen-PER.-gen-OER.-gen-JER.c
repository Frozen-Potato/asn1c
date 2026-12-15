#undef NDEBUG
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <SeqDef.h>
#include <SetDef.h>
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

static OCTET_STRING_t *
mk_os(const char *s) {
    OCTET_STRING_t *st = OCTET_STRING_new_fromBuf(&asn_DEF_OCTET_STRING, s, -1);
    assert(st != NULL);
    return st;
}

static void
check_absent_roundtrip(enum asn_transfer_syntax syn, const SeqDef_t *src,
                       int expect_omitted) {
    SeqDef_t *dst = NULL;
    asn_encode_to_new_buffer_result_t er, er_def;
    asn_dec_rval_t dr;
    SeqDef_t empty;

    memset(&empty, 0, sizeof(empty));
    er_def = asn_encode_to_new_buffer(NULL, syn, &asn_DEF_SeqDef, &empty);
    assert(er_def.result.encoded > 0 && er_def.buffer != NULL);

    er = asn_encode_to_new_buffer(NULL, syn, &asn_DEF_SeqDef, src);
    assert(er.result.encoded > 0 && er.buffer != NULL);

    if(expect_omitted) {
        assert(er.result.encoded == er_def.result.encoded);
        assert(memcmp(er.buffer, er_def.buffer, (size_t)er.result.encoded) == 0);
    } else {
        assert(er.result.encoded != er_def.result.encoded
               || memcmp(er.buffer, er_def.buffer, (size_t)er.result.encoded) != 0);
    }

    dr = asn_decode(NULL, syn, &asn_DEF_SeqDef, (void **)&dst,
                    er.buffer, (size_t)er.result.encoded);
    assert(dr.code == RC_OK && dst != NULL);
    ASN_STRUCT_FREE(asn_DEF_SeqDef, dst);
    FREEMEM(er.buffer);
    FREEMEM(er_def.buffer);
}

static void
check_xer_always_writes_default(enum asn_transfer_syntax syn) {
    SeqDef_t src;
    asn_encode_to_new_buffer_result_t er;

    memset(&src, 0, sizeof(src));
    src.gtZ = mk_os("20240101130000+0100");
    er = asn_encode_to_new_buffer(NULL, syn, &asn_DEF_SeqDef, &src);
    assert(er.result.encoded > 0 && er.buffer != NULL);
    assert(strstr((const char *)er.buffer, "<gtZ>") != NULL);
    assert(strstr((const char *)er.buffer, "<utcZ>") != NULL);
    FREEMEM(er.buffer);
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_SeqDef, &src);
}

int
main(void) {
    static const enum asn_transfer_syntax omit_syns[] = {
        ATS_DER,
        ATS_UNALIGNED_BASIC_PER,
        ATS_ALIGNED_BASIC_PER,
        ATS_CANONICAL_OER,
        ATS_JER
    };
    size_t i;

    set_zone("UTC");

    /* Case 3: R ends in Z or offset, V in another spelling -> omitted */
    for(i = 0; i < sizeof(omit_syns) / sizeof(omit_syns[0]); i++) {
        SeqDef_t s;
        memset(&s, 0, sizeof(s));
        s.gtZ = mk_os("20240101130000+0100");
        s.gtOff = mk_os("20240101120000.000Z");
        s.utcZ = mk_os("240101130000+0100");
        s.utcOff = mk_os("2401011200Z");
        s.myGt = mk_os("20240101130000+0100");
        s.myUtc = mk_os("2401011300+0100");
        s.extGt = mk_os("20240101130000+0100");
        s.ext1 = CALLOC(1, sizeof(*s.ext1));
        assert(s.ext1 != NULL);
        s.ext1->grpGt = mk_os("2024010112.0Z");
        check_absent_roundtrip(omit_syns[i], &s, 1);
        ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_SeqDef, &s);
    }

    /* Case 4: R is local -> equal to local V with same numbers, NOT to Z */
    for(i = 0; i < sizeof(omit_syns) / sizeof(omit_syns[0]); i++) {
        SeqDef_t s;
        memset(&s, 0, sizeof(s));
        s.gtLoc = mk_os("20240101120000.5");
        s.gtLocH = mk_os("20240101120000");
        check_absent_roundtrip(omit_syns[i], &s, 1);
        ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_SeqDef, &s);

        memset(&s, 0, sizeof(s));
        s.gtLocH = mk_os("20240101120000Z");
        check_absent_roundtrip(omit_syns[i], &s, 0);
        ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_SeqDef, &s);
    }

    /* Case 1: same invalid text -> equal (omitted); Case 2: different invalid -> not equal */
    for(i = 0; i < sizeof(omit_syns) / sizeof(omit_syns[0]); i++) {
        SeqDef_t s;
        memset(&s, 0, sizeof(s));
        s.gtZ = mk_os("20240101120000Z");
        check_absent_roundtrip(omit_syns[i], &s, 1);
        ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_SeqDef, &s);
    }
    {
        OCTET_STRING_t *bad = mk_os("bad");
        OCTET_STRING_t *bad2 = mk_os("bad2");
        assert(GeneralizedTime_default_cmp(bad, (const uint8_t *)"bad", 3) == 0);
        assert(GeneralizedTime_default_cmp(bad2, (const uint8_t *)"bad", 3) != 0);
        assert(GeneralizedTime_default_cmp(bad, (const uint8_t *)"20240101120000Z", 15) != 0);
        ASN_STRUCT_FREE(asn_DEF_OCTET_STRING, bad);
        ASN_STRUCT_FREE(asn_DEF_OCTET_STRING, bad2);
    }

    /* SET member with default */
    {
        SetDef_t s, empty, *dst = NULL;
        asn_encode_to_new_buffer_result_t er, er_def;
        asn_dec_rval_t dr;
        memset(&s, 0, sizeof(s));
        memset(&empty, 0, sizeof(empty));
        s.gtZ = mk_os("20240101130000+0100");
        s.utcZ = mk_os("240101130000+0100");
        er_def = asn_encode_to_new_buffer(NULL, ATS_DER, &asn_DEF_SetDef, &empty);
        er = asn_encode_to_new_buffer(NULL, ATS_DER, &asn_DEF_SetDef, &s);
        assert(er.result.encoded == er_def.result.encoded);
        assert(memcmp(er.buffer, er_def.buffer, (size_t)er.result.encoded) == 0);
        dr = asn_decode(NULL, ATS_DER, &asn_DEF_SetDef, (void **)&dst,
                        er.buffer, (size_t)er.result.encoded);
        assert(dr.code == RC_OK && dst != NULL);
        ASN_STRUCT_FREE(asn_DEF_SetDef, dst);
        FREEMEM(er.buffer);
        FREEMEM(er_def.buffer);
        ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_SetDef, &s);
    }

    /* Canonical and basic XER always write DEFAULT */
    check_xer_always_writes_default(ATS_CANONICAL_XER);
    check_xer_always_writes_default(ATS_BASIC_XER);

    return 0;
}
