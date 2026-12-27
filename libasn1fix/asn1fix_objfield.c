/*
 * TypeFromObject (X.680 17.3, X.681 15.1): "obj.&Type", "obj.&o.&Type".
 * Before anything looks at it, such a type becomes what the object was
 * given for the field: a reference to the type the setting names, or a copy
 * of the type which the setting writes out.
 */
#include "asn1fix_internal.h"
#include "asn1fix_objfield.h"
#include "asn1fix_cws.h"

/* Recursive settings, "obj {TYPE T}" with "T ::= obj.&Type", end here. */
#define	OBJFIELD_DEPTH	32

/*
 * The position of the object's name in the reference "obj.&f..." or
 * "M.obj.&f...", or -1 for any other reference.
 */
static int
object_part(const asn1p_ref_t *ref) {
	if(!ref || ref->comp_count < 2) return -1;
	if(ref->components[1].name[0] == '&')
		return islower((unsigned char)ref->components[0].name[0])
			? 0 : -1;
	if(ref->comp_count > 2 && ref->components[2].name[0] == '&'
	   && islower((unsigned char)ref->components[1].name[0]))
		return 1;
	return -1;
}

static int
is_object_field_type(const asn1p_expr_t *expr) {
	return expr->meta_type == AMT_TYPEREF
		&& expr->expr_type == A1TC_REFERENCE
		&& object_part(expr->reference) >= 0
		&& !asn1f_is_object_field_value(expr->reference);
}

/* The one row of the table of an object, or NULL after a message. */
static asn1p_ioc_row_t *
object_row(arg_t *arg, asn1p_expr_t *obj, const asn1p_expr_t *user) {
	arg_t objarg = *arg;
	asn1p_ioc_table_t *used, *fresh;
	int ret;

	objarg.mod = obj->module;
	objarg.expr = obj;
	objarg.ns = asn1_namespace_new_from_module(obj->module, 0);
	/*
	 * Read the object anew, its types as written: the table which the
	 * object and its sets use has had the fixing steps (numbered
	 * enumerators, automatic tags, DEFAULT values replaced), which the
	 * copy put in place of "obj.&Type" goes through by itself.
	 * (The fresh table is not freed: the copy's source is in it.)
	 */
	used = obj->ioc_table;
	obj->ioc_table = NULL;
	asn1f_cells_as_written++;
	ret = asn1f_parse_class_object(&objarg);
	asn1f_cells_as_written--;
	asn1_namespace_free(objarg.ns);
	fresh = obj->ioc_table;
	obj->ioc_table = used;
	if(ret || !fresh || fresh->rows != 1) {
		FATAL("%s at line %d in %s: \"%s\" is not an information "
			"object (X.681 15.1)",
			asn1f_printable_reference(user->reference),
			user->_lineno, arg->mod->source_file_name,
			obj->Identifier);
		return NULL;
	}
	return fresh->row[0];
}

/*
 * "o.&Type" where o is a dummy object of the parameterized type which
 * arg->expr is an instance of (X.683 8.4): the name which the actual
 * parameter gives, and the module it is written in. Dummies are not
 * replaced inside a reference of several names.
 */
