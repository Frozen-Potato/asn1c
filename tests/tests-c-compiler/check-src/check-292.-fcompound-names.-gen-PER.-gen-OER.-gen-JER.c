/*
 * An extension addition group whose components are all OPTIONAL or DEFAULT
 * (see 292-ext-group-all-default-open-type-fill-OK.asn1) and are all absent
 * or equal to their defaults is the same value as an absent group (X.680
 * 25.12, 25.13). Canonical OER encodes it absent (X.696 16.5.3, 31.9), as
 * PER does (X.691 19.5, 19.9); canonical XER writes the defaults of an
 * absent group (X.693 9.5, 9.6.3); both compare equal (it was a present
 * group of empty encoding, a different value). A group with a mandatory
 * component is unchanged. Also the random fill of a SEQUENCE or SET with an
 * open type member, which called a missing function.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <S.h>
#include <Sm.h>
#include <So.h>
#include <Sg.h>
#include <T.h>
#include <Tm.h>
#include <Ot.h>
#include <Oo.h>
#include <Os.h>
#include <Ox.h>
#include <Ob.h>
#include <Og.h>

static void *
from_xer(const asn_TYPE_descriptor_t *td, const char *xml) {
	void *st = 0;
	asn_dec_rval_t rv =
		asn_decode(0, ATS_BASIC_XER, td, &st, xml, strlen(xml));
	if(rv.code != RC_OK) {
		fprintf(stderr, "%s: %s: cannot decode\n", td->name, xml);
		abort();
	}
	return st;
}

static void
hex(char *out, const void *buf, size_t len) {
	static const char d[] = "0123456789ABCDEF";
	const uint8_t *p = (const uint8_t *)buf;
	size_t i;
	for(i = 0; i < len; i++) {
		out[2 * i] = d[p[i] >> 4];
		out[2 * i + 1] = d[p[i] & 15];
	}
	out[2 * len] = 0;
}

/* The encoding of st in syn is exactly want (hex, or the XML text) */
static void
bytes_are(enum asn_transfer_syntax syn, const asn_TYPE_descriptor_t *td,
          const void *st, const char *want) {
	asn_encode_to_new_buffer_result_t r =
		asn_encode_to_new_buffer(0, syn, td, st);
	char got[512];
	int is_text = syn == ATS_CANONICAL_XER;
	assert(r.buffer && r.result.encoded >= 0 && r.result.encoded < 250);
	if(is_text) {
		memcpy(got, r.buffer, (size_t)r.result.encoded);
		got[r.result.encoded] = 0;
	} else {
		hex(got, r.buffer, (size_t)r.result.encoded);
	}
	if(strcmp(got, want)) {
		fprintf(stderr, "%s: syntax %d: got %s, want %s\n", td->name,
			(int)syn, got, want);
		abort();
	}
	free(r.buffer);
}

/* every syntax decodes the bytes of st back to a value equal to st */
static void
round_trips(const asn_TYPE_descriptor_t *td, const void *st) {
	static const enum asn_transfer_syntax syns[] = {
		ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER,
		ATS_UNALIGNED_BASIC_PER, ATS_UNALIGNED_CANONICAL_PER,
		ATS_ALIGNED_BASIC_PER, ATS_ALIGNED_CANONICAL_PER, ATS_BASIC_OER,
		ATS_CANONICAL_OER
	};
	size_t i;
	for(i = 0; i < sizeof(syns) / sizeof(syns[0]); i++) {
		asn_encode_to_new_buffer_result_t r =
			asn_encode_to_new_buffer(0, syns[i], td, st);
		void *back = 0;
		asn_dec_rval_t rv;
		assert(r.buffer && r.result.encoded > 0);
		rv = asn_decode(0, syns[i], td, &back, r.buffer,
				(size_t)r.result.encoded);
		if(rv.code != RC_OK) {
			fprintf(stderr, "%s: syntax %d: cannot decode\n",
				td->name, (int)syns[i]);
			abort();
		}
		if(td->op->compare_struct(td, st, back) != 0
		   || td->op->compare_struct(td, back, st) != 0) {
			fprintf(stderr, "%s: syntax %d: decoded value differs\n",
				td->name, (int)syns[i]);
			abort();
		}
		ASN_STRUCT_FREE(*td, back);
		free(r.buffer);
	}
}

/*
 * One value, as XER: the bytes of canonical OER, aligned and unaligned
 * canonical PER and DER, and the canonical XER text.
 */
static void
value(const asn_TYPE_descriptor_t *td, const char *xml, const char *coer,
      const char *uper, const char *aper, const char *der, const char *cxer) {
	void *st = from_xer(td, xml);
	bytes_are(ATS_CANONICAL_OER, td, st, coer);
	bytes_are(ATS_UNALIGNED_CANONICAL_PER, td, st, uper);
	bytes_are(ATS_ALIGNED_CANONICAL_PER, td, st, aper);
	bytes_are(ATS_DER, td, st, der);
	bytes_are(ATS_CANONICAL_XER, td, st, cxer);
	round_trips(td, st);
	ASN_STRUCT_FREE(*td, st);
}

