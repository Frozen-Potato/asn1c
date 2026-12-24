#include "asn1c_internal.h"
#include "asn1c_naming.h"
#include "asn1c_misc.h"
#include <asn1_buffer.h>
#include <genhash.h>

struct intl_name {
    asn1p_expr_t *expr;
    asn1p_expr_t *clashes_with;
    const char *name;
    TQ_ENTRY(struct intl_name) next;
};

genhash_t *used_names_hash;

static struct c_names c_name_impl2(arg_t *arg, asn1p_expr_t *expr,
                                   int avoid_keywords, int register_names);

static void
name_entry_destroy(void *np) {
    struct intl_name *n = np;

    union {
        const char *c_buf;
        char *nc_buf;
    } const_cast;

    asn1p_expr_free(n->expr);
    asn1p_expr_free(n->clashes_with);
    const_cast.c_buf = n->name;
    free(const_cast.nc_buf);
    free(n);
}

/*
 * File-scope ordinary identifiers that the user's names can reach: the
 * enumerators of ENUMERATED, the named numbers of INTEGER, the named bits of
 * BIT STRING and the CHOICE presence names are <type>_<identifier> and
 * <type>_PR_<identifier>, and the generator writes <type>_t, <type>_free,
 * <type>_decode_ber, ... for the type itself. ENUMERATED { s, t } would give
 * X_t twice; so would X ::= ENUMERATED { y-t } with a type X-y. The names that
 * the generator writes for a type are "fixed"; an enumerator whose name is
 * taken gets a trailing '_' (no ASN.1 identifier contains an underscore, so
 * the new name is not the name of another enumerator and does not end like
 * a fixed name), the same in every place that writes it.
 */
struct ord_ent {
    int fixed;          /* a name of the type, not an enumerator */
    char *owner;        /* a token that tells the owners apart */
    char *base;         /* the C name of the owner without the prefix */
    asn1p_expr_t *expr; /* the owner, for the message of a clash */
};

static genhash_t *ord_hash;     /* name -> struct ord_ent */
static genhash_t *ord_decided;  /* owner "|" raw name -> char *final name */
static genhash_t *ord_owners;   /* owner token -> (void *)1, fixed names given */
static int ord_prepass_done;
struct ord_clash {
    char *name;
    asn1p_expr_t *a, *b;
    struct ord_clash *next;
};
static struct ord_clash *ord_clashes;

static void
ord_ent_destroy(void *vp) {
    struct ord_ent *e = vp;
    free(e->owner);
    free(e->base);
    free(e);
}

static void
ord_ent_free_value(void *vp) {
    free(vp);
}

static void
ord_init(void) {
    ord_hash = genhash_new(cmpf_string, hashf_string, free, ord_ent_destroy);
    ord_decided = genhash_new(cmpf_string, hashf_string, free, ord_ent_free_value);
    ord_owners = genhash_new(cmpf_string, hashf_string, free, NULL);
    assert(ord_hash && ord_decided && ord_owners);
    ord_prepass_done = 0;
    ord_clashes = NULL;
}

static void
ord_destroy(void) {
    while(ord_clashes) {
        struct ord_clash *c = ord_clashes;
        ord_clashes = c->next;
        free(c->name);
        free(c);
    }
    if(ord_hash) genhash_destroy(ord_hash);
    if(ord_decided) genhash_destroy(ord_decided);
    if(ord_owners) genhash_destroy(ord_owners);
    ord_hash = ord_decided = ord_owners = NULL;
}

void
c_name_clash_finder_init() {
    assert(used_names_hash == NULL);
    used_names_hash =
        genhash_new(cmpf_string, hashf_string, NULL, name_entry_destroy);
    assert(used_names_hash);
    ord_init();
}

void
c_name_clash_finder_destroy() {
    genhash_destroy(used_names_hash);
    used_names_hash = NULL;
    ord_destroy();
}

static char *
ord_xstrdup(const char *s) {
    char *r = strdup(s);
    assert(r);
    return r;
}