static int
dummy_object(const arg_t *arg, const asn1p_expr_t *user,
		const asn1p_ref_t **name, asn1p_module_t **mod) {
	const asn1p_expr_t *top = user;
	const asn1p_expr_t *tmpl, *actual;
	const asn1p_paramlist_t *params;
	int i;

	while(top->parent_expr) top = top->parent_expr;
	if(!top->lhs_params || top->spec_index < 0 || !(*name)->comp_count)
		return 0;
	params = top->lhs_params;
	for(i = 0; i < params->params_count; i++)
		if(!strcmp(params->params[i].argument,
				(*name)->components[0].name))
			break;
	if(i == params->params_count) return 0;

	TQ_FOR(tmpl, &(top->module->members), next) {
		if(tmpl->lhs_params && tmpl->spec_index == -1
		   && top->spec_index < tmpl->specializations.pspecs_count
		   && tmpl->specializations.pspec[top->spec_index].my_clone
			== top)
			break;
	}
	if(!tmpl) return 0;
	actual = TQ_FIRST(&(tmpl->specializations.pspec[top->spec_index]
			.rhs_pspecs->members));
	while(i-- && actual) actual = TQ_NEXT(actual, next);
	if(!actual || actual->meta_type != AMT_VALUE || !actual->value
	   || actual->value->type != ATV_REFERENCED || actual->value->pspecs)
		return 0;
	*name = actual->value->value.reference;
	*mod = (*name)->module ? (*name)->module : arg->mod;
	return 1;
}

/*
 * The object which "name" of the module in arg stands for, following
 * "o2 CL ::= o1". *mod is where the name is looked up.
 */
static asn1p_expr_t *
find_object(arg_t *arg, asn1p_module_t *mod, const asn1p_ref_t *name,
		const asn1p_expr_t *user) {
	const asn1p_ref_t *ref = name;
	asn1p_expr_t *obj = NULL;
	asn1p_expr_t *actuals = NULL;	/* of "po{5}" */
	int depth;

	for(depth = 0; depth < OBJFIELD_DEPTH; depth++) {
		arg_t look = *arg;
		const asn1p_value_t *v;

		look.mod = mod;
		look.ns = asn1_namespace_new_from_module(mod, 0);
		/* a dummy object of the specialization being fixed */
		obj = asn1f_lookup_symbol(
			(!obj && mod == arg->mod) ? arg : &look, actuals, ref);
		asn1_namespace_free(look.ns);
		if(!obj) break;
		v = obj->value;
		if((obj->lhs_params && obj->spec_index < 0) || !v
		   || v->type != ATV_REFERENCED)
			break;
		actuals = v->pspecs;
		ref = v->value.reference;
		mod = obj->module;
	}
	if(!obj || obj->meta_type != AMT_VALUE || depth == OBJFIELD_DEPTH
	   || (obj->lhs_params && obj->spec_index < 0) || !obj->value
	   || obj->value->type != ATV_UNPARSED) {
		/* asn1f_printable_reference() has one buffer */
		char *given = strdup(asn1f_printable_reference(name));
		if(!obj)
			FATAL("%s at line %d in %s: the object \"%s\" is not "
				"found", asn1f_printable_reference(user->reference),
				user->_lineno, arg->mod->source_file_name,
				given ? given : "?");
		else
		FATAL("%s at line %d in %s: \"%s\" is not an information "
			"object written out in braces or a name of one (X.681 "
			"15.1); other forms of an object are not supported here",
			asn1f_printable_reference(user->reference),
			user->_lineno, arg->mod->source_file_name,
			given ? given : "?");
		free(given);
		return NULL;
	}
	return obj;
}

