#include "asn1fix_internal.h"
#include "asn1fix_cws.h"
#include "asn1fix_retrieve.h"
#include <asn1print.h>
#include "asn1fix_crange.h"
#include "asn1fix_objfield.h"

/*
 * How deep the specializations of one parameterized type may nest: one made
 * while fixing another one of the same type is nested in it. A definition
 * whose specializations nest without end, each with different parameters
 * (T{X} ::= SEQUENCE { b T{SEQUENCE OF X} OPTIONAL }), would otherwise make
 * new ones forever.
 */
#define	ASN1F_MAX_SPEC_NESTING	64

/*
 * An actual parameter which holds the one before it, "P{{V, ...}}" in the body
 * of P (not allowed in a recursion, X.683 8.7), about doubles at each nesting
 * and takes all memory long before the limit above.  Both bounds have to be
 * passed: the parts of the actual parameters and the nesting.  So many parts
 * are enough from the second nesting on: with a large set, or a ring of many
 * templates, memory runs out long before the nesting bound.
 */
#define	ASN1F_MAX_SPEC_ACTUAL	20000
#define	ASN1F_SPEC_ACTUAL_NESTING	8
#define	ASN1F_HUGE_SPEC_ACTUAL	100000

/* The dummies which a type written there may name, and what was handed */
struct note_scope {
	const asn1p_paramlist_t *params;
	const asn1p_expr_t *actuals;        /* the ActualParameterList */
	const struct note_scope *outer;     /* where the actuals are written */
};

#define	ASN1F_NOTE_SCOPES	64	/* instances followed at one time */

typedef struct resolver_arg {
	asn1p_expr_t	  *(*resolver)(asn1p_expr_t *, void *arg);
	arg_t		  *arg;
	asn1p_expr_t	  *original_expr;
	asn1p_paramlist_t *lhs_params;
	asn1p_expr_t	  *rhs_pspecs;
	char		  *resolved_name;
	int           target_governed;    /* the last target's parameter has a governor */
	int           bind_braced_values;
	/* References of the template which are identifiers (X.683 8.4) */
	const asn1p_ref_t **identifiers;
	size_t        identifiers_count;
	/* the same for names in braced actual parameters */
	struct note_braced {
		const asn1p_value_t *value;
		const char *name;
	}            *braced_identifiers;
	size_t        braced_identifiers_count;
	struct note_scope scopes[ASN1F_NOTE_SCOPES];
	size_t        scopes_count;
	/* bind_braced() binds types too, not in the body of an object only */
	int           name_types;
} resolver_arg_t;

static asn1p_expr_t *resolve_expr(asn1p_expr_t *, void *resolver_arg);
static asn1f_tag_ref_f substitute_tag_number;
static int note_identifiers(resolver_arg_t *rarg, asn1p_expr_t *expr);
static int is_identifier_reference(const resolver_arg_t *rarg,
                                   const asn1p_ref_t *ref);
static void unheard(int severity, const char *fmt, ...);
static int bind_set_values(asn1p_constraint_t *ct, asn1p_expr_t *bindings);
static asn1p_expr_t *note_template(resolver_arg_t *rarg,
		asn1p_module_t *mod, const asn1p_ref_t *ref);
static int bake_set_actuals(arg_t *arg, asn1p_module_t *mod,
		asn1p_value_t *v, asn1p_expr_t *tmpl);
static asn1p_expr_t *find_param_template(arg_t *arg, const char *name);
static int compare_specializations(arg_t *arg, const asn1p_expr_t *a,
                                   const asn1p_expr_t *b);
static asn1p_expr_t *find_target_specialization_byvalueset(resolver_arg_t *rarg, asn1p_constraint_t *ct);
static asn1p_expr_t *find_target_specialization_byref(resolver_arg_t *rarg, asn1p_ref_t *ref);
static asn1p_expr_t *find_target_specialization_bystr(resolver_arg_t *rarg, char *str);

static int
ident_in_text(const char *text, size_t len, const char *ident) {
	size_t ilen = ident ? strlen(ident) : 0;
	size_t i;
	if(!text || !ilen || len < ilen) return 0;
	for(i = 0; i + ilen <= len; i++) {
		if(memcmp(text + i, ident, ilen) != 0) continue;
		if(i > 0 && (isalnum((unsigned char)text[i - 1]) || text[i - 1] == '-'))
			continue;
		if(i + ilen < len && (isalnum((unsigned char)text[i + ilen]) || text[i + ilen] == '-'))
			continue;
		return 1;
	}
	return 0;
}

/*
 * Put the bound values in the place of their names in the element sets of ct,
 * the braced value set or object set read from text.  -1 on no memory.
 */
static int bind_set_values(asn1p_constraint_t *ct, asn1p_expr_t *bindings);
static int bind_pspec_values(asn1p_expr_t *pspecs, asn1p_expr_t *bindings);
static int expand_set_instances(arg_t *arg, asn1p_module_t *mod,
		asn1p_constraint_t *ct);

/* The bound value that the reference names, or NULL */
static const asn1p_value_t *
bound_value(const asn1p_value_t *v, asn1p_expr_t *bindings) {
	asn1p_expr_t *b;
	if(!v || v->type != ATV_REFERENCED || v->value.reference->comp_count != 1)
		return NULL;
	TQ_FOR(b, &(bindings->members), next) {
		if(b->Identifier && b->value
		   && !strcmp(b->Identifier,
			      v->value.reference->components[0].name))
			return b->value;
	}
	return NULL;
}

/* The same in the actual parameters of an instance "PS { a }" */
static int
bind_pspec_values(asn1p_expr_t *pspecs, asn1p_expr_t *bindings) {
	asn1p_expr_t *ap;
	TQ_FOR(ap, &(pspecs->members), next) {
		const asn1p_value_t *bv = ap->meta_type == AMT_VALUE
			? bound_value(ap->value, bindings) : NULL;
		if(bv) {
			asn1p_value_t *copy = asn1p_value_clone(
				(asn1p_value_t *)(uintptr_t)bv);
			if(!copy) return -1;
			asn1p_value_free(ap->value);
			ap->value = copy;
		}
		if(ap->rhs_pspecs && bind_pspec_values(ap->rhs_pspecs, bindings))
			return -1;
		if(ap->constraints && bind_set_values(ap->constraints, bindings))
			return -1;
		/* "p{{o}}": bound when the braces are parsed */
		if(ap->meta_type == AMT_VALUE && ap->value
		   && ap->value->type == ATV_UNPARSED
		   && !ap->value->charlist_actuals) {
			ap->value->charlist_actuals =
				asn1p_expr_clone(bindings, 0);
			if(!ap->value->charlist_actuals) return -1;
		}
		/* "p{q{n}}" */
		if(ap->meta_type == AMT_VALUE && ap->value && ap->value->pspecs
		   && bind_pspec_values(ap->value->pspecs, bindings))
			return -1;
	}
	return 0;
}

static int
bind_set_values(asn1p_constraint_t *ct, asn1p_expr_t *bindings) {
	asn1p_value_t **values[3];
	unsigned int i;

	if(!ct) return 0;
	if(ct->type == ACT_EL_TYPE && ct->containedSubtype
	   && ct->containedSubtype->type == ATV_TYPE
	   && ct->containedSubtype->value.v_type->rhs_pspecs
	   && bind_pspec_values(ct->containedSubtype->value.v_type->rhs_pspecs,
				bindings))
		return -1;
	values[0] = &ct->value;
	values[1] = &ct->range_start;
	values[2] = &ct->range_stop;
	for(i = 0; i < 3; i++) {
		asn1p_value_t *v = *values[i], *copy;
		const asn1p_value_t *bv = bound_value(v, bindings);

		/* "{po{n}}": the actuals of a parameterized object
		 * (X.683 8.4, 9.7) */
		if(v && v->pspecs && bind_pspec_values(v->pspecs, bindings))
			return -1;
		if(!bv) continue;
		copy = asn1p_value_clone((asn1p_value_t *)(uintptr_t)bv);
		if(!copy) return -1;
		asn1p_value_free(v);
		*values[i] = copy;
	}
	for(i = 0; i < ct->el_count; i++)
		if(bind_set_values(ct->elements[i], bindings)) return -1;
	return 0;
}

static int
is_braced_identifier(const resolver_arg_t *rarg, const asn1p_value_t *v,
		const char *name) {
	size_t k;
	for(k = 0; k < rarg->braced_identifiers_count; k++)
		if(rarg->braced_identifiers[k].value == v
		   && !strcmp(rarg->braced_identifiers[k].name, name))
			return 1;
	return 0;
}


/* Whether two written objects are the same: then they get one name */
static int
same_object_text(const asn1p_value_t *a, const asn1p_value_t *b) {
	if(a->type != b->type) return 0;
	if(a->type == ATV_UNPARSED)
		return a->unparsed_module == b->unparsed_module
		    && a->value.string.size == b->value.string.size
		    && !memcmp(a->value.string.buf, b->value.string.buf,
				a->value.string.size);
	if(a->type != ATV_REFERENCED) return 0;
	if(a->value.reference->module != b->value.reference->module
	   || asn1p_ref_compare(a->value.reference, b->value.reference))
		return 0;
	if(!a->pspecs || !b->pspecs) return a->pspecs == b->pspecs;
	return !asn1p_expr_compare(a->pspecs, b->pspecs);
}

/*
 * A name in arg->mod for the object "value", which is written in
 * value_module, for a place which needs a name: a field is taken of it
 * (X.681 15.1, X.683 8.3).  It means what it means where it is written
 * (X.683 9.8).  Takes "value"; returns the name, to be freed.
 */
static char *
name_object(arg_t *arg, const asn1p_ref_t *governor,
		asn1p_module_t *governor_module,
		asn1p_value_t *value, asn1p_module_t *value_module) {
	int line = arg->expr ? arg->expr->_lineno : 0;
	asn1p_expr_t *obj = asn1p_expr_new(line, arg->mod);
	asn1p_expr_t *ref;
	asn1p_expr_t *old;

	if(!obj || !value) goto failed;
	obj->meta_type = AMT_VALUE;
	obj->expr_type = A1TC_REFERENCE;
	obj->module = arg->mod;
	obj->reference = asn1p_ref_clone((asn1p_ref_t *)(uintptr_t)governor);
	if(!obj->reference) goto failed;
	obj->reference->module = governor_module;
	if(value->type == ATV_UNPARSED) {
		if(!value->unparsed_module)
			value->unparsed_module = value_module;
	} else if(value->type == ATV_REFERENCED
		  && !value->value.reference->module) {
		value->value.reference->module = value_module;
	}
	obj->value = value;
	value = NULL;
	obj->_mark |= TM_MADE_ACTUAL;	/* not written by -E */
	TQ_FOR(old, &arg->mod->members, next) {
		if(old->_actual && old->meta_type == AMT_VALUE && old->value
		   && old->reference
		   && old->reference->module == governor_module
		   && !asn1p_ref_compare(old->reference, obj->reference)
		   && same_object_text(old->value, obj->value)) {
			asn1p_expr_free(obj);
			return strdup(old->Identifier);
		}
	}
	ref = asn1f_reference_actual(obj, line);
	if(!ref) goto failed;
	asn1p_expr_free(ref);
	return strdup(obj->Identifier);
failed:
	asn1p_value_free(value);
	asn1p_expr_free(obj);
	return NULL;
}

/* The same for the braces of an object, as text */
char *
asn1f_name_braced_object(arg_t *arg, const asn1p_ref_t *governor,
		asn1p_module_t *governor_module, const char *text) {
	asn1p_value_t *v = asn1p_value_frombuf((char *)(uintptr_t)text,
		strlen(text), 1);
	if(v) v->type = ATV_UNPARSED;
	return name_object(arg, governor, governor_module, v, arg->mod);
}

/* Whether b[at] is in the braces of actual parameters, "S{ ... }" */
static int
in_actual_parameters(const char *b, size_t at) {
	int depth = 0;
	while(at--) {
		if(b[at] == '}') {
			depth++;
		} else if(b[at] == '{' && !depth--) {
			while(at && isspace((unsigned char)b[at - 1])) at--;
			return at && (isalnum((unsigned char)b[at - 1]));
		}
	}
	return 0;
}

/*
 * In the braces "v" of the body, write "name" where the dummy object "dummy"
 * stands: before ".&field" and, as an object of its own, everywhere if
 * "whole" is 2, or as an actual parameter if it is 1.
 * -1 on no memory, 1 if it was written.  With no name, 1 if it would be.
 */
static int
write_object_name(asn1p_value_t *v, const char *dummy, const char *name,
		int whole) {
	const char *b = (const char *)v->value.string.buf;
	size_t n = v->value.string.size, len = strlen(dummy);
	size_t nlen = name ? strlen(name) : 0;
	size_t i, out_len = 0, hits = 0;
	char *out = malloc(n * (nlen + 1) + 1);
	int quoted = 0;

	if(!out) return -1;
	for(i = 0; i < n; ) {
		if(b[i] == '"') quoted = !quoted;
		if(!quoted && i + len <= n && !memcmp(b + i, dummy, len)
		   && (!i || (!isalnum((unsigned char)b[i - 1])
			      && b[i - 1] != '-' && b[i - 1] != '&'
			      && b[i - 1] != '.'))
		   && (i + len == n || (!isalnum((unsigned char)b[i + len])
					&& b[i + len] != '-'))) {
			size_t before = i, after = i + len;
			int field = after + 1 < n && b[after] == '.'
				&& b[after + 1] == '&';
			int alone = 0;
			if(whole) {
				while(before
				      && isspace((unsigned char)b[before - 1]))
					before--;
				while(after < n
				      && isspace((unsigned char)b[after]))
					after++;
				alone = (!before || strchr("{,|(", b[before - 1]))
					&& (after == n
					    || strchr("},|)", b[after]))
					&& (whole == 2
					    || in_actual_parameters(b, i));
			}
			if(field || alone) {
				if(nlen) memcpy(out + out_len, name, nlen);
				out_len += nlen;
				i += len;
				hits++;
				continue;
			}
		}
		out[out_len++] = b[i++];
	}
	out[out_len] = 0;
	if(!hits || !name) {
		free(out);
		return hits != 0;
	}
	free(v->value.string.buf);
	v->value.string.buf = (uint8_t *)out;
	v->value.string.size = out_len;
	return 1;
}

static asn1p_expr_t *note_lookup(resolver_arg_t *rarg, asn1p_module_t *mod,
		const asn1p_ref_t *ref);

/*
 * Whether the parameterized assignment being specialized is that of an
 * information object: its governor is a class, maybe a dummy one.
 */
static int
is_object_template(resolver_arg_t *rarg) {
	asn1p_expr_t *t = rarg->original_expr;
	int i;

	if(t->meta_type != AMT_VALUE || !t->reference) return 0;
	for(i = 0; t->reference->comp_count == 1
	    && i < rarg->lhs_params->params_count; i++)
		if(!strcmp(rarg->lhs_params->params[i].argument,
				t->reference->components[0].name))
			return 1;
	for(i = 0; t && i < 16; i++) {
		if(t->meta_type == AMT_OBJECTCLASS) return 1;
		t = t->reference
			? note_lookup(rarg, t->module, t->reference) : NULL;
	}
	return 0;
}

static int
has_literal(const asn1p_wsyntx_t *syntax, const char *name) {
	const struct asn1p_wsyntx_chunk_s *c;

	TQ_FOR(c, &syntax->chunks, next) {
		if(c->type == WC_LITERAL && !strcmp(c->content.token, name))
			return 1;
		if(c->type == WC_OPTIONALGROUP
		   && has_literal(c->content.syntax, name))
			return 1;
	}
	return 0;
}

/* Whether the text has "name." followed by "&": a field of the dummy */
static int
takes_field_of(const asn1p_value_t *v, const char *name) {
	const char *b = (const char *)v->value.string.buf;
	const char *e = b + v->value.string.size;
	size_t len = strlen(name);
	const char *p;

	for(p = b; p + len + 1 < e; p++)
		if(!memcmp(p, name, len) && p[len] == '.' && p[len + 1] == '&'
		   && (p == b || (!isalnum((unsigned char)p[-1])
				  && p[-1] != '-')))
			return 1;
	return 0;
}

/* Whether a JER instruction is written on the type */
static int
has_jer(const asn1p_expr_t *t) {
	for(int i = 0; i < A1J_KIND_COUNT; i++)
		if(t->jer_prefix.instructions[i]) return 1;
	return t->jer_base64 != 0;
}

/* The name alone, without actual parameters, constraints or a tag */
static const asn1p_ref_t *
plain_name(const asn1p_expr_t *t) {
	const asn1p_ref_t *r = t->reference;

	if(t->expr_type != A1TC_REFERENCE || !r || t->constraints
	   || t->rhs_pspecs || t->tag.tag_class != TC_NOCLASS
	   || TQ_FIRST(&t->members) || has_jer(t))
		return NULL;
	if(r->comp_count == 1) return r;
	return r->comp_count == 2 && r->components[1].name[0] != '&' ? r : NULL;
}

/*
 * The type or class of a set made of an actual parameter: the governor of the
 * dummy, or, where that is a dummy itself (X.683 8.3), its actual parameter.
 */
static int
set_governor(resolver_arg_t *rarg, asn1p_expr_t *set,
		const struct asn1p_param_s *pm) {
	asn1p_expr_t *actual = TQ_FIRST(&rarg->rhs_pspecs->members);
	asn1p_ref_t *gov = pm->governor;
	int i;

	set->expr_type = A1TC_REFERENCE;
	if(pm->governor_expr
	   && pm->governor_expr->expr_type != A1TC_REFERENCE) {
		set->expr_type = pm->governor_expr->expr_type;
		return 0;
	}
	if(!gov) return 0;
	for(i = 0; actual && i < rarg->lhs_params->params_count;
	    i++, actual = TQ_NEXT(actual, next)) {
		if(gov->comp_count != 1
		   || strcmp(rarg->lhs_params->params[i].argument,
				gov->components[0].name))
			continue;
		if(actual->meta_type != AMT_TYPEREF) {
			set->expr_type = actual->expr_type;
			return 0;
		}
		if(!actual->reference) return -1;
		set->reference = asn1p_ref_clone(actual->reference);
		if(!set->reference) return -1;
		set->reference->module = actual->module;
		return 0;
	}
	set->reference = asn1p_ref_clone(gov);
	if(!set->reference) return -1;
	set->reference->module = rarg->original_expr->module;
	return 0;
}

/*
 * The dummy reference of a type, a class, a set or an object in the body of
 * a parameterized object stands for the actual parameter (X.683 9.7), which
 * means what it means where it is written (9.8): the body gets a name for
 * it, that of the actual parameter itself where it is one, else that of an
 * assignment made of it in its module.  The binding keeps the name, or the
 * keyword of a built-in type.  Returns 0, or -1 on no memory.
 */
static int
name_binding(resolver_arg_t *rarg, asn1p_expr_t *binding, int k,
		asn1p_expr_t *actual) {
	arg_t *arg = rarg->arg;
	const struct asn1p_param_s *pm = &rarg->lhs_params->params[k];
	asn1p_module_t *mod = actual->module ? actual->module : arg->mod;
	const asn1p_ref_t *name = NULL;
	asn1p_expr_t *made = NULL;
	char *text = NULL;

	if(actual->meta_type == AMT_TYPEREF) {
		name = plain_name(actual);
	} else if(actual->meta_type == AMT_VALUESET && actual->constraints) {
		const asn1p_constraint_t *ct = actual->constraints;
		/* "{S1}" is the set S1 */
		if(ct->type == ACT_EL_TYPE && ct->containedSubtype
		   && ct->containedSubtype->type == ATV_TYPE)
			name = plain_name(ct->containedSubtype->value.v_type);
	} else if(actual->meta_type == AMT_TYPE && !actual->constraints
		  && !actual->rhs_pspecs && !TQ_FIRST(&actual->members)
		  && actual->tag.tag_class == TC_NOCLASS && !has_jer(actual)
		  && ASN_EXPR_TYPE2STR(actual->expr_type)) {
		text = ASN_EXPR_TYPE2STR(actual->expr_type);
	}

	if(name) {
		if(name->comp_count == 2) {
			mod = asn1f_lookup_module(arg,
				name->components[0].name, NULL);
			if(!mod) mod = actual->module;
		} else if(name->module) {
			mod = name->module;
		}
		text = name->components[name->comp_count - 1].name;
	} else if(!text) {
		if(actual->meta_type == AMT_TYPE
		   || actual->meta_type == AMT_TYPEREF) {
			made = asn1p_expr_clone_with_actuals(actual, 0);
		} else if(actual->meta_type == AMT_VALUESET) {
			/* a set: "Name Governor ::= { ... }" */
			made = asn1p_expr_new(actual->_lineno, mod);
			if(!made) return -1;
			made->meta_type = AMT_VALUESET;
			if(set_governor(rarg, made, pm)) goto failed;
			made->constraints
				= asn1p_constraint_clone(actual->constraints);
			if(!made->constraints) goto failed;
		} else if(actual->meta_type == AMT_VALUE && actual->value
			  && actual->value->type == ATV_UNPARSED
			  && pm->governor) {
			/* an object written in braces, whose field is taken */
			made = asn1p_expr_new(actual->_lineno, mod);
			if(!made) return -1;
			made->meta_type = AMT_VALUE;
			made->expr_type = A1TC_REFERENCE;
			made->reference = asn1p_ref_clone(pm->governor);
			made->value = asn1p_value_clone(actual->value);
			if(!made->reference || !made->value) goto failed;
			made->reference->module = rarg->original_expr->module;
		} else {
			return 0;
		}
		if(!made) return -1;
		made->module = mod;
		made->_mark |= TM_MADE_ACTUAL;
		asn1p_expr_t *ref = asn1f_reference_actual(made, made->_lineno);
		if(!ref) goto failed;
		text = made->Identifier;
		asn1p_expr_free(ref);
	}

	binding->meta_type = AMT_TYPEREF;
	binding->module = mod;
	/* a dummy of a type: its tags are explicit (name_text()) */
	binding->tag.tag_value = !pm->governor && !pm->governor_expr;
	binding->expr_type = !name && !made ? actual->expr_type
		: A1TC_REFERENCE;
	binding->value = asn1p_value_fromint(0);
	if(!binding->value) return -1;
	binding->value->type = ATV_STRING;
	binding->value->value.string.buf = (uint8_t *)strdup(text);
	if(!binding->value->value.string.buf) return -1;
	binding->value->value.string.size = (int)strlen(text);
	return 0;
failed:
	asn1p_expr_free(made);
	return -1;
}

/*
 * "TT{{ {ID x.&d} }}" in the body, "x" the dummy object of parameter i: the
 * instance has in the braces a name of the object given for "x", which is
 * itself where that is one of the module of the body.
 */
static int
dummy_object_in_text(resolver_arg_t *rarg, int i,
		const asn1p_expr_t *actual, asn1p_value_t *text) {
	const struct asn1p_param_s *pm = &rarg->lhs_params->params[i];
	const asn1p_value_t *v = actual->value;
	asn1p_module_t *module = rarg->original_expr->module;
	asn1p_expr_t *cls;
	char *name;
	arg_t in;
	int plain, whole, hops, ret;

	if(text->type != ATV_UNPARSED
	   || (v->type != ATV_UNPARSED && v->type != ATV_REFERENCED)
	   || !pm->governor)
		return 0;
	cls = note_lookup(rarg, module, pm->governor);
	for(hops = 0; cls && hops < 16 && cls->meta_type != AMT_OBJECTCLASS
	    && cls->expr_type == A1TC_REFERENCE && cls->reference
	    && !cls->lhs_params; hops++)
		cls = note_lookup(rarg, cls->module, cls->reference);
	errno = 0;
	if(!cls || cls->meta_type != AMT_OBJECTCLASS) return 0;
	plain = v->type == ATV_REFERENCED && !v->pspecs
		&& v->value.reference->comp_count == 1;
	/* whether the name is in the braces where it is to be written */
	whole = actual->module != module ? 2 : !plain;
	ret = write_object_name(text, pm->argument, NULL, whole);
	if(ret <= 0) return ret;
	/* the object is named, or made, where the actual is written */
	if(plain) {
		name = strdup(v->value.reference->components[0].name);
	} else {
		in = *rarg->arg;
		in.mod = actual->module;
		in.expr = rarg->original_expr;
		name = name_object(&in, pm->governor, module,
			asn1p_value_clone((asn1p_value_t *)(uintptr_t)v),
			actual->module);
	}
	if(name && actual->module != module) {
		/* that module need not export it (X.683 9.8) */
		const char *m = actual->module->ModuleName;
		size_t size = strlen(ASN1F_BODY_VALUE) + strlen(m)
			+ strlen(name) + 2;
		char *marked = malloc(size);
		if(marked)
			snprintf(marked, size, "%s%s.%s", ASN1F_BODY_VALUE,
				m, name);
		free(name);
		name = marked;
	}
	if(!name) return -1;
	ret = write_object_name(text, pm->argument, name, whole);
	free(name);
	return ret < 0 ? -1 : 0;
}

/* Keep the text of a braced value and capture the actual parameters it
 * names, in their source modules. */
static asn1p_expr_t *
bind_braced(resolver_arg_t *rarg, asn1p_value_t *v) {
	asn1p_expr_t *result = NULL;
	asn1p_expr_t *actual = TQ_FIRST(&rarg->rhs_pspecs->members);
	asn1p_module_t *module = rarg->original_expr->module;
	int i, object = -1;

	for(i = 0; i < rarg->lhs_params->params_count; i++) {
		const char *name = rarg->lhs_params->params[i].argument;
		asn1p_expr_t *binding;
		int named = 0;
		if(!name || !asn1f_braced_mentions(v, name)
		   || is_braced_identifier(rarg, v, name))
			goto next;
		/* types, classes and sets, and an object written in braces
		 * whose field is taken: in the body of an object only */
		if(!islower((unsigned char)name[0])
		   || (actual && actual->meta_type == AMT_VALUE && actual->value
		       && actual->value->type == ATV_UNPARSED
		       && takes_field_of(v, name))) {
			if(object < 0 && !rarg->name_types)
				object = is_object_template(rarg);
			/* only types then, not sets or classes */
			named = (rarg->name_types
				? !rarg->lhs_params->params[i].governor
				  && !rarg->lhs_params->params[i].governor_expr
				: object) && actual;
			if(!named && !islower((unsigned char)name[0]))
				goto next;
		}
		if(!result) {
			result = asn1p_expr_new(rarg->original_expr->_lineno, module);
			if(!result) return NULL;
			result->value = asn1p_value_clone(v);
			if(!result->value) goto failed;
			result->value->unparsed_module = module;
			result->value->charlist_actuals = asn1p_expr_new(result->_lineno,
			                                                module);
			if(!result->value->charlist_actuals) goto failed;
		}
		if(!named && islower((unsigned char)name[0]) && actual
		   && actual->meta_type == AMT_VALUE && actual->value) {
			if(dummy_object_in_text(rarg, i, actual, result->value))
				goto failed;
			/* nothing is left to bind */
			if(!asn1f_braced_mentions(result->value, name))
				goto next;
		}
		binding = asn1p_expr_new(actual ? actual->_lineno : result->_lineno,
		                         actual ? actual->module : NULL);
		if(!binding) goto failed;
		asn1p_expr_add(result->value->charlist_actuals, binding);
		binding->Identifier = strdup(name);
		if(!binding->Identifier) goto failed;
		if(named) {
			if(name_binding(rarg, binding, i, actual)) goto failed;
		} else if(actual && actual->meta_type == AMT_VALUE
			  && actual->value) {
			binding->value = asn1p_value_clone(actual->value);
			if(!binding->value) goto failed;
		}
	next:
		if(actual) actual = TQ_NEXT(actual, next);
	}
	if(!result) errno = ESRCH;
	else if(!TQ_FIRST(&result->value->charlist_actuals->members)) {
		asn1p_expr_free(result->value->charlist_actuals);
		result->value->charlist_actuals = NULL;
	}
	return result;
failed:
	asn1p_expr_free(result);
	return NULL;
}

