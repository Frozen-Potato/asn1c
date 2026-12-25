/*-
 * Copyright (c) 2003, 2005, 2006 Lev Walkin <vlm@lionet.info>.
 * All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <ENUMERATED.h>
#include <NativeEnumerated.h>
#include <asn_codecs_prim.h>	/* Encoder and decoder of a primitive type */

/*
 * ENUMERATED basic type description.
 */
static const ber_tlv_tag_t asn_DEF_ENUMERATED_tags[] = {
	(ASN_TAG_CLASS_UNIVERSAL | (10 << 2))
};
asn_TYPE_operation_t asn_OP_ENUMERATED = {
	ASN__PRIMITIVE_TYPE_free,
	INTEGER_print,			/* Implemented in terms of INTEGER */
	INTEGER_compare,		/* Implemented in terms of INTEGER */
	INTEGER_decode_ber,
	INTEGER_encode_der,		/* Implemented in terms of INTEGER */
	INTEGER_decode_xer,		/* This is temporary! */
	INTEGER_encode_xer,
#ifdef	ASN_DISABLE_OER_SUPPORT
	0,
	0,
#else
	ENUMERATED_decode_oer,
	ENUMERATED_encode_oer,
#endif  /* ASN_DISABLE_OER_SUPPORT */
#ifdef	ASN_DISABLE_PER_SUPPORT
	0,
	0,
	0,
	0,
#else
	ENUMERATED_decode_uper,		/* Unaligned PER decoder */
	ENUMERATED_encode_uper,		/* Unaligned PER encoder */
	ENUMERATED_decode_aper,		/* Aligned PER decoder */
	ENUMERATED_encode_aper,		/* Aligned PER encoder */
#endif	/* ASN_DISABLE_PER_SUPPORT */
	ENUMERATED_random_fill,
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	ENUMERATED_decode_jer,
	ENUMERATED_encode_jer
#else
	0,
	0
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
};
asn_TYPE_descriptor_t asn_DEF_ENUMERATED = {
	"ENUMERATED",
	"ENUMERATED",
	&asn_OP_ENUMERATED,
	asn_DEF_ENUMERATED_tags,
	sizeof(asn_DEF_ENUMERATED_tags) / sizeof(asn_DEF_ENUMERATED_tags[0]),
	asn_DEF_ENUMERATED_tags,	/* Same as above */
	sizeof(asn_DEF_ENUMERATED_tags) / sizeof(asn_DEF_ENUMERATED_tags[0]),
	{ 0, 0, asn_generic_no_constraint, 0, 0, 0 },
	0, 0,	/* No members */
	0	/* No specifics */
};


#ifndef  ASN_DISABLE_OER_SUPPORT

asn_dec_rval_t
ENUMERATED_decode_oer(const asn_codec_ctx_t *opt_codec_ctx,
                      const asn_TYPE_descriptor_t *td,
                      const asn_oer_constraints_t *constraints, void **sptr,
                      const void *ptr, size_t size) {
    asn_dec_rval_t rval;
    ENUMERATED_t *st = (ENUMERATED_t *)*sptr;
    asn_int_t value;
    void *vptr = &value;

    if(!st) {
        st = (ENUMERATED_t *)asn__struct_new(sptr, sizeof(*st));
		if(!st) ASN__DECODE_FAILED;
	}

    rval = NativeEnumerated_decode_oer(opt_codec_ctx, td, constraints,
                                       (void **)&vptr, ptr, size);
    if(rval.code == RC_OK) {
        if(asn_imax2INTEGER(st, value)) {
            rval.code = RC_FAIL;
        }
    }
    return rval;
}

