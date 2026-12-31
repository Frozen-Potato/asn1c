/*
 * go_flat.c — Flat C emission (the leaf-kind-to-Flat-C mapping table; the
 * LP64 Flat layout rule).
 *
 * Scope of this TU:
 *   - the Flat IR: one flat_type per ASN.1 type the walk visits, shaped per
 *     Flat naming (verbatim member tokens; leaf = bare typedef; named SEQ OF =
 *     {items,count}; inline SEQ OF / SEQUENCE / CHOICE nested exactly as the
 *     .h nests them; CHOICE slot pointer iff asn1c's union member is one
 *     (Flat CHOICE layout, masked marker tests per the marker-reading rule); no slot for a NULL
 *     alt (NULL-alt refinement); native-width INTEGER Flat members);
 *   - the LP64 layout engine: every size/align/offset computed HERE
 *     from the ABI rule table + member placement (the layout rule: the
 *     generator never asks the compiler);
 *   - the three file writers: per-package <P><pkg>_flat.h (run-prefixed,
 *     dependency order, forward declarations for recursion), the matching
 *     <P><pkg>_layout_check.c (_Static_asserts on the computed literals),
 *     and each Go package's layout.go (the same literals + the init() guard).
 *
 * IR capture: NOT a second walk. go_names.c calls the go_flat_* hooks below
 * at the exact points where it has already made each structural decision
 * (chased terminal, go_member_stars star, minted inline name, value-union
 * membership); the Flat tree and the Go name tree are therefore captured by
 * construction, never re-derived. The hooks are declared in go_flat.h.
 *
 * Cross-module member types: a Flat member whose referenced type lives in
 * another module's package emits `#include "<P><other_pkg>_flat.h"` into the
 * referencing package's header (quoted include, one per foreign package,
 * sorted; both headers sit in the same c/ dir per the generated-module
 * layout rule, resolved by the
 * cgo -I flag).
 *
 * Shared primitives (asn1cgo_bytes_flat / asn1cgo_bits_flat) and the rt
 * files (arena/err/types) are copied once per module into c/rt/ by
 * go_flat_copy_rt; every <P><pkg>_flat.h includes "rt/types.h".
 */
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <stdint.h>
#include <asn1_portable.h>     /* Windows: mkdir(2) with one argument */

#include "asn1c_internal.h"     /* arg_t (required before asn1c_misc.h) */
#include "asn1c_misc.h"         /* asn1c_prefix (per-spec prefix; asn1c_misc.h:55) */

#include "go_flat.h"

#include <stdarg.h>
#include "go_conv_internal.h"
#include "go_conv.h"
#include "go_leaf.h"
#include "go_strmap.h"

/* ---------------------------------------------------------------------------
 * Small helpers (this TU's own; go_names.c's equivalents are file-static).
 * `failed` lives in the bag defined below; a one-bit out-of-line cell keeps
 * the helpers_compilable before the bag's definition.
 * ------------------------------------------------------------------------ */
extern int go_oer_disabled(void);

static int g_flat_failed_;

#define g_flat_failed_set() do { g_flat_failed_ = 1; } while(0)

/* Append b to a (malloc growth; on OOM a is returned unchanged). */
static char *
fa(char *a, const char *b);

static char *
fap(char *a, const char *fmt, ...) {
    va_list ap;
    char sbuf[1024];
    va_start(ap, fmt);
    int n = vsnprintf(sbuf, sizeof sbuf, fmt, ap);
    va_end(ap);
    if(n < 0) { g_flat_failed_set(); return a; }
    if((size_t)n < sizeof sbuf) return fa(a, sbuf);
    /* longer than the stack buffer (long names): no truncation */
    char *big = malloc((size_t)n + 1);
    if(!big) { g_flat_failed_set(); return a; }
    va_start(ap, fmt);
    vsnprintf(big, (size_t)n + 1, fmt, ap);
    va_end(ap);
    char *r = fa(a, big);
    free(big);
    return r;
}

static char *
fa(char *a, const char *b) {
    size_t la = a ? strlen(a) : 0;
    size_t lb = b ? strlen(b) : 0;
    char *r = realloc(a, la + lb + 1);
    if(!r) return a;
    memcpy(r + la, b ? b : "", lb);
    r[la + lb] = '\0';
    return r;
}

static char *
fstrdup(const char *s) {
    char *r = strdup(s ? s : "");
    if(!r) g_flat_failed_set();
    return r;
}

static void *
fxrealloc(void *p, size_t n) {
    void *r = realloc(p, n);
    if(!r) g_flat_failed_set();
    return r;
}

/* module_pkg of a module name (lowercase, '-' -> '_'; the output-root rule). */
char *go_module_pkg_name(const char *module_name);

static char *
flat_module_pkg(const char *module_name) {
    return go_module_pkg_name(module_name);
}

/* ---------------------------------------------------------------------------
 * IR construction (called by go_names.c through go_flat.h).
 * ------------------------------------------------------------------------ */

/* A Flat member's type: a primitive token (FT_PRIM), a named <X>_flat
 * reference (FT_REF — stars=1 for a pointer slot), or a nested anonymous
 * struct (FT_NESTED — an inline SEQ OF {items,count}, an inline CHOICE, or
 * the open-type value union; stars=1 behind a pointer member). */
typedef enum {
    FT_PRIM,
    FT_REF,
    FT_NESTED
} flat_member_kind_e;

struct flat_member {
    flat_member_kind_e kind;
    char *prim;        /* FT_PRIM: the C type token                        */
    char *ref;         /* FT_REF: the referenced type's cid                */
    int nested_ix;     /* FT_NESTED: the nested node's INDEX (the types
                        * array reallocs on every mint, so NO node pointer
                        * is ever held across hook calls)                  */
    char *token;       /* the member token, verbatim                */
    char *label;       /* display label: the ASN.1 member Identifier
                        * verbatim (asn1c_C.c:3119 emits expr->Identifier
                        * as the member's td-name string, hyphens kept);
                        * NULL = unrecorded (emission uses the token).     */
    int stars;         /* 1 = a pointer slot                                */
    int c_alias;       /* the C tree member is typed by a named instance of a
                        * parameterized type (struct N1 *, N1 a typedef of the
                        * instance): the converter casts to the instance type */
    int tree_ptr;      /* the Flat slot is by value but the C tree slot is a
                        * pointer (a DEFAULT member or a mandatory member
                        * written with RepresentAsPointer)                   */
    char *tree_member; /* CHOICE alt: the union member name when it differs
                        * from the _PR suffix (a reserved word, upcased)     */
    char *tree_token;  /* CHOICE alt: the C tree's member name when it differs
                        * from token (an alt `present`); NULL = same         */
    int strk;          /* bytes_flat member holding a BMPString (1) or
                        * UniversalString (2): the glue converts UTF-8 <->
                        * UCS-2/UCS-4; an OBJECT IDENTIFIER (3) or
                        * RELATIVE-OID (4): []uint64 arcs <-> 4 bytes per arc
                        * (little endian); 0 = bytes as-is                  */
    int strz;          /* bytes_flat member of a restricted string / time type
                        * (1): the tree buffer is
                        * allocated even when empty (the C constraint
                        * functions reject a NULL buf, "value not given");
                        * 2 = OBJECT IDENTIFIER, 3 = RELATIVE-OID: the tree
                        * slot is filled by the C arc functions             */
    int wide;          /* INTEGER_t-backed int64/uint64 member (the tree slot
                        * is an INTEGER_t, not a native long)               */
    uint64_t offset;  /* computed (LP64 layout rule)                   */
};

typedef enum {
    FLT_STRUCT,   /* SEQUENCE / CHOICE / field-shaped spec envelope        */
    FLT_LEAF,     /* `typedef <prim> X_flat;`                              */
    FLT_SEQOF,    /* `typedef struct { elem *items; size_t count; } */
    FLT_ALIAS     /* `typedef of_flat X_flat;` (SingleContainer clone)     */
} flat_type_kind_e;

struct flat_type {
    flat_type_kind_e kind;
    char *name;         /* <P><CIdent>_flat (run prefix, _flat suffix)     */
    char *cid;          /* <CIdent> (prefix-stripped normalized form)      */
    char *label;        /* display label: the asn1c td->name string
                         * — the ASN.1 expr->Identifier verbatim, hyphens
                         * kept, run prefix NEVER applied (td->name is a
                         * display name; asn1c's C output carries it
                         * unprefixed even under ASN1C_PREFIX). NULL = unrecorded (falls back
                         * to the C-ident form at emission).                */
    const char *module; /* owning module name (borrowed)                    */
    flat_member *members;
    int n_members, cap_members;
    char **null_ptrs;   /* tokens of mandatory NULL members written with
                         * RepresentAsPointer: no Flat slot, but the C tree
                         * slot is a NULL_t pointer the converter allocates */
    int n_null_ptrs;
    char *prim;         /* FLT_LEAF                                        */
    int strk;           /* FLT_LEAF bytes: 1 BMPString, 2 UniversalString,
                         * 3 OBJECT IDENTIFIER, 4 RELATIVE-OID               */
    int strz;           /* FLT_LEAF bytes: see flat_member.strz             */
    char *elem;         /* FLT_SEQOF element cid (or prim token)            */
    int elem_prim;      /* 1 = elem is a primitive token                    */
    int is_set_of;      /* 1 = SET OF list (converter spells ASN_SET_ADD)   */
    char *alias_of;     /* FLT_ALIAS target cid                             */
    char *tree_base;    /* tree typedef base override (a bare-
                         * named FLAT whose C typedef is prefixed —
                         * the container clones: Flat ProtocolIE_Container_
                         * P0_flat, tree PFX_ProtocolIE_Container_P0).
                         * NULL = derive from name (strip _flat).           */
    char *c_alias_of;   /* top-level `A ::= B` that resolves to a CHOICE B:
                         * B's cid. C has only `typedef B_t A_t;`, so every
                         * C-side tag (the _PR enum, the struct tags of the
                         * inline alternatives) is B's, not A's              */
    char *c_base;       /* resolved C tree base the node's C spellings use
                         * (A and A's inline descendants); NULL = the node's
                         * own tree base. Filled lazily by flat_c_resolve.  */
    int nested_only;    /* 1 = rides inside a parent member (no typedef)    */
    int inline_elem;    /* 1 = an inline (anonymous) element/alt type: the C
                         * tree type has no `<cid>_t` typedef and no exported
                         * asn_DEF_<cid>; the conv file declares the _t alias
                         * from tree_ctype and frees through the owning tree */
    int null_leaf;      /* 1 = the hidden leaf of a NULL TYPE assignment: an
                         * int32 placeholder slot, Go type = the named struct
                         * type; only SEQUENCE OF elements resolve to it    */
    char *tree_ctype;   /* inline_elem: the C spelling of the tree type     */
    char *go_type;      /* inline_elem leaf: the Go element type text (the
                         * unnamed leaf mapping, e.g. int64); NULL = a named
                         * Go type (the camel of the Flat name)             */
    int is_choice;      /* 1 = a CHOICE layout (present first)              */
    int choice_ext;     /* 1 = the CHOICE has an extension marker: an
                         * alternative it does not know decodes to NOTHING  */
    uint64_t size, align;
    int laid_out, in_progress;
    char *tag;          /* struct tag where (name) is a tag of the C headers
                         * (flat_tag_names); NULL: the tag is (name)       */
};

/* The per-run Flat bag. */
typedef struct {
    flat_type *types;
    int n_types, cap_types;
    int cur_ix;         /* the struct members currently land on (-1 none);
                         * an INDEX — the array reallocs on every mint      */
    int failed;
} flat_bag;

static flat_bag g_flat;

/* The most-recent go_flat_struct_nested mint index (the value-union
 * register: go_emit_spec mints the __value node, then the alt rows attach
 * onto it from emit_spec_value_alts). An INDEX register, not a pointer:
 * the types array reallocs between the mint and the rows. */
static int g_flat_last_nest = -1;

/* The node whose member row landed LAST (cur, or the _on hook's resolved
 * target) — the target of go_flat_label_last_member, set by every member
 * hook right before the row lands. */
static int g_flat_last_member_owner = -1;

/* Node pointer valid only WITHIN one go_flat call (never across mints). */
static flat_type *
flat_at(int ix) { return ix >= 0 && ix < g_flat.n_types ? &g_flat.types[ix] : NULL; }

static flat_type *flat_new_type(flat_type_kind_e kind, const char *cid,
                                const char *module);
static flat_type *flat_ref_resolve(const char *ref);

static gsmap memo;
static int memo_n = -1;

void
go_flat_reset(void) {
    /* the nodes are dropped, not freed (one second pass at most) */
    memset(&g_flat, 0, sizeof g_flat);
    gsmap_free(&memo);
    memo_n = -1;
    g_flat_last_nest = -1;
    g_flat_last_member_owner = -1;
    g_flat_failed_ = 0;
}

