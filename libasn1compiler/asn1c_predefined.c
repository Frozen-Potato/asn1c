/*
 * The "predefined" case of EMBEDDED PDV and CHARACTER STRING.
 *
 * X.691 10.3.15: an inner type constraint on these types is PER-visible only
 * when it restricts syntaxes to a single value or identification to the fixed
 * alternative (X.696 8.2.1 f: the same for OER).  Then only data-value or
 * string-value is encoded (X.691 28.1, 28.2, 31.1, 31.2; X.696 25.1, 28.1).
 *
 * A constraint is evaluated to what it lets identification be: the set of
 * alternatives, and whether syntaxes, abstract or transfer are fixed to one
 * value.  Set arithmetic follows X.691 10.3.21 (X.696 8.2.4-8.2.6): an
 * intersection combines its parts, a union keeps what both parts have, what
 * follows EXCEPT is ignored.
 */
#include "asn1c_internal.h"
#include "asn1c_predefined.h"
#include <asn1fix_export.h>

#define	ID_SYNTAXES	(1 << 0)
#define	ID_FIXED	(1 << 5)
#define	ID_ALL		0x3f

static const char *const alternatives[] = {
	"syntaxes", "syntax", "presentation-context-id",
	"context-negotiation", "transfer-syntax", "fixed" };

/*
 * A field is NULL (not a single value), ANY_VALUE (one value which cannot be
 * compared) or the text of the value.
 */
static const char ANY_VALUE[] = "";

typedef struct {
	unsigned alts;		/* Alternatives which identification may be */
	const char *whole;	/* syntaxes is fixed to one value */
	const char *abstract;
	const char *transfer;
	int unknown;		/* Cannot be decided */
} pdv_state_t;

enum level { L_TYPE, L_IDENTIFICATION, L_SYNTAXES, L_OID };

typedef struct {
	arg_t *arg;
	int oer;		/* Only OER: X.696 8.2.2 g */
} eval_t;

static pdv_state_t eval(eval_t *, const asn1p_constraint_t *, enum level,
			int depth);
static pdv_state_t eval_expr(eval_t *, asn1p_expr_t *, enum level, int depth);

static pdv_state_t
state_any(void) {
	pdv_state_t s = { ID_ALL, NULL, NULL, NULL, 0 };
	return s;
}

static pdv_state_t
state_unknown(void) {
	pdv_state_t s = state_any();
	s.unknown = 1;
	return s;
}

static int
is_single(const pdv_state_t *s) {
	return s->whole || (s->abstract && s->transfer);
}

static pdv_state_t
meet(pdv_state_t a, pdv_state_t b) {
	a.alts &= b.alts;
	if(!a.whole) a.whole = b.whole;
	if(!a.abstract) a.abstract = b.abstract;
	if(!a.transfer) a.transfer = b.transfer;
	a.unknown |= b.unknown;
	return a;
}

/* Two literal values with different numbers are different values */
static int
is_literal(const char *s) {
	return s != ANY_VALUE && s[strspn(s, "{}0123456789 \t\r\n")] == '\0';
}

static int
same_digits(const char *a, const char *b) {
	for(;;) {
		a += strspn(a, "{} \t\r\n");
		b += strspn(b, "{} \t\r\n");
		while(*a >= '0' && *a <= '9' && *a == *b) a++, b++;
		if((*a >= '0' && *a <= '9') || (*b >= '0' && *b <= '9'))
			return 0;
		if(!*a || !*b) return !*a && !*b;
	}
}

static const char *
join_field(const char *a, const char *b, int *unknown) {
	if(!a || !b) return NULL;
	if(is_literal(a) && is_literal(b))
		return same_digits(a, b) ? a : NULL;
	*unknown = 1;	/* May or may not be the same value */
	return ANY_VALUE;
}

