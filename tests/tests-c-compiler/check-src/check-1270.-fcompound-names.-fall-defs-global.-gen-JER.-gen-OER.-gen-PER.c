#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <asn_random_fill.h>
#include <A1.h>
#include <A2.h>
#include <A3.h>
#include <A4.h>
#include <A5.h>
#include <B1.h>
#include <B2.h>
#include <N1.h>
#include <N2.h>
#include <N3.h>
#include <E1.h>
#include <E2.h>
#include <V1.h>
#include <V2.h>

/*
 * The types written in the objects of the sets are inline members of the
 * open type of every type that uses the set; with -fall-defs-global their
 * descriptors are global symbols (asn_DEF_SEQUENCE_OF_BOOLEAN_2 ...). The
 * program links only if no type defines a name another one does, and each
 * type's table refers to its own.
 */

static const enum asn_transfer_syntax codecs[] = {
	ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER,
	ATS_BASIC_OER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER
};

/*
 * Random values of the type are valid and round trip through every codec.
 * At most "invalid" of them may be invalid, and are left out (N3, below).
 */
static void
fills(const char *name, const asn_TYPE_descriptor_t *td, int invalid) {
	int round;
	for(round = 0; round < 60; round++) {
		void *src = NULL;
		size_t i;
		if(asn_random_fill(td, &src, 64) != 0 || !src) {
			fprintf(stderr, "%s: random fill\n", name);
			abort();
		}
		if(asn_check_constraints(td, src, NULL, NULL) != 0) {
			if(invalid-- > 0) {
				ASN_STRUCT_FREE(*td, src);
				continue;
			}
			fprintf(stderr, "%s: constraints\n", name);
			abort();
		}
		for(i = 0; i < sizeof(codecs) / sizeof(codecs[0]); i++) {
			asn_encode_to_new_buffer_result_t er =
				asn_encode_to_new_buffer(NULL, codecs[i], td, src);
			void *dec = NULL;
			asn_dec_rval_t dr;
			if(er.result.encoded < 0 || !er.buffer) {
				fprintf(stderr, "%s codec %zu encode failed\n", name, i);
				abort();
			}
			dr = asn_decode(NULL, codecs[i], td, &dec, er.buffer,
					(size_t)er.result.encoded);
			if(dr.code != RC_OK
			   || asn_check_constraints(td, dec, NULL, NULL) != 0) {
				fprintf(stderr, "%s codec %zu decode code=%d\n", name, i,
					dr.code);
				abort();
			}
			ASN_STRUCT_FREE(*td, dec);
			free(er.buffer);
		}
		ASN_STRUCT_FREE(*td, src);
	}
}

#define	FILLS(T)	fills(#T, &asn_DEF_##T, 0)

/* A CHOICE with an open type alternative has no random fill of it: its
 * other alternative is decoded from XER and checked */
static void
n2(void) {
	const char *xer = "<N2><id>3</id><c><z><true/></z></c></N2>";
	void *dec = NULL;
	asn_dec_rval_t dr = asn_decode(NULL, ATS_BASIC_XER, &asn_DEF_N2, &dec,
				       xer, strlen(xer));
	assert(dr.code == RC_OK);
	assert(asn_check_constraints(&asn_DEF_N2, dec, NULL, NULL) == 0);
	ASN_STRUCT_FREE(asn_DEF_N2, dec);
}

int
main(void) {
	FILLS(A1);
	FILLS(A2);
	FILLS(A3);
	FILLS(A4);
	FILLS(A5);
	FILLS(B1);
	FILLS(B2);
	FILLS(N1);
	n2();
	/* A long list uses up the length of the fill, and a mandatory CHOICE
	 * after that is left empty (KNOWN-ISSUES row 525): about 1 in 100 */
	fills("N3", &asn_DEF_N3, 10);
	FILLS(E1);
	FILLS(E2);
	FILLS(V1);
	FILLS(V2);
	return 0;
}
