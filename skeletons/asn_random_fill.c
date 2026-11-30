/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>.
 * All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <asn_random_fill.h>
#include <constr_TYPE.h>

#ifdef	_WIN32
/* The Windows C runtime has no random(3), and its rand() has 15 bits only. */
static long
asn__win_random(void) {
    return (long)((((unsigned long)rand() << 30) ^ ((unsigned long)rand() << 15)
                   ^ (unsigned long)rand())
                  & 0x7fffffffUL);
}
#define	random()	asn__win_random()
#define	ASN__RANDOM_MAX	0x7fffffff
#else
#define	ASN__RANDOM_MAX	RAND_MAX
#endif

int
asn_random_fill(const struct asn_TYPE_descriptor_s *td, void **struct_ptr,
                size_t length) {

    if(td && td->op->random_fill) {
        asn_random_fill_result_t res =
            td->op->random_fill(td, struct_ptr, 0, length);
        return (res.code == ARFILL_OK) ? 0 : -1;
    } else {
        return -1;
    }
}

/*
 * A random offset in 0..range, range may be 2^64-1. No unsigned operation
 * here wraps around.
 */
static uintmax_t
asn_random_offset(uintmax_t range) {
    uintmax_t value = 0;
    uintmax_t got_entropy = 0;

    assert(ASN__RANDOM_MAX > 0xffffff);    /* Seen 7ffffffd! */

    for(; got_entropy < range;) {
        got_entropy = (got_entropy << 24) | 0xffffff;
        value = (value << 24) | (random() % 0xffffff);
    }

    /* range + 1 would wrap to zero for the full range. */
    if(range != ~(uintmax_t)0) {
        value %= (range + 1);
    }

    return value;
}

intmax_t
asn_random_between(intmax_t lb, intmax_t rb) {
    if(lb == rb) {
        return lb;
    } else {
        uintmax_t range;
        uintmax_t value;
        uintmax_t below;    /* The number of values lb..-1 less one: -lb-1 */

        assert(lb < rb);

        if(lb >= 0 || rb < 0) {
            /* The same sign: the signed difference does not overflow. */
            range = (uintmax_t)(rb - lb);
        } else {
            /* rb - lb + 1 summed in unsigned; it may be 2^64-1. */
            range = (uintmax_t)rb + (uintmax_t)(-(lb + 1)) + 1;
        }

        value = asn_random_offset(range);

        if(lb >= 0) {
            return (intmax_t)((uintmax_t)lb + value);   /* <= rb */
        }
        below = (uintmax_t)(-(lb + 1));
        if(value <= below) {
            return lb + (intmax_t)value;                /* <= -1 */
        }
        return (intmax_t)(value - below - 1);           /* 0..rb */
    }
}

uintmax_t
asn_random_between_unsigned(uintmax_t lb, uintmax_t rb) {
    assert(lb <= rb);
    if(lb >= rb) return lb;
    return lb + asn_random_offset(rb - lb);     /* <= rb, no wrap */
}
