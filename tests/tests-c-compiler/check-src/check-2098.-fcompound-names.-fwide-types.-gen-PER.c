/*
 * PER fragmentation of length determinants (KNOWN-ISSUES row 722). UPER and
 * APER encodings of values of 16K units and around are compared with octets
 * made here from X.691 11.9.3.5 to 11.9.3.8, decoded and compared.
 */
#undef NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <Iu.h>
#include <Is.h>
#include <Ib.h>
#include <Ie.h>
#include <Os.h>
#include <Li.h>

static unsigned char expected[200000];
static size_t bits;
static int aligned;

static void
put(unsigned long v, int n) {
	while(n--) {
		if((v >> n) & 1) expected[bits / 8] |= 0x80 >> (bits % 8);
		bits++;
	}
}

static void
align(void) {
	if(aligned) bits = (bits + 7) & ~(size_t)7;
}

/* The fragments of n units; unit() appends unit i */
static void
fragments(size_t n, void (*unit)(size_t, const void *), const void *key) {
	size_t pos = 0, i, m;
	for(;;) {
		size_t left = n - pos;
		align();
		if(left < 16384) {
			if(left < 128)
				put(left, 8);
			else
				put(0x8000 | left, 16);
			for(i = 0; i < left; i++) unit(pos + i, key);
			return;
		}
		m = left / 16384 > 4 ? 4 : left / 16384;
		put(0xc0 | m, 8);
		for(i = 0; i < m * 16384; i++) unit(pos + i, key);
		pos += m * 16384;
	}
}

static void
octet(size_t i, const void *key) {
	put(((const unsigned char *)key)[i], 8);
}

static void
three_bits(size_t i, const void *key) {
	(void)key;
	put(i % 8, 3);
}

static unsigned char *
pattern(size_t n) {
	unsigned char *p = calloc(1, n + 1);
	size_t i;
	assert(p);
	for(i = 0; i < n; i++) p[i] = (unsigned char)(i * 7 + 1);
	p[0] = 1;
	p[n - 1] = 0x10;
	return p;
}

static void
begin(int a) {
	memset(expected, 0, sizeof(expected));
	bits = 0;
	aligned = a;
	put(1, 1); /* b */
}

static void
check(const asn_TYPE_descriptor_t *td, const void *st, size_t n) {
	enum asn_transfer_syntax syn =
		aligned ? ATS_ALIGNED_CANONICAL_PER : ATS_UNALIGNED_CANONICAL_PER;
	asn_encode_to_new_buffer_result_t res;
	asn_dec_rval_t rv;
	void *back = 0;
	size_t size;

	put(1, 1); /* c */
	size = (bits + 7) / 8;
	res = asn_encode_to_new_buffer(0, syn, td, st);
	assert(res.buffer);
	if((size_t)res.result.encoded != size
	   || memcmp(res.buffer, expected, size)) {
		printf("%s %s %zu: %zd octets, expected %zu\n", td->name,
			   aligned ? "APER" : "UPER", n, res.result.encoded, size);
		assert(!"encoding");
	}
	rv = asn_decode(0, syn, td, &back, expected, size);
	assert(rv.code == RC_OK);
	assert(rv.consumed == size);
	assert(td->op->compare_struct(td, st, back) == 0);
	ASN_STRUCT_FREE(*td, back);
	free(res.buffer);
}

#define INTEGER_CASE(T, ext, value, offset)                          \
	do {                                                             \
		T##_t t;                                                     \
		memset(&t, 0, sizeof(t));                                    \
		t.b = 1;                                                     \
		t.c = 1;                                                     \
		t.v.buf = (value);                                           \
		t.v.size = n;                                                \
		begin(a);                                                    \
		if(ext) put(1, 1); /* outside the extension root */          \
		fragments(n, octet, offset);                                 \
		check(&asn_DEF_##T, &t, n);                                  \
	} while(0)

int
main(void) {
	static const size_t sizes[] = {16383, 16384, 16385, 32768,
								   49152, 65535, 65536, 65537, 81920};
	/* 100000000000000000000 */
	static const unsigned char lb[] = {5, 0x6b, 0xc7, 0x5e, 0x2d,
									   0x63, 0x10, 0, 0};
	size_t k, i;
	int a;

	for(k = 0; k < sizeof(sizes) / sizeof(sizes[0]); k++) {
		size_t n = sizes[k];
		unsigned char *v = pattern(n);
		unsigned char *sum = pattern(n);
		unsigned carry = 0;

		for(i = 0; i < n; i++) {
			unsigned t = sum[n - 1 - i] + (i < 9 ? lb[8 - i] : 0) + carry;
			sum[n - 1 - i] = (unsigned char)t;
			carry = t >> 8;
		}

		for(a = 0; a < 2; a++) {
			Os_t os;
			Li_t li;

			INTEGER_CASE(Iu, 0, v, v);
			INTEGER_CASE(Is, 0, v, v);
			INTEGER_CASE(Ib, 0, sum, v); /* the offset from lb */
			INTEGER_CASE(Ie, 1, v, v);

			memset(&os, 0, sizeof(os));
			os.b = 1;
			os.c = 1;
			os.v.buf = v;
			os.v.size = n;
			begin(a);
			fragments(n, octet, v);
			check(&asn_DEF_Os, &os, n);

			memset(&li, 0, sizeof(li));
			li.b = 1;
			li.c = 1;
			for(i = 0; i < n; i++) {
				asn_int_t *e = malloc(sizeof(*e));
				assert(e);
				*e = i % 8;
				assert(ASN_SEQUENCE_ADD(&li.v.list, (void *)e) == 0);
			}
			begin(a);
			fragments(n, three_bits, 0);
			check(&asn_DEF_Li, &li, n);
			ASN_STRUCT_RESET(asn_DEF_Li, &li);
		}
		free(v);
		free(sum);
	}
	return 0;
}
