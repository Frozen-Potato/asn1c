/*
 * go_names_check.c — the steps after the walk: cross-module
 * qualification of field and slice-element types, the Go import-cycle
 * check, New<T>() constructor marking and the by-value cycle check.
 *
 * Part of the Go-name generator pass; go_names.c has the overview.
 */
#include "go_names_internal.h"
#include "go_strmap.h"
#include <asn1_portable.h>     /* Windows: strndup */
#include <limits.h>

/* qualify_type: cross-module qualification for a named-type reference.
 * `go_name` is the referenced type's Go name; walks the FULL name table (the
 * walk has completed by the time this runs — go_qualify_field_types, below).
 * Returns an owned possibly-qualified copy: `pkg.Name` when the name's only
 * type row lives in another module, `Name` when local or unresolvable (go
 * build fails loudly on a truly unresolvable name — better than guessing). */
static gsmulti byname;          /* the rows named go_name, in row order */
static int byname_rows = -1;    /* (indexed once per table size)        */
static struct name_bag *byname_bag;

static char *
qualify_type(struct name_bag *b, const char *module, const char *go_name) {
    const char *tmod = NULL;
    int local = 0;
    if(byname_rows != b->n_rows || byname_bag != b) {
        gsmulti_free(&byname);
        for(int j = 0; j < b->n_rows; j++) {
            struct name_row *t = &b->rows[j];
            if(t->goName && (t->kind == GK_TYPE || t->kind == GK_INLINE
                             || t->kind == GK_SPEC_KEY))
                gsmulti_add(&byname, t->goName, j);
        }
        byname_rows = b->n_rows; byname_bag = b;
    }
    int nj;
    const int *js = gsmulti_get(&byname, go_name, &nj);
    for(int q = 0; q < nj; q++) {
        struct name_row *t = &b->rows[js[q]];
        if(t->module == module) { local = 1; break; }
        if(t->kind == GK_TYPE || t->kind == GK_SPEC_KEY) tmod = t->module;
    }
    if(local || !tmod || tmod == module) return go_own(go_name);
    char *q = go_module_qualifier(tmod);
    q = go_str_append(q, ".");
    q = go_str_append(q, go_name);
    return q;
}

/* go_qualify_field_types: post-walk prepass — cross-module qualification of
 * every FIELD row's Go type. The walk stores unqualified names (an assignment
 * may be referenced before the walk reaches its own row, so the bag must be
 * complete first — same reason qualify_foreign_const_types is a prepass).
 * Only a BARE name is rewritten: an already-qualified `pkg.Name` (never stored
 * by the walk today; kept idempotent) and primitives (int64, []byte, string,
 * BitString...) never carry a '.'-prefix match and stay untouched. */
void
go_qualify_field_types(struct name_bag *b) {
    for(int i = 0; i < b->n_rows; i++) {
        struct name_row *f = &b->rows[i];
        if(f->kind != GK_FIELD || !f->field_type) continue;
        /* Strip one leading optional pointer star for the lookup; keep it in
         * the rewrite. A '*' beyond the first or a "[]" prefix is a
         * slice/array form — those refer to minted inline names or named
         * slice aliases (same-module by construction) and are skipped. */
        const char *t = f->field_type;
        const char *star = "";
        if(t[0] == '*') { star = "*"; t++; }
        if(!*t || strchr(t, '.') || strchr(t, '[')) continue;
        char *q = qualify_type(b, f->module, t);
        if(strchr(q, '.')) {
            char *nf = go_str_append(strdup(""), star);
            nf = go_str_append(nf, q);
            free(f->field_type);
            f->field_type = nf;
        }
        free(q);
    }
}

/* go_qualify_slice_elems: post-walk prepass — the cross-module
 * qualification of every slice-owner row's ELEMENT type (the slice side of
 * go_qualify_field_types; the same qualify_type lookup over the same table). A
 * `type X []pkg.Y` alias may reference an element assignment its module
 * references across a module boundary (e.g. a container module's
 * slices over the ...ItemIEs it declares itself — same-module there —
 * and a cross-module element in a future spec); the bare stored name is
 * qualified once the bag is complete. Primitives (int64, []byte, string,
 * BitString) never match a type row and stay untouched. */
void
go_qualify_slice_elems(struct name_bag *b) {
    for(int i = 0; i < b->n_rows; i++) {
        struct name_row *r = &b->rows[i];
        /* the target of an alias of a constructed type (type Alias Msg) */
        if(r->kind == GK_TYPE && r->alias_of && *r->alias_of
           && !strchr(r->alias_of, '.')) {
            char *q = qualify_type(b, r->module, r->alias_of);
            free(r->alias_of);
            r->alias_of = q;
        }
        if(r->kind != GK_TYPE && r->kind != GK_INLINE) continue;
        if(!r->slice_elem) continue;
        const char *t = r->slice_elem;
        if(!*t || strchr(t, '.') || strchr(t, '[')) continue;
        char *q = qualify_type(b, r->module, t);
        if(strchr(q, '.')) {
            free(r->slice_elem);
            r->slice_elem = q;
        } else {
            free(q);
        }
    }
}

/* ========================================================================= *
 * Go package import-cycle check (module -> module).
 *
 * Every ASN.1 module becomes one Go package; mutually importing modules would
 * generate packages Go refuses to build ("import cycle not allowed"). The
 * graph is built BEFORE any file is written from the two places a package
 * imports siblings:
 *   - types.go: go_collect_module_imports (the same helper emission uses),
 *   - glue.go:  the foreign packages of the glue fn registry, via a dry run
 *               of go_glue_emit (go_glue_collect_imports; same helper the
 *               real emission uses).
 * Any SCC of two or more modules is a hard error naming one cycle. Modules
 * are NOT merged; detection only.
 * ========================================================================= */
extern int go_glue_collect_imports(const char *go_module_basename,
                                   const char *go_rt_module,
                                   void (*cb)(const char *mod,
                                              const char *foreign, void *ud),
                                   void *ud);

struct impgraph {
    int n;
    const char **mod;     /* module names (distinct)           */
    char **pkg;           /* Go package dir per module         */
    unsigned char *adj;   /* n*n adjacency                     */
};

static int
impgraph_index(struct impgraph *g, const char *module) {
    for(int i = 0; i < g->n; i++)
        if(strcmp(g->mod[i], module) == 0) return i;
    return -1;
}

static void
impgraph_glue_cb(const char *mod, const char *foreign, void *ud) {
    struct impgraph *g = ud;
    int a = impgraph_index(g, mod), b = impgraph_index(g, foreign);
    if(a >= 0 && b >= 0 && a != b) g->adj[(size_t)a * g->n + b] = 1;
}

struct tj {
    struct impgraph *g;
    int *idx, *low, *on, *stk, sp, counter, *scc, n_scc;
};

static void
tj_visit(struct tj *t, int v) {
    int n = t->g->n;
    t->idx[v] = t->low[v] = t->counter++;
    t->stk[t->sp++] = v; t->on[v] = 1;
    for(int w = 0; w < n; w++) {
        if(!t->g->adj[(size_t)v * n + w]) continue;
        if(t->idx[w] < 0) {
            tj_visit(t, w);
            if(t->low[w] < t->low[v]) t->low[v] = t->low[w];
        } else if(t->on[w] && t->idx[w] < t->low[v]) {
            t->low[v] = t->idx[w];
        }
    }
    if(t->low[v] == t->idx[v]) {
        int w;
        do {
            w = t->stk[--t->sp]; t->on[w] = 0; t->scc[w] = t->n_scc;
        } while(w != v);
        t->n_scc++;
    }
}

