#include <stdarg.h>
#include <ctype.h>
#include "asn1c_internal.h"
#include "asn1c_ioc.h"
#include "asn1c_naming.h"
#include "asn1c_out.h"
#include "asn1c_misc.h"
#include <asn1fix_export.h>
#include <asn1print.h>
#include <genhash.h>

#define MKID(expr) asn1c_make_identifier(AMI_USE_PREFIX, (expr), 0)

/*
 * Do the types written in two objects mean the same, so that one alternative
 * of the open type can hold both? Their text is not enough: a value, value
 * set or type reference is looked up in the module it is written in, and
 * tags, DEFAULTs, members and the tagging and extensibility defaults of the
 * module count too. A doubt is "not the same": a second alternative is only
 * another name, a wrong merge is another type's constraints.
 */
struct type_same {
    asn1p_t *asn;
    /* The pairs compared or being compared. Every test is a conjunction, so
     * a pair met again (a recursive type) can be taken as equal. */
    struct type_pair {
        const asn1p_expr_t *a, *b;
    } *seen;
    size_t seen_count, seen_size;
    /* `b` is a type written in a value, which asn1fix has not processed:
     * it has no automatic tags and no enumeration numbers yet */
    int in_value;
};

/* How far a chain of references is followed */
#define TYPE_SAME_CHAIN 64

static int type_same_expr(struct type_same *, const asn1p_expr_t *,
                          const asn1p_expr_t *);
static int type_same_value(struct type_same *, const asn1p_value_t *,
                           const asn1p_expr_t *, const asn1p_value_t *,
                           const asn1p_expr_t *);

/* What `ref`, written in `e` with the actual parameters `pspecs`, names. */
static asn1p_expr_t *
type_same_lookup(struct type_same *ts, const asn1p_expr_t *e,
                 const asn1p_ref_t *ref, asn1p_expr_t *pspecs) {
    asn1p_expr_t from = *e;
    asn1p_ref_t name = *ref;
    size_t i;

    /* C.&field: the class (or object set) C */
    for(i = 1; i < name.comp_count; i++) {
        if(name.components[i].name[0] == '&') {
            name.comp_count = i;
            break;
        }
    }
    if(ref->module) from.module = ref->module;
    from.rhs_pspecs = pspecs;
    return WITH_MODULE_NAMESPACE(
        from.module, ns,
        asn1f_lookup_symbol_ex(ts->asn, ns, &from, &name));
}

/* The type that the reference of `t` names, or NULL */
static asn1p_expr_t *
type_same_referred(struct type_same *ts, const asn1p_expr_t *t) {
    return t->reference
               ? type_same_lookup(ts, t, t->reference, t->rhs_pspecs)
               : NULL;
}

/* The named number or enumeration item `name` of the type of `e` */
static const asn1p_expr_t *
type_same_named(struct type_same *ts, const asn1p_expr_t *e,
                const char *name) {
    for(int depth = 0; e && depth < TYPE_SAME_CHAIN; depth++) {
        const asn1p_expr_t *m;
        TQ_FOR(m, &(e->members), next) {
            if(m->meta_type == AMT_VALUE && m->value && m->Identifier
               && strcmp(m->Identifier, name) == 0)
                return m;
        }
        e = type_same_referred(ts, e);
    }
    return NULL;
}

/* The value behind the value references; *e is where it is written. */
static const asn1p_value_t *
type_same_resolve(struct type_same *ts, const asn1p_value_t *v,
                  const asn1p_expr_t **e) {
    for(int depth = 0;
        v->type == ATV_REFERENCED && depth < TYPE_SAME_CHAIN; depth++) {
        const asn1p_ref_t *ref = v->value.reference;
        const asn1p_expr_t *target = NULL;
        if(ref->comp_count == 1)
            target = type_same_named(ts, *e, ref->components[0].name);
        if(!target) target = type_same_lookup(ts, *e, ref, NULL);
        if(!target || !target->value || target->value == v) break;
        v = target->value;
        *e = target;
    }
    return v;
}

/* An identifier inside the text of a value that is not parsed */
static int
type_same_word(struct type_same *ts, const char *word, size_t len,
               const asn1p_expr_t *ea, const asn1p_expr_t *eb) {
    const asn1p_expr_t *ta, *tb;
    asn1p_ref_t *ref = asn1p_ref_new(ea->_lineno, ea->module);
    char *name = malloc(len + 1);
    int same = 0;

    if(ref && name) {
        memcpy(name, word, len);
        name[len] = '\0';
        if(asn1p_ref_add_component(ref, name, RLT_lowercase) == 0) {
            ref->module = NULL; /* each side looks in its own module */
            ta = type_same_lookup(ts, ea, ref, NULL);
            tb = type_same_lookup(ts, eb, ref, NULL);
            if(!ta || !tb || !ta->value || !tb->value)
                same = (!ta == !tb);
            else
                same = type_same_value(ts, ta->value, ta, tb->value, tb);
        }
    }
    free(name);
    asn1p_ref_free(ref);
    return same;
}

static int
type_same_text(struct type_same *ts, const char *text, size_t size,
               const asn1p_expr_t *ea, const asn1p_expr_t *eb) {
    size_t i = 0;
    while(i < size) {
        if(text[i] == '"' || text[i] == '\'') {
            char quote = text[i++];
            while(i < size && text[i] != quote) i++;
            i++;
        } else if(isalnum((unsigned char)text[i])) {
            size_t start = i;
            while(i < size && (isalnum((unsigned char)text[i])
                               || text[i] == '-'))
                i++;
            if(islower((unsigned char)text[start])
               && !type_same_word(ts, text + start, i - start, ea, eb))
                return 0;
        } else {
            i++;
        }
    }
    return 1;
}

static int
type_same_constraint(struct type_same *ts, const asn1p_constraint_t *a,
                     const asn1p_expr_t *ea, const asn1p_constraint_t *b,
                     const asn1p_expr_t *eb);

/* The member `name` of the type of `e`, or with no name its first one
 * (the element of a list): what an inner subtype constraint applies to. */
static const asn1p_expr_t *
type_same_component(struct type_same *ts, const asn1p_expr_t *e,
                    const char *name) {
    const asn1p_expr_t *t = e;
    for(int depth = 0; t && depth < TYPE_SAME_CHAIN; depth++) {
        const asn1p_expr_t *m;
        TQ_FOR(m, &(t->members), next) {
            if(!name || (m->Identifier && strcmp(m->Identifier, name) == 0))
                return m;
        }
        t = type_same_referred(ts, t);
    }
    return e;
}

/* WITH COMPONENTS: each element names a component, it is not a value. */
static int
type_same_components(struct type_same *ts, const asn1p_constraint_t *a,
                     const asn1p_expr_t *ea, const asn1p_constraint_t *b,
                     const asn1p_expr_t *eb) {
    for(unsigned i = 0; i < a->el_count; i++) {
        const asn1p_constraint_t *na = a->elements[i], *nb = b->elements[i];
        const char *name = NULL;
        if(na->type != nb->type || na->presence != nb->presence
           || na->el_count != nb->el_count || !na->value != !nb->value
           || (na->value && asn1p_value_compare(na->value, nb->value)))
            return 0;
        if(na->value && na->value->type == ATV_REFERENCED) {
            const asn1p_ref_t *ref = na->value->value.reference;
            name = ref->components[ref->comp_count - 1].name;
        }
        for(unsigned k = 0; k < na->el_count; k++) {
            if(!type_same_constraint(ts, na->elements[k],
                                     type_same_component(ts, ea, name),
                                     nb->elements[k],
                                     type_same_component(ts, eb, name)))
                return 0;
        }
    }
    return 1;
}

static int
type_same_constraint(struct type_same *ts, const asn1p_constraint_t *a,
                     const asn1p_expr_t *ea, const asn1p_constraint_t *b,
                     const asn1p_expr_t *eb) {
    if(!a || !b) return a == b;
    if(a->type != b->type || a->presence != b->presence
       || a->el_count != b->el_count)
        return 0;
    if(!type_same_value(ts, a->containedSubtype, ea, b->containedSubtype, eb)
       || !type_same_value(ts, a->value, ea, b->value, eb)
       || !type_same_value(ts, a->encoding, ea, b->encoding, eb)
       || !type_same_value(ts, a->range_start, ea, b->range_start, eb)
       || !type_same_value(ts, a->range_stop, ea, b->range_stop, eb))
        return 0;
    if(a->type == ACT_CT_WCOMPS)
        return type_same_components(ts, a, ea, b, eb);
    if(a->type == ACT_CT_WCOMP) {
        ea = type_same_component(ts, ea, NULL);
        eb = type_same_component(ts, eb, NULL);
    }
    for(unsigned i = 0; i < a->el_count; i++) {
        /* {Set}{@id}: the @ references name components */
        if(a->type == ACT_CA_CRC && i > 0) {
            const asn1p_value_t *va = a->elements[i]->value;
            const asn1p_value_t *vb = b->elements[i]->value;
            if(!va != !vb || (va && asn1p_value_compare(va, vb))) return 0;
            /* several of them */
            if(a->elements[i]->type != b->elements[i]->type
               || a->elements[i]->el_count != b->elements[i]->el_count)
                return 0;
            for(unsigned k = 0; k < a->elements[i]->el_count; k++)
                if(asn1p_value_compare(a->elements[i]->elements[k]->value,
                                       b->elements[i]->elements[k]->value))
                    return 0;
        } else if(!type_same_constraint(ts, a->elements[i], ea,
                                        b->elements[i], eb)) {
            return 0;
        }
    }
    return 1;
}

static int
type_same_value(struct type_same *ts, const asn1p_value_t *a,
                const asn1p_expr_t *ea, const asn1p_value_t *b,
                const asn1p_expr_t *eb) {
    if(!a || !b) return a == b;
    a = type_same_resolve(ts, a, &ea);
    b = type_same_resolve(ts, b, &eb);
    if(a->type == ATV_REFERENCED && b->type == ATV_REFERENCED) {
        /* a value set or an object set, or a name that is not found */
        const asn1p_expr_t *ta =
            type_same_lookup(ts, ea, a->value.reference, NULL);
        const asn1p_expr_t *tb =
            type_same_lookup(ts, eb, b->value.reference, NULL);
        if(ta && tb) return type_same_expr(ts, ta, tb);
        return !ta && !tb && asn1p_value_compare(a, b) == 0;
    }
    switch(a->type) {
    case ATV_TYPE:
        return b->type == ATV_TYPE
               && type_same_expr(ts, a->value.v_type, b->value.v_type);
    case ATV_VALUESET:
        return b->type == ATV_VALUESET
               && type_same_constraint(ts, a->value.constraint, ea,
                                       b->value.constraint, eb);
    case ATV_CHOICE_IDENTIFIER:
        return b->type == ATV_CHOICE_IDENTIFIER
               && strcmp(a->value.choice_identifier.identifier,
                         b->value.choice_identifier.identifier) == 0
               && type_same_value(ts, a->value.choice_identifier.value, ea,
                                  b->value.choice_identifier.value, eb);
    case ATV_CONTAINING:
        return b->type == ATV_CONTAINING
               && type_same_value(ts, a->value.v_value, ea,
                                  b->value.v_value, eb);
    case ATV_UNPARSED:
        return asn1p_value_compare(a, b) == 0
               && type_same_text(ts, (const char *)a->value.string.buf,
                                 a->value.string.size, ea, eb);
    default: {
        /* NOT-A-NUMBER written twice is one value */
        int prev = asn1p_value_set_nan_same(1);
        int same = asn1p_value_compare(a, b) == 0;
        asn1p_value_set_nan_same(prev);
        return same;
    }
    }
}

static int
type_same_string(const char *a, const char *b) {
    return (!a || !b) ? a == b : strcmp(a, b) == 0;
}

/* The JSON encoding instructions that apply to the type (X.697) */
static int
type_same_jer(const asn1p_expr_t *a, const asn1p_expr_t *b) {
    if(!type_same_string(a->jer_name, b->jer_name)
       || a->jer_base64 != b->jer_base64
       || a->jer_base64_final != b->jer_base64_final
       || a->jer_unwrapped_final != b->jer_unwrapped_final
       || a->jer_array_final != b->jer_array_final
       || a->jer_object_final != b->jer_object_final
       || !a->jer_text_final != !b->jer_text_final
       || a->jer_text_count != b->jer_text_count)
        return 0;
    for(size_t i = 0; i < a->jer_text_count; i++) {
        if(!type_same_string(a->jer_text_names[i], b->jer_text_names[i]))
            return 0;
    }
    return 1;
}

static int
type_same_tag(const asn1p_expr_t *a, const asn1p_expr_t *b) {
    int explicit_a, explicit_b;
    if(a->tag.tag_class != b->tag.tag_class) return 0;
    if(a->tag.tag_class == TC_NOCLASS) return 1;
    if(a->tag.tag_value != b->tag.tag_value) return 0;
    explicit_a = a->tag.tag_mode == TM_EXPLICIT
                 || (a->tag.tag_mode == TM_DEFAULT
                     && !(asn1p_expr_module_flags(a, a->module)
                          & (MSF_IMPLICIT_TAGS | MSF_AUTOMATIC_TAGS)));
    explicit_b = b->tag.tag_mode == TM_EXPLICIT
                 || (b->tag.tag_mode == TM_DEFAULT
                     && !(asn1p_expr_module_flags(b, b->module)
                          & (MSF_IMPLICIT_TAGS | MSF_AUTOMATIC_TAGS)));
    if(a->tag.inner_count != b->tag.inner_count) return 0;
    if(!a->tag.inner_count) return explicit_a == explicit_b;
    /* The tags outside are EXPLICIT: compare those inside */
    for(int n = 1; n <= a->tag.inner_count; n++) {
        struct asn1p_type_tag_s x = asn1p_tag_nth(&a->tag, n);
        struct asn1p_type_tag_s y = asn1p_tag_nth(&b->tag, n);
        if(x.tag_class != y.tag_class || x.tag_value != y.tag_value
           || x.tag_mode != y.tag_mode)
            return 0;
    }
    return 1;
}

/* What AUTOMATIC TAGS and EXTENSIBILITY IMPLIED add to the text of a type */
static int
type_same_defaults(const asn1p_expr_t *e) {
    const asn1p_expr_t *m;
    int tagged = 0, extensible = 0, result = 0;
    int list = e->expr_type == ASN_CONSTR_SEQUENCE
               || e->expr_type == ASN_CONSTR_SET
               || e->expr_type == ASN_CONSTR_CHOICE;

    if(!list && e->expr_type != ASN_BASIC_ENUMERATED) return 0;
    if(!TQ_FIRST(&e->members)) return 0;
    TQ_FOR(m, &(e->members), next) {
        if(m->expr_type == A1TC_EXTENSIBLE) extensible = 1;
        else if(m->tag.tag_class != TC_NOCLASS) tagged = 1;
    }
    if(list && !tagged && (asn1p_expr_module_flags(e, e->module) & MSF_AUTOMATIC_TAGS))
        result |= 1;
    if(!extensible && (asn1p_expr_module_flags(e, e->module) & MSF_EXTENSIBILITY_IMPLIED))
        result |= 2;
    return result;
}

struct type_tag {
    int tag_class;
    asn1c_integer_t tag_value;
    int is_explicit;
};

static int
type_same_members(struct type_same *ts, const asn1p_expr_t *a,
                  const asn1p_expr_t *b) {
    const asn1p_expr_t *ma = TQ_FIRST(&a->members);
    const asn1p_expr_t *mb = TQ_FIRST(&b->members);

    for(; ma && mb; ma = TQ_NEXT(ma, next), mb = TQ_NEXT(mb, next)) {
        /* OPTIONAL and DEFAULT, not how the member is stored */
        int bits = EM_DEFAULT & ~EM_INDIRECT;
        if(!type_same_string(ma->Identifier, mb->Identifier)
           || (ma->marker.flags & bits) != (mb->marker.flags & bits)
           || !type_same_value(ts, ma->marker.default_value, ma,
                               mb->marker.default_value, mb)
           || !type_same_expr(ts, ma, mb))
            return 0;
    }
    return !ma && !mb;
}

/* The name the parameterization gives to the type of an actual parameter */
static int
type_same_actual_name(const char *name) {
    return strncmp(name, "Actual-", 7) == 0
           || strncmp(name, "TaggedActual-", 13) == 0;
}

static int
type_same_reference(struct type_same *ts, const asn1p_expr_t *a,
                    const asn1p_expr_t *b) {
    const asn1p_ref_t *ra = a->reference, *rb = b->reference;
    const asn1p_expr_t *ta, *tb;

    if(!ra || !rb) return ra == rb;
    if(ra->comp_count != rb->comp_count) return 0;
    for(size_t i = 0; i < ra->comp_count; i++) {
        const char *na = ra->components[i].name, *nb = rb->components[i].name;
        if(strcmp(na, nb)
           && !(type_same_actual_name(na) && type_same_actual_name(nb)))
            return 0;
    }
    ta = type_same_referred(ts, a);
    tb = type_same_referred(ts, b);
    if(!ta || !tb) return !ta && !tb;
    return type_same_expr(ts, ta, tb);
}

/* A tag which AUTOMATIC TAGS gave to `a`, and `b` does not have yet */
static int
type_auto_tagged(const asn1p_expr_t *a, const asn1p_expr_t *b) {
    return b->tag.tag_class == TC_NOCLASS
           && a->tag.tag_class == TC_CONTEXT_SPECIFIC
           && (asn1p_expr_module_flags(b, b->module) & MSF_AUTOMATIC_TAGS);
}

