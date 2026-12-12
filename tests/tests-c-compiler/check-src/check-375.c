/*
 * Q { NULL, INTEGER } used twice is one instance (see
 * 375-param-null-governed-forks-once-OK.asn1): W is that type and the
 * members of V share it. If the instance were forked again and again, this
 * would not compile.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <W.h>
#include <V.h>

int
main(void) {
	V_t *v = 0;
	W_t w;
	Q_P0_t *q = &w;
	uint8_t out[64];
	asn_enc_rval_t er;
	asn_dec_rval_t rv;

	memset(&w, 0, sizeof(w));
	(void)q;
	er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_W, &w, out, sizeof(out));
	assert(er.encoded == 2 && !memcmp(out, "\x30\x00", 2));

	rv = asn_decode(0, ATS_DER, &asn_DEF_V, (void **)&v,
			"\x30\x02\xa0\x00", 4);
	assert(rv.code == RC_OK && v && !v->b);
	assert(!v->a.z || *v->a.z == 1);
	ASN_STRUCT_FREE(asn_DEF_V, v);
	return 0;
}