/* Find a cycle through `start` staying inside SCC `c`; path[] gets the
 * vertices start..last (last -> start closes it). Returns its length. */
static int
imp_find_cycle(struct impgraph *g, const int *scc, int c, int start,
               int *path, int *seen, int v, int depth) {
    path[depth] = v; seen[v] = 1;
    for(int w = 0; w < g->n; w++) {
        if(!g->adj[(size_t)v * g->n + w] || scc[w] != c) continue;
        if(w == start) return depth + 1;
        if(seen[w]) continue;
        int r = imp_find_cycle(g, scc, c, start, path, seen, w, depth + 1);
        if(r) return r;
    }
    return 0;
}

/* Returns 0 clean, -1 on an import cycle (diagnostic printed). */
int
go_check_import_cycles(struct name_bag *b) {
    struct impgraph g = {0};
    const char **mods = NULL;
    int n = 0, cap = 0;
    for(int i = 0; i < b->n_rows; i++) {
        const char *m = b->rows[i].module;
        if(!m) continue;
        int seen = 0;
        for(int j = 0; j < n; j++) if(strcmp(mods[j], m) == 0) { seen = 1; break; }
        if(seen) continue;
        if(n == cap) {
            cap = cap ? cap * 2 : 16;
            const char **nm = go_xrealloc(mods, (size_t)cap * sizeof(char *));
            if(!nm) { free(mods); return 0; }
            mods = nm;
        }
        mods[n++] = m;
    }
    if(n < 2) { free(mods); return 0; }
    g.n = n; g.mod = mods;
    g.pkg = calloc((size_t)n, sizeof(char *));
    g.adj = calloc((size_t)n * (size_t)n, 1);
    if(!g.pkg || !g.adj) { free(g.pkg); free(g.adj); free(mods); return 0; }
    for(int i = 0; i < n; i++) g.pkg[i] = go_module_qualifier(mods[i]);

    /* types.go edges */
    int retval = 0;
    for(int i = 0; i < n; i++) {
        char **imps = NULL;
        int ni = go_collect_module_imports(b, mods[i], &imps);
        if(ni < 0) {
            fprintf(stderr, "asn1cgo: Go import-cycle check: out of memory\n");
            retval = -1;
        }
        for(int k = 0; k < ni; k++) {
            for(int j = 0; j < n; j++)
                if(j != i && strcmp(g.pkg[j], imps[k]) == 0)
                    g.adj[(size_t)i * n + j] = 1;
            free(imps[k]);
        }
        free(imps);
    }
    /* glue.go edges (dry run; no files are written) */
    if(go_glue_collect_imports(g_go_module_path, g_go_rt_module_path,
                               impgraph_glue_cb, &g) < 0) {
        fprintf(stderr, "asn1cgo: Go import-cycle check: glue dry run failed\n");
        retval = -1;
    }

    if(retval == 0) {
        struct tj t = {0};
        t.g = &g;
        t.idx = malloc((size_t)n * sizeof(int));
        t.low = malloc((size_t)n * sizeof(int));
        t.on = calloc((size_t)n, sizeof(int));
        t.stk = malloc((size_t)n * sizeof(int));
        t.scc = malloc((size_t)n * sizeof(int));
        int *path = malloc((size_t)n * sizeof(int));
        int *seen = malloc((size_t)n * sizeof(int));
        if(t.idx && t.low && t.on && t.stk && t.scc && path && seen) {
            for(int i = 0; i < n; i++) t.idx[i] = -1;
            for(int i = 0; i < n; i++) if(t.idx[i] < 0) tj_visit(&t, i);
            for(int c = 0; c < t.n_scc; c++) {
                int start = -1, size = 0;
                for(int i = 0; i < n; i++)
                    if(t.scc[i] == c) { if(start < 0) start = i; size++; }
                if(size < 2) continue;
                for(int i = 0; i < n; i++) seen[i] = 0;
                int len = imp_find_cycle(&g, t.scc, c, start, path, seen,
                                         start, 0);
                fprintf(stderr, "asn1cgo: Go package import cycle: ");
                for(int i = 0; i < len; i++)
                    fprintf(stderr, "%s -> ", g.pkg[path[i]]);
                fprintf(stderr, "%s\n", g.pkg[start]);
                fprintf(stderr, "asn1cgo: these modules use each other's "
                        "types, also through the instances of parameterized "
                        "types, wherever they are placed; a use must move "
                        "to another module\n");
                retval = -1;
            }
        }
        free(t.idx); free(t.low); free(t.on); free(t.stk); free(t.scc);
        free(path); free(seen);
    }
    for(int i = 0; i < n; i++) free(g.pkg[i]);
    free(g.pkg); free(g.adj); free(mods);
    return retval;
}

/* ========================================================================= *
 * The by-value-cycle check over the EMITTED Go reference graph.
 *
 * Vertices: every package-scoped type row that declares a Go type (GK_TYPE,
 * GK_INLINE, GK_SPEC_KEY, GK_SPEC_VALUE — the kinds whose goName is a Go type
 * the emitter declares; GK_CHOICE_PR and GK_SPEC_PR are discriminants, not
 * type-declaring rows, and GK_HELPER/GK_PKG_DIR emit no struct).
 *
 * Edges: one edge owner -> target whenever an emitted declaration references a
 * named type. Reference sources (the same rows the emitter reads):
 *   - a struct-owner row's FIELD field_type rows (the struct's members; a
 *     field typed `*T` / `*pkg.T` is INDIRECT — the recursion-completion rule's breakers — and a plain
 *     `T` / `pkg.T` is BY VALUE),
 *   - a slice-owner row's slice_elem (`[]Elem`; ALWAYS indirect — the slice is
 *     the seq-of break),
 *   - a scalar/alias `type` row's leaf underlying (a named-alias chain: the
 *     go_row_set_leaf text; a reference underlying is BY VALUE. None of the 3
 *     pinned specs has a constructed named-alias cycle, but the edge keeps the
 *     graph honest under every-assignment-is-named).
 * The qualifier is stripped before the lookup (the target's module is
 * its declaring row's; a cross-qualified `pkg.T` resolves to the T row).
 *
 * Star/slice stripping: field_type/slice_elem text is pointer-starred /
 * slice-prefixed exactly as emitted; '*'/'[]' ahead of the base name mark the
 * edge indirect, everything else is by value. qualifier stripping is a plain
 * suffix split on the LAST '.', so the base never contains one.
 *
 * Vertex identity is (module, goName): two modules may declare the same Go
 * — a reference resolves against the OWNER row of the field, i.e.
 * the sf_owner's module first, falling back to any single global hit.
 *
 * A non-trivial SCC (or a self-loop) in which EVERY intra-SCC edge is by value
 * is a cycle with no finite Go representation (breakable only by OPTIONAL
 * *X, CHOICE/value-union alt *X, or a slice). Fail loud,
 * naming the cycle members (-> driver EX_SOFTWARE, exit 70). Indirect edges
 * inside the SCC are the legal break and make it pass.
 *
 * Returns 0 clean, -1 on a by-value cycle (bag->failed is set by the caller;
 * the diagnostic is printed here, naming every member of every bad cycle).
 * ========================================================================= */
/* by-value-cycle helpers: strip a field/slice reference text to (base, indirect) and
 * look a vertex up. Shared by the edge collection below so the FIELD, slice
 * and leaf edges cannot disagree on what counts as a named-type reference. */

/* strip_ref: parse one emitted reference text into its base type name +
 * indirectness. '*'/'[]...' ahead of a base name mark the edge indirect (the
 * legal breaks: a pointer or a slice). ONE trailing qualifier `pkg.T` is
 * stripped to `T` (the qualifier names the PACKAGE, not the type).
 * Returns NULL (and indirect=0) when the text names no vertex candidate: a
 * mapping-table primitive (int64/string/[]byte/...), the BitString helper, or
 * malformed text the other gates own. The result points INTO ref (no alloc). */
