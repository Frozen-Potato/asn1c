#include "asn1fix_internal.h"

static int _asn1f_check_if_tag_must_be_explicit(arg_t *arg, asn1p_expr_t *v);
static int _asn1f_choice_includes_itself(arg_t *arg, asn1p_expr_t *choice);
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
 * Whether the replacement of a COMPONENTS OF in expr goes on for ever: expr
 * is deep inside copies of copies, or one like that was found inside the
 * same copy. The types written inside a copied component are copied whole,
 * so a loop through an actual parameter goes down through them.
 */
static int
_asn1f_components_of_endless(const asn1p_expr_t *expr) {
	static int found;
	const asn1p_expr_t *p;
	int depth = 0;

	for(p = expr; p; p = p->parent_expr)
		if(p->_mark & TM_FROM_COMPONENTS_OF) depth++;
	if(!depth)
		found = 0;
	else if(depth > COFT_MAX_NESTED)
		found = 1;

	return found;
}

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
 * is on the path. The extension additions of a type taken are not (X.680
 * 25.5); those of a type written inside it (whole) are copied with it.
 */
static int
_asn1f_components_of_loop(arg_t *arg, asn1p_expr_t *type,
		const struct coft_path *path, int whole) {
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
		if(markers == 1 && !whole) continue;
		if(memb->expr_type == A1TC_COMPONENTS_OF) {
			asn1p_expr_t *coft = TQ_FIRST(&memb->members);
			asn1p_expr_t *target = _asn1f_components_of_target(arg,
				coft, here.in_template);
			if(target
			&& _asn1f_components_of_loop(arg, target, &here, 0))
				return 1;
		} else if(_asn1f_components_of_loop(arg, memb, &here, 1)) {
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
	|| *asn1p_tag_type_mode(&expr->tag) != TM_DEFAULT)
		return 0;

	return _asn1f_fix_type_tag(arg, expr);
}

/*
 * The tags of a referenced type take the tagging mode of the module they are
 * written in (X.680 31.2.7), which the module copying its components may not
 * have. The referenced type may not be fixed yet, so this is done here,
 * before the copy.
 */
static int _asn1f_select(arg_t *arg);

static int
_asn1f_fix_tags_at_home(arg_t *arg, asn1p_expr_t *type) {
	asn1p_expr_t *saved = arg->expr;
	int ret;

	arg->expr = type;
	/* SelectionTypes written in it are read there too (X.680 30) */
	ret = WITH_MODULE(type->module,
		asn1f_recurse_expr(arg, asn1f_fix_selection));
	if(!ret)
		ret = WITH_MODULE(type->module,
			asn1f_recurse_expr(arg, _asn1f_fix_default_tag_mode));
	arg->expr = saved;

	return ret;
}

/*
 * The flags of the module which decides about the type: the one copying it
 * with COMPONENTS OF is not it.
 */
static int
_asn1f_own_module_flags(const arg_t *arg, const asn1p_expr_t *expr) {
	return asn1p_expr_module_flags(expr,
		(expr->_mark & TM_COPIED_FOREIGN) ? expr->module : arg->mod);
}

static int
_asn1f_mark_foreign(arg_t *arg) {
	arg->expr->_mark |= TM_COPIED_FOREIGN;
	return 0;
}

/*
 * Whether a component of the list has a tag written with it (X.680 25.4):
 * a tag which came through COMPONENTS OF is not written in this list.
 */
static int
_asn1f_has_textual_tag(const asn1p_expr_t *list) {
	const asn1p_expr_t *v;

	TQ_FOR(v, &(list->members), next) {
		if(v->tag.tag_class != TC_NOCLASS
		&& !(v->_mark & (TM_FROM_COMPONENTS_OF | TM_SELECTED)))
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
		if((_asn1f_own_module_flags(arg, expr) & MSF_AUTOMATIC_TAGS)
		&& !_asn1f_has_textual_tag(expr))
			expr->auto_tags_OK = 1;
		break;
	default:
		break;
	}

	return 0;
}

/*
 * The copy of a type written in a module with AUTOMATIC TAGS, which is another
 * module or goes into a list that is not tagged automatically: its lists are
 * tagged because of that module (X.680 25.4 NOTE 2, 25.10 NOTE 3), which may
 * not have been tagged yet. A list without a written tag means that: the
 * referenced type has not been tagged, or has nothing to tag.
 */
