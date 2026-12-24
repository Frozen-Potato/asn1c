/*
 * 2041-object-inline-names-OK: the components of a type written in an object
 * have helpers of their own: each string is checked against its own alphabet
 * or values, encoded with its own PER alphabet, and each DEFAULT member has
 * its own value. A value named "constraint" is V_constraint_.
 */
#undef  NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "P.h"
#include "V.h"

#define	S1	choice.SEQUENCE_a_IA5String_FROM_a_b_IA5String_FROM_b_c_PrintableString_cc_dd_d_VisibleString_ee_ff_e_BMPString_FROM_0_0_1_0_0_0_2_0_0_0_4_0_0_0_4_9_f_BMPString_FROM_0_0_3_0_0_0_3_9_0_0_5_0_0_0_5_9_
#define	S2	choice.SEQUENCE_a_IA5String_FROM_x_b_INTEGER_DEFAULT_1_c_INTEGER_DEFAULT_2_d_IA5String_DEFAULT_y_e_IA5String_DEFAULT_z_

static void
set(OCTET_STRING_t *os, const char *buf, size_t len) {
    assert(OCTET_STRING_fromBuf(os, buf, len) == 0);
}

static int
check(const P_t *p) {
    return asn_check_constraints(&asn_DEF_P, p, 0, 0);
}

/* The value decodes to itself from what each encoder writes */
static void
roundtrip(const P_t *p) {
    static const enum asn_transfer_syntax syntaxes[] = {
        ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER,
        ATS_CANONICAL_OER, ATS_CANONICAL_XER };
    size_t i;
    for(i = 0; i < sizeof(syntaxes) / sizeof(syntaxes[0]); i++) {
        uint8_t buf[1024];
        P_t *back = 0;
        asn_enc_rval_t er = asn_encode_to_buffer(0, syntaxes[i], &asn_DEF_P,
                                                 p, buf, sizeof(buf));
        asn_dec_rval_t rv;
        assert(er.encoded > 0 && er.encoded <= (ssize_t)sizeof(buf));
        rv = asn_decode(0, syntaxes[i], &asn_DEF_P, (void **)&back, buf,
                        er.encoded);
        assert(rv.code == RC_OK);
        assert(asn_DEF_P.op->compare_struct(&asn_DEF_P, p, back) == 0);
        ASN_STRUCT_FREE(asn_DEF_P, back);
    }
}

int
main() {
    P_t p;
    asn_int_t one = 1, two = 2;

    assert(V_constraint_ == 128);

    memset(&p, 0, sizeof(p));
    p.id = 1;
    p.v.present = 1;
    set(&p.v.S1.a, "a", 1);
    set(&p.v.S1.b, "b", 1);
    set(&p.v.S1.c, "dd", 2);
    set(&p.v.S1.d, "ee", 2);
    set(&p.v.S1.e, "\x04\x09\x01\x00", 4);
    set(&p.v.S1.f, "\x05\x09\x03\x00", 4);
    assert(check(&p) == 0);
    roundtrip(&p);

    /* what only the other member of the pair takes */
    set(&p.v.S1.a, "b", 1);
    assert(check(&p) != 0);
    set(&p.v.S1.a, "a", 1);
    set(&p.v.S1.b, "a", 1);
    assert(check(&p) != 0);
    set(&p.v.S1.b, "b", 1);
    set(&p.v.S1.c, "ee", 2);
    assert(check(&p) != 0);
    set(&p.v.S1.c, "cc", 2);
    set(&p.v.S1.d, "cc", 2);
    assert(check(&p) != 0);
    set(&p.v.S1.d, "ff", 2);
    set(&p.v.S1.e, "\x03\x01", 2);
    assert(check(&p) != 0);
    set(&p.v.S1.e, "\x02\x00", 2);
    set(&p.v.S1.f, "\x01\x00", 2);
    assert(check(&p) != 0);
    set(&p.v.S1.f, "\x03\x09", 2);
    assert(check(&p) == 0);
    roundtrip(&p);
    ASN_STRUCT_RESET(asn_DEF_P, &p);

    memset(&p, 0, sizeof(p));
    p.id = 2;
    p.v.present = 2;
    set(&p.v.S2.a, "x", 1);
    assert(check(&p) == 0);
    roundtrip(&p);

    /*
     * A member that has its DEFAULT value is not encoded: the one-octet
     * values 1 and 2 are each the default of their own member only.
     */
    {
        uint8_t absent[64], buf[64];
        asn_enc_rval_t er0, er;

        er0 = uper_encode_to_buffer(&asn_DEF_P, 0, &p, absent, sizeof(absent));
        assert(er0.encoded > 0);
        p.v.S2.b = &one;
        p.v.S2.c = &two;
        er = uper_encode_to_buffer(&asn_DEF_P, 0, &p, buf, sizeof(buf));
        assert(er.encoded == er0.encoded);
        assert(memcmp(buf, absent, (er.encoded + 7) / 8) == 0);
        p.v.S2.b = &two;
        p.v.S2.c = &one;
        er = uper_encode_to_buffer(&asn_DEF_P, 0, &p, buf, sizeof(buf));
        assert(er.encoded > er0.encoded);
        p.v.S2.b = 0;
        p.v.S2.c = 0;
    }
    ASN_STRUCT_RESET(asn_DEF_P, &p);

    return 0;
}
