//go:build asn1cgo_oer

/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>.
 * All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef ASN_DISABLE_OER_SUPPORT

#include <asn_internal.h>
#include <constr_SEQUENCE.h>
#include <OPEN_TYPE.h>
#include <errno.h>

/*
 * This macro "eats" the part of the buffer which is definitely "consumed",
 * i.e. was correctly converted into local representation or rightfully skipped.
 */
#undef  ADVANCE
#define ADVANCE(num_bytes)                   \
    do {                                     \
        size_t num = num_bytes;              \
        ptr = ((const char *)ptr) + num;     \
        size -= num;                         \
        consumed_myself += num;              \
    } while(0)

/*
 * Switch to the next phase of parsing.
 */
#undef  NEXT_PHASE
#undef PHASE_OUT
#define NEXT_PHASE(ctx) \
    do {                \
        ctx->phase++;   \
        ctx->step = 0;  \
    } while(0)

/*
 * Check whether we are inside the extensions group.
 */
#define IN_EXTENSION_GROUP(specs, memb_idx) \
    ((specs)->first_extension >= 0          \
     && (unsigned)(specs)->first_extension <= (memb_idx))

#define IN_ROOT_GROUP_PRED(edx)                            \
    edx < (specs->first_extension < 0 ? td->elements_count \
                                      : (size_t)specs->first_extension)

#define FOR_IN_ROOT_GROUP(edx) for(edx = 0; IN_ROOT_GROUP_PRED(edx); edx++)

/*
 * Return a standardized complex structure.
 */
#undef  RETURN
#define RETURN(_code)   do {                    \
                FREEMEM(pend);                  \
                rval.code = _code;              \
                rval.consumed = consumed_myself;\
                return rval;                    \
        } while(0)

/*
 * Return pointer to a member.
 */
static void **
element_ptrptr(void *struct_ptr, asn_TYPE_member_t *elm, void **tmp_save_ptr) {
    if(elm->flags & ATF_POINTER) {
        /* Member is a pointer to another structure */
        return (void **)((char *)struct_ptr + elm->memb_offset);
    } else {
        assert(tmp_save_ptr);
        *tmp_save_ptr = (void *)((char *)struct_ptr + elm->memb_offset);
        return tmp_save_ptr;
    }
}

static const void *
element_ptr(const void *struct_ptr, const asn_TYPE_member_t *elm) {
    if(elm->flags & ATF_POINTER) {
        /* Member is a pointer to another structure */
        return *(const void *const *)((const char *)struct_ptr
                                      + elm->memb_offset);
    } else {
        return (const void *)((const char *)struct_ptr + elm->memb_offset);
    }
}

/*
 * An open type that is an extension addition is encoded as the value of an
 * open type field (X.696 16.5.1) whose value is itself an open type field
 * (X.696 30): two length determinants. The decoder takes the outer one with
 * oer_open_type_get() and a descriptor of this kind, whose decoder reads
 * the inner one and chooses the type with the identifier, which is decoded
 * by then.
 */
typedef struct {
    const asn_TYPE_descriptor_t *td; /* The SEQUENCE */
    void *st;                        /* Its structure */
    asn_TYPE_member_t *elm;          /* The open type member */
} SEQUENCE__ext_open_t;

/* An open type member set aside, to decode after the other members. */
typedef struct {
    size_t edx;
    int ext;           /* An extension addition (two lengths), or 2: a [[ ]]
                        * group with a component typed by one outside it, or
                        * 3: a member with ATF_OUTER_LATE, to decode again, or
                        * 4: an extension addition with ATF_OUTER_LATE */
    const void *ptr;   /* Its encoding (in the input of this call) */
    size_t size;       /* Its length */
} SEQUENCE__open_t;

static asn_dec_rval_t
SEQUENCE__ext_open_oer(const asn_codec_ctx_t *opt_codec_ctx,
                       const asn_TYPE_descriptor_t *std,
                       const asn_oer_constraints_t *constraints, void **sptr,
                       const void *ptr, size_t size) {
    SEQUENCE__ext_open_t *c = (SEQUENCE__ext_open_t *)*sptr;
    (void)std;
    (void)constraints;
    return OPEN_TYPE_oer_get(opt_codec_ctx, c->td, c->st, c->elm, ptr, size);
}

static void
SEQUENCE__ext_open_free(const asn_TYPE_descriptor_t *std, void *sptr,
                        enum asn_struct_free_method method) {
    (void)std;
    (void)sptr;
    (void)method;
}

