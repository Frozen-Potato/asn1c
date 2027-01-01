/*
 * This header exports fixer procedures that are common enough to be used
 * in other modules.
 */
#ifndef	ASN1FIX_EXPORT_H
#define	ASN1FIX_EXPORT_H

#include "asn1fix_tags.h"

struct asn1_namespace_s;   /* Forward declaration. */

int asn1f_is_class_assignment(const asn1p_expr_t *);

void asn1f_use_standard_namespaces(asn1p_t *asn);

/*
 * Lookup the module by its oid. oid is mandatory.
 */
asn1p_module_t *asn1f_lookup_module_ex(asn1p_t *asn, const char *module_name,
                                       const asn1p_oid_t *oid);

/*
 * Create a human-readable representation of a reference and value.
 */
char const *asn1f_printable_reference(const asn1p_ref_t *ref);
char const *asn1f_printable_value(asn1p_value_t *value);

/*
 *  Exportable version of an asn1f_lookup_symbol().
 */
asn1p_expr_t *asn1f_lookup_symbol_ex(
		asn1p_t *asn,
		struct asn1_namespace_s *ns,
		asn1p_expr_t *expr,
		const asn1p_ref_t *ref);

/*
 *  Exportable version of an asn1f_class_access().
 */
/*
 * The associated table of `set` with the columns `names` ("&o.&x") that the
 * class of `ref` leads to, as a new object set; NULL after an error message.
 */
asn1p_expr_t *asn1f_path_set_ex(asn1p_t *asn, asn1p_expr_t *set,
		const asn1p_ref_t *ref, const char **names, size_t count);

asn1p_expr_t *asn1f_class_access_ex(asn1p_t *asn, asn1p_module_t *mod,
                                    struct asn1_namespace_s *ns,
                                    asn1p_expr_t *expr,
                                    asn1p_expr_t *rhs_rspecs,
                                    const asn1p_ref_t *);

/*
 * Exportable version of asn1f_find_terminal_type().
 */
asn1p_expr_t *asn1f_find_terminal_type_ex(asn1p_t *asn,
                                          struct asn1_namespace_s *ns,
                                          asn1p_expr_t *tc);

/*
 * The values of a fixed-type value set field in one object of the set: a
 * union, or NULL when the object has none (*any 0), when they cannot be told
 * (*any 1) or when the set is extensible, which permits others (*any 2).
 */
struct asn1p_ioc_cell_s;
asn1p_constraint_t *asn1f_row_value_set(asn1p_t *asn, asn1p_expr_t *set,
		struct asn1p_ioc_cell_s *cell, int *any);

/*
 * The values which the field of the type of expr, "CLASS.&field", has in the
 * objects of the closed set of its table constraint, as a union; NULL where
 * there is none or they are not known. set_name gets the name of the set.
 */
struct arg_s;
asn1p_constraint_t *asn1f_table_values(struct arg_s *arg, asn1p_expr_t *expr,
                                       const char **set_name);

/*
 * The text of a CharacterStringList (X.680 41.8) for a value of the string
 * type etype, or NULL when it is not one or not known.
 */
asn1p_value_t *asn1f_charlist_value(asn1p_t *asn, struct asn1_namespace_s *ns,
		asn1p_module_t *mod, asn1p_expr_t *expr, const asn1p_value_t *v,
		asn1p_expr_type_e etype);

/*
 * Replace a CharacterStringList DEFAULT of a character string member by the
 * quoted string of the same text (1: replaced).
 */
int asn1f_default_charlist_to_string(asn1p_t *asn, struct asn1_namespace_s *ns,
                                     asn1p_module_t *mod, asn1p_expr_t *expr);

/*
 * Whether two objects give the field the same value.
 */
int asn1f_ioc_values_same_ex(asn1p_t *asn, asn1p_module_t *mod,
	asn1p_expr_t *field, asn1p_expr_t *a, asn1p_expr_t *b);

/*
 * Exportable version of asn1f_fix_dereference_values();
 */
int asn1f_fix_dereference_values_ex(asn1p_t *asn, asn1p_module_t *mod,
	asn1p_expr_t *expr);

