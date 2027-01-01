/*
 * go_conv_to.c — the `_to_tree` emission (Flat -> tree; per-type comparison,
 * Flat CHOICE layout and native-width INTEGER Flat/
 * per-SCC depth, NULL-alt and Flat naming) and the go_conv_emit driver (the cspec layout rule cspec package layout).
 *
 * The Flat IR (go_flat.c) is the single structural source: each IR node
 * emits ONE converter pair, its body driven by node kind + member kinds.
 * The tree-side accessor paths come from the SAME member tokens the Flat
 * carries (the Flat nests exactly as the asn1c .h nests):
 *   prim/ref member       in-><tok>            out-><tok>
 *   {items,count} member  in-><tok>.items/.count   out-><tok>.list
 *   nested wrapper member in-><tok>.<inner>    out-><tok>.<inner>
 *   CHOICE node           in->present / in-><alt>   out->present /
 *                         out->choice.<alt> (pointer alt: calloc first)
 *   leaf node             bare typedef value mirror
 *
 * SCC membership is computed HERE from the IR: a node is
 * recursion-SCC iff it can reach itself through ref edges (self-reachability
 * DFS over one-hop edges — ref members, seqof elements, alias targets,
 * nested-wrapper members; equivalent to Tarjan membership for "in a cycle").
 * SCC nodes get the depth guard at converter entry/exit; nothing else does.
 *
 * Naming: all identifiers derive from the IR cid (= the walk's GO_MKID
 * output, run prefix included per the per-spec prefix rule) via go_conv_tree_base
 * (go_conv_internal.h).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#include <errno.h>
#include <dirent.h>
#include <stdint.h>

#include "asn1c_internal.h"     /* arg_t (required before asn1c_misc.h) */
#include "asn1c_misc.h"         /* asn1c_prefix (per-spec prefix) */

#include "go_conv.h"
#include "go_conv_internal.h"

/* The IR surface (go_flat.c, post-walk contract) is declared in go_conv.h
 * (the flat_type and flat_member prototypes; go_conv_internal.h includes it). */


/* go_conv_from.c per-node body emitter (this TU's mirror partner). */
extern char *go_conv_from_node(void *t, int scc);

/* ---------------------------------------------------------------------------
 * IR index helpers (indices are stable post-walk; pointer identity too).
 * ------------------------------------------------------------------------- */
static int
ir_ix_of(const void *t) {
    return go_flat_ir_index((const flat_type *)t);
}

static void *
ir_resolve_ix(const char *ref) {
    void *r = go_conv_ir_ref_resolve(ref);
    return r;
}

/* ---------------------------------------------------------------------------
 * SCC: self-reachability over one-hop ref edges.
 * One-hop edges of a node:
 *   - alias: its alias_of target
 *   - named seqof: its element target (when a ref)
 *   - members: a REF member's resolved target; a NESTED member points at a
 *     wrapper node — a seqof wrapper contributes its element target, a
 *     struct/choice wrapper (inline CHOICE, value union) contributes ITS
 *     members' edges recursively (nested_only nodes have no independent
 *     lifetime; recursion through them is still unbounded).
 * A node is in a recursion SCC iff it reaches itself by >=1 edge.
 * ------------------------------------------------------------------------- */

/* add-target accumulator for ir_neighbors (NO nested functions in this TU:
 * clang-13 — the sanitizer build's compiler — rejects nested function
 * definitions, a GNU extension; a static helper + ctx struct keeps the same
 * shape portable). */
typedef struct {
    int *out;
    int n;      /* the IR type count (index bound)    */
    int cap;    /* out[] capacity                     */
    int c;      /* neighbors written so far           */
} ir_nb_ctx;

/* each neighbor once: a type may refer to one type many times, and out[]
 * has one slot for each type (a list cut at cap lost the later edges, a
 * recursion among them included) */
static void
ir_nb_put(ir_nb_ctx *nb, int ix) {
    if(ix < 0 || ix >= nb->n) return;
    for(int i = 0; i < nb->c; i++)
        if(nb->out[i] == ix) return;
    if(nb->c < nb->cap) nb->out[nb->c++] = ix;
}

static void
ir_nb_add(ir_nb_ctx *nb, const char *ref) {
    void *r = ir_resolve_ix(ref);
    if(r) ir_nb_put(nb, ir_ix_of(r));
}

/* emit neighbor indices of node t into out (cap n); returns count */
static int
ir_neighbors(void *t, int *out, int cap) {
    int n = go_flat_ir_n_types();
    ir_nb_ctx nb = { out, n, cap, 0 };
    if(go_flat_ir_is_alias(t)) {
        ir_nb_add(&nb, go_flat_ir_alias_of(t));
        return nb.c;
    }
    if(go_flat_ir_is_seqof(t)) {
        if(!go_flat_ir_elem_prim(t))
            ir_nb_add(&nb, go_flat_ir_elem(t));
        return nb.c;
    }
    if(go_flat_ir_is_leaf(t)) return nb.c;
    int nm = go_flat_ir_members(t);
    for(int i = 0; i < nm; i++) {
        void *m = go_flat_ir_member(t, i);
        if(go_flat_ir_member_is_ref(m)) {
            ir_nb_add(&nb, go_flat_ir_member_ref(m));
        } else if(go_flat_ir_member_is_nested(m)) {
            int nix = go_flat_ir_member_nested_ix(m);
            void *nw = (nix >= 0 && nix < n) ? go_flat_ir_type(nix) : NULL;
            if(!nw) continue;
            /* the nested-wrapper edge itself: the OWNER converter runs the
             * wrapper's conversion inline (an SCC edge owner→wrapper; without
             * it a wrapper embedded in a cycle looks acyclic — e.g.
             * an inline CHOICE inside a recursive type) */
            ir_nb_put(&nb, nix);
            if(go_flat_ir_is_seqof(nw)) {
                if(!go_flat_ir_elem_prim(nw))
                    ir_nb_add(&nb, go_flat_ir_elem(nw));
            } else {
                /* wrapper: recurse on its member shape inline (depth 2 is
                 * the deepest the walk mints: value-union alt rows and the
                 * inline-CHOICE under a wrapper; each wrapper member is
                 * ref/prim/nested-seqof only) */
                int wnm = go_flat_ir_members(nw);
                for(int wi = 0; wi < wnm; wi++) {
                    void *wm = go_flat_ir_member(nw, wi);
                    if(go_flat_ir_member_is_ref(wm)) {
                        ir_nb_add(&nb, go_flat_ir_member_ref(wm));
                    } else if(go_flat_ir_member_is_nested(wm)) {
                        int wx = go_flat_ir_member_nested_ix(wm);
                        void *ww = (wx >= 0 && wx < n) ? go_flat_ir_type(wx) : NULL;
                        if(ww && go_flat_ir_is_seqof(ww)
                           && !go_flat_ir_elem_prim(ww))
                            ir_nb_add(&nb, go_flat_ir_elem(ww));
                    }
                }
            }
        }
    }
    return nb.c;
}

/* DFS: does `from` reach `target` through >=1 edge? (visited[] guards) */
static int
 reaches(int from, int target, char *visited, int depth) {
    if(depth > 512) return 0;   /* cycle through non-target nodes: no gain */
    int n = go_flat_ir_n_types();
    int *nb = malloc((size_t)(n > 0 ? n : 1) * sizeof(int));
    if(!nb) { conv_failed_set(); return 0; }
    int c = ir_neighbors(go_flat_ir_type(from), nb, n);
    int hit = 0;
    for(int i = 0; i < c && !hit; i++) {
        int w = nb[i];
        if(w == target) { hit = 1; break; }
        if(visited[w]) continue;
        visited[w] = 1;
        hit = reaches(w, target, visited, depth + 1);
    }
    free(nb);
    return hit;
}

int
go_conv_is_scc(const void *t) {
    static char *scc_flag = NULL;
    static int *scc_ix = NULL;
    static int scc_n = 0;
    int n = go_flat_ir_n_types();
    if(n != scc_n || !scc_flag) {
        free(scc_flag); free(scc_ix);
        scc_flag = calloc((size_t)(n > 0 ? n : 1), 1);
        scc_ix = calloc((size_t)(n > 0 ? n : 1), sizeof(int));
        if(!scc_flag || !scc_ix) { conv_failed_set(); return 0; }
        scc_n = n;
        /* a node is SCC iff it reaches itself (>=1 edge). Do it once,
         * memoized per IR index. */
        for(int v = 0; v < n; v++) {
            char *visited = calloc((size_t)(n > 0 ? n : 1), 1);
            if(!visited) { conv_failed_set(); return 0; }
            visited[v] = 1;   /* the target itself may be re-entered; the
                                 neighbor loop checks w==target first */
            scc_ix[v] = reaches(v, v, visited, 0);
            free(visited);
        }
    }
    int ix = -1;
    for(int i = 0; i < n; i++)
        if(go_flat_ir_type(i) == (const flat_type *)t) { ix = i; break; }
    if(ix < 0) return 0;
    return scc_ix[ix];
}

/* ---------------------------------------------------------------------------
 * Per-node body emission: _to_tree (this TU) — continued below.
 * ------------------------------------------------------------------------- */

/* The copy of a Flat bytes record into a tree OCTET STRING-shaped slot:
 *     if (LEN) { BUF = calloc(1, LEN); if (!BUF) fail; memcpy(BUF, SRC, LEN); }
 * `ind` indents the "if" and its closing brace; `fail` is the argument list
 * of asn1cgo_fail after ASN1CGO_E_ALLOC. For a restricted string / time type
 * (strz: every one) the buffer is allocated even when
 * the value is empty, with a spare byte: the C constraint functions reject a
 * NULL buf ("value not given"), which is what an empty Go string would
 * otherwise produce. Without strz the text is the historical one. */
/* strz 2 / 3 (OBJECT IDENTIFIER / RELATIVE-OID): the Flat bytes are the
 * little-endian arcs and the tree slot (the OBJECT_IDENTIFIER_t that
 * out_buf is the .buf of) is filled by the C arc functions through the
 * asn1cgo_oid_set helper (emitted in the converter preamble); that also
 * sets .size, so the caller's `.size = len` line must be skipped
 * (strz_oid). */
static int
strz_oid(int strz) { return strz == 2 || strz == 3; }

/* the copy of the tree slot also sets .size (OID arcs, INTEGER octets) */
static int
strz_nosize(int strz) { return strz >= 2 && strz != 5; }

static char *
bytes_copy_blk(const char *ind, int strz, const char *len, const char *out_buf,
               const char *in_buf, const char *fail) {
    if(strz_oid(strz)) {
        /* out_buf is "X->buf" or "X.buf": the slot is X */
        size_t n = strlen(out_buf);
        char *slot;
        if(n > 5 && strcmp(out_buf + n - 5, "->buf") == 0) {
            slot = go_cstrdup(out_buf);
            slot[n - 5] = 0;
        } else {
            slot = go_cfmt("&%.*s", (int)(n - 4), out_buf);
        }
        char *r = go_cfmt("%s{\n%s    int orc = asn1cgo_oid_set((void *)(%s), %s, %s, %d);\n"
                       "%s    if (orc) return asn1cgo_fail(err, orc == -2 ? ASN1CGO_E_ALLOC : ASN1CGO_E_CONSTRAINT, %s);\n%s}\n",
                       ind, ind, slot, in_buf, len, strz == 3, ind, fail, ind);
        free(slot);
        return r;
    }
    if(strz == 4) {
        /* INTEGER_t content octets: the shortest two's complement form of
         * the value (empty is 0), written with its size */
        size_t n = strlen(out_buf);
        char *osz = go_cfmt("%.*ssize", (int)(n - 3), out_buf);
        char *r = go_cfmt("%s{\n%s    size_t n_ = 0;\n"
                       "%s    const uint8_t *p_ = asn1cgo_int_trim(%s, %s, &n_);\n"
                       "%s    %s = (uint8_t *)asn1cgo_calloc(1, n_);\n"
                       "%s    if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, %s);\n"
                       "%s    memcpy(%s, p_, n_);\n%s    %s = n_;\n%s}\n",
                       ind, ind, ind, in_buf, len, ind, out_buf, ind, out_buf,
                       fail, ind, out_buf, ind, osz, ind);
        free(osz);
        return r;
    }
    if(strz)
        return go_cfmt("%s{\n%s    %s = (uint8_t *)asn1cgo_calloc(1, %s + 1);\n"
                    "%s    if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, %s);\n"
                    "%s    if (%s) memcpy(%s, %s, %s);\n%s}\n",
                    ind, ind, out_buf, len, ind, out_buf, fail,
                    ind, len, out_buf, in_buf, len, ind);
    return go_cfmt("%sif (%s) {\n%s    %s = (uint8_t *)asn1cgo_calloc(1, %s);\n"
                "%s    if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, %s);\n"
                "%s    memcpy(%s, %s, %s);\n%s}\n",
                ind, len, ind, out_buf, len, ind, out_buf, fail,
                ind, out_buf, in_buf, len, ind);
}

/* BIT STRING buffer copy: BIT_STRING_constraint rejects a NULL buf even
 * for size 0 (a zero-length BIT STRING is a valid value), so the buffer is
 * always allocated (at least one byte); only `len` bytes are copied. */
static char *
bits_copy_blk(const char *ind, const char *len, const char *out_buf,
              const char *in_buf, const char *fail) {
    return go_cfmt("%s{\n%s    %s = (uint8_t *)asn1cgo_calloc(1, %s ? %s : 1);\n"
                "%s    if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, %s);\n"
                "%s    if (%s) memcpy(%s, %s, %s);\n%s}\n",
                ind, ind, out_buf, len, len, ind, out_buf, fail,
                ind, len, out_buf, in_buf, len, ind);
}

/* tree-side scalar ctype of a Flat prim token, as the emitted casts need it:
 * int64/int32 (NativeInteger/ENUM) -> asn_int_t; uint64 -> asn_uint_t per
 * the comparison set' member casts; double -> double. */
static const char *
tree_scalar(const char *prim) {
    if(prim && strcmp(prim, "double") == 0) return "double";
    if(prim && strcmp(prim, "float") == 0) return "float";
    if(prim && strcmp(prim, "_bool32") == 0) return "BOOLEAN_t";
    if(prim && strcmp(prim, "_null32") == 0) return "NULL_t";
    if(prim && strcmp(prim, "uint64_t") == 0) return "asn_uint_t";
    /* BOOLEAN mapping row: the tree member is BOOLEAN_t (int), not long. An
     * INT32 prim here is a BOOLEAN leaf or an ENUM inline member; ENUM tree
     * members are long (NativeInteger) — distinguish by the FLAT-vs-tree
     * context at the call sites (this helper only serves BOOLEAN leaves). */
    return "asn_int_t";
}

/* FT_NESTED member arm: the member's nested node under token <tok>.
 *   seqof wrapper       -> SEQ OF loop (to_tree template): items calloc + ASN_SEQUENCE_ADD
 *                          onto out-><tok>.list, ASN_STRUCT_FREE on both
 *                          failure paths (comparison shape)
 *   struct/choice w.    -> descend one accessor level (in-><tok> / out-><tok>)
 *                          over the wrapper's members; a CHOICE wrapper emits
 *                          its own switch (nested CHOICE under a member)
 * Wrapper slots are never starred on the Flat side except the inline
 * SEQ OF/CHOICE under OPTIONAL (stars=1 -> calloc wrapper first). */
