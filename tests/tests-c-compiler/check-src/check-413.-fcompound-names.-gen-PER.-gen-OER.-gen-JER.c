/*
 * As check-410, for a class that one module defines and another one uses.
 * See 413-class-field-seq-copies-two-modules-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <R1.h>
#include <R2.h>

static const enum asn_transfer_syntax syn[] = {
	ATS_BER, ATS_DER, ATS_BASIC_OER, ATS_CANONICAL_OER,
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_JER
};
#define	NSYN	(sizeof(syn) / sizeof(syn[0]))

static int
valid(const asn_TYPE_descriptor_t *td, const void *p) {
	char eb[200];
	size_t el = sizeof(eb);
	return asn_check_constraints(td, p, eb, &el) == 0;
}

/* The value is valid and is the same after every transfer syntax */
static void
roundtrip(const asn_TYPE_descriptor_t *td, const void *p) {
	unsigned s;

	assert(valid(td, p));
	for(s = 0; s < NSYN; s++) {
		asn_encode_to_new_buffer_result_t nb;
		void *q = 0;
		asn_dec_rval_t rv;

		nb = asn_encode_to_new_buffer(0, syn[s], td, p);
		assert(nb.buffer && nb.result.encoded > 0);
		rv = asn_decode(0, syn[s], td, &q, nb.buffer,
		                (size_t)nb.result.encoded);
		assert(rv.code == RC_OK && q);
		assert(valid(td, q));
		assert(td->op->compare_struct(td, p, q) == 0);
		free(nb.buffer);
		ASN_STRUCT_FREE(*td, q);
	}
}

#define	NEW(p)	do { (p) = calloc(1, sizeof(*(p))); assert(p); } while(0)

static void
test_r1(void) {
	R1_t r;

	memset(&r, 0, sizeof(r));
	r.x.a = 1; r.x.b = 1;
	r.z.a = 2; r.z.b = 0;
	roundtrip(&asn_DEF_R1, &r);
	r.x.a = 10;
	assert(!valid(&asn_DEF_R1, &r));
	r.x.a = 1;
	r.z.a = 10;
	assert(!valid(&asn_DEF_R1, &r));
}

static void
test_r2(void) {
	R2_t r;
	R2__l__Member *m;

	memset(&r, 0, sizeof(r));
	r.y.a = 1; r.y.b = 1;
	NEW(r.v);
	r.v->a = 2;
	NEW(m);
	m->a = 3;
	assert(ASN_SEQUENCE_ADD(&r.l.list, m) == 0);
	roundtrip(&asn_DEF_R2, &r);
	r.y.a = 10;
	assert(!valid(&asn_DEF_R2, &r));
	r.y.a = 1;
	r.v->a = 10;
	assert(!valid(&asn_DEF_R2, &r));
	r.v->a = 2;
	m->a = 10;
	assert(!valid(&asn_DEF_R2, &r));
	m->a = 3;
	assert(valid(&asn_DEF_R2, &r));
	ASN_STRUCT_RESET(asn_DEF_R2, &r);
}

int
main(void) {
	test_r1();
	test_r2();
	return 0;
}
