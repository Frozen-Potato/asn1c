/*
 * The constraints of the types of further table constraints
 * (2660-further-row-types-OK.asn1, X.682 10.6 a, 10.19, 10.20).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Closed.h>
#include <Open.h>
#include <Many.h>
#include <ManyOpen.h>
#include <AnyRow.h>
#include <AnyOpen.h>
#include <Kinds.h>
#include <Listed.h>
#include <Filled.h>
#include <Apart.h>
#include <Deep.h>
#include <Unnamed.h>

/* Whether the XER value passes; the same after DER, UPER, APER and OER */
static int
passes(const asn_TYPE_descriptor_t *td, const char *xer) {
	static const enum asn_transfer_syntax syn[] = {
		ATS_DER, ATS_UNALIGNED_CANONICAL_PER,
		ATS_ALIGNED_CANONICAL_PER, ATS_CANONICAL_OER };
	void *st = 0;
	asn_dec_rval_t dr = asn_decode(0, ATS_BASIC_XER, td, &st, xer,
				       strlen(xer));
	int ok;
	size_t i;

	if(dr.code != RC_OK) fprintf(stderr, "cannot decode %s\n", xer);
	assert(dr.code == RC_OK);
	ok = asn_check_constraints(td, st, 0, 0) == 0;
	for(i = 0; ok && i < sizeof(syn) / sizeof(syn[0]); i++) {
		unsigned char buf[256];
		void *back = 0;
		asn_enc_rval_t er = asn_encode_to_buffer(0, syn[i], td, st, buf,
							 sizeof(buf));
		assert(er.encoded > 0 && (size_t)er.encoded <= sizeof(buf));
		dr = asn_decode(0, syn[i], td, &back, buf, er.encoded);
		assert(dr.code == RC_OK);
		assert(asn_check_constraints(td, back, 0, 0) == 0);
		ASN_STRUCT_FREE(*td, back);
	}
	ASN_STRUCT_FREE(*td, st);
	return ok;
}

static void
expect(const asn_TYPE_descriptor_t *td, int number,
       const char *value, int want) {
	char xer[512];
	snprintf(xer, sizeof(xer), "<%s><id>%d</id>%s</%s>", td->xml_tag,
		 number, value, td->xml_tag);
	if(passes(td, xer) != want) {
		fprintf(stderr, "%s: expected %s\n", xer,
			want ? "to pass" : "to be refused");
		assert(!"wrong result");
	}
}

static void
integers(const asn_TYPE_descriptor_t *td, int id,
	 int (*want)(int id, int n)) {
	int n;
	for(n = -3; n <= 12; n++) {
		char v[64];
		snprintf(v, sizeof(v), "<v><INTEGER>%d</INTEGER></v>", n);
		expect(td, id, v, want(id, n));
	}
}

static int closed_(int id, int n) { return id == 2 && n >= 0 && n <= 5; }
static int open_(int id, int n) { return id != 2 || (n >= 0 && n <= 5); }
static int many_(int id, int n) {
	return id == 2 && ((n >= 0 && n <= 5) || n == 7 || n == 8);
}
static int every_(int id, int n) { (void)id; (void)n; return 1; }
static int any_(int id, int n) {
	(void)id;
	return (n >= 0 && n <= 5) || n == 8 || n == 9;
}