/* Decode the extension addition elm, an open type, from ptr (at its outer
 * length determinant); as oer_open_type_get(). */
static ssize_t
SEQUENCE__ext_open_get_oer(const asn_codec_ctx_t *opt_codec_ctx,
                           const asn_TYPE_descriptor_t *td, void *st,
                           asn_TYPE_member_t *elm, const void *ptr,
                           size_t size) {
    asn_TYPE_descriptor_t std;
    asn_TYPE_operation_t sop;
    SEQUENCE__ext_open_t c;
    void *cp = &c;

    memset(&std, 0, sizeof(std));
    memset(&sop, 0, sizeof(sop));
    std.name = td->name;
    std.xml_tag = td->xml_tag;
    std.op = &sop;
    sop.oer_decoder = SEQUENCE__ext_open_oer;
    sop.free_struct = SEQUENCE__ext_open_free;
    c.td = td;
    c.st = st;
    c.elm = elm;
    return oer_open_type_get(opt_codec_ctx, &std, 0, &cp, ptr, size);
}

/*
 * Decode the open type members set aside, now that all the others are in
 * (an identifier may be an extension addition, or come after the open type).
 * Returns 0 or -1.
 */
static int
SEQUENCE__decode_pending(const asn_codec_ctx_t *opt_codec_ctx,
                         const asn_TYPE_descriptor_t *td, void *st,
                         const SEQUENCE__open_t *pend, size_t npend) {
    size_t i;
    /* The groups first: they may hold the identifier of an open type. */
    for(i = 0; i < npend; i++) {
        asn_TYPE_member_t *elm = &td->elements[pend[i].edx];
        void *gptr;
        void **gptr2;
        if(pend[i].ext != 2) continue;
        /* ATF_OUTER_LATE: skips its open types the first time */
        gptr = SEQUENCE_group_struct_first(elm, st);
        if(!gptr) return -1;
        gptr2 = (elm->flags & ATF_POINTER)
                    ? (void **)((char *)st + elm->memb_offset)
                    : &gptr;
        if(oer_open_type_get(opt_codec_ctx, elm->type,
                             elm->encoding_constraints.oer_constraints, gptr2,
                             pend[i].ptr, pend[i].size) <= 0) {
            /* If its decoder ran, it emptied the group and dropped its
             * pointer (then the block is left to us) */
            if((elm->flags & ATF_POINTER) && !*gptr2) {
                FREEMEM(gptr);
                gptr = 0;
            }
            return -1;
        }
    }
    /* The groups that skipped their open types, again, now that the
     * identifiers of all the groups are in (X.682 10.10). */
    for(i = 0; i < npend; i++) {
        asn_TYPE_member_t *elm = &td->elements[pend[i].edx];
        void *gptr;
        void *tmp;
        void **gptr2;
        if(pend[i].ext != 2 || !(elm->flags & ATF_OUTER_LATE)) continue;
        SEQUENCE_late_reset(elm, st, &tmp);
        gptr = SEQUENCE_group_struct(elm, st);
        if(!gptr) return -1;
        gptr2 = (elm->flags & ATF_POINTER)
                    ? (void **)((char *)st + elm->memb_offset)
                    : &gptr;
        if(oer_open_type_get(opt_codec_ctx, elm->type,
                             elm->encoding_constraints.oer_constraints, gptr2,
                             pend[i].ptr, pend[i].size) <= 0) {
            /* If its decoder ran, it emptied the group and dropped its
             * pointer (then the block is left to us) */
            if((elm->flags & ATF_POINTER) && !*gptr2) {
                FREEMEM(gptr);
                gptr = 0;
            }
            return -1;
        }
    }
    /* The members that hold open types selected by a member that came after
     * them, now that the ids are in. */
    for(i = 0; i < npend; i++) {
        asn_TYPE_member_t *elm = &td->elements[pend[i].edx];
        asn_dec_rval_t rv;
        void *tmp;
        void **mp2;
        if(pend[i].ext != 3 && pend[i].ext != 4) continue;
        mp2 = SEQUENCE_late_reset(elm, st, &tmp);
        if(SEQUENCE_outer_ref_set(elm, mp2, st)) return -1;
        if(pend[i].ext == 4) {
            /* An extension addition: wrapped as an open type */
            void *shell = (elm->flags & ATF_POINTER) ? *mp2 : 0;
            if(oer_open_type_get(opt_codec_ctx, elm->type,
                                 elm->encoding_constraints.oer_constraints,
                                 mp2, pend[i].ptr, pend[i].size) <= 0) {
                /* If its decoder ran, it emptied the structure and
                 * dropped the pointer: the block is left to us. Otherwise
                 * the member keeps it, to be freed with its holder. */
                if(!*mp2) {
                    FREEMEM(shell);
                    shell = 0;
                }
                return -1;
            }
            continue;
        }
        rv = elm->type->op->oer_decoder(
            opt_codec_ctx, elm->type, elm->encoding_constraints.oer_constraints,
            mp2, pend[i].ptr, pend[i].size);
        if(rv.code != RC_OK) return -1;
    }
    for(i = 0; i < npend; i++) {
        asn_TYPE_member_t *elm = &td->elements[pend[i].edx];
        if(pend[i].ext == 2 || pend[i].ext == 3 || pend[i].ext == 4) continue;
        if(pend[i].ext) {
            if(SEQUENCE__ext_open_get_oer(opt_codec_ctx, td, st, elm,
                                          pend[i].ptr, pend[i].size) <= 0)
                return -1;
        } else {
            asn_dec_rval_t rv = OPEN_TYPE_oer_get(
                opt_codec_ctx, td, st, elm, pend[i].ptr, pend[i].size);
            if(rv.code != RC_OK) return -1;
        }
    }
    return 0;
}

