/*
 * The "predefined" case of EMBEDDED PDV and CHARACTER STRING
 * (X.691 28.1, 31.1, X.696 25.1, 28.1).
 */
#ifndef	ASN1C_PREDEFINED_H
#define	ASN1C_PREDEFINED_H

#include "asn1c_internal.h"

/*
 * The fixed identification of a predefined type: the value of the presence
 * index, 1 (syntaxes) or 6 (fixed), or 0 if the case cannot be generated; for
 * syntaxes, the arcs ("1.2.3") of abstract and transfer.
 */
typedef struct asn1c_predefined_s {
	unsigned identification;
	const char *abstract;
	const char *transfer;
} asn1c_predefined_t;

/*
 * Whether an inner type constraint makes PER or OER encode the data-value or
 * string-value alone, for a type of EMBEDDED PDV or CHARACTER STRING:
 * what is written on (expr), and on the components of its WITH COMPONENT(S).
 * A constraint whose effect cannot be decided counts as predefined.
 * RETURNS the found type, or A1TC_INVALID for the general case (or if neither
 * PER nor OER is generated).  (info) is set.
 */
asn1p_expr_type_e asn1c_predefined_identification(arg_t *arg,
	asn1p_expr_t *expr, asn1c_predefined_t *info);

/*
 * Reports with FATAL and returns -1 for a predefined case which has no code.
 */
int asn1c_refuse_predefined(arg_t *arg, asn1p_expr_t *expr, const char *name,
			    int line);

#endif	/* ASN1C_PREDEFINED_H */
