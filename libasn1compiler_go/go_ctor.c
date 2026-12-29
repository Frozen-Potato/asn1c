/*
 * go_ctor.c — one IE constructor per IOC row.
 *
 * Emitted into <go_outdir>/<X's module pkg>/constructors.go, one function
 * per row of every id-dispatch PROTOCOL-IES object set (procedure-dispatch envelope rows carry
 * no &Value alt payload and get none):
 *
 *   func New<GoName(X)><A>(v T) GoName(X) {
 *       return GoName(X){
 *           Id:          <id value-const goName>,
 *           Criticality: <Criticality enum const goName>,
 *           Value: GoName(X)Value{
 *               Present: GoName(X)ValuePr<A>,
 *               A:       &v,
 *           },
 *       }
 *   }
 *
 * Names are NOT derived here: every identifier is looked up from the
 * already-computed name rows (the same rows types.go prints — the dump's
 * goName column) or the recorded IOC facts (go_ioc.c: id/criticality as
 * numeric values, plus each column's GOVERNING declared type). The name
 * surfaces used:
 *   X's goName  — the spec-key row whose rawCid == the run-prefixed
 *                 <X_cid> (go_emit_spec's GK_SPEC_KEY row)
 *   A           — the value-union alt FIELD row under <X>.Value.<alt>
 *                 (goName; alt naming, same token as the Pr const)
 *   T           — that field row's field_type minus the pointer star
 *                 (the alt payload type, a named type)
 *   Id const    — the value-const row whose intval == the IOC row's id
 *                 AND whose goType == the id column's governing declared
 *                 type (the row's id_gov fact — e.g. ProtocolIEID;
 *                 never a name shape)
 *   Criticality — the ENUM const whose intval == the row's criticality
 *                 AND whose goType == the criticality column's governing
 *                 type (row's crit_gov), when the class HAS a criticality
 *                 column; a class without one (crit_gov NULL) emits
 *                 constructors WITHOUT the field — that shape is
 *                 supported, not an error
 *
 * Collision rule: two rows minting the same constructor name
 * in one module fails the generator with the standard diagnostic.
 *
 * Which modules: conv_ioc rows with is_envelope == 0 only, attributed to
 * X's module via the spec-key row's module (placement rule — the row table
 * key cid is prefix-stripped; the row lookup finds the module directly).
 */
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "asn1c_internal.h"     /* asn1c_prefix (the per-spec prefix rule) */
#include "asn1c_misc.h"

#include "go_conv.h"
#include "go_conv_internal.h"
/* The name-row surface (go_names.c: the same read-only view go_glue.c
 * uses; rows are WALK order here, dump order after the qsort — both are
 * complete by emit time), module pkg dir + import-path head. */
#include "go_rows.h"

/* path join under go_outdir (go_names.c's mkpath/join are private; local
 * copies keep this TU flat). */
static char *
join_path(const char *a, const char *b) {
    size_t la = strlen(a), lb = strlen(b);
    char *r = malloc(la + lb + 2);
    if(!r) return NULL;
    memcpy(r, a, la);
    r[la] = '/';
    memcpy(r + la + 1, b, lb + 1);
    return r;
}

/* strip the run prefix off a rawCid for table matching against the
 * prefix-stripped conv spec_cid tokens. */
static const char *
unprefixed(const char *cid) {
    const char *pfx = asn1c_prefix();
    if(cid && pfx && *pfx && strncmp(cid, pfx, strlen(pfx)) == 0)
        return cid + strlen(pfx);
    return cid ? cid : "";
}

/* "<name>:" followed by spaces up to column `width` (at least one). */
static char *
key_pad(const char *name, int width) {
    size_t n = strlen(name) + 1;
    size_t w = (size_t)width > n + 1 ? (size_t)width : n + 1;
    char *k = malloc(w + 1);
    if(!k) return NULL;
    memset(k, ' ', w);
    memcpy(k, name, n - 1);
    k[n - 1] = ':';
    k[w] = '\0';
    return k;
}

/* ---- one constructor's material ------------------------------------------ */

typedef struct {
    char *fn;          /* New<X><A> */
    char *x_go;        /* GoName(X) */
    char *module;      /* X's module (the spec-key row's module) */
    char *id_const;    /* value-const goName */
    char *crit_const;  /* Criticality const goName (NULL: class has none) */
    char *id_ref;      /* id const as referenced from X's pkg (qualified if foreign) */
    char *crit_ref;    /* criticality const as referenced (qualified iff foreign) */
    char *present;     /* GoName(X)ValuePr<A> goName */
    char *alt_field;   /* A (union field goName) */
    char *alt_type;    /* T (payload type, star stripped) */
    int null_alt;      /* TYPE NULL: no payload, the ctor takes no value */
    int64_t id;         /* the IOC row's id (wire value, documentation) */
    int64_t crit;       /* the IOC row's criticality (-1 = class has none) */
    const char *crit_lit; /* its Go literal, if no constant is named */
    char *id_key;      /* "<Go id field>:" padded for the literal */
    char *crit_key;    /* "<Go criticality field>:" padded; NULL = none */
    int has_ctor;      /* X has New<X>(): the constructors start from it, so
                        * the DEFAULT members and the members whose type has a
                        * constructor are set as the plain struct's are */
    const char *id_go, *crit_go;   /* the Go field names of the id and the
                                    * criticality (crit_go NULL = none) */
    const char *val_amp;  /* "&" when the open type member is OPTIONAL (a
                           * pointer field), else "" */
} ctor_info;