static char *
ord_owner_token(const asn1p_expr_t *e) {
    char buf[600];
    snprintf(buf, sizeof(buf), "%s.%s.%d.%d",
             e->module ? e->module->ModuleName : "",
             e->Identifier ? e->Identifier : "",
             e->spec_index, e->_lineno);
    return ord_xstrdup(buf);
}

/* The suffixes of the names that the generator writes for a type X */
static const char *const ord_type_suffixes[] = {
    "t", "free", "print", "constraint", "decode_ber", "encode_der",
    "decode_xer", "encode_xer", "decode_oer", "encode_oer", "decode_uper",
    "encode_uper", "decode_aper", "encode_aper", 0
};

static void
ord_add(const char *name, int fixed, const char *owner, const char *base,
        asn1p_expr_t *expr) {
    struct ord_ent *e = calloc(1, sizeof(*e));
    assert(e);
    e->fixed = fixed;
    e->owner = ord_xstrdup(owner);
    e->base = ord_xstrdup(base);
    e->expr = expr;
    if(genhash_add(ord_hash, ord_xstrdup(name), e) != 0) assert(0);
}

/* A name of the type that cannot change: refuse it if an enumerator has it */
static void
ord_fixed(const char *name, const char *owner, asn1p_expr_t *expr) {
    struct ord_ent *e = genhash_get(ord_hash, name);
    if(!e) {
        ord_add(name, 1, owner, "", expr);
    } else if(!e->fixed && strcmp(e->owner, owner) != 0) {
        struct ord_clash *c = calloc(1, sizeof(*c));
        assert(c);
        c->name = ord_xstrdup(name);
        c->a = e->expr;
        c->b = expr;
        c->next = ord_clashes;
        ord_clashes = c;
    }
}

static void
ord_fixed_type_names(const char *id, const char *owner, asn1p_expr_t *expr,
                     int typedef_too, int functions, int oer, int per) {
    char buf[600];
    int i;
    for(i = 0; ord_type_suffixes[i]; i++) {
        const char *sfx = ord_type_suffixes[i];
        if(!strcmp(sfx, "t")) {
            if(!typedef_too) continue;
        } else {
            if(!functions) continue;
            if(strstr(sfx, "_oer") && !oer) continue;
            if((strstr(sfx, "_uper") || strstr(sfx, "_aper")) && !per)
                continue;
        }
        snprintf(buf, sizeof(buf), "%s_%s", id, sfx);
        ord_fixed(buf, owner, expr);
    }
}

/*
 * The fixed names of one type. A type of the module has its typedef and
 * its functions; a type written inside another has none, except with
 * -fall-defs-global, which declares the functions of the types that have a
 * descriptor of their own.
 */
static void
ord_register_owner(arg_t *arg, asn1p_expr_t *expr, int top_level) {
    char *tok = ord_owner_token(expr);
    char buf[600];
    struct c_names ns;
    arg_t tmp = *arg;

    if(genhash_get(ord_owners, tok)) {
        free(tok);
        return;
    }
    if(genhash_add(ord_owners, ord_xstrdup(tok),
                   (void *)(top_level ? (size_t)2 : (size_t)1)) != 0)
        assert(0);

    {
        char *mkid = ord_xstrdup(asn1c_make_identifier(AMI_USE_PREFIX, expr, 0));
        int functions = top_level;
        if(!top_level && (arg->flags & A1C_ALL_DEFS_GLOBAL)) {
            tmp.expr = expr;
            tmp.embed = 1;
            functions = expr->expr_type == ASN_BASIC_ENUMERATED
                || (expr->expr_type == ASN_BASIC_INTEGER
                    && asn1c_type_fits_long(&tmp, expr) == FL_FITS_UNSIGN)
                || asn1c_inline_real_base10(&tmp, expr)
                || asn1c_inline_named_bits_padded(&tmp, expr);
        }
        ord_fixed_type_names(mkid, tok, expr, top_level, functions,
                             (arg->flags & A1C_GEN_OER) != 0,
                             (arg->flags & A1C_GEN_PER) != 0);
        free(mkid);
    }

    /* the typedef of the enumerators: enum X { ... } e_X; */
    tmp = *arg;
    tmp.expr = expr;
    tmp.embed = !top_level;
    ns = c_name_impl2(&tmp, expr, 0, 0);
    snprintf(buf, sizeof(buf), "%s%s", asn1c_prefix(), ns.members_name);
    ord_fixed(buf, tok, expr);
    if(expr->expr_type == ASN_CONSTR_CHOICE) {
        /* typedef enum X_PR { X_PR_NOTHING, ... } X_PR; */
        snprintf(buf, sizeof(buf), "%s", ns.presence_name);
        ord_fixed(buf, tok, expr);
    }
    free(tok);
}

