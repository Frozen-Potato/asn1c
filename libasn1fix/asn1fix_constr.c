#include "asn1fix_internal.h"

static int _asn1f_check_if_tag_must_be_explicit(arg_t *arg, asn1p_expr_t *v);
static int _asn1f_compare_tags(arg_t *arg, asn1p_expr_t *a, asn1p_expr_t *b);
static int _asn1f_fix_type_tag(arg_t *arg, asn1p_expr_t *expr);

/* A type on the way from the outermost COMPONENTS OF to the one looked at. */
struct coft_path {
	const asn1p_expr_t *type;
	const struct coft_path *up;
	int in_template;	/* The body of a parameterized type */
};

/*
 * A loop which _asn1f_components_of_loop() cannot see (through an actual
 * parameter) shows only while it is replaced: more nested COMPONENTS OF
 * than this in one type are taken for a loop.
 */
#define COFT_MAX_NESTED	100

/*
 * The parameterized type named by a reference, without instantiating it:
 * every instance has the COMPONENTS OF written in its body.
 */
static asn1p_expr_t *
_asn1f_find_template(arg_t *arg, asn1p_module_t *mod, const asn1p_ref_t *ref) {
	int hops;

	for(hops = 0; hops < 16 && ref; hops++) {
		const char *name = ref->components[ref->comp_count - 1].name;
		asn1p_expr_t *target = asn1f_lookup_in_module(mod, name);
		if(!target) {
			mod = asn1f_lookup_in_imports(arg, mod, name);
			if(!mod) break;
			target = asn1f_lookup_in_module(mod, name);
			if(!target) break;
		}
		if(target->lhs_params) return target;
		if(target->expr_type != A1TC_REFERENCE) break;
		ref = target->reference;
		mod = target->module;
	}

	return NULL;
}

/* The type whose components a COMPONENTS OF of the loop search takes. */
static asn1p_expr_t *
_asn1f_components_of_target(arg_t *arg, asn1p_expr_t *coft, int in_template) {
	const asn1p_paramlist_t *params;
	asn1p_expr_t *p;
	int i;

	if(!in_template && !coft->rhs_pspecs)
		return asn1f_find_terminal_type(arg, coft);

	/* A parameter of the template is not a type of the module. */
	for(p = coft; p && coft->reference; p = p->parent_expr) {
		params = p->lhs_params;
		for(i = 0; params && i < params->params_count; i++) {
			if(!strcmp(params->params[i].argument,
				coft->reference->components[0].name))
				return NULL;
		}
	}

	return _asn1f_find_template(arg, coft->module, coft->reference);
}

/*
 * Whether the replacement of the COMPONENTS OF which arg->expr holds by the
 * components of type would never end: the root of type, or of a type written
 * inside it, leads back to arg->expr, or takes components from a type which
 * is on the path. Extension additions are not taken (X.680 25.5).
 */
static int
_asn1f_components_of_loop(arg_t *arg, asn1p_expr_t *type,
		const struct coft_path *path) {
	struct coft_path here = { type, path,
		type->lhs_params || (path && path->in_template) };
	const struct coft_path *p;
	asn1p_expr_t *memb;
	int markers = 0;

	if(type == arg->expr) return 1;
	for(p = path; p; p = p->up)
		if(p->type == type) return 1;

	TQ_FOR(memb, &(type->members), next) {
		if(memb->expr_type == A1TC_EXTENSIBLE)
			markers++;
		if(markers == 1) continue;
		if(memb->expr_type == A1TC_COMPONENTS_OF) {
			asn1p_expr_t *coft = TQ_FIRST(&memb->members);
			asn1p_expr_t *target = _asn1f_components_of_target(arg,
				coft, here.in_template);
			if(target
			&& _asn1f_components_of_loop(arg, target, &here))
				return 1;
		} else if(_asn1f_components_of_loop(arg, memb, &here)) {
			return 1;
		}
	}

	return 0;
}

/*
 * A copy made with the actual parameters also has the ones which the
 * members of an instance only inherited from it: they are not theirs.
 */
