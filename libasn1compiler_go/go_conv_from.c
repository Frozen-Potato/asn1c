/*
 * go_conv_from.c — the `_from_tree` emission (tree -> Flat).
 *
 * Mirror of go_conv_to.c: the same IR walk, the same accessors, the same
 * node-kind dispatch; every output allocation goes through
 * `asn1cgo_arena_alloc` (the from_tree allocation rule: "every output allocation is
 * asn1cgo_arena_alloc; buffers are copied — never aliased; lists:
 * count = list.count, items = arena_alloc(count * sizeof), loop; CHOICE:
 * switch on in->present, convert only the selected alternative; INTEGER_t
 * via asn_INTEGER2umax/asn_INTEGER2imax with E_INTERNAL on failure").
 *
 * The entry signature carries the arena: the emitted function form is
 *   int <X>_from_tree(asn1cgo_arena *ar, const <X>_t *in, <X>_flat *out,
 *                     asn1cgo_err *err);
 * The arena accessor prefix `ar` threads through every emitter below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>

#include "asn1c_internal.h"     /* arg_t (required before asn1c_misc.h) */
#include "asn1c_misc.h"         /* asn1c_prefix (per-spec prefix) */

#include "go_conv.h"
#include "go_conv_internal.h"

/* The IR surface (go_flat.c, post-walk contract) is declared in go_conv.h
 * (the flat_type and flat_member prototypes; go_conv_internal.h includes it). */

/* go_conv_to.c's shared per-node pieces this mirror needs. */
extern int go_conv_is_scc(const void *t);

static char *
ir_resolve2(const char *ref) {
    return (char *)go_conv_ir_ref_resolve(ref);
}

/* the Flat-side scalar ctype of a prim token (mirrors the Flat member). */
static const char *
flat_scalar(const char *prim) {
    if(!prim) return "int64_t";
    if(strcmp(prim, "double") == 0) return "double";
    if(strcmp(prim, "float") == 0) return "float";
    if(strcmp(prim, "uint64_t") == 0) return "uint64_t";
    if(strcmp(prim, "int32_t") == 0) return "int32_t";
    if(strcmp(prim, "_bool32") == 0) return "int32_t";
    if(strcmp(prim, "_null32") == 0) return "int32_t";
    return "int64_t";
}

/* ---------------------------------------------------------------------------
 * Member arms (from_tree): in_acc/out_acc are full accessors.
 *
 * Receiver contract — one comment per arm kind, stated once
 * here for this family): every receiver operand the arms emit is an LVALUE
 * ACCESS expression; address-of (&) attaches at CALL BOUNDARIES only (the
 * child converter's by-value args, "ar, &in->tok, &out->tok, err").
 * Pointer-slot members (stars=1) receive/emit the pointer VALUE (arena-
 * allocated) — never &-of-pointer. Tree-side reads deref in (const
 * <T>_t *in); Flat-side writes store through out.
 * ------------------------------------------------------------------------- */
static char *struct_members_from(void *t, const char *in_acc,
                                 const char *out_acc);
static char *ioc_node_from_body(void *t);

/* OBJECT IDENTIFIER / RELATIVE-OID (strz 2 / 3): the tree slot's contents
 * octets become the little-endian arcs of the Flat bytes record, through the
 * asn1cgo_oid_get helper of the converter preamble. in_ptr is a pointer to
 * the tree OBJECT_IDENTIFIER_t, out_rec a pointer to the Flat record; larg /
 * marg are the (already quoted, or NULL) label arguments of asn1cgo_fail. */
static int
strz_oid(int strz) { return strz == 2 || strz == 3; }

static char *
oid_get_blk(const char *ind, int strz, const char *in_ptr, const char *out_rec,
            const char *larg, const char *marg) {
    return go_cfmt("%s{\n%s    int orc = asn1cgo_oid_get(ar, (const void *)(%s), %s, %d);\n"
                "%s    if (orc == -2) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, %s, %s, NULL);\n"
                "%s    if (orc) return asn1cgo_fail(err, ASN1CGO_E_DECODE, %s, %s, \"%s contents are not a valid arc encoding\");\n%s}\n",
                ind, ind, in_ptr, out_rec, strz == 3,
                ind, larg, marg,
                ind, larg, marg, strz == 3 ? "RELATIVE-OID" : "OBJECT IDENTIFIER", ind);
}

/* An open value kept as its encoding: OPEN_TYPE_raw_t {codec; raw} to
 * {int64 codec; bytes raw}. stars: in_acc and out_acc are the pointers of an
 * OPTIONAL member. fail: the two name arguments of asn1cgo_fail(). */
static char *
raw_from(int stars, const char *in_acc, const char *out_acc,
         const char *fail) {
    char *in = go_cfmt("%s%s", stars ? "" : "&", in_acc);
    char *head = stars
        ? go_cfmt("    if (%s) {\n"
                  "        asn1cgo_raw_flat *rf = asn1cgo_arena_alloc(ar, sizeof(*rf), _Alignof(asn1cgo_raw_flat));\n"
                  "        if (!rf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, %s, NULL);\n"
                  "        %s = rf;\n", in_acc, fail, out_acc)
        : go_cfmt("    {\n        asn1cgo_raw_flat *rf = &%s;\n", out_acc);
    char *tail = stars ? go_cfmt("    } else %s = NULL;\n", out_acc)
                       : go_cstrdup("    }\n");
    char *s = go_cfmt(
        "%s"
        "        const OPEN_TYPE_raw_t *rv = (const OPEN_TYPE_raw_t *)(%s);\n"
        "        rf->codec = (int64_t)rv->codec;\n"
        "        rf->raw.len = (size_t)rv->raw.size;\n"
        "        rf->raw.buf = NULL;\n"
        "        if (rf->raw.len) {\n"
        "            rf->raw.buf = (uint8_t *)asn1cgo_arena_alloc(ar, rf->raw.len, 1);\n"
        "            if (!rf->raw.buf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, %s, NULL);\n"
        "            memcpy(rf->raw.buf, rv->raw.buf, rf->raw.len);\n"
        "        }\n"
        "%s", head, in, fail, tail);
    free(in); free(head); free(tail);
    return s;
}

