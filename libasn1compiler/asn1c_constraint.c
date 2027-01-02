#include "asn1c_internal.h"
#include "asn1c_constraint.h"
#include "asn1c_misc.h"
#include "asn1c_out.h"
#include "asn1c_naming.h"
#include "asn1c_ioc.h"	/* real_literal_text() */

#include <asn1fix_crange.h>	/* constraint groker from libasn1fix */

/* PATTERN: what the matcher of the skeletons decides at run time */
#define ASN_PATTERN_HOST
#define MALLOC malloc
#define REALLOC realloc
#define FREEMEM free
#include "../skeletons/asn_pattern.c"
#undef MALLOC
#undef REALLOC
#undef FREEMEM
#include <asn1fix_export.h>	/* other exportables from libasn1fix */

/*
 * The constraint to check in place of arg->expr->combined_constraints, and
 * the number that makes the names of the tables of the check, set by the
 * inner subtyping code (asn1c_inner.c): the inner value constraint of
 * a component is checked against the value that the component's own type
 * represents (its C type is decided by the component's constraints).
 * `inner_call` is a function to call (with td, sptr, ctfailcb, app_key)
 * after the value is known to be given.
 */
static asn1p_constraint_t *cnst_override;
static int cnst_override_idx;
static char cnst_inner_call[200];
#define	CNST_UIDX(arg) \
	(cnst_override ? cnst_override_idx : (arg)->expr->_type_unique_index)

void
asn1c_constraint_override(asn1p_constraint_t *ct, int idx) {
	cnst_override = ct;
	cnst_override_idx = idx;
}

void
asn1c_constraint_inner_call(const char *fname) {
	snprintf(cnst_inner_call, sizeof(cnst_inner_call), "%s",
		 fname ? fname : "");
}

/* CNST_UIDX() for the names of the helpers of the permitted alphabet */
static int
cnst_alpha_idx(arg_t *arg, const char *kind, int k) {
	if(cnst_override) return cnst_override_idx;
	return asn1c_static_index(arg, arg->expr, kind, k);
}

static int asn1c_emit_constraint_tables(arg_t *arg, int got_size, int emit_check_fn);
static int string_ct_has_kind(const asn1p_constraint_t *ct, enum asn1p_constraint_type_e kind);
static int string_ct_needs_tree(const asn1p_constraint_t *ct,
	asn1p_expr_type_e etype);
static int emit_pattern_fn(arg_t *arg, asn1p_expr_type_e etype,
	const asn1p_constraint_t *ct, int k, abuf *ab, const char *test);
static void emit_patterns(arg_t *arg, asn1p_expr_type_e etype,
	const asn1p_constraint_t *ct, int *k, abuf *ab);
static int emit_string_ct_tree(arg_t *arg, asn1p_expr_type_e etype,
	const asn1p_constraint_t *ct, int root_only, int negated, int *from_idx, abuf *ab);
static int range_same_as_iv(const asn1cnst_range_t *range,
	const asn1c_integer_t *iv, size_t ivn, asn1c_integer_t maxcp);
static int emit_alphabet_check_loop(arg_t *arg, asn1cnst_range_t *range,
	const asn1c_integer_t *iv, size_t ivn, int iv_mode);
static int emit_value_determination_code(arg_t *arg, asn1p_expr_type_e etype, asn1cnst_range_t *r_value);
static int emit_size_determination_code(arg_t *arg, asn1p_expr_type_e etype);
static asn1p_expr_type_e _find_terminal_type(arg_t *arg);
/*
 * Bounds of an INTEGER value constraint that no C integer type holds
 * (outside -2^63..2^64-1) are emitted as big-endian two's complement byte
 * arrays and compared by value with asn_INTEGER_cmp_bound().
 */
struct wide_bounds {
    int uidx;   /* Unique index of the type (for the array names) */
    int count;
    struct {
        uint8_t buf[sizeof(asn1c_integer_t)];
        int len;
    } *bound;
};

static abuf *emit_range_comparison_code(asn1cnst_range_t *range,
                                          const char *varname,
                                          asn1c_integer_t natural_start,
                                          asn1c_integer_t natural_stop,
                                          struct wide_bounds *wb);
static int range_has_wide_bound(asn1cnst_range_t *range);
static int range_has_high_semi_bound(asn1cnst_range_t *range);
static int native_long_sign(arg_t *arg, asn1cnst_range_t *r);	/* -1, 1 */
static enum asn1c_fitsfloat_e real_storage_fits(arg_t *arg);

/*
 * The value set of a REAL type given by value notation: single values and
 * value ranges whose ends are numbers, combined by union, intersection,
 * serial application and EXCEPT (X.680 51.2, 51.4, 51.7). For the purpose of
 * subtyping the values are ordered MINUS-INFINITY < negative numbers < minus
 * zero < plus zero < positive numbers < PLUS-INFINITY < NOT-A-NUMBER (51.4.2
 * NOTE); an unspecified end (MIN, MAX) reaches as far as that order does.
 * The C expression made tells, from the double `value`, whether it may be in
 * the set (`upper`: a part that is not understood admits everything) or
 * is surely in it (!upper: such a part admits nothing), so EXCEPT takes the
 * safe side of its second operand. Returns a malloc'ed text.
 */
static char *
rc_dup(const char *s) {
	char *r = strdup(s);
	if(!r) abort();
	return r;
}

static char *
rc_fmt(const char *fmt, const char *a, const char *b) {
	size_t n = strlen(fmt) + strlen(a) + (b ? strlen(b) : 0) + 1;
	char *r = malloc(n);
	if(!r) abort();
	snprintf(r, n, fmt, a, b ? b : "");
	return r;
}

static char *
rc_and(char *a, char *b) {
	char *r;
	if(!strcmp(a, "1")) { free(a); return b; }
	if(!strcmp(b, "1")) { free(b); return a; }
	if(!strcmp(a, "0") || !strcmp(b, "0")) {
		free(a); free(b);
		return rc_dup("0");
	}
	r = rc_fmt("(%s) && (%s)", a, b);
	free(a); free(b);
	return r;
}

static char *
rc_or(char *a, char *b) {
	char *r;
	if(!strcmp(a, "0")) { free(a); return b; }
	if(!strcmp(b, "0")) { free(b); return a; }
	if(!strcmp(a, "1") || !strcmp(b, "1")) {
		free(a); free(b);
		return rc_dup("1");
	}
	r = rc_fmt("(%s) || (%s)", a, b);
	free(a); free(b);
	return r;
}

static char *
rc_not(char *a) {
	char *r;
	if(!strcmp(a, "0")) { free(a); return rc_dup("1"); }
	if(!strcmp(a, "1")) { free(a); return rc_dup("0"); }
	r = rc_fmt("!(%s)", a, 0);
	free(a);
	return r;
}

/*
 * A range end that is a number beyond the range of a double (1E400, -1E-400)
 * for a C double, which holds no such number: the end it stands for among
 * the doubles (X.680 51.4.2 NOTE). Every double is below 1E400 and above
 * -1E400 (PLUS-INFINITY and MINUS-INFINITY are the ones beyond), and every
 * non-zero double is farther from zero than 1E-400. `lower` is for the lower
 * end of a range, else the upper one. The end is closed whatever the range
 * says (the number is no double that could be left out). Returns 1 and the
 * arguments after `value` of asn_REAL_cmp_double(), else 0.
 */
static int
rc_beyond_end(const asn1p_value_t *v, int lower, char *out, size_t size) {
	int neg, huge;
	const char *args;

	if(!asn1p_value_real_beyond(v)) return 0;
	neg = v->value.v_double < 0.0;
	huge = v->value.v_double > 1.0 || v->value.v_double < -1.0;
	if(huge)
		args = neg ? (lower ? "1, -1.7976931348623157e+308" : "0, 0.0")
			   : (lower ? "2, 0.0" : "1, 1.7976931348623157e+308");
	else
		args = neg ? (lower ? "1, -0.0" : "1, -4.9406564584124654e-324")
			   : (lower ? "1, 4.9406564584124654e-324" : "1, 0.0");
	snprintf(out, size, "%s", args);
	return 1;
}

/* The arguments after `value` of asn_REAL_cmp_double(); 0 if no real number. */
static int
rc_endpoint(const asn1p_value_t *v, char *out, size_t size) {
	double d;
	char lit[64];
	int kind = 1;

	if(!v) return 0;
	if(v->type == ATV_INTEGER)
		d = (double)v->value.v_integer;
	else if(v->type == ATV_REAL)
		d = v->value.v_double;
	else
		return 0;
	if(d != d) {
		kind = 3;
		d = 0.0;
	} else if(d > 1.7976931348623157e308) {
		kind = 2;
		d = 0.0;
	} else if(d < -1.7976931348623157e308) {
		kind = 0;
		d = 0.0;
	}
	if(kind == 1 && d == 0.0 && (1.0 / d) < 0.0) {
		strcpy(lit, "-0.0");
	} else {
		snprintf(lit, sizeof(lit), "%.17g", d);
		if(!strpbrk(lit, ".eE")) strcat(lit, ".0");
	}
	snprintf(out, size, "%d, %s", kind, lit);
	return 1;
}

/*
 * A number in integer form is a realnumber too (X.680 12.9, 21.8): 0 is plus
 * zero, which minus zero is less than (51.4.2 NOTE), and the integer range
 * arithmetic does not hold for real numbers.
 */
static int
rc_is_number(const asn1p_value_t *v) {
	return v && (v->type == ATV_REAL || v->type == ATV_INTEGER);
}

static int
rc_tree_has_real(const asn1p_constraint_t *ct) {
	unsigned int i;
	switch(ct->type) {
	case ACT_EL_VALUE:
		return rc_is_number(ct->value);
	case ACT_EL_RANGE:
	case ACT_EL_LLRANGE:
	case ACT_EL_RLRANGE:
	case ACT_EL_ULRANGE:
		return rc_is_number(ct->range_start)
		    || rc_is_number(ct->range_stop);
	case ACT_CA_SET:
	case ACT_CA_INT:
	case ACT_CA_UNI:
	case ACT_CA_CSV:
	case ACT_CA_EXC:
	case ACT_CA_AEX:
		for(i = 0; i < ct->el_count; i++)
			if(rc_tree_has_real(ct->elements[i])) return 1;
		return 0;
	default:
		return 0;
	}
}

/*
 * Set while rc_expr() is used for a REAL_t (-fwide-types), where the code can
 * see the base of the value (`st`): a single value is a base 10 value then
 * (X.680 21.8) and the base 2 value of the same number is another abstract
 * value (21.3 NOTE, 21.5 NOTE 1). A value range is by number (51.4.2 NOTE).
 */
static int rc_wide;
/* ... and the type is constrained to base 2: a single value is the base 2 value (X.680 21.8) */
static int rc_base2;

/*
 * A REAL_t (-fwide-types) is compared with the digits of a range end as
 * written, not with its double (X.680 51.4.2 NOTE): a base 10 value that
 * differs below the precision of a double, or lies beyond a double, is
 * ordered. Only for a finite non-zero end that has a text.
 */
static int
rc_literal_cmp(const asn1p_value_t *v, char *out, size_t size, const char *op) {
	char txt[96];
	if(!rc_wide || !real_literal_text(v, txt, sizeof(txt))
	   || strpbrk(txt, "\"\\%"))
		return 0;
	snprintf(out, size, "asn_REAL_cmp_literal(st, \"%s\") %s 0", txt, op);
	return 1;
}

/*
 * A bound or a value that is a base 2 number M x 2^E (X.680 21.5, 51.4.2; the
 * fixer keeps it exactly in real_b2m). In a REAL_t it is compared exactly by
 * its content octets (X.690 8.5.7): asn_REAL_cmp_base2(st, octets, n) `op` 0,
 * `tail` after it. Returns the text (malloc'ed), else NULL.
 */
static char *
rc_b2_cmp(const asn1p_value_t *v, const char *op, const char *tail) {
	uint8_t *oct = NULL;
	size_t n, i, o;
	char *r;

	long long e;

	if(!v || v->type != ATV_REAL || !v->real_b2m) return NULL;
	if(!asn1p_real2_exponent_i64(v->real_b2e, &e)) return NULL;
	n = real_content_octets_base2(v->real_b2m, e, &oct);
	if(!n || !oct) { free(oct); return NULL; }
	r = malloc(n * 4 + strlen(op) + strlen(tail) + 64);
	if(!r) abort();
	o = (size_t)sprintf(r, "asn_REAL_cmp_base2(st, \"");
	for(i = 0; i < n; i++)
		o += (size_t)sprintf(r + o, "\\x%02x", (int)oct[i]);
	sprintf(r + o, "\", %zu) %s 0%s", n, op, tail);
	free(oct);
	return r;
}

/*
 * A base 2 bound in a native double: the double next to it is the bound
 * when it is the number itself; else the doubles that are above or below
 * the number differ from those that are above or below the double by that
 * double itself, so the comparison takes the other side: the comparison
 * operator against the double next to the number (`lower` end, `open`).
 */
static const char *
rc_b2_native_op(const asn1p_value_t *v, int lower, int open) {
	int r = asn1p_real2_cmp_double(v->real_b2m, v->real_b2e,
	                               v->value.v_double);	/* the number against its double */
	if(lower) return open ? (r >= 0 ? ">" : ">=") : (r > 0 ? ">" : ">=");
	return open ? (r <= 0 ? "<" : "<=") : (r < 0 ? "<" : "<=");
}

/* The first base 2 value beyond a double in the tree, else NULL. */
static asn1p_value_t *
rc_b2_beyond(const asn1p_constraint_t *ct) {
	unsigned int i;
	asn1p_value_t *v;
	if(ct->value && ct->value->type == ATV_REAL && ct->value->real_b2m
	   && asn1p_value_real_beyond(ct->value))
		return ct->value;
	if(ct->range_start && ct->range_start->type == ATV_REAL
	   && ct->range_start->real_b2m && asn1p_value_real_beyond(ct->range_start))
		return ct->range_start;
	if(ct->range_stop && ct->range_stop->type == ATV_REAL
	   && ct->range_stop->real_b2m && asn1p_value_real_beyond(ct->range_stop))
		return ct->range_stop;
	for(i = 0; i < ct->el_count; i++)
		if((v = rc_b2_beyond(ct->elements[i]))) return v;
	return NULL;
}

/* The first base 2 value whose exponent the generated code cannot hold (beyond 2^61). */
static asn1p_value_t *
rc_b2_hugeexp(const asn1p_constraint_t *ct) {
	unsigned int i;
	asn1p_value_t *v, *c[3];
	long long e;
	int k;

	c[0] = ct->value;
	c[1] = ct->range_start;
	c[2] = ct->range_stop;
	for(k = 0; k < 3; k++)
		if(c[k] && c[k]->type == ATV_REAL && c[k]->real_b2m
		   && !asn1p_real2_exponent_i64(c[k]->real_b2e, &e))
			return c[k];
	for(i = 0; i < ct->el_count; i++)
		if((v = rc_b2_hugeexp(ct->elements[i]))) return v;
	return NULL;
}

/*
 * REAL WITH COMPONENTS in a subtype constraint (X.680 21.5, 50, 51.8).
 * The one set of asn1constraint_real_set() holds unions and intersections of
 * special values and of boxes.  It does not hold what is excluded, a union
 * with numbers, or the intersection of two mantissa or exponent ranges (one
 * value has more than one mantissa and exponent): such a constraint is
 * checked part by part in rc_expr(), one set for each WITH COMPONENTS.
 */
static struct {
	int base;		/* 0: not checked part by part */
	int wide;		/* the value is a REAL_t */
	int is_float;
	int count;
	int size;
	asn1cnst_real_set_t *set;
} rc_wc;

static int
wc_has(const asn1p_constraint_t *ct) {
	unsigned int i;
	if(ct->type == ACT_CT_WCOMPS) return 1;
	for(i = 0; i < ct->el_count; i++)
		if(wc_has(ct->elements[i])) return 1;
	return 0;
}

static int
wc_is_extensible_union(const asn1p_constraint_t *ct) {
	unsigned int i;
	if(ct->type != ACT_CA_UNI && ct->type != ACT_CA_CSV) return 0;
	for(i = 0; i < ct->el_count; i++)
		if(ct->elements[i]->type == ACT_EL_EXT) return 1;
	return 0;
}

/* Each value of the box (a) is one of the box (b). */
static int
wc_box_within(const asn1cnst_real_box_t *a, const asn1cnst_real_box_t *b) {
#define	WC_LO(f)	(!b->has_##f || (a->has_##f && a->f >= b->f))
#define	WC_HI(f)	(!b->has_##f || (a->has_##f && a->f <= b->f))
	return !(a->bases & ~b->bases) && WC_LO(mant_min) && WC_HI(mant_max)
		&& WC_LO(exp_min) && WC_HI(exp_max);
#undef	WC_LO
#undef	WC_HI
}

static int
wc_needs_parts(const asn1p_constraint_t *ct) {
	asn1cnst_real_set_t set;
	asn1cnst_real_box_t least;
	unsigned int i;
	int ranged = 0;
	int b;

	if(ct->type == ACT_CT_WCOMPS || !wc_has(ct)) return 0;
	switch(ct->type) {
	case ACT_CA_AEX:
		return 1;
	case ACT_CA_EXC:
		if(ct->el_count == 2 && wc_has(ct->elements[1])) return 1;
		break;
	case ACT_CA_UNI:
	case ACT_CA_CSV:
		if(wc_is_extensible_union(ct)) break;
		asn1constraint_real_set(ct, &set);
		if(set.universe) return 1;
		break;
	case ACT_CA_SET:
	case ACT_CA_INT:
		for(i = 0; i < ct->el_count; i++) {
			asn1constraint_real_set(ct->elements[i], &set);
			if(set.universe) continue;
			for(b = 0; b < set.n_boxes; b++) {
				const asn1cnst_real_box_t *x = &set.box[b];
				if(x->has_mant_min || x->has_mant_max
				   || x->has_exp_min || x->has_exp_max)
					break;
			}
			if(b == set.n_boxes) continue;
			/* nested ranges of one box each: the one set is exact */
			if(ranged++ && (set.n_boxes != 1 || least.bases < 0))
				return 1;
			if(!(ranged > 1)) {
				least = set.box[0];
				if(set.n_boxes != 1) least.bases = -1;
			} else if(wc_box_within(&set.box[0], &least)) {
				least = set.box[0];
			} else if(!wc_box_within(&least, &set.box[0])) {
				return 1;
			}
		}
		break;
	default:
		break;
	}
	for(i = 0; i < ct->el_count; i++)
		if(wc_needs_parts(ct->elements[i])) return 1;
	return 0;
}

/* A WITH COMPONENTS whose values are not known: it is not checked. */
static int
wc_unsupported(const asn1p_constraint_t *ct) {
	asn1cnst_real_set_t set;
	unsigned int i;

	if(ct->type == ACT_CT_WCOMPS) {
		asn1constraint_real_set(ct, &set);
		return set.universe;
	}
	if(wc_is_extensible_union(ct)) return 0;
	for(i = 0; i < ct->el_count; i++)
		if(wc_unsupported(ct->elements[i])) return 1;
	return 0;
}

/* The test of one WITH COMPONENTS, for a value of the base rc_wc.base. */
static char *
rc_wcomps(const asn1p_constraint_t *ct, const char *unknown) {
	asn1cnst_real_set_t set;
	char call[96];
	int i, n = 0;

	if(!rc_wc.base) return rc_dup(unknown);
	asn1constraint_real_set(ct, &set);
	if(set.universe) return rc_dup(unknown);
	for(i = 0; i < set.n_boxes; i++) {
		set.box[n] = set.box[i];
		set.box[n].bases &= rc_wc.base;
		if(set.box[n].bases) n++;
	}
	set.n_boxes = n;
	if(!n) return rc_dup("0");
	if(rc_wc.count == rc_wc.size) {
		rc_wc.size = rc_wc.size * 2 + 4;
		rc_wc.set = realloc(rc_wc.set, rc_wc.size * sizeof(*rc_wc.set));
		if(!rc_wc.set) abort();
	}
	rc_wc.set[rc_wc.count] = set;
	if(rc_wc.wide)
		snprintf(call, sizeof(call),
			"asn_REAL_wcomps_REAL(st, &asn_wcomps_%d)", rc_wc.count);
	else
		snprintf(call, sizeof(call),
			"asn_REAL_wcomps_double(value, %d, &asn_wcomps_%d)",
			rc_wc.is_float, rc_wc.count);
	rc_wc.count++;
	return rc_dup(call);
}

static char *
rc_expr(const asn1p_constraint_t *ct, int upper) {
	unsigned int i;
	char a[96], b[96], *r;
	const char *unknown = upper ? "1" : "0";

	switch(ct->type) {
	case ACT_EL_VALUE:
		if(!rc_endpoint(ct->value, a, sizeof(a)))
			return rc_dup(unknown);
		if(ct->value->real_b2m) {
			/* the base 2 value M x 2^E (X.680 21.8): of that base only */
			if(rc_wide) {
				r = rc_b2_cmp(ct->value, "==", " && asn_REAL_is_base2(st)");
				return r ? r : rc_dup(unknown);
			}
			/* a double holds it, or no value of the type is it */
			if(asn1p_real2_cmp_double(ct->value->real_b2m,
			       ct->value->real_b2e, ct->value->value.v_double) != 0)
				return rc_dup("0");
		}
		if(asn1p_value_real_beyond(ct->value) && !rc_wide) {
			/* no double is that number */
			return rc_dup("0");
		}
		if(asn1p_value_real_beyond(ct->value) && rc_base2)
			return rc_dup(unknown);
		r = malloc(sizeof(a) + 80);
		if(!r) abort();
		snprintf(r, sizeof(a) + 80, "asn_REAL_cmp_double(value, %s) == 0", a);
		if(rc_wide && rc_base2) {
			strcat(r, " && asn_REAL_is_base2(st)");
		} else if(rc_wide) {
			char txt[96];
			/*
			 * The base 10 value of a number, by the digits of the
			 * literal as written, not by the double it rounds to.
			 */
			if(real_literal_text(ct->value, txt, sizeof(txt))
			   && !strpbrk(txt, "\"\\%")) {
				free(r);
				r = malloc(sizeof(txt) + 64);
				if(!r) abort();
				snprintf(r, sizeof(txt) + 64,
					"asn_REAL_equals_decimal(st, \"%s\")", txt);
			} else {
				strcat(r, " && !asn_REAL_is_base2(st)");
			}
		}
		return r;
	case ACT_EL_RANGE:
	case ACT_EL_LLRANGE:
	case ACT_EL_RLRANGE:
	case ACT_EL_ULRANGE: {
		int lopen = ct->type == ACT_EL_LLRANGE || ct->type == ACT_EL_ULRANGE;
		int ropen = ct->type == ACT_EL_RLRANGE || ct->type == ACT_EL_ULRANGE;
		char *lo, *hi;
		if(!ct->range_start || !ct->range_stop)
			return rc_dup(unknown);
		if(ct->range_start->type == ATV_MIN) {
			lo = rc_dup("1");
		} else if(rc_endpoint(ct->range_start, a, sizeof(a))) {
			char t[160];
			if(ct->range_start->real_b2m) {
				char *e;
				if(rc_wide) {
					e = rc_b2_cmp(ct->range_start, lopen ? ">" : ">=", "");
					if(!e) return rc_dup(unknown);
					lo = e;
				} else {
					snprintf(t, sizeof(t), "asn_REAL_cmp_double(value, %s) %s 0",
						a, rc_b2_native_op(ct->range_start, 1, lopen));
					lo = rc_dup(t);
				}
			} else if(rc_literal_cmp(ct->range_start, t, sizeof(t),
			                  lopen ? ">" : ">="))
				lo = rc_dup(t);
			else if(rc_beyond_end(ct->range_start, 1, a, sizeof(a))) {
				snprintf(t, sizeof(t),
					"asn_REAL_cmp_double(value, %s) >= 0", a);
				lo = rc_dup(t);
			} else {
				snprintf(t, sizeof(t), "asn_REAL_cmp_double(value, %s) %s 0",
					a, lopen ? ">" : ">=");
				lo = rc_dup(t);
			}
		} else {
			return rc_dup(unknown);
		}
		if(ct->range_stop->type == ATV_MAX) {
			hi = rc_dup("1");
		} else if(rc_endpoint(ct->range_stop, b, sizeof(b))) {
			char t[160];
			if(ct->range_stop->real_b2m) {
				char *e;
				if(rc_wide) {
					e = rc_b2_cmp(ct->range_stop, ropen ? "<" : "<=", "");
					if(!e) { free(lo); return rc_dup(unknown); }
					hi = e;
				} else {
					snprintf(t, sizeof(t), "asn_REAL_cmp_double(value, %s) %s 0",
						b, rc_b2_native_op(ct->range_stop, 0, ropen));
					hi = rc_dup(t);
				}
			} else if(rc_literal_cmp(ct->range_stop, t, sizeof(t),
			                  ropen ? "<" : "<="))
				hi = rc_dup(t);
			else if(rc_beyond_end(ct->range_stop, 0, b, sizeof(b))) {
				snprintf(t, sizeof(t),
					"asn_REAL_cmp_double(value, %s) <= 0", b);
				hi = rc_dup(t);
			} else {
				snprintf(t, sizeof(t), "asn_REAL_cmp_double(value, %s) %s 0",
					b, ropen ? "<" : "<=");
				hi = rc_dup(t);
			}
		} else {
			free(lo);
			return rc_dup(unknown);
		}
		return rc_and(lo, hi);
	}
	case ACT_CT_WCOMPS:
		return rc_wcomps(ct, unknown);
	case ACT_CA_SET:
	case ACT_CA_INT:
		r = rc_dup("1");
		for(i = 0; i < ct->el_count; i++)
			r = rc_and(r, rc_expr(ct->elements[i], upper));
		return r;
	case ACT_CA_UNI:
	case ACT_CA_CSV:
		r = rc_dup("0");
		for(i = 0; i < ct->el_count; i++) {
			if(ct->elements[i]->type == ACT_EL_EXT) {
				/* extensible: the values added are not known */
				if(upper) {
					free(r);
					return rc_dup("1");
				}
				continue;
			}
			r = rc_or(r, rc_expr(ct->elements[i], upper));
		}
		return r;
	case ACT_CA_EXC:
		if(ct->el_count != 2)
			return rc_dup(unknown);
		return rc_and(rc_expr(ct->elements[0], upper),
			rc_not(rc_expr(ct->elements[1], !upper)));
	case ACT_CA_AEX:
		if(ct->el_count != 1)
			return rc_dup(unknown);
		return rc_not(rc_expr(ct->elements[0], !upper));
	default:
		return rc_dup(unknown);
	}
}

