/*-
 * Copyright (c) 2003, 2004 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <BIT_STRING.h>
#include <asn_internal.h>

/*
 * BIT STRING basic type description.
 */
static const ber_tlv_tag_t asn_DEF_BIT_STRING_tags[] = {
	(ASN_TAG_CLASS_UNIVERSAL | (3 << 2))
};
asn_OCTET_STRING_specifics_t asn_SPC_BIT_STRING_specs = {
	sizeof(BIT_STRING_t),
	offsetof(BIT_STRING_t, _asn_ctx),
	ASN_OSUBV_BIT
};
asn_TYPE_operation_t asn_OP_BIT_STRING = {
	OCTET_STRING_free,         /* Implemented in terms of OCTET STRING */
	BIT_STRING_print,
	BIT_STRING_compare,
	BIT_STRING_decode_ber,     /* OCTET STRING BER, then X.690 11.2.2 NOTE 1 */
	BIT_STRING_encode_der,     /* OCTET STRING DER, after X.690 11.2.2 */
	BIT_STRING_decode_xer,
	BIT_STRING_encode_xer,
#ifdef	ASN_DISABLE_OER_SUPPORT
	0,
	0,
#else
	BIT_STRING_decode_oer,
	BIT_STRING_encode_oer,
#endif  /* ASN_DISABLE_OER_SUPPORT */
#ifdef	ASN_DISABLE_PER_SUPPORT
	0,
	0,
	0,
	0,
#else
	BIT_STRING_decode_uper,	/* Unaligned PER decoder */
	BIT_STRING_encode_uper,	/* Unaligned PER encoder */
	OCTET_STRING_decode_aper,	/* Aligned PER decoder */
	BIT_STRING_encode_aper,	/* Aligned PER encoder */
#endif  /* ASN_DISABLE_PER_SUPPORT */
	BIT_STRING_random_fill,
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	BIT_STRING_decode_jer,
	BIT_STRING_encode_jer
#else
	0,
	0
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
};
asn_TYPE_descriptor_t asn_DEF_BIT_STRING = {
	"BIT STRING",
	"BIT_STRING",
	&asn_OP_BIT_STRING,
	asn_DEF_BIT_STRING_tags,
	sizeof(asn_DEF_BIT_STRING_tags)
	  / sizeof(asn_DEF_BIT_STRING_tags[0]),
	asn_DEF_BIT_STRING_tags,	/* Same as above */
	sizeof(asn_DEF_BIT_STRING_tags)
	  / sizeof(asn_DEF_BIT_STRING_tags[0]),
	{ 0, 0, BIT_STRING_constraint, 0, 0, 0 },
	0, 0,	/* No members */
	&asn_SPC_BIT_STRING_specs
};
asn_OCTET_STRING_specifics_t asn_SPC_BIT_STRING_named_specs = {
	sizeof(BIT_STRING_t),
	offsetof(BIT_STRING_t, _asn_ctx),
	ASN_OSUBV_BIT,
	1	/* has_named_bits */
};
asn_TYPE_descriptor_t asn_DEF_BIT_STRING_named = {
	"BIT STRING",
	"BIT_STRING",
	&asn_OP_BIT_STRING,
	asn_DEF_BIT_STRING_tags,
	sizeof(asn_DEF_BIT_STRING_tags)
	  / sizeof(asn_DEF_BIT_STRING_tags[0]),
	asn_DEF_BIT_STRING_tags,	/* Same as above */
	sizeof(asn_DEF_BIT_STRING_tags)
	  / sizeof(asn_DEF_BIT_STRING_tags[0]),
	{ 0, 0, BIT_STRING_constraint, 0, 0, 0 },
	0, 0,	/* No members */
	&asn_SPC_BIT_STRING_named_specs
};

/*
 * BIT STRING generic constraint.
 */
int
BIT_STRING_constraint(const asn_TYPE_descriptor_t *td, const void *sptr,
                      asn_app_constraint_failed_f *ctfailcb, void *app_key) {
    const BIT_STRING_t *st = (const BIT_STRING_t *)sptr;

	if(st && st->buf) {
		if((st->size == 0 && st->bits_unused)
		|| st->bits_unused < 0 || st->bits_unused > 7) {
			ASN__CTFAIL(app_key, td, sptr,
				"%s: invalid padding byte (%s:%d)",
				td->name, __FILE__, __LINE__);
			return -1;
		}
	} else {
		ASN__CTFAIL(app_key, td, sptr,
			"%s: value not given (%s:%d)",
			td->name, __FILE__, __LINE__);
		return -1;
	}

	return 0;
}