static void
ctor_free(ctor_info *c) {
    free(c->fn); free(c->x_go); free(c->module);
    free(c->id_const); free(c->id_ref);
    free(c->crit_const); free(c->crit_ref); free(c->present);
    free(c->alt_field); free(c->alt_type);
    free(c->id_key); free(c->crit_key);
}

/* Do two constructors of one name have the same body? */
static int
ctor_same(const ctor_info *a, const ctor_info *b) {
    return strcmp(a->x_go, b->x_go) == 0 && strcmp(a->id_ref, b->id_ref) == 0
        && strcmp(a->crit_ref ? a->crit_ref : "",
                  b->crit_ref ? b->crit_ref : "") == 0
        && strcmp(a->present, b->present) == 0
        && strcmp(a->alt_type, b->alt_type) == 0
        && a->null_alt == b->null_alt && a->crit == b->crit;
}

/* Is fn taken in module: by another constructor, or by a generated name? */
static int
ctor_name_taken(const ctor_info *ct, int n, const char *module,
                const char *fn) {
    for(int i = 0; i < n; i++)
        if(strcmp(ct[i].module, module) == 0 && strcmp(ct[i].fn, fn) == 0)
            return 1;
    for(int j = 0; j < go_names_rows_n(); j++) {
        const char *m = go_names_row_module(j), *g = go_names_row_goname(j);
        if(!m || !g || strcmp(m, module) != 0) continue;
        /* a type X may have the constructor New<X>() */
        if(strcmp(g, fn) == 0
           || (go_names_row_has_ctor(j) && strcmp(g, fn + 3) == 0))
            return 1;
    }
    return 0;
}

/*
 * Objects of a set may share the value of an &id which is not UNIQUE
 * (X.681 9, X.682 10.19 "one or more selected rows"), so two rows may give
 * one constructor name. Rows which give the same constructor give one. The
 * others are each named New<X><Id><alternative>, with a number appended (in
 * the order of the objects) if that name is taken. A name which only one
 * row gives stays New<X><Id>.
 */
static int
ctor_names_resolve(ctor_info *ct, int *np) {
    int n = *np;
    for(int i = 0; i < n; i++) {
        int k = i + 1;
        while(k < n) {
            if(strcmp(ct[i].module, ct[k].module) == 0
               && strcmp(ct[i].fn, ct[k].fn) == 0
               && ctor_same(&ct[i], &ct[k])) {
                ctor_free(&ct[k]);
                memmove(&ct[k], &ct[k + 1],
                        (size_t)(n - k - 1) * sizeof(ct[0]));
                n--;
            } else {
                k++;
            }
        }
    }
    *np = n;
    for(int i = 0; i < n; i++) {
        char *base = NULL;
        int shared = 0;
        for(int k = i + 1; k < n; k++)
            if(strcmp(ct[i].module, ct[k].module) == 0
               && strcmp(ct[i].fn, ct[k].fn) == 0) { shared = 1; break; }
        if(!shared) continue;
        base = strdup(ct[i].fn);
        if(!base) return -1;
        /* all the rows of this name, in the order of the objects */
        for(int k = i; k < n; k++) {
            if(strcmp(ct[i].module, ct[k].module) != 0
               || (k != i && strcmp(base, ct[k].fn) != 0))
                continue;
            /* the alternative: what follows <X>ValuePr in its constant */
            size_t head = strlen(ct[k].x_go) + strlen("ValuePr");
            const char *alt = strlen(ct[k].present) > head
                ? ct[k].present + head : "Null";
            size_t size = strlen(base) + strlen(alt) + 24;
            char *fn = malloc(size);
            if(!fn) { free(base); return -1; }
            snprintf(fn, size, "%s%s", base, alt);
            for(int no = 2; ctor_name_taken(ct, n, ct[k].module, fn); no++)
                snprintf(fn, size, "%s%s%d", base, alt, no);
            free(ct[k].fn);
            ct[k].fn = fn;
        }
        free(base);
    }
    return 0;
}

/* " crit=<value>" of a constructor's comment */
static int
write_crit_note(FILE *f, const ctor_info *c) {
    return c->crit_lit ? fprintf(f, " crit=%s", c->crit_lit)
                       : fprintf(f, " crit=%" PRId64, c->crit);
}

/* One constructor of a specialization whose struct has New<X>() (it has a
 * DEFAULT member, or a member whose type has a constructor): start from it,
 * then set the id, the criticality and the open type as the other
 * constructors do. */
