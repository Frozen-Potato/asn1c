#include "asn1c_internal.h"
#include "asn1c_lang.h"
#include "asn1c_C.h"
#include "asn1c_out.h"
#include "asn1c_save.h"
#include "asn1c_ioc.h"
#include "asn1c_constraint.h"
#include "asn1c_predefined.h"
#include "asn1c_naming.h"
#include "asn1c_misc.h"
#include <genhash.h>
#include <asn1fix_export.h>

static void default_logger_cb(int, const char *fmt, ...);
static int asn1c_compile_expr(arg_t *arg, const asn1c_ioc_table_and_objset_t *);
static int asn1c_detach_streams(asn1p_expr_t *expr);

/* OID-selected payloads use the ordinary outer string codecs. */
static int
asn1c_drop_encoded_by(asn1p_constraint_t **slot) {
	asn1p_constraint_t *ct = *slot;
	unsigned int kept = 0;
	int dropped = 0;

	if(!ct) return 0;
	if(ct->type == ACT_CA_SET) {
		for(unsigned int i = 0; i < ct->el_count; ++i) {
			dropped |= asn1c_drop_encoded_by(&ct->elements[i]);
			if(ct->elements[i])
				ct->elements[kept++] = ct->elements[i];
		}
		ct->el_count = kept;
		if(!dropped || kept) return dropped;
	} else if(!ct->encoding) {
		return 0;
	}
	asn1p_constraint_free(ct);
	*slot = NULL;
	return 1;
}

static void
asn1c_warn_encoded_by(arg_t *arg, const asn1p_expr_t *expr,
                     const asn1p_constraint_t *ct, const char *path) {
	if(!ct) return;
	if(ct->encoding) {
		WARNING("%s.%s at line %d: ENCODED BY contents are treated as opaque",
			expr->module->ModuleName, path, ct->_lineno);
	}
	for(unsigned int i = 0; i < ct->el_count; i++) {
		const asn1p_constraint_t *child = ct->elements[i];
		const char *component = NULL;
		if(ct->type == ACT_CT_WCOMP) {
			component = "<element>";
		} else if(ct->type == ACT_CT_WCOMPS && child->value
		          && child->value->type == ATV_REFERENCED
		          && child->value->value.reference->comp_count == 1) {
			component = child->value->value.reference->components[0].name;
		}
		if(component) {
			char qualified[strlen(path) + strlen(component) + 2];
			snprintf(qualified, sizeof(qualified), "%s.%s", path, component);
			asn1c_warn_encoded_by(arg, expr, child, qualified);
		} else {
			asn1c_warn_encoded_by(arg, expr, child, path);
		}
	}
}

static void
asn1c_prepare_contents(arg_t *arg, asn1p_expr_t *expr, int warn) {
	asn1p_expr_t *member;

	if(warn && expr->constraints) {
		const asn1p_expr_t *named = expr;
		while(!named->Identifier && named->parent_expr)
			named = named->parent_expr;
		asn1c_warn_encoded_by(arg, expr, expr->constraints,
		                     named->Identifier ? named->Identifier : "<anonymous>");
	}
	asn1c_drop_encoded_by(&expr->constraints);
	asn1c_drop_encoded_by(&expr->combined_constraints);
	TQ_FOR(member, &expr->members, next) {
		asn1c_prepare_contents(arg, member, warn);
	}
	/* The parameterized declaration already reported its contents constraint. */
	for(int i = 0; i < expr->specializations.pspecs_count; i++) {
		asn1c_prepare_contents(arg, expr->specializations.pspec[i].my_clone, 0);
	}
}

/* Check for TIME or SETTINGS before code generation. */
static int
time_types_scan(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_expr_t *member, *term = expr;
	asn1p_expr_type_e etype = expr->expr_type;
	int i;

	if(expr->meta_type != AMT_TYPE && expr->meta_type != AMT_TYPEREF
	   && expr->meta_type != AMT_VALUESET)
		return 0;
	if(expr->lhs_params && expr->spec_index == -1) {
		for(i = 0; i < expr->specializations.pspecs_count; i++)
			if(time_types_scan(arg,
					expr->specializations.pspec[i].my_clone))
				return -1;
		return 0;
	}
	if(etype == A1TC_REFERENCE) {
		term = asn1f_find_terminal_type_ex(arg->asn, arg->ns, expr);
		if(term) etype = term->expr_type;
	}
	if(etype == ASN_BASIC_TIME && (arg->flags & (A1C_GEN_PER | A1C_GEN_OER))
	   && expr->combined_constraints) {
		asn_time_rowsel_t sel;
		asn1c_time_rows(expr->combined_constraints, &sel);
		if(sel.per_n > ((size_t)1 << 24) || sel.oer_n > ((size_t)1 << 24)) {
			FATAL("\"%s\" at line %d: Time=HMSFn, HMFn or HFn with n "
			      "above 16777216 is not supported with PER and OER "
			      "(X.691 32.1.3, X.696 29.1.3)",
			      expr->Identifier ? expr->Identifier : "?",
			      expr->_lineno);
			return -1;
		}
	}
	if(expr->ioc_table) {
		size_t r, c;
		for(r = 0; r < expr->ioc_table->rows; r++) {
			asn1p_ioc_row_t *row = expr->ioc_table->row[r];
			for(c = 0; c < row->columns; c++) {
				asn1p_expr_t *val = row->column[c].value;
				if(val && time_types_scan(arg, val))
					return -1;
			}
		}
	}
	TQ_FOR(member, &(expr->members), next) {
		if(time_types_scan(arg, member))
			return -1;
	}
	return 0;
}


/* The skeletons of built-in types that a user type can be named like */
enum {
	SK_OID = 1,	/* OBJECT_IDENTIFIER */
	SK_PDV = 2,	/* EMBEDDED_PDV */
	SK_CHARSTR = 4,	/* CHARACTER_STRING */
	SK_RAW = 8	/* OPEN_TYPE_raw */
};

/* Which of them does the code of the type (expr) use? */
static unsigned
skeletons_used(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_expr_t *member, *term = expr;
	unsigned used = 0;
	int i;

	if(expr->meta_type != AMT_TYPE && expr->meta_type != AMT_TYPEREF
	   && expr->meta_type != AMT_VALUESET)
		return 0;
	if(expr->lhs_params && expr->spec_index == -1) {
		for(i = 0; i < expr->specializations.pspecs_count; i++)
			used |= skeletons_used(arg,
				expr->specializations.pspec[i].my_clone);
		return used;
	}
	if(asn1c_is_open_value(arg, expr)) used |= SK_RAW;
	if(expr->expr_type == A1TC_REFERENCE)
		term = asn1f_find_terminal_type_ex(arg->asn, arg->ns, expr);
	switch(term ? term->expr_type : A1TC_INVALID) {
	case ASN_BASIC_OBJECT_IDENTIFIER:
	case ASN_BASIC_RELATIVE_OID:
	case ASN_BASIC_EXTERNAL:
		used |= SK_OID;
		break;
	case ASN_BASIC_EMBEDDED_PDV:
		used |= SK_OID | SK_PDV;
		break;
	case ASN_BASIC_CHARACTER_STRING:
		used |= SK_OID | SK_CHARSTR;
		break;
	default:
		break;
	}
	if(expr->ioc_table) {
		size_t r, c;
		for(r = 0; r < expr->ioc_table->rows; r++) {
			asn1p_ioc_row_t *row = expr->ioc_table->row[r];
			for(c = 0; c < row->columns; c++) {
				asn1p_expr_t *val = row->column[c].value;
				if(val) used |= skeletons_used(arg, val);
			}
		}
	}
	TQ_FOR(member, &(expr->members), next) {
		used |= skeletons_used(arg, member);
	}
	return used;
}

