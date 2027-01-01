/*
 * A type taken through link fields (X.681 14.1) has the encodings and the
 * constraints of the type of the last field.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <P.h>
#include <F.h>
#include <SP.h>
#include <SF.h>
#include <CP.h>
#include <CF.h>

static const enum asn_transfer_syntax syntax[] = {
	ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER,
	ATS_BASIC_OER, ATS_BASIC_XER
};

/* Reads `body` as a value of both types and compares their encodings */
static void
same(const asn_TYPE_descriptor_t *p, const asn_TYPE_descriptor_t *f,
	const char *body) {
	char xp[512], xf[512];
	void *sp = NULL, *sf = NULL;
	size_t i;

	snprintf(xp, sizeof(xp), "<%s>%s</%s>", p->xml_tag, body, p->xml_tag);
	snprintf(xf, sizeof(xf), "<%s>%s</%s>", f->xml_tag, body, f->xml_tag);
	assert(xer_decode(NULL, p, &sp, xp, strlen(xp)).code == RC_OK);
	assert(xer_decode(NULL, f, &sf, xf, strlen(xf)).code == RC_OK);

	for(i = 0; i < sizeof(syntax) / sizeof(syntax[0]); i++) {
		unsigned char bp[512], bf[512];
		void *back = NULL;
		asn_enc_rval_t ep, ef;

		ep = asn_encode_to_buffer(NULL, syntax[i], p, sp,
			bp, sizeof(bp));
		ef = asn_encode_to_buffer(NULL, syntax[i], f, sf,
			bf, sizeof(bf));
		assert(ep.encoded > 0 && ep.encoded <= (ssize_t)sizeof(bp));
		assert(ef.encoded > 0);
		/* XER has the name of the type */
		if(syntax[i] != ATS_BASIC_XER) {
			assert(ep.encoded == ef.encoded);
			assert(memcmp(bp, bf, ep.encoded) == 0);
		}
		assert(asn_decode(NULL, syntax[i], p, &back,
			bp, ep.encoded).code == RC_OK);
		/* the same value again */
		ef = asn_encode_to_buffer(NULL, syntax[i], p, back,
			bf, sizeof(bf));
		assert(ef.encoded == ep.encoded);
		assert(memcmp(bp, bf, ep.encoded) == 0);
		ASN_STRUCT_FREE(*p, back);
	}

	ASN_STRUCT_FREE(*p, sp);
	ASN_STRUCT_FREE(*f, sf);
}

/* Whether the value satisfies the constraints of the type */
static void
checked(const asn_TYPE_descriptor_t *td, const char *v, int valid) {
	char xml[128], err[256];
	size_t errlen = sizeof(err);
	void *st = NULL;

	snprintf(xml, sizeof(xml), "<%s>%s</%s>", td->xml_tag, v, td->xml_tag);
	assert(xer_decode(NULL, td, &st, xml, strlen(xml)).code == RC_OK);
	assert((asn_check_constraints(td, st, err, &errlen) == 0) == valid);
	ASN_STRUCT_FREE(*td, st);
}

int
main() {
	same(&asn_DEF_P, &asn_DEF_F,
		"<a>1</a><c>ab</c><d><INTEGER>1</INTEGER></d><e><x>z</x></e>"
		"<f><x><true/></x></f><g>0101FF</g><h>0500</h>");
	same(&asn_DEF_P, &asn_DEF_F,
		"<a>100</a><b>6</b><d><INTEGER>0</INTEGER><INTEGER>100</INTEGER>"
		"</d><e><y>3</y></e><f><x><false/></x></f><g>020105</g>"
		"<h>0500</h><i>9</i>");

	checked(&asn_DEF_CP, "3", 1);
	checked(&asn_DEF_CP, "4", 0);
	checked(&asn_DEF_CF, "4", 0);
	return 0;
}
