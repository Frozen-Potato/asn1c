/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>.
 * All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <constr_SET.h>
#include <constr_SEQUENCE.h>
#include <OPEN_TYPE.h>
#include <constr_CHOICE.h>

#if !defined(ASN_DISABLE_JER_SUPPORT)

#include <jer_decoder.h>
#include <jer_encoder.h>

/*
 * X.697 SET: a JSON object, the members in the order of definition,
 * the key of a member is its identifier. An absent OPTIONAL member is
 * omitted, so is a DEFAULT member that is absent or equals its default.
 * The members of an extension addition group [[ ]] are flattened into the
 * object of the SET; the group itself has no key.
 */

/* The members of a group and the structure that holds them. */
#define JER_IS_GROUP(elm) (((elm)->flags & ATF_EXTENSION_GROUP) != 0)

static const void *
SET__jer_memb(const void *sptr, const asn_TYPE_member_t *elm) {
    if(elm->flags & ATF_POINTER)
        return *(const void *const *)((const char *)sptr + elm->memb_offset);
    return (const void *)((const char *)sptr + elm->memb_offset);
}

/*
 * Encode the members of one structure (the SET itself or a group).
 * *any is set when something has been written to the object.
 */
static asn_enc_rval_t
SET__jer_members(const asn_TYPE_descriptor_t *td, const void *sptr,
                      int ilevel, enum jer_encoder_flags_e flags,
                      asn_app_consume_bytes_f *cb, void *app_key, int *any) {
    asn_enc_rval_t er = {0, 0, 0};
    int jmin = (flags & JER_F_MINIFIED);
    size_t edx;

    for(edx = 0; edx < td->elements_count; edx++) {
        const asn_TYPE_member_t *elm = &td->elements[edx];
        const void *memb_ptr = SET__jer_memb(sptr, elm);
        asn_enc_rval_t tmper;
        const char *mname = jer_member_name(elm);
        ssize_t name_size;

        if(!memb_ptr) {
            if(JER_IS_GROUP(elm) || elm->optional || elm->default_value_set)
                continue;
            ASN__ENCODE_FAILED;	/* A mandatory member is missing */
        }

        if(JER_IS_GROUP(elm)) {
            /* The type selector of a component of the group may need the
             * holder: encode a shallow copy of the group that has it (the
             * value is never written). */
            const void *gp = memb_ptr;
            void *gcopy = 0;
            if(SEQUENCE_group_needs_outer(elm)) {
                gcopy = SEQUENCE_group_with_outer(elm, memb_ptr, sptr);
                if(!gcopy) ASN__ENCODE_FAILED;
                gp = gcopy;
            }
            tmper = SET__jer_members(elm->type, gp, ilevel, flags,
                                          cb, app_key, any);
            FREEMEM(gcopy);
            if(tmper.encoded == -1) return tmper;
            er.encoded += tmper.encoded;
            continue;
        }

        /* Eliminate default values */
        if(SEQUENCE_IS_DEFAULT(td, sptr, elm, memb_ptr))
            continue;

        if(*any) ASN__CALLBACK(",", 1);
        *any = 1;
        if(!jmin) ASN__TEXT_INDENT(1, ilevel + 1);
        name_size = jer_write_string(mname, strlen(mname), cb, app_key);
        if(name_size < 0) goto cb_failed;
        er.encoded += name_size;
        ASN__CALLBACK(": ", jmin ? 1 : 2);

        if(elm->flags & ATF_OPEN_TYPE) {
            tmper = OPEN_TYPE_jer_put(td, sptr, elm, ilevel + 1, flags, cb,
                                      app_key);
        } else if((elm->flags & ATF_OUTER_REF) && elm->type->op->jer_encoder) {
            /* typed by a component outside it: encode a copy that has this
             * SET (the value is never written) */
            void *ocopy = SEQUENCE_outer_ref_copy(elm, memb_ptr, sptr);
            if(!ocopy) ASN__ENCODE_FAILED;
            tmper = elm->type->op->jer_encoder(
                elm->type, elm->encoding_constraints.jer_constraints, ocopy,
                ilevel + 1, flags, cb, app_key);
            FREEMEM(ocopy);
            /* an encoder failure may point into the temporary copy */
            if(tmper.encoded == -1) ASN__ENCODE_FAILED;
        } else if(elm->type->op->jer_encoder) {
            tmper = elm->type->op->jer_encoder(
                elm->type, elm->encoding_constraints.jer_constraints,
                memb_ptr, ilevel + 1, flags, cb, app_key);
        } else {
            ASN__ENCODE_FAILED;
        }
        if(tmper.encoded == -1) return tmper;
        er.encoded += tmper.encoded;
    }

    ASN__ENCODED_OK(er);
cb_failed:
    ASN__ENCODE_FAILED;
}

