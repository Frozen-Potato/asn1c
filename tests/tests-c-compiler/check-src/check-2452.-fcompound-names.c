/*
 * 2452-inner-value-references-OK: the values named in unions in inner
 * constraints are those of the module which writes the constraint.
 */
#undef  NDEBUG
#include <assert.h>
#include <string.h>

#include "A.h"
#include "R1.h"
#include "R2.h"

static int
check(double r, long i, const char *s, long e) {
    A_t a;
    asn_oid_arc_t arcs[] = { 1, 2 };
    int ret;
    memset(&a, 0, sizeof(a));
    a.r = r;
    a.i = i;
    a.e = e;
    assert(OCTET_STRING_fromString(&a.s, s) == 0);
    assert(OBJECT_IDENTIFIER_set_arcs(&a.o, arcs, 2) == 0);
    ret = asn_check_constraints(&asn_DEF_A, &a, 0, 0);
    ASN_STRUCT_RESET(asn_DEF_A, &a);
    return ret;
}

static int
check_r1(double d) {
    R1_t r = d;
    return asn_check_constraints(&asn_DEF_R1, &r, 0, 0);
}

static int
check_r2(double d) {
    R2_t v;
    memset(&v, 0, sizeof(v));
    v.r = d;
    return asn_check_constraints(&asn_DEF_R2, &v, 0, 0);
}

int
main() {
    /* mantissa (1..seven) of base 10: 100 is 1E2, 11 has the mantissa 11 */
    assert(check_r1(7) == 0);
    assert(check_r1(100) == 0);
    assert(check_r1(11) != 0);
    assert(check_r1(-1) != 0);
    /* mantissa (1..seven) of base 2: 12 is 3 * 2^2, 9 is 9 * 2^0 */
    assert(check_r2(12) == 0);
    assert(check_r2(9) != 0);
    assert(check(1.5, 1, "a", 0) == 0);
    assert(check(0.625, 7, "b", 2) == 0);
    assert(check(4, 1, "a", 0) != 0);
    assert(check(1.5, 4, "a", 0) != 0);
    assert(check(1.5, 1, "c", 0) != 0);
    assert(check(1.5, 1, "a", 1) != 0);
    return 0;
}
