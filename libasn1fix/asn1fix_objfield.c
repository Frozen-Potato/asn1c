/*
 * TypeFromObject (X.680 17.3, X.681 15.1): "obj.&Type", "obj.&o.&Type".
 * Before anything looks at it, such a type becomes what the object was
 * given for the field: a reference to the type the setting names, or a copy
 * of the type which the setting writes out.
 */
#include "asn1fix_internal.h"
#include "asn1fix_objfield.h"
#include "asn1fix_export.h"
#include "asn1fix_cws.h"
#include "asn1fix_constraint.h"
#include "asn1fix_tags.h"
#include "asn1fix_crange.h"
#include "asn1fix_param.h"
#include <asn1parser.h>
#include <asn1p_expr_str.h>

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

int
asn1f_is_object_field_type(const asn1p_expr_t *expr) {
	return expr->meta_type == AMT_TYPEREF
		&& expr->expr_type == A1TC_REFERENCE
		&& object_part(expr->reference) >= 0
		&& !asn1f_is_object_field_value(expr->reference);
}

static int first_field(const asn1p_ref_t *ref);

/* The expressions seen while answering one question */
struct visited {
	const asn1p_expr_t **list;
	size_t count;
	size_t size;
};

/* Records expr. Returns 1 if it was recorded before, or cannot be. */
static int
visit(struct visited *seen, const asn1p_expr_t *expr) {
	size_t i;
	for(i = 0; i < seen->count; i++)
		if(seen->list[i] == expr) return 1;
	if(seen->count == seen->size) {
		size_t size = seen->size ? 2 * seen->size : 16;
		const asn1p_expr_t **list = realloc(seen->list,
			size * sizeof(list[0]));
		if(!list) return 1;
		seen->list = list;
		seen->size = size;
	}
	seen->list[seen->count++] = expr;
	return 0;
}

/*
 * The instances of parameterized values and objects, "po{9}" (X.683 9), in
 * the text of an object or an object set which is read here, which may be
 * before the fixer comes to it: they are made as it would make them, in its
 * own module, together with those of the objects and sets it names.
 */
static int
make_instances_in(arg_t *arg, asn1p_expr_t *expr, struct visited *seen);

static int
make_named_instances(arg_t *arg, const asn1p_constraint_t *ct,
		struct visited *seen) {
	const asn1p_ref_t *ref = NULL;
	unsigned int i;

	if(!ct) return 0;
	if(ct->type == ACT_EL_VALUE && ct->value
	   && ct->value->type == ATV_REFERENCED && !ct->value->pspecs) {
		ref = ct->value->value.reference;
	} else if(ct->type == ACT_EL_TYPE && ct->containedSubtype) {
		const asn1p_value_t *cs = ct->containedSubtype;
		if(cs->type == ATV_REFERENCED && !cs->pspecs)
			ref = cs->value.reference;
		else if(cs->type == ATV_TYPE
		   && cs->value.v_type->expr_type == A1TC_REFERENCE
		   && !cs->value.v_type->rhs_pspecs)
			ref = cs->value.v_type->reference;
		else if(cs->type == ATV_VALUESET
		   && make_named_instances(arg, cs->value.constraint, seen))
			return -1;
	}
	if(ref && ref->comp_count == 1) {
		asn1p_expr_t *named;
		/* what is not found is reported where the set is read */
		arg_t quiet = *arg;
		quiet.eh = NULL;
		asn1f_looking_for_object++;
		named = asn1f_lookup_symbol(&quiet, NULL, ref);
		asn1f_looking_for_object--;
		if(named && make_instances_in(arg, named, seen))
			return -1;
	}
	for(i = 0; i < ct->el_count; i++)
		if(make_named_instances(arg, ct->elements[i], seen))
			return -1;
	return 0;
}

static int
make_instances_in(arg_t *arg, asn1p_expr_t *expr, struct visited *seen) {
	arg_t a = *arg;
	int ret;

	if(!expr->module
	   || (expr->lhs_params && expr->spec_index < 0)
	   || (expr->meta_type != AMT_VALUE && expr->meta_type != AMT_VALUESET)
	   || (expr->ioc_table && expr->ioc_table->state == 2)
	   || visit(seen, expr))
		return 0;
	a.mod = expr->module;
	a.expr = expr;
	a.ns = asn1_namespace_new_from_module(expr->module, 0);
	ret = asn1f_expand_value_instances(&a);
	if(!ret)
		ret = make_named_instances(&a, expr->constraints, seen);
	asn1_namespace_free(a.ns);
	return ret;
}

static int
make_instances(arg_t *arg, asn1p_expr_t *expr) {
	struct visited seen = { 0, 0, 0 };
	int ret = make_instances_in(arg, expr, &seen);
	free(seen.list);
	return ret;
}

