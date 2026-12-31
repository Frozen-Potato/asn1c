#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Each of these headers needs a type of another one: any order will do */
#include <G885Wrap.h>
#include <G885Pair.h>
#include <G885Top.h>
#include <G885Deep.h>
#include <G885Cho.h>
#include <G885Many.h>
#include <G885Ring.h>
#include <G885SetTop.h>
#include <G885MidTop.h>
#include <G885FarTop.h>

/*
 * Parameterized types that use instances of each other (KNOWN-ISSUES row
 * 452). Every value goes through every codec and must come back the same.
 */

static void
to_xer(asn_TYPE_descriptor_t *td, const void *st, char *out, size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(NULL, ATS_CANONICAL_XER, td,
		st, out, size - 1);
	assert(er.encoded > 0 && (size_t)er.encoded < size);
	out[er.encoded] = '\0';
}

static void
round_trip(asn_TYPE_descriptor_t *td, const void *st, const char *xer) {
	static const struct {
		const char *name;
		enum asn_transfer_syntax enc, dec;
	} codecs[] = {
		{ "DER", ATS_DER, ATS_BER },
		{ "UPER", ATS_UNALIGNED_CANONICAL_PER, ATS_UNALIGNED_CANONICAL_PER },
		{ "APER", ATS_ALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER },
		{ "OER", ATS_CANONICAL_OER, ATS_CANONICAL_OER },
		{ "XER", ATS_CANONICAL_XER, ATS_CANONICAL_XER },
		{ "JER", ATS_JER, ATS_JER },
	};
	size_t i;

	for(i = 0; i < sizeof(codecs) / sizeof(codecs[0]); i++) {
		char buf[4096], text[4096];
		void *back = NULL;
		asn_dec_rval_t rv;
		asn_enc_rval_t er = asn_encode_to_buffer(NULL, codecs[i].enc,
			td, st, buf, sizeof(buf));
		fprintf(stderr, "%s %s: %d bytes\n", td->name, codecs[i].name,
			(int)er.encoded);
		assert(er.encoded > 0 && (size_t)er.encoded < sizeof(buf));
		rv = asn_decode(NULL, codecs[i].dec, td, &back, buf,
			(size_t)er.encoded);
		assert(rv.code == RC_OK);
		assert(asn_check_constraints(td, back, NULL, NULL) == 0);
		to_xer(td, back, text, sizeof(text));
		assert(strcmp(text, xer) == 0);
		ASN_STRUCT_FREE(*td, back);
	}
}

static void
check(asn_TYPE_descriptor_t *td, const char *xer) {
	char text[4096];
	void *st = NULL;
	asn_dec_rval_t rv = asn_decode(NULL, ATS_CANONICAL_XER, td, &st, xer,
		strlen(xer));
	assert(rv.code == RC_OK);
	to_xer(td, st, text, sizeof(text));
	fprintf(stderr, "%s\n", text);
	assert(strcmp(text, xer) == 0);
	round_trip(td, st, xer);
	ASN_STRUCT_FREE(*td, st);
}

#define	LST(n)	"<l><G885Local><n>" n "</n></G885Local></l><s><q><n>" n \
		"</n></q></s>"
#define	BOX	"<b><SEQUENCE>" LST("1") "</SEQUENCE><SEQUENCE>" LST("2") \
		"</SEQUENCE></b><v>" LST("3") "</v>"

int
main(void) {
	/* The members are members, not pointers: the layout is the usual one */
	G885Top_t top;
	asn_int_t n = 0;
	memset(&top, 0, sizeof(top));
	top.p.w.p.n = 200;
	top.p.w.k = 1;
	top.p.n = &n;
	round_trip(&asn_DEF_G885Top, &top, "<G885Top><p><w><p><n>200</n></p>"
		"<k><true/></k></w><n>0</n></p><k><false/></k></G885Top>");

	check(&asn_DEF_G885Top, "<G885Top><p><w><p><n>5</n></p><k><true/></k>"
		"</w><n>3</n></p><k><false/></k></G885Top>");
	check(&asn_DEF_G885Deep, "<G885Deep><d><p><w><p><p><w><p><green/></p>"
		"<k><true/></k></w><n>1</n></p><k><false/></k></p>"
		"<k><true/></k></w></p><k><true/></k></d></G885Deep>");
	check(&asn_DEF_G885Cho, "<G885Cho><a><h><a><n>7</n></a></h></a>"
		"</G885Cho>");
	check(&asn_DEF_G885Cho, "<G885Cho><a><y/></a></G885Cho>");
	check(&asn_DEF_G885Many, "<G885Many><l><SEQUENCE>" BOX "</SEQUENCE></l>"
		"<p>" BOX "</p><s><q>" BOX "</q></s></G885Many>");
	check(&asn_DEF_G885Ring, "<G885Ring><a><c><b><a><n>9</n></a></b></c>"
		"</a></G885Ring>");
	check(&asn_DEF_G885SetTop, "<G885SetTop><p><w><p><n>4</n></p>"
		"<k><true/></k></w><e><y/></e></p><k><false/></k></G885SetTop>");
	check(&asn_DEF_G885MidTop, "<G885MidTop><p><m><p><true/></p>"
		"<k><false/></k></m></p><k><true/></k></G885MidTop>");
	check(&asn_DEF_G885FarTop, "<G885FarTop><p><o><p><red/></p>"
		"<k><true/></k></o></p><k><false/></k></G885FarTop>");
	return 0;
}