static int
write_ctor_from_new(FILE *f, const ctor_info *c) {
    const char *crit_on = c->crit_const;
    if(c->null_alt) {
        if(fprintf(f, "// %s constructs a %s carrying NULL (IOC row id=%" PRId64 ").\n"
                      "func %s() %s {\n", c->fn, c->x_go, c->id, c->fn, c->x_go) < 0)
            return -1;
    } else {
        if(fprintf(f, "// %s constructs a %s carrying %s (IOC row id=%" PRId64,
                   c->fn, c->x_go, c->alt_field, c->id) < 0)
            return -1;
        if(crit_on && write_crit_note(f, c) < 0) return -1;
        if(fprintf(f, ").\nfunc %s(v %s) %s {\n", c->fn, c->alt_type, c->x_go) < 0)
            return -1;
    }
    if(fprintf(f, "\tr := *New%s()\n\tr.%s = %s\n", c->x_go, c->id_go, c->id_ref) < 0)
        return -1;
    if(crit_on && fprintf(f, "\tr.%s = %s\n", c->crit_go, c->crit_ref) < 0)
        return -1;
    if(fprintf(f, "\tr.Value = %s%sValue{\n\t\tPresent: %s,\n", c->val_amp,
               c->x_go, c->present) < 0)
        return -1;
    if(!c->null_alt && fprintf(f, "\t\t%s: &v,\n", c->alt_field) < 0) return -1;
    return fputs("\t}\n\treturn r\n}\n\n", f) < 0 ? -1 : 0;
}

/* goType equality under cross-module qualification: a const's goType may
 * carry its defining package prefix (pkg_commondatatypes.ProtocolIEID —
 * qualify_foreign_const_types); the recorded governing name is the
 * unqualified GoName form. Equal iff equal OR the qualified suffix matches. */
static int
gotype_is(const char *gt, const char *gov);

/* The criticality enumerand's const goName by ASN.1 value under the row's
 * GOVERNING enum type: the ENUM const rows (kind "enum-const") whose goType
 * == crit_gov and intval matches. The consts live in the module that owns
 * the governing type — scan all rows (module-agnostic) and fail on
 * ambiguity. */
/* (fn, module) pair outputs: malloc'd, freed by caller. */
static char *
criticality_const2(int64_t crit, const char *crit_gov, char **out_mod) {
    char want[32];
    snprintf(want, sizeof want, "%" PRId64 "", crit);
    char *found = NULL;
    for(int i = 0; i < go_names_rows_n(); i++) {
        if(strcmp(go_names_row_kind(i) ? go_names_row_kind(i) : "",
                  "enum-const") != 0)
            continue;
        const char *gt = go_names_row_gotype(i);
        if(!gotype_is(gt, crit_gov)) continue;
        const char *iv = go_names_row_intval(i);
        if(!iv || strcmp(iv, want) != 0) continue;
        const char *gn = go_names_row_goname(i);
        if(!gn) continue;
        if(found && strcmp(found, gn) != 0) {
            fprintf(stderr,
                    "asn1cgo: ctor: ambiguous %s const for value %s: %s "
                    "and %s\n", crit_gov, want, found, gn);
            free(found);
            return NULL;
        }
        if(!found) {
            found = strdup(gn);
            if(out_mod) {
                const char *m_ = go_names_row_module(i);
                *out_mod = strdup(m_ ? m_ : "");
            }
        }
    }
    return found;
}

/* goType equality under cross-module qualification: a const's goType may
 * carry its defining package prefix (pkg_commondatatypes.ProtocolIEID —
 * qualify_foreign_const_types); the recorded governing name is the
 * unqualified GoName form. Equal iff equal OR the qualified suffix matches. */
static int
gotype_is(const char *gt, const char *gov) {
    if(!gt || !gov) return 0;
    if(strcmp(gt, gov) == 0) return 1;
    const char *dot = strrchr(gt, '.');
    return dot && strcmp(dot + 1, gov) == 0;
}

/* The id value-const by numeric id under the row's GOVERNING scalar type:
 * kind "value-const" rows whose intval == id AND goType == id_gov (the
 * id-* assignments are the value consts typed by the class's id column
 * type; distinct values make the pair unique). */
static char *
id_const_by_value2(int64_t id, const char *id_gov, char **out_mod) {
    char want[32];
    snprintf(want, sizeof want, "%" PRId64 "", id);
    char *found = NULL;
    for(int i = 0; i < go_names_rows_n(); i++) {
        if(strcmp(go_names_row_kind(i) ? go_names_row_kind(i) : "",
                  "value-const") != 0)
            continue;
        const char *iv = go_names_row_intval(i);
        const char *gn = go_names_row_goname(i);
        const char *gt = go_names_row_gotype(i);
        if(!iv || !gn || strcmp(iv, want) != 0) continue;
        if(!gotype_is(gt, id_gov)) continue;
        if(found && strcmp(found, gn) != 0) {
            fprintf(stderr,
                    "asn1cgo: ctor: ambiguous %s const %" PRId64 ": %s and %s\n",
                    id_gov, id, found, gn);
            free(found);
            return NULL;
        }
        if(!found) {
            found = strdup(gn);
            if(out_mod) {
                const char *m_ = go_names_row_module(i);
                *out_mod = strdup(m_ ? m_ : "");
            }
        }
    }
    return found;
}

/* printf into a fresh malloc'd string (OOM -> NULL). */
static char *
cfmt2(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    va_list ap2;
    va_copy(ap2, ap);
    int n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if(n < 0) { va_end(ap2); return NULL; }
    char *s = malloc((size_t)n + 1);
    if(s) vsnprintf(s, (size_t)n + 1, fmt, ap2);
    va_end(ap2);
    return s;
}

