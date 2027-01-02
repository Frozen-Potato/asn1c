/*
 * go_names_spec.c — the names of a field-shaped parameterized
 * specialization (the value union, its discriminant and alts), member
 * pointer stars and the IOC class-column helpers.
 *
 * Part of the Go-name generator pass; go_names.c has the overview.
 */
#include <stdarg.h>
#include "go_names_internal.h"
#include "asn1c_misc.h"         /* asn1c_at_resolve */

/* go_is_field_shaped_spec: a top-level SEQUENCE assignment is a field-shaped
 * parameterized specialization (ProtocolIE-Field / SingleContainer {{X}}, the
 * asn1c `struct <X>__value { ... }` wrapper) iff one of its members is an
 * open-type class-field `&Value` reference (go_construct_is_open_type mirrors
 * is_open_type at asn1c_C.c:305). Returns that open-type member, or NULL. */
asn1p_expr_t *
go_is_field_shaped_spec(asn1p_expr_t *seq_terminal) {
    if(!seq_terminal) return NULL;
    asn1p_expr_t *child;
    TQ_FOR(child, &(seq_terminal->members), next) {
        if(go_construct_is_open_type(child))
            return child;
    }
    return NULL;
}

/* The governing Go type NAME of an IOC class column's declared type (GoName of
 * the column's own type field, e.g. &id -> ProtocolIE-ID -> ProtocolIEID):
 * the name the ctor layer resolves consts BY (value-consts typed it, enum
 * consts owned by it) instead of any name-shape assumption. Malloc'd;
 * NULL when the declared type does not resolve. */
static int go_member_may_be_absent(const asn1p_expr_t *m);
static char *column_governing_go(struct walk_ctx *ctx, asn1p_expr_t *field);
static int column_literal(struct walk_ctx *ctx, asn1p_expr_t *field,
                          const asn1p_value_t *v, char *buf, size_t size,
                          int64_t *num);
static int column_is_inline(struct walk_ctx *ctx, asn1p_expr_t *field);
static int spec_type_has_real(struct walk_ctx *ctx, asn1p_expr_t *t, int depth);
static int cell_id_is_literal(asn1p_expr_t *cv);
static int ioc_key_given(const asn1p_ioc_table_t *t, size_t col);
static int cell_id_is_named_number(asn1p_expr_t *cv, const asn1p_value_t *v,
                                   asn1p_expr_t *col_t);
static int ioc_id_pred(struct walk_ctx *ctx, asn1p_expr_t *field,
                       asn1p_expr_t *cv, const asn1p_value_t *v, char **pred,
                       const char **why);
unsigned go_names_compiler_flags(void);


/* The member of a SEQUENCE or SET that refers to a fixed-type class field
 * (the id or the criticality of an open type): its field row, Flat member and
 * Go type, from the declared type of the class field. Returns -1 on failure. */
static asn1p_expr_t *cell_value_chased(struct walk_ctx *ctx, asn1p_expr_t *cv);
static void record_bare_row(struct walk_ctx *ctx, const char *x_cid,
                            struct asn1p_ioc_row_s *row, const char *id_field,
                            asn1p_expr_t *id_mem);

int
go_emit_classfield_member(struct walk_ctx *ctx, asn1p_expr_t *mem,
                          const char *parent_path, const char *stars) {
    const int star = stars && *stars == '*';
    if(!mem->Identifier) return 0;
    if(go_construct_is_classfield_ref(mem)) {
        asn1p_expr_t *d = go_classfield_declared_type(ctx, mem);
        if(d && !d->Identifier
           && (go_is_struct_kind(d->expr_type)
               || d->expr_type == ASN_CONSTR_CHOICE
               || go_is_list_kind(d->expr_type))) {
            /* the Go struct, the Flat node and the descriptor that the
             * rows compare ids by need a name (KNOWN-ISSUES row 267) */
            fprintf(stderr,
                    "asn1cgo: member %s (%s) in module %s is typed by a "
                    "class field whose type is a constructed type written in "
                    "the class (give that type a name)\n",
                    mem->Identifier, parent_path ? parent_path : "?",
                    ctx->module ? ctx->module : "?");
            ctx->bag->failed = 1;
            return -1;
        }
    }
    char *path = go_make_path(parent_path, mem->Identifier);
    go_emit_name(ctx->bag, ctx->module, path, GK_FIELD,
              go_mk_member(mem), go_cid_to_go_name(GO_MKID(mem)));
    /* Flat: the envelope member's ref row (the class-field-declared
     * type's own cid; integer/enum leaves resolve via the declared
     * type's leaf Flat). */
    {
        char *env_cid = NULL;
        if(go_construct_is_classfield_ref(mem)) {
            asn1p_expr_t *decl = go_classfield_declared_type(ctx, mem);
            if(decl && go_construct_classify(decl) == GO_CONSTR_BIT_STRING)
                go_mark_bitstring_module(ctx->bag, ctx->module);
            if(decl && !decl->Identifier) {
                /* an inline class-field type (`&id INTEGER (0..255)`):
                 * no named type behind it; the C member is the bare
                 * leaf (long id), so the Flat row is the leaf prim. */
                ctx->wide_nr = 1; ctx->wide_hit = 0;
                int lk = go_classify_leaf(ctx, decl, parent_path);
                int mwide = ctx->wide_hit;
                ctx->wide_nr = 0; ctx->wide_hit = 0;
                if(ctx->bag->failed) return -1;
                const char *fprim = go_leaf_flat_prim(lk);
                if(fprim) {
                    char *tok = go_mk_member(mem);
                    go_flat_member_prim(fprim, tok, star);
                    /* a wide inline INTEGER is an INTEGER_t in the tree */
                    if(mwide) go_flat_last_member_wide();
                    go_flat_last_member_gleaf(lk);
                    go_flat_label_last_member(mem->Identifier);
                    if(go_member_is_default(mem)
                       && (mem->marker.flags & EM_INDIRECT) && !star)
                        go_flat_last_member_tree_ptr();
                    free(tok);
                }
            } else if(decl) env_cid = go_own(GO_MKID(decl));
        }
        if(env_cid) {
            char *tok = go_mk_member(mem);
            go_flat_member_ref(env_cid, tok, star);
            go_flat_label_last_member(mem->Identifier);
            if(go_member_is_default(mem)
               && (mem->marker.flags & EM_INDIRECT) && !star)
                go_flat_last_member_tree_ptr();
            free(env_cid); free(tok);
        }
    }
    /* struct-body stage: envelope member field types — a reference to the class-field
     * declared type (&id -> ProtocolIE-ID, &procedureCode ->
     * ProcedureCode, &criticality -> Criticality): the resolved named
     * type's own name, cross-module qualified. Resolution mirrors asn1c_C.c:
     * 2653-2655/2710-2720 — an &field reference resolves to the class's
     * declared field type (find_column_index + the field's Type). */
    {
        char *ft = NULL;
        if(go_construct_is_classfield_ref(mem)) {
            asn1p_expr_t *decl = go_classfield_declared_type(ctx, mem);
            if(decl && !decl->Identifier) {
                int lk = go_classify_leaf(ctx, decl, parent_path);
                const char *under = go_types_leaf_underlying(lk);
                if(under) ft = go_own(under);
            } else if(decl) {
                char *tgo = go_type_go(decl);
                ft = go_str_append(strdup(""), tgo);
                free(tgo);
            }
        }
        if(!ft) {
            /* A non-class-field envelope member (a plain typed member of a
             * directly-defined specialization): the reference target's
             * named type, or the mapping-table leaf. */
            asn1p_expr_t *t = mem;
            if(mem->expr_type == A1TC_REFERENCE
               || mem->meta_type == AMT_TYPEREF) {
                asn1p_expr_t *r = asn1f_find_terminal_type_ex(
                    ctx->asn, ctx->ns, mem);
                if(r) t = r;
            }
            if(go_is_struct_kind(t->expr_type)
               || t->expr_type == ASN_CONSTR_CHOICE
               || go_is_list_kind(t->expr_type)
               || t->expr_type == ASN_BASIC_ENUMERATED) {
                char *tgo = go_type_go(t);
                ft = go_str_append(strdup(""), tgo);
                free(tgo);
            } else {
                int lk = go_classify_leaf(ctx, t, parent_path);
                const char *under = go_types_leaf_underlying(lk);
                if(under) ft = go_own(under);
            }
        }
        if(ft) {
            if(star) ft = go_str_append(go_str_append(strdup(""), stars), ft);
            go_row_set_field_type(ctx->bag, ft);
            free(ft);
        }
    }
    return 0;
}

/* The kind of the identifier of an IOC dispatch row, from the declared type
 * of the id class field (X.681 9.5, 9.6: a fixed-type value field has any
 * Type) and the value the object gives it.
 *   returns 0: an INTEGER or ENUMERATED id (the row id is the number)
 *   returns 1: another kind the Go backend dispatches on: *pred is a C
 *              condition on the Flat id slot ($ID) that holds for the row
 *              (malloc'd)
 *   returns -1: not supported; *why names the kind
 * Ids are equal when their abstract values are (X.682 10.19 a); for a
 * character string or time type the abstract value is the string (X.680 46.3,
 * 47.3: a time is a VisibleString value), as the C tables compare them. */
static int
ioc_id_pred(struct walk_ctx *ctx, asn1p_expr_t *field, asn1p_expr_t *cv,
            const asn1p_value_t *v, char **pred, const char **why) {
    asn1p_expr_t *fd = field ? TQ_FIRST(&field->members) : NULL;
    asn1p_expr_t *ft = fd ? asn1f_find_terminal_type_ex(ctx->asn, ctx->ns, fd)
                          : NULL;
    char *p = NULL;
    size_t cap, n, i;
    *pred = NULL;
    *why = NULL;
    if(!ft) return 0;
    switch(ft->expr_type) {
    case ASN_BASIC_INTEGER: {
        /* an INTEGER held as INTEGER_t with no bound is []byte in Go: the
         * row is found by value from the octets */
        int save_nr = ctx->wide_nr, save_hit = ctx->wide_hit, lk;
        asn1c_integer_t iv;
        unsigned char oc[32];
        int k = 0;
        if(!v || v->type != ATV_INTEGER) return 0;
        ctx->wide_nr = 1;
        lk = go_classify_leaf(ctx, ft, NULL);
        ctx->wide_nr = save_nr; ctx->wide_hit = save_hit;
        if(ctx->bag->failed || lk != GLEAF_BIGINT) return 0;
        iv = v->value.v_integer;
        for(;;) {
            unsigned char b = (unsigned char)(iv & 0xff);
            oc[k++] = b;
            iv >>= 8;
            if((iv == 0 && !(b & 0x80)) || (iv == -1 && (b & 0x80))) break;
            if(k == (int)sizeof oc) break;
        }
        p = malloc(160 + (size_t)k * 6);
        if(!p) return 0;
        n = (size_t)sprintf(p, "asn1cgo_int_is(&($ID), (const uint8_t[]){ ");
        for(i = 0; i < (size_t)k; i++)
            n += (size_t)sprintf(p + n, "%s0x%02x", i ? ", " : "",
                                 oc[k - 1 - (int)i]);
        sprintf(p + n, " }, %d)", k);
        *pred = p;
        return 1;
    }
    case ASN_BASIC_ENUMERATED:
        return 0;
    case ASN_BASIC_BIT_STRING:
        return 0;   /* refused by its own message */
    case ASN_BASIC_BOOLEAN:
        if(!v || (v->type != ATV_TRUE && v->type != ATV_FALSE)) return 0;
        *pred = strdup(v->type == ATV_TRUE ? "($ID) == 1" : "($ID) == 0");
        return 1;
    case ASN_BASIC_NULL:
        if(!v || v->type != ATV_NULL) return 0;
        *pred = strdup("1");
        return 1;
    case ASN_BASIC_REAL: {
        int is_float = 0;
        double d;
        char lit[64];
        const char *w = "";
        if(!v) return 0;
        {
            /* a REAL held as REAL_t (-fwide-types): the Flat id is its
             * content octets; the row is found as for a constructed id, by
             * the XER text of the row's value (with its base mark) against
             * the tree id, plus and minus zero told apart */
            int save_nr = ctx->wide_nr, save_hit = ctx->wide_hit, lk;
            ctx->wide_nr = 1;
            lk = go_classify_leaf(ctx, ft, NULL);
            ctx->wide_nr = save_nr; ctx->wide_hit = save_hit;
            if(ctx->bag->failed) return 0;
            if(lk == GLEAF_BIGREAL) goto xer_pred;
            is_float = lk == GLEAF_REAL32;
        }
        if(!default_real_value(v, &d, &w) || d != d
           || d > 1.7976931348623157e308 || d < -1.7976931348623157e308) {
            *why = "a REAL identifier that is no finite number";
            return -1;
        }
        snprintf(lit, sizeof lit, "%.17g", d);
        if(!strpbrk(lit, ".eE")) strcat(lit, ".0");
        /* the same number: plus zero and minus zero are two values */
        p = malloc(strlen(lit) + 128);
        if(!p) return 0;
        /* a float id is widened, which changes no value */
        sprintf(p, "memcmp(%s($ID)%s, (const double[]){ %s }, sizeof(double)) == 0",
                is_float ? "(const double[]){ " : "&",
                is_float ? " }" : "", lit);
        *pred = p;
        return 1;
    }
    case ASN_BASIC_OBJECT_IDENTIFIER:
    case ASN_BASIC_RELATIVE_OID: {
        /* the arcs: the Flat id is the arcs too, but the row is found on the
         * C tree value (the contents octets), as the id of every table
         * whose id has no fixed-size Flat form is */
        arg_t darg;
        uint32_t *arcs = NULL;
        size_t na = 0, k;
        const char *w = "";
        int rel = ft->expr_type == ASN_BASIC_RELATIVE_OID;
        if(!v || !cv) return 0;
        memset(&darg, 0, sizeof darg);
        darg.asn = ctx->asn;
        darg.ns = ctx->ns;
        darg.expr = cv;
        darg.flags = (enum asn1c_flags)go_names_compiler_flags();
        if(!asn1c_oid_value_arcs(&darg, cv, rel, &arcs, &na, &w)) {
            *why = rel ? "a RELATIVE-OID identifier whose value is not valid"
                       : "an OBJECT IDENTIFIER identifier whose value is not valid";
            return -1;
        }
        cap = 160 + (na + 1) * 12;
        p = malloc(cap);
        if(!p) { free(arcs); return 0; }
        n = (size_t)snprintf(p, cap,
                             "T:asn1cgo_oid_eq(&($ID), (const uint32_t[]){ ");
        for(k = 0; k < na; k++)
            n += (size_t)snprintf(p + n, cap - n, "%s%uU", k ? ", " : "",
                                  (unsigned)arcs[k]);
        if(!na) n += (size_t)snprintf(p + n, cap - n, "0U");
        snprintf(p + n, cap - n, " }, %zu, %d)", na, rel);
        free(arcs);
        *pred = p;
        return 1;
    }
    case ASN_CONSTR_SEQUENCE:
    case ASN_CONSTR_SET:
    case ASN_CONSTR_CHOICE:
    case ASN_CONSTR_SEQUENCE_OF:
    case ASN_CONSTR_SET_OF: {
        /* the value as XER text, compared with the C tree id as decoded
         * values (X.682 10.19 a: the abstract values are equal), as the C
         * tables do. The descriptor is the one of the named type. */
        arg_t darg;
        char *text;
        const char *w;
    xer_pred:
        w = "";
        if(!v || !cv) return 0;
        memset(&darg, 0, sizeof darg);
        darg.asn = ctx->asn;
        darg.ns = ctx->ns;
        darg.expr = cv;
        darg.flags = (enum asn1c_flags)go_names_compiler_flags();
        text = asn1c_value_xer_text(&darg, cv, fd, v,
                                    ASN1C_XT_MARK_BASE2, &w);
        if(!text) {
            *why = "an identifier of a constructed type whose value cannot "
                   "be converted";
            return -1;
        }
        size_t tlen = strlen(text);
        cap = 128 + tlen * 4;
        p = malloc(cap);
        if(!p) { free(text); return 0; }
        n = (size_t)snprintf(p, cap, "T:asn1cgo_xer_eq($TD, &($ID), \"<d>");
        for(i = 0; i < tlen; i++) {
            unsigned char c = (unsigned char)text[i];
            if(c == '"' || c == '\\' || c == '?' || c < 0x20 || c >= 0x7f)
                n += (size_t)snprintf(p + n, cap - n, "\\%03o", c);
            else
                p[n++] = (char)c;
        }
        /* a REAL somewhere in the id: plus and minus zero are two values
         * (X.680 21.3 NOTE) that compare_struct() takes as one, so the
         * canonical XER of both is compared too, as the C table does */
        snprintf(p + n, cap - n, "</d>\", %d)",
                 spec_type_has_real(ctx, ft, 0));
        free(text);
        *pred = p;
        return 1;
    }
    default:
        break;
    }
    const char *useful_time = NULL;
    switch(ft->expr_type) {
    case ASN_BASIC_DATE: useful_time = "ASN_TIME_DATE"; break;
    case ASN_BASIC_TIME_OF_DAY: useful_time = "ASN_TIME_TIME_OF_DAY"; break;
    case ASN_BASIC_DATE_TIME: useful_time = "ASN_TIME_DATE_TIME"; break;
    case ASN_BASIC_DURATION: useful_time = "ASN_TIME_DURATION"; break;
    case ASN_BASIC_TIME: useful_time = "ASN_TIME_ANY"; break;
    default: break;
    }
    if(ft->expr_type == ASN_BASIC_OCTET_STRING
       || ft->expr_type == ASN_BASIC_UTCTime
       || ft->expr_type == ASN_BASIC_GeneralizedTime
       || useful_time
       || (ft->expr_type & ASN_STRING_MASK)) {
        const uint8_t *b = NULL;
        uint8_t *u = NULL;
        size_t len = 0;
        if(!v) return 0;
        if(v->type == ATV_BITVECTOR
           && ft->expr_type == ASN_BASIC_OCTET_STRING) {
            int nbits = v->value.binary_vector.size_in_bits;
            len = (size_t)((nbits + 7) / 8);
            if(nbits < 0 || (len && !v->value.binary_vector.bits)) return 0;
            u = malloc(len + 1);
            if(!u) return 0;
            for(i = 0; i < len; i++) {
                int bb = v->value.binary_vector.bits[i];
                if(i == len - 1 && nbits % 8)
                    bb &= (0xff << (8 - nbits % 8)) & 0xff;
                u[i] = (uint8_t)bb;
            }
            b = u;
        } else if(v->type == ATV_STRING
                  && ft->expr_type != ASN_BASIC_OCTET_STRING) {
            const char *w = "";
            b = v->value.string.buf;
            len = (size_t)v->value.string.size;
            if(default_string_width(ft->expr_type) > 1) {
                u = default_ucs_convert(ft->expr_type, v, &len, &w);
                if(!u) {
                    *why = "a BMPString or UniversalString identifier that "
                           "is not valid";
                    return -1;
                }
                b = u;
            }
        } else {
            return 0;
        }
        cap = (useful_time ? 128 : 96) + len * 4;
        p = malloc(cap);
        if(!p) { free(u); return 0; }
        if(ft->expr_type == ASN_BASIC_UTCTime
           || ft->expr_type == ASN_BASIC_GeneralizedTime) {
            n = (size_t)snprintf(p, cap, "asn1cgo_time_eq(&($ID), (const uint8_t *)\"");
            for(i = 0; i < len; i++)
                n += (size_t)snprintf(p + n, cap - n, "\\x%02x", b[i]);
            snprintf(p + n, cap - n, "\", %zu, %d)", len,
                     ft->expr_type == ASN_BASIC_GeneralizedTime);
        } else if(useful_time) {
            n = (size_t)snprintf(p, cap,
                    "asn1cgo_useful_time_eq(($ID).buf, ($ID).len, (const uint8_t *)\"");
            for(i = 0; i < len; i++)
                n += (size_t)snprintf(p + n, cap - n, "\\x%02x", b[i]);
            snprintf(p + n, cap - n, "\", %zu, %s)", len, useful_time);
        } else {
            n = (size_t)snprintf(p, cap, "($ID).len == %zu", len);
            if(len) {
                n += (size_t)snprintf(p + n, cap - n,
                                      " && memcmp(($ID).buf, \"");
                for(i = 0; i < len; i++)
                    n += (size_t)snprintf(p + n, cap - n, "\\x%02x", b[i]);
                snprintf(p + n, cap - n, "\", %zu) == 0", len);
            }
        }
        free(u);
        *pred = p;
        return 1;
    }
    return 0;
}

