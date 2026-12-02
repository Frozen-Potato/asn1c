#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <limits.h>
#include <assert.h>
#include <errno.h>

#include "asn1p_integer.h"

/*
 * Parse the number in the given string until the given *end position,
 * returning the position after the last parsed character back using the
 * same (*end) pointer.
 * WARNING: This behavior is different from the standard strtol/strtoimax(3).
 */
enum strtox_result_e {
    STRTOX_ERROR_RANGE = -3, /* Input outside of supported numeric range */
    STRTOX_ERROR_INVAL = -2, /* Invalid data encountered (e.g., "+-") */
    STRTOX_EXPECT_MORE = -1, /* More data expected (e.g. "+") */
    STRTOX_OK = 0,           /* Conversion succeded, number ends at (*end) */
    STRTOX_EXTRA_DATA =
        1 /* Conversion succeded, but the string has extra stuff */
};

static enum strtox_result_e
strtoaint_lim(const char *str, const char **end, asn1c_integer_t *intp) {
	const asn1c_integer_t upper_boundary = ASN_INTEGER_MAX / 10;
	int last_digit_max = ASN_INTEGER_MAX % 10;
	int sign = 1;
	asn1c_integer_t value;

	if(str >= *end) return STRTOX_ERROR_INVAL;

	switch(*str) {
	case '-':
		last_digit_max++;
		sign = -1;
		/* FALL THROUGH */
	case '+':
		str++;
		if(str >= *end) {
			*end = str;
			return STRTOX_EXPECT_MORE;
		}
	}

	for(value = 0; str < (*end); str++) {
		switch(*str) {
		case 0x30: case 0x31: case 0x32: case 0x33: case 0x34:
		case 0x35: case 0x36: case 0x37: case 0x38: case 0x39: {
			int d = *str - '0';
			if(value < upper_boundary) {
				value = value * 10 + d;
			} else if(value == upper_boundary) {
				if(d <= last_digit_max) {
					if(sign > 0) {
						value = value * 10 + d;
					} else {
						sign = 1;
						value = -value * 10 - d;
					}
				} else {
					*end = str;
					return STRTOX_ERROR_RANGE;
				}
			} else {
				*end = str;
				return STRTOX_ERROR_RANGE;
			}
		    }
		    continue;
		default:
		    *end = str;
		    *intp = sign * value;
		    return STRTOX_EXTRA_DATA;
		}
	}

	*end = str;
	*intp = sign * value;
	return STRTOX_OK;
}

int
asn1p_atoi(const char *ptr, asn1c_integer_t *value) {
    const char *end = ptr + strlen(ptr);
    if(strtoaint_lim(ptr, &end, value) == STRTOX_OK) {
        return 0;
    } else {
        return -1;
    }
}

const char *asn1p_itoa(asn1c_integer_t v) {
    static char static_buf[128];
    int ret = asn1p_itoa_s(static_buf, sizeof(static_buf), v);
    if(ret > 0) {
        assert((size_t)ret < sizeof(static_buf));
        return static_buf;
    } else {
        return NULL;
    }
}

const char *asn1p_c_literal(asn1c_integer_t v) {
    /* A small ring: callers may hold two results in one statement. */
    static char ring[8][64];
    static unsigned ring_idx;
    char *buf = ring[ring_idx++ % 8];
    const char *digits;
    int neg = 0;

    if(v == (asn1c_integer_t)(-2147483647L - 1))
        return "(-2147483647L - 1)";
    if(v >= (asn1c_integer_t)(-2147483647L - 1) && v <= (asn1c_integer_t)2147483647L)
        return asn1p_itoa(v);

    /*
     * Beyond 32 bits: <stdint.h> constant macros, so that no literal needs
     * more than a long on a platform where long has 32 bits (C89 warns of
     * a literal too large for long, and gcc/clang of a signed one that
     * "is so large that it is unsigned").
     */
    if(v == (asn1c_integer_t)(-9223372036854775807LL - 1))
        return "(-INT64_C(9223372036854775807) - 1)";
    if(v < 0) {
        if(v < (asn1c_integer_t)(-9223372036854775807LL - 1))
            return asn1p_itoa(v);   /* beyond 64 bits: refused elsewhere */
        neg = 1;
        v = -v;
    } else if(v > (asn1c_integer_t)9223372036854775807LL) {
        digits = asn1p_itoa(v);
        if(!digits)
            return NULL;
        /* asn1p_itoa writes a U suffix after such a value. */
        {
            /* The U suffix and a value beyond 64 bits are not for UINT64_C. */
            size_t n = strlen(digits);
            if(n && digits[n - 1] == 'U') n--;
            if(n > 20 || (n == 20 && strncmp(digits, "18446744073709551615", 20) > 0))
                return digits;
            snprintf(buf, sizeof(ring[0]), "UINT64_C(%.*s)", (int)n, digits);
        }
        return buf;
    }
    digits = asn1p_itoa(v);
    if(!digits)
        return NULL;
    snprintf(buf, sizeof(ring[0]), neg ? "(-INT64_C(%s))" : "INT64_C(%s)",
             digits);
    return buf;
}