/*
 * The single values (X.680 51.2) of a SEQUENCE OF, SET OF, SEQUENCE, SET,
 * CHOICE, BIT STRING, OCTET STRING, OBJECT IDENTIFIER, RELATIVE-OID,
 * UTCTime or GeneralizedTime type,
 * with unions, intersections and EXCEPT (50), as a C expression.  A value is
 * compared by its DER octets (asn_single_value, constraints.c).
 */
static int
sv_type(asn1p_expr_type_e etype) {
	switch(etype) {
	case ASN_CONSTR_SEQUENCE:
	case ASN_CONSTR_SEQUENCE_OF:
	case ASN_CONSTR_SET:
	case ASN_CONSTR_SET_OF:
	case ASN_CONSTR_CHOICE:
	case ASN_BASIC_BIT_STRING:
	case ASN_BASIC_OCTET_STRING:
	case ASN_BASIC_OBJECT_IDENTIFIER:
	case ASN_BASIC_RELATIVE_OID:
	case ASN_BASIC_UTCTime:
	case ASN_BASIC_GeneralizedTime:
		return 1;
	default:
		return 0;
	}
}

/* A single value of the constraint, not of its SIZE or inner constraints */
static int
sv_has_value(const asn1p_constraint_t *ct) {
	unsigned int i;

	if(ct->type == ACT_CT_SIZE || ct->type == ACT_CT_FROM
	   || ct->type == ACT_CT_WCOMP || ct->type == ACT_CT_WCOMPS
	   || ct->type == ACT_CA_CRC)
		return 0;
	/* evaluated ranges may have taken the single values in: random
	 * filling takes their ends */
	if(ct->type == ACT_EL_VALUE || ct->_evaluated) return 1;
	for(i = 0; i < ct->el_count; i++)
		if(sv_has_value(ct->elements[i])) return 1;
	return 0;
}

struct sv_build {
	arg_t *arg;
	asn1p_expr_type_e etype;
	abuf *decls;		/* the texts of the values */
	int count;
	int bits;		/* the check needs the size of a BIT STRING */
	int zones;		/* it needs to know if a time is local */
	int local;		/* the value of the last sv_decl() is one */
};

/* One warning for each type or member whose values are not all checked */
int
asn1c_constraint_has_single_value(const asn1p_constraint_t *ct) {
	return sv_has_value(ct);
}

static void
sv_warn_text(arg_t *arg, const asn1p_constraint_t *ct, const char *head,
		const char *why) {
	static struct warned {
		const asn1p_module_t *mod;
		int line;
		struct warned *next;
	} *list;
	struct warned *w;

	for(w = list; w; w = w->next)
		if(w->mod == arg->expr->module && w->line == arg->expr->_lineno)
			return;
	w = malloc(sizeof(*w));
	if(!w) return;
	w->mod = arg->expr->module;
	w->line = arg->expr->_lineno;
	w->next = list;
	list = w;
	WARNING("%s at line %d: the generated code %s the single "
		"values of this constraint at line %d (X.680 51.2): %s",
		arg->expr->Identifier ? arg->expr->Identifier : "A component",
		arg->expr->_lineno, head, ct->_lineno, why);
}

static void
sv_warn(arg_t *arg, const asn1p_constraint_t *ct, const char *why) {
	sv_warn_text(arg, ct, "does not check", why);
}

/*
 * The length of the value in a SIZE constraint (X.680 51.5), as a test of the
 * number `n`, or NULL where the type or the constraint is not handled.
 */
static char *sv_bits(struct sv_build *b, const asn1p_constraint_t *ct,
		int upper);

static char *
sv_size(struct sv_build *b, const asn1p_constraint_t *ct, int upper) {
	const char *n;
	asn1cnst_range_t *r;
	char *s = NULL;

	switch(b->etype) {
	case ASN_CONSTR_SEQUENCE_OF:
	case ASN_CONSTR_SET_OF:
		n = "((const asn_anonymous_set_ *)sptr)->count";
		break;
	case ASN_BASIC_OCTET_STRING:
		n = "((const OCTET_STRING_t *)sptr)->size";
		break;
	case ASN_BASIC_BIT_STRING:
		return sv_bits(b, ct, upper);
	default:
		return NULL;
	}
	r = asn1constraint_compute_constraint_range(b->arg->expr->Identifier,
		b->etype, ct, ACT_CT_SIZE, 0, 0, 0);
	if(r && !r->incompatible && !r->empty_constraint && !r->extensible) {
		abuf *ab = emit_range_comparison_code(r, n, 0, -1, 0);
		if(ab->length) {
			s = malloc(ab->length + 3);
			if(!s) abort();
			sprintf(s, "(%s)", ab->buffer);
		}
		abuf_free(ab);
	}
	if(r) asn1constraint_range_free(r);
	return s;
}
/*
 * A range or FROM, and a part of a union which names no value (SIZE, inner
 * subtyping), admit values which a list of single values does not have.
 */
static int
sv_has_range(const asn1p_constraint_t *ct) {
	unsigned int i;

	if(ct->type == ACT_CT_SIZE || ct->type == ACT_CT_WCOMP
	   || ct->type == ACT_CT_WCOMPS || ct->type == ACT_CA_CRC)
		return 0;
	if(ct->type == ACT_CT_FROM || ct->type == ACT_EL_TYPE
	   || ct->type == ACT_EL_RANGE || ct->type == ACT_EL_LLRANGE
	   || ct->type == ACT_EL_RLRANGE || ct->type == ACT_EL_ULRANGE)
		return 1;
	for(i = 0; i < ct->el_count; i++) {
		if((ct->type == ACT_CA_UNI || ct->type == ACT_CA_CSV)
		   && ct->elements[i]->type != ACT_EL_EXT
		   && !sv_has_value(ct->elements[i]))
			return 1;
		if(sv_has_range(ct->elements[i])) return 1;
	}
	return 0;
}

/* The value as the C literal "<d>...</d>" of its XER document */
static void
sv_literal(abuf *ab, const char *text) {
	const unsigned char *p;

	abuf_str(ab, "\"<d>");
	for(p = (const unsigned char *)text; *p; p++) {
		if(*p == '"' || *p == '\\' || *p == '?' || *p < 0x20
		   || *p >= 0x7f)
			abuf_printf(ab, "\\%03o", *p);
		else
			abuf_printf(ab, "%c", *p);
	}
	abuf_str(ab, "</d>\"");
}

/*
 * The literals of the values written in the constraint of a value of the
 * type of memb, appended to list: random filling takes one of them.
 */
void
asn1c_single_value_literals(arg_t *arg, asn1p_expr_t *memb,
		const asn1p_constraint_t *ct, char ***list, size_t *count) {
	unsigned int i;

	if(ct->type == ACT_CT_SIZE || ct->type == ACT_CT_FROM
	   || ct->type == ACT_CT_WCOMP || ct->type == ACT_CT_WCOMPS
	   || ct->type == ACT_CA_CRC)
		return;
	if(ct->type == ACT_EL_VALUE && ct->value) {
		const char *why = NULL;
		arg_t at = *arg;
		char *text, **l;
		abuf *ab;
		size_t n;

		at.expr = memb;
		text = asn1c_single_value_xer(&at, ct->value, ct->module, &why);
		if(!text) return;
		ab = abuf_new();
		sv_literal(ab, text);
		free(text);
		for(n = 0; n < *count; n++)
			if(!strcmp((*list)[n], ab->buffer)) break;
		l = n == *count ? realloc(*list, (n + 1) * sizeof(*l)) : NULL;
		if(l) {
			*list = l;
			l[n] = strdup(ab->buffer);
			*count = n + 1;
		}
		abuf_free(ab);
	}
	for(i = 0; i < ct->el_count; i++)
		asn1c_single_value_literals(arg, memb, ct->elements[i],
			list, count);
}

/*
 * The XER text of one element of a list: an INTEGER (its lower bound, or 0),
 * an OCTET STRING or a character string without characters. NULL for others.
 */
static char *
sl_element(arg_t *arg, asn1p_expr_t *e) {
	asn1p_expr_t *t = e ? WITH_MODULE_NAMESPACE(e->module, ns,
		asn1f_find_terminal_type_ex(arg->asn, ns, e)) : NULL;
	const char *tag, *value = "";
	char number[32];

	if(!t) return NULL;
	if(t->expr_type == ASN_BASIC_INTEGER) {
		asn1cnst_range_t *range = asn1constraint_compute_constraint_range(
			e->Identifier, ASN_BASIC_INTEGER, e->combined_constraints,
			ACT_EL_RANGE, 0, 0, 0);
		intmax_t v = 0;
		if(range && !range->incompatible && !range->empty_constraint) {
			if(range->left.type == ARE_VALUE && range->left.value > 0)
				v = range->left.value;
			else if(range->right.type == ARE_VALUE
				&& range->right.value < 0)
				v = range->right.value;
		}
		if(range) asn1constraint_range_free(range);
		snprintf(number, sizeof(number), "%jd", v);
		value = number;
	} else if(t->expr_type != ASN_BASIC_OCTET_STRING
		  && !(t->expr_type & ASN_STRING_MASK)) {
		return NULL;
	}
	if(e->Identifier && e->Identifier[0])
		tag = e->Identifier;
	else if(e->expr_type == A1TC_REFERENCE && e->reference)
		tag = e->reference->components[e->reference->comp_count - 1].name;
	else
		tag = asn1c_make_identifier(0, 0,
			ASN_EXPR_TYPE2STR(e->expr_type), 0);
	return asn1c_strprintf("<%s>%s</%s>", tag, value, tag);
}

/* A character of the permitted alphabet which XER text holds as it is */
static int
sl_char(const asn1cnst_range_t *from, asn1p_expr_type_e etype) {
	static const char plain[] = "a1A0.";
	const char *p;
	unsigned int i, n;

	if(!from || from->incompatible || from->empty_constraint)
		return etype == ASN_STRING_NumericString ? '1' : 'a';
	n = from->el_count ? from->el_count : 1;
	for(p = plain; *p; p++) {
		for(i = 0; i < n; i++) {
			const asn1cnst_range_t *r = from->el_count
				? from->elements[i] : from;
			if(r->left.type == ARE_VALUE && r->right.type == ARE_VALUE
			   && *p >= r->left.value && *p <= r->right.value)
				return *p;
		}
	}
	for(i = 0; i < n; i++) {
		const asn1cnst_range_t *r = from->el_count
			? from->elements[i] : from;
		asn1c_integer_t c;
		if(r->left.type != ARE_VALUE || r->right.type != ARE_VALUE)
			continue;
		for(c = r->left.value; c <= r->right.value && c < 0x7f; c++)
			if(c > 0x20 && c != '<' && c != '&' && c != '>')
				return (int)c;
	}
	return 0;
}

/*
 * The literals of some values of a string whose value set names none, only a
 * SIZE or a permitted alphabet (X.680 51.5, 51.7): random filling tries them.
 * The check of the set says which of them it has.
 */
void
asn1c_size_from_literals(arg_t *arg, asn1p_expr_t *memb,
		const asn1p_constraint_t *ct, char ***list, size_t *count) {
	asn1p_expr_t *t = asn1f_find_terminal_type_ex(arg->asn, arg->ns, memb);
	asn1cnst_range_t *size, *from = NULL;
	intmax_t len[2] = { 1, -1 };
	const char *unit;
	char one[2] = { 0, 0 };
	char *element = NULL;
	intmax_t longest = 1024;
	size_t i;

	if(!t) return;
	if(t->expr_type == ASN_CONSTR_SEQUENCE_OF
	   || t->expr_type == ASN_CONSTR_SET_OF) {
		element = sl_element(arg, TQ_FIRST(&t->members));
		if(!element) return;
		unit = element;
		longest = 64;
	} else if(t->expr_type == ASN_BASIC_OCTET_STRING) {
		unit = "00";
	} else if(t->expr_type == ASN_BASIC_BIT_STRING) {
		unit = "0";
	} else if(t->expr_type & ASN_STRING_MASK) {
		/* (UTF8String has the characters of UniversalString) */
		from = asn1constraint_compute_constraint_range(
			memb->Identifier,
			(t->expr_type & ASN_STRING_KM_MASK)
				? t->expr_type : ASN_STRING_UniversalString,
			ct, ACT_CT_FROM, 0, 0, 0);
		one[0] = (char)sl_char(from, t->expr_type);
		if(from) asn1constraint_range_free(from);
		if(!one[0]) return;
		unit = one;
	} else {
		return;
	}
	size = asn1constraint_compute_constraint_range(memb->Identifier,
		t->expr_type, ct, ACT_CT_SIZE, 0, 0, 0);
	if(size && !size->incompatible && !size->empty_constraint) {
		if(size->left.type == ARE_VALUE) len[0] = size->left.value;
		if(size->right.type == ARE_VALUE) len[1] = size->right.value;
	}
	if(size) asn1constraint_range_free(size);

	for(i = 0; i < 2; i++) {
		abuf *text, *ab;
		char **l;
		intmax_t k;
		size_t n;

		if(len[i] < 0 || len[i] > longest) continue;
		text = abuf_new();
		abuf_str(text, "");
		for(k = 0; k < len[i]; k++)
			abuf_str(text, unit);
		ab = abuf_new();
		sv_literal(ab, text->buffer);
		abuf_free(text);
		for(n = 0; n < *count; n++)
			if(!strcmp((*list)[n], ab->buffer)) break;
		l = n == *count ? realloc(*list, (n + 1) * sizeof(*l)) : NULL;
		if(l) {
			*list = l;
			l[n] = strdup(ab->buffer);
			*count = n + 1;
		}
		abuf_free(ab);
	}
	free(element);
}

/* The XER text of the value of `ct` as a C array v<N> in b->decls */
static int
sv_decl(struct sv_build *b, const asn1p_constraint_t *ct, const char **why) {
	char *text = asn1c_single_value_xer(b->arg, ct->value, ct->module, why);

	if(!text) return -1;
	b->local = !strpbrk(text, "Z+-");
	/* one indentation tab: the text is put into the function body */
	abuf_printf(b->decls, "%sstatic const char v%d[] = ",
		b->count ? "\t" : "", b->count);
	sv_literal(b->decls, text);
	abuf_printf(b->decls, ";\n");
	free(text);
	return b->count++;
}

/* The single values written, not those of SIZE or inner constraints */
static void
sv_collect(struct sv_build *b, const asn1p_constraint_t *ct) {
	const char *why = NULL;
	unsigned int i;

	if(ct->type == ACT_CT_SIZE || ct->type == ACT_CT_WCOMP
	   || ct->type == ACT_CT_WCOMPS || ct->type == ACT_CA_CRC)
		return;
	if(ct->type == ACT_EL_VALUE && ct->value)
		(void)sv_decl(b, ct, &why);
	for(i = 0; i < ct->el_count; i++)
		sv_collect(b, ct->elements[i]);
}

/* Ends b->decls with the list of the values declared in it */
static void
sv_list(struct sv_build *b, abuf **listed) {
	int i;

	if(!b->count) {
		abuf_free(b->decls);
		return;
	}
	abuf_printf(b->decls, "static const char *const values[] = {");
	for(i = 0; i < b->count; i++)
		abuf_printf(b->decls, "%sv%d", i ? ", " : " ", i);
	abuf_printf(b->decls, " };\n");
	*listed = b->decls;
}

/* A part of the constraint is of the given type */
static int
sv_has_part(const asn1p_constraint_t *ct, enum asn1p_constraint_type_e type) {
	unsigned int i;

	if(ct->type == type) return 1;
	for(i = 0; i < ct->el_count; i++)
		if(sv_has_part(ct->elements[i], type)) return 1;
	return 0;
}

/* The ends of the ranges of an INTEGER, as values for random filling */
static void
sv_collect_ends(struct sv_build *b, const asn1p_constraint_t *ct) {
	unsigned int i;
	int k;

	if(ct->type == ACT_CT_SIZE || ct->type == ACT_CT_WCOMP
	   || ct->type == ACT_CT_WCOMPS || ct->type == ACT_CA_CRC)
		return;
	for(i = 0; i < ct->el_count; i++)
		sv_collect_ends(b, ct->elements[i]);
	for(k = 0; k < 2; k++) {
		const asn1p_value_t *v = k ? ct->range_stop : ct->range_start;
		asn1c_integer_t n;
		if(!v || v->type != ATV_INTEGER) continue;
		n = v->value.v_integer;
		/* "1<..<9": the end itself is not in the range */
		if(ct->type == ACT_EL_ULRANGE
		   || ct->type == (k ? ACT_EL_RLRANGE : ACT_EL_LLRANGE))
			n += k ? -1 : 1;
		abuf_printf(b->decls, "%sstatic const char v%d[] = \"<d>%s</d>\";\n",
			b->count ? "\t" : "", b->count, asn1p_itoa(n));
		b->count++;
	}
}

/* As rc_expr(): `upper` admits everything where a part is not known */
static char *
sv_expr(struct sv_build *b, const asn1p_constraint_t *ct, int upper) {
	const char *unknown = upper ? "1" : "0";
	unsigned int i;
	char *r;

	switch(ct->type) {
	case ACT_EL_VALUE: {
		const char *why = NULL;
		char expr[160];
		const char *zone = "";
		int v = sv_decl(b, ct, &why);
		if(v < 0) {
			sv_warn(b->arg, ct, why);
			return rc_dup(unknown);
		}
		/*
		 * A local time is not the value with "Z" (X.680 46). The
		 * encodings write it with "Z" (X.690 11.7.1), though, so a
		 * local value listed admits the time with "Z" which is the
		 * same here, and excludes only a local one (EXCEPT).
		 */
		if(b->etype == ASN_BASIC_GeneralizedTime) {
			if(!b->local) zone = "!local && ";
			else if(!upper) zone = "local && ";
		}
		if(*zone) b->zones = 1;
		/*
		 * With a local time inside, only "another value" is certain:
		 * nothing is excluded by it (EXCEPT).
		 */
		if(asn1c_local_time_inside) {
			sv_warn_text(b->arg, ct, upper ? "may not tell apart all of"
				: "does not check", "a time with \"Z\" may be taken "
				"for the local one, depending on the time zone of "
				"the machine (X.680 46.2)");
			if(!upper) return rc_dup("0");
		}
		snprintf(expr, sizeof(expr), "%sasn_single_value(td, sptr, &der, "
			"v%d, sizeof(v%d) - 1) %s 0",
			zone, v, v, upper ? "!=" : ">");
		return rc_dup(expr);
	}
	case ACT_CT_SIZE:
		r = sv_size(b, ct, upper);
		return r ? r : rc_dup(unknown);
	case ACT_CA_SET:
	case ACT_CA_INT:
		r = rc_dup("1");
		for(i = 0; i < ct->el_count; i++)
			r = rc_and(r, sv_expr(b, ct->elements[i], upper));
		return r;
	case ACT_CA_UNI:
	case ACT_CA_CSV:
		r = rc_dup("0");
		for(i = 0; i < ct->el_count; i++) {
			if(ct->elements[i]->type == ACT_EL_EXT) {
				/* extensible: the values added are not known */
				if(upper) {
					free(r);
					return rc_dup("1");
				}
				continue;
			}
			r = rc_or(r, sv_expr(b, ct->elements[i], upper));
		}
		return r;
	case ACT_CA_EXC:
		if(ct->el_count != 2)
			return rc_dup(unknown);
		return rc_and(sv_expr(b, ct->elements[0], upper),
			rc_not(sv_expr(b, ct->elements[1], !upper)));
	case ACT_CA_AEX:
		if(ct->el_count != 1)
			return rc_dup(unknown);
		return rc_not(sv_expr(b, ct->elements[0], !upper));
	default:
		return rc_dup(unknown);
	}
}

/* The type has a NamedBitList (X.680 22) */
static int
sv_named_bits(arg_t *arg) {
	asn1p_expr_t *t = asn1f_find_terminal_type_ex(arg->asn, arg->ns,
		arg->expr);
	asn1p_expr_t *v;

	if(!t) return 0;
	TQ_FOR(v, &(t->members), next)
		if(v->expr_type != A1TC_EXTENSIBLE) return 1;
	return 0;
}

/* Take the trailing 0 bits off `size` of the BIT STRING st */
static void
sv_emit_trim(arg_t *arg) {
	OUT("/* X.680 22.7: trailing 0 bits of a named bit list may be added"
		" or removed */\n");
	OUT("while(size && !(st->buf[(size - 1) / 8] & (0x80 >> ((size - 1) %% 8))))\n");
	OUT("\tsize--;\n");
}

/* `size` of a BIT STRING in bits */
static void
sv_emit_bits(arg_t *arg) {
	OUT("const BIT_STRING_t *st = (const BIT_STRING_t *)sptr;\n");
	OUT("size_t size = st->size ? 8 * st->size - (st->bits_unused & 0x07)"
		" : 0;\n");
	OUT("(void)size;\n");
	if(sv_named_bits(arg)) sv_emit_trim(arg);
}

/*
 * Emit "static int asn_value_set_N(td, sptr)" for the single values of the
 * constraint. Returns N, or -1 where there is nothing to check.
 */
