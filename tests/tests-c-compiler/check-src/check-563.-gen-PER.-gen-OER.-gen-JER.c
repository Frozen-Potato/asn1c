#undef NDEBUG
#include <assert.h>
#include <string.h>

#include <T.h>
#include <asn_application.h>

static T_t *
mk_gt(const char *s) {
    T_t *st = OCTET_STRING_new_fromBuf(&asn_DEF_T, s, -1);
    assert(st != NULL);
    return st;
}

int
main(void) {
    T_t *a = mk_gt("20240315123456.1234567891Z");
    T_t *b = mk_gt("20240315123456.1234567892Z");
    T_t *c = mk_gt("20240315123456.1234567891000Z");
    T_t *d = mk_gt("20240315123456.12345678911Z");
    T_t *h1 = mk_gt("2024031512.333333333333Z");
    T_t *h2 = mk_gt("20240315121959.9999999988Z");
    T_t *inv1 = mk_gt("bad1");
    T_t *inv2 = mk_gt("bad2");

    /* Differ after 9 digits */
    assert(GeneralizedTime_compare(&asn_DEF_T, a, b) < 0);
    assert(GeneralizedTime_compare(&asn_DEF_T, b, a) > 0);

    /* Trailing zeros */
    assert(GeneralizedTime_compare(&asn_DEF_T, a, c) == 0);
    assert(GeneralizedTime_compare(&asn_DEF_T, c, a) == 0);

    /* Transitivity: a < d < b */
    assert(GeneralizedTime_compare(&asn_DEF_T, a, d) < 0);
    assert(GeneralizedTime_compare(&asn_DEF_T, d, b) < 0);
    assert(GeneralizedTime_compare(&asn_DEF_T, d, a) > 0);

    /* Hour fraction exactness */
    assert(GeneralizedTime_compare(&asn_DEF_T, h1, h2) == 0);

    /* Invalid values: invalid < valid, invalid vs invalid via OCTET_STRING_compare */
    assert(GeneralizedTime_compare(&asn_DEF_T, inv1, a) < 0);
    assert(GeneralizedTime_compare(&asn_DEF_T, a, inv1) > 0);
    assert(GeneralizedTime_compare(&asn_DEF_T, inv1, inv2) < 0);
    assert(GeneralizedTime_compare(&asn_DEF_T, inv1, inv1) == 0);

    ASN_STRUCT_FREE(asn_DEF_T, a);
    ASN_STRUCT_FREE(asn_DEF_T, b);
    ASN_STRUCT_FREE(asn_DEF_T, c);
    ASN_STRUCT_FREE(asn_DEF_T, d);
    ASN_STRUCT_FREE(asn_DEF_T, h1);
    ASN_STRUCT_FREE(asn_DEF_T, h2);
    ASN_STRUCT_FREE(asn_DEF_T, inv1);
    ASN_STRUCT_FREE(asn_DEF_T, inv2);
    return 0;
}
