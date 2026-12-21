#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <asn_random_fill.h>
#include <P.h>
#include <Pset.h>
#include <Chain.h>
#include <Prim.h>
#include <Pick.h>
#include <R.h>
#include <Rn.h>
#include <Tree.h>
#include <Bush.h>
#include <Far.h>
#include <Inf.h>
#include <InfC.h>
#include <InfL.h>
#include <InfT.h>
#include <Skip.h>
#include <Huge.h>
#include <Lst.h>
#include <LstO.h>
#include <LstX.h>
#include <Grp.h>
#include <Dflt.h>
#include <Inner.h>
#include <Nx.h>
#include <Nx2.h>
#include <Qp1.h>
#include <Qp2.h>
#include <Li.h>
#include <Li2.h>
#include <Cn.h>
#include <Cn2.h>
#include <Many.h>
#include <Many2.h>
#include <Rare2.h>
#include <Rare4.h>
#include <Kids2.h>
#include <Levels.h>
#include <Open.h>
#include <OpenG.h>
#include <OpenC.h>
#include <Self.h>

/*
 * A random value is a value of the type whatever length is asked for, and the
 * fill of a recursive type ends (KNOWN-ISSUES row 525). Nothing here depends
 * on the numbers that random() gives.
 */

static const size_t lengths[] = {1, 2, 3, 8, 20, 64, 150};
static const enum asn_transfer_syntax codecs[] = {
	ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER,
	ATS_BASIC_OER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER
};

static void *
fill(const asn_TYPE_descriptor_t *td, size_t length) {
	char why[256];
	size_t size = sizeof(why);
	void *st = NULL;

	if(asn_random_fill(td, &st, length) != 0 || !st) {
		fprintf(stderr, "%s, length %d: no value\n", td->name,
			(int)length);
		abort();
	}
	if(asn_check_constraints(td, st, why, &size) != 0) {
		fprintf(stderr, "%s, length %d: %s\n", td->name, (int)length, why);
		abort();
	}
	return st;
}

static void
round_trip(const asn_TYPE_descriptor_t *td, const void *st) {
	size_t i;

	for(i = 0; i < sizeof(codecs) / sizeof(codecs[0]); i++) {
		asn_encode_to_new_buffer_result_t er =
			asn_encode_to_new_buffer(NULL, codecs[i], td, st);
		asn_dec_rval_t dr;
		void *dec = NULL;
		if(er.result.encoded < 0 || !er.buffer) {
			fprintf(stderr, "%s codec %d: encode failed\n", td->name,
				(int)i);
			abort();
		}
		dr = asn_decode(NULL, codecs[i], td, &dec, er.buffer,
				(size_t)er.result.encoded);
		if(dr.code != RC_OK
		   || asn_check_constraints(td, dec, NULL, NULL) != 0) {
			fprintf(stderr, "%s codec %d: decode failed\n", td->name,
				(int)i);
			abort();
		}
		ASN_STRUCT_FREE(*td, dec);
		free(er.buffer);
	}
}

/* Valid values; the first "coded" of each length go through every codec */
static void
fills(const asn_TYPE_descriptor_t *td, int rounds, int coded) {
	size_t i;
	int n;

	for(i = 0; i < sizeof(lengths) / sizeof(lengths[0]); i++) {
		for(n = 0; n < rounds; n++) {
			void *st = fill(td, lengths[i]);
			if(n < coded) round_trip(td, st);
			ASN_STRUCT_FREE(*td, st);
		}
	}
}

/* A type without a finite value: the fill ends and leaves nothing */
static void
no_value(const asn_TYPE_descriptor_t *td, int rounds) {
	size_t i;
	int n;

	for(i = 0; i < sizeof(lengths) / sizeof(lengths[0]); i++) {
		for(n = 0; n < rounds; n++) {
			void *st = NULL;
			assert(asn_random_fill(td, &st, lengths[i]) == -1);
			assert(st == NULL);
		}
	}
}

static int
depth(const R_t *r) {
	int l, rr;

	if(r->present == R_PR_lit) return 1;
	/* the three others have the same members */
	if(r->present == R_PR_add) {
		l = depth(r->choice.add.l);
		rr = depth(r->choice.add.r);
	} else if(r->present == R_PR_mul) {
		l = depth(r->choice.mul.l);
		rr = depth(r->choice.mul.r);
	} else {
		assert(r->present == R_PR_sub);
		l = depth(r->choice.sub.l);
		rr = depth(r->choice.sub.r);
	}
	return 1 + (l > rr ? l : rr);
}

/* The checks of a WITH COMPONENTS constraint by one fill: as many as redraws */
static asn_constr_check_f *inner_orig;
static size_t inner_calls;

static int
inner_count(const asn_TYPE_descriptor_t *td, const void *sptr,
	    asn_app_constraint_failed_f *cb, void *key) {
	inner_calls++;
	return inner_orig(td, sptr, cb, key);
}

/* The constraint of td asks for a value that never ends: the fill gives up
 * after a limited number of draws, at a limited depth */
static void
never_ends(asn_TYPE_descriptor_t *td) {
	size_t i;

	inner_orig = td->encoding_constraints.inner_constraints;
	assert(inner_orig);
	td->encoding_constraints.inner_constraints = inner_count;
	for(i = 0; i < sizeof(lengths) / sizeof(lengths[0]); i++) {
		void *st = NULL;
		inner_calls = 0;
		assert(asn_random_fill(td, &st, lengths[i]) == -1);
		assert(st == NULL);
		assert(inner_calls > 0);
		assert(inner_calls <= ASN__RFILL_REDRAWS + lengths[i] + 1);
	}
	td->encoding_constraints.inner_constraints = inner_orig;
}