asn_enc_rval_t
SET_encode_jer(const asn_TYPE_descriptor_t *td,
                    const asn_jer_constraints_t *constraints, const void *sptr,
                    int ilevel, enum jer_encoder_flags_e flags,
                    asn_app_consume_bytes_f *cb, void *app_key) {
    asn_enc_rval_t er = {0, 0, 0};
    asn_enc_rval_t tmper;
    int any = 0;

    (void)constraints;
    if(!sptr) ASN__ENCODE_FAILED;

    ASN__CALLBACK("{", 1);
    tmper = SET__jer_members(td, sptr, ilevel, flags, cb, app_key, &any);
    if(tmper.encoded == -1) return tmper;
    er.encoded += tmper.encoded;
    if(any && !(flags & JER_F_MINIFIED)) ASN__TEXT_INDENT(1, ilevel);
    ASN__CALLBACK("}", 1);

    ASN__ENCODED_OK(er);
cb_failed:
    ASN__ENCODE_FAILED;
}


/*
 * Where the bookkeeping of the decoder keeps "member decoded": one byte per
 * member of the SET, then one per member of each group, in order.
 */
static size_t
SET__jer_slots(const asn_TYPE_descriptor_t *td) {
    size_t n = td->elements_count;
    size_t edx;
    for(edx = 0; edx < td->elements_count; edx++)
        if(JER_IS_GROUP(&td->elements[edx]))
            n += td->elements[edx].type->elements_count;
    return n;
}

/* The first slot of the group edx. */
static size_t
SET__jer_group_slot(const asn_TYPE_descriptor_t *td, size_t edx) {
    size_t n = td->elements_count;
    size_t i;
    for(i = 0; i < edx; i++)
        if(JER_IS_GROUP(&td->elements[i]))
            n += td->elements[i].type->elements_count;
    return n;
}

/* Find the member of that key; *gdx is (size_t)-1 for a member of the root. */
static int
SET__jer_find(const asn_TYPE_descriptor_t *td, const char *key,
                   size_t key_size, size_t *edx_out, size_t *gdx_out) {
    size_t edx, gdx;

    for(edx = 0; edx < td->elements_count; edx++) {
        const asn_TYPE_member_t *elm = &td->elements[edx];
        if(JER_IS_GROUP(elm)) {
            for(gdx = 0; gdx < elm->type->elements_count; gdx++) {
                const asn_TYPE_member_t *gm = &elm->type->elements[gdx];
                if(jer_key_equals(key, key_size, jer_member_name(gm))) {
                    *edx_out = edx;
                    *gdx_out = gdx;
                    return 1;
                }
            }
        } else if(jer_key_equals(key, key_size, jer_member_name(elm))) {
            *edx_out = edx;
            *gdx_out = (size_t)-1;
            return 1;
        }
    }
    return 0;
}

static int
SET__jer_is_mandatory(const asn_TYPE_member_t *elm) {
    return !elm->optional && !elm->default_value_set;
}

/* Install the DEFAULT value of an absent member. */
static int
SET__jer_fill_default(void *sptr, const asn_TYPE_member_t *elm) {
    void *memb_ptr;
    void **memb_ptr2;

    /* Open types are filled when the object is complete */
    if(!elm->default_value_set || (elm->flags & ATF_OPEN_TYPE)) return 0;
    if(elm->flags & ATF_POINTER) {
        memb_ptr2 = (void **)((char *)sptr + elm->memb_offset);
        if(*memb_ptr2) return 0;
    } else {
        memb_ptr = (char *)sptr + elm->memb_offset;
        memb_ptr2 = &memb_ptr;
    }
    return elm->default_value_set(memb_ptr2);
}

