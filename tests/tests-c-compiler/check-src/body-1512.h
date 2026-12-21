/*
 * Row 545: a BIT STRING with named bits and a SIZE written in place in a
 * member is padded with 0 bits to the lower bound of the SIZE when DER, BER,
 * OER or XER decodes it (X.690 11.2.2 NOTE 1), as through a type name.
 */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <Seq.h>
#include <St.h>
#include <Opt.h>
#include <Dflt.h>
#include <Ext.h>
#include <Chc.h>
#include <Sof.h>
#include <Stof.h>
#include <Fix.h>
#include <Rng.h>
#include <Uni.h>
#include <Refm.h>
#include <Refl.h>
#include <Refp.h>
#include <Wide.h>
#include <Zero.h>
#include <Plain.h>
#include <Tg1.h>
#include <Tg2.h>
#include <Nst.h>
#include <Cf.h>
#include <Op.h>
#include <ParI.h>
#include <Par2I.h>

static const struct {
	enum asn_transfer_syntax s;
	const char *name;
} codecs[] = {
	{ ATS_BER, "ber" }, { ATS_DER, "der" },
	{ ATS_BASIC_OER, "oer" }, { ATS_CANONICAL_OER, "coer" },
	{ ATS_UNALIGNED_BASIC_PER, "uper" }, { ATS_ALIGNED_BASIC_PER, "aper" },
	{ ATS_BASIC_XER, "xer" }, { ATS_CANONICAL_XER, "cxer" },
	{ ATS_JER, "jer" }
};

static char *
enc_new(enum asn_transfer_syntax s, const asn_TYPE_descriptor_t *td,
        const void *v, size_t *len) {
	asn_encode_to_new_buffer_result_t r = asn_encode_to_new_buffer(NULL, s, td, v);
	assert(r.result.encoded >= 0);
	*len = (size_t)r.result.encoded;
	return r.buffer;
}

/*
 * The value written in XER: every codec writes it, reads it back (valid:
 * the size lower bound holds), and writes the same again.
 */
static void
all_codecs(const asn_TYPE_descriptor_t *td, const char *xml) {
	void *v = NULL;
	char *xv;
	size_t xvl, i;
	asn_dec_rval_t rv = asn_decode(NULL, ATS_BASIC_XER, td, &v, xml, strlen(xml));

	if(rv.code != RC_OK) fprintf(stderr, "cannot decode %s\n", xml);
	assert(rv.code == RC_OK);
	assert(asn_check_constraints(td, v, NULL, NULL) == 0);
	xv = enc_new(ATS_CANONICAL_XER, td, v, &xvl);
	for(i = 0; i < sizeof(codecs) / sizeof(codecs[0]); i++) {
		void *d = NULL;
		char *b1, *b2, *xd;
		size_t l1, l2, xdl;
		char err[200];
		size_t errl = sizeof(err);

		b1 = enc_new(codecs[i].s, td, v, &l1);
		rv = asn_decode(NULL, codecs[i].s, td, &d, b1, l1);
		if(rv.code != RC_OK)
			fprintf(stderr, "%s: cannot decode %s\n", codecs[i].name, xml);
		assert(rv.code == RC_OK);
		if(asn_check_constraints(td, d, err, &errl) != 0)
			fprintf(stderr, "%s: %s: %s\n", codecs[i].name, xml, err);
		assert(asn_check_constraints(td, d, NULL, NULL) == 0);
		xd = enc_new(ATS_CANONICAL_XER, td, d, &xdl);
		assert(xdl == xvl && memcmp(xd, xv, xvl) == 0);
		b2 = enc_new(codecs[i].s, td, d, &l2);
		assert(l1 == l2 && memcmp(b1, b2, l1) == 0);
		free(b1); free(b2); free(xd);
		ASN_STRUCT_FREE(*td, d);
	}
	free(xv);
	ASN_STRUCT_FREE(*td, v);
}

