#include "asn1fix_internal.h"

static int
enum_cmp(const void *a, const void *b) {
	asn1c_integer_t x = *(const asn1c_integer_t *)a;
	asn1c_integer_t y = *(const asn1c_integer_t *)b;
	return (x > y) - (x < y);
}

static int
enum_val_in(const asn1c_integer_t *arr, int n, asn1c_integer_t v) {
	return bsearch(&v, arr, n, sizeof(*arr), enum_cmp) != NULL;
}

/*
 * EXTENSIBILITY IMPLIED is the insertion of "..." in every type of the module
 * for which one is permitted, at the last position where it may be written
 * (X.680 13.4): for an ENUMERATED without one, after its last item (20.1).
 */
static int
add_implied_marker(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_expr_t *v;

	if(!(asn1p_expr_module_flags(expr,
			expr->module ? expr->module : arg->mod)
		& MSF_EXTENSIBILITY_IMPLIED))
		return 0;
	if(!TQ_FIRST(&(expr->members)))
		return 0;
	TQ_FOR(v, &(expr->members), next)
		if(v->expr_type == A1TC_EXTENSIBLE)
			return 0;
	v = asn1p_expr_new(expr->_lineno, expr->module);
	if(!v) return -1;
	v->Identifier = strdup("...");
	v->expr_type = A1TC_EXTENSIBLE;
	v->meta_type = AMT_TYPE;
	if(!v->Identifier) {
		asn1p_expr_free(v);
		return -1;
	}
	asn1p_expr_add(expr, v);
	return 0;
}

/*
 * Check the validity of an enumeration.
 */
