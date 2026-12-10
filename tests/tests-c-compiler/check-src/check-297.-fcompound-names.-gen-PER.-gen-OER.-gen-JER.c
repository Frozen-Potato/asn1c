/*
 * The random fill of a SEQUENCE OF / SET OF whose element is an open type
 * (the elements are made, of the row the identifier selects), and of a
 * SEQUENCE whose open type is in an extension group before the group that
 * holds its identifier: the fill never fails (see
 * 297-open-type-fill-list-late-OK.asn1; X.682 10.12, 10.18, 10.19). The
 * lists stayed empty, and the later identifier made about 4 percent of the
 * fills fail.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <Ls.h>
#include <Lt.h>
#include <Lo.h>
#include <Dl.h>
#include <Dm.h>
#include <Tw.h>
#include <Ts.h>
#include <Tc.h>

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


/* returns the number of open type values the value has */
typedef int (*count_f)(const void *st);

static void
fill(const asn_TYPE_descriptor_t *td, count_f count, int n) {
	int total = 0, k;
	for(k = 0; k < n; k++) {
		void *st = 0;
		char errbuf[256];
		size_t errlen = sizeof(errbuf);
		srand((unsigned)(1000 + k));	/* a fixed range of seeds */
		if(asn_random_fill(td, &st, 16) != 0) {
			fprintf(stderr, "%s: random fill failed (seed %d)\n",
				td->name, 1000 + k);
			abort();
		}
		assert(st);
		if(asn_check_constraints(td, st, errbuf, &errlen) != 0) {
			fprintf(stderr, "%s: random value fails: %s\n",
				td->name, errbuf);
			xer_fprint(stderr, td, st);
			abort();
		}
		total += count(st);
		round_trips(td, st);
		ASN_STRUCT_FREE(*td, st);
	}
	if(total == 0) {
		fprintf(stderr, "%s: the open type is never present\n", td->name);
		abort();
	}
}

static int c_Ls(const void *p) { return ((const Ls_t *)p)->vals.list.count; }
static int c_Lt(const void *p) { return ((const Lt_t *)p)->vals.list.count; }
static int c_Lo(const void *p) {
	/* SIZE(1..3): never empty */
	assert(((const Lo_t *)p)->vals.list.count >= 1);
	return ((const Lo_t *)p)->vals.list.count;
}
static int c_Dl(const void *p) {
	const Dl_t *s = (const Dl_t *)p;
	/* a group is an extension addition: absent, or whole */
	if(!s->ext1) return 0;
	assert(s->ext1->v.present != 0 && s->ext2);
	return 1;
}
static int c_Dm(const void *p) {
	const Dm_t *s = (const Dm_t *)p;
	return s->ext1 ? s->ext1->v != 0 : 0;
}

static int c_Tw(const void *p) {
	const Tw_t *s = (const Tw_t *)p;
	/* a group is absent, or whole: v then has its row */
	if(s->ext1) assert(s->ext1->v.present != 0);
	return s->ext1 != 0;
}
static int c_Ts(const void *p) {
	const Ts_t *s = (const Ts_t *)p;
	if(s->ext1) assert(s->ext1->v.present != 0);
	return s->ext1 != 0;
}
static int c_Tc(const void *p) {
	const Tc_t *s = (const Tc_t *)p;
	if(s->ext1) assert(s->ext1->s.v.present != 0);
	return s->ext1 != 0;
}

int
main(void) {
	fill(&asn_DEF_Ls, c_Ls, 2500);
	fill(&asn_DEF_Lt, c_Lt, 2500);
	fill(&asn_DEF_Lo, c_Lo, 2500);
	fill(&asn_DEF_Dl, c_Dl, 3000);
	fill(&asn_DEF_Dm, c_Dm, 3000);
	fill(&asn_DEF_Tw, c_Tw, 3000);
	fill(&asn_DEF_Ts, c_Ts, 3000);
	fill(&asn_DEF_Tc, c_Tc, 3000);
	printf("OK\n");
	return 0;
}