asn_enc_rval_t
BIT_STRING_encode_der(const asn_TYPE_descriptor_t *td, const void *sptr,
                      int tag_mode, ber_tlv_tag_t tag,
                      asn_app_consume_bytes_f *cb, void *app_key) {
    BIT_STRING_t tmp;
    uint8_t *to_free;
    const BIT_STRING_t *st = BIT_STRING__named_value(
        td, NULL, (const BIT_STRING_t *)sptr, &tmp, &to_free, 0);
    asn_enc_rval_t er;

    if(!st && sptr) ASN__ENCODE_FAILED;
    er = OCTET_STRING_encode_der(td, st, tag_mode, tag, cb, app_key);
    FREEMEM(to_free);
    /* a failure names the caller's structure, not the prepared copy */
    if(er.encoded < 0 && er.structure_ptr == (const void *)st)
        er.structure_ptr = sptr;
    return er;
}

/*
 * X.690 11.2.2 NOTE 1: DER, and canonical XER (X.693 9.3.2), write a BIT STRING
 * with a NamedBitList without its trailing 0 bits, also below the lower bound
 * of a size constraint; the value delivered to the application must satisfy
 * the constraint, so the decoders add 0 bits up to the lower bound (the one
 * of the PER constraints, as the encoders use; a build without PER support
 * has none and adds nothing). A value that is already long enough, and a
 * BIT STRING without a NamedBitList, is left as decoded.
 */
static int
BIT_STRING__pad_decoded(const asn_TYPE_descriptor_t *td, BIT_STRING_t *st) {
    const asn_OCTET_STRING_specifics_t *specs =
        td->specifics ? (const asn_OCTET_STRING_specifics_t *)td->specifics
                      : &asn_SPC_BIT_STRING_specs;
    const asn_per_constraints_t *pc = td->encoding_constraints.per_constraints;
    size_t bits, lb, sz;
    uint8_t *b;

    if(!st || !specs->has_named_bits || !pc
       || !(pc->size.flags & APC_CONSTRAINED) || pc->size.lower_bound <= 0
       || ASN__SIZE_UNREACHABLE(&pc->size)
       || st->bits_unused < 0 || st->bits_unused > 7
       || (st->size && !st->buf) || (st->size == 0 && st->bits_unused))
        return 0;
    lb = (size_t)pc->size.lower_bound;
    bits = 8 * st->size - st->bits_unused;
    if(bits >= lb) return 0;

    sz = (lb + 7) >> 3;
    if(asn__buf_resize(&st->buf, sz + 1)) return -1;
    b = st->buf;
    if(st->size && st->bits_unused)
        b[st->size - 1] &= (uint8_t)(0xff00 >> (8 - st->bits_unused));
    memset(b + st->size, 0, sz + 1 - st->size);
    st->size = sz;
    st->bits_unused = (int)(8 * sz - lb);
    return 0;
}

asn_dec_rval_t
BIT_STRING_decode_ber(const asn_codec_ctx_t *opt_codec_ctx,
                      const asn_TYPE_descriptor_t *td, void **sptr,
                      const void *buf_ptr, size_t size, int tag_mode) {
    asn_dec_rval_t rv = OCTET_STRING_decode_ber(opt_codec_ctx, td, sptr,
                                                buf_ptr, size, tag_mode);
    if(rv.code == RC_OK && BIT_STRING__pad_decoded(td, (BIT_STRING_t *)*sptr))
        rv.code = RC_FAIL;
    return rv;
}

asn_dec_rval_t
BIT_STRING_decode_xer(const asn_codec_ctx_t *opt_codec_ctx,
                      const asn_TYPE_descriptor_t *td, void **sptr,
                      const char *opt_mname, const void *buf_ptr,
                      size_t size) {
    asn_dec_rval_t rv = OCTET_STRING_decode_xer_binary(
        opt_codec_ctx, td, sptr, opt_mname, buf_ptr, size);
    if(rv.code == RC_OK && BIT_STRING__pad_decoded(td, (BIT_STRING_t *)*sptr))
        rv.code = RC_FAIL;
    return rv;
}

static const char *_bit_pattern[16] = {
	"0000", "0001", "0010", "0011", "0100", "0101", "0110", "0111",
	"1000", "1001", "1010", "1011", "1100", "1101", "1110", "1111"
};