static int
type_same_expr(struct type_same *ts, const asn1p_expr_t *a,
               const asn1p_expr_t *b) {
    const asn1p_constraint_t *ca, *cb;

    if(a == b) return 1;
    if(!a || !b) return 0;
    for(size_t i = 0; i < ts->seen_count; i++) {
        if(ts->seen[i].a == a && ts->seen[i].b == b) return 1;
    }
    if(ts->seen_count == ts->seen_size) {
        size_t size = ts->seen_size ? ts->seen_size * 2 : 32;
        struct type_pair *seen = realloc(ts->seen, size * sizeof(*seen));
        if(!seen) return 0;
        ts->seen = seen;
        ts->seen_size = size;
    }
    ts->seen[ts->seen_count].a = a;
    ts->seen[ts->seen_count].b = b;
    ts->seen_count++;

    if(a->expr_type != b->expr_type
       || (!type_same_tag(a, b) && !(ts->in_value && type_auto_tagged(a, b)))
       || !type_same_jer(a, b)
       || (!ts->in_value && type_same_defaults(a) != type_same_defaults(b)))
        return 0;
    ca = a->combined_constraints ? a->combined_constraints : a->constraints;
    cb = b->combined_constraints ? b->combined_constraints : b->constraints;
    if(!type_same_constraint(ts, ca, a, cb, b)) return 0;
    if(!(ts->in_value && a->meta_type == AMT_VALUE && !b->value)
       && !type_same_value(ts, a->value, a, b->value, b))
        return 0;
    if(!type_same_reference(ts, a, b)) return 0;
    /* The actual parameters: two instances of one template */
    if(!a->rhs_pspecs != !b->rhs_pspecs) return 0;
    if(a->rhs_pspecs && !type_same_members(ts, a->rhs_pspecs, b->rhs_pspecs))
        return 0;
    return type_same_members(ts, a, b);
}

/*
 * Do the two identifiers give the same C name? The identifier of a type
 * written in place is its text, so (0..5) and ( 0..5) differ there only.
 */
static int
type_same_c_name(const asn1p_expr_t *a, const asn1p_expr_t *b) {
    char *name;
    int same;

    name = strdup(asn1c_make_identifier(AMI_USE_PREFIX, (asn1p_expr_t *)(uintptr_t)a, NULL));
    if(!name) return 0;
    same = !strcmp(name, asn1c_make_identifier(AMI_USE_PREFIX,
                                               (asn1p_expr_t *)(uintptr_t)b,
                                               NULL));
    free(name);
    return same;
}

int
asn1c_open_type_same(asn1p_t *asn, const asn1p_expr_t *a,
                     const asn1p_expr_t *b) {
    const asn1p_constraint_t *ca, *cb;
    struct type_same ts = { asn, NULL, 0, 0, 0 };
    int same;

    if(!a || !b || !a->Identifier || !b->Identifier)
        return 0;
    /* What has another name stays apart. With one C name the two cannot be
     * apart: they are one type if their structure is the same. */
    if(strcmp(a->Identifier, b->Identifier) != 0 && !type_same_c_name(a, b))
        return 0;
    /* The identifier alone names the template, not its instance. */
    if(a->rhs_pspecs || b->rhs_pspecs) {
        if(!a->rhs_pspecs || !b->rhs_pspecs
           || asn1p_expr_compare(a->rhs_pspecs, b->rhs_pspecs))
            return 0;
    }
    ca = a->combined_constraints ? a->combined_constraints : a->constraints;
    cb = b->combined_constraints ? b->combined_constraints : b->constraints;
    if(!ca != !cb) return 0;
    if(ca && asn1p_constraint_compare(ca, cb)) return 0;

    same = type_same_expr(&ts, a, b);
    free(ts.seen);
    return same;
}

/*
 * The tags of the type `e`, through its references, outermost first: class
 * and number of each, and whether it is EXPLICIT. -1 if there are too many.
 */
static int
type_tag_chain(struct type_same *ts, const asn1p_expr_t *e,
               struct type_tag *out, int max, const asn1p_expr_t **terminal) {
    int count = 0;

    for(int depth = 0; e && depth < TYPE_SAME_CHAIN; depth++) {
        if(e->tag.tag_class != TC_NOCLASS) {
            for(int n = 0; n <= e->tag.inner_count; n++) {
                struct asn1p_type_tag_s t =
                    n ? asn1p_tag_nth(&e->tag, n) : e->tag;
                if(count >= max) return -1;
                out[count].tag_class = t.tag_class;
                out[count].tag_value = t.tag_value;
                out[count].is_explicit =
                    t.tag_mode == TM_EXPLICIT
                    || (t.tag_mode == TM_DEFAULT
                        && !(asn1p_expr_module_flags(e, e->module)
                             & (MSF_IMPLICIT_TAGS | MSF_AUTOMATIC_TAGS)));
                count++;
            }
        }
        *terminal = e;
        if(e->expr_type != A1TC_REFERENCE) break;
        e = type_same_referred(ts, e);
        if(!e) return -1;
    }
    return count;
}

int
asn1c_open_type_is(arg_t *arg, const asn1p_expr_t *a, const asn1p_expr_t *t) {
    struct type_same ts = { arg->asn, NULL, 0, 0, 0 };
    struct type_tag ta[16], tb[16];
    const asn1p_expr_t *end_a = NULL, *end_b = NULL;
    int na = type_tag_chain(&ts, a, ta, 16, &end_a);
    int nb = type_tag_chain(&ts, t, tb, 16, &end_b);
    int same = na >= 0 && na == nb && end_a->expr_type == end_b->expr_type;

    for(int n = 0; same && n < na; n++)
        same = ta[n].tag_class == tb[n].tag_class
               && ta[n].tag_value == tb[n].tag_value
               && ta[n].is_explicit == tb[n].is_explicit;
    if(same && end_a != end_b
       && ((end_a->expr_type & ASN_CONSTR_MASK)
           || end_a->expr_type == ASN_BASIC_ENUMERATED)) {
        ts.in_value = 1;
        same = type_same_members(&ts, end_a, end_b);
    }
    free(ts.seen);
    return same;
}

asn1p_expr_type_e
asn1c_open_type_builtin(arg_t *arg, const asn1p_expr_t *t) {
    struct type_same ts = { arg->asn, NULL, 0, 0, 0 };
    struct type_tag tags[16];
    const asn1p_expr_t *end = NULL;
    int count = type_tag_chain(&ts, t, tags, 16, &end);
    asn1p_expr_type_e etype = end ? end->expr_type : 0;

    free(ts.seen);
    if(count != 0 || etype == ASN_BASIC_ENUMERATED
       || !((etype & ASN_BASIC_MASK) || (etype & ASN_STRING_MASK))
       || etype == ASN_BASIC_EXTERNAL || etype == ASN_BASIC_EMBEDDED_PDV
       || etype == ASN_BASIC_CHARACTER_STRING || etype == ASN_TYPE_ANY)
        return 0;
    return etype;
}

/*
 * Given the table constraint or component relation constraint
 * ({ObjectSetName}{...}) returns "ObjectSetName" as a reference.
 */
const asn1p_ref_t *
asn1c_get_information_object_set_reference_from_constraint(arg_t *arg,
    const asn1p_constraint_t *ct) {

    if(!ct) return NULL;
    assert(ct->type == ACT_CA_CRC);
    assert(ct->el_count >= 1);

    DEBUG("Component Relation Constraint: %s", asn1p_constraint_string(ct));

    assert(ct->elements[0]->type == ACT_EL_VALUE);

    asn1p_value_t *val = ct->elements[0]->value;
    if(val->type == ATV_VALUESET && val->value.constraint->type == ACT_EL_TYPE) {
        asn1p_value_t *csub = val->value.constraint->containedSubtype;
        if(!csub) {
            /* Ignore */
        } else if(csub->type == ATV_REFERENCED) {
            return csub->value.reference;
        } else if(csub->type == ATV_TYPE) {
            if(csub->value.v_type->expr_type == A1TC_REFERENCE) {
                assert(csub->value.v_type->reference);
                return csub->value.v_type->reference;
            }
        }
    }
    if(val->type != ATV_REFERENCED) {
        FATAL("Set reference: %s", asn1f_printable_value(val));
        assert(val->type == ATV_REFERENCED);
    }

    return val->value.reference;
}

static asn1c_ioc_table_and_objset_t
asn1c_get_ioc_table_from_objset(arg_t *arg, const asn1p_ref_t *objset_ref, asn1p_expr_t *objset) {
    asn1c_ioc_table_and_objset_t ioc_tao = { 0, 0, 1 };

    (void)objset_ref;

    if(objset->ioc_table) {
        ioc_tao.ioct = objset->ioc_table;
        ioc_tao.objset = objset;
        ioc_tao.fatal_error = 0;
    } else {
        FATAL("Information Object Set %s contains no objects at line %d",
              objset->Identifier, objset->_lineno);
    }

    return ioc_tao;
}

/* "CL.&o.&x", a column behind a link field (X.681 13.2 b) */
static int
is_path_ref(const asn1p_expr_t *e) {
    return e->expr_type == A1TC_REFERENCE && e->reference
           && e->reference->comp_count == 2
           && e->reference->components[1].name[0] == '&'
           && strchr(e->reference->components[1].name, '.');
}

#define PATH_NAMES 32

struct path_use {
    const char *name[PATH_NAMES];
    size_t count;
    const asn1p_ref_t *ref;
};

/* Collect the names of `e` and of the types in it whose table is `set` */
/* Whether the component relation constraint `ct` of `e` is of the set */
static int
constraint_uses_set(arg_t *arg, asn1p_expr_t *e, const asn1p_constraint_t *ct,
                    const asn1p_expr_t *set) {
    const asn1p_ref_t *ref =
        ct ? asn1c_get_information_object_set_reference_from_constraint(arg, ct)
           : NULL;
    return ref
           && WITH_MODULE_NAMESPACE(
                  e->module, expr_ns,
                  asn1f_lookup_symbol_ex(arg->asn, expr_ns, e, ref)) == set;
}

static void
path_use_of(arg_t *arg, asn1p_expr_t *e, const asn1p_expr_t *set,
            struct path_use *use) {
    asn1p_expr_t *m;
    const asn1c_tables_t *further;
    size_t i, k;
    int uses;

    TQ_FOR(m, &(e->members), next)
        path_use_of(arg, m, set, use);
    if(!is_path_ref(e)) return;
    uses = constraint_uses_set(
        arg, e, asn1p_get_component_relation_constraint(e->constraints), set);
    /* a further table constraint of the component (X.682 10.21) */
    further = asn1c_further_tables(e);
    for(k = 0; !uses && further && k < further->count; k++)
        uses = further->item[k].set == set
               || constraint_uses_set(arg, e, further->item[k].relation, set);
    if(!uses) return;
    for(i = 0; i < use->count; i++)
        if(!strcmp(use->name[i], e->reference->components[1].name)) return;
    if(use->count == PATH_NAMES) return;
    use->name[use->count++] = e->reference->components[1].name;
    use->ref = e->reference;
}

/*
 * The object set which stands for `set` in the type `type`: one with a
 * column for each "&o.&x" which the type or a type written in it names
 * (X.681 13.4), or `set` itself when there is none. NULL after an error
 * message.
 */
asn1p_expr_t *
asn1c_path_set(arg_t *arg, asn1p_expr_t *type, asn1p_expr_t *set) {
    struct path_use use;
    asn1p_expr_t *made;

    if(!set || !set->ioc_table) return set;
    while(type->parent_expr) type = type->parent_expr;
    for(made = type->path_set; made; made = made->path_set)
        if(made->path_of == set) return made;

    use.count = 0;
    path_use_of(arg, type, set, &use);
    if(!use.count) return set;

    made = asn1f_path_set_ex(arg->asn, set, use.ref, use.name, use.count);
    if(made) {
        made->path_set = type->path_set;
        type->path_set = made;
    }
    return made;
}

/*
 * strict: the open types of the type must all use one object set (the
 * Go backend, which has one table per type); otherwise (the C backend) each
 * open type has the table of its own constraint (asn1c_get_ioc_table_open())
 * and the table returned is that of the first open type.
 */
static asn1c_ioc_table_and_objset_t
get_ioc_table(arg_t *arg, int strict) {
    asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *memb;
    asn1p_expr_t *objset = 0;
    const asn1p_ref_t *objset_ref = NULL;
    int objset_open = 0;
    asn1c_ioc_table_and_objset_t safe_ioc_tao = {0, 0, 0};
    asn1c_ioc_table_and_objset_t failed_ioc_tao = { 0, 0, 1 };

    TQ_FOR(memb, &(expr->members), next) {
        /* The element of an inline SET OF / SEQUENCE OF member carries the
         * constraint of an open type that this SEQUENCE's component selects
         * (X.682 10.10 a): SET OF and SEQUENCE OF are no level of its own) */
        const asn1p_expr_t *cmemb = memb;
        const asn1p_constraint_t *cr_ct;
        if((memb->expr_type == ASN_CONSTR_SET_OF
            || memb->expr_type == ASN_CONSTR_SEQUENCE_OF)
           && TQ_FIRST(&memb->members)
           && TQ_FIRST(&memb->members)->meta_type == AMT_TYPEREF
           && TQ_FIRST(&memb->members)->expr_type == A1TC_REFERENCE
           && TQ_FIRST(&memb->members)->reference
           && TQ_FIRST(&memb->members)->reference->comp_count == 2
           && TQ_FIRST(&memb->members)->reference->components[1].lex_type
                  == RLT_AmpUppercase)
            cmemb = TQ_FIRST(&memb->members);
        cr_ct = asn1p_get_component_relation_constraint(cmemb->constraints);
        const asn1p_ref_t *tmpref =
            asn1c_get_information_object_set_reference_from_constraint(arg,
                                                                       cr_ct);
        if(tmpref) {
            /*
             * The table of the SEQUENCE or SET is the one that its open
             * types use. An id with a simple table constraint ({S}) is
             * checked against its own set (X.682 10.6 b; every component
             * has one), so two ids of different sets need no common table;
             * only the open types, which are selected through the table,
             * must agree.
             */
            const asn1p_constraint_t *rel =
                asn1p_get_component_relation_constraint(
                    cmemb->combined_constraints);
            int is_open = rel && rel->el_count > 1;
            if(objset_ref && asn1p_ref_compare(objset_ref, tmpref) != 0) {
                if(is_open && objset_open) {
                    if(!strict) continue;
                    /* No message: the Go backend calls this with an arg_t
                     * that has no log callbacks and refuses a second open
                     * type member itself. */
                    return failed_ioc_tao;
                }
                if(!is_open) continue;
            }
            if(is_open || !objset_open) objset_ref = tmpref;
            if(is_open) objset_open = 1;
        }

    }

    if(!objset_ref) {
        return safe_ioc_tao;
    }

    objset = WITH_MODULE_NAMESPACE(
        arg->expr->module, expr_ns,
        asn1f_lookup_symbol_ex(arg->asn, expr_ns, arg->expr, objset_ref));
    if(!objset) {
        FATAL("Cannot found %s", asn1p_ref_string(objset_ref));
        return failed_ioc_tao;
    }
    objset = asn1c_path_set(arg, expr, objset);
    if(!objset) return failed_ioc_tao;

    return asn1c_get_ioc_table_from_objset(arg, objset_ref, objset);
}

asn1c_ioc_table_and_objset_t
asn1c_get_ioc_table(arg_t *arg) {
    return get_ioc_table(arg, 1);
}

/* The table of the type in the C backend: the first open type's set */
asn1c_ioc_table_and_objset_t
asn1c_get_ioc_table_c(arg_t *arg) {
    return get_ioc_table(arg, 0);
}

/* The same as asn1c_get_ioc_table_open() for the walk of the types that can
 * reach a type (asn1c_C.c): a missing set or an odd constraint is no error
 * here (the type is not being generated). */
asn1c_ioc_table_and_objset_t
asn1c_get_ioc_table_open_quiet(arg_t *arg, asn1p_expr_t *memb) {
    asn1c_ioc_table_and_objset_t res = {0, 0, 0};
    const asn1p_constraint_t *rel, *cr_ct;
    const asn1p_ref_t *ref;
    asn1p_expr_t *objset;

    rel = asn1p_get_component_relation_constraint(memb->combined_constraints);
    if(!rel || rel->el_count <= 1) return res;
    cr_ct = asn1p_get_component_relation_constraint(memb->constraints);
    if(!cr_ct || cr_ct->el_count < 1 || !cr_ct->elements[0]
       || cr_ct->elements[0]->type != ACT_EL_VALUE
       || !cr_ct->elements[0]->value)
        return res;
    ref = asn1c_get_information_object_set_reference_from_constraint(arg, cr_ct);
    if(!ref) return res;
    objset = WITH_MODULE_NAMESPACE(
        arg->expr->module, expr_ns,
        asn1f_lookup_symbol_ex(arg->asn, expr_ns, arg->expr, ref));
    objset = asn1c_path_set(arg, arg->expr, objset);
    if(!objset || !objset->ioc_table) return res;
    res.ioct = objset->ioc_table;
    res.objset = objset;
    return res;
}

/*
 * The table of the object set of the component relation constraint of the
 * open type `memb` ({S}{@id}, X.682 10.7, 10.12) of arg->expr, whatever the
 * other open types of the type say: a SEQUENCE or SET may have open types
 * selected through different object sets (each with ids of its own set,
 * X.682 10.15). `memb` is the member, or the element of an inline SET OF or
 * SEQUENCE OF. Nothing is reported (no ioct, no error) for a member without
 * such a constraint.
 */
