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

intmax_t
asn_random_between(intmax_t lb, intmax_t rb) {
    if(lb == rb) {
        return lb;
    } else {
        /* The range is computed in unsigned arithmetic, it may be 2^64-1. */
        uintmax_t range = (uintmax_t)rb - (uintmax_t)lb;
        uintmax_t value = 0;
        uintmax_t got_entropy = 0;

        assert(lb < rb);
        assert(ASN__RANDOM_MAX > 0xffffff);    /* Seen 7ffffffd! */

        for(; got_entropy < range;) {
            got_entropy = (got_entropy << 24) | 0xffffff;
            value = (value << 24) | (random() % 0xffffff);
        }

        /* range + 1 would wrap to zero for the full intmax_t range. */
        if(range != ~(uintmax_t)0) {
            value %= (range + 1);
        }

        return (intmax_t)((uintmax_t)lb + value);
    }
}

uintmax_t
asn_random_between_unsigned(uintmax_t lb, uintmax_t rb) {
    /* Shift the range to start at INTMAX_MIN, draw there, shift back. */
    uintmax_t shift = (uintmax_t)INTMAX_MAX + 1;    /* 2^63 on 64 bits */
    uintmax_t span = rb - lb;
    intmax_t r;

    assert(lb <= rb);
    if(span == 0) return lb;
    r = asn_random_between((intmax_t)shift, (intmax_t)(shift + span));
    return lb + ((uintmax_t)r - shift);
}