/* two documents that are the same value: equal, every codec but BASIC the same */
static void
same_value(const asn_TYPE_descriptor_t *td, const char *xa, const char *xb) {
	static const enum asn_transfer_syntax syns[] = {
		ATS_DER, ATS_CANONICAL_XER, ATS_UNALIGNED_CANONICAL_PER,
		ATS_ALIGNED_CANONICAL_PER, ATS_CANONICAL_OER, ATS_BASIC_OER,
		ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER
	};
	size_t i;
	void *a = from_xer(td, xa);
	void *b = from_xer(td, xb);
	assert(td->op->compare_struct(td, a, b) == 0);
	assert(td->op->compare_struct(td, b, a) == 0);
	for(i = 0; i < sizeof(syns) / sizeof(syns[0]); i++) {
		asn_encode_to_new_buffer_result_t ra =
			asn_encode_to_new_buffer(0, syns[i], td, a);
		asn_encode_to_new_buffer_result_t rb =
			asn_encode_to_new_buffer(0, syns[i], td, b);
		assert(ra.buffer && rb.buffer);
		if(ra.result.encoded != rb.result.encoded
		   || memcmp(ra.buffer, rb.buffer, (size_t)ra.result.encoded)) {
			fprintf(stderr, "%s: syntax %d: bytes differ\n", td->name,
				(int)syns[i]);
			abort();
		}
		free(ra.buffer);
		free(rb.buffer);
	}
	ASN_STRUCT_FREE(*td, a);
	ASN_STRUCT_FREE(*td, b);
}

/*
 * The bytes written by the encoder before this fix for an all-default group
 * (a present group with an empty body) still decode, to a group of
 * defaults that compares equal to the absent one.
 */
static void
old_bytes(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syn,
          const char *hexstr, const char *xml_absent) {
	uint8_t buf[64];
	size_t n = strlen(hexstr) / 2, i;
	void *back = 0, *a = from_xer(td, xml_absent);
	asn_dec_rval_t rv;
	for(i = 0; i < n; i++) {
		unsigned v;
		sscanf(hexstr + 2 * i, "%2x", &v);
		buf[i] = (uint8_t)v;
	}
	rv = asn_decode(0, syn, td, &back, buf, n);
	assert(rv.code == RC_OK);
	assert(td->op->compare_struct(td, a, back) == 0);
	assert(td->op->compare_struct(td, back, a) == 0);
	ASN_STRUCT_FREE(*td, back);
	ASN_STRUCT_FREE(*td, a);
}

/* Random fill: no crash, a value that checks and round-trips */
static size_t
fill(const asn_TYPE_descriptor_t *td, int n) {
	size_t ok = 0;
	int k;
	for(k = 0; k < n; k++) {
		void *st = 0;
		char errbuf[256];
		size_t errlen = sizeof(errbuf);
		if(asn_random_fill(td, &st, 16) != 0) {
			assert(st == 0);
			continue;
		}
		assert(st);
		if(asn_check_constraints(td, st, errbuf, &errlen) != 0) {
			fprintf(stderr, "%s: random value fails: %s\n",
				td->name, errbuf);
			abort();
		}
		round_trips(td, st);
		ASN_STRUCT_FREE(*td, st);
		ok++;
	}
	return ok;
}