asn_enc_rval_t
BIT_STRING_encode_xer(const asn_TYPE_descriptor_t *td, const void *sptr,
                      int ilevel, enum xer_encoder_flags_e flags,
                      asn_app_consume_bytes_f *cb, void *app_key) {
	asn_enc_rval_t er = {0, 0, 0};
	char scratch[128];
	char *p = scratch;
	char *scend = scratch + (sizeof(scratch) - 10);
	const BIT_STRING_t *st = (const BIT_STRING_t *)sptr;
	int xcan = (flags & XER_F_CANONICAL);
	BIT_STRING_t tmp;
	uint8_t *to_free = NULL;
	uint8_t *buf;
	uint8_t *end;
	static uint8_t no_octets[1];

	if(!st || BIT_STRING__MALFORMED(st))
		ASN__ENCODE_FAILED;

	/* An empty value may have no buffer: written like one with a buffer */
	if(!st->buf) {
		memset(&tmp, 0, sizeof(tmp));
		tmp.buf = no_octets;
		st = &tmp;
	}

	/* X.693 9.3.2: CANONICAL-XER has no trailing 0 bits for named bits */
	if(xcan) {
		st = BIT_STRING__named_value(td, NULL, st, &tmp, &to_free, 0);
		if(!st) ASN__ENCODE_FAILED;
	}

	er.encoded = 0;

	buf = st->buf;
	end = st->size ? buf + st->size - 1 : buf;	/* Last byte is special */

	/*
	 * Binary dump
	 */
	for(; buf < end; buf++) {
		int v = *buf;
		int nline = xcan?0:(((buf - st->buf) % 8) == 0);
		if(p >= scend || nline) {
			ASN__CALLBACK(scratch, p - scratch);
			p = scratch;
			if(nline) ASN__TEXT_INDENT(1, ilevel);
		}
		memcpy(p + 0, _bit_pattern[v >> 4], 4);
		memcpy(p + 4, _bit_pattern[v & 0x0f], 4);
		p += 8;
	}

	if(!xcan && ((buf - st->buf) % 8) == 0)
		ASN__TEXT_INDENT(1, ilevel);
	ASN__CALLBACK(scratch, p - scratch);
	p = scratch;

	if(st->size && buf == end) {
		int v = *buf;
		int ubits = st->bits_unused;
		int i;
		for(i = 7; i >= ubits; i--)
			*p++ = (v & (1 << i)) ? 0x31 : 0x30;
		ASN__CALLBACK(scratch, p - scratch);
	}

	if(!xcan) ASN__TEXT_INDENT(1, ilevel - 1);

	goto done;
cb_failed:
	er.encoded = -1;
done:
	FREEMEM(to_free);
	if(er.encoded == -1) ASN__ENCODE_FAILED;
	ASN__ENCODED_OK(er);
}


/*
 * BIT STRING specific contents printer.
 */
int
BIT_STRING_print(const asn_TYPE_descriptor_t *td, const void *sptr, int ilevel,
                 asn_app_consume_bytes_f *cb, void *app_key) {
    const char * const h2c = "0123456789ABCDEF";
	char scratch[64];
	const BIT_STRING_t *st = (const BIT_STRING_t *)sptr;
	uint8_t *buf;
	uint8_t *end;
	char *p = scratch;

	(void)td;	/* Unused argument */

	if(!st || !st->buf)
		return (cb("<absent>", 8, app_key) < 0) ? -1 : 0;

	ilevel++;
	buf = st->buf;
	end = buf + st->size;

	/*
	 * Hexadecimal dump.
	 */
	for(; buf < end; buf++) {
		if((buf - st->buf) % 16 == 0 && (st->size > 16)
				&& buf != st->buf) {
			_i_INDENT(1);
			/* Dump the string */
			if(cb(scratch, p - scratch, app_key) < 0) return -1;
			p = scratch;
		}
		*p++ = h2c[*buf >> 4];
		*p++ = h2c[*buf & 0x0F];
		*p++ = 0x20;
	}

	if(p > scratch) {
		p--;	/* Eat the tailing space */

		if((st->size > 16)) {
			_i_INDENT(1);
		}

		/* Dump the incomplete 16-bytes row */
		if(cb(scratch, p - scratch, app_key) < 0)
			return -1;
	}

    if(st->bits_unused) {
        int ret = snprintf(scratch, sizeof(scratch), " (%d bit%s unused)",
                           st->bits_unused, st->bits_unused == 1 ? "" : "s");
        assert(ret > 0 && ret < (ssize_t)sizeof(scratch));
        if(ret > 0 && ret < (ssize_t)sizeof(scratch)
           && cb(scratch, ret, app_key) < 0)
            return -1;
    }

	return 0;
}

/* The number of value bits; never more than the buffer holds. */
static size_t
BIT_STRING__bit_count(const BIT_STRING_t *st) {
    if(!st->size || !st->buf) return 0;
    return 8 * st->size - ((st->bits_unused & ~7) ? 0 : st->bits_unused);
}

/*
 * Without a NamedBitList the trailing 0 bits are part of the value (X.680
 * 22.7, the example of 22.18): compare exactly, bit by bit; the unused bits of
 * the last octet are not value bits. A shorter string that is a prefix of the
 * other is the smaller.
 */
