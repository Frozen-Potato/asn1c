/*
 * As check-410, for a field type with a constrained SEQUENCE and an OPTIONAL
 * INTEGER inside it, three members of it, one inside another SEQUENCE, a
 * member with a DEFAULT and a member with a constraint of its own. See
 * 411-class-field-seq-copies-nested-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <N1.h>
#include <N2.h>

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

/* a valid copy of the field type: a, c.d, b */
/* a valid copy of the field type: a, c.d, b */
#define	FILL(cp)	do { (cp).a = 1; (cp).c.d = 2; (cp).b = 1; } while(0)

/* every integer of the copy is out of its range in turn: not valid */
#define	BREAK(td, top, cp)						\
	do {								\
		(cp).a = 10; assert(!valid(&td, top)); (cp).a = 1;	\
		(cp).c.d = 6; assert(!valid(&td, top)); (cp).c.d = 2;	\
		NEW((cp).c.e); *(cp).c.e = 1; assert(valid(&td, top));	\
		*(cp).c.e = 4; assert(!valid(&td, top));		\
		free((cp).c.e); (cp).c.e = 0;				\
		assert(valid(&td, top));				\
	} while(0)

static void
test_n1(void) {
	N1_t n;

	memset(&n, 0, sizeof(n));
	FILL(n.x);
	FILL(n.z);
	n.p.w = 3;
	NEW(n.p.y);
	FILL(*n.p.y);
	NEW(n.u);
	FILL(*n.u);
	roundtrip(&asn_DEF_N1, &n);
	BREAK(asn_DEF_N1, &n, n.x);
	BREAK(asn_DEF_N1, &n, n.z);
	BREAK(asn_DEF_N1, &n, *n.p.y);
	BREAK(asn_DEF_N1, &n, *n.u);
	n.p.w = 8;
	assert(!valid(&asn_DEF_N1, &n));
	n.p.w = 3;
	assert(valid(&asn_DEF_N1, &n));
	ASN_STRUCT_RESET(asn_DEF_N1, &n);
}

static void
test_n2(void) {
	N2_t n;

	memset(&n, 0, sizeof(n));
	FILL(n.z);
	roundtrip(&asn_DEF_N2, &n);
	NEW(n.x);
	FILL(*n.x);
	roundtrip(&asn_DEF_N2, &n);
	n.x->a = 10;
	assert(!valid(&asn_DEF_N2, &n));
	n.x->a = 1;
	n.z.a = 10;
	assert(!valid(&asn_DEF_N2, &n));
	ASN_STRUCT_RESET(asn_DEF_N2, &n);
}

int
main(void) {
	test_n1();
	test_n2();
	return 0;
}