int
main(void) {
	int seen[5] = {0, 0, 0, 0, 0};
	int n;
	void *st;

	fills(&asn_DEF_P, 300, 10);
	fills(&asn_DEF_Pset, 300, 10);
	fills(&asn_DEF_Chain, 300, 10);
	fills(&asn_DEF_Prim, 100, 10);
	fills(&asn_DEF_Bush, 100, 10);
	fills(&asn_DEF_Skip, 100, 10);
	fills(&asn_DEF_Lst, 100, 10);
	fills(&asn_DEF_LstO, 100, 10);
	fills(&asn_DEF_LstX, 100, 10);
	fills(&asn_DEF_Grp, 100, 10);
	fills(&asn_DEF_Dflt, 100, 10);
	fills(&asn_DEF_Inner, 100, 10);
	fills(&asn_DEF_Open, 100, 10);
	fills(&asn_DEF_OpenG, 100, 10);
	fills(&asn_DEF_OpenC, 100, 10);
	{
		int seed, open = 0;
		for(seed = 0; seed < 300; seed++) {
			OpenC_t *v;
			srand(seed);
			v = fill(&asn_DEF_OpenC, 64);
			if(v->c.present == OpenC__c_PR_v) open++;
			round_trip(&asn_DEF_OpenC, v);
			ASN_STRUCT_FREE(asn_DEF_OpenC, v);
		}
		assert(open > 0 && open < 300);
	}
	/* Large or deep values: few go through the codecs */
	fills(&asn_DEF_R, 100, 2);
	fills(&asn_DEF_Rn, 100, 2);
	fills(&asn_DEF_Far, 100, 1);
	fills(&asn_DEF_Tree, 20, 1);
	fills(&asn_DEF_Self, 100, 0);

	no_value(&asn_DEF_Inf, 50);
	no_value(&asn_DEF_InfC, 50);
	no_value(&asn_DEF_InfL, 50);
	no_value(&asn_DEF_InfT, 5);
	no_value(&asn_DEF_Huge, 1);

	/* A constraint that asks for a value that never ends */
	never_ends(&asn_DEF_Nx2);
	never_ends(&asn_DEF_Li2);
	never_ends(&asn_DEF_Cn2);
	never_ends(&asn_DEF_Many2);
	no_value(&asn_DEF_Nx2, 5);
	no_value(&asn_DEF_Qp2, 5);
	no_value(&asn_DEF_Li2, 2);
	no_value(&asn_DEF_Cn2, 5);
	fills(&asn_DEF_Nx, 100, 5);
	fills(&asn_DEF_Qp1, 100, 5);
	fills(&asn_DEF_Li, 100, 5);
	fills(&asn_DEF_Cn, 100, 5);
	fills(&asn_DEF_Many, 100, 0);
	/* and for one that is there but rare, or deep */
	fills(&asn_DEF_Rare2, 20, 5);
	fills(&asn_DEF_Rare4, 20, 5);
	fills(&asn_DEF_Kids2, 20, 1);
	/* (the decoders refuse so many levels, see ASN__DEFAULT_STACK_MAX) */
	fills(&asn_DEF_Levels, 5, 0);
	for(n = 0; n < 200; n++) {
		st = fill(&asn_DEF_Nx, 64);
		assert(((const Nx_t *)st)->n == NULL);
		ASN_STRUCT_FREE(asn_DEF_Nx, st);
		st = fill(&asn_DEF_Qp1, 64);
		assert(((const Qp1_t *)st)->q == NULL);
		ASN_STRUCT_FREE(asn_DEF_Qp1, st);
		st = fill(&asn_DEF_Li, 64);
		assert(((const Li_t *)st)->l.list.count == 0);
		ASN_STRUCT_FREE(asn_DEF_Li, st);
		st = fill(&asn_DEF_Cn, 64);
		assert(((const Cn_t *)st)->present == Cn_PR_i);
		ASN_STRUCT_FREE(asn_DEF_Cn, st);
	}

	/* R in R in R ...: no deeper than the limit, one level to end it */
	for(n = 0; n < 2000; n++) {
		st = fill(&asn_DEF_R, 64);
		assert(depth((const R_t *)st) <= ASN__RFILL_RECURSION + 1);
		ASN_STRUCT_FREE(asn_DEF_R, st);
	}

	/* Each of the primitive alternatives can end a value, not only one; the
	 * constructed one is not needed */
	for(n = 0; n < 2000; n++) {
		const Pick_t *p;
		st = fill(&asn_DEF_Pick, 9);
		p = (const Pick_t *)st;
		assert(p->c.present > 0 && p->c.present <= 4);
		seen[p->c.present]++;
		ASN_STRUCT_FREE(asn_DEF_Pick, st);
	}
	assert(seen[Pick__c_PR_o] && seen[Pick__c_PR_i] && seen[Pick__c_PR_b]);
	assert(!seen[Pick__c_PR_q]);

	/* A direct call of the operation makes a whole value too */
	for(n = 0; n < 200; n++) {
		st = NULL;
		assert(asn_DEF_Pset.op->random_fill(&asn_DEF_Pset, &st, 0, 8).code
		       == ARFILL_OK);
		assert(asn_check_constraints(&asn_DEF_Pset, st, NULL, NULL) == 0);
		ASN_STRUCT_FREE(asn_DEF_Pset, st);
	}
	/* Without any length there is none, as before */
	st = NULL;
	assert(asn_random_fill(&asn_DEF_P, &st, 0) == -1 && st == NULL);

	return 0;
}