static void
_asn1f_drop_inherited_actuals(asn1p_expr_t *type) {
	asn1p_expr_t *memb;

	if(type->rhs_pspecs
	&& (type->rhs_pspecs->_mark & TM_PSPECS_INHERITED)) {
		asn1p_expr_free(type->rhs_pspecs);
		type->rhs_pspecs = NULL;
	}
	TQ_FOR(memb, &(type->members), next)
		_asn1f_drop_inherited_actuals(memb);
}

static int
_asn1f_fix_default_tag_mode(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;

	/* A mode written with the tag is checked where the type is fixed */
	if(expr->tag.tag_class == TC_NOCLASS
	|| expr->tag.tag_mode != TM_DEFAULT)
		return 0;

	return _asn1f_fix_type_tag(arg, expr);
}

/*
 * The tags of a referenced type take the tagging mode of the module they are
 * written in (X.680 31.2.7), which the module copying its components may not
 * have. The referenced type may not be fixed yet, so this is done here,
 * before the copy.
 */
static int
_asn1f_fix_tags_at_home(arg_t *arg, asn1p_expr_t *type) {
	asn1p_expr_t *saved = arg->expr;
	int ret;

	arg->expr = type;
	ret = WITH_MODULE(type->module,
		asn1f_recurse_expr(arg, _asn1f_fix_default_tag_mode));
	arg->expr = saved;

	return ret;
}

/* Whether a component of the list has a tag written with it (X.680 25.4). */
static int
_asn1f_has_textual_tag(const asn1p_expr_t *list) {
	const asn1p_expr_t *v;

	TQ_FOR(v, &(list->members), next) {
		if(v->tag.tag_class != TC_NOCLASS)
			return 1;
	}

	return 0;
}

/* The lists written inside a copied component keep their automatic tagging */
static int
_asn1f_select_autotags(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;

	switch(expr->expr_type) {
	case ASN_CONSTR_SEQUENCE:
	case ASN_CONSTR_SET:
	case ASN_CONSTR_CHOICE:
		if(!_asn1f_has_textual_tag(expr))
			expr->auto_tags_OK = 1;
		break;
	default:
		break;
	}

	return 0;
}

/*
 * The copy of a type written in another module, one with AUTOMATIC TAGS: its
 * lists are tagged because of that module (X.680 25.4 NOTE 2, 25.10 NOTE 3),
 * which may not have been tagged yet. A list without a written tag means
 * that: the referenced type has not been tagged, or has nothing to tag.
 */
static int
_asn1f_autotag_at_home(arg_t *arg, asn1p_expr_t *copy) {
	int top_untagged = !_asn1f_has_textual_tag(copy);
	asn1p_expr_t *memb;
	int r_value = 0;

	/* Numbered after COMPONENTS OF of its own (X.680 25.8) */
	arg->expr = copy;
	if(top_untagged && asn1f_pull_components_of(arg))
		r_value = -1;

	TQ_FOR(memb, &(copy->members), next) {
		arg->expr = memb;
		if(asn1f_recurse_expr(arg, _asn1f_select_autotags))
			r_value = -1;
	}

	arg->expr = copy;
	if(top_untagged) {
		copy->auto_tags_OK = 1;
		if(asn1f_fix_constr_autotag(arg))
			r_value = -1;
	}

	return r_value;
}

/*
 * The named numbers of a copied component: the referenced type may not have
 * been through this yet, and the type copying it has been.
 */
static int
_asn1f_number_copied(arg_t *arg) {
	int r_value = 0;

	if(asn1f_fix_enum(arg))
		r_value = -1;
	if(asn1f_fix_integer(arg))
		r_value = -1;

	return r_value;
}

/*
 * The components of a SEQUENCE or SET, those of its [[ ]] groups among them,
 * one after another: the one which follows v, or the first one.
 */
static asn1p_expr_t *
_asn1f_next_component(const asn1p_expr_t *list, asn1p_expr_t *v) {
	if(v && v->parent_expr != list) {	/* In a group */
		asn1p_expr_t *next = TQ_NEXT(v, next);
		if(next) return next;
		v = TQ_NEXT(v->parent_expr, next);
	} else if(v) {
		v = TQ_NEXT(v, next);
	} else {
		v = TQ_FIRST(&list->members);
	}

	while(v && asn1f_is_ext_group(v) && TQ_FIRST(&v->members) == NULL)
		v = TQ_NEXT(v, next);
	if(v && asn1f_is_ext_group(v))
		return TQ_FIRST(&v->members);

	return v;
}

