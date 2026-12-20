/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>.
 * All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <asn_random_fill.h>
#include <constr_TYPE.h>
#include <asn_ioc.h>
#include <xer_decoder.h>

#ifdef	_WIN32
/* The Windows C runtime has no random(3), and its rand() has 15 bits only. */
static long
asn__win_random(void) {
    return (long)((((uint64_t)rand() << 30) ^ ((uint64_t)rand() << 15)
                   ^ (uint64_t)rand())
                  & 0x7fffffffU);
}
#define	random()	asn__win_random()
#define	ASN__RANDOM_MAX	0x7fffffff
#else
#define	ASN__RANDOM_MAX	RAND_MAX
#endif

static int
asn__ioc_count_cb(const void *buffer, size_t size, void *key) {
    (void)buffer;
    *(size_t *)key += size;
    return 0;
}

/* A cell that holds a value random filling can draw (see asn_ioc.h) */
static int
asn__ioc_drawable(const asn_ioc_cell_t *cell) {
    if(!cell->value_sptr) return 0;
    if(cell->cell_kind == aioc__xer_value) return 1;
    return cell->cell_kind == aioc__value && cell->type_descriptor;
}

/*
 * Make *sptr (a filled value of td) the value of the cell: the cell holds a
 * value laid out as td lays out the member, as the table checks compare them
 * (see asn1c_C.c, emit_table_key_function). It is encoded and decoded, which
 * needs no knowledge of the structure of td. Returns 0 if it is done.
 */
static int
asn__ioc_set_value(const asn_TYPE_descriptor_t *td, void *st,
                   const asn_ioc_cell_t *cell) {
    asn_enc_rval_t er;
    asn_dec_rval_t dr;
    uint8_t *buf;
    void *ptr = st;
    size_t size = 0;

    if(cell->cell_kind == aioc__xer_value) {
        /* The value is the XER document in the cell (a SEQUENCE, SET, ... id) */
        if(!td->op->xer_decoder) return -1;
        ASN_STRUCT_RESET(*td, st);
        dr = td->op->xer_decoder(&asn_xer_mark_base_ctx, td, &ptr, "d",
                                 cell->value_sptr,
                                 strlen((const char *)cell->value_sptr));
        return (dr.code == RC_OK && ptr == st) ? 0 : -1;
    }

    if(!td->op->der_encoder || !td->op->ber_decoder) return -1;
    er = der_encode(td, cell->value_sptr, asn__ioc_count_cb, &size);
    if(er.encoded <= 0) return -1;
    buf = (uint8_t *)MALLOC(size);
    if(!buf) return -1;
    er = der_encode_to_buffer(td, cell->value_sptr, buf, size);
    if(er.encoded != (ssize_t)size) {
        FREEMEM(buf);
        return -1;
    }
    ASN_STRUCT_RESET(*td, st);
    dr = ber_decode(0, td, &ptr, buf, size);
    FREEMEM(buf);
    if(dr.code != RC_OK || ptr != st || dr.consumed != size) return -1;
    return cell->type_descriptor->op->compare_struct(cell->type_descriptor, st,
                                                     cell->value_sptr)
           ? -1 : 0;
}

/*
 * Make st (a filled value of td) the value of the cell of the column of key
 * that holds value_sptr, which a type selector gave: the value of the row
 * a component relation constraint ({S}{@id}) selects. Returns 0 if it is done.
 */
int
asn_random_fill_cell(const asn_TYPE_descriptor_t *td, void *st,
                     const asn_ioc_key_t *key, const void *value_sptr) {
    size_t row;

    if(!key || !key->set || !value_sptr || !st) return -1;
    for(row = 0; row < key->set->rows_count; row++) {
        const asn_ioc_cell_t *cell =
            &key->set->rows[row * key->set->columns_count + key->column];
        if(cell->value_sptr == value_sptr && asn__ioc_drawable(cell))
            return asn__ioc_set_value(td, st, cell);
    }
    return -1;
}

