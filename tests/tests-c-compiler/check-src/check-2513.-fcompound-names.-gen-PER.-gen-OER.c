/*
 * 2513: a selection type (X.680 30) is encoded as the type of the alternative
 * with its tag, as written out; a value set of enumerators taken from an
 * object is checked.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>

#include <Sa.h>
#include <Wa.h>
#include <Sc.h>
#include <Wc.h>
#include <Sd.h>
#include <Wd.h>
#include <Se.h>
#include <We.h>
#include <S.h>
#include <W.h>
#include <L.h>
#include <Lw.h>
#include <N2.h>
#include <N2w.h>
#include <Only.h>

/* A value of s, decoded as w, gives the same octets */
static void
same(const asn_TYPE_descriptor_t *s, const asn_TYPE_descriptor_t *w) {
	static const enum asn_transfer_syntax rules[] = {
		ATS_DER, ATS_UNALIGNED_CANONICAL_PER, ATS_CANONICAL_OER};
	size_t r;
	int i;

	for(r = 0; r < sizeof(rules) / sizeof(rules[0]); r++) {
		for(i = 0; i < 30; i++) {
			unsigned char a[1024], b[1024];
			void *sv = 0, *wv = 0;
			asn_enc_rval_t ea, eb;
			asn_dec_rval_t d;

			if(asn_random_fill(s, &sv, 32)) continue;
			ea = asn_encode_to_buffer(0, rules[r], s, sv, a, sizeof(a));
			assert(ea.encoded >= 0 && ea.encoded <= (ssize_t)sizeof(a));
			d = asn_decode(0, rules[r], w, &wv, a, ea.encoded);
			assert(d.code == RC_OK);
			eb = asn_encode_to_buffer(0, rules[r], w, wv, b, sizeof(b));
			assert(eb.encoded == ea.encoded);
			assert(!memcmp(a, b, ea.encoded));
			ASN_STRUCT_FREE(*s, sv);
			ASN_STRUCT_FREE(*w, wv);
		}
	}
}

int
main(void) {
	Only_t v = 1;

	same(&asn_DEF_Sa, &asn_DEF_Wa);
	same(&asn_DEF_Sc, &asn_DEF_Wc);
	same(&asn_DEF_Sd, &asn_DEF_Wd);
	same(&asn_DEF_Se, &asn_DEF_We);
	same(&asn_DEF_S, &asn_DEF_W);
	same(&asn_DEF_L, &asn_DEF_Lw);
	same(&asn_DEF_N2, &asn_DEF_N2w);

	assert(asn_check_constraints(&asn_DEF_Only, &v, 0, 0) == 0);
	v = 0;
	assert(asn_check_constraints(&asn_DEF_Only, &v, 0, 0) != 0);
	return 0;
}
