#ifndef	ASN1FIX_CLASS_WITH_SYNTAX_H
#define	ASN1FIX_CLASS_WITH_SYNTAX_H

/*
 * Parse class objects
 */
int asn1f_check_class_object(arg_t *arg);
int asn1f_parse_class_object(arg_t *arg);

/*
 * While above 0, a type written in an object is left as written by
 * asn1f_parse_class_object(), without the fixing steps (asn1fix_objfield.c).
 */
extern int asn1f_cells_as_written;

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

/* The objects which "obj.&o", "Set.&Os" lead to (X.681 15) */
asn1p_ioc_table_t *asn1f_linked_objects(arg_t *arg, asn1p_expr_t *set,
		const asn1p_ref_t *ref, asn1p_expr_t *source,
		asn1p_expr_t *actuals, size_t end, int line,
		asn1p_expr_t **cls);

/* The class of the link field "name" of the class eclass, or NULL */
asn1p_expr_t *asn1f_link_class(arg_t *arg, asn1p_expr_t *eclass,
		const char *name, asn1p_expr_t **field);

/* The objects in the link field "name" of one row (X.681 13.4) */
asn1p_ioc_table_t *asn1f_row_link_table(arg_t *arg, asn1p_expr_t *set,
		asn1p_expr_t *eclass, asn1p_ioc_row_t *row, const char *name,
		int line, asn1p_expr_t **cls);

/* Make the object set expressions of table constraints into sets. */
int asn1f_hoist_table_object_sets(arg_t *arg);
int asn1f_resolve_parameterized_sets(arg_t *arg);

/* The same for a specialization of a parameterized type. */
int asn1f_hoist_pspec(arg_t *arg, asn1p_expr_t *orig, asn1p_expr_t *clone,
                      asn1p_expr_t *rhs_pspecs);

/* The number an actual value reference of a parameterized type stands for. */
asn1p_value_t *asn1f_actual_number(arg_t *arg, asn1p_expr_t *tmpl,
		const struct asn1p_param_s *p, const asn1p_value_t *v,
		asn1p_module_t *writer, const asn1p_expr_t *pspecs);
void asn1f_number_valueset(arg_t *arg, asn1p_expr_t *tmpl,
        const struct asn1p_param_s *p, const asn1p_expr_t *pspecs,
        asn1p_constraint_t *ct);

void asn1f_strip_body_marks(asn1p_t *asn);

/* Where names in a parameterized object or value are no dummy references. */
uint8_t *asn1f_template_identifiers(arg_t *arg, asn1p_expr_t *tmpl,
        const char *text, size_t len, asn1p_module_t *there, char **marks);

/* Whether two objects give the field the same value. */
int asn1f_unique_values_same(arg_t *arg, asn1p_expr_t *field, asn1p_expr_t *a,
                             asn1p_expr_t *b);

/* Non-zero when v, a value of the type, is surely none of the union */
int asn1f_value_is_none_of(arg_t *arg, asn1p_expr_t *type,
                           const asn1p_value_t *v,
                           const asn1p_constraint_t *values, int all);

/* The names of parameterized definitions are their module's (X.680 14.4) */
int asn1f_check_body_names(arg_t *arg);
int asn1f_all_modules_there(arg_t *arg);
int asn1f_tell_held_names(arg_t *arg, int refused_already);
asn1p_expr_t *_asn1f_symbol_class(arg_t *arg, asn1p_expr_t *sym);

/* Warns of names which an instance takes from the module using def */
void asn1f_tell_body_names(arg_t *arg, asn1p_expr_t *def,
                           asn1p_module_t *there);

#endif	/* ASN1FIX_CLASS_WITH_SYNTAX_H */
