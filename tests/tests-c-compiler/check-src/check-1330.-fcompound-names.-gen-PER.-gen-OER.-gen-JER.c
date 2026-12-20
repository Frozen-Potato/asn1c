#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <asn_random_fill.h>
#include <OCTET_STRING.h>
#include <TD.h>
#include <TDa.h>
#include <TTo.h>
#include <TDt.h>
#include <XD.h>
#include <XDa.h>
#include <XTo.h>
#include <XDt.h>
#include <TNot.h>
#include <TRoot.h>
#include <TWeeks.h>
#include <TSome.h>
#include <TIn.h>
#include <TOther.h>
#include <TT.h>
#include <NotD.h>
#include <NotDa.h>
#include <Either.h>
#include <XEither.h>
#include <Both.h>
#include <Less.h>
#include <Days.h>
#include <Range.h>
#include <Ext.h>
#include <XExt.h>
#include <Member.h>

/*
 * DATE, TIME-OF-DAY, DATE-TIME and DURATION as a contained subtype of TIME:
 * the same values and the same encodings as with their SETTINGS written out
 * (KNOWN-ISSUES row 526).
 */

static const enum asn_transfer_syntax codecs[] = {
	ATS_DER, ATS_CANONICAL_XER, ATS_JER,
	ATS_BASIC_OER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER
};
#define	CODECS	(sizeof(codecs) / sizeof(codecs[0]))

static const char *const texts[] = {
	"P1D", "P2D", "P2W", "P2Y3M", "PT0.5S", "2020-01-01", "2020-001", "2020",
	"12:34:56", "12:34", "12:34:56Z", "2020-01-01T12:34:56",
	"2020-01-01T12:34:56Z", "R5/P1D", "2020-01-01/P1D"
};
#define	TEXTS	(sizeof(texts) / sizeof(texts[0]))

static int
valid(const asn_TYPE_descriptor_t *td, const char *text) {
	OCTET_STRING_t *st = OCTET_STRING_new_fromBuf(td, text, -1);
	int ret;
	assert(st);
	ret = asn_check_constraints(td, st, NULL, NULL);
	ASN_STRUCT_FREE(*td, st);
	return ret == 0;
}

/* Exactly the texts whose letter in "want" is y are values of the type */
static void
values(const asn_TYPE_descriptor_t *td, const char *want) {
	size_t i;
	assert(strlen(want) == TEXTS);
	for(i = 0; i < TEXTS; i++) {
		if(valid(td, texts[i]) != (want[i] == 'y')) {
			fprintf(stderr, "%s: %s\n", td->name, texts[i]);
			abort();
		}
	}
}

static asn_encode_to_new_buffer_result_t
encoding(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax codec,
	 const char *text) {
	OCTET_STRING_t *st = OCTET_STRING_new_fromBuf(td, text, -1);
	OCTET_STRING_t *dec = NULL;
	asn_encode_to_new_buffer_result_t er;
	asn_dec_rval_t dr;

	assert(st);
	er = asn_encode_to_new_buffer(NULL, codec, td, st);
	assert(er.result.encoded >= 0 && er.buffer);
	dr = asn_decode(NULL, codec, td, (void **)&dec, er.buffer,
			(size_t)er.result.encoded);
	assert(dr.code == RC_OK);
	assert(td->op->compare_struct(td, st, dec) == 0);
	ASN_STRUCT_FREE(*td, dec);
	ASN_STRUCT_FREE(*td, st);
	return er;
}

/* The encodings of the two types are equal (the XER names them) */
static void
same(const asn_TYPE_descriptor_t *a, const asn_TYPE_descriptor_t *b,
     const char *text) {
	size_t i;
	for(i = 0; i < CODECS; i++) {
		asn_encode_to_new_buffer_result_t ea = encoding(a, codecs[i], text);
		asn_encode_to_new_buffer_result_t eb = encoding(b, codecs[i], text);
		if(codecs[i] != ATS_CANONICAL_XER) {
			assert(ea.result.encoded == eb.result.encoded);
			assert(!memcmp(ea.buffer, eb.buffer,
				       (size_t)ea.result.encoded));
		}
		free(ea.buffer);
		free(eb.buffer);
	}
}

