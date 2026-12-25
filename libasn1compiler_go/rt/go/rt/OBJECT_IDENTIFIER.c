/*-
 * Copyright (c) 2003, 2004 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <INTEGER.h>
#include <OBJECT_IDENTIFIER.h>
#include <OCTET_STRING.h>
#include <limits.h>	/* for CHAR_BIT */
#include <errno.h>

/*
 * OBJECT IDENTIFIER basic type description.
 */
static const ber_tlv_tag_t asn_DEF_OBJECT_IDENTIFIER_tags[] = {
	(ASN_TAG_CLASS_UNIVERSAL | (6 << 2))
};
asn_TYPE_operation_t asn_OP_OBJECT_IDENTIFIER = {
	ASN__PRIMITIVE_TYPE_free,
	OBJECT_IDENTIFIER_print,
	OCTET_STRING_compare,   /* Implemented in terms of a string comparison */
	OBJECT_IDENTIFIER_decode_ber,
	OBJECT_IDENTIFIER_encode_der,
	OBJECT_IDENTIFIER_decode_xer,
	OBJECT_IDENTIFIER_encode_xer,
#ifdef	ASN_DISABLE_OER_SUPPORT
	0,
	0,
#else
	OBJECT_IDENTIFIER_decode_oer,
	OBJECT_IDENTIFIER_encode_oer,
#endif  /* ASN_DISABLE_OER_SUPPORT */
#ifdef	ASN_DISABLE_PER_SUPPORT
	0,
	0,
	0,
	0,
#else
	OBJECT_IDENTIFIER_decode_uper,
	OBJECT_IDENTIFIER_encode_uper,
	OBJECT_IDENTIFIER_decode_aper,
	OBJECT_IDENTIFIER_encode_aper,
#endif	/* ASN_DISABLE_PER_SUPPORT */
	OBJECT_IDENTIFIER_random_fill,
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	OBJECT_IDENTIFIER_decode_jer,
	OBJECT_IDENTIFIER_encode_jer
#else
	0,
	0
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
};
asn_TYPE_descriptor_t asn_DEF_OBJECT_IDENTIFIER = {
	"OBJECT IDENTIFIER",
	"OBJECT_IDENTIFIER",
	&asn_OP_OBJECT_IDENTIFIER,
	asn_DEF_OBJECT_IDENTIFIER_tags,
	sizeof(asn_DEF_OBJECT_IDENTIFIER_tags)
	    / sizeof(asn_DEF_OBJECT_IDENTIFIER_tags[0]),
	asn_DEF_OBJECT_IDENTIFIER_tags,	/* Same as above */
	sizeof(asn_DEF_OBJECT_IDENTIFIER_tags)
	    / sizeof(asn_DEF_OBJECT_IDENTIFIER_tags[0]),
	{ 0, 0, OBJECT_IDENTIFIER_constraint, 0, 0, 0 },
	0, 0,	/* No members */
	0	/* No specifics */
};

int
OBJECT_IDENTIFIER__bad_contents(const uint8_t *buf, size_t size) {
    (void)buf;
    (void)size;

    /* finished last subidentifier */
    if(size && (buf[size - 1] & 0x80)) return 1;

    /* fewest octets */
    {
        size_t i;
        /* no subidentifier starts with 0x80 */
        for(i = 0; i < size; i++) {
            if(buf[i] == 0x80 && (i == 0 || !(buf[i - 1] & 0x80)))
                return 1;
        }
    }

    return 0;
}

#ifndef  ASN_DISABLE_OER_SUPPORT
/*
 * An OBJECT IDENTIFIER has one or more contents octets (X.690 8.19.2,
 * X.696 21). RELATIVE-OID, which shares the primitive decoder, may have none.
 */