static int
BIT_STRING__compare_exact(const void *aptr, const void *bptr) {
    const BIT_STRING_t *x = aptr, *y = bptr;
    size_t xbits, ybits, common, nbytes, rest;

    if(!x || !y) return (!x && !y) ? 0 : (!x ? -1 : 1);
    xbits = BIT_STRING__bit_count(x);
    ybits = BIT_STRING__bit_count(y);
    common = xbits < ybits ? xbits : ybits;
    nbytes = common / 8;
    rest = common % 8;
    if(nbytes) {
        int ret = memcmp(x->buf, y->buf, nbytes);
        if(ret) return ret < 0 ? -1 : 1;
    }
    if(rest) {
        unsigned mask = (0xFFu << (8 - rest)) & 0xFFu;
        unsigned xv = x->buf[nbytes] & mask;
        unsigned yv = y->buf[nbytes] & mask;
        if(xv != yv) return xv < yv ? -1 : 1;
    }
    return xbits < ybits ? -1 : (xbits > ybits ? 1 : 0);
}

/*
 * A view of the value without its trailing 0 bits. The unused bits of the
 * last octet are not value bits, whatever they hold.
 */
static void
BIT_STRING__trim(const BIT_STRING_t *st, BIT_STRING_t *tmp) {
    size_t bits = BIT_STRING__bit_count(st);

    while(bits && !(st->buf[(bits - 1) >> 3] & (0x80 >> ((bits - 1) & 7))))
        bits--;

    memset(tmp, 0, sizeof(*tmp));
    tmp->buf = st->buf;
    tmp->size = (bits + 7) >> 3;
    tmp->bits_unused = (int)(8 * tmp->size - bits);
}

/*
 * Lexicographically compare the common prefix of both strings,
 * and if it is the same return -1 for the smallest string.
 */
int
BIT_STRING_compare(const asn_TYPE_descriptor_t *td, const void *aptr,
                   const void *bptr) {
    BIT_STRING_t a, b;
    const asn_OCTET_STRING_specifics_t *specs = td->specifics;

    assert(specs && specs->subvariant == ASN_OSUBV_BIT);

    /*
     * With a NamedBitList: remove information about trailing bits, since
     * X.680 (08/2015) #22.7 "ensure that different semantics are not"
     * "associated with [values that differ only in] the trailing 0 bits."
     */
    if(!specs->has_named_bits || !aptr || !bptr)
        return BIT_STRING__compare_exact(aptr, bptr);
    BIT_STRING__trim(aptr, &a);
    BIT_STRING__trim(bptr, &b);
    return BIT_STRING__compare_exact(&a, &b);
}

/*
 * The value the encoders write. A BIT STRING without a NamedBitList is
 * written as given (its trailing 0 bits are part of the value). With a
 * NamedBitList (specs->has_named_bits) all the trailing 0 bits are removed
 * (X.691 16.2, X.690 11.2.2, X.693 9.3.2, X.696 31.6). Then, only when
 * pad_to_lb is set, 0 bits are added up to the lower bound of the size
 * constraint, with or without an upper bound: PER does so (X.691 16.3) and
 * canonical OER does so (X.696 31.6: the smallest encoding that satisfies the
 * effective size constraint);
 * DER and canonical XER do not (X.690 11.2.2 removes all trailing 0 bits and
 * NOTE 1 leaves the size constraint to the decoder; X.693 9.3.2 has no
 * trailing zero bits). Unused bits of the last octet are never value bits,
 * whatever they hold. The caller's value is not modified.
 *
 * The lower bound of the size constraint is taken from the PER constraints
 * (the OER constraints hold only a fixed size); a build without PER support
 * has no such constraints generated, and then the value is trimmed to the
 * minimum. Returns st itself, or tmp (which may point to a new buffer,
 * returned in *to_free), or NULL on * allocation failure.
 */
const BIT_STRING_t *
BIT_STRING__named_value(const asn_TYPE_descriptor_t *td,
                      const asn_per_constraints_t *constraints,
                      const BIT_STRING_t *st, BIT_STRING_t *tmp,
                      uint8_t **to_free, int pad_to_lb) {
    const asn_OCTET_STRING_specifics_t *specs =
        td->specifics ? (const asn_OCTET_STRING_specifics_t *)td->specifics
                      : &asn_SPC_BIT_STRING_specs;
    const asn_per_constraints_t *pc =
        constraints ? constraints : td->encoding_constraints.per_constraints;
    size_t bits;
    size_t lb = 0;

    *to_free = NULL;
    if(!specs->has_named_bits || !st || (!st->buf && st->size)
       || st->bits_unused < 0 || st->bits_unused > 7
       || (st->size == 0 && st->bits_unused))
        return st;  /* as given; the encoders check the form */

    /* X.691 16.2: remove the trailing 0 bits */
    bits = 8 * st->size - st->bits_unused;
    while(bits && !(st->buf[(bits - 1) >> 3] & (0x80 >> ((bits - 1) & 7))))
        bits--;

    /* X.691 16.3, X.696 31.6: add 0 bits up to the lower bound of the size
     * constraint, with or without an upper bound */
    if(pad_to_lb && pc
       && (pc->size.flags & (APC_CONSTRAINED | APC_SEMI_CONSTRAINED))
       && pc->size.lower_bound > 0 && !ASN__SIZE_UNREACHABLE(&pc->size))
        lb = (size_t)pc->size.lower_bound;

    memset(tmp, 0, sizeof(*tmp));
    if(bits < lb) {
        uint8_t *b = CALLOC(1, (lb + 7) >> 3);
        size_t i;
        if(!b) return NULL;
        for(i = 0; i < (bits + 7) >> 3; i++) b[i] = st->buf[i];
        if(bits & 7) b[bits >> 3] &= (uint8_t)(0xff00 >> (bits & 7));
        *to_free = b;
        tmp->buf = b;
        bits = lb;
    } else {
        tmp->buf = st->buf;
    }
    tmp->size = (bits + 7) >> 3;
    tmp->bits_unused = (int)(8 * tmp->size - bits);
    return tmp;
}