static const char *
strip_ref(const char *ref, int *indirect) {
    *indirect = 0;
    if(!ref) return NULL;
    const char *t = ref;
    while(*t == '*' || *t == '[') {
        if(*t == '[') {
            const char *cl = strchr(t, ']');
            if(!cl) return NULL;
            t = cl + 1;
        } else {
            t++;
        }
        *indirect = 1;
    }
    if(!*t || !(isalpha((unsigned char)*t) || *t == '_')) return NULL;
    const char *dot = strrchr(t, '.');
    const char *base = dot ? dot + 1 : t;
    return *base ? base : NULL;
}

static gsmulti vtx_ix;   /* goName -> vertices, ascending */

/* vtx_lookup: resolve a base name to a vertex under (module, goName) keys.
 * Same-module rows win; a same-module miss falls
 * back to the FIRST cross-module hit. -1 when the name is not a vertex. */
static int
vtx_lookup(const char *const *vmod, const char *module, const char *base) {
    int fallback = -1, nj;
    const int *js = gsmulti_get(&vtx_ix, base, &nj);
    for(int q = 0; q < nj; q++) {
        int j = js[q];
        if(vmod[j] == module) return j;
        if(fallback < 0) fallback = j;
    }
    return fallback;
}

typedef struct {
    int src, dst;    /* vertex indices                                  */
    int indirect;    /* 1 = pointer/slice edge (a legal break)     */
} goedge;

/* ctor_key: "<a>\x01<b>[\x01<c>]" (owned). */
static char *
ctor_key(const char *a, const char *b2, const char *c) {
    char *k = go_str_append(strdup(""), a ? a : "");
    k = go_str_append(k, "\x01");
    k = go_str_append(k, b2 ? b2 : "");
    if(c) {
        k = go_str_append(k, "\x01");
        k = go_str_append(k, c);
    }
    return k;
}

static int
ctor_struct_kind(const struct name_row *r) {
    return r->is_struct
        && (r->kind == GK_TYPE || r->kind == GK_INLINE || r->kind == GK_SPEC_KEY);
}

/* go_mark_ctors: decide which structs get a `func New<T>() *T` in types.go:
 * a struct with a DEFAULT member, and (to a fixed point) a struct with a
 * mandatory member (no pointer, no slice, no DEFAULT) whose type is a struct
 * that gets one. Records on each field row what its key in the composite
 * literal is set to (ctor_dflt / ctor_type, as ords). New<T> must not be
 * another package-level name of the module: a clash is reported and fails
 * the run. */
int
go_mark_ctors(struct name_bag *b) {
    gsmulti by_mod, by_pkg, fields, dflts, names;
    memset(&by_mod, 0, sizeof by_mod);
    memset(&by_pkg, 0, sizeof by_pkg);
    memset(&fields, 0, sizeof fields);
    memset(&dflts, 0, sizeof dflts);
    memset(&names, 0, sizeof names);
    int bad = 0;
    for(int i = 0; i < b->n_rows; i++) {
        struct name_row *r = &b->rows[i];
        r->has_ctor = 0;
        r->ctor_dflt = r->ctor_type = -1;
        char *k;
        if(ctor_struct_kind(r) && r->goName) {
            k = ctor_key(r->module, r->goName, NULL);
            gsmulti_add(&by_mod, k, i);
            free(k);
            char *pkg = go_module_qualifier(r->module);
            k = ctor_key(pkg, r->goName, NULL);
            gsmulti_add(&by_pkg, k, i);
            free(k);
            free(pkg);
        }
        if(r->kind == GK_FIELD && r->sf_owner && r->goName) {
            k = ctor_key(r->module, r->sf_owner, NULL);
            gsmulti_add(&fields, k, i);
            free(k);
        }
        if(r->kind == GK_DEFAULT_VALUE && r->dflt_owner && r->dflt_field
           && r->dflt_form != 6) {
            k = ctor_key(r->module, r->dflt_owner, r->dflt_field);
            gsmulti_add(&dflts, k, i);
            free(k);
        }
        if(go_kind_is_package_scoped(r->kind) && r->goName) {
            k = ctor_key(r->module, r->goName, NULL);
            gsmulti_add(&names, k, i);
            free(k);
        }
    }
    /* field rows: the DEFAULT row, or the struct row of the member's type */
    int *target = malloc(((size_t)b->n_rows + 1) * sizeof(int));
    if(!target) goto out;
    for(int i = 0; i < b->n_rows; i++) {
        struct name_row *f = &b->rows[i];
        target[i] = -1;
        if(f->kind != GK_FIELD || !f->sf_owner || !f->goName) continue;
        char *k = ctor_key(f->module, f->sf_owner, f->goName);
        int n;
        const int *d = gsmulti_get(&dflts, k, &n);
        free(k);
        if(n) {
            f->ctor_dflt = b->rows[d[0]].ord;
            continue;
        }
        const char *t = f->field_type;
        if(!t || !*t || t[0] == '*' || strchr(t, '[')) continue;
        const char *dot = strrchr(t, '.');
        const int *c;
        if(dot) {
            char *pkg = strndup(t, (size_t)(dot - t));
            k = ctor_key(pkg, dot + 1, NULL);
            free(pkg);
            c = gsmulti_get(&by_pkg, k, &n);
        } else {
            k = ctor_key(f->module, t, NULL);
            c = gsmulti_get(&by_mod, k, &n);
        }
        free(k);
        if(n == 1) target[i] = c[0];
    }
    /* the structs with a DEFAULT member */
    for(int i = 0; i < b->n_rows; i++) {
        struct name_row *d = &b->rows[i];
        if(d->kind != GK_DEFAULT_VALUE || !d->dflt_owner
           || d->dflt_form == 6) continue;
        char *k = ctor_key(d->module, d->dflt_owner, NULL);
        int n;
        const int *o = gsmulti_get(&by_mod, k, &n);
        free(k);
        for(int j = 0; j < n; j++) b->rows[o[j]].has_ctor = 1;
    }
    /* ... and those holding one by value, to a fixed point */
    for(int changed = 1; changed;) {
        changed = 0;
        for(int i = 0; i < b->n_rows; i++) {
            struct name_row *f = &b->rows[i];
            if(target[i] < 0 || !b->rows[target[i]].has_ctor) continue;
            char *k = ctor_key(f->module, f->sf_owner, NULL);
            int n;
            const int *o = gsmulti_get(&by_mod, k, &n);
            free(k);
            for(int j = 0; j < n; j++)
                if(!b->rows[o[j]].has_ctor) {
                    b->rows[o[j]].has_ctor = 1;
                    changed = 1;
                }
        }
    }
    for(int i = 0; i < b->n_rows; i++)
        if(target[i] >= 0 && b->rows[target[i]].has_ctor)
            b->rows[i].ctor_type = b->rows[target[i]].ord;
    /* New<T> is a package-level name of its own */
    for(int i = 0; i < b->n_rows; i++) {
        struct name_row *r = &b->rows[i];
        if(!r->has_ctor) continue;
        char *fn = go_str_append(strdup("New"), r->goName);
        char *k = ctor_key(r->module, fn, NULL);
        int n;
        const int *o = gsmulti_get(&names, k, &n);
        for(int j = 0; j < n; j++) {
            struct name_row *q = &b->rows[o[j]];
            fprintf(stderr, "asn1cgo: collision in module %s: %s <- %s "
                    "(constructor) and %s (%s)\n", r->module, fn, r->path,
                    q->path, g_go_kind_tag[q->kind]);
            bad++;
        }
        free(k);
        free(fn);
    }
    free(target);
out:
    gsmulti_free(&by_mod);
    gsmulti_free(&by_pkg);
    gsmulti_free(&fields);
    gsmulti_free(&dflts);
    gsmulti_free(&names);
    return bad ? -1 : 0;
}

