/*
 * A base 2 REAL beyond the range of a double is written by XER, canonical XER
 * and JER with the exact digits of M x 2^E (X.693 9.2.3, X.697 23.3). The
 * text of a value is read back as the base 10 value of the same number
 * (X.680 21.8): it has the written digits, but it is
 * another abstract value (X.680 21.3 NOTE), so the binary encodings differ.
 * There is no bound but the memory (the exponent field is read up to 2^60):
 * the JER decoder reads the number back as the same base 2 value.
 * See 415-real-base2-beyond-double-text-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Big.h>
#include <Seq.h>

struct row {
	size_t n;
	uint8_t o[8];		/* the binary value */
	size_t len;		/* the length of the canonical XER text */
	const char *head;	/* its first characters */
	const char *tail;	/* its last characters (with the exponent) */
};

static const struct row rows[] = {
	/* 2^1100 */
	{ 4, { 0x81, 0x04, 0x4c, 0x01 }, 337, "1.358298529049", "165376E331" },
	/* 3 x 2^-1100 */
	{ 4, { 0x81, 0xfb, 0xb4, 0x03 }, 776, "2.208645548706", "21875E-331" },
	/* -5 x 2^-1100 */
	{ 4, { 0xc1, 0xfb, 0xb4, 0x05 }, 777, "-3.68107591451", "03125E-331" },
	/* 2^-1075, below the smallest subnormal */
	{ 4, { 0x81, 0xfb, 0xcd, 0x01 }, 758, "2.470328229206", "28125E-324" },
	/* the bound: 2^40000 and 2^-40000 */
	{ 5, { 0x82, 0x00, 0x9c, 0x40, 0x01 }, 12049, "1.584260372573", "9376E12041" },
	{ 5, { 0x82, 0xff, 0x63, 0xc0, 0x01 }, 27967, "6.312093752467", "625E-12042" },
};

/* beyond the bound: 2^40001 and 2^-40001 */
static const uint8_t beyond[][5] = {
	{ 0x82, 0x00, 0x9c, 0x41, 0x01 },
	{ 0x82, 0xff, 0x63, 0xbf, 0x01 },
};

static REAL_t *
bin(const uint8_t *o, size_t n) {
	REAL_t *r = calloc(1, sizeof(*r));
	assert(r);
	r->buf = malloc(n + 1);
	assert(r->buf);
	memcpy(r->buf, o, n);
	r->buf[n] = 0;
	r->size = n;
	return r;
}

/* the text between the first '>' and the last '<' of "<Big>text</Big>" */
static char *
inner(const asn_encode_to_new_buffer_result_t *e) {
	const char *b = e->buffer, *s, *t;
	size_t n = (size_t)e->result.encoded;
	char *out;

	assert(b && n > 0);
	s = memchr(b, '>', n);
	assert(s);
	s++;
	for(t = b + n; t > s && *t != '<'; t--) ;
	assert(*t == '<');
	out = malloc((size_t)(t - s) + 1);
	assert(out);
	memcpy(out, s, (size_t)(t - s));
	out[t - s] = 0;
	return out;
}

