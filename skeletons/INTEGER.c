/*-
 * Copyright (c) 2003-2014 Lev Walkin <vlm@lionet.info>.
 * All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <INTEGER.h>
#include <asn_codecs_prim.h>	/* Encoder and decoder of a primitive type */
#include <errno.h>

/*
 * INTEGER basic type description.
 */
static const ber_tlv_tag_t asn_DEF_INTEGER_tags[] = {
	(ASN_TAG_CLASS_UNIVERSAL | (2 << 2))
};
asn_TYPE_operation_t asn_OP_INTEGER = {
	INTEGER_free,
	INTEGER_print,
	INTEGER_compare,
	INTEGER_decode_ber,
	INTEGER_encode_der,
	INTEGER_decode_xer,
	INTEGER_encode_xer,
#ifdef  ASN_DISABLE_OER_SUPPORT
	0,
	0,
#else
	INTEGER_decode_oer,     /* OER decoder */
	INTEGER_encode_oer,     /* Canonical OER encoder */
#endif  /* ASN_DISABLE_OER_SUPPORT */
#ifdef	ASN_DISABLE_PER_SUPPORT
	0,
	0,
	0,
	0,
#else
	INTEGER_decode_uper,	/* Unaligned PER decoder */
	INTEGER_encode_uper,	/* Unaligned PER encoder */
	INTEGER_decode_aper,	/* Aligned PER decoder */
	INTEGER_encode_aper,	/* Aligned PER encoder */
#endif	/* ASN_DISABLE_PER_SUPPORT */
	INTEGER_random_fill,
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	INTEGER_decode_jer,
	INTEGER_encode_jer
#else
	0,
	0
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
};
asn_TYPE_descriptor_t asn_DEF_INTEGER = {
	"INTEGER",
	"INTEGER",
	&asn_OP_INTEGER,
	asn_DEF_INTEGER_tags,
	sizeof(asn_DEF_INTEGER_tags) / sizeof(asn_DEF_INTEGER_tags[0]),
	asn_DEF_INTEGER_tags,	/* Same as above */
	sizeof(asn_DEF_INTEGER_tags) / sizeof(asn_DEF_INTEGER_tags[0]),
	{ 0, 0, asn_generic_no_constraint, 0, 0, 0 },
	0, 0,	/* No members */
	0	/* No specifics */
};

/*
 * X.690 8.3.2: the first octet and bit 8 of the second one are not all
 * ones and not all zero.
 */
int
INTEGER__redundant_octet(const uint8_t *buf, size_t size) {
    return size > 1
           && ((buf[0] == 0x00 && !(buf[1] & 0x80))
               || (buf[0] == 0xff && (buf[1] & 0x80)));
}

/*
 * X.690 8.3.1: the contents are one or more octets.
 */
asn_dec_rval_t
INTEGER_decode_ber(const asn_codec_ctx_t *opt_codec_ctx,
                   const asn_TYPE_descriptor_t *td, void **sptr,
                   const void *buf_ptr, size_t size, int tag_mode) {
    asn_dec_rval_t rval = ber_decode_primitive(opt_codec_ctx, td, sptr,
                                               buf_ptr, size, tag_mode);
    if(rval.code == RC_OK) {
        const INTEGER_t *st = (const INTEGER_t *)*sptr;
        if(st->size == 0 || INTEGER__redundant_octet(st->buf, st->size))
            ASN__DECODE_FAILED;
    }
    return rval;
}

/*
 * Encode INTEGER type using DER.
 */
asn_enc_rval_t
INTEGER_encode_der(const asn_TYPE_descriptor_t *td, const void *sptr,
                   int tag_mode, ber_tlv_tag_t tag, asn_app_consume_bytes_f *cb,
                   void *app_key) {
    const INTEGER_t *st = (const INTEGER_t *)sptr;
    asn_enc_rval_t rval;
    INTEGER_t effective_integer;

	ASN_DEBUG("%s %s as INTEGER (tm=%d)",
		cb?"Encoding":"Estimating", td->name, tag_mode);

	/* X.690 8.3.1: there is no encoding without contents octets */
	if(!st || !st->buf || !st->size) ASN__ENCODE_FAILED;

	{
		/* An unknown enumeration has no number to encode (X.680 7.2) */
		asn_int_t value;
		if(INTEGER_takes_unknown(
			   (const asn_INTEGER_specifics_t *)td->specifics)
		   && asn_INTEGER2int64(st, &value) == 0 && value == INT64_MIN)
			ASN__ENCODE_FAILED;
	}

	/*
	 * Canonicalize integer in the buffer.
	 * (Remove too long sign extension, remove some first 0x00 bytes)
	 */
	{
		uint8_t *buf = st->buf;
		uint8_t *end1 = buf + st->size - 1;
		int shift;

		/* Compute the number of superfluous leading bytes */
		for(; buf < end1; buf++) {
			/*
			 * If the contents octets of an integer value encoding
			 * consist of more than one octet, then the bits of the
			 * first octet and bit 8 of the second octet:
			 * a) shall not all be ones; and
			 * b) shall not all be zero.
			 */
			switch(*buf) {
			case 0x00: if((buf[1] & 0x80) == 0)
					continue;
				break;
			case 0xff: if((buf[1] & 0x80))
					continue;
				break;
			}
			break;
		}

		/* Remove leading superfluous bytes from the integer */
		shift = buf - st->buf;
		if(shift) {
            union {
                const uint8_t *c_buf;
                uint8_t *nc_buf;
            } unconst;
            unconst.c_buf = st->buf;
            effective_integer.buf = unconst.nc_buf + shift;
            effective_integer.size = st->size - shift;

            st = &effective_integer;
        }
    }

    rval = der_encode_primitive(td, st, tag_mode, tag, cb, app_key);
    if(rval.structure_ptr == &effective_integer) {
        rval.structure_ptr = sptr;
    }
    return rval;
}

static const asn_INTEGER_enum_map_t *INTEGER_map_enum2value(
    const asn_INTEGER_specifics_t *specs, const char *lstart,
    const char *lstop);

/*
 * Write the exact decimal text of an INTEGER of any length (a big-endian
 * two's complement byte string) by repeated division of the magnitude by 10.
 * Returns the number of bytes written, or -1 on failure.
 */
ssize_t
INTEGER__print_decimal(const INTEGER_t *st, asn_app_consume_bytes_f *cb,
                       void *app_key) {
    size_t n, nd = 0, i;
    uint8_t *tmp;
    char *digits;
    int negative;

    if(!st || !st->buf || !st->size) return -1;

    n = st->size;
    tmp = (uint8_t *)MALLOC(n);
    digits = (char *)MALLOC(n * 5 / 2 + 3);  /* log10(256) < 2.41 */
    if(!tmp || !digits) {
        FREEMEM(tmp);
        FREEMEM(digits);
        return -1;
    }
    memcpy(tmp, st->buf, n);
    negative = (tmp[0] & 0x80) != 0;
    if(negative) {
        unsigned carry = 1;
        for(i = n; i > 0;) {
            unsigned cur;
            i--;    /* no size_t wrap below 0 on the last test */
            cur = (uint8_t)~tmp[i] + carry;
            tmp[i] = (uint8_t)cur;
            carry = cur >> 8;
        }
    }
    for(;;) {
        unsigned rem = 0;
        int nonzero = 0;
        for(i = 0; i < n; i++) {
            unsigned cur = rem * 256u + tmp[i];
            tmp[i] = (uint8_t)(cur / 10u);
            rem = cur % 10u;
            if(tmp[i]) nonzero = 1;
        }
        digits[nd++] = (char)('0' + rem);
        if(!nonzero) break;
    }
    if(negative) digits[nd++] = '-';
    for(i = 0; i < nd / 2; i++) {  /* Reverse */
        char c = digits[i];
        digits[i] = digits[nd - 1 - i];
        digits[nd - 1 - i] = c;
    }
    i = (cb(digits, nd, app_key) < 0) ? 0 : 1;
    FREEMEM(tmp);
    FREEMEM(digits);
    return i ? (ssize_t)nd : -1;
}

/*
 * INTEGER specific human-readable output.
 */
static ssize_t
INTEGER__dump(const asn_TYPE_descriptor_t *td, const INTEGER_t *st, asn_app_consume_bytes_f *cb, void *app_key, int plainOrXER) {
    const asn_INTEGER_specifics_t *specs =
        (const asn_INTEGER_specifics_t *)td->specifics;
	char scratch[32];
	uint8_t *buf = st->buf;
	uint8_t *buf_end = st->buf + st->size;
	intmax_t value;
	ssize_t wrote = 0;
	char *p;
	int ret;

	if(specs && specs->field_unsigned)
		ret = asn_INTEGER2umax(st, (uintmax_t *)&value);
	else
		ret = asn_INTEGER2imax(st, &value);

	/* Simple case: the integer size is small */
	if(ret == 0) {
		const asn_INTEGER_enum_map_t *el;
		el = (value >= 0 || !specs || !specs->field_unsigned)
			? INTEGER_map_value2enum(specs, value) : 0;
		if(el) {
			if(plainOrXER == 0)
				return asn__format_to_callback(cb, app_key,
					"%" ASN_PRIdMAX " (%s)", value, el->enum_name);
			else
				return asn__format_to_callback(cb, app_key,
					"<%s/>", el->enum_name);
		} else if(plainOrXER && specs && specs->strict_enumeration) {
			ASN_DEBUG("ASN.1 forbids dealing with "
				"unknown value of ENUMERATED type");
			errno = EPERM;
			return -1;
		} else {
            return asn__format_to_callback(cb, app_key,
                                           (specs && specs->field_unsigned)
                                               ? "%" ASN_PRIuMAX
                                               : "%" ASN_PRIdMAX,
                                           value);
        }
	} else if(plainOrXER && specs && specs->strict_enumeration) {
		/*
		 * Here and earlier, we cannot encode the ENUMERATED values
		 * if there is no corresponding identifier.
		 */
		ASN_DEBUG("ASN.1 forbids dealing with "
			"unknown value of ENUMERATED type");
		errno = EPERM;
		return -1;
	}

	/* XER (X.693) wants the decimal value whatever its size. */
	if(plainOrXER && st->size)
		return INTEGER__print_decimal(st, cb, app_key);

	/* Output in the long xx:yy:zz... format (text only) */
	/* TODO: replace with generic algorithm (Knuth TAOCP Vol 2, 4.3.1) */
	for(p = scratch; buf < buf_end; buf++) {
		const char * const h2c = "0123456789ABCDEF";
		if((p - scratch) >= (ssize_t)(sizeof(scratch) - 4)) {
			/* Flush buffer */
			if(cb(scratch, p - scratch, app_key) < 0)
				return -1;
			wrote += p - scratch;
			p = scratch;
		}
		*p++ = h2c[*buf >> 4];
		*p++ = h2c[*buf & 0x0F];
		*p++ = 0x3a;	/* ":" */
	}
	if(p != scratch)
		p--;	/* Remove the last ":" */

	wrote += p - scratch;
	return (cb(scratch, p - scratch, app_key) < 0) ? -1 : wrote;
}

/*
 * INTEGER specific human-readable output.
 */
int
INTEGER_print(const asn_TYPE_descriptor_t *td, const void *sptr, int ilevel,
              asn_app_consume_bytes_f *cb, void *app_key) {
    const INTEGER_t *st = (const INTEGER_t *)sptr;
	ssize_t ret;

	(void)ilevel;

	if(!st || !st->buf)
		ret = cb("<absent>", 8, app_key);
	else
		ret = INTEGER__dump(td, st, cb, app_key, 0);

	return (ret < 0) ? -1 : 0;
}

struct e2v_key {
	const char *start;
	const char *stop;
	const asn_INTEGER_enum_map_t *vemap;
	const unsigned int *evmap;
};
static int
INTEGER__compar_enum2value(const void *kp, const void *am) {
	const struct e2v_key *key = (const struct e2v_key *)kp;
	const asn_INTEGER_enum_map_t *el = (const asn_INTEGER_enum_map_t *)am;
	const char *ptr, *end, *name;

	/* Remap the element (sort by different criterion) */
	el = key->vemap + key->evmap[el - key->vemap];

	/* Compare strings */
	for(ptr = key->start, end = key->stop, name = el->enum_name;
			ptr < end; ptr++, name++) {
		if(*ptr != *name || !*name)
			return *(const unsigned char *)ptr
				- *(const unsigned char *)name;
	}
	return name[0] ? -1 : 0;
}