/* Decode the value of the member elm of the structure sptr. */
static int
SET__jer_member(const asn_codec_ctx_t *opt_codec_ctx,
                     const asn_TYPE_descriptor_t *td, void *sptr,
                     const asn_TYPE_member_t *elm, const char *val,
                     size_t val_size) {
    asn_dec_rval_t rv;
    void *memb_ptr;
    void **memb_ptr2;

    if(elm->flags & ATF_OPEN_TYPE) {
        rv = OPEN_TYPE_jer_get(opt_codec_ctx, td, sptr, elm, val, val_size);
        return rv.code == RC_OK ? 0 : -1;
    }

    if(!elm->type->op->jer_decoder) return -1;
    if(elm->flags & ATF_POINTER) {
        memb_ptr2 = (void **)((char *)sptr + elm->memb_offset);
    } else {
        memb_ptr = (char *)sptr + elm->memb_offset;
        memb_ptr2 = &memb_ptr;
    }
    if(SEQUENCE_outer_ref_set(elm, memb_ptr2, sptr)) return -1;
    rv = elm->type->op->jer_decoder(opt_codec_ctx, elm->type,
                                    elm->encoding_constraints.jer_constraints,
                                    memb_ptr2, val, val_size);
    return rv.code == RC_OK ? 0 : -1;
}

/* Whether the member edx of the root is MANDATORY (see constr_SET.c). */
static int
SET__jer_in_mandatory_map(const asn_SET_specifics_t *specs, size_t edx) {
    unsigned int must = sys_ntohl(
        specs->_mandatory_elements[edx / (8 * sizeof(unsigned int))]);
    return (must & (1u << ((8 * sizeof(unsigned int)) - 1
                           - (edx % (8 * sizeof(unsigned int)))))) != 0;
}