/* How many parts the constraint (or set) c has, those of sets in it too */
static size_t
constraint_parts(const asn1p_constraint_t *c) {
	size_t n = 1;
	unsigned i;

	if(!c) return 0;
	for(i = 0; i < c->el_count; i++)
		n += constraint_parts(c->elements[i]);
	if(c->containedSubtype && c->containedSubtype->type == ATV_VALUESET)
		n += constraint_parts(c->containedSubtype->value.constraint);
	if(c->value && c->value->type == ATV_VALUESET)
		n += constraint_parts(c->value->value.constraint);
	return n;
}

/* Whether a value or object written in braces is among the parts of c */
static int
has_unparsed_value(const asn1p_constraint_t *c) {
	unsigned i;

	if(c->value && c->value->type == ATV_UNPARSED) return 1;
	for(i = 0; i < c->el_count; i++)
		if(has_unparsed_value(c->elements[i])) return 1;
	return 0;
}

/*
 * A set in braces which names a dummy set, "{V}" or "{V | 5}", stands for the
 * set with the actual parameter in its place (X.683 9.7). The clone below also
 * adds the set as written to that, a second copy of the actual, so that a set
 * passed on through n templates grows as 2^n. Past this many parts the set
 * with the actual in place is taken as it is, except in a recursion, where it
 * has to grow for the recursion to be refused (X.683 8.7). Not for braces with
 * an object written in braces, which only the clone binds.
 *
 * So is a set with an extension marker or EXCEPT, "{S, ...}" (X.681 12.3):
 * the second copy could not be written behind the first. Its braced objects
 * are bound here.
 */
#define	ASN1F_MAX_DOUBLED_SET	64

/* Whether a part of c is of that type */
static int
has_part(const asn1p_constraint_t *c, enum asn1p_constraint_type_e type) {
	unsigned i;

	if(!c) return 0;
	if(c->type == type) return 1;
	for(i = 0; i < c->el_count; i++)
		if(has_part(c->elements[i], type)) return 1;
	return 0;
}

/* The dummy references which the objects written in braces in c name */
static int
bind_in_braces(resolver_arg_t *rarg, asn1p_constraint_t *c) {
	unsigned i;

	if(c->value && c->value->type == ATV_UNPARSED) {
		asn1p_expr_t *bound = bind_braced(rarg, c->value);
		if(bound) {
			asn1p_value_free(c->value);
			c->value = bound->value;
			bound->value = NULL;
			asn1p_expr_free(bound);
		} else if(errno != ESRCH) {
			return -1;
		}
	}
	for(i = 0; i < c->el_count; i++)
		if(bind_in_braces(rarg, c->elements[i])) return -1;
	return 0;
}

/*
 * The actual parameter in an extensible set may be extensible: its root and
 * additions are elements of the one set, which has one marker.
 */
static void
drop_inner_markers(asn1p_constraint_t *c) {
	unsigned i, n = 0;

	for(i = 0; i < c->el_count; i++) {
		asn1p_constraint_t *el = c->elements[i];
		drop_inner_markers(el);
		if(c->type == ACT_CA_CSV && el->type == ACT_EL_EXT)
			asn1p_constraint_free(el);
		else
			c->elements[n++] = el;
	}
	if(n != c->el_count) c->type = ACT_CA_UNI;
	c->el_count = n;
}

/* Whether the dummy reference of that parameter is an information object set */
static int
is_object_set_dummy(resolver_arg_t *rarg, const struct asn1p_param_s *pm) {
	asn1p_module_t *mod = rarg->original_expr->module;
	asn1p_expr_t *cls;
	int i, hops;

	if(!pm->governor) return 0;
	/* "{CLASS-dummy, Dummy:S}" */
	for(i = 0; pm->governor->comp_count == 1
	    && i < rarg->lhs_params->params_count; i++)
		if(!rarg->lhs_params->params[i].governor
		   && !rarg->lhs_params->params[i].governor_expr
		   && !strcmp(rarg->lhs_params->params[i].argument,
				pm->governor->components[0].name))
			return 1;
	cls = note_lookup(rarg, mod, pm->governor);
	for(hops = 0; cls && hops < 16 && cls->meta_type != AMT_OBJECTCLASS
	    && cls->expr_type == A1TC_REFERENCE && cls->reference
	    && !cls->lhs_params; hops++)
		cls = note_lookup(rarg, cls->module, cls->reference);
	errno = 0;
	return cls && cls->meta_type == AMT_OBJECTCLASS;
}

static asn1p_expr_t *
braced_dummy_actual(resolver_arg_t *rarg, asn1p_expr_t *set,
		int objects) {
	asn1p_expr_t *actual, *copy = NULL;
	int extensible, whole;
	unsigned i;

	if(!set->constraints) return NULL;
	/* value sets are not read again, and keep the second copy */
	extensible = objects && has_part(set->constraints, ACT_EL_EXT);
	whole = extensible
		|| (objects && has_part(set->constraints, ACT_CA_EXC));
	if(!whole && has_unparsed_value(set->constraints))
		return NULL;
	if(whole) {
		copy = asn1p_expr_clone(set, 0);
		if(!copy || bind_in_braces(rarg, copy->constraints)) {
			asn1p_expr_free(copy);
			return NULL;
		}
		set = copy;
	}
	actual = rarg->resolver(set, rarg);
	asn1p_expr_free(copy);
	if(actual && actual->meta_type == AMT_VALUESET
	   && (whole
	       || constraint_parts(actual->constraints) > ASN1F_MAX_DOUBLED_SET)) {
		asn1p_constraint_t *ct = actual->constraints;
		if(extensible && ct->type == ACT_CA_CSV)
			for(i = 0; i < ct->el_count; i++)
				drop_inner_markers(ct->elements[i]);
		return actual;
	}
	asn1p_expr_free(actual);
	return NULL;
}

static void resolve_braced_pspecs(resolver_arg_t *rarg,
		asn1p_expr_t *pspecs, int recursive, const asn1p_expr_t *user);

/* An identifier of a named number list or enumeration, or a literal */
static int
declares_word(const asn1p_expr_t *t, const char *name) {
	const asn1p_expr_t *m;

	if(t->meta_type == AMT_OBJECTCLASS && t->with_syntax
	   && has_literal(t->with_syntax, name))
		return 1;
	TQ_FOR(m, &(t->members), next) {
		if((m->expr_type == A1TC_UNIVERVAL && m->Identifier
		    && !strcmp(m->Identifier, name))
		   || declares_word(m, name))
			return 1;
	}
	return 0;
}

/*
 * Whether "name" is an identifier of the type "t", of its components or of
 * what it refers to: 1 or 0, -1 where that cannot be told.
 */
static int
type_declares(resolver_arg_t *rarg, const asn1p_expr_t *t, const char *name,
		int depth) {
	const asn1p_expr_t *m;
	int ret;

	if(depth > 16) return -1;
	/* "&V &T": the type is written in the braces */
	if(t->expr_type == A1TC_CLASSFIELD_VTVFS
	   || t->expr_type == A1TC_CLASSFIELD_VTVSFS)
		return 0;
	if(t->meta_type == AMT_OBJECTCLASS && t->with_syntax
	   && has_literal(t->with_syntax, name))
		return 1;
	if(t->marker.default_value && t->marker.default_value->type == ATV_TYPE
	   && (ret = type_declares(rarg, t->marker.default_value->value.v_type,
				name, depth + 1)))
		return ret;
	if(t->expr_type == A1TC_REFERENCE && t->reference) {
		const asn1p_ref_t *ref = t->reference;
		asn1p_expr_t *next;
		if(t->rhs_pspecs || t->selection
		   || strchr(ref->components[ref->comp_count - 1].name, '&'))
			return -1;
		next = note_lookup(rarg, t->module, ref);
		if(!next || next->lhs_params) return -1;
		ret = type_declares(rarg, next, name, depth + 1);
		if(ret) return ret;
	}
	TQ_FOR(m, &(t->members), next) {
		if(m->expr_type == A1TC_UNIVERVAL && m->Identifier
		   && !strcmp(m->Identifier, name))
			return 1;
		ret = type_declares(rarg, m, name, depth + 1);
		if(ret) return ret;
	}
	return 0;
}

/* The class of the parameter "k" of the template which "user" refers to */
static asn1p_expr_t *
governing_class(resolver_arg_t *rarg, const asn1p_expr_t *user, int k) {
	asn1p_expr_t *tmpl, *cls;
	const asn1p_ref_t *gov;
	int i, hops;

	if(!user || !user->reference) return NULL;
	tmpl = note_template(rarg, user->module, user->reference);
	if(!tmpl || k >= tmpl->lhs_params->params_count) return NULL;
	gov = tmpl->lhs_params->params[k].governor;
	if(!gov) return NULL;
	for(i = 0; i < tmpl->lhs_params->params_count; i++)
		if(!strcmp(tmpl->lhs_params->params[i].argument,
				gov->components[0].name))
			return NULL;	/* a dummy class */
	cls = note_lookup(rarg, tmpl->module, gov);
	for(hops = 0; cls && hops < 16 && cls->meta_type != AMT_OBJECTCLASS
	    && cls->expr_type == A1TC_REFERENCE && cls->reference
	    && !cls->lhs_params; hops++)
		cls = note_lookup(rarg, cls->module, cls->reference);
	errno = 0;
	return cls && cls->meta_type == AMT_OBJECTCLASS ? cls : NULL;
}

/*
 * The same for the types which read the braces "v": those of the fields of
 * the class "cls" and those written there.
 */
static int
braces_declare(resolver_arg_t *rarg, const asn1p_expr_t *cls,
		const asn1p_value_t *v, const char *name) {
	const char *b = (const char *)v->value.string.buf;
	size_t n = (size_t)v->value.string.size, i, j;
	const asn1p_expr_t *f;
	int ret, k, typed = 0;

	if(!cls) return -1;
	TQ_FOR(f, &(cls->members), next) {
		if(f->expr_type == A1TC_CLASSFIELD_VTVFS
		   || f->expr_type == A1TC_CLASSFIELD_VTVSFS)
			typed = 1;
	}
	ret = type_declares(rarg, cls, name, 0);
	if(ret) return ret;
	for(i = 0; i < n; i = j) {
		asn1p_ref_t *ref;
		asn1p_expr_t *t;
		char word[256];

		j = i + 1;
		if(b[i] == '"') {
			while(j < n && b[j] != '"') j++;
			j++;
			continue;
		}
		if(!isalnum((unsigned char)b[i])) continue;
		while(j < n && (isalnum((unsigned char)b[j]) || b[j] == '-'))
			j++;
		if(!isupper((unsigned char)b[i])
		   || (i && strchr("&.", b[i - 1])))
			continue;
		if(j - i >= sizeof(word) || (j < n && b[j] == '.')) return -1;
		memcpy(word, b + i, j - i);
		word[j - i] = 0;
		for(k = 0; k < rarg->lhs_params->params_count; k++)
			/* the actual type decides how its value is read */
			if(!strcmp(rarg->lhs_params->params[k].argument, word)
			   && typed)
				return -1;
		ref = asn1p_ref_new(rarg->original_expr->_lineno,
				rarg->original_expr->module);
		if(!ref || asn1p_ref_add_component(ref, word, RLT_UNKNOWN)) {
			asn1p_ref_free(ref);
			return -1;
		}
		t = note_lookup(rarg, rarg->original_expr->module, ref);
		asn1p_ref_free(ref);
		errno = 0;
		if(t && !t->lhs_params && (t->meta_type == AMT_TYPE
					   || t->meta_type == AMT_TYPEREF)) {
			ret = type_declares(rarg, t, name, 0);
			if(ret) return ret;
		}
	}
	return 0;
}

/*
 * Whether a word in the braces "v" may be an identifier though it is spelled
 * like a dummy reference, which does not hide it (X.680 19.12, 20.11, X.683
 * 8.4 NOTE): one of a type which reads them (of any type of the modules where
 * the class "cls" does not tell), a component name of a value ("{n 1}"), or
 * one declared in the braces ("n(0)", "ENUMERATED {a, n}").
 */
static int
may_be_identifier(resolver_arg_t *rarg, const asn1p_expr_t *cls,
		const asn1p_value_t *v, const char *name) {
	const char *b = (const char *)v->value.string.buf;
	size_t n = (size_t)v->value.string.size, len = strlen(name), i, j, k;
	asn1p_module_t *mod;
	asn1p_expr_t *t;
	int depth = 0, list = 0;

	for(i = 0; i < n; i++) {
		if(b[i] == '"') {
			for(i++; i < n && b[i] != '"'; i++)
				;
			continue;
		}
		if(b[i] == '{') {
			depth++;
			for(j = i; j && isspace((unsigned char)b[j - 1]); j--)
				;
			for(k = j; k && isupper((unsigned char)b[k - 1]); k--)
				;
			if(!list && j - k >= 6
			   && (!strncmp(b + k, "ENUMERATED", j - k)
			       || !strncmp(b + k, "INTEGER", j - k)
			       || !strncmp(b + k, "STRING", j - k)))
				list = depth;
		} else if(b[i] == '}') {
			if(depth-- == list) list = 0;
		}
		if(i + len > n || memcmp(b + i, name, len)
		   || (i && (isalnum((unsigned char)b[i - 1])
			     || strchr("-&.", b[i - 1])))
		   || (i + len < n && (isalnum((unsigned char)b[i + len])
				       || b[i + len] == '-')))
			continue;
		if(list) return 1;
		for(j = i; j && isspace((unsigned char)b[j - 1]); j--)
			;
		for(k = i + len; k < n && isspace((unsigned char)b[k]); k++)
			;
		if(k < n && (b[k] == '('
			     || (j && strchr("{,", b[j - 1])
				 && !strchr("},|.^)", b[k]))))
			return 1;
	}
	depth = braces_declare(rarg, cls, v, name);
	if(depth >= 0) return depth;
	TQ_FOR(mod, &(rarg->arg->asn->modules), mod_next) {
		TQ_FOR(t, &(mod->members), next) {
			if(declares_word(t, name)) return 1;
		}
	}
	return 0;
}

/*
 * The braces are read as written though they name the dummy reference "name".
 * A value or type of that name in the module is then read there: say so.
 */
static void
warn_not_replaced(resolver_arg_t *rarg, const asn1p_value_t *v,
		const char *name) {
	static const asn1p_value_t *told;
	arg_t *arg = rarg->arg;
	asn1p_module_t *mod = rarg->original_expr->module;
	asn1p_expr_t *found = NULL;
	int saved = errno, hops;

	for(hops = 0; mod && !found && hops < 10; hops++) {
		found = asn1f_lookup_in_module(mod, name);
		if(!found) mod = asn1f_lookup_in_imports(arg, mod, name);
	}
	errno = saved;
	if(!found || found->expr_type == A1TC_UNIVERVAL || v == told) return;
	told = v;
	WARNING("The dummy reference %s of %s is not replaced in the braces "
		"at line %d, where the word may be an identifier: the %s %s "
		"of module %s may be read there. Rename the dummy reference "
		"(X.680 19.12, X.683 8.4)",
		name, rarg->original_expr->Identifier,
		rarg->original_expr->_lineno,
		islower((unsigned char)name[0]) ? "value" : "type", name,
		mod->ModuleName);
}

/*
 * Whether a dummy value or type is named inside an object written in braces
 * in the set "v": "{{ID n TY T}}" (X.683 8.4, 9.7). Dummy objects and sets are
 * bound where the set is read. Not where such a name may be an identifier:
 * the braces are then read as they are written.
 */
static int
names_in_object(resolver_arg_t *rarg, const asn1p_value_t *v,
		const asn1p_expr_t *user, int param) {
	const char *b = (const char *)v->value.string.buf;
	size_t n = (size_t)v->value.string.size, i, j;
	int depth = 0, object = 0, found = 0, k;

	for(i = 0; i < n; i++) {
		if(b[i] == '"') {
			for(i++; i < n && b[i] != '"'; i++)
				;
		} else if(b[i] == '{') {
			depth++;
			/* "p{a}" is not an object */
			for(j = i; j && isspace((unsigned char)b[j - 1]); j--)
				;
			if(depth == 2 && j && strchr("{|,(^", b[j - 1]))
				object = 1;
		} else if(b[i] == '}') {
			if(--depth < 2) object = 0;
		} else if(object && isalpha((unsigned char)b[i])
			  && !strchr("-&.", b[i - 1])
			  && !isalnum((unsigned char)b[i - 1])) {
			for(j = i; j < n && (isalnum((unsigned char)b[j])
					     || b[j] == '-'); j++)
				;
			for(k = 0; k < rarg->lhs_params->params_count; k++) {
				const struct asn1p_param_s *pm
					= &rarg->lhs_params->params[k];
				const char *name = pm->argument;
				/* a value of a type, or a type */
				if(strlen(name) != j - i
				   || memcmp(name, b + i, j - i))
					continue;
				/* a dummy object keeps the braces as they are */
				if(islower((unsigned char)name[0])
				   && is_object_set_dummy(rarg, pm))
					return 0;
				if(islower((unsigned char)name[0])
				   ? pm->governor || pm->governor_expr
				   : !pm->governor && !pm->governor_expr) {
					if(may_be_identifier(rarg,
						governing_class(rarg, user,
							param), v, name)) {
						warn_not_replaced(rarg, v, name);
						return 0;
					}
					found = 1;
				}
			}
			i = j - 1;
		}
	}
	return found;
}

/* Write the actual parameters of those into the braces of "ap" */
static void
bake_objects(resolver_arg_t *rarg, asn1p_expr_t *ap) {
	asn1p_expr_t *bound;

	rarg->name_types = 1;
	bound = bind_braced(rarg, ap->value);
	rarg->name_types = 0;
	if(!bound) return;
	if(bound->value->charlist_actuals
	   && !bake_set_actuals(rarg->arg,
			ap->module ? ap->module : rarg->original_expr->module,
			bound->value, rarg->original_expr)) {
		asn1p_value_free(ap->value);
		ap->value = bound->value;
		bound->value = NULL;
	}
	asn1p_expr_free(bound);
}

/* "{po{{S}}}": the same in the actual parameters of the objects of a set */
static void
resolve_braced_in_set(resolver_arg_t *rarg, const asn1p_constraint_t *ct,
		int recursive) {
	unsigned i;

	if(!ct) return;
	if(ct->value && ct->value->type == ATV_REFERENCED && ct->value->pspecs)
		resolve_braced_pspecs(rarg, ct->value->pspecs, recursive,
			NULL);
	for(i = 0; i < ct->el_count; i++)
		resolve_braced_in_set(rarg, ct->elements[i], recursive);
}

static void
resolve_braced_pspecs(resolver_arg_t *rarg, asn1p_expr_t *pspecs,
		int recursive, const asn1p_expr_t *user) {
	asn1p_expr_t *ap;
	int param = -1;
	if(!pspecs || !rarg || !rarg->lhs_params) return;
	TQ_FOR(ap, &pspecs->members, next) {
		const char *buf;
		size_t len;
		int i, hit = 0, objects = 0;
		asn1p_constraint_t *ct;
		asn1p_expr_t *tmp, *resolved;
		int lineno;

		param++;
		if(ap->rhs_pspecs)
			resolve_braced_pspecs(rarg, ap->rhs_pspecs, recursive,
				ap);

		if(ap->meta_type != AMT_VALUE || !ap->value
		   || ap->value->type != ATV_UNPARSED
		   || !ap->value->value.string.buf)
			continue;
		/* parameterized types only: objects and object sets have
		 * their own way */
		if((rarg->original_expr->meta_type == AMT_TYPE
		    || rarg->original_expr->meta_type == AMT_TYPEREF)
		   && names_in_object(rarg, ap->value, user, param)
		   && !is_object_template(rarg))
			bake_objects(rarg, ap);
		buf = (const char *)ap->value->value.string.buf;
		len = (size_t)ap->value->value.string.size;
		for(i = 0; i < rarg->lhs_params->params_count; i++) {
			const char *argname = rarg->lhs_params->params[i].argument;
			if(argname && isupper((unsigned char)argname[0])
			   && ident_in_text(buf, len, argname)) {
				hit = 1;
				objects |= is_object_set_dummy(rarg,
					&rarg->lhs_params->params[i]);
			}
		}
		if(!hit) continue;
		lineno = ap->_lineno ? ap->_lineno : pspecs->_lineno;
		ct = asn1f_parse_valueset_buf(buf, len,
			ap->module ? ap->module : rarg->original_expr->module,
			lineno);
		if(!ct) continue;
		tmp = asn1p_expr_new(lineno, ap->module);
		if(!tmp) { asn1p_constraint_free(ct); continue; }
		tmp->expr_type = A1TC_VALUESET;
		tmp->meta_type = AMT_VALUESET;
		tmp->constraints = ct;
		resolved = recursive ? NULL
			: braced_dummy_actual(rarg, tmp, objects);
		if(!resolved)
			resolved = asn1p_expr_clone_with_resolver(tmp,
				rarg->resolver, rarg);
		asn1p_expr_free(tmp);
		if(!resolved || !resolved->constraints) {
			if(resolved) asn1p_expr_free(resolved);
			continue;
		}
		resolve_braced_in_set(rarg, resolved->constraints, recursive);
		asn1p_value_free(ap->value);
		ap->value = NULL;
		free(ap->Identifier);
		ap->Identifier = NULL;
		ap->expr_type = A1TC_VALUESET;
		ap->meta_type = AMT_VALUESET;
		ap->constraints = resolved->constraints;
		resolved->constraints = NULL;
		asn1p_expr_free(resolved);
	}
}

/* Whether clone is one of the specializations of expr. */
static int
is_specialization_of(const arg_t *arg, const asn1p_expr_t *clone,
                     const asn1p_expr_t *expr) {
	if(arg->opaque_instances) {
		const asn1f_opaque_instance_t *entry;
		for(entry = *arg->opaque_instances; entry; entry = entry->next)
			if(entry->definition == expr && entry->instance == clone) return 1;
	}
	return clone->spec_index >= 0
		&& clone->spec_index < expr->specializations.pspecs_count
		&& expr->specializations.pspec[clone->spec_index].my_clone == clone;
}

/* Whether expr is a reference to one of the parameters (v X in T{X}). */
static int
is_dummy_reference(const asn1p_expr_t *expr, const asn1p_paramlist_t *params) {
	int i;
	if(!expr || !params || expr->meta_type != AMT_TYPEREF || !expr->reference
	   || expr->reference->comp_count != 1)
		return 0;
	for(i = 0; i < params->params_count; i++)
		if(params->params[i].argument
		   && strcmp(params->params[i].argument,
					 expr->reference->components[0].name) == 0)
			return 1;
	return 0;
}

/*
 * The prohibition applies to the definition, before looking at any actual
 * parameters (including when the definition is never instantiated).
 */
int
asn1f_check_dummy_tags(arg_t *arg, const asn1p_expr_t *expr,
                      const asn1p_paramlist_t *params) {
	const asn1p_expr_t *member;
	struct asn1p_type_tag_s written = expr->tag;
	if(written.tag_class != TC_NOCLASS
	   && *asn1p_tag_type_mode(&written) == TM_IMPLICIT
	   && is_dummy_reference(expr, params)) {
		for(int i = 0; i < params->params_count; i++) {
			const struct asn1p_param_s *p = &params->params[i];
			if(strcmp(p->argument, expr->reference->components[0].name)
			   || p->governor || p->governor_expr)
				continue;
			FATAL("IMPLICIT cannot tag the untagged type parameter %s "
			      "at line %d (X.680 31.2.9)", p->argument, expr->_lineno);
			return -1;
		}
	}
	TQ_FOR(member, &expr->members, next) {
		if(asn1f_check_dummy_tags(arg, member, params)) return -1;
	}
	if(expr->rhs_pspecs)
		return asn1f_check_dummy_tags(arg, expr->rhs_pspecs, params);
	return 0;
}

/*
 * The type of a parameterized value assignment is a type parameter
 * (X.683 8.3 a, 8.4): pick{ INTEGER:v, Y } Y ::= { a v }. The clone keeps the
 * reference to the dummy, which names nothing; the actual type takes its
 * place (X.683 9.7), as it does for a member of a parameterized type.
 * Returns 0, or -1 with errno set after a message.
 */
static int
substitute_dummy_type(resolver_arg_t *rarg, asn1p_expr_t *exc) {
	arg_t *arg = rarg->arg;
	asn1p_expr_t *target, *nex, *m;

	if(exc->meta_type != AMT_VALUE || exc->expr_type != A1TC_REFERENCE
	   || !exc->reference)
		return 0;
	errno = 0;
	target = find_target_specialization_byref(rarg, exc->reference);
	if(!target) return errno == EPERM ? -1 : 0;
	if(target->meta_type != AMT_TYPEREF && target->meta_type != AMT_TYPE) {
		FATAL("The actual parameter for the type parameter %s of %s at line "
		      "%d is not a type (X.683 8.3, 9.6)",
		      asn1f_printable_reference(exc->reference),
		      rarg->original_expr->Identifier, target->_lineno);
		errno = EPERM;
		return -1;
	}
	nex = asn1p_expr_clone_with_actuals(target, 0);
	if(!nex) return -1;
	if(nex->rhs_pspecs == NULL && target->rhs_pspecs)
		nex->rhs_pspecs = asn1p_expr_clone(target->rhs_pspecs, 0);
	if(nex->meta_type == AMT_TYPEREF) {
		asn1p_ref_free(exc->reference);
		exc->reference = nex->reference;
		nex->reference = NULL;
		exc->expr_type = A1TC_REFERENCE;
	} else {
		asn1p_ref_free(exc->reference);
		exc->reference = NULL;
		exc->expr_type = nex->expr_type;
		while((m = TQ_REMOVE(&(nex->members), next)))
			asn1p_expr_add(exc, m);
	}
	if(nex->rhs_pspecs) {
		if(exc->rhs_pspecs) asn1p_expr_free(exc->rhs_pspecs);
		exc->rhs_pspecs = nex->rhs_pspecs;
		nex->rhs_pspecs = NULL;
	}
	if(nex->constraints) {
		if(exc->constraints) {
			if(asn1p_constraint_insert(exc->constraints, nex->constraints)) {
				asn1p_expr_free(nex);
				return -1;
			}
		} else {
			exc->constraints = nex->constraints;
		}
		nex->constraints = NULL;
	}
	asn1p_expr_free(nex);
	return 0;
}

/*
 * "&d X" of a parameterized class, X a dummy written in capital letters
 * only, is read as the field of a class X.  With a type as the actual
 * parameter it is a field of that type (X.681 14.3, X.683 9.2): it is given
 * the form of such a field while the instance is copied, so that X is
 * replaced as in any other.  is_typed_field() says whether "f" is one.
 */