static const char *
ord_final_name(arg_t *arg, asn1p_expr_t *owner, const char *base,
               const char *raw, int top_level);

/* Decide the names of the enumerators of every type of the modules first */
static void
ord_prepass(arg_t *arg) {
    asn1p_module_t *mod;
    asn1p_expr_t *e, *v;
    arg_t tmp = *arg;

    ord_prepass_done = 1;
    if(!arg->asn) return;
    TQ_FOR(mod, &arg->asn->modules, mod_next)
    TQ_FOR(e, &mod->members, next) {
        if(e->meta_type != AMT_TYPE || e->lhs_params || !e->Identifier)
            continue;
        ord_register_owner(arg, e, 1);
    }
    TQ_FOR(mod, &arg->asn->modules, mod_next)
    TQ_FOR(e, &mod->members, next) {
        const char *base;
        char *basecopy;
        if(e->meta_type != AMT_TYPE || e->lhs_params || !e->Identifier)
            continue;
        if(e->expr_type != ASN_BASIC_ENUMERATED
           && e->expr_type != ASN_BASIC_INTEGER
           && e->expr_type != ASN_BASIC_BIT_STRING
           && e->expr_type != ASN_CONSTR_CHOICE)
            continue;
        tmp = *arg;
        tmp.expr = e;
        tmp.embed = 0;
        base = c_name_impl2(&tmp, e, 0, 0).base_name;
        basecopy = ord_xstrdup(base);
        TQ_FOR(v, &(e->members), next) {
            char raw[600];
            if(e->expr_type == ASN_CONSTR_CHOICE) {
                if(v->expr_type == A1TC_EXTENSIBLE || !v->Identifier) continue;
                snprintf(raw, sizeof(raw), "%s%s_PR_%s", asn1c_prefix(),
                         basecopy, asn1c_make_identifier(0, v, 0));
            } else {
                if(v->expr_type != A1TC_UNIVERVAL || !v->Identifier) continue;
                snprintf(raw, sizeof(raw), "%s%s_%s", asn1c_prefix(),
                         basecopy, asn1c_make_identifier(0, v, 0));
            }
            (void)ord_final_name(&tmp, e, basecopy, raw, 1);
        }
        free(basecopy);
    }
}

static const char *
ord_final_name(arg_t *arg, asn1p_expr_t *owner, const char *base,
               const char *raw, int top_level) {
    char *tok = ord_owner_token(owner);
    size_t klen = strlen(tok) + strlen(raw) + 2;
    char *key = malloc(klen);
    char *final;
    char *name;
    const char *r;
    struct ord_ent *e;
    int same_base = 0;

    assert(key);
    snprintf(key, klen, "%s|%s", tok, raw);
    r = genhash_get(ord_decided, key);
    if(r) {
        free(key);
        free(tok);
        return r;
    }

    name = ord_xstrdup(raw);
    for(;;) {
        e = genhash_get(ord_hash, name);
        if(!e || (!e->fixed && !strcmp(e->owner, tok)))
            break;
        /*
         * Two types of one C name (inline types of the same name in two
         * places, without -fcompound-names) clash as types already, and are
         * reported as such: their enumerators are not told apart here.
         */
        if(!e->fixed && !strcmp(e->base, base)) {
            same_base = 1;
            break;
        }
        {
            size_t n = strlen(name);
            char *bigger = malloc(n + 2);
            assert(bigger);
            memcpy(bigger, name, n);
            bigger[n] = '_';
            bigger[n + 1] = '\0';
            free(name);
            name = bigger;
        }
    }
    if(!e && !same_base) ord_add(name, 0, tok, base, owner);
    final = name;
    if(genhash_add(ord_decided, key, final) != 0) assert(0);
    free(tok);
    (void)arg;
    (void)top_level;
    return final;
}