static pdv_state_t
join(pdv_state_t a, pdv_state_t b) {
	pdv_state_t r = a;

	r.alts = a.alts | b.alts;
	r.unknown = a.unknown | b.unknown;
	if(!(a.alts & ID_SYNTAXES)) {
		r.whole = b.whole;
		r.abstract = b.abstract;
		r.transfer = b.transfer;
	} else if(b.alts & ID_SYNTAXES) {
		r.abstract = join_field(a.abstract, b.abstract, &r.unknown);
		r.transfer = join_field(a.transfer, b.transfer, &r.unknown);
		if(is_single(&a) && is_single(&b)) {
			if(a.whole && b.whole) {
				r.whole = join_field(a.whole, b.whole,
						     &r.unknown);
			} else {
				/* Both by parts: the parts were compared */
				r.whole = NULL;
				if(a.whole || b.whole) r.unknown = 1;
			}
		} else {
			r.whole = NULL;
		}
	}
	return r;
}

static int
alternative_of(const char *name) {
	int i;
	for(i = 0; i < 6; i++)
		if(!strcmp(name, alternatives[i])) return i;
	return -1;
}

static const char *
component_name(const asn1p_constraint_t *c) {
	if(c->type == ACT_EL_VALUE && c->value
	   && c->value->type == ATV_REFERENCED && c->value->value.reference
	   && c->value->value.reference->comp_count == 1)
		return c->value->value.reference->components[0].name;
	return NULL;
}

/* WITH COMPONENTS at one of the levels */
static pdv_state_t
eval_components(eval_t *ev, const asn1p_constraint_t *ct, enum level level,
		int depth) {
	pdv_state_t s = state_any();
	int full = !(ct->el_count && ct->elements[0]->type == ACT_EL_EXT);
	unsigned listed = 0, absent = 0, present = 0;
	unsigned int i;

	for(i = 0; i < ct->el_count; i++) {
		const asn1p_constraint_t *nc = ct->elements[i];
		const asn1p_constraint_t *value;
		const char *name;
		int alt;

		if(nc->type == ACT_EL_EXT) continue;
		name = component_name(nc);
		if(!name) return state_unknown();
		value = nc->el_count == 1 ? nc->elements[0] : NULL;

		switch(level) {
		case L_TYPE:
			if(value && !strcmp(name, "identification"))
				s = meet(s, eval(ev, value, L_IDENTIFICATION,
						 depth + 1));
			break;
		case L_IDENTIFICATION:
			alt = alternative_of(name);
			if(alt < 0) return state_unknown();
			if(nc->presence == ACPRES_ABSENT) {
				absent |= 1u << alt;
				break;
			}
			listed |= 1u << alt;
			if(nc->presence == ACPRES_PRESENT)
				present |= 1u << alt;
			if(value && alt == 0) {
				pdv_state_t v =
					eval(ev, value, L_SYNTAXES, depth + 1);
				s.whole = v.whole;
				s.abstract = v.abstract;
				s.transfer = v.transfer;
				s.unknown |= v.unknown;
			}
			break;
		case L_SYNTAXES:
			if(value) {
				pdv_state_t v =
					eval(ev, value, L_OID, depth + 1);
				s.unknown |= v.unknown;
				if(!strcmp(name, "abstract"))
					s.abstract = v.whole;
				else
					s.transfer = v.whole;
			}
			break;
		case L_OID:
			return state_unknown();
		}
	}

	if(level == L_IDENTIFICATION) {
		if(present)
			s.alts = present;
		else if(full)
			s.alts = listed;
		else
			s.alts = ID_ALL & ~absent;
	}
	return s;
}

/* A single value: of identification, of syntaxes or of an identifier */
static pdv_state_t
eval_value(eval_t *ev, const asn1p_value_t *v, enum level level) {
	pdv_state_t s = state_any();
	const char *text = ANY_VALUE;

	(void)ev;
	if(!v) return state_unknown();
	if(level == L_TYPE)
		return s;	/* Not an inner type constraint */
	if(level == L_IDENTIFICATION) {
		int alt;
		if(v->type != ATV_CHOICE_IDENTIFIER) return state_unknown();
		alt = alternative_of(v->value.choice_identifier.identifier);
		if(alt < 0) return state_unknown();
		s.alts = 1u << alt;
		if(alt == 0) s.whole = ANY_VALUE;
		return s;
	}
	if(v->type == ATV_UNPARSED && v->value.string.buf)
		text = (const char *)v->value.string.buf;
	s.whole = text;
	return s;
}