/* The object given for the object field components[i] of user's reference. */
static asn1p_expr_t *
object_of_field(arg_t *arg, asn1p_expr_t *obj,
		const struct asn1p_ioc_cell_s *cell, size_t i,
		const asn1p_expr_t *user) {
	const char *text = cell->setting;
	const char *end;
	asn1p_expr_t *inner;

	/* the object's own row: never the joined texts of merged rows */
	if(strchr(text, '\1')) goto unsupported;
	while(isspace((unsigned char)*text)) text++;
	end = text + strlen(text);
	while(end > text && isspace((unsigned char)end[-1])) end--;

	if(*text == '{') {
		/* "{ ID 2 ... }": an object of the field's class */
		inner = asn1p_expr_new(obj->_lineno, obj->module);
		if(!inner) return NULL;
		inner->Identifier = strdup(obj->Identifier);
		inner->meta_type = AMT_VALUE;
		inner->expr_type = A1TC_REFERENCE;
		if(!cell->field->reference) return NULL;
		inner->reference = asn1p_ref_clone(cell->field->reference);
		if(!inner->reference) return NULL;
		inner->value = asn1p_value_frombuf(
			(char *)(uintptr_t)text, end - text, 1);
		if(!inner->value) return NULL;
		inner->value->type = ATV_UNPARSED;
		return inner;	/* lives as long as the process */
	}

	if(islower((unsigned char)*text)) {
		asn1p_ref_t *ref = asn1p_ref_new(obj->_lineno, obj->module);
		char *name = strndup(text, end - text);
		if(!ref || !name
		   || asn1p_ref_add_component(ref, name, RLT_lowercase))
			return NULL;
		free(name);
		inner = find_object(arg, obj->module, ref, user);
		asn1p_ref_free(ref);
		return inner;
	}

unsupported:
	FATAL("%s at line %d in %s: this form of the object in %s is not "
		"supported",
		asn1f_printable_reference(user->reference), user->_lineno,
		arg->mod->source_file_name, user->reference->components[i].name);
	return NULL;
}

/*
 * The setting of the type field which user->reference names, and the module
 * in which it is written. *named is set when the setting is a type of a
 * module (not a copy of the row's own).
 */
static asn1p_expr_t *
type_setting(arg_t *arg, const asn1p_expr_t *user, asn1p_module_t **smod,
		int *named) {
	const int want = isupper((unsigned char)user->reference
		->components[user->reference->comp_count - 1].name[1])
		? A1TC_CLASSFIELD_TFS : A1TC_CLASSFIELD_FTVFS;
	const asn1p_ref_t *ref = user->reference;
	int at = object_part(ref);
	asn1p_ref_t name = *ref;
	asn1p_expr_t *obj;
	asn1p_module_t *mod = ref->module ? ref->module : arg->mod;
	size_t i;

	name.comp_count = at + 1;
	name.module = mod;
	{
		const asn1p_ref_t *given = &name;
		(void)dummy_object(arg, user, &given, &mod);
		obj = find_object(arg, mod, given, user);
	}
	for(i = at + 1; obj && i < ref->comp_count; i++) {
		asn1p_ioc_row_t *row = object_row(arg, obj, user);
		struct asn1p_ioc_cell_s *cell;
		int last = (i + 1 == ref->comp_count);
		int kind;

		if(!row) return NULL;
		cell = asn1p_ioc_row_cell_fetch(row, ref->components[i].name);
		if(!cell) {
			FATAL("%s at line %d in %s: the class of \"%s\" has no "
				"field %s (X.681 15.1)",
				asn1f_printable_reference(ref), user->_lineno,
				arg->mod->source_file_name, obj->Identifier,
				ref->components[i].name);
			return NULL;
		}
		kind = cell->field->expr_type;
		if(last ? kind != want : kind != A1TC_CLASSFIELD_OFS) {
			FATAL("%s at line %d in %s: %s is not %s field; %s",
				asn1f_printable_reference(ref), user->_lineno,
				arg->mod->source_file_name,
				ref->components[i].name,
				!last ? "an object"
				: want == A1TC_CLASSFIELD_TFS ? "a type"
				: "a fixed type value",
				!last ? "only an object field leads on "
				"(X.681 15.4)"
				: "this use of the field (X.681 15.3) is not "
				"supported");
			return NULL;
		}
		if(last ? !cell->value : !cell->setting) {
			FATAL("%s at line %d in %s: the object \"%s\" has no "
				"setting for %s (X.681 15.13)",
				asn1f_printable_reference(ref), user->_lineno,
				arg->mod->source_file_name, obj->Identifier,
				ref->components[i].name);
			return NULL;
		}
		if(last) {
			*named = !cell->new_ref;
			*smod = *named && cell->value->module
				? cell->value->module : obj->module;
			return cell->value;
		}
		/* the object in the object field: a name, or braces */
		obj = object_of_field(arg, obj, cell, i, user);
	}
	return NULL;
}

