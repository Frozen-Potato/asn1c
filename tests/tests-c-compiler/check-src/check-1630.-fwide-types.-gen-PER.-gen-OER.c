/*
 * A REAL whose values are all named by realnumbers (X.680 21.8) has base 10
 * values only, so BER/DER, OER and PER write them in base 10 (X.690 8.5.4,
 * X.691 15.1) without -fwide-types too. A range, a base 2 value, a type
 * constrained to base 2 and a value taken from such a type stay base 2.
 * Base 2 octets written by an older release still decode.
 * See 1630-real-single-value-base10-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <V15.h>
#include <Two.h>
#include <Zero.h>
#include <Inf.h>
#include <Ref.h>
#include <ByValue.h>
#include <BySequence.h>
#include <Extens.h>
#include <Serial.h>
#include <Whole.h>
#include <Except.h>
#include <Pl.h>
#include <Base2.h>
#include <Range.h>
#include <Mixed.h>
#include <ByTriple.h>
#include <Serial2.h>
#include <Governed.h>
#include <Pg.h>
#include <S.h>
#include <Ch.h>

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
	{ &asn_DEF_V15,
	  "<V15>1.5</V15>",
	  { "09070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31" },
	  { "090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Two,
	  "<Two>2.5</Two>",
	  { "09070332352e452d31",
	    "070332352e452d31",
	    "070332352e452d31",
	    "070332352e452d31" },
	  { "090380ff05",
	    "0380ff05",
	    "0380ff05",
	    "0380ff05" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Zero,
	  "<Zero>1.5</Zero>",
	  { "09070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31" },
	  { "090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Zero,
	  "<Zero>0</Zero>",
	  { "0900",
	    "00",
	    "00",
	    "00" },
	  { "0900",
	    "00",
	    "00",
	    "00" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Inf,
	  "<Inf>1.5</Inf>",
	  { "09070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31" },
	  { "090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Inf,
	  "<Inf><PLUS-INFINITY/></Inf>",
	  { "090140",
	    "0140",
	    "0140",
	    "0140" },
	  { "090140",
	    "0140",
	    "0140",
	    "0140" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Ref,
	  "<Ref>1.5</Ref>",
	  { "09070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31" },
	  { "090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_ByValue,
	  "<ByValue>2.5</ByValue>",
	  { "09070332352e452d31",
	    "070332352e452d31",
	    "070332352e452d31",
	    "070332352e452d31" },
	  { "090380ff05",
	    "0380ff05",
	    "0380ff05",
	    "0380ff05" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_BySequence,
	  "<BySequence>3.5</BySequence>",
	  { "09070333352e452d31",
	    "070333352e452d31",
	    "070333352e452d31",
	    "070333352e452d31" },
	  { "090380ff07",
	    "0380ff07",
	    "0380ff07",
	    "0380ff07" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Extens,
	  "<Extens>1.5</Extens>",
	  { "09070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31" },
	  { "090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Extens,
	  "<Extens>2.5</Extens>",
	  { "09070332352e452d31",
	    "070332352e452d31",
	    "070332352e452d31",
	    "070332352e452d31" },
	  { "090380ff05",
	    "0380ff05",
	    "0380ff05",
	    "0380ff05" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Serial,
	  "<Serial>2.5</Serial>",
	  { "09070332352e452d31",
	    "070332352e452d31",
	    "070332352e452d31",
	    "070332352e452d31" },
	  { "090380ff05",
	    "0380ff05",
	    "0380ff05",
	    "0380ff05" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Whole,
	  "<Whole>5</Whole>",
	  { "090603352e452b30",
	    "0603352e452b30",
	    "0603352e452b30",
	    "0603352e452b30" },
	  { "0903800005",
	    "03800005",
	    "03800005",
	    "03800005" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Except,
	  "<Except>1.5</Except>",
	  { "09070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31",
	    "070331352e452d31" },
	  { "090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Pl,
	  "<Pl>6.5</Pl>",
	  { "09070336352e452d31",
	    "070336352e452d31",
	    "070336352e452d31",
	    "070336352e452d31" },
	  { "090380ff0d",
	    "0380ff0d",
	    "0380ff0d",
	    "0380ff0d" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Base2,
	  "<Base2>1.5</Base2>",
	  { "090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { "090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Range,
	  "<Range>1.5</Range>",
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
	{ &asn_DEF_Mixed,
	  "<Mixed>1.5</Mixed>",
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
	{ &asn_DEF_ByTriple,
	  "<ByTriple>1.5</ByTriple>",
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
	{ &asn_DEF_Serial2,
	  "<Serial2>1.5</Serial2>",
	  { "090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { "090380ff03",
	    "0380ff03",
	    "0380ff03",
	    "0380ff03" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Governed,
	  "<Governed>4.5</Governed>",
	  { "090380ff09",
	    "0380ff09",
	    "0380ff09",
	    "0380ff09" },
	  { "090380ff09",
	    "0380ff09",
	    "0380ff09",
	    "0380ff09" },
	  { "09070334352e452d31",
	    "070334352e452d31",
	    "070334352e452d31",
	    "070334352e452d31" } },
	{ &asn_DEF_Pg,
	  "<Pg>5.5</Pg>",
	  { "090380ff0b",
	    "0380ff0b",
	    "0380ff0b",
	    "0380ff0b" },
	  { "090380ff0b",
	    "0380ff0b",
	    "0380ff0b",
	    "0380ff0b" },
	  { "09070335352e452d31",
	    "070335352e452d31",
	    "070335352e452d31",
	    "070335352e452d31" } },
	{ &asn_DEF_S,
	  "<S><a>1.5</a><b>2.5</b><c>1.5</c><d>1.5</d><e>1.5</e><l><REAL>1.5</REAL></l></S>",
	  { "303680070331352e452d3181070332352e452d3182070331352e452d31a30909070331352e452d31840380ff03a50909070331352e452d31",
	    "c0070331352e452d31070332352e452d31070331352e452d31070331352e452d310380ff030101070331352e452d31",
	    "c1c0cc4d4b914b4c41c0cc8d4b914b4c41c0cc4d4b914b4c41c0cc4d4b914b4c40e03fc0c041c0cc4d4b914b4c40",
	    "c0070331352e452d31070332352e452d31070331352e452d31070331352e452d310380ff0301070331352e452d31" },
	  { "3022800380ff03810380ff05820380ff03a305090380ff03840380ff03a505090380ff03",
	    "c00380ff030380ff050380ff030380ff030380ff0301010380ff03",
	    "c0e03fc0c0e03fc140e03fc0c0e03fc0c0e03fc0c040e03fc0c0",
	    "c00380ff030380ff050380ff030380ff030380ff03010380ff03" },
	  { "303a80070331352e452d3181070332352e452d3182070331352e452d31a30909070331352e452d3184070331352e452d31a50909070331352e452d31",
	    "c0070331352e452d31070332352e452d31070331352e452d31070331352e452d31070331352e452d310101070331352e452d31",
	    "c1c0cc4d4b914b4c41c0cc8d4b914b4c41c0cc4d4b914b4c41c0cc4d4b914b4c41c0cc4d4b914b4c4041c0cc4d4b914b4c40",
	    "c0070331352e452d31070332352e452d31070331352e452d31070331352e452d31070331352e452d3101070331352e452d31" } },
	{ &asn_DEF_Ch,
	  "<Ch><x>1.5</x></Ch>",
	  { "80070331352e452d31",
	    "80070331352e452d31",
	    "0381989a9722969880",
	    "00070331352e452d31" },
	  { "800380ff03",
	    "800380ff03",
	    "01c07f8180",
	    "000380ff03" },
	  { 0, 0, 0, 0 } },
	{ &asn_DEF_Ch,
	  "<Ch><y>1.5</y></Ch>",
	  { "810380ff03",
	    "810380ff03",
	    "81c07f8180",
	    "800380ff03" },
	  { "810380ff03",
	    "810380ff03",
	    "81c07f8180",
	    "800380ff03" },
	  { "81070331352e452d31",
	    "81070331352e452d31",
	    "8381989a9722969880",
	    "80070331352e452d31" } },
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

	/* (-fwide-types reads the XER realnumber of this type as base 10) */
	if(wide && r->td == &asn_DEF_ByTriple) return;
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
	int wide = sizeof(V15_t) != sizeof(double);
	size_t i;

	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++)
		check_row(&rows[i], wide);
	check_random(&asn_DEF_V15);
	check_random(&asn_DEF_Whole);
	check_random(&asn_DEF_S);
	check_random(&asn_DEF_Ch);

	printf("OK\n");
	return 0;
}