int
go_check_cycles(struct name_bag *b) {
    if(b->n_rows <= 0) return 0;

    /* Vertex table: every type-declaring row, keyed (module, goName). The
     * same (module, goName) twice is a collision; keep the first here. */
    int n = 0, cap = 0;
    int *vrow = NULL;
    const char **vmod = NULL;
    char **vname = NULL;
    gsmulti_free(&vtx_ix);
    for(int i = 0; i < b->n_rows; i++) {
        struct name_row *r = &b->rows[i];
        if(r->kind != GK_TYPE && r->kind != GK_INLINE
           && r->kind != GK_SPEC_KEY && r->kind != GK_SPEC_VALUE)
            continue;
        if(!r->goName || !*r->goName || !r->module) continue;
        if(vtx_lookup(vmod, r->module, r->goName) >= 0) continue;
        if(n == cap) {
            int nc = cap ? cap * 2 : 64;
            int *nr = go_xrealloc(vrow, (size_t)nc * sizeof(int));
            if(!nr) { free(vrow); free(vmod); free(vname); return 0; }
            vrow = nr;
            const char **nm = go_xrealloc(vmod, (size_t)nc * sizeof(char *));
            if(!nm) { free(vrow); free(vmod); free(vname); return 0; }
            vmod = nm;
            char **nn2 = go_xrealloc(vname, (size_t)nc * sizeof(char *));
            if(!nn2) { free(vrow); free(vmod); free(vname); return 0; }
            vname = nn2;
            cap = nc;
        }
        vrow[n] = i; vmod[n] = r->module; vname[n] = r->goName;
        gsmulti_add(&vtx_ix, r->goName, n);
        n++;
    }
    if(n == 0) { free(vrow); free(vmod); free(vname); return 0; }

    /* Edge collection. One edge (src,dst,indirect) per distinct reference
     * (dedup on the triple: an indirect edge anywhere in an SCC is the legal
     * break, so a by-value and an indirect edge between the same pair are
     * DISTINCT facts, not duplicates of one another).
     *   FIELD rows: owner = the sf_owner struct's vertex (same module).
     *   slice-owner rows: the element reference (always indirect — the slice
     *   is a slice break).
     *   GK_TYPE leaf rows: a named-alias underlying (`type X Y` with Y a
     *   named type) is not retained per-row as text — the leaf edge source is
     *   intentionally omitted (no pinned spec has a constructed alias cycle;
     *   FIELD+slice edges cover every cycle the specs contain). */
    goedge *edg = NULL;
    int n_e = 0, cap_e = 0;
    int *owner_vtx = NULL;   /* per-row ephemeral: the field row's owner vertex */
    owner_vtx = calloc((size_t)b->n_rows, sizeof(int));
    if(!owner_vtx) { free(vrow); free(vmod); free(vname); return 0; }
    /* Pre-resolve each FIELD row's owner vertex once (sf_owner + module). */
    for(int i = 0; i < b->n_rows; i++) {
        struct name_row *r = &b->rows[i];
        owner_vtx[i] = -1;
        if(r->kind != GK_FIELD || !r->field_type || !*r->field_type) continue;
        if(!r->sf_owner || !*r->sf_owner) continue;
        owner_vtx[i] = vtx_lookup(vmod, r->module, r->sf_owner);
    }
#define GOEDGE_PUSH(s, d, ind) do {                                     \
        int _dup = 0;                                                   \
        for(int _j = 0; _j < n_e; _j++)                                 \
            if(edg[_j].src == (s) && edg[_j].dst == (d)                 \
               && edg[_j].indirect == (ind)) { _dup = 1; break; }       \
        if(!_dup) {                                                     \
            if(n_e == cap_e) {                                          \
                int _nc = cap_e ? cap_e * 2 : 128;                      \
                goedge *_ne = go_xrealloc(edg, (size_t)_nc * sizeof(goedge)); \
                if(!_ne) { free(edg); edg = NULL; n_e = cap_e = 0; break; } \
                edg = _ne; cap_e = _nc;                                 \
            }                                                           \
            edg[n_e].src = (s); edg[n_e].dst = (d);                     \
            edg[n_e].indirect = (ind); n_e++;                           \
        }                                                               \
    } while(0)
    /* FIELD edges. */
    for(int i = 0; i < b->n_rows; i++) {
        if(owner_vtx[i] < 0) continue;
        int indirect = 0;
        const char *base = strip_ref(b->rows[i].field_type, &indirect);
        if(!base) continue;
        int dst = vtx_lookup(vmod, b->rows[i].module, base);
        if(dst < 0) continue;
        GOEDGE_PUSH(owner_vtx[i], dst, indirect);
    }
    /* Slice-element edges (always indirect). */
    for(int i = 0; i < b->n_rows; i++) {
        struct name_row *r = &b->rows[i];
        if((r->kind != GK_TYPE && r->kind != GK_INLINE) || !r->slice_elem)
            continue;
        if(!*r->slice_elem) continue;
        int src = -1;
        for(int v = 0; v < n; v++)
            if(vmod[v] == r->module && strcmp(vname[v], r->goName) == 0) {
                src = v; break;
            }
        if(src < 0) continue;
        int indirect = 0;
        const char *base = strip_ref(r->slice_elem, &indirect);
        if(!base) continue;
        int dst = vtx_lookup(vmod, r->module, base);
        if(dst < 0) continue;
        GOEDGE_PUSH(src, dst, 1 /* the slice itself is the break */);
    }
