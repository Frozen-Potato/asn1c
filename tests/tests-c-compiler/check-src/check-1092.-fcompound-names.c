#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <IA.h>
#include <SA.h>
#include <LA.h>
#include <CA.h>
#include <NA.h>
#include <IB.h>
#include <IC.h>
#include <SC.h>

/* XER in, DER out, BER in, XER out: the same text */
static void
rt(const char *name, const asn_TYPE_descriptor_t *td, const char *xer) {
	void *a = NULL, *b = NULL;
	asn_dec_rval_t dr;
	asn_encode_to_new_buffer_result_t der, back;

	dr = asn_decode(NULL, ATS_CANONICAL_XER, td, &a, xer, strlen(xer));
	if(dr.code != RC_OK) {
		fprintf(stderr, "%s: xer decode %d\n", name, dr.code);
		abort();
	}
	assert(asn_check_constraints(td, a, NULL, NULL) == 0);
	der = asn_encode_to_new_buffer(NULL, ATS_DER, td, a);
	assert(der.result.encoded > 0 && der.buffer);
	dr = asn_decode(NULL, ATS_BER, td, &b, der.buffer,
			(size_t)der.result.encoded);
	assert(dr.code == RC_OK);
	back = asn_encode_to_new_buffer(NULL, ATS_CANONICAL_XER, td, b);
	assert(back.result.encoded > 0 && back.buffer);
	assert((size_t)back.result.encoded == strlen(xer)
	       && memcmp(back.buffer, xer, strlen(xer)) == 0);
	free(der.buffer);
	free(back.buffer);
	ASN_STRUCT_FREE(*td, a);
	ASN_STRUCT_FREE(*td, b);
}

int
main(void) {
	rt("IA", &asn_DEF_IA, "<IA><v>5</v></IA>");
	rt("SA", &asn_DEF_SA,
	   "<SA><b><v><true/></v></b><c><v>7</v></c></SA>");
	rt("LA", &asn_DEF_LA, "<LA><SEQUENCE><v>ab</v></SEQUENCE></LA>");
	rt("CA", &asn_DEF_CA, "<CA><x><v>1</v></x></CA>");
	rt("NA", &asn_DEF_NA, "<NA><v><v>3</v></v></NA>");
	rt("IB", &asn_DEF_IB, "<IB><w><false/></w><z>3</z></IB>");
	rt("IC", &asn_DEF_IC, "<IC><v>AB</v></IC>");
	rt("SC", &asn_DEF_SC, "<SC><b><v>9</v></b></SC>");
	return 0;
}