#ifndef  ASN_DISABLE_PER_SUPPORT

#undef  RETURN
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

static asn_per_constraint_t asn_DEF_BIT_STRING_constraint_size = {
    APC_SEMI_CONSTRAINED, -1, -1, 0, 0};

asn_dec_rval_t
BIT_STRING_decode_uper(const asn_codec_ctx_t *opt_codec_ctx,
                       const asn_TYPE_descriptor_t *td,
                       const asn_per_constraints_t *constraints, void **sptr,
                       asn_per_data_t *pd) {
    const asn_OCTET_STRING_specifics_t *specs = td->specifics
		? (const asn_OCTET_STRING_specifics_t *)td->specifics
		: &asn_SPC_BIT_STRING_specs;
    const asn_per_constraints_t *pc =
        constraints ? constraints : td->encoding_constraints.per_constraints;
	const asn_per_constraint_t *csiz;
	asn_dec_rval_t rval = { RC_OK, 0 };
	BIT_STRING_t *st = (BIT_STRING_t *)*sptr;
	ssize_t consumed_myself = 0;
	int repeat;

	(void)opt_codec_ctx;

	if(pc) {
		csiz = &pc->size;
	} else {
		csiz = &asn_DEF_BIT_STRING_constraint_size;
	}

	if(specs->subvariant != ASN_OSUBV_BIT) {
		ASN_DEBUG("Subvariant %d is not BIT OSUBV_BIT", specs->subvariant);
		RETURN_DIAG(ASN_DDR_UNSUPPORTED, RC_FAIL);
    }

	/*
	 * Allocate the string.
	 */
	if(!st) {
		st = (BIT_STRING_t *)asn__struct_new(sptr, specs->struct_size);
		if(!st) RETURN_DIAG(ASN_DDR_ALLOC, RC_FAIL);
	}

	ASN_DEBUG("PER Decoding %s size %ld .. %ld bits %d",
		csiz->flags & APC_EXTENSIBLE ? "extensible" : "non-extensible",
		csiz->lower_bound, csiz->upper_bound, csiz->effective_bits);

	if(csiz->flags & APC_EXTENSIBLE) {
		int inext = per_get_few_bits(pd, 1);
		if(inext < 0) RETURN_DIAG(ASN_DDR_TRUNCATED, RC_WMORE);
		if(inext) {
			csiz = &asn_DEF_BIT_STRING_constraint_size;
		}
	}

	if(csiz->effective_bits >= 0) {
        st->size = (csiz->upper_bound + 7) >> 3;
		if(asn__buf_renew(&st->buf, st->size + 1)) {
			st->size = 0;
			RETURN_DIAG(ASN_DDR_ALLOC, RC_FAIL);
		}
	}

	/* X.691, #16.5: zero-length encoding */
	/* X.691, #16.6: short fixed length encoding (up to 2 octets) */
	/* X.691, #16.7: long fixed length encoding (up to 64K octets) */
	if(csiz->effective_bits == 0) {
		int ret;
        ASN_DEBUG("Encoding BIT STRING size %ld", csiz->upper_bound);
        ret = per_get_many_bits(pd, st->buf, 0, csiz->upper_bound);
		if(ret < 0) RETURN_DIAG(ASN_DDR_TRUNCATED, RC_WMORE);
		consumed_myself += csiz->upper_bound;
		ASN__NUL_TERMINATE(st->buf, st->size);
        st->bits_unused = (8 - (csiz->upper_bound & 0x7)) & 0x7;
        RETURN(RC_OK);
	}

	st->size = 0;
	do {
		ssize_t raw_len;
		ssize_t len_bytes;
		ssize_t len_bits;
		int ret;

		/* Get the PER length */
		raw_len = uper_get_length(pd, csiz->effective_bits, csiz->lower_bound,
		                          &repeat);
		if(raw_len == ASN__PER_BAD_NUMBER)
		    RETURN_DIAG(ASN_DDR_LENGTH, RC_FAIL);
		if(raw_len < 0) RETURN_DIAG(ASN_DDR_TRUNCATED, RC_WMORE);
        if(raw_len == 0 && st->buf) break;

		ASN_DEBUG("Got PER length eb %ld, len %ld, %s (%s)",
			(long)csiz->effective_bits, (long)raw_len,
			repeat ? "repeat" : "once", td->name);
        len_bits = raw_len;
        len_bytes = (len_bits + 7) >> 3;
        if(len_bits & 0x7) st->bits_unused = 8 - (len_bits & 0x7);
        /* len_bits be multiple of 16K if repeat is set */
        if(asn__buf_resize(&st->buf, st->size + len_bytes + 1))
			RETURN_DIAG(ASN_DDR_ALLOC, RC_FAIL);

        ret = per_get_many_bits(pd, &st->buf[st->size], 0, len_bits);
        if(ret < 0) RETURN_DIAG(ASN_DDR_TRUNCATED, RC_WMORE);
		st->size += len_bytes;
	} while(repeat);
	ASN__NUL_TERMINATE(st->buf, st->size);	/* nul-terminate */

	return rval;
}

