#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <asn_random_fill.h>
#include <asn_SEQUENCE_OF.h>
#include <P.h>
#include <Q.h>
#include <PS.h>
#include <PX.h>
#include <PR.h>
#include <QC.h>
#include <PF.h>
#include <N.h>
#include <E0.h>
#include <CN.h>
#include <NS.h>

/*
 * Row 527: the UPER decoder took a list of more than 200 elements of a
 * constructed type for a compression bomb (the decoders of those types report
 * 0 bits consumed). The bits that the elements take from the stream decide:
 * a list of elements that take bits is accepted at any length (also over 16K
 * and 64K, where the count is fragmented, X.691 11.9.3.8). The memory of the
 * elements that take none is limited for the message (row 664): 40000 are
 * accepted, 200000 are refused (UPER and APER).
 */

#define	N_CODEC	7
static const enum asn_transfer_syntax codecs[N_CODEC] = {
	ATS_BER, ATS_DER, ATS_BASIC_OER, ATS_UNALIGNED_BASIC_PER,
	ATS_ALIGNED_BASIC_PER, ATS_BASIC_XER, ATS_JER
};

/* A list with n random elements (the layout of every list type is the same) */
static void *
make_list(const asn_TYPE_descriptor_t *td, size_t n) {
	void *st = calloc(1, 64);
	asn_anonymous_sequence_ *list = _A_SEQUENCE_FROM_VOID(st);
	size_t i;
	assert(st);
	for(i = 0; i < n; i++) {
		void *e = NULL;
		int ret = asn_random_fill(td->elements[0].type, &e, 100);
		assert(ret == 0 && e);
		(void)ret;
		asn_sequence_add(list, e);
	}
	return st;
}

/* A list of n elements that take bits through every codec the size permits */
static void
accepted(const char *name, const asn_TYPE_descriptor_t *td, size_t n) {
	void *src = make_list(td, n);
	size_t c;
	for(c = 0; c < N_CODEC; c++) {
		asn_encode_to_new_buffer_result_t er;
		void *dst = NULL;
		asn_dec_rval_t rv;
		/* the text codecs are slow: only the shorter lists */
		if(c >= 5 && n > 1000) continue;
		er = asn_encode_to_new_buffer(NULL, codecs[c], td, src);
		if(!er.buffer || er.result.encoded <= 0) {
			fprintf(stderr, "%s n=%lu codec %lu: encode failed\n", name,
			        (unsigned long)n, (unsigned long)c);
			abort();
		}
		rv = asn_decode(NULL, codecs[c], td, &dst, er.buffer,
		                (size_t)er.result.encoded);
		if(rv.code != RC_OK || td->op->compare_struct(td, src, dst) != 0) {
			fprintf(stderr, "%s n=%lu codec %lu: round trip failed (%d)\n",
			        name, (unsigned long)n, (unsigned long)c, (int)rv.code);
			abort();
		}
		ASN_STRUCT_FREE(*td, dst);
		free(er.buffer);
	}
	ASN_STRUCT_FREE(*td, src);
}

/* A list of n elements that take no bit, within the limit or not */
static void
bounded(const char *name, const asn_TYPE_descriptor_t *td, size_t n,
        int accept) {
	void *src = make_list(td, n);
	size_t c;
	for(c = 3; c <= 4; c++) {
		asn_encode_to_new_buffer_result_t er;
		void *dst = NULL;
		asn_dec_rval_t rv;
		er = asn_encode_to_new_buffer(NULL, codecs[c], td, src);
		assert(er.buffer && er.result.encoded > 0);
		rv = asn_decode(NULL, codecs[c], td, &dst, er.buffer,
		                (size_t)er.result.encoded);
		if(accept ? rv.code != RC_OK : rv.code == RC_OK) {
			fprintf(stderr, "%s n=%lu %s: decoded with code %d\n", name,
			        (unsigned long)n, c == 3 ? "UPER" : "APER", (int)rv.code);
			abort();
		}
		ASN_STRUCT_FREE(*td, dst);
		free(er.buffer);
	}
	ASN_STRUCT_FREE(*td, src);
}

int
main(void) {
	static const size_t counts[] = { 1, 200, 201, 1000, 16383, 16384, 16385,
	                                 40000, 70000 };
	size_t i;
	for(i = 0; i < sizeof(counts) / sizeof(counts[0]); i++) {
		size_t n = counts[i];
		accepted("P", &asn_DEF_P, n);
		accepted("Q", &asn_DEF_Q, n);
		accepted("PS", &asn_DEF_PS, n);
		accepted("PX", &asn_DEF_PX, n);
		accepted("QC", &asn_DEF_QC, n);
		if(n <= 300) accepted("PR", &asn_DEF_PR, n);
		if(n <= 40000) {
			bounded("N", &asn_DEF_N, n, 1);
			bounded("E0", &asn_DEF_E0, n, 1);
			bounded("CN", &asn_DEF_CN, n, 1);
			bounded("NS", &asn_DEF_NS, n, 1);
		}
	}
	bounded("N", &asn_DEF_N, 200000, 0);
	bounded("E0", &asn_DEF_E0, 200000, 0);
	bounded("CN", &asn_DEF_CN, 200000, 0);
	bounded("NS", &asn_DEF_NS, 200000, 0);
	accepted("PF", &asn_DEF_PF, 300);
	printf("check-1351: ok\n");
	return 0;
}
