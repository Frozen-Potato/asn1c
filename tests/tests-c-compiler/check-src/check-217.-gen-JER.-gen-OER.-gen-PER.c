/*
 * An empty RELATIVE-OID (no arcs) is a value: X.680 3.8.64 "the set of all
 * possible relative object identifiers" and X.690 8.20.3 (N arcs, N = 0 is not
 * excluded). asn_check_constraints() accepts it (plain, derived and
 * constrained types alike; only a value never given, with no buffer, is
 * refused) and the BER/DER, PER and OER codecs carry it. It has no text form
 * (X.680 33.3: XMLRelativeOIDValue has one or more components; X.697 33 is
 * that text), so the XER and JER encoders refuse to write it and the XER and
 * JER decoders refuse an empty text. See 217-empty-relative-oid-OK.asn1.
 *
 * The expected octets were computed by hand.
 * Roid: DER 0D 00; UPER, APER and OER the length 00.
 * Rec { a 5, r {}, b TRUE }: DER 30 08 02 01 05 0D 00 01 01 FF;
 *   UPER and APER 05 (a), 00 (the length), 80 (the bit of b);
 *   OER 05 00 FF.
 * Rec { a 5, r { 1 2 }, b TRUE }: DER 30 0A 02 01 05 0D 02 01 02 01 01 FF;
 *   UPER 05 02 01 02 80.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Roid.h>
#include <Roid2.h>
#include <Roidc.h>
#include <Oid.h>
#include <Rec.h>

static const uint8_t roid_der[] = { 0x0d, 0x00 };
static const uint8_t roid_per[] = { 0x00 };
static const uint8_t rec_der[] = {
	0x30, 0x08, 0x02, 0x01, 0x05, 0x0d, 0x00, 0x01, 0x01, 0xff
};
static const uint8_t rec_per[] = { 0x05, 0x00, 0x80 };
static const uint8_t rec_oer[] = { 0x05, 0x00, 0xff };
static const uint8_t rec2_der[] = {
	0x30, 0x0a, 0x02, 0x01, 0x05, 0x0d, 0x02, 0x01, 0x02, 0x01, 0x01, 0xff
};
static const uint8_t rec2_per[] = { 0x05, 0x02, 0x01, 0x02, 0x80 };

/* the JER encoder writes the object indented, four spaces a level */
static const char rec2_jer[] =
	"{\n    \"a\": 5,\n    \"r\": \"1.2\",\n    \"b\": true\n}";

static void
expect(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
       const void *st, const void *want, size_t want_size, const char *what) {
	asn_encode_to_new_buffer_result_t er =
		asn_encode_to_new_buffer(0, syntax, td, st);
	if(!er.buffer || er.result.encoded != (ssize_t)want_size
	   || memcmp(er.buffer, want, want_size)) {
		ssize_t i;
		fprintf(stderr, "%s %s: got %zd octets:", td->name, what,
			er.result.encoded);
		for(i = 0; er.buffer && i < er.result.encoded; i++)
			fprintf(stderr, " %02x", ((uint8_t *)er.buffer)[i]);
		fprintf(stderr, "\n");
		assert(0);
	}
	free(er.buffer);
}

static void *
decode(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
       const void *buf, size_t size, const char *what) {
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, syntax, td, &st, buf, size);
	if(rv.code != RC_OK || rv.consumed != size) {
		fprintf(stderr, "%s %s: decode rc=%d consumed=%zu of %zu\n",
			td->name, what, rv.code, rv.consumed, size);
		assert(0);
	}
	return st;
}

static void
decode_fails(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
             const char *text) {
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, syntax, td, &st, text, strlen(text));
	if(rv.code == RC_OK) {
		fprintf(stderr, "%s: %s decoded\n", td->name, text);
		assert(0);
	}
	ASN_STRUCT_FREE(*td, st);
}

static void
refuses(asn_TYPE_descriptor_t *td, const void *st, const char *what) {
	char buf[64];
	asn_enc_rval_t er = asn_encode_to_buffer(0, ATS_BASIC_XER, td, st, buf,
	                                         sizeof(buf));
	if(er.encoded != -1) {
		fprintf(stderr, "%s %s: encoded %zd\n", td->name, what, er.encoded);
		assert(0);
	}
}

