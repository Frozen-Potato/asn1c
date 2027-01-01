#ifndef	ASN1FIX_CLASS_H
#define	ASN1FIX_CLASS_H

/*
 * Fetch the element from the class-related stuff (thing) by its reference.
 */
asn1p_expr_t *asn1f_class_field_as_type(arg_t *, asn1p_expr_t *ioclass,
					asn1p_expr_t *classfield);
int asn1f_resolve_class_field_types(arg_t *);
asn1p_expr_t *asn1f_path_set(arg_t *, asn1p_expr_t *set,
			     const asn1p_ref_t *, const char **names,
			     size_t count);
asn1p_expr_t *asn1f_class_ref_field(arg_t *, asn1p_expr_t *ioclass,
				    const asn1p_ref_t *);

asn1p_expr_t *asn1f_class_access(arg_t *, asn1p_expr_t *rhs_pspecs,
                                 const asn1p_ref_t *);

#endif	/* ASN1FIX_CLASS_H */
