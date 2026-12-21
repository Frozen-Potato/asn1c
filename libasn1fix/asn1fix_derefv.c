#include "asn1fix_internal.h"

/*
 * A realnumber (X.680 12.9) or a special real value is a value of the REAL
 * type only (X.680 21.6): the value of an integer type is a SignedNumber or
 * an identifier (19.9), of ENUMERATED an identifier (20.4), of BOOLEAN TRUE
 * or FALSE (18.2), and so on. The lexer reads "-0" as the REAL minus zero
 * (21.8) and "1.5" as a realnumber, so such a value of another type would
 * otherwise be read as the bits of a double.
 */
static int
real_literal_for_other_type(arg_t *arg, asn1p_expr_t *expr,
                            asn1p_value_t *v) {
	asn1p_expr_type_e t;
	asn1p_expr_t *type_expr;

	if(!v || v->type != ATV_REAL)
		return 0;
	type_expr = asn1f_find_terminal_type(arg, expr);
	if(!type_expr)
		return 0;
	t = type_expr->expr_type;
	switch(t) {
	case ASN_BASIC_INTEGER:
	case ASN_BASIC_ENUMERATED:
	case ASN_BASIC_BOOLEAN:
	case ASN_BASIC_NULL:
	case ASN_BASIC_BIT_STRING:
	case ASN_BASIC_OCTET_STRING:
	case ASN_BASIC_OBJECT_IDENTIFIER:
	case ASN_BASIC_RELATIVE_OID:
	case ASN_BASIC_UTCTime:
	case ASN_BASIC_GeneralizedTime:
	case ASN_BASIC_TIME:
	case ASN_BASIC_DATE:
	case ASN_BASIC_TIME_OF_DAY:
	case ASN_BASIC_DATE_TIME:
	case ASN_BASIC_DURATION:
		break;
	default:
		if(!(t & ASN_STRING_MASK))
			return 0;
		break;
	}
	FATAL("Value %s of \"%s\" at line %d is a REAL value, not a value of "
	      "the type %s (X.680 19.9, 21.6)",
		asn1f_printable_value(v),
		expr->Identifier ? expr->Identifier : "?", expr->_lineno,
		ASN_EXPR_TYPE2STR(t));
	return 1;
}

/*
 * Dereference DefinedValues:
 */
int
asn1f_fix_dereference_values(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	int r_value = 0;

	/* The enum pass resolves NamedNumbers with the INTEGER governor.
	 * Retrying a failed lookup here loses that type and its diagnostic. */
	if(expr->expr_type == A1TC_UNIVERVAL && expr->parent_expr
	   && expr->parent_expr->expr_type == ASN_BASIC_ENUMERATED)
		return 0;

	if(expr->value && expr->meta_type == AMT_VALUE) {
		if(real_literal_for_other_type(arg, expr, expr->value))
			return -1;
		if(expr->value->type == ATV_UNPARSED
		   && !(expr->_mark & TM_OID_CHECKED)) {
			asn1p_expr_t *type_expr = asn1f_find_terminal_type(arg, expr);
			if(type_expr
			   && type_expr->expr_type == ASN_BASIC_OBJECT_IDENTIFIER) {
				expr->_mark |= TM_OID_CHECKED;
				if(asn1f_check_oid_value(arg, expr->value,
							 expr->_lineno))
					return -1;
			} else if(type_expr
				  && type_expr->expr_type == ASN_BASIC_RELATIVE_OID) {
				expr->_mark |= TM_OID_CHECKED;
				if(asn1f_check_roid_value(arg, expr->value,
							  expr->_lineno))
					return -1;
			}
		}
		if(asn1f_value_resolve(arg, expr, 0)) {
			/* This function will emit messages */
			r_value = -1;
		}
	}

	return r_value;
}


/*
 * Dereference DEFAULT values
 */
int
asn1f_fix_dereference_defaults_ex(arg_t *arg, const char *param_of,
                                  const char *param_gov) {
	asn1p_expr_t *expr = arg->expr;
	int r_value = 0;

	if(expr->marker.default_value) {
		arg_t tmparg = *arg;
		if(real_literal_for_other_type(arg, expr, expr->marker.default_value))
			return -1;
		if(expr->marker.default_value->type == ATV_UNPARSED
		   && !(expr->_mark & TM_OID_CHECKED)) {
			asn1p_expr_t *type_expr = asn1f_find_terminal_type(arg, expr);
			if(type_expr
			   && type_expr->expr_type == ASN_BASIC_OBJECT_IDENTIFIER) {
				expr->_mark |= TM_OID_CHECKED;
				if(asn1f_check_oid_value_who(
					   arg, expr->marker.default_value,
					   expr->_lineno,
					   "DEFAULT of member "))
					return -1;
			} else if(type_expr
				  && type_expr->expr_type == ASN_BASIC_RELATIVE_OID) {
				expr->_mark |= TM_OID_CHECKED;
				if(asn1f_check_roid_value_who(
					   arg, expr->marker.default_value,
					   expr->_lineno,
					   "DEFAULT of member "))
					return -1;
			}
		}
		asn1p_expr_t tmpexpr = *expr;

		/*
		 * The value of an enumerated type is an identifier (X.680 20.8,
		 * 25.12); a number is not one, even that of an enumerator. The
		 * name is turned into its number by the dereference below, so
		 * a number written here is still a literal.
		 */
		if(expr->marker.default_value->type == ATV_INTEGER) {
			asn1p_expr_t *tt = asn1f_find_terminal_type(arg, expr);
			if(tt && tt->expr_type == ASN_BASIC_ENUMERATED) {
				if(param_of) {
					FATAL("The actual parameter %s for \"%s\" of \"%s\" at line %d "
						"is not a value of its governor %s (X.683 8.12, X.680 20.8)",
						asn1f_printable_value(expr->marker.default_value),
						expr->Identifier ? expr->Identifier : "?",
						param_of, expr->_lineno,
						param_gov ? param_gov : "ENUMERATED");
				} else {
					FATAL("The DEFAULT %s of \"%s\" at line %d is not a "
						"value of its ENUMERATED type: an enumerator "
						"name (X.680 25.12, 20.8)",
						asn1f_printable_value(expr->marker.default_value),
						expr->Identifier ? expr->Identifier : "?",
						expr->_lineno);
				}
				return -1;
			}
		}

		switch(expr->marker.default_value->type) {
		default:
			return r_value;
		case ATV_REFERENCED:
			break;
		}


		if(expr->expr_type == A1TC_CLASSFIELD_FTVFS) {
			asn1p_expr_t *child = TQ_FIRST(&expr->members);
			int ret;
			assert(child);
			assert(child->marker.default_value == 0);
			tmparg.expr = child;
			child->marker.default_value=expr->marker.default_value;
			ret = asn1f_fix_dereference_defaults(&tmparg);
			expr->marker.default_value = child->marker.default_value;
			child->marker.default_value = 0; /* ULB: trying to ensure there isn't another pointer to the same value object */
			if(ret == 0) return 0;	/* Finished */
		}

		tmparg.expr = &tmpexpr;
		tmpexpr.meta_type = AMT_VALUE;
		tmpexpr.marker.default_value = 0;
		tmpexpr.value = expr->marker.default_value;
		if(asn1f_value_resolve(&tmparg, &tmpexpr, 0))
			r_value = -1;
		expr->marker.default_value = tmpexpr.value;
	}

	return r_value;
}

int
asn1f_fix_dereference_defaults(arg_t *arg) {
	return asn1f_fix_dereference_defaults_ex(arg, NULL, NULL);
}