const asn_INTEGER_enum_map_t *
INTEGER_map_name2enum(const asn_INTEGER_specifics_t *specs, const char *name,
                      const char *name_end) {
    const asn_INTEGER_enum_map_t *el_found;
	int count = specs ? specs->map_count : 0;
	struct e2v_key key;

	if(!count) return NULL;

	key.start = name;
	key.stop = name_end;
	key.vemap = specs->value2enum;
	key.evmap = specs->enum2value;
	el_found = (asn_INTEGER_enum_map_t *)bsearch(&key,
		specs->value2enum, count, sizeof(specs->value2enum[0]),
		INTEGER__compar_enum2value);
	if(el_found) {
		/* Remap enum2value into value2enum */
		el_found = key.vemap + key.evmap[el_found - key.vemap];
	}
	return el_found;
}

static const asn_INTEGER_enum_map_t *
INTEGER_map_enum2value(const asn_INTEGER_specifics_t *specs, const char *lstart,
                       const char *lstop) {
	const char *lp;

	if(!(specs ? specs->map_count : 0)) return NULL;

	/* Guaranteed: assert(lstart < lstop); */
	/* Figure out the tag name */
	for(lstart++, lp = lstart; lp < lstop; lp++) {
		switch(*lp) {
		case 9: case 10: case 11: case 12: case 13: case 32: /* WSP */
		case 0x2f: /* '/' */ case 0x3e: /* '>' */
			break;
		default:
			continue;
		}
		break;
	}
	if(lp == lstop) return NULL;	/* No tag found */

	return INTEGER_map_name2enum(specs, lstart, lp);
}

static int
INTEGER__compar_value2enum(const void *kp, const void *am) {
	asn_int_t a = *(const asn_int_t *)kp;
	const asn_INTEGER_enum_map_t *el = (const asn_INTEGER_enum_map_t *)am;
	asn_int_t b = el->nat_value;
	if(a < b) return -1;
	else if(a == b) return 0;
	else return 1;
}

int
INTEGER_takes_unknown(const asn_INTEGER_specifics_t *specs) {
	return specs && specs->strict_enumeration && specs->extension
		&& !INTEGER_map_value2enum(specs, INT64_MIN);
}

int
INTEGER_is_identifier(const char *name, size_t size) {
	size_t i;
	if(!size || name[0] < 'a' || name[0] > 'z' || name[size - 1] == '-')
		return 0;
	for(i = 1; i < size; i++) {
		char c = name[i];
		if(!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')
		     || (c >= '0' && c <= '9')
		     || (c == '-' && name[i - 1] != '-')))
			return 0;
	}
	return 1;
}

const asn_INTEGER_enum_map_t *
INTEGER_map_value2enum(const asn_INTEGER_specifics_t *specs, asn_int_t value) {
	int count = specs ? specs->map_count : 0;
	const asn_INTEGER_enum_map_t *el;
	if(!count) return 0;
	/*
	 * An extensible ENUMERATED lists the root items sorted by value, then
	 * the additions sorted by value (X.691 14.1 indexes them apart): the
	 * first extension - 1 items are the root. An INTEGER (extension 1) and
	 * a fixed list (extension 0) are sorted as a whole.
	 */
	if(specs->extension > 1 && specs->extension - 1 < count) {
		int root = specs->extension - 1;
		el = (const asn_INTEGER_enum_map_t *)bsearch(&value,
			specs->value2enum, root, sizeof(specs->value2enum[0]),
			INTEGER__compar_value2enum);
		if(el) return el;
		return (const asn_INTEGER_enum_map_t *)bsearch(&value,
			specs->value2enum + root, count - root,
			sizeof(specs->value2enum[0]),
			INTEGER__compar_value2enum);
	}
	return (asn_INTEGER_enum_map_t *)bsearch(&value, specs->value2enum,
		count, sizeof(specs->value2enum[0]),
		INTEGER__compar_value2enum);
}

/*
 * Convert "digits" (already validated, at least one) with an optional
 * negative sign into an INTEGER body of any length (X.680 3.8.48: an INTEGER
 * value is any whole number). Returns 0, or -1 on memory shortage.
 */
int
INTEGER__set_decimal(INTEGER_t *st, const char *digits, size_t ndigits,
                         int negative) {
    size_t cap = ndigits / 2 + 3;  /* 10^n < 2^(3.33 n); + sign byte */
    uint8_t *mag = (uint8_t *)CALLOC(1, cap);
    int ret;
    size_t used = 0;  /* Significant low-order bytes of mag */
    size_t i, j, start;

    if(!mag) return -1;

    for(i = 0; i < ndigits; i++) {
        unsigned carry = (unsigned)(digits[i] - '0');
        for(j = 0; j < used || carry; j++) {
            unsigned cur;
            uint8_t *b = &mag[cap - 1 - j];
            cur = (j < used ? (unsigned)*b * 10u : 0u) + carry;
            *b = (uint8_t)cur;
            carry = cur >> 8;
            if(j >= used) used = j + 1;
        }
    }

    if(negative) {  /* Two's complement over the whole width */
        unsigned carry = 1;
        for(j = cap; j > 0;) {
            unsigned cur;
            j--;    /* no size_t wrap below 0 on the last test */
            cur = (uint8_t)~mag[j] + carry;
            mag[j] = (uint8_t)cur;
            carry = cur >> 8;
        }
    }

    /* Drop redundant sign-extension bytes (X.690 8.3.2). */
    for(start = 0; start + 1 < cap; start++) {
        if(mag[start] == 0x00 && !(mag[start + 1] & 0x80)) continue;
        if(mag[start] == 0xff && (mag[start + 1] & 0x80)) continue;
        break;
    }

    ret = asn__buf_assign(&st->buf, mag + start, cap - start);
    if(ret == 0) st->size = cap - start;
    FREEMEM(mag);
    return ret;
}

static int
INTEGER_st_prealloc(INTEGER_t *st, int min_size) {
	void *p = MALLOC(min_size + 1);
	if(p) {
		void *b = st->buf;
		st->size = 0;
		st->buf = p;
		FREEMEM(b);
		return 0;
	} else {
		return -1;
	}
}

/*
 * X.693 8.6.4: whether the chunk is one empty element which names an
 * enumeration: "<name/>", with white space before "/>" allowed.
 */
static int
INTEGER__is_empty_element(const char *p, const char *end) {
	const char *name = p + 1;
	if(end - p < 4 || p[0] != '<' || end[-1] != '>' || end[-2] != '/')
		return 0;
	end -= 2;
	while(end > name && (end[-1] == ' ' || end[-1] == '\t'
			     || end[-1] == '\r' || end[-1] == '\n'))
		end--;
	return INTEGER_is_identifier(name, (size_t)(end - name));
}

/*
 * Decode the chunk of XML text encoding INTEGER.
 */
static enum xer_pbd_rval
INTEGER__xer_body_decode(const asn_TYPE_descriptor_t *td, void *sptr,
                         const void *chunk_buf, size_t chunk_size) {
    const asn_INTEGER_specifics_t *specs =
        (const asn_INTEGER_specifics_t *)td->specifics;
    INTEGER_t *st = (INTEGER_t *)sptr;
	intmax_t dec_value;
	uintmax_t udec_value = 0;	/* Used instead of dec_value if is_udec */
	int is_udec = 0;
	const char *lp;
	/* an empty element has no buffer: 0 must not be added to NULL */
	const char *lstart = chunk_buf ? (const char *)chunk_buf : "";
	const char *lstop = lstart + chunk_size;
	enum {
		ST_LEADSPACE,
		ST_WAITDIGITS,
		ST_DIGITS,
		ST_DIGITS_TRAILSPACE,
		ST_END_ENUM,
		ST_UNEXPECTED
	} state = ST_LEADSPACE;
	const char *dec_value_start = 0; /* INVARIANT: always !0 in ST_DIGITS */
	const char *dec_value_end = 0;

	if(chunk_size)
		ASN_DEBUG("INTEGER body %ld 0x%2x..0x%2x",
			(long)chunk_size, *lstart, lstop[-1]);

	if(INTEGER_st_prealloc(st, (chunk_size/3) + 1))
		return XPBD_SYSTEM_FAILURE;

	/*
	 * We may have received a tag here. It will be processed inline.
	 * Use strtoul()-like code and serialize the result.
	 */
	for(lp = lstart; lp < lstop; lp++) {
		int lv = *lp;
		switch(lv) {
		case 0x09: case 0x0a: case 0x0d: case 0x20:
			switch(state) {
			case ST_LEADSPACE:
			case ST_DIGITS_TRAILSPACE:
				continue;
			case ST_DIGITS:
				dec_value_end = lp;
				state = ST_DIGITS_TRAILSPACE;
				continue;
			default:
				break;
			}
			break;
		case 0x2d:	/* '-' */
			if(state == ST_LEADSPACE) {
				dec_value = 0;
				dec_value_start = lp;
				state = ST_WAITDIGITS;
				continue;
			}
			break;
		case 0x30: case 0x31: case 0x32: case 0x33: case 0x34:
		case 0x35: case 0x36: case 0x37: case 0x38: case 0x39:
			switch(state) {
			case ST_DIGITS: continue;
			case ST_LEADSPACE:
				dec_value = 0;
				dec_value_start = lp;
				/* FALL THROUGH */
			case ST_WAITDIGITS:
				state = ST_DIGITS;
				continue;
			default:
				break;
			}
			break;
		case 0x3c:	/* '<', start of XML encoded enumeration */
			if(state == ST_LEADSPACE) {
				const asn_INTEGER_enum_map_t *el;
				el = INTEGER_map_enum2value(
					(const asn_INTEGER_specifics_t *)
					td->specifics, lstart, lstop);
				if(el) {
					ASN_DEBUG("Found \"%s\" => %" ASN_PRId_INT,
						el->enum_name, el->nat_value);
					dec_value = el->nat_value;
					state = ST_END_ENUM;
					lp = lstop - 1;
					continue;
				}
				/* X.680 7.2: an enumeration of a newer version */
				if(INTEGER_takes_unknown(
					(const asn_INTEGER_specifics_t *)
					td->specifics)
				&& INTEGER__is_empty_element(lp, lstop)) {
					dec_value = INT64_MIN;
					state = ST_END_ENUM;
					lp = lstop - 1;
					continue;
				}
				ASN_DEBUG("Unknown identifier for INTEGER");
			}
			return XPBD_BROKEN_ENCODING;
		}

		/* Found extra non-numeric stuff */
		ASN_DEBUG("INTEGER :: Found non-numeric 0x%2x at %ld",
			lv, (long)(lp - lstart));
		state = ST_UNEXPECTED;
		break;
	}

	switch(state) {
	case ST_END_ENUM:
		/* Got a complete and valid enumeration encoded as a tag. */
		break;
	case ST_DIGITS:
		dec_value_end = lstop;
		/* FALL THROUGH */
	case ST_DIGITS_TRAILSPACE:
		/* The last symbol encountered was a digit. */
        {
            const char *const text_end = dec_value_end;
            int try_unsigned = (specs && specs->field_unsigned);
            int big = 0;

            /*
             * X.680 19.9 XMLSignedNumber is number | "-" number. A "number"
             * has no leading zero unless it is a single digit (12.8), and
             * "-" is not used with zero (19.13). A "+" or a hexadecimal
             * form is not part of the production (X.693 8.3.6, 10.2.6 a).
             */
            {
                const char *d = dec_value_start;
                if(*d == '-') d++;
                if(d[0] == '0' && (text_end - d > 1 || d != dec_value_start))
                    return XPBD_BROKEN_ENCODING;
            }

            if(!try_unsigned) {
                switch(asn_strtoimax_lim(dec_value_start, &dec_value_end,
                                         &dec_value)) {
                case ASN_STRTOX_OK:
                    if(dec_value >= ASN_INT_MIN && dec_value <= ASN_INT_MAX)
                        break;
                    /* FALL THROUGH */
                case ASN_STRTOX_ERROR_RANGE:
                    /*
                     * We model INTEGER on a signed 64-bit value for XER, to avoid rewriting
                     * all the tests at once. A positive value above the
                     * signed range may still be a valid unsigned one, e.g.
                     * INTEGER (0..18446744073709551615): the constraints
                     * are checked separately.
                     */
                    if(*dec_value_start == '-') {
                        big = 1;
                        break;
                    }
                    dec_value_end = text_end;
                    try_unsigned = 1;
                    break;
                case ASN_STRTOX_ERROR_INVAL:
                case ASN_STRTOX_EXPECT_MORE:
                case ASN_STRTOX_EXTRA_DATA:
                    return XPBD_BROKEN_ENCODING;
                }
            }
            if(try_unsigned && !big) {
                /* Negative values do not parse here. */
                switch(asn_strtoumax_lim(dec_value_start, &dec_value_end,
                                         &udec_value)) {
                case ASN_STRTOX_OK:
                    if(udec_value <= ASN_UINT_MAX) {
                        is_udec = 1;
                        break;
                    }
                    /* FALL THROUGH */
                case ASN_STRTOX_ERROR_RANGE:
                    big = 1;
                    break;
                case ASN_STRTOX_ERROR_INVAL:
                case ASN_STRTOX_EXPECT_MORE:
                case ASN_STRTOX_EXTRA_DATA:
                    return XPBD_BROKEN_ENCODING;
                }
            }
            if(big) {
                /*
                 * X.693 11 (INTEGER): the value is its decimal digits, of
                 * any length (X.680 3.8.48). The text is [sign]digits here.
                 */
                const char *digits = dec_value_start;
                int neg = (*digits == '-');
                if(*digits == '-' || *digits == '+') digits++;
                if(INTEGER__set_decimal(st, digits, (size_t)(text_end - digits),
                                        neg)) {
                    return XPBD_SYSTEM_FAILURE;
                }
                return XPBD_BODY_CONSUMED;
            }
        }
		break;
	case ST_LEADSPACE:
		/* Content not found */
		return XPBD_NOT_BODY_IGNORE;
	case ST_WAITDIGITS:
	case ST_UNEXPECTED:
		ASN_DEBUG("INTEGER: No useful digits (state %d)", state);
		return XPBD_BROKEN_ENCODING;	/* No digits */
	}

	/*
	 * Convert the result of parsing of enumeration or a straight
	 * decimal value into a BER representation.
	 */
	if(is_udec ? asn_umax2INTEGER(st, udec_value)
	           : asn_imax2INTEGER(st, dec_value)) {
                ASN_DEBUG("INTEGER decode %s conversion failed", td->name);
		return XPBD_SYSTEM_FAILURE;
        }

	return XPBD_BODY_CONSUMED;
}

