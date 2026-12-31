/*
 * Copyright (c) 2005-2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_system.h>
#include <asn_internal.h>
#include <per_support.h>

int
asn__per_zero_bits_take(asn_per_data_t *pd, size_t n) {
    const size_t size_max = ~(size_t)0;
    asn_per_zero_bits_t *zb = pd->zero_bits;
    size_t position;
    size_t limit;

    if(!zb) return 0;

    /* The furthest position: an open type set aside is decoded after what
     * follows it, and that has been counted already */
    position = pd->moved_before + pd->moved;
    if(position > zb->bits) zb->bits = position;

    if(zb->bits > (size_max - ASN__PER_ZERO_BITS_BASE)
                      / (ASN__PER_ZERO_BITS_PER_BIT + 1)) {
        limit = size_max;
    } else {
        limit = ASN__PER_ZERO_BITS_BASE + ASN__PER_ZERO_BITS_PER_BIT * zb->bits;
    }

    /* The count never exceeds the limit, which never decreases */
    if(n > limit - zb->count) return -1;
    zb->count += n;

    return 0;
}

/*
 * X.691-201508 #10.9 General rules for encoding a length determinant.
 * Get the optionally constrained length "n" from the stream.
 */
ssize_t
uper_get_length(asn_per_data_t *pd, int ebits, size_t lower_bound,
                int *repeat) {
    ssize_t value;

    *repeat = 0;

    /* #11.9.4.1 Encoding if constrained (according to effective bits) */
    if(ebits >= 0 && ebits <= 16) {
        value = per_get_few_bits(pd, ebits);
        if(value >= 0) value += lower_bound;
        return value;
    }

	value = per_get_few_bits(pd, 8);
    if((value & 0x80) == 0) { /* #11.9.3.6 */
        return (value & 0x7F);
    } else if((value & 0x40) == 0) { /* #11.9.3.7 */
        /* bit 8 ... set to 1 and bit 7 ... set to zero */
        value = ((value & 0x3f) << 8) | per_get_few_bits(pd, 8);
        return value; /* potential -1 from per_get_few_bits passes through. */
    } else if(value < 0) {
        ASN_DEBUG("END of stream reached for PER");
        return -1;
    }
    value &= 0x3f; /* this is "m" from X.691, #11.9.3.8 */
    if(value < 1 || value > 4) {
        return ASN__PER_BAD_NUMBER; /* Prohibited by #11.9.3.8 */
    }
    *repeat = 1;
    return (16384 * value);
}

/*
 * Get the normally small length "n".
 * This procedure used to decode length of extensions bit-maps
 * for SET and SEQUENCE types.
 * The SET and SEQUENCE decoders call per_get_extension_map() now; this and
 * aper_get_nslength() stay for other users. Neither takes 16K or more.
 */
ssize_t
uper_get_nslength(asn_per_data_t *pd) {
	ssize_t length;

	ASN_DEBUG("Getting normally small length");

	if(per_get_few_bits(pd, 1) == 0) {
		length = per_get_few_bits(pd, 6) + 1;
		if(length <= 0) return -1;
		ASN_DEBUG("l=%d", (int)length);
		return length;
	} else {
		int repeat;
		length = uper_get_length(pd, -1, 0, &repeat);
		if(length > 0 && !repeat) return length;
		if(length == -1) return -1;
		/* 0, or we do not support >16K extensions */
		return ASN__PER_BAD_NUMBER;
	}
}

/*
 * Get the normally small non-negative whole number.
 * X.691, #10.6
 */
ssize_t
uper_get_nsnnwn(asn_per_data_t *pd) {
	ssize_t value;

	value = per_get_few_bits(pd, 7);
	if(value < 0) return -1;
	if(value & 64) {
		/* '1' + 8-bit octet count (#11.6, #11.9.3.6) */
		ssize_t extra;
		value &= 63;
		value <<= 2;
		extra = per_get_few_bits(pd, 2);
		if(extra < 0) return -1;
		value |= extra;
		/* Same octet-count range as uper_put_nsnnwn(): 1..3 */
		if(value < 1 || value > 3)
			return ASN__PER_BAD_NUMBER;
		return per_get_few_bits(pd, 8 * value);
	}

	return value;
}

/*
 * X.691-11/2008, #11.6
 * Encoding of a normally small non-negative whole number
 */