/*
 * A valid type name (EMBEDDED-PDV) can give the C names of a skeleton that
 * the output has. Such a type is named with its module, as types of one
 * name in two modules are.
 */
static void
rename_skeleton_clashes(arg_t *arg) {
	static const struct {
		const char *name;
		unsigned used;	/* 0: always in the output */
	} skel[] = {
		{"BIT-STRING", 0},
		{"OCTET-STRING", 0},
		{"OBJECT-IDENTIFIER", SK_OID},
		{"EMBEDDED-PDV", SK_PDV},
		{"CHARACTER-STRING", SK_CHARSTR},
		{"OPEN-TYPE-raw", SK_RAW},
		/* the file names too: the skeleton's replaces the user's */
		{"NativeInteger", 0},
		{"NativeEnumerated", 0},
		{"NativeReal", 0},
	};
	unsigned used = (arg->flags & A1C_OPEN_TYPE_UNKNOWN) ? SK_RAW : 0;
	int scanned = 0;
	asn1p_module_t *mod;
	asn1p_expr_t *expr;
	size_t i;

	TQ_FOR(mod, &(arg->asn->modules), mod_next)
	TQ_FOR(expr, &(mod->members), next) {
		if((expr->meta_type != AMT_TYPE && expr->meta_type != AMT_TYPEREF
		    && expr->meta_type != AMT_VALUESET) || !expr->Identifier
		   || (expr->_mark & TM_STD_UNUSED))
			continue;
		for(i = 0; i < sizeof(skel) / sizeof(skel[0]); i++)
			if(!strcmp(expr->Identifier, skel[i].name)) break;
		if(i == sizeof(skel) / sizeof(skel[0])) continue;
		if(skel[i].used && !scanned) {
			asn1p_module_t *m;
			asn1p_expr_t *e;
			scanned = 1;
			TQ_FOR(m, &(arg->asn->modules), mod_next) {
				arg->ns = asn1_namespace_new_from_module(m, 0);
				TQ_FOR(e, &(m->members), next) {
					if((e->_mark & TM_STD_UNUSED)
					   || asn1f_is_class_assignment(e))
						continue;
					arg->expr = e;
					used |= skeletons_used(arg, e);
				}
				asn1_namespace_free(arg->ns);
				arg->ns = 0;
			}
		}
		if(!skel[i].used || (used & skel[i].used))
			expr->_mark |= TM_NAMECLASH;
	}
	arg->expr = 0;
}

static int
has_table_constraint(const asn1p_constraint_t *ct) {
	unsigned int i;

	if(!ct) return 0;
	if(ct->type == ACT_CA_CRC) return 1;
	for(i = 0; i < ct->el_count; i++)
		if(has_table_constraint(ct->elements[i])) return 1;
	return 0;
}

/*
 * What is not supported of INSTANCE OF, the associated SEQUENCE of which is
 * compiled: (expr) is it or names it, (term) is its terminal type.
 */
static int
instance_of_refused(arg_t *arg, asn1p_expr_t *expr, asn1p_expr_t *term,
		    const char *name, int line) {
	if(!term || !(term->_mark & TM_INSTANCE_OF))
		return 0;
	if((expr->marker.flags & EM_DEFAULT) == EM_DEFAULT) {
		FATAL("DEFAULT of INSTANCE OF is not supported: "
		      "\"%s\" at line %d", name, line);
		return -1;
	}
	if(expr != term) {
		if(!has_table_constraint(expr->constraints))
			return 0;
		FATAL("A table constraint on a reference to INSTANCE OF is "
		      "not supported, write it at INSTANCE OF: \"%s\" at line "
		      "%d", name, line);
		return -1;
	}
	return 0;
}

/* The types written in the objects of an object set */
static int
instance_of_in_objects(arg_t *arg, asn1p_expr_t *expr, const char *name) {
	asn1p_expr_t *m;

	if(expr->meta_type != AMT_TYPE)
		return 0;
	if(instance_of_refused(arg, expr, expr, name, expr->_lineno))
		return -1;
	TQ_FOR(m, &expr->members, next) {
		if(instance_of_in_objects(arg, m, name)) return -1;
	}
	return 0;
}

/*
 * Refuse, before any code is made, the types that have no C representation,
 * DEFAULT of EXTERNAL, EMBEDDED PDV and CHARACTER STRING, for which no
 * comparison exists, and the predefined case of the last two in PER and OER.
 */
static int
unsupported_types_scan(arg_t *arg, asn1p_expr_t *expr, const char *name,
		       int line) {
	asn1p_expr_t *member, *term = expr;
	asn1p_expr_type_e etype = expr->expr_type;
	int i;

	if(expr->meta_type != AMT_TYPE && expr->meta_type != AMT_TYPEREF
	   && expr->meta_type != AMT_VALUESET)
		return 0;
	if(expr->lhs_params && expr->spec_index == -1) {
		for(i = 0; i < expr->specializations.pspecs_count; i++)
			if(unsupported_types_scan(arg,
					expr->specializations.pspec[i].my_clone,
					name, line))
				return -1;
		return 0;
	}
	if(etype == A1TC_REFERENCE) {
		term = asn1f_find_terminal_type_ex(arg->asn, arg->ns, expr);
		if(term) etype = term->expr_type;
	}
	if(etype == A1TC_INSTANCE) {
		/* Left as it is for the Go backend, or not expandable */
		FATAL("%s: \"%s\" at line %d",
		      asn1p_expand_instance_of
			      ? "INSTANCE OF takes only a simple table "
				"constraint (X.682 A.2)"
			      : "INSTANCE OF is not supported",
		      name, line);
		return -1;
	}
	if(instance_of_refused(arg, expr, term, name, line))
		return -1;
	if((etype == ASN_BASIC_EXTERNAL || etype == ASN_BASIC_EMBEDDED_PDV
	    || etype == ASN_BASIC_CHARACTER_STRING)
	   && (expr->marker.flags & EM_DEFAULT) == EM_DEFAULT) {
		FATAL("DEFAULT of %s %s is not supported: \"%s\" at line %d",
		      etype == ASN_BASIC_CHARACTER_STRING ? "a" : "an",
		      ASN_EXPR_TYPE2STR(etype), name, line);
		return -1;
	}
	if(asn1c_refuse_predefined(arg, expr, name, line))
		return -1;
	/* The types written in the objects of an object set */
	if(expr->meta_type == AMT_VALUESET && expr->ioc_table) {
		size_t r, c;
		for(r = 0; r < expr->ioc_table->rows; r++) {
			struct asn1p_ioc_row_s *row = expr->ioc_table->row[r];
			for(c = 0; c < row->columns; c++) {
				asn1p_expr_t *v = row->column[c].value;
				if(v && (asn1c_refuse_predefined(arg, v, name,
								 v->_lineno)
					 || instance_of_in_objects(arg, v, name)))
					return -1;
			}
		}
	}
	TQ_FOR(member, &(expr->members), next) {
		/* An element has no name: the line of the list */
		if(unsupported_types_scan(arg, member, name,
				member->Identifier ? member->_lineno : line))
			return -1;
	}
	return 0;
}