asn_dec_rval_t
OBJECT_IDENTIFIER_decode_oer(const asn_codec_ctx_t *opt_codec_ctx,
                             const asn_TYPE_descriptor_t *td,
                             const asn_oer_constraints_t *constraints,
                             void **sptr, const void *ptr, size_t size) {
    asn_dec_rval_t rval = oer_decode_primitive(opt_codec_ctx, td, constraints,
                                               sptr, ptr, size);
    if(rval.code == RC_OK) {
        const OBJECT_IDENTIFIER_t *st = (const OBJECT_IDENTIFIER_t *)*sptr;
        if(st->size == 0 || OBJECT_IDENTIFIER__bad_contents(st->buf, st->size))
            ASN__DECODE_FAILED;
    }
    return rval;
}

/* There is no encoding of a value without subidentifiers */
asn_enc_rval_t
OBJECT_IDENTIFIER_encode_oer(const asn_TYPE_descriptor_t *td,
                             const asn_oer_constraints_t *constraints,
                             const void *sptr, asn_app_consume_bytes_f *cb,
                             void *app_key) {
    const OBJECT_IDENTIFIER_t *st = (const OBJECT_IDENTIFIER_t *)sptr;

    if(!st || !st->buf || !st->size) ASN__ENCODE_FAILED;
    return oer_encode_primitive(td, constraints, sptr, cb, app_key);
}
#endif  /* ASN_DISABLE_OER_SUPPORT */

#ifndef ASN_DISABLE_PER_SUPPORT
/* X.691 24: the contents octets of X.690 8.19, of which there is at least one */
static asn_dec_rval_t
OBJECT_IDENTIFIER__check_per(const asn_codec_ctx_t *opt_codec_ctx,
                             const asn_TYPE_descriptor_t *td, void **sptr,
                             asn_per_data_t *pd, asn_dec_rval_t rval) {
    (void)opt_codec_ctx;
    (void)pd;
    if(rval.code == RC_OK) {
        const OBJECT_IDENTIFIER_t *st = (const OBJECT_IDENTIFIER_t *)*sptr;

        /* no contents */
        if(st->size == 0)
            ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_LENGTH, td, pd);

        if(OBJECT_IDENTIFIER__bad_contents(st->buf, st->size))
            ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_OTHER, td, pd);
    }
    return rval;
}

asn_dec_rval_t
OBJECT_IDENTIFIER_decode_uper(const asn_codec_ctx_t *opt_codec_ctx,
                              const asn_TYPE_descriptor_t *td,
                              const asn_per_constraints_t *constraints,
                              void **sptr, asn_per_data_t *pd) {
    asn_dec_rval_t rval = OCTET_STRING_decode_uper(opt_codec_ctx, td,
                                                   constraints, sptr, pd);
    return OBJECT_IDENTIFIER__check_per(opt_codec_ctx, td, sptr, pd, rval);
}

asn_dec_rval_t
OBJECT_IDENTIFIER_decode_aper(const asn_codec_ctx_t *opt_codec_ctx,
                              const asn_TYPE_descriptor_t *td,
                              const asn_per_constraints_t *constraints,
                              void **sptr, asn_per_data_t *pd) {
    asn_dec_rval_t rval = OCTET_STRING_decode_aper(opt_codec_ctx, td,
                                                   constraints, sptr, pd);
    return OBJECT_IDENTIFIER__check_per(opt_codec_ctx, td, sptr, pd, rval);
}

asn_enc_rval_t
OBJECT_IDENTIFIER_encode_uper(const asn_TYPE_descriptor_t *td,
                              const asn_per_constraints_t *constraints,
                              const void *sptr, asn_per_outp_t *po) {
    const OBJECT_IDENTIFIER_t *st = (const OBJECT_IDENTIFIER_t *)sptr;

    if(!st || !st->buf || !st->size) ASN__ENCODE_FAILED;
    return OCTET_STRING_encode_uper(td, constraints, sptr, po);
}

asn_enc_rval_t
OBJECT_IDENTIFIER_encode_aper(const asn_TYPE_descriptor_t *td,
                              const asn_per_constraints_t *constraints,
                              const void *sptr, asn_per_outp_t *po) {
    const OBJECT_IDENTIFIER_t *st = (const OBJECT_IDENTIFIER_t *)sptr;

    if(!st || !st->buf || !st->size) ASN__ENCODE_FAILED;
    return OCTET_STRING_encode_aper(td, constraints, sptr, po);
}
#endif  /* ASN_DISABLE_PER_SUPPORT */