asn1c_ioc_table_and_objset_t
asn1c_get_ioc_table_open(arg_t *arg, asn1p_expr_t *memb) {
    asn1c_ioc_table_and_objset_t none = {0, 0, 0};
    asn1c_ioc_table_and_objset_t failed = {0, 0, 1};
    const asn1p_constraint_t *rel, *cr_ct;
    const asn1p_ref_t *ref;
    asn1p_expr_t *objset;

    rel = asn1p_get_component_relation_constraint(memb->combined_constraints);
    if(!rel || rel->el_count <= 1) return none;
    cr_ct = asn1p_get_component_relation_constraint(memb->constraints);
    ref = asn1c_get_information_object_set_reference_from_constraint(arg, cr_ct);
    if(!ref) return none;
    objset = WITH_MODULE_NAMESPACE(
        arg->expr->module, expr_ns,
        asn1f_lookup_symbol_ex(arg->asn, expr_ns, arg->expr, ref));
    if(!objset) {
        FATAL("Cannot found %s", asn1p_ref_string(ref));
        return failed;
    }
    objset = asn1c_path_set(arg, arg->expr, objset);
    if(!objset) return failed;
    return asn1c_get_ioc_table_from_objset(arg, ref, objset);
}

/*
 * The type whose C representation the value of a cell must have: the type
 * of the class field. A value written inline in the object has a plain
 * INTEGER type without the constraint of the field, so the size of its C
 * type must come from the field (the id member of a SEQUENCE is declared
 * from the field type, and the open type lookup compares the two).
 */
static asn1p_expr_t *
ioc_cell_repr_type(const struct asn1p_ioc_cell_s *cell) {
    asn1p_expr_t *ft = TQ_FIRST(&(cell->field->members));
    return ft ? ft : cell->value;
}

/* Does a type of the specification refer to the class field "name"? */
static int
ioc_field_referred(const asn1p_expr_t *e, const char *name) {
    const asn1p_expr_t *m;
    if(e->reference && e->reference->comp_count > 1
       && !strcmp(e->reference->components[e->reference->comp_count - 1].name,
                  name))
        return 1;
    TQ_FOR(m, &(e->members), next) {
        if(ioc_field_referred(m, name)) return 1;
    }
    return 0;
}

/*
 * The INTEGER value of a cell may not fit the asn_int_t or asn_uint_t that
 * the type of the class field says it is held in (the table would get another
 * number). Returns 0 if it fits; 1 if it does not and no type refers to the
 * field, so the cell can be an INTEGER_t of its own (nothing compares it);
 * -1 if it does not and it cannot be written: refused.
 */
static int
ioc_integer_overflow(arg_t *arg, const struct asn1p_ioc_cell_s *cell) {
    asn1p_expr_t *cv_type, *value = cell->value;
    enum asn1c_fitslong_e fit;
    asn1c_integer_t v, lo, hi;
    asn1p_module_t *mod;

    if(!value || value->meta_type != AMT_VALUE || !value->value) return 0;
    cv_type = asn1f_find_terminal_type_ex(arg->asn, arg->ns, value);
    if(!cv_type || cv_type->expr_type != ASN_BASIC_INTEGER) return 0;
    while(value->value->type == ATV_REFERENCED) {
        value = WITH_MODULE_NAMESPACE(
            value->module, expr_ns,
            asn1f_lookup_symbol_ex(arg->asn, expr_ns, value,
                                   value->value->value.reference));
        if(!value || !value->value) return 0; /* reported by the caller */
    }
    if(value->value->type != ATV_INTEGER) return 0;
    fit = asn1c_type_fits_long(arg, ioc_cell_repr_type(cell));
    if(fit == FL_NOTFIT) return 0;
    v = value->value->value.v_integer;
    lo = fit == FL_FITS_UNSIGN ? 0 : (asn1c_integer_t)INT64_MIN;
    hi = fit == FL_FITS_UNSIGN ? (asn1c_integer_t)UINT64_MAX
                               : (asn1c_integer_t)INT64_MAX;
    if(v >= lo && v <= hi) return 0;

    TQ_FOR(mod, &(arg->asn->modules), mod_next) {
        const asn1p_expr_t *e;
        TQ_FOR(e, &(mod->members), next) {
            if(ioc_field_referred(e, cell->field->Identifier)) {
                char num[48];
                snprintf(num, sizeof(num), "%s", asn1p_itoa(v));
                if(num[0] && num[strlen(num) - 1] == 'U')
                    num[strlen(num) - 1] = '\0';
                FATAL("%s: the value %s of the class field %s at line %d "
                      "does not fit the %s that holds it in C%s",
                      cell->value->module->ModuleName, num,
                      cell->field->Identifier, cell->value->_lineno,
                      fit == FL_FITS_UNSIGN ? "asn_uint_t" : "asn_int_t",
                      (arg->flags & A1C_USE_WIDE_TYPES)
                          ? "" : "; use -fwide-types");
                return -1;
            }
        }
    }
    return 1;
}

/*
 * The terminal type of the value field of the cell when it is a SEQUENCE,
 * SET, CHOICE, SEQUENCE OF or SET OF (X.681 9.5, 9.6: a fixed-type value
 * field has any Type), else NULL. The values of such a field are written as
 * XER text in the table (cell kind aioc__xer_value) and compared as decoded
 * values by compare_struct() (X.682 10.19 a).
 */
static asn1p_expr_t *
ioc_cell_composite(arg_t *arg, const struct asn1p_ioc_cell_s *cell) {
    asn1p_expr_t *ft = TQ_FIRST(&(cell->field->members));
    asn1p_expr_t *t;
    if(!ft || cell->field->expr_type != A1TC_CLASSFIELD_FTVFS) return NULL;
    t = asn1f_find_terminal_type_ex(arg->asn, arg->ns, ft);
    if(!t) return NULL;
    switch(t->expr_type) {
    case ASN_CONSTR_SEQUENCE:
    case ASN_CONSTR_SET:
    case ASN_CONSTR_CHOICE:
    case ASN_CONSTR_SEQUENCE_OF:
    case ASN_CONSTR_SET_OF:
        return t;
    default:
        return NULL;
    }
}

/*
 * How the C structure holds the values of a REAL value field, as
 * asn1c_type_name() says for the member: a double (every REAL unless
 * -fwide-types, and a REAL that X.696 12.3 narrows), a float (X.696 12.2) or
 * REAL_t (the content octets, -fwide-types without a narrowing constraint).
 */
enum ioc_real_kind { IOC_REAL_STRUCT, IOC_REAL_DOUBLE, IOC_REAL_FLOAT };

static enum ioc_real_kind
ioc_real_kind(arg_t *arg, const struct asn1p_ioc_cell_s *cell) {
    asn1p_expr_t *ft = ioc_cell_repr_type(cell);
    enum asn1c_fitsfloat_e fits = asn1c_REAL_storage(arg, ft);
    if(fits == RL_FITS_FLOAT32) return IOC_REAL_FLOAT;
    if(!(arg->flags & A1C_USE_WIDE_TYPES) || fits != RL_NOTFIT)
        return IOC_REAL_DOUBLE;
    return IOC_REAL_STRUCT;
}

/*
 * The types of a value field whose values emit_ioc_value() can write as a
 * static C value that the type's compare_struct() compares with a decoded one
 * (the table constraint check and the open type selector use it): INTEGER,
 * ENUMERATED, BOOLEAN, OBJECT IDENTIFIER, RELATIVE-OID, BIT STRING, OCTET
 * STRING, the restricted character string types, NULL (X.680 24), REAL (the
 * content octets of X.690 8.5, so only a REAL that is held as REAL_t),
 * UTCTime and GeneralizedTime (X.680 46, 47: their text, compared as time).
 * A value of SEQUENCE, SET, CHOICE, SEQUENCE OF or SET OF, or ANY (which is no
 * type of X.680) has no such form here.
 */
static int
ioc_value_type_supported(asn1p_expr_type_e t) {
    switch(t) {
    case ASN_BASIC_INTEGER:
    case ASN_BASIC_ENUMERATED:
    case ASN_BASIC_BOOLEAN:
    case ASN_BASIC_OBJECT_IDENTIFIER:
    case ASN_BASIC_RELATIVE_OID:
    case ASN_BASIC_BIT_STRING:
    case ASN_BASIC_OCTET_STRING:
    case ASN_BASIC_NULL:
    case ASN_BASIC_REAL:
    case ASN_BASIC_UTCTime:
    case ASN_BASIC_GeneralizedTime:
    case ASN_BASIC_TIME:
    case ASN_BASIC_DATE:
    case ASN_BASIC_TIME_OF_DAY:
    case ASN_BASIC_DATE_TIME:
    case ASN_BASIC_DURATION:
        return 1;
    default:
        return (t & ASN_STRING_MASK) != 0;
    }
}

/*
 * Does emit_ioc_value() know every value of the set's table? A set with a
 * value field of another type (an OCTET STRING, a SEQUENCE) cannot be
 * emitted: a component that is only constrained by it gets no table check.
 */
static int
ioc_cell_supported(arg_t *arg, struct asn1p_ioc_cell_s *cell) {
    const asn1p_expr_t *v = cell->value;
    asn1p_expr_t *t;
    if(!v || v->meta_type != AMT_VALUE) return 1;
    if(ioc_cell_composite(arg, cell)) return 1;
    t = asn1f_find_terminal_type_ex(arg->asn, arg->ns,
                                    (asn1p_expr_t *)(uintptr_t)v);
    return t && ioc_value_type_supported(t->expr_type);
}

int
asn1c_ioc_column_supported(arg_t *arg, const asn1p_ioc_table_t *ioct,
                           size_t column) {
    for(size_t rn = 0; rn < ioct->rows; rn++) {
        if(column < ioct->row[rn]->columns
           && !ioc_cell_supported(arg, &ioct->row[rn]->column[column]))
            return 0;
    }
    return 1;
}

int
asn1c_ioc_table_values_supported(arg_t *arg, const asn1p_ioc_table_t *ioct) {
    for(size_t rn = 0; rn < ioct->rows; rn++) {
        for(size_t cn = 0; cn < ioct->row[rn]->columns; cn++) {
            if(!ioc_cell_supported(arg, &ioct->row[rn]->column[cn])) return 0;
        }
    }
    return 1;
}

int asn1c_ioc_further_only;
int asn1c_row_tests_emitted;

/*
 * The cell as the table holds it. For a further table constraint a value
 * without C constants is left out: its column is not one which the check reads.
 */
static struct asn1p_ioc_cell_s *
ioc_cell_held(arg_t *arg, struct asn1p_ioc_cell_s *cell,
              struct asn1p_ioc_cell_s *out) {
    if(!asn1c_ioc_further_only || ioc_cell_supported(arg, cell)) return cell;
    *out = *cell;
    out->value = NULL;
    return out;
}

/*
 * The object set of the simple table constraint ({S}) of one component
 * `memb` of arg->expr, whatever the other components say (an alternative of
 * a CHOICE has no sibling that names the set, X.682 10.3-10.6). Nothing is
 * reported for a component without such a constraint or a set that cannot
 * be found here: the component is then only range-checked.
 */
asn1c_ioc_table_and_objset_t
asn1c_get_ioc_table_for_member(arg_t *arg, asn1p_expr_t *memb) {
    asn1c_ioc_table_and_objset_t safe_ioc_tao = {0, 0, 0};
    const asn1p_constraint_t *cr_ct;
    const asn1p_ref_t *ref;
    asn1p_expr_t *objset;

    cr_ct = asn1p_get_component_relation_constraint(memb->constraints);
    ref = asn1c_get_information_object_set_reference_from_constraint(arg, cr_ct);
    if(!ref) return safe_ioc_tao;
    objset = WITH_MODULE_NAMESPACE(
        arg->expr->module, expr_ns,
        asn1f_lookup_symbol_ex(arg->asn, expr_ns, arg->expr, ref));
    /* a component of the class itself has the set as it is written */
    if(is_path_ref(memb)) objset = asn1c_path_set(arg, arg->expr, objset);
    if(!objset || !objset->ioc_table) return safe_ioc_tao;
    if(!asn1c_ioc_table_values_supported(arg, objset->ioc_table))
        return safe_ioc_tao;
    safe_ioc_tao.ioct = objset->ioc_table;
    safe_ioc_tao.objset = objset;
    return safe_ioc_tao;
}

/*
 * The BIT_STRING_t initializer { buf, size, bits_unused } of a BIT STRING
 * value: a bstring or hstring (X.680 22.16, 22.17; an hstring is a whole
 * number of hex digits, 22.18) or a named bit list "{ a, b }" or "{ }" (22.14:
 * no bits; 22.15: ones at the numbers of the named bits, all other bits
 * zero). When the type has a NamedBitList the trailing 0 bits are not part of
 * the value (22.7, the NOTE of 22.18; X.690 11.2.2, X.691 16.2), so they are
 * dropped; BIT_STRING_compare() also ignores them, so the table matches a
 * decoded key however its trailing 0 bits were sent.
 */
static int
emit_ioc_bit_string(arg_t *arg, asn1p_expr_t *term, asn1p_expr_t *cvalue,
                    asn1p_value_t *v) {
    int named = 0;
    uint8_t *buf = NULL;
    int nbits = 0, nbytes;
    asn1p_expr_t *m;

    TQ_FOR(m, &(term->members), next) {
        if(m->expr_type != A1TC_EXTENSIBLE) named = 1;
    }

    if(v->type == ATV_BITVECTOR) {
        nbits = v->value.binary_vector.size_in_bits;
        nbytes = (nbits + 7) / 8;
        if(nbits < 0 || (nbytes && !v->value.binary_vector.bits)) {
            FATAL("Malformed BIT STRING value %s for %s",
                  asn1f_printable_value(v), MKID(cvalue));
            return -1;
        }
        buf = calloc(1, nbytes + 1);
        if(!buf) return -1;
        if(nbytes) memcpy(buf, v->value.binary_vector.bits, nbytes);
    } else {
        int maxpos;
        char names[400];
        const char *why = "";
        if(!named) {
            FATAL("A named bit list %s is the value of %s, "
                  "but its BIT STRING type has no named bits",
                  asn1f_printable_value(v), MKID(cvalue));
            return -1;
        }
        if(!default_named_bits(term, v, NULL, &maxpos, names, sizeof(names),
                               &why)) {
            FATAL("Unsupported value %s for type %s: %s",
                  asn1f_printable_value(v), MKID(cvalue), why);
            return -1;
        }
        nbits = maxpos + 1;
        buf = calloc(1, (nbits + 7) / 8 + 1);
        if(!buf) return -1;
        (void)default_named_bits(term, v, buf, &maxpos, names, sizeof(names),
                                 &why);
    }

    /* Unused bits of the last octet are 0 */
    if(nbits % 8) buf[(nbits + 7) / 8 - 1] &= (0xff << (8 - nbits % 8)) & 0xff;
    if(named) {
        while(nbits > 0
              && !(buf[(nbits - 1) >> 3] & (0x80 >> ((nbits - 1) & 7))))
            nbits--;
    }
    nbytes = (nbits + 7) / 8;
    OUT("(uint8_t *)\"");
    for(int i = 0; i < nbytes; i++) OUT("\\x%02x", (int)buf[i]);
    OUT("\", %d, %d", nbytes, nbits % 8 ? 8 - nbits % 8 : 0);
    free(buf);
    return 0;
}

/*
 * The content octets of the REAL `d` as a table value (see below): nothing
 * for plus zero (X.690 8.5.2), one octet for minus zero and the other special
 * values (8.5.9), else a decimal encoding with NR3 (8.5.8). Uses the IEEE 754
 * binary64 bits of `d`, as the REAL default values do. REAL_compare() reads
 * the octets back to a double; the generated comparison also requires the
 * same kind of value (asn1c_ioc_strict_compare_fn()).
 */
static size_t
real_content_octets(double d, uint8_t *out) {
    uint64_t bits, frac;
    unsigned sign;
    int expo, prec;
    char t[40], m[40];
    size_t n = 0, k;
    int e10;

    memcpy(&bits, &d, sizeof(bits));
    sign = (unsigned)(bits >> 63);
    expo = (int)((bits >> 52) & 0x7ff);
    frac = bits & (((uint64_t)1 << 52) - 1);
    if(expo == 0x7ff) {
        out[0] = frac ? 0x42 : (sign ? 0x41 : 0x40);
        return 1;
    }
    if(expo == 0 && frac == 0) {
        if(!sign) return 0;
        out[0] = 0x43;
        return 1;
    }
    /* the shortest decimal that reads back as d (ISO 6093 NR3, X.690 8.5.8) */
    for(prec = 0; prec < 17; prec++) {
        snprintf(t, sizeof(t), "%.*e", prec, d);
        if(strtod(t, NULL) == d) break;
    }
    /* t is [-]d[.ddd]e[+-]xx */
    k = strcspn(t, "e");
    memcpy(m, t, k);
    m[k] = '\0';
    /* NR3 has a decimal mark (ISO 6093) */
    if(!memchr(m, '.', k)) {
        memcpy(m + k, ".0", 3);
        k += 2;
    }
    e10 = atoi(t + strcspn(t, "e") + 1);
    out[n++] = 0x03;
    n += (size_t)snprintf((char *)out + n, 24, "%s", m);
    n += (size_t)snprintf((char *)out + n, 12, "E%+d", e10);
    return n;
}

/*
 * The content octets of the base 10 value that a realnumber text writes (X.690
 * 8.5.8, 11.3.2: the one NR3 form asn_REAL_set_decimal() writes), from the
 * digits as written, not from the double they read back as (X.680 21.3, 21.8).
 * `out` must have room for strlen(text) + 40 octets. Returns the count, 0 if
 * the text is not a finite non-zero realnumber.
 */
static size_t
real_content_octets_text(const char *t, uint8_t *out) {
    char *digits = NULL, *ex = NULL, *e;
    size_t nd = 0, n = 0;
    int neg = 0;

    if(!asn1p_value_real_split(t, strlen(t), &neg, &digits, &nd, &ex))
        return 0;
    if(!nd) { free(digits); free(ex); return 0; }
    /* the exponent of the last digit, of any number of digits */
    e = asn1p_value_decimal_add(ex, -(long long)(nd - 1));
    free(ex);
    if(!e) { free(digits); return 0; }
    out[n++] = 0x03;
    if(neg) out[n++] = '-';
    memcpy(out + n, digits, nd);
    n += nd;
    out[n++] = '.';
    out[n++] = 'E';
    if(!strcmp(e, "0")) n += (size_t)sprintf((char *)out + n, "+0");
    else n += (size_t)sprintf((char *)out + n, "%s", e);
    free(digits);
    free(e);
    return n;
}

