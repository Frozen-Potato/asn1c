/*
 * As check-410, in a parameterized type with two instances (the C file of
 * the parameterized type holds both) and in a type that uses an instance and
 * the field type itself. See 412-class-field-seq-copies-parameterized-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <PI.h>
#include <PB.h>
#include <PX.h>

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
test_p(void) {
	PI_t pi;
	PB_t pb;
	PX_t px;

	memset(&pi, 0, sizeof(pi));
	pi.x.a = 1; pi.x.b = 1;
	pi.z.a = 2; pi.z.b = 0;
	pi.k = 4;
	roundtrip(&asn_DEF_PI, &pi);
	pi.x.a = 10;
	assert(!valid(&asn_DEF_PI, &pi));
	pi.x.a = 1;
	pi.z.a = 10;
	assert(!valid(&asn_DEF_PI, &pi));
	pi.z.a = 2;
	pi.k = 5;
	assert(!valid(&asn_DEF_PI, &pi));

	memset(&pb, 0, sizeof(pb));
	pb.x.a = 3; pb.x.b = 1;
	pb.z.a = 4; pb.z.b = 1;
	pb.k = 1;
	roundtrip(&asn_DEF_PB, &pb);
	pb.z.a = 10;
	assert(!valid(&asn_DEF_PB, &pb));
	pb.z.a = 4;
	pb.x.a = 10;
	assert(!valid(&asn_DEF_PB, &pb));

	memset(&px, 0, sizeof(px));
	px.m.x.a = 1; px.m.z.a = 2; px.m.k = 3;
	px.n.x.a = 4; px.n.z.a = 5; px.n.k = 1;
	px.y.a = 6; px.y.b = 1;
	roundtrip(&asn_DEF_PX, &px);
	px.y.a = 10;
	assert(!valid(&asn_DEF_PX, &px));
	px.y.a = 6;
	px.n.z.a = 10;
	assert(!valid(&asn_DEF_PX, &px));
	px.n.z.a = 5;
	px.m.x.a = 10;
	assert(!valid(&asn_DEF_PX, &px));
}

int
main(void) {
	test_p();
	return 0;
}
