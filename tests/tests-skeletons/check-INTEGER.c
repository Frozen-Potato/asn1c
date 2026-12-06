#include <stdio.h>
#include <assert.h>
#include <limits.h>
#include <string.h>
#include <errno.h>
#include <inttypes.h>

#include <asn_application.h>
#include <INTEGER.h>

#define CHECK_XER(a,b,c)        check_xer(__LINE__, a, b, c)

static char *shared_scratch_start;

static int _print2buf(const void *buf, size_t size, void *key) {
	(void)key;
	memcpy(shared_scratch_start, buf, size);
	shared_scratch_start += size;
	*shared_scratch_start = '\0';	/* 0-termination */
	return 0;
}

/*
 * check() and check_unsigned() test the kept long compatibility wrappers
 * (asn_INTEGER2long(), asn_long2INTEGER() and the unsigned twins); every value
 * they are given fits in 32 bits, so they hold wherever long is 32 or 64 bits.
 */
static void
check(uint8_t *buf, size_t size, long check_long, int check_ret) {
	char scratch[128];
	char verify[32];
	INTEGER_t val;
	uint8_t *buf_end = buf + size;
	int ret;
	long rlong = 123;

	assert(buf);
	assert(size > 0);

	val.buf = buf;
	val.size = size;

	printf("Testing: [");
	for(; buf < buf_end; buf++) {
		if(buf != val.buf) printf(":");
		printf("%02x", *buf);
	}
	printf("]: ");

	ret = asn_INTEGER2long(&val, &rlong);
	printf(" (%ld, %d) vs (%ld, %d)\n",
		rlong, ret, check_long, check_ret);
	assert(ret == check_ret);
	printf("%ld %ld\n", rlong, check_long);
	assert(rlong == check_long);

	if(check_ret == 0) {
		INTEGER_t val2;
		long rlong2;
		val2.buf = 0;
		val2.size = 0;
		ret = asn_long2INTEGER(&val2, rlong);
		assert(ret == 0);
		assert(val2.buf);
		assert(val2.size <= val.size);	/* At least as compact */
		ret = asn_INTEGER2long(&val, &rlong2);
		assert(ret == 0);
		assert(rlong == rlong2);
		ASN_STRUCT_RESET(asn_DEF_INTEGER, &val2);
	}

	shared_scratch_start = scratch;
	ret = INTEGER_print(&asn_DEF_INTEGER, &val, 0, _print2buf, scratch);
	assert(shared_scratch_start < scratch + sizeof(scratch));
	assert(ret == 0);
	ret = snprintf(verify, sizeof(verify), "%ld", check_long);
	assert(ret < 0 || (size_t)ret < sizeof(verify));
	ret = strcmp(scratch, verify);
	printf("         [%s] vs [%s]: %d%s\n",
		scratch, verify, ret,
		(check_ret == -1)?" (expected to fail)":""
		);
	if(check_ret == -1) {
		assert(strcmp(scratch, verify));
	} else {
		assert(strcmp(scratch, verify) == 0);
	}
}