/*
 * The C name of an enumerator, named bit, named number or CHOICE presence
 * of arg->expr: `raw` is <type>_<identifier> or <type>_PR_<identifier>.
 */
static const char *
ord_name(arg_t *arg, const char *base, const char *raw) {
    asn1p_expr_t *owner = arg->expr;
    int top_level = 0;
    char *tok;
    void *known;
    const char *r;

    if(!ord_hash) return raw;
    if(!ord_prepass_done) ord_prepass(arg);
    tok = ord_owner_token(owner);
    known = genhash_get(ord_owners, tok);
    free(tok);
    if(known) {
        top_level = known == (void *)(size_t)2;
    } else {
        asn1p_expr_t *e;
        if(owner->module) {
            TQ_FOR(e, &owner->module->members, next) {
                if(e == owner) { top_level = 1; break; }
            }
        }
        ord_register_owner(arg, owner, top_level);
    }
    r = ord_final_name(arg, owner, base, raw, top_level);
    return r;
}

/*
 * The open type CHOICE (ASN_CONSTR_OPEN_TYPE) is synthesized afresh every time
 * the compiler needs it (the type declaration, the type selector function),
 * each time as a new asn1p_expr_t built from the same source member.
 * Two such exprs generate identical code (and thus identical names) only if
 * they were built from the very same declaration: same parent expression
 * (which is the unique specialization clone for parameterized types),
 * same module, same identifier, same line, same type index.
 */
static int
same_synthesized_open_type(const asn1p_expr_t *a, const asn1p_expr_t *b) {
    return a->expr_type == ASN_CONSTR_OPEN_TYPE
           && b->expr_type == ASN_CONSTR_OPEN_TYPE
           && a->parent_expr != NULL
           && a->parent_expr == b->parent_expr
           && a->module == b->module
           && a->_lineno == b->_lineno
           && a->_type_unique_index == b->_type_unique_index
           && a->Identifier && b->Identifier
           && strcmp(a->Identifier, b->Identifier) == 0;
}

static void
register_global_name(asn1p_expr_t *expr, const char *name) {
    struct intl_name *n;

    n = genhash_get(used_names_hash, (const void *)name);
    if(n) {
        if(!(expr->_mark & TM_NAMEGIVEN) && (expr != n->expr)) {
            if(same_synthesized_open_type(expr, n->expr)) return;
            n->clashes_with = expr;
            expr->ref_cnt++;
            return;
        }
    }

    if(expr->_mark & TM_NAMEGIVEN)
        return;

    char *name_copy = strdup(name);

    n = calloc(1, sizeof(*n));
    assert(n);
    n->expr = expr;
    expr->ref_cnt++;
    n->name = name_copy;
    int ret = genhash_add(used_names_hash, name_copy, n);
    assert(ret == 0);
}

int
c_name_clash(arg_t *arg) {
    struct intl_name *n;
    size_t n_clashes = 0;
    const size_t max_clashes = 5;

    genhash_iter_t iter;

    genhash_iter_init(&iter, used_names_hash, 0);
    while(genhash_iter(&iter, NULL, (void *)&n)) {
        if(n->clashes_with) {
            if(n_clashes++ > max_clashes) continue;
            FATAL(
                "Name \"%s\" is generated by %s.%s at line %s:%d and "
                "%s.%s at line %s:%d",
                n->name, n->expr->module->ModuleName, n->expr->Identifier,
                n->expr->module->source_file_name, n->expr->_lineno,
                n->clashes_with->module->ModuleName,
                n->clashes_with->Identifier,
                n->clashes_with->module->source_file_name,
                n->clashes_with->_lineno);
        }
    }

    genhash_iter_done(&iter);

    {
        struct ord_clash *c;
        for(c = ord_clashes; c; c = c->next) {
            if(n_clashes++ > max_clashes) continue;
            FATAL(
                "Name \"%s\" is generated by %s.%s at line %s:%d and "
                "%s.%s at line %s:%d",
                c->name, c->a->module->ModuleName, c->a->Identifier,
                c->a->module->source_file_name, c->a->_lineno,
                c->b->module->ModuleName, c->b->Identifier,
                c->b->module->source_file_name, c->b->_lineno);
        }
    }

    if(n_clashes > max_clashes) {
        FATAL("... %zu more name clashes not shown", n_clashes - max_clashes);
    }

    return n_clashes > 0;
}


