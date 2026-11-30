#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <limits.h>
#include <assert.h>
#include <errno.h>

#include "asn1p_integer.h"

static void check(int lineno, asn1c_integer_t value, const char *expected);
static void check_itoa(int lineno, asn1c_integer_t value, const char *expected);

struct {
    uint8_t *buf; size_t size;
} ff = {
    (uint8_t *)"sdf", 3
};

int main() {

    check_itoa(__LINE__, 0, "0");
    check_itoa(__LINE__, 1, "1");
    check_itoa(__LINE__, -1, "-1");
    check_itoa(__LINE__, 2147483647, "2147483647");
    check_itoa(__LINE__, -2147483647 - 1, "-2147483648");
    check_itoa(__LINE__, (asn1c_integer_t)4294967296LL, "4294967296");
    check_itoa(__LINE__, (asn1c_integer_t)(-9223372036854775807LL - 1),
               "-9223372036854775808");
    check_itoa(__LINE__, (asn1c_integer_t)9223372036854775807LL,
               "9223372036854775807");
    if(sizeof(asn1c_integer_t) > 8) {
        asn1c_integer_t t = 1;
        int i;
        /* 2^63 = 9223372036854775808, 2^64 = 18446744073709551616 */
        t = (asn1c_integer_t)9223372036854775807LL + 1;
        check_itoa(__LINE__, t, "9223372036854775808U");
        t = (asn1c_integer_t)18446744073709551615ULL;
        check_itoa(__LINE__, t, "18446744073709551615U");
        t += 1;
        check_itoa(__LINE__, t, "18446744073709551616U");
        for(t = 1, i = 0; i < 27; i++) t *= 10;
        check_itoa(__LINE__, t, "1000000000000000000000000000U");
        /* 9.2e27, just above the 64-bit-quotient threshold */
        t = (asn1c_integer_t)9223372036854775808ULL * 1000000000 - 1;
        check_itoa(__LINE__, t, "9223372036854775807999999999U");
        t += 1;
        check_itoa(__LINE__, t, "9223372036854775808000000000U");
        for(t = 1, i = 0; i < 29; i++) t *= 10;
        check_itoa(__LINE__, t, "100000000000000000000000000000U");
        check_itoa(__LINE__, -t, "-100000000000000000000000000000");
        check_itoa(__LINE__, ASN_INTEGER_MAX,
                   "170141183460469231731687303715884105727U");
        check_itoa(__LINE__, -ASN_INTEGER_MAX,
                   "-170141183460469231731687303715884105727");
        check_itoa(__LINE__, ASN_INTEGER_MIN,
                   "-170141183460469231731687303715884105728");
    }

    check(__LINE__, 0, "{ (uint8_t *)\"\\x00\\0\", 1 }");
    check(__LINE__, 1, "{ (uint8_t *)\"\\x01\\0\", 1 }");
    check(__LINE__, 127, "{ (uint8_t *)\"\\x7f\\0\", 1 }");
    check(__LINE__, 128, "{ (uint8_t *)\"\\x00\\x80\\0\", 2 }");
    check(__LINE__, 129, "{ (uint8_t *)\"\\x00\\x81\\0\", 2 }");

    check(__LINE__, -1, "{ (uint8_t *)\"\\xff\\0\", 1 }");
    check(__LINE__, -2, "{ (uint8_t *)\"\\xfe\\0\", 1 }");
    check(__LINE__, -127, "{ (uint8_t *)\"\\x81\\0\", 1 }");
    check(__LINE__, -128, "{ (uint8_t *)\"\\x80\\0\", 1 }");
    check(__LINE__, -129, "{ (uint8_t *)\"\\xff\\x7f\\0\", 2 }");
    check(__LINE__, -254, "{ (uint8_t *)\"\\xff\\x02\\0\", 2 }");
    check(__LINE__, -255, "{ (uint8_t *)\"\\xff\\x01\\0\", 2 }");
    check(__LINE__, -256, "{ (uint8_t *)\"\\xff\\x00\\0\", 2 }");
    check(__LINE__, -257, "{ (uint8_t *)\"\\xfe\\xff\\0\", 2 }");

    check(__LINE__, ~(asn1c_integer_t)0, "{ (uint8_t *)\"\\xff\\0\", 1 }");

    switch(sizeof(asn1c_integer_t)) {
    case 4:
        check(__LINE__,
              ASN_INTEGER_MAX,
              "{ (uint8_t *)\""
              "\\x7f\\xff\\xff\\xff"
              "\\0\", 4 }");
        break;
    case 8:
        check(__LINE__,
              ASN_INTEGER_MAX,
              "{ (uint8_t *)\""
              "\\x7f\\xff\\xff\\xff\\xff\\xff\\xff\\xff"
              "\\0\", 8 }");
        break;
    case 16:
        check(__LINE__,
              ASN_INTEGER_MAX,
              "{ (uint8_t *)\""
              "\\x7f\\xff\\xff\\xff\\xff\\xff\\xff\\xff"
              "\\xff\\xff\\xff\\xff\\xff\\xff\\xff\\xff"
              "\\0\", 16 }");

        break;
    default:
        assert(!"Unreachable");
    }

    return 0;
}

static void check(int lineno, asn1c_integer_t value, const char *expected) {
    abuf *ab;
    ab = asn1p_integer_as_INTEGER(value);
    assert(ab);
    if(strcmp(ab->buffer, expected)) {
        fprintf(stderr, "%02d: %s -> [%s], expected [%s]\n", lineno,
                asn1p_itoa(value), ab->buffer, expected);
        assert(strcmp(ab->buffer, expected) == 0);
    }
    printf("%02d: %s -> %s\n", lineno, asn1p_itoa(value), ab->buffer);
    abuf_free(ab);
}

static void check_itoa(int lineno, asn1c_integer_t value,
                       const char *expected) {
    char buf[128];
    int ret = asn1p_itoa_s(buf, sizeof(buf), value);
    if(ret != (int)strlen(expected) || strcmp(buf, expected)) {
        fprintf(stderr, "%02d: itoa -> [%s] (%d), expected [%s]\n", lineno,
                buf, ret, expected);
        assert(strcmp(buf, expected) == 0);
        assert(ret == (int)strlen(expected));
    }
    assert(strcmp(asn1p_itoa(value), expected) == 0);
}