static void
check_unsigned(uint8_t *buf, int size, unsigned long check_long, int check_ret) {
	char scratch[128];
	char verify[32];
	INTEGER_t val;
	uint8_t *buf_end = buf + size;
	int ret;
	unsigned long rlong = 123;

	assert(buf);
	assert(size >= 0);

	val.buf = buf;
	val.size = size;

	printf("Testing: [");
	for(; buf < buf_end; buf++) {
		if(buf != val.buf) printf(":");
		printf("%02x", *buf);
	}
	printf("]: ");

	ret = asn_INTEGER2ulong(&val, &rlong);
	printf(" (%lu, %d) vs (%lu, %d)\n",
		rlong, ret, check_long, check_ret);
	assert(ret == check_ret);
	assert(rlong == check_long);

	if(check_ret == 0) {
		INTEGER_t val2;
		unsigned long rlong2;
		val2.buf = 0;
		val2.size = 0;
		ret = asn_ulong2INTEGER(&val2, rlong);
		assert(ret == 0);
		assert(val2.buf);
		if(val2.size > val.size) {
			/* At least as compact */
			printf("val2.size=%d, val.size=%d\n",
				(int)val2.size, (int)val.size);
			assert(val2.size <= val.size);
		}
		ret = asn_INTEGER2ulong(&val, &rlong2);
		assert(ret == 0);
		assert(rlong == rlong2);
		ASN_STRUCT_RESET(asn_DEF_INTEGER, &val2);
	}

	return;

	shared_scratch_start = scratch;
	ret = INTEGER_print(&asn_DEF_INTEGER, &val, 0, _print2buf, scratch);
	assert(shared_scratch_start < scratch + sizeof(scratch));
	assert(ret == 0);
	ret = snprintf(verify, sizeof(verify), "%lu", check_long);
	assert(ret < (int)sizeof(verify));
	ret = strcmp(scratch, verify);
	printf("         [%s] vs [%s]: %d%s\n",
		scratch, verify, ret,
		(check_ret == -1)?" (expected to fail)":""
		);
	if(check_ret == -1) {
		assert(strcmp(scratch, verify));
	} else {
		assert(strcmp(scratch, verify) == 0);
	}
}

static void
check_xer(int lineno, int tofail, char *xmldata, asn_int_t orig_value) {
	INTEGER_t *st = 0;
	asn_dec_rval_t rc;
	asn_int_t value;
	int ret;

	printf("%03d: [%s] vs %" ASN_PRId_INT ": ", lineno, xmldata, orig_value);

	rc = xer_decode(0, &asn_DEF_INTEGER, (void *)&st,
		xmldata, strlen(xmldata));
	if(rc.code != RC_OK) {
		assert(tofail);
		printf("\tfailed, as expected\n");
		ASN_STRUCT_FREE(asn_DEF_INTEGER, st);
		return;
	}
        if(tofail) {
                printf("\tnot failed, as expected!\n");
	        assert(!tofail);
        }

	ret = asn_INTEGER2int64(st, &value);
	assert(ret == 0);

	printf("\t%" ASN_PRId_INT "\n", value);

	assert(value == orig_value);

	ASN_STRUCT_FREE(asn_DEF_INTEGER, st);
}

/* Compile-time: asn_int_t is exactly 64 bits wide. */
typedef char check_asn_int_size[(sizeof(asn_int_t) == 8 && sizeof(asn_uint_t) == 8) ? 1 : -1];

/* asn_INTEGER2int64()/asn_INTEGER2uint64() against an expected result. */
static void
check64(const uint8_t *buf, size_t size, int ok_i, int64_t vi, int ok_u, uint64_t vu) {
	INTEGER_t st;
	int64_t i = 0x5555;
	uint64_t u = 0x5555;
	uint8_t copy[16];
	assert(size <= sizeof(copy));
	memcpy(copy, buf, size);
	st.buf = copy;
	st.size = size;
	errno = 0;
	if(ok_i) {
		assert(asn_INTEGER2int64(&st, &i) == 0 && i == vi);
	} else {
		assert(asn_INTEGER2int64(&st, &i) == -1 && errno == ERANGE && i == 0x5555);
	}
	errno = 0;
	if(ok_u) {
		assert(asn_INTEGER2uint64(&st, &u) == 0 && u == vu);
	} else {
		assert(asn_INTEGER2uint64(&st, &u) == -1 && errno == ERANGE && u == 0x5555);
	}
}

/*
 * asn_INTEGER_cmp_bound(): the sign of the result, for (a) against (b), where
 * both are two's complement octets in any (possibly redundant) form.
 */
static void
check_cmp_bound(uint8_t *a, size_t asize, const uint8_t *b, size_t bsize,
                int expect) {
	INTEGER_t val;
	int ret;

	val.buf = a;
	val.size = asize;
	ret = asn_INTEGER_cmp_bound(&val, b, bsize);
	assert((ret < 0) == (expect < 0));
	assert((ret > 0) == (expect > 0));
	assert((ret == 0) == (expect == 0));
}