int
main(void) {
	Seq_t *s = NULL;
	char *der;
	size_t derl;

	all_codecs(&asn_DEF_Seq, "<Seq><m>100</m></Seq>");
	all_codecs(&asn_DEF_St, "<St><m>100</m></St>");
	all_codecs(&asn_DEF_Opt, "<Opt><m>100</m><n>1</n></Opt>");
	all_codecs(&asn_DEF_Dflt, "<Dflt><n>1</n></Dflt>");
	all_codecs(&asn_DEF_Dflt, "<Dflt><m>100</m><n>1</n></Dflt>");
	all_codecs(&asn_DEF_Dflt, "<Dflt><m>110</m><n>1</n></Dflt>");
	all_codecs(&asn_DEF_Ext, "<Ext><n>1</n><m>100</m></Ext>");
	all_codecs(&asn_DEF_Chc, "<Chc><m>100</m></Chc>");
	all_codecs(&asn_DEF_Sof, "<Sof><BIT_STRING>100</BIT_STRING><BIT_STRING>10100</BIT_STRING></Sof>");
	all_codecs(&asn_DEF_Stof, "<Stof><BIT_STRING>100</BIT_STRING></Stof>");
	all_codecs(&asn_DEF_Fix, "<Fix><m>100</m></Fix>");
	all_codecs(&asn_DEF_Rng, "<Rng><m>100</m></Rng>");
	all_codecs(&asn_DEF_Uni, "<Uni><m>100</m></Uni>");
	all_codecs(&asn_DEF_Uni, "<Uni><m>10000</m></Uni>");
	all_codecs(&asn_DEF_Refm, "<Refm><m>10000</m></Refm>");
	all_codecs(&asn_DEF_Refl, "<Refl><RefA>10000</RefA><RefA>101000</RefA></Refl>");
	all_codecs(&asn_DEF_Refp, "<Refp><m>100</m></Refp>");
	all_codecs(&asn_DEF_Wide, "<Wide><m>1000000000000</m></Wide>");
	all_codecs(&asn_DEF_Zero, "<Zero><m></m></Zero>");
	all_codecs(&asn_DEF_Zero, "<Zero><m>100</m></Zero>");
	/* without named bits the trailing 0 bits are part of the value */
	all_codecs(&asn_DEF_Plain, "<Plain><m>100</m></Plain>");
	all_codecs(&asn_DEF_Plain, "<Plain><m>100000</m></Plain>");
	all_codecs(&asn_DEF_Tg1, "<Tg1><m>100</m></Tg1>");
	all_codecs(&asn_DEF_Tg2, "<Tg2><m>100</m></Tg2>");
	all_codecs(&asn_DEF_Nst, "<Nst><s><m>100</m></s><c><x>100</x></c></Nst>");
	all_codecs(&asn_DEF_Cf, "<Cf><m>100</m></Cf>");
	all_codecs(&asn_DEF_Op, "<Op><id>1</id><v><BIT_STRING>100</BIT_STRING></v></Op>");
	all_codecs(&asn_DEF_ParI, "<ParI><m>100</m><t>5</t></ParI>");
	all_codecs(&asn_DEF_Par2I, "<Par2I><m>100</m></Par2I>");

	/* the value 100 of the row: DER has one bit, the decoded value 3 */
	{
		const char *xml = "<Seq><m>100</m></Seq>";
		asn_dec_rval_t rv = asn_decode(NULL, ATS_BASIC_XER, &asn_DEF_Seq,
		                               (void **)&s, xml, strlen(xml));
		assert(rv.code == RC_OK);
		der = enc_new(ATS_DER, &asn_DEF_Seq, s, &derl);
		ASN_STRUCT_FREE(asn_DEF_Seq, s);
		s = NULL;
		assert(derl == 6 && (unsigned char)der[4] == 0x07 && (unsigned char)der[5] == 0x80);
		rv = asn_decode(NULL, ATS_DER, &asn_DEF_Seq, (void **)&s, der, derl);
		assert(rv.code == RC_OK);
		assert(s->m.size == 1 && s->m.bits_unused == 5);
		ASN_STRUCT_FREE(asn_DEF_Seq, s);
		free(der);
	}
	return 0;
}
