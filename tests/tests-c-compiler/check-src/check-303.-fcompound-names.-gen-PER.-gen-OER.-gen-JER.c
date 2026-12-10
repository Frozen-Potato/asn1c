/*
 * A REAL DEFAULT written { mantissa M, base B, exponent E }, with a
 * realnumber with an exponent, and as minus zero (see
 * 303-real-mantissa-default-OK.asn1; X.680 21.5, 21.6, 21.8). It was refused
 * by the generator. The encoders leave out a member that has the default
 * value (X.690 11.5 for DER; X.691 for PER and X.696 for OER: an
 * absent DEFAULT member) and write the other values; canonical XER writes
 * the default of an absent member (X.693 9.5); the decoder sets the default
 * of an absent member. -0 is not the default +0 and the other way round.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <math.h>
#include <assert.h>

#include <asn_application.h>
#include <Dflt.h>
#include <DfltSet.h>

static const uint8_t only_g[] = { 0x30, 0x03, 0x86, 0x01, 0xff };

static double *
mk(double v) {
	double *p = malloc(sizeof(*p));
	assert(p);
	*p = v;
	return p;
}

static void
encode_eq(const asn_TYPE_descriptor_t *td, const void *st,
          enum asn_transfer_syntax syn, const void *bytes, size_t n) {
	asn_encode_to_new_buffer_result_t r =
		asn_encode_to_new_buffer(0, syn, td, st);
	assert(r.buffer);
	if((size_t)r.result.encoded != n
	   || memcmp(r.buffer, bytes, n) != 0) {
		size_t k;
		fprintf(stderr, "syntax %d encoded:", (int)syn);
		for(k = 0; k < (size_t)r.result.encoded; k++)
			fprintf(stderr, " %02x", ((const uint8_t *)r.buffer)[k]);
		fprintf(stderr, "\n");
		abort();
	}
	free(r.buffer);
}

int
main(void) {
	Dflt_t d;
	Dflt_t *back = 0;
	asn_dec_rval_t rv;
	asn_encode_to_new_buffer_result_t r;
	enum asn_transfer_syntax syn[1] = { ATS_DER };
	int i;

	/* every default value written out: the members are omitted */
	memset(&d, 0, sizeof(d));
	d.a = mk(1.5);		/* { mantissa 15, base 10, exponent -1 } */
	d.b = mk(1.5);		/* { mantissa 3, base 2, exponent -1 } */
	d.c = mk(25.0);		/* 2.5E1 */
	d.d = mk(-0.0);		/* -0 */
	d.e = mk(1.5);		/* 15e-1 */
	d.f = mk(-700.0);	/* { mantissa -7, base 10, exponent 2 } */
	d.g = 1;
	for(i = 0; i < 1; i++)
		encode_eq(&asn_DEF_Dflt, &d, syn[i], only_g, sizeof(only_g));
	/* with no member at all it is the same */
	{
		Dflt_t e;
		memset(&e, 0, sizeof(e));
		e.g = 1;
		for(i = 0; i < 1; i++)
			encode_eq(&asn_DEF_Dflt, &e, syn[i], only_g, sizeof(only_g));
		r = asn_encode_to_new_buffer(0, ATS_UNALIGNED_BASIC_PER,
		                             &asn_DEF_Dflt, &e);
		assert(r.buffer);
		free(r.buffer);
		r = asn_encode_to_new_buffer(0, ATS_CANONICAL_XER,
		                             &asn_DEF_Dflt, &e);
		assert(r.buffer);
		/* canonical XER writes the defaults of absent members */
		assert(strstr(r.buffer, "<a>1.5E0</a>"));
		assert(strstr(r.buffer, "<b>1.5E0</b>"));
		assert(strstr(r.buffer, "<c>2.5E1</c>"));
		assert(strstr(r.buffer, "<d>-0</d>"));
		assert(strstr(r.buffer, "<e>1.5E0</e>"));
		assert(strstr(r.buffer, "<f>-7.0E2</f>"));
		free(r.buffer);
	}

	/* a value that is not the default is written: -0 for a, +0 for d */
	*d.a = 2.0;
	r = asn_encode_to_new_buffer(0, ATS_DER, &asn_DEF_Dflt, &d);
	assert(r.buffer && (size_t)r.result.encoded > sizeof(only_g));
	free(r.buffer);
	*d.a = 1.5;
	*d.d = 0.0;
	r = asn_encode_to_new_buffer(0, ATS_DER, &asn_DEF_Dflt, &d);
	assert(r.buffer && (size_t)r.result.encoded > sizeof(only_g));
	free(r.buffer);
	*d.d = -0.0;
	*d.f = -7.0e2 + 1.0;
	r = asn_encode_to_new_buffer(0, ATS_DER, &asn_DEF_Dflt, &d);
	assert(r.buffer && (size_t)r.result.encoded > sizeof(only_g));
	/* it comes back as it was */
	rv = asn_decode(0, ATS_DER, &asn_DEF_Dflt, (void **)&back, r.buffer,
	                (size_t)r.result.encoded);
	assert(rv.code == RC_OK);
	assert(back->f && *back->f == -699.0);
	assert(back->a && *back->a == 1.5);
	ASN_STRUCT_FREE(asn_DEF_Dflt, back);
	back = 0;
	free(r.buffer);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_Dflt, &d);

	/* the decoder sets the defaults of the absent members */
	rv = asn_decode(0, ATS_DER, &asn_DEF_Dflt, (void **)&back, only_g,
	                sizeof(only_g));
	assert(rv.code == RC_OK);
	assert(back->a && *back->a == 1.5);
	assert(back->b && *back->b == 1.5);
	assert(back->c && *back->c == 25.0);
	assert(back->d && *back->d == 0.0 && signbit(*back->d));
	assert(back->e && *back->e == 1.5);
	assert(back->f && *back->f == -700.0);
	ASN_STRUCT_FREE(asn_DEF_Dflt, back);

	/* a SET */
	{
		DfltSet_t s;
		static const uint8_t set_g[] = { 0x31, 0x03, 0x81, 0x01, 0xff };
		memset(&s, 0, sizeof(s));
		s.g = 1;
		s.a = mk(1.5);
		encode_eq(&asn_DEF_DfltSet, &s, ATS_DER, set_g, sizeof(set_g));
		ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_DfltSet, &s);
	}

	printf("OK\n");
	return 0;
}