/* Does the type, or a component of it, have a REAL (to the depth of 12)? */
static int
spec_type_has_real(struct walk_ctx *ctx, asn1p_expr_t *t, int depth) {
    asn1p_expr_t *m;
    if(!t || depth > 12) return 0;
    if(t->expr_type == ASN_BASIC_REAL) return 1;
    switch(t->expr_type) {
    case ASN_CONSTR_SEQUENCE: case ASN_CONSTR_SET: case ASN_CONSTR_CHOICE:
    case ASN_CONSTR_SEQUENCE_OF: case ASN_CONSTR_SET_OF:
        break;
    default:
        return 0;
    }
    TQ_FOR(m, &(t->members), next) {
        asn1p_expr_t *mt;
        if(m->meta_type != AMT_TYPE && m->meta_type != AMT_TYPEREF) continue;
        mt = asn1f_find_terminal_type_ex(ctx->asn, ctx->ns, m);
        if(spec_type_has_real(ctx, mt, depth + 1)) return 1;
    }
    return 0;
}

/* Whether the set is extensible and the column which the id names is not
 * UNIQUE */
static int
any_type_for_id(asn1c_ioc_table_and_objset_t ioc, const char *id_field) {
    const asn1p_expr_t *set = ioc.objset->path_of ? ioc.objset->path_of
                                                  : ioc.objset;
    const asn1p_ioc_row_t *row = ioc.ioct->row[0];
    if(!set->ioc_table || !set->ioc_table->extensible || !id_field) return 0;
    for(size_t c = 0; c < row->columns; c++) {
        const asn1p_expr_t *f = row->column[c].field;
        if(f && f->Identifier && !strcmp(f->Identifier, id_field))
            return !f->unique && !row->column[c].key;
    }
    return 0;
}

/* Forward decls: emit_spec_value_alts + emit_value_pr_nothing are defined
 * after go_emit_spec; both are called from it. */
static void emit_spec_value_alts(struct walk_ctx *ctx, const char *x_go,
                                 const char *x_cid, const char *parent_path,
                                 asn1p_expr_t *seq_terminal);
/* The C generator compiles a copy of a type written in an object and marks
 * the members of the copy. The Go walk reads the written type, so the same
 * marks are made on it: the name of an extension addition group, the
 * pointers of the extension additions, and no pointer for a DEFAULT 0 of a
 * member held by value (asn1c_C.c: asn1c_lang_C_type_SEQUENCE and
 * try_inline_default). With sv the marks are taken back afterwards: the
 * rows of an object set are compared as they are written. */
struct written_marks {
    struct written_mark {
        asn1p_expr_t *e;
        char *identifier;
        enum asn1p_expr_marker_e flags;
    } *v;
    size_t n, cap;
};

static void
written_save(struct written_marks *sv, asn1p_expr_t *e) {
    if(!sv) return;
    if(sv->n == sv->cap) {
        size_t nc = sv->cap ? sv->cap * 2 : 16;
        void *np = realloc(sv->v, nc * sizeof(*sv->v));
        if(!np) abort();
        sv->v = np;
        sv->cap = nc;
    }
    sv->v[sv->n].e = e;
    sv->v[sv->n].identifier = e->Identifier;
    sv->v[sv->n].flags = e->marker.flags;
    sv->n++;
}

static int
written_default_by_value(asn1p_t *asn, asn1_namespace_t *ns,
                         asn1p_expr_t *m) {
    const asn1p_value_t *dv = m->marker.default_value;
    asn1p_expr_t *t = m;
    const char *why = NULL;
    arg_t arg;
    if(!go_member_is_default(m) || !dv) return 0;
    if(!(dv->type == ATV_FALSE
         || (dv->type == ATV_INTEGER && dv->value.v_integer == 0)))
        return 0;
    if(m->expr_type == A1TC_REFERENCE || m->meta_type == AMT_TYPEREF) {
        t = asn1f_find_terminal_type_ex(asn, ns, m);
        if(!t) return 0;
    }
    if(t->expr_type != ASN_BASIC_BOOLEAN && t->expr_type != ASN_BASIC_INTEGER
       && t->expr_type != ASN_BASIC_ENUMERATED)
        return 0;
    memset(&arg, 0, sizeof arg);
    arg.asn = asn;
    arg.ns = ns;
    arg.expr = m;
    arg.flags = (enum asn1c_flags)go_names_compiler_flags();
    return asn1c_default_callbacks_supported(&arg, m, &why)
           && (t->expr_type == ASN_BASIC_BOOLEAN
               || asn1c_type_fits_long(&arg, m) != FL_NOTFIT);
}

static void
written_mark(asn1p_t *asn, asn1_namespace_t *ns, asn1p_expr_t *e,
             struct written_marks *sv) {
    asn1p_expr_t *m;
    if(e->expr_type == ASN_CONSTR_SEQUENCE || e->expr_type == ASN_CONSTR_SET) {
        int ext_num = 1, ext_mode = 0;
        TQ_FOR(m, &(e->members), next) {
            written_save(sv, m);
            if(m->expr_type == A1TC_EXTENSIBLE) {
                if(ext_mode < 3) ext_mode++;
            } else if(m->expr_type == ASN_CONSTR_SEQUENCE
                      && (m->marker.flags & EM_OPTIONAL) && !m->Identifier) {
                char name[20];
                snprintf(name, sizeof name, "ext%d", ext_num++);
                m->Identifier = strdup(name);
                m->marker.flags |= EM_EXTENSION_GROUP;
            }
            if(ext_mode == 1)
                m->marker.flags |= EM_OMITABLE | EM_INDIRECT;
            if(written_default_by_value(asn, ns, m))
                m->marker.flags &= ~EM_INDIRECT;
        }
    }
    TQ_FOR(m, &(e->members), next) {
        if(go_is_struct_kind(m->expr_type) || go_is_list_kind(m->expr_type)
           || m->expr_type == ASN_CONSTR_CHOICE)
            written_mark(asn, ns, m, sv);
    }
}

static void
written_unmark(struct written_marks *sv) {
    size_t i;
    /* the Identifier made here is not freed: the walk may still name it */
    for(i = sv->n; i-- > 0;) {
        sv->v[i].e->Identifier = sv->v[i].identifier;
        sv->v[i].e->marker.flags = sv->v[i].flags;
    }
    free(sv->v);
}

/* The way to the alternative n of the open type member vm of holder, for
 * the Default funcs of the type alt written there (struct go_written). */
static void
written_path(struct go_written *w, const struct go_written *outer,
             const asn1p_expr_t *holder, const char *holder_cid,
             const asn1p_expr_t *vm, int n) {
    const asn1p_expr_t *anc[64], *e = holder;
    int na = 0, i;
    char step[24];
    for(; e->parent_expr && !(outer && e == outer->alt) && na < 64;
        e = e->parent_expr)
        anc[na++] = e;
    w->desc = calloc((size_t)na + (outer ? (size_t)outer->ndesc : 0) + 2,
                     sizeof(*w->desc));
    if(!w->desc) abort();
    w->ndesc = 0;
    if(outer && e == outer->alt) {
        w->start_cid = strdup(outer->start_cid);
        for(i = 0; i < outer->ndesc; i++)
            w->desc[w->ndesc++] = strdup(outer->desc[i]);
    } else {
        w->start_cid = na ? go_own_mkid((asn1p_expr_t *)(uintptr_t)e)
                          : strdup(holder_cid);
    }
    for(i = na - 1; i >= 0; i--) {
        w->desc[w->ndesc++] = go_dflt_step(anc[i]->parent_expr, anc[i]);
    }
    w->desc[w->ndesc++] = strdup(vm->Identifier ? vm->Identifier : "");
    snprintf(step, sizeof step, "#%d", n);
    w->desc[w->ndesc++] = strdup(step);
}

static void
written_path_free(struct go_written *w) {
    int i;
    for(i = 0; i < w->ndesc; i++) free(w->desc[i]);
    free(w->desc);
    free((char *)(uintptr_t)w->start_cid);
}

static void emit_value_inline_alt(struct walk_ctx *ctx, asn1p_expr_t *alt,
                                  const char *inline_go,
                                  const char *inline_cid,
                                  const char *parent_path,
                                  const char *altcid);
static void emit_value_pr_nothing(struct walk_ctx *ctx, const char *x_go,
                                  const char *x_cid, const char *parent_path);

/* The C name segment of the open type member: `__value` when the member is
 * named value, `__<member>` otherwise (the union is `struct <X>__<m>`, its
 * discriminant `<X>__<m>_PR`). Set by go_emit_spec. */
static char g_vseg[256] = "__value";


static char *
go_str_append_vseg(char *s, const char *suffix) {
    s = go_str_append(s, g_vseg);
    return suffix && *suffix ? go_str_append(s, suffix) : s;
}

/* True when `target` appears after the first extension marker (`...`) in
 * `seq->members`. */
static int
spec_member_in_ext(const asn1p_expr_t *seq, const asn1p_expr_t *target) {
    asn1p_expr_t *m;
    int in_ext = 0;
    if(!seq || !target) return 0;
    TQ_FOR(m, &(seq->members), next) {
        if(m->expr_type == A1TC_EXTENSIBLE) {
            in_ext = 1;
            continue;
        }
        if(m == target) return in_ext;
    }
    return 0;
}

/* True when an id or criticality member of an open-type envelope must be
 * refused: OPTIONAL and extension additions (including a DEFAULT in an
 * extension addition) are not supported. A DEFAULT member in the extension
 * root is accepted (it is a plain value in Go and C fills/omits it). */
static int
spec_member_refused_env(const asn1p_expr_t *seq, const asn1p_expr_t *m) {
    if((m->marker.flags & EM_OMITABLE) != EM_OMITABLE)
        return 0;
    if(go_member_is_default(m) && !spec_member_in_ext(seq, m))
        return 0;
    return 1;
}

/* The envelope members of a field-shaped specialization, found from the
 * component relation constraint rather than by name: X.681/X.682 constrain
 * no member or class field names. The open type member's `{@m}` names the
 * id member m; the criticality member is the one remaining member that
 * refers to a fixed-type class field (`C.&f`). *idm is NULL when the
 * constraint names no member of the SEQUENCE or SET (a dotted `@a.b` path
 * included); *critm is NULL when there is no such member; *many is set
 * when more than one member could be the criticality. */
/* The id member of a defined type that names the class field (Top ::=
 * CL.&id): its Go type is Top, not that of the class field */
static void
record_id_type(struct walk_ctx *ctx, asn1p_expr_t *id_mem) {
    asn1p_expr_t *t;
    if(!id_mem || go_construct_is_classfield_ref(id_mem)
       || go_construct_is_classfield_inl(id_mem) || !id_mem->reference)
        return;
    /* the type the walk of the member names its field by */
    t = asn1f_find_terminal_type_ex(ctx->asn, ctx->ns, id_mem);
    if(!t || !t->Identifier || !t->module) return;
    char *tgo = go_type_go(t);
    go_conv_record_ioc_id_type(tgo, t->module->ModuleName);
    free(tgo);
}

/* Whether no value of the id member is the id of the row: an id below 0 and a
 * member of a defined type which is unsigned (Top ::= CL.&id (0..MAX)). As in
 * C, such a row is never selected. */
static int
row_id_unheld(struct walk_ctx *ctx, asn1p_expr_t *id_mem, int64_t id) {
    asn1p_expr_t *t;
    const char *under;
    int save_nr, save_hit;
    if(id >= 0 || !id_mem || go_construct_is_classfield_ref(id_mem))
        return 0;
    t = asn1f_find_terminal_type_ex(ctx->asn, ctx->ns, id_mem);
    if(!t || t->expr_type != ASN_BASIC_INTEGER) return 0;
    save_nr = ctx->wide_nr;
    save_hit = ctx->wide_hit;
    ctx->wide_nr = 1;
    under = go_types_leaf_underlying(go_classify_leaf(ctx, t, NULL));
    ctx->wide_nr = save_nr;
    ctx->wide_hit = save_hit;
    return under && strcmp(under, "uint64") == 0;
}

/*
 * The value assignment a cell of a table refers to, with the same lookups as
 * the C backend (asn1c_ioc.c); a module may not import the value.
 */
static asn1p_expr_t *
cell_value_chased(struct walk_ctx *ctx, asn1p_expr_t *cv) {
    while(cv && cv->value && cv->value->type == ATV_REFERENCED) {
        asn1p_expr_t *nx = WITH_MODULE_NAMESPACE(
            cv->module, cv_ns,
            asn1f_lookup_symbol_ex(ctx->asn, cv_ns, cv,
                                   cv->value->value.reference));
        if(!nx)
            nx = asn1f_lookup_symbol_ex(ctx->asn, ctx->ns, cv,
                                        cv->value->value.reference);
        if(!nx) {
            /* sweep every module's namespace */
            asn1p_module_t *mscan;
            TQ_FOR(mscan, &(ctx->asn->modules), mod_next) {
                if(nx) break;
                nx = WITH_MODULE_NAMESPACE(
                    mscan, ms_ns,
                    asn1f_lookup_symbol_ex(ctx->asn, ms_ns, cv,
                                           cv->value->value.reference));
            }
        }
        if(!nx) break;
        cv = nx;
    }
    return cv;
}

/*
 * An object without a setting for the type field: its id is in the set and an
 * OPTIONAL open type may be absent with it (X.682 10.17).
 */
static void
record_bare_row(struct walk_ctx *ctx, const char *x_cid,
                struct asn1p_ioc_row_s *row, const char *id_field,
                asn1p_expr_t *id_mem) {
    for(size_t oc = 0; oc < row->columns; oc++) {
        struct asn1p_ioc_cell_s *cell = &row->column[oc];
        asn1p_expr_t *cv, *idt;
        char *pred = NULL;
        const char *why = NULL;
        int64_t id = 0;

        if(!cell->field || !cell->field->Identifier || !cell->value
           || strcmp(cell->field->Identifier, id_field) != 0)
            continue;
        cv = cell_value_chased(ctx, cell->value);
        if(!cv || !cv->value || cv->value->type == ATV_REFERENCED)
            return;
        idt = asn1f_find_terminal_type_ex(ctx->asn, ctx->ns, cv);
        if(!idt || idt->expr_type == ASN_BASIC_BIT_STRING)
            return; /* a BIT STRING key is refused */
        if(!ioc_id_pred(ctx, cell->field, cv, cv->value, &pred, &why)) {
            if(why || cv->value->type != ATV_INTEGER
               || cv->value->value.v_integer < INT64_MIN
               || cv->value->value.v_integer > INT64_MAX)
                return;
            id = (int64_t)cv->value->value.v_integer;
            if(row_id_unheld(ctx, id_mem, id)) return;
        }
        go_conv_record_ioc_bare_row(x_cid, id, pred);
        free(pred);
        return;
    }
}

/* The types the criticality can have, those of an enumeration or a number:
 * a value field of another type is an ordinary member */
static int
criticality_kind(const asn1p_expr_t *t) {
    return !t || t->expr_type == ASN_BASIC_INTEGER
           || t->expr_type == ASN_BASIC_ENUMERATED
           || t->expr_type == ASN_BASIC_BOOLEAN;
}

static void
spec_envelope_members(struct walk_ctx *ctx, asn1p_expr_t *seq,
                      asn1p_expr_t *open_member,
                      asn1p_expr_t **idm, asn1p_expr_t **critm, int *many) {
    *idm = NULL; *critm = NULL; *many = 0;
    /* several "@" (X.682 10.7): no one member selects the type, so no
     * dispatch on an id; the C tables compare them all */
    if(go_open_at_keys(open_member) > 1) return;
    const asn1p_constraint_t *cr =
        asn1p_get_component_relation_constraint(open_member->constraints);
    if(cr && cr->el_count >= 2 && cr->elements[1]
       && cr->elements[1]->value
       && cr->elements[1]->value->type == ATV_REFERENCED
       && cr->elements[1]->value->value.reference
       && cr->elements[1]->value->value.reference->comp_count >= 1) {
        const char *nm = go_open_at_path(open_member, 0);
        asn1p_expr_t *m;
        if(nm && !strchr(nm, '.'))
            TQ_FOR(m, &(seq->members), next)
                if(m->Identifier && strcmp(m->Identifier, nm) == 0
                   && m != open_member) { *idm = m; break; }
    }
    asn1p_expr_t *m;
    int critm_rel = 0;  /* *critm has a component relation */
    TQ_FOR(m, &(seq->members), next) {
        const asn1p_constraint_t *mcr;
        asn1p_expr_t *t;
        int rel;
        if(m == open_member || m == *idm) continue;
        if(!go_construct_is_classfield_fixedtype(m)
           && !go_construct_is_classfield_inl(m)) continue;
        /* the criticality is selected by the row of the id (a component
         * relation constraint, X.682 10.7, 10.20); a member typed by a
         * class field without a table constraint (d CE.&o) is an ordinary
         * member of the struct, and so is one which may be absent
         * (X.681 14.3 makes it a value of the field type either way) */
        mcr = asn1p_get_component_relation_constraint(m->constraints);
        if(!mcr)
            mcr = asn1p_get_component_relation_constraint(
                m->combined_constraints);
        if(!mcr || spec_member_refused_env(seq, m)) continue;
        /* a value field of another type is an ordinary member */
        t = asn1f_find_terminal_type_ex(ctx->asn, ctx->ns, m);
        if(!criticality_kind(t)) continue;
        rel = mcr->el_count > 1;
        if(!*critm || rel > critm_rel) {
            *critm = m;
            critm_rel = rel;
            *many = 0;
        } else if(rel == critm_rel) {
            *many = 1;
        }
    }
    if(*critm || !*idm) return;
    /* a criticality of a defined type (TopC ::= CL.&crit) whose class field
     * names its type: with one such member, the constructors set it too */
    TQ_FOR(m, &(seq->members), next) {
        asn1p_expr_t *t;
        if(m == open_member || m == *idm
           || m->expr_type != A1TC_REFERENCE
           || !asn1p_get_component_relation_constraint(m->constraints)
           || spec_member_refused_env(seq, m)
           || !go_member_class_field(ctx->asn, m))
            continue;
        t = asn1f_find_terminal_type_ex(ctx->asn, ctx->ns, m);
        if(!t || go_member_class_field(ctx->asn, t)
           || !criticality_kind(t))
            continue;
        if(*critm) { *critm = NULL; return; }
        *critm = m;
    }
}