asn_dec_rval_t
INTEGER_decode_xer(const asn_codec_ctx_t *opt_codec_ctx,
                   const asn_TYPE_descriptor_t *td, void **sptr,
                   const char *opt_mname, const void *buf_ptr, size_t size) {
    return xer_decode_primitive(opt_codec_ctx, td,
		sptr, sizeof(INTEGER_t), opt_mname,
		buf_ptr, size, INTEGER__xer_body_decode);
}

asn_enc_rval_t
INTEGER_encode_xer(const asn_TYPE_descriptor_t *td, const void *sptr,
                   int ilevel, enum xer_encoder_flags_e flags,
                   asn_app_consume_bytes_f *cb, void *app_key) {
    const INTEGER_t *st = (const INTEGER_t *)sptr;
	asn_enc_rval_t er = {0,0,0};

	(void)ilevel;
	(void)flags;
	
	if(!st || !st->buf)
		ASN__ENCODE_FAILED;

	er.encoded = INTEGER__dump(td, st, cb, app_key, 1);
	if(er.encoded < 0) ASN__ENCODE_FAILED;

	ASN__ENCODED_OK(er);
}

#ifndef	ASN_DISABLE_PER_SUPPORT

/*
 * Whether a constrained value is handled as an unsigned 64-bit value: either
 * the native type is unsigned, or the compiler flagged the constraint with
 * APC_UNSIGNED_BOUNDS (0 <= lb, ub > ASN_INT_MAX, e.g.
 * INTEGER (0..18446744073709551615)), whose bounds are asn_uint_t values
 * stored in the signed bound fields. Code generated without the flag is not
 * recognized: regenerate it with the matching skeletons.
 */
#define INTEGER__PER_UNSIGNED(specs, ct)              \
    (((specs) && (specs)->field_unsigned)             \
     || ((ct) && ((ct)->flags & APC_UNSIGNED_BOUNDS)))

/*
 * value - lower_bound of a constrained INTEGER, for the PER encoders.
 * Fails if the value is outside [lower_bound, upper_bound].
 * Only unsigned arithmetic is used, so the 64-bit limits are fine.
 */
static int
INTEGER__rebase(const asn_INTEGER_specifics_t *specs,
                const asn_per_constraint_t *ct, asn_int_t value,
                asn_uint_t *rebased) {
    if(INTEGER__PER_UNSIGNED(specs, ct)) {
        if((asn_uint_t)value < (asn_uint_t)ct->lower_bound
           || (asn_uint_t)value > (asn_uint_t)ct->upper_bound)
            return -1;
        *rebased = (asn_uint_t)value - (asn_uint_t)ct->lower_bound;
        return 0;
    }
    return per_long_range_rebase(value, ct->lower_bound, ct->upper_bound,
                                 rebased);
}

/*
 * X.691 11.5.7.1/11.5.7.2 (aligned PER): a constrained whole number whose
 * range is at most 255 is a bit-field that is not octet-aligned; only a
 * range of exactly 256 is an octet-aligned octet. The caller has range_bits
 * == 8, so the range is 129..256 and ub - lb is small, but it is still
 * computed through INTEGER__rebase() so that no signed overflow or unsigned
 * wraparound happens for any bounds.
 */
static int
INTEGER__aper_range_is_256(const asn_INTEGER_specifics_t *specs,
                           const asn_per_constraint_t *ct) {
    asn_uint_t span = 0;
    if(INTEGER__rebase(specs, ct, ct->upper_bound, &span))
        return 0;
    return span == 255;
}

/*
 * The inverse of INTEGER__rebase(), for the PER decoders: store
 * (rebased + lower_bound) into st. Fails if rebased is beyond the range.
 */
static int
INTEGER__unrebase(INTEGER_t *st, const asn_INTEGER_specifics_t *specs,
                  const asn_per_constraint_t *ct, asn_uint_t rebased) {
    if(INTEGER__PER_UNSIGNED(specs, ct)) {
        asn_uint_t lb = (asn_uint_t)ct->lower_bound;
        if((asn_uint_t)ct->upper_bound < lb
           || rebased > (asn_uint_t)ct->upper_bound - lb)
            return -1;
        return asn_umax2INTEGER(st, lb + rebased);
    } else {
        asn_int_t value;
        if(per_long_range_unrebase(rebased, ct->lower_bound, ct->upper_bound,
                                   &value))
            return -1;
        return asn_imax2INTEGER(st, value);
    }
}

/*
 * Arithmetic on INTEGER contents (big-endian two's complement octets of any
 * length), for the bounds and values beyond 64 bits (X.691 11.5, 11.7, 13.2).
 * Signed int arithmetic only, nothing wraps.
 */
static unsigned int
INTEGER__big_byte(const uint8_t *a, size_t al, size_t i) {
    if(i < al) return *(a + (al - 1 - i));
    return (*a & 0x80) ? 0xff : 0;
}

/* Whether the contents (without redundant octets) are those of 255 */
static int
INTEGER__big_is_255(const uint8_t *a, size_t al) {
    static const uint8_t octets[2] = {0x00, 0xff};
    return al == sizeof(octets) && memcmp(a, octets, sizeof(octets)) == 0;
}

/* a +/- b (sub != 0: a - b) in max(al, bl) + 1 octets; 0 on out of memory */
static uint8_t *
INTEGER__big_addsub(const uint8_t *a, size_t al, const uint8_t *b, size_t bl,
                    int sub, size_t *rl) {
    size_t n = (al > bl ? al : bl) + 1;
    size_t i;
    int carry = 0;
    uint8_t *r = (uint8_t *)MALLOC(n);
    uint8_t *o;
    if(!r) return 0;
    for(i = 0, o = r + n; i < n; i++) {
        int x = (int)INTEGER__big_byte(a, al, i);
        int y = (int)INTEGER__big_byte(b, bl, i);
        int d = sub ? x - y - carry : x + y + carry;
        if(sub) {
            carry = d < 0;
            if(d < 0) d += 256;
        } else {
            carry = d > 255;
            if(d > 255) d -= 256;
        }
        *--o = (uint8_t)d;
    }
    *rl = n;
    return r;
}

/* Strip the redundant leading octets of a two's complement number */
static size_t
INTEGER__big_trim(const uint8_t *r, size_t n, const uint8_t **start) {
    size_t skip = 0;
    while(n - skip > 1
          && ((r[skip] == 0x00 && !(r[skip + 1] & 0x80))
              || (r[skip] == 0xff && (r[skip + 1] & 0x80))))
        skip++;
    *start = r + skip;
    return n - skip;
}

/*
 * The lower (which == 0) or upper (1) bound of the constraints as two's
 * complement octets. With APC_BIG_BOUNDS the bounds are 128-bit: the high 64
 * bits in upper_bound and the low 64 bits in lower_bound, of the value member
 * for the lower bound and of the size member for the upper one.
 */
static int
INTEGER__ct_bound(const asn_INTEGER_specifics_t *specs,
                  const asn_per_constraints_t *cts, int which, uint8_t tmp[16],
                  const uint8_t **p, size_t *l) {
    const asn_per_constraint_t *ct = &cts->value;
    if(ct->flags & APC_BIG_BOUNDS) {
        const asn_per_constraint_t *src = which ? &cts->size : ct;
        asn_uint_t hi = (asn_uint_t)src->upper_bound;
        asn_uint_t lo = (asn_uint_t)src->lower_bound;
        int i;
        for(i = 0; i < 8; i++) {
            tmp[i] = (uint8_t)(hi >> (8 * (7 - i)));
            tmp[8 + i] = (uint8_t)(lo >> (8 * (7 - i)));
        }
        *p = tmp;
        *l = 16;
        return 0;
    } else {
        asn_int_t v = which ? ct->upper_bound : ct->lower_bound;
        asn_uint_t mag;
        int neg = 0, i;
        if(INTEGER__PER_UNSIGNED(specs, ct)) {
            mag = (asn_uint_t)v;
        } else if(v < 0) {
            neg = 1;
            mag = (asn_uint_t)-(v + 1);  /* ~v */
        } else {
            mag = (asn_uint_t)v;
        }
        tmp[0] = neg ? 0xff : 0x00;
        for(i = 0; i < 8; i++) {
            uint8_t b = (uint8_t)(mag >> (8 * (7 - i)));
            tmp[1 + i] = neg ? (uint8_t)~b : b;
        }
        *p = tmp;
        *l = 9;
        return 0;
    }
}

/*
 * X.691 12.2.3 on any size: st holds the non-negative offset of a
 * semi-constrained value from the lower bound; replace it with offset + lb.
 */
static int
INTEGER__big_add_lower_bound(INTEGER_t *st, const asn_INTEGER_specifics_t *specs,
                             const asn_per_constraints_t *ct) {
    uint8_t tmp[16], *off, *sum;
    int ret;
    const uint8_t *lb, *t;
    size_t lbl, sl, tl;

    if(INTEGER__ct_bound(specs, ct, 0, tmp, &lb, &lbl)) return -1;
    off = (uint8_t *)MALLOC(st->size + 1);
    if(!off) return -1;
    off[0] = 0;
    memcpy(off + 1, st->buf, st->size);
    sum = INTEGER__big_addsub(off, st->size + 1, lb, lbl, 0, &sl);
    FREEMEM(off);
    if(!sum) return -1;
    tl = INTEGER__big_trim(sum, sl, &t);
    ret = asn__buf_assign(&st->buf, t, tl);
    if(ret == 0) st->size = tl;
    FREEMEM(sum);
    return ret;
}

/* X.691 10.5.7.4: the octets of the length of the offset, in bits */
static int
INTEGER__aper_length_bits(int range_bits) {
    int max_range_bytes = (range_bits >> 3) + (((range_bits % 8) > 0) ? 1 : 0);
    int i;
    for(i = 1;; i++) {
        if((1 << i) >= max_range_bytes) break;
    }
    return i;
}

/*
 * PER encoding of a value of an INTEGER_t whose constraint does not fit
 * 64 bits, or is semi-constrained with an offset that does not (X.691
 * 11.5.6, 11.5.7 and 11.7 on the bytes of the offset, 13.2.2 and 13.2.3).
 * Returns 0 when encoded, 1 when the value is outside an extensible
 * constraint and the extension bit has been written (the caller encodes the
 * value as unconstrained), -1 on failure.
 */
