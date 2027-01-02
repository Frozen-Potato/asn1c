#include "asn1fix_internal.h"
#include "asn1fix_pattern.h"
#include "asn1fix_constraint.h"
#include "asn1fix_crange.h"

#undef	FATAL
#define	FATAL(fmt, args...)	do {			\
		fprintf(stderr, "FATAL: ");		\
		fprintf(stderr, fmt, ##args);		\
		fprintf(stderr, "\n");			\
	} while(0)

static void
asn1constraint_range_free_outer(asn1cnst_range_t *cr) {
	if(cr) {
		int i;
		if(cr->elements) {
			for(i = 0; i < cr->el_count; i++)
				asn1constraint_range_free(cr->elements[i]);
			free(cr->elements);
		}
        memset(cr, 0, sizeof(*cr));
    }
}

void
asn1constraint_range_free(asn1cnst_range_t *cr) {
    asn1constraint_range_free_outer(cr);
    free(cr);
}

#define	_range_free(foo)	asn1constraint_range_free(foo)

static asn1cnst_range_t *_range_new() {
	asn1cnst_range_t *r;
	r = calloc(1, sizeof(*r));
	if(r) {
		r->left.type = ARE_MIN;
		r->right.type = ARE_MAX;
	}
	return r;
}

static void _range_remove_element(asn1cnst_range_t *range, int idx) {
	assert(idx >= 0 && idx < range->el_count);

	assert(!range->elements[idx]->elements);

	_range_free(range->elements[idx]);

	memmove(&range->elements[idx],
		&range->elements[idx + 1],
		(range->el_count - idx - 1)
			* sizeof(range->elements[0])
	);
	range->el_count--;
	range->elements[range->el_count] = 0;	/* JIC */

	if(range->el_count == 0) {
		range->el_size = 0;
		free(range->elements);
		range->elements = 0;
	}
}

static int _range_insert(asn1cnst_range_t *into, asn1cnst_range_t *cr) {

	assert(!cr->elements);

	if(into->el_count == into->el_size) {
		void *p;
		int n = into->el_size?(into->el_size << 1):4;
		p = realloc(into->elements, n * sizeof(into->elements[0]));
		if(p) {
			into->el_size = n;
			into->elements = p;
		} else {
			assert(p);
			return -1;
		}
	}

	into->elements[into->el_count++] = cr;
	return 0;
}

static asn1cnst_range_t *_range_clone(const asn1cnst_range_t *range) {
	asn1cnst_range_t *clone;
	int i;

	clone = _range_new();
	if(!clone) return NULL;

	*clone = *range;
	clone->elements = 0;
	clone->el_count = 0;
	clone->el_size = 0;

	for(i = 0; i < range->el_count; i++) {
		asn1cnst_range_t *r = _range_clone(range->elements[i]);
		if(!r || _range_insert(clone, r)) {
			_range_free(clone);
			_range_free(r);
			return NULL;
		}
	}

	return clone;
}

static int
_edge_compare(const asn1cnst_edge_t *el, const asn1cnst_edge_t *er) {

	switch(el->type) {
	case ARE_MIN:
		switch(er->type) {
		case ARE_MIN: return 0;
		case ARE_MAX: return -1;
		case ARE_VALUE: return -1;
		}
		break;
	case ARE_MAX:
		switch(er->type) {
		case ARE_MIN: return 1;
		case ARE_MAX: return 0;
		case ARE_VALUE: return 1;
		}
		break;
	case ARE_VALUE:
		switch(er->type) {
		case ARE_MIN: return 1;
		case ARE_MAX: return -1;
		case ARE_VALUE:
			if(el->value < er->value)
				return -1;
			if(el->value > er->value)
				return 1;
			return 0;
		}
		break;
	}

	return 0;
}

static int
_range_compare(const void *a, const void *b) {
	const asn1cnst_range_t *ra = *(const asn1cnst_range_t * const *)a;
	const asn1cnst_range_t *rb = *(const asn1cnst_range_t * const *)b;
	int ret;

	ret = _edge_compare(&ra->left, &rb->left);
	if(!ret) {
		ret = _edge_compare(&ra->right, &rb->right);
	}

	return ret;
}

static const char *
_edge_print(const asn1cnst_edge_t *edge, char *buf, size_t size) {
	*buf = '\0';
    assert(size > 4);
	switch(edge->type) {
	case ARE_MIN:	strcpy(buf, "MIN"); break;
	case ARE_MAX:	strcpy(buf, "MAX"); break;
	case ARE_VALUE:
		snprintf(buf, size, "%s", asn1p_itoa(edge->value));
        break;
    default:
        assert(!"edge->type");
	}
	return buf;
}

static const char *
_edge_string(const asn1cnst_edge_t *edge) {
	static char buf[128];
    return _edge_print(edge, buf, sizeof(buf));
}

static const char *
_range_string(const asn1cnst_range_t *range) {
    static char buf[128];
    char buf0[128];
    char buf1[128];
    snprintf(buf, sizeof(buf), "(%s..%s)",
             _edge_print(&range->left, buf0, sizeof(buf0)),
             _edge_print(&range->right, buf1, sizeof(buf1)));
    return buf;
}

static int
_edge_is_within(const asn1cnst_range_t *range, const asn1cnst_edge_t *edge) {
	int i;

	for(i = -1; i < range->el_count; i++) {
		const asn1cnst_range_t *r;
		if(i == -1) {
			if(range->el_count) continue;
			r = range;
		} else {
			r = range->elements[i];
		}
		if(_edge_compare(&r->left, edge) <= 0
		&& _edge_compare(&r->right, edge) >= 0)
			return 1;
	}

	return 0;
}

static int
_check_edges_within(const asn1cnst_range_t *range, const asn1cnst_range_t *r) {

	if(!_edge_is_within(range, &r->left)) {
		FATAL("Constraint value %s at line %d "
			"is not within "
			"a parent constraint range %s",
			_edge_string(&r->left),
			r->left.lineno,
			_range_string(range)
		);
		return -1;
	}

	if(!_edge_is_within(range, &r->right)) {
		FATAL("Constraint value %s at line %d "
			"is not within "
			"a parent constraint range %s",
			_edge_string(&r->right),
			r->left.lineno,
			_range_string(range)
		);
		return -1;
	}

	return 0;
}

/*
 * Combine narrowings to get the strongest (most specific).
 */
static enum asn1cnst_range_narrowing
_strongest_narrowing(const asn1cnst_range_t *ar, const asn1cnst_range_t *br) {
    enum asn1cnst_range_narrowing an = ar->narrowing;
    enum asn1cnst_range_narrowing bn = br->narrowing;

    if(!an) {
        return bn;
    } else if(!bn) {
        return an;
    } else {
        return an > bn ? an : bn;
    }
}

/*
 * Combine narrowings to get the softest one.
 */
static enum asn1cnst_range_narrowing
_softest_narrowing(const asn1cnst_range_t *ar, const asn1cnst_range_t *br) {
    enum asn1cnst_range_narrowing an = ar->narrowing;
    enum asn1cnst_range_narrowing bn = br->narrowing;

    if(an) {
        if(bn) {
            return an < bn ? an : bn;
        } else {
            assert(bn == NOT_NARROW);
            if(br->left.type == ARE_VALUE && br->right.type == ARE_VALUE) {
                return an;
            } else {
                return NOT_NARROW;
            }
        }
    } else if(bn) {
        if(ar->left.type == ARE_VALUE && ar->right.type == ARE_VALUE) {
            return bn;
        } else {
            return NOT_NARROW;
        }
    } else {
        return NOT_NARROW;
    }
}

static int _range_merge_in(asn1cnst_range_t *into, asn1cnst_range_t *cr) {
	asn1cnst_range_t *r;
	int prev_count = into->el_count;
	int i;

	into->not_OER_visible |= cr->not_OER_visible;
	into->not_PER_visible |= cr->not_PER_visible;
	into->extensible |= cr->extensible;
	if(into->extensible)
		into->not_OER_visible = 1;

	if(cr->empty_constraint) {
		if(cr->el_count == 0)
			_range_free(cr);
		return 0;
	}
	if(into->empty_constraint) {
		into->empty_constraint = 0;
	}

    into->narrowing = _softest_narrowing(into, cr);

	/*
	 * Add the element OR all its children "into".
	 */
	for(i = -1; i < cr->el_count; i++) {

		if(i == -1) {
			if(cr->el_count) continue;
			r = cr;
		} else {
			r = cr->elements[i];
		}

		if(_range_insert(into, r)) {
			into->el_count = prev_count;	/* Undo */
			return -1;
		}
	}

	if(cr->el_count) {
		cr->el_count = 0;
		_range_free(cr);
	} else {
		/* This range is linked into "into". */
	}

	return 0;
}

enum range_fill_result {
    RFR_OK,
    RFR_FAIL,
    RFR_INCOMPATIBLE
};
int
asn1f_takes_from_range(asn1p_expr_type_e type) {
	switch((int)type) {
	case ASN_STRING_IA5String:
	case ASN_STRING_NumericString:
	case ASN_STRING_PrintableString:
	case ASN_STRING_VisibleString:
	case ASN_STRING_ISO646String:	/* VisibleString */
	case ASN_STRING_BMPString:
	case ASN_STRING_UniversalString:
	case ASN_STRING_UTF8String:
		return 1;
	default:
		return 0;
	}
}

static asn1c_integer_t cs_utf8(const unsigned char *b, size_t left, size_t *len);
static enum range_fill_result _range_fill(asn1p_value_t *val, const asn1cnst_range_t *minmax, asn1cnst_edge_t *edge, asn1cnst_range_t *range, enum asn1p_constraint_type_e type, int wide, int lineno, enum cpr_flags cpr_flags) {
	unsigned char *p, *pend;

	edge->lineno = lineno;

	switch(val->type) {
	case ATV_INTEGER:
		if(type != ACT_EL_RANGE && type != ACT_CT_SIZE) {
			FATAL("Integer %s value invalid "
				"for %s constraint at line %d",
				asn1p_itoa(val->value.v_integer),
				asn1p_constraint_type2str(type), lineno);
			return RFR_FAIL;
		}
		edge->type = ARE_VALUE;
		edge->value = val->value.v_integer;
		return RFR_OK;
	case ATV_MIN:
		/* X.680 51.4.4: in FROM, the end of the parent's alphabet */
		if(type != ACT_EL_RANGE && type != ACT_CT_SIZE
		   && type != ACT_CT_FROM) {
			FATAL("MIN invalid for %s constraint at line %d",
				asn1p_constraint_type2str(type), lineno);
			return RFR_FAIL;
		}
		edge->type = ARE_MIN;
		if(minmax) *edge = minmax->left;
		edge->lineno = lineno;	/* Restore lineno */
		return RFR_OK;
	case ATV_MAX:
		/* X.680 51.4.4: in FROM, the end of the parent's alphabet */
		if(type != ACT_EL_RANGE && type != ACT_CT_SIZE
		   && type != ACT_CT_FROM) {
			FATAL("MAX invalid for %s constraint at line %d",
				asn1p_constraint_type2str(type), lineno);
			return RFR_FAIL;
		}
		edge->type = ARE_MAX;
		if(minmax) *edge = minmax->right;
		edge->lineno = lineno;	/* Restore lineno */
		return RFR_OK;
	case ATV_FALSE:
	case ATV_TRUE:
		if(type != ACT_EL_RANGE) {
			FATAL("%s is invalid for %s constraint at line %d",
				val->type==ATV_TRUE?"TRUE":"FALSE",
				asn1p_constraint_type2str(type),
				lineno);
			return RFR_FAIL;
		}
		edge->type = ARE_VALUE;
		edge->value = (val->type==ATV_TRUE);
		return RFR_OK;
	case ATV_TUPLE:
	case ATV_QUADRUPLE:
		edge->type = ARE_VALUE;
		edge->value = val->value.v_integer;
		return RFR_OK;
	case ATV_STRING:
		if(type != ACT_CT_FROM)
			return RFR_OK;
		break;
	case ATV_REFERENCED:
		FATAL("Unresolved constraint element \"%s\" at line %d",
			asn1f_printable_reference(val->value.reference),
			lineno);
		return RFR_FAIL;
	case ATV_REAL:
		/* X.680 51.4.2: the ends of a range of a type other than REAL */
		if(cpr_flags & CPR_quiet_real) return RFR_FAIL;
		FATAL("The REAL value %s is invalid in a %s constraint at line %d "
			"(it is a value of the REAL type only, X.680 21.6)",
			asn1f_printable_value(val),
			asn1p_constraint_type2str(type), lineno);
		return RFR_FAIL;
	case ATV_BITVECTOR:
        /* Value constraint... not supported yet. */
        /* OER: X.696 (08/2015) #8.2.2i */
        return RFR_INCOMPATIBLE;
	case ATV_UNPARSED:
		if(val->unresolved_charlist) return RFR_INCOMPATIBLE;
		if(!(cpr_flags & CPR_quiet_unparsed)) {
			FATAL("Value %s is invalid for %s constraint at line %d",
				asn1f_printable_value(val),
				asn1p_constraint_type2str(type), lineno);
		}
		return RFR_FAIL;
	case ATV_VALUESET:
		FATAL("Braced value set is invalid for %s constraint at line %d",
			asn1p_constraint_type2str(type), lineno);
		return RFR_FAIL;
	default:
		FATAL("Unrecognized constraint range element type %d at line %d",
			val->type, lineno);
		return RFR_FAIL;
	}

	assert(val->type == ATV_STRING);

	p = val->value.string.buf;
	pend = p + val->value.string.size;
	if(p == pend) return RFR_OK;