static flat_type *
flat_new_type(flat_type_kind_e kind, const char *cid, const char *module) {
    /* dedup by (cid, module): the walk may reach one construct twice — an
     * inline CHOICE pre-minted as a nested member node, then go_emit_choice's
     * own owner mint for the same construct (the node is then completed as
     * cur). Same node, one IR entry; second mint returns the first. */
    {
        const char *pfx = asn1c_prefix();
        size_t pl = pfx ? strlen(pfx) : 0;
        const char *cs = cid ? cid : "";
        if(pl && strncmp(cs, pfx, pl) == 0) cs += pl;
        if(!*cs) goto no_dedup;   /* anonymous nested nodes: NEVER dedup on
                        * an empty cid (every {items,count} wrapper would
                        * collapse into ONE shared node — the wrong-elem
                        * bug: all nested seqofs rendered the last mint's
                        * element). */
        for(int i = 0; i < g_flat.n_types; i++) {
            flat_type *t = &g_flat.types[i];
            if(t->cid && strcmp(t->cid, cs) == 0
               && (t->module == module
                   || (t->module && module
                       && strcmp(t->module, module) == 0))) {
                /* a nested_only pre-mint being re-minted package-scoped
                 * (or re-bound): adopt it — the walk is entering the
                 * construct now; keep nested_only until the caller emits
                 * it as part of its parent member (the CHOICE case: the
                 * pre-minted member attach stays; go_emit_choice's cur re-bind
                 * populates THIS node either way). */
                return t;
            }
        }
    }
no_dedup:
    ;
    if(g_flat.n_types + 1 > g_flat.cap_types) {
        int nc = g_flat.cap_types ? g_flat.cap_types * 2 : 64;
        flat_type *nt = fxrealloc(g_flat.types,
                                  (size_t)nc * sizeof(flat_type));
        if(!nt) return NULL;
        g_flat.types = nt;
        g_flat.cap_types = nc;
    }
    flat_type *t = &g_flat.types[g_flat.n_types++];
    memset(t, 0, sizeof *t);
    t->kind = kind;
    /* the node NAME is <P><cid>_flat where P is the run prefix and
     * cid arrives already compound-prefixed for aggregates; strip any
     * prefix cid carries, then put the run prefix back ONCE — the same
     * prefix-once rule as go_cid_compound (a cid may arrive prefixed from
     * GO_MKID or bare from a minted inline compound; normalize both). */
    const char *pfx = asn1c_prefix();
    size_t pl = pfx ? strlen(pfx) : 0;
    const char *cs = cid ? cid : "";
    if(pl && strncmp(cs, pfx, pl) == 0) cs += pl;
    char *nm = malloc(pl + strlen(cs) + 6 + 1);
    if(nm) {
        if(pl) memcpy(nm, pfx, pl);
        strcpy(nm + pl, cs);
        strcat(nm + pl, "_flat");
        t->name = nm;
    } else {
        t->name = fstrdup("");
        g_flat_failed_set();
    }
    t->cid = fstrdup(cs);
    t->module = module;
    return t;
}


static void
flat_add_member(flat_type *t, flat_member_kind_e kind, const char *prim,
                const char *ref, int nested_ix, const char *token,
                int stars) {
    if(!t) return;
    if(t->n_members + 1 > t->cap_members) {
        int nc = t->cap_members ? t->cap_members * 2 : 8;
        flat_member *nm = fxrealloc(t->members,
                                    (size_t)nc * sizeof(flat_member));
        if(!nm) return;
        t->members = nm;
        t->cap_members = nc;
    }
    flat_member *m = &t->members[t->n_members++];
    memset(m, 0, sizeof *m);
    m->kind = kind;
    m->prim = prim ? fstrdup(prim) : NULL;
    m->ref = ref ? fstrdup(ref) : NULL;
    m->nested_ix = nested_ix;
    m->token = token ? fstrdup(token) : fstrdup("");
    m->stars = stars;
}

void
go_flat_struct(const char *cid, const char *module) {
    if(getenv("ASN1CGO_FLATDBG"))
        fprintf(stderr, "asn1cgo: flatdbg: struct cid=%s\n", cid ? cid : "?");
    flat_type *t = flat_new_type(FLT_STRUCT, cid, module);
    g_flat.cur_ix = t ? (int)(t - g_flat.types) : -1;
}

void
go_flat_choice(const char *cid, const char *module) {
    flat_type *t = flat_new_type(FLT_STRUCT, cid, module);
    if(t) t->is_choice = 1;
    g_flat.cur_ix = t ? (int)(t - g_flat.types) : -1;
}

/* The CHOICE minted last has an extension marker (X.680 6 b). */
void
go_flat_choice_set_ext(void) {
    if(g_flat.cur_ix >= 0) g_flat.types[g_flat.cur_ix].choice_ext = 1;
}

/* Record that top-level node `cid` is an alias of the CHOICE `target_cid`
 * (the chased terminal): its converters spell the C names of the target. */
void
go_flat_mark_c_alias(const char *cid, const char *target_cid) {
    flat_type *t = flat_ref_resolve(cid);
    if(!t || !target_cid || !*target_cid) return;
    free(t->c_alias_of);
    t->c_alias_of = fstrdup(target_cid);
}

int go_flat_last_nest_get(void) { return g_flat_last_nest; }
void go_flat_last_nest_set(int ix) { g_flat_last_nest = ix; }

int
go_flat_struct_nested(const char *cid, const char *module) {
    ;
    /* a nested anonymous construct with a cid (an inline CHOICE / the
     * open-type value union): a struct that is NOT a package-scoped typedef
     * of its own — it rides inside its parent's member. Returns the node's
     * INDEX (stable across mints); the caller populates it via the
     * _on handle member calls, then attaches it under its parent token. */
    flat_type *t = flat_new_type(FLT_STRUCT, cid, module);
    if(!t) return -1;
    t->nested_only = 1;
    g_flat_last_nest = (int)(t - g_flat.types);
    /* cur stays at the ENCLOSING struct: the caller adds the wrapper member
     * itself via go_flat_member_nested. */
    return g_flat_last_nest;
}

int
go_flat_cur_get(void) {
    return g_flat.cur_ix;
}

void
go_flat_cur_restore(int ix) {
    /* after an inline construct's member recursion (go_emit_choice /
     * go_walk_names_members), cur must return to the ENCLOSING struct: a member
     * AFTER the inline construct belongs to the parent again (e.g. a
     * member after an inline CHOICE member, which would otherwise land
     * inside that CHOICE). */
    if(ix >= 0 && ix < g_flat.n_types) g_flat.cur_ix = ix;
}

int
go_flat_leaf(const char *cid, const char *prim, const char *module) {
    flat_type *t = flat_new_type(FLT_LEAF, cid, module);
    if(!t) return -1;
    t->prim = fstrdup(prim);
    /* bind cur: the caller's go_flat_label_cur (td->name label, right
     * after the leaf mint at go_names.c:3829) must land on THIS node. The
     * real td->name of a leaf typedef'd onto a NativeInteger scalar is the
     * C identifier spelling (asn1c_C.c:3194 uses expr->Identifier — for a
     * scalar leaf that is the C ident, e.g. "FunctionID", no hyphens). */
    g_flat.cur_ix = (int)(t - g_flat.types);
    return g_flat.cur_ix;
}

/* The string / OID flags of a bytes leaf kind. strk: 1 BMPString, 2
 * UniversalString, 3 OBJECT IDENTIFIER, 4 RELATIVE-OID (the Go glue converts
 * at the boundary); strz: 1 restricted string / time type, 2 OBJECT
 * IDENTIFIER, 3 RELATIVE-OID, 4 INTEGER_t content octets (trimmed to the
 * shortest two's complement form when written to the tree), 5 REAL_t content
 * octets (allocated even when empty) (the C converters: allocate when empty / go
 * through the arc functions). Returns 0 when gleaf has neither. */
static int
gleaf_str_flags(int gleaf, int *strk, int *strz) {
    switch(gleaf) {
    case GLEAF_STRING_BMP: *strk = 1; *strz = 1; return 1;
    case GLEAF_STRING_UNIV: *strk = 2; *strz = 1; return 1;
    case GLEAF_STRING_Z: *strk = 0; *strz = 1; return 1;
    case GLEAF_OID: *strk = 3; *strz = 2; return 1;
    case GLEAF_ROID: *strk = 4; *strz = 3; return 1;
    case GLEAF_BIGINT: *strk = 0; *strz = 4; return 1;
    /* a REAL_t: its buffer is allocated even when empty (plus zero has no
     * content octets; the C encoders reject a NULL buf) */
    case GLEAF_BIGREAL: *strk = 0; *strz = 5; return 1;
    default: return 0;
    }
}

int
go_flat_leaf_gleaf(const char *cid, int gleaf, const char *module) {
    const char *p = go_leaf_flat_prim(gleaf);
    if(!p) return -1;
    int ix = go_flat_leaf(cid, p, module);
    int k, z;
    if(ix >= 0 && gleaf_str_flags(gleaf, &k, &z)) {
        flat_at(ix)->strk = k;
        flat_at(ix)->strz = z;
    }
    return ix;
}

/* Mark the CUR node (just minted) as the hidden leaf of a NULL type
 * assignment (see null_leaf). */
void
go_flat_mark_null_leaf(void) {
    flat_type *t = flat_at(g_flat.cur_ix);
    if(t) t->null_leaf = 1;
}

/* Mark the CUR node (just minted) as an inline element/alt type: see the
 * inline_elem field. tree_ctype is the C spelling of the tree type; go_type
 * the unnamed Go element type (NULL when the Go type is a named one). */
void
go_flat_mark_inline_elem(const char *tree_ctype, const char *go_type) {
    flat_type *t = flat_at(g_flat.cur_ix);
    if(!t) return;
    t->inline_elem = 1;
    free(t->tree_ctype);
    t->tree_ctype = tree_ctype ? fstrdup(tree_ctype) : NULL;
    free(t->go_type);
    t->go_type = go_type ? fstrdup(go_type) : NULL;
}

int
go_flat_seqof(const char *cid, const char *elem_cid_or_prim, int elem_is_prim,
              int is_set_of, const char *module) {
    flat_type *t = flat_new_type(FLT_SEQOF, cid, module);
    if(!t) return -1;
    t->is_set_of = is_set_of;
    t->elem = fstrdup(elem_cid_or_prim);
    t->elem_prim = elem_is_prim;
    if(t->nested_only) t->nested_only = 0;   /* named SEQ OF typedef */
    /* bind cur: the caller's go_flat_label_cur (td->name label) must
     * land on THIS node (go_names.c:3916/3927 call it immediately after). */
    g_flat.cur_ix = (int)(t - g_flat.types);
    return g_flat.cur_ix;
}

int
go_flat_alias_bare(const char *cid, const char *of_cid, const char *module) {
    if(getenv("ASN1CGO_FLATDBG"))
        fprintf(stderr, "asn1cgo: flatdbg: alias_bare cid=%s of=%s\n",
                cid ? cid : "?", of_cid ? of_cid : "?");
    /* mint under the ALIAS's own cid (the clone ACE id, e.g.
     * ProtocolIE_SingleContainer_P0) — NOT a dedup collision with the
     * resolved ItemIEs node — then carry the target cid in alias_of (the
     * resolution key for emit/layout). The name = <cid>_flat, bare (no run
     * prefix; flat_new_type_bare keeps it). */
    /* <P><CIdent>_flat — the standard mint (flat_new_type prefixes
     * once, dedups on the stripped cid). The name is ALWAYS prefixed;
     * a bare mint is drift. */
    const char *pfx = asn1c_prefix();
    size_t pl = pfx ? strlen(pfx) : 0;
    const char *cs = cid ? cid : "";
    if(pl && strncmp(cs, pfx, pl) == 0) cs += pl;
    char *base = malloc(pl + strlen(cs) + 1);
    if(!base) return -1;
    if(pl) memcpy(base, pfx, pl);
    strcpy(base + pl, cs);
    flat_type *t = flat_new_type(FLT_ALIAS, base, module);
    free(base);
    if(!t) return -1;
    t->alias_of = strdup(of_cid ? of_cid : "");
    t->nested_only = 0;
    return (int)(t - g_flat.types);
}

int
go_flat_seqof_container(const char *cid, const char *elem_cid,
                        const char *module) {
    if(getenv("ASN1CGO_FLATDBG"))
        fprintf(stderr, "asn1cgo: flatdbg: seqof_container cid=%s elem=%s\n",
                cid ? cid : "?", elem_cid ? elem_cid : "?");
    /* the Flat type name is <P><CIdent>_flat — same as every other
     * node; flat_new_type normalizes (strip the prefix cid may carry from
     * GO_MKID, put it back ONCE) and composes the _flat itself. ALWAYS
     * prefixed here too; a bare mint is drift. */
    {
        const char *pfx = asn1c_prefix();
        size_t pl = pfx ? strlen(pfx) : 0;
        const char *cs = cid ? cid : "";
        if(pl && strncmp(cs, pfx, pl) == 0) cs += pl;
        char *base = malloc(pl + strlen(cs) + 1);
        if(!base) return -1;
        if(pl) memcpy(base, pfx, pl);
        strcpy(base + pl, cs);
        flat_type *t = flat_new_type(FLT_SEQOF, base, module);
        free(base);
        if(!t) return -1;
        t->elem = strdup(elem_cid ? elem_cid : "");
        t->elem_prim = 0;
        return (int)(t - g_flat.types);
    }
}

int
go_flat_alias(const char *cid, const char *of_cid, const char *module) {
    flat_type *t = flat_new_type(FLT_ALIAS, cid, module);
    if(!t) return -1;
    t->alias_of = fstrdup(of_cid);
    return (int)(t - g_flat.types);
}


/* Members are added to g_flat.cur (the struct the walk most recently opened
 * for itself — go_flat_struct sets it; nested wrappers are populated via
 * their returned handle, then attached). */
void
go_flat_member_prim(const char *prim, const char *token, int stars) {
    g_flat_last_member_owner = g_flat.cur_ix;
    flat_add_member(flat_at(g_flat.cur_ix), FT_PRIM, prim, NULL, -1, token, stars);
}

void
go_flat_member_ref(const char *cid, const char *token, int stars) {
    g_flat_last_member_owner = g_flat.cur_ix;
    flat_add_member(flat_at(g_flat.cur_ix), FT_REF, NULL, cid, -1, token, stars);
}

/*
 * A label is written into string literals of C and Go. That of a type written
 * in an object is its whole text, with line breaks, quotes and backslashes.
 */