static int
sv_emit(arg_t *arg, asn1p_expr_type_e etype, const asn1p_constraint_t *ct,
		abuf **listed) {
	static int next;
	struct sv_build b;
	char *e;
	int n = -1;

	*listed = NULL;
	if(!sv_has_value(ct)) return -1;
	b.arg = arg;
	b.etype = etype;
	b.decls = abuf_new();
	b.count = 0;
	b.bits = 0;
	b.zones = 0;
	if(!sv_type(etype)) {
		/*
		 * Checked elsewhere; random filling takes the values of an
		 * INTEGER, an ENUMERATED or a string which no range adds to.
		 */
		if((etype == ASN_BASIC_INTEGER
		    || etype == ASN_BASIC_ENUMERATED
		    || (etype & ASN_STRING_MASK))
		   && !sv_has_range(ct)) {
			sv_collect(&b, ct);
		} else if(etype == ASN_BASIC_INTEGER
			  && !sv_has_part(ct, ACT_EL_EXT)
			  && !sv_has_part(ct, ACT_CA_CSV)) {
			/*
			 * A draw from the bounds of "(1..10 | 500)" would
			 * mostly be no value: take a value written, or an end
			 * of a range. An extensible constraint admits any.
			 */
			sv_collect(&b, ct);
			sv_collect_ends(&b, ct);
		}
		sv_list(&b, listed);
		return -1;
	}
	e = sv_expr(&b, ct, 1);
	if(strcmp(e, "1")) {
		int save_target = arg->target->target;
		n = next++;
		REDIR(OT_CTABLES);
		OUT("static int asn_value_set_%d(const asn_TYPE_descriptor_t *td, "
			"const void *sptr) {\n", n);
		INDENT(+1);
		if(b.decls->length) {
			/* the indentation of the line which follows */
			abuf_printf(b.decls, "\t");
			OUT("%s", b.decls->buffer);
		}
		OUT("asn_value_octets_t der = {0, 0, 0};\n");
		OUT("int r;\n");
		if(b.bits) sv_emit_bits(arg);
		if(b.zones) {
			OUT("const OCTET_STRING_t *t = (const OCTET_STRING_t *)sptr;\n");
			OUT("int local = !t->size || !(memchr(t->buf, 'Z', t->size)\n");
			OUT("\t|| memchr(t->buf, '+', t->size)\n");
			OUT("\t|| memchr(t->buf, '-', t->size));\n");
		}
		OUT("\n");
		OUT("(void)td; (void)sptr;\n");
		OUT("r = %s;\n", e);
		OUT("asn_value_octets_free(&der);\n");
		OUT("return r;\n");
		INDENT(-1);
		OUT("}\n");
		OUT("\n");
		REDIR(save_target);
	}
	free(e);
	if(sv_has_range(ct))
		abuf_free(b.decls);
	else
		sv_list(&b, listed);
	return n;
}

/* Random filling takes a value of the list which sv_emit() gave */
static void
sv_emit_fill(arg_t *arg, abuf *listed) {
	const char *line, *end;

	OUT("if(ctfailcb == asn_value_fill_request) {\n");
	INDENT(+1);
	for(line = listed->buffer; (end = strchr(line, '\n')); line = end + 1) {
		if(*line == '\t') line++;
		OUT("%.*s\n", (int)(end - line), line);
	}
	OUT("asn_value_fill_t *fill = (asn_value_fill_t *)app_key;\n");
	OUT("fill->values = values;\n");
	OUT("fill->count = sizeof(values) / sizeof(values[0]);\n");
	OUT("return 0;\n");
	INDENT(-1);
	OUT("}\n");
	abuf_free(listed);
}

/*
 * The sizes which a constraint permits (X.680 50.2, 51.5) as ordered ranges.
 * The computed range (r_size) ignores EXCEPT and does not hold every gap of a
 * union, the PER range of a list is one range; the check of a value must
 * hold them all.
 */
#define SZ_MAX 128
struct sizes {
	int n;
	struct { asn1c_integer_t lo, hi; } r[SZ_MAX + 1];
};

static void
sz_all(struct sizes *s, int all) {
	s->n = all;
	s->r[0].lo = 0;
	s->r[0].hi = ASN_INTEGER_MAX;
}

/* Add the range to the set; -1 if the set is full */
static int
sz_add(struct sizes *s, asn1c_integer_t lo, asn1c_integer_t hi) {
	int i = 0, j;

	while(i < s->n && s->r[i].hi < lo && s->r[i].hi < lo - 1) i++;
	for(j = i; j < s->n
		&& (s->r[j].lo <= hi || s->r[j].lo - 1 <= hi); j++) {
		if(s->r[j].lo < lo) lo = s->r[j].lo;
		if(s->r[j].hi > hi) hi = s->r[j].hi;
	}
	if(i == j && s->n == SZ_MAX) return -1;
	memmove(&s->r[i + 1], &s->r[j], (s->n - j) * sizeof(s->r[0]));
	s->r[i].lo = lo;
	s->r[i].hi = hi;
	s->n += i + 1 - j;
	return 0;
}

static void
sz_not(struct sizes *s) {
	struct sizes in = *s;
	asn1c_integer_t lo = 0;
	int i;

	s->n = 0;
	for(i = 0; i < in.n; i++) {
		if(in.r[i].lo > lo) {
			s->r[s->n].lo = lo;
			s->r[s->n++].hi = in.r[i].lo - 1;
		}
		if(in.r[i].hi == ASN_INTEGER_MAX) return;
		lo = in.r[i].hi + 1;
	}
	s->r[s->n].lo = lo;
	s->r[s->n++].hi = ASN_INTEGER_MAX;
}

static int
sz_and(struct sizes *a, const struct sizes *b) {
	struct sizes out;
	int i = 0, j = 0;

	out.n = 0;
	while(i < a->n && j < b->n) {
		asn1c_integer_t lo = a->r[i].lo > b->r[j].lo ? a->r[i].lo
							      : b->r[j].lo;
		asn1c_integer_t hi = a->r[i].hi < b->r[j].hi ? a->r[i].hi
							      : b->r[j].hi;
		if(lo <= hi && sz_add(&out, lo, hi)) return -1;
		if(a->r[i].hi < b->r[j].hi) i++;
		else j++;
	}
	*a = out;
	return 0;
}

/*
 * The sizes of ct, or with `inner` the values of the constraint of a SIZE.
 * Where ct is not understood (an extension marker, another kind of
 * constraint) every size is in the set (`upper`), or none is (!upper, for
 * what follows EXCEPT).  Without `exclude` an EXCEPT is ignored.
 */
static void
sz_walk(const asn1p_constraint_t *ct, int inner, int upper, int exclude,
	struct sizes *out) {
	struct sizes part;
	asn1c_integer_t lo, hi;
	unsigned int i;

	switch(ct->type) {
	case ACT_CT_SIZE:
		if(inner || ct->el_count != 1) break;
		sz_walk(ct->elements[0], 1, upper, exclude, out);
		return;
	case ACT_EL_VALUE:
		if(!inner || !ct->value || ct->value->type != ATV_INTEGER)
			break;
		out->n = 0;
		lo = ct->value->value.v_integer;
		if(lo >= 0) sz_add(out, lo, lo);
		return;
	case ACT_EL_RANGE:
	case ACT_EL_LLRANGE:
	case ACT_EL_RLRANGE:
	case ACT_EL_ULRANGE:
		if(!inner || !ct->range_start || !ct->range_stop) break;
		if(ct->range_start->type == ATV_MIN) {
			lo = 0;
		} else if(ct->range_start->type == ATV_INTEGER) {
			lo = ct->range_start->value.v_integer;
			if(ct->type == ACT_EL_LLRANGE
			   || ct->type == ACT_EL_ULRANGE) {
				if(lo == ASN_INTEGER_MAX) break;
				lo++;
			}
		} else {
			break;
		}
		if(ct->range_stop->type == ATV_MAX) {
			hi = ASN_INTEGER_MAX;
		} else if(ct->range_stop->type == ATV_INTEGER) {
			hi = ct->range_stop->value.v_integer;
			if(ct->type == ACT_EL_RLRANGE
			   || ct->type == ACT_EL_ULRANGE) {
				if(hi == ASN_INTEGER_MIN) break;
				hi--;
			}
		} else {
			break;
		}
		out->n = 0;
		if(lo < 0) lo = 0;
		if(lo <= hi) sz_add(out, lo, hi);
		return;
	case ACT_CA_SET:
	case ACT_CA_INT:
		sz_all(out, 1);
		for(i = 0; i < ct->el_count; i++) {
			sz_walk(ct->elements[i], inner, upper, exclude, &part);
			if(sz_and(out, &part)) goto unknown;
		}
		return;
	case ACT_CA_UNI:
	case ACT_CA_CSV:
		for(i = 0; i < ct->el_count; i++)
			if(ct->elements[i]->type == ACT_EL_EXT) goto unknown;
		out->n = 0;
		for(i = 0; i < ct->el_count; i++) {
			int k;
			sz_walk(ct->elements[i], inner, upper, exclude, &part);
			for(k = 0; k < part.n; k++)
				if(sz_add(out, part.r[k].lo, part.r[k].hi))
					goto unknown;
		}
		return;
	case ACT_CA_EXC:
		if(ct->el_count != 2) break;
		sz_walk(ct->elements[0], inner, upper, exclude, out);
		if(!exclude) return;
		sz_walk(ct->elements[1], inner, !upper, exclude, &part);
		sz_not(&part);
		if(sz_and(out, &part)) goto unknown;
		return;
	case ACT_CA_AEX:
		if(ct->el_count != 1) break;
		if(!exclude) {
			sz_all(out, 1);
			return;
		}
		sz_walk(ct->elements[0], inner, !upper, exclude, out);
		sz_not(out);
		if(out->n > SZ_MAX) goto unknown;
		return;
	default:
		break;
	}
unknown:
	sz_all(out, upper);
}

/* Do the exclusions written in ct change the set of its sizes? Fills `out` */
static int
sz_excluded(const asn1p_constraint_t *ct, int inner, int upper,
	    struct sizes *out) {
	struct sizes all;
	int i;

	sz_walk(ct, inner, upper, 1, out);
	sz_walk(ct, inner, upper, 0, &all);
	if(out->n != all.n) return 1;
	for(i = 0; i < all.n; i++)
		if(out->r[i].lo != all.r[i].lo || out->r[i].hi != all.r[i].hi)
			return 1;
	return 0;
}

/* Is `size` in the set, as a C expression */
static void
sz_expr(const struct sizes *s, abuf *ab) {
	int i, terms = 0;

	for(i = 0; i < s->n; i++) {
		asn1c_integer_t lo = s->r[i].lo, hi = s->r[i].hi;
		const char *size;
		if(lo > INT64_MAX) continue;	/* no value is so long */
		size = (lo > 0xffffffffLL || (hi > 0xffffffffLL && hi <= INT64_MAX))
			? "(uint64_t)size" : "size";
		abuf_str(ab, terms++ ? " || (" : "(");
		if(lo == hi) {
			abuf_printf(ab, "%s == %s", size, asn1p_itoa(lo));
		} else {
			if(lo > 0)
				abuf_printf(ab, "%s >= %s", size, asn1p_itoa(lo));
			if(hi <= INT64_MAX) {
				if(lo > 0) abuf_str(ab, " && ");
				abuf_printf(ab, "%s <= %s", size, asn1p_itoa(hi));
			} else if(lo == 0) {
				abuf_str(ab, "1");
			}
		}
		abuf_str(ab, ")");
	}
	if(!terms) abuf_str(ab, "0");
}

/* A SIZE of a BIT STRING beside single values (X.680 50.2, 51.5) */
static char *
sv_bits(struct sv_build *b, const asn1p_constraint_t *ct, int upper) {
	struct sizes s;
	abuf *ab;
	char *r;

	sz_walk(ct, 0, upper, 1, &s);
	if(s.n && sv_named_bits(b->arg)) {
		/*
		 * X.680 22.7: `size` is the length to the last 1 bit, and the
		 * value also has each longer one. It is in the set if one of
		 * these lengths is permitted; it is surely excluded (`upper`
		 * is 0) only if all of them are.
		 */
		if(upper) {
			s.r[0].hi = s.r[s.n - 1].hi;
			s.r[0].lo = 0;
			s.n = 1;
		} else if(s.r[s.n - 1].hi == ASN_INTEGER_MAX) {
			s.r[0] = s.r[s.n - 1];
			s.n = 1;
		} else {
			s.n = 0;
		}
	}
	if(s.n == 1 && s.r[0].lo == 0 && s.r[0].hi == ASN_INTEGER_MAX)
		return rc_dup("1");
	if(!s.n) return rc_dup("0");
	b->bits = 1;
	ab = abuf_new();
	sz_expr(&s, ab);
	r = malloc(ab->length + 3);
	if(!r) abort();
	sprintf(r, "(%s)", ab->buffer);
	abuf_free(ab);
	return r;
}

static int
sz_same(const struct sizes *a, const struct sizes *b) {
	int i;

	if(a->n != b->n) return 0;
	for(i = 0; i < a->n; i++)
		if(a->r[i].lo != b->r[i].lo || a->r[i].hi != b->r[i].hi)
			return 0;
	return 1;
}

/* Is there an EXCEPT in what an EXCEPT takes away? */
static int
sz_nested(const asn1p_constraint_t *ct, int taken) {
	unsigned int i;

	if(taken && (ct->type == ACT_CA_EXC || ct->type == ACT_CA_AEX))
		return 1;
	for(i = 0; i < ct->el_count; i++)
		if(sz_nested(ct->elements[i],
			     taken || ct->type == ACT_CA_AEX
				     || (ct->type == ACT_CA_EXC && i)))
			return 1;
	return 0;
}

/* The sizes of the range which is computed for the check */
static void
sz_range(const asn1cnst_range_t *r, struct sizes *s) {
	int i;

	s->n = 0;
	for(i = 0; i < (r->el_count ? r->el_count : 1); i++) {
		const asn1cnst_range_t *e = r->el_count ? r->elements[i] : r;
		asn1c_integer_t lo = e->left.type == ARE_MIN || e->left.value < 0
					     ? 0 : e->left.value;
		asn1c_integer_t hi = e->right.type == ARE_MAX
					     ? ASN_INTEGER_MAX : e->right.value;
		if(lo <= hi && sz_add(s, lo, hi)) {
			sz_all(s, 1);
			return;
		}
	}
}

/* Is the set that of the range? */
static int
sz_is_range(const struct sizes *s, const asn1cnst_range_t *r) {
	struct sizes c;

	if(r->empty_constraint || r->incompatible) return 0;
	sz_range(r, &c);
	return sz_same(&c, s);
}

/* Is each size of a in b? */
static int
sz_within(const struct sizes *a, const struct sizes *b) {
	int i, k;

	for(i = 0; i < a->n; i++) {
		for(k = 0; k < b->n; k++)
			if(b->r[k].lo <= a->r[i].lo && a->r[i].hi <= b->r[k].hi)
				break;
		if(k == b->n) return 0;
	}
	return 1;
}

/* Is the set the one range which PER has of the sizes? */
static int
sz_is_per_range(arg_t *arg, asn1p_expr_type_e etype,
		const asn1p_constraint_t *ct, const struct sizes *s) {
	asn1cnst_range_t *r;
	struct sizes per;
	int same = 0;

	r = asn1constraint_compute_PER_range(arg->expr->Identifier, etype, ct,
		ACT_CT_SIZE, 0, 0, 0);
	if(r && !r->incompatible && !r->empty_constraint) {
		if(r->extensible) {
			same = 1;
		} else {
			sz_all(&per, 1);
			if(r->left.type == ARE_VALUE && r->left.value > 0)
				per.r[0].lo = r->left.value;
			if(r->right.type == ARE_VALUE)
				per.r[0].hi = r->right.value;
			same = sz_same(&per, s);
		}
	}
	if(r) asn1constraint_range_free(r);
	return same;
}

/*
 * The sizes of a value of the type, where the computed range or the one range
 * of the skeletons does not say them all, and the SIZE constraint is not
 * extensible (else the check stays as lenient as for every extensible SIZE).
 * Returns 0 if there is nothing to add, 2 if the set is to be checked in
 * place of the computed range: that one ignores an EXCEPT in what is taken
 * away, and so refuses permitted sizes.
 */
static int
sz_of_type(arg_t *arg, asn1p_expr_type_e etype, const asn1p_constraint_t *ct,
	   struct sizes *out) {
	asn1cnst_range_t *r;
	struct sizes computed, least;
	int excluded, nested, ret = 0;

	switch(etype) {
	case ASN_BASIC_BIT_STRING:
	case ASN_BASIC_OCTET_STRING:
	case ASN_CONSTR_SEQUENCE_OF:
	case ASN_CONSTR_SET_OF:
		break;
	default:
		if(!(etype & ASN_STRING_MASK)) return 0;
	}
	excluded = sz_excluded(ct, 0, 1, out);
	nested = sz_nested(ct, 0);
	/* every size: nothing is known to be refused */
	if(out->n == 1 && out->r[0].lo == 0 && out->r[0].hi == ASN_INTEGER_MAX
	   && !nested)
		return 0;
	r = asn1constraint_compute_constraint_range(arg->expr->Identifier,
		etype, ct, ACT_CT_SIZE, 0, 0, 0);
	if(r && r->extensible) {
		asn1constraint_range_free(r);
		return 0;
	}
	/* a range from 0 to MAX is dropped with all its gaps, see r_size */
	if(!r || r->incompatible
	   || (!r->empty_constraint && r->left.value == 0
	       && r->right.type == ARE_MAX)) sz_all(&computed, 1);
	else if(r->empty_constraint) computed.n = 0;
	else sz_range(r, &computed);
	/* in place of the range only where the set is known exactly */
	sz_walk(ct, 0, 0, 1, &least);
	if(nested && !string_ct_has_kind(ct, ACT_EL_EXT)
	   && !sz_within(out, &computed) && sz_within(out, &least))
		ret = 2;
	/*
	 * Else random filling needs the list: a list type, a BIT STRING and an
	 * OCTET STRING are filled within the one range of PER, and so is a
	 * string with a tree of checks, which has no computed range left to
	 * fill from; PER has no size for several-octet characters.
	 */
	else if(excluded || !sz_within(&computed, out)
		|| ((!(etype & ASN_STRING_MASK) || string_ct_needs_tree(ct, etype))
		    && (((etype & ASN_STRING_MASK)
			 && ((etype & ASN_STRING_NKM_MASK)
			     || !(arg->flags & A1C_GEN_PER)
			     || out->r[out->n - 1].hi == ASN_INTEGER_MAX))
			|| !sz_is_per_range(arg, etype, ct, out))))
		ret = 1;
	if(r) asn1constraint_range_free(r);
	return ret;
}

/* The lengths random filling takes for a list or a BIT STRING of such a type */
static void
emit_size_fill(arg_t *arg, const struct sizes *s) {
	int i;

	if(!s->n || s->r[0].lo > 4294967295LL) return;
	OUT("if(ctfailcb == asn_size_fill_request) {\n");
	INDENT(+1);
	OUT("asn_size_fill_t *fill = (asn_size_fill_t *)app_key;\n");
	OUT("static const size_t lengths[][2] = {\n");
	for(i = 0; i < s->n && s->r[i].lo <= 4294967295LL; i++) {
		OUT("\t{ %s, ", asn1p_itoa(s->r[i].lo));
		if(s->r[i].hi > 4294967295LL) OUT("(size_t)-1 },\n");
		else OUT("%s },\n", asn1p_itoa(s->r[i].hi));
	}
	OUT("};\n");
	OUT("fill->lengths = lengths;\n");
	OUT("fill->nlengths = sizeof(lengths) / sizeof(lengths[0]);\n");
	OUT("return 0;\n");
	INDENT(-1);
	OUT("}\n");
}

/*
 * A constructed type whose own constraint names single values beside inner
 * subtyping has no constraint function: random filling gets the values from
 * the one which checks the inner constraints.
 */
void
asn1c_constraint_fill_values(arg_t *arg, asn1p_expr_type_e etype,
		const asn1p_constraint_t *ct) {
	struct sv_build b;
	abuf *listed = NULL;

	if(!sv_has_value(ct) || sv_has_range(ct) || sv_has_part(ct, ACT_CA_EXC)
	   || sv_has_part(ct, ACT_CA_AEX))
		return;
	b.arg = arg;
	b.etype = etype;
	b.decls = abuf_new();
	b.count = 0;
	sv_collect(&b, ct);
	sv_list(&b, &listed);
	if(listed) sv_emit_fill(arg, listed);
}

/*
 * The value set of a DATE, TIME-OF-DAY, DATE-TIME or DURATION type (X.680
 * 51.2 - 51.4, 51.11, 51.12) as a C expression over `sptr`, as rc_expr()
 * above: `upper` admits everything where a part is not known.
 */
static char *
tc_end(asn_time_kind_e kind, const asn1p_value_t *v, int lower, int open) {
	static const char *const names[] = {"ASN_TIME_DATE",
		"ASN_TIME_TIME_OF_DAY", "ASN_TIME_DATE_TIME", "ASN_TIME_DURATION",
		"ASN_TIME_ANY"};
	char *canon, *r;
	size_t n;

	if(v->type == (lower ? ATV_MIN : ATV_MAX)) return rc_dup("1");
	canon = asn1f_time_canon(kind, v);
	if(!canon) return NULL;
	n = strlen(canon) + 128;
	r = malloc(n);
	if(!r) abort();
	snprintf(r, n, "asn_time_%s(%s, sptr, \"%s\"%s)",
		lower < 0 ? "equals" : lower ? "above" : "below", names[kind],
		canon, lower < 0 ? "" : open ? ", 1" : ", 0");
	free(canon);
	return r;
}

static char *
tc_number(int part, const asn1p_value_t *v, int side, int open, const char *unknown) {
	char buf[128];
	if(!v) return rc_dup(unknown);
	if(v->type == ATV_MIN && !open) return rc_dup("1");
	if(v->type != ATV_INTEGER && v->type != ATV_MAX && v->type != ATV_MIN) return rc_dup(unknown);
	snprintf(buf, sizeof(buf), "asn_time_part(sptr, %d, \"%s\", %d, %d)",
	         part, v->type == ATV_MAX ? "MAX"
	         : v->type == ATV_MIN ? (part == 8 || part == 10 ? "1" : "0")
	         : asn1f_time_decimal(v->value.v_integer),
	         side, open);
	return rc_dup(buf);
}

