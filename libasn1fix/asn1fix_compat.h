#ifndef	ASN1FIX_COMPAT_H
#define	ASN1FIX_COMPAT_H

#ifdef	ASN1FIX_INTERNAL_H	/* the compiler has another arg_t */
/*
 * Check that the expressions given are compatible in their type.
 * ORDER DOES MATTER!
 * The compatibility is being checked as if the value of b were used
 * to assign it to type a.
 */
int asn1f_check_type_compatibility(arg_t *arg,
	asn1p_expr_t *a,
	asn1p_expr_t *b);

/*
 * asn1f_same_type() (below) with the view of the fixer: whether a value of the
 * type `b` is one of the type `a`, their definitions being identical
 * (X.680 C.4.1).  1: yes, 0: no, -1: not known.
 */
int asn1f_identical_types(arg_t *arg, asn1p_expr_t *a, asn1p_expr_t *b);
#endif

/*
 * What asn1f_same_type() asks its caller, the fixer or the compiler (which
 * links with this library, and has removed the names of SEQUENCE OF elements
 * by the time it asks).
 */
typedef struct {
	asn1p_expr_t *(*terminal)(void *key, asn1p_expr_t *te);
	const char *(*element_name)(const asn1p_expr_t *el);
	void *key;
} asn1f_type_view_t;

/*
 * Whether the values of the type `a` are those of `b`: the type definitions
 * are identical (X.680 C.3, C.4.1), so a value mapping exists, whatever the
 * names of the types. Tags and constraints are not compared: the value is
 * converted against the constraints of the type it is used for.
 * 1: yes, 0: no, -1: not known.
 */
int asn1f_same_type(const asn1f_type_view_t *view,
	asn1p_expr_t *a,
	asn1p_expr_t *b);

#endif	/* ASN1FIX_COMPAT_H */
