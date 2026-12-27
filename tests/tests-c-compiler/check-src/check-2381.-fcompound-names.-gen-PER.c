/*
 * "obj.&Type" keeps the tagging and extensibility defaults of the module of
 * the object (X.680 13.3, 13.4, 31.2.7). The octets are made by hand from
 * X.690 8.14 and X.691 19. See 2381-object-type-defaults-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <A.h>
#include <B.h>
#include <C.h>
#include <D.h>
#include <E.h>
#include <F.h>
#include <Plain.h>

static void
is(const asn_TYPE_descriptor_t *td, const void *st,
   enum asn_transfer_syntax ats, const uint8_t *want, size_t size) {
	uint8_t buf[64];
	void *back = 0;
	asn_enc_rval_t er =
		asn_encode_to_buffer(0, ats, td, st, buf, sizeof(buf));
	if(er.encoded != (ssize_t)size || memcmp(buf, want, size)) {
		ssize_t i;
		fprintf(stderr, "%s:", td->name);
		for(i = 0; i < er.encoded; i++)
			fprintf(stderr, " %02x", buf[i]);
		fprintf(stderr, "\n");
		assert(!"octets");
	}
	assert(asn_decode(0, ats, td, &back, want, size).code == RC_OK);
	er = asn_encode_to_buffer(0, ats, td, back, buf, sizeof(buf));
	assert(er.encoded == (ssize_t)size && !memcmp(buf, want, size));
	ASN_STRUCT_FREE(*td, back);
}

#define	DER(T, v, ...) do { static const uint8_t w[] = { __VA_ARGS__ }; \
	is(&asn_DEF_##T, &v, ATS_DER, w, sizeof(w)); } while(0)
#define	UPER(T, v, ...) do { static const uint8_t w[] = { __VA_ARGS__ }; \
	is(&asn_DEF_##T, &v, ATS_UNALIGNED_BASIC_PER, w, sizeof(w)); } while(0)

int
main(void) {
	A_t a;
	B_t b;
	C_t c;
	D_t d;
	E_t e;
	F_t f;
	Plain_t plain;

	/* IMPLICIT TAGS: a is implicit, the untagged choice b explicit */
	memset(&a, 0, sizeof(a));
	a.a = 5;
	a.b.present = A__b_PR_x;
	a.b.choice.x = 1;
	DER(A, a, 0x30, 0x08, 0x80, 0x01, 0x05, 0xa1, 0x03, 0x01, 0x01, 0xff);

	/* EXPLICIT TAGS: no automatic tags in an AUTOMATIC module */
	memset(&b, 0, sizeof(b));
	b.a = 5;
	b.b = 1;
	DER(B, b, 0x30, 0x06, 0x02, 0x01, 0x05, 0x01, 0x01, 0xff);

	/* no extension bit: three bits of a */
	memset(&c, 0, sizeof(c));
	c.a = 5;
	UPER(C, c, 0xa0);
	memset(&plain, 0, sizeof(plain));
	plain.a = 5;
	UPER(Plain, plain, 0xa0);

	/* EXTENSIBILITY IMPLIED where the object is: the extension bit */
	memset(&d, 0, sizeof(d));
	d.a = 5;
	UPER(D, d, 0x50);

	/* a tag written beside it takes the using module's mode */
	memset(&e, 0, sizeof(e));
	e.a = 5;
	e.b = 1;
	DER(E, e, 0xa5, 0x06, 0x02, 0x01, 0x05, 0x01, 0x01, 0xff);

	/* on an untagged CHOICE explicit, its alternatives as written */
	memset(&f, 0, sizeof(f));
	f.present = F_PR_a;
	f.choice.a = 1;
	DER(F, f, 0xa5, 0x03, 0x01, 0x01, 0xff);

	return 0;
}
