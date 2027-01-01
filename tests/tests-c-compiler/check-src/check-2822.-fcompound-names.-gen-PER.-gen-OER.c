/*
 * Table constraints through link fields (X.681 13.4): the same encodings as
 * with a class which has one object for each row.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <F1.h>
#include <F2.h>
#include <F3.h>
#include <F4.h>
#include <F5.h>
#include <F6.h>
#include <F7.h>
#include <F8.h>
#include <F9.h>
#include <T1.h>
#include <T2.h>
#include <T3.h>
#include <T4.h>
#include <T5.h>
#include <T6.h>
#include <T7.h>
#include <T8.h>
#include <T9.h>
#include <Tp.h>

static const enum asn_transfer_syntax syntax[] = {
	ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER
};

/* What a value of `x` is encoded to is a value of `y` with that encoding */
static void
cross(const asn_TYPE_descriptor_t *x, const asn_TYPE_descriptor_t *y) {
	unsigned char b[4096], b2[4096];
	int i, made = 0;

	for(i = 0; i < 100; i++) {
		void *st = 0;
		size_t k;

		if(asn_random_fill(x, &st, 100) != 0
		   || asn_check_constraints(x, st, 0, 0)) {
			ASN_STRUCT_FREE(*x, st);
			continue;
		}
		made++;
		for(k = 0; k < sizeof(syntax) / sizeof(syntax[0]); k++) {
			void *o = 0;
			asn_enc_rval_t e, e2;

			e = asn_encode_to_buffer(0, syntax[k], x, st,
				b, sizeof(b));
			assert(e.encoded >= 0);
			assert(asn_decode(0, syntax[k], y, &o,
				b, e.encoded).code == RC_OK);
			assert(!asn_check_constraints(y, o, 0, 0));
			e2 = asn_encode_to_buffer(0, syntax[k], y, o,
				b2, sizeof(b2));
			assert(e2.encoded == e.encoded);
			assert(!memcmp(b, b2, e.encoded));
			ASN_STRUCT_FREE(*y, o);
		}
		ASN_STRUCT_FREE(*x, st);
	}
	assert(made > 50);
}

int
main() {
	cross(&asn_DEF_T1, &asn_DEF_F1);
	cross(&asn_DEF_F1, &asn_DEF_T1);
	cross(&asn_DEF_T2, &asn_DEF_F2);
	cross(&asn_DEF_F2, &asn_DEF_T2);
	cross(&asn_DEF_T3, &asn_DEF_F3);
	cross(&asn_DEF_F3, &asn_DEF_T3);
	cross(&asn_DEF_T4, &asn_DEF_F4);
	cross(&asn_DEF_F4, &asn_DEF_T4);
	cross(&asn_DEF_T5, &asn_DEF_F5);
	cross(&asn_DEF_F5, &asn_DEF_T5);
	cross(&asn_DEF_T6, &asn_DEF_F6);
	cross(&asn_DEF_F6, &asn_DEF_T6);
	cross(&asn_DEF_T7, &asn_DEF_F7);
	cross(&asn_DEF_F7, &asn_DEF_T7);
	cross(&asn_DEF_T8, &asn_DEF_F8);
	cross(&asn_DEF_F8, &asn_DEF_T8);
	cross(&asn_DEF_T9, &asn_DEF_F9);
	cross(&asn_DEF_F9, &asn_DEF_T9);
	cross(&asn_DEF_Tp, &asn_DEF_F3);
	cross(&asn_DEF_F3, &asn_DEF_Tp);
	return 0;
}
