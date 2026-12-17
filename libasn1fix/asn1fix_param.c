#include "asn1fix_internal.h"

/*
 * How deep the specializations of one parameterized type may nest: one made
 * while fixing another one of the same type is nested in it. A definition
 * whose specializations nest without end, each with different parameters
 * (T{X} ::= SEQUENCE { b T{SEQUENCE OF X} OPTIONAL }), would otherwise make
 * new ones forever.
 */
#define	ASN1F_MAX_SPEC_NESTING	64

typedef struct resolver_arg {
	asn1p_expr_t	  *(*resolver)(asn1p_expr_t *, void *arg);
	arg_t		  *arg;
	asn1p_expr_t	  *original_expr;
	asn1p_paramlist_t *lhs_params;
	asn1p_expr_t	  *rhs_pspecs;
	char		  *resolved_name;
	int           target_governed;    /* the last target's parameter has a governor */
	int           bind_braced_values;
} resolver_arg_t;

static asn1p_expr_t *resolve_expr(asn1p_expr_t *, void *resolver_arg);
static int compare_specializations(const asn1p_expr_t *a, const asn1p_expr_t *b);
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

/* Keep the text of a braced value and capture the actual parameters it
 * names, in their source modules. */
static asn1p_expr_t *
bind_braced(resolver_arg_t *rarg, asn1p_value_t *v) {
	asn1p_expr_t *result = NULL;
	asn1p_expr_t *actual = TQ_FIRST(&rarg->rhs_pspecs->members);
	asn1p_module_t *module = rarg->original_expr->module;
	int i;

	for(i = 0; i < rarg->lhs_params->params_count; i++) {
		const char *name = rarg->lhs_params->params[i].argument;
		asn1p_expr_t *binding;
		if(!name || !islower((unsigned char)name[0])
		   || !asn1f_braced_mentions(v, name))
			goto next;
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
		binding = asn1p_expr_new(actual ? actual->_lineno : result->_lineno,
		                         actual ? actual->module : NULL);
		if(!binding) goto failed;
		asn1p_expr_add(result->value->charlist_actuals, binding);
		binding->Identifier = strdup(name);
		if(!binding->Identifier) goto failed;
		if(actual && actual->meta_type == AMT_VALUE && actual->value) {
			binding->value = asn1p_value_clone(actual->value);
			if(!binding->value) goto failed;
		}
	next:
		if(actual) actual = TQ_NEXT(actual, next);
	}
	if(!result) errno = ESRCH;
	return result;
failed:
	asn1p_expr_free(result);
	return NULL;
}

static void
resolve_braced_pspecs(resolver_arg_t *rarg, asn1p_expr_t *pspecs) {
	asn1p_expr_t *ap;
	if(!pspecs || !rarg || !rarg->lhs_params) return;
	TQ_FOR(ap, &pspecs->members, next) {
		const char *buf;
		size_t len;
		int i, hit = 0;
		asn1p_constraint_t *ct;
		asn1p_expr_t *tmp, *resolved;
		int lineno;

		if(ap->rhs_pspecs)
			resolve_braced_pspecs(rarg, ap->rhs_pspecs);

		if(ap->meta_type != AMT_VALUE || !ap->value
		   || ap->value->type != ATV_UNPARSED
		   || !ap->value->value.string.buf)
			continue;
		buf = (const char *)ap->value->value.string.buf;
		len = (size_t)ap->value->value.string.size;
		for(i = 0; i < rarg->lhs_params->params_count; i++) {
			const char *argname = rarg->lhs_params->params[i].argument;
			if(argname && isupper((unsigned char)argname[0])
			   && ident_in_text(buf, len, argname)) {
				hit = 1;
				break;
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
		resolved = asn1p_expr_clone_with_resolver(tmp, rarg->resolver, rarg);
		asn1p_expr_free(tmp);
		if(!resolved || !resolved->constraints) {
			if(resolved) asn1p_expr_free(resolved);
			continue;
		}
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
	if(expr->tag.tag_class != TC_NOCLASS && expr->tag.tag_mode == TM_IMPLICIT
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
				errno = EPERM;
				return NULL;
			}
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
	 * Find if this exact specialization has been used already.
	 */
	for(npspecs = 0;
		npspecs < expr->specializations.pspecs_count;
			npspecs++) {
		if(compare_specializations(rhs_pspecs,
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
			   && compare_specializations(rhs_pspecs, entry->actuals) == 0) {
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

	rarg.resolver = resolve_expr;
	rarg.arg = arg;
	rarg.original_expr = expr;
	rarg.lhs_params = expr->lhs_params;
	rarg.rhs_pspecs = rhs_pspecs;
	rarg.resolved_name = NULL;
	rarg.target_governed = 0;
	rarg.bind_braced_values = 1;
	exc = asn1p_expr_clone_with_resolver(expr, resolve_expr, &rarg);
	rarg.bind_braced_values = 0;
	if(!exc) return NULL;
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
	resolve_braced_pspecs(&rarg, exc->rhs_pspecs);

	/* Passing arguments to members and type references */

	target = TQ_FIRST(&expr->members);
	TQ_FOR(m, &exc->members, next) {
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
		resolve_braced_pspecs(&rarg, m->rhs_pspecs);
		target = TQ_NEXT(target, next);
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

static int
compare_specializations(const asn1p_expr_t *a, const asn1p_expr_t *b) {
    return asn1p_expr_compare(a, b);
}

/* Automatic tagging is selected from the template's root components. */
static int
dummy_gets_automatic_tag(const asn1p_expr_t *expr) {
	const asn1p_expr_t *parent = expr->parent_expr;
	const asn1p_expr_t *member;
	int extension = 0;

	if(!parent || !(parent->module->module_flags & MSF_AUTOMATIC_TAGS))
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
 * Give an already tagged actual its own type in the actual's module.
 * Its tag keeps that environment, including when an explicit dummy tag
 * wraps the actual's entire encoding.
 */
static asn1p_expr_t *
reference_tagged_actual(asn1p_expr_t *actual, int lineno) {
	asn1p_module_t *module = actual->module;
	asn1p_expr_t *ref = asn1p_expr_new(lineno, module);
	char name[64];
	unsigned index = 0;

	if(!ref) return NULL;
	do {
		snprintf(name, sizeof(name), "TaggedActual-%d-%u", lineno, ++index);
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
	asn1p_module_member_add(module, actual);
	return ref;
}

static asn1p_expr_t *
resolve_expr(asn1p_expr_t *expr_to_resolve, void *resolver_arg) {
	resolver_arg_t *rarg = resolver_arg;
	arg_t *arg = rarg->arg;
	asn1p_expr_t *expr;
	asn1p_expr_t *nex;

	DEBUG("Resolving %s (meta %d)",
		expr_to_resolve->Identifier, expr_to_resolve->meta_type);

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
			if(nex->tag.tag_class != TC_NOCLASS) {
				asn1p_expr_t *ref = reference_tagged_actual(nex,
				                                            expr_to_resolve->_lineno);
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
			if(ct->type == ACT_EL_TYPE) {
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
