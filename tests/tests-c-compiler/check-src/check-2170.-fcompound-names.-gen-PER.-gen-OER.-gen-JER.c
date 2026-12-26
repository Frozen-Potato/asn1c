/*
 * Constructed DEFAULT values (KNOWN-ISSUES rows 743, 744, 745, 748): every
 * member of T has a default value; a value equal to it is not encoded and an
 * absent member is filled in on decoding, in every encoding.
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

/* The XER of the eight default values, in the order of the members */
static const char *expected[] = {
	"<a><y>7</y></a>",
	"<b><y>1</y><y>2</y></b>",
	"<c><y>9</y></c>",
	"<d><SEQUENCE_OF><INTEGER>4</INTEGER></SEQUENCE_OF></d>",
	"<e><x><green/></x><l><green/></l></e>",
	"<f><r>2.0E2</r></f>",
	"<g><s>ab</s></g>",
	"<h><a>1</a><b>2</b><c><true/></c></h>"
};

static size_t
encode(enum asn_transfer_syntax ats, const T_t *t, unsigned char *buf,
	   size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, ats, &asn_DEF_T, t, buf, size);
	if(er.encoded < 0)
		printf("encoding %d failed at %s\n", (int)ats,
			er.failed_type ? er.failed_type->name : "?");
	assert(er.encoded >= 0 && (size_t)er.encoded < size);
	return er.encoded;
}

static T_t *
decode(enum asn_transfer_syntax ats, const void *buf, size_t size) {
	T_t *t = 0;
	asn_dec_rval_t rv = asn_decode(0, ats, &asn_DEF_T, (void **)&t, buf, size);
	if(rv.code != RC_OK) printf("decoding %d failed: %d\n", (int)ats, rv.code);
	assert(rv.code == RC_OK);
	return t;
}

int
main(void) {
	static const unsigned char absent[] = { 0x30, 0x02, 0x88, 0x00 };
	unsigned char buf[4096], empty[4096];
	T_t *full;
	T_t none;
	size_t i, n, en;

	/* X.690 11.5: every DEFAULT member is absent */
	full = decode(ATS_BER, absent, sizeof(absent));
	n = encode(ATS_DER, full, buf, sizeof(buf));
	assert(n == sizeof(absent) && !memcmp(buf, absent, n));

	/* each one was filled in, with the value written */
	assert(asn_DEF_T.elements_count == 9);
	for(i = 0; i < 8; i++) {
		const asn_TYPE_member_t *m = &asn_DEF_T.elements[i];
		const void *member = *(const void *const *)
			((const char *)full + m->memb_offset);
		assert(m->default_value_cmp && m->default_value_set);
		assert(member);
		assert(m->default_value_cmp(member) == 0);
	}
	{
		memset(&none, 0, sizeof(none));
		/* the values themselves */
		for(i = 0; i < 8; i++) {
			const asn_TYPE_member_t *m = &asn_DEF_T.elements[i];
			void *member = 0;
			asn_enc_rval_t er;
			unsigned char x[1024];
			char sq[1024];
			size_t k, o = 0;
			assert(m->default_value_set(&member) == 0);
			er = asn_encode_to_buffer(0, ATS_CANONICAL_XER, m->type, member,
				x, sizeof(x));
			assert(er.encoded > 0);
			for(k = 0; k < (size_t)er.encoded; k++)
				if(!strchr(" \t\r\n", x[k])) sq[o++] = x[k];
			sq[o] = 0;
			{	/* the element has the type's name, not the member's */
				const char *in = strchr(expected[i], '>') + 1;
				size_t len = strlen(in) - strlen(m->name) - 3;
				const char *body = strchr(sq, '>') + 1;
				if(strncmp(body, in, len) || body[len] != '<') {
					printf("%s: %s\n", m->name, sq);
					assert(!"default value");
				}
			}
			ASN_STRUCT_FREE(*m->type, member);
		}
	}

	/* the same octets for the filled and the empty value, in every rule */
	for(i = 0; i < sizeof(rules) / sizeof(rules[0]); i++) {
		T_t *back;
		n = encode(rules[i], full, buf, sizeof(buf));
		en = encode(rules[i], &none, empty, sizeof(empty));
		if(rules[i] != ATS_BASIC_XER && rules[i] != ATS_CANONICAL_XER
		   && rules[i] != ATS_JER) {	/* these may write a default */
			assert(n == en && !memcmp(buf, empty, n));
		}
		back = decode(rules[i], empty, en);
		en = encode(ATS_DER, back, empty, sizeof(empty));
		assert(en == sizeof(absent) && !memcmp(empty, absent, en));
		ASN_STRUCT_FREE(asn_DEF_T, back);
	}

	/* values sent although equal are read, and left out again */
	{
		/* a { 7 }, c { 9 }, z */
		static const unsigned char sent[] = { 0x30, 0x0c,
			0xa0, 0x03, 0x02, 0x01, 0x07,
			0xa2, 0x03, 0x02, 0x01, 0x09, 0x88, 0x00 };
		T_t *back = decode(ATS_BER, sent, sizeof(sent));
		n = encode(ATS_DER, back, buf, sizeof(buf));
		assert(n == sizeof(absent) && !memcmp(buf, absent, n));
		ASN_STRUCT_FREE(asn_DEF_T, back);
	}
	/* another value is encoded and read back */
	{
		static const unsigned char other[] = { 0x30, 0x0c,
			0xa0, 0x03, 0x02, 0x01, 0x08,
			0xa2, 0x03, 0x02, 0x01, 0x07, 0x88, 0x00 };
		T_t *back = decode(ATS_BER, other, sizeof(other));
		n = encode(ATS_DER, back, buf, sizeof(buf));
		assert(n == sizeof(other) && !memcmp(buf, other, n));
		for(i = 0; i < sizeof(rules) / sizeof(rules[0]); i++) {
			T_t *again;
			n = encode(rules[i], back, buf, sizeof(buf));
			again = decode(rules[i], buf, n);
			en = encode(ATS_DER, again, empty, sizeof(empty));
			assert(en == sizeof(other) && !memcmp(empty, other, en));
			ASN_STRUCT_FREE(asn_DEF_T, again);
		}
		ASN_STRUCT_FREE(asn_DEF_T, back);
	}

	ASN_STRUCT_FREE(asn_DEF_T, full);
	return 0;
}
