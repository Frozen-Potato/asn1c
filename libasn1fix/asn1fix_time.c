/*
 * The time types of X.680 clause 38. The notation of a value is judged by
 * the parser that the generated code uses too.
 */
#include "asn1fix_internal.h"
#include "../skeletons/asn_time_parse.c"

int
asn1f_time_kind(asn1p_expr_type_e etype) {
	switch(etype) {
	case ASN_BASIC_DATE: return ASN_TIME_DATE;
	case ASN_BASIC_TIME_OF_DAY: return ASN_TIME_TIME_OF_DAY;
	case ASN_BASIC_DATE_TIME: return ASN_TIME_DATE_TIME;
	case ASN_BASIC_DURATION: return ASN_TIME_DURATION;
	case ASN_BASIC_TIME: return ASN_TIME_ANY;
	default: return -1;
	}
}

char *
asn1f_time_canon(asn_time_kind_e kind, const asn1p_value_t *v) {
	char *out;
	int n;

	if(!v || v->type != ATV_STRING) return NULL;
	/* a "tstring" has no end of line (X.680 12.18) */
	if(v->string_folded) return NULL;
	out = malloc(v->value.string.size + 1);
	if(!out) return NULL;
	n = asn_time_canonical(kind, (const char *)v->value.string.buf,
	                       v->value.string.size, out);
	if(n < 0) {
		free(out);
		return NULL;
	}
	out[n] = '\0';
	return out;
}

/*
 * The side of the range end `end` on which `canon` lies: 1 inside (below an
 * upper end, above a lower one), 0 outside, -1 not known.
 */
static int
time_beyond(asn_time_kind_e kind, const asn1p_value_t *end, int lower,
            int open, const char *canon) {
	char *e;
	int order;

	if(!end) return -1;
	if(end->type == (lower ? ATV_MIN : ATV_MAX)) return 1;
	e = asn1f_time_canon(kind, end);
	if(!e) return -1;
	if(kind == ASN_TIME_DURATION
	   || (kind == ASN_TIME_ANY && canon[0] == 'P' && e[0] == 'P')) {
		/* X.680 51.11.4: the other components and the accuracy */
		if(asn_duration_order(canon, strlen(canon), e, strlen(e), &order)) {
			free(e);
			return 0;
		}
	} else if(kind == ASN_TIME_ANY) {
		/* X.680 51.12.5: the same settings and time difference */
		if(asn_time_point_order(canon, strlen(canon), e, strlen(e),
		                        &order)) {
			free(e);
			return 0;
		}
	} else {
		order = strcmp(canon, e);
	}
	free(e);
	if(!order) return !open;
	return lower ? order > 0 : order < 0;
}

static int
time_and(int a, int b) {
	if(!a || !b) return 0;
	return (a < 0 || b < 0) ? -1 : 1;
}

static int
time_or(int a, int b) {
	if(a == 1 || b == 1) return 1;
	return (a < 0 || b < 0) ? -1 : 0;
}

int
asn1f_time_in_subtype(const asn1p_constraint_t *ct, asn_time_kind_e kind,
                      const char *canon, int upper) {
	unsigned int i;
	int r;

	if(!ct) return 1;
	switch(ct->type) {
	case ACT_EL_VALUE: {
		char *v = asn1f_time_canon(kind, ct->value);
		if(!v) return -1;
		r = !strcmp(v, canon);
		free(v);
		return r;
	}
	case ACT_EL_RANGE:
	case ACT_EL_LLRANGE:
	case ACT_EL_RLRANGE:
	case ACT_EL_ULRANGE:
		return time_and(
			time_beyond(kind, ct->range_start, 1,
				ct->type == ACT_EL_LLRANGE
				|| ct->type == ACT_EL_ULRANGE, canon),
			time_beyond(kind, ct->range_stop, 0,
				ct->type == ACT_EL_RLRANGE
				|| ct->type == ACT_EL_ULRANGE, canon));
	case ACT_CT_SETTINGS:
		if(!ct->value || ct->value->type != ATV_STRING) return -1;
		{
			asn_time_settings_t set;
			const char *why;
			if(asn_time_settings_parse(
				(const char *)ct->value->value.string.buf,
				ct->value->value.string.size, &set, &why))
				return -1;
			return asn_time_text_in_settings(canon, strlen(canon),
				(const char *)ct->value->value.string.buf,
				ct->value->value.string.size);
		}
	case ACT_EL_TYPE:
		/* the constraints of the contained subtype (X.680 51.3) */
		if(!ct->el_count) return ct->containedSubtype ? 1 : -1;
		/* Fall through */
	case ACT_CA_SET:
	case ACT_CA_INT:
		r = 1;
		for(i = 0; i < ct->el_count; i++)
			r = time_and(r, asn1f_time_in_subtype(
				ct->elements[i], kind, canon, upper));
		return r;
	case ACT_CA_UNI:
	case ACT_CA_CSV:
		r = 0;
		for(i = 0; i < ct->el_count; i++) {
			if(ct->elements[i]->type == ACT_EL_EXT) {
				/* `...` adds no value; a decoder may get one more */
				if(upper) return 1;
				continue;
			}
			r = time_or(r, asn1f_time_in_subtype(
				ct->elements[i], kind, canon, upper));
		}
		return r;
	case ACT_CA_EXC:
		if(ct->el_count != 2) return -1;
		r = asn1f_time_in_subtype(ct->elements[1], kind, canon, !upper);
		return time_and(
			asn1f_time_in_subtype(ct->elements[0], kind, canon, upper),
			r < 0 ? -1 : !r);
	case ACT_CA_AEX:
		if(ct->el_count != 1) return -1;
		r = asn1f_time_in_subtype(ct->elements[0], kind, canon, !upper);
		return r < 0 ? -1 : !r;
	default:
		return -1;
	}
}