/*
 * ValueFromObject, "obj.&value": the value expression which the object was
 * given, as a lookup of a value name would find it.
 */
asn1p_expr_t *
asn1f_object_field_value(arg_t *arg, const asn1p_ref_t *ref) {
	asn1p_expr_t user;
	asn1p_expr_t *setting;
	asn1p_module_t *smod = NULL;
	int named = 0;

	memset(&user, 0, sizeof(user));
	user.reference = (asn1p_ref_t *)(uintptr_t)ref;
	user._lineno = ref->_lineno;
	user.parent_expr = arg->expr;	/* for a dummy object, "o.&v" */
	setting = type_setting(arg, &user, &smod, &named);
	if(!setting) return NULL;
	if(setting->meta_type != AMT_VALUE || !setting->value) {
		FATAL("%s at line %d in %s: this setting is not supported as "
			"a value", asn1f_printable_reference(ref),
			ref->_lineno, arg->mod->source_file_name);
		return NULL;
	}
	if(!setting->module) asn1p_expr_set_source(setting, smod,
		setting->_lineno);
	return setting;
}

int
asn1f_is_object_field_value(const asn1p_ref_t *ref) {
	return object_part(ref) >= 0
		&& islower((unsigned char)ref->components[ref->comp_count - 1]
			.name[1]);
}

/*
 * Does the type written out in module "from" mean something else when its
 * copy is read in module "to"? A tag without IMPLICIT or EXPLICIT takes the
 * tagging default (X.680 31.2.7), SEQUENCE, SET and CHOICE types also
 * automatic tagging and implied extensibility, ENUMERATED the latter.
 * SEQUENCE OF and SET OF depend on it through their element only.
 */
static int
needs_environment(const asn1p_expr_t *expr, const asn1p_module_t *from,
		const asn1p_module_t *to) {
	const int differ = from->module_flags ^ to->module_flags;
	const asn1p_expr_t *m;

	if(expr->tag.tag_class != TC_NOCLASS
	   && expr->tag.tag_mode == TM_DEFAULT && (differ & MSF_MASK_TAGS))
		return 1;
	/* (SEQUENCE OF and SET OF only through their member) */
	if((expr->expr_type == ASN_CONSTR_SEQUENCE
	    || expr->expr_type == ASN_CONSTR_SET
	    || expr->expr_type == ASN_CONSTR_CHOICE)
	   && (differ & (MSF_MASK_TAGS | MSF_EXTENSIBILITY_IMPLIED)))
		return 1;
	if(expr->expr_type == ASN_BASIC_ENUMERATED
	   && (differ & MSF_EXTENSIBILITY_IMPLIED))
		return 1;
	TQ_FOR(m, &(expr->members), next)
		if(needs_environment(m, from, to)) return 1;
	return 0;
}

/*
 * "S.&Type" of an object set S: a type field is taken from one object only
 * (X.681 15.5, Table 1). The types of a set whose name is all capitals read
 * as a field of a class and were compiled, so this is only said.
 */
int
asn1f_warn_object_set_type(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	const asn1p_ref_t *ref = expr->reference;
	asn1p_expr_t *set, *cls, *field;
	asn1p_ref_t name;
	const char *p;

	if(expr->meta_type != AMT_TYPEREF || expr->expr_type != A1TC_REFERENCE
	   || !ref || ref->comp_count != 2 || ref->components[1].name[0] != '&'
	   || !isupper((unsigned char)ref->components[1].name[1]))
		return 0;
	for(p = ref->components[0].name; *p; p++)
		if(islower((unsigned char)*p)) return 0;
	name = *ref;
	name.comp_count = 1;
	set = asn1f_lookup_symbol(arg, NULL, &name);
	if(!set || set->meta_type != AMT_VALUESET) return 0;
	cls = asn1f_find_terminal_type(arg, set);
	if(!cls || cls->expr_type != A1TC_CLASSDEF) return 0;
	TQ_FOR(field, &(cls->members), next) {
		if(field->expr_type != A1TC_CLASSFIELD_TFS
		   || strcmp(field->Identifier, ref->components[1].name))
			continue;
		WARNING("%s at line %d in %s: %s is an object set, and the "
			"types of its objects are not a type (X.681 15.5, "
			"Table 1); compiled as an open type",
			asn1f_printable_reference(ref), expr->_lineno,
			arg->mod->source_file_name, set->Identifier);
	}
	return 0;
}