static char *
tc_expr(const asn1p_constraint_t *ct, asn_time_kind_e kind, int part, int upper) {
	const char *unknown = upper ? "1" : "0";
	unsigned int i;
	char *r, *lo, *hi;

	switch(ct->type) {
	case ACT_CT_WCOMPS: {
		asn1f_duration_t fields;
		int j;
		if(asn1f_duration_fields(ct, part == 7, &fields)) return rc_dup(unknown);
		/* A value of TIME that is no duration has no components */
		r = rc_dup(part < 0 && kind == ASN_TIME_ANY
			? "asn_time_in_settings(ASN_TIME_ANY, sptr, "
			  "\"Basic=Interval Interval-type=D\")" : "1");
		for(j = part == 7 ? 8 : 0; j < (part == 7 ? 10 : 8); j++) {
			char test[64];
			snprintf(test, sizeof(test), "asn_time_part(sptr, %d, 0, 0, 0)", j);
			if(fields.presence[j] == ACPRES_ABSENT)
				r = rc_and(r, rc_not(rc_dup(test)));
			else if(fields.presence[j] == ACPRES_PRESENT)
				r = rc_and(r, rc_dup(test));
			if(fields.value[j] && fields.presence[j] != ACPRES_ABSENT) {
				char *expr = tc_expr(fields.value[j], kind, j, upper);
				if(j < 8 && fields.presence[j] != ACPRES_PRESENT)
					expr = rc_or(rc_not(rc_dup(test)), expr);
				r = rc_and(r, expr);
			}
		}
		return r;
	}
	case ACT_EL_VALUE:
		if(part >= 0) return tc_number(part, ct->value, -1, 0, unknown);
		r = ct->value ? tc_end(kind, ct->value, -1, 0) : NULL;
		return r ? r : rc_dup(unknown);
	case ACT_EL_RANGE:
	case ACT_EL_LLRANGE:
	case ACT_EL_RLRANGE:
	case ACT_EL_ULRANGE:
		if(!ct->range_start || !ct->range_stop)
			return rc_dup(unknown);
		if(part < 0 && asn1f_recurrence_range(ct)) part = 10;
		if(part >= 0) {
			lo = tc_number(part, ct->range_start, 1,
				ct->type == ACT_EL_LLRANGE || ct->type == ACT_EL_ULRANGE, unknown);
			hi = tc_number(part, ct->range_stop, 0,
				ct->type == ACT_EL_RLRANGE || ct->type == ACT_EL_ULRANGE, unknown);
			return rc_and(lo, hi);
		}
		lo = tc_end(kind, ct->range_start, 1,
			ct->type == ACT_EL_LLRANGE || ct->type == ACT_EL_ULRANGE);
		hi = tc_end(kind, ct->range_stop, 0,
			ct->type == ACT_EL_RLRANGE || ct->type == ACT_EL_ULRANGE);
		if(!lo || !hi) {
			free(lo);
			free(hi);
			return rc_dup(unknown);
		}
		return rc_and(lo, hi);
	case ACT_CT_SETTINGS: {
		/* X.680 51.10.5; the text was checked by the fixer */
		const char *t;
		size_t k, n;
		if(!ct->value || ct->value->type != ATV_STRING)
			return rc_dup(unknown);
		t = (const char *)ct->value->value.string.buf;
		n = ct->value->value.string.size;
		r = malloc(n * 4 + 128);
		if(!r) abort();
		k = (size_t)sprintf(r, "asn_time_in_settings(%s, sptr, \"",
		                    kind == ASN_TIME_DATE ? "ASN_TIME_DATE"
		                    : kind == ASN_TIME_TIME_OF_DAY ? "ASN_TIME_TIME_OF_DAY"
		                    : kind == ASN_TIME_DATE_TIME ? "ASN_TIME_DATE_TIME"
		                    : kind == ASN_TIME_DURATION ? "ASN_TIME_DURATION"
		                    : "ASN_TIME_ANY");
		for(i = 0; i < n; i++) {
			unsigned char c = (unsigned char)t[i];
			if(c == '\\' || c == '"' || c == '?' || c < 32 || c > 126)
				k += (size_t)sprintf(r + k, "\\%03o", c);
			else
				r[k++] = (char)c;
		}
		strcpy(r + k, "\")");
		return r;
	}
	case ACT_EL_TYPE:
		if(!ct->el_count)
			return rc_dup(ct->containedSubtype ? "1" : unknown);
		/* Fall through */
	case ACT_CA_SET:
	case ACT_CA_INT:
		r = rc_dup("1");
		for(i = 0; i < ct->el_count; i++)
			r = rc_and(r, tc_expr(ct->elements[i], kind, part, upper));
		return r;
	case ACT_CA_UNI:
	case ACT_CA_CSV:
		r = rc_dup("0");
		for(i = 0; i < ct->el_count; i++) {
			if(ct->elements[i]->type == ACT_EL_EXT) {
				if(upper) {
					free(r);
					return rc_dup("1");
				}
				continue;
			}
			r = rc_or(r, tc_expr(ct->elements[i], kind, part, upper));
		}
		return r;
	case ACT_CA_EXC:
		if(ct->el_count != 2) return rc_dup(unknown);
		return rc_and(tc_expr(ct->elements[0], kind, part, upper),
			rc_not(tc_expr(ct->elements[1], kind, part, !upper)));
	case ACT_CA_AEX:
		if(ct->el_count != 1) return rc_dup(unknown);
		return rc_not(tc_expr(ct->elements[0], kind, part, !upper));
	default:
		return rc_dup(unknown);
	}
}

/*
 * The values that random filling may draw from: those the subtype is written
 * with, their neighbours (for an open end) and the ends of the type.
 */
struct tc_seeds {
	const asn1p_constraint_t *ct;
	asn_time_kind_e kind;
	char *v[64];
	int count;
	int check_parts;
};

static void
tc_seed(struct tc_seeds *s, const char *text) {
	char *canon;
	int n, i;

	if(s->count >= (int)(sizeof(s->v) / sizeof(s->v[0]))) return;
	canon = malloc(strlen(text) + 1);
	if(!canon) abort();
	n = asn_time_canonical(s->kind, text, strlen(text), canon);
	if(n < 0) {
		free(canon);
		return;
	}
	canon[n] = '\0';
	for(i = 0; i < s->count; i++)
		if(!strcmp(s->v[i], canon)) break;
	if(i < s->count
	   || asn1f_time_in_subtype(s->ct, s->kind, canon, 0) != 1) {
		free(canon);
		return;
	}
	s->v[s->count++] = canon;
}

/* The value one step (a day, a second, a unit of a duration) after or before */
static void
tc_neighbour(struct tc_seeds *s, const char *canon, int step) {
	asn_time_t t;
	char buf[256];
	size_t len = strlen(canon);
	int carry = step;

	if(s->kind == ASN_TIME_ANY) return;
	if(len + 2 > sizeof(buf)
	   || asn_time_parse(s->kind, canon, len, &t))
		return;
	if(s->kind == ASN_TIME_DURATION) {
		/* the last digit of the least significant component */
		size_t i = len - 1;	/* its designator */
		memcpy(buf, canon, len + 1);
		while(carry && i-- > 0 && (buf[i] == '.'
		      || (buf[i] >= '0' && buf[i] <= '9'))) {
			int d;
			if(buf[i] == '.') continue;
			d = buf[i] - '0' + carry;
			carry = d < 0 ? -1 : d > 9 ? 1 : 0;
			buf[i] = (char)('0' + (d + 10) % 10);
		}
		if(!carry) tc_seed(s, buf);
		return;
	}
	if(s->kind != ASN_TIME_DATE) {
		int sec = t.hour * 3600 + t.minute * 60 + t.second + step;
		if(sec >= 0 && sec <= 86399) {
			t.hour = sec / 3600;
			t.minute = sec / 60 % 60;
			t.second = sec % 60;
			carry = 0;
		}
		if(carry) return;
	} else {
		t.day += step;
		if(t.day < 1) {
			t.day = 31;
			if(--t.month < 1) { t.month = 12; t.year--; }
		}
		/* tc_seed() refuses the days that the month does not have */
		if(t.day > 28) {
			snprintf(buf, sizeof(buf), "%04d-%02d-%02d", t.year,
				t.month % 12 + 1, 1);
			if(step > 0) tc_seed(s, buf);
		}
	}
	if(s->kind == ASN_TIME_DATE)
		snprintf(buf, sizeof(buf), "%04d-%02d-%02d", t.year, t.month,
			t.day);
	else if(s->kind == ASN_TIME_TIME_OF_DAY)
		snprintf(buf, sizeof(buf), "%02d:%02d:%02d", t.hour, t.minute,
			t.second);
	else
		snprintf(buf, sizeof(buf), "%04d-%02d-%02dT%02d:%02d:%02d",
			t.year, t.month, t.day, t.hour, t.minute, t.second);
	tc_seed(s, buf);
}

/* A candidate from a component bound. The complete subtype filters
 * candidates, including those from an excluded branch. */
static asn1c_integer_t
tc_candidate(const asn1p_constraint_t *ct, int fallback) {
	unsigned int i;
	if(!ct) return fallback;
	if(ct->value && ct->value->type == ATV_INTEGER)
		return ct->value->value.v_integer;
	if(ct->range_start && ct->range_start->type == ATV_INTEGER) {
		asn1c_integer_t v = ct->range_start->value.v_integer;
		if(v < ASN_INTEGER_MAX && (ct->type == ACT_EL_LLRANGE
		   || ct->type == ACT_EL_ULRANGE)) v++;
		return v < 0 ? 0 : v;	/* of a contained INTEGER type */
	}
	if(ct->range_start && ct->range_start->type == ATV_MIN) {
		if(ct->type == ACT_EL_LLRANGE || ct->type == ACT_EL_ULRANGE)
			return fallback + 1;
		if(ct->range_stop && ct->range_stop->type == ATV_INTEGER
		   && ct->range_stop->value.v_integer <= fallback) return 0;
	}
	for(i = 0; i < ct->el_count; i++)
		if(ct->elements[i]->type != ACT_EL_EXT)
			return tc_candidate(ct->elements[i], fallback);
	return fallback;
}

static void
tc_duration_seed(struct tc_seeds *s, const asn1p_constraint_t *ct) {
	asn1f_duration_t f, frac;
	char buf[512];
	int i, last = -1, clock = 0;
	char *p = buf;

	if(asn1f_duration_fields(ct, 0, &f)) return;
	for(i = 0; i < 7; i++)
		if(f.presence[i] == ACPRES_PRESENT) last = i;
	if(last < 0) {
		for(i = 0; i < 7; i++)
			if(f.presence[i] != ACPRES_ABSENT) { last = i; break; }
	}
	*p++ = 'P';
	for(i = 0; i <= last; i++) {
		if(i != last && f.presence[i] != ACPRES_PRESENT) continue;
		if(i >= 4 && !clock) { *p++ = 'T'; clock = 1; }
		p += sprintf(p, "%s", asn1f_time_decimal(tc_candidate(f.value[i], 1)));
		if(i == last && f.presence[7] == ACPRES_PRESENT) {
			const asn1p_constraint_t *sub = f.value[7];
			asn1c_integer_t digits;
			const char *v;
			while(sub && sub->type != ACT_CT_WCOMPS && sub->el_count)
				sub = sub->elements[0];
			memset(&frac, 0, sizeof(frac));
			if(sub && asn1f_duration_fields(sub, 1, &frac)) return;
			v = asn1f_time_decimal(tc_candidate(frac.value[9], 1));
			digits = tc_candidate(frac.value[8], (int)strlen(v));
			if(digits > 128 || digits < 1) return;
			*p++ = '.';
			while(digits > (int)strlen(v)) { *p++ = '0'; digits--; }
			p += sprintf(p, "%s", v);
		}
		*p++ = "YMWDHMS"[i];
	}
	*p = 0;
	tc_seed(s, buf);
}

static void
tc_collect(struct tc_seeds *s, const asn1p_constraint_t *ct) {
	const asn1p_value_t *v[3];
	unsigned int i;

	if(ct->type == ACT_CT_WCOMPS) {
		s->check_parts = 1;
		tc_duration_seed(s, ct);
		return;
	}
	if(asn1f_recurrence_range(ct)) {
		asn1c_integer_t digits = tc_candidate(ct, 1);
		char buf[160];
		s->check_parts = 1;
		tc_seed(s, "R/P1D");
		if(digits < 1) digits = 1;
		if(digits <= 128) {
			buf[0] = 'R';
			memset(buf + 1, '1', (size_t)digits);
			strcpy(buf + 1 + (size_t)digits, "/P1D");
			tc_seed(s, buf);
		}
		return;
	}
	if(ct->type == ACT_CT_SETTINGS && ct->value
	   && ct->value->type == ATV_STRING) {
		/* values that have the settings, for random filling */
		asn_time_settings_t set;
		const char *why;
		char buf[256];
		unsigned seed;
		if(!asn_time_settings_parse(
			(const char *)ct->value->value.string.buf,
			ct->value->value.string.size, &set, &why)) {
			for(seed = 1; seed <= 40; seed += 3) {
				int n = asn_time_sample(&set, seed, buf, sizeof(buf));
				if(n > 0) tc_seed(s, buf);
			}
		}
	}
	v[0] = ct->type == ACT_EL_VALUE ? ct->value : NULL;
	v[1] = ct->range_start;
	v[2] = ct->range_stop;
	for(i = 0; i < 3; i++) {
		char *canon = asn1f_time_canon(s->kind, v[i]);
		if(!canon) continue;
		tc_seed(s, canon);
		tc_neighbour(s, canon, 1);
		tc_neighbour(s, canon, -1);
		free(canon);
	}
	for(i = 0; i < ct->el_count; i++)
		tc_collect(s, ct->elements[i]);
}

static int
emit_time_constraint(arg_t *arg, const asn1p_constraint_t *ct,
		asn_time_kind_e kind) {
	static const char *const names[] = {"ASN_TIME_DATE",
		"ASN_TIME_TIME_OF_DAY", "ASN_TIME_DATE_TIME", "ASN_TIME_DURATION",
		"ASN_TIME_ANY"};
	static const char *const ends[][2] = {
		{"1582-01-01", "9999-12-31"}, {"00:00:00", "24:00:00"},
		{"1582-01-01T00:00:00", "9999-12-31T24:00:00"}, {"P0D", "PT0S"},
		{"2000-01-01", "P1D"}};
	struct tc_seeds seeds;
	char *expr = tc_expr(ct, kind, -1, 1);
	int i;

	memset(&seeds, 0, sizeof(seeds));
	seeds.ct = ct;
	seeds.kind = kind;
	tc_collect(&seeds, ct);
	tc_seed(&seeds, ends[kind][0]);
	tc_seed(&seeds, ends[kind][1]);

	(void)arg;
	OUT("static const char *const seeds[] = {\n");
	for(i = 0; i < seeds.count; i++) {
		OUT("\t\"%s\",\n", seeds.v[i]);
		free(seeds.v[i]);
	}
	OUT("\t0 };\n");
	OUT("\n");
	OUT("/* Random filling asks for the values of the subtype */\n");
	OUT("if(ctfailcb == asn_time_seed_request) {\n");
	OUT("\t((asn_time_seeds_t *)app_key)->values = seeds;\n");
	OUT("\treturn -1;\n");
	OUT("}\n");
	OUT("\n");
	OUT("if(!sptr) {\n");
	OUT("\tASN__CTFAIL(app_key, td, sptr,\n");
	OUT("\t\t\"%%s: value not given (%%s:%%d)\",\n");
	OUT("\t\ttd->name, __FILE__, __LINE__);\n");
	OUT("\treturn -1;\n");
	OUT("}\n");
	OUT("\n");
	OUT("if(asn_time_constraint(%s, td, sptr, ctfailcb, app_key))\n",
		names[kind]);
	OUT("\treturn -1;\n");
	if(seeds.check_parts) {
		/* A decoder can receive a future extension. Random filling must
		 * stay within the known root and additions. */
		char *known = tc_expr(ct, kind, -1, 0);
		if(strcmp(known, expr))
			OUT("if(ctfailcb == asn_time_random_probe && !(%s)) return -1;\n",
			    known);
		free(known);
	}
	if(strcmp(expr, "1")) {
		OUT("if(!(%s)) {\n", expr);
		OUT("\tASN__CTFAIL(app_key, td, sptr,\n");
		OUT("\t\t\"%%s: constraint failed (%%s:%%d)\",\n");
		OUT("\t\ttd->name, __FILE__, __LINE__);\n");
		OUT("\treturn -1;\n");
		OUT("}\n");
	}
	OUT("return 0;\n");
	free(expr);
	return 0;
}

/*
 * The permitted alphabet intervals are taken from all 8-bit codes: keep the
 * characters which the restricted type has at all (X.680 41).
 */
static void
iv_clip_to_type(asn1p_expr_type_e type, asn1c_integer_t **iv, size_t *ivn) {
	static const unsigned char numeric[][2] = {
		{ ' ', ' ' }, { '0', '9' } };
	static const unsigned char printable[][2] = {
		{ ' ', ' ' }, { '\'', ')' }, { '+', ':' }, { '=', '=' },
		{ '?', '?' }, { 'A', 'Z' }, { 'a', 'z' } };
	static const unsigned char visible[][2] = { { ' ', '~' } };
	static const unsigned char ia5[][2] = { { 0, 127 } };
	const unsigned char (*set)[2];
	asn1c_integer_t *clipped;
	size_t i, k, set_n, n = 0;

	switch(type) {
	case ASN_STRING_NumericString: set = numeric; set_n = 2; break;
	case ASN_STRING_PrintableString: set = printable; set_n = 7; break;
	case ASN_STRING_VisibleString:
	case ASN_STRING_ISO646String: set = visible; set_n = 1; break;
	case ASN_STRING_IA5String: set = ia5; set_n = 1; break;
	default: return;
	}

	clipped = malloc((*ivn + 1) * set_n * 2 * sizeof(*clipped));
	assert(clipped);
	for(i = 0; i < *ivn; i++) {
		for(k = 0; k < set_n; k++) {
			asn1c_integer_t lo = (*iv)[2 * i], hi = (*iv)[2 * i + 1];
			if(lo < set[k][0]) lo = set[k][0];
			if(hi > set[k][1]) hi = set[k][1];
			if(lo > hi) continue;
			clipped[2 * n] = lo;
			clipped[2 * n + 1] = hi;
			n++;
		}
	}
	free(*iv);
	*iv = clipped;
	*ivn = n;
}

/* Random filling cannot infer non-PER-visible constraints from the PER
 * tables. Supply character and length intervals through the check function,
 * like the seeds for the time types. No encoder consults these tables. */
static void
emit_string_fill(arg_t *arg, asn1p_expr_type_e type, asn1p_constraint_t *ct,
                 asn1cnst_range_t *size, const struct sizes *excl) {
	int wide = type == ASN_STRING_UTF8String || type == ASN_STRING_BMPString
		|| type == ASN_STRING_UniversalString;
	int nkm = type & ASN_STRING_NKM_MASK;
	asn1c_integer_t *iv = NULL;
	size_t i, n = 0;
	int has_size = size && (nkm || size->el_count || size->extensible
		|| !(arg->flags & A1C_GEN_PER) || size->right.type == ARE_MAX);
	/* EXCEPT: the permitted sizes, within the root of an extensible one */
	if(excl && (!excl->n || excl->r[0].lo > 4294967295LL)) excl = NULL;

	if(string_ct_has_kind(ct, ACT_CT_FROM)) {
		int maxcp = type == ASN_STRING_UTF8String ? 0x10ffff
			: type == ASN_STRING_BMPString ? 0xffff
			: type == ASN_STRING_UniversalString ? 0x7fffffff : 255;
		if(asn1constraint_alphabet_intervals(ct, wide, maxcp, &iv, &n) > 0)
			iv_clip_to_type(type, &iv, &n);
		/* Use PER maps or bounds only where PER sees the restriction.
		 * In particular an extensible FROM uses the base alphabet. */
		if(!nkm && (!wide || (arg->expr->_mark & TM_PERFROMCT))
		   && (arg->flags & A1C_GEN_PER) && !cnst_override
		   && !string_ct_has_kind(ct, ACT_EL_EXT)
		   && !string_ct_has_kind(ct, ACT_CA_EXC)
		   && !string_ct_has_kind(ct, ACT_CA_AEX)) n = 0;
	}
	if(has_size || excl || n) {
		OUT("if(ctfailcb == asn_string_fill_request) {\n");
		INDENT(+1);
		OUT("asn_string_fill_t *fill = (asn_string_fill_t *)app_key;\n");
		if(n) {
			OUT("static const uint32_t chars[][2] = {\n");
			for(i = 0; i < n; i++)
				OUT("\t{ %lu, %lu },\n", (unsigned long)iv[2*i],
					(unsigned long)iv[2*i+1]);
			OUT("};\n");
		}
		if(excl) {
			OUT("static const size_t lengths[][2] = {\n");
			for(i = 0; i < (size_t)excl->n
				   && excl->r[i].lo <= 4294967295LL; i++) {
				OUT("\t{ %s, ", asn1p_itoa(excl->r[i].lo));
				if(excl->r[i].hi > 4294967295LL) OUT("(size_t)-1 },\n");
				else OUT("%s },\n", asn1p_itoa(excl->r[i].hi));
			}
		} else if(has_size) {
			OUT("static const size_t lengths[][2] = {\n");
			for(i = 0; i < (size_t)(size->el_count ? size->el_count : 1); i++) {
				asn1cnst_range_t *r = size->el_count ? size->elements[i] : size;
				/* A bound above 2^32-1 is written as (size_t)-1: a
				 * fill never makes a value that long, and the table
				 * must not depend on the width of long on the host
				 * that runs asn1c (LLP64) nor overflow a 32-bit size_t. */
				if(r->left.value > 4294967295LL) OUT("\t{ (size_t)-1, ");
				else OUT("\t{ %s, ", asn1p_itoa(r->left.value));
				if(r->right.type == ARE_MAX
				   || r->right.value > 4294967295LL) OUT("(size_t)-1");
				else OUT("%s", asn1p_itoa(r->right.value));
				OUT(" },\n");
			}
		}
		if(excl || has_size) {
			OUT("};\n");
			OUT("fill->lengths = lengths;\n");
			OUT("fill->nlengths = sizeof(lengths) / sizeof(lengths[0]);\n");
		}
		if(n) {
			OUT("fill->chars = chars;\n");
			OUT("fill->nchars = sizeof(chars) / sizeof(chars[0]);\n");
		}
		OUT("return 0;\n");
		INDENT(-1);
		OUT("}\n");
	}
	free(iv);
}

/*
 * A union of values, sizes and alphabets (X.680 50.2, 51.2, 51.5, 51.7) as a
 * list of parts for random filling: one size set and one alphabet for all of
 * the union would mostly make strings which are of none of its parts.
 */
#define UF_MAX 1024	/* More parts than this are not told apart */
struct uf_part {
	const asn1p_constraint_t *value;	/* A single value, or NULL */
	struct sizes size;
	asn1c_integer_t *iv;	/* The alphabet, NULL: any character */
	size_t niv;
};
struct uf {
	int n, size;
	struct uf_part *p;
};

static int uf_dropped;	/* A further constraint left nothing of a part */

static void
uf_free(struct uf *u) {
	int i;
	for(i = 0; i < u->n; i++) free(u->p[i].iv);
	free(u->p);
	memset(u, 0, sizeof(*u));
}

/* Room for one more part; 0 if there is none */
static int
uf_room(struct uf *u) {
	struct uf_part *p;
	int size;
	if(u->n < u->size) return 1;
	if(u->n >= UF_MAX) return 0;
	size = u->size ? 2 * u->size : 4;
	p = realloc(u->p, size * sizeof(*p));
	if(!p) return 0;
	u->p = p;
	u->size = size;
	return 1;
}

/* The next part: of any size and any character. NULL if there are too many */
static struct uf_part *
uf_add(struct uf *u) {
	struct uf_part *p;
	if(!uf_room(u)) return NULL;
	p = &u->p[u->n++];
	p->value = NULL;
	p->iv = NULL;
	p->niv = 0;
	sz_all(&p->size, 1);
	return p;
}

/* What both parts admit; 0 if that is nothing, -1 on failure */
static int
uf_meet(struct uf_part *to, const struct uf_part *a, const struct uf_part *b) {
	const struct uf_part *ch = a->iv ? a : b;
	size_t i, j;

	to->value = a->value ? a->value : b->value;
	to->size = a->size;
	to->niv = 0;
	to->iv = NULL;
	if(sz_and(&to->size, &b->size)) return -1;
	if(ch->iv) {
		to->iv = malloc(2 * sizeof(*to->iv) * (a->niv + b->niv));
		if(!to->iv) return -1;
		if(a->iv && b->iv) {
			for(i = 0; i < a->niv; i++)
				for(j = 0; j < b->niv; j++) {
					asn1c_integer_t lo = a->iv[2*i] > b->iv[2*j]
						? a->iv[2*i] : b->iv[2*j];
					asn1c_integer_t hi = a->iv[2*i+1] < b->iv[2*j+1]
						? a->iv[2*i+1] : b->iv[2*j+1];
					if(lo > hi || to->niv >= a->niv + b->niv)
						continue;
					to->iv[2*to->niv] = lo;
					to->iv[2*to->niv+1] = hi;
					to->niv++;
				}
		} else {
			memcpy(to->iv, ch->iv, 2 * sizeof(*to->iv) * ch->niv);
			to->niv = ch->niv;
		}
	}
	return to->value || (to->size.n && (!to->iv || to->niv));
}

