#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <T.h>
#include <U.h>

/*
 * The C names of inline types written in objects do not take the words of
 * comments in them (X.680 12.6.1); quoted strings stay.
 */

static const enum asn_transfer_syntax syntax[] = {
	ATS_DER, ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
	ATS_CANONICAL_OER, ATS_CANONICAL_XER, ATS_JER_MINIFIED
};

static void
check(const char *json, int present) {
	T_t *st = 0;
	unsigned int i;
	asn_dec_rval_t rv;

	rv = asn_decode(0, ATS_JER, &asn_DEF_T, (void **)&st,
		json, strlen(json));
	assert(rv.code == RC_OK);
	assert((int)st->v.present == present);
	assert(asn_check_constraints(&asn_DEF_T, st, 0, 0) == 0);
	for(i = 0; i < sizeof(syntax) / sizeof(syntax[0]); i++) {
		uint8_t buf[256];
		void *back = 0;
		asn_enc_rval_t er = asn_encode_to_buffer(0, syntax[i],
			&asn_DEF_T, st, buf, sizeof(buf));
		assert(er.encoded > 0 && (size_t)er.encoded <= sizeof(buf));
		rv = asn_decode(0, syntax[i], &asn_DEF_T, &back,
			buf, er.encoded);
		assert(rv.code == RC_OK);
		assert(asn_DEF_T.op->compare_struct(&asn_DEF_T, st, back) == 0);
		ASN_STRUCT_FREE(asn_DEF_T, back);
	}
	ASN_STRUCT_FREE(asn_DEF_T, st);
}

int
main() {
	check("{\"id\":1,\"v\":[1,2]}", T__v_PR_SEQUENCE_OF_INTEGER);
	check("{\"id\":2,\"v\":[true]}", T__v_PR_SET_OF_BOOLEAN);
	check("{\"id\":3,\"v\":{\"a\":1}}",
		T__v_PR_CHOICE_a_INTEGER_b_BOOLEAN_);
	check("{\"id\":4,\"v\":\"g\"}", T__v_PR_ENUMERATED_r_g_);
	check("{\"id\":5,\"v\":{\"value\":\"80\",\"length\":1}}",
		T__v_PR_BIT_STRING_x_0_);
	check("{\"id\":6,\"v\":\"AB\"}", T__v_PR_OCTET_STRING_SIZE_1_2_);
	check("{\"id\":7,\"v\":\"a--b/\"}", T__v_PR_UTF8String_PATTERN_a_b_c_);
	check("{\"id\":8,\"v\":\"-/\"}", T__v_PR_IA5String_FROM_);
	/* the words of the DEFAULT string stay, the comment after it not */
	check("{\"id\":9,\"v\":{\"t\":true}}",
		T__v_PR_SEQUENCE_s_UTF8String_DEFAULT_x_y_t_BOOLEAN_);
	check("{\"id\":10,\"v\":4}", T__v_PR_INTEGER_0_5_);
	check("{\"id\":11,\"v\":{\"a\":true,\"b\":false}}",
		T__v_PR_SEQUENCE_a_BOOLEAN_b_BOOLEAN_);
	assert(U__v_PR_SEQUENCE_a_INTEGER_1_9_b_BOOLEAN_ != U__v_PR_NOTHING);
	return 0;
}