static int
INTEGER__encode_big(const INTEGER_t *st, const asn_INTEGER_specifics_t *specs,
                    const asn_per_constraints_t *cts, asn_per_outp_t *po,
                    int aligned) {
    const asn_per_constraint_t *ct = &cts->value;
    uint8_t lbtmp[16], ubtmp[16];
    const uint8_t *lb, *ub = 0, *o;
    size_t lbl, ubl = 0, dl, ol, ul;
    uint8_t *d, *u = 0;
    int semi = (ct->flags & APC_SEMI_CONSTRAINED) != 0;
    int inext = 0;
    int ret = -1;

    if(INTEGER__ct_bound(specs, cts, 0, lbtmp, &lb, &lbl)) return -1;
    if(!semi && INTEGER__ct_bound(specs, cts, 1, ubtmp, &ub, &ubl)) return -1;

    d = INTEGER__big_addsub(st->buf, st->size, lb, lbl, 1, &dl);
    if(!d) return -1;
    if(d[0] & 0x80) inext = 1;  /* below the lower bound */
    if(!semi && !inext) {
        u = INTEGER__big_addsub(ub, ubl, st->buf, st->size, 1, &ul);
        if(!u) goto done;
        if(u[0] & 0x80) inext = 1;  /* above the upper bound */
    }
    if(ct->flags & APC_EXTENSIBLE) {
        if(per_put_few_bits(po, inext, 1)) goto done;
        if(inext) { ret = 1; goto done; }
    } else if(inext) {
        goto done;
    }
    (void)INTEGER__big_trim(d, dl, &o);
    /* d >= 0: strip the zero octets, keep one */
    ol = dl - (size_t)(o - d);
    while(ol > 1 && *o == 0) { o++; ol--; }

    if(semi) {
        /* X.691 12.2.3: the length and the octets of (value - lb) */
        const uint8_t *buf = o;
        size_t left = ol;
        while(left > 0) {
            ssize_t mayEncode;
            int need_eom = 0;
            if(aligned)
                mayEncode = aper_put_length(po, -1, left);
            else
                mayEncode = uper_put_length(po, left, &need_eom);
            if(mayEncode < 0) goto done;
            if(per_put_many_bits(po, buf, 8 * mayEncode)) goto done;
            buf += mayEncode;
            left -= (size_t)mayEncode;
            /* X.691 11.9.3.8.3: nothing left after a fragment (16K or
             * more): a final length of 0 */
            if(aligned)
                need_eom = !left && mayEncode >= 16384;
            if(need_eom
               && (aligned ? aper_put_length(po, -1, 0)
                           : uper_put_length(po, 0, 0)))
                goto done;
        }
        ret = 0;
        goto done;
    }

    {
        int rbits = ct->range_bits;
        int use_length = 0;      /* aligned, range above 64K */
        int bitfield_bits = rbits;
        int align_first = 0;
        size_t nbytes, i;
        uint8_t *fb = 0;

        if(rbits < 0) goto done;
        if(aligned) {
            if(rbits < 8) {
                /* 11.5.7.1: a bit-field, not aligned */
            } else if(rbits == 8) {
                /* 11.5.7.2: an aligned octet if the range is 256 */
                size_t rl2;
                uint8_t *r = INTEGER__big_addsub(ub, ubl, lb, lbl, 1, &rl2);
                const uint8_t *rr;
                size_t rrl;
                int is256;
                if(!r) goto done;
                rrl = INTEGER__big_trim(r, rl2, &rr);
                is256 = INTEGER__big_is_255(rr, rrl);
                FREEMEM(r);
                if(is256) align_first = 1;
            } else if(rbits <= 16) {
                /* 11.5.7.3: two octets, aligned */
                align_first = 1;
                bitfield_bits = 16;
            } else {
                use_length = 1;
            }
        }
        if(use_length) {
            int lbits = INTEGER__aper_length_bits(rbits);
            if(ol > ((size_t)rbits + 7) / 8) goto done;
            if(per_put_few_bits(po, (uint32_t)(ol - 1), lbits)) goto done;
            if(aper_put_align(po) < 0) goto done;
            for(i = 0; i < ol; i++)
                if(per_put_few_bits(po, o[i], 8)) goto done;
            ret = 0;
            goto done;
        }
        if(align_first && aper_put_align(po) < 0) goto done;
        /* A bit-field of bitfield_bits bits holding the offset (11.5.6) */
        if(bitfield_bits == 0) { ret = 0; goto done; }
        nbytes = ((size_t)bitfield_bits + 7) / 8;
        if(ol > nbytes) goto done;
        fb = (uint8_t *)CALLOC(1, nbytes);
        if(!fb) goto done;
        memcpy(fb + nbytes - ol, o, ol);
        {
            int top = bitfield_bits - (int)(8 * (nbytes - 1));
            if(per_put_few_bits(po, fb[0], top)) { FREEMEM(fb); goto done; }
            if(nbytes > 1
               && per_put_many_bits(po, fb + 1, 8 * (nbytes - 1))) {
                FREEMEM(fb);
                goto done;
            }
        }
        FREEMEM(fb);
        ret = 0;
    }
done:
    FREEMEM(d);
    FREEMEM(u);
    return ret;
}

/*
 * The decoder for INTEGER__encode_big() of a fully constrained value. Returns
 * 0, -1 (starved) or -2 (failure, out of range).
 */
static int
INTEGER__decode_big(INTEGER_t *st, const asn_INTEGER_specifics_t *specs,
                    const asn_per_constraints_t *cts, asn_per_data_t *pd,
                    int aligned) {
    const asn_per_constraint_t *ct = &cts->value;
    uint8_t lbtmp[16], ubtmp[16];
    const uint8_t *lb, *ub, *t;
    size_t lbl, ubl, nbytes, ol = 0, sl, tl, ul;
    uint8_t *off = 0, *sum = 0, *u = 0;
    int rbits = ct->range_bits;
    int ret = -2;
    int use_length = 0, align_first = 0, bitfield_bits = rbits;

    if(rbits < 0) return -2;
    if(INTEGER__ct_bound(specs, cts, 0, lbtmp, &lb, &lbl)) return -2;
    if(INTEGER__ct_bound(specs, cts, 1, ubtmp, &ub, &ubl)) return -2;

    if(aligned) {
        if(rbits < 8) {
        } else if(rbits == 8) {
            size_t rl2;
            uint8_t *r = INTEGER__big_addsub(ub, ubl, lb, lbl, 1, &rl2);
            const uint8_t *rr;
            size_t rrl;
            if(!r) return -2;
            rrl = INTEGER__big_trim(r, rl2, &rr);
            if(INTEGER__big_is_255(rr, rrl)) align_first = 1;
            FREEMEM(r);
        } else if(rbits <= 16) {
            align_first = 1;
            bitfield_bits = 16;
        } else {
            use_length = 1;
        }
    }

    if(use_length) {
        int lbits = INTEGER__aper_length_bits(rbits);
        int len = per_get_few_bits(pd, lbits);
        uint8_t *o;
        size_t i;
        if(len < 0) return -1;
        ol = (size_t)len + 1;
        if(ol > ((size_t)rbits + 7) / 8) return -2;
        if(aper_get_align(pd) < 0) return -1;
        off = (uint8_t *)MALLOC(ol + 1);
        if(!off) return -2;
        o = off;
        *o++ = 0;
        for(i = 0; i < ol; i++) {
            int b = per_get_few_bits(pd, 8);
            if(b < 0) { ret = -1; goto done; }
            *o++ = (uint8_t)b;
        }
    } else {
        int top;
        if(align_first && aper_get_align(pd) < 0) return -1;
        nbytes = ((size_t)bitfield_bits + 7) / 8;
        if(bitfield_bits == 0) nbytes = 0;
        off = (uint8_t *)CALLOC(1, nbytes + 2);
        if(!off) return -2;
        ol = nbytes;
        if(nbytes) {
            int v;
            top = bitfield_bits - (int)(8 * (nbytes - 1));
            v = per_get_few_bits(pd, top);
            if(v < 0) { ret = -1; goto done; }
            off[1] = (uint8_t)v;
            if(nbytes > 1
               && per_get_many_bits(pd, off + 2, 0, 8 * (nbytes - 1)) < 0) {
                ret = -1;
                goto done;
            }
        } else {
            ol = 1;     /* offset 0 */
        }
    }
    /* off[0] == 0, off[1..ol] the offset: value = offset + lb */
    sum = INTEGER__big_addsub(off, ol + 1, lb, lbl, 0, &sl);
    if(!sum) goto done;
    u = INTEGER__big_addsub(ub, ubl, sum, sl, 1, &ul);
    if(!u) goto done;
    if(u[0] & 0x80) goto done;  /* above the upper bound */
    tl = INTEGER__big_trim(sum, sl, &t);
    if(asn__buf_assign(&st->buf, t, tl)) goto done;
    st->size = tl;
    ret = 0;
done:
    FREEMEM(off);
    FREEMEM(sum);
    FREEMEM(u);
    return ret;
}

/*
 * X.691 #12.2.3: st holds the non-negative offset of a semi-constrained
 * value from the lower bound lb; replace it with offset + lb.
 * Unsigned arithmetic only: the sum is formed as a magnitude and a sign.
 */
static int
INTEGER__add_lower_bound(INTEGER_t *st, asn_int_t lb) {
    asn_uint_t offset;

    if(asn_INTEGER2uint64(st, &offset))
        return -1;
    if(lb >= 0) {
        if(offset > ASN_UINT_MAX - (asn_uint_t)lb)
            return -1;  /* Beyond 64 bits */
        return asn_umax2INTEGER(st, offset + (asn_uint_t)lb);
    } else {
        asn_uint_t neg = (asn_uint_t)-(lb + 1) + 1;  /* -lb */
        if(offset >= neg)
            return asn_umax2INTEGER(st, offset - neg);
        return asn_imax2INTEGER(st, -(asn_int_t)(neg - offset - 1) - 1);
    }
}

/* offset + lower bound: in 64 bits if they fit, else on the octets */
static int
INTEGER__add_lb(INTEGER_t *st, const asn_INTEGER_specifics_t *specs,
                const asn_per_constraints_t *ct) {
    if(!(ct->value.flags & APC_BIG_BOUNDS)
       && INTEGER__add_lower_bound(st, ct->value.lower_bound) == 0)
        return 0;
    return INTEGER__big_add_lower_bound(st, specs, ct);
}

/*
 * X.691 #12.2.3 (#11.7): the octets of (st - lb) for a semi-constrained
 * value, as a non-negative-binary-integer in the minimum number of octets.
 * On success *obuf and *olen give them (into st or into tmp), and *below
 * is set (the octets are not valid) if st is under the lower bound.
 * Fails if the offset needs more than 64 bits and st is not simply
 * non-negative with lb == 0. Unsigned arithmetic only, none of it wraps.
 */
static int
INTEGER__sub_lower_bound(const INTEGER_t *st,
                         const asn_INTEGER_specifics_t *specs,
                         const asn_per_constraint_t *ct, uint8_t tmp[8],
                         const uint8_t **obuf, size_t *olen, int *below) {
    asn_uint_t lbmag;
    int lbneg = 0;
    asn_uint_t offset;
    size_t n;

    *below = 0;
    if(INTEGER__PER_UNSIGNED(specs, ct)) {
        lbmag = (asn_uint_t)ct->lower_bound;
    } else if(ct->lower_bound < 0) {
        lbneg = 1;
        lbmag = (asn_uint_t)-(ct->lower_bound + 1) + 1;
    } else {
        lbmag = (asn_uint_t)ct->lower_bound;
    }

    if(st->buf[0] & 0x80) {
        asn_int_t v;
        asn_uint_t vmag;
        /* A negative value beyond 64 bits is under any 64-bit bound */
        if(asn_INTEGER2int64(st, &v) || !lbneg) {
            *below = 1;
            return 0;
        }
        vmag = (asn_uint_t)-(v + 1) + 1;
        if(vmag > lbmag) {
            *below = 1;
            return 0;
        }
        offset = lbmag - vmag;
    } else if(lbmag == 0 && !lbneg) {
        const uint8_t *b = st->buf;
        size_t len = st->size;
        while(len > 1 && b[0] == 0) { b++; len--; }
        *obuf = b;
        *olen = len;
        return 0;
    } else {
        asn_uint_t uv;
        if(asn_INTEGER2uint64(st, &uv))
            return -1;
        if(lbneg) {
            if(uv > ASN_UINT_MAX - lbmag)
                return -1;  /* Beyond 64 bits */
            offset = uv + lbmag;
        } else if(uv < lbmag) {
            *below = 1;
            return 0;
        } else {
            offset = uv - lbmag;
        }
    }

    for(n = 1; n < 8 && (offset >> (8 * n)) != 0; n++)
        ;
    *olen = n;
    *obuf = tmp;
    for(; n > 0; n--) {
        tmp[*olen - n] = (uint8_t)(offset >> (8 * (n - 1)));
    }
    return 0;
}

/*
 * A random value of a constraint with APC_BIG_BOUNDS: the lower bound plus a
 * random offset of the width of the range (not above the upper bound), or
 * of 3 octets without an upper bound. Returns 0, or -1 (out of memory).
 */