/*
 * The identifiers of the components, together with those which COMPONENTS OF
 * has copied and those of the [[ ]] groups, shall all be distinct (X.680
 * 25.14, 27). asn1f_check_unique_expr() has compared those written in the same
 * braces; only the other pairs are reported here, after all of COMPONENTS OF,
 * also that in a group, has been replaced.
 */
int
asn1f_check_constr_identifiers(arg_t *arg) {
	asn1p_expr_t *list = arg->expr;
	genhash_t *seen;
	asn1p_expr_t *v;
	int r_value = 0;

	switch(list->expr_type) {
	case ASN_CONSTR_SEQUENCE:
	case ASN_CONSTR_SET:
		break;
	default:
		return 0;
	}
	/* A [[ ]] group adds to the components of the type which holds it */
	if(asn1f_is_ext_group(list))
		return 0;

	seen = genhash_new(cmpf_string, hashf_string, NULL, NULL);
	if(!seen) return -1;

	for(v = _asn1f_next_component(list, NULL); v;
	    v = _asn1f_next_component(list, v)) {
		asn1p_expr_t *first;
		int copied;

		if(!v->Identifier || v->expr_type == A1TC_EXTENSIBLE)
			continue;
		first = genhash_get(seen, v->Identifier);
		if(!first) {
			if(genhash_add(seen, v->Identifier, v)) {
				r_value = -1;
				break;
			}
			continue;
		}
		copied = (first->_mark | v->_mark) & TM_FROM_COMPONENTS_OF;
		if(copied || first->parent_expr != v->parent_expr) {
			FATAL("Clash detected: \"%s\" at line %d has similar "
				"identifier with \"%s\" at line %d (%sX.680 25.14)",
				first->Identifier, first->_lineno,
				v->Identifier, v->_lineno,
				copied ? "COMPONENTS OF, " : "");
			r_value = -1;
		}
	}

	genhash_destroy(seen);
	return r_value;
}