const asn_encoding_constraints_t *
asn_random_fill_constraints(const asn_TYPE_descriptor_t *td,
                            const asn_encoding_constraints_t *constr,
                            asn_encoding_constraints_t *tmp) {
    if(!constr) return 0;
    if(constr->per_constraints
       || !td->encoding_constraints.per_constraints)
        return constr;
    *tmp = *constr;
    tmp->per_constraints = td->encoding_constraints.per_constraints;
    if(!tmp->oer_constraints)
        tmp->oer_constraints = td->encoding_constraints.oer_constraints;
    return tmp;
}

asn_random_fill_result_t
asn_random_fill_once(const asn_TYPE_descriptor_t *td, void **sptr,
                     const asn_encoding_constraints_t *constr,
                     size_t max_length) {
    asn_encoding_constraints_t merged;
    const asn_ioc_key_t *key = constr ? constr->ioc_key : 0;
    asn_random_fill_result_t res;
    size_t row, nrows = 0, pick;
    const asn_ioc_cell_t *chosen = 0;

    if(!key) key = td->encoding_constraints.ioc_key;
    constr = asn_random_fill_constraints(td, constr, &merged);
    res = td->op->random_fill(td, sptr, constr, max_length);
    if(!key || !key->set || res.code != ARFILL_OK || !*sptr) return res;

    /* The objects that have a value in the column, each as likely */
    for(row = 0; row < key->set->rows_count; row++) {
        const asn_ioc_cell_t *cell =
            &key->set->rows[row * key->set->columns_count + key->column];
        if(asn__ioc_drawable(cell))
            nrows++;
    }
    if(!nrows) return res;
    pick = (size_t)asn_random_between(0, (intmax_t)nrows - 1);
    for(row = 0; row < key->set->rows_count; row++) {
        const asn_ioc_cell_t *cell =
            &key->set->rows[row * key->set->columns_count + key->column];
        if(asn__ioc_drawable(cell)) {
            if(!pick) {
                chosen = cell;
                break;
            }
            pick--;
        }
    }
    if(!chosen || asn__ioc_set_value(td, *sptr, chosen) == 0) return res;

    /* Not a value this can set: a plain random value again */
    ASN_STRUCT_RESET(*td, *sptr);
    return td->op->random_fill(td, sptr, constr, max_length);
}

/*
 * A value that breaks a WITH COMPONENT(S) constraint (X.680 51.8) is not a
 * value of the type (51.8.2), and drawing the components one by one can
 * make one: draw again, a bounded number of times, and then fail.
 */
asn_random_fill_result_t
asn_random_fill_member(const asn_TYPE_descriptor_t *td, void **sptr,
                       const asn_encoding_constraints_t *constr,
                       size_t max_length) {
    asn_constr_check_f *inner = constr ? constr->inner_constraints : 0;
    asn_random_fill_result_t res;
    asn_random_fill_result_t result_failed = {ARFILL_FAILED, 0};
    int given = (*sptr != 0);
    int tries;

    if(!inner) inner = td->encoding_constraints.inner_constraints;
    res = asn_random_fill_once(td, sptr, constr, max_length);
    if(!inner || res.code != ARFILL_OK || !*sptr) return res;

    for(tries = 0; ; tries++) {
        if(inner(td, *sptr, 0, 0) == 0) return res;
        if(tries >= ASN__INNER_REDRAWS) break;
        ASN_STRUCT_RESET(*td, *sptr);
        res = asn_random_fill_once(td, sptr, constr, max_length);
        if(res.code != ARFILL_OK || !*sptr) break;
    }
    /* No draw was a value of the type */
    if(*sptr) {
        if(given) {
            ASN_STRUCT_RESET(*td, *sptr);
        } else {
            ASN_STRUCT_FREE(*td, *sptr);
            *sptr = 0;
        }
    }
    if(res.code == ARFILL_OK) res = result_failed;
    return res;
}

int
asn_random_fill(const struct asn_TYPE_descriptor_s *td, void **struct_ptr,
                size_t length) {

    if(td && td->op->random_fill) {
        asn_random_fill_result_t res =
            asn_random_fill_member(td, struct_ptr, 0, length);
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