static pdv_state_t
eval(eval_t *ev, const asn1p_constraint_t *ct, enum level level, int depth) {
	pdv_state_t s = state_any();
	unsigned int i;

	if(!ct) return s;
	if(depth > 32) return state_unknown();

	switch(ct->type) {
	case ACT_CA_SET:
	case ACT_CA_CRC:
	case ACT_CA_INT:
		for(i = 0; i < ct->el_count; i++)
			s = meet(s, eval(ev, ct->elements[i], level,
					 depth + 1));
		return s;
	case ACT_CA_CSV:
		/* The extension root; X.696 8.2.2 g: not OER-visible */
		for(i = 0; i < ct->el_count; i++) {
			if(ct->elements[i]->type != ACT_EL_EXT) continue;
			if(ev->oer || i == 0) return state_any();
			break;
		}
		for(i = 0; i < ct->el_count; i++) {
			if(ct->elements[i]->type == ACT_EL_EXT) break;
			s = meet(s, eval(ev, ct->elements[i], level,
					 depth + 1));
		}
		return s;
	case ACT_CA_UNI:
		for(i = 0, s.alts = 0; i < ct->el_count; i++) {
			if(ct->elements[i]->type == ACT_EL_EXT) break;
			s = join(s, eval(ev, ct->elements[i], level,
					 depth + 1));
		}
		return i ? s : state_any();
	case ACT_CA_EXC:
		return ct->el_count
			? eval(ev, ct->elements[0], level, depth + 1) : s;
	case ACT_CT_WCOMPS:
		return eval_components(ev, ct, level, depth);
	case ACT_EL_VALUE:
		return eval_value(ev, ct->value, level);
	case ACT_EL_TYPE: {
		/* A contained subtype which the fixer did not expand */
		asn1p_expr_t *t = NULL;
		if(ct->containedSubtype
		   && ct->containedSubtype->type == ATV_REFERENCED)
			t = asn1f_lookup_symbol_ex(
				ev->arg->asn, ev->arg->ns, ev->arg->expr,
				ct->containedSubtype->value.reference);
		return t ? eval_expr(ev, t, level, depth + 1) : state_unknown();
	}
	case ACT_CA_AEX:
	case ACT_CT_CTDBY:
	case ACT_EL_EXT:
		return s;	/* Not visible */
	default:
		return state_unknown();
	}
}

/* The constraints of a type or component, the inherited ones included */
static pdv_state_t
eval_expr(eval_t *ev, asn1p_expr_t *expr, enum level level, int depth) {
	pdv_state_t s;
	asn1p_expr_t *parent;

	if(depth > 32) return state_unknown();
	if(expr->combined_constraints)
		return eval(ev, expr->combined_constraints, level, depth);
	s = eval(ev, expr->constraints, level, depth);
	if(expr->expr_type == A1TC_REFERENCE && expr->reference) {
		parent = asn1f_lookup_symbol_ex(ev->arg->asn, ev->arg->ns,
						expr, expr->reference);
		if(parent && parent != expr)
			s = meet(s, eval_expr(ev, parent, level, depth + 1));
	}
	return s;
}

static int
is_predefined(const pdv_state_t *s) {
	return s->unknown || s->alts == ID_FIXED
		|| ((s->alts & ID_SYNTAXES) && is_single(s));
}

static int
is_pdv(asn1p_expr_type_e t) {
	return t == ASN_BASIC_EMBEDDED_PDV || t == ASN_BASIC_CHARACTER_STRING;
}

/*
 * The component of the name, or the first one; the members of a [[ ]] group
 * are components of the type around it.
 */
static asn1p_expr_t *
component_of(asn1p_expr_t *type, const char *name) {
	asn1p_expr_t *m, *in;

	TQ_FOR(m, &(type->members), next) {
		if(m->expr_type == A1TC_EXTENSIBLE) continue;
		if(!name || (m->Identifier && !strcmp(m->Identifier, name)))
			return m;
		if(!m->Identifier && m->expr_type == ASN_CONSTR_SEQUENCE) {
			in = component_of(m, name);
			if(in) return in;
		}
	}
	return NULL;
}

