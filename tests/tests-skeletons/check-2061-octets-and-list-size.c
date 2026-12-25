/*
 * The octets of an INTEGER made from a number are the fewest that hold it
 * (X.690 8.3.2), and asn_set_add() refuses an element when the size of the
 * list, an int, cannot grow any more (KNOWN-ISSUES row 711).
 */
#undef  NDEBUG
#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <string.h>

#include <INTEGER.h>
#include <asn_SET_OF.h>

static void
is(const INTEGER_t *st, const char *octets, size_t size) {
    assert(st->size == size);
    assert(memcmp(st->buf, octets, size) == 0);
}

static void
check(int64_t value, const char *octets, size_t size) {
    INTEGER_t st;
    intmax_t back = 0;

    memset(&st, 0, sizeof(st));
    assert(asn_imax2INTEGER(&st, value) == 0);
    is(&st, octets, size);
    assert(asn_INTEGER2imax(&st, &back) == 0 && back == value);
    /* the second time in place of the first value */
    assert(asn_int642INTEGER(&st, value) == 0);
    is(&st, octets, size);
    if(value >= 0) {
        assert(asn_umax2INTEGER(&st, (uintmax_t)value) == 0);
        is(&st, octets, size);
        assert(asn_uint642INTEGER(&st, (uint64_t)value) == 0);
        is(&st, octets, size);
    }
    ASN_STRUCT_RESET(asn_DEF_INTEGER, &st);
}

#define CHECK(value, octets) check(value, octets, sizeof(octets) - 1)

int
main() {
    A_SET_OF(int) list;
    int element = 0;

    CHECK(0, "\x00");
    CHECK(1, "\x01");
    CHECK(-1, "\xff");
    CHECK(127, "\x7f");
    CHECK(128, "\x00\x80");
    CHECK(255, "\x00\xff");
    CHECK(256, "\x01\x00");
    CHECK(-128, "\x80");
    CHECK(-129, "\xff\x7f");
    CHECK(-256, "\xff\x00");
    CHECK(-257, "\xfe\xff");
    CHECK(32767, "\x7f\xff");
    CHECK(32768, "\x00\x80\x00");
    CHECK(-32768, "\x80\x00");
    CHECK(-32769, "\xff\x7f\xff");
    CHECK(INT64_MAX, "\x7f\xff\xff\xff\xff\xff\xff\xff");
    CHECK(INT64_MIN, "\x80\x00\x00\x00\x00\x00\x00\x00");

    /* A full list of the largest size: refused before the array is touched */
    memset(&list, 0, sizeof(list));
    list.count = list.size = INT_MAX / 2 + 1;
    errno = 0;
    assert(asn_set_add(&list, &element) == -1);
    assert(errno == ENOMEM);
    assert(list.array == 0 && list.count == INT_MAX / 2 + 1);

    return 0;
}