asn_dec_rval_t
SET_decode_jer(const asn_codec_ctx_t *opt_codec_ctx,
                    const asn_TYPE_descriptor_t *td,
                    const asn_jer_constraints_t *constraints, void **sptr,
                    const void *buf_ptr, size_t size) {
    const asn_SET_specifics_t *specs =
        (const asn_SET_specifics_t *)td->specifics;
    asn_dec_rval_t rval = {RC_FAIL, 0};
    jer_cursor_t cur;
    uint8_t *seen = 0;
    void *st;
    size_t vs, ve, edx, gdx;
    const char *key, *val;
    size_t key_size, val_size;
    int ret;
    struct SET__jer_open {      /* Open type members, decoded last */
        const asn_TYPE_descriptor_t *mtd;
        void *mst;
        const asn_TYPE_member_t *elm;
        const char *val;
        size_t val_size;
    } *pend = 0;
    size_t npend = 0, pdx;

    (void)constraints;
    ret = jer_value_span(buf_ptr, size, &vs, &ve);
    if(ret == 0) ASN__DECODE_STARVED;
    if(ret < 0 || jer_object_open(&cur, buf_ptr, size)) ASN__DECODE_FAILED;

    if(*sptr == 0) {
        asn__struct_new(sptr, specs->struct_size);
        if(*sptr == 0) ASN__DECODE_FAILED;
    }
    st = *sptr;

    seen = (uint8_t *)CALLOC(SET__jer_slots(td) + 1, 1);
    if(!seen) ASN__DECODE_FAILED;

    while((ret = jer_object_next(&cur, &key, &key_size, &val, &val_size))
          == 1) {
        const asn_TYPE_member_t *elm;
        const asn_TYPE_descriptor_t *mtd = td;
        void *mst = st;
        uint8_t *mseen = seen;
        const asn_TYPE_member_t *melements = td->elements;
        size_t midx;

        if(!SET__jer_find(td, key, key_size, &edx, &gdx)) {
            if(specs->extensible) continue;	/* Unknown: skip */
            goto fail;
        }

        if(gdx != (size_t)-1) {
            const asn_TYPE_member_t *gelm = &td->elements[edx];
            mtd = gelm->type;
            melements = gelm->type->elements;
            mseen = seen + SET__jer_group_slot(td, edx);
            midx = gdx;
        } else {
            midx = edx;
        }
        elm = &melements[midx];

        if(mseen[midx]
           || (gdx == (size_t)-1
               && ASN_SET_ISPRESENT2((char *)st + specs->pres_offset, edx)))
            goto fail;	/* A duplicate key */

        /* X.697 29, 27.3.4: an absent OPTIONAL or DEFAULT member (other than
         * an open type or a type that produces JSON null) may be encoded as null. */
        if(val_size == 4 && memcmp(val, "null", 4) == 0
           && (gdx == (size_t)-1 ? !SET__jer_in_mandatory_map(specs, edx)
                                  : !SET__jer_is_mandatory(elm))
           && !(elm->flags & ATF_OPEN_TYPE)
           && !elm->type->op->jer_produces_null
           && !CHOICE_jer_takes_null(elm->type,
                                     elm->encoding_constraints.jer_constraints)) {
            mseen[midx] = 2;
            continue;
        }

        if(gdx != (size_t)-1) {
            /* A member of an extension group; make the group exist. */
            const asn_TYPE_member_t *gelm = &td->elements[edx];
            const asn_SEQUENCE_specifics_t *gspecs =
                (const asn_SEQUENCE_specifics_t *)gelm->type->specifics;
            void **gptr = (void **)((char *)st + gelm->memb_offset);

            if(!(gelm->flags & ATF_POINTER)) goto fail;
            if(!*gptr) {
                asn__struct_new(gptr, gspecs->struct_size);
                if(!*gptr) goto fail;
            }
            SEQUENCE_group_set_outer(gelm, *gptr, st);
            mst = *gptr;
        }
        if((elm->flags & ATF_OPEN_TYPE) || (elm->flags & ATF_OUTER_REF)) {
            /* The member its type depends on may follow it in the
             * object (X.697 puts no order on the members): decode it
             * when all the members are in. */
            if(!pend) {
                pend = (struct SET__jer_open *)CALLOC(SET__jer_slots(td) + 1,
                                                      sizeof(pend[0]));
                if(!pend) goto fail;
            }
            pend[npend].mtd = mtd;
            pend[npend].mst = mst;
            pend[npend].elm = elm;
            pend[npend].val = val;
            pend[npend].val_size = val_size;
            npend++;
            mseen[midx] = 1;
            ASN_SET_MKPRESENT((char *)st + specs->pres_offset, edx);
            continue;
        }
        if(SET__jer_member(opt_codec_ctx, mtd, mst, elm, val, val_size))
            goto fail;
        mseen[midx] = 1;
        ASN_SET_MKPRESENT((char *)st + specs->pres_offset, edx);
    }
    if(ret < 0) goto fail;

    for(pdx = 0; pdx < npend; pdx++) {
        if(SET__jer_member(opt_codec_ctx, pend[pdx].mtd, pend[pdx].mst,
                           pend[pdx].elm, pend[pdx].val,
                           pend[pdx].val_size))
            goto fail;
    }
    FREEMEM(pend);
    pend = 0;

    /* Mandatory members, DEFAULT values. */
    for(edx = 0; edx < td->elements_count; edx++) {
        const asn_TYPE_member_t *elm = &td->elements[edx];
        if(JER_IS_GROUP(elm)) {
            void *gst = *(void **)((char *)st + elm->memb_offset);
            const uint8_t *gseen = seen + SET__jer_group_slot(td, edx);
            if(!gst) continue;	/* No key of the group: no group */
            for(gdx = 0; gdx < elm->type->elements_count; gdx++) {
                const asn_TYPE_member_t *gm = &elm->type->elements[gdx];
                if(gseen[gdx] == 1) continue;
                if(SET__jer_is_mandatory(gm)) goto fail;
                if(SET__jer_fill_default(gst, gm)) goto fail;
            }
        } else if(!ASN_SET_ISPRESENT2((char *)st + specs->pres_offset, edx)) {
            if(SET__jer_in_mandatory_map(specs, edx)) goto fail;
            if(SET__jer_fill_default(st, elm)) goto fail;
        }
    }

    if(SEQUENCE_FILL_OPEN(td, st)) goto fail;

    FREEMEM(seen);
    rval.code = RC_OK;
    rval.consumed = ve + jer_whitespace_span((const char *)buf_ptr + ve,
                                             size - ve);
    return rval;
fail:
    FREEMEM(pend);
    FREEMEM(seen);
    rval.code = RC_FAIL;
    rval.consumed = 0;
    return rval;
}

#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
