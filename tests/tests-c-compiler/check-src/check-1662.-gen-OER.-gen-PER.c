/*
 * A constructed type that holds a type with no OER decoder or encoder (ANY)
 * is refused in OER, not a crash (KNOWN-ISSUES row 597). BER, DER still work.
 * See 1662-any-oer-refused-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <assert.h>

#include <asn_application.h>
#include <Seq.h>
#include <Ext.h>
#include <Set.h>
#include <Choice.h>
#include <Later.h>
#include <List.h>
#include <Bag.h>

static const struct row {
	asn_TYPE_descriptor_t *td;
	const char *der;	/* a value with an ANY in it */
	size_t der_size;
	const char *oer;	/* input that reaches the ANY */
	size_t oer_size;
} rows[] = {
#define	D(s)	s, sizeof(s) - 1
	{ &asn_DEF_Seq, D("\x30\x08\x02\x01\x05\xa1\x03\x02\x01\x05"),
		D("\x01\x05\x02\x05\x00") },
	{ &asn_DEF_Ext, D("\x30\x08\x02\x01\x05\xa1\x03\x02\x01\x05"),
		D("\x80\x01\x05\x02\x07\x80\x02\x05\x00") },
	{ &asn_DEF_Set, D("\x31\x0a\xa0\x03\x02\x01\x05\xa1\x03\x02\x01\x05"),
		D("\x02\x05\x00\x01\x05") },
	{ &asn_DEF_Choice, D("\xa0\x03\x02\x01\x05"), D("\x80\x02\x05\x00") },
	{ &asn_DEF_Later, D("\xa0\x03\x02\x01\x05"), D("\x80\x03\x02\x05\x00") },
	{ &asn_DEF_List, D("\x30\x03\x02\x01\x05"),
		D("\x01\x01\x02\x05\x00") },
	{ &asn_DEF_Bag, D("\x31\x03\x02\x01\x05"), D("\x01\x01\x02\x05\x00") },
};

int
main(void) {
	size_t i;

	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		unsigned char out[64];
		void *s = 0;
		asn_dec_rval_t rv;
		asn_enc_rval_t er;

		printf("%s\n", rows[i].td->name);
		fflush(stdout);

		rv = asn_decode(0, ATS_CANONICAL_OER, rows[i].td, &s,
			rows[i].oer, rows[i].oer_size);
		assert(rv.code == RC_FAIL);
		ASN_STRUCT_FREE(*rows[i].td, s);

		s = 0;
		rv = asn_decode(0, ATS_DER, rows[i].td, &s,
			rows[i].der, rows[i].der_size);
		assert(rv.code == RC_OK);
		er = asn_encode_to_buffer(0, ATS_DER, rows[i].td, s,
			out, sizeof(out));
		assert(er.encoded == (ssize_t)rows[i].der_size);
		er = asn_encode_to_buffer(0, ATS_CANONICAL_OER, rows[i].td, s,
			out, sizeof(out));
		assert(er.encoded == -1);
		ASN_STRUCT_FREE(*rows[i].td, s);
	}

	return 0;
}
