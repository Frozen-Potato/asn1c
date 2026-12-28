/*
 * 2491: the value of each SET OF of A below is its DEFAULT, with the
 * components of the elements which have their DEFAULT value written or left
 * out (X.680 25.12, 25.13): it is left out of DER, PER and OER (X.690 11.5).
 * Minus zero is not the DEFAULT 0 (X.680 21.3 NOTE).
 */
#undef NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <A.h>
#include <Zero.h>
#include <NativeReal.h>
#include <REAL.h>

static const enum asn_transfer_syntax syntaxes[] = {
	ATS_DER, ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
	ATS_CANONICAL_OER};

/* The empty SEQUENCE, the preamble of nothing present */
static void
left_out(const A_t *a, int omitted) {
	size_t k;
	for(k = 0; k < sizeof(syntaxes) / sizeof(syntaxes[0]); k++) {
		unsigned char buf[128];
		asn_enc_rval_t er = asn_encode_to_buffer(0, syntaxes[k],
			&asn_DEF_A, a, buf, sizeof(buf));
		assert(er.encoded > 0);
		if(syntaxes[k] == ATS_DER)
			assert((er.encoded == 2 && buf[1] == 0) == omitted);
		else
			assert((er.encoded == 1 && buf[0] == 0) == omitted);
	}
}

/* What is decoded in one syntax is left out of all of them again */
static void
relayed(const char *xml, int omitted) {
	A_t *a = 0;
	size_t k;
	assert(asn_decode(0, ATS_BASIC_XER, &asn_DEF_A, (void **)&a, xml,
			  strlen(xml)).code == RC_OK);
	left_out(a, omitted);
	for(k = 0; k < sizeof(syntaxes) / sizeof(syntaxes[0]); k++) {
		unsigned char buf[128];
		A_t *copy = 0;
		asn_enc_rval_t er = asn_encode_to_buffer(0, syntaxes[k],
			&asn_DEF_A, a, buf, sizeof(buf));
		assert(er.encoded > 0);
		assert(asn_decode(0, syntaxes[k], &asn_DEF_A, (void **)&copy,
				  buf, (size_t)er.encoded).code == RC_OK);
		left_out(copy, omitted);
		ASN_STRUCT_FREE(asn_DEF_A, copy);
	}
	ASN_STRUCT_FREE(asn_DEF_A, a);
}

/* The structure a program fills, the members with a DEFAULT left as NULL */
static void
by_hand(void) {
	A_t a;
	Def_t *d[2];
	int i;
	memset(&a, 0, sizeof(a));
	a.s = calloc(1, sizeof(*a.s));
	for(i = 0; i < 2; i++) {
		d[i] = calloc(1, sizeof(*d[i]));
		d[i]->a = 1;
		ASN_SET_ADD(&a.s->list, d[i]);
	}
	d[1]->b = malloc(sizeof(*d[1]->b));
	*d[1]->b = 3;
	left_out(&a, 1);
	*d[1]->b = 4;
	left_out(&a, 0);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_A, &a);
}

static void
minus_zero(const char *xml, const char *der, size_t size) {
	Zero_t *z = 0;
	unsigned char buf[64];
	asn_enc_rval_t er;
	assert(asn_decode(0, ATS_BASIC_XER, &asn_DEF_Zero, (void **)&z, xml,
			  strlen(xml)).code == RC_OK);
	er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_Zero, z, buf,
		sizeof(buf));
	assert(er.encoded == (ssize_t)size && !memcmp(buf, der, size));
	ASN_STRUCT_FREE(asn_DEF_Zero, z);
}

/* NOT-A-NUMBER is above all values (X.680 51.4.2 NOTE) */
static void
nan_order(void) {
	const asn_TYPE_descriptor_t *td = &asn_DEF_NativeReal;
	double nan = strtod("nan", 0), inf = strtod("inf", 0), one = 1;
	REAL_t rn, ri;
	assert(td->op->compare_struct(td, &nan, &inf) > 0);
	assert(td->op->compare_struct(td, &one, &nan) < 0);
	assert(td->op->compare_struct(td, &nan, &nan) == 0);
	memset(&rn, 0, sizeof(rn));
	memset(&ri, 0, sizeof(ri));
	assert(!asn_double2REAL(&rn, nan) && !asn_double2REAL(&ri, inf));
	assert(REAL_compare(&asn_DEF_REAL, &rn, &ri) > 0);
	assert(REAL_compare(&asn_DEF_REAL, &ri, &rn) < 0);
	assert(REAL_compare(&asn_DEF_REAL, &rn, &rn) == 0);
	ASN_STRUCT_RESET(asn_DEF_REAL, &rn);
	ASN_STRUCT_RESET(asn_DEF_REAL, &ri);
}

int
main(void) {
	static const char *const b5[] = {"<b>5</b>", ""};
	int f, order;

	for(f = 0; f < 2; f++) {
		for(order = 0; order < 2; order++) {
			char xml[1024], e1[128], g1[128], s[300], g[300];
			const char *e2 = "<a>1</a><b>3</b>";
			const char *g2 = "<a>1</a><g>3</g>";

			snprintf(e1, sizeof(e1), "<a>1</a>%s", b5[f]);
			snprintf(g1, sizeof(g1), "<a>1</a>%s",
				 f ? "" : "<g>5</g>");
			snprintf(s, sizeof(s), "<Def>%s</Def><Def>%s</Def>",
				 order ? e2 : e1, order ? e1 : e2);
			snprintf(g, sizeof(g), "<Grp>%s</Grp><Grp>%s</Grp>",
				 order ? g2 : g1, order ? g1 : g2);
			snprintf(xml, sizeof(xml), "<A><s>%s</s></A>", s);
			relayed(xml, 1);
			snprintf(xml, sizeof(xml), "<A><g>%s</g></A>", g);
			relayed(xml, 1);
			snprintf(s, sizeof(s), "<Se>%s</Se><Se>%s</Se>",
				 order ? e2 : e1, order ? e1 : e2);
			snprintf(xml, sizeof(xml), "<A><t>%s</t></A>", s);
			relayed(xml, 1);
		}
	}
	/* one element other than in the DEFAULT */
	relayed("<A><s><Def><a>1</a></Def><Def><a>1</a><b>4</b></Def></s></A>",
		0);
	relayed("<A><g><Grp><a>1</a><h>9</h></Grp><Grp><a>1</a><g>3</g></Grp>"
		"</g></A>", 0);
	by_hand();
	nan_order();
	minus_zero("<Zero><s><REAL>0</REAL></s><q><r>0</r></q></Zero>",
		"\x30\x00", 2);
	minus_zero("<Zero><s><REAL>-0</REAL></s><q><r>-0</r></q></Zero>",
		"\x30\x0a\xa0\x03\x09\x01\x43\xa1\x03\x80\x01\x43", 12);
	printf("done\n");
	return 0;
}
