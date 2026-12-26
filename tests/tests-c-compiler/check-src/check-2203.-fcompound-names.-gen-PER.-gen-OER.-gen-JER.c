/*
 * Imported CharacterStringList names, external ParameterizedValue references
 * and named bits in braces in DEFAULT values.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <PDU.h>
#include <T.h>

/* the encoding of sptr in the syntax is exactly these octets */
static void
same(int line, enum asn_transfer_syntax syntax,
	const asn_TYPE_descriptor_t *td, const void *sptr,
	const void *want, size_t size) {
	char got[128];
	asn_enc_rval_t er = asn_encode_to_buffer(0, syntax, td, sptr,
		got, sizeof(got));

	if(er.encoded != (ssize_t)size || memcmp(got, want, size)) {
		printf("line %d: the encoding differs\n", line);
		assert(0);
	}
}

int
main(void) {
	static const unsigned char absent[] = { 0x30, 0x02, 0x86, 0x00 };
	/* object 1: m is { 7 } of the value's module */
	static const unsigned char seven[] = { 0x30, 0x0c, 0x80, 0x01, 0x01,
		0xa1, 0x07, 0x30, 0x05, 0xa0, 0x03, 0x02, 0x01, 0x07 };
	static const unsigned char left_out[] = { 0x30, 0x07, 0x80, 0x01, 0x01,
		0xa1, 0x02, 0x30, 0x00 };
	unsigned char out[128];
	asn_dec_rval_t rv;
	asn_enc_rval_t er;
	T_t *t = 0;
	PDU_t *p = 0;

	rv = asn_decode(0, ATS_BER, &asn_DEF_T, (void **)&t, absent,
		sizeof(absent));
	assert(rv.code == RC_OK);
	assert(t->a && t->a->list.count == 1 && t->a->list.array[0]->size == 3
		&& !memcmp(t->a->list.array[0]->buf, "av7", 3));
	assert(t->b && t->b->list.count == 1 && *t->b->list.array[0] == 9);
	assert(t->c && t->c->list.count == 1
		&& t->c->list.array[0]->buf[0] == 0x40);
	assert(t->d && t->d->list.count == 2 && t->d->list.array[0]->size == 0
		&& t->d->list.array[1]->size == 2
		&& t->d->list.array[1]->buf[0] == 0x80
		&& t->d->list.array[1]->buf[1] == 0x40);
	assert(t->e && t->e->list.count == 1 && t->e->list.array[0]->size == 1
		&& t->e->list.array[0]->buf[0] == 'A');
	assert(t->f && t->f->list.count == 1 && t->f->list.array[0]->size == 2
		&& !memcmp(t->f->list.array[0]->buf, "\xd8\x81", 2));
	er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_T, t, out, sizeof(out));
	assert(er.encoded == sizeof(absent)
		&& !memcmp(out, absent, sizeof(absent)));
	same(__LINE__, ATS_UNALIGNED_BASIC_PER, &asn_DEF_T, t, "\x00", 1);
	same(__LINE__, ATS_CANONICAL_OER, &asn_DEF_T, t, "\x00", 1);
	same(__LINE__, ATS_JER_MINIFIED, &asn_DEF_T, t, "{\"z\":null}", 10);
	ASN_STRUCT_FREE(asn_DEF_T, t);

	rv = asn_decode(0, ATS_BER, &asn_DEF_PDU, (void **)&p, seven,
		sizeof(seven));
	assert(rv.code == RC_OK);
	er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_PDU, p, out, sizeof(out));
	assert(er.encoded == sizeof(left_out)
		&& !memcmp(out, left_out, sizeof(left_out)));
	same(__LINE__, ATS_UNALIGNED_BASIC_PER, &asn_DEF_PDU, p,
		"\x01\x01\x01\x00", 4);
	same(__LINE__, ATS_CANONICAL_OER, &asn_DEF_PDU, p, "\x01\x01\x01\x00", 4);
	same(__LINE__, ATS_JER_MINIFIED, &asn_DEF_PDU, p, "{\"id\":1,\"v\":{}}", 15);
	ASN_STRUCT_FREE(asn_DEF_PDU, p);
	printf("OK\n");
	return 0;
}