/*
 * The content octets of the base 2 value M x 2^E (X.690 8.5.7, a binary
 * encoding, which is another abstract value than the base 10 number, X.680
 * 21.3 NOTE): the sign, an odd mantissa (11.3.1) and a two's complement
 * exponent, each in the fewest octets.
 */
size_t
real_content_octets_base2(const char *mtxt, long long e, uint8_t **outp) {
    /* the mantissa has any number of digits: to octets by repeated x 10 */
    int neg = (*mtxt == '-');
    const char *d = mtxt + neg;
    size_t nd = strlen(d), cap = nd / 2 + 8, nm = 0, n = 0, i, k, ne;
    uint8_t *mant = calloc(cap, 1), *out;
    int en;

    *outp = NULL;
    if(!mant) return 0;
    /* little-endian octets of the integer */
    for(k = 0; k < nd; k++) {
        unsigned carry = (unsigned)(d[k] - '0');
        for(i = 0; i < nm; i++) {
            unsigned t = mant[i] * 10u + carry;
            mant[i] = (uint8_t)(t & 0xff);
            carry = t >> 8;
        }
        while(carry) {
            mant[nm++] = (uint8_t)(carry & 0xff);
            carry >>= 8;
        }
    }
    /* an odd mantissa (X.690 11.3.1): drop the zero bits at the low end */
    for(i = 0; i < nm && mant[i] == 0; i++) e += 8;
    if(i) {
        memmove(mant, mant + i, nm - i);
        nm -= i;
    }
    while(nm && !(mant[0] & 1)) {
        for(i = 0; i < nm; i++)
            mant[i] = (uint8_t)((mant[i] >> 1)
                                | (i + 1 < nm ? (mant[i + 1] & 1) << 7 : 0));
        while(nm && mant[nm - 1] == 0) nm--;
        e++;
    }
    /*
     * the exponent in the fewest octets of two's complement, 1 to 8 (|E| is
     * at most 2^61 plus the dropped bits); X.690 8.5.7.4: bits 2 and 1 of the
     * first octet give 1 to 3 octets, 11 says that the next octet is their
     * number
     */
    en = 1;
    while(en < 8) {
        long long lim = (long long)1 << (8 * en - 1);
        if(e >= -lim && e < lim) break;
        en++;
    }
    out = malloc(1 + 1 + (size_t)en + nm + 8);
    if(!out) {
        free(mant);
        return 0;
    }
    out[n++] = (uint8_t)(0x80 | (neg ? 0x40 : 0) | (en <= 3 ? en - 1 : 3));
    if(en > 3) out[n++] = (uint8_t)en;
    ne = (size_t)en;
    for(i = ne; i-- > 0;)
        out[n++] = (uint8_t)(((unsigned long long)e >> (8 * i)) & 0xff);
    for(i = nm; i-- > 0;) out[n++] = mant[i];
    free(mant);
    *outp = out;
    return n;
}

/*
 * The content octets of a REAL value of a table object: written as a
 * realnumber it is the base 10 abstract value of that number (X.680 21.8),
 * so a decimal encoding (X.690 8.5.8). Plus zero (empty) and minus zero
 * (8.5.9) are the two zeros, X.680 21.3 NOTE: a binary (base 2) encoding of
 * the same number is another abstract value.
 */

/*
 * The XER document of the value of a composite value field in the cell, as
 * the table holds it (the generated code decodes it with the xer_decoder of
 * the type and compares the result with compare_struct()). NULL, with the
 * reason reported, when the generator cannot write it.
 */
static char *
ioc_composite_text(arg_t *arg, const struct asn1p_ioc_cell_s *cell,
                   int canonical) {
    asn1p_expr_t *ft = TQ_FIRST(&(cell->field->members));
    const char *why = "";
    char *t;
    if(!cell->value->value) {
        FATAL("The object has no value for the field %s",
              cell->field->Identifier);
        return NULL;
    }
    t = asn1c_value_xer_text(arg, cell->value, ft, cell->value->value,
                             canonical, &why);
    if(!t)
        FATAL("The value %s of the field %s of the class cannot be "
              "converted: %s", asn1f_printable_value(cell->value->value),
              cell->field->Identifier, why);
    return t;
}

/*
 * Is the INTEGER, ENUMERATED or REAL value of a cell a struct in C
 * (INTEGER_t, REAL_t) rather than a native number, as the class field says?
 * -1: a value of another type.
 */
static int
ioc_field_is_struct(arg_t *arg, const struct asn1p_ioc_cell_s *cell) {
    asn1p_expr_t *t;
    if(!cell->value || cell->value->meta_type != AMT_VALUE) return -1;
    t = asn1f_find_terminal_type_ex(arg->asn, arg->ns, cell->value);
    if(!t) return -1;
    switch(t->expr_type) {
    case ASN_BASIC_INTEGER:
    case ASN_BASIC_ENUMERATED:
        return asn1c_type_fits_long(arg, ioc_cell_repr_type(cell)) == FL_NOTFIT
               || ioc_integer_overflow(arg, cell) == 1;
    case ASN_BASIC_REAL:
        return ioc_real_kind(arg, cell) == IOC_REAL_STRUCT;
    default:
        return -1;
    }
}

/*
 * The generated code passes a component and the value of a cell to one
 * compare_struct(), so both are held alike: as the class field says, or, for
 * a component of a defined type (Top ::= CL.&id (0..5)), which has a C type
 * of its own, as that component is. The ways to hold a value:
 */
enum ioc_repr {
    IOC_AS_STRUCT,      /* INTEGER_t, ENUMERATED_t, REAL_t */
    IOC_AS_SIGNED,      /* asn_int_t; double */
    IOC_AS_UNSIGNED,    /* asn_uint_t */
    IOC_AS_FLOAT,       /* float */
    IOC_REPRS
};

/* The number of a REAL or INTEGER cell value. Returns 0 if there is none. */
static int
ioc_cell_number(arg_t *arg, const struct asn1p_ioc_cell_s *cell,
                asn1c_integer_t *n, double *d) {
    asn1p_expr_t *v = cell->value;
    const char *why = "";
    while(v && v->value && v->value->type == ATV_REFERENCED)
        v = WITH_MODULE_NAMESPACE(
            v->module, expr_ns,
            asn1f_lookup_symbol_ex(arg->asn, expr_ns, v,
                                   v->value->value.reference));
    if(!v || !v->value) return 0;
    if(d) return default_real_value(v->value, d, &why);
    if(v->value->type != ATV_INTEGER) return 0;
    *n = v->value->value.v_integer;
    return 1;
}

/*
 * Whether no component held as (repr) can have the value of the cell. Such a
 * row is never selected by it; a conversion would make it another number.
 */
static int
ioc_cell_unmatched(arg_t *arg, const struct asn1p_ioc_cell_s *cell, int repr) {
    asn1c_integer_t n;
    double d;
    switch(repr) {
    case IOC_AS_SIGNED:
    case IOC_AS_UNSIGNED:
        if(asn1f_find_terminal_type_ex(arg->asn, arg->ns, cell->value)
               ->expr_type == ASN_BASIC_REAL
           || !ioc_cell_number(arg, cell, &n, NULL))
            return 0;
        if(repr == IOC_AS_SIGNED)
            return n < (asn1c_integer_t)INT64_MIN
                   || n > (asn1c_integer_t)INT64_MAX;
        return n < 0 || n > (asn1c_integer_t)UINT64_MAX;
    case IOC_AS_FLOAT:
        return ioc_cell_number(arg, cell, NULL, &d) && d == d
               && (double)(float)d != d;
    default:
        return 0;
    }
}

/* How the class field says the value is held, -1 for other than numbers */
static int
ioc_field_repr(arg_t *arg, const struct asn1p_ioc_cell_s *cell) {
    int is_struct = ioc_field_is_struct(arg, cell);
    if(is_struct < 0) return -1;
    if(is_struct) return IOC_AS_STRUCT;
    if(asn1f_find_terminal_type_ex(arg->asn, arg->ns, cell->value)->expr_type
           == ASN_BASIC_REAL)
        return ioc_real_kind(arg, cell) == IOC_REAL_FLOAT ? IOC_AS_FLOAT
                                                          : IOC_AS_SIGNED;
    if(asn1c_type_fits_long(arg, ioc_cell_repr_type(cell)) == FL_FITS_UNSIGN)
        return IOC_AS_UNSIGNED;
    return IOC_AS_SIGNED;
}

/* How the component e holds the values of the column of the cell, -1 if it
 * is not constrained by a table with the cell */
static int
ioc_member_repr(arg_t *arg, asn1p_expr_t *e,
                const struct asn1p_ioc_cell_s *cell, int field_repr) {
    const char *field = cell->field->Identifier;
    const asn1p_constraint_t *cr =
        asn1p_get_component_relation_constraint(e->constraints);
    if(!cr)
        cr = asn1p_get_component_relation_constraint(e->combined_constraints);
    if(!cr || !e->reference) return -1;

    /* Is the type of e the field of the cell, and through which types? */
    asn1p_expr_t *t = e;
    int through = 0;
    for(; through < 100; through++) {
        const asn1p_ref_t *r = t->reference;
        if(!r) return -1;
        if(r->comp_count > 1
           && !strcmp(r->components[r->comp_count - 1].name, field))
            break;
        t = WITH_MODULE_NAMESPACE(
            t->module, expr_ns,
            asn1f_lookup_symbol_ex(arg->asn, expr_ns, t, r));
        if(!t) return -1;
    }

    const asn1p_ref_t *ref =
        asn1c_get_information_object_set_reference_from_constraint(arg, cr);
    static size_t hint;
    if(!ref) return -1;
    asn1p_expr_t *set = WITH_MODULE_NAMESPACE(
        e->module, expr_ns,
        asn1f_lookup_symbol_ex(arg->asn, expr_ns, e, ref));
    if(!set || !set->ioc_table) return -1;
    /*
     * The rows are written one after the other: begin where the last cell was
     * found. The column of a field is the same in every row.
     */
    for(size_t k = 0; k < set->ioc_table->rows; k++) {
        const size_t rn = (hint + k) % set->ioc_table->rows;
        for(size_t cn = 0; cn < set->ioc_table->row[rn]->columns; cn++) {
            const struct asn1p_ioc_cell_s *c =
                &set->ioc_table->row[rn]->column[cn];
            if(c->value != cell->value || c->field != cell->field) continue;
            hint = rn;
            if(!through) return field_repr;
            if(asn1f_find_terminal_type_ex(arg->asn, arg->ns, cell->value)
                   ->expr_type == ASN_BASIC_REAL) {
                enum asn1c_fitsfloat_e fits = asn1c_REAL_storage(arg, e);
                if(fits == RL_FITS_FLOAT32) return IOC_AS_FLOAT;
                if((arg->flags & A1C_USE_WIDE_TYPES) && fits == RL_NOTFIT)
                    return IOC_AS_STRUCT;
                return IOC_AS_SIGNED;
            }
            enum asn1c_fitslong_e fits = asn1c_type_fits_long(arg, e);
            if(fits == FL_NOTFIT) return IOC_AS_STRUCT;
            int repr = fits == FL_FITS_UNSIGN ? IOC_AS_UNSIGNED
                                              : IOC_AS_SIGNED;
            if(repr == field_repr || field_repr == IOC_AS_STRUCT) return repr;
            /* signed and unsigned read alike what both can hold */
            for(size_t i = 0; i < set->ioc_table->rows; i++) {
                const struct asn1p_ioc_cell_s *o;
                if(cn >= set->ioc_table->row[i]->columns) continue;
                o = &set->ioc_table->row[i]->column[cn];
                if(o->value
                   && (ioc_cell_unmatched(arg, o, IOC_AS_SIGNED)
                       || ioc_cell_unmatched(arg, o, IOC_AS_UNSIGNED)))
                    return repr;
            }
            return field_repr;
        }
    }
    return -1;
}

/* Which representations the components e, and those written in it, need:
 * a bit for each */
static unsigned
ioc_members_need(arg_t *arg, asn1p_expr_t *e,
                 const struct asn1p_ioc_cell_s *cell, int field_repr) {
    asn1p_expr_t *m;
    int repr = ioc_member_repr(arg, e, cell, field_repr);
    unsigned need = repr < 0 ? 0 : 1u << repr;
    TQ_FOR(m, &(e->members), next) {
        need |= ioc_members_need(arg, m, cell, field_repr);
    }
    return need;
}

/*
 * The representations of a cell among the components of the type of the
 * file, in the order of its tables: that of the class field first, if a
 * component needs it (or none is compared). Returns how many.
 */
static int
ioc_cell_reprs(arg_t *arg, const struct asn1p_ioc_cell_s *cell,
               int field_repr, int reprs[IOC_REPRS]) {
    asn1p_expr_t *root = arg->expr;
    while(root->parent_expr) root = root->parent_expr;
    unsigned need = ioc_members_need(arg, root, cell, field_repr);
    int n = 0;
    if(!need || (need & (1u << field_repr))) reprs[n++] = field_repr;
    for(int r = 0; r < IOC_REPRS; r++)
        if(r != field_repr && (need & (1u << r))) reprs[n++] = r;
    return n;
}

/*
 * Components of one type which need different representations have a table of
 * the set each: asn_IOS_<set>_<n>, then asn_IOS_<set>_<n>__m and __m2.
 * ioc_variant says which one is being written; a column with fewer
 * representations keeps its last one.
 */
static int ioc_variant;
static const char *const ioc_suffixes[IOC_REPRS] = {"", "__m", "__m2", "__m3"};

/* How the value of the cell is held in the table being written, or -1 */
static int
ioc_value_repr(arg_t *arg, const struct asn1p_ioc_cell_s *cell) {
    int reprs[IOC_REPRS];
    int field_repr = ioc_field_repr(arg, cell);
    if(field_repr < 0) return -1;
    int n = ioc_cell_reprs(arg, cell, field_repr, reprs);
    return reprs[ioc_variant < n ? ioc_variant : n - 1];
}

/* The suffix of the table with which the component memb is compared */
const char *
asn1c_ioc_table_suffix(arg_t *arg, asn1p_expr_t *objset, ssize_t column,
                       asn1p_expr_t *memb) {
    const asn1p_ioc_table_t *ioct = objset ? objset->ioc_table : NULL;
    if(!ioct || column < 0 || !memb) return "";
    for(size_t rn = 0; rn < ioct->rows; rn++) {
        if((size_t)column >= ioct->row[rn]->columns) break;
        const struct asn1p_ioc_cell_s *cell = &ioct->row[rn]->column[column];
        int reprs[IOC_REPRS];
        int field_repr = ioc_field_repr(arg, cell);
        if(field_repr < 0) continue;
        int repr = ioc_member_repr(arg, memb, cell, field_repr);
        if(repr < 0) return "";
        int n = ioc_cell_reprs(arg, cell, field_repr, reprs);
        for(int i = 0; i < n; i++)
            if(reprs[i] == repr) return ioc_suffixes[i];
        return "";
    }
    return "";
}

/* How many tables the set needs */
static int
ioc_table_variants(arg_t *arg, const asn1p_ioc_table_t *ioct) {
    int variants = 1;
    for(size_t rn = 0; rn < ioct->rows; rn++) {
        for(size_t cn = 0; cn < ioct->row[rn]->columns; cn++) {
            const struct asn1p_ioc_cell_s *cell = &ioct->row[rn]->column[cn];
            int reprs[IOC_REPRS];
            int field_repr = ioc_field_repr(arg, cell);
            if(field_repr < 0) continue;
            int n = ioc_cell_reprs(arg, cell, field_repr, reprs);
            if(n > variants) variants = n;
        }
    }
    return variants;
}

/* The text of the definition that starts at (c): to the chunk with its LF */
static char *
ioc_value_definition(const out_chunk_t *c) {
    char *text = NULL;
    size_t len = 0;
    for(; c; c = TQ_NEXT(c, next)) {
        size_t n = strlen(c->buf);
        char *tmp = realloc(text, len + n + 1);
        if(!tmp) break;
        text = tmp;
        memcpy(text + len, c->buf, n + 1);
        len += n;
        if(n && c->buf[n - 1] == '\n') break;
    }
    return text;
}

static int emit_ioc_value_text(arg_t *arg, struct asn1p_ioc_cell_s *cell);

/*
 * Write the static value of a cell, once for all the cells whose definition
 * is the same, and give its name. The name is asn_VAL_<n>_<value>. Values
 * written alike need not be the same object: {2 2} in a REAL and an INTEGER
 * column, '00'H as OCTET STRING and BIT STRING, "a" as IA5String and
 * BMPString. An object of another C type or other contents gets the C type
 * behind the name.
 */