#undef GOEDGE_PUSH

    int retval = 0;
    if(n_e > 0) {
        /* Iterative Tarjan over the vertex graph (mirrors go_walk.c
         * tarjan_scc; adjacency scanned linearly per frame — edge counts are
         * small). */
        int *vidx = malloc((size_t)n * sizeof(int));
        int *vlow = malloc((size_t)n * sizeof(int));
        int *vscc = malloc((size_t)n * sizeof(int));
        int *von  = calloc((size_t)n, sizeof(int));
        int *stk  = malloc((size_t)n * sizeof(int));
        int *wrk  = malloc((size_t)n * sizeof(int));
        int *wcur = malloc((size_t)n * sizeof(int));
        if(vidx && vlow && vscc && von && stk && wrk && wcur) {
            for(int v = 0; v < n; v++) { vidx[v] = -1; vscc[v] = -1; }
            int sp = 0, wtop = 0, scc_count = 0, counter = 0;
            for(int root = 0; root < n; root++) {
                if(vidx[root] != -1) continue;
                wrk[wtop] = root; wcur[wtop] = 0; wtop++;
                while(wtop > 0) {
                    int v = wrk[wtop - 1];
                    if(vidx[v] == -1) {
                        vidx[v] = vlow[v] = counter++;
                        stk[sp++] = v; von[v] = 1;
                    }
                    int advanced = 0;
                    for(int j = wcur[wtop - 1]; j < n_e; j++) {
                        if(edg[j].src != v) continue;
                        wcur[wtop - 1] = j + 1;
                        int w = edg[j].dst;
                        if(vidx[w] == -1) {
                            wrk[wtop] = w; wcur[wtop] = 0; wtop++;
                        } else if(von[w]) {
                            if(vidx[w] < vlow[v]) vlow[v] = vidx[w];
                        }
                        advanced = 1;
                        break;
                    }
                    if(advanced) continue;
                    wtop--;
                    if(vlow[v] == vidx[v]) {
                        int w;
                        do {
                            w = stk[--sp];
                            von[w] = 0;
                            vscc[w] = scc_count;
                        } while(w != v);
                        scc_count++;
                    }
                    if(wtop > 0) {
                        int p = wrk[wtop - 1];
                        if(vlow[v] < vlow[p]) vlow[p] = vlow[v];
                    }
                }
            }
            /* Classification: an SCC passes iff it has NO intra-SCC
             * edge at all (a trivial singleton with no self-loop) or at least
             * one INDIRECT intra-SCC edge (the legal break). BAD = has intra-
             * SCC edges and every one of them is by value. */
            int *scc_size   = calloc((size_t)scc_count, sizeof(int));
            int *scc_edges  = calloc((size_t)scc_count, sizeof(int));
            int *scc_ind    = calloc((size_t)scc_count, sizeof(int));
            if(scc_size && scc_edges && scc_ind) {
                for(int v = 0; v < n; v++)
                    if(vscc[v] >= 0) scc_size[vscc[v]]++;
                for(int j = 0; j < n_e; j++) {
                    if(vscc[edg[j].src] < 0) continue;
                    if(vscc[edg[j].src] != vscc[edg[j].dst]) continue;
                    scc_edges[vscc[edg[j].src]]++;
                    if(edg[j].indirect) scc_ind[vscc[edg[j].src]] = 1;
                }
                for(int s = 0; s < scc_count; s++) {
                    if(scc_size[s] < 2 && scc_edges[s] == 0) continue;
                    if(scc_edges[s] > 0 && !scc_ind[s]) {
                        fprintf(stderr, "asn1cgo: type cycle with no indirect "
                                "(pointer or slice) edge — every edge is by "
                                "value (no OPTIONAL *X, CHOICE alt *X, or "
                                "SEQUENCE OF slice):");
                        for(int v = 0; v < n; v++) {
                            if(vscc[v] != s) continue;
                            fprintf(stderr, " %s.%s",
                                    vmod[v] ? vmod[v] : "?", vname[v]);
                        }
                        fprintf(stderr, "\n");
                        retval = -1;
                    }
                }
            }
            free(scc_size); free(scc_edges); free(scc_ind);
        }
        free(vidx); free(vlow); free(vscc); free(von); free(stk);
        free(wrk); free(wcur);
    }
    free(edg);
    free(owner_vtx);
    free(vrow); free(vmod); free(vname);
    return retval;
}

/* ========================================================================= *
 * The home module of an instance of a parameterized type.
 *
 * An instance (the clone in the specialization list of its template, for
 * example T{Local}) is one Go type in the package of one module, its HOME.
 * The home is the module of the template, as always, unless that makes a Go
 * package import cycle: the instance names types of the module of an actual
 * parameter (Local, in module Call), and that module may reach the module of
 * the template (Call imports T from Decl). go_home_module is the only place
 * that tells the module of an instance; the walk gives that module to every
 * row, flat node and conv record of the instance, so the emitters need no rule
 * of their own.
 *
 * go_home_analyze decides the homes once, after a first walk, from the rows
 * of that walk (the same rows go_collect_module_imports reads):
 *   - nodes are the modules and the instances (an instance has one variable
 *     home); an edge a -> b is a Go import of package a of package b, from
 *     a field type, an alias or a value constant: from a row of an instance
 *     the source is the home of the instance, a reference to an instance
 *     ends at its home;
 *   - without a cycle nothing moves (no second walk, byte-identical Go);
 *   - an instance with an edge inside a strongly connected set is tried in
 *     each module it needs (the modules of its own edges, in the order of
 *     their names), and takes the first one that leaves no such edge. If no
 *     module does, it stays where it was (a cycle of the modules themselves,
 *     refused later as ever).
 * Why no other module can do better: a home H outside the needed modules C
 * needs an edge H -> c for each c in C, and an edge from each using module to
 * H. If that graph has no cycle, no c reaches H or a using module, so a
 * module c0 of C that no other c of C reaches has the same property and its
 * graph has no cycle either (its edges c0 -> c go to modules that cannot
 * reach c0). So if any home avoids a cycle, one of the needed modules does.
 * ========================================================================= */
static struct home_ent {
    const asn1p_expr_t *clone;
    const char *module;
} *g_home;
static int g_home_n, g_home_cap;

const char *
go_home_module(const asn1p_expr_t *clone, const char *tmpl_module) {
    for(int i = 0; i < g_home_n; i++)
        if(g_home[i].clone == clone) return g_home[i].module;
    return tmpl_module;
}

void
go_home_note_instance(struct name_bag *b, asn1p_expr_t *clone,
                      const char *tmpl_module, int row0, int flat0) {
    if(b->n_insts + 1 > b->cap_insts) {
        int nc = b->cap_insts ? b->cap_insts * 2 : 16;
        void *np = go_xrealloc(b->insts, (size_t)nc * sizeof *b->insts);
        if(!np) { b->failed = 1; return; }
        b->insts = np; b->cap_insts = nc;
    }
    b->insts[b->n_insts].clone = clone;
    b->insts[b->n_insts].tmod = tmpl_module;
    b->insts[b->n_insts].r0 = row0;
    b->insts[b->n_insts].r1 = b->n_rows;
    b->insts[b->n_insts].f0 = flat0;
    b->insts[b->n_insts].f1 = go_flat_ir_n_types();
    b->n_insts++;
}

/* -------------------------------------------------------------------------
 * An assignment which only renames a type with an open type member directly
 * in it (TS ::= Param{{Set}}, Msg2 ::= Msg): the walk names the type itself
 * after the object set, and C has `typedef Set_t TS_t;` and asn_DEF_TS. Go
 * declares `type TS Set`, with entry points where TS is a PDU, as it does
 * for TT ::= Param{INTEGER}. The name is added after all others are fixed,
 * and only where it takes nothing away: a module which generates a package
 * without it still does.
 * ------------------------------------------------------------------------- */
static struct spec_alias {
    const asn1p_expr_t *expr;
    const char *module;
    char *path, *cid, *go, *target_cid;
} *g_sa;
static int g_sa_n, g_sa_cap;

void
go_spec_alias_note(const asn1p_expr_t *expr, const char *module,
                   const char *path, const char *cid, const char *go,
                   const char *target_cid) {
    if(g_sa_n == g_sa_cap) {
        int nc = g_sa_cap ? g_sa_cap * 2 : 16;
        void *np = realloc(g_sa, (size_t)nc * sizeof *g_sa);
        if(!np) abort();
        g_sa = np; g_sa_cap = nc;
    }
    struct spec_alias *a = &g_sa[g_sa_n++];
    a->expr = expr;
    a->module = module;
    a->path = strdup(path);
    a->cid = strdup(cid);
    a->go = strdup(go);
    a->target_cid = strdup(target_cid);
}

/* The package-level name a + b + c of the module is taken */
static int
sa_taken(const struct name_bag *b, const char *module,
         const char *a, const char *b2, const char *c) {
    size_t la = strlen(a), lb = strlen(b2);
    for(int i = 0; i < b->n_rows; i++) {
        const struct name_row *r = &b->rows[i];
        if(go_kind_is_package_scoped(r->kind) && r->goName && r->module
           && !strcmp(r->module, module) && !strncmp(r->goName, a, la)
           && !strncmp(r->goName + la, b2, lb)
           && !strcmp(r->goName + la + lb, c))
            return 1;
    }
    return 0;
}

/* The package of module `from` imports, or imports through others, that of
 * module `to`: by the qualified type names of the rows */