int
asn1f_pull_components_of(arg_t *arg) {
	TQ_HEAD(asn1p_expr_t) list;
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *memb;
	int r_value = 0;
	int nested = 0;	/* Replacements made after meeting a nested one */

	switch(expr->expr_type) {
	case ASN_CONSTR_SEQUENCE:
	case ASN_CONSTR_SET:
		break;
	default:
		return 0;
	}

	TQ_INIT(&list);

	/*
	 * Look into
	 */
	while((memb = TQ_REMOVE(&(expr->members), next))) {
		asn1p_expr_t *coft;	/* COMPONENTS OF thing itself */
		asn1p_expr_t *terminal;	/* Terminal of the referenced type */
		int tailroot;		/* COMPONENTS OF stands after the 2nd marker */

		if(memb->expr_type != A1TC_COMPONENTS_OF) {
			TQ_ADD(&list, memb, next);
			continue;
		}

		tailroot = memb->_mark & TM_TAILROOT;
		coft = TQ_FIRST(&memb->members);
		assert(coft);
		assert(!TQ_NEXT(coft, next));

		/*
		 * Find the referenced type.
		 */
		terminal = asn1f_find_terminal_type(arg, coft);
		if(!terminal || (terminal->expr_type != expr->expr_type)
		/* INSTANCE OF is not a sequence type (X.680 25.4) */
		|| (terminal->_mark & TM_INSTANCE_OF)) {
			FATAL("COMPONENTS OF at line %d "
				"must reference a %s type",
				coft->_lineno,
				expr->expr_type==ASN_CONSTR_SET
					? "SET" : "SEQUENCE"
			);
			/*
			 * Drop it: the later steps (automatic tagging among
			 * them) expect a component with a type.
			 */
			asn1p_expr_free(memb);
			r_value = -1;
			continue;
		}

		if(nested > COFT_MAX_NESTED
		|| _asn1f_components_of_loop(arg, terminal, NULL)) {
			FATAL("COMPONENTS OF at line %d references a type "
				"which contains itself through COMPONENTS OF",
				coft->_lineno);
			asn1p_expr_free(memb);
			r_value = -1;
			continue;
		}

		if(nested) {
			nested++;
		} else {
			int markers = 0;	/* Root components only */
			TQ_FOR(coft, &(terminal->members), next) {
				if(coft->expr_type == A1TC_EXTENSIBLE)
					markers++;
				else if(markers != 1
				&& coft->expr_type == A1TC_COMPONENTS_OF)
					nested = 1;
			}
		}
		if(_asn1f_fix_tags_at_home(arg, terminal))
			r_value = -1;

		/*
		 * Clone the final structure.
		 */

		/*
		 * A type not fixed yet still needs the actual parameters of
		 * the parameterized types its components name.
		 */
		coft = nested
			? asn1p_expr_clone_with_actuals(terminal, 1)
			: asn1p_expr_clone(terminal, 1 /* Skip extensions */);
		if(!coft) return -1;	/* ENOMEM */
		if(nested) _asn1f_drop_inherited_actuals(coft);

		/* Numbered in the module which wrote them */
		arg->expr = coft;
		if(WITH_MODULE(terminal->module,
			asn1f_recurse_expr(arg, _asn1f_number_copied)))
			r_value = -1;
		arg->expr = expr;

		if(terminal->module != arg->mod
		&& (terminal->module->module_flags & MSF_AUTOMATIC_TAGS)) {
			coft->module = terminal->module;
			if(WITH_MODULE(terminal->module,
				_asn1f_autotag_at_home(arg, coft)))
				r_value = -1;
			arg->expr = expr;
		}

		if(1) {
			asn1p_expr_free(memb);	/* Don't need it anymore*/
		} else {
			/* Actual removal clashes with constraints... skip. */
		}

		/*
		 * Move all components of the cloned structure in front of
		 * the members still to be looked at: the referenced type may
		 * have a COMPONENTS OF which is not replaced yet.
		 */
		TQ_FOR(memb, &(coft->members), next) {
			/* The place of COMPONENTS OF decides, not the clone's */
			memb->_mark = (memb->_mark & ~TM_TAILROOT) | tailroot;
			memb->_mark |= TM_FROM_COMPONENTS_OF;
			memb->parent_expr = expr;
		}
		TQ_CONCAT(&(coft->members), &(expr->members), next);
		TQ_MOVE(&(expr->members), &(coft->members));

		asn1p_expr_free(coft);	/* Remove wrapper */
	}

	/* Move the stuff back */
	TQ_MOVE(&(expr->members), &list);

	return r_value;
}

/*
 * Fix extensibility parts inside constructed types (SEQUENCE, SET, CHOICE).
 */