static int
emit_ioc_value(arg_t *arg, struct asn1p_ioc_cell_s *cell, char *name,
               size_t size) {
    int target = arg->target->target;
    out_chunk_t **tail, *first, *c;
    char *text, *type, *p;
    char base[320], head[400];
    int ret, indented;

    arg->target->target = OT_IOC_TABLES;
    indented = arg->target->destination[OT_IOC_TABLES].indented;
    tail = arg->target->destination[OT_IOC_TABLES].chunks.tq_tail;
    ret = emit_ioc_value_text(arg, cell);
    arg->target->target = target;
    if(ret) return ret;

    /* indentation, if any, is in chunks of its own */
    for(first = *tail; first; first = TQ_NEXT(first, next))
        if(!strncmp(first->buf, "static const ", 13)) break;
    if(!first) return 0;    /* the table holds no C value for this cell */

    snprintf(base, sizeof(base), "asn_VAL_%d_%s",
             cell->value->_type_unique_index, MKID(cell->value));
    text = ioc_value_definition(first);
    type = strdup(first->buf + 13);
    assert(text && type);
    p = strchr(type, ' ');
    assert(p);
    *p = '\0';

    genhash_t **written = &arg->target->ioc_values;
    if(!*written)
        *written = genhash_new(cmpf_string, hashf_string, free, NULL);
    assert(*written);

    for(int k = 0;; k++) {
        out_chunk_t *old;
        char *other;
        int same;

        if(k == 0)
            snprintf(name, size, "%s", base);
        else if(k == 1)
            snprintf(name, size, "%s__%s", base, type);
        else
            snprintf(name, size, "%s__%s%d", base, type, k);
        old = genhash_get(*written, name);
        snprintf(head, sizeof(head), "static const %s %s = ", type, name);
        if(!old) {
            if(k) {
                /* the new definition takes this name */
                free(first->buf);
                first->buf = strdup(head);
                assert(first->buf);
                first->len = strlen(head);
            }
            genhash_add(*written, strdup(name), first);
            break;
        }
        other = ioc_value_definition(old);
        assert(other);
        same = !strncmp(other, head, strlen(head))
               && !strcmp(other + strlen(head), text + strlen(first->buf));
        free(other);
        if(same) {
            /* written already: take back the new definition, which may
             * have been asked for in the middle of a line */
            arg->target->destination[OT_IOC_TABLES].indented = indented;
            c = *tail;
            *tail = NULL;
            arg->target->destination[OT_IOC_TABLES].chunks.tq_tail = tail;
            while(c) {
                out_chunk_t *n = TQ_NEXT(c, next);
                free(c->buf);
                free(c);
                c = n;
            }
            break;
        }
    }
    free(type);
    free(text);
    return 0;
}

static int
emit_ioc_value_text(arg_t *arg, struct asn1p_ioc_cell_s *cell) {

    if(cell->value && cell->value->meta_type == AMT_VALUE
       && ioc_cell_composite(arg, cell)) {
        char *t = ioc_composite_text(arg, cell, ASN1C_XT_MARK_BASE2);
        if(!t) return -1;
        free(t);
        return 0;    /* the table holds its text, not a C value */
    }

    if(cell->value && cell->value->meta_type == AMT_VALUE) {
        const char *prim_type = NULL;
        int primitive_representation = 0;

        asn1p_expr_t *cv_type =
            asn1f_find_terminal_type_ex(arg->asn, arg->ns, cell->value);

        switch(cv_type->expr_type) {
        case ASN_BASIC_INTEGER:
        case ASN_BASIC_ENUMERATED:
            switch(asn1c_type_fits_long(arg, ioc_cell_repr_type(cell))) {
            case FL_NOTFIT:
                GEN_INCLUDE_STD("INTEGER");
                prim_type = "INTEGER_t";
                break;
            case FL_PRESUMED:
            case FL_FITS_SIGNED:
                primitive_representation = 1;
                prim_type = "asn_int_t";
                break;
            case FL_FITS_UNSIGN:
                prim_type = "asn_uint_t";
                primitive_representation = 1;
                break;
            }
            switch(ioc_integer_overflow(arg, cell)) {
            case -1:
                return -1;
            case 1:
                GEN_INCLUDE_STD("INTEGER");
                prim_type = "INTEGER_t";
                primitive_representation = 0;
                break;
            }
            break;
        case ASN_BASIC_OBJECT_IDENTIFIER:
            prim_type = "OBJECT_IDENTIFIER_t";
            break;
        case ASN_BASIC_RELATIVE_OID:
            prim_type = "RELATIVE_OID_t";
            break;
        case ASN_BASIC_BIT_STRING:
            prim_type = "BIT_STRING_t";
            break;
        case ASN_BASIC_BOOLEAN:
            prim_type = "BOOLEAN_t";
            primitive_representation = 1;
            break;
        case ASN_BASIC_OCTET_STRING:
            prim_type = "OCTET_STRING_t";
            break;
        case ASN_BASIC_NULL:
            prim_type = "NULL_t";
            primitive_representation = 1;
            break;
        case ASN_BASIC_REAL:
            switch(ioc_real_kind(arg, cell)) {
            case IOC_REAL_FLOAT:
                prim_type = "float";
                primitive_representation = 1;
                break;
            case IOC_REAL_DOUBLE:
                prim_type = "double";
                primitive_representation = 1;
                break;
            default:
                prim_type = "REAL_t";
                break;
            }
            break;
        case ASN_BASIC_UTCTime:
        case ASN_BASIC_GeneralizedTime:
        case ASN_BASIC_TIME:
        case ASN_BASIC_DATE:
        case ASN_BASIC_TIME_OF_DAY:
        case ASN_BASIC_DATE_TIME:
        case ASN_BASIC_DURATION:
            /* the text of the time, as the OCTET STRING it is held in */
            prim_type = "OCTET_STRING_t";
            break;
        case ASN_TYPE_ANY:
            FATAL("The value field %s of the class has the type ANY, which "
                  "is not a type of X.680 (the identifier field is a "
                  "fixed-type value field, X.681 9.6, and Type is a type of "
                  "X.680 clause 17 to 51)", cell->field->Identifier);
            return -1;
        default:
            if(ioc_value_type_supported(cv_type->expr_type)) {
                /* a restricted character string: OCTET_STRING_t content */
                prim_type = "OCTET_STRING_t";
                break;
            }
            {
            char *p = strdup(MKID(cell->value));
            FATAL("Unsupported type %s for value %s",
                  asn1c_type_name(arg, cell->value, TNF_UNMODIFIED), p);
            free(p);
            return -1;
        }
        }
        /* held as the components which are compared with it */
        if(cv_type->expr_type == ASN_BASIC_INTEGER
           || cv_type->expr_type == ASN_BASIC_ENUMERATED
           || cv_type->expr_type == ASN_BASIC_REAL) {
            int repr = ioc_value_repr(arg, cell);
            int real = cv_type->expr_type == ASN_BASIC_REAL;
            if(repr >= 0 && ioc_cell_unmatched(arg, cell, repr)) {
                /* an object that only stands for the row, see
                 * asn1c_ioc_strict_compare_fn() */
                OUT("static const char asn_VAL_%d_%s = ",
                    cell->value->_type_unique_index, MKID(cell->value));
                OUT("0;\n");
                return 0;
            }
            if(repr == IOC_AS_STRUCT && primitive_representation) {
                primitive_representation = 0;
                if(real) {
                    GEN_INCLUDE_STD("REAL");
                    prim_type = "REAL_t";
                } else {
                    GEN_INCLUDE_STD("INTEGER");
                    prim_type = "INTEGER_t";
                }
            } else if(repr >= 0 && repr != IOC_AS_STRUCT) {
                primitive_representation = 1;
                if(real)
                    prim_type = repr == IOC_AS_FLOAT ? "float" : "double";
                else if(repr != ioc_field_repr(arg, cell))
                    prim_type = repr == IOC_AS_UNSIGNED ? "asn_uint_t"
                                                        : "asn_int_t";
            }
        }
        /* emit_ioc_value() settles the name and drops a repetition */
        OUT("static const %s asn_VAL_%d_%s = ", prim_type,
            cell->value->_type_unique_index, MKID(cell->value));

        asn1p_expr_t *expr_value = cell->value;
        while(expr_value->value->type == ATV_REFERENCED) {
            expr_value = WITH_MODULE_NAMESPACE(
                expr_value->module, expr_ns,
                asn1f_lookup_symbol_ex(arg->asn, expr_ns, expr_value,
                                       expr_value->value->value.reference));
            if(!expr_value) {
                FATAL("Unrecognized value type for %s", MKID(cell->value));
                return -1;
            }
        }

        if(!primitive_representation) OUT("{ ");

        if(!strcmp(prim_type, "NULL_t")) {
            if(expr_value->value->type != ATV_NULL) {
                FATAL("Inappropriate value %s for type %s",
                      asn1f_printable_value(expr_value->value),
                      MKID(cell->value));
                return -1;
            }
            OUT("0;\n");
            return 0;
        }
        if(!strcmp(prim_type, "double") || !strcmp(prim_type, "float")) {
            char lit[64];
            const char *why = "";
            double d;
            if(!default_real_value(expr_value->value, &d, &why)) {
                FATAL("Unsupported value %s for type %s: %s",
                      asn1f_printable_value(expr_value->value),
                      MKID(cell->value), why);
                return -1;
            }
            if(d != d || d > 1.7976931348623157e308
               || d < -1.7976931348623157e308) {
                FATAL("The value %s of the REAL field %s is no number of "
                      "the double the C structure holds it as: a table "
                      "value of PLUS-INFINITY, MINUS-INFINITY or "
                      "NOT-A-NUMBER needs -fwide-types",
                      asn1f_printable_value(expr_value->value),
                      cell->field->Identifier);
                return -1;
            }
            snprintf(lit, sizeof(lit), "%.17g", d);
            if(!strpbrk(lit, ".eE")) strcat(lit, ".0");
            OUT("%s%s;\n", lit, prim_type[0] == 'f' ? "f" : "");
            return 0;
        }
        if(!strcmp(prim_type, "REAL_t")) {
            uint8_t oct[48], *octp = oct;
            size_t n;
            char *ltxt = NULL;
            size_t lsz = 400;
            const char *why = "";
            double d;
            int base = 0;
            char *bm = NULL;
            long long be = 0;
            if(!default_real_value_ex(expr_value->value, &d, &base, &bm, &be,
                                      NULL, &why)) {
                FATAL("Unsupported value %s for type %s: %s",
                      asn1f_printable_value(expr_value->value),
                      MKID(cell->value), why);
                return -1;
            }
            if(bm) lsz += strlen(bm);
            if(expr_value->value->real_text)
                lsz += strlen(expr_value->value->real_text);
            ltxt = malloc(lsz);
            if(!ltxt) {
                free(bm);
                FATAL("Out of memory");
                return -1;
            }
            if(base == 2) {
                n = real_content_octets_base2(bm, be, &octp);
                if(!octp) {
                    free(bm);
                    free(ltxt);
                    FATAL("Out of memory");
                    return -1;
                }
            } else if(d == d && d - d == 0.0 && d != 0.0
                      && (base == 10
                          ? (snprintf(ltxt, lsz, "%sE%lld", bm, be) > 0)
                          : (expr_value->value->type == ATV_REAL
                             && real_literal_text(expr_value->value, ltxt,
                                                  lsz)))
                      && (octp = malloc(strlen(ltxt) + 48)) != NULL) {
                /* the digits as written (X.680 21.8), not the double's */
                n = real_content_octets_text(ltxt, octp);
                if(!n) {
                    free(octp);
                    octp = oct;
                    n = real_content_octets(d, oct);
                }
            } else {
                octp = oct;
                n = real_content_octets(d, oct);
            }
            free(bm);
            free(ltxt);
            OUT("(uint8_t *)\"");
            for(size_t i = 0; i < n; i++) OUT("\\x%02x", (int)octp[i]);
            if(octp != oct) free(octp);
            OUT("\", %zu };", n);
            {
                const char *pv = asn1f_printable_value(expr_value->value);
                if(pv && !strstr(pv, "*/") && !strpbrk(pv, "\r\n"))
                    OUT(" /* %s */", pv);
            }
            OUT("\n");
            return 0;
        }

        if(expr_value->value->type == ATV_REAL) {
            FATAL("Value %s of the field %s is a REAL value, not a value of "
                  "the type %s (X.680 19.9, 21.6)",
                  asn1f_printable_value(expr_value->value),
                  cell->field->Identifier, ASN_EXPR_TYPE2STR(cv_type->expr_type));
            return -1;
        }

        switch(expr_value->value->type) {
        case ATV_INTEGER:
            if(primitive_representation) {
                OUT("%s", asn1p_c_literal(expr_value->value->value.v_integer));
                break;
            } else {
                /*
                 * The content octets of a DER INTEGER: minimal two's
                 * complement, big-endian. INTEGER_compare() compares the
                 * octets, so this is the form the run time matches against.
                 */
                asn1c_integer_t v = expr_value->value->value.v_integer;
                unsigned char oct[24];
                size_t n = 0;
                for(;;) {
                    int low = (int)(v & 0xff);
                    oct[n++] = (unsigned char)low;
                    v >>= 8;    /* arithmetic shift */
                    if((v == 0 && low < 0x80) || (v == -1 && low >= 0x80))
                        break;
                    if(n >= sizeof(oct)) {
                        FATAL("Unsupported value %s range for type %s",
                              asn1f_printable_value(expr_value->value),
                              MKID(cell->value));
                        return -1;
                    }
                }
                OUT("(uint8_t *)\"");
                for(size_t i = n; i > 0; i--) OUT("\\x%02x", (int)oct[i - 1]);
                OUT("\", %zu", n);
                break;
            }
        case ATV_TRUE:
        case ATV_FALSE:
            if(strcmp(prim_type, "BOOLEAN_t") != 0) {
                FATAL("Inappropriate value %s for type %s",
                      asn1f_printable_value(expr_value->value),
                      MKID(cell->value));
                return -1;
            }
            OUT("%d", expr_value->value->type == ATV_TRUE);
            break;
        case ATV_STRING:
            if(strcmp(prim_type, "OCTET_STRING_t") != 0
               || cv_type->expr_type == ASN_BASIC_OCTET_STRING) {
                FATAL("Inappropriate value %s for type %s",
                      asn1f_printable_value(expr_value->value),
                      MKID(cell->value));
                return -1;
            }
            {
                /* the bytes the C structure of the string type holds */
                const uint8_t *b = expr_value->value->value.string.buf;
                size_t n = (size_t)expr_value->value->value.string.size;
                uint8_t *u = NULL;
                const char *why = "";
                if(default_string_width(cv_type->expr_type) > 1) {
                    u = default_ucs_convert(cv_type->expr_type,
                                            expr_value->value, &n, &why);
                    if(!u) {
                        FATAL("Unsupported value %s for type %s: %s",
                              asn1f_printable_value(expr_value->value),
                              MKID(cell->value), why);
                        return -1;
                    }
                    b = u;
                }
                OUT("(uint8_t *)\"");
                for(size_t i = 0; i < n; i++) OUT("\\x%02x", (int)b[i]);
                OUT("\", %zu", n);
                free(u);
            }
            break;
        case ATV_BITVECTOR:
            if(!strcmp(prim_type, "OCTET_STRING_t")) {
                /*
                 * An hstring or bstring (X.680 23.6, 23.7: a bstring that
                 * is not a multiple of eight bits has zero bits added).
                 */
                int nbits = expr_value->value->value.binary_vector.size_in_bits;
                int nbytes = (nbits + 7) / 8;
                if(cv_type->expr_type != ASN_BASIC_OCTET_STRING || nbits < 0
                   || (nbytes
                       && !expr_value->value->value.binary_vector.bits)) {
                    FATAL("Inappropriate value %s for type %s",
                          asn1f_printable_value(expr_value->value),
                          MKID(cell->value));
                    return -1;
                }
                OUT("(uint8_t *)\"");
                for(int i = 0; i < nbytes; i++) {
                    int b = expr_value->value->value.binary_vector.bits[i];
                    if(i == nbytes - 1 && nbits % 8)
                        b &= (0xff << (8 - nbits % 8)) & 0xff;
                    OUT("\\x%02x", b);
                }
                OUT("\", %d", nbytes);
                break;
            }
            /* fall through */
        case ATV_UNPARSED:
            if(!strcmp(prim_type, "BIT_STRING_t")) {
                /*
                 * A field written with its bit names inline (&fl BIT STRING
                 * { a(0) }) has them in the field's type; the value was
                 * parsed with only the type's keyword.
                 */
                asn1p_expr_t *bits_type = cv_type;
                asn1p_expr_t *ft = TQ_FIRST(&(cell->field->members));
                if(!TQ_FIRST(&(cv_type->members)) && ft
                   && ft->expr_type == ASN_BASIC_BIT_STRING)
                    bits_type = ft;
                if(emit_ioc_bit_string(arg, bits_type, cell->value,
                                       expr_value->value) < 0)
                    return -1;
                break;
            }
            if(expr_value->value->type == ATV_BITVECTOR) {
                FATAL("Inappropriate value %s for type %s",
                      asn1f_printable_value(expr_value->value),
                      MKID(cell->value));
                return -1;
            }
            if(!strcmp(prim_type, "OBJECT_IDENTIFIER_t")
               || !strcmp(prim_type, "RELATIVE_OID_t")) {
                /*
                 * The content octets of the OBJECT IDENTIFIER (X.690 8.19) or
                 * RELATIVE-OID (X.690 8.20); OBJECT_IDENTIFIER_compare()
                 * compares the octets, as INTEGER_compare() does.
                 */
                int rel = !strcmp(prim_type, "RELATIVE_OID_t");
                uint32_t *arcs = NULL;
                size_t na = 0;
                const char *why = "";
                uint8_t *oct;
                size_t n = 0;
                if(!asn1c_oid_value_arcs(arg, expr_value, rel, &arcs, &na,
                                         &why)) {
                    FATAL("Unsupported value %s for type %s: %s",
                          asn1f_printable_value(expr_value->value),
                          MKID(cell->value), why);
                    return -1;
                }
                oct = calloc(na * 5 + 1, 1);
                if(!oct) {
                    free(arcs);
                    return -1;
                }
                for(size_t i = 0; i < na; i++) {
                    uint64_t a = arcs[i];
                    uint8_t tmp[10];
                    size_t t = 0;
                    if(!rel && i == 0) {
                        /* The first two arcs make one subidentifier */
                        a = (uint64_t)arcs[0] * 40 + arcs[1];
                        i++;
                    }
                    do {
                        tmp[t++] = (uint8_t)(a & 0x7f);
                        a >>= 7;
                    } while(a);
                    while(t) {
                        uint8_t b = tmp[--t];
                        oct[n++] = (uint8_t)(t ? (b | 0x80) : b);
                    }
                }
                OUT("(uint8_t *)\"");
                for(size_t i = 0; i < n; i++) OUT("\\x%02x", (int)oct[i]);
                OUT("\", %zu", n);
                free(oct);
                free(arcs);
                break;
            }
            OUT("\"not supported\", 0 };\n");
            FATAL("Inappropriate value %s for type %s",
                  asn1f_printable_value(expr_value->value), MKID(cell->value));
            return -1;
        default:
            FATAL("Inappropriate value %s for type %s",
                  asn1f_printable_value(expr_value->value), MKID(cell->value));
            return -1;
        }

        if(primitive_representation) {
            OUT(";\n");
        } else {
            const char *pv = asn1f_printable_value(expr_value->value);
            /*
             * The structures that hold a parsing context (_asn_ctx, the five
             * members of asn_struct_ctx_t) get it initialized too, or
             * -Wextra warns (-Wmissing-field-initializers).
             */
            if(!strcmp(prim_type, "OCTET_STRING_t")
               || !strcmp(prim_type, "BIT_STRING_t"))
                OUT(", { 0, 0, 0, 0, 0 }");
            OUT(" };");
            /* a quoted string value may hold "*" "/" or a line break */
            if(pv && !strstr(pv, "*/") && !strpbrk(pv, "\r\n"))
                OUT(" /* %s */", pv);
            OUT("\n");
        }
    }

    return 0;
}