static int
is_typed_field(arg_t *arg, const asn1p_expr_t *def, asn1p_expr_t *rhs_pspecs,
	       const asn1p_expr_t *f) {
	asn1p_expr_t *ap;
	int k = 0;

	if(def->meta_type != AMT_OBJECTCLASS
	   || (f->expr_type != A1TC_CLASSFIELD_OFS
	       && f->expr_type != A1TC_CLASSFIELD_OSFS)
	   || !f->reference || f->reference->comp_count != 1
	   || TQ_FIRST(&f->members))
		return 0;
	TQ_FOR(ap, &rhs_pspecs->members, next) {
		const struct asn1p_param_s *pm;
		asn1p_expr_t *t;
		int saved_errno = errno;
		if(k >= def->lhs_params->params_count) break;
		pm = &def->lhs_params->params[k++];
		if(pm->governor || pm->governor_expr || !pm->argument
		   || strcmp(pm->argument, f->reference->components[0].name))
			continue;
		if(ap->meta_type == AMT_OBJECTCLASS) return 0;
		if(ap->expr_type != A1TC_REFERENCE || !ap->reference) return 1;
		t = WITH_MODULE(ap->module ? ap->module : arg->mod,
				asn1f_lookup_symbol(arg, NULL, ap->reference));
		if(t) t = asn1f_class_target(arg, t);
		errno = saved_errno;
		return !t || (t->expr_type != A1TC_CLASSDEF
			      && t->meta_type != AMT_OBJECTCLASS);
	}
	return 0;
}

/* The field takes the form of a field of a type, or (on = 0) its own again */
static void
set_typed_field(asn1p_expr_t *f, int on) {
	if(on) {
		asn1p_expr_t *type = asn1p_expr_new(f->_lineno, f->module);
		if(!type) return;	/* refused as before */
		type->expr_type = A1TC_REFERENCE;
		type->meta_type = AMT_TYPEREF;
		type->reference = asn1p_ref_clone(f->reference);
		if(!type->reference) {
			asn1p_expr_free(type);
			return;
		}
		asn1p_expr_add(f, type);
		f->expr_type = f->expr_type == A1TC_CLASSFIELD_OFS
			? A1TC_CLASSFIELD_FTVFS : A1TC_CLASSFIELD_FTVSFS;
	} else {
		asn1p_expr_t *type = TQ_REMOVE(&f->members, next);
		asn1p_expr_free(type);
		f->expr_type = f->expr_type == A1TC_CLASSFIELD_FTVFS
			? A1TC_CLASSFIELD_OFS : A1TC_CLASSFIELD_OSFS;
	}
}

/* Whether "name" is a dummy reference of the instance which expr is in */
static int
is_own_dummy(const asn1p_expr_t *expr, const char *name) {
	int i;
	if(!expr) return 0;
	while(expr->parent_expr) expr = expr->parent_expr;
	if(!expr->lhs_params || expr->spec_index < 0) return 0;
	for(i = 0; i < expr->lhs_params->params_count; i++)
		if(!strcmp(expr->lhs_params->params[i].argument, name))
			return 1;
	return 0;
}

/*
 * In the actual parameters "pspecs" of a reference written in an instance,
 * put the value in the place of "ob.&v" of the instance's dummy object
 * "ob".  Returns -1 if it cannot be done.
 */
static int
value_actuals_of_dummy(arg_t *arg, asn1p_expr_t *pspecs) {
	asn1p_expr_t *ap;
	TQ_FOR(ap, &pspecs->members, next) {
		asn1p_value_t *v = ap->value, *copy;
		const asn1p_expr_t *setting;
		if(ap->meta_type != AMT_VALUE || !v || v->type != ATV_REFERENCED
		   || v->pspecs
		   || !asn1f_is_object_field_value(v->value.reference)
		   || !is_own_dummy(arg->expr,
				v->value.reference->components[0].name))
			continue;
		setting = asn1f_object_field_value(arg, NULL,
			v->value.reference);
		if(!setting || !(copy = asn1p_value_clone(setting->value)))
			return -1;
		asn1p_value_free(v);
		ap->value = copy;
	}
	return 0;
}

/* value_actuals_of_dummy() for every reference in "expr" of an instance */
static int
body_actuals_of_dummy(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_expr_t *m;
	if(expr->rhs_pspecs
	   && !(expr->rhs_pspecs->_mark & TM_PSPECS_INHERITED)) {
		arg_t in = *arg;
		int ret;
		in.mod = expr->module;
		in.expr = expr;
		in.ns = asn1_namespace_new_from_module(expr->module, 0);
		ret = value_actuals_of_dummy(&in, expr->rhs_pspecs);
		asn1_namespace_free(in.ns);
		if(ret) return -1;
	}
	TQ_FOR(m, &expr->members, next)
		if(body_actuals_of_dummy(arg, m))
			return -1;
	return 0;
}

/*
 * Whether m refers to expr, or to one which the instance "parent" is in. By
 * name: a namesake in another module counts too, which only keeps the second
 * copy of braced_dummy_actual().
 */
static int
references_ancestor(const asn1p_expr_t *m, const asn1p_expr_t *expr,
		const asn1p_expr_t *parent) {
	const asn1p_expr_t *a;
	const char *name;

	if(!m->reference) return 0;
	name = m->reference->components[m->reference->comp_count - 1].name;
	if(strcmp(name, expr->Identifier) == 0) return 1;
	for(a = parent; a; a = a->spec_parent)
		if(a->Identifier && strcmp(name, a->Identifier) == 0)
			return 1;
	return 0;
}

/*
 * The braced actual parameters written further inside a member of the
 * instance, as in "SEQUENCE OF P{{V}}" (X.683 9.7).
 */
static void
resolve_braced_inside(resolver_arg_t *rarg, asn1p_expr_t *node,
		const asn1p_expr_t *expr, const asn1p_expr_t *parent) {
	asn1p_expr_t *m;

	TQ_FOR(m, &node->members, next) {
		resolve_braced_pspecs(rarg, m->rhs_pspecs,
			references_ancestor(m, expr, parent), m);
		resolve_braced_inside(rarg, m, expr, parent);
	}
}

/* The dummy reference of "lhs" which is alone in the braces of "ap" */
static const char *
braced_alone(const asn1p_expr_t *ap, const asn1p_paramlist_t *lhs) {
	const char *p, *end;
	int i;

	if(ap->meta_type != AMT_VALUE || !ap->value
	   || ap->value->type != ATV_UNPARSED || !ap->value->value.string.buf)
		return NULL;
	p = (const char *)ap->value->value.string.buf;
	end = p + ap->value->value.string.size;
	if(p == end || *p++ != '{') return NULL;
	while(p < end && isspace((unsigned char)*p)) p++;
	for(i = 0; i < lhs->params_count; i++) {
		const char *name = lhs->params[i].argument;
		size_t len = name ? strlen(name) : 0;
		const char *q = p + len;
		if(!len || (size_t)(end - p) < len || memcmp(p, name, len))
			continue;
		while(q < end && isspace((unsigned char)*q)) q++;
		if(q + 1 == end && *q == '}') return name;
	}
	return NULL;
}

/*
 * The first reference in the definition "expr" which goes back to it, or to a
 * definition the instance "parent" is in, with a dummy reference alone in
 * braces. That is not a dummy reference alone (X.683 8.7).
 */
static const asn1p_expr_t *
braced_in_recursion(const asn1p_expr_t *node, const asn1p_expr_t *expr,
		const asn1p_expr_t *parent, const char **dummy) {
	const asn1p_expr_t *m, *found;

	if(node->rhs_pspecs && references_ancestor(node, expr, parent)) {
		TQ_FOR(m, &node->rhs_pspecs->members, next) {
			*dummy = braced_alone(m, expr->lhs_params);
			if(*dummy) return node;
		}
	}
	TQ_FOR(m, &node->members, next) {
		found = braced_in_recursion(m, expr, parent, dummy);
		if(found) return found;
	}
	return NULL;
}

asn1p_expr_t *
asn1f_parameterization_fork(arg_t *arg, asn1p_expr_t *expr, asn1p_expr_t *rhs_pspecs) {
	resolver_arg_t rarg;	/* resolver argument */
	asn1p_expr_t *exc;	/* expr clone */
	asn1p_expr_t *rpc;	/* rhs_pspecs clone */
	asn1p_expr_t *m;	/* expr members */
	asn1p_expr_t *target;
	asn1p_expr_t *parent;	/* the specialization being fixed, or NULL */
	asn1p_expr_t *a;
	void *p;
	struct asn1p_pspec_s *pspec;
	int npspecs;
	int nesting;

	assert(rhs_pspecs);
	assert(expr->lhs_params);
	assert(expr->parent_expr == 0);

	/*
	 * These actual parameters were already refused, and it was said:
	 * do not parse them again, which repeats the syntax error of
	 * each braced one at every lookup.
	 */
	if(rhs_pspecs->_mark & TM_BROKEN) {
		errno = EPERM;
		return NULL;
	}

	/* before the comparison with the instances made already */
	asn1f_keep_actual_defaults(arg, rhs_pspecs, expr->module);

	/*
	 * The governor of a parameter is a type or a class (X.683 8.3): its
	 * name shall be defined, in the module of the assignment or imported
	 * into it, or be an earlier dummy reference.
	 */
	{
		int pi, pj;
		for(pi = 0; pi < expr->lhs_params->params_count; pi++) {
			const struct asn1p_param_s *pm = &expr->lhs_params->params[pi];
			const char *name;
			asn1p_module_t *mod = expr->module ? expr->module : arg->mod;
			int hops, found = 0;
			if(!pm->governor || pm->governor->comp_count != 1) continue;
			/* a built-in type has no name to look up */
			if(pm->governor_expr
			   && pm->governor_expr->expr_type != A1TC_REFERENCE)
				continue;
			name = pm->governor->components[0].name;
			for(pj = 0; pj < expr->lhs_params->params_count; pj++)
				if(expr->lhs_params->params[pj].argument
				   && !strcmp(expr->lhs_params->params[pj].argument, name))
					found = 1;
			for(hops = 0; hops < 8 && mod && !found; hops++) {
				if(asn1f_lookup_in_module(mod, name)) found = 1;
				else mod = asn1f_lookup_in_imports(arg, mod, name);
			}
			if(found) continue;
			if(!(expr->_mark & TM_BROKEN)) {
				expr->_mark |= TM_BROKEN;
				FATAL("The governor \"%s\" of the parameter \"%s\" "
				      "of \"%s\" at line %d is not defined: it shall "
				      "be a type or a class (X.683 8.3)", name,
				      pm->argument ? pm->argument : "?",
				      expr->Identifier, expr->_lineno);
			}
			if(arg->expr && arg->expr != expr)
				arg->expr->_mark |= TM_BROKEN;
			errno = EPERM;
			return NULL;
		}
	}

	/*
	 * NULL as the actual parameter of a parameter without a governor is
	 * the type NULL (X.683 9.6: the Parameter decides the form of the
	 * ActualParameter; X.680 9.1, 9.2); the grammar reads the keyword
	 * as the value. Done before the actual parameters are compared.
	 */
	{
		asn1p_expr_t *ap = TQ_FIRST(&rhs_pspecs->members);
		int pi;
		for(pi = 0; ap && pi < expr->lhs_params->params_count;
				pi++, ap = TQ_NEXT(ap, next)) {
			if((expr->lhs_params->params[pi].governor
			    || expr->lhs_params->params[pi].governor_expr)
			   || ap->meta_type != AMT_VALUE || !ap->value
			   || ap->value->type != ATV_NULL)
				continue;
			asn1p_value_free(ap->value);
			ap->value = NULL;
			ap->meta_type = AMT_TYPE;
			ap->expr_type = ASN_BASIC_NULL;
		}
	}

	/*
	 * Braced actual parameters ({ ... }) are parsed opaquely because the
	 * grammar cannot tell a constructed Value from a ValueSet or ObjectSet
	 * (X.683 9.5-9.6). When the parameter has a governor and an uppercase
	 * dummy reference (ValueSet or ObjectSet, X.683 8.3), parse it as a
	 * ValueSet here before specialization comparison and cloning.
	 */
	{
		asn1p_expr_t *ap = TQ_FIRST(&rhs_pspecs->members);
		int pi;
		for(pi = 0; ap && pi < expr->lhs_params->params_count;
				pi++, ap = TQ_NEXT(ap, next)) {
			struct asn1p_param_s *param = &expr->lhs_params->params[pi];
			int has_gov = (param->governor || param->governor_expr);
			asn1p_constraint_t *ct;
			int lineno;

			if(has_gov && (!param->argument
			   || !isupper((unsigned char)param->argument[0]))) {
				if(ap->meta_type == AMT_VALUE && ap->value
				   && ap->value->type == ATV_UNPARSED
				   && !ap->value->unparsed_module)
					ap->value->unparsed_module = ap->module;
				/* a name which the body would read as an
				 * identifier of its own is written as a number */
				if(ap->meta_type == AMT_VALUE) {
					asn1p_value_t *num = asn1f_actual_number(
						arg, expr, param, ap->value,
						ap->module ? ap->module
							: arg->mod, rhs_pspecs);
					if(num) {
						asn1p_value_free(ap->value);
						ap->value = num;
					} else if(ap->value
						  && ap->value->type
							== ATV_REFERENCED) {
						ap->value->outer_meaning = 1;
					}
				}
				continue;
			}

			if(ap->meta_type != AMT_VALUE || !ap->value
			   || ap->value->type != ATV_UNPARSED
			   || !ap->value->value.string.buf)
				continue;

			lineno = ap->_lineno ? ap->_lineno : rhs_pspecs->_lineno;
			ct = asn1f_parse_valueset_buf(
				(const char *)ap->value->value.string.buf,
				(size_t)ap->value->value.string.size,
				ap->module ? ap->module : expr->module,
				lineno);
			if(!ct) {
				if(!has_gov)
					continue;
				FATAL("Cannot parse value/object set %.*s for "
					"parameter %s of %s at line %d (X.683 9.6)",
					(int)ap->value->value.string.size,
					(const char *)ap->value->value.string.buf,
					param->argument, expr->Identifier,
					lineno);
				rhs_pspecs->_mark |= TM_BROKEN;
				errno = EPERM;
				return NULL;
			}
			/* the dummy values of the enclosing template which
			 * the braces name (bind_braced()) */
			if(ap->value->charlist_actuals
			   && bind_set_values(ct, ap->value->charlist_actuals)) {
				asn1p_constraint_free(ct);
				return NULL;
			}
			/* "{po{n}}": the objects of the parameterized ones,
			 * now that the actuals are known (X.683 9.7) */
			if(ap->value->charlist_actuals
			   && expand_set_instances(arg,
					ap->module ? ap->module : expr->module,
					ct)) {
				asn1p_constraint_free(ct);
				rhs_pspecs->_mark |= TM_BROKEN;
				errno = EPERM;
				return NULL;
			}
			asn1f_number_valueset(arg, expr, param, rhs_pspecs, ct);
			asn1p_value_free(ap->value);
			ap->value = NULL;
			free(ap->Identifier);
			ap->Identifier = NULL;
			ap->expr_type = A1TC_VALUESET;
			ap->meta_type = AMT_VALUESET;
			ap->constraints = ct;
		}
	}

	/*
	 * Exactly one ActualParameter for each Parameter, and a Parameter
	 * without a governor is a type (or class): a value is not one
	 * (X.683 9.6).
	 */
	{
		asn1p_expr_t *ap;
		int pi = 0, bad = 0;
		TQ_FOR(ap, &rhs_pspecs->members, next) {
			if(pi < expr->lhs_params->params_count
			   && !expr->lhs_params->params[pi].governor
			   && !expr->lhs_params->params[pi].governor_expr
			   && ap->meta_type == AMT_VALUE)
				bad = 2;
			else if(pi < expr->lhs_params->params_count
			   && (expr->lhs_params->params[pi].governor
			       || expr->lhs_params->params[pi].governor_expr)
			   && ap->meta_type == AMT_TYPE)
				bad = 3;
			pi++;
		}
		if(pi != expr->lhs_params->params_count) bad = 1;
		if(bad) {
			if(!(rhs_pspecs->_mark & TM_BROKEN)) {
				rhs_pspecs->_mark |= TM_BROKEN;
				FATAL("Parameterization of %s at line %d: %s "
					"(X.683 9.6)", expr->Identifier,
					rhs_pspecs->_lineno,
					bad == 1 ? "there must be exactly one "
						"actual parameter for each "
						"parameter"
					: bad == 3 ? "a type is given for a "
						"parameter that has a governor, "
						"which is a value or a set"
					: "a value is given for a parameter "
						"that has no governor, which is "
						"a type");
			}
			errno = EPERM;
			return NULL;
		}
	}

	/*
	 * An actual value of a dummy reference governed by a REAL type that is
	 * constrained to base 2 is the base 2 value (X.680 21.8).
	 */
	{
		asn1p_expr_t *ap = TQ_FIRST(&rhs_pspecs->members);
		int pi;
		for(pi = 0; ap && pi < expr->lhs_params->params_count;
				pi++, ap = TQ_NEXT(ap, next)) {
			const struct asn1p_param_s *pm =
				&expr->lhs_params->params[pi];
			if(ap->meta_type != AMT_VALUE || !ap->value)
				continue;
			asn1f_mark_real_base2(arg,
				expr->module ? expr->module : arg->mod,
				pm->governor_expr
					? pm->governor_expr->constraints : NULL,
				pm->governor, ap->value);
		}
	}

	/*
	 * Find if this exact specialization has been used already.
	 */
	for(npspecs = 0;
		npspecs < expr->specializations.pspecs_count;
			npspecs++) {
		if(compare_specializations(arg, rhs_pspecs,
			expr->specializations.pspec[npspecs].rhs_pspecs) == 0) {
			DEBUG("Reused parameterization for %s",
				expr->Identifier);
			return expr->specializations.pspec[npspecs].my_clone;
		}
	}

	if(arg->opaque_instances) {
		asn1f_opaque_instance_t *entry;
		for(entry = *arg->opaque_instances; entry; entry = entry->next)
			if(entry->definition == expr
			   && compare_specializations(arg, rhs_pspecs, entry->actuals) == 0) {
				if(entry->failed) {
					errno = EPERM;
					return NULL;
				}
				return entry->instance;
			}
	}

	for(parent = arg->expr; parent && parent->parent_expr;
			parent = parent->parent_expr)
		;
	if(parent && parent->spec_index < 0)
		parent = NULL;
	nesting = 0;
	for(a = parent; a; a = a->spec_parent)
		if(is_specialization_of(arg, a, expr))
			nesting++;
	if(nesting >= 2) {
		const asn1p_expr_t *ap;
		size_t parts = 0;
		TQ_FOR(ap, &rhs_pspecs->members, next)
			parts += constraint_parts(ap->constraints);
		if(parts > ASN1F_HUGE_SPEC_ACTUAL
		   || (nesting >= ASN1F_SPEC_ACTUAL_NESTING
		       && parts > ASN1F_MAX_SPEC_ACTUAL)) {
			if(!(expr->_mark & TM_BROKEN)) {
				const char *dummy = NULL;
				const asn1p_expr_t *ref = braced_in_recursion(
					expr, expr, parent, &dummy);
				const char *to = ref ? ref->reference->components[
					ref->reference->comp_count - 1].name : "";

				expr->_mark |= TM_BROKEN;
				FATAL("Parameterized type %s at line %d expands "
					"without end: the actual parameter grows "
					"in each specialization within its own "
					"(%d nested specializations, the last one "
					"at line %d; X.683 8.7)%s%s%s%s%s",
					expr->Identifier, expr->_lineno, nesting,
					rhs_pspecs->_lineno,
					ref ? ". Way out: pass the dummy "
						"reference alone, as in " : "",
					to, ref ? "{" : "", ref ? dummy : "",
					ref ? "}, not in braces of its own" : "");
			}
			/* no "Unknown type" for the same reference */
			rhs_pspecs->_mark |= TM_BROKEN;
			errno = EPERM;
			return NULL;
		}
	}
	if(nesting >= ASN1F_MAX_SPEC_NESTING) {
		if(!(expr->_mark & TM_BROKEN)) {
			expr->_mark |= TM_BROKEN;
			FATAL("Parameterized type %s at line %d is specialized "
				"within its own specializations without end "
				"(%d nested specializations, the last one at "
				"line %d)", expr->Identifier, expr->_lineno,
				nesting, rhs_pspecs->_lineno);
		}
		errno = EPERM;
		return NULL;
	}

	DEBUG("Forking parameterization at %d for %s (%d alr)",
		rhs_pspecs->_lineno, expr->Identifier,
		expr->specializations.pspecs_count);

	asn1f_tell_body_names(arg, expr,
		arg->expr && arg->expr->module ? arg->expr->module : arg->mod);

	rarg.resolver = resolve_expr;
	rarg.arg = arg;
	rarg.original_expr = expr;
	rarg.lhs_params = expr->lhs_params;
	rarg.rhs_pspecs = rhs_pspecs;
	rarg.resolved_name = NULL;
	rarg.target_governed = 0;
	rarg.bind_braced_values = 1;
	rarg.name_types = 0;
	rarg.identifiers = NULL;
	rarg.identifiers_count = 0;
	rarg.braced_identifiers = NULL;
	rarg.braced_identifiers_count = 0;
	{
		/* the fields which have the form of a typed one for now */
		asn1p_expr_t **typed = NULL;
		size_t n = 0, size = 0;
		TQ_FOR(m, &expr->members, next) {
			if(!is_typed_field(arg, expr, rhs_pspecs, m)) continue;
			if(n == size) {
				void *q = realloc(typed,
					(size = size * 2 + 4) * sizeof(*typed));
				if(!q) break;
				typed = q;
			}
			set_typed_field(m, 1);
			if(TQ_FIRST(&m->members)) typed[n++] = m;
		}
		exc = note_identifiers(&rarg, expr) ? NULL
			: asn1p_expr_clone_with_resolver(expr, resolve_expr,
							 &rarg);
		while(n) set_typed_field(typed[--n], 0);
		free(typed);
	}
	free(rarg.identifiers);
	rarg.identifiers = NULL;
	rarg.identifiers_count = 0;
	free(rarg.braced_identifiers);
	rarg.braced_identifiers = NULL;
	rarg.braced_identifiers_count = 0;
	rarg.bind_braced_values = 0;
	if(!exc) return NULL;
	/*
	 * "V{T} T ::= {...}": the whole definition is the dummy, and the copy
	 * of the actual which takes its place is still a child of the list of
	 * actual parameters; the instance stands on its own.
	 */
	exc->parent_expr = NULL;
	/*
	 * An instance which only the actual parameters of "Vs { 4 }" tell from
	 * one that has the name already is named as other specializations are.
	 */
	for(npspecs = 0; rarg.resolved_name
			&& npspecs < expr->specializations.pspecs_count;
			npspecs++) {
		const struct asn1p_pspec_s *o =
			&expr->specializations.pspec[npspecs];
		if(!strcmp(o->my_clone->Identifier, rarg.resolved_name)
		   && !asn1p_expr_compare(rhs_pspecs, o->rhs_pspecs))
			rarg.resolved_name = NULL;
	}
	if(rarg.resolved_name) {
		free(exc->Identifier);
		exc->Identifier = strdup(rarg.resolved_name);
		exc->_lineno = 0;
	}
	rpc = asn1p_expr_clone_with_actuals(rhs_pspecs, 0);
	assert(rpc);

	/*
	 * Create a new specialization.
	 */
	npspecs = expr->specializations.pspecs_count;
	if(!arg->opaque_instances) {
		p = realloc(expr->specializations.pspec,
				(npspecs + 1) * sizeof(expr->specializations.pspec[0]));
		assert(p);
		expr->specializations.pspec = p;
		pspec = &expr->specializations.pspec[npspecs];
		memset(pspec, 0, sizeof *pspec);
		pspec->rhs_pspecs = rpc;
		pspec->my_clone = exc;
	}
	exc->spec_index = npspecs;
	exc->spec_parent = parent;
	if(!exc->rhs_pspecs) {
		exc->rhs_pspecs = asn1p_expr_clone_with_resolver(rhs_pspecs,
						resolve_expr, &rarg);
		if(exc->rhs_pspecs)
			exc->rhs_pspecs->_mark |= TM_PSPECS_INHERITED;
	}
	resolve_braced_pspecs(&rarg, exc->rhs_pspecs, nesting > 0, exc);

	/* Passing arguments to members and type references */

	target = TQ_FIRST(&expr->members);
	/* When the whole definition is a dummy, the members belong to
	 * the actual type. There are no template members to specialize. */
	TQ_FOR(m, &exc->members, next) {
		if(!target) break;
		/*
		 * A member that is a parameter (v X) became the actual
		 * parameter, with the actual parameters of its own if any
		 * (resolve_expr): it takes none of this specialization's.
		 */
		if(!m->rhs_pspecs && !is_dummy_reference(target, expr->lhs_params)) {
		m->rhs_pspecs = asn1p_expr_clone_with_resolver(exc->rhs_pspecs,
						resolve_expr, &rarg);
		/* The instance's actual parameters, not written at the member */
		if(m->rhs_pspecs)
			m->rhs_pspecs->_mark |= TM_PSPECS_INHERITED;
		}
		resolve_braced_pspecs(&rarg, m->rhs_pspecs,
			references_ancestor(m, expr, parent), m);
		resolve_braced_inside(&rarg, m, expr, parent);
		target = TQ_NEXT(target, next);
	}

	/* a value assignment whose type is a type parameter */
	if(substitute_dummy_type(&rarg, exc)) {
		errno = EPERM;
		return NULL;
	}

	/* "[n]" of a dummy value reference, now that n is known */
	if(asn1f_walk_tag_refs(exc, substitute_tag_number, &rarg)
	   || WITH_MODULE(exc->module, asn1f_resolve_tag_numbers(arg, exc))) {
		errno = EPERM;
		return NULL;
	}

	if(arg->opaque_instances) {
		asn1f_opaque_instance_t *entry = calloc(1, sizeof(*entry));
		asn1p_expr_t *saved = arg->expr;
		int ret;

		if(!entry) {
			asn1p_expr_free(exc);
			asn1p_expr_free(rpc);
			return NULL;
		}
		entry->definition = expr;
		entry->actuals = rpc;
		entry->instance = exc;
		entry->next = *arg->opaque_instances;
		*arg->opaque_instances = entry;
		arg->expr = exc;
		ret = WITH_MODULE(exc->module,
			asn1f_recurse_expr(arg, asn1f_fix_dereference_types));
		arg->expr = saved;
		if(ret < 0) {
			entry->failed = 1;
			errno = EPERM;
			return NULL;
		}
		return exc;
	}

	/*
	 * "P{ob.&v}" in the body, "ob" a dummy object (X.681 15.1, X.683
	 * 8.3): the instance of P shall have the value, "ob" means nothing
	 * there.
	 */
	if(body_actuals_of_dummy(arg, exc)) {
		errno = EPERM;
		return NULL;
	}

	/* Object set expressions of table constraints that name a parameter */
	if(asn1f_hoist_pspec(arg, expr, exc, rhs_pspecs)) {
		errno = EPERM;
		return NULL;
	}

	DEBUG("Forked new parameterization for %s", expr->Identifier);

	/* Commit */
	expr->specializations.pspecs_count = npspecs + 1;
	return exc;
}