static int
is_simple_table(const asn1p_constraint_t *c) {
	return c && c->type == ACT_CA_CRC && c->el_count == 1;
}

/* Drops the simple table constraints in a set of serially applied ones */
static void
drop_simple_tables(asn1p_constraint_t *ct) {
	unsigned int i, n = 0;
	if(!ct || ct->type != ACT_CA_SET) return;
	for(i = 0; i < ct->el_count; i++) {
		if(is_simple_table(ct->elements[i])) {
			asn1p_constraint_free(ct->elements[i]);
		} else {
			drop_simple_tables(ct->elements[i]);
			ct->elements[n++] = ct->elements[i];
		}
	}
	ct->el_count = n;
}

/*
 * An open type which has a simple table constraint and then a component
 * relation (X.682 10.21: "one or more"), as `Val ({S}{@id})` where
 * Val ::= CL.&Type ({S}), has to satisfy both: the relation selects its type.
 * The generators take the first table constraint of a component, so the
 * simple ones are dropped (they give no check for an open type). `saved`
 * gets the constraints as they were, for restore_constraints().
 */
static void
relation_alone(asn1p_expr_t *m, asn1p_constraint_t *saved[2]) {
	const asn1p_constraint_t *rel =
		asn1p_get_component_relation_constraint(m->constraints);
	asn1p_constraint_t **ct[2];
	int i;

	saved[0] = saved[1] = 0;
	ct[0] = &m->constraints;
	ct[1] = &m->combined_constraints;
	/* the relation is written here, not only in a type which is named */
	if(rel && rel->el_count == 1 && m->constraints->type == ACT_CA_SET) {
		unsigned int j;
		for(rel = 0, j = 0; j < m->constraints->el_count; j++) {
			const asn1p_constraint_t *c = m->constraints->elements[j];
			if(c->type == ACT_CA_CRC && c->el_count > 1) rel = c;
		}
	}
	if(!rel || rel->el_count <= 1) return;
	for(i = 0; i < 2; i++) {
		asn1p_constraint_t *copy;
		if(!*ct[i] || (*ct[i])->type != ACT_CA_SET) continue;
		copy = asn1p_constraint_clone(*ct[i]);
		if(!copy) continue;
		saved[i] = *ct[i];
		*ct[i] = copy;
		drop_simple_tables(copy);
	}
}

/* The name of the set of a simple table constraint, NULL if it has none */
static const asn1p_ref_t *
simple_table_set(const asn1p_constraint_t *c) {
	const asn1p_value_t *v = c->elements[0]->value;
	if(v->type == ATV_VALUESET && v->value.constraint->type == ACT_EL_TYPE
	   && v->value.constraint->containedSubtype) {
		v = v->value.constraint->containedSubtype;
		if(v->type == ATV_TYPE)
			return v->value.v_type->expr_type == A1TC_REFERENCE
				       ? v->value.v_type->reference : NULL;
	}
	return v->type == ATV_REFERENCED ? v->value.reference : NULL;
}

/*
 * The components which have more table constraints than the one they are
 * generated with (X.682 10.21: "one or more"; X.680 49.1: all hold).
 */
static asn1c_tables_t **several_tables;	/* each stays where it is */
static size_t several_tables_count;

const asn1c_tables_t *
asn1c_further_tables(const asn1p_expr_t *expr) {
	size_t i;
	for(i = 0; i < several_tables_count; i++)
		if(several_tables[i]->expr == expr) return several_tables[i];
	return NULL;
}

/* A new list for `expr`, NULL when it has one or memory is out */
static asn1c_tables_t *
several_tables_new(const asn1p_expr_t *expr) {
	asn1c_tables_t **a, *list;
	if(asn1c_further_tables(expr)) return NULL;
	a = realloc(several_tables, (several_tables_count + 1) * sizeof(*a));
	if(!a) return NULL;
	several_tables = a;
	list = calloc(1, sizeof(*list));
	if(!list) return NULL;
	list->expr = expr;
	several_tables[several_tables_count++] = list;
	return list;
}

/*
 * Adds the table constraint `c` of the component `m` to its list `list`.
 * `context` is an expression of the module which wrote `c`.
 */
static void
further_table_add(arg_t *arg, asn1c_tables_t *list, const asn1p_expr_t *m,
		  const asn1p_constraint_t *c, asn1p_expr_t *context) {
	asn1c_further_table_t item = { NULL, NULL };
	asn1c_further_table_t *a;

	if(is_simple_table(c)) {
		const asn1p_ref_t *ref = NULL;
		if(c->elements[0] && c->elements[0]->type == ACT_EL_VALUE
		   && c->elements[0]->value)
			ref = simple_table_set(c);
		if(ref)
			item.set = WITH_MODULE_NAMESPACE(context->module,
				expr_ns, asn1f_lookup_symbol_ex(arg->asn,
					expr_ns, context, ref));
		/* an extensible set does not limit anything (X.681 12.9) */
		if(item.set && item.set->ioc_table
		   && item.set->ioc_table->extensible)
			return;
		if(!item.set || !item.set->ioc_table) {
			WARNING("%s at line %d in %s: the table constraint "
				"at line %d also applies (X.682 10.21) and "
				"its object set is not known here: a value "
				"outside it is not refused",
				m->Identifier ? m->Identifier : "?",
				m->_lineno, m->module->source_file_name,
				c->_lineno);
			return;
		}
	} else {
		item.relation = asn1p_constraint_clone(
			(asn1p_constraint_t *)(uintptr_t)c);
		if(!item.relation) return;
	}
	a = realloc(list->item, (list->count + 1) * sizeof(*a));
	if(!a) return;
	list->item = a;
	list->item[list->count++] = item;
}

/* The table constraints which are applied serially in `ct`, in order */
static size_t
table_constraints(const asn1p_constraint_t *ct,
		  const asn1p_constraint_t **out, size_t max, size_t n) {
	unsigned int i;
	if(!ct) return n;
	if(ct->type == ACT_CA_CRC) {
		if(n < max) out[n++] = ct;
	} else if(ct->type == ACT_CA_SET) {
		for(i = 0; i < ct->el_count; i++)
			n = table_constraints(ct->elements[i], out, max, n);
	}
	return n;
}

