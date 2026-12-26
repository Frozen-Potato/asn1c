/*
 * Copyright (c) 2004-2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <ANY.h>
#include <errno.h>

asn_OCTET_STRING_specifics_t asn_SPC_ANY_specs = {
	sizeof(ANY_t),
	offsetof(ANY_t, _asn_ctx),
	ASN_OSUBV_ANY
};
asn_TYPE_operation_t asn_OP_ANY = {
	OCTET_STRING_free,
	OCTET_STRING_print,
	OCTET_STRING_compare,
	OCTET_STRING_decode_ber,
	OCTET_STRING_encode_der,
	OCTET_STRING_decode_xer_hex,
	ANY_encode_xer,
#ifdef	ASN_DISABLE_OER_SUPPORT
	0,
	0,
#else
	0,
	0,
#endif  /* ASN_DISABLE_OER_SUPPORT */
#ifdef	ASN_DISABLE_PER_SUPPORT
	0, 0, 0, 0,
#else
	ANY_decode_uper,
	ANY_encode_uper,
	ANY_decode_aper,
	ANY_encode_aper,
#endif  /* ASN_DISABLE_PER_SUPPORT */
	0,	/* Random fill is not defined for ANY type */
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	ANY_decode_jer,
	ANY_encode_jer
#else
	0,
	0
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
};
asn_TYPE_descriptor_t asn_DEF_ANY = {
	"ANY",
	"ANY",
	&asn_OP_ANY,
	0, 0, 0, 0,
	{ 0, 0, asn_generic_no_constraint, 0, 0, 0 },	/* No constraints */
	0, 0,	/* No members */
	&asn_SPC_ANY_specs,
};

#undef RETURN
#define RETURN(_code)                       \
    do {                                    \
        asn_dec_rval_t tmprval;             \
        tmprval.code = _code;               \
        tmprval.consumed = consumed_myself; \
        return tmprval;                     \
    } while(0)

#undef	RETURN_DIAG
#define	RETURN_DIAG(_why, _code) do {				\
		ASN__DIAG_SET(opt_codec_ctx, _why, td, pd);	\
		RETURN(_code);					\
	} while(0)

asn_enc_rval_t
ANY_encode_xer(const asn_TYPE_descriptor_t *td, const void *sptr, int ilevel,
               enum xer_encoder_flags_e flags, asn_app_consume_bytes_f *cb,
               void *app_key) {
    if(flags & XER_F_CANONICAL) {
		/*
		 * Canonical XER-encoding of ANY type is not supported.
		 */
		ASN__ENCODE_FAILED;
	}

	/* Dump as binary */
	return OCTET_STRING_encode_xer(td, sptr, ilevel, flags, cb, app_key);
}

struct _callback_arg {
	uint8_t *buffer;
	size_t offset;
	size_t size;
};

static int ANY__consume_bytes(const void *buffer, size_t size, void *key);

int
ANY_fromType(ANY_t *st, asn_TYPE_descriptor_t *td, void *sptr) {
	struct _callback_arg arg;
	asn_enc_rval_t erval = {0,0,0};

	if(!st || !td) {
		errno = EINVAL;
		return -1;
	}

	if(!sptr) {
		FREEMEM(st->buf);
		st->buf = 0;
		st->size = 0;
		return 0;
	}

	arg.offset = arg.size = 0;
	arg.buffer = 0;

	erval = der_encode(td, sptr, ANY__consume_bytes, &arg);
	if(erval.encoded == -1) {
		if(arg.buffer) FREEMEM(arg.buffer);
		return -1;
	}
	assert((size_t)erval.encoded == arg.offset);

	if(st->buf) FREEMEM(st->buf);
	st->buf = arg.buffer;
	st->size = arg.offset;

	return 0;
}

int
ANY_fromType_aper(ANY_t *st, asn_TYPE_descriptor_t *td, void *sptr) {
	uint8_t *buffer = NULL;
	ssize_t erval;

	if(!st || !td) {
		errno = EINVAL;
		return -1;
	}

	if(!sptr) {
		FREEMEM(st->buf);
		st->buf = 0;
		st->size = 0;
		return 0;
	}

	erval = aper_encode_to_new_buffer(td, td->encoding_constraints.per_constraints, sptr, (void**)&buffer);

	if(erval == -1) {
		if(buffer) FREEMEM(buffer);
		return -1;
	}
	assert((size_t)erval > 0);

	if(st->buf) FREEMEM(st->buf);
	st->buf = buffer;
	st->size = erval;

	return 0;
}

ANY_t *
ANY_new_fromType(asn_TYPE_descriptor_t *td, void *sptr) {
	ANY_t *st;

	if(!td || !sptr) {
		errno = EINVAL;
		return 0;
	}

	st = (ANY_t *)CALLOC(1, sizeof(ANY_t));
	if(st && ANY_fromType(st, td, sptr)) {
		FREEMEM(st);
		return 0;
	}
	return st;
}

