#undef NDEBUG
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <Oct.h>
#include <Add.h>
#include <Fix.h>
#include <Uni.h>
#include <Bit.h>
#include <Nam.h>
#include <Ia5.h>
#include <Abc.h>
#include <Int.h>
#include <Bmp.h>
#include <Utf.h>
#include <Seq.h>
#include <Sq.h>
#include <St.h>
#include <Un2.h>
#include <In2.h>
#include <Ex2.h>
#include <Ser.h>

static int
ok(const asn_TYPE_descriptor_t *td, const void *st) {
    return asn_check_constraints(td, st, 0, 0) == 0;
}

/* The value is accepted, encodes and decodes in UPER and in APER, and is
 * accepted again after decoding. */
static void
roundtrip(const asn_TYPE_descriptor_t *td, const void *st) {
    uint8_t buf[64];
    int aligned;
    for(aligned = 0; aligned < 2; aligned++) {
        void *out = 0;
        asn_enc_rval_t er = aligned
            ? aper_encode_to_buffer(td, 0, st, buf, sizeof(buf))
            : uper_encode_to_buffer(td, 0, st, buf, sizeof(buf));
        asn_dec_rval_t dr;
        assert(er.encoded > 0);
        dr = aligned
            ? aper_decode_complete(0, td, &out, buf, ((size_t)er.encoded + 7) / 8)
            : uper_decode_complete(0, td, &out, buf, ((size_t)er.encoded + 7) / 8);
        assert(dr.code == RC_OK);
        assert(ok(td, out));
        ASN_STRUCT_FREE(*td, out);
    }
}

static void
octets(const asn_TYPE_descriptor_t *td, size_t n, int accepted) {
    OCTET_STRING_t os;
    memset(&os, 0, sizeof(os));
    assert(OCTET_STRING_fromBuf(&os, "abcdefgh", (int)n) == 0);
    assert(ok(td, &os) == accepted);
    if(accepted) roundtrip(td, &os);
    ASN_STRUCT_RESET(asn_DEF_OCTET_STRING, &os);
}

static void
bits(const asn_TYPE_descriptor_t *td, size_t nbits, int accepted) {
    BIT_STRING_t bs;
    memset(&bs, 0, sizeof(bs));
    assert(OCTET_STRING_fromBuf((OCTET_STRING_t *)&bs, "\xff\xff\xff", (int)((nbits + 7) / 8)) == 0);
    bs.bits_unused = (int)(((nbits + 7) / 8) * 8 - nbits);
    assert(ok(td, &bs) == accepted);
    if(accepted) roundtrip(td, &bs);
    ASN_STRUCT_RESET(asn_DEF_BIT_STRING, &bs);
}

static void
text(const asn_TYPE_descriptor_t *td, const char *s, int accepted) {
    OCTET_STRING_t os;
    memset(&os, 0, sizeof(os));
    assert(OCTET_STRING_fromBuf(&os, s, (int)strlen(s)) == 0);
    assert(ok(td, &os) == accepted);
    if(accepted) roundtrip(td, &os);
    ASN_STRUCT_RESET(asn_DEF_OCTET_STRING, &os);
}

int
main(void) {
    size_t n;
    /* Values of an extensible SIZE outside the root are values (X.680 50.2
     * NOTE 6) and X.691 11.9 encodes them as extension values. */
    for(n = 1; n <= 7; n++) {
        octets(&asn_DEF_Oct, n, 1);
        /* A length outside the root and the written additions (5) may be
         * valid in a later version: no error (X.680 6 b) */
        octets(&asn_DEF_Add, n, 1);
        octets(&asn_DEF_Un2, n, 1);
        octets(&asn_DEF_In2, n, 1);
        octets(&asn_DEF_Ex2, n, 1);
        /* A constraint applied serially to an extensible one is not
         * extensible (X.680 50.11): only 2 or 3 octets */
        octets(&asn_DEF_Ser, n, n == 2 || n == 3);
        octets(&asn_DEF_Uni, n, 1);
        bits(&asn_DEF_Bit, n + 2, 1);
        bits(&asn_DEF_Nam, n + 2, 1);
        text(&asn_DEF_Ia5, "abcdefg" + (7 - n), 1);
        text(&asn_DEF_Utf, "abcdefg" + (7 - n), 1);
    }
    {
        /* SEQUENCE OF and SET OF with an extensible SIZE (1..2, ...) */
        Sq_t sq;
        St_t st;
        BOOLEAN_t *b;
        int i;
        memset(&sq, 0, sizeof(sq));
        memset(&st, 0, sizeof(st));
        for(i = 0; i < 3; i++) {
            b = (BOOLEAN_t *)calloc(1, sizeof(*b));
            assert(b && asn_sequence_add(&sq.list, b) == 0);
            b = (BOOLEAN_t *)calloc(1, sizeof(*b));
            assert(b && asn_set_add(&st.list, b) == 0);
        }
        assert(ok(&asn_DEF_Sq, &sq));
        assert(ok(&asn_DEF_St, &st));
        roundtrip(&asn_DEF_Sq, &sq);
        roundtrip(&asn_DEF_St, &st);
        ASN_STRUCT_RESET(asn_DEF_Sq, &sq);
        ASN_STRUCT_RESET(asn_DEF_St, &st);
    }
    octets(&asn_DEF_Fix, 1, 1);
    octets(&asn_DEF_Fix, 3, 1);
    /* The alphabet is still checked, whatever the size */
    text(&asn_DEF_Abc, "ABCD", 1);
    text(&asn_DEF_Abc, "ABcD", 0);
    /* A constraint applied serially to an extensible one ends the
     * extensibility (X.680 50.11): the SIZE of Abc is 1..4 */
    text(&asn_DEF_Abc, "ABCDEF", 0);
    text(&asn_DEF_Int, "ABABAB", 1);
    text(&asn_DEF_Int, "ABCABC", 0);
    {
        /* BMPString holds 2 octets per character */
        BMPString_t b;
        memset(&b, 0, sizeof(b));
        assert(OCTET_STRING_fromBuf(&b, "\0a\0b\0c\0d\0e\0f", 12) == 0);
        assert(ok(&asn_DEF_Bmp, &b));
        roundtrip(&asn_DEF_Bmp, &b);
        ASN_STRUCT_RESET(asn_DEF_BMPString, &b);
    }
    {
        /* The member Oct (SIZE (2..3)) has an effective SIZE that is not
         * extensible (X.680 51.8): only 2 or 3 octets are values. */
        Seq_t s;
        memset(&s, 0, sizeof(s));
        assert(OCTET_STRING_fromBuf(&s.m, "abcd", 2) == 0);
        assert(OCTET_STRING_fromBuf(&s.n, "abcdefg", 6) == 0);
        assert(ok(&asn_DEF_Seq, &s));
        assert(OCTET_STRING_fromBuf(&s.m, "abcd", 4) == 0);
        assert(!ok(&asn_DEF_Seq, &s));
        assert(OCTET_STRING_fromBuf(&s.m, "abc", 3) == 0);
        assert(ok(&asn_DEF_Seq, &s));
        ASN_STRUCT_RESET(asn_DEF_Seq, &s);
    }
    return 0;
}