/* The open-type member becomes the single `Value` field (the union holder) at
 * its place among the members, so that the Go structure and the Flat node list
 * the members in the order of the C structure. Returns -1 on a failure. */
static int
emit_spec_value_member(struct walk_ctx *ctx, const char *x_go,
                       const char *x_cid, const char *parent_path,
                       asn1p_expr_t *open_member) {
    /* The union holder.
     * goName = `Value` (the envelope's value slot, i.e. the field
     * `Value <X>Value`); the path leaf is the member's ASN.1 identifier so the
     * dump's provenance reflects the actual member (the index keys the field by
     * goName). struct-body stage: its field TYPE is the <X>Value union (by VALUE — the
     * envelope's value slot is the union struct itself
     * (`Value ActionToBeSetupItemIEsValue`). */
    {
        const char *leaf = open_member->Identifier ? open_member->Identifier
                                                   : "Value";
        char *path = go_make_path(parent_path, leaf);
        go_emit_name(ctx->bag, ctx->module, path, GK_FIELD,
                  go_mk_member(open_member), strdup("Value"));
        const char *vstars = go_member_stars(ctx, open_member, parent_path);
        if(ctx->bag->failed) {
            return -1;
        }
        char *ft = go_str_append(strdup(""), vstars);
        ft = go_str_append(ft, x_go);
        ft = go_str_append(ft, "Value");
        go_row_set_field_type(ctx->bag, ft);
        free(ft);
        if(go_member_is_open_default(open_member)) {
            go_note_default_value(ctx, open_member, parent_path,
                                  ctx->bag->n_rows - 1);
            if(ctx->bag->failed) return -1;
        }
        /* Flat: the value member nests the open-type
         * union INLINE ({present, alts...}) — the verbatim .h `value`
         * member. Mint the nested node (its cid = <x_cid>__value so the
         * present/alt primes below find it); the alt rows attach under it
         * via the _on handle the enclosing struct records. OWN the cid (the
         * GO_MKID static buffer aliases across the compound call). */
        {
            char *flat_vtok = go_mk_member(open_member);
            char *vx_cid = go_str_append(strdup(""), x_cid);
            vx_cid = go_str_append(vx_cid, "__value");
            int v_ix = go_flat_struct_nested(vx_cid, ctx->module);
            /* the value union IS a CHOICE layout ({present, alts}, present
             * first, exactly the .h `struct <X>__value` wrapper): the glue's
             * emit_nested dispatches on is_choice — without the flag the
             * union walked LINEARLY (fill/read of EVERY alt slot, nil *T
             * handed to the selected alt's fill, unselected pointer slots
             * deref'd on read: a PDU-envelope round trip faults at
             * decode).
             * flat_new_type dedups by (cid, module), so this mint lands the
             * flag ON the pre-minted node above — but go_flat_choice ALSO
             * re-binds the cur register to it; go_emit_spec's caller keeps
             * populating the ENCLOSING struct after this, so save/restore
             * cur around the call (the walk_names_child CHOICE arm's own
             * pattern). */
            {
                int save_fcur = go_flat_cur_get();
                go_flat_choice(vx_cid, ctx->module);
                go_flat_cur_restore(save_fcur);
            }
            go_flat_member_nested(v_ix, flat_vtok, *vstars == '*');
            free(flat_vtok); free(vx_cid);
        }
    }
    return 0;
}

/* go_emit_spec: the specialization names. X is the type's goName; the
 * specialization mints a named value union (GoName(X)+Value) with a discriminant
 * (GoName(X)+ValuePr), exactly as asn1c emits `struct <X>__value { union {...} }` +
 * `enum <X>__value_PR {...}`. spec-key = the type name itself (GoName(X)). The
 * value-union alt fields + their choice-constants come from the object set the
 * &Value resolves to; those are emitted by emit_spec_value_alts when the
 * open-type member is available.
 *
 * A field-shaped specialization is a STRUCT (named GoName(X)), so in addition
 * to the spec-key/value/pr + value-union-alts, it carries STRUCT FIELD rows for
 * its envelope members — exactly as a plain SEQUENCE does. The real C
 * struct `typedef struct <X> { <id|procedureCode>; <criticality>; struct <X>
 * __value { ... } value; asn_struct_ctx_t _asn_ctx; }` carries the envelope
 * members and the `value` wrapper; the Go struct is
 * `{ Id|ProcedureCode; Criticality; Value <X>Value }` — the envelope members as
 * fields, the `value` wrapper as ONE `Value` field typed by the union. The
 * discriminant `present` lives on the <X>Value UNION (not on the IEs struct), so
 * it is NOT a field here (it is emitted as a choice-const + union alt field in
 * emit_spec_value_alts). The rule: a field-shaped specialization
 * is a type, so it is emitted as a struct with field rows for its members.
 *
 * Fail loud if the specialization has NO open-type &Value member (the one shape
 * invariant rests on): a field-shaped spec without it is an unforeseen
 * structure (file a Q; do not silently mis-emit). */
static void
emit_spec_impl(struct walk_ctx *ctx, const char *x_go, const char *x_cid,
               const char *parent_path, asn1p_expr_t *seq_terminal,
               int nested);

/* g_vseg belongs to the specialization that is being emitted: one that is
 * emitted below it (in an alternative of its open type) sets its own. */
static void
emit_spec_keep_vseg(struct walk_ctx *ctx, const char *x_go, const char *x_cid,
                    const char *parent_path, asn1p_expr_t *seq_terminal,
                    int nested) {
    char save_vseg[sizeof g_vseg];
    memcpy(save_vseg, g_vseg, sizeof g_vseg);
    emit_spec_impl(ctx, x_go, x_cid, parent_path, seq_terminal, nested);
    memcpy(g_vseg, save_vseg, sizeof g_vseg);
}

void
go_emit_spec(struct walk_ctx *ctx, const char *x_go, const char *x_cid,
          const char *parent_path, asn1p_expr_t *seq_terminal) {
    emit_spec_keep_vseg(ctx, x_go, x_cid, parent_path, seq_terminal, 0);
}

/* An inline SEQUENCE, SET or extension addition group with an open type
 * member: the same names as a field-shaped assignment, for a struct whose
 * row, Go struct scope and Flat node the caller opened already. */
void
go_emit_spec_nested(struct walk_ctx *ctx, const char *x_go, const char *x_cid,
                    const char *parent_path, asn1p_expr_t *seq_terminal) {
    emit_spec_keep_vseg(ctx, x_go, x_cid, parent_path, seq_terminal, 1);
}

static void
emit_spec_impl(struct walk_ctx *ctx, const char *x_go, const char *x_cid,
               const char *parent_path, asn1p_expr_t *seq_terminal,
               int nested) {
    /* a field-shaped specialization's names belong in X's module — the
     * module that DEFINES the bound object set — NOT ctx->module (the template's
     * module: asn1c attaches every clone's module back-pointer to the parameter-
     * ized type's home, e.g. the container module for all ProtocolIE-Field clones).
     * Resolve X's module from the IOC objset (the same resolution emit_spec_
     * value_alts makes) and rebind ctx->module to it for the whole spec emit, so
     * every go_emit_name in this function AND emit_spec_value_alts attributes to X.
     * Falls back to ctx->module if the objset is unresolvable (a degenerate spec
     * with no object rows — emit_spec_value_alts then emits PrNothing only). */
    asn1c_ioc_table_and_objset_t ioc;
    {
        arg_t a;
        memset(&a, 0, sizeof a);
        a.asn = ctx->asn;
        a.ns = ctx->ns;
        a.expr = seq_terminal;
        ioc = asn1c_get_ioc_table(&a);
    }
    const char *save_module = ctx->module;
    if(!nested && ioc.objset && ioc.objset->module
       && ioc.objset->module->ModuleName)
        ctx->module = ioc.objset->module->ModuleName;

    char *path_key = strdup(parent_path);

    /* spec-key: GoName(X). rawCid = the real C struct identifier of the clone
     * (asn1c's `typedef struct <X_cid> {...} <X_cid>_t;` — the verbatim tag,
     * underscore-preserving, e.g. Action_ToBeSetup_ItemIEs, NOT the
     * _-collapsed Go name ActionToBeSetupItemIEs). */
    if(!nested) {
    go_emit_name(ctx->bag, ctx->module, path_key, GK_SPEC_KEY,
              go_own(x_cid), strdup(x_go));
    /* struct-body stage: the specialization's Go struct (envelope + the Value union
     * holder) — the field rows below attach to this scope. */
    go_row_set_is_struct(ctx->bag);
    /* Flat: the field-shaped spec IS a Flat struct
     * in X's module ({id/procedureCode, criticality, value{present,alts}}),
     * the PFX_Action_ToBeSetup_ItemIEs_flat / <Msg>_IEs_flat
     * shape. Members land on it through the envelope walk below. */
    (void)go_flat_struct(x_cid, ctx->module);
    go_flat_label_cur(seq_terminal->Identifier);   /* td->name label */

    /* The struct's field scope is this specialization; reset before the envelope
     * member walk so struct-scoped field names collide only with siblings of THIS
     * struct. */
    go_reset_field_scope(ctx->bag);
    go_struct_scope_open(ctx->bag, x_go);
    }

    /* Envelope field rows: walk the specialization SEQUENCE's members and emit a
     * `field` for each PLAIN envelope member (id/procedureCode/criticality) AND
     * for the open-type `value` member (which becomes the single `Value` field).
     * The open-type member is itself a member of the SEQUENCE body; detect it
     * with go_construct_is_open_type (the same test the classify walk uses). An
     * open-type member does not carry the envelope; it becomes `Value` (typed by
     * the <X>Value union emitted below). */
    asn1p_expr_t *open_member = NULL;
    asn1p_expr_t *mem;
    asn1p_expr_t *env_id = NULL, *env_crit = NULL;
    int value_nest = -1;    /* the Flat node of the value union */
    int several_at = 0;     /* a relation with several "@" (X.682 10.7) */
    {
        /* the id and the criticality of the open type: a member typed by a
         * class field that is neither is an ordinary member */
        asn1p_expr_t *om;
        int env_many = 0;
        TQ_FOR(om, &(seq_terminal->members), next)
            if(go_construct_is_open_type(om)) break;
        if(om) {
            spec_envelope_members(ctx, seq_terminal, om, &env_id, &env_crit,
                                  &env_many);
            several_at = go_open_at_keys(om) > 1;
        }
    }
    TQ_FOR(mem, &(seq_terminal->members), next) {
        if(go_construct_is_open_type(mem)) {
            if(open_member) {
                fprintf(stderr,
                        "asn1cgo: open type %s of %s: a second open type "
                        "member %s (more than one open type member is not "
                        "supported by the Go backend) (module %s)\n",
                        open_member->Identifier ? open_member->Identifier : "?",
                        x_go, mem->Identifier ? mem->Identifier : "?",
                        ctx->module ? ctx->module : "?");
                ctx->bag->failed = 1;
                ctx->module = save_module;
                return;
            }
            open_member = mem;
            /* the single `Value` field, here, at the member's place */
            {
                char *vt_ = go_mk_suffix(open_member);
                snprintf(g_vseg, sizeof g_vseg, "__%s", vt_ ? vt_ : "value");
                free(vt_);
            }
            if(emit_spec_value_member(ctx, x_go, x_cid, parent_path,
                                      open_member) < 0) {
                ctx->module = save_module;
                return;
            }
            value_nest = go_flat_last_nest_get();
            continue;
        }
        /* The extension marker is no member: it has no Go field. */
        if(mem->expr_type == A1TC_EXTENSIBLE) continue;
        /* Any other member that is not a class field reference (the id and
         * the criticality are): an ordinary member, walked as the member of
         * a plain SEQUENCE is (names, Flat member, DEFAULT value). */
        /* (with several "@" there is no envelope: a class field member is
         * ordinary too, and keeps its OPTIONAL) */
        if((!go_construct_is_classfield_ref(mem)
            || several_at
            || (env_id && mem != env_id && mem != env_crit)
            /* the id is outside: an OPTIONAL one stays a pointer */
            || (!env_id && spec_member_refused_env(seq_terminal, mem)))
           && mem->expr_type != A1TC_EXTENSIBLE) {   /* also the inline one */
            const char *save_pgo = ctx->parent_go;
            const char *save_pcid = ctx->parent_cid;
            ctx->parent_go = x_go;
            ctx->parent_cid = x_cid;
            char *cp = go_make_path(parent_path,
                                    mem->Identifier ? mem->Identifier : "?");
            int rc = go_walk_names_child(ctx, mem, cp, x_go, x_cid);
            free(cp);
            ctx->parent_go = save_pgo;
            ctx->parent_cid = save_pcid;
            if(rc < 0 || ctx->bag->failed) {
                ctx->bag->failed = 1;
                ctx->module = save_module;
                return;
            }
            continue;
        }
        if(go_emit_classfield_member(ctx, mem, parent_path, "") < 0) {
            ctx->module = save_module;
            return;
        }
    }

    /* a member after the open type (an inline SEQUENCE, SET or CHOICE, as
     * the one that holds the id of `{@n.id}`) minted its own nested node:
     * the value union's rows go on its node again */
    if(value_nest >= 0) go_flat_last_nest_set(value_nest);

    /* A field-shaped spec without an open-type &Value member is
     * an unforeseen structure — fail loud and file a Q rather than emit a struct
     * with no Value union. go_is_field_shaped_spec already guaranteed one existed at
     * the call site, so this is a consistency guard. */
    if(!open_member) {
        fprintf(stderr,
                "asn1cgo: field-shaped specialization %s has no open-type &Value "
                "member in module %s: %s\n",
                ctx->module ? ctx->module : "?", ctx->module ? ctx->module : "?",
                parent_path ? parent_path : "?");
        ctx->bag->failed = 1;
        ctx->module = save_module;
        return;
    }
    /* spec-value: GoName(X)+Value — the open-type value union. rawCid = <X_cid>__value
     * (the real asn1c `struct <X_cid>__value {...}` wrapper tag). struct-body stage: the
     * UNION is a struct too (Present + one pointer field per alt — the pointer-per-alt form
     * alt fields emit_spec_value_alts records in the x_go+"Value" scope).
     * go_emit_name takes ownership of `go` (add_row retains it). */
    {
        char *go = go_str_append(strdup(""), x_go);
        go = go_str_append(go, "Value");
        char *raw = go_str_append(strdup(""), x_cid);
        raw = go_str_append_vseg(raw, "");
        char *path = go_make_path(parent_path, "Value");
        go_emit_name(ctx->bag, ctx->module, path, GK_SPEC_VALUE, raw, go);
        go_row_set_is_struct(ctx->bag);
    }
    /* spec-pr: GoName(X)+ValuePr — the union discriminant type. rawCid =
     * <X_cid>__value_PR (the real asn1c `typedef enum <X_cid>__value_PR` tag). */
    {
        char *go = go_str_append(strdup(""), x_go);
        go = go_str_append(go, "ValuePr");
        char *raw = go_str_append(strdup(""), x_cid);
        raw = go_str_append_vseg(raw, "_PR");
        char *path = go_make_path(parent_path, "ValuePr");
        go_emit_name(ctx->bag, ctx->module, path, GK_SPEC_PR, raw, go);
    }

    /* value-union alt fields + choice-consts + PrNothing. The alts are the
     * &Value column cells of the object set the specialization binds to, exactly
     * as asn1c_C.c asn1c_lang_C_OpenType:1090-1101 iterates ioct->row[r]->column[
     * col]->value to build the open-type CHOICE. We resolve that object set via
     * asn1c_get_ioc_table (the same call the C backend makes), find the "Value"
     * column (mirroring find_column_index at asn1c_C.c:1049), and emit one
     * choice-const + field per distinct alt. */
    emit_spec_value_alts(ctx, x_go, x_cid, parent_path, seq_terminal);
    ctx->module = save_module;
}

/* The members of a type written in an object of an open type's object set
 * (TYPE SEQUENCE { o E, n INTEGER }) that refer to a type that can contain
 * the type with the open type again are pointers in the C structure (the
 * generator treats them like the alternatives themselves, asn1c_C.c).
 * They are marked EM_INDIRECT | EM_UNRECURSE as a recursion of an ordinary
 * member is, for the walk of the members that follows. With `sv` the old
 * flags are kept (the nodes are shared between holders): restore them with
 * open_ptr_members_restore(). */
struct open_ptr_saved {
    asn1p_expr_t *e;
    int flags;
};
struct open_ptr_list {
    struct open_ptr_saved *v;
    size_t n, cap;
};