static int itoa_core(char *buf, size_t size, asn1c_integer_t v, int usuffix);
int asn1p_itoa_s(char *buf, size_t size, asn1c_integer_t v) {
    return itoa_core(buf, size, v, 1);
}
static int itoa_core(char *buf, size_t size, asn1c_integer_t v, int usuffix) {
    char tmp_buf[128];

    if(v >= LONG_MIN && v < LONG_MAX) {
        int ret = snprintf(buf, size, "%ld", (long)v);
        if(ret < 0 || (size_t)ret >= size) {
            return -1;
        }
        return ret;
    }

    int sign = 0;
    if(v < 0) {
        if(v == ASN_INTEGER_MIN) {
            switch(sizeof(v)) {
            case 16:
                if(size < 41)
                    return -1;
                memcpy(buf, "-170141183460469231731687303715884105728", 41);
                return 40;
            case 8:
                if(size < 21)
                    return -1;
                memcpy(buf, "-9223372036854775808", 21);
                return 20;
            default:
                assert(!"unreachable");
            }
        }

        sign = -1;
        v = -v; /* Ditch the sign */
    }

    assert(v > 1000000000L);
    char restbuf[10] = "000000000\0";
    const char *rest = asn1p_itoa((long)(v % 1000000000L));
    size_t restlen = strlen(rest);
    assert(restlen <= 9);
    memcpy(restbuf + (9 - restlen), rest, restlen);
    rest = restbuf;

    char headbuf[64];
    int hl = itoa_core(headbuf, sizeof(headbuf), v / 1000000000L, 0);
    assert(hl > 0);
    const char *head = headbuf;
    int ret = snprintf(tmp_buf, sizeof(tmp_buf), "%s%s%s", sign ? "-" : "",
                       head, rest);
    if(ret < 0 || (size_t)ret >= size) {
        assert(ret > 0 && (size_t)ret < sizeof(tmp_buf));
        return -1;
    }

    /* Avoid warning with positive values > INT64_MAX, 
       and mark them as an unsigned value */
    if (sign == 0 && usuffix) {
      const char* max_int64 = "9223372036854775807";

      tmp_buf[ret] = 0;
      
      int maxlength = strlen(max_int64);
      int strlength = strlen(tmp_buf);
			     
      if ((strlength > maxlength) || ((strlength == maxlength) && (strcmp(tmp_buf, max_int64) > 0 ))) {
	tmp_buf[ret++] = 'U';
      }
    }
    
    memcpy(buf, tmp_buf, ret);
    buf[ret] = '\0';
    return ret;
}

abuf *
asn1p_integer_as_INTEGER(asn1c_integer_t value) {
    abuf *ab = abuf_new();
    uint8_t buf[sizeof(value) + 1];
    uint8_t *bp = buf;

    do {
        *bp++ = value;
        value >>= 8;
    } while(!((value == 0 && !(bp[-1] & 0x80))
              || (value == -1 && (bp[-1] & 0x80))));

    abuf_printf(ab, "{ (uint8_t *)\"");

    for(const uint8_t *p = bp-1; p >= buf; p--) {
        abuf_printf(ab, "\\x%02x", *p);
    }

    abuf_printf(ab, "\\0\", %zu }", bp - buf);

    return ab;
}