static char *
arm_prim_from(void *t, void *m, const char *in_acc, const char *out_acc) {
    const char *prim = go_flat_ir_member_prim(m);
    char *mlab = go_conv_member_label(m);   /* display label (fail args;
                                          * token accessors go through
                                          * in_acc/out_acc — no tok needed) */
    int stars = go_flat_ir_member_stars(m);
    char *label = go_conv_type_label(t);   /* display label */
    char *s = go_cstrdup("");
    if(go_flat_ir_member_wide(m) && prim
       && (strcmp(prim, "uint64_t") == 0 || strcmp(prim, "int64_t") == 0
           || strcmp(prim, "int32_t") == 0)) {
        /* INTEGER_t/ENUMERATED_t-backed wide member: read through the INTEGER2[iu]max verb. */
        int u = strcmp(prim, "uint64_t") == 0;
        const char *fn = u ? "asn_INTEGER2umax" : "asn_INTEGER2imax";
        const char *vt = u ? "uintmax_t" : "intmax_t";
        const char *ft = strcmp(prim, "int32_t") == 0 ? "int32_t"
                       : (u ? "uint64_t" : "int64_t");
        if(stars) {
            { char *_cf = go_cfmt("    if (%s) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        %s v;\n", vt); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (%s((const INTEGER_t *)%s, &v) != 0)\n", fn, in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_INTERNAL, \"%s\", \"%s\", \"%s failed\");\n", label, mlab, fn); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        %s = (%s *)asn1cgo_arena_alloc(ar, sizeof(*%s), _Alignof(%s));\n", out_acc, ft, out_acc, ft); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_acc, label, mlab); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        *%s = (%s)v;\n    } else %s = NULL;\n", out_acc, ft, out_acc); s = go_ca(s, _cf); free(_cf); }
        } else {
            { char *_cf = go_cfmt("    {\n        %s v;\n", vt); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (%s((const INTEGER_t *)&%s, &v) != 0)\n", fn, in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_INTERNAL, \"%s\", \"%s\", \"%s failed\");\n", label, mlab, fn); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        %s = (%s)v;\n    }\n", out_acc, ft); s = go_ca(s, _cf); free(_cf); }
        }
        free(mlab); free(label);
        return s;
    }
    if(stars) {
        /* OPTIONAL OCTET/BIT STRING member (the pointer bytes slot):
         * arena-alloc the bytes/bits Flat, copy; NULL = absent. */
        if(prim && strcmp(prim, "asn1cgo_raw_flat") == 0) {
            char *fa = go_cfmt("\"%s\", \"%s\"", label, mlab);
            char *_cf = raw_from(1, in_acc, out_acc, fa);
            s = go_ca(s, _cf); free(_cf); free(fa);
        } else if(prim && strcmp(prim, "asn1cgo_bytes_flat") == 0) {
            { char *_cf = go_cfmt("    if (%s) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        asn1cgo_bytes_flat *b = asn1cgo_arena_alloc(ar, sizeof(*b), _Alignof(asn1cgo_bytes_flat));\n"); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (!b) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
            if(strz_oid(go_flat_ir_member_strz(m))) {
                char *la = go_cfmt("\"%s\"", label), *ma = go_cfmt("\"%s\"", mlab);
                char *_cf = oid_get_blk("        ", go_flat_ir_member_strz(m), in_acc, "b", la, ma);
                s = go_ca(s, _cf); free(_cf); free(la); free(ma);
                { char *_cf2 = go_cfmt("        %s = b;\n    } else {\n        %s = NULL;\n    }\n", out_acc, out_acc); s = go_ca(s, _cf2); free(_cf2); }
            } else {
            { char *_cf = go_cfmt("        b->len = (size_t)%s->size;\n", in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (%s->size) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("            b->buf = (uint8_t *)asn1cgo_arena_alloc(ar, (size_t)%s->size, 8);\n", in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("            if (!b->buf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("            memcpy(b->buf, %s->buf, (size_t)%s->size);\n", in_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        }\n        %s = b;\n    } else {\n        %s = NULL;\n    }\n", out_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
            }
        } else if(prim && strcmp(prim, "asn1cgo_bits_flat") == 0) {
            { char *_cf = go_cfmt("    if (%s) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        asn1cgo_bits_flat *b = asn1cgo_arena_alloc(ar, sizeof(*b), _Alignof(asn1cgo_bits_flat));\n"); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (!b) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        b->len = (size_t)%s->size; b->bits_unused = (int32_t)%s->bits_unused;\n", in_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (%s->size) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("            b->buf = (uint8_t *)asn1cgo_arena_alloc(ar, (size_t)%s->size, 8);\n", in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("            if (!b->buf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("            memcpy(b->buf, %s->buf, (size_t)%s->size);\n", in_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        }\n        %s = b;\n    } else {\n        %s = NULL;\n    }\n", out_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
        } else if(prim && strcmp(prim, "uint64_t") == 0) {
            { char *_cf = go_cfmt("    if (%s) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        %s = (uint64_t *)asn1cgo_arena_alloc(ar, sizeof(*%s), _Alignof(uint64_t));\n", out_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_acc, label, mlab); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        *%s = (uint64_t)*%s;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("    } else %s = NULL;\n", out_acc); s = go_ca(s, _cf); free(_cf); }
        } else {
            const char *ft = flat_scalar(prim);
            { char *_cf = go_cfmt("    if (%s) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        %s = (%s *)asn1cgo_arena_alloc(ar, sizeof(*%s), _Alignof(%s));\n", out_acc, ft, out_acc, ft); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_acc, label, mlab); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        *%s = (%s)*%s;\n", out_acc, ft, in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("    } else %s = NULL;\n", out_acc); s = go_ca(s, _cf); free(_cf); }
        }
        free(mlab); free(label);
        return s;
    }
    if(prim && strcmp(prim, "asn1cgo_bytes_flat") == 0 && strz_oid(go_flat_ir_member_strz(m))) {
        char *la = go_cfmt("\"%s\"", label), *ma = go_cfmt("\"%s\"", mlab);
        char *ip = go_cfmt("&%s", in_acc), *op = go_cfmt("&%s", out_acc);
        char *_cf = oid_get_blk("    ", go_flat_ir_member_strz(m), ip, op, la, ma);
        s = go_ca(s, _cf); free(_cf); free(la); free(ma); free(ip); free(op);
    } else if(prim && strcmp(prim, "asn1cgo_bytes_flat") == 0) {
        { char *_cf = go_cfmt("    %s.len = (size_t)%s.size;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("    if (%s.len) {\n", out_acc); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        %s.buf = (uint8_t *)asn1cgo_arena_alloc(ar, %s.len, 1);\n", out_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        if (!%s.buf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_acc, label, mlab); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        memcpy(%s.buf, %s.buf, %s.len);\n", out_acc, in_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
        s = go_ca(s, "    } else {\n");
        { char *_cf = go_cfmt("        %s.buf = NULL;\n", out_acc); s = go_ca(s, _cf); free(_cf); }
        s = go_ca(s, "    }\n");
    } else if(prim && strcmp(prim, "asn1cgo_cu_flat") == 0) {
        /* the Unknown alternative of a CHOICE (-fopen-type-unknown): {int64
         * codec; int64 index; bytes raw} from CHOICE_unknown_t {asn_int_t
         * codec; asn_int_t index; OCTET_STRING_t raw} */
        { char *_cf = go_cfmt("    %s.codec = (int64_t)%s.codec;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("    %s.index = (int64_t)%s.index;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("    %s.raw.len = (size_t)%s.raw.size;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("    if (%s.raw.len) {\n", out_acc); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        %s.raw.buf = (uint8_t *)asn1cgo_arena_alloc(ar, %s.raw.len, 1);\n", out_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        if (!%s.raw.buf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_acc, label, mlab); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        memcpy(%s.raw.buf, %s.raw.buf, %s.raw.len);\n", out_acc, in_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
        s = go_ca(s, "    } else {\n");
        { char *_cf = go_cfmt("        %s.raw.buf = NULL;\n", out_acc); s = go_ca(s, _cf); free(_cf); }
        s = go_ca(s, "    }\n");
    } else if(prim && strcmp(prim, "asn1cgo_raw_flat") == 0) {
        /* the Unknown alternative (-fopen-type-unknown): {int64 codec;
         * bytes raw} from OPEN_TYPE_raw_t {asn_int_t codec; OCTET_STRING_t raw} */
        { char *_cf = go_cfmt("    %s.codec = (int64_t)%s.codec;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("    %s.raw.len = (size_t)%s.raw.size;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("    if (%s.raw.len) {\n", out_acc); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        %s.raw.buf = (uint8_t *)asn1cgo_arena_alloc(ar, %s.raw.len, 1);\n", out_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        if (!%s.raw.buf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_acc, label, mlab); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        memcpy(%s.raw.buf, %s.raw.buf, %s.raw.len);\n", out_acc, in_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
        s = go_ca(s, "    } else {\n");
        { char *_cf = go_cfmt("        %s.raw.buf = NULL;\n", out_acc); s = go_ca(s, _cf); free(_cf); }
        s = go_ca(s, "    }\n");
    } else if(prim && strcmp(prim, "asn1cgo_bits_flat") == 0) {
        { char *_cf = go_cfmt("    %s.len = (size_t)%s.size;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("    %s.bits_unused = (int32_t)%s.bits_unused;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("    if (%s.len) {\n", out_acc); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        %s.buf = (uint8_t *)asn1cgo_arena_alloc(ar, %s.len, 1);\n", out_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        if (!%s.buf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_acc, label, mlab); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        memcpy(%s.buf, %s.buf, %s.len);\n", out_acc, in_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
        s = go_ca(s, "    } else {\n");
        { char *_cf = go_cfmt("        %s.buf = NULL;\n", out_acc); s = go_ca(s, _cf); free(_cf); }
        s = go_ca(s, "    }\n");
    } else if(prim && strcmp(prim, "uint64_t") == 0) {
        { char *_cf = go_cfmt("    %s = (uint64_t)%s;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
    } else if(prim && strcmp(prim, "double") == 0) {
        { char *_cf = go_cfmt("    %s = (double)%s;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
    } else if(prim && strcmp(prim, "float") == 0) {
        { char *_cf = go_cfmt("    %s = (float)%s;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
    } else if(prim && strcmp(prim, "int32_t") == 0) {
        { char *_cf = go_cfmt("    %s = (int32_t)%s;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
    } else if(prim && strcmp(prim, "_bool32") == 0) {
        /* BOOLEAN Flat column is int32_t (0/1): canonicalize */
        { char *_cf = go_cfmt("    %s = %s ? 1 : 0;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
    } else {
        { char *_cf = go_cfmt("    %s = (int64_t)%s;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
    }
    free(mlab); free(label);
    return s;
}

static char *
arm_ref_from(void *t, void *m, const char *in_acc, const char *out_acc) {
    char *mlab = go_conv_member_label(m);   /* display label (fail args) */
    const char *ref = go_flat_ir_member_ref(m);
    int stars = go_flat_ir_member_stars(m);
    void *r = ir_resolve2(ref);
    char *label = go_conv_type_label(t);   /* display label */
    char *s = go_cstrdup("");
    if(!r) {
        fprintf(stderr, "asn1cgo: conv: unresolved ref %s at %s\n",
                ref ? ref : "?", label);
        conv_failed_set();
        free(mlab); free(label);
        return s;
    }
    char *rb = go_conv_tree_base(r);
    char *rflat = go_conv_flat_name(r);
    int guarded = go_conv_is_scc(t) && go_conv_is_scc(r);

    if(go_flat_ir_is_leaf(r)) {
        const char *prim = go_flat_ir_prim(r);
        if(go_conv_is_wide(go_flat_ir_cid(r))) {
            /* wide INTEGER ref (native Flat width); the verb, the temporary
             * and the flat slot type follow the referenced type's sign */
            int u = go_conv_wide_unsigned(r);
            const char *fn = u ? "asn_INTEGER2umax" : "asn_INTEGER2imax";
            const char *vt = u ? "uintmax_t" : "intmax_t";
            const char *ft = (prim && strcmp(prim, "int32_t") == 0) ? "int32_t"
                           : (u ? "uint64_t" : "int64_t");
            if(stars) {
                { char *_cf = go_cfmt("    if (%s) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        %s v;\n        %s *p;\n", vt, ft); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        if (%s((const INTEGER_t *)%s, &v) != 0)\n", fn, in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_INTERNAL, \"%s\", \"%s\", \"%s failed\");\n", label, mlab, fn); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        p = (%s *)asn1cgo_arena_alloc(ar, sizeof(*p), _Alignof(%s));\n", ft, ft); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        if (!p) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        *p = (%s)v;\n        %s = p;\n    } else {\n        %s = NULL;\n    }\n", ft, out_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
            } else {
                { char *_cf = go_cfmt("    {\n"); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        %s v = 0;\n", vt); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        if (%s((const INTEGER_t *)&%s, &v) != 0)\n", fn, in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_INTERNAL, \"%s\", \"%s\", \"%s failed\");\n", label, mlab, fn); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        %s = (%s)v;\n    }\n", out_acc, ft); s = go_ca(s, _cf); free(_cf); }
            }
        } else if(prim && strcmp(prim, "asn1cgo_raw_flat") == 0) {
            char *fa = go_cfmt("\"%s\", \"%s\"", label, mlab);
            char *_cf = raw_from(stars, in_acc, out_acc, fa);
            s = go_ca(s, _cf); free(_cf); free(fa);
        } else if(prim && strcmp(prim, "asn1cgo_bytes_flat") == 0) {
            if(stars) {
                { char *_cf = go_cfmt("    if (%s) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        asn1cgo_bytes_flat *b = asn1cgo_arena_alloc(ar, sizeof(*b), _Alignof(asn1cgo_bytes_flat));\n"); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        if (!b) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
                if(strz_oid(go_flat_ir_strz(r))) {
                    char *la = go_cfmt("\"%s\"", label), *ma = go_cfmt("\"%s\"", mlab);
                    char *_cf = oid_get_blk("        ", go_flat_ir_strz(r), in_acc, "b", la, ma);
                    s = go_ca(s, _cf); free(_cf); free(la); free(ma);
                    { char *_cf2 = go_cfmt("        %s = b;\n    } else {\n        %s = NULL;\n    }\n", out_acc, out_acc); s = go_ca(s, _cf2); free(_cf2); }
                } else {
                { char *_cf = go_cfmt("        b->len = (size_t)%s->size;\n", in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        if (%s->size) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("            b->buf = (uint8_t *)asn1cgo_arena_alloc(ar, (size_t)%s->size, 8);\n", in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("            if (!b->buf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("            memcpy(b->buf, %s->buf, (size_t)%s->size);\n", in_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        }\n        %s = b;\n    } else {\n        %s = NULL;\n    }\n", out_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
                }
            } else if(strz_oid(go_flat_ir_strz(r))) {
                char *la = go_cfmt("\"%s\"", label), *ma = go_cfmt("\"%s\"", mlab);
                char *ip = go_cfmt("&%s", in_acc), *op = go_cfmt("&%s", out_acc);
                char *_cf = oid_get_blk("    ", go_flat_ir_strz(r), ip, op, la, ma);
                s = go_ca(s, _cf); free(_cf); free(la); free(ma); free(ip); free(op);
            } else {
                { char *_cf = go_cfmt("    %s.len = (size_t)%s.size;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("    if (%s.len) {\n", out_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        %s.buf = (uint8_t *)asn1cgo_arena_alloc(ar, %s.len, 1);\n", out_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        if (!%s.buf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_acc, label, mlab); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        memcpy(%s.buf, %s.buf, %s.len);\n", out_acc, in_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("    } else {\n        %s.buf = NULL;\n    }\n", out_acc); s = go_ca(s, _cf); free(_cf); }
            }
        } else if(prim && strcmp(prim, "asn1cgo_bits_flat") == 0) {
            if(stars) {
                { char *_cf = go_cfmt("    if (%s) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        asn1cgo_bits_flat *b = asn1cgo_arena_alloc(ar, sizeof(*b), _Alignof(asn1cgo_bits_flat));\n"); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        if (!b) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        b->len = (size_t)%s->size; b->bits_unused = (int32_t)%s->bits_unused;\n", in_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        if (%s->size) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("            b->buf = (uint8_t *)asn1cgo_arena_alloc(ar, (size_t)%s->size, 8);\n", in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("            if (!b->buf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("            memcpy(b->buf, %s->buf, (size_t)%s->size);\n", in_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        }\n        %s = b;\n    } else {\n        %s = NULL;\n    }\n", out_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
            } else {
                { char *_cf = go_cfmt("    %s.len = (size_t)%s.size;\n    %s.bits_unused = (int32_t)%s.bits_unused;\n", out_acc, in_acc, out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("    if (%s.len) {\n", out_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        %s.buf = (uint8_t *)asn1cgo_arena_alloc(ar, %s.len, 1);\n", out_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        if (!%s.buf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_acc, label, mlab); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        memcpy(%s.buf, %s.buf, %s.len);\n", out_acc, in_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("    } else {\n        %s.buf = NULL;\n    }\n", out_acc); s = go_ca(s, _cf); free(_cf); }
            }
        } else {
            /* scalar leaf reference */
            const char *ft = flat_scalar(prim);
            if(stars) {
                { char *_cf = go_cfmt("    if (%s) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        %s = (%s *)asn1cgo_arena_alloc(ar, sizeof(*%s), _Alignof(%s));\n", out_acc, ft, out_acc, ft); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_acc, label, mlab); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        *%s = (%s)*%s;\n    } else %s = NULL;\n", out_acc, ft, in_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
            } else {
                { char *_cf = go_cfmt("    %s = (%s)%s;\n", out_acc, ft, in_acc); s = go_ca(s, _cf); free(_cf); }
            }
        }
        free(mlab); free(rb); free(rflat); free(label);
        return s;
    }

    /* constructed target: a NAMED SEQUENCE OF reference member delegates
     * to the named type's own converter (the from_tree mirror of the
     * nested-member
     * template — the reference names a top-level type assignment with its
     * own conv pair; to_tree deleted its inline twin already). The generic
     * child-call tail below handles it unchanged. */

    /* constructed target: child call (arena-threaded) */
    if(stars) {
        /* a member typed by a named instance (struct N1 *): see arm_ref_to */
        char *ic = go_flat_ir_member_c_alias(m) ? go_cfmt("(const %s_t *)%s", rb, in_acc) : go_cstrdup(in_acc);
        { char *_cf = go_cfmt("    if (%s) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        %s = (%s_flat *)asn1cgo_arena_alloc(ar, sizeof(*%s), _Alignof(%s_flat));\n", out_acc, rb, out_acc, rb); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_acc, label, mlab); s = go_ca(s, _cf); free(_cf); }
        if(guarded) {
            s = go_ca(s, "        if (++err->depth > ASN1CGO_MAX_DEPTH)\n");
            { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_DEPTH, \"%s\", \"%s\", \"depth > %%d\", ASN1CGO_MAX_DEPTH);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        int rc = %s_from_tree(ar, %s, %s, err);\n", rb, ic, out_acc); s = go_ca(s, _cf); free(_cf); }
            s = go_ca(s, "        err->depth--;\n");
            s = go_ca(s, "        if (rc) return err->code;\n");
        } else {
            { char *_cf = go_cfmt("        if (%s_from_tree(ar, %s, %s, err)) return err->code;\n", rb, ic, out_acc); s = go_ca(s, _cf); free(_cf); }
        }
        { char *_cf = go_cfmt("    } else %s = NULL;\n", out_acc); s = go_ca(s, _cf); free(_cf); }
        free(ic);
    } else {
        if(guarded) {
            s = go_ca(s, "    if (++err->depth > ASN1CGO_MAX_DEPTH)\n");
            { char *_cf = go_cfmt("        return asn1cgo_fail(err, ASN1CGO_E_DEPTH, \"%s\", \"%s\", \"depth > %%d\", ASN1CGO_MAX_DEPTH);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("    int rc = %s_from_tree(ar, &%s, &%s, err);\n", rb, in_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
            s = go_ca(s, "    err->depth--;\n");
            s = go_ca(s, "    if (rc) return err->code;\n");
        } else {
            { char *_cf = go_cfmt("    if (%s_from_tree(ar, &%s, &%s, err)) return err->code;\n", rb, in_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
        }
    }
    free(mlab); free(rb); free(rflat); free(label);
    return s;
}

/* ---------------------------------------------------------------------------
 * CHOICE switch (from_tree): switch on in-><sel>.present, convert ONLY the
 * selected alt into out-><sel>.<alt> (the from_tree CHOICE rule). The Flat
 * stores alts inline at
 * their own tokens (no choice union on the Flat side).
 * ------------------------------------------------------------------------- */
static char *choice_switch_from_deref(void *t, const char *in_sel,
                                      const char *out_sel, const char *deref);
static char *
choice_switch_from(void *t, const char *in_sel, const char *out_sel) {
    return choice_switch_from_deref(t, in_sel, out_sel, "->");
}

/* deref = the accessor suffix into the CHOICE holder: "." for an inline
 * (by-value) wrapper slot (the tree nests the wrapper by value),
 * "->" for the node level and a calloc'd/pointer slot. */
static char *
choice_switch_from_deref(void *t, const char *in_sel, const char *out_sel,
                         const char *deref) {
    char *label = go_conv_type_label(t);   /* display label */
    char *tb_ = go_conv_c_base(t);   /* prefixed base for the PR enum */
    char *prbase = go_cstrdup(tb_);
    char *s = go_cstrdup("");
    { char *_cf = go_cfmt("    %s%spresent = (int32_t)%s%spresent;\n", out_sel, deref, in_sel, deref); s = go_ca(s, _cf); free(_cf); }
    { char *_cf = go_cfmt("    switch (%s%spresent) {\n", in_sel, deref); s = go_ca(s, _cf); free(_cf); }
    int nm = go_flat_ir_members(t);
    for(int i = 0; i < nm; i++) {
        void *mtmp = go_flat_ir_member(t, i);
        const char *tok = go_flat_ir_member_token(mtmp);
        /* the C tree's name of the alt (differs from the Flat member token
         * only for an alt named `present`, see go_flat_last_member_tree_token) */
        const char *ttok = go_flat_ir_member_tree_token(mtmp);
        const char *utok = go_flat_ir_member_tree_member(mtmp);
        char *mlab = go_conv_member_label(mtmp);   /* display label */
        if(strcmp(tok, "present") == 0) { free(mlab); continue; }
        char *pr = go_cfmt("%s_PR_%s", prbase, ttok);
        int stars = go_flat_ir_member_stars(mtmp);
        /* NULL alt: no Flat slot; present set, nothing converted. */
        if(go_conv_is_null_alt(go_flat_ir_cid(t), tok)) {
            { char *_cf = go_cfmt("    case %s:\n", pr); s = go_ca(s, _cf); free(_cf); }
            s = go_ca(s, "        break;   /* NULL alt carries no slot */\n");
            free(pr); free(mlab);
            continue;
        }
        { char *_cf = go_cfmt("    case %s:\n", pr); s = go_ca(s, _cf); free(_cf); }
        if(go_flat_ir_member_is_prim(mtmp)) {
            const char *prim = go_flat_ir_member_prim(mtmp);
            void *rt = NULL; (void)rt;
            if(prim && (strcmp(prim, "asn1cgo_raw_flat") == 0
                        || strcmp(prim, "asn1cgo_cu_flat") == 0)) {
                /* the Unknown alternative (-fopen-type-unknown) */
                char *ia = go_cfmt("%s%schoice.%s", in_sel, deref, utok);
                char *oa = go_cfmt("%s%s%s", out_sel, deref, tok);
                char *body = arm_prim_from(t, mtmp, ia, oa);
                s = go_ca(s, body);
                free(body); free(ia); free(oa);
            } else if(stars && !(go_flat_ir_member_wide(mtmp) && prim
                      && (strcmp(prim, "uint64_t") == 0
                          || strcmp(prim, "int64_t") == 0
                          || strcmp(prim, "int32_t") == 0))) {
                /* a scalar alternative written with RepresentAsPointer: both
                 * the C union member and the Flat slot are pointers */
                char *ia = go_cfmt("%s%schoice.%s", in_sel, deref, utok);
                char *oa = go_cfmt("%s%s%s", out_sel, deref, tok);
                char *body;
                { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_INTERNAL, \"%s\", \"%s\", \"alt NULL\");\n", ia, label, mlab); s = go_ca(s, _cf); free(_cf); }
                body = arm_prim_from(t, mtmp, ia, oa);
                s = go_ca(s, body);
                free(body); free(ia); free(oa);
            } else if(prim && strcmp(prim, "asn1cgo_bytes_flat") == 0 && strz_oid(go_flat_ir_member_strz(mtmp))) {
                char *la = go_cfmt("\"%s\"", label), *ma = go_cfmt("\"%s\"", mlab);
                char *ip = go_cfmt("&%s%schoice.%s", in_sel, deref, utok);
                char *op = go_cfmt("&%s%s%s", out_sel, deref, tok);
                char *_cf = oid_get_blk("        ", go_flat_ir_member_strz(mtmp), ip, op, la, ma);
                s = go_ca(s, _cf); free(_cf); free(la); free(ma); free(ip); free(op);
            } else if(prim && strcmp(prim, "asn1cgo_bytes_flat") == 0) {
                { char *_cf = go_cfmt("        %s%s%s.len = (size_t)%s%schoice.%s.size;\n", out_sel, deref, tok, in_sel, deref, utok); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        if (%s%s%s.len) {\n", out_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("            %s%s%s.buf = (uint8_t *)asn1cgo_arena_alloc(ar, %s%s%s.len, 1);\n", out_sel, deref, tok, out_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("            if (!%s%s%s.buf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_sel, deref, tok, label, mlab); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("            memcpy(%s%s%s.buf, %s%schoice.%s.buf, %s%s%s.len);\n", out_sel, deref, tok, in_sel, deref, utok, out_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        } else {\n            %s%s%s.buf = NULL;\n        }\n", out_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
            } else if(prim && strcmp(prim, "asn1cgo_bits_flat") == 0) {
                { char *_cf = go_cfmt("        %s%s%s.len = (size_t)%s%schoice.%s.size;\n        %s%s%s.bits_unused = (int32_t)%s%schoice.%s.bits_unused;\n", out_sel, deref, tok, in_sel, deref, utok, out_sel, deref, tok, in_sel, deref, utok); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        if (%s%s%s.len) {\n", out_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("            %s%s%s.buf = (uint8_t *)asn1cgo_arena_alloc(ar, %s%s%s.len, 1);\n", out_sel, deref, tok, out_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("            if (!%s%s%s.buf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_sel, deref, tok, label, mlab); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("            memcpy(%s%s%s.buf, %s%schoice.%s.buf, %s%s%s.len);\n", out_sel, deref, tok, in_sel, deref, utok, out_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        } else {\n            %s%s%s.buf = NULL;\n        }\n", out_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
            } else if(go_flat_ir_member_wide(mtmp) && prim
                      && (strcmp(prim, "uint64_t") == 0 || strcmp(prim, "int64_t") == 0
                          || strcmp(prim, "int32_t") == 0)) {
                /* INTEGER_t/ENUMERATED_t-backed wide alt */
                int u = strcmp(prim, "uint64_t") == 0;
                const char *fn = u ? "asn_INTEGER2umax" : "asn_INTEGER2imax";
                const char *vt = u ? "uintmax_t" : "intmax_t";
                const char *ft = strcmp(prim, "int32_t") == 0 ? "int32_t"
                               : (u ? "uint64_t" : "int64_t");
                const char *amp = stars ? "" : "&";
                { char *_cf = go_cfmt("        {\n            %s v = 0;\n", vt); s = go_ca(s, _cf); free(_cf); }
                if(stars) { char *_cf = go_cfmt("            if (!%s%schoice.%s) return asn1cgo_fail(err, ASN1CGO_E_INTERNAL, \"%s\", \"%s\", \"alt NULL\");\n", in_sel, deref, utok, label, mlab); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("            if (%s((const INTEGER_t *)%s%s%schoice.%s, &v) != 0)\n", fn, amp, in_sel, deref, utok); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("                return asn1cgo_fail(err, ASN1CGO_E_INTERNAL, \"%s\", \"%s\", \"%s failed\");\n", label, mlab, fn); s = go_ca(s, _cf); free(_cf); }
                if(stars) {
                    char *oslot = go_cfmt("%s%s%s", out_sel, deref, tok);
                    { char *_cf = go_cfmt("            %s = (%s *)asn1cgo_arena_alloc(ar, sizeof(*%s), _Alignof(%s));\n", oslot, ft, oslot, ft); s = go_ca(s, _cf); free(_cf); }
                    { char *_cf = go_cfmt("            if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", oslot, label, mlab); s = go_ca(s, _cf); free(_cf); }
                    { char *_cf = go_cfmt("            *%s = (%s)v;\n        }\n", oslot, ft); s = go_ca(s, _cf); free(_cf); }
                    free(oslot);
                } else {
                    { char *_cf = go_cfmt("            %s%s%s = (%s)v;\n        }\n", out_sel, deref, tok, ft); s = go_ca(s, _cf); free(_cf); }
                }
            } else if(prim && strcmp(prim, "_bool32") == 0) {
                /* BOOLEAN Flat column is int32_t (0/1): canonicalize a
                 * decoded tree BOOLEAN to 0/1 at the Flat boundary. */
                { char *_cf = go_cfmt("        %s%s%s = %s%schoice.%s ? 1 : 0;\n", out_sel, deref, tok, in_sel, deref, utok); s = go_ca(s, _cf); free(_cf); }
            } else {
                const char *ft = flat_scalar(prim);
                { char *_cf = go_cfmt("        %s%s%s = (%s)%s%schoice.%s;\n", out_sel, deref, tok, ft, in_sel, deref, utok); s = go_ca(s, _cf); free(_cf); }
            }
            s = go_ca(s, "        break;\n");
            free(pr); free(mlab);
            continue;
        }
        const char *ref = go_flat_ir_member_ref(mtmp);
        void *r = go_flat_ir_member_is_ref(mtmp) && ref
                       ? ir_resolve2(ref) : NULL;
        char *rb = r ? go_conv_tree_base(r) : go_cstrdup("");
        if(!r || !*rb) {
            fprintf(stderr, "asn1cgo: conv: choice alt %s of %s unresolved\n",
                    tok, label);
            conv_failed_set();
            free(pr); free(mlab); free(rb);
            continue;
        }
        if(stars) {
            char *oslot = go_cfmt("%s%s%s", out_sel, deref, tok);
            char *aic = go_flat_ir_member_c_alias(mtmp)
                ? go_cfmt("(const %s_t *)%s%schoice.%s", rb, in_sel, deref, utok)
                : go_cfmt("%s%schoice.%s", in_sel, deref, utok);
            { char *_cf = go_cfmt("        %s = (%s_flat *)asn1cgo_arena_alloc(ar, sizeof(*%s), _Alignof(%s_flat));\n", oslot, rb, oslot, rb); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", oslot, label, mlab); s = go_ca(s, _cf); free(_cf); }
            if(go_conv_is_scc(t) && go_conv_is_scc(r)) {
                /* unbraced switch arm: no local decl (a second guarded arm
                 * would redeclare); guard, call, decrement, test inline */
                s = go_ca(s, "        if (++err->depth > ASN1CGO_MAX_DEPTH)\n");
                { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_DEPTH, \"%s\", \"%s\", \"depth > %%d\", ASN1CGO_MAX_DEPTH);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        if (%s_from_tree(ar, %s, %s, err)) { err->depth--; return err->code; }\n", rb, aic, oslot); s = go_ca(s, _cf); free(_cf); }
                s = go_ca(s, "        err->depth--;\n");
            } else {
                { char *_cf = go_cfmt("        if (%s_from_tree(ar, %s, %s, err)) return err->code;\n", rb, aic, oslot); s = go_ca(s, _cf); free(_cf); }
            }
            free(oslot); free(aic);
        } else {
            if(go_conv_is_wide(go_flat_ir_cid(r))) {
                /* the verb follows the signedness of the referenced type */
                const char *rprim = go_flat_ir_prim(r);
                int u = go_conv_wide_unsigned(r);
                const char *fn = u ? "asn_INTEGER2umax" : "asn_INTEGER2imax";
                const char *ft = (rprim && strcmp(rprim, "int32_t") == 0) ? "int32_t"
                               : (u ? "uint64_t" : "int64_t");
                { char *_cf = go_cfmt("        {\n            %s v = 0;\n", u ? "uintmax_t" : "intmax_t"); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("            if (%s((const INTEGER_t *)&%s%schoice.%s, &v) != 0)\n", fn, in_sel, deref, utok); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("                return asn1cgo_fail(err, ASN1CGO_E_INTERNAL, \"%s\", \"%s\", \"%s failed\");\n", label, mlab, fn); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("            %s%s%s = (%s)v;\n        }\n", out_sel, deref, tok, ft); s = go_ca(s, _cf); free(_cf); }
            } else if(go_flat_ir_is_leaf(r)) {
                const char *prim = go_flat_ir_prim(r);
                if(prim && strcmp(prim, "asn1cgo_raw_flat") == 0) {
                    char *ia = go_cfmt("%s%schoice.%s", in_sel, deref, utok);
                    char *oa = go_cfmt("%s%s%s", out_sel, deref, tok);
                    char *fa = go_cfmt("\"%s\", \"%s\"", label, mlab);
                    char *_cf = raw_from(0, ia, oa, fa);
                    s = go_ca(s, _cf); free(_cf); free(fa); free(ia); free(oa);
                } else if(prim && strcmp(prim, "asn1cgo_bytes_flat") == 0 && strz_oid(go_flat_ir_strz(r))) {
                    char *la = go_cfmt("\"%s\"", label), *ma = go_cfmt("\"%s\"", mlab);
                    char *ip = go_cfmt("&%s%schoice.%s", in_sel, deref, utok);
                    char *op = go_cfmt("&%s%s%s", out_sel, deref, tok);
                    char *_cf = oid_get_blk("        ", go_flat_ir_strz(r), ip, op, la, ma);
                    s = go_ca(s, _cf); free(_cf); free(la); free(ma); free(ip); free(op);
                } else if(prim && (strcmp(prim, "asn1cgo_bytes_flat") == 0
                            || strcmp(prim, "asn1cgo_bits_flat") == 0)) {
                    { char *_cf = go_cfmt("        %s%s%s.len = (size_t)%s%schoice.%s.size;\n", out_sel, deref, tok, in_sel, deref, utok); s = go_ca(s, _cf); free(_cf); }
                    if(prim && strcmp(prim, "asn1cgo_bits_flat") == 0)
                        { char *_cf = go_cfmt("        %s%s%s.bits_unused = (int32_t)%s%schoice.%s.bits_unused;\n", out_sel, deref, tok, in_sel, deref, utok); s = go_ca(s, _cf); free(_cf); }
                    { char *_cf = go_cfmt("        if (%s%s%s.len) {\n", out_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
                    { char *_cf = go_cfmt("            %s%s%s.buf = (uint8_t *)asn1cgo_arena_alloc(ar, %s%s%s.len, 1);\n", out_sel, deref, tok, out_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
                    { char *_cf = go_cfmt("            if (!%s%s%s.buf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_sel, deref, tok, label, mlab); s = go_ca(s, _cf); free(_cf); }
                    { char *_cf = go_cfmt("            memcpy(%s%s%s.buf, %s%schoice.%s.buf, %s%s%s.len);\n", out_sel, deref, tok, in_sel, deref, utok, out_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
                    { char *_cf = go_cfmt("        } else {\n            %s%s%s.buf = NULL;\n        }\n", out_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
                } else if(prim && strcmp(prim, "_bool32") == 0) {
                    /* BOOLEAN (0/1): canonicalize at the Flat boundary. */
                    { char *_cf = go_cfmt("        %s%s%s = %s%schoice.%s ? 1 : 0;\n", out_sel, deref, tok, in_sel, deref, utok); s = go_ca(s, _cf); free(_cf); }
                } else {
                    const char *ft = flat_scalar(prim);
                    { char *_cf = go_cfmt("        %s%s%s = (%s)%s%schoice.%s;\n", out_sel, deref, tok, ft, in_sel, deref, utok); s = go_ca(s, _cf); free(_cf); }
                }
            } else {
                if(r && go_conv_is_scc(t) && go_conv_is_scc(r)) {
                    /* depth mirror: a by-value CHOICE alt into a recursion-
                     * SCC type; guard the entry, call, decrement, test. */
                    { char *_cf = go_cfmt("        if (++err->depth > ASN1CGO_MAX_DEPTH) return asn1cgo_fail(err, ASN1CGO_E_DEPTH, \"%s\", \"%s\", \"depth > %%d\", ASN1CGO_MAX_DEPTH);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
                    { char *_cf = go_cfmt("        int itrc = %s_from_tree(ar, &%s%schoice.%s, &%s%s%s, err);\n", rb, in_sel, deref, utok, out_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
                    s = go_ca(s, "        err->depth--;\n");
                    s = go_ca(s, "        if (itrc) return err->code;\n");
                } else {
                    { char *_cf = go_cfmt("        if (%s_from_tree(ar, &%s%schoice.%s, &%s%s%s, err)) return err->code;\n", rb, in_sel, deref, utok, out_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
                }
            }
        }
        s = go_ca(s, "        break;\n");
        free(rb); free(pr); free(mlab);
    }
    /* NULL alts carry no union slot and thus no IR member row: emit
     * their bare-break arms from the recorded null-alt list, in walk order,
     * after every slot-bearing arm and before the NOTHING arm (a selected
     * NULL alt must not fall to BAD). */
    {
        extern conv_null_alt *g_go_conv_nullalts;
        extern int g_go_conv_n_nullalts;
        for(int i = 0; i < g_go_conv_n_nullalts; i++) {
            if(!go_conv_cid_eq(g_go_conv_nullalts[i].node_cid, go_flat_ir_cid(t))) continue;
            { char *_cf = go_cfmt("    case %s_PR_%s:\n", prbase,
                           g_go_conv_nullalts[i].alt_token); s = go_ca(s, _cf); free(_cf); }
            s = go_ca(s, "        break;\n");
        }
    }
    { char *_cf = go_cfmt("    case %s_PR_NOTHING:\n", prbase); s = go_ca(s, _cf); free(_cf); }
    if(go_conv_ir_choice_ext(t)) {
        /* an extensible CHOICE decoded an alternative it does not know and
         * skipped it (X.680 6 b): a value with no alternative set */
        s = go_ca(s, "        break;   /* an unknown alternative was skipped */\n");
    } else
    { char *_cf = go_cfmt("        return asn1cgo_fail(err, ASN1CGO_E_CHOICE_NOTHING, \"%s\", NULL, NULL);\n", label); s = go_ca(s, _cf); free(_cf); }
    s = go_ca(s, "    default:\n");
    { char *_cf = go_cfmt("        return asn1cgo_fail(err, ASN1CGO_E_CHOICE_BAD, \"%s\", NULL, \"present=%%d\", (int)%s%spresent);\n", label, in_sel, deref); s = go_ca(s, _cf); free(_cf); }
    s = go_ca(s, "    }\n");
    free(prbase); free(tb_); free(label);
    return s;
}

/* FT_NESTED member arm: seqof wrapper -> arena items loop; struct/choice
 * wrapper -> descend one accessor level. */
static char *
arm_nested_from(void *t, void *m, const char *in_acc, const char *out_acc) {
    const char *tok = go_flat_ir_member_token(m);
    char *mlab = go_conv_member_label(m);   /* display label (fail args) */
    int stars = go_flat_ir_member_stars(m);
    int nix = go_flat_ir_member_nested_ix(m);
    void *n = (nix >= 0 && nix < go_flat_ir_n_types())
                  ? go_flat_ir_type(nix) : NULL;
    char *label = go_conv_type_label(t);   /* display label */
    char *s = go_cstrdup("");
    if(!n) {
        fprintf(stderr, "asn1cgo: conv: bad nested ix at %s.%s\n", label, mlab);
        conv_failed_set();
        free(mlab); free(label);
        return s;
    }
    char *in_sel = go_cfmt("%s%s", in_acc, tok);
    char *out_sel = go_cfmt("%s%s", out_acc, tok);
    if(go_flat_ir_is_seqof(n)) {
        const char *elem = go_flat_ir_elem(n);
        if(go_flat_ir_elem_prim(n)) {
            fprintf(stderr,
                    "asn1cgo: conv: SEQUENCE (OF primitive %s) at %s.%s has "
                    "no authored template (fail loud)\n",
                    elem ? elem : "?", label, mlab);
            conv_failed_set();
        }
        void *rt = ir_resolve2(elem);
        char *rb = rt ? go_conv_tree_base(rt) : NULL;
        char *rflat = rt ? go_conv_flat_name(rt) : NULL;
        if(!rb || !*rb) {
            fprintf(stderr, "asn1cgo: conv: unresolved seqof elem %s at %s\n",
                    elem ? elem : "?", label);
            conv_failed_set();
            free(mlab); free(label); free(in_sel); free(out_sel);
            return s;
        }
        if(stars) {
            /* OPTIONAL inline SEQ OF: Flat carries *{items,count}. Receivers
             * are member lvalue exprs (the token-comparison rule: the
             * _Alignof operand is the out member, never a local alias
             * of it). */
            { char *_cf = go_cfmt("    if (%s) {\n", in_sel); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        typeof(*%s) *lo = (typeof(*%s) *)asn1cgo_arena_alloc(ar, sizeof(*lo), _Alignof(*%s));\n", out_sel, out_sel, out_sel); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (!lo) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        %s = lo;\n", out_sel); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        lo->count = (size_t)%s->list.count;\n", in_sel); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        lo->items = NULL;\n"); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (lo->count) {\n"); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("            lo->items = (%s_flat *)asn1cgo_arena_alloc(ar, lo->count * sizeof(*lo->items), _Alignof(%s_flat));\n", rb, rb); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("            if (!lo->items) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("            for (size_t i = 0; i < lo->count; i++) {\n"); s = go_ca(s, _cf); free(_cf); }
            if(go_conv_is_scc(t) && go_conv_is_scc(rt)) {
                /* depth mirror: the loop edge re-enters the recursion SCC. */
                { char *_cf = go_cfmt("                if (++err->depth > ASN1CGO_MAX_DEPTH) return asn1cgo_fail(err, ASN1CGO_E_DEPTH, \"%s\", \"%s\", \"depth > %%d\", ASN1CGO_MAX_DEPTH);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("                int itrc = %s_from_tree(ar, (const %s_t *)%s->list.array[i], &lo->items[i], err);\n", rb, rb, in_sel); s = go_ca(s, _cf); free(_cf); }
                s = go_ca(s, "                err->depth--;\n");
                s = go_ca(s, "                if (itrc) return err->code;\n");
            } else {
                { char *_cf = go_cfmt("                if (%s_from_tree(ar, (const %s_t *)%s->list.array[i], &lo->items[i], err)) return err->code;\n", rb, rb, in_sel); s = go_ca(s, _cf); free(_cf); }
            }
            { char *_cf = go_cfmt("            }\n        }\n    }\n"); s = go_ca(s, _cf); free(_cf); }
        } else {
            /* INLINE {items,count} member: the Flat slot IS the wrapper
             * (by value) — write through it directly (no lo pointer, no
             * block braces: the member receivers are plain lvalues). */
            { char *_cf = go_cfmt("        %s.count = (size_t)%s.list.count;\n", out_sel, in_sel); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        %s.items = NULL;\n", out_sel); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (%s.count) {\n", out_sel); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("            %s.items = (%s_flat *)asn1cgo_arena_alloc(ar, %s.count * sizeof(*%s.items), _Alignof(%s_flat));\n", out_sel, rb, out_sel, out_sel, rb); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("            if (!%s.items) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_sel, label, mlab); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("            for (size_t i = 0; i < %s.count; i++) {\n", out_sel); s = go_ca(s, _cf); free(_cf); }
            if(go_conv_is_scc(t) && go_conv_is_scc(rt)) {
                /* depth mirror: the loop edge re-enters the recursion SCC. */
                { char *_cf = go_cfmt("                if (++err->depth > ASN1CGO_MAX_DEPTH) return asn1cgo_fail(err, ASN1CGO_E_DEPTH, \"%s\", \"%s\", \"depth > %%d\", ASN1CGO_MAX_DEPTH);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("                int itrc = %s_from_tree(ar, (const %s_t *)%s.list.array[i], &%s.items[i], err);\n", rb, rb, in_sel, out_sel); s = go_ca(s, _cf); free(_cf); }
                s = go_ca(s, "                err->depth--;\n");
                s = go_ca(s, "                if (itrc) return err->code;\n");
            } else {
                { char *_cf = go_cfmt("                if (%s_from_tree(ar, (const %s_t *)%s.list.array[i], &%s.items[i], err)) return err->code;\n", rb, rb, in_sel, out_sel); s = go_ca(s, _cf); free(_cf); }
            }
            { char *_cf = go_cfmt("            }\n        }\n"); s = go_ca(s, _cf); free(_cf); }
        }
        free(rb); free(rflat);
    } else if(go_conv_ir_is_choice(n)) {
        /* INLINE wrapper slot: the Flat member IS the wrapper value —
         * compose "." into it; a starred wrapper is a pointer after
         * arena-alloc ("->"). */
        char *b = choice_switch_from_deref(n, in_sel, out_sel,
                                           stars ? "->" : ".");
        if(stars) {
            /* OPTIONAL nested wrapper pointer: allocate first, then inside */
            char *wrap = go_cstrdup("");
            { char *_cf = go_cfmt("    if (%s) {\n", in_sel); wrap = go_ca(wrap, _cf); free(_cf); }
            /* arena output (freed with the arena) — never plain calloc, which
             * would leak and was unchecked */
            { char *_cf = go_cfmt("        %s = asn1cgo_arena_alloc(ar, sizeof(*%s), _Alignof(max_align_t));\n", out_sel, out_sel); wrap = go_ca(wrap, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_sel, label, mlab); wrap = go_ca(wrap, _cf); free(_cf); }
            s = go_ca(s, wrap);
            free(wrap);
            s = go_ca(s, b);
            s = go_ca(s, "    }\n");
        } else {
            s = go_ca(s, b);
        }
        free(b);
    } else {
        /* nested struct wrapper (an inline SEQUENCE): descend one accessor
         * level over its members -- '.' into a by-value slot, '->' through a
         * starred (OPTIONAL) one, which is a pointer on both the tree and the
         * Flat side. */
        if(stars) {
            { char *_cf = go_cfmt("    if (%s) {\n", in_sel); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        %s = (typeof(%s))asn1cgo_arena_alloc(ar, sizeof(*%s), _Alignof(max_align_t));\n", out_sel, out_sel, out_sel); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_sel, label, mlab); s = go_ca(s, _cf); free(_cf); }
            char *ipfx = go_cfmt("%s->", in_sel);
            char *opfx = go_cfmt("%s->", out_sel);
            char *body = struct_members_from(n, ipfx, opfx);
            s = go_ca(s, body);
            free(body); free(ipfx); free(opfx);
            { char *_cf = go_cfmt("    } else %s = NULL;\n", out_sel); s = go_ca(s, _cf); free(_cf); }
        } else {
            char *ipfx = go_cfmt("%s.", in_sel);
            char *opfx = go_cfmt("%s.", out_sel);
            char *body = struct_members_from(n, ipfx, opfx);
            s = go_ca(s, body);
            free(body); free(ipfx); free(opfx);
        }
    }
    free(mlab); free(label); free(in_sel); free(out_sel);
    return s;
}

/* One member's from_tree arm (the loop body of struct_members_from; also the
 * Default helpers' entry point, see go_conv_member_from_pub). */
static char *
member_from(void *t, void *m, const char *in_acc, const char *out_acc) {
        const char *tok = go_flat_ir_member_token(m);
        char *ia = go_cfmt("%s%s", in_acc, tok);
        char *oa = go_cfmt("%s%s", out_acc, tok);
        char *body = NULL;
        if(go_flat_ir_member_tree_ptr(m)
           && (go_flat_ir_member_is_prim(m) || go_flat_ir_member_is_ref(m))) {
            /* DEFAULT member whose C tree slot is a pointer: the C decoder
             * fills an absent default, so NULL here is a runtime bug --
             * report it, never substitute the Go zero value. */
            char *ml = go_conv_member_label(m), *tl = go_conv_type_label(t);
            void *rr = go_flat_ir_member_is_ref(m)
                           ? ir_resolve2(go_flat_ir_member_ref(m)) : NULL;
            if(rr && !go_flat_ir_is_leaf(rr)) {
                /* constructed member: a NULL slot (cannot happen after a
                 * decode) reads as the Go zero value */
                char *dia = go_cfmt("(*%s%s)", in_acc, tok);
                char *inner = arm_ref_from(t, m, dia, oa);
                body = go_cfmt("    if (%s) {\n%s    }\n", ia, inner);
                free(inner); free(dia);
            } else {
                char *pre = go_cfmt(
                    "    if (!%s) return asn1cgo_fail(err, ASN1CGO_E_INTERNAL, \"%s\", \"%s\", \"member is NULL after decode\");\n",
                    ia, tl, ml);
                free(ia);
                ia = go_cfmt("(*%s%s)", in_acc, tok);
                body = go_flat_ir_member_is_prim(m) ? arm_prim_from(t, m, ia, oa)
                                                    : arm_ref_from(t, m, ia, oa);
                { char *j = go_ca(pre, body); free(body); body = j; }
            }
            free(ml); free(tl);
        } else if(go_flat_ir_member_is_prim(m)) {
            body = arm_prim_from(t, m, ia, oa);
        } else if(go_flat_ir_member_is_ref(m)) {
            body = arm_ref_from(t, m, ia, oa);
        } else if(go_flat_ir_member_tree_ptr(m)) {
            /* DEFAULT member that is an inline SEQUENCE / SET / SEQUENCE OF /
             * SET OF: Flat by value, C tree slot a pointer. The decoder
             * fills an absent default; a NULL slot (cannot happen after a
             * decode) leaves the Go zero value. */
            char *tslot = go_cfmt("%s%s", in_acc, tok);
            char *inner = arm_nested_from(t, m, "asn1cgo_dflt_", out_acc);
            body = go_cfmt(
                "    if (%s) {\n"
                "#define asn1cgo_dflt_%s (*%s)\n%s#undef asn1cgo_dflt_%s\n"
                "    }\n",
                tslot, tok, tslot, inner, tok);
            free(inner); free(tslot);
        } else {
            body = arm_nested_from(t, m, in_acc, out_acc);
        }
    free(ia); free(oa);
    return body;
}

/* Walk one struct-like node's members (from_tree arms). */
static char *
struct_members_from(void *t, const char *in_acc, const char *out_acc) {
    char *s = go_cstrdup("");
    int nm = go_flat_ir_members(t);
    for(int i = 0; i < nm; i++) {
        void *m = go_flat_ir_member(t, i);
        char *body = member_from(t, m, in_acc, out_acc);
        s = go_ca(s, body);
        free(body);
    }
    return s;
}

char *
go_conv_member_from_pub(void *t, void *m, const char *in_acc, const char *out_acc) {
    return member_from(t, m, in_acc, out_acc);
}

/* ---------------------------------------------------------------------------
 * Node-level from_tree body: kind dispatch. go_conv_from_node is the mirror
 * entry go_conv_to.c's package writer calls per node.
 * ------------------------------------------------------------------------- */
static char *
node_from_body(void *t) {
    char *label = go_conv_type_label(t);   /* display label */
    char *s = go_cstrdup("");
    if(go_flat_ir_is_leaf(t)) {
        const char *prim = go_flat_ir_prim(t);
        if(go_conv_is_wide(go_flat_ir_cid(t))) {
            /* the verb follows the signedness of the type */
            int u = go_conv_wide_unsigned(t);
            const char *fn = u ? "asn_INTEGER2umax" : "asn_INTEGER2imax";
            const char *ft = (prim && strcmp(prim, "int32_t") == 0) ? "int32_t"
                           : (u ? "uint64_t" : "int64_t");
            { char *_cf = go_cfmt(
                "    {\n"
                "        %s v = 0;\n"
                "        if (%s((const INTEGER_t *)in, &v) != 0)\n"
                "            return asn1cgo_fail(err, ASN1CGO_E_INTERNAL, \"%s\", NULL, \"%s failed\");\n"
                "        *out = (%s)v;\n"
                "    }\n", u ? "uintmax_t" : "intmax_t", fn, label, fn,
                ft); s = go_ca(s, _cf); free(_cf); }
        } else if(prim && strcmp(prim, "asn1cgo_raw_flat") == 0) {
            char *fa = go_cfmt("\"%s\", NULL", label);
            char *_cf = raw_from(0, "*in", "*out", fa);
            s = go_ca(s, _cf); free(_cf); free(fa);
        } else if(prim && strcmp(prim, "asn1cgo_bytes_flat") == 0 && strz_oid(go_flat_ir_strz(t))) {
            { char *_cf = go_cfmt(
                "    {\n"
                "        int orc = asn1cgo_oid_get(ar, (const void *)in, out, %d);\n"
                "        if (orc == -2) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", NULL, NULL);\n"
                "        if (orc) return asn1cgo_fail(err, ASN1CGO_E_DECODE, \"%s\", NULL, \"%s contents are not a valid arc encoding\");\n"
                "    }\n", go_flat_ir_strz(t) == 3, label, label,
                go_flat_ir_strz(t) == 3 ? "RELATIVE-OID" : "OBJECT IDENTIFIER"); s = go_ca(s, _cf); free(_cf); }
        } else if(prim && strcmp(prim, "asn1cgo_bytes_flat") == 0) {
            const char *it_ = go_flat_ir_strz(t) == 4 ? "INTEGER_t"
                            : go_flat_ir_strz(t) == 5 ? "REAL_t" : "OCTET_STRING_t";
            { char *_cf = go_cfmt(
                "    out->len = (size_t)((const %s *)in)->size;\n"
                "    if (out->len) {\n"
                "        out->buf = (uint8_t *)asn1cgo_arena_alloc(ar, out->len, 1);\n"
                "        if (!out->buf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", NULL, \"arena bytes (%%zu)\", out->len);\n"
                "        memcpy(out->buf, ((const %s *)in)->buf, out->len);\n"
                "    } else {\n"
                "        out->buf = NULL;\n"
                "    }\n", it_, label, it_); s = go_ca(s, _cf); free(_cf); }
        } else if(prim && strcmp(prim, "asn1cgo_bits_flat") == 0) {
            { char *_cf = go_cfmt(
                "    {\n"
                "        const BIT_STRING_t *b = (const BIT_STRING_t *)in;\n"
                "        out->len = (size_t)b->size;\n"
                "        out->bits_unused = (int32_t)b->bits_unused;\n"
                "        if (out->len) {\n"
                "            out->buf = (uint8_t *)asn1cgo_arena_alloc(ar, out->len, 1);\n"
                "            if (!out->buf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", NULL, \"arena bits (%%zu)\", out->len);\n"
                "            memcpy(out->buf, b->buf, out->len);\n"
                "        } else {\n"
                "            out->buf = NULL;\n"
                "        }\n"
                "    }\n", label); s = go_ca(s, _cf); free(_cf); }
        } else if(go_flat_ir_null_leaf(t)) {
            s = go_ca(s, "    (void)in;\n    *out = 0;\n");
        } else if(go_flat_ir_inline_elem(t) && go_flat_ir_tree_ctype(t)) {
            /* inline SEQUENCE OF element leaf: read through its exact C
             * tree type (see leaf_to_body) */
            const char *ct = go_flat_ir_tree_ctype(t);
            if(strcmp(ct, "NULL_t") == 0)
                s = go_ca(s, "    (void)in;\n    *out = 0;\n");
            else { char *_cf = go_cfmt("    *out = (%s)(*(const %s *)in);\n", prim ? (strcmp(prim, "_bool32") == 0 ? "int32_t" : prim) : "int64_t", ct); s = go_ca(s, _cf); free(_cf); }
        } else if(prim && strcmp(prim, "double") == 0) {
            s = go_ca(s, "    *out = (double)(*(const double *)in);\n");
        } else if(prim && strcmp(prim, "float") == 0) {
            s = go_ca(s, "    *out = *in;\n");
        } else if(prim && strcmp(prim, "_bool32") == 0) {
            /* BOOLEAN_t is an int: read 4 bytes, not a long */
            s = go_ca(s, "    *out = (int32_t)(*(const BOOLEAN_t *)in);\n");
        } else if(prim && strcmp(prim, "uint64_t") == 0) {
            s = go_ca(s, "    *out = (uint64_t)(*(const asn_uint_t *)in);\n");
        } else {
            s = go_ca(s, "    *out = (int64_t)(*(const asn_int_t *)in);\n");
        }
        free(label);
        return s;
    }
    if(go_flat_ir_is_alias(t)) {
        char *rb = go_cstrdup("");
        void *rt = ir_resolve2(go_flat_ir_alias_of(t));
        char *rbase = rt ? go_conv_tree_base(rt) : NULL;
        if(!rbase || !*rbase) {
            fprintf(stderr, "asn1cgo: conv: alias %s unresolved\n", label);
            conv_failed_set();
        } else {
            { char *_cf = go_cfmt("    return %s_from_tree(ar, (const %s_t *)in, (%s_flat *)out, err);\n",
                               rbase, rbase, rbase);
              rb = go_ca(rb, _cf); free(_cf); }
        }
        s = go_ca(s, rb);
        free(rb); free(rbase); free(label);
        return s;
    }
    if(go_flat_ir_is_seqof(t)) {
        const char *elem = go_flat_ir_elem(t);
        if(go_flat_ir_elem_prim(t)) {
            fprintf(stderr,
                    "asn1cgo: conv: named SEQUENCE (OF primitive %s) %s has "
                    "no authored template (fail loud)\n",
                    elem ? elem : "?", label);
            conv_failed_set();
        }
        void *rt = ir_resolve2(elem);
        char *rb = rt ? go_conv_tree_base(rt) : NULL;
        if(!rb || !*rb) {
            fprintf(stderr, "asn1cgo: conv: unresolved seqof elem %s (%s)\n",
                    elem ? elem : "?", label);
            conv_failed_set();
            free(label);
            return s;
        }
        int scc_edge = rt && go_conv_is_scc(rt);
        { char *_cf = go_cfmt("    out->count = (size_t)in->list.count;\n"); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("    out->items = NULL;\n"); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("    if (out->count) {\n"); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        out->items = (%s_flat *)asn1cgo_arena_alloc(ar, out->count * sizeof(*out->items), _Alignof(%s_flat));\n", rb, rb); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        if (!out->items) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", NULL, NULL);\n", label); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        for (size_t i = 0; i < out->count; i++) {\n"); s = go_ca(s, _cf); free(_cf); }
        if(scc_edge) {
            /* depth mirror: the loop edge re-enters the recursion SCC —
             * guard each item (arena output: no ASN_STRUCT_FREE on error). */
            { char *_cf = go_cfmt("            if (++err->depth > ASN1CGO_MAX_DEPTH) return asn1cgo_fail(err, ASN1CGO_E_DEPTH, \"%s\", NULL, \"depth > %%d\", ASN1CGO_MAX_DEPTH);\n", label); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("            int itrc = %s_from_tree(ar, (const %s_t *)in->list.array[i], &out->items[i], err);\n", rb, rb); s = go_ca(s, _cf); free(_cf); }
            s = go_ca(s, "            err->depth--;\n");
            s = go_ca(s, "            if (itrc) return err->code;\n");
        } else {
            { char *_cf = go_cfmt("            if (%s_from_tree(ar, (const %s_t *)in->list.array[i], &out->items[i], err)) return err->code;\n", rb, rb); s = go_ca(s, _cf); free(_cf); }
        }
        { char *_cf = go_cfmt("        }\n    }\n"); s = go_ca(s, _cf); free(_cf); }
        free(rb);
        free(label);
        return s;
    }
    if(go_conv_ir_is_choice(t)) {
        char *sw = choice_switch_from(t, "in", "out");
        s = go_ca(s, sw);
        free(sw);
        free(label);
        return s;
    }
    /* struct node: an IOC spec node adds the decode-side table cross-check
     * (id read off the wire; E_IOC_MISMATCH defensive) before the
     * alt conversion; a plain struct walks its members. */
    if(go_conv_ioc_has(go_flat_ir_cid(t))) {
        char *b = ioc_node_from_body(t);
        s = go_ca(s, b);
        free(b);
        free(label);
        return s;
    }
    char *b = struct_members_from(t, "in->", "out->");
    { char *tb_ = go_conv_tree_base(t);
      b = go_conv_cross_rename(b, go_flat_ir_cid(t), tb_); free(tb_); }
    s = go_ca(s, b);
    free(b);
    free(label);
    return s;
}

/* IOC spec-node from_tree body (the IOC decode rule): id/criticality copied off
 * the wire, the (id, present) pair cross-checked against the table
 * (E_IOC_MISMATCH defensive), then the selected alt converted.
 * The alt payloads convert through their own <alt>_from_tree. */
static char *
ioc_node_from_body(void *t) {
    const char *cid = go_flat_ir_cid(t);
    char *label = go_conv_type_label(t);   /* display label */
    char *s = go_cstrdup("");
    /* one slot for each row of the tables (no limit on their number) */
    const conv_ioc_row **rows = malloc(((size_t)g_go_conv_n_iocs + 1)
                                       * sizeof(*rows));
    int nrows = 0;
    if(!rows) {
        conv_failed_set();
        free(label);
        return s;
    }
    for(int i = 0; i < g_go_conv_n_iocs; i++)
        if(go_conv_cid_eq(g_go_conv_iocs[i].spec_cid, cid))
            rows[nrows++] = &g_go_conv_iocs[i];
    if(nrows == 0) {
        fprintf(stderr, "asn1cgo: conv: IOC node %s has no rows\n", label);
        conv_failed_set();
        free(rows);
        free(label);
        return s;
    }
    const char *id_member = rows[0]->id_member;
    const int pk = rows[0]->id_pred != NULL;   /* the id is no INTEGER */
    int id_wide = pk ? 0 : go_conv_ioc_id_wide(t, id_member);
    int id_tptr = go_conv_ioc_id_tptr(t, id_member);
    /* how the id is read from the tree: a native id in place, an INTEGER_t
     * or DEFAULT pointer one into the local id_v_ (declared below); an id of
     * another kind is found by row (row_) from the Flat id */
    char *idrd = pk ? go_cstrdup("row_")
                    : (id_wide || id_tptr) ? go_cstrdup("id_v_")
                                           : go_cfmt("in->%s", id_member);
    int has_crit = (rows[0]->crit_member != NULL);   /* a SEQUENCE without
                                                   * a criticality member
                                                   * has none on either side */
    char *tb_ = go_conv_c_base(t);   /* prefixed base for the PR enum */
    char *vpart = go_conv_cid_part(rows[0]->value_member);
    char *prbase = go_cfmt("%s__%s", tb_, vpart);   /* the __value PR enum base */
    free(vpart);
    void *unk_un = NULL;
    void *unk_pm = go_conv_ioc_unknown_prim(t, &unk_un);
    /* copy id (criticality iff the class carries the column); look the
     * pair up (inverse rows). */
    if(pk) {
        /* the Flat id first (a NULL id has no Flat slot), then the row of it */
        for(int i = 0, nm = go_flat_ir_members(t); i < nm; i++) {
            void *m = go_flat_ir_member(t, i);
            char *b;
            if(strcmp(go_flat_ir_member_token(m), id_member) != 0) continue;
            b = member_from(t, m, "in->", "out->");
            s = go_ca(s, b);
            free(b);
        }
    } else if(id_wide) {
        if(id_tptr) {
            char *_cf = go_cfmt(
                "    if (!in->%s) return asn1cgo_fail(err, ASN1CGO_E_INTERNAL, \"%s\", \"%s\", \"member is NULL after decode\");\n",
                id_member, label, id_member);
            s = go_ca(s, _cf); free(_cf);
        }
        char *_cf = go_cfmt("    int64_t id_v_;\n"
                            "    {\n"
                            "        %s v_;\n"
                            "        if (%s(%sin->%s, &v_) != 0)\n"
                            "            return asn1cgo_fail(err, ASN1CGO_E_INTERNAL, \"%s\", \"%s\", \"%s failed\");\n"
                            "        id_v_ = (int64_t)v_;\n"
                            "    }\n"
                            "    out->%s = id_v_;\n",
                            id_wide == 2 ? "uintmax_t" : "intmax_t",
                            id_wide == 2 ? "asn_INTEGER2umax" : "asn_INTEGER2imax",
                            id_tptr ? "" : "&", id_member, label, id_member,
                            id_wide == 2 ? "asn_INTEGER2umax" : "asn_INTEGER2imax",
                            id_member);
        s = go_ca(s, _cf); free(_cf);
    } else if(id_tptr) {
        char *_cf = go_cfmt(
            "    int64_t id_v_ = 0;\n"
            "    if (in->%s) {\n"
            "        id_v_ = (int64_t)*in->%s;\n"
            "    } else {\n"
            "        for (unsigned ei_ = 0; ei_ < asn_DEF_%s.elements_count; ei_++) {\n"
            "            if (asn_DEF_%s.elements[ei_].memb_offset == offsetof(%s_t, %s)\n"
            "                && asn_DEF_%s.elements[ei_].default_value_set) {\n"
            "                void *tmp_ = NULL;\n"
            "                if (asn_DEF_%s.elements[ei_].default_value_set(&tmp_) == 0 && tmp_)\n"
            "                    id_v_ = (int64_t)*(const asn_int_t *)tmp_;\n"
            "                FREEMEM(tmp_);\n"
            "                break;\n"
            "            }\n"
            "        }\n"
            "    }\n"
            "    out->%s = id_v_;\n",
            id_member, id_member, tb_, tb_, tb_, id_member, tb_, tb_, id_member);
        s = go_ca(s, _cf); free(_cf);
    } else { char *_cf = go_cfmt("    out->%s = (int64_t)in->%s;\n", id_member, id_member); s = go_ca(s, _cf); free(_cf); }
    if(has_crit) {
        int crit_tptr = go_conv_ioc_id_tptr(t, rows[0]->crit_member);
        int crit_wide = go_conv_ioc_id_wide(t, rows[0]->crit_member);
        if(crit_wide) {
            if(crit_tptr) {
                char *_cf = go_cfmt(
                    "    if (!in->%s) return asn1cgo_fail(err, ASN1CGO_E_INTERNAL, \"%s\", \"%s\", \"member is NULL after decode\");\n",
                    rows[0]->crit_member, label, rows[0]->crit_member);
                s = go_ca(s, _cf); free(_cf);
            }
            char *_cf = go_cfmt(
                "    {\n"
                "        intmax_t cv_;\n"
                "        if (asn_INTEGER2imax(%sin->%s, &cv_) != 0)\n"
                "            return asn1cgo_fail(err, ASN1CGO_E_INTERNAL, \"%s\", \"%s\", \"asn_INTEGER2imax failed\");\n"
                "        out->criticality = (%s)cv_;\n"
                "    }\n",
                crit_tptr ? "" : "&", rows[0]->crit_member, label,
                rows[0]->crit_member,
                go_conv_ioc_member_is64(t, rows[0]->crit_member)
                    ? "int64_t" : "int32_t");
            s = go_ca(s, _cf); free(_cf);
        } else if(crit_tptr) {
            char *_cf = go_cfmt(
                "    if (!in->%s) return asn1cgo_fail(err, ASN1CGO_E_INTERNAL, \"%s\", \"%s\", \"member is NULL after decode\");\n"
                "    out->criticality = (int32_t)*in->%s;\n",
                rows[0]->crit_member, label, rows[0]->crit_member,
                rows[0]->crit_member);
            s = go_ca(s, _cf); free(_cf);
        } else {
            char *_cf = go_cfmt("    out->criticality = (int32_t)in->criticality;\n");
            s = go_ca(s, _cf); free(_cf);
        }
    }
    const int vopt = go_conv_ioc_value_opt(cid);
    /* An OPTIONAL open type is a pointer slot (NULL = absent): an absent
     * one leaves the Flat slot NULL; the id was copied above. */
    if(vopt)
        s = go_ca(s, "    out->value = NULL;\n    if (in->value)\n");
    { char *_cf = go_cfmt("    {\n"); s = go_ca(s, _cf); free(_cf); }
    { char *_cf = go_cfmt("        int32_t want_pr = 0;\n"); s = go_ca(s, _cf); free(_cf); }
    if(pk) {
        char *acc_ = go_cfmt("out->%s", id_member);
        char *tacc_ = id_tptr
                      ? go_cfmt("(*in->%s)", id_member)
                      : go_cfmt("in->%s", id_member);
        char *td_ = go_conv_ioc_id_td(t, id_member);
        char *rs = go_conv_ioc_row_select(rows, nrows, acc_, tacc_, td_, "");
        s = go_ca(s, rs);
        free(rs); free(acc_); free(tacc_); free(td_);
    }
    { char *_cf = go_cfmt("        switch (%s) {\n", idrd); s = go_ca(s, _cf); free(_cf); }
    for(int i = 0; i < nrows; i++) {
        const conv_ioc_row *r = rows[i];
        { char *lb = pk ? go_cfmt("%d", i) : go_cfmt("%s", asn1p_c_literal((asn1c_integer_t)r->id)); char *_cf = go_cfmt("        case %s:\n", lb); s = go_ca(s, _cf); free(_cf); free(lb); }
        { char *_cf = go_cfmt("            want_pr = (int32_t)%s_PR_%s; break;\n",
                       prbase, r->alt_token); s = go_ca(s, _cf); free(_cf); }
    }
    { char *_cf = go_cfmt("        default:\n"); s = go_ca(s, _cf); free(_cf); }
    if(unk_pm) {
        /* -fopen-type-unknown: the decoder kept the value of an id the
         * extensible set does not know as <X>__value_PR_unknown */
        { char *_cf = go_cfmt("            if (in->value.present == %s_PR_unknown) {\n"
                              "                want_pr = (int32_t)%s_PR_unknown; break;\n"
                              "            }\n", prbase, prbase); s = go_ca(s, _cf); free(_cf); }
    }
    if(pk) { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_IOC_UNKNOWN, \"%s\", \"%s\", \"unknown IE id\");\n",
                   label, id_member); s = go_ca(s, _cf); free(_cf); }
    else { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_IOC_UNKNOWN, \"%s\", \"%s\", \"unknown IE id=%%lld\", (long long)%s);\n",
                   label, id_member, idrd); s = go_ca(s, _cf); free(_cf); }
    { char *_cf = go_cfmt("        }\n"); s = go_ca(s, _cf); free(_cf); }
    { char *_cf = go_cfmt("        if (in->value.present == 0)\n"); s = go_ca(s, _cf); free(_cf); }
    { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_CHOICE_NOTHING, \"%s\", \"value\", NULL);\n", label); s = go_ca(s, _cf); free(_cf); }
    { char *_cf = go_cfmt("        if ((int32_t)in->value.present != want_pr)\n"); s = go_ca(s, _cf); free(_cf); }
    if(pk) { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_IOC_MISMATCH, \"%s\", \"value\", \"%s decoded-present=%%d want pr=%%d\", (int)in->value.present, (int)want_pr);\n",
                   label, id_member); s = go_ca(s, _cf); free(_cf); }
    else { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_IOC_MISMATCH, \"%s\", \"value\", \"%s=%%lld decoded-present=%%d want pr=%%d\", (long long)%s, (int)in->value.present, (int)want_pr);\n",
                   label, id_member, idrd); s = go_ca(s, _cf); free(_cf); }
    { char *_cf = go_cfmt("        out->value.present = (int32_t)in->value.present;\n"); s = go_ca(s, _cf); free(_cf); }
    { char *_cf = go_cfmt("        switch (in->value.present) {\n"); s = go_ca(s, _cf); free(_cf); }
    for(int i = 0; i < nrows; i++) {
        const conv_ioc_row *r = rows[i];
        /* dedup alt arms (many-to-one: several ids, one present) */
        int dup = 0;
        for(int j = 0; j < i; j++)
            if(strcmp(rows[j]->alt_token, r->alt_token) == 0) { dup = 1; break; }
        if(dup) continue;
        const char *pfx = asn1c_prefix();
        const char *amsg = (r->alt_msg && *r->alt_msg) ? r->alt_msg
                                                       : r->alt_token;
        { char *_cf = go_cfmt("        case (int32_t)%s_PR_%s:\n", prbase, r->alt_token); s = go_ca(s, _cf); free(_cf); }
        if(go_conv_ioc_row_null_alt(r)) {
            s = go_ca(s, "            break;   /* TYPE NULL: no payload */\n");
            continue;
        }
        void *un = NULL;
        void *pm = go_conv_ioc_alt_prim(t, r->alt_token, &un);
        if(pm) {
            /* built-in leaf alt: the prim arm, as for a CHOICE alt */
            char *ia = go_cfmt("in->value.choice.%s", r->alt_token);
            char *oa = go_cfmt("out->value.%s", r->alt_token);
            char *body = arm_prim_from(un, pm, ia, oa);
            s = go_ca(s, body);
            free(body); free(ia); free(oa);
        } else {
            char *ab = go_conv_ioc_alt_base(t, r->alt_token);
            char *nb = ab ? go_cstrdup(ab)
                          : go_cfmt("%s%s", pfx ? pfx : "", amsg);
            char *_cf = go_conv_ioc_alt_from_stmt(t, r->alt_token, nb, label);
            s = go_ca(s, _cf); free(_cf); free(ab); free(nb);
        }
        { char *_cf = go_cfmt("            break;\n"); s = go_ca(s, _cf); free(_cf); }
    }
    if(unk_pm) {
        char *oa = go_cfmt("out->value.%s", go_flat_ir_member_token(unk_pm));
        char *body = arm_prim_from(unk_un, unk_pm, "in->value.choice.unknown",
                                   oa);
        free(oa);
        { char *_cf = go_cfmt("        case (int32_t)%s_PR_unknown:\n", prbase); s = go_ca(s, _cf); free(_cf); }
        s = go_ca(s, body);
        s = go_ca(s, "            break;\n");
        free(body);
    }
    { char *_cf = go_cfmt("        case (int32_t)%s_PR_NOTHING:\n", prbase); s = go_ca(s, _cf); free(_cf); }
    { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_CHOICE_NOTHING, \"%s\", \"value\", NULL);\n", label); s = go_ca(s, _cf); free(_cf); }
    { char *_cf = go_cfmt("        default:\n"); s = go_ca(s, _cf); free(_cf); }
    { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_CHOICE_BAD, \"%s\", \"value\", \"present=%%d\", (int)in->value.present);\n", label); s = go_ca(s, _cf); free(_cf); }
    { char *_cf = go_cfmt("        }\n    }\n"); s = go_ca(s, _cf); free(_cf); }
    free(prbase); free(idrd); free(tb_);
    if(vopt) {
        char *alloc = go_cfmt(
            "        out->value = asn1cgo_arena_alloc(ar, sizeof(*out->value), _Alignof(max_align_t));\n"
            "        if (!out->value) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"value\", NULL);\n"
            "        out->value->present = ", label);
        s = go_conv_replace_all(s, "in->value.", "in->value->");
        s = go_conv_replace_all(s, "        out->value.present = ", alloc);
        s = go_conv_replace_all(s, "out->value.", "out->value->");
        free(alloc);
    }
    free(label);
    /* after the rename: an extra member may itself be named `value` or
     * `criticality`. The members besides the id, the criticality and the open
     * type convert exactly as the members of a plain SEQUENCE do. */
    s = go_conv_ioc_rename(s, cid);
    for(int i = 0, nm = go_flat_ir_members(t); i < nm; i++) {
        void *m = go_flat_ir_member(t, i);
        if(!go_conv_ioc_is_extra(rows[0], go_flat_ir_member_token(m))) continue;
        char *body = member_from(t, m, "in->", "out->");
        s = go_ca(s, body);
        free(body);
    }
    free(rows);
    return s;
}

/* The public per-node from_body entry (go_conv_to.c's emit driver uses it). */
char *
go_conv_from_node(void *t, int scc) {
    (void)scc;   /* guards are placed at call sites, not here */
    return node_from_body(t);
}