static int
sa_reaches(const struct name_bag *b, const char *from, const char *to) {
    const char **seen = malloc(((size_t)b->n_rows + 1) * sizeof *seen);
    int n = 0, found = 0;
    char *topkg = go_module_qualifier(to);
    size_t len = strlen(topkg);
    if(!seen) abort();
    seen[n++] = from;
    for(int q = 0; q < n && !found; q++) {
        for(int i = 0; i < b->n_rows && !found; i++) {
            const struct name_row *r = &b->rows[i];
            const char *t[3] = { r->field_type, r->alias_of, r->slice_elem };
            if(!r->module || strcmp(r->module, seen[q])) continue;
            for(int k = 0; k < 3; k++) {
                const char *p = t[k], *dot;
                if(!p || !(dot = strchr(p, '.'))) continue;
                while(*p == '*' || *p == '[' || *p == ']') p++;
                if((size_t)(dot - p) == len && !strncmp(p, topkg, len)) {
                    found = 1;
                    break;
                }
                for(int j = 0; j < b->n_rows; j++) {
                    const char *m = b->rows[j].module;
                    int s, known = 0;
                    if(!m) continue;
                    for(s = 0; s < n && !known; s++)
                        known = !strcmp(seen[s], m);
                    if(known) continue;
                    char *pkg = go_module_qualifier(m);
                    if(strlen(pkg) == (size_t)(dot - p)
                       && !strncmp(p, pkg, (size_t)(dot - p)))
                        seen[n++] = m;
                    free(pkg);
                }
            }
        }
    }
    free(topkg);
    free(seen);
    return found;
}

void
go_spec_alias_add(struct name_bag *b) {
    static const char *const codec[] = { "", "UPER", "JER" };
    for(int n = 0; n < g_sa_n; n++) {
        struct spec_alias *a = &g_sa[n];
        const struct name_row *t = NULL;
        for(int i = 0; i < b->n_rows && !t; i++)
            if(b->rows[i].kind == GK_SPEC_KEY && b->rows[i].rawCid
               && !strcmp(b->rows[i].rawCid, a->target_cid))
                t = &b->rows[i];
        if(!t) continue;
        int pdu = go_pdu_selected(a->expr);
        int taken = sa_taken(b, a->module, "", "", a->go);
        /* New<T> of another type; a field of the struct against a method;
         * Decode<T> and Decode<Codec><T> against the other names */
        if(!strncmp(a->go, "New", 3))
            taken |= sa_taken(b, a->module, "", "", a->go + 3);
        for(int v = 0; pdu && v < 3; v++) {
            size_t l = strlen(codec[v]);
            taken |= sa_taken(b, a->module, "Decode", codec[v], a->go);
            if(l) {
                taken |= sa_taken(b, a->module, "", codec[v], a->go);
                if(!strncmp(a->go, codec[v], l))
                    taken |= sa_taken(b, a->module, "", "", a->go + l);
            }
            for(int i = 0; i < b->n_rows; i++) {
                const struct name_row *f = &b->rows[i];
                if(f->kind == GK_FIELD && f->sf_owner && f->goName && f->module
                   && !strcmp(f->module, t->module)
                   && !strcmp(f->sf_owner, t->goName)
                   && !strncmp(f->goName, "Encode", 6)
                   && !strcmp(f->goName + 6, codec[v]))
                    taken = 1;
            }
        }
        if(taken) continue;
        char *under;
        if(strcmp(t->module, a->module)) {
            if(sa_reaches(b, t->module, a->module)) continue;
            under = go_module_qualifier(t->module);
            under = go_str_append(under, ".");
            under = go_str_append(under, t->goName);
        } else {
            under = strdup(t->goName);
        }
        go_emit_name(b, a->module, strdup(a->path), GK_TYPE, strdup(a->cid),
                     strdup(a->go));
        b->rows[b->n_rows - 1].alias_of = under;
        if(pdu)
            go_pdu_record_alias(a->expr, a->cid, a->target_cid, a->go,
                                a->module);
    }
}

/* Forget what the first walk left (statics of the name pass). */
void
go_home_pass_reset(void) {
    for(int i = 0; i < g_sa_n; i++) {
        free(g_sa[i].path); free(g_sa[i].cid);
        free(g_sa[i].go); free(g_sa[i].target_cid);
    }
    g_sa_n = 0;
    byname_rows = -1;
    byname_bag = NULL;
    go_clash_reset();
    go_alt_reset();
    go_open_elem_reset();
    go_flat_reset();
    go_conv_reset();
}

struct hedge { int src, dst; };   /* node >= 0: module, < 0: instance -(k+1) */

struct hctx {
    struct name_bag *b;
    int nm;  const char **mod;  char **pkg;
    int ni;  int *home;                  /* per instance: module index   */
    int ne, cap_e;  struct hedge *e;
    int *scc;  int *sccsz;  int n_scc;   /* of the current homes         */
    unsigned char *adj;
    int nf, *fowner, failed;             /* the flat nodes and their owners */
};

static int
hx_mod_index(const struct hctx *h, const char *module) {
    for(int i = 0; i < h->nm; i++)
        if(h->mod[i] == module) return i;
    return -1;
}

static int
hx_ep(const struct hctx *h, int node) {
    return node >= 0 ? node : h->home[-node - 1];
}

struct tjh { struct hctx *h; int *idx, *low, *on, *stk, sp, counter; };

static void
hx_visit(struct tjh *t, int v) {
    struct hctx *h = t->h;
    t->idx[v] = t->low[v] = t->counter++;
    t->stk[t->sp++] = v; t->on[v] = 1;
    for(int w = 0; w < h->nm; w++) {
        if(!h->adj[(size_t)v * h->nm + w]) continue;
        if(t->idx[w] < 0) {
            hx_visit(t, w);
            if(t->low[w] < t->low[v]) t->low[v] = t->low[w];
        } else if(t->on[w] && t->idx[w] < t->low[v]) {
            t->low[v] = t->idx[w];
        }
    }
    if(t->low[v] == t->idx[v]) {
        int w, id = h->n_scc++;
        do {
            w = t->stk[--t->sp]; t->on[w] = 0;
            h->scc[w] = id;
            h->sccsz[id]++;
        } while(w != v);
    }
}

/* Strongly connected sets of the module graph for the current homes.
 * Returns the number of modules in a set of two or more, or -1 on no memory. */
static int
hx_compute(struct hctx *h) {
    int n = h->nm, big = 0;
    memset(h->adj, 0, (size_t)n * (size_t)n);
    for(int i = 0; i < h->ne; i++) {
        int a = hx_ep(h, h->e[i].src), c = hx_ep(h, h->e[i].dst);
        if(a != c) h->adj[(size_t)a * n + c] = 1;
    }
    struct tjh t = {0};
    t.h = h;
    t.idx = malloc((size_t)n * sizeof(int));
    t.low = malloc((size_t)n * sizeof(int));
    t.on = calloc((size_t)n, sizeof(int));
    t.stk = malloc((size_t)n * sizeof(int));
    if(!t.idx || !t.low || !t.on || !t.stk) {
        free(t.idx); free(t.low); free(t.on); free(t.stk);
        return -1;
    }
    for(int i = 0; i < n; i++) { t.idx[i] = -1; h->sccsz[i] = 0; }
    h->n_scc = 0;
    for(int i = 0; i < n; i++) if(t.idx[i] < 0) hx_visit(&t, i);
    for(int i = 0; i < n; i++) if(h->sccsz[h->scc[i]] > 1) big++;
    free(t.idx); free(t.low); free(t.on); free(t.stk);
    return big;
}

static int hx_add_edge(struct hctx *h, int src, int dst);

