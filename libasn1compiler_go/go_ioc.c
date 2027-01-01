/*
 * go_ioc.c — walk-recorded conv facts + the shared conv tables
 * (IOC containers and open types: id/procedure dispatch, NULL-alt,
 * per-spec prefix and IOC error-code).
 *
 * Two roles:
 *   1. The recording functions declared in go_conv.h, called by go_names.c at
 *      the exact points where the walk reads the IOC table / alt markers /
 *      PDU rule / INTEGER classification. Recording, not re-derivation: the
 *      walk owns every structural decision; this TU stores what it decided.
 *   2. The shared tables + lookup helpers the conv emitters (go_conv_to.c /
 *      go_conv_from.c / go_entry.c) read.
 *
 * id-dispatch and procedure-dispatch share one row shape: (id_member, id, criticality, present,
 * alt_token, alt_msg). id-dispatch keys id_member="id"; procedure-dispatch keys "procedureCode"
 * with is_envelope=1 and rows hung off the three envelope CIDs.
 *
 * SCC membership (the per-SCC depth rule) is not recorded: the Flat IR carries every ref edge,
 * so go_conv_to.c computes it (Tarjan) — no walk coupling.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>

#include "asn1c_internal.h"     /* arg_t (required before asn1c_misc.h) */
#include "asn1c_misc.h"         /* asn1c_prefix (the per-spec prefix rule; asn1c_misc.h:55) */

#include "go_conv.h"
#include "go_conv_internal.h"
#include "go_strmap.h"

/* The IR label/token accessors (go_flat.c; the same void* surface the other
 * conv TUs use). */
extern const char *go_conv_ir_tree_base_override(const void *t);
extern const char *go_conv_ir_c_base(const void *t);
extern const char *go_conv_ir_type_label(const void *t);
extern const char *go_conv_ir_member_label(const void *m);

/* ---- the tables ----------------------------------------------------------- */

conv_ioc_row *g_go_conv_iocs = NULL;
int g_go_conv_n_iocs = 0;
static int g_conv_cap_iocs = 0;
static conv_ioc_row *g_conv_bare = NULL;   /* spec_cid, id, id_pred only */
int g_go_conv_n_bare = 0;
static int g_conv_cap_bare = 0;

conv_null_alt *g_go_conv_nullalts = NULL;
int g_go_conv_n_nullalts = 0;
static int g_conv_cap_nullalts = 0;

conv_pdu *g_go_conv_pdus = NULL;
int g_go_conv_n_pdus = 0;
static int g_conv_cap_pdus = 0;

static conv_wide *g_conv_wides = NULL;
static int g_conv_n_wides = 0, g_conv_cap_wides = 0;

int g_go_conv_failed_ = 0;

/* ---- shared string helpers (all conv TUs link these) ---------------------- */

char *
go_ca(char *a, const char *b) {
    size_t la = a ? strlen(a) : 0;
    size_t lb = b ? strlen(b) : 0;
    char *r = realloc(a, la + lb + 1);
    if(!r) return a;
    memcpy(r + la, b ? b : "", lb);
    r[la + lb] = '\0';
    return r;
}

__attribute__((format(ASN1_PRINTF, 1, 2)))
char *
go_cfmt(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    va_list ap2;
    va_copy(ap2, ap);
    int n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if(n < 0) { va_end(ap2); return go_cstrdup(""); }
    char *s = malloc((size_t)n + 1);
    if(!s) { conv_failed_set(); va_end(ap2); return go_cstrdup(""); }
    vsnprintf(s, (size_t)n + 1, fmt, ap2);
    va_end(ap2);
    return s;
}

char *
go_cstrdup(const char *s) {
    char *r = strdup(s ? s : "");
    if(!r) conv_failed_set();
    return r;
}

/* Strip the run prefix off cid (returns a pointer INTO the argument). */
static const char *
cid_strip(const char *cid) {
    /* asked for once: asn1c_prefix() reads the environment each time */
    static const char *pfx;
    static size_t pl;
    if(!pfx) {
        pfx = asn1c_prefix();
        pl = strlen(pfx);
    }
    if(pl && cid && strncmp(cid, pfx, pl) == 0)
        return cid + pl;
    return cid;
}

/* strip + strdup (the stored form of every recorded cid). */
static char *
cid_dup(const char *cid) {
    return go_cstrdup(cid_strip(cid ? cid : ""));
}