static const char *
time_form(asn_time_kind_e kind) {
	switch(kind) {
	case ASN_TIME_DATE:
		return "DATE is \"YYYY-MM-DD\", a calendar date of the years 1582 to "
		       "9999 (X.680 38.4.1)";
	case ASN_TIME_TIME_OF_DAY:
		return "TIME-OF-DAY is \"hh:mm:ss\" with hour 00 to 23, or "
		       "\"24:00:00\" (X.680 38.4.2)";
	case ASN_TIME_DATE_TIME:
		return "DATE-TIME is \"YYYY-MM-DDThh:mm:ss\" (X.680 38.4.3)";
	case ASN_TIME_DURATION:
		return "DURATION is \"P\" and designations as \"P1Y2M3DT4H5M6.5S\" or "
		       "\"P2W\" (X.680 38.3.6)";
	case ASN_TIME_ANY:
		return "TIME is one of the notations of X.680 Table 7, such as "
		       "\"1985-04-12\", \"15:27:46+01\", \"P1Y6M\" or \"R5/P1D\" "
		       "(X.680 38.3)";
	}
	return "";
}

/* X.680 51.3.2: a contained subtype of one of the other time types */
static int
time_contained(arg_t *arg, const asn1p_constraint_t *ct,
               asn1p_expr_type_e etype) {
	const asn1p_value_t *sub = ct->containedSubtype;
	const asn1p_ref_t *ref = NULL;
	asn1p_expr_t *type, *term;

	if(sub && sub->type == ATV_REFERENCED)
		ref = sub->value.reference;
	else if(sub && sub->type == ATV_TYPE && sub->value.v_type)
		ref = sub->value.v_type->reference;
	if(!ref) return 0;
	type = asn1f_lookup_symbol(arg, arg->expr->rhs_pspecs, ref);
	if(!type) return 0;
	term = WITH_MODULE(type->module, asn1f_find_terminal_type(arg, type));
	if(!term || term->expr_type == etype
	   || asn1f_time_kind(term->expr_type) < 0
	   || term->expr_type == ASN_BASIC_TIME || etype == ASN_BASIC_TIME)
		return 0;
	FATAL("%s at line %d: a %s type cannot be a contained subtype of a %s "
	      "type (X.680 51.3.2)",
	      arg->expr->Identifier ? arg->expr->Identifier : "?", ct->_lineno,
	      ASN_EXPR_TYPE2STR(term->expr_type), ASN_EXPR_TYPE2STR(etype));
	return -1;
}

/* A range with nothing between its ends, such as ("b" .. "a") */
static int
time_empty_range(asn_time_kind_e kind, const asn1p_constraint_t *ct) {
	int lopen, ropen;
	char *a, *b;
	int order = 0;
	int empty = 0;

	if(!ct->range_start || !ct->range_stop) return 0;
	lopen = ct->type == ACT_EL_LLRANGE || ct->type == ACT_EL_ULRANGE;
	ropen = ct->type == ACT_EL_RLRANGE || ct->type == ACT_EL_ULRANGE;
	a = asn1f_time_canon(kind, ct->range_start);
	b = asn1f_time_canon(kind, ct->range_stop);
	if(a && b) {
		if(kind == ASN_TIME_ANY && (a[0] != 'P' || b[0] != 'P')) {
			if(asn_time_point_order(a, strlen(a), b, strlen(b), &order))
				order = -1;	/* judged above */
		} else if(kind != ASN_TIME_DURATION && kind != ASN_TIME_ANY)
			order = strcmp(a, b);
		else if(asn_duration_order(a, strlen(a), b, strlen(b), &order))
			order = -1;	/* judged above */
		empty = order > 0 || (!order && (lopen || ropen));
	}
	free(a);
	free(b);
	return empty;
}


