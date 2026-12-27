/*
 * KNOWN-ISSUES row 819: components of a defined type which names a class field
 * (Small ::= CL.&id (0..5)) select the open type as those of the field type do,
 * also where one object set needs two tables.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <asn_application.h>
#include <asn_random_fill.h>
#include <Defined.h>
#include <Chain.h>
#include <Unsigned.h>
#include <Tinted.h>
#include <Both.h>
#include <Reversed.h>

/* DER, UPER, APER, OER octets made by hand from X.690, X.691 and X.696 */
static const struct {
	const asn_TYPE_descriptor_t *td;
	const char *in[6];	/* DER, UPER, APER, OER, XER, JER */
	int known;	/* both identifiers are in the object set */
} cases[] = {
	{ &asn_DEF_Defined, { "3008800101a1030101ff",
		"203000", "200180", "0101ff",
		"<Defined><id>1</id><v><BOOLEAN><true/></BOOLEAN></v></Defined>",
		"{\"id\":1,\"v\":true}" }, 1 },	/* first row */
	{ &asn_DEF_Defined, { "3008800102a103020107",
		"404020e0", "40020107", "02020107",
		"<Defined><id>2</id><v><INTEGER>7</INTEGER></v></Defined>",
		"{\"id\":2,\"v\":7}" }, 1 },	/* last row */
	{ &asn_DEF_Defined, { "3008800103a1030101ff",
		"603000", "600180", "0301ff",
		"<Defined><id>3</id><v><BOOLEAN><true/></BOOLEAN></v></Defined>",
		"{\"id\":3,\"v\":true}" }, 0 },	/* not in the set */
	{ &asn_DEF_Chain, { "3008800101a1030101ff",
		"203000", "200180", "0101ff",
		"<Chain><id>1</id><v><BOOLEAN><true/></BOOLEAN></v></Chain>",
		"{\"id\":1,\"v\":true}" }, 1 },	/* first row */
	{ &asn_DEF_Chain, { "3008800102a103020107",
		"404020e0", "40020107", "02020107",
		"<Chain><id>2</id><v><INTEGER>7</INTEGER></v></Chain>",
		"{\"id\":2,\"v\":7}" }, 1 },	/* last row */
	{ &asn_DEF_Chain, { "3008800103a1030101ff",
		"603000", "600180", "0301ff",
		"<Chain><id>3</id><v><BOOLEAN><true/></BOOLEAN></v></Chain>",
		"{\"id\":3,\"v\":true}" }, 0 },	/* not in the set */
	{ &asn_DEF_Unsigned, { "3008800101a1030101ff",
		"203000", "200180", "0101ff",
		"<Unsigned><id>1</id><v><BOOLEAN><true/></BOOLEAN></v></Unsigned>",
		"{\"id\":1,\"v\":true}" }, 1 },	/* first row */
	{ &asn_DEF_Unsigned, { "3008800102a103020107",
		"404020e0", "40020107", "02020107",
		"<Unsigned><id>2</id><v><INTEGER>7</INTEGER></v></Unsigned>",
		"{\"id\":2,\"v\":7}" }, 1 },	/* last row */
	{ &asn_DEF_Unsigned, { "3008800103a1030101ff",
		"603000", "600180", "0301ff",
		"<Unsigned><id>3</id><v><BOOLEAN><true/></BOOLEAN></v></Unsigned>",
		"{\"id\":3,\"v\":true}" }, 0 },	/* not in the set */
	{ &asn_DEF_Tinted, { "3008800100a1030101ff",
		"006000", "000180", "0001ff",
		"<Tinted><id><red/></id><v><BOOLEAN><true/></BOOLEAN></v></Tinted>",
		"{\"id\":\"red\",\"v\":true}" }, 1 },	/* first row */
	{ &asn_DEF_Tinted, { "3008800101a103020107",
		"408041c0", "40020107", "01020107",
		"<Tinted><id><green/></id><v><INTEGER>7</INTEGER></v></Tinted>",
		"{\"id\":\"green\",\"v\":7}" }, 1 },	/* last row */
	{ &asn_DEF_Tinted, { "3008800102a1030101ff",
		"806000", "800180", "0201ff",
		"<Tinted><id><blue/></id><v><BOOLEAN><true/></BOOLEAN></v></Tinted>",
		"{\"id\":\"blue\",\"v\":true}" }, 0 },	/* not in the set */
	{ &asn_DEF_Both, { "3010800101a1030101ff820102a303020107",
		"20300020404020e0", "2001800102020107", "0101ff0102020107",
		"<Both><id>1</id><v><BOOLEAN><true/></BOOLEAN></v><j>2</j><w><INTEGER>7</INTEGER></w></Both>",
		"{\"id\":1,\"v\":true,\"j\":2,\"w\":7}" }, 1 },	/* first and last row */
	{ &asn_DEF_Both, { "3010800102a103020107820101a3030101ff",
		"404020e020203000", "4002010701010180", "02020107010101ff",
		"<Both><id>2</id><v><INTEGER>7</INTEGER></v><j>1</j><w><BOOLEAN><true/></BOOLEAN></w></Both>",
		"{\"id\":2,\"v\":7,\"j\":1,\"w\":true}" }, 1 },	/* last and first row */
	{ &asn_DEF_Both, { "3010800103a1030101ff820101a3030101ff",
		"60300020203000", "60018001010180", "0301ff010101ff",
		"<Both><id>3</id><v><BOOLEAN><true/></BOOLEAN></v><j>1</j><w><BOOLEAN><true/></BOOLEAN></w></Both>",
		"{\"id\":3,\"v\":true,\"j\":1,\"w\":true}" }, 0 },	/* id is not in the set */
	{ &asn_DEF_Both, { "3010800101a1030101ff820103a3030101ff",
		"20300020603000", "20018001030180", "0101ff010301ff",
		"<Both><id>1</id><v><BOOLEAN><true/></BOOLEAN></v><j>3</j><w><BOOLEAN><true/></BOOLEAN></w></Both>",
		"{\"id\":1,\"v\":true,\"j\":3,\"w\":true}" }, 0 },	/* j is not in the set */
	{ &asn_DEF_Reversed, { "3010800102a103020107820101a3030101ff",
		"0102020107203000", "0102020107200180", "01020201070101ff",
		"<Reversed><j>2</j><w><INTEGER>7</INTEGER></w><id>1</id><v><BOOLEAN><true/></BOOLEAN></v></Reversed>",
		"{\"j\":2,\"w\":7,\"id\":1,\"v\":true}" }, 1 },	/* first and last row */
	{ &asn_DEF_Reversed, { "3010800101a1030101ff820102a303020107",
		"01010180404020e0", "0101018040020107", "010101ff02020107",
		"<Reversed><j>1</j><w><BOOLEAN><true/></BOOLEAN></w><id>2</id><v><INTEGER>7</INTEGER></v></Reversed>",
		"{\"j\":1,\"w\":true,\"id\":2,\"v\":7}" }, 1 },	/* last and first row */
	{ &asn_DEF_Reversed, { "3010800101a1030101ff820103a3030101ff",
		"01010180603000", "01010180600180", "010101ff0301ff",
		"<Reversed><j>1</j><w><BOOLEAN><true/></BOOLEAN></w><id>3</id><v><BOOLEAN><true/></BOOLEAN></v></Reversed>",
		"{\"j\":1,\"w\":true,\"id\":3,\"v\":true}" }, 0 },	/* id is not in the set */
	{ &asn_DEF_Reversed, { "3010800103a1030101ff820101a3030101ff",
		"01030180203000", "01030180200180", "010301ff0101ff",
		"<Reversed><j>3</j><w><BOOLEAN><true/></BOOLEAN></w><id>1</id><v><BOOLEAN><true/></BOOLEAN></v></Reversed>",
		"{\"j\":3,\"w\":true,\"id\":1,\"v\":true}" }, 0 },	/* j is not in the set */
};

