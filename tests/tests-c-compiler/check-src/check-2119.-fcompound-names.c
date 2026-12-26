/*
 * KNOWN-ISSUES row 740: the actual parameter of a nested parameterized set
 * is read in the module which wrote it, through two levels of nesting.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <PDU.h>
#include <W.h>
#include <V.h>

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
	static const unsigned char full7[] = {
		0x30, 0x08, 0x80, 0x01, 0x07, 0xa1, 0x03, 0x02, 0x01, 0x07 };
	static const unsigned char full9[] = {
		0x30, 0x08, 0x80, 0x01, 0x09, 0xa1, 0x03, 0x02, 0x01, 0x09 };
	static const unsigned char c[] = { 0x30, 0x03, 0x82, 0x01, 0x0a };

	check(1, &asn_DEF_W, empty, sizeof(empty), full7, sizeof(full7));
	check(2, &asn_DEF_V, empty, sizeof(empty), full9, sizeof(full9));
	/* the PER offset depends on the lower bound, (7..100) */
	check(1, &asn_DEF_W, c, sizeof(c), 0, 0);
	/* row 753: V's lower bound is the user's actual, 9 */
	check(2, &asn_DEF_V, c, sizeof(c), 0, 0);
	return 0;
}