static abuf *
construct_base_name(abuf *buf, asn1p_expr_t *expr, int compound_names,
                    int avoid_keywords, enum ami_flags_e flag) {
    const char *id;

    assert(buf);

    if(compound_names && expr->parent_expr) {
        construct_base_name(buf, expr->parent_expr, compound_names, 0, flag);
        if(buf->length) {
            abuf_str(buf, "__"); /* component separator */
        }
    }

    id = asn1c_make_identifier(
        ((avoid_keywords && !buf->length) ? AMI_CHECK_RESERVED : 0) | flag, expr, 0);

    abuf_str(buf, id);

    return buf;
}

static struct c_names
c_name_impl2(arg_t *arg, asn1p_expr_t *expr, int avoid_keywords,
             int register_names) {
    asn1p_expr_type_e expr_type = expr->expr_type;
    struct c_names names;
    int compound_names = 0;

    static abuf b_type_asn_name;
    static abuf b_type_part_name;
    static abuf b_type_base_name;
    static abuf b_type_c_name;
    static abuf b_type_constrained_c_name;
    static abuf b_asn_name;
    static abuf b_part_name;
    static abuf b_base_name;
    static abuf b_short_name;
    static abuf b_full_name;
    static abuf b_as_member;
    static abuf b_presence_enum;
    static abuf b_presence_name;
    static abuf b_members_enum;
    static abuf b_members_name;

    abuf_clear(&b_type_asn_name);
    abuf_clear(&b_type_part_name);
    abuf_clear(&b_type_base_name);
    abuf_clear(&b_type_c_name);
    abuf_clear(&b_type_constrained_c_name);
    abuf_clear(&b_asn_name);
    abuf_clear(&b_base_name);
    abuf_clear(&b_part_name);
    abuf_clear(&b_short_name);
    abuf_clear(&b_full_name);
    abuf_clear(&b_as_member);
    abuf_clear(&b_presence_enum);
    abuf_clear(&b_presence_name);
    abuf_clear(&b_members_enum);
    abuf_clear(&b_members_name);

    abuf_str(&b_type_asn_name, asn1c_type_name(arg, expr, TNF_UNMODIFIED));
    abuf_str(&b_type_part_name, asn1c_type_name(arg, expr, TNF_SAFE));
    abuf_str(&b_type_base_name, asn1c_type_name(arg, expr, TNF_SAFE));
    abuf_str(&b_type_c_name, asn1c_type_name(arg, expr, TNF_CTYPE));
    abuf_str(&b_type_constrained_c_name,
             asn1c_type_name(arg, expr, TNF_CONSTYPE));


    if((arg->flags & A1C_COMPOUND_NAMES)) {
        if((expr_type & ASN_CONSTR_MASK)
           || expr_type == ASN_BASIC_ENUMERATED
           || ((expr_type == ASN_BASIC_INTEGER
                || expr_type == ASN_BASIC_BIT_STRING
                || expr_type == ASN_BASIC_REAL))) {
            compound_names = 1;
        }
    }

    construct_base_name(&b_asn_name, expr, 0, 0, 0);
    construct_base_name(&b_part_name, expr, 0, 0, AMI_USE_PREFIX);
    construct_base_name(&b_base_name, expr, compound_names, avoid_keywords, 0);
    construct_base_name(&b_as_member, expr, 0, 1, 0);

    static abuf tmp_compoundable_part_name;
    static abuf compound_part_name;
    abuf_clear(&tmp_compoundable_part_name);
    abuf_clear(&compound_part_name);
    construct_base_name(&tmp_compoundable_part_name, expr, compound_names, 0, 0);
    construct_base_name(&compound_part_name, expr, 1, 0, 0);

    if(strlen(asn1c_prefix()) == 0) {
        if(!expr->_anonymous_type) {
            if(arg->embed) {
                abuf_printf(&b_short_name, "%s", b_as_member.buffer);
            } else {
                abuf_printf(&b_short_name, "%s_t", b_as_member.buffer);
            }
        }
        abuf_printf(&b_full_name, "struct %s", b_base_name.buffer);
        abuf_printf(&b_presence_enum, "enum %s_PR", tmp_compoundable_part_name.buffer);
        abuf_printf(&b_presence_name, "%s_PR", tmp_compoundable_part_name.buffer);
        abuf_printf(&b_members_enum, "enum %s", b_base_name.buffer);
        abuf_printf(&b_members_name, "e_%s", tmp_compoundable_part_name.buffer);
   } else {
        if(!expr->_anonymous_type) {
            if(arg->embed) {
                abuf_printf(&b_short_name, "%s%s", asn1c_prefix(), b_as_member.buffer);
            } else {
                abuf_printf(&b_short_name, "%s%s_t", asn1c_prefix(), b_as_member.buffer);
            }
        }
        abuf_printf(&b_full_name, "struct %s%s", asn1c_prefix(), b_base_name.buffer);
        abuf_printf(&b_presence_enum, "enum %s%s_PR", asn1c_prefix(), tmp_compoundable_part_name.buffer);
        abuf_printf(&b_presence_name, "%s%s_PR", asn1c_prefix(), tmp_compoundable_part_name.buffer);
        abuf_printf(&b_members_enum, "enum %s%s", asn1c_prefix(), b_base_name.buffer);
        abuf_printf(&b_members_name, "e_%s%s", asn1c_prefix(), tmp_compoundable_part_name.buffer);
    }

    names.type.asn_name = b_type_asn_name.buffer;
    names.type.base_name = b_type_base_name.buffer;
    names.type.part_name = b_type_part_name.buffer;
    names.type.c_name = b_type_c_name.buffer;
    names.type.constrained_c_name = b_type_constrained_c_name.buffer;
    names.asn_name = b_asn_name.buffer;
    names.part_name = b_part_name.buffer;
    names.base_name = b_base_name.buffer;
    names.short_name = b_short_name.buffer;
    names.full_name = b_full_name.buffer;
    names.as_member = b_as_member.buffer;
    names.presence_enum = b_presence_enum.buffer;
    names.presence_name = b_presence_name.buffer;
    names.members_enum = b_members_enum.buffer;
    names.members_name = b_members_name.buffer;
    names.compound_name = compound_part_name.buffer;

    /*
     * A member that is a reference with its own descriptor (a type with a
     * NamedBitList and a size of the member's own, see
     * asn1c_inline_named_bits_padded()) writes none of these names: its
     * members are those of the type it names.
     */
    /* A base 10 REAL written in place (asn1c_inline_real_base10()) has a
     * descriptor of its own and writes none of them either */
    if(!register_names
       || (expr_type == A1TC_REFERENCE && expr->parent_expr)
       || (expr_type == ASN_BASIC_REAL && expr->parent_expr
           && asn1c_inline_real_base10(arg, expr))
       /* nor does a REAL written in place and narrowed to a float: its
        * descriptor is static and its C type is float */
       || (expr_type == ASN_BASIC_REAL && expr->parent_expr
           && asn1c_REAL_storage(arg, expr) == RL_FITS_FLOAT32)
       /* nor does an EMBEDDED PDV or CHARACTER STRING written in place,
        * which has a descriptor of its own when it is predefined: its
        * type is the skeleton's */
       || ((expr_type == ASN_BASIC_EMBEDDED_PDV
            || expr_type == ASN_BASIC_CHARACTER_STRING) && expr->parent_expr))
        return names;

    /* A _subset_ of names is checked against being globally unique */
    register_global_name(expr, names.base_name);
    register_global_name(expr, names.full_name);
    register_global_name(expr, names.presence_enum);
    register_global_name(expr, names.presence_name);
    register_global_name(expr, names.members_enum);
    register_global_name(expr, names.members_name);

    expr->_mark |= TM_NAMEGIVEN;

    return names;
}

