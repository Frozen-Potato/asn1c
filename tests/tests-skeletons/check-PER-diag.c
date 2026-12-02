/*
 * Check the optional PER/APER decode diagnostics (asn_codec_ctx_t::diag):
 * the reason, the type name, and that the decoder results are exactly the
 * same with and without the diagnostics enabled.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <INTEGER.h>
#include <NativeInteger.h>
#include <NativeEnumerated.h>
#include <OCTET_STRING.h>
#include <per_decoder.h>

enum variant { V_UPER, V_APER };

static asn_dec_rval_t
decode(enum variant v, asn_codec_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
       void **sptr, const uint8_t *buf, size_t size) {
	if(v == V_UPER)
		return uper_decode(ctx, td, sptr, buf, size, 0, 0);
	return aper_decode(ctx, td, sptr, buf, size, 0, 0);
}

/*
 * Decode twice, with and without diag, check that the results are identical
 * and that the diagnostics match the expectations.
 */
static void
check(const char *what, enum variant v, const asn_TYPE_descriptor_t *td,
      const uint8_t *buf, size_t size, enum asn_dec_rval_code_e exp_code,
      asn_dec_diag_reason_e exp_reason, const char *exp_name,
      size_t max_stack_size) {
	asn_codec_ctx_t ctx_plain;
	asn_codec_ctx_t ctx_diag;
	asn_dec_diag_t diag;
	asn_dec_rval_t r_plain;
	asn_dec_rval_t r_diag;
	void *s_plain = 0;
	void *s_diag = 0;

	printf("%s (%s)\n", what, v == V_UPER ? "UPER" : "APER");

	memset(&ctx_plain, 0, sizeof(ctx_plain));
	memset(&ctx_diag, 0, sizeof(ctx_diag));
	memset(&diag, 0, sizeof(diag));
	assert(ctx_plain.diag == 0);
	ctx_plain.max_stack_size = max_stack_size;
	ctx_diag.max_stack_size = max_stack_size;
	ctx_diag.diag = &diag;

	r_plain = decode(v, &ctx_plain, td, &s_plain, buf, size);
	r_diag = decode(v, &ctx_diag, td, &s_diag, buf, size);

	assert(r_plain.code == exp_code);
	assert(r_diag.code == r_plain.code);
	assert(r_diag.consumed == r_plain.consumed);
	assert(ctx_diag.diag == &diag); /* The caller's ctx is not touched */

	assert(diag.reason == exp_reason);
	if(exp_reason == ASN_DDR_NONE) {
		assert(diag.type_name == 0);
	} else {
		assert(diag.type_name != 0);
		assert(strcmp(diag.type_name, exp_name) == 0);
		assert(diag.bit_offset >= -1);
	}

	/* The first failure wins: an already recorded one is kept */
	if(exp_code != RC_OK) {
		asn_dec_diag_t pre;
		asn_dec_rval_t r_pre;
		void *s_pre = 0;

		memset(&pre, 0, sizeof(pre));
		pre.reason = ASN_DDR_OTHER;
		pre.type_name = "preset";
		pre.bit_offset = 7;
		ctx_diag.diag = &pre;
		r_pre = decode(v, &ctx_diag, td, &s_pre, buf, size);
		assert(r_pre.code == r_plain.code);
		assert(r_pre.consumed == r_plain.consumed);
		assert(pre.reason == ASN_DDR_OTHER);
		assert(strcmp(pre.type_name, "preset") == 0);
		assert(pre.bit_offset == 7);
		ASN_STRUCT_FREE(*td, s_pre);
	}

	ASN_STRUCT_FREE(*td, s_plain);
	ASN_STRUCT_FREE(*td, s_diag);
}

static void
check_both(const char *what, const asn_TYPE_descriptor_t *td,
           const uint8_t *buf, size_t size, enum asn_dec_rval_code_e exp_code,
           asn_dec_diag_reason_e exp_reason, const char *exp_name) {
	check(what, V_UPER, td, buf, size, exp_code, exp_reason, exp_name, 0);
	check(what, V_APER, td, buf, size, exp_code, exp_reason, exp_name, 0);
}