int
main(void) {
	size_t i;

	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *w = &rows[i];
		REAL_t *r = bin(w->o, w->n);
		asn_encode_to_new_buffer_result_t e;
		char *txt;
		REAL_t *back = 0;
		asn_dec_rval_t rv;
		size_t hl = strlen(w->head), tl = strlen(w->tail);

		/* canonical XER: d.dddE<exp>, no trailing zero */
		e = asn_encode_to_new_buffer(0, ATS_CANONICAL_XER, &asn_DEF_Big, r);
		assert(e.buffer);
		txt = inner(&e);
		assert(strlen(txt) == w->len);
		assert(strncmp(txt, w->head, hl) == 0);
		assert(strcmp(txt + w->len - tl, w->tail) == 0);

		/* read back: the same number as a base 10 value */
		rv = asn_decode(0, ATS_CANONICAL_XER, &asn_DEF_Big, (void **)&back,
		                e.buffer, (size_t)e.result.encoded);
		assert(rv.code == RC_OK);
		assert(asn_REAL_cmp_literal(back, txt) == 0);
		assert(asn_REAL_equals_decimal(back, txt));
		assert(asn_REAL_equals_decimal(back, txt));
		assert(!asn_REAL_is_base2(back));
		ASN_STRUCT_FREE(asn_DEF_Big, back);
		back = 0;
		free(e.buffer);

		/* basic XER: the same digits */
		e = asn_encode_to_new_buffer(0, ATS_BASIC_XER, &asn_DEF_Big, r);
		assert(e.buffer);
		{
			char *t2 = inner(&e);
			assert(strcmp(t2, txt) == 0);
			free(t2);
		}
		free(e.buffer);

		/* a member of a SEQUENCE too */
		{
			Seq_t s;
			memset(&s, 0, sizeof(s));
			s.r = *r;
			asn_long2INTEGER(&s.i, 1);
			e = asn_encode_to_new_buffer(0, ATS_BASIC_XER, &asn_DEF_Seq, &s);
			assert(e.buffer);
			free(e.buffer);
			ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_INTEGER, &s.i);
		}

		/* JER: a JSON number with the same digits, a lower case e */
		e = asn_encode_to_new_buffer(0, ATS_JER_MINIFIED, &asn_DEF_Big, r);
		assert(e.buffer);
		{
			const char *j = e.buffer;
			size_t jn = (size_t)e.result.encoded, k;
			assert(jn == w->len);
			for(k = 0; k < jn; k++)
				assert(j[k] == (txt[k] == 'E' ? 'e' : txt[k]));
		}
		/* a JSON number is a base 2 value (X.697 23.3): read back exactly */
		rv = asn_decode(0, ATS_JER, &asn_DEF_Big, (void **)&back, e.buffer,
		                (size_t)e.result.encoded);
		assert(rv.code == RC_OK);
		assert(asn_REAL_is_base2(back));
		assert(REAL_compare(&asn_DEF_Big, r, back) == 0);
		ASN_STRUCT_FREE(asn_DEF_Big, back);
		back = 0;
		free(e.buffer);

		free(txt);
		ASN_STRUCT_FREE(asn_DEF_Big, r);
	}

	/* beyond the old bound: 2^40001 and 2^-40001 are written and read back */
	for(i = 0; i < sizeof(beyond) / sizeof(beyond[0]); i++) {
		REAL_t *r = bin(beyond[i], sizeof(beyond[i]));
		enum asn_transfer_syntax ts[] = { ATS_BASIC_XER, ATS_CANONICAL_XER,
		                                  ATS_JER, ATS_JER_MINIFIED };
		size_t k;
		for(k = 0; k < sizeof(ts) / sizeof(ts[0]); k++) {
			asn_encode_to_new_buffer_result_t e =
				asn_encode_to_new_buffer(0, ts[k], &asn_DEF_Big, r);
			assert(e.buffer && e.result.encoded > 12000);
			if(ts[k] == ATS_JER || ts[k] == ATS_JER_MINIFIED) {
				REAL_t *back = 0;
				asn_dec_rval_t rv = asn_decode(0, ATS_JER, &asn_DEF_Big,
					(void **)&back, e.buffer, (size_t)e.result.encoded);
				assert(rv.code == RC_OK);
				assert(REAL_compare(&asn_DEF_Big, r, back) == 0);
				ASN_STRUCT_FREE(asn_DEF_Big, back);
			}
			free(e.buffer);
		}
		ASN_STRUCT_FREE(asn_DEF_Big, r);
	}

	/* a mantissa of 1025 octets is written and read back; an exponent beyond 2^60 is not told */
	{
		uint8_t big[1 + 2 + 1025];
		uint8_t huge[11] = { 0x83, 0x08, 0x40, 0, 0, 0, 0, 0, 0, 0, 0x01 };
		REAL_t *r, *back = 0;
		asn_encode_to_new_buffer_result_t e;
		asn_dec_rval_t rv;

		memset(big, 0xff, sizeof(big));
		big[0] = 0x81;
		big[1] = 0x04;
		big[2] = 0x4c;
		r = bin(big, sizeof(big));
		e = asn_encode_to_new_buffer(0, ATS_CANONICAL_XER, &asn_DEF_Big, r);
		assert(e.buffer && e.result.encoded > 2000);
		free(e.buffer);
		e = asn_encode_to_new_buffer(0, ATS_JER, &asn_DEF_Big, r);
		assert(e.buffer);
		rv = asn_decode(0, ATS_JER, &asn_DEF_Big, (void **)&back, e.buffer,
		                (size_t)e.result.encoded);
		assert(rv.code == RC_OK);
		assert(REAL_compare(&asn_DEF_Big, r, back) == 0);
		ASN_STRUCT_FREE(asn_DEF_Big, back);
		free(e.buffer);
		ASN_STRUCT_FREE(asn_DEF_Big, r);
		r = bin(huge, sizeof(huge));
		e = asn_encode_to_new_buffer(0, ATS_JER, &asn_DEF_Big, r);
		assert(e.result.encoded == -1 && e.buffer == NULL);
		ASN_STRUCT_FREE(asn_DEF_Big, r);
	}
	return 0;
}
