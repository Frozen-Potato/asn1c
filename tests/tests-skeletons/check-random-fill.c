#include <stdio.h>
#include <stdint.h>
#include <assert.h>

#include <asn_internal.h>
#include <asn_random_fill.h>

#define ITERATIONS 20000

static void
check_range(intmax_t lb, intmax_t rb) {
    int i;
    int seen_lb = 0, seen_rb = 0;

    for(i = 0; i < ITERATIONS; i++) {
        intmax_t v = asn_random_between(lb, rb);
        assert(v >= lb && v <= rb);
        if(v == lb) seen_lb = 1;
        if(v == rb) seen_rb = 1;
    }

    /* Narrow ranges must reach both ends (no unsigned wraparound here). */
    if((lb >= 0 || rb < 0) ? (rb - lb < 4)
                           : (rb < 4 && lb > -4 && rb - lb < 4)) {
        assert(seen_lb && seen_rb);
    }
}

int
main() {
    check_range(INT64_MIN, INT64_MAX);
    check_range(INT64_MIN, INT64_MIN);
    check_range(INT64_MAX, INT64_MAX);
    check_range(INT64_MAX - 1, INT64_MAX);
    check_range(INT64_MIN, INT64_MIN + 1);
    check_range(INT64_MIN, 0);
    check_range(0, INT64_MAX);
    check_range(-1, 0);
    check_range(0, 0);
    check_range(-5, 5);
    check_range(0, 255);
    check_range(INT32_MIN, INT32_MAX);

    printf("random fill OK\n");
    return 0;
}