/*
 * The tables of an object set are written before the open types that hold
 * the types of its objects, and only an open type of the file defines the
 * descriptor of a type written in an object. A table entry naming such a type
 * is therefore written as if no open type of the file held it, and replaced,
 * before the file is saved, with the descriptor of the CHOICE member.
 */
struct asn1c_ioc_ref {
    char *table;
    size_t column, row;
    int is_decl;    /* the declaration of the descriptor, not a cell */
    /* declaration: needed even with no open type; cell: its type would have
     * a descriptor of its own in place */
    int flag;
};
struct asn1c_ioc_alt {
    char *table;
    size_t column, row;
    char *desc;     /* asn_DEF_<desc> */
    int own;        /* defined with the member, in this file */
    struct asn1c_ioc_alt *next;
};

char *
asn1c_strprintf(const char *fmt, ...) {
    va_list ap;
    char *buf;
    int len;

    va_start(ap, fmt);
    len = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if(len < 0 || !(buf = malloc((size_t)len + 1))) return NULL;
    va_start(ap, fmt);
    vsnprintf(buf, (size_t)len + 1, fmt, ap);
    va_end(ap);
    return buf;
}

static char *
ioc_table_name(asn1p_expr_t *objset) {
    return asn1c_strprintf("%s_%d", MKID(objset), objset->_type_unique_index);
}

/*
 * -fall-defs-global: the open type alternatives which got another name than
 * the type written in their object (open_type_disambiguate_id()). The table
 * of a file without that open type ({S} of an id alone) refers to the
 * descriptor which another file defines, and must use this name.
 */
struct ioc_renamed {
    struct ioc_renamed *next;
    char *table;
    size_t column;
    size_t row;
    char *from;     /* "asn_DEF_<name of the object's type>_" */
    char *to;       /* "asn_DEF_<name of the alternative>_" */
};
static struct ioc_renamed *ioc_renamed_list;

/*
 * The tables of the sets of asn1c_ioc_record_unheld(), of the whole run: a
 * file may be saved without having seen such a component itself.
 */
/* The flag of a cell whose descriptor is only that of an open type member */
#define IOC_REF_MEMBER_ONLY 2
/*
 * The same of a constructed type or an ENUMERATED written in an object; with
 * -fall-defs-global the member may be in another file.
 */
#define IOC_REF_OWN_ONLY 3

/* The cells which have a member somewhere, for -fall-defs-global */
struct ioc_held {
    struct ioc_held *next;
    size_t column, row;
    char *table;
};
static struct ioc_held *ioc_held_list;

static void
ioc_record_held(arg_t *arg, asn1p_expr_t *objset, size_t column, size_t row) {
    struct ioc_held *h;

    if(!(arg->flags & A1C_ALL_DEFS_GLOBAL)) return;
    h = calloc(1, sizeof(*h));
    if(h) h->table = ioc_table_name(objset);
    if(!h || !h->table) {
        arg->target->ioc_nomem = 1;
        free(h);
        return;
    }
    h->column = column;
    h->row = row;
    h->next = ioc_held_list;
    ioc_held_list = h;
}

static int
ioc_is_held(const struct asn1c_ioc_ref *ref) {
    const struct ioc_held *h;

    for(h = ioc_held_list; h; h = h->next)
        if(h->column == ref->column && h->row == ref->row
           && !strcmp(h->table, ref->table))
            return 1;
    return 0;
}

struct ioc_unheld {
    struct ioc_unheld *next;
    char *table;
};
static struct ioc_unheld *ioc_unheld_list;

void
asn1c_ioc_record_unheld(arg_t *arg, asn1p_expr_t *objset) {
    struct ioc_unheld *u = calloc(1, sizeof(*u));
    if(u) u->table = ioc_table_name(objset);
    if(!u || !u->table) {
        arg->target->ioc_nomem = 1;
        free(u);
        return;
    }
    u->next = ioc_unheld_list;
    ioc_unheld_list = u;
}

/*
 * The tables which a further component relation reads, of the whole run. A row
 * of such a set whose type has no descriptor (written in an object and used
 * nowhere else) still has a type: its cell must not say that there is none,
 * or the row limits nothing (X.682 10.19, 10.21).
 */
static struct ioc_unheld *ioc_further_list;

void
asn1c_ioc_record_further(arg_t *arg, asn1p_expr_t *objset) {
    struct ioc_unheld *u = calloc(1, sizeof(*u));
    if(u) u->table = ioc_table_name(objset);
    if(!u || !u->table) {
        arg->target->ioc_nomem = 1;
        free(u);
        return;
    }
    u->next = ioc_further_list;
    ioc_further_list = u;
}

static void
ioc_record_renamed(arg_t *arg, asn1p_expr_t *objset, size_t column,
                   size_t row, asn1p_expr_t *memb) {
    asn1p_expr_t *value = objset->ioc_table->row[row]->column[column].value;
    struct ioc_renamed *r;
    char *from, *to;

    if(!(arg->flags & A1C_ALL_DEFS_GLOBAL) || !value
       || value->meta_type != AMT_TYPE)
        return;
    from = asn1c_strprintf("asn_DEF_%s_", MKID(value));
    to = asn1c_strprintf("asn_DEF_%s_", MKID(memb));
    r = calloc(1, sizeof(*r));
    if(r) r->table = ioc_table_name(objset);
    if(!from || !to || !r || !r->table) {
        arg->target->ioc_nomem = 1;
    } else if(strcmp(from, to)) {
        r->column = column;
        r->row = row;
        r->from = from;
        r->to = to;
        r->next = ioc_renamed_list;
        ioc_renamed_list = r;
        return;
    }
    if(r) free(r->table);
    free(r);
    free(from);
    free(to);
}

/* Give the piece of table text the name of the alternative */
static int
ioc_apply_renamed(out_chunk_t *chunk) {
    const struct asn1c_ioc_ref *ref = chunk->ioc_ref;
    const struct ioc_renamed *r;

    for(r = ioc_renamed_list; r; r = r->next) {
        const char *at;
        char *text;
        if(r->column != ref->column || r->row != ref->row
           || strcmp(r->table, ref->table))
            continue;
        at = strstr(chunk->buf, r->from);
        /* the name, then the index of the type */
        if(!at || !isdigit((unsigned char)at[strlen(r->from)])) continue;
        text = asn1c_strprintf("%.*s%s%s", (int)(at - chunk->buf), chunk->buf,
                               r->to, at + strlen(r->from));
        if(!text) return -1;
        free(chunk->buf);
        chunk->buf = text;
        chunk->len = strlen(text);
        break;
    }
    return 0;
}

/*
 * A class field of a type written in the class which has no descriptor but
 * its own, named as a type (X.681 14.1, "T CL.&s"): the descriptor is that
 * of the open type member. 2 for a constructed type, which no descriptor is
 * named after, 1 for an ENUMERATED, 0 else.
 */
static int
ioc_class_field_own(arg_t *arg, asn1p_expr_t *v) {
    const asn1p_ref_t *ref = v->reference;
    asn1p_expr_t *t;
    if(v->expr_type != A1TC_REFERENCE || !ref || !ref->comp_count
       || ref->components[ref->comp_count - 1].name[0] != '&')
        return 0;
    t = WITH_MODULE_NAMESPACE(
        v->module, ns,
        asn1f_class_access_ex(arg->asn, v->module, ns, v, v->rhs_pspecs, ref));
    /* a type which has a name has a descriptor of that name */
    if(!t || t->expr_type == A1TC_REFERENCE) return 0;
    if(t->expr_type & ASN_CONSTR_MASK) return 2;
    return t->expr_type == ASN_BASIC_ENUMERATED;
}

void
asn1c_ioc_record_alternative(arg_t *arg, asn1p_expr_t *objset, size_t column,
                             size_t row, asn1p_expr_t *memb) {
    struct asn1c_ioc_alt *alt = calloc(1, sizeof(*alt));
    ioc_record_renamed(arg, objset, column, row, memb);
    ioc_record_held(arg, objset, column, row);
    if(alt) {
        alt->table = ioc_table_name(objset);
        alt->column = column;
        alt->row = row;
        alt->own = asn1c_type_has_inline_desc(arg, memb)
                   || ioc_class_field_own(arg, memb);
        alt->desc = alt->own
            ? asn1c_strprintf("%s_%d", MKID(memb), memb->_type_unique_index)
            : asn1c_strprintf("%s", asn1c_type_name_def(arg, memb));
    }
    if(!alt || !alt->table || !alt->desc) {
        arg->target->ioc_nomem = 1;
        if(alt) {
            free(alt->table);
            free(alt->desc);
            free(alt);
        }
        return;
    }
    alt->next = arg->target->ioc_alts;
    arg->target->ioc_alts = alt;
}

/* Mark the piece of text just written as one to be resolved. */
static void
ioc_defer(arg_t *arg, const char *table, size_t column, size_t row,
          int is_decl, int flag) {
    out_chunk_t *last = NULL;
    struct asn1c_ioc_ref *ref;
    /* the tail points into the last chunk: do not walk to it */
    if(TQ_FIRST(&(arg->target->destination[arg->target->target].chunks)))
        last = (out_chunk_t *)(void *)
            ((char *)arg->target->destination[arg->target->target].chunks.tq_tail
             - offsetof(out_chunk_t, next.tq_next));
    ref = calloc(1, sizeof(*ref));
    if(ref) ref->table = strdup(table);
    if(!last || !ref || !ref->table) {
        arg->target->ioc_nomem = 1;
        free(ref);
        return;
    }
    ref->column = column;
    ref->row = row;
    ref->is_decl = is_decl;
    ref->flag = flag;
    last->ioc_ref = ref;
}

int
asn1c_ioc_resolve_tables(compiler_streams_t *cs) {
    out_chunk_t *chunk, *prev;

    if(!cs) return 0;
    if(cs->ioc_nomem) return -1;
    TQ_FOR(chunk, &(cs->destination[OT_IOC_TABLES].chunks), next) {
        struct asn1c_ioc_ref *ref = chunk->ioc_ref;
        const struct asn1c_ioc_alt *alt;
        char *text;

        if(!ref) continue;
        /* the newest is first: take the member of the first open type */
        alt = NULL;
        for(const struct asn1c_ioc_alt *a = cs->ioc_alts; a; a = a->next) {
            if(a->column == ref->column && a->row == ref->row
               && strcmp(a->table, ref->table) == 0)
                alt = a;
        }
        if(!alt) {
            const struct ioc_unheld *u = ref->flag ? ioc_unheld_list : NULL;
            while(u && strcmp(u->table, ref->table) != 0)
                u = u->next;
            if(u || ref->flag == IOC_REF_MEMBER_ONLY
               || (ref->flag == IOC_REF_OWN_ONLY && !ioc_is_held(ref))) {
                /* the descriptor is defined nowhere */
                if(ref->is_decl) {
                    chunk->len = 0;
                    continue;
                }
                const struct ioc_unheld *f = ioc_further_list;
                while(f && strcmp(f->table, ref->table) != 0)
                    f = f->next;
                text = strdup(f ? "aioc__type, 0, 0" : "aioc__undefined, 0, 0");
                if(!text) return -1;
                free(chunk->buf);
                chunk->buf = text;
                chunk->len = strlen(text);
                continue;
            }
            if(ref->is_decl && !ref->flag) chunk->len = 0;
            else if(ioc_apply_renamed(chunk)) return -1;
            continue;
        }
        if(ref->is_decl) {
            if(!alt->own) {
                chunk->len = 0;
                continue;
            }
            text = asn1c_strprintf("%s asn_TYPE_descriptor_t asn_DEF_%s;\n",
                     strncmp(chunk->buf, "extern ", 7) ? "static" : "extern",
                     alt->desc);
        } else if(alt->own || ref->flag) {
            text = asn1c_strprintf("aioc__type, &asn_DEF_%s, 0", alt->desc);
        } else {
            continue;
        }
        if(!text) return -1;
        free(chunk->buf);
        chunk->buf = text;
        chunk->len = strlen(text);
        /* two rows of one type: declare its descriptor once */
        if(ref->is_decl) {
            TQ_FOR(prev, &(cs->destination[OT_IOC_TABLES].chunks), next) {
                if(prev == chunk) break;
                if(prev->ioc_ref && prev->ioc_ref->is_decl
                   && prev->len == chunk->len
                   && memcmp(prev->buf, chunk->buf, chunk->len) == 0) {
                    chunk->len = 0;
                    break;
                }
            }
        }
    }
    return 0;
}

void
asn1c_ioc_free(compiler_streams_t *cs) {
    out_chunk_t *chunk;
    struct asn1c_ioc_alt *alt;
    TQ_FOR(chunk, &(cs->destination[OT_IOC_TABLES].chunks), next) {
        if(chunk->ioc_ref) free(chunk->ioc_ref->table);
        free(chunk->ioc_ref);
        chunk->ioc_ref = NULL;
    }
    if(cs->ioc_values) genhash_destroy(cs->ioc_values);
    cs->ioc_values = NULL;
    while((alt = cs->ioc_alts)) {
        cs->ioc_alts = alt->next;
        free(alt->table);
        free(alt->desc);
        free(alt);
    }
}

/*
 * A constructed type or an ENUMERATED has no descriptor but its own, even
 * when no open type of the file holds it.
 */
static int
ioc_type_is_always_own(const asn1p_expr_t *t) {
    return (t->expr_type & ASN_CONSTR_MASK)
           || t->expr_type == ASN_BASIC_ENUMERATED;
}

/*
 * The cell whose descriptor a constructed type written in an object uses.
 * The open type's union has one member per distinct type (the first object
 * wins, asn1c_lang_C_OpenType), so the same type written in a later object
 * shares that member's descriptor; its own index is never defined.
 */
static const struct asn1p_ioc_cell_s *
ioc_inline_type_owner(asn1p_t *asn, const asn1p_ioc_table_t *ioct, size_t cn,
                      const struct asn1p_ioc_cell_s *cell) {
    for(size_t rn = 0; rn < ioct->rows; rn++) {
        const struct asn1p_ioc_cell_s *c = &ioct->row[rn]->column[cn];
        if(c == cell) break;
        if(c->value && c->value->meta_type == AMT_TYPE
           && asn1c_open_type_same(asn, c->value, cell->value))
            return c;
    }
    return cell;
}

