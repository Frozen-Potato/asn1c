#ifndef	ASN1C_CONSTRAINT_H
#define	ASN1C_CONSTRAINT_H

#include "../skeletons/asn_time_parse.h"

int asn1c_emit_constraint_checking_code(arg_t *arg, int type_level);
/* type_level: 1 for <T>_constraint of a type, 0 for memb_<m>_constraint */

/*
 * Inner subtyping (asn1c_inner.c): check `ct` in place of the combined
 * constraints of arg->expr (NULL to stop), naming the tables with idx; call
 * the function fname before the check of the next emitted function.
 */
void asn1c_constraint_override(asn1p_constraint_t *ct, int idx);
/* Is a single value written, not one of SIZE or inner constraints? */
int asn1c_constraint_has_single_value(const asn1p_constraint_t *ct);
/* The type constraint of an open type (X.680 51.6), asn1c_inner.c */
int asn1c_has_contained(arg_t *arg, asn1p_expr_t *expr);
char *asn1c_contained_test(arg_t *arg, asn1p_expr_t *expr);
/* asn1f_same_type() with the view of the compiler (asn1c_C.c) */
int asn1c_same_type(arg_t *arg, asn1p_expr_t *a, asn1p_expr_t *b);
/* The type constraint of an open type beside a component relation */
char *asn1c_row_type_test(arg_t *arg, asn1p_expr_t *expr, asn1p_expr_t *alt,
		asn1p_expr_t *type, const char **unchecked);
char *asn1c_relation_type_cases(arg_t *arg, asn1p_expr_t *expr,
			const asn1p_ioc_table_t *ioct, size_t column);
/* Make the test, or none (NULL), in the next emitted function */
void asn1c_constraint_contained(const char *test);
/* List the single values of a type for random filling */
void asn1c_constraint_fill_values(arg_t *arg, asn1p_expr_type_e etype,
	const asn1p_constraint_t *ct);

void asn1c_constraint_inner_call(const char *fname);

/* A list type whose sizes have exclusions, and the check of them (and the
 * lengths for random filling) in a function with sptr */
int asn1c_list_has_excluded_sizes(arg_t *arg, asn1p_expr_t *expr);
void asn1c_emit_list_size_check(arg_t *arg, asn1p_expr_t *expr);

/*
 * The check of the inner subtyping constraints (WITH COMPONENT(S)) that
 * `expr` writes: the name of the static function emitted, NULL if none. With
 * `base` it also calls the function `base` of the skeletons after them.
 */
const char *asn1c_inner_emit(arg_t *arg, asn1p_expr_t *expr, const char *base);
/*
 * The function of the checks of the inner constraints (without the checks of
 * the skeletons) that was emitted for `expr` in the output of `arg`, for the
 * descriptor of the type to name; NULL if there is none. The _fill variant
 * emits them for a type with no constraint of its own (Alias ::= Parent).
 */
const char *asn1c_inner_name(arg_t *arg, const asn1p_expr_t *expr);
/* The values of ct as C literals of their XER documents */
void asn1c_single_value_literals(arg_t *arg, asn1p_expr_t *memb,
			const asn1p_constraint_t *ct, char ***list,
			size_t *count);
void asn1c_size_from_literals(arg_t *arg, asn1p_expr_t *memb,
		const asn1p_constraint_t *ct, char ***list, size_t *count);

/* "static int name(td, sptr, ctfailcb, app_key)": the constraint ct on a
 * value of the type of comp */
int asn1c_emit_value_check(arg_t *arg, asn1p_expr_t *comp,
			   asn1p_constraint_t *ct, const char *name);

const char *asn1c_inner_emit_fill(arg_t *arg, asn1p_expr_t *expr);

/*
 * The PER row and the OER form that the visible SETTINGS of a TIME subtype
 * select (X.691 32.1.2, X.696 29.1); NULL for the type without constraints.
 */
void asn1c_time_rows(const asn1p_constraint_t *ct, asn_time_rowsel_t *sel);

#endif	/* ASN1C_CONSTRAINT_H */