int
uper_put_nsnnwn(asn_per_outp_t *po, int n) {
	int bytes;

	if(n <= 63) {
		if(n < 0) return -1;
		return per_put_few_bits(po, n, 7);
	}
	if(n < 256)
		bytes = 1;
	else if(n < 65536)
		bytes = 2;
	else if(n < 256 * 65536)
		bytes = 3;
	else
		return -1;	/* This is not a "normally small" value */
	/* '1' flag, then octet count (#11.9.3.6), then the octets */
	if(per_put_few_bits(po, 1, 1))
		return -1;
	if(per_put_few_bits(po, bytes, 8))
		return -1;

	return per_put_few_bits(po, n, 8 * bytes);
}


/* X.691-2008/11, #11.5.6 -> #11.3 */
int uper_get_constrained_whole_number(asn_per_data_t *pd, asn_uint_t *out_value, int nbits) {
	asn_uint_t lhalf;    /* Lower half of the number*/
	asn_int_t half;

	if(nbits <= 31) {
		half = per_get_few_bits(pd, nbits);
		if(half < 0) return -1;
		*out_value = half;
		return 0;
	}

	if((size_t)nbits > 8 * sizeof(*out_value))
		return -1;  /* RANGE */

	half = per_get_few_bits(pd, 31);
	if(half < 0) return -1;

	if(uper_get_constrained_whole_number(pd, &lhalf, nbits - 31))
		return -1;

	*out_value = ((asn_uint_t)half << (nbits - 31)) | lhalf;
	return 0;
}


/* X.691-2008/11, #11.5.6 -> #11.3 */
int
uper_put_constrained_whole_number_u(asn_per_outp_t *po, asn_uint_t v,
                                    int nbits) {
    if(nbits <= 31) {
        return per_put_few_bits(po, v, nbits);
    } else {
        /* Put higher portion first, followed by lower 31-bit */
        if(uper_put_constrained_whole_number_u(po, v >> 31, nbits - 31))
            return -1;
        return per_put_few_bits(po, v, 31);
    }
}

/*
 * X.691 (08/2015) #11.9 "General rules for encoding a length determinant"
 * Put the length "n" (or part of it) into the stream.
 */
ssize_t
uper_put_length(asn_per_outp_t *po, size_t length, int *need_eom) {
    int dummy = 0;
    if(!need_eom) need_eom = &dummy;

    if(length <= 127) {	/* #11.9.3.6 */
        *need_eom = 0;
        return per_put_few_bits(po, length, 8)
            ? -1 : (ssize_t)length;
    } else if(length < 16384) { /* #10.9.3.7 */
        *need_eom = 0;
        return per_put_few_bits(po, length|0x8000, 16)
            ? -1 : (ssize_t)length;
    }

    *need_eom = 0 == (length & 16383);
    length >>= 14;
    if(length > 4) {
        *need_eom = 0;
        length = 4;
    }

    return per_put_few_bits(po, 0xC0 | length, 8)
            ? -1 : (ssize_t)(length << 14);

}


/*
 * Put the normally small length "n" into the stream.
 * This procedure used to encode length of extensions bit-maps
 * for SET and SEQUENCE types.
 */
int
uper_put_nslength(asn_per_outp_t *po, size_t length) {
    if(length <= 64) {
        /* #11.9.3.4 */
        if(length == 0) return -1;
        return per_put_few_bits(po, length - 1, 7) ? -1 : 0;
    } else if(length >= 16384) {
        /* The length goes with the bits: per_put_extension_bit() */
        return per_put_few_bits(po, 1, 1) ? -1 : 0;
    } else {
        int need_eom = 0;
        /* #11.9.3.4: '1' then the length determinant */
        if(per_put_few_bits(po, 1, 1)) return -1;
        if(uper_put_length(po, length, &need_eom) != (ssize_t)length
           || need_eom) {
            return -1;
        }
    }

    return 0;
}

static int
per__long_range(asn_int_t lb, asn_int_t ub, asn_uint_t *range_r) {
    asn_uint_t bounds_range;
    if((ub < 0) == (lb < 0)) {
        bounds_range = ub - lb;
    } else if(lb < 0) {
        assert(ub >= 0);
        bounds_range = 1 + ((asn_uint_t)ub + (asn_uint_t)-(lb + 1));
    } else {
        assert(!"Unreachable");
        return -1;
    }
    *range_r = bounds_range;
    return 0;
}