/* The parts of ct. Returns -1 if they cannot be told */
static int
uf_walk(asn1p_expr_type_e type, const asn1p_constraint_t *ct, struct uf *u) {
	struct uf a, b;
	struct uf_part *p;
	unsigned int i;
	int k, l, r;

	memset(u, 0, sizeof(*u));
	switch(ct->type) {
	case ACT_CA_UNI:
	case ACT_CA_CSV:
		for(i = 0; i < ct->el_count; i++) {
			if(ct->elements[i]->type == ACT_EL_EXT) continue;
			if(uf_walk(type, ct->elements[i], &a)) goto fail;
			for(k = 0; k < a.n; k++) {
				if(!uf_room(u)) {
					for(; k < a.n; k++) free(a.p[k].iv);
					free(a.p);
					goto fail;
				}
				u->p[u->n++] = a.p[k];
			}
			free(a.p);
		}
		return 0;
	case ACT_CA_SET:
	case ACT_CA_INT:
		if(!uf_add(u)) goto fail;
		for(i = 0; i < ct->el_count; i++) {
			if(ct->elements[i]->type == ACT_EL_EXT) continue;
			if(uf_walk(type, ct->elements[i], &a)) goto fail;
			memset(&b, 0, sizeof(b));
			for(k = 0; k < u->n; k++)
				for(l = 0; l < a.n; l++) {
					r = uf_room(&b) ? uf_meet(&b.p[b.n],
						&u->p[k], &a.p[l]) : -1;
					if(r > 0) {
						b.n++;
					} else if(!r) {
						uf_dropped = 1;
						free(b.p[b.n].iv);
					} else {
						uf_free(&a);
						uf_free(&b);
						goto fail;
					}
				}
			uf_free(&a);
			uf_free(u);
			*u = b;
		}
		return 0;
	case ACT_CA_EXC: {	/* Sizes which are taken away are left out */
		struct sizes left;
		if(!ct->el_count || uf_walk(type, ct->elements[0], u))
			return -1;
		sz_walk(ct, 0, 1, 1, &left);
		for(k = 0; k < u->n; k++)
			if(sz_and(&u->p[k].size, &left)) goto fail;
		for(k = 0, l = 0; k < u->n; k++) {
			p = &u->p[k];
			if(p->value || p->size.n) {
				u->p[l++] = *p;
			} else {
				uf_dropped = 1;
				free(p->iv);
			}
		}
		u->n = l;
		return 0;	/* The check sorts out the rest */
	}
	default:
		break;
	}
	p = uf_add(u);
	if(!p) goto fail;
	if(ct->type == ACT_EL_VALUE) {
		p->value = ct;
	} else if(ct->type == ACT_CT_SIZE) {
		sz_walk(ct, 0, 1, 1, &p->size);
		if(!p->size.n) u->n = 0;
	} else if(ct->type == ACT_CT_FROM) {
		int wide = type == ASN_STRING_UTF8String
			|| type == ASN_STRING_BMPString
			|| type == ASN_STRING_UniversalString;
		int maxcp = type == ASN_STRING_UTF8String ? 0x10ffff
			: type == ASN_STRING_BMPString ? 0xffff
			: type == ASN_STRING_UniversalString ? 0x7fffffff : 255;
		if(asn1constraint_alphabet_intervals(ct, wide, maxcp,
				&p->iv, &p->niv) > 0)
			iv_clip_to_type(type, &p->iv, &p->niv);
		if(!p->niv) {
			free(p->iv);
			p->iv = NULL;
		}
	}
	return 0;
fail:
	uf_free(u);
	return -1;
}

static int
uf_same_chars(const struct uf_part *a, const struct uf_part *b) {
	return a->niv == b->niv
		&& (!a->niv
		    || !memcmp(a->iv, b->iv, 2 * a->niv * sizeof(*a->iv)));
}

static int
uf_sized(const struct uf_part *p) {
	return p->size.n
		&& !(p->size.r[0].lo == 0 && p->size.r[0].hi == ASN_INTEGER_MAX);
}

/* The value branch: the listed values, and the parts beside them */
static void
uf_emit_values(struct sv_build *b, const struct uf *u, int shapes,
		asn1p_expr_type_e etype) {
	arg_t *arg = b->arg;
	abuf *listed = NULL;
	const char *line, *end;
	int i, k;

	sv_list(b, &listed);
	if(!listed) return;
	OUT("if(ctfailcb == asn_value_fill_request) {\n");
	INDENT(+1);
	for(line = listed->buffer; (end = strchr(line, '\n')); line = end + 1) {
		if(*line == '\t') line++;
		OUT("%.*s\n", (int)(end - line), line);
	}
	if(shapes) {
		OUT("static const size_t least[] = {");
		for(i = 0, k = 0; i < u->n; i++) {
			const struct uf_part *p = &u->p[i];
			if(p->value) continue;
			OUT("%s ", k++ ? "," : "");
			if(p->size.r[0].lo > 4294967295LL) OUT("(size_t)-1");
			else OUT("%s", asn1p_itoa(p->size.r[0].lo));
		}
		OUT(" };\n");
	}
	OUT("asn_value_fill_t *fill = (asn_value_fill_t *)app_key;\n");
	OUT("fill->values = values;\n");
	OUT("fill->count = sizeof(values) / sizeof(values[0]);\n");
	if(shapes) {
		OUT("fill->least = least;\n");
		OUT("fill->others = %d;\n", shapes);
		OUT("fill->unit = %d;\n", etype == ASN_STRING_BMPString ? 2
			: etype == ASN_STRING_UniversalString ? 4 : 1);
	}
	OUT("return 0;\n");
	INDENT(-1);
	OUT("}\n");
	abuf_free(listed);
}

/* The value branch of a BIT STRING: the listed values, and the sizes */
static void
uf_emit_bits(struct sv_build *b, asn1c_integer_t least) {
	arg_t *arg = b->arg;
	abuf *listed = NULL;
	const char *line, *end;

	sv_list(b, &listed);
	if(!listed) return;
	OUT("if(ctfailcb == asn_value_fill_request) {\n");
	INDENT(+1);
	for(line = listed->buffer; (end = strchr(line, '\n')); line = end + 1) {
		if(*line == '\t') line++;
		OUT("%.*s\n", (int)(end - line), line);
	}
	OUT("static const size_t least[] = { %s };\n", asn1p_itoa(least));
	OUT("asn_value_fill_t *fill = (asn_value_fill_t *)app_key;\n");
	OUT("fill->values = values;\n");
	OUT("fill->count = sizeof(values) / sizeof(values[0]);\n");
	OUT("fill->least = least;\n");
	OUT("fill->others = 1;\n");
	OUT("fill->unit = 1;\n");
	OUT("return 0;\n");
	INDENT(-1);
	OUT("}\n");
	abuf_free(listed);
}

/*
 * For a union of values beside sizes or alphabets, or of unlike alphabets,
 * or of values beside sizes of a BIT STRING, emits the fill branches of its
 * parts and returns 1. Else emits nothing.
 */
static int
emit_union_fill(arg_t *arg, asn1p_expr_type_e etype,
		const asn1p_constraint_t *ct) {
	struct sv_build b;
	struct uf u;
	const struct uf_part *first = NULL;
	int i, k, shapes = 0, unlike = 0;

	uf_dropped = 0;
	if(uf_walk(etype, ct, &u)) return 0;
	b.arg = arg;
	b.etype = etype;
	b.decls = abuf_new();
	b.count = 0;
	for(i = 0; i < u.n; i++) {
		if(u.p[i].value) {
			const char *why = NULL;
			(void)sv_decl(&b, u.p[i].value, &why);
			continue;
		}
		shapes++;
		if(!first) first = &u.p[i];
		else if(!uf_same_chars(first, &u.p[i])) unlike = 1;
	}
	if(etype == ASN_BASIC_BIT_STRING) {
		/* the sizes beside the values, in bits */
		struct sizes all;
		/* sizes only: they are drawn from the set of all of them */
		if(!b.count) {
			abuf_free(b.decls);
			uf_free(&u);
			return 0;
		}
		sz_all(&all, 0);
		for(i = 0; i < u.n; i++) {
			const struct uf_part *p = &u.p[i];
			int m;
			if(p->value) continue;
			for(m = 0; m < p->size.n; m++)
				if(sz_add(&all, p->size.r[m].lo, p->size.r[m].hi))
					sz_all(&all, 1);
		}
		/* none where any size fills as well */
		if(shapes && (!all.n
		   || (all.r[0].lo == 0 && all.r[0].hi == ASN_INTEGER_MAX)
		   || all.r[0].lo > 4294967295LL)) {
			abuf_free(b.decls);
			uf_free(&u);
			return 0;
		}
		if(shapes) {
			uf_free(&u);
			emit_size_fill(arg, &all);
			uf_emit_bits(&b, all.r[0].lo);
			return 1;
		}
		/* else only the values are left */
	}
	if(!shapes && b.count && sv_has_range(ct)) {
		/* A further constraint left the values only: list them, the
		 * sizes and characters stay as for any string */
		uf_emit_values(&b, &u, 0, etype);
		uf_free(&u);
		return 0;
	}
	if(!shapes || (!b.count && !unlike && !uf_dropped)) {
		abuf_free(b.decls);
		uf_free(&u);
		return 0;
	}

	OUT("if(ctfailcb == asn_string_fill_request) {\n");
	INDENT(+1);
	OUT("asn_string_fill_t *fill = (asn_string_fill_t *)app_key;\n");
	for(i = 0, k = 0; i < u.n; i++) {
		const struct uf_part *p = &u.p[i];
		size_t j;
		int m;
		if(p->value) continue;
		if(uf_sized(p)) {
			OUT("static const size_t lengths%d[][2] = {\n", k);
			for(m = 0; m < p->size.n
				   && (!m || p->size.r[m].lo <= 4294967295LL); m++) {
				if(p->size.r[m].lo > 4294967295LL)
					OUT("\t{ (size_t)-1, ");
				else
					OUT("\t{ %s, ", asn1p_itoa(p->size.r[m].lo));
				if(p->size.r[m].hi > 4294967295LL)
					OUT("(size_t)-1 },\n");
				else
					OUT("%s },\n", asn1p_itoa(p->size.r[m].hi));
			}
			OUT("};\n");
		}
		if(p->iv) {
			OUT("static const uint32_t chars%d[][2] = {\n", k);
			for(j = 0; j < p->niv; j++)
				OUT("\t{ %lu, %lu },\n", (unsigned long)p->iv[2*j],
					(unsigned long)p->iv[2*j+1]);
			OUT("};\n");
		}
		k++;
	}
	OUT("static const asn_string_fill_t alts[] = {\n");
	for(i = 0, k = 0; i < u.n; i++) {
		const struct uf_part *p = &u.p[i];
		char ln[64] = "0", cn[64] = "0", lc[96] = "0", cc[96] = "0";
		if(p->value) continue;
		if(uf_sized(p)) {
			snprintf(ln, sizeof(ln), "lengths%d", k);
			snprintf(lc, sizeof(lc),
				"sizeof(lengths%d) / sizeof(lengths%d[0])", k, k);
		}
		if(p->iv) {
			snprintf(cn, sizeof(cn), "chars%d", k);
			snprintf(cc, sizeof(cc),
				"sizeof(chars%d) / sizeof(chars%d[0])", k, k);
		}
		OUT("\t{ %s, %s, %s, %s, 0, 0 },\n", ln, cn, lc, cc);
		k++;
	}
	OUT("};\n");
	OUT("fill->alts = alts;\n");
	OUT("fill->nalts = sizeof(alts) / sizeof(alts[0]);\n");
	OUT("return 0;\n");
	INDENT(-1);
	OUT("}\n");

	uf_emit_values(&b, &u, shapes, etype);
	uf_free(&u);
	return 1;
}

static void
emit_wcomps_set(arg_t *arg, const asn1cnst_real_set_t *set,
		const char *suffix) {
	int b;

	if(set->n_boxes) {
		OUT("static const asn_REAL_wcomps_box_t "
			"asn_wcomps_boxes%s[] = {\n", suffix);
		INDENT(+1);
		for(b = 0; b < set->n_boxes; b++) {
			const asn1cnst_real_box_t *x = &set->box[b];
			OUT("{ %d, %d, ",
				((x->bases & ASN1CNST_REAL_BASE2) ? 1 : 0)
				| ((x->bases & ASN1CNST_REAL_BASE10) ? 2 : 0),
				(x->has_mant_min ? 1 : 0)
				| (x->has_mant_max ? 2 : 0)
				| (x->has_exp_min ? 4 : 0)
				| (x->has_exp_max ? 8 : 0));
			OINT(x->mant_min); OUT(", ");
			OINT(x->mant_max); OUT(", ");
			OINT(x->exp_min); OUT(", ");
			OINT(x->exp_max);
			OUT(" }%s\n", (b + 1 < set->n_boxes) ? "," : "");
		}
		INDENT(-1);
		OUT("};\n");
	}
	OUT("static const asn_REAL_wcomps_t asn_wcomps%s = { %d, %d, ",
		suffix,
		set->special
		& (ASN1CNST_REAL_ZERO | ASN1CNST_REAL_PINF
		   | ASN1CNST_REAL_MINF | ASN1CNST_REAL_NAN
		   | ASN1CNST_REAL_NEGZERO),
		set->n_boxes);
	if(set->n_boxes)
		OUT("asn_wcomps_boxes%s };\n", suffix);
	else
		OUT("0 };\n");
}

static const char *contained_test;

void
asn1c_constraint_contained(const char *test) {
	contained_test = test;
}

/*
 * A SEQUENCE OF or SET OF type whose sizes have exclusions: the check of the
 * skeletons takes one range, so the type's own function checks them first.
 */
int
asn1c_list_has_excluded_sizes(arg_t *arg, asn1p_expr_t *expr) {
	struct sizes s;
	return (expr->expr_type == ASN_CONSTR_SEQUENCE_OF
		|| expr->expr_type == ASN_CONSTR_SET_OF)
	    && expr->combined_constraints
	    && sz_of_type(arg, expr->expr_type, expr->combined_constraints, &s);
}

void
asn1c_emit_list_size_check(arg_t *arg, asn1p_expr_t *expr) {
	struct sizes s;
	abuf *ab;

	if(!asn1c_list_has_excluded_sizes(arg, expr)) return;
	sz_of_type(arg, expr->expr_type, expr->combined_constraints, &s);
	emit_size_fill(arg, &s);
	ab = abuf_new();
	sz_expr(&s, ab);
	OUT("if(sptr) {\n");
	INDENT(+1);
	OUT("size_t size = _A_C%s_FROM_VOID(sptr)->count;\n",
		expr->expr_type == ASN_CONSTR_SET_OF ? "SET" : "SEQUENCE");
	OUT("(void)size;\n");
	OUT("if(!(%s)) {\n", ab->buffer);
	INDENT(+1);
	OUT("ASN__CTFAIL(app_key, td, sptr,\n");
	OUT("\t\"%%s: constraint failed (%%s:%%d)\",\n");
	OUT("\ttd->name, __FILE__, __LINE__);\n");
	OUT("return -1;\n");
	INDENT(-1);
	OUT("}\n");
	INDENT(-1);
	OUT("}\n");
	abuf_free(ab);
}

/* The octets of a character for asn_pattern_match(), -1: not decided */
static int
pattern_width(asn1p_expr_type_e etype) {
	switch(etype) {
	case ASN_STRING_IA5String:
	case ASN_STRING_ISO646String:
	case ASN_STRING_VisibleString:
	case ASN_STRING_PrintableString:
	case ASN_STRING_NumericString:
		return 1;
	case ASN_STRING_UTF8String:
		return 0;
	case ASN_STRING_BMPString:
		return 2;
	case ASN_STRING_UniversalString:
		return 4;
	default:
		return -1;	/* octets with escape sequences, and others */
	}
}

static int
pattern_decided(const asn1p_constraint_t *ct, asn1p_expr_type_e etype) {
	return pattern_width(etype) >= 0
		&& ct->value && ct->value->type == ATV_STRING
		&& asn_pattern_match((const char *)ct->value->value.string.buf,
			(size_t)ct->value->value.string.size, "", 0, 1) >= 0;
}

static int
pattern_extensible(const asn1p_constraint_t *ct) {
	unsigned int i;
	if(ct->type == ACT_CA_UNI || ct->type == ACT_CA_CSV)
		for(i = 0; i < ct->el_count; i++)
			if(ct->elements[i]->type == ACT_EL_EXT) return 1;
	return 0;
}

/* A PATTERN which the generated code checks: not in an extensible set */
static int
pattern_checked(const asn1p_constraint_t *ct, asn1p_expr_type_e etype) {
	unsigned int i;
	if(!ct || pattern_extensible(ct)) return 0;
	if(ct->type == ACT_CT_PATTERN) return pattern_decided(ct, etype);
	for(i = 0; i < ct->el_count; i++)
		if(pattern_checked(ct->elements[i], etype)) return 1;
	return 0;
}

/*
 * static int check_pattern_N_k(sptr): the result of the matcher compared by
 * `test`, and into `ab` the call of it.
 */
static int
emit_pattern_fn(arg_t *arg, asn1p_expr_type_e etype,
		const asn1p_constraint_t *ct, int k, abuf *ab,
		const char *test) {
	const uint8_t *buf = ct->value->value.string.buf;
	size_t len = (size_t)ct->value->value.string.size, i;
	int idx = cnst_alpha_idx(arg, "pattern", k);

	GEN_INCLUDE_STD("asn_pattern");
	OUT("static int check_pattern_%d_%d(const void *sptr) {\n", idx, k);
	INDENT(+1);
	OUT("const OCTET_STRING_t *st = (const OCTET_STRING_t *)sptr;\n");
	OUT("/* X.680 Annex A, in UTF-8 */\n");
	OUT("static const char pattern[] = {");
	for(i = 0; i < len; i++)
		OUT("%s%d,", i % 12 ? " " : "\n\t", (int)(signed char)buf[i]);
	OUT(" 0 };\n");
	OUT("return asn_pattern_match(pattern, sizeof(pattern) - 1,\n");
	OUT("\tst->buf, st->size, %d) %s;\n", pattern_width(etype), test);
	INDENT(-1);
	OUT("}\n");
	OUT("\n");
	abuf_printf(ab, "check_pattern_%d_%d(%s)", idx, k, "sptr");
	return 0;
}

/* The patterns which every value must match: of intersections only */
static void
emit_patterns(arg_t *arg, asn1p_expr_type_e etype,
		const asn1p_constraint_t *ct, int *k, abuf *ab) {
	unsigned int i;
	if(ct->type == ACT_CT_PATTERN) {
		if(!pattern_decided(ct, etype)) return;
		if(ab->length) abuf_str(ab, "\n && ");
		/* a value which is not decided passes */
		emit_pattern_fn(arg, etype, ct, (*k)++, ab, "!= 0");
	} else if(ct->type == ACT_CA_SET || ct->type == ACT_CA_INT
		  || (ct->type == ACT_CA_CSV && ct->el_count == 1)) {
		for(i = 0; i < ct->el_count; i++)
			emit_patterns(arg, etype, ct->elements[i], k, ab);
	}
}

/*
 * Say which PATTERN (X.680 51.9.2) the generated code does not check, once
 * for each type which has one.
 */
static void
pattern_warn(arg_t *arg, const asn1p_constraint_t *ct,
		asn1p_expr_type_e etype) {
	static struct warned {
		const asn1p_module_t *mod;
		int line;
		struct warned *next;
	} *list;
	struct warned *w;
	unsigned int i;

	if(!ct) return;
	if(ct->type != ACT_CT_PATTERN) {
		for(i = 0; i < ct->el_count; i++)
			pattern_warn(arg, ct->elements[i], etype);
		return;
	}
	if(pattern_decided(ct, etype)) return;
	for(w = list; w; w = w->next)
		if(w->mod == arg->expr->module && w->line == arg->expr->_lineno)
			return;
	w = malloc(sizeof(*w));
	if(!w) return;
	w->mod = arg->expr->module;
	w->line = arg->expr->_lineno;
	w->next = list;
	list = w;
	WARNING("%s at line %d: the generated code does not check this PATTERN, "
		"every value passes it (X.680 51.9.2)",
		arg->expr->Identifier ? arg->expr->Identifier : "A component",
		arg->expr->_lineno);
}