static char *
flabel(const char *s) {
    char *r = malloc(2 * strlen(s) + 1);
    char *p = r;
    if(!r) {
        g_flat_failed_set();
        return NULL;
    }
    for(; *s; s++) {
        if(*s == '\n' || *s == '\r' || *s == '\v' || *s == '\f') {
            *p++ = ' ';
            continue;
        }
        if(*s == '"' || *s == '\\') *p++ = '\\';
        *p++ = *s;
    }
    *p = '\0';
    return r;
}

/* label recording: set the CUR node's type display label (the td->name
 * string — expr->Identifier verbatim, prefix-free). Call right after the
 * mint that binds cur to the node. Re-binding cur record order matches the
 * walk's mint order; a node minted by dedup keeps its first label. */
void
go_flat_label_cur(const char *label) {
    flat_type *t = flat_at(g_flat.cur_ix);
    if(!t || !label) return;
    if(!t->label) t->label = flabel(label);
}

/* Set the LAST-ADDED member's display label on the node the members most
 * recently landed on: cur, or the last _on-target (g_flat_last_nest when the
 * _on hook's ix was < 0). Call immediately after the member mint it labels.
 * NULL label = leave unset (emission falls back to the token). */
void
go_flat_label_last_member(const char *label) {
    flat_type *t = flat_at(g_flat_last_member_owner);
    if(!t || !label || t->n_members <= 0) return;
    flat_member *m = &t->members[t->n_members - 1];
    if(!m->label) m->label = flabel(label);
}

void
go_flat_cur_null_tree_ptr(const char *token) {
    flat_type *t = flat_at(g_flat.cur_ix);
    char **np;
    if(!t || !token) return;
    np = realloc(t->null_ptrs, (size_t)(t->n_null_ptrs + 1) * sizeof(*np));
    if(!np) { g_flat.failed = 1; return; }
    t->null_ptrs = np;
    t->null_ptrs[t->n_null_ptrs++] = fstrdup(token);
}

int go_flat_ir_n_null_ptrs(flat_type *t) { return t ? t->n_null_ptrs : 0; }
const char *go_flat_ir_null_ptr(flat_type *t, int i) {
    return t && i >= 0 && i < t->n_null_ptrs ? t->null_ptrs[i] : NULL;
}

void
go_flat_last_member_c_alias(void) {
    flat_type *t = flat_at(g_flat_last_member_owner);
    if(!t || t->n_members <= 0) return;
    t->members[t->n_members - 1].c_alias = 1;
}

void
go_flat_last_member_tree_ptr(void) {
    flat_type *t = flat_at(g_flat_last_member_owner);
    if(!t || t->n_members <= 0) return;
    t->members[t->n_members - 1].tree_ptr = 1;
}

void
go_flat_last_member_tree_token(const char *tree_token) {
    flat_type *t = flat_at(g_flat_last_member_owner);
    if(!t || t->n_members <= 0 || !tree_token) return;
    t->members[t->n_members - 1].tree_token = fstrdup(tree_token);
}

void
go_flat_last_member_tree_member(const char *m) {
    flat_type *t = flat_at(g_flat_last_member_owner);
    if(!t || t->n_members <= 0 || !m) return;
    t->members[t->n_members - 1].tree_member = fstrdup(m);
}

void
go_flat_last_member_wide(void) {
    flat_type *t = flat_at(g_flat_last_member_owner);
    if(!t || t->n_members <= 0) return;
    t->members[t->n_members - 1].wide = 1;
}

void
go_flat_last_member_gleaf(int gleaf) {
    flat_type *t = flat_at(g_flat_last_member_owner);
    int k, z;
    if(!t || t->n_members <= 0 || !gleaf_str_flags(gleaf, &k, &z)) return;
    t->members[t->n_members - 1].strk = k;
    t->members[t->n_members - 1].strz = z;
}

void
go_flat_member_prim_on(int ix, const char *prim, const char *token, int stars) {
    if(ix < 0) ix = g_flat_last_nest;
    g_flat_last_member_owner = ix;
    flat_add_member(flat_at(ix), FT_PRIM, prim, NULL, -1, token, stars);
}

void
go_flat_member_ref_on(int ix, const char *cid, const char *token, int stars) {
    if(ix < 0) ix = g_flat_last_nest;
    g_flat_last_member_owner = ix;
    flat_add_member(flat_at(ix), FT_REF, NULL, cid, -1, token, stars);
}

void
go_flat_member_nested(int nested_ix, const char *token, int stars) {
    g_flat_last_member_owner = g_flat.cur_ix;
    flat_add_member(flat_at(g_flat.cur_ix), FT_NESTED, NULL, NULL,
                    nested_ix, token, stars);
}

void
go_flat_member_nested_on(int on_ix, int nested_ix, const char *token,
                         int stars) {
    if(on_ix < 0) on_ix = g_flat_last_nest;
    g_flat_last_member_owner = on_ix;
    flat_add_member(flat_at(on_ix), FT_NESTED, NULL, NULL,
                    nested_ix, token, stars);
}

/* A SEQ OF member nested-inline in the CURRENT struct ({items,count} by
 * value, or * behind a star): mint the nested seqof node on the fly. */
static void
flat_member_seqof_at(int tgt_ix, const char *elem_cid, int elem_is_prim,
                     int is_set_of, const char *token, int stars) {
    /* MINT the node FIRST (g_flat.types reallocs inside), and only then
     * resolve the target pointer — a pointer taken before the mint would
     * dangle after the realloc (the heap-corruption bug this comment
     * replaces: malloc_consolidate invalid chunk). */
    flat_type *n = flat_new_type(FLT_SEQOF, "", NULL);
    if(!n) return;
    n->elem = fstrdup(elem_cid);
    n->elem_prim = elem_is_prim;
    n->is_set_of = is_set_of;
    n->nested_only = 1;
    flat_add_member(flat_at(tgt_ix), FT_NESTED, NULL, NULL,
                    (int)(n - g_flat.types), token, stars);
    g_flat_last_member_owner = tgt_ix;
}

void
go_flat_member_seqof(const char *elem_cid, int elem_is_prim, int is_set_of,
                     const char *token, int stars) {
    flat_member_seqof_at(g_flat.cur_ix, elem_cid, elem_is_prim, is_set_of,
                         token, stars);
}

void
go_flat_member_seqof_on(int nest_ix, const char *elem_cid,
                        int elem_is_prim, int is_set_of, const char *token,
                        int stars) {
    /* the member ROW lands on the ENCLOSING struct (cur) pointing at the new
     * {items,count} node; nest_ix (a pre-minted FLT_STRUCT for the same
     * construct, whose members instead ride the seqof node) stays empty —
     * empty nested nodes emit nothing. */
    flat_member_seqof_at(g_flat.cur_ix, elem_cid, elem_is_prim, is_set_of,
                         token, stars);
    (void)nest_ix;
}

/* ---------------------------------------------------------------------------
 * IR accessors for the conv emitter (go_conv.c; the conv/entry emission reads the
 * SAME IR — one structural decision, both file families).
 * Called only after the walk completes (no mints interleave); indices and
 * short-lived pointers are safe under that contract.
 * ------------------------------------------------------------------------ */
int go_flat_ir_n_types(void) { return g_flat.n_types; }
flat_type *go_flat_ir_type(int ix) { return flat_at(ix); }
int go_flat_ir_index(const flat_type *t) {
    return (t && t >= g_flat.types && t < g_flat.types + g_flat.n_types)
               ? (int)(t - g_flat.types) : -1;
}
/* Calls cb(from, to, ud) with the indexes of two nodes for every member,
 * element or alias of one node that names another node: what a header of
 * the node's package has to include (go_home_analyze). */
void
go_flat_ir_ref_edges(void (*cb)(int from, int to, void *ud), void *ud) {
    for(int i = 0; i < g_flat.n_types; i++) {
        flat_type *t = &g_flat.types[i];
        flat_type *r;
        if(t->kind == FLT_SEQOF && !t->elem_prim && t->elem
           && (r = flat_ref_resolve(t->elem)) != NULL)
            cb(i, (int)(r - g_flat.types), ud);
        if(t->kind == FLT_ALIAS && t->alias_of
           && (r = flat_ref_resolve(t->alias_of)) != NULL)
            cb(i, (int)(r - g_flat.types), ud);
        for(int j = 0; j < t->n_members; j++) {
            flat_member *m = &t->members[j];
            if(m->kind == FT_REF && m->ref
               && (r = flat_ref_resolve(m->ref)) != NULL)
                cb(i, (int)(r - g_flat.types), ud);
        }
    }
}
int go_flat_ir_members(flat_type *t) { return t ? t->n_members : 0; }
flat_member *go_flat_ir_member(flat_type *t, int i) {
    return (t && i >= 0 && i < t->n_members) ? &t->members[i] : NULL;
}
/* flat_ref_resolve is defined below (the layout section); this forward decl
 * keeps the IR accessor usable above it. */
static flat_type *flat_ref_resolve(const char *ref);
flat_type *go_flat_ir_ref_resolve(const char *ref) {
    return flat_ref_resolve(ref);
}
int go_flat_ir_is_choice(flat_type *t) { return t ? t->is_choice : 0; }
int go_flat_ir_is_nested_only(flat_type *t) { return t ? t->nested_only : 0; }
int go_flat_ir_is_alias(flat_type *t) { return t && t->kind == FLT_ALIAS; }
int go_flat_ir_is_seqof(flat_type *t) { return t && t->kind == FLT_SEQOF; }
int go_flat_ir_is_struct(flat_type *t) { return t && t->kind == FLT_STRUCT; }
int go_flat_ir_is_leaf(flat_type *t) { return t && t->kind == FLT_LEAF; }
const char *go_flat_ir_name(flat_type *t) { return t ? t->name : NULL; }
const char *go_flat_ir_cid(flat_type *t) { return t ? t->cid : NULL; }
const char *go_flat_ir_module(flat_type *t) { return t ? t->module : NULL; }
const char *go_flat_ir_prim(flat_type *t) { return t ? t->prim : NULL; }
int go_flat_ir_member_is_prim(flat_member *m) {
    return m && m->kind == FT_PRIM;
}
int go_flat_ir_member_is_ref(flat_member *m) {
    return m && m->kind == FT_REF;
}
int go_flat_ir_member_is_nested(flat_member *m) {
    return m && m->kind == FT_NESTED;
}
const char *go_flat_ir_member_prim(flat_member *m) { return m ? m->prim : NULL; }
const char *go_flat_ir_member_ref(flat_member *m) { return m ? m->ref : NULL; }
const char *go_flat_ir_member_token(const flat_member *m) { return m ? m->token : NULL; }
/* display label (recorded Identifier); NULL = unrecorded. */
const char *go_flat_ir_member_label(flat_member *m) { return m ? m->label : NULL; }
const char *go_flat_ir_type_label(flat_type *t) { return t ? t->label : NULL; }
int go_flat_ir_member_stars(flat_member *m) { return m ? m->stars : 0; }
int go_flat_ir_member_tree_ptr(flat_member *m) { return m ? m->tree_ptr : 0; }
int go_flat_ir_member_c_alias(flat_member *m) { return m ? m->c_alias : 0; }
int go_flat_ir_member_wide(flat_member *m) { return m ? m->wide : 0; }
int go_flat_ir_member_strk(flat_member *m) { return m ? m->strk : 0; }
int go_flat_ir_strk(flat_type *t) { return t ? t->strk : 0; }
int go_flat_ir_member_strz(flat_member *m) { return m ? m->strz : 0; }
int go_flat_ir_strz(flat_type *t) { return t ? t->strz : 0; }
const char *go_flat_ir_member_tree_token(flat_member *m) {
    return m ? (m->tree_token ? m->tree_token : m->token) : NULL;
}
const char *go_flat_ir_member_tree_member(flat_member *m) {
    return m ? (m->tree_member ? m->tree_member : go_flat_ir_member_tree_token(m)) : NULL;
}
int go_flat_ir_member_nested_ix(flat_member *m) { return m ? m->nested_ix : -1; }
/* Glue scope: the computed layout VALUES behind the layout.go consts
 * (the glue's self-contained local copies of FOREIGN-type fns need the
 * foreign offsets, which layout.go declares only in the OWNING package —
 * unexported, so cross-package const references cannot compile). The glue
 * emits its own local const decl for a foreign offset, spelled by its own
 * rule (the <P><pkg>-collision-safe local alias; go_glue.c gconst_glue). */
int64_t go_flat_ir_member_offset(flat_member *m) { return m ? (int64_t)m->offset : -1; }
int64_t go_flat_ir_node_size(flat_type *t) { return t ? (int64_t)t->size : -1; }
const char *go_flat_ir_elem(flat_type *t) { return t ? t->elem : NULL; }
int go_flat_ir_elem_prim(flat_type *t) { return t ? t->elem_prim : 0; }
int go_flat_ir_is_set_of(flat_type *t) { return t ? t->is_set_of : 0; }
int go_flat_ir_inline_elem(flat_type *t) { return t ? t->inline_elem : 0; }
int go_flat_ir_null_leaf(flat_type *t) { return t ? t->null_leaf : 0; }
const char *go_flat_ir_tree_ctype(flat_type *t) { return t ? t->tree_ctype : NULL; }
const char *go_flat_ir_go_type(flat_type *t) { return t ? t->go_type : NULL; }
const char *go_flat_ir_alias_of(flat_type *t) { return t ? t->alias_of : NULL; }

/* Tree type name of a node: <P><cid>_t (the real prefixed asn1c typedef).
 * the Flat name derives from the same cid, so the tree name is the Flat
 * name with _flat -> _t. A node without a cid (anonymous nested wrapper)
 * has no converter of its own — NULL. (Prototype: declared in go_conv.h.) */
