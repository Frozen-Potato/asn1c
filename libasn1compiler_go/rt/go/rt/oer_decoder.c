//go:build asn1cgo_oer

/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <asn_codecs_prim.h>
#include <constr_TYPE.h>
#include <limits.h>

/* Units that each octet of a message allows */
#define OER_UNITS_PER_OCTET \
    (ASN_DECODE_ZERO_MEMORY_PER_OCTET / ASN__ZERO_UNIT)

/* The units that (octets) allow, without overflow */
static ssize_t
oer_units_of(size_t octets) {
    const size_t max = (size_t)INT_MAX / 2;
    if(octets > max / (OER_UNITS_PER_OCTET + 1)) return (ssize_t)max;
    return (ssize_t)(octets * OER_UNITS_PER_OCTET);
}

void
asn__oer_budget_enter(const asn_codec_ctx_t *opt_codec_ctx, void **struct_ptr,
                      asn_struct_ctx_t *ctx) {
    struct asn__oer_budget_s *b =
        opt_codec_ctx ? opt_codec_ctx->oer_budget : 0;
    if(b && !b->ctx && struct_ptr == b->top) {
        b->ctx = ctx;
        /* A structure not begun holds nothing */
        b->earlier = ctx->phase ? ctx->context : 0;
    }
}

int
asn__oer_zero_take(const asn_codec_ctx_t *opt_codec_ctx, const void *ptr,
                   size_t units) {
    struct asn__oer_budget_s *b =
        opt_codec_ctx ? opt_codec_ctx->oer_budget : 0;
    ssize_t limit;
    ssize_t taken;

    if(!b) return 1;
    limit = (ssize_t)(ASN_DECODE_ZERO_MEMORY_BASE / ASN__ZERO_UNIT)
            + oer_units_of((size_t)((const char *)ptr
                                    - (const char *)b->start));
    taken = b->earlier + (ssize_t)b->used;
    if(taken > limit || units > (size_t)(limit - taken)) return -1;
    b->used += units;
    return 0;
}

/*
 * The OER decoder of any type.
 */
asn_dec_rval_t
oer_decode(const asn_codec_ctx_t *opt_codec_ctx,
           const asn_TYPE_descriptor_t *type_descriptor, void **struct_ptr,
           const void *ptr, size_t size) {
    asn_codec_ctx_t s_codec_ctx;
    struct asn__oer_budget_s budget;
    asn_dec_rval_t rval;

	/*
	 * Stack checker requires that the codec context
	 * must be allocated on the stack.
	 */
	if(opt_codec_ctx) {
		s_codec_ctx = *opt_codec_ctx;
	} else {
		/* If context is not given, be security-conscious anyway */
		memset(&s_codec_ctx, 0, sizeof(s_codec_ctx));
		s_codec_ctx.max_stack_size = ASN__DEFAULT_STACK_MAX;
	}
	memset(&budget, 0, sizeof(budget));
	budget.start = ptr;
	budget.top = struct_ptr;
	s_codec_ctx.oer_budget = &budget;
	opt_codec_ctx = &s_codec_ctx;

	/*
	 * Invoke type-specific decoder.
	 */
	if(!type_descriptor->op->oer_decoder) {
		rval.code = RC_FAIL;
		rval.consumed = 0;
		ASN_DEBUG("OER decoder is not defined for %s",
			type_descriptor->name);	/* OER is not compiled in */
		return rval;
	}

	rval = type_descriptor->op->oer_decoder(opt_codec_ctx, type_descriptor, 0,
		struct_ptr,	/* Pointer to the destination structure */
		ptr, size	/* Buffer and its size */
		);
	if(budget.ctx && rval.code == RC_WMORE) {
		/* Keep what the next call has to know */
		ssize_t left = budget.earlier + (ssize_t)budget.used
			       - oer_units_of(rval.consumed);
		if(left < -(ssize_t)(INT_MAX / 2)) left = -(INT_MAX / 2);
		if(left > INT_MAX / 2) left = INT_MAX / 2;
		budget.ctx->context = (int)left;
	}
	return rval;
}