/* A SETTINGS constraint (X.680 51.10) */
static int
time_settings(arg_t *arg, const asn1p_constraint_t *ct, asn_time_kind_e kind,
              int nonempty) {
	asn_time_settings_t set, fixed;
	const char *why = NULL;
	int p;

	if(!ct->value || ct->value->type != ATV_STRING) return 0;
	if(asn_time_settings_parse((const char *)ct->value->value.string.buf,
	                           ct->value->value.string.size, &set, &why)) {
		FATAL("%s at line %d: SETTINGS \"%s\": %s",
		      arg->expr->Identifier ? arg->expr->Identifier : "?",
		      ct->_lineno, (const char *)ct->value->value.string.buf, why);
		return -1;
	}
	if(!nonempty) return 0;
	/* The settings that every value of the type has (X.680 38.4, 51.10.5) */
	asn_time_kind_settings(kind, &fixed);
	for(p = 0; p < ASN_TIMEP_COUNT; p++) {
		if(set.v[p] && fixed.v[p]
		   && (set.v[p] != fixed.v[p] || set.n[p] != fixed.n[p])) {
			FATAL("Constraint set for \"%s\" at line %d is empty "
			      "(X.680 51.10.5)",
			      arg->expr->Identifier ? arg->expr->Identifier : "?",
			      ct->_lineno);
			return -1;
		}
	}
	/*
	 * Settings that Table 13 allows together but that no value has: a date
	 * of reduced accuracy is not followed by a time of day (ISO 8601 4.3.3
	 * c), so a date-time, or an interval point that is one, has Date=YMD, YD
	 * or YWD (X.680 38.2.1 NOTE 1).
	 */
	if(set.v[ASN_TIMEP_DATE] && set.v[ASN_TIMEP_DATE] != ASN_TIMED_YMD
	   && set.v[ASN_TIMEP_DATE] != ASN_TIMED_YD
	   && set.v[ASN_TIMEP_DATE] != ASN_TIMED_YWD
	   && (set.v[ASN_TIMEP_BASIC] == ASN_TIMEB_DATE_TIME
	       || ((set.v[ASN_TIMEP_BASIC] == ASN_TIMEB_INTERVAL
	            || set.v[ASN_TIMEP_BASIC] == ASN_TIMEB_REC_INTERVAL)
	           && set.v[ASN_TIMEP_SEPOINT] == ASN_TIMEB_DATE_TIME))) {
		FATAL("Constraint set for \"%s\" at line %d is empty "
		      "(X.680 51.10.5; a date of reduced accuracy has no time of "
		      "day, ISO 8601 4.3.3 c)",
		      arg->expr->Identifier ? arg->expr->Identifier : "?",
		      ct->_lineno);
		return -1;
	}
	return 0;
}

/*
 * The ends of a range of the TIME type: two durations (X.680 51.11) or two
 * time points of one time scale (51.12). An end that is MIN or MAX is not
 * judged, the other one is a value of the kind.
 */
static int
time_any_range(arg_t *arg, const asn1p_constraint_t *ct) {
	char *a = ct->range_start ? asn1f_time_canon(ASN_TIME_ANY, ct->range_start)
	                          : NULL;
	char *b = ct->range_stop ? asn1f_time_canon(ASN_TIME_ANY, ct->range_stop)
	                         : NULL;
	asn_time_value_t va, vb;
	int order;
	int r = 0;
	int da = 0, db = 0;	/* a duration */
	int pa = 0, pb = 0;	/* a time point */
	const char *id = arg->expr->Identifier ? arg->expr->Identifier : "?";

	if(a && !asn_time_value_parse(a, strlen(a), &va)) {
		da = va.basic == ASN_TIMEB_INTERVAL && va.itype == ASN_TIMEI_D;
		pa = va.basic <= ASN_TIMEB_DATE_TIME;
	}
	if(b && !asn_time_value_parse(b, strlen(b), &vb)) {
		db = vb.basic == ASN_TIMEB_INTERVAL && vb.itype == ASN_TIMEI_D;
		pb = vb.basic <= ASN_TIMEB_DATE_TIME;
	}
	if((a && !da && !pa) || (b && !db && !pb)) {
		FATAL("%s at line %d: the ends of a range of TIME must be both "
		      "durations (X.680 51.11.2) or both dates, times of day or "
		      "dates with times of day (51.12.2)",
		      id, ct->_lineno);
		r = -1;
	} else if(a && b && ((da && !db) || (pa && !pb))) {
		FATAL("%s at line %d: the two ends of a range of TIME are not of "
		      "one kind (X.680 51.11.3, 51.12.3)", id, ct->_lineno);
		r = -1;
	} else if(a && b && da && asn_duration_order(a, strlen(a), b, strlen(b),
	                                             &order)) {
		FATAL("%s at line %d: the two ends of a duration range must have "
		      "the same components, differ in the least significant one "
		      "only, and give it to the same accuracy (X.680 51.11.3)",
		      id, ct->_lineno);
		r = -1;
	} else if(a && b && pa && asn_time_point_order(a, strlen(a), b, strlen(b),
	                                               &order)) {
		FATAL("%s at line %d: the two ends of a time point range must have "
		      "identical settings but for Midnight, and the same time "
		      "difference (X.680 51.12.3, 51.12.4)", id, ct->_lineno);
		r = -1;
	}
	free(a);
	free(b);
	return r;
}

