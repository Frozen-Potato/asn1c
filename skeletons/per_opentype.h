/*
 * Copyright (c) 2007-2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef	_PER_OPENTYPE_H_
#define	_PER_OPENTYPE_H_

#ifdef __cplusplus
extern "C" {
#endif

asn_dec_rval_t uper_open_type_get(const asn_codec_ctx_t *opt_codec_ctx,
                                  const asn_TYPE_descriptor_t *td,
                                  const asn_per_constraints_t *constraints,
                                  void **sptr, asn_per_data_t *pd);

/* As uper_open_type_get(), and padding bits which are not zero fail */
asn_dec_rval_t uper_open_type_get_strict(
    const asn_codec_ctx_t *opt_codec_ctx, const asn_TYPE_descriptor_t *td,
    const asn_per_constraints_t *constraints, void **sptr, asn_per_data_t *pd);

int uper_open_type_skip(const asn_codec_ctx_t *opt_codec_ctx,
                        asn_per_data_t *pd);

/*
 * X.691 (2015/08), #11.2
 * Returns -1 if error is encountered. 0 if all OK.
 */
int uper_open_type_put(const asn_TYPE_descriptor_t *td,
                       const asn_per_constraints_t *constraints,
                       const void *sptr, asn_per_outp_t *po);

asn_dec_rval_t aper_open_type_get(const asn_codec_ctx_t *opt_codec_ctx,
                                  const asn_TYPE_descriptor_t *td,
                                  const asn_per_constraints_t *constraints,
                                  void **sptr, asn_per_data_t *pd);


/* As aper_open_type_get(), and padding bits which are not zero fail */
asn_dec_rval_t aper_open_type_get_strict(
    const asn_codec_ctx_t *opt_codec_ctx, const asn_TYPE_descriptor_t *td,
    const asn_per_constraints_t *constraints, void **sptr, asn_per_data_t *pd);

int aper_open_type_skip(const asn_codec_ctx_t *opt_codec_ctx, asn_per_data_t *pd);

int aper_open_type_put(const asn_TYPE_descriptor_t *td,
                       const asn_per_constraints_t *constraints,
                       const void *sptr, asn_per_outp_t *po);

/*
 * The open type skippers return 0, -1 when the input ends, and
 * ASN__PER_BAD_NUMBER for a length which no input can complete.
 */
#define ASN__PER_SKIP_CHECK(skip, ctx, td, pd)                  \
    do {                                                        \
        int skipped_ = (skip);                                  \
        if(skipped_ == ASN__PER_BAD_NUMBER)                     \
            ASN__PER_FAILED(ctx, ASN_DDR_LENGTH, td, pd);       \
        if(skipped_) ASN__PER_STARVED(ctx, td, pd);             \
    } while(0)

#ifdef __cplusplus
}
#endif

#endif	/* _PER_OPENTYPE_H_ */
