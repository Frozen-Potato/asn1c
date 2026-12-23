#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <T.h>
#include <S.h>
#include <A.h>
#include <Ch.h>
#include <Outer.h>
#include <R.h>
#include <Tagged.h>
#include <Implied.h>

/*
 * INSTANCE OF (KNOWN-ISSUES row 558) as its associated SEQUENCE (X.681 C.7,
 * X.690 8.16.1, X.682 A.2). The bytes were worked out from X.690, X.691 and
 * X.696 for that sequence with the UNIVERSAL 8 tag.
 */

enum codec { DER, UPER, APER, OER, XER, JER, NCODECS };
static const enum asn_transfer_syntax syntax[NCODECS] = {
	ATS_DER, ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
	ATS_CANONICAL_OER, ATS_CANONICAL_XER, ATS_JER_MINIFIED
};

static uint8_t out[8192];

static size_t
encode(enum codec c, asn_TYPE_descriptor_t *td, const void *st) {
	asn_enc_rval_t er = asn_encode_to_buffer(NULL, syntax[c], td, st,
						 out, sizeof(out));
	assert(er.encoded >= 0 && (size_t)er.encoded <= sizeof(out));
	return er.encoded;
}

static void *
decode(enum codec c, asn_TYPE_descriptor_t *td, const void *buf, size_t size) {
	void *st = NULL;
	asn_dec_rval_t rv = asn_decode(NULL, syntax[c], td, &st, buf, size);
	if(rv.code != RC_OK) {
		ASN_STRUCT_FREE(*td, st);
		return NULL;
	}
	assert(rv.consumed == size);
	return st;
}

static size_t
unhex(const char *h, uint8_t *b) {
	size_t i, n = strlen(h) / 2;
	for(i = 0; i < n; i++) {
		unsigned v;
		assert(sscanf(h + 2 * i, "%2x", &v) == 1);
		b[i] = v;
	}
	return n;
}

/* Every codec: encode, decode, compare, encode again */
static void
round_trip(asn_TYPE_descriptor_t *td, const void *st) {
	static uint8_t first[8192];
	char err[256];
	size_t errlen = sizeof(err);
	int c;

	assert(asn_check_constraints(td, st, err, &errlen) == 0);
	for(c = DER; c < NCODECS; c++) {
		size_t n = encode(c, td, st);
		void *st2;
		memcpy(first, out, n);
		st2 = decode(c, td, first, n);
		assert(st2);
		assert(td->op->compare_struct(td, st, st2) == 0);
		assert(encode(c, td, st2) == n && !memcmp(out, first, n));
		ASN_STRUCT_FREE(*td, st2);
	}
}

/*
 * The value of the DER bytes: its encodings in the other codecs, each
 * decoded back to these bytes.
 */
static void
vector(asn_TYPE_descriptor_t *td, const char *der, const char *uper,
       const char *aper, const char *oer, const char *xer, const char *jer) {
	const char *want[NCODECS];
	static uint8_t derb[1024];
	uint8_t b[1024];
	size_t derlen = unhex(der, derb);
	void *st = decode(DER, td, derb, derlen);
	int c;

	want[DER] = der;
	want[UPER] = uper;
	want[APER] = aper;
	want[OER] = oer;
	want[XER] = xer;
	want[JER] = jer;
	assert(st);
	round_trip(td, st);
	for(c = DER; c < NCODECS; c++) {
		size_t n, m = encode(c, td, st);
		void *st2;
		if(c < XER) {
			n = unhex(want[c], b);
		} else {
			n = strlen(want[c]);
			memcpy(b, want[c], n);
		}
		if(n != m || memcmp(out, b, n)) {
			size_t i;
			fprintf(stderr, "%s codec %d: ", td->name, c);
			for(i = 0; i < m; i++)
				fprintf(stderr, c < XER ? "%02x" : "%c", out[i]);
			fprintf(stderr, "\n want %s\n", want[c]);
			assert(!"bytes");
		}
		st2 = decode(c, td, b, n);
		assert(st2);
		assert(encode(DER, td, st2) == derlen
		       && !memcmp(out, derb, derlen));
		ASN_STRUCT_FREE(*td, st2);
	}
	ASN_STRUCT_FREE(*td, st);
}