/*
 * X.690 8.19.2: one or more subidentifiers, the last octet of each with
 * bit 8 zero.
 */
asn_dec_rval_t
OBJECT_IDENTIFIER_decode_ber(const asn_codec_ctx_t *opt_codec_ctx,
                             const asn_TYPE_descriptor_t *td, void **sptr,
                             const void *buf_ptr, size_t size, int tag_mode) {
    asn_dec_rval_t rval = ber_decode_primitive(opt_codec_ctx, td, sptr,
                                               buf_ptr, size, tag_mode);
    if(rval.code == RC_OK) {
        const OBJECT_IDENTIFIER_t *st = (const OBJECT_IDENTIFIER_t *)*sptr;
        if(st->size == 0 || (st->buf[st->size - 1] & 0x80)
           || OBJECT_IDENTIFIER__bad_contents(st->buf, st->size))
            ASN__DECODE_FAILED;
    }
    return rval;
}

asn_enc_rval_t
OBJECT_IDENTIFIER_encode_der(const asn_TYPE_descriptor_t *td, const void *sptr,
                             int tag_mode, ber_tlv_tag_t tag,
                             asn_app_consume_bytes_f *cb, void *app_key) {
    const OBJECT_IDENTIFIER_t *st = (const OBJECT_IDENTIFIER_t *)sptr;

    if(!st || !st->buf || !st->size) ASN__ENCODE_FAILED;
    return der_encode_primitive(td, sptr, tag_mode, tag, cb, app_key);
}