static void
ctfail_count(const asn_TYPE_descriptor_t *td, const void *st, int want) {
	char err[128];
	size_t errlen = sizeof(err);
	int rc = asn_check_constraints(td, st, err, &errlen);
	if(rc != want) {
		fprintf(stderr, "%s: constraints rc=%d, want %d (%s)\n", td->name,
		        rc, want, err);
		assert(0);
	}
}

/* An empty value (no arcs) and a one-arc value both pass; no value fails. */
static void
check_constraints(asn_TYPE_descriptor_t *td, void *st) {
	asn_oid_arc_t one = 5;
	assert(RELATIVE_OID_set_arcs(st, &one, 0) == 0);
	ctfail_count(td, st, 0);
	assert(RELATIVE_OID_set_arcs(st, &one, 1) == 0);
	ctfail_count(td, st, 0);
	one = 0;
	assert(RELATIVE_OID_set_arcs(st, &one, 1) == 0);
	ctfail_count(td, st, 0);
	assert(RELATIVE_OID_set_arcs(st, &one, 0) == 0);
	ctfail_count(td, st, 0);
	/* a value never given */
	ASN_STRUCT_RESET(*td, st);
	ctfail_count(td, st, -1);
}

static void
is_empty(const RELATIVE_OID_t *r) {
	assert(r->buf && r->size == 0);
}

static void
check_roid(void) {
	asn_TYPE_descriptor_t *td = &asn_DEF_Roid;
	Roid_t r;
	Roid_t *out;
	static const char *const xers[] = {
		"<Roid></Roid>", "<Roid/>", "<Roid> </Roid>",
		"<Roid>\n</Roid>", "<Roid><!-- no arcs --></Roid>"
	};
	static const char *const jers[] = {
		"\"\"", " \"\" ", "\"\"\n"
	};
	size_t i;

	memset(&r, 0, sizeof(r));
	assert(RELATIVE_OID_set_arcs(&r, (const asn_oid_arc_t *)&r, 0) == 0);
	is_empty(&r);
	assert(RELATIVE_OID_get_arcs(&r, 0, 0) == 0);

	expect(td, ATS_DER, &r, roid_der, sizeof(roid_der), "DER");
	expect(td, ATS_UNALIGNED_BASIC_PER, &r, roid_per, sizeof(roid_per),
	       "UPER");
	expect(td, ATS_ALIGNED_BASIC_PER, &r, roid_per, sizeof(roid_per),
	       "APER");
	expect(td, ATS_BASIC_OER, &r, roid_per, sizeof(roid_per), "OER");
	refuses(td, &r, "XER");
	{
		char buf[64];
		asn_enc_rval_t jr = asn_encode_to_buffer(0, ATS_JER, td, &r, buf,
		                                         sizeof(buf));
		assert(jr.encoded == -1);
		jr = asn_encode_to_buffer(0, ATS_CANONICAL_XER, td, &r, buf,
		                          sizeof(buf));
		assert(jr.encoded == -1);
	}
	ctfail_count(td, &r, 0);

	out = decode(td, ATS_BER, roid_der, sizeof(roid_der), "BER");
	is_empty(out);
	ASN_STRUCT_FREE(*td, out);
	out = decode(td, ATS_UNALIGNED_BASIC_PER, roid_per, 1, "UPER");
	is_empty(out);
	ASN_STRUCT_FREE(*td, out);
	out = decode(td, ATS_ALIGNED_BASIC_PER, roid_per, 1, "APER");
	is_empty(out);
	ASN_STRUCT_FREE(*td, out);
	out = decode(td, ATS_BASIC_OER, roid_per, 1, "OER");
	is_empty(out);
	ASN_STRUCT_FREE(*td, out);
	for(i = 0; i < sizeof(xers) / sizeof(xers[0]); i++)
		decode_fails(td, ATS_BASIC_XER, xers[i]);
	for(i = 0; i < sizeof(jers) / sizeof(jers[0]); i++)
		decode_fails(td, ATS_JER, jers[i]);

	/* Something else is still refused. */
	decode_fails(td, ATS_BASIC_XER, "<Roid>1..2</Roid>");
	decode_fails(td, ATS_BASIC_XER, "<Roid>a</Roid>");
	decode_fails(td, ATS_JER, "\".\"");
	decode_fails(td, ATS_JER, "\"1.\"");
	decode_fails(td, ATS_JER, "\" \"");
	decode_fails(td, ATS_JER, "\"\"");
	decode_fails(td, ATS_JER, "null");

	ASN_STRUCT_RESET(*td, &r);
}