#define	TABLES_MAX	32

/* Whether the type of `m` is a value field of a class, maybe through names */
static int
names_value_field(arg_t *arg, asn1p_expr_t *m) {
	asn1p_expr_t *e = m;
	int depth;
	for(depth = 0; e && depth < 32; depth++) {
		const asn1p_ref_t *r = e->reference;
		if(e->expr_type != A1TC_REFERENCE || !r || !r->comp_count)
			return 0;
		if(r->components[r->comp_count - 1].name[0] == '&')
			return r->comp_count == 2
			       && r->components[1].lex_type == RLT_Amplowercase;
		e = WITH_MODULE_NAMESPACE(e->module, expr_ns,
			asn1f_lookup_symbol_ex(arg->asn, expr_ns, e, r));
	}
	return 0;
}

/*
 * The object set of the simple table constraint number `n` written on `m`,
 * one which is extensible (and so is in no list) too; NULL after the last.
 */
asn1p_expr_t *
asn1c_written_table(arg_t *arg, asn1p_expr_t *context, asn1p_expr_t *m,
		    size_t n) {
	const asn1p_constraint_t *ct[TABLES_MAX];
	size_t i, count = table_constraints(m->constraints, ct, TABLES_MAX, 0);

	for(i = 0; i < count; i++) {
		const asn1p_ref_t *ref;
		asn1p_expr_t *set;
		if(!is_simple_table(ct[i]) || !ct[i]->elements[0]->value)
			continue;
		ref = simple_table_set(ct[i]);
		if(!ref) continue;
		set = WITH_MODULE_NAMESPACE(context->module, expr_ns,
			asn1f_lookup_symbol_ex(arg->asn, expr_ns, context,
					       ref));
		if(set && !n--) return set;
	}
	return NULL;
}

/*
 * A component, element or type of a value field with several table
 * constraints. It is generated with one of them: the component relation when
 * that is the first of all, else the first one written on it (a defined type
 * which it names checks its own). The others which are written on it are
 * listed. Nothing is changed in the component itself.
 */
static void
several_value_tables(arg_t *arg, asn1p_expr_t *context, asn1p_expr_t *m) {
	const asn1p_constraint_t *own[TABLES_MAX], *first;
	asn1c_tables_t *list = NULL;
	size_t i, n;

	if((m->meta_type != AMT_TYPEREF && m->meta_type != AMT_TYPE)
	   || m->expr_type != A1TC_REFERENCE || !m->constraints)
		return;
	n = table_constraints(m->constraints, own, TABLES_MAX, 0);
	if(!n) return;
	first = asn1p_get_component_relation_constraint(
		m->combined_constraints);
	for(i = 0; i < n; i++) {
		/* what the component is generated with */
		if(i == 0 && (is_simple_table(own[0])
				      ? first && is_simple_table(first)
				      : first && !is_simple_table(first)))
			continue;
		if(!list) {
			if(!names_value_field(arg, m)) return;
			list = several_tables_new(m);
			if(!list) return;
		}
		further_table_add(arg, list, m, own[i], context);
	}
}

/*
 * The same for an open type: `saved` are its constraints before
 * relation_alone() dropped the simple ones, `chain` the defined types which
 * it named its open type through.
 */
static void
several_open_tables(arg_t *arg, asn1p_expr_t *holder, asn1p_expr_t *m,
		    const asn1p_constraint_t *saved, asn1p_expr_t **chain,
		    int depth) {
	const asn1p_constraint_t *ct[TABLES_MAX];
	asn1c_tables_t *list;
	size_t i, n;
	int d, rel = 0;

	if(asn1c_further_tables(m)) return;
	list = several_tables_new(m);
	if(!list) return;
	/* the relations after the one which selects the type */
	n = table_constraints(m->constraints, ct, TABLES_MAX, 0);
	for(i = 0; i < n; i++)
		if(!is_simple_table(ct[i]) && rel++)
			further_table_add(arg, list, m, ct[i], holder);
	n = table_constraints(saved, ct, TABLES_MAX, 0);
	for(i = 0; i < n; i++)
		if(is_simple_table(ct[i]))
			further_table_add(arg, list, m, ct[i], holder);
	for(d = 0; d < depth; d++) {
		n = table_constraints(chain[d]->constraints, ct,
				      TABLES_MAX, 0);
		for(i = 0; i < n; i++)
			if(is_simple_table(ct[i]))
				further_table_add(arg, list, m, ct[i],
						  chain[d]);
	}
}

static void
restore_constraints(asn1p_expr_t *m, asn1p_constraint_t *saved[2]) {
	if(saved[0]) {
		asn1p_constraint_free(m->constraints);
		m->constraints = saved[0];
	}
	if(saved[1]) {
		asn1p_constraint_free(m->combined_constraints);
		m->combined_constraints = saved[1];
	}
}

/*
 * A component which is selected by a component relation may name its open
 * type through defined types: Val ::= CL.&Type, `v Val ({S}{@id})`. The type
 * of Val is the ObjectClassFieldType (X.681 14.2, X.682 10.1), so the
 * component is generated as `v CL.&Type ({S}{@id})`, with the tag of Val.
 */