int
main(void) {
	/* a=5, i=7, b=TRUE: the group is the absent one */
	value(&asn_DEF_S, "<S><a>5</a><i>7</i><b><true/></b></S>",
	      "000105", "008280", "000105", "3003800105",
	      "<S><a>5</a><i>7</i><b><true/></b></S>");
	value(&asn_DEF_S, "<S><a>5</a></S>", "000105", "008280", "000105",
	      "3003800105", "<S><a>5</a><i>7</i><b><true/></b></S>");
	/* not all defaults: the group is present, as it was */
	value(&asn_DEF_S, "<S><a>5</a><i>8</i></S>", "80010502078003800108",
	      "80828081C0210000", "8001050103800108", "3006800105810108",
	      "<S><a>5</a><i>8</i><b><true/></b></S>");
	value(&asn_DEF_S, "<S><a>5</a><i>7</i><b><false/></b></S>",
	      "800105020780024000", "80828080A000", "800105010140",
	      "3006800105820100", "<S><a>5</a><i>7</i><b><false/></b></S>");
	same_value(&asn_DEF_S, "<S><a>5</a></S>",
		   "<S><a>5</a><i>7</i><b><true/></b></S>");
	/* a group with a mandatory component is never absent: unchanged */
	value(&asn_DEF_Sm, "<Sm><a>5</a><i>7</i><b><true/></b></Sm>", "8001050207800200FF", "80828080A000", "800105010140", "30068001058201FF",
	      "<Sm><a>5</a><i>7</i><b><true/></b></Sm>");
	/* OPTIONAL and DEFAULT components */
	value(&asn_DEF_So, "<So><a>5</a></So>", "000105", "008280", "000105", "3003800105", "<So><a>5</a><b><true/></b></So>");
	value(&asn_DEF_So, "<So><a>5</a><b><true/></b></So>", "000105", "008280", "000105", "3003800105", "<So><a>5</a><b><true/></b></So>");
	value(&asn_DEF_So, "<So><a>5</a><i>9</i></So>", "80010502078003800109", "80828081C0212000", "8001050103800109", "3006800105810109", "<So><a>5</a><i>9</i><b><true/></b></So>");
	same_value(&asn_DEF_So, "<So><a>5</a></So>",
		   "<So><a>5</a><b><true/></b></So>");
	/* a root DEFAULT, two groups */
	value(&asn_DEF_Sg, "<Sg><a>5</a></Sg>", "000105", "004140", "000105", "3003800105", "<Sg><a>5</a><c>3</c><i>7</i><b><true/></b></Sg>");
	value(&asn_DEF_Sg, "<Sg><a>5</a><c>3</c><i>7</i><b><true/></b></Sg>", "000105", "004140", "000105", "3003800105", "<Sg><a>5</a><c>3</c><i>7</i><b><true/></b></Sg>");
	value(&asn_DEF_Sg, "<Sg><a>5</a><i>7</i><b><false/></b></Sg>", "800105020640028000", "804140A03000", "80010502800180", "3006800105830100", "<Sg><a>5</a><c>3</c><i>7</i><b><false/></b></Sg>");
	value(&asn_DEF_Sg, "<Sg><a>5</a><b><true/></b><d>1</d></Sg>", "80010502064003400101", "804140A068080800", "800105028003400101", "3006800105840101", "<Sg><a>5</a><c>3</c><i>7</i><b><true/></b><d>1</d></Sg>");
	same_value(&asn_DEF_Sg, "<Sg><a>5</a></Sg>",
		   "<Sg><a>5</a><c>3</c><i>7</i><b><true/></b></Sg>");
	/* the same for a SET */
	value(&asn_DEF_T, "<T><a>5</a></T>", "000105", "008280", "000105", "3103800105", "<T><a>5</a><i>7</i><b><true/></b></T>");
	value(&asn_DEF_T, "<T><a>5</a><i>7</i><b><true/></b></T>", "000105", "008280", "000105", "3103800105", "<T><a>5</a><i>7</i><b><true/></b></T>");
	value(&asn_DEF_T, "<T><a>5</a><i>8</i></T>", "80010502078003800108", "80828081C0210000", "8001050103800108", "3106800105810108", "<T><a>5</a><i>8</i><b><true/></b></T>");
	same_value(&asn_DEF_T, "<T><a>5</a></T>",
		   "<T><a>5</a><i>7</i><b><true/></b></T>");
	value(&asn_DEF_Tm, "<Tm><a>5</a><i>7</i><b><true/></b></Tm>", "8001050207800200FF", "80828080A000", "800105010140", "31068001058201FF", "<Tm><a>5</a><i>7</i><b><true/></b></Tm>");

	same_value(&asn_DEF_S, "<S><a>5</a><b><true/></b></S>",
		   "<S><a>5</a><i>7</i></S>");
	old_bytes(&asn_DEF_S, ATS_CANONICAL_OER, "8001050207800100",
		  "<S><a>5</a></S>");
	old_bytes(&asn_DEF_S, ATS_UNALIGNED_BASIC_PER, "808280808000",
		  "<S><a>5</a></S>");
	old_bytes(&asn_DEF_S, ATS_ALIGNED_BASIC_PER, "800105010100",
		  "<S><a>5</a></S>");

	/*
	 * Random fill of a SEQUENCE or SET with an open type member: the id
	 * picks a row of the set, and the member is of its type (the call
	 * of a missing function crashed).
	 */
	assert(fill(&asn_DEF_Ot, 200) == 200);
	assert(fill(&asn_DEF_Oo, 200) == 200);
	assert(fill(&asn_DEF_Os, 200) == 200);
	assert(fill(&asn_DEF_Ob, 200) == 200);
	/* ids 1..1000, two rows: the id is drawn again, a value or none */
	assert(fill(&asn_DEF_Ox, 400) > 0);
	/* the open type in a group, its id outside: absent */
	assert(fill(&asn_DEF_Og, 200) > 0);
	assert(fill(&asn_DEF_S, 100) == 100);
	assert(fill(&asn_DEF_T, 100) == 100);
	assert(fill(&asn_DEF_Sg, 100) == 100);
	{
		/* an OPTIONAL member is filled at times, and left absent at times */
		size_t with = 0, without = 0, k;
		for(k = 0; k < 200; k++) {
			Oo_t *o = 0;
			assert(asn_random_fill(&asn_DEF_Oo, (void **)&o, 16) == 0);
			if(o->val) with++; else without++;
			ASN_STRUCT_FREE(asn_DEF_Oo, o);
		}
		assert(with > 0 && without > 0);
	}

	printf("OK\n");
	return 0;
}
