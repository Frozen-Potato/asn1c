/*
 * DEFAULTs that are references to values of the same built-in type (see
 * 312-value-ref-same-type-OK.asn1): an empty SEQUENCE decodes with every
 * member at the DEFAULT that the referenced value gives, and a value equal to
 * its DEFAULT is not encoded.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <T.h>

int
main(void) {
	static const uint8_t empty[] = { 0x30, 0x00 };
	T_t *t = 0;
	asn_dec_rval_t rv;
	asn_oid_arc_t arcs[4];
	asn_enc_rval_t er;
	uint8_t out[16];

	rv = asn_decode(0, ATS_BER, &asn_DEF_T, (void **)&t, empty, sizeof(empty));
	assert(rv.code == RC_OK);
	assert(t);

	assert(t->a && *t->a == 1);
	assert(t->b && *t->b == 1.5);
	assert(t->c && t->c->size == 1 && t->c->buf[0] == 0xab);
	assert(t->d && t->d->size == 1 && t->d->buf[0] == 0xa0
	       && t->d->bits_unused == 5);
	assert(t->e && RELATIVE_OID_get_arcs(t->e, arcs, 4) == 2
	       && arcs[0] == 1 && arcs[1] == 2);
	assert(t->f && t->f->size == 2 && memcmp(t->f->buf, "hi", 2) == 0);
	assert(t->h && OBJECT_IDENTIFIER_get_arcs(t->h, arcs, 4) == 4
	       && arcs[0] == 1 && arcs[1] == 3 && arcs[2] == 6 && arcs[3] == 1);
	assert(t->i && *t->i == 5);
	assert(t->j && *t->j == 7);
	assert(t->k && *t->k == 7);

	/* the defaults are not encoded */
	er = der_encode_to_buffer(&asn_DEF_T, t, out, sizeof(out));
	assert(er.encoded == 2);
	assert(out[0] == 0x30 && out[1] == 0x00);
	assert(asn_check_constraints(&asn_DEF_T, t, 0, 0) == 0);

	ASN_STRUCT_FREE(asn_DEF_T, t);
	printf("OK\n");
	return 0;
}
