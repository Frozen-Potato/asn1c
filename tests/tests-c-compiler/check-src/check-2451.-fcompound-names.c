/*
 * 2451-integer-value-macros-OK: the macros of values of INTEGER types compile
 * where they are used and are the value, or its digits.
 */
#undef  NDEBUG
#include <assert.h>
#include <string.h>
#include <stdint.h>

#include "B.h"
#include "T.h"
#include "H.h"
#include "asn_constant.h"

int
main() {
    asn_uint_t big = B_bbig, small = B_bsmall;
    asn_int_t max = T_tmax, min = T_tmin;
    asn_uint_t hover = H_hover, hu64 = H_hu64;

    assert(big == UINT64_C(18446744073709551615) && small == 7);
    assert(max == INT64_C(9223372036854775807));
    assert(min == -INT64_C(9223372036854775807) - 1);
    assert(hover == UINT64_C(9223372036854775808));
    assert(hu64 == UINT64_C(18446744073709551615));
    /* values which the type cannot hold */
    assert(strcmp(T_tover, "9223372036854775808") == 0);
    assert(strcmp(T_tu64, "18446744073709551615") == 0);
    assert(strcmp(T_tpast, "18446744073709551616") == 0);
    assert(strcmp(T_tunder, "-9223372036854775809") == 0);
    assert(strcmp(H_hpast, "18446744073709551616") == 0);
    assert(vumax == UINT64_C(18446744073709551615));
    assert(strcmp(vpast, "18446744073709551616") == 0);
    assert(strcmp(vunder, "-9223372036854775809") == 0);

    return 0;
}
