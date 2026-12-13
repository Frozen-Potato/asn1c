/*
 * A member typed by a class field whose type is a SEQUENCE, SET, CHOICE,
 * SEQUENCE OF or SET OF written inside the class may have a DEFAULT: the C
 * of the DEFAULT callbacks used the descriptor of the SEQUENCE type
 * (asn_DEF_SEQUENCE, undeclared) instead of the descriptor of the member's
 * own copy of the type, and did not compile. A member holding its default is
 * not written, and a decoder fills the default in. See
 * 384-class-field-inline-constructed-default-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Dfl.h>
#include <Nest.h>

static void
encode_is(const asn_TYPE_descriptor_t *td, const void *p,
          enum asn_transfer_syntax ats, const char *want, size_t n) {
	uint8_t out[512];
	asn_enc_rval_t er = asn_encode_to_buffer(0, ats, td, p, out,
	                                         sizeof(out));
	if(er.encoded != (ssize_t)n || memcmp(out, want, n)) {
		ssize_t i;
		fprintf(stderr, "syntax %d: got", (int)ats);
		for(i = 0; i < er.encoded; i++) fprintf(stderr, " %02x", out[i]);
		fprintf(stderr, "\n");
		abort();
	}
}

static void
roundtrip(const asn_TYPE_descriptor_t *td, const void *p,
          enum asn_transfer_syntax ats) {
	uint8_t out[2048];
	void *q = 0;
	asn_enc_rval_t er = asn_encode_to_buffer(0, ats, td, p, out,
	                                         sizeof(out));
	asn_dec_rval_t rv;

	assert(er.encoded > 0 && er.encoded <= (ssize_t)sizeof(out));
	rv = asn_decode(0, ats, td, &q, out, (size_t)er.encoded);
	assert(rv.code == RC_OK);
	assert(td->op->compare_struct(td, p, q) == 0);
	ASN_STRUCT_FREE(*td, q);
}

static void
roundtrip_all(const asn_TYPE_descriptor_t *td, const void *p) {
	roundtrip(td, p, ATS_DER);
	roundtrip(td, p, ATS_BASIC_OER);
	roundtrip(td, p, ATS_UNALIGNED_BASIC_PER);
	roundtrip(td, p, ATS_ALIGNED_BASIC_PER);
	roundtrip(td, p, ATS_BASIC_XER);
	roundtrip(td, p, ATS_CANONICAL_XER);
}

int
main(void) {
	Dfl_t *d = 0;
	Nest_t *n = 0;
	asn_dec_rval_t rv;
	char *s;
	asn_enc_rval_t er;
	uint8_t out[512];
	asn_codec_ctx_t ctx;

	/* the DER of a value holding all the defaults is the member y alone;
	 * the decoder fills the defaults in */
	rv = asn_decode(0, ATS_DER, &asn_DEF_Dfl, (void **)&d,
			"\x30\x03\x80\x01\xff", 5);
	assert(rv.code == RC_OK && d && d->y);
	assert(d->x && d->x->a == 1 && d->x->b);
	assert(d->s && d->s->a == 2 && !d->s->b);
	assert(d->c && d->c->present == Dfl__c_PR_a && d->c->choice.a == 3);
	assert(d->q && d->q->list.count == 2);
	assert(*d->q->list.array[0] == 4 && *d->q->list.array[1] == 5);
	assert(d->t && d->t->list.count == 1 && *d->t->list.array[0] == 6);
	encode_is(&asn_DEF_Dfl, d, ATS_DER, "\x30\x03\x80\x01\xff", 5);
	roundtrip_all(&asn_DEF_Dfl, d);

	/* a member that is not its default is written */
	d->x->a = 9;
	encode_is(&asn_DEF_Dfl, d, ATS_DER,
		  "\x30\x0b\x80\x01\xff\xa1\x06\x80\x01\x09\x81\x01\xff", 13);
	roundtrip_all(&asn_DEF_Dfl, d);
	d->x->a = 1;
	d->c->present = Dfl__c_PR_b;
	d->c->choice.b = 1;
	encode_is(&asn_DEF_Dfl, d, ATS_DER,
		  "\x30\x08\x80\x01\xff\xa3\x03\x81\x01\xff", 10);
	roundtrip_all(&asn_DEF_Dfl, d);
	*d->t->list.array[0] = 7;
	roundtrip_all(&asn_DEF_Dfl, d);

	/* the XML of the default is the XML of the value */
	memset(&ctx, 0, sizeof(ctx));
	er = asn_encode_to_buffer(0, ATS_CANONICAL_XER, &asn_DEF_Dfl, d, out,
				  sizeof(out) - 1);
	assert(er.encoded > 0);
	out[er.encoded] = 0;
	s = (char *)out;
	assert(strstr(s, "<x><a>1</a><b><true/></b></x>"));
	ASN_STRUCT_FREE(asn_DEF_Dfl, d);

	/* nested: the default of a member of an inline type, and of a type
	 * that is itself a DEFAULT */
	rv = asn_decode(0, ATS_DER, &asn_DEF_Nest, (void **)&n, "\x30\x00", 2);
	assert(rv.code == RC_OK && n && n->i && n->i->z);
	assert(n->i->z->a == 7 && n->i->z->b && !n->o);
	encode_is(&asn_DEF_Nest, n, ATS_DER, "\x30\x00", 2);
	roundtrip_all(&asn_DEF_Nest, n);
	ASN_STRUCT_FREE(asn_DEF_Nest, n);
	n = 0;
	rv = asn_decode(0, ATS_DER, &asn_DEF_Nest, (void **)&n,
			"\x30\x02\xa1\x00", 4);
	assert(rv.code == RC_OK && n && n->o && n->o->w);
	assert(n->o->w->a == 8 && !n->o->w->b);
	encode_is(&asn_DEF_Nest, n, ATS_DER, "\x30\x02\xa1\x00", 4);
	roundtrip_all(&asn_DEF_Nest, n);
	ASN_STRUCT_FREE(asn_DEF_Nest, n);
	return 0;
}
