/*
 * KNOWN-ISSUES row 732: value names inside a DEFAULT in the body of a
 * parameterized object set of another module. The type of the object and the
 * same type with the values written out give the same values and the same
 * octets: an absent member is filled in by the decoder, and a member equal to
 * its default is not written (X.690 11.5, X.691 19.5).
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <PDU.h>
#include <W.h>

static const enum asn_transfer_syntax syntaxes[] = {
	ATS_DER,
#ifndef ASN_DISABLE_OER_SUPPORT
	ATS_CANONICAL_OER,
#endif
#ifndef ASN_DISABLE_UPER_SUPPORT
	ATS_UNALIGNED_CANONICAL_PER,
	ATS_ALIGNED_CANONICAL_PER,
#endif
	ATS_CANONICAL_XER,
};

static size_t
encode(enum asn_transfer_syntax syntax, const asn_TYPE_descriptor_t *td,
	   const void *st, unsigned char *out, size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, syntax, td, st, out, size);
	if(er.encoded < 0 || (size_t)er.encoded > size) {
		printf("%s: cannot encode in syntax %d\n", td->name, (int)syntax);
		assert(0);
	}
	return (size_t)er.encoded;
}

static void *
decode(enum asn_transfer_syntax syntax, const asn_TYPE_descriptor_t *td,
	   const void *buf, size_t size) {
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, syntax, td, &st, buf, size);
	assert(rv.code == RC_OK);
	return st;
}

/*
 * body is the DER of a value of "named" with every member absent; full, if
 * any, is the same value with members written which equal their defaults.
 */
static void
check(int id, const asn_TYPE_descriptor_t *named, const unsigned char *body,
	  size_t body_size, const unsigned char *full, size_t full_size) {
	unsigned char pdu[64], a[1024], b[1024], c[1024];
	const asn_TYPE_descriptor_t *td;
	PDU_t *p;
	void *n;
	const void *v;
	size_t i, len, al, bl, cl;
	int pass;

	for(pass = 0; pass < (full ? 2 : 1); pass++) {
		const unsigned char *in = pass ? full : body;
		len = pass ? full_size : body_size;
		assert(len < 40);
		pdu[0] = 0x30;
		pdu[1] = (unsigned char)(len + 5);
		pdu[2] = 0x80, pdu[3] = 0x01, pdu[4] = (unsigned char)id;
		pdu[5] = 0xa1, pdu[6] = (unsigned char)len;
		memcpy(pdu + 7, in, len);

		p = decode(ATS_BER, &asn_DEF_PDU, pdu, len + 7);
		td = asn_DEF_PDU.elements[1].type->elements[p->v.present - 1].type;
		v = &p->v.choice;
		n = decode(ATS_BER, named, in, len);

		/* DER leaves out what equals its default */
		al = encode(ATS_DER, td, v, a, sizeof(a));
		if(al != body_size || memcmp(a, body, al)) {
			printf("id %d pass %d: DER of the object type differs\n", id, pass);
			assert(0);
		}
		for(i = 0; i < sizeof(syntaxes) / sizeof(syntaxes[0]); i++) {
			al = encode(syntaxes[i], td, v, a, sizeof(a));
			bl = encode(syntaxes[i], named, n, b, sizeof(b));
			if(syntaxes[i] == ATS_CANONICAL_XER) {
				/* the outer tag is the name of the type */
				const unsigned char *x = memchr(a, '>', al);
				const unsigned char *y = memchr(b, '>', bl);
				assert(x && y);
				cl = al - (size_t)(x - a);
				while(cl && x[cl - 1] != '<') cl--;
				assert(cl && (size_t)(y - b) + cl <= bl
					   && !memcmp(x, y, cl));
			} else if(al != bl || memcmp(a, b, al)) {
				printf("id %d pass %d syntax %d: differs from %s\n", id, pass,
					   (int)syntaxes[i], named->name);
				assert(0);
			} else {
				/* and it reads back to the same DER */
				void *again = decode(syntaxes[i], td, a, al);
				cl = encode(ATS_DER, td, again, c, sizeof(c));
				assert(cl == body_size && !memcmp(c, body, cl));
				ASN_STRUCT_FREE(*td, again);
			}
		}
		ASN_STRUCT_FREE(*named, n);
		ASN_STRUCT_FREE(asn_DEF_PDU, p);
	}
}

int
main(void) {
	static const unsigned char empty[] = { 0x30, 0x00 };
	/* some members written which equal their defaults */
	static const unsigned char full[] = {
		0x30, 0x1a,
		0xa0, 0x06, 0x02, 0x01, 0x07, 0x02, 0x01, 0x07,	/* a = { 7, 7 } */
		0xa3, 0x03, 0x80, 0x01, 0x07,		/* e = red : 7 */
		0x85, 0x02, 0x2f, 0x03,			/* g = 1.7.3 */
		0x86, 0x02, 0x2f, 0x07,			/* h = 1.7.7 */
		0xaa, 0x03, 0x01, 0x01, 0xff		/* l = { TRUE } */
	};

	check(1, &asn_DEF_W, empty, sizeof(empty), full, sizeof(full));
	return 0;
}