const char *
go_conv_tree_typename(flat_type *t) {
    static char *buf;            /* grows: no limit on the name */
    static size_t cap;
    if(!t || !t->name || !t->cid || !*t->cid) return NULL;
    size_t n = strlen(t->name);
    if(n < 5 || strcmp(t->name + n - 5, "_flat") != 0) return NULL;
    if(n - 5 + 2 >= cap) {
        char *nb = realloc(buf, n - 5 + 3);
        if(!nb) return NULL;
        buf = nb;
        cap = n - 5 + 3;
    }
    memcpy(buf, t->name, n - 5);
    buf[n - 5] = '_';
    buf[n - 5 + 1] = 't';
    buf[n - 5 + 2] = '\0';
    return buf;
}

/* ---------------------------------------------------------------------------
 * LP64 layout engine (the Flat layout rule) — no compiler involved.
 * ------------------------------------------------------------------------ */
static int
flat_prim_layout(const char *prim, uint64_t *size, uint64_t *align) {
    static const struct { const char *tok; uint64_t s, a; } tab[] = {
        {"int8_t", 1, 1},   {"uint8_t", 1, 1},
        {"int16_t", 2, 2},  {"uint16_t", 2, 2},
        {"int32_t", 4, 4},  {"uint32_t", 4, 4},  {"_bool32", 4, 4},
        {"_null32", 4, 4},
        {"int64_t", 8, 8},  {"uint64_t", 8, 8},
        {"size_t", 8, 8},
        {"double", 8, 8},   {"float", 4, 4},
        /* shared rt primitives (c/rt/types.h; their own members never change
         * — sizes restated here once): {ptr,len}=16/8, {ptr,len,i32}=24/8,
         * {i64,{ptr,len}}=24/8 */
        {"asn1cgo_bytes_flat", 16, 8},
        {"asn1cgo_bits_flat", 24, 8},
        {"asn1cgo_raw_flat", 24, 8},
        {"asn1cgo_cu_flat", 32, 8},
    };
    for(size_t i = 0; i < sizeof tab / sizeof tab[0]; i++)
        if(strcmp(tab[i].tok, prim) == 0) {
            *size = tab[i].s;
            *align = tab[i].a;
            return 1;
        }
    return 0;
}

static void flat_layout(flat_type *t);

/* Resolve a member's REF target cid to a node: an exact name, else the cid
 * set is prefixed (the per-spec prefix rule) — the walk records refs by the terminal's GO_MKID
 * (prefixed aggregate), while a node minted from an inline compound may have
 * stored its cid unprefixed; try the run prefix in both directions. */
static const char *cid_strip_static(const char *cid);
static const char *
cid_strip_static(const char *cid) {
    const char *pfx = asn1c_prefix();
    if(pfx && *pfx && cid && strncmp(cid, pfx, strlen(pfx)) == 0)
        return cid + strlen(pfx);
    return cid;
}
static flat_type *flat_ref_resolve_scan(const char *ref);

/* Memoized lookup: the scan is linear in the node count; the memo is keyed by
 * the input spelling and dropped whenever the node count changes (misses are
 * remembered too). */
static flat_type *
flat_ref_resolve(const char *ref) {
    if(!ref) return flat_ref_resolve_scan(ref);
    if(memo_n != g_flat.n_types) { gsmap_free(&memo); memo_n = g_flat.n_types; }
    int v;
    if(gsmap_get(&memo, ref, &v)) return v ? &g_flat.types[v - 1] : NULL;
    flat_type *r = flat_ref_resolve_scan(ref);
    gsmap_put_first(&memo, ref, r ? (int)(r - g_flat.types) + 1 : 0);
    return r;
}

static flat_type *
flat_ref_resolve_scan(const char *ref) {
    /* nodes are named <P><cid>_flat and store the PREFIX-STRIPPED cid
     * (flat_new_type strips once); refs arrive in both spellings — GO_MKID
     * output (prefix included, the member walk) and already-stripped cids
     * (go_conv_record_pdu stores via cid_dup). Normalize ONE strip, then
     * match; on a miss where a strip happened, the input may have been an
     * already-stripped cid whose own text starts with the run prefix
     * (Top-PDU -> stored cid "Top_PDU" under prefix "Top_") — the second
     * strip then ate a legitimate part of the cid. In that case the ORIGINAL
     * input spelling left intact IS the stored cid: match it directly
     * (never recursively — P_PDU strips back to PDU and loops forever). */
    const char *orig = ref;
    int was_stripped = (cid_strip_static(ref) != ref);
    ref = cid_strip_static(ref);
    /* the node of this very cid first: the type "A-flat" is not the Flat
     * name of the type "A" */
    for(int i = 0; i < g_flat.n_types; i++)
        if(g_flat.types[i].cid
           && strcmp(g_flat.types[i].cid, ref) == 0)
            return &g_flat.types[i];
    /* strip a _flat suffix if present (name-keyed call sites) */
    {
        size_t n = strlen(ref);
        if(n > 5 && strcmp(ref + n - 5, "_flat") == 0) {
            char *b = malloc(n - 5 + 1);
            if(b) {
                memcpy(b, ref, n - 5);
                b[n - 5] = 0;
                flat_type *r = NULL;
                for(int i = 0; i < g_flat.n_types && !r; i++)
                    if(g_flat.types[i].cid && strcmp(g_flat.types[i].cid, b) == 0)
                        r = &g_flat.types[i];
                free(b);
                if(r) return r;
            }
        }
    }
    if(was_stripped) {
        for(int i = 0; i < g_flat.n_types; i++)
            if(g_flat.types[i].cid
               && strcmp(g_flat.types[i].cid, orig) == 0)
                return &g_flat.types[i];
    }
    return NULL;
}

static void
flat_member_layout(flat_member *m, uint64_t *size, uint64_t *align) {
    switch(m->kind) {
    case FT_PRIM:
        if(m->stars) { *size = 8; *align = 8; return; }   /* pointer slot */
        if(!flat_prim_layout(m->prim, size, align)) {
            fprintf(stderr, "asn1cgo: flat: unknown primitive %s\n",
                    m->prim ? m->prim : "?");
            g_flat_failed_set();
            *size = 0; *align = 1;
        }
        return;
    case FT_REF:
        if(m->stars) { *size = 8; *align = 8; return; }
        {
            flat_type *r = flat_ref_resolve(m->ref);
            if(!r) {
                fprintf(stderr, "asn1cgo: flat: unresolved ref %s\n",
                        m->ref ? m->ref : "?");
                g_flat_failed_set();
                *size = 0; *align = 1;
                return;
            }
            flat_layout(r);
            *size = r->size;
            *align = r->align;
        }
        return;
    case FT_NESTED: {
        flat_type *n = flat_at(m->nested_ix);
        if(m->stars || !n) { *size = 8; *align = 8; return; }
        flat_layout(n);
        *size = n->size;
        *align = n->align;
        return;
    }
    }
}

/* Recursion termination: every by-value edge in a Flat IR forms a DAG
 * (the by-value-cycle gate runs upstream on the same walk); a cycle
 * would recurse forever, so an in-progress guard fails loud instead. */
static void
flat_layout(flat_type *t) {
    if(t->laid_out) return;
    if(t->kind == FLT_LEAF) {
        if(!flat_prim_layout(t->prim, &t->size, &t->align)) {
            fprintf(stderr, "asn1cgo: flat: bad leaf primitive %s\n",
                    t->prim ? t->prim : "?");
            g_flat_failed_set();
            t->size = 0; t->align = 1;
        }
        t->laid_out = 1;
        return;
    }
    if(t->kind == FLT_SEQOF) {
        t->size = 16; t->align = 8; t->laid_out = 1;
        return;
    }
    if(t->kind == FLT_ALIAS) {
        flat_type *r = flat_ref_resolve(t->alias_of);
        if(!r) {
            fprintf(stderr, "asn1cgo: flat: alias %s of unresolved %s\n",
                    t->name, t->alias_of);
            g_flat_failed_set();
            t->size = 0; t->align = 1;
        } else {
            flat_layout(r);
            t->size = r->size;
            t->align = r->align;
        }
        t->laid_out = 1;
        return;
    }
    if(t->in_progress) {
        fprintf(stderr, "asn1cgo: flat: by-value cycle at %s\n", t->name);
        g_flat_failed_set();
        /* the caller divides by the alignment: never 0 */
        if(t->align == 0) t->align = 1;
        return;
    }
    t->in_progress = 1;
    uint64_t off = 0, maxa = 1;
    for(int i = 0; i < t->n_members; i++) {
        flat_member *m = &t->members[i];
        uint64_t ms = 0, ma = 1;
        flat_member_layout(m, &ms, &ma);
        off = (off + ma - 1) / ma * ma;
        m->offset = off;
        off += ms;
        if(ma > maxa) maxa = ma;
    }
    t->size = (off + maxa - 1) / maxa * maxa;
    t->align = maxa;
    t->in_progress = 0;
    t->laid_out = 1;
}

void
go_flat_layout_all(void) {
    for(int i = 0; i < g_flat.n_types; i++)
        flat_layout(&g_flat.types[i]);
}

/* ---------------------------------------------------------------------------
 * Emission.
 * ------------------------------------------------------------------------ */


static int
flat_mkdir_p(const char *path) {
    char buf[4096];
    size_t n = strlen(path);
    if(n == 0 || n >= sizeof buf) {
        fprintf(stderr, "asn1cgo: flat: bad directory path (empty or too long): '%s'\n", path);
        return -1;
    }
    memcpy(buf, path, n + 1);
    for(size_t i = 1; i < n; i++) {
        if(buf[i] == '/') {
            buf[i] = '\0';
            if(mkdir(buf, 0777) < 0 && errno != EEXIST) {
                fprintf(stderr, "asn1cgo: flat: cannot create directory: %s: %s\n",
                        buf, strerror(errno));
                return -1;
            }
            buf[i] = '/';
        }
    }
    if(mkdir(buf, 0777) < 0 && errno != EEXIST) {
                fprintf(stderr, "asn1cgo: flat: cannot create directory: %s: %s\n",
                        buf, strerror(errno));
                return -1;
            }
    return 0;
}

static char *
fpath(const char *dir, const char *leaf) {
    size_t a = strlen(dir), b = strlen(leaf);
    char *p = malloc(a + 1 + b + 1);
    if(!p) { g_flat_failed_set(); return strdup(""); }
    memcpy(p, dir, a); p[a] = '/'; memcpy(p + a + 1, leaf, b); p[a + 1 + b] = 0;
    return p;
}

/* Write one whole file (returns 0/-1). */
static int
fwrite_all(const char *path, const char *text) {
    FILE *f = fopen(path, "w");
    if(!f) {
        fprintf(stderr, "asn1cgo: flat: cannot write '%s': %s\n",
                path, strerror(errno));
        return -1;
    }
    size_t n = strlen(text);
    int ok = fwrite(text, 1, n, f) == n;
    if(fclose(f) != 0) ok = 0;
    if(!ok) {
        fprintf(stderr, "asn1cgo: flat: write failed under '%s'\n", path);
        return -1;
    }
    return 0;
}

/* Copy one rt file from <fork>/libasn1compiler_go/rt/ into c/rt/. The rt
 * files live beside this source in the build tree; resolved relative to the
 * compiled-in go-flat source dir is not possible portably, so the rt text
 * is EMBEDDED in the generator (self-contained output; a generated tree
 * never depends on the fork's build state). See rt blob table below. */
struct rt_blob { const char *name, *text; };

/* The package's header file name: <P><pkg>_flat.h. */
static char *
pkg_flat_h(const char *prefix, const char *pkg) {
    char *r = malloc(strlen(prefix) + strlen(pkg) + 10 + 1);
    if(!r) { g_flat_failed_set(); return strdup(""); }
    sprintf(r, "%s%s_flat.h", prefix, pkg);
    return r;
}

/* ---- dependency order -----------------------------------------------------
 * A package header emits its OWN nodes in dependency order: a node may be
 * defined only after every node it references BY VALUE (a star never needs
 * the definition — an incomplete forward decl suffices). SCC-free by the
 * by-value-cycle gate (every cycle rides a pointer), so a post-order DFS over by-value
 * edges lands every node after its by-value deps; a recursive by-value edge
 * cannot occur (that is the by-value-cycle gate), so the DFS terminates.
 * Forwarddeclarations: every multi-member-capable node referenced by a
 * POINTER before its definition gets `typedef struct X_flat X_flat;` up top
 * (including self-reference: a pointer member to the enclosing type).
 */

/* Pre-pass over a package's nodes: collect foreign-package refs (module
 * differs) as include lines. */
typedef struct { char *pkg, *sample; } flat_inc;

/* ---- node emission ------------------------------------------------------- */

