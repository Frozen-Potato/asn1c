/*
 * An open type that is an alternative of a CHOICE, selected by a component
 * outside the CHOICE (X.682 10.9, 10.14; see
 * 284-open-type-choice-alt-OK.asn1). The values are read from JSON (the
 * identifier 2 selects INTEGER 77, 1 selects BOOLEAN true), written and read
 * again in every codec, and compared by their JSON text and their second
 * encoding. The identifier is before the CHOICE, after it, in an enclosing
 * SEQUENCE or SET, and the CHOICE is OPTIONAL, an extension addition, in a
 * [[ ]] group, an alternative of another CHOICE, the element of a list, and
 * the open type alternative is in the root or an addition of its CHOICE.
 * The bytes of a few values are compared with the encodings of X.690, X.691
 * and X.696. An identifier that does not select the type of the value, an
 * identifier the closed set does not have, and an open type with no
 * identifier (X.682 10.18) are refused by the decoders, the constraint
 * check and the encoders.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <AltFirst.h>
#include <AltLast.h>
#include <AltAfter.h>
#include <AltSet.h>
#include <AltUp.h>
#include <AltDot.h>
#include <AltOpt.h>
#include <AltExt.h>
#include <AltExtLate.h>
#include <AltGrp.h>
#include <AltCExt.h>
#include <AltCRoot.h>
#include <AltNest.h>
#include <AltList.h>
#include <AltSetOf.h>

struct ops {
	const char *name;
	asn_TYPE_descriptor_t *td;
	const char *j1;	/* id 1, BOOLEAN true */
	const char *j2;	/* id 2, INTEGER 77 */
	const char *j3;	/* the other alternative (or nothing) */
	const char *bad;	/* id 1 with INTEGER 77 */
};

#define ROW(T, A, B, C, D) { #T, &asn_DEF_##T, A, B, C, D }
static const struct ops all_ops[] = {
	ROW(AltFirst, "{\"id\":1,\"c\":{\"v\":true}}",
	    "{\"id\":2,\"c\":{\"v\":77}}", "{\"id\":2,\"c\":{\"o\":false}}",
	    "{\"id\":1,\"c\":{\"v\":77}}"),
	ROW(AltLast, "{\"id\":1,\"c\":{\"v\":true}}",
	    "{\"id\":2,\"c\":{\"v\":77}}", "{\"id\":1,\"c\":{\"o\":true}}",
	    "{\"id\":1,\"c\":{\"v\":77}}"),
	ROW(AltAfter, "{\"c\":{\"v\":true},\"id\":1}",
	    "{\"c\":{\"v\":77},\"id\":2}", "{\"c\":{\"o\":true},\"id\":1}",
	    "{\"c\":{\"v\":77},\"id\":1}"),
	ROW(AltSet, "{\"c\":{\"v\":true},\"id\":1}",
	    "{\"id\":2,\"c\":{\"v\":77}}", "{\"c\":{\"o\":true},\"id\":2}",
	    "{\"c\":{\"v\":77},\"id\":1}"),
	ROW(AltUp, "{\"id\":1,\"s\":{\"c\":{\"v\":true}}}",
	    "{\"id\":2,\"s\":{\"c\":{\"v\":77}}}",
	    "{\"id\":2,\"s\":{\"c\":{\"o\":true}}}",
	    "{\"id\":1,\"s\":{\"c\":{\"v\":77}}}"),
	ROW(AltDot, "{\"s\":{\"id\":1,\"c\":{\"v\":true}}}",
	    "{\"s\":{\"id\":2,\"c\":{\"v\":77}}}",
	    "{\"s\":{\"id\":2,\"c\":{\"o\":true}}}",
	    "{\"s\":{\"id\":1,\"c\":{\"v\":77}}}"),
	ROW(AltOpt, "{\"id\":1,\"c\":{\"v\":true}}",
	    "{\"id\":2,\"c\":{\"v\":77}}", "{\"c\":{\"o\":true}}",
	    "{\"id\":1,\"c\":{\"v\":77}}"),
	ROW(AltExt, "{\"id\":1,\"c\":{\"v\":true}}",
	    "{\"id\":2,\"c\":{\"v\":77}}", "{\"id\":2,\"c\":{\"o\":true}}",
	    "{\"id\":1,\"c\":{\"v\":77}}"),
	ROW(AltExtLate, "{\"b\":true,\"c\":{\"v\":true},\"id\":1}",
	    "{\"b\":false,\"c\":{\"v\":77},\"id\":2}",
	    "{\"b\":true,\"c\":{\"o\":true},\"id\":2}",
	    "{\"b\":true,\"c\":{\"v\":77},\"id\":1}"),
	ROW(AltGrp, "{\"id\":1,\"c\":{\"v\":true}}",
	    "{\"id\":2,\"c\":{\"v\":77}}", "{\"id\":2,\"c\":{\"o\":true}}",
	    "{\"id\":1,\"c\":{\"v\":77}}"),
	ROW(AltCExt, "{\"id\":1,\"c\":{\"v\":true}}",
	    "{\"id\":2,\"c\":{\"v\":77}}", "{\"id\":2,\"c\":{\"o\":true}}",
	    "{\"id\":1,\"c\":{\"v\":77}}"),
	ROW(AltCRoot, "{\"id\":1,\"c\":{\"v\":true}}",
	    "{\"id\":2,\"c\":{\"v\":77}}", "{\"id\":2,\"c\":{\"p\":null}}",
	    "{\"id\":1,\"c\":{\"v\":77}}"),
	ROW(AltNest, "{\"id\":1,\"c\":{\"n\":{\"v\":true}}}",
	    "{\"id\":2,\"c\":{\"n\":{\"v\":77}}}", "{\"id\":2,\"c\":{\"p\":null}}",
	    "{\"id\":1,\"c\":{\"n\":{\"v\":77}}}"),
	ROW(AltList, "{\"id\":1,\"l\":[{\"v\":true},{\"o\":false},{\"v\":false}]}",
	    "{\"id\":2,\"l\":[{\"v\":77},{\"v\":5}]}",
	    "{\"id\":2,\"l\":[{\"o\":true}]}",
	    "{\"id\":1,\"l\":[{\"v\":true},{\"v\":5}]}"),
	/* the elements are in the order the encodings sort a SET OF in */
	ROW(AltSetOf, "{\"l\":[{\"v\":false},{\"v\":true}],\"id\":1}",
	    "{\"l\":[{\"v\":5},{\"v\":77}],\"id\":2}",
	    "{\"l\":[{\"o\":true}],\"id\":2}",
	    "{\"l\":[{\"v\":true},{\"v\":5}],\"id\":1}"),
};
#define NOPS (sizeof(all_ops) / sizeof(all_ops[0]))