int
OBJECT_IDENTIFIER_constraint(const asn_TYPE_descriptor_t *td, const void *sptr,
                             asn_app_constraint_failed_f *ctfailcb,
                             void *app_key) {
    const OBJECT_IDENTIFIER_t *st = (const OBJECT_IDENTIFIER_t *)sptr;

	if(st && st->buf) {
		if(st->size < 1) {
			ASN__CTFAIL(app_key, td, sptr,
				"%s: at least one numerical value "
				"expected (%s:%d)",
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

static ssize_t
OBJECT_IDENTIFIER_get_first_arcs(const uint8_t *arcbuf, size_t arcbuf_len,
                                 asn_oid_arc_t *arc0, asn_oid_arc_t *arc1) {
    asn_oid_arc_t value;

    ssize_t rd = OBJECT_IDENTIFIER_get_single_arc(arcbuf, arcbuf_len, &value);
    if(rd <= 0) return rd;

    if(value >= 80) {
        *arc0 = 2;
        *arc1 = value - 80;
    } else if(value >= 40) {
        *arc0 = 1;
        *arc1 = value - 40;
    } else {
        *arc0 = 0;
        *arc1 = value;
    }

    return rd;
}

ssize_t
OBJECT_IDENTIFIER_get_single_arc(const uint8_t *arcbuf, size_t arcbuf_len,
                                 asn_oid_arc_t *ret_value) {
    const uint8_t *b = arcbuf;
    const uint8_t *arcend = arcbuf + arcbuf_len; /* End of arc */

    if(arcbuf == arcend) {
        return 0;
    } else {
        asn_oid_arc_t accum;
	asn_oid_arc_t upper_limit = (ASN_OID_ARC_MAX >> 7);
	/* When the value reaches "upper_limit", it can take */
	/* at most one more digit. If it exceeds "upper_limit" */
	/* but there are more digits - it's an Overflow condition */
        /* Gather all bits into the accumulator */
        for(accum = 0; b < arcend; b++) {
            accum = (accum << 7) | (*b & ~0x80);
            if((*b & 0x80) == 0) { // no more digits
                if(accum <= ASN_OID_ARC_MAX) {
                    *ret_value = accum;
                    return 1 + (b - arcbuf);
                } else {
                    errno = ERANGE; /* Overflow */
                    return -1;
                }
            } else { // to make sure we aren't wrapping around
	      if(accum > upper_limit) {
		    errno = ERANGE; /* Overflow */
		    return -1;
	      }
	    }
        }
        errno = EINVAL;
        return -1;
    }

}

ssize_t
OBJECT_IDENTIFIER__dump_body(const OBJECT_IDENTIFIER_t *st,
                             asn_app_consume_bytes_f *cb, void *app_key) {
    char scratch[32];
    asn_oid_arc_t arc0, arc1;
    size_t produced = 0;
    size_t off = 0;
    ssize_t rd;
    int ret;

    rd = OBJECT_IDENTIFIER_get_first_arcs(st->buf, st->size, &arc0, &arc1);
    if(rd <= 0) {
        return -1;
    }

    ret = snprintf(scratch, sizeof(scratch), "%"PRIu32".%"PRIu32, arc0, arc1);
    if(ret >= (ssize_t)sizeof(scratch)) {
        return -1;
    }
    produced += ret;
    if(cb(scratch, ret, app_key) < 0)
        return -1;

    for(off = rd; ; ) {
        asn_oid_arc_t arc;
        rd = OBJECT_IDENTIFIER_get_single_arc(st->buf + off, st->size - off,
                                              &arc);
        if(rd < 0) {
            return -1;
        } else if(rd == 0) {
            /* No more arcs. */
            break;
        } else {
            off += rd;
            assert(off <= st->size);
            ret = snprintf(scratch, sizeof(scratch), ".%" PRIu32, arc);
            if(ret >= (ssize_t)sizeof(scratch)) {
                return -1;
            }
            produced += ret;
            if(cb(scratch, ret, app_key) < 0) return -1;
        }
    }

    if(off != st->size) {
        ASN_DEBUG("Could not scan to the end of Object Identifier");
        return -1;
    }

	return produced;
}

static enum xer_pbd_rval
OBJECT_IDENTIFIER__xer_body_decode(const asn_TYPE_descriptor_t *td, void *sptr,
                                   const void *chunk_buf, size_t chunk_size) {
    OBJECT_IDENTIFIER_t *st = (OBJECT_IDENTIFIER_t *)sptr;
    asn_oid_arc_t *arcs;
    size_t num_arcs;
    int ret;

    (void)td;

    /* X.680 32.3: numbers and identifier(number), no bare identifier */
    ret = OBJECT_IDENTIFIER__text_to_arcs((const char *)chunk_buf, chunk_size,
                                          1, &arcs, &num_arcs);
    if(ret == 1) return XPBD_NOT_BODY_IGNORE;
    if(ret == -1) return XPBD_BROKEN_ENCODING;
    if(ret) return XPBD_SYSTEM_FAILURE;

    /*
     * Convert arcs into BER representation.
     */
    ret = OBJECT_IDENTIFIER_set_arcs(st, arcs, num_arcs);
    FREEMEM(arcs);

    return ret ? XPBD_SYSTEM_FAILURE : XPBD_BODY_CONSUMED;
}

asn_dec_rval_t
OBJECT_IDENTIFIER_decode_xer(const asn_codec_ctx_t *opt_codec_ctx,
                             const asn_TYPE_descriptor_t *td, void **sptr,
                             const char *opt_mname, const void *buf_ptr,
                             size_t size) {
    return xer_decode_primitive(opt_codec_ctx, td,
		sptr, sizeof(OBJECT_IDENTIFIER_t), opt_mname,
			buf_ptr, size, OBJECT_IDENTIFIER__xer_body_decode);
}

asn_enc_rval_t
OBJECT_IDENTIFIER_encode_xer(const asn_TYPE_descriptor_t *td, const void *sptr,
                             int ilevel, enum xer_encoder_flags_e flags,
                             asn_app_consume_bytes_f *cb, void *app_key) {
    const OBJECT_IDENTIFIER_t *st = (const OBJECT_IDENTIFIER_t *)sptr;
    asn_enc_rval_t er = {0,0,0};

    (void)ilevel;
    (void)flags;

    if(!st || !st->buf) {
        ASN__ENCODE_FAILED;
    }

    er.encoded = OBJECT_IDENTIFIER__dump_body(st, cb, app_key);
    if(er.encoded < 0) ASN__ENCODE_FAILED;

    ASN__ENCODED_OK(er);
}

int
OBJECT_IDENTIFIER_print(const asn_TYPE_descriptor_t *td, const void *sptr,
                        int ilevel, asn_app_consume_bytes_f *cb,
                        void *app_key) {
    const OBJECT_IDENTIFIER_t *st = (const OBJECT_IDENTIFIER_t *)sptr;

	(void)td;	/* Unused argument */
	(void)ilevel;	/* Unused argument */

	if(!st || !st->buf)
		return (cb("<absent>", 8, app_key) < 0) ? -1 : 0;

	/* Dump preamble */
	if(cb("{ ", 2, app_key) < 0)
		return -1;

    if(OBJECT_IDENTIFIER__dump_body(st, cb, app_key) < 0) {
        return -1;
    }

    return (cb(" }", 2, app_key) < 0) ? -1 : 0;
}

ssize_t
OBJECT_IDENTIFIER_get_arcs(const OBJECT_IDENTIFIER_t *st, asn_oid_arc_t *arcs,
                           size_t arc_slots) {
    asn_oid_arc_t arc0, arc1;
    size_t num_arcs = 0;
    size_t off;
    ssize_t rd;

    if(!st || !st->buf) {
        errno = EINVAL;
        return -1;
    }

    rd = OBJECT_IDENTIFIER_get_first_arcs(st->buf, st->size, &arc0, &arc1);
    if(rd <= 0) {
        return -1;
    }
    num_arcs = 2;
    switch(arc_slots) {
    default:
    case 2:
        arcs[1] = arc1;
        /* Fall through */
    case 1:
        arcs[0] = arc0;
        /* Fall through */
    case 0:
        break;
    }

    for(off = rd; ; ) {
        asn_oid_arc_t arc;
        rd = OBJECT_IDENTIFIER_get_single_arc(st->buf + off, st->size - off,
                                              &arc);
        if(rd < 0) {
            return -1;
        } else if(rd == 0) {
            /* No more arcs. */
            break;
        } else {
            off += rd;
            if(num_arcs < arc_slots) {
                arcs[num_arcs] = arc;
            }
            num_arcs++;
        }
    }

    if(off != st->size) {
        return -1;
    }

    return num_arcs;
}


/*
 * Save the single value as an object identifier arc.
 */
ssize_t
OBJECT_IDENTIFIER_set_single_arc(uint8_t *arcbuf, size_t arcbuf_len,
                                 asn_oid_arc_t value) {
    /*
	 * The following conditions must hold:
	 * assert(arcbuf);
	 */
    uint8_t scratch[((sizeof(value) * CHAR_BIT + 6) / 7)];
    uint8_t *scratch_end = &scratch[sizeof(scratch)-1];
    uint8_t *b;
    size_t result_len;
    uint8_t mask;

    for(b = scratch_end, mask = 0; ; mask = 0x80, b--) {
        *b = mask | (value & 0x7f);
        value >>= 7;
        if(!value) {
            break;
        }
    }

    result_len = (scratch_end - b) + 1;

    if(result_len > arcbuf_len) {
        return -1;
    }

    memcpy(arcbuf, b, result_len);

	return result_len;
}

int
OBJECT_IDENTIFIER_set_arcs(OBJECT_IDENTIFIER_t *st, const asn_oid_arc_t *arcs,
                           size_t arc_slots) {
    uint8_t *buf;
    uint8_t *bp;
    ssize_t wrote;
    asn_oid_arc_t arc0;
    asn_oid_arc_t arc1;
    size_t size;
    size_t i;

    if(!st || !arcs || arc_slots < 2) {
        errno = EINVAL;
		return -1;
	}

    arc0 = *arcs;
    arc1 = *(arcs + 1);

	if(arc0 <= 1) {
		if(arc1 >= 40) {
			/* 8.19.4: At most 39 subsequent values (including 0) */
			errno = ERANGE;
			return -1;
		}
    } else if(arc0 == 2) {
        if(arc1 > ASN_OID_ARC_MAX - 80) {
            errno = ERANGE;
            return -1;
        }
    } else if(arc0 > 2) {
        /* 8.19.4: Only three values are allocated from the root node */
        errno = ERANGE;
        return -1;
    }

    /*
	 * After above tests it is known that the value of arc0 is completely
	 * trustworthy (0..2). However, the arc1's value is still meaningless.
	 */

    /*
     * Roughly estimate the maximum size necessary to encode these arcs.
     * This estimation implicitly takes in account the following facts,
     * that cancel each other:
     * 	* the first two arcs are encoded in a single value.
     * 	* the first value may require more space (+1 byte)
     * 	* the value of the first arc which is in range (0..2)
     */
    size = ((sizeof(asn_oid_arc_t) * CHAR_BIT + 6) / 7) * arc_slots;
    bp = buf = (uint8_t *)MALLOC(size + 1);
    if(!buf) {
        /* ENOMEM */
        return -1;
    }

    wrote = OBJECT_IDENTIFIER_set_single_arc(bp, size, arc0 * 40 + arc1);
    if(wrote <= 0) {
        FREEMEM(buf);
        return -1;
    }
    assert((size_t)wrote <= size);
    bp += wrote;
    size -= wrote;

    for(i = 2; i < arc_slots; i++) {
		wrote = OBJECT_IDENTIFIER_set_single_arc(bp, size, arcs[i]);
        if(wrote <= 0) {
            FREEMEM(buf);
            return -1;
        }
        assert((size_t)wrote <= size);
        bp += wrote;
        size -= wrote;
    }

    /*
	 * Replace buffer.
	 */
	*bp = '\0';
	FREEMEM(st->buf);
	st->buf = buf;
	st->size = bp - buf;

	return 0;
}

ssize_t
OBJECT_IDENTIFIER_parse_arcs(const char *oid_text, ssize_t oid_txt_length,
                             asn_oid_arc_t *arcs, size_t arcs_count,
                             const char **opt_oid_text_end) {
    size_t num_arcs = 0;
    const char *oid_end;
	enum {
		ST_LEADSPACE,
		ST_TAILSPACE,
		ST_AFTERVALUE,	/* Next character ought to be '.' or a space */
		ST_WAITDIGITS 	/* Next character is expected to be a digit */
	} state = ST_LEADSPACE;

	if(!oid_text || oid_txt_length < -1 || (arcs_count && !arcs)) {
		if(opt_oid_text_end) *opt_oid_text_end = oid_text;
		errno = EINVAL;
		return -1;
	}

	if(oid_txt_length == -1)
		oid_txt_length = strlen(oid_text);

#define _OID_CAPTURE_ARC(oid_text, oid_end)                       \
    do {                                                          \
        const char *endp = oid_end;                               \
        unsigned long value;                                      \
        switch(asn_strtoul_lim(oid_text, &endp, &value)) {        \
        case ASN_STRTOX_EXTRA_DATA:                               \
        case ASN_STRTOX_OK:                                       \
            if(value <= ASN_OID_ARC_MAX) {                        \
                if(num_arcs < arcs_count) arcs[num_arcs] = value; \
                num_arcs++;                                       \
                oid_text = endp - 1;                              \
                break;                                            \
            }                                                     \
            /* Fall through */                                    \
        case ASN_STRTOX_ERROR_RANGE:                              \
            if(opt_oid_text_end) *opt_oid_text_end = oid_text;    \
            errno = ERANGE;                                       \
            return -1;                                            \
        case ASN_STRTOX_ERROR_INVAL:                              \
        case ASN_STRTOX_EXPECT_MORE:                              \
            if(opt_oid_text_end) *opt_oid_text_end = oid_text;    \
            errno = EINVAL;                                       \
            return -1;                                            \
        }                                                         \
    } while(0)

    for(oid_end = oid_text + oid_txt_length; oid_text<oid_end; oid_text++) {
	    switch(*oid_text) {
	    case 0x09: case 0x0a: case 0x0d: case 0x20:	/* whitespace */
		switch(state) {
		case ST_LEADSPACE:
		case ST_TAILSPACE:
			continue;
		case ST_AFTERVALUE:
			state = ST_TAILSPACE;
			continue;
		case ST_WAITDIGITS:
			break;	/* Digits expected after ".", got whitespace */
		}
		break;
	    case 0x2e:	/* '.' */
		switch(state) {
		case ST_LEADSPACE:
		case ST_TAILSPACE:
		case ST_WAITDIGITS:
			if(opt_oid_text_end)
				*opt_oid_text_end = oid_text;
			errno = EINVAL;	/* Broken OID */
			return -1;
			break;
		case ST_AFTERVALUE:
			state = ST_WAITDIGITS;
			continue;
		}
		break;
	    case 0x30: case 0x31: case 0x32: case 0x33: case 0x34:
	    case 0x35: case 0x36: case 0x37: case 0x38: case 0x39:
		switch(state) {
		case ST_TAILSPACE:
		case ST_AFTERVALUE:
			if(opt_oid_text_end)
				*opt_oid_text_end = oid_text;
			errno = EINVAL;	/* "1. 1" => broken OID */
			return -1;
		case ST_LEADSPACE:
		case ST_WAITDIGITS:
			_OID_CAPTURE_ARC(oid_text, oid_end);
			state = ST_AFTERVALUE;
			continue;
		}
		break;
	    default:
		/* Unexpected symbols */
		state = ST_WAITDIGITS;
		break;
	    } /* switch() */
	    break;
	} /* for() */


	if(opt_oid_text_end) *opt_oid_text_end = oid_text;

	/* Finalize last arc */
	switch(state) {
	case ST_LEADSPACE:
		return 0; /* No OID found in input data */
	case ST_WAITDIGITS:
		errno = EINVAL;	/* Broken OID */
		return -1;
	case ST_AFTERVALUE:
	case ST_TAILSPACE:
		return num_arcs;
	}

	errno = EINVAL;	/* Broken OID */
	return -1;
}

static int
OBJECT_IDENTIFIER__is_space(char c) {
    return c == 0x09 || c == 0x0a || c == 0x0d || c == 0x20;
}

/*
 * Read the text of an XMLObjectIdentifierValue or XMLRelativeOIDValue (X.680
 * 32.3, 33.3): numbers separated by dots, each one optionally written as
 * identifier(number) (XMLNameAndNumberForm). The identifier is not part of the
 * value (X.680 32.10) and is dropped; a lone identifier (NameForm) is refused
 * because there is no table of names. "allow_space" lets white space stand
 * around the text (Basic XER).
 * Returns 0 and the arcs (FREEMEM() them), 1 when the text has no arc at all
 * (only white space), -1 for a broken text, -2 when out of memory.
 */
int
OBJECT_IDENTIFIER__text_to_arcs(const char *text, size_t len, int allow_space,
                                asn_oid_arc_t **ret_arcs, size_t *ret_count) {
    char *plain;
    asn_oid_arc_t *arcs;
    const char *endptr;
    ssize_t num_arcs;
    size_t i = 0;
    size_t o = 0;

    *ret_arcs = NULL;
    *ret_count = 0;
    if(!text) return -1;

    plain = (char *)MALLOC(len + 1);
    if(!plain) return -2;

    while(i < len) {
        char c = text[i];
        if((c >= '0' && c <= '9') || c == '.'
           || (allow_space && OBJECT_IDENTIFIER__is_space(c))) {
            plain[o++] = c;
            i++;
        } else if(c >= 'a' && c <= 'z') {
            /* identifier "(" number ")", X.680 12.3, 32.3: no space inside */
            size_t j = i + 1;
            if(i && text[i - 1] != '.' && !OBJECT_IDENTIFIER__is_space(text[i - 1]))
                goto broken;
            for(; j < len; j++) {
                c = text[j];
                if((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')
                   || (c >= '0' && c <= '9'))
                    continue;
                if(c == '-' && j + 1 < len && text[j + 1] != '-' && text[j + 1] != '(')
                    continue;
                break;
            }
            /* a name without "(number)" is a NameForm: no table of names */
            if(j >= len || text[j] != '(') goto broken;
            i = ++j;
            while(i < len && text[i] >= '0' && text[i] <= '9')
                plain[o++] = text[i++];
            if(i == j || i >= len || text[i] != ')') goto broken;
            i++;
            if(i < len && text[i] != '.'
               && !(allow_space && OBJECT_IDENTIFIER__is_space(text[i])))
                goto broken;
        } else {
            goto broken;
        }
    }
    ASN__NUL_TERMINATE(plain, o);

    num_arcs = OBJECT_IDENTIFIER_parse_arcs(plain, o, NULL, 0, &endptr);
    if(num_arcs < 0 || endptr != plain + o) goto broken;
    if(num_arcs == 0) {
        FREEMEM(plain);
        return 1;
    }
    arcs = (asn_oid_arc_t *)MALLOC(num_arcs * sizeof(asn_oid_arc_t));
    if(!arcs) {
        FREEMEM(plain);
        return -2;
    }
    if(OBJECT_IDENTIFIER_parse_arcs(plain, o, arcs, num_arcs, &endptr)
       != num_arcs) {
        FREEMEM(arcs);
        goto broken;
    }
    FREEMEM(plain);
    *ret_arcs = arcs;
    *ret_count = num_arcs;
    return 0;
broken:
    FREEMEM(plain);
    return -1;
}

/*
 * Generate values from the list of interesting values, or just a random
 * value up to the upper limit.
 */
static asn_oid_arc_t
OBJECT_IDENTIFIER__biased_random_arc(asn_oid_arc_t upper_bound) {
    const asn_oid_arc_t values[] = {0, 1, 127, 128, 129, 254, 255, 256};
    asn_oid_arc_t value;

    switch(asn_random_between(0, 2)) {
    case 0:
        value = ASN__RANDOM_OF(values);
        if(value < upper_bound) {
            return value;
        }
        /* Fall through */
    case 1:
        return asn_random_between(0, upper_bound);
    case 2:
    default:
        return upper_bound;
    }
}

asn_random_fill_result_t
OBJECT_IDENTIFIER_random_fill(const asn_TYPE_descriptor_t *td, void **sptr,
                              const asn_encoding_constraints_t *constraints,
                              size_t max_length) {
    asn_random_fill_result_t result_ok = {ARFILL_OK, 1};
    asn_random_fill_result_t result_failed = {ARFILL_FAILED, 0};
    asn_random_fill_result_t result_skipped = {ARFILL_SKIPPED, 0};
    OBJECT_IDENTIFIER_t *st;
    asn_oid_arc_t arcs[5];
    size_t arcs_len = asn_random_between(2, 5);
    size_t i;

    (void)constraints;

    if(max_length < arcs_len) return result_skipped;

    if(*sptr) {
        st = *sptr;
    } else {
        st = CALLOC(1, sizeof(*st));
    }

    arcs[0] = asn_random_between(0, 2);
    arcs[1] = OBJECT_IDENTIFIER__biased_random_arc(
        arcs[0] <= 1 ? 39 : (ASN_OID_ARC_MAX - 80));
    for(i = 2; i < arcs_len; i++) {
        arcs[i] = OBJECT_IDENTIFIER__biased_random_arc(ASN_OID_ARC_MAX);
    }

    if(OBJECT_IDENTIFIER_set_arcs(st, arcs, arcs_len)) {
        if(st != *sptr) {
            ASN_STRUCT_FREE(*td, st);
        }
        return result_failed;
    }

    *sptr = st;

    result_ok.length = st->size;
    return result_ok;
}
