#ifndef	ASN1_COMPILER_MISC_H
#define	ASN1_COMPILER_MISC_H

/*
 * Make the target language identifier out of one or more names.
 * The function will concatenate the names and replace unsafe characters
 * with safe ones.
 */
enum ami_flags_e {
	AMI_MASK_ONLY_SPACES	= 1,	/* Mask only spaces, everything else's safe */
	AMI_CHECK_RESERVED	= 2,	/* Check against reserved keywords */
	AMI_NODELIMITER       = 4,	/* Do not put delimiter, just concatenate */
	AMI_USE_PREFIX        = 8,	/* Use Prefix when generating identifier */
};
const char *asn1c_make_identifier(enum ami_flags_e, asn1p_expr_t *expr, ...);

/*
 * Return the type name of the specified expression.
 * The returned string is a pointer to a statically allocated buffer which is
 * going to be clobbered by the subsequent invocation of this function.
 */
enum tnfmt {
	TNF_UNMODIFIED	= 0x10,	/* Return unmodified type name */
	TNF_INCLUDE	= 0x20,	/* Format for #include <> */
	TNF_CTYPE	= 0x30,	/* Format as normal C-ish type (append "_t") */
	TNF_CONSTYPE = 0x40, /* Replace unsafe characters with _ */
	TNF_SAFE	= 0x50, /* Replace unsafe characters with _ */
	TNF_RSAFE	= 0x60,	/* Recursion-safe C type format */
};
/*
 * The actual parameters of the reference whose #include is being made (they
 * are hidden from the reference meanwhile), so that the include of an
 * instance of a parameterized type whose name clashes can name its module.
 */
extern asn1p_expr_t *asn1c_include_pspecs;
/* The parameterized type that the instance inst is a specialization of */
asn1p_expr_t *asn1c_instance_template(arg_t *arg, const asn1p_expr_t *inst);
const char *asn1c_type_name(arg_t *arg, asn1p_expr_t *expr, enum tnfmt _format);
/*
 * A BIT STRING type written with a NamedBitList ({ a(0), b(3) }): its
 * trailing 0 bits are not significant (X.680 22.7). Its C descriptor is
 * asn_DEF_BIT_STRING_named / asn_SPC_BIT_STRING_named_specs.
 */
int asn1c_bit_string_has_named_bits(const asn1p_expr_t *expr);
/* An open type without a component relation: OPEN_TYPE_raw_t */
int asn1c_is_open_value(arg_t *arg, asn1p_expr_t *expr);
int asn1c_is_open_value_type(arg_t *arg, asn1p_expr_t *expr);

/* asn1c_type_name(TNF_SAFE) for the asn_DEF_<name> of a member or object
 * type: "BIT_STRING_named" for an inline BIT STRING with named bits. */
const char *asn1c_type_name_def(arg_t *arg, asn1p_expr_t *expr);

/*
 * Check whether the specified INTEGER or ENUMERATED type can be represented
 * using the generic 'long' type.
 * Return values:
 * 	FL_NOTFIT:	No, it cannot be represented using long.
 * 	FL_FITS_SIGNED:	It can be represented using signed long.
 * 	FL_FITS_UNSIGN:	It can be represented using unsigned long.
 * 	FL_PRESUMED:	Probably can't, but -fwide-types is not in effect.
 */
enum asn1c_fitslong_e {
	FL_NOTFIT,
	FL_FITS_SIGNED,
	FL_FITS_UNSIGN,
	FL_PRESUMED,
};
enum asn1c_fitslong_e asn1c_type_fits_long(arg_t *arg, asn1p_expr_t *expr);
asn1p_expr_t *asn1c_class_field_type(arg_t *arg, asn1p_expr_t *expr);

/*
 * 1 iff the C generator emits default_value_cmp/default_value_set for the
 * member's DEFAULT (shared by asn1c_C.c and the Go backend pre-flight). Else 0
 * and *why (optional) names the reason. Needs arg->asn and arg->ns only.
 */
int asn1c_default_callbacks_supported(arg_t *arg, asn1p_expr_t *expr, const char **why);

/*
 * The XER text (without the enclosing element) of the value `dv` of the type
 * `te`, as the generated default callbacks decode it; malloc()ed, or NULL
 * with *why set. `ctx` names the value for the messages and resolves value
 * references. With `canonical` a SET OF has its elements sorted (equal
 * abstract values give equal texts). With ASN1C_XT_MARK_BASE2 a REAL written
 * { mantissa M, base 2, exponent E } carries a mark and its content octets
 * (the table of a composite identifier, see REAL.c, asn_xer_mark_base_ctx);
 * that needs -fwide-types, where the REAL is a REAL_t.
 */