/* One arc: constraints hold, every codec round-trips (Roid, Roid2, Roidc). */
static void
check_one_arc(asn_TYPE_descriptor_t *td) {
	static const uint8_t der1[] = { 0x0d, 0x01, 0x05 };
	static const uint8_t per1[] = { 0x01, 0x05 };
	RELATIVE_OID_t r;
	RELATIVE_OID_t *out;
	asn_oid_arc_t arc = 5;
	asn_encode_to_new_buffer_result_t er;
	asn_dec_rval_t rv;
	enum asn_transfer_syntax syn[] = {
		ATS_BER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER,
		ATS_BASIC_OER, ATS_BASIC_XER, ATS_JER
	};
	size_t i;

	memset(&r, 0, sizeof(r));
	assert(RELATIVE_OID_set_arcs(&r, &arc, 1) == 0);
	check_constraints(td, &r);
	assert(RELATIVE_OID_set_arcs(&r, &arc, 1) == 0);
	expect(td, ATS_DER, &r, der1, sizeof(der1), "DER (5)");
	expect(td, ATS_UNALIGNED_BASIC_PER, &r, per1, sizeof(per1), "UPER (5)");
	expect(td, ATS_JER, &r, "\"5\"", 3, "JER (5)");
	for(i = 0; i < sizeof(syn) / sizeof(syn[0]); i++) {
		void *st = 0;
		er = asn_encode_to_new_buffer(0, syn[i] == ATS_BER ? ATS_DER : syn[i],
		                              td, &r);
		assert(er.buffer && er.result.encoded > 0);
		rv = asn_decode(0, syn[i], td, &st, er.buffer, er.result.encoded);
		if(rv.code != RC_OK) {
			fprintf(stderr, "%s: round trip %d fails\n", td->name, (int)i);
			assert(0);
		}
		out = st;
		assert(out->size == 1 && out->buf[0] == 5);
		ASN_STRUCT_FREE(*td, out);
		free(er.buffer);
	}
	ASN_STRUCT_RESET(*td, &r);
}

