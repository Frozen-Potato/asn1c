/*
 * Random filling of strings and lists whose SIZE has a huge upper bound asks
 * for no more than the length it is given (see 2623-huge-size-filled-OK.asn1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <Osa.h>
#include <Bsa.h>
#include <Iaa.h>
#include <U8a.h>
#include <Bma.h>
#include <Una.h>
#include <Nua.h>
#include <Soa.h>
#include <Sea.h>
#include <Osb.h>
#include <Bsb.h>
#include <Iab.h>
#include <U8b.h>
#include <Bmb.h>
#include <Unb.h>
#include <Nub.h>
#include <Sob.h>
#include <Seb.h>
#include <Osc.h>
#include <Bsc.h>
#include <Iac.h>
#include <U8c.h>
#include <Bmc.h>
#include <Unc.h>
#include <Nuc.h>
#include <Soc.h>
#include <Sec.h>
#include <Osd.h>
#include <Bsd.h>
#include <Iad.h>
#include <U8d.h>
#include <Bmd.h>
#include <Und.h>
#include <Nud.h>
#include <Sod.h>
#include <Sed.h>

static const asn_TYPE_descriptor_t *const types[] = {
	&asn_DEF_Osa,
	&asn_DEF_Bsa,
	&asn_DEF_Iaa,
	&asn_DEF_U8a,
	&asn_DEF_Bma,
	&asn_DEF_Una,
	&asn_DEF_Nua,
	&asn_DEF_Soa,
	&asn_DEF_Sea,
	&asn_DEF_Osb,
	&asn_DEF_Bsb,
	&asn_DEF_Iab,
	&asn_DEF_U8b,
	&asn_DEF_Bmb,
	&asn_DEF_Unb,
	&asn_DEF_Nub,
	&asn_DEF_Sob,
	&asn_DEF_Seb,
	&asn_DEF_Osc,
	&asn_DEF_Bsc,
	&asn_DEF_Iac,
	&asn_DEF_U8c,
	&asn_DEF_Bmc,
	&asn_DEF_Unc,
	&asn_DEF_Nuc,
	&asn_DEF_Soc,
	&asn_DEF_Sec,
	&asn_DEF_Osd,
	&asn_DEF_Bsd,
	&asn_DEF_Iad,
	&asn_DEF_U8d,
	&asn_DEF_Bmd,
	&asn_DEF_Und,
	&asn_DEF_Nud,
	&asn_DEF_Sod,
	&asn_DEF_Sed,
};

int
main() {
	size_t i, k;
	for(k = 0; k < sizeof(types) / sizeof(types[0]); k++) {
		for(i = 0; i < 60; i++) {
			void *st = 0;
			size_t limit = i % 2 ? 8 : 100;
			asn_encode_to_new_buffer_result_t r;

			assert(!asn_random_fill(types[k], &st, limit));
			assert(!asn_check_constraints(types[k], st, 0, 0));
			r = asn_encode_to_new_buffer(0, ATS_UNALIGNED_BASIC_PER,
						     types[k], st);
			assert(r.buffer);
			/* (four octets a character at most, and a count) */
			assert(r.result.encoded < 2000);
			free(r.buffer);
			ASN_STRUCT_FREE(*types[k], st);
		}
	}
	return 0;
}
