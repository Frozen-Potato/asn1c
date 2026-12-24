/*
 * ANY in PER is an open type field (X.691 11.2): a length in octets and the
 * octets, fragmented from 16K (X.691 11.9), octet-aligned in the ALIGNED
 * variant. The aligned encoder wrote the length unaligned and the aligned
 * decoder always read a length of 0. See 1950-any-aper-OK.asn1.
 * An open type holds a complete encoding, at least one octet (X.691 11.1,
 * 11.2.1): an ANY of no octets is refused by both variants, by the encoder
 * and by the decoder.
 * The expected octets are worked from these clauses, not taken from the
 * library.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <ANY.h>
#include <Alone.h>
#include <Member.h>
#include <Opt.h>
#include <List.h>
#include <Choice.h>
#include <Ext.h>
#include <Known.h>
#include <AsAny.h>
#include <Ex.h>

static const uint8_t abc[] = { 0xab, 0xcd, 0xef };
static const uint8_t wrapped[] = { 0x03, 0xab, 0xcd, 0xef };

static size_t
unhex(uint8_t *out, size_t max, const char *h) {
	size_t n = 0;
	for(; h[0] && h[1]; h += 2) {
		unsigned x;
		assert(n < max);
		assert(sscanf(h, "%2x", &x) == 1);
		out[n++] = (uint8_t)x;
	}
	return n;
}

static void
any_set(ANY_t *any, const uint8_t *buf, size_t size) {
	any->buf = (uint8_t *)malloc(size + 1);
	assert(any->buf);
	if(size) memcpy(any->buf, buf, size);
	any->buf[size] = 0;
	any->size = (int)size;
}

/*
 * The value st encodes to "want", and the octets decode back to a value with
 * the same encoding, all of them consumed. A truncated message is refused
 * ("cuts" prefixes of it are tried).
 */
static void *
check(const asn_TYPE_descriptor_t *td, const void *st,
      enum asn_transfer_syntax syntax, const uint8_t *want, size_t nwant,
      size_t cuts) {
	asn_encode_to_new_buffer_result_t er, again;
	asn_dec_rval_t rv;
	void *back = 0;
	size_t i;

	er = asn_encode_to_new_buffer(0, syntax, td, st);
	if(er.result.encoded != (ssize_t)nwant
	   || memcmp(er.buffer, want, nwant)) {
		const uint8_t *got = (const uint8_t *)er.buffer;
		fprintf(stderr, "%s: %zd octets, wanted %zu:", td->name,
			er.result.encoded, nwant);
		for(i = 0; got && i < (size_t)er.result.encoded && i < 24; i++)
			fprintf(stderr, " %02x", got[i]);
		fprintf(stderr, "\n");
		assert(!"encoding");
	}
	free(er.buffer);

	rv = asn_decode(0, syntax, td, &back, want, nwant);
	assert(rv.code == RC_OK);
	assert(rv.consumed == nwant);
	again = asn_encode_to_new_buffer(0, syntax, td, back);
	assert(again.result.encoded == (ssize_t)nwant);
	assert(memcmp(again.buffer, want, nwant) == 0);
	free(again.buffer);

	for(i = 0; i < cuts && i < nwant; i++) {
		size_t cut = cuts >= nwant ? i : nwant - 1 - i * (nwant / cuts);
		uint8_t *copy = (uint8_t *)malloc(cut ? cut : 1);
		void *part = 0;
		assert(copy);
		memcpy(copy, want, cut);
		rv = asn_decode(0, syntax, td, &part, copy, cut);
		assert(rv.code != RC_OK);
		ASN_STRUCT_FREE(*td, part);
		free(copy);
	}
	return back;
}

static void
both(const asn_TYPE_descriptor_t *td, const void *st, const char *uper,
     const char *aper) {
	uint8_t want[64];
	size_t n = unhex(want, sizeof(want), uper);
	void *back = check(td, st, ATS_UNALIGNED_BASIC_PER, want, n, 64);
	ASN_STRUCT_FREE(*td, back);
	n = unhex(want, sizeof(want), aper);
	back = check(td, st, ATS_ALIGNED_BASIC_PER, want, n, 64);
	ASN_STRUCT_FREE(*td, back);
}

/*
 * An ANY somewhere in st has no octets: st does not encode. The failure names
 * the type "failed" and the structure "at": the ANY itself, or what the list
 * and extension encoders report when a part of theirs fails. "uper" and "aper"
 * are what a length of 0 in its place would give: they do not decode.
 */
