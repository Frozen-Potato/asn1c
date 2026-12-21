#undef NDEBUG
#include <assert.h>
#include <string.h>

#include <I1.h>
#include <O1.h>
#include <A1.h>

int
main(void) {
    I1_t i1;
    O1_t o1;
    A1_t a1;

    /* I1 ::= INTEGER (5..10, ..., 3): 3 (addition) and 5 (root) accepted */
    i1 = 3;
    assert(asn_check_constraints(&asn_DEF_I1, &i1, NULL, NULL) == 0);
    i1 = 5;
    assert(asn_check_constraints(&asn_DEF_I1, &i1, NULL, NULL) == 0);

    /* O1 ::= OCTET STRING (SIZE (5..10, ..., 3)): len 3 and 5 accepted. Len 4 is
     * accepted too: a decoder gives no error for an unexpected length of a type
     * whose constraint is extensible (X.680 6 b), it may be valid in a later
     * version. */
    memset(&o1, 0, sizeof(o1));
    assert(OCTET_STRING_fromString(&o1, "abc") == 0);
    assert(asn_check_constraints(&asn_DEF_O1, &o1, NULL, NULL) == 0);
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_O1, &o1);

    assert(OCTET_STRING_fromString(&o1, "abcde") == 0);
    assert(asn_check_constraints(&asn_DEF_O1, &o1, NULL, NULL) == 0);
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_O1, &o1);

    assert(OCTET_STRING_fromString(&o1, "abcd") == 0);
    assert(asn_check_constraints(&asn_DEF_O1, &o1, NULL, NULL) == 0);
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_O1, &o1);

    /* A1 ::= IA5String (FROM ("a".."c", ..., "z")): "abcz" accepted; "d" refused */
    memset(&a1, 0, sizeof(a1));
    assert(OCTET_STRING_fromString(&a1, "abcz") == 0);
    assert(asn_check_constraints(&asn_DEF_A1, &a1, NULL, NULL) == 0);
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_A1, &a1);

    assert(OCTET_STRING_fromString(&a1, "d") == 0);
    assert(asn_check_constraints(&asn_DEF_A1, &a1, NULL, NULL) != 0);
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_A1, &a1);

    return 0;
}