/*
 * A lookup which only decides how instances are told apart says nothing:
 * what is wrong with a name is reported where the name is used.
 */
static void
unheard(int severity, const char *fmt, ...) {
    (void)severity;
    (void)fmt;
}

/* "PS { A }", PS a parameterized object set (X.683 9.2) */
static int
is_pset_instance(arg_t *arg, const asn1p_constraint_t *ct) {
    const asn1p_value_t *cs = ct->containedSubtype;
    asn1p_module_t *saved = arg->mod;
    void (*eh)(int, const char *, ...) = arg->eh;
    int ret;
    if(ct->type != ACT_EL_TYPE || !cs || cs->type != ATV_TYPE
       || !cs->value.v_type->rhs_pspecs || !cs->value.v_type->reference)
        return 0;
    if(ct->module) arg->mod = ct->module;
    arg->eh = unheard;
    ret = asn1f_ref_names_object_or_set(arg, cs->value.v_type->reference) == 1;
    arg->eh = eh;
    arg->mod = saved;
    return ret;
}

/*
 * The number that a value reference written as actual parameter of "Vs { n }"
 * stands for, so that "Vs { n }" and "Vs { 3 }" stay one instance.  Only where
 * the type which governs the parameter has no identifiers of its own which a
 * name could mean instead (X.680 19.12).
 */
/* The template of an instance, without a message where there is none */
static asn1p_expr_t *
quiet_template(arg_t *arg, const asn1p_expr_t *vt) {
    void (*eh)(int, const char *, ...) = arg->eh;
    asn1p_expr_t *tmpl;
    arg->eh = unheard;
    tmpl = WITH_MODULE(vt->module ? vt->module : arg->mod,
        find_param_template(arg,
            vt->reference->components[vt->reference->comp_count - 1].name));
    arg->eh = eh;
    return tmpl;
}

/* The same for the name of a set: two sets with the same contents are one */
static void
literal_set_actual(arg_t *arg, asn1p_expr_t *ap) {
    const asn1p_expr_t *set;
    void (*eh)(int, const char *, ...) = arg->eh;
    int saved = errno;
    if(ap->meta_type != AMT_TYPEREF || !ap->reference || ap->rhs_pspecs
       || ap->constraints || ap->reference->comp_count != 1)
        return;
    arg->eh = unheard;
    set = WITH_MODULE(ap->module ? ap->module : arg->mod,
        asn1f_lookup_symbol(arg, NULL, ap->reference));
    arg->eh = eh;
    errno = saved;
    if(set && set->meta_type == AMT_VALUESET && !set->lhs_params
       && set->constraints && set->module == ap->module) {
        ap->constraints = asn1p_constraint_clone(set->constraints);
        if(!ap->constraints) return;
        ap->meta_type = AMT_VALUESET;
        ap->expr_type = A1TC_VALUESET;
        asn1p_ref_free(ap->reference);
        ap->reference = NULL;
        free(ap->Identifier);
        ap->Identifier = NULL;
    }
}

/*
 * Whether the assignment has a use for its k-th parameter: "Vs { 3 }" and
 * "Vs { 4 }" are the same set where the body does not name the dummy.
 */
static int
parameter_used(const asn1p_expr_t *tmpl, int k) {
    abuf *body;
    int used;
    if(!tmpl || !tmpl->lhs_params || k >= tmpl->lhs_params->params_count
       || !tmpl->constraints)
        return 1;
    body = abuf_new();
    asn1print_constraint_append(body, tmpl->constraints);
    used = !body->buffer || ident_in_text(body->buffer, body->length,
                                tmpl->lhs_params->params[k].argument);
    abuf_free(body);
    return used;
}

static void
literal_actual(arg_t *arg, const asn1p_expr_t *tmpl, int k,
               asn1p_expr_t *ap) {
    const asn1p_expr_t *gt;
    asn1p_value_t *v;
    int hops, saved = errno;
    if(ap->meta_type != AMT_VALUE || !ap->value
       || ap->value->type != ATV_REFERENCED || !tmpl || !tmpl->lhs_params
       || k >= tmpl->lhs_params->params_count)
        return;
    gt = tmpl->lhs_params->params[k].governor_expr;
    if(!gt || gt->expr_type == A1TC_REFERENCE || TQ_FIRST(&gt->members))
        return;
    v = ap->value;
    for(hops = 0; v && v->type == ATV_REFERENCED && hops < 8; hops++) {
        asn1p_module_t *mod = v->value.reference->module
            ? v->value.reference->module : ap->module;
        asn1p_expr_t *sym;
        void (*eh)(int, const char *, ...) = arg->eh;
        arg->eh = unheard;
        sym = WITH_MODULE(mod ? mod : arg->mod,
            asn1f_lookup_symbol(arg, NULL, v->value.reference));
        arg->eh = eh;
        if(!sym || sym->meta_type != AMT_VALUE || sym->lhs_params) break;
        v = sym->value;
    }
    errno = saved;
    if(v && v->type == ATV_INTEGER) {
        asn1p_value_t *copy = asn1p_value_clone(v);
        if(copy) {
            asn1p_value_free(ap->value);
            ap->value = copy;
        }
    }
}

/* The reference "Vs { n }" with its value references written as numbers */
static asn1p_expr_t *
literal_instance(arg_t *arg, const asn1p_expr_t *vt) {
    asn1p_expr_t *copy = asn1p_expr_clone_with_actuals(
        (asn1p_expr_t *)(uintptr_t)vt, 0);
    asn1p_expr_t *ap, *tmpl = NULL;
    int k = 0, saved = errno;
    if(!copy || !copy->rhs_pspecs || !vt->reference) return copy;
    tmpl = quiet_template(arg, vt);
    errno = saved;
    TQ_FOR(ap, &copy->rhs_pspecs->members, next) {
        if(!parameter_used(tmpl, k)) {
            asn1p_value_free(ap->value);
            ap->value = NULL;
            asn1p_ref_free(ap->reference);
            ap->reference = NULL;
            asn1p_constraint_free(ap->constraints);
            ap->constraints = NULL;
            asn1p_expr_free(ap->rhs_pspecs);
            ap->rhs_pspecs = NULL;
            free(ap->Identifier);
            ap->Identifier = NULL;
            ap->meta_type = AMT_VALUE;
            ap->expr_type = A1TC_INVALID;
        } else {
            literal_actual(arg, tmpl, k, ap);
            literal_set_actual(arg, ap);
        }
        k++;
    }
    return copy;
}

/* An actual parameter which is a value or a type */
static int
has_value_actual(const asn1p_expr_t *pspecs) {
    const asn1p_expr_t *ap;
    if(!pspecs) return 0;
    TQ_FOR(ap, &pspecs->members, next)
        if(ap->meta_type == AMT_TYPE
           || (ap->meta_type == AMT_VALUE && ap->value
               && ap->value->type != ATV_UNPARSED)
           || has_value_actual(ap->rhs_pspecs))
            return 1;
    return 0;
}

/*
 * Whether two actual parameters which asn1p_expr_compare() takes for one,
 * as it tells "Vs { 3 }" and "Vs { 4 }" by the name "Vs" alone, are one
 * (X.683 9.7).
 */
enum instance_verdict {
    IV_SAME,
    IV_DIFFERENT,
    IV_UNKNOWN      /* not decided without the generated result */
};

/* The first "Vs { ... }" or "PS { ... }" in the constraint, or NULL */
static const asn1p_constraint_t *
first_instance(const asn1p_constraint_t *ct) {
    const asn1p_constraint_t *r;
    unsigned i;
    if(!ct) return NULL;
    if(ct->type == ACT_EL_TYPE && ct->containedSubtype
       && ct->containedSubtype->type == ATV_TYPE
       && ct->containedSubtype->value.v_type->rhs_pspecs
       && ct->containedSubtype->value.v_type->reference)
        return ct;
    for(i = 0; i < ct->el_count; i++)
        if((r = first_instance(ct->elements[i])))
            return r;
    return NULL;
}

/* The assignment that "Vs { ... }" instantiates, or NULL */
static const asn1p_expr_t *
instance_template(arg_t *arg, const asn1p_expr_t *vt) {
    const asn1p_expr_t *tmpl;
    int saved = errno;
    tmpl = quiet_template(arg, vt);
    errno = saved;
    return tmpl;
}

static int expand_value_set(arg_t *arg, asn1p_constraint_t **ctp, int depth);

/* The set of values that "Vs { a }" stands for, or NULL */
static asn1p_constraint_t *
instance_values(arg_t *arg, const asn1p_expr_t *vt, int depth) {
    const asn1p_expr_t *tmpl = instance_template(arg, vt);
    asn1p_expr_t *copy, *bindings, *ap;
    asn1p_constraint_t *ct = NULL;
    int k = 0, ok = 1;

    /* a value set of INTEGER; other forms are not evaluated here */
    if(depth > 8 || !tmpl || tmpl->expr_type != ASN_BASIC_INTEGER
       || !tmpl->constraints)
        return NULL;
    copy = literal_instance(arg, vt);
    bindings = asn1p_expr_new(vt->_lineno, vt->module);
    if(!copy || !copy->rhs_pspecs || !bindings) ok = 0;
    if(ok) TQ_FOR(ap, &copy->rhs_pspecs->members, next) {
        asn1p_expr_t *b;
        if(k >= tmpl->lhs_params->params_count) { ok = 0; break; }
        if(!parameter_used(tmpl, k)) { k++; continue; }
        if(ap->meta_type != AMT_VALUE || !ap->value
           || ap->value->type != ATV_INTEGER
           || !(b = asn1p_expr_new(ap->_lineno, ap->module))) {
            ok = 0;
            break;
        }
        b->Identifier = strdup(tmpl->lhs_params->params[k++].argument);
        b->value = asn1p_value_clone(ap->value);
        asn1p_expr_add(bindings, b);
    }
    if(ok) {
        ct = asn1p_constraint_clone(tmpl->constraints);
        if(ct && (bind_set_values(ct, bindings)
                  || expand_value_set(arg, &ct, depth + 1))) {
            asn1p_constraint_free(ct);
            ct = NULL;
        }
    }
    asn1p_expr_free(copy);
    asn1p_expr_free(bindings);
    return ct;
}

/*
 * Put the values of each instance in its place and check that only numbers,
 * ranges and set arithmetic are left.  -1 where the set is not evaluated.
 */
static int
expand_value_set(arg_t *arg, asn1p_constraint_t **ctp, int depth) {
    asn1p_constraint_t *ct = *ctp;
    const asn1p_value_t *v[3];
    unsigned i;
    if(!ct) return -1;
    switch(ct->type) {
    case ACT_EL_TYPE: {
        asn1p_constraint_t *values;
        if(first_instance(ct) != ct) return -1;
        values = instance_values(arg, ct->containedSubtype->value.v_type,
                                 depth);
        if(!values) return -1;
        asn1p_constraint_free(ct);
        *ctp = values;
        return 0;
    }
    case ACT_EL_VALUE:
    case ACT_EL_RANGE:
    case ACT_EL_LLRANGE:
    case ACT_EL_RLRANGE:
    case ACT_EL_ULRANGE:
    case ACT_CA_SET:
    case ACT_CA_CSV:
    case ACT_CA_UNI:
    case ACT_CA_INT:
    case ACT_CA_EXC:
        break;
    default:        /* "...", SIZE, FROM and the like */
        return -1;
    }
    v[0] = ct->value;
    v[1] = ct->range_start;
    v[2] = ct->range_stop;
    for(i = 0; i < 3; i++)
        if(v[i] && v[i]->type != ATV_INTEGER && v[i]->type != ATV_MIN
           && v[i]->type != ATV_MAX)
            return -1;
    for(i = 0; i < ct->el_count; i++)
        if(expand_value_set(arg, &ct->elements[i], depth))
            return -1;
    return 0;
}

static int
same_edge(const asn1cnst_edge_t *a, const asn1cnst_edge_t *b) {
    return a->type == b->type
           && (a->type != ARE_VALUE || a->value == b->value);
}

static int
same_range(const asn1cnst_range_t *a, const asn1cnst_range_t *b) {
    int i;
    if(!same_edge(&a->left, &b->left) || !same_edge(&a->right, &b->right)
       || a->el_count != b->el_count || a->extensible != b->extensible
       || a->empty_constraint != b->empty_constraint)
        return 0;
    for(i = 0; i < a->el_count; i++)
        if(!same_range(a->elements[i], b->elements[i]))
            return 0;
    return 1;
}

/* The two value sets, evaluated */
static enum instance_verdict
compare_value_sets(arg_t *arg, const asn1p_constraint_t *a,
                   const asn1p_constraint_t *b) {
    asn1p_constraint_t *ct[2];
    asn1cnst_range_t *r[2] = { NULL, NULL };
    enum instance_verdict ret = IV_UNKNOWN;
    int i;
    ct[0] = asn1p_constraint_clone((asn1p_constraint_t *)(uintptr_t)a);
    ct[1] = asn1p_constraint_clone((asn1p_constraint_t *)(uintptr_t)b);
    for(i = 0; i < 2; i++)
        if(ct[i] && !expand_value_set(arg, &ct[i], 0))
            r[i] = asn1constraint_compute_constraint_range("value set",
                ASN_BASIC_INTEGER, ct[i], ACT_EL_RANGE, 0, 0, CPR_noflags);
    if(r[0] && r[1] && !r[0]->incompatible && !r[1]->incompatible)
        ret = same_range(r[0], r[1]) ? IV_SAME : IV_DIFFERENT;
    for(i = 0; i < 2; i++) {
        asn1constraint_range_free(r[i]);
        asn1p_constraint_free(ct[i]);
    }
    return ret;
}

/*
 * The instances of parameterized object sets in two actual parameters. A form
 * which names one instance only, or gives it values or types, was not taken
 * before: those with other actual parameters are other sets.  Of the other
 * forms only equal ones are decided here.
 */
static enum instance_verdict
compare_object_sets(arg_t *arg, const asn1p_constraint_t *a,
                    const asn1p_constraint_t *b, int lone) {
    enum instance_verdict ret = IV_SAME;
    unsigned i;
    if(!a || !b) return IV_SAME;
    if(first_instance(a) == a && first_instance(b) == b) {
        const asn1p_expr_t *at = a->containedSubtype->value.v_type;
        const asn1p_expr_t *bt = b->containedSubtype->value.v_type;
        asn1p_expr_t *al = literal_instance(arg, at);
        asn1p_expr_t *bl = literal_instance(arg, bt);
        if(!al || !bl || asn1p_expr_compare(al, bl))
            ret = lone || has_value_actual(at->rhs_pspecs)
                       || has_value_actual(bt->rhs_pspecs)
                  ? IV_DIFFERENT : IV_UNKNOWN;
        asn1p_expr_free(al);
        asn1p_expr_free(bl);
        return ret;
    }
    for(i = 0; i < a->el_count && i < b->el_count; i++) {
        enum instance_verdict v = compare_object_sets(arg, a->elements[i],
            b->elements[i], lone && a->el_count == 1);
        if(v == IV_DIFFERENT) return v;
        if(v == IV_UNKNOWN) ret = v;
    }
    return ret;
}

static enum instance_verdict
compare_instances(arg_t *arg, const asn1p_constraint_t *a,
                  const asn1p_constraint_t *b) {
    const asn1p_constraint_t *ai = first_instance(a);
    const asn1p_constraint_t *bi = first_instance(b);
    const asn1p_expr_t *tmpl;
    if(!ai || !bi) return IV_SAME;
    tmpl = instance_template(arg, ai->containedSubtype->value.v_type);
    /* a parameterized value set type, not an object set */
    if(tmpl && tmpl->expr_type != A1TC_REFERENCE) {
        /* one text for both: one set, whatever it holds */
        if(!compare_object_sets(arg, a, b, 0))
            return IV_SAME;
        return compare_value_sets(arg, a, b);
    }
    return compare_object_sets(arg, a, b, 1);
}

/*
 * Whether equal notation makes equal types: not where AUTOMATIC TAGS or
 * EXTENSIBILITY IMPLIED of the two writers differ (X.683 9.8).
 */
static int
same_defaults(const asn1p_expr_t *a, const asn1p_expr_t *b) {
	const asn1p_expr_t *am, *bm;
	int differ = 0;

	if(a->module && b->module)
		differ = asn1p_expr_module_flags(a, a->module)
			^ asn1p_expr_module_flags(b, b->module);
	if((a->expr_type == ASN_CONSTR_SEQUENCE
	    || a->expr_type == ASN_CONSTR_SET
	    || a->expr_type == ASN_CONSTR_CHOICE)
	   && (differ & (MSF_AUTOMATIC_TAGS | MSF_EXTENSIBILITY_IMPLIED)))
		return 0;
	if(a->expr_type == ASN_BASIC_ENUMERATED
	   && (differ & MSF_EXTENSIBILITY_IMPLIED))
		return 0;
	for(am = TQ_FIRST(&a->members), bm = TQ_FIRST(&b->members); am && bm;
	    am = TQ_NEXT(am, next), bm = TQ_NEXT(bm, next))
		if(!same_defaults(am, bm)) return 0;
	if(a->rhs_pspecs && b->rhs_pspecs)
		return same_defaults(a->rhs_pspecs, b->rhs_pspecs);
	return 1;
}

static int
compare_specializations(arg_t *arg, const asn1p_expr_t *a,
                        const asn1p_expr_t *b) {
    /* NOT-A-NUMBER written twice is one value, so one instance */
    int prev = asn1p_value_set_nan_same(1);
    /* also once asn1f_strip_body_marks() has taken the marks out */
    int marked = asn1p_value_set_compare_marked(1);
    int ret = asn1p_expr_compare(a, b);
    if(ret == 0 && !same_defaults(a, b)) ret = -1;
    if(ret == 0) {
        const asn1p_expr_t *am = TQ_FIRST(&a->members);
        const asn1p_expr_t *bm = TQ_FIRST(&b->members);
        /*
         * Two types also where it is not decided: a shared type would take
         * the values of one instance only (X.683 9.7).
         */
        for(; am && bm; am = TQ_NEXT(am, next), bm = TQ_NEXT(bm, next)) {
            if(compare_instances(arg, am->constraints, bm->constraints)
               != IV_SAME)
                ret = -1;
        }
    }
    asn1p_value_set_compare_marked(marked);
    asn1p_value_set_nan_same(prev);
    return ret;
}

/* Automatic tagging is selected from the template's root components. */
static int
dummy_gets_automatic_tag(const asn1p_expr_t *expr) {
	const asn1p_expr_t *parent = expr->parent_expr;
	const asn1p_expr_t *member;
	int extension = 0;

	if(!parent || !(asn1p_expr_module_flags(parent, parent->module)
			& MSF_AUTOMATIC_TAGS))
		return 0;
	if(asn1f_is_ext_group(parent)) parent = parent->parent_expr;
	if(parent->expr_type != ASN_CONSTR_SEQUENCE
	   && parent->expr_type != ASN_CONSTR_SET
	   && parent->expr_type != ASN_CONSTR_CHOICE)
		return 0;
	TQ_FOR(member, &parent->members, next) {
		if(member->expr_type == A1TC_EXTENSIBLE) {
			extension = !extension;
		} else if(!extension && member->tag.tag_class != TC_NOCLASS) {
			return 0;
		}
	}
	return 1;
}

/*
 * Give an actual its own type in the actual's module.
 * Its tag keeps that environment, including when an explicit dummy tag
 * wraps the actual's entire encoding.
 */
asn1p_expr_t *
asn1f_reference_actual(asn1p_expr_t *actual, int lineno) {
	asn1p_module_t *module = actual->module;
	asn1p_expr_t *ref = asn1p_expr_new(lineno, module);
	char name[64];
	unsigned index = 0;

	if(!ref) return NULL;
	do {
		snprintf(name, sizeof(name), "%s-%d-%u",
			actual->meta_type == AMT_VALUE ? "actual" :
			actual->tag.tag_class == TC_NOCLASS ? "Actual" : "TaggedActual",
			lineno, ++index);
	} while(genhash_get(module->members_hash, name));
	ref->meta_type = AMT_TYPEREF;
	ref->expr_type = A1TC_REFERENCE;
	ref->reference = asn1p_ref_new(lineno, module);
	if(!ref->reference || asn1p_ref_add_component(ref->reference, name, RLT_UNKNOWN)) {
		asn1p_expr_free(ref);
		return NULL;
	}
	free(actual->Identifier);
	actual->Identifier = strdup(name);
	if(!actual->Identifier) {
		asn1p_expr_free(ref);
		return NULL;
	}
	actual->parent_expr = NULL;
	actual->_actual = 1;
	asn1p_module_member_add(module, actual);
	return ref;
}

/* The same for a dummy value reference written as *v.  -1 on no memory. */
static int
substitute_value(resolver_arg_t *rarg, asn1p_value_t **v) {
	asn1p_expr_t *target;
	asn1p_value_t *copy;

	if(!*v || (*v)->type != ATV_REFERENCED) return 0;
	target = find_target_specialization_byref(rarg, (*v)->value.reference);
	if(!target || target->meta_type != AMT_VALUE || !target->value)
		return 0;
	copy = asn1p_value_clone(target->value);
	if(!copy) return -1;
	asn1p_value_free(*v);
	*v = copy;
	return 1;
}

/*
 * A tag number which is a dummy reference of the enclosing template takes the
 * actual value (X.683 9.7), with the meaning which it had where it was
 * written.
 */
static int
substitute_tag_number(asn1p_expr_t *expr, struct asn1p_value_s **number_ref,
		      asn1c_integer_t *tag_value, void *key) {
	resolver_arg_t *rarg = key;
	asn1p_expr_t *target;
	arg_t *arg = rarg->arg;
	asn1p_value_t *copy;

	if((*number_ref)->type != ATV_REFERENCED) return 0;
	target = find_target_specialization_byref(
		rarg, (*number_ref)->value.reference);
	if(!target || target->meta_type != AMT_VALUE || !target->value)
		return 0;
	copy = asn1p_value_clone(target->value);
	if(!copy) return -1;
	if(copy->type == ATV_REFERENCED && !copy->value.reference->module)
		copy->value.reference->module = target->module;
	*number_ref = copy;
	/* now: its name may be that of a dummy (X.683 9.7, 9.8) */
	return WITH_MODULE(target->module,
		asn1f_resolve_actual_tag_number(expr, number_ref, tag_value,
						arg));
}

/*
 * Put the actual parameters of the enclosing template in the place of its
 * dummy references named in the element sets of *ctp (X.683 9.8).  How many,
 * -1 on no memory.
 */
static int
substitute_elements(resolver_arg_t *rarg, asn1p_constraint_t **ctp) {
	asn1p_constraint_t *ct = *ctp;
	asn1p_value_t **values[3];
	unsigned int i;
	int n = 0, in;

	if(!ct) return 0;
	if(ct->type == ACT_EL_TYPE) {
		asn1p_expr_t *target;
		asn1p_constraint_t *copy;

		if(!ct->containedSubtype || ct->containedSubtype->type != ATV_TYPE
		   || !ct->containedSubtype->value.v_type->reference)
			return 0;
		target = find_target_specialization_byvalueset(rarg, ct);
		if(!target || target->meta_type != AMT_VALUESET
		   || !target->constraints)
			return 0;
		copy = asn1p_constraint_clone(target->constraints);
		if(!copy) return -1;
		asn1p_constraint_free(ct);
		*ctp = copy;
		return 1;
	}
	values[0] = &ct->value;
	values[1] = &ct->range_start;
	values[2] = &ct->range_stop;
	for(i = 0; i < 3; i++) {
		in = substitute_value(rarg, values[i]);
		if(in < 0) return -1;
		n += in;
	}
	for(i = 0; i < ct->el_count; i++) {
		in = substitute_elements(rarg, &ct->elements[i]);
		if(in < 0) return -1;
		n += in;
	}
	return n;
}

/*
 * A value set actual parameter which is made of others and a dummy reference
 * of the enclosing template ({ Ws | 5 }).  NULL: nothing to replace.
 */
static asn1p_expr_t *
substitute_in_union(resolver_arg_t *rarg, asn1p_expr_t *expr) {
	asn1p_expr_t *copy = asn1p_expr_clone(expr, 0);

	if(copy && substitute_elements(rarg, &copy->constraints) > 0)
		return copy;
	asn1p_expr_free(copy);
	errno = ESRCH;
	return NULL;
}

/* A lookup which only asks what a written name means */
static asn1p_expr_t *
note_lookup(resolver_arg_t *rarg, asn1p_module_t *mod, const asn1p_ref_t *ref) {
	arg_t *arg = rarg->arg;
	void (*eh)(int, const char *, ...) = arg->eh;
	int saved = errno;
	asn1p_expr_t *found;

	arg->eh = unheard;
	found = WITH_MODULE(mod ? mod : arg->mod,
		asn1f_lookup_symbol(arg, NULL, ref));
	arg->eh = eh;
	errno = saved;
	return found;
}

/* The parameterized assignment which a name with actual parameters means */
static asn1p_expr_t *
note_template(resolver_arg_t *rarg, asn1p_module_t *mod,
		const asn1p_ref_t *ref) {
	arg_t *arg = rarg->arg;
	const char *name = ref->components[ref->comp_count - 1].name;
	asn1p_expr_t *found = NULL;
	int saved = errno;
	int hops;

	if(!mod) mod = arg->mod;
	if(ref->comp_count == 2)
		mod = asn1f_lookup_module(arg, ref->components[0].name, NULL);
	else if(ref->comp_count != 1)
		mod = NULL;
	for(hops = 0; mod && !found && hops < 10; hops++) {
		found = asn1f_lookup_in_module(mod, name);
		if(!found) mod = asn1f_lookup_in_imports(arg, mod, name);
	}
	errno = saved;
	return found && found->lhs_params ? found : NULL;
}

static const struct note_scope *
new_note_scope(resolver_arg_t *rarg, const asn1p_paramlist_t *params,
		const asn1p_expr_t *actuals, const struct note_scope *outer) {
	struct note_scope *s;

	if(rarg->scopes_count >= ASN1F_NOTE_SCOPES) return NULL;
	s = &rarg->scopes[rarg->scopes_count++];
	s->params = params;
	s->actuals = actuals;
	s->outer = outer;
	return s;
}

/*
 * The type which the notation written for "type" means: through references,
 * with the actual parameter in the place of a type dummy.  *scope tells the
 * dummies which type may name, and then those for the type returned.
 * NULL: not known.  The caller takes back rarg->scopes_count when done.
 */
static asn1p_expr_t *
notation_type(resolver_arg_t *rarg, asn1p_expr_t *type,
		const struct note_scope **scope) {
	int hops;

	for(hops = 0; type && hops < 32; hops++) {
		const asn1p_ref_t *ref = type->reference;
		asn1p_expr_t *next = NULL;

		if(type->expr_type != A1TC_REFERENCE || !ref) return type;
		if(*scope && ref->comp_count == 1) {
			asn1p_expr_t *actual =
				TQ_FIRST(&(*scope)->actuals->members);
			int i;
			for(i = 0; actual && i < (*scope)->params->params_count;
			    i++, actual = TQ_NEXT(actual, next)) {
				if(strcmp((*scope)->params->params[i].argument,
					  ref->components[0].name))
					continue;
				next = actual;
				*scope = (*scope)->outer;
				break;
			}
		}
		if(!next && type->rhs_pspecs) {
			next = note_template(rarg, type->module, ref);
			/* the members of an instance name its dummies */
			*scope = next ? new_note_scope(rarg, next->lhs_params,
						type->rhs_pspecs, *scope)
				: NULL;
		} else if(!next) {
			next = note_lookup(rarg, type->module, ref);
			*scope = NULL;
			if(next && next->meta_type == AMT_OBJECTFIELD)
				next = TQ_FIRST(&next->members);
		}
		type = next;
	}
	return NULL;
}