static const enum asn_transfer_syntax dec[] = {
	ATS_BER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER };
static const enum asn_transfer_syntax enc[] = {
	ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER,
	ATS_CANONICAL_OER };

static size_t
unhex(const char *p, unsigned char *b) {
	size_t n = 0;
	unsigned v;
	for(; sscanf(p, "%2x", &v) == 1; p += 2) b[n++] = v;
	return n;
}

/* The value goes out and comes back the same in the text encodings */
static void
text_round_trip(const asn_TYPE_descriptor_t *td, const void *st) {
	static const enum asn_transfer_syntax text[] = { ATS_BASIC_XER,
		ATS_JER_MINIFIED };
	unsigned char der[128], der2[128], buf[1024];
	asn_enc_rval_t d = asn_encode_to_buffer(0, ATS_DER, td, st, der,
		sizeof(der));
	assert(d.encoded > 0);
	for(int i = 0; i < 2; i++) {
		void *back = 0;
		asn_enc_rval_t e = asn_encode_to_buffer(0, text[i], td, st, buf,
			sizeof(buf));
		assert(e.encoded > 0 && (size_t)e.encoded < sizeof(buf));
		asn_dec_rval_t r = asn_decode(0, text[i], td, &back, buf,
			e.encoded);
		assert(r.code == RC_OK);
		e = asn_encode_to_buffer(0, ATS_DER, td, back, der2,
			sizeof(der2));
		assert(e.encoded == d.encoded && !memcmp(der, der2, e.encoded));
		ASN_STRUCT_FREE(*td, back);
	}
}

