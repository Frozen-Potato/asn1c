/*
 * A REAL whose values are of base 10 only is encoded in base 10, in the NR3
 * form of X.690 11.3.2, by BER/DER, OER and PER without -fwide-types too
 * (X.690 8.5.4, X.691 15.1); the octets are those of -fwide-types. Base 2
 * octets written by an older release still decode. A type that also has base 2
 * values, or says nothing about the base, is encoded in base 2 as before.
 * See 1593-real-base10-wire-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <R10.h>
#include <Alias.h>
#include <AnyR.h>
#include <Ser.h>
#include <Spec.h>
#include <Ext.h>
#include <Aex.h>
#include <Tg.h>
#include <Imp10.h>
#include <Both.h>
#include <Two.h>
#include <S.h>
#include <T.h>
#include <L1.h>
#include <L2.h>
#include <Ls.h>
#include <Ch.h>
#include <PI.h>
#include <PrI.h>
#include <Open.h>

static const enum asn_transfer_syntax syntaxes[4] = {
	ATS_DER, ATS_CANONICAL_OER, ATS_UNALIGNED_BASIC_PER,
	ATS_ALIGNED_BASIC_PER };

/* the octets of a value in the four codecs; wide[0] is 0 when -fwide-types
 * writes the same as the default */
static const struct row {
	asn_TYPE_descriptor_t *td;
	const char *xer;
	const char *der_oer_uper_aper[4];
	const char *old[4];	/* written by an older release */
	const char *wide[4];
} rows[] = {
	{ &asn_DEF_R10,
	  "<R10>1.5</R10>",
	  { "09070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31" },
	  { "090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_R10,
	  "<R10>-1000000</R10>",
	  { "0906032d312e4536",
	    "06032d312e4536",
	    "06032d312e4536",
	    "06032d312e4536" },
	  { "0904c0063d09",
	    "04c0063d09",
	    "04c0063d09",
	    "04c0063d09" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Alias,
	  "<Alias>1.5</Alias>",
	  { "09070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31" },
	  { "090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Ser,
	  "<Ser>0.1</Ser>",
	  { "090603312e452d31",
	    "0603312e452d31",
	    "0603312e452d31",
	    "0603312e452d31" },
	  { "090980c90ccccccccccccd",
	    "0980c90ccccccccccccd",
	    "0980c90ccccccccccccd",
	    "0980c90ccccccccccccd" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Ser,
	  "<Ser>100</Ser>",
	  { "090503312e4532",
	    "0503312e4532",
	    "0503312e4532",
	    "0503312e4532" },
	  { "0903800219",
	    "03800219",
	    "03800219",
	    "03800219" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Spec,
	  "<Spec><PLUS-INFINITY/></Spec>",
	  { "090140",
	    "0140",
	    "0140",
	    "0140" },
	  { "090140",
	    "0140",
	    "0140",
	    "0140" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Spec,
	  "<Spec>0</Spec>",
	  { "0900",
	    "00",
	    "00",
	    "00" },
	  { "0900",
	    "00",
	    "00",
	    "00" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Spec,
	  "<Spec>2.5</Spec>",
	  { "09070332352e452d31",
	    "070332352e452d31",
	    "070332352e452d31",
	    "070332352e452d31" },
	  { "090380ff05",
	    "0380ff05",
	    "0380ff05",
	    "0380ff05" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Ext,
	  "<Ext>1.5</Ext>",
	  { "09070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31" },
	  { "090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Aex,
	  "<Aex>1.5</Aex>",
	  { "09070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31" },
	  { "090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Tg,
	  "<Tg>1.5</Tg>",
	  { "a50909070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31" },
	  { "a505090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Imp10,
	  "<Imp10>123456.789</Imp10>",
	  { "090e033132333435363738392e452d33",
	    "0e033132333435363738392e452d33",
	    "0e033132333435363738392e452d33",
	    "0e033132333435363738392e452d33" },
	  { "090980dc1e240c9fbe76c9",
	    "0980dc1e240c9fbe76c9",
	    "0980dc1e240c9fbe76c9",
	    "0980dc1e240c9fbe76c9" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Both,
	  "<Both>1.5</Both>",
	  { "090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { "090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { "09070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31" } },
	{ &asn_DEF_Two,
	  "<Two>1.5</Two>",
	  { "090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { "090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_AnyR,
	  "<AnyR>1.5</AnyR>",
	  { "090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { "090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { "09070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31" } },
	{ &asn_DEF_S,
	  "<S><a>1.5</a><b>2.5</b><c>3.5</c><d>4.5</d><f>6.5</f><g>7.5</g><h>8.5</h></S>",
	  { "303b80070331352e452d3181070332352e452d3182070333352e452d3183070334352e452d31840380ff0d85070337352e452d3186070338352e452d31",
	    "e0070331352e452d31070332352e452d31070333352e452d31070334352e452d310380ff0d070337352e452d3102078008070338352e452d31",
	    "e0e06626a5c8a5a620e06646a5c8a5a620e06666a5c8a5a620e06686a5c8a5a620701fe1a0e066e6a5c8a5a6202100e06706a5c8a5a620",
	    "e0070331352e452d31070332352e452d31070333352e452d31070334352e452d310380ff0d070337352e452d310108070338352e452d31" },
	  { "3023800380ff03810380ff05820380ff07830380ff09840380ff0d850380ff0f860380ff11",
	    "e00380ff030380ff050380ff070380ff090380ff0d0380ff0f020780040380ff11",
	    "e0701fe060701fe0a0701fe0e0701fe120701fe1a0701fe1e02080701fe220",
	    "e00380ff030380ff050380ff070380ff090380ff0d0380ff0f01040380ff11" },
	  { "303f80070331352e452d3181070332352e452d3182070333352e452d3183070334352e452d3184070336352e452d3185070337352e452d3186070338352e452d31",
	    "e0070331352e452d31070332352e452d31070333352e452d31070334352e452d31070336352e452d31070337352e452d3102078008070338352e452d31",
	    "e0e06626a5c8a5a620e06646a5c8a5a620e06666a5c8a5a620e06686a5c8a5a620e066c6a5c8a5a620e066e6a5c8a5a6202100e06706a5c8a5a620",
	    "e0070331352e452d31070332352e452d31070333352e452d31070334352e452d31070336352e452d31070337352e452d310108070338352e452d31" } },
	{ &asn_DEF_S,
	  "<S><a>1.5</a><c>1.5</c><d>4.5</d><f>6.5</f><g>7.5</g></S>",
	  { "302080070331352e452d3183070334352e452d31840380ff0d85070337352e452d31",
	    "00070331352e452d31070334352e452d310380ff0d070337352e452d31",
	    "00e06626a5c8a5a620e06686a5c8a5a620701fe1a0e066e6a5c8a5a620",
	    "00070331352e452d31070334352e452d310380ff0d070337352e452d31" },
	  { "3014800380ff03830380ff09840380ff0d850380ff0f",
	    "000380ff030380ff090380ff0d0380ff0f",
	    "00701fe060701fe120701fe1a0701fe1e0",
	    "000380ff030380ff090380ff0d0380ff0f" },
	  { "302480070331352e452d3183070334352e452d3184070336352e452d3185070337352e452d31",
	    "00070331352e452d31070334352e452d31070336352e452d31070337352e452d31",
	    "00e06626a5c8a5a620e06686a5c8a5a620e066c6a5c8a5a620e066e6a5c8a5a620",
	    "00070331352e452d31070334352e452d31070336352e452d31070337352e452d31" } },
	{ &asn_DEF_T,
	  "<T><e>1.5</e><f>2.5</f><g>3.5</g><h>4.5</h></T>",
	  { "302aa00909070331352e452d31a10909070332352e452d3182070333352e452d31a30909070334352e452d31",
	    "070331352e452d31070332352e452d31070333352e452d31070334352e452d31",
	    "070331352e452d31070332352e452d31070333352e452d31070334352e452d31",
	    "070331352e452d31070332352e452d31070333352e452d31070334352e452d31" },
	  { "301aa005090380ff03a105090380ff05820380ff07a305090380ff09",
	    "0380ff030380ff050380ff070380ff09",
	    "0380ff030380ff050380ff070380ff09",
	    "0380ff030380ff050380ff070380ff09" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_L1,
	  "<L1><REAL>1.5</REAL><REAL>2.5</REAL></L1>",
	  { "301209070331352e452d3109070332352e452d31",
	    "0102070331352e452d31070332352e452d31",
	    "02070331352e452d31070332352e452d31",
	    "02070331352e452d31070332352e452d31" },
	  { "300a090380ff03090380ff05",
	    "01020380ff030380ff05",
	    "020380ff030380ff05",
	    "020380ff030380ff05" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_L2,
	  "<L2><AnyR>1.5</AnyR></L2>",
	  { "300909070331352e452d31",
	    "0101070331352e452d31",
	    "01070331352e452d31",
	    "01070331352e452d31" },
	  { "3005090380ff03",
	    "01010380ff03",
	    "010380ff03",
	    "010380ff03" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Ls,
	  "<Ls><REAL>2.5</REAL><REAL>0.5</REAL><REAL>100</REAL></Ls>",
	  { "3118090503312e4532090603352e452d3109070332352e452d31",
	    "01030503312e45320603352e452d31070332352e452d31",
	    "030503312e45320603352e452d31070332352e452d31",
	    "030503312e45320603352e452d31070332352e452d31" },
	  { "310f0903800219090380ff01090380ff05",
	    "0103038002190380ff010380ff05",
	    "03038002190380ff010380ff05",
	    "03038002190380ff010380ff05" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Ch,
	  "<Ch><x>1.5</x></Ch>",
	  { "80070331352e452d31",
	    "80070331352e452d31",
	    "01c0cc4d4b914b4c40",
	    "00070331352e452d31" },
	  { "800380ff03",
	    "800380ff03",
	    "00e03fc0c0",
	    "000380ff03" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Ch,
	  "<Ch><y>1.5</y></Ch>",
	  { "810380ff03",
	    "810380ff03",
	    "40e03fc0c0",
	    "400380ff03" },
	  { "810380ff03",
	    "810380ff03",
	    "40e03fc0c0",
	    "400380ff03" },
	  { "81070331352e452d31",
	    "81070331352e452d31",
	    "41c0cc4d4b914b4c40",
	    "40070331352e452d31" } },
	{ &asn_DEF_Ch,
	  "<Ch><z>1.5</z></Ch>",
	  { "82070331352e452d31",
	    "82070331352e452d31",
	    "81c0cc4d4b914b4c40",
	    "80070331352e452d31" },
	  { "820380ff03",
	    "820380ff03",
	    "80e03fc0c0",
	    "800380ff03" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_PI,
	  "<PI><p>1.5</p><q>2</q></PI>",
	  { "300c80070331352e452d31810102",
	    "070331352e452d3102",
	    "070331352e452d3140",
	    "070331352e452d3140" },
	  { "3008800380ff03810102",
	    "0380ff0302",
	    "0380ff0340",
	    "0380ff0340" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_PrI,
	  "<PrI><v>1.5</v></PrI>",
	  { "300ba00909070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31" },
	  { "3007a005090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Open,
	  "<Open><id>1</id><val><R10>1.5</R10></val></Open>",
	  { "300e800101a10909070331352e452d31",
	    "010108070331352e452d31",
	    "010108070331352e452d31",
	    "010108070331352e452d31" },
	  { "300a800101a105090380ff03",
	    "0101040380ff03",
	    "0101040380ff03",
	    "0101040380ff03" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Open,
	  "<Open><id>2</id><val><REAL>1.5</REAL></val></Open>",
	  { "300e800102a10909070331352e452d31",
	    "010208070331352e452d31",
	    "010208070331352e452d31",
	    "010208070331352e452d31" },
	  { "300a800102a105090380ff03",
	    "0102040380ff03",
	    "0102040380ff03",
	    "0102040380ff03" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Open,
	  "<Open><id>3</id><val><AnyR>1.5</AnyR></val></Open>",
	  { "300a800103a105090380ff03",
	    "0103040380ff03",
	    "0103040380ff03",
	    "0103040380ff03" },
	  { "300a800103a105090380ff03",
	    "0103040380ff03",
	    "0103040380ff03",
	    "0103040380ff03" },
	  { "300e800103a10909070331352e452d31",
	    "010308070331352e452d31",
	    "010308070331352e452d31",
	    "010308070331352e452d31" } },
	{ &asn_DEF_Imp10,
	  "<Imp10>1.7976931348623157E308</Imp10>",
	  { "09170331373937363933313334383632333135372e45323932",
	    "170331373937363933313334383632333135372e45323932",
	    "170331373937363933313334383632333135372e45323932",
	    "170331373937363933313334383632333135372e45323932" },
	  { "090a8103cb1fffffffffffff",
	    "0a8103cb1fffffffffffff",
	    "0a8103cb1fffffffffffff",
	    "0a8103cb1fffffffffffff" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Imp10,
	  "<Imp10>0.30000000000000004</Imp10>",
	  { "09170333303030303030303030303030303030342e452d3137",
	    "170333303030303030303030303030303030342e452d3137",
	    "170333303030303030303030303030303030342e452d3137",
	    "170333303030303030303030303030303030342e452d3137" },
	  { "090980cc04cccccccccccd",
	    "0980cc04cccccccccccd",
	    "0980cc04cccccccccccd",
	    "0980cc04cccccccccccd" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Imp10,
	  "<Imp10>4.9E-324</Imp10>",
	  { "090803352e452d333234",
	    "0803352e452d333234",
	    "0803352e452d333234",
	    "0803352e452d333234" },
	  { "090481fbce01",
	    "0481fbce01",
	    "0481fbce01",
	    "0481fbce01" },
	  { "09090334392e452d333235",
	    "090334392e452d333235",
	    "090334392e452d333235",
	    "090334392e452d333235" } },
};

static void
to_hex(const uint8_t *b, size_t n, char *out) {
	size_t i;
	for(i = 0; i < n; i++) sprintf(out + 2 * i, "%02x", b[i]);
	out[2 * n] = 0;
}

static size_t
from_hex(const char *h, uint8_t *out) {
	size_t i, n = strlen(h) / 2;
	for(i = 0; i < n; i++) {
		unsigned int v;
		sscanf(h + 2 * i, "%2x", &v);
		out[i] = (uint8_t)v;
	}
	return n;
}

static size_t
encode(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
       const void *p, uint8_t *buf, size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, ats, td, p, buf, size);
	asn_enc_rval_t len;
	assert(er.encoded >= 0 && (size_t)er.encoded <= size);
	/* the length is the same when nothing is written */
	len = asn_encode_to_buffer(0, ats, td, p, 0, 0);
	assert(len.encoded == er.encoded);
	return (size_t)er.encoded;
}

static void *
decode(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
       const void *buf, size_t n) {
	void *p = 0;
	asn_dec_rval_t rv = asn_decode(0, ats, td, &p, buf, n);
	assert(rv.code == RC_OK);
	return p;
}

static void
check_row(const struct row *r, int wide) {
	void *p, *q;
	uint8_t buf[1024], back[1024];
	char hex[2049];
	size_t n, m;
	int i;
	char eb[256];
	size_t el = sizeof(eb);

	p = decode(r->td, ATS_BASIC_XER, r->xer, strlen(r->xer));
	if(asn_check_constraints(r->td, p, eb, &el)) {
		fprintf(stderr, "%s: %s\n", r->xer, eb);
		assert(!"constraints");
	}
	for(i = 0; i < 4; i++) {
		const char *want = (wide && r->wide[0]) ? r->wide[i]
			: r->der_oer_uper_aper[i];
		n = encode(r->td, syntaxes[i], p, buf, sizeof(buf));
		to_hex(buf, n, hex);
		if(strcmp(hex, want)) {
			fprintf(stderr, "%s %d: %s, not %s\n", r->xer, i, hex, want);
			assert(!"octets");
		}
		q = decode(r->td, syntaxes[i], buf, n);
		assert(r->td->op->compare_struct(r->td, p, q) == 0);
		ASN_STRUCT_FREE(*r->td, q);
		/* base 2 octets of an older release decode to the value
		 * (a REAL_t of -fwide-types keeps their base) */
		if(!wide) {
			n = from_hex(r->old[i], back);
			q = decode(r->td, syntaxes[i], back, n);
			assert(r->td->op->compare_struct(r->td, p, q) == 0);
			m = encode(r->td, syntaxes[i], q, buf, sizeof(buf));
			to_hex(buf, m, hex);
			assert(strcmp(hex, r->der_oer_uper_aper[i]) == 0);
			ASN_STRUCT_FREE(*r->td, q);
		}
	}
	ASN_STRUCT_FREE(*r->td, p);
}

/* what random filling makes is read back in all four codecs */
static void
check_random(const asn_TYPE_descriptor_t *td) {
	uint8_t buf[4096];
	int round, i;

	for(round = 0; round < 500; round++) {
		void *p = 0;
		if(asn_random_fill(td, &p, 64) != 0) {
			ASN_STRUCT_FREE(*td, p);
			continue;
		}
		for(i = 0; i < 4; i++) {
			asn_enc_rval_t er = asn_encode_to_buffer(0, syntaxes[i], td,
				p, buf, sizeof(buf));
			void *q;
			if(er.encoded < 0 && i > 1)
				continue;	/* outside the PER-visible size */
			assert(er.encoded >= 0 && (size_t)er.encoded <= sizeof(buf));
			q = decode(td, syntaxes[i], buf, (size_t)er.encoded);
			assert(td->op->compare_struct(td, p, q) == 0);
			ASN_STRUCT_FREE(*td, q);
		}
		ASN_STRUCT_FREE(*td, p);
	}
}

int
main(void) {
	int wide = sizeof(AnyR_t) != sizeof(double);
	size_t i;

	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++)
		check_row(&rows[i], wide);
	check_random(&asn_DEF_R10);
	check_random(&asn_DEF_Imp10);
	check_random(&asn_DEF_S);
	check_random(&asn_DEF_Ls);
	check_random(&asn_DEF_T);

	printf("OK\n");
	return 0;
}
