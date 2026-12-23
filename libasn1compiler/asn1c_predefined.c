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
 *
 * The case can be generated when identification can be nothing but fixed, or
 * nothing but syntaxes with the values of abstract and transfer known.  The
 * values are resolved where their constraint is written (value references
 * of another module), so the types of a reference chain are evaluated one by
 * one.  Anything which cannot be decided is refused.
 */
#include "asn1c_internal.h"
#include "asn1c_predefined.h"
#include "asn1c_C.h"
#include "asn1c_misc.h"
#include <asn1fix_export.h>

#define	ID_SYNTAXES	(1 << 0)
#define	ID_FIXED	(1 << 5)
#define	ID_ALL		0x3f

static const char *const alternatives[] = {
	"syntaxes", "syntax", "presentation-context-id",
	"context-negotiation", "transfer-syntax", "fixed" };

/*
 * A field is NULL (not a single value), ANY_VALUE (one value which cannot be
 * compared) or the arcs of the value, "1.2.3".
 */
static const char ANY_VALUE[] = "";

typedef struct {
	unsigned alts;		/* Alternatives which identification may be */
	const char *whole;	/* syntaxes is fixed to one value */
	const char *abstract;
	const char *transfer;
	int unknown;		/* Cannot be decided */
	int extensible;		/* Predefined only in an extension root */
} pdv_state_t;

enum level { L_TYPE, L_IDENTIFICATION, L_SYNTAXES, L_OID };

typedef struct {
	arg_t *arg;
	int oer;		/* Only OER: X.696 8.2.2 g */
	asn1p_expr_t *ctx;	/* Where the constraint is written */
} eval_t;

/*
 * (serial): another constraint is applied after this one, which removes its
 * extensibility (X.680 50.8).
 */
static pdv_state_t eval(eval_t *, const asn1p_constraint_t *, enum level,
			int serial, int depth);
static pdv_state_t eval_expr(eval_t *, asn1p_expr_t *, enum level, int serial,
			     int depth);