static int
has_identifier(const asn1p_expr_t *t, const char *name) {
	const asn1p_expr_t *m;

	if(t->expr_type != ASN_BASIC_ENUMERATED
	   && t->expr_type != ASN_BASIC_INTEGER
	   && t->expr_type != ASN_BASIC_BIT_STRING)
		return 0;
	TQ_FOR(m, &t->members, next)
		if(m->expr_type == A1TC_UNIVERVAL && m->Identifier
		   && !strcmp(m->Identifier, name))
			return 1;
	return 0;
}

static int
add_identifier(resolver_arg_t *rarg, const asn1p_ref_t *ref) {
	const asn1p_ref_t **list = realloc(rarg->identifiers,
		(rarg->identifiers_count + 1) * sizeof(*list));

	if(!list) return -1;
	rarg->identifiers = list;
	list[rarg->identifiers_count++] = ref;
	return 0;
}

static int
is_identifier_reference(const resolver_arg_t *rarg, const asn1p_ref_t *ref) {
	size_t k;

	for(k = 0; ref && k < rarg->identifiers_count; k++)
		if(rarg->identifiers[k] == ref) return 1;
	return 0;
}

/*
 * Note the references in a value written for "type" which are identifiers of
 * its NamedNumberList, Enumeration or NamedBitList: they are not the dummy of
 * that name (X.680 19.12, 20.11; X.683 8.4 NOTE).  -1 on no memory.
 */
static int
note_identifier(resolver_arg_t *rarg, asn1p_expr_t *type,
		const asn1p_value_t *v, const struct note_scope *scope) {
	size_t scopes = rarg->scopes_count;
	asn1p_expr_t *t, *m;
	int ret = 0;

	if(!v) return 0;
	t = notation_type(rarg, type, &scope);
	if(!t) {
		;
	} else if(v->type == ATV_CHOICE_IDENTIFIER) {
		TQ_FOR(m, &t->members, next) {
			if(m->Identifier && !strcmp(m->Identifier,
					v->value.choice_identifier.identifier)) {
				ret = note_identifier(rarg, m,
					v->value.choice_identifier.value, scope);
				break;
			}
		}
	} else if(v->type == ATV_REFERENCED
		  && v->value.reference->comp_count == 1
		  && has_identifier(t, v->value.reference->components[0].name)) {
		ret = add_identifier(rarg, v->value.reference);
	}
	rarg->scopes_count = scopes;
	return ret;
}

/*
 * The names which a braced actual parameter has of the identifiers of its
 * governing type ({ n | 5 }) are not bound to the dummies of those names.
 */
static int
note_braced(resolver_arg_t *rarg, asn1p_expr_t *type, const asn1p_value_t *v,
		const struct note_scope *scope) {
	size_t scopes = rarg->scopes_count;
	asn1p_expr_t *t = notation_type(rarg, type, &scope);
	int i, ret = 0;

	for(i = 0; t && i < rarg->lhs_params->params_count; i++) {
		const char *name = rarg->lhs_params->params[i].argument;
		struct note_braced *list;

		if(!name || !has_identifier(t, name)
		   || !asn1f_braced_mentions(v, name))
			continue;
		list = realloc(rarg->braced_identifiers,
			(rarg->braced_identifiers_count + 1) * sizeof(*list));
		if(!list) {
			ret = -1;
			break;
		}
		rarg->braced_identifiers = list;
		list[rarg->braced_identifiers_count].value = v;
		list[rarg->braced_identifiers_count].name = name;
		rarg->braced_identifiers_count++;
	}
	rarg->scopes_count = scopes;
	return ret;
}

/* The component of that name, those of COMPONENTS OF among them */
static asn1p_expr_t *
note_component(resolver_arg_t *rarg, asn1p_expr_t *type, const char *name,
		const struct note_scope **scope, int depth) {
	asn1p_expr_t *m, *found;

	if(depth > 16) return NULL;
	TQ_FOR(m, &type->members, next) {
		if(m->expr_type == A1TC_COMPONENTS_OF) {
			const struct note_scope *s = *scope;
			asn1p_expr_t *of = TQ_FIRST(&m->members);
			of = of ? notation_type(rarg, of, &s) : NULL;
			found = of ? note_component(rarg, of, name, &s,
						depth + 1) : NULL;
			if(found) {
				*scope = s;
				return found;
			}
		} else if(asn1f_is_ext_group(m)) {
			found = note_component(rarg, m, name, scope, depth + 1);
			if(found) return found;
		} else if(m->Identifier && !strcmp(m->Identifier, name)) {
			return m;
		}
	}
	return NULL;
}

static int note_actuals(resolver_arg_t *rarg, asn1p_expr_t *use,
		const struct note_scope *scope);

static int
note_constraint_identifiers(resolver_arg_t *rarg, asn1p_expr_t *type,
		const asn1p_constraint_t *ct, const struct note_scope *scope) {
	size_t scopes = rarg->scopes_count;
	asn1p_expr_t *t;
	unsigned int i, j;
	int ret = 0;

	if(!ct) return 0;
	/* A size is an INTEGER, an alphabet is of the characters, and what
	 * CONTAINING names is another type. */
	switch(ct->type) {
	case ACT_CT_SIZE:
	case ACT_CT_FROM:
	case ACT_CT_CTNG:
	case ACT_CT_PATTERN:
		/* the bounds there are not of this type */
		return 0;
	case ACT_CT_WCOMP:
		/* the constraint is of the element type */
		t = notation_type(rarg, type, &scope);
		if(t && (t->expr_type == ASN_CONSTR_SEQUENCE_OF
			 || t->expr_type == ASN_CONSTR_SET_OF)
		   && TQ_FIRST(&t->members))
			for(i = 0; !ret && i < ct->el_count; i++)
				ret = note_constraint_identifiers(rarg,
					TQ_FIRST(&t->members), ct->elements[i],
					scope);
		break;
	case ACT_CT_WCOMPS:
		/* each constraint is of the type of its component */
		t = notation_type(rarg, type, &scope);
		for(i = 0; !ret && i < ct->el_count; i++) {
			const asn1p_constraint_t *nc = ct->elements[i];
			const struct note_scope *s = scope;
			const asn1p_ref_t *name;
			asn1p_expr_t *m;

			if(nc->type != ACT_EL_VALUE || !nc->value
			   || nc->value->type != ATV_REFERENCED
			   || nc->value->value.reference->comp_count != 1)
				continue;
			name = nc->value->value.reference;
			/* the name of a component is no reference */
			ret = add_identifier(rarg, name);
			m = t ? note_component(rarg, t, name->components[0].name,
						&s, 0) : NULL;
			for(j = 0; !ret && m && j < nc->el_count; j++)
				ret = note_constraint_identifiers(rarg, m,
							nc->elements[j], s);
		}
		break;
	default:
		/* the actual parameters of a set "Vs { n }" */
		if(ct->type == ACT_EL_TYPE && ct->containedSubtype
		   && ct->containedSubtype->type == ATV_TYPE
		   && ct->containedSubtype->value.v_type->rhs_pspecs
		   && note_actuals(rarg, ct->containedSubtype->value.v_type,
				scope))
			return -1;
		if(note_identifier(rarg, type, ct->value, scope)
		   || note_identifier(rarg, type, ct->range_start, scope)
		   || note_identifier(rarg, type, ct->range_stop, scope))
			return -1;
		for(i = 0; !ret && i < ct->el_count; i++)
			ret = note_constraint_identifiers(rarg, type,
						ct->elements[i], scope);
		break;
	}
	rarg->scopes_count = scopes;
	return ret;
}

static int note_expr(resolver_arg_t *rarg, asn1p_expr_t *expr,
		const struct note_scope *scope);

/*
 * The ActualParameterList of "use": a value or a set there is written for the
 * governor of the parameter which takes it (X.683 9.6, 9.8).
 */
static int
note_actuals(resolver_arg_t *rarg, asn1p_expr_t *use,
		const struct note_scope *scope) {
	size_t scopes = rarg->scopes_count;
	const struct note_scope *inner;
	asn1p_expr_t *tmpl, *ap;
	int k, ret = 0;

	if(!use->reference) return 0;
	tmpl = note_template(rarg, use->module, use->reference);
	inner = tmpl ? new_note_scope(rarg, tmpl->lhs_params, use->rhs_pspecs,
					scope) : NULL;
	ap = TQ_FIRST(&use->rhs_pspecs->members);
	for(k = 0; !ret && ap; k++, ap = TQ_NEXT(ap, next)) {
		const struct asn1p_param_s *pm;
		const struct note_scope *gs = NULL;
		asn1p_expr_t *gt = NULL;
		int j;

		/* a type actual has notation of its own */
		if(ap->meta_type == AMT_TYPE || ap->meta_type == AMT_TYPEREF)
			ret = note_expr(rarg, ap, scope);
		if(ret || !tmpl || k >= tmpl->lhs_params->params_count)
			continue;
		pm = &tmpl->lhs_params->params[k];
		if(pm->governor_expr
		   && pm->governor_expr->expr_type != A1TC_REFERENCE) {
			gt = pm->governor_expr;
			gs = inner;
		} else if(pm->governor) {
			asn1p_expr_t *a = TQ_FIRST(&use->rhs_pspecs->members);
			/* another dummy of the template (X.683 8.3, 8.4) */
			for(j = 0; a && j < tmpl->lhs_params->params_count;
			    j++, a = TQ_NEXT(a, next)) {
				if(j != k && pm->governor->comp_count == 1
				   && !strcmp(tmpl->lhs_params->params[j].argument,
						pm->governor->components[0].name))
					break;
			}
			if(a && j < tmpl->lhs_params->params_count) {
				gt = a;
				gs = scope;
			} else {
				gt = note_lookup(rarg, tmpl->module,
						pm->governor);
			}
		}
		if(!gt) continue;
		if(ap->meta_type == AMT_VALUE && ap->value) {
			ret = ap->value->type == ATV_UNPARSED
				? note_braced(rarg, gt, ap->value, gs)
				: note_identifier(rarg, gt, ap->value, gs);
		} else if(ap->meta_type == AMT_VALUESET) {
			ret = note_constraint_identifiers(rarg, gt,
						ap->constraints, gs);
		}
	}
	rarg->scopes_count = scopes;
	return ret;
}

/* Every DEFAULT, constraint, value and actual parameter of expr */
static int
note_expr(resolver_arg_t *rarg, asn1p_expr_t *expr,
		const struct note_scope *scope) {
	asn1p_expr_t *m;

	if(note_identifier(rarg, expr, expr->marker.default_value, scope)
	   || (expr->meta_type == AMT_VALUE
	       && expr->expr_type != A1TC_UNIVERVAL
	       && note_identifier(rarg, expr, expr->value, scope))
	   || note_constraint_identifiers(rarg, expr, expr->constraints, scope)
	   || (expr->rhs_pspecs && note_actuals(rarg, expr, scope)))
		return -1;
	TQ_FOR(m, &expr->members, next)
		if(note_expr(rarg, m, scope)) return -1;
	return 0;
}

static int
note_identifiers(resolver_arg_t *rarg, asn1p_expr_t *expr) {
	struct note_scope root = { rarg->lhs_params, rarg->rhs_pspecs, NULL };

	rarg->scopes_count = 0;
	return note_expr(rarg, expr, &root);
}

/*
 * "C.&Field" where C is a dummy reference for a class (no governor, X.683
 * 8.3 a): the class which is given takes its place.  NULL with ESRCH when
 * expr is not such a reference.
 */
static asn1p_expr_t *
substitute_dummy_class(resolver_arg_t *rarg, asn1p_expr_t *expr) {
	const asn1p_ref_t *ref = expr->reference;
	asn1p_expr_t *actual = TQ_FIRST(&rarg->rhs_pspecs->members);
	asn1p_expr_t *cls, *copy;
	const asn1p_ref_t *cref;
	const char *mod_name = NULL;	/* "Module.CLASS" */
	char *name;
	int i;

	errno = ESRCH;
	if(!ref || ref->comp_count != 2 || ref->components[1].name[0] != '&')
		return NULL;
	for(i = 0; actual && i < rarg->lhs_params->params_count;
	    i++, actual = TQ_NEXT(actual, next)) {
		const struct asn1p_param_s *p = &rarg->lhs_params->params[i];
		if(!p->governor && !p->governor_expr
		   && !strcmp(p->argument, ref->components[0].name))
			break;
	}
	if(!actual || i >= rarg->lhs_params->params_count
	   || actual->meta_type != AMT_TYPEREF
	   || actual->expr_type != A1TC_REFERENCE || actual->constraints
	   || !(cref = actual->reference) || cref->comp_count < 1
	   || cref->comp_count > 2
	   || cref->components[cref->comp_count - 1].name[0] == '&')
		return NULL;
	/* ExternalObjectClassReference (X.681 8, X.683 9.5) */
	if(cref->comp_count == 2) mod_name = cref->components[0].name;
	/* only a class: a type has no fields */
	cls = note_lookup(rarg, actual->module, cref);
	/* "CL2 ::= CL" */
	for(i = 0; cls && i < 16 && cls->meta_type != AMT_OBJECTCLASS
	    && cls->expr_type == A1TC_REFERENCE && cls->reference
	    && !cls->lhs_params; i++)
		cls = note_lookup(rarg, cls->module, cls->reference);
	errno = ESRCH;
	if(!cls || cls->meta_type != AMT_OBJECTCLASS) return NULL;
	copy = asn1p_expr_clone(expr, 0);
	name = strdup(cref->components[cref->comp_count - 1].name);
	if(!copy || !name) {
		asn1p_expr_free(copy);
		free(name);
		errno = ENOMEM;
		return NULL;
	}
	free(copy->reference->components[0].name);
	copy->reference->components[0].name = name;
	copy->reference->components[0].lex_type =
		cref->components[cref->comp_count - 1].lex_type;
	copy->reference->module = actual->module;
	/* CL means what it means where the actual is written */
	if((mod_name || actual->module != expr->module)
	   && !copy->reference->via_module) {
		copy->reference->via_module = strdup(mod_name ? mod_name
				: asn1p_module_name_of(actual->module));
		if(!copy->reference->via_module) {
			asn1p_expr_free(copy);
			errno = ENOMEM;
			return NULL;
		}
	}
	/* what expr has besides the reference is merged in by the caller */
	asn1p_constraint_free(copy->constraints);
	copy->constraints = NULL;
	asn1p_value_free(copy->marker.default_value);
	copy->marker.default_value = NULL;
	copy->tag.tag_class = TC_NOCLASS;
	return copy;
}

static asn1p_expr_t *
resolve_expr(asn1p_expr_t *expr_to_resolve, void *resolver_arg) {
	resolver_arg_t *rarg = resolver_arg;
	arg_t *arg = rarg->arg;
	asn1p_expr_t *expr;
	asn1p_expr_t *nex;

	DEBUG("Resolving %s (meta %d)",
		expr_to_resolve->Identifier, expr_to_resolve->meta_type);

	/*
	 * An identifier of a NamedNumberList, Enumeration or NamedBitList is
	 * no reference: a dummy does not hide it (X.683 8.4 NOTE).
	 */
	if(expr_to_resolve->expr_type == A1TC_UNIVERVAL) {
		errno = ESRCH;
		return NULL;
	}
	if(is_identifier_reference(rarg, expr_to_resolve->reference)
	   || (expr_to_resolve->meta_type == AMT_VALUE && expr_to_resolve->value
	       && expr_to_resolve->value->type == ATV_REFERENCED
	       && is_identifier_reference(rarg,
			expr_to_resolve->value->value.reference))) {
		errno = ESRCH;
		return NULL;
	}

	if(expr_to_resolve->meta_type == AMT_TYPEREF
	   && expr_to_resolve->reference
	   && expr_to_resolve->reference->comp_count == 2)
		return substitute_dummy_class(rarg, expr_to_resolve);

	if(expr_to_resolve->meta_type == AMT_TYPEREF) {
		expr = find_target_specialization_byref(rarg,
				expr_to_resolve->reference);
		if(!expr) return NULL;
	} else if(expr_to_resolve->meta_type == AMT_VALUE) {
		if(!expr_to_resolve->value) return NULL;
		if(rarg->bind_braced_values && expr_to_resolve->expr_type == A1TC_INVALID
		   && expr_to_resolve->value->type == ATV_UNPARSED)
			return bind_braced(rarg, expr_to_resolve->value);
		expr = find_target_specialization_bystr(rarg,
				expr_to_resolve->Identifier);
		if(!expr) return NULL;
	} else if(expr_to_resolve->meta_type == AMT_VALUESET) {
		assert(expr_to_resolve->constraints);
		if(expr_to_resolve->constraints->type != ACT_EL_TYPE)
			return substitute_in_union(rarg, expr_to_resolve);
		expr = find_target_specialization_byvalueset(rarg,
				expr_to_resolve->constraints);
		if(!expr) return NULL;
	} else {
		errno = ESRCH;
		return NULL;
	}

	DEBUG("Found target %s (%d/%x)",
		expr->Identifier, expr->meta_type, expr->expr_type);
	if(expr->meta_type == AMT_TYPE
	|| expr->meta_type == AMT_VALUE
	|| expr->meta_type == AMT_TYPEREF
	|| expr->meta_type == AMT_VALUESET) {
		DEBUG("Target is a simple type %s",
			ASN_EXPR_TYPE2STR(expr->expr_type));
		nex = asn1p_expr_clone_with_actuals(expr, 0);
		/*
		 * An actual parameter that is itself a specialization
		 * (Lst{Pair{Item}}) keeps its own actual parameters ({Item}).
		 */
		if(nex && expr->rhs_pspecs && !nex->rhs_pspecs)
			nex->rhs_pspecs = asn1p_expr_clone(expr->rhs_pspecs, 0);
		if(!nex) return NULL;
		if(expr_to_resolve->meta_type == AMT_TYPEREF && !rarg->target_governed) {
			/* When the parameter is the entire definition, keep the
			 * actual's members on a separate type, just as for a named
			 * actual. Constraints on the dummy apply to the reference. */
			if(nex->tag.tag_class != TC_NOCLASS
			   || (expr_to_resolve == rarg->original_expr
			       && TQ_FIRST(&nex->members))) {
				asn1p_expr_t *ref = asn1f_reference_actual(nex, expr_to_resolve->_lineno);
				if(!ref) {
					asn1p_expr_free(nex);
					errno = ENOMEM;
					return NULL;
				}
				nex = ref;
			}
			if(expr_to_resolve->tag.tag_class != TC_NOCLASS
			   || dummy_gets_automatic_tag(expr_to_resolve))
				nex->_mark |= TM_TYPE_DUMMY;
		}
		/* "a < X": the selection is made from the actual (X.683 9.8) */
		if(expr_to_resolve->selection) {
			char *old = nex->selection;
			size_t n = strlen(expr_to_resolve->selection)
				+ (old ? strlen(old) + 1 : 0) + 1;
			nex->selection = malloc(n);
			if(!nex->selection) {
				free(old);
				asn1p_expr_free(nex);
				errno = ENOMEM;
				return NULL;
			}
			snprintf(nex->selection, n, "%s%s%s",
				expr_to_resolve->selection,
				old ? " " : "", old ? old : "");
			free(old);
		}
		free(nex->Identifier);
		nex->Identifier = expr_to_resolve->Identifier
			? strdup(expr_to_resolve->Identifier) : 0;
		/*
		 * Name the specialization after its actual parameter only when the
		 * parameter has a governor (an object set, or a value set:
		 * ProtocolIE-Field {{ItemIEs}} becomes ItemIEs). A type parameter
		 * (T{X} ::= SEQUENCE { v X } as T{Item}) keeps the
		 * <T>_<line>P<index> name: Item would be the name of the type that
		 * is the parameter, which the specialization is not.
		 */
		if(expr->meta_type == AMT_TYPEREF && rarg->target_governed) {
			asn1p_ref_t *ref = expr->reference;
			rarg->resolved_name = ref->components[ref->comp_count - 1].name;
		} else if(expr->meta_type == AMT_VALUESET) {
			asn1p_constraint_t *ct = expr->constraints;
			/* an instance "PS { A }" is not the set PS: it gives the
			 * specialization no name, as a union does not */
			if(ct->type == ACT_EL_TYPE && !is_pset_instance(arg, ct)
			   && ct->containedSubtype->value.v_type->reference) {
				asn1p_ref_t *ref = ct->containedSubtype->value.v_type->reference;
				rarg->resolved_name = ref->components[ref->comp_count - 1].name;
			}
		}
		return nex;
	} else {
		FATAL("Feature not implemented for %s (%d/%x), "
			"please contact the asn1c author",
			rarg->original_expr->Identifier,
			expr->meta_type, expr->expr_type);
		errno = EPERM;
		return NULL;
	}

	return NULL;
}

static asn1p_expr_t *
find_target_specialization_byvalueset(resolver_arg_t *rarg, asn1p_constraint_t *ct) {
	asn1p_ref_t *ref;

	if (ct->type != ACT_EL_TYPE) return NULL;

	ref = ct->containedSubtype->value.v_type->reference;

	return find_target_specialization_byref(rarg, ref);
}

static asn1p_expr_t *
find_target_specialization_byref(resolver_arg_t *rarg, asn1p_ref_t *ref) {
	char *refstr;

	if(!ref || ref->comp_count != 1) {
		errno = ESRCH;
		return NULL;
	}

	refstr = ref->components[0].name;	/* T */

	return find_target_specialization_bystr(rarg, refstr);
}

static asn1p_expr_t *
find_target_specialization_bystr(resolver_arg_t *rarg, char *refstr) {
	arg_t *arg = rarg->arg;
	asn1p_expr_t *target;
	int i;

	if(!refstr) {
		errno = ESRCH;
		return NULL;
	}

	target = TQ_FIRST(&rarg->rhs_pspecs->members);
	for(i = 0; i < rarg->lhs_params->params_count;
			i++, target = TQ_NEXT(target, next)) {
		struct asn1p_param_s *param = &rarg->lhs_params->params[i];
		if(!target) break;

		if(strcmp(param->argument, refstr))
			continue;

		rarg->target_governed = (param->governor != NULL
					 || param->governor_expr != NULL);
		return target;
	}
	if(i != rarg->lhs_params->params_count) {
		FATAL("Parameterization of %s failed: "
			"parameters number mismatch",
				rarg->original_expr->Identifier);
		errno = EPERM;
		return NULL;
	}

	errno = ESRCH;
	return NULL;
}

/*
 * ParameterizedValue (X.683 9.2): the value p{ actuals } of a parameterized
 * value assignment (X.683 8.2) is replaced by the value of the assignment with
 * the actual parameters in the place of the dummy references (X.683 9.2 and
 * 9.6). The instance is a copy of the value, so a reference in the body of
 * the assignment is looked up where the value is used.
 */
static int expand_value_instances(arg_t *arg, asn1p_value_t *v, int depth);

/*
 * The text of an object imported from another module, or of its instance,
 * means other things where the set which names it is: the name is kept for
 * -E -F to print (X.681 12.3).
 */
int
asn1f_keep_object_name(arg_t *arg, asn1p_constraint_t *ct) {
	const asn1p_value_t *v = ct->value;
	const asn1p_module_t *mod = arg->expr->module;
	const asn1p_ref_t *ref;
	asn1p_xports_t *xp;
	asn1p_expr_t *tc;
	int imported = 0;

	if(ct->type != ACT_EL_VALUE || ct->written || !v
	   || v->type != ATV_REFERENCED || !mod
	   || arg->expr->meta_type != AMT_VALUESET)
		return 0;
	ref = v->value.reference;
	if(ref->comp_count == 2) {
		imported = strcmp(ref->components[0].name, mod->ModuleName) != 0;
	} else {
		TQ_FOR(xp, &mod->imports, xp_next) {
			TQ_FOR(tc, &xp->xp_members, next) {
				if(!strcmp(tc->Identifier, ref->components[0].name))
					imported = 1;
			}
		}
	}
	if(!imported) return 0;
	ct->written = asn1p_value_clone(ct->value);
	return ct->written ? 0 : -1;
}

static int
expand_constraint_instances(arg_t *arg, asn1p_constraint_t *ct, int depth) {
	unsigned int i;
	int ret = 0;
	if(!ct) return 0;
	if(asn1f_keep_object_name(arg, ct)) return -1;
	if(expand_value_instances(arg, ct->containedSubtype, depth)) ret = -1;
	if(expand_value_instances(arg, ct->value, depth)) ret = -1;
	if(expand_value_instances(arg, ct->range_start, depth)) ret = -1;
	if(expand_value_instances(arg, ct->range_stop, depth)) ret = -1;
	for(i = 0; i < ct->el_count; i++)
		if(expand_constraint_instances(arg, ct->elements[i], depth))
			ret = -1;
	return ret;
}

static int literalize_actual(arg_t *arg, asn1p_expr_t *ap,
                             const asn1p_expr_t *tmpl, int k,
                             const asn1p_expr_t *pspecs);
static const asn1p_value_t *g_root_value;
static asn1p_expr_t *g_root_type;
static asn1p_expr_t *find_param_template(arg_t *arg, const char *name);
static asn1p_expr_t *template_of_instance(arg_t *arg, const asn1p_expr_t *inst);
static asn1p_expr_t *typed_root(arg_t *arg, asn1p_expr_t *type);

static asn1p_expr_t *find_value_template(arg_t *arg, const char *name);

/*
 * Whether the text of a braced value has a name that is a parameterized value
 * assignment followed by braces: only then does it matter how the braces are
 * read, and the type is looked at.
 */
static int
text_names_template(arg_t *arg, const asn1p_value_t *v) {
	const char *b;
	size_t n, i, j, k;
	if(!v || v->type != ATV_UNPARSED || v->charlist_actuals
	   || !v->value.string.buf)
		return 0;
	b = (const char *)v->value.string.buf;
	n = (size_t)v->value.string.size;
	for(i = 0; i < n; i++) {
		char c = b[i];
		if(c == '"' || c == '\'') {
			for(i++; i < n && b[i] != c; i++) ;
			continue;
		}
		if(!islower((unsigned char)c)
		   || (i > 0 && (isalnum((unsigned char)b[i - 1])
				 || strchr("-_&@.", b[i - 1]))))
			continue;
		for(j = i; j < n && (isalnum((unsigned char)b[j]) || b[j] == '-'); j++)
			;
		for(k = j; k < n && isspace((unsigned char)b[k]); k++)
			;
		if(k < n && b[k] == '{') {
			char *name = strndup(b + i, j - i);
			int hit;
			if(!name) return 0;
			hit = find_value_template(arg, name) != NULL;
			free(name);
			if(hit) return 1;
		}
		i = j - 1;
	}
	return 0;
}

/*
 * The type that governs the k-th parameter of a parameterized assignment
 * (X.683 8.3: the Governor), seen from the module of the assignment, or NULL.
 */