int
per_long_range_rebase(asn_int_t v, asn_int_t lb, asn_int_t ub, asn_uint_t *output) {
    asn_uint_t range;

    assert(lb <= ub);

    if(v < lb || v > ub || per__long_range(lb, ub, &range) < 0) {
        /* Range error. */
        return -1;
    }

    /*
     * Fundamentally what we're doing is returning (v-lb).
     * However, this triggers undefined behavior when the word width
     * of signed (v) is the same as the size of unsigned (*output).
     * In practice, it triggers the UndefinedSanitizer. Therefore we shall
     * compute the ranges accurately to avoid C's undefined behavior.
     */
    if((v < 0) == (lb < 0)) {
        *output = v-lb;
        return 0;
    } else if(v < 0) {
        asn_uint_t rebased = 1 + (asn_uint_t)-(v+1) + (asn_uint_t)lb;
        assert(rebased <= range);   /* By construction */
        *output = rebased;
        return 0;
    } else if(lb < 0) {
        asn_uint_t rebased = 1 + (asn_uint_t)-(lb+1) + (asn_uint_t)v;
        assert(rebased <= range);   /* By construction */
        *output = rebased;
        return 0;
    } else {
        assert(!"Unreachable");
        return -1;
    }
}

int
per_long_range_unrebase(asn_uint_t inp, asn_int_t lb, asn_int_t ub, asn_int_t *outp) {
    asn_uint_t range;

    if(per__long_range(lb, ub, &range) != 0) {
        return -1;
    }

    if(inp > range) {
        /*
         * We can encode something in the given number of bits that technically
         * exceeds the range. This is an avenue for security errors,
         * so we don't allow that.
         */
        return -1;
    }

    if(inp <= ASN_INT_MAX) {
        *outp = (asn_int_t)inp + lb;
    } else {
        *outp = (lb + ASN_INT_MAX + 1) + (asn_int_t)((inp - ASN_INT_MAX) - 1);
    }

    return 0;
}

int32_t
aper_get_align(asn_per_data_t *pd) {

	if(pd->nboff & 0x7) {
		ASN_DEBUG("Aligning %ld bits", 8 - ((unsigned long)pd->nboff & 0x7));
		return per_get_few_bits(pd, 8 - (pd->nboff & 0x7));
	}
	return 0;
}

ssize_t
aper_get_length(asn_per_data_t *pd, int range, int ebits, int *repeat) {
	ssize_t value;

	*repeat = 0;

	// First check effective_bits parameter.
	if (ebits >= 0) {
	  if (range <= 65536 && range >= 0)
	    return aper_get_nsnnwn(pd, range);
	}
	
	if (aper_get_align(pd) < 0)
		return -1;

	if(ebits >= 0) return per_get_few_bits(pd, ebits);

	value = per_get_few_bits(pd, 8);
	if(value < 0) return -1;
	if((value & 128) == 0)  /* #10.9.3.6 */
		return (value & 0x7F);
	if((value & 64) == 0) { /* #10.9.3.7 */
		value = ((value & 63) << 8) | per_get_few_bits(pd, 8);
		if(value < 0) return -1;
		return value;
	}
	value &= 63;	/* this is "m" from X.691, #10.9.3.8 */
	if(value < 1 || value > 4)
		return ASN__PER_BAD_NUMBER;
	*repeat = 1;
	return (16384 * value);
}

ssize_t
aper_get_nslength(asn_per_data_t *pd) {
	ssize_t length;

	ASN_DEBUG("Getting normally small length");

	if(per_get_few_bits(pd, 1) == 0) {
		length = per_get_few_bits(pd, 6) + 1;
		if(length <= 0) return -1;
		ASN_DEBUG("l=%ld", (long)length);
		return length;
	} else {
		int repeat;
		length = aper_get_length(pd, -1, -1, &repeat);
		if(length > 0 && !repeat) return length;
		if(length == -1) return -1;
		/* 0, or we do not support >16K extensions */
		return ASN__PER_BAD_NUMBER;
	}
}

ssize_t
aper_get_nsnnwn(asn_per_data_t *pd, int range) {
	ssize_t value;
	int bytes = 0;

	ASN_DEBUG("getting nsnnwn with range %d", range);

	/* X.691 11.5.4: a range of one value takes no bits */
	if(range == 1) return 0;

	if(range <= 255) {
		int i;

		if (range < 0) return -1;
		/* 1 -> 8 bits */
		for (i = 1; i <= 8; i++) {
			int upper = 1 << i;
			if (upper >= range)
				break;
		}
		value = per_get_few_bits(pd, i);
		return value;
	} else if (range == 256){
		/* 1 byte */
		bytes = 1;
	} else if (range <= 65536) {
		/* 2 bytes */
		bytes = 2;
	} else {
		return -1;
	}
	if (aper_get_align(pd) < 0)
		return -1;
	value = per_get_few_bits(pd, 8 * bytes);
	return value;
}