static void
open_ptr_members(struct walk_ctx *ctx, asn1p_expr_t *holder, asn1p_expr_t *e,
                 struct open_ptr_list *sv) {
    asn1p_expr_t *m;
    TQ_FOR(m, &(e->members), next) {
        if(m->expr_type == A1TC_EXTENSIBLE) continue;
        if(m->expr_type == A1TC_REFERENCE) {
            arg_t parg;
            memset(&parg, 0, sizeof parg);
            parg.asn = ctx->asn;
            parg.ns = ctx->ns;
            parg.expr = m;
            if(!(m->marker.flags & EM_INDIRECT)
               && asn1c_open_alt_is_pointer(&parg, holder, m)) {
                if(sv) {
                    if(sv->n == sv->cap) {
                        size_t nc = sv->cap ? sv->cap * 2 : 8;
                        void *np = realloc(sv->v, nc * sizeof(*sv->v));
                        if(!np) abort();
                        sv->v = np;
                        sv->cap = nc;
                    }
                    sv->v[sv->n].e = m;
                    sv->v[sv->n].flags = m->marker.flags;
                    sv->n++;
                }
                m->marker.flags |= EM_INDIRECT | EM_UNRECURSE;
            }
        } else if(go_is_struct_kind(m->expr_type)
                  || m->expr_type == ASN_CONSTR_CHOICE) {
            open_ptr_members(ctx, holder, m, sv);
        }
    }
}

static void
open_ptr_members_restore(struct open_ptr_list *sv) {
    size_t i;
    for(i = 0; i < sv->n; i++) sv->v[i].e->marker.flags = sv->v[i].flags;
    free(sv->v);
    sv->v = NULL;
    sv->n = sv->cap = 0;
}

/* emit_spec_value_alts: enumerate the open-type value-union alternatives of a
 * field-shaped specialization and emit their choice-const + field rows, plus the
 * PrNothing discriminant. The alts = the object-set &Value column cells; mirrors
 * asn1c_C.c:1090-1101. The value union's discriminant is <X>+"ValuePr"; the alts
 * are one field each, struct-scoped to the union. rawCids use the real C-ident
 * prefix x_cid (the verbatim <X_cid>__value_PR[_NOTHING|_<AltCid>] tokens). */
