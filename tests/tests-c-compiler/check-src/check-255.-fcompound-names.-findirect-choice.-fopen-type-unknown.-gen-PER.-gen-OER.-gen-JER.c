/*
 * A dotted identifier path (X.682 10.7-10.10, see
 * 255-open-type-dotted-id-unknown-OK.asn1) with -findirect-choice (the
 * CHOICE alternative that holds the identifier is a pointer) and
 * -fopen-type-unknown: an identifier that the extensible set does not have
 * selects the unknown alternative, which every codec keeps as received.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <U-Choice.h>
#include <U-Opt.h>
#include <U-Back.h>
#include <U-Top.h>

typedef void(setid_f)(void *st, asn_int_t id);
typedef int(kind_f)(const void *st);	/* 1 BOOLEAN, 2 INTEGER, 3 unknown */

#define KINDS(NAME, T, VP, IDP)                                            \
	static int kind_##NAME(const void *st) {                               \
		const T *s = (const T *)st;                                        \
		return (int)(VP)->present;                                         \
	}                                                                      \
	static void set_##NAME(void *st, asn_int_t id) {                       \
		T *s = (T *)st;                                                    \
		*(IDP) = id;                                                       \
	}

KINDS(choice, U_Choice_t, s->v, &s->sel.choice.x->id)
KINDS(top, U_Top_t, &s->v, &s->id)
KINDS(opt, U_Opt_t, s->v, &s->n->id)
KINDS(back, U_Back_t, &s->v, &s->ext1->n.id)

static const enum asn_transfer_syntax syntaxes[] = {
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
	ATS_DER, ATS_BER, ATS_BASIC_XER
};
#define NSYN (sizeof(syntaxes) / sizeof(syntaxes[0]))

static void
check_type(asn_TYPE_descriptor_t *td, kind_f *kind, setid_f *set,
           const char *json_known) {
	void *a = 0;
	void *b;
	size_t i;
	char err[100];
	size_t errlen = sizeof(err);
	asn_dec_rval_t rv;

	/* the identifier the set has: the INTEGER alternative */
	rv = asn_decode(0, ATS_JER, td, &a, json_known, strlen(json_known));
	assert(rv.code == RC_OK);
	assert(kind(a) == 2);
	assert(asn_check_constraints(td, a, err, &errlen) == 0);
	for(i = 0; i < NSYN; i++) {
		asn_encode_to_new_buffer_result_t er =
		    asn_encode_to_new_buffer(0, syntaxes[i], td, a);
		assert(er.buffer && er.result.encoded > 0);
		b = 0;
		rv = asn_decode(0, syntaxes[i], td, &b, er.buffer,
		                (size_t)er.result.encoded);
		assert(rv.code == RC_OK);
		assert(kind(b) == 2);
		ASN_STRUCT_FREE(*td, b);
		free(er.buffer);
	}

	/*
	 * an identifier the set does not have: the unknown alternative (not
	 * in XER, the last syntax: the encoder wrote the INTEGER element)
	 */
	set(a, 99);
	for(i = 0; i + 1 < NSYN; i++) {
		asn_encode_to_new_buffer_result_t er =
		    asn_encode_to_new_buffer(0, syntaxes[i], td, a);
		asn_encode_to_new_buffer_result_t er2;
		assert(er.buffer && er.result.encoded > 0);
		b = 0;
		rv = asn_decode(0, syntaxes[i], td, &b, er.buffer,
		                (size_t)er.result.encoded);
		assert(rv.code == RC_OK);
		assert(kind(b) == 3);
		errlen = sizeof(err);
		assert(asn_check_constraints(td, b, err, &errlen) == 0);
		er2 = asn_encode_to_new_buffer(0, syntaxes[i], td, b);
		assert(er2.buffer && er2.result.encoded == er.result.encoded);
		assert(memcmp(er.buffer, er2.buffer, (size_t)er.result.encoded) == 0);
		ASN_STRUCT_FREE(*td, b);
		free(er.buffer);
		free(er2.buffer);
	}
	/* the INTEGER alternative with such an identifier: it selects unknown */
	errlen = sizeof(err);
	assert(asn_check_constraints(td, a, err, &errlen) != 0);
	/* the identifier of another alternative than the one present */
	set(a, 1);
	errlen = sizeof(err);
	assert(asn_check_constraints(td, a, err, &errlen) != 0);
	ASN_STRUCT_FREE(*td, a);
}

int
main(void) {
	check_type(&asn_DEF_U_Top, kind_top, set_top,
	           "{\"id\":2,\"v\":7}");
	check_type(&asn_DEF_U_Choice, kind_choice, set_choice,
	           "{\"sel\":{\"x\":{\"id\":2}},\"v\":7}");
	check_type(&asn_DEF_U_Opt, kind_opt, set_opt,
	           "{\"n\":{\"id\":2},\"v\":7}");
	check_type(&asn_DEF_U_Back, kind_back, set_back,
	           "{\"v\":7,\"n\":{\"id\":2}}");
	return 0;
}