int
go_conv_cid_eq(const char *a, const char *b) {
    if(!a || !b) return 0;
    return strcmp(cid_strip(a), cid_strip(b)) == 0;
}

/* The IR name accessor (go_flat.c; declared here not to widen go_flat.h —
 * the conv TUs link against the IR through this one symbol). */


/* tree type base of a node: the IR name (<P><cid>_flat, prefix included per
 * the per-spec prefix rule) minus "_flat" = <P><cid>, the tree typedef base (<P><cid>_t) and the
 * converter name base. NULL for an anonymous nested node (its IR name is the
 * empty-issued "_flat"). Malloc'd; caller frees. */
char *
go_conv_tree_base(const void *t) {
    /* the override first (the bare-named container clones carry a prefixed
     * tree typedef; per-spec prefix and Flat naming) */
    const char *ov = t ? go_conv_ir_tree_base_override(t) : NULL;
    if(ov && *ov) return go_cstrdup(ov);
    const char *nm = t ? go_conv_ir_name(t) : NULL;
    if(!nm || !*nm) return NULL;
    size_t n = strlen(nm);
    if(n < 6 || strcmp(nm + n - 5, "_flat") != 0) return NULL;
    char *b = malloc(n - 5 + 1);
    if(!b) { conv_failed_set(); return go_cstrdup(""); }
    memcpy(b, nm, n - 5);
    b[n - 5] = '\0';
    return b;
}

/* The base of the node's C-side tags (the _PR enum, the struct tag of an
 * inline alternative): the target's for an alias of a CHOICE (C has only
 * `typedef Orig_t Alias_t;`), else the tree base. Function and Flat names
 * keep using go_conv_tree_base. */
char *
go_conv_c_base(const void *t) {
    const char *c = t ? go_conv_ir_c_base(t) : NULL;
    if(c && *c) return go_cstrdup(c);
    return go_conv_tree_base(t);
}

char *
go_conv_flat_name(const void *t) {
    return go_cstrdup(t ? go_conv_ir_name(t) : "");
}

char *
go_conv_type_label(const void *t) {
    /* the recorded td->name display label (expr->Identifier verbatim,
     * prefix-free, hyphens kept — e.g. "Function-Description",
     * unprefixed even under an ASN1C_PREFIX run); falls back to the prefixed tree base when
     * unrecorded. */
    const char *lbl = go_conv_ir_type_label(t);
    if(lbl && *lbl) return go_cstrdup(lbl);
    return go_conv_tree_base(t);
}

/* The member's display label (its recorded ASN.1 Identifier, hyphens kept —
 * the td-member name string, asn1c_C.c:3119); falls back to the member
 * token. Malloc'd. */
char *
go_conv_member_label(const void *m) {
    const char *lbl = go_conv_ir_member_label(m);
    if(lbl && *lbl) return go_cstrdup(lbl);
    lbl = go_flat_ir_member_token((const flat_member *)m);
    return go_cstrdup(lbl ? lbl : "");
}

int
go_conv_is_wide(const char *cid) {
    if(!cid) return 0;
    for(int i = 0; i < g_conv_n_wides; i++)
        if(go_conv_cid_eq(g_conv_wides[i].cid, cid)) return 1;
    return 0;
}

/* A wide INTEGER/ENUMERATED leaf (INTEGER_t/ENUMERATED_t in C) converts
 * through the unsigned asn_umax2INTEGER / asn_INTEGER2umax verbs only when
 * its Go type is uint64; int64 and int32 (ENUMERATED) need the signed imax verbs. */
int
go_conv_wide_unsigned(void *t) {
    const char *prim = go_flat_ir_prim(t);
    return !(prim && (strcmp(prim, "int64_t") == 0
                      || strcmp(prim, "int32_t") == 0));
}

/* "<node>\001<alt>" of the first g_nullalts_indexed NULL alternatives */
static gsmap g_nullalt_ix;
static int g_nullalts_indexed;