static const enum asn_transfer_syntax all_syntaxes[] = {
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
	ATS_DER, ATS_BER, ATS_BASIC_XER, ATS_JER, ATS_JER_MINIFIED
};
#define NALL (sizeof(all_syntaxes) / sizeof(all_syntaxes[0]))

static void *
from_json(const struct ops *o, const char *json) {
	void *st = 0;
	asn_dec_rval_t rv =
	    asn_decode(0, ATS_JER, o->td, &st, json, strlen(json));
	if(rv.code != RC_OK) {
		ASN_STRUCT_FREE(*o->td, st);
		return 0;
	}
	return st;
}

static int
check_ok(const asn_TYPE_descriptor_t *td, const void *st) {
	char err[200];
	size_t errlen = sizeof(err);
	return asn_check_constraints(td, st, err, &errlen) == 0;
}

static void
roundtrip(const struct ops *o, const char *json) {
	size_t s;
	void *st = from_json(o, json);
	asn_encode_to_new_buffer_result_t ref;
	if(!st) {
		fprintf(stderr, "%s: JSON decoder failed: %s\n", o->name, json);
		assert(0);
	}
	assert(check_ok(o->td, st));
	ref = asn_encode_to_new_buffer(0, ATS_JER_MINIFIED, o->td, st);
	assert(ref.buffer && ref.result.encoded > 0);
	for(s = 0; s < NALL; s++) {
		asn_encode_to_new_buffer_result_t er, e2, e3;
		void *back = 0;
		asn_dec_rval_t rv;
		er = asn_encode_to_new_buffer(0, all_syntaxes[s], o->td, st);
		if(!er.buffer || er.result.encoded <= 0) {
			fprintf(stderr, "%s: encoder failed (syntax %d): %s\n", o->name,
			        (int)all_syntaxes[s], json);
			assert(0);
		}
		rv = asn_decode(0, all_syntaxes[s], o->td, &back, er.buffer,
		                er.result.encoded);
		if(rv.code != RC_OK) {
			fprintf(stderr, "%s: decoder failed (syntax %d): %s\n", o->name,
			        (int)all_syntaxes[s], json);
			assert(0);
		}
		assert(check_ok(o->td, back));
		assert(o->td->op->compare_struct(o->td, st, back) == 0);
		e2 = asn_encode_to_new_buffer(0, ATS_JER_MINIFIED, o->td, back);
		if(!e2.buffer || e2.result.encoded != ref.result.encoded
		   || memcmp(e2.buffer, ref.buffer, (size_t)ref.result.encoded)) {
			fprintf(stderr, "%s: syntax %d changed the value: %s -> %.*s\n",
			        o->name, (int)all_syntaxes[s], (const char *)ref.buffer,
			        e2.buffer ? (int)e2.result.encoded : 0,
			        e2.buffer ? (const char *)e2.buffer : "");
		}
		assert(e2.buffer && e2.result.encoded == ref.result.encoded
		       && memcmp(e2.buffer, ref.buffer, (size_t)ref.result.encoded)
		              == 0);
		e3 = asn_encode_to_new_buffer(0, all_syntaxes[s], o->td, back);
		assert(e3.buffer && e3.result.encoded == er.result.encoded
		       && memcmp(e3.buffer, er.buffer, (size_t)er.result.encoded)
		              == 0);
		free(e2.buffer);
		free(e3.buffer);
		free(er.buffer);
		ASN_STRUCT_FREE(*o->td, back);
	}
	free(ref.buffer);
	ASN_STRUCT_FREE(*o->td, st);
}