static asn1p_expr_t *
param_governor_type(arg_t *arg, const asn1p_expr_t *tmpl, int k,
                    const asn1p_expr_t *pspecs) {
	const struct asn1p_param_s *pm;
	asn1p_expr_t *gt = NULL;
	int dummy = -1;
	if(!tmpl || !tmpl->lhs_params || k >= tmpl->lhs_params->params_count)
		return NULL;
	pm = &tmpl->lhs_params->params[k];
	if(pm->governor && pm->governor->comp_count == 1) {
		/* the governor is a dummy reference (X.683 8.3, 8.4) */
		int j;
		for(j = 0; j < tmpl->lhs_params->params_count; j++) {
			const char *a = tmpl->lhs_params->params[j].argument;
			if(j != k && a
			   && !strcmp(a, pm->governor->components[0].name))
				dummy = j;
		}
	}
	if(dummy >= 0) {
		const asn1p_expr_t *ap = pspecs ? TQ_FIRST(&pspecs->members) : NULL;
		int j;
		for(j = 0; ap && j < dummy; j++) ap = TQ_NEXT(ap, next);
		if(ap && ap->meta_type == AMT_TYPEREF && ap->reference) {
			int saved = errno;
			asn1p_module_t *am = ap->module ? ap->module : arg->mod;
			gt = WITH_MODULE(am,
				asn1f_lookup_symbol(arg, NULL, ap->reference));
			errno = saved;
		} else if(ap && ap->meta_type == AMT_TYPE) {
			gt = (asn1p_expr_t *)(uintptr_t)ap;
		}
	} else if(pm->governor) {
		int saved = errno;
		gt = WITH_MODULE(tmpl->module,
			asn1f_lookup_symbol(arg, NULL, pm->governor));
		errno = saved;
	} else if(pm->governor_expr) {
		gt = pm->governor_expr;
	}
	if(!gt) return NULL;
	if(gt->expr_type == A1TC_REFERENCE || gt->meta_type == AMT_TYPEREF) {
		int saved = errno;
		gt = WITH_MODULE(tmpl->module, asn1f_find_terminal_type(arg, gt));
		errno = saved;
	}
	return typed_root(arg, gt);
}

static int
expand_pspecs_instances_of(arg_t *arg, asn1p_expr_t *pspecs, int depth,
                           const asn1p_expr_t *tmpl) {
	asn1p_expr_t *ap;
	int ret = 0, k = 0;
	if(!pspecs) return 0;
	TQ_FOR(ap, &pspecs->members, next) {
		if(ap->meta_type == AMT_VALUE) {
			/*
			 * The governor of the parameter is the type of the
			 * value, so a name followed by braces in it is a
			 * component or a use by that type (X.683 8.3, 9.6).
			 */
			asn1p_expr_t *gt = text_names_template(arg, ap->value)
				? param_governor_type(arg, tmpl, k, pspecs) : NULL;
			const asn1p_value_t *sv = g_root_value;
			asn1p_expr_t *st = g_root_type;
			if(gt) { g_root_type = gt; g_root_value = ap->value; }
			if(expand_value_instances(arg, ap->value, depth))
				ret = -1;
			g_root_value = sv;
			g_root_type = st;
		}
		if(expand_constraint_instances(arg, ap->constraints, depth))
			ret = -1;
		if(literalize_actual(arg, ap, tmpl, k, pspecs))
			ret = -1;
		k++;
	}
	return ret;
}


/* The parameterized value assignment of that name (X.683 8.2), if any. */
static asn1p_expr_t *
find_value_template(arg_t *arg, const char *name) {
	asn1p_module_t *mod = arg->mod;
	int hops;
	for(hops = 0; mod && hops < 10; hops++) {
		asn1p_expr_t *ex = asn1f_lookup_in_module(mod, name);
		if(ex)
			return ex->lhs_params && ex->meta_type == AMT_VALUE
				? ex : NULL;
		mod = asn1f_lookup_in_imports(arg, mod, name);
	}
	return NULL;
}

/* The parameterized assignment that the instance is a specialization of. */
static asn1p_expr_t *
template_of_instance(arg_t *arg, const asn1p_expr_t *inst) {
	asn1p_module_t *mod;
	asn1p_expr_t *byname;
	if(inst->Identifier) {
		byname = find_param_template(arg, inst->Identifier);
		if(byname && is_specialization_of(arg, inst, byname))
			return byname;
	}
	if(!arg->asn) return NULL;
	TQ_FOR(mod, &arg->asn->modules, mod_next) {
		asn1p_expr_t *m;
		TQ_FOR(m, &mod->members, next) {
			if(m->lhs_params && is_specialization_of(arg, inst, m))
				return m;
		}
	}
	return NULL;
}

/*
 * The parameterized assignment which "p" or "M.p" names, whatever it
 * defines, without an instance of it.
 */
asn1p_expr_t *
asn1f_find_param_template(arg_t *arg, const asn1p_ref_t *name) {
	arg_t look = *arg;
	if(name->comp_count == 2) {
		look.mod = asn1f_lookup_module(arg, name->components[0].name,
			NULL);
		if(!look.mod) return NULL;
	} else if(name->comp_count != 1) {
		return NULL;
	}
	return find_param_template(&look,
		name->components[name->comp_count - 1].name);
}

/* The parameterized assignment of that name, whatever it defines. */
static asn1p_expr_t *
find_param_template(arg_t *arg, const char *name) {
	asn1p_module_t *mod = arg->mod;
	int hops;
	for(hops = 0; mod && hops < 10; hops++) {
		asn1p_expr_t *ex = asn1f_lookup_in_module(mod, name);
		if(ex)
			return ex->lhs_params ? ex : NULL;
		mod = asn1f_lookup_in_imports(arg, mod, name);
	}
	return NULL;
}

/*
 * The type whose structure decides how the braces of a value are read: not
 * a class (the settings of an object are read by the class, later), and a
 * type that is not known stays unknown.
 */
static asn1p_expr_t *
typed_root(arg_t *arg, asn1p_expr_t *type) {
	int saved = errno;
	asn1p_expr_t *tt = type;
	if(!tt) return NULL;
	if(tt->expr_type == A1TC_REFERENCE || tt->meta_type == AMT_TYPEREF)
		tt = asn1f_find_terminal_type(arg, tt);
	if(tt && (tt->meta_type == AMT_OBJECTCLASS || tt->meta_type == AMT_OBJECT
	   || tt->expr_type == A1TC_CLASSDEF || tt->expr_type == A1TC_INVALID
	   || tt->expr_type == A1TC_REFERENCE))
		tt = NULL;
	errno = saved;
	return tt ? type : NULL;
}

/* Append the text of an instance's value, as it is written in a value. */
static int
append_value_text(char **out, size_t *len, size_t *cap, const asn1p_value_t *v) {
	char tmp[64];
	const char *t = NULL;
	size_t n = 0, i, extra = 0;
	char *q;
	switch(v->type) {
	case ATV_INTEGER:
		/* an enumerator stays its name: a number is none (X.680 20.8) */
		snprintf(tmp, sizeof(tmp), "%s", asn1p_itoa(v->value.v_integer));
		t = v->enum_name ? v->enum_name : tmp;
		break;
	case ATV_NULL: t = "NULL"; break;
	case ATV_TRUE: t = "TRUE"; break;
	case ATV_FALSE: t = "FALSE"; break;
	case ATV_MIN: t = "MIN"; break;
	case ATV_MAX: t = "MAX"; break;
	case ATV_STRING:
		for(i = 0; i < (size_t)v->value.string.size; i++)
			if(v->value.string.buf[i] == '"') extra++;
		n = (size_t)v->value.string.size + extra + 2;
		break;
	case ATV_UNPARSED:
		if(v->charlist_actuals) return -1;
		t = (const char *)v->value.string.buf;
		break;
	case ATV_BITVECTOR:
	case ATV_REAL:
		t = asn1f_printable_value((asn1p_value_t *)(uintptr_t)v);
		break;
	case ATV_REFERENCED:
		if(v->pspecs) return -1;
		t = asn1f_printable_reference(v->value.reference);
		break;
	default:
		return -1;
	}
	if(v->type == ATV_STRING) {
		if(*len + n + 2 > *cap) {
			char *p = realloc(*out, *cap = (*len + n + 2) * 2);
			if(!p) return -1;
			*out = p;
		}
		q = *out + *len;
		*q++ = '"';
		for(i = 0; i < (size_t)v->value.string.size; i++) {
			if(v->value.string.buf[i] == '"') *q++ = '"';
			*q++ = (char)v->value.string.buf[i];
		}
		*q++ = '"';
		*len = (size_t)(q - *out);
		return 0;
	}
	n = strlen(t);
	if(*len + n + 2 > *cap) {
		char *p = realloc(*out, *cap = (*len + n + 2) * 2);
		if(!p) return -1;
		*out = p;
	}
	memcpy(*out + *len, t, n);
	*len += n;
	return 0;
}

/*
 * The text of a value that is not parsed here (a braced value, a character
 * string list, an object of an object set): each p{ actuals } of a
 * parameterized value assignment p written in it is replaced by the text of
 * the value of the instance. A name not given to such an assignment is left
 * as it is (it is a component name followed by a braced value).
 */
static int actual_text(arg_t *arg, int cross, const asn1p_value_t *bv,
                       char **out, size_t *len, size_t *cap, int in_list);

/*
 * The value being expanded and the type it is written for, when known: the
 * value of an assignment or of a DEFAULT. A name followed by a braced value
 * in a SEQUENCE or SET value is a component with its value (X.680 25.x, 27.x
 * NamedValue), not a use of a parameterized value assignment (X.683 9.2),
 * which is read where a value is expected only.
 */
struct lt_edit { size_t pos, len; char *text; };
struct lt_ctx {
	genhash_t *lists;
	arg_t *arg;
	asn1p_module_t *scope;
	const char *dummy_of;			/* names bound as actuals */
	asn1p_expr_t *protect;			/* the bindings (may be NULL) */
	struct lt_edit *edits;
	size_t n_edits, cap_edits;
	const char *text;
	int failed;
};

static size_t lt_token_end(const char *t, size_t i, size_t e);
static asn1p_expr_t *lt_terminal(struct lt_ctx *c, asn1p_expr_t *t);
static asn1p_expr_t *lt_member(struct lt_ctx *c, asn1p_expr_t *t, const char *name, size_t nl);

/* Mark in skip[] where a component name that is followed by braces starts. */
static void
mark_components(struct lt_ctx *c, asn1p_expr_t *type, const char *t, size_t s,
                size_t e, unsigned char *skip, int depth) {
	size_t i = s;
	if(depth > 32) return;
	while(i < e) {
		size_t tok_s[64], tok_e[64];
		int nt = 0, k, colon = -1;
		for(;;) {
			while(i < e && isspace((unsigned char)t[i])) i++;
			if(i >= e || t[i] == ',') break;
			if(t[i] == '-' && i + 1 < e && t[i + 1] == '-') {
				i += 2;
				while(i < e && t[i] != '\n'
				      && !(t[i] == '-' && i + 1 < e && t[i + 1] == '-'))
					i++;
				if(i < e && t[i] == '-') i += 2;
				continue;
			}
			if(nt == 64) return;
			tok_s[nt] = i;
			i = lt_token_end(t, i, e);
			if(i == tok_s[nt]) i++;
			tok_e[nt] = i;
			if(t[tok_s[nt]] == ':' && colon < 0) colon = nt;
			nt++;
		}
		if(i < e && t[i] == ',') i++;
		if(nt == 0) continue;
		{
			asn1p_expr_t *tt = lt_terminal(c, type), *vt = NULL;
			int first_value = 0;
			if(tt && (tt->expr_type == ASN_CONSTR_SEQUENCE
			    || tt->expr_type == ASN_CONSTR_SET
			    || tt->expr_type == ASN_CONSTR_CHOICE)
			   && islower((unsigned char)t[tok_s[0]])) {
				size_t j = tok_s[0], nl;
				while(j < tok_e[0] && (isalnum((unsigned char)t[j])
				      || t[j] == '-'))
					j++;
				nl = j - tok_s[0];
				vt = lt_member(c, tt, t + tok_s[0], nl);
				if(vt) {
					skip[tok_s[0]] = 1;
					first_value = 1;
					if(j < tok_e[0] && t[j] == '{') {
						/* name{ ... }: the braces are its value */
						mark_components(c, vt, t, j + 1, tok_e[0] - 1,
						                skip, depth + 1);
						continue;
					}
				}
			} else if(tt && (tt->expr_type == ASN_CONSTR_SEQUENCE_OF
				|| tt->expr_type == ASN_CONSTR_SET_OF)) {
				vt = TQ_FIRST(&tt->members);
			}
			if(colon >= 0) first_value = colon + 1;
			if(!vt) continue;
			for(k = first_value; k < nt; k++)
				if(t[tok_s[k]] == '{')
					mark_components(c, vt, t, tok_s[k] + 1, tok_e[k] - 1,
					                skip, depth + 1);
		}
	}
}

/*
 * Without a type: braces whose item has two or more words, the first a
 * name, hold components with their values; no ActualParameter looks like that.
 */
static int
looks_like_named_values(const char *t, size_t s, size_t e) {
	size_t i = s;
	while(i < e) {
		int nt = 0;
		size_t first = 0;
		for(;;) {
			size_t st;
			while(i < e && isspace((unsigned char)t[i])) i++;
			if(i >= e || t[i] == ',') break;
			st = i;
			i = lt_token_end(t, i, e);
			if(i == st) i++;
			if(nt == 0) first = st;
			if(nt == 1 && t[st] == ':') nt = 100;
			nt++;
		}
		if(i < e && t[i] == ',') i++;
		if(nt == 2 && islower((unsigned char)t[first])
		   && (t[first + 1] == ' ' || isalnum((unsigned char)t[first + 1])
		       || t[first + 1] == '-'))
			return 1;
		if(nt > 2 && nt < 100 && islower((unsigned char)t[first])) return 1;
	}
	return 0;
}

/*
 * Whether "M.p{" stands at b[at], p a parameterized value of module M: *brace
 * is the place of the "{".
 */
static int
external_template(arg_t *arg, const char *b, size_t n, size_t at,
		  size_t *brace) {
	char *mname, *name;
	size_t dot, j, k;
	asn1p_module_t *mod;
	asn1p_expr_t *t = NULL;

	for(dot = at; dot < n && (isalnum((unsigned char)b[dot])
				  || b[dot] == '-'); dot++)
		;
	if(dot + 1 >= n || b[dot] != '.' || !islower((unsigned char)b[dot + 1]))
		return 0;
	for(j = dot + 1; j < n && (isalnum((unsigned char)b[j]) || b[j] == '-');
	    j++)
		;
	for(k = j; k < n && isspace((unsigned char)b[k]); k++)
		;
	if(k >= n || b[k] != '{') return 0;
	/* names of any length; without memory the "M.p" stays as written */
	mname = strndup(b + at, dot - at);
	name = strndup(b + dot + 1, j - dot - 1);
	if(mname && name) {
		mod = asn1f_lookup_module(arg, mname, NULL);
		t = mod ? asn1f_lookup_in_module(mod, name) : NULL;
	}
	free(mname);
	free(name);
	if(!t || t->meta_type != AMT_VALUE || !t->lhs_params) return 0;
	*brace = k;
	return 1;
}

/*
 * The end of the field names ".&a.&b" which follow text[i], or i; *upper is
 * set when the last one starts with a capital.
 */
static size_t
field_names_end(const char *b, size_t n, size_t i, int *upper) {
	size_t end = i, k = i;
	for(;;) {
		while(k < n && isspace((unsigned char)b[k])) k++;
		if(k >= n || b[k] != '.') break;
		for(k++; k < n && isspace((unsigned char)b[k]); k++)
			;
		if(k + 1 >= n || b[k] != '&') break;
		*upper = isupper((unsigned char)b[k + 1]);
		for(k++; k < n && (isalnum((unsigned char)b[k]) || b[k] == '-');
		    k++)
			;
		end = k;
	}
	return end;
}

static int
expand_text_instances(arg_t *arg, asn1p_value_t *v, int depth) {
	const char *b = (const char *)v->value.string.buf;
	size_t n = (size_t)v->value.string.size;
	char *out = NULL;
	unsigned char *skip = NULL;
	size_t len = 0, cap = 0, i = 0, copied = 0;
	int changed = 0;

	if(g_root_type && v == g_root_value && n > 0
	   && (skip = calloc(n + 1, 1)) != NULL) {
		struct lt_ctx c;
		size_t s = 0, e = n;
		memset(&c, 0, sizeof(c));
		c.arg = arg; c.scope = arg->mod; c.text = b;
		while(s < e && isspace((unsigned char)b[s])) s++;
		while(e > s && isspace((unsigned char)b[e - 1])) e--;
		if(e > s + 1 && b[s] == '{' && b[e - 1] == '}')
			mark_components(&c, g_root_type, b, s + 1, e - 1, skip, 0);
		genhash_destroy(c.lists);
	}

	while(i < n) {
		size_t j, k;
		int d;
		char *name, *cand, *pp;
		asn1p_t *asn;
		asn1p_expr_t *ve;
		int rc;
		char c = b[i];
		/* "Asn1cBodyValue-M.p{" (ASN1F_BODY_VALUE): "M.p{" is read */
		const size_t mark = strlen(ASN1F_BODY_VALUE);
		size_t from;

		if(c == '"' || c == '\'') {
			i++;
			while(i < n && b[i] != c) i++;
			i++;
			continue;
		}
		if(c == '-' && i + 1 < n && b[i + 1] == '-') {
			i += 2;
			while(i < n && b[i] != '\n'
			      && !(b[i] == '-' && i + 1 < n && b[i + 1] == '-'))
				i++;
			if(i < n && b[i] == '-') i += 2;
			continue;
		}
		if(n - i > mark && !strncmp(b + i, ASN1F_BODY_VALUE, mark)) {
			for(j = i + mark; j < n && (isalnum((unsigned char)b[j])
			    || b[j] == '-'); j++)
				;
			if(j + 1 < n && b[j] == '.'
			   && islower((unsigned char)b[j + 1])) {
				for(j++; j < n && (isalnum((unsigned char)b[j])
				    || b[j] == '-'); j++)
					;
				for(k = j; k < n && isspace((unsigned char)b[k]); k++)
					;
				if(k < n && b[k] == '{') {
					char full[256];
					/* kept where M does not export p */
					snprintf(full, sizeof(full), "%.*s",
						(int)(j - i - mark), b + i + mark);
					from = asn1f_body_name_unexported(arg->asn,
						full) ? i : i + mark;
					goto braces;
				}
			}
			i = j;
			continue;
		}
		/* "M.p{": the value of module M (X.680 14.5, X.683 9.2) */
		if(isupper((unsigned char)c)
		   && (i == 0 || !(isalnum((unsigned char)b[i - 1])
				   || strchr("-_&@.", b[i - 1])))
		   && external_template(arg, b, n, i, &k)
		   && !(skip && skip[i])) {
			from = i;
			goto braces;
		}
		if(!islower((unsigned char)c)
		   || (i > 0 && (isalnum((unsigned char)b[i - 1])
				 || strchr("-_&@.", b[i - 1])))) {
			i++;
			continue;
		}
		for(j = i; j < n && (isalnum((unsigned char)b[j]) || b[j] == '-');
		    j++)
			;
		for(k = j; k < n && isspace((unsigned char)b[k]); k++)
			;
		if(k >= n || b[k] != '{' || (skip && skip[i])) {
			i = j;
			continue;
		}
		name = strndup(b + i, j - i);
		if(!name) goto fail;
		if(!find_value_template(arg, name)) {
			free(name);
			i = j;
			continue;
		}
		free(name);
		from = i;
	braces:
		/* the end of the braces */
		d = 0;
		for(j = k; j < n; j++) {
			if(b[j] == '"' || b[j] == '\'') {
				char q = b[j++];
				while(j < n && b[j] != q) j++;
			} else if(b[j] == '{') {
				d++;
			} else if(b[j] == '}' && --d == 0) {
				j++;
				break;
			}
		}
		if(d != 0) goto fail;
		/* "p{a}.&v" (X.681 15.1) is one value; "p{a}.&T" is a type
		 * and is read as it is */
		{
			int upper = 0;
			size_t end = field_names_end(b, n, j, &upper);
			if(upper) { i = end; continue; }
			j = end;
		}
		if(!skip && looks_like_named_values(b, k + 1, j - 1)) {
			i = k;	/* a component with a braced value */
			continue;
		}
		cand = strndup(b + from, j - from);
		if(!cand) goto fail;
		pp = malloc(strlen(cand) + 64);
		if(!pp) { free(cand); goto fail; }
		sprintf(pp, "M DEFINITIONS ::=\nBEGIN\nv NULL ::= %s\nEND\n", cand);
		asn = asn1p_parse_buffer(pp, (int)strlen(pp),
			arg->mod->source_file_name, arg->expr->_lineno,
			A1P_NOFLAGS);
		free(pp);
		if(!asn) {
			FATAL("Cannot parse the parameterized value %s at line "
			      "%d (X.683 9.2)", cand, arg->expr->_lineno);
			free(cand);
			goto fail;
		}
		free(cand);
		ve = TQ_FIRST(&asn->modules)
			? TQ_FIRST(&(TQ_FIRST(&asn->modules)->members)) : NULL;
		if(ve) asn1p_expr_set_source(ve, arg->mod, arg->expr->_lineno);
		rc = ve && ve->value && ve->value->type == ATV_REFERENCED
			? expand_value_instances(arg, ve->value, depth + 1) : -1;
		if(rc == 0) {
			if(!out) {
				cap = n * 2 + 64;
				out = malloc(cap);
				if(!out) { asn1p_delete(asn); goto fail; }
			}
			if(len + (i - copied) + 2 > cap) {
				char *p = realloc(out, cap = (len + n) * 2 + 64);
				if(!p) { asn1p_delete(asn); goto fail; }
				out = p;
			}
			memcpy(out + len, b + copied, i - copied);
			len += i - copied;
			int in_list;
			size_t pb = i, qa = j;
			while(pb > 0 && isspace((unsigned char)b[pb - 1])) pb--;
			while(qa < n && isspace((unsigned char)b[qa])) qa++;
			in_list = pb > 0 && (b[pb - 1] == '{' || b[pb - 1] == ',')
				&& qa < n && (b[qa] == ',' || b[qa] == '}');
			if(actual_text(arg, 0, ve->value, &out, &len, &cap,
			               in_list)) {
				FATAL("The value of the parameterized value "
				      "assignment used at line %d cannot be "
				      "written into a braced value (X.683 9.2)",
				      arg->expr->_lineno);
				rc = -1;
			}
		}
		asn1p_delete(asn);
		if(rc) goto fail;
		changed = 1;
		copied = i = j;
	}
	if(changed) {
		uint8_t *nb;
		if(len + (n - copied) + 2 > cap) {
			char *p = realloc(out, len + n + 2);
			if(!p) goto fail;
			out = p;
		}
		memcpy(out + len, b + copied, n - copied);
		len += n - copied;
		out[len] = '\0';
		nb = (uint8_t *)out;
		free(v->value.string.buf);
		v->value.string.buf = nb;
		v->value.string.size = (int)len;
		out = NULL;
	}
	free(out);
	free(skip);
	return 0;
fail:
	free(out);
	free(skip);
	return -1;
}


/*
 * The names in the body of a parameterized value assignment belong to the
 * module of the assignment, those in its actual parameters to the module that
 * uses it. When the two differ, the value references written as text are
 * replaced by their literal values, each in its own module, so that the text
 * that is put into the using module means what it meant where it was
 * written. A value that has no literal form is refused.
 */
/* the module whose text a value is being written into */
static asn1p_module_t *g_dest_mod;
/* The identifiers of the object text which localize_text() reads, or NULL */
static const uint8_t *g_text_identifiers;


static asn1p_expr_t *
lookup_value_in_scope(arg_t *arg, asn1p_module_t *mod, const char *name) {
	int hops;
	for(hops = 0; mod && hops < 10; hops++) {
		asn1p_expr_t *ex = asn1f_lookup_in_module(mod, name);
		/* an enumerator or a named number is no reference of the
		 * module (X.680 19.12, 20.11): the word stays as written */
		if(ex && ex->expr_type != A1TC_UNIVERVAL) return ex;
		mod = asn1f_lookup_in_imports(arg, mod, name);
	}
	return NULL;
}

/* Whether the value assignment is that of an information object */
static int
is_object(arg_t *arg, const asn1p_expr_t *v) {
	int hops;
	for(hops = 0; v && v->reference && v->module && hops < 16; hops++) {
		const asn1p_ref_t *r = v->reference;
		asn1p_module_t *m = r->module ? r->module : v->module;
		v = r->comp_count == 1 ? lookup_value_in_scope(arg, m,
				r->components[0].name) : NULL;
		if(v && v->meta_type == AMT_OBJECTCLASS) return 1;
	}
	return 0;
}

/* 0: no value assignment of that name, 1: literal text appended, -1: refused */
static const asn1p_expr_t *enumerator_of(const asn1p_expr_t *type,
                                         const char *name);

static int
scope_literal(struct lt_ctx *c, const char *name, size_t nl, char **out,
              size_t *len, size_t *cap, asn1p_value_t **vout) {
	arg_t *arg = c->arg;
	char *nm = strndup(name, nl);
	asn1p_expr_t *ex;
	asn1p_module_t *mod = c->scope;
	int hops;
	if(!nm) return -1;
	ex = lookup_value_in_scope(arg, mod, nm);
	if(!ex || ex->meta_type != AMT_VALUE || ex->lhs_params) {
		free(nm);
		return 0;
	}
	/*
	 * An information object has no literal form: it is named, with its
	 * module when that is not the one the text is read in.
	 */
	if(is_object(arg, ex)) {
		const char *m = ex->module->ModuleName;
		/* marked: the name of the module may be a word of the class's
		 * syntax */
		const char *mark = ex->module != g_dest_mod
			? ASN1F_BODY_TYPE : "";
		size_t n = strlen(mark) + strlen(m) + 1;
		if(vout) {
			free(nm);
			return 0;
		}
		if(*len + n + nl + 2 > *cap) {
			char *p = realloc(*out, *cap = (*len + n + nl) * 2 + 64);
			if(!p) { free(nm); return -1; }
			*out = p;
		}
		*len += snprintf(*out + *len, *cap - *len, "%s%s%s%s",
				mark, *mark ? m : "", *mark ? "." : "", nm);
		free(nm);
		return 1;
	}
	for(hops = 0; hops < 30 && ex->value
	    && ex->value->type == ATV_REFERENCED && !ex->value->pspecs; hops++) {
		const asn1p_ref_t *r = ex->value->value.reference;
		asn1p_expr_t *nx;
		if(r->comp_count != 1) break;
		nx = lookup_value_in_scope(c->arg, ex->module,
		                           r->components[0].name);
		if(!nx || nx->meta_type != AMT_VALUE || nx->lhs_params) break;
		ex = nx;
	}
	/* "v E ::= blue": the enumerator is what another module can write */
	if(!vout && ex->value && ex->value->type == ATV_REFERENCED
	   && !ex->value->pspecs && ex->value->value.reference->comp_count == 1) {
		const char *word = ex->value->value.reference->components[0].name;
		const asn1p_expr_t *t = WITH_MODULE(ex->module,
			asn1f_find_terminal_type(arg, ex));
		if(t && t->expr_type == ASN_BASIC_ENUMERATED
		   && enumerator_of(t, word)) {
			const size_t n = strlen(word);
			if(*len + n + 2 > *cap) {
				char *p = realloc(*out, *cap = (*len + n) * 2 + 64);
				if(!p) { free(nm); return -1; }
				*out = p;
			}
			memcpy(*out + *len, word, n + 1);
			*len += n;
			free(nm);
			return 1;
		}
	}
	if(!ex->value || ex->value->type == ATV_UNPARSED
	   || ex->value->type == ATV_REFERENCED
	   || (vout ? (*vout = asn1p_value_clone(ex->value)) == NULL
	            : append_value_text(out, len, cap, ex->value))) {
		FATAL("The value %s of module %s is used in a parameterized "
		      "value or in an actual parameter at line %d from "
		      "another module, and it has no literal form that can be "
		      "written there; give the value in place (X.683 9.2)",
		      nm, mod->ModuleName, c->arg->expr->_lineno);
		free(nm);
		return -1;
	}
	free(nm);
	return 1;
}

