/*
 * A parameterized information object set (P { CL : Set } CL ::= { Set EXCEPT
 * S1 }, X.683 8.1, 9.2) written as an element of an object set assignment
 * (X CL ::= { P { S0 } }, also in another module and with a parameterized set
 * in the body of one), in a table constraint from another module, and an
 * object set expression in a table constraint of a parameterized type (see
 * 316-parameterized-object-set-use-OK.asn1). The first was refused ("Type P
 * expects specialization"), the others were not found or refused.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <Ta.h>
#include <Tb.h>
#include <Tc.h>
#include <Td.h>
#include <Te.h>
#include <Tf.h>
#include <Tg.h>
#include <Th.h>
#include <Tw.h>

/* every syntax decodes the bytes of st back to a value equal to st */
static void
round_trips(const asn_TYPE_descriptor_t *td, const void *st) {
	static const enum asn_transfer_syntax syns[] = {
		ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER,
		ATS_UNALIGNED_BASIC_PER, ATS_UNALIGNED_CANONICAL_PER,
		ATS_ALIGNED_BASIC_PER, ATS_ALIGNED_CANONICAL_PER, ATS_BASIC_OER,
		ATS_CANONICAL_OER
	};
	size_t i;
	for(i = 0; i < sizeof(syns) / sizeof(syns[0]); i++) {
		asn_encode_to_new_buffer_result_t r =
			asn_encode_to_new_buffer(0, syns[i], td, st);
		void *back = 0;
		asn_dec_rval_t rv;
		assert(r.buffer && r.result.encoded > 0);
		rv = asn_decode(0, syns[i], td, &back, r.buffer,
				(size_t)r.result.encoded);
		if(rv.code != RC_OK) {
			fprintf(stderr, "%s: syntax %d: cannot decode\n",
				td->name, (int)syns[i]);
			abort();
		}
		if(td->op->compare_struct(td, st, back) != 0
		   || td->op->compare_struct(td, back, st) != 0) {
			fprintf(stderr, "%s: syntax %d: decoded value differs\n",
				td->name, (int)syns[i]);
			abort();
		}
		ASN_STRUCT_FREE(*td, back);
		free(r.buffer);
	}
}

/* the identifiers of a value, -1 ended; the allowed ones, -1 ended */
typedef void (*ids_f)(const void *st, asn_int_t *out);

static int
allowed(const asn_int_t *set, asn_int_t id) {
	for(; *set >= 0; set++)
		if(*set == id) return 1;
	return 0;
}

/*
 * Fill n times: each value checks, every identifier is one of the set, it
 * round-trips, and every identifier of the set is drawn at least once.
 */
static void
fill(const asn_TYPE_descriptor_t *td, ids_f ids, const asn_int_t *set, int n) {
	int seen[16] = {0};
	int k, i;
	for(k = 0; k < n; k++) {
		void *st = 0;
		char errbuf[256];
		size_t errlen = sizeof(errbuf);
		asn_int_t v[8];
		if(asn_random_fill(td, &st, 16) != 0) {
			fprintf(stderr, "%s: random fill failed\n", td->name);
			abort();
		}
		assert(st);
		if(asn_check_constraints(td, st, errbuf, &errlen) != 0) {
			fprintf(stderr, "%s: random value fails: %s\n",
				td->name, errbuf);
			abort();
		}
		ids(st, v);
		for(i = 0; v[i] >= 0; i++) {
			if(!allowed(set, v[i])) {
				fprintf(stderr, "%s: identifier %ld is not in "
					"the set\n", td->name, (long)v[i]);
				abort();
			}
			seen[v[i]] = 1;
		}
		round_trips(td, st);
		ASN_STRUCT_FREE(*td, st);
	}
	for(; *set >= 0; set++) {
		if(!seen[*set]) {
			fprintf(stderr, "%s: identifier %ld is never drawn\n",
				td->name, (long)*set);
			abort();
		}
	}
}

#define IDS1(T) static void ids_##T(const void *p, asn_int_t *o) { \
	o[0] = ((const T##_t *)p)->id; o[1] = -1; }
IDS1(Ta) IDS1(Tb) IDS1(Tc) IDS1(Td) IDS1(Te) IDS1(Tf) IDS1(Tg) IDS1(Th)
IDS1(Tw)

/* a value of the type with the identifier id is accepted iff id is in set */
#define CHECK_IDS(T, set, init) do { \
	asn_int_t id_; \
	for(id_ = 0; id_ <= 7; id_++) { \
		T##_t v_; \
		char eb_[128]; \
		size_t el_ = sizeof(eb_); \
		memset(&v_, 0, sizeof(v_)); \
		v_.id = id_; \
		init; \
		if((asn_check_constraints(&asn_DEF_##T, &v_, eb_, &el_) == 0) \
		   != allowed(set, id_)) { \
			fprintf(stderr, #T ": identifier %ld is %saccepted\n", \
				(long)id_, allowed(set, id_) ? "not " : ""); \
			abort(); \
		} \
	} \
} while(0)

int
main(void) {
	static const asn_int_t sa[] = { 1, 3, -1 };
	static const asn_int_t sc[] = { 1, 3, 5, 6, -1 };
	static const asn_int_t sd[] = { 1, 2, 3, -1 };
	static const asn_int_t sf[] = { 1, 3, 6, -1 };
	static const asn_int_t sw[] = { 1, 2, 3, 4, -1 };

	fill(&asn_DEF_Ta, ids_Ta, sa, 300);
	fill(&asn_DEF_Tb, ids_Tb, sa, 300);
	fill(&asn_DEF_Tc, ids_Tc, sc, 400);
	fill(&asn_DEF_Td, ids_Td, sd, 300);
	fill(&asn_DEF_Te, ids_Te, sa, 300);
	fill(&asn_DEF_Tf, ids_Tf, sf, 300);
	CHECK_IDS(Tg, sa, (void)0);
	CHECK_IDS(Th, sf, (void)0);
	CHECK_IDS(Tw, sw, v_.k = 1);
	(void)ids_Tg; (void)ids_Th; (void)ids_Tw;
	printf("OK\n");
	return 0;
}