	edge->type = ARE_VALUE;
	if(!wide) {
		if(val->value.string.size == 1) {
			edge->value = *p;
		} else {
			/*
			 * Else this is a set:
			 * (FROM("abcdef"))
			 * However, (FROM("abc".."def")) is forbidden.
			 * See also 47.4.4.
			 */
			asn1c_integer_t vmin, vmax;
			vmin = vmax = *p;
			for(; p < pend; p++) {
				asn1cnst_range_t *nr = _range_new();
				int ret;
				assert(nr);

				if(*p < vmin) vmin = *p;
				if(*p > vmax) vmax = *p;

				ret = _range_insert(range, nr);
				assert(ret == 0);

				nr->left.type = ARE_VALUE;
				nr->left.value = *p;
				nr->left.lineno = lineno;
				nr->right = nr->left;
			}
			edge->value = (edge == &range->right) ? vmin : vmax;
		}
	} else {
		/*
		 * For BMPString, UniversalString and UTF8String, constraint
		 * strings in the AST are UTF-8 encoded; decode code points
		 * so PER alphabet bounds and tables use Unicode scalar values.
		 */
		size_t clen = 0;
		asn1c_integer_t cp = cs_utf8(p, (size_t)(pend - p), &clen);
		if(p + clen == pend) {
			edge->value = cp;
		} else {
			asn1c_integer_t vmin, vmax;
			vmin = vmax = cp;
			for(; p < pend; p += clen) {
				asn1cnst_range_t *nr = _range_new();
				int ret;
				assert(nr);

				cp = cs_utf8(p, (size_t)(pend - p), &clen);
				if(cp < vmin) vmin = cp;
				if(cp > vmax) vmax = cp;

				ret = _range_insert(range, nr);
				assert(ret == 0);

				nr->left.type = ARE_VALUE;
				nr->left.value = cp;
				nr->left.lineno = lineno;
				nr->right = nr->left;
			}
			edge->value = (edge == &range->right) ? vmin : vmax;
		}
	}

	return RFR_OK;
}

/*
 * Check if ranges contain common elements.
 */
static int
_range_overlap(const asn1cnst_range_t *ra, const asn1cnst_range_t *rb) {
	int lr, rl;
	const asn1cnst_edge_t *ra_l = &ra->left;
	const asn1cnst_edge_t *ra_r = &ra->right;
	const asn1cnst_edge_t *rb_l = &rb->left;
	const asn1cnst_edge_t *rb_r = &rb->right;

	assert(_edge_compare(ra_l, ra_r) <= 0);
	assert(_edge_compare(rb_l, rb_r) <= 0);

	lr = _edge_compare(ra_l, rb_r);
	rl = _edge_compare(ra_r, rb_l);

	/*
	 * L:       |---|
	 * R: |---|
	 */
	if(lr > 0) return 0;

	/*
	 * L: |---|
	 * R:       |---|
	 */
	if(rl < 0) return 0;

	return 1;
}


static int _range_partial_compare(const void *pa, const void *pb) {
    const asn1cnst_range_t *ra = *(const void * const *)pa;
    const asn1cnst_range_t *rb = *(const void * const *)pb;

	return _edge_compare(&ra->left, &rb->left);
}

static void _range_partial_sort_elements(asn1cnst_range_t *r) {
    qsort(r->elements, r->el_count, sizeof(r->elements[0]),
          _range_partial_compare);
}

/*
 * (MIN..20) x (10..15) = (MIN..9,10..15,16..20)
 */
static asn1cnst_range_t *
_range_split(asn1cnst_range_t *ra, const asn1cnst_range_t *rb) {
	asn1cnst_range_t *range, *nr;
	int ll, rr;

	assert(ra);
	assert(rb);
	assert(!ra->el_count);
	assert(!rb->el_count);

	if(!_range_overlap(ra, rb)) {
		errno = 0;
		return 0;
	}

	ll = _edge_compare(&ra->left, &rb->left);
	rr = _edge_compare(&ra->right, &rb->right);

	/*
	 * L:   |---|
	 * R: |-------|
	 */
	if(ll >= 0 && rr <= 0) {
		errno = 0;
		return 0;
	}

	range = _range_new();
	assert(range);

	nr = _range_new();
	assert(nr);

	/*
	 * L: |---...
	 * R:   |--..
	 */
	while(ll < 0) {
		nr->left = ra->left;
		nr->right = rb->left;
		if(nr->right.type == ARE_VALUE) {
			if(nr->right.value == ASN_INTEGER_MIN) {
				/* We've hit the limit here. */
				break;
			}
			nr->right.value--;
		}
		_range_insert(range, nr);
		nr = _range_new();
		assert(nr);
		break;
	}

	/*
	 * L: ...---|
	 * R: ..--|
	 */
	while(rr > 0) {
		nr->left = rb->right;
		nr->right = ra->right;
		if(nr->left.type == ARE_VALUE) {
			if(nr->left.value == ASN_INTEGER_MAX) {
				/* We've hit the limit here. */
				break;
			}
			nr->left.value++;
		}
		_range_insert(range, nr);
		nr = _range_new();
		assert(nr);
		break;
	}

	/*
	 * L:  |---|
	 * R: |-----|
	 */
	nr->left = ra->left;
	nr->right = ra->right;
	if(_edge_compare(&ra->left, &rb->left) < 0)
		nr->left = rb->left;
	if(_edge_compare(&ra->right, &rb->right) > 0)
		nr->right = rb->right;

	_range_insert(range, nr);

    _range_partial_sort_elements(range);

	return range;
}

/* Is each part above the one before it? */
static int
_range_parts_sorted(const asn1cnst_range_t *r) {
	int i;

	for(i = 0; i < r->el_count; i++) {
		if(_edge_compare(&r->elements[i]->left,
				 &r->elements[i]->right) > 0
		|| (i && _edge_compare(&r->elements[i - 1]->right,
				       &r->elements[i]->left) >= 0))
			return 0;
	}
	return 1;
}

/*
 * The intersection of the parts of `range` with `with`, both sorted and not
 * overlapping, in one pass: what splitting and removing gives, without
 * comparing each pair, which takes long for unions of thousands of values.
 */
static int
_range_intersect_sorted(asn1cnst_range_t *range, const asn1cnst_range_t *with) {
	asn1cnst_range_t out;
	int m = with->el_count ? with->el_count : 1;
	int i = 0, j = 0;

	memset(&out, 0, sizeof(out));
	while(i < range->el_count && j < m) {
		const asn1cnst_range_t *a = range->elements[i];
		const asn1cnst_range_t *b =
			with->el_count ? with->elements[j] : with;
		int rr = _edge_compare(&a->right, &b->right);

		if(_range_overlap(a, b)) {
			asn1cnst_range_t *r = _range_new();
			if(!r) break;
			*r = *a;
			r->elements = NULL;
			r->el_count = r->el_size = 0;
			if(_edge_compare(&a->left, &b->left) < 0)
				r->left = b->left;
			if(rr > 0) r->right = b->right;
			if(_range_insert(&out, r)) {
				_range_free(r);
				break;
			}
		}
		if(rr <= 0) i++;
		if(rr >= 0) j++;
	}
	if(i < range->el_count && j < m) {	/* out of memory */
		while(out.el_count) _range_remove_element(&out, 0);
		free(out.elements);
		return -1;
	}
	for(i = 0; i < range->el_count; i++)
		_range_free(range->elements[i]);
	free(range->elements);
	range->elements = out.elements;
	range->el_count = out.el_count;
	range->el_size = out.el_size;
	if(range->el_count == 0)
		range->empty_constraint = 1;
	return 0;
}

static int
_range_intersection(asn1cnst_range_t *range, const asn1cnst_range_t *with, int strict_edge_check, int is_oer) {
	int ret;
	int i, j;

	assert(!range->incompatible);

    if(is_oer) {
        assert(range->extensible == 0);
        assert(range->not_OER_visible == 0);
        assert(with->extensible == 0);
        assert(with->not_OER_visible == 0);
        if(range->extensible) {
            assert(range->not_OER_visible);
        }
        if(range->extensible || range->not_OER_visible) {
            /* X.696 #8.2.4 Completely ignore the extensible constraints */
            /* (XXX)(YYY,...) Retain the first one (XXX). */
            asn1cnst_range_t *tmp = _range_new();
            *tmp = *range;
            *range = *with;
            _range_free(tmp);
            return 0;
        }

        if(with->extensible) {
            assert(with->not_OER_visible);
        }
        if(with->extensible || with->not_OER_visible) {
            /* X.696 #8.2.4 Completely ignore the extensible constraints */
            return 0;
        }
    } else {
        /* Propagate errors */
        range->extensible |= with->extensible;
        if(with->extensible)
            range->not_OER_visible = 1;
        range->not_PER_visible |= with->not_PER_visible;
        range->empty_root |= with->empty_root;
    }
	range->empty_constraint |= with->empty_constraint;

    range->narrowing = _strongest_narrowing(range, with);

	if(range->empty_constraint) {
		/* No use in intersecting empty constraints */
		return 0;
	}

	/*
	 * This is an AND operation.
	 */

	/* If this is the only element, insert it into itself as a child */
	if(range->el_count == 0) {
		asn1cnst_range_t *r = _range_new();
		r->left = range->left;
		r->right = range->right;
		_range_insert(range, r);
		assert(range->el_count == 1);
	}

	/*
	 * Make sure we're dealing with sane data.
	 * G.4.2.3
	 */
	if(strict_edge_check) {
		for(j = -1; j < with->el_count; j++) {

			if(j == -1) {
				if(with->el_count) continue;
				if(_check_edges_within(range, with))
					return -1;
			} else {
				if(_check_edges_within(range,
						with->elements[j]))
					return -1;
			}
		}
	}

	if(_range_parts_sorted(range) && _range_parts_sorted(with)
	   && (with->el_count
	       || _edge_compare(&with->left, &with->right) <= 0))
		return _range_intersect_sorted(range, with);

	/*
	 * Split range in pieces.
	 */

	for(i = 0; i < range->el_count; i++) {
	  for(j = -1; j < with->el_count; j++) {
		const asn1cnst_range_t *wel;
		asn1cnst_range_t *r;

		if(j == -1) {
			if(with->el_count) continue;
			wel = with;
		} else {
			wel = with->elements[j];
			assert(!wel->el_count);	/* non-compound item! */
		}

		r = _range_split(range->elements[i], wel);
		if(r) {
			int ec;
			/* Substitute the current element with a split */
			_range_remove_element(range, i);
			assert(r->el_count);
			for(ec = 0; ec < r->el_count; ec++) {
				ret = _range_insert(range, r->elements[ec]);
				assert(ret == 0);
			}
			r->el_count = 0;
			_range_free(r);
			i--;
			break;	/* Try again from this point */
		}
	  }
	}

	assert(range->el_count);

	/*
	 * Remove pieces which aren't AND-compatible "with" range.
	 */

	for(i = 0; i < range->el_count; i++) {
		for(j = -1; j < with->el_count; j++) {
			const asn1cnst_range_t *wel;
	
			if(j == -1) {
				if(with->el_count) continue;
				wel = with;
			} else {
				wel = with->elements[j];
			}

			if(_range_overlap(range->elements[i], wel))
				break;
		}
		if(j == with->el_count) {
			_range_remove_element(range, i);
			i--;
		}
	}

	if(range->el_count == 0)
		range->empty_constraint = 1;

	return 0;
}

static int
_range_subtract(asn1cnst_range_t *lhs, const asn1cnst_range_t *rhs) {
	int i, j;

	if(!lhs || !rhs || lhs->empty_constraint || lhs->incompatible
	|| rhs->empty_constraint || rhs->incompatible)
		return 0;

	if(lhs->el_count == 0) {
		asn1cnst_range_t *r = _range_new();
		if(!r) return -1;
		r->left = lhs->left;
		r->right = lhs->right;
		if(_range_insert(lhs, r)) {
			_range_free(r);
			return -1;
		}
	}

	for(j = -1; j < rhs->el_count; j++) {
		const asn1cnst_range_t *wel;
		if(j == -1) {
			if(rhs->el_count) continue;
			wel = rhs;
		} else {
			wel = rhs->elements[j];
		}

		for(i = 0; i < lhs->el_count; i++) {
			asn1cnst_range_t *cur = lhs->elements[i];
			asn1cnst_range_t *lrem = NULL, *rrem = NULL;

			if(!_range_overlap(cur, wel))
				continue;

			if(_edge_compare(&cur->left, &wel->left) < 0) {
				/*
				 * Below the lowest (above the highest) value
				 * of asn1c_integer_t nothing remains that the
				 * compiler can hold.
				 */
				if(wel->left.type == ARE_VALUE
				   && wel->left.value != ASN_INTEGER_MIN) {
					lrem = _range_new();
					if(!lrem) return -1;
					lrem->left = cur->left;
					lrem->right = wel->left;
					lrem->right.value--;
				}
			}
			if(_edge_compare(&wel->right, &cur->right) < 0) {
				if(wel->right.type == ARE_VALUE
				   && wel->right.value != ASN_INTEGER_MAX) {
					rrem = _range_new();
					if(!rrem) { _range_free(lrem); return -1; }
					rrem->left = wel->right;
					rrem->left.value++;
					rrem->right = cur->right;
				}
			}

			_range_remove_element(lhs, i);
			if(lrem) {
				if(_range_insert(lhs, lrem)) {
					_range_free(lrem);
					_range_free(rrem);
					return -1;
				}
			}
			if(rrem) {
				if(_range_insert(lhs, rrem)) {
					_range_free(rrem);
					return -1;
				}
			}
			i--;
		}
	}

	if(lhs->el_count == 0) {
		lhs->empty_constraint = 1;
		lhs->left.type = ARE_MIN;
		lhs->right.type = ARE_MAX;
	}

	return 0;
}

static int
_range_union(asn1cnst_range_t *range) {
	int i;

	qsort(range->elements, range->el_count, sizeof(range->elements[0]),
		_range_compare);

	/*
	 * The range is sorted by the start values.
	 */
	for(i = 1; i < range->el_count; i++) {
		asn1cnst_range_t *ra = range->elements[i - 1];
		asn1cnst_range_t *rb = range->elements[i];

		if(_range_overlap(ra, rb)) {
			if(_edge_compare(&ra->left, &rb->left) < 0)
				rb->left = ra->left;

			if(_edge_compare(&ra->right, &rb->right) > 0)
				rb->right = ra->right;
		} else {
			/*
			 * Still, range may be joined: (1..4)(5..10).
			 * This logic is valid only for whole numbers
			 * (i.e., not REAL type, but REAL constraints
			 * are not PER-visible (X.691, #9.3.12).
			 */
			if(ra->right.type == ARE_VALUE
			&& rb->left.type == ARE_VALUE
			/* the difference of the edges may not fit the type */
			&& ra->right.value != ASN_INTEGER_MAX
			&& rb->left.value == ra->right.value + 1) {
				/* (1..10) */
				rb->left = ra->left;
			} else {
				continue;
			}
		}

		/*
		 * Squeeze the array by removing the ra.
		 */
		_range_remove_element(range, i - 1);

		i--;	/* Retry from the current point */
	}

	return 0;
}