static int
lt_add(struct lt_ctx *c, size_t pos, size_t len, char *text) {
	if(c->n_edits == c->cap_edits) {
		size_t nc = c->cap_edits ? c->cap_edits * 2 : 16;
		struct lt_edit *p = realloc(c->edits, nc * sizeof(*p));
		if(!p) { free(text); return -1; }
		c->edits = p;
		c->cap_edits = nc;
	}
	c->edits[c->n_edits].pos = pos;
	c->edits[c->n_edits].len = len;
	c->edits[c->n_edits].text = text;
	c->n_edits++;
	return 0;
}

enum lt_mode { LT_PLAIN, LT_OID, LT_SKIP };

static int lt_range(struct lt_ctx *c, size_t s, size_t e, enum lt_mode mode,
                    asn1p_expr_t *type);

/* The type a value of the given type ends in, seen from the scope. */
static asn1p_expr_t *
lt_terminal(struct lt_ctx *c, asn1p_expr_t *t) {
	arg_t *arg = c->arg;
	if(!t) return NULL;
	if(t->expr_type == A1TC_REFERENCE || t->meta_type == AMT_TYPEREF)
		return WITH_MODULE(c->scope, asn1f_find_terminal_type(arg, t));
	return t;
}

static void
lt_free_list(void *list) {
	genhash_destroy(list);
}

static asn1p_expr_t *
lt_member(struct lt_ctx *c, asn1p_expr_t *t, const char *name, size_t nl) {
	asn1p_expr_t *m;
	char key[256];
	if(!t) return NULL;
	if(nl >= sizeof(key) || memchr(name, 0, nl)) goto scan;
	if(!c->lists)
		c->lists = genhash_new(cmpf_void, hashf_void, NULL, lt_free_list);
	if(c->lists) {
		genhash_t *list = genhash_get(c->lists, t);
		if(!list) {
			list = genhash_new(cmpf_string, hashf_string, NULL, NULL);
			if(!list) goto scan;
			TQ_FOR(m, &t->members, next) {
				if(m->Identifier && !genhash_get(list, m->Identifier)
				   && genhash_add(list, m->Identifier, m)) {
					genhash_destroy(list);
					goto scan;
				}
			}
			if(genhash_add(c->lists, t, list)) {
				genhash_destroy(list);
				goto scan;
			}
		}
		memcpy(key, name, nl);
		key[nl] = 0;
		return genhash_get(list, key);
	}
scan:
	TQ_FOR(m, &t->members, next)
		if(m->Identifier && strlen(m->Identifier) == nl
		   && !memcmp(m->Identifier, name, nl))
			return m;
	return NULL;
}

static int
lt_is_ident_start(char ch) { return ch >= 'a' && ch <= 'z'; }

/* the token that starts at i: its end, with strings and groups as one */
static size_t
lt_token_end(const char *t, size_t i, size_t e) {
	size_t j = i;
	if(t[j] == '"' || t[j] == '\'') {
		char q = t[j++];
		while(j < e && t[j] != q) j++;
		if(j < e) j++;
		while(j < e && (isalnum((unsigned char)t[j])))
			j++;			/* 'AB'H */
		return j;
	}
	if(t[j] == '{' || t[j] == '(') {
		int d = 0;
		for(; j < e; j++) {
			if(t[j] == '"' || t[j] == '\'') {
				char q = t[j++];
				while(j < e && t[j] != q) j++;
			} else if(t[j] == '{' || t[j] == '(') d++;
			else if((t[j] == '}' || t[j] == ')') && --d == 0) {
				j++;
				break;
			}
		}
		return j;
	}
	if(t[j] == ',' || t[j] == ':') return j + 1;
	while(j < e && !isspace((unsigned char)t[j]) && t[j] != ','
	      && t[j] != '"' && t[j] != '\'' && t[j] != ':') {
		if(t[j] == '{' || t[j] == '(') break;
		j++;
	}
	/* name{...}, name(...): one token */
	if(j < e && (t[j] == '{' || t[j] == '(')) j = lt_token_end(t, j, e);
	return j;
}

static int lt_range(struct lt_ctx *c, size_t s, size_t e,
	enum lt_mode mode, asn1p_expr_t *type);
static int lt_value_token(struct lt_ctx *c, size_t s, size_t e,
	enum lt_mode mode, asn1p_expr_t *type);

/* Whether the group t[s..e) is a value set: a union, intersection or range */
static int
lt_is_set(const char *t, size_t s, size_t e) {
	size_t i;
	int d = 0;
	for(i = s; i < e; i++) {
		if(t[i] == '"' || t[i] == '\'') {
			char q = t[i++];
			while(i < e && t[i] != q) i++;
		} else if(t[i] == '{') {
			d++;
		} else if(t[i] == '}') {
			d--;
		} else if(d == 1 && (t[i] == '|' || t[i] == '^'
			  || (t[i] == '.' && i + 1 < e && t[i + 1] == '.'))) {
			return 1;
		}
	}
	return 0;
}

/*
 * The names in a value set: each lowercase word is a value reference, but the
 * identifier of a CHOICE value and what follows the "." of "M.x".
 */
static int
lt_set(struct lt_ctx *c, size_t s, size_t e) {
	const char *t = c->text;
	size_t i = s, j, k;

	while(i < e) {
		if(t[i] == '"' || t[i] == '\'') {
			i = lt_token_end(t, i, e);
		} else if(t[i] == '-' && i + 1 < e && t[i + 1] == '-') {
			for(i += 2; i < e && t[i] != '\n'; i++)
				if(t[i] == '-' && i + 1 < e && t[i + 1] == '-') {
					i += 2;
					break;
				}
		} else if(t[i] == '{') {
			j = lt_token_end(t, i, e);
			if(lt_range(c, i + 1, j - 1, LT_PLAIN, NULL)) return -1;
			i = j;
		} else if(lt_is_ident_start(t[i])) {
			for(j = i; j < e && (isalnum((unsigned char)t[j])
			    || t[j] == '-'); j++)
				;
			for(k = j; k < e && isspace((unsigned char)t[k]); k++)
				;
			if(islower((unsigned char)t[i])
			   && !(k < e && (t[k] == ':' || t[k] == '{'))
			   && !(i >= s + 2 && t[i - 1] == '.' && t[i - 2] != '.')
			   && lt_value_token(c, i, j, LT_PLAIN, NULL))
				return -1;
			i = j;
		} else {
			i++;
		}
	}
	return 0;
}

/* Whether the name is that of an information object in the scope */
static int
names_object(struct lt_ctx *c, const char *name, size_t nl) {
	char *nm = strndup(name, nl);
	int r = nm && is_object(c->arg,
		lookup_value_in_scope(c->arg, c->scope, nm));
	free(nm);
	return r;
}

/* a token of the value that stands for a value: an identifier or a group */
static int
lt_value_token(struct lt_ctx *c, size_t s, size_t e, enum lt_mode mode,
               asn1p_expr_t *type) {
	const char *t = c->text;
	size_t j;
	if(t[s] == '{') {
		if(lt_is_set(t, s, e)) return lt_set(c, s + 1, e - 1);
		return lt_range(c, s + 1, e - 1, LT_PLAIN, type);
	}
	if(t[s] == '"' || t[s] == '\'' || !lt_is_ident_start(t[s])) return 0;
	for(j = s; j < e && (isalnum((unsigned char)t[j]) || t[j] == '-'); j++)
		;
	if(j < e && t[j] == '{') {		/* name{ actuals }: a nested use */
		return lt_range(c, j + 1, e - 1, LT_PLAIN, NULL);
	}
	if(j < e && !(j + 1 < e && t[j] == '.' && t[j + 1] == '&'))
		return 0;			/* name(1) and the like */
	/* that of a field of the class, as its syntax tells */
	if(g_text_identifiers && g_text_identifiers[s]) return 0;
	{
		/* an enumerator, a named number or a named bit of the type */
		asn1p_expr_t *tt = lt_terminal(c, type), *nm;
		if(tt && (tt->expr_type == ASN_BASIC_ENUMERATED
		   || tt->expr_type == ASN_BASIC_INTEGER
		   || tt->expr_type == ASN_BASIC_BIT_STRING)
		   && (nm = lt_member(c, tt, t + s, j - s)) != NULL)
			return 0;
	}
	if(c->protect) {
		asn1p_expr_t *b;
		TQ_FOR(b, &c->protect->members, next)
			if(b->Identifier && strlen(b->Identifier) == j - s
			   && !memcmp(b->Identifier, t + s, j - s))
				return 0;
	}
	{
		char *out = NULL;
		size_t len = 0, cap = 0;
		/* "obj.&f": only the object is named */
		int r = j < e && !names_object(c, t + s, j - s)
			? 0 : scope_literal(c, t + s, j - s, &out, &len, &cap,
					NULL);
		if(r == 1) {
			char *txt = strndup(out, len);
			free(out);
			if(!txt) return -1;
			return lt_add(c, s, j - s, txt);
		}
		free(out);
		(void)mode;
		return r;
	}
}

static int
lt_range(struct lt_ctx *c, size_t s, size_t e, enum lt_mode mode,
         asn1p_expr_t *type) {
	const char *t = c->text;
	size_t i = s;
	if(mode == LT_SKIP) return 0;
	while(i < e) {
		/* one item: up to a comma of this level */
		size_t tok_s[64], tok_e[64];
		int nt = 0, k, colon = -1;
		for(;;) {
			while(i < e && isspace((unsigned char)t[i])) i++;
			if(i >= e || t[i] == ',') break;
			if(t[i] == '-' && i + 1 < e && t[i + 1] == '-') {
				i += 2;
				while(i < e && t[i] != '\n'
				      && !(t[i] == '-' && i + 1 < e && t[i + 1] == '-'))
					i++;
				if(i < e && t[i] == '-') i += 2;
				continue;
			}
			if(nt == 64) { c->failed = 1; return -1; }
			tok_s[nt] = i;
			i = lt_token_end(t, i, e);
			if(i == tok_s[nt]) i++;
			tok_e[nt] = i;
			if(t[tok_s[nt]] == ':' && colon < 0) colon = nt;
			nt++;
		}
		if(i < e && t[i] == ',') i++;
		if(nt == 0) continue;
		{
			asn1p_expr_t *tt = lt_terminal(c, type);
			asn1p_expr_t *vt = NULL;	/* the type of the value */
			int first = 1;			/* the first token is a name */
			if(colon >= 0 || (nt > 1 && mode != LT_OID)) {
				if(tt && (tt->expr_type == ASN_CONSTR_SEQUENCE
				    || tt->expr_type == ASN_CONSTR_SET
				    || tt->expr_type == ASN_CONSTR_CHOICE))
					vt = lt_member(c, tt, t + tok_s[0],
						tok_e[0] - tok_s[0]);
			} else if(tt && (tt->expr_type == ASN_CONSTR_SEQUENCE_OF
				   || tt->expr_type == ASN_CONSTR_SET_OF)) {
				vt = TQ_FIRST(&tt->members);
			}
			if(colon >= 0) {
				for(k = colon + 1; k < nt; k++)
					if(lt_value_token(c, tok_s[k], tok_e[k], mode, vt))
						return -1;
			} else if(nt == 1 || mode == LT_OID) {
				for(k = 0; k < nt; k++)
					if(lt_value_token(c, tok_s[k], tok_e[k], mode, vt))
						return -1;
			} else {
				for(k = first; k < nt; k++)
					if(lt_value_token(c, tok_s[k], tok_e[k], mode, vt))
						return -1;
			}
		}
	}
	return 0;
}

/* The text with the edits applied; NULL on failure (said). */
static char *
localize_text(arg_t *arg, asn1p_module_t *scope, asn1p_expr_t *protect,
              enum lt_mode mode, asn1p_expr_t *type, const char *text,
              size_t n, size_t *outn) {
	struct lt_ctx c;
	char *buf = NULL;
	size_t len = 0, cap, at = 0, k;
	char *copy = malloc(n + 1);
	int rc;

	if(!copy) return NULL;
	memcpy(copy, text, n);
	copy[n] = 0;
	memset(&c, 0, sizeof(c));
	c.arg = arg; c.scope = scope; c.protect = protect; c.text = copy;
	{
		size_t s = 0, e = n;
		while(s < e && isspace((unsigned char)copy[s])) s++;
		while(e > s && isspace((unsigned char)copy[e - 1])) e--;
		if(e > s && copy[s] == '{' && copy[e - 1] == '}')
			rc = lt_range(&c, s + 1, e - 1, mode, type);
		else
			rc = lt_range(&c, s, e, mode, type);
	}
	genhash_destroy(c.lists);
	if(rc || c.failed) {
		if(c.failed)
			FATAL("A braced value of the parameterized value "
			      "assignment used at line %d is too long to be "
			      "read (X.683 9.2)", arg->expr->_lineno);
		goto fail;
	}
	cap = n * 2 + 64;
	buf = malloc(cap);
	if(!buf) goto fail;
	/* the edits are in the order they were found: by position */
	for(k = 0; k < c.n_edits; k++) {
		size_t pos = c.edits[k].pos, tl = strlen(c.edits[k].text);
		if(pos < at) continue;
		if(len + (pos - at) + tl + n + 2 > cap) {
			char *p = realloc(buf, cap = (len + n + tl) * 2 + 64);
			if(!p) goto fail;
			buf = p;
		}
		memcpy(buf + len, copy + at, pos - at);
		len += pos - at;
		memcpy(buf + len, c.edits[k].text, tl);
		len += tl;
		at = pos + c.edits[k].len;
	}
	if(len + (n - at) + 2 > cap) {
		char *p = realloc(buf, len + n + 2);
		if(!p) goto fail;
		buf = p;
	}
	memcpy(buf + len, copy + at, n - at);
	len += n - at;
	buf[len] = 0;
	for(k = 0; k < c.n_edits; k++) free(c.edits[k].text);
	free(c.edits);
	free(copy);
	*outn = len;
	return buf;
fail:
	for(k = 0; k < c.n_edits; k++) free(c.edits[k].text);
	free(c.edits);
	free(copy);
	free(buf);
	return NULL;
}

/*
 * An actual parameter that is a value reference written in a module other
 * than the one the value is put into is replaced by the value it has where
 * it is written (X.683 9.2).
 */

/* The enumerator of that name of the type (X.680 20.8), or NULL */
static const asn1p_expr_t *
enumerator_of(const asn1p_expr_t *type, const char *name) {
	const asn1p_expr_t *m;
	TQ_FOR(m, &(type->members), next) {
		if(m->expr_type == A1TC_UNIVERVAL && m->Identifier && m->value
		   && m->value->type == ATV_INTEGER
		   && !strcmp(m->Identifier, name))
			return m;
	}
	return NULL;
}

/* Each enumerator of a is one of b, with the same number */
static int
same_enumerators(const asn1p_expr_t *a, const asn1p_expr_t *b) {
	const asn1p_expr_t *m;
	TQ_FOR(m, &(a->members), next) {
		const asn1p_expr_t *n;
		if(m->expr_type != A1TC_UNIVERVAL || !m->value
		   || m->value->type != ATV_INTEGER)
			continue;
		n = enumerator_of(b, m->Identifier);
		if(!n || n->value->value.v_integer != m->value->value.v_integer)
			return 0;
	}
	return 1;
}

/*
 * The enumerator which the value reference of that name of the module stands
 * for, as a value which keeps its identifier; NULL when the value is not one
 * of the enumerated type, which the check of the governor then refuses.
 */
static asn1p_value_t *
enumerator_value(arg_t *arg, const asn1p_expr_t *type, asn1p_module_t *mod,
                 const char *name) {
	int hops;
	for(hops = 0; hops < 30; hops++) {
		asn1p_expr_t *ex = lookup_value_in_scope(arg, mod, name);
		const asn1p_expr_t *t, *m;
		int saved = errno;
		if(!ex || ex->meta_type != AMT_VALUE || ex->lhs_params
		   || ex->expr_type == A1TC_UNIVERVAL || !ex->value)
			break;
		t = WITH_MODULE(ex->module, asn1f_find_terminal_type(arg, ex));
		errno = saved;
		if(!t || t->expr_type != ASN_BASIC_ENUMERATED) break;
		/* of this type: the same identifiers with the same numbers */
		if(!same_enumerators(type, t) || !same_enumerators(t, type))
			break;
		if(ex->value->type == ATV_INTEGER && ex->value->enum_name)
			return asn1p_value_clone(ex->value);
		if(ex->value->type != ATV_REFERENCED || ex->value->pspecs
		   || ex->value->value.reference->comp_count != 1)
			break;
		mod = ex->module;
		name = ex->value->value.reference->components[0].name;
		m = enumerator_of(type, name);
		if(m) {
			asn1p_value_t *v =
				asn1p_value_fromint(m->value->value.v_integer);
			if(v) v->enum_name = strdup(name);
			return v;
		}
	}
	return NULL;
}

static int
literalize_actual(arg_t *arg, asn1p_expr_t *ap, const asn1p_expr_t *tmpl,
                  int k, const asn1p_expr_t *pspecs) {
	const asn1p_expr_t *gov;
	struct lt_ctx c;
	const asn1p_ref_t *r;
	asn1p_value_t *nv = NULL;
	int rc;
	if(ap->meta_type != AMT_VALUE || !ap->value
	   || ap->value->type != ATV_REFERENCED || ap->value->pspecs)
		return 0;
	r = ap->value->value.reference;
	if(r->comp_count != 1 || !r->module
	   || (r->module == arg->mod && arg->mod == g_dest_mod))
		return 0;
	gov = param_governor_type(arg, tmpl, k, pspecs);
	/* an identifier of the governor is what the name means, also where a
	 * value of that name exists (X.680 20.11): it needs no module */
	if(gov && gov->expr_type == ASN_BASIC_ENUMERATED) {
		if(enumerator_of(gov, r->components[0].name)) return 0;
		nv = enumerator_value(arg, gov, r->module,
		                      r->components[0].name);
		if(nv) {
			asn1p_value_free(ap->value);
			ap->value = nv;
			return 0;
		}
	}
	memset(&c, 0, sizeof(c));
	c.arg = arg;
	c.scope = r->module;
	rc = scope_literal(&c, r->components[0].name,
	                   strlen(r->components[0].name), NULL, NULL, NULL, &nv);
	if(rc < 0) return -1;
	if(rc == 1 && nv) {
		/* a value of another type is no identifier of this one */
		if(gov && gov->expr_type == ASN_BASIC_ENUMERATED) {
			free(nv->enum_name);
			nv->enum_name = NULL;
		}
		asn1p_value_free(ap->value);
		ap->value = nv;
	}
	return 0;
}

/*
 * The text of an instance whose braces name the actual parameters (bound by
 * name when the instance was made): each name is replaced by the text of its
 * actual, so the value can be used where it is written (inside the braces of
 * an object, or of another value) without the bindings. The bindings stay
 * when an actual cannot be written as text.
 */
/* The text of an actual parameter, as it is written into the body. */
static int
actual_text(arg_t *arg, int cross, const asn1p_value_t *bv, char **out,
            size_t *len, size_t *cap, int in_list) {
	struct lt_ctx c;
	if(cross && bv->type == ATV_REFERENCED && !bv->pspecs
	   && bv->value.reference->comp_count == 1) {
		int r;
		memset(&c, 0, sizeof(c));
		c.arg = arg; c.scope = arg->mod;
		r = scope_literal(&c, bv->value.reference->components[0].name,
		                  strlen(bv->value.reference->components[0].name),
		                  out, len, cap, NULL);
		if(r) return r < 0 ? -1 : 0;
	}
	if(bv->type == ATV_UNPARSED && !bv->charlist_actuals) {
		const char *t = (const char *)bv->value.string.buf;
		size_t n = (size_t)bv->value.string.size, a = 0, b;
		char *loc = NULL, *tmp = NULL;
		size_t ln = 0;
		if(cross) {
			loc = localize_text(arg, arg->mod, NULL, LT_PLAIN, NULL, t, n, &ln);
			if(!loc) return -1;
			t = loc; n = ln;
		}
		/* a list of strings written into a list of strings */
		b = n;
		while(a < b && isspace((unsigned char)t[a])) a++;
		while(b > a && isspace((unsigned char)t[b - 1])) b--;
		if(in_list && b - a >= 2 && t[a] == '{' && t[b - 1] == '}') {
			size_t q;
			int only_str = 1;
			for(q = a + 1; q + 1 < b; q++) {
				if(t[q] == '"') {
					q++;
					while(q + 1 < b && t[q] != '"') q++;
				} else if(!isspace((unsigned char)t[q]) && t[q] != ',') {
					only_str = 0;
					break;
				}
			}
			if(only_str) { a++; b--; }
		} else if(!in_list && b - a >= 4 && t[a] == '{' && t[b - 1] == '}') {
			/* a list of one string is that string */
			size_t q = a + 1, r = b - 1;
			while(q < r && isspace((unsigned char)t[q])) q++;
			while(r > q && isspace((unsigned char)t[r - 1])) r--;
			if(r - q >= 2 && t[q] == '"' && t[r - 1] == '"') {
				size_t u;
				int one = 1;
				for(u = q + 1; u + 1 < r; u++) {
					if(t[u] == '"') {
						if(u + 2 < r && t[u + 1] == '"') u++;
						else { one = 0; break; }
					}
				}
				if(one) { a = q; b = r; }
			}
		}
		tmp = strndup(t + a, b - a);
		free(loc);
		if(!tmp) return -1;
		if(*len + (b - a) + 2 > *cap) {
			char *p = realloc(*out, *cap = (*len + (b - a) + 2) * 2);
			if(!p) { free(tmp); return -1; }
			*out = p;
		}
		memcpy(*out + *len, tmp, b - a);
		*len += b - a;
		free(tmp);
		return 0;
	}
	return append_value_text(out, len, cap, bv);
}

/*
 * The name of name_binding() at the place b[i] of the body, with the module
 * in which it is looked up when that is not the one the text is read in.
 * A tag written on the dummy reference of a type is explicit (X.680 31.2.7),
 * and so is its automatic tag as a component, which the mark says.
 */
static int
name_text(arg_t *arg, const asn1p_expr_t *tmpl, const asn1p_expr_t *bind,
		const char *next, int place, char **out, size_t *len, size_t *cap) {
	const asn1p_module_t *m = bind->module;
	const char *name = (const char *)bind->value->value.string.buf;
	const char *tag = "", *dummy = "";
	const char *mark, *mn;
	asn1p_expr_t *made = NULL, *ref = NULL;
	int keyword = bind->expr_type != A1TC_REFERENCE;
	size_t n;

	/* "C.&f": a class */
	if(bind->tag.tag_value && *next != '.') {
		if((place & ASN1F_PLACE_TAG)
		   && (tmpl->module->module_flags
			& (MSF_IMPLICIT_TAGS | MSF_AUTOMATIC_TAGS))) {
			tag = " EXPLICIT ";
		} else if(place & ASN1F_PLACE_IMPLICIT) {
			FATAL("IMPLICIT cannot tag the untagged type "
			      "parameter %s at line %d (X.680 31.2.9)",
			      bind->Identifier, tmpl->_lineno);
			return -1;
		} else if((place & ASN1F_PLACE_NAME)
			  && (tmpl->module->module_flags
				& MSF_AUTOMATIC_TAGS)) {
			dummy = ASN1F_AS_DUMMY;
			/* a keyword cannot carry the mark: name the type */
			if(keyword) {
				made = asn1p_expr_new(tmpl->_lineno,
					bind->module);
				if(!made) return -1;
				made->meta_type = AMT_TYPE;
				made->expr_type = bind->expr_type;
				made->_mark |= TM_MADE_ACTUAL;
				ref = asn1f_reference_actual(made, made->_lineno);
				if(!ref) {
					asn1p_expr_free(made);
					return -1;
				}
				name = made->Identifier;
				keyword = 0;
			}
		}
	}
	mark = !keyword && m && (*dummy || m != g_dest_mod)
		? ASN1F_BODY_TYPE : "";
	mn = *mark ? m->ModuleName : "";
	n = strlen(tag) + strlen(mark) + strlen(dummy) + strlen(mn)
		+ strlen(name) + 1;
	if(*len + n + 2 > *cap) {
		char *q = realloc(*out, *cap = (*len + n) * 2 + 64);
		if(!q) {
			asn1p_expr_free(ref);
			return -1;
		}
		*out = q;
	}
	*len += snprintf(*out + *len, *cap - *len, "%s%s%s%s%s%s", tag, mark,
			dummy, mn, *mark ? "." : "", name);
	asn1p_expr_free(ref);
	return 0;
}

static void
free_marks(char **marks, size_t n) {
	size_t i;
	for(i = 0; marks && i < n; i++) free(marks[i]);
	free(marks);
}

/* Whether the word before b[at] is a word of WITH SYNTAX, or DEFAULT */
static int
is_setting(const asn1p_expr_t *cls, const char *b, size_t at) {
	char word[64];
	size_t s, e = at;

	while(e && isspace((unsigned char)b[e - 1])) e--;
	for(s = e; s && (isalnum((unsigned char)b[s - 1]) || b[s - 1] == '-'); )
		s--;
	if(e == s || e - s >= sizeof(word)) return 0;
	memcpy(word, b + s, e - s);
	word[e - s] = 0;
	return !strcmp(word, "DEFAULT")
		|| (cls->with_syntax && has_literal(cls->with_syntax, word));
}

/*
 * The mark of a name in the body of a parameterized object which its module
 * does not export: the body has the names of its module, and
 * EXPORTS only limits what other modules may import (X.680 13).  A value
 * name is marked only where a setting or a DEFAULT value is written, as
 * component and alternative names look the same.
 */