static int
INTEGER__random_big(INTEGER_t *st, const asn_INTEGER_specifics_t *specs,
                    const asn_per_constraints_t *cts) {
    uint8_t lbtmp[16], ubtmp[16], *off = 0, *span = 0, *diff = 0, *sum = 0;
    uint8_t *o;
    const uint8_t *lb, *ub, *t;
    size_t lbl, ubl, nbytes, i, sl = 0, dl, tl;
    int semi = (cts->value.flags & APC_SEMI_CONSTRAINED) != 0;
    int ret = -1;

    if(INTEGER__ct_bound(specs, cts, 0, lbtmp, &lb, &lbl)) return -1;
    if(semi) {
        nbytes = 3;
        ub = 0;
        ubl = 0;
    } else {
        if(INTEGER__ct_bound(specs, cts, 1, ubtmp, &ub, &ubl)) return -1;
        nbytes = cts->value.range_bits > 0
                     ? ((size_t)cts->value.range_bits + 7) / 8 : 1;
    }
    off = (uint8_t *)CALLOC(1, nbytes + 1);
    if(!off) return -1;
    for(i = 0, o = off + 1; i < nbytes; i++)
        *o++ = (uint8_t)asn_random_between(0, 255);
    if(!semi) {
        int bits = cts->value.range_bits;
        if(bits <= 0) {
            memset(off, 0, nbytes + 1);
        } else {
            int top = bits - (int)(8 * (nbytes - 1));
            o = off + 1;
            *o &= (uint8_t)(0xff >> (8 - top));
        }
        span = INTEGER__big_addsub(ub, ubl, lb, lbl, 1, &sl);
        if(!span) goto done;
        diff = INTEGER__big_addsub(span, sl, off, nbytes + 1, 1, &dl);
        if(!diff) goto done;
        if(diff[0] & 0x80) memset(off, 0, nbytes + 1);  /* beyond ub */
    }
    sum = INTEGER__big_addsub(off, nbytes + 1, lb, lbl, 0, &sl);
    if(!sum) goto done;
    tl = INTEGER__big_trim(sum, sl, &t);
    if(asn__buf_assign(&st->buf, t, tl)) goto done;
    st->size = tl;
    ret = 0;
done:
    FREEMEM(off);
    FREEMEM(span);
    FREEMEM(diff);
    FREEMEM(sum);
    return ret;
}

asn_dec_rval_t
INTEGER_decode_uper(const asn_codec_ctx_t *opt_codec_ctx,
                    const asn_TYPE_descriptor_t *td,
                    const asn_per_constraints_t *constraints, void **sptr,
                    asn_per_data_t *pd) {
    const asn_INTEGER_specifics_t *specs =
        (const asn_INTEGER_specifics_t *)td->specifics;
    asn_dec_rval_t rval = { RC_OK, 0 };
	INTEGER_t *st = (INTEGER_t *)*sptr;
	const asn_per_constraint_t *ct;
	int repeat;
	size_t prefix;

	(void)opt_codec_ctx;

	if(!st) {
		st = (INTEGER_t *)asn__struct_new(sptr, sizeof(*st));
		if(!st) ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
	}

	if(!constraints) constraints = td->encoding_constraints.per_constraints;
	ct = constraints ? &constraints->value : 0;

	if(ct && ct->flags & APC_EXTENSIBLE) {
		int inext = per_get_few_bits(pd, 1);
		if(inext < 0) ASN__PER_STARVED(opt_codec_ctx, td, pd);
		if(inext) ct = 0;
		else if(!(ct->flags & (APC_CONSTRAINED | APC_SEMI_CONSTRAINED)))
			ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_INT_RANGE, td, pd);
	}

	FREEMEM(st->buf);
	st->buf = 0;
	st->size = 0;
	if(ct && (ct->flags & APC_BIG_BOUNDS) && (ct->flags & APC_CONSTRAINED)) {
		/* A range beyond 64 bits, or bounds that do not fit them */
		int r = INTEGER__decode_big(st, specs, constraints, pd, 0);
		if(r == -1) ASN__PER_STARVED(opt_codec_ctx, td, pd);
		if(r) ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_INT_RANGE, td, pd);
		return rval;
	}
	if(ct) {
		if(ct->flags & APC_SEMI_CONSTRAINED) {
			st->buf = (uint8_t *)CALLOC(1, 2);
			if(!st->buf) ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
			st->size = 1;
		} else if(ct->flags & APC_CONSTRAINED && ct->range_bits >= 0) {
			size_t size = (ct->range_bits + 7) >> 3;
			st->buf = (uint8_t *)MALLOC(1 + size + 1);
			if(!st->buf) ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
			st->size = size;
		}
	}

	/* X.691-2008/11, #13.2.2, constrained whole number */
	if(ct && ct->flags != APC_UNCONSTRAINED) {
		/* #11.5.6 */
		ASN_DEBUG("Integer with range %d bits", ct->range_bits);
		if(ct->range_bits >= 0) {
			asn_uint_t uvalue = 0;
			if((size_t)ct->range_bits > 8 * sizeof(asn_uint_t))
				ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_UNSUPPORTED, td, pd);

			if(uper_get_constrained_whole_number(pd,
				&uvalue, ct->range_bits))
				ASN__PER_STARVED(opt_codec_ctx, td, pd);
			ASN_DEBUG("Got value %" ASN_PRIu_INT " + low %" ASN_PRId_INT,
				uvalue, ct->lower_bound);
			if(INTEGER__unrebase(st, specs, ct, uvalue))
				ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_INT_RANGE, td, pd);
			return rval;
		}
	} else {
		ASN_DEBUG("Decoding unconstrained integer %s", td->name);
	}

	/* X.691, #12.2.3, #12.2.4 */
	prefix = st->size;	/* octets there before the number's own */
	do {
		ssize_t len = 0;
		void *p = NULL;
		int ret = 0;

		/* Get the PER length */
		len = uper_get_length(pd, -1, 0, &repeat);
		if(len == ASN__PER_BAD_NUMBER)
			ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_LENGTH, td, pd);
		if(len < 0) ASN__PER_STARVED(opt_codec_ctx, td, pd);

		p = REALLOC(st->buf, st->size + len + 1);
		if(!p) ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
		st->buf = (uint8_t *)p;

		ret = per_get_many_bits(pd, &st->buf[st->size], 0, 8 * len);
		if(ret < 0) ASN__PER_STARVED(opt_codec_ctx, td, pd);
		st->size += len;
	} while(repeat);
	/* X.691 11.3, 11.4: a number is encoded in one or more octets */
	if(st->size == prefix)
		ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_LENGTH, td, pd);
	st->buf[st->size] = 0;	/* JIC */

	/* #12.2.3 */
	if(ct && (ct->lower_bound || (ct->flags & APC_BIG_BOUNDS))) {
		if(INTEGER__add_lb(st, specs, constraints))
			ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_INT_RANGE, td, pd);
	}

	return rval;
}

asn_enc_rval_t
INTEGER_encode_uper(const asn_TYPE_descriptor_t *td,
                    const asn_per_constraints_t *constraints, const void *sptr,
                    asn_per_outp_t *po) {
	const asn_INTEGER_specifics_t *specs =
        	(const asn_INTEGER_specifics_t *)td->specifics;
	asn_enc_rval_t er = {0,0,0};
	const INTEGER_t *st = (const INTEGER_t *)sptr;
	const uint8_t *buf;
	const uint8_t *end;
	const asn_per_constraint_t *ct;
	asn_int_t value = 0;
	uint8_t semi_tmp[8];
	const uint8_t *semi_buf = 0;
	size_t semi_len = 0;
	int big_below = 0;

	if(!st || st->size == 0 || !st->buf) ASN__ENCODE_FAILED;

	if(!constraints) constraints = td->encoding_constraints.per_constraints;
	ct = constraints ? &constraints->value : 0;

	er.encoded = 0;

	if(ct && ((ct->flags & APC_BIG_BOUNDS)
	          || ((ct->flags & APC_SEMI_CONSTRAINED)
	              && INTEGER__sub_lower_bound(st, specs, ct, semi_tmp,
	                                          &semi_buf, &semi_len,
	                                          &big_below)))) {
		/* Bounds or an offset beyond 64 bits */
		int r = INTEGER__encode_big(st, specs, constraints, po, 0);
		if(r < 0) ASN__ENCODE_FAILED;
		if(r == 0) ASN__ENCODED_OK(er);
		ct = 0;		/* outside an extensible constraint */
	}

	if(ct) {
		int inext = 0;
		if(ct->flags & APC_SEMI_CONSTRAINED) {
			/* X.691 #12.2.3 */
			if(INTEGER__sub_lower_bound(st, specs, ct, semi_tmp,
			                            &semi_buf, &semi_len, &inext))
				ASN__ENCODE_FAILED;
		} else if(INTEGER__PER_UNSIGNED(specs, ct)) {
			asn_uint_t uval = 0;
			if(st->buf[0] & 0x80) {
				/* Negative; asn_INTEGER2uint64() would reject it */
				uval = 0;
				inext = 1;
			} else if(ct->range_bits >= 0
			          && asn_INTEGER2uint64(st, &uval)) {
				/* Beyond 64 bits: outside the root (X.691 13.1) */
				if(!(ct->flags & APC_EXTENSIBLE))
					ASN__ENCODE_FAILED;
				uval = 0;
				inext = 1;
			}
			/* Check proper range */
			if(ct->range_bits >= 0 && !inext) {
				if(uval < (asn_uint_t)ct->lower_bound
				|| uval > (asn_uint_t)ct->upper_bound)
					inext = 1;
			}
			ASN_DEBUG("Value %" ASN_PRIu_INT " (%02x/%" ASN_PRI_SIZE ") lb %" ASN_PRIu_INT " ub %" ASN_PRIu_INT " %s",
				uval, st->buf[0], st->size,
				ct->lower_bound, ct->upper_bound,
				inext ? "ext" : "fix");
			value = (asn_int_t)uval;
		} else {
			/*
			 * The number is read only to rebase it into a range of
			 * at most 64 bits: with none (an unconstrained INTEGER
			 * whose PER constraints exist for a table constraint,
			 * which is not PER-visible, X.691 10.3.4) the octets
			 * are written as they are, of any length.
			 */
			if(ct->range_bits >= 0 && asn_INTEGER2int64(st, &value)) {
				/* Beyond 64 bits: outside the root (X.691 13.1) */
				if(!(ct->flags & APC_EXTENSIBLE))
					ASN__ENCODE_FAILED;
				inext = 1;
			}
			/* Check proper range */
			if(ct->range_bits >= 0 && !inext) {
				if(value < ct->lower_bound
				|| value > ct->upper_bound)
					inext = 1;
			} else if(!(ct->flags & (APC_CONSTRAINED | APC_SEMI_CONSTRAINED))
				  && (ct->flags & APC_EXTENSIBLE)) {
				inext = 1;
			}
			ASN_DEBUG("Value %" ASN_PRId_INT " (%02x/%" ASN_PRI_SIZE ") lb %" ASN_PRId_INT " ub %" ASN_PRId_INT " %s",
				value, st->buf[0], st->size,
				ct->lower_bound, ct->upper_bound,
				inext ? "ext" : "fix");
		}
		if(ct->flags & APC_EXTENSIBLE) {
			if(per_put_few_bits(po, inext, 1))
				ASN__ENCODE_FAILED;
			if(inext) ct = 0;
		} else if(inext) {
			ASN__ENCODE_FAILED;
		}
	}


	/* X.691-11/2008, #13.2.2, test if constrained whole number */
	if(ct && ct->range_bits >= 0) {
		asn_uint_t v;
		/* #11.5.6 -> #11.3 */
		if(INTEGER__rebase(specs, ct, value, &v)) {
			ASN_DEBUG("Value %" ASN_PRId_INT " to-be-encoded is outside the bounds [%" ASN_PRId_INT ", %" ASN_PRId_INT "]!",
				value, ct->lower_bound, ct->upper_bound);
			ASN__ENCODE_FAILED;
		}
		ASN_DEBUG("Encoding integer %" ASN_PRId_INT " (%" ASN_PRIu_INT ") with range %d bits",
			value, v, ct->range_bits);
        if(uper_put_constrained_whole_number_u(po, v, ct->range_bits))
		ASN__ENCODE_FAILED;
	ASN__ENCODED_OK(er);
	}

	if(ct && (ct->flags & APC_SEMI_CONSTRAINED)) {
		/* (value - lb) in the minimum number of octets */
		buf = semi_buf;
		end = semi_buf + semi_len;
	} else {
		buf = st->buf;
		end = st->buf + st->size;
		/* X.691 11.8.3, 11.4.6: the minimum number of octets */
		while(INTEGER__redundant_octet(buf, (size_t)(end - buf)))
			buf++;
	}
	for(; buf < end;) {
        int need_eom = 0;
        ssize_t mayEncode = uper_put_length(po, end - buf, &need_eom);
        if(mayEncode < 0)
			ASN__ENCODE_FAILED;
		if(per_put_many_bits(po, buf, 8 * mayEncode))
			ASN__ENCODE_FAILED;
		buf += mayEncode;
        if(need_eom && uper_put_length(po, 0, 0)) ASN__ENCODE_FAILED;
    }

	ASN__ENCODED_OK(er);
}