int
asn1f_fix_constr_ext(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *v;
	TQ_HEAD(asn1p_expr_t) root_list, ext_list, *cur_list;
	int r_value = 0;
	int ext_count = 0;

	switch(expr->expr_type) {
	case ASN_CONSTR_SEQUENCE:
	case ASN_CONSTR_SET:
	case ASN_CONSTR_CHOICE:
		break;
	default:
		return 0;
	}

	DEBUG("(%s) for line %d", expr->Identifier, expr->_lineno);

	TQ_INIT(&root_list);
	TQ_INIT(&ext_list);
	cur_list = &root_list;

	/*
	 * Split the set of fields into two lists, the root list
	 * and the extensions list.
	 */
	while((v = TQ_REMOVE(&(expr->members), next))) {
		if(v->expr_type == A1TC_EXTENSIBLE) {
			ext_count++;
			switch(ext_count) {
			case 1: cur_list = &ext_list; break;
			case 2:
				cur_list = &root_list;
				if(v->value) {
					FATAL("Optional extension marker "
						"must not contain "
						"an exception mark "
						"at line %d", v->_lineno);
					r_value = -1;
				}
				asn1p_expr_free(v);
				continue;
			case 3:
				FATAL("Third extension marker "
				"is not allowed at line %d", v->_lineno);
                /* Fall through */
			default:
				r_value = -1;
			}
		}

		/*
		 * The root components after the second marker go first in the
		 * list (the PER order, X.691 19.9 NOTE 2): remember them, the
		 * BER, DER and XER order is the textual one (X.690 8.9.2).
		 */
		if(ext_count == 2)
			v->_mark |= TM_TAILROOT;
		else
			v->_mark &= ~TM_TAILROOT;
		TQ_ADD(cur_list, v, next);
	}

	/*
	 * Copy the root list and extension list back into the main list.
	 */
	TQ_MOVE(&(expr->members), &root_list);
	while((v = TQ_REMOVE(&ext_list, next)))
		TQ_ADD(&(expr->members), v, next);

	if(arg->mod->module_flags & MSF_EXTENSIBILITY_IMPLIED
	&& ext_count == 0
	/* The sequence of INSTANCE OF is not written in a module */
	&& !(expr->_mark & TM_INSTANCE_OF)) {
		v = asn1p_expr_new(0, arg->mod);
		if(v) {
			v->Identifier = strdup("...");
			v->expr_type = A1TC_EXTENSIBLE;
			v->meta_type = AMT_TYPE;
			v->_lineno = expr->_lineno;	/* The best we can do */
			if(v->Identifier == NULL) {
				asn1p_expr_free(v);
				r_value = -1;
			} else {
				asn1p_expr_add(expr, v);
			}
		} else {
			r_value = -1;
		}
	}

	return r_value;
}


int
asn1f_fix_constr_tag(arg_t *arg, int fix_top_level) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *v;
	int root_tagged = 0;	/* The root component is manually tagged */
	int ext_tagged = 0;	/* The extensions are manually tagged */
	int component_number = 0;
	int r_value = 0;

	DEBUG("(%s) for line %d", expr->Identifier, expr->_lineno);

	/*
	 * Fix the top-level type itself first.
	 */
	if(fix_top_level) {
		if(expr->tag.tag_class == TC_NOCLASS)
			return r_value;

		if(_asn1f_fix_type_tag(arg, expr))
			r_value = -1;

		return r_value;
	}

	switch(expr->expr_type) {
	case ASN_CONSTR_SEQUENCE:
	case ASN_CONSTR_SET:
	case ASN_CONSTR_CHOICE:
		break;
	case ASN_CONSTR_SEQUENCE_OF:
	case ASN_CONSTR_SET_OF:
		/*
		 * The element of a list written as [n] Type takes the
		 * tagging of the module (X.680 31.2.7), like a component.
		 */
		TQ_FOR(v, &(expr->members), next) {
			if(v->tag.tag_class == TC_NOCLASS)
				continue;
			if(_asn1f_fix_type_tag(arg, v))
				r_value = -1;
		}
		return r_value;
	default:
		return 0;
	}

	TQ_FOR(v, &(expr->members), next) {

		if(v->expr_type == A1TC_EXTENSIBLE) {
			component_number++;
			continue;
		}

		if(v->tag.tag_class == TC_NOCLASS) {
			continue;
		}

		switch(component_number) {
		case 0: case 2:
			root_tagged = 1; break;
		default:
			ext_tagged = 1; break;
		}

		if(_asn1f_fix_type_tag(arg, v))
			r_value = -1;

	}

	if((arg->mod->module_flags & MSF_AUTOMATIC_TAGS)
	&& !root_tagged) {
		if(ext_tagged) {
			/* X.690: 28.4 */
			FATAL("In %s at line %d: "
				"extensions are tagged "
				"but root components are not",
				expr->Identifier, expr->_lineno);
			r_value = -1;
		} else {
			/* Make a decision on automatic tagging */
			expr->auto_tags_OK = 1;
		}
	}

	return r_value;
}