static void
open_type_of_defined_type(arg_t *arg, asn1p_expr_t *holder, asn1p_expr_t *m,
			  int auto_tagged) {
	asn1c_ioc_table_and_objset_t tao;
	struct asn1p_type_tag_s tags;	/* those written by the types */
	asn1p_expr_t *cur = m;
	asn1p_expr_t *chain[32];
	asn1p_ref_t *ref;
	asn1p_constraint_t *saved[2];
	int depth, i;

	if(m->meta_type != AMT_TYPEREF || m->expr_type != A1TC_REFERENCE
	   || !m->reference || !m->reference->comp_count)
		return;
	if(m->reference->components[m->reference->comp_count - 1].name[0]
	   == '&') {
		/* the open type written in place */
		if(m->reference->comp_count == 2
		   && m->reference->components[1].lex_type
			      == RLT_AmpUppercase) {
			relation_alone(m, saved);
			if(saved[0])
				several_open_tables(arg, holder, m, saved[0],
						    NULL, 0);
			for(i = 0; i < 2; i++)
				if(saved[i]) asn1p_constraint_free(saved[i]);
		}
		return;
	}
	/* (with no component relation the table is empty) */
	arg->expr = holder;
	relation_alone(m, saved);
	tao = asn1c_get_ioc_table_open_quiet(arg, m);
	/* An empty set: the component stays the ANY which it was, unless its
	 * values are to be kept as received */
	if(!tao.ioct
	   || (!tao.ioct->rows && !(tao.ioct->extensible
				    && (arg->flags & A1C_OPEN_TYPE_UNKNOWN))))
		goto unchanged;

	for(depth = 0;; depth++) {
		const asn1p_ref_t *r = cur->reference;
		asn1p_expr_t *next;
		if(depth >= 32) goto unchanged;
		next = WITH_MODULE_NAMESPACE(cur->module, expr_ns,
			asn1f_lookup_symbol_ex(arg->asn, expr_ns, cur, r));
		if(!next || (next->lhs_params && next->spec_index == -1)
		   || next->meta_type != AMT_TYPEREF
		   || next->expr_type != A1TC_REFERENCE || !next->reference
		   || !next->reference->comp_count)
			goto unchanged;
		cur = next;
		chain[depth] = cur;
		r = cur->reference;
		if(r->components[r->comp_count - 1].name[0] == '&') {
			if(r->comp_count != 2
			   || r->components[1].lex_type != RLT_AmpUppercase)
				goto unchanged;
			break;
		}
	}
	/*
	 * The tags which are written, from the one on the open type: an
	 * IMPLICIT one takes the place of the one inside it (X.680 31.2.7,
	 * X.690 8.14.4), and an automatic one does the same.
	 */
	memset(&tags, 0, sizeof(tags));
	for(i = depth; i >= 0; i--) {
		if(chain[i]->tag.tag_class
		   && asn1p_tag_wrap(&tags, &chain[i]->tag))
			goto unchanged;
	}
	if(tags.tag_class && m->tag.tag_class) {
		struct asn1p_type_tag_s around = m->tag;
		if(auto_tagged)
			*asn1p_tag_type_mode(&around) = TM_IMPLICIT;
		if(asn1p_tag_wrap(&tags, &around)) goto unchanged;
	}

	ref = asn1p_ref_clone(cur->reference);
	if(!ref) goto unchanged;
	/* CL means what it means in the module which wrote the type */
	if(!ref->via_module && cur->module != m->module) {
		ref->via_module = strdup(asn1p_module_name_of(cur->module));
		if(!ref->via_module) {
			asn1p_ref_free(ref);
			goto unchanged;
		}
	}
	asn1p_ref_free(m->reference);
	m->reference = ref;
	/* and no longer the instance of Val{C}, if it was one */
	asn1p_expr_free(m->rhs_pspecs);
	m->rhs_pspecs = NULL;
	if(tags.tag_class) {
		m->tag = tags;
		/* an open type is not implicitly tagged (X.681 14.2 c) */
		m->tag.tag_mode = TM_EXPLICIT;
		for(i = 0; i < m->tag.inner_count; i++)
			m->tag.inner[i].tag_mode = TM_EXPLICIT;
	}
	arg->expr = holder;
	several_open_tables(arg, holder, m, saved[0], chain, depth + 1);
	for(i = 0; i < 2; i++)
		if(saved[i]) asn1p_constraint_free(saved[i]);
	return;
unchanged:
	restore_constraints(m, saved);
}

static void
open_types_of_defined_types(arg_t *arg, asn1p_expr_t *expr, int depth) {
	asn1p_expr_t *m;
	size_t i;

	if(depth >= 64) return;
	/* a parameterized type: its instances */
	if(expr->lhs_params && expr->spec_index == -1) {
		for(i = 0; i < (size_t)expr->specializations.pspecs_count; i++)
			open_types_of_defined_types(arg,
				expr->specializations.pspec[i].my_clone,
				depth + 1);
		return;
	}
	several_value_tables(arg, expr->parent_expr ? expr->parent_expr : expr,
			     expr);
	if(expr->expr_type == ASN_CONSTR_SEQUENCE
	   || expr->expr_type == ASN_CONSTR_SET
	   || expr->expr_type == ASN_CONSTR_CHOICE) {
		/* a [[ ]] group is tagged as the type which holds it */
		int auto_tags = (expr->marker.flags & EM_EXTENSION_GROUP)
				&& expr->parent_expr
					? expr->parent_expr->auto_tags_OK
					: expr->auto_tags_OK;
		TQ_FOR(m, &(expr->members), next) {
			asn1p_expr_t *e = m;
			/* the element of a list in it (X.682 10.10) */
			if(m->expr_type == ASN_CONSTR_SEQUENCE_OF
			   || m->expr_type == ASN_CONSTR_SET_OF)
				e = TQ_FIRST(&m->members);
			if(e)
				open_type_of_defined_type(arg, expr, e,
							  e == m && auto_tags);
		}
	}
	TQ_FOR(m, &(expr->members), next)
		open_types_of_defined_types(arg, m, depth + 1);
}

void
asn1c_open_types_of_defined_types(asn1p_t *asn, enum asn1c_flags flags) {
	asn1p_module_t *mod;
	arg_t arg;

	memset(&arg, 0, sizeof(arg));
	arg.logger_cb = default_logger_cb;
	arg.flags = flags;
	arg.asn = asn;
	TQ_FOR(mod, &(asn->modules), mod_next) {
		asn1p_expr_t *expr;
		TQ_FOR(expr, &(mod->members), next) {
			if(asn1f_is_class_assignment(expr)) continue;
			arg.ns = asn1_namespace_new_from_module(mod, 0);
			open_types_of_defined_types(&arg, expr, 0);
			asn1_namespace_free(arg.ns);
			arg.ns = 0;
		}
	}
}

/*
 * A parameterized type which names a class field (Q{INTEGER:n} ::= CL.&id
 * (0..n)) and has one instance: that instance is made from a copy of the
 * field's type, which is named Q, so whatever names the instance says Q too
 * (no line number: no _P<index> in its name). Several instances are Q_P0,
 * Q_P1 and so on.
 */
static void
class_field_instance_names(asn1p_t *asn) {
	asn1p_module_t *mod;
	asn1p_expr_t *expr;

	TQ_FOR(mod, &(asn->modules), mod_next) {
		TQ_FOR(expr, &(mod->members), next) {
			asn1p_expr_t *c;
			const asn1p_ref_t *ref;
			if(!expr->lhs_params
			   || expr->specializations.pspecs_count != 1)
				continue;
			c = expr->specializations.pspec[0].my_clone;
			ref = c->reference;
			if(c->meta_type == AMT_TYPEREF
			   && c->expr_type == A1TC_REFERENCE
			   && ref && ref->comp_count
			   && ref->components[ref->comp_count - 1].name[0] == '&')
				c->_lineno = 0;
		}
	}
}

/*
 * In a class field and in a type written in an object, a DEFAULT of EXTERNAL,
 * EMBEDDED PDV or CHARACTER STRING is not refused, as it is in a type of a
 * module (unsupported_types_scan): it is left out. Say so, once. {} is no
 * value of these types (their associated types have components that are not
 * OPTIONAL, X.680 36.5, 37.5, 44.5).
 */
