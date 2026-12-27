/*
 * go_backend.c — entry point of the Go backend.
 *
 * The driver (asn1c/asn1c.c) dispatches to asn1cgo_generate() as an
 * in-process sibling of the C backend, on the same parsed and fixed asn1p_t
 * AST, after the C backend (asn1_compile) has run. The driver maps a non-zero
 * return here to a non-zero process exit.
 *
 * The Go backend runs the classification walk (go_walk_asts) as a support
 * gate, then — when `-Fgo=<dir>` is in effect — resolves every Go name and
 * emits the package skeleton (go_generate in go_names.c). A clean walk with an
 * empty go_outdir returns 0 silently (name/dump paths may still run inside
 * go_generate via ASN1CGO_DUMP_NAMES, but no files are written). Any
 * classification failure, name collision, or invalid go_outdir returns -1; the
 * driver maps a non-zero return to EX_SOFTWARE (exit 70).
 */
#include <stdio.h>             /* size_t/NULL transitively (asn1 headers need them) */
#include <asn1parser.h>         /* asn1p_t */
#include <asn1compiler.h>       /* enum asn1c_flags */
#include "go_constructs.h"      /* go_walk_asts */

/*
 * The Go backend splits into two passes, both run after the support gate
 * (go_walk_asts):
 *   - go_generate  (go_names.c): resolve every Go name, write the name dump
 *     (ASN1CGO_DUMP_NAMES), then call go_emit_files on a clean pass. This is
 *     the entry that turns `-Fgo=<dir>` into output on disk, and the entry that
 *     serves a dump-only run.
 * go_emit_files is, in turn, declared extern inside go_names.c (flat surface,
 * no header churn — same style as the driver's own asn1cgo_generate extern).
 */
extern int go_generate(asn1p_t *, const char *, enum asn1c_flags);

/*
 * Declared extern in asn1c/asn1c.c (the driver). asn1compiler.h is not modified
 * to declare this, so this TU carries its own forward declaration; it matches
 * the driver declaration exactly.
 */
extern int asn1cgo_generate(asn1p_t *asn, const char *go_outdir,
                            enum asn1c_flags flags,
                            const char *skeletons_dir, const char *destdir);
/* go_entry.c: record the driver's -S / -D (env vars stay as overrides). */
extern int go_entry_set_dirs(const char *skeletons_dir, const char *destdir);

extern int go_check_outdir(const char *go_outdir);
extern int go_outdir_probe(const char *go_outdir);
extern int asn1cgo_preflight(asn1p_t *asn, const char *go_outdir,
                             const char *skeletons_dir,
                             enum asn1c_flags flags);
/* go_names.c: the driver's flags, needed by the walk (-fwide-types decides
 * what a DEFAULT REAL and a REAL member are) */
extern void go_names_set_flags(enum asn1c_flags flags);

/* Set once the construct walk has passed in asn1cgo_preflight, so
 * asn1cgo_generate does not repeat it (and its diagnostics). */
static int g_walk_done;

/*
 * Pre-flight: every Go-pass reject that does not depend on what the C pass
 * stamps. Run by the driver BEFORE asn1_compile so a reject leaves -D
 * untouched. The walk reads only expr_type/meta_type/Identifier/reference/
 * members/_lineno/specializations and marker.flags bit 0x08 (DEFAULT-only);
 * the C pass only ORs/clears EM_INDIRECT|EM_OMITABLE|EM_UNRECURSE
 * (0x01|0x02|0x10) and sets _mark, so none of it is visible to the walk.
 * The name pass (cycle check, pointer placement) reads EM_INDIRECT /
 * EM_UNRECURSE and so cannot run here.
 */
int
asn1cgo_preflight(asn1p_t *asn, const char *go_outdir,
                  const char *skeletons_dir, enum asn1c_flags flags) {
    go_names_set_flags(flags);
    if(go_check_outdir(go_outdir) != 0) return -1;
    if(go_check_file_case(asn, skeletons_dir) != 0) return -1;
    asn1c_open_types_of_defined_types(asn, flags);
    if(go_walk_asts(asn)) return -1;
    if(go_outdir && *go_outdir && go_outdir_probe(go_outdir) != 0) return -1;
    g_walk_done = 1;
    return 0;
}

int
asn1cgo_generate(asn1p_t *asn, const char *go_outdir, enum asn1c_flags flags,
                 const char *skeletons_dir, const char *destdir) {
    if(go_entry_set_dirs(skeletons_dir, destdir) != 0) return -1;
    asn1c_open_types_of_defined_types(asn, flags);
    /* Support gate first: any off-table construct is a hard error before the
     * Go side touches the disk. */
    if(!g_walk_done && go_walk_asts(asn)) return -1;
    if(go_builtin_types(asn) != 0) return -1;
    /* the C output, which has these types, is written */
    {
        asn1p_module_t *mod;
        asn1p_expr_t *expr;
        TQ_FOR(mod, &(asn->modules), mod_next) {
            TQ_FOR(expr, &(mod->members), next) {
                int i;
                if(asn1c_is_open_type_alias(expr)) expr->_mark |= TM_STD_UNUSED;
                /* "Val{C} ::= C.&Type": the alias is an instance */
                for(i = 0; expr->lhs_params && expr->spec_index == -1
                    && i < expr->specializations.pspecs_count; i++) {
                    asn1p_expr_t *c = expr->specializations.pspec[i].my_clone;
                    if(c && asn1c_is_open_type_alias(c))
                        c->_mark |= TM_STD_UNUSED;
                }
            }
        }
    }
    go_resolve_classfield_types(asn);
    /* go_generate is the name pass: it resolves every Go name, writes the name
     * dump when ASN1CGO_DUMP_NAMES names a file, and writes the package skeleton
     * when go_outdir is non-empty. The driver dispatches here only when -Fgo is
     * in effect (go_outdir != NULL), so a name/dump run always carries a -Fgo
     * dir (the dump rides -Fgo; no driver-level env gate this step). */
    if(go_outdir)
        if(go_generate(asn, go_outdir, flags) != 0)
            return -1;          /* -> driver EX_SOFTWARE (70) */
    return 0;
}