asn_dec_rval_t
INTEGER_decode_aper(const asn_codec_ctx_t *opt_codec_ctx,
                    const asn_TYPE_descriptor_t *td,
                    const asn_per_constraints_t *constraints, void **sptr, asn_per_data_t *pd) {
	const asn_INTEGER_specifics_t *specs = (const asn_INTEGER_specifics_t *)td->specifics;
	asn_dec_rval_t rval = { RC_OK, 0 };
	INTEGER_t *st = (INTEGER_t *)*sptr;
	const asn_per_constraint_t *ct;
	int repeat;
	size_t prefix;

	(void)opt_codec_ctx;

	if(!st) {
		st = (INTEGER_t *)asn__struct_new(sptr, sizeof(*st));
		if(!st) ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
	}

	if(!constraints) constraints = td->encoding_constraints.per_constraints;
	ct = constraints ? &constraints->value : 0;

	if(ct && ct->flags & APC_EXTENSIBLE) {
		int inext = per_get_few_bits(pd, 1);
		if(inext < 0) ASN__PER_STARVED(opt_codec_ctx, td, pd);
		if(inext) ct = 0;
		else if(!(ct->flags & (APC_CONSTRAINED | APC_SEMI_CONSTRAINED)))
			ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_INT_RANGE, td, pd);
	}

	FREEMEM(st->buf);
	st->buf = 0;
	st->size = 0;
	if(ct && (ct->flags & APC_BIG_BOUNDS) && (ct->flags & APC_CONSTRAINED)) {
		/* A range beyond 64 bits, or bounds that do not fit them */
		int r = INTEGER__decode_big(st, specs, constraints, pd, 1);
		if(r == -1) ASN__PER_STARVED(opt_codec_ctx, td, pd);
		if(r) ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_INT_RANGE, td, pd);
		return rval;
	}
	if(ct) {
		if(ct->flags & APC_SEMI_CONSTRAINED) {
			st->buf = (uint8_t *)CALLOC(1, 2);
			if(!st->buf) ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
			st->size = 1;
		} else if(ct->flags & APC_CONSTRAINED && ct->range_bits >= 0) {
			size_t size = (ct->range_bits + 7) >> 3;
			st->buf = (uint8_t *)MALLOC(1 + size + 1);
			if(!st->buf) ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
			st->size = size;
		}
	}

	/* X.691, #12.2.2 */
	if(ct && ct->flags != APC_UNCONSTRAINED) {
		/* #10.5.6 */
		ASN_DEBUG("Integer with range %d bits", ct->range_bits);
		if(ct->range_bits >= 0) {
			asn_uint_t uvalue = 0;

			if (ct->range_bits > 16) {
				int max_range_bytes = (ct->range_bits >> 3) +
				                      (((ct->range_bits % 8) > 0) ? 1 : 0);
				int length = 0, i;

				for (i = 1; ; i++) {
					int upper = 1 << i;
					if (upper >= max_range_bytes)
						break;
				}
				ASN_DEBUG("Can encode %d (%d bytes) in %d bits", ct->range_bits,
				          max_range_bytes, i);

				if ((length = per_get_few_bits(pd, i)) < 0)
					ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_TRUNCATED, td, pd);

				/* X.691 #12.2.6 length determinant + lb (1) */
				length += 1;
				ASN_DEBUG("Got length %d", length);
				if (aper_get_align(pd) != 0)
					ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_TRUNCATED, td, pd);
				while (length--) {
					int buf = per_get_few_bits(pd, 8);
					if (buf < 0)
						ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_TRUNCATED, td, pd);
					uvalue |= ((asn_uint_t)buf) << (8 * length);
				}
			} else {
				int bits = ct->range_bits;
				int32_t few;
				if ((bits > 8
				     || (bits == 8 && INTEGER__aper_range_is_256(specs, ct)))
				    && aper_get_align(pd) < 0)
					ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_TRUNCATED, td, pd);
				if (bits > 8)
					bits = 16;
				few = per_get_few_bits(pd, bits);
				if(few < 0) ASN__PER_STARVED(opt_codec_ctx, td, pd);
				uvalue = (asn_uint_t)few;
			}
			ASN_DEBUG("Got value %" ASN_PRIu_INT " + low %" ASN_PRId_INT,
			          uvalue, ct->lower_bound);
			if(INTEGER__unrebase(st, specs, ct, uvalue))
				ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_INT_RANGE, td, pd);
			return rval;
		} else if(!(ct->flags & APC_SEMI_CONSTRAINED)) {
			ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_UNSUPPORTED, td, pd);
		}
		/* Semi-constrained (X.691 #12.2.3): length and octets below */
	} else {
		ASN_DEBUG("Decoding unconstrained integer %s", td->name);
	}

	/* X.691, #12.2.3, #12.2.4 */
	prefix = st->size;	/* octets there before the number's own */
	do {
		ssize_t len;
		void *p;
		int ret;

		/* Get the PER length */
		len = aper_get_length(pd, -1, -1, &repeat);
		if(len == ASN__PER_BAD_NUMBER)
			ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_LENGTH, td, pd);
		if(len < 0) ASN__PER_STARVED(opt_codec_ctx, td, pd);

		p = REALLOC(st->buf, st->size + len + 1);
		if(!p) ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
		st->buf = (uint8_t *)p;

		ret = per_get_many_bits(pd, &st->buf[st->size], 0, 8 * len);
		if(ret < 0) ASN__PER_STARVED(opt_codec_ctx, td, pd);
		st->size += len;
	} while(repeat);
	/* X.691 11.3, 11.4: a number is encoded in one or more octets */
	if(st->size == prefix)
		ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_LENGTH, td, pd);
	st->buf[st->size] = 0;	/* JIC */

	/* #12.2.3 */
	if(ct && (ct->lower_bound || (ct->flags & APC_BIG_BOUNDS))) {
		if(INTEGER__add_lb(st, specs, constraints))
			ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_INT_RANGE, td, pd);
	}

	return rval;
}

asn_enc_rval_t
INTEGER_encode_aper(const asn_TYPE_descriptor_t *td,
                    const asn_per_constraints_t *constraints,
                    const void *sptr, asn_per_outp_t *po) {
	const asn_INTEGER_specifics_t *specs = (const asn_INTEGER_specifics_t *)td->specifics;
	asn_enc_rval_t er = {0,0,0};
	const INTEGER_t *st = (const INTEGER_t *)sptr;
	const uint8_t *buf;
	const uint8_t *end;
	const asn_per_constraint_t *ct;
	asn_int_t value = 0;
	uint8_t semi_tmp[8];
	const uint8_t *semi_buf = 0;
	size_t semi_len = 0;
	int big_below = 0;

	if(!st || st->size == 0 || !st->buf) ASN__ENCODE_FAILED;

	if(!constraints) constraints = td->encoding_constraints.per_constraints;
	ct = constraints ? &constraints->value : 0;

	er.encoded = 0;

	if(ct && ((ct->flags & APC_BIG_BOUNDS)
	          || ((ct->flags & APC_SEMI_CONSTRAINED)
	              && INTEGER__sub_lower_bound(st, specs, ct, semi_tmp,
	                                          &semi_buf, &semi_len,
	                                          &big_below)))) {
		/* Bounds or an offset beyond 64 bits */
		int r = INTEGER__encode_big(st, specs, constraints, po, 1);
		if(r < 0) ASN__ENCODE_FAILED;
		if(r == 0) ASN__ENCODED_OK(er);
		ct = 0;		/* outside an extensible constraint */
	}

	if(ct) {
		int inext = 0;
		if(ct->flags & APC_SEMI_CONSTRAINED) {
			/* X.691 #12.2.3 */
			if(INTEGER__sub_lower_bound(st, specs, ct, semi_tmp,
			                            &semi_buf, &semi_len, &inext))
				ASN__ENCODE_FAILED;
		} else if(INTEGER__PER_UNSIGNED(specs, ct)) {
			asn_uint_t uval = 0;
			if(st->buf[0] & 0x80) {
				/* Negative; asn_INTEGER2uint64() would reject it */
				uval = 0;
				inext = 1;
			} else if(ct->range_bits >= 0
			          && asn_INTEGER2uint64(st, &uval)) {
				/* Beyond 64 bits: outside the root (X.691 13.1) */
				if(!(ct->flags & APC_EXTENSIBLE))
					ASN__ENCODE_FAILED;
				uval = 0;
				inext = 1;
			}
			/* Check proper range */
			if(ct->range_bits >= 0 && !inext) {
				if(uval < (asn_uint_t)ct->lower_bound
				        || uval > (asn_uint_t)ct->upper_bound)
					inext = 1;
			}
			ASN_DEBUG("Value %" ASN_PRIu_INT " (%02x/%lu) lb %" ASN_PRId_INT " ub %" ASN_PRId_INT " %s",
			          uval, st->buf[0], (unsigned long)st->size,
			          ct->lower_bound, ct->upper_bound,
			          inext ? "ext" : "fix");
			value = (asn_int_t)uval;
		} else {
			/* as in INTEGER_encode_uper(): no number without a range */
			if(ct->range_bits >= 0 && asn_INTEGER2int64(st, &value)) {
				/* Beyond 64 bits: outside the root (X.691 13.1) */
				if(!(ct->flags & APC_EXTENSIBLE))
					ASN__ENCODE_FAILED;
				inext = 1;
			}
			/* Check proper range */
			if(ct->range_bits >= 0 && !inext) {
				if(value < ct->lower_bound
				        || value > ct->upper_bound)
					inext = 1;
			} else if(!(ct->flags & (APC_CONSTRAINED | APC_SEMI_CONSTRAINED))
				  && (ct->flags & APC_EXTENSIBLE)) {
				inext = 1;
			}
			ASN_DEBUG("Value %" ASN_PRIu_INT " (%02x/%lu) lb %" ASN_PRId_INT " ub %" ASN_PRId_INT " %s",
			          value, st->buf[0], (unsigned long)st->size,
			          ct->lower_bound, ct->upper_bound,
			          inext ? "ext" : "fix");
		}
		if(ct->flags & APC_EXTENSIBLE) {
			if(per_put_few_bits(po, inext, 1))
				ASN__ENCODE_FAILED;
			if(inext) ct = 0;
		} else if(inext) {
			ASN__ENCODE_FAILED;
		}
	}

	/* X.691, #12.2.2 */
	if(ct && ct->range_bits >= 0) {
		asn_uint_t v;

		/* #10.5.6 */
		if(INTEGER__rebase(specs, ct, value, &v)) {
			ASN_DEBUG("Value %" ASN_PRId_INT " to-be-encoded is outside the bounds [%" ASN_PRId_INT ", %" ASN_PRId_INT "]!",
			          value, ct->lower_bound, ct->upper_bound);
			ASN__ENCODE_FAILED;
		}
		ASN_DEBUG("Encoding integer %" ASN_PRId_INT " (%" ASN_PRIu_INT ") with range %d bits",
		          value, v, ct->range_bits);

		/* #12 <= 8 -> alignment ? */
		if (ct->range_bits < 8
		    || (ct->range_bits == 8
		        && !INTEGER__aper_range_is_256(specs, ct))) {
			/* X.691 11.5.7.1: range <= 255, a bit-field, not aligned */
			if(per_put_few_bits(po, (uint32_t)v, ct->range_bits))
				ASN__ENCODE_FAILED;
		} else if (ct->range_bits == 8) {
			/* X.691 11.5.7.2: range 256, one aligned octet */
			if(aper_put_align(po) < 0)
				ASN__ENCODE_FAILED;
			if(per_put_few_bits(po, (uint32_t)v, ct->range_bits))
				ASN__ENCODE_FAILED;
		} else if (ct->range_bits <= 16) {
			/* Consume the bytes to align on octet */
			if(aper_put_align(po) < 0)
				ASN__ENCODE_FAILED;
			if(per_put_few_bits(po, (uint32_t)v, 16))
				ASN__ENCODE_FAILED;
		} else {
			/* #10.5.7.4: the length in the minimum number of bits */
			int i, nbytes;
			int max_range_bytes = (ct->range_bits >> 3) +
			                      (((ct->range_bits % 8) > 0) ? 1 : 0);

			for (i = 1; ; i++) {
				int upper = 1 << i;
				if (upper >= max_range_bytes)
					break;
			}

			/* The minimum number of octets of v, 1..8 */
			for (nbytes = 1; nbytes < 8 && (v >> (8 * nbytes)) != 0; nbytes++)
				;

			/* Putting length in the minimum number of bits ex: 5 = 3bits */
			if (per_put_few_bits(po, nbytes - 1, i))
				ASN__ENCODE_FAILED;

			/* Consume the bits to align on octet */
			if (aper_put_align(po) < 0)
				ASN__ENCODE_FAILED;
			/* Put the value */
			while (nbytes--) {
				if(per_put_few_bits(po, (v >> (8 * nbytes)) & 0xff, 8))
					ASN__ENCODE_FAILED;
			}
		}
		ASN__ENCODED_OK(er);
	}

	if(ct && (ct->flags & APC_SEMI_CONSTRAINED)) {
		/* (value - lb) in the minimum number of octets */
		buf = semi_buf;
		end = semi_buf + semi_len;
	} else {
		buf = st->buf;
		end = st->buf + st->size;
		/* X.691 11.8.3, 11.4.6: the minimum number of octets */
		while(INTEGER__redundant_octet(buf, (size_t)(end - buf)))
			buf++;
	}
	for(; buf < end;) {
		ssize_t mayEncode = aper_put_length(po, -1, end - buf);
		if(mayEncode < 0)
			ASN__ENCODE_FAILED;
		if(per_put_many_bits(po, buf, 8 * mayEncode))
			ASN__ENCODE_FAILED;
		buf += mayEncode;
		/* X.691 11.9.3.8.3: nothing left after a fragment (16K or
		 * more): a final length of 0 */
		if(buf == end && mayEncode >= 16384
		   && aper_put_length(po, -1, 0) < 0)
			ASN__ENCODE_FAILED;
	}

	ASN__ENCODED_OK(er);
}