static int
resolve_constraints(arg_t *arg) {
	asn1p_expr_t *top;

	if(!arg->expr->constraints) return 0;
	top = asn1f_find_terminal_type(arg, arg->expr);
	return asn1constraint_resolve(arg, arg->expr->constraints,
		top ? top->expr_type : A1TC_INVALID, 0);
}

/*
 * The value names in the constraints of a copy of a type written in module
 * "mod" are those of that module: put their values there before the copy
 * is read in another module, whose own names would be found.
 */
static int
resolve_in_module(const arg_t *arg, asn1p_module_t *mod, asn1p_expr_t *copy) {
	arg_t other = *arg;
	int ret;

	if(mod == arg->mod) return 0;
	other.mod = mod;
	other.ns = asn1_namespace_new_from_module(mod, 1);
	other.expr = copy;
	ret = asn1f_recurse_expr(&other, resolve_constraints);
	asn1_namespace_free(other.ns);
	return ret;
}

/* "expr" takes the place of "obj.&Type" in user. */
static int
put_type(arg_t *arg, asn1p_expr_t *user, const asn1p_expr_t *setting,
		asn1p_module_t *smod, int named) {
	asn1p_expr_t *copy;
	asn1p_expr_t *m;
	asn1p_ref_t *ref;

	if(named) {
		/* "TYPE Foo": a reference to Foo of the module which has it;
		 * "TYPE Pair{INTEGER}" is an instance of Pair, so is this */
		asn1p_expr_t *actuals = NULL;
		if(setting->spec_index >= 0) {
			const asn1p_expr_t *tmpl;
			TQ_FOR(tmpl, &(smod->members), next) {
				if(tmpl->lhs_params && tmpl->spec_index == -1
				   && setting->spec_index
					< tmpl->specializations.pspecs_count
				   && tmpl->specializations
					.pspec[setting->spec_index].my_clone
					== setting)
					break;
			}
			if(!tmpl) return -1;
			actuals = asn1p_expr_clone(tmpl->specializations
				.pspec[setting->spec_index].rhs_pspecs, 0);
			if(!actuals) return -1;
		}
		ref = asn1p_ref_new(user->_lineno, smod);
		if(!ref || asn1p_ref_add_component(ref, setting->Identifier,
				RLT_UNKNOWN))
			return -1;
		asn1p_ref_free(user->reference);
		user->reference = ref;
		if(actuals) user->rhs_pspecs = actuals;
		return 0;
	}

	if(smod != arg->mod && needs_environment(setting, smod, arg->mod)) {
		FATAL("%s at line %d in %s: the object's type is written out "
			"in module %s, whose tagging or extensibility "
			"defaults differ from those here: not supported; "
			"give the type a name in that module",
			asn1f_printable_reference(user->reference),
			user->_lineno, arg->mod->source_file_name,
			smod->ModuleName);
		return -1;
	}
	if(user->tag.tag_class != TC_NOCLASS
	   && setting->tag.tag_class != TC_NOCLASS) {
		FATAL("%s at line %d in %s: a tag on a type which the object "
			"gives a tag (two tags, X.680 31.2.1) is not supported",
			asn1f_printable_reference(user->reference),
			user->_lineno, arg->mod->source_file_name);
		return -1;
	}

	copy = asn1p_expr_clone_with_actuals(
		(asn1p_expr_t *)(uintptr_t)setting, 0);
	if(!copy) return -1;
	if(copy->reference && !copy->reference->module)
		copy->reference->module = smod;
	if(resolve_in_module(arg, smod, copy)) return -1;
	asn1p_ref_free(user->reference);
	user->reference = copy->reference;
	copy->reference = NULL;
	user->meta_type = copy->meta_type;
	user->expr_type = copy->expr_type;
	if(copy->rhs_pspecs) {
		user->rhs_pspecs = copy->rhs_pspecs;
		copy->rhs_pspecs = NULL;
	}
	if(user->tag.tag_class == TC_NOCLASS)
		user->tag = copy->tag;
	while((m = TQ_REMOVE(&(copy->members), next)))
		asn1p_expr_add(user, m);
	if(copy->constraints) {
		if(user->constraints) {
			/* (the setting's) then (those written here) */
			asn1p_constraint_t *set = asn1p_constraint_new(
				user->_lineno, arg->mod);
			if(!set) return -1;
			set->type = ACT_CA_SET;
			if(asn1p_constraint_insert(set, copy->constraints)
			   || asn1p_constraint_insert(set, user->constraints))
				return -1;
			user->constraints = set;
		} else {
			user->constraints = copy->constraints;
		}
		copy->constraints = NULL;
	}
	asn1p_expr_free(copy);
	return 0;
}