int
main(void) {
	for(size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
		const asn_TYPE_descriptor_t *td = cases[i].td;
		for(int s = 0; s < 4; s++) {
			unsigned char in[64], out[64];
			size_t n = unhex(cases[i].in[s], in);
			void *st = 0;
			asn_dec_rval_t r = asn_decode(0, dec[s], td, &st, in, n);
			fprintf(stderr, "%s case %zu codec %d: %d\n", td->name,
				i, s, r.code);
			assert((r.code == RC_OK) == cases[i].known);
			if(r.code == RC_OK) {
				char err[128];
				size_t errlen = sizeof(err);
				asn_enc_rval_t e;
				assert(asn_check_constraints(td, st, err,
					&errlen) == 0);
				e = asn_encode_to_buffer(0, enc[s], td, st, out,
					sizeof(out));
				assert(e.encoded == (ssize_t)n
					&& !memcmp(in, out, n));
				text_round_trip(td, st);
			}
			ASN_STRUCT_FREE(*td, st);
		}
		for(int s = 4; s < 6; s++) {
			const char *in = cases[i].in[s];
			void *st = 0;
			asn_dec_rval_t r = asn_decode(0,
				s == 4 ? ATS_BASIC_XER : ATS_JER_MINIFIED,
				td, &st, in, strlen(in));
			fprintf(stderr, "%s case %zu %s: %d\n", td->name, i,
				s == 4 ? "XER" : "JER", r.code);
			assert((r.code == RC_OK) == cases[i].known);
			if(r.code == RC_OK) text_round_trip(td, st);
			ASN_STRUCT_FREE(*td, st);
		}
	}

	/* a random value draws its identifiers from the tables */
	for(size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
		const asn_TYPE_descriptor_t *td = cases[i].td;
		for(int k = 0; k < 20; k++) {
			void *st = 0;
			if(asn_random_fill(td, &st, 64) == 0) {
				unsigned char out[1024];
				asn_enc_rval_t e = asn_encode_to_buffer(0, ATS_DER,
					td, st, out, sizeof(out));
				char err[128];
				size_t errlen = sizeof(err);
				if(e.encoded > 0
				   && asn_check_constraints(td, st, err, &errlen)
					      == 0) {
					void *back = 0;
					asn_dec_rval_t r = asn_decode(0, ATS_BER, td,
						&back, out, e.encoded);
					assert(r.code == RC_OK);
					ASN_STRUCT_FREE(*td, back);
				}
			}
			ASN_STRUCT_FREE(*td, st);
		}
	}
	return 0;
}