static asn_enc_rval_t BIT_STRING__encode_uper_value(
    const asn_TYPE_descriptor_t *td, const asn_per_constraints_t *constraints,
    const void *sptr, asn_per_outp_t *po);

asn_enc_rval_t
BIT_STRING_encode_uper(const asn_TYPE_descriptor_t *td,
                       const asn_per_constraints_t *constraints,
                       const void *sptr, asn_per_outp_t *po) {
    BIT_STRING_t tmp;
    uint8_t *to_free;
    const BIT_STRING_t *st = BIT_STRING__named_value(
        td, constraints, (const BIT_STRING_t *)sptr, &tmp, &to_free,
        1);
    asn_enc_rval_t er;

    if(!st && sptr) ASN__ENCODE_FAILED;
    er = BIT_STRING__encode_uper_value(td, constraints, st, po);
    FREEMEM(to_free);
    /* a failure names the caller's structure, not the prepared copy */
    if(er.encoded < 0 && er.structure_ptr == (const void *)st)
        er.structure_ptr = sptr;
    return er;
}

asn_enc_rval_t
BIT_STRING_encode_aper(const asn_TYPE_descriptor_t *td,
                       const asn_per_constraints_t *constraints,
                       const void *sptr, asn_per_outp_t *po) {
    BIT_STRING_t tmp;
    uint8_t *to_free;
    const BIT_STRING_t *st = BIT_STRING__named_value(
        td, constraints, (const BIT_STRING_t *)sptr, &tmp, &to_free,
        1);
    asn_enc_rval_t er;

    if(!st && sptr) ASN__ENCODE_FAILED;
    er = OCTET_STRING_encode_aper(td, constraints, st, po);
    FREEMEM(to_free);
    /* a failure names the caller's structure, not the prepared copy */
    if(er.encoded < 0 && er.structure_ptr == (const void *)st)
        er.structure_ptr = sptr;
    return er;
}

