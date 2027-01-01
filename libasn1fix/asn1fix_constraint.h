#ifndef	ASN1FIX_CONSTRAINT_H
#define	ASN1FIX_CONSTRAINT_H

/*
 * Resolve referenced values inside constraints.
 */
/* Is `v` written as the values of `etype` can be (arg->expr has the type) */
/* "Type : Value" (X.681 14.8) */
int asn1f_check_open_type_value(arg_t *arg, const asn1p_value_t *v,
				int lineno);

/* The value of such a notation against its type, in asn1fix.c */
int asn1f_check_typed_value(arg_t *arg, const asn1p_expr_t *type,
			    const asn1p_value_t *value, int lineno);

int asn1f_value_of_kind(arg_t *arg, asn1p_expr_type_e etype,
	const asn1p_value_t *v);
int asn1constraint_resolve(
    arg_t *arg, asn1p_constraint_t *ct,
    asn1p_expr_type_e topmost_parent_expression_type,
    enum asn1p_constraint_type_e effective_constraint_type);

/*
 * Keep a number given for a REAL type that is constrained to base 2 as the
 * base 2 value (X.680 21.8); see asn1fix_constraint.c.
 */
void asn1f_mark_real_base2(arg_t *arg, asn1p_module_t *mod,
    const asn1p_constraint_t *constraints, const asn1p_ref_t *ref,
    asn1p_value_t *value);

/* A NamedBitList excludes a contents constraint (X.682 11.3). */
int asn1constraint_check_named_bit_contents(arg_t *arg,
                                            const asn1p_constraint_t *ct);

/* Interpret a restricted CharacterStringList for subtype checking. */
int asn1f_charlist_string(arg_t *, const asn1p_value_t *, asn1p_expr_type_e,
                          asn1p_value_t *);
int asn1f_braced_mentions(const asn1p_value_t *, const char *);

/*
 * The number of a REAL value { mantissa M, base B, exponent E } (X.680 21.5,
 * kept as opaque text), M x B^E with base 2 or 10 and M not zero: 1 and the
 * double next to it in *out; for base 10 *text is its digits (malloc'ed) when
 * a double does not hold it, for base 2 *b2m and *b2e are its exact value
 * (always, both malloc'ed, *b2e the text of the integer, any length); 0 if
 * the text is not that notation; -1 if it cannot be judged.
 */
int asn1f_resolve_real_components(arg_t *, asn1p_value_t *);
int asn1f_real_mantissa_value(const asn1p_value_t *dv, double *out,
                              char **text, char **b2m, char **b2e);

/*
 * Collect all subtype constraints from all parents of this type and
 * the type itself, forming a full constraint structure.
 * Honors the constraints extensibility rules (46.8)
 * and does other useful transformations.
 */
int asn1constraint_pullup(arg_t *arg);

/* IMPORTS with a DefinedValue or a SelectionOption (X.680 13.9, 13.16 f) */
void asn1f_resolve_imports(arg_t *arg);
void asn1constraint_strip_extensions(arg_t *arg, asn1p_constraint_t *ct);

/*
 * Resolve and validate the inner subtyping constraints (X.680 51.8: WITH
 * COMPONENT, WITH COMPONENTS) of arg->expr, whose terminal type is given.
 * Call after the COMPONENTS OF of the terminal type are expanded.
 */
int asn1constraint_inner(arg_t *arg, asn1p_expr_t *terminal);

/* Validate OBJECT IDENTIFIER `{ ... }` arcs (X.680 32.3-32.7). */
int asn1f_check_oid_value(arg_t *arg, const asn1p_value_t *value, int lineno);
int asn1f_check_oid_value_who(arg_t *arg, const asn1p_value_t *value,
                              int lineno, const char *who_prefix);
/* FATAL for each number written in a set of an ENUMERATED type; -1 then */
int asn1f_check_enumerator_numbers(arg_t *arg, const asn1p_constraint_t *ct);

int asn1f_check_oid_constraints(arg_t *arg, const asn1p_constraint_t *ct);
int asn1f_check_roid_value(arg_t *arg, const asn1p_value_t *value, int lineno);
int asn1f_check_roid_value_who(arg_t *arg, const asn1p_value_t *value,
                               int lineno, const char *who_prefix);
int asn1f_check_roid_constraints(arg_t *arg, const asn1p_constraint_t *ct);
int asn1f_check_module_oid(arg_t *arg);

/* The exception specifications (X.680 53.4) */
int asn1f_check_exceptions(arg_t *arg);


#endif	/* ASN1FIX_CONSTRAINT_H */