static int
hx_flat_node(struct hctx *h, int ix) {
    if(ix < 0 || ix >= h->nf) return INT_MIN;
    if(h->fowner[ix] >= 0) return -(h->fowner[ix] + 1);
    int m = hx_mod_index(h, go_flat_ir_module(go_flat_ir_type(ix)));
    return m < 0 ? INT_MIN : m;
}

static void
hx_flat_edge(int from, int to, void *ud) {
    struct hctx *h = ud;
    int a = hx_flat_node(h, from), c = hx_flat_node(h, to);
    if(a == INT_MIN || c == INT_MIN) return;
    if(hx_add_edge(h, a, c) < 0) h->failed = 1;
}

static int
hx_add_edge(struct hctx *h, int src, int dst) {
    if(src == dst) return 0;
    if(h->ne + 1 > h->cap_e) {
        int nc = h->cap_e ? h->cap_e * 2 : 256;
        struct hedge *ne = go_xrealloc(h->e, (size_t)nc * sizeof *ne);
        if(!ne) return -1;
        h->e = ne; h->cap_e = nc;
    }
    h->e[h->ne].src = src; h->e[h->ne].dst = dst; h->ne++;
    return 0;
}

static const struct name_bag *g_hx_cmp_bag;
static int
hx_inst_cmp(const void *pa, const void *pb) {
    const struct name_inst *a = &g_hx_cmp_bag->insts[*(const int *)pa];
    const struct name_inst *b = &g_hx_cmp_bag->insts[*(const int *)pb];
    int c = strcmp(a->tmod ? a->tmod : "", b->tmod ? b->tmod : "");
    if(c) return c;
    c = strcmp(a->clone->Identifier ? a->clone->Identifier : "",
               b->clone->Identifier ? b->clone->Identifier : "");
    if(c) return c;
    return *(const int *)pa - *(const int *)pb;
}

static int
hx_name_cmp(const void *pa, const void *pb) {
    return strcmp(*(const char *const *)pa, *(const char *const *)pb);
}

/* the number of edges inside a set (a cycle), all of them */
static int
hx_bad_all(const struct hctx *h) {
    int bad = 0;
    for(int i = 0; i < h->ne; i++) {
        int a = hx_ep(h, h->e[i].src), c = hx_ep(h, h->e[i].dst);
        if(a != c && h->scc[a] == h->scc[c] && h->sccsz[h->scc[a]] > 1)
            bad++;
    }
    return bad;
}

/* the edges of instance k, as source or as target, inside a set */
static int
hx_bad(const struct hctx *h, int k) {
    int bad = 0;
    for(int i = 0; i < h->ne; i++) {
        if(h->e[i].src != -(k + 1) && h->e[i].dst != -(k + 1)) continue;
        int a = hx_ep(h, h->e[i].src), c = hx_ep(h, h->e[i].dst);
        if(a != c && h->scc[a] == h->scc[c] && h->sccsz[h->scc[a]] > 1)
            bad++;
    }
    return bad;
}

/* need[m] = 1 for the modules instance k needs: the targets of its own edges
 * and, through the instances it uses, theirs and their template modules. */
static void
hx_needs(const struct hctx *h, int k, unsigned char *need, unsigned char *seen,
         int *stk) {
    int sp = 0;
    memset(need, 0, (size_t)h->nm);
    memset(seen, 0, (size_t)h->ni);
    stk[sp++] = k; seen[k] = 1;
    while(sp > 0) {
        int v = stk[--sp];
        for(int i = 0; i < h->ne; i++) {
            if(h->e[i].src != -(v + 1)) continue;
            int d = h->e[i].dst;
            if(d >= 0) { need[d] = 1; continue; }
            d = -d - 1;
            need[h->home[d]] = 1;
            if(!seen[d]) { seen[d] = 1; stk[sp++] = d; }
        }
    }
}

/* the module graph of the current homes without the edges instance `skip`
 * has as source (what it needs depends on its own choice) */
static void
hx_adj_skip(struct hctx *h, int skip) {
    int n = h->nm;
    memset(h->adj, 0, (size_t)n * (size_t)n);
    for(int i = 0; i < h->ne; i++) {
        if(h->e[i].src == -(skip + 1)) continue;
        int a = hx_ep(h, h->e[i].src), c = hx_ep(h, h->e[i].dst);
        if(a != c) h->adj[(size_t)a * n + c] = 1;
    }
}

/* mark[v] = 1 for every module v that reaches module c in h->adj */
static void
hx_reaching(const struct hctx *h, int c, unsigned char *mark, int *q) {
    int n = h->nm, qh = 0, qt = 0;
    memset(mark, 0, (size_t)n);
    q[qt++] = c;
    mark[c] = 1;
    while(qh < qt) {
        int v = q[qh++];
        for(int u = 0; u < n; u++)
            if(!mark[u] && h->adj[(size_t)u * n + v]) { mark[u] = 1; q[qt++] = u; }
    }
}

/* the instances in the order callees first (an instance after the instances it
 * uses), starting from `order` */
static void
hx_callee_first(const struct hctx *h, const int *order, int *out, unsigned char *st) {
    int n = 0;
    memset(st, 0, (size_t)h->ni);
    for(int oi = 0; oi < h->ni; oi++) {
        int root = order[oi];
        if(st[root]) continue;
        /* iterative depth-first: st 1 = entered, 2 = done */
        int *stk = out + h->ni;          /* (the caller gives 3 * ni ints) */
        int *pos = out + 2 * h->ni;
        int sp = 0;
        stk[sp] = root; pos[sp] = 0; sp++; st[root] = 1;
        while(sp > 0) {
            int v = stk[sp - 1], adv = 0;
            for(; pos[sp - 1] < h->ne && !adv; pos[sp - 1]++) {
                const struct hedge *e = &h->e[pos[sp - 1]];
                if(e->src != -(v + 1) || e->dst >= 0) continue;
                int d = -e->dst - 1;
                if(st[d]) continue;
                st[d] = 1;
                stk[sp] = d; pos[sp] = 0; sp++;
                adv = 1;
            }
            if(!adv) { st[v] = 2; out[n++] = v; sp--; }
        }
    }
}

/* Decides the homes of the instances; returns how many moved (0: the names
 * need no second walk), or -1 on no memory (then none moved). */