int
asn1f_fix_enum(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *ev;
	asn1c_integer_t max_value_ext = -1;
	int have_add = 0;	/* an addition has been seen (X.680 20.4) */
	int rvalue = 0;
	asn1p_expr_t *ext_marker = NULL;	/* "..." position */
	int ret;

	/* Keep track of value collisions */
	asn1c_integer_t *used_vals;
	int used_vals_sz = 50;
	int used_vals_next = 0;
	int root_vals = 0;	/* items of used_vals that belong to the root */

	/* X.680 20.3: the named numbers of the root, the next free integer */
	asn1c_integer_t *named_vals;
	int named_next = 0;
	asn1c_integer_t next_free = 0;

	if(expr->expr_type != ASN_BASIC_ENUMERATED)
		return 0;	/* Just ignore it */

	DEBUG("(%s)", expr->Identifier);

	if(add_implied_marker(arg, expr))
		return -1;

	used_vals = (asn1c_integer_t *) malloc(sizeof(asn1c_integer_t) * used_vals_sz);
	if (!used_vals) {
		FATAL("Out of memory");
		return -1;
	}

	/*
	 * 0. Collect the named numbers of the root: an item without a number
	 * gets the successive integers from 0 that none of them uses, wherever
	 * the named number stands in the root (X.680 20.3).
	 */
	named_vals = (asn1c_integer_t *) malloc(sizeof(asn1c_integer_t)
			* (size_t)used_vals_sz);
	if (!named_vals) {
		free(used_vals);
		FATAL("Out of memory");
		return -1;
	}
	{
		int cap = used_vals_sz;
		int in_root = 1;
		TQ_FOR(ev, &(expr->members), next) {
			if(ev->expr_type == A1TC_EXTENSIBLE)
				in_root = 0;
			/* A NamedNumber takes an INTEGER DefinedValue (X.680
			 * 20.2, 19.4), even when the item belongs to an addition. */
			if(ev->expr_type == A1TC_UNIVERVAL && ev->value
			&& ev->value->type == ATV_REFERENCED) {
				ev->expr_type = ASN_BASIC_INTEGER;
				ret = asn1f_value_resolve(arg, ev, 0);
				ev->expr_type = A1TC_UNIVERVAL;
				if(ret || ev->value->type != ATV_INTEGER) {
					if(!ret)
						FATAL("Enumeration %s at line %d: "
							"item %s requires an INTEGER value",
							expr->Identifier, ev->_lineno, ev->Identifier);
					free(named_vals);
					free(used_vals);
					return -1;
				}
			}
			if(!in_root) continue;
			if(ev->expr_type == A1TC_UNIVERVAL && ev->value
			&& ev->value->type == ATV_INTEGER) {
				if(named_next >= cap) {
					asn1c_integer_t *t = (asn1c_integer_t *)
						realloc(named_vals,
						sizeof(*t) * (size_t)(cap + 50));
					if(!t) {
						free(named_vals);
						free(used_vals);
						FATAL("Out of memory");
						return -1;
					}
					named_vals = t;
					cap += 50;
				}
				named_vals[named_next++] = ev->value->value.v_integer;
			}
		}
	}

	qsort(named_vals, named_next, sizeof(*named_vals), enum_cmp);
	genhash_t *names = genhash_new(cmpf_string, hashf_string, NULL, NULL);
	genhash_t *numbers = asn1f_integer_index();

	/*
	 * 1. Scan the enumeration values in search for inconsistencies.
	 */
	TQ_FOR(ev, &(expr->members), next) {
		asn1c_integer_t eval;

		if(ev->value)
			DEBUG("\tItem %s(%s)", ev->Identifier,
				asn1f_printable_value(ev->value));
		else
			DEBUG("\tItem %s", ev->Identifier);

		/*
		 * 1.1 Found an extension mark "...", check correctness.
		 */
		if(ev->expr_type == A1TC_EXTENSIBLE) {
			if(ext_marker) {
				FATAL("Enumeration %s at line %d: "
				"Second extension marker is not allowed",
				expr->Identifier,
				ev->_lineno);
				rvalue = -1;
			} else {
				/*
				 * Remember the marker's position.
				 */
				ext_marker = ev;
				root_vals = used_vals_next;
				qsort(used_vals, root_vals, sizeof(*used_vals), enum_cmp);
			}
			continue;
		} else if(ev->Identifier == NULL
			|| ev->expr_type != A1TC_UNIVERVAL) {
			FATAL(
				"Enumeration %s at line %d: "
				"Unsupported enumeration element %s",
				expr->Identifier,
				ev->_lineno,
				ev->Identifier?ev->Identifier:"<anonymous>");
			rvalue = -1;
			continue;
		}

		/*
		 * 1.2 Compute the value of the enumeration element.
		 */
		if(ev->value) {
			switch(ev->value->type) {
			case ATV_INTEGER:
				eval = ev->value->value.v_integer;
				break;
			default:
				FATAL("ENUMERATED type %s at line %d "
					"contain element %s(%s) at line %d",
					expr->Identifier, expr->_lineno,
					ev->Identifier,
					asn1f_printable_value(ev->value),
					ev->_lineno);
				rvalue = -1;
				continue;
			}
		} else {
			if(!ext_marker) {
				/* X.680 20.3 */
				while(enum_val_in(named_vals, named_next, next_free))
					next_free++;
				eval = next_free++;
			} else {
				/*
				 * X.680 20.6: the smallest value that the root
				 * does not use and that is above the preceding
				 * additions.
				 */
				if(max_value_ext == ASN_INTEGER_MAX) {
					FATAL("Enumeration %s at line %d: "
						"Item \"%s\" has no value above "
						"the preceding ones",
						expr->Identifier, ev->_lineno,
						ev->Identifier);
					rvalue = -1;
					continue;
				}
				eval = max_value_ext < 0 ? 0 : max_value_ext + 1;
				while(enum_val_in(used_vals, root_vals, eval))
					eval++;
			}
			ev->value = asn1p_value_fromint(eval);
			if(ev->value == NULL) {
				rvalue = -1;
				continue;
			}
		}

		/*
		 * 1.3 Check the applicability of this value.
		 */

		/*
		 * Enumeration is allowed to be unordered
		 * before the first marker, but after the marker
		 * the values must be ordered.
		 */
		if (ext_marker) {
			if (!have_add || eval > max_value_ext) {
				/* The first addition has no addition before it */
				max_value_ext = eval;
				have_add = 1;
			} else {
                char max_value_buf[128];
                asn1p_itoa_s(max_value_buf, sizeof(max_value_buf),
                             max_value_ext);
                FATAL(
					"Enumeration %s at line %d: "
					"Explicit value \"%s(%s)\" "
					"is not greater "
					"than previous values (max %s)",
					expr->Identifier,
					ev->_lineno,
					ev->Identifier,
					asn1p_itoa(eval),
					max_value_buf);
				rvalue = -1;
			}
		}


		/*
		 * 1.4 Check that all identifiers are unique
		 */
		int unique = 1;
		/* Keys live in the expressions, not the resizable array. */
		int start = asn1f_first_key(&numbers, &ev->value->value.v_integer)
		            ? used_vals_next : 0;
		for (int uv_idx = start; uv_idx < used_vals_next; uv_idx++) {
			if (used_vals[uv_idx] == eval) {
				FATAL(
					"Enumeration %s at line %d: "
					"Explicit value \"%s(%s)\" "
					"collides with previous values",
					expr->Identifier,
					ev->_lineno,
					ev->Identifier,
					asn1p_itoa(eval));
				rvalue = -1;
				unique = 0;
			}
		}

		if (unique) {
			/* Grow the array if needed */
			if (used_vals_next >= used_vals_sz) {
				asn1c_integer_t *temp;
				int new_sz = used_vals_sz + 50;
				temp = (asn1c_integer_t *) realloc(used_vals,
							sizeof(asn1c_integer_t) * new_sz);
				if(!temp) {
					rvalue = -1;
					break;
				}
				used_vals = temp;
				used_vals_sz = new_sz;
			}
			used_vals[used_vals_next++] = eval;
		}

		/*
		 * 1.5 Check that all identifiers before the current one
		 * differs from it.
		 */
		if(rvalue || !asn1f_first_key(&names, ev->Identifier)) {
			ret = asn1f_check_unique_expr_child(arg, ev, 0, "identifier");
			RET2RVAL(ret, rvalue);
		}
	}

	genhash_destroy(names);
	genhash_destroy(numbers);
	free(used_vals);
	free(named_vals);

	/*
	 * 2. Reorder the first half (before optional "...") of the
	 * identifiers alphabetically.
	 */
	// TODO

	return rvalue;
}