static void
check_rec(void) {
	asn_TYPE_descriptor_t *td = &asn_DEF_Rec;
	Rec_t rec;
	Rec_t *out;
	asn_oid_arc_t arcs[2] = { 1, 2 };
	const char xer2[] = "<Rec><a>5</a><r>1.2</r><b><true/></b></Rec>";
	size_t i;
	static const char *const xers[] = {
		"<Rec><a>5</a><r></r><b><true/></b></Rec>",
		"<Rec><a>5</a><r/><b><true/></b></Rec>"
	};
	static const char *const jers[] = {
		"{\"a\":5,\"r\":\"\",\"b\":true}",
		"{ \"b\" : true , \"r\" : \"\" , \"a\" : 5 }"
	};

	memset(&rec, 0, sizeof(rec));
	rec.a = 5;
	rec.b = 1;
	assert(RELATIVE_OID_set_arcs(&rec.r, arcs, 0) == 0);
	is_empty(&rec.r);

	expect(td, ATS_DER, &rec, rec_der, sizeof(rec_der), "DER");
	expect(td, ATS_UNALIGNED_BASIC_PER, &rec, rec_per, sizeof(rec_per),
	       "UPER");
	expect(td, ATS_ALIGNED_BASIC_PER, &rec, rec_per, sizeof(rec_per),
	       "APER");
	expect(td, ATS_BASIC_OER, &rec, rec_oer, sizeof(rec_oer), "OER");
	/* The member makes XER and JER fail; the check accepts the value. */
	refuses(td, &rec, "XER");
	{
		char buf[128];
		asn_enc_rval_t jr = asn_encode_to_buffer(0, ATS_JER, td, &rec, buf,
		                                         sizeof(buf));
		assert(jr.encoded == -1);
	}
	ctfail_count(td, &rec, 0);

	out = decode(td, ATS_BER, rec_der, sizeof(rec_der), "BER");
	is_empty(&out->r);
	assert(td->op->compare_struct(td, &rec, out) == 0);
	ASN_STRUCT_FREE(*td, out);
	out = decode(td, ATS_UNALIGNED_BASIC_PER, rec_per, sizeof(rec_per),
	             "UPER");
	assert(td->op->compare_struct(td, &rec, out) == 0);
	ASN_STRUCT_FREE(*td, out);
	out = decode(td, ATS_ALIGNED_BASIC_PER, rec_per, sizeof(rec_per),
	             "APER");
	assert(td->op->compare_struct(td, &rec, out) == 0);
	ASN_STRUCT_FREE(*td, out);
	out = decode(td, ATS_BASIC_OER, rec_oer, sizeof(rec_oer), "OER");
	assert(td->op->compare_struct(td, &rec, out) == 0);
	ASN_STRUCT_FREE(*td, out);
	for(i = 0; i < 2; i++) {
		decode_fails(td, ATS_BASIC_XER, xers[i]);
		decode_fails(td, ATS_JER, jers[i]);
	}

	/* The same member with two arcs, to see the neighbours stay in step. */
	assert(RELATIVE_OID_set_arcs(&rec.r, arcs, 2) == 0);
	expect(td, ATS_DER, &rec, rec2_der, sizeof(rec2_der), "DER (1.2)");
	expect(td, ATS_UNALIGNED_BASIC_PER, &rec, rec2_per, sizeof(rec2_per),
	       "UPER (1.2)");
	ctfail_count(td, &rec, 0);
	expect(td, ATS_CANONICAL_XER, &rec, xer2, strlen(xer2), "CXER (1.2)");
	expect(td, ATS_JER, &rec, rec2_jer, strlen(rec2_jer), "JER (1.2)");
	out = decode(td, ATS_BASIC_XER, xer2, strlen(xer2), "XER");
	assert(td->op->compare_struct(td, &rec, out) == 0);
	ASN_STRUCT_FREE(*td, out);
	out = decode(td, ATS_JER, rec2_jer, strlen(rec2_jer), "JER");
	assert(td->op->compare_struct(td, &rec, out) == 0);
	ASN_STRUCT_FREE(*td, out);
	ASN_STRUCT_RESET(*td, &rec);
}

/*
 * For comparison: an OBJECT IDENTIFIER has at least two arcs (X.680
 * 32.11), so the empty one is not read from XER or JER.
 */
static void
check_oid(void) {
	asn_TYPE_descriptor_t *td = &asn_DEF_Oid;
	decode_fails(td, ATS_BASIC_XER, "<Oid></Oid>");
	decode_fails(td, ATS_BASIC_XER, "<Oid/>");
	decode_fails(td, ATS_JER, "\"\"");
}

/* Derived and constrained types accept the empty value too. */
static void
check_derived(void) {
	asn_TYPE_descriptor_t *tds[2];
	size_t i;
	tds[0] = &asn_DEF_Roid2;
	tds[1] = &asn_DEF_Roidc;
	for(i = 0; i < 2; i++) {
		RELATIVE_OID_t r;
		memset(&r, 0, sizeof(r));
		assert(RELATIVE_OID_set_arcs(&r, (const asn_oid_arc_t *)&r, 0) == 0);
		ctfail_count(tds[i], &r, 0);
		refuses(tds[i], &r, "XER");
		expect(tds[i], ATS_DER, &r, roid_der, sizeof(roid_der), "DER");
		expect(tds[i], ATS_UNALIGNED_BASIC_PER, &r, roid_per,
		       sizeof(roid_per), "UPER");
		expect(tds[i], ATS_BASIC_OER, &r, roid_per, sizeof(roid_per), "OER");
		ASN_STRUCT_RESET(*tds[i], &r);
	}
}

int
main(void) {
	check_roid();
	check_one_arc(&asn_DEF_Roid);
	check_one_arc(&asn_DEF_Roid2);
	check_one_arc(&asn_DEF_Roidc);
	check_derived();
	check_rec();
	check_oid();
	return 0;
}