static int
_range_canonicalize(asn1cnst_range_t *range) {

	if(range->empty_constraint) {
		free(range->elements);
		range->elements = 0;
		range->el_count = 0;
		range->el_size = 0;
		return 0;
	}

	if(range->el_count == 0) {
		/*
		 * Switch left and right edges, make them sorted.
		 * It might be a mild warning though.
		 */
		if(_edge_compare(&range->left, &range->right) > 0) {
			asn1cnst_edge_t tmp = range->left;
			range->left = range->right;
			range->right = tmp;
		}

		free(range->elements);
		range->elements = 0;
		range->el_size = 0;
		return 0;
	}

	/*
	 * Remove duplicates and overlaps by merging them in.
	 */
	_range_union(range);

	/* Refine the left edge of a parent */
	range->left = range->elements[0]->left;

	/* Refine the right edge of a parent */
	range->right = range->elements[range->el_count - 1]->right;

	/* Remove the child, if it's a single one */
	if(range->el_count == 1) {
		_range_remove_element(range, 0);
	}

	return 0;
}

/*
 * The effective value constraints of the mantissa, base and exponent of a
 * REAL type, which give the OER format (X.696 12.1, 12.2, 12.3). The same
 * walk gives the integer range of one component constraint.
 */
typedef struct {
    enum {
        REAL_EV_INVISIBLE, /* not OER-visible (X.696 8.2.2) */
        REAL_EV_SPECIAL,   /* only zero and special values: 8.2.1 b) */
        REAL_EV_BOUNDS
    } kind;
    struct {
        int has_lo, has_hi;
        asn1c_integer_t lo, hi;
    } c[3]; /* mantissa, base, exponent; one component: c[0] */
} real_ev_t;

static void
_real_ev_combine(real_ev_t *acc, const real_ev_t *v, int is_union) {
    int i;
    for(i = 0; i < 3; i++) {
        /* a union keeps a bound both have, an intersection either */
        if(acc->c[i].has_lo && v->c[i].has_lo) {
            if(is_union ? v->c[i].lo < acc->c[i].lo
                        : v->c[i].lo > acc->c[i].lo)
                acc->c[i].lo = v->c[i].lo;
        } else if(is_union) {
            acc->c[i].has_lo = 0;
        } else if(v->c[i].has_lo) {
            acc->c[i].has_lo = 1;
            acc->c[i].lo = v->c[i].lo;
        }
        if(acc->c[i].has_hi && v->c[i].has_hi) {
            if(is_union ? v->c[i].hi > acc->c[i].hi
                        : v->c[i].hi < acc->c[i].hi)
                acc->c[i].hi = v->c[i].hi;
        } else if(is_union) {
            acc->c[i].has_hi = 0;
        } else if(v->c[i].has_hi) {
            acc->c[i].has_hi = 1;
            acc->c[i].hi = v->c[i].hi;
        }
    }
}

/*
 * `real`: ct constrains a REAL type, else an integer component of one.
 * `root`: ct is not the last of a serial application, so it is not extensible
 * and only its root counts (X.696 8.2.3).
 */
static void
_real_ev(const asn1p_constraint_t *ct, int real, int root, int depth,
         real_ev_t *out) {
    unsigned int i;

    memset(out, 0, sizeof(*out));
    out->kind = REAL_EV_INVISIBLE;
    if(!ct || depth > 64) return;

    switch(ct->type) {
    case ACT_CT_WCOMPS:
        if(!real) return;
        out->kind = REAL_EV_BOUNDS;
        for(i = 0; i < ct->el_count; i++) {
            const asn1p_constraint_t *el = ct->elements[i];
            const char *name;
            real_ev_t one;
            int n;

            if(el->type != ACT_EL_VALUE || !el->value
               || el->value->type != ATV_REFERENCED || el->el_count != 1)
                continue; /* `...` of a partial specification, or nothing */
            name = asn1p_ref_string(el->value->value.reference);
            n = !strcmp(name, "mantissa") ? 0
                : !strcmp(name, "base") ? 1
                : !strcmp(name, "exponent") ? 2 : -1;
            if(n < 0) continue;
            _real_ev(el->elements[0], 0, 0, depth + 1, &one);
            if(one.kind == REAL_EV_BOUNDS) out->c[n] = one.c[0];
        }
        return;
    case ACT_EL_VALUE:
        if(!ct->value) return;
        if(real) {
            double d = ct->value->value.v_double;
            if((ct->value->type == ATV_INTEGER && !ct->value->value.v_integer)
               || (ct->value->type == ATV_REAL
                   && (d == 0.0 || d - d != 0.0)))
                out->kind = REAL_EV_SPECIAL;
        } else if(ct->value->type == ATV_INTEGER) {
            out->kind = REAL_EV_BOUNDS;
            out->c[0].has_lo = out->c[0].has_hi = 1;
            out->c[0].lo = out->c[0].hi = ct->value->value.v_integer;
        }
        return;
    case ACT_EL_RANGE:
    case ACT_EL_LLRANGE:
    case ACT_EL_RLRANGE:
    case ACT_EL_ULRANGE: {
        const asn1p_value_t *lo = ct->range_start, *hi = ct->range_stop;
        if(real || !lo || !hi) return;
        if((lo->type != ATV_INTEGER && lo->type != ATV_MIN)
           || (hi->type != ATV_INTEGER && hi->type != ATV_MAX))
            return;
        out->kind = REAL_EV_BOUNDS;
        if(lo->type == ATV_INTEGER) {
            out->c[0].has_lo = 1;
            out->c[0].lo = lo->value.v_integer
                           + (ct->type == ACT_EL_LLRANGE
                              || ct->type == ACT_EL_ULRANGE);
        }
        if(hi->type == ATV_INTEGER) {
            out->c[0].has_hi = 1;
            out->c[0].hi = hi->value.v_integer
                           - (ct->type == ACT_EL_RLRANGE
                              || ct->type == ACT_EL_ULRANGE);
        }
        return;
    }
    case ACT_EL_TYPE: { /* a contained subtype (X.696 8.2.1 g) */
        const asn1p_value_t *v = ct->containedSubtype;
        if(v && v->type == ATV_VALUESET) {
            _real_ev(v->value.constraint, real, 1, depth + 1, out);
        } else if(v && v->type == ATV_TYPE) {
            const asn1p_expr_t *t = v->value.v_type;
            _real_ev(t->combined_constraints ? t->combined_constraints
                                             : t->constraints,
                     real, 1, depth + 1, out);
        }
        return;
    }
    case ACT_CA_SET: /* serial application */
    case ACT_CA_INT: /* INTERSECTION (X.696 8.2.4, 12.1 c) */
        for(i = 0; i < ct->el_count; i++) {
            real_ev_t one;
            _real_ev(ct->elements[i], real,
                     root || (ct->type == ACT_CA_SET && i + 1 < ct->el_count),
                     depth + 1, &one);
            if(one.kind == REAL_EV_INVISIBLE) continue;
            if(out->kind == REAL_EV_BOUNDS) {
                if(one.kind == REAL_EV_BOUNDS) _real_ev_combine(out, &one, 0);
            } else {
                *out = one;
            }
        }
        return;
    case ACT_CA_UNI: /* (X.696 8.2.5, 12.1 d) */
    case ACT_CA_CSV:
        for(i = 0; i < ct->el_count; i++) {
            real_ev_t one;
            if(ct->elements[i]->type == ACT_EL_EXT) {
                if(root) return;
                out->kind = REAL_EV_INVISIBLE;
                return;
            }
            _real_ev(ct->elements[i], real, root, depth + 1, &one);
            if(one.kind == REAL_EV_INVISIBLE) {
                out->kind = REAL_EV_INVISIBLE;
                return;
            }
            if(one.kind == REAL_EV_SPECIAL) {
                if(out->kind == REAL_EV_INVISIBLE) *out = one;
            } else if(out->kind == REAL_EV_BOUNDS) {
                _real_ev_combine(out, &one, 1);
            } else {
                *out = one;
            }
        }
        return;
    case ACT_CA_EXC: /* EXCEPT is ignored (X.696 8.2.6, 12.1 e) */
        if(ct->el_count)
            _real_ev(ct->elements[0], real, root, depth + 1, out);
        return;
    case ACT_CA_AEX: /* ALL EXCEPT: everything */
        out->kind = REAL_EV_BOUNDS;
        return;
    default:
        return;
    }
}

static enum asn1cnst_range_narrowing
_real_oer_narrowing(const asn1p_constraint_t *ct) {
    real_ev_t ev;
    _real_ev(ct, 1, 0, 0, &ev);
#define REAL_WITHIN(n, min, max)                          \
    (ev.c[n].has_lo && ev.c[n].has_hi && ev.c[n].lo >= (min) \
     && ev.c[n].hi <= (max))
    /* the base is 2 or 10 (X.680 21.5): below 10 leaves 2 only */
    if(ev.kind != REAL_EV_BOUNDS || !ev.c[1].has_hi || ev.c[1].hi >= 10)
        return NOT_NARROW;
    if(REAL_WITHIN(0, -16777215, 16777215) && REAL_WITHIN(2, -149, 104))
        return NARROW_FLOAT32;
    if(REAL_WITHIN(0, -9007199254740991ll, 9007199254740991ll)
       && REAL_WITHIN(2, -1074, 971))
        return NARROW_DOUBLE64;
    return NOT_NARROW;
#undef REAL_WITHIN
}

asn1cnst_range_t *
asn1constraint_compute_OER_range(const char *dbg_name, asn1p_expr_type_e expr_type, const asn1p_constraint_t *ct, enum asn1p_constraint_type_e requested_ct_type, const asn1cnst_range_t *minmax, int *exmet, enum cpr_flags cpr_flags) {
    asn1cnst_range_t *range = asn1constraint_compute_constraint_range(
        dbg_name, expr_type, ct, requested_ct_type, minmax, exmet,
        cpr_flags | CPR_strict_OER_visibility);
    if(range && ct && expr_type == ASN_BASIC_REAL) {
        range->narrowing = _real_oer_narrowing(ct);
        if(range->narrowing != NOT_NARROW)
            range->incompatible = range->not_OER_visible = 0;
    }
    return range;
}

asn1cnst_range_t *
asn1constraint_compute_PER_range(const char *dbg_name, asn1p_expr_type_e expr_type, const asn1p_constraint_t *ct, enum asn1p_constraint_type_e requested_ct_type, const asn1cnst_range_t *minmax, int *exmet, enum cpr_flags cpr_flags) {
    if(0) return asn1constraint_compute_constraint_range(dbg_name, expr_type, ct, requested_ct_type, minmax, exmet, cpr_flags | CPR_strict_PER_visibility);
    /* Due to pecularities of PER constraint handling, we don't enable strict PER visibility upfront here. */
    return asn1constraint_compute_constraint_range(dbg_name, expr_type, ct, requested_ct_type, minmax, exmet, cpr_flags | CPR_per_range);
}

static asn1cnst_range_t *
asn1f_real_range_from_WCOMPS(const char *dbg_name,
                             const asn1p_constraint_t *ct) {
    asn1cnst_range_t two = {
        {ARE_VALUE, 0, 2}, {ARE_VALUE, 0, 2}, 0, NULL, 0, 0, 0, 0, 0, 0, 0};
    asn1cnst_range_t ten = {
        {ARE_VALUE, 0, 10}, {ARE_VALUE, 0, 10}, 0, NULL, 0, 0, 0, 0, 0, 0, 0};
    asn1cnst_range_t *two_ten[] = {&two, &ten};
    /* Interpretation of X.680 #21.5 */
    asn1cnst_range_t mantissa_default_range = {
        {ARE_MIN, 0, 0}, {ARE_MAX, 0, 0}, 0, NULL, 0, 0, 0, 0, 0, 0, 0};
    asn1cnst_range_t exponent_default_range = {
        {ARE_MIN, 0, 0}, {ARE_MAX, 0, 0}, 0, NULL, 0, 0, 0, 0, 0, 0, 0};
    asn1cnst_range_t base_default_range = {
        {ARE_VALUE, 0, 2}, {ARE_MAX, 0, 10}, 0, two_ten, 2, 0, 0, 0, 0, 0, 0};

    asn1cnst_range_t *mantissa = _range_clone(&mantissa_default_range);
    asn1cnst_range_t *exponent = _range_clone(&exponent_default_range);
    asn1cnst_range_t *base = _range_clone(&base_default_range);
    asn1cnst_range_t *range;

#define FREE_MEB()             \
    do {                       \
        _range_free(mantissa); \
        _range_free(exponent); \
        _range_free(base);     \
    } while(0)

    (void)dbg_name;

    assert(ct->type == ACT_CT_WCOMPS);

    range = _range_new();
    range->incompatible = 1;

    for(unsigned i = 0; i < ct->el_count; i++) {
        struct asn1p_constraint_s *el = ct->elements[i];
        asn1p_value_t *value = 0;
        asn1cnst_range_t **dst_range = 0;

        switch(el->type) {
        case ACT_EL_EXT:
            /* Some components might not be defined. */
            assert(range->incompatible);
            FREE_MEB();
            return range;
        default:
            assert(range->incompatible);
            FREE_MEB();
            return range;
        case ACT_EL_VALUE:
            value = el->value;
            if(value->type != ATV_REFERENCED) {
                FREE_MEB();
                return range;
            }
            break;
        }

        if(strcmp(asn1p_ref_string(value->value.reference), "mantissa") == 0) {
            dst_range = &mantissa;
        } else if(strcmp(asn1p_ref_string(value->value.reference), "exponent")
                  == 0) {
            dst_range = &exponent;
        } else if(strcmp(asn1p_ref_string(value->value.reference), "base")
                  == 0) {
            dst_range = &base;
        } else {
            FATAL("Invalid specification \"%s\" for REAL",
                  asn1p_ref_string(value->value.reference));
            FREE_MEB();
            return range;
        }

        switch(el->el_count) {
        case 0: continue;
        case 1: break;
        default:
            FATAL("Too many constraints (%u) for \"%s\" for REAL", el->el_count,
                  asn1p_ref_string(value->value.reference));
            FREE_MEB();
            return range;
        }

        asn1cnst_range_t *tmprange = asn1constraint_compute_constraint_range(
            dbg_name, ASN_BASIC_INTEGER, el->elements[0], ACT_EL_RANGE,
            *dst_range, 0, CPR_noflags);
        assert(tmprange);
        if(tmprange->incompatible) {
            _range_free(tmprange);
            FREE_MEB();
            return range;
        }
        asn1constraint_range_free(*dst_range);
        *dst_range = tmprange;
    }

    range->incompatible = 0;

    /* X.696 #12.2 */
    if(mantissa->left.type == ARE_VALUE && mantissa->right.type == ARE_VALUE
       && mantissa->left.value >= -16777215 && mantissa->right.value <= 16777215
       && base->left.type == ARE_VALUE && base->right.type == ARE_VALUE
       && base->left.value == 2 && base->right.value == 2
       && exponent->left.type == ARE_VALUE && exponent->right.type == ARE_VALUE
       && exponent->left.value >= -149 && exponent->right.value <= 104) {
        range->narrowing = NARROW_FLOAT32;
    } else /* X.696 #12.3 */
    if(mantissa->left.type == ARE_VALUE && mantissa->right.type == ARE_VALUE
       && mantissa->left.value >= -9007199254740991ll
       && mantissa->right.value <= 9007199254740991ull
       && base->left.type == ARE_VALUE && base->right.type == ARE_VALUE
       && base->left.value == 2 && base->right.value == 2
       && exponent->left.type == ARE_VALUE && exponent->right.type == ARE_VALUE
       && exponent->left.value >= -1074 && exponent->right.value <= 971) {
        range->narrowing = NARROW_DOUBLE64;
    }

    FREE_MEB();
    return range;
}