static void
refused(const asn_TYPE_descriptor_t *td, const void *st, const void *at,
        const char *failed, const char *uper, const char *aper) {
	const char *hex[2];
	static const enum asn_transfer_syntax syntax[2] = {
		ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER };
	size_t s;

	hex[0] = uper;
	hex[1] = aper;
	for(s = 0; s < 2; s++) {
		asn_encode_to_new_buffer_result_t er;
		asn_dec_rval_t rv;
		uint8_t in[16];
		size_t n = unhex(in, sizeof(in), hex[s]);
		void *back = 0;

		er = asn_encode_to_new_buffer(0, syntax[s], td, st);
		assert(er.result.encoded == -1);
		assert(er.buffer == 0);
		assert(er.result.failed_type);
		assert(!strcmp(er.result.failed_type->name, failed));
		assert(er.result.structure_ptr == at);

		rv = asn_decode(0, syntax[s], td, &back, in, n);
		assert(rv.code == RC_FAIL);
		ASN_STRUCT_FREE(*td, back);
	}
}

static void
shapes(void) {
	Alone_t alone;
	Member_t m;
	Opt_t o;
	List_t l;
	Choice_t c;
	Ext_t e;
	Known_t k;
	AsAny_t a;
	Ex_t x;
	ANY_t v, e1, e2;
	static const uint8_t aa[] = { 0xaa }, bbcc[] = { 0xbb, 0xcc };

	memset(&alone, 0, sizeof(alone));
	any_set(&alone, abc, 3);
	both(&asn_DEF_Alone, &alone, "03abcdef", "03abcdef");
	alone.size = 0;
	refused(&asn_DEF_Alone, &alone, &alone, "Alone", "00", "00");
	free(alone.buf);
	/* no buffer at all */
	memset(&alone, 0, sizeof(alone));
	refused(&asn_DEF_Alone, &alone, &alone, "Alone", "00", "00");

	memset(&m, 0, sizeof(m));
	m.b = 1;
	any_set(&m.v, abc, 3);
	m.c = 1;
	both(&asn_DEF_Member, &m, "81d5e6f7c0", "8003abcdef80");
	m.v.size = 0;
	refused(&asn_DEF_Member, &m, &m.v, "ANY", "8040", "800080");
	free(m.v.buf);

	memset(&o, 0, sizeof(o));
	o.b = 1;
	both(&asn_DEF_Opt, &o, "40", "40");
	memset(&v, 0, sizeof(v));
	any_set(&v, abc, 3);
	o.v = &v;
	both(&asn_DEF_Opt, &o, "c0eaf37bc0", "c003abcdef");
	/* present, with no octets: not the same as absent */
	v.size = 0;
	refused(&asn_DEF_Opt, &o, &v, "ANY", "c000", "c000");
	v.size = 3;

	memset(&e, 0, sizeof(e));
	e.b = 1;
	both(&asn_DEF_Ext, &e, "40", "40");
	/* The extension addition is an open type that holds the ANY */
	e.v = &v;
	both(&asn_DEF_Ext, &e, "c04100eaf37bc0", "c0400403abcdef");
	v.size = 0;
	refused(&asn_DEF_Ext, &e, &e, "Ext", "c0404000", "c040" "0100");
	v.size = 3;

	memset(&c, 0, sizeof(c));
	c.present = Choice_PR_i;
	c.choice.i = 5;
	both(&asn_DEF_Choice, &c, "0280", "0005");
	c.present = Choice_PR_v;
	c.choice.v = v;
	both(&asn_DEF_Choice, &c, "81d5e6f780", "8003abcdef");
	c.choice.v.size = 0;
	refused(&asn_DEF_Choice, &c, &c.choice.v, "ANY", "8000", "8000");
	free(v.buf);

	memset(&l, 0, sizeof(l));
	memset(&e1, 0, sizeof(e1));
	memset(&e2, 0, sizeof(e2));
	l.b = 1;
	both(&asn_DEF_List, &l, "8000", "8000");
	any_set(&e1, aa, 1);
	any_set(&e2, bbcc, 2);
	assert(ASN_SEQUENCE_ADD(&l.v.list, &e1) == 0);
	assert(ASN_SEQUENCE_ADD(&l.v.list, &e2) == 0);
	both(&asn_DEF_List, &l, "8100d5015de600", "800201aa02bbcc");
	e2.size = 0;
	refused(&asn_DEF_List, &l, &l.v, "v", "8100d50000", "800201aa00");
	e2.size = 2;
	free(e1.buf);
	free(e2.buf);
	free(l.v.list.array);

	/* The same octets as an open type that holds OCTET STRING abcdef */
	memset(&k, 0, sizeof(k));
	k.b = 1;
	k.id = 1;
	k.v.present = Known__v_PR_OCTET_STRING;
	assert(OCTET_STRING_fromBuf(&k.v.choice.OCTET_STRING,
		(const char *)abc, 3) == 0);
	both(&asn_DEF_Known, &k, "80808201d5e6f780", "8001010403abcdef");
	free(k.v.choice.OCTET_STRING.buf);

	memset(&a, 0, sizeof(a));
	a.b = 1;
	a.id = 1;
	any_set(&a.v, wrapped, sizeof(wrapped));
	both(&asn_DEF_AsAny, &a, "80808201d5e6f780", "8001010403abcdef");
	a.v.size = 0;
	refused(&asn_DEF_AsAny, &a, &a.v, "ANY", "80808000", "80010100");
	free(a.v.buf);

	/* single-ASN1-type of EXTERNAL, an open type (X.691 29.9) */
	memset(&x, 0, sizeof(x));
	x.b = 1;
	x.x.indirect_reference = (INTEGER_t *)calloc(1, sizeof(INTEGER_t));
	assert(x.x.indirect_reference);
	assert(asn_long2INTEGER(x.x.indirect_reference, 1) == 0);
	x.x.encoding.present = EXTERNAL__encoding_PR_single_ASN1_type;
	any_set(&x.x.encoding.choice.single_ASN1_type, abc, 3);
	{
		uint8_t want[16];
		size_t n = unhex(want, sizeof(want), "a001010003abcdef");
		void *back = check(&asn_DEF_Ex, &x, ATS_ALIGNED_BASIC_PER,
			want, n, 64);
		ASN_STRUCT_FREE(asn_DEF_Ex, back);
	}
	x.x.encoding.choice.single_ASN1_type.size = 0;
	refused(&asn_DEF_Ex, &x, &x.x.encoding.choice.single_ASN1_type,
		"single-ASN1-type", "a0101000", "a001010000");
	ASN_STRUCT_RESET(asn_DEF_Ex, &x);
}