int
asn1c_emit_constraint_checking_code(arg_t *arg, int type_level) {
	asn1cnst_range_t *r_size;
	asn1cnst_range_t *r_size_ext = 0;	/* an extensible SIZE, for the random fill only */
	asn1cnst_range_t *r_value;
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_type_e etype;
	asn1p_constraint_t *ct;
	int alphabet_table_compiled;
	int string_tree = 0;
	int need_size = 0;
	int base_check_emitted = 0;
	abuf *string_tree_ab = 0;
	abuf *pattern_ab = 0;
	int produce_st = 0;
	int value_unsigned = 0;
	int ret = 0;
	struct wide_bounds wide_bounds;
	abuf *wide_ab = 0;
	int i;
	asn1cnst_real_set_t real_set;
	int real_wcomps = 0;	/* A REAL WITH COMPONENTS check is emitted */
	int wc_parts = 0;	/* ... or one part by part, see rc_wc */
	int real_wide = 0;	/* ... of a REAL_t, else of a native float */
	int real_is_float = 0;
	char *real_vexpr = NULL;	/* REAL value set, see rc_expr() */
	int real_value = 0;	/* ... which reads the value as a double */
	int sv = -1;		/* The check of single values, see sv_emit() */
	abuf *sv_listed = NULL;
	struct sizes excl;	/* the sizes, where EXCEPT takes some away */
	int has_excl;

	memset(&wide_bounds, 0, sizeof(wide_bounds));
	rc_wc.base = 0;
	rc_wc.count = 0;

	ct = cnst_override ? cnst_override : expr->combined_constraints;
	if(ct == NULL)
		return 1;	/* No additional constraints defined */

	/* a value kept as its encoding: the skeleton checks that it is there,
	 * here only a type constraint (X.680 51.6) */
	if(asn1c_is_open_value_type(arg, expr)) {
		if(contained_test) {
			OUT("if(!%s) {\n", contained_test);
			INDENT(+1);
			OUT("ASN__CTFAIL(app_key, td, sptr,\n");
			OUT("\t\"%%s: type constraint failed (%%s:%%d)\",\n");
			OUT("\ttd->name, __FILE__, __LINE__);\n");
			OUT("return -1;\n");
			INDENT(-1);
			OUT("}\n");
		}
		return 1;
	}

	etype = _find_terminal_type(arg);
	/* those of the components of a type are checked for their own */
	if(etype & ASN_STRING_MASK)
		pattern_warn(arg, ct, etype);

	if(asn1f_time_kind(etype) >= 0) {
		cnst_inner_call[0] = '\0';
		return emit_time_constraint(arg, ct,
			(asn_time_kind_e)asn1f_time_kind(etype));
	}

	r_value=asn1constraint_compute_constraint_range(expr->Identifier, etype, ct, ACT_EL_RANGE,0,0,0);
	r_size =asn1constraint_compute_constraint_range(expr->Identifier, etype, ct, ACT_CT_SIZE, 0,0,0);
	has_excl = sz_of_type(arg, etype, ct, &excl);
	if(has_excl == 2 && r_size) {
		asn1constraint_range_free(r_size);
		r_size = 0;
	}
	if((r_value && r_value->empty_constraint)
	|| (r_size && r_size->empty_constraint)) {
		if(r_value) asn1constraint_range_free(r_value);
		if(r_size) asn1constraint_range_free(r_size);
		OUT("(void)td; (void)sptr;\n");
		OUT("ASN__CTFAIL(app_key, td, sptr,\n");
		OUT("\t\"%%s: constraint failed (%%s:%%d)\",\n");
		OUT("\ttd->name, __FILE__, __LINE__);\n");
		OUT("return -1;\n");
		return 0;
	}
	if(r_value) {
		if(r_value->incompatible
		|| r_value->empty_constraint
		|| (r_value->el_count == 0
			&& r_value->left.type == ARE_MIN
			&& r_value->right.type == ARE_MAX)
		|| (etype == ASN_BASIC_BOOLEAN
			&& r_value->left.value == 0
			&& r_value->right.value == 1)
		) {
			asn1constraint_range_free(r_value);
			r_value = 0;
		}
	}
	/*
	 * X.680 49.4: an extensible constraint allows values outside the root
	 * (X.691 encodes them as extension values), so the check of an
	 * extensible INTEGER value constraint has nothing to test.
	 */
	if(r_value && etype == ASN_BASIC_INTEGER && r_value->extensible) {
		asn1constraint_range_free(r_value);
		r_value = 0;
	}
	/*
	 * X.680 21.5, 51.8: a REAL WITH COMPONENTS restriction on the
	 * mantissa, base and exponent (and the special values that may be
	 * added to it by a union) decides which values are permitted.
	 */
	if(etype == ASN_BASIC_REAL) {
		asn1constraint_real_set(ct, &real_set);
		wc_parts = wc_needs_parts(ct);
		if(wc_unsupported(ct))
			WARNING("%s at line %d: a WITH COMPONENTS constraint "
				"of this REAL type is not checked (X.680 21.5, "
				"51.8)", expr->Identifier, expr->_lineno);
		real_wcomps = !wc_parts && !real_set.universe;
		if(real_wcomps) {
			enum asn1c_fitsfloat_e fits = real_storage_fits(arg);
			real_wide = (arg->flags & A1C_USE_WIDE_TYPES)
					&& fits == RL_NOTFIT;
			real_is_float = (fits == RL_FITS_FLOAT32);
		}
	}
	/*
	 * X.680 51.2, 51.4: a REAL single value or value range with a number,
	 * which the integer range above cannot hold.
	 */
	if(etype == ASN_BASIC_REAL && (wc_parts || rc_tree_has_real(ct))) {
		rc_wide = (arg->flags & A1C_USE_WIDE_TYPES)
			&& real_storage_fits(arg) == RL_NOTFIT;
		rc_base2 = rc_wide && !wc_parts && !real_set.universe
			&& real_set.n_boxes > 0;
		if(rc_base2) {
			int bi;
			for(bi = 0; bi < real_set.n_boxes; bi++)
				if(real_set.box[bi].bases != ASN1CNST_REAL_BASE2)
					rc_base2 = 0;
		}
		{
			asn1p_value_t *hv = rc_b2_hugeexp(ct);
			if(hv) {
				FATAL("%s: the exponent of the REAL value %s of the subtype "
					"is beyond 2^61 (about 2.3E18), more than the generated "
					"code holds (X.680 51.4.2)",
					expr->Identifier, asn1f_printable_value(hv));
				if(r_value) asn1constraint_range_free(r_value);
				if(r_size) asn1constraint_range_free(r_size);
				return -1;
			}
		}
		if(!rc_wide) {
			asn1p_value_t *bv = rc_b2_beyond(ct);
			if(bv) {
				FATAL("%s: the REAL value %s of the subtype is beyond the "
					"range of a double; -fwide-types holds it (X.680 51.4.2)",
					expr->Identifier, asn1f_printable_value(bv));
				if(r_value) asn1constraint_range_free(r_value);
				if(r_size) asn1constraint_range_free(r_size);
				return -1;
			}
		}
		if(wc_parts) {
			rc_wc.wide = rc_wide;
			rc_wc.is_float = !rc_wide
				&& real_storage_fits(arg) == RL_FITS_FLOAT32;
			if(rc_wide) {
				/* a REAL_t tells its base */
				rc_wc.base = ASN1CNST_REAL_BASE2
					| ASN1CNST_REAL_BASE10;
				real_vexpr = rc_expr(ct, 1);
			} else {
				/* a native value has no base: that of either */
				char *two, *ten;
				rc_wc.base = ASN1CNST_REAL_BASE2;
				two = rc_expr(ct, 1);
				rc_wc.base = ASN1CNST_REAL_BASE10;
				ten = rc_expr(ct, 1);
				real_vexpr = rc_or(two, ten);
			}
			rc_wc.base = 0;
		} else {
			real_vexpr = rc_expr(ct, 1);
		}
		if(!strcmp(real_vexpr, "1")) {
			free(real_vexpr);
			real_vexpr = NULL;
			rc_wc.count = 0;
		}
		/* none either where rc_expr() admits everything */
		if(r_value) {
			asn1constraint_range_free(r_value);
			r_value = 0;
		}
	}
	if(r_size) {
		if(r_size->incompatible
		|| r_size->empty_constraint
		|| (r_size->left.value == 0	/* or .type == MIN */
			&& r_size->right.type == ARE_MAX)
		) {
			asn1constraint_range_free(r_size);
			r_size = 0;
		}
	}
	/*
	 * X.680 6 (a decoder does not signal an error for an unexpected length
	 * or value of a type whose constraint is extensible), X.691 11.9: a
	 * length outside the root and the written additions may be valid in a
	 * later version. The check of an extensible SIZE has nothing to test,
	 * as that of an extensible INTEGER. A constraint applied serially after
	 * an extensible one is not extensible (X.680 50.11).
	 */
	if(r_size && r_size->extensible) {
		r_size_ext = r_size;
		r_size = 0;
	}

	if((etype & ASN_STRING_MASK) && string_ct_needs_tree(ct, etype)) {
		string_tree = 1;
		need_size = string_ct_has_kind(ct, ACT_CT_SIZE);
		if(r_size_ext) {
			asn1constraint_range_free(r_size_ext);
			r_size_ext = 0;
		}
		if(r_size) {
			asn1constraint_range_free(r_size);
			r_size = 0;
		}
		if(r_value) {
			asn1constraint_range_free(r_value);
			r_value = 0;
		}
	}

	/*
	 * Do we really need an "*st = sptr" pointer?
	 */
	switch(etype) {
	case ASN_BASIC_INTEGER:
	case ASN_BASIC_ENUMERATED:
		if(asn1c_type_fits_long(arg, arg->expr) == FL_NOTFIT)
			produce_st = 1;
		break;
	case ASN_BASIC_REAL:
        if((arg->flags & A1C_USE_WIDE_TYPES)
           && real_storage_fits(arg) == RL_NOTFIT)
            produce_st = 1;
		break;
	case ASN_BASIC_BIT_STRING:
	case ASN_BASIC_OCTET_STRING:
		produce_st = 1;
		break;
	default:
		if(etype & ASN_STRING_MASK)
			produce_st = 1;
		break;
	}
	if(produce_st) {
		const char *tname = asn1c_type_name(arg, arg->expr, TNF_SAFE);
		OUT("const %s_t *st = (const %s_t *)sptr;\n", tname, tname);
	}

	sv = sv_emit(arg, etype, ct, &sv_listed);
	if(sv >= 0 && produce_st)
		OUT("(void)st;\n");

	if(real_wcomps)
		emit_wcomps_set(arg, &real_set, "");
	for(i = 0; i < rc_wc.count; i++) {
		char suffix[16];
		/* a part may have dropped out of the expression */
		char used[32];
		snprintf(used, sizeof(used), "&asn_wcomps_%d)", i);
		if(!real_vexpr || !strstr(real_vexpr, used)) continue;
		snprintf(suffix, sizeof(suffix), "_%d", i);
		emit_wcomps_set(arg, &rc_wc.set[i], suffix);
	}

	/* none if only the WITH COMPONENTS tests of a REAL_t are left */
	real_value = real_vexpr && !(rc_wc.count && rc_wc.wide
		&& !strstr(real_vexpr, "value"));
	if(real_value)
		OUT("double value;\n");

	if(r_size || need_size || r_value || has_excl) {
		if(r_size || need_size || has_excl) {
			OUT("size_t size;\n");
		}
		if(r_value && etype == ASN_BASIC_INTEGER && produce_st
		   && range_has_wide_bound(r_value)) {
			/* Compare the INTEGER_t by value, no C type holds the bounds */
			wide_bounds.uidx = CNST_UIDX(arg);
			wide_ab = emit_range_comparison_code(r_value, "st", -1, -1,
							     &wide_bounds);
			for(i = 0; i < wide_bounds.count; i++) {
				char hex[sizeof(asn1c_integer_t) * 6 + 1];
				int j;
				hex[0] = '\0';
				for(j = 0; j < wide_bounds.bound[i].len; j++)
					sprintf(hex + strlen(hex), "%s0x%02x", j ? ", " : "",
						wide_bounds.bound[i].buf[j]);
				OUT("static const uint8_t asn_bound_%d_%d[] = {%s};\n",
					wide_bounds.uidx, i, hex);
			}
		} else if(r_value)
			switch(etype) {
			case ASN_BASIC_INTEGER:
			case ASN_BASIC_ENUMERATED:
				if(native_long_sign(arg, r_value) >= 0) {
					value_unsigned = 1;
					OUT("asn_uint_t value;\n");
				} else {
					OUT("asn_int_t value;\n");
				}
				break;
			case ASN_BASIC_REAL:
				if((arg->flags & A1C_USE_WIDE_TYPES)
				   && real_storage_fits(arg) == RL_NOTFIT)
					OUT("double value;\n");	/* st is a REAL_t, also for a value field */
				else
					OUT("%s value;\n", c_type_names(arg).type.constrained_c_name);
				break;
			case ASN_BASIC_BOOLEAN:
				OUT("BOOLEAN_t value;\n");
				break;
			default:
				break;
		}
	}

	OUT("\n");

	if(((etype & ASN_STRING_MASK) || etype == ASN_BASIC_OCTET_STRING
	    || etype == ASN_BASIC_BIT_STRING)
	   && emit_union_fill(arg, etype, ct)) {
		if(sv_listed) abuf_free(sv_listed);
		sv_listed = NULL;
	} else if((etype & ASN_STRING_MASK)
	   || (has_excl && etype == ASN_BASIC_OCTET_STRING))
		emit_string_fill(arg, etype, ct, r_size ? r_size : r_size_ext,
			has_excl ? &excl : NULL);
	else if(has_excl)
		emit_size_fill(arg, &excl);
	if(sv_listed)
		sv_emit_fill(arg, sv_listed);

	/*
	 * Protection against null input.
	 */
	OUT("if(!sptr) {\n");
		INDENT(+1);
		OUT("ASN__CTFAIL(app_key, td, sptr,\n");
		OUT("\t\"%%s: value not given (%%s:%%d)\",\n");
		OUT("\ttd->name, __FILE__, __LINE__);\n");
		OUT("return -1;\n");
		INDENT(-1);
	OUT("}\n");
	OUT("\n");

	if(cnst_inner_call[0]) {
		/* The inner subtyping constraints of the type (X.680 51.8) */
		OUT("if(%s(td, sptr, ctfailcb, app_key))\n", cnst_inner_call);
		OUT("\treturn -1;\n");
		OUT("\n");
		cnst_inner_call[0] = '\0';
	}

	if((r_value) && !wide_ab)
		emit_value_determination_code(arg, etype, r_value);
	if(real_value)
		emit_value_determination_code(arg, etype, NULL);
	if(r_size || need_size || has_excl)
		emit_size_determination_code(arg, etype);

	INDENT(-1);
	REDIR(OT_CTABLES);
	out_chunk_t **tables_mark = asn1c_output_mark(arg);
	/* Emit FROM() tables */
	alphabet_table_compiled =
		(asn1c_emit_constraint_tables(arg, (r_size || need_size)?1:0,
			!string_tree) == 1);
	if(string_tree) {
		int from_idx = 1;
		if(etype == ASN_STRING_NumericString
		|| etype == ASN_STRING_PrintableString
		|| etype == ASN_STRING_VisibleString
		|| etype == ASN_STRING_IA5String) {
			asn1cnst_range_t *br =
				asn1constraint_compute_constraint_range(
					expr->Identifier, etype, NULL,
					ACT_CT_FROM, 0, 0, 0);
			if(br && !br->incompatible && !br->empty_constraint) {
				OUT("static int check_permitted_alphabet_%d_0(const void *sptr) {\n",
					cnst_alpha_idx(arg, "check", 0));
				INDENT(+1);
				emit_alphabet_check_loop(arg, br, 0, 0, 0);
				OUT("return 0;\n");
				INDENT(-1);
				OUT("}\n");
				OUT("\n");
				base_check_emitted = 1;
			}
			asn1constraint_range_free(br);
		}
		string_tree_ab = abuf_new();
		if(emit_string_ct_tree(arg, etype, ct, 0, 0, &from_idx, string_tree_ab)) {
			abuf_free(string_tree_ab);
			string_tree_ab = 0;
			REDIR(OT_CODE);
			INDENT(+1);
			ret = -1;
			goto end;
		}
	}
	if(!string_tree && (etype & ASN_STRING_MASK)) {
		int k = 1;
		pattern_ab = abuf_new();
		emit_patterns(arg, etype, ct, &k, pattern_ab);
	}
	/* the type and its component have the same tables and functions */
	asn1c_drop_repeated_output(arg, tables_mark);
	REDIR(OT_CODE);
	INDENT(+1);

	/*
	 * Here is an if() {} else {} constraint checking code.
	 */
	int got_something = 0;
    int value_unused = 0;
	OUT("\n");
	OUT("if(");
	INDENT(+1);
		/*
		 * A named bit list value has each length from that of its last
		 * 1 bit on (X.680 22.7), so only the largest permitted size
		 * counts.
		 */
		if(etype == ASN_BASIC_BIT_STRING && !string_tree
		   && (r_size || has_excl) && sv_named_bits(arg)) {
			asn1c_integer_t max = ASN_INTEGER_MAX;
			if(r_size && r_size->right.type == ARE_VALUE)
				max = r_size->right.value;
			if(has_excl && !excl.n)
				max = -1;
			else if(has_excl && excl.r[excl.n - 1].hi < max)
				max = excl.r[excl.n - 1].hi;
			if(max < 0) {
				OUT("(0)");
				got_something++;
			} else if(max < INT64_MAX) {
				OUT("(%ssize <= %s)",
					max > 0xffffffffLL ? "(uint64_t)" : "",
					asn1p_itoa(max));
				got_something++;
			}
		} else if(r_size) {
            abuf *ab = emit_range_comparison_code(r_size, "size", 0, -1, 0);
            if(ab->length)  {
                OUT("(%s)", ab->buffer);
                got_something++;
            }
            abuf_free(ab);
		}
		/* a tree of string checks has the exclusions in it */
		if(has_excl && !string_tree
		   && !(etype == ASN_BASIC_BIT_STRING && sv_named_bits(arg))
		   && !(r_size && sz_is_range(&excl, r_size))) {
			abuf *ab = abuf_new();
			sz_expr(&excl, ab);
			if(got_something) { OUT("\n"); OUT(" && "); }
			OUT("(%s)", ab->buffer);
			got_something++;
			abuf_free(ab);
		}
		if(r_value) {
			if(got_something) { OUT("\n"); OUT(" && "); }
            abuf *ab;
            if(wide_ab) {
                ab = wide_ab;
                wide_ab = 0;
            } else if(etype == ASN_BASIC_INTEGER && !produce_st
                      && !value_unsigned && !r_value->el_count
                      && range_has_high_semi_bound(r_value)) {
                /* No signed native value reaches this bound. Comparing
                 * with a uint64 literal would promote negative inputs. */
                ab = abuf_new();
                abuf_printf(ab, "((void)value, 0)");
            } else if(etype == ASN_BASIC_BOOLEAN) {
                ab = emit_range_comparison_code(r_value, "value", 0, 1, 0);
            } else {
                ab = emit_range_comparison_code(r_value, "value",
                                                value_unsigned ? 0 : -1, -1, 0);
            }
            if(ab->length)  {
                OUT("(%s)", ab->buffer);
                got_something++;
            } else {
                value_unused = 1;
            }
            abuf_free(ab);
		}
		if(real_vexpr) {
			if(got_something) { OUT("\n"); OUT(" && "); }
			OUT("(%s)", real_vexpr);
			got_something++;
		}
		if(real_wcomps) {
			if(got_something) { OUT("\n"); OUT(" && "); }
			if(real_wide)
				OUT("asn_REAL_wcomps_REAL(st, &asn_wcomps)");
			else
				OUT("asn_REAL_wcomps_double("
					"%s*(const %s *)sptr, %d, "
					"&asn_wcomps)",
					real_is_float ? "(double)" : "",
					real_is_float ? "float" : "double",
					real_is_float);
			got_something++;
		}
		if(alphabet_table_compiled && !string_tree) {
			if(got_something) { OUT("\n"); OUT(" && "); }
			OUT("!check_permitted_alphabet_%d(%s)",
				cnst_alpha_idx(arg, "check", -1),
				produce_st ? "st" : "sptr");
            got_something++;
        }
		if(string_tree) {
			if(got_something) { OUT("\n"); OUT(" && "); }
			if(etype == ASN_STRING_BMPString) {
				OUT("!(st->size & 1) && ");
			} else if(etype == ASN_STRING_UniversalString) {
				OUT("!(st->size & 3) && ");
			} else if(etype == ASN_STRING_UTF8String
				  && string_ct_has_kind(ct, ACT_CT_PATTERN)) {
				/* a broken value is in no set, excluded or not */
				OUT("UTF8String_length(st) >= 0 && ");
			}
			if(base_check_emitted) {
				OUT("!check_permitted_alphabet_%d_0(st) && ",
					cnst_alpha_idx(arg, "check", 0));
			}
			OUT("%s", string_tree_ab->buffer);
			abuf_free(string_tree_ab);
			string_tree_ab = 0;
			got_something++;
		}
		if(pattern_ab && pattern_ab->length) {
			if(got_something) { OUT("\n"); OUT(" && "); }
			OUT("%s", pattern_ab->buffer);
			got_something++;
		}
		if(sv >= 0) {
			if(got_something) { OUT("\n"); OUT(" && "); }
			OUT("asn_value_set_%d(td, sptr)", sv);
			got_something++;
		}
		if(!got_something) {
			OUT("1 /* No applicable constraints whatsoever */");
			OUT(") {\n");
			INDENT(-1);
			if(produce_st) {
				INDENTED(OUT("(void)st; /* Unused variable */\n"));
			}
			if(value_unused) {
				INDENTED(OUT("(void)value; /* Unused variable */\n"));
			}
			INDENTED(OUT("/* Nothing is here. See below */\n"));
			OUT("}\n");
			OUT("\n");
			ret = 1;
			goto end;
		}
	INDENT(-1);
	OUT(") {\n");
		INDENT(+1);
		/*
		 * The members of a constructed type are checked by the function
		 * of its base type; so is the form of a string or an identifier
		 * whose single values are all that is checked here.
		 */
		if(etype == ASN_CONSTR_SEQUENCE_OF || etype == ASN_CONSTR_SET_OF
		   || (sv >= 0 && (got_something == 1
			|| etype == ASN_CONSTR_SEQUENCE || etype == ASN_CONSTR_SET
			|| etype == ASN_CONSTR_CHOICE))) {
			if(cnst_override) {
				OUT("/* Constraint check succeeded */\n");
				OUT("return 0;\n");
			} else {
				OUT("/* Perform validation of the %s */\n",
					etype == ASN_CONSTR_SEQUENCE_OF
					|| etype == ASN_CONSTR_SET_OF
					? "inner elements"
					: etype == ASN_CONSTR_SEQUENCE
					|| etype == ASN_CONSTR_SET
					|| etype == ASN_CONSTR_CHOICE
					? "inner components" : "form of the value");
				if(type_level)
					OUT("return asn_DEF_%s.encoding_constraints.general_constraints(td, sptr, ctfailcb, app_key);\n",
						c_name(arg).type.base_name);
				else
					OUT("return td->encoding_constraints.general_constraints(td, sptr, ctfailcb, app_key);\n");
			}
		} else {
			OUT("/* Constraint check succeeded */\n");
			OUT("return 0;\n");
		}
		INDENT(-1);
	OUT("} else {\n");
		INDENT(+1);
			OUT("ASN__CTFAIL(app_key, td, sptr,\n");
			OUT("\t\"%%s: constraint failed (%%s:%%d)\",\n");
			OUT("\ttd->name, __FILE__, __LINE__);\n");
			OUT("return -1;\n");
		INDENT(-1);
	OUT("}\n");

end:
	if (wide_ab) abuf_free(wide_ab);
	if (pattern_ab) abuf_free(pattern_ab);
	free(real_vexpr);
	free(wide_bounds.bound);
	if (r_value) asn1constraint_range_free(r_value);
	if (r_size) asn1constraint_range_free(r_size);
	if (r_size_ext) asn1constraint_range_free(r_size_ext);

	return ret;
}

static void
emit_per_range_map_fns(arg_t *arg, const asn1cnst_range_t *range) {
	int v2c_idx = cnst_alpha_idx(arg, "v2c", 0);
	asn1c_integer_t off = 0;
	int i;
	int n = range->el_count ? range->el_count : 1;

	OUT("static int permitted_alphabet_v2c_%d(unsigned int value) {\n",
		v2c_idx);
	INDENT(+1);
	for(i = 0; i < n; i++) {
		const asn1cnst_range_t *r =
			range->el_count ? range->elements[i] : range;
		asn1c_integer_t l = r->left.value;
		asn1c_integer_t h = r->right.value;
		if(l == h) {
			OUT("if(value == %uU) return %lld;\n",
				(unsigned int)l, (long long)off);
		} else {
			OUT("if(value >= %uU && value <= %uU) "
				"return (int)(value - %uU + %uU);\n",
				(unsigned int)l, (unsigned int)h,
				(unsigned int)l, (unsigned int)off);
		}
		off += (h - l + 1);
	}
	OUT("return -1;\n");
	INDENT(-1);
	OUT("}\n");

	off = 0;
	OUT("static int permitted_alphabet_c2v_%d(unsigned int code) {\n",
		v2c_idx);
	INDENT(+1);
	for(i = 0; i < n; i++) {
		const asn1cnst_range_t *r =
			range->el_count ? range->elements[i] : range;
		asn1c_integer_t l = r->left.value;
		asn1c_integer_t h = r->right.value;
		asn1c_integer_t cnt = h - l + 1;
		if(cnt == 1) {
			OUT("if(code == %uU) return %lld;\n",
				(unsigned int)off, (long long)l);
		} else if(off == 0) {
			OUT("if(code <= %uU) return (int)(code + %uU);\n",
				(unsigned int)(cnt - 1), (unsigned int)l);
		} else {
			OUT("if(code >= %uU && code <= %uU) "
				"return (int)((code - %uU) + %uU);\n",
				(unsigned int)off,
				(unsigned int)(off + cnt - 1),
				(unsigned int)off, (unsigned int)l);
		}
		off += cnt;
	}
	OUT("return -1;\n");
	INDENT(-1);
	OUT("}\n");
	OUT("\n");
}

static int
string_ct_has_kind(const asn1p_constraint_t *ct,
                   enum asn1p_constraint_type_e kind) {
	unsigned int i;
	if(!ct) return 0;
	if(ct->type == kind) return 1;
	for(i = 0; i < ct->el_count; i++) {
		if(string_ct_has_kind(ct->elements[i], kind))
			return 1;
	}
	return 0;
}

static int
string_ct_needs_tree(const asn1p_constraint_t *ct, asn1p_expr_type_e etype) {
	unsigned int i;
	if(!ct) return 0;
	switch(ct->type) {
	case ACT_EL_VALUE:
		return 1;
	case ACT_CA_UNI:
	case ACT_CA_CSV:
		if(string_ct_has_kind(ct, ACT_CT_SIZE)
		&& string_ct_has_kind(ct, ACT_CT_FROM))
			return 1;
		/* a union with PATTERN is no test of its parts one by one */
		if(ct->el_count > 1 && pattern_checked(ct, etype))
			return 1;
		break;
	case ACT_CA_EXC:
		if(ct->el_count == 2
		&& (string_ct_has_kind(ct->elements[0], ACT_CT_SIZE)
		    || string_ct_has_kind(ct->elements[1], ACT_CT_SIZE)
		    || string_ct_has_kind(ct->elements[0], ACT_CT_FROM)
		    || string_ct_has_kind(ct->elements[1], ACT_CT_FROM)
		    || pattern_checked(ct, etype)))
			return 1;
		break;
	case ACT_CA_AEX:
		return 1;
	case ACT_CA_SET:
	case ACT_CA_INT:
		break;
	default:
		return 0;
	}
	for(i = 0; i < ct->el_count; i++) {
		if(string_ct_needs_tree(ct->elements[i], etype))
			return 1;
	}
	return 0;
}