/*
 * Value sets of REAL types (X.680 21.5, 51.8), see asn1fix_crange.h.
 */
#define REAL_BOUND_LIMIT	((asn1c_integer_t)1 << 62)

static int
_real_range_has(const asn1cnst_range_t *r, asn1c_integer_t v) {
    int i;
    if(r->el_count) {
        for(i = 0; i < r->el_count; i++)
            if(_real_range_has(r->elements[i], v)) return 1;
        return 0;
    }
    if(r->left.type == ARE_VALUE && v < r->left.value) return 0;
    if(r->right.type == ARE_VALUE && v > r->right.value) return 0;
    if(r->left.type == ARE_MAX || r->right.type == ARE_MIN) return 0;
    return 1;
}

/* Edges of a plain (lb..ub) range as optional bounds; 0 if it is not plain. */
static int
_real_range_bounds(const asn1cnst_range_t *r, int *has_lo, asn1c_integer_t *lo,
                   int *has_hi, asn1c_integer_t *hi) {
    if(r->incompatible || r->extensible || r->empty_constraint || r->el_count)
        return 0;
    *has_lo = *has_hi = 0;
    *lo = *hi = 0;
    /* A bound that a 64-bit signed integer holds only barely is unbounded. */
    if(r->left.type == ARE_VALUE && r->left.value > -REAL_BOUND_LIMIT
       && r->left.value < REAL_BOUND_LIMIT) {
        *has_lo = 1;
        *lo = r->left.value;
    } else if(r->left.type == ARE_VALUE && r->left.value >= REAL_BOUND_LIMIT) {
        return 0;
    }
    if(r->right.type == ARE_VALUE && r->right.value > -REAL_BOUND_LIMIT
       && r->right.value < REAL_BOUND_LIMIT) {
        *has_hi = 1;
        *hi = r->right.value;
    } else if(r->right.type == ARE_VALUE
              && r->right.value <= -REAL_BOUND_LIMIT) {
        return 0;
    }
    return 1;
}

static void
_real_set_universe(asn1cnst_real_set_t *s) {
    memset(s, 0, sizeof(*s));
    s->universe = 1;
}

/*
 * The integers a mantissa or exponent may be, as intervals: the general case,
 * a union with gaps or a set difference (X.680 50.2, 51).
 */
#define REAL_MAX_PARTS	32
typedef struct {
    int has_lo, has_hi;
    asn1c_integer_t lo, hi;
} real_part_t;

static int
_real_has_ext(const asn1p_constraint_t *ct) {
    unsigned int i;
    if(ct->type == ACT_EL_EXT) return 1;
    for(i = 0; i < ct->el_count; i++)
        if(_real_has_ext(ct->elements[i])) return 1;
    return 0;
}

static int
_real_has_except(const asn1p_constraint_t *ct) {
    unsigned int i;
    if(ct->type == ACT_CA_EXC || ct->type == ACT_CA_AEX) return 1;
    for(i = 0; i < ct->el_count; i++)
        if(_real_has_except(ct->elements[i])) return 1;
    return 0;
}

/* Membership changes only next to a number that the constraint names. */
static int
_real_points(const asn1p_constraint_t *ct, asn1c_integer_t **pt, size_t *n,
             size_t *size) {
    const asn1p_value_t *v[3];
    unsigned int i;
    int k, d;

    v[0] = ct->value;
    v[1] = ct->range_start;
    v[2] = ct->range_stop;
    for(k = 0; k < 3; k++) {
        if(!v[k] || v[k]->type != ATV_INTEGER) continue;
        if(v[k]->value.v_integer <= -REAL_BOUND_LIMIT
           || v[k]->value.v_integer >= REAL_BOUND_LIMIT)
            return -1;
        if(*n + 3 > *size) {
            asn1c_integer_t *p;
            *size = *size * 2 + 16;
            p = realloc(*pt, *size * sizeof(**pt));
            if(!p) return -1;
            *pt = p;
        }
        for(d = -1; d <= 1; d++)
            (*pt)[(*n)++] = v[k]->value.v_integer + d;
    }
    for(i = 0; i < ct->el_count; i++)
        if(_real_points(ct->elements[i], pt, n, size)) return -1;
    return 0;
}

static int
_real_point_cmp(const void *a, const void *b) {
    asn1c_integer_t x = *(const asn1c_integer_t *)a;
    asn1c_integer_t y = *(const asn1c_integer_t *)b;
    return x < y ? -1 : x > y;
}

/* The number of intervals in part[], or -1 if they are not known. */
static int
_real_intervals(const asn1p_constraint_t *ct, real_part_t *part) {
    asn1c_integer_t *pt = NULL;
    size_t n = 0, size = 0, i;
    int count = 0, open = 0, in;

    if(_real_points(ct, &pt, &n, &size) || !n) goto unknown;
    qsort(pt, n, sizeof(*pt), _real_point_cmp);

#define	REAL_SEGMENT(value, has_low, low, high)                              \
    do {                                                                     \
        in = asn1constraint_int_in_subtype(ct, (value));                     \
        if(in < 0) goto unknown;                                             \
        if(!in) {                                                            \
            open = 0;                                                        \
            break;                                                           \
        }                                                                    \
        if(!open) {                                                          \
            if(count == REAL_MAX_PARTS) goto unknown;                        \
            part[count].has_lo = (has_low);                                  \
            part[count].lo = (low);                                          \
            count++;                                                         \
            open = 1;                                                        \
        }                                                                    \
        part[count - 1].has_hi = 1;                                          \
        part[count - 1].hi = (high);                                         \
    } while(0)

    /* below the first point, the points, the gaps and above the last */
    REAL_SEGMENT(pt[0] - 1, 0, 0, pt[0] - 1);
    for(i = 0; i < n; i++) {
        if(i && pt[i] == pt[i - 1]) continue;
        if(i && pt[i] > pt[i - 1] + 1)
            REAL_SEGMENT(pt[i - 1] + 1, 1, pt[i - 1] + 1, pt[i] - 1);
        REAL_SEGMENT(pt[i], 1, pt[i], pt[i]);
    }
    REAL_SEGMENT(pt[n - 1] + 1, 1, pt[n - 1] + 1, 0);
    if(open) part[count - 1].has_hi = 0;
#undef	REAL_SEGMENT
    free(pt);
    return count;
unknown:
    free(pt);
    return -1;
}

/* One WITH COMPONENTS { mantissa (..), base (..), exponent (..) }. */
static void
_real_set_from_WCOMPS(const asn1p_constraint_t *ct, asn1cnst_real_set_t *s) {
    asn1cnst_range_t two = {
        {ARE_VALUE, 0, 2}, {ARE_VALUE, 0, 2}, 0, NULL, 0, 0, 0, 0, 0, 0, 0};
    asn1cnst_range_t ten = {
        {ARE_VALUE, 0, 10}, {ARE_VALUE, 0, 10}, 0, NULL, 0, 0, 0, 0, 0, 0, 0};
    asn1cnst_range_t *two_ten[2];
    asn1cnst_range_t any_int = {
        {ARE_MIN, 0, 0}, {ARE_MAX, 0, 0}, 0, NULL, 0, 0, 0, 0, 0, 0, 0};
    asn1cnst_range_t base_default = {
        {ARE_VALUE, 0, 2}, {ARE_MAX, 0, 10}, 0, NULL, 0, 0, 0, 0, 0, 0, 0};
    real_part_t mant[REAL_MAX_PARTS], expo[REAL_MAX_PARTS];
    int n_mant = 1, n_expo = 1;
    int bases = ASN1CNST_REAL_BASE2 | ASN1CNST_REAL_BASE10;
    unsigned int i;
    int m, e;

    two_ten[0] = &two;
    two_ten[1] = &ten;
    base_default.elements = two_ten;
    base_default.el_count = 2;
    base_default.el_size = 2;

    memset(s, 0, sizeof(*s));
    memset(&mant[0], 0, sizeof(mant[0]));
    memset(&expo[0], 0, sizeof(expo[0]));

    for(i = 0; i < ct->el_count; i++) {
        const asn1p_constraint_t *el = ct->elements[i];
        const char *name;
        asn1cnst_range_t *r;
        real_part_t plain;
        int is_base = 0;
        int which = 0;

        if(el->type == ACT_EL_EXT)
            continue;	/* A partial specification: nothing is said */
        if(el->type != ACT_EL_VALUE || !el->value
           || el->value->type != ATV_REFERENCED
           || el->el_count > 1)
            goto unknown;
        name = asn1p_ref_string(el->value->value.reference);
        if(!strcmp(name, "mantissa")) which = 1;
        else if(!strcmp(name, "exponent")) which = 2;
        else if(!strcmp(name, "base")) is_base = 1;
        else goto unknown;
        if(el->el_count == 0) continue;
        /* an extensible constraint: any value of the component (X.680 52.1) */
        if(_real_has_ext(el->elements[0])) continue;

        r = asn1constraint_compute_constraint_range(
            "REAL", ASN_BASIC_INTEGER, el->elements[0], ACT_EL_RANGE,
            is_base ? &base_default : &any_int, 0, CPR_noflags);
        if(is_base) {
            int allowed = 0;
            if(r && !r->incompatible && !r->extensible && !r->empty_constraint
               && !_real_has_except(el->elements[0])) {
                if(_real_range_has(r, 2)) allowed |= ASN1CNST_REAL_BASE2;
                if(_real_range_has(r, 10)) allowed |= ASN1CNST_REAL_BASE10;
            } else {
                int in2 = asn1constraint_int_in_subtype(el->elements[0], 2);
                int in10 = asn1constraint_int_in_subtype(el->elements[0], 10);
                if(in2 < 0 || in10 < 0) {
                    if(r) asn1constraint_range_free(r);
                    goto unknown;
                }
                if(in2) allowed |= ASN1CNST_REAL_BASE2;
                if(in10) allowed |= ASN1CNST_REAL_BASE10;
            }
            if(r) asn1constraint_range_free(r);
            bases &= allowed;
            continue;
        }
        memset(&plain, 0, sizeof(plain));
        if(r && !_real_has_except(el->elements[0])
           && _real_range_bounds(r, &plain.has_lo, &plain.lo,
                                 &plain.has_hi, &plain.hi)) {
            if(which == 1) mant[0] = plain;
            else expo[0] = plain;
        } else {
            int n = _real_intervals(el->elements[0],
                                    which == 1 ? mant : expo);
            if(n < 0) {
                if(r) asn1constraint_range_free(r);
                goto unknown;
            }
            if(which == 1) n_mant = n;
            else n_expo = n;
        }
        if(r) asn1constraint_range_free(r);
    }

    if(!bases) return;	/* No base is left: an empty set */
    if(n_mant * n_expo > ASN1CNST_REAL_MAX_BOXES)
        goto unknown;
    for(m = 0; m < n_mant; m++) {
        for(e = 0; e < n_expo; e++) {
            asn1cnst_real_box_t *box = &s->box[s->n_boxes++];
            box->bases = bases;
            box->has_mant_min = mant[m].has_lo;
            box->mant_min = mant[m].has_lo ? mant[m].lo : 0;
            box->has_mant_max = mant[m].has_hi;
            box->mant_max = mant[m].has_hi ? mant[m].hi : 0;
            box->has_exp_min = expo[e].has_lo;
            box->exp_min = expo[e].has_lo ? expo[e].lo : 0;
            box->has_exp_max = expo[e].has_hi;
            box->exp_max = expo[e].has_hi ? expo[e].hi : 0;
        }
    }
    return;
unknown:
    _real_set_universe(s);
}

#define	REAL_ISECT(has, val, cmp)                                           \
    do {                                                                    \
        r->has = a->has || b->has;                                          \
        if(a->has && b->has)                                                \
            r->val = (a->val cmp b->val) ? a->val : b->val;                \
        else                                                                \
            r->val = a->has ? a->val : b->val;                              \
    } while(0)

static int
_real_box_intersect(asn1cnst_real_box_t *r, const asn1cnst_real_box_t *a,
                    const asn1cnst_real_box_t *b) {
    memset(r, 0, sizeof(*r));
    r->bases = a->bases & b->bases;
    if(!r->bases) return 0;
    REAL_ISECT(has_mant_min, mant_min, >);
    REAL_ISECT(has_mant_max, mant_max, <);
    REAL_ISECT(has_exp_min, exp_min, >);
    REAL_ISECT(has_exp_max, exp_max, <);
    if(r->has_mant_min && r->has_mant_max && r->mant_min > r->mant_max)
        return 0;
    if(r->has_exp_min && r->has_exp_max && r->exp_min > r->exp_max)
        return 0;
    return 1;
}
#undef	REAL_ISECT