/* the identifier selects BOOLEAN, the value is INTEGER 77 */
static void
refused(const struct ops *o) {
	void *st = from_json(o, o->bad);
	void *back = 0;
	asn_encode_to_new_buffer_result_t er;
	char *p, *q;
	asn_dec_rval_t rv;
	size_t len;

	assert(!st);

	/* The XER of the valid value with the identifier 2 changed to 1 */
	st = from_json(o, o->j2);
	assert(st);
	er = asn_encode_to_new_buffer(0, ATS_BASIC_XER, o->td, st);
	assert(er.buffer);
	len = (size_t)er.result.encoded;
	p = (char *)er.buffer;
	q = strstr(p, "<id>2</id>");
	assert(q);
	q[4] = '1';
	rv = asn_decode(0, ATS_BASIC_XER, o->td, &back, p, len);
	assert(rv.code != RC_OK);
	ASN_STRUCT_FREE(*o->td, back);
	free(er.buffer);
	ASN_STRUCT_FREE(*o->td, st);
}

/* the bytes of a value, and that they decode to the same value */
static void
bytes(const struct ops *o, enum asn_transfer_syntax syntax, const char *json,
      const uint8_t *want, size_t want_len) {
	void *st = from_json(o, json);
	void *back = 0;
	asn_encode_to_new_buffer_result_t er;
	asn_dec_rval_t rv;

	assert(st);
	er = asn_encode_to_new_buffer(0, syntax, o->td, st);
	if(!er.buffer || (size_t)er.result.encoded != want_len
	   || memcmp(er.buffer, want, want_len) != 0) {
		size_t i;
		fprintf(stderr, "%s syntax %d: got", o->name, (int)syntax);
		for(i = 0; er.buffer && i < (size_t)er.result.encoded; i++)
			fprintf(stderr, " %02x", ((const uint8_t *)er.buffer)[i]);
		fprintf(stderr, "\n");
		assert(0);
	}
	rv = asn_decode(0, syntax, o->td, &back, want, want_len);
	assert(rv.code == RC_OK);
	assert(o->td->op->compare_struct(o->td, st, back) == 0);
	free(er.buffer);
	ASN_STRUCT_FREE(*o->td, back);
	ASN_STRUCT_FREE(*o->td, st);
}