static pdv_state_t
state_any(void) {
	pdv_state_t s = { ID_ALL, NULL, NULL, NULL, 0, 0 };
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

static const char *
meet_field(const char *a, const char *b, int *unknown) {
	if(!a) return b;
	if(!b) return a;
	if(a == ANY_VALUE || b == ANY_VALUE) return ANY_VALUE;
	if(strcmp(a, b)) *unknown = 1;	/* No value at all */
	return a;
}

static pdv_state_t
meet(pdv_state_t a, pdv_state_t b) {
	a.alts &= b.alts;
	if(!a.whole) a.whole = b.whole;
	a.unknown |= b.unknown;
	a.extensible |= b.extensible;
	a.abstract = meet_field(a.abstract, b.abstract, &a.unknown);
	a.transfer = meet_field(a.transfer, b.transfer, &a.unknown);
	return a;
}

static const char *
join_field(const char *a, const char *b, int *unknown) {
	if(!a || !b) return NULL;
	if(a != ANY_VALUE && b != ANY_VALUE)
		return strcmp(a, b) ? NULL : a;
	*unknown = 1;	/* May or may not be the same value */
	return ANY_VALUE;
}

static pdv_state_t
join(pdv_state_t a, pdv_state_t b) {
	pdv_state_t r = a;

	r.alts = a.alts | b.alts;
	r.unknown = a.unknown | b.unknown;
	r.extensible = a.extensible | b.extensible;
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
						 0, depth + 1));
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
				pdv_state_t v = eval(ev, value, L_SYNTAXES, 0,
						     depth + 1);
				s.whole = v.whole;
				s.abstract = v.abstract;
				s.transfer = v.transfer;
				s.unknown |= v.unknown;
				s.extensible |= v.extensible;
			}
			break;
		case L_SYNTAXES:
			if(value) {
				pdv_state_t v = eval(ev, value, L_OID, 0,
						     depth + 1);
				s.unknown |= v.unknown;
				s.extensible |= v.extensible;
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

/*
 * The arcs of an OBJECT IDENTIFIER value written at (ctx), as "1.2.3".
 * Returns ANY_VALUE if they cannot be found.
 */
static const char *
oid_text(eval_t *ev, asn1p_expr_t *ctx, const asn1p_value_t *v) {
	uint32_t *arcs = NULL;
	size_t n = 0, i, len = 0;
	char *text;

	if(v->type == ATV_UNPARSED && v->unparsed_module
	   && v->unparsed_module != ctx->module)
		return ANY_VALUE;
	if(asn1c_oid_arcs_of(ev->arg, ctx, v, &arcs, &n))
		return ANY_VALUE;
	text = malloc(n * 11 + 1);
	assert(text);
	text[0] = '\0';
	for(i = 0; i < n; i++)
		len += snprintf(text + len, 12, i ? ".%" PRIu32 : "%" PRIu32,
				arcs[i]);
	free(arcs);
	return text;
}

/*
 * The next "name value" of the list (*p .. end) of a SEQUENCE value.
 * Returns 0 if there is none or the text is not understood.
 */
static int
next_component(const char **p, const char *end, char *name, size_t name_size,
	       const char **value, size_t *value_len) {
	const char *s = *p;
	size_t n = 0;
	int depth = 0;

	while(s < end && isspace((unsigned char)*s)) s++;
	while(s < end && (isalnum((unsigned char)*s) || *s == '-')
	      && n + 1 < name_size)
		name[n++] = *s++;
	name[n] = '\0';
	while(s < end && isspace((unsigned char)*s)) s++;
	*value = s;
	while(s < end && (depth || *s != ',')) {
		if(*s == '{') depth++;
		else if(*s == '}') depth--;
		s++;
	}
	*p = s < end ? s + 1 : s;
	while(s > *value && isspace((unsigned char)s[-1])) s--;
	*value_len = s - *value;
	return n > 0 && *value_len > 0 && depth == 0;
}

/*
 * The values of abstract and transfer in a value of syntaxes written at
 * (ctx).  Returns 0 if they cannot be found.
 */
static int
syntaxes_value(eval_t *ev, asn1p_expr_t *ctx, const asn1p_value_t *v,
	       pdv_state_t *s, int depth) {
	const char *p, *end;

	if(!v || depth > 8) return 0;
	if(v->type == ATV_REFERENCED) {
		asn1p_expr_t *f = WITH_MODULE_NAMESPACE(ctx->module, ns,
			asn1f_lookup_symbol_ex(ev->arg->asn, ns, ctx,
					       v->value.reference));
		if(!f || f->meta_type != AMT_VALUE) return 0;
		return syntaxes_value(ev, f, f->value, s, depth + 1);
	}
	if(v->type != ATV_UNPARSED || !v->value.string.buf
	   || (v->unparsed_module && v->unparsed_module != ctx->module))
		return 0;
	p = (const char *)v->value.string.buf;
	end = p + strlen(p);
	if(strstr(p, "--") || strstr(p, "/*")) return 0;
	while(p < end && isspace((unsigned char)*p)) p++;
	while(end > p && isspace((unsigned char)end[-1])) end--;
	if(end - p < 2 || *p != '{' || end[-1] != '}') return 0;
	p++;
	end--;
	while(p < end) {
		char name[16];
		const char *text;
		size_t len;
		asn1p_value_t part;
		asn1p_ref_t *ref = NULL;
		char *copy;
		const char *arcs;

		if(!next_component(&p, end, name, sizeof(name), &text, &len))
			return 0;
		copy = malloc(len + 1);
		assert(copy);
		memcpy(copy, text, len);
		copy[len] = '\0';
		memset(&part, 0, sizeof(part));
		if(copy[0] == '{') {
			part.type = ATV_UNPARSED;
			part.value.string.buf = (uint8_t *)copy;
			part.value.string.size = len;
		} else if(islower((unsigned char)copy[0])
			  && !copy[strspn(copy, "abcdefghijklmnopqrstuvwxyz"
				"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-")]) {
			ref = asn1p_ref_new(0, ctx->module);
			assert(ref);
			asn1p_ref_add_component(ref, copy, RLT_lowercase);
			part.type = ATV_REFERENCED;
			part.value.reference = ref;
		} else {
			free(copy);
			return 0;
		}
		arcs = oid_text(ev, ctx, &part);
		if(ref) asn1p_ref_free(ref);
		free(copy);
		if(!strcmp(name, "abstract")) s->abstract = arcs;
		else if(!strcmp(name, "transfer")) s->transfer = arcs;
		else return 0;
	}
	return s->abstract && s->transfer
		&& s->abstract != ANY_VALUE && s->transfer != ANY_VALUE;
}

/* A single value: of identification, of syntaxes or of an identifier */
static pdv_state_t
eval_value(eval_t *ev, const asn1p_value_t *v, enum level level) {
	pdv_state_t s = state_any();

	if(!v) return state_unknown();
	switch(level) {
	case L_TYPE:
		break;		/* Not an inner type constraint */
	case L_IDENTIFICATION: {
		int alt;
		if(v->type != ATV_CHOICE_IDENTIFIER) return state_unknown();
		alt = alternative_of(v->value.choice_identifier.identifier);
		if(alt < 0) return state_unknown();
		s.alts = 1u << alt;
		if(alt == 0
		   && !syntaxes_value(ev, ev->ctx,
				v->value.choice_identifier.value, &s, 0)) {
			s.abstract = s.transfer = NULL;
			s.whole = ANY_VALUE;
		}
		break;
	}
	case L_SYNTAXES:
		if(!syntaxes_value(ev, ev->ctx, v, &s, 0)) {
			s.abstract = s.transfer = NULL;
			s.whole = ANY_VALUE;
		}
		break;
	case L_OID:
		s.whole = oid_text(ev, ev->ctx, v);
		break;
	}
	return s;
}

static pdv_state_t
eval(eval_t *ev, const asn1p_constraint_t *ct, enum level level, int serial,
     int depth) {
	pdv_state_t s = state_any();
	unsigned int i;

	if(!ct) return s;
	if(depth > 32) return state_unknown();

	switch(ct->type) {
	case ACT_CA_SET:	/* Constraints applied one after another */
		for(i = 0; i < ct->el_count; i++)
			s = meet(s, eval(ev, ct->elements[i], level,
					 serial || i + 1 < ct->el_count,
					 depth + 1));
		return s;
	case ACT_CA_CRC:
	case ACT_CA_INT:
		for(i = 0; i < ct->el_count; i++)
			s = meet(s, eval(ev, ct->elements[i], level, serial,
					 depth + 1));
		return s;
	case ACT_CA_CSV: {
		int extensible = 0;
		/* The extension root; X.696 8.2.2 g: not OER-visible */
		for(i = 0; i < ct->el_count; i++) {
			if(ct->elements[i]->type != ACT_EL_EXT) continue;
			if(!serial) {
				if(ev->oer || i == 0) return state_any();
				extensible = 1;
			}
			break;
		}
		for(i = 0; i < ct->el_count; i++) {
			if(ct->elements[i]->type == ACT_EL_EXT) break;
			s = meet(s, eval(ev, ct->elements[i], level, serial,
					 depth + 1));
		}
		s.extensible |= extensible;
		return s;
	}
	case ACT_CA_UNI:
		for(i = 0, s.alts = 0; i < ct->el_count; i++) {
			if(ct->elements[i]->type == ACT_EL_EXT) break;
			s = join(s, eval(ev, ct->elements[i], level, serial,
					 depth + 1));
		}
		return i ? s : state_any();
	case ACT_CA_EXC:
		return ct->el_count
			? eval(ev, ct->elements[0], level, serial, depth + 1)
			: s;
	case ACT_CT_WCOMPS:
		return eval_components(ev, ct, level, depth);
	case ACT_EL_VALUE:
		return eval_value(ev, ct->value, level);
	case ACT_EL_TYPE: {
		/* A contained subtype which the fixer did not expand */
		asn1p_expr_t *t = NULL;
		if(ct->containedSubtype
		   && ct->containedSubtype->type == ATV_REFERENCED)
			t = WITH_MODULE_NAMESPACE(ev->ctx->module, ns,
				asn1f_lookup_symbol_ex(ev->arg->asn, ns,
					ev->ctx,
					ct->containedSubtype->value.reference));
		return t ? eval_expr(ev, t, level, serial, depth + 1)
			 : state_unknown();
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
eval_expr(eval_t *ev, asn1p_expr_t *expr, enum level level, int serial,
	  int depth) {
	asn1p_expr_t *saved = ev->ctx;
	asn1p_expr_t *parent;
	pdv_state_t s;

	if(depth > 32) return state_unknown();
	ev->ctx = expr;
	s = eval(ev, expr->constraints, level, serial, depth);
	if(expr->expr_type == A1TC_REFERENCE && expr->reference) {
		parent = WITH_MODULE_NAMESPACE(expr->module, ns,
			asn1f_lookup_symbol_ex(ev->arg->asn, ns, expr,
					       expr->reference));
		if(!parent)
			s.unknown = 1;
		else if(parent != expr)
			s = meet(s, eval_expr(ev, parent, level,
				serial || expr->constraints, depth + 1));
	}
	ev->ctx = saved;
	return s;
}

static int
is_predefined(const pdv_state_t *s) {
	return s->unknown || s->alts == ID_FIXED
		|| ((s->alts & ID_SYNTAXES) && is_single(s));
}

/*
 * The predefined case which has code: identification can be one alternative
 * alone and its value is known.  A partial constraint of syntaxes to one
 * value leaves the other alternatives, which could not be sent.
 */
static unsigned
fixed_identification(const pdv_state_t *s) {
	if(s->unknown || s->extensible) return 0;
	if(s->alts == ID_FIXED) return 6;
	if(s->alts == ID_SYNTAXES && !s->whole && s->abstract && s->transfer
	   && s->abstract != ANY_VALUE && s->transfer != ANY_VALUE)
		return 1;
	return 0;
}

/* The constraints of a type or component of one of the two types */
static pdv_state_t
type_state(eval_t *ev, asn1p_expr_t *expr) {
	pdv_state_t s = eval_expr(ev, expr, L_TYPE, 0, 0);

	/* A constraint which the reference chain does not show */
	if(expr->combined_constraints && !is_predefined(&s)) {
		pdv_state_t c;
		ev->ctx = expr;
		c = eval(ev, expr->combined_constraints, L_TYPE, 0, 0);
		if(is_predefined(&c) && !c.unknown) s.unknown = 1;
	}
	return s;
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
walk_components(eval_t *ev, asn1p_expr_t *owner, asn1p_expr_t *term,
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
				pdv_state_t own = type_state(ev, m);
				pdv_state_t outer, s;
				ev->ctx = owner;
				outer = eval(ev, value, L_TYPE, 0, 0);
				s = meet(own, outer);
				/* A component which is predefined by its own
				 * constraint, not changed from outside */
				if(is_predefined(&s)
				   && (!fixed_identification(&own)
				       || outer.alts != ID_ALL || outer.unknown
				       || outer.whole || outer.abstract
				       || outer.transfer || outer.extensible))
					return mt->expr_type;
			} else {
				found = walk_components(ev, owner, mt, value,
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
		found = walk_components(ev, owner, term, ct->elements[i],
					depth + 1);
		if(found != A1TC_INVALID) return found;
	}
	return A1TC_INVALID;
}

asn1p_expr_type_e
asn1c_predefined_identification(arg_t *arg, asn1p_expr_t *expr,
				asn1c_predefined_t *info) {
	asn1p_expr_t *term = expr;
	eval_t ev;

	memset(info, 0, sizeof(*info));
	if(!(arg->flags & (A1C_GEN_PER | A1C_GEN_OER))) return A1TC_INVALID;
	if(expr->meta_type != AMT_TYPE && expr->meta_type != AMT_TYPEREF
	   && expr->meta_type != AMT_VALUESET)
		return A1TC_INVALID;
	if(expr->expr_type == A1TC_REFERENCE)
		term = WITH_MODULE_NAMESPACE(expr->module, ns,
			asn1f_find_terminal_type_ex(arg->asn, ns, expr));
	if(!term) return A1TC_INVALID;

	ev.arg = arg;
	ev.oer = !(arg->flags & A1C_GEN_PER);
	ev.ctx = expr;

	if(is_pdv(term->expr_type)) {
		pdv_state_t s = type_state(&ev, expr);
		if(!is_predefined(&s)) return A1TC_INVALID;
		info->identification = fixed_identification(&s);
		if(info->identification == 1) {
			info->abstract = s.abstract;
			info->transfer = s.transfer;
		}
		return term->expr_type;
	}
	if(!(term->expr_type & ASN_CONSTR_MASK)) return A1TC_INVALID;
	return walk_components(&ev, expr, term,
			       expr->combined_constraints
				       ? expr->combined_constraints
				       : expr->constraints,
			       0);
}

int
asn1c_refuse_predefined(arg_t *arg, asn1p_expr_t *expr, const char *name,
			int line) {
	asn1c_predefined_t info;
	asn1p_expr_type_e etype =
		asn1c_predefined_identification(arg, expr, &info);

	if(etype == A1TC_INVALID || info.identification) return 0;
	FATAL("%s with a predefined identification (X.691 %s, X.696 %s) is not "
	      "supported in PER and OER: \"%s\" at line %d (BER, XER and JER do "
	      "not change: -no-gen-PER -no-gen-OER)",
	      ASN_EXPR_TYPE2STR(etype),
	      etype == ASN_BASIC_EMBEDDED_PDV ? "28.1" : "31.1",
	      etype == ASN_BASIC_EMBEDDED_PDV ? "25.1" : "28.1",
	      name ? name : "?", line);
	return -1;
}