/*
 * `nonempty`: the values of this part are all the values of the constraint
 * (it is not one side of a union or what is excluded).
 */
static int
time_check(arg_t *arg, const asn1p_constraint_t *ct, asn1p_expr_type_e etype,
           int nonempty) {
	asn1p_value_t *v[3];
	int kind = asn1f_time_kind(etype);
	unsigned int i;
	int r = 0;

	if(!ct) return 0;
	if(ct->type == ACT_CT_WCOMP || ct->type == ACT_CT_WCOMPS) {
		FATAL("%s at line %d: inner subtyping of a time type is not "
		      "supported yet (X.680 38.4.4)",
		      arg->expr->Identifier ? arg->expr->Identifier : "?",
		      ct->_lineno);
		return -1;
	}
	if(kind < 0) return 0;
	if(ct->type == ACT_EL_TYPE && time_contained(arg, ct, etype))
		return -1;
	if(ct->type == ACT_CT_SETTINGS) {
		if(time_settings(arg, ct, (asn_time_kind_e)kind, nonempty))
			return -1;
		return 0;
	}

	v[0] = ct->type == ACT_EL_VALUE ? ct->value : NULL;
	v[1] = ct->range_start;
	v[2] = ct->range_stop;
	for(i = 0; i < 3; i++) {
		char *c;
		if(!v[i] || v[i]->type == ATV_MIN || v[i]->type == ATV_MAX
		   || v[i]->type == ATV_REFERENCED)
			continue;
		c = asn1f_time_canon(kind, v[i]);
		if(!c) {
			FATAL("%s at line %d: the value %s of the subtype notation is "
			      "not a value of the type: %s",
			      arg->expr->Identifier ? arg->expr->Identifier : "?",
			      ct->_lineno, asn1f_printable_value(v[i]),
			      time_form(kind));
			r = -1;
		}
		free(c);
	}
	if(kind == ASN_TIME_ANY && !r && (ct->range_start || ct->range_stop)
	   && time_any_range(arg, ct))
		r = -1;
	/* X.680 51.11.3: the two ends of a duration range */
	if(kind == ASN_TIME_DURATION && !r && ct->range_start && ct->range_stop) {
		char *a = asn1f_time_canon(kind, ct->range_start);
		char *b = asn1f_time_canon(kind, ct->range_stop);
		int order;
		if(a && b && asn_duration_order(a, strlen(a), b, strlen(b), &order)) {
			FATAL("%s at line %d: the two ends of a duration range must have "
			      "the same components, differ in the least significant one "
			      "only, and give it to the same accuracy (X.680 51.11.3)",
			      arg->expr->Identifier ? arg->expr->Identifier : "?",
			      ct->_lineno);
			r = -1;
		}
		free(a);
		free(b);
	}
	if(!r && nonempty && ct->range_start && time_empty_range(kind, ct)) {
		FATAL("Constraint set for \"%s\" at line %d is empty "
		      "(X.680 49.7, 51.4)",
		      arg->expr->Identifier ? arg->expr->Identifier : "?",
		      ct->_lineno);
		r = -1;
	}
	for(i = 0; i < ct->el_count; i++) {
		int sub = nonempty;
		if(ct->type == ACT_CA_AEX || (ct->type == ACT_CA_EXC && i)
		   || ((ct->type == ACT_CA_UNI || ct->type == ACT_CA_CSV)
		       && ct->el_count > 1))
			sub = 0;
		if(time_check(arg, ct->elements[i], etype, sub))
			r = -1;
	}
	return r;
}

int
asn1f_time_check_constraint(arg_t *arg, const asn1p_constraint_t *ct,
                            asn1p_expr_type_e etype) {
	return time_check(arg, ct, etype, 1);
}