static int
emit_string_single_value(arg_t *arg, asn1p_expr_type_e etype,
                         const asn1p_value_t *v, int *from_idx, abuf *ab) {
	uint8_t tmp[4];
	const uint8_t *buf = NULL;
	uint8_t *own = NULL;
	size_t len = 0, i;

	if(!v) {
		abuf_str(ab, "(1)");
		return 0;
	}
	if(v->type == ATV_STRING) {
		if(default_string_width(etype) > 1) {
			const char *why = "";
			own = default_ucs_convert(etype, v, &len, &why);
			if(!own) {
				FATAL("%s: %s (X.680 51.2)",
				      arg->expr->Identifier, why);
				return -1;
			}
			buf = own;
		} else {
			buf = v->value.string.buf;
			len = (size_t)v->value.string.size;
		}
	} else if(v->type == ATV_TUPLE || v->type == ATV_QUADRUPLE) {
		uint32_t cp = (uint32_t)v->value.v_integer;
		if(etype == ASN_STRING_UniversalString) {
			tmp[0] = (cp >> 24) & 0xff;
			tmp[1] = (cp >> 16) & 0xff;
			tmp[2] = (cp >> 8) & 0xff;
			tmp[3] = cp & 0xff;
			len = 4;
		} else if(etype == ASN_STRING_BMPString) {
			if(cp > 0xffff) {
				FATAL("%s: character U+%X does not fit BMPString",
				      arg->expr->Identifier, (unsigned)cp);
				return -1;
			}
			tmp[0] = (cp >> 8) & 0xff;
			tmp[1] = cp & 0xff;
			len = 2;
		} else if(etype == ASN_STRING_UTF8String) {
			if(cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff)) {
				FATAL("%s: invalid Unicode scalar value U+%X",
				      arg->expr->Identifier, (unsigned)cp);
				return -1;
			}
			if(cp < 0x80) {
				tmp[0] = (uint8_t)cp;
				len = 1;
			} else if(cp < 0x800) {
				tmp[0] = (uint8_t)(0xc0 | (cp >> 6));
				tmp[1] = (uint8_t)(0x80 | (cp & 0x3f));
				len = 2;
			} else if(cp < 0x10000) {
				tmp[0] = (uint8_t)(0xe0 | (cp >> 12));
				tmp[1] = (uint8_t)(0x80 | ((cp >> 6) & 0x3f));
				tmp[2] = (uint8_t)(0x80 | (cp & 0x3f));
				len = 3;
			} else {
				tmp[0] = (uint8_t)(0xf0 | (cp >> 18));
				tmp[1] = (uint8_t)(0x80 | ((cp >> 12) & 0x3f));
				tmp[2] = (uint8_t)(0x80 | ((cp >> 6) & 0x3f));
				tmp[3] = (uint8_t)(0x80 | (cp & 0x3f));
				len = 4;
			}
		} else {
			if(cp > 0xff) {
				FATAL("%s: character %u does not fit 8-bit string",
				      arg->expr->Identifier, (unsigned)cp);
				return -1;
			}
			tmp[0] = (uint8_t)cp;
			len = 1;
		}
		buf = tmp;
	} else {
		abuf_str(ab, "(1)");
		return 0;
	}

	if(len == 0) {
		abuf_str(ab, "(st->size == 0)");
	} else {
		int idx = (*from_idx)++;
		OUT("static const uint8_t sv_%d_%d[] = {",
		    cnst_alpha_idx(arg, "sv", idx), idx);
		for(i = 0; i < len; i++) {
			OUT("%s0x%02x", i ? ", " : " ", (unsigned)buf[i]);
		}
		OUT(" };\n");
		abuf_printf(ab,
			"(st->size == %lu && st->buf"
			" && memcmp(st->buf, sv_%d_%d, %lu) == 0)",
			(unsigned long)len, cnst_alpha_idx(arg, "sv", idx), idx,
			(unsigned long)len);
	}
	free(own);
	return 0;
}

/*
 * Is the SIZE of a tree of string checks to be tested by its set, not by the
 * computed range: where EXCEPT takes sizes away, or the range is not the set
 * which is known exactly.
 */
static int
sz_differs(const asn1p_constraint_t *ct, const asn1cnst_range_t *r,
	   int negated, struct sizes *s) {
	struct sizes other;

	if(sz_excluded(ct, 0, !negated, s)) return 1;
	sz_walk(ct, 0, negated, 1, &other);
	return sz_same(s, &other) && !sz_is_range(s, r);
}

static int
emit_string_ct_tree(arg_t *arg, asn1p_expr_type_e etype,
                    const asn1p_constraint_t *ct, int root_only, int negated,
                    int *from_idx, abuf *ab) {
	unsigned int i;

	if(!ct) {
		abuf_str(ab, "(1)");
		return 0;
	}

	switch(ct->type) {
	case ACT_EL_VALUE:
		if(ct->value && ct->value->unresolved_charlist) {
			/* An unknown set must not make the complete check refuse. */
			abuf_str(ab, negated ? "((void)st, 0)" : "((void)st, 1)");
			return 0;
		}
		return emit_string_single_value(arg, etype, ct->value,
			from_idx, ab);
	case ACT_CT_PATTERN:
		/* not decided: it passes, also where it is excluded */
		if(!pattern_decided(ct, etype)) {
			abuf_str(ab, negated ? "0" : "1");
			break;
		}
		if(emit_pattern_fn(arg, etype, ct, (*from_idx)++, ab,
				   negated ? "== 1" : "!= 0"))
			return -1;
		break;
	case ACT_CT_SIZE: {
		asn1cnst_range_t *rs = asn1constraint_compute_constraint_range(
			arg->expr->Identifier, etype, ct, ACT_CT_SIZE, 0, 0, 0);
		struct sizes s;
		if(!rs || rs->incompatible || rs->extensible) {
			abuf_str(ab, "(1)");
		} else if(sz_differs(ct, rs, negated, &s)) {
			abuf_str(ab, "(");
			sz_expr(&s, ab);
			abuf_str(ab, ")");
		} else if(rs->empty_constraint) {
			abuf_str(ab, "(0)");
		} else if(rs->left.type == ARE_VALUE && rs->left.value == 0
			&& rs->right.type == ARE_MAX) {
			abuf_str(ab, "(1)");
		} else {
			abuf *rb = emit_range_comparison_code(rs, "size", 0, -1, 0);
			if(rb->length) {
				abuf_printf(ab, "(%s)", rb->buffer);
			} else {
				abuf_str(ab, "(1)");
			}
			abuf_free(rb);
		}
		asn1constraint_range_free(rs);
		break;
	}
	case ACT_CT_FROM: {
		int wide = (etype == ASN_STRING_UTF8String
			|| etype == ASN_STRING_BMPString
			|| etype == ASN_STRING_UniversalString);
		asn1c_integer_t maxcp = etype == ASN_STRING_UTF8String ? 0x10ffff
			: etype == ASN_STRING_BMPString ? 0xffff
			: etype == ASN_STRING_UniversalString ? 0x7fffffff : 0xff;
		asn1c_integer_t *iv = 0;
		size_t ivn = 0;
		int r = asn1constraint_alphabet_intervals(ct, wide, maxcp, &iv, &ivn);
		if(r > 0) {
			iv_clip_to_type(etype, &iv, &ivn);
			int idx = (*from_idx)++;
			OUT("static int check_permitted_alphabet_%d_%d(const void *sptr) {\n",
				cnst_alpha_idx(arg, "check", idx), idx);
			INDENT(+1);
			emit_alphabet_check_loop(arg, 0, iv, ivn, 1);
			OUT("return 0;\n");
			INDENT(-1);
			OUT("}\n");
			OUT("\n");
			abuf_printf(ab, "(!check_permitted_alphabet_%d_%d(st))",
				cnst_alpha_idx(arg, "check", idx), idx);
		} else {
			abuf_str(ab, "(1)");
		}
		free(iv);
		break;
	}
	case ACT_CA_SET:
	case ACT_CA_INT: {
		int first = 1;
		abuf_str(ab, "(");
		for(i = 0; i < ct->el_count; i++) {
			int ro = root_only || (ct->type == ACT_CA_SET && i + 1 < ct->el_count);
			if(!first) abuf_str(ab, " && ");
			if(emit_string_ct_tree(arg, etype, ct->elements[i], ro, negated,
				from_idx, ab))
				return -1;
			first = 0;
		}
		if(first) abuf_str(ab, "1");
		abuf_str(ab, ")");
		break;
	}
	case ACT_CA_UNI:
	case ACT_CA_CSV: {
		int first = 1;
		/* an extensible set: a PATTERN there refuses no value */
		if(pattern_extensible(ct)
		   && string_ct_has_kind(ct, ACT_CT_PATTERN)) {
			abuf_str(ab, negated ? "0" : "1");
			break;
		}
		abuf_str(ab, "(");
		for(i = 0; i < ct->el_count; i++) {
			if(ct->elements[i]->type == ACT_EL_EXT) {
				if(root_only) break;
				continue;
			}
			if(!first) abuf_str(ab, " || ");
			if(emit_string_ct_tree(arg, etype, ct->elements[i],
				root_only, negated, from_idx, ab))
				return -1;
			first = 0;
		}
		if(first) abuf_str(ab, "0");
		abuf_str(ab, ")");
		break;
	}
	case ACT_CA_EXC:
		if(ct->el_count == 2) {
			abuf_str(ab, "(");
			if(emit_string_ct_tree(arg, etype, ct->elements[0],
				root_only, negated, from_idx, ab))
				return -1;
			abuf_str(ab, " && !");
			if(emit_string_ct_tree(arg, etype, ct->elements[1],
				root_only, !negated, from_idx, ab))
				return -1;
			abuf_str(ab, ")");
		} else {
			abuf_str(ab, "(1)");
		}
		break;
	case ACT_CA_AEX:
		if(ct->el_count == 1) {
			abuf_str(ab, "(!");
			if(emit_string_ct_tree(arg, etype, ct->elements[0],
				root_only, !negated, from_idx, ab))
				return -1;
			abuf_str(ab, ")");
		} else {
			abuf_str(ab, "(1)");
		}
		break;
	default:
		abuf_str(ab, "(1)");
		break;
	}
	return 0;
}

static int
asn1c_emit_constraint_tables(arg_t *arg, int got_size, int emit_check_fn) {
	asn1c_integer_t range_start;
	asn1c_integer_t range_stop;
	asn1p_expr_type_e etype;
	asn1cnst_range_t *range;
	asn1p_constraint_t *ct;
	int max_table_size = 256;
	int table[256];
	int use_table;
	asn1c_integer_t *iv = 0;	/* The permitted characters, exactly */
	size_t ivn = 0;
	int iv_mode = 0;

	ct = cnst_override ? cnst_override : arg->expr->combined_constraints;
	if(!ct) return 0;

	etype = _find_terminal_type(arg);

	range = asn1constraint_compute_PER_range(arg->expr->Identifier, etype, ct, ACT_CT_FROM, 0,0,0);
	if(!range) return 0;

	if(range->incompatible
	|| range->empty_constraint) {
		asn1constraint_range_free(range);
		return 0;
	}

	if(range->left.type == ARE_MIN
	&& range->right.type == ARE_MAX) {
		/*
		 * The permitted alphabet constraint checker code guarantees
		 * that either both bounds (left/right) are present, or
		 * they're absent simultaneously. Thus, this assertion
		 * legitimately holds true.
		 */
		assert(range->el_count == 0);
		/* The full range is specified. Ignore it. */
		asn1constraint_range_free(range);
		return 0;
	}

	range_start = range->left.value;
	range_stop = range->right.value;
	assert(range->left.type == ARE_VALUE);
	assert(range->right.type == ARE_VALUE);
	assert(range_start <= range_stop);

	range_start = 0;	/* Force old behavior */

	/*
	 * Check if we need a test table to check the alphabet.
	 */
	use_table = 1;
	if(range->el_count == 0) {
		/*
		 * It's better to have a short if() check
		 * than waste 1k of table space
		 */
		use_table = 0;
	}
	if((range_stop - range_start) > 255)
		use_table = 0;
	if(etype == ASN_STRING_UTF8String) {
		if(range_stop >= 0x80)
			use_table = 0;
		else
			max_table_size = 128;
	}

	/*
	 * The permitted alphabet as the characters of the value are tested
	 * (X.680 51.7): the code points of a UTF8String, BMPString or
	 * UniversalString, EXCEPT taken away, all parts of the constraint
	 * applied. The tables below are what PER sends (X.691 9.3.19 ignores
	 * EXCEPT; a UTF8String alphabet is not PER-visible).
	 */
	if(etype & ASN_STRING_MASK) {
		int wide = (etype == ASN_STRING_UTF8String
			|| etype == ASN_STRING_BMPString
			|| etype == ASN_STRING_UniversalString);
		asn1c_integer_t maxcp = etype == ASN_STRING_UTF8String ? 0x10ffff
			: etype == ASN_STRING_BMPString ? 0xffff
			: etype == ASN_STRING_UniversalString ? 0x7fffffff : 0xff;
		int r = asn1constraint_alphabet_intervals(ct, wide, maxcp, &iv, &ivn);
		if(r > 0) {
			iv_mode = 1;
			iv_clip_to_type(etype, &iv, &ivn);
		}
		/* what the range holds is right for the 8-bit strings and the
		 * strings of code points up to 255 when it is the same set */
		if(iv_mode && etype != ASN_STRING_UTF8String
		   && range_same_as_iv(range, iv, ivn, maxcp))
			iv_mode = 0;
		if(iv_mode && (etype == ASN_STRING_UTF8String
			|| !(arg->flags & A1C_GEN_PER)
			|| !(etype & ASN_STRING_KM_MASK)))
			use_table = 0;
		if(!emit_check_fn && (cnst_override
			|| !(arg->flags & A1C_GEN_PER)
			|| !(etype & ASN_STRING_KM_MASK)))
			use_table = 0;
	}

	if(use_table) {
		int cardinal = 0;
		int i, n = 0;
		int untl;
		memset(table, 0, sizeof(table));
		for(i = -1; i < range->el_count; i++) {
			asn1cnst_range_t *r;
			asn1c_integer_t v;
			if(i == -1) {
				if(range->el_count) continue;
				r = range;
			} else {
				r = range->elements[i];
			}
			for(v = r->left.value; v <= r->right.value; v++) {
				assert((v - range_start) >= 0);
				assert((v - range_start) < max_table_size);
				table[v - range_start] = ++n;
			}
		}

		untl = (range_stop - range_start) + 1;
		untl += (untl % 16)?16 - (untl % 16):0;
		OUT("static const int permitted_alphabet_table_%d[%d] = {\n",
			cnst_alpha_idx(arg, "table", 0), max_table_size);
		for(n = 0; n < untl; n++) {
			cardinal += table[n] ? 1 : 0;
			OUT("%2d,", table[n]);
			if(!((n+1) % 16)) {
				int c;
				if(!n || (n-15) + range_start >= 0x80) {
					OUT("\n");
					continue;
				}
				OUT("\t/* ");
				for(c = n - 15; c <= n; c++) {
					if(table[c]) {
						int a = c + range_start;
						if(a > 0x20 && a < 0x80)
							OUT("%c", a);
						else
							OUT(".");
					} else {
						OUT(" ");
					}
				}
				OUT(" */");
				OUT("\n");
			}
		}
		OUT("};\n");

		if(!cnst_override
		&& (arg->flags & A1C_GEN_PER)
		&& (etype & ASN_STRING_KM_MASK)
		&& !range->not_PER_visible
		&& !range->extensible) {
		    int c;
		    OUT("static const int permitted_alphabet_code2value_%d[%d] = {\n",
			cnst_alpha_idx(arg, "code2value", 0), cardinal);
		    for(n = c = 0; c < max_table_size; c++) {
			if(table[c]) {
				OUT("%d,", c);
				if(!((++n) % 16)) OUT("\n");
			}
		    }
		    OUT("};\n");
		    OUT("\n");
		    DEBUG("code2value map gen for %s", arg->expr->Identifier);
		    arg->expr->_mark |= TM_PERFROMCT;
		}

		OUT("\n");
	} else {
		/*
		 * This permitted alphabet check will be
		 * expressed using conditional statements
		 * instead of table lookups. Table would be
		 * to large or otherwise inappropriate (too sparse?).
		 * If code points exceed 255 on a known-multiplier string,
		 * PER still needs v2c/c2v in canonical code-point order.
		 */
		if(!cnst_override
		&& (arg->flags & A1C_GEN_PER)
		&& (etype & ASN_STRING_KM_MASK)
		&& !range->not_PER_visible
		&& !range->extensible
		&& range->el_count > 0
		&& range_stop > 255) {
			emit_per_range_map_fns(arg, range);
			arg->expr->_mark |= TM_PERFROMCT | TM_PERFROMFN;
		}
	}

	if(etype == ASN_STRING_UTF8String && !iv_mode && got_size) {
		/* nothing but the syntax, which the length determination tests */
		free(iv);
		asn1constraint_range_free(range);
		return 0;
	}
	if(!emit_check_fn) {
		free(iv);
		asn1constraint_range_free(range);
		return 0;
	}
	OUT("static int check_permitted_alphabet_%d(const void *sptr) {\n",
			cnst_alpha_idx(arg, "check", -1));
	INDENT(+1);
	if(etype == ASN_STRING_UTF8String && !iv_mode) {
		OUT("if(UTF8String_length((const UTF8String_t *)sptr) < 0)\n");
		OUT("\treturn -1; /* Alphabet (sic!) test failed. */\n");
		OUT("\n");
	} else if(iv_mode) {
		emit_alphabet_check_loop(arg, 0, iv, ivn, 1);
	} else if(use_table) {
		OUT("const int *table = permitted_alphabet_table_%d;\n",
			cnst_alpha_idx(arg, "table", 0));
		emit_alphabet_check_loop(arg, 0, 0, 0, 0);
	} else {
		emit_alphabet_check_loop(arg, range, 0, 0, 0);
	}
	OUT("return 0;\n");
	INDENT(-1);
	OUT("}\n");
	OUT("\n");

	free(iv);
	asn1constraint_range_free(range);

	return 1;
}

/* The largest code point of the characters of a string type */
static asn1c_integer_t
iv_natural_stop(asn1p_expr_type_e t) {
	switch(t) {
	case ASN_STRING_UTF8String: return 0x10ffff;
	case ASN_STRING_BMPString: return 0xffff;
	case ASN_STRING_UniversalString: return 0x7fffffff;
	default: return 0xff;
	}
}

static int
iv_cmp(const void *a, const void *b) {
	asn1c_integer_t x = *(const asn1c_integer_t *)a;
	asn1c_integer_t y = *(const asn1c_integer_t *)b;
	return x < y ? -1 : x > y;
}

/*
 * Whether the characters that the range of the PER oriented computation holds
 * are the same as the permitted intervals found exactly: then the code made
 * from the range (a table, or a comparison) is right as it is.
 */
static int
range_same_as_iv(const asn1cnst_range_t *range, const asn1c_integer_t *iv,
		size_t ivn, asn1c_integer_t maxcp) {
	size_t n = range->el_count ? range->el_count : 1;
	asn1c_integer_t (*r)[2] = calloc(n, sizeof(*r));
	size_t i, m = 0, k;
	int same = 1;

	if(!r) return 0;
	for(i = 0; i < n; i++) {
		const asn1cnst_range_t *e = range->el_count ? range->elements[i] : range;
		if(e->left.type != ARE_VALUE || e->right.type != ARE_VALUE
		   || e->left.value > e->right.value) {
			free(r);
			return 0;
		}
		r[i][0] = e->left.value < 0 ? 0 : e->left.value;
		r[i][1] = e->right.value > maxcp ? maxcp : e->right.value;
	}
	qsort(r, n, sizeof(*r), iv_cmp);
	for(i = 0; i < n; i++) {		/* merge */
		if(r[i][0] > r[i][1]) continue;
		if(m && r[i][0] <= r[m - 1][1] + 1) {
			if(r[i][1] > r[m - 1][1]) r[m - 1][1] = r[i][1];
		} else {
			r[m][0] = r[i][0];
			r[m][1] = r[i][1];
			m++;
		}
	}
	if(m != ivn) same = 0;
	for(k = 0; same && k < m; k++)
		if(r[k][0] != iv[2 * k] || r[k][1] != iv[2 * k + 1]) same = 0;
	free(r);
	return same;
}

static int
emit_alphabet_check_loop(arg_t *arg, asn1cnst_range_t *range,
		const asn1c_integer_t *iv, size_t ivn, int iv_mode) {
	asn1c_integer_t natural_stop;
	asn1p_expr_t *terminal;
	const char *tname;

	terminal = asn1f_find_terminal_type_ex(arg->asn, arg->ns, arg->expr);
	if(terminal) {
		OUT("/* The underlying type is %s */\n",
			ASN_EXPR_TYPE2STR(terminal->expr_type));
	} else {
		terminal = arg->expr;
	}
	tname = asn1c_type_name(arg, terminal, TNF_SAFE);
	OUT("const %s_t *st = (const %s_t *)sptr;\n", tname, tname);

	switch(terminal->expr_type) {
	case ASN_STRING_UTF8String:
		OUT("const uint8_t *ch;\n");
		OUT("const uint8_t *end;\n");
		OUT("\n");
		/* The alphabet is of characters: the string is decoded, so it
		 * must be well-formed first (X.680 51.7). */
		OUT("if(UTF8String_length(st) < 0) return -1;\n");
		OUT("ch = st->buf;\n");
		OUT("end = st->size ? ch + st->size : ch;\n");
		OUT("while(ch < end) {\n");
			INDENT(+1);
			OUT("uint32_t cv = *ch++;\n");
			if(range || iv_mode) {
				OUT("if(cv >= 0xc0) {\n");
				OUT("\tint more = cv >= 0xf0 ? 3 : cv >= 0xe0 ? 2 : 1;\n");
				OUT("\tcv &= 0x1f >> (more - 1);\n");
				OUT("\twhile(more-- > 0) cv = (cv << 6) | (*ch++ & 0x3f);\n");
				OUT("}\n");
			} else {
				OUT("if(cv >= 0x80) return -1;\n");
			}
		natural_stop = 0xffffffffUL;
		break;
	case ASN_STRING_UniversalString:
		OUT("const uint8_t *ch = st->buf;\n");
		OUT("const uint8_t *end = st->size ? ch + st->size : ch;\n");
		OUT("\n");
		OUT("if(st->size %% 4) return -1; /* (size%%4)! */\n");
		OUT("for(; ch < end; ch += 4) {\n");
			INDENT(+1);
			OUT("uint32_t cv = ((uint32_t)ch[0] << 24)\n");
			OUT("\t\t| (ch[1] << 16)\n");
			OUT("\t\t| (ch[2] << 8)\n");
			OUT("\t\t|  ch[3];\n");
			if(!range && !iv_mode) OUT("if(cv > 255) return -1;\n");
		natural_stop = 0xffffffffUL;
		break;
	case ASN_STRING_BMPString:
		OUT("const uint8_t *ch = st->buf;\n");
		OUT("const uint8_t *end = st->size ? ch + st->size : ch;\n");
		OUT("\n");
		OUT("if(st->size %% 2) return -1; /* (size%%2)! */\n");
		OUT("for(; ch < end; ch += 2) {\n");
			INDENT(+1);
			OUT("uint16_t cv = (ch[0] << 8)\n");
			OUT("\t\t| ch[1];\n");
			if(!range && !iv_mode) OUT("if(cv > 255) return -1;\n");
		natural_stop = 0xffff;
		break;
	case ASN_BASIC_OCTET_STRING:
	default:
		OUT("const uint8_t *ch = st->buf;\n");
		OUT("const uint8_t *end = st->size ? ch + st->size : ch;\n");
		OUT("\n");
		OUT("for(; ch < end; ch++) {\n");
			INDENT(+1);
			OUT("uint8_t cv = *ch;\n");
		natural_stop = 0xff;
		break;
	}

	if(iv_mode) {
		abuf *ab = abuf_new();
		size_t k;
		if(!ivn) abuf_str(ab, "0");
		for(k = 0; k < ivn; k++) {
			asn1c_integer_t lo = iv[2 * k], hi = iv[2 * k + 1];
			if(k) abuf_str(ab, " || ");
			if(lo == hi)
				abuf_printf(ab, "(cv == %lu)", (unsigned long)lo);
			else if(lo == 0)
				abuf_printf(ab, "(cv <= %lu)", (unsigned long)hi);
			else if(hi >= iv_natural_stop(terminal->expr_type))
				abuf_printf(ab, "(cv >= %luU)", (unsigned long)lo);
			else
				abuf_printf(ab, "(cv >= %lu && cv <= %lu)",
					(unsigned long)lo, (unsigned long)hi);
		}
		OUT("if(!(%s)) return -1;\n", ab->buffer);
		abuf_free(ab);
	} else if(range) {
        abuf *ab = emit_range_comparison_code(range, "cv", 0, natural_stop, 0);
        if(ab->length) {
            OUT("if(!(%s)) return -1;\n", ab->buffer);
        } else {
            OUT("(void)cv; /* Unused variable */\n");
        }
        abuf_free(ab);
	} else {
		OUT("if(!table[cv]) return -1;\n");
	}

	INDENT(-1);
	OUT("}\n");

	return 0;
}

