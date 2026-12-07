/*
 * An open type element of a SET OF whose id no object of an extensible set has
 * (see 263-setof-open-type-OK.asn1; check-263.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
 * is the same module without -fopen-type-unknown): the element is kept as
 * received, as the open type of a SEQUENCE member is (X.681 14.10 lets an
 * extensible set grow), and written back with the codec that read it. The
 * closed set still refuses the id.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Attribute.h>
#include <AttributeExt.h>

static const enum asn_transfer_syntax syntaxes[] = {
	ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
	ATS_JER_MINIFIED
};
#define NSYN (sizeof(syntaxes) / sizeof(syntaxes[0]))

static int
check_ok(const asn_TYPE_descriptor_t *td, const void *st) {
	char err[200];
	size_t errlen = sizeof(err);
	return asn_check_constraints(td, st, err, &errlen) == 0;
}

static AttributeExt_t *
mk_ext(asn_int_t id, int n_known) {
	AttributeExt_t *s = (AttributeExt_t *)calloc(1, sizeof(*s));
	int i;
	s->type = id;
	for(i = 0; i < n_known; i++) {
		AttributeExt__values__Member *m =
		    (AttributeExt__values__Member *)calloc(1, sizeof(*m));
		m->present = AttributeExt__values__Member_PR_BOOLEAN;
		m->choice.BOOLEAN = 1;
		assert(ASN_SET_ADD(&s->values.list, m) == 0);
	}
	return s;
}

int
main(void) {
	size_t i;
	const char *json = "{\"type\":9,\"values\":[true,{\"x\":1}]}";
	AttributeExt_t *a = 0;
	AttributeExt_t *k;
	asn_dec_rval_t rv;

	/* the id 9 is not in the set: every codec keeps what it read, writes it back
	 * with itself, and the constraint check accepts it */
	for(i = 0; i < NSYN; i++) {
		AttributeExt_t *u = mk_ext(9, 2);
		asn_encode_to_new_buffer_result_t er, er2;
		AttributeExt_t *b = 0;
		int j;
		const void *buf;
		size_t blen;
		if(syntaxes[i] == ATS_JER_MINIFIED) {
			/* JER: the id selects nothing for the encoder, write the text */
			buf = json;
			blen = strlen(json);
		} else {
			er = asn_encode_to_new_buffer(0, syntaxes[i], &asn_DEF_AttributeExt, u);
			assert(er.buffer && er.result.encoded > 0);
			buf = er.buffer;
			blen = (size_t)er.result.encoded;
		}
		rv = asn_decode(0, syntaxes[i], &asn_DEF_AttributeExt, (void **)&b, buf,
		                blen);
		assert(rv.code == RC_OK);
		assert(b->type == 9 && b->values.list.count == 2);
		for(j = 0; j < 2; j++)
			assert(b->values.list.array[j]->present
			       == AttributeExt__values__Member_PR_unknown);
		assert(check_ok(&asn_DEF_AttributeExt, b));
		er2 = asn_encode_to_new_buffer(0, syntaxes[i], &asn_DEF_AttributeExt, b);
		assert(er2.buffer && (size_t)er2.result.encoded == blen);
		assert(memcmp(er2.buffer, buf, blen) == 0);
		free(er2.buffer);
		if(syntaxes[i] != ATS_JER_MINIFIED) free(er.buffer);
		/* another codec cannot write it */
		if(syntaxes[i] != ATS_DER) {
			er2 = asn_encode_to_new_buffer(0, ATS_DER, &asn_DEF_AttributeExt, b);
			assert(!er2.buffer || er2.result.encoded <= 0);
			free(er2.buffer);
		}
		ASN_STRUCT_FREE(asn_DEF_AttributeExt, b);
		ASN_STRUCT_FREE(asn_DEF_AttributeExt, u);
	}

	/* a known id keeps selecting its type */
	k = mk_ext(1, 2);
	assert(check_ok(&asn_DEF_AttributeExt, k));
	ASN_STRUCT_FREE(asn_DEF_AttributeExt, k);
	json = "{\"type\":2,\"values\":[true]}";
	rv = asn_decode(0, ATS_JER, &asn_DEF_AttributeExt, (void **)&a, json,
	                strlen(json));
	assert(rv.code != RC_OK);
	ASN_STRUCT_FREE(asn_DEF_AttributeExt, a);

	/* the closed set refuses an unknown id */
	json = "{\"type\":9,\"values\":[true]}";
	{
		Attribute_t *c = 0;
		rv = asn_decode(0, ATS_JER, &asn_DEF_Attribute, (void **)&c, json,
		                strlen(json));
		assert(rv.code != RC_OK);
		ASN_STRUCT_FREE(asn_DEF_Attribute, c);
	}
	return 0;
}