static void
bytes(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax codec,
      const char *text, const char *want, size_t size) {
	asn_encode_to_new_buffer_result_t er = encoding(td, codec, text);
	assert(er.result.encoded == (ssize_t)size);
	assert(!memcmp(er.buffer, want, size));
	free(er.buffer);
}
#define	BYTES(T, codec, text, lit)	\
	bytes(&asn_DEF_##T, codec, text, lit, sizeof(lit) - 1)

/* Random values are values of the type */
static void
fills(const asn_TYPE_descriptor_t *td) {
	int n;
	for(n = 0; n < 300; n++) {
		void *st = NULL;
		assert(asn_random_fill(td, &st, 64) == 0 && st);
		assert(asn_check_constraints(td, st, NULL, NULL) == 0);
		ASN_STRUCT_FREE(*td, st);
	}
}

int
main(void) {
	static const asn_TYPE_descriptor_t *const all[] = {
		&asn_DEF_TD, &asn_DEF_TDa, &asn_DEF_TTo, &asn_DEF_TDt,
		&asn_DEF_TNot, &asn_DEF_TRoot, &asn_DEF_TWeeks, &asn_DEF_TSome,
		&asn_DEF_TIn, &asn_DEF_TOther, &asn_DEF_TT, &asn_DEF_NotD,
		&asn_DEF_NotDa, &asn_DEF_Either, &asn_DEF_Both, &asn_DEF_Less,
		&asn_DEF_Days, &asn_DEF_Range, &asn_DEF_Ext, &asn_DEF_Member
	};
	size_t i;

	/*                     P1D, P2D, P2W, P2Y3M, PT0.5S
	 *                     |    2020-01-01, 2020-001, 2020
	 *                     |    |  12:34:56, 12:34, 12:34:56Z
	 *                     |    |  |  date-times, with Z
	 *                     |    |  |  | R5/P1D, 2020-01-01/P1D */
	values(&asn_DEF_TD,     "yyyyynnnnnnnnnn");
	values(&asn_DEF_XD,     "yyyyynnnnnnnnnn");
	values(&asn_DEF_TIn,    "yyyyynnnnnnnnnn");
	values(&asn_DEF_TT,     "yyyyynnnnnnnnnn");
	values(&asn_DEF_Both,   "yyyyynnnnnnnnnn");
	values(&asn_DEF_TNot,   "nyyyynnnnnnnnnn");
	values(&asn_DEF_Less,   "nyyyynnnnnnnnnn");
	values(&asn_DEF_TRoot,  "ynnnnnnnnnnnnnn");
	values(&asn_DEF_TSome,  "yynnnnnnnnnnnnn");
	values(&asn_DEF_TWeeks, "nnynnnnnnnnnnnn");
	values(&asn_DEF_Days,   "yynnnnnnnnnnnnn");
	values(&asn_DEF_Range,  "yynnnnnnnnnnnnn");
	values(&asn_DEF_TDa,    "nnnnnynnnnnnnnn");
	values(&asn_DEF_TOther, "nnnnnynnnnnnnnn");
	values(&asn_DEF_TTo,    "nnnnnnnnynnnnnn");
	values(&asn_DEF_TDt,    "nnnnnnnnnnnynnn");
	values(&asn_DEF_Either, "yyyyyynnnnnnnnn");
	values(&asn_DEF_NotD,   "nnnnnyyyyyyyyyy");
	values(&asn_DEF_NotDa,  "yyyyynyyyyyyyyy");
	values(&asn_DEF_Ext,    "yyyyyyyyyyyyyyy");	/* a later version */

	same(&asn_DEF_TD, &asn_DEF_XD, "P2Y3M");
	same(&asn_DEF_TD, &asn_DEF_XD, "PT0.5S");
	same(&asn_DEF_TDa, &asn_DEF_XDa, "2020-01-01");
	same(&asn_DEF_TTo, &asn_DEF_XTo, "12:34:56");
	same(&asn_DEF_TDt, &asn_DEF_XDt, "2020-01-01T12:34:56");
	same(&asn_DEF_TIn, &asn_DEF_XD, "P2W");
	same(&asn_DEF_TNot, &asn_DEF_XD, "P2W");
	same(&asn_DEF_TRoot, &asn_DEF_XD, "P1D");
	same(&asn_DEF_TWeeks, &asn_DEF_XD, "P2W");
	same(&asn_DEF_TOther, &asn_DEF_XDa, "2020-01-01");
	same(&asn_DEF_Either, &asn_DEF_XEither, "P1D");
	same(&asn_DEF_Either, &asn_DEF_XEither, "2020-01-01");
	same(&asn_DEF_Ext, &asn_DEF_XExt, "P1D");	/* not PER-visible */

	BYTES(TD, ATS_UNALIGNED_BASIC_PER, "P1D", "\x10\x04");
	BYTES(TD, ATS_ALIGNED_BASIC_PER, "P1D", "\x10\x04");
	BYTES(TD, ATS_BASIC_OER, "P1D", "\x10\x01\x01");
	BYTES(TD, ATS_DER, "P1D", "\x0e\x03P1D");
	BYTES(TDa, ATS_UNALIGNED_BASIC_PER, "2020-01-01", "\x3c\x00");
	BYTES(TDa, ATS_ALIGNED_BASIC_PER, "2020-01-01", "\x3c\x00");
	BYTES(TDa, ATS_BASIC_OER, "2020-01-01", "\x02\x07\xe4\x01\x01");
	BYTES(TTo, ATS_UNALIGNED_BASIC_PER, "12:34:56", "\x64\x5c\x00");
	BYTES(TTo, ATS_ALIGNED_BASIC_PER, "12:34:56", "\x64\x5c\x00");
	BYTES(TTo, ATS_BASIC_OER, "12:34:56", "\x0c\x22\x38");
	BYTES(TDt, ATS_UNALIGNED_BASIC_PER, "2020-01-01T12:34:56",
	      "\x3c\x00\xc8\xb8");
	BYTES(TDt, ATS_ALIGNED_BASIC_PER, "2020-01-01T12:34:56",
	      "\x3c\x00\xc8\xb8");
	BYTES(TDt, ATS_BASIC_OER, "2020-01-01T12:34:56",
	      "\x02\x07\xe4\x01\x01\x0c\x22\x38");
	/* two kinds of value, or an extension: the mixed encoding, as before */
	BYTES(Either, ATS_UNALIGNED_BASIC_PER, "P1D", "\x90\x40\x10");
	BYTES(Ext, ATS_UNALIGNED_BASIC_PER, "P1D", "\x90\x40\x10");

	for(i = 0; i < sizeof(all) / sizeof(all[0]); i++) fills(all[i]);

	return 0;
}