int
go_conv_is_null_alt(const char *node_cid, const char *alt_token) {
    if(!node_cid || !alt_token) return 0;
    while(g_nullalts_indexed < g_go_conv_n_nullalts) {
        const conv_null_alt *a = &g_go_conv_nullalts[g_nullalts_indexed];
        char *k = go_cfmt("%s\001%s", cid_strip(a->node_cid), a->alt_token);
        int ok = gsmap_put_first(&g_nullalt_ix, k, 0);
        free(k);
        if(!ok) { conv_failed_set(); return 0; }
        g_nullalts_indexed++;
    }
    char *k = go_cfmt("%s\001%s", cid_strip(node_cid), alt_token);
    int v, found = gsmap_get(&g_nullalt_ix, k, &v);
    free(k);
    return found;
}

/* The part of a compound C name ("T__m") that stands for the member whose
 * C token is `member`: a member named as a C keyword is upper-cased where it
 * is declared ("Struct"), not inside a compound name ("T__struct"). No ASN.1
 * identifier starts with an upper-case letter. */
char *
go_conv_cid_part(const char *member) {
    char *r = go_cstrdup(member);
    if(r) r[0] = (char)tolower((unsigned char)r[0]);
    return r;
}

int
go_conv_ioc_row_null_alt(const conv_ioc_row *r) {
    if(!r || !r->spec_cid || !r->alt_token) return 0;
    size_t n = strlen(r->spec_cid) + sizeof("__value");
    char *node = malloc(n);
    if(!node) return 0;
    snprintf(node, n, "%s__value", r->spec_cid);
    int yes = go_conv_is_null_alt(node, r->alt_token);
    free(node);
    return yes;
}

static const conv_ioc_row *
conv_ioc_first(const char *spec_cid) {
    for(int i = 0; i < g_go_conv_n_iocs; i++)
        if(go_conv_cid_eq(g_go_conv_iocs[i].spec_cid, spec_cid))
            return &g_go_conv_iocs[i];
    return NULL;
}

int
go_conv_ioc_has(const char *spec_cid) {
    return conv_ioc_first(spec_cid) != NULL;
}

const char *
go_conv_ioc_value_member(const char *spec_cid) {
    const conv_ioc_row *r = conv_ioc_first(spec_cid);
    return r && r->value_member ? r->value_member : "value";
}

int
go_conv_ioc_value_opt(const char *spec_cid) {
    const conv_ioc_row *r = conv_ioc_first(spec_cid);
    return r ? r->value_opt : 0;
}

int
go_conv_ioc_is_extra(const conv_ioc_row *r, const char *tok) {
    return strcmp(tok, r->id_member) != 0
        && !(r->crit_member && strcmp(tok, r->crit_member) == 0)
        && strcmp(tok, r->value_member) != 0;
}

/* Replace every occurrence of `from` in s by `to`; frees s. */
char *
go_conv_replace_all(char *s, const char *from, const char *to) {
    size_t fl = strlen(from), tl = strlen(to), n = 0;
    if(!s || fl == 0 || strcmp(from, to) == 0) return s;
    for(const char *p = s; (p = strstr(p, from)); p += fl) n++;
    if(n == 0) return s;
    char *out = malloc(strlen(s) + n * (tl > fl ? tl - fl : 0) + 1);
    if(!out) { conv_failed_set(); return s; }
    char *o = out;
    const char *p = s, *q;
    while((q = strstr(p, from))) {
        memcpy(o, p, (size_t)(q - p)); o += q - p;
        memcpy(o, to, tl); o += tl;
        p = q + fl;
    }
    strcpy(o, p);
    free(s);
    return out;
}

char *
go_conv_ioc_rename(char *s, const char *spec_cid) {
    const conv_ioc_row *r = conv_ioc_first(spec_cid);
    if(!r) return s;
    /* two phases through placeholders, so a member that is itself named
     * `value` or `criticality` cannot be rewritten twice */
    s = go_conv_replace_all(s, "->value.", "->\001V.");
    s = go_conv_replace_all(s, "->value->", "->\001V->");
    s = go_conv_replace_all(s, "->value)", "->\001V)");
    s = go_conv_replace_all(s, "->value =", "->\001V =");
    s = go_conv_replace_all(s, "->criticality", "->\001C");
    char *to_v = go_cfmt("->%s.", r->value_member ? r->value_member : "value");
    s = go_conv_replace_all(s, "->\001V.", to_v);
    free(to_v);
    to_v = go_cfmt("->%s->", r->value_member ? r->value_member : "value");
    s = go_conv_replace_all(s, "->\001V->", to_v);
    free(to_v);
    to_v = go_cfmt("->%s)", r->value_member ? r->value_member : "value");
    s = go_conv_replace_all(s, "->\001V)", to_v);
    free(to_v);
    to_v = go_cfmt("->%s =", r->value_member ? r->value_member : "value");
    s = go_conv_replace_all(s, "->\001V =", to_v);
    free(to_v);
    char *to_c = go_cfmt("->%s", r->crit_member ? r->crit_member : "criticality");
    s = go_conv_replace_all(s, "->\001C", to_c);
    free(to_c);
    return s;
}