static struct c_names
c_name_impl(arg_t *arg, asn1p_expr_t *expr, int avoid_keywords) {
    return c_name_impl2(arg, expr, avoid_keywords, 1);
}

/*
 * The C type names of the expression for code that only refers to the type
 * (the constraint check of a member). The names of the expression itself are
 * not entered into the table of generated names: a component is no global
 * name, SEQUENCE { f REAL (0..9) } and CHOICE { f REAL (0..9) } do not clash.
 */
struct c_names
c_type_names(arg_t *arg) {
    return c_name_impl2(arg, arg->expr, 1, 0);
}

struct c_names
c_name(arg_t *arg) {
    return c_name_impl(arg, arg->expr, 1);
}

struct c_names
c_expr_name(arg_t *arg, asn1p_expr_t *expr) {
    return c_name_impl(arg, expr, 1);
}

const char *
c_member_name(arg_t *arg, asn1p_expr_t *expr) {
    static abuf ab;
    char *base;
    const char *n;

    abuf_clear(&ab);

    /* NB: do not use part_name, doesn't work for -fcompound-names */
    base = ord_xstrdup(c_name_impl(arg, arg->expr, 0).base_name);
    abuf_str(&ab, asn1c_prefix());
    abuf_str(&ab, base);
    abuf_str(&ab, "_");
    abuf_str(&ab, asn1c_make_identifier(0, expr, 0));

    /* the name may be taken by the type itself (X ::= ENUMERATED { t }) */
    n = ord_name(arg, base, ab.buffer);
    if(n != ab.buffer) {
        char *copy = ord_xstrdup(n);
        abuf_clear(&ab);
        abuf_str(&ab, copy);
        free(copy);
    }
    free(base);

    return ab.buffer;
}