static int
_asn1f_autotag_at_home(arg_t *arg, asn1p_expr_t *copy) {
	int top_untagged = !_asn1f_has_textual_tag(copy);
	asn1p_expr_t *memb;
	int r_value = 0;

	/* Numbered after COMPONENTS OF of its own (X.680 25.8) */
	arg->expr = copy;
	/* All of it is tagged below, whatever COMPONENTS OF of its own gives */
	copy->auto_tags_OK = top_untagged;
	if(top_untagged && asn1f_pull_components_of(arg))
		r_value = -1;

	TQ_FOR(memb, &(copy->members), next) {
		arg->expr = memb;
		if(asn1f_recurse_expr(arg, _asn1f_select_autotags))
			r_value = -1;
	}

	arg->expr = copy;
	if(top_untagged) {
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
	/* Whether the list is tagged automatically: a group is as its type */
	int auto_tags = asn1f_is_ext_group(expr)
		? expr->parent_expr->auto_tags_OK : expr->auto_tags_OK;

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
		|| _asn1f_components_of_endless(expr)
		|| _asn1f_components_of_loop(arg, terminal, NULL, 0)) {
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
		 * The members keep the actual parameters written after the
		 * parameterized types they name.
		 */
		coft = asn1p_expr_clone_with_actuals(terminal,
			1 /* Skip extensions */);
		if(!coft) return -1;	/* ENOMEM */
		_asn1f_drop_inherited_actuals(coft);

		/* Numbered in the module which wrote them */
		arg->expr = coft;
		if(WITH_MODULE(terminal->module,
			asn1f_recurse_expr(arg, _asn1f_number_copied)))
			r_value = -1;
		arg->expr = expr;

		if((asn1p_expr_module_flags(terminal, terminal->module)
			& MSF_AUTOMATIC_TAGS)
		&& (terminal->module != arg->mod || !auto_tags)) {
			coft->module = terminal->module;
			if(WITH_MODULE(terminal->module,
				_asn1f_autotag_at_home(arg, coft)))
				r_value = -1;
			arg->expr = expr;
		}

		if(terminal->module != arg->mod) {
			asn1p_expr_t *v;
			TQ_FOR(v, &(coft->members), next) {
				arg->expr = v;
				if(asn1f_recurse_expr(arg, _asn1f_mark_foreign))
					r_value = -1;
			}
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
		/*
		 * A copy of a list fixed already has no second marker any more:
		 * those before the "..." keep their mark.
		 */
		if(ext_count == 2)
			v->_mark |= TM_TAILROOT;
		else if(ext_count)
			v->_mark &= ~TM_TAILROOT;
		TQ_ADD(cur_list, v, next);
	}

	/*
	 * Copy the root list and extension list back into the main list.
	 */
	TQ_MOVE(&(expr->members), &root_list);
	while((v = TQ_REMOVE(&ext_list, next)))
		TQ_ADD(&(expr->members), v, next);

	/*
	 * EXTENSIBILITY IMPLIED concerns the types written in the module
	 * (X.680 13.4), also those which COMPONENTS OF has copied elsewhere.
	 * A [[ ]] group (a SEQUENCE with a version mark, not an alternative
	 * of a CHOICE) is not a type (X.691 19.9 only encodes it as one).
	 */
	if((_asn1f_own_module_flags(arg, expr) & MSF_EXTENSIBILITY_IMPLIED)
	&& ext_count == 0
	&& !(expr->ext_version && !expr->choice_group)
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

		/* The additions of a [[ ]] group are additions of this type:
		 * a written tag of theirs counts (X.680 25.3, 25.9). The
		 * group itself fixes the tags. */
		if(asn1f_is_ext_group(v)) {
			asn1p_expr_t *gv;
			TQ_FOR(gv, &(v->members), next) {
				if(gv->tag.tag_class != TC_NOCLASS
				&& !(gv->_mark & TM_SELECTED))
					ext_tagged = 1;
			}
			continue;
		}

		if(v->tag.tag_class == TC_NOCLASS
		|| (v->_mark & TM_SELECTED)) {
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

	if((_asn1f_own_module_flags(arg, expr) & MSF_AUTOMATIC_TAGS)
	&& !root_tagged) {
		if(ext_tagged) {
			/* X.680 25.9, SET by 27.4, CHOICE 29.4 */
			FATAL("In %s at line %d: "
				"extensions are tagged "
				"but root components are not (X.680 %s)",
				expr->Identifier, expr->_lineno,
				expr->expr_type == ASN_CONSTR_CHOICE ? "29.4"
				: expr->expr_type == ASN_CONSTR_SET ? "27.4, 25.9"
				: "25.9");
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
	int module_impl_tags = (asn1p_expr_module_flags(expr, arg->mod)
				& (MSF_IMPLICIT_TAGS | MSF_AUTOMATIC_TAGS));
	int r_value = 0;
	/* (a tag which has a tag inside is EXPLICIT already) */
	enum asn1p_tag_mode_e *mode = asn1p_tag_type_mode(&expr->tag);

	if((*mode) == TM_DEFAULT) {
		if(must_explicit || module_impl_tags == 0)
			(*mode) = TM_EXPLICIT;
		else
			(*mode) = TM_IMPLICIT;
	}

	/*
	 * Perform a final sanity check.
	 */
	if(must_explicit) {
		if((*mode) == TM_IMPLICIT) {
			FATAL("%s tagged in IMPLICIT mode "
				"but must be EXPLICIT at line %d (X.680 31.2.9)",
				expr->Identifier, expr->_lineno);
			r_value = -1;
		} else {
			(*mode) = TM_EXPLICIT;
		}
	}

	return r_value;
}

/*
 * The tag which the alternative m (number index) of the CHOICE has, set on
 * its copy as the module of the CHOICE means it (X.680 29.2, 29.5, 31.2.7).
 */
static int
_asn1f_alternative_tag(arg_t *arg, const asn1p_expr_t *choice,
		asn1p_expr_t *copy, int index) {
	int r_value = 0;

	if(choice->auto_tags_OK
	|| ((asn1p_expr_module_flags(choice, choice->module)
			& MSF_AUTOMATIC_TAGS)
		&& !_asn1f_has_textual_tag(choice))) {
		int must_explicit;
		copy->tag.tag_class = TC_CONTEXT_SPECIFIC;
		copy->tag.tag_value = index;
		copy->tag.tag_mode = TM_DEFAULT;
		must_explicit = _asn1f_check_if_tag_must_be_explicit(arg, copy);
		copy->tag.tag_mode = must_explicit ? TM_EXPLICIT : TM_IMPLICIT;
		if(must_explicit)
			copy->_mark |= TM_AUTOTAG_EXPLICIT;
	}
	if(_asn1f_fix_tags_at_home(arg, copy))
		r_value = -1;

	return r_value;
}

/*
 * SelectionType "a < Type" (X.680 30): the type of the alternative "a" of the
 * CHOICE which Type denotes takes its place, with the tag it has there (29.5;
 * Annex C tags automatically before it selects). Constraints of the CHOICE
 * are ignored (30.2, 49.3).
 */
static int
_asn1f_select(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *choice, *type, *m, *copy, *v;
	const char *name;
	int index = 0;
	int depth;
	int foreign;
	int r_value = 0;

	/* "a < b < Type" selects "b" first */
	name = strrchr(expr->selection, ' ');
	name = name ? name + 1 : expr->selection;

	/* A type which Type names may be a selection type itself */
	for(type = expr, depth = 0; type->expr_type == A1TC_REFERENCE
			&& depth < 16; depth++) {
		type = asn1f_lookup_symbol(arg, type->rhs_pspecs,
			type->reference);
		if(!type) break;
		if(type->selection && type != expr) {
			arg_t targ = *arg;
			if(_asn1f_fix_tags_at_home(&targ, type))
				r_value = -1;
		}
	}

	choice = asn1f_find_terminal_type(arg, expr);
	m = NULL;
	if(choice && choice->expr_type == ASN_CONSTR_CHOICE) {
		TQ_FOR(v, &(choice->members), next) {
			if(v->expr_type == A1TC_EXTENSIBLE) continue;
			if(v->Identifier && !strcmp(v->Identifier, name)) {
				m = v;
				break;
			}
			index++;
		}
	}
	if(!m) {
		FATAL("Selection type \"%s\" at line %d: the type is not a "
			"CHOICE with that alternative (X.680 30.1)",
			name, expr->_lineno);
		free(expr->selection);
		expr->selection = NULL;
		return -1;
	}

	{	/* selections written in the alternative itself */
		arg_t marg = *arg;
		if(_asn1f_fix_tags_at_home(&marg, m))
			r_value = -1;
		if(!expr->selection)	/* it holds this very type */
			return -1;
	}

	copy = asn1p_expr_clone_with_actuals(m, 0);
	if(!copy) return -1;
	copy->parent_expr = NULL;
	foreign = choice->module != arg->mod;
	{
		arg_t carg = *arg;
		carg.mod = choice->module;
		carg.expr = copy;
		if(_asn1f_alternative_tag(&carg, choice, copy, index))
			r_value = -1;
		if(foreign) {
			if((asn1p_expr_module_flags(choice, choice->module)
					& MSF_AUTOMATIC_TAGS)
			&& _asn1f_autotag_at_home(&carg, copy))
				r_value = -1;
			carg.expr = copy;
			if(asn1f_recurse_expr(&carg, _asn1f_mark_foreign))
				r_value = -1;
		}
	}

	/* The node takes the type; its name and place stay */
	while((v = TQ_REMOVE(&(expr->members), next)))
		asn1p_expr_free(v);
	while((v = TQ_REMOVE(&(copy->members), next))) {
		v->parent_expr = expr;
		TQ_ADD(&(expr->members), v, next);
	}
	expr->expr_type = copy->expr_type;
	if(expr->meta_type != AMT_VALUE && expr->meta_type != AMT_VALUESET)
		expr->meta_type = copy->meta_type;
	asn1p_ref_free(expr->reference);
	expr->reference = copy->reference;
	copy->reference = NULL;
	/*
	 * A constraint written after the selection is one of the CHOICE type,
	 * and is ignored (X.680 30.2, 49.3). The set of "Vs a < CH ::= {...}"
	 * applies on the selected type (16.8).
	 */
	if(expr->meta_type != AMT_VALUESET) {
		asn1p_constraint_free(expr->constraints);
		expr->constraints = NULL;
	}
	if(expr->constraints && copy->constraints) {
		if(copy->constraints->type != ACT_CA_SET) {
			asn1p_constraint_t *set = asn1p_constraint_new(
				expr->_lineno, arg->mod);
			if(set) set->type = ACT_CA_SET;
			if(!set || asn1p_constraint_insert(set,
					copy->constraints)) {
				asn1p_constraint_free(set);
				asn1p_expr_free(copy);
				return -1;
			}
			copy->constraints = set;
		}
		if(asn1p_constraint_insert(copy->constraints,
				expr->constraints) == 0)
			expr->constraints = NULL;
		else
			r_value = -1;
	}
	if(!expr->constraints) {
		expr->constraints = copy->constraints;
		copy->constraints = NULL;
	}
	asn1p_expr_free(expr->rhs_pspecs);
	expr->rhs_pspecs = copy->rhs_pspecs;
	copy->rhs_pspecs = NULL;
	if(strchr(expr->selection, ' ')) {
		/* "a < b < Type": the tag is that of the last one selected */
	} else if(expr->tag.tag_class == TC_NOCLASS) {
		expr->tag = copy->tag;
		expr->_mark |= TM_SELECTED;
	} else if(copy->tag.tag_class != TC_NOCLASS) {
		/*
		 * "[1] a < CH": the tag is put around that of the
		 * alternative (X.680 30, 31.2.1).
		 */
		struct asn1p_type_tag_s around = expr->tag;
		enum asn1p_tag_mode_e *mode = asn1p_tag_type_mode(&around);
		if(*mode == TM_DEFAULT)
			*mode = (asn1p_expr_module_flags(expr, arg->mod)
				& (MSF_IMPLICIT_TAGS | MSF_AUTOMATIC_TAGS))
				? TM_IMPLICIT : TM_EXPLICIT;
		expr->tag = copy->tag;
		if(asn1p_tag_wrap(&expr->tag, &around)) {
			FATAL("Selection type at line %d: too many tags",
				expr->_lineno);
			r_value = -1;
		}
	}
	expr->auto_tags_OK = copy->auto_tags_OK;
	expr->jer_base64 |= copy->jer_base64;
	if(!strchr(expr->selection, ' '))
		expr->_mark |= copy->_mark & TM_AUTOTAG_EXPLICIT;
	if(foreign) {
		expr->_mark |= TM_COPIED_FOREIGN;
		expr->module = choice->module;
	}
	asn1p_expr_free(copy);

	/* "a < b < Type": now select from the type "b < Type" */
	{
		char *space = strrchr(expr->selection, ' ');
		if(space) {
			*space = '\0';
			if(_asn1f_select(arg)) r_value = -1;
		} else {
			free(expr->selection);
			expr->selection = NULL;
		}
	}

	return r_value;
}

/* The types named in constraints: CONTAINING a < CH */
static int
_asn1f_constraint_selections(arg_t *arg, asn1p_constraint_t *ct) {
	asn1p_value_t *v[4];
	unsigned int i;
	int r_value = 0;

	if(!ct) return 0;
	v[0] = ct->value;
	v[1] = ct->containedSubtype;
	v[2] = ct->range_start;
	v[3] = ct->range_stop;
	for(i = 0; i < 4; i++) {
		asn1p_expr_t *t;
		arg_t targ = *arg;
		if(!v[i] || v[i]->type != ATV_TYPE) continue;
		t = v[i]->value.v_type;
		if(!t) continue;
		if(!t->module) t->module = arg->mod;
		if(!t->parent_expr) t->parent_expr = arg->expr;
		targ.expr = t;
		if(asn1f_recurse_expr(&targ, asn1f_fix_selection))
			r_value = -1;
	}
	for(i = 0; i < ct->el_count; i++)
		if(_asn1f_constraint_selections(arg, ct->elements[i]))
			r_value = -1;

	return r_value;
}

/* The type before ":" in a DEFAULT of an open type: x < Ch : 2 */
static int
_asn1f_default_selection(arg_t *arg) {
	const asn1p_value_t *dv = arg->expr->marker.default_value;
	asn1p_expr_t *t;
	arg_t targ = *arg;

	if(!dv || dv->type != ATV_OPEN_TYPE) return 0;
	t = dv->value.open_type.type->value.v_type;
	if(!t->module) t->module = arg->mod;
	if(!t->parent_expr) t->parent_expr = arg->expr;
	targ.expr = t;
	return asn1f_recurse_expr(&targ, asn1f_fix_selection) ? -1 : 0;
}

/* Replacements in progress: a type which contains itself has no end */
int
asn1f_fix_selection(arg_t *arg) {
	static int nesting;
	asn1p_expr_t *expr = arg->expr;
	int ret;

	const asn1p_expr_t *p;
	int inside = 0;

	if(!expr->selection) {
		ret = _asn1f_constraint_selections(arg, expr->constraints);
		if(_asn1f_default_selection(arg)) ret = -1;
		return ret;
	}
	/* inside the types which earlier selections brought */
	for(p = expr->parent_expr; p; p = p->parent_expr)
		if(p->_mark & TM_SELECTED) inside++;
	/* met again while its own type is being read: it contains itself */
	if(nesting >= 32 || inside >= 8 || (expr->_mark & TM_RECURSION)) {
		FATAL("Selection type at line %d: a type which contains "
			"itself through a selection type is not supported",
			expr->_lineno);
		free(expr->selection);
		expr->selection = NULL;
		return -1;
	}
	nesting++;
	expr->_mark |= TM_RECURSION;
	ret = _asn1f_select(arg);
	expr->_mark &= ~TM_RECURSION;
	if(_asn1f_constraint_selections(arg, expr->constraints))
		ret = -1;
	nesting--;
	return ret;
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
	int written_explicit = 0;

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

	/*
	 * The tag replaces "Type" by "[n] IMPLICIT Type", where Type is what
	 * was written (X.680 25.10 e): an EXPLICIT tag which came here with
	 * COMPONENTS OF stays inside, so the new one is encoded as EXPLICIT.
	 * The tags set here are not written ones.
	 */
	if(v->tag.tag_class != TC_NOCLASS
	&& !(v->_mark & TM_AUTOTAG_EXPLICIT)) {
		if(v->tag.tag_mode == TM_DEFAULT)
			written_explicit = !(asn1p_expr_module_flags(v,
					v->module ? v->module : arg->mod)
				& (MSF_IMPLICIT_TAGS | MSF_AUTOMATIC_TAGS));
		else
			written_explicit = v->tag.tag_mode == TM_EXPLICIT;
	}

	must_explicit = _asn1f_check_if_tag_must_be_explicit(arg, v);
	v->tag.tag_class = TC_CONTEXT_SPECIFIC;
	v->tag.tag_mode = (must_explicit || written_explicit)
			? TM_EXPLICIT : TM_IMPLICIT;
	v->tag.tag_value = (*tag_value)++;
	if(must_explicit && !written_explicit)
		v->_mark |= TM_AUTOTAG_EXPLICIT;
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
 * The tags of the components (from..) of a SEQUENCE in the order order[],
 * up to and including the first one which is not OPTIONAL or DEFAULT, shall
 * differ from the tag of comp[i] (X.680 25.6.1, 25.7). A pair of root
 * components is left out if asked: it has been compared already.
 */
static int
_asn1f_check_series(arg_t *arg, asn1p_expr_t **comp, const int *opt,
		const char *root, int i, const int *order, int from, int n,
		int skip_root) {
	int r_value = 0;
	int k;

	for(k = from; k < n; k++) {
		int j = order[k];
		if(!(skip_root && root[j])) {
			/* The conceptually-added element is named first */
			int swap = comp[j]->expr_type == A1TC_EXTENSIBLE;
			DEBUG("S comparing tags %s s. %s",
				comp[i]->Identifier, comp[j]->Identifier);
			if(_asn1f_compare_tags(arg, comp[swap ? j : i],
					comp[swap ? i : j]))
				r_value = -1;
		}
		if(!opt[j]) break;
	}

	return r_value;
}

/*
 * The three series of a SEQUENCE (X.680 25.6.2, 25.6.3, 25.7). comp[] is in
 * the list order: the root, those after the second marker last among them,
 * then the first "..." and the extension additions. The "..." stands for the
 * conceptually-added element (X.680 52.7), whose place is after the additions
 * and before the root components which follow the second marker.
 */
static int
_asn1f_check_sequence_tags(arg_t *arg, asn1p_expr_t **comp, const int *opt,
		const char *tail, int n) {
	int *order;	/* The textual order, then the root components */
	int *textual, *roots;
	char *root;
	int n_roots, lead, ext, i, k, t = 0, r = 0;
	int r_value = 0;

	if(n < 2) return 0;
	order = malloc(2 * (size_t)n * sizeof(*order));
	root = malloc((size_t)n);
	if(!order || !root) {
		free(order);
		free(root);
		return -1;
	}
	textual = order;
	roots = order + n;

	for(ext = 0; ext < n; ext++)
		if(comp[ext]->expr_type == A1TC_EXTENSIBLE) break;
	for(lead = 0; lead < ext && !tail[lead]; lead++)
		;
	for(i = 0; i < n; i++)
		root[i] = i < ext;

	for(i = 0; i < lead; i++) textual[t++] = i;
	for(i = ext + 1; i < n; i++) textual[t++] = i;
	if(ext < n) textual[t++] = ext;
	for(i = lead; i < ext; i++) textual[t++] = i;
	for(i = 0; i < ext; i++) roots[r++] = i;
	n_roots = r;

	for(k = 0; k < n_roots; k++) {
		if(opt[roots[k]]
		&& _asn1f_check_series(arg, comp, opt, root, roots[k],
				roots, k + 1, n_roots, 0))
			r_value = -1;
	}
	for(k = 0; k < n; k++) {
		i = textual[k];
		if(opt[i]
		&& _asn1f_check_series(arg, comp, opt, root, i,
				textual, k + 1, n, root[i]))
			r_value = -1;
	}
	for(i = ext; i < n; i++) {
		if(_asn1f_check_series(arg, comp, opt, root, i,
				roots, lead, n_roots, 0))
			r_value = -1;
	}

	free(order);
	free(root);
	return r_value;
}

/*
 * Check that tags are distinct.
 */
/* Canonical order of tags: by class, then by number (X.680 8.6). */
static int
_asn1f_tag_order(const struct asn1p_type_tag_s *a,
		const struct asn1p_type_tag_s *b) {
	if(a->tag_class != b->tag_class)
		return a->tag_class < b->tag_class ? -1 : 1;
	if(a->tag_value != b->tag_value)
		return a->tag_value < b->tag_value ? -1 : 1;
	return 0;
}

/*
 * Widen lo..hi (unset while lo->tag_class is TC_NOCLASS) by the outermost
 * tags v can have, those of all alternatives for an untagged CHOICE.
 * -1 if v or an alternative has no tag of its own (an open type).
 */
static int
_asn1f_tag_range(arg_t *arg, asn1p_expr_t *v, struct asn1p_type_tag_s *lo,
		struct asn1p_type_tag_s *hi) {
	struct asn1p_type_tag_s t;
	asn1p_expr_t *m;
	int ret = 0;

	if(asn1f_fetch_outmost_tag(arg->asn, arg->ns, arg->mod, v, &t,
			AFT_IMAGINARY_ANY) == 0) {
		if(t.tag_value == -1) return -1;
		if(lo->tag_class == TC_NOCLASS || _asn1f_tag_order(&t, lo) < 0)
			*lo = t;
		if(hi->tag_class == TC_NOCLASS || _asn1f_tag_order(&t, hi) > 0)
			*hi = t;
		return 0;
	}
	if(v->tag.tag_class != TC_NOCLASS) return -1;
	if(v->meta_type == AMT_TYPEREF) {
		m = asn1f_lookup_symbol(arg, v->rhs_pspecs, v->reference);
		if(!m || (v->_mark & TM_RECURSION)) return -1;
		v->_mark |= TM_RECURSION;
		ret = WITH_MODULE(m->module, _asn1f_tag_range(arg, m, lo, hi));
		v->_mark &= ~TM_RECURSION;
		return ret;
	}
	if(v->expr_type != ASN_CONSTR_CHOICE || (v->_mark & TM_RECURSION))
		return -1;
	v->_mark |= TM_RECURSION;
	TQ_FOR(m, &(v->members), next) {
		if(m->expr_type == A1TC_EXTENSIBLE) continue;
		if(_asn1f_tag_range(arg, m, lo, hi)) {
			ret = -1;
			break;
		}
	}
	v->_mark &= ~TM_RECURSION;
	return ret;
}

/*
 * The tag of each extension addition of a SET or CHOICE is canonically
 * greater than those of the additions before it (X.680 27.3, 29.7), those
 * of [[ ]] groups among them. Where an untagged CHOICE has several tags,
 * only one whose tags are all smaller is refused. Components which
 * COMPONENTS OF has copied are not compared with each other.
 */
static int
_asn1f_check_additions_order(arg_t *arg, asn1p_expr_t **comp, int first,
		int n) {
	struct asn1p_type_tag_s greatest;	/* The smallest of it */
	const asn1p_expr_t *before = NULL;
	int i;

	memset(&greatest, 0, sizeof(greatest));
	for(i = first; i < n; i++) {
		struct asn1p_type_tag_s lo, hi;
		memset(&lo, 0, sizeof(lo));
		memset(&hi, 0, sizeof(hi));
		if(_asn1f_tag_range(arg, comp[i], &lo, &hi)
		   || lo.tag_class == TC_NOCLASS)
			continue;
		if(before && _asn1f_tag_order(&hi, &greatest) < 0
		   && !(comp[i]->_mark & before->_mark & TM_FROM_COMPONENTS_OF)) {
			char t1[TAG2STRING_BUFFER_SIZE];
			char t2[TAG2STRING_BUFFER_SIZE];
			FATAL("In %s at line %d: the tag %s of extension "
				"addition \"%s\" at line %d is not greater than "
				"the tag %s of the addition \"%s\" before it "
				"(X.680 %s, 8.6)",
				arg->expr->Identifier, arg->expr->_lineno,
				asn1p_tag2string(&hi, t1),
				comp[i]->Identifier, comp[i]->_lineno,
				asn1p_tag2string(&greatest, t2),
				before->Identifier,
				arg->expr->expr_type == ASN_CONSTR_SET
					? "27.3" : "29.7");
			return -1;
		}
		if(!before || _asn1f_tag_order(&lo, &greatest) > 0) {
			greatest = lo;
			before = comp[i];
		}
	}
	return 0;
}

int
asn1f_check_constr_tags_distinct(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *v;
	asn1p_expr_t **comp = NULL;    /* The components, groups opened */
	int *opt = NULL;        /* Whether each is non-mandatory */
	char *tail = NULL;      /* Root component after the second marker */
	int n = 0, cap = 0, i, j;
	int first_addition = -1;	/* Index in comp */
	int r_value = 0;

	switch(expr->expr_type) {
	case ASN_CONSTR_SEQUENCE:
	case ASN_CONSTR_SET:
		break;
	case ASN_CONSTR_CHOICE:
		/* a CHOICE with no other CHOICE to compare it with too */
		if(!expr->auto_tags_OK
		   && _asn1f_choice_includes_itself(arg, expr))
			return -1;
		break;
	default:
		return 0;
	}

	/*
	 * The components of a [[ ]] group count as components of this type
	 * (X.680 25.3), optional only if marked so: the brackets do not count
	 * (25.6.3); the group itself has no tag.
	 */
	TQ_FOR(v, &(expr->members), next) {
		asn1p_expr_t *gv;
		int group = asn1f_is_ext_group(v);
		/* The additions follow the last "..." of a fixed list */
		if(v->expr_type == A1TC_EXTENSIBLE)
			first_addition = n + 1;
		for(gv = group ? TQ_FIRST(&(v->members)) : v; gv;
			gv = group ? TQ_NEXT(gv, next) : NULL) {
			if(n == cap) {
				int nc = cap ? 2 * cap : 16;
				void *p1 = realloc(comp, nc * sizeof(*comp));
				void *p2, *p3;
				if(!p1) goto nomem;
				comp = p1;
				p2 = realloc(opt, nc * sizeof(*opt));
				if(!p2) goto nomem;
				opt = p2;
				p3 = realloc(tail, nc * sizeof(*tail));
				if(!p3) goto nomem;
				tail = p3;
				cap = nc;
			}
			comp[n] = gv;
			opt[n] = gv->marker.flags;
			tail[n] = !group && (gv->_mark & TM_TAILROOT);
			n++;
		}
	}

	if(expr->expr_type != ASN_CONSTR_SEQUENCE && first_addition >= 0
	   && _asn1f_check_additions_order(arg, comp, first_addition, n))
		r_value = -1;

	/* Direct tags in increasing order prove global distinctness. The
	 * conceptually-added element of an extension marker differs from all
	 * of them (X.680 52.7). */
	if(!arg->debug) {
		int last = -1;
		for(i = 0; i < n; i++) {
			if(comp[i]->expr_type == A1TC_EXTENSIBLE)
				continue;
			if(comp[i]->tag.tag_class == TC_NOCLASS
			   || comp[i]->tag.tag_value <= last)
				break;
			last = comp[i]->tag.tag_value;
		}
		if(i == n) {
			free(comp);
			free(opt);
			free(tail);
			return r_value;
		}
	}

	if(expr->expr_type == ASN_CONSTR_SEQUENCE) {
		if(_asn1f_check_sequence_tags(arg, comp, opt, tail, n))
			r_value = -1;
	} else {
		/* SET and CHOICE: all against all (X.680 27.3, 29.3) */
		for(i = 0; i < n; i++) {
			for(j = i + 1; j < n; j++) {
				DEBUG("S/C comparing tags %s s. %s",
					comp[i]->Identifier, comp[j]->Identifier);
				if(_asn1f_compare_tags(arg, comp[i], comp[j]))
					r_value = -1;
			}
		}
	}

	free(comp);
	free(opt);
	free(tail);
	return r_value;

nomem:
	free(comp);
	free(opt);
	free(tail);
	return -1;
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
 * The CHOICE which is the type of an alternative without a tag, whose tags
 * are then those of its alternatives (X.680 29.3), else NULL. A CHOICE under
 * automatic tagging tags every alternative (29.5), so it is none.
 */
static asn1p_expr_t *
_asn1f_untagged_choice(arg_t *arg, asn1p_expr_t *v) {
	int depth;

	for(depth = 0; v && depth < 1000; depth++) {
		if(v->tag.tag_class != TC_NOCLASS) return NULL;
		if(v->meta_type != AMT_TYPEREF) {
			return v->expr_type == ASN_CONSTR_CHOICE && !v->auto_tags_OK
				? v : NULL;
		}
		v = WITH_MODULE(v->module ? v->module : arg->mod,
			asn1f_lookup_symbol(arg, v->rhs_pspecs, v->reference));
	}
	return NULL;
}

struct choice_walk {
	struct {
		const asn1p_expr_t *expr;
		int open;	/* One of those which are being walked */
	} *seen;
	size_t n, size;
};

static asn1p_expr_t *_asn1f_walk_choice(arg_t *, asn1p_expr_t *,
		struct choice_walk *);

static asn1p_expr_t *
_asn1f_walk_alternatives(arg_t *arg, asn1p_expr_t *choice,
		struct choice_walk *w) {
	asn1p_expr_t *v, *t, *found;

	TQ_FOR(v, &(choice->members), next) {
		if(v->expr_type == A1TC_EXTENSIBLE) continue;
		if(asn1f_is_ext_group(v)) {
			found = _asn1f_walk_alternatives(arg, v, w);
		} else {
			t = _asn1f_untagged_choice(arg, v);
			found = t ? _asn1f_walk_choice(arg, t, w) : NULL;
		}
		if(found) return found;
	}
	return NULL;
}

static asn1p_expr_t *
_asn1f_walk_choice(arg_t *arg, asn1p_expr_t *choice, struct choice_walk *w) {
	asn1p_expr_t *found;
	size_t i;

	for(i = 0; i < w->n; i++)
		if(w->seen[i].expr == choice)
			return w->seen[i].open ? choice : NULL;
	if(w->n == w->size) {
		size_t size = w->size * 2 + 16;
		void *p;
		/* endless new specializations are for other checks */
		if(size > 4096) return NULL;
		p = realloc(w->seen, size * sizeof(w->seen[0]));
		if(!p) return NULL;
		w->seen = p;
		w->size = size;
	}
	i = w->n++;
	w->seen[i].expr = choice;
	w->seen[i].open = 1;
	found = _asn1f_walk_alternatives(arg, choice, w);
	w->seen[i].open = 0;
	return found;
}

/*
 * A CHOICE which is an alternative of itself, directly or through other
 * CHOICE types, without a tag on the way: its tags are not distinct (X.680
 * 29.3), or it has no value at all (3.8.61). The walks over the tags of the
 * alternatives would not end.
 */
static int
_asn1f_choice_includes_itself(arg_t *arg, asn1p_expr_t *choice) {
	struct choice_walk w = { 0, 0, 0 };
	asn1p_expr_t *found = _asn1f_walk_choice(arg, choice, &w);

	free(w.seen);
	if(!found) return 0;
	if(!(found->_mark & TM_BROKEN)) {
		found->_mark |= TM_BROKEN;
		FATAL("CHOICE \"%s\" at line %d is an alternative of itself and no "
		      "tag is on the way, so the tags of its alternatives are not "
		      "distinct (X.680 29.3): tag that alternative",
		      found->Identifier, found->_lineno);
	}
	return 1;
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

		if(_asn1f_choice_includes_itself(arg, a)) return -1;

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

