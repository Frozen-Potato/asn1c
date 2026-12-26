/*
 * BMPString and UniversalString values of constructed DEFAULTs: UCS-2 and
 * UCS-4, big-endian.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <T.h>

#define	IS(s, octets) \
	assert((s)->size == sizeof(octets) - 1 \
		&& !memcmp((s)->buf, octets, sizeof(octets) - 1))

/* the encoding of t in the syntax is exactly these octets */
static void
same(int line, enum asn_transfer_syntax syntax, const T_t *t,
	const void *want, size_t size) {
	char got[128];
	asn_enc_rval_t er = asn_encode_to_buffer(0, syntax, &asn_DEF_T, t,
		got, sizeof(got));

	if(er.encoded != (ssize_t)size || memcmp(got, want, size)) {
		printf("line %d: the encoding differs\n", line);
		assert(0);
	}
}

int
main(void) {
	static const unsigned char absent[] = { 0x30, 0x00 };
	/* g given as { alpha }, which is its default: left out */
	static const unsigned char given[] = { 0x30, 0x06, 0xa4, 0x04,
		0x1e, 0x02, 0x03, 0x91 };
	/* g is { "x" } */
	static const unsigned char other[] = { 0x30, 0x06, 0xa4, 0x04,
		0x1e, 0x02, 0x00, 0x78 };
	asn_dec_rval_t rv;
	T_t *t = 0;

	rv = asn_decode(0, ATS_BER, &asn_DEF_T, (void **)&t, absent,
		sizeof(absent));
	assert(rv.code == RC_OK);
	assert(t->a && t->a->list.count == 4);
	IS(t->a->list.array[0], "\0a\0<\0\xe9");
	IS(t->a->list.array[1], "\0b\x03\x91");
	IS(t->a->list.array[2], "\x06\x01");
	IS(t->a->list.array[3], "\0x\0y");
	assert(t->b && t->b->list.count == 2);
	IS(t->b->list.array[0], "\0\0\0a");
	IS(t->b->list.array[1], "\0\x01\0\x01");
	assert(t->c && t->c->list.count == 1);
	IS(t->c->list.array[0], "\0\xe9\0\xe9");
	assert(t->d);
	IS(&t->d->e, "\x03\x91");
	IS(&t->d->f, "\0\0\0z");
	assert(t->g && t->g->list.count == 1);
	IS(t->g->list.array[0], "\x03\x91");
	same(__LINE__, ATS_DER, t, absent, sizeof(absent));
	same(__LINE__, ATS_UNALIGNED_BASIC_PER, t, "\x00", 1);
	same(__LINE__, ATS_CANONICAL_OER, t, "\x00", 1);
	same(__LINE__, ATS_JER_MINIFIED, t, "{}", 2);
	ASN_STRUCT_FREE(asn_DEF_T, t);

	t = 0;
	rv = asn_decode(0, ATS_BER, &asn_DEF_T, (void **)&t, given,
		sizeof(given));
	assert(rv.code == RC_OK);
	same(__LINE__, ATS_DER, t, absent, sizeof(absent));
	ASN_STRUCT_FREE(asn_DEF_T, t);

	t = 0;
	rv = asn_decode(0, ATS_BER, &asn_DEF_T, (void **)&t, other,
		sizeof(other));
	assert(rv.code == RC_OK);
	same(__LINE__, ATS_DER, t, other, sizeof(other));
	ASN_STRUCT_FREE(asn_DEF_T, t);
	printf("OK\n");
	return 0;
}