const char *
c_presence_name(arg_t *arg, asn1p_expr_t *expr) {
    static abuf ab;

    abuf_clear(&ab);

    abuf_str(&ab, asn1c_prefix());
    if(expr) {
        char *base;
        const char *n;
        /* NB: do not use part_name, doesn't work for -fcompound-names */
        base = ord_xstrdup(c_name_impl(arg, arg->expr, 0).base_name);
        abuf_str(&ab, base);
        abuf_str(&ab, "_PR_");
        abuf_str(&ab, asn1c_make_identifier(0, expr, 0));
        n = ord_name(arg, base, ab.buffer);
        if(n != ab.buffer) {
            char *copy = ord_xstrdup(n);
            abuf_clear(&ab);
            abuf_str(&ab, copy);
            free(copy);
        }
        free(base);
    } else {
        abuf_printf(&ab, "%s_PR_NOTHING",
                    c_name_impl(arg, arg->expr, 0).base_name);
    }

    return ab.buffer;
}

/* <T>_PR_unknown of an open type CHOICE (-fopen-type-unknown) */
const char *
c_presence_unknown_name(arg_t *arg) {
    static abuf ab;

    abuf_clear(&ab);
    abuf_str(&ab, asn1c_prefix());
    abuf_printf(&ab, "%s_PR_unknown", c_name_impl(arg, arg->expr, 0).base_name);
    return ab.buffer;
}

const char *
c_names_format(struct c_names ns) {
    static abuf nbuf;
    abuf_clear(&nbuf);

#define FMT_COMPONENT(x) abuf_printf(&nbuf, " ." #x "=\"%s\",", ns.x);

    abuf_str(&nbuf, "{");
    FMT_COMPONENT(type.asn_name);
    FMT_COMPONENT(type.part_name);
    FMT_COMPONENT(type.base_name);
    FMT_COMPONENT(type.c_name);
    FMT_COMPONENT(type.constrained_c_name);
    FMT_COMPONENT(asn_name);
    FMT_COMPONENT(part_name);
    FMT_COMPONENT(base_name);
    FMT_COMPONENT(full_name);
    FMT_COMPONENT(short_name);
    FMT_COMPONENT(full_name);
    FMT_COMPONENT(as_member);
    FMT_COMPONENT(presence_enum);
    FMT_COMPONENT(presence_name);
    FMT_COMPONENT(members_enum);
    FMT_COMPONENT(members_name);
    abuf_printf(&nbuf, " .members_name=\"%s\" }", ns.members_name);
    return nbuf.buffer;
}