static int
body_name_mark(arg_t *arg, const asn1p_expr_t *tmpl, const asn1p_expr_t *cls,
		const char *b, size_t at, size_t len, char *mark, size_t size) {
	const int upper = isupper((unsigned char)b[at]);
	char name[128], full[256];
	asn1p_expr_t *there;

	if(!upper && !is_setting(cls, b, at)) return 0;
	if(len >= sizeof(name)) return 0;
	memcpy(name, b + at, len);
	name[len] = 0;
	if(cls->with_syntax && has_literal(cls->with_syntax, name)) return 0;
	there = asn1f_lookup_in_module(tmpl->module, name);
	if(!there || asn1f_lookup_in_module(g_dest_mod, name)
	   || snprintf(full, sizeof(full), "%s.%s", tmpl->module->ModuleName,
			name) >= (int)sizeof(full)
	   || !asn1f_body_name_unexported(arg->asn, full))
		return 0;
	return snprintf(mark, size, "%s%s",
			upper ? ASN1F_BODY_TYPE : ASN1F_BODY_VALUE,
			tmpl->module->ModuleName) < (int)size;
}

/*
 * Puts the ASN1F_DEFAULTS mark on the text "v" of an object of "tmpl" which
 * is read in another module, where the two tag defaults differ for it
 * (X.680 31.2.7, 13.3).
 */
static int
mark_object_defaults(arg_t *arg, asn1p_value_t *v, asn1p_expr_t *tmpl) {
	const char *text = (const char *)v->value.string.buf;
	const size_t n = (size_t)v->value.string.size;
	const char *m = tmpl->module->ModuleName;
	const asn1p_expr_t *cls = WITH_MODULE(tmpl->module,
		asn1f_find_terminal_type(arg, tmpl));
	int tags, lists;
	size_t size;
	char *p;

	if(!cls || cls->meta_type != AMT_OBJECTCLASS || !n || text[0] != '{')
		return 0;
	asn1f_count_defaulted(text, n, &tags, &lists);
	if(!asn1f_defaults_differ(tmpl->module, g_dest_mod, tags, lists))
		return 0;
	size = n + strlen(ASN1F_DEFAULTS) + strlen(m) + 3;
	p = malloc(size);
	if(!p) return -1;
	v->value.string.size = snprintf(p, size, "{%s%s*/%s",
		ASN1F_DEFAULTS, m, text + 1);
	free(v->value.string.buf);
	v->value.string.buf = (uint8_t *)p;
	return 0;
}

static void
bake_actuals(arg_t *arg, int cross, asn1p_value_t *v, asn1p_expr_t *tmpl) {
	const char *b = (const char *)v->value.string.buf;
	struct asn1f_place_scan scan = {{0}, 0, 0, 0, 0, 0, 0};
	size_t n = (size_t)v->value.string.size;
	char *out = malloc(n * 2 + 64);
	size_t len = 0, cap = n * 2 + 64, i = 0;
	asn1p_expr_t *bind;
	uint8_t *kept;
	char **marks;

	if(!out) return;
	/* every actual must be writable as text, or the bindings stay */
	TQ_FOR(bind, &v->charlist_actuals->members, next) {
		asn1p_value_t *bv = bind->value;
		char *probe = NULL;
		size_t pl = 0, pc = 0;
		if(bv && bind->meta_type == AMT_TYPEREF) continue;
		if(!bv || actual_text(arg, cross, bv, &probe, &pl, &pc, 0)) {
			free(probe);
			free(out);
			return;
		}
		free(probe);
	}
	/*
	 * Identifiers of the body are not the dummies (X.683 8.4), and the
	 * references of a body of another module mean what they mean there
	 * (X.683 9.8): those which read otherwise here are marked with it.
	 */
	marks = tmpl && tmpl->module != g_dest_mod
		? calloc(n + 1, sizeof(*marks)) : NULL;
	kept = tmpl ? asn1f_template_identifiers(arg, tmpl, b, n,
			marks ? g_dest_mod : NULL, marks) : NULL;
	/* the class of an object written in a body of another module */
	const asn1p_expr_t *cls = NULL;
	if(marks && tmpl->meta_type == AMT_VALUE) {
		cls = WITH_MODULE_NAMESPACE(tmpl->module, ns,
			asn1f_find_terminal_type_ex(arg->asn, ns, tmpl));
		if(cls && cls->meta_type != AMT_OBJECTCLASS) cls = NULL;
	}
	while(i < n) {
		char c = b[i];
		size_t j;
		if(c == '"' || c == '\'') {
			j = i + 1;
			while(j < n && b[j] != c) j++;
			if(j < n) j++;
			if(len + (j - i) + 2 > cap) {
				char *p = realloc(out, cap = (len + n) * 2 + 64);
				if(!p) goto failed;
				out = p;
			}
			memcpy(out + len, b + i, j - i);
			len += j - i;
			i = j;
			continue;
		}
		if(isalpha((unsigned char)c)
		   && (i == 0 || !(isalnum((unsigned char)b[i - 1])
				   || strchr("-_&@", b[i - 1])
				   /* "M.n"; after ".." of a range a bound */
				   || (b[i - 1] == '.'
				       && (i < 2 || b[i - 2] != '.'))))) {
			for(j = i; j < n && (isalnum((unsigned char)b[j])
					     || b[j] == '-'); j++)
				;
			TQ_FOR(bind, &v->charlist_actuals->members, next) {
				if(bind->value && bind->Identifier
				   && strlen(bind->Identifier) == j - i
				   && !memcmp(bind->Identifier, b + i, j - i))
					break;
			}
			if(bind && !(kept && kept[i])) {
				/* an element of a list: after "{" or "," and
				 * before "," or "}" */
				size_t p = len, q = j;
				int in_list;
				while(p > 0 && isspace((unsigned char)out[p - 1])) p--;
				while(q < n && isspace((unsigned char)b[q])) q++;
				in_list = p > 0 && (out[p - 1] == '{' || out[p - 1] == ',')
					&& q < n && (b[q] == ',' || b[q] == '}');
				if(bind->meta_type == AMT_TYPEREF
					? name_text(arg, tmpl, bind, b + j,
						asn1f_dummy_place(&scan, b, i),
						&out, &len, &cap)
					: actual_text(arg, cross, bind->value,
						&out, &len, &cap, in_list)) {
					goto failed;
				}
				i = j;
				continue;
			}
		} else {
			j = i + 1;
			if(len + 2 > cap) {
				char *p = realloc(out, cap = (len + n) * 2 + 64);
				if(!p) goto failed;
				out = p;
			}
			out[len++] = c;
			i = j;
			continue;
		}
		const char *mark = marks ? marks[i] : NULL;
		char setmark[256];
		if(!mark && cls && isalpha((unsigned char)c)
		   && (j >= n || b[j] != '.' || (j + 1 < n && b[j + 1] == '.'))
		   && !(kept && kept[i])
		   && body_name_mark(arg, tmpl, cls, b, i, j - i,
				setmark, sizeof(setmark)))
			mark = setmark;
		size_t ml = mark ? strlen(mark) + 2 : 0;
		if(len + ml + (j - i) + 2 > cap) {
			char *p = realloc(out, cap = (len + ml + n) * 2 + 64);
			if(!p) goto failed;
			out = p;
		}
		if(mark) {
			/* "0.. Asn1cBodyValue-M.name" */
			if(len && out[len - 1] == '.') out[len++] = ' ';
			memcpy(out + len, mark, ml - 2);
			len += ml - 2;
			out[len++] = '.';
		}
		memcpy(out + len, b + i, j - i);
		len += j - i;
		i = j;
	}
	out[len] = '\0';
	/*
	 * An object: the types of its text belong to the template's module.
	 * Without names to mark, only where no actual writes a tag or a list.
	 */
	int defaults = marks != NULL;
	if(!defaults && tmpl && tmpl->meta_type == AMT_VALUE && g_dest_mod
	   && tmpl->module != g_dest_mod) {
		int tags, lists, t2, l2;
		asn1f_count_defaulted(b, n, &tags, &lists);
		asn1f_count_defaulted(out, len, &t2, &l2);
		defaults = t2 <= tags && l2 <= lists
			&& asn1f_defaults_differ(tmpl->module, g_dest_mod,
						 tags, lists);
	}
	if(defaults && tmpl->meta_type == AMT_VALUE && out[0] == '{') {
		asn1p_expr_t *cls = WITH_MODULE_NAMESPACE(tmpl->module, ns,
			asn1f_find_terminal_type_ex(arg->asn, ns, tmpl));
		const char *m = tmpl->module->ModuleName;
		size_t ml = strlen(ASN1F_DEFAULTS) + strlen(m) + 2 /* end */;
		if(cls && cls->meta_type == AMT_OBJECTCLASS) {
			char *p = malloc(len + ml + 1);
			if(!p) goto failed;
			snprintf(p, len + ml + 1, "{%s%s*/%s",
				ASN1F_DEFAULTS, m, out + 1);
			free(out);
			out = p;
			len += ml;
		}
	}
	free(v->value.string.buf);
	v->value.string.buf = (uint8_t *)out;
	v->value.string.size = (int)len;
	asn1p_expr_free(v->charlist_actuals);
	v->charlist_actuals = NULL;
	free(kept);
	free_marks(marks, n);
	return;
failed:
	free(out);
	free(kept);
	free_marks(marks, n);
}

/*
 * An instance of the parameterized value assignment which ref names was
 * refused: a later lookup of the bare name is no further error.
 */
static void
instance_failed(arg_t *arg, const asn1p_ref_t *ref) {
	asn1p_expr_t *tmpl = find_param_template(arg,
		ref->components[ref->comp_count - 1].name);
	if(tmpl) tmpl->_mark |= TM_INSTANCE_FAILED;
}

/*
 * The identifier which is the whole value of the instance: an enumerator or a
 * named number of its own type (X.680 19.12, 20.8), not a name of a module.
 * *out is what is written for it, or NULL when the value is something else.
 * An enumerator stays as written: it is read with the same type.  -1 on no
 * memory.
 */
static int
identifier_value(arg_t *arg, asn1p_expr_t *inst, asn1p_value_t **out) {
	const asn1p_value_t *v = inst->value;
	const char *name;
	asn1p_expr_t *type, *m;

	*out = NULL;
	if(v->type != ATV_REFERENCED || v->pspecs
	   || v->value.reference->comp_count != 1)
		return 0;
	name = v->value.reference->components[0].name;
	type = WITH_MODULE(inst->module, asn1f_find_terminal_type(arg, inst));
	if(!type || (type->expr_type != ASN_BASIC_ENUMERATED
		     && type->expr_type != ASN_BASIC_INTEGER))
		return 0;
	TQ_FOR(m, &type->members, next) {
		if(m->expr_type != A1TC_UNIVERVAL || !m->Identifier
		   || strcmp(m->Identifier, name))
			continue;
		if(type->expr_type == ASN_BASIC_ENUMERATED)
			*out = asn1p_value_clone(inst->value);
		else if(m->value && m->value->type == ATV_INTEGER)
			*out = asn1p_value_fromint(m->value->value.v_integer);
		else
			return 0;
		return *out ? 0 : -1;
	}
	return 0;
}

static int
expand_value_instances(arg_t *arg, asn1p_value_t *v, int depth) {
	asn1p_expr_t *inst;
	asn1p_value_t *copy;
	asn1p_value_t *old;
	int line;

	if(!v) return 0;
	switch(v->type) {
	case ATV_CHOICE_IDENTIFIER:
		return expand_value_instances(arg,
			v->value.choice_identifier.value, depth);
	case ATV_CONTAINING:
		return expand_value_instances(arg, v->value.v_value, depth);
	case ATV_OPEN_TYPE:
		return expand_value_instances(arg, v->value.open_type.value,
					      depth);
	case ATV_VALUESET:
		return expand_constraint_instances(arg, v->value.constraint, depth);
	case ATV_UNPARSED:
		/* the text of an instance with the actuals still to be
		 * written into it is expanded when they are */
		if(v->charlist_actuals) return 0;
		return depth > ASN1F_MAX_SPEC_NESTING
			? -1 : expand_text_instances(arg, v, depth);
	case ATV_REFERENCED:
		if(!v->pspecs) return 0;
		break;
	default:
		return 0;
	}

	/* written in the body of a parameterized object set: "M.p{...}" */
	{
		asn1p_ref_t *r = v->value.reference;
		const size_t n = strlen(ASN1F_BODY_VALUE);
		char full[256];
		/* a name M does not export keeps its mark for the lookup */
		if(r->comp_count == 2
		   && !strncmp(r->components[0].name, ASN1F_BODY_VALUE, n)
		   && (snprintf(full, sizeof(full), "%s.%s",
				r->components[0].name + n,
				r->components[1].name) >= (int)sizeof(full)
		       || !asn1f_body_name_unexported(arg->asn, full)))
			memmove(r->components[0].name,
				r->components[0].name + n,
				strlen(r->components[0].name + n) + 1);
	}
	line = v->value.reference->_lineno;
	if(depth > ASN1F_MAX_SPEC_NESTING) {
		FATAL("The parameterized value %s at line %d is used within "
		      "its own instances without end (X.683 8.7)",
		      asn1f_printable_reference(v->value.reference), line);
		instance_failed(arg, v->value.reference);
		return -1;
	}
	/* an actual parameter may itself be a parameterized value */
	{
		const asn1p_ref_t *vr = v->value.reference;
		asn1p_expr_t *tmpl = vr->comp_count == 1
			? find_param_template(arg, vr->components[0].name) : NULL;
		if(expand_pspecs_instances_of(arg, v->pspecs, depth + 1, tmpl)) {
			instance_failed(arg, v->value.reference);
			return -1;
		}
	}

	errno = 0;
	/* "p{a}.&v" (X.681 15.1): what the object p{a} was given */
	const int of_object =
		asn1f_is_object_field_value(v->value.reference);
	inst = asn1f_lookup_symbol(arg, v->pspecs, v->value.reference);
	if(!inst) {
		instance_failed(arg, v->value.reference);
		/* said already */
		if(of_object || errno == EPERM) return -1;
		FATAL("The parameterized value %s at line %d is not defined "
		      "(X.683 9.2)",
		      asn1f_printable_reference(v->value.reference), line);
		return -1;
	}
	if((!of_object && inst->spec_index < 0) || inst->meta_type != AMT_VALUE) {
		FATAL("%s at line %d is written with actual parameters but is "
		      "not a parameterized value assignment (X.683 8.2, 9.2)",
		      asn1f_printable_reference(v->value.reference), line);
		return -1;
	}
	if(!inst->value) return -1;
	/* "x{C:ob} INTEGER ::= ob.&id": "ob" is the instance's (X.683 8.3) */
	if(inst->value->type == ATV_REFERENCED && !inst->value->pspecs
	   && asn1f_is_object_field_value(inst->value->value.reference)
	   && is_own_dummy(inst,
			inst->value->value.reference->components[0].name)) {
		arg_t in = *arg;
		in.mod = inst->module;
		in.expr = inst;
		inst = asn1f_object_field_value(&in, NULL,
			inst->value->value.reference);
		if(!inst || !inst->value) return -1;
	}
	asn1p_expr_t *tmpl = of_object ? NULL : template_of_instance(arg, inst);
	copy = NULL;
	if(inst->module && inst->module != g_dest_mod
	   && identifier_value(arg, inst, &copy))
		return -1;
	/*
	 * A reference in the body names something that is seen from the module
	 * of the assignment: it is followed there, as the value is put into
	 * another module.
	 */
	if(!copy) {
		asn1p_expr_t *at = inst;
		int hops;
		for(hops = 0; hops < 30 && at->value
		    && at->value->type == ATV_REFERENCED && !at->value->pspecs
		    && at->module && at->module != arg->mod; hops++) {
			asn1p_expr_t *nx = WITH_MODULE(at->module,
				asn1f_lookup_symbol(arg, NULL,
					at->value->value.reference));
			if(!nx || nx->meta_type != AMT_VALUE || !nx->value
			   || nx->lhs_params)
				break;
			at = nx;
		}
		inst = at;
	}
	if(!copy) copy = asn1p_value_clone(inst->value);
	if(!copy) return -1;
	{
		/*
		 * The names of the body are seen from the module of the
		 * assignment, those of the actual parameters from the module
		 * that uses it: when these differ, each is written as its
		 * literal value (X.683 9.2).
		 */
		asn1p_module_t *mt = inst->module;
		int cross = mt && mt != g_dest_mod;
		int r;
		if(cross && copy->type == ATV_UNPARSED) {
			asn1p_expr_t *term = WITH_MODULE(mt,
				asn1f_find_terminal_type(arg, inst));
			enum lt_mode mode = LT_PLAIN;
			size_t nn = 0;
			char *loc;
			if(term && (term->expr_type == ASN_BASIC_OBJECT_IDENTIFIER
			   || term->expr_type == ASN_BASIC_RELATIVE_OID))
				mode = LT_OID;
			else if(term && term->expr_type == ASN_BASIC_BIT_STRING)
				mode = LT_SKIP;
			uint8_t *identifiers = tmpl
				? asn1f_template_identifiers(arg, tmpl,
					(const char *)copy->value.string.buf,
					(size_t)copy->value.string.size, NULL, NULL)
				: NULL;
			g_text_identifiers = identifiers;
			loc = localize_text(arg, mt, copy->charlist_actuals, mode, term,
				(const char *)copy->value.string.buf,
				(size_t)copy->value.string.size, &nn);
			g_text_identifiers = NULL;
			free(identifiers);
			if(!loc) {
				asn1p_value_free(copy);
				return -1;
			}
			free(copy->value.string.buf);
			copy->value.string.buf = (uint8_t *)loc;
			copy->value.string.size = (int)nn;
		}
		/*
		 * An object which uses none of its dummies (refused by X.683
		 * 8.6, but read): its names are those of the module of the
		 * assignment all the same (9.8), so they are marked too.
		 */
		if(cross && copy->type == ATV_UNPARSED && !copy->charlist_actuals
		   && tmpl && is_object(arg, tmpl)) {
			copy->charlist_actuals = asn1p_expr_new(tmpl->_lineno,
							       tmpl->module);
			if(!copy->charlist_actuals) {
				asn1p_value_free(copy);
				return -1;
			}
		}
		/*
		 * A named object of a template which uses none of its dummies:
		 * its types too have the template's defaults (X.680 31.2.7).
		 */
		if(cross && copy->type == ATV_UNPARSED && !copy->charlist_actuals
		   && arg->expr && arg->expr->meta_type == AMT_VALUE
		   && arg->expr->value == v && mark_object_defaults(arg, copy, inst)) {
			asn1p_value_free(copy);
			return -1;
		}
		if(copy->type == ATV_UNPARSED && copy->charlist_actuals)
			bake_actuals(arg, mt != arg->mod || arg->mod != g_dest_mod, copy,
				tmpl);
		r = cross ? WITH_MODULE(mt,
				expand_value_instances(arg, copy, depth + 1))
			  : expand_value_instances(arg, copy, depth + 1);
		if(r) {
			asn1p_value_free(copy);
			return -1;
		}
	}
	/* the value takes the place of the reference */
	old = malloc(sizeof(*old));
	if(!old) {
		asn1p_value_free(copy);
		return -1;
	}
	*old = *v;
	*v = *copy;
	free(copy);
	asn1p_value_free(old);
	return 0;
}

/*
 * The values written in the constraint of a type are values of that type
 * (X.680 51.2.2: a single value, the elements of a union, an intersection or an
 * EXCEPT): the braces of such a value are read with the type. What stands in
 * a SIZE, a FROM, a WITH COMPONENT(S) or another constraint is a value of
 * another type and is read without it.
 */
static int
expand_constraint_typed(arg_t *arg, asn1p_constraint_t *ct,
                        asn1p_expr_t *expr, int depth) {
	unsigned int i;
	int ret = 0;
	if(!ct) return 0;
	switch(ct->type) {
	case ACT_EL_VALUE:
	case ACT_EL_RANGE:
	case ACT_EL_LLRANGE:
	case ACT_EL_RLRANGE:
	case ACT_EL_ULRANGE: {
		asn1p_value_t *vv[3];
		int k;
		const asn1p_value_t *sv = g_root_value;
		asn1p_expr_t *st = g_root_type;
		vv[0] = ct->value;
		vv[1] = ct->range_start;
		vv[2] = ct->range_stop;
		if(asn1f_keep_object_name(arg, ct)) return -1;
		if(expand_value_instances(arg, ct->containedSubtype, depth))
			ret = -1;
		for(k = 0; k < 3; k++) {
			if(!vv[k]) continue;
			if(vv[k]->type == ATV_VALUESET) {
				/* ({ v1 | v2 }): values of the same type */
				if(expand_constraint_typed(arg, vv[k]->value.constraint,
				                           expr, depth))
					ret = -1;
				continue;
			}
			if(text_names_template(arg, vv[k])) {
				g_root_type = typed_root(arg, expr);
				g_root_value = g_root_type ? vv[k] : NULL;
			}
			if(expand_value_instances(arg, vv[k], depth)) ret = -1;
			g_root_value = sv;
			g_root_type = st;
		}
		return ret;
	}
	case ACT_CA_SET:
	case ACT_CA_CSV:
	case ACT_CA_UNI:
	case ACT_CA_INT:
	case ACT_CA_EXC:
	case ACT_CA_AEX:
		if(expand_value_instances(arg, ct->containedSubtype, depth)) ret = -1;
		if(expand_value_instances(arg, ct->value, depth)) ret = -1;
		if(expand_value_instances(arg, ct->range_start, depth)) ret = -1;
		if(expand_value_instances(arg, ct->range_stop, depth)) ret = -1;
		for(i = 0; i < ct->el_count; i++)
			if(expand_constraint_typed(arg, ct->elements[i], expr, depth))
				ret = -1;
		return ret;
	default:
		return expand_constraint_instances(arg, ct, depth);
	}
}

/*
 * Whether "p{" in the text of an object names a parameterized object.  Text
 * in quotes is not read.
 */
int
asn1f_text_has_object_instance(arg_t *arg, const char *text) {
	const char *p = text;

	while(*p) {
		const char *s = p;
		char name[128];
		asn1p_expr_t *t, *type;
		asn1p_module_t *mod;
		int i;

		if(*p == '"') {
			p++;
			while(*p && *p != '"') p++;
			if(*p) p++;
			continue;
		}
		while(isalnum((unsigned char)*p) || *p == '-') p++;
		if(p == s) {
			p++;
			continue;
		}
		if(!islower((unsigned char)*s) || (size_t)(p - s) >= sizeof(name))
			continue;
		while(isspace((unsigned char)*p)) p++;
		if(*p != '{') continue;
		memcpy(name, s, p - s);
		name[p - s] = 0;
		name[strcspn(name, " \t\r\n")] = 0;
		mod = arg->mod;
		if(s > text + 1 && s[-1] == '.') {	/* "M.p{" */
			const char *m = s - 1;
			char mname[128];
			while(m > text && (isalnum((unsigned char)m[-1])
					   || m[-1] == '-')) m--;
			if((size_t)(s - 1 - m) >= sizeof(mname)) continue;
			memcpy(mname, m, s - 1 - m);
			mname[s - 1 - m] = 0;
			if(!strncmp(mname, ASN1F_BODY_VALUE,
				    strlen(ASN1F_BODY_VALUE)))
				memmove(mname, mname + strlen(ASN1F_BODY_VALUE),
					strlen(mname + strlen(ASN1F_BODY_VALUE)) + 1);
			mod = asn1f_lookup_module(arg, mname, NULL);
		}
		t = lookup_value_in_scope(arg, mod, name);
		if(!t || t->meta_type != AMT_VALUE || !t->lhs_params) continue;
		for(type = t, i = 0; type && i < 16; i++) {
			if(type->meta_type == AMT_OBJECTCLASS) return 1;
			type = type->reference ? WITH_MODULE(type->module,
				asn1f_lookup_symbol(arg, 0, type->reference)) : NULL;
		}
	}
	return 0;
}

int
asn1f_expand_instance(arg_t *arg, asn1p_value_t *v) {
	/* the object is read in the module of the set which is evaluated */
	g_dest_mod = arg->expr && arg->expr->module
		? arg->expr->module : arg->mod;
	return expand_value_instances(arg, v, 0);
}

/* The same for a set which stands in the module "mod" */
static int
expand_set_instances(arg_t *arg, asn1p_module_t *mod, asn1p_constraint_t *ct) {
	arg_t in = *arg;
	asn1p_module_t *dest = g_dest_mod;
	int ret;

	in.mod = g_dest_mod = mod;
	ret = expand_constraint_instances(&in, ct, 0);
	g_dest_mod = dest;
	return ret;
}

/*
 * bake_actuals() for a set of a parameterized type in the module "mod".
 * -1 if the actual parameters could not all be written.
 */
static int
bake_set_actuals(arg_t *arg, asn1p_module_t *mod, asn1p_value_t *v,
		asn1p_expr_t *tmpl) {
	arg_t in = *arg;
	asn1p_module_t *dest = g_dest_mod;
	asn1p_expr_t *bind;

	/* each value is written as it reads where its actual is (9.8) */
	TQ_FOR(bind, &v->charlist_actuals->members, next) {
		asn1p_value_t *bv = bind->value, *literal;
		char *text = NULL;
		size_t len = 0, cap = 64;

		if(!bv || bind->meta_type == AMT_TYPEREF) continue;
		in.mod = g_dest_mod = bind->module ? bind->module : mod;
		text = malloc(cap);
		literal = text && !actual_text(&in, 1, bv, &text, &len, &cap, 0)
			? asn1p_value_frombuf(text, (int)len, 1) : NULL;
		free(text);
		if(!literal) {
			g_dest_mod = dest;
			return -1;
		}
		literal->type = ATV_UNPARSED;
		asn1p_value_free(bv);
		bind->value = literal;
	}
	in.mod = g_dest_mod = mod;
	bake_actuals(&in, 0, v, tmpl);
	g_dest_mod = dest;
	return v->charlist_actuals ? -1 : 0;
}

int
asn1f_expand_value_instances(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	int ret = 0;

	g_dest_mod = arg->mod;

	g_root_type = expr;
	if(expr->meta_type == AMT_VALUE) {
		g_root_value = expr->value;
		if(expand_value_instances(arg, expr->value, 0))
			ret = -1;
	}
	g_root_value = expr->marker.default_value;
	if(expand_value_instances(arg, expr->marker.default_value, 0))
		ret = -1;
	g_root_value = NULL;
	g_root_type = NULL;
	{
		/* only a type whose structure is known reads its braces by it */
		int typed = (expr->meta_type == AMT_TYPE
			     || expr->meta_type == AMT_TYPEREF
			     || expr->meta_type == AMT_VALUESET)
			    && !expr->rhs_pspecs;
		if(typed ? expand_constraint_typed(arg, expr->constraints, expr, 0)
		         : expand_constraint_instances(arg, expr->constraints, 0))
			ret = -1;
	}
	{
		const asn1p_ref_t *er = expr->rhs_pspecs && expr->reference
			&& expr->reference->comp_count == 1 ? expr->reference : NULL;
		asn1p_expr_t *tmpl = er
			? find_param_template(arg, er->components[0].name) : NULL;
		/*
		 * An instance and each member of it keep the actual parameters
		 * the instance was made with, not the reference: their template
		 * is the assignment of the name of the instance that it is a
		 * specialization of, whose governors read the braced actuals.
		 */
		if(!tmpl && expr->rhs_pspecs
		   && (expr->rhs_pspecs->_mark & TM_PSPECS_INHERITED)) {
			const asn1p_expr_t *top = expr;
			while(top->parent_expr) top = top->parent_expr;
			if(top->spec_index >= 0) tmpl = template_of_instance(arg, top);
		}
		if(expand_pspecs_instances_of(arg, expr->rhs_pspecs, 0, tmpl))
			ret = -1;
	}
	return ret;
}