/* Render ONE node's member lines (igits: members with type tokens) into s. */
static void
render_struct_body(flat_type *t, char **s, int indent) {
    /* the {items,count} shape (a SEQ OF node, or a minted nested seqof) */
    if(t->kind == FLT_SEQOF) {
        for(int i = 0; i < indent; i++) *s = fa(*s, " ");
        if(t->elem_prim) {
            *s = fa(*s, t->elem);
        } else {
            flat_type *r = flat_ref_resolve(t->elem);
            *s = fa(*s, r ? r->name : t->elem);
        }
        *s = fa(*s, " *items;\n");
        for(int i = 0; i < indent; i++) *s = fa(*s, " ");
        *s = fa(*s, "size_t count;\n");
        return;
    }
    for(int i = 0; i < t->n_members; i++) {
        flat_member *m = &t->members[i];
        for(int k = 0; k < indent; k++) *s = fa(*s, " ");
        flat_type *nest = m->kind == FT_NESTED ? flat_at(m->nested_ix) : NULL;
        if(m->kind == FT_NESTED) {
            /* an anonymous nested struct, exactly as the .h nests it
             * (the Flat naming rule): `struct {` ... `} token;` (a leading `*` for a
             * pointer slot member). */
            if(m->stars) *s = fa(*s, "struct {   /* ptr-to-nested */\n");
            else *s = fa(*s, "struct {\n");
            render_struct_body(nest, s, indent + 4);
            for(int k = 0; k < indent; k++) *s = fa(*s, " ");
            *s = fa(*s, "} ");
            if(m->stars) *s = fa(*s, "*");
            *s = fa(*s, m->token);
            *s = fa(*s, ";\n");
            continue;
        }
        if(m->kind == FT_PRIM) *s = fa(*s, (strcmp(m->prim, "_bool32") == 0 || strcmp(m->prim, "_null32") == 0) ? "int32_t" : m->prim);
        else {   /* FT_REF */
            flat_type *r = flat_ref_resolve(m->ref);
            *s = fa(*s, r ? r->name : m->ref);
        }
        if(m->stars) *s = fa(*s, " *"); else *s = fa(*s, " ");
        *s = fa(*s, m->token);
        *s = fa(*s, ";\n");
    }
}

/* The full package-scoped typedef of one node (NULL when nested-only). */
static char *
render_node(flat_type *t) {
    if(t->nested_only) return NULL;
    char *s = strdup("");
    switch(t->kind) {
    case FLT_LEAF:
        s = fa(s, "typedef ");
        /* _bool32 is a Go-side marker (bool <-> 0/1); the C layout is int32_t */
        s = fa(s, strcmp(t->prim, "_bool32") == 0 ? "int32_t" : t->prim);
        s = fa(s, " ");
        s = fa(s, t->name);
        s = fa(s, ";\n");
        break;
    case FLT_SEQOF:
        /* tagged, so that a pointer to it can use a forward typedef (a list
         * that is part of a cycle of types) */
        s = fa(s, "typedef struct ");
        s = fa(s, t->tag ? t->tag : t->name);
        s = fa(s, " {\n");
        render_struct_body(t, &s, 4);
        s = fa(s, "} ");
        s = fa(s, t->name);
        s = fa(s, ";\n");
        break;
    case FLT_ALIAS: {
        flat_type *r = flat_ref_resolve(t->alias_of);
        s = fa(s, "typedef ");
        s = fa(s, r ? r->name : t->alias_of);
        s = fa(s, " ");
        s = fa(s, t->name);
        s = fa(s, ";\n");
        break;
    }
    case FLT_STRUCT:
        s = fa(s, "typedef struct ");
        s = fa(s, t->tag ? t->tag : t->name);
        s = fa(s, " {\n");
        render_struct_body(t, &s, 4);
        s = fa(s, "} ");
        s = fa(s, t->name);
        s = fa(s, ";\n");
        break;
    }
    return s;
}

/* Forward-declaration line for one node (before its full definition). */
static char *
render_fwd(flat_type *t) {
    char *s = strdup("typedef struct ");
    s = fa(s, t->tag ? t->tag : t->name);
    s = fa(s, " ");
    s = fa(s, t->name);
    s = fa(s, ";\n");
    return s;
}

/* Does t reference d at member level (ANY ref: a starred pointer ref needs
 * the typedef NAME declared before use, just like a by-value ref — only the
 * STRUCT-kind targets can bridge via a `typedef struct X X;` fwd instead)?
 * Depth-limited (cycles are excluded by the upstream by-value-cycle gate: every cycle
 * rides a pointer edge, which still counts as an edge here — the ORDERER
 * just ignores edges that close a cycle among already-ordered nodes). */
/* The answer is precomputed: every edge (member REF, nested node, SEQUENCE OF
 * element, alias target) is resolved to a node index once; for a queried node
 * t the set of nodes reachable over member edges (nested and REF, starred or
 * not; a visited set, no depth limit) is walked once and the union of their
 * "hit" targets is kept as a bitset row, built on first use. */
typedef struct {
    int n;
    int **reach;        /* per node: -1-terminated member-edge targets      */
    int **hit;          /* per node: -1-terminated direct-hit targets       */
    unsigned char **row;/* per node: bitset of hit targets over reach(t)    */
    unsigned char *seen;
    int *stack;
} vr_cache_t;
static vr_cache_t g_vr;

static void
vr_free(void) {
    for(int i = 0; i < g_vr.n; i++) {
        if(g_vr.reach) free(g_vr.reach[i]);
        if(g_vr.hit) free(g_vr.hit[i]);
        if(g_vr.row) free(g_vr.row[i]);
    }
    free(g_vr.reach); free(g_vr.hit); free(g_vr.row);
    free(g_vr.seen); free(g_vr.stack);
    memset(&g_vr, 0, sizeof g_vr);
}

static int
vr_ix(flat_type *p) { return p ? (int)(p - g_flat.types) : -1; }

static int
vr_build(void) {
    int n = g_flat.n_types;
    vr_free();
    g_vr.n = n;
    g_vr.reach = calloc((size_t)n + 1, sizeof(int *));
    g_vr.hit = calloc((size_t)n + 1, sizeof(int *));
    g_vr.row = calloc((size_t)n + 1, sizeof(unsigned char *));
    g_vr.seen = calloc((size_t)n + 1, 1);
    g_vr.stack = calloc((size_t)n + 1, sizeof(int));
    if(!g_vr.reach || !g_vr.hit || !g_vr.row || !g_vr.seen || !g_vr.stack) {
        vr_free(); g_flat_failed_set(); return -1;
    }
    for(int u = 0; u < n; u++) {
        flat_type *t = &g_flat.types[u];
        int *re = malloc(((size_t)t->n_members + 1) * sizeof(int));
        int *hi = malloc(((size_t)t->n_members * 2 + 3) * sizeof(int));
        if(!re || !hi) { free(re); free(hi); vr_free(); g_flat_failed_set(); return -1; }
        int nr = 0, nh = 0;
        for(int i = 0; i < t->n_members; i++) {
            flat_member *m = &t->members[i];
            if(m->kind == FT_NESTED) {
                flat_type *c = flat_at(m->nested_ix);
                if(!c) continue;
                re[nr++] = vr_ix(c);
                if(!m->stars) hi[nh++] = vr_ix(c);
                if(c->kind == FLT_SEQOF && !c->elem_prim) {
                    int e = vr_ix(flat_ref_resolve(c->elem));
                    if(e >= 0) hi[nh++] = e;
                }
            } else if(m->kind == FT_REF) {
                int r = vr_ix(flat_ref_resolve(m->ref));
                if(r >= 0) { re[nr++] = r; hi[nh++] = r; }
            }
        }
        if(t->kind == FLT_SEQOF && !t->elem_prim) {
            int e = vr_ix(flat_ref_resolve(t->elem));
            if(e >= 0) hi[nh++] = e;
        }
        if(t->kind == FLT_ALIAS) {
            int e = vr_ix(flat_ref_resolve(t->alias_of));
            if(e >= 0) hi[nh++] = e;
        }
        re[nr] = -1; hi[nh] = -1;
        g_vr.reach[u] = re; g_vr.hit[u] = hi;
    }
    return 0;
}

static int
value_ref_to(flat_type *t, flat_type *d, int depth) {
    (void)depth;
    int ti = vr_ix(t), di = vr_ix(d);
    if(ti < 0 || di < 0 || ti >= g_vr.n || di >= g_vr.n) return 0;
    if(!g_vr.row[ti]) {
        unsigned char *row = calloc(((size_t)g_vr.n + 7) / 8 + 1, 1);
        if(!row) { g_flat_failed_set(); return 0; }
        int sp = 0, nseen = 0;
        g_vr.stack[sp++] = ti;
        g_vr.seen[ti] = 1;
        int *visited = malloc(((size_t)g_vr.n + 1) * sizeof(int));
        if(!visited) { free(row); g_flat_failed_set(); return 0; }
        visited[nseen++] = ti;
        while(sp > 0) {
            int u = g_vr.stack[--sp];
            for(int *h = g_vr.hit[u]; *h >= 0; h++)
                row[*h >> 3] |= (unsigned char)(1u << (*h & 7));
            for(int *r = g_vr.reach[u]; *r >= 0; r++)
                if(!g_vr.seen[*r]) {
                    g_vr.seen[*r] = 1;
                    visited[nseen++] = *r;
                    g_vr.stack[sp++] = *r;
                }
        }
        for(int i = 0; i < nseen; i++) g_vr.seen[visited[i]] = 0;
        free(visited);
        g_vr.row[ti] = row;
    }
    return (g_vr.row[ti][di >> 3] >> (di & 7)) & 1;
}

/* ---------------------------------------------------------------------------
 * Per-package emission: <P><pkg>_flat.h + <P><pkg>_layout_check.c under
 * <go_outdir>/c/, and layout.go under <go_outdir>/<pkg>/.
 * ------------------------------------------------------------------------ */

/* rstrip an owned string in place. */
static char *
rtrim(char *s) {
    size_t n = strlen(s);
    while(n && (s[n-1] == '\n' || s[n-1] == ' ')) s[--n] = '\0';
    return s;
}

/* The inner-offset asserts of the by-value nested wrapper member `m` of node
 * `t`, recursing through wrappers nested inside wrappers. `lhs` = the C
 * offset expression of the wrapper from the top of t ("offsetof(T, a)", then
 * "offsetof(T, a) + offsetof(typeof(((T *)0)->a), c)"); `acc` = its member
 * access path ("a", "a.c"); `label` = the assert message prefix; `abs` = the
 * wrapper's offset from the top of t. */
static void
render_nested_asserts(flat_type *t, flat_member *m, const char *lhs,
                      const char *acc, const char *label, uint64_t abs,
                      char **s) {
    flat_type *n = flat_at(m->nested_ix);
    if(!n) return;
    for(int j = 0; j < n->n_members; j++) {
        flat_member *im = &n->members[j];
        char *sub = fstrdup(lhs);
        sub = fa(sub, " + offsetof(typeof(((");
        sub = fa(sub, t->name);
        sub = fa(sub, " *)0)->");
        sub = fa(sub, acc);
        sub = fa(sub, "), ");
        sub = fa(sub, im->token);
        sub = fa(sub, ")");
        char num[32];
        *s = fa(*s, "_Static_assert(");
        *s = fa(*s, sub);
        snprintf(num, sizeof num, " == %" PRIu64 ", \"", abs + im->offset);
        *s = fa(*s, num);
        *s = fa(*s, label);
        *s = fa(*s, ".");
        *s = fa(*s, im->token);
        snprintf(num, sizeof num, "@%" PRIu64 "", im->offset);
        *s = fa(*s, num);
        *s = fa(*s, "\");\n");
        if(im->kind == FT_NESTED && !im->stars) {
            char *nacc = fstrdup(acc);
            nacc = fa(nacc, ".");
            nacc = fa(nacc, im->token);
            char *nlabel = fstrdup(label);
            nlabel = fa(nlabel, ".");
            nlabel = fa(nlabel, im->token);
            render_nested_asserts(t, im, sub, nacc, nlabel,
                                  abs + im->offset, s);
            free(nacc); free(nlabel);
        }
        free(sub);
    }
}

static char *go_off_const2(const char *node_name, const char *tok1,
                           const char *tok2);
static char *camel_tok_in(const char *node_name, const char *token);

/* layout.go consts + cgo probes of the inner members of the by-value nested
 * wrapper member `m` of node `t`, recursing through wrappers nested inside
 * wrappers. `chain` = the const-name token chain ("a", "a_c": the camel-casing
 * of go_off_const2 drops the separators); `lhs`/`acc` = the C offset
 * expression and member-access path of the wrapper under t (as in
 * render_nested_asserts); `label` = the probe message path; `abs` = the
 * wrapper's offset from the top of t. */
static void
layout_nested_consts(flat_type *t, flat_member *m, const char *chain,
                     const char *lhs, const char *acc, const char *label,
                     uint64_t abs, char **lconsts, char **probe_c,
                     char **probe_go, size_t *probe_n) {
    flat_type *n = flat_at(m->nested_ix);
    if(!n) return;
    for(int j = 0; j < n->n_members; j++) {
        flat_member *im = &n->members[j];
        char ob[32];
        snprintf(ob, sizeof ob, "%" PRIu64 "", abs + im->offset);
        char *itc = camel_tok_in(n->name, im->token);
        char *oc = go_off_const2(t->name, chain, itc);
        *lconsts = fa(*lconsts, "const ");
        *lconsts = fa(*lconsts, oc);
        *lconsts = fa(*lconsts, " = ");
        *lconsts = fa(*lconsts, ob);
        *lconsts = fa(*lconsts, "\n");
        /* probe: the composite accessor uses the typeof-sum form (an
         * anonymous inline struct member has no named inner typedef to
         * offsetof directly). */
        char *sub = fstrdup(lhs);
        sub = fa(sub, " + offsetof(typeof(((");
        sub = fa(sub, t->name);
        sub = fa(sub, " *)0)->");
        sub = fa(sub, acc);
        sub = fa(sub, "), ");
        sub = fa(sub, im->token);
        sub = fa(sub, ")");
        char acs[64];
        snprintf(acs, sizeof acs, "probe_%zu", (*probe_n)++);
        *probe_c = fap(*probe_c,
            "static inline size_t %s(void) "
            "{ return (size_t)(%s); }\n", acs, sub);
        *probe_go = fap(*probe_go,
            "\tmust(\"off %s.%s.%s\", uintptr(%s), uintptr(C.%s()))\n",
            t->name, label, im->token, oc, acs);
        if(im->kind == FT_NESTED && !im->stars) {
            char *nchain = fstrdup(chain);
            nchain = fa(nchain, itc);
            char *nacc = fstrdup(acc);
            nacc = fa(nacc, ".");
            nacc = fa(nacc, im->token);
            char *nlabel = fstrdup(label);
            nlabel = fa(nlabel, ".");
            nlabel = fa(nlabel, im->token);
            layout_nested_consts(t, im, nchain, sub, nacc, nlabel,
                                 abs + im->offset, lconsts, probe_c,
                                 probe_go, probe_n);
            free(nchain); free(nacc); free(nlabel);
        }
        free(sub);
        free(oc);
        free(itc);
    }
}