static void
emit_spec_value_alts(struct walk_ctx *ctx, const char *x_go,
                     const char *x_cid, const char *parent_path,
                     asn1p_expr_t *seq_terminal) {
    /* Resolve the object set the specialization binds. asn1c_get_ioc_table walks
     * the SEQUENCE's members for a component-relation constraint and returns its
     * IOC table (asn1c_ioc.c:67); it needs a minimal arg_t carrying asn/ns/expr
     * = the specialization SEQUENCE. */
    arg_t arg;
    memset(&arg, 0, sizeof arg);
    arg.asn = ctx->asn;
    arg.ns = ctx->ns;
    arg.expr = seq_terminal;
    asn1c_ioc_table_and_objset_t ioc = asn1c_get_ioc_table(&arg);
    /* No object rows (an empty set, `{ ... }`): the C value union still has
     * its `present` member (asn1c_lang_C_type_CHOICE emits it for zero
     * alternatives too), so the Present field and the flat present member
     * below are emitted as for any set; only the alt loop is skipped. */
    int no_rows = (!ioc.ioct || ioc.ioct->rows == 0);

    /* The open-type member decides WHICH class-field column holds the alts.
     * ProtocolIE-Field's value member references &Value; an envelope's value
     * member references &InitiatingMessage / &SuccessfulOutcome / ... The field
     * name is component[1] of the member's reference; the IOC row stores each
     * class-field under "&<field>". The union name is <X>+"Value" regardless
     * (cf. InitiatingMessageValuePr<X>). */
    asn1p_expr_t *valmember = go_is_field_shaped_spec(seq_terminal);
    /* components[1].name already carries the leading '&' ("&Value",
     * "&InitiatingMessage"), exactly as the IOC row's field Identifier does — so
     * use it verbatim (no re-prefixing). */
    char wantcol[128] = "&Value";
    if(valmember && valmember->reference
       && valmember->reference->comp_count >= 2
       && valmember->reference->components[1].name) {
        snprintf(wantcol, sizeof wantcol, "%s",
                 valmember->reference->components[1].name);
    }
    ssize_t col = -1;
    for(size_t c = 0; !no_rows && c < ioc.ioct->row[0]->columns; c++) {
        if(ioc.ioct->row[0]->column[c].field
           && ioc.ioct->row[0]->column[c].field->Identifier
           && strcmp(ioc.ioct->row[0]->column[c].field->Identifier, wantcol) == 0) {
            col = (ssize_t)c;
            break;
        }
    }
    (void)arg;
    if(col < 0 && !no_rows) {
        emit_value_pr_nothing(ctx, x_go, x_cid, parent_path);
        return;
    }
    /* The union struct opens its scope right after the PrNothing block below;
     * the early return here leaves no open scope (an empty union's fields are
     * none; emit_value_pr_nothing only writes a const row). */

    /* PrNothing first, then one choice-const + one field per distinct alt
     * (asn1c dedups by Identifier at asn1c_C.c:1096-1097). The field scope is the
     * whole value union, so reset once. The alt's C union-member token is
     * GO_MKID(cell value); its Go field = GoName(token). The choice-const is
     * <X>+"ValuePr" + GoName(token) (the discriminant-const form for owner
     * <X>Value). rawCids use x_cid (the real <X_cid>__value_PR token).
     *
     * struct-body stage: the union's own fields open a struct scope under <X>Value —
     * the alt fields (and Present, emitted by the first alt's row order below
     * — see go_emit_choice's Present row; here the union carries ONLY the alt
     * pointers, the discriminant lives on the union's Go struct as `Present`,
     * which go_emit_name<GK_FIELD> records through the open scope) attach to it. */
    go_reset_field_scope(ctx->bag);
    {
        char *owner = go_str_append(strdup(""), x_go);
        owner = go_str_append(owner, "Value");
        go_struct_scope_open(ctx->bag, owner);
        free(owner);
        /* The union's `Present` discriminant field (the holder), rawCid
         * the real `present` member token — same rule as go_emit_choice's. Its
         * PATH leaf keys it under the union's own dump scope (parent_path +
         * "Value" + "Present"), mirroring the index bucketing (the wrapper's
         * `present` member routes to the compounded <X>Value owner); an
         * envelope-scoped path would attribute it to the IEs struct, which
         * carries no Present (the envelope is {Id, Criticality,
         * Value}). */
        {
            char *base = go_make_path(parent_path, "Value");
            char *path = go_make_path(base, "Present");
            free(base);
            go_emit_name(ctx->bag, ctx->module, path, GK_FIELD,
                      strdup("present"), strdup("Present"));
            char *pt = go_str_append(strdup(""), x_go);
            pt = go_str_append(pt, "ValuePr");
            go_row_set_field_type(ctx->bag, pt);
            free(pt);
            /* Flat: the union's present member (int32) lands on the
             * nested __value node (the register — cur is the ENCLOSING
             * spec struct here). display label: the open-type VALUE member's
             * td-member name ("value" — the &Value/&InitiatingMessage
             * Identifier names the class FIELD, not this member). */
            go_flat_member_prim_on(-1, "int32_t", "present", 0);
            go_flat_label_last_member(valmember && valmember->Identifier
                                      ? valmember->Identifier : "value");
        }
    }
    /* PrNothing discriminant const, value 0, in this module (module already
     * rebound to X's by go_emit_spec). */
    {
        char *raw = go_str_append(strdup(""), x_cid);
        raw = go_str_append_vseg(raw, "_PR_NOTHING");
        char *go = go_str_append(strdup(""), x_go);
        go = go_str_append(go, "ValuePrNothing");
        char *type_go = go_str_append(strdup(""), x_go);
        type_go = go_str_append(type_go, "ValuePr");
        char *path = go_make_path(parent_path, "ValuePrNothing");
        go_emit_name(ctx->bag, ctx->module, path, GK_CHOICE_CONST, raw, go);
        /* Value 0: NOTHING heads the __value_PR enum (asn1c_C.c:2842-2843,
         * the indexToPresence table: NOTHING first, then one entry per object
         * row — the row ORDER is the numbering, i.e. the same order the alt
         * loop below walks). */
        go_row_set_const(ctx->bag, "0", type_go);
        free(type_go);
    }
    /* Iterate rows, dedup by the alt's ASN.1 Identifier exactly as asn1c does
     * (asn1c_C.c:1096 asn1p_lookup_child — duplicate &Value rows collapse to one
     * alt). Without this, extensible object sets with repeated Value members
     * produce spurious per-name collisions. */
    const asn1p_expr_t **seen = NULL;
    char **seen_id = NULL;
    size_t n_seen = 0, cap_seen = 0;
    asn1p_expr_t *named_alts = asn1p_expr_new(seq_terminal->_lineno,
                                              seq_terminal->module);
    if(!named_alts) abort();
    named_alts->meta_type = AMT_TYPE;
    named_alts->expr_type = ASN_CONSTR_CHOICE;
    /* leaf-stage body data: the __value_PR value is the alt's DEDUPED SEQUENCE
     * position (PrNothing=0 above, then 1,2,...), mirroring asn1c's own
     * numbering (asn1c_C.c:2842-2852 indexToPresence: NOTHING first, then one
     * entry per object row in set order; the open-type CHOICE members are
     * cloned in that same deduped row order — asn1c_lang_C_OpenType:1086-1092
     * — and the _PR enum carries no explicit values, so implicit numbering IS
     * the row order). Verified non-sequential case: InitiatingMessage__value_
     * PR_ErrorIndication = 23 (row 23 of an ELEMENTARY-PROCEDURES set) while
     * procedureCode(id-ErrorIndication) = 2 — InitiatingMessage.h:88-110. */
    int value_seq = 0;
    /* the Go names of the alternatives (deduped rows), to pick the Go name
     * of the Unknown alternative of -fopen-type-unknown clear of them */
    char **alt_gos = NULL;
    size_t n_alt_gos = 0;
    /* the envelope members, from the component relation constraint */
    asn1p_expr_t *id_mem = NULL, *crit_mem = NULL;
    int crit_many = 0;
    char *id_field = NULL, *crit_field = NULL;  /* "&code" ... column names */
    char *id_tok = NULL, *crit_tok = NULL, *val_tok = NULL;
    char *id_gonm = NULL, *crit_gonm = NULL;
    int crit_plain = 0;  /* converted as an ordinary member */
    int env_refused = 0;
    int cross = 0;   /* the id is a member of another struct */
    if(!no_rows && valmember) {
        spec_envelope_members(ctx, seq_terminal, valmember, &id_mem, &crit_mem,
                              &crit_many);
        /* the constraint names a component of an enclosing type: a member of
         * this struct with the same name is not the id (X.682 10.10 a)) */
        if(id_mem && go_open_at_outer(valmember, 0)) id_mem = NULL;
        const char *what = NULL;
        /* a value set field selects no single alternative (X.682 10.19 b):
         * no id dispatch, as for an id of another struct */
        const char *key_field =
            id_mem ? go_member_class_field(ctx->asn, id_mem) : NULL;
        for(size_t c = 0; key_field && !no_rows
                          && c < ioc.ioct->row[0]->columns; c++) {
            const asn1p_expr_t *f = ioc.ioct->row[0]->column[c].field;
            if(f->expr_type == A1TC_CLASSFIELD_FTVSFS
               && !strcmp(f->Identifier, key_field)) {
                id_mem = NULL;
                break;
            }
        }
        if(!id_mem) {
            /* an inline SEQUENCE, SET or group whose open type names an
             * id of another struct: no id dispatch in this struct (the id
             * is an ordinary member of the other one) */
            cross = 1;
            val_tok = go_mk_member(valmember);
            /* the generic conversion of the struct names the value union
             * node <cid>__value: its C name is <cid>__<member> */
            go_conv_record_cross(x_cid, val_tok);
        } else if(!go_member_class_field(ctx->asn, id_mem))
            what = "the member named by the component relation constraint "
                   "is not a member of the SEQUENCE or SET that refers to "
                   "a class field";
        else if(crit_many)
            what = "more than one member besides the id and the open type "
                   "refers to a class field";
        else if(spec_member_refused_env(seq_terminal, id_mem))
            what = "the id member is an extension addition or OPTIONAL "
                   "(not supported by the Go backend)";
        if(cross) {
            /* nothing more to read off the members */
        } else if(what) {
            fprintf(stderr,
                    "asn1cgo: open type %s of %s: %s (module %s)\n",
                    valmember->Identifier ? valmember->Identifier : "?",
                    x_go, what, ctx->module ? ctx->module : "?");
            ctx->bag->failed = 1;
            env_refused = 1;
        } else {
            id_field = strdup(go_member_class_field(ctx->asn, id_mem));
            id_tok = go_mk_member(id_mem);
            id_gonm = go_cid_to_go_name(GO_MKID(id_mem));
            val_tok = go_mk_member(valmember);
            if(crit_mem) {
                crit_field = strdup(go_member_class_field(ctx->asn, crit_mem));
                crit_tok = go_mk_member(crit_mem);
                crit_gonm = go_cid_to_go_name(GO_MKID(crit_mem));
                /* the criticality slot is that of an enumeration: a number
                 * or a BOOLEAN keeps its own width and type */
                asn1p_expr_t *ct_ = asn1f_find_terminal_type_ex(
                    ctx->asn, ctx->ns, crit_mem);
                crit_plain = ct_
                             && (ct_->expr_type == ASN_BASIC_BOOLEAN
                                 || ct_->expr_type == ASN_BASIC_INTEGER);
            }
        }
    }
    for(size_t r = 0; !no_rows && !env_refused && r < ioc.ioct->rows; r++) {
        struct asn1p_ioc_cell_s *cell = &ioc.ioct->row[r]->column[col];
        if(!cell->value && !cross)
            record_bare_row(ctx, x_cid, ioc.ioct->row[r], id_field, id_mem);
        if(!cell->value || !cell->value->Identifier)
            continue;
        size_t s;
        for(s = 0; s < n_seen; s++)
            if(asn1c_open_type_same(ctx->asn, seen[s], cell->value)) break;
        int dedup_alt = (s < n_seen);
        /* dedupeded alts reuse the alt's original _PR slot (the alt was
         * emitted when first seen); new alts take the next sequence
         * position. Positioned BEFORE the seen[] append so the first
         * occurrence's slot is 1 (row order), matching ++value_seq below. */
        int present_val = dedup_alt ? (int)(s + 1) : (int)(n_seen + 1);
        if(!dedup_alt) {
            if(n_seen + 1 > cap_seen) {
                size_t nc = cap_seen ? cap_seen * 2 : 8;
                const asn1p_expr_t **np = realloc(seen, nc * sizeof(*seen));
                char **ni = realloc(seen_id, nc * sizeof(*seen_id));
                if(!np || !ni) abort();
                seen = np;
                seen_id = ni;
                cap_seen = nc;
            }
            seen[n_seen++] = cell->value;
        }
        /* the name of the alternative, as C gives it (a second one of a
         * name has the _N suffix) */
        if(!dedup_alt) {
            asn1p_expr_t *m = asn1p_expr_clone(cell->value, 0);
            if(!m) abort();
            asn1c_open_type_name_alternative(ctx->asn, named_alts, m);
            asn1p_expr_add(named_alts, m);
            seen_id[n_seen - 1] = m->Identifier;
        }
        char *alt_id = seen_id[s];
        /* Conv (the IOC rule): record this IOC dispatch row — id/criticality off
         * the row's earlier columns (INTEGER cells: the value via
         * value->value.v_integer; criticality's Criticality numbering
         * reject=0/ignore=1/notify=2 — the enumerand's own ASN.1 value),
         * present = the deduped alt sequence position (1,2,...; the same
         * value ++value_seq renders below), alt_token = the union member
         * token, alt_msg = the payload's own prefixed cid (GO_MKID of the
         * chased terminal). The envelope marker (procedure-dispatch) keys on the id
         * member: column 0 of an ELEMENTARY-PROCEDURES row is
         * &procedureCode, of a PROTOCOL-IES row &id.
         *
         * The id and criticality columns are the class fields the id and
         * criticality members of the SEQUENCE or SET refer to (the member
         * the component relation constraint's @ names, and the other
         * member that refers to a class field): their spelling is the
         * user's. A class without a criticality member is a SUPPORTED
         * shape (rows carry no criticality; the constructors omit the
         * field). */
        {
            int64_t row_id = -1, row_crit = -1;
            int row_id_set = 0;    /* row_id was read (-1 is a valid id) */
            int row_id_range = 0;  /* an id outside the int64 range */
            int row_id_bits = 0;   /* an id that is a BIT STRING value */
            char *row_id_pred = NULL;      /* an id that is no integer */
            const char *row_id_why = NULL; /* ... that is not supported */
            const char *row_id_member = id_tok;
            char *id_gov = NULL;   /* Go name of the id column's declared type */
            char *crit_gov = NULL; /* ... of &criticality; NULL = no column */
            char crit_lit[32] = ""; /* its value, if no enumerand */
            int crit_unset = 0;     /* no Go literal: left to the caller */
            int unknown_col = 0;
            int id_literal = 0;    /* the id cell is a bare INTEGER literal */
            /* the object has no setting for the key field, which is
             * OPTIONAL (X.681 13.1): no key value selects it, so it has
             * no dispatch row (X.682 10.19) */
            int key_absent = 0;
            /* scan every column EXCEPT the value column — procedure-dispatch rows place
             * &procedureCode/&criticality AFTER the &InitiatingMessage col */
            for(size_t oc = 0; oc < ioc.ioct->row[r]->columns; oc++) {
                if((ssize_t)oc == col) continue;
                struct asn1p_ioc_cell_s *ocell =
                    &ioc.ioct->row[r]->column[oc];
                if(!cross && ocell->field && ocell->field->Identifier
                   && !ocell->value
                   && strcmp(ocell->field->Identifier, id_field) == 0)
                    /* a set none of whose objects has the key is
                     * refused below: it has no dispatch row at all */
                    key_absent = ioc_key_given(ioc.ioct, oc);
                if(!ocell->field || !ocell->field->Identifier
                   || !ocell->value || !ocell->value->Identifier)
                    continue;
                const char *fid = ocell->field->Identifier;
                /* the cell value: an INTEGER literal (id-dispatch &id rows) or a
                 * REFERENCE to a value assignment (procedure-dispatch: PROCEDURE CODE
                 * id-Subscription — chase the terminal for the integer;
                 * CRITICALITY reject is an ENUMERATED reference likewise). */
                /* VALUE-ASSIGNMENT chase (id-dispatch and procedure-dispatch id cells): the cell
                 * value references a value assignment (id-RequestID ::=
                 * 29 / id-Subscription ::= 8). Resolve by the SAME
                 * read-only lookup chain the C backend's IOC emitter uses
                 * (asn1c_ioc.c:161-171 — asn1f_lookup_symbol_ex loop until
                 * the value is not ATV_REFERENCED); NOT asn1f_find_terminal_
                 * value (it resolves in place and re-fatal'd the C naming
                 * pass on such modules). */
                asn1p_expr_t *cv = cell_value_chased(ctx, ocell->value);
                asn1p_value_t *v = cv && cv->value
                                  && cv->value->type != ATV_REFERENCED
                                       ? cv->value : NULL;
                if(!cross && strcmp(fid, id_field) == 0) {
                    asn1p_expr_t *idt_ = cv && v
                        ? asn1f_find_terminal_type_ex(ctx->asn, ctx->ns, cv)
                        : NULL;
                    if(v && idt_ && idt_->expr_type == ASN_BASIC_BIT_STRING) {
                        row_id_bits = 1;
                        row_id_set = 1;
                    } else if(v && ioc_id_pred(ctx, ocell->field, cv, v,
                                               &row_id_pred, &row_id_why)) {
                        row_id = 0;
                        row_id_set = 1;
                    } else if(v) {
                        if(v->value.v_integer < INT64_MIN
                           || v->value.v_integer > INT64_MAX)
                            row_id_range = 1;
                        row_id = (int64_t)v->value.v_integer;
                        row_id_set = 1;
                    }
                    free(id_gov);
                    id_gov = column_governing_go(ctx, ocell->field);
                    asn1p_expr_t *col_m_ = TQ_FIRST(&ocell->field->members);
                    asn1p_expr_t *col_t_ = col_m_
                        ? asn1f_find_terminal_type_ex(ctx->asn, ctx->ns, col_m_)
                        : NULL;
                    id_literal = cell_id_is_literal(cv)
                                 || column_is_inline(ctx, ocell->field)
                                 || cell_id_is_named_number(cv, v, col_t_);
                } else if(crit_field && strcmp(fid, crit_field) == 0) {
                    asn1p_expr_t *cdecl_ = TQ_FIRST(&ocell->field->members);
                    if(cdecl_ && !cdecl_->Identifier
                       && cdecl_->expr_type == ASN_BASIC_ENUMERATED) {
                        /* an ENUMERATED written in the class field: its
                         * values have no Go type to name a constant by */
                        unknown_col = 1;
                        fprintf(stderr,
                                "asn1cgo: object class field %s of object "
                                "set %s has an inline ENUMERATED type, which "
                                "the Go backend does not support as the "
                                "criticality of an open type (module %s)\n",
                                fid,
                                ioc.objset && ioc.objset->Identifier
                                    ? ioc.objset->Identifier : "?",
                                ctx->module ? ctx->module : "?");
                    }
                    if(v) row_crit = (int64_t)v->value.v_integer;
                    free(crit_gov);
                    crit_gov = column_governing_go(ctx, ocell->field);
                    /* the second value field need not be ENUMERATED */
                    if(v) crit_unset = !column_literal(ctx, ocell->field, v,
                                                       crit_lit,
                                                       sizeof crit_lit,
                                                       &row_crit);
                }
                /* any other column (&presence, the sibling message columns
                 * of a procedure-dispatch class, a class field no member
                 * refers to) takes no part in the dispatch */
            }
            /* the alt payload's own cid: GO_MKID of the chased terminal of
             * the &Value cell (a named message type in this spec) */
            const char *amsg = "";
            {
                asn1p_expr_t *vt_ = cell->value;
                if(vt_->expr_type == A1TC_REFERENCE
                   || vt_->meta_type == AMT_TYPEREF) {
                    asn1p_expr_t *t_ =
                        asn1f_find_terminal_type_ex(ctx->asn, ctx->ns, vt_);
                    if(t_) vt_ = t_;
                }
                if(vt_->Identifier) amsg = GO_MKID(vt_);
            }
            int is_env = (id_field && strcmp(id_field, "&procedureCode") == 0);
            /* the unrecognized-shape guard: a column the dispatcher did not
             * name, or an id that never resolved (a dispatch column spelled
             * differently leaves row_id at its -1 sentinel even when each
             * cell DID resolve) — either way the ctor layer cannot be told
             * what to emit; fail the run naming the class, never skip the
             * row and never misemit. */
            if(row_id_bits) {
                fprintf(stderr,
                        "asn1cgo: IOC dispatch row of %s (module %s) has a "
                        "BIT STRING identifier, which the Go backend does "
                        "not support as the key of an open type — refusing "
                        "to emit its layer\n",
                        x_go, ctx->module ? ctx->module : "?");
                ctx->bag->failed = 1;
            }
            if(row_id_why) {
                fprintf(stderr,
                        "asn1cgo: IOC dispatch row of %s (module %s) has %s, "
                        "which the Go backend does not support as the key of "
                        "an open type — refusing to emit its layer\n",
                        x_go, ctx->module ? ctx->module : "?", row_id_why);
                ctx->bag->failed = 1;
            }
            if(row_id_range) {
                fprintf(stderr,
                        "asn1cgo: IOC dispatch row of %s (module %s) has an "
                        "identifier outside the signed 64-bit range, which "
                        "the Go backend does not support — refusing to emit "
                        "its layer\n",
                        x_go, ctx->module ? ctx->module : "?");
                ctx->bag->failed = 1;
            }
            if(!cross && (unknown_col || (!row_id_set && !key_absent))) {
                fprintf(stderr,
                        "asn1cgo: IOC dispatch row of %s (module %s) has an "
                        "unrecognized object-class shape%s — refusing to "
                        "emit its layer\n",
                        x_go, ctx->module ? ctx->module : "?",
                        unknown_col ? " (unrecognized class field named above)"
                                    : " (no recognizable id column)");
                ctx->bag->failed = 1;
            }
            if(!cross) {
              /* the token of the alternative as the C union names it: a
               * second alternative of the same name has the _N suffix */
              asn1p_expr_t alt_row_tmp = *cell->value;
              alt_row_tmp.Identifier = alt_id;
              char *alt_tok = go_mk_suffix(&alt_row_tmp);
              if(!key_absent && !row_id_unheld(ctx, id_mem, row_id)) {
              if(crit_unset) { free(crit_gov); crit_gov = NULL; }
              go_conv_record_ioc_row(x_cid, row_id_member, row_id, row_crit,
                                     present_val, alt_tok, amsg, is_env,
                                     id_gov ? id_gov : "", crit_gov,
                                     id_literal, id_gonm,
                                     crit_plain ? NULL : crit_tok,
                                     crit_unset ? NULL : crit_gonm, val_tok,
                                     go_member_may_be_absent(valmember), row_id_pred);
              record_id_type(ctx, id_mem);
              /* of an extensible linked set, or no UNIQUE field names
               * an object of the extensible set (X.681 12.5, 12.9) */
              if(cell->linked_open || any_type_for_id(ioc, id_field))
                  go_conv_record_ioc_unlisted();
              if(crit_lit[0]) go_conv_record_ioc_crit_lit(crit_lit);
              }
              free(alt_tok); }   /* record copies (go_cstrdup) — owned transcient */
            free(id_gov);
            free(crit_gov);
            free(row_id_pred);
        if(dedup_alt) continue;   /* alt already emitted on its first row */

        }
        /* the __value_PR enumerant suffix and the union member decl
         * token are unprefixed member tokens (c_presence_name suffix +
         * MKID_safe; asn1c_naming.c:304, asn1c_C.c:1353). */
        /* A built-in type written directly in the object (`TYPE BOOLEAN`,
         * not a reference to a type assignment): asn1c makes the union
         * member the bare leaf. Only unconstrained leaf types reach a
         * compilable C union (asn1c fails on NULL, ENUMERATED, constrained
         * and constructed cells), so anything else is refused here. */
        int alt_lk = -1, alt_wide = 0, alt_null = 0;
        /* a constructed type written in the object (TYPE SEQUENCE {...},
         * SEQUENCE OF ...): an inline alternative, minted like an inline
         * CHOICE alternative (<X>Value<Alt>, C struct <X>__value__<alt>) */
        asn1p_expr_t *alt_inline = NULL;
        if(cell->value->expr_type != A1TC_REFERENCE
           && cell->value->meta_type != AMT_TYPEREF
           && (go_is_struct_kind(cell->value->expr_type)
               || cell->value->expr_type == ASN_CONSTR_CHOICE
               || go_is_list_kind(cell->value->expr_type)
               || cell->value->expr_type == ASN_BASIC_ENUMERATED))
            alt_inline = cell->value;
        if(alt_inline && alt_inline->expr_type == ASN_BASIC_ENUMERATED) {
            /* under -fwide-types the C union member is an ENUMERATED_t */
            int save_nr = ctx->wide_nr, save_hit = ctx->wide_hit;
            ctx->wide_nr = 1; ctx->wide_hit = 0;
            go_classify_leaf(ctx, alt_inline, parent_path);
            alt_wide = ctx->wide_hit;
            ctx->wide_nr = save_nr; ctx->wide_hit = save_hit;
        }
        if(!alt_inline && cell->value->expr_type != A1TC_REFERENCE
           && cell->value->meta_type != AMT_TYPEREF) {
            asn1p_expr_t *bv = cell->value;
            alt_null = go_construct_classify(bv) == GO_CONSTR_NULL;
            ctx->wide_nr = 1; ctx->wide_hit = 0;
            alt_lk = go_classify_leaf(ctx, bv, parent_path);
            alt_wide = ctx->wide_hit;
            ctx->wide_nr = 0; ctx->wide_hit = 0;
            if(!go_leaf_flat_prim(alt_lk)) alt_lk = -1;
            /* the BitString helper type lives in the module that uses it */
            if(alt_lk >= 0
               && go_construct_classify(bv) == GO_CONSTR_BIT_STRING)
                go_mark_bitstring_module(ctx->bag, ctx->module);
        }
        asn1p_expr_t alt_expr_tmp = *cell->value;
        alt_expr_tmp.Identifier = alt_id;
        char *altcid = go_mk_suffix(&alt_expr_tmp);
        char *altgo = go_cid_to_go_name(altcid);
        if(altgo) {
            char **na = realloc(alt_gos, (n_alt_gos + 1) * sizeof(*na));
            if(na) {
                alt_gos = na;
                alt_gos[n_alt_gos++] = strdup(altgo);
            }
        }
        /* A named alternative's own type: the chased terminal. Its C name
         * (and so its Go name) is module-prefixed when the name exists in
         * several modules (ModB_Flag / ModBFlag), while the union member
         * token stays the bare reference (Flag). */
        asn1p_expr_t *alt_term = NULL;
        if(cell->value->expr_type == A1TC_REFERENCE
           || cell->value->meta_type == AMT_TYPEREF) {
            alt_term = asn1f_find_terminal_type_ex(ctx->asn, ctx->ns,
                                                   cell->value);
            if(alt_term && !alt_term->Identifier) alt_term = NULL;
        }
        char *inl_go = NULL, *inl_cid = NULL;
        if(alt_inline) {
            inl_go = go_str_append(strdup(""), x_go);
            /* the Go name mirrors the C tag, <X>__<member>__<alt>: the
             * glue finds a node's Go type as camel(node); <X>Value<Alt>
             * for a member named value */
            {
                char *vm = go_cid_to_go_name(g_vseg);
                inl_go = go_str_append(inl_go, vm);
                free(vm);
            }
            inl_go = go_str_append(inl_go, altgo);
            /* the C tag carries the open type member's own name
             * (struct <X>__<member>__<alt>; g_vseg), not a literal value */
            char *vx = go_str_append(strdup(""), x_cid);
            vx = go_str_append_vseg(vx, NULL);
            inl_cid = go_cid_compound(vx, "__", altcid);
            free(vx);
        }
        /* choice-const <X>ValuePr<Alt>; rawCid = <X_cid>__value_PR_<AltCid> (the
         * real asn1c enum-member token). */
        {
            char *raw = go_str_append(strdup(""), x_cid);
            raw = go_str_append_vseg(raw, "_PR_");
            raw = go_str_append(raw, altcid);
            char *go = go_str_append(strdup(""), x_go);
            go = go_str_append(go, "ValuePr");
            go = go_str_append(go, altgo);
            char *type_go = go_str_append(strdup(""), x_go);
            type_go = go_str_append(type_go, "ValuePr");
            char *path = go_make_path(parent_path, alt_id);
            go_emit_name(ctx->bag, ctx->module, path, GK_CHOICE_CONST, raw, go);
            go_row_set_const(ctx->bag, asn1p_itoa(++value_seq), type_go);
            free(type_go);
        }
        /* A NULL written in the object (TYPE NULL): like a NULL CHOICE
         * alternative, only its Pr const; no Go field and no Flat slot (the
         * C union member NULL_ carries nothing), and the conv switches get
         * a bare case for it. */
        if(alt_null) {
            char *node = go_str_append(strdup(""), x_cid);
            node = go_str_append(node, "__value");
            go_conv_record_null_alt(node, altcid, 0, NULL);
            free(node);
            goto alt_done;
        }
        /* field row: the alt's data pointer, struct-scoped to the union.
         * struct-body stage: the field's Go type is the alt's own named type — a pointer
         * (pointer per alt); cross-module qualification happens post-walk
         * (go_qualify_field_types, once the whole name table exists). PATH: under
         * the union's own scope (parent_path + "Value" + alt) — same rule as
         * the Present row above: the alt field belongs to the <X>Value union
         * struct, and the dump-side owner attribution (path-keyed
         * projection bucketing) keys a row to the union by the "Value"
         * path segment. A row at <X>.<Alt> would attribute to the envelope
         * IEs struct (or scopeless), desynchronizing dump vs emitted body. */
        {
            char *base = go_make_path(parent_path, "Value");
            char *path = go_make_path(base, alt_id);
            free(base);
            go_emit_name(ctx->bag, ctx->module, path, GK_FIELD,
                      go_own(altcid), strdup(altgo));
            char *ft = go_str_append(strdup(""), "*");
            if(alt_lk >= 0) {
                /* a built-in leaf cell (`TYPE BOOLEAN`): no named Go type
                 * exists; the field is the leaf's mapping-table type. */
                const char *under = go_types_leaf_underlying(alt_lk);
                ft = go_str_append(ft, under ? under : altgo);
            } else if(alt_inline) {
                ft = go_str_append(ft, inl_go);
            } else if(alt_term) {
                char *tgo = go_type_go(alt_term);
                ft = go_str_append(ft, tgo);
                free(tgo);
            } else
                ft = go_str_append(ft, altgo);
            go_row_set_field_type(ctx->bag, ft);
            free(ft);
        }
        /* Flat (path 2 / the open-type mapping row): the open-type value
         * union is ALWAYS INLINE per alt (the IOC dispatch rule: the asn1c union
         * members here are inline structs; no re-synthesis). One inline
         * slot per alt cid under the __value node. */
        {
            char *flat_alt = go_own(alt_inline ? inl_cid
                                 : alt_term ? GO_MKID(alt_term) : altcid);
            char *flat_slot = go_own(altcid);  /* the member token */
            if(alt_inline
               && alt_inline->expr_type == ASN_BASIC_ENUMERATED) {
                /* an ENUMERATED written in the object: the bare int32 slot,
                 * as for an inline ENUMERATED CHOICE alternative */
                go_flat_member_prim_on(-1, go_enum_out_of_int32(alt_inline)
                                           ? "int64_t" : "int32_t",
                                       flat_slot, 0);
                if(alt_wide || go_enum_out_of_int32(alt_inline)) go_flat_last_member_wide();
            } else if(alt_lk >= 0) {
                /* built-in leaf cell: the union member is the bare leaf
                 * (`BOOLEAN_t BOOLEAN;`, `long INTEGER;`) — a prim slot */
                go_flat_member_prim_on(-1, go_leaf_flat_prim(alt_lk),
                                       flat_slot, 0);
                if(alt_wide) go_flat_last_member_wide();
                go_flat_last_member_gleaf(alt_lk);
            } else {
                /* a type that can contain the type with the open type
                 * again is a pointer in the C union (asn1c_C.c) */
                arg_t parg;
                memset(&parg, 0, sizeof parg);
                parg.asn = ctx->asn;
                parg.ns = ctx->ns;
                parg.expr = seq_terminal;
                go_flat_member_ref_on(-1, flat_alt, flat_slot,
                    asn1c_open_alt_is_pointer(&parg, seq_terminal,
                                              cell->value));
            }
            /* alt slot label = the alt's ASN.1 Identifier (the td
             * union-member name string). */
            go_flat_label_last_member(alt_id);
            free(flat_alt); free(flat_slot);
        }
        if(alt_inline) {
            struct open_ptr_list sv = { NULL, 0, 0 };
            struct written_marks marks = { NULL, 0, 0 };
            const struct go_written *outer = ctx->written;
            struct go_written w;
            written_path(&w, outer, seq_terminal, x_cid, valmember,
                         present_val - 1);
            w.alt = alt_inline;
            w.root_cid = inl_cid;
            ctx->written = &w;
            written_mark(ctx->asn, ctx->ns, alt_inline, &marks);
            open_ptr_members(ctx, seq_terminal, alt_inline, &sv);
            emit_value_inline_alt(ctx, alt_inline, inl_go, inl_cid,
                                  parent_path, altcid);
            open_ptr_members_restore(&sv);
            written_unmark(&marks);
            ctx->written = outer;
            written_path_free(&w);
        }
alt_done:
        free(inl_go); free(inl_cid);
        free(altgo);
        free(altcid);
    }
    /* no object, or none which gives a type: no dispatch, so the generic
     * conversion, which needs the C name <cid>__<member> of the union */
    if(valmember && !cross && !env_refused && !go_conv_ioc_has(x_cid)) {
        char *vt_ = go_mk_member(valmember);
        go_conv_record_cross(x_cid, vt_);
        free(vt_);
    }
    free(id_field); free(crit_field); free(id_tok); free(crit_tok);
    free(val_tok); free(id_gonm); free(crit_gonm);
    /* -fopen-type-unknown over an extensible set: the C union's last member
     * `OPEN_TYPE_raw_t unknown` (<X>__value_PR_unknown, one past the
     * deduped alts — asn1c_C.c open_type_alt_count) is the Go alternative
     * Unknown *rt.OpenTypeRaw, an inline asn1cgo_raw_flat slot; UnknownRaw
     * when an alternative of the set is a type named Unknown (as an alt
     * named Present becomes PresentAlt). */
    if(go_open_type_unknown() && ioc.ioct && ioc.ioct->extensible) {
        /* Unknown, else UnknownRaw, UnknownRaw2, ... : the first name no
         * alternative of the set has (as an alt named Present becomes
         * PresentAlt) */
        char ugo[32];
        int unk_taken = 0, found = 0;
        for(int k = 0; k < 1000; k++) {
            if(k == 0) snprintf(ugo, sizeof(ugo), "Unknown");
            else if(k == 1) snprintf(ugo, sizeof(ugo), "UnknownRaw");
            else snprintf(ugo, sizeof(ugo), "UnknownRaw%d", k);
            int clash = 0;
            for(size_t a = 0; a < n_alt_gos; a++)
                if(strcmp(alt_gos[a], ugo) == 0) { clash = 1; break; }
            if(!clash) { unk_taken = k > 0; found = 1; break; }
        }
        if(!found) {
            /* every candidate is an alternative's Go name: refuse like any
             * other name collision (the last candidate stays in ugo) */
            fprintf(stderr,
                    "asn1cgo: collision in module %s: no free Go name for "
                    "the unknown alternative of %s (Unknown, UnknownRaw, "
                    "UnknownRaw2 ... all taken)\n",
                    ctx->module ? ctx->module : "?", x_go);
            ctx->bag->failed = 1;
        }
        /* the Flat token: the Go field spelled with a lower-case initial */
        char utok[32];
        snprintf(utok, sizeof(utok), "%s", ugo);
        utok[0] = 'u';
        char *type_go = go_str_append(strdup(""), x_go);
        type_go = go_str_append(type_go, "ValuePr");
        {
            char *raw = go_str_append(strdup(""), x_cid);
            raw = go_str_append_vseg(raw, "_PR_unknown");
            char *go = go_str_append(strdup(""), x_go);
            go = go_str_append(go, "ValuePr");
            go = go_str_append(go, ugo);
            char *path = go_make_path(parent_path, "unknown");
            go_emit_name(ctx->bag, ctx->module, path, GK_CHOICE_CONST, raw, go);
            go_row_set_const(ctx->bag, asn1p_itoa((int)n_seen + 1), type_go);
        }
        {
            char *base = go_make_path(parent_path, "Value");
            char *path = go_make_path(base, "unknown");
            free(base);
            go_emit_name(ctx->bag, ctx->module, path, GK_FIELD,
                         strdup(utok),
                         strdup(ugo));
            go_row_set_field_type(ctx->bag, "*rt.OpenTypeRaw");
        }
        /* the Flat slot is spelled like the Go field (unknownRaw beside an
         * alternative Unknown, whose offset const would be the same); the
         * C tree member and the _PR suffix stay `unknown` */
        go_flat_member_prim_on(-1, go_leaf_flat_prim(GLEAF_OPENRAW),
                               utok, 0);
        go_flat_last_member_gleaf(GLEAF_OPENRAW);
        go_flat_label_last_member("unknown");
        if(unk_taken) go_flat_last_member_tree_token("unknown");
        free(type_go);
    }
    for(size_t s = 0; s < n_alt_gos; s++) free(alt_gos[s]);
    free(alt_gos);
    free(seen);
    free(seen_id);
    asn1p_expr_free(named_alts);
    go_struct_scope_reset(ctx->bag);
}