static void
wire(void) {
	const struct ops *f = &all_ops[0];	/* AltFirst */
	const struct ops *a = &all_ops[2];	/* AltAfter */
	/* SEQUENCE { [0] id 1, [1] EXPLICIT CHOICE { [0] EXPLICIT BOOLEAN TRUE } } */
	static const uint8_t der_f1[] = {0x30, 0x0a, 0x80, 0x01, 0x01, 0xa1,
	                                 0x05, 0xa0, 0x03, 0x01, 0x01, 0xff};
	/* id 2, INTEGER 77 */
	static const uint8_t der_f2[] = {0x30, 0x0a, 0x80, 0x01, 0x02, 0xa1,
	                                 0x05, 0xa0, 0x03, 0x02, 0x01, 0x4d};
	/* the other alternative o ([1] IMPLICIT BOOLEAN) */
	static const uint8_t der_f3[] = {0x30, 0x08, 0x80, 0x01, 0x02, 0xa1,
	                                 0x03, 0x81, 0x01, 0x00};
	/* the id after the CHOICE */
	static const uint8_t der_a1[] = {0x30, 0x0a, 0xa0, 0x05, 0xa0, 0x03,
	                                 0x01, 0x01, 0xff, 0x81, 0x01, 0x01};
	/* UPER: id (8 bits), the index (1 bit), the open type (length 1, TRUE) */
	static const uint8_t uper_f1[] = {0x01, 0x00, 0xc0, 0x00};
	/* OER: id, the tag of the alternative, the open type (length, value) */
	static const uint8_t oer_f1[] = {0x01, 0x80, 0x01, 0xff};
	static const uint8_t oer_f2[] = {0x02, 0x80, 0x01, 0x4d};

	bytes(f, ATS_DER, f->j1, der_f1, sizeof(der_f1));
	bytes(f, ATS_BER, f->j1, der_f1, sizeof(der_f1));
	bytes(f, ATS_DER, f->j2, der_f2, sizeof(der_f2));
	bytes(f, ATS_DER, f->j3, der_f3, sizeof(der_f3));
	bytes(a, ATS_DER, a->j1, der_a1, sizeof(der_a1));
	bytes(f, ATS_UNALIGNED_BASIC_PER, f->j1, uper_f1, sizeof(uper_f1));
	bytes(f, ATS_BASIC_OER, f->j1, oer_f1, sizeof(oer_f1));
	bytes(f, ATS_BASIC_OER, f->j2, oer_f2, sizeof(oer_f2));
}

/* BER with the id after the CHOICE, indefinite lengths, a long form length */
static void
ber_forms(void) {
	const struct ops *a = &all_ops[2];	/* AltAfter */
	static const uint8_t ber_ind[] = {0x30, 0x80, 0xa0, 0x80, 0xa0, 0x80,
	                                  0x01, 0x01, 0xff, 0x00, 0x00, 0x00,
	                                  0x00, 0x81, 0x01, 0x01, 0x00, 0x00};
	static const uint8_t ber_long[] = {0x30, 0x81, 0x0b, 0xa0, 0x81, 0x05,
	                                   0xa0, 0x03, 0x01, 0x01, 0xff, 0x81,
	                                   0x01, 0x01};
	static const uint8_t ber_badid[] = {0x30, 0x0a, 0xa0, 0x05, 0xa0, 0x03,
	                                    0x02, 0x01, 0x4d, 0x81, 0x01, 0x01};
	static const uint8_t ber_noid[] = {0x30, 0x07, 0xa0, 0x05, 0xa0, 0x03,
	                                   0x01, 0x01, 0xff};
	const uint8_t *vec[2];
	size_t lens[2], i;
	void *st = 0;
	asn_dec_rval_t rv;

	vec[0] = ber_ind;
	lens[0] = sizeof(ber_ind);
	vec[1] = ber_long;
	lens[1] = sizeof(ber_long);
	for(i = 0; i < 2; i++) {
		void *want = from_json(a, a->j1);
		st = 0;
		rv = asn_decode(0, ATS_BER, a->td, &st, vec[i], lens[i]);
		assert(rv.code == RC_OK);
		assert(check_ok(a->td, st));
		assert(a->td->op->compare_struct(a->td, st, want) == 0);
		ASN_STRUCT_FREE(*a->td, st);
		ASN_STRUCT_FREE(*a->td, want);
	}
	/* the id 1 selects BOOLEAN, the value is an INTEGER */
	st = 0;
	rv = asn_decode(0, ATS_BER, a->td, &st, ber_badid, sizeof(ber_badid));
	assert(rv.code != RC_OK);
	ASN_STRUCT_FREE(*a->td, st);
	/* an open type with no id: nothing selects its type */
	st = 0;
	rv = asn_decode(0, ATS_BER, a->td, &st, ber_noid, sizeof(ber_noid));
	assert(rv.code != RC_OK);
	ASN_STRUCT_FREE(*a->td, st);
}