int aper_put_align(asn_per_outp_t *po) {

	if(!po->aligned_at) {
		po->aligned_at = 1 + (po->flushed_bytes << 3)
		                 + ((size_t)(po->buffer - po->tmpspace) << 3)
		                 + po->nboff;
	}

	if(po->nboff & 0x7) {
		ASN_DEBUG("Aligning %ld bits", 8 - ((unsigned long)po->nboff & 0x7));
		if(per_put_few_bits(po, 0x00, (8 - (po->nboff & 0x7))))
			return -1;
	}
	return 0;
}

ssize_t
aper_put_length(asn_per_outp_t *po, int range, size_t length) {

	ASN_DEBUG("APER put length %zu with range %d", length, range);

	/* 10.9 X.691 Note 2 */
	if (range <= 65536 && range >= 0)
		return aper_put_nsnnwn(po, range, length);

	if (aper_put_align(po) < 0)
		return -1;

	if(length <= 127)	   /* #10.9.3.6 */{
		return per_put_few_bits(po, length, 8)
		? -1 : (ssize_t)length;
	}
	else if(length < 16384) /* #10.9.3.7 */
		return per_put_few_bits(po, length|0x8000, 16)
		? -1 : (ssize_t)length;

	length >>= 14;
	if(length > 4) length = 4;

	return per_put_few_bits(po, 0xC0 | length, 8)
	? -1 : (ssize_t)(length << 14);
}


int
aper_put_nslength(asn_per_outp_t *po, size_t length) {

	if(length <= 64) {
		/* #10.9.3.4 */
		if(length == 0) return -1;
		return per_put_few_bits(po, length-1, 7) ? -1 : 0;
	} else if(length >= 16384) {
		/* The length goes with the bits: per_put_extension_bit() */
		return per_put_few_bits(po, 1, 1) ? -1 : 0;
	} else {
		/* #11.9.3.4: '1' then the (aligned) length determinant */
		if(per_put_few_bits(po, 1, 1)) return -1;
		if(aper_put_length(po, -1, length) != (ssize_t)length) {
			return -1;
		}
	}

	return 0;
}

int
aper_put_nsnnwn(asn_per_outp_t *po, int range, int number) {
	int bytes;

    ASN_DEBUG("aper put nsnnwn %d with range %d", number, range);
	/* 10.5.7.1 X.691 */
	if(range < 0) {
		int i;
		for (i = 1; ; i++) {
			int bits = 1 << (8 * i);
			if (number <= bits)
				break;
		}
		bytes = i;
		assert(i <= 4);
	}
	/* X.691 11.5.4: a range of one value takes no bits, so a list of a
	 * fixed size has no length determinant (20.5) */
	if(range == 1) return 0;
	if(range <= 255) {
		int i;
		for (i = 1; i <= 8; i++) {
			int bits = 1 << i;
			if (range <= bits)
				break;
		}
		return per_put_few_bits(po, number, i);
	} else if(range == 256) {
		bytes = 1;
	} else if(range <= 65536) {
		bytes = 2;
	} else { /* Ranges > 64K */
		int i;
		for (i = 1; ; i++) {
			int bits = 1 << (8 * i);
			if (range <= bits)
				break;
		}
		assert(i <= 4);
		bytes = i;
	}
	if(aper_put_align(po) < 0) /* Aligning on octet */
		return -1;
/* 	if(per_put_few_bits(po, bytes, 8))
		return -1;
*/
    return per_put_few_bits(po, number, 8 * bytes);
}

/* True X.691 §10.6 nsnnwn — range-independent. For CHOICE extension indices only. */
int
aper_put_nsnnwn_ext(asn_per_outp_t *po, int number) {
    int bytes;
    if(number < 0) return -1;

    if(number <= 63)
        return per_put_few_bits(po, number, 7);   /* '0' + 6 bits */

    if(number < 256)           bytes = 1;
    else if(number < 65536)    bytes = 2;
    else if(number < 16777216) bytes = 3;
    else return -1;

    if(per_put_few_bits(po, 1, 1))         return -1;
    if(aper_put_align(po) < 0)             return -1;
    if(aper_put_length(po, -1, bytes) < 0) return -1;
    return per_put_few_bits(po, number, 8 * bytes);
}