#endif	/* ASN_DISABLE_PER_SUPPORT */

static intmax_t
asn__integer_convert(const uint8_t *b, const uint8_t *end) {
    uintmax_t value;

    /* Perform the sign initialization */
    /* Actually value = -(*b >> 7); gains nothing, yet unreadable! */
    if((*b >> 7)) {
        value = (uintmax_t)(-1);
    } else {
        value = 0;
    }

    /* Conversion engine */
    for(; b < end; b++) {
        value = (value << 8) | *b;
    }

    return value;
}

int
asn_INTEGER2imax(const INTEGER_t *iptr, intmax_t *lptr) {
	const uint8_t *b;
	size_t size;

	/* Sanity checking */
	if(!iptr || !iptr->buf || !lptr) {
		errno = EINVAL;
		return -1;
	}

	/* Cache the begin/end of the buffer */
	b = iptr->buf;	/* Start of the INTEGER buffer */
	size = iptr->size;

	if(size > sizeof(intmax_t)) {
		/*
		 * Slightly more advanced processing,
		 * able to process INTEGERs with >sizeof(intmax_t) bytes
		 * when the actual value is small, e.g. for intmax_t == int32_t
		 * (0x0000000000abcdef INTEGER would yield a fine 0x00abcdef int32_t)
		 */
		/* Skip out the insignificant leading bytes */
		for(; size > 1; b++, size--) {
			switch(*b) {
				case 0x00: if((b[1] & 0x80) == 0) continue; break;
				case 0xff: if((b[1] & 0x80) != 0) continue; break;
			}
			break;
		}

		if(size > sizeof(intmax_t)) {
			/* Still cannot fit the sizeof(intmax_t) */
			errno = ERANGE;
			return -1;
		}
	}

	/* Shortcut processing of a corner case */
	if(size == 0) {
		*lptr = 0;
		return 0;
	}

	*lptr = asn__integer_convert(b, b + size);
	return 0;
}

/* FIXME: negative INTEGER values are silently interpreted as large unsigned ones. */
int
asn_INTEGER2umax(const INTEGER_t *iptr, uintmax_t *lptr) {
	uint8_t *b, *end;
	uintmax_t value;
	size_t size;

	if(!iptr || !iptr->buf || !lptr) {
		errno = EINVAL;
		return -1;
	}

	b = iptr->buf;
	size = iptr->size;
	end = b + size;

	/* If all extra leading bytes are zeroes, ignore them */
	for(; size > sizeof(value); b++, size--) {
		if(*b) {
			/* Value won't fit into uintmax_t */
			errno = ERANGE;
			return -1;
		}
	}

	/* Conversion engine */
	for(value = 0; b < end; b++)
		value = (value << 8) | *b;

	*lptr = value;
	return 0;
}

int
asn_umax2INTEGER(INTEGER_t *st, uintmax_t value) {
    uint8_t buf[1 + sizeof(value)];
    uint8_t *end = buf + sizeof(buf);
    uint8_t *b;
    int shr;

    if(value <= ((~(uintmax_t)0) >> 1)) {
        return asn_imax2INTEGER(st, value);
    }

    buf[0] = 0; /* INTEGERs are signed. 0-byte indicates positive. */
    for(b = buf + 1, shr = (sizeof(value) - 1) * 8; b < end; shr -= 8, b++)
        *b = (uint8_t)(value >> shr);

    if(asn__buf_assign(&st->buf, buf, sizeof(buf))) return -1;
    st->size = sizeof(buf);

	return 0;
}

int
asn_imax2INTEGER(INTEGER_t *st, intmax_t value) {
	uint8_t octets[sizeof(value)];
	uint8_t *p = octets + sizeof(octets);
	uintmax_t left = (uintmax_t)value;
	size_t size = 0;
	int last;	/* The octet written last */

	if(!st) {
		errno = EINVAL;
		return -1;
	}

	/*
	 * The octets from the last to the first, until the rest is the sign
	 * only. If the contents octet consists of more than one octet, then bits
	 * of the first octet and bit 8 of the second octet:
	 * a) shall not all be ones; and
	 * b) shall not all be zero.
	 */
	do {
		last = (int)(left & 0xff);
		*--p = (uint8_t)last;
		left >>= 8;
		size++;
		if(value < 0) left |= ~(~(uintmax_t)0 >> 8);
	} while(left != (value < 0 ? ~(uintmax_t)0 : 0)
	        || ((last & 0x80) != 0) != (value < 0));

	if(asn__buf_assign(&st->buf, p, size)) return -1;
	st->size = size;

	return 0;
}

int
asn_INTEGER2long(const INTEGER_t *iptr, long *l) {
    intmax_t v;
    if(asn_INTEGER2imax(iptr, &v) == 0) {
        if(v < LONG_MIN || v > LONG_MAX) {
            errno = ERANGE;
            return -1;
        }
        *l = v;
        return 0;
    } else {
        return -1;
    }
}

int
asn_INTEGER2int64(const INTEGER_t *iptr, int64_t *l) {
    intmax_t v;
    if(asn_INTEGER2imax(iptr, &v) == 0) {
        if(!l) {
            errno = EINVAL;
            return -1;
        }
#if INTMAX_MAX > INT64_MAX
        if(v < INT64_MIN || v > INT64_MAX) {
            errno = ERANGE;
            return -1;
        }
#endif
        *l = (int64_t)v;
        return 0;
    } else {
        return -1;
    }
}

int
asn_INTEGER2uint64(const INTEGER_t *iptr, uint64_t *l) {
    uintmax_t v;
    if(!iptr || !iptr->buf || !l) {
        errno = EINVAL;
        return -1;
    }
    /* Unlike asn_INTEGER2umax(), a negative INTEGER is out of range. */
    if(iptr->size > 0 && (iptr->buf[0] & 0x80)) {
        errno = ERANGE;
        return -1;
    }
    if(asn_INTEGER2umax(iptr, &v) == 0) {
#if UINTMAX_MAX > UINT64_MAX
        if(v > UINT64_MAX) {
            errno = ERANGE;
            return -1;
        }
#endif
        *l = (uint64_t)v;
        return 0;
    } else {
        return -1;
    }
}

int
asn_INTEGER2ulong(const INTEGER_t *iptr, unsigned long *l) {
    uintmax_t v;
    if(asn_INTEGER2umax(iptr, &v) == 0) {
        if(v > ULONG_MAX) {
            errno = ERANGE;
            return -1;
        }
        *l = v;
        return 0;
    } else {
        return -1;
    }
}

int
asn_long2INTEGER(INTEGER_t *st, long value) {
    return asn_imax2INTEGER(st, value);
}

int
asn_ulong2INTEGER(INTEGER_t *st, unsigned long value) {
    return asn_umax2INTEGER(st, value);
}


int
asn_uint642INTEGER(INTEGER_t *st, uint64_t value) {
	uint8_t buf[1 + sizeof(value)];
	uint8_t *end = buf + sizeof(buf);
	uint8_t *b;
	int shr;

	if(value <= INT64_MAX)
		return asn_int642INTEGER(st, value);

	buf[0] = 0;
	for(b = buf + 1, shr = (sizeof(value)-1)*8; b < end; shr -= 8, b++)
		*b = (uint8_t)(value >> shr);

	if(asn__buf_assign(&st->buf, buf, sizeof(buf))) return -1;
	st->size = sizeof(buf);

	return 0;
}

int
asn_int642INTEGER(INTEGER_t *st, int64_t value) {
	return asn_imax2INTEGER(st, value);
}

/*
 * Parse the number in the given string until the given *end position,
 * returning the position after the last parsed character back using the
 * same (*end) pointer.
 * WARNING: This behavior is different from the standard strtol/strtoimax(3).
 */
enum asn_strtox_result_e
asn_strtoimax_lim(const char *str, const char **end, intmax_t *intp) {
	int sign = 1;
	intmax_t value;

#define ASN1_INTMAX_MAX ((~(uintmax_t)0) >> 1)
    const intmax_t upper_boundary = ASN1_INTMAX_MAX / 10;
	intmax_t last_digit_max = ASN1_INTMAX_MAX % 10;
#undef  ASN1_INTMAX_MAX

	if(str >= *end) return ASN_STRTOX_ERROR_INVAL;

	switch(*str) {
	case '-':
		last_digit_max++;
		sign = -1;
		/* FALL THROUGH */
	case '+':
		str++;
		if(str >= *end) {
			*end = str;
			return ASN_STRTOX_EXPECT_MORE;
		}
	}

	for(value = 0; str < (*end); str++) {
		switch(*str) {
		case 0x30: case 0x31: case 0x32: case 0x33: case 0x34:
		case 0x35: case 0x36: case 0x37: case 0x38: case 0x39: {
			int d = *str - '0';
			if(value < upper_boundary) {
				value = value * 10 + d;
			} else if(value == upper_boundary) {
				if(d <= last_digit_max) {
					if(sign > 0) {
						value = value * 10 + d;
					} else {
						sign = 1;
						value = -value * 10 - d;
					}
				} else {
					*end = str;
					return ASN_STRTOX_ERROR_RANGE;
				}
			} else {
				*end = str;
				return ASN_STRTOX_ERROR_RANGE;
			}
		    }
		    continue;
		default:
		    *end = str;
		    *intp = sign * value;
		    return ASN_STRTOX_EXTRA_DATA;
		}
	}

	*end = str;
	*intp = sign * value;
	return ASN_STRTOX_OK;
}

/*
 * Parse the number in the given string until the given *end position,
 * returning the position after the last parsed character back using the
 * same (*end) pointer.
 * WARNING: This behavior is different from the standard strtoul/strtoumax(3).
 */
enum asn_strtox_result_e
asn_strtoumax_lim(const char *str, const char **end, uintmax_t *uintp) {
	uintmax_t value;

#define ASN1_UINTMAX_MAX ((~(uintmax_t)0))
    const uintmax_t upper_boundary = ASN1_UINTMAX_MAX / 10;
    uintmax_t last_digit_max = ASN1_UINTMAX_MAX % 10;
#undef ASN1_UINTMAX_MAX

    if(str >= *end) return ASN_STRTOX_ERROR_INVAL;

	switch(*str) {
	case '-':
        return ASN_STRTOX_ERROR_INVAL;
	case '+':
		str++;
		if(str >= *end) {
			*end = str;
			return ASN_STRTOX_EXPECT_MORE;
		}
	}

	for(value = 0; str < (*end); str++) {
		switch(*str) {
		case 0x30: case 0x31: case 0x32: case 0x33: case 0x34:
		case 0x35: case 0x36: case 0x37: case 0x38: case 0x39: {
			unsigned int d = *str - '0';
			if(value < upper_boundary) {
				value = value * 10 + d;
			} else if(value == upper_boundary) {
				if(d <= last_digit_max) {
                    value = value * 10 + d;
                } else {
					*end = str;
					return ASN_STRTOX_ERROR_RANGE;
				}
			} else {
				*end = str;
				return ASN_STRTOX_ERROR_RANGE;
			}
		    }
		    continue;
		default:
		    *end = str;
		    *uintp = value;
		    return ASN_STRTOX_EXTRA_DATA;
		}
	}

	*end = str;
	*uintp = value;
	return ASN_STRTOX_OK;
}

