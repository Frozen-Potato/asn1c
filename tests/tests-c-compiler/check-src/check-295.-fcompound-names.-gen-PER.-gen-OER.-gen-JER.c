/*
 * The random fill of an open type member in a [[ ]] extension group, or in a
 * nested type whose identifier is outside it (see
 * 295-open-type-fill-outer-OK.asn1): the holder is known while it is filled,
 * the member is present, of the row of the identifier, and every value
 * round-trips (X.682 10.12, 10.18). It left them absent, and failed for a
 * mandatory one.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <Gm.h>
#include <Go.h>
#include <Sg.h>
#include <Nm.h>
#include <Nb.h>
#include <No.h>
#include <Ns.h>
#include <Nn.h>
#include <Ng.h>
#include <Ch.h>
#include <Lg.h>
#include <Ln.h>
#include <Sd.h>

/* every syntax decodes the bytes of st back to a value equal to st */
static void
round_trips(const asn_TYPE_descriptor_t *td, const void *st) {
	static const enum asn_transfer_syntax syns[] = {
		ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER,
		ATS_UNALIGNED_BASIC_PER, ATS_UNALIGNED_CANONICAL_PER,
		ATS_ALIGNED_BASIC_PER, ATS_ALIGNED_CANONICAL_PER, ATS_BASIC_OER,
		ATS_CANONICAL_OER
	};
	size_t i;
	for(i = 0; i < sizeof(syns) / sizeof(syns[0]); i++) {
		asn_encode_to_new_buffer_result_t r =
			asn_encode_to_new_buffer(0, syns[i], td, st);
		void *back = 0;
		asn_dec_rval_t rv;
		assert(r.buffer && r.result.encoded > 0);
		rv = asn_decode(0, syns[i], td, &back, r.buffer,
				(size_t)r.result.encoded);
		if(rv.code != RC_OK) {
			fprintf(stderr, "%s: syntax %d: cannot decode\n",
				td->name, (int)syns[i]);
			abort();
		}
		if(td->op->compare_struct(td, st, back) != 0
		   || td->op->compare_struct(td, back, st) != 0) {
			fprintf(stderr, "%s: syntax %d: decoded value differs\n",
				td->name, (int)syns[i]);
			abort();
		}
		ASN_STRUCT_FREE(*td, back);
		free(r.buffer);
	}
}

/* 1: the open type is present, 0: it is absent, -1: no holder to have it */
typedef int (*present_f)(const void *st);

/*
 * Fill n times: all succeed when must_fill, each value checks and
 * round-trips; when mandatory, the open type is present whenever its
 * holder is; and it is present in some of them.
 */
static void
fill(const asn_TYPE_descriptor_t *td, present_f present, int mandatory,
     int n) {
	int with = 0, k;
	for(k = 0; k < n; k++) {
		void *st = 0;
		char errbuf[256];
		size_t errlen = sizeof(errbuf);
		int p;
		if(asn_random_fill(td, &st, 16) != 0) {
			fprintf(stderr, "%s: random fill failed\n", td->name);
			abort();
		}
		assert(st);
		if(asn_check_constraints(td, st, errbuf, &errlen) != 0) {
			fprintf(stderr, "%s: random value fails: %s\n",
				td->name, errbuf);
			xer_fprint(stderr, td, st);
			abort();
		}
		p = present(st);
		if(p == 0 && mandatory) {
			fprintf(stderr, "%s: the open type is absent\n", td->name);
			abort();
		}
		if(p > 0) with++;
		round_trips(td, st);
		ASN_STRUCT_FREE(*td, st);
	}
	if(with == 0) {
		fprintf(stderr, "%s: the open type is never present\n", td->name);
		abort();
	}
}

static int p_Gm(const void *p) {
	const Gm_t *s = (const Gm_t *)p;
	return s->ext1 ? s->ext1->val.present != 0 : -1;
}
static int p_Go(const void *p) {
	const Go_t *s = (const Go_t *)p;
	return s->ext2 ? s->ext2->val != 0 : -1;
}
static int p_Sg(const void *p) {
	const Sg_t *s = (const Sg_t *)p;
	return s->ext1 ? s->ext1->val.present != 0 : -1;
}
static int p_Nm(const void *p) {
	return ((const Nm_t *)p)->inner.val.present != 0;
}
static int p_Nb(const void *p) {
	return ((const Nb_t *)p)->inner.val.present != 0;
}
static int p_No(const void *p) {
	const No_t *s = (const No_t *)p;
	return s->inner ? s->inner->val.present != 0 : -1;
}
static int p_Ns(const void *p) {
	return ((const Ns_t *)p)->inner.val.present != 0;
}
static int p_Nn(const void *p) {
	return ((const Nn_t *)p)->a.b.val.present != 0;
}
static int p_Ng(const void *p) {
	const Ng_t *s = (const Ng_t *)p;
	return s->inner.ext1 ? s->inner.ext1->val.present != 0 : -1;
}
static int p_Ch(const void *p) {
	const Ch_t *s = (const Ch_t *)p;
	return s->c.present == Ch__c_PR_p ? s->c.choice.p.val.present != 0 : -1;
}
static int p_Lg(const void *p) {
	const Lg_t *s = (const Lg_t *)p;
	int i, r = -1;
	for(i = 0; i < s->list.count; i++) {
		int q = p_Gm(s->list.array[i]);
		if(q == 0) return 0;
		if(q > 0) r = 1;
	}
	return r;
}
static int p_Ln(const void *p) {
	const Ln_t *s = (const Ln_t *)p;
	int i, r = -1;
	for(i = 0; i < s->list.count; i++) {
		if(!p_Nm(s->list.array[i])) return 0;
		r = 1;
	}
	return r;
}
static int p_Sd(const void *p) {
	const Sd_t *s = (const Sd_t *)p;
	return s->ext1 != 0;
}

int
main(void) {
	/* in a group, the identifier in the root */
	fill(&asn_DEF_Gm, p_Gm, 1, 300);
	fill(&asn_DEF_Go, p_Go, 0, 300);
	fill(&asn_DEF_Sg, p_Sg, 1, 300);
	/* in a nested type, the identifier outside it */
	fill(&asn_DEF_Nm, p_Nm, 1, 300);
	fill(&asn_DEF_Nb, p_Nb, 1, 300);
	fill(&asn_DEF_No, p_No, 0, 300);
	fill(&asn_DEF_Ns, p_Ns, 1, 300);
	fill(&asn_DEF_Nn, p_Nn, 1, 300);
	fill(&asn_DEF_Ng, p_Ng, 1, 300);
	fill(&asn_DEF_Ch, p_Ch, 1, 300);
	fill(&asn_DEF_Lg, p_Lg, 1, 200);
	fill(&asn_DEF_Ln, p_Ln, 1, 200);
	fill(&asn_DEF_Sd, p_Sd, 0, 200);
	printf("OK\n");
	return 0;
}