/* The asserts of one node (the sizeof + one offsetof per member, in member
 * order) appended to layout_check.c text. Nested members use the
 * typeof-sum forms: offsetof(T, tok) + offsetof(typeof(((T*)0)->tok), m). */
static void
render_node_asserts(flat_type *t, char **s) {
    if(t->nested_only) return;
    /* the sizeof assert (leaf/seqof/alias included) */
    *s = fa(*s, "_Static_assert(sizeof(");
    *s = fa(*s, t->name);
    *s = fa(*s, ") == ");
    {
        char buf[32];
        snprintf(buf, sizeof buf, "%" PRIu64 "", t->size);
        *s = fa(*s, buf);
    }
    *s = fa(*s, ", \"");
    *s = fa(*s, t->name);
    *s = fa(*s, "\");\n");
    for(int i = 0; i < t->n_members; i++) {
        flat_member *m = &t->members[i];
        char off[32], moff[32], msize[32];
        snprintf(off, sizeof off, "%" PRIu64 "", m->offset);
        *s = fa(*s, "_Static_assert(offsetof(");
        *s = fa(*s, t->name);
        *s = fa(*s, ", ");
        *s = fa(*s, m->token);
        *s = fa(*s, ") == ");
        *s = fa(*s, off);
        *s = fa(*s, ", \"");
        *s = fa(*s, m->token);
        *s = fa(*s, "@");
        *s = fa(*s, off);
        *s = fa(*s, "\");\n");
        (void)msize; (void)moff;
        /* a nested-by-value wrapper: also assert its inner offsets via the
         * typeof-sum form (offsetof(T, tok) + offsetof(typeof(...), m)), at every
         * nesting depth */
        if(m->kind == FT_NESTED && m->stars && flat_at(m->nested_ix)
           && flat_at(m->nested_ix)->is_choice) {
            /* pointer slot: the wrapper's inner offsets are relative to it
             * (accessed as slot[0]) */
            char *pacc = fstrdup(m->token);
            pacc = fa(pacc, "[0]");
            render_nested_asserts(t, m, "0", pacc, m->token, 0, s);
            {
                char nb[32];
                *s = fa(*s, "_Static_assert(sizeof(typeof(((");
                *s = fa(*s, t->name);
                *s = fa(*s, " *)0)->");
                *s = fa(*s, pacc);
                *s = fa(*s, ")) == ");
                snprintf(nb, sizeof nb, "%" PRIu64 "",
                         flat_at(m->nested_ix)->size);
                *s = fa(*s, nb);
                *s = fa(*s, ", \"");
                *s = fa(*s, m->token);
                *s = fa(*s, " size\");\n");
            }
            free(pacc);
        }
        if(m->kind == FT_NESTED && !m->stars) {
            {
                char *off = fstrdup("offsetof(");
                off = fa(off, t->name);
                off = fa(off, ", ");
                off = fa(off, m->token);
                off = fa(off, ")");
                render_nested_asserts(t, m, off, m->token, m->token,
                                      m->offset, s);
                free(off);
            }
            /* the nested wrapper's own sizeof via typeof */
            flat_type *n = flat_at(m->nested_ix);
            *s = fa(*s, "_Static_assert(sizeof(typeof(((");
            *s = fa(*s, t->name);
            *s = fa(*s, " *)0)->");
            *s = fa(*s, m->token);
            *s = fa(*s, ")) == ");
            {
                char nb[32];
                snprintf(nb, sizeof nb, "%" PRIu64 "", n->size);
                *s = fa(*s, nb);
            }
            *s = fa(*s, ", \"");
            *s = fa(*s, m->token);
            *s = fa(*s, " size");
            *s = fa(*s, "\");\n");
        }
    }
}


/* One module's emission unit: its package name, its nodes, ordered. */
typedef struct {
    const char *module;
    char *pkg;
    int *order;         /* node indices, dependency order                    */
    int n_order;
    flat_inc *incs;         /* foreign packages to include                     */
    int n_incs;
    int cap_incs;           /* allocated slots of incs                         */
} pkg_unit;

/* fwd_note: add `typedef struct X_flat X_flat;` for target r (same package,
 * FLT_STRUCT or FLT_SEQOF, defined later-or-self than the user at order
 * position oi). */
static void
fwd_note(flat_type *r, const char *user_module, pkg_unit *pu, int oi,
         char **fwd) {
    if(!r || r->nested_only
       || (r->kind != FLT_STRUCT && r->kind != FLT_SEQOF)) return;
    if(!r->module || !user_module) return;
    if(strcmp(r->module, user_module) != 0) return;
    int rpos = -1;
    for(int q = 0; q < pu->n_order; q++)
        if(pu->order[q] == (int)(r - g_flat.types)) { rpos = q; break; }
    if(rpos < 0) return;                 /* not a package node of this pkg */
    if(rpos <= oi && &g_flat.types[pu->order[oi]] != r) return;  /* earlier */
    char *line = render_fwd(r);
    if(!strstr(*fwd, line)) *fwd = fa(*fwd, line);
    free(line);
}

/* A walk over the member refs of one node and of every nested node below it
 * (any depth: an inline CHOICE inside an inline SEQUENCE inside a type is a
 * nested node of a nested node). Either collects the foreign packages to
 * include (n_inc set) or notes the forward declarations (fwd set): a starred
 * ref, or the element of a nested seqof, holds a pointer. */
struct fwd_visit {
    pkg_unit *pu;
    flat_type *t;      /* the package node being rendered                 */
    int oi;            /* its position in the package order               */
    char **fwd;        /* forward declarations mode                       */
    int *n_inc;        /* includes mode                                   */
};

static void
fwd_visit_one(struct fwd_visit *v, flat_type *r, int ptr) {
    if(!r) return;
    if(v->fwd) {
        if(ptr) fwd_note(r, v->t->module, v->pu, v->oi, v->fwd);
        return;
    }
    if(!r->module || !v->t->module) return;
    if(strcmp(r->module, v->t->module) == 0) return;
    char *pkg = flat_module_pkg(r->module);
    int seen = 0;
    for(int q = 0; q < *v->n_inc; q++)
        if(strcmp(v->pu->incs[q].pkg, pkg) == 0) { seen = 1; break; }
    if(!seen && *v->n_inc + 1 > v->pu->cap_incs) {
        int nc = v->pu->cap_incs ? v->pu->cap_incs * 2 : 32;
        flat_inc *ni = realloc(v->pu->incs, (size_t)nc * sizeof(*ni));
        if(!ni) { g_flat_failed_set(); free(pkg); return; }
        v->pu->incs = ni;
        v->pu->cap_incs = nc;
    }
    if(!seen) {
        v->pu->incs[*v->n_inc].pkg = pkg;
        v->pu->incs[*v->n_inc].sample = r->name;
        (*v->n_inc)++;
    } else free(pkg);
}

static void
flat_visit_refs(flat_type *t, struct fwd_visit *v, int depth) {
    if(depth > 64) return;   /* nested nodes form a tree; a backstop only */
    if(t->kind == FLT_SEQOF && !t->elem_prim)
        fwd_visit_one(v, flat_ref_resolve(t->elem), 1);
    for(int i = 0; i < t->n_members; i++) {
        flat_member *m = &t->members[i];
        if(m->kind == FT_REF) {
            fwd_visit_one(v, flat_ref_resolve(m->ref), m->stars);
        } else if(m->kind == FT_NESTED) {
            flat_type *n = flat_at(m->nested_ix);
            if(n) flat_visit_refs(n, v, depth + 1);
        }
    }
}

/* Does node t need the full definition of node d before its own (the
 * fallback rule of order_pkg_nodes)? The members of t and of the nested
 * nodes that ride inside it are walked: a by-value reference or package-scoped
 * nested node needs d, and so does an alias target; a pointer (a starred
 * reference, the items of a SEQUENCE OF or SET OF) to a package-scoped STRUCT
 * or SEQOF node needs only its name, which a forward declaration gives
 * (fwd_note), so it is no dependency: a type may refer to itself through a
 * list (in C the list holds a pointer, in Go a slice). */
static int
fwd_coverable(flat_type *r) {
    return r && !r->nested_only && (r->kind == FLT_STRUCT || r->kind == FLT_SEQOF);
}

static int
hard_ref_to(flat_type *t, flat_type *d, int depth) {
    if(!t || depth > 64) return 0;
    if(t->kind == FLT_SEQOF && !t->elem_prim) {
        flat_type *e = flat_ref_resolve(t->elem);
        if(e == d && !fwd_coverable(e)) return 1;
    }
    if(t->kind == FLT_ALIAS && flat_ref_resolve(t->alias_of) == d) return 1;
    for(int i = 0; i < t->n_members; i++) {
        flat_member *m = &t->members[i];
        if(m->kind == FT_REF) {
            flat_type *r = flat_ref_resolve(m->ref);
            if(r == d && (!m->stars || !fwd_coverable(r))) return 1;
        } else if(m->kind == FT_NESTED) {
            flat_type *c = flat_at(m->nested_ix);
            if(!c) continue;
            if(c->nested_only) {
                if(hard_ref_to(c, d, depth + 1)) return 1;
            } else if(c == d && (!m->stars || !fwd_coverable(c))) {
                return 1;
            }
        }
    }
    return 0;
}

/* Dependency order of one package's package-scoped nodes: a node is emitted
 * after every SAME-package node it references by value (a starred ref never
 * delays). O(n^2) sweep (n = per-package node count, hundreds max): repeat
 * passes; each pass appends every node whose by-value same-package deps are
 * all already placed; a full pass with no placement = an unorderable cycle
 * (fail loud — the by-value-cycle gate upstream should have caught it). */
static int
order_pkg_nodes(int *ix, int n, int **order_out, int *n_order_out) {
    int *order = calloc((size_t)n ? (size_t)n : 1, sizeof(int));
    int n_order = 0;
    char *done = calloc((size_t)n ? (size_t)n : 1, 1);
    if(!order || !done) { free(order); free(done); g_flat_failed_set(); return -1; }
    if(!g_vr.reach && vr_build() < 0) { free(order); free(done); return -1; }
    /* fallback: set when a pass places nothing. The first rule takes a
     * reference through a list for a dependency and sees a recursion only
     * when the two nodes reach each other over member edges; a recursion
     * through a list inside instances (R holds Pair{Wrap{R}}, whose list holds
     * Wrap{R}, whose member holds Pair{R}, whose list holds R) is no such
     * pair. The remaining nodes are then placed by hard_ref_to alone: a
     * pass that places nothing even so is a cycle of values. */
    int fallback = 0;
    for(int pass = 0; pass <= 2 * n + 1; pass++) {
        int placed = 0;
        for(int i = 0; i < n; i++) {
            if(done[i]) continue;
            flat_type *t = &g_flat.types[ix[i]];
            int ready = 1;
            for(int j = 0; j < n && ready; j++) {
                if(done[j] || i == j) continue;
                flat_type *d = &g_flat.types[ix[j]];
                int same = d->module && t->module
                           && strcmp(d->module, t->module) == 0;
                if(!same) continue;
                if(fallback) {
                    if(hard_ref_to(t, d, 0)) ready = 0;
                    continue;
                }
                if(!value_ref_to(t, d, 0)) continue;
                /* unsatisfied dep; it is a BREAKABLE back edge iff d also
                 * (transitively) references t — the fwd decl covers t's use
                 * inside d, and d's use inside t is the pointer the cycle
                 * rides a recursion pointer. Otherwise a true forward dep: not ready. */
                if(!value_ref_to(d, t, 0)) ready = 0;
                /* t holds d by value and d holds t only through a pointer
                 * (a type in the open type of its own set holds the type
                 * that has the open type by a pointer): d must come first,
                 * the forward declaration covers d's pointer to t */
                else if(hard_ref_to(t, d, 0) && !hard_ref_to(d, t, 0))
                    ready = 0;
            }
            if(ready) {
                order[n_order++] = ix[i];
                done[i] = 1;
                placed = 1;
            }
        }
        if(n_order == n) break;
        if(!placed && !fallback) {
            fallback = 1;
            continue;
        }
        if(!placed) {
            fprintf(stderr, "asn1cgo: flat: by-value cycle among package "
                            "nodes (unorderable; by-value cycle upstream?)\n");
            free(order); free(done);
            g_flat_failed_set();
            return -1;
        }
    }
    free(done);
    *order_out = order;
    *n_order_out = n_order;
    return 0;
}

/* uniqueness helper: node index appears once per module in pkgs. */
static int
pkg_of(const char *module, pkg_unit *pkgs, int n_pkgs) {
    for(int i = 0; i < n_pkgs; i++)
        if(pkgs[i].module == module
           || (module && pkgs[i].module
               && strcmp(pkgs[i].module, module) == 0))
            return i;
    return -1;
}


/* Go const-name mangling: the node cid (prefix + _flat stripped) CamelCased,
 * e.g. RequestID_flat -> RequestIDFlat; the sizeof<...> /
 * off<...> const forms (unexported: off-lowercased first letter). */
const char *go_alt_node(const char *node_name);
const char *go_alt_tok(const char *node_name, const char *tok);