static void
_real_set_intersect(asn1cnst_real_set_t *acc, const asn1cnst_real_set_t *with) {
    asn1cnst_real_set_t res;
    int i, j;

    if(with->universe) return;
    if(acc->universe) {
        *acc = *with;
        return;
    }
    memset(&res, 0, sizeof(res));
    res.special = acc->special & with->special;
    for(i = 0; i < acc->n_boxes; i++) {
        for(j = 0; j < with->n_boxes; j++) {
            asn1cnst_real_box_t nb;
            if(!_real_box_intersect(&nb, &acc->box[i], &with->box[j]))
                continue;
            if(res.n_boxes == ASN1CNST_REAL_MAX_BOXES) {
                _real_set_universe(acc);
                return;
            }
            res.box[res.n_boxes++] = nb;
        }
    }
    *acc = res;
}

static void
_real_set_union(asn1cnst_real_set_t *acc, const asn1cnst_real_set_t *with) {
    int i;

    if(acc->universe) return;
    if(with->universe) {
        *acc = *with;
        return;
    }
    acc->special |= with->special;
    for(i = 0; i < with->n_boxes; i++) {
        if(acc->n_boxes == ASN1CNST_REAL_MAX_BOXES) {
            _real_set_universe(acc);
            return;
        }
        acc->box[acc->n_boxes++] = with->box[i];
    }
}

static void
_real_set_eval(const asn1p_constraint_t *ct, asn1cnst_real_set_t *out) {
    unsigned int i;

    memset(out, 0, sizeof(*out));
    switch(ct->type) {
    case ACT_CT_WCOMPS:
        _real_set_from_WCOMPS(ct, out);
        return;
    case ACT_EL_VALUE:
        if(ct->value && ct->value->type == ATV_INTEGER
           && ct->value->value.v_integer == 0) {
            out->special = ASN1CNST_REAL_ZERO;
        } else if(ct->value && ct->value->type == ATV_REAL) {
            double d = ct->value->value.v_double;
            if(d != d)
                out->special = ASN1CNST_REAL_NAN;
            else if((d - d) != 0.0)
                out->special = (d > 0) ? ASN1CNST_REAL_PINF
                                       : ASN1CNST_REAL_MINF;
            else if(d == 0.0)
                out->special = (1.0 / d < 0) ? ASN1CNST_REAL_NEGZERO
                                             : ASN1CNST_REAL_ZERO;
            else
                _real_set_universe(out);
        } else {
            _real_set_universe(out);
        }
        return;
    case ACT_CA_SET:	/* Serial application: an intersection */
    case ACT_CA_INT:
        _real_set_universe(out);
        for(i = 0; i < ct->el_count; i++) {
            asn1cnst_real_set_t s;
            _real_set_eval(ct->elements[i], &s);
            _real_set_intersect(out, &s);
        }
        return;
    case ACT_CA_UNI:
    case ACT_CA_CSV:
        if(ct->el_count == 0) break;
        for(i = 0; i < ct->el_count; i++) {
            asn1cnst_real_set_t s;
            if(ct->elements[i]->type == ACT_EL_EXT) {
                _real_set_universe(out);	/* Extensible */
                return;
            }
            _real_set_eval(ct->elements[i], &s);
            if(i == 0) *out = s;
            else _real_set_union(out, &s);
        }
        return;
    case ACT_CA_EXC:	/* A EXCEPT B: at most A */
        if(ct->el_count >= 1) {
            _real_set_eval(ct->elements[0], out);
            return;
        }
        break;
    default:
        break;
    }
    _real_set_universe(out);
}

void
asn1constraint_real_set(const asn1p_constraint_t *ct,
                        asn1cnst_real_set_t *out) {
    if(!ct) {
        _real_set_universe(out);
        return;
    }
    _real_set_eval(ct, out);
}

/*
 * Whether one value is in the value set that a subtype constraint describes
 * (X.680 51.2 - 51.7, 51.5.4: a SIZE counts bits, octets or characters, 51.7.3:
 * the sub-alphabet is the set of characters of the values the constraint allows):
 * 1 it is, 0 it is not, -1 not known (a part that is not value notation or a
 * reference that is not resolved). The extension marker adds no value: "the
 * elements that are referenced by ElementSetSpecs is the union of the elements
 * referenced by the RootElementSetSpec and AdditionalElementSetSpec" (X.680
 * 50.2 NOTE 6), so a value is in the set when it is in the root or in the
 * extension additions, and is not when it is in neither. A constraint applied
 * to a type that is already constrained does not inherit the marker nor the
 * additions of the former one (50.8, 52.5): only its root is used.
 */
enum cs_mode { CS_INT, CS_REAL, CS_CHAR, CS_STRING };
typedef struct cs_probe_s {
	enum cs_mode mode;
	int wrap;		/* 0, ACT_CT_SIZE or ACT_CT_FROM: what is judged */
	int in_exc;		/* inside the subtrahend of an EXCEPT */
	int root_only;		/* the additions after `...` are not part of the set */
	asn1c_integer_t i;	/* CS_INT, CS_CHAR, and the size when wrap is SIZE */
	double d;		/* CS_REAL */
	const char *text;	/* CS_REAL: the digits of d if it is beyond a double */
	const char *b2m;	/* CS_REAL: the base 2 value b2m x 2^b2e, exactly (d is the double next to it) */
	const char *b2e;
	const unsigned char *s;	/* the string when wrap is FROM */
	size_t n;
	int wide;		/* the characters are code points (UTF-8 in s and in the
				 * constraint strings), not bytes */
	int one;		/* the string is the one character `ch` */
	asn1c_integer_t ch;
} cs_probe_t;

/* One code point of valid UTF-8 at b (its length in *len), else the byte. */
static asn1c_integer_t
cs_utf8(const unsigned char *b, size_t left, size_t *len) {
	size_t k, l = 1;
	asn1c_integer_t cp = b[0];
	if(b[0] >= 0xc2 && b[0] <= 0xdf) { l = 2; cp = b[0] & 0x1f; }
	else if(b[0] >= 0xe0 && b[0] <= 0xef) { l = 3; cp = b[0] & 0x0f; }
	else if(b[0] >= 0xf0 && b[0] <= 0xf4) { l = 4; cp = b[0] & 0x07; }
	if(l > 1) {
		if(left < l) { *len = 1; return b[0]; }
		for(k = 1; k < l; k++) {
			if((b[k] & 0xc0) != 0x80) { *len = 1; return b[0]; }
			cp = (cp << 6) | (b[k] & 0x3f);
		}
	}
	*len = l;
	return cp;
}

/* The order MINUS-INFINITY < negative < minus zero < plus zero < positive (51.4.2) */
static int
cs_real_cmp(double a, double b) {
	if(a < b) return -1;
	if(a > b) return 1;
	if(a == 0.0 && b == 0.0) {
		int sa = (1.0 / a) < 0.0, sb = (1.0 / b) < 0.0;
		return sa == sb ? 0 : (sa ? -1 : 1);
	}
	return 0;
}

/* Compare the probe with a value at the end of a range: 1 when comparable. */
static int
cs_cmp(const asn1p_value_t *e, const cs_probe_t *p, int *c) {
	asn1c_integer_t v;
	double d;
	if(!e) return 0;
	switch(p->mode) {
	case CS_REAL:
		if(e->type == ATV_REAL) d = e->value.v_double;
		else if(e->type == ATV_INTEGER) d = (double)e->value.v_integer;
		else return 0;
		if(d != d) return 0;
		if(e->type == ATV_REAL && e->real_b2m) {
			/* the bound is a base 2 value: exactly, the order of the probe against it */
			int r;
			if(p->b2m) {
				r = asn1p_real2_cmp(p->b2m, p->b2e, e->real_b2m,
					e->real_b2e);
			} else {
				/* the order of the bound against the probe, turned round */
				r = p->text
				    ? asn1p_real2_cmp_dec(e->real_b2m, e->real_b2e,
					p->text)
				    : asn1p_real2_cmp_double(e->real_b2m, e->real_b2e,
					p->d);
				if(r != 2) r = -r;
			}
			if(r == 2) return 0;
			*c = r;
			return 1;
		}
		if(p->b2m) {
			/* a base 2 value M x 2^E: against the bound, exactly */
			char bt[40];
			int r;
			if(e->type == ATV_INTEGER) {
				snprintf(bt, sizeof(bt), "%lld",
					(long long)e->value.v_integer);
				r = asn1p_real2_cmp_dec(p->b2m, p->b2e, bt);
			} else if(e->real_text)
				r = asn1p_real2_cmp_dec(p->b2m, p->b2e, e->real_text);
			else
				r = asn1p_real2_cmp_double(p->b2m, p->b2e, d);
			if(r == 2) return 0;
			*c = r;
			return 1;
		}
		if(p->text || (e->type == ATV_REAL && asn1p_value_real_beyond(e))) {
			/* a number beyond a double: by the digits of both */
			char et[64], pt[64];
			const char *ept = et, *ppt = p->text;
			int r;
			if(e->type == ATV_REAL && e->real_text) ept = e->real_text;
			else if(e->type == ATV_INTEGER)
				snprintf(et, sizeof(et), "%lld",
					(long long)e->value.v_integer);
			else snprintf(et, sizeof(et), "%.17g", d);
			if(!ppt) {
				snprintf(pt, sizeof(pt), "%.17g", p->d);
				ppt = pt;
			}
			r = asn1p_value_real_text_cmp(ppt, ept);
			if(r != 2) {
				*c = r < 0 ? -1 : r > 0;
				return 1;
			}
		}
		*c = cs_real_cmp(p->d, d);
		return 1;
	case CS_CHAR:
		if(e->type == ATV_STRING && e->value.string.size == 1)
			v = e->value.string.buf[0];
		else if(e->type == ATV_STRING && p->wide && e->value.string.size > 1
			&& e->value.string.buf) {
			size_t l;
			v = cs_utf8(e->value.string.buf, e->value.string.size, &l);
			if(l != (size_t)e->value.string.size) return 0;
		} else if(e->type == ATV_TUPLE || e->type == ATV_QUADRUPLE)
			v = e->value.v_integer;
		else return 0;
		break;
	default:
		if(e->type != ATV_INTEGER) return 0;
		v = e->value.v_integer;
		break;
	}
	*c = p->i < v ? -1 : (p->i > v ? 1 : 0);
	return 1;
}

