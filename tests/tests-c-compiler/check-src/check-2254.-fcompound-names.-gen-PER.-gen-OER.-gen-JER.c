/*
 * A DEFAULT with a value of an open type under a table constraint: an equal
 * value is encoded as an absent one (left out, X.690 11.5, X.691 19.5, X.696
 * 31.9; in XER the DEFAULT is written for both, X.693 9.5), an absent member
 * is filled in, and a value which differs in the open type or in the id alone
 * is encoded.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <T1.h>
#include <T2.h>
#include <T3.h>
#include <T4.h>
#include <T5.h>
#include <T6.h>
#include <T7.h>
#include <T8.h>
#include <T9.h>
#include <T10.h>

static const enum asn_transfer_syntax syntaxes[] = {
	ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
	ATS_BASIC_XER, ATS_JER
};
#define N_SYNTAXES (sizeof(syntaxes) / sizeof(syntaxes[0]))

static size_t
encode(const asn_TYPE_descriptor_t *td, const void *st,
	   enum asn_transfer_syntax syntax, uint8_t *buf, size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, syntax, td, st, buf, size);
	assert(er.encoded >= 0 && (size_t)er.encoded <= size);
	return er.encoded;
}

static void *
decode(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
	   const uint8_t *buf, size_t size) {
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, syntax, td, &st, buf, size);
	assert(rv.code == RC_OK);
	return st;
}

/*
 * The value of `text` (XER) is the DEFAULT of the member s of `td` when
 * `is_default`: then it is encoded as the value without s is, and is what an
 * absent s decodes to. Else it is encoded and comes back as it was.
 */
static void
check(const asn_TYPE_descriptor_t *td, const char *text, int is_default) {
	const asn_TYPE_member_t *m = &td->elements[0];
	void *empty = CALLOC(1, ((const asn_SEQUENCE_specifics_t *)
							 td->specifics)->struct_size);
	void *st = decode(td, ATS_BASIC_XER, (const uint8_t *)text, strlen(text));
	size_t i;

	assert(empty);
	assert(m->default_value_cmp);
	assert(asn_check_constraints(td, st, 0, 0) == 0);
	for(i = 0; i < N_SYNTAXES; i++) {
		uint8_t none[512], one[512], again[512];
		size_t nn = encode(td, empty, syntaxes[i], none, sizeof(none));
		size_t n = encode(td, st, syntaxes[i], one, sizeof(one));
		void *back = decode(td, syntaxes[i], one, n);
		void *filled = decode(td, syntaxes[i], none, nn);
		size_t k;

		assert((n == nn && !memcmp(one, none, n)) == !!is_default);
		assert(!td->op->compare_struct(td, st, back));
		assert(!td->op->compare_struct(td, st, filled) == !!is_default);
		k = encode(td, back, syntaxes[i], again, sizeof(again));
		assert(k == n && !memcmp(again, one, n));
		ASN_STRUCT_FREE(*td, back);
		ASN_STRUCT_FREE(*td, filled);
	}
	ASN_STRUCT_FREE(*td, st);
	ASN_STRUCT_FREE(*td, empty);
}

/*
 * T1 ::= SEQUENCE { s I DEFAULT { id 1, v INTEGER : 5 } }: the octets by hand,
 * without s and with s as an older sender has it.
 */
static const struct {
	enum asn_transfer_syntax syntax;
	uint8_t none[2];
	size_t nn;
	uint8_t full[12];
	size_t nf;
} old[] = {
	{ ATS_DER, { 0x30, 0x00 }, 2,
	  { 0x30, 0x0a, 0xa0, 0x08, 0x80, 0x01, 0x01, 0xa1, 0x03, 0x02, 0x01,
		0x05 }, 12 },
	{ ATS_UNALIGNED_BASIC_PER, { 0x00 }, 1,
	  { 0x80, 0x80, 0x81, 0x00, 0x82, 0x80 }, 6 },
	{ ATS_ALIGNED_BASIC_PER, { 0x00 }, 1,
	  { 0x80, 0x01, 0x01, 0x02, 0x01, 0x05 }, 6 },
	{ ATS_BASIC_OER, { 0x00 }, 1,
	  { 0x80, 0x01, 0x01, 0x02, 0x01, 0x05 }, 6 },
};