/*
 * Exportable version of asn1f_find_ancestor_type_with_PER_constraint().
 */
asn1p_expr_t *asn1f_find_ancestor_type_with_PER_constraint_ex(asn1p_t *asn,
	asn1p_expr_t *expr);

/*
 * The associated type (X.680 36.5, 37.5, 44.5) whose components the inner
 * constraints of EXTERNAL, EMBEDDED PDV or CHARACTER STRING name, else NULL.
 */
asn1p_expr_t *asn1f_associated_type(asn1p_module_t *mod,
	asn1p_expr_t *terminal);
asn1p_constraint_t *asn1f_resolve_associated(asn1p_t *asn,
	struct asn1_namespace_s *ns, asn1p_expr_t *expr, asn1p_expr_t *assoc,
	const asn1p_constraint_t *ct);

/*
 * The components of a SEQUENCE, SET or CHOICE as the inner subtyping sees
 * them (X.680 51.8): the members of a [[ ]] group in place of the group.
 * `flags` gets ASN1F_INNER_* (the component may be constrained to be absent:
 * marked OPTIONAL, 51.8.10.1; has a DEFAULT; is in a [[ ]] group), `index`
 * the position. NULL if there is none.
 */
#define	ASN1F_INNER_OPTIONAL	1
#define	ASN1F_INNER_DEFAULT	2
#define	ASN1F_INNER_GROUP	4
#define	ASN1F_INNER_MARKED	8	/* marked OPTIONAL itself */
/*
 * Constraints of an inner type of string type `type`, whose own constraints are
 * `parent`: "MIN<.." and "..<MAX" in FROM are written as the characters next
 * to the parent's ends (X.680 51.4.4).
 */
int asn1f_close_open_ends(asn1p_constraint_t *ct, asn1p_constraint_t *parent,
			  asn1p_expr_type_e type);

asn1p_expr_t *asn1f_inner_component_at(asn1p_expr_t *terminal, int index,
				       int *flags);
asn1p_expr_t *asn1f_inner_component(asn1p_expr_t *terminal, const char *name,
				    int *flags, int *index);

/*
 * The time types of X.680 clause 38 (asn1fix_time.c).
 */
#include "../skeletons/asn_time_parse.h"

/* DURATION-EQUIVALENT, indexed as in asn_time_part_test(). */
typedef struct asn1f_duration_s {
    int presence[10];
    asn1p_constraint_t *value[10];
} asn1f_duration_t;
const char *asn1f_duration_fields(const asn1p_constraint_t *, int fraction,
                                 asn1f_duration_t *);
int asn1f_recurrence_range(const asn1p_constraint_t *);
const char *asn1f_time_decimal(asn1c_integer_t value);

/* The kind of a time type, or -1 for any other type. */
int asn1f_time_kind(asn1p_expr_type_e etype);
/* The SETTINGS of the definition of DATE, TIME-OF-DAY, DATE-TIME or DURATION
 * (X.680 38.4), NULL for any other type */
const char *asn1f_time_type_settings(asn1p_expr_type_e etype);
/*
 * The canonical notation of a value of the type, to be freed by the caller,
 * or NULL when `v` is not the notation of a value of it.
 */
char *asn1f_time_canon(asn_time_kind_e kind, const asn1p_value_t *v);
/*
 * Whether the value written `canon` is in the subtype: 1, 0, or -1 when that
 * is not known (`upper`: an extensible part admits everything).
 */
int asn1f_time_in_subtype(const asn1p_constraint_t *ct, asn_time_kind_e kind,
                          const char *canon, int upper);
/*
 * Is `expr`, a type of the standard module `mod`, one that no module of the
 * user imports? Such types are neither visible nor generated.
 */
int asn1f_standard_type_unused(asn1p_t *asn, asn1p_module_t *mod,
                               const asn1p_expr_t *expr);
void asn1f_mark_unused_standard_types(asn1p_t *asn);
/* A [[ ]] extension addition group, before and after the compiler names it */
int asn1f_is_ext_group(const asn1p_expr_t *v);

#endif	/* ASN1FIX_EXPORT_H */
