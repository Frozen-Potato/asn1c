/*
 * 2461: an object set written in place in a type of an object setting is
 * checked (X.682 10.3, 10.6 b).
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <A.h>
#include <B.h>

/* c of the value of the object id: valid or not */
static int
check(const asn_TYPE_descriptor_t *td, int id, int c) {
    unsigned char der[] = {0x30, 0x0a, 0x80, 0x01, 0, 0xa1, 0x05,
                           0x30, 0x03, 0x80, 0x01, 0};
    void *st = 0;
    char err[200];
    size_t el = sizeof(err);
    asn_dec_rval_t rv;
    int ret;

    der[4] = id;
    der[11] = c;
    rv = ber_decode(0, td, &st, der, sizeof(der));
    assert(rv.code == RC_OK);
    ret = asn_check_constraints(td, st, err, &el);
    ASN_STRUCT_FREE(*td, st);
    return ret == 0;
}

int
main(void) {
    assert(check(&asn_DEF_A, 1, 1));
    assert(check(&asn_DEF_A, 1, 2));
    assert(!check(&asn_DEF_A, 1, 9));
    assert(check(&asn_DEF_A, 2, 1));
    assert(!check(&asn_DEF_A, 2, 2));
    assert(check(&asn_DEF_A, 3, 1));
    assert(check(&asn_DEF_A, 3, 2));
    assert(!check(&asn_DEF_A, 3, 9));
    assert(check(&asn_DEF_A, 4, 3));
    assert(!check(&asn_DEF_A, 4, 1));
    /* extensible: a value which is not in the set is no error */
    assert(check(&asn_DEF_A, 5, 9));
    /* the object of the other module */
    assert(check(&asn_DEF_A, 7, 9));
    assert(!check(&asn_DEF_A, 7, 1));
    assert(check(&asn_DEF_B, 1, 2));
    assert(!check(&asn_DEF_B, 1, 9));
    return 0;
}
