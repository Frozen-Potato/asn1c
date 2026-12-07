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
const char *asn1c_type_name(arg_t *arg, asn1p_expr_t *expr, enum tnfmt _format);
/*
 * A BIT STRING type written with a NamedBitList ({ a(0), b(3) }): its
 * trailing 0 bits are not significant (X.680 22.7). Its C descriptor is
 * asn_DEF_BIT_STRING_named / asn_SPC_BIT_STRING_named_specs.
 */
int asn1c_bit_string_has_named_bits(const asn1p_expr_t *expr);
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

/*
 * 1 iff the C generator emits default_value_cmp/default_value_set for the
 * member's DEFAULT (shared by asn1c_C.c and the Go backend pre-flight). Else 0
 * and *why (optional) names the reason. Needs arg->asn and arg->ns only.
 */
int asn1c_default_callbacks_supported(arg_t *arg, asn1p_expr_t *expr, const char **why);

/*
 * The stored form of a BIT STRING / OBJECT IDENTIFIER / RELATIVE-OID DEFAULT
 * (what default_value_set installs), for the Go backend's constants. Each
 * returns 1 and a malloc'ed result, or 0 with *why. Only after
 * asn1c_default_callbacks_supported() said yes.
 */
int asn1c_default_bit_string(arg_t *arg, asn1p_expr_t *expr, uint8_t **buf, int *bits, const char **why);
int asn1c_default_oid_arcs(arg_t *arg, asn1p_expr_t *expr, uint32_t **arcs, size_t *n, const char **why);
int asn1c_oid_value_arcs(arg_t *arg, asn1p_expr_t *expr, int relative, uint32_t **arcs, size_t *n, const char **why);

enum asn1c_fitsfloat_e {
    RL_NOTFIT,
    RL_FITS_FLOAT32,
    RL_FITS_DOUBLE64
};
enum asn1c_fitsfloat_e asn1c_REAL_fits(arg_t *arg, asn1p_expr_t *expr);
const char *asn1c_prefix(void);

/*
 * X.682 10.10 a): "at" is the text of a component relation constraint
 * ("@id", "@a.b"). 0: nothing to say. -1: the first identifier is a
 * component of both the outermost textually enclosing set, sequence or choice
 * type and of the nested SEQUENCE or SET that holds the open type: refused.
 * 1: only the holder has it (not a component of the outermost type, 10.9):
 * taken as "@.id", once per open type. *msg has the text for -1 and 1.
 */
int asn1c_at_outermost_check(const asn1p_expr_t *open_member, const char *at,
                             char *msg, size_t msg_size);

#endif	/* ASN1_COMPILER_MISC_H */