static int
_asn1f_fix_type_tag(arg_t *arg, asn1p_expr_t *expr) {
	int must_explicit = _asn1f_check_if_tag_must_be_explicit(arg, expr);
	int module_impl_tags = (arg->mod->module_flags
				& (MSF_IMPLICIT_TAGS | MSF_AUTOMATIC_TAGS));
	int r_value = 0;

	if(expr->tag.tag_mode == TM_DEFAULT) {
		if(must_explicit || module_impl_tags == 0)
			expr->tag.tag_mode = TM_EXPLICIT;
		else
			expr->tag.tag_mode = TM_IMPLICIT;
	}

	/*
	 * Perform a final sanity check.
	 */
	if(must_explicit) {
		if(expr->tag.tag_mode == TM_IMPLICIT) {
			FATAL("%s tagged in IMPLICIT mode "
				"but must be EXPLICIT at line %d (X.680 31.2.9)",
				expr->Identifier, expr->_lineno);
			r_value = -1;
		} else {
			expr->tag.tag_mode = TM_EXPLICIT;
		}
	}

	return r_value;
}

/*
 * A [[ ]] extension addition group: the unnamed OPTIONAL SEQUENCE component
 * the parser makes of it (asn1p_y.y); the compiler names it ext<N> and
 * flags it EM_EXTENSION_GROUP later.
 */
int
asn1f_is_ext_group(const asn1p_expr_t *v) {
	return (v->marker.flags & EM_EXTENSION_GROUP)
		|| (v->expr_type == ASN_CONSTR_SEQUENCE
			&& v->meta_type == AMT_TYPE
			&& (v->marker.flags & EM_OPTIONAL)
			&& v->Identifier == NULL
			&& v->parent_expr
			&& (v->parent_expr->expr_type == ASN_CONSTR_SEQUENCE
				|| v->parent_expr->expr_type == ASN_CONSTR_SET));
}

/* Tag v automatically with the next number (X.680 25.3). */
static int
_asn1f_autotag_one(arg_t *arg, asn1p_expr_t *v, asn1c_integer_t *tag_value) {
	int must_explicit;

	/*
	 * A COMPONENTS OF can be left here: the referenced type had one of its
	 * own which was not replaced yet when its components were copied. It
	 * has no type to tag.
	 */
	if(v->expr_type == A1TC_COMPONENTS_OF) {
		FATAL("COMPONENTS OF at line %d could not be replaced "
			"by the components of the type it references",
			TQ_FIRST(&v->members)->_lineno);
		return -1;
	}

	must_explicit = _asn1f_check_if_tag_must_be_explicit(arg, v);
	v->tag.tag_class = TC_CONTEXT_SPECIFIC;
	v->tag.tag_mode = must_explicit ? TM_EXPLICIT : TM_IMPLICIT;
	v->tag.tag_value = (*tag_value)++;
	return 0;
}

int
asn1f_fix_constr_autotag(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *v;
	asn1c_integer_t tag_value = 0;
	int r_value = 0;

	/*
	 * The components of a [[ ]] group are tagged as components of the
	 * type holding it (X.680 25.3), there: the group itself has no tag.
	 */
	if(asn1f_is_ext_group(expr))
		return 0;

	switch(expr->expr_type) {
	case ASN_CONSTR_SEQUENCE:
	case ASN_CONSTR_SET:
	case ASN_CONSTR_CHOICE:
		if(expr->auto_tags_OK)
			break;
		/* Automatic tagging is not applicable */
		/* Fall through */
	default:
		return 0;
	}

	DEBUG("(%s) for line %d", expr->Identifier, expr->_lineno);

	TQ_FOR(v, &(expr->members), next) {
		if(v->expr_type == A1TC_EXTENSIBLE) {
			/* 28.5, d) */
			continue;
		}

		if(0) {
			/* This may be not true in case COMPONENTS OF */
			assert(v->tag.tag_class == TC_NOCLASS);
		}

		if(asn1f_is_ext_group(v)) {
			asn1p_expr_t *gv;
			TQ_FOR(gv, &(v->members), next) {
				if(gv->expr_type == A1TC_EXTENSIBLE) continue;
				if(_asn1f_autotag_one(arg, gv, &tag_value)) r_value = -1;
			}
			continue;
		}

		if(_asn1f_autotag_one(arg, v, &tag_value)) r_value = -1;
	}

	return r_value;
}