/* A NAME's defining module's pkg prefix as seen from X's module: "" when
 * the name's declaring module == sk_module ("<pkg>." otherwise); "" too
 * when no declaring row is found (go build fails loudly on a truly
 * foreign name). Malloc'd; caller frees. */
static char *
go_ctor_qualify(const char *name, const char *sk_module, int *qualified) {
    const char *nmod = NULL;
    for(int i = 0; i < go_names_rows_n(); i++) {
        const char *k = go_names_row_kind(i) ? go_names_row_kind(i) : "";
        if(strcmp(k, "type") != 0 && strcmp(k, "spec-key") != 0
           && strcmp(k, "inline") != 0)
            continue;
        const char *gn = go_names_row_goname(i);
        if(!gn || strcmp(gn, name) != 0) continue;
        nmod = go_names_row_module(i);
        break;
    }
    if(qualified) *qualified = 0;
    if(!nmod || strcmp(nmod, sk_module) == 0)
        return strdup("");
    char *pkg = go_module_qualifier(nmod);
    if(!pkg || !*pkg) { free(pkg); return strdup(""); }
    if(qualified) *qualified = 1;
    char *r = cfmt2("%s.", pkg);
    free(pkg);
    return r;
}

/* Self-prototype (the flat-extern convention the sibling emitters use;
 * the extern in go_names.c is the same spelling). */
int go_ctor_emit(const char *go_outdir);

/* write-failure diagnostic for the constructors.go being emitted (needs
 * `fpath` in scope). */
#define CTOR_WERR() \
    fprintf(stderr, "asn1cgo: ctor: write failed: %s: %s\n", fpath, \
            strerror(errno))