static char *
camel_flat(const char *node_name) {
    {
        /* a name that took the alt spelling (hyphen clash): its exact Go name */
        const char *alt = go_alt_node(node_name);
        if(alt) return strdup(alt);
    }
    const char *pfx = asn1c_prefix();
    size_t pl = pfx ? strlen(pfx) : 0;
    const char *s = node_name ? node_name : "";
    if(pl && strncmp(s, pfx, pl) == 0) s += pl;
    size_t n = strlen(s);
    if(n > 5 && strcmp(s + n - 5, "_flat") == 0) n -= 5;
    char *out = malloc(n + 1);
    if(!out) { g_flat_failed_set(); return strdup(""); }
    size_t j = 0;
    int cap = 1;
    for(size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if(c == '_' || c == '-') { cap = 1; continue; }
        if(cap && islower(c)) c = (unsigned char)toupper(c);
        out[j++] = (char)c;
        cap = 0;
    }
    out[j] = '\0';
    return out;
}

static char *
camel_tok(const char *token) {
    const char *s = token ? token : "";
    size_t n = strlen(s);
    char *out = malloc(n + 1);
    if(!out) { g_flat_failed_set(); return strdup(""); }
    size_t j = 0;
    int cap = 1;
    for(size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if(c == '_' || c == '-') { cap = 1; continue; }
        if(cap && islower(c)) c = (unsigned char)toupper(c);
        out[j++] = (char)c;
        cap = 0;
    }
    out[j] = '\0';
    return out;
}

/* camel of member `token` of node `node_name`: the alt spelling when the
 * member clashed with a sibling (`a1` / `a-1`), else camel_tok. */
static char *
camel_tok_in(const char *node_name, const char *token) {
    const char *alt = go_alt_tok(node_name, token);
    return alt ? strdup(alt) : camel_tok(token);
}

static char *
go_sizeof_const(const char *node_name) {
    char *c = camel_flat(node_name);
    char *out = malloc(strlen(c) + 8);
    if(!out) { free(c); g_flat_failed_set(); return strdup(""); }
    sprintf(out, "sizeof%s", c);
    free(c);
    return out;
}

static char *
go_off_const(const char *node_name, const char *token) {
    char *c = camel_flat(node_name);
    char *t = camel_tok_in(node_name, token);
    char *out = malloc(strlen(c) + strlen(t) + 8);
    if(!out) { free(c); free(t); g_flat_failed_set(); return strdup(""); }
    sprintf(out, "off%s%s", c, t);
    free(c); free(t);
    return out;
}

static char *
go_off_const2(const char *node_name, const char *tok1, const char *tok2) {
    /* tok1 (the chain) and tok2 are already camel-cased by the caller */
    char *c = camel_flat(node_name);
    char *t1 = strdup(tok1);
    char *t2 = strdup(tok2);
    char *out = malloc(strlen(c) + strlen(t1) + strlen(t2) + 8);
    if(!out) { free(c); free(t1); free(t2); g_flat_failed_set(); return strdup(""); }
    sprintf(out, "off%s%s%s", c, t1, t2);
    free(c); free(t1); free(t2);
    return out;
}

/* "M.S.m-flat" from the module and the compound C name (malloc'd). */
static char *
asn1_path(const flat_type *t) {
    char *r = malloc(strlen(t->module ? t->module : "") + strlen(t->cid) + 2);
    if(!r) return NULL;
    char *w = r + sprintf(r, "%s.", t->module ? t->module : "");
    for(const char *c = t->cid; *c; c++) {
        if(c[0] == '_' && c[1] == '_') { *w++ = '.'; c++; }
        else *w++ = *c == '_' ? '-' : *c;
    }
    *w = '\0';
    return r;
}

/* The Flat struct of a node is <cid>_flat. Where the C headers define a
 * struct or enum tag of that name (for a type "x-flat" beside "x") the files
 * would not build (the converters of a package include their own C headers
 * and every Flat header): give the struct of such a node another tag. Its
 * typedef name, which the converters and Go use, stays. A leaf or alias node
 * is a plain typedef, no tag.
 * Without -fcompound-names the converters may also #define that name as the
 * C name of a member written in place: then even the typedef name is taken,
 * and the two cannot be generated. Returns the number of such nodes. */
static int
flat_tag_names(void) {
    gsmap ix = {0};
    int bad = 0;
    for(int i = 0; i < g_flat.n_types; i++) {
        const flat_type *t = &g_flat.types[i];
        if(!t->nested_only && t->cid && *t->cid)
            gsmap_put_first(&ix, t->cid, i);
    }
    for(int i = 0; i < g_flat.n_types; i++) {
        flat_type *t = &g_flat.types[i];
        if(t->nested_only || !t->cid || !*t->cid
           || (t->kind != FLT_STRUCT && t->kind != FLT_SEQOF)) continue;
        /* the other node of that C name; a member written in place has
         * none where it is an ENUMERATED: then the type which holds it */
        char *fl = malloc(strlen(t->cid) + 6);
        if(!fl) break;
        sprintf(fl, "%s_flat", t->cid);
        int k = -1;
        const char *u = strstr(t->cid, "__");
        if(!gsmap_get(&ix, fl, &k) && u) {
            char *top = fstrdup(t->cid);
            int dummy;
            top[u - t->cid] = '\0';
            if(gsmap_get(&ix, top, &dummy)) k = i;
            free(top);
        }
        /* a tag only from a header of this run: one which an earlier run
         * left in the directory has no node */
        if(k >= 0 && go_conv_c_name_aliased(t->name)) {
            flat_type other = g_flat.types[k];
            other.cid = fl;
            char *x = asn1_path(t), *y = asn1_path(&other);
            fprintf(stderr, "asn1cgo: %s and %s cannot both be generated: "
                    "the Go backend's C struct for the first is named %s, "
                    "the C name of the second. Rename one of them, or use "
                    "-fcompound-names.\n",
                    x ? x : t->cid, y ? y : fl, fl);
            free(x); free(y);
            bad++;
        } else if(k >= 0 && go_conv_c_declares_tag(t->name)) {
            char *tag = go_cfmt("%s_asn1cgo_tag", t->name);
            /* no type may have it either */
            while(tag && (go_conv_c_declares_tag(tag)
                          || go_conv_c_name_aliased(tag))) {
                char *longer = go_cfmt("%s_", tag);
                free(tag);
                tag = longer;
            }
            t->tag = tag;
        }
        free(fl);
    }
    gsmap_free(&ix);
    return bad;
}