/* ------------------------------------------------------------------------- *
 * An open type that is the element of a SET OF or SEQUENCE OF, selected by a
 * component of an enclosing type (`values SET OF C.&Type({S}{@type})`, X.682
 * 10.10, 10.9). The C element is the value union of the object set,
 * `struct <list>__Member { <list>__Member_PR present; union choice }`: exactly
 * the struct of a CHOICE whose alternatives are the types of the &Type column
 * (asn1c_lang_C_OpenType). The Go list is `[]<List>Member`, the element a
 * CHOICE-shaped struct built by go_emit_choice from a CHOICE made here
 * (cached for the run, freed by go_open_elem_reset()).
 * ------------------------------------------------------------------------- */

struct written_marks;
static void written_mark(asn1p_t *asn, asn1_namespace_t *ns, asn1p_expr_t *e,
                         struct written_marks *sv);

static asn1p_expr_t *open_choice_build(asn1c_ioc_table_and_objset_t *ioc,
                                       ssize_t col, asn1p_expr_t *src,
                                       asn1p_expr_t *parent, asn1p_t *asn,
                                       asn1_namespace_t *ns);

static struct { asn1p_expr_t *list, *choice; } *g_oe;
static size_t g_oe_n, g_oe_cap;

/* Is ch the value union of an open type built by this file? The alternatives
 * of such a union are members of the C union (never pointers). */
int
go_is_open_union(const asn1p_expr_t *ch) {
    size_t i;
    for(i = 0; i < g_oe_n; i++)
        if(g_oe[i].choice == ch) return 1;
    return 0;
}

void
go_open_elem_reset(void) {
    size_t i;
    for(i = 0; i < g_oe_n; i++)
        if(g_oe[i].choice) asn1p_expr_free(g_oe[i].choice);
    free(g_oe);
    g_oe = NULL;
    g_oe_n = g_oe_cap = 0;
}

asn1p_expr_t *
go_open_elem_choice(struct walk_ctx *ctx, asn1p_expr_t *list) {
    asn1p_expr_t *el = go_list_open_elem(list), *holder, *ch;
    asn1c_ioc_table_and_objset_t ioc;
    arg_t arg;
    ssize_t col = -1;
    size_t i, c;
    if(!el) return NULL;
    for(i = 0; i < g_oe_n; i++)
        if(g_oe[i].list == list) return g_oe[i].choice;
    holder = list->parent_expr;
    memset(&arg, 0, sizeof arg);
    arg.asn = ctx->asn;
    arg.ns = ctx->ns;
    arg.expr = holder;
    ioc = asn1c_get_ioc_table(&arg);
    if(!ioc.ioct || ioc.ioct->rows == 0) {
        fprintf(stderr,
                "asn1cgo: open type element of %s: no object set rows found "
                "(module %s)\n", list->Identifier ? list->Identifier : "?",
                ctx->module ? ctx->module : "?");
        ctx->bag->failed = 1;
        return NULL;
    }
    for(c = 0; c < ioc.ioct->row[0]->columns; c++)
        if(ioc.ioct->row[0]->column[c].field
           && ioc.ioct->row[0]->column[c].field->Identifier
           && strcmp(ioc.ioct->row[0]->column[c].field->Identifier,
                     el->reference->components[1].name) == 0) {
            col = (ssize_t)c;
            break;
        }
    if(col < 0) {
        fprintf(stderr,
                "asn1cgo: open type element of %s: the object class has no "
                "field %s (module %s)\n",
                list->Identifier ? list->Identifier : "?",
                el->reference->components[1].name,
                ctx->module ? ctx->module : "?");
        ctx->bag->failed = 1;
        return NULL;
    }
    ch = open_choice_build(&ioc, col, list, list, ctx->asn, ctx->ns);
    {
        asn1p_expr_t *oa;
        TQ_FOR(oa, &(ch->members), next)
            open_ptr_members(ctx, ch, oa, NULL);
    }
    if(g_oe_n + 1 > g_oe_cap) {
        size_t nc = g_oe_cap ? g_oe_cap * 2 : 8;
        void *np = realloc(g_oe, nc * sizeof(*g_oe));
        if(!np) abort();
        g_oe = np;
        g_oe_cap = nc;
    }
    g_oe[g_oe_n].list = list;
    g_oe[g_oe_n].choice = ch;
    g_oe_n++;
    return ch;
}

/* The CHOICE of the alternatives of the &Type column col of the object set
 * (a value union, as asn1c_lang_C_OpenType builds it), a child of parent. */
static asn1p_expr_t *
open_choice_build(asn1c_ioc_table_and_objset_t *ioc, ssize_t col,
                  asn1p_expr_t *src, asn1p_expr_t *parent, asn1p_t *asn,
                  asn1_namespace_t *ns) {
    asn1p_expr_t *ch;
    size_t r;
    ch = asn1p_expr_new(src->_lineno, src->module);
    if(!ch) abort();
    ch->meta_type = AMT_TYPE;
    ch->expr_type = ASN_CONSTR_CHOICE;
    ch->parent_expr = parent;
    for(r = 0; r < ioc->ioct->rows; r++) {
        struct asn1p_ioc_cell_s *cell = &ioc->ioct->row[r]->column[col];
        asn1p_expr_t *m;
        size_t prev;
        if(!cell->value) continue;
        for(prev = 0; prev < r; prev++) {
            struct asn1p_ioc_cell_s *pcell = &ioc->ioct->row[prev]->column[col];
            if(pcell->value && asn1c_open_type_same(asn, pcell->value, cell->value))
                break;
        }
        if(prev < r) continue;
        m = asn1p_expr_clone(cell->value, 0);
        if(!m) abort();
        asn1c_open_type_name_alternative(asn, ch, m);
        asn1p_expr_add(ch, m);
        written_mark(asn, ns, m, NULL);
    }
    /* X.681 14.10: an extensible set may carry ids this module does not
     * know; with -fopen-type-unknown C keeps such a value as received */
    if(go_open_type_unknown() && ioc->ioct->extensible)
        ch->_mark |= TM_OTUNKNOWN;
    return ch;
}

/* An open type that is an alternative of a CHOICE (`v C.&Value({S}{@id})`,
 * selected by a component outside the CHOICE, X.682 10.9, 10.14): the C
 * alternative is the value union of the object set, `struct <C>__<v> {
 * <C>__<v>_PR present; union choice }`, exactly the struct of an inline CHOICE
 * alternative of that name whose alternatives are the types of the &Value
 * column. The Go alternative is built as such an inline CHOICE (the result,
 * cached for the run and freed by go_open_elem_reset()). NULL on failure. */
static asn1p_expr_t *build_alt_choice(struct walk_ctx *ctx, asn1p_expr_t *alt);

asn1p_expr_t *
go_open_alt_choice(struct walk_ctx *ctx, asn1p_expr_t *alt) {
    size_t i;
    if(!go_construct_is_open_type(alt)) return NULL;
    for(i = 0; i < g_oe_n; i++)
        if(g_oe[i].list == alt) return g_oe[i].choice;
    {
        asn1p_expr_t *ch = build_alt_choice(ctx, alt);
        if(!ch) return NULL;
        if(g_oe_n + 1 > g_oe_cap) {
            size_t nc = g_oe_cap ? g_oe_cap * 2 : 8;
            void *np = realloc(g_oe, nc * sizeof(*g_oe));
            if(!np) abort();
            g_oe = np;
            g_oe_cap = nc;
        }
        g_oe[g_oe_n].list = alt;
        g_oe[g_oe_n].choice = ch;
        g_oe_n++;
        return ch;
    }
}

static asn1p_expr_t *
build_alt_choice(struct walk_ctx *ctx, asn1p_expr_t *alt) {
    asn1c_ioc_table_and_objset_t ioc;
    arg_t arg;
    ssize_t col = -1;
    size_t c;
    asn1p_expr_t *ch;
    memset(&arg, 0, sizeof arg);
    arg.asn = ctx->asn;
    arg.ns = ctx->ns;
    arg.expr = alt;
    ioc = asn1c_get_ioc_table_for_member(&arg, alt);
    if(!ioc.ioct || ioc.ioct->rows == 0) {
        fprintf(stderr,
                "asn1cgo: open type alternative %s: no object set rows found "
                "(module %s)\n", alt->Identifier ? alt->Identifier : "?",
                ctx->module ? ctx->module : "?");
        ctx->bag->failed = 1;
        return NULL;
    }
    for(c = 0; c < ioc.ioct->row[0]->columns; c++)
        if(ioc.ioct->row[0]->column[c].field
           && ioc.ioct->row[0]->column[c].field->Identifier
           && strcmp(ioc.ioct->row[0]->column[c].field->Identifier,
                     alt->reference->components[1].name) == 0) {
            col = (ssize_t)c;
            break;
        }
    if(col < 0) {
        fprintf(stderr,
                "asn1cgo: open type alternative %s: the object class has no "
                "field %s (module %s)\n",
                alt->Identifier ? alt->Identifier : "?",
                alt->reference->components[1].name,
                ctx->module ? ctx->module : "?");
        ctx->bag->failed = 1;
        return NULL;
    }
    ch = open_choice_build(&ioc, col, alt, alt->parent_expr, ctx->asn,
                           ctx->ns);
    ch->Identifier = alt->Identifier ? strdup(alt->Identifier) : NULL;
    {
        asn1p_expr_t *oa;
        TQ_FOR(oa, &(ch->members), next)
            open_ptr_members(ctx, ch, oa, NULL);
    }
    return ch;
}

/* emit_value_inline_alt: the Go type of a constructed type written directly
 * in an object (TYPE SEQUENCE { a INTEGER }): asn1c makes it an inline member
 * of the open type's union (`struct <X>__value__<alt> {...} <alt>;`), so it
 * is minted exactly like an inline CHOICE alternative (go_emit_choice): a
 * package-scoped Flat node <X>__value__<alt> (C struct tag only: inline_elem
 * "struct") and the Go type <X>Value<Alt>. The Flat cur / last-nested
 * registers and the Go field scope belong to the value union again after. */
static void
emit_value_inline_alt(struct walk_ctx *ctx, asn1p_expr_t *alt,
                      const char *inline_go, const char *inline_cid,
                      const char *parent_path, const char *altcid) {
    char *vbase = go_make_path(parent_path, "Value");
    char *alt_path = go_make_path(vbase, altcid);
    free(vbase);
    /* the classify walk never visits a type written in an object: note its
     * runtime headers (constr_SET.h) the way that walk does */
    (void)go_construct_classify(alt);
    char *save_sf = NULL;
    if(ctx->bag->sf_cur_owner) save_sf = strdup(ctx->bag->sf_cur_owner);
    int save_fcur = go_flat_cur_get();
    int save_nest = go_flat_last_nest_get();
    if(alt->expr_type == ASN_BASIC_ENUMERATED) {
        /* as go_emit_choice's inline ENUMERATED alt: `type <X>Value<Alt>
         * int32` plus its constants; no Flat node (the slot is int32) */
        go_emit_name(ctx->bag, ctx->module, strdup(alt_path), GK_INLINE,
                  strdup(inline_cid), strdup(inline_go));
        go_row_set_leaf(ctx->bag, go_enum_out_of_int32(alt)
                                          ? GLEAF_ENUM64 : GLEAF_ENUM);
        go_emit_enum(ctx, inline_go, inline_cid, alt_path, alt);
    } else if(go_is_list_kind(alt->expr_type)) {
        /* as go_emit_choice's inline SEQUENCE OF alt: `type <X>Value<Alt>
         * []Elem`, a Flat {items,count} node */
        go_emit_name(ctx->bag, ctx->module, strdup(alt_path), GK_INLINE,
                  strdup(inline_cid), strdup(inline_go));
        int sq_row = ctx->bag->n_rows - 1;
        asn1p_expr_t *sq_elem = TQ_FIRST(&alt->members);
        char *ge = NULL, *fc = NULL;
        int mrc = 0;
        if(sq_elem && sq_elem->expr_type == ASN_BASIC_BIT_STRING)
            go_mark_bitstring_module(ctx->bag, ctx->module);
        if(go_seqof_elem_is_inline(sq_elem)) {
            mrc = go_mint_inline_seqof_elem(ctx, sq_elem, alt_path, inline_go,
                                         inline_cid, &ge, &fc);
        } else {
            ge = go_slice_element_type(ctx, sq_elem, alt_path);
            if(ctx->bag->failed) mrc = -1;
            else {
                asn1p_expr_t *et = sq_elem;
                asn1p_expr_t *t2 =
                    asn1f_find_terminal_type_ex(ctx->asn, ctx->ns, sq_elem);
                if(t2) et = t2;
                fc = go_own(GO_MKID(et));
            }
        }
        if(mrc >= 0 && !ctx->bag->failed) {
            go_row_set_slice_elem_at(ctx->bag, sq_row, ge);
            (void)go_flat_seqof(inline_cid, fc, 0,
                                alt->expr_type == ASN_CONSTR_SET_OF,
                                ctx->module);
            go_flat_mark_inline_elem("struct", NULL);
        }
        free(ge); free(fc);
    } else {
        go_emit_name(ctx->bag, ctx->module, strdup(alt_path), GK_INLINE,
                  strdup(inline_cid), strdup(inline_go));
        if(alt->expr_type == ASN_CONSTR_CHOICE) {
            go_field_scope_push(ctx->bag);
            go_emit_choice(ctx, inline_go, inline_cid, alt_path, alt);
            go_field_scope_pop(ctx->bag);
            go_flat_mark_inline_elem("struct", NULL);
        } else {   /* SEQUENCE / SET: a struct with member fields */
            const char *save_go = ctx->parent_go;
            const char *save_cid = ctx->parent_cid;
            go_flat_struct(inline_cid, ctx->module);
            go_flat_label_cur(alt->Identifier);
            go_flat_mark_inline_elem("struct", NULL);
            ctx->parent_go = inline_go;
            ctx->parent_cid = inline_cid;
            go_field_scope_push(ctx->bag);
            go_row_set_is_struct(ctx->bag);
            go_struct_scope_open(ctx->bag, inline_go);
            (void)go_walk_names_members(ctx, alt, alt_path);
            go_struct_scope_reset(ctx->bag);
            go_field_scope_pop(ctx->bag);
            ctx->parent_go = save_go;
            ctx->parent_cid = save_cid;
        }
    }
    go_flat_cur_restore(save_fcur);
    go_flat_last_nest_set(save_nest);
    free(go_bag_sf_restore(ctx->bag, save_sf));
    free(alt_path);
}

/* emit_value_pr_nothing: the lone discriminant for a value union with no
 * resolved alternatives (empty / unresolved object set). rawCid uses the real
 * C-ident prefix x_cid (the verbatim <X_cid>__value_PR_NOTHING token). */
static void
emit_value_pr_nothing(struct walk_ctx *ctx, const char *x_go,
                      const char *x_cid, const char *parent_path) {
    char *raw = go_str_append(strdup(""), x_cid);
    raw = go_str_append_vseg(raw, "_PR_NOTHING");
    char *go = go_str_append(strdup(""), x_go);
    go = go_str_append(go, "ValuePrNothing");
    char *type_go = go_str_append(strdup(""), x_go);
    type_go = go_str_append(type_go, "ValuePr");
    char *path = go_make_path(parent_path, "ValuePrNothing");
    go_emit_name(ctx->bag, ctx->module, path, GK_CHOICE_CONST, raw, go);
    go_row_set_const(ctx->bag, "0", type_go);
    free(type_go);
}

/* go_member_is_default: asn1c's own DEFAULT-vs-OPTIONAL discriminator
 * (asn1c_C.c:1351-1358): DEFAULT iff (flags & (EM_DEFAULT & ~EM_INDIRECT))
 * == EM_DEFAULT & ~EM_INDIRECT -- an exact-mask test, NOT a bit test
 * (EM_OPTIONAL 0x07 shares bits with EM_DEFAULT 0x0F; the C pass adds
 * bits, so `flags == EM_DEFAULT` would miss). */
int
go_member_is_default(const asn1p_expr_t *child) {
    if(go_member_is_open_default(child)) return 0;
    return (child->marker.flags & (EM_DEFAULT & ~EM_INDIRECT))
           == (EM_DEFAULT & ~EM_INDIRECT);
}