/* X.691 11.9: the length determinant and the octets, from position *n */
static void
put_fragments(uint8_t *out, size_t *n, const uint8_t *buf, size_t size) {
	while(size >= 16384) {
		size_t m = size / 16384 > 4 ? 4 : size / 16384;
		out[(*n)++] = (uint8_t)(0xc0 | m);
		memcpy(out + *n, buf, m * 16384);
		*n += m * 16384;
		buf += m * 16384;
		size -= m * 16384;
	}
	if(size < 128) {
		out[(*n)++] = (uint8_t)size;
	} else {
		out[(*n)++] = (uint8_t)(0x80 | (size >> 8));
		out[(*n)++] = (uint8_t)size;
	}
	if(size) memcpy(out + *n, buf, size);
	*n += size;
}

static void
lengths(void) {
	static const size_t sizes[] = { 1, 127, 128, 16383, 16384, 16385,
		32767, 32768, 49152, 65535, 65536, 65537, 81920, 131072,
		131073 };
	size_t s;

	for(s = 0; s < sizeof(sizes) / sizeof(sizes[0]); s++) {
		size_t size = sizes[s], n, i;
		uint8_t *data = (uint8_t *)malloc(size + 1);
		uint8_t *want = (uint8_t *)malloc(size + 64);
		Member_t m;
		Alone_t alone;
		void *back;

		assert(data && want);
		for(i = 0; i < size; i++) data[i] = (uint8_t)(i * 7 + 3);

		memset(&alone, 0, sizeof(alone));
		any_set(&alone, data, size);
		n = 0;
		put_fragments(want, &n, data, size);
		back = check(&asn_DEF_Alone, &alone, ATS_ALIGNED_BASIC_PER,
			want, n, 4);
		assert(((Alone_t *)back)->size == (int)size);
		assert(!size || !memcmp(((Alone_t *)back)->buf, data, size));
		ASN_STRUCT_FREE(asn_DEF_Alone, back);
		free(alone.buf);

		/* after a BOOLEAN bit: the length is octet-aligned */
		memset(&m, 0, sizeof(m));
		m.b = 1;
		any_set(&m.v, data, size);
		m.c = 1;
		n = 0;
		want[n++] = 0x80;
		put_fragments(want, &n, data, size);
		want[n++] = 0x80;
		back = check(&asn_DEF_Member, &m, ATS_ALIGNED_BASIC_PER,
			want, n, 4);
		assert(((Member_t *)back)->v.size == (int)size);
		assert(!size || !memcmp(((Member_t *)back)->v.buf, data, size));
		assert(((Member_t *)back)->c);
		ASN_STRUCT_FREE(asn_DEF_Member, back);
		free(m.v.buf);

		free(data);
		free(want);
	}
}

int
main(void) {
	shapes();
	lengths();
	return 0;
}