static void
check_cmp_bounds(void) {
	/* 2^64 = 01 00 .. 00 (9 octets), 2^64-1 = 00 ff .. ff or ff .. ff */
	static uint8_t p64[] = { 1, 0, 0, 0, 0, 0, 0, 0, 0 };
	static uint8_t p64p1[] = { 1, 0, 0, 0, 0, 0, 0, 0, 1 };
	static uint8_t p64m1[] = { 0, 255, 255, 255, 255, 255, 255, 255, 255 };
	static uint8_t p64m1b[] = { 255, 255, 255, 255, 255, 255, 255, 255 };
	static uint8_t n63m1[] = { 255, 127, 255, 255, 255, 255, 255, 255, 255 };
	static uint8_t n63[] = { 128, 0, 0, 0, 0, 0, 0, 0 };
	/* 2^127-1 (16 octets), -2^127 (16 octets), 2^127 (17), -2^127-1 (17) */
	static uint8_t p127m1[] = { 127, 255, 255, 255, 255, 255, 255, 255,
		255, 255, 255, 255, 255, 255, 255, 255 };
	static uint8_t n127[] = { 128, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0 };
	static uint8_t p127[] = { 0, 128, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0 };
	static uint8_t n127m1[] = { 255, 127, 255, 255, 255, 255, 255, 255,
		255, 255, 255, 255, 255, 255, 255, 255, 255 };
	/* 10^29 = 0x1431e0fae6d7217caa0000000 (13 octets) */
	static uint8_t e29[] = { 0x01, 0x43, 0x1e, 0x0f, 0xae, 0x6d, 0x72,
		0x17, 0xca, 0xa0, 0x00, 0x00, 0x00 };
	static uint8_t e29p1[] = { 0x01, 0x43, 0x1e, 0x0f, 0xae, 0x6d, 0x72,
		0x17, 0xca, 0xa0, 0x00, 0x00, 0x01 };
	static uint8_t ne29[] = { 0xfe, 0xbc, 0xe1, 0xf0, 0x51, 0x92, 0x8d,
		0xe8, 0x35, 0x60, 0x00, 0x00, 0x00 };
	static uint8_t zero[] = { 0 };
	static uint8_t five[] = { 5 };
	static uint8_t five_wide[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5 };
	static uint8_t m1[] = { 255 };
	static uint8_t m1_wide[] = { 255, 255, 255, 255, 255 };
	static uint8_t m128[] = { 128 };
	static uint8_t m128_wide[] = { 255, 255, 128 };
	static uint8_t m129[] = { 255, 127 };
	static uint8_t p128[] = { 0, 128 };
	static uint8_t p128_wide[] = { 0, 0, 0, 128 };
	INTEGER_t none;

#define	CMP(a, b, e)	check_cmp_bound(a, sizeof(a), b, sizeof(b), e)

	/* Equal, in minimal and in redundant forms */
	CMP(p64, p64, 0);
	CMP(five, five_wide, 0);
	CMP(five_wide, five, 0);
	CMP(m1, m1_wide, 0);
	CMP(m1_wide, m1, 0);
	CMP(m128, m128_wide, 0);
	CMP(m128_wide, m128, 0);
	CMP(p128, p128_wide, 0);
	CMP(p64m1, p64m1, 0);
	CMP(e29, e29, 0);
	CMP(ne29, ne29, 0);
	CMP(p127m1, p127m1, 0);
	CMP(n127, n127, 0);

	/* Same sign, different sizes */
	CMP(p64, p64m1, 1);
	CMP(p64m1, p64, -1);
	CMP(p64p1, p64, 1);
	CMP(p64, p64p1, -1);
	CMP(p64m1b, p64m1, -1);		/* 0xff..ff as 8 octets is negative */
	CMP(five, p64, -1);
	CMP(p64, five, 1);
	CMP(p127, p127m1, 1);
	CMP(p127m1, p127, -1);
	CMP(e29p1, e29, 1);
	CMP(e29, e29p1, -1);
	CMP(n127, n127m1, 1);
	CMP(n127m1, n127, -1);
	CMP(n63m1, n63, -1);
	CMP(n63, n63m1, 1);
	CMP(m129, m128, -1);
	CMP(m128, m129, 1);
	CMP(m128_wide, m129, 1);
	CMP(m129, m128_wide, -1);
	CMP(m1, m128, 1);
	CMP(m128, m1, -1);

	/* Different signs */
	CMP(five, m1, 1);
	CMP(m1, five, -1);
	CMP(p64, ne29, 1);
	CMP(ne29, p64, -1);
	CMP(e29, ne29, 1);
	CMP(ne29, e29, -1);
	CMP(p127m1, n127, 1);
	CMP(n127, p127m1, -1);
	CMP(p128, m128, 1);
	CMP(m128, p128_wide, -1);

	/* Zero: the empty INTEGER, the empty bound, redundant zeros */
	none.buf = 0;
	none.size = 0;
	assert(asn_INTEGER_cmp_bound(&none, zero, sizeof(zero)) == 0);
	assert(asn_INTEGER_cmp_bound(&none, five, sizeof(five)) < 0);
	assert(asn_INTEGER_cmp_bound(&none, m1, sizeof(m1)) > 0);
	assert(asn_INTEGER_cmp_bound(&none, p64, sizeof(p64)) < 0);
	assert(asn_INTEGER_cmp_bound(&none, ne29, sizeof(ne29)) > 0);
	assert(asn_INTEGER_cmp_bound(&none, 0, 0) == 0);
	assert(asn_INTEGER_cmp_bound(0, zero, sizeof(zero)) == 0);
	assert(asn_INTEGER_cmp_bound(0, five, sizeof(five)) < 0);
	assert(asn_INTEGER_cmp_bound(0, 0, 0) == 0);
	CMP(zero, zero, 0);
	CMP(five_wide, zero, 1);
	CMP(zero, five_wide, -1);
	CMP(m1_wide, zero, -1);
	{
		INTEGER_t v;
		v.buf = five;
		v.size = sizeof(five);
		assert(asn_INTEGER_cmp_bound(&v, 0, 0) > 0);
		v.buf = m1;
		v.size = sizeof(m1);
		assert(asn_INTEGER_cmp_bound(&v, 0, 0) < 0);
	}
#undef	CMP
}