/* The one row of the table of an object, or NULL after a message. */
static asn1p_ioc_row_t *
object_row(arg_t *arg, asn1p_expr_t *obj, const asn1p_expr_t *user) {
	arg_t objarg = *arg;
	asn1p_ioc_table_t *used, *fresh;
	int ret;

	if(make_instances(arg, obj)) return NULL;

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
 * parameter gives, with the module it is written in and, of "po{5}", its
 * actual parameters. An object written out in braces is made into *obj,
 * its class that of the parameter and its names those of the module of the
 * actual parameter (9.8).
 */
static int
dummy_object(const arg_t *arg, const asn1p_expr_t *user,
		const asn1p_ref_t **name, asn1p_module_t **mod,
		asn1p_expr_t **actuals, asn1p_expr_t **obj) {
	const asn1p_expr_t *top = user;
	const asn1p_expr_t *tmpl, *actual;
	const asn1p_paramlist_t *params;
	int i, k;

	while(top->parent_expr) top = top->parent_expr;
	if(!top->lhs_params || top->spec_index < 0 || !(*name)->comp_count)
		return 0;
	params = top->lhs_params;
	for(i = 0; i < params->params_count; i++)
		if(!strcmp(params->params[i].argument,
				(*name)->components[0].name))
			break;
	if(i == params->params_count) return 0;

	/*
	 * By name and number: a constraint at the top of the definition is
	 * read in a copy of the instance, maybe while the instance is made,
	 * which the template does not count yet.
	 */
	TQ_FOR(tmpl, &(top->module->members), next) {
		if(tmpl->lhs_params && tmpl->spec_index == -1
		   && top->spec_index <= tmpl->specializations.pspecs_count
		   && tmpl->specializations.pspec
		   && !strcmp(tmpl->Identifier, top->Identifier))
			break;
	}
	if(!tmpl) return 0;
	actual = TQ_FIRST(&(tmpl->specializations.pspec[top->spec_index]
			.rhs_pspecs->members));
	for(k = i; k-- && actual;) actual = TQ_NEXT(actual, next);
	if(!actual || actual->meta_type != AMT_VALUE || !actual->value)
		return 0;
	if(actual->value->type == ATV_REFERENCED) {
		*actuals = actual->value->pspecs;
		*name = actual->value->value.reference;
		*mod = (*name)->module ? (*name)->module : arg->mod;
		return 1;
	}
	if(actual->value->type == ATV_UNPARSED && params->params[i].governor) {
		asn1p_module_t *written = actual->value->unparsed_module
			? actual->value->unparsed_module
			: actual->module ? actual->module : arg->mod;
		asn1p_expr_t *named = asn1p_expr_new(user->_lineno, written);
		if(!named) return 0;
		named->Identifier = strdup(params->params[i].argument);
		named->meta_type = AMT_VALUE;
		named->expr_type = A1TC_REFERENCE;
		named->reference = asn1p_ref_clone(params->params[i].governor);
		named->value = asn1p_value_clone(actual->value);
		if(!named->Identifier || !named->reference || !named->value)
			return 0;
		named->reference->module = top->module;
		/* "Q{CL, CL:o}" (X.683 8.3 c): the class is the actual
		 * parameter of CL, read where that is written (9.8) */
		if(params->params[i].governor->comp_count == 1) {
			const asn1p_expr_t *cls;
			cls = TQ_FIRST(&(tmpl->specializations
				.pspec[top->spec_index].rhs_pspecs->members));
			for(k = 0; k < params->params_count && cls; k++) {
				if(k != i && !strcmp(params->params[k].argument,
						params->params[i].governor
						->components[0].name))
					break;
				cls = TQ_NEXT(cls, next);
			}
			if(k < params->params_count && cls && cls->reference) {
				asn1p_ref_free(named->reference);
				named->reference =
					asn1p_ref_clone(cls->reference);
				if(!named->reference) return 0;
				if(!named->reference->module)
					named->reference->module = cls->module
						? cls->module : arg->mod;
			}
		}
		*obj = named;	/* lives as long as the process */
		return 2;
	}
	return 0;
}

/*
 * "p{a}" or "PS{a}" before ".&field" (X.681 15.1, X.683 9.2), as if it had
 * been assigned to a name of its own, "x CL ::= p{a}" or "X CL ::= {PS{a}}",
 * in the module of arg, which is that of the actual parameters (9.8).
 * NULL after a message; *cls is set for a ParameterizedObjectClass.
 */
static asn1p_expr_t *
assigned_instance(arg_t *arg, const asn1p_ref_t *name,
		asn1p_expr_t *actuals, int *cls) {
	asn1p_expr_t *tmpl = asn1f_find_param_template(arg, name);
	asn1p_expr_t *named;
	asn1p_ref_t *written;

	if(cls) *cls = 0;
	if(cls && tmpl && tmpl->meta_type == AMT_OBJECTCLASS) {
		*cls = 1;
		return NULL;
	}
	if(!tmpl || !tmpl->reference
	   || (cls ? tmpl->meta_type == AMT_VALUE
		   : tmpl->meta_type != AMT_VALUE)) {
		FATAL("%s at line %d in %s is written with actual parameters "
			"and is no parameterized %s (X.683 9.2)",
			asn1f_printable_reference(name), name->_lineno,
			arg->mod->source_file_name,
			cls ? "object set" : "object");
		return NULL;
	}
	named = asn1p_expr_new(name->_lineno, arg->mod);
	written = asn1p_ref_clone((asn1p_ref_t *)(uintptr_t)name);
	if(!named || !written) return NULL;
	named->Identifier = strdup(tmpl->Identifier);
	named->meta_type = cls ? AMT_VALUESET : AMT_VALUE;
	named->expr_type = A1TC_REFERENCE;
	named->reference = asn1p_ref_clone(tmpl->reference);
	if(!named->Identifier || !named->reference) return NULL;
	named->reference->module = tmpl->module;
	written->module = arg->mod;
	if(!cls) {
		named->value = asn1p_value_fromref(written, 0);
		if(!named->value) return NULL;
		named->value->pspecs = asn1p_expr_clone(actuals, 0);
		if(!named->value->pspecs) return NULL;
	} else {
		asn1p_expr_t *t = asn1p_expr_new(name->_lineno, arg->mod);
		asn1p_constraint_t *ct = asn1p_constraint_new(name->_lineno,
			arg->mod);
		if(!t || !ct) return NULL;
		t->meta_type = AMT_TYPEREF;
		t->expr_type = A1TC_REFERENCE;
		t->reference = written;
		t->rhs_pspecs = asn1p_expr_clone(actuals, 0);
		if(!t->rhs_pspecs) return NULL;
		ct->type = ACT_EL_TYPE;
		ct->containedSubtype = asn1p_value_fromtype(t);
		asn1p_expr_free(t);
		if(!ct->containedSubtype) return NULL;
		named->constraints = ct;
	}
	return named;	/* lives as long as the process */
}

/*
 * The actual parameters written before the fields of ref, or NULL: those
 * which a member has from its own template are not these.
 */
static asn1p_expr_t *
field_actuals(const asn1p_expr_t *expr) {
	if(!expr->rhs_pspecs
	   || (expr->rhs_pspecs->_mark & TM_PSPECS_INHERITED)
	   || first_field(expr->reference) < 0)
		return NULL;
	return expr->rhs_pspecs;
}

/*
 * The object which "name" of the module in arg stands for, following
 * "o2 CL ::= o1". *mod is where the name is looked up. "actuals" are those
 * of "po{5}".
 */
static asn1p_expr_t *
find_object(arg_t *arg, asn1p_module_t *mod, const asn1p_ref_t *name,
		asn1p_expr_t *actuals, const asn1p_expr_t *user) {
	const asn1p_ref_t *ref = name;
	asn1p_expr_t *obj = NULL;
	int depth;

	if(user) {
		asn1p_expr_t *written = NULL;
		if(dummy_object(arg, user, &ref, &mod, &actuals, &written) == 2) {
			if(make_instances(arg, written)) return NULL;
			return written;
		}
	}

	for(depth = 0; depth < OBJFIELD_DEPTH; depth++) {
		arg_t look = *arg;
		const asn1p_value_t *v;

		look.mod = mod;
		/* "p{a}": read where the actual parameters are written */
		if(actuals) {
			/* "p{k} CL ::= { ID p{k}.&id }" has no end; said
			 * once, then everything inside gives up */
			static int nested, endless;
			int failed;
			if(nested >= OBJFIELD_DEPTH) {
				if(!endless++)
					FATAL("The parameterized object %s at "
						"line %d is used within its own "
						"instances without end (X.683 "
						"8.7)",
						asn1f_printable_reference(ref),
						user->_lineno);
				return NULL;
			}
			obj = assigned_instance(&look, ref, actuals, NULL);
			if(!obj) return NULL;
			nested++;
			failed = make_instances(arg, obj);
			nested--;
			if(failed) return NULL;
			actuals = NULL;
			if(!obj->value || obj->value->type != ATV_REFERENCED) break;
			actuals = obj->value->pspecs;
			ref = obj->value->value.reference;
			continue;
		}
		look.ns = asn1_namespace_new_from_module(mod, 0);
		/* a dummy object of the specialization being fixed */
		/* an enumerator of the name is not the object (X.680 20) */
		asn1f_looking_for_object++;
		obj = asn1f_lookup_symbol(
			(!obj && mod == arg->mod) ? arg : &look, actuals, ref);
		asn1f_looking_for_object--;
		asn1_namespace_free(look.ns);
		if(!obj) break;
		if(make_instances(arg, obj)) return NULL;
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

/*
 * The module of the object named at *text: for "M.o" the module M, and *text
 * is moved to "o"; else mod.  NULL when there is no module M.
 */
static asn1p_module_t *
named_module(arg_t *arg, asn1p_module_t *mod, const char **text,
		const char *end) {
	const char *dot = memchr(*text, '.', end - *text);
	char *name;

	if(!dot || !isupper((unsigned char)**text)
	   || !islower((unsigned char)dot[1]))
		return mod;
	name = strndup(*text, dot - *text);
	mod = name ? asn1f_lookup_module(arg, name, NULL) : NULL;
	free(name);
	*text = dot + 1;
	return mod;
}

/* The object given for the object field components[i] of user's reference. */
static asn1p_expr_t *
object_of_field(arg_t *arg, asn1p_expr_t *obj,
		const struct asn1p_ioc_cell_s *cell, size_t i,
		const asn1p_expr_t *user) {
	const char *text = cell->setting;
	const char *end;
	asn1p_expr_t *inner;
	asn1p_module_t *mod;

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

	mod = named_module(arg, obj->module, &text, end);
	/* "obj.&o": ObjectFromObject (X.681 15) */
	if(mod && islower((unsigned char)*text)
	   && memchr(text, '&', end - text)) {
		asn1p_ref_t *ref = asn1p_ref_new(obj->_lineno, mod);
		arg_t other = *arg;
		if(!ref) return NULL;
		while(text < end) {
			const char *dot = memchr(text, '.', end - text);
			char *name = strndup(text, (dot ? dot : end) - text);
			if(!name || asn1p_ref_add_component(ref, name,
					RLT_UNKNOWN))
				return NULL;
			free(name);
			text = dot ? dot + 1 : end;
		}
		other.mod = mod;
		other.ns = asn1_namespace_new_from_module(mod, 0);
		inner = asn1f_object_field_value(&other, NULL, ref);
		asn1_namespace_free(other.ns);
		asn1p_ref_free(ref);
		return inner;
	}
	if(mod && islower((unsigned char)*text)) {
		asn1p_ref_t *ref = asn1p_ref_new(obj->_lineno, mod);
		char *name = strndup(text, end - text);
		if(!ref || !name
		   || asn1p_ref_add_component(ref, name, RLT_lowercase))
			return NULL;
		free(name);
		inner = find_object(arg, mod, ref, NULL, user);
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
type_setting(arg_t *arg, const asn1p_expr_t *user, asn1p_expr_t *actuals,
		asn1p_module_t **smod, int *named) {
	/* the last field name of "&o.&X" */
	const int want = isupper((unsigned char)strrchr(user->reference
		->components[user->reference->comp_count - 1].name, '&')[1])
		? A1TC_CLASSFIELD_TFS : A1TC_CLASSFIELD_FTVFS;
	const asn1p_ref_t *ref = user->reference;
	int at = object_part(ref);
	asn1p_ref_t name = *ref;
	asn1p_expr_t *obj;
	asn1p_module_t *mod = ref->module ? ref->module : arg->mod;
	size_t i;

	name.comp_count = at + 1;
	name.module = mod;
	obj = find_object(arg, mod, &name, actuals, user);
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
		/* a type or one value is taken from one object only */
		if(!last && kind == A1TC_CLASSFIELD_OSFS) {
			FATAL("%s at line %d in %s: objects are taken by way "
				"of the object set field %s, and from a set of "
				"objects no type or single value is taken "
				"(X.681 15.5, Table 1)",
				asn1f_printable_reference(ref), user->_lineno,
				arg->mod->source_file_name,
				ref->components[i].name);
			return NULL;
		}
		/* ObjectFromObject, "obj.&o" (X.681 15.5, Table 1) */
		if(last && kind == A1TC_CLASSFIELD_OFS
		   && want == A1TC_CLASSFIELD_FTVFS && cell->setting) {
			obj = object_of_field(arg, obj, cell, i, user);
			if(obj) {
				*named = 1;
				*smod = obj->module;
			}
			return obj;
		}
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
asn1f_object_field_value(arg_t *arg, asn1p_expr_t *actuals,
		const asn1p_ref_t *ref) {
	asn1p_expr_t user;
	asn1p_expr_t *setting;
	asn1p_module_t *smod = NULL;
	int named = 0;

	memset(&user, 0, sizeof(user));
	user.reference = (asn1p_ref_t *)(uintptr_t)ref;
	user._lineno = ref->_lineno;
	user.parent_expr = arg->expr;	/* for a dummy object, "o.&v" */
	{
		/* those being read, to find one which takes from itself */
		static const asn1p_ref_t *active[1000];
		static unsigned nactive;
		unsigned d;
		size_t c;

		for(d = 0; d < nactive; d++) {
			if(active[d]->comp_count != ref->comp_count
			   || active[d]->module != ref->module)
				continue;
			for(c = 0; c < ref->comp_count; c++)
				if(strcmp(active[d]->components[c].name,
						ref->components[c].name))
					break;
			if(c == ref->comp_count) break;
		}
		if(d < nactive || nactive == 1000) {
			FATAL("%s at line %d in %s: %s",
				asn1f_printable_reference(ref), ref->_lineno,
				arg->mod->source_file_name,
				d < nactive ? "is defined in terms of itself "
					"(X.681 11.2)"
				: "more than 1000 objects which take from one "
					"another are not followed");
			return NULL;
		}
		active[nactive++] = ref;
		setting = type_setting(arg, &user, actuals, &smod, &named);
		nactive--;
	}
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
	struct asn1p_type_tag_s tag = expr->tag;

	if(tag.tag_class != TC_NOCLASS
	   && *asn1p_tag_type_mode(&tag) == TM_DEFAULT
	   && (differ & MSF_MASK_TAGS))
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
	   || !isupper((unsigned char)strrchr(ref->components[1].name, '&')[1]))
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

/*
 * Writes out the mode of a tag written in module "from" without IMPLICIT or
 * EXPLICIT: explicit on an untagged CHOICE, open type or dummy reference
 * also where the default is IMPLICIT (X.680 31.2.7).
 */
static void
write_tag_mode(arg_t *arg, asn1p_expr_t *expr, asn1p_module_t *from) {
	if(expr->tag.tag_class != TC_NOCLASS
	   && *asn1p_tag_type_mode(&expr->tag) == TM_DEFAULT) {
		int explicit_tag = (expr->_mark & TM_TYPE_DUMMY)
			|| !(from->module_flags
				& (MSF_IMPLICIT_TAGS | MSF_AUTOMATIC_TAGS));
		if(!explicit_tag) {
			/* an untagged choice or open type (X.680 31.2.7) */
			struct asn1p_type_tag_s tag, save = expr->tag;
			asn1_namespace_t *ns
				= asn1_namespace_new_from_module(from, 0);
			memset(&expr->tag, 0, sizeof(expr->tag));
			if(asn1f_fetch_outmost_tag(arg->asn, ns, from, expr,
					&tag, 0)) {
				arg_t other = *arg;
				asn1p_expr_t *t;
				other.mod = from;
				other.ns = ns;
				t = asn1f_find_terminal_type(&other, expr);
				explicit_tag = t
					&& (t->expr_type == ASN_TYPE_ANY
					|| t->expr_type == ASN_CONSTR_OPEN_TYPE
					|| t->expr_type == ASN_CONSTR_CHOICE);
			}
			expr->tag = save;
			asn1_namespace_free(ns);
		}
		*asn1p_tag_type_mode(&expr->tag) = explicit_tag ? TM_EXPLICIT : TM_IMPLICIT;
	}
}

/*
 * "expr", a copy of a type written out in module "from", keeps the meaning
 * it has there (X.680 13.2, 13.3, 13.4, 31.2.7): the mode of each tag
 * written without one, and for the fixer which module's AUTOMATIC TAGS and
 * EXTENSIBILITY IMPLIED speak for it.
 */
static void
keep_defaults(arg_t *arg, asn1p_expr_t *expr, asn1p_module_t *from) {
	asn1p_expr_t *m;

	/* what a parameter brought in stays its own module's (X.683 9.8) */
	if(expr->defaults_of) from = expr->defaults_of;
	else if(expr->module) from = expr->module;
	expr->defaults_of = from;
	write_tag_mode(arg, expr, from);
	TQ_FOR(m, &(expr->members), next)
		keep_defaults(arg, m, from);
	if(expr->rhs_pspecs)
		TQ_FOR(m, &(expr->rhs_pspecs->members), next)
			keep_defaults(arg, m, from);
}

/*
 * Whether a type of the actual parameter means something else in "to".
 * Unlike needs_environment(), IMPLICIT and AUTOMATIC TAGS read a written tag
 * alike, so that nothing changes between two such modules.
 */
static int
actual_differs(const asn1p_expr_t *expr, const asn1p_module_t *to) {
	const int impl = MSF_IMPLICIT_TAGS | MSF_AUTOMATIC_TAGS;
	const asn1p_expr_t *m;

	if(expr->module && expr->module != to && !expr->defaults_of) {
		const int x = expr->module->module_flags, y = to->module_flags;
		struct asn1p_type_tag_s tag = expr->tag;

		if(tag.tag_class != TC_NOCLASS
		   && *asn1p_tag_type_mode(&tag) == TM_DEFAULT
		   && !(x & impl) != !(y & impl))
			return 1;
		if((expr->expr_type == ASN_CONSTR_SEQUENCE
		    || expr->expr_type == ASN_CONSTR_SET
		    || expr->expr_type == ASN_CONSTR_CHOICE)
		   && (((x ^ y) & (MSF_AUTOMATIC_TAGS
				   | MSF_EXTENSIBILITY_IMPLIED))
		       || !(x & impl) != !(y & impl)))
			return 1;
		if(expr->expr_type == ASN_BASIC_ENUMERATED
		   && ((x ^ y) & MSF_EXTENSIBILITY_IMPLIED))
			return 1;
	}
	TQ_FOR(m, &(expr->members), next)
		if(actual_differs(m, to)) return 1;
	if(expr->rhs_pspecs && actual_differs(expr->rhs_pspecs, to))
		return 1;
	return 0;
}

static void
names_are_home(asn1p_expr_t *expr, const asn1p_module_t *to) {
	asn1p_expr_t *m;

	if(expr->module && expr->module != to)
		expr->_mark |= TM_NAMES_HOME;
	TQ_FOR(m, &(expr->members), next)
		names_are_home(m, to);
	if(expr->rhs_pspecs)
		names_are_home(expr->rhs_pspecs, to);
}

/*
 * X.683 9.8: the tag default in an ActualParameter is that of the module it
 * is written in, not that of the template of module "tmpl"; likewise
 * AUTOMATIC TAGS and EXTENSIBILITY IMPLIED of the types written in it
 * (X.680 13.4: "each type in the module").
 */
void
asn1f_keep_actual_defaults(arg_t *arg, asn1p_expr_t *pspecs,
		const asn1p_module_t *tmpl) {
	asn1p_expr_t *ap;

	TQ_FOR(ap, &(pspecs->members), next)
		if((ap->meta_type == AMT_TYPE || ap->meta_type == AMT_TYPEREF)
		   && ap->module) {
			names_are_home(ap, tmpl);
			if(actual_differs(ap, tmpl))
				keep_defaults(arg, ap, ap->module);
		}
}

static int put_type(arg_t *arg, asn1p_expr_t *user,
		const asn1p_expr_t *setting, asn1p_module_t *smod, int named);

/*
 * An actual parameter of a parameterized object or object set which is put
 * into the text of the body is read with the body's defaults (X.683 9.8).
 * Where they differ for it, the text names it instead, and the type kept
 * here takes the place of the name when the object is read.
 */
#define	HIDDEN	"Asn1cActual-"

static struct hidden_actual {
	char *text;
	asn1p_module_t *writer;
	asn1p_expr_t *type;
	const char *named;	/* the member made of it, if any */
} *hidden;
static size_t hidden_count;

/*
 * The name to write for "text", or NULL if it is to stay; free() it.
 * "tagged": it begins with a tag and the dummy gets another one, so the type
 * is kept whatever the defaults are.
 */
char *
asn1f_hide_actual(arg_t *arg, const char *text, asn1p_module_t *writer,
		const asn1p_module_t *reader, int tagged) {
	const char *p;
	asn1p_expr_t *type = NULL;
	asn1p_module_t *tmod;
	asn1p_t *asn;
	char *buf, *name;
	size_t i, size;
	int len;

	if(!writer || !reader || (!tagged && (writer == reader
	   || writer->module_flags == reader->module_flags
	   /* a written tag or list; ENUMERATED has a "{" as well */
	   || !strpbrk(text, "[{"))))
		return NULL;
	for(p = text; isspace((unsigned char)*p); p++)
		;
	if(*p == '{')	/* a value, value set or object */
		return NULL;

	for(i = 0; i < hidden_count; i++)
		if(hidden[i].writer == writer && !strcmp(hidden[i].text, text))
			break;
	if(i == hidden_count) {
		size = strlen(text) + 64;
		buf = malloc(size);
		assert(buf);
		len = snprintf(buf, size,
			"M DEFINITIONS ::=\nBEGIN\nX ::= %s\nEND\n", text);
		asn = asn1p_parse_buffer(buf, len, writer->source_file_name, 1,
			A1P_TAGS_OF(writer));
		free(buf);
		tmod = asn ? TQ_FIRST(&(asn->modules)) : NULL;
		type = tmod ? TQ_REMOVE(&(tmod->members), next) : NULL;
		if(asn) asn1p_delete(asn);
		if(!type || (type->meta_type != AMT_TYPE
			     && type->meta_type != AMT_TYPEREF)) {
			asn1p_expr_free(type);
			return NULL;
		}
		type->parent_expr = NULL;
		asn1p_expr_set_source(type, writer, arg->expr
			? arg->expr->_lineno : 0);
		hidden = realloc(hidden, (i + 1) * sizeof(*hidden));
		assert(hidden);
		hidden[i].text = strdup(text);
		hidden[i].writer = writer;
		hidden[i].type = type;
		hidden[i].named = NULL;
		hidden_count++;
	}
	if(!tagged && !actual_differs(hidden[i].type, reader))
		return NULL;
	name = malloc(sizeof(HIDDEN) + 24);
	assert(name);
	snprintf(name, sizeof(HIDDEN) + 24, HIDDEN "%zu", i);
	return name;
}

/* The marks of ASN1F_DUMMY_TAG become TM_TYPE_DUMMY */
void
asn1f_unmark_dummies(asn1p_expr_t *expr) {
	asn1p_expr_t *m;

	if(expr->tag.tag_class == TC_PRIVATE
	   && expr->tag.tag_value == ASN1F_DUMMY_NUMBER) {
		memset(&expr->tag, 0, sizeof(expr->tag));
		expr->_mark |= TM_TYPE_DUMMY;
	}
	TQ_FOR(m, &(expr->members), next)
		asn1f_unmark_dummies(m);
	if(expr->rhs_pspecs) asn1f_unmark_dummies(expr->rhs_pspecs);
}

/*
 * "name" with the marks gone and the actual parameters written out, to name
 * a member of the open type; NULL if it has neither; free() it.
 */
char *
asn1f_shown_name(const char *name) {
	const char *mark = name ? strstr(name, ASN1F_DUMMY_TAG) : NULL;
	const char *p = name ? strstr(name, HIDDEN) : NULL;
	const asn1p_ref_t *ref;
	const char *text = "", *rest;
	char *end, *out, *more;
	size_t i, size;

	if(mark && (!p || mark < p)) {
		p = mark;
		rest = mark + strlen(ASN1F_DUMMY_TAG);
	} else if(p) {
		i = strtoul(p + sizeof(HIDDEN) - 1, &end, 10);
		if(i >= hidden_count) return NULL;
		rest = end;
		ref = hidden[i].type->reference;
		/* a reference alone is named by its last component */
		if(p == name && !*end && ref)
			return strdup(ref->components[ref->comp_count - 1]
				.name);
		text = hidden[i].text;
		while(isspace((unsigned char)*text)) text++;
	} else {
		return NULL;
	}
	size = strlen(name) + strlen(text) + 1;
	out = malloc(size);
	assert(out);
	snprintf(out, size, "%.*s%s%s", (int)(p - name), name, text, rest);
	for(i = strlen(out); i && isspace((unsigned char)out[i - 1]); i--)
		out[i - 1] = '\0';
	more = asn1f_shown_name(out);
	if(more) {
		free(out);
		return more;
	}
	return out;
}

/*
 * The kept types take the places of their names in "expr", a type of the
 * body of module "body".  -1: failed.
 */
int
asn1f_unhide_actuals(arg_t *arg, asn1p_expr_t *expr, asn1p_module_t *body) {
	const asn1p_ref_t *ref;
	asn1p_expr_t *m;

	TQ_FOR(m, &(expr->members), next)
		if(asn1f_unhide_actuals(arg, m, body)) return -1;
	if(expr->rhs_pspecs
	   && asn1f_unhide_actuals(arg, expr->rhs_pspecs, body))
		return -1;
	/* one kept type may name another */
	while((ref = expr->reference) && expr->meta_type == AMT_TYPEREF
	   && !strncmp(ref->components[ref->comp_count - 1].name, HIDDEN,
		       sizeof(HIDDEN) - 1)) {
		const size_t i = strtoul(ref->components[ref->comp_count - 1]
			.name + sizeof(HIDDEN) - 1, NULL, 10);
		const int dummy = expr->_mark & TM_TYPE_DUMMY;
		asn1p_expr_t *type;

		if(i >= hidden_count) return 0;
		type = asn1p_expr_clone_with_actuals(hidden[i].type, 0);
		if(!type) return -1;
		keep_defaults(arg, type, hidden[i].writer);
		names_are_home(type, NULL);
		/*
		 * A tag of its own is wrapped by the one which the dummy gets:
		 * refer to the actual by a type of its module.
		 */
		if(dummy && type->tag.tag_class != TC_NOCLASS) {
			asn1p_ref_t *named;
			if(hidden[i].named) {
				asn1p_expr_free(type);
				named = asn1p_ref_new(expr->_lineno,
					hidden[i].writer);
				if(!named || asn1p_ref_add_component(named,
						hidden[i].named, RLT_UNKNOWN))
					return -1;
			} else {
				asn1p_expr_t *r;
				type->module = hidden[i].writer;
				r = asn1f_reference_actual(type, expr->_lineno);
				if(!r) {
					asn1p_expr_free(type);
					return -1;
				}
				hidden[i].named = type->Identifier;
				named = r->reference;
				r->reference = NULL;
				asn1p_expr_free(r);
			}
			asn1p_ref_free(expr->reference);
			expr->reference = named;
			expr->module = hidden[i].writer;
			expr->_mark |= TM_NAMES_HOME;
			break;
		}
		/* a tag written in the body stays that of the body */
		int own = expr->tag.tag_class != TC_NOCLASS
			&& *asn1p_tag_type_mode(&expr->tag) == TM_DEFAULT;
		if(own && type->tag.tag_class != TC_NOCLASS) {
			*asn1p_tag_type_mode(&expr->tag) = (body->module_flags
				& (MSF_IMPLICIT_TAGS | MSF_AUTOMATIC_TAGS))
				? TM_IMPLICIT : TM_EXPLICIT;
			own = 0;
		}
		if(put_type(arg, expr, type, hidden[i].writer, 0)) {
			asn1p_expr_free(type);
			return -1;
		}
		if(own) {
			*asn1p_tag_type_mode(&expr->tag) = TM_DEFAULT;
			write_tag_mode(arg, expr, body);
		}
		expr->defaults_of = hidden[i].writer;
		expr->module = hidden[i].writer;
		expr->_mark |= TM_NAMES_HOME;
		asn1p_expr_free(type);
	}
	return 0;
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

	copy = asn1p_expr_clone_with_actuals(
		(asn1p_expr_t *)(uintptr_t)setting, 0);
	if(!copy) return -1;
	if(needs_environment(setting, smod, arg->mod)) {
		keep_defaults(arg, copy, smod);
		user->defaults_of = copy->defaults_of;
	}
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
	if(user->tag.tag_class == TC_NOCLASS) {
		user->tag = copy->tag;
	} else if(copy->tag.tag_class != TC_NOCLASS) {
		/*
		 * "[1] obj.&Type" where the object writes a tagged type
		 * (X.680 31.2.1). The Type of the tag written here is tagged:
		 * without a mode it takes the default of its module (31.2.7).
		 */
		struct asn1p_type_tag_s around = user->tag;
		enum asn1p_tag_mode_e *mode = asn1p_tag_type_mode(&around);
		if(*mode == TM_DEFAULT)
			/* (not asn1p_expr_module_flags(): "user" may
			 * have the defaults of the object already) */
			*mode = (((user->_mark & TM_COPIED_FOREIGN)
					? user->module : arg->mod)->module_flags
				& (MSF_IMPLICIT_TAGS | MSF_AUTOMATIC_TAGS))
				? TM_IMPLICIT : TM_EXPLICIT;
		/* and that of the object, the default of the object's */
		write_tag_mode(arg, copy, smod);
		user->tag = copy->tag;
		if(asn1p_tag_wrap(&user->tag, &around)) {
			FATAL("%s at line %d: too many tags",
				user->Identifier ? user->Identifier : "?",
				user->_lineno);
			return -1;
		}
	}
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
	/* a tag written with "obj.&Type" is its module's, not the object's */
	if(user->defaults_of)
		write_tag_mode(arg, user, arg->mod);
	return 0;
}


/*
 * ValueSetFromObjects (X.681 15.1, 15.7, 15.8): "S.&v", "obj.&Set",
 * "S.&Set".  It is a type "CLASS.&field" with a table constraint over the
 * objects (12.6: not extensible).  In a constraint it becomes a node which
 * holds the union of the values for the value check, and which no
 * encoding rule sees (_table_values); as a type it becomes CLASS.&field
 * followed by that node.
 */

/* The position of the first "&field" of a reference "name.&..." */
static int
first_field(const asn1p_ref_t *ref) {
	size_t i;
	if(!ref) return -1;
	for(i = 0; i < ref->comp_count; i++)
		if(ref->components[i].name[0] == '&')
			return (i == 1 || i == 2) ? (int)i : -1;
	return -1;
}

static const asn1p_ref_t *
sov_reference(const asn1p_value_t *v) {
	const asn1p_ref_t *ref = NULL;
	if(!v) return NULL;
	if(v->type == ATV_REFERENCED) {
		ref = v->value.reference;
	} else if(v->type == ATV_TYPE && v->value.v_type
		  && v->value.v_type->expr_type == A1TC_REFERENCE
		  && (!v->value.v_type->rhs_pspecs
		      || field_actuals(v->value.v_type))) {
		ref = v->value.v_type->reference;
	}
	return first_field(ref) > 0 ? ref : NULL;
}

/* What the reference takes the values from. */
struct sov {
	asn1p_expr_t *obj;	/* one object, or */
	asn1p_expr_t *set;	/* an object set */
	int at;			/* the first "&field" component */
	int may_be_empty;	/* no object need have the field */
	int table;		/* for a table constraint: checked by row */
};

/*
 * The object set "name" of module mod stands for in the type arg->expr is
 * in: also a dummy set of a parameterized type (X.683 8.4).
 */
static asn1p_expr_t *
find_set(arg_t *arg, asn1p_module_t *mod, const asn1p_ref_t *name) {
	const asn1p_expr_t *top = arg->expr;
	asn1p_expr_t *s;
	arg_t look = *arg;

	while(top && top->parent_expr) top = top->parent_expr;
	if(top && top->lhs_params && top->spec_index >= 0
	   && name->comp_count == 1) {
		const asn1p_paramlist_t *params = top->lhs_params;
		asn1p_expr_t *tmpl, *actual;
		int i;
		for(i = 0; i < params->params_count; i++)
			if(!strcmp(params->params[i].argument,
					name->components[0].name))
				break;
		if(i < params->params_count) {
			TQ_FOR(tmpl, &(top->module->members), next) {
				if(tmpl->lhs_params && tmpl->spec_index == -1
				   && top->spec_index
					< tmpl->specializations.pspecs_count
				   && tmpl->specializations
					.pspec[top->spec_index].my_clone == top)
					break;
			}
			if(!tmpl || !params->params[i].governor) return NULL;
			actual = TQ_FIRST(&(tmpl->specializations
				.pspec[top->spec_index].rhs_pspecs->members));
			while(i-- && actual) actual = TQ_NEXT(actual, next);
			if(!actual) return NULL;
			if(actual->constraints || (actual->value
			   && actual->value->type == ATV_VALUESET)) {
				/* "{ {V 1} | obj }" given in braces */
				for(i = 0; i < params->params_count; i++)
					if(!strcmp(params->params[i].argument,
						name->components[0].name))
						break;
				s = asn1p_expr_new(actual->_lineno,
					actual->module ? actual->module : mod);
				if(!s) return NULL;
				s->Identifier = strdup(
					name->components[0].name);
				s->meta_type = AMT_VALUESET;
				s->expr_type = A1TC_REFERENCE;
				s->reference = asn1p_ref_clone(
					params->params[i].governor);
				s->constraints = asn1p_constraint_clone(
					actual->constraints ? actual->constraints
					: actual->value->value.constraint);
				return s;	/* lives as long as the process */
			}
			if(!actual->value
			   || actual->value->type != ATV_REFERENCED) {
				if(!actual->reference) return NULL;
				name = actual->reference;
			} else {
				name = actual->value->value.reference;
			}
			mod = name->module ? name->module
				: actual->module ? actual->module : mod;
		}
	}
	look.mod = mod;
	look.ns = asn1_namespace_new_from_module(mod, 0);
	s = asn1f_lookup_symbol(&look, NULL, name);
	asn1_namespace_free(look.ns);
	return s;
}

/*
 * The object or object set which "name.&..." takes from, "at" the first
 * "&field" (X.681 15.4); *mod is the module of its name.
 */
asn1p_expr_t *
asn1f_path_source(arg_t *arg, const asn1p_ref_t *ref, asn1p_expr_t *actuals,
		int at, asn1p_module_t **mod) {
	asn1p_ref_t name = *ref;

	name.comp_count = at;
	*mod = ref->module ? ref->module : arg->mod;
	name.module = *mod;
	if(islower((unsigned char)ref->components[at - 1].name[0]))
		return find_object(arg, *mod, &name, actuals, arg->expr);
	return find_set(arg, *mod, &name);
}

static int
in_capitals(const char *name) {
	for(; *name; name++)
		if(islower((unsigned char)*name)) return 0;
	return 1;
}

/*
 * 1: the reference takes something from an object or an object set, 0: it
 * names a class (CL.&v, X.681 14.1) or something else, -1: said.
 */
static int
sov_source(arg_t *arg, asn1p_module_t *mod, const asn1p_ref_t *ref,
		asn1p_expr_t *actuals, struct sov *src) {
	asn1p_ref_t name = *ref;
	asn1p_expr_t *s, *cls;
	arg_t other;
	int at = first_field(ref);

	memset(src, 0, sizeof(*src));
	if(at < 0) return 0;
	src->at = at;
	name.comp_count = at;
	name.module = mod;
	if(islower((unsigned char)ref->components[at - 1].name[0])) {
		src->obj = find_object(arg, mod, &name, actuals, arg->expr);
		return src->obj ? 1 : -1;
	}
	if(actuals) {
		/* "PS{a}.&v", "M.PS{a}.&v"; "PC{T}.&id" is the class's */
		struct asn1p_ref_component_s two[2];
		arg_t look = *arg;
		int cls = 0;
		if(ref->via_module && at == 1) {
			memset(two, 0, sizeof(two));
			two[0].name = ref->via_module;
			two[1] = ref->components[0];
			name.components = two;
			name.comp_count = 2;
		}
		look.mod = mod;
		name.module = NULL;
		s = assigned_instance(&look, &name, actuals, &cls);
		if(!s) return cls ? 0 : -1;
	} else if(ref->via_module) {
		/* "M.CL.&id", or "M.SET.&v" of a set in capitals */
		struct asn1p_ref_component_s two[2];
		if(at != 1) return 0;
		memset(two, 0, sizeof(two));
		two[0].name = ref->via_module;
		two[1] = ref->components[0];
		name.components = two;
		name.comp_count = 2;
		s = find_set(arg, mod, &name);
	} else {
		s = find_set(arg, mod, &name);
	}
	if(!s && !ref->via_module && at == 1
	   && !in_capitals(ref->components[0].name)) {
		/* a class is written in capitals (X.681 7.1) */
		FATAL("%s at line %d in %s: the object set \"%s\" is not "
			"found", asn1f_printable_reference(ref),
			arg->expr->_lineno, arg->mod->source_file_name,
			ref->components[0].name);
		return -1;
	}
	if(!s || s->meta_type != AMT_VALUESET) return 0;
	other = *arg;
	other.mod = s->module;
	other.ns = asn1_namespace_new_from_module(s->module, 0);
	cls = asn1f_find_terminal_type(&other, s);
	asn1_namespace_free(other.ns);
	if(!cls || cls->expr_type != A1TC_CLASSDEF) return 0;
	src->set = s;
	return 1;
}

/* The values collected for one "S.&v". */
struct sov_values {
	asn1p_constraint_t *list;	/* ACT_CA_UNI */
	asn1p_expr_t *cls;		/* the class */
	asn1p_expr_t *field;		/* its field */
	int extensible;
	int empty;			/* no object has the field */
	int open_values;		/* a value set "{1, ...}" */
};

/* The terminal type of a fixed type value or value set field, or 0. */
static asn1p_expr_t *
field_terminal(arg_t *arg, const asn1p_expr_t *cls, asn1p_expr_t *field) {
	asn1p_expr_t *type = TQ_FIRST(&field->members);
	asn1p_expr_t *term;
	arg_t other = *arg;

	if(!type) return NULL;
	other.mod = cls->module;
	other.ns = asn1_namespace_new_from_module(cls->module, 0);
	other.expr = type;
	term = type->expr_type == A1TC_REFERENCE
		? asn1f_find_terminal_type(&other, type) : type;
	asn1_namespace_free(other.ns);
	return term;
}

static asn1p_expr_type_e
field_type(arg_t *arg, const asn1p_expr_t *cls, asn1p_expr_t *field) {
	asn1p_expr_t *term = field_terminal(arg, cls, field);
	return term ? term->expr_type : A1TC_INVALID;
}

/* The generated code checks single values of these types. */
static int
checked_type(asn1p_expr_type_e t) {
	return t == ASN_BASIC_INTEGER || t == ASN_BASIC_ENUMERATED
		|| t == ASN_BASIC_BOOLEAN || t == ASN_BASIC_REAL
		|| t == ASN_BASIC_UTCTime || t == ASN_BASIC_GeneralizedTime
		|| (t & ASN_STRING_MASK);
}

/*
 * The elements of the value set written as text, "{ 2 | 3 }", in module
 * mod.  The fixer keeps no tree for it.  Extension additions are left out
 * (X.680 51.3.3), the values are those of the root.
 */
static asn1p_constraint_t *
value_set_text(const arg_t *arg, asn1p_module_t *mod, const char *text,
		int len, int line) {
	static const char fmt[] = "M DEFINITIONS ::=\nBEGIN\n"
		"V INTEGER ::= %.*s\nEND\n";
	asn1p_constraint_t *ct = NULL;
	asn1p_t *parsed;
	asn1p_module_t *pm;
	asn1p_expr_t *v;
	size_t size = sizeof(fmt) + len;
	char *buf = malloc(size);
	int n;

	if(!buf) return NULL;
	n = snprintf(buf, size, fmt, len, text);
	/* quiet: what is no value set is told where the object is read */
	parsed = asn1p_parse_buffer(buf, n, arg->mod->source_file_name, line,
		(enum asn1p_flags)(A1P_TAGS_OF(arg->mod) | A1P_QUIET));
	free(buf);
	if(!parsed) return NULL;
	pm = TQ_FIRST(&(parsed->modules));
	v = pm ? TQ_FIRST(&(pm->members)) : NULL;
	if(v && v->constraints) {
		asn1p_constraint_t *root = v->constraints;
		if(root->type == ACT_CA_CSV && root->el_count > 1
		   && root->elements[1]->type == ACT_EL_EXT)
			root = root->elements[0];
		ct = asn1p_constraint_clone(root);
		if(ct) asn1p_constraint_set_source(ct, mod, line);
	}
	asn1p_delete(parsed);
	return ct;
}

static int expand_constraint(arg_t *, asn1p_constraint_t *,
		asn1p_expr_type_e);

/* One element of the union, its names those of module mod. */
static int
add_element(arg_t *arg, struct sov_values *v, asn1p_constraint_t *node,
		asn1p_module_t *mod, int line, asn1p_expr_type_e etype) {
	arg_t other = *arg;
	int ret;

	if(asn1p_constraint_insert(v->list, node)) return -1;
	other.mod = mod;
	other.ns = asn1_namespace_new_from_module(mod, 1);
	other.expr = asn1p_expr_new(line, mod);
	if(!other.expr) return -1;
	other.expr->Identifier = strdup(v->field->Identifier);
	other.expr->meta_type = AMT_TYPE;
	other.expr->expr_type = etype;
	/*
	 * A value may be an enumerator or a named number of the field's type
	 * (X.680 19.9, 20.8), which are looked up in it.
	 */
	{
		asn1p_expr_t *term = field_terminal(arg, v->cls, v->field), *m;
		if(term && term->expr_type == etype) {
			TQ_FOR(m, &(term->members), next) {
				asn1p_expr_t *copy;
				if(m->expr_type != A1TC_UNIVERVAL) continue;
				copy = asn1p_expr_clone(m, 0);
				if(!copy) return -1;
				asn1p_expr_add(other.expr, copy);
			}
		}
	}
	/* "{ S2.&v }" as a setting */
	ret = expand_constraint(&other, node, etype);
	if(!ret) ret = asn1constraint_resolve(&other, node, etype, 0);
	asn1_namespace_free(other.ns);
	return ret;
}

/* One object's setting (a value or a value set) joins the union. */
static int
add_setting(arg_t *arg, struct sov_values *v,
		const struct asn1p_ioc_cell_s *cell,
		asn1p_module_t *omod, asn1p_expr_type_e etype) {
	asn1p_expr_t *value = cell->value;
	asn1p_module_t *mod = value && value->module ? value->module : omod;
	int line = value ? value->_lineno : arg->expr->_lineno;
	asn1p_constraint_t *node;

	if(cell->field->expr_type == A1TC_CLASSFIELD_FTVFS) {
		if(value->meta_type != AMT_VALUE || !value->value) goto bad;
		node = asn1p_constraint_new(line, mod);
		if(!node) return -1;
		node->type = ACT_EL_VALUE;
		node->value = asn1p_value_clone(value->value);
		if(!node->value) return -1;
		return add_element(arg, v, node, mod, line, etype);
	} else {
		/* "\1" joins the texts of rows taken as one */
		const char *p = cell->setting;
		if(!p) goto bad;
		while(p) {
			const char *end = strchr(p, '\1');
			/* (not one inside the mark of an object's text) */
			while(end && end >= cell->setting + 2
			      && !memcmp(end - 2, "/""*", 2))
				end = strchr(end + 1, '\1');
			node = value_set_text(arg, mod, p,
				end ? (int)(end - p) : (int)strlen(p), line);
			if(!node) goto bad;
			if(add_element(arg, v, node, mod, line, etype))
				return -1;
			p = end ? end + 1 : NULL;
		}
		return 0;
	}
bad:
	FATAL("%s.%s at line %d in %s: the setting at line %d is not a value "
		"or value set which is supported here", v->cls->Identifier,
		v->field->Identifier, arg->expr->_lineno,
		arg->mod->source_file_name, line);
	return -1;
}

static int
collect_values(arg_t *arg, asn1p_module_t *mod, const asn1p_ref_t *ref,
		const struct sov *src, struct sov_values *v) {
	asn1p_expr_t *obj = src->obj;
	const char *fname;
	asn1p_ioc_table_t *table = NULL;
	asn1p_ioc_row_t *onerow = NULL;
	asn1p_module_t *omod;
	asn1p_expr_type_e etype = A1TC_INVALID;
	size_t i, rows, last = src->at;
	int linked = 0;

	memset(v, 0, sizeof(*v));
	/* "obj.&o.&Set": the object fields lead on (X.681 15.4) */
	while(obj && last + 1 < ref->comp_count) {
		asn1p_ioc_row_t *row = object_row(arg, obj, arg->expr);
		struct asn1p_ioc_cell_s *cell;
		if(!row) return -1;
		cell = asn1p_ioc_row_cell_fetch(row, ref->components[last].name);
		if(cell && cell->field->expr_type == A1TC_CLASSFIELD_OSFS) {
			/* from here on a set of objects (X.681 15.4) */
			linked = 1;
			break;
		}
		if(!cell || cell->field->expr_type != A1TC_CLASSFIELD_OFS
		   || !cell->setting) {
			FATAL("%s at line %d in %s: %s is not an object field "
				"with a setting (X.681 15.4)",
				asn1f_printable_reference(ref),
				arg->expr->_lineno, arg->mod->source_file_name,
				ref->components[last].name);
			return -1;
		}
		obj = object_of_field(arg, obj, cell, last, arg->expr);
		if(!obj) return -1;
		last++;
	}
	/* "Set.&o.&v", "obj.&Os.&v": the objects which lead there */
	if(src->set && last + 1 < ref->comp_count) linked = 1;
	if(linked) last = ref->comp_count - 1;
	fname = ref->components[last].name;

	if(linked) {
		asn1p_expr_t *from = src->set ? src->set : src->obj;
		table = asn1f_linked_objects(arg, from, ref, from, NULL, last,
			arg->expr->_lineno, &v->cls);
		if(!table) return -1;
		obj = NULL;
		rows = table->rows;
		v->extensible = table->extensible;
		omod = from->module;
	} else if(obj) {
		onerow = object_row(arg, obj, arg->expr);
		if(!onerow) return -1;
		rows = 1;
		omod = obj->module;
	} else {
		asn1p_expr_t *set = src->set;
		asn1p_ioc_table_t *used = set->ioc_table;
		arg_t setarg = *arg;
		int ret;
		setarg.mod = set->module;
		setarg.expr = set;
		setarg.ns = asn1_namespace_new_from_module(set->module, 0);
		set->ioc_table = NULL;
		ret = make_instances(arg, set);
		if(!ret) ret = asn1f_parse_class_object(&setarg);
		asn1_namespace_free(setarg.ns);
		table = set->ioc_table;
		set->ioc_table = used;
		if(ret) return -1;
		rows = table ? table->rows : 0;
		v->extensible = table ? table->extensible : 0;
		omod = set->module;
	}

	if(!linked) {
		arg_t other = *arg;
		asn1p_expr_t *of = src->set ? src->set : obj;
		other.mod = of->module;
		other.ns = asn1_namespace_new_from_module(of->module, 0);
		v->cls = asn1f_find_terminal_type(&other, of);
		asn1_namespace_free(other.ns);
	}
	if(v->cls && v->cls->expr_type == A1TC_CLASSDEF) {
		asn1p_expr_t *f;
		TQ_FOR(f, &(v->cls->members), next)
			if(!strcmp(f->Identifier, fname)) v->field = f;
	}
	if(!v->field) {
		FATAL("%s at line %d in %s: the class has no field %s "
			"(X.681 15.1)", asn1f_printable_reference(ref),
			arg->expr->_lineno, arg->mod->source_file_name, fname);
		return -1;
	}
	if(v->field->expr_type != A1TC_CLASSFIELD_FTVFS
	   && v->field->expr_type != A1TC_CLASSFIELD_FTVSFS) {
		if(src->set && v->field->expr_type == A1TC_CLASSFIELD_TFS)
			FATAL("%s at line %d in %s: %s: the types of the "
				"objects of a set are not a type, a type "
				"field is taken from one object only (X.681 "
				"15.5)", asn1f_printable_reference(ref),
				arg->expr->_lineno, arg->mod->source_file_name,
				fname);
		else if(v->field->expr_type == A1TC_CLASSFIELD_OFS
		    || v->field->expr_type == A1TC_CLASSFIELD_OSFS)
			FATAL("%s at line %d in %s: objects taken from %s by "
				"way of its field %s are no value or type "
				"(X.681 15.5, Table 1)",
				asn1f_printable_reference(ref),
				arg->expr->_lineno, arg->mod->source_file_name,
				src->set ? "an object set" : "an object", fname);
		else
			FATAL("%s at line %d in %s: the values of %s cannot "
				"be taken from %s (X.681 15.5, 15.11, Table 1)",
				asn1f_printable_reference(ref),
				arg->expr->_lineno, arg->mod->source_file_name,
				fname, src->set ? "an object set" : "an object");
		return -1;
	}

	etype = field_type(arg, v->cls, v->field);
	v->list = asn1p_constraint_new(arg->expr->_lineno, arg->mod);
	if(!v->list) return -1;
	v->list->type = ACT_CA_UNI;
	v->empty = 1;
	for(i = 0; i < rows; i++) {
		asn1p_ioc_row_t *row = onerow ? onerow : table->row[i];
		struct asn1p_ioc_cell_s *cell
			= asn1p_ioc_row_cell_fetch(row, fname);
		/* (an OPTIONAL field left out gives nothing) */
		if(!cell || (!cell->value && !cell->setting)) {
			/* a DEFAULT value set of the class (X.681 9.9) */
			const asn1p_value_t *d = v->field->marker.default_value;
			if(v->field->expr_type != A1TC_CLASSFIELD_FTVSFS
			   || (v->field->marker.flags & EM_DEFAULT)
				!= EM_DEFAULT || !d
			   || d->type != ATV_UNPARSED)
				continue;
			v->empty = 0;
			if(!v->extensible && checked_type(etype)) {
				asn1p_constraint_t *node = value_set_text(arg,
					v->cls->module,
					(const char *)d->value.string.buf,
					d->value.string.size,
					arg->expr->_lineno);
				if(!node || add_element(arg, v, node,
						v->cls->module,
						arg->expr->_lineno, etype))
					return -1;
			}
			continue;
		}

		v->empty = 0;
		if(cell->setting && strstr(cell->setting, "..."))
			v->open_values = 1;
		if(!v->extensible && checked_type(etype)
		   && add_setting(arg, v, cell, omod, etype))
			return -1;
	}
	if(v->empty && !v->extensible && !src->may_be_empty) {
		FATAL("%s at line %d in %s: no object gives a setting for %s "
			"(X.681 15.13)", asn1f_printable_reference(ref),
			arg->expr->_lineno, arg->mod->source_file_name, fname);
		return -1;
	}
	/*
	 * Other values than those of an extensible set are no error (12.9),
	 * but they are values of CLASS.&field: what that type says is checked.
	 */
	if(v->extensible && checked_type(etype)) {
		asn1p_expr_t *type = TQ_FIRST(&v->field->members);
		if(type && (type->constraints
		   || type->expr_type == A1TC_REFERENCE)) {
			asn1p_constraint_t *node = asn1p_constraint_new(
				arg->expr->_lineno, v->cls->module);
			asn1p_expr_t *t = asn1p_expr_new(arg->expr->_lineno,
				v->cls->module);
			asn1p_ref_t *r = asn1p_ref_new(arg->expr->_lineno,
				v->cls->module);
			if(!node || !t || !r
			   || asn1p_ref_add_component(r, v->cls->Identifier,
				RLT_CAPITALS)
			   || asn1p_ref_add_component(r, fname, RLT_UNKNOWN))
				return -1;
			t->meta_type = AMT_TYPEREF;
			t->expr_type = A1TC_REFERENCE;
			t->reference = r;
			node->type = ACT_EL_TYPE;
			node->containedSubtype = asn1p_value_fromtype(t);
			asn1p_expr_free(t);
			if(!node->containedSubtype
			   || add_element(arg, v, node, v->cls->module,
				arg->expr->_lineno, etype))
				return -1;
		}
	}
	if(!v->extensible && !checked_type(etype) && !src->table)
		WARNING("%s at line %d in %s: the generated code does not "
			"check single values of this type, so also not these",
			asn1f_printable_reference(ref), arg->expr->_lineno,
			arg->mod->source_file_name);
	return 0;
}

/*
 * The node which stands for the values: its element is their union, none
 * for an extensible set, which other values do not violate (12.9).
 */
static int
fill_node(asn1p_constraint_t *node, struct sov_values *v) {
	node->type = ACT_CA_SET;
	node->_contained_subtype = 1;
	/* 2: of an extensible set, other values are no error (12.9) */
	node->_table_values = v->extensible ? 2 : 1;
	asn1constraint_table_values_used = 1;
	if(!v->list->el_count) {
		asn1p_constraint_free(v->list);
	} else if(v->list->el_count == 1) {
		asn1p_constraint_t *one = v->list->elements[0];
		v->list->el_count = 0;
		asn1p_constraint_free(v->list);
		if(asn1p_constraint_insert(node, one)) return -1;
	} else {
		if(asn1p_constraint_insert(node, v->list)) return -1;
	}
	v->list = NULL;
	return 0;
}

/*
 * Is a constraint of the type which the contained subtype "(T)" names, or
 * of a type it is derived from, textually dependent on a table constraint
 * through an "S.&v" (X.691 3.7.26)?  Then "(T)" is, too.
 */
static void table_constraints(const asn1p_constraint_t *ct,
		const asn1p_constraint_t **list, size_t *n, size_t max);
static const asn1p_ref_t *table_set_ref(const asn1p_constraint_t *tc);

/*
 * "(CA.&v({S}))": a contained subtype whose type is a value or value set
 * field under a simple table constraint has the values of that column of S
 * (X.680 51.3, X.682 10.6 b, c), as "S.&v" stands for them.  Returns 0 when
 * "cs" is no such type.  Else 1, and *out is "S.&v", or NULL where that
 * cannot be written: a component relation, or a set which has no name.
 */
static int
table_column(arg_t *arg, asn1p_module_t *mod, const asn1p_value_t *cs,
		asn1p_ref_t **out) {
	const asn1p_constraint_t *tc[2];
	const asn1p_ref_t *ref, *set;
	asn1p_expr_t *type, *cls, *field;
	const asn1p_constraint_t *whole;
	asn1p_ref_t first, *made;
	arg_t other = *arg;
	asn1p_module_t *named = NULL;
	size_t n = 0;
	int hops;

	*out = NULL;
	if(!cs || cs->type != ATV_TYPE) return 0;
	type = cs->value.v_type;
	other.eh = NULL;	/* only a look */
	/* also through "M ::= CA.&v({S})", whose set is that of its module */
	for(hops = 0; ; hops++) {
		if(!type || type->expr_type != A1TC_REFERENCE
		   || type->rhs_pspecs || !(ref = type->reference))
			return 0;
		if(ref->comp_count != 1 || hops == 8) break;
		type = find_set(&other, mod, ref);
		if(!type || type->meta_type != AMT_TYPEREF || type->lhs_params)
			return 0;
		mod = named = type->module;
	}
	if(ref->comp_count != 2 || ref->components[1].name[0] != '&')
		return 0;
	table_constraints(type->constraints, tc, &n, 2);
	if(!n) return 0;
	first = *ref;
	first.comp_count = 1;
	cls = asn1f_lookup_symbol(&other, NULL, &first);
	if(cls) cls = asn1f_class_target(&other, cls);
	if(!cls || cls->expr_type != A1TC_CLASSDEF) return 0;
	field = asn1f_class_ref_field(&other, cls, ref);
	if(!field || (field->expr_type != A1TC_CLASSFIELD_FTVFS
		      && field->expr_type != A1TC_CLASSFIELD_FTVSFS))
		return 0;
	/* a value set field has its values in the named type already */
	if(named && field->expr_type == A1TC_CLASSFIELD_FTVSFS)
		return 0;
	/* nothing else is written with the type, and no "@" */
	whole = type->constraints;
	while(whole->type == ACT_CA_SET && whole->el_count == 1)
		whole = whole->elements[0];
	if(n != 1 || whole != tc[0] || tc[0]->el_count != 1
	   || !(set = table_set_ref(tc[0])))
		return 1;
	made = asn1p_ref_clone((asn1p_ref_t *)(uintptr_t)set);
	if(!made || asn1p_ref_add_component(made, ref->components[1].name,
			ref->components[1].lex_type)) {
		asn1p_ref_free(made);
		return 1;
	}
	if(named && !made->module) made->module = named;
	*out = made;
	return 1;
}

/* Is the field at the end of the path an object or object set field? */
static int
takes_objects(arg_t *arg, const struct sov *src, const asn1p_ref_t *ref) {
	asn1p_expr_t *of = src->set ? src->set : src->obj;
	asn1p_expr_t *cls, *field = NULL;
	arg_t other = *arg;
	size_t i;

	other.mod = of->module;
	cls = asn1f_find_terminal_type(&other, of);
	for(i = src->at; cls && cls->expr_type == A1TC_CLASSDEF
			&& i < ref->comp_count; i++)
		cls = asn1f_link_class(arg, cls, ref->components[i].name,
			&field);
	return cls != NULL;
}

/*
 * What is taken away with EXCEPT must be known: of an extensible set there
 * may be more (X.681 12.9), so nothing is taken away then.  "written" keeps
 * the constraint as it was for printing.
 */
static int
take_nothing_away(asn1p_constraint_t *ct) {
	asn1p_constraint_t *as_written = asn1p_constraint_clone(ct);
	unsigned int left = ct->type == ACT_CA_EXC ? 1 : 0;

	if(!as_written) return -1;
	ct->written = asn1p_value_fromconstr(as_written, 0);
	if(!ct->written) return -1;
	while(ct->el_count > left)
		asn1p_constraint_free(ct->elements[--ct->el_count]);
	ct->type = ACT_CA_SET;
	ct->_table_values = 2;
	asn1constraint_table_values_used = 1;
	return 0;
}

static int
depends_on_values_in(arg_t *arg, asn1p_module_t *mod,
		const asn1p_constraint_t *ct, struct visited *seen) {
	unsigned int i;

	if(!ct) return 0;
	/* 2: an extensible set, or an EXCEPT which left one out */
	if(ct->_table_values == 2
	   || (ct->written && ct->written->type == ATV_VALUESET))
		return 3;
	if(ct->module) mod = ct->module;
	if(ct->type == ACT_EL_TYPE && ct->containedSubtype) {
		const asn1p_value_t *cs = ct->containedSubtype;
		const asn1p_ref_t *ref = NULL;
		asn1p_expr_t *type;
		struct sov src;

		if(cs->type == ATV_VALUESET)
			return depends_on_values_in(arg, mod,
				cs->value.constraint, seen);
		{
			/* a table constraint itself (X.691 10.3.6) */
			asn1p_ref_t *column;
			struct sov_values v;
			int extensible = 0;
			if(table_column(arg, mod, cs, &column)) {
				if(column
				   && sov_source(arg, column->module
					? column->module : mod, column, NULL, &src) > 0
				   && src.set) {
					src.may_be_empty = 1;
					if(!collect_values(arg, column->module
						? column->module : mod,
						column, &src, &v)) {
						extensible = v.extensible;
						asn1p_constraint_free(v.list);
					}
				}
				asn1p_ref_free(column);
				return extensible ? 3 : 1;
			}
		}
		if(cs->type == ATV_REFERENCED) ref = cs->value.reference;
		else if(cs->type == ATV_TYPE && cs->value.v_type
			&& cs->value.v_type->expr_type == A1TC_REFERENCE
			&& (!cs->value.v_type->rhs_pspecs
			    || field_actuals(cs->value.v_type)))
			ref = cs->value.v_type->reference;
		if(!ref) return 0;
		if(first_field(ref) > 0) {
			struct sov_values v;
			if(sov_source(arg, mod, ref, cs->type == ATV_TYPE
					? field_actuals(cs->value.v_type)
					: NULL, &src) <= 0) return 0;
			/* objects, no values which could depend */
			if(takes_objects(arg, &src, ref)) return 0;
			if(!src.set) return 1;
			if(collect_values(arg, mod, ref, &src, &v)) return 1;
			asn1p_constraint_free(v.list);
			return v.extensible ? 3 : 1;
		}
		{
			/* only a look: what is not there is reported where
			 * the reference is used */
			arg_t quiet = *arg;
			quiet.eh = NULL;
			type = find_set(&quiet, mod, ref);
		}
		/*
		 * Each type once: what was looked at, or is being looked
		 * at, adds nothing. Types may name themselves and each
		 * other any number of times.
		 */
		while(type && !visit(seen, type)) {
			arg_t other = *arg;
			asn1p_expr_t *parent;
			other.mod = type->module;
			other.expr = type;
			int found = depends_on_values_in(&other, type->module,
					type->constraints, seen);
			if(found) return found;
			if(type->expr_type != A1TC_REFERENCE
			   || !type->reference || type->rhs_pspecs)
				break;
			other.eh = NULL;
			parent = find_set(&other, type->module,
					type->reference);
			type = parent;
		}
		return ct->_table_values ? 1 : 0;
	}
	{
		int found = ct->_table_values ? 1 : 0;
		for(i = 0; i < ct->el_count; i++)
			found |= depends_on_values_in(arg, mod,
					ct->elements[i], seen);
		return found;
	}
}

/* depends_on_values_in() as one question */
static int
depends_on_values(arg_t *arg, asn1p_module_t *mod,
		const asn1p_constraint_t *ct) {
	struct visited seen = { 0, 0, 0 };
	int found = depends_on_values_in(arg, mod, ct, &seen);
	free(seen.list);
	return found;
}

/*
 * The contained subtype "ct" becomes the values of "column".  1: done, 0: the
 * set does not give them (nothing is changed), -1: refused.
 */
static int
expand_table_column(arg_t *arg, asn1p_constraint_t *ct, asn1p_ref_t *column,
		asn1p_expr_type_e parent) {
	asn1p_module_t *mod = column->module ? column->module
		: ct->module ? ct->module : arg->mod;
	struct sov src;
	struct sov_values v;
	asn1p_expr_type_e etype;

	if(sov_source(arg, mod, column, NULL, &src) <= 0 || !src.set) return 0;
	src.may_be_empty = 1;
	src.table = 1;
	if(collect_values(arg, mod, column, &src, &v)) return -1;
	etype = field_type(arg, v.cls, v.field);
	/* no value at all, or values which are not written: as before */
	if((v.empty && !v.extensible) || v.open_values
	   || (parent != A1TC_INVALID && etype != A1TC_INVALID
	       && etype != parent)) {
		asn1p_constraint_free(v.list);
		return 0;
	}
	ct->written = ct->containedSubtype;
	ct->containedSubtype = NULL;
	return fill_node(ct, &v) ? -1 : 1;
}

/* The constraints of arg->expr, parent is the type they constrain, or 0. */
static int
expand_constraint(arg_t *arg, asn1p_constraint_t *ct,
		asn1p_expr_type_e parent) {
	const asn1p_ref_t *ref;
	asn1p_module_t *mod;
	unsigned int i;
	int ret = 0;

	if(!ct || ct->_table_values) return 0;
	mod = ct->module ? ct->module : arg->mod;
	if(ct->type == ACT_EL_TYPE && ct->containedSubtype) {
		asn1p_ref_t *column;
		if(table_column(arg, mod, ct->containedSubtype,
				&column)) {
			ret = column ? expand_table_column(arg, ct, column,
					parent) : 0;
			asn1p_ref_free(column);
			if(ret) return ret < 0 ? -1 : 0;
			{
				/* a type is expanded again and again */
				static const asn1p_module_t *told;
				static int told_line;
				if(told != arg->mod || told_line != ct->_lineno) {
					told = arg->mod;
					told_line = ct->_lineno;
					WARNING("the values of the table "
						"constraint of %s are not "
						"checked in the contained "
						"subtype at line %d (X.682 "
						"10.6)",
						asn1f_printable_reference(
							ct->containedSubtype
							->value.v_type
							->reference),
						ct->_lineno);
				}
			}
			return 0;
		}
	}
	ref = ct->type == ACT_EL_TYPE
		? sov_reference(ct->containedSubtype) : NULL;
	if(ref) {
		struct sov src;
		struct sov_values v;
		asn1p_expr_type_e etype;

		if(ref->module) mod = ref->module;
		asn1p_expr_t *actuals = ct->containedSubtype->type == ATV_TYPE
			? field_actuals(ct->containedSubtype->value.v_type)
			: NULL;
		ret = sov_source(arg, mod, ref, actuals, &src);
		if(ret <= 0) return ret;
		/* "{Set.&Os}" of an object set parameter (X.681 15.3) */
		if(parent == A1TC_INVALID && takes_objects(arg, &src, ref))
			return 0;
		if(src.obj && islower((unsigned char)ref
				->components[ref->comp_count - 1].name[1])) {
			/* "{obj.&v}" may be one value (X.681 15.3) */
			asn1p_ioc_row_t *row;
			struct asn1p_ioc_cell_s *cell;
			if(ref->comp_count == (size_t)src.at + 1
			   && (row = object_row(arg, src.obj, arg->expr))
			   && (cell = asn1p_ioc_row_cell_fetch(row,
					ref->components[src.at].name))
			   && cell->field->expr_type == A1TC_CLASSFIELD_FTVFS) {
				asn1p_ref_t *r = asn1p_ref_clone(
					(asn1p_ref_t *)(uintptr_t)ref);
				if(!r) return -1;
				asn1p_value_free(ct->containedSubtype);
				ct->containedSubtype = NULL;
				ct->type = ACT_EL_VALUE;
				ct->value = asn1p_value_fromref(r, 0);
				if(ct->value && actuals) {
					ct->value->pspecs =
						asn1p_expr_clone(actuals, 0);
					if(!ct->value->pspecs) return -1;
				}
				return ct->value ? 0 : -1;
			}
		}
		if(collect_values(arg, mod, ref, &src, &v)) return -1;
		etype = field_type(arg, v.cls, v.field);
		if(parent != A1TC_INVALID && etype != A1TC_INVALID
		   && etype != parent) {
			FATAL("%s at line %d in %s: the values of %s are not "
				"of the type which is constrained (X.680 "
				"51.3.2)", asn1f_printable_reference(ref),
				ct->_lineno, arg->mod->source_file_name,
				v.field->Identifier);
			return -1;
		}
		ct->written = ct->containedSubtype;
		ct->containedSubtype = NULL;
		return fill_node(ct, &v);
	}
	if(ct->type == ACT_EL_TYPE && ct->containedSubtype
	   && ct->containedSubtype->type != ATV_VALUESET
	   && depends_on_values(arg, mod, ct)) {
		ct->written = asn1p_value_clone(ct->containedSubtype);
		if(!ct->written) return -1;
		ct->_table_values = 1;
		asn1constraint_table_values_used = 1;
	}
	if(ct->type == ACT_EL_TYPE && ct->containedSubtype
	   && ct->containedSubtype->type == ATV_VALUESET) {
		asn1p_constraint_t *inner
			= ct->containedSubtype->value.constraint;
		/* "{S.&v}" as an actual parameter: the constraint which is
		 * made of this element depends on the set as well */
		ret = expand_constraint(arg, inner, parent);
		if(!ret && depends_on_values(arg, mod, inner)) {
			ct->_table_values = 1;
			asn1constraint_table_values_used = 1;
		}
		return ret;
	}
	if(ct->type == ACT_CT_SIZE)
		parent = ASN_BASIC_INTEGER;
	if(ct->type == ACT_CT_WCOMP || ct->type == ACT_CT_WCOMPS)
		parent = A1TC_INVALID;
	{
		/* looked at before the names in it are replaced */
		int open_taken = 0;
		if((ct->type == ACT_CA_EXC && ct->el_count == 2)
		   || (ct->type == ACT_CA_AEX && ct->el_count == 1))
			open_taken = depends_on_values(arg, mod,
				ct->elements[ct->el_count - 1]) & 2;
		for(i = 0; i < ct->el_count; i++)
			if(expand_constraint(arg, ct->elements[i], parent))
				ret = -1;
		if(!ret && open_taken)
			ret = take_nothing_away(ct);
	}
	return ret;
}

/* "T ::= obj.&Set", "a S.&v": CLASS.&field followed by the node. */
static int
expand_type(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_module_t *mod;
	struct sov src;
	struct sov_values v;
	asn1p_constraint_t *node;
	asn1p_ref_t *ref;
	asn1p_value_t *written;
	asn1p_expr_t *t;
	int ret;

	if(expr->expr_type != A1TC_REFERENCE
	   || (expr->meta_type != AMT_TYPEREF && expr->meta_type != AMT_TYPE)
	   || first_field(expr->reference) < 0
	   || (expr->rhs_pspecs && !field_actuals(expr)))
		return 0;
	mod = expr->reference->module ? expr->reference->module : arg->mod;
	ret = sov_source(arg, mod, expr->reference, field_actuals(expr), &src);
	if(ret <= 0) return ret;
	/*
	 * "SET.&Type" of a set in capitals was taken for a field of a class
	 * and compiled (asn1f_warn_object_set_type()).
	 */
	if(src.set && expr->reference->comp_count == 2
	   && in_capitals(expr->reference->components[0].name)
	   && isupper((unsigned char)expr->reference->components[1].name[1])) {
		arg_t look = *arg;
		asn1p_expr_t *cls, *f;
		look.mod = src.set->module;
		cls = asn1f_find_terminal_type(&look, src.set);
		if(cls && cls->expr_type == A1TC_CLASSDEF)
			TQ_FOR(f, &(cls->members), next)
				if(!strcmp(f->Identifier, expr->reference
						->components[1].name)
				   && f->expr_type == A1TC_CLASSFIELD_TFS)
					return 0;
	}
	/*
	 * TypeFromObject and ValueFromObject are handled elsewhere.  The class
	 * tells them from a value set, without reading the object, which may
	 * instantiate and so renumber what is generated.
	 */
	if(src.obj) {
		const char *last = expr->reference
			->components[expr->reference->comp_count - 1].name;
		arg_t look = *arg;
		asn1p_expr_t *cls, *f;
		size_t k;
		int many = 0;	/* a set of objects on the way */
		look.mod = src.obj->module;
		cls = asn1f_find_terminal_type(&look, src.obj);
		/* "obj.&o.&Set": the class of the last object (X.681 15.4) */
		for(k = src.at; cls && cls->expr_type == A1TC_CLASSDEF
				&& k + 1 < expr->reference->comp_count; k++) {
			asn1p_expr_t *link = NULL;
			cls = asn1f_link_class(arg, cls,
				expr->reference->components[k].name, &link);
			if(cls && link->expr_type == A1TC_CLASSFIELD_OSFS)
				many = 1;
		}
		if(!cls || cls->expr_type != A1TC_CLASSDEF) return 0;
		TQ_FOR(f, &(cls->members), next)
			if(!strcmp(f->Identifier, last)) break;
		/* one value of one object, else a value set */
		if(!f || (f->expr_type != A1TC_CLASSFIELD_FTVSFS
		   && f->expr_type != A1TC_CLASSFIELD_VTVSFS
		   && !(many && f->expr_type == A1TC_CLASSFIELD_FTVFS)))
			return 0;
	}
	if(collect_values(arg, mod, expr->reference, &src, &v)) return -1;

	t = asn1p_expr_new(expr->_lineno, mod);
	node = asn1p_constraint_new(expr->_lineno, arg->mod);
	ref = asn1p_ref_new(expr->_lineno, v.cls->module);
	if(!t || !node || !ref
	   || asn1p_ref_add_component(ref, v.cls->Identifier, RLT_CAPITALS)
	   || asn1p_ref_add_component(ref, v.field->Identifier,
		islower((unsigned char)v.field->Identifier[1])
			? RLT_Amplowercase : RLT_AmpUppercase))
		return -1;
	t->meta_type = AMT_TYPEREF;
	t->expr_type = A1TC_REFERENCE;
	t->reference = expr->reference;
	if(field_actuals(expr)) {
		/* written with the reference, not an instance's */
		t->rhs_pspecs = expr->rhs_pspecs;
		expr->rhs_pspecs = NULL;
	}
	expr->reference = ref;
	written = asn1p_value_fromtype(t);
	asn1p_expr_free(t);	/* "written" holds it */
	if(!written || fill_node(node, &v)) return -1;
	node->written = written;
	{
		asn1p_constraint_t *set
			= asn1p_constraint_new(expr->_lineno, arg->mod);
		if(!set) return -1;
		set->type = ACT_CA_SET;
		if(asn1p_constraint_insert(set, node)
		   || (expr->constraints
		       && asn1p_constraint_insert(set, expr->constraints)))
			return -1;
		expr->constraints = set;
	}
	return 0;
}

/* Whether "S.&v" or "obj.&Set" is written somewhere in the constraint */
static int
holds_sov_reference(const asn1p_constraint_t *ct) {
	unsigned int i;

	if(!ct) return 0;
	if(ct->type == ACT_EL_TYPE && ct->containedSubtype) {
		if(sov_reference(ct->containedSubtype)) return 1;
		if(ct->containedSubtype->type == ATV_VALUESET
		   && holds_sov_reference(
			ct->containedSubtype->value.constraint))
			return 1;
	}
	for(i = 0; i < ct->el_count; i++)
		if(holds_sov_reference(ct->elements[i]))
			return 1;
	return 0;
}

/*
 * The fixed-type value set field which the reference "CLASS.&Set" of expr
 * names (not an object set field), or NULL.
 */
static asn1p_expr_t *
value_set_field(arg_t *arg, const asn1p_expr_t *expr) {
	const asn1p_ref_t *ref = expr->reference;
	asn1p_ref_t first;
	asn1p_expr_t *cls, *field, *type;
	arg_t other;

	if(expr->expr_type != A1TC_REFERENCE || !ref || ref->comp_count != 2
	   || (expr->meta_type != AMT_TYPEREF && expr->meta_type != AMT_TYPE)
	   || ref->components[1].name[0] != '&'
	   || !isupper((unsigned char)strrchr(ref->components[1].name, '&')[1]))
		return NULL;
	first = *ref;
	first.comp_count = 1;
	cls = asn1f_lookup_symbol(arg, expr->rhs_pspecs, &first);
	if(cls) cls = asn1f_class_target(arg, cls);
	if(!cls || cls->expr_type != A1TC_CLASSDEF) return NULL;
	field = asn1f_class_ref_field(arg, cls, ref);
	if(!field || field->expr_type != A1TC_CLASSFIELD_FTVSFS) return NULL;
	type = TQ_FIRST(&field->members);
	if(!type) return NULL;
	if(type->reference) {
		other = *arg;
		other.mod = cls->module;
		other.ns = asn1_namespace_new_from_module(cls->module, 0);
		type = asn1f_lookup_symbol(&other, NULL, type->reference);
		asn1_namespace_free(other.ns);
		if(type && (type->expr_type == A1TC_CLASSDEF
			    || type->meta_type == AMT_OBJECTCLASS))
			return NULL;
	}
	return field;
}

/* The nodes of the table constraints ({S}) and ({S}{@id}) of ct */
static void
table_constraints(const asn1p_constraint_t *ct,
		const asn1p_constraint_t **list, size_t *n, size_t max) {
	unsigned int i;
	if(!ct) return;
	if(ct->type == ACT_CA_CRC) {
		if(*n < max) list[(*n)++] = ct;
		return;
	}
	if(ct->type == ACT_CA_SET)
		for(i = 0; i < ct->el_count; i++)
			table_constraints(ct->elements[i], list, n, max);
}

/* The field "CLASS.&field" which the type of expr denotes, or NULL */
static asn1p_expr_t *
denoted_field(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_expr_t *e = expr;
	int depth;

	for(depth = 0; e && e->reference && depth < 16; depth++) {
		asn1p_ref_t *ref = e->reference;
		asn1p_ref_t first;
		asn1p_expr_t *cls;
		arg_t other = *arg;

		if(e->rhs_pspecs) return NULL;
		other.mod = ref->module ? ref->module : arg->mod;
		if(ref->comp_count == 2 && ref->components[1].name[0] == '&') {
			first = *ref;
			first.comp_count = 1;
			cls = asn1f_lookup_symbol(&other, NULL, &first);
			if(cls) cls = asn1f_class_target(&other, cls);
			if(!cls || cls->expr_type != A1TC_CLASSDEF) return NULL;
			return asn1f_class_ref_field(&other, cls, ref);
		}
		e = asn1f_lookup_symbol(&other, NULL, ref);
	}
	return NULL;
}

/* The object set of the table constraint "({S}...)" */
static const asn1p_ref_t *
table_set_ref(const asn1p_constraint_t *tc) {
	const asn1p_value_t *v, *cs;

	if(!tc->el_count || tc->elements[0]->type != ACT_EL_VALUE) return NULL;
	v = tc->elements[0]->value;
	if(v->type == ATV_REFERENCED) return v->value.reference;
	if(v->type != ATV_VALUESET || v->value.constraint->type != ACT_EL_TYPE)
		return NULL;
	cs = v->value.constraint->containedSubtype;
	if(cs && cs->type == ATV_REFERENCED) return cs->value.reference;
	if(cs && cs->type == ATV_TYPE && cs->value.v_type)
		return cs->value.v_type->reference;
	return NULL;
}

/*
 * The values which the field has in the objects of a closed set, as a union;
 * NULL where they are not known.
 */
static asn1p_constraint_t *
set_field_values(arg_t *arg, asn1p_expr_t *set, asn1p_expr_t *field) {
	asn1p_constraint_t *all;
	size_t r;

	if(!set->ioc_table || set->ioc_table->extensible) return NULL;
	all = asn1p_constraint_new(set->_lineno, set->module);
	if(!all) return NULL;
	all->type = ACT_CA_UNI;
	for(r = 0; r < set->ioc_table->rows; r++) {
		struct asn1p_ioc_cell_s *cell = asn1p_ioc_row_cell_fetch(
			set->ioc_table->row[r], field->Identifier);
		asn1p_constraint_t *node = NULL;

		if(!cell) goto unknown;
		if(cell->field->expr_type == A1TC_CLASSFIELD_FTVSFS) {
			int any = 0;
			node = asn1f_row_value_set(arg->asn, set, cell, &any);
			if(any) goto unknown;
			if(!node) continue;	/* no value set there */
		} else {
			const asn1p_value_t *v = NULL;
			if(cell->value && cell->value->value) {
				v = cell->value->value;
				if(v->type == ATV_REFERENCED) {
					arg_t other = *arg;
					asn1p_expr_t *term;
					other.mod = cell->value->module
						? cell->value->module
						: set->module;
					term = asn1f_find_terminal_value(&other,
						cell->value);
					v = term ? term->value : NULL;
				}
			} else if(cell->value || cell->setting || cell->given) {
				goto unknown;
			} else if((cell->field->marker.flags & EM_DEFAULT)
				  == EM_DEFAULT) {
				v = cell->field->marker.default_value;
			} else {
				continue;	/* OPTIONAL, left out */
			}
			if(!v || v->type == ATV_REFERENCED) goto unknown;
			node = asn1p_constraint_new(set->_lineno, set->module);
			if(!node) goto unknown;
			node->type = ACT_EL_VALUE;
			node->value = asn1p_value_clone(
				(asn1p_value_t *)(uintptr_t)v);
			if(!node->value) goto unknown;
		}
		if(asn1p_constraint_insert(all, node)) goto unknown;
	}
	if(all->el_count) return all;
unknown:
	asn1p_constraint_free(all);
	return NULL;
}

asn1p_constraint_t *
asn1f_table_values(arg_t *arg, asn1p_expr_t *expr, const char **set_name) {
	const asn1p_constraint_t *tc[8];
	asn1p_expr_t *field;
	size_t i, n = 0;

	table_constraints(expr->combined_constraints, tc, &n, 8);
	if(!n) return NULL;
	field = denoted_field(arg, expr);
	if(!field || (field->expr_type != A1TC_CLASSFIELD_FTVSFS
		      && field->expr_type != A1TC_CLASSFIELD_FTVFS))
		return NULL;
	for(i = 0; i < n; i++) {
		const asn1p_ref_t *ref = table_set_ref(tc[i]);
		asn1p_expr_t *set;
		arg_t other = *arg;
		asn1p_constraint_t *values;

		if(!ref) continue;
		other.mod = ref->module ? ref->module : arg->mod;
		set = asn1f_lookup_symbol(&other, expr->rhs_pspecs, ref);
		if(!set) continue;
		values = set_field_values(&other, set, field);
		if(values) {
			*set_name = set->Identifier;
			return values;
		}
	}
	return NULL;
}

/* Intersect the constraints of expr with the values the table permits */
static int
add_table_values(arg_t *arg, asn1p_expr_t *expr, asn1p_constraint_t *node) {
	asn1p_constraint_t *all;

	all = asn1p_constraint_new(expr->_lineno, arg->mod);
	if(!all) return -1;
	all->type = ACT_CA_SET;
	/* -E prints what was written, not the values added */
	{
		asn1p_constraint_t *as_written
			= asn1p_constraint_clone(expr->constraints);
		if(!as_written) return -1;
		all->written = asn1p_value_fromconstr(as_written, 0);
		if(!all->written) return -1;
	}
	if(asn1p_constraint_insert(all, expr->constraints)
	   || asn1p_constraint_insert(all, node))
		return -1;
	expr->constraints = all;
	return 0;
}

/*
 * set_field_values() of a field taken through link fields: the rows are those
 * of the associated table (X.682 10.6 c, X.681 13.4).
 */
static asn1p_constraint_t *
link_field_values(arg_t *arg, asn1p_expr_t *expr, const asn1p_ref_t *set_ref,
		asn1p_expr_t *field) {
	const char *name = expr->reference->components[1].name;
	arg_t other = *arg;
	asn1p_expr_t *set, *rows, column;
	asn1p_constraint_t *values;

	other.mod = set_ref->module ? set_ref->module : arg->mod;
	set = asn1f_lookup_symbol(&other, expr->rhs_pspecs, set_ref);
	if(!set || !set->ioc_table) return NULL;
	rows = asn1f_path_set(&other, set, expr->reference, &name, 1);
	if(!rows) return NULL;
	column = *field;
	column.Identifier = (char *)(uintptr_t)name;
	values = set_field_values(&other, rows, &column);
	asn1p_expr_free(rows);
	return values;
}

/*
 * "CLASS.&Set" denotes the Type of the field (X.681 14.3), and a table
 * constraint on it permits "any one of the values in the value set in any
 * one of the rows" (X.682 10.6 c): that is the value set "S.&Set", which is
 * added. It is not PER-visible (X.691 10.3.4). With a component relation the
 * compiler also checks the rows selected (10.20).
 */
static int
value_set_member(arg_t *arg, asn1p_expr_t *expr) {
	const asn1p_constraint_t *tc[8];
	asn1p_expr_t *field = value_set_field(arg, expr);
	size_t i, n = 0;

	if(!field) return 0;
	/* from here on a value, not an open type */
	expr->reference->components[1].lex_type = RLT_Amplowercase;
	table_constraints(expr->constraints, tc, &n, 8);
	for(i = 0; i < n; i++) {
		const asn1p_value_t *v;
		const asn1p_ref_t *set = NULL;
		asn1p_ref_t *ref;
		asn1p_constraint_t *node;
		struct sov src;
		struct sov_values values;

		if(!tc[i]->el_count || tc[i]->elements[0]->type != ACT_EL_VALUE)
			continue;
		v = tc[i]->elements[0]->value;
		if(v->type == ATV_REFERENCED)
			set = v->value.reference;
		else if(v->type == ATV_VALUESET
			&& v->value.constraint->type == ACT_EL_TYPE)
		{
			const asn1p_value_t *cs
				= v->value.constraint->containedSubtype;
			if(cs && cs->type == ATV_REFERENCED)
				set = cs->value.reference;
			else if(cs && cs->type == ATV_TYPE && cs->value.v_type)
				set = cs->value.v_type->reference;
		}
		if(!set) continue;
		if(strchr(expr->reference->components[1].name, '.')) {
			/* the rows of the associated table (X.681 13.4) */
			struct sov_values column;
			memset(&column, 0, sizeof(column));
			column.list = link_field_values(arg, expr, set, field);
			if(!column.list) continue;
			node = asn1p_constraint_new(expr->_lineno, arg->mod);
			if(!node || fill_node(node, &column)
			   || add_table_values(arg, expr, node))
				return -1;
			continue;
		}
		ref = asn1p_ref_clone((asn1p_ref_t *)(uintptr_t)set);
		if(!ref || asn1p_ref_add_component(ref, field->Identifier,
				RLT_AmpUppercase))
			return -1;
		/* a set which is not known here is reported by its use */
		if(sov_source(arg, ref->module ? ref->module : arg->mod, ref,
				NULL, &src) <= 0 || !src.set) {
			asn1p_ref_free(ref);
			continue;
		}
		src.may_be_empty = 1;
		src.table = 1;
		if(collect_values(arg, ref->module ? ref->module : arg->mod,
				ref, &src, &values))
			return -1;
		asn1p_ref_free(ref);
		/* an extensible value set of a row permits other values: with
		 * one of them no union is known */
		if((values.empty && !values.extensible)
		   || values.open_values) {
			asn1p_constraint_free(values.list);
			continue;
		}
		node = asn1p_constraint_new(expr->_lineno, arg->mod);
		if(!node || fill_node(node, &values)
		   || add_table_values(arg, expr, node))
			return -1;
	}
	return 0;
}

/*
 * "CLASS.&val" of a variable-type value or value set field is an open type
 * (X.681 14.4) of the types which the objects give in the linked type field
 * (9.8). It is compiled as "CLASS.&Type" of that field.
 */
static int
variable_type_member(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_ref_t *ref = expr->reference;
	asn1p_ref_t first;
	asn1p_expr_t *cls, *field;
	char *name;

	if(expr->expr_type != A1TC_REFERENCE || !ref || ref->comp_count != 2
	   || (expr->meta_type != AMT_TYPEREF && expr->meta_type != AMT_TYPE)
	   || ref->components[1].name[0] != '&')
		return 0;
	first = *ref;
	first.comp_count = 1;
	cls = asn1f_lookup_symbol(arg, expr->rhs_pspecs, &first);
	if(cls) cls = asn1f_class_target(arg, cls);
	if(!cls || cls->expr_type != A1TC_CLASSDEF) return 0;
	field = asn1f_lookup_child(cls, ref->components[1].name);
	if(!field || (field->expr_type != A1TC_CLASSFIELD_VTVFS
		      && field->expr_type != A1TC_CLASSFIELD_VTVSFS)
	   || !field->reference || field->reference->comp_count != 1)
		return 0;
	name = strdup(field->reference->components[0].name);
	if(!name) return -1;
	expr->value_field = ref->components[1].name;
	ref->components[1].name = name;
	ref->components[1].lex_type = RLT_AmpUppercase;
	return 0;
}

static int
expand_value_sets(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_type_e parent = A1TC_INVALID;
	int ret = 0;

	if(expr->meta_type == AMT_OBJECTCLASS) return 0;
	if(expand_type(arg, expr)) return -1;
	if(value_set_member(arg, expr)) return -1;
	if(variable_type_member(arg, expr)) return -1;
	if(expr->constraints) {
		/* looked for only when needed: the lookup may instantiate */
		asn1p_expr_t *term = holds_sov_reference(expr->constraints)
			? asn1f_find_terminal_type(arg, expr) : NULL;
		if(term && term->meta_type != AMT_OBJECTCLASS
		   && (expr->meta_type == AMT_TYPE
		       || expr->meta_type == AMT_TYPEREF
		       || expr->meta_type == AMT_VALUESET)
		   && ((term->expr_type & ASN_BASIC_MASK)
		       || (term->expr_type & ASN_STRING_MASK)))
			parent = term->expr_type;
		/* (objects are taken where the set is read) */
		if(expr->meta_type == AMT_VALUESET && term
		   && term->meta_type == AMT_OBJECTCLASS)
			ret = 0;
		else
			ret = expand_constraint(arg, expr->constraints,
				parent);
		/*
		 * The elements of an ACT_CA_SET join those of the parent
		 * type (asn1constraint_pullup()): the node stays one of them.
		 */
		if(expr->constraints->_table_values) {
			asn1p_constraint_t *set = asn1p_constraint_new(
				expr->_lineno, arg->mod);
			if(!set) return -1;
			set->type = ACT_CA_SET;
			if(asn1p_constraint_insert(set, expr->constraints))
				return -1;
			expr->constraints = set;
		}
	}
	if(expr->value && expr->value->type == ATV_VALUESET
	   && expand_constraint(arg, expr->value->value.constraint,
			A1TC_INVALID))
		ret = -1;
	return ret;
}

static int resolve_one(arg_t *arg, asn1p_expr_t *user);

int
asn1f_resolve_object_field_of(const arg_t *arg, asn1p_module_t *mod,
		asn1p_expr_t *type) {
	arg_t other = *arg;
	/* each "p{a}.&T" reads an object anew, "ID p{k}.&T" without end */
	static int nested, endless;
	int ret;

	if(!asn1f_is_object_field_type(type)) return 0;
	if((type->_mark & TM_RECURSION) || nested >= OBJFIELD_DEPTH) {
		if(nested >= OBJFIELD_DEPTH && endless++) return -1;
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
	nested++;
	ret = resolve_one(&other, type);
	nested--;
	asn1_namespace_free(other.ns);
	type->_mark &= ~TM_RECURSION;
	return ret;
}

static int
resolve_one(arg_t *arg, asn1p_expr_t *user) {
	int depth;

	for(depth = 0; asn1f_is_object_field_type(user); depth++) {
		asn1p_module_t *smod = NULL;
		asn1p_expr_t *setting;
		asn1p_expr_t *actuals;
		int named = 0;

		if(depth == OBJFIELD_DEPTH)
			break;
		/* "p{a}.&Type": the actuals of the object; those which a
		 * member has from its own template are not these */
		actuals = user->rhs_pspecs
			&& !(user->rhs_pspecs->_mark & TM_PSPECS_INHERITED)
			? user->rhs_pspecs : NULL;
		setting = type_setting(arg, user, actuals, &smod, &named);
		if(!setting) return -1;
		if(setting == user) {
			depth = OBJFIELD_DEPTH;
			break;
		}
		if(named && asn1f_resolve_object_field_of(arg, smod, setting))
			return -1;
		/* the setting brings its own actual parameters, if any */
		if(actuals) user->rhs_pspecs = NULL;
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

	if(expand_value_sets(arg)) return -1;
	if(asn1f_is_object_field_type(expr)) {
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

asn1p_constraint_t *
asn1f_row_value_set(asn1p_t *asn, asn1p_expr_t *set,
		struct asn1p_ioc_cell_s *cell, int *any) {
	extern arg_t a1f_replace_me_with_proper_interface_arg;
	struct sov_values v;
	const asn1p_value_t *d = cell->field->marker.default_value;
	asn1p_constraint_t *node;
	asn1p_expr_type_e etype;
	arg_t arg;
	int ret = 0;

	*any = 0;
	if(!cell->value && !cell->setting
	   && (cell->field->marker.flags & EM_DEFAULT) != EM_DEFAULT)
		return NULL;	/* the cell is empty (X.681 13.1) */
	/* an extensible value set permits other values too */
	if(cell->setting && strstr(cell->setting, "...")) {
		*any = 2;
		return NULL;
	}
	/* a form which is not read here */
	if((!cell->setting && (!d || d->type != ATV_UNPARSED))) {
		*any = 1;
		return NULL;
	}

	memset(&arg, 0, sizeof(arg));
	arg.asn = asn;
	arg.mod = set->module;
	arg.expr = set;
	arg.eh = a1f_replace_me_with_proper_interface_arg.eh;
	arg.debug = a1f_replace_me_with_proper_interface_arg.debug;
	memset(&v, 0, sizeof(v));
	v.field = cell->field;
	v.cls = cell->field->parent_expr;
	etype = field_type(&arg, v.cls, v.field);
	v.list = asn1p_constraint_new(set->_lineno, set->module);
	/* the types which the check of a row is generated for */
	if(!v.list || (!checked_type(etype)
	    && etype != ASN_BASIC_OCTET_STRING
	    && etype != ASN_BASIC_BIT_STRING
	    && etype != ASN_BASIC_OBJECT_IDENTIFIER
	    && etype != ASN_BASIC_RELATIVE_OID
	    && etype != ASN_BASIC_NULL
	    && asn1f_time_kind(etype) < 0
	    && !(etype & ASN_CONSTR_MASK))) {
		*any = 1;
		return NULL;
	}
	v.list->type = ACT_CA_UNI;
	arg.ns = asn1_namespace_new_from_module(set->module, 0);
	if(cell->setting) {
		ret = add_setting(&arg, &v, cell, set->module, etype);
	} else {
		node = value_set_text(&arg, v.cls->module,
			(const char *)d->value.string.buf,
			d->value.string.size, set->_lineno);
		ret = node ? add_element(&arg, &v, node, v.cls->module,
				set->_lineno, etype) : -1;
	}
	asn1_namespace_free(arg.ns);
	if(ret) {
		*any = 1;
		return NULL;
	}
	return v.list;
}

/* A name which is not found is told by the checks whose business it is */
static void
table_quiet(int severity, const char *fmt, ...) {
	(void)severity;
	(void)fmt;
}

/*
 * The class named before ".&" in the type of expr, through the types defined
 * over it; NULL where it cannot be told. *builtin is set where the type is
 * certainly no ObjectClassFieldType.
 */
static asn1p_expr_t *
constrained_class(arg_t *arg, asn1p_expr_t *e, int *builtin) {
	int depth;

	*builtin = 0;
	for(depth = 0; e && depth < 16; depth++) {
		asn1p_ref_t *ref = e->reference;
		asn1p_ref_t first;
		asn1p_expr_t *cls;
		arg_t other = *arg;

		other.eh = table_quiet;
		if(!ref) {
			*builtin = (e->expr_type & ASN_STRING_MASK)
				|| (e->expr_type >= ASN_CONSTR_SEQUENCE
				    && e->expr_type <= ASN_CONSTR_SET_OF)
				|| (e->expr_type >= ASN_BASIC_BOOLEAN
				    && e->expr_type <= ASN_BASIC_DURATION);
			return NULL;
		}
		other.mod = ref->module ? ref->module : arg->mod;
		if(ref->components[ref->comp_count - 1].name[0] == '&') {
			if(ref->comp_count != 2) return NULL;
			first = *ref;
			first.comp_count = 1;
			cls = asn1f_lookup_symbol(&other, e->rhs_pspecs, &first);
			if(cls) cls = asn1f_class_target(&other, cls);
			return cls;
		}
		e = asn1f_lookup_symbol(&other, e->rhs_pspecs, ref);
		if(e && e->lhs_params) return NULL;
		/* INSTANCE OF, also as the SEQUENCE it stands for */
		if(e && (e->expr_type == A1TC_INSTANCE
			 || e->expr_type == ASN_CONSTR_SEQUENCE))
			return NULL;
	}
	return NULL;
}

/* The class of the object set named in a table constraint, or NULL */
static asn1p_expr_t *
table_set_class(arg_t *arg, const asn1p_constraint_t *tc,
		const asn1p_expr_t **set_out) {
	const asn1p_ref_t *ref = table_set_ref(tc);
	asn1p_expr_t *set;
	arg_t other = *arg;

	other.eh = table_quiet;
	if(!ref) return NULL;
	other.mod = ref->module ? ref->module : arg->mod;
	set = asn1f_lookup_symbol(&other, arg->expr->rhs_pspecs, ref);
	if(!set) return NULL;
	*set_out = set;
	return _asn1f_symbol_class(&other, set);
}

/*
 * A table constraint is applied to an ObjectClassFieldType or to INSTANCE OF
 * only (X.682 10.1). Asked of the types as they are written, before the
 * constraints of other types are copied into them.
 */
int
asn1f_check_table_type(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	const asn1p_constraint_t *tc[8];
	const asn1p_expr_t *set;
	size_t i, n = 0;
	int builtin;

	if(expr->meta_type == AMT_OBJECTCLASS) return 0;
	table_constraints(expr->constraints, tc, &n, 8);
	if(!n) return 0;
	constrained_class(arg, expr, &builtin);
	if(!builtin) return 0;
	for(i = 0; i < n; i++) {
		if(!table_set_class(arg, tc[i], &set)) continue;
		FATAL("\"%s\" at line %d has a table constraint, which only an "
		      "ObjectClassFieldType or INSTANCE OF may have "
		      "(X.682 10.1)",
		      expr->Identifier ? expr->Identifier : "?", expr->_lineno);
		return -1;
	}
	return 0;
}

/*
 * The object set of a table constraint is "of that same class" as the field
 * (X.682 10.4, 10.15). A second constraint on a component may use another set
 * (10.21), so it is refused where no set is of the class. What cannot be told
 * is accepted, as a class which is made from parameters.
 */
int
asn1f_check_table_set(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	const asn1p_constraint_t *tc[8];
	asn1p_expr_t *cls;
	const asn1p_expr_t *set = NULL, *wrong_set = NULL;
	const asn1p_expr_t *wrong = NULL;
	size_t i, n = 0;
	int builtin;

	table_constraints(expr->constraints, tc, &n, 8);
	if(!n) return 0;
	cls = constrained_class(arg, expr, &builtin);
	if(!cls || cls->expr_type != A1TC_CLASSDEF || cls->lhs_params
	   || cls->spec_index >= 0)
		return 0;
	for(i = 0; i < n; i++) {
		asn1p_expr_t *of = table_set_class(arg, tc[i], &set);
		if(!of || of == cls || of->lhs_params || of->spec_index >= 0)
			return 0;
		wrong = of;
		wrong_set = set;
	}
	FATAL("The object set %s in the table constraint of \"%s\" at line %d "
	      "is of class %s, not of class %s (X.682 10.4, 10.15)",
	      wrong_set->Identifier,
	      expr->Identifier ? expr->Identifier : "?", expr->_lineno,
	      wrong->Identifier, cls->Identifier);
	return -1;
}
