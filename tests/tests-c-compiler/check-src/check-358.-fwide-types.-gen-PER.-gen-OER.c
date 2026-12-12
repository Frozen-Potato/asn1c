/*
 * Plus zero and minus zero are two abstract values (X.680 21.3 NOTE), so a
 * member of a constructed DEFAULT { r 0 } that holds minus zero is not the
 * default and is written (X.690 11.5), and one of DEFAULT { r -0 } that holds
 * plus zero likewise; before, REAL_compare() called them equal and the
 * member was left out (DER 30 00). A plain REAL DEFAULT and SET OF REAL are
 * as before. See 358-real-zero-sign-default-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Rec.h>

static void
expect(const Rec_t *r, enum asn_transfer_syntax ats, const char *want,
       size_t n) {
	uint8_t out[128];
	asn_enc_rval_t er = asn_encode_to_buffer(0, ats, &asn_DEF_Rec, r, out,
	                                         sizeof(out));
	if(er.encoded != (ssize_t)n || memcmp(out, want, n)) {
		ssize_t i;
		fprintf(stderr, "syntax %d: got", (int)ats);
		for(i = 0; i < er.encoded; i++) fprintf(stderr, " %02x", out[i]);
		fprintf(stderr, "\n");
		abort();
	}
}

#define ALL(der, oer, uper, aper) do { \
	expect(r, ATS_DER, der, sizeof(der) - 1); \
	expect(r, ATS_BASIC_OER, oer, sizeof(oer) - 1); \
	expect(r, ATS_UNALIGNED_BASIC_PER, uper, sizeof(uper) - 1); \
	expect(r, ATS_ALIGNED_BASIC_PER, aper, sizeof(aper) - 1); \
} while(0)

int
main(void) {
	Rec_t *r = calloc(1, sizeof(*r));
	REAL_t *x, *y;

	assert(r);
	r->a = calloc(1, sizeof(*r->a));
	r->b = calloc(1, sizeof(*r->b));
	r->d = calloc(1, sizeof(*r->d));
	r->e = calloc(1, sizeof(*r->e));
	assert(r->a && r->b && r->d && r->e);

	/* every member is its default: nothing is written */
	assert(!asn_double2REAL(&r->a->r, 0.0));
	assert(!asn_double2REAL(&r->b->r, -0.0));
	assert(!asn_double2REAL(r->d, 0.0));
	assert(!asn_double2REAL(r->e, -0.0));
	ALL("\x30\x00", "\x00", "\x00", "\x00");

	/* minus zero in DEFAULT { r 0 } is written */
	assert(!asn_double2REAL(&r->a->r, -0.0));
	ALL("\x30\x05\xa0\x03\x80\x01\x43", "\x80\x01\x43", "\x80\x0a\x18",
	    "\x80\x01\x43");

	/* plus zero in DEFAULT { r -0 } as well */
	assert(!asn_double2REAL(&r->b->r, 0.0));
	ALL("\x30\x09\xa0\x03\x80\x01\x43\xa1\x02\x80\x00",
	    "\xc0\x01\x43\x00", "\xc0\x0a\x18\x00", "\xc0\x01\x43\x00");

	/* a plain REAL DEFAULT 0 holding minus zero, DEFAULT -0 holding plus
	 * zero: written, as before */
	assert(!asn_double2REAL(&r->a->r, 0.0));
	assert(!asn_double2REAL(&r->b->r, -0.0));
	assert(!asn_double2REAL(r->d, -0.0));
	assert(!asn_double2REAL(r->e, 0.0));
	ALL("\x30\x05\x82\x01\x43\x83\x00", "\x30\x01\x43\x00",
	    "\x30\x0a\x18\x00", "\x30\x01\x43\x00");
	assert(!asn_double2REAL(r->d, 0.0));
	assert(!asn_double2REAL(r->e, -0.0));

	/* SET OF REAL with 0 and -0: as before */
	assert(!asn_double2REAL(r->d, 0.0));
	r->s = calloc(1, sizeof(*r->s));
	x = calloc(1, sizeof(*x));
	y = calloc(1, sizeof(*y));
	assert(r->s && x && y);
	assert(!asn_double2REAL(x, 0.0) && !asn_double2REAL(y, -0.0));
	assert(!asn_set_add(&r->s->list, x) && !asn_set_add(&r->s->list, y));
	ALL("\x30\x07\xa4\x05\x09\x00\x09\x01\x43", "\x08\x01\x02\x00\x01\x43",
	    "\x08\x10\x00\x0a\x18", "\x08\x02\x00\x01\x43");
	ASN_STRUCT_FREE(asn_DEF_Rec, r);
	return 0;
}