int
go_flat_emit(const char *go_outdir, const char *go_module_basename) {
    (void)go_module_basename;
    if(!go_outdir || !*go_outdir) return 0;
    if(g_flat_failed_) return -1;
    if(flat_tag_names()) return -1;

    const char *prefix = asn1c_prefix();
    if(!prefix) prefix = "";

    /* group nodes into per-module packages (walk order = module order) */
    pkg_unit *pkgs = NULL;
    int n_pkgs = 0, cap_pkgs = 0;
    int *by_pkg = malloc((size_t)(g_flat.n_types ? g_flat.n_types : 1)
                         * sizeof(int));
    if(!by_pkg) { g_flat_failed_set(); return -1; }
    int *pkg_start = malloc((size_t)(g_flat.n_types + 1) * sizeof(int));
    if(!pkg_start) { free(by_pkg); g_flat_failed_set(); return -1; }
    /* nodes were created in walk order; module changes mark boundaries only
     * if contiguous — sweep all nodes per module instead (modules may
     * interleave by owning module). */
    for(int i = 0; i < g_flat.n_types; i++) {
        const char *mod = g_flat.types[i].module;
        if(!mod || !*mod) {
            /* a package-scoped node minted without a module (defensive:
             * every mint site passes the owning module) — fail loud, never
             * a silent empty-name package header. */
            if(!g_flat.types[i].nested_only) {
                fprintf(stderr, "asn1cgo: flat: node %s has no owning module\n",
                        g_flat.types[i].name);
                g_flat_failed_set();
            }
            continue;
        }
        int pi = pkg_of(mod, pkgs, n_pkgs);
        if(pi < 0) {
            if(n_pkgs + 1 > cap_pkgs) {
                cap_pkgs = cap_pkgs ? cap_pkgs * 2 : 8;
                pkgs = realloc(pkgs, (size_t)cap_pkgs * sizeof(pkg_unit));
                if(!pkgs) { free(by_pkg); free(pkg_start);
                            g_flat_failed_set(); return -1; }
            }
            pkgs[n_pkgs].module = mod;
            pkgs[n_pkgs].pkg = flat_module_pkg(mod);
            pkgs[n_pkgs].order = NULL;
            pkgs[n_pkgs].n_order = 0;
            pkgs[n_pkgs].incs = NULL;
            pkgs[n_pkgs].n_incs = 0;
            pkgs[n_pkgs].cap_incs = 0;
            pi = n_pkgs++;
        }
    }
    /* per-package node index lists */
    for(int p = 0; p < n_pkgs; p++) {
        int n = 0;
        for(int i = 0; i < g_flat.n_types; i++)
            if(pkg_of(g_flat.types[i].module, pkgs, n_pkgs) == p
               && !g_flat.types[i].nested_only)
                by_pkg[n++] = i;
        if(order_pkg_nodes(by_pkg, n, &pkgs[p].order, &pkgs[p].n_order) < 0) {
            free(by_pkg); free(pkg_start); free(pkgs);
            vr_free();
            return -1;
        }
    }
    vr_free();

    if(getenv("ASN1CGO_FLATDBG"))
        fprintf(stderr, "asn1cgo: flatdbg: n_types=%d n_pkgs=%d failed=%d\n",
                g_flat.n_types, n_pkgs, g_flat_failed_);
    /* output dirs */
    char *cdir = fpath(go_outdir, "c");
    if(flat_mkdir_p(cdir) < 0) g_flat_failed_set();   /* diag printed; fail below */

    int rc = -1;
    char *hdr = NULL, *lc = NULL, *fwd = NULL;

    for(int p = 0; p < n_pkgs && !g_flat_failed_; p++) {
        pkg_unit *pu = &pkgs[p];
        /* includes: foreign packages referenced by this package's nodes */
        pu->incs = malloc(32 * sizeof(*pu->incs));   /* grows as needed */
        if(!pu->incs) { g_flat_failed_set(); break; }
        pu->cap_incs = 32;
        int n_inc = 0;
        for(int oi = 0; oi < pu->n_order; oi++) {
            flat_type *t = &g_flat.types[pu->order[oi]];
            /* every ref edge of the node: direct members, the members of
             * nested wrappers at any depth (a value union's alt rows, an
             * inline SEQUENCE or CHOICE below an inline SEQUENCE) and the
             * element of a nested seqof — a foreign target means one quoted
             * include of its package. */
            struct fwd_visit v = { 0 };
            v.pu = pu; v.t = t; v.oi = oi; v.n_inc = &n_inc;
            flat_visit_refs(t, &v, 0);
        }
        pu->n_incs = n_inc;

        /* forward decls (the layout rule): every STRUCT node of THIS package
         * named by a POINTER-holding reference â a starred ref
         * member OR the items-element of any seqof ({ Elem *items; } holds a
         * pointer too, direct or nested) â whose full definition
         * comes LATER in this package's order (or names the user itself:
         * recursion) gets `typedef struct X_flat X_flat;` before the bodies.
         * Leaf/seqof/alias targets need no fwd (an incomplete pointer target
         * needs the struct tag only). */
        fwd = strdup("");
        for(int oi = 0; oi < pu->n_order; oi++) {
            flat_type *t = &g_flat.types[pu->order[oi]];
            struct fwd_visit v = { 0 };
            v.pu = pu; v.t = t; v.oi = oi; v.fwd = &fwd;
            flat_visit_refs(t, &v, 0);
        }

        /* header */
        hdr = strdup("/* Generated Flat structs. */\n");
        {
            char *guard = malloc(strlen(prefix) + strlen(pu->pkg) + 32);
            sprintf(guard, "ASN1CGO_%s%s_FLAT_H", prefix, pu->pkg);
            for(char *g = guard; *g; g++)
                *g = (char)toupper((unsigned char)*g);
            char *line = malloc(2 * strlen(guard) + 24);
            sprintf(line, "#ifndef %s\n#define %s\n\n", guard, guard);
            hdr = fa(hdr, line);
            hdr = fa(hdr, "#include \"rt/types.h\"\n");
            /* sort foreign includes by pkg for determinism */
            for(int q = 0; q < n_inc; q++)
                for(int w = q + 1; w < n_inc; w++)
                    if(strcmp(pu->incs[q].pkg, pu->incs[w].pkg) > 0) {
                        char *a = pu->incs[q].pkg, *b = pu->incs[q].sample;
                        pu->incs[q].pkg = pu->incs[w].pkg;
                        pu->incs[q].sample = pu->incs[w].sample;
                        pu->incs[w].pkg = a; pu->incs[w].sample = b;
                    }
            for(int q = 0; q < n_inc; q++) {
                char *fh = pkg_flat_h(prefix, pu->incs[q].pkg);
                char *line2 = malloc(strlen(fh) + 16);
                sprintf(line2, "#include \"%s\"\n", fh);
                hdr = fa(hdr, line2);
                free(line2); free(fh);
            }
            hdr = fa(hdr, "\n");
            hdr = fa(hdr, fwd);
            hdr = fa(hdr, "\n");
            free(line); free(guard); free(fwd); fwd = NULL;
        }
        {
            gsb h = {0};
            gsb_drain(&h, hdr);
            for(int oi = 0; oi < pu->n_order; oi++) {
                char *body = render_node(&g_flat.types[pu->order[oi]]);
                if(body) {
                    gsb_adds(&h, body);
                    gsb_adds(&h, "\n");
                    free(body);
                }
            }
            gsb_adds(&h, "#endif\n");
            free(hdr);
            hdr = h.p;
        }
        if(getenv("ASN1CGO_FLATDBG"))
            fprintf(stderr, "asn1cgo: flatdbg: pkg=%s n_order=%d writing hdr len=%zu\n",
                    pu->pkg, pu->n_order, strlen(hdr));
        char *hname = pkg_flat_h(prefix, pu->pkg);
        char *hpath = fpath(cdir, hname);
        if(fwrite_all(hpath, hdr) < 0) { free(hpath); free(hname); goto out; }
        free(hpath); free(hname);
        free(hdr); hdr = NULL;

        /* layout_check.c */
        lc = strdup("/* Generated layout asserts. */\n");
        lc = fa(lc, "#include <stddef.h>\n");
        {
            char *hname = pkg_flat_h(prefix, pu->pkg);
            char *line = malloc(strlen(hname) + 16);
            sprintf(line, "#include \"%s\"\n", hname);
            lc = fa(lc, line);
            free(line); free(hname);
        }
        lc = fa(lc, "\n");
        {
            gsb l = {0};
            for(int oi = 0; oi < pu->n_order; oi++) {
                gsb_drain(&l, lc);
                render_node_asserts(&g_flat.types[pu->order[oi]], &lc);
            }
            gsb_drain(&l, lc);
            free(lc);
            lc = l.p;
        }
        rtrim(lc);
        lc = fa(lc, "\n");
        {
            char *lname = malloc(strlen(prefix) + strlen(pu->pkg) + 24);
            sprintf(lname, "%s%s_layout_check.c", prefix, pu->pkg);
            char *lpath = fpath(cdir, lname);
            if(fwrite_all(lpath, lc) < 0) { free(lpath); free(lname); goto out; }
            free(lpath); free(lname);
        }
        free(lc); lc = NULL;

        /* layout.go: the SAME computed literals + the init() cgo probe
         * (the layout rule + its Go-side guard): every own-package layout const
         * is compared at init() against the LIVE C compiler via cgo —
         * static inline accessors in the preamble return sizeof/offsetof
         * over the cspec <P><pkg>_flat.h definitions; a mismatch panics
         * naming struct + member (must()). This is the Go-side twin of the
         * glue asserts (which check the consts the GLUE uses, incl.
         * foreign re-declarations, at build time); this one checks the
         * layout.go consts the OWNING package declares, at init time. */
        {
            char *lg = strdup("");       /* assembled LAST (see below) */
            char *lconsts = strdup("");  /* the const declarations */
            char *probe_c = strdup("");   /* static inline accessor bodies */
            char *probe_go = strdup("");  /* must() lines */
            size_t probe_n = 0;
            gsb all_consts = {0}, all_probe_c = {0}, all_probe_go = {0};
            for(int oi = 0; oi < pu->n_order; oi++) {
                flat_type *t = &g_flat.types[pu->order[oi]];
                if(t->nested_only) continue;
                char nb[32];
                snprintf(nb, sizeof nb, "%" PRIu64 "", t->size);
                char *sz = go_sizeof_const(t->name);
                lconsts = fa(lconsts, "const ");
                lconsts = fa(lconsts, sz);
                lconsts = fa(lconsts, " = ");
                lconsts = fa(lconsts, nb);
                lconsts = fa(lconsts, "\n");
                free(sz);
                /* probe: sizeof accessor + must line */
                {
                    char acc[64];
                    snprintf(acc, sizeof acc, "probe_%zu", probe_n++);
                    probe_c = fap(probe_c,
                        "static inline size_t %s(void) { return (size_t)sizeof(%s); }\n",
                        acc, t->name);
                    {
                        char *cf = camel_flat(t->name);
                        probe_go = fap(probe_go, "\tmust(\"sizeof %s\", uintptr(sizeof%s), uintptr(C.%s()))\n",
                                      t->name, cf ? cf : "", acc);
                        free(cf);
                    }
                }
                for(int i = 0; i < t->n_members; i++) {
                    flat_member *m = &t->members[i];
                    char ob[32];
                    snprintf(ob, sizeof ob, "%" PRIu64 "", m->offset);
                    char *oc = go_off_const(t->name, m->token);
                    lconsts = fa(lconsts, "const ");
                    lconsts = fa(lconsts, oc);
                    lconsts = fa(lconsts, " = ");
                    lconsts = fa(lconsts, ob);
                    lconsts = fa(lconsts, "\n");
                    /* probe: offsetof accessor */
                    {
                        char acc[64];
                        snprintf(acc, sizeof acc, "probe_%zu", probe_n++);
                        probe_c = fap(probe_c,
                            "static inline size_t %s(void) { return (size_t)offsetof(%s, %s); }\n",
                            acc, t->name, m->token);
                        char *cf = camel_flat(t->name);
                        char *ct = camel_tok_in(t->name, m->token);
                        probe_go = fap(probe_go, "\tmust(\"off %s.%s\", uintptr(off%s%s), uintptr(C.%s()))\n",
                                      t->name, m->token, cf ? cf : "", ct ? ct : "", acc);
                        free(cf); free(ct);
                    }
                    free(oc);
                }
                /* nested member offsets: off<Type><tok><inner>, and one name
                 * segment per level for a wrapper nested in a wrapper */
                for(int i = 0; i < t->n_members; i++) {
                    flat_member *m = &t->members[i];
                    if(m->kind != FT_NESTED) continue;
                    if(m->stars && !flat_at(m->nested_ix)->is_choice) continue;
                    /* A pointer slot's wrapper lives apart from the node:
                     * its inner offsets are relative to the wrapper
                     * (accessed as slot[0]), not to the node top. */
                    char *lhs = fstrdup(m->stars ? "0" : "offsetof(");
                    if(!m->stars) {
                        lhs = fa(lhs, t->name);
                        lhs = fa(lhs, ", ");
                        lhs = fa(lhs, m->token);
                        lhs = fa(lhs, ")");
                    }
                    char *chain0 = camel_tok_in(t->name, m->token);
                    char *pacc = fstrdup(m->token);
                    if(m->stars) pacc = fa(pacc, "[0]");
                    layout_nested_consts(t, m, chain0, lhs, pacc,
                                         m->token, m->stars ? 0 : m->offset,
                                         &lconsts, &probe_c, &probe_go,
                                         &probe_n);
                    free(pacc);
                    free(lhs);
                    free(chain0);
                }
                lconsts = fa(lconsts, "\n");
                gsb_drain(&all_consts, lconsts);
                gsb_drain(&all_probe_c, probe_c);
                gsb_drain(&all_probe_go, probe_go);
            }
            free(lconsts); lconsts = gsb_take(&all_consts);
            free(probe_c); probe_c = gsb_take(&all_probe_c);
            free(probe_go); probe_go = gsb_take(&all_probe_go);
            /* assemble: banner + build tag + doc + package, cgo preamble
             * (import C MUST precede the const declarations), consts,
             * init, helpers */
            {
                lg = fa(lg, GO_GENERATED_BANNER);
                lg = fa(lg, GO_BUILD_TAG "\n");
                lg = fa(lg, "// layout.go - Flat struct sizeof/offsetof constants.\n");
                lg = fa(lg, "// Values computed by the generator under the LP64 layout rule; cross-checked\n");
                lg = fa(lg, "// by <P><pkg>_layout_check.c (_Static_asserts) and the init() cgo\n");
                lg = fa(lg, "// probe below (live sizeof/offsetof).\n");
                lg = fa(lg, "package ");
                lg = fa(lg, pu->pkg);
                lg = fa(lg, "\n\n");
                char *fh = malloc(strlen(prefix) + strlen(pu->pkg) + 16);
                sprintf(fh, "%s%s_flat.h", prefix, pu->pkg);
                lg = fa(lg, "/*\n#cgo CFLAGS: -I${SRCDIR}/../internal/cspec -I${SRCDIR}/../internal/cspec/rt");
                if(go_oer_disabled()) lg = fa(lg, " -DASN_DISABLE_OER_SUPPORT");
                lg = fa(lg, "\n");
                lg = fa(lg, "#include \"");
                lg = fa(lg, fh);
                lg = fa(lg, "\"\n#include <stddef.h>\n");
                lg = fa(lg, probe_c);
                lg = fa(lg, "*/\nimport \"C\"\n\n");
                lg = fa(lg, lconsts);
                free(fh);
            }
            free(lconsts);
            lg = fa(lg, "func init() {\n");
            lg = fa(lg, probe_go);
            lg = fa(lg, "}\n\n");
            lg = fa(lg, "func must(name string, goVal, cVal uintptr) {\n"
                        "\tif goVal != cVal {\n"
                        "\t\tpanic(\"asn1cgo layout drift: \" + name + \": go=\" + itoa(goVal) + \" c=\" + itoa(cVal))\n"
                        "\t}\n"
                        "}\n\n");
            lg = fa(lg, "func itoa(v uintptr) string {\n"
                        "\tif v == 0 {\n"
                        "\t\treturn \"0\"\n"
                        "\t}\n"
                        "\tvar b [20]byte\n"
                        "\ti := len(b)\n"
                        "\tfor v > 0 {\n"
                        "\t\ti--\n"
                        "\t\td := byte('0') + byte(v%10)\n"
                        "\t\tb[i] = d\n"
                        "\t\tv /= 10\n"
                        "\t}\n"
                        "\treturn string(b[i:])\n"
                        "}\n");
            free(probe_c); free(probe_go);
            char *lname = malloc(strlen(pu->pkg) + 12);
            sprintf(lname, "%s/layout.go", pu->pkg);
            char *pkgdir = fpath(go_outdir, pu->pkg);
            if(flat_mkdir_p(pkgdir) < 0) g_flat_failed_set();
            while(strlen(lg) > 1 && lg[strlen(lg)-1] == '\n' && lg[strlen(lg)-2] == '\n')
                lg[strlen(lg)-1] = '\0';   /* gofmt: exactly one trailing \n */
            char *lpath2 = fpath(pkgdir, "layout.go");
            if(fwrite_all(lpath2, lg) < 0) {
                free(pkgdir); free(lpath2); free(lname); free(lg);
                goto out;
            }
            free(pkgdir); free(lpath2); free(lname); free(lg);
        }
    }
    rc = 0;
out:
    free(hdr); free(lc); free(fwd);
    for(int p = 0; p < n_pkgs; p++) {
        free(pkgs[p].pkg);
        free(pkgs[p].order);
        for(int q = 0; q < pkgs[p].n_incs; q++) free(pkgs[p].incs[q].pkg);
        free(pkgs[p].incs);
    }
    free(pkgs);
    free(pkg_start);
    free(by_pkg);
    free(cdir);
    if(g_flat_failed_) return -1;
    return rc;
}

/* void*-typed wrappers over the IR accessors for the conv TUs (go_conv.h's
 * shared surface; the flat_type* forms above stay this-file-only). */
const char *go_conv_ir_name(const void *t) {
    return t ? ((const flat_type *)t)->name : NULL;
}
const char *go_conv_ir_tree_base_override(const void *t) {
    return t ? ((const flat_type *)t)->tree_base : NULL;
}
/* The C tree base the node's C-side spellings (_PR enum, struct tags) use
 * when it differs from its own tree base: an alias-of-CHOICE node and the
 * inline nodes minted under it take the target's names (Alias__t2 ->
 * Orig__t2). NULL = the node's own go_conv_tree_base. The function and Flat
 * names are NOT affected. */
const char *go_conv_ir_c_base(const void *tp) {
    static int done_n = -1;
    if(!tp) return NULL;
    if(done_n != g_flat.n_types) {
        done_n = g_flat.n_types;
        for(int i = 0; i < g_flat.n_types; i++) {
            flat_type *a = &g_flat.types[i];
            if(!a->c_alias_of) continue;
            flat_type *r = flat_ref_resolve(a->c_alias_of);
            if(!r || r == a) continue;
            const char *rn = r->tree_base ? r->tree_base : r->name;
            size_t rl = r->tree_base ? strlen(rn) : strlen(rn) - 5;
            const char *an = a->tree_base ? a->tree_base : a->name;
            size_t al = a->tree_base ? strlen(an) : strlen(an) - 5;
            if(!r->tree_base && (strlen(r->name) < 6)) continue;
            if(!a->tree_base && (strlen(a->name) < 6)) continue;
            free(a->c_base);
            a->c_base = malloc(rl + 1);
            if(!a->c_base) continue;
            memcpy(a->c_base, rn, rl); a->c_base[rl] = 0;
            for(int j = 0; j < g_flat.n_types; j++) {
                flat_type *n = &g_flat.types[j];
                if(n == a || !(n->inline_elem || n->nested_only)) continue;
                if(n->module != a->module) continue;
                size_t nl = strlen(n->name);
                if(nl < al + 3 + 5 || strncmp(n->name, an, al) != 0
                   || n->name[al] != '_' || n->name[al + 1] != '_') continue;
                if(strcmp(n->name + nl - 5, "_flat") != 0) continue;
                size_t sl = nl - 5 - al;
                free(n->c_base);
                n->c_base = malloc(rl + sl + 1);
                if(!n->c_base) continue;
                memcpy(n->c_base, rn, rl);
                memcpy(n->c_base + rl, n->name + al, sl);
                n->c_base[rl + sl] = 0;
            }
        }
    }
    return ((const flat_type *)tp)->c_base;
}
const char *go_conv_ir_type_label(const void *t) {
    return t ? ((const flat_type *)t)->label : NULL;
}
const char *go_conv_ir_member_label(const void *m) {
    return m ? ((const flat_member *)m)->label : NULL;
}
void *go_conv_ir_ref_resolve(const char *ref) {
    return flat_ref_resolve(ref);
}
int go_conv_ir_is_choice(const void *t) {
    return t ? ((const flat_type *)t)->is_choice : 0;
}
int go_conv_ir_choice_ext(const void *t) {
    return t ? ((const flat_type *)t)->choice_ext : 0;
}
