#ifndef	ASN1FIX_OBJFIELD_H
#define	ASN1FIX_OBJFIELD_H

/* "obj.&Type" (X.681 15.1) in arg->expr; see asn1fix_objfield.c. */
int asn1f_fix_object_field_type(arg_t *arg);

/*
 * The same for one type which a lookup in mod has found, which may not have
 * been visited yet. 0 also for any other type.
 */
int asn1f_resolve_object_field_of(const arg_t *arg, asn1p_module_t *mod,
		asn1p_expr_t *type);

/* ValueFromObject (X.681 15.1), "obj.&value". */
int asn1f_is_object_field_value(const asn1p_ref_t *ref);
asn1p_expr_t *asn1f_object_field_value(arg_t *arg, asn1p_expr_t *actuals,
		const asn1p_ref_t *ref);

/* The object or object set which "name.&..." takes from (X.681 15.4) */
asn1p_expr_t *asn1f_path_source(arg_t *arg, const asn1p_ref_t *ref,
		asn1p_expr_t *actuals, int at, asn1p_module_t **mod);

/* Whether expr is a reference "obj.&Type", not yet replaced */
int asn1f_is_object_field_type(const asn1p_expr_t *expr);

/* A warning for "S.&Type" of an object set S. */
int asn1f_warn_object_set_type(arg_t *arg);

/* Table constraints: the type (X.682 10.1), the class of the set (10.4) */
int asn1f_check_table_type(arg_t *arg);
int asn1f_check_table_set(arg_t *arg);

/* An actual put into the text of a body is named where that reads otherwise */
char *asn1f_hide_actual(arg_t *arg, const char *text, asn1p_module_t *writer,
		const asn1p_module_t *reader, int tagged);
void asn1f_unmark_dummies(asn1p_expr_t *expr);
char *asn1f_shown_name(const char *name);
int asn1f_unhide_actuals(arg_t *arg, asn1p_expr_t *expr, asn1p_module_t *body);

/* The actual parameters keep the module defaults of where they are written */
void asn1f_keep_actual_defaults(arg_t *arg, asn1p_expr_t *pspecs,
		const asn1p_module_t *tmpl);

#endif	/* ASN1FIX_OBJFIELD_H */