static int resolve_one(arg_t *arg, asn1p_expr_t *user);

int
asn1f_resolve_object_field_of(const arg_t *arg, asn1p_module_t *mod,
		asn1p_expr_t *type) {
	arg_t other = *arg;
	int ret;

	if(!is_object_field_type(type)) return 0;
	if(type->_mark & TM_RECURSION) {
		FATAL("%s at line %d in %s: the type of the object's field is "
			"given by itself",
			asn1f_printable_reference(type->reference),
			type->_lineno, mod->source_file_name);
		return -1;
	}
	type->_mark |= TM_RECURSION;
	other.mod = mod;
	other.expr = type;
	other.ns = asn1_namespace_new_from_module(mod, 0);
	ret = resolve_one(&other, type);
	asn1_namespace_free(other.ns);
	type->_mark &= ~TM_RECURSION;
	return ret;
}

static int
resolve_one(arg_t *arg, asn1p_expr_t *user) {
	int depth;

	for(depth = 0; is_object_field_type(user); depth++) {
		asn1p_module_t *smod = NULL;
		asn1p_expr_t *setting;
		int named = 0;

		if(depth == OBJFIELD_DEPTH)
			break;
		setting = type_setting(arg, user, &smod, &named);
		if(!setting) return -1;
		if(setting == user) {
			depth = OBJFIELD_DEPTH;
			break;
		}
		if(named && asn1f_resolve_object_field_of(arg, smod, setting))
			return -1;
		if(put_type(arg, user, setting, smod, named)) return -1;
	}
	if(depth == OBJFIELD_DEPTH) {
		FATAL("%s at line %d in %s: the type of the object's field is "
			"given by itself",
			asn1f_printable_reference(user->reference),
			user->_lineno, arg->mod->source_file_name);
		return -1;
	}
	return 0;
}

int
asn1f_fix_object_field_type(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	int ret = 0;

	if(is_object_field_type(expr)) {
		ret = asn1f_resolve_object_field_of(arg, arg->mod, expr);
		/* a copy brought members of its own along */
		arg->expr = expr;
	}
	/* "P{obj.&Type}": the actual parameters are not members */
	if(expr->rhs_pspecs) {
		asn1p_expr_t *actual;
		TQ_FOR(actual, &(expr->rhs_pspecs->members), next) {
			arg->expr = actual;
			if(asn1f_recurse_expr(arg, asn1f_fix_object_field_type))
				ret = -1;
		}
		arg->expr = expr;
	}
	return ret;
}