int
main() {
	uint8_t buf1[] = { 1 };
	uint8_t buf2[] = { 0xff };
	uint8_t buf3[] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };
	uint8_t buf4[] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xf0 };
	uint8_t buf5[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1 };
	uint8_t buf6[] = { 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
	uint8_t buf7[] = { 0xff, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };
	uint8_t buf8[] = { 0x7f, 0x7e, 0x7d, 0x7c };
	uint8_t buf9[] = { 0, 0x7f, 0x7e, 0x7d, 0x7c };
	uint8_t buf10[] = { 0, 0, 0, 0, 0, 0, 0x7f, 0x7e, 0x7d, 0x7c };
	uint8_t buf11[] = { 0x80, 0, 0, 0 };
	uint8_t buf12[] = { 0x80, 0 };
	uint8_t buf13[] = { 0x80 };
	uint8_t buf14[] = { 0x00, 0x80, 0x00, 0x00 };
	uint8_t buf15[] = { 0x00, 0x80, 0x00, 0x00, 0x00 };
	uint8_t buf16[] = { 0x00, 0xff, 0xff, 0x00, 0x00 };

	check_cmp_bounds();

#define	UCHECK(buf, val, ret)	check_unsigned(buf, sizeof(buf), val, ret)

#define	CHECK(buf, val, ret)	check(buf, sizeof(buf), val, ret)

	CHECK(buf1, 1, 0);
	CHECK(buf2, -1, 0);
	CHECK(buf3, -1, 0);
	CHECK(buf4, -16, 0);
	CHECK(buf5, 257, 0);
	CHECK(buf6, 123, -1);
	CHECK(buf7, 123, -1);
	CHECK(buf8, 0x7F7E7D7C, 0);
	CHECK(buf9, 0x7F7E7D7C, 0);
	CHECK(buf10, 0x7F7E7D7C, 0);
	UCHECK(buf10, 0x7F7E7D7C, 0);
	CHECK(buf11, -2147483647-1, 0);	/* 0x80000000 */
	CHECK(buf12, -32768, 0);
	CHECK(buf13, -128, 0);
	UCHECK(buf14, 0x800000, 0);
	UCHECK(buf15, 0x80000000UL, 0);
	UCHECK(buf16, 0xffff0000UL, 0);

	{
		static const uint8_t z0[] = { 0 };
		static const uint8_t p1[] = { 1 };
		static const uint8_t m1[] = { 0xff };
		static const uint8_t m256[] = { 0xff, 0x00 };
		static const uint8_t imin[] = { 0x80, 0, 0, 0, 0, 0, 0, 0 };
		static const uint8_t imax[] = { 0x7f, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };
		static const uint8_t p63[] = { 0, 0x80, 0, 0, 0, 0, 0, 0, 0 };
		static const uint8_t umax[] = { 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };
		static const uint8_t p64[] = { 1, 0, 0, 0, 0, 0, 0, 0, 0 };
		static const uint8_t imin1[] = { 0xff, 0x7f, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };
		static const uint8_t pad0[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5 };
		static const uint8_t padf[] = { 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xfe };
		char pb[64];
		INTEGER_t empty;

		check64(z0, sizeof(z0), 1, 0, 1, 0);
		check64(p1, sizeof(p1), 1, 1, 1, 1);
		check64(m1, sizeof(m1), 1, -1, 0, 0);
		check64(m256, sizeof(m256), 1, -256, 0, 0);
		check64(imin, sizeof(imin), 1, INT64_MIN, 0, 0);
		check64(imax, sizeof(imax), 1, INT64_MAX, 1, (uint64_t)INT64_MAX);
		check64(p63, sizeof(p63), 0, 0, 1, (uint64_t)1 << 63);
		check64(umax, sizeof(umax), 0, 0, 1, UINT64_MAX);
		check64(p64, sizeof(p64), 0, 0, 0, 0);
		check64(imin1, sizeof(imin1), 0, 0, 0, 0);
		check64(pad0, sizeof(pad0), 1, 5, 1, 5);
		check64(padf, sizeof(padf), 1, -2, 0, 0);

		empty.buf = 0;
		empty.size = 0;
		errno = 0;
		assert(asn_INTEGER2int64(&empty, (int64_t *)pb) == -1 && errno == EINVAL);
		errno = 0;
		assert(asn_INTEGER2uint64(&empty, (uint64_t *)pb) == -1 && errno == EINVAL);

		assert(sizeof(asn_int_t) == 8 && sizeof(asn_uint_t) == 8);
		assert(ASN_INT_MIN == INT64_MIN && ASN_INT_MAX == INT64_MAX);
		assert(ASN_UINT_MAX == UINT64_MAX);
		snprintf(pb, sizeof(pb), "%" ASN_PRId_INT " %" ASN_PRIu_INT,
			(asn_int_t)INT64_MIN, (asn_uint_t)UINT64_MAX);
		assert(strcmp(pb, "-9223372036854775808 18446744073709551615") == 0);
	}

#ifdef  TEST_64BIT
	{
		/* asn_uint642INTEGER() must not go through a signed intmax_t */
		uint8_t buf17[] = { 0, 0x80, 0, 0, 0, 0, 0, 0, 0 };
		uint8_t buf18[] = { 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };
		INTEGER_t big;
		uint64_t u = 0;
		int64_t l = 0;

		big.buf = 0;
		big.size = 0;
		assert(asn_uint642INTEGER(&big, UINT64_MAX) == 0);
		assert(big.size == sizeof(buf18));
		assert(memcmp(big.buf, buf18, sizeof(buf18)) == 0);
		assert(asn_INTEGER2uint64(&big, &u) == 0 && u == UINT64_MAX);
		assert(asn_INTEGER2int64(&big, &l) == -1);	/* does not fit */
		ASN_STRUCT_RESET(asn_DEF_INTEGER, &big);

		assert(asn_uint642INTEGER(&big, (uint64_t)INT64_MAX + 1) == 0);
		assert(big.size == sizeof(buf17));
		assert(memcmp(big.buf, buf17, sizeof(buf17)) == 0);
		ASN_STRUCT_RESET(asn_DEF_INTEGER, &big);
	}

	if(sizeof(long) == 8) {
		/* The same through the long wrappers, where long is 64 bits */
		uint8_t buf17[] = { 0, 0x80, 0, 0, 0, 0, 0, 0, 0 };
		uint8_t buf18[] = { 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };
		INTEGER_t big;
		unsigned long u = 0;
		long l = 0;

		UCHECK(buf17, (unsigned long)LONG_MAX + 1, 0);
		UCHECK(buf18, ULONG_MAX, 0);

		big.buf = 0;
		big.size = 0;
		assert(asn_ulong2INTEGER(&big, ULONG_MAX) == 0);
		assert(big.size == sizeof(buf18));
		assert(memcmp(big.buf, buf18, sizeof(buf18)) == 0);
		assert(asn_INTEGER2ulong(&big, &u) == 0 && u == ULONG_MAX);
		assert(asn_INTEGER2long(&big, &l) == -1);	/* does not fit */
		ASN_STRUCT_RESET(asn_DEF_INTEGER, &big);

		assert(asn_ulong2INTEGER(&big, (unsigned long)LONG_MAX + 1) == 0);
		assert(big.size == sizeof(buf17));
		assert(memcmp(big.buf, buf17, sizeof(buf17)) == 0);
		ASN_STRUCT_RESET(asn_DEF_INTEGER, &big);
	}
#endif

	{
		/*
		 * The long wrappers range-check to the width of long: a value
		 * outside 32 bits is rejected where long is 32 bits wide.
		 */
		INTEGER_t v;
		long l = 0;
		unsigned long u = 0;

		v.buf = 0;
		v.size = 0;
		assert(asn_int642INTEGER(&v, 2147483648LL) == 0);
		errno = 0;
		if(sizeof(long) == 4) {
			assert(asn_INTEGER2long(&v, &l) == -1 && errno == ERANGE);
		} else {
			assert(asn_INTEGER2long(&v, &l) == 0);
			assert((long long)l == 2147483648LL);
		}
		assert(asn_INTEGER2ulong(&v, &u) == 0 && u == 2147483648UL);
		assert(asn_uint642INTEGER(&v, 4294967296ULL) == 0);
		errno = 0;
		if(sizeof(long) == 4) {
			assert(asn_INTEGER2ulong(&v, &u) == -1 && errno == ERANGE);
		} else {
			assert(asn_INTEGER2ulong(&v, &u) == 0);
			assert((unsigned long long)u == 4294967296ULL);
		}
		ASN_STRUCT_RESET(asn_DEF_INTEGER, &v);
	}

	CHECK_XER(-1, "", 0);
	CHECK_XER(-1, "<INTEGER></INTEGER>", 0);
	CHECK_XER(-1, "<INTEGER> </INTEGER>", 0);
	CHECK_XER(-1, "<INTEGER>-</INTEGER>", 0);
	CHECK_XER(-1, "<INTEGER>+</INTEGER>", 0);
	CHECK_XER(-1, "<INTEGER>+-</INTEGER>", 0);
	CHECK_XER(-1, "<INTEGER> -</INTEGER>", 0);
	CHECK_XER(-1, "<INTEGER> +</INTEGER>", 0);
	CHECK_XER(-1, "<INTEGER> +-</INTEGER>", 0);
	CHECK_XER(-1, "<INTEGER>- </INTEGER>", 0);
	CHECK_XER(-1, "<INTEGER>+ </INTEGER>", 0);
	CHECK_XER(-1, "<INTEGER>+- </INTEGER>", 0);
	CHECK_XER(-1, "<INTEGER> - </INTEGER>", 0);
	CHECK_XER(-1, "<INTEGER> + </INTEGER>", 0);
	CHECK_XER(-1, "<INTEGER> +- </INTEGER>", 0);
	CHECK_XER(-1, "<INTEGER>+0</INTEGER>", 0);
	CHECK_XER(-1, "<INTEGER>-0</INTEGER>", 0);
	CHECK_XER(-1, "<INTEGER>+1</INTEGER>", 1);
	CHECK_XER(0, "<INTEGER>-1</INTEGER>", -1);
	CHECK_XER(0, "<INTEGER>1</INTEGER>", 1);
	CHECK_XER(0, "<INTEGER>-15</INTEGER>", -15);
	CHECK_XER(-1, "<INTEGER>+15</INTEGER>", 15);
	CHECK_XER(0, "<INTEGER>15</INTEGER>", 15);
	CHECK_XER(0, "<INTEGER> 15</INTEGER>", 15);
	CHECK_XER(0, "<INTEGER> 15 </INTEGER>", 15);
	CHECK_XER(0, "<INTEGER>15 </INTEGER>", 15);
	CHECK_XER(-1, "<INTEGER> +15 </INTEGER>", 15);
	CHECK_XER(-1, "<INTEGER> +15 -</INTEGER>", 0);
	CHECK_XER(-1, "<INTEGER> +15 1</INTEGER>", 0);
	CHECK_XER(-1, "<INTEGER>+ 15</INTEGER>", 0);
	CHECK_XER(-1, "<INTEGER>12<z>34</INTEGER>", 0);
	CHECK_XER(-1, "<INTEGER>12 <z>34</INTEGER>", 0);
	CHECK_XER(-1, "<INTEGER>12 <z></INTEGER>", 0);
	CHECK_XER(0, "<INTEGER>1234</INTEGER>", 1234);
	CHECK_XER(-1, "<INTEGER>1234 5678</INTEGER>", 0);
	CHECK_XER(0, "<INTEGER>-2147483647</INTEGER>", -2147483647);
	CHECK_XER(0, "<INTEGER>-2147483648</INTEGER>", -2147483647-1);
	CHECK_XER(-1, "<INTEGER>+2147483647</INTEGER>", 2147483647);
	CHECK_XER(0, "<INTEGER>2147483647</INTEGER>", 2147483647);
#ifdef  TEST_64BIT
	{
		CHECK_XER(0, "<INTEGER>-2147483649</INTEGER>", -2147483649);
		CHECK_XER(0, "<INTEGER>2147483648</INTEGER>", 2147483648);
		CHECK_XER(0, "<INTEGER>2147483649</INTEGER>", 2147483649);
		CHECK_XER(0, "<INTEGER>3147483649</INTEGER>", 3147483649);
		CHECK_XER(0, "<INTEGER>4147483649</INTEGER>", 4147483649);
		CHECK_XER(0, "<INTEGER>5147483649</INTEGER>", 5147483649);
		CHECK_XER(0, "<INTEGER>9147483649</INTEGER>", 9147483649);
		CHECK_XER(0, "<INTEGER>9999999999</INTEGER>", 9999999999);
		CHECK_XER(0, "<INTEGER>9223372036854775807</INTEGER>", 9223372036854775807);
		CHECK_XER(-1, "<INTEGER>9223372036854775808</INTEGER>", 0);
		CHECK_XER(-1, "<INTEGER>10223372036854775807</INTEGER>", 0);
		CHECK_XER(-1, "<INTEGER>50223372036854775807</INTEGER>", 0);
		CHECK_XER(-1, "<INTEGER>100223372036854775807</INTEGER>", 0);
		CHECK_XER(-1, "<INTEGER>500223372036854775807</INTEGER>", 0);
		CHECK_XER(0, "<INTEGER>-9223372036854775808</INTEGER>", -9223372036854775807-1);
		CHECK_XER(-1, "<INTEGER>-9223372036854775809</INTEGER>", 0);
		CHECK_XER(-1, "<INTEGER>-10223372036854775807</INTEGER>", 0);
		CHECK_XER(-1, "<INTEGER>-50223372036854775807</INTEGER>", 0);
		CHECK_XER(-1, "<INTEGER>-100223372036854775807</INTEGER>", 0);
		CHECK_XER(-1, "<INTEGER>-500223372036854775807</INTEGER>", 0);
	}
#endif

	return 0;
}