/* Does the SEQUENCE have an open type member? */
static int
SEQUENCE__has_open(const asn_TYPE_descriptor_t *td) {
    size_t edx;
    for(edx = 0; edx < td->elements_count; edx++)
        if((td->elements[edx].flags & (ATF_OPEN_TYPE | ATF_OUTER_LATE))
           || ((td->elements[edx].flags & ATF_EXTENSION_GROUP)
               && SEQUENCE_group_needs_outer(&td->elements[edx])))
            return 1;
    return 0;
}

#define SEQUENCE__OK()                                                   \
    do {                                                                 \
        if(SEQUENCE__decode_pending(opt_codec_ctx, td, st, pend, npend)) \
            RETURN(RC_FAIL);                                             \
        if(SEQUENCE_FILL_OPEN(td, st)) RETURN(RC_FAIL);         \
        RETURN(RC_OK);                                                   \
    } while(0)

static asn_dec_rval_t
SEQUENCE__decode_oer(const asn_codec_ctx_t *opt_codec_ctx,
                    const asn_TYPE_descriptor_t *td,
                    const asn_oer_constraints_t *constraints, void **struct_ptr,
                    const void *ptr, size_t size) {
    const asn_SEQUENCE_specifics_t *specs =
        (const asn_SEQUENCE_specifics_t *)td->specifics;
    asn_dec_rval_t rval = {RC_OK, 0};
    void *st = *struct_ptr; /* Target structure */
    asn_struct_ctx_t *ctx; /* Decoder context */
    size_t consumed_myself = 0; /* Consumed bytes from ptr. */
    SEQUENCE__open_t *pend = 0; /* Open type members set aside */
    size_t npend = 0;

    (void)constraints;

    if(ASN__STACK_OVERFLOW_CHECK(opt_codec_ctx))
        ASN__DECODE_FAILED;

    /*
     * Create the target structure if it is not present already.
     */
    if(st == 0) {
        st = asn__struct_new(struct_ptr, specs->struct_size);
        if(st == 0) {
            RETURN(RC_FAIL);
        }
    }

    /*
     * Restore parsing context.
     */
    ctx = (asn_struct_ctx_t *)((char *)st + specs->ctx_offset);
    asn__oer_budget_enter(opt_codec_ctx, struct_ptr, ctx);

    /*
     * Start to parse where left previously.
     */
    switch(ctx->phase) {
    case 0: {
        /*
         * Fetch preamble.
         */
        asn_bit_data_t *preamble;
        int has_extensions_bit = (specs->first_extension >= 0);
        size_t preamble_bits = (has_extensions_bit + specs->roms_count);
        size_t preamble_bytes = ((7 + preamble_bits) >> 3);

        ASN_DEBUG("OER SEQUENCE %s Decoding PHASE 0", td->name);

        ASN_DEBUG(
            "Expecting preamble bits %" ASN_PRI_SIZE " for %s (including %d extension bits)",
            preamble_bits, td->name, has_extensions_bit);

        if(preamble_bytes > size) {
            ASN__DECODE_STARVED;
        }

        preamble = asn_bit_data_new_contiguous(ptr, preamble_bits);
        if(!preamble) {
            RETURN(RC_FAIL);
        }
        preamble->nboff = has_extensions_bit;
        ctx->ptr = preamble;
        ADVANCE(preamble_bytes);
    }
        NEXT_PHASE(ctx);
        /* FALL THROUGH */
    case 1: {
        /* Decode components of the extension root */
        asn_bit_data_t *preamble = ctx->ptr;
        size_t edx;

        ASN_DEBUG("OER SEQUENCE %s Decoding PHASE 1 (Root)", td->name);

        assert(preamble);

        for(edx = (ctx->step >> 1); IN_ROOT_GROUP_PRED(edx);
            edx++, ctx->step = (ctx->step & ~1) + 2) {
            asn_TYPE_member_t *elm = &td->elements[edx];

            ASN_DEBUG("Decoding %s->%s", td->name, elm->name);

            assert(!IN_EXTENSION_GROUP(specs, edx));

            if(ctx->step & 1) {
                goto microphase2_decode_continues;
            }


            if(elm->optional) {
                int32_t present = asn_get_few_bits(preamble, 1);
                if(present < 0) {
                    ASN_DEBUG("Presence map ended prematurely: %d", present);
                    RETURN(RC_FAIL);
                } else if(present == 0) {
                    if(elm->default_value_set
                       && !(elm->flags & ATF_OPEN_TYPE)) {
                        /* Fill-in DEFAULT */
                        void *tmp;
                        if(elm->default_value_set(
                               element_ptrptr(st, elm, &tmp))) {
                            RETURN(RC_FAIL);
                        }
                    }
                    /* The member is not present. */
                    continue;
                }
                /* Present OPTIONAL or DEFAULT component. */
            }

            /*
             * MICROPHASE 2: Invoke the member-specific decoder.
             */
            ctx->step |= 1; /* Confirm entering next microphase */
        microphase2_decode_continues:
            if(elm->flags & ATF_OPEN_TYPE) {
                /* Set it aside (a length-prefixed encoding), to decode it
                 * after the members its type depends on. */
                ssize_t skipped = oer_open_type_skip(ptr, size);
                if(skipped < 0) RETURN(RC_FAIL);
                if(skipped == 0) RETURN(RC_WMORE);
                if(!pend) {
                    pend = (SEQUENCE__open_t *)CALLOC(td->elements_count,
                                                      sizeof(pend[0]));
                    if(!pend) RETURN(RC_FAIL);
                }
                pend[npend].edx = edx;
                pend[npend].ext = 0;
                pend[npend].ptr = ptr;
                pend[npend].size = (size_t)skipped;
                npend++;
                ADVANCE((size_t)skipped);
                continue;
            } else {
                void *save_memb_ptr; /* Temporary reference. */
                void **memb_ptr2;  /* Pointer to a pointer to a memmber */

                memb_ptr2 = element_ptrptr(st, elm, &save_memb_ptr);

                if(SEQUENCE_outer_ref_set(elm, memb_ptr2, st)) RETURN(RC_FAIL);
                SEQUENCE_outer_late_mark(elm, memb_ptr2);
                if(!elm->type->op->oer_decoder) RETURN(RC_FAIL);
                rval = elm->type->op->oer_decoder(
                    opt_codec_ctx, elm->type,
                    elm->encoding_constraints.oer_constraints, memb_ptr2, ptr,
                    size);
                if(rval.code == RC_OK && (elm->flags & ATF_OUTER_LATE)) {
                    /* Its open types were skipped: decode it again when
                     * the id is in */
                    if(!pend) {
                        pend = (SEQUENCE__open_t *)CALLOC(td->elements_count,
                                                          sizeof(pend[0]));
                        if(!pend) RETURN(RC_FAIL);
                    }
                    pend[npend].edx = edx;
                    pend[npend].ext = 3;
                    pend[npend].ptr = ptr;
                    pend[npend].size = rval.consumed;
                    npend++;
                }
            }
            switch(rval.code) {
            case RC_OK:
                ADVANCE(rval.consumed);
                break;
            case RC_WMORE:
                ASN_DEBUG("More bytes needed at element %s \"%s\"", td->name,
                          elm->name);
                ADVANCE(rval.consumed);
                RETURN(RC_WMORE);
            case RC_FAIL:
                ASN_DEBUG("Decoding failed at element %s \"%s\"", td->name,
                          elm->name);
                RETURN(RC_FAIL);
            }
        } /* for(all root members) */

    }
        NEXT_PHASE(ctx);
        /* FALL THROUGH */
    case 2:
        assert(ctx->ptr);
        {
        /* Cleanup preamble. */
        asn_bit_data_t *preamble = ctx->ptr;
        asn_bit_data_t *extadds;
        int has_extensions_bit = (specs->first_extension >= 0);
        /* X.696 16.2.2: the extension bit is bit 8 of the first octet of
         * the preamble. Reading the presence bits after it moved ->buffer
         * past whole octets; go back to the first one. */
        int extensions_present =
            has_extensions_bit
            && (preamble->buffer == NULL
                || (preamble->buffer[-(ptrdiff_t)((has_extensions_bit
                                                   + preamble->moved
                                                   - preamble->nboff) >> 3)]
                    & 0x80));
        uint8_t unused_bits;
        size_t len = 0;
        ssize_t len_len;

        ASN_DEBUG("OER SEQUENCE %s Decoding PHASE 2", td->name);

        preamble->buffer = 0; /* Will do extensions_present==1 next time. */

        if(!extensions_present) {
            if(has_extensions_bit) {
                /*
                 * No extension additions are present: fill in the DEFAULT of
                 * each pointer addition, as phase 3 does for an absent one.
                 * A by-value addition can only be a DEFAULT 0 scalar and the
                 * decoder's struct is zero-initialised, so it is already set.
                 */
                size_t edx;
                for(edx = (size_t)specs->first_extension;
                    edx < td->elements_count; edx++) {
                    asn_TYPE_member_t *elm = &td->elements[edx];
                    void **memb_ptr2;

                    if(!elm->default_value_set
                       || (elm->flags & ATF_OPEN_TYPE))
                        continue;
                    if(!(elm->flags & ATF_POINTER)) continue;
                    memb_ptr2 = (void **)((char *)st + elm->memb_offset);
                    if(*memb_ptr2) continue;
                    if(elm->default_value_set(memb_ptr2)) {
                        RETURN(RC_FAIL);
                    }
                }
            }
            ctx->phase = 10;
            SEQUENCE__OK();
        }

        /*
         * X.696 (08/2015) #16.1 (c), #16.4
         * Read in the extension addition presence bitmap.
         */

        len_len = oer_fetch_length(ptr, size, &len);
        if(len_len < 0) {
            RETURN(RC_FAIL);
        } else if(len_len == 0) {
            RETURN(RC_WMORE);
        }

        if(len == 0) {
            /* 16.4.1-2 */
            RETURN(RC_FAIL);
        } else if(len > size - len_len) {
            /*
             * Consume nothing until the whole bitmap is there: a resumed
             * call reads the length determinant again.
             */
            RETURN(RC_WMORE);
        }
        ADVANCE(len_len);

        /* Account for unused bits */
        unused_bits = 0x7 & *(const uint8_t *)ptr;
        ADVANCE(1);
        len--;
        if(unused_bits && len == 0) {
            RETURN(RC_FAIL);
        }

        /* Get the extensions map */
        extadds = asn_bit_data_new_contiguous(ptr, len * 8 - unused_bits);
        if(!extadds) {
            RETURN(RC_FAIL);
        }
        FREEMEM(preamble);
        ctx->ptr = extadds;
        ADVANCE(len);
    }
        NEXT_PHASE(ctx);
        ctx->step =
            (specs->first_extension < 0 ? td->elements_count
                                        : (size_t)specs->first_extension);
        /* Fall through */
    case 3:
        ASN_DEBUG("OER SEQUENCE %s Decoding PHASE 3 (Extensions)", td->name);
        for(; ctx->step < (signed)td->elements_count; ctx->step++) {
            asn_bit_data_t *extadds = ctx->ptr;
            size_t edx = ctx->step;
            asn_TYPE_member_t *elm = &td->elements[edx];
            void *tmp_memb_ptr;
            void **memb_ptr2 = element_ptrptr(st, elm, &tmp_memb_ptr);

            switch(asn_get_few_bits(extadds, 1)) {
            case -1:
                /*
                 * Not every one of our extensions is known to the remote side.
                 * Continue filling in their defaults though.
                 */
                /* Fall through */
            case 0:
                /* Fill-in DEFAULT */
                if(elm->default_value_set && !(elm->flags & ATF_OPEN_TYPE)
                   && elm->default_value_set(memb_ptr2)) {
                    RETURN(RC_FAIL);
                }
                continue;
            case 1: {
                ssize_t ot_size;
                if((elm->flags & ATF_EXTENSION_GROUP)
                   && SEQUENCE_group_needs_outer(elm)) {
                    /* A component of the group is typed by one outside it
                     * (X.682 10.10): decode the group after the other
                     * members (the identifier may follow it). */
                    ssize_t skipped = oer_open_type_skip(ptr, size);
                    if(skipped < 0) RETURN(RC_FAIL);
                    if(skipped == 0) {
                        asn_get_undo(extadds, 1);
                        RETURN(RC_WMORE);
                    }
                    if(!pend) {
                        pend = (SEQUENCE__open_t *)CALLOC(td->elements_count,
                                                          sizeof(pend[0]));
                        if(!pend) RETURN(RC_FAIL);
                    }
                    pend[npend].edx = edx;
                    pend[npend].ext = 2;
                    pend[npend].ptr = ptr;
                    pend[npend].size = (size_t)skipped;
                    npend++;
                    ADVANCE((size_t)skipped);
                    break;
                }
                if(elm->flags & ATF_OPEN_TYPE) {
                    /* Set it aside, to decode it after the members its type
                     * depends on (any of them may follow it). */
                    ssize_t skipped = oer_open_type_skip(ptr, size);
                    if(skipped < 0) RETURN(RC_FAIL);
                    if(skipped == 0) {
                        asn_get_undo(extadds, 1);
                        RETURN(RC_WMORE);
                    }
                    if(!pend) {
                        pend = (SEQUENCE__open_t *)CALLOC(td->elements_count,
                                                          sizeof(pend[0]));
                        if(!pend) RETURN(RC_FAIL);
                    }
                    pend[npend].edx = edx;
                    pend[npend].ext = 1;
                    pend[npend].ptr = ptr;
                    pend[npend].size = (size_t)skipped;
                    npend++;
                    ADVANCE((size_t)skipped);
                    break;
                }
                /* Read OER open type */
                void *shell = 0; /* the member's structure before the call */
                if(SEQUENCE_outer_ref_set(elm, memb_ptr2, st))
                    RETURN(RC_FAIL);
                if(elm->flags & ATF_POINTER) shell = *memb_ptr2;
                if((elm->flags & ATF_OUTER_LATE)
                   && !(elm->flags & ATF_EXTENSION_GROUP)) {
                    /* Its open types are skipped, it is decoded again when
                     * the id is in */
                    if(!pend) {
                        pend = (SEQUENCE__open_t *)CALLOC(td->elements_count,
                                                          sizeof(pend[0]));
                        if(!pend) RETURN(RC_FAIL);
                    }
                    SEQUENCE_outer_late_mark(elm, memb_ptr2);
                }
                ot_size =
                    oer_open_type_get(opt_codec_ctx, elm->type,
                                      elm->encoding_constraints.oer_constraints,
                                      memb_ptr2, ptr, size);
                assert(ot_size <= (ssize_t)size);
                if(ot_size > 0) {
                    if((elm->flags & ATF_OUTER_LATE)
                       && !(elm->flags & ATF_EXTENSION_GROUP)) {
                        pend[npend].edx = edx;
                        pend[npend].ext = 4;
                        pend[npend].ptr = ptr;
                        pend[npend].size = (size_t)ot_size;
                        npend++;
                    }
                    ADVANCE(ot_size);
                } else if(ot_size < 0) {
                    /* If its decoder ran, it emptied the structure and
                     * dropped the pointer: the block is left to us.
                     * Otherwise the member keeps it. */
                    if(!*memb_ptr2) {
                        FREEMEM(shell);
                        shell = 0;
                    }
                    RETURN(RC_FAIL);
                } else {
                    /* Roll back open type parsing */
                    asn_get_undo(extadds, 1);
                    RETURN(RC_WMORE);
                }
                break;
            }
            default:
                RETURN(RC_FAIL);
            }
        }

        NEXT_PHASE(ctx);
        /* Fall through */
    case 4:
        ASN_DEBUG("OER SEQUENCE %s Decoding PHASE 4", td->name);
        /* Read in the rest of Open Types while ignoring them */
        for(;;) {
            asn_bit_data_t *extadds = ctx->ptr;
            switch(asn_get_few_bits(extadds, 1)) {
            case 0:
                continue;
            case 1: {
                ssize_t skipped = oer_open_type_skip(ptr, size);
                if(skipped > 0) {
                    ADVANCE(skipped);
                } else if(skipped < 0) {
                    RETURN(RC_FAIL);
                } else {
                    asn_get_undo(extadds, 1);
                    RETURN(RC_WMORE);
                }
                continue;
            }
            case -1:
                /* No more Open Type encoded components */
                break;
            default:
                RETURN(RC_FAIL);
            }
            break;
        }
    }

    SEQUENCE__OK();
}