static void
refused(asn_TYPE_descriptor_t *td, const char *der) {
	uint8_t b[256];
	size_t n = unhex(der, b);
	assert(decode(DER, td, b, n) == NULL);
}

static void
random_values(asn_TYPE_descriptor_t *td) {
	int i, made = 0;

	for(i = 0; i < 400 && made < 60; i++) {
		void *st = NULL;
		if(asn_random_fill(td, &st, 200) == 0
		   && asn_check_constraints(td, st, NULL, NULL) == 0) {
			round_trip(td, st);
			made++;
		}
		ASN_STRUCT_FREE(*td, st);
	}
	assert(made >= 30);
}

int
main(void) {
	/* Each kind of value, with the tag UNIVERSAL 8 (X.681 C.4) */
	vector(&asn_DEF_T, "280906022a03a003020105", "022a03020105",
	       "022a03020105", "022a03020105",
	       "<T><type-id>1.2.3</type-id><value><INTEGER>5</INTEGER>"
	       "</value></T>",
	       "{\"type-id\":\"1.2.3\",\"value\":5}");
	vector(&asn_DEF_T, "280e06022a04a00830068001ff8101ff", "022a040380ffc0",
	       "022a04048001ff80", "022a04048001ffff",
	       "<T><type-id>1.2.4</type-id><value><Inner><a>-1</a><b><true/></b>"
	       "</Inner></value></T>",
	       "{\"type-id\":\"1.2.4\",\"value\":{\"a\":-1,\"b\":true}}");
	vector(&asn_DEF_T, "280806022a05a0020500", "022a050100",
	       "022a050100", "022a0500",
	       "<T><type-id>1.2.5</type-id><value><NULL></NULL></value></T>",
	       "{\"type-id\":\"1.2.5\",\"value\":null}");
	vector(&asn_DEF_T, "280a06022a06a00404020102", "022a0603020102",
	       "022a0603020102", "022a0603020102",
	       "<T><type-id>1.2.6</type-id><value><OCTET_STRING>0102</OCTET_STRING></value></T>",
	       "{\"type-id\":\"1.2.6\",\"value\":\"0102\"}");
	/* An unknown type-id, as for any open type with a table constraint */
	refused(&asn_DEF_T, "280906022a7fa003020105");
	/* The value is not of the type of the object: not this type */
	refused(&asn_DEF_T, "280906022a04a003020105");
	/* The SEQUENCE tag instead of UNIVERSAL 8 */
	refused(&asn_DEF_T, "300906022a03a003020105");

	/* Members, SEQUENCE OF, parameterized */
	vector(&asn_DEF_S,
	       "302d"
	       "a00906022a03a003020105"
	       "a215280906022a03a003020105280806022a05a0020500"
	       "a30906022a07a0030101ff",
	       "4022a03020105020" "22a03020105022a050100022a0701800",
	       "40022a0302010502022a03020105022a050100022a070180",
	       "40022a030201050102022a03020105022a0500022a0701ff",
	       "<S><a><type-id>1.2.3</type-id><value><INTEGER>5</INTEGER>"
	       "</value></a><c><SEQUENCE><type-id>1.2.3</type-id><value>"
	       "<INTEGER>5</INTEGER></value></SEQUENCE><SEQUENCE>"
	       "<type-id>1.2.5</type-id><value><NULL></NULL></value>"
	       "</SEQUENCE></c><d><type-id>1.2.7</type-id><value><BOOLEAN>"
	       "<true/></BOOLEAN></value></d></S>",
	       "{\"a\":{\"type-id\":\"1.2.3\",\"value\":5},\"c\":["
	       "{\"type-id\":\"1.2.3\",\"value\":5},"
	       "{\"type-id\":\"1.2.5\",\"value\":null}],"
	       "\"d\":{\"type-id\":\"1.2.7\",\"value\":true}}");
	/* The empty set: no type-id is known */
	refused(&asn_DEF_S,
		"3018a00906022a03a003020105a200a40906022a03a003020105");

	/* Retagging: implicit, explicit, of the type and of a reference */
	vector(&asn_DEF_Tagged,
	       "3023"
	       "a30906022a03a003020105"
	       "640b280906022a03a003020105"
	       "e50906022a03a003020105",
	       "022a03020105022a03020105022a03020105",
	       "022a03020105022a03020105022a03020105",
	       "022a03020105022a03020105022a03020105",
	       "<Tagged><x><type-id>1.2.3</type-id><value><INTEGER>5</INTEGER>"
	       "</value></x><y><type-id>1.2.3</type-id><value><INTEGER>5"
	       "</INTEGER></value></y><z><type-id>1.2.3</type-id><value>"
	       "<INTEGER>5</INTEGER></value></z></Tagged>",
	       "{\"x\":{\"type-id\":\"1.2.3\",\"value\":5},"
	       "\"y\":{\"type-id\":\"1.2.3\",\"value\":5},"
	       "\"z\":{\"type-id\":\"1.2.3\",\"value\":5}}");
	vector(&asn_DEF_A, "610906022a03a003020105", "022a03020105",
	       "022a03020105", "022a03020105",
	       "<A><type-id>1.2.3</type-id><value><INTEGER>5</INTEGER>"
	       "</value></A>",
	       "{\"type-id\":\"1.2.3\",\"value\":5}");
	vector(&asn_DEF_Ch, "a00906022a03a003020105", "01150181008280",
	       "00022a03020105", "80022a03020105",
	       "<Ch><i><type-id>1.2.3</type-id><value><INTEGER>5</INTEGER>"
	       "</value></i></Ch>",
	       "{\"i\":{\"type-id\":\"1.2.3\",\"value\":5}}");

	/* INSTANCE OF as the value of another, and recursion */
	vector(&asn_DEF_Outer, "281106022a08a00b280906022a03a003020105",
	       "022a0806022a03020105", "022a0806022a03020105",
	       "022a0806022a03020105",
	       "<Outer><type-id>1.2.8</type-id><value><T><type-id>1.2.3"
	       "</type-id><value><INTEGER>5</INTEGER></value></T></value>"
	       "</Outer>",
	       "{\"type-id\":\"1.2.8\",\"value\":"
	       "{\"type-id\":\"1.2.3\",\"value\":5}}");
	vector(&asn_DEF_R, "281206022a09a00c300aa00806022a09a0023000",
	       "022a0906811504808000", "022a090680022a090100",
	       "022a090680022a090100",
	       "<R><type-id>1.2.9</type-id><value><Node><next><type-id>1.2.9"
	       "</type-id><value><Node></Node></value></next></Node></value>"
	       "</R>",
	       "{\"type-id\":\"1.2.9\",\"value\":{\"next\":"
	       "{\"type-id\":\"1.2.9\",\"value\":{}}}}");

	/* EXTENSIBILITY IMPLIED adds no marker to the associated type */
	vector(&asn_DEF_Implied, "280906022a03a003020105", "022a03020105",
	       "022a03020105", "022a03020105",
	       "<Implied><type-id>1.2.3</type-id><value><INTEGER>5</INTEGER>"
	       "</value></Implied>",
	       "{\"type-id\":\"1.2.3\",\"value\":5}");

	random_values(&asn_DEF_T);
	random_values(&asn_DEF_S);
	random_values(&asn_DEF_Tagged);
	random_values(&asn_DEF_Ch);
	random_values(&asn_DEF_Outer);
	random_values(&asn_DEF_R);
	random_values(&asn_DEF_Implied);
	return 0;
}