/* A DEFAULT of an open type: a pointer in C and in Go, as an OPTIONAL one. */
int
go_member_is_open_default(const asn1p_expr_t *child) {
    return child->marker.default_value
           && child->marker.default_value->type == ATV_OPEN_TYPE;
}

/* May the member be NULL in C: an extension addition, or such a DEFAULT. */
static int
go_member_may_be_absent(const asn1p_expr_t *m) {
    return (m->marker.flags & EM_OMITABLE) == EM_OMITABLE
           || go_member_is_open_default(m);
}

/* go_member_stars: the Go pointer-star rule for a struct member (the struct-body pass).
 * Types.go stars a member iff it is OPTIONAL — nil = absent — with no
 * exception for slice-shaped members (an OPTIONAL SEQUENCE OF is a
 * pointer-to-slice: nil pointer = absent, non-nil pointer to nil/empty slice
 * = present). EM_INDIRECT is deliberately NOT read here: it is the C
 * column's pointer decision (recursion break asn1c_C.c:3520, or
 * -findirect-choice on a CHOICE member :3490-3497); types.go never follows
 * it — the Go side keeps the by-value inline shape there. Pointers come
 * from OPTIONAL only (CHOICE/value-union alt fields are pointers by
 * construction, not via this function).
 *   EM_DEFAULT — a real DEFAULT member the C generator gives default
 *                 callbacks for: a plain value (""); any other DEFAULT
 *                 form fails the run (exit 70) naming the reason.
 * Returns "*" when the member is pointer-shaped, "" otherwise; sets failed on
 * the bag for the DEFAULT case (the caller's -1 return fails the run). */
const char *
go_member_stars(struct walk_ctx *ctx, asn1p_expr_t *child, const char *path) {
    /* asn1c's own DEFAULT-vs-OPTIONAL discriminator (asn1c_C.c:1351-1358):
     * DEFAULT iff (flags & (EM_DEFAULT & ~EM_INDIRECT)) == EM_DEFAULT &
     * ~EM_INDIRECT — an exact-mask test, NOT a bit test (EM_OPTIONAL 0x07
     * shares bits with EM_DEFAULT 0x0F; a plain `& EM_DEFAULT` would
     * misread EM_UNRECURSE-composites). A real DEFAULT member is out of
     * model: fail loud, no Go shape is picked. */
    if(go_member_is_default(child)) {
        /* A supported DEFAULT member (the C generator emits default
         * callbacks for it: the shared predicate) is a PLAIN VALUE in Go --
         * never a pointer; the C runtime fills an absent default on decode.
         * Anything else is out of model: fail loud, naming the reason. */
        arg_t darg;
        const char *why = NULL;
        memset(&darg, 0, sizeof darg);
        darg.asn = ctx->asn;
        darg.ns = ctx->ns;
        darg.expr = child;
        darg.flags = (enum asn1c_flags)go_names_compiler_flags();
        int dflt_ok = asn1c_default_callbacks_supported(&darg, child, &why);
        if(!dflt_ok) {
            fprintf(stderr,
                    "asn1cgo: DEFAULT member %s is out of model in "
                    "module %s: %s\n",
                    path ? path : "?", ctx->module ? ctx->module : "?",
                    why ? why : "unsupported DEFAULT form");
            ctx->bag->failed = 1;
        }
        ctx->last_opt_extra = 0;
        return "";
    }
    /* Nested-mask test, NOT a bit test and NOT exact-equality. The marker
     * flags are a NESTED hierarchy (asn1p_expr.h:208-212):
     *   EM_INDIRECT 0x01 < EM_OMITABLE 0x03 < EM_OPTIONAL 0x07 < EM_DEFAULT 0x0F
     * and fixer passes ADD bits to an existing marker rather than replacing
     * it (-findirect-choice sets EM_INDIRECT|EM_UNRECURSE -> 0x11 on a
     * mandatory CHOICE member; expr_break_recursion's back-edge break sets
     * EM_INDIRECT on an OPTIONAL member too, giving 0x17 — OPTIONAL still).
     * So:
     *   FALSE-STAR trap (bit test `f & EM_OPTIONAL`): 0x11 & 0x07 = 0x01 ->
     *     a mandatory recursion-broken member stars (a by-value
     *     member of a recursive CHOICE type would be emitted as a pointer).
     *   STAR-LOSS trap (exact equality `== EM_OPTIONAL`): an OPTIONAL member
     *     carrying extra bits (0x17) compares unequal and loses its star
     *     ("OPTIONAL is always *X" — the star must survive).
     * The containment form `(f & EM_OPTIONAL) == EM_OPTIONAL` (the same form
     * go_walk.c:409 and asn1c_C.c:1357 use for the OPTIONAL arm) is correct
     * under nesting: EM_OPTIONAL's bits are ALL present iff the member is
     * OPTIONAL, whatever additional bits the fixer added. EM_DEFAULT was
     * already rejected above, so a 0x1F-style superset cannot reach here.
     * Census: an OPTIONAL member whose flags carry bits
     * BEYOND EM_OPTIONAL is recorded on ctx->last_opt_extra (the caller
     * copies it onto the member's field row) — reported at run end,
     * purely informational. */
    ctx->last_opt_extra = 0;
    if(go_member_is_open_default(child))
        return "*";
    if((child->marker.flags & EM_OPTIONAL) == EM_OPTIONAL) {
        if(child->marker.flags & ~EM_OPTIONAL)
            ctx->last_opt_extra = child->marker.flags & ~EM_OPTIONAL;
        return "*";
    }
    /* An extension ADDITION (a member after the first `...` of an extensible
     * SEQUENCE) without OPTIONAL: the C pass stamps EM_OMITABLE|EM_INDIRECT on
     * every such member (asn1c_C.c:362), because a sender that implements an
     * older version of the spec leaves it out of the encoding (X.691). The C
     * struct member is a pointer and NULL means "absent", so the Go field is a
     * pointer too, exactly as for OPTIONAL. A DEFAULT addition never reaches
     * here (handled above: a plain value). Plain mandatory members carry at
     * most EM_INDIRECT|EM_UNRECURSE, never the EM_OMITABLE bit. */
    if((child->marker.flags & EM_OMITABLE) == EM_OMITABLE)
        return "*";
    return "";
}

/* go_classfield_declared_type: the declared TYPE of a lowercase class-field
 * reference member (&id, &procedureCode, &criticality — the envelope members
 * of a field-shaped specialization). Resolution is asn1f_class_access_ex —
 * the same resolver the C backend uses for an &field reference
 * (asn1c_C.c:1284 calls the same entry) — over the member's own reference.
 * The result is the class-field's declared type expression (ProtocolIE-ID,
 * ProcedureCode, Criticality — the FIXED type field's child). Returns NULL
 * when the reference does not resolve (the caller leaves the field type
 * unset; go build names it loudly). */
asn1p_expr_t *
go_classfield_declared_type(struct walk_ctx *ctx, asn1p_expr_t *mem) {
    if(!mem->reference) return NULL;
    asn1p_expr_t *r = asn1f_class_access_ex(ctx->asn, NULL, ctx->ns, mem, NULL,
                                            mem->reference);
    /* The returned field-type expr is the class-field's declared-type node —
     * an A1TC_REFERENCE (e.g. `ProtocolIE-ID`) with NO Identifier of its own
     * (asn1c_make_identifier would render it "Member", asn1c_misc.c:78).
     * Chase it to the terminal assignment so the Go name is the referenced
     * type's own goName. */
    if(r && (r->expr_type == A1TC_REFERENCE || r->meta_type == AMT_TYPEREF)) {
        asn1p_expr_t *t = asn1f_find_terminal_type_ex(ctx->asn, ctx->ns, r);
        if(t) return t;
    }
    return r;
}

/* The Go name of an IOC COLUMN's declared type. The column's field
 * expr (the class field spec, e.g. `&id ProtocolIE-ID UNIQUE`) carries the
 * declared type as its first child (asn1p: a FixedTypeValueFieldSpec's
 * Type — as parsed at asn1p_y.y's ObjectClassField parse, the child of the
 * field expr). Chase a reference to its terminal assignment and take the GoName of its
 * real C ident (the same naming path the envelope member rows take). */
static char *
column_governing_go(struct walk_ctx *ctx, asn1p_expr_t *field) {
    asn1p_expr_t *ch = TQ_FIRST(&field->members);
    if(!ch) return NULL;
    asn1p_expr_t *t = ch;
    if(ch->expr_type == A1TC_REFERENCE || ch->meta_type == AMT_TYPEREF) {
        asn1p_expr_t *r = asn1f_find_terminal_type_ex(ctx->asn, ctx->ns, ch);
        if(r) t = r;
    }
    if(!t->Identifier && (go_is_struct_kind(t->expr_type)
                          || t->expr_type == ASN_CONSTR_CHOICE
                          || go_is_list_kind(t->expr_type)))
        return NULL;   /* a constructed type written in the class */
    if(!t->Identifier) {
        /* an inline column type (`&id INTEGER (0..255)`): the Go field is
         * the leaf's mapping-table type itself (int64, ...). */
        int lk = go_classify_leaf(ctx, t, "");
        const char *under = go_types_leaf_underlying(lk);
        return under ? strdup(under) : NULL;
    }
    return go_type_go(t);
}

/* The Go literal of value v of an INTEGER or BOOLEAN column, "" for an
 * ENUMERATED one (its constant is named). False when there is none. *num is
 * the value as a number. */
static int
column_literal(struct walk_ctx *ctx, asn1p_expr_t *field,
               const asn1p_value_t *v, char *buf, size_t size, int64_t *num) {
    asn1p_expr_t *ch = TQ_FIRST(&field->members);
    asn1p_expr_t *t = ch;
    const char *under;
    buf[0] = '\0';
    if(ch && (ch->expr_type == A1TC_REFERENCE || ch->meta_type == AMT_TYPEREF)) {
        t = asn1f_find_terminal_type_ex(ctx->asn, ctx->ns, ch);
        if(!t) t = ch;
    }
    if(!t) return 0;
    if(t->expr_type == ASN_BASIC_ENUMERATED) return 1;
    if(t->expr_type == ASN_BASIC_BOOLEAN
       && (v->type == ATV_TRUE || v->type == ATV_FALSE)) {
        *num = v->type == ATV_TRUE;
        snprintf(buf, size, "%s", *num ? "true" : "false");
        return 1;
    }
    if(t->expr_type != ASN_BASIC_INTEGER || v->type != ATV_INTEGER) return 0;
    under = go_types_leaf_underlying(go_classify_leaf(ctx, t, ""));
    if(!under) return 0;
    if(strcmp(under, "int64") == 0) {
        if(v->value.v_integer < INT64_MIN || v->value.v_integer > INT64_MAX)
            return 0;
    } else if(strcmp(under, "uint64") == 0) {
        if(v->value.v_integer < 0 || v->value.v_integer > UINT64_MAX)
            return 0;
    } else {
        return 0;
    }
    snprintf(buf, size, "%s", asn1p_itoa(v->value.v_integer));
    return 1;
}

/* Is an IOC column's declared type an inline (unnamed) type, e.g.
 * `&id INTEGER (0..255)`? Its Go type is a bare leaf (int64) and a value
 * assignment governed by it emits no Go const, so every id of such a
 * column is rendered like a literal (<leaf>(<n>), constructor New<X>Id<n>). */
static int
column_is_inline(struct walk_ctx *ctx, asn1p_expr_t *field) {
    asn1p_expr_t *ch = TQ_FIRST(&field->members);
    if(!ch) return 0;
    /* A column typed by a field of another class (&v C.&x, X.681 14.3) has
     * the type of that field: inline when the field writes its type
     * (ENUMERATED { a, b }, INTEGER { n(1) }) in the class. The Go field is
     * then the bare leaf, and no constant is generated for the values. */
    if(ch->expr_type == A1TC_REFERENCE || ch->meta_type == AMT_TYPEREF) {
        asn1p_expr_t *r;
        if(!ch->reference || ch->reference->comp_count < 2
           || ch->reference->components[ch->reference->comp_count - 1]
                      .name[0] != '&')
            return 0;
        r = asn1f_find_terminal_type_ex(ctx->asn, ctx->ns, ch);
        if(!r) return 0;
        ch = r;
    }
    return ch->expr_type != A1TC_REFERENCE
           && ch->meta_type != AMT_TYPEREF && !ch->Identifier
           && !go_is_struct_kind(ch->expr_type)
           && ch->expr_type != ASN_CONSTR_CHOICE
           && !go_is_list_kind(ch->expr_type);
}

/* Is an id cell's chased value a NUMBER LITERAL (no value assignment
 * behind it)? asn1p mints the literal's own numeric text as the resolved
 * expr's Identifier ("1" for {ID 1}), while a value-assignment reference
 * chases to the assignment node whose Identifier is the assignment's own
 * (id-RequestID — a legal ASN.1 identifier always starts with a
 * lowercase letter, never a digit or a minus sign, so a digits-only
 * Identifier, with an optional leading minus sign, is unambiguous). */
static int
cell_id_is_named_number(asn1p_expr_t *cv, const asn1p_value_t *v,
                        asn1p_expr_t *col_t) {
    if(!cv || !cv->Identifier || !v || v->type != ATV_INTEGER
       || !col_t || col_t->expr_type != ASN_BASIC_INTEGER)
        return 0;
    /* X.680 19.4 NOTE: a name that is a named number of the governing type
     * denotes that number, also when a value reference of the same name
     * exists; a value reference is used only when the type has no such
     * named number. */
    asn1p_expr_t *m;
    TQ_FOR(m, &(col_t->members), next) {
        if(m->expr_type == A1TC_UNIVERVAL && m->Identifier
           && m->value && m->value->type == ATV_INTEGER
           && strcmp(m->Identifier, cv->Identifier) == 0
           && m->value->value.v_integer == v->value.v_integer)
            return 1;
    }
    return 0;
}

/* Some object of the table has a setting in this column */
static int
ioc_key_given(const asn1p_ioc_table_t *t, size_t col) {
    for(size_t r = 0; r < t->rows; r++)
        if(col < t->row[r]->columns && t->row[r]->column[col].value) return 1;
    return 0;
}

static int
cell_id_is_literal(asn1p_expr_t *cv) {
    if(!cv || !cv->Identifier || !cv->Identifier[0]) return 0;
    const char *p = cv->Identifier;
    if(*p == '-' && p[1]) p++;      /* a negative literal: -5 */
    for(; *p; p++)
        if(*p < '0' || *p > '9') return 0;
    return 1;
}

/* An open type of the top-level SEQUENCE or SET (or of one of its extension
 * addition groups) whose id is a member of another one of these structs: the
 * encoding cannot be decoded when the open type is present and its id is
 * not (the id of the group that is absent), so the converter of the top-level
 * type refuses that value. Records, per such open type, where the open type
 * and its id are, for go_conv_cross_check(). */
void
go_record_cross_checks(struct walk_ctx *ctx, asn1p_expr_t *top,
                       const char *top_cid) {
    asn1p_expr_t *s, *t;
    TQ_FOR(s, &(top->members), next) {
        asn1p_expr_t *sv = go_is_struct_kind(s->expr_type) && !s->Identifier
                           ? s : NULL;
        if(go_is_struct_kind(s->expr_type)
           && (s->marker.flags & EM_EXTENSION_GROUP))
            sv = s;
        /* the struct to look at: the top-level type itself (NULL group)
         * is handled after the loop */
        if(!sv) continue;
        asn1p_expr_t *o = go_is_field_shaped_spec(sv);
        if(!o) continue;
        asn1p_expr_t *idm = NULL, *crm, *igrp = NULL;
        int many;
        spec_envelope_members(ctx, top, o, &idm, &crm, &many);
        if(!idm)
            TQ_FOR(t, &(top->members), next) {
                if(t == sv || !go_is_struct_kind(t->expr_type)
                   || (t->Identifier && !(t->marker.flags & EM_EXTENSION_GROUP)))
                    continue;
                spec_envelope_members(ctx, t, o, &idm, &crm, &many);
                if(idm) { igrp = t; break; }
            }
        if(!idm) continue;   /* the id is in the group itself */
        char *vg = go_mk_member(sv), *vm = go_mk_member(o);
        char *ig = igrp ? go_mk_member(igrp) : NULL, *im = go_mk_member(idm);
        go_conv_record_cross_check(top_cid, vg, vm,
            go_member_may_be_absent(o),
            ig, im, (idm->marker.flags & EM_OMITABLE) == EM_OMITABLE);
        free(vg); free(vm); free(ig); free(im);
    }
    {
        asn1p_expr_t *o = go_is_field_shaped_spec(top);
        if(!o) return;
        asn1p_expr_t *idm = NULL, *crm, *igrp = NULL;
        int many;
        spec_envelope_members(ctx, top, o, &idm, &crm, &many);
        if(idm) return;
        TQ_FOR(t, &(top->members), next) {
            if(!go_is_struct_kind(t->expr_type)
               || (t->Identifier && !(t->marker.flags & EM_EXTENSION_GROUP)))
                continue;
            spec_envelope_members(ctx, t, o, &idm, &crm, &many);
            if(idm) { igrp = t; break; }
        }
        if(!idm) return;
        char *vm = go_mk_member(o);
        char *ig = go_mk_member(igrp), *im = go_mk_member(idm);
        go_conv_record_cross_check(top_cid, NULL, vm,
            go_member_may_be_absent(o),
            ig, im, (idm->marker.flags & EM_OMITABLE) == EM_OMITABLE);
        free(vm); free(ig); free(im);
    }
}

/* ------------------------------------------------------------------------- *
 * An open type whose id is named by a dotted path (`{@n.id}`, X.682 10.8,
 * 10.9). The id may be absent while the open type is present (n OPTIONAL, the
 * alternative of a CHOICE that is not the one with the id, the group of n
 * absent): the encoding could not be decoded, so to_tree of the struct node
 * that is checked refuses that value (as go_record_cross_checks does for an
 * id that is a member of another struct).
 * ------------------------------------------------------------------------- */

static char *
dfmt(const char *fmt, ...) {
    char *buf;
    int n;
    va_list ap;
    va_start(ap, fmt);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    buf = malloc((size_t)n + 1);
    if(!buf) abort();
    va_start(ap, fmt);
    vsnprintf(buf, (size_t)n + 1, fmt, ap);
    va_end(ap);
    return buf;
}

/* The text after "@" and its dots ("@id", "@.id", "@..a.b": id, id, a.b) of
 * the component relation constraint of the open type member o, or NULL when
 * it has none. */
static const char *
at_path_text(asn1p_expr_t *o, size_t k) {
    return go_open_at_path(o, k);
}

