#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <asn_random_fill.h>
#include <Flat.h>
#include <After.h>
#include <Multi.h>
#include <Opt.h>
#include <OptId.h>
#include <Absent.h>
#include <AbsentM.h>
#include <Dflt.h>
#include <Ext.h>
#include <ExtAdd.h>
#include <Grp.h>
#include <Set.h>
#include <Up.h>
#include <Up2.h>
#include <Dot.h>
#include <En.h>
#include <Oi.h>

/*
 * Row 509: the random fill of a member typed by a value field with a component
 * relation constraint gives it the value of the row the id selects, so every
 * filled value passes asn_check_constraints() and round trips through every
 * codec. Asserts that the fills do not repeat one id (the value is drawn from
 * the rows, not fixed).
 */

static const enum asn_transfer_syntax codecs[] = {
	ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER,
	ATS_BASIC_OER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER
};

#define	FILLS	300

static void
fills(const char *name, const asn_TYPE_descriptor_t *td) {
	int round, distinct = 0;
	char prev[512] = "";
	for(round = 0; round < FILLS; round++) {
		void *src = NULL;
		size_t i;
		char errbuf[256];
		size_t errlen = sizeof(errbuf);
		asn_encode_to_new_buffer_result_t xr;
		if(asn_random_fill(td, &src, 64) != 0 || !src) {
			fprintf(stderr, "%s: random fill %d\n", name, round);
			abort();
		}
		if(asn_check_constraints(td, src, errbuf, &errlen) != 0) {
			fprintf(stderr, "%s: fill %d: %s\n", name, round, errbuf);
			abort();
		}
		xr = asn_encode_to_new_buffer(NULL, ATS_CANONICAL_XER, td, src);
		if(xr.result.encoded > 0 && xr.buffer
		   && (size_t)xr.result.encoded < sizeof(prev)) {
			if(strncmp(prev, (const char *)xr.buffer,
				   (size_t)xr.result.encoded)) distinct++;
			memcpy(prev, xr.buffer, (size_t)xr.result.encoded);
			prev[xr.result.encoded] = 0;
		}
		free(xr.buffer);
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
	if(distinct < 3) {
		fprintf(stderr, "%s: the fills do not vary\n", name);
		abort();
	}
}

#define	FILL(T)	fills(#T, &asn_DEF_##T)

int
main(void) {
	FILL(Flat);
	FILL(After);
	FILL(Multi);
	FILL(Opt);
	FILL(OptId);
	FILL(Absent);
	FILL(AbsentM);
	FILL(Dflt);
	FILL(Ext);
	FILL(ExtAdd);
	FILL(Grp);
	FILL(Set);
	FILL(Up);
	FILL(Up2);
	FILL(Dot);
	FILL(En);
	FILL(Oi);
	return 0;
}