static asn_enc_rval_t
BIT_STRING__encode_uper_value(const asn_TYPE_descriptor_t *td,
                       const asn_per_constraints_t *constraints,
                       const void *sptr, asn_per_outp_t *po) {
    const asn_OCTET_STRING_specifics_t *specs =
        td->specifics ? (const asn_OCTET_STRING_specifics_t *)td->specifics
                      : &asn_SPC_BIT_STRING_specs;
    const asn_per_constraints_t *pc =
        constraints ? constraints : td->encoding_constraints.per_constraints;
	const asn_per_constraint_t *csiz;
	const BIT_STRING_t *st = (const BIT_STRING_t *)sptr;
	asn_enc_rval_t er = { 0, 0, 0 };
	int inext = 0;		/* Lies not within extension root */
	size_t size_in_bits;
	const uint8_t *buf;
	int ret;
	int ct_extensible;

	if(!st || (!st->buf && st->size))
		ASN__ENCODE_FAILED;

	if(specs->subvariant == ASN_OSUBV_BIT) {
        if(BIT_STRING__MALFORMED(st))
            ASN__ENCODE_FAILED;
    } else {
		ASN__ENCODE_FAILED;
    }

	if(pc) {
        csiz = &pc->size;
    } else {
		csiz = &asn_DEF_BIT_STRING_constraint_size;
	}
	ct_extensible = csiz->flags & APC_EXTENSIBLE;

    /* The value as given (BIT_STRING__named_value prepared a NamedBitList
     * one); unused bits are never written. */
    size_in_bits = 8 * st->size - st->bits_unused;

    ASN_DEBUG(
        "Encoding %s into %" ASN_PRI_SIZE " bits"
        " (%ld..%ld, effective %d)%s",
        td->name, size_in_bits, csiz->lower_bound, csiz->upper_bound,
        csiz->effective_bits, ct_extensible ? " EXT" : "");

    /* Figure out whether size lies within PER visible constraint */

    /* X.691 16.6: the root bounds the length, whatever the size of its
     * bounds; without an extension marker no other length can be encoded.
     * A NamedBitList value has its 0 bits up to "lb" already (16.3); any
     * other BIT STRING keeps its length (16.6, 16.11) */
    if((csiz->flags & (APC_SEMI_CONSTRAINED | APC_CONSTRAINED))
       && ((ssize_t)size_in_bits < csiz->lower_bound
           || ((csiz->flags & APC_CONSTRAINED)
               && (ssize_t)size_in_bits > csiz->upper_bound))) {
        if(!ct_extensible) ASN__ENCODE_FAILED;
        csiz = &asn_DEF_BIT_STRING_constraint_size;
        inext = 1;
    }

    if(ct_extensible) {
		/* Declare whether length is [not] within extension root */
		if(per_put_few_bits(po, inext, 1))
			ASN__ENCODE_FAILED;
	}

    if(csiz->effective_bits >= 0 && !inext) {
        ASN_DEBUG("Encoding %" ASN_PRI_SIZE " bits, length in %d bits",
                  size_in_bits, csiz->effective_bits);
        ret = per_put_few_bits(po, size_in_bits - csiz->lower_bound,
                               csiz->effective_bits);
        if(ret) ASN__ENCODE_FAILED;
        ret = per_put_many_bits(po, st->buf, size_in_bits);
        if(ret) ASN__ENCODE_FAILED;
        ASN__ENCODED_OK(er);
    }

    ASN_DEBUG("Encoding %" ASN_PRI_SIZE " bytes", st->size);

    buf = st->buf;
    do {
        int need_eom = 0;
        ssize_t maySave = uper_put_length(po, size_in_bits, &need_eom);
        if(maySave < 0) ASN__ENCODE_FAILED;

        ASN_DEBUG("Encoding %" ASN_PRI_SSIZE " of %" ASN_PRI_SIZE "", maySave, size_in_bits);

        ret = per_put_many_bits(po, buf, maySave);
        if(ret) ASN__ENCODE_FAILED;

        if(buf) buf += maySave >> 3;    /* empty value: no NULL + 0 */
        size_in_bits -= maySave;
        assert(!(maySave & 0x07) || !size_in_bits);
        if(need_eom && uper_put_length(po, 0, 0))
            ASN__ENCODE_FAILED; /* End of Message length */
    } while(size_in_bits);

    ASN__ENCODED_OK(er);
}

#endif  /* ASN_DISABLE_PER_SUPPORT */