/*
 * Check that tags are distinct.
 */
int
asn1f_check_constr_tags_distinct(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *v;
	asn1p_expr_t **comp = NULL;    /* The components, groups opened */
	int *opt = NULL;        /* Whether each is non-mandatory */
	int n = 0, cap = 0, i, j;
	int r_value = 0;

	switch(expr->expr_type) {
	case ASN_CONSTR_SEQUENCE:
	case ASN_CONSTR_SET:
	case ASN_CONSTR_CHOICE:
		break;
	default:
		return 0;
	}

	/*
	 * The components of a [[ ]] group count as components of this type
	 * (X.680 25.3), each non-mandatory (the group may be absent); the group
	 * itself has no tag.
	 */
	TQ_FOR(v, &(expr->members), next) {
		asn1p_expr_t *gv;
		int group = asn1f_is_ext_group(v);
		for(gv = group ? TQ_FIRST(&(v->members)) : v; gv;
			gv = group ? TQ_NEXT(gv, next) : NULL) {
			if(n == cap) {
				int nc = cap ? 2 * cap : 16;
				void *p1 = realloc(comp, nc * sizeof(*comp));
				void *p2;
				if(!p1) { free(comp); free(opt); return -1; }
				comp = p1;
				p2 = realloc(opt, nc * sizeof(*opt));
				if(!p2) { free(comp); free(opt); return -1; }
				opt = p2;
				cap = nc;
			}
			comp[n] = gv;
			opt[n] = group || gv->marker.flags;
			n++;
		}
	}

	/* Direct tags in increasing order prove global distinctness. */
	if(!arg->debug) {
		for(i = 0; i < n; i++) {
			if(comp[i]->tag.tag_class == TC_NOCLASS
			   || comp[i]->tag.tag_value < 0
			   || (i && comp[i-1]->tag.tag_value >= comp[i]->tag.tag_value))
				break;
		}
		if(i == n) {
			free(comp);
			free(opt);
			return 0;
		}
	}

	for(i = 0; i < n; i++) {
		/*
		 * In every series of non-mandatory components,
		 * the tags must be distinct from each other AND the
		 * tag of the following mandatory component.
		 * For SET and CHOICE treat everything as a big set of
		 * non-mandatory components.
		 */
		if(expr->expr_type != ASN_CONSTR_SEQUENCE || opt[i]) {
			for(j = i + 1; j < n; j++) {
				DEBUG("S/C comparing tags %s s. %s",
					comp[i]->Identifier, comp[j]->Identifier);
				if(_asn1f_compare_tags(arg, comp[i], comp[j]))
					r_value = -1;
				if(expr->expr_type == ASN_CONSTR_SEQUENCE
				&& !opt[j]) break;
			}
		}
	}

	free(comp);
	free(opt);
	return r_value;
}

static int
_asn1f_check_if_tag_must_be_explicit(arg_t *arg, asn1p_expr_t *v) {
	struct asn1p_type_tag_s tag;
	struct asn1p_type_tag_s save_tag;
	asn1p_expr_t *reft;
	int ret;

	if(v->_mark & TM_TYPE_DUMMY) return 1;

	/*
	 * Fetch the _next_ tag for this type.
	 */
	save_tag = v->tag;			/* Save existing tag */
	memset(&v->tag, 0, sizeof(v->tag));	/* Remove it temporarily */
	ret = asn1f_fetch_outmost_tag(arg->asn, arg->ns, arg->mod, v, &tag, 0);
	v->tag = save_tag;			/* Restore the tag back */

	if(ret == 0) return 0;	/* If found tag, it's okay */

	reft = asn1f_find_terminal_type(arg, v);
	if(reft) {
		switch(reft->expr_type) {
		case ASN_TYPE_ANY:
		case ASN_CONSTR_OPEN_TYPE:
		case ASN_CONSTR_CHOICE:
			return 1;
		default:
			return 0;
		}
	}

	return 0;
}

/*
 * Check that the tags are distinct.
 */