static char *
arm_nested_to(void *t, void *m, const char *in_acc, const char *out_acc);

/* CHOICE body switch emitter (a CHOICE node OR a nested CHOICE wrapper with
 * is_choice). `in_sel`/`out_sel` = accessor of the CHOICE holder ("in" for
 * a node; "in-><tok>" for a nested wrapper). PR token base = the CHOICE
 * node's tree base. */
static char *raw_to(int stars, const char *in_acc, const char *out_acc,
                    const char *fail);
static char *arm_prim_to(void *t, void *m, const char *in_acc,
                         const char *out_acc);
static char *choice_switch_to_deref(void *t, const char *in_sel,
                                    const char *out_sel, const char *deref);
static char *
choice_switch_to(void *t, const char *in_sel, const char *out_sel) {
    return choice_switch_to_deref(t, in_sel, out_sel, "->");
}

/* deref = the accessor suffix for descending INTO the CHOICE holder: "."
 * for an inline (by-value) wrapper slot, "->" for the node level and a
 * calloc'd (starred) wrapper slot (the comparison set: a node's in->present /
 * an inline wrapper's in->value.present). */
static char *
choice_switch_to_deref(void *t, const char *in_sel, const char *out_sel,
                       const char *deref) {
    char *label = go_conv_type_label(t);   /* td->name display label */
    char *prbase = go_conv_c_base(t);      /* <P><X>_PR enum base (prefixed) */
    char *s = go_cstrdup("");
    /* present assignments */
    { char *_cf = go_cfmt("    %s%spresent = (%s_PR)%s%spresent;\n", out_sel, deref, prbase, in_sel, deref); s = go_ca(s, _cf); free(_cf); }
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
        /* NULL alt carries no slot, no arm work — bare break. */
        if(go_conv_is_null_alt(go_flat_ir_cid(t), tok)) {
            { char *_cf = go_cfmt("    case %s:\n", pr); s = go_ca(s, _cf); free(_cf); }
            s = go_ca(s, "        break;   /* NULL alt carries no slot */\n");
            free(pr); free(mlab);
            continue;
        }
        if(go_flat_ir_member_is_prim(mtmp)) {
            const char *prim = go_flat_ir_member_prim(mtmp);
            { char *_cf = go_cfmt("    case %s:\n", pr); s = go_ca(s, _cf); free(_cf); }
            if(prim && (strcmp(prim, "asn1cgo_raw_flat") == 0
                        || strcmp(prim, "asn1cgo_cu_flat") == 0)) {
                /* the Unknown alternative (-fopen-type-unknown) */
                char *ia = go_cfmt("%s%s%s", in_sel, deref, tok);
                char *oa = go_cfmt("%s%schoice.%s", out_sel, deref, utok);
                char *body = arm_prim_to(t, mtmp, ia, oa);
                s = go_ca(s, body);
                free(body); free(ia); free(oa);
            } else if(stars && !(go_flat_ir_member_wide(mtmp) && prim
                      && (strcmp(prim, "uint64_t") == 0
                          || strcmp(prim, "int64_t") == 0
                          || strcmp(prim, "int32_t") == 0))) {
                /* a scalar alternative written with RepresentAsPointer: the
                 * Flat slot and the C union member are both pointers, the
                 * member arm allocates the tree slot and copies through it */
                char *ia = go_cfmt("%s%s%s", in_sel, deref, tok);
                char *oa = go_cfmt("%s%schoice.%s", out_sel, deref, utok);
                char *body;
                { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_INTERNAL, \"%s\", \"%s\", \"alt NULL\");\n", ia, label, mlab); s = go_ca(s, _cf); free(_cf); }
                body = arm_prim_to(t, mtmp, ia, oa);
                s = go_ca(s, body);
                free(body); free(ia); free(oa);
            } else if(prim && strcmp(prim, "asn1cgo_bytes_flat") == 0) {
                {
                    char *_len = go_cfmt("%s%s%s.len", in_sel, deref, tok);
                    char *_ob = go_cfmt("%s%schoice.%s.buf", out_sel, deref, utok);
                    char *_ib = go_cfmt("%s%s%s.buf", in_sel, deref, tok);
                    char *_fl = go_cfmt("\"%s\", \"%s\", NULL", label, mlab);
                    char *_cf = bytes_copy_blk("        ", go_flat_ir_member_strz(mtmp), _len, _ob, _ib, _fl);
                    s = go_ca(s, _cf); free(_cf); free(_len); free(_ob); free(_ib); free(_fl);
                }
                if(!strz_nosize(go_flat_ir_member_strz(mtmp)))
                    { char *_cf = go_cfmt("        %s%schoice.%s.size = %s%s%s.len;\n", out_sel, deref, utok, in_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
            } else if(prim && strcmp(prim, "asn1cgo_bits_flat") == 0) {
                {
                    char *_len = go_cfmt("%s%s%s.len", in_sel, deref, tok);
                    char *_ob = go_cfmt("%s%schoice.%s.buf", out_sel, deref, utok);
                    char *_ib = go_cfmt("%s%s%s.buf", in_sel, deref, tok);
                    char *_fl = go_cfmt("\"%s\", \"%s\", NULL", label, mlab);
                    char *_cf = bits_copy_blk("        ", _len, _ob, _ib, _fl);
                    s = go_ca(s, _cf); free(_cf); free(_len); free(_ob); free(_ib); free(_fl);
                }
                { char *_cf = go_cfmt("        %s%schoice.%s.size = %s%s%s.len;\n        %s%schoice.%s.bits_unused = (int)%s%s%s.bits_unused;\n", out_sel, deref, utok, in_sel, deref, tok, out_sel, deref, utok, in_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
            } else if(go_flat_ir_member_wide(mtmp) && prim
                      && (strcmp(prim, "uint64_t") == 0 || strcmp(prim, "int64_t") == 0
                          || strcmp(prim, "int32_t") == 0)) {
                /* INTEGER_t/ENUMERATED_t-backed wide alt (range beyond native long) */
                int u = strcmp(prim, "uint64_t") == 0;
                const char *fn = u ? "asn_umax2INTEGER" : "asn_imax2INTEGER";
                const char *ct = u ? "uintmax_t" : "intmax_t";
                if(stars) {
                    { char *_cf = go_cfmt("        if (!%s%s%s) return asn1cgo_fail(err, ASN1CGO_E_INTERNAL, \"%s\", \"%s\", \"alt NULL\");\n", in_sel, deref, tok, label, mlab); s = go_ca(s, _cf); free(_cf); }
                    { char *_cf = go_cfmt("        %s%schoice.%s = asn1cgo_calloc(1, sizeof(*%s%schoice.%s));\n", out_sel, deref, utok, out_sel, deref, utok); s = go_ca(s, _cf); free(_cf); }
                    { char *_cf = go_cfmt("        if (!%s%schoice.%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_sel, deref, utok, label, mlab); s = go_ca(s, _cf); free(_cf); }
                    { char *_cf = go_cfmt("        if (%s((INTEGER_t *)%s%schoice.%s, (%s)*%s%s%s) != 0)\n", fn, out_sel, deref, utok, ct, in_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
                } else {
                    { char *_cf = go_cfmt("        if (%s((INTEGER_t *)&%s%schoice.%s, (%s)%s%s%s) != 0)\n", fn, out_sel, deref, utok, ct, in_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
                }
                { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", \"%s failed\");\n", label, mlab, fn); s = go_ca(s, _cf); free(_cf); }
            } else {
                /* inline scalar alt slot: by value (leaf CHOICEs are all
                 * inline; long/int32/double) */
                const char *ct = tree_scalar(prim);
                { char *_cf = go_cfmt("        %s%schoice.%s = (%s)%s%s%s;\n", out_sel, deref, utok, ct, in_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
            }
            s = go_ca(s, "        break;\n");
            free(pr); free(mlab);
            continue;
        }
        /* ref alt (or nested alt): an inline slot carries the alt by value;
         * a pointer slot callocs (the to_tree CHOICE pointer-alt rule =
         * OPTIONAL alloc). */
        const char *ref = go_flat_ir_member_ref(mtmp);
        void *r = go_flat_ir_member_is_ref(mtmp) && ref
                       ? ir_resolve_ix(ref) : NULL;
        if(!r && !go_flat_ir_member_is_nested(mtmp)) {
            fprintf(stderr, "asn1cgo: conv: choice alt %s of %s unresolved\n",
                    tok, label);
            conv_failed_set();
            free(pr); free(mlab);
            continue;
        }
        char *rb = r ? go_conv_tree_base(r) : go_cstrdup("");
        { char *_cf = go_cfmt("    case %s:\n", pr); s = go_ca(s, _cf); free(_cf); }
        if(stars) {
            if(!r || !*rb) {
                { char *_cf = go_cfmt("        if (!%s%s%s) return asn1cgo_fail(err, ASN1CGO_E_INTERNAL, \"%s\", \"%s\", \"alt NULL\");\n", in_sel, deref, tok, label, mlab); s = go_ca(s, _cf); free(_cf); }
            }
            char *aoc = go_flat_ir_member_c_alias(mtmp)
                ? go_cfmt("(%s_t *)%s%schoice.%s", rb, out_sel, deref, utok)
                : go_cfmt("%s%schoice.%s", out_sel, deref, utok);
            { char *_cf = go_cfmt("        %s%schoice.%s = asn1cgo_calloc(1, sizeof(*%s));\n", out_sel, deref, utok, aoc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (!%s%schoice.%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_sel, deref, utok, label, mlab); s = go_ca(s, _cf); free(_cf); }
            if(go_conv_is_scc(t) && r && go_conv_is_scc(r)) {
                /* the arm declares no local (an unbraced switch arm cannot:
                 * a second guarded arm in the same switch would redeclare);
                 * guard, call, decrement, test inline */
                s = go_ca(s, "        if (++err->depth > ASN1CGO_MAX_DEPTH)\n");
                { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_DEPTH, \"%s\", \"%s\", \"depth > %%d\", ASN1CGO_MAX_DEPTH);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        if (%s_to_tree(%s%s%s, %s, err)) { err->depth--; return err->code; }\n", rb, in_sel, deref, tok, aoc); s = go_ca(s, _cf); free(_cf); }
                s = go_ca(s, "        err->depth--;\n");
            } else {
                { char *_cf = go_cfmt("        if (%s_to_tree(%s%s%s, %s, err)) return err->code;\n", rb, in_sel, deref, tok, aoc); s = go_ca(s, _cf); free(_cf); }
            }
            free(aoc);
        } else {
            if(r && go_conv_is_wide(go_flat_ir_cid(r))) {
                /* wide-INTEGER inline alt (native Flat width); the verb
                 * follows the signedness of the referenced type */
                int u = go_conv_wide_unsigned(r);
                const char *fn = u ? "asn_umax2INTEGER" : "asn_imax2INTEGER";
                const char *ct = u ? "uintmax_t" : "intmax_t";
                { char *_cf = go_cfmt("        if (%s((INTEGER_t *)&%s%schoice.%s, (%s)%s%s%s) != 0)\n", fn, out_sel, deref, utok, ct, in_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", \"%s failed\");\n", label, mlab, fn); s = go_ca(s, _cf); free(_cf); }
            } else if(r && go_flat_ir_is_leaf(r)) {
                /* an inline leaf alt reference (scalar leaf): by value */
                const char *prim = go_flat_ir_prim(r);
                const char *ct = tree_scalar(prim);
                if(prim && strcmp(prim, "uint64_t") == 0) ct = "asn_uint_t";
                if(prim && strcmp(prim, "asn1cgo_raw_flat") == 0) {
                    char *ia = go_cfmt("%s%s%s", in_sel, deref, tok);
                    char *oa = go_cfmt("%s%schoice.%s", out_sel, deref, utok);
                    char *fa = go_cfmt("\"%s\", \"%s\"", label, mlab);
                    char *_cf = raw_to(0, ia, oa, fa);
                    s = go_ca(s, _cf); free(_cf); free(fa); free(ia); free(oa);
                } else if(prim && (strcmp(prim, "asn1cgo_bytes_flat") == 0
                            || strcmp(prim, "asn1cgo_bits_flat") == 0)) {
                    {
                        char *_len = go_cfmt("%s%s%s.len", in_sel, deref, tok);
                        char *_ob = go_cfmt("%s%schoice.%s.buf", out_sel, deref, utok);
                        char *_ib = go_cfmt("%s%s%s.buf", in_sel, deref, tok);
                        char *_fl = go_cfmt("\"%s\", \"%s\", NULL", label, mlab);
                        char *_cf = strcmp(prim, "asn1cgo_bits_flat") == 0
                            ? bits_copy_blk("        ", _len, _ob, _ib, _fl)
                            : bytes_copy_blk("        ", go_flat_ir_strz(r), _len, _ob, _ib, _fl);
                        s = go_ca(s, _cf); free(_cf); free(_len); free(_ob); free(_ib); free(_fl);
                    }
                    if(prim && strcmp(prim, "asn1cgo_bits_flat") == 0)
                        { char *_cf = go_cfmt("        %s%schoice.%s.bits_unused = (int)%s%s%s.bits_unused;\n", out_sel, deref, utok, in_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
                    if(!(strcmp(prim, "asn1cgo_bytes_flat") == 0 && strz_nosize(go_flat_ir_strz(r))))
                        { char *_cf = go_cfmt("        %s%schoice.%s.size = %s%s%s.len;\n", out_sel, deref, utok, in_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
                } else {
                    { char *_cf = go_cfmt("        %s%schoice.%s = (%s)%s%s%s;\n", out_sel, deref, utok, ct, in_sel, deref, tok); s = go_ca(s, _cf); free(_cf); }
                }
            } else {
                if(r && go_conv_is_scc(t) && go_conv_is_scc(r)) {
                    /* depth guard: a by-value CHOICE alt into a recursion-SCC type
                     * (a recursive graph of inline CHOICEs); guard
                     * the entry, call, decrement, test inline. */
                    { char *_cf = go_cfmt("        if (++err->depth > ASN1CGO_MAX_DEPTH) return asn1cgo_fail(err, ASN1CGO_E_DEPTH, \"%s\", \"%s\", \"depth > %%d\", ASN1CGO_MAX_DEPTH);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
                    { char *_cf = go_cfmt("        int itrc = %s_to_tree(&%s%s%s, &%s%schoice.%s, err);\n", rb, in_sel, deref, tok, out_sel, deref, utok); s = go_ca(s, _cf); free(_cf); }
                    s = go_ca(s, "        err->depth--;\n");
                    s = go_ca(s, "        if (itrc) return err->code;\n");
                } else {
                    { char *_cf = go_cfmt("        if (%s_to_tree(&%s%s%s, &%s%schoice.%s, err)) return err->code;\n", rb, in_sel, deref, tok, out_sel, deref, utok); s = go_ca(s, _cf); free(_cf); }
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
            if(g_go_conv_nullalts[i].tree_ptr) {
                /* a NULL alternative written with RepresentAsPointer: the
                 * union member is a NULL_t pointer the encoder reads */
                const char *an = g_go_conv_nullalts[i].tree_member;
                { char *_cf = go_cfmt("        %s%schoice.%s = asn1cgo_calloc(1, sizeof(NULL_t));\n        if (!%s%schoice.%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_sel, deref, an, out_sel, deref, an, label, an); s = go_ca(s, _cf); free(_cf); }
            }
            s = go_ca(s, "        break;\n");
        }
    }
    { char *_cf = go_cfmt("    case %s_PR_NOTHING:\n", prbase); s = go_ca(s, _cf); free(_cf); }
    { char *_cf = go_cfmt("        return asn1cgo_fail(err, ASN1CGO_E_CHOICE_NOTHING, \"%s\", NULL, NULL);\n", label); s = go_ca(s, _cf); free(_cf); }
    s = go_ca(s, "    default:\n");
    { char *_cf = go_cfmt("        return asn1cgo_fail(err, ASN1CGO_E_CHOICE_BAD, \"%s\", NULL, \"present=%%d\", (int)%s%spresent);\n", label, in_sel, deref); s = go_ca(s, _cf); free(_cf); }
    s = go_ca(s, "    }\n");
    free(prbase); free(label);
    return s;
}

/* The child converter fn base of a REF member: the resolved target's tree
 * base; when the target is unresolvable (should never happen — the layout
 * pass fails first), fall back to the ref text. */
static char *
ref_conv_fn(const char *ref, const char *label, const char *tok) {
    void *r = ir_resolve_ix(ref);
    char *b = r ? go_conv_tree_base(r) : NULL;
    if(!b || !*b) {
        fprintf(stderr, "asn1cgo: conv: unresolved ref %s at %s.%s\n",
                ref ? ref : "?", label ? label : "?", tok ? tok : "?");
        conv_failed_set();
        return go_cstrdup("");
    }
    return b;
}

/* struct_members_to (defined after arm_nested_to — they nest into each
 * other through wrapper members). */
static char *struct_members_to(void *t, const char *in_acc, const char *out_acc);

/* IOC dispatch node body (the IOC rule; defined after node_to_body's section). */
static char *ioc_node_to_body(void *t);

/* ---- leaf node ------------------------------------------------------------ */
static char *
leaf_to_body(void *t, const char *label) {
    const char *prim = go_flat_ir_prim(t);
    if(go_conv_is_wide(go_flat_ir_cid(t))) {
        /* wide INTEGER: bare INTEGER_t leaf (uint64/int64 native); the
         * verb follows its signedness */
        int u = go_conv_wide_unsigned(t);
        const char *fn = u ? "asn_umax2INTEGER" : "asn_imax2INTEGER";
        char *s = go_cfmt(
            "    if (%s((INTEGER_t *)out, (%s)*in) != 0)\n"
            "        return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", NULL, \"%s failed\");\n",
            fn, u ? "uintmax_t" : "intmax_t", label, fn);
        return s;
    }
    if(prim && strcmp(prim, "asn1cgo_raw_flat") == 0) {
        char *fa = go_cfmt("\"%s\", NULL", label);
        char *_cf = raw_to(0, "*in", "*out", fa);
        free(fa);
        return _cf;
    }
    if(prim && strcmp(prim, "asn1cgo_bytes_flat") == 0) {
        if(strz_oid(go_flat_ir_strz(t)))
            return go_cfmt(
                "    {\n"
                "        const asn1cgo_bytes_flat *b = (const asn1cgo_bytes_flat *)in;\n"
                "        int orc = asn1cgo_oid_set((void *)out, b->buf, b->len, %d);\n"
                "        if (orc) return asn1cgo_fail(err, orc == -2 ? ASN1CGO_E_ALLOC : ASN1CGO_E_CONSTRAINT, \"%s\", NULL, NULL);\n"
                "    }\n", go_flat_ir_strz(t) == 3, label);
        if(go_flat_ir_strz(t) == 4)
            return go_cfmt(
                "    {\n"
                "        const asn1cgo_bytes_flat *b = (const asn1cgo_bytes_flat *)in;\n"
                "        INTEGER_t *o = (INTEGER_t *)out;\n"
                "        size_t n_ = 0;\n"
                "        const uint8_t *p_ = asn1cgo_int_trim(b->buf, b->len, &n_);\n"
                "        o->buf = (uint8_t *)asn1cgo_calloc(1, n_);\n"
                "        if (!o->buf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", NULL, \"calloc bytes (%%zu)\", n_);\n"
                "        memcpy(o->buf, p_, n_);\n"
                "        o->size = n_;\n"
                "    }\n", label);
        if(go_flat_ir_strz(t))
            return go_cfmt(
                "    {\n"
                "        const asn1cgo_bytes_flat *b = (const asn1cgo_bytes_flat *)in;\n"
                "        %s *o = (%s *)out;\n"
                "        o->buf = (uint8_t *)asn1cgo_calloc(1, b->len + 1);\n"
                "        if (!o->buf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", NULL, \"calloc bytes (%%zu)\", b->len);\n"
                "        if (b->len) memcpy(o->buf, b->buf, b->len);\n"
                "        o->size = b->len;\n"
                "    }\n", go_flat_ir_strz(t) == 5 ? "REAL_t" : "OCTET_STRING_t",
                go_flat_ir_strz(t) == 5 ? "REAL_t" : "OCTET_STRING_t", label);
        return go_cfmt(
            "    {\n"
            "        const asn1cgo_bytes_flat *b = (const asn1cgo_bytes_flat *)in;\n"
            "        OCTET_STRING_t *o = (OCTET_STRING_t *)out;\n"
            "        if (b->len) {\n"
            "            o->buf = (uint8_t *)asn1cgo_calloc(1, b->len);\n"
            "            if (!o->buf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", NULL, \"calloc bytes (%%zu)\", b->len);\n"
            "            memcpy(o->buf, b->buf, b->len);\n"
            "        }\n"
            "        o->size = b->len;\n"
            "    }\n", label);
    }
    if(prim && strcmp(prim, "asn1cgo_bits_flat") == 0) {
        return go_cfmt(
            "    {\n"
            "        const asn1cgo_bits_flat *b = (const asn1cgo_bits_flat *)in;\n"
            "        BIT_STRING_t *o = (BIT_STRING_t *)out;\n"
            "        o->buf = (uint8_t *)asn1cgo_calloc(1, b->len ? b->len : 1);\n"
            "        if (!o->buf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", NULL, \"calloc bits (%%zu)\", b->len);\n"
            "        if (b->len) memcpy(o->buf, b->buf, b->len);\n"
            "        o->size = b->len;\n"
            "        o->bits_unused = (int)b->bits_unused;\n"
            "    }\n", label);
    }
    /* an inline SEQUENCE OF element leaf knows its exact C tree type (long,
     * unsigned long, BOOLEAN_t, NULL_t, double): store through it, so a
     * 4-byte BOOLEAN_t / NULL_t slot is never written as a long. */
    if(go_flat_ir_null_leaf(t))
        return go_cstrdup("    (void)in;\n    *(NULL_t *)out = 0;\n");
    if(go_flat_ir_inline_elem(t) && go_flat_ir_tree_ctype(t)) {
        const char *ct = go_flat_ir_tree_ctype(t);
        if(strcmp(ct, "NULL_t") == 0)
            return go_cstrdup("    (void)in;\n    *(NULL_t *)out = 0;\n");
        return go_cfmt("    *(%s *)out = (%s)*in;\n", ct, ct);
    }
    /* native scalar leaf (bare typedef): int64/uint64 -> long, int32
     * (enum) -> long, double -> double. */
    if(prim && strcmp(prim, "double") == 0)
        return go_cstrdup("    *(double *)out = (double)*in;\n");
    if(prim && strcmp(prim, "float") == 0)
        return go_cstrdup("    *out = *in;\n");
    /* BOOLEAN_t is an int: never write it as a long (8 bytes into a 4-byte
     * slot) */
    if(prim && strcmp(prim, "_bool32") == 0)
        return go_cstrdup("    *(BOOLEAN_t *)out = (BOOLEAN_t)*in;\n");
    return go_cstrdup("    *(asn_int_t *)out = (asn_int_t)*in;\n");
}

/* ---- struct member arms --------------------------------------------------- */

/* Receiver contract — one comment per arm kind, stated once
 * here for this family): every receiver operand the arms emit is an LVALUE
 * ACCESS expression ("in->tok", "out->tok", "in->tok.inner" — the Flat-side
 * verbatim member tokens). Address-of (&) attaches at CALL BOUNDARIES only (a child
 * converter's by-value args, "&in->tok, &out->tok"); storage access within
 * an arm dereferences through the access expression itself. Pointer-slot
 * members (stars=1) pass the pointer VALUE — never &-of-pointer. */

/* FT_PRIM member arm — accessor strings are precomposed by the caller
 * (in_acc/out_acc, e.g. "in->tok" / "out->tok" or a nested-wrapper path). */
/* The reverse of raw_from() (go_conv_from.c) */
static char *
raw_to(int stars, const char *in_acc, const char *out_acc, const char *fail) {
    char *head = stars
        ? go_cfmt("    if (%s) {\n"
                  "        const asn1cgo_raw_flat *rf = %s;\n"
                  "        OPEN_TYPE_raw_t *rv = asn1cgo_calloc(1, sizeof(*rv));\n"
                  "        if (!rv) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, %s, NULL);\n"
                  "        %s = (void *)rv;\n", in_acc, in_acc, fail, out_acc)
        : go_cfmt("    {\n"
                  "        const asn1cgo_raw_flat *rf = &%s;\n"
                  "        OPEN_TYPE_raw_t *rv = (OPEN_TYPE_raw_t *)&%s;\n",
                  in_acc, out_acc);
    char *s = go_cfmt(
        "%s"
        "        rv->codec = (asn_int_t)rf->codec;\n"
        "        if (rf->raw.len) {\n"
        "            rv->raw.buf = (uint8_t *)asn1cgo_calloc(1, rf->raw.len);\n"
        "            if (!rv->raw.buf) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, %s, NULL);\n"
        "            memcpy(rv->raw.buf, rf->raw.buf, rf->raw.len);\n"
        "        }\n"
        "        rv->raw.size = rf->raw.len;\n"
        "    }\n", head, fail);
    free(head);
    return s;
}

static char *
arm_prim_to(void *t, void *m, const char *in_acc, const char *out_acc) {
    const char *prim = go_flat_ir_member_prim(m);
    char *mlab = go_conv_member_label(m);   /* display label (fail args;
                                          * token accessors go through
                                          * in_acc/out_acc — no tok needed) */
    int stars = go_flat_ir_member_stars(m);
    char *label = go_conv_type_label(t);
    char *s = go_cstrdup("");
    if(go_flat_ir_member_wide(m) && prim
       && (strcmp(prim, "uint64_t") == 0 || strcmp(prim, "int64_t") == 0
           || strcmp(prim, "int32_t") == 0)) {
        /* INTEGER_t/ENUMERATED_t-backed wide member (range beyond native long): the same
         * verb pair as the top-level wide leaf. */
        int u = strcmp(prim, "uint64_t") == 0;
        const char *fn = u ? "asn_umax2INTEGER" : "asn_imax2INTEGER";
        const char *ct = u ? "uintmax_t" : "intmax_t";
        if(stars) {
            { char *_cf = go_cfmt("    if (%s) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        %s = asn1cgo_calloc(1, sizeof(*%s));\n", out_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_acc, label, mlab); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (%s((INTEGER_t *)%s, (%s)*%s) != 0)\n", fn, out_acc, ct, in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", \"%s failed\");\n    }\n", label, mlab, fn); s = go_ca(s, _cf); free(_cf); }
        } else {
            { char *_cf = go_cfmt("    if (%s((INTEGER_t *)&%s, (%s)%s) != 0)\n", fn, out_acc, ct, in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", \"%s failed\");\n", label, mlab, fn); s = go_ca(s, _cf); free(_cf); }
        }
        free(mlab); free(label);
        return s;
    }
    if(stars) {
        /* OPTIONAL scalar member (the to_tree OPTIONAL rule): calloc then
         * copy. An
         * OPTIONAL OCTET/BIT STRING member's Flat slot is a pointer to the
         * bytes/bits struct (NULL = absent) — calloc the tree's
         * OCTET_STRING_t/BIT_STRING_t slot and copy (the to_tree OCTET
         * STRING rule). */
        if(prim && strcmp(prim, "asn1cgo_raw_flat") == 0) {
            char *fa = go_cfmt("\"%s\", \"%s\"", label, mlab);
            char *_cf = raw_to(1, in_acc, out_acc, fa);
            s = go_ca(s, _cf); free(_cf); free(fa);
        } else if(prim && strcmp(prim, "asn1cgo_bytes_flat") == 0) {
            { char *_cf = go_cfmt("    if (%s) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        %s = asn1cgo_calloc(1, sizeof(*%s));\n", out_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_acc, label, mlab); s = go_ca(s, _cf); free(_cf); }
            {
                char *_len = go_cfmt("%s->len", in_acc);
                char *_ob = go_cfmt("%s->buf", out_acc);
                char *_ib = go_cfmt("%s->buf", in_acc);
                char *_fl = go_cfmt("\"%s\", \"%s\", NULL", label, mlab);
                char *_cf = bytes_copy_blk("        ", go_flat_ir_member_strz(m), _len, _ob, _ib, _fl);
                s = go_ca(s, _cf); free(_cf); free(_len); free(_ob); free(_ib); free(_fl);
            }
            if(!strz_nosize(go_flat_ir_member_strz(m)))
                { char *_cf = go_cfmt("        %s->size = %s->len;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
            s = go_ca(s, "    }\n");
        } else if(prim && strcmp(prim, "asn1cgo_bits_flat") == 0) {
            { char *_cf = go_cfmt("    if (%s) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        %s = asn1cgo_calloc(1, sizeof(*%s));\n", out_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_acc, label, mlab); s = go_ca(s, _cf); free(_cf); }
            {
                char *_fl = go_cfmt("\"%s\", \"%s\", NULL", label, mlab);
                char *_ob = go_cfmt("%s->buf", out_acc);
                char *_ib = go_cfmt("%s->buf", in_acc);
                char *_len = go_cfmt("%s->len", in_acc);
                char *_cf = bits_copy_blk("        ", _len, _ob, _ib, _fl);
                s = go_ca(s, _cf); free(_cf); free(_fl); free(_ob); free(_ib); free(_len);
            }
            { char *_cf = go_cfmt("        %s->size = %s->len;\n        %s->bits_unused = (int)%s->bits_unused;\n    }\n", out_acc, in_acc, out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
        } else if(prim && strcmp(prim, "uint64_t") == 0) {
            { char *_cf = go_cfmt("    if (%s) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        %s = asn1cgo_calloc(1, sizeof(*%s));\n", out_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_acc, label, mlab); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        *%s = (asn_uint_t)*%s;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
            s = go_ca(s, "    }\n");
        } else {
            const char *ct = tree_scalar(prim);
            { char *_cf = go_cfmt("    if (%s) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        %s = asn1cgo_calloc(1, sizeof(*%s));\n", out_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_acc, label, mlab); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        *%s = (%s)*%s;\n", out_acc, ct, in_acc); s = go_ca(s, _cf); free(_cf); }
            s = go_ca(s, "    }\n");
        }
        free(mlab); free(label);
        return s;
    }
    if(prim && strcmp(prim, "asn1cgo_bytes_flat") == 0) {
        {
            char *_len = go_cfmt("%s.len", in_acc);
            char *_ob = go_cfmt("%s.buf", out_acc);
            char *_ib = go_cfmt("%s.buf", in_acc);
            char *_fl = go_cfmt("\"%s\", \"%s\", NULL", label, mlab);
            char *_cf = bytes_copy_blk("    ", go_flat_ir_member_strz(m), _len, _ob, _ib, _fl);
            s = go_ca(s, _cf); free(_cf); free(_len); free(_ob); free(_ib); free(_fl);
        }
        if(!strz_nosize(go_flat_ir_member_strz(m)))
            { char *_cf = go_cfmt("    %s.size = %s.len;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
    } else if(prim && strcmp(prim, "asn1cgo_bits_flat") == 0) {
        {
            char *_fl = go_cfmt("\"%s\", \"%s\", NULL", label, mlab);
            char *_ob = go_cfmt("%s.buf", out_acc);
            char *_ib = go_cfmt("%s.buf", in_acc);
            char *_len = go_cfmt("%s.len", in_acc);
            char *_cf = bits_copy_blk("    ", _len, _ob, _ib, _fl);
            s = go_ca(s, _cf); free(_cf); free(_fl); free(_ob); free(_ib); free(_len);
        }
        { char *_cf = go_cfmt("    %s.size = %s.len;\n    %s.bits_unused = (int)%s.bits_unused;\n", out_acc, in_acc, out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
    } else if(prim && strcmp(prim, "asn1cgo_cu_flat") == 0) {
        /* the Unknown alternative of a CHOICE (-fopen-type-unknown):
         * CHOICE_unknown_t {asn_int_t codec; asn_int_t index; OCTET_STRING_t
         * raw} from {int64 codec; int64 index; bytes raw} */
        { char *_cf = go_cfmt("    %s.codec = (asn_int_t)%s.codec;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("    %s.index = (asn_int_t)%s.index;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
        {
            char *_len = go_cfmt("%s.raw.len", in_acc);
            char *_ob = go_cfmt("%s.raw.buf", out_acc);
            char *_ib = go_cfmt("%s.raw.buf", in_acc);
            char *_fl = go_cfmt("\"%s\", \"%s\", NULL", label, mlab);
            char *_cf = bytes_copy_blk("    ", 0, _len, _ob, _ib, _fl);
            s = go_ca(s, _cf); free(_cf); free(_len); free(_ob); free(_ib); free(_fl);
        }
        { char *_cf = go_cfmt("    %s.raw.size = %s.raw.len;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
    } else if(prim && strcmp(prim, "asn1cgo_raw_flat") == 0) {
        /* the Unknown alternative (-fopen-type-unknown): OPEN_TYPE_raw_t
         * {asn_int_t codec; OCTET_STRING_t raw} from {int64 codec; bytes raw} */
        { char *_cf = go_cfmt("    %s.codec = (asn_int_t)%s.codec;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
        {
            char *_len = go_cfmt("%s.raw.len", in_acc);
            char *_ob = go_cfmt("%s.raw.buf", out_acc);
            char *_ib = go_cfmt("%s.raw.buf", in_acc);
            char *_fl = go_cfmt("\"%s\", \"%s\", NULL", label, mlab);
            char *_cf = bytes_copy_blk("    ", 0, _len, _ob, _ib, _fl);
            s = go_ca(s, _cf); free(_cf); free(_len); free(_ob); free(_ib); free(_fl);
        }
        { char *_cf = go_cfmt("    %s.raw.size = %s.raw.len;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
    } else if(prim && strcmp(prim, "double") == 0) {
        { char *_cf = go_cfmt("    %s = (double)%s;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
    } else if(prim && strcmp(prim, "float") == 0) {
        { char *_cf = go_cfmt("    %s = (float)%s;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
    } else if(prim && strcmp(prim, "uint64_t") == 0) {
        { char *_cf = go_cfmt("    %s = (asn_uint_t)%s;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
    } else {
        { char *_cf = go_cfmt("    %s = (%s)%s;\n", out_acc, tree_scalar(prim), in_acc); s = go_ca(s, _cf); free(_cf); }
    }
    free(mlab); free(label);
    return s;
}

/* FT_REF member arm. The target drives the shape:
 *   wide leaf  -> wide-INTEGER verb pair (calloc ptr if OPTIONAL)
 *   bytes/bits leaf -> inline copy (to_tree OCTET/BIT STRING rule) (+ ptr OPTIONAL)
 *   scalar leaf -> scalar copy (+ ptr OPTIONAL)
 *   constructed (struct/choice/seqof/alias) -> child call
 *       pointer slot (stars)  : OPTIONAL-template calloc + call
 *       inline slot (no stars): direct byvalue call
 * Depth guard: when the EDGE target is an SCC member and the caller
 * node is an SCC member, the call carries the guard (the comparison set's call-site
 * form). */
static char *
arm_ref_to(void *t, void *m, const char *in_acc, const char *out_acc) {
    char *mlab = go_conv_member_label(m);   /* display label (fail args) */
    const char *ref = go_flat_ir_member_ref(m);
    int stars = go_flat_ir_member_stars(m);
    void *r = ir_resolve_ix(ref);
    char *label = go_conv_type_label(t);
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
    int t_scc = go_conv_is_scc(t);
    int r_scc = go_conv_is_scc(r);

    if(go_flat_ir_is_leaf(r)) {
        const char *prim = go_flat_ir_prim(r);
        if(go_conv_is_wide(go_flat_ir_cid(r))) {
            /* wide INTEGER ref (leaf INTEGER_t; OPTIONAL = ptr star); the
             * verb follows the signedness of the referenced type */
            int u = go_conv_wide_unsigned(r);
            const char *fn = u ? "asn_umax2INTEGER" : "asn_imax2INTEGER";
            const char *ct = u ? "uintmax_t" : "intmax_t";
            if(stars) {
                { char *_cf = go_cfmt("    if (%s) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        %s = asn1cgo_calloc(1, sizeof(*%s));\n", out_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_acc, label, mlab); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        if (%s((INTEGER_t *)%s, (%s)*%s) != 0)\n", fn, out_acc, ct, in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", \"%s failed\");\n", label, mlab, fn); s = go_ca(s, _cf); free(_cf); }
                s = go_ca(s, "    }\n");
            } else {
                { char *_cf = go_cfmt("    if (%s((INTEGER_t *)&%s, (%s)%s) != 0)\n", fn, out_acc, ct, in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", \"%s failed\");\n", label, mlab, fn); s = go_ca(s, _cf); free(_cf); }
            }
        } else if(prim && strcmp(prim, "asn1cgo_raw_flat") == 0) {
            char *fa = go_cfmt("\"%s\", \"%s\"", label, mlab);
            char *_cf = raw_to(stars, in_acc, out_acc, fa);
            s = go_ca(s, _cf); free(_cf); free(fa);
        } else if(prim && strcmp(prim, "asn1cgo_bytes_flat") == 0) {
            /* inline bytes leaf reference: the tree member IS an
             * OCTET_STRING_t; copy in place (a starred slot callocs it). */
            if(stars) {
                { char *_cf = go_cfmt("    if (%s) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        %s = asn1cgo_calloc(1, sizeof(*%s));\n", out_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_acc, label, mlab); s = go_ca(s, _cf); free(_cf); }
                {
                    char *_len = go_cfmt("%s->len", in_acc);
                    char *_ob = go_cfmt("%s->buf", out_acc);
                    char *_ib = go_cfmt("%s->buf", in_acc);
                    char *_fl = go_cfmt("\"%s\", \"%s\", NULL", label, mlab);
                    char *_cf = bytes_copy_blk("        ", go_flat_ir_strz(r), _len, _ob, _ib, _fl);
                    s = go_ca(s, _cf); free(_cf); free(_len); free(_ob); free(_ib); free(_fl);
                }
                if(!strz_nosize(go_flat_ir_strz(r)))
                    { char *_cf = go_cfmt("        %s->size = %s->len;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
                s = go_ca(s, "    }\n");
            } else {
                {
                    char *_len = go_cfmt("%s.len", in_acc);
                    char *_ob = go_cfmt("%s.buf", out_acc);
                    char *_ib = go_cfmt("%s.buf", in_acc);
                    char *_fl = go_cfmt("\"%s\", \"%s\", NULL", label, mlab);
                    char *_cf = bytes_copy_blk("    ", go_flat_ir_strz(r), _len, _ob, _ib, _fl);
                    s = go_ca(s, _cf); free(_cf); free(_len); free(_ob); free(_ib); free(_fl);
                }
                if(!strz_nosize(go_flat_ir_strz(r)))
                    { char *_cf = go_cfmt("    %s.size = %s.len;\n", out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
            }
        } else if(prim && strcmp(prim, "asn1cgo_bits_flat") == 0) {
            if(stars) {
                { char *_cf = go_cfmt("    if (%s) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        %s = asn1cgo_calloc(1, sizeof(*%s));\n", out_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_acc, label, mlab); s = go_ca(s, _cf); free(_cf); }
                {
                    char *_fl = go_cfmt("\"%s\", \"%s\", NULL", label, mlab);
                    char *_ob = go_cfmt("%s->buf", out_acc);
                    char *_ib = go_cfmt("%s->buf", in_acc);
                    char *_len = go_cfmt("%s->len", in_acc);
                    char *_cf = bits_copy_blk("        ", _len, _ob, _ib, _fl);
                    s = go_ca(s, _cf); free(_cf); free(_fl); free(_ob); free(_ib); free(_len);
                }
                { char *_cf = go_cfmt("        %s->size = %s->len;\n        %s->bits_unused = (int)%s->bits_unused;\n", out_acc, in_acc, out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
                s = go_ca(s, "    }\n");
            } else {
                {
                    char *_fl = go_cfmt("\"%s\", \"%s\", NULL", label, mlab);
                    char *_ob = go_cfmt("%s.buf", out_acc);
                    char *_ib = go_cfmt("%s.buf", in_acc);
                    char *_len = go_cfmt("%s.len", in_acc);
                    char *_cf = bits_copy_blk("    ", _len, _ob, _ib, _fl);
                    s = go_ca(s, _cf); free(_cf); free(_fl); free(_ob); free(_ib); free(_len);
                }
                { char *_cf = go_cfmt("    %s.size = %s.len;\n    %s.bits_unused = (int)%s.bits_unused;\n", out_acc, in_acc, out_acc, in_acc); s = go_ca(s, _cf); free(_cf); }
            }
        } else {
            /* scalar leaf reference: the tree member is the scalar itself
             * (long/int32/double); a named leaf typedef on the Flat side. */
            if(stars) {
                const char *ct = tree_scalar(prim);
                if(prim && strcmp(prim, "uint64_t") == 0) ct = "asn_uint_t";
                { char *_cf = go_cfmt("    if (%s) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        %s = asn1cgo_calloc(1, sizeof(*%s));\n", out_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_acc, label, mlab); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        *%s = (%s)*%s;\n", out_acc, ct, in_acc); s = go_ca(s, _cf); free(_cf); }
                s = go_ca(s, "    }\n");
            } else {
                const char *ct = tree_scalar(prim);
                if(prim && strcmp(prim, "uint64_t") == 0) ct = "asn_uint_t";
                { char *_cf = go_cfmt("    %s = (%s)%s;\n", out_acc, ct, in_acc); s = go_ca(s, _cf); free(_cf); }
            }
        }
        free(mlab); free(rb); free(rflat); free(label);
        return s;
    }

    /* constructed target: a NAMED SEQUENCE OF reference member delegates
     * to the named type's own converter (the to_tree nested-member template:
     * X_to_tree(&in->m, &out->m, err) — the reference names a top-level
     * type assignment whose conv pair is emitted; inlining its loop here
     * would duplicate that converter). ANONYMOUS inline SEQ-OF members ride
     * arm_nested_to's inline loop instead (no named conv exists for them).
     * The generic child-call tail below handles this case unchanged. */

    /* constructed target: child converter call */
    int guarded = t_scc && r_scc;   /* an edge inside the recursion SCC */
    if(stars) {
        /* a member typed by a named instance (struct N1 *): N1_t is a typedef
         * of the instance, struct N1 is never defined; use the instance type */
        char *oc = go_flat_ir_member_c_alias(m) ? go_cfmt("(%s_t *)%s", rb, out_acc) : go_cstrdup(out_acc);
        { char *_cf = go_cfmt("    if (%s) {\n", in_acc); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        %s = asn1cgo_calloc(1, sizeof(*%s));\n", out_acc, oc); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_acc, label, mlab); s = go_ca(s, _cf); free(_cf); }
        if(guarded) {
            s = go_ca(s, "        if (++err->depth > ASN1CGO_MAX_DEPTH)\n");
            { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_DEPTH, \"%s\", \"%s\", \"depth > %%d\", ASN1CGO_MAX_DEPTH);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        int rc = %s_to_tree(%s, %s, err);\n", rb, in_acc, oc); s = go_ca(s, _cf); free(_cf); }
            s = go_ca(s, "        err->depth--;\n");
            s = go_ca(s, "        if (rc) return err->code;\n");
        } else {
            { char *_cf = go_cfmt("        if (%s_to_tree(%s, %s, err)) return err->code;\n", rb, in_acc, oc); s = go_ca(s, _cf); free(_cf); }
        }
        s = go_ca(s, "    }\n");
        free(oc);
    } else {
        /* inline slot: NON-OPTIONAL but possibly a POINTER tree member
         * (EXPLICIT-tag recursion break — in->tok is a pointer; out->tok is
         * calloc'd by this arm) is carried as stars=1 above; a true inline
         * by-value call needs no alloc. But a NON-OPTIONAL EXPLICIT member
         * whose Flat slot is a POINTER (in->%s non-NULL when present —
         * always) is stars=1. Here: plain by-value child call — receivers
         * are lvalue accesses ("in->tok"/"out->tok"); & attaches at this
         * call boundary only. */
        if(guarded) {
            char *root_label = label;
            /* the guard labels the SCC root (the ROOT type, not the member
             * owner, when the edge returns to it) */
            s = go_ca(s, "    if (++err->depth > ASN1CGO_MAX_DEPTH)\n");
            { char *_cf = go_cfmt("        return asn1cgo_fail(err, ASN1CGO_E_DEPTH, \"%s\", \"%s\", \"depth > %%d\", ASN1CGO_MAX_DEPTH);\n", root_label, mlab); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("    int rc = %s_to_tree(&%s, &%s, err);\n", rb, in_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
            s = go_ca(s, "    err->depth--;\n");
            s = go_ca(s, "    if (rc) return err->code;\n");
        } else {
            { char *_cf = go_cfmt("    if (%s_to_tree(&%s, &%s, err)) return err->code;\n", rb, in_acc, out_acc); s = go_ca(s, _cf); free(_cf); }
        }
    }
    free(mlab); free(rb); free(rflat); free(label);
    return s;
}

/* FT_NESTED member arm implementation (declared above choice_switch_to).
 * struct_members_to is defined below (mutual recursion via prototype). */
static char *
arm_nested_to(void *t, void *m, const char *in_acc, const char *out_acc) {
    const char *tok = go_flat_ir_member_token(m);
    char *mlab = go_conv_member_label(m);   /* display label (fail args) */
    int stars = go_flat_ir_member_stars(m);
    int nix = go_flat_ir_member_nested_ix(m);
    void *n = (nix >= 0 && nix < go_flat_ir_n_types())
                  ? go_flat_ir_type(nix) : NULL;
    char *label = go_conv_type_label(t);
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
        const char *set_add_n = go_flat_ir_is_set_of(n) ? "ASN_SET_ADD" : "ASN_SEQUENCE_ADD";
        /* {items,count} wrapper: SEQ-OF loop onto the .h's nested list. The
         * tree list accessor: out_sel->list (the .h nests an anonymous
         * A_SEQUENCE_OF wrapper under the same token). */
        const char *elem = go_flat_ir_elem(n);
        if(go_flat_ir_elem_prim(n)) {
            fprintf(stderr,
                    "asn1cgo: conv: SEQUENCE (OF primitive %s) at %s.%s has "
                    "no authored template (fail loud)\n",
                    elem ? elem : "?", label, mlab);
            conv_failed_set();
        }
        void *rt = ir_resolve_ix(elem);
        char *rb = rt ? go_conv_tree_base(rt) : NULL;
        char *rflat = rt ? go_conv_flat_name(rt) : NULL;
        if(!rb || !*rb) {
            fprintf(stderr, "asn1cgo: conv: unresolved seqof elem %s at %s\n",
                    elem ? elem : "?", label);
            conv_failed_set();
            free(mlab); free(label); free(in_sel); free(out_sel);
            return s;
        }
        const int inl = rt && go_flat_ir_inline_elem(rt);
        char *frs = inl ? go_cstrdup("") : go_cfmt("ASN_STRUCT_FREE(asn_DEF_%s, item); ", rb);
        if(stars) {
            /* OPTIONAL inline SEQ OF: the Flat side carries *{items,count};
             * calloc the tree wrapper, loop into it. */
            { char *_cf = go_cfmt("    if (%s) {\n", in_sel); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        %s = asn1cgo_calloc(1, sizeof(*%s));\n", out_sel, out_sel); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_sel, label, mlab); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        for (size_t i = 0; i < %s->count; i++) {\n", in_sel); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("            %s_t *item = asn1cgo_calloc(1, sizeof(*item));\n", rb); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("            if (!item) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
            if(inl) { char *_cf = go_cfmt("            if (%s(&%s->list, item) != 0) { free(item); return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL); }\n", set_add_n, out_sel, label, mlab); s = go_ca(s, _cf); free(_cf); }
            if(go_conv_is_scc(t) && go_conv_is_scc(rt)) {
                /* depth guard: guard, call, decrement, test inline (the depth must
                 * NOT leak past the loop iteration) */
                { char *_cf = go_cfmt("            if (++err->depth > ASN1CGO_MAX_DEPTH) { %sreturn asn1cgo_fail(err, ASN1CGO_E_DEPTH, \"%s\", \"%s\", \"depth > %%d\", ASN1CGO_MAX_DEPTH); }\n", frs, label, mlab); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("            int itrc = %s_to_tree(&%s->items[i], item, err);\n", rb, in_sel); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("            if (itrc) { %sreturn err->code; }\n", frs); s = go_ca(s, _cf); free(_cf); }
            } else {
                { char *_cf = go_cfmt("            if (%s_to_tree(&%s->items[i], item, err)) { %sreturn err->code; }\n", rb, in_sel, frs); s = go_ca(s, _cf); free(_cf); }
            }
            if(!inl) { char *_cf = go_cfmt("            if (%s(&%s->list, item) != 0) { ASN_STRUCT_FREE(asn_DEF_%s, item); return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL); }\n", set_add_n, out_sel, rb, label, mlab); s = go_ca(s, _cf); free(_cf); }
            if(go_conv_is_scc(t) && go_conv_is_scc(rt))
                s = go_ca(s, "            err->depth--;\n");
            s = go_ca(s, "        }\n    }\n");
        } else {
            { char *_cf = go_cfmt("    for (size_t i = 0; i < %s.count; i++) {\n", in_sel); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        %s_t *item = asn1cgo_calloc(1, sizeof(*item));\n", rb); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (!item) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", label, mlab); s = go_ca(s, _cf); free(_cf); }
            if(inl) { char *_cf = go_cfmt("        if (%s(&%s.list, item) != 0) { free(item); return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL); }\n", set_add_n, out_sel, label, mlab); s = go_ca(s, _cf); free(_cf); }
            if(go_conv_is_scc(t) && go_conv_is_scc(rt)) {
                /* depth guard: guard, call, decrement, test inline (mirror of the
                 * starred form; no depth leak past the iteration) */
                { char *_cf = go_cfmt("        if (++err->depth > ASN1CGO_MAX_DEPTH) { %sreturn asn1cgo_fail(err, ASN1CGO_E_DEPTH, \"%s\", \"%s\", \"depth > %%d\", ASN1CGO_MAX_DEPTH); }\n", frs, label, mlab); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        int itrc = %s_to_tree(&%s.items[i], item, err);\n", rb, in_sel); s = go_ca(s, _cf); free(_cf); }
                { char *_cf = go_cfmt("        if (itrc) { %sreturn err->code; }\n", frs); s = go_ca(s, _cf); free(_cf); }
            } else {
                { char *_cf = go_cfmt("        if (%s_to_tree(&%s.items[i], item, err)) { %sreturn err->code; }\n", rb, in_sel, frs); s = go_ca(s, _cf); free(_cf); }
            }
            if(!inl) { char *_cf = go_cfmt("        if (%s(&%s.list, item) != 0) { ASN_STRUCT_FREE(asn_DEF_%s, item); return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL); }\n", set_add_n, out_sel, rb, label, mlab); s = go_ca(s, _cf); free(_cf); }
            if(go_conv_is_scc(t) && go_conv_is_scc(rt))
                s = go_ca(s, "        err->depth--;\n");
            s = go_ca(s, "    }\n");
        }
        free(frs);
        free(rb); free(rflat);
    } else if(go_conv_ir_is_choice(n)) {
        /* nested CHOICE wrapper: present + inline alt slots under <tok>.
         * in_sel/out_sel are accessors ending in the token (e.g.
         * "in->tok"); the switch composes "%s->..." on them — pass the
         * pointer-deref form (an extra deref level: the wrapper rides a
         * pointer in the tree). For a starred wrapper the Flat operand is
         * the pointer itself. */
        if(stars) {
            /* OPTIONAL nested CHOICE (Flat carries *wrapper): calloc the
             * tree wrapper, then switch through both pointers. */
            { char *_cf = go_cfmt("    if (%s) {\n", in_sel); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        %s = asn1cgo_calloc(1, sizeof(*%s));\n", out_sel, out_sel); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_sel, label, mlab); s = go_ca(s, _cf); free(_cf); }
            {
                char *sw = choice_switch_to(n, in_sel, out_sel);
                s = go_ca(s, sw);
                free(sw);
            }
            s = go_ca(s, "    }\n");
        } else {
            /* INLINE wrapper: the slot is the wrapper VALUE — accessors
             * compose '.' into it (the in->value.present form). */
            char *sw = choice_switch_to_deref(n, in_sel, out_sel, ".");
            s = go_ca(s, sw);
            free(sw);
        }
    } else {
        /* nested struct wrapper (an inline SEQUENCE / the open-type value
         * union's struct): descend accessor level over its members. */
        if(stars) {
            { char *_cf = go_cfmt("    if (%s) {\n", in_sel); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        %s = asn1cgo_calloc(1, sizeof(*%s));\n", out_sel, out_sel); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n", out_sel, label, mlab); s = go_ca(s, _cf); free(_cf); }
            /* the calloc'd slot is a POINTER — descend with '->' */
            char *in_pfx = go_cfmt("%s->", in_sel);
            char *out_pfx = go_cfmt("%s->", out_sel);
            char *body = struct_members_to(n, in_pfx, out_pfx);
            s = go_ca(s, body);
            free(body); free(in_pfx); free(out_pfx);
            s = go_ca(s, "    }\n");
        } else {
            /* INLINE wrapper: descend with '.' (the in->value.id
             * form — the tree nests the wrapper by value). */
            char *in_pfx = go_cfmt("%s.", in_sel);
            char *out_pfx = go_cfmt("%s.", out_sel);
            char *body = struct_members_to(n, in_pfx, out_pfx);
            s = go_ca(s, body);
            free(body); free(in_pfx); free(out_pfx);
        }
    }
    free(mlab); free(label); free(in_sel); free(out_sel);
    return s;
}

/* Walk one struct-like node's members, emitting an arm per member with the
 * given accessor prefixes ("" = node-level "in"/"out"). */
static char *
struct_member_to(void *t, void *m, const char *in_acc, const char *out_acc) {
    char *s = go_cstrdup("");
    {
        const char *tok = go_flat_ir_member_token(m);
        char *ia = go_cfmt("%s%s", in_acc, tok);
        char *oa = go_cfmt("%s%s", out_acc, tok);
        char *body = NULL;
        if(go_flat_ir_member_tree_ptr(m)
           && (go_flat_ir_member_is_prim(m) || go_flat_ir_member_is_ref(m))) {
            /* DEFAULT member whose C tree slot is a pointer: the Flat slot
             * is by value, so allocate the tree slot and fill it through the
             * dereference (the decoder/encoder callbacks expect the pointer
             * form; the C encoder decides whether to omit it). */
            char *ml = go_conv_member_label(m), *tl = go_conv_type_label(t);
            char *pre = go_cfmt(
                "    %s = asn1cgo_calloc(1, sizeof(*%s));\n"
                "    if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n",
                oa, oa, oa, tl, ml);
            free(oa);
            oa = go_cfmt("(*%s%s)", out_acc, tok);
            body = go_flat_ir_member_is_prim(m) ? arm_prim_to(t, m, ia, oa)
                                                : arm_ref_to(t, m, ia, oa);
            { char *j = go_ca(pre, body); free(body); body = j; }
            free(ml); free(tl);
        } else if(go_flat_ir_member_is_prim(m)) {
            body = arm_prim_to(t, m, ia, oa);
        } else if(go_flat_ir_member_is_ref(m)) {
            body = arm_ref_to(t, m, ia, oa);
        } else if(go_flat_ir_member_tree_ptr(m)) {
            /* DEFAULT member that is an inline SEQUENCE / SET / SEQUENCE OF /
             * SET OF: the Flat slot is by value, the C tree slot a pointer.
             * Allocate it, then let the by-value arm write through a macro
             * that names the dereferenced slot (the arm composes
             * <prefix><token> for the tree side). */
            char *ml = go_conv_member_label(m), *tl = go_conv_type_label(t);
            char *tslot = go_cfmt("%s%s", out_acc, tok);
            char *inner = arm_nested_to(t, m, in_acc, "asn1cgo_dflt_");
            body = go_cfmt(
                "    %s = asn1cgo_calloc(1, sizeof(*%s));\n"
                "    if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n"
                "#define asn1cgo_dflt_%s (*%s)\n%s#undef asn1cgo_dflt_%s\n",
                tslot, tslot, tslot, tl, ml, tok, tslot, inner, tok);
            free(inner); free(tslot); free(ml); free(tl);
        } else {
            body = arm_nested_to(t, m, in_acc, out_acc);
        }
        s = go_ca(s, body);
        free(body); free(ia); free(oa);
    }
    return s;
}

static char *
struct_members_to(void *t, const char *in_acc, const char *out_acc) {
    char *s = go_cstrdup("");
    int nm = go_flat_ir_members(t);
    for(int i = 0; i < nm; i++) {
        char *body = struct_member_to(t, go_flat_ir_member(t, i), in_acc, out_acc);
        s = go_ca(s, body);
        free(body);
    }
    for(int i = 0; i < go_flat_ir_n_null_ptrs(t); i++) {
        const char *tok = go_flat_ir_null_ptr(t, i);
        char *label = go_conv_type_label(t);
        char *body = go_cfmt(
            "    %s%s = asn1cgo_calloc(1, sizeof(NULL_t));\n"
            "    if (!%s%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n",
            out_acc, tok, out_acc, tok, label, tok);
        s = go_ca(s, body);
        free(body); free(label);
    }
    return s;
}

/* The members of an IOC spec node besides the id, the criticality and the
 * open type: converted exactly as the members of a plain SEQUENCE are. */
static char *
ioc_extras_to(void *t, const conv_ioc_row *r) {
    char *s = go_cstrdup("");
    int nm = go_flat_ir_members(t);
    for(int i = 0; i < nm; i++) {
        void *m = go_flat_ir_member(t, i);
        if(!go_conv_ioc_is_extra(r, go_flat_ir_member_token(m))) continue;
        char *body = struct_member_to(t, m, "in->", "out->");
        s = go_ca(s, body);
        free(body);
    }
    return s;
}

/* ---------------------------------------------------------------------------
 * Node-level to_tree body: kind dispatch (leaf/alias/seqof/struct/choice).
 * ------------------------------------------------------------------------- */
static char *
node_to_body(void *t);

/* The public per-node to_body entry (go_entry.c's emit driver uses it). */
char *
go_node_to_body_pub(void *t) { return node_to_body(t); }

static char *
node_to_body(void *t) {
    char *label = go_conv_type_label(t);   /* td->name display label */
    char *s = go_cstrdup("");
    if(go_flat_ir_is_leaf(t)) {
        char *b = leaf_to_body(t, label);
        s = go_ca(s, b);
        free(b);
        free(label);
        return s;
    }
    if(go_flat_ir_is_alias(t)) {
        /* SingleContainer clone: call the target's converter on the same
         * value (the Flat alias is a bare typedef — same memory shape). */
        char *rb = ref_conv_fn(go_flat_ir_alias_of(t), label, "(alias)");
        { char *_cf = go_cfmt("    return %s_to_tree((const %s_flat *)in, (%s_t *)out, err);\n",
                       rb, rb, rb); s = go_ca(s, _cf); free(_cf); }
        free(rb);
        free(label);
        return s;
    }
    if(go_flat_ir_is_seqof(t)) {
        const char *set_add_t = go_flat_ir_is_set_of(t) ? "ASN_SET_ADD" : "ASN_SEQUENCE_ADD";
        /* named SEQUENCE OF node: loop over in->items onto out->list */
        const char *elem = go_flat_ir_elem(t);
        if(go_flat_ir_elem_prim(t)) {
            fprintf(stderr,
                    "asn1cgo: conv: named SEQUENCE (OF primitive %s) %s has "
                    "no authored template (fail loud)\n",
                    elem ? elem : "?", label);
            conv_failed_set();
        }
        void *rt = ir_resolve_ix(elem);
        char *rb = rt ? go_conv_tree_base(rt) : NULL;
        if(!rb || !*rb) {
            fprintf(stderr, "asn1cgo: conv: unresolved seqof elem %s (%s)\n",
                    elem ? elem : "?", label);
            conv_failed_set();
            free(label);
            return s;
        }
        int scc_edge = rt && go_conv_is_scc(rt);
        /* an inline element type has no asn_DEF to free the item with: it is
         * attached to the list first, and an error leaves it to the tree's
         * own free (the caller frees the whole tree on failure). */
        const int inl = rt && go_flat_ir_inline_elem(rt);
        char *frs = inl ? go_cstrdup("") : go_cfmt("ASN_STRUCT_FREE(asn_DEF_%s, item); ", rb);
        { char *_cf = go_cfmt("    for (size_t i = 0; i < in->count; i++) {\n"); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        %s_t *item = asn1cgo_calloc(1, sizeof(*item));\n", rb); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        if (!item) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", NULL, NULL);\n", label); s = go_ca(s, _cf); free(_cf); }
        if(inl) { char *_cf = go_cfmt("        if (%s(&out->list, item) != 0) { free(item); return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", NULL, NULL); }\n", set_add_t, label); s = go_ca(s, _cf); free(_cf); }
        if(scc_edge) {
            /* depth guard: the loop edge re-enters the recursion SCC (the list's
             * element type is itself an SCC member) — guard each item. */
            { char *_cf = go_cfmt("        if (++err->depth > ASN1CGO_MAX_DEPTH) { %sreturn asn1cgo_fail(err, ASN1CGO_E_DEPTH, \"%s\", NULL, \"depth > %%d\", ASN1CGO_MAX_DEPTH); }\n", frs, label); s = go_ca(s, _cf); free(_cf); }
            { char *_cf = go_cfmt("        int itrc = %s_to_tree(&in->items[i], item, err);\n", rb); s = go_ca(s, _cf); free(_cf); }
            s = go_ca(s, "        err->depth--;\n");
            { char *_cf = go_cfmt("        if (itrc) { %sreturn err->code; }\n", frs); s = go_ca(s, _cf); free(_cf); }
        } else {
            { char *_cf = go_cfmt("        if (%s_to_tree(&in->items[i], item, err)) { %sreturn err->code; }\n", rb, frs); s = go_ca(s, _cf); free(_cf); }
        }
        if(!inl) { char *_cf = go_cfmt("        if (%s(&out->list, item) != 0) { ASN_STRUCT_FREE(asn_DEF_%s, item); return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", NULL, NULL); }\n", set_add_t, rb, label); s = go_ca(s, _cf); free(_cf); }
        s = go_ca(s, "    }\n");
        free(frs);
        free(rb);
        free(label);
        return s;
    }
    /* struct/choice node */
    if(go_conv_ir_is_choice(t)) {
        char *sw = choice_switch_to(t, "in", "out");
        s = go_ca(s, sw);
        free(sw);
        s = go_conv_cross_check(s, go_flat_ir_cid(t), label);
    } else if(go_conv_ioc_has(go_flat_ir_cid(t))) {
        /* IOC spec node: the value-union converter body (the IOC rule; the recorded
         * rows drive it; declared above (prototype not needed — defined
         * earlier in this TU than its use? no: it is defined BELOW; hoisted
         * via the prototype at the top of this emitter section). */
        char *b = ioc_node_to_body(t);
        s = go_ca(s, b);
        free(b);
    } else {
        char *b = struct_members_to(t, "in->", "out->");
        { char *tb_ = go_conv_tree_base(t);
          b = go_conv_cross_rename(b, go_flat_ir_cid(t), tb_); free(tb_); }
        b = go_conv_cross_check(b, go_flat_ir_cid(t), label);
        s = go_ca(s, b);
        free(b);
    }
    free(label);
    return s;
}

/* ---------------------------------------------------------------------------
 * IOC dispatch node body (the IOC rule; both dispatch forms). The recorded rows carry (id,
 * criticality, present, alt_token, alt_msg). One-to-one (no two rows share
 * alt_token) => present-authoritative (procedure-dispatch form); many-to-one (two ids
 * share an alt present slot) => id-authoritative (id-dispatch form, the IOC
 * dispatch rule).
 * ------------------------------------------------------------------------- */
void *
go_conv_ioc_alt_prim(void *spec, const char *alt_token, void **union_node) {
    for(int i = 0; i < go_flat_ir_members(spec); i++) {
        void *m = go_flat_ir_member(spec, i);
        if(!go_flat_ir_member_is_nested(m)
           || strcmp(go_flat_ir_member_token(m),
                     go_conv_ioc_value_member(go_flat_ir_cid(spec))) != 0)
            continue;
        int nix = go_flat_ir_member_nested_ix(m);
        void *n = (nix >= 0 && nix < go_flat_ir_n_types())
                      ? go_flat_ir_type(nix) : NULL;
        if(!n) return NULL;
        for(int j = 0; j < go_flat_ir_members(n); j++) {
            void *a = go_flat_ir_member(n, j);
            if(go_flat_ir_member_is_prim(a)
               && strcmp(go_flat_ir_member_token(a), alt_token) == 0) {
                if(union_node) *union_node = n;
                return a;
            }
        }
        return NULL;
    }
    return NULL;
}

/* The Unknown alternative (-fopen-type-unknown) of an IOC spec node's value
 * union: its asn1cgo_raw_flat member (at most one; its Flat token is
 * unknown, or unknownRaw beside an alternative named Unknown), or NULL when
 * the set has none. */
void *
go_conv_ioc_unknown_prim(void *spec, void **union_node) {
    *union_node = NULL;
    for(int i = 0; i < go_flat_ir_members(spec); i++) {
        void *m = go_flat_ir_member(spec, i);
        if(!go_flat_ir_member_is_nested(m)
           || strcmp(go_flat_ir_member_token(m),
                     go_conv_ioc_value_member(go_flat_ir_cid(spec))) != 0)
            continue;
        int nix = go_flat_ir_member_nested_ix(m);
        void *n = (nix >= 0 && nix < go_flat_ir_n_types())
                      ? go_flat_ir_type(nix) : NULL;
        for(int j = 0; n && j < go_flat_ir_members(n); j++) {
            void *a = go_flat_ir_member(n, j);
            const char *prim = go_flat_ir_member_is_prim(a)
                                   ? go_flat_ir_member_prim(a) : NULL;
            if(prim && strcmp(prim, "asn1cgo_raw_flat") == 0) {
                *union_node = n;
                return a;
            }
        }
        return NULL;
    }
    return NULL;
}

char *
go_conv_ioc_alt_base(void *spec, const char *alt_token) {
    for(int i = 0; i < go_flat_ir_members(spec); i++) {
        void *m = go_flat_ir_member(spec, i);
        if(!go_flat_ir_member_is_nested(m)
           || strcmp(go_flat_ir_member_token(m),
                     go_conv_ioc_value_member(go_flat_ir_cid(spec))) != 0)
            continue;
        int nix = go_flat_ir_member_nested_ix(m);
        void *n = (nix >= 0 && nix < go_flat_ir_n_types())
                      ? go_flat_ir_type(nix) : NULL;
        if(!n) return NULL;
        for(int j = 0; j < go_flat_ir_members(n); j++) {
            void *a = go_flat_ir_member(n, j);
            if(!go_flat_ir_member_is_ref(a)
               || strcmp(go_flat_ir_member_token(a), alt_token) != 0)
                continue;
            void *r = ir_resolve_ix(go_flat_ir_member_ref(a));
            char *b = r ? go_conv_tree_base(r) : NULL;
            if(b && !*b) { free(b); b = NULL; }
            return b;
        }
        return NULL;
    }
    return NULL;
}

void *
go_conv_ioc_alt_ref(void *spec, const char *alt_token, int *stars) {
    if(stars) *stars = 0;
    for(int i = 0; i < go_flat_ir_members(spec); i++) {
        void *m = go_flat_ir_member(spec, i);
        if(!go_flat_ir_member_is_nested(m)
           || strcmp(go_flat_ir_member_token(m),
                     go_conv_ioc_value_member(go_flat_ir_cid(spec))) != 0)
            continue;
        int nix = go_flat_ir_member_nested_ix(m);
        void *n = (nix >= 0 && nix < go_flat_ir_n_types())
                      ? go_flat_ir_type(nix) : NULL;
        if(!n) return NULL;
        for(int j = 0; j < go_flat_ir_members(n); j++) {
            void *a = go_flat_ir_member(n, j);
            if(!go_flat_ir_member_is_ref(a)
               || strcmp(go_flat_ir_member_token(a), alt_token) != 0)
                continue;
            if(stars) *stars = go_flat_ir_member_stars(a);
            return ir_resolve_ix(go_flat_ir_member_ref(a));
        }
        return NULL;
    }
    return NULL;
}

/* The statements of a named-type alt of the value union in to_tree: by value
 * for an inline slot; a calloc'd tree slot for a pointer slot. */
char *
go_conv_ioc_alt_to_stmt(void *spec, const char *alt_token, const char *base,
                        const char *label) {
    int stars = 0;
    void *r = go_conv_ioc_alt_ref(spec, alt_token, &stars);
    char *s;
    if(!stars)
        return go_cfmt("            if (%s_to_tree(&in->value.%s, &out->value.choice.%s, err)) return err->code;\n",
                       base, alt_token, alt_token);
    s = go_cfmt("            if (!in->value.%s) return asn1cgo_fail(err, ASN1CGO_E_INTERNAL, \"%s\", \"value\", \"alt NULL\");\n"
                "            out->value.choice.%s = asn1cgo_calloc(1, sizeof(*out->value.choice.%s));\n"
                "            if (!out->value.choice.%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"value\", NULL);\n",
                alt_token, label, alt_token, alt_token, alt_token, label);
    if(r && go_conv_is_scc(spec) && go_conv_is_scc(r)) {
        char *_cf = go_cfmt("            if (++err->depth > ASN1CGO_MAX_DEPTH)\n"
                            "                return asn1cgo_fail(err, ASN1CGO_E_DEPTH, \"%s\", \"value\", \"depth > %%d\", ASN1CGO_MAX_DEPTH);\n"
                            "            if (%s_to_tree(in->value.%s, out->value.choice.%s, err)) { err->depth--; return err->code; }\n"
                            "            err->depth--;\n",
                            label, base, alt_token, alt_token);
        s = go_ca(s, _cf); free(_cf);
    } else {
        char *_cf = go_cfmt("            if (%s_to_tree(in->value.%s, out->value.choice.%s, err)) return err->code;\n",
                            base, alt_token, alt_token);
        s = go_ca(s, _cf); free(_cf);
    }
    return s;
}

/* The same in from_tree: the Flat slot of a pointer alt is allocated in the
 * arena. */
char *
go_conv_ioc_alt_from_stmt(void *spec, const char *alt_token, const char *base,
                          const char *label) {
    int stars = 0;
    void *r = go_conv_ioc_alt_ref(spec, alt_token, &stars);
    char *s;
    if(!stars)
        return go_cfmt("            if (%s_from_tree(ar, &in->value.choice.%s, &out->value.%s, err)) return err->code;\n",
                       base, alt_token, alt_token);
    s = go_cfmt("            out->value.%s = (%s_flat *)asn1cgo_arena_alloc(ar, sizeof(*out->value.%s), _Alignof(%s_flat));\n"
                "            if (!out->value.%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"value\", NULL);\n",
                alt_token, base, alt_token, base, alt_token, label);
    if(r && go_conv_is_scc(spec) && go_conv_is_scc(r)) {
        char *_cf = go_cfmt("            if (++err->depth > ASN1CGO_MAX_DEPTH)\n"
                            "                return asn1cgo_fail(err, ASN1CGO_E_DEPTH, \"%s\", \"value\", \"depth > %%d\", ASN1CGO_MAX_DEPTH);\n"
                            "            if (%s_from_tree(ar, in->value.choice.%s, out->value.%s, err)) { err->depth--; return err->code; }\n"
                            "            err->depth--;\n",
                            label, base, alt_token, alt_token);
        s = go_ca(s, _cf); free(_cf);
    } else {
        char *_cf = go_cfmt("            if (%s_from_tree(ar, in->value.choice.%s, out->value.%s, err)) return err->code;\n",
                            base, alt_token, alt_token);
        s = go_ca(s, _cf); free(_cf);
    }
    return s;
}

/*
 * How the tree holds the id column of an IOC spec node: 0 native (a long),
 * 1 an INTEGER_t read as a signed value, 2 an INTEGER_t read as an unsigned
 * one (the range of the id type is beyond the native long).
 */
int
go_conv_ioc_id_wide(void *spec, const char *id_member) {
    for(int i = 0; i < go_flat_ir_members(spec); i++) {
        void *m = go_flat_ir_member(spec, i);
        if(strcmp(go_flat_ir_member_token(m), id_member) != 0) continue;
        if(go_flat_ir_member_is_prim(m)) {
            const char *prim = go_flat_ir_member_prim(m);
            if(go_flat_ir_member_wide(m) && prim
               && (strcmp(prim, "uint64_t") == 0 || strcmp(prim, "int64_t") == 0
                   || strcmp(prim, "int32_t") == 0))
                return strcmp(prim, "uint64_t") == 0 ? 2 : 1;
            return 0;
        }
        if(go_flat_ir_member_is_ref(m)) {
            const char *ref = go_flat_ir_member_ref(m);
            void *r = ref ? ir_resolve_ix(ref) : NULL;
            if(r && go_conv_is_wide(go_flat_ir_cid(r)))
                return go_conv_wide_unsigned(r) ? 2 : 1;
        }
        return 0;
    }
    return 0;
}

/* True when the Flat slot of `member` is 64 bits wide (int64_t / uint64_t, or
 * a reference to a leaf of that prim): a criticality of an ENUMERATED beyond
 * 32 bits. */
int
go_conv_ioc_member_is64(void *spec, const char *member) {
    for(int i = 0; i < go_flat_ir_members(spec); i++) {
        void *m = go_flat_ir_member(spec, i);
        const char *prim = NULL;
        if(strcmp(go_flat_ir_member_token(m), member) != 0) continue;
        if(go_flat_ir_member_is_prim(m))
            prim = go_flat_ir_member_prim(m);
        else if(go_flat_ir_member_is_ref(m)) {
            const char *ref = go_flat_ir_member_ref(m);
            void *r = ref ? ir_resolve_ix(ref) : NULL;
            if(r) prim = go_flat_ir_prim(r);
        }
        return prim && (strcmp(prim, "int64_t") == 0
                        || strcmp(prim, "uint64_t") == 0);
    }
    return 0;
}

/* True when the Flat slot for `id_member` is by value while the C tree slot
 * is a pointer (e.g. a DEFAULT id member). */
int
go_conv_ioc_id_tptr(void *t, const char *id_member) {
    for(int i = 0, nm = go_flat_ir_members(t); i < nm; i++) {
        void *m = go_flat_ir_member(t, i);
        if(strcmp(go_flat_ir_member_token(m), id_member) == 0)
            return go_flat_ir_member_tree_ptr(m);
    }
    return 0;
}

/* The statement storing the id into the tree when the tree holds it in an
 * INTEGER_t: the INTEGER2 verb of the id's signedness. */
static char *
ioc_id_store(int wide, int tptr, const char *id_member, const char *expr,
             const char *label) {
    const char *fn = wide == 2 ? "asn_umax2INTEGER" : "asn_imax2INTEGER";
    char *a = tptr ? go_cfmt("        out->%s = asn1cgo_calloc(1, sizeof(*out->%s));\n"
                             "        if (!out->%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n",
                             id_member, id_member, id_member, label, id_member)
                   : go_cstrdup("");
    char *b = go_cfmt("        if (%s(%sout->%s, (%s)%s) != 0)\n"
                      "            return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", \"%s failed\");\n",
                      fn, tptr ? "" : "&", id_member,
                      wide == 2 ? "uintmax_t" : "intmax_t", expr, label,
                      id_member, fn);
    a = go_ca(a, b);
    free(b);
    return a;
}

/* A table whose id is no INTEGER (rows with id_pred): the row of the id is
 * found by the C condition of each row on the Flat id slot, into the local
 * row_ (-1: the id is in no row), and the switches below run on row_ with the
 * row number as the case label. */
char *
go_conv_ioc_row_select(const conv_ioc_row **rows, int nrows, const char *acc,
                       const char *tacc, const char *td, const char *pre) {
    char *s = go_cstrdup("        int row_ = -1;\n");
    s = go_ca(s, pre ? pre : "");
    for(int i = 0; i < nrows; i++) {
        const char *pp = rows[i]->id_pred;
        int tree = pp[0] == 'T' && pp[1] == ':';
        char *p = go_conv_replace_all(go_cstrdup(tree ? pp + 2 : pp), "$ID",
                                      tree ? tacc : acc);
        if(tree) p = go_conv_replace_all(p, "$TD", td ? td : "0");
        char *_cf = go_cfmt("        %sif (%s) row_ = %d;\n", i ? "else " : "",
                            p, i);
        s = go_ca(s, _cf);
        free(_cf); free(p);
    }
    return s;
}

/* The descriptor of a Flat node as a C expression: the global descriptor of a
 * named type, that of a type written inline in another type the element of
 * the descriptor of the enclosing one (the descriptor of an inline type is
 * static in the C file of the enclosing type). */
static char *
node_desc_expr(void *t, int depth) {
    for(int ix = 0, nt = go_flat_ir_n_types(); ix < nt && depth < 16; ix++) {
        void *p = go_flat_ir_type(ix);
        if(p && go_flat_ir_is_seqof(p) && go_flat_ir_elem(p)
           && go_flat_ir_inline_elem(t) && ir_resolve_ix(go_flat_ir_elem(p)) == t) {
            /* the element of a SEQUENCE OF / SET OF is its descriptor's element 0 */
            char *pe = node_desc_expr(p, depth + 1);
            char *r = go_cfmt("%s->elements[0].type", pe);
            free(pe);
            return r;
        }
        for(int j = 0, nm = go_flat_ir_members(p); p && j < nm; j++) {
            void *m = go_flat_ir_member(p, j);
            int nix;
            if(go_flat_ir_member_is_ref(m)) {
                /* an inline type held by a reference to its C name <parent>__<member> */
                const char *pc = go_flat_ir_cid(p), *tc = go_flat_ir_cid(t);
                size_t pl = pc ? strlen(pc) : 0;
                const char *rf = go_flat_ir_member_ref(m);
                if(!pc || !tc || strncmp(tc, pc, pl) != 0
                   || tc[pl] != '_' || tc[pl + 1] != '_'
                   || !rf || ir_resolve_ix(rf) != t)
                    continue;
            } else {
                if(!go_flat_ir_member_is_nested(m)) continue;
                nix = go_flat_ir_member_nested_ix(m);
                if(nix < 0 || nix >= nt || go_flat_ir_type(nix) != t) continue;
            }
            {
                char *pe = node_desc_expr(p, depth + 1);
                /* a CHOICE node lists its discriminant first; it is no element */
                char *r = go_cfmt("%s->elements[%d].type", pe,
                                  go_flat_ir_is_choice(p) && j > 0 ? j - 1 : j);
                free(pe);
                return r;
            }
        }
    }
    {
        char *tb = go_conv_tree_base(t);
        char *r = go_cfmt("(&asn_DEF_%s)", tb);
        free(tb);
        return r;
    }
}

/* The descriptor of the type of the id member (a reference to a named type),
 * as an expression: the table of a constructed id compares decoded values
 * of that type. */
char *
go_conv_ioc_id_td(void *t, const char *id_member) {
    for(int i = 0, nm = go_flat_ir_members(t); i < nm; i++) {
        void *m = go_flat_ir_member(t, i);
        const char *ref;
        void *r;
        char *rb, *td;
        if(strcmp(go_flat_ir_member_token(m), id_member) != 0) continue;
        if(go_flat_ir_member_is_nested(m)) {
            /* the id is a constructed type written in the class: its
             * descriptor is the one of the member of the spec struct */
            char *te = node_desc_expr(t, 0);
            td = go_cfmt("%s->elements[%d].type", te, i);
            free(te);
            return td;
        }
        ref = go_flat_ir_member_ref(m);
        r = go_flat_ir_member_is_ref(m) && ref ? ir_resolve_ix(ref) : NULL;
        if(!r) break;
        rb = go_conv_tree_base(r);
        td = go_cfmt("&asn_DEF_%s", rb);
        free(rb);
        return td;
    }
    /* a primitive id written in the class: only a REAL held as REAL_t is
     * found by its text (the predicates of the other kinds take no $TD) */
    return go_cstrdup("&asn_DEF_REAL");
}

/* the case label of row i of a table: the id, or the row number */
static char *
ioc_case_label(const conv_ioc_row *r, int i, int pk) {
    return pk ? go_cfmt("%d", i)
              : go_cfmt("%s", asn1p_c_literal((asn1c_integer_t)r->id));
}

/* Whether the id of row i takes the Unknown alternative too */
static int
ioc_id_unlisted(const conv_ioc_row **rows, int nrows, int i, int pk) {
    for(int j = 0; j < nrows; j++)
        if(rows[j]->unlisted
           && (pk ? strcmp(rows[j]->id_pred, rows[i]->id_pred) == 0
                  : rows[j]->id == rows[i]->id))
            return 1;
    return 0;
}

/*
 * The case of row i of the switch which gives the alternative (want_pr) of an
 * id. Rows may share the value of an &id which is not UNIQUE: their one case
 * takes the alternative present if it is that of any of them (X.682 10.19
 * "one or more selected rows"), else that of the first.
 */
char *
go_conv_ioc_want_pr_case(const conv_ioc_row **rows, int nrows, int i, int pk,
                         const char *prbase, int has_unknown) {
    char *test, *s, *lb;
    int alts = 0;
    /* a second label of one value does not compile; the row numbers of a
     * table whose id is no INTEGER are all different */
    for(int j = 0; j < i; j++)
        if(!pk && rows[j]->id == rows[i]->id) return go_cstrdup("");
    test = go_cstrdup("");
    for(int j = 0; j < nrows; j++) {
        int k, same = pk ? strcmp(rows[j]->id_pred, rows[i]->id_pred) == 0
                         : rows[j]->id == rows[i]->id;
        if(!same) continue;
        for(k = 0; k < j; k++)
            if((pk ? strcmp(rows[k]->id_pred, rows[i]->id_pred) == 0
                   : rows[k]->id == rows[i]->id)
               && strcmp(rows[k]->alt_token, rows[j]->alt_token) == 0)
                break;
        if(k < j) continue;
        {
            char *_cf = go_cfmt("%sin->value.present == (int32_t)%s_PR_%s",
                                alts ? " || " : "", prbase, rows[j]->alt_token);
            test = go_ca(test, _cf);
            free(_cf);
        }
        alts++;
    }
    if(has_unknown && ioc_id_unlisted(rows, nrows, i, pk)) {
        char *_cf = go_cfmt(" || in->value.present == (int32_t)%s_PR_unknown",
                            prbase);
        test = go_ca(test, _cf);
        free(_cf);
        alts++;
    }
    lb = ioc_case_label(rows[i], i, pk);
    if(alts > 1)
        s = go_cfmt("        case %s:\n"
                    "            want_pr = (%s)\n"
                    "                ? (int32_t)in->value.present : (int32_t)%s_PR_%s;\n"
                    "            break;\n",
                    lb, test, prbase, rows[i]->alt_token);
    else
        s = go_cfmt("        case %s:\n"
                    "            want_pr = (int32_t)%s_PR_%s; break;\n",
                    lb, prbase, rows[i]->alt_token);
    free(lb);
    free(test);
    return s;
}

/* the statement refusing an id that is in no row */
static char *
ioc_unknown_fail(const char *label, const char *id_member, int pk) {
    return pk ? go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_IOC_UNKNOWN, \"%s\", \"%s\", \"unknown IE id\");\n        }\n",
                        label, id_member)
              : go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_IOC_UNKNOWN, \"%s\", \"%s\", \"unknown IE id=%%lld\", (long long)in->%s);\n        }\n",
                        label, id_member, id_member);
}

/* The statement copying the Flat id of a table whose id is no INTEGER into
 * the tree: the member arm of the id member (a NULL id has no Flat slot, and
 * nothing to copy). */
static char *
ioc_pk_id_to(void *t, const char *id_member) {
    for(int i = 0, nm = go_flat_ir_members(t); i < nm; i++) {
        void *m = go_flat_ir_member(t, i);
        char *ia, *oa, *b;
        if(strcmp(go_flat_ir_member_token(m), id_member) != 0) continue;
        ia = go_cfmt("in->%s", id_member);
        oa = go_cfmt("out->%s", id_member);
        if(go_flat_ir_member_tree_ptr(m)
           && (go_flat_ir_member_is_prim(m) || go_flat_ir_member_is_ref(m))) {
            char *ml = go_conv_member_label(m), *tl = go_conv_type_label(t);
            char *pre = go_cfmt(
                "        %s = asn1cgo_calloc(1, sizeof(*%s));\n"
                "        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n",
                oa, oa, oa, tl, ml);
            free(oa);
            oa = go_cfmt("(*out->%s)", id_member);
            b = go_flat_ir_member_is_prim(m) ? arm_prim_to(t, m, ia, oa)
                                                : arm_ref_to(t, m, ia, oa);
            { char *j = go_ca(pre, b); free(b); b = j; }
            free(ml); free(tl);
        } else if(go_flat_ir_member_tree_ptr(m)) {
            char *ml = go_conv_member_label(m), *tl = go_conv_type_label(t);
            char *inner = arm_nested_to(t, m, "in->", "asn1cgo_dflt_");
            b = go_cfmt(
                "        %s = asn1cgo_calloc(1, sizeof(*%s));\n"
                "        if (!%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n"
                "#define asn1cgo_dflt_%s (*%s)\n%s#undef asn1cgo_dflt_%s\n",
                oa, oa, oa, tl, ml, id_member, oa, inner, id_member);
            free(inner); free(ml); free(tl);
        } else {
            b = go_flat_ir_member_is_prim(m) ? arm_prim_to(t, m, ia, oa)
                  : go_flat_ir_member_is_nested(m) ? arm_nested_to(t, m, "in->", "out->")
                                             : arm_ref_to(t, m, ia, oa);
        }
        free(ia); free(oa);
        return b;
    }
    return go_cstrdup("");
}

static char *
ioc_id_tptr_store(const char *label, const char *id_member, const char *expr) {
    return go_cfmt(
        "        out->%s = asn1cgo_calloc(1, sizeof(*out->%s));\n"
        "        if (!out->%s) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"%s\", NULL);\n"
        "        *out->%s = (asn_int_t)%s;\n",
        id_member, id_member, id_member, label, id_member, id_member, expr);
}

static char *
ioc_crit_to(const char *label, int crit_tptr, int crit_wide) {
    if(crit_wide)
        return ioc_id_store(crit_wide, crit_tptr, "criticality",
                            "in->criticality", label);
    if(crit_tptr) {
        return go_cfmt(
            "        out->criticality = asn1cgo_calloc(1, sizeof(*out->criticality));\n"
            "        if (!out->criticality) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"criticality\", NULL);\n"
            "        *out->criticality = (asn_int_t)in->criticality;\n",
            label);
    }
    return go_cstrdup("        out->criticality = (asn_int_t)in->criticality;\n");
}

static char *
ioc_node_to_body(void *t) {
    const char *cid = go_flat_ir_cid(t);
    char *label = go_conv_type_label(t);   /* td->name display label */
    char *s = go_cstrdup("");
    /* collect this spec node's rows */
    /* one slot for each row of the tables (no limit on their number) */
    const conv_ioc_row **rows = malloc(((size_t)g_go_conv_n_iocs
                                        + g_go_conv_n_bare + 1)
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
    /* one-to-one iff no two rows share alt_token (same present slot) */
    int one_to_one = 1;
    for(int i = 0; i < nrows && one_to_one; i++)
        for(int j = i + 1; j < nrows; j++)
            if(strcmp(rows[i]->alt_token, rows[j]->alt_token) == 0) {
                one_to_one = 0;
                break;
            }
    const char *id_member = rows[0]->id_member;
    const int pk = rows[0]->id_pred != NULL;   /* the id is no INTEGER */
    int id_wide = pk ? 0 : go_conv_ioc_id_wide(t, id_member);
    int id_tptr = go_conv_ioc_id_tptr(t, id_member);
    int has_crit = (rows[0]->crit_member != NULL);   /* a SEQUENCE without
                                                   * a criticality member
                                                   * has none on either side */
    int crit_tptr = has_crit ? go_conv_ioc_id_tptr(t, rows[0]->crit_member) : 0;
    int crit_wide = has_crit ? go_conv_ioc_id_wide(t, rows[0]->crit_member) : 0;
    char *idsw = pk ? go_cstrdup("        switch (row_) {\n")
                    : go_cfmt("        switch (in->%s) {\n", id_member);
    char *rowsel;
    char *absel = NULL;   /* the row selection where the open type is absent */
    int nabs = 0;         /* rows of the ids which may go without it */
    char *idcopy = pk ? ioc_pk_id_to(t, id_member) : go_cstrdup("");
    char *tpcopy = go_cstrdup("");   /* the id copy a row selection on the
                                      * tree id makes itself */
    {
        /* a row found on the tree id: the id is copied to the tree first */
        const int tp = pk && rows[0]->id_pred[0] == 'T'
                       && rows[0]->id_pred[1] == ':';
        char *acc_ = go_cfmt("in->%s", id_member);
        char *tacc_ = id_tptr ? go_cfmt("(*out->%s)", id_member)
                              : go_cfmt("out->%s", id_member);
        char *td_ = tp ? go_conv_ioc_id_td(t, id_member) : NULL;
        rowsel = pk ? go_conv_ioc_row_select(rows, nrows, acc_, tacc_, td_,
                                             tp ? idcopy : "")
                    : go_cstrdup("");
        /* after the rows with a type, those without one (X.682 10.17) */
        nabs = go_conv_ioc_add_bare_rows(cid, rows, nrows);
        absel = pk ? go_conv_ioc_row_select(rows, nabs, acc_, tacc_, td_,
                                            tp ? idcopy : "")
                   : go_cstrdup("");
        if(tp) { free(tpcopy); tpcopy = idcopy; idcopy = go_cstrdup(""); }
        free(acc_); free(tacc_); free(td_);
    }
    char *tb_ = go_conv_tree_base(t);   /* prefixed base for the PR enum */
    char *vpart = go_conv_cid_part(rows[0]->value_member);
    char *prbase = go_cfmt("%s__%s", tb_, vpart);   /* the __value PR enum base */
    free(vpart);
    void *unk_un = NULL;
    void *unk_pm = go_conv_ioc_unknown_prim(t, &unk_un);
    const int vopt = go_conv_ioc_value_opt(cid);

    /* An OPTIONAL open type is a pointer slot (NULL = absent). Absent: the
     * id must still be a member of the object set (the component relation
     * constraint names it), the open type is simply not built. Present:
     * the block below runs with the slot dereferenced and allocated. */
    if(vopt) {
        { char *_cf = go_cfmt("    if (!in->value) {\n"); s = go_ca(s, _cf); free(_cf); }
        if(!unk_pm) {
            s = go_ca(s, absel);
            s = go_ca(s, idsw);
            for(int i = 0; i < nabs; i++) {
                int dupid = 0;
                for(int j = 0; j < i && !pk; j++)
                    if(rows[j]->id == rows[i]->id) { dupid = 1; break; }
                if(dupid) continue;
                { char *lb = ioc_case_label(rows[i], i, pk); char *_cf = go_cfmt("        case %s:\n", lb); s = go_ca(s, _cf); free(_cf); free(lb); }
            }
            { char *uf = ioc_unknown_fail(label, id_member, pk); char *_cf = go_cfmt("            break;\n        default:\n%s", uf); s = go_ca(s, _cf); free(_cf); free(uf); }
        } else {
            s = go_ca(s, tpcopy);
        }
        if(pk) s = go_ca(s, idcopy);
        else if(id_wide) { char *ex_ = go_cfmt("in->%s", id_member); char *_cf = ioc_id_store(id_wide, id_tptr, id_member, ex_, label); s = go_ca(s, _cf); free(_cf); free(ex_); }
        else if(id_tptr) { char *ex_ = go_cfmt("in->%s", id_member); char *_cf = ioc_id_tptr_store(label, id_member, ex_); s = go_ca(s, _cf); free(_cf); free(ex_); }
        else { char *_cf = go_cfmt("        out->%s = (asn_int_t)in->%s;\n", id_member, id_member); s = go_ca(s, _cf); free(_cf); }
        if(has_crit)
        { char *_cf = ioc_crit_to(label, crit_tptr, crit_wide); s = go_ca(s, _cf); free(_cf); }
        s = go_ca(s, "    } else\n");
    }

    /*
     * Flat shape of a spec node: {id/procedureCode, criticality, value{present, alts}}.
     * The flat value union wrapper is the member token "value" carrying the
     * nested value-union node; the tree nests struct <X>__value under
     * out->value with present + choice.<alt>.
     */
    if(one_to_one) {
        /* present-authoritative lookup: present -> (id/crit, alt) */
        { char *_cf = go_cfmt("    {\n"); s = go_ca(s, _cf); free(_cf); }
        /* an id outside the object set is IOC_UNKNOWN — checked BEFORE the
         * id-vs-present comparison, which reports IOC_MISMATCH (known id,
         * wrong alternative) */
        if(unk_pm)
            s = go_ca(s, "        int id_known = 1;\n");
        s = go_ca(s, rowsel);
        s = go_ca(s, idsw);
        /* first the ids which take the Unknown alternative too */
        for(int unl = unk_pm != NULL; unl >= 0; unl--) {
            int any = 0;
            for(int i = 0; i < nrows; i++) {
                int dupid = 0;
                for(int j = 0; j < i && !pk; j++)
                    if(rows[j]->id == rows[i]->id) { dupid = 1; break; }
                if(dupid
                   || (unk_pm && ioc_id_unlisted(rows, nrows, i, pk) != unl))
                    continue;
                any = 1;
                { char *lb = ioc_case_label(rows[i], i, pk); char *_cf = go_cfmt("        case %s:\n", lb); s = go_ca(s, _cf); free(_cf); free(lb); }
            }
            if(unl && any)
                s = go_ca(s, "            id_known = 0;   /* or Unknown */\n"
                             "            break;\n");
        }
        { char *_cf = go_cfmt("            break;\n        default:\n"); s = go_ca(s, _cf); free(_cf); }
        if(unk_pm) {
            /* -fopen-type-unknown: an id the extensible set does not know
             * is sent only as the Unknown alternative (its raw value) */
            { char *_cf = go_cfmt("            id_known = 0;\n"
                                  "            if (in->value.present == (int32_t)%s_PR_unknown) break;\n",
                                  prbase); s = go_ca(s, _cf); free(_cf); }
        }
        { char *uf = ioc_unknown_fail(label, id_member, pk); s = go_ca(s, uf); free(uf); }
        s = go_ca(s, pk ? "        int want_row = -1;\n" : "        int64_t want_id = 0;\n");
        { char *_cf = go_cfmt("        switch (in->value.present) {\n"); s = go_ca(s, _cf); free(_cf); }
        for(int i = 0; i < nrows; i++) {
            const conv_ioc_row *r = rows[i];
            { char *_cf = go_cfmt("        case (int32_t)%s_PR_%s:\n", prbase, r->alt_token); s = go_ca(s, _cf); free(_cf); }
            if(pk) {
                /* row_ is the first row with the key */
                int first = 0;
                while(strcmp(rows[first]->id_pred, r->id_pred) != 0) first++;
                char *_cf = go_cfmt("            want_row = %d; break;\n", first); s = go_ca(s, _cf); free(_cf);
            }
            else { char *_cf = go_cfmt("            want_id = %s; break;\n", asn1p_c_literal((asn1c_integer_t)r->id)); s = go_ca(s, _cf); free(_cf); }
        }
        if(unk_pm) {
            { char *_cf = go_cfmt("        case (int32_t)%s_PR_unknown:\n", prbase); s = go_ca(s, _cf); free(_cf); }
            if(pk) { char *_cf = go_cfmt("            if (id_known)\n"
                                  "                return asn1cgo_fail(err, ASN1CGO_E_IOC_MISMATCH, \"%s\", \"%s\", \"%s is in the object set, not Unknown\");\n"
                                  "            want_row = row_; break;\n",
                                  label, id_member, id_member); s = go_ca(s, _cf); free(_cf); }
            else { char *_cf = go_cfmt("            if (id_known)\n"
                                  "                return asn1cgo_fail(err, ASN1CGO_E_IOC_MISMATCH, \"%s\", \"%s\", \"%s=%%lld is in the object set, not Unknown\", (long long)in->%s);\n"
                                  "            want_id = in->%s; break;\n",
                                  label, id_member, id_member, id_member, id_member); s = go_ca(s, _cf); free(_cf); }
        }
        { char *_cf = go_cfmt("        case 0:\n"); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_CHOICE_NOTHING, \"%s\", \"value\", NULL);\n", label); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        default:\n"); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_CHOICE_BAD, \"%s\", \"value\", \"present=%%d\", (int)in->value.present);\n", label); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        }\n"); s = go_ca(s, _cf); free(_cf); }
        if(pk) {
            s = go_ca(s, "        if (row_ != want_row)\n");
            { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_IOC_MISMATCH, \"%s\", \"%s\", \"%s does not belong to the alternative present\");\n",
                           label, id_member, id_member); s = go_ca(s, _cf); free(_cf); }
            s = go_ca(s, idcopy);
        } else {
        { char *_cf = go_cfmt("        if ((int64_t)in->%s != want_id)\n", id_member); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_IOC_MISMATCH, \"%s\", \"%s\", \"Flat=%%lld derived(from present)=%%lld\", (long long)in->%s, (long long)want_id);\n",
                       label, id_member, id_member); s = go_ca(s, _cf); free(_cf); }
        }
        if(pk) { }
        else if(id_wide) { char *_cf = ioc_id_store(id_wide, id_tptr, id_member, "want_id", label); s = go_ca(s, _cf); free(_cf); }
        else if(id_tptr) { char *_cf = ioc_id_tptr_store(label, id_member, "want_id"); s = go_ca(s, _cf); free(_cf); }
        else { char *_cf = go_cfmt("        out->%s = (asn_int_t)want_id;\n", id_member); s = go_ca(s, _cf); free(_cf); }
        if(has_crit)
        { char *_cf = ioc_crit_to(label, crit_tptr, crit_wide); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        out->value.present = (%s_PR)in->value.present;\n", prbase); s = go_ca(s, _cf); free(_cf); }
        /* alt switch: build the selected alt into the union slot. The alt
         * payload's converter base is the PREFIXED cid (alt_msg, run-prefixed);
         * the flat member + tree union member carry the unprefixed token. */
        { char *_cf = go_cfmt("        switch (in->value.present) {\n"); s = go_ca(s, _cf); free(_cf); }
        for(int i = 0; i < nrows; i++) {
            const conv_ioc_row *r = rows[i];
            /* dedup alt arms (id-dispatch many-to-one: several ids share one alt —
             * one arm per present slot, not per row) */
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
                char *ia = go_cfmt("in->value.%s", r->alt_token);
                char *oa = go_cfmt("out->value.choice.%s", r->alt_token);
                char *body = arm_prim_to(un, pm, ia, oa);
                s = go_ca(s, body);
                free(body); free(ia); free(oa);
            } else {
                char *ab = go_conv_ioc_alt_base(t, r->alt_token);
                char *nb = ab ? go_cstrdup(ab)
                              : go_cfmt("%s%s", pfx ? pfx : "", amsg);
                char *_cf = go_conv_ioc_alt_to_stmt(t, r->alt_token, nb, label);
                s = go_ca(s, _cf); free(_cf); free(ab); free(nb);
            }
            { char *_cf = go_cfmt("            break;\n"); s = go_ca(s, _cf); free(_cf); }
        }
        if(unk_pm) {
            char *ia = go_cfmt("in->value.%s", go_flat_ir_member_token(unk_pm));
            char *body = arm_prim_to(unk_un, unk_pm, ia,
                                     "out->value.choice.unknown");
            free(ia);
            { char *_cf = go_cfmt("        case (int32_t)%s_PR_unknown:\n", prbase); s = go_ca(s, _cf); free(_cf); }
            s = go_ca(s, body);
            s = go_ca(s, "            break;\n");
            free(body);
        }
        { char *_cf = go_cfmt("        case (int32_t)%s_PR_NOTHING:\n", prbase); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_CHOICE_NOTHING, \"%s\", \"value\", NULL);\n", label); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        default:\n"); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_CHOICE_BAD, \"%s\", \"value\", \"present=%%d\", (int)in->value.present);\n", label); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        }\n"); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("    }\n"); s = go_ca(s, _cf); free(_cf); }
    } else {
        /* many-to-one: id-authoritative (id-dispatch). */
        { char *_cf = go_cfmt("    {\n"); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        int32_t want_pr = 0;\n"); s = go_ca(s, _cf); free(_cf); }
        s = go_ca(s, rowsel);
        s = go_ca(s, idsw);
        for(int i = 0; i < nrows; i++) {
            char *c = go_conv_ioc_want_pr_case(rows, nrows, i, pk, prbase,
                                               unk_pm != NULL);
            s = go_ca(s, c);
            free(c);
        }
        { char *_cf = go_cfmt("        default:\n"); s = go_ca(s, _cf); free(_cf); }
        if(unk_pm) {
            { char *_cf = go_cfmt("            if (in->value.present == (int32_t)%s_PR_unknown) {\n"
                                  "                want_pr = (int32_t)%s_PR_unknown; break;\n"
                                  "            }\n", prbase, prbase); s = go_ca(s, _cf); free(_cf); }
        }
        { char *uf = ioc_unknown_fail(label, id_member, pk); s = go_ca(s, uf); free(uf); }
        if(pk) s = go_ca(s, idcopy);
        else if(id_wide) { char *ex_ = go_cfmt("in->%s", id_member); char *_cf = ioc_id_store(id_wide, id_tptr, id_member, ex_, label); s = go_ca(s, _cf); free(_cf); free(ex_); }
        else if(id_tptr) { char *ex_ = go_cfmt("in->%s", id_member); char *_cf = ioc_id_tptr_store(label, id_member, ex_); s = go_ca(s, _cf); free(_cf); free(ex_); }
        else { char *_cf = go_cfmt("        out->%s = (asn_int_t)in->%s;\n", id_member, id_member); s = go_ca(s, _cf); free(_cf); }
        if(has_crit)
        { char *_cf = ioc_crit_to(label, crit_tptr, crit_wide); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        if (in->value.present == 0)\n"); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_CHOICE_NOTHING, \"%s\", \"value\", NULL);\n", label); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        if (in->value.present != want_pr)\n"); s = go_ca(s, _cf); free(_cf); }
        if(pk) { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_IOC_MISMATCH, \"%s\", \"value\", \"%s present=%%d want pr=%%d\", (int)in->value.present, (int)want_pr);\n",
                       label, id_member); s = go_ca(s, _cf); free(_cf); }
        else { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_IOC_MISMATCH, \"%s\", \"value\", \"%s=%%lld present=%%d want pr=%%d\", (long long)in->%s, (int)in->value.present, (int)want_pr);\n",
                       label, id_member, id_member); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        out->value.present = (%s_PR)in->value.present;\n", prbase); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        switch (in->value.present) {\n"); s = go_ca(s, _cf); free(_cf); }
        for(int i = 0; i < nrows; i++) {
            const conv_ioc_row *r = rows[i];
            /* dedup alt arms (many-to-one rows: one arm per present slot) */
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
                char *ia = go_cfmt("in->value.%s", r->alt_token);
                char *oa = go_cfmt("out->value.choice.%s", r->alt_token);
                char *body = arm_prim_to(un, pm, ia, oa);
                s = go_ca(s, body);
                free(body); free(ia); free(oa);
            } else {
                char *ab = go_conv_ioc_alt_base(t, r->alt_token);
                char *nb = ab ? go_cstrdup(ab)
                              : go_cfmt("%s%s", pfx ? pfx : "", amsg);
                char *_cf = go_conv_ioc_alt_to_stmt(t, r->alt_token, nb, label);
                s = go_ca(s, _cf); free(_cf); free(ab); free(nb);
            }
            { char *_cf = go_cfmt("            break;\n"); s = go_ca(s, _cf); free(_cf); }
        }
        if(unk_pm) {
            char *ia = go_cfmt("in->value.%s", go_flat_ir_member_token(unk_pm));
            char *body = arm_prim_to(unk_un, unk_pm, ia,
                                     "out->value.choice.unknown");
            free(ia);
            { char *_cf = go_cfmt("        case (int32_t)%s_PR_unknown:\n", prbase); s = go_ca(s, _cf); free(_cf); }
            s = go_ca(s, body);
            s = go_ca(s, "            break;\n");
            free(body);
        }
        { char *_cf = go_cfmt("        case (int32_t)%s_PR_NOTHING:\n", prbase); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_CHOICE_NOTHING, \"%s\", \"value\", NULL);\n", label); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        default:\n"); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("            return asn1cgo_fail(err, ASN1CGO_E_CHOICE_BAD, \"%s\", \"value\", \"present=%%d\", (int)in->value.present);\n", label); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("        }\n"); s = go_ca(s, _cf); free(_cf); }
        { char *_cf = go_cfmt("    }\n"); s = go_ca(s, _cf); free(_cf); }
    }
    free(idsw); free(absel); free(rowsel); free(idcopy); free(tpcopy);
    free(prbase); free(tb_); free(label);
    if(vopt) {
        /* the slot is a pointer on both sides; allocate the tree's before
         * it is filled */
        char *lab = go_conv_type_label(t);
        char *alloc = go_cfmt(
            "        out->value = asn1cgo_calloc(1, sizeof(*out->value));\n"
            "        if (!out->value) return asn1cgo_fail(err, ASN1CGO_E_ALLOC, \"%s\", \"value\", NULL);\n"
            "        out->value->present = ", lab);
        s = go_conv_replace_all(s, "in->value.", "in->value->");
        s = go_conv_replace_all(s, "        out->value.present = ", alloc);
        s = go_conv_replace_all(s, "out->value.choice.", "out->value->choice.");
        free(alloc); free(lab);
    }
    /* after the rename: an extra member may itself be named `value` or
     * `criticality` */
    s = go_conv_ioc_rename(s, cid);
    {
        char *x = ioc_extras_to(t, rows[0]);
        s = go_ca(s, x);
        free(x);
    }
    free(rows);
    return s;
}
