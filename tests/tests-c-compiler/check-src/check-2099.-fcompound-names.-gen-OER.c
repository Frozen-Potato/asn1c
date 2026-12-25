/*
 * OER preambles of two octets (KNOWN-ISSUES row 726): every combination of the
 * eight root components with and without the extension addition. The octets
 * are made here from X.696 16.2 to 16.5; they are decoded whole and in pieces
 * of every size. A member follows the SEQUENCE (SET), which a decoder that
 * takes too many or too few octets gets wrong.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <InSeq.h>
#include <InSet.h>

static size_t
expected(unsigned present, int ext, unsigned char *out) {
	size_t n = 0;
	int i;
	/* 16.2: extension bit, 8 presence bits, 7 unused bits */
	unsigned preamble = ((unsigned)ext << 15) | (present << 7);
	out[n++] = preamble >> 8;
	out[n++] = preamble & 0xff;
	for(i = 0; i < 8; i++)
		if(present & (0x80 >> i)) out[n++] = 10 + i;
	if(ext) {
		out[n++] = 2;    /* 16.4.1: length */
		out[n++] = 7;    /* 16.4.2: unused bits */
		out[n++] = 0x80; /* 16.4.3: x is there */
		out[n++] = 1;    /* 16.5.1: open type */
		out[n++] = 99;
	}
	out[n++] = 0x5a; /* t */
	return n;
}

static void
check(const asn_TYPE_descriptor_t *td, const void *st,
	  const unsigned char *buf, size_t size) {
	asn_encode_to_new_buffer_result_t res;
	size_t step;

	res = asn_encode_to_new_buffer(0, ATS_CANONICAL_OER, td, st);
	assert(res.buffer);
	assert((size_t)res.result.encoded == size);
	assert(memcmp(res.buffer, buf, size) == 0);
	free(res.buffer);

	for(step = 1; step <= size; step++) {
		void *back = 0;
		size_t used = 0, avail = step;
		asn_dec_rval_t rv;
		for(;;) {
			if(avail > size) avail = size;
			rv = oer_decode(0, td, &back, buf + used, avail - used);
			used += rv.consumed;
			if(rv.code != RC_WMORE || avail == size) break;
			avail += step;
		}
		if(rv.code != RC_OK || used != size
		   || td->op->compare_struct(td, st, back)) {
			printf("%s: code %d, %zu of %zu octets, step %zu\n", td->name,
				   rv.code, used, size, step);
			assert(!"decoding");
		}
		ASN_STRUCT_FREE(*td, back);
	}
}

#define CASE(T)                                                          \
	do {                                                                 \
		T##_t t;                                                         \
		long v[8], x = 99;                                               \
		long **member[8] = {&t.s.a0, &t.s.a1, &t.s.a2, &t.s.a3,          \
							&t.s.a4, &t.s.a5, &t.s.a6, &t.s.a7};         \
		int i;                                                           \
		memset(&t, 0, sizeof(t));                                        \
		t.t = 0x5a;                                                      \
		for(i = 0; i < 8; i++) {                                         \
			v[i] = 10 + i;                                               \
			if(present & (0x80 >> i)) *member[i] = &v[i];                \
		}                                                                \
		if(ext) t.s.x = &x;                                              \
		check(&asn_DEF_##T, &t, buf, size);                              \
	} while(0)

int
main(void) {
	unsigned present;
	int ext;

	for(present = 0; present < 256; present++) {
		for(ext = 0; ext < 2; ext++) {
			unsigned char buf[32];
			size_t size = expected(present, ext, buf);
			CASE(InSeq);
			CASE(InSet);
		}
	}
	return 0;
}