enum asn_strtox_result_e
asn_strtol_lim(const char *str, const char **end, long *lp) {
    intmax_t value;
    switch(asn_strtoimax_lim(str, end, &value)) {
    case ASN_STRTOX_ERROR_RANGE:
        return ASN_STRTOX_ERROR_RANGE;
    case ASN_STRTOX_ERROR_INVAL:
        return ASN_STRTOX_ERROR_INVAL;
    case ASN_STRTOX_EXPECT_MORE:
        return ASN_STRTOX_EXPECT_MORE;
    case ASN_STRTOX_OK:
        if(value >= LONG_MIN && value <= LONG_MAX) {
            *lp = value;
            return ASN_STRTOX_OK;
        } else {
            return ASN_STRTOX_ERROR_RANGE;
        }
    case ASN_STRTOX_EXTRA_DATA:
        if(value >= LONG_MIN && value <= LONG_MAX) {
            *lp = value;
            return ASN_STRTOX_EXTRA_DATA;
        } else {
            return ASN_STRTOX_ERROR_RANGE;
        }
    }

    assert(!"Unreachable");
    return ASN_STRTOX_ERROR_INVAL;
}

enum asn_strtox_result_e
asn_strtoul_lim(const char *str, const char **end, unsigned long *ulp) {
    uintmax_t value;
    switch(asn_strtoumax_lim(str, end, &value)) {
    case ASN_STRTOX_ERROR_RANGE:
        return ASN_STRTOX_ERROR_RANGE;
    case ASN_STRTOX_ERROR_INVAL:
        return ASN_STRTOX_ERROR_INVAL;
    case ASN_STRTOX_EXPECT_MORE:
        return ASN_STRTOX_EXPECT_MORE;
    case ASN_STRTOX_OK:
        if(value <= ULONG_MAX) {
            *ulp = value;
            return ASN_STRTOX_OK;
        } else {
            return ASN_STRTOX_ERROR_RANGE;
        }
    case ASN_STRTOX_EXTRA_DATA:
        if(value <= ULONG_MAX) {
            *ulp = value;
            return ASN_STRTOX_EXTRA_DATA;
        } else {
            return ASN_STRTOX_ERROR_RANGE;
        }
    }

    assert(!"Unreachable");
    return ASN_STRTOX_ERROR_INVAL;
}

int
asn_INTEGER_cmp_bound(const INTEGER_t *i, const uint8_t *bound,
                      size_t bound_size) {
    const uint8_t *ibuf = i ? i->buf : 0;
    size_t isize = ibuf ? i->size : 0;
    uint8_t isign = (isize && (ibuf[0] & 0x80)) ? 0xff : 0x00;
    uint8_t bsign = (bound_size && (bound[0] & 0x80)) ? 0xff : 0x00;
    size_t len = isize > bound_size ? isize : bound_size;
    size_t ioff = len - isize;
    size_t boff = len - bound_size;
    size_t n;

    if(isign != bsign)
        return isign ? -1 : 1;

    /* The same sign: sign-extend both to the same length, compare unsigned */
    for(n = 0; n < len; n++) {
        uint8_t a = (n < ioff) ? isign : ibuf[n - ioff];
        uint8_t b = (n < boff) ? bsign : bound[n - boff];
        if(a != b)
            return (a < b) ? -1 : 1;
    }
    return 0;
}

int
INTEGER_compare(const asn_TYPE_descriptor_t *td, const void *aptr,
                     const void *bptr) {
    const INTEGER_t *a = aptr;
    const INTEGER_t *b = bptr;

    (void)td;

    if(a && b) {
        /*
         * Compare the values, not the octets: a PER or OER decode may leave
         * redundant leading octets (a fixed-width field), where a literal in
         * a generated table is minimal; the sign decides on differing signs.
         */
        return asn_INTEGER_cmp_bound(a, b->buf, b->buf ? b->size : 0);
    } else if(!a && !b) {
        return 0;
    } else if(!a) {
        return -1;
    } else {
        return 1;
    }

}

/* The i-th value next to a power of 2 or 10, of either sign */
static intmax_t
INTEGER__random_corner(unsigned i) {
    unsigned k = i / 6;
    intmax_t v = 1;

    if(k < 63) {
        v = (intmax_t)1 << k;
    } else {
        for(k -= 62; k; k--) v *= 10;
    }
    v += (intmax_t)(i % 3) - 1;
    return (i % 6 < 3) ? v : -v;
}
#define	INTEGER__CORNERS	(6 * (63 + 18))
#define	INTEGER__DRAWS	256

/*
 * A drawn value which the constraint refuses: draw others until one passes,
 * first at random and of any magnitude, then next to the bounds and to powers
 * of 2 and 10. The check alone knows the permitted ranges (X.680 50, 51), as
 * they are not all visible to PER (X.691 10.3): a narrow range far from these
 * may not be found. (value) is left in (st) then.
 */
void
INTEGER__random_permitted(const asn_TYPE_descriptor_t *td,
                          const asn_encoding_constraints_t *constraints,
                          void *st, int (*put)(void *st, intmax_t v),
                          intmax_t value, int nonnegative) {
    asn_constr_check_f *member =
        constraints ? constraints->general_constraints : 0;
    asn_constr_check_f *own = td->encoding_constraints.general_constraints;
    const asn_per_constraints_t *ct;
    intmax_t lb = 0, ub = 0;
    int bounded;
    unsigned i, first;

    /* A value from an object set is drawn from its rows, not here */
    if((constraints && constraints->ioc_key)
       || td->encoding_constraints.ioc_key)
        return;
    if((!member || !member(td, st, 0, 0)) && (!own || !own(td, st, 0, 0)))
        return;

    if(!constraints) constraints = &td->encoding_constraints;
    ct = constraints->per_constraints;
    bounded = ct && (ct->value.flags & APC_CONSTRAINED)
              && !(ct->value.flags & (APC_UNSIGNED_BOUNDS | APC_BIG_BOUNDS));
    if(bounded) {
        lb = ct->value.lower_bound;
        ub = ct->value.upper_bound;
    }

    first = (unsigned)asn_random_between(0, INTEGER__CORNERS - 1);
    for(i = 0; i < INTEGER__DRAWS + INTEGER__CORNERS; i++) {
        intmax_t v;
        if(i < INTEGER__DRAWS) {
            v = (intmax_t)1 << asn_random_between(0, 62);
            v = asn_random_between(nonnegative ? 0 : -v, v);
            if(bounded && (i & 1)) v = asn_random_between(lb, ub);
        } else {
            unsigned c = (first + i) % INTEGER__CORNERS;
            v = INTEGER__random_corner(c);
            /* Every other one next to a bound */
            if(bounded && (c & 1)) {
                /* Not past the other bound, which may be at the end of
                 * intmax_t: compare with the width */
                intmax_t off = c / 6;
                if((uintmax_t)off > (uintmax_t)ub - (uintmax_t)lb) off = 0;
                v = (c & 2) ? lb + off : ub - off;
            }
        }
        if(nonnegative && v < 0) continue;
        if(put(st, v)) break;
        if((!member || !member(td, st, 0, 0)) && (!own || !own(td, st, 0, 0)))
            return;
    }
    (void)put(st, value);
}

static int
INTEGER__put(void *st, intmax_t value) {
    return asn_imax2INTEGER((INTEGER_t *)st, value);
}

asn_random_fill_result_t
INTEGER_random_fill(const asn_TYPE_descriptor_t *td, void **sptr,
                    const asn_encoding_constraints_t *constraints,
                    size_t max_length) {
    const asn_INTEGER_specifics_t *specs =
        (const asn_INTEGER_specifics_t *)td->specifics;
    asn_random_fill_result_t result_ok = {ARFILL_OK, 1};
    asn_random_fill_result_t result_failed = {ARFILL_FAILED, 0};
    asn_random_fill_result_t result_skipped = {ARFILL_SKIPPED, 0};
    INTEGER_t *st = *sptr;
    const asn_INTEGER_enum_map_t *emap;
    size_t emap_len;
    intmax_t value;
    int find_inside_map;

    if(max_length == 0) return result_skipped;

    if(st == NULL) {
        st = (INTEGER_t *)CALLOC(1, sizeof(*st));
        if(st == NULL) {
            return result_failed;
        }
    }

    if(specs) {
        emap = specs->value2enum;
        emap_len = specs->map_count;
        if(specs->strict_enumeration) {
            find_inside_map = emap_len > 0;
        } else {
            find_inside_map = emap_len ? asn_random_between(0, 1) : 0;
        }
    } else {
        emap = 0;
        emap_len = 0;
        find_inside_map = 0;
    }

    if(find_inside_map) {
        assert(emap_len > 0);
        value = emap[asn_random_between(0, emap_len - 1)].nat_value;
    } else {
        const asn_per_constraints_t *ct;

        static const asn_int_t variants[] = {
            -65536, -65535, -65534, -32769, -32768, -32767, -16385, -16384,
            -16383, -257,   -256,   -255,   -254,   -129,   -128,   -127,
            -126,   -1,     0,      1,      126,    127,    128,    129,
            254,    255,    256,    257,    16383,  16384,  16385,  32767,
            32768,  32769,  65534,  65535,  65536,  65537};
        if(specs && specs->field_unsigned) {
            assert(variants[18] == 0);
            /* 0 and the positive ones */
            value = *(variants
                      + asn_random_between(
                          18, sizeof(variants) / sizeof(*variants) - 1));
        } else {
            value = ASN__RANDOM_OF(variants);
        }

        if(!constraints) constraints = &td->encoding_constraints;
        ct = constraints ? constraints->per_constraints : 0;
#ifndef ASN_DISABLE_PER_SUPPORT
        if(ct && ((ct->value.flags & APC_BIG_BOUNDS)
                  || ((ct->value.flags & APC_SEMI_CONSTRAINED)
                      && value < ct->value.lower_bound))) {
            /* Bounds beyond 64 bits, or a value under the lower bound:
             * lb + a random offset */
            if(INTEGER__random_big(st, specs, ct)) {
                if(st == *sptr) {
                    ASN_STRUCT_RESET(*td, st);
                } else {
                    ASN_STRUCT_FREE(*td, st);
                }
                return result_failed;
            }
            *sptr = st;
            result_ok.length = st->size;
            return result_ok;
        }
#endif
        if(ct && (ct->value.flags & APC_UNSIGNED_BOUNDS)) {
            /* Unsigned range lb..ub, ub > INT64_MAX: draw it as unsigned. */
            asn_uint_t lb = (asn_uint_t)ct->value.lower_bound;
            asn_uint_t ub = (asn_uint_t)ct->value.upper_bound;
            asn_uint_t uvalue = (asn_uint_t)value;
            if(value < 0 || uvalue < lb || uvalue > ub) {
                uvalue = asn_random_between_unsigned(lb, ub);
            }
            if(asn_umax2INTEGER(st, uvalue)) {
                if(st == *sptr) {
                    ASN_STRUCT_RESET(*td, st);
                } else {
                    ASN_STRUCT_FREE(*td, st);
                }
                return result_failed;
            }
            *sptr = st;
            result_ok.length = st->size;
            return result_ok;
        }
        if(ct && (ct->value.flags & APC_CONSTRAINED)) {
            asn_int_t lb = ct->value.lower_bound;
            asn_int_t ub = ct->value.upper_bound;
            if(value < lb || value > ub) {
                value = asn_random_between(lb, ub);
            }
        }
    }

    if(asn_imax2INTEGER(st, value)) {
        if(st == *sptr) {
            ASN_STRUCT_RESET(*td, st);
        } else {
            ASN_STRUCT_FREE(*td, st);
        }
        return result_failed;
    }

    if(!find_inside_map) {
        INTEGER__random_permitted(td, constraints, st, INTEGER__put, value,
                                  specs && specs->field_unsigned);
    }

    /* A named value which the constraint refuses (EXCEPT, X.680 50): one of
     * those which it permits, each equally likely */
    if(find_inside_map) {
        asn_constr_check_f *check =
            (constraints && constraints->general_constraints)
                ? constraints->general_constraints
                : td->encoding_constraints.general_constraints;
        if(check && check(td, st, 0, 0)) {
            size_t i, n = 0, k = 0;
            for(i = 0; i < emap_len; i++) {
                if(asn_imax2INTEGER(st, emap[i].nat_value)) break;
                if(!check(td, st, 0, 0)) n++;
            }
            if(n) k = (size_t)asn_random_between(1, n);
            for(i = 0; k && i < emap_len; i++) {
                if(asn_imax2INTEGER(st, emap[i].nat_value)) break;
                if(!check(td, st, 0, 0)) k--;
            }
        }
    }

    *sptr = st;
    result_ok.length = st->size;
    return result_ok;
}