static void
warn_default_left_out(arg_t *arg, asn1p_expr_t *expr, asn1p_expr_t *type,
		      int defaulted) {
	static const asn1p_expr_t **warned;
	static size_t count, size;
	asn1p_expr_t *term = type, *member;
	size_t i;

	if(!expr) return;
	if(defaulted && type) {
		if(type->expr_type == A1TC_REFERENCE)
			term = asn1f_find_terminal_type_ex(arg->asn, arg->ns, type);
		if(term && (term->expr_type == ASN_BASIC_EXTERNAL
			    || term->expr_type == ASN_BASIC_EMBEDDED_PDV
			    || term->expr_type == ASN_BASIC_CHARACTER_STRING)) {
			/* the objects of a set have copies of one type */
			for(i = 0; i < count; i++)
				if(warned[i]->module == expr->module
				   && warned[i]->_lineno == expr->_lineno
				   && !strcmp(warned[i]->Identifier
						? warned[i]->Identifier : "",
					      expr->Identifier
						? expr->Identifier : ""))
					break;
			if(i == count) {
				if(count == size) {
					size_t n = size ? size * 2 : 8;
					const asn1p_expr_t **w = realloc(warned,
							n * sizeof(*w));
					if(!w) return;
					warned = w;
					size = n;
				}
				warned[count++] = expr;
				WARNING("The DEFAULT of %s at line %d of module %s "
					"is not generated: there is no comparison "
					"for %s",
					expr->Identifier ? expr->Identifier
							 : "a type",
					expr->_lineno, expr->module->ModuleName,
					ASN_EXPR_TYPE2STR(term->expr_type));
			}
		}
	}
	TQ_FOR(member, &expr->members, next) {
		int dflt = (member->marker.flags & EM_DEFAULT) == EM_DEFAULT;
		/* a value field: its DEFAULT, with its type below it */
		if(member->meta_type == AMT_OBJECTFIELD && dflt)
			warn_default_left_out(arg, member,
				TQ_FIRST(&member->members), 1);
		/* a type field: DEFAULT Type */
		if(member->expr_type == A1TC_CLASSFIELD_TFS && dflt
		   && member->marker.default_value
		   && member->marker.default_value->type == ATV_TYPE) {
			asn1p_expr_t *t = member->marker.default_value->value.v_type;
			warn_default_left_out(arg, t, t, 0);
		}
		warn_default_left_out(arg, member, member,
			dflt && member->meta_type != AMT_OBJECTFIELD);
	}
	if(expr->meta_type == AMT_VALUESET && expr->ioc_table) {
		size_t r, c;
		for(r = 0; r < expr->ioc_table->rows; r++) {
			struct asn1p_ioc_row_s *row = expr->ioc_table->row[r];
			for(c = 0; c < row->columns; c++) {
				asn1p_expr_t *v = row->column[c].value;
				if(v && v->meta_type == AMT_TYPE)
					warn_default_left_out(arg, v, v, 0);
			}
		}
	}
}

/*
 * A specialization is named after the actual parameter which has a governor
 * (ItemIEs). When another one has that name already - one set given to two
 * parameterized types - both cannot be C types: the later one keeps the name
 * made from its parameterized type, as for a type parameter. So also when
 * one of two parameterized types with that set is no constructed type
 * (KeyG{CL:Set} ::= CL.&id({Set}) beside a parameterized SEQUENCE): its
 * instance is a C type of that name too.
 */
struct specialization_name {
	const asn1p_expr_t *clone;
	const asn1p_expr_t *type;   /* the parameterized type */
};

static int
same_c_name(const asn1p_expr_t *a, const asn1p_expr_t *b) {
	char *name = strdup(asn1c_make_identifier(AMI_USE_PREFIX,
		(asn1p_expr_t *)(uintptr_t)a, (char *)0));
	int same = name && !strcmp(name, asn1c_make_identifier(AMI_USE_PREFIX,
		(asn1p_expr_t *)(uintptr_t)b, (char *)0));
	free(name);
	return same;
}

/*
 * Whether the name of an assignment which is a type of its own is that of the
 * specialization too: "P{V}" where V is a type, or a value set which is one
 * (X.680 16.8). Other modules' types get apart with -fcompound-names.
 */
static int
name_of_a_type(asn1p_t *asn, const asn1p_expr_t *clone,
	       const asn1p_module_t *home, enum asn1c_flags flags) {
	asn1p_module_t *mod;
	asn1p_expr_t *expr;

	TQ_FOR(mod, &(asn->modules), mod_next) {
		if(mod != home && (flags & A1C_COMPOUND_NAMES))
			continue;
		TQ_FOR(expr, &(mod->members), next) {
			if((expr->meta_type == AMT_TYPE
			    || expr->meta_type == AMT_TYPEREF)
			   && !expr->lhs_params
			   && !(expr->_mark & TM_STD_UNUSED)
			   && !strcmp(expr->Identifier, clone->Identifier)
			   && same_c_name(expr, clone))
				return 1;
		}
	}
	return 0;
}

static int
unique_specialization_names(asn1p_t *asn, enum asn1c_flags flags) {
	asn1p_module_t *mod;
	asn1p_expr_t *expr;
	struct specialization_name *named = 0;
	size_t count = 0, size = 0, k;
	int i;

	TQ_FOR(mod, &(asn->modules), mod_next) {
		TQ_FOR(expr, &(mod->members), next) {
			if(!expr->lhs_params || (expr->_mark & TM_STD_UNUSED))
				continue;
			for(i = 0; i < expr->specializations.pspecs_count; i++) {
				asn1p_expr_t *c =
					expr->specializations.pspec[i].my_clone;
				int constr = !!(c->expr_type & ASN_CONSTR_MASK);
				/* a parameterized object, set or value
				 * makes no C type */
				if((!constr && expr->meta_type != AMT_TYPE
				    && expr->meta_type != AMT_TYPEREF)
				   || !strcmp(c->Identifier, expr->Identifier))
					continue;
				for(k = 0; k < count; k++) {
					const struct specialization_name *n =
						&named[k];
					if(strcmp(n->clone->Identifier,
						  c->Identifier))
						continue;
					if(constr && (n->clone->expr_type
						      & ASN_CONSTR_MASK))
						break;
					/* with another module name in front, or
					 * a number after it, the names differ */
					if(n->type != expr
					   && same_c_name(n->clone, c))
						break;
				}
				if(k < count
				   || name_of_a_type(asn, c, mod, flags)) {
					free(c->Identifier);
					c->Identifier = strdup(expr->Identifier);
					if(!c->Identifier) goto failed;
					c->_lineno = expr->_lineno;
					continue;
				}
				if(count == size) {
					struct specialization_name *n;
					size = size ? 2 * size : 16;
					n = realloc(named, size * sizeof(*named));
					if(!n) goto failed;
					named = n;
				}
				named[count].clone = c;
				named[count].type = expr;
				count++;
			}
		}
	}
	free(named);
	return 0;
failed:
	free(named);
	return -1;
}

