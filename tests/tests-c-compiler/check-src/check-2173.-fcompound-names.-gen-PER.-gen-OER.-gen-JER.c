/*
 * KNOWN-ISSUES rows 745 and 774: a DEFAULT naming a value of an identical
 * type, and a value imported with names of its own module in it.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <T.h>

static const enum asn_transfer_syntax rules[] = {
	ATS_DER, ATS_BER, ATS_UNALIGNED_BASIC_PER, ATS_UNALIGNED_CANONICAL_PER,
	ATS_ALIGNED_BASIC_PER, ATS_ALIGNED_CANONICAL_PER, ATS_BASIC_OER,
	ATS_CANONICAL_OER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER
};

int
main(void) {
	static const unsigned char absent[] = { 0x30, 0x02, 0x86, 0x00 };
	unsigned char buf[2048], again[2048];
	T_t *t = 0;
	asn_dec_rval_t rv;
	asn_enc_rval_t er;
	size_t i;

	rv = asn_decode(0, ATS_BER, &asn_DEF_T, (void **)&t, absent,
		sizeof(absent));
	assert(rv.code == RC_OK);
	/* x and y are 5 and 6 where the values are written */
	assert(t->m && t->m->a == 5 && t->m->b && *t->m->b == 6);
	assert(t->m->ext1 && t->m->ext1->g);
	assert(t->n && t->n->list.count == 2 && *t->n->list.array[0] == 5
		&& *t->n->list.array[1] == 6);
	/* and 9 and 8 where ownSet is written */
	assert(t->o && t->o->list.count == 2
		&& *t->o->list.array[0] + *t->o->list.array[1] == 17);
	assert(t->p && t->p->a == 5 && t->p->b && *t->p->b == 6);
	assert(t->q && t->q->a == 5 && t->q->b && *t->q->b == 6);
	assert(t->r && t->r->list.count == 2 && *t->r->list.array[0] == 5);

	for(i = 0; i < sizeof(rules) / sizeof(rules[0]); i++) {
		T_t *back = 0;
		er = asn_encode_to_buffer(0, rules[i], &asn_DEF_T, t, buf,
			sizeof(buf));
		assert(er.encoded > 0 && (size_t)er.encoded < sizeof(buf));
		rv = asn_decode(0, rules[i], &asn_DEF_T, (void **)&back, buf,
			er.encoded);
		assert(rv.code == RC_OK);
		er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_T, back, again,
			sizeof(again));
		assert(er.encoded == sizeof(absent)
			&& !memcmp(again, absent, sizeof(absent)));
		ASN_STRUCT_FREE(asn_DEF_T, back);
	}

	ASN_STRUCT_FREE(asn_DEF_T, t);
	return 0;
}