asn_enc_rval_t
ENUMERATED_encode_oer(const asn_TYPE_descriptor_t *td,
                      const asn_oer_constraints_t *constraints,
                      const void *sptr, asn_app_consume_bytes_f *cb,
                      void *app_key) {
    const ENUMERATED_t *st = sptr;
	asn_int_t value;
	asn_enc_rval_t er;

	/* X.696 11: a value without octets is no number */
	if(!st || !st->buf || !st->size || asn_INTEGER2int64(st, &value)) {
        ASN__ENCODE_FAILED;
    }

    er = NativeEnumerated_encode_oer(td, constraints, &value, cb, app_key);
    if(er.structure_ptr == &value) er.structure_ptr = sptr;
    return er;
}

#endif  /* ASN_DISABLE_OER_SUPPORT */

#ifndef  ASN_DISABLE_PER_SUPPORT

asn_dec_rval_t
ENUMERATED_decode_uper(const asn_codec_ctx_t *opt_codec_ctx,
                       const asn_TYPE_descriptor_t *td,
                       const asn_per_constraints_t *constraints, void **sptr,
                       asn_per_data_t *pd) {
    asn_dec_rval_t rval;
    ENUMERATED_t *st = (ENUMERATED_t *)*sptr;
    asn_int_t value;
    void *vptr = &value;

    if(!st) {
        st = (ENUMERATED_t *)asn__struct_new(sptr, sizeof(*st));
        if(!st) ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
	}

    rval = NativeEnumerated_decode_uper(opt_codec_ctx, td, constraints,
                                        (void **)&vptr, pd);
    if(rval.code == RC_OK) {
        if(asn_imax2INTEGER(st, value)) {
            ASN__DIAG_SET(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
            rval.code = RC_FAIL;
        }
    }
    return rval;
}

asn_enc_rval_t
ENUMERATED_encode_uper(const asn_TYPE_descriptor_t *td,
                       const asn_per_constraints_t *constraints,
                       const void *sptr, asn_per_outp_t *po) {
    const ENUMERATED_t *st = (const ENUMERATED_t *)sptr;
    asn_int_t value;
    asn_enc_rval_t er;

    /* X.691 14: a value without octets names no enumeration */
    if(!st || !st->buf || !st->size || asn_INTEGER2int64(st, &value)) {
        ASN__ENCODE_FAILED;
    }

    er = NativeEnumerated_encode_uper(td, constraints, &value, po);
    if(er.structure_ptr == &value) er.structure_ptr = sptr;
    return er;
}

asn_dec_rval_t
ENUMERATED_decode_aper(const asn_codec_ctx_t *opt_codec_ctx,
                       const asn_TYPE_descriptor_t *td,
                       const asn_per_constraints_t *constraints, void **sptr, asn_per_data_t *pd) {
	asn_dec_rval_t rval;
	ENUMERATED_t *st = (ENUMERATED_t *)*sptr;
	asn_int_t value;
	void *vptr = &value;

	if(!st) {
		st = (ENUMERATED_t *)asn__struct_new(sptr, sizeof(*st));
		if(!st) ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
	}

	rval = NativeEnumerated_decode_aper(opt_codec_ctx, td, constraints,
	                                    (void **)&vptr, pd);
	if(rval.code == RC_OK)
		if(asn_imax2INTEGER(st, value)) {
			ASN__DIAG_SET(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
			rval.code = RC_FAIL;
		}
	return rval;
}

asn_enc_rval_t
ENUMERATED_encode_aper(const asn_TYPE_descriptor_t *td,
                       const asn_per_constraints_t *constraints,
                       const void *sptr, asn_per_outp_t *po) {
	const ENUMERATED_t *st = (const ENUMERATED_t *)sptr;
	asn_int_t value;
	asn_enc_rval_t er;

	/* X.691 14: a value without octets names no enumeration */
	if(!st || !st->buf || !st->size || asn_INTEGER2int64(st, &value))
		ASN__ENCODE_FAILED;

	er = NativeEnumerated_encode_aper(td, constraints, &value, po);
	if(er.structure_ptr == &value) er.structure_ptr = sptr;
	return er;
}
#endif  /* ASN_DISABLE_PER_SUPPORT */

