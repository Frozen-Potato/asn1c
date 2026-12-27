#ifndef	ASN1_COMPILER_NAMING_H
#define	ASN1_COMPILER_NAMING_H


/*
 * A member or a field name.
 */
struct c_names {
    struct {
        const char *asn_name;       /* "T-Rex" */
        const char *part_name;      /* "T_Rex" */
        const char *base_name;      /* "T_Rex" */
        const char *c_name;         /* "T_Rex_t" */
        const char *constrained_c_name; /* "long" */
    } type;
    const char *asn_name;      /* "foo" */
    const char *part_name;     /* "foo", "signed" */
    const char *base_name;     /* "foo" if not, "parent_foo" if compound */
    const char *short_name;    /* "foo_t", "e_foo" */
    const char *full_name;     /* "struct foo", "enum foo" */
    const char *as_member;     /* "foo" (not compounded) */
    const char *presence_enum; /* "enum foo_PR" */
    const char *presence_name; /* "foo_PR" */
    const char *members_enum;  /* "enum foo" */
    const char *members_name;  /* "e_foo" */
    const char *compound_name; /* always contain "parent_foo" */
};

struct c_names c_name(arg_t *);
struct c_names c_type_names(arg_t *); /* does not register names */
struct c_names c_expr_name(arg_t *, asn1p_expr_t *);
const char *c_member_name(arg_t *, asn1p_expr_t *);     /* %s_%s */
const char *c_presence_name(arg_t *, asn1p_expr_t *);   /* %s_PR_%s */
const char *c_presence_unknown_name(arg_t *);   /* %s_PR_unknown */

const char *c_names_format(struct c_names); /* For debugging */

/* asn1c_C.c: a BIT STRING written in a member needs a descriptor of its own */
int asn1c_inline_named_bits_padded(arg_t *arg, asn1p_expr_t *expr);
/* A REAL held as a float or double whose values are of base 10 only, and one
 * written in place that needs a descriptor of its own for it (asn1c_C.c). */
int asn1c_real_base10(arg_t *arg, asn1p_expr_t *expr);
int asn1c_inline_real_base(arg_t *arg, asn1p_expr_t *expr);
/* Mark the REAL components whose base a type that holds them fixes. */
void asn1c_mark_outer_real_base(arg_t *arg, asn1p_expr_t *expr, int pass);
/* Does this type, written in place, get a type descriptor of its own? */
int asn1c_type_has_inline_desc(arg_t *arg, asn1p_expr_t *expr);

/*
 * The C name of the macro of the value arg->expr of the type `type`.
 */
const char *c_value_macro_name(arg_t *arg, asn1p_expr_t *type);
/* The name given to the macro of `value`, NULL if none was: for the Go
 * backend, which runs after the C code is written. */
const char *c_value_macro_name_of(const asn1p_expr_t *value);
int c_value_macro_is_bare(arg_t *arg, asn1p_expr_t *type);

/*
 * Returns 0 if no C name clashes have been encountered.
 * Returns 1 if C name clashes have been encountered.
 * Prints out the clashing items and suggests -fcompound-names.
 */
int c_name_clash(arg_t *arg);

void c_name_clash_finder_init(void);

void c_name_clash_finder_destroy(void);

/*
 * Name an alternative of an open type as with -fcompound-names if its C type
 * name is taken; asn1c_compound_alts() and _drop() end that for those added
 * since a point, before they are freed.
 */
void asn1c_name_as_compound(arg_t *arg, asn1p_expr_t *alt);
size_t asn1c_compound_alts(void);
void asn1c_compound_alts_drop(size_t count);

#endif	/* ASN1_COMPILER_NAMING_H */