ANY_t *
ANY_new_fromType_aper(asn_TYPE_descriptor_t *td, void *sptr) {
	ANY_t *st;

	if(!td || !sptr) {
		errno = EINVAL;
		return 0;
	}

	st = (ANY_t *)CALLOC(1, sizeof(ANY_t));
	if(st && ANY_fromType_aper(st, td, sptr)) {
		FREEMEM(st);
		return 0;
	}
	return st;
}

int
ANY_to_type(ANY_t *st, asn_TYPE_descriptor_t *td, void **struct_ptr) {
	asn_dec_rval_t rval;
	void *newst = 0;

	if(!st || !td || !struct_ptr) {
		errno = EINVAL;
		return -1;
	}

	if(st->buf == 0) {
		/* Nothing to convert, make it empty. */
		*struct_ptr = (void *)0;
		return 0;
	}

	rval = ber_decode(0, td, (void **)&newst, st->buf, st->size);
	if(rval.code == RC_OK) {
		*struct_ptr = newst;
		return 0;
	} else {
		/* Remove possibly partially decoded data. */
		ASN_STRUCT_FREE(*td, newst);
		return -1;
	}
}

int
ANY_to_type_aper(ANY_t *st, asn_TYPE_descriptor_t *td, void **struct_ptr) {
	asn_dec_rval_t rval;
	void *newst = 0;

	if(!st || !td || !struct_ptr) {
		errno = EINVAL;
		return -1;
	}

	if(st->buf == 0) {
		/* Nothing to convert, make it empty. */
		*struct_ptr = (void *)0;
		return 0;
	}

	rval = aper_decode(0, td, (void **)&newst, st->buf, st->size, 0, 0);
	if(rval.code == RC_OK) {
		*struct_ptr = newst;
		return 0;
	} else {
		/* Remove possibly partially decoded data. */
		ASN_STRUCT_FREE(*td, newst);
		return -1;
	}
}

static int ANY__consume_bytes(const void *buffer, size_t size, void *key) {
	struct _callback_arg *arg = (struct _callback_arg *)key;

	if((arg->offset + size) >= arg->size) {
		size_t nsize = (arg->size ? arg->size << 2 : 16) + size;
		if(asn__buf_resize(&arg->buffer, nsize)) return -1;
		arg->size = nsize;
	}

	if(size) memcpy(arg->buffer + arg->offset, buffer, size);
	arg->offset += size;
	assert(arg->offset < arg->size);

	return 0;
}

#ifndef ASN_DISABLE_PER_SUPPORT

asn_dec_rval_t
ANY_decode_uper(const asn_codec_ctx_t *opt_codec_ctx,
                const asn_TYPE_descriptor_t *td,
                const asn_per_constraints_t *constraints, void **sptr,
                asn_per_data_t *pd) {
    const asn_OCTET_STRING_specifics_t *specs =
        td->specifics ? (const asn_OCTET_STRING_specifics_t *)td->specifics
                      : &asn_SPC_ANY_specs;
    size_t consumed_myself = 0;
    int repeat;
    ANY_t *st = (ANY_t *)*sptr;

    (void)opt_codec_ctx;
    (void)constraints;

    /*
     * Allocate the structure.
     */
    if(!st) {
        st = (ANY_t *)asn__struct_new(sptr, specs->struct_size);
        if(!st) RETURN_DIAG(ASN_DDR_ALLOC, RC_FAIL);
    }

    ASN_DEBUG("UPER Decoding ANY type");

    st->size = 0;
    do {
        ssize_t raw_len;
        ssize_t len_bytes;
        ssize_t len_bits;
        int ret;

        /* Get the PER length */
        raw_len = uper_get_length(pd, -1, 0, &repeat);
        if(raw_len == ASN__PER_BAD_NUMBER)
            RETURN_DIAG(ASN_DDR_LENGTH, RC_FAIL);
        if(raw_len < 0) RETURN_DIAG(ASN_DDR_TRUNCATED, RC_WMORE);
        if(raw_len == 0 && st->buf) break;

        ASN_DEBUG("Got PER length len %" ASN_PRI_SIZE ", %s (%s)", raw_len,
                  repeat ? "repeat" : "once", td->name);
        len_bytes = raw_len;
        len_bits = len_bytes * 8;

        /* ANY_t holds the size in an int */
        if(len_bytes > INT_MAX - 1 - st->size)
            RETURN_DIAG(ASN_DDR_LENGTH, RC_FAIL);
        if(asn__buf_resize(&st->buf, st->size + len_bytes + 1))
            RETURN_DIAG(ASN_DDR_ALLOC, RC_FAIL);

        ret = per_get_many_bits(pd, &st->buf[st->size], 0, len_bits);
        if(ret < 0) RETURN_DIAG(ASN_DDR_TRUNCATED, RC_WMORE);
        consumed_myself += len_bits;
        st->size += len_bytes;
    } while(repeat);
    ASN__NUL_TERMINATE(st->buf, st->size); /* nul-terminate */
    if(st->size == 0) RETURN_DIAG(ASN_DDR_LENGTH, RC_FAIL);

    RETURN(RC_OK);
}