int
main(void) {
	static const char text[] =
		"<T1><s><id>1</id><v><INTEGER>5</INTEGER></v></s></T1>";
	T1_t *want = decode(&asn_DEF_T1, ATS_BASIC_XER, (const uint8_t *)text,
						sizeof(text) - 1);
	size_t i;

	for(i = 0; i < sizeof(old) / sizeof(old[0]); i++) {
		T1_t *a = decode(&asn_DEF_T1, old[i].syntax, old[i].none, old[i].nn);
		T1_t *b = decode(&asn_DEF_T1, old[i].syntax, old[i].full, old[i].nf);
		uint8_t buf[64];
		/* what the octets have, and what the DEFAULT says */
		assert(a->s);
		assert(!asn_DEF_T1.op->compare_struct(&asn_DEF_T1, a, want));
		assert(!asn_DEF_T1.op->compare_struct(&asn_DEF_T1, a, b));
		assert(encode(&asn_DEF_T1, b, old[i].syntax, buf, sizeof(buf))
			   == old[i].nn);
		assert(!memcmp(buf, old[i].none, old[i].nn));
		ASN_STRUCT_FREE(asn_DEF_T1, a);
		ASN_STRUCT_FREE(asn_DEF_T1, b);
	}

	/* XER and JER: s written out by the sender, or left out */
	{
		static const struct {
			enum asn_transfer_syntax syntax;
			const char *text;
		} t[] = {
			{ ATS_BASIC_XER, "<T1></T1>" },
			{ ATS_CANONICAL_XER, "<T1/>" },
			{ ATS_JER, "{}" },
			{ ATS_JER, "{\"s\":{\"id\":1,\"v\":5}}" },
		};
		for(i = 0; i < sizeof(t) / sizeof(t[0]); i++) {
			T1_t *a = decode(&asn_DEF_T1, t[i].syntax,
							 (const uint8_t *)t[i].text, strlen(t[i].text));
			assert(a->s);
			assert(!asn_DEF_T1.op->compare_struct(&asn_DEF_T1, a, want));
			ASN_STRUCT_FREE(asn_DEF_T1, a);
		}
	}
	ASN_STRUCT_FREE(asn_DEF_T1, want);

#define V(t, id, v) "<" t "><s><id>" id "</id><v>" v "</v></s></" t ">"
	check(&asn_DEF_T1, V("T1", "1", "<INTEGER>5</INTEGER>"), 1);
	check(&asn_DEF_T1, V("T1", "1", "<INTEGER>6</INTEGER>"), 0);
	check(&asn_DEF_T1, V("T1", "5", "<INTEGER>5</INTEGER>"), 0);
	check(&asn_DEF_T2, V("T2", "3", "<MyT><a>5</a></MyT>"), 1);
	check(&asn_DEF_T2, V("T2", "3", "<MyT><a>5</a><b><true/></b></MyT>"), 0);
	check(&asn_DEF_T3, V("T3", "2", "<BOOLEAN><true/></BOOLEAN>"), 1);
	check(&asn_DEF_T3, V("T3", "2", "<BOOLEAN><false/></BOOLEAN>"), 0);
	check(&asn_DEF_T4, V("T4", "1", "<INTEGER>7</INTEGER>"), 1);
	check(&asn_DEF_T4, V("T4", "5", "<INTEGER>7</INTEGER>"), 0);
	check(&asn_DEF_T5, V("T5", "1.2.3", "<OCTET_STRING>AB</OCTET_STRING>"), 1);
	check(&asn_DEF_T5, V("T5", "1.2.3", "<OCTET_STRING>AC</OCTET_STRING>"), 0);
	check(&asn_DEF_T6, V("T6", "5", "<INTEGER>9</INTEGER>"), 1);
	check(&asn_DEF_T6, V("T6", "1", "<INTEGER>9</INTEGER>"), 0);
	check(&asn_DEF_T7, V("T7", "4", "<OCTET_STRING>01 02</OCTET_STRING>"), 1);
	check(&asn_DEF_T7, V("T7", "4", "<OCTET_STRING>01</OCTET_STRING>"), 0);
	check(&asn_DEF_T8, V("T8", "6", "<NULL></NULL>"), 1);
	check(&asn_DEF_T9, V("T9", "7", "<INTEGER>5</INTEGER>"), 1);
	check(&asn_DEF_T9, V("T9", "7", "<INTEGER>4</INTEGER>"), 0);
	check(&asn_DEF_T10, V("T10", "1.2.4", "<UTF8String>a:b{</UTF8String>"), 1);
	check(&asn_DEF_T10, V("T10", "1.2.4", "<UTF8String>a:b</UTF8String>"), 0);
	return 0;
}