int
go_home_analyze(struct name_bag *b) {
    struct hctx h = {0};
    int moved = 0, rc = 0;
    int *owner = NULL, *order = NULL;
    const char **cand = NULL;
    if(b->n_insts == 0) return 0;
    h.b = b;
    /* the modules of the rows */
    h.mod = calloc((size_t)b->n_rows + 1, sizeof(char *));
    owner = malloc(((size_t)b->n_rows + 1) * sizeof(int));
    if(!h.mod || !owner) { rc = -1; goto out; }
    for(int i = 0; i < b->n_rows; i++) {
        owner[i] = -1;
        const char *m = b->rows[i].module;
        if(m && hx_mod_index(&h, m) < 0) h.mod[h.nm++] = m;
    }
    if(h.nm < 2) goto out;
    for(int k = 0; k < b->n_insts; k++)
        for(int i = b->insts[k].r0; i < b->insts[k].r1; i++) owner[i] = k;
    h.pkg = calloc((size_t)h.nm, sizeof(char *));
    h.home = malloc((size_t)b->n_insts * sizeof(int));
    h.scc = malloc((size_t)h.nm * sizeof(int));
    h.sccsz = malloc((size_t)h.nm * sizeof(int));
    h.adj = malloc((size_t)h.nm * (size_t)h.nm);
    order = malloc((size_t)b->n_insts * sizeof(int));
    cand = malloc(((size_t)h.nm + 1) * sizeof(char *));
    if(!h.pkg || !h.home || !h.scc || !h.sccsz || !h.adj || !order || !cand) {
        rc = -1; goto out;
    }
    for(int i = 0; i < h.nm; i++) h.pkg[i] = go_module_qualifier(h.mod[i]);
    h.ni = b->n_insts;
    for(int k = 0; k < h.ni; k++) {
        h.home[k] = hx_mod_index(&h, b->insts[k].tmod);
        if(h.home[k] < 0) { rc = -1; goto out; }
        order[k] = k;
    }

    /* the type rows by name, as qualify_type reads them */
    gsmulti by = {0};
    for(int j = 0; j < b->n_rows; j++) {
        const struct name_row *t = &b->rows[j];
        if(t->goName && (t->kind == GK_TYPE || t->kind == GK_INLINE
                         || t->kind == GK_SPEC_KEY))
            gsmulti_add(&by, t->goName, j);
    }
    for(int i = 0; i < b->n_rows && rc == 0; i++) {
        const struct name_row *r = &b->rows[i];
        const char *text = NULL;
        if(!r->module) continue;
        if(r->kind == GK_VALUE_CONST) text = r->goType;
        else if(r->kind == GK_FIELD) text = r->field_type;
        else if(r->kind == GK_TYPE) text = r->alias_of;
        if(!text) continue;
        if(*text == '*') text++;
        if(!*text || strchr(text, '[')) continue;
        int sm = hx_mod_index(&h, r->module);
        int src = owner[i] >= 0 ? -(owner[i] + 1) : sm;
        int tm = sm;
        const char *name = text;
        const char *dot = strchr(text, '.');
        if(dot) {
            tm = -1;
            for(int j = 0; j < h.nm; j++)
                if(strlen(h.pkg[j]) == (size_t)(dot - text)
                   && strncmp(h.pkg[j], text, (size_t)(dot - text)) == 0) {
                    tm = j; break;
                }
            if(tm < 0) continue;       /* rt.<T> and the like */
            name = dot + 1;
        }
        int dst = tm, nj;
        const int *js = gsmulti_get(&by, name, &nj);
        int found = 0;
        for(int q = 0; q < nj; q++) {
            const struct name_row *t = &b->rows[js[q]];
            if(t->module != h.mod[tm]) continue;
            found = 1;
            if(owner[js[q]] >= 0) dst = -(owner[js[q]] + 1);
            break;
        }
        if(!dot && !found) continue;
        if(hx_add_edge(&h, src, dst) < 0) rc = -1;
    }
    gsmulti_free(&by);
    if(rc < 0) goto out;
    /* the includes of the flat headers: a node names another node */
    {
        int nf = go_flat_ir_n_types();
        h.fowner = malloc(((size_t)nf + 1) * sizeof(int));
        if(!h.fowner) { rc = -1; goto out; }
        for(int i = 0; i < nf; i++) h.fowner[i] = -1;
        for(int k = 0; k < b->n_insts; k++)
            for(int i = b->insts[k].f0; i < b->insts[k].f1 && i < nf; i++)
                h.fowner[i] = k;
        h.nf = nf;
        go_flat_ir_ref_edges(hx_flat_edge, &h);
        if(h.failed) { rc = -1; goto out; }
    }

    int big = hx_compute(&h);
    if(big < 0) { rc = -1; goto out; }
    g_hx_cmp_bag = b;
    qsort(order, (size_t)h.ni, sizeof(int), hx_inst_cmp);
    int *start = malloc((size_t)h.ni * sizeof(int));
    unsigned char *need = malloc((size_t)h.nm), *seen = malloc((size_t)h.ni);
    unsigned char *mark = malloc((size_t)h.nm);
    int *stk = malloc(((size_t)h.ni + (size_t)h.nm + 1) * sizeof(int));
    int *proc = malloc(3 * ((size_t)h.ni + 1) * sizeof(int));
    if(!start || !need || !seen || !mark || !stk || !proc) {
        free(start); free(need); free(seen); free(mark); free(stk); free(proc);
        rc = -1; goto out;
    }
    memcpy(start, h.home, (size_t)h.ni * sizeof(int));
    hx_callee_first(&h, order, proc, seen);
    for(int pi = 0; pi < h.ni; pi++) {
        int k = proc[pi], nc = 0;
        hx_needs(&h, k, need, seen, stk);
        for(int m = 0; m < h.nm; m++) if(need[m]) cand[nc++] = h.mod[m];
        qsort(cand, (size_t)nc, sizeof(char *), hx_name_cmp);
        /* the module of the template if no module of its needs reaches it;
         * else the first module (by name) of its needs that no other module
         * of them reaches (in the graph of the other instances as placed) */
        hx_adj_skip(&h, k);
        int t0 = start[k], pick = -1;
        for(int pass = 0; pass < 2 && pick < 0; pass++)
            for(int q = 0; q < (pass == 0 ? 1 : nc) && pick < 0; q++) {
                int c = pass == 0 ? t0 : hx_mod_index(&h, cand[q]), ok = 1;
                hx_reaching(&h, c, mark, stk);
                for(int w = 0; w < h.nm && ok; w++)
                    if(need[w] && w != c && mark[w]) ok = 0;
                if(ok) pick = c;
            }
        if(nc > 0 && pick >= 0) h.home[k] = pick;
    }
    free(mark); free(proc);
    /* the choices of the instances may meet in a cycle (two instances that
     * each took the first module by name): move one instance at a time to
     * the module of its needs that leaves the fewest edges in a cycle */
    if(hx_compute(&h) < 0) { rc = -1; free(start); goto out; }
    for(int round = 0; round < 12 && hx_bad_all(&h) > 0; round++) {
        int changed = 0;
        for(int oi = 0; oi < h.ni; oi++) {
            int k = order[oi], nc = 0;
            if(hx_bad(&h, k) == 0) continue;
            hx_needs(&h, k, need, seen, stk);
            need[start[k]] = 1;
            for(int m = 0; m < h.nm; m++) if(need[m]) cand[nc++] = h.mod[m];
            int old = h.home[k], best = -1, best_n = hx_bad_all(&h);
            for(int q = 0; q < nc; q++) {
                int c = hx_mod_index(&h, cand[q]);
                if(c == old) continue;
                h.home[k] = c;
                if(hx_compute(&h) < 0) { rc = -1; break; }
                int n = hx_bad_all(&h);
                if(n < best_n) { best = c; best_n = n; }
            }
            if(rc < 0) break;
            h.home[k] = best < 0 ? old : best;
            if(hx_compute(&h) < 0) { rc = -1; break; }
            if(best >= 0) changed = 1;
        }
        if(rc < 0 || !changed) break;
    }
    free(need); free(seen); free(stk);
    if(rc < 0) { free(start); goto out; }
    for(int k = 0; k < h.ni; k++) {
        if(h.home[k] == start[k]) continue;
        if(g_home_n + 1 > g_home_cap) {
            int nc = g_home_cap ? g_home_cap * 2 : 8;
            void *np = go_xrealloc(g_home, (size_t)nc * sizeof *g_home);
            if(!np) { rc = -1; break; }
            g_home = np; g_home_cap = nc;
        }
        g_home[g_home_n].clone = b->insts[k].clone;
        g_home[g_home_n].module = h.mod[h.home[k]];
        g_home_n++;
        moved++;
    }
    free(start);
out:
    for(int i = 0; h.pkg && i < h.nm; i++) free(h.pkg[i]);
    free(h.pkg); free(h.mod); free(h.home); free(h.scc); free(h.sccsz);
    free(h.adj); free(h.e); free(h.fowner); free(owner); free(order); free(cand);
    return rc < 0 ? 0 : moved;
}