/* A struct whose open type has its id in another struct: the generic
 * conversion of the struct reads the C names of the value union off the Flat
 * node <cid>__value; the C names carry the open type member's own name. */
typedef struct { char *spec_cid, *member; } conv_cross;
static conv_cross *g_conv_cross = NULL;
static int g_conv_n_cross = 0, g_conv_cap_cross = 0;

void
go_conv_record_cross(const char *spec_cid, const char *value_member) {
    if(g_conv_n_cross + 1 > g_conv_cap_cross) {
        int nc = g_conv_cap_cross ? g_conv_cap_cross * 2 : 8;
        conv_cross *nr = realloc(g_conv_cross, (size_t)nc * sizeof(conv_cross));
        if(!nr) { conv_failed_set(); return; }
        g_conv_cross = nr;
        g_conv_cap_cross = nc;
    }
    g_conv_cross[g_conv_n_cross].spec_cid = cid_dup(spec_cid);
    g_conv_cross[g_conv_n_cross].member = go_cstrdup(value_member);
    g_conv_n_cross++;
}

/* The converter body s of the struct node spec_cid (tree base tb): the C
 * names of its value union carry the open type member's name. */
char *
go_conv_cross_rename(char *s, const char *spec_cid, const char *tb) {
    for(int i = 0; i < g_conv_n_cross; i++) {
        if(!go_conv_cid_eq(g_conv_cross[i].spec_cid, spec_cid)) continue;
        char *from = go_cfmt("%s__value", tb);
        char *part = go_conv_cid_part(g_conv_cross[i].member);
        char *to = go_cfmt("%s__%s", tb, part);
        free(part);
        s = go_conv_replace_all(s, from, to);
        free(from); free(to);
        break;
    }
    return s;
}

typedef struct {
    char *top, *vgrp, *vmem, *igrp, *imem;
    int vopt, iopt;
    char *vcond, *icond;    /* conditions on `in`, instead of the members */
    int nloops;             /* loops over lists around the check (the open
                             * type is in the element of a SEQUENCE OF or
                             * SET OF): index asn1cgo_i<k> runs to cnt[k] */
    char *cnt[GO_XCHECK_MAXLOOPS];
} conv_xcheck;
static conv_xcheck *g_conv_xchk = NULL;
static int g_conv_n_xchk = 0, g_conv_cap_xchk = 0;

void
go_conv_record_cross_check(const char *top_cid, const char *vgrp,
                           const char *vmem, int vopt, const char *igrp,
                           const char *imem, int iopt) {
    if(g_conv_n_xchk + 1 > g_conv_cap_xchk) {
        int nc = g_conv_cap_xchk ? g_conv_cap_xchk * 2 : 8;
        conv_xcheck *nr = realloc(g_conv_xchk, (size_t)nc * sizeof(conv_xcheck));
        if(!nr) { conv_failed_set(); return; }
        g_conv_xchk = nr;
        g_conv_cap_xchk = nc;
    }
    conv_xcheck *x = &g_conv_xchk[g_conv_n_xchk++];
    x->top = cid_dup(top_cid);
    x->vgrp = vgrp ? go_cstrdup(vgrp) : NULL;
    x->vmem = go_cstrdup(vmem);
    x->vopt = vopt;
    x->igrp = igrp ? go_cstrdup(igrp) : NULL;
    x->imem = go_cstrdup(imem);
    x->iopt = iopt;
    x->vcond = x->icond = NULL;
}