/* The dotted path (the text after "@" or "@.") of the component relation
 * constraint of the open type member o, or NULL when it has none or names
 * a member only. */
static const char *
dotted_id_path(asn1p_expr_t *o, size_t k) {
    const char *nm = at_path_text(o, k);
    return nm && strchr(nm, '.') ? nm : NULL;
}

/* The member of seq (a struct or CHOICE) named by the identifier at p
 * (up to a dot), and the 1-based position of an alternative of a CHOICE. */
static asn1p_expr_t *
dotted_member(asn1p_expr_t *seq, const char *p, int *alt_index) {
    size_t len = strcspn(p, ".");
    asn1p_expr_t *m;
    int idx = 0;
    TQ_FOR(m, &(seq->members), next) {
        if(m->expr_type == A1TC_EXTENSIBLE) continue;
        idx++;
        if(m->Identifier && strlen(m->Identifier) == len
           && strncmp(m->Identifier, p, len) == 0) {
            if(alt_index) *alt_index = idx;
            return m;
        }
    }
    return NULL;
}

/* Is the flat slot of the constructed alternative m of a CHOICE a pointer?
 * Under -findirect-choice every constructed alternative is one; otherwise only
 * an alternative that breaks a recursion (EM_INDIRECT). */
static int
choice_alt_is_ptr(const asn1p_expr_t *m) {
    /* the value union of an open type alternative is never one */
    if(go_construct_is_open_type(m)) return 0;
    return go_indirect_choice() || (m->marker.flags & EM_INDIRECT) != 0;
}

/* A C condition, on the flat struct (or CHOICE) that base (a pointer when
 * base_ptr) points to or is, that holds when the member that the dotted path
 * at p names is present. Returns NULL when the path does not resolve. */
static char *
dotted_presence(struct walk_ctx *ctx, asn1p_expr_t *cont, const char *base,
                int base_ptr, const char *p) {
    char *cond = strdup("1");
    char acc[1024];
    snprintf(acc, sizeof acc, "%s", base);
    for(;;) {
        int idx = 0;
        asn1p_expr_t *m = dotted_member(cont, p, &idx);
        char *tok, next[2200];
        int is_choice = cont->expr_type == ASN_CONSTR_CHOICE, ptr;
        if(!m && go_is_struct_kind(cont->expr_type)) {
            /* a component of a [[ ]] group of cont (X.680 25.14: the group
             * is part of its SEQUENCE or SET; a pointer in Go): one hop
             * through the group, present when the pointer is not nil */
            asn1p_expr_t *g;
            TQ_FOR(g, &(cont->members), next) {
                char *gt, *c;
                if(!go_is_struct_kind(g->expr_type)
                   || !(g->marker.flags & EM_EXTENSION_GROUP)
                   || !dotted_member(g, p, NULL))
                    continue;
                gt = go_mk_member(g);
                snprintf(next, sizeof next, "%s%s%s", acc,
                         base_ptr ? "->" : ".", gt);
                free(gt);
                c = dfmt("%s && %s", cond, next);
                free(cond);
                cond = c;
                snprintf(acc, sizeof acc, "%.1000s", next);
                base_ptr = 1;
                cont = g;
                m = dotted_member(cont, p, &idx);
                break;
            }
        }
        if(!m) { free(cond); return NULL; }
        tok = go_mk_member(m);
        if(is_choice) {
            char *c = dfmt("%s && %s%spresent == %d", cond, acc,
                              base_ptr ? "->" : ".", idx);
            free(cond);
            cond = c;
            ptr = choice_alt_is_ptr(m);
        } else {
            ptr = go_member_may_be_absent(m);
        }
        snprintf(next, sizeof next, "%s%s%s", acc, base_ptr ? "->" : ".", tok);
        free(tok);
        if(ptr) {
            char *c = dfmt("%s && %s", cond, next);
            free(cond);
            cond = c;
        }
        snprintf(acc, sizeof acc, "%.1000s", next);
        base_ptr = ptr;
        p += strcspn(p, ".");
        if(*p != '.') return cond;
        p++;
        cont = go_open_id_container(ctx->asn, ctx->ns, m);
        if(!cont) { free(cond); return NULL; }
    }
}

/* The checks of the struct holder (the top-level type, one of its groups, or
 * an inline struct inside them, node cid_h) and of the structs inside it. */
static void
dotted_holder(struct walk_ctx *ctx, asn1p_expr_t *top, const char *top_cid,
              asn1p_expr_t *holder, const char *cid_h, int is_group,
              asn1p_expr_t *group) {
    asn1p_expr_t *o = go_is_field_shaped_spec(holder), *m;
    for(size_t k = 0; o && k < go_open_at_keys(o); k++) {
        const char *path = dotted_id_path(o, k);
        if(!path) continue;
        {
        const char *node = NULL;
        char *vc = NULL, *ic = NULL, *tok;
        asn1p_expr_t *first = dotted_member(holder, path, NULL), *cont;
        int oopt = go_member_may_be_absent(o);
        if(first && first != o && !go_open_at_outer(o, k)) {
            /* the id is in the struct of the open type */
            cont = holder;
            node = cid_h;
            tok = go_mk_member(o);
            vc = oopt ? dfmt("in->%s", tok) : strdup("1");
            free(tok);
            ic = dotted_presence(ctx, cont, "in", 1, path);
        } else if(is_group || holder == top) {
            /* the id is in the top-level type or in another group */
            asn1p_expr_t *loc = NULL, *g;
            first = holder != top ? dotted_member(top, path, NULL) : NULL;
            if(!first) {
                TQ_FOR(g, &(top->members), next) {
                    if(g == holder || !go_is_struct_kind(g->expr_type)
                       || (g->Identifier && !(g->marker.flags & EM_EXTENSION_GROUP)))
                        continue;
                    if(dotted_member(g, path, NULL)) { loc = g; break; }
                }
            }
            if(holder != top || loc) {
                node = top_cid;
                tok = go_mk_member(o);
                if(is_group) {
                    char *gt = go_mk_member(holder);
                    vc = oopt ? dfmt("in->%s && in->%s->%s", gt, gt, tok)
                              : dfmt("in->%s", gt);
                    free(gt);
                } else {
                    vc = oopt ? dfmt("in->%s", tok) : strdup("1");
                }
                free(tok);
                if(loc) {
                    /* the group itself, then the path inside it */
                    char *gt = go_mk_member(loc);
                    char *gp = dfmt("in->%s", gt);
                    char *c = dotted_presence(ctx, loc, gp, 1, path);
                    ic = c ? dfmt("%s && %s", gp, c) : NULL;
                    free(c);
                    free(gp);
                    free(gt);
                } else {
                    ic = dotted_presence(ctx, top, "in", 1, path);
                }
            }
        }
        if(node && vc && ic) {
            tok = go_mk_member(o);
            go_conv_record_cross_check_cond(node, vc, ic, tok);
            free(tok);
        }
        free(vc);
        free(ic);
    }
        }
    (void)group;
    TQ_FOR(m, &(holder->members), next) {
        char *sub, *t;
        if(!go_is_struct_kind(m->expr_type) || m->expr_type == A1TC_EXTENSIBLE)
            continue;
        if(m->marker.flags & EM_EXTENSION_GROUP) continue;
        /* an inline SEQUENCE or SET member */
        t = go_mk_suffix(m);
        sub = dfmt("%s__%s", cid_h, t);
        free(t);
        dotted_holder(ctx, top, top_cid, m, sub, 0, NULL);
        free(sub);
    }
}

void
go_record_dotted_cross_checks(struct walk_ctx *ctx, asn1p_expr_t *top,
                              const char *top_cid) {
    asn1p_expr_t *g;
    if(top->expr_type == ASN_CONSTR_CHOICE) {
        /* the alternatives hold their open types whose ids are in an
         * enclosing alternative (X.682 10.14) or the CHOICE */
        go_record_outer_cross_checks(ctx, top, top_cid);
        return;
    }
    if(!go_is_struct_kind(top->expr_type)) return;
    dotted_holder(ctx, top, top_cid, top, top_cid, 0, NULL);
    go_record_outer_cross_checks(ctx, top, top_cid);
    TQ_FOR(g, &(top->members), next) {
        char *t, *sub;
        if(!go_is_struct_kind(g->expr_type)
           || !(g->marker.flags & EM_EXTENSION_GROUP))
            continue;
        t = go_mk_suffix(g);
        sub = dfmt("%s__%s", top_cid, t);
        free(t);
        dotted_holder(ctx, top, top_cid, g, sub, 1, g);
        free(sub);
    }
}

/* ------------------------------------------------------------------------- *
 * An open type inside an inline SEQUENCE, SET or CHOICE alternative (or a
 * [[ ]] group's) whose component relation constraint names a component of the
 * outermost type (X.682 10.10 a): `{@id}`). The Go struct of the holder has
 * no id; the struct of the top-level type does. The id and the alternative of
 * the value union are compared by the table constraint of the C encoder; the
 * converter of the top-level type refuses the value whose open type is
 * present while its id is not (X.682 10.18), as for an id in a group.
 * ------------------------------------------------------------------------- */

/* A C condition, on the struct (or CHOICE) tgt that the C expression acc
 * (a pointer when acc_ptr) is, that holds when the component of tgt (or of one
 * of its extension addition groups) that the path names is present. */
static char *
outer_id_presence(struct walk_ctx *ctx, asn1p_expr_t *tgt, const char *acc,
                  int acc_ptr, const char *path) {
    asn1p_expr_t *g;
    if(dotted_member(tgt, path, NULL))
        return dotted_presence(ctx, tgt, acc, acc_ptr, path);
    if(!go_is_struct_kind(tgt->expr_type)) return NULL;
    TQ_FOR(g, &(tgt->members), next) {
        if(!go_is_struct_kind(g->expr_type)
           || (g->Identifier && !(g->marker.flags & EM_EXTENSION_GROUP)))
            continue;
        if(dotted_member(g, path, NULL)) {
            char *gt = go_mk_member(g);
            char *gp = dfmt("%s%s%s", acc, acc_ptr ? "->" : ".", gt);
            char *c = dotted_presence(ctx, g, gp, 1, path), *r = NULL;
            if(c) r = dfmt("%s && %s", gp, c);
            free(c); free(gp); free(gt);
            return r;
        }
    }
    return NULL;
}

/* The state of the walk below the outermost type: the containers on the path
 * (the id of an open type is looked up in one of them, X.682 10.10) and the
 * lists on the path (one loop each in the check). */
#define OV_MAXDEPTH 64
struct ov_state {
    struct walk_ctx *ctx;
    const char *top_cid;
    int depth;
    struct { asn1p_expr_t *e; const char *acc; int ptr; } fr[OV_MAXDEPTH];
    int nloops;
    char *cnt[GO_XCHECK_MAXLOOPS];
};

/* The open type member m of the container on top of the frame stack. */
static void
outer_open_key(struct ov_state *st, asn1p_expr_t *m, asn1p_expr_t *lab,
                const char *acc, int acc_ptr, const char *conds, size_t k) {
    struct walk_ctx *ctx = st->ctx;
    const char *path = at_path_text(m, k);
    char *ic = NULL;
    asn1p_expr_t *target;
    int i;
    if(!path || !go_open_at_outer(m, k)) return;
    if(!(target = go_open_at_target(m, k))) return;
    for(i = st->depth - 1; i >= 0; i--)
        if(st->fr[i].e == target) {
            ic = outer_id_presence(ctx, target, st->fr[i].acc,
                                   st->fr[i].ptr, path);
            break;
        }
    if(ic && strcmp(ic, "1") != 0) {
        char *mt = go_mk_member(lab);
        char *vc = (m == lab && go_member_may_be_absent(m))
            ? dfmt("%s && %s%s%s", conds, acc, acc_ptr ? "->" : ".", mt)
            : strdup(conds);
        go_conv_record_cross_check_loops(st->top_cid, vc, ic, mt, st->nloops,
                                         (const char *const *)st->cnt);
        free(vc); free(mt);
    } else if(!ic) {
        fprintf(stderr,
                "asn1cgo: open type %s of %s: the component its component "
                "relation constraint names (%s) is not found (module %s)\n",
                lab->Identifier ? lab->Identifier : "?", st->top_cid, path,
                ctx->module ? ctx->module : "?");
        ctx->bag->failed = 1;
    }
    free(ic);
}

static void
outer_open_type(struct ov_state *st, asn1p_expr_t *m, asn1p_expr_t *lab,
                const char *acc, int acc_ptr, const char *conds) {
    for(size_t k = 0; k < go_open_at_keys(m); k++)
        outer_open_key(st, m, lab, acc, acc_ptr, conds, k);
}

/* Does an open type with a component relation constraint that names a
 * component of an enclosing type (X.682 10.10) stand inside e, the inline
 * types below it included? Only such an open type needs the counters of the
 * lists around it (row 155): a list around nothing else is no limit. */
static int
has_outer_open_below(asn1p_expr_t *e, int depth) {
    asn1p_expr_t *m;
    if(!e || depth > OV_MAXDEPTH) return depth > OV_MAXDEPTH;
    for(size_t k = 0; go_construct_is_open_type(e) && k < go_open_at_keys(e); k++)
        if(go_open_at_outer(e, k)) return 1;
    TQ_FOR(m, &(e->members), next) {
        if(m->expr_type == A1TC_EXTENSIBLE) continue;
        if(has_outer_open_below(m, depth + 1)) return 1;
    }
    return 0;
}

/* Visit the members of cont (the top-level type, a group, an inline struct,
 * or a CHOICE: its alternatives), reached through the C expression acc (a
 * pointer when acc_ptr) under the condition conds (on `in`: every optional
 * hop is present). direct: cont is the top-level type or one of its groups,
 * whose own open types are handled elsewhere. */
static void
outer_visit(struct ov_state *st, asn1p_expr_t *cont, const char *acc,
            int acc_ptr, const char *conds, int direct) {
    struct walk_ctx *ctx = st->ctx;
    asn1p_expr_t *m;
    int idx = 0, is_choice = cont->expr_type == ASN_CONSTR_CHOICE;
    if(st->depth >= OV_MAXDEPTH) return;
    st->fr[st->depth].e = cont;
    st->fr[st->depth].acc = acc;
    st->fr[st->depth].ptr = acc_ptr;
    st->depth++;
    TQ_FOR(m, &(cont->members), next) {
        char *tok, *next, *c;
        int mopt, is_group, ptr;
        if(m->expr_type == A1TC_EXTENSIBLE) continue;
        idx++;
        if(!direct && !is_choice && go_construct_is_open_type(m)) {
            outer_open_type(st, m, m, acc, acc_ptr, conds);
            continue;
        }
        is_group = go_is_struct_kind(m->expr_type)
                   && (m->marker.flags & EM_EXTENSION_GROUP);
        if(!is_group && !m->Identifier) continue;
        mopt = go_member_may_be_absent(m);
        /* a CHOICE alternative (see choice_alt_is_ptr), a group and an
         * OPTIONAL member are pointers */
        ptr = mopt || is_group || (is_choice && choice_alt_is_ptr(m));
        tok = go_mk_member(m);
        next = dfmt("%s%s%s", acc, acc_ptr ? "->" : ".", tok);
        c = dfmt("%s", conds);
        if(is_choice) {
            char *c2 = ptr
                ? dfmt("%s && %s%spresent == %d && %s", conds, acc,
                       acc_ptr ? "->" : ".", idx, next)
                : dfmt("%s && %s%spresent == %d", conds, acc,
                       acc_ptr ? "->" : ".", idx);
            free(c); c = c2;
        } else if(ptr) {
            char *c2 = dfmt("%s && %s", conds, next);
            free(c); c = c2;
        }
        if(is_choice && go_construct_is_open_type(m)) {
            /* an open type alternative: its id is a component of an
             * enclosing type (X.682 10.9, 10.14), checked when the
             * alternative is present */
            outer_open_type(st, m, m, acc, acc_ptr, c);
        } else if(m->expr_type == ASN_CONSTR_SEQUENCE_OF
           || m->expr_type == ASN_CONSTR_SET_OF) {
            /* one loop per list level; the flat elements are values */
            asn1p_expr_t *el = m;
            char *cur = strdup(next);
            int curptr = ptr, nl0 = st->nloops, ok = 1;
            while(el && (el->expr_type == ASN_CONSTR_SEQUENCE_OF
                         || el->expr_type == ASN_CONSTR_SET_OF)) {
                char *e;
                if(st->nloops >= GO_XCHECK_MAXLOOPS) {
                    /* no open type below that has an id to check: the
                     * levels need no counter, the type is no limit */
                    if(!has_outer_open_below(el, 0)) {
                        ok = 0;
                        break;
                    }
                    fprintf(stderr,
                            "asn1cgo: %s: more than %d nested SEQUENCE OF or "
                            "SET OF around an open type whose component "
                            "relation constraint names a component of an "
                            "enclosing type; not supported by the Go backend "
                            "(KNOWN-ISSUES row 155) (module %s)\n",
                            st->top_cid, GO_XCHECK_MAXLOOPS,
                            ctx->module ? ctx->module : "?");
                    ctx->bag->failed = 1;
                    ok = 0;
                    break;
                }
                st->cnt[st->nloops] = dfmt("%s%scount", cur,
                                           curptr ? "->" : ".");
                e = dfmt("%s%sitems[asn1cgo_i%d]", cur,
                         curptr ? "->" : ".", st->nloops);
                st->nloops++;
                free(cur);
                cur = e;
                curptr = 0;     /* the flat elements are values */
                el = TQ_FIRST(&el->members);
            }
            if(ok && el && go_construct_is_open_type(el)
               && go_list_open_elem(m)) {
                /* the elements are open types: the id is checked for each */
                outer_open_type(st, el, m, cur, curptr, c);
            } else if(ok && el && (go_is_struct_kind(el->expr_type)
                            || el->expr_type == ASN_CONSTR_CHOICE))
                outer_visit(st, el, cur, curptr, c, 0);
            while(st->nloops > nl0) free(st->cnt[--st->nloops]);
            free(cur);
        } else if(go_is_struct_kind(m->expr_type)
                  || m->expr_type == ASN_CONSTR_CHOICE) {
            outer_visit(st, m, next, ptr, c, is_group && direct);
        }
        free(tok); free(next); free(c);
    }
    st->depth--;
}

void
go_record_outer_cross_checks(struct walk_ctx *ctx, asn1p_expr_t *top,
                             const char *top_cid) {
    struct ov_state *st = calloc(1, sizeof *st);
    if(!st) abort();
    st->ctx = ctx;
    st->top_cid = top_cid;
    if(go_is_struct_kind(top->expr_type)
       || top->expr_type == ASN_CONSTR_CHOICE)
        outer_visit(st, top, "in", 1, "1", 1);
    free(st);
}