int
main(void) {
	asn_per_constraints_t range_0_10;
	asn_per_constraints_t size_1_255;
	asn_per_constraints_t enum_3;
	asn_INTEGER_enum_map_t emap[3];
	asn_INTEGER_specifics_t especs;
	asn_TYPE_descriptor_t td_int;
	asn_TYPE_descriptor_t td_enum;
	asn_TYPE_descriptor_t td_os;
	asn_TYPE_descriptor_t td_native;
	static const uint8_t out_of_range[] = { 0xf0 };	/* 4 bits: 15 */
	static const uint8_t in_range[] = { 0x50 };	/* 4 bits: 5 */
	static const uint8_t big_native[] = {
		0x09, 0x01, 0, 0, 0, 0, 0, 0, 0, 0	/* 2^64 */
	};
	static const uint8_t short_os[] = { 0x05, 'a', 'b' };
	static const uint8_t good_os[] = { 0x01, 'a', 'b' };
	static const uint8_t bad_enum[] = { 0xc0 };	/* 2 bits: 3 */
	static const uint8_t good_enum[] = { 0x40 };	/* 2 bits: 1 */
	static const uint8_t nothing[] = { 0 };
	asn_codec_ctx_t ctx_nodiag;
	asn_dec_rval_t rv;
	void *sptr = 0;

	memset(&range_0_10, 0, sizeof(range_0_10));
	range_0_10.value.flags = APC_CONSTRAINED;
	range_0_10.value.range_bits = 4;
	range_0_10.value.effective_bits = 4;
	range_0_10.value.lower_bound = 0;
	range_0_10.value.upper_bound = 10;

	memset(&size_1_255, 0, sizeof(size_1_255));
	size_1_255.size.flags = APC_CONSTRAINED;
	size_1_255.size.range_bits = 8;
	size_1_255.size.effective_bits = 8;
	size_1_255.size.lower_bound = 1;
	size_1_255.size.upper_bound = 255;
	size_1_255.value.flags = APC_UNCONSTRAINED;
	size_1_255.value.range_bits = -1;
	size_1_255.value.effective_bits = -1;

	memset(&enum_3, 0, sizeof(enum_3));
	enum_3.value.flags = APC_CONSTRAINED;
	enum_3.value.range_bits = 2;
	enum_3.value.effective_bits = 2;
	enum_3.value.lower_bound = 0;
	enum_3.value.upper_bound = 2;

	memset(emap, 0, sizeof(emap));
	emap[0].nat_value = 0;
	emap[1].nat_value = 1;
	emap[2].nat_value = 2;
	memset(&especs, 0, sizeof(especs));
	especs.value2enum = emap;
	especs.map_count = 3;
	especs.field_width = sizeof(int);

	td_int = asn_DEF_INTEGER;
	td_int.encoding_constraints.per_constraints = &range_0_10;
	td_native = asn_DEF_NativeInteger;
	td_enum = asn_DEF_NativeEnumerated;
	td_enum.encoding_constraints.per_constraints = &enum_3;
	td_enum.specifics = &especs;
	td_os = asn_DEF_OCTET_STRING;
	td_os.encoding_constraints.per_constraints = &size_1_255;

	check_both("INTEGER out of range", &td_int, out_of_range,
	           sizeof(out_of_range), RC_FAIL, ASN_DDR_INT_RANGE,
	           asn_DEF_INTEGER.name);
	check_both("INTEGER in range", &td_int, in_range, sizeof(in_range),
	           RC_OK, ASN_DDR_NONE, 0);
	check_both("NativeInteger does not fit", &td_native, big_native,
	           sizeof(big_native), RC_FAIL, ASN_DDR_INT_RANGE,
	           asn_DEF_NativeInteger.name);
	check_both("OCTET STRING length longer than the data", &td_os, short_os,
	           sizeof(short_os), RC_WMORE, ASN_DDR_TRUNCATED,
	           asn_DEF_OCTET_STRING.name);
	check_both("OCTET STRING ok", &td_os, good_os, sizeof(good_os), RC_OK,
	           ASN_DDR_NONE, 0);
	check_both("ENUMERATED index out of range", &td_enum, bad_enum,
	           sizeof(bad_enum), RC_FAIL, ASN_DDR_ENUM_INDEX,
	           asn_DEF_NativeEnumerated.name);
	check_both("ENUMERATED ok", &td_enum, good_enum, sizeof(good_enum),
	           RC_OK, ASN_DDR_NONE, 0);
	check_both("Truncated INTEGER", &td_int, nothing, 0, RC_WMORE,
	           ASN_DDR_TRUNCATED, asn_DEF_INTEGER.name);

	/* A ctx copy made for the stack limit keeps the diag pointer */
	check("INTEGER out of range, stack limit", V_UPER, &td_int,
	      out_of_range, sizeof(out_of_range), RC_FAIL, ASN_DDR_INT_RANGE,
	      asn_DEF_INTEGER.name, 1 << 20);
	check("INTEGER out of range, stack limit", V_APER, &td_int,
	      out_of_range, sizeof(out_of_range), RC_FAIL, ASN_DDR_INT_RANGE,
	      asn_DEF_INTEGER.name, 1 << 20);

	/* A ctx without the diag member set works as before */
	memset(&ctx_nodiag, 0, sizeof(ctx_nodiag));
	rv = uper_decode(&ctx_nodiag, &td_int, &sptr, out_of_range,
	                 sizeof(out_of_range), 0, 0);
	assert(rv.code == RC_FAIL);
	ASN_STRUCT_FREE(td_int, sptr);

	printf("PASS\n");
	return 0;
}