void
go_conv_record_cross_check_cond(const char *node_cid, const char *vcond,
                                const char *icond, const char *label) {
    if(g_conv_n_xchk + 1 > g_conv_cap_xchk) {
        int nc = g_conv_cap_xchk ? g_conv_cap_xchk * 2 : 8;
        conv_xcheck *nr = realloc(g_conv_xchk, (size_t)nc * sizeof(conv_xcheck));
        if(!nr) { conv_failed_set(); return; }
        g_conv_xchk = nr;
        g_conv_cap_xchk = nc;
    }
    conv_xcheck *x = &g_conv_xchk[g_conv_n_xchk++];
    memset(x, 0, sizeof *x);
    x->top = cid_dup(node_cid);
    x->vmem = go_cstrdup(label);
    x->vcond = go_cstrdup(vcond);
    x->icond = go_cstrdup(icond);
}

void
go_conv_record_cross_check_loops(const char *node_cid, const char *vcond,
                                 const char *icond, const char *label,
                                 int nloops, const char *const *cnt) {
    int k;
    go_conv_record_cross_check_cond(node_cid, vcond, icond, label);
    if(g_conv_n_xchk < 1 || nloops > GO_XCHECK_MAXLOOPS) return;
    g_conv_xchk[g_conv_n_xchk - 1].nloops = nloops;
    for(k = 0; k < nloops; k++)
        g_conv_xchk[g_conv_n_xchk - 1].cnt[k] = go_cstrdup(cnt[k]);
}

/* Appended to the to_tree body of top-level struct node cid: a value whose
 * open type is present and whose id is not (the group of the id absent, the
 * id OPTIONAL and absent) is refused. */
char *
go_conv_cross_check(char *s, const char *cid, const char *label) {
    for(int i = 0; i < g_conv_n_xchk; i++) {
        conv_xcheck *x = &g_conv_xchk[i];
        if(!go_conv_cid_eq(x->top, cid)) continue;
        if(x->vcond && x->nloops > 0) {
            /* one check per element of the lists around the open type */
            char *c = go_cfmt("    {\n");
            char *t;
            for(int k = 0; k < x->nloops; k++) {
                t = go_cfmt("        for (size_t asn1cgo_i%d = 0; asn1cgo_i%d < %s; "
                            "asn1cgo_i%d++)\n", k, k, x->cnt[k], k);
                c = go_ca(c, t);
                free(t);
            }
            t = go_cfmt("            if ((%s) && !(%s))\n"
                        "                return asn1cgo_fail(err, ASN1CGO_E_IOC_MISMATCH, \"%s\", \"%s\", "
                        "\"the open type is present and its id is not\");\n"
                        "    }\n",
                        x->vcond, x->icond, label, x->vmem);
            c = go_ca(c, t);
            free(t);
            s = go_ca(s, c);
            free(c);
            continue;
        }
        if(x->vcond) {
            char *c = go_cfmt("    if ((%s) && !(%s))\n"
                              "        return asn1cgo_fail(err, ASN1CGO_E_IOC_MISMATCH, \"%s\", \"%s\", "
                              "\"the open type is present and its id is not\");\n",
                              x->vcond, x->icond, label, x->vmem);
            s = go_ca(s, c);
            free(c);
            continue;
        }
        /* open type present: its group exists, the OPTIONAL slot is set */
        char *vc;
        if(x->vgrp && x->vopt)
            vc = go_cfmt("in->%s && in->%s->%s", x->vgrp, x->vgrp, x->vmem);
        else if(x->vgrp)
            vc = go_cfmt("in->%s", x->vgrp);
        else if(x->vopt)
            vc = go_cfmt("in->%s", x->vmem);
        else
            vc = go_cfmt("1");
        char *ic;
        if(x->igrp && x->iopt)
            ic = go_cfmt("in->%s && in->%s->%s", x->igrp, x->igrp, x->imem);
        else if(x->igrp)
            ic = go_cfmt("in->%s", x->igrp);
        else if(x->iopt)
            ic = go_cfmt("in->%s", x->imem);
        else
            ic = go_cfmt("1");
        char *c = go_cfmt("    if ((%s) && !(%s))\n"
                          "        return asn1cgo_fail(err, ASN1CGO_E_IOC_MISMATCH, \"%s\", \"%s\", "
                          "\"the open type is present and its id is not\");\n",
                          vc, ic, label, x->vmem);
        s = go_ca(s, c);
        free(c); free(vc); free(ic);
    }
    return s;
}

/* ---- recording (called by go_names.c through go_conv.h) ------------------- */