static void
abuf_oint(abuf *ab, asn1c_integer_t v) {
    abuf_printf(ab, "%s", asn1p_c_literal(v));
}

static int
bound_is_wide(asn1c_integer_t v) {
    if(sizeof(asn1c_integer_t) <= 8)
        return 0;
    return v < (-(asn1c_integer_t)9223372036854775807LL - 1)
           || v > (asn1c_integer_t)18446744073709551615ULL;
}

/* Lowest and highest explicit bound among the (leaf) ranges */
static void
range_value_extent(asn1cnst_range_t *range, int *any, asn1c_integer_t *lo,
                   asn1c_integer_t *hi) {
    int i;

    if(range->el_count) {
        for(i = 0; i < range->el_count; i++)
            range_value_extent(range->elements[i], any, lo, hi);
        return;
    }
    if(range->left.type == ARE_VALUE) {
        if(!*any || range->left.value < *lo) *lo = range->left.value;
        if(!*any || range->left.value > *hi) *hi = range->left.value;
        *any = 1;
    }
    if(range->right.type == ARE_VALUE) {
        if(!*any || range->right.value < *lo) *lo = range->right.value;
        if(!*any || range->right.value > *hi) *hi = range->right.value;
        *any = 1;
    }
}

/* Is there an (lb..MAX) with a lower bound above 2^63-1? */
static int
range_has_high_semi_bound(asn1cnst_range_t *range) {
    int i;

    for(i = 0; i < range->el_count; i++)
        if(range_has_high_semi_bound(range->elements[i]))
            return 1;
    return range->left.type == ARE_VALUE && range->right.type == ARE_MAX
           && range->left.value > (asn1c_integer_t)9223372036854775807LL;
}

/*
 * Is there a bound that the C check cannot compare against (outside
 * -2^63..2^64-1), a range that is neither within int64 nor within
 * uint64 (a negative bound together with one above 2^63-1), or a
 * semi-constrained range with a lower bound above 2^63-1?
 */
static int
range_has_wide_bound(asn1cnst_range_t *range) {
    int any = 0;
    asn1c_integer_t lo = 0;
    asn1c_integer_t hi = 0;

    if(sizeof(asn1c_integer_t) <= 8)
        return 0;
    range_value_extent(range, &any, &lo, &hi);
    if(!any)
        return 0;
    return bound_is_wide(lo) || bound_is_wide(hi)
           || range_has_high_semi_bound(range)
           || (lo < 0 && hi > (asn1c_integer_t)9223372036854775807LL);
}

/*
 * Write "<varname> <op> <bound>". With (wb) the bound is recorded as a byte
 * array and the comparison goes through asn_INTEGER_cmp_bound().
 */
static void
abuf_compare(abuf *ab, struct wide_bounds *wb, const char *varname,
             const char *op, asn1c_integer_t v) {
    if(!wb) {
        abuf_printf(ab, "%s %s ", varname, op);
        abuf_oint(ab, v);
    } else {
        int n = wb->count++;
        int len;
        int k;
        asn1c_integer_t t = v;
        uint8_t full[sizeof(asn1c_integer_t)];
        void *grown = realloc(wb->bound, wb->count * sizeof(wb->bound[0]));

        assert(grown);
        wb->bound = grown;
        for(k = sizeof(full) - 1; k >= 0; k--) {
            full[k] = (uint8_t)(t & 0xff);
            t >>= 8;    /* Arithmetic: sign-extends */
        }
        /* Keep the shortest two's complement form */
        for(k = 0; k < (int)sizeof(full) - 1; k++) {
            if(full[k] == 0x00 && !(full[k + 1] & 0x80))
                continue;
            if(full[k] == 0xff && (full[k + 1] & 0x80))
                continue;
            break;
        }
        len = sizeof(full) - k;
        memcpy(wb->bound[n].buf, full + k, len);
        wb->bound[n].len = len;
        abuf_printf(ab,
                    "asn_INTEGER_cmp_bound(%s, asn_bound_%d_%d, "
                    "sizeof(asn_bound_%d_%d)) %s 0",
                    varname, wb->uidx, n, wb->uidx, n, op);
    }
}

/*
 * A comparison of a native variable (size_t, asn_int_t or asn_uint_t, not an
 * INTEGER_t) with a bound beyond 64 bits cannot be written: the literal does
 * not fit. No value of the variable is beyond the bound, so the answer is
 * known. The variable holds dom_min..dom_max.
 * Returns -1 for a range no value of the variable is in, 1 for one every
 * value is in because of such a bound, and 0 if a comparison is needed.
 */
static int
range_outside_domain(const asn1cnst_range_t *r, asn1c_integer_t natural_start,
                     asn1c_integer_t *dom_min, asn1c_integer_t *dom_max) {
    int lo_out, hi_out;

    if(sizeof(asn1c_integer_t) <= 8)
        return 0; /* No such number can be written */
    if(natural_start == -1) {
        *dom_min = -(asn1c_integer_t)9223372036854775807LL - 1;
        *dom_max = (asn1c_integer_t)9223372036854775807LL;
    } else {
        *dom_min = 0;
        *dom_max = (asn1c_integer_t)18446744073709551615ULL;
    }
    if((r->left.type == ARE_VALUE && r->left.value > *dom_max)
       || (r->right.type == ARE_VALUE && r->right.value < *dom_min))
        return -1;
    lo_out = r->left.type == ARE_VALUE && r->left.value < *dom_min;
    hi_out = r->right.type == ARE_VALUE && r->right.value > *dom_max;
    if((lo_out || hi_out)
       && (r->left.type == ARE_MIN || lo_out
           || (natural_start != -1 && r->left.value <= natural_start))
       && (r->right.type == ARE_MAX || hi_out))
        return 1;
    return 0;
}

static abuf *
emit_range_comparison_code(asn1cnst_range_t *range, const char *varname,
                           asn1c_integer_t natural_start,
                           asn1c_integer_t natural_stop,
                           struct wide_bounds *wb) {
    abuf *ab = abuf_new();
    int never = 0;

    if(range->el_count == 0) {
        int ignore_left =
            (range->left.type == ARE_MIN)
            || (natural_start != -1 && range->left.value <= natural_start);
        int ignore_right =
            (range->right.type == ARE_MAX)
            || (natural_stop != -1 && range->right.value >= natural_stop);

        if(!wb) {
            asn1c_integer_t dom_min, dom_max;
            int out = range_outside_domain(range, natural_start,
                                           &dom_min, &dom_max);
            if(out) {
                abuf_printf(ab, "((void)%s, %d)", varname, out > 0);
                return ab;
            }
            if(sizeof(asn1c_integer_t) > 8) {
                if(range->left.type == ARE_VALUE
                   && range->left.value < dom_min)
                    ignore_left = 1;
                if(range->right.type == ARE_VALUE
                   && range->right.value > dom_max)
                    ignore_right = 1;
            }
        }

        if(ignore_left && ignore_right) {
            /* Empty constraint comparison */
        } else if(ignore_left) {
            abuf_compare(ab, wb, varname, "<=", range->right.value);
        } else if(ignore_right) {
            abuf_compare(ab, wb, varname, ">=", range->left.value);
        } else if(range->left.value == range->right.value) {
            abuf_compare(ab, wb, varname, "==", range->right.value);
        } else {
            abuf_compare(ab, wb, varname, ">=", range->left.value);
            abuf_printf(ab, " && ");
            abuf_compare(ab, wb, varname, "<=", range->right.value);
        }
    } else {
        for(int i = 0; i < range->el_count; i++) {
            asn1cnst_range_t *r = range->elements[i];
            asn1c_integer_t dom_min, dom_max;
            int out = wb || r->el_count ? 0
                : range_outside_domain(r, natural_start, &dom_min, &dom_max);

            if(out < 0) {
                never++; /* This part of the union holds no value */
                continue;
            }
            if(out > 0) {
                abuf_free(ab);
                ab = abuf_new();
                abuf_printf(ab, "((void)%s, 1)", varname);
                return ab;
            }

            abuf *rec = emit_range_comparison_code(r, varname, natural_start,
                                                   natural_stop, wb);
            if(rec->length) {
                if(ab->length) {
                    abuf_str(ab, " || ");
                }
                abuf_str(ab, "(");
                abuf_buf(ab, rec);
                abuf_str(ab, ")");
            } else {
                /* Ignore this part */
            }
            abuf_free(rec);
        }
    }

    if(never && never == range->el_count)
        abuf_printf(ab, "((void)%s, 0)", varname);

    return ab;
}

static int
emit_size_determination_code(arg_t *arg, asn1p_expr_type_e etype) {

	switch(etype) {
	case ASN_BASIC_BIT_STRING:
		OUT("if(st->size > 0) {\n");
		OUT("\t/* Size in bits */\n");
		OUT("\tsize = 8 * st->size - (st->bits_unused & 0x07);\n");
		OUT("} else {\n");
		OUT("\tsize = 0;\n");
		OUT("}\n");
		if(sv_named_bits(arg)) sv_emit_trim(arg);
		break;
	case ASN_STRING_UniversalString:
		OUT("size = st->size >> 2;\t/* 4 byte per character */\n");
		break;
	case ASN_STRING_BMPString:
		OUT("size = st->size >> 1;\t/* 2 byte per character */\n");
		break;
	case ASN_STRING_UTF8String:
		OUT("size = UTF8String_length(st);\n");
		OUT("if((ssize_t)size < 0) {\n");
		OUT("\tASN__CTFAIL(app_key, td, sptr,\n");
		OUT("\t\t\"%%s: UTF-8: broken encoding (%%s:%%d)\",\n");
		OUT("\t\ttd->name, __FILE__, __LINE__);\n");
		OUT("\treturn -1;\n");
		OUT("}\n");
		break;
	case ASN_CONSTR_SET_OF:
	case ASN_CONSTR_SEQUENCE_OF:
		OUT("/* Determine the number of elements */\n");
		OUT("size = _A_C%s_FROM_VOID(sptr)->count;\n",
			etype==ASN_CONSTR_SET_OF?"SET":"SEQUENCE");
		break;
	case ASN_BASIC_OCTET_STRING:
		OUT("size = st->size;\n");
		break;
	default:
		if(etype & ASN_STRING_MASK) {
			OUT("size = st->size;\n");
			break;
		} else {
			const char *type_name = ASN_EXPR_TYPE2STR(etype);
			if(!type_name) type_name = arg->expr->Identifier;
			WARNING("SizeConstraint is not defined for %s",
				type_name);
			OUT_NOINDENT("#warning SizeConstraint "
				"is not defined for %s!\n", type_name);
			OUT("size = st->size;\n");
		}
		return -1;
	}

	return 0;
}

static int
emit_value_determination_code(arg_t *arg, asn1p_expr_type_e etype, asn1cnst_range_t *r_value) {

	switch(etype) {
	case ASN_BASIC_INTEGER:
	case ASN_BASIC_ENUMERATED:
		if(asn1c_type_fits_long(arg, arg->expr) == FL_FITS_UNSIGN) {
			OUT("value = *(const asn_uint_t *)sptr;\n");
		} else if(asn1c_type_fits_long(arg, arg->expr) != FL_NOTFIT) {
			OUT("value = *(const asn_int_t *)sptr;\n");
		} else {
			/*
			 * In some cases we can explore our knowledge of
			 * underlying INTEGER_t->buf format.
			 */
			if(r_value->el_count == 0
			&& (
				/* Speed-up common case: (0..MAX) */
				(r_value->left.type == ARE_VALUE
				&& r_value->left.value == 0
				&& r_value->right.type == ARE_MAX)
			    ||
				/* Speed-up common case: (MIN..-1) */
				(r_value->left.type == ARE_MIN
				&& r_value->right.type == ARE_VALUE
				&& r_value->right.value == -1)
			)) {
				OUT("/* Check if the sign bit is present */\n");
				OUT("value = st->buf ? ((st->buf[0] & 0x80) ? -1 : 1) : 0;\n");
				break;
			}

			/*
			 * A plain (lb..MAX) or (MIN..ub) has no upper (lower)
			 * limit, so a value beyond 64 bits is not a violation.
			 */
			int open_above = (r_value->el_count == 0
				&& r_value->left.type == ARE_VALUE
				&& r_value->right.type == ARE_MAX);
			int open_below = (r_value->el_count == 0
				&& r_value->left.type == ARE_MIN
				&& r_value->right.type == ARE_VALUE);

			if(native_long_sign(arg, r_value) >= 0) {
				/* Special case for treating unsigned longs */
				OUT("/* Reject negative values before the unsigned read */\n");
				OUT("if(st->size && (st->buf[0] & 0x80)) {\n");
				INDENT(+1);
				OUT("ASN__CTFAIL(app_key, td, sptr,\n");
				OUT("\t\"%%s: constraint failed (%%s:%%d)\",\n");
				OUT("\ttd->name, __FILE__, __LINE__);\n");
				OUT("return -1;\n");
				INDENT(-1);
				OUT("}\n");
				OUT("if(asn_INTEGER2uint64(st, &value)) {\n");
				INDENT(+1);
				if(open_above) {
					OUT("/* Above 2^64-1, still inside the range */\n");
					OUT("value = ASN_UINT_MAX;\n");
				} else {
					OUT("ASN__CTFAIL(app_key, td, sptr,\n");
					OUT("\t\"%%s: value too large (%%s:%%d)\",\n");
					OUT("\ttd->name, __FILE__, __LINE__);\n");
					OUT("return -1;\n");
				}
				INDENT(-1);
				OUT("}\n");
			} else {
				OUT("if(asn_INTEGER2int64(st, &value)) {\n");
				INDENT(+1);
				if(open_above || open_below) {
					/*
					 * The value is beyond 64 bits. It is inside the
					 * range if it lies on the unbounded side.
					 */
					OUT("if(%sst->size && (st->buf[0] & 0x80)%s) {\n",
						open_above ? "" : "!(", open_above ? "" : ")");
					INDENT(+1);
					OUT("ASN__CTFAIL(app_key, td, sptr,\n");
					OUT("\t\"%%s: constraint failed (%%s:%%d)\",\n");
					OUT("\ttd->name, __FILE__, __LINE__);\n");
					OUT("return -1;\n");
					INDENT(-1);
					OUT("}\n");
					OUT("value = %s;\n",
						open_above ? "ASN_INT_MAX" : "ASN_INT_MIN");
				} else {
					OUT("ASN__CTFAIL(app_key, td, sptr,\n");
					OUT("\t\"%%s: value too large (%%s:%%d)\",\n");
					OUT("\ttd->name, __FILE__, __LINE__);\n");
					OUT("return -1;\n");
				}
				INDENT(-1);
				OUT("}\n");
			}
		}
		break;
	case ASN_BASIC_REAL:
		if((arg->flags & A1C_USE_WIDE_TYPES)
		   && real_storage_fits(arg) == RL_NOTFIT) {
			OUT("if(asn_REAL2double(st, &value)\n");
			OUT("   && !asn_REAL_nearest_double(st, &value)) {\n");
				INDENT(+1);
				OUT("ASN__CTFAIL(app_key, td, sptr,\n");
				OUT("\t\"%%s: value too large (%%s:%%d)\",\n");
				OUT("\ttd->name, __FILE__, __LINE__);\n");
				OUT("return -1;\n");
				INDENT(-1);
			OUT("}\n");
		} else {
			OUT("value = *(const %s *)sptr;\n", c_type_names(arg).type.c_name);
		}
		break;
	case ASN_BASIC_BOOLEAN:
		OUT("value = (*(const %s *)sptr) ? 1 : 0;\n", c_type_names(arg).type.c_name);
		break;
	default:
		WARNING("%s:%d: Value cannot be determined "
			"for constraint check for %s",
			arg->expr->module->source_file_name,
			arg->expr->_lineno,
			arg->expr->Identifier
		);
		OUT_NOINDENT(
			"#error %s:%d: Value of %s cannot be determined\n",
			arg->expr->module->source_file_name,
			arg->expr->_lineno,
			arg->expr->Identifier
		);
		break;
	}

	return 0;
}

/*
 * Which storage the checked REAL has. A member that references a type has the
 * C type and the descriptor of that type, also when the constraint of the
 * member narrows the encoding to what a float holds (X.696 12.2).
 */
static enum asn1c_fitsfloat_e
real_storage_fits(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;

	if(expr->parent_expr && expr->expr_type == A1TC_REFERENCE
	   && expr->meta_type == AMT_TYPEREF && expr->reference) {
		arg_t tmp = *arg;
		if(expr->reference->components[
		       expr->reference->comp_count - 1].name[0] == '&') {
			tmp.expr = WITH_MODULE_NAMESPACE(
				expr->module, expr_ns,
				asn1f_class_access_ex(arg->asn, expr->module, expr_ns,
					expr, expr->rhs_pspecs, expr->reference));
		} else {
			tmp.expr = WITH_MODULE_NAMESPACE(
				expr->module, expr_ns,
				asn1f_lookup_symbol_ex(arg->asn, expr_ns, expr,
					expr->reference));
		}
		if(tmp.expr)
			return asn1c_REAL_storage(&tmp, tmp.expr);
	}

	return asn1c_REAL_storage(arg, expr);
}

static asn1p_expr_type_e
_find_terminal_type(arg_t *arg) {
	asn1p_expr_t *expr;
	expr = asn1f_find_terminal_type_ex(arg->asn, arg->ns, arg->expr);
	if(expr) return expr->expr_type;
	return A1TC_INVALID;
}

static int
native_long_sign(arg_t *arg, asn1cnst_range_t *r) {
    /* A subtype can constrain a signed native base without changing its
     * storage. Match the load in emit_value_determination_code(). */
    if(r->left.type == ARE_VALUE && r->left.value >= 0
       && r->right.type == ARE_MAX) {
        enum asn1c_fitslong_e fit = asn1c_type_fits_long(arg, arg->expr);
        if(fit == FL_FITS_SIGNED || fit == FL_PRESUMED) return -1;
    }
    if((arg->flags & A1C_USE_WIDE_TYPES) && r->el_count == 0
       && r->left.type == ARE_VALUE && r->right.type == ARE_MAX
       && r->left.value > 0) {
        /* (lb..MAX) with lb > 0: values up to 2^64-1 and beyond are valid */
        return 1;
    }
    if(!(arg->flags & A1C_USE_WIDE_TYPES) && r->left.type == ARE_VALUE
       && r->left.value >= 0 && r->left.value <= 2147483647
        && r->right.type == ARE_MAX) {
        return 1;
    }
	if(r->left.type == ARE_VALUE
	&& r->left.value >= 0
	&& r->right.type == ARE_VALUE
	&& r->right.value > (asn1c_integer_t)9223372036854775807LL
	&& r->right.value <= (asn1c_integer_t)18446744073709551615ULL) {
		/* Does not fit `long`: compare as unsigned long (0..2^64-1) */
		return 1;
	} else if(r->left.type == ARE_VALUE
	&& r->left.value >= 0
	&& r->right.type == ARE_VALUE
	&& r->right.value > 2147483647
	&& r->right.value <= (asn1c_integer_t)(4294967295UL)) {
		/* asn_uint_t has 64 bits: the upper bound is no limit of the type */
		return 1;
	} else {
		return -1;
	}
}

/*
 * The PER-visible and OER-visible settings of a TIME subtype (X.691 10.3.13,
 * 10.3.19 to 10.3.21; X.696 8.2.1 d, 8.2.3 to 8.2.6): a list of boxes, each
 * the set of values that one SETTINGS text describes; one empty box stands
 * for "no restriction". Constraints that are not visible, extensible ones
 * and what follows EXCEPT add nothing.
 */
#define TV_MAX 128

struct tv_list {
	asn_time_settings_t *box;
	size_t count;
};

static void
tv_universe(struct tv_list *l) {
	l->box = calloc(1, sizeof(*l->box));
	if(!l->box) abort();
	l->count = 1;
}

static void
tv_free(struct tv_list *l) {
	free(l->box);
	l->box = NULL;
	l->count = 0;
}

static void
tv_intersect(struct tv_list *a, struct tv_list *b) {
	struct tv_list r;
	size_t i, j;

	memset(&r, 0, sizeof(r));
	r.box = calloc(a->count * b->count + 1, sizeof(*r.box));
	if(!r.box) abort();
	for(i = 0; i < a->count; i++)
		for(j = 0; j < b->count; j++)
			if(!asn_time_box_merge(&a->box[i], &b->box[j],
			                       &r.box[r.count]))
				r.count++;
	tv_free(a);
	tv_free(b);
	if(r.count > TV_MAX) {
		tv_free(&r);
		tv_universe(&r);
	}
	*a = r;
}

static void
tv_union(struct tv_list *a, struct tv_list *b) {
	struct tv_list r;

	memset(&r, 0, sizeof(r));
	r.box = calloc(a->count + b->count + 1, sizeof(*r.box));
	if(!r.box) abort();
	memcpy(r.box, a->box, a->count * sizeof(*r.box));
	memcpy(r.box + a->count, b->box, b->count * sizeof(*r.box));
	r.count = a->count + b->count;
	tv_free(a);
	tv_free(b);
	if(r.count > TV_MAX) {
		tv_free(&r);
		tv_universe(&r);
	}
	*a = r;
}

static void
tv_visible(const asn1p_constraint_t *ct, int strip_ext, struct tv_list *out) {
	struct tv_list part;
	unsigned int i, n;

	memset(out, 0, sizeof(*out));
	switch(ct->type) {
	case ACT_CT_SETTINGS: {
		asn_time_settings_t st;
		const char *why = 0;
		if(ct->value && ct->value->type == ATV_STRING
		   && !asn_time_settings_parse(
		          (const char *)ct->value->value.string.buf,
		          ct->value->value.string.size, &st, &why)) {
			out->box = malloc(sizeof(*out->box));
			if(!out->box) abort();
			out->box[0] = st;
			out->count = 1;
			return;
		}
		break;
	}
	case ACT_EL_TYPE:
		if(!ct->el_count) break;
		/* Fall through */
	case ACT_CA_SET:
	case ACT_CA_INT:
		tv_universe(out);
		for(i = 0; i < ct->el_count; i++) {
			/* The later constraint of a series removes the extension */
			int strip = ct->type == ACT_CA_INT ? 0
			            : i + 1 < ct->el_count ? 1 : strip_ext;
			if(ct->elements[i]->type == ACT_EL_EXT) continue;
			tv_visible(ct->elements[i], strip, &part);
			tv_intersect(out, &part);
		}
		return;
	case ACT_CA_UNI:
	case ACT_CA_CSV: {
		int ext = 0;
		for(i = 0; i < ct->el_count; i++)
			if(ct->elements[i]->type == ACT_EL_EXT) ext = 1;
		if(ext && !strip_ext) break;	/* extensible: not visible */
		n = ct->el_count;
		for(i = 0; i < n; i++) {
			if(ct->elements[i]->type == ACT_EL_EXT) break;
			tv_visible(ct->elements[i], 0, &part);
			if(i) tv_union(out, &part);
			else *out = part;
		}
		if(out->count) return;
		break;
	}
	case ACT_CA_EXC:
		/* The EXCEPT and what follows it are ignored (10.3.21, 8.2.6) */
		if(ct->el_count) {
			tv_visible(ct->elements[0], strip_ext, out);
			return;
		}
		break;
	default:
		break;
	}
	tv_universe(out);
}

void
asn1c_time_rows(const asn1p_constraint_t *ct, asn_time_rowsel_t *sel) {
	struct tv_list l;

	if(!ct) {
		memset(sel, 0, sizeof(*sel));
		return;
	}
	tv_visible(ct, 0, &l);
	asn_time_rows_select(l.box, l.count, sel);
	tv_free(&l);
}