asn_enc_rval_t
ANY_encode_uper(const asn_TYPE_descriptor_t *td,
                const asn_per_constraints_t *constraints, const void *sptr,
                asn_per_outp_t *po) {
    const ANY_t *st = (const ANY_t *)sptr;
    asn_enc_rval_t er = {0, 0, 0};
    const uint8_t *buf;
    size_t size;
    int ret;

    (void)constraints;

    /* An open type holds at least one octet (X.691 11.1, 11.2.1) */
    if(!st || !st->buf || st->size <= 0) ASN__ENCODE_FAILED;

    buf = st->buf;
    size = st->size;
    do {
        int need_eom = 0;
        ssize_t may_save = uper_put_length(po, size, &need_eom);
        if(may_save < 0) ASN__ENCODE_FAILED;

        ret = per_put_many_bits(po, buf, may_save * 8);
        if(ret) ASN__ENCODE_FAILED;

        buf += may_save;
        size -= may_save;
        assert(!(may_save & 0x07) || !size);
        if(need_eom && uper_put_length(po, 0, 0))
            ASN__ENCODE_FAILED; /* End of Message length */
    } while(size);

    ASN__ENCODED_OK(er);
}

/*
 * ANY is held as the octets of an open type field (X.691 11.2): an
 * unconstrained length in octets and the octets, fragmented from 16K
 * (X.691 11.9). In the ALIGNED variant the length determinant is
 * octet-aligned.
 */
asn_dec_rval_t
ANY_decode_aper(const asn_codec_ctx_t *opt_codec_ctx,
                const asn_TYPE_descriptor_t *td,
                const asn_per_constraints_t *constraints, void **sptr,
                asn_per_data_t *pd) {
    const asn_OCTET_STRING_specifics_t *specs =
        td->specifics ? (const asn_OCTET_STRING_specifics_t *)td->specifics
                      : &asn_SPC_ANY_specs;
    size_t consumed_myself = 0;
    size_t size = 0;
    int repeat;
    ANY_t *st = (ANY_t *)*sptr;

    (void)opt_codec_ctx;
    (void)constraints;

    /*
     * Allocate the structure.
     */
    if(!st) {
        st = (ANY_t *)asn__struct_new(sptr, specs->struct_size);
        if(!st) RETURN_DIAG(ASN_DDR_ALLOC, RC_FAIL);
    }

    ASN_DEBUG("APER Decoding ANY type");

    st->size = 0;
    do {
        ssize_t len_bytes;

        /* Get the PER length */
        len_bytes = aper_get_length(pd, -1, -1, &repeat);
        if(len_bytes == ASN__PER_BAD_NUMBER)
            RETURN_DIAG(ASN_DDR_LENGTH, RC_FAIL);
        if(len_bytes < 0) RETURN_DIAG(ASN_DDR_TRUNCATED, RC_WMORE);

        ASN_DEBUG("Got PER length len %" ASN_PRI_SIZE ", %s (%s)",
                  (size_t)len_bytes, repeat ? "repeat" : "once", td->name);

        /* ANY_t holds the size in an int */
        if((size_t)len_bytes > (size_t)INT_MAX - 1 - size)
            RETURN_DIAG(ASN_DDR_LENGTH, RC_FAIL);
        if(asn__buf_resize(&st->buf, size + len_bytes + 1))
            RETURN_DIAG(ASN_DDR_ALLOC, RC_FAIL);

        if(per_get_many_bits(pd, &st->buf[size], 0, (int)len_bytes * 8))
            RETURN_DIAG(ASN_DDR_TRUNCATED, RC_WMORE);
        consumed_myself += (size_t)len_bytes * 8;
        size += len_bytes;
        st->size = (int)size;
    } while(repeat);
    ASN__NUL_TERMINATE(st->buf, size); /* nul-terminate */
    if(size == 0) RETURN_DIAG(ASN_DDR_LENGTH, RC_FAIL);

    RETURN(RC_OK);
}

asn_enc_rval_t
ANY_encode_aper(const asn_TYPE_descriptor_t *td,
                const asn_per_constraints_t *constraints, const void *sptr,
                asn_per_outp_t *po) {
    const ANY_t *st = (const ANY_t *)sptr;
    asn_enc_rval_t er = {0, 0, 0};
    const uint8_t *buf;
    size_t size;

    (void)constraints;

    if(!st || !st->buf || st->size <= 0) ASN__ENCODE_FAILED;

    buf = st->buf;
    size = st->size;
    do {
        ssize_t may_save = aper_put_length(po, -1, size);
        if(may_save < 0) ASN__ENCODE_FAILED;

        if(per_put_many_bits(po, buf, (int)may_save * 8)) ASN__ENCODE_FAILED;

        buf += may_save;
        size -= may_save;
        /* A fragment of 16K or more is followed by another determinant */
        if(!size && may_save >= 16384 && aper_put_length(po, -1, 0) < 0)
            ASN__ENCODE_FAILED;
    } while(size);

    ASN__ENCODED_OK(er);
}
#endif /* ASN_DISABLE_PER_SUPPORT */