/*
 * Open Type is encoded as a length (#8.6) followed by that number of bytes.
 * Skip both: the result is the length determinant plus the contents.
 */
ssize_t
oer_open_type_skip(const void *bufptr, size_t size) {
    size_t len = 0;
    ssize_t len_len = oer_fetch_length(bufptr, size, &len);

    if(len_len <= 0) {
        return len_len; /* Error or more data expected */
    }

    if(size - len_len < len) {
        return 0; /* More data expected */
    }

    return len_len + len;
}

/*
 * Read the Open Type (X.696 (08/2015), #30).
 * RETURN VALUES:
 *       0:     More data expected than bufptr contains.
 *      -1:     Fatal error deciphering length.
 *      >0:     Number of bytes used from bufptr.
 */
ssize_t
oer_open_type_get(const asn_codec_ctx_t *opt_codec_ctx,
                  const struct asn_TYPE_descriptor_s *td,
                  const asn_oer_constraints_t *constraints, void **struct_ptr,
                  const void *bufptr, size_t size) {
    asn_dec_rval_t dr;
    size_t container_len = 0;
    ssize_t len_len;
    enum asn_struct_free_method dispose_method =
        (*struct_ptr) ? ASFM_FREE_UNDERLYING_AND_RESET : ASFM_FREE_EVERYTHING;

    /* Get the size of a length determinant */
    len_len = oer_fetch_length(bufptr, size, &container_len);
    if(len_len <= 0) {
        return len_len; /* Error or more data expected */
    }

    /*
     * len_len can't be bigger than size, but size without len_len
     * should be bigger or equal to container length
     */
    if(size - len_len < container_len) {
        /* More data is expected */
        return 0;
    }

    if(!td->op->oer_decoder) return -1;

    dr = td->op->oer_decoder(opt_codec_ctx, td, constraints, struct_ptr,
                         (const uint8_t *)bufptr + len_len, container_len);
    /* X.696 30: the octets are the encoding of the value, all of them */
    if(dr.code == RC_OK && dr.consumed == container_len) {
        return len_len + container_len;
    } else {
        /* Even if RC_WMORE, we can't get more data into a closed container. */
        td->op->free_struct(td, *struct_ptr, dispose_method);
        *struct_ptr = NULL;
        return -1;
    }
}


asn_dec_rval_t
oer_decode_primitive(const asn_codec_ctx_t *opt_codec_ctx,
                     const asn_TYPE_descriptor_t *td,
                     const asn_oer_constraints_t *constraints, void **sptr,
                     const void *ptr, size_t size) {
    ASN__PRIMITIVE_TYPE_t *st = (ASN__PRIMITIVE_TYPE_t *)*sptr;
    asn_dec_rval_t rval = {RC_OK, 0};
    size_t expected_length = 0;
    ssize_t len_len;

    (void)td;
    (void)opt_codec_ctx;
    (void)constraints;

    if(!st) {
        st = (ASN__PRIMITIVE_TYPE_t *)asn__struct_new(sptr, sizeof(ASN__PRIMITIVE_TYPE_t));
        if(!st) ASN__DECODE_FAILED;
    }


    /*
     * X.696 (08/2015) #27.2
     * Encode length determinant as _number of octets_, but only
     * if upper bound is not equal to lower bound.
     */
    len_len = oer_fetch_length(ptr, size, &expected_length);
    if(len_len > 0) {
        rval.consumed = len_len;
        ptr = (const char *)ptr + len_len;
        size -= len_len;
    } else if(len_len == 0) {
        ASN__DECODE_STARVED;
    } else if(len_len < 0) {
        ASN__DECODE_FAILED;
    }

    if(size < expected_length) {
        ASN__DECODE_STARVED;
    } else {
        if(asn__buf_assign(&st->buf, ptr, expected_length)) {
            ASN__DECODE_FAILED;
        }
        st->size = expected_length;

        rval.consumed += expected_length;
        return rval;
    }
}