int
asn1_compile(asn1p_t *asn, const char *datadir, const char *destdir, enum asn1c_flags flags,
		int argc, int optc, char **argv) {
	arg_t arg_s;
	arg_t *arg = &arg_s;
	asn1p_module_t *mod;
	int clashed = 0;
	int ret;

	c_name_clash_finder_init();

	/*
	 * Initialize target language.
	 */
	ret = asn1c_with_language(ASN1C_LANGUAGE_C);
	assert(ret == 0);

	memset(arg, 0, sizeof(*arg));
	arg->default_cb = asn1c_compile_expr;
	arg->logger_cb = default_logger_cb;
	arg->flags = flags;
	arg->asn = asn;

	asn1f_mark_unused_standard_types(asn);
	class_field_instance_names(asn);
	if(unique_specialization_names(asn, flags)) return -1;
	asn1c_open_types_of_defined_types(asn, flags);
	rename_skeleton_clashes(arg);

	TQ_FOR(mod, &(asn->modules), mod_next) {
		asn1p_expr_t *expr;
		TQ_FOR(expr, &(mod->members), next) {
			if(expr->_mark & TM_STD_UNUSED) continue;
			asn1c_prepare_contents(arg, expr, 1);
		}
	}

	TQ_FOR(mod, &(asn->modules), mod_next) {
		TQ_FOR(arg->expr, &(mod->members), next) {
			if(arg->expr->_mark & TM_STD_UNUSED) continue;
			if(asn1f_is_class_assignment(arg->expr)) continue;
			arg->ns = asn1_namespace_new_from_module(mod, 0);
			ret = time_types_scan(arg, arg->expr);
			if(!ret)
				ret = unsupported_types_scan(arg, arg->expr,
						arg->expr->Identifier,
						arg->expr->_lineno);
			asn1_namespace_free(arg->ns);
			arg->ns = 0;
			if(ret) return ret;
		}
	}

	TQ_FOR(mod, &(asn->modules), mod_next) {
		asn1p_expr_t *expr;
		arg->ns = asn1_namespace_new_from_module(mod, 0);
		TQ_FOR(expr, &(mod->members), next) {
			if((expr->_mark & TM_STD_UNUSED) || expr->lhs_params)
				continue;
			if(expr->meta_type == AMT_OBJECTCLASS
			   || expr->meta_type == AMT_VALUESET) {
				arg->expr = expr;
				warn_default_left_out(arg, expr, expr, 0);
			}
		}
		asn1_namespace_free(arg->ns);
		arg->ns = 0;
	}

	/* The bases that inner type constraints give REAL components */
	for(int pass = 0; pass < 2; pass++)
	TQ_FOR(mod, &(asn->modules), mod_next) {
		TQ_FOR(arg->expr, &(mod->members), next) {
			if(arg->expr->_mark & TM_STD_UNUSED) continue;
			if(asn1f_is_class_assignment(arg->expr)) continue;
			arg->ns = asn1_namespace_new_from_module(mod, 0);
			asn1c_mark_outer_real_base(arg, arg->expr, pass);
			asn1_namespace_free(arg->ns);
			arg->ns = 0;
		}
	}

	/*
	 * Compile each individual top level structure.
	 */
	TQ_FOR(mod, &(asn->modules), mod_next) {
		TQ_FOR(arg->expr, &(mod->members), next) {
			if(arg->expr->_mark & TM_STD_UNUSED) continue;
			if(asn1f_is_class_assignment(arg->expr)) continue;
			arg->ns = asn1_namespace_new_from_module(mod, 0);

			compiler_streams_t *cs = NULL;

			if(asn1c_attach_streams(arg->expr)) {
				FATAL("Cannot allocate output streams for \"%s\" at line %d",
					arg->expr->Identifier, arg->expr->_lineno);
				return -1;
			}

			cs = arg->expr->data;
			cs->target = OT_TYPE_DECLS;
			arg->target = cs;

			ret = asn1c_compile_expr(arg, NULL);
			if(ret) {
				FATAL("Cannot compile \"%s\" (%x:%x) at line %d",
					arg->expr->Identifier,
					arg->expr->expr_type,
					arg->expr->meta_type,
					arg->expr->_lineno);
				return ret;
			}

			asn1_namespace_free(arg->ns);
			arg->ns = 0;
		}
	}

	int clash = c_name_clash(arg);
	if(clash) {
		if(arg->flags & A1C_COMPOUND_NAMES) {
			FATAL("Name clashes encountered even with -fcompound-names flag");
		} else if(clash == 2) {	/* the flag helps with each */
			FATAL("Use \"-fcompound-names\" flag to asn1c to resolve name clashes");
		}
		if(!(arg->flags & A1C_PRINT_COMPILED))
			return -1;
		/*
		 * -P: proceed further for better debugging, then fail
		 * as the run without -P does.
		 */
		clashed = 1;
	}

	asn1c_warn_wide_tags(arg);

	DEBUG("Saving compiled data");

	c_name_clash_finder_destroy();

	/*
	 * Save or print out the compiled result.
	 */
	if(asn1c_save_compiled_output(arg, datadir, destdir, argc, optc, argv))
		return -1;

	TQ_FOR(mod, &(asn->modules), mod_next) {
		TQ_FOR(arg->expr, &(mod->members), next) {
			asn1c_detach_streams(arg->expr);
		}
	}

	return clashed ? -1 : 0;
}

/*
 * Compile specialization i of the parameterized type expr, after the ones
 * made while fixing it: T{T{INTEGER}} holds T{INTEGER}, and the C type of a
 * member must come before its use in the header they share.
 */
static int asn1c_compile_specialization(arg_t *arg, asn1p_expr_t *expr, int i,
										char *done,
										const asn1c_ioc_table_and_objset_t *opt_ioc);

static int
asn1c_compile_spec_deps(arg_t *arg, asn1p_expr_t *expr, asn1p_expr_t *node,
						char *done,
						const asn1c_ioc_table_and_objset_t *opt_ioc,
						int depth) {
	asn1p_expr_t *m;
	int ret;

	if(!node || depth >= 64) return 0;

	if(node->reference) {
		asn1p_expr_t *target = WITH_MODULE_NAMESPACE(
			node->module, expr_ns,
			asn1f_lookup_symbol_ex(arg->asn, expr_ns, node, node->reference));
		if(target && target->spec_index >= 0
		   && target->spec_index < expr->specializations.pspecs_count
		   && expr->specializations.pspec[target->spec_index].my_clone == target
		   && !done[target->spec_index]) {
			ret = asn1c_compile_specialization(
				arg, expr, target->spec_index, done, opt_ioc);
			if(ret) return ret;
		}
		if(target && target->meta_type == AMT_TYPEREF) {
			asn1p_expr_t *term = WITH_MODULE_NAMESPACE(
				target->module, term_ns,
				asn1f_find_terminal_type_ex(arg->asn, term_ns, target));
			if(term && term->spec_index >= 0
			   && term->spec_index < expr->specializations.pspecs_count
			   && expr->specializations.pspec[term->spec_index].my_clone == term
			   && !done[term->spec_index]) {
				ret = asn1c_compile_specialization(
					arg, expr, term->spec_index, done, opt_ioc);
				if(ret) return ret;
			}
		}
	}

	if(node->rhs_pspecs) {
		ret = asn1c_compile_spec_deps(arg, expr, node->rhs_pspecs, done,
									  opt_ioc, depth + 1);
		if(ret) return ret;
	}

	TQ_FOR(m, &(node->members), next) {
		ret = asn1c_compile_spec_deps(arg, expr, m, done, opt_ioc, depth + 1);
		if(ret) return ret;
	}

	return 0;
}