static asn_random_fill_result_t
BIT_STRING__draw(const asn_TYPE_descriptor_t *td, void **sptr,
                 const asn_encoding_constraints_t *constraints,
                 size_t max_length) {
    const asn_OCTET_STRING_specifics_t *specs =
        td->specifics ? (const asn_OCTET_STRING_specifics_t *)td->specifics
                      : &asn_SPC_BIT_STRING_specs;
    asn_random_fill_result_t result_ok = {ARFILL_OK, 1};
    asn_random_fill_result_t result_failed = {ARFILL_FAILED, 0};
    asn_random_fill_result_t result_skipped = {ARFILL_SKIPPED, 0};
    static unsigned lengths[] = {0,     1,     2,     3,     4,     8,
                                 126,   127,   128,   16383, 16384, 16385,
                                 65534, 65535, 65536, 65537};
    uint8_t *buf;
    uint8_t *bend;
    uint8_t *b;
    size_t rnd_bits, rnd_len;
    BIT_STRING_t *st;

    if(max_length == 0) return result_skipped;

    switch(specs->subvariant) {
    case ASN_OSUBV_ANY:
        return result_failed;
    case ASN_OSUBV_BIT:
        break;
    default:
        break;
    }

    /* Figure out how far we should go */
    rnd_bits = ASN__RANDOM_OF(lengths);
    if(!constraints || !constraints->per_constraints)
        constraints = &td->encoding_constraints;
    if(constraints->per_constraints) {
        const asn_per_constraint_t *pc = &constraints->per_constraints->size;
        /* No value of this type can be made */
        if(ASN__SIZE_UNREACHABLE(pc) && !(pc->flags & APC_EXTENSIBLE))
            return result_skipped;
        /* A root that no length reaches does not bound the values */
        if((pc->flags & APC_CONSTRAINED) && !ASN__SIZE_UNREACHABLE(pc)) {
            /* Not more than the limit: an upper bound may be huge (one
             * beyond INT64_MAX is held as a negative number) */
            int beyond = pc->upper_bound < 0
                         || (size_t)pc->upper_bound >= max_length;
            long suggested_upper_bound =
                beyond ? (ssize_t)max_length : pc->upper_bound;
            if(max_length < (size_t)pc->lower_bound) {
                return result_skipped;
            }
            if(pc->flags & APC_EXTENSIBLE) {
                switch(asn_random_between(0, 5)) {
                case 0:
                    if(pc->lower_bound > 0) {
                        rnd_bits = pc->lower_bound - 1;
                        break;
                    }
                    /* Fall through */
                case 1:
                    rnd_bits = beyond ? asn_random_between(
                                   pc->lower_bound, suggested_upper_bound)
                                      : pc->upper_bound + 1;
                    break;
                case 2:
                    /* Keep rnd_bits from the table */
                    if(rnd_bits < max_length) {
                        break;
                    }
                    /* Fall through */
                default:
                    rnd_bits = asn_random_between(pc->lower_bound,
                                                  suggested_upper_bound);
                }
            } else {
                rnd_bits =
                    asn_random_between(pc->lower_bound, suggested_upper_bound);
            }
        } else if((pc->flags & APC_SEMI_CONSTRAINED)
                  && !(pc->flags & APC_EXTENSIBLE) && pc->lower_bound > 0) {
            /* lb..MAX: the encoders refuse a shorter value */
            if(max_length < (size_t)pc->lower_bound) {
                return result_skipped;
            }
            rnd_bits = asn_random_between(pc->lower_bound, max_length);
        } else {
            rnd_bits = asn_random_between(0, max_length - 1);
        }
    } else if(rnd_bits >= max_length) {
        rnd_bits = asn_random_between(0, max_length - 1);
    }

    {
        /* The sizes of a type with EXCEPT, listed by its check */
        asn_size_fill_t fill = {0, 0};
        asn_constr_check_f *check = td->encoding_constraints.general_constraints;
        if(constraints->general_constraints)
            constraints->general_constraints(td, 0, asn_size_fill_request,
                                             &fill);
        if(!fill.nlengths && check)
            check(td, 0, asn_size_fill_request, &fill);
        if(fill.nlengths) {
            size_t n = fill.nlengths;
            const size_t *range;
            while(n > 1 && fill.lengths[n - 1][0] > max_length) n--;
            range = fill.lengths[asn_random_between(0, n - 1)];
            if(max_length <= range[0])
                rnd_bits = range[0];
            else
                rnd_bits = asn_random_between(
                    range[0], range[1] < max_length ? range[1] : max_length);
        }
    }

    rnd_len = (rnd_bits + 7) / 8;
    buf = CALLOC(1, rnd_len + 1);
    if(!buf) return result_failed;

    bend = &buf[rnd_len];

    for(b = buf; b < bend; b++) {
        *(uint8_t *)b = asn_random_between(0, 255);
    }
    *b = 0; /* Zero-terminate just in case. */

    if(*sptr) {
        st = *sptr;
        FREEMEM(st->buf);
    } else {
        st = (BIT_STRING_t *)asn__struct_new(sptr, specs->struct_size);
        if(!st) {
            FREEMEM(buf);
            return result_failed;
        }
    }

    st->buf = buf;
    st->size = rnd_len;
    st->bits_unused = (8 - (rnd_bits & 0x7)) & 0x7;
    if(st->bits_unused) {
        assert(st->size > 0);
        st->buf[st->size-1] &= 0xff << st->bits_unused;
    }

    result_ok.length = st->size;
    return result_ok;
}

/*
 * A drawn value may be one which the constraint takes away (X.680 50.2),
 * such as "SIZE(3) EXCEPT '101'B": draw again a few times.
 */
asn_random_fill_result_t
BIT_STRING_random_fill(const asn_TYPE_descriptor_t *td, void **sptr,
                       const asn_encoding_constraints_t *constraints,
                       size_t max_length) {
    asn_constr_check_f *check = td->encoding_constraints.general_constraints;
    asn_random_fill_result_t res;
    int i;

    for(i = 0;; i++) {
        res = BIT_STRING__draw(td, sptr, constraints, max_length);
        if(res.code != ARFILL_OK
           || ((!constraints || !constraints->general_constraints
                || !constraints->general_constraints(td, *sptr, 0, 0))
               && (!check || !check(td, *sptr, 0, 0))))
            return res;
        if(i == 16) break;
    }
    /* No size of the other parts gives a value: take a listed one */
    (void)asn_random_fill_listed(td, *sptr,
        constraints && constraints->general_constraints
            ? constraints->general_constraints : check);
    return res;
}
