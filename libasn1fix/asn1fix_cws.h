#ifndef	ASN1FIX_CLASS_WITH_SYNTAX_H
#define	ASN1FIX_CLASS_WITH_SYNTAX_H

/*
 * Parse class objects
 */
int asn1f_check_class_object(arg_t *arg);
int asn1f_parse_class_object(arg_t *arg);

/*
 * Is the constraint ct of arg->expr the ObjectSetSpec of an information
 * object set that uses set arithmetic, parentheses or references (it is then
 * evaluated by asn1f_parse_class_object() on the unresolved tree).
 */
int asn1f_object_set_is_arithmetic(arg_t *arg, const asn1p_constraint_t *ct);

/*
 * 1 when the reference names an information object set, 2 an information
 * object (parameterized or not), 0 otherwise; nothing is instantiated.
 */
int asn1f_ref_names_object_or_set(arg_t *arg, const asn1p_ref_t *ref);

/* Make the object set expressions of table constraints into sets. */
int asn1f_hoist_table_object_sets(arg_t *arg);
int asn1f_resolve_parameterized_sets(arg_t *arg);

/* The same for a specialization of a parameterized type. */
int asn1f_hoist_pspec(arg_t *arg, asn1p_expr_t *orig, asn1p_expr_t *clone,
                      asn1p_expr_t *rhs_pspecs);

#endif	/* ASN1FIX_CLASS_WITH_SYNTAX_H */