void
go_conv_record_ioc_row(const char *spec_cid, const char *id_member,
                       int64_t id, int64_t criticality, int present,
                       const char *alt_token, const char *alt_msg,
                       int is_envelope, const char *id_gov,
                       const char *crit_gov, int id_literal,
                       const char *id_go, const char *crit_member,
                       const char *crit_go, const char *value_member,
                       int value_opt, const char *id_pred) {
    if(g_go_conv_n_iocs + 1 > g_conv_cap_iocs) {
        int nc = g_conv_cap_iocs ? g_conv_cap_iocs * 2 : 64;
        conv_ioc_row *nr = realloc(g_go_conv_iocs,
                                   (size_t)nc * sizeof(conv_ioc_row));
        if(!nr) { conv_failed_set(); return; }
        g_go_conv_iocs = nr;
        g_conv_cap_iocs = nc;
    }
    conv_ioc_row *r = &g_go_conv_iocs[g_go_conv_n_iocs++];
    r->spec_cid = cid_dup(spec_cid);
    r->id_member = go_cstrdup(id_member ? id_member : "id");
    r->id_go = go_cstrdup(id_go ? id_go : "Id");
    r->crit_member = crit_member ? go_cstrdup(crit_member) : NULL;
    r->crit_go = crit_go ? go_cstrdup(crit_go) : NULL;
    r->value_member = go_cstrdup(value_member ? value_member : "value");
    r->value_opt = value_opt;
    r->id = id;
    r->criticality = criticality;
    r->present = present;
    r->alt_token = go_cstrdup(alt_token ? alt_token : "");
    r->alt_msg = cid_dup(alt_msg ? alt_msg : "");
    r->is_envelope = is_envelope;
    r->id_gov = go_cstrdup(id_gov ? id_gov : "");
    r->crit_gov = crit_gov ? go_cstrdup(crit_gov) : NULL;
    r->id_literal = id_literal;
    r->id_type = r->id_type_module = NULL;
    r->crit_lit = NULL;
    r->unlisted = 0;
    r->id_pred = id_pred ? go_cstrdup(id_pred) : NULL;
}

void
go_conv_record_ioc_bare_row(const char *spec_cid, int64_t id,
                            const char *id_pred) {
    if(g_go_conv_n_bare + 1 > g_conv_cap_bare) {
        int nc = g_conv_cap_bare ? g_conv_cap_bare * 2 : 16;
        conv_ioc_row *nr = realloc(g_conv_bare, (size_t)nc * sizeof(*nr));
        if(!nr) { conv_failed_set(); return; }
        g_conv_bare = nr;
        g_conv_cap_bare = nc;
    }
    conv_ioc_row *r = &g_conv_bare[g_go_conv_n_bare++];
    memset(r, 0, sizeof(*r));
    r->spec_cid = cid_dup(spec_cid);
    r->id = id;
    r->id_pred = id_pred ? go_cstrdup(id_pred) : NULL;
}

int
go_conv_ioc_add_bare_rows(const char *spec_cid, const conv_ioc_row **rows,
                          int nrows) {
    for(int i = 0; i < g_go_conv_n_bare; i++)
        if(go_conv_cid_eq(g_conv_bare[i].spec_cid, spec_cid))
            rows[nrows++] = &g_conv_bare[i];
    return nrows;
}

/* The id member of the row recorded last is of a defined type: a value of the
 * class field is converted to it */
void
go_conv_record_ioc_id_type(const char *type, const char *module) {
    if(!g_go_conv_n_iocs) return;
    g_go_conv_iocs[g_go_conv_n_iocs - 1].id_type = go_cstrdup(type);
    g_go_conv_iocs[g_go_conv_n_iocs - 1].id_type_module = go_cstrdup(module);
}

/* The row recorded last is of an extensible linked set */
void
go_conv_record_ioc_unlisted(void) {
    if(g_go_conv_n_iocs) g_go_conv_iocs[g_go_conv_n_iocs - 1].unlisted = 1;
}

/* The value of the criticality column of the row recorded last, where it has
 * no enumerand to name */
void
go_conv_record_ioc_crit_lit(const char *literal) {
    if(!g_go_conv_n_iocs) return;
    g_go_conv_iocs[g_go_conv_n_iocs - 1].crit_lit = go_cstrdup(literal);
}

