/*-
 * The "predefined" case of EMBEDDED PDV and CHARACTER STRING.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <PDV_predefined.h>

/*
 * Both types are a SEQUENCE of identification (elements[0], a CHOICE whose
 * elements[0] is syntaxes, a SEQUENCE of abstract and transfer) and of
 * data-value or string-value (elements[1], an OCTET STRING), all held in
 * place.
 */

static const asn_PDV_predefined_specifics_t *
PDV_predefined_specifics(const asn_TYPE_descriptor_t *td) {
	return (const asn_PDV_predefined_specifics_t *)td->specifics;
}

static int
PDV_predefined_oid_is(const OBJECT_IDENTIFIER_t *oid, const uint8_t *bytes,
		size_t size) {
	return oid->buf != 0 && oid->size == size
		&& memcmp(oid->buf, bytes, size) == 0;
}

static int
PDV_predefined_oid_set(OBJECT_IDENTIFIER_t *oid, const uint8_t *bytes,
		size_t size) {
	uint8_t *buf = (uint8_t *)MALLOC(size + 1);

	if(!buf) return -1;
	memcpy(buf, bytes, size);
	buf[size] = 0;
	FREEMEM(oid->buf);
	oid->buf = buf;
	oid->size = size;
	return 0;
}

/* Whether identification of the value is the one the constraint fixes */
static int
PDV_predefined_is_fixed(const asn_TYPE_descriptor_t *td, const void *sptr) {
	const asn_PDV_predefined_specifics_t *specs =
		PDV_predefined_specifics(td);
	const asn_TYPE_member_t *idm = &td->elements[0];
	const char *choice = (const char *)sptr + idm->memb_offset;
	const asn_TYPE_member_t *syntaxes;
	const char *seq;

	if(CHOICE_variant_get_presence(idm->type, choice)
	   != specs->identification)
		return 0;
	if(specs->identification != ASN_PDV_PREDEFINED_SYNTAXES)
		return 1;
	syntaxes = &idm->type->elements[0];
	seq = choice + syntaxes->memb_offset;
	return PDV_predefined_oid_is(
			(const OBJECT_IDENTIFIER_t *)(seq
				+ syntaxes->type->elements[0].memb_offset),
			specs->abstract, specs->abstract_size)
		&& PDV_predefined_oid_is(
			(const OBJECT_IDENTIFIER_t *)(seq
				+ syntaxes->type->elements[1].memb_offset),
			specs->transfer, specs->transfer_size);
}

/* Set identification to the value the constraint fixes */
static int
PDV_predefined_set(const asn_TYPE_descriptor_t *td, void *sptr) {
	const asn_PDV_predefined_specifics_t *specs =
		PDV_predefined_specifics(td);
	const asn_TYPE_member_t *idm = &td->elements[0];
	char *choice = (char *)sptr + idm->memb_offset;
	const asn_TYPE_member_t *syntaxes;
	char *seq;

	/* Frees another alternative which the structure may hold */
	if(CHOICE_variant_set_presence(idm->type, choice,
				       specs->identification))
		return -1;
	if(specs->identification != ASN_PDV_PREDEFINED_SYNTAXES)
		return 0;
	syntaxes = &idm->type->elements[0];
	seq = choice + syntaxes->memb_offset;
	if(PDV_predefined_oid_set(
		(OBJECT_IDENTIFIER_t *)(seq
			+ syntaxes->type->elements[0].memb_offset),
		specs->abstract, specs->abstract_size))
		return -1;
	return PDV_predefined_oid_set(
		(OBJECT_IDENTIFIER_t *)(seq
			+ syntaxes->type->elements[1].memb_offset),
		specs->transfer, specs->transfer_size);
}

int
PDV_predefined_identification_check(const asn_TYPE_descriptor_t *td,
		const void *sptr, asn_app_constraint_failed_f *ctfailcb,
		void *app_key) {
	if(sptr && !PDV_predefined_is_fixed(td, sptr)) {
		ASN__CTFAIL(app_key, td, sptr,
			"%s: identification is not the one the type fixes "
			"(%s:%d)", td->name, __FILE__, __LINE__);
		return -1;
	}
	return 0;
}