static int
emit_ioc_cell(arg_t *arg, struct asn1p_ioc_cell_s *cell,
              const struct asn1p_ioc_cell_s *type_owner,
              const char *table, size_t column, size_t row) {
    OUT("{ \"%s\", ", cell->field->Identifier);

    /*
     * Every cell is initialized in full, down to the open_type member:
     * gcc -Wextra warns about the fields left out.
     */
    if(!cell->value) {
        OUT("aioc__undefined, 0, 0");
    } else if(cell->value->meta_type == AMT_VALUE
              && ioc_cell_composite(arg, cell)) {
        asn1p_expr_t *ft = TQ_FIRST(&(cell->field->members));
        char *t = ioc_composite_text(arg, cell, ASN1C_XT_MARK_BASE2);
        if(!t) return -1;
        char mdesc[300];
        ft = asn1c_inline_field_type(arg, ft);
        if(ft->reference) {
            GEN_INCLUDE(asn1c_type_name(arg, ft, TNF_INCLUDE));
            OUT("aioc__xer_value, &asn_DEF_%s, (const void *)\"<d>",
                asn1c_type_name(arg, ft, TNF_SAFE));
        } else if(asn1c_class_field_member_desc(arg, arg->expr, ft, mdesc,
                                                sizeof(mdesc))) {
            /* written in the class: the descriptor of a member of the file */
            OUT("aioc__xer_value, &%s, (const void *)\"<d>", mdesc);
        } else {
            /*
             * Written in the class and no component of this type is of the
             * field's type: the type has no descriptor in this file. The
             * cell keeps the value, without a descriptor to read it with.
             */
            OUT("aioc__xer_value, 0, (const void *)\"<d>");
        }
        for(const char *c = t; *c; c++) {
            unsigned char u = (unsigned char)*c;
            if(u == '"' || u == '\\' || u == '?' || u < 0x20 || u >= 0x7f)
                OUT("\\%03o", u);
            else
                OUT("%c", u);
        }
        OUT("</d>\"");
        free(t);
    } else if(cell->value->meta_type == AMT_VALUE) {
        GEN_INCLUDE(asn1c_type_name(arg, cell->value, TNF_INCLUDE));
        int repr = ioc_value_repr(arg, cell);
        /*
         * A value no component of this table can have: not aioc__value, so
         * that random filling finds no value to draw in it, and the compare
         * function of the column never takes it for the component
         */
        OUT(repr >= 0 && ioc_cell_unmatched(arg, cell, repr)
                ? "aioc__xer_value, " : "aioc__value, ");
        {
            /*
             * A BIT STRING field with named bits written inline has the
             * plain BIT_STRING type name; its descriptor must say the type
             * has a NamedBitList, or BIT_STRING_compare() takes the trailing
             * 0 bits as part of the value (X.680 22.7).
             */
            const char *tn = asn1c_type_name(arg, cell->value, TNF_SAFE);
            asn1p_expr_t *ft = TQ_FIRST(&(cell->field->members));
            asn1p_expr_t *cvt =
                asn1f_find_terminal_type_ex(arg->asn, arg->ns, cell->value);
            if(strcmp(tn, "BIT_STRING") == 0 && cvt
               && cvt->expr_type == ASN_BASIC_BIT_STRING
               && (asn1c_bit_string_has_named_bits(cvt)
                   || asn1c_bit_string_has_named_bits(ft)))
                tn = "BIT_STRING_named";
            /*
             * The value is held as asn_int_t when the type of the field fits
             * it, whatever the INTEGER type written in the object is (with
             * -fwide-types a plain INTEGER is INTEGER_t, but the field says
             * how the id member of the structure is declared)
             */
            if(strcmp(tn, "INTEGER") == 0 && cvt
               && cvt->expr_type == ASN_BASIC_INTEGER
               && asn1c_type_fits_long(arg, ioc_cell_repr_type(cell))
                      != FL_NOTFIT)
                tn = "NativeInteger";
            /*
             * UTCTime and GeneralizedTime ids are compared as the times they
             * denote (X.682 10.19 a), using the _ioc descriptor whose
             * compare_struct implements the asymmetric value/spelling rule.
             */
            if(cvt && cvt->expr_type == ASN_BASIC_UTCTime) {
                GEN_INCLUDE_STD("UTCTime");
                tn = "UTCTime_ioc";
            } else if(cvt && cvt->expr_type == ASN_BASIC_GeneralizedTime) {
                GEN_INCLUDE_STD("GeneralizedTime");
                tn = "GeneralizedTime_ioc";
            } else if(cvt && cvt->expr_type == ASN_BASIC_TIME) {
                GEN_INCLUDE_STD("TIME_type");
                tn = "TIME_ioc";
            } else if(cvt && cvt->expr_type == ASN_BASIC_DATE) {
                GEN_INCLUDE_STD("DATE");
                tn = "DATE_ioc";
            } else if(cvt && cvt->expr_type == ASN_BASIC_TIME_OF_DAY) {
                GEN_INCLUDE_STD("TIME-OF-DAY");
                tn = "TIME_OF_DAY_ioc";
            } else if(cvt && cvt->expr_type == ASN_BASIC_DATE_TIME) {
                GEN_INCLUDE_STD("DATE-TIME");
                tn = "DATE_TIME_ioc";
            } else if(cvt && cvt->expr_type == ASN_BASIC_DURATION) {
                GEN_INCLUDE_STD("DURATION");
                tn = "DURATION_ioc";
            }
            /* A REAL is held as the member's C type says (double/REAL_t) */
            if(cvt && cvt->expr_type == ASN_BASIC_REAL)
                tn = ioc_real_kind(arg, cell) == IOC_REAL_STRUCT
                         ? "REAL" : "NativeReal";
            /* An INTEGER too wide for asn_int_t is held as INTEGER_t */
            if(strcmp(tn, "NativeInteger") == 0
               && asn1c_type_fits_long(arg, ioc_cell_repr_type(cell))
                      == FL_NOTFIT) {
                GEN_INCLUDE_STD("INTEGER");
                tn = "INTEGER";
            }
            if(ioc_integer_overflow(arg, cell) == 1) {
                GEN_INCLUDE_STD("INTEGER");
                tn = "INTEGER";
            }
            /* the descriptor reads what the value is held in */
            int switched = 0;
            if(repr >= 0) {
                int field_repr = ioc_field_repr(arg, cell);
                int is_struct = repr == IOC_AS_STRUCT;
                switched = is_struct != (field_repr == IOC_AS_STRUCT)
                           || repr == IOC_AS_FLOAT;
                if(switched || (!is_struct && !strcmp(tn, "ENUMERATED"))) {
                    if(cvt->expr_type == ASN_BASIC_INTEGER)
                        tn = is_struct ? "INTEGER" : "NativeInteger";
                    else if(cvt->expr_type == ASN_BASIC_ENUMERATED)
                        tn = is_struct ? "ENUMERATED" : "NativeEnumerated";
                    else if(repr == IOC_AS_FLOAT)
                        tn = "IOS_float";
                    else
                        tn = is_struct ? "REAL" : "NativeReal";
                    if(!strcmp(tn, "INTEGER")) {
                        GEN_INCLUDE_STD("INTEGER");
                    } else if(!strcmp(tn, "ENUMERATED")) {
                        GEN_INCLUDE_STD("ENUMERATED");
                    }
                }
            }
            /*
             * A descriptor other than the value's own type: include it.
             * Without -fwide-types another header of the file brings it, and
             * the output stays as it was.
             */
            if(!strcmp(tn, "IOS_float")) {
                GEN_INCLUDE_STD("NativeReal");
            } else if(!(arg->flags & A1C_USE_WIDE_TYPES) && !switched) {
                /* nothing to add */
            } else if(!strcmp(tn, "NativeInteger")) {
                GEN_INCLUDE_STD("NativeInteger");
            } else if(!strcmp(tn, "NativeEnumerated")) {
                GEN_INCLUDE_STD("NativeEnumerated");
            } else if(!strcmp(tn, "NativeReal")) {
                GEN_INCLUDE_STD("NativeReal");
            } else if(!strcmp(tn, "REAL")) {
                GEN_INCLUDE_STD("REAL");
            }
            OUT("&asn_DEF_%s, ", tn);
        }
        char vname[400];
        if(emit_ioc_value(arg, cell, vname, sizeof(vname))) return -1;
        OUT("&%s", vname);

    } else if(cell->value->meta_type == AMT_TYPEREF) {
        /* An instance of a parameterized type (X.683 9.2) is declared in the
         * file of its template, whatever the name of its type */
        if(cell->value->rhs_pspecs) {
            GEN_POS_INCLUDE_BASE(OT_INCLUDES, cell->value);
        } else {
            GEN_INCLUDE(asn1c_type_name(arg, cell->value, TNF_INCLUDE));
        }
        OUT("aioc__type, &asn_DEF_%s, 0",
            asn1c_type_name(arg, cell->value, TNF_SAFE));
        ioc_defer(arg, table, column, row, 0,
                  ioc_class_field_own(arg, cell->value) == 2
                      ? IOC_REF_MEMBER_ONLY
                      : asn1c_type_has_inline_desc(arg, cell->value));
    } else if(cell->value->meta_type == AMT_TYPE) {
        GEN_INCLUDE(asn1c_type_name(arg, cell->value, TNF_INCLUDE));
        if(ioc_type_is_always_own(cell->value)) {
            OUT("aioc__type, &asn_DEF_%s_%d, 0",
                MKID(cell->value), type_owner->value->_type_unique_index);
        } else {
            OUT("aioc__type, &asn_DEF_%s, 0",
                asn1c_type_name_def(arg, cell->value));
        }
        ioc_defer(arg, table, column, row, 0,
                  ioc_type_is_always_own(cell->value)
                      ? IOC_REF_OWN_ONLY
                      : asn1c_type_has_inline_desc(arg, cell->value));
    } else {
        return -1;
    }

    OUT(", { 0, 0 } }");

    return 0;
}

/*
 * Refer to skeletons/asn_ioc.h
 */
/*
 * Whether the table of the object set is already in the file being written:
 * a [[ ]] group of a SEQUENCE or SET, or another group of it, is compiled
 * into the same file and may use the same object set.
 */
static int
ioc_table_emitted(arg_t *arg, asn1c_ioc_table_and_objset_t ioc_tao) {
    char mark[300];
    out_chunk_t *chunk;

    snprintf(mark, sizeof(mark), "asn_IOS_%s_%d[] = {",
             MKID(ioc_tao.objset), ioc_tao.objset->_type_unique_index);
    TQ_FOR(chunk, &(arg->target->destination[OT_IOC_TABLES].chunks), next) {
        if(chunk->buf && strstr(chunk->buf, mark)) return 1;
    }
    return 0;
}

/*
 * A REAL id is the same value as a table value when the numbers are equal and
 * the abstract values are (X.682 10.6 b, 10.19 a): X.680 21.3 NOTE says plus
 * zero and minus zero are two values, and so are the base 2 and the base 10
 * value of any other number. The REAL compare_struct() compares numbers only,
 * so such a column gets a function of its own (asn_IOS_<set>_<n>_same_<col>,
 * same signature and result as compare_struct()). A REAL held as a double
 * cannot tell the base: only the zeros differ there. Returns the name in
 * `buf`, or NULL when the column has no REAL value.
 */
static int
ioc_column_real(arg_t *arg, const asn1p_ioc_table_t *ioct, size_t column) {
    for(size_t rn = 0; rn < ioct->rows; rn++) {
        const struct asn1p_ioc_cell_s *c = &ioct->row[rn]->column[column];
        asn1p_expr_t *t;
        if(!c->value || c->value->meta_type != AMT_VALUE) continue;
        t = asn1f_find_terminal_type_ex(arg->asn, arg->ns, c->value);
        if(t && t->expr_type == ASN_BASIC_REAL)
        {
            int repr = ioc_value_repr(arg, c);
            if(repr == IOC_AS_STRUCT) return IOC_REAL_STRUCT;
            if(repr == IOC_AS_FLOAT) return IOC_REAL_FLOAT;
            return IOC_REAL_DOUBLE;
        }
    }
    return -1;
}

/* Does the column hold composite (XER text) values? */
int
asn1c_ioc_column_composite(arg_t *arg, const asn1p_ioc_table_t *ioct,
                           size_t column) {
    for(size_t rn = 0; rn < ioct->rows; rn++) {
        const struct asn1p_ioc_cell_s *c = &ioct->row[rn]->column[column];
        if(c->value && c->value->meta_type == AMT_VALUE
           && ioc_cell_composite(arg, c))
            return 1;
    }
    return 0;
}

/* Does the column of the table being written have a value no component
 * compared with it can have? */
static int
ioc_column_unmatched(arg_t *arg, const asn1p_ioc_table_t *ioct,
                     size_t column) {
    for(size_t rn = 0; rn < ioct->rows; rn++) {
        const struct asn1p_ioc_cell_s *c = &ioct->row[rn]->column[column];
        int repr = ioc_value_repr(arg, c);
        if(repr >= 0 && ioc_cell_unmatched(arg, c, repr)) return 1;
    }
    return 0;
}

const char *
asn1c_ioc_strict_compare_fn(arg_t *arg, asn1p_expr_t *objset,
                            const asn1p_ioc_table_t *ioct, size_t column,
                            const char *suffix, char *buf, size_t size) {
    int variant = ioc_variant, needed;
    if(!ioct || ioct->rows == 0 || column >= ioct->row[0]->columns)
        return NULL;
    for(ioc_variant = 0; ioc_variant + 1 < IOC_REPRS
        && strcmp(ioc_suffixes[ioc_variant], suffix); ioc_variant++) {}
    needed = ioc_column_real(arg, ioct, column) >= 0
             || asn1c_ioc_column_composite(arg, ioct, column)
             || ioc_column_unmatched(arg, ioct, column);
    ioc_variant = variant;
    if(!needed) return NULL;
    snprintf(buf, size, "asn_IOS_%s_%d_same_%zu%s", MKID(objset),
             objset->_type_unique_index, column, suffix);
    return buf;
}

/* Does the type, or a component of it, have a REAL (a component of a
 * SEQUENCE, SET, CHOICE, SEQUENCE OF or SET OF, to the depth of 12)? */
static int
ioc_type_has_real(arg_t *arg, asn1p_expr_t *t, int depth) {
    asn1p_expr_t *m;
    if(!t || depth > 12) return 0;
    if(t->expr_type == ASN_BASIC_REAL) return 1;
    switch(t->expr_type) {
    case ASN_CONSTR_SEQUENCE:
    case ASN_CONSTR_SET:
    case ASN_CONSTR_CHOICE:
    case ASN_CONSTR_SEQUENCE_OF:
    case ASN_CONSTR_SET_OF:
        break;
    default:
        return 0;
    }
    TQ_FOR(m, &(t->members), next) {
        asn1p_expr_t *mt;
        if(m->meta_type != AMT_TYPE && m->meta_type != AMT_TYPEREF) continue;
        mt = asn1f_find_terminal_type_ex(arg->asn, arg->ns, m);
        if(ioc_type_has_real(arg, mt, depth + 1)) return 1;
    }
    return 0;
}

/* Does a value of the composite column have a REAL somewhere in it? */
static int
ioc_column_composite_real(arg_t *arg, const asn1p_ioc_table_t *ioct,
                          size_t column) {
    for(size_t rn = 0; rn < ioct->rows; rn++) {
        const struct asn1p_ioc_cell_s *c = &ioct->row[rn]->column[column];
        asn1p_expr_t *t;
        if(!c->value || c->value->meta_type != AMT_VALUE) continue;
        t = ioc_cell_composite(arg, c);
        if(t) return ioc_type_has_real(arg, t, 0);
    }
    return 0;
}

/* A function is used by the constraint check and the type selector of a type
 * of the module; with -fno-constraints, or when the table is the one of a type
 * that has neither, none is: CC_NOTUSED keeps the compiler quiet. */
static void
emit_real_same_functions(arg_t *arg, asn1c_ioc_table_and_objset_t ioc_tao,
                         size_t columns) {
    const char *suffix = ioc_suffixes[ioc_variant];
    for(size_t cn = 0; cn < columns; cn++) {
        int kind = ioc_column_real(arg, ioc_tao.ioct, cn);
        if(kind < 0 && asn1c_ioc_column_composite(arg, ioc_tao.ioct, cn)) {
            /*
             * a is the decoded id (of td), b the XER document of the id of
             * the object: the ids are equal when the values are (X.682
             * 10.19 a), as compare_struct() sees it
             */
            OUT("static int CC_NOTUSED\n");
            OUT("asn_IOS_%s_%d_same_%zu%s(const asn_TYPE_descriptor_t *td, const void *a, const void *b) {\n",
                MKID(ioc_tao.objset), ioc_tao.objset->_type_unique_index, cn,
                suffix);
            INDENT(+1);
            OUT("asn_codec_ctx_t ctx;\n");
            OUT("asn_dec_rval_t rv;\n");
            OUT("void *v = 0;\n");
            OUT("int r;\n");
            OUT("\n");
            if((arg->flags & A1C_USE_WIDE_TYPES)
               && ioc_column_composite_real(arg, ioc_tao.ioct, cn)) {
                /*
                 * a REAL written in base 2 has a mark in the text: the
                 * context makes the decoder read the base 2 value (X.680
                 * 21.3 NOTE: it is not the base 10 value of that number).
                 * Without -fwide-types a REAL has no base and the mark is
                 * never written.
                 */
                OUT("extern const asn_codec_ctx_t asn_xer_mark_base_ctx;\n");
                OUT("memset(&ctx, 0, sizeof(ctx));\n");
                OUT("rv = td->op->xer_decoder(&asn_xer_mark_base_ctx, td, &v, \"d\", b, strlen((const char *)b));\n");
            } else {
                OUT("memset(&ctx, 0, sizeof(ctx));\n");
                OUT("rv = td->op->xer_decoder(&ctx, td, &v, \"d\", b, strlen((const char *)b));\n");
            }
            OUT("r = rv.code == RC_OK ? td->op->compare_struct(td, a, v) : 1;\n");
            if(ioc_column_composite_real(arg, ioc_tao.ioct, cn)) {
                /*
                 * compare_struct() compares the numbers of a REAL member:
                 * plus and minus zero are two values (X.680 21.3 NOTE), and
                 * the canonical XER of a value tells them apart (a base 2
                 * value beyond a double has no XER text: both fail, and
                 * compare_struct() has found the numbers equal)
                 */
                OUT("if(r == 0) {\n");
                OUT("\tasn_encode_to_new_buffer_result_t x = asn_encode_to_new_buffer(0, ATS_CANONICAL_XER, td, a);\n");
                OUT("\tasn_encode_to_new_buffer_result_t y = asn_encode_to_new_buffer(0, ATS_CANONICAL_XER, td, v);\n");
                OUT("\tif(!x.buffer || !y.buffer) {\n");
                OUT("\t\tif(x.buffer || y.buffer) r = 1;\n");
                OUT("\t} else if(x.result.encoded != y.result.encoded\n");
                OUT("\t   || (x.result.encoded > 0\n");
                OUT("\t       && memcmp(x.buffer, y.buffer, (size_t)x.result.encoded)))\n");
                OUT("\t\tr = 1;\n");
                OUT("\tFREEMEM(x.buffer);\n");
                OUT("\tFREEMEM(y.buffer);\n");
                OUT("}\n");
            }
            OUT("ASN_STRUCT_FREE(*td, v);\n");
            OUT("return r != 0;\n");
            INDENT(-1);
            OUT("}\n");
            continue;
        }
        int unmatched = ioc_column_unmatched(arg, ioc_tao.ioct, cn);
        if(kind < 0 && !unmatched) continue;
        OUT("static int CC_NOTUSED\n");
        OUT("asn_IOS_%s_%d_same_%zu%s(const asn_TYPE_descriptor_t *td, const void *a, const void *b) {\n",
            MKID(ioc_tao.objset), ioc_tao.objset->_type_unique_index, cn,
            suffix);
        INDENT(+1);
        for(size_t rn = 0; rn < ioc_tao.ioct->rows; rn++) {
            struct asn1p_ioc_cell_s *c = &ioc_tao.ioct->row[rn]->column[cn];
            int repr = ioc_value_repr(arg, c);
            char vname[400];
            if(repr < 0 || !ioc_cell_unmatched(arg, c, repr)) continue;
            if(emit_ioc_value(arg, c, vname, sizeof(vname))) return;
            OUT("if(b == (const void *)&%s)\t/* no value of this component */\n",
                vname);
            OUT("\treturn 1;\n");
        }
        if(kind < 0) {
            OUT("return td->op->compare_struct(td, a, b) != 0;\n");
            INDENT(-1);
            OUT("}\n");
            continue;
        }
        OUT("if(td->op->compare_struct(td, a, b))\n");
        OUT("\treturn 1;\n");
        if(kind == IOC_REAL_DOUBLE) {
            OUT("{\n");
            OUT("\tdouble x = *(const double *)a, y = *(const double *)b;\n");
            OUT("\t/* plus and minus zero are two values (X.680 21.3) */\n");
            OUT("\tif(x == 0.0 && y == 0.0)\n");
            OUT("\t\treturn memcmp(&x, &y, sizeof(x)) != 0;\n");
            OUT("}\n");
            OUT("return 0;\n");
        } else if(kind == IOC_REAL_FLOAT) {
            OUT("{\n");
            OUT("\tfloat x = *(const float *)a, y = *(const float *)b;\n");
            OUT("\t/* plus and minus zero are two values (X.680 21.3) */\n");
            OUT("\tif(x == 0.0 && y == 0.0)\n");
            OUT("\t\treturn memcmp(&x, &y, sizeof(x)) != 0;\n");
            OUT("}\n");
            OUT("return 0;\n");
        } else {
            OUT("{\n");
            OUT("\tconst REAL_t *x = a, *y = b;\n");
            OUT("\tint fx, fy;\n");
            OUT("\t/* 0: plus zero, 1: base 2, 2: base 10, 3: infinity or NaN, 4: minus zero */\n");
            OUT("\tfx = !x->buf || !x->size ? 0 : (x->buf[0] & 0x80) ? 1\n");
            OUT("\t    : x->buf[0] == 0x43 ? 4 : (x->buf[0] & 0xc0) == 0x40 ? 3 : 2;\n");
            OUT("\tfy = !y->buf || !y->size ? 0 : (y->buf[0] & 0x80) ? 1\n");
            OUT("\t    : y->buf[0] == 0x43 ? 4 : (y->buf[0] & 0xc0) == 0x40 ? 3 : 2;\n");
            OUT("\treturn fx != fy;\n");
            OUT("}\n");
        }
        INDENT(-1);
        OUT("}\n");
    }
}