static int
cs_eval(const asn1p_constraint_t *ct, const cs_probe_t *p) {
	unsigned int i;
	int r, t, c;

	switch(ct->type) {
	case ACT_CT_SIZE:
	case ACT_CT_FROM: {
		cs_probe_t q = *p;
		if((p->wrap != ct->type && p->mode != CS_STRING) || ct->el_count != 1)
			return -1;
		q.wrap = 0;
		if(ct->type == ACT_CT_SIZE) {
			q.mode = CS_INT;
			if(p->mode == CS_STRING) {
				if(p->one) {
					q.i = 1;
				} else if(p->wide) {
					size_t cnt = 0;
					for(i = 0; i < p->n; ) {
						size_t l;
						cs_utf8(p->s + i, p->n - i, &l);
						i += l;
						cnt++;
					}
					q.i = (asn1c_integer_t)cnt;
				} else {
					q.i = (asn1c_integer_t)p->n;
				}
			}
			return cs_eval(ct->elements[0], &q);
		}
		q.mode = CS_CHAR;
		r = 1;
		if(p->one) {
			q.i = p->ch;
			return cs_eval(ct->elements[0], &q);
		}
		for(i = 0; i < p->n; ) {
			if(p->wide) {
				size_t l;
				q.i = cs_utf8(p->s + i, p->n - i, &l);
				i += l;
			} else {
				q.i = p->s[i++];
			}
			t = cs_eval(ct->elements[0], &q);
			if(t == 0) return 0;
			if(t < 0) r = -1;
		}
		return r;
	}
	case ACT_CT_SETTINGS:
	case ACT_CT_PATTERN:
		if(p->wrap || p->mode != CS_STRING) return -1;
		if(!ct->value || ct->value->type != ATV_STRING) return -1;
		if(p->one) {
			uint8_t utf8[4];
			size_t ulen = 0;
			uint32_t cp = (uint32_t)p->ch;
			if(p->wide) {
				if(cp <= 0x7Fu) {
					utf8[ulen++] = (uint8_t)cp;
				} else if(cp <= 0x7FFu) {
					utf8[ulen++] = (uint8_t)(0xC0u | (cp >> 6));
					utf8[ulen++] = (uint8_t)(0x80u | (cp & 0x3Fu));
				} else if(cp <= 0xFFFFu) {
					utf8[ulen++] = (uint8_t)(0xE0u | (cp >> 12));
					utf8[ulen++] = (uint8_t)(0x80u | ((cp >> 6) & 0x3Fu));
					utf8[ulen++] = (uint8_t)(0x80u | (cp & 0x3Fu));
				} else {
					utf8[ulen++] = (uint8_t)(0xF0u | (cp >> 18));
					utf8[ulen++] = (uint8_t)(0x80u | ((cp >> 12) & 0x3Fu));
					utf8[ulen++] = (uint8_t)(0x80u | ((cp >> 6) & 0x3Fu));
					utf8[ulen++] = (uint8_t)(0x80u | (cp & 0x3Fu));
				}
			} else {
				utf8[ulen++] = (uint8_t)cp;
			}
			return asn1f_pattern_match(
				(const char *)ct->value->value.string.buf,
				(size_t)ct->value->value.string.size,
				utf8, ulen, p->wide);
		}
		return asn1f_pattern_match(
			(const char *)ct->value->value.string.buf,
			(size_t)ct->value->value.string.size,
			p->s, p->n, p->wide);
	case ACT_EL_VALUE:
		if(p->wrap) return -1;
		if(p->mode == CS_STRING) {
			if(!ct->value) return -1;
			if(p->one) {
				if(ct->value->type == ATV_TUPLE || ct->value->type == ATV_QUADRUPLE)
					return p->ch == ct->value->value.v_integer;
				if(ct->value->type == ATV_STRING) {
					const unsigned char *b = ct->value->value.string.buf;
					size_t sz = (size_t)ct->value->value.string.size;
					if(!b) return 0;
					if(p->wide) {
						size_t l;
						asn1c_integer_t cp = sz ? cs_utf8(b, sz, &l) : -1;
						return sz > 0 && l == sz && cp == p->ch;
					}
					return sz == 1 && b[0] == (unsigned char)p->ch;
				}
				return -1;
			}
			if(ct->value->type == ATV_STRING) {
				const unsigned char *b = ct->value->value.string.buf;
				size_t sz = (size_t)ct->value->value.string.size;
				if(p->n != sz) return 0;
				if(sz == 0) return 1;
				return (p->s && b && memcmp(p->s, b, sz) == 0) ? 1 : 0;
			}
			if(ct->value->type == ATV_TUPLE || ct->value->type == ATV_QUADRUPLE) {
				if(p->wide) {
					size_t l;
					asn1c_integer_t cp = (p->n && p->s) ? cs_utf8(p->s, p->n, &l) : -1;
					return p->n > 0 && l == p->n && cp == ct->value->value.v_integer;
				}
				return p->n == 1 && p->s && p->s[0] == (unsigned char)ct->value->value.v_integer;
			}
			return -1;
		}
		if(p->mode == CS_CHAR && ct->value && ct->value->type == ATV_STRING) {
			/* the characters of the string are all permitted (51.7.3) */
			int k, found = 0;
			/* a string of several characters taken away is one value,
			 * not each of its characters */
			if(p->in_exc) {
				if(ct->value->value.string.size < 1
				   || !ct->value->value.string.buf)
					return -1;
				if(p->wide) {
					size_t l;
					cs_utf8(ct->value->value.string.buf,
						(size_t)ct->value->value.string.size,
						&l);
					if(l != (size_t)ct->value->value.string.size)
						return -1;
				} else if(ct->value->value.string.size != 1) {
					return -1;
				}
			}
			for(k = 0; k < ct->value->value.string.size; ) {
				if(p->wide) {
					size_t l;
					if(cs_utf8(ct->value->value.string.buf + k,
						   ct->value->value.string.size - k, &l) == p->i)
						found = 1;
					k += l;
				} else {
					if(ct->value->value.string.buf[k] == p->i) found = 1;
					k++;
				}
			}
			return found;
		}
		if(!cs_cmp(ct->value, p, &c)) return -1;
		return c == 0;
	case ACT_EL_RANGE:
	case ACT_EL_LLRANGE:
	case ACT_EL_RLRANGE:
	case ACT_EL_ULRANGE: {
		int lopen = ct->type == ACT_EL_LLRANGE || ct->type == ACT_EL_ULRANGE;
		int ropen = ct->type == ACT_EL_RLRANGE || ct->type == ACT_EL_ULRANGE;
		if(p->wrap) return -1;
		if(!ct->range_start || !ct->range_stop) return -1;
		if(ct->range_start->type != ATV_MIN) {
			if(!cs_cmp(ct->range_start, p, &c)) return -1;
			if(lopen ? c <= 0 : c < 0) return 0;
		}
		if(ct->range_stop->type != ATV_MAX) {
			if(!cs_cmp(ct->range_stop, p, &c)) return -1;
			if(ropen ? c >= 0 : c > 0) return 0;
		}
		return 1;
	}
	case ACT_CA_SET:
	case ACT_CA_INT:
		r = 1;
		for(i = 0; i < ct->el_count; i++) {
			cs_probe_t q = *p;
			/* serial application: the former constraints keep their root only */
			if(ct->type == ACT_CA_SET && i + 1 < ct->el_count)
				q.root_only = 1;
			t = cs_eval(ct->elements[i], &q);
			if(t == 0) return 0;
			if(t < 0) r = -1;
		}
		return r;
	case ACT_CA_UNI:
	case ACT_CA_CSV:
		r = 0;
		for(i = 0; i < ct->el_count; i++) {
			if(ct->elements[i]->type == ACT_EL_EXT) {
				if(p->root_only) break;
				continue;
			}
			t = cs_eval(ct->elements[i], p);
			if(t == 1) return 1;
			if(t < 0) r = -1;
		}
		return r;
	case ACT_CA_EXC:
		if(ct->el_count != 2) return -1;
		r = cs_eval(ct->elements[0], p);
		if(r == 0) return 0;
		{
			cs_probe_t q = *p;
			q.in_exc = 1;
			t = cs_eval(ct->elements[1], &q);
		}
		if(t < 0 || r < 0) return -1;
		return t ? 0 : 1;
	case ACT_CA_AEX:
		if(ct->el_count != 1) return -1;
		if(p->wrap) return -1;
		t = cs_eval(ct->elements[0], p);
		if(t < 0) return -1;
		return t ? 0 : 1;
	case ACT_EL_EXT:
		return 0;
	default:
		return -1;
	}
}

int
asn1constraint_int_in_subtype(const asn1p_constraint_t *ct, asn1c_integer_t v) {
	cs_probe_t p;
	memset(&p, 0, sizeof(p));
	p.mode = CS_INT;
	p.i = v;
	return ct ? cs_eval(ct, &p) : 1;
}

int
asn1constraint_real_in_subtype(const asn1p_constraint_t *ct, double d) {
	cs_probe_t p;
	memset(&p, 0, sizeof(p));
	p.mode = CS_REAL;
	p.d = d;
	return ct && d == d ? cs_eval(ct, &p) : -1;
}

/* The same for a number written as text, beyond a double: by its digits. */
int
asn1constraint_real_text_in_subtype(const asn1p_constraint_t *ct, double d,
                                    const char *text) {
	cs_probe_t p;
	memset(&p, 0, sizeof(p));
	p.mode = CS_REAL;
	p.d = d;
	p.text = text;
	return ct && d == d ? cs_eval(ct, &p) : -1;
}

/* The same for a base 2 value M x 2^E (the double next to it in d), by its exact value. */
int
asn1constraint_real_b2_in_subtype(const asn1p_constraint_t *ct, double d,
                                  const char *mtxt, const char *e) {
	cs_probe_t p;
	memset(&p, 0, sizeof(p));
	p.mode = CS_REAL;
	p.d = d;
	p.b2m = mtxt;
	p.b2e = e;
	return ct && d == d ? cs_eval(ct, &p) : -1;
}

int
asn1constraint_size_in_subtype(const asn1p_constraint_t *ct, asn1c_integer_t size) {
	cs_probe_t p;
	memset(&p, 0, sizeof(p));
	p.wrap = ACT_CT_SIZE;
	p.i = size;
	return ct ? cs_eval(ct, &p) : 1;
}

int
asn1constraint_alphabet_in_subtype(const asn1p_constraint_t *ct,
		const unsigned char *s, size_t n) {
	cs_probe_t p;
	memset(&p, 0, sizeof(p));
	p.wrap = ACT_CT_FROM;
	p.s = s;
	p.n = n;
	return ct ? cs_eval(ct, &p) : 1;
}

int
asn1constraint_alphabet_utf8_in_subtype(const asn1p_constraint_t *ct,
		const unsigned char *s, size_t n) {
	cs_probe_t p;
	memset(&p, 0, sizeof(p));
	p.wrap = ACT_CT_FROM;
	p.s = s;
	p.n = n;
	p.wide = 1;
	return ct ? cs_eval(ct, &p) : 1;
}

int
asn1constraint_alphabet_char_in_subtype(const asn1p_constraint_t *ct,
		asn1c_integer_t ch) {
	cs_probe_t p;
	memset(&p, 0, sizeof(p));
	p.wrap = ACT_CT_FROM;
	p.wide = 1;
	p.one = 1;
	p.ch = ch;
	return ct ? cs_eval(ct, &p) : 1;
}

int
asn1constraint_string_in_subtype(const asn1p_constraint_t *ct,
		const unsigned char *s, size_t n, int wide) {
	cs_probe_t p;
	memset(&p, 0, sizeof(p));
	p.mode = CS_STRING;
	p.s = s;
	p.n = n;
	p.wide = wide;
	return ct ? cs_eval(ct, &p) : 1;
}

int
asn1constraint_string_char_in_subtype(const asn1p_constraint_t *ct,
		asn1c_integer_t ch, int wide) {
	cs_probe_t p;
	memset(&p, 0, sizeof(p));
	p.mode = CS_STRING;
	p.one = 1;
	p.ch = ch;
	p.wide = wide;
	return ct ? cs_eval(ct, &p) : 1;
}

/*
 * The characters that the FROM parts of a constraint permit, as intervals of
 * code points (X.680 51.7.3), found with the exact test above: the test gives
 * the same answer for all characters between two values that the constraint
 * names, so one test per such stretch is enough. A stretch where the test says
 * "not known" counts as permitted. Returns 1 and the intervals (the caller
 * frees them) when some character below `maxcp` is not permitted, 0 when
 * every character is (or the constraint has no alphabet part), -1 on failure.
 */
typedef struct cs_bounds_s {
	asn1c_integer_t *v;
	size_t n, cap;
	int wide;
	int fail;
} cs_bounds_t;

static void
cs_bounds_add(cs_bounds_t *b, asn1c_integer_t c) {
	if(c < 0) return;
	if(b->n + 2 > b->cap) {
		size_t nc = b->cap ? b->cap * 2 : 32;
		asn1c_integer_t *nv = realloc(b->v, nc * sizeof(*nv));
		if(!nv) { b->fail = 1; return; }
		b->v = nv;
		b->cap = nc;
	}
	b->v[b->n++] = c;
	b->v[b->n++] = c + 1;
}

static void
cs_bounds_value(cs_bounds_t *b, const asn1p_value_t *e) {
	if(!e) return;
	if(e->type == ATV_STRING && e->value.string.buf) {
		size_t k = 0, n = (size_t)e->value.string.size;
		while(k < n) {
			if(b->wide) {
				size_t l;
				cs_bounds_add(b, cs_utf8(e->value.string.buf + k, n - k, &l));
				k += l;
			} else {
				cs_bounds_add(b, e->value.string.buf[k++]);
			}
		}
	} else if(e->type == ATV_TUPLE || e->type == ATV_QUADRUPLE) {
		cs_bounds_add(b, e->value.v_integer);
	}
}

static void
cs_bounds_walk(cs_bounds_t *b, const asn1p_constraint_t *ct) {
	unsigned int i;
	cs_bounds_value(b, ct->value);
	cs_bounds_value(b, ct->range_start);
	cs_bounds_value(b, ct->range_stop);
	for(i = 0; i < ct->el_count; i++)
		cs_bounds_walk(b, ct->elements[i]);
}

static int
cs_bounds_cmp(const void *a, const void *b) {
	asn1c_integer_t x = *(const asn1c_integer_t *)a;
	asn1c_integer_t y = *(const asn1c_integer_t *)b;
	return x < y ? -1 : x > y;
}

int
asn1constraint_alphabet_intervals(const asn1p_constraint_t *ct, int wide,
		asn1c_integer_t maxcp, asn1c_integer_t **out, size_t *out_n) {
	cs_bounds_t b;
	asn1c_integer_t *iv = 0;
	size_t i, m, n = 0, cap = 0;
	int restricted = 0, open = 0;
	asn1c_integer_t open_from = 0;

	*out = 0;
	*out_n = 0;
	if(!ct) return 0;
	memset(&b, 0, sizeof(b));
	b.wide = wide;
	cs_bounds_add(&b, 0);
	cs_bounds_walk(&b, ct);
	if(b.fail) { free(b.v); return -1; }
	qsort(b.v, b.n, sizeof(*b.v), cs_bounds_cmp);
	/* the stretches start at the distinct values, those above maxcp last */
	for(i = m = 0; i < b.n; i++)
		if(b.v[i] <= maxcp && (m == 0 || b.v[m - 1] != b.v[i]))
			b.v[m++] = b.v[i];
	for(i = 0; i < m; i++) {
		cs_probe_t p;
		int r;
		memset(&p, 0, sizeof(p));
		p.wrap = ACT_CT_FROM;
		p.wide = wide;
		p.one = 1;
		p.ch = b.v[i];
		r = cs_eval(ct, &p);
		if(r == 0) {
			restricted = 1;
			if(open) {
				if(n + 2 > cap) {
					size_t nc = cap ? cap * 2 : 16;
					asn1c_integer_t *nv = realloc(iv, nc * sizeof(*nv));
					if(!nv) { free(iv); free(b.v); return -1; }
					iv = nv;
					cap = nc;
				}
				iv[n++] = open_from;
				iv[n++] = b.v[i] - 1;
				open = 0;
			}
		} else if(!open) {
			open = 1;
			open_from = b.v[i];
		}
	}
	if(open) {
		if(n + 2 > cap) {
			size_t nc = cap ? cap * 2 : 16;
			asn1c_integer_t *nv = realloc(iv, nc * sizeof(*nv));
			if(!nv) { free(iv); free(b.v); return -1; }
			iv = nv;
			cap = nc;
		}
		iv[n++] = open_from;
		iv[n++] = maxcp;
	}
	free(b.v);
	if(!restricted) {
		free(iv);
		return 0;
	}
	*out = iv;
	*out_n = n / 2;
	return 1;
}

/*
 * Does a ValueSetFromObjects, "S.&v", take part in the constraint?  It is a
 * type with a table constraint (X.681 15.7, 15.8), and a constraint which is
 * textually dependent on one is not PER-visible (X.691 3.7.26, 10.3.6) and
 * not OER-visible (X.696 8.2.2 f), whatever the set arithmetic gives.  A
 * serial application is judged constraint by constraint (10.3.20).
 */
int asn1constraint_table_values_used;

static int
table_dependent(const asn1p_constraint_t *ct) {
	unsigned int i;
	/* no walk at all for the modules which take no values from a table */
	if(!asn1constraint_table_values_used) return 0;
	if(ct->_table_values) return 1;
	for(i = 0; i < ct->el_count; i++)
		if(table_dependent(ct->elements[i])) return 1;
	return 0;
}

/*
 * Whether the constraint is made of SIZE constraints only, so that its sizes
 * are all that it holds. A single value beside them (X.680 51.2) holds some
 * of the values of its size: that size is not taken away with it (50.2).
 */
static int
sizes_only(const asn1p_constraint_t *ct) {
	unsigned int i;

	if(ct->type == ACT_CT_SIZE) return 1;
	switch(ct->type) {
	case ACT_CA_SET:
	case ACT_CA_INT:
	case ACT_CA_UNI:
	case ACT_CA_CSV:
	case ACT_CA_EXC:
	case ACT_CA_AEX:
		for(i = 0; i < ct->el_count; i++)
			if(ct->elements[i]->type != ACT_EL_EXT
			   && !sizes_only(ct->elements[i]))
				return 0;
		return 1;
	default:
		return 0;
	}
}

