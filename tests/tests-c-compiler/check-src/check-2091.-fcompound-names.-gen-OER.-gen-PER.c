#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Big.h>
#include <Thousand.h>
#include <Lists.h>
#include <Records.h>
#include <Held.h>

/* Decode buf, (step) octets at a time, and release what was decoded */
static enum asn_dec_rval_code_e
oer_pieces(const asn_TYPE_descriptor_t *td, const uint8_t *buf, size_t size,
           size_t step) {
	size_t off = 0;
	size_t avail = 0;
	void *st = NULL;
	asn_dec_rval_t rv;

	do {
		avail = size - avail > step ? avail + step : size;
		rv = oer_decode(0, td, &st, buf + off, avail - off);
		off += rv.consumed;
	} while(rv.code == RC_WMORE && avail < size);
	if(rv.code == RC_OK) assert(off == size);

	ASN_STRUCT_FREE(*td, st);
	return rv.code;
}

static void
oer(const char *name, const asn_TYPE_descriptor_t *td, const uint8_t *buf,
    size_t size, int accept) {
	size_t steps[] = {0, 1, 2, 3, 7};
	size_t i;

	steps[0] = size;
	for(i = 0; i < sizeof(steps) / sizeof(steps[0]); i++) {
		enum asn_dec_rval_code_e code;
		if(steps[i] > size) continue;
		code = oer_pieces(td, buf, size, steps[i]);
		fprintf(stderr, "%s OER, %d octets in steps of %d: %d\n", name,
		        (int)size, (int)steps[i], (int)code);
		assert(code == (accept ? RC_OK : RC_FAIL));
	}
}

static void
per(const char *name, const asn_TYPE_descriptor_t *td, const uint8_t *buf,
    size_t size, int accept) {
	enum asn_transfer_syntax syntax[] = {ATS_UNALIGNED_BASIC_PER,
	                                     ATS_ALIGNED_BASIC_PER};
	int i;

	for(i = 0; i < 2; i++) {
		void *st = NULL;
		asn_dec_rval_t rv =
			asn_decode(0, syntax[i], td, &st, buf, size);
		fprintf(stderr, "%s %s, %d octets: %d\n", name,
		        i ? "APER" : "UPER", (int)size, (int)rv.code);
		assert(rv.code == (accept ? RC_OK : RC_FAIL));
		ASN_STRUCT_FREE(*td, st);
	}
}

/* (count) lists of (inner) NULLs */
static size_t
lists(uint8_t *buf, int count, int inner) {
	size_t size = 0;
	int i;
	buf[size++] = 2;
	buf[size++] = (uint8_t)(count >> 8);
	buf[size++] = (uint8_t)count;
	for(i = 0; i < count; i++) {
		buf[size++] = 2;
		buf[size++] = (uint8_t)(inner >> 8);
		buf[size++] = (uint8_t)inner;
	}
	return size;
}

int
main(void) {
	static const uint8_t zero[1] = {0};
	static const uint8_t qty_201[] = {0x01, 0xc9};
	static const uint8_t qty_huge[] = {0x04, 0x7f, 0xff, 0xff, 0xff};
	static uint8_t buf[4096];
	size_t size;

	/* A count that the type fixes: no octet of the message gives it */
	per("Thousand", &asn_DEF_Thousand, zero, 1, 1);
	per("Big", &asn_DEF_Big, zero, 1, 1);

	/* A count on the wire */
	size = lists(buf, 1, 201);
	oer("one list of 201", &asn_DEF_Lists, buf, size, 1);
	size = lists(buf, 1, 65535);
	oer("one list of 65535", &asn_DEF_Lists, buf, size, 1);
	size = lists(buf, 500, 200);
	oer("500 lists of 200", &asn_DEF_Lists, buf, size, 1);
	{
		void *st = NULL;
		const uint8_t b[] = {0x02, 0xff, 0xff};
		asn_dec_rval_t rv =
			oer_decode(0, &asn_DEF_Big, &st, b, sizeof(b));
		assert(rv.code == RC_OK);
		ASN_STRUCT_FREE(asn_DEF_Big, st);
	}

	/* Each list is within the limit, together they are not: nor in pieces */
	size = lists(buf, 3, 65535);
	oer("3 lists of 65535", &asn_DEF_Lists, buf, size, 0);
	size = lists(buf, 1000, 65535);
	oer("1000 lists of 65535", &asn_DEF_Lists, buf, size, 0);
	{
		void *st = NULL;
		asn_dec_rval_t rv = oer_decode(0, &asn_DEF_Records, &st,
		                               buf, size);
		assert(rv.code == RC_FAIL);
		ASN_STRUCT_FREE(asn_DEF_Records, st);
		/* one list of one record of 1000 members, and many records */
		size = lists(buf, 1, 200);
		oer("200 records", &asn_DEF_Records, buf, size, 1);
		size = lists(buf, 1, 65535);
		oer("65535 records", &asn_DEF_Records, buf, size, 0);
	}
	{
		void *st = NULL;
		asn_dec_rval_t rv = oer_decode(0, &asn_DEF_Thousand, &st,
		                               qty_huge, sizeof(qty_huge));
		assert(rv.code == RC_FAIL);
		ASN_STRUCT_FREE(asn_DEF_Thousand, st);
	}

	/* The decoder of the type called directly counts 200 in a list */
	{
		void *st = NULL;
		asn_codec_ctx_t ctx;
		asn_dec_rval_t rv;
		memset(&ctx, 0, sizeof(ctx));
		rv = asn_DEF_Thousand.op->oer_decoder(&ctx, &asn_DEF_Thousand,
		                                      0, &st, qty_201, 2);
		assert(rv.code == RC_FAIL);
		ASN_STRUCT_FREE(asn_DEF_Thousand, st);
	}

	/*
	 * A SEQUENCE with an open type starts again with each piece: what it
	 * gave up is not counted again. list (65535), id 1, value 5, tail
	 * (20 octets), then more (60000).
	 */
	{
		static const uint8_t head[] = {0x02, 0xff, 0xff, 0x01, 0x01,
		                               0x02, 0x01, 0x05, 20};
		static const uint8_t more[] = {0x02, 0xea, 0x60};
		memcpy(buf, head, sizeof(head));
		memset(buf + sizeof(head), 'x', 20);
		memcpy(buf + sizeof(head) + 20, more, sizeof(more));
		size = sizeof(head) + 20 + sizeof(more);
		oer("Held", &asn_DEF_Held, buf, size, 1);
	}

	return 0;
}
