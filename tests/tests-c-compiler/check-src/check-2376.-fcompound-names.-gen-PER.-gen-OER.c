#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <E.h>
#include <E2.h>
#include <E3.h>
#include <E4.h>
#include <ES.h>
#include <EP.h>
#include <EC.h>
#include <EO.h>
#include <C2.h>
#include <EG.h>
#include <QI.h>

/* The structure which the XER text holds, or NULL */
static void *
load(const asn_TYPE_descriptor_t *td, const char *xer) {
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, ATS_BASIC_XER, td, &st, xer,
		strlen(xer));
	if(rv.code != RC_OK) {
		ASN_STRUCT_FREE(*td, st);
		return 0;
	}
	return st;
}


/* The encoding of the XER text is exactly the octets, and decodes again */
static void
octets(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
	const char *xer, const char *want, size_t n) {
	uint8_t buf[256], again[256];
	void *st = load(td, xer);
	void *back = 0;
	asn_enc_rval_t er;
	asn_dec_rval_t rv;

	assert(st);
	er = asn_encode_to_buffer(0, syntax, td, st, buf, sizeof(buf));
	if(er.encoded != (ssize_t)n || memcmp(buf, want, n)) {
		ssize_t i;
		fprintf(stderr, "%s: got", xer);
		for(i = 0; i < er.encoded; i++) fprintf(stderr, " %02x", buf[i]);
		fprintf(stderr, "\n");
		assert(!"octets");
	}
	rv = asn_decode(0, syntax, td, &back, want, n);
	assert(rv.code == RC_OK);
	er = asn_encode_to_buffer(0, syntax, td, back, again, sizeof(again));
	assert(er.encoded == (ssize_t)n && !memcmp(again, want, n));
	ASN_STRUCT_FREE(*td, st);
	ASN_STRUCT_FREE(*td, back);
}
#define	OCTETS(td, syntax, xer, want) \
	octets(&asn_DEF_##td, syntax, xer, want, sizeof(want) - 1)

int
main(void) {
	/* c keeps its [0] EXPLICIT inside the new [0] (X.680 25.10 e) */
	OCTETS(E, ATS_DER, "<E><c>5</c><f>1</f></E>",
		"\x30\x08\xa0\x03\x02\x01\x05\x81\x01\x01");
	OCTETS(E2, ATS_DER, "<E2><c>5</c><g>6</g><f>1</f></E2>",
		"\x30\x0b\xa0\x03\x02\x01\x05\x81\x01\x06\x82\x01\x01");
	OCTETS(E3, ATS_DER, "<E3><c>5</c><f>1</f></E3>",
		"\x30\x08\xa0\x03\x02\x01\x05\x81\x01\x01");
	OCTETS(E4, ATS_DER, "<E4><s>3</s><t><true/></t></E4>",
		"\x31\x08\xa0\x03\x02\x01\x03\x81\x01\xff");
	OCTETS(ES, ATS_DER,
		"<ES><a><p>1</p></a><b><q>2</q></b><c><r>3</r></c>"
		"<d><x><true/></x></d><e>4</e><f>5</f><g>6</g><h>7</h>"
		"<i><z>8</z></i></ES>",
		"\x30\x33"
		"\xa0\x05\x30\x03\x02\x01\x01"
		"\xa1\x05\x31\x03\x02\x01\x02"
		"\xa2\x03\x02\x01\x03"
		"\xa3\x03\x01\x01\xff"
		"\xa4\x05\xa5\x03\x02\x01\x04"
		"\xa5\x03\x02\x01\x05"
		"\x86\x01\x06"
		"\x87\x01\x07"
		"\xa8\x07\x30\x05\xa1\x03\x02\x01\x08");
	OCTETS(EP, ATS_DER, "<EP><u><true/></u><w>2</w></EP>",
		"\x30\x0a\xa0\x03\x01\x01\xff\xa1\x03\x02\x01\x02");
	OCTETS(EC, ATS_DER, "<EC><u><y/></u><w>2</w></EC>",
		"\x30\x09\xa0\x02\x05\x00\xa1\x03\x02\x01\x02");
	OCTETS(EO, ATS_DER, "<EO><c>5</c><f><true/></f></EO>",
		"\x30\x08\xa0\x03\x02\x01\x05\x81\x01\xff");
	/* the new tag replaces the [5] of Tg, whose INTEGER stays inside */
	OCTETS(C2, ATS_DER, "<C2><c>5</c></C2>",
		"\x30\x05\xa0\x03\x02\x01\x05");
	OCTETS(EG, ATS_DER, "<EG><m><true/></m><n>2</n></EG>",
		"\x30\x06\x80\x01\xff\x81\x01\x02");
	/* a component written as a DummyReference is EXPLICIT (31.2.7 c) */
	OCTETS(QI, ATS_DER, "<QI><a>1</a><b>2</b></QI>",
		"\x30\x08\xa0\x03\x02\x01\x01\x81\x01\x02");
	/* PER has no tags */
	OCTETS(E, ATS_UNALIGNED_BASIC_PER, "<E><c>5</c><f>1</f></E>",
		"\x01\x05\x40");
	return 0;
}