asn1cnst_range_t *
asn1constraint_compute_constraint_range(
    const char *dbg_name, asn1p_expr_type_e expr_type,
    const asn1p_constraint_t *ct,
    enum asn1p_constraint_type_e requested_ct_type,
    const asn1cnst_range_t *minmax, int *exmet, enum cpr_flags cpr_flags) {
    asn1cnst_range_t *range;
	asn1cnst_range_t *tmp;
	asn1p_value_t *vmin;
	asn1p_value_t *vmax;
	int expectation_met;
	unsigned int i;
	int ret;

	if(!exmet) {
		exmet = &expectation_met;
		*exmet = 0;
	}

	/*
	 * Check if the requested constraint is theoretically compatible
	 * with the given expression type.
	 */
	if(asn1constraint_compatible(expr_type, requested_ct_type,
			cpr_flags & CPR_simulate_fbless_SIZE) != 1) {
		errno = EINVAL;
		return 0;
	}

	/*
	 * Check arguments' validity.
	 */
	switch(requested_ct_type) {
	case ACT_EL_RANGE:
		if(exmet == &expectation_met)
			*exmet = 1;
		break;
	case ACT_CT_FROM:
        if(cpr_flags & CPR_strict_OER_visibility) {
            errno = EINVAL;
            return 0;
        }
		if(!minmax) {
			minmax = asn1constraint_default_alphabet(expr_type);
			if(minmax) {
				break;
			}
		}
		/* Fall through */
	case ACT_CT_SIZE:
		if(!minmax) {
			static asn1cnst_range_t mm;
			mm.left.type = ARE_VALUE;
			mm.left.value = 0;
			mm.right.type = ARE_MAX;
			minmax = &mm;
		}
		break;
	default:
		errno = EINVAL;
		return 0;
	}

	if(minmax) {
		range = _range_clone(minmax);
	} else {
		range = _range_new();
	}

	/*
	 * X.691, #9.3.6
	 * Constraints on restricted character string types
	 * which are not known-multiplier are not PER-visible.
	 */
    if((expr_type & ASN_STRING_NKM_MASK))
        range->not_PER_visible = 1;

    if(!ct
       || (range->not_PER_visible && (cpr_flags & CPR_strict_PER_visibility)))
        return range;

    if(ct->_contained_subtype)
        cpr_flags |= CPR_contained_subtype;

    /*
     * X.696 (08/2015), #8.2.2
     * SIZE constraints on restricted character string types
     * which are not known-multiplier are not OER-visible.
     */
    if(requested_ct_type == ACT_CT_SIZE && (expr_type & ASN_STRING_NKM_MASK))
        range->not_OER_visible = 1;

    if(!ct
       || (range->not_OER_visible && (cpr_flags & CPR_strict_OER_visibility))) {
        return range;
    }

	if((cpr_flags & (CPR_per_range | CPR_strict_PER_visibility
			| CPR_strict_OER_visibility))
	   && (ct->type != ACT_CA_SET || ct->_contained_subtype
	       || ct->_table_values)
	   && table_dependent(ct)) {
		range->not_PER_visible = 1;
		range->not_OER_visible = 1;
		range->incompatible = 1;
		return range;
	}

	switch(ct->type) {
	case ACT_EL_VALUE:
		vmin = vmax = ct->value;
		break;
	case ACT_EL_RANGE:
	case ACT_EL_LLRANGE:
	case ACT_EL_RLRANGE:
	case ACT_EL_ULRANGE:
		vmin = ct->range_start;
		vmax = ct->range_stop;
		break;
	case ACT_EL_EXT:
		if(!*exmet) {
			range->extensible = 1;
			range->not_OER_visible = 1;
		} else {
			_range_free(range);
			errno = ERANGE;
			range = 0;
		}
		return range;
	case ACT_CT_SIZE:
	case ACT_CT_FROM:
		if(requested_ct_type == ct->type) {
			/*
			 * Specifically requested to process SIZE() or FROM() constraint.
			 */
			*exmet = 1;
		} else {
			range->incompatible = 1;
			return range;
		}
		assert(ct->el_count == 1);
		if(ct->type == ACT_CT_SIZE && (cpr_flags & CPR_exact_sizes))
			cpr_flags |= CPR_in_size;
		tmp = asn1constraint_compute_constraint_range(
			dbg_name, expr_type, ct->elements[0], requested_ct_type, minmax,
			exmet, cpr_flags);
		if(tmp) {
			_range_free(range);
		} else {
			if(errno == ERANGE) {
				range->empty_constraint = 1;
				range->extensible = 1;
				if(range->extensible)
					range->not_OER_visible = 1;
				tmp = range;
			} else {
				_range_free(range);
			}
		}
		return tmp;
	case ACT_CA_SET:	/* (10..20)(15..17) */
	case ACT_CA_INT: {	/* SIZE(1..2) ^ FROM("ABCD") */
		int orig_exmet = *exmet;

		/* AND constraints, one after another. */
		for(i = 0; i < ct->el_count; i++) {
			int el_exmet = orig_exmet;
			enum cpr_flags el_flags = cpr_flags;
			const asn1cnst_range_t *el_mm =
				(ct->type == ACT_CA_SET
				 && requested_ct_type != ACT_CT_SIZE)
				? range : minmax;
			if(ct->type == ACT_CA_SET && i + 1 < ct->el_count)
				el_flags |= CPR_root_only;
			tmp = asn1constraint_compute_constraint_range(dbg_name, expr_type,
				ct->elements[i], requested_ct_type,
				el_mm, &el_exmet,
				el_flags);
			if(el_exmet) *exmet = 1;
			if(!tmp) {
				if(errno == ERANGE) {
					range->extensible = 1;
					if(range->extensible)
						range->not_OER_visible = 1;
					continue;
				} else {
					_range_free(range);
					return NULL;
				}
			}

			if(tmp->incompatible) {
				/*
				 * Ignore constraints
				 * incompatible with arguments:
				 * 	SIZE(1..2) ^ FROM("ABCD")
				 * either SIZE or FROM will be ignored.
				 */
				_range_free(tmp);
				continue;
			}

			if(tmp->not_OER_visible
			&& (cpr_flags & CPR_strict_OER_visibility)) {
                /*
                 * Ignore not OER-visible
                 */
                _range_free(tmp);
				continue;
			}

			if(tmp->not_PER_visible
			&& (cpr_flags & CPR_strict_PER_visibility)) {
				if(ct->type == ACT_CA_SET) {
					/*
					 * X.691, #9.3.18:
					 * Ignore this separate component.
					 */
				} else {
					/*
					 * X.691, #9.3.19:
					 * Ignore not PER-visible INTERSECTION
					 */
				}
				_range_free(tmp);
				continue;
			}

			ret = _range_intersection(range, tmp,
				0, cpr_flags & CPR_strict_OER_visibility);
			_range_free(tmp);
			if(ret) {
				_range_free(range);
				errno = EPERM;
				return NULL;
			}

			_range_canonicalize(range);
		}

		return range;
	}
	case ACT_CA_CSV:	/* SIZE(1..2, 3..4) */
	case ACT_CA_UNI: {	/* SIZE(1..2) | FROM("ABCD") */
		int orig_exmet = *exmet;
		int saw_ext = 0;
		int any_nonempty = 0;
		int any_incompat = 0;
		int any_incompat_nonempty = 0;
		int root_nonempty = 0;
		int add_nonempty = 0;
		asn1cnst_range_t *acc = NULL;

		for(i = 0; i < ct->el_count; i++) {
			int el_exmet = orig_exmet;
			if(ct->elements[i]->type == ACT_EL_EXT) {
				saw_ext = 1;
				if(cpr_flags & CPR_root_only)
					break;
				continue;
			}
			tmp = asn1constraint_compute_constraint_range(dbg_name, expr_type,
				ct->elements[i], requested_ct_type, minmax, &el_exmet,
				cpr_flags);
			if(el_exmet) *exmet = 1;
			if(!tmp) {
				if(errno == ERANGE) {
					saw_ext = 1;
					if(cpr_flags & CPR_root_only)
						break;
					continue;
				} else {
					_range_free(acc);
					_range_free(range);
					return NULL;
				}
			}
			if(tmp->extensible) {
				saw_ext = 1;
				if(tmp->empty_root) {
					add_nonempty = 1;
				} else if(!tmp->empty_constraint) {
					root_nonempty = 1;
				}
			}
			if(tmp->incompatible) {
				any_incompat = 1;
				if(expr_type == ASN_BASIC_REAL && !tmp->empty_constraint) {
					any_incompat_nonempty = 1;
					if(saw_ext && !tmp->extensible) add_nonempty = 1;
					else if(!tmp->extensible) root_nonempty = 1;
				}
				_range_free(tmp);
				continue;
			}
			if(tmp->empty_constraint) {
				if(!acc) {
					acc = tmp;
				} else {
					acc->extensible |= tmp->extensible;
					acc->not_OER_visible |= tmp->not_OER_visible;
					acc->not_PER_visible |= tmp->not_PER_visible;
					_range_free(tmp);
				}
				continue;
			}
			any_nonempty = 1;
			if(saw_ext && !tmp->extensible) {
				add_nonempty = 1;
			} else if(!tmp->extensible) {
				root_nonempty = 1;
			}
			if(saw_ext && (cpr_flags & CPR_per_range)) {
				/*
				 * X.691 13.1, 16.6, 17.3, 20.4, 30.4:
				 * PER-visible root range is the extension root
				 * only; extension additions are not folded into
				 * lb..ub.
				 */
				_range_free(tmp);
				continue;
			}
			if(!acc) {
				acc = tmp;
			} else {
				if(acc->el_count == 0 && !acc->empty_constraint) {
					asn1cnst_range_t *r = _range_new();
					r->left = acc->left;
					r->right = acc->right;
					_range_insert(acc, r);
				}
				_range_merge_in(acc, tmp);
			}
			if((cpr_flags & CPR_root_only) && saw_ext)
				break;
		}

		if(any_incompat) {
			_range_free(acc);
			if(expr_type == ASN_BASIC_REAL) {
				if(any_incompat_nonempty || any_nonempty) {
					range->incompatible = 1;
					range->empty_constraint = 0;
					if(saw_ext && !root_nonempty && add_nonempty)
						range->empty_root = 1;
				} else {
					range->incompatible = 0;
					range->empty_constraint = 1;
				}
			} else {
				range->incompatible = 1;
			}
			if(saw_ext) {
				range->extensible = 1;
				range->not_OER_visible = 1;
			}
			return range;
		}

		_range_free(range);
		if(!acc) {
			acc = _range_new();
			acc->empty_constraint = 1;
		}
		range = acc;

		if(saw_ext) {
			range->extensible = 1;
			range->not_OER_visible = 1;
			if(!root_nonempty && add_nonempty) {
				range->empty_root = 1;
				range->empty_constraint = 0;
				if(cpr_flags & CPR_per_range) {
					int k;
					for(k = 0; k < range->el_count; k++)
						_range_free(range->elements[k]);
					free(range->elements);
					range->elements = 0;
					range->el_count = 0;
					range->el_size = 0;
					range->left.type = ARE_MIN;
					range->right.type = ARE_MAX;
				}
			}
		} else if(!any_nonempty) {
			range->empty_constraint = 1;
		}

		_range_canonicalize(range);

        if(requested_ct_type == ACT_CT_FROM) {
            /*
             * X.696 permitted alphabet constraints are not OER-visible.
             */
            range->not_OER_visible = 1;
            if(range->extensible) {
                /*
                 * X.691, #9.3.10:
                 * Extensible permitted alphabet constraints
                 * are not PER-visible.
                 */
                range->not_PER_visible = 1;
            }
        }

		if(range->not_PER_visible
		&& (cpr_flags & CPR_strict_PER_visibility)) {
			/*
			 * X.691, #9.3.19:
			 * If not PER-visible constraint is part of UNION,
			 * the whole resulting constraint is not PER-visible.
			 */
			_range_free(range);
			if(minmax)
				range = _range_clone(minmax);
			else
				range = _range_new();
			range->not_PER_visible = 1;
			range->incompatible = 1;
		}

		return range;
	}
	case ACT_CA_EXC:	/* FROM("ABCD") EXCEPT FROM("AB") */
		/*
		 * X.691 (PER), #10.3.21:
		 * EXCEPT and the following value set is completely ignored.
		 * X.696 (OER), #8.2.6:
		 * EXCEPT keyword and the following value set is completely ignored.
		 */
		assert(ct->el_count >= 1);
		_range_free(range);
		{
			int orig_exmet = *exmet;
			int el_exmet = orig_exmet;
			range = asn1constraint_compute_constraint_range(dbg_name, expr_type,
				ct->elements[0], requested_ct_type, minmax, &el_exmet, cpr_flags);
			if(el_exmet) *exmet = 1;
			if(!range
			|| expr_type == ASN_BASIC_REAL
			|| ((expr_type & ASN_STRING_MASK) && requested_ct_type == ACT_EL_RANGE)
			|| ct->el_count < 2
			|| (cpr_flags & (CPR_strict_PER_visibility | CPR_strict_OER_visibility | CPR_per_range)))
				return range;
			/*
			 * The excluded set is read even where nothing is taken away:
			 * its values are values of the parent too (X.680 50.7, 50.10, 51.4.2).
			 */
			el_exmet = orig_exmet;
			errno = 0;
			tmp = asn1constraint_compute_constraint_range(dbg_name, expr_type,
				ct->elements[1], requested_ct_type, minmax, &el_exmet,
				requested_ct_type == ACT_CT_SIZE
				? (cpr_flags | CPR_exact_sizes) : cpr_flags);
			if(el_exmet) *exmet = 1;
			if(!tmp) {
				if(errno != EPERM) return range;
				_range_free(range);
				errno = EPERM;
				return NULL;
			}
			if(el_exmet && !tmp->incompatible && !tmp->empty_constraint
			&& !range->incompatible && !range->empty_constraint
			&& (requested_ct_type != ACT_CT_SIZE
			    || (cpr_flags & CPR_in_size)
			    || sizes_only(ct->elements[1]))) {
				if(_range_subtract(range, tmp)) {
					_range_free(tmp);
					_range_free(range);
					errno = EPERM;
					return NULL;
				}
				_range_canonicalize(range);
			}
			_range_free(tmp);
		}
		return range;
	case ACT_CA_AEX:	/* ALL EXCEPT ... */
		assert(ct->el_count >= 1);
		if(expr_type == ASN_BASIC_REAL
		|| ((expr_type & ASN_STRING_MASK) && requested_ct_type == ACT_EL_RANGE)
		|| (requested_ct_type == ACT_CT_SIZE
		    && !(cpr_flags & CPR_in_size) && !sizes_only(ct->elements[0]))
		|| (cpr_flags & (CPR_strict_PER_visibility | CPR_strict_OER_visibility | CPR_per_range))) {
			range->incompatible = 1;
			return range;
		}
		{
			int el_exmet = *exmet;
			tmp = asn1constraint_compute_constraint_range(dbg_name, expr_type,
				ct->elements[0], requested_ct_type, minmax, &el_exmet,
				requested_ct_type == ACT_CT_SIZE
				? (cpr_flags | CPR_exact_sizes) : cpr_flags);
			if(el_exmet) *exmet = 1;
			if(!tmp) {
				if(errno == ERANGE) return range;
				_range_free(range);
				return NULL;
			}
			if(!el_exmet || tmp->incompatible) {
				_range_free(tmp);
				range->incompatible = 1;
				return range;
			}
			if(!tmp->empty_constraint) {
				if(_range_subtract(range, tmp)) {
					_range_free(tmp);
					_range_free(range);
					errno = EPERM;
					return NULL;
				}
				_range_canonicalize(range);
			}
			_range_free(tmp);
		}
		return range;
	case ACT_CT_WCOMPS:
        if(expr_type == ASN_BASIC_REAL) {
            return asn1f_real_range_from_WCOMPS(dbg_name, ct);
        }
		range->incompatible = 1;
		return range;
	default:
		range->incompatible = 1;
		return range;
	}

	if(!*exmet) {
		/*
		 * Expectation is not met. Return the default range.
		 */
		range->incompatible = 1;
		return range;
	}

    if(expr_type == ASN_BASIC_REAL
       && (vmin->type == ATV_REAL || vmax->type == ATV_REAL)) {
        if(ct->type != ACT_EL_VALUE) {
            int lopen = (ct->type == ACT_EL_LLRANGE
                         || ct->type == ACT_EL_ULRANGE);
            int ropen = (ct->type == ACT_EL_RLRANGE
                         || ct->type == ACT_EL_ULRANGE);
            int c = 0, ok = 1;
            if(vmin->type == ATV_MIN) {
                c = (vmax->type == ATV_MIN) ? 0 : -1;
            } else if(vmax->type == ATV_MIN) {
                c = 1;
            } else if(vmin->type == ATV_MAX) {
                c = (vmax->type == ATV_MAX) ? 0 : 1;
            } else if(vmax->type == ATV_MAX) {
                c = -1;
            } else if((vmin->type == ATV_REAL || vmin->type == ATV_INTEGER)
                      && (vmax->type == ATV_REAL || vmax->type == ATV_INTEGER)) {
                int anan = (vmin->type == ATV_REAL
                            && vmin->value.v_double != vmin->value.v_double);
                int bnan = (vmax->type == ATV_REAL
                            && vmax->value.v_double != vmax->value.v_double);
                if(anan || bnan) {
                    c = (anan && bnan) ? 0 : (anan ? 1 : -1);
                } else {
                    cs_probe_t p;
                    memset(&p, 0, sizeof(p));
                    p.mode = CS_REAL;
                    if(vmin->type == ATV_REAL) {
                        p.d = vmin->value.v_double;
                        p.text = vmin->real_text;
                        p.b2m = vmin->real_b2m;
                        p.b2e = vmin->real_b2e;
                    } else {
                        p.d = (double)vmin->value.v_integer;
                    }
                    ok = cs_cmp(vmax, &p, &c);
                }
            } else {
                ok = 0;
            }
            if(ok && (c > 0 || (c == 0 && (lopen || ropen)))) {
                range->empty_constraint = 1;
                range->incompatible = 0;
                return range;
            }
        }
        range->incompatible = 1;
        return range;
    }

	/* the types which take MIN or MAX, as a range, within FROM */
	if(requested_ct_type == ACT_CT_FROM
	   && (vmin->type == ATV_MIN || vmin->type == ATV_MAX
	       || vmax->type == ATV_MIN || vmax->type == ATV_MAX)
	   && !asn1f_takes_from_range(expr_type)) {
		FATAL("%s invalid for %s constraint at line %d: %s takes no "
		      "value range (X.680 51.4.2)",
		      vmin->type == ATV_MIN || vmin->type == ATV_MAX
		      ? "MIN" : "MAX",
		      asn1p_constraint_type2str(requested_ct_type),
		      ct->_lineno, ASN_EXPR_TYPE2STR(expr_type));
		_range_free(range);
		errno = EPERM;
		return NULL;
	}

    _range_free(range);
	range = _range_new();

    int wide = (expr_type == ASN_STRING_UTF8String
        || expr_type == ASN_STRING_BMPString
        || expr_type == ASN_STRING_UniversalString);
    enum range_fill_result rfr;
	rfr = _range_fill(vmin, minmax, &range->left,
				range, requested_ct_type, wide, ct->_lineno,
				cpr_flags);
    if(rfr == RFR_OK) {
        rfr = _range_fill(vmax, minmax, &range->right,
                    range, requested_ct_type, wide, ct->_lineno,
                    cpr_flags);
    }
    switch(rfr) {
    case RFR_OK:
        break;
    case RFR_FAIL:
        _range_free(range);
        errno = EPERM;
        return NULL;
    case RFR_INCOMPATIBLE:
		range->incompatible = 1;
		return range;
	}

	if(ct->type != ACT_EL_VALUE && range->el_count == 0) {
		int lopen = (ct->type == ACT_EL_LLRANGE
			     || ct->type == ACT_EL_ULRANGE);
		int ropen = (ct->type == ACT_EL_RLRANGE
			     || ct->type == ACT_EL_ULRANGE);
		if(expr_type != ASN_BASIC_REAL) {
			/*
			 * X.680 51.4.3: narrow integer open range endpoints
			 * (a< becomes a+1, <b becomes b-1; MIN/MAX stay).
			 */
			if(lopen && range->left.type == ARE_VALUE) {
				if(range->left.value == ASN_INTEGER_MAX) {
					if(range->right.type == ARE_VALUE) {
						range->empty_constraint = 1;
						range->incompatible = 0;
						return range;
					}
					FATAL("Open lower bound %s<..MAX at line %d "
						"exceeds representable integer range",
						asn1p_itoa(range->left.value),
						ct->_lineno);
					_range_free(range);
					errno = EPERM;
					return NULL;
				}
				range->left.value += 1;
				lopen = 0;
			}
			if(ropen && range->right.type == ARE_VALUE) {
				if(range->right.value == ASN_INTEGER_MIN) {
					if(range->left.type == ARE_VALUE) {
						range->empty_constraint = 1;
						range->incompatible = 0;
						return range;
					}
					FATAL("Open upper bound MIN..<%s at line %d "
						"exceeds representable integer range",
						asn1p_itoa(range->right.value),
						ct->_lineno);
					_range_free(range);
					errno = EPERM;
					return NULL;
				}
				range->right.value -= 1;
				ropen = 0;
			}
		}
		int cmp = _edge_compare(&range->left, &range->right);
		int empty_open = (cmp == 0 && (lopen || ropen));
		if(cmp > 0 || empty_open) {
			range->empty_constraint = 1;
			range->incompatible = 0;
			return range;
		}
	}

	if(minmax) {
		asn1cnst_range_t *clone;

		clone = _range_clone(minmax);

		/* Constrain parent type with given data. */
		ret = _range_intersection(clone, range,
		                          !(cpr_flags & CPR_contained_subtype),
		                          cpr_flags & CPR_strict_OER_visibility);
		_range_free(range);
		if(ret) {
			_range_free(clone);
			errno = EPERM;
			return NULL;
		}
		range = clone;
	}

	/*
	 * Recompute elements's min/max, remove duplicates, etc.
	 */
	_range_canonicalize(range);

	return range;
}