#define ASN1C_XT_CANONICAL 1
#define ASN1C_XT_MARK_BASE2 2
char *asn1c_value_xer_text(arg_t *arg, asn1p_expr_t *ctx, asn1p_expr_t *te,
                           const asn1p_value_t *dv, int canonical,
                           const char **why);

/*
 * The XER body of the single value `v` of a constraint of the type of
 * arg->expr (X.680 51.2), for a check by DER octets. NULL with *why where
 * the value cannot be written or the octets do not tell the values apart.
 */
/* the last value holds a local time which a comparison cannot tell from UTC */
extern int asn1c_local_time_inside;
char *asn1c_single_value_xer(arg_t *arg, const asn1p_value_t *v,
                             asn1p_module_t *writer, const char **why);

/*
 * The stored form of a BIT STRING / OBJECT IDENTIFIER / RELATIVE-OID DEFAULT
 * (what default_value_set installs), for the Go backend's constants. Each
 * returns 1 and a malloc'ed result, or 0 with *why. Only after
 * asn1c_default_callbacks_supported() said yes.
 */
int asn1c_default_bit_string(arg_t *arg, asn1p_expr_t *expr, uint8_t **buf, int *bits, const char **why);
int asn1c_default_oid_arcs(arg_t *arg, asn1p_expr_t *expr, uint32_t **arcs, size_t *n, const char **why);
int asn1c_oid_value_arcs(arg_t *arg, asn1p_expr_t *expr, int relative, uint32_t **arcs, size_t *n, const char **why);
int asn1c_oid_arcs_of(arg_t *arg, asn1p_expr_t *ctx, const asn1p_value_t *v, uint32_t **arcs, size_t *n);

enum asn1c_fitsfloat_e {
    RL_NOTFIT,
    RL_FITS_FLOAT32,
    RL_FITS_DOUBLE64
};
enum asn1c_fitsfloat_e asn1c_REAL_storage(arg_t *arg, asn1p_expr_t *expr);
const char *asn1c_prefix(void);

#define ASN1C_AT_MAXLINKS 32
typedef struct {
    asn1p_expr_t *target;      /* the type that has the identifier */
    asn1p_expr_t *links[ASN1C_AT_MAXLINKS]; /* the types between the
        open type member and target, innermost first: [[ ]] groups, SET OF /
        SEQUENCE OF, CHOICE included (each has a back-pointer _asn_outer) */
    size_t nlinks;
    size_t first;      /* 1: the open type is the element of the list links[0],
                        * and the selector gets the structure of links[1] */
    int lenient;       /* "@x" taken as "@.x" (not in the outermost type) */
    const char *id;    /* the first identifier of the path (not terminated) */
    size_t idlen;
} asn1c_at_res_t;

/*
 * X.682 10.10: resolve the AtNotation text "at" ("@x", "@.x", "@..x", ...)
 * of the open type member om. 0: resolved; 1: resolved with a warning in msg
 * (lenient); -1: error, msg has the reason. 0 with r->target NULL: no
 * relation to resolve (an open type directly in a CHOICE: old behaviour).
 */
int asn1c_at_resolve(const asn1p_expr_t *open_member, const char *at,
                     asn1c_at_res_t *r, char *msg, size_t msg_size);
int asn1c_at_is_group(const asn1p_expr_t *e);

/*
 * X.682 10.7: ComponentRelationConstraint has one AtNotation or more. The
 * number of them in "crc" (0 when it is no component relation), and the text
 * of one of them (NULL past the last).
 */
size_t asn1c_relation_keys(const asn1p_constraint_t *crc);
const char *asn1c_relation_at(const asn1p_constraint_t *crc, size_t k);

/*
 * The value "v" of the type T is "#define T_v". Return "_" to be written
 * after v when T_v is the name of the type itself (the value "t") or of its
 * constraint function (the value "constraint"), else "". `flags` are the
 * compiler flags.
 */
const char *asn1c_value_name_tail(const char *value, const asn1p_expr_t *type,
				  unsigned flags);

/*
 * The number in the name of a static helper of `expr` that only the number
 * tells apart (check_permitted_alphabet_<n>, asn_DFL_<n>_set, ...); `kind`
 * and `k` say which helper of that name family it is.
 */
int asn1c_static_index(const arg_t *arg, const asn1p_expr_t *expr,
		       const char *kind, int k);

#endif	/* ASN1_COMPILER_MISC_H */