static int
_asn1f_compare_tags(arg_t *arg, asn1p_expr_t *a, asn1p_expr_t *b) {
	struct asn1p_type_tag_s ta, tb;
	int ra, rb;
	int ret;

	ra = asn1f_fetch_outmost_tag(arg->asn, arg->ns, arg->mod, a,
			&ta, AFT_IMAGINARY_ANY);
	rb = asn1f_fetch_outmost_tag(arg->asn, arg->ns, arg->mod, b,
			&tb, AFT_IMAGINARY_ANY);

	/*
	 * If both tags are explicitly or implicitly given, use them.
	 */
	DEBUG("Fetching outmost tags: %d, %d", ra, rb);
	if(ra == 0 && rb == 0) {
		/*
		 * Simple case: fetched both tags.
		 */

		if((ta.tag_value == tb.tag_value
			&& ta.tag_class == tb.tag_class)
		|| ta.tag_value == -1	/* Spread IMAGINARY ANY tag... */
		|| tb.tag_value == -1	/* ...it is an evil virus, fear it! */
		) {
			char tagbuf[2][TAG2STRING_BUFFER_SIZE];
			char *p = (a->expr_type == A1TC_EXTENSIBLE)
				?"potentially ":"";
			FATAL("Processing %s at line %d: component \"%s\" at line %d %shas the same tag "
				"as component \"%s\" at line %d",
				arg->expr->Identifier,
				arg->expr->_lineno,
				a->Identifier,
				a->_lineno,
				p,
				b->Identifier,
				b->_lineno
			);
			FATAL("Consider adding AUTOMATIC TAGS "
				"after module %s DEFINITIONS, "
				"or manually tag components",
				arg->expr->module->ModuleName);
			DEBUG("Tags: %s %s  vs.  %s %s",
				asn1p_tag2string(&ta, tagbuf[0]),
				a->Identifier,
				asn1p_tag2string(&tb, tagbuf[1]),
				b->Identifier
			);
			if((arg->mod->module_flags & MSF_EXTENSIBILITY_IMPLIED)
			&& (a->expr_type == A1TC_EXTENSIBLE)
			&& (b->expr_type == A1TC_EXTENSIBLE)) {
				FATAL("The previous error is due to "
					"improper use of "
					"EXTENSIBILITY IMPLIED flag "
					"of module %s",
					arg->mod->ModuleName);
			}
			return -1;
		} else {
			/* Tags are distinct */
			return 0;
		}
	}

	/**********************************************************
	 * Now we must perform some very funny recursion to check
	 * multiple components of CHOICE type, etc.
	 */

	DEBUG("Comparing tags %s:%x <-> %s:%x",
		a->Identifier, a->expr_type,
		b->Identifier, b->expr_type);

	if(ra && a->meta_type == AMT_TYPEREF) {

		DEBUG(" %s is a type reference", a->Identifier);

        a = asn1f_lookup_symbol(arg, a->rhs_pspecs, a->reference);
        if(!a) return 0;	/* Already FATAL()'ed somewhere else */
        return WITH_MODULE(a->module, _asn1f_compare_tags(arg, a, b));
    }

	if(ra && a->expr_type == ASN_CONSTR_CHOICE) {
		asn1p_expr_t *v;

		DEBUG(" %s is a choice type (%d)", a->Identifier, a->_mark);

		/*
		 * Iterate over members of CHOICE.
		 */
		//if(a->_mark & TM_RECURSION) return 0;
		TQ_FOR(v, &(a->members), next) {
			//a->_mark |= TM_RECURSION;
			ret = _asn1f_compare_tags(arg, v, b);
			//a->_mark &= ~TM_RECURSION;
			if(ret) return ret;
		}
		return 0;
	}

	if(rb && b->expr_type == ASN_CONSTR_CHOICE) {
		return _asn1f_compare_tags(arg, b, a);
	}

	if(a->_mark & TM_RECURSION) return 0;
	if(b->_mark & TM_RECURSION) return 0;
	a->_mark |= TM_RECURSION;
	b->_mark |= TM_RECURSION;
	ret = _asn1f_compare_tags(arg, b, a);
	a->_mark &= ~TM_RECURSION;
	b->_mark &= ~TM_RECURSION;

	return ret;
}

