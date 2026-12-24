/*
 * 2042-value-macros-wide-OK: the macros of values compile where they are
 * used and hold the value.
 */
#undef  NDEBUG
#include <assert.h>
#include <string.h>
#include <stdint.h>

#include "V.h"
#include "A.h"
#include "E.h"
#include "S.h"

int
main() {
    long long small = V_small, neg = V_neg, min64 = V_min64, one = E_one;
    unsigned long long max64 = V_max64;
    A_t three = A_three, four = A_constraint_;
    S_t s;

    assert(small == 128 && neg == -1 && one == 1);
    assert(min64 == -9223372036854775807LL - 1);
    assert(max64 == 18446744073709551615ULL);
    assert(three == 3 && four == 4);
    assert(strcmp(V_past64, "18446744073709551616") == 0);
    assert(strcmp(V_big, "-123456789012345678901234567890") == 0);

    memset(&s, 0, sizeof(s));
    assert(asn_long2INTEGER(&s.a, V_small) == 0);
    assert(s.a.size == 2 && s.a.buf[0] == 0 && s.a.buf[1] == 128);
    s.b = A_constraint_;
    assert(asn_long2INTEGER(&s.c, E_one) == 0);
    assert(asn_check_constraints(&asn_DEF_S, &s, 0, 0) == 0);
    s.b = 256;
    assert(asn_check_constraints(&asn_DEF_S, &s, 0, 0) != 0);
    ASN_STRUCT_RESET(asn_DEF_S, &s);

    return 0;
}
