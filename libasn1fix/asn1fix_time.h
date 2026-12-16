/*
 * The time types of X.680 clause 38: values and subtype constraints.
 */
#ifndef	ASN1FIX_TIME_H
#define	ASN1FIX_TIME_H

#include "asn1fix_export.h"

/* The values of the subtype notation of a time type (X.680 51); 0 or -1 */
int asn1f_time_check_constraint(arg_t *arg, const asn1p_constraint_t *ct,
                                asn1p_expr_type_e etype);

#endif	/* ASN1FIX_TIME_H */
