/*
 * The id of a table that is an INTEGER above 63 bits is encoded in PER as
 * the unconstrained INTEGER (X.691 10.3.4: a table constraint is not
 * PER-visible), as DER and OER write it (see
 * 349-table-id-wide-per-OK.asn1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <T.h>

#define BOO "<v><BOOLEAN><true/></BOOLEAN></v>"
#define INT "<v><INTEGER>7</INTEGER></v>"
#define NUL "<v><NULL/></v>"

static const char *const docs[] = {
	"<T><id>1</id>" BOO "</T>",
	"<T><id>9223372036854775808</id>" INT "</T>",
	"<T><id>18446744073709551616</id>" BOO "</T>",
	"<T><id>1180591620717411303424</id>" NUL "</T>",
	"<T><id>-1180591620717411303424</id>" INT "</T>",
	"<T><id>-9223372036854775809</id>" NUL "</T>",
};

static const enum asn_transfer_syntax syn[] = {
	ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
	ATS_BASIC_XER, ATS_JER
};

int
main(void) {
	size_t d, i;

	for(d = 0; d < sizeof(docs) / sizeof(docs[0]); d++) {
		void *st = 0;
		asn_dec_rval_t dr = xer_decode(0, &asn_DEF_T, &st, docs[d],
					       strlen(docs[d]));
		char errbuf[256];
		size_t errlen = sizeof(errbuf);
		assert(dr.code == RC_OK);
		assert(asn_check_constraints(&asn_DEF_T, st, errbuf, &errlen) == 0);

		for(i = 0; i < sizeof(syn) / sizeof(syn[0]); i++) {
			asn_encode_to_new_buffer_result_t e1, e2;
			void *back = 0;
			e1 = asn_encode_to_new_buffer(0, syn[i], &asn_DEF_T, st);
			if(!e1.buffer || e1.result.encoded <= 0)
				fprintf(stderr, "doc %u, syntax %u: encode failed\n",
					(unsigned)d, (unsigned)i);
			assert(e1.buffer && e1.result.encoded > 0);
			dr = asn_decode(0, syn[i], &asn_DEF_T, &back, e1.buffer,
					(size_t)e1.result.encoded);
			assert(dr.code == RC_OK);
			assert(asn_check_constraints(&asn_DEF_T, back, errbuf,
						     &errlen) == 0);
			e2 = asn_encode_to_new_buffer(0, syn[i], &asn_DEF_T, back);
			assert(e2.buffer && e2.result.encoded == e1.result.encoded);
			assert(memcmp(e1.buffer, e2.buffer,
				      (size_t)e1.result.encoded) == 0);
			free(e1.buffer);
			free(e2.buffer);
			ASN_STRUCT_FREE(asn_DEF_T, back);
		}
		ASN_STRUCT_FREE(asn_DEF_T, st);
	}
	return 0;
}
