/*
 * A value holds the extension additions of one version of its type (X.680
 * 25): after an absent addition which is not OPTIONAL or DEFAULT no later
 * one is present. asn_random_fill() makes such values (KNOWN-ISSUES row
 * 735).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Seq.h>
#include <Set2152.h>
#include <Tail.h>
#include <List.h>

static int seen[8];
static int holes_e, holes_h;

static void
check_seq(const Seq_t *s) {
	int version = 0;	/* how many of b, c, ext1, i */

	/* b, c, the first group and i are mandatory in their versions */
	if(s->b) version = 1;
	if(s->c) { assert(s->b); version = 2; }
	if(s->d || s->e) assert(s->c);
	if(s->ext1) { assert(s->c); version = 3; }	/* f: in the struct */
	if(s->ext2) assert(s->ext1);
	if(s->i) { assert(s->ext1); version = 4; }
	seen[version]++;
	if(!s->e && s->ext1) holes_e++;
	if((!s->ext2 || !s->ext2->h) && s->i) holes_h++;
}

static void
check_round_trip(const asn_TYPE_descriptor_t *td, const void *p) {
	static const enum asn_transfer_syntax syntax[] = {
		ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER,
		ATS_CANONICAL_OER};
	static uint8_t out[1024];
	size_t k;

	for(k = 0; k < sizeof(syntax) / sizeof(syntax[0]); k++) {
		void *q = 0;
		asn_enc_rval_t er = asn_encode_to_buffer(0, syntax[k], td, p, out,
		                                         sizeof(out));
		asn_dec_rval_t rv;
		assert(er.encoded >= 0 && er.encoded <= (ssize_t)sizeof(out));
		rv = asn_decode(0, syntax[k], td, &q, out, er.encoded);
		assert(rv.code == RC_OK);
		assert(td->op->compare_struct(td, p, q) == 0);
		ASN_STRUCT_FREE(*td, q);
	}
}

int
main(void) {
	static const size_t lengths[] = {0, 1, 4, 16, 100, 1000};
	int set_seen[3] = {0, 0, 0};
	int tail_seen[3] = {0, 0, 0};
	int i, k;

	srand(2152);
	for(i = 0; i < 3000; i++) {
		size_t len = lengths[i % 6];
		Seq_t *s = 0;
		Set2152_t *t = 0;
		Tail_t *u = 0;
		List_t *l = 0;

		if(asn_random_fill(&asn_DEF_Seq, (void **)&s, len) == 0) {
			check_seq(s);
			check_round_trip(&asn_DEF_Seq, s);
			ASN_STRUCT_FREE(asn_DEF_Seq, s);
		}
		if(asn_random_fill(&asn_DEF_Set2152, (void **)&t, len) == 0) {
			assert(!t->c || t->b);
			set_seen[!!t->b + !!t->c]++;
			check_round_trip(&asn_DEF_Set2152, t);
			ASN_STRUCT_FREE(asn_DEF_Set2152, t);
		}
		if(asn_random_fill(&asn_DEF_Tail, (void **)&u, len) == 0) {
			assert(!u->c || u->b);
			tail_seen[!!u->b + !!u->c]++;
			check_round_trip(&asn_DEF_Tail, u);
			ASN_STRUCT_FREE(asn_DEF_Tail, u);
		}
		if(asn_random_fill(&asn_DEF_List, (void **)&l, len) == 0) {
			for(k = 0; k < l->list.count; k++)
				check_seq(l->list.array[k]);
			check_round_trip(&asn_DEF_List, l);
			ASN_STRUCT_FREE(asn_DEF_List, l);
		}
	}
	/* every version is made, and values without DEFAULT or all-OPTIONAL
	 * additions of an earlier version */
	for(i = 0; i < 5; i++) assert(seen[i]);
	for(i = 0; i < 3; i++) assert(set_seen[i] && tail_seen[i]);
	assert(holes_e && holes_h);
	return 0;
}