int
go_ctor_emit(const char *go_outdir) {
    int rc = 0;
    ctor_info *ct = NULL;
    int n_ct = 0;

    for(int i = 0; i < g_go_conv_n_iocs; i++) {
        const conv_ioc_row *row = &g_go_conv_iocs[i];
        if(row->is_envelope) continue;   /* procedure-dispatch: no &Value payload ctor */
        /* an id that is no integer has no named constant to build a
         * constructor name from: such a table has no constructors */
        if(row->id_pred) continue;

        /* X's spec-key row: rawCid == <pfx><spec_cid> (the run-prefixed
         * clone tag; go_emit_spec emitted rawCid=go_own(x_cid) and the conv row
         * stored the stripped form). */
        const char *sk_module = NULL, *x_go = NULL;
        int sk_ctor = 0;
        for(int j = 0; j < go_names_rows_n(); j++) {
            /* (an inline SEQUENCE, SET or group with an open type member
             * is an inline row) */
            if(strcmp(go_names_row_kind(j) ? go_names_row_kind(j) : "",
                      "spec-key") != 0
               && strcmp(go_names_row_kind(j) ? go_names_row_kind(j) : "",
                         "inline") != 0)
                continue;
            const char *raw = go_names_row_rawcid(j);
            if(!raw || strcmp(unprefixed(raw), row->spec_cid) != 0) continue;
            sk_module = go_names_row_module(j);
            x_go = go_names_row_goname(j);
            sk_ctor = go_names_row_has_ctor(j);
            break;
        }
        if(!x_go) {
            fprintf(stderr,
                    "asn1cgo: ctor: no spec-key row for IOC table %s — "
                    "cannot emit its constructors\n", row->spec_cid);
            conv_failed_set();
            rc = -1;
            goto out;
        }

        /* A + T: the union alt FIELD row under X's Value union whose
         * path ends .Value.<altIdentifier>. The conv row's alt_token is
         * the union member CID token (go_mk_suffix of the cell value);
         * go_row_set_field_type recorded "*<AltGo>" on that row. Match by
         * sf_owner == <X>Value and rawCid == alt_token. */
        char *val_owner = NULL;
        {
            size_t n = strlen(x_go) + 6;
            val_owner = malloc(n);
            if(!val_owner) { rc = -1; goto out; }
            snprintf(val_owner, n, "%sValue", x_go);
        }
        const char *alt_go = NULL, *alt_ty = NULL;
        for(int j = 0; j < go_names_rows_n(); j++) {
            if(strcmp(go_names_row_kind(j) ? go_names_row_kind(j) : "",
                      "field") != 0)
                continue;
            const char *own_ = go_names_row_sf_owner(j);
            if(!own_ || strcmp(own_, val_owner) != 0) continue;
            const char *raw = go_names_row_rawcid(j);
            if(!raw || strcmp(unprefixed(raw), row->alt_token) != 0) continue;
            alt_go = go_names_row_goname(j);
            alt_ty = go_names_row_field_type(j);
            break;
        }
        free(val_owner);
        /* A NULL written in the object (TYPE NULL) has no union field,
         * only its Pr const: the constructor sets Present and nothing
         * else (go_names.c records it as a NULL alt of <X>__value). */
        int null_alt = 0;
        const char *null_pr = NULL;
        if(!alt_go) {
            char *node = cfmt2("%s__value", row->spec_cid);
            char *part = go_conv_cid_part(row->value_member);
            char *pr_raw = cfmt2("%s__%s_PR_%s", row->spec_cid,
                                 part ? part : "", row->alt_token);
            free(part);
            if(node && pr_raw && go_conv_is_null_alt(node, row->alt_token)) {
                for(int j = 0; j < go_names_rows_n(); j++) {
                    if(strcmp(go_names_row_kind(j) ? go_names_row_kind(j)
                                                   : "",
                              "choice-const") != 0)
                        continue;
                    const char *raw = go_names_row_rawcid(j);
                    if(raw && strcmp(unprefixed(raw), pr_raw) == 0) {
                        null_pr = go_names_row_goname(j);
                        break;
                    }
                }
                if(null_pr) null_alt = 1;
            }
            free(node);
            free(pr_raw);
        }
        if(null_alt) {
            alt_go = "";
            alt_ty = "";
        } else if(!alt_go || !alt_ty || !alt_ty[0]) {
            fprintf(stderr,
                    "asn1cgo: ctor: no union field row for %s alt %s\n",
                    row->spec_cid, row->alt_token);
            conv_failed_set();
            rc = -1;
            goto out;
        }
        const char *star = *alt_ty == '*' ? alt_ty + 1 : alt_ty;

        /* Present const: the choice-const whose rawCid is
         * <X_cid>__value_PR_<AltCid> — its goName is <X>ValuePr<A>. Built
         * from the found pieces (same spelling the walker minted). */
        char *present = NULL;
        if(null_alt) {
            present = strdup(null_pr);
            if(!present) { rc = -1; goto out; }
        } else {
            size_t n = strlen(x_go) + strlen("ValuePr") + strlen(alt_go) + 1;
            present = malloc(n);
            if(!present) { rc = -1; goto out; }
            /* the constant has no X before a digit, as the field has */
            snprintf(present, n, "%sValuePr%s", x_go,
                     alt_go[0] == 'X' && isdigit((unsigned char)alt_go[1])
                             && isdigit((unsigned char)row->alt_token[strspn(
                                     row->alt_token, "_")])
                         ? alt_go + 1
                         : alt_go);
        }

        /* Id value + Criticality const, each with its
         * DEFINING module (the reference from X's package qualifies a
         * foreign const: pkg_constants.Id..., pkg_commondatatypes.-).
         * Both resolve BY GOVERNING TYPE + value — the class's own
         * declared column types, never a name shape. Two id forms:
         * a REFERENCE cell resolves the governing-typed value const; a
         * LITERAL cell (no value assignment exists) carries the governing
         * type's own conversion of the decimal. A class with no
         * &criticality column (crit_gov NULL) has no Criticality member
         * at all: no lookup, and the constructor omits the field. */
        char *id_mod = NULL, *crit_mod = NULL;
        if(!row->id_gov || !*row->id_gov) {
            /* the walker records the governing name only when the column's
             * declared type resolves; an unresolvable id column must not
             * reach a silently-wrong const. */
            fprintf(stderr,
                    "asn1cgo: ctor: id column of %s has no resolvable "
                    "governing type (row id %" PRId64 ")\n", row->spec_cid,
                    row->id);
            conv_failed_set();
            rc = -1;
            goto out;
        }
        char *idc = NULL;
        if(!row->id_literal) {
            idc = id_const_by_value2(row->id, row->id_gov, &id_mod);
            /* An id column of a named ENUMERATED type: the selector is the
             * enumerand's constant of that type. */
            if(!idc) idc = criticality_const2(row->id, row->id_gov, &id_mod);
            if(!idc) {
                fprintf(stderr,
                        "asn1cgo: ctor: no %s-typed const for id %" PRId64 " "
                        "(row %s)\n", row->id_gov, row->id, row->spec_cid);
                conv_failed_set();
                rc = -1;
                goto out;
            }
        }
        char *critc = NULL;
        if(row->crit_gov) {
            critc = criticality_const2(row->criticality, row->crit_gov,
                                       &crit_mod);
            /* an INTEGER or BOOLEAN field: the value itself */
            if(!critc && row->crit_lit) critc = strdup(row->crit_lit);
            if(!critc) {
                free(id_mod);
                fprintf(stderr,
                        "asn1cgo: ctor: no %s const for value %" PRId64 " (row %s)\n",
                        row->crit_gov, row->criticality, row->spec_cid);
                free(idc);
                conv_failed_set();
                rc = -1;
                goto out;
            }
        }

        /* Qualified reference texts (a const defined in another
         * module than X references <pkg>.<Name> from X's package). A
         * literal id has no const: the expression is <Gov>(<decimal>),
         * with <Gov> qualified like a const when its module differs. */
        char *id_ref = NULL, *crit_ref = NULL;
        {
            char *ipkg = NULL, *cpkg = NULL;
            if(row->id_literal) {
                char *q = go_ctor_qualify(row->id_gov, sk_module, NULL);
                if(q) {
                    id_ref = cfmt2("%s%s(%" PRId64 ")", q, row->id_gov, row->id);
                    free(q);
                }
            } else {
                if(id_mod && strcmp(id_mod, sk_module) != 0)
                    ipkg = go_module_qualifier(id_mod);
                size_t n1 = (ipkg ? strlen(ipkg) + 1 : 0) + strlen(idc) + 1;
                id_ref = malloc(n1);
                if(id_ref) {
                    if(ipkg) snprintf(id_ref, n1, "%s.%s", ipkg, idc);
                    else snprintf(id_ref, n1, "%s", idc);
                }
            }
            if(crit_mod && critc && strcmp(crit_mod, sk_module) != 0)
                cpkg = go_module_qualifier(crit_mod);
            if(critc) {
                size_t n2 = (cpkg ? strlen(cpkg) + 1 : 0) + strlen(critc) + 1;
                crit_ref = malloc(n2);
                if(crit_ref) {
                    if(cpkg) snprintf(crit_ref, n2, "%s.%s", cpkg, critc);
                    else snprintf(crit_ref, n2, "%s", critc);
                }
            } else {
                crit_ref = strdup("");   /* class without a criticality column */
            }
            free(ipkg); free(cpkg);
            if(!id_ref || !crit_ref) {
                free(id_ref); free(crit_ref); free(idc); free(critc);
                free(id_mod); free(crit_mod); free(present);
                rc = -1;
                goto out;
            }
        }
        if(row->id_type) {
            char *pkg = strcmp(row->id_type_module, sk_module)
                ? go_module_qualifier(row->id_type_module) : NULL;
            char *conv = cfmt2("%s%s%s(%s)", pkg ? pkg : "", pkg ? "." : "",
                               row->id_type, id_ref);
            free(pkg);
            free(id_ref);
            id_ref = conv;
            if(!id_ref) {
                free(crit_ref); free(idc); free(critc);
                free(id_mod); free(crit_mod); free(present);
                rc = -1;
                goto out;
            }
        }
        free(id_mod);
        free(crit_mod);

        /* Name: New + GoName(X) + GoName(I), where
         * I = the asn1c C ident of the row's ID value reference (dump-borne:
         * the id-const goName = "ProtocolIEID" + GoName(I)); a LITERAL id cell
         * has no reference, so I = Id + the decimal itself. */
        char *r2i = NULL;
        {
            if(row->id_literal) {
                size_t n = 32;
                r2i = malloc(n);
                /* a negative id is spelled IdNeg<magnitude> (a Go
                 * identifier has no minus sign) */
                if(r2i) {
                    if(row->id < 0)
                        snprintf(r2i, n, "IdNeg%" PRIu64 "",
                                 (uint64_t)(-(row->id + 1)) + 1u);
                    else
                        snprintf(r2i, n, "Id%" PRId64 "", row->id);
                }
            } else {
                /* the const name is <Gov> + GoName(I); strip the governing
                 * head — no re-derivation, the length IS the gov's. */
                size_t hl = strlen(row->id_gov);
                if(strncmp(idc, row->id_gov, hl) != 0) {
                    fprintf(stderr,
                            "asn1cgo: ctor: id const %s does not carry the "
                            "%s governing head (row %s id %" PRId64 ")\n",
                            idc, row->id_gov, row->spec_cid, row->id);
                    free(idc); free(critc); free(id_ref); free(crit_ref);
                    free(present);
                    conv_failed_set();
                    rc = -1;
                    goto out;
                }
                r2i = strdup(idc + hl);
            }
            if(!r2i || !*r2i) {
                fprintf(stderr,
                        "asn1cgo: ctor: empty Go name of id for row %s id %" PRId64 "\n",
                        row->spec_cid, row->id);
                free(r2i); free(idc); free(critc); free(id_ref); free(crit_ref); free(present);
                conv_failed_set();
                rc = -1;
                goto out;
            }
        }

        /* Append; names which two rows mint are told apart below. */
        {
            size_t n = strlen("New") + strlen(x_go) + strlen(r2i) + 1;
            char *fn = malloc(n);
            if(!fn) { free(r2i); free(idc); free(critc); free(id_ref);
                      free(crit_ref); free(present);
                      rc = -1; goto out; }
            snprintf(fn, n, "New%s%s", x_go, r2i);
            free(r2i);
            ctor_info *nc =
                realloc(ct, (size_t)(n_ct + 1) * sizeof(ctor_info));
            if(!nc) { free(fn); free(idc); free(critc); free(id_ref);
                      free(crit_ref); free(present);
                      rc = -1; goto out; }
            ct = nc;
            ct[n_ct].fn = fn;
            ct[n_ct].x_go = strdup(x_go);
            ct[n_ct].module = strdup(sk_module);
            ct[n_ct].id_const = idc;
            ct[n_ct].id_ref = id_ref;
            ct[n_ct].crit_const = critc;
            ct[n_ct].crit_ref = crit_ref;
            ct[n_ct].present = present;
            ct[n_ct].alt_field = strdup(alt_go);
            ct[n_ct].alt_type = strdup(star);
            ct[n_ct].null_alt = null_alt;
            ct[n_ct].id = row->id;
            ct[n_ct].id_key = key_pad(row->id_go, row->crit_go ? 13 : 7);
            ct[n_ct].val_amp = row->value_opt ? "&" : "";
            ct[n_ct].has_ctor = sk_ctor;
            ct[n_ct].id_go = row->id_go;
            ct[n_ct].crit_go = row->crit_go;
            ct[n_ct].crit_key = row->crit_go ? key_pad(row->crit_go, 13)
                                             : NULL;
            ct[n_ct].crit_lit = row->crit_lit;
            ct[n_ct++].crit = row->criticality;
        }
    }

    if(ctor_names_resolve(ct, &n_ct) < 0) { rc = -1; goto out; }

    /* ---- write, grouped by module, one constructors.go per pkg --------- */
    /* Deterministic file order: modules in first-appearance order; fns in
     * table order (IOC row order), which is stable per spec. */
    for(int k = 0; k < n_ct; k++) {
        int earlier = 0;
        for(int j = 0; j < k; j++)
            if(strcmp(ct[j].module, ct[k].module) == 0) { earlier = 1; break; }
        if(earlier) continue;   /* module file already written */

        char *pkg = go_ctor_pkg_of(ct[k].module);
        if(!pkg || !*pkg) {
            fprintf(stderr, "asn1cgo: ctor: no Go package for module %s\n",
                    ct[k].module);
            free(pkg); rc = -1; goto out;
        }
        char *pkgdir = join_path(go_outdir, pkg);
        if(!pkgdir) { free(pkg); rc = -1; goto out; }
        char *fpath = join_path(pkgdir, "constructors.go");
        free(pkgdir);
        if(!fpath) { free(pkg); rc = -1; goto out; }
        FILE *f = fopen(fpath, "w");
        if(!f) {
            fprintf(stderr, "asn1cgo: ctor: cannot write '%s': %s\n",
                    fpath, strerror(errno));
            free(fpath); free(pkg);
            rc = -1;
            goto out;
        }
        /* every generated package file opens with the generated-file
         * banner, then carries the build tag (GO_BUILD_TAG, the
         * emitted-tree convention; a missing tag breaks the build on
         * unsupported hosts, so it is mandatory on every file). */
        if(fputs(GO_GENERATED_BANNER, f) < 0
           || fputs(GO_BUILD_TAG "\n", f) < 0
           || fprintf(f, "package %s\n", pkg) < 0) { CTOR_WERR(); fclose(f); free(fpath); free(pkg); rc = -1; goto out; }
        /* Cross-module payload types (alt T defined in another package)
         * arrive package-qualified in field_type (qualification ran before
         * the emit passes); the constructor file mirrors types.go's
         * import for every distinct qualifier used here. Import PATH
         * needs the module-path head, supplied by the caller's surface
         * (same rule as go_emit_module_imports: <module path>/<pkg>). */
        {
            const char *mpath = go_ctor_module_path();
            char **imps = NULL;
            int n_imps = 0, cap_imps = 0;
            for(int j = k; j < n_ct; j++) {
                if(strcmp(ct[j].module, ct[k].module) != 0) continue;
                /* collect over every qualified reference this file makes:
                 * the alt payload type, the Id const, the Criticality const */
                const char *cands[3];
                cands[0] = ct[j].alt_type;
                cands[1] = ct[j].id_ref;
                cands[2] = ct[j].crit_ref;
                for(int ci = 0; ci < 3; ci++) {
                const char *ft = cands[ci];
                const char *dot = ft ? strchr(ft, '.') : NULL;
                if(!dot) continue;
                int seen = 0;
                for(int q = 0; q < n_imps; q++)
                    if(strncmp(imps[q], ft, (size_t)(dot - ft)) == 0
                       && strlen(imps[q]) == (size_t)(dot - ft))
                        { seen = 1; break; }
                if(seen) continue;
                if(n_imps + 1 > cap_imps) {
                    int nc = cap_imps ? cap_imps * 2 : 16;
                    char **ni = realloc(imps, (size_t)nc * sizeof(char *));
                    if(!ni) {
                        for(int q = 0; q < n_imps; q++) free(imps[q]);
                        free(imps);
                        CTOR_WERR(); fclose(f); free(fpath); free(pkg); rc = -1; goto out;
                    }
                    imps = ni; cap_imps = nc;
                }
                char *p = malloc((size_t)(dot - ft) + 1);
                if(!p) {
                    for(int q = 0; q < n_imps; q++) free(imps[q]);
                    free(imps);
                    CTOR_WERR(); fclose(f); free(fpath); free(pkg); rc = -1; goto out;
                }
                memcpy(p, ft, (size_t)(dot - ft));
                p[dot - ft] = '\0';
                /* insertion sort (deterministic, matches go_names.c) */
                int q2 = n_imps;
                while(q2 > 0 && strcmp(imps[q2 - 1], p) > 0) {
                    imps[q2] = imps[q2 - 1];
                    q2--;
                }
                imps[q2] = p;
                n_imps++;
                }
            }
            if(n_imps > 0) {
                if(fputs("\nimport (\n", f) < 0) {
                    for(int q = 0; q < n_imps; q++) free(imps[q]);
                    free(imps);
                    CTOR_WERR(); fclose(f); free(fpath); free(pkg); rc = -1; goto out;
                }
                for(int q = 0; q < n_imps; q++) {
                    /* "rt_": the package of a module Rt */
                    int alias = !strcmp(imps[q], "rt_");
                    if(fprintf(f, "\t%s\"%s/%s\"\n", alias ? "rt_ " : "",
                               mpath ? mpath : "",
                               alias ? "rt" : imps[q]) < 0) {
                        for(int q2 = q; q2 < n_imps; q2++) free(imps[q2]);
                        free(imps);
                        CTOR_WERR(); fclose(f); free(fpath); free(pkg); rc = -1; goto out;
                    }
                    free(imps[q]);
                }
                if(fputs(")\n", f) < 0) { free(imps); CTOR_WERR(); fclose(f); free(fpath); free(pkg); rc = -1; goto out; }
            }
            free(imps);
        }
        int first = 1;
        for(int j = k; j < n_ct; j++) {
            if(strcmp(ct[j].module, ct[k].module) != 0) continue;
            if(first && fputs("\n", f) < 0) { CTOR_WERR(); fclose(f); free(fpath); free(pkg); rc = -1; goto out; }
            first = 0;
            int crit_on = (ct[j].crit_const != NULL);
            if(ct[j].has_ctor) {
              if(write_ctor_from_new(f, &ct[j]) < 0) {
                CTOR_WERR(); fclose(f); free(fpath); free(pkg); rc = -1;
                goto out;
              }
            } else if(ct[j].null_alt) {
              /* TYPE NULL: no value to carry */
              char *crit_line = crit_on
                  ? cfmt2("\t\t%s%s,\n", ct[j].crit_key, ct[j].crit_ref) : NULL;
              if(fprintf(f,
                       "// %s constructs a %s carrying NULL (IOC row "
                       "id=%" PRId64 ").\n"
                       "func %s() %s {\n"
                       "\treturn %s{\n"
                       "\t\t%s%s,\n"
                       "%s"
                       "\t\tValue: %s%sValue{\n"
                       "\t\t\tPresent: %s,\n"
                       "\t\t},\n"
                       "\t}\n"
                       "}\n\n",
                       ct[j].fn, ct[j].x_go, ct[j].id,
                       ct[j].fn, ct[j].x_go,
                       ct[j].x_go,
                       ct[j].id_key, ct[j].id_ref,
                       crit_line ? crit_line : "",
                       ct[j].val_amp,
                       ct[j].x_go,
                       ct[j].present) < 0) {
                free(crit_line);
                CTOR_WERR();
                fclose(f);
                free(fpath);
                free(pkg);
                rc = -1;
                goto out;
              }
              free(crit_line);
            } else if(crit_on) {
              if(fprintf(f,
                       "// %s constructs a %s carrying %s (IOC row "
                       "id=%" PRId64,
                       ct[j].fn, ct[j].x_go, ct[j].alt_field, ct[j].id) < 0
                 || write_crit_note(f, &ct[j]) < 0
                 || fprintf(f,
                       ").\n"
                       "func %s(v %s) %s {\n"
                       "\treturn %s{\n"
                       "\t\t%s%s,\n"
                       "\t\t%s%s,\n"
                       "\t\tValue: %s%sValue{\n"
                       "\t\t\tPresent: %s,\n"
                       "\t\t\t%s:       &v,\n"
                       "\t\t},\n"
                       "\t}\n"
                       "}\n\n",
                       ct[j].fn,
                       ct[j].alt_type, ct[j].x_go,
                       ct[j].x_go,
                       ct[j].id_key, ct[j].id_ref,
                       ct[j].crit_key, ct[j].crit_ref,
                       ct[j].val_amp,
                       ct[j].x_go,
                       ct[j].present,
                       ct[j].alt_field) < 0) {
                CTOR_WERR();
                fclose(f);
                free(fpath);
                free(pkg);
                rc = -1;
                goto out;
              }
            } else {
              /* criticality-free class: the record the spec gives is
               * id+value; the literal emits exactly those members. */
              if(fprintf(f,
                       "// %s constructs a %s carrying %s (IOC row "
                       "id=%" PRId64 ").\n"
                       "func %s(v %s) %s {\n"
                       "\treturn %s{\n"
                       "\t\t%s%s,\n"
                       "\t\tValue: %s%sValue{\n"
                       "\t\t\tPresent: %s,\n"
                       "\t\t\t%s:       &v,\n"
                       "\t\t},\n"
                       "\t}\n"
                       "}\n\n",
                       ct[j].fn,
                       ct[j].x_go, ct[j].alt_field,
                       ct[j].id,
                       ct[j].fn,
                       ct[j].alt_type, ct[j].x_go,
                       ct[j].x_go,
                       ct[j].id_key, ct[j].id_ref,
                       ct[j].val_amp,
                       ct[j].x_go,
                       ct[j].present,
                       ct[j].alt_field) < 0) {
                CTOR_WERR();
                fclose(f);
                free(fpath);
                free(pkg);
                rc = -1;
                goto out;
              }
            }
        }
        if(fclose(f) != 0) {
            fprintf(stderr, "asn1cgo: ctor: write failed: %s: %s\n",
                    fpath, strerror(errno));
            free(fpath); free(pkg);
            rc = -1;
            goto out;
        }
        free(fpath);
        free(pkg);
    }

out:
    for(int k = 0; k < n_ct; k++) ctor_free(&ct[k]);
    free(ct);
    return rc;
}
