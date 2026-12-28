#ifndef	ASN1FIX_CONSTRUCTED_H
#define	ASN1FIX_CONSTRUCTED_H

/*
 * Pull in COMPONENTS OF.
 */
int asn1f_pull_components_of(arg_t *);

/*
 * The identifiers of components, COMPONENTS OF and [[ ]] groups included,
 * are distinct.
 */
int asn1f_check_constr_identifiers(arg_t *);

/*
 * Fix extensions in constructed types.
 */
int asn1f_fix_constr_ext(arg_t *);

/*
 * Fix tagging in constructed types.
 */
int asn1f_fix_constr_tag(arg_t *, int fix_top_level);

/*
 * Check distinctive tagging in constructed types.
 */
int asn1f_check_constr_tags_distinct(arg_t *);

/*
 * Perform automatic tagging.
 */
int asn1f_fix_constr_autotag(arg_t *);
/* Replaces a SelectionType by the type of the alternative (X.680 30) */
int asn1f_fix_selection(arg_t *arg);

int asn1f_is_ext_group(const asn1p_expr_t *);

#endif	/* ASN1FIX_CONSTRUCTED_H */