/*
 * A SEQUENCE with an open type member is decoded from the beginning whenever
 * more data is needed (consumed is 0): the encodings set aside point into
 * the input of one call.
 */
asn_dec_rval_t
SEQUENCE_decode_oer(const asn_codec_ctx_t *opt_codec_ctx,
                    const asn_TYPE_descriptor_t *td,
                    const asn_oer_constraints_t *constraints, void **struct_ptr,
                    const void *ptr, size_t size) {
    struct asn__oer_budget_s *budget =
        opt_codec_ctx ? opt_codec_ctx->oer_budget : 0;
    const size_t used = budget ? budget->used : 0;
    asn_dec_rval_t rval = SEQUENCE__decode_oer(opt_codec_ctx, td, constraints,
                                               struct_ptr, ptr, size);
    if(rval.code == RC_WMORE && *struct_ptr && SEQUENCE__has_open(td)) {
        SEQUENCE_free(td, *struct_ptr, ASFM_FREE_UNDERLYING_AND_RESET);
        rval.consumed = 0;
        /* What has been given up is not counted */
        if(budget) budget->used = used;
    }
    return rval;
}

/*
 * Encode as Canonical OER.
 */
asn_enc_rval_t
SEQUENCE_encode_oer(const asn_TYPE_descriptor_t *td,
                    const asn_oer_constraints_t *constraints, const void *sptr,
                    asn_app_consume_bytes_f *cb, void *app_key) {
    const asn_SEQUENCE_specifics_t *specs = (const asn_SEQUENCE_specifics_t *)td->specifics;
    size_t computed_size = 0;
    int has_extensions_bit = (specs->first_extension >= 0);
    size_t preamble_bits = (has_extensions_bit + specs->roms_count);
    uint32_t has_extensions = 0;
    size_t edx;
    int ret;

    (void)constraints;

    if(preamble_bits) {
        asn_bit_outp_t preamble;

        memset(&preamble, 0, sizeof(preamble));
        preamble.output = cb;
        preamble.op_key = app_key;

        if(has_extensions_bit) {
            for(edx = specs->first_extension; edx < td->elements_count; edx++) {
                asn_TYPE_member_t *elm = &td->elements[edx];
                const void *memb_ptr = element_ptr(sptr, elm);
                if(memb_ptr) {
                    if(SEQUENCE_member_is_default(td, sptr, elm, memb_ptr)) {
                        /* Do not encode default values in extensions */
                    } else {
                        has_extensions = 1;
                        break;
                    }
                }
            }
            ret = asn_put_few_bits(&preamble, has_extensions, 1);
            if(ret < 0) {
                ASN__ENCODE_FAILED;
            }
        }

        /*
         * Encode optional components bitmap.
         */
        if(specs->roms_count) {
            FOR_IN_ROOT_GROUP(edx) {
                asn_TYPE_member_t *elm = &td->elements[edx];

                if(IN_EXTENSION_GROUP(specs, edx)) break;

                if(elm->optional) {
                    const void *memb_ptr = element_ptr(sptr, elm);
                    uint32_t has_component = memb_ptr != NULL;
                    if(has_component
                       && SEQUENCE_IS_DEFAULT(td, sptr, elm, memb_ptr)) {
                        has_component = 0;
                    }
                    ret = asn_put_few_bits(&preamble, has_component, 1);
                    if(ret < 0) {
                        ASN__ENCODE_FAILED;
                    }
                }
            }
        }

        if(asn_put_aligned_flush(&preamble) < 0) {
            ASN__ENCODE_FAILED;
        }
        computed_size += preamble.flushed_bytes;
    }   /* if(preamble_bits) */

    /*
     * Put root components and extensions root.
     */
    for(edx = 0; edx < td->elements_count; edx++) {
        asn_TYPE_member_t *elm = &td->elements[edx];
        asn_enc_rval_t er = {0,0,0};
        const void *memb_ptr;

        if(IN_EXTENSION_GROUP(specs, edx)) break;

        memb_ptr = element_ptr(sptr, elm);
        if(memb_ptr) {
            if(SEQUENCE_IS_DEFAULT(td, sptr, elm, memb_ptr)) {
                /* Skip default values in encoding */
                continue;
            }
        } else {
            if(elm->optional) continue;
            /* Mandatory element is missing */
            ASN__ENCODE_FAILED;
        }
        if(!elm->type->op->oer_encoder) {
            ASN_DEBUG("OER encoder is not defined for type %s", elm->type->name);
            ASN__ENCODE_FAILED;
        }
        {
            void *copy;
            const void *memb =
                SEQUENCE_ENCODED(elm, memb_ptr, sptr, &copy);
            if(!memb) ASN__ENCODE_FAILED;
            er = elm->type->op->oer_encoder(
                elm->type, elm->encoding_constraints.oer_constraints, memb, cb,
                app_key);
            if(copy) FREEMEM(copy);
        }
        if(er.encoded == -1) {
            ASN_DEBUG("... while encoding %s member \"%s\"\n", td->name,
                      elm->name);
            return er;
        }
        computed_size += er.encoded;
    }

    /*
     * Before encode extensions, encode extensions additions presense bitmap
     # X.696 (08/2015) #16.4.
     */
    if(has_extensions) {
        asn_bit_outp_t extadds;

        size_t aoms_length_bits = specs->aoms_count;
        size_t aoms_length_bytes = (7 + aoms_length_bits) >> 3;
        uint8_t unused_bits = 0x07 & (8 - (aoms_length_bits & 0x07));
        ssize_t length_len;

        /*
         * X.696 8.6, 16.4.1: the length determinant of the initial octet and
         * the bitmap. One octet up to 127 (1008 additions), the long form
         * above.
         */
        length_len = oer_serialize_length(1 + aoms_length_bytes, cb, app_key);
        if(length_len < 0) ASN__ENCODE_FAILED;
        computed_size += length_len;

        memset(&extadds, 0, sizeof(extadds));
        extadds.output = cb;
        extadds.op_key = app_key;

        /* Number of unused bytes, #16.4.2 */
        ret = asn_put_few_bits(&extadds, unused_bits, 8);
        if(ret < 0) ASN__ENCODE_FAILED;

        /* Encode presence bitmap #16.4.3 */
        for(edx = specs->first_extension; edx < td->elements_count; edx++) {
            asn_TYPE_member_t *elm = &td->elements[edx];
            const void *memb_ptr = element_ptr(sptr, elm);
            if(memb_ptr && SEQUENCE_member_is_default(td, sptr, elm, memb_ptr)) {
                memb_ptr = 0;   /* Do not encode default value. */
            }
            ret |= asn_put_few_bits(&extadds, memb_ptr ? 1 : 0, 1);
        }
        if(ret < 0) ASN__ENCODE_FAILED;

        if(asn_put_aligned_flush(&extadds) < 0) ASN__ENCODE_FAILED;
        computed_size += extadds.flushed_bytes;

        /* Now, encode extensions */
        for(edx = specs->first_extension; edx < td->elements_count; edx++) {
            asn_TYPE_member_t *elm = &td->elements[edx];
            const void *memb_ptr = element_ptr(sptr, elm);

            if(memb_ptr) {
                if(SEQUENCE_member_is_default(td, sptr, elm, memb_ptr)) {
                    /* Do not encode default value. */
                } else {
                    void *copy;
                    const void *memb =
                        SEQUENCE_ENCODED(elm, memb_ptr, sptr, &copy);
                    ssize_t wrote = memb ? oer_open_type_put(
                        elm->type, elm->encoding_constraints.oer_constraints,
                        memb, cb, app_key) : -1;
                    if(copy) FREEMEM(copy);
                    if(wrote == -1) {
                        ASN__ENCODE_FAILED;
                    }
                    computed_size += wrote;
                }
            } else if(!elm->optional) {
                ASN__ENCODE_FAILED;
            }
        }
    }   /* if(has_extensions) */


    {
        asn_enc_rval_t er = {0, 0, 0};
        er.encoded = computed_size;
        ASN__ENCODED_OK(er);
    }
}

#endif  /* ASN_DISABLE_OER_SUPPORT */