int
PDV_predefined_constraint(const asn_TYPE_descriptor_t *td, const void *sptr,
		asn_app_constraint_failed_f *ctfailcb, void *app_key) {
	if(PDV_predefined_identification_check(td, sptr, ctfailcb, app_key))
		return -1;
	return SEQUENCE_constraint(td, sptr, ctfailcb, app_key);
}

#ifndef ASN_DISABLE_OER_SUPPORT

asn_dec_rval_t
PDV_predefined_decode_oer(const asn_codec_ctx_t *opt_codec_ctx,
		const asn_TYPE_descriptor_t *td,
		const asn_oer_constraints_t *constraints, void **sptr,
		const void *ptr, size_t size) {
	const asn_PDV_predefined_specifics_t *specs =
		PDV_predefined_specifics(td);
	void *value;
	asn_dec_rval_t rval;

	(void)constraints;
	if(!*sptr) {
		asn__struct_new(sptr, specs->spec.struct_size);
		if(!*sptr) ASN__DECODE_FAILED;
	}
	value = (char *)*sptr + td->elements[1].memb_offset;
	rval = asn_DEF_OCTET_STRING.op->oer_decoder(opt_codec_ctx,
		&asn_DEF_OCTET_STRING, 0, &value, ptr, size);
	if(rval.code != RC_OK) return rval;
	if(PDV_predefined_set(td, *sptr)) ASN__DECODE_FAILED;
	return rval;
}

asn_enc_rval_t
PDV_predefined_encode_oer(const asn_TYPE_descriptor_t *td,
		const asn_oer_constraints_t *constraints, const void *sptr,
		asn_app_consume_bytes_f *cb, void *app_key) {
	(void)constraints;
	if(!sptr || !PDV_predefined_is_fixed(td, sptr)) ASN__ENCODE_FAILED;
	return asn_DEF_OCTET_STRING.op->oer_encoder(&asn_DEF_OCTET_STRING, 0,
		(const char *)sptr + td->elements[1].memb_offset, cb, app_key);
}

#endif	/* ASN_DISABLE_OER_SUPPORT */

#ifndef ASN_DISABLE_PER_SUPPORT

static asn_dec_rval_t
PDV_predefined_decode_per(per_type_decoder_f *octets,
		const asn_codec_ctx_t *opt_codec_ctx,
		const asn_TYPE_descriptor_t *td, void **sptr,
		asn_per_data_t *pd) {
	const asn_PDV_predefined_specifics_t *specs =
		PDV_predefined_specifics(td);
	void *value;
	asn_dec_rval_t rval;

	if(!*sptr) {
		asn__struct_new(sptr, specs->spec.struct_size);
		if(!*sptr) ASN__DECODE_FAILED;
	}
	value = (char *)*sptr + td->elements[1].memb_offset;
	rval = octets(opt_codec_ctx, &asn_DEF_OCTET_STRING, 0, &value, pd);
	if(rval.code != RC_OK) return rval;
	if(PDV_predefined_set(td, *sptr)) ASN__DECODE_FAILED;
	return rval;
}

asn_dec_rval_t
PDV_predefined_decode_uper(const asn_codec_ctx_t *opt_codec_ctx,
		const asn_TYPE_descriptor_t *td,
		const asn_per_constraints_t *constraints, void **sptr,
		asn_per_data_t *pd) {
	(void)constraints;
	return PDV_predefined_decode_per(
		asn_DEF_OCTET_STRING.op->uper_decoder, opt_codec_ctx, td,
		sptr, pd);
}