void
go_conv_record_null_alt(const char *node_cid, const char *alt_token,
                        int tree_ptr, const char *tree_member) {
    if(g_go_conv_n_nullalts + 1 > g_conv_cap_nullalts) {
        int nc = g_conv_cap_nullalts ? g_conv_cap_nullalts * 2 : 16;
        conv_null_alt *nr = realloc(g_go_conv_nullalts,
                                    (size_t)nc * sizeof(conv_null_alt));
        if(!nr) { conv_failed_set(); return; }
        g_go_conv_nullalts = nr;
        g_conv_cap_nullalts = nc;
    }
    conv_null_alt *r = &g_go_conv_nullalts[g_go_conv_n_nullalts++];
    r->node_cid = cid_dup(node_cid);
    r->alt_token = go_cstrdup(alt_token ? alt_token : "");
    r->tree_ptr = tree_ptr;
    r->tree_member = go_cstrdup(tree_member ? tree_member : "");
}

void
go_conv_record_pdu(const char *cid) {
    if(g_go_conv_n_pdus + 1 > g_conv_cap_pdus) {
        int nc = g_conv_cap_pdus ? g_conv_cap_pdus * 2 : 64;
        conv_pdu *nr = realloc(g_go_conv_pdus, (size_t)nc * sizeof(conv_pdu));
        if(!nr) { conv_failed_set(); return; }
        g_go_conv_pdus = nr;
        g_conv_cap_pdus = nc;
    }
    for(int i = 0; i < g_go_conv_n_pdus; i++)
        if(!g_go_conv_pdus[i].alias_cid && go_conv_cid_eq(g_go_conv_pdus[i].cid, cid))
            return;
    memset(&g_go_conv_pdus[g_go_conv_n_pdus], 0, sizeof g_go_conv_pdus[0]);
    g_go_conv_pdus[g_go_conv_n_pdus++].cid = cid_dup(cid);
}

void
go_conv_record_pdu_alias(const char *target_cid, const char *alias_cid,
                         const char *alias_go, const char *alias_label,
                         const char *alias_module) {
    if(g_go_conv_n_pdus + 1 > g_conv_cap_pdus) {
        int nc = g_conv_cap_pdus ? g_conv_cap_pdus * 2 : 64;
        conv_pdu *nr = realloc(g_go_conv_pdus, (size_t)nc * sizeof(conv_pdu));
        if(!nr) { conv_failed_set(); return; }
        g_go_conv_pdus = nr;
        g_conv_cap_pdus = nc;
    }
    for(int i = 0; i < g_go_conv_n_pdus; i++)
        if(g_go_conv_pdus[i].alias_cid
           && go_conv_cid_eq(g_go_conv_pdus[i].alias_cid, alias_cid))
            return;
    conv_pdu *p = &g_go_conv_pdus[g_go_conv_n_pdus++];
    p->cid = cid_dup(target_cid);
    p->alias_cid = cid_dup(alias_cid);
    p->alias_go = go_cstrdup(alias_go ? alias_go : "");
    p->alias_label = go_cstrdup(alias_label ? alias_label : "");
    p->alias_module = go_cstrdup(alias_module ? alias_module : "");
}

void
go_conv_record_wide_integer(const char *cid) {
    if(g_conv_n_wides + 1 > g_conv_cap_wides) {
        int nc = g_conv_cap_wides ? g_conv_cap_wides * 2 : 16;
        conv_wide *nr = realloc(g_conv_wides, (size_t)nc * sizeof(conv_wide));
        if(!nr) { conv_failed_set(); return; }
        g_conv_wides = nr;
        g_conv_cap_wides = nc;
    }
    for(int i = 0; i < g_conv_n_wides; i++)
        if(go_conv_cid_eq(g_conv_wides[i].cid, cid)) return;
    g_conv_wides[g_conv_n_wides++].cid = cid_dup(cid);
}

/* Forget every record: the names of an instance's module are made a second
 * time (go_home_pass_reset). The arrays stay for the next records. */
void
go_conv_reset(void) {
    g_go_conv_n_iocs = 0;
    g_go_conv_n_bare = 0;
    g_go_conv_n_nullalts = 0;
    gsmap_free(&g_nullalt_ix);
    g_nullalts_indexed = 0;
    g_go_conv_n_pdus = 0;
    g_conv_n_wides = 0;
    g_conv_n_cross = 0;
    g_conv_n_xchk = 0;
}