/*
 * The inner constraints of an outer type, which reach a component of one of
 * the two types.
 */
static asn1p_expr_type_e
walk_components(eval_t *ev, asn1p_expr_t *term,
		const asn1p_constraint_t *ct, int depth) {
	asn1p_expr_type_e found;
	asn1p_expr_t *m, *mt;
	unsigned int i, n;

	if(!ct || depth > 16) return A1TC_INVALID;

	if(ct->type == ACT_CT_WCOMPS || ct->type == ACT_CT_WCOMP) {
		n = ct->type == ACT_CT_WCOMP ? 1 : ct->el_count;
		for(i = 0; i < n && i < ct->el_count; i++) {
			const asn1p_constraint_t *nc = ct->elements[i];
			const asn1p_constraint_t *value = nc;
			const char *name = NULL;

			if(ct->type == ACT_CT_WCOMPS) {
				name = component_name(nc);
				if(!name || nc->el_count != 1) continue;
				value = nc->elements[0];
			}
			m = component_of(term, name);
			if(!m) continue;
			mt = asn1f_find_terminal_type_ex(ev->arg->asn,
							 ev->arg->ns, m);
			if(!mt) continue;
			if(is_pdv(mt->expr_type)) {
				pdv_state_t s = meet(
					eval_expr(ev, m, L_TYPE, 0),
					eval(ev, value, L_TYPE, 0));
				if(is_predefined(&s)) return mt->expr_type;
			} else {
				found = walk_components(ev, mt, value,
							depth + 1);
				if(found != A1TC_INVALID) return found;
			}
		}
		return A1TC_INVALID;
	}

	if(ct->type == ACT_CT_SIZE || ct->type == ACT_CT_FROM
	   || ct->type == ACT_CA_AEX)
		return A1TC_INVALID;
	n = ct->type == ACT_CA_EXC && ct->el_count ? 1 : ct->el_count;
	for(i = 0; i < n; i++) {
		found = walk_components(ev, term, ct->elements[i], depth + 1);
		if(found != A1TC_INVALID) return found;
	}
	return A1TC_INVALID;
}

asn1p_expr_type_e
asn1c_predefined_identification(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_expr_t *term = expr;
	eval_t ev;

	if(!(arg->flags & (A1C_GEN_PER | A1C_GEN_OER))) return A1TC_INVALID;
	if(expr->meta_type != AMT_TYPE && expr->meta_type != AMT_TYPEREF
	   && expr->meta_type != AMT_VALUESET)
		return A1TC_INVALID;
	if(expr->expr_type == A1TC_REFERENCE)
		term = asn1f_find_terminal_type_ex(arg->asn, arg->ns, expr);
	if(!term) return A1TC_INVALID;

	ev.arg = arg;
	ev.oer = !(arg->flags & A1C_GEN_PER);

	if(is_pdv(term->expr_type)) {
		pdv_state_t s = eval_expr(&ev, expr, L_TYPE, 0);
		return is_predefined(&s) ? term->expr_type : A1TC_INVALID;
	}
	if(!(term->expr_type & ASN_CONSTR_MASK)) return A1TC_INVALID;
	return walk_components(&ev, term,
			       expr->combined_constraints
				       ? expr->combined_constraints
				       : expr->constraints,
			       0);
}

int
asn1c_refuse_predefined(arg_t *arg, asn1p_expr_t *expr, const char *name,
			int line) {
	asn1p_expr_type_e etype = asn1c_predefined_identification(arg, expr);

	if(etype == A1TC_INVALID) return 0;
	FATAL("%s with a predefined identification (X.691 %s, X.696 %s) is not "
	      "supported in PER and OER: \"%s\" at line %d (BER, XER and JER do "
	      "not change: -no-gen-PER -no-gen-OER)",
	      ASN_EXPR_TYPE2STR(etype),
	      etype == ASN_BASIC_EMBEDDED_PDV ? "28.1" : "31.1",
	      etype == ASN_BASIC_EMBEDDED_PDV ? "25.1" : "28.1",
	      name ? name : "?", line);
	return -1;
}