int
main() {
	const char *yes = "<v><BOOLEAN><true/></BOOLEAN></v>";
	int i;

	integers(&asn_DEF_Closed, 2, closed_);
	integers(&asn_DEF_Closed, 4, closed_);	/* no row of S3 */
	expect(&asn_DEF_Closed, 1, yes, 1);
	integers(&asn_DEF_Open, 2, open_);
	integers(&asn_DEF_Open, 4, open_);
	expect(&asn_DEF_Open, 1, yes, 1);
	integers(&asn_DEF_Many, 2, many_);
	integers(&asn_DEF_Many, 4, many_);
	expect(&asn_DEF_Many, 1, yes, 1);
	/* a further object of the set may have any type */
	integers(&asn_DEF_ManyOpen, 2, every_);
	integers(&asn_DEF_ManyOpen, 4, every_);
	integers(&asn_DEF_AnyRow, 2, any_);
	integers(&asn_DEF_AnyRow, 4, any_);
	expect(&asn_DEF_AnyRow, 1, yes, 1);
	integers(&asn_DEF_AnyOpen, 2, every_);

	for(i = 0; i < 2; i++) {
		int good = !i;
		expect(&asn_DEF_Kinds, 1,
		       good ? "<v><Small>7</Small></v>"
			    : "<v><Small>50</Small></v>", good);
		expect(&asn_DEF_Kinds, 2,
		       good ? "<v><IA5String>ab</IA5String></v>"
			    : "<v><IA5String>abc</IA5String></v>", good);
		expect(&asn_DEF_Kinds, 4,
		       good ? "<v><OCTET_STRING>0102</OCTET_STRING></v>"
			    : "<v><OCTET_STRING>01</OCTET_STRING></v>", good);
	}
	/* the constraint of a constructed type is not checked (a warning) */
	expect(&asn_DEF_Kinds, 3,
	       "<v><SEQUENCE_OF><INTEGER>1</INTEGER></SEQUENCE_OF></v>", 1);
	/* a row of a type which has no descriptor before the selected one */
	expect(&asn_DEF_Unnamed, 2, "<v><BOOLEAN><true/></BOOLEAN></v>", 1);
	expect(&asn_DEF_Unnamed, 3, "<v><INTEGER>1</INTEGER></v>", 1);
	expect(&asn_DEF_Listed, 2,
	       "<l><OPEN_TYPE><INTEGER>5</INTEGER></OPEN_TYPE></l>"
	       "<c><a><INTEGER>0</INTEGER></a></c>", 1);
	expect(&asn_DEF_Listed, 2,
	       "<l><OPEN_TYPE><INTEGER>6</INTEGER></OPEN_TYPE></l><c><b/></c>",
	       0);
	expect(&asn_DEF_Listed, 2,
	       "<l></l><c><a><INTEGER>6</INTEGER></a></c>", 0);

	/* random filling makes values which pass */
	for(i = 0; i < 200; i++) {
		static const asn_TYPE_descriptor_t *const types[] = {
			&asn_DEF_Closed, &asn_DEF_Open, &asn_DEF_Many,
			&asn_DEF_AnyRow, &asn_DEF_Kinds, &asn_DEF_Listed };
		size_t t;
		for(t = 0; t < sizeof(types) / sizeof(types[0]); t++) {
			void *st = 0;
			if(asn_random_fill(types[t], &st, 100) == 0)
				assert(asn_check_constraints(types[t], st, 0, 0)
				       == 0);
			ASN_STRUCT_FREE(*types[t], st);
		}
	}
	/* every filled value passes */
	for(i = 0; i < 1000; i++) {
		static const asn_TYPE_descriptor_t *const types[] = {
			&asn_DEF_Filled, &asn_DEF_Apart };
		size_t t;
		for(t = 0; t < sizeof(types) / sizeof(types[0]); t++) {
			void *st = 0;
			assert(asn_random_fill(types[t], &st, 100) == 0);
			assert(asn_check_constraints(types[t], st, 0, 0) == 0);
			ASN_STRUCT_FREE(*types[t], st);
		}
	}
	/* where no value can pass, one is made all the same, and soon */
	for(i = 0; i < 20; i++) {
		void *st = 0;
		assert(asn_random_fill(&asn_DEF_Deep, &st, 100) == 0);
		assert(asn_check_constraints(&asn_DEF_Deep, st, 0, 0) != 0);
		ASN_STRUCT_FREE(asn_DEF_Deep, st);
	}
	return 0;
}