/* A REAL id is written as a realnumber or, as 1, an INTEGER literal (X.680 21.8). */
static int
ioc_real_or_int(const asn1p_value_t *v) {
    return v->type == ATV_REAL || v->type == ATV_INTEGER;
}

/*
 * The identifier of an object is UNIQUE (X.681 9.7), so two objects of a set
 * that give the same number as a base 10 value and as a base 2 value, two
 * values by X.680 21.3 NOTE, are valid. A REAL held as a C double has no base:
 * the table could not tell the two objects apart, the second could never be
 * selected. Without -fwide-types such a set is refused (REAL_t holds the
 * base, see asn1c_ioc_strict_compare_fn()).
 */
static int
ioc_check_real_id_bases(arg_t *arg, const asn1p_ioc_table_t *ioct,
                        const char *setname) {
    if(ioct->rows == 0) return 0;
    for(size_t cn = 0; cn < ioct->row[0]->columns; cn++) {
        if(!ioct->row[0]->column[cn].field->unique) continue;
        if(ioc_column_real(arg, ioct, cn) != (int)IOC_REAL_DOUBLE) continue;
        for(size_t a = 0; a < ioct->rows; a++) {
            const asn1p_expr_t *va = ioct->row[a]->column[cn].value;
            double da;
            int ba = 0;
            const char *why = "";
            if(!va || !va->value
               || !default_real_value_ex(va->value, &da, &ba, NULL, NULL, NULL, &why)
               || da == 0.0 || da != da || da - da != 0.0)
                continue;
            for(size_t b = a + 1; b < ioct->rows; b++) {
                const asn1p_expr_t *vb = ioct->row[b]->column[cn].value;
                double db;
                int bb = 0;
                if(!vb || !vb->value
                   || !default_real_value_ex(vb->value, &db, &bb, NULL, NULL,
                                             NULL, &why)
                   || da != db)
                    continue;
                if((ba == 2) == (bb == 2)) {
                    if(ba != 2 && ioc_real_or_int(va->value)
                       && ioc_real_or_int(vb->value)
                       && asn1p_value_compare(va->value, vb->value) != 0) {
                        /* the printer has one buffer: copy the first text */
                        char *ta = strdup(asn1f_printable_value(va->value));
                        FATAL("The object set %s has two objects whose "
                              "identifier %s is %s and %s: they are two base "
                              "10 values (X.680 21.3, 21.8), but without "
                              "-fwide-types a REAL is a C double that holds "
                              "both as one number, so the second object "
                              "could never be selected; use -fwide-types",
                              setname,
                              ioct->row[0]->column[cn].field->Identifier,
                              ta ? ta : "?",
                              asn1f_printable_value(vb->value));
                        free(ta);
                    }
                    if(ba != 2 && ioc_real_or_int(va->value)
                       && ioc_real_or_int(vb->value)
                       && asn1p_value_compare(va->value, vb->value) != 0)
                        return -1;
                    continue;
                }
                FATAL("The object set %s has two objects whose identifier "
                      "%s is the number %s, written as a base 2 value and "
                      "as a base 10 value: they are two values (X.680 "
                      "21.3 NOTE), but without -fwide-types a REAL is a C "
                      "double that has no base, so the second object could "
                      "never be selected; use -fwide-types",
                      setname, ioct->row[0]->column[cn].field->Identifier,
                      asn1f_printable_value(va->value));
                return -1;
            }
        }
    }
    return 0;
}

/*
 * The ids of two objects of a set are unambiguous (X.681 9.7). Values of a
 * SEQUENCE, SET, CHOICE, SEQUENCE OF or SET OF identifier field are equal
 * when their abstract values are (X.682 10.19 a), which the texts of
 * asn1c_value_xer_text() with the members in the order of the type, the
 * DEFAULT members filled in and the elements of a SET OF sorted show:
 * `{ y TRUE, x 1 }` and `{ x 1, y TRUE }` are one value of a SET. Two objects
 * that agree in everything else are one object (X.681 12.2) and are not
 * reported. A value that cannot be converted is left to emit_ioc_value().
 */
int
asn1c_ioc_check_composite_ids(arg_t *arg, asn1p_expr_t *objset) {
    static const asn1p_expr_t *checked[256];
    static size_t nchecked;
    const asn1p_ioc_table_t *ioct = objset->ioc_table;
    size_t i;

    if(!ioct || ioct->rows < 2) return 0;
    for(i = 0; i < nchecked; i++)
        if(checked[i] == objset) return 0;
    if(nchecked < sizeof(checked) / sizeof(checked[0]))
        checked[nchecked++] = objset;

    for(size_t cn = 0; cn < ioct->row[0]->columns; cn++) {
        char **text;
        int rc = 0;
        if(!ioct->row[0]->column[cn].field->unique) continue;
        if(!asn1c_ioc_column_composite(arg, ioct, cn)) continue;
        text = calloc(ioct->rows, sizeof(*text));
        if(!text) return -1;
        for(size_t rn = 0; rn < ioct->rows; rn++) {
            const struct asn1p_ioc_cell_s *c = &ioct->row[rn]->column[cn];
            const char *why = "";
            asn1p_expr_t *ft = TQ_FIRST(&(c->field->members));
            if(!c->value || c->value->meta_type != AMT_VALUE
               || !c->value->value || !ft)
                continue;
            text[rn] = asn1c_value_xer_text(arg, c->value, ft, c->value->value,
                                            ASN1C_XT_CANONICAL
                                            | ASN1C_XT_MARK_BASE2, &why);
        }
        for(size_t a = 0; a < ioct->rows && !rc; a++) {
            if(!text[a]) continue;
            for(size_t b = a + 1; b < ioct->rows && !rc; b++) {
                int same_rest = 1;
                if(!text[b]) continue;
                /*
                 * a base 2 and a base 10 value of one number in a REAL
                 * member are two values (X.680 21.3 NOTE, 21.5 NOTE 1): the
                 * text of the base 2 value has its mark and content octets
                 */
                if(strcmp(text[a], text[b])) continue;
                for(size_t k = 0; k < ioct->row[a]->columns && same_rest; k++) {
                    const asn1p_expr_t *va, *vb;
                    if(k == cn) continue;
                    va = ioct->row[a]->column[k].value;
                    vb = ioct->row[b]->column[k].value;
                    if(!va != !vb || (va && asn1p_expr_compare(va, vb)))
                        same_rest = 0;
                }
                if(same_rest) continue;
                FATAL("Information object set %s at line %d has two "
                      "different objects with the value %s in the "
                      "identifier field %s: they are one value of the type "
                      "(X.682 10.19 a), and a value of an identifier field "
                      "shall be unambiguous within an information object "
                      "set (X.681 9.7)",
                      objset->Identifier, objset->_lineno,
                      asn1f_printable_value(
                          ioct->row[a]->column[cn].value->value),
                      ioct->row[0]->column[cn].field->Identifier);
                rc = -1;
            }
        }
        for(size_t rn = 0; rn < ioct->rows; rn++) free(text[rn]);
        free(text);
        if(rc) return rc;
    }
    return 0;
}

/*
 * The descriptor with which a float of a table is compared, once in a file: the
 * component may be of a type written in place, whose descriptor is not yet
 * declared.
 */
static void
ioc_emit_float_desc(arg_t *arg, const asn1p_ioc_table_t *ioct) {
    out_chunk_t *chunk;
    int used = 0;
    for(size_t rn = 0; rn < ioct->rows && !used; rn++)
        for(size_t cn = 0; cn < ioct->row[rn]->columns; cn++)
            used |= ioc_value_repr(arg, &ioct->row[rn]->column[cn])
                    == IOC_AS_FLOAT;
    if(!used) return;
    TQ_FOR(chunk, &(arg->target->destination[OT_IOC_TABLES].chunks), next) {
        if(chunk->buf && strstr(chunk->buf, " asn_DEF_IOS_float = {")) return;
    }
    OUT("static const asn_NativeReal_specifics_t asn_SPC_IOS_float = { sizeof(float) };\n");
    OUT("static asn_TYPE_descriptor_t asn_DEF_IOS_float = {\n");
    OUT("\t\"REAL\", \"REAL\", &asn_OP_NativeReal,\n");
    OUT("\t0, 0, 0, 0, { 0, 0, 0, 0, 0, 0 }, 0, 0, &asn_SPC_IOS_float\n");
    OUT("};\n");
}

int
emit_ioc_table(arg_t *arg, asn1p_expr_t *context, asn1c_ioc_table_and_objset_t ioc_tao) {
    size_t columns = 0;

    (void)context;
    GEN_INCLUDE_STD("asn_ioc");

    REDIR(OT_IOC_TABLES);

    /* a table written for a further constraint alone is still refused
     * where another one needs all of it */
    if(ioc_table_emitted(arg, ioc_tao)
       && (asn1c_ioc_further_only
           || asn1c_ioc_table_values_supported(arg, ioc_tao.ioct)))
        return 0;

    if(ioc_check_real_id_bases(arg, ioc_tao.ioct, MKID(ioc_tao.objset)))
        return -1;
    if(asn1c_ioc_check_composite_ids(arg, ioc_tao.objset))
        return -1;

    /* Emit values that are used in the Information Object Set table first */
    for(size_t rn = 0; rn < ioc_tao.ioct->rows; rn++) {
        asn1p_ioc_row_t *row = ioc_tao.ioct->row[rn];
        for(size_t cn = 0; cn < row->columns; cn++) {
            char vname[400];
            struct asn1p_ioc_cell_s held;
            if(emit_ioc_value(arg, ioc_cell_held(arg, &row->column[cn], &held),
                              vname, sizeof(vname))) {
                return -1;
            }
        }
    }

    if(ioc_tao.ioct->rows == 0)
        return 0;

    asn1c_gdef_object_types(arg, ioc_tao);

    char *table = ioc_table_name(ioc_tao.objset);
    if(!table) return -1;

    /*
     * A type written directly in an object (TYPE SEQUENCE {...}) gets its
     * descriptor emitted later in this file, as an inline member of the open
     * type's union: declare it before the table refers to it (static like
     * that descriptor, unless -fall-defs-global).
     */
    for(size_t rn = 0; rn < ioc_tao.ioct->rows; rn++) {
        asn1p_ioc_row_t *row = ioc_tao.ioct->row[rn];
        for(size_t cn = 0; cn < row->columns; cn++) {
            asn1p_expr_t *v = row->column[cn].value;
            if(v && (v->meta_type == AMT_TYPE
                     || v->meta_type == AMT_TYPEREF)) {
                int keep = v->meta_type == AMT_TYPE
                           && ioc_type_is_always_own(v)
                           && ioc_inline_type_owner(arg->asn, ioc_tao.ioct, cn,
                                                    &row->column[cn])
                                  == &row->column[cn];
                OUT("%s asn_TYPE_descriptor_t asn_DEF_%s_%d;\n",
                    (arg->flags & A1C_ALL_DEFS_GLOBAL) ? "extern" : "static",
                    MKID(v), v->_type_unique_index);
                ioc_defer(arg, table, cn, rn, 1,
                          keep ? IOC_REF_OWN_ONLY : 0);
            }
        }
    }

    /*
     * The values of a SEQUENCE, SET, CHOICE, SEQUENCE OF or SET OF field
     * written in the class are read with the descriptor of a component of
     * this file (declared here, defined with the type).
     */
    for(size_t cn = 0; cn < ioc_tao.ioct->row[0]->columns; cn++) {
        asn1p_expr_t *ft = TQ_FIRST(&(ioc_tao.ioct->row[0]->column[cn].field->members));
        char mdesc[300];
        ft = asn1c_inline_field_type(arg, ft);
        if(!asn1c_ioc_column_composite(arg, ioc_tao.ioct, cn) || !ft
           || ft->reference)
            continue;
        if(asn1c_class_field_member_desc(arg, arg->expr, ft, mdesc,
                                         sizeof(mdesc)))
            OUT("%s asn_TYPE_descriptor_t %s;\n",
                (arg->flags & A1C_ALL_DEFS_GLOBAL) ? "extern" : "static",
                mdesc);
    }

    int variants = ioc_table_variants(arg, ioc_tao.ioct);
    for(int variant = 0; variant < variants; variant++) {
        const char *suffix = ioc_suffixes[variant];
        columns = 0;
        ioc_variant = variant;
        /* Emit values that are used in the Information Object Set table first */
        for(size_t rn = 0; variant && rn < ioc_tao.ioct->rows; rn++) {
            asn1p_ioc_row_t *row = ioc_tao.ioct->row[rn];
            for(size_t cn = 0; cn < row->columns; cn++) {
                char vname[400];
                struct asn1p_ioc_cell_s held;
                if(emit_ioc_value(arg,
                                  ioc_cell_held(arg, &row->column[cn], &held),
                                  vname, sizeof(vname))) {
                    ioc_variant = 0;
                    return -1;
                }
            }
        }
        ioc_emit_float_desc(arg, ioc_tao.ioct);

        /* Emit the Information Object Set */
        OUT("static const asn_ioc_cell_t asn_IOS_%s_%d%s_rows[] = {\n",
            MKID(ioc_tao.objset), ioc_tao.objset->_type_unique_index, suffix);
        INDENT(+1);

        for(size_t rn = 0; rn < ioc_tao.ioct->rows; rn++) {
            asn1p_ioc_row_t *row = ioc_tao.ioct->row[rn];
            columns = columns ? columns : row->columns;
            if(columns != row->columns) {
                FATAL("Information Object Set %s row column mismatch on line %d",
                      ioc_tao.objset->Identifier, ioc_tao.objset->_lineno);
                ioc_variant = 0;
                return -1;
            }
            for(size_t cn = 0; cn < row->columns; cn++) {
                if(rn || cn) OUT(",\n");
                struct asn1p_ioc_cell_s held;
                emit_ioc_cell(arg, ioc_cell_held(arg, &row->column[cn], &held),
                              ioc_inline_type_owner(arg->asn, ioc_tao.ioct, cn,
                                                    &row->column[cn]),
                              table, cn, rn);
            }
        }
        OUT("\n");

        INDENT(-1);
        OUT("};\n");

        OUT("static const asn_ioc_set_t asn_IOS_%s_%d%s[] = {\n",
            MKID(ioc_tao.objset), ioc_tao.objset->_type_unique_index, suffix);
        INDENT(+1);
        OUT("{ %zu, %zu, asn_IOS_%s_%d%s_rows }\n", ioc_tao.ioct->rows, columns,
            MKID(ioc_tao.objset), ioc_tao.objset->_type_unique_index, suffix);
        INDENT(-1);
        OUT("};\n");
        emit_real_same_functions(arg, ioc_tao, columns);
    }
    ioc_variant = 0;

    free(table);
    return 0;
}