/* an id the closed set does not have, and no id (X.682 10.18) */
static void
ids(void) {
	char err[200];
	size_t errlen;
	{
		/* AltFirst: id 3 is not in the set */
		static const char j[] = "{\"id\":3,\"c\":{\"o\":true}}";
		static const char j2[] = "{\"id\":3,\"c\":{\"v\":true}}";
		void *st = 0;
		asn_dec_rval_t rv =
		    asn_decode(0, ATS_JER, &asn_DEF_AltFirst, &st, j, strlen(j) + 0);
		if(rv.code == RC_OK) {
			/* decoded as a value of the id's type: the constraint check
			 * refuses it (X.681 12.8) */
			assert(!check_ok(&asn_DEF_AltFirst, st));
		}
		ASN_STRUCT_FREE(asn_DEF_AltFirst, st);
		st = 0;
		rv = asn_decode(0, ATS_JER, &asn_DEF_AltFirst, &st, j2, strlen(j2));
		assert(rv.code != RC_OK);
		ASN_STRUCT_FREE(asn_DEF_AltFirst, st);
	}
	{
		/* AltOpt: the open type present, its id absent */
		AltOpt_t *st = (AltOpt_t *)from_json(&all_ops[6], all_ops[6].j1);
		asn_encode_to_new_buffer_result_t er;
		size_t s;
		assert(st && st->id && st->c);
		assert(check_ok(&asn_DEF_AltOpt, st));
		FREEMEM(st->id);
		st->id = 0;
		errlen = sizeof(err);
		assert(asn_check_constraints(&asn_DEF_AltOpt, st, err, &errlen) != 0);
		/* the encoders do not write a value the id does not select */
		er = asn_encode_to_new_buffer(0, ATS_JER, &asn_DEF_AltOpt, st);
		assert(!er.buffer || er.result.encoded < 0);
		free(er.buffer);
		(void)s;
		ASN_STRUCT_FREE(asn_DEF_AltOpt, st);
		/* the same in the JSON text */
		{
			static const char j[] = "{\"c\":{\"v\":true}}";
			void *st2 = 0;
			asn_dec_rval_t rv =
			    asn_decode(0, ATS_JER, &asn_DEF_AltOpt, &st2, j, strlen(j));
			assert(rv.code != RC_OK);
			ASN_STRUCT_FREE(asn_DEF_AltOpt, st2);
		}
	}
	{
		/* AltFirst: the id changed to one that selects another type */
		AltFirst_t *st = (AltFirst_t *)from_json(&all_ops[0], all_ops[0].j2);
		assert(st && check_ok(&asn_DEF_AltFirst, st));
		st->id = 1;
		errlen = sizeof(err);
		assert(asn_check_constraints(&asn_DEF_AltFirst, st, err, &errlen)
		       != 0);
		st->id = 2;
		assert(check_ok(&asn_DEF_AltFirst, st));
		st->id = 3;
		errlen = sizeof(err);
		assert(asn_check_constraints(&asn_DEF_AltFirst, st, err, &errlen)
		       != 0);
		ASN_STRUCT_FREE(asn_DEF_AltFirst, st);
	}
	{
		/* a CHOICE in a list: the id of the list's SEQUENCE selects */
		AltList_t *st = (AltList_t *)from_json(&all_ops[13], all_ops[13].j2);
		assert(st && check_ok(&asn_DEF_AltList, st));
		st->id = 1;
		errlen = sizeof(err);
		assert(asn_check_constraints(&asn_DEF_AltList, st, err, &errlen)
		       != 0);
		ASN_STRUCT_FREE(asn_DEF_AltList, st);
	}
}

int
main(void) {
	size_t i;
	for(i = 0; i < NOPS; i++) {
		const struct ops *o = &all_ops[i];
		roundtrip(o, o->j1);
		roundtrip(o, o->j2);
		roundtrip(o, o->j3);
		refused(o);
	}
	roundtrip(&all_ops[6], "{}");	/* AltOpt: nothing at all */
	wire();
	ber_forms();
	ids();
	printf("Ok\n");
	return 0;
}
