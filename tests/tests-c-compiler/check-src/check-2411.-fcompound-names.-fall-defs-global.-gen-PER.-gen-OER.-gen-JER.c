/*
 * The program of 2411-open-value-inline-types-OK.asn1 links; a component with
 * "{@id}" still decodes the type of every object, beside one which keeps its
 * value as received.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <A.h>
#include <B.h>
#include <C.h>
#include <T.h>
#include <M1.h>
#include <M2.h>
#include <M3.h>
#include <M4.h>

/* A value of the type of object `id`, as BER */
static const struct {
	uint8_t tlv[5];
	size_t len;
} values[] = {
	{ { 0x30, 0x03, 0x80, 0x01, 0x05 }, 5 },
	{ { 0x31, 0x03, 0x01, 0x01, 0xff }, 5 },
	{ { 0x80, 0x01, 0x05 }, 3 },
	{ { 0x0a, 0x01, 0x01 }, 3 },
	{ { 0x30, 0x03, 0x02, 0x01, 0x05 }, 5 },
	{ { 0x02, 0x01, 0x05 }, 3 },
	{ { 0x30, 0x03, 0x80, 0x01, 0xff }, 5 },
	{ { 0x30, 0x03, 0x80, 0x01, 0x05 }, 5 },	/* the type of 1 */
};

static size_t
tlv(uint8_t *out, uint8_t tag, const uint8_t *content, size_t len) {
	out[0] = tag;
	out[1] = len;
	memcpy(out + 2, content, len);
	return len + 2;
}

/*
 * Decode `in` as td, check the alternative which `present` points at, and
 * write the same octets again in DER; and the value goes through UPER.
 */
static void
round_trip(const asn_TYPE_descriptor_t *td, const uint8_t *in, size_t size,
           size_t present_offset, int sequence_of, int id) {
	uint8_t out[128], per[128];
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, ATS_BER, td, &st, in, size);
	asn_enc_rval_t er;
	const char *p;

	fprintf(stderr, "%s id %d\n", td->name, id);
	assert(rv.code == RC_OK && rv.consumed == size);
	p = (const char *)st + present_offset;
	if(sequence_of)	/* `present` is the first member of an element */
		p = (const char *)((const A_SEQUENCE_OF(void) *)p)->array[0];
	assert(*(const int *)p == (id == 8 ? 1 : id));
	er = asn_encode_to_buffer(0, ATS_DER, td, st, out, sizeof(out));
	assert(er.encoded == (ssize_t)size && !memcmp(out, in, size));
	/* w holds BER: it is not written in UPER */
	er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, td, st, per,
	                          sizeof(per));
	assert(er.encoded < 0);
	ASN_STRUCT_FREE(*td, st);
}

static void
check_selection(void) {
	static const uint8_t raw[] = { 0x01, 0x01, 0xff };
	int id;

	for(id = 1; id <= 8; id++) {
		uint8_t id_octet = id, body[64], in[80], inner[32];
		size_t n, m, v = values[id - 1].len;
		const uint8_t *value = values[id - 1].tlv;

		n = tlv(body, 0x80, &id_octet, 1);
		n += tlv(body + n, 0xa1, value, v);
		n += tlv(body + n, 0xa2, raw, sizeof(raw));
		m = tlv(in, 0x30, body, n);
		round_trip(&asn_DEF_M1, in, m, offsetof(M1_t, v.present), 0, id);

		n = tlv(body, 0x80, &id_octet, 1);
		n += tlv(body + n, 0xa1, raw, sizeof(raw));
		n += tlv(body + n, 0xa2, value, v);
		m = tlv(in, 0x30, body, n);
		round_trip(&asn_DEF_M2, in, m, offsetof(M2_t, v.present), 0, id);

		/* a list: its [1] and [2] take the place of SEQUENCE OF */
		n = tlv(body, 0x80, &id_octet, 1);
		n += tlv(body + n, 0xa1, value, v);
		n += tlv(body + n, 0xa2, raw, sizeof(raw));
		m = tlv(in, 0x30, body, n);
		round_trip(&asn_DEF_M3, in, m, offsetof(M3_t, v), 1, id);

		n = tlv(inner, 0x80, &id_octet, 1);
		n += tlv(inner + n, 0xa1, value, v);
		m = tlv(body, 0xa0, inner, n);
		m += tlv(body + m, 0xa1, raw, sizeof(raw));
		m = tlv(in, 0x30, body, m);
		round_trip(&asn_DEF_M4, in, m, offsetof(M4_t, a.v.present), 0, id);
	}
}

int
main(void) {
	static uint8_t five[] = { 0x02, 0x01, 0x05 };
	C_t c;

	memset(&c, 0, sizeof(c));
	c.v.codec = OPEN_TYPE_RAW_BER;
	c.v.raw.buf = five;
	c.v.raw.size = sizeof(five);
	c.id = 6;
	assert(asn_check_constraints(&asn_DEF_C, &c, 0, 0) == 0);
	c.id = 9;	/* the set is extensible */
	assert(asn_check_constraints(&asn_DEF_C, &c, 0, 0) == 0);
	assert(asn_DEF_A.elements_count == 1);
	assert(asn_DEF_B.elements_count == 1);
	assert(asn_DEF_T.elements_count == 2);

	check_selection();

	return 0;
}
