#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <L.h>
#include <S.h>
#include <M.h>

static uint8_t out[512];
static size_t out_size;

static int
keep(const void *buf, size_t size, void *key) {
	(void)key;
	assert(out_size + size <= sizeof(out));
	memcpy(out + out_size, buf, size);
	out_size += size;
	return 0;
}

/*
 * Decode buf[0..upto) as it arrives, (step) octets at a time. Each call gets
 * the octets not consumed yet, in a block of their own.
 */
static asn_dec_rval_t
pieces(const asn_TYPE_descriptor_t *td, void **st, const uint8_t *buf,
       size_t upto, size_t step) {
	size_t off = 0;
	size_t avail = 0;
	asn_dec_rval_t rv;

	do {
		uint8_t *tmp;
		size_t n;
		avail = upto - avail > step ? avail + step : upto;
		n = avail - off;
		tmp = malloc(n ? n : 1);
		assert(tmp);
		memcpy(tmp, buf + off, n);
		rv = oer_decode(0, td, st, tmp, n);
		free(tmp);
		assert(rv.consumed <= n);
		off += rv.consumed;
	} while(rv.code == RC_WMORE && avail < upto);

	rv.consumed = off;
	return rv;
}

static void
check(const asn_TYPE_descriptor_t *td, const uint8_t *buf, size_t size) {
	size_t step, cut;

	for(step = 1; step <= size; step++) {
		void *st = NULL;
		asn_dec_rval_t rv = pieces(td, &st, buf, size, step);
		asn_enc_rval_t er;

		if(rv.code != RC_OK) {
			fprintf(stderr, "%s step %d: code %d\n", td->name,
			        (int)step, (int)rv.code);
		}
		assert(rv.code == RC_OK);
		assert(rv.consumed == size);
		out_size = 0;
		er = asn_encode(0, ATS_CANONICAL_OER, td, st, keep, 0);
		assert(er.encoded == (ssize_t)size);
		assert(memcmp(out, buf, size) == 0);
		ASN_STRUCT_FREE(*td, st);
	}

	/* Given up in the middle */
	for(cut = 0; cut < size; cut++) {
		for(step = 1; step <= 3; step++) {
			void *st = NULL;
			asn_dec_rval_t rv = pieces(td, &st, buf, cut, step);
			assert(rv.code == RC_WMORE);
			ASN_STRUCT_FREE(*td, st);
		}
	}
}

#define	CHECK(type, ...)						\
	do {								\
		static const uint8_t b[] = {__VA_ARGS__};		\
		check(&asn_DEF_##type, b, sizeof(b));			\
	} while(0)

int
main(void) {
	/* b: the tag, the length of the open type, the INTEGER */
	CHECK(L, 0x01, 0x01, 0x81, 0x03, 0x02, 0x12, 0x34);
	/* b, c, d with a root and an extension alternative, a */
	CHECK(L, 0x01, 0x05,
	      0x81, 0x02, 0x01, 0x05,
	      0x82, 0x04, 0x03, 'x', 'y', 'z',
	      0x83, 0x02, 0x80, 0xff,
	      0x83, 0x05, 0x81, 0x03, 0x02, 'h', 'i',
	      0x80);
	CHECK(S, 0x82, 0x03, 0x02, 'h', 'i', 0xff);
	/* An extension alternative that is an open type field */
	CHECK(M, 0x01, 0x02, 0x81, 0x04, 0x03, 0x02, 'h', 'i');
	return 0;
}