ssize_t
aper_get_nsnnwn_ext(asn_per_data_t *pd) {
    ssize_t flagbit = per_get_few_bits(pd, 1);
    if(flagbit < 0) return -1;

    if(flagbit == 0)
        return per_get_few_bits(pd, 6);           /* short form */

    int repeat = 0;
    /* ebits = -1: unconstrained length determinant (aligns itself) */
    ssize_t len = aper_get_length(pd, -1, -1, &repeat);
    if(len == -1) return -1;
    if(len < 1 || len > 3 || repeat) return ASN__PER_BAD_NUMBER;
    return per_get_few_bits(pd, 8 * (int)len);
}

int
per_get_preamble(asn_per_data_t *pd, int aper, uint8_t *dst, size_t n) {
    size_t done = 0;
    int repeat = 0;

    if(n < 65536) return per_get_many_bits(pd, dst, 0, n) ? -1 : 0;

    do {
        ssize_t len = aper ? aper_get_length(pd, -1, -1, &repeat)
                           : uper_get_length(pd, -1, 0, &repeat);
        if(len < 0) return len;
        if((size_t)len > n - done) return ASN__PER_BAD_NUMBER;
        /* A fragment has a multiple of 16K bits: (done) stays on an octet */
        if(len && per_get_many_bits(pd, dst + done / 8, 0, len)) return -1;
        done += len;
    } while(repeat);

    return done == n ? 0 : ASN__PER_BAD_NUMBER;
}

static int
per_put_preamble_length(asn_per_outp_t *po, int aper, size_t left) {
    return (aper ? aper_put_length(po, -1, left)
                 : uper_put_length(po, left, 0)) < 0 ? -1 : 0;
}

/*
 * Bit (i) of a bit-map of (n) bits, which has length determinants if it has
 * (min) bits or more.
 */
static int
per_put_map_bit(asn_per_outp_t *po, int aper, int bit, size_t i, size_t n,
                size_t min) {
    /* Fragments of 64K, one of 16K to 48K, then the rest below 16K */
    if(n >= min && (i % 65536 == 0 || i == n - n % 16384)
       && per_put_preamble_length(po, aper, n - i))
        return -1;
    if(per_put_few_bits(po, bit, 1)) return -1;
    /* #11.9.3.8.3: after a last fragment there is a length of 0 */
    if(n >= min && i + 1 == n && n % 16384 == 0
       && per_put_preamble_length(po, aper, 0))
        return -1;
    return 0;
}

int
per_put_preamble_bit(asn_per_outp_t *po, int aper, int bit, size_t i,
                     size_t n) {
    return per_put_map_bit(po, aper, bit, i, n, 65536);
}

int
per_put_extension_bit(asn_per_outp_t *po, int aper, int bit, size_t i,
                      size_t n) {
    return per_put_map_bit(po, aper, bit, i, n, 16384);
}

ssize_t
per_get_extension_map(asn_per_data_t *pd, int aper, uint8_t **map) {
    size_t done = 0;
    int repeat = 0;
    int large = per_get_few_bits(pd, 1);
    ssize_t len = 0;

    if(large < 0) return -1;
    if(!large) {
        /* #11.9.3.4: up to 64 */
        len = per_get_few_bits(pd, 6) + 1;
        if(len <= 0) return -1;
    }

    do {
        uint8_t *p;
        if(large) {
            len = aper ? aper_get_length(pd, -1, -1, &repeat)
                       : uper_get_length(pd, -1, 0, &repeat);
            if(len == -1) return -1;
            /* 0 ends the fragments, it cannot be the whole length */
            if(len < 0 || (len == 0 && !done)) return ASN__PER_BAD_NUMBER;
        }
        /* The map grows with the input: at most 64K bits ahead of it */
        p = (uint8_t *)REALLOC(*map, (done + len + 15) >> 3);
        if(!p) return ASN__PER_NO_MEMORY;
        *map = p;
        /* A fragment has a multiple of 16K bits: (done) stays on an octet */
        if(len && per_get_many_bits(pd, p + done / 8, 0, len)) return -1;
        done += len;
    } while(repeat);

    return done;
}