static int
asn1c_compile_specialization(arg_t *arg, asn1p_expr_t *expr, int i,
							 char *done,
							 const asn1c_ioc_table_and_objset_t *opt_ioc) {
	asn1p_expr_t *clone = expr->specializations.pspec[i].my_clone;
	int j, ret;

	if(done[i]) return 0;
	done[i] = 1;
	ret = asn1c_compile_spec_deps(arg, expr, clone, done, opt_ioc, 0);
	if(ret) return ret;
	for(j = 0; j < expr->specializations.pspecs_count; j++) {
		if(!done[j]
		   && expr->specializations.pspec[j].my_clone->spec_parent == clone) {
			ret = asn1c_compile_specialization(arg, expr, j, done, opt_ioc);
			if(ret) return ret;
		}
	}
	done[i] = 2;
	arg->expr = clone;
	arg->target->unit = clone;
	ret = asn1c_compile_expr(arg, opt_ioc);
	arg->target->unit = NULL;
	return ret;
}

static int
asn1c_compile_expr(arg_t *arg, const asn1c_ioc_table_and_objset_t *opt_ioc) {
	asn1p_expr_t *expr = arg->expr;
	int (*type_cb)(arg_t *);
	int ret;

	assert((int)expr->meta_type >= AMT_INVALID);
	assert(expr->meta_type < AMT_EXPR_META_MAX);
	assert((int)expr->expr_type >= A1TC_INVALID);
	assert(expr->expr_type < ASN_EXPR_TYPE_MAX);

	type_cb = asn1_lang_map[expr->meta_type][expr->expr_type].type_cb;
	if(type_cb) {

		DEBUG("Compiling %s at line %d",
			expr->Identifier,
			expr->_lineno);

		if(expr->lhs_params && expr->spec_index == -1) {
			int i;
			ret = 0;
			DEBUG("Parameterized type %s at line %d: %s (%d)",
				expr->Identifier, expr->_lineno,
				expr->specializations.pspecs_count
				? "compiling" : "unused, skipping",
				expr->specializations.pspecs_count);
			char *done = calloc(
				expr->specializations.pspecs_count + 1, 1);
			if(!done) return -1;
			for(i = 0; i<expr->specializations.pspecs_count; i++) {
				ret = asn1c_compile_specialization(arg, expr, i,
												   done, opt_ioc);
				if(ret) break;
			}
			free(done);
			arg->expr = expr;	/* Restore */
		} else {
			ret = type_cb(arg);
		}
	} else {
		ret = -1;
		/*
		 * Even if the target language compiler does not know
		 * how to compile the given expression, we know that
		 * certain expressions need not to be compiled at all.
		 */
		switch(expr->meta_type) {
		case AMT_VALUESET:
			/* X.681 9.7 for the ids of the objects of a set */
			ret = expr->ioc_table
				? asn1c_ioc_check_composite_ids(arg, expr) : 0;
			break;
		case AMT_OBJECT:
		case AMT_OBJECTCLASS:
		case AMT_OBJECTFIELD:
		case AMT_VALUE:
			ret = 0;
			break;
		default:
			break;
		}
	}

	if(ret == -1) {
		FATAL("Cannot compile \"%s\" (%x:%x) at line %d",
			arg->expr->Identifier,
			arg->expr->expr_type,
			arg->expr->meta_type,
			arg->expr->_lineno);
		OUT("#error Cannot compile \"%s\" (%x/%x) at line %d\n",
			arg->expr->Identifier,
			arg->expr->meta_type,
			arg->expr->expr_type,
			arg->expr->_lineno
		);
	}

	return ret;
}

int
asn1c_attach_streams(asn1p_expr_t *expr) {
	compiler_streams_t *cs;
	int i;

	if(expr->data)
		return 0;	/* Already attached? */

	expr->data = calloc(1, sizeof(compiler_streams_t));
	if(expr->data == NULL)
		return -1;

	cs = expr->data;
	for(i = 0; i < OT_MAX; i++) {
		TQ_INIT(&(cs->destination[i].chunks));
	}

	return 0;
}

int
asn1c_detach_streams(asn1p_expr_t *expr) {
	compiler_streams_t *cs;
	out_chunk_t *m;
	int i;

	if(!expr->data)
		return 0;	/* Already detached? */

	cs = expr->data;
	asn1c_ioc_free(cs);
	if(cs->memb_names) genhash_destroy(cs->memb_names);
	for(i = 0; i < OT_MAX; i++) {
		while((m = TQ_REMOVE(&(cs->destination[i].chunks), next))) {
			free(m->buf);
			free(m);
		}
	}
	free(expr->data);
	expr->data = (void *)NULL;

	return 0;
}

static void
default_logger_cb(int _severity, const char *fmt, ...) {
	va_list ap;
	char *pfx = "";

	switch(_severity) {
	case -1: pfx = "DEBUG: "; break;
	case 0: pfx = "WARNING: "; break;
	case 1: pfx = "FATAL: "; break;
	}

	fprintf(stderr, "%s", pfx);
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	fprintf(stderr, "\n");
}

static void
asn1c_debug_expr_naming(arg_t *arg) {
    asn1p_expr_t *expr = arg->expr;

    printf("%s: ", expr->Identifier);
    printf("%s\n", c_names_format(c_name(arg)));

    printf("\n");

}

void
asn1c_debug_type_naming(asn1p_t *asn, enum asn1c_flags flags,
                        char **asn_type_names) {
    arg_t arg_s;
    arg_t *arg = &arg_s;
	asn1p_module_t *mod;

    memset(arg, 0, sizeof(*arg));
	arg->logger_cb = default_logger_cb;
	arg->flags = flags;
	arg->asn = asn;

	c_name_clash_finder_init();

	/*
	 * Compile each individual top level structure.
	 */
	TQ_FOR(mod, &(asn->modules), mod_next) {
        int namespace_shown = 0;
		TQ_FOR(arg->expr, &(mod->members), next) {
			arg->ns = asn1_namespace_new_from_module(mod, 0);

            for(char **t = asn_type_names; *t; t++) {
                if(strcmp(*t, arg->expr->Identifier) == 0) {
                    if(!namespace_shown) {
                        namespace_shown = 1;
                        printf("Namespace %s\n",
                               asn1_namespace_string(arg->ns));
                    }
                    asn1c_debug_expr_naming(arg);
                }
            }

            asn1_namespace_free(arg->ns);
			arg->ns = 0;
		}
	}

	c_name_clash_finder_destroy();
}