#ifdef UNIT_TEST
int main() {
    asn1cnst_range_t *ra = _range_new();
    asn1cnst_range_t *rb = _range_new();

    fprintf(stderr, "Testing (MIN..20) x (10..15) => (MIN..9,10..15,16..20)\n");

    /* (MIN..20) */
    ra->left.type = ARE_MIN;
    ra->right.type = ARE_VALUE; ra->right.value = 20;

    /* (10..15) */
    rb->left.type = ARE_VALUE; rb->left.value = 10;
    rb->right.type = ARE_VALUE; rb->right.value = 15;

    /*
     * (MIN..20) x (10..15) = (MIN..9,10..15,16..20)
     */
    asn1cnst_range_t *r = _range_split(ra, rb);
    assert(r);
    assert(r->left.type == ARE_MIN);
    assert(r->right.type == ARE_MAX);

    assert(r->el_count == 3);
    assert(r->elements[0]->elements == NULL);
    assert(r->elements[1]->elements == NULL);
    assert(r->elements[2]->elements == NULL);

    /* (MIN..9) */
    fprintf(stderr, "[0].left = %s\n", _edge_string(&r->elements[0]->left));
    fprintf(stderr, "[0].right = %s\n", _edge_string(&r->elements[0]->right));
    assert(r->elements[0]->left.type == ARE_MIN);
    assert(r->elements[0]->right.type == ARE_VALUE);
    assert(r->elements[0]->right.value == 9);

    /* (10..15) */
    fprintf(stderr, "[1].left = %s\n", _edge_string(&r->elements[1]->left));
    fprintf(stderr, "[1].right = %s\n", _edge_string(&r->elements[1]->right));
    assert(r->elements[1]->left.type == ARE_VALUE);
    assert(r->elements[1]->left.value == 10);
    assert(r->elements[1]->right.type == ARE_VALUE);
    assert(r->elements[1]->right.value == 15);

    /* (16..20) */
    fprintf(stderr, "[2].left = %s\n", _edge_string(&r->elements[2]->left));
    fprintf(stderr, "[2].right = %s\n", _edge_string(&r->elements[2]->right));
    assert(r->elements[2]->left.type == ARE_VALUE);
    assert(r->elements[2]->left.value == 16);
    assert(r->elements[2]->right.type == ARE_VALUE);
    assert(r->elements[2]->right.value == 20);

    _range_free(r);



    fprintf(stderr, "Testing (MIN..20) x (<min>..15) => (<min>..15,16..20)\n");

    /* (MIN..20) */
    ra->left.type = ARE_MIN;
    ra->right.type = ARE_VALUE; ra->right.value = 20;

    /* (<ASN_INTEGER_MIN>..15) */
    rb->left.type = ARE_VALUE; rb->left.value = ASN_INTEGER_MIN;
    rb->right.type = ARE_VALUE; rb->right.value = 15;

    r = _range_split(ra, rb);
    assert(r);
    assert(r->left.type == ARE_MIN);
    assert(r->right.type == ARE_MAX);

    assert(r->el_count == 2);
    assert(r->elements[0]->elements == NULL);
    assert(r->elements[1]->elements == NULL);

    /* (<min>..16) */
    fprintf(stderr, "[0].left = %s\n", _edge_string(&r->elements[0]->left));
    fprintf(stderr, "[0].right = %s\n", _edge_string(&r->elements[0]->right));
    assert(r->elements[0]->left.type == ARE_VALUE);
    assert(r->elements[0]->left.value == ASN_INTEGER_MIN);
    assert(r->elements[0]->right.type == ARE_VALUE);
    assert(r->elements[0]->right.value == 15);

    /* (16..20) */
    fprintf(stderr, "[1].left = %s\n", _edge_string(&r->elements[1]->left));
    fprintf(stderr, "[1].right = %s\n", _edge_string(&r->elements[1]->right));
    assert(r->elements[1]->left.type == ARE_VALUE);
    assert(r->elements[1]->left.value == 16);
    assert(r->elements[1]->right.type == ARE_VALUE);
    assert(r->elements[1]->right.value == 20);

    _range_free(r);

    fprintf(stderr, "Testing EXCEPT and union at the edges of the type\n");

    /* (MIN..MAX) EXCEPT ASN_INTEGER_MIN: nothing below it can be held */
    ra = _range_new();
    rb = _range_new();
    rb->left.type = ARE_VALUE; rb->left.value = ASN_INTEGER_MIN;
    rb->right = rb->left;
    assert(_range_subtract(ra, rb) == 0);
    assert(ra->el_count == 1);
    assert(ra->elements[0]->left.type == ARE_VALUE);
    assert(ra->elements[0]->left.value == ASN_INTEGER_MIN + 1);
    assert(ra->elements[0]->right.type == ARE_MAX);
    _range_free(ra);
    _range_free(rb);

    /* (MIN..MAX) EXCEPT ASN_INTEGER_MAX: nothing above it */
    ra = _range_new();
    rb = _range_new();
    rb->left.type = ARE_VALUE; rb->left.value = ASN_INTEGER_MAX;
    rb->right = rb->left;
    assert(_range_subtract(ra, rb) == 0);
    assert(ra->el_count == 1);
    assert(ra->elements[0]->left.type == ARE_MIN);
    assert(ra->elements[0]->right.type == ARE_VALUE);
    assert(ra->elements[0]->right.value == ASN_INTEGER_MAX - 1);
    _range_free(ra);
    _range_free(rb);

    /* The two ends of the type are not adjacent: they stay apart */
    ra = _range_new();
    for(int i = 0; i < 2; i++) {
        rb = _range_new();
        rb->left.type = ARE_VALUE;
        rb->left.value = i ? ASN_INTEGER_MIN : ASN_INTEGER_MAX;
        rb->right = rb->left;
        assert(_range_insert(ra, rb) == 0);
    }
    _range_union(ra);
    assert(ra->el_count == 2);
    assert(ra->elements[0]->left.value == ASN_INTEGER_MIN);
    assert(ra->elements[1]->right.value == ASN_INTEGER_MAX);
    _range_free(ra);

    return 0;
}
#endif