asn_dec_rval_t
PDV_predefined_decode_aper(const asn_codec_ctx_t *opt_codec_ctx,
		const asn_TYPE_descriptor_t *td,
		const asn_per_constraints_t *constraints, void **sptr,
		asn_per_data_t *pd) {
	(void)constraints;
	return PDV_predefined_decode_per(
		asn_DEF_OCTET_STRING.op->aper_decoder, opt_codec_ctx, td,
		sptr, pd);
}

asn_enc_rval_t
PDV_predefined_encode_uper(const asn_TYPE_descriptor_t *td,
		const asn_per_constraints_t *constraints, const void *sptr,
		asn_per_outp_t *po) {
	(void)constraints;
	if(!sptr || !PDV_predefined_is_fixed(td, sptr)) ASN__ENCODE_FAILED;
	return asn_DEF_OCTET_STRING.op->uper_encoder(&asn_DEF_OCTET_STRING, 0,
		(const char *)sptr + td->elements[1].memb_offset, po);
}

asn_enc_rval_t
PDV_predefined_encode_aper(const asn_TYPE_descriptor_t *td,
		const asn_per_constraints_t *constraints, const void *sptr,
		asn_per_outp_t *po) {
	(void)constraints;
	if(!sptr || !PDV_predefined_is_fixed(td, sptr)) ASN__ENCODE_FAILED;
	return asn_DEF_OCTET_STRING.op->aper_encoder(&asn_DEF_OCTET_STRING, 0,
		(const char *)sptr + td->elements[1].memb_offset, po);
}

#endif	/* ASN_DISABLE_PER_SUPPORT */

asn_random_fill_result_t
PDV_predefined_random_fill(const asn_TYPE_descriptor_t *td, void **sptr,
		const asn_encoding_constraints_t *constraints,
		size_t max_length) {
	const asn_PDV_predefined_specifics_t *specs =
		PDV_predefined_specifics(td);
	asn_random_fill_result_t result_failed = {ARFILL_FAILED, 0};
	asn_random_fill_result_t result_skipped = {ARFILL_SKIPPED, 0};
	asn_random_fill_result_t res;
	void *st = *sptr;
	void *value;

	(void)constraints;
	if(max_length == 0 && !st) return result_skipped;
	if(!st) {
		st = CALLOC(1, specs->spec.struct_size);
		if(!st) return result_failed;
	}
	value = (char *)st + td->elements[1].memb_offset;
	res = asn_DEF_OCTET_STRING.op->random_fill(&asn_DEF_OCTET_STRING,
		&value, 0, max_length);
	if(res.code == ARFILL_OK && PDV_predefined_set(td, st))
		res = result_failed;
	if(res.code != ARFILL_OK) {
		/* In place, the holder may not know that there is a value */
		if(st == *sptr) {
			ASN_STRUCT_RESET(*td, st);
		} else {
			ASN_STRUCT_FREE(*td, st);
		}
		return res;
	}
	*sptr = st;
	res.length += 1;
	return res;
}

asn_TYPE_operation_t asn_OP_PDV_predefined = {
    SEQUENCE_free,
    SEQUENCE_print,
    SEQUENCE_compare,
    SEQUENCE_decode_ber,
    SEQUENCE_encode_der,
    SEQUENCE_decode_xer,
    SEQUENCE_encode_xer,
#ifdef ASN_DISABLE_OER_SUPPORT
    0,
    0,
#else
    PDV_predefined_decode_oer,
    PDV_predefined_encode_oer,
#endif  /* ASN_DISABLE_OER_SUPPORT */
#ifdef ASN_DISABLE_PER_SUPPORT
    0, 0, 0, 0,
#else
    PDV_predefined_decode_uper,
    PDV_predefined_encode_uper,
    PDV_predefined_decode_aper,
    PDV_predefined_encode_aper,
#endif  /* ASN_DISABLE_PER_SUPPORT */
    PDV_predefined_random_fill,
    0,  /* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
    SEQUENCE_decode_jer,
    SEQUENCE_encode_jer,
#else
    0,
    0,
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
    0,    /* default_cmp */
    0,    /* jer_produces_null */
    SEQUENCE_encode_der
};
