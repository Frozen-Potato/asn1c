#include "asn1fix_internal.h"
#include "asn1fix_pattern.h"
#include "asn1fix_constraint.h"
#include "asn1fix_crange.h"
#include "asn1fix_cws.h"
#include "asn1fix_export.h"
#include <math.h>	/* frexp() */

static void _remove_extensions(arg_t *arg, asn1p_constraint_t *ct, int flast);
static int constraint_type_resolve(arg_t *arg, asn1p_constraint_t *ct,
                                   asn1p_expr_type_e etype,
                                   enum asn1p_constraint_type_e effective);
static int constraint_object_resolve(arg_t *arg, asn1p_value_t *value);
static int constraint_real_bound(arg_t *arg, asn1p_value_t *value, int lineno);
static int constraint_value_resolve(arg_t *arg, asn1p_value_t **value, enum asn1p_constraint_type_e real_ctype);

/* Opaque values keep their whitespace and comments for -E. */
static const uint8_t *
oid_skip_space(const uint8_t *p, const uint8_t *end) {
	while(p < end) {
		if(isspace(*p)) {
			++p;
		} else if(end - p > 1 && p[0] == '-' && p[1] == '-') {
			p += 2;
			while(p < end && *p != '\n' && *p != '\r') {
				if(end - p > 1 && p[0] == '-' && p[1] == '-') {
					p += 2;
					break;
				}
				++p;
			}
		} else if(end - p > 1 && p[0] == '/' && p[1] == '*') {
			unsigned int depth = 1;
			p += 2;
			while(depth && end - p > 1) {
				if(p[0] == '/' && p[1] == '*') {
					++depth;
					p += 2;
				} else if(p[0] == '*' && p[1] == '/') {
					--depth;
					p += 2;
				} else {
					++p;
				}
			}
			if(depth) return NULL;
		} else {
			break;
		}
	}
	return p;
}

static const uint8_t *
oid_word_end(const uint8_t *p, const uint8_t *end) {
	while(p < end && (isalnum(*p)
	       || (*p == '-' && end - p > 1 && isalnum(p[1]))))
		++p;
	return p;
}

/* Consume a NumberForm, NameForm or DefinedValue (X.680 32.3). */
static const uint8_t *
oid_component(const uint8_t *p, const uint8_t *end, int *can_have_number) {
	*can_have_number = 0;
	if(p == end) return NULL;
	if(isdigit(*p)) {
		do { ++p; } while(p < end && isdigit(*p));
		return p;
	}
	if(islower(*p)) {
		*can_have_number = 1;
		return oid_word_end(p, end);
	}
	if(!isupper(*p)) return NULL;

	p = oid_skip_space(oid_word_end(p, end), end);
	if(!p || p == end || *p != '.') return NULL;
	p = oid_skip_space(p + 1, end);
	if(!p || p == end || !islower(*p)) return NULL;
	return oid_word_end(p, end);
}

static asn1p_expr_t *
oid_lookup_arc(arg_t *arg, const uint8_t *start, const uint8_t *end) {
	asn1p_ref_t *ref = asn1p_ref_new(arg->expr->_lineno, arg->mod);
	asn1p_expr_t *assignment = NULL;
	int status;

	if(!ref) return NULL;
	if(isupper(*start)) {
		const uint8_t *word = oid_word_end(start, end);
		const uint8_t *dot = oid_skip_space(word, end);
		char *module = strndup((const char *)start, (size_t)(word - start));
		if(!module) goto done;
		status = asn1p_ref_add_component(ref, module, RLT_UNKNOWN);
		free(module);
		if(status) goto done;
		start = oid_skip_space(dot + 1, end);
	}
	{
		char *name = strndup((const char *)start, (size_t)(end - start));
		if(!name) goto done;
		status = asn1p_ref_add_component(ref, name, RLT_lowercase);
		free(name);
		if(!status) assignment = asn1f_lookup_symbol(arg, NULL, ref);
	}
done:
	asn1p_ref_free(ref);
	return assignment;
}

static int
oid_arc_equals(const uint8_t *p, const uint8_t *end, const char *name) {
	size_t length = (size_t)(end - p);
	return length == strlen(name) && !memcmp(p, name, length);
}

static int
oid_named_root(const uint8_t *p, const uint8_t *end) {
	return (int)asn1p_oid_registered_arc(0, 0, 0, (const char *)p,
					     (size_t)(end - p));
}

static int
oid_is_dummy_param(arg_t *arg, const uint8_t *p, const uint8_t *end) {
	asn1p_expr_t *cur = arg->expr;
	while(cur) {
		if(cur->lhs_params) {
			int i;
			for(i = 0; i < cur->lhs_params->params_count; i++) {
				const char *a = cur->lhs_params->params[i].argument;
				if(a && oid_arc_equals(p, end, a))
					return 1;
			}
		}
		cur = cur->parent_expr;
	}
	return 0;
}

static int
oid_has_cycle(arg_t *arg, asn1p_expr_t *assignment,
              const asn1p_expr_t **visiting, int depth) {
	int i;
	for(i = 0; i < depth; i++) {
		if(visiting[i] == assignment) return 1;
	}
	if(depth >= 64 || !assignment || assignment->meta_type != AMT_VALUE
	   || !assignment->value)
		return 0;
	visiting[depth] = assignment;
	if(assignment->value->type == ATV_REFERENCED) {
		asn1p_expr_t *next = asn1f_lookup_symbol(
			arg, NULL, assignment->value->value.reference);
		return oid_has_cycle(arg, next, visiting, depth + 1);
	}
	if(assignment->value->type == ATV_UNPARSED
	   && assignment->value->value.string.buf
	   && assignment->value->value.string.size >= 3
	   && assignment->value->value.string.buf[0] == '{') {
		const uint8_t *p = assignment->value->value.string.buf;
		const uint8_t *end = p + assignment->value->value.string.size - 1;
		p = oid_skip_space(p + 1, end);
		while(p && p < end) {
			int can_have_number = 0, number_form = 0;
			const uint8_t *arc = p;
			const uint8_t *next = oid_component(p, end, &can_have_number);
			if(!next) break;
			p = oid_skip_space(next, end);
			if(p && p < end && can_have_number && *p == '(') {
				arc = oid_skip_space(p + 1, end);
				if(!arc) break;
				next = oid_component(arc, end, &can_have_number);
				if(!next) break;
				p = oid_skip_space(next, end);
				if(!p || p == end || *p != ')') break;
				p = oid_skip_space(p + 1, end);
				number_form = 1;
			}
			if(!number_form && !isdigit(*arc)) {
				asn1p_expr_t *sym = WITH_MODULE(
					assignment->module,
					oid_lookup_arc(arg, arc, next));
				if(sym && oid_has_cycle(arg, sym, visiting, depth + 1))
					return 1;
			}
		}
	}
	return 0;
}

static int
oid_check_arc(arg_t *arg, int lineno, const char *who_prefix,
              const char *label, asn1p_expr_type_e gov_type,
              const uint8_t *p, const uint8_t *end, int number_form,
              unsigned int *position, int *root, int *rec,
              const asn1p_expr_t **visiting, int depth) {
	asn1p_expr_t *assignment, *type = NULL;
	const char *reason;
	int name_size = (int)(end - p);
	int is_roid = (gov_type == ASN_BASIC_RELATIVE_OID);
	int i;

	if(isdigit(*p)) {
		if(!is_roid && !*position && end - p == 1) *root = *p - '0';
		if(!is_roid && *position == 1 && *root == 0 && end - p == 1 && *p == '0')
			*rec = 1;
		return 1;
	}
	if(!is_roid && !number_form && !*position
	   && (*root = oid_named_root(p, end)) >= 0)
		return 1;
	if(!is_roid && !number_form && *root >= 0
	   && (*position == 1 || (*position == 2 && *rec))
	   && asn1p_oid_registered_arc(*position, *root, 0, (const char *)p,
				       (size_t)(end - p)) >= 0) {
		if(*position == 1 && oid_arc_equals(p, end, "recommendation"))
			*rec = 1;
		return 1;
	}

	assignment = oid_lookup_arc(arg, p, end);
	if(!assignment && oid_is_dummy_param(arg, p, end))
		return 1;
	if(!is_roid && !assignment && !number_form && *position && islower(*p)) {
		WARNING("%s%s at line %d: %s `%.*s` is not a known "
		        "value or registered name (X.680 32.7)",
		        who_prefix,
		        arg->expr->Identifier ? arg->expr->Identifier : "?",
		        lineno, label, name_size, (const char *)p);
		return 1;
	}
	for(i = 0; assignment && i < depth; i++) {
		if(visiting[i] == assignment) {
			FATAL("%s%s at line %d: %s `%.*s` refers to itself "
			      "cyclically (X.680 %s)",
			      who_prefix,
			      arg->expr->Identifier ? arg->expr->Identifier : "?",
			      lineno, label, name_size, (const char *)p,
			      is_roid ? "33.3" : "32.3");
			return -1;
		}
	}
	if(assignment && assignment->meta_type == AMT_VALUE
	   && !assignment->value)
		return 1;
	if(assignment && assignment->meta_type == AMT_VALUE && assignment->value)
		type = asn1f_find_terminal_type(arg, assignment);
	if(type && type->expr_type == ASN_BASIC_INTEGER) {
		asn1p_expr_t *value = asn1f_find_terminal_value(arg, assignment);
		if(value && value->value && value->value->type == ATV_INTEGER
		   && value->value->value.v_integer >= 0) {
			if(!is_roid && !*position && value->value->value.v_integer <= 2)
				*root = (int)value->value->value.v_integer;
			return 1;
		}
		reason = "requires a non-negative INTEGER value (X.680 32.4)";
	} else if(!is_roid && !number_form && !*position && type
	          && type->expr_type == ASN_BASIC_OBJECT_IDENTIFIER) {
		const asn1p_expr_t *vcopy[65];
		int vlen = depth < 64 ? depth : 64;
		if(vlen > 0) memcpy(vcopy, visiting, vlen * sizeof(*vcopy));
		if(oid_has_cycle(arg, assignment, vcopy, vlen)) {
			FATAL("%s%s at line %d: %s `%.*s` refers to itself "
			      "cyclically (X.680 32.3)",
			      who_prefix,
			      arg->expr->Identifier ? arg->expr->Identifier : "?",
			      lineno, label, name_size, (const char *)p);
			return -1;
		}
		/* The prefix already supplies at least two arcs. */
		*position = 1;
		return 1;
	} else if(!number_form
	          && (is_roid || *position >= 2)
	          && type && type->expr_type == ASN_BASIC_RELATIVE_OID) {
		if(is_roid) {
			const asn1p_expr_t *vcopy[65];
			int vlen = depth < 64 ? depth : 64;
			if(vlen > 0) memcpy(vcopy, visiting, vlen * sizeof(*vcopy));
			if(oid_has_cycle(arg, assignment, vcopy, vlen)) {
				FATAL("%s%s at line %d: %s `%.*s` refers to itself "
				      "cyclically (X.680 33.3)",
				      who_prefix,
				      arg->expr->Identifier ? arg->expr->Identifier : "?",
				      lineno, label, name_size, (const char *)p);
				return -1;
			}
		}
		return 1;
	} else if(number_form) {
		reason = "requires a non-negative INTEGER value (X.680 32.4)";
	} else if(is_roid) {
		reason = "requires a non-negative INTEGER or RELATIVE-OID value "
		         "(X.680 33.3-33.5)";
	} else if(!*position) {
		reason = "requires a root name, number or OBJECT IDENTIFIER value "
		         "(X.680 32.3-32.5)";
	} else {
		reason = "requires an INTEGER or an applicable RELATIVE-OID value "
		         "(X.680 32.4, 32.6)";
	}
	FATAL("%s%s at line %d: %s `%.*s` %s",
	      who_prefix,
	      arg->expr->Identifier ? arg->expr->Identifier : "?",
	      lineno, label, name_size, (const char *)p, reason);
	return -1;
}

/* Parse the opaque notation without normalizing its source text. */
static int
oid_brace_notation_ex(arg_t *arg, int lineno, const char *who_prefix,
                      const asn1p_value_t *value,
                      const char *label, asn1p_expr_type_e gov_type,
                      const asn1p_expr_t **visiting, int depth) {
	const uint8_t *p = value->value.string.buf;
	const uint8_t *end;
	unsigned int position = 0;
	int root = -1;
	int rec = 0;

	if(!p || value->value.string.size < 3 || *p != '{') return 0;
	end = p + value->value.string.size - 1;
	if(*end != '}') return 0;
	p = oid_skip_space(p + 1, end);
	while(p && p < end) {
		int can_have_number, number_form = 0;
		const uint8_t *arc = p;
		const uint8_t *next = oid_component(p, end, &can_have_number);
		if(!next || (next < end && isalnum(*next))) return 0;
		p = oid_skip_space(next, end);
		if(p && p < end && can_have_number && *p == '(') {
			arc = oid_skip_space(p + 1, end);
			if(!arc) return 0;
			next = oid_component(arc, end, &can_have_number);
			if(!next) return 0;
			p = oid_skip_space(next, end);
			if(!p || p == end || *p != ')') return 0;
			p = oid_skip_space(p + 1, end);
			number_form = 1;
		}
		if(oid_check_arc(arg, lineno, who_prefix, label, gov_type,
		                 arc, next, number_form, &position, &root, &rec,
		                 visiting, depth) < 0)
			return -1;
		position++;
	}
	return p && position;
}

static int
oid_brace_notation(arg_t *arg, const asn1p_constraint_t *ct,
                   const asn1p_value_t *value) {
	const asn1p_expr_t *visiting[64];
	visiting[0] = arg->expr;
	return oid_brace_notation_ex(arg, ct->_lineno, "", value,
	                             "ENCODED BY arc",
	                             ASN_BASIC_OBJECT_IDENTIFIER, visiting, 1);
}

static int
check_oid_value_kind(arg_t *arg, const asn1p_value_t *value, int lineno,
                     const char *who_prefix, asn1p_expr_type_e gov_type) {
	const asn1p_expr_t *visiting[64];
	int ret;
	if(!value || value->type != ATV_UNPARSED)
		return 0;
	visiting[0] = arg->expr;
	ret = oid_brace_notation_ex(
		arg, lineno, who_prefix ? who_prefix : "", value,
		gov_type == ASN_BASIC_RELATIVE_OID
			? "RELATIVE-OID arc" : "OBJECT IDENTIFIER arc",
		gov_type, visiting, 1);
	return ret < 0 ? -1 : 0;
}

int
asn1f_check_oid_value_who(arg_t *arg, const asn1p_value_t *value,
                          int lineno, const char *who_prefix) {
	return check_oid_value_kind(arg, value, lineno, who_prefix,
	                            ASN_BASIC_OBJECT_IDENTIFIER);
}

int
asn1f_check_oid_value(arg_t *arg, const asn1p_value_t *value, int lineno) {
	return asn1f_check_oid_value_who(arg, value, lineno, "");
}

int
asn1f_check_roid_value_who(arg_t *arg, const asn1p_value_t *value,
                           int lineno, const char *who_prefix) {
	return check_oid_value_kind(arg, value, lineno, who_prefix,
	                            ASN_BASIC_RELATIVE_OID);
}

int
asn1f_check_roid_value(arg_t *arg, const asn1p_value_t *value, int lineno) {
	return asn1f_check_roid_value_who(arg, value, lineno, "");
}

static int
check_oid_constraints_kind(arg_t *arg, const asn1p_constraint_t *ct,
                           asn1p_expr_type_e gov_type) {
	unsigned int i;
	if(!ct) return 0;
	if(ct->type == ACT_EL_VALUE && ct->value
	   && ct->value->type == ATV_UNPARSED) {
		return check_oid_value_kind(arg, ct->value,
			ct->_lineno ? ct->_lineno : arg->expr->_lineno,
			"", gov_type);
	}
	if(ct->type == ACT_CT_WCOMP || ct->type == ACT_CT_WCOMPS)
		return 0;
	for(i = 0; i < ct->el_count; i++) {
		if(check_oid_constraints_kind(arg, ct->elements[i], gov_type))
			return -1;
	}
	return 0;
}

int
asn1f_check_oid_constraints(arg_t *arg, const asn1p_constraint_t *ct) {
	return check_oid_constraints_kind(arg, ct, ASN_BASIC_OBJECT_IDENTIFIER);
}

int
asn1f_check_roid_constraints(arg_t *arg, const asn1p_constraint_t *ct) {
	return check_oid_constraints_kind(arg, ct, ASN_BASIC_RELATIVE_OID);
}

int
asn1f_check_module_oid(arg_t *arg) {
	const asn1p_oid_t *oid = arg->mod->module_oid;
	int root = -1;
	int rec = 0;
	int i;

	if(!oid) return 0;
	if(oid->arcs_count == 0) {
		FATAL("Module %s has an empty DefinitiveIdentifier {} "
		      "(X.680 13.1)",
		      arg->mod->ModuleName ? arg->mod->ModuleName : "?");
		return -1;
	}
	for(i = 0; i < oid->arcs_count; i++) {
		const asn1p_oid_arc_t *arc = &oid->arcs[i];
		const char *name = arc->name;
		if(arc->number >= 0) {
			if(i == 0) root = (int)arc->number;
			if(i == 1 && root == 0 && arc->number == 0) rec = 1;
			continue;
		}
		if(!name) {
			FATAL("Module %s DefinitiveIdentifier arc %d has "
			      "neither name nor number (X.680 13.1)",
			      arg->mod->ModuleName ? arg->mod->ModuleName : "?",
			      i + 1);
			return -1;
		}
		if(i == 0) {
			root = oid_named_root((const uint8_t *)name,
					      (const uint8_t *)name + strlen(name));
			if(root < 0) {
				FATAL("Module %s DefinitiveIdentifier root `%s` "
				      "is not a registered root name "
				      "(X.680 13.1, 32.7)",
				      arg->mod->ModuleName
					? arg->mod->ModuleName : "?",
				      name);
				return -1;
			}
			continue;
		}
		if(root >= 0 && (i == 1 || (i == 2 && rec))
		   && asn1p_oid_registered_arc(i, root, 0, name,
					       strlen(name)) >= 0) {
			if(i == 1 && strcmp(name, "recommendation") == 0)
				rec = 1;
			continue;
		}
		WARNING("Module %s DefinitiveIdentifier arc `%s` is not a "
		        "known registered name (X.680 13.1, 32.7)",
		        arg->mod->ModuleName ? arg->mod->ModuleName : "?",
		        name);
	}
	return 0;
}

/*
 * The modules which IMPORTS clauses denote by a DefinedValue or with a
 * SelectionOption (X.680 13.9, 13.16 f). The arcs of an identifier:
 */
typedef struct {
	asn1c_integer_t arc[64];
	int count;
} import_oid_t;

/* The number of an arc given by its name alone (X.660 roots), else -1 */
static asn1c_integer_t
import_arc_number(const import_oid_t *oid, const uint8_t *p, const uint8_t *end) {
	if(oid->count > 2) return -1;
	return asn1p_oid_registered_arc((size_t)oid->count,
		oid->count > 0 ? (unsigned long long)oid->arc[0] : 0,
		oid->count > 1 ? (unsigned long long)oid->arc[1] : 0,
		(const char *)p, (size_t)(end - p));
}

static int
import_oid_add(import_oid_t *oid, asn1c_integer_t arc) {
	if(arc < 0 || oid->count == (int)(sizeof(oid->arc) / sizeof(oid->arc[0])))
		return -1;
	oid->arc[oid->count++] = arc;
	return 0;
}

static int import_value_arcs(asn1p_t *asn, asn1p_module_t *mod,
	const asn1p_value_t *value, import_oid_t *oid, int depth);

/*
 * The value `name` of the module, or of the module it is imported from
 * (rules a and b of X.680 13.9)
 */
static asn1p_expr_t *
import_value(asn1p_t *asn, asn1p_module_t *mod, const char *name) {
	asn1p_expr_t *tc;
	asn1p_xports_t *xp;
	asn1p_module_t *from;

	TQ_FOR(tc, &mod->members, next) {
		if(tc->meta_type == AMT_VALUE && tc->Identifier
		   && !strcmp(tc->Identifier, name))
			return tc;
	}
	TQ_FOR(xp, &mod->imports, xp_next) {
		if(xp->identifier.value) continue;
		TQ_FOR(tc, &xp->xp_members, next) {
			if(!strcmp(tc->Identifier, name)) break;
		}
		if(!tc) continue;
		TQ_FOR(from, &asn->modules, mod_next) {
			if(xp->identifier.oid
			   ? !from->module_oid || asn1p_oid_compare(
				xp->identifier.oid, from->module_oid)
			   : strcmp(xp->fromModuleName, from->ModuleName))
				continue;
			TQ_FOR(tc, &from->members, next) {
				if(tc->meta_type == AMT_VALUE && tc->Identifier
				   && !strcmp(tc->Identifier, name))
					return tc;
			}
		}
	}
	return NULL;
}

/* Append the value of the reference, "name" or "Module.name" */
static int
import_ref_arcs(asn1p_t *asn, asn1p_module_t *mod, const char *modname,
		const char *name, import_oid_t *oid, int depth) {
	asn1p_expr_t *v;

	if(modname) {
		TQ_FOR(mod, &asn->modules, mod_next) {
			if(!strcmp(mod->ModuleName, modname)) break;
		}
		if(!mod) return -1;
	}
	v = import_value(asn, mod, name);
	if(!v || !v->value || depth > 16) return -1;
	return import_value_arcs(asn, v->module, v->value, oid, depth + 1);
}

/* Append the arcs of a value of the module; -1 if they are not known */
static int
import_value_arcs(asn1p_t *asn, asn1p_module_t *mod,
		const asn1p_value_t *value, import_oid_t *oid, int depth) {
	const uint8_t *p, *end;

	if(value->type == ATV_INTEGER)
		return import_oid_add(oid, value->value.v_integer);
	if(value->type == ATV_REFERENCED) {
		const asn1p_ref_t *ref = value->value.reference;
		/* a parameterized value is not instantiated here */
		if(value->pspecs) return -1;
		if(ref->comp_count < 1 || ref->comp_count > 2) return -1;
		return import_ref_arcs(asn, mod,
			ref->comp_count == 2 ? ref->components[0].name : NULL,
			ref->components[ref->comp_count - 1].name, oid, depth);
	}
	if(value->type != ATV_UNPARSED || value->value.string.size < 2)
		return -1;
	p = value->value.string.buf;
	end = p + value->value.string.size - 1;
	if(*p != '{' || *end != '}') return -1;
	p = oid_skip_space(p + 1, end);
	while(p && p < end) {
		int can_have_number;
		const uint8_t *arc = p;
		const uint8_t *next = oid_component(p, end, &can_have_number);
		if(!next) return -1;
		p = oid_skip_space(next, end);
		if(p && p < end && can_have_number && *p == '(') {
			arc = oid_skip_space(p + 1, end);
			if(!arc) return -1;
			next = oid_component(arc, end, &can_have_number);
			if(!next) return -1;
			p = oid_skip_space(next, end);
			if(!p || p == end || *p != ')') return -1;
			p = oid_skip_space(p + 1, end);
		}
		if(isdigit(*arc)) {
			asn1c_integer_t n = 0;
			for(; arc < next; arc++) {
				if(n > 0xffffffffL) return -1;
				n = n * 10 + (*arc - '0');
			}
			if(import_oid_add(oid, n)) return -1;
		} else {
			asn1c_integer_t n = import_arc_number(oid, arc, next);
			const uint8_t *dot = memchr(arc, '.', (size_t)(next - arc));
			const uint8_t *start = dot ? dot + 1 : arc;
			char *name, *modname;
			int ret;
			if(n >= 0) {
				if(import_oid_add(oid, n)) return -1;
				continue;
			}
			start = oid_skip_space(start, next);
			if(!start) return -1;
			name = strndup((const char *)start, (size_t)(next - start));
			modname = dot ? strndup((const char *)arc, (size_t)
				(oid_word_end(arc, dot) - arc)) : NULL;
			ret = name ? import_ref_arcs(asn, mod, modname, name,
				oid, depth) : -1;
			free(name);
			free(modname);
			if(ret) return -1;
		}
	}
	return p ? 0 : -1;
}

/* The arcs of an identifier written as numbers and names */
static int
import_literal_arcs(const asn1p_oid_t *literal, import_oid_t *oid) {
	int i;

	oid->count = 0;
	for(i = 0; i < literal->arcs_count; i++) {
		asn1c_integer_t n = literal->arcs[i].number;
		const char *name = literal->arcs[i].name;
		if(n < 0 && name)
			n = import_arc_number(oid, (const uint8_t *)name,
				(const uint8_t *)name + strlen(name));
		if(import_oid_add(oid, n)) return -1;
	}
	return 0;
}

/* <0, 0, >0: the longer identifier is the larger one (13.16 f ii) */
static int
import_oid_order(const import_oid_t *a, const import_oid_t *b) {
	int i;
	for(i = 0; i < a->count && i < b->count; i++)
		if(a->arc[i] != b->arc[i]) return a->arc[i] < b->arc[i] ? -1 : 1;
	return a->count - b->count;
}

/* Does the module identifier `has` meet the clause which names `want`? */
static int
import_oid_meets(const import_oid_t *has, const import_oid_t *want,
		enum asn1p_selection selection) {
	int fixed = want->count;
	int i;

	if(selection == XPS_SUCCESSORS) {
		/* the last arc may be incremented */
		if(has->count != want->count || !fixed) return 0;
		fixed--;
		if(has->arc[fixed] < want->arc[fixed]) return 0;
	} else if(selection == XPS_DESCENDANTS) {
		if(has->count < want->count) return 0;
	} else if(has->count != want->count) {
		return 0;
	}
	for(i = 0; i < fixed; i++)
		if(has->arc[i] != want->arc[i]) return 0;
	return 1;
}

static asn1p_oid_t *
import_oid_new(const import_oid_t *arcs) {
	asn1p_oid_t *oid = asn1p_oid_new();
	int i;

	for(i = 0; oid && i < arcs->count; i++) {
		asn1p_oid_arc_t arc;
		arc.name = NULL;
		arc.number = arcs->arc[i];
		if(asn1p_oid_add_arc(oid, &arc)) {
			asn1p_oid_free(oid);
			oid = NULL;
		}
	}
	return oid;
}

static asn1p_oid_t *
import_oid_copy(const asn1p_oid_t *from) {
	asn1p_oid_t *oid = asn1p_oid_new();
	int i;

	for(i = 0; oid && i < from->arcs_count; i++) {
		if(asn1p_oid_add_arc(oid, &from->arcs[i])) {
			asn1p_oid_free(oid);
			oid = NULL;
		}
	}
	return oid;
}

/*
 * Put into each such clause the identifier of the module it denotes, which
 * the lookups compare. If no module meets it, the identifier stays and the
 * lookup says so. A DefinedValue which cannot be evaluated leaves the module
 * to be found by its name.
 */
void
asn1f_resolve_imports(arg_t *arg) {
	asn1p_module_t *mod, *other;
	asn1p_xports_t *xp;
	int pass;

	/* the clauses without a DefinedValue first: the value may be imported
	 * by one of them (X.680 13.9 b) */
	for(pass = 0; pass < 2; pass++)
	TQ_FOR(mod, &arg->asn->modules, mod_next) {
		TQ_FOR(xp, &mod->imports, xp_next) {
			import_oid_t want, has, best;
			asn1p_module_t *found = NULL;
			asn1p_oid_t *oid;

			if(xp->identifier.replaced
			   || (xp->identifier.value == NULL) == pass
			   || (!xp->identifier.value
			       && xp->selection == XPS_NONE))
				continue;
			want.count = 0;
			if(xp->identifier.value
			   ? import_value_arcs(arg->asn, mod,
				xp->identifier.value, &want, 0)
			   : import_literal_arcs(xp->identifier.oid, &want)) {
				if(xp->identifier.value && arg->eh)
					arg->eh(0, "Module %s: the value which "
						"identifies %s in IMPORTS is not "
						"known; the module is found by "
						"its name", mod->ModuleName,
						xp->fromModuleName);
				continue;
			}
			TQ_FOR(other, &arg->asn->modules, mod_next) {
				if(other == mod || !other->module_oid
				   || import_literal_arcs(other->module_oid, &has)
				   || !import_oid_meets(&has, &want,
						xp->selection))
					continue;
				if(found && import_oid_order(&has, &best) <= 0)
					continue;
				found = other;
				best = has;
			}
			if(found) oid = import_oid_copy(found->module_oid);
			else if(xp->identifier.value) oid = import_oid_new(&want);
			else continue;
			if(!oid) continue;
			xp->identifier.written = xp->identifier.oid;
			xp->identifier.oid = oid;
			xp->identifier.replaced = 1;
		}
	}
}

static int
constraint_encoding_is_oid(arg_t *arg, const asn1p_constraint_t *ct) {
	const asn1p_value_t *value = ct->encoding;
	asn1p_ref_t *ref;
	asn1p_expr_t *assignment;
	asn1p_expr_t *type;

	if(value->type == ATV_UNPARSED)
		return oid_brace_notation(arg, ct, value);
	if(value->type != ATV_REFERENCED)
		return 0;

	ref = value->value.reference;
	assignment = asn1f_lookup_symbol(arg, NULL, ref);
	if(!assignment && ref->module && ref->module != arg->mod) {
		assignment = WITH_MODULE(ref->module,
			asn1f_lookup_symbol(arg, NULL, ref));
	}
	if(!assignment || assignment->meta_type != AMT_VALUE || !assignment->value)
		return 0;
	type = asn1f_find_terminal_type(arg, assignment);
	if(!type || type->expr_type != ASN_BASIC_OBJECT_IDENTIFIER) return 0;
	assignment = asn1f_find_terminal_value(arg, assignment);
	if(!assignment || !assignment->value || assignment->value->type != ATV_UNPARSED)
		return 0;
	return WITH_MODULE(assignment->module,
		oid_brace_notation(arg, ct, assignment->value));
}

int
asn1constraint_check_named_bit_contents(arg_t *arg, const asn1p_constraint_t *ct) {
	if(!ct) return 0;
	if(ct->type == ACT_CT_CTNG) {
		FATAL("%s at line %d: a BIT STRING with a NamedBitList cannot "
		      "have a contents constraint (X.682 11.3)",
		      arg->expr->Identifier ? arg->expr->Identifier : "?",
		      ct->_lineno);
		return -1;
	}
	if(ct->type == ACT_CT_WCOMP || ct->type == ACT_CT_WCOMPS) return 0;
	for(unsigned int i = 0; i < ct->el_count; i++)
		if(asn1constraint_check_named_bit_contents(arg, ct->elements[i])) return -1;
	return 0;
}

/* Contents constraints on the outer type, excluding inner subtyping. */
static int
has_contents(const asn1p_constraint_t *ct) {
	if(!ct || ct->type == ACT_CT_WCOMP || ct->type == ACT_CT_WCOMPS)
		return 0;
	if(ct->type == ACT_CT_CTNG) return 1;
	for(unsigned int i = 0; i < ct->el_count; i++)
		if(has_contents(ct->elements[i])) return 1;
	return 0;
}

static const asn1p_constraint_t *
further_constraint(const asn1p_constraint_t *parent,
                   const asn1p_constraint_t *local) {
	int had_contents = has_contents(parent);
	if(!local || had_contents) return local;
	if(local->type == ACT_CA_SET) {
		for(unsigned int i = 0; i < local->el_count; i++) {
			if(had_contents) return local->elements[i];
			had_contents = has_contents(local->elements[i]);
		}
	}
	return NULL;
}

/* The name of the type or member a constraint is written for. */
static const char *
owner_name(const asn1p_expr_t *expr) {
    while(expr && !expr->Identifier) expr = expr->parent_expr;
    return expr ? expr->Identifier : "the type";
}

/* The types and value sets whose constraints are being pulled up */
static const struct pulling {
	asn1p_expr_t *expr;
	const struct pulling *up;
} *pulling;

static int constraint_pullup(arg_t *arg);

static int
same_operand_value(const asn1p_value_t *a, const asn1p_value_t *b) {
	if(!a || !b) return a == b;
	return !asn1p_value_compare(a, b);
}

/*
 * The same values written the same way.  A contained subtype which is
 * expanded is told by its values, not by the name which gave them.
 */
static int
same_operand(const asn1p_constraint_t *a, const asn1p_constraint_t *b) {
	unsigned i;

	if(a->type != b->type || a->presence != b->presence
	   || a->_table_values != b->_table_values
	   || a->_exception != b->_exception
	   || a->el_count != b->el_count)
		return 0;
	if(!(a->_contained_subtype && b->_contained_subtype && a->el_count)
	   && !same_operand_value(a->containedSubtype, b->containedSubtype))
		return 0;
	if(!same_operand_value(a->value, b->value)
	   || !same_operand_value(a->encoding, b->encoding)
	   || !same_operand_value(a->range_start, b->range_start)
	   || !same_operand_value(a->range_stop, b->range_stop))
		return 0;
	for(i = 0; i < a->el_count; i++)
		if(!same_operand(a->elements[i], b->elements[i]))
			return 0;
	return 1;
}

/* A value or range written in the constraint itself, not by a name */
static int
plain_leaf(const asn1p_constraint_t *ct) {
	const asn1p_value_t *v[3] = { ct->value, ct->range_start,
				      ct->range_stop };
	int i;

	if((ct->type != ACT_EL_VALUE && ct->type != ACT_EL_RANGE
	    && ct->type != ACT_EL_LLRANGE && ct->type != ACT_EL_RLRANGE
	    && ct->type != ACT_EL_ULRANGE) || ct->el_count)
		return 0;
	for(i = 0; i < 3; i++)
		if(v[i] && v[i]->type != ATV_INTEGER && v[i]->type != ATV_REAL
		   && v[i]->type != ATV_STRING && v[i]->type != ATV_TRUE
		   && v[i]->type != ATV_FALSE && v[i]->type != ATV_MIN
		   && v[i]->type != ATV_MAX)
			return 0;
	return 1;
}

/*
 * The values and ranges of a union, through unions and contained subtypes,
 * each once.  -1 where there is something else in it.
 */
static int
union_leaves(asn1p_constraint_t *ct, asn1p_constraint_t ***list,
	     size_t *count) {
	size_t i;

	if(ct->presence != ACPRES_DEFAULT || ct->_exception || ct->_table_values)
		return -1;
	if(ct->type == ACT_CA_UNI
	   || (ct->type == ACT_CA_SET && ct->el_count == 1)) {
		for(i = 0; i < ct->el_count; i++)
			if(union_leaves(ct->elements[i], list, count))
				return -1;
		return 0;
	}
	if(!plain_leaf(ct)) return -1;
	for(i = 0; i < *count; i++)
		if(same_operand((*list)[i], ct)) return 0;
	if(!(*count & (*count + 1))) {	/* room for 2^n - 1 */
		asn1p_constraint_t **l =
			realloc(*list, (2 * *count + 1)
					    * sizeof(*l));
		if(!l) return -1;
		*list = l;
	}
	(*list)[(*count)++] = ct;
	return 0;
}

static size_t
constraint_nodes(const asn1p_constraint_t *ct) {
	size_t n = 1;
	unsigned i;

	for(i = 0; i < ct->el_count; i++)
		n += constraint_nodes(ct->elements[i]);
	return n;
}

/* Constraints below this size stay as they are written */
#define	LARGE_CONSTRAINT	2048

/*
 * A range of integers, or a single value: its ends (MIN and MAX are ends
 * too), copies of which own nothing, and an element it comes from.
 */
struct interval {
	asn1p_value_t lo, hi;
	const asn1p_constraint_t *leaf;
};
struct intervals {
	struct interval *at;
	size_t count, size;
};
#define	MAX_INTERVALS	4096

/* Is the lower end a at or below the lower end b? */
static int
low_le(const asn1p_value_t *a, const asn1p_value_t *b) {
	return a->type == ATV_MIN
	       || (b->type != ATV_MIN
		   && a->value.v_integer <= b->value.v_integer);
}

static int
high_le(const asn1p_value_t *a, const asn1p_value_t *b) {
	return b->type == ATV_MAX
	       || (a->type != ATV_MAX
		   && a->value.v_integer <= b->value.v_integer);
}

/* Add an interval, unless one of the list holds it; drop those it holds */
static int
add_interval(struct intervals *l, const struct interval *iv) {
	size_t i, n = 0;

	for(i = 0; i < l->count; i++)
		if(low_le(&l->at[i].lo, &iv->lo)
		   && high_le(&iv->hi, &l->at[i].hi))
			return 0;
	for(i = 0; i < l->count; i++)
		if(!(low_le(&iv->lo, &l->at[i].lo)
		     && high_le(&l->at[i].hi, &iv->hi)))
			l->at[n++] = l->at[i];
	l->count = n;
	if(n == l->size) {
		struct interval *at;
		if(n >= MAX_INTERVALS) return -1;
		at = realloc(l->at, (2 * n + 8) * sizeof(*at));
		if(!at) return -1;
		l->at = at;
		l->size = 2 * n + 8;
	}
	l->at[l->count++] = *iv;
	return 0;
}

/* The values of a which are also in b */
static int
intersect_intervals(const struct intervals *a, const struct intervals *b,
		    struct intervals *out) {
	size_t j, k;

	for(j = 0; j < a->count; j++)
		for(k = 0; k < b->count; k++) {
			const struct interval *x = &a->at[j];
			const struct interval *y = &b->at[k];
			struct interval iv = *x;
			if(low_le(&x->lo, &y->lo)) iv.lo = y->lo;
			if(high_le(&y->hi, &x->hi)) iv.hi = y->hi;
			if(iv.lo.type != ATV_MIN && iv.hi.type != ATV_MAX
			   && iv.lo.value.v_integer > iv.hi.value.v_integer)
				continue;
			if(add_interval(out, &iv)) return -1;
		}
	return 0;
}

static asn1p_value_t
integer_end(asn1c_integer_t n) {
	asn1p_value_t v;

	memset(&v, 0, sizeof(v));
	v.type = ATV_INTEGER;
	v.value.v_integer = n;
	return v;
}

/*
 * The values of a which are not in b (X.680 50.2 d).  -1 where an end of
 * what is left is not a number which is held.
 */
static int
subtract_intervals(const struct intervals *a, const struct intervals *b,
		   struct intervals *out) {
	struct intervals left = { 0, 0, 0 }, rest = { 0, 0, 0 };
	size_t i, k;
	int ret = 0;

	for(i = 0; !ret && i < a->count; i++)
		ret = add_interval(&left, &a->at[i]);
	for(k = 0; !ret && k < b->count; k++) {
		const struct interval *y = &b->at[k];
		rest.count = 0;
		for(i = 0; !ret && i < left.count; i++) {
			const struct interval *x = &left.at[i];
			struct interval iv;
			/* apart: y ends below x, or starts above it */
			if((x->lo.type != ATV_MIN && y->hi.type != ATV_MAX
			    && y->hi.value.v_integer < x->lo.value.v_integer)
			   || (x->hi.type != ATV_MAX && y->lo.type != ATV_MIN
			       && y->lo.value.v_integer > x->hi.value.v_integer)) {
				ret = add_interval(&rest, x);
				continue;
			}
			if(!low_le(&y->lo, &x->lo)) {	/* what is below y */
				if(y->lo.value.v_integer == ASN_INTEGER_MIN) {
					ret = -1;
					break;
				}
				iv = *x;
				iv.hi = integer_end(y->lo.value.v_integer - 1);
				ret = add_interval(&rest, &iv);
			}
			if(!ret && !high_le(&x->hi, &y->hi)) {	/* above y */
				if(y->hi.value.v_integer == ASN_INTEGER_MAX) {
					ret = -1;
					break;
				}
				iv = *x;
				iv.lo = integer_end(y->hi.value.v_integer + 1);
				ret = add_interval(&rest, &iv);
			}
		}
		{
			struct intervals t = left;
			left = rest;
			rest = t;
		}
	}
	for(i = 0; !ret && i < left.count; i++)
		ret = add_interval(out, &left.at[i]);
	free(left.at);
	free(rest.at);
	return ret;
}

static int
number_within(asn1c_integer_t n, const struct intervals *set) {
	asn1p_value_t v = integer_end(n);
	size_t i;

	for(i = 0; i < set->count; i++)
		if(low_le(&set->at[i].lo, &v) && high_le(&v, &set->at[i].hi))
			return 1;
	return 0;
}

/*
 * Is each number which is written in the constraint a value of the set?
 * For an end with "<" the number next to it must be one too.
 */
static int
numbers_within(const asn1p_constraint_t *ct, const struct intervals *set) {
	const asn1p_value_t *v[3] = { ct->value, ct->range_start,
				      ct->range_stop };
	int step[3] = { 0, 0, 0 };
	size_t i, k;

	if(ct->type == ACT_EL_LLRANGE || ct->type == ACT_EL_ULRANGE)
		step[1] = 1;
	if(ct->type == ACT_EL_RLRANGE || ct->type == ACT_EL_ULRANGE)
		step[2] = -1;
	for(k = 0; k < 3; k++) {
		asn1c_integer_t n;
		if(!v[k] || v[k]->type != ATV_INTEGER) continue;
		n = v[k]->value.v_integer;
		if(!number_within(n, set)) return 0;
		if((step[k] > 0 && n == ASN_INTEGER_MAX)
		   || (step[k] < 0 && n == ASN_INTEGER_MIN)
		   || (step[k] && !number_within(n + step[k], set)))
			return 0;
	}
	for(i = 0; i < ct->el_count; i++)
		if(!numbers_within(ct->elements[i], set)) return 0;
	return 1;
}

/*
 * The values of unions, intersections and EXCEPT (X.680 50.2) of integer
 * values and ranges, also applied serially: act, the values, and vis, those
 * with the exclusions ignored, which PER and OER see (X.691 and X.696).
 * -1 where there is something else in it: an extension marker, a size or
 * alphabet, a value of another type.
 */
static int
integer_set(const asn1p_constraint_t *ct, struct intervals *vis,
	    struct intervals *act) {
	struct intervals v0 = { 0, 0, 0 }, a0 = { 0, 0, 0 };
	struct intervals v1 = { 0, 0, 0 }, a1 = { 0, 0, 0 };
	struct interval iv;
	size_t i, j;
	int ret = 0;

	if(ct->presence != ACPRES_DEFAULT || ct->_exception || ct->_table_values)
		return -1;
	switch(ct->type) {
	case ACT_EL_VALUE:
		if(ct->el_count || !ct->value || ct->value->type != ATV_INTEGER)
			return -1;
		iv.lo = iv.hi = *ct->value;
		iv.leaf = ct;
		return add_interval(vis, &iv) || add_interval(act, &iv) ? -1 : 0;
	case ACT_EL_RANGE:
	case ACT_EL_LLRANGE:
	case ACT_EL_RLRANGE:
	case ACT_EL_ULRANGE:
		if(ct->el_count || !ct->range_start || !ct->range_stop
		   || (ct->range_start->type != ATV_INTEGER
		       && ct->range_start->type != ATV_MIN)
		   || (ct->range_stop->type != ATV_INTEGER
		       && ct->range_stop->type != ATV_MAX))
			return -1;
		iv.lo = *ct->range_start;
		iv.hi = *ct->range_stop;
		iv.leaf = ct;
		/* "a<..<b" is the range of the integers next to a and b */
		if(ct->type == ACT_EL_LLRANGE || ct->type == ACT_EL_ULRANGE) {
			if(iv.lo.type != ATV_INTEGER
			   || iv.lo.value.v_integer == ASN_INTEGER_MAX)
				return -1;
			iv.lo = integer_end(iv.lo.value.v_integer + 1);
		}
		if(ct->type == ACT_EL_RLRANGE || ct->type == ACT_EL_ULRANGE) {
			if(iv.hi.type != ATV_INTEGER
			   || iv.hi.value.v_integer == ASN_INTEGER_MIN)
				return -1;
			iv.hi = integer_end(iv.hi.value.v_integer - 1);
		}
		if(iv.lo.type == ATV_INTEGER && iv.hi.type == ATV_INTEGER
		   && iv.lo.value.v_integer > iv.hi.value.v_integer)
			return -1;
		return add_interval(vis, &iv) || add_interval(act, &iv) ? -1 : 0;
	case ACT_CA_UNI:
		for(i = 0; i < ct->el_count; i++)
			if(integer_set(ct->elements[i], vis, act))
				return -1;
		return 0;
	case ACT_CA_AEX:	/* all numbers, of which PER sees all */
		if(ct->el_count != 1
		   || integer_set(ct->elements[0], &v0, &a0))
			ret = -1;
		memset(&iv, 0, sizeof(iv));
		iv.lo.type = ATV_MIN;
		iv.hi.type = ATV_MAX;
		iv.leaf = ct;
		v1.count = 0;
		if(!ret) ret = add_interval(&v1, &iv);
		if(!ret) ret = add_interval(vis, &iv);
		if(!ret) ret = subtract_intervals(&v1, &a0, act);
		break;
	case ACT_CA_EXC:
		if(ct->el_count != 2
		   || integer_set(ct->elements[0], &v0, &a0)
		   || integer_set(ct->elements[1], &v1, &a1))
			ret = -1;
		for(j = 0; !ret && j < v0.count; j++)
			ret = add_interval(vis, &v0.at[j]);
		if(!ret) ret = subtract_intervals(&a0, &a1, act);
		break;
	case ACT_CA_SET:
	case ACT_CA_INT:
		if(!ct->el_count || integer_set(ct->elements[0], &v0, &a0))
			ret = -1;
		for(i = 1; !ret && i < ct->el_count; i++) {
			struct intervals v = { 0, 0, 0 }, a = { 0, 0, 0 };
			v1.count = a1.count = 0;
			/*
			 * A serial application (X.680 49) is evaluated only
			 * where the numbers written in it are values of what
			 * comes before: else it stays, to be judged as written.
			 */
			if(ct->type == ACT_CA_SET
			   && !numbers_within(ct->elements[i], &a0))
				ret = -1;
			else
				ret = integer_set(ct->elements[i], &v1, &a1);
			if(!ret) ret = intersect_intervals(&v0, &v1, &v);
			if(!ret) ret = intersect_intervals(&a0, &a1, &a);
			free(v0.at);
			free(a0.at);
			v0 = v;
			a0 = a;
		}
		for(j = 0; !ret && j < v0.count; j++)
			ret = add_interval(vis, &v0.at[j]);
		for(j = 0; !ret && j < a0.count; j++)
			ret = add_interval(act, &a0.at[j]);
		break;
	default:
		return -1;
	}
	free(v0.at);
	free(a0.at);
	free(v1.at);
	free(a1.at);
	return ret;
}

static int
has_all_except(const asn1p_constraint_t *ct) {
	unsigned i;

	if(ct->type == ACT_CA_AEX) return 1;
	for(i = 0; i < ct->el_count; i++)
		if(has_all_except(ct->elements[i])) return 1;
	return 0;
}

/* The interval as an element of a constraint */
static asn1p_constraint_t *
interval_element(const struct interval *iv) {
	asn1p_constraint_t *e =
		asn1p_constraint_new(iv->leaf->_lineno, iv->leaf->module);

	if(!e) return NULL;
	if(iv->lo.type == ATV_INTEGER && iv->hi.type == ATV_INTEGER
	   && iv->lo.value.v_integer == iv->hi.value.v_integer) {
		e->type = ACT_EL_VALUE;
		e->value = asn1p_value_clone((asn1p_value_t *)(uintptr_t)&iv->lo);
		if(e->value) return e;
	} else {
		e->type = ACT_EL_RANGE;
		e->range_start =
			asn1p_value_clone((asn1p_value_t *)(uintptr_t)&iv->lo);
		e->range_stop =
			asn1p_value_clone((asn1p_value_t *)(uintptr_t)&iv->hi);
		if(e->range_start && e->range_stop) return e;
	}
	asn1p_constraint_free(e);
	return NULL;
}

/*
 * Does the constraint name a single value, now or before its ranges were
 * evaluated?  Random filling takes the values written where one does.
 */
static int
has_single_value(const asn1p_constraint_t *ct) {
	unsigned i;

	if(ct->type == ACT_EL_VALUE || ct->_evaluated) return 1;
	for(i = 0; i < ct->el_count; i++)
		if(has_single_value(ct->elements[i])) return 1;
	return 0;
}

/* The union of the ranges, as a constraint of its own */
static asn1p_constraint_t *
union_of(const struct intervals *set) {
	asn1p_constraint_t *u, *e;
	size_t i;

	u = asn1p_constraint_new(set->at[0].leaf->_lineno,
				 set->at[0].leaf->module);
	if(!u) return NULL;
	u->type = ACT_CA_UNI;
	u->elements = calloc(set->count, sizeof(*u->elements));
	u->el_size = set->count;
	for(i = 0; u->elements && i < set->count; i++) {
		e = interval_element(&set->at[i]);
		if(!e) break;
		u->elements[u->el_count++] = e;
	}
	if(u->el_count == set->count) return u;
	asn1p_constraint_free(u);
	return NULL;
}

/*
 * A large constraint of integers with intersections or EXCEPT is made the
 * union of the ranges which it leaves; with EXCEPT, "all which PER sees"
 * EXCEPT "what of that is excluded".  Without this a chain whose links have
 * either doubles the work with each link.  An empty one stays.
 */
static void
evaluate_integer_set(asn1p_constraint_t *ct) {
	struct intervals vis = { 0, 0, 0 }, act = { 0, 0, 0 };
	struct intervals gone = { 0, 0, 0 };
	asn1p_constraint_t *u = NULL, *x = NULL, **elements = NULL;
	int single = has_single_value(ct);

	if(constraint_nodes(ct) <= LARGE_CONSTRAINT && has_all_except(ct))
		return;
	if(!integer_set(ct, &vis, &act) && act.count
	   && !subtract_intervals(&vis, &act, &gone))
		u = union_of(&vis);
	if(u && gone.count) {
		x = union_of(&gone);
		if(x) elements = calloc(2, sizeof(*elements));
		if(elements) {
			elements[0] = u;
			elements[1] = x;
		}
	}
	if(u && (!gone.count || elements)) {
		size_t i;
		for(i = 0; i < ct->el_count; i++)
			asn1p_constraint_free(ct->elements[i]);
		free(ct->elements);
		ct->_evaluated = single;
		if(gone.count) {
			ct->type = ACT_CA_EXC;
			ct->elements = elements;
			ct->el_count = ct->el_size = 2;
		} else {	/* u's elements are ct's now */
			ct->type = ACT_CA_UNI;
			ct->elements = u->elements;
			ct->el_count = u->el_count;
			ct->el_size = u->el_size;
			u->elements = NULL;
			u->el_count = 0;
			asn1p_constraint_free(u);
		}
	} else {
		asn1p_constraint_free(u);
		asn1p_constraint_free(x);
	}
	free(vis.at);
	free(act.at);
	free(gone.at);
}

/*
 * A large union of values and ranges is made a flat one.  Without this a
 * chain which reaches each link by two names with different values doubles
 * the work with each link.  Small ones stay as they are written.
 * (integers): the values are integers, so that ranges can be cut.
 */
static void
flatten_union(asn1p_constraint_t *ct, int integers) {
	asn1p_constraint_t **list = NULL, **copies;
	size_t count = 0, i;

	if(constraint_nodes(ct) <= 64) return;
	if(ct->type != ACT_CA_UNI
	   || union_leaves(ct, &list, &count) || !count) {
		free(list);
		if(integers) evaluate_integer_set(ct);
		return;
	}
	copies = calloc(count, sizeof(*copies));
	for(i = 0; copies && i < count; i++) {
		copies[i] = asn1p_constraint_clone(list[i]);
		if(!copies[i]) break;
	}
	free(list);
	if(!copies || i < count) {
		while(copies && i > 0) asn1p_constraint_free(copies[--i]);
		free(copies);
		return;
	}
	/* the leaves do not tell of a node which was evaluated */
	ct->_evaluated = has_single_value(ct);
	for(i = 0; i < ct->el_count; i++)
		asn1p_constraint_free(ct->elements[i]);
	free(ct->elements);
	ct->elements = copies;
	ct->el_count = count;
	ct->el_size = count;
}

static int
has_extension_marker(const asn1p_constraint_t *ct) {
	unsigned i;

	if(ct->type == ACT_EL_EXT) return 1;
	for(i = 0; i < ct->el_count; i++)
		if(has_extension_marker(ct->elements[i])) return 1;
	return 0;
}

/*
 * Are the values of b among those of a, as far as the way both are written
 * tells?  "A ^ B" and "A (B)" have values of A, "A EXCEPT B" too.
 */
static int
written_within(const asn1p_constraint_t *b, const asn1p_constraint_t *a) {
	unsigned i;

	if(a->presence != ACPRES_DEFAULT || a->_exception || a->_table_values
	   || b->presence != ACPRES_DEFAULT || b->_exception
	   || b->_table_values)
		return 0;
	/* one operand, or all that is left of "(A, ...)" (X.680 51.3.3) */
	while((b->type == ACT_CA_CSV || b->type == ACT_CA_SET
	       || b->type == ACT_CA_UNI) && b->el_count == 1)
		b = b->elements[0];
	while((a->type == ACT_CA_CSV || a->type == ACT_CA_SET
	       || a->type == ACT_CA_UNI) && a->el_count == 1)
		a = a->elements[0];
	if(same_operand(a, b)) return 1;
	if(b->type == ACT_CA_UNI && b->el_count) {
		for(i = 0; i < b->el_count; i++)
			if(!written_within(b->elements[i], a)) return 0;
		return 1;
	}
	if(a->type == ACT_CA_UNI) {
		for(i = 0; i < a->el_count; i++)
			if(written_within(b, a->elements[i])) return 1;
	}
	if(b->type == ACT_CA_INT || b->type == ACT_CA_SET) {
		for(i = 0; i < b->el_count; i++)
			if(written_within(b->elements[i], a)) return 1;
	}
	if(b->type == ACT_CA_EXC && b->el_count)
		return written_within(b->elements[0], a);
	return 0;
}

/*
 * "A | (A EXCEPT B)" is A.  Without this a chain in which each link reaches
 * the next one by two names with different values doubles with each link.
 */
static void
drop_covered_operands(asn1p_constraint_t *ct) {
	unsigned i, j;

	if(ct->type != ACT_CA_UNI || constraint_nodes(ct) <= LARGE_CONSTRAINT)
		return;
	for(i = 0; i < ct->el_count; ) {
		for(j = 0; j < ct->el_count; j++) {
			if(j != i && !has_extension_marker(ct->elements[i])
			   && written_within(ct->elements[i], ct->elements[j]))
				break;
		}
		if(j == ct->el_count) {
			i++;
			continue;
		}
		asn1p_constraint_free(ct->elements[i]);
		memmove(&ct->elements[i], &ct->elements[i + 1],
			(--ct->el_count - i) * sizeof(ct->elements[0]));
	}
}

/*
 * "T | U" is T where T and U have the same values.  Only in the combined
 * constraints, so that -E prints both names.  Without this a chain which
 * reaches each link by two names doubles the work with each link.
 */
static void
drop_same_values(asn1p_constraint_t *ct, int integers) {
	unsigned i, j;

	/* a size is an integer, the characters of an alphabet are not */
	int inner = ct->type == ACT_CT_SIZE ? 1
		    : ct->type == ACT_CT_FROM ? 0 : integers;

	for(i = 0; i < ct->el_count; i++)
		drop_same_values(ct->elements[i], inner);
	if(ct->type == ACT_CA_EXC) {	/* its two sides are both kept */
		flatten_union(ct, integers);
		return;
	}
	if(ct->type != ACT_CA_UNI && ct->type != ACT_CA_INT
	   && ct->type != ACT_CA_SET)
		return;
	for(i = 0; i < ct->el_count; i++) {
		if(!ct->elements[i]->_contained_subtype) continue;
		for(j = i + 1; j < ct->el_count; ) {
			if(!ct->elements[j]->_contained_subtype
			   || !same_operand(ct->elements[i], ct->elements[j])) {
				j++;
				continue;
			}
			asn1p_constraint_free(ct->elements[j]);
			memmove(&ct->elements[j], &ct->elements[j + 1],
				(--ct->el_count - j) * sizeof(ct->elements[0]));
		}
	}
	drop_covered_operands(ct);
	flatten_union(ct, integers);
}

/*
 * "MIN<.." and "..<MAX" in FROM leave out the lowest or highest character of
 * the parent type (X.680 51.4.4, 51.4.3): write the next one in their place.
 * A closed MIN or MAX needs nothing, as the parent's constraint applies too,
 * except MAX of BMPString and UniversalString, whose last character is not the
 * last of the 16 or 32 bits of their encoding (X.691 30.5).
 */
static void
close_open_ends(asn1p_constraint_t *ct, const asn1p_constraint_t *parent,
		asn1p_expr_type_e type, int in_from) {
	int wide = type == ASN_STRING_UTF8String
		|| type == ASN_STRING_BMPString
		|| type == ASN_STRING_UniversalString;
	/* the alphabet of the type itself, as pairs of ends */
	asn1cnst_range_t *alphabet;
	asn1c_integer_t def[32], lo, hi, next, prev, *iv = 0;
	const asn1c_integer_t *a = def;
	int lopen, ropen, top, k;
	size_t n = 1;
	unsigned int i;

	if(!ct) return;
	if(ct->type == ACT_CT_FROM) in_from = 1;
	for(i = 0; i < ct->el_count; i++)
		close_open_ends(ct->elements[i], parent, type, in_from);

	lopen = (ct->type == ACT_EL_LLRANGE || ct->type == ACT_EL_ULRANGE)
		&& ct->range_start && ct->range_start->type == ATV_MIN;
	ropen = (ct->type == ACT_EL_RLRANGE || ct->type == ACT_EL_ULRANGE)
		&& ct->range_stop && ct->range_stop->type == ATV_MAX;
	top = !ropen && (type == ASN_STRING_BMPString
		|| type == ASN_STRING_UniversalString)
		&& ct->range_stop && ct->range_stop->type == ATV_MAX;
	if(!in_from || (!lopen && !ropen && !top)) return;

	/* that of UniversalString goes no further than that of UTF8String */
	alphabet = asn1constraint_default_alphabet(
		type == ASN_STRING_UniversalString
		? ASN_STRING_UTF8String : type);
	if(!alphabet) return;
	def[0] = alphabet->left.value;
	def[1] = alphabet->right.value;
	for(k = 0; k < alphabet->el_count && k < 16; k++) {
		def[2 * k] = alphabet->elements[k]->left.value;
		def[2 * k + 1] = alphabet->elements[k]->right.value;
		n = k + 1;
	}
	if(parent) {
		size_t m = 0;
		if(asn1constraint_alphabet_intervals(parent, wide, a[2 * n - 1],
				&iv, &m) > 0 && m) {
			a = iv;
			n = m;
		}
	}
	lo = a[0];
	hi = a[2 * n - 1];
	next = a[1] > lo || n < 2 ? lo + 1 : a[2];
	prev = a[2 * n - 2] < hi || n < 2 ? hi - 1 : a[2 * n - 3];
	free(iv);

	if(top) {
		ct->range_stop->type = ATV_QUADRUPLE;
		ct->range_stop->value.v_integer = hi;
	}
	if(lopen) {
		ct->range_start->type = wide ? ATV_QUADRUPLE : ATV_TUPLE;
		ct->range_start->value.v_integer = next;
		ct->type = ct->type == ACT_EL_ULRANGE
			? ACT_EL_RLRANGE : ACT_EL_RANGE;
	}
	if(ropen) {
		ct->range_stop->type = wide ? ATV_QUADRUPLE : ATV_TUPLE;
		ct->range_stop->value.v_integer = prev;
		ct->type = ct->type == ACT_EL_RLRANGE
			? ACT_EL_RANGE : ACT_EL_LLRANGE;
	}
}

/*
 * close_open_ends() for the constraints of a type or an inner one: each of a
 * serial application has the ones before it as part of its parent (X.680 49.6).
 */
int
asn1f_close_open_ends(asn1p_constraint_t *ct, asn1p_constraint_t *parent,
		asn1p_expr_type_e type) {
	asn1p_constraint_t before, **list;
	unsigned int i, n = 0;

	if(!ct || !asn1f_takes_from_range(type)) return 0;
	if(ct->type != ACT_CA_SET) {
		close_open_ends(ct, parent, type, 0);
		return 0;
	}
	list = calloc(ct->el_count + 1, sizeof(*list));
	if(!list) return -1;
	if(parent) list[n++] = parent;
	memset(&before, 0, sizeof(before));
	before.type = ACT_CA_SET;
	before.elements = list;
	for(i = 0; i < ct->el_count; i++) {
		before.el_count = n;
		close_open_ends(ct->elements[i], n ? &before : 0, type, 0);
		list[n++] = ct->elements[i];
	}
	free(list);
	return 0;
}

int
asn1constraint_pullup(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	struct pulling me;
	const struct pulling *p;
	int ret;

	for(p = pulling; p; p = p->up)
		if(p->expr == expr) break;
	if(p) {
		/*
		 * The values of a type or value set which is defined by its
		 * own values are not determined, and following it has no end.
		 * Said once for the names in the cycle.
		 */
		if(!(expr->_mark & TM_BROKEN))
			FATAL("\"%s\" at line %d is defined in terms of itself: "
			      "its constraint includes its own values, directly "
			      "or through others (X.680 3.8.61, 51.3)",
			      owner_name(expr), expr->_lineno);
		for(p = pulling; p; p = p->up) {
			p->expr->_mark |= TM_BROKEN;
			if(p->expr == expr) break;
		}
		return -1;
	}
	me.expr = expr;
	me.up = pulling;
	pulling = &me;
	int computed = expr->combined_constraints != NULL;
	ret = constraint_pullup(arg);
	pulling = me.up;
	if(!ret && !computed && expr->combined_constraints) {
		asn1p_expr_t *t = asn1f_find_terminal_type(arg, expr);
		drop_same_values(expr->combined_constraints,
				 t && t->expr_type == ASN_BASIC_INTEGER);
	}
	return ret;
}

static int
constraint_pullup(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *top_parent;
	asn1p_constraint_t *ct_parent;
	asn1p_constraint_t *ct_expr;
	int ret;

	if(expr->combined_constraints)
		return 0;	/* Operation already performed earlier */

	switch(expr->meta_type) {
	case AMT_TYPE:
	case AMT_TYPEREF:
	case AMT_VALUESET:
		break;
	default:
		return 0;	/* Nothing to do */
	}

	if(expr->expr_type == A1TC_REFERENCE) {
		asn1p_ref_t *ref = expr->reference;
		asn1p_expr_t *parent_expr;

		assert(ref);
        parent_expr = asn1f_lookup_symbol(arg, expr->rhs_pspecs, ref);
        if(!parent_expr) {
			if(errno != EEXIST) {
				DEBUG("\tWhile fetching parent constraints: "
					"type \"%s\" not found: %s",
					asn1f_printable_reference(ref),
					strerror(errno));
				return -1;
			} else {
				/*
				 * -fknown-extern-type is given.
				 * Assume there are no constraints there.
				 */
				WARNING("External type \"%s\": "
					"assuming no constraints",
					asn1f_printable_reference(ref));
				ct_parent = 0;
			}
		} else {
			arg->expr = parent_expr;
			ret = parent_expr->module == arg->mod
				? asn1constraint_pullup(arg)
				: WITH_MODULE(parent_expr->module, asn1constraint_pullup(arg));
			arg->expr = expr;
			if(ret) return ret;

			ct_parent = parent_expr->combined_constraints;
			/* "T ::= Vs (C)" is Vs and then C (X.680 16.8): a
			 * value set "a | b" is not to be joined by C */
			if(ct_parent && ct_parent->type != ACT_CA_SET
			   && expr->meta_type != AMT_VALUESET
			   && parent_expr->meta_type == AMT_VALUESET
			   && !parent_expr->ioc_table) {
				asn1p_constraint_t *set = asn1p_constraint_new(
					ct_parent->_lineno, parent_expr->module);
				if(!set) return -1;
				set->type = ACT_CA_SET;
				if(asn1p_constraint_insert(set, ct_parent))
					return -1;
				parent_expr->combined_constraints = set;
				ct_parent = set;
			}
		}
    } else {
		ct_parent = 0;
	}

	ct_expr = expr->constraints;

	if(!ct_parent && !ct_expr)
		return 0;	/* No constraints to consider */

	if(ct_expr) {
		const asn1p_constraint_t *extra = further_constraint(ct_parent, ct_expr);
		if(extra) {
			FATAL("%s at line %d: a contents-constrained type "
			      "cannot have a further constraint (X.682 11.3)",
			      expr->Identifier ? expr->Identifier : "?", extra->_lineno);
			return -1;
		}
	}

	/*
	 * Resolve constraints, if not already resolved.
	 */
	top_parent = asn1f_find_terminal_type(arg, arg->expr);
    ret = asn1constraint_resolve(
        arg, ct_expr, top_parent ? top_parent->expr_type : A1TC_INVALID, 0);
    if(ret) return ret;

	/*
	 * Copy parent type constraints.
	 */
	if(ct_parent) {
		ct_parent = asn1p_constraint_clone(ct_parent);
		assert(ct_parent);
	}

	/*
	 * If the current type does not have constraints, it inherits
	 * the constraints of a parent.
	 */
	if(ct_parent && !ct_expr) {
		expr->combined_constraints = ct_parent;
		return 0;
	}

	ct_expr = asn1p_constraint_clone(ct_expr);
	assert(ct_expr);
	if(top_parent
	   && asn1f_close_open_ends(ct_expr, ct_parent, top_parent->expr_type))
		return -1;

	/*
	 * Now we have a set of current expression's constraints,
	 * and an optional set of the parent expression's constraints.
	 */

	if(ct_parent) {
		/*
		 * If we have a parent, remove all the extensions (46.4).
		 */
		_remove_extensions(arg, ct_parent, 0);

		expr->combined_constraints = ct_parent;
		if(ct_expr->type == ACT_CA_SET) {
			unsigned int i;
			for(i = 0; i < ct_expr->el_count; i++) {
				if(asn1p_constraint_insert(
					expr->combined_constraints,
						ct_expr->elements[i])) {
					expr->combined_constraints = 0;
					asn1p_constraint_free(ct_expr);
					asn1p_constraint_free(ct_parent);
					return -1;
				} else {
					ct_expr->elements[i] = 0;
				}
			}
			asn1p_constraint_free(ct_expr);
		} else {
			asn1p_constraint_insert(expr->combined_constraints,
				ct_expr);
		}
	} else {
		_remove_extensions(arg, ct_expr, 1);
		expr->combined_constraints = ct_expr;
	}

	return 0;
}

static int constraint_type_resolve(arg_t *arg, asn1p_constraint_t *ct,
		asn1p_expr_type_e etype,
		enum asn1p_constraint_type_e effective);

/*
 * The names of values and of types (contained subtypes, X.680 51.3) in the
 * constraint of the mantissa, base or exponent of REAL, the INTEGER
 * components of its associated type (X.680 21.5).
 */
static int
resolve_real_component(arg_t *arg, asn1p_constraint_t *ct) {
	asn1p_value_t **v[3];
	unsigned int i;
	int rvalue = 0;

	/* what it names is resolved already */
	if(ct->containedSubtype)
		return constraint_type_resolve(arg, ct, ASN_BASIC_INTEGER,
			ACT_EL_RANGE) ? -1 : 0;

	v[0] = &ct->value;
	v[1] = &ct->range_start;
	v[2] = &ct->range_stop;
	for(i = 0; i < 3; i++) {
		if(*v[i] && (*v[i])->type == ATV_REFERENCED
		   && constraint_value_resolve(arg, v[i], ACT_EL_RANGE))
			rvalue = -1;
	}
	for(i = 0; i < ct->el_count; i++)
		if(resolve_real_component(arg, ct->elements[i])) rvalue = -1;
	return rvalue;
}

/* Set while the constraints inside WITH COMPONENT(S) are read */
static int in_inner_constraint;

/*
 * A SingleValue is a value of the parent type (X.680 51.2.1, 51.2.2), and so
 * are the ends of a ValueRange (51.4.1). Is `v` written in a notation which
 * the values of the type `etype` can have? Only the kind of notation is
 * judged: a type or a notation which is not known here is accepted.
 */
int
asn1f_value_of_kind(arg_t *arg, asn1p_expr_type_e etype, const asn1p_value_t *v) {
	asn1p_expr_t *type, *m;
	int brace = v->type == ATV_UNPARSED || v->type == ATV_VALUESET
		|| v->type == ATV_TUPLE || v->type == ATV_QUADRUPLE;

	switch(v->type) {
	case ATV_NULL:
	case ATV_REAL:
	case ATV_INTEGER:
	case ATV_TRUE:
	case ATV_FALSE:
	case ATV_STRING:
	case ATV_BITVECTOR:
	case ATV_TUPLE:
	case ATV_QUADRUPLE:
	case ATV_UNPARSED:
	case ATV_VALUESET:
	case ATV_CHOICE_IDENTIFIER:
	case ATV_CONTAINING:
	case ATV_OPEN_TYPE:	/* a value of an open type only */
		break;
	default:	/* A name which is not resolved, MIN, MAX */
		return 1;
	}

	switch(etype) {
	case ASN_BASIC_BOOLEAN:
		return v->type == ATV_TRUE || v->type == ATV_FALSE;
	case ASN_BASIC_NULL:
		return v->type == ATV_NULL;
	case ASN_BASIC_INTEGER:
		return v->type == ATV_INTEGER;
	case ASN_BASIC_ENUMERATED:
		/* An enumerator name may have become its number */
		if(v->type != ATV_INTEGER) return 0;
		type = asn1f_find_terminal_type(arg, arg->expr);
		if(!type || type->expr_type != etype) return 1;
		/* refused only where every number is known and none matches */
		{
			int known = 0;
			TQ_FOR(m, &(type->members), next) {
				if(m->expr_type != A1TC_UNIVERVAL) continue;
				if(!m->value || m->value->type != ATV_INTEGER
				   || m->value->value.v_integer == v->value.v_integer)
					return 1;
				known = 1;
			}
			return !known;
		}
	case ASN_BASIC_REAL:
		/* An INTEGER value is left to the other checks */
		return v->type == ATV_REAL || v->type == ATV_INTEGER || brace;
	case ASN_BASIC_BIT_STRING:
	case ASN_BASIC_OCTET_STRING:
		return v->type == ATV_BITVECTOR || v->type == ATV_CONTAINING
			|| brace;
	case ASN_BASIC_OBJECT_IDENTIFIER:
	case ASN_BASIC_RELATIVE_OID:
	case ASN_CONSTR_SEQUENCE:
	case ASN_CONSTR_SET:
	case ASN_CONSTR_SEQUENCE_OF:
	case ASN_CONSTR_SET_OF:
		return brace;
	case ASN_CONSTR_CHOICE:
		return brace || v->type == ATV_CHOICE_IDENTIFIER;
	case ASN_BASIC_UTCTime:
	case ASN_BASIC_GeneralizedTime:
		return v->type == ATV_STRING || brace;
	default:
		if(etype & ASN_STRING_MASK)
			return v->type == ATV_STRING || brace;
		return 1;
	}
}

/*
 * A constraint is read once for each copy of its type: is this the first
 * report of this value at this place?
 */
static int
first_report(const arg_t *arg, int lineno, const char *text) {
	static char last[16][256];
	static unsigned next;
	char key[256];
	unsigned int i;

	snprintf(key, sizeof(key), "%s:%d:%s",
		 arg->mod->source_file_name, lineno, text);
	for(i = 0; i < 16; i++)
		if(!strcmp(last[i], key)) return 0;
	strcpy(last[next++ % 16], key);
	return 1;
}

/*
 * OpenTypeFieldVal ::= Type ":" Value: the value "shall be any value of that
 * type" (X.681 14.8). A name which is not defined is an error; what cannot be
 * told is accepted.
 */
static int
open_type_value_kind(arg_t *arg, const asn1p_value_t *v, int lineno) {
	asn1p_expr_t *type = v->value.open_type.type->value.v_type;
	const asn1p_value_t *value = v->value.open_type.value;
	int depth;

	for(depth = 0; type->expr_type == A1TC_REFERENCE && depth < 64; depth++) {
		asn1p_ref_t *ref = type->reference;
		asn1p_expr_t *next;
		/* "c < Ch": the type of the alternative is not told here */
		if(type->selection) return 0;
		next = asn1f_lookup_symbol(arg, type->rhs_pspecs, ref);
		if(!next && ref->module && ref->module != arg->mod)
			next = WITH_MODULE(ref->module,
				asn1f_lookup_symbol(arg, type->rhs_pspecs, ref));
		if(!next) {
			if(errno == EEXIST) return 0;	/* -fknown-extern-type */
			FATAL("Type %s at line %d is not defined",
			      asn1f_printable_reference(ref), lineno);
			return -1;
		}
		if(next->lhs_params) return 0;
		if(next->module && next->module != arg->mod)
			return 0;	/* its names are those of that module */
		type = next;
	}

	if(!asn1f_value_of_kind(arg, type->expr_type, value)) {
		FATAL("Value %s at line %d is not a value of %s (X.681 14.8)",
		      asn1f_printable_value((asn1p_value_t *)(uintptr_t)value),
		      lineno, ASN_EXPR_TYPE2STR(type->expr_type));
		return -1;
	}
	if(value->type == ATV_OPEN_TYPE)
		return asn1f_check_open_type_value(arg, value, lineno);
	/* Where the type names no values of its own, the name must be defined */
	if(value->type == ATV_REFERENCED && !TQ_FIRST(&(type->members))
	   && (type->expr_type == ASN_BASIC_BOOLEAN
	       || type->expr_type == ASN_BASIC_INTEGER
	       || type->expr_type == ASN_BASIC_REAL
	       || (type->expr_type & ASN_STRING_MASK))) {
		asn1p_ref_t *ref = value->value.reference;
		asn1p_expr_t *found = asn1f_lookup_symbol(arg, NULL, ref);
		if(!found && ref->module && ref->module != arg->mod)
			found = WITH_MODULE(ref->module,
				asn1f_lookup_symbol(arg, NULL, ref));
		if(!found && errno != EEXIST) {
			FATAL("Value %s at line %d is not defined",
			      asn1f_printable_reference(ref), lineno);
			return -1;
		}
	}
	return 0;
}

int
asn1f_check_open_type_value(arg_t *arg, const asn1p_value_t *v, int lineno) {
	const asn1p_value_t *value = v->value.open_type.value;

	if(open_type_value_kind(arg, v, lineno)) return -1;
	if(value->type == ATV_OPEN_TYPE) return 0;	/* checked by now */
	return asn1f_check_typed_value(
		arg, v->value.open_type.type->value.v_type, value, lineno);
}

static void
quiet_error(int severity, const char *fmt, ...) {
	(void)severity;
	(void)fmt;
}

/*
 * The built-in type behind "type", or 0 where it cannot be told (a name which
 * is not defined is left to the other checks).
 */
static asn1p_expr_t *
exception_type(arg_t *arg, asn1p_expr_t *type) {
	void (*eh)(int, const char *, ...) = arg->eh;
	int saved = errno, depth;

	arg->eh = quiet_error;
	for(depth = 0; type && type->expr_type == A1TC_REFERENCE
	    && depth < 64; depth++) {
		asn1p_ref_t *ref = type->reference;
		asn1p_expr_t *next;
		/* "CL.&T", "p{a}": not told */
		if(type->rhs_pspecs || type->selection || !ref
		   || strchr(ref->components[ref->comp_count - 1].name, '&')) {
			type = NULL;
			break;
		}
		/* a name means what it means where it is written */
		next = WITH_MODULE(ref->module ? ref->module : arg->mod,
			asn1f_lookup_symbol(arg, NULL, ref));
		type = next && !next->lhs_params ? next : NULL;
	}
	arg->eh = eh;
	errno = saved;
	if(!type || type->selection) return NULL;
	return (type->expr_type >= ASN_CONSTR_SEQUENCE
		&& type->expr_type <= ASN_CONSTR_SET_OF)
		|| (type->expr_type >= ASN_BASIC_BOOLEAN
		    && type->expr_type <= ASN_BASIC_DURATION)
		|| (type->expr_type & ASN_STRING_MASK) ? type : NULL;
}

/* The type of the value which the name is, or NULL where it cannot be told */
static asn1p_expr_t *
exception_value_type(arg_t *arg, const asn1p_value_t *v) {
	void (*eh)(int, const char *, ...) = arg->eh;
	int saved = errno;
	asn1p_expr_t *value, tmp;
	asn1p_ref_t *ref = v->value.reference;

	if(v->pspecs
	   || strchr(ref->components[ref->comp_count - 1].name, '&'))
		return NULL;
	arg->eh = quiet_error;
	value = WITH_MODULE(ref->module ? ref->module : arg->mod,
		asn1f_lookup_symbol(arg, NULL, ref));
	arg->eh = eh;
	errno = saved;
	if(!value || value->meta_type != AMT_VALUE || value->lhs_params)
		return NULL;
	if(value->expr_type != A1TC_REFERENCE)
		return exception_type(arg, value);
	tmp = *value;
	tmp.rhs_pspecs = NULL;
	return WITH_MODULE(value->module, exception_type(arg, &tmp));
}

/*
 * Whether the name is an identifier of the NamedNumberList of the type: it
 * is that identifier even if a value has the same name (X.680 19.12).
 */
static int
is_named_number(const asn1p_expr_t *type, const asn1p_value_t *v) {
	const asn1p_ref_t *ref = v->value.reference;
	const asn1p_expr_t *m;

	if(ref->comp_count != 1) return 0;
	TQ_FOR(m, &(type->members), next)
		if(m->expr_type == A1TC_UNIVERVAL && m->Identifier
		   && !strcmp(m->Identifier, ref->components[0].name))
			return 1;
	return 0;
}

/*
 * X.680 53.4: an ExceptionIdentification which is a number or a DefinedValue
 * is an integer; in "Type : Value" the value is one of the type. Its
 * constraints are not checked, and what cannot be told is accepted.
 */
static int
check_exception(arg_t *arg, const asn1p_value_t *v, int lineno) {
	asn1p_expr_t *type = NULL, *found;
	const asn1p_value_t *value = v;
	asn1p_expr_type_e etype = ASN_BASIC_INTEGER;
	int ok = 1;
	arg_t in = *arg;

	if(v->type == ATV_OPEN_TYPE) {
		value = v->value.open_type.value;
		type = exception_type(arg,
			v->value.open_type.type->value.v_type);
		if(!type) return 0;
		etype = type->expr_type;
		in.expr = type;
		if(type->module) in.mod = type->module;
	}
	if(value->type == ATV_REFERENCED) {
		found = type && is_named_number(type, value) ? NULL
			: exception_value_type(arg, value);
		/* only the types whose names are one kind of value */
		if(found && (etype == ASN_BASIC_INTEGER
			     || etype == ASN_BASIC_BOOLEAN
			     || etype == ASN_BASIC_NULL)
		   && found->expr_type != etype)
			ok = 0;
	} else if(v->type == ATV_OPEN_TYPE) {
		if(value->type != ATV_OPEN_TYPE)
			ok = asn1f_value_of_kind(&in, etype, value);
	} else {
		/* a name which was replaced by its value */
		ok = value->type != ATV_TRUE && value->type != ATV_FALSE
			&& value->type != ATV_NULL && value->type != ATV_STRING
			&& value->type != ATV_REAL;
	}
	if(!ok) {
		const char *text = asn1f_printable_value(
			(asn1p_value_t *)(uintptr_t)value);
		if(first_report(arg, lineno, text))
			FATAL("Exception value %s at line %d is not a value of "
			      "%s (X.680 53.4)", text, lineno,
			      ASN_EXPR_TYPE2STR(etype));
		return -1;
	}
	return 0;
}

static int
check_exceptions_of(arg_t *arg, const asn1p_constraint_t *ct, int depth) {
	unsigned int i;
	int ret = 0;

	if(!ct || depth > 64) return 0;
	if(ct->exception && check_exception(arg, ct->exception, ct->_lineno))
		ret = -1;
	/* "(INTEGER (0..5, ... ! b))" */
	if(ct->containedSubtype && ct->containedSubtype->type == ATV_TYPE
	   && check_exceptions_of(arg,
		ct->containedSubtype->value.v_type->constraints, depth + 1))
		ret = -1;
	for(i = 0; i < ct->el_count; i++)
		if(check_exceptions_of(arg, ct->elements[i], depth + 1))
			ret = -1;
	return ret;
}

/*
 * The exception specifications of the constraints and extension markers
 * (X.680 53.4). Parameterized definitions are not visited, their instances
 * are, with the actual parameters in their places.
 */
int
asn1f_check_exceptions(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	int ret = check_exceptions_of(arg, expr->constraints, 0);

	if(expr->expr_type == A1TC_EXTENSIBLE) {
		const asn1p_value_t *v = expr->exception
			? expr->exception : expr->value;
		if(v && check_exception(arg, v, expr->_lineno))
			ret = -1;
	}
	return ret;
}

/*
 * X.680 41.8: "{1,2}" (Tuple) and "{0,0,1,2}" (Quadruple) write one character
 * of a string. The same text is a list of numbers of a SEQUENCE OF or SET OF
 * type; for these other types it is no value at all. A Tuple is for IA5String
 * only, a Quadruple for UniversalString, UTF8String and BMPString only.
 */
static int
tuple_of_no_value(asn1p_expr_type_e etype, const asn1p_value_t *v) {
	if(v->type != ATV_TUPLE && v->type != ATV_QUADRUPLE)
		return 0;
	switch(etype) {
	case ASN_BASIC_BOOLEAN:
	case ASN_BASIC_NULL:
	case ASN_BASIC_INTEGER:
	case ASN_BASIC_ENUMERATED:
	case ASN_BASIC_REAL:
	case ASN_BASIC_BIT_STRING:
	case ASN_BASIC_OCTET_STRING:
	case ASN_BASIC_OBJECT_IDENTIFIER:
	case ASN_BASIC_RELATIVE_OID:
	case ASN_BASIC_UTCTime:
	case ASN_BASIC_GeneralizedTime:
	case ASN_CONSTR_SEQUENCE:
	case ASN_CONSTR_SET:
	case ASN_CONSTR_CHOICE:
		return 1;
	case ASN_STRING_ObjectDescriptor:
		return 1;
	default:
		if(etype & ASN_STRING_MASK) {
			if(v->type == ATV_TUPLE)
				return etype != ASN_STRING_IA5String;
			return etype != ASN_STRING_UniversalString
				&& etype != ASN_STRING_UTF8String
				&& etype != ASN_STRING_BMPString;
		}
		return asn1f_time_kind(etype) >= 0;
	}
}

static int
refuse_tuple(arg_t *arg, int lineno, asn1p_expr_type_e etype,
		const asn1p_value_t *v) {
	const char *text = asn1f_printable_value(
		(asn1p_value_t *)(uintptr_t)v);
	if(!first_report(arg, lineno, text))
		return -1;
	if((etype & ASN_STRING_MASK) || etype == ASN_STRING_ObjectDescriptor)
		FATAL("Value %s at line %d is not a value of %s: a %s is for "
		      "%s only (X.680 41.8)", text, lineno,
		      ASN_EXPR_TYPE2STR(etype),
		      v->type == ATV_TUPLE ? "Tuple" : "Quadruple",
		      v->type == ATV_TUPLE ? "IA5String"
		      : "UniversalString, UTF8String and BMPString");
	else {
		const asn1p_expr_t *of = arg->expr->Identifier
			? 0 : arg->expr->parent_expr;
		const char *kw = of && of->expr_type == ASN_CONSTR_SET_OF
			? "SET OF" : of && of->expr_type == ASN_CONSTR_SEQUENCE_OF
			? "SEQUENCE OF" : 0;
		char hint[160] = "";
		/* a list written for the SET OF / SEQUENCE OF itself */
		if(kw)
			snprintf(hint, sizeof(hint), " (a constraint written "
				 "after \"%s %s\" applies to %s, X.680 51.2)",
				 kw, ASN_EXPR_TYPE2STR(etype),
				 ASN_EXPR_TYPE2STR(etype));
		FATAL("Value %s is not a value of %s at line %d: a %s is a "
		      "character of a string (X.680 41.8, 51.2.2)%s", text,
		      ASN_EXPR_TYPE2STR(etype), lineno,
		      v->type == ATV_TUPLE ? "Tuple" : "Quadruple", hint);
	}
	return -1;
}

/* The numbers of a SIZE constraint are INTEGER values (X.680 51.5) */
static int
check_size_tuples(arg_t *arg, const asn1p_constraint_t *ct) {
	const asn1p_value_t *v[3] = { 0, 0, 0 };
	const asn1p_expr_t *e;
	unsigned int i;

	v[0] = ct->value;
	v[1] = ct->range_start;
	v[2] = ct->range_stop;
	for(e = arg->expr; e; e = e->parent_expr)
		if(e->lhs_params && e->spec_index < 0) return 0;
	for(i = 0; i < 3; i++)
		if(v[i] && tuple_of_no_value(ASN_BASIC_INTEGER, v[i]))
			return refuse_tuple(arg, ct->_lineno,
				ASN_BASIC_INTEGER, v[i]);
	return 0;
}

/*
 * The characters and range ends of a FROM constraint are values of the string
 * type too (X.680 51.7), with the notations of that type only (41.8).
 */
static int
check_from_tuples(arg_t *arg, const asn1p_constraint_t *ct,
		asn1p_expr_type_e etype) {
	const asn1p_value_t *v[3] = { 0, 0, 0 };
	const asn1p_expr_t *e;
	unsigned int i;

	if(!(etype & ASN_STRING_MASK) && etype != ASN_STRING_ObjectDescriptor)
		return 0;
	v[0] = ct->value;
	v[1] = ct->range_start;
	v[2] = ct->range_stop;
	for(e = arg->expr; e; e = e->parent_expr)
		if(e->lhs_params && e->spec_index < 0) return 0;
	for(i = 0; i < 3; i++)
		if(v[i] && tuple_of_no_value(etype, v[i]))
			return refuse_tuple(arg, ct->_lineno, etype, v[i]);
	for(i = 0; i < ct->el_count; i++)
		if(check_from_tuples(arg, ct->elements[i], etype)) return -1;
	return 0;
}

/*
 * The values of a single value or a range constraint of the type `etype`.
 * A parameterized definition is not judged (its names may be its parameters);
 * its instances are, with the actual parameters in their places.
 */
static int
check_value_kinds(arg_t *arg, const asn1p_constraint_t *ct,
		  asn1p_expr_type_e etype) {
	const asn1p_value_t *v[3] = { 0, 0, 0 };
	const asn1p_expr_t *e;
	unsigned int i;

	if(ct->type == ACT_EL_VALUE) {
		v[0] = ct->value;
	} else if(ct->type == ACT_EL_RANGE || ct->type == ACT_EL_LLRANGE
		  || ct->type == ACT_EL_RLRANGE || ct->type == ACT_EL_ULRANGE) {
		v[1] = ct->range_start;
		v[2] = ct->range_stop;
	}
	for(e = arg->expr; e; e = e->parent_expr)
		if(e->lhs_params && e->spec_index < 0) return 0;
	/*
	 * Only within FROM (X.680 51.4.2, Table 11). A value set is not judged
	 * here but where a type constraint takes its values: in FROM (V) they
	 * are a permitted alphabet.
	 */
	if(v[1] && (etype & ASN_STRING_MASK)
	   && arg->expr->meta_type != AMT_VALUESET) {
		if(first_report(arg, ct->_lineno, "range of a string"))
			FATAL("A value range at line %d is not applicable to %s: "
			      "it is for the characters of a FROM constraint only "
			      "(X.680 51.4.2)", ct->_lineno,
			      ASN_EXPR_TYPE2STR(etype));
		return -1;
	}
	for(i = 0; i < 3; i++) {
		if(v[i] && tuple_of_no_value(etype, v[i]))
			return refuse_tuple(arg, ct->_lineno, etype, v[i]);
		if(!v[i] || asn1f_value_of_kind(arg, etype, v[i])) continue;
		/*
		 * Written directly, these are refused by the check of the
		 * values against the parent type, which says more.
		 */
		if(!in_inner_constraint
		   && (etype == ASN_BASIC_BOOLEAN || etype == ASN_BASIC_INTEGER
		       || etype == ASN_BASIC_ENUMERATED || etype == ASN_BASIC_REAL
		       || (etype & ASN_STRING_MASK))
		   && (v[i]->type == ATV_REAL || v[i]->type == ATV_NULL
		       || v[i]->type == ATV_UNPARSED || v[i]->type == ATV_TUPLE
		       || v[i]->type == ATV_QUADRUPLE || v[i]->type == ATV_VALUESET
		       || v[i]->type == ATV_CHOICE_IDENTIFIER))
			continue;
		const char *text = asn1f_printable_value(
			(asn1p_value_t *)(uintptr_t)v[i]);
		if(first_report(arg, ct->_lineno, text))
			FATAL("Value %s at line %d is not a value of %s "
			      "(X.680 51.2.1, 51.2.2)", text, ct->_lineno,
			      ASN_EXPR_TYPE2STR(etype));
		return -1;
	}
	if(v[0] && v[0]->type == ATV_OPEN_TYPE) {
		if(asn1f_check_open_type_value(arg, v[0], ct->_lineno)) return -1;
	}
	return 0;
}

/*
 * WITH COMPONENT is for SEQUENCE OF and SET OF (X.680 51.8.4); the inner
 * constraint of REAL is WITH COMPONENTS (21.5).
 */
/* The name of the type, or of the one which an unnamed element is in */
static const char *
owner_of(const asn1p_expr_t *e) {
	while(e && !e->Identifier) e = e->parent_expr;
	return e ? e->Identifier : "?";
}

static int
refuse_real_wcomp(arg_t *arg, const asn1p_constraint_t *ct,
		asn1p_expr_type_e etype) {
	unsigned int i;

	if(etype != ASN_BASIC_REAL) return 0;
	/* its components are those of the associated type (X.680 21.5) */
	for(i = 0; ct->type == ACT_CT_WCOMPS && i < ct->el_count; i++) {
		const asn1p_value_t *v = ct->elements[i]->value;
		const char *name;
		if(!v || v->type != ATV_REFERENCED) continue;
		name = asn1p_ref_string(v->value.reference);
		if(!strcmp(name, "mantissa") || !strcmp(name, "base")
		   || !strcmp(name, "exponent"))
			continue;
		if(first_report(arg, ct->_lineno, name))
			FATAL("%s at line %d: \"%s\" is no component of REAL, "
			      "which has mantissa, base and exponent "
			      "(X.680 21.5)", owner_of(arg->expr),
			      ct->_lineno, name);
		return -1;
	}
	if(ct->type != ACT_CT_WCOMP)
		return 0;
	if(first_report(arg, ct->_lineno, "WITH COMPONENT"))
		FATAL("%s at line %d: WITH COMPONENT is applied to REAL, "
		      "but only a SEQUENCE OF or SET OF has an inner type; "
		      "REAL takes WITH COMPONENTS (X.680 51.8.4)",
		      owner_of(arg->expr), ct->_lineno);
	return -1;
}

/* check_value_kinds() of the values written in a constraint left unresolved */
static int
check_written_kinds(arg_t *arg, const asn1p_constraint_t *ct,
		    asn1p_expr_type_e etype) {
	unsigned int i;
	int rvalue = 0;

	if(ct && ct->type == ACT_CT_FROM)
		return check_from_tuples(arg, ct, etype);
	if(ct && refuse_real_wcomp(arg, ct, etype)) return -1;
	if(!ct || ct->type == ACT_CT_WCOMP || ct->type == ACT_CT_WCOMPS
	   || ct->type == ACT_CT_SIZE || ct->type == ACT_CA_CRC)
		return 0;
	if(check_value_kinds(arg, ct, etype)) rvalue = -1;
	for(i = 0; i < ct->el_count; i++)
		if(check_written_kinds(arg, ct->elements[i], etype)) rvalue = -1;
	return rvalue;
}

/* The name in "a | b", where the element is a plain name of a type or set */
static const asn1p_ref_t *
plain_element_name(const asn1p_constraint_t *ct) {
	const asn1p_value_t *v = ct->containedSubtype;
	const asn1p_expr_t *t;

	if(ct->type != ACT_EL_TYPE || !v) return NULL;
	if(v->type == ATV_REFERENCED)
		return v->pspecs ? NULL : v->value.reference;
	if(v->type != ATV_TYPE) return NULL;
	t = v->value.v_type;
	return t->expr_type == A1TC_REFERENCE && !t->rhs_pspecs
		&& !t->constraints && !t->selection ? t->reference : NULL;
}

/*
 * "T | T", "T ^ T" and "(T) (T)" are T.  Each element gets a copy of the values of T,
 * so a chain of such names would double the work with each link.
 */
static void
drop_repeated_names(asn1p_constraint_t *ct) {
	unsigned i, j, k;

	for(i = 0; i < ct->el_count; i++) {
		const asn1p_ref_t *a = plain_element_name(ct->elements[i]);
		if(!a) continue;
		for(j = i + 1; j < ct->el_count; ) {
			const asn1p_ref_t *b =
				plain_element_name(ct->elements[j]);
			if(!b || a->module != b->module
			   || a->comp_count != b->comp_count) {
				j++;
				continue;
			}
			for(k = 0; k < (unsigned)a->comp_count; k++)
				if(strcmp(a->components[k].name,
					  b->components[k].name))
					break;
			if(k < (unsigned)a->comp_count) {
				j++;
				continue;
			}
			asn1p_constraint_free(ct->elements[j]);
			memmove(&ct->elements[j], &ct->elements[j + 1],
				(--ct->el_count - j) * sizeof(ct->elements[0]));
		}
	}
}

/* A number written where a value of an ENUMERATED type stands */
static int
number_for_enumerator(arg_t *arg, const asn1p_value_t *v, int lineno) {
	static struct {
		const asn1p_module_t *mod;
		int line;
		asn1c_integer_t number;
	} said[32];
	static unsigned int next;
	unsigned int i;
	if(!v || v->type != ATV_INTEGER || v->enum_name) return 0;
	/* a set is resolved more than once: say it once */
	for(i = 0; i < sizeof(said) / sizeof(said[0]); i++) {
		if(said[i].mod == arg->mod && said[i].line == lineno
		   && said[i].number == v->value.v_integer)
			return 1;
	}
	said[next].mod = arg->mod;
	said[next].line = lineno;
	said[next].number = v->value.v_integer;
	next = (next + 1) % (sizeof(said) / sizeof(said[0]));
	FATAL("%s at line %d: the number %s is written for an ENUMERATED "
	      "type, whose values are its enumerator names (X.680 20.8)",
	      arg->expr->Identifier ? arg->expr->Identifier : "A type", lineno,
	      asn1f_printable_value((asn1p_value_t *)(uintptr_t)v));
	return 1;
}

/* A ValueRange is not applicable to an ENUMERATED type (X.680 51.4.2) */
static int
range_of_enumerated(arg_t *arg, const asn1p_constraint_t *ct) {
	static const asn1p_module_t *said_mod;
	static int said_line;
	if(ct->type != ACT_EL_RANGE && ct->type != ACT_EL_LLRANGE
	   && ct->type != ACT_EL_RLRANGE && ct->type != ACT_EL_ULRANGE)
		return 0;
	/* a set is resolved more than once: say it once */
	if(said_mod != arg->mod || said_line != ct->_lineno) {
		said_mod = arg->mod;
		said_line = ct->_lineno;
		FATAL("%s at line %d: a value range is not applicable to an "
		      "ENUMERATED type (X.680 51.4.2)",
		      arg->expr->Identifier ? arg->expr->Identifier : "A type",
		      ct->_lineno);
	}
	return 1;
}

int
asn1f_check_enumerator_numbers(arg_t *arg, const asn1p_constraint_t *ct) {
	unsigned int i;
	int bad = 0;
	if(!ct || ct->type == ACT_CT_SIZE || ct->type == ACT_CT_WCOMP
	   || ct->type == ACT_CT_WCOMPS)
		return 0;
	bad |= range_of_enumerated(arg, ct);
	bad |= number_for_enumerator(arg, ct->value, ct->_lineno);
	bad |= number_for_enumerator(arg, ct->range_start, ct->_lineno);
	bad |= number_for_enumerator(arg, ct->range_stop, ct->_lineno);
	for(i = 0; i < ct->el_count; i++)
		bad |= asn1f_check_enumerator_numbers(arg, ct->elements[i]);
	return bad ? -1 : 0;
}

/*
 * Can (name) be seen from (mod): assigned there, listed in its IMPORTS, or
 * assigned in a module which IMPORTS names, where a name may be taken from
 * without being listed?
 */
static int
name_seen_from(arg_t *arg, asn1p_module_t *mod, const char *name) {
	asn1p_module_t *saved = arg->mod;
	asn1p_xports_t *xp;
	asn1p_expr_t *tc;
	int seen;

	if(!mod) return 0;
	seen = asn1f_lookup_in_module(mod, name) != NULL;
	TQ_FOR(xp, &(mod->imports), xp_next) {
		asn1p_module_t *from;
		TQ_FOR(tc, &(xp->xp_members), next) {
			if(!strcmp(tc->Identifier, name)) seen = 1;
		}
		if(seen) break;
		arg->mod = mod;
		from = asn1f_lookup_module(arg, xp->fromModuleName,
			xp->identifier.oid);
		arg->mod = saved;
		if(from && asn1f_lookup_in_module(from, name)) seen = 1;
	}
	return seen;
}

/*
 * A name of a list of characters which is no parameter and cannot be seen
 * where it is written (X.680 14.4): in a permitted alphabet, which would be
 * dropped as a whole, it is not left unknown. A name of the body of a
 * parameterized definition is seen from the module of the definition, one of
 * an actual parameter from the module of the instance.
 */
static int
charlist_name_unseen(arg_t *arg, const asn1p_constraint_t *ct,
		const char *name) {
	const asn1p_expr_t *expr;
	int i;

	if(strchr(name, '.')) return 0;
	for(expr = arg->expr; expr; expr = expr->parent_expr) {
		if(!expr->lhs_params) continue;
		for(i = 0; i < expr->lhs_params->params_count; i++) {
			const char *dummy = expr->lhs_params->params[i].argument;
			if(dummy && !strcmp(dummy, name)) return 0;
		}
	}
	return !name_seen_from(arg, ct->module, name)
		&& !name_seen_from(arg, arg->mod, name);
}

int
asn1constraint_resolve(arg_t *arg, asn1p_constraint_t *ct, asn1p_expr_type_e etype, enum asn1p_constraint_type_e effective_type) {
	enum asn1p_constraint_type_e real_constraint_type;
	unsigned int el;
	int rvalue = 0;
	int ret;

	DEBUG("(\"%s\")", arg->expr->Identifier);

	if(!ct) return 0;

	/* An object set with set arithmetic is evaluated unresolved */
	if(asn1f_object_set_is_arithmetic(arg, ct))
		return 0;

	if(ct->type == ACT_CA_UNI || ct->type == ACT_CA_INT
	   || ct->type == ACT_CA_SET)
		drop_repeated_names(ct);

	/* Don't touch information object classes */
	switch(ct->type) {
	case ACT_CT_SIZE:
	case ACT_CT_FROM:
		if(effective_type && effective_type != ct->type) {
			FATAL("%s at line %d: "
				"Incompatible nested %s within %s",
				arg->expr->Identifier, ct->_lineno,
				asn1p_constraint_type2str(ct->type),
				asn1p_constraint_type2str(effective_type)
			);
		}
		effective_type = ct->type;
		break;
	case ACT_CT_WCOMP:
	case ACT_CT_WCOMPS:
		if(etype == ASN_BASIC_REAL) {
			/* not the name of the component, its constraint */
			for(el = 0; el < ct->el_count; el++) {
				unsigned int i;
				for(i = 0; i < ct->elements[el]->el_count; i++)
					if(resolve_real_component(arg,
						   ct->elements[el]->elements[i]))
						rvalue = -1;
			}
		}
		if(refuse_real_wcomp(arg, ct, etype)) rvalue = -1;
		return rvalue;
	case ACT_CA_CRC:
		return 0;
	default:
		break;
	}

	real_constraint_type = effective_type ? effective_type : ct->type;

	if(etype != A1TC_INVALID) {

		ret = asn1constraint_compatible(etype, real_constraint_type,
				arg->flags & A1F_EXTENDED_SizeConstraint);
		switch(ret) {
		case -1:	/* If unknown, assume OK. */
		case  1:
			break;
		case 0:
		default:
			FATAL("%s at line %d: "
				"Constraint type %s is not applicable to %s",
				arg->expr->Identifier, ct->_lineno,
				asn1p_constraint_type2str(real_constraint_type),
				ASN_EXPR_TYPE2STR(etype)
			);
			rvalue = -1;
			break;
		}
	} else {
		WARNING("%s at line %d: "
			"Constraints ignored: Unresolved parent type",
			arg->expr->Identifier, arg->expr->_lineno);
	}

	if(ct->type == ACT_CT_PATTERN && ct->value
	   && ct->value->type == ATV_STRING
	   && asn1f_pattern_validate(
		(const char *)ct->value->value.string.buf,
		(size_t)ct->value->value.string.size)) {
		FATAL("%s at line %d: Invalid PATTERN regular expression (X.680 Annex A)",
		      arg->expr->Identifier ? arg->expr->Identifier : "?",
		      ct->_lineno);
		rvalue = -1;
	}

	/*
	 * Resolve all possible references, wherever they occur.
	 */
	if(ct->encoding) {
		ret = ct->module && ct->module != arg->mod
			? WITH_MODULE(ct->module, constraint_encoding_is_oid(arg, ct))
			: constraint_encoding_is_oid(arg, ct);
		if(!ret) {
			FATAL("%s at line %d: ENCODED BY requires an OBJECT IDENTIFIER "
			      "value (X.682 11.2)",
			      arg->expr->Identifier ? arg->expr->Identifier : "?",
			      ct->_lineno);
		}
		if(ret <= 0) rvalue = -1;
	}
	if(ct->containedSubtype) {
		ret = constraint_type_resolve(arg, ct, etype, effective_type);
		RET2RVAL(ret, rvalue);
	}
	if(ct->value && ct->value->type == ATV_REFERENCED) {
		if(asn1f_keep_object_name(arg, ct)) return -1;
        ret = constraint_value_resolve(arg, &ct->value, real_constraint_type);
        RET2RVAL(ret, rvalue);
	}
	if(ct->range_start && ct->range_start->type == ATV_REFERENCED) {
        ret = constraint_value_resolve(arg, &ct->range_start,
                                       real_constraint_type);
        RET2RVAL(ret, rvalue);
	}
	if(ct->range_stop && ct->range_stop->type == ATV_REFERENCED) {
        ret = constraint_value_resolve(arg, &ct->range_stop,
                                       real_constraint_type);
        RET2RVAL(ret, rvalue);
	}
	/*
	 * The value of an enumerated type is an identifier (X.680 20.8).  A
	 * name which became its number is kept with it.
	 */
	if(etype == ASN_BASIC_ENUMERATED && !effective_type
	   && (number_for_enumerator(arg, ct->value, ct->_lineno)
	       | number_for_enumerator(arg, ct->range_start, ct->_lineno)
	       | number_for_enumerator(arg, ct->range_stop, ct->_lineno)))
		rvalue = -1;
	if(etype == ASN_BASIC_ENUMERATED && !effective_type
	   && range_of_enumerated(arg, ct))
		rvalue = -1;
	if(effective_type && ct->value && ct->value->type == ATV_OPEN_TYPE) {
		/* SIZE and FROM are not of an open type (X.680 51.2.2) */
		FATAL("A value Type : Value at line %d in a %s "
		      "(X.680 51.2.2)",
		      ct->_lineno, asn1p_constraint_type2str(effective_type));
		rvalue = -1;
	}
	/* Values in SIZE and FROM are not of this type */
	if(!effective_type) {
		ret = check_value_kinds(arg, ct, etype);
		RET2RVAL(ret, rvalue);
	}
	if(ct->type == ACT_CT_FROM) {
		ret = check_from_tuples(arg, ct, etype);
		RET2RVAL(ret, rvalue);
	}
	if(effective_type == ACT_CT_SIZE) {
		ret = check_size_tuples(arg, ct);
		RET2RVAL(ret, rvalue);
	}
	if((etype & ASN_STRING_MASK) && effective_type != ACT_CT_SIZE
	   && ct->type == ACT_EL_VALUE && ct->value
	   && ct->value->type == ATV_UNPARSED) {
		asn1p_value_t string = {0};
		int result = asn1f_charlist_string(arg, ct->value, etype, &string);
		if(result == 1) {
			asn1p_value_t *value = asn1p_value_frombuf(
				(char *)string.value.string.buf, string.value.string.size, 0);
			if(!value) {
				free(string.value.string.buf);
				return -1;
			}
			asn1p_value_free(ct->value);
			ct->value = value;
		} else if(result == 0
			  || (result == -3
			      && (arg->expr->meta_type != AMT_VALUESET
				  || arg->expr->lhs_params)
			      && !(effective_type == ACT_CT_FROM
				   && charlist_name_unseen(arg, ct,
				       (const char *)string.value.string.buf)))) {
			/*
			 * An undefined name in the constraint of a type is left
			 * unknown: the template of a parameterized type may name
			 * values of its own module (tests 750, 757d).
			 */
			if(result == -3) free(string.value.string.buf);
			ct->value->unresolved_charlist = 1;
		} else if(result == -3) {
			FATAL("Value %s at line %d names \"%s\", which is not a "
			      "defined value (X.680 41.8, 41.11)",
			      asn1f_printable_value(ct->value), ct->_lineno,
			      (const char *)string.value.string.buf);
			free(string.value.string.buf);
			rvalue = -1;
		} else if(result == -4) {
			FATAL("Value %s at line %d has a Quadruple outside the Basic "
			      "Multilingual Plane, which a BMPString does not have "
			      "(X.680 41.15)",
			      asn1f_printable_value(ct->value), ct->_lineno);
			rvalue = -1;
		} else if(result == -1) {
			FATAL("Value %s at line %d uses a Quadruple or Tuple of a "
			      "kind its string type does not allow (X.680 41.8)",
			      asn1f_printable_value(ct->value), ct->_lineno);
			rvalue = -1;
		} else {
			FATAL("Value %s at line %d is not a CharacterStringList "
			      "(X.680 41.8)",
			      asn1f_printable_value(ct->value), ct->_lineno);
			rvalue = -1;
		}
	}
	if(etype == ASN_BASIC_REAL) {
		/*
		 * X.680 51.4.2: any value of REAL is a value or a bound, also
		 * { mantissa M, base B, exponent E } (21.5, 21.6)
		 */
		if(ct->value && ct->value->type == ATV_UNPARSED) {
			ret = constraint_real_bound(arg, ct->value, ct->_lineno);
			RET2RVAL(ret, rvalue);
		}
		if(ct->range_start && ct->range_start->type == ATV_UNPARSED) {
			ret = constraint_real_bound(arg, ct->range_start, ct->_lineno);
			RET2RVAL(ret, rvalue);
		}
		if(ct->range_stop && ct->range_stop->type == ATV_UNPARSED) {
			ret = constraint_real_bound(arg, ct->range_stop, ct->_lineno);
			RET2RVAL(ret, rvalue);
		}
	}
	if (ct->value && ct->value->type == ATV_UNPARSED && etype == A1TC_CLASSDEF) {
		ret = constraint_object_resolve(arg, ct->value);
		RET2RVAL(ret, rvalue);
	}

    /*
     * Proceed recursively.
     */

    for(el = 0; el < ct->el_count; el++) {
        ret = asn1constraint_resolve(arg, ct->elements[el], etype,
                                     effective_type);
        RET2RVAL(ret, rvalue);
    }

    return rvalue;
}

static void
_remove_extensions(arg_t *arg, asn1p_constraint_t *ct, int forgive_last) {
	unsigned int i;

	if(!ct) return;

	/*
	 * The "..." that starts a PartialSpecification (X.680 51.8.5) is not an
	 * extension marker, and the inner constraints are no root of anything.
	 */
	if(ct->type == ACT_CT_WCOMP || ct->type == ACT_CT_WCOMPS) return;

	for(i = 0; i < ct->el_count; i++) {
		if(ct->elements[i]->type == ACT_EL_EXT)
			break;
		if(forgive_last && ct->type == ACT_CA_SET
			&& i + 1 == ct->el_count)
			return;
		_remove_extensions(arg, ct->elements[i], 0);
	}

	/* Remove the elements at and after the extensibility mark */
	for(; i < ct->el_count; ct->el_count--) {
		asn1p_constraint_t *rm;
		rm = ct->elements[ct->el_count-1];
		asn1p_constraint_free(rm);
	}

	if(i < ct->el_size)
		ct->elements[i] = 0;
}

void
asn1constraint_strip_extensions(arg_t *arg, asn1p_constraint_t *ct) {
	_remove_extensions(arg, ct, 0);
}

static asn1p_ref_t *
get_reference_from(asn1p_constraint_t *ct) {
    if(ct->containedSubtype->type == ATV_REFERENCED) {
        return ct->containedSubtype->value.reference;
    } else if(ct->containedSubtype->type == ATV_TYPE) {
        if(ct->containedSubtype->value.v_type->expr_type == A1TC_REFERENCE) {
            return ct->containedSubtype->value.v_type->reference;
        }
    }
    return NULL;
}

/*
 * The built-in type a type is derived from, by tagging and subtyping, as a
 * number that is the same for the types that are one built-in type, and 0
 * for what is not judged here (an unknown or unresolved type, ANY, an open
 * type, a class field type, an instance of a parameterized type, ...).
 * One type: the time types, which are defined as subtypes of TIME (X.680
 * 38.4.1 to 38.4.4), and the restricted character string types together with
 * UTCTime, GeneralizedTime and ObjectDescriptor, which are defined as tagged
 * VisibleString and GraphicString (46.3, 47.3, 48.3). Whether two different
 * restricted character string types are one built-in type for 51.3.2 is not
 * decided by the clauses (an existing test takes IA5String (INCLUDES
 * NumericString)): such a pair is accepted. Every other pair of named
 * built-in types is two types; the members of two SEQUENCE types are no
 * concern.
 */
static int
contained_family(asn1p_expr_type_e t) {
    switch(t) {
    case ASN_BASIC_UTCTime:
    case ASN_BASIC_GeneralizedTime:
        return ASN_STRING_VisibleString;
    case ASN_BASIC_TIME:
    case ASN_BASIC_DATE:
    case ASN_BASIC_TIME_OF_DAY:
    case ASN_BASIC_DATE_TIME:
    case ASN_BASIC_DURATION:
        return ASN_BASIC_TIME;
    case ASN_BASIC_BOOLEAN:
    case ASN_BASIC_NULL:
    case ASN_BASIC_INTEGER:
    case ASN_BASIC_REAL:
    case ASN_BASIC_ENUMERATED:
    case ASN_BASIC_BIT_STRING:
    case ASN_BASIC_OCTET_STRING:
    case ASN_BASIC_OBJECT_IDENTIFIER:
    case ASN_BASIC_RELATIVE_OID:
    case ASN_BASIC_EXTERNAL:
    case ASN_BASIC_EMBEDDED_PDV:
    case ASN_BASIC_CHARACTER_STRING:
    case ASN_CONSTR_SEQUENCE:
    case ASN_CONSTR_SET:
    case ASN_CONSTR_CHOICE:
    case ASN_CONSTR_SEQUENCE_OF:
    case ASN_CONSTR_SET_OF:
        return (int)t;
    default:
        if(t & ASN_STRING_MASK)
            return ASN_STRING_VisibleString;
        return 0;
    }
}

/*
 * X.680 51.3.2: the type of a contained subtype is derived from the same
 * built-in type as the parent type. One error for a mistake: the element
 * becomes a set of constraints that has no more to say.
 */
static int
contained_type_check(arg_t *arg, asn1p_constraint_t *ct, asn1p_expr_t *rtype,
                     asn1p_expr_type_e etype,
                     enum asn1p_constraint_type_e effective) {
    arg_t tmparg;
    asn1p_expr_t *term;
    asn1p_expr_type_e parent = effective == ACT_CT_SIZE ? ASN_BASIC_INTEGER : etype;
    int pf, cf;
    char cname[256];

    if(!rtype || (rtype->meta_type != AMT_TYPE && rtype->meta_type != AMT_TYPEREF)
       || rtype->lhs_params)
        return 0;
    pf = contained_family(parent);
    if(!pf) return 0;
    tmparg = *arg;
    tmparg.expr = rtype;
    tmparg.mod = rtype->module ? rtype->module : arg->mod;
    term = asn1f_find_terminal_type(&tmparg, rtype);
    if(!term || term->meta_type != AMT_TYPE || term->lhs_params) return 0;
    cf = contained_family(term->expr_type);
    if(!cf || cf == pf) return 0;
    if(get_reference_from(ct))
        snprintf(cname, sizeof(cname), "%s (%s)",
                 asn1f_printable_reference(get_reference_from(ct)),
                 ASN_EXPR_TYPE2STR(term->expr_type));
    else
        snprintf(cname, sizeof(cname), "%s", ASN_EXPR_TYPE2STR(term->expr_type));
    FATAL("%s at line %d: %s is not a contained subtype of %s: it is not "
          "derived from the same built-in type as the parent type "
          "(X.680 51.3.2)",
          owner_name(arg->expr), ct->_lineno, cname,
          effective == ACT_CT_SIZE ? "the INTEGER of a SIZE"
                                   : ASN_EXPR_TYPE2STR(parent));
    arg->expr->_mark |= TM_BROKEN;
    ct->type = ACT_CA_SET;
    ct->_contained_subtype = 1;
    asn1p_value_free(ct->containedSubtype);
    ct->containedSubtype = NULL;
    return -1;
}

/* The module of the objects written in braces in a copy of a constraint */
static void
note_object_writer(asn1p_constraint_t *ct, asn1p_module_t *mod) {
	unsigned int i;

	if(!ct) return;
	if(ct->type == ACT_EL_VALUE && ct->value
	   && ct->value->type == ATV_UNPARSED && !ct->value->unparsed_module)
		ct->value->unparsed_module = mod;
	for(i = 0; i < ct->el_count; i++)
		note_object_writer(ct->elements[i], mod);
}

static int
constraint_type_resolve(arg_t *arg, asn1p_constraint_t *ct,
                        asn1p_expr_type_e etype,
                        enum asn1p_constraint_type_e effective) {
    asn1p_constraint_t *ct_expr;
    const char *settings = NULL;
    int ret;
    asn1p_expr_t *rtype = (asn1p_expr_t *)0;

    DEBUG("(\"%s\")", asn1f_printable_value(ct->containedSubtype));

    if(ct->containedSubtype->type == ATV_VALUESET) {
        ct_expr = ct->containedSubtype->value.constraint;
        DEBUG("Found %s in constraints", "ValueSet");
    } else if(ct->containedSubtype->type == ATV_TYPE
              && ct->containedSubtype->value.v_type->rhs_pspecs
              && arg->expr->ioc_table && arg->expr->ioc_table->state == 2) {
        /*
         * A parameterized information object set used in an object set
         * (X.683 8.1): the set was evaluated from this element, there is
         * nothing to substitute in it.
         */
        return 0;
    } else if(get_reference_from(ct)) {
        arg_t tmparg;

        /* the values of the value set are here already */
        if(ct->_contained_subtype) return 0;

        asn1p_value_t *subtype = ct->containedSubtype;
        {
            /*
             * An element of a value set or of a subtype constraint is a
             * value, a value set or a type (X.680 51.2, 51.3): the name of
             * an information object set or object, which has parameters or
             * not (X.683 9.2, 9.3, 9.4), is none of them.
             */
            asn1p_expr_t *gov;
            int kind;
            int is_vs = arg->expr->meta_type == AMT_VALUESET;
            if(is_vs && (arg->expr->_mark & TM_BROKEN)) return -1;
            gov = asn1f_find_terminal_type(arg, arg->expr);
            /* "obj.&o", "Set.&Os" in an object set (X.681 12.10, 15):
             * read with the set, no name of a value or a type */
            if(gov && gov->meta_type == AMT_OBJECTCLASS) {
                const asn1p_ref_t *r = get_reference_from(ct);
                for(size_t i = 1; i < r->comp_count && i <= 2; i++)
                    if(r->components[i].name[0] == '&') return 0;
            }
            kind = (gov && gov->meta_type != AMT_OBJECTCLASS
                    && (is_vs || !arg->expr->ioc_table))
                   ? asn1f_ref_names_object_or_set(arg, get_reference_from(ct))
                   : 0;
            if(kind && (arg->expr->_mark & TM_BROKEN)) return -1;
            if(kind) {
                FATAL("\"%s\" at line %d is an information object%s, not a "
                      "value set or a type: it cannot be an element of the "
                      "%s %s (X.680 16.7, 51.2, X.683 9.2, 9.3)",
                      asn1f_printable_reference(get_reference_from(ct)),
                      ct->_lineno, kind == 1 ? " set" : "",
                      is_vs ? "value set" : "constraint of",
                      owner_name(arg->expr));
                arg->expr->_mark |= TM_BROKEN;
                return -1;
            }
        }
        asn1p_expr_t *actuals = subtype->type == ATV_TYPE
            ? subtype->value.v_type->rhs_pspecs : NULL;
        rtype = asn1f_lookup_symbol(arg, actuals ? actuals : arg->expr->rhs_pspecs,
                                   get_reference_from(ct));
        if(!rtype) {
            /* Refused actual parameters: that error was said. */
            const asn1p_expr_t *used = actuals ? actuals
                                               : arg->expr->rhs_pspecs;
            if(used && (used->_mark & TM_BROKEN)) return -1;
            FATAL(
                "Cannot find type \"%s\" in constraints "
                "at line %d",
                asn1f_printable_value(ct->containedSubtype), ct->_lineno);
            return -1;
        }

        tmparg = *arg;
        tmparg.expr = rtype;
        tmparg.mod = rtype->module;
        /* the names of its constraint are those of its module, not of the
         * module which refers to it */
        if(tmparg.mod != arg->mod)
            tmparg.ns = asn1_namespace_new_from_module(tmparg.mod, 1);
        ret = asn1constraint_pullup(&tmparg);
        if(tmparg.ns != arg->ns) {
            asn1_namespace_free(tmparg.ns);
            tmparg.ns = arg->ns;
        }
        if(ret) return ret;
        ret = contained_type_check(arg, ct, rtype, etype, effective);
        if(ret) return ret;

        if(rtype->ioc_table
           && !(arg->expr->ioc_table && arg->expr->ioc_table->state == 2)) {
            if(!arg->expr->ioc_table)
                arg->expr->ioc_table = asn1p_ioc_table_new();
            asn1p_ioc_table_append(arg->expr->ioc_table, rtype->ioc_table);
            asn1p_value_free(ct->containedSubtype);
            ct->containedSubtype = NULL;
        }

        if(etype == ASN_BASIC_TIME) {
            /*
             * A useful time type is TIME with a SETTINGS constraint (X.680
             * 38.4.1 to 38.4.4), and the contained subtype stands for all of
             * its values (51.3.2, J.7.4 NOTE).
             */
            asn1p_expr_t *term = asn1f_find_terminal_type(&tmparg, rtype);
            if(term) settings = asn1f_time_type_settings(term->expr_type);
        }
        ct_expr = rtype->combined_constraints;
        if(!ct_expr && !settings) return 0;
    } else if(ct->containedSubtype->type == ATV_TYPE
              && ct->containedSubtype->value.v_type
              && ct->containedSubtype->value.v_type->meta_type == AMT_TYPE
              && !ct->containedSubtype->value.v_type->rhs_pspecs) {
        /*
         * A built-in type written in place (X.680 51.3.1, "Includes" may be
         * empty): its values are those of a type assignment of the same
         * type, which a reference to it would name.
         */
        arg_t tmparg;

        rtype = ct->containedSubtype->value.v_type;
        tmparg = *arg;
        tmparg.expr = rtype;
        tmparg.mod = rtype->module ? rtype->module : arg->mod;
        ret = asn1constraint_pullup(&tmparg);
        if(ret) return ret;
        ret = contained_type_check(arg, ct, rtype, etype, effective);
        if(ret) return ret;
        /*
         * X.680 51.3.2: the values of the parent which are also in the type.
         * Of a constructed type or ENUMERATED written here the components and
         * items are not compared, which admits more values.
         */
        if(etype != ASN_TYPE_ANY && TQ_FIRST(&(rtype->members))
           && ((rtype->expr_type & ASN_CONSTR_MASK)
               || rtype->expr_type == ASN_BASIC_ENUMERATED)
           && first_report(arg, ct->_lineno, "type written"))
            WARNING("The type written in the constraint at line %d is not "
                    "checked in full (X.680 51.3.2)", ct->_lineno);
        if(etype == ASN_BASIC_TIME) {
            const char *tset = asn1f_time_type_settings(rtype->expr_type);
            if(tset) settings = tset;
        }
        ct_expr = rtype->combined_constraints;
        if(!ct_expr && !settings) return 0;
    } else {
        FATAL("Unsupported constraint kind %s at line %d",
              asn1f_printable_value(ct->containedSubtype), ct->_lineno);
        return -1;
    }

    /*
     * X.680 51.6: in the constraint of an open type a type which is not one
     * restricts the values to those of the type (a type constraint): there
     * are no values to pull up, the type is checked (asn1c_inner.c).
     */
    if(etype == ASN_TYPE_ANY && rtype) {
        arg_t tmparg = *arg;
        asn1p_expr_t *term;
        tmparg.expr = rtype;
        if(rtype->module) tmparg.mod = rtype->module;
        term = asn1f_find_terminal_type(&tmparg, rtype);
        if(term && term->expr_type != ASN_TYPE_ANY) return 0;
    }

    /*
     * The values are pulled up below, -E -F prints what was written: the
     * type or value set (X.680 51.3).
     */
    if(ct->containedSubtype && !ct->written) {
        ct->written = asn1p_value_clone(ct->containedSubtype);
        if(!ct->written) return -1;
        ct->_written_subtype = 1;
    }

    if(settings) {
        asn1p_constraint_t *set =
            asn1p_constraint_new(ct->_lineno, ct->module);
        if(!set) return -1;
        set->type = ACT_CT_SETTINGS;
        set->value = asn1p_value_frombuf(strdup(settings),
                                         (int)strlen(settings), 0);
        if(!set->value || asn1p_constraint_insert(ct, set)) {
            asn1p_constraint_free(set);
            return -1;
        }
    }

    if(ct_expr) {
        ct_expr = asn1p_constraint_clone(ct_expr);
        assert(ct_expr);
		/* the objects of a set of another module are still written there */
		if(rtype && rtype->module && rtype->module != arg->mod
		   && !rtype->lhs_params && !rtype->rhs_pspecs) {
			const asn1p_expr_t *cls =
				asn1f_find_terminal_type(arg, arg->expr);
			if(cls && cls->expr_type == A1TC_CLASSDEF)
				note_object_writer(ct_expr, rtype->module);
		}

        _remove_extensions(arg, ct_expr, 0);
    }

    /* Without one, the settings of the built-in type are all there is */
    if(ct_expr && ct_expr->type == ACT_CA_SET) {
        unsigned int i;
        for(i = 0; i < ct_expr->el_count; i++) {
            if(asn1p_constraint_insert(
                ct, ct_expr->elements[i])) {
                asn1p_constraint_free(ct_expr);
                return -1;
            } else {
                ct_expr->elements[i] = 0;
            }
        }
        asn1p_constraint_free(ct_expr);
    } else if(ct_expr) {
        ret = asn1p_constraint_insert(ct, ct_expr);
        assert(ret == 0);
    }

    ct->type = ACT_CA_SET;
    ct->_contained_subtype = 1;

    /* keep constrainedSubtype field for future usage,
       if valueset has not been resolved yet. */
    if(rtype &&
        (rtype->meta_type == AMT_VALUESET) &&
        (!rtype->ioc_table))
        return 0;

    asn1p_value_free(ct->containedSubtype);
    ct->containedSubtype = NULL;

    return 0;
}

static int
constraint_value_resolve(arg_t *arg, asn1p_value_t **value,
                         enum asn1p_constraint_type_e real_ctype) {
    asn1p_expr_t static_expr;
	arg_t tmparg;
	int rvalue = 0;
	int ret;

	DEBUG("(\"%s\", within <%s>)",
		asn1f_printable_value(*value),
		asn1p_constraint_type2str(real_ctype));

	static_expr = *arg->expr;
	static_expr.value = *value;
	static_expr.meta_type = AMT_VALUE;
	tmparg = *arg;
	tmparg.mod = arg->expr->module;
	tmparg.expr = &static_expr;
	/*
	 * A type copied from another module (COMPONENTS OF, a selection, a
	 * DEFAULT Type, an actual parameter) is searched with the names of
	 * that module, not of the one which has the copy (X.680 25.5,
	 * X.683 9.8).
	 */
	if(tmparg.mod != arg->mod
	   && (arg->expr->_mark & (TM_COPIED_FOREIGN | TM_NAMES_HOME)))
		tmparg.ns = asn1_namespace_new_from_module(tmparg.mod, 1);
	ret = asn1f_value_resolve(&tmparg, &static_expr, &real_ctype);
	if(tmparg.ns != arg->ns)
		asn1_namespace_free(tmparg.ns);
	RET2RVAL(ret, rvalue);
	assert(static_expr.value);
	*value = static_expr.value;

	return rvalue;
}

/*
 * Turn the notation { mantissa M, base B, exponent E } of a value of a REAL
 * subtype constraint into the number it stands for, in place (the value is
 * an ATV_UNPARSED, whose text is replaced): ATV_REAL with the double next to
 * it, the digits of a base 10 value that a double does not hold, and for base
 * 2 the exact value M x 2^E (real_b2m), which the constraint checks compare
 * exactly. A text that is another notation is left alone.
 */
static int
constraint_real_bound(arg_t *arg, asn1p_value_t *value, int lineno) {
	double d = 0.0;
	char *text = NULL, *b2m = NULL;
	char *b2e = NULL;
	int ret = asn1f_resolve_real_components(arg, value);
	if(ret) return ret;
	ret = asn1f_real_mantissa_value(value, &d, &text, &b2m, &b2e);

	if(ret == 0) return 0;
	if(ret < 0) {
		FATAL("%s at line %d: the exponent of the REAL value %s is too "
			"large to be judged (X.680 21.5, 51.4.2)",
			arg->expr->Identifier, lineno, asn1f_printable_value(value));
		return -1;
	}
	free(value->value.string.buf);
	memset(&value->value, 0, sizeof(value->value));
	value->type = ATV_REAL;
	value->value.v_double = d;
	value->real_text = text;
	value->real_b2m = b2m;
	value->real_b2e = b2e;
	return 0;
}

/*
 * Is there an "Actual-n" with no module written before it ("N.Actual-n")
 * which the module mod does not define?
 */
static int
has_foreign_actual(asn1p_module_t *mod, const char *text) {
	const char *p;
	for(p = text; (p = strstr(p, "Actual-")); p++) {
		const char *b = p, *e = p;
		char name[64];
		/* the whole name, such as "TaggedActual-35-1" */
		while(b > text && (isalnum((unsigned char)b[-1]) || b[-1] == '-'))
			b--;
		while(isalnum((unsigned char)*e) || *e == '-') e++;
		if(b > text && b[-1] == '.') continue;
		if((size_t)(e - b) >= sizeof(name)) return 1;
		memcpy(name, b, e - b);
		name[e - b] = '\0';
		if(!asn1f_lookup_in_module(mod, name)) return 1;
	}
	return 0;
}

static int
constraint_object_resolve(arg_t *arg, asn1p_value_t *value) {
    asn1p_expr_t tmp_expr = *arg->expr;
	asn1p_expr_t *saved_expr = arg->expr;

	tmp_expr.meta_type = AMT_VALUESET;
	tmp_expr.expr_type = A1TC_REFERENCE;
	tmp_expr.value = value;
	arg->expr = &tmp_expr;

	int mismatches = asn1f_mismatches;
	/*
	 * The names in the object of another module mean what they mean there,
	 * exported or not (X.680 13.13 limits only what IMPORTS may name).
	 */
	asn1p_module_t *writer = value->type == ATV_UNPARSED
		? value->unparsed_module : NULL;
	/*
	 * Not an object made by a parameterized one for another module: the
	 * names of its actual parameters ("Actual-n") belong to that module.
	 */
	if(writer && writer != arg->mod
	   && !strstr((const char *)value->value.string.buf, ASN1F_DEFAULTS)
	   && !has_foreign_actual(writer,
				  (const char *)value->value.string.buf))
		tmp_expr.module = writer;
	else
		writer = NULL;
	if (writer ? WITH_MODULE(writer, asn1f_check_class_object(arg))
		   : asn1f_check_class_object(arg)) {
		arg->expr = saved_expr;
		if (mismatches == asn1f_mismatches)
		FATAL("Parsing ObjectSet %s failed at %d", arg->expr->Identifier,
				arg->expr->_lineno);
		return -1;
	}

	arg->expr = saved_expr;
	return 0;
}


/*
 * Inner subtyping, X.680 51.8 (WITH COMPONENT, WITH COMPONENTS).
 */

static int
inner_is_group(const asn1p_expr_t *v) {
	return (v->marker.flags & EM_EXTENSION_GROUP)
	       || (v->expr_type == ASN_CONSTR_SEQUENCE
		   && v->meta_type == AMT_TYPE
		   && (v->marker.flags & EM_OPTIONAL) == EM_OPTIONAL
		   && v->Identifier == NULL && v->parent_expr
		   && (v->parent_expr->expr_type == ASN_CONSTR_SEQUENCE
		       || v->parent_expr->expr_type == ASN_CONSTR_SET));
}

/*
 * The idx-th component of a SEQUENCE, SET or CHOICE in the order of the
 * type, the members of a [[ ]] group in place of the group itself.
 * *count is the number of components passed so far (start with 0).
 */
static asn1p_expr_t *
inner_nth(asn1p_expr_t *holder, int idx, int *count, int *flags, int in_group,
	  int *pending) {
	asn1p_expr_t *m;

	TQ_FOR(m, &holder->members, next) {
		if(m->expr_type == A1TC_EXTENSIBLE) continue;
		if(m->expr_type == A1TC_COMPONENTS_OF) {
			if(pending) *pending = 1;
			continue;
		}
		if(!in_group && inner_is_group(m)) {
			asn1p_expr_t *r = inner_nth(m, idx, count, flags, 1,
						    pending);
			if(r) return r;
			continue;
		}
		if(*count == idx) {
			int f = 0;
			if((m->marker.flags & EM_DEFAULT) == EM_DEFAULT)
				f |= ASN1F_INNER_DEFAULT;
			else if((m->marker.flags & EM_OPTIONAL) == EM_OPTIONAL)
				f |= ASN1F_INNER_OPTIONAL | ASN1F_INNER_MARKED;
			if(in_group) f |= ASN1F_INNER_GROUP;
			if(flags) *flags = f;
			return m;
		}
		(*count)++;
	}
	return NULL;
}

asn1p_expr_t *
asn1f_inner_component_at(asn1p_expr_t *terminal, int idx, int *flags) {
	int count = 0;
	if(!terminal) return NULL;
	return inner_nth(terminal, idx, &count, flags, 0, NULL);
}

asn1p_expr_t *
asn1f_inner_component(asn1p_expr_t *terminal, const char *name, int *flags,
		      int *index) {
	asn1p_expr_t *m;
	int i;
	for(i = 0; (m = asn1f_inner_component_at(terminal, i, flags)); i++) {
		if(m->Identifier && strcmp(m->Identifier, name) == 0) {
			if(index) *index = i;
			return m;
		}
	}
	return NULL;
}

static int
inner_unready(asn1p_expr_t *terminal) {
	int pending = 0, count = 0;
	(void)inner_nth(terminal, -1, &count, NULL, 0, &pending);
	return pending;
}

static int
inner_is_skipped_type(asn1p_expr_type_e t) {
	switch(t) {
	case ASN_BASIC_REAL:
		return 1;
	default:
		return 0;
	}
}

static int check_written_kinds(arg_t *arg, const asn1p_constraint_t *ct,
		      asn1p_expr_type_e etype);
static int inner_walk(arg_t *arg, asn1p_expr_t *comp, asn1p_expr_t *terminal,
		      asn1p_constraint_t *ct, int report);

/*
 * The associated types whose components WITH COMPONENTS of EXTERNAL
 * (X.680 37.5), EMBEDDED PDV (36.5) and CHARACTER STRING (44.5) constrains,
 * with the constraints which they have themselves.
 */
#define	ASSOC_IDENTIFICATION \
	"identification CHOICE {" \
	" syntaxes SEQUENCE { abstract OBJECT IDENTIFIER," \
	"  transfer OBJECT IDENTIFIER }," \
	" syntax OBJECT IDENTIFIER," \
	" presentation-context-id INTEGER," \
	" context-negotiation SEQUENCE { presentation-context-id INTEGER," \
	"  transfer-syntax OBJECT IDENTIFIER }," \
	" transfer-syntax OBJECT IDENTIFIER," \
	" fixed NULL },"

static const struct assoc_type_s {
	asn1p_expr_type_e etype;
	const char *text;
} assoc_types[] = {
	{ ASN_BASIC_EXTERNAL, "SEQUENCE { " ASSOC_IDENTIFICATION
	  " data-value-descriptor ObjectDescriptor OPTIONAL,"
	  " data-value OCTET STRING }"
	  " (WITH COMPONENTS { ..., identification (WITH COMPONENTS { ...,"
	  " syntaxes ABSENT, transfer-syntax ABSENT, fixed ABSENT }) })" },
	{ ASN_BASIC_EMBEDDED_PDV, "SEQUENCE { " ASSOC_IDENTIFICATION
	  " data-value-descriptor ObjectDescriptor OPTIONAL,"
	  " data-value OCTET STRING }"
	  " (WITH COMPONENTS { ..., data-value-descriptor ABSENT })" },
	{ ASN_BASIC_CHARACTER_STRING, "SEQUENCE { " ASSOC_IDENTIFICATION
	  " data-value-descriptor ObjectDescriptor OPTIONAL,"
	  " string-value OCTET STRING }"
	  " (WITH COMPONENTS { ..., data-value-descriptor ABSENT })" },
};
#define	ASSOC_COUNT	(sizeof(assoc_types) / sizeof(assoc_types[0]))

/* The values written in a constraint are those of the module at work */
static void
assoc_set_module(asn1p_expr_t *expr, asn1p_module_t *mod) {
	asn1p_expr_t *m;

	expr->module = mod;
	TQ_FOR(m, &expr->members, next) assoc_set_module(m, mod);
}

/*
 * The associated type of (terminal), or (terminal) itself if it has none.
 */
static asn1p_expr_t *
assoc_terminal(arg_t *arg, asn1p_expr_t *terminal) {
	static asn1p_expr_t *parsed[ASSOC_COUNT];
	unsigned int i;

	if(terminal->expr_type == A1TC_INSTANCE && terminal->reference) {
		/* X.681 C.7: it depends on the class; kept until exit */
		asn1p_expr_t *seq = asn1p_expr_clone(terminal, 0);
		if(seq) {
			seq->constraints = NULL;
			if(!asn1p_instance_of_expand(seq)) {
				assoc_set_module(seq, terminal->module);
				return seq;
			}
		}
		return terminal;
	}

	for(i = 0; i < ASSOC_COUNT; i++) {
		if(terminal->expr_type != assoc_types[i].etype)
			continue;
		if(!parsed[i]) {
			char text[1024];
			asn1p_t *asn;
			int n = snprintf(text, sizeof(text),
					 "M DEFINITIONS AUTOMATIC TAGS ::=\n"
					 "BEGIN\nT ::= %s\nEND\n",
					 assoc_types[i].text);
			asn = asn1p_parse_buffer(text, n, "associated type", 1,
						 A1P_NOFLAGS);
			assert(asn);
			parsed[i] = TQ_FIRST(
				&(TQ_FIRST(&asn->modules)->members));
		}
		assoc_set_module(parsed[i], arg->mod);
		return parsed[i];
	}
	return terminal;
}

/*
 * The associated type of EXTERNAL, EMBEDDED PDV or CHARACTER STRING for the
 * code generator, else NULL.
 */
asn1p_expr_t *
asn1f_associated_type(asn1p_module_t *mod, asn1p_expr_t *terminal) {
	arg_t arg;
	asn1p_expr_t *assoc;

	if(terminal->expr_type != ASN_BASIC_EXTERNAL
	   && terminal->expr_type != ASN_BASIC_EMBEDDED_PDV
	   && terminal->expr_type != ASN_BASIC_CHARACTER_STRING)
		return NULL;
	memset(&arg, 0, sizeof(arg));
	arg.mod = mod;
	assoc = assoc_terminal(&arg, terminal);
	return assoc == terminal ? NULL : assoc;
}

static int
is_assoc_type(const asn1p_expr_t *terminal) {
	unsigned int i;

	if(terminal->expr_type == A1TC_INSTANCE)
		return 1;
	for(i = 0; i < ASSOC_COUNT; i++)
		if(terminal->expr_type == assoc_types[i].etype)
			return 1;
	return 0;
}

static int inner_child_walk(arg_t *arg, asn1p_expr_t *comp,
			    asn1p_constraint_t *child, int report);

/* A type whose inner constraints are being followed */
struct inner_seen {
	const asn1p_module_t *module;
	const char *name;
	const struct inner_seen *up;
};

/*
 * Whether a contained subtype written in the constraint itself, not in an
 * inner constraint of it, names one of those types.
 */
static const char *
inner_names_one(const asn1p_constraint_t *ct, const struct inner_seen *seen) {
	unsigned int i;

	if(!ct || ct->type == ACT_CT_WCOMP || ct->type == ACT_CT_WCOMPS)
		return NULL;
	if(ct->containedSubtype) {
		const asn1p_ref_t *ref =
			get_reference_from((asn1p_constraint_t *)(uintptr_t)ct);
		const struct inner_seen *p;
		if(ref && ref->comp_count == 1)
			for(p = seen; p; p = p->up)
				if(p->module == ct->module && !strcmp(p->name,
						ref->components[0].name))
					return p->name;
	}
	for(i = 0; i < ct->el_count; i++) {
		const char *name = inner_names_one(ct->elements[i], seen);
		if(name) return name;
	}
	return NULL;
}

/* The first contained subtype of the constraint itself which is a name */
static const asn1p_constraint_t *
inner_first_contained(const asn1p_constraint_t *ct) {
	unsigned int i;

	if(!ct || ct->type == ACT_CT_WCOMP || ct->type == ACT_CT_WCOMPS)
		return NULL;
	if(ct->containedSubtype) {
		const asn1p_ref_t *ref =
			get_reference_from((asn1p_constraint_t *)(uintptr_t)ct);
		if(ref && ref->comp_count == 1) return ct;
	}
	for(i = 0; i < ct->el_count; i++) {
		const asn1p_constraint_t *found =
			inner_first_contained(ct->elements[i]);
		if(found) return found;
	}
	return NULL;
}

/*
 * A type may be constrained by itself in WITH COMPONENTS (a recursive
 * definition, X.680 3.8.61): T ::= SEQUENCE { n T OPTIONAL }
 * (WITH COMPONENTS { ..., n (T) }).  Its inner constraints have no end then,
 * and following them copies the constraint into itself.  So a contained
 * subtype naming the type whose constraint this is, or one already being
 * followed, is not looked into: what it says is accepted.
 */
static int
inner_child(arg_t *arg, asn1p_expr_t *comp, asn1p_constraint_t *child,
	    int report) {
	static const struct inner_seen *seen;
	static int depth;
	struct inner_seen top, me;
	const struct inner_seen *outer = seen;
	const asn1p_expr_t *owner = arg->expr;
	int ret;

	if(!depth) {
		while(owner->parent_expr) owner = owner->parent_expr;
		if(owner->Identifier) {
			top.name = owner->Identifier;
			top.module = owner->module;
			top.up = NULL;
			seen = &top;
		}
	}
	if(depth >= 64 || inner_names_one(child, seen)) {
		ret = 0;
	} else {
		/* the type it names is followed once; the name is copied, as
		 * resolving replaces the reference */
		char *name = NULL;
		const asn1p_constraint_t *cs = inner_first_contained(child);
		if(cs) {
			const asn1p_ref_t *ref = get_reference_from(
				(asn1p_constraint_t *)(uintptr_t)cs);
			name = strdup(ref->components[0].name);
			if(!name) {
				seen = outer;
				return -1;
			}
			me.name = name;
			me.module = cs->module;
			me.up = seen;
			seen = &me;
		}
		depth++;
		ret = inner_child_walk(arg, comp, child, report);
		depth--;
		free(name);
	}
	seen = outer;
	return ret;
}

/*
 * The component `comp` is read in the module which defines it, with that
 * module's namespace: its type, and so the identifiers of the type, are what
 * that module means (X.680 13.18, 19.12, 51.8.6).  A value reference of the
 * constraint keeps the module which wrote it.  The namespace of the caller
 * may be that of another module, also where arg->mod is not.
 */
static void
inner_enter(arg_t *carg, const arg_t *arg, asn1p_expr_t *comp) {
	*carg = *arg;
	carg->mod = comp->module ? comp->module : arg->mod;
	carg->ns = asn1_namespace_new_from_module(carg->mod, 1);
}

/* Does the constraint name a value, and no type (contained subtype)? */
static int
names_values_only(const asn1p_constraint_t *ct, int *named) {
	unsigned int i;

	if(ct->type == ACT_EL_TYPE) return 0;
	if((ct->value && ct->value->type == ATV_REFERENCED)
	   || (ct->range_start && ct->range_start->type == ATV_REFERENCED)
	   || (ct->range_stop && ct->range_stop->type == ATV_REFERENCED))
		*named = 1;
	for(i = 0; i < ct->el_count; i++)
		if(!names_values_only(ct->elements[i], named)) return 0;
	return 1;
}

/*
 * A range of the inner constraint `child` which is refused, with its message:
 * the code which makes the checks would only leave that check out.
 */
static int
inner_range_refused(arg_t *arg, asn1p_expr_t *comp, asn1p_expr_type_e etype,
		    asn1p_constraint_t *child) {
	static const enum asn1p_constraint_type_e types[] = {
		ACT_EL_RANGE, ACT_CT_SIZE, ACT_CT_FROM };
	asn1p_constraint_t *ct;
	unsigned int i;
	int refused = 0;

	/* MIN<.. and ..<MAX end where the type of the component does */
	if(!comp->combined_constraints && comp->expr_type == A1TC_REFERENCE) {
		arg->expr = comp;
		if(asn1constraint_pullup(arg))
			return 0;	/* Reported where the type is read */
	}
	ct = asn1p_constraint_clone(child);
	if(!ct || asn1f_close_open_ends(ct, comp->combined_constraints, etype)) {
		asn1p_constraint_free(ct);
		return -1;
	}
	for(i = 0; i < sizeof(types) / sizeof(types[0]) && !refused; i++) {
		asn1cnst_range_t *r;
		errno = 0;
		r = asn1constraint_compute_constraint_range(comp->Identifier,
			etype, ct, types[i], 0, 0, CPR_noflags);
		if(r)
			asn1constraint_range_free(r);
		else if(errno == EPERM)
			refused = -1;
	}
	asn1p_constraint_free(ct);
	return refused;
}

/*
 * Resolve and validate the constraint `child` of the inner type `comp`.
 */
static int
inner_child_there(arg_t *carg, asn1p_expr_t *comp, asn1p_constraint_t *child,
	    int report) {
	asn1p_expr_t *cterm;
	int rvalue = 0;
	int ret;

	cterm = asn1f_find_terminal_type(carg, comp);
	if(!cterm || cterm->expr_type == A1TC_INVALID
	   || cterm->expr_type == A1TC_REFERENCE
	   || (cterm->expr_type & ASN_CLASSFIELD_MASK)
	   || cterm->lhs_params)
		return 0;	/* The type is not known here: not judged */
	/* Of a REAL only named values are looked up (X.680 51.2) */
	if(inner_is_skipped_type(cterm->expr_type)) {
		int named = 0;
		if(!names_values_only(child, &named) || !named) {
			carg->expr = comp;
			return check_written_kinds(carg, child,
						   cterm->expr_type);
		}
	}
	carg->expr = comp;
	if(cterm->expr_type == ASN_BASIC_BIT_STRING && TQ_FIRST(&cterm->members)
	   && asn1constraint_check_named_bit_contents(carg, child))
		return -1;
	if(report && cterm->expr_type == ASN_BASIC_OBJECT_IDENTIFIER
	   && asn1f_check_oid_constraints(carg, child))
		return -1;
	if(report && cterm->expr_type == ASN_BASIC_RELATIVE_OID
	   && asn1f_check_roid_constraints(carg, child))
		return -1;
	ret = asn1constraint_resolve(carg, child, cterm->expr_type, 0);
	RET2RVAL(ret, rvalue);
	if(rvalue) return rvalue;

	if(report && inner_range_refused(carg, comp, cterm->expr_type, child))
		return -1;
	carg->expr = comp;

	/* The notations of the values of a time type (X.680 38, 51.11, 51.12) */
	if(report && asn1f_time_kind(cterm->expr_type) >= 0
	   && asn1f_time_check_constraint(carg, child, cterm->expr_type))
		return -1;

	/* Nested WITH COMPONENT(S) */
	return inner_walk(carg, comp, cterm, child, report);
}

static int
inner_child_walk(arg_t *arg, asn1p_expr_t *comp, asn1p_constraint_t *child,
	    int report) {
	arg_t carg;
	int ret;

	inner_enter(&carg, arg, comp);
	in_inner_constraint++;
	ret = inner_child_there(&carg, comp, child, report);
	in_inner_constraint--;
	asn1_namespace_free(carg.ns);
	return ret;
}

static const char *
inner_name(const asn1p_constraint_t *c) {
	if(c->type == ACT_EL_VALUE && c->value
	   && c->value->type == ATV_REFERENCED && c->value->value.reference
	   && c->value->value.reference->comp_count == 1)
		return c->value->value.reference->components[0].name;
	return NULL;
}

static int
inner_apply(arg_t *arg, asn1p_expr_t *comp, asn1p_expr_t *terminal,
	    asn1p_constraint_t *ct, int report) {
	asn1p_expr_type_e t = terminal->expr_type;
	const char *who = owner_of(arg->expr);
	unsigned int i;
	int rvalue = 0;
	int full = 0;
	int npresent = 0;
	long last_idx = -1;
	int ready;
	int is_seq;

	if(ct->type == ACT_CT_WCOMP) {
		asn1p_expr_t *el;
		if(t != ASN_CONSTR_SEQUENCE_OF && t != ASN_CONSTR_SET_OF) {
			if(!report) return 0;
			FATAL("%s at line %d: WITH COMPONENT is applied to %s, "
			      "but only a SEQUENCE OF or SET OF has an inner "
			      "type (X.680 51.8.4)",
			      who, ct->_lineno, ASN_EXPR_TYPE2STR(t));
			return -1;
		}
		if(ct->el_count != 1) return 0;
		el = TQ_FIRST(&terminal->members);
		if(!el) return 0;
		return inner_child(arg, el, ct->elements[0], report);
	}

	/* WITH COMPONENTS */
	if(t != ASN_CONSTR_SEQUENCE && t != ASN_CONSTR_SET
	   && t != ASN_CONSTR_CHOICE) {
		if(!report) return 0;
		FATAL("%s at line %d: WITH COMPONENTS is applied to %s, but "
		      "only a SEQUENCE, SET or CHOICE has components "
		      "(X.680 51.8.2, 51.8.5)",
		      who, ct->_lineno, ASN_EXPR_TYPE2STR(t));
		return -1;
	}
	is_seq = (t == ASN_CONSTR_SEQUENCE);
	ready = !inner_unready(terminal);
	full = !(ct->el_count && ct->elements[0]->type == ACT_EL_EXT);

	for(i = full ? 0 : 1; i < ct->el_count; i++) {
		asn1p_constraint_t *nc = ct->elements[i];
		asn1p_expr_t *m;
		const char *name = inner_name(nc);
		int flags = 0, idx = -1;
		long at;
		unsigned int j;
		int ret;

		if(!name) {
			if(!report) continue;
			FATAL("%s at line %d: WITH COMPONENTS: a constraint "
			      "does not start with the identifier of a "
			      "component (X.680 51.8.5)", who, nc->_lineno);
			rvalue = -1;
			continue;
		}
		m = asn1f_inner_component(terminal, name, &flags, &idx);
		if(!m) {
			if(!ready || !report) continue;
			FATAL("%s at line %d: WITH COMPONENTS names \"%s\", "
			      "which is no component of the type "
			      "(X.680 51.8.5, 51.8.6)", who, nc->_lineno, name);
			rvalue = -1;
			continue;
		}
		if(report) {
			for(j = full ? 0 : 1; j < i; j++) {
				const char *n2 = inner_name(ct->elements[j]);
				if(n2 && !strcmp(n2, name)) {
					FATAL("%s at line %d: WITH COMPONENTS "
					      "has more than one constraint for "
					      "the component \"%s\" "
					      "(X.680 51.8.6)",
					      who, nc->_lineno, name);
					rvalue = -1;
					break;
				}
			}
			/*
			 * The order is that of the type as written: the fixer
			 * has moved the root components after the second
			 * marker before the additions (the PER order).
			 */
			at = idx + ((m->_mark & TM_TAILROOT) ? 1L << 24 : 0);
			if(is_seq && at < last_idx) {
				FATAL("%s at line %d: WITH COMPONENTS: the "
				      "constraint of \"%s\" is not in the order "
				      "of the components of the SEQUENCE "
				      "(X.680 51.8.6)", who, nc->_lineno, name);
				rvalue = -1;
			}
			if(at > last_idx) last_idx = at;
			if(nc->presence != ACPRES_DEFAULT
			   && t != ASN_CONSTR_CHOICE
			   && !(flags & ASN1F_INNER_OPTIONAL)) {
				FATAL("%s at line %d: WITH COMPONENTS: the "
				      "component \"%s\" is not marked OPTIONAL "
				      "(it is mandatory or has a DEFAULT), so it "
				      "cannot have a presence constraint "
				      "(X.680 51.8.10.1)", who, nc->_lineno,
				      name);
				rvalue = -1;
			}
			if(nc->presence == ACPRES_OPTIONAL
			   && t == ASN_CONSTR_CHOICE) {
				FATAL("%s at line %d: WITH COMPONENTS: OPTIONAL is "
				      "not a presence constraint of a CHOICE "
				      "alternative, only ABSENT and PRESENT are "
				      "(X.680 51.8.10.2)", who, nc->_lineno);
				rvalue = -1;
			}
			if(nc->presence == ACPRES_PRESENT
			   && t == ASN_CONSTR_CHOICE && ++npresent > 1) {
				FATAL("%s at line %d: WITH COMPONENTS has more "
				      "than one PRESENT in a CHOICE "
				      "(X.680 51.8.10.2)", who, nc->_lineno);
				rvalue = -1;
			}
		}
		if(nc->el_count == 1) {
			ret = inner_child(arg, m, nc->elements[0], report);
			RET2RVAL(ret, rvalue);
		}
	}
	(void)comp;
	return rvalue;
}

static int
inner_walk(arg_t *arg, asn1p_expr_t *comp, asn1p_expr_t *terminal,
	   asn1p_constraint_t *ct, int report) {
	unsigned int i;
	int rvalue = 0;
	int ret;

	if(!ct) return 0;
	if(ct->type == ACT_CT_WCOMP || ct->type == ACT_CT_WCOMPS) {
		if(inner_is_skipped_type(terminal->expr_type)) return 0;
		if(asn1f_time_kind(terminal->expr_type) >= 0) return 0;
		if(is_assoc_type(terminal)) {
			/*
			 * Check a copy: the values written in the constraint
			 * of these types are not rewritten (-E -F keeps them).
			 */
			asn1p_constraint_t *copy = asn1p_constraint_clone(ct);
			assert(copy);
			ret = inner_apply(arg, comp,
					  assoc_terminal(arg, terminal),
					  copy, report);
			asn1p_constraint_free(copy);
			return ret;
		}
		return inner_apply(arg, comp, terminal, ct, report);
	}
	if(ct->type == ACT_CT_SIZE || ct->type == ACT_CT_FROM
	   || ct->type == ACT_CA_CRC)
		return 0;
	for(i = 0; i < ct->el_count; i++) {
		ret = inner_walk(arg, comp, terminal, ct->elements[i], report);
		RET2RVAL(ret, rvalue);
	}
	return rvalue;
}

static int inner_is_empty(arg_t *arg, asn1p_expr_t *comp,
			  asn1p_expr_t *terminal, asn1p_constraint_t *ct,
			  const char **empty_comp);

static int
size_excludes_zero(arg_t *arg, asn1p_expr_t *comp, asn1p_expr_t *terminal,
		   asn1p_constraint_t *ct) {
	asn1cnst_range_t *r;
	int res = 0;

	(void)arg;
	r = asn1constraint_compute_constraint_range(
		comp->Identifier, terminal->expr_type, ct, ACT_CT_SIZE,
		0, 0, CPR_noflags);
	if(r) {
		if(!r->incompatible && !r->empty_constraint
		   && r->left.type == ARE_VALUE && r->left.value > 0)
			res = 1;
		asn1constraint_range_free(r);
	}
	return res;
}

static int
range_is_empty(asn1p_expr_t *comp, asn1p_expr_type_e etype,
	       asn1p_constraint_t *ct) {
	static enum asn1p_constraint_type_e test_types[] = {
		ACT_EL_RANGE, ACT_CT_SIZE, ACT_CT_FROM };
	unsigned int i;

	asn1p_constraint_t *closed = asn1p_constraint_clone(ct);
	int result = 0;

	if(!closed || asn1f_close_open_ends(closed, comp->combined_constraints,
					    etype)) {
		asn1p_constraint_free(closed);
		return 0;
	}
	for(i = 0; i < sizeof(test_types) / sizeof(test_types[0]); i++) {
		asn1cnst_range_t *r = asn1constraint_compute_constraint_range(
			comp->Identifier, etype, closed, test_types[i],
			0, 0, CPR_noflags);
		if(r) {
			int empty = r->empty_constraint;
			asn1constraint_range_free(r);
			if(empty) { result = 1; break; }
		}
	}
	asn1p_constraint_free(closed);
	return result;
}

static int
child_is_empty_there(arg_t *carg, asn1p_expr_t *comp, asn1p_constraint_t *child,
	       const char **empty_comp) {
	static int depth;
	asn1p_expr_t *cterm;

	cterm = asn1f_find_terminal_type(carg, comp);
	if(!cterm || cterm->expr_type == A1TC_INVALID
	   || cterm->expr_type == A1TC_REFERENCE
	   || (cterm->expr_type & ASN_CLASSFIELD_MASK)
	   || cterm->lhs_params)
		return 0;
	if(inner_is_skipped_type(cterm->expr_type))
		return 0;

	if(range_is_empty(comp, cterm->expr_type, child))
		return 1;

	/* The constraints of its type, also where that type comes later */
	if(!comp->combined_constraints && comp->expr_type == A1TC_REFERENCE) {
		carg->expr = comp;
		if(asn1constraint_pullup(carg))
			return 0;	/* Reported where the type is read */
	}

	{
		asn1p_constraint_t *own = comp->combined_constraints
			? comp->combined_constraints : comp->constraints;
		if(own) {
			asn1p_constraint_t *elems[2];
			asn1p_constraint_t ic;
			memset(&ic, 0, sizeof(ic));
			ic.type = ACT_CA_INT;
			elems[0] = own;
			elems[1] = child;
			ic.elements = elems;
			ic.el_count = 2;
			ic.el_size = 2;
			if(range_is_empty(comp, cterm->expr_type, &ic))
				return 1;

			/*
			 * The presence constraints of the component's own type
			 * hold together with these (X.680 49.7). The depth is
			 * bounded: a type which contains itself has no end.
			 */
			if(depth < 8) {
				int empty;
				carg->expr = comp;
				depth++;
				empty = inner_is_empty(carg, comp, cterm, &ic,
						       empty_comp);
				depth--;
				if(empty) return 1;
			}
		}
	}

	carg->expr = comp;
	return inner_is_empty(carg, comp, cterm, child, empty_comp);
}

static int
child_is_empty(arg_t *arg, asn1p_expr_t *comp, asn1p_constraint_t *child,
	       const char **empty_comp) {
	arg_t carg;
	int ret;

	inner_enter(&carg, arg, comp);
	ret = child_is_empty_there(&carg, comp, child, empty_comp);
	asn1_namespace_free(carg.ns);
	return ret;
}

static int
wcomps_is_empty(arg_t *arg, asn1p_expr_t *terminal, asn1p_constraint_t *ct,
		const char **empty_comp) {
	asn1p_expr_type_e t = terminal->expr_type;
	int full = !(ct->el_count && ct->elements[0]->type == ACT_EL_EXT);
	unsigned int first = full ? 0 : 1;
	unsigned int i;

	if(t != ASN_CONSTR_SEQUENCE && t != ASN_CONSTR_SET
	   && t != ASN_CONSTR_CHOICE)
		return 0;

	if(t == ASN_CONSTR_SEQUENCE || t == ASN_CONSTR_SET) {
		for(i = first; i < ct->el_count; i++) {
			asn1p_constraint_t *nc = ct->elements[i];
			const char *name = inner_name(nc);
			int flags = 0, idx = -1;
			asn1p_expr_t *m;
			int req;

			if(!name) continue;
			m = asn1f_inner_component(terminal, name, &flags, &idx);
			if(!m) continue;
			if(nc->presence == ACPRES_ABSENT) continue;
			req = !(flags & ASN1F_INNER_OPTIONAL)
			      || nc->presence == ACPRES_PRESENT
			      || (nc->presence == ACPRES_DEFAULT && full);
			if(req && nc->el_count == 1) {
				const char *sub = NULL;
				if(child_is_empty(arg, m, nc->elements[0], &sub)) {
					*empty_comp = sub ? sub : m->Identifier;
					return 1;
				}
			}
		}
		return 0;
	}

	/* CHOICE: empty if PRESENT alternative is empty, or all alternatives are excluded */
	for(i = first; i < ct->el_count; i++) {
		asn1p_constraint_t *nc = ct->elements[i];
		const char *name = inner_name(nc);
		int flags = 0, idx = -1;
		asn1p_expr_t *m;

		if(!name || nc->presence != ACPRES_PRESENT || nc->el_count != 1)
			continue;
		m = asn1f_inner_component(terminal, name, &flags, &idx);
		if(m) {
			const char *sub = NULL;
			if(child_is_empty(arg, m, nc->elements[0], &sub)) {
				*empty_comp = sub ? sub : m->Identifier;
				return 1;
			}
		}
	}

	{
		asn1p_expr_t *m;
		int idx, flags, ext = 0;

		if(!full) {
			TQ_FOR(m, &terminal->members, next) {
				if(m->expr_type == A1TC_EXTENSIBLE) {
					ext = 1;
					break;
				}
			}
			if(ext) return 0;
		}
		for(idx = 0; (m = asn1f_inner_component_at(terminal, idx, &flags));
		    idx++) {
			asn1p_constraint_t *found = NULL;
			const char *sub = NULL;
			if(!m->Identifier) continue;
			for(i = first; i < ct->el_count; i++) {
				const char *n = inner_name(ct->elements[i]);
				if(n && !strcmp(n, m->Identifier)) {
					found = ct->elements[i];
					break;
				}
			}
			if(!found) {
				if(!full) return 0;	/* unconstrained */
				continue;		/* FullSpecification implies ABSENT */
			}
			if(found->presence == ACPRES_ABSENT) continue;
			if(found->el_count == 1
			   && child_is_empty(arg, m, found->elements[0], &sub))
				continue;
			return 0;	/* at least one alternative remains */
		}
		*empty_comp = NULL;
		return 1;
	}
}

struct ct_list {
	asn1p_constraint_t **items;
	unsigned int count;
	unsigned int cap;
};

static int
ct_list_push(struct ct_list *l, asn1p_constraint_t *ct) {
	if(l->count >= l->cap) {
		unsigned int ncap = l->cap ? l->cap * 2 : 8;
		asn1p_constraint_t **nitems = realloc(
			l->items, ncap * sizeof(*nitems));
		if(!nitems) return -1;
		l->items = nitems;
		l->cap = ncap;
	}
	l->items[l->count++] = ct;
	return 0;
}

static void
collect_inner_isect(asn1p_constraint_t *ct, struct ct_list *wcomps,
		    struct ct_list *wcomp) {
	unsigned int i;
	if(!ct) return;
	switch(ct->type) {
	case ACT_CT_WCOMPS:
		ct_list_push(wcomps, ct);
		break;
	case ACT_CT_WCOMP:
		if(ct->el_count == 1)
			ct_list_push(wcomp, ct->elements[0]);
		break;
	case ACT_CA_SET:
	case ACT_CA_INT:
		for(i = 0; i < ct->el_count; i++) {
			if(ct->elements[i]->type == ACT_EL_EXT) continue;
			collect_inner_isect(ct->elements[i], wcomps, wcomp);
		}
		break;
	default:
		break;
	}
}

static asn1p_constraint_t *
find_named_constraint(asn1p_constraint_t *w, const char *name) {
	unsigned int first = (w->el_count && w->elements[0]->type == ACT_EL_EXT)
		? 1 : 0;
	unsigned int i;
	for(i = first; i < w->el_count; i++) {
		const char *n = inner_name(w->elements[i]);
		if(n && !strcmp(n, name))
			return w->elements[i];
	}
	return NULL;
}

static int
wcomps_isect_is_empty(arg_t *arg, asn1p_expr_t *terminal,
		      asn1p_constraint_t **wcomps, unsigned int wcount,
		      const char **empty_comp) {
	asn1p_expr_type_e t = terminal->expr_type;
	asn1p_expr_t *m;
	int idx, flags;
	unsigned int k;

	if(wcount == 0) return 0;
	if(inner_is_skipped_type(t)) return 0;

	if(t == ASN_CONSTR_SEQUENCE || t == ASN_CONSTR_SET) {
		for(idx = 0;
		    (m = asn1f_inner_component_at(terminal, idx, &flags));
		    idx++) {
			int can_present = 1;
			int can_absent = (flags & ASN1F_INNER_OPTIONAL) ? 1 : 0;
			struct ct_list vals = { 0, 0, 0 };
			const char *sub = NULL;

			if(!m->Identifier) continue;
			for(k = 0; k < wcount; k++) {
				asn1p_constraint_t *w = wcomps[k];
				int full = !(w->el_count
					     && w->elements[0]->type == ACT_EL_EXT);
				asn1p_constraint_t *nc = find_named_constraint(
					w, m->Identifier);
				if(!nc) {
					if(full) can_present = 0;
					continue;
				}
				if(nc->presence == ACPRES_ABSENT) {
					can_present = 0;
				} else if(nc->presence == ACPRES_PRESENT
					  || (nc->presence == ACPRES_DEFAULT && full)) {
					can_absent = 0;
				}
				if(nc->el_count == 1)
					ct_list_push(&vals, nc->elements[0]);
			}
			if(can_present && vals.count > 0) {
				asn1p_constraint_t ic;
				asn1p_constraint_t *comb;
				if(vals.count == 1) {
					comb = vals.items[0];
				} else {
					memset(&ic, 0, sizeof(ic));
					ic.type = ACT_CA_INT;
					ic.elements = vals.items;
					ic.el_count = vals.count;
					ic.el_size = vals.count;
					comb = &ic;
				}
				if(child_is_empty(arg, m, comb, &sub))
					can_present = 0;
			}
			free(vals.items);
			if(!can_present && !can_absent) {
				*empty_comp = sub ? sub : m->Identifier;
				return 1;
			}
		}
		return 0;
	}

	if(t == ASN_CONSTR_CHOICE) {
		int any_full_or_present = 0;
		int has_ext = 0;

		TQ_FOR(m, &terminal->members, next) {
			if(m->expr_type == A1TC_EXTENSIBLE) {
				has_ext = 1;
				break;
			}
		}
		for(k = 0; k < wcount; k++) {
			asn1p_constraint_t *w = wcomps[k];
			int full = !(w->el_count
				     && w->elements[0]->type == ACT_EL_EXT);
			unsigned int first = full ? 0 : 1;
			unsigned int i;
			if(full) any_full_or_present = 1;
			for(i = first; i < w->el_count; i++) {
				if(w->elements[i]->presence == ACPRES_PRESENT) {
					any_full_or_present = 1;
					break;
				}
			}
		}
		for(idx = 0;
		    (m = asn1f_inner_component_at(terminal, idx, &flags));
		    idx++) {
			int can_choose = 1;
			struct ct_list vals = { 0, 0, 0 };
			const char *sub = NULL;

			if(!m->Identifier) continue;
			for(k = 0; k < wcount; k++) {
				asn1p_constraint_t *w = wcomps[k];
				int full = !(w->el_count
					     && w->elements[0]->type == ACT_EL_EXT);
				unsigned int first = full ? 0 : 1;
				unsigned int i;
				asn1p_constraint_t *nc = NULL;

				for(i = first; i < w->el_count; i++) {
					const char *n = inner_name(w->elements[i]);
					if(!n) continue;
					if(!strcmp(n, m->Identifier)) {
						nc = w->elements[i];
					} else if(w->elements[i]->presence
						  == ACPRES_PRESENT) {
						can_choose = 0;
					}
				}
				if(!nc) {
					if(full) can_choose = 0;
				} else {
					if(nc->presence == ACPRES_ABSENT)
						can_choose = 0;
					if(nc->el_count == 1)
						ct_list_push(&vals, nc->elements[0]);
				}
			}
			if(can_choose && vals.count > 0) {
				asn1p_constraint_t ic;
				asn1p_constraint_t *comb;
				if(vals.count == 1) {
					comb = vals.items[0];
				} else {
					memset(&ic, 0, sizeof(ic));
					ic.type = ACT_CA_INT;
					ic.elements = vals.items;
					ic.el_count = vals.count;
					ic.el_size = vals.count;
					comb = &ic;
				}
				if(child_is_empty(arg, m, comb, &sub))
					can_choose = 0;
			}
			free(vals.items);
			if(can_choose)
				return 0;
		}
		if(has_ext && !any_full_or_present)
			return 0;
		*empty_comp = NULL;
		return 1;
	}

	return 0;
}

static int
child_implies(arg_t *arg, asn1p_expr_t *comp, asn1p_constraint_t *sub_ct,
	      asn1p_constraint_t *sup_ct) {
	asn1p_expr_t *cterm;
	asn1p_constraint_t *own;
	asn1p_constraint_t *lhs = sub_ct;
	asn1p_constraint_t ic, exc;
	asn1p_constraint_t *ic_elems[2];
	asn1p_constraint_t *exc_elems[2];

	if(!sup_ct) return 1;
	cterm = asn1f_find_terminal_type(arg, comp);
	if(!cterm || cterm->expr_type == A1TC_INVALID
	   || cterm->expr_type == A1TC_REFERENCE
	   || (cterm->expr_type & ASN_CLASSFIELD_MASK)
	   || cterm->lhs_params)
		return 0;
	if(inner_is_skipped_type(cterm->expr_type))
		return 0;

	own = comp->combined_constraints
		? comp->combined_constraints : comp->constraints;
	if(own && lhs) {
		memset(&ic, 0, sizeof(ic));
		ic.type = ACT_CA_INT;
		ic_elems[0] = own;
		ic_elems[1] = lhs;
		ic.elements = ic_elems;
		ic.el_count = 2;
		ic.el_size = 2;
		lhs = &ic;
	} else if(!lhs) {
		lhs = own;
	}
	if(!lhs) return 0;

	memset(&exc, 0, sizeof(exc));
	exc.type = ACT_CA_EXC;
	exc_elems[0] = lhs;
	exc_elems[1] = sup_ct;
	exc.elements = exc_elems;
	exc.el_count = 2;
	exc.el_size = 2;
	return range_is_empty(comp, cterm->expr_type, &exc);
}

static int
wcomps_except_is_empty(arg_t *arg, asn1p_expr_t *terminal,
		       asn1p_constraint_t *a, asn1p_constraint_t *b,
		       const char **empty_comp) {
	struct ct_list wa = { 0, 0, 0 };
	struct ct_list dummy = { 0, 0, 0 };
	asn1p_expr_type_e t = terminal->expr_type;
	int full_b;
	asn1p_expr_t *m;
	int idx, flags;
	unsigned int k;
	int covered = 1;

	if(!a || !b || b->type != ACT_CT_WCOMPS) return 0;
	if(inner_is_skipped_type(t)) return 0;

	collect_inner_isect(a, &wa, &dummy);
	free(dummy.items);
	if(wa.count == 0) {
		free(wa.items);
		return 0;
	}
	full_b = !(b->el_count && b->elements[0]->type == ACT_EL_EXT);

	if(t == ASN_CONSTR_SEQUENCE || t == ASN_CONSTR_SET) {
		for(idx = 0;
		    (m = asn1f_inner_component_at(terminal, idx, &flags));
		    idx++) {
			int can_pres_a = 1;
			int can_abs_a = (flags & ASN1F_INNER_OPTIONAL) ? 1 : 0;
			int can_pres_b = 1;
			int can_abs_b = can_abs_a;
			struct ct_list vals_a = { 0, 0, 0 };
			asn1p_constraint_t *nc_b;
			asn1p_constraint_t *val_b = NULL;

			if(!m->Identifier) continue;
			for(k = 0; k < wa.count; k++) {
				asn1p_constraint_t *w = wa.items[k];
				int full_a = !(w->el_count
					       && w->elements[0]->type == ACT_EL_EXT);
				asn1p_constraint_t *nc = find_named_constraint(
					w, m->Identifier);
				if(!nc) {
					if(full_a) can_pres_a = 0;
					continue;
				}
				if(nc->presence == ACPRES_ABSENT)
					can_pres_a = 0;
				else if(nc->presence == ACPRES_PRESENT
					|| (nc->presence == ACPRES_DEFAULT && full_a))
					can_abs_a = 0;
				if(nc->el_count == 1)
					ct_list_push(&vals_a, nc->elements[0]);
			}

			nc_b = find_named_constraint(b, m->Identifier);
			if(!nc_b) {
				if(full_b) can_pres_b = 0;
			} else {
				if(nc_b->presence == ACPRES_ABSENT)
					can_pres_b = 0;
				else if(nc_b->presence == ACPRES_PRESENT
					|| (nc_b->presence == ACPRES_DEFAULT && full_b))
					can_abs_b = 0;
				if(nc_b->el_count == 1)
					val_b = nc_b->elements[0];
			}

			if((can_pres_a && !can_pres_b)
			   || (can_abs_a && !can_abs_b)) {
				covered = 0;
			} else if(can_pres_a && val_b) {
				asn1p_constraint_t ic;
				asn1p_constraint_t *comb = NULL;
				if(vals_a.count == 1) {
					comb = vals_a.items[0];
				} else if(vals_a.count > 1) {
					memset(&ic, 0, sizeof(ic));
					ic.type = ACT_CA_INT;
					ic.elements = vals_a.items;
					ic.el_count = vals_a.count;
					ic.el_size = vals_a.count;
					comb = &ic;
				}
				if(!child_implies(arg, m, comb, val_b))
					covered = 0;
			}
			free(vals_a.items);
			if(!covered) break;
		}
		free(wa.items);
		if(covered) {
			*empty_comp = NULL;
			return 1;
		}
		return 0;
	}

	free(wa.items);
	return 0;
}

static int
wcomps_except_covers(arg_t *arg, asn1p_expr_t *terminal,
		     asn1p_constraint_t *a, asn1p_constraint_t *b,
		     const char **empty_comp) {
	unsigned int i;
	if(!b) return 0;
	if(b->type == ACT_CT_WCOMPS)
		return wcomps_except_is_empty(arg, terminal, a, b, empty_comp);
	if(b->type == ACT_CA_UNI || b->type == ACT_CA_CSV
	   || b->type == ACT_CA_SET) {
		for(i = 0; i < b->el_count; i++) {
			if(b->elements[i]->type == ACT_EL_EXT) continue;
			if(wcomps_except_covers(arg, terminal, a,
						b->elements[i], empty_comp))
				return 1;
		}
	}
	return 0;
}

/*
 * Check whether a conjunction of constraints (items[0..count-1]) minus
 * exclusions (excs[0..ecount-1]) leaves no value of `terminal`.
 * Distributes intersections and EXCEPT over unions (X.680 49.7).
 */
static int
isect_is_empty(arg_t *arg, asn1p_expr_t *comp, asn1p_expr_t *terminal,
	       asn1p_constraint_t * const *items, unsigned int count,
	       asn1p_constraint_t * const *excs, unsigned int ecount,
	       const char **empty_comp, int depth) {
	struct ct_list flat = { 0, 0, 0 };
	struct ct_list nexcs = { 0, 0, 0 };
	struct ct_list wcomps = { 0, 0, 0 };
	struct ct_list wcomp = { 0, 0, 0 };
	int is_list = (terminal->expr_type == ASN_CONSTR_SEQUENCE_OF
		       || terminal->expr_type == ASN_CONSTR_SET_OF);
	int has_nonzero_size = 0, has_empty_wcomp = 0;
	const char *wcomp_name = NULL;
	unsigned int i;
	int res = 0;

	if(depth > 16 || count > 128)
		return 0;

	for(i = 0; i < ecount; i++)
		ct_list_push(&nexcs, excs[i]);

	for(i = 0; i < count; i++) {
		asn1p_constraint_t *c = items[i];
		if(!c || c->type == ACT_EL_EXT) continue;
		if(c->type == ACT_CA_SET || c->type == ACT_CA_INT) {
			unsigned int j;
			for(j = 0; j < c->el_count; j++) {
				if(c->elements[j]->type != ACT_EL_EXT)
					ct_list_push(&flat, c->elements[j]);
			}
			/* Re-check newly pushed items if any were nested SET/INT/EXC */
		} else if(c->type == ACT_CA_EXC) {
			if(c->el_count >= 1 && c->elements[0])
				ct_list_push(&flat, c->elements[0]);
			if(c->el_count >= 2 && c->elements[1])
				ct_list_push(&nexcs, c->elements[1]);
		} else {
			ct_list_push(&flat, c);
		}
	}

	/* Unwrap any nested SET / INT / EXC that came from one level of unwrapping */
	for(i = 0; i < flat.count; ) {
		asn1p_constraint_t *c = flat.items[i];
		if(c->type == ACT_CA_SET || c->type == ACT_CA_INT) {
			unsigned int j;
			/* replace flat[i] with its elements */
			memmove(&flat.items[i], &flat.items[i + 1],
				(flat.count - i - 1) * sizeof(flat.items[0]));
			flat.count--;
			for(j = 0; j < c->el_count; j++) {
				if(c->elements[j]->type != ACT_EL_EXT)
					ct_list_push(&flat, c->elements[j]);
			}
			if(flat.count > 128) goto done;
		} else if(c->type == ACT_CA_EXC) {
			memmove(&flat.items[i], &flat.items[i + 1],
				(flat.count - i - 1) * sizeof(flat.items[0]));
			flat.count--;
			if(c->el_count >= 1 && c->elements[0])
				ct_list_push(&flat, c->elements[0]);
			if(c->el_count >= 2 && c->elements[1])
				ct_list_push(&nexcs, c->elements[1]);
			if(flat.count > 128) goto done;
		} else {
			i++;
		}
	}

	/* Distribute over the first union found */
	for(i = 0; i < flat.count; i++) {
		asn1p_constraint_t *u = flat.items[i];
		if(u->type == ACT_CA_UNI || u->type == ACT_CA_CSV) {
			unsigned int j, branches = 0;
			const char *first_ec = NULL;
			int all_empty = 1;
			for(j = 0; j < u->el_count; j++) {
				const char *ec = NULL;
				if(u->elements[j]->type == ACT_EL_EXT)
					continue;
				branches++;
				flat.items[i] = u->elements[j];
				if(!isect_is_empty(arg, comp, terminal,
						   flat.items, flat.count,
						   nexcs.items, nexcs.count,
						   &ec, depth + 1)) {
					all_empty = 0;
					break;
				}
				if(!first_ec) first_ec = ec;
			}
			flat.items[i] = u;
			if(all_empty && branches > 0) {
				*empty_comp = first_ec;
				res = 1;
			}
			goto done;
		}
	}

	/* No unions left: flat is a pure conjunction of leaf constraints */
	for(i = 0; i < flat.count; i++) {
		asn1p_constraint_t *c = flat.items[i];
		if(c->type == ACT_CT_WCOMPS) {
			if(!inner_is_skipped_type(terminal->expr_type)
			   && wcomps_is_empty(arg, terminal, c, empty_comp)) {
				res = 1;
				goto done;
			}
			ct_list_push(&wcomps, c);
		} else if(c->type == ACT_CT_WCOMP) {
			if(is_list && c->el_count == 1) {
				asn1p_expr_t *el = TQ_FIRST(&terminal->members);
				if(el && comp->combined_constraints
				   && size_excludes_zero(arg, comp, terminal,
							 comp->combined_constraints)) {
					const char *sub = NULL;
					if(child_is_empty(arg, el,
							  c->elements[0], &sub)) {
						*empty_comp = sub ? sub : el->Identifier;
						res = 1;
						goto done;
					}
				}
				if(el && child_is_empty(arg, el,
							c->elements[0],
							&wcomp_name))
					has_empty_wcomp = 1;
				ct_list_push(&wcomp, c->elements[0]);
			}
		} else if(is_list && size_excludes_zero(arg, comp, terminal, c)) {
			has_nonzero_size = 1;
		}
	}

	if(has_nonzero_size && has_empty_wcomp) {
		*empty_comp = wcomp_name;
		res = 1;
		goto done;
	}

	if(wcomps.count >= 2
	   && wcomps_isect_is_empty(arg, terminal, wcomps.items, wcomps.count,
				    empty_comp)) {
		res = 1;
		goto done;
	}

	if(nexcs.count > 0 && wcomps.count >= 1) {
		asn1p_constraint_t ic;
		memset(&ic, 0, sizeof(ic));
		ic.type = ACT_CA_INT;
		ic.elements = wcomps.items;
		ic.el_count = wcomps.count;
		ic.el_size = wcomps.count;
		for(i = 0; i < nexcs.count; i++) {
			if(wcomps_except_covers(arg, terminal, &ic,
						nexcs.items[i], empty_comp)) {
				res = 1;
				goto done;
			}
		}
	}

	if(is_list && wcomp.count >= 2
	   && (has_nonzero_size
	       || (comp->combined_constraints
		   && size_excludes_zero(arg, comp, terminal,
					 comp->combined_constraints)))) {
		asn1p_expr_t *el = TQ_FIRST(&terminal->members);
		if(el) {
			asn1p_constraint_t ic;
			memset(&ic, 0, sizeof(ic));
			ic.type = ACT_CA_INT;
			ic.elements = wcomp.items;
			ic.el_count = wcomp.count;
			ic.el_size = wcomp.count;
			if(child_is_empty(arg, el, &ic, &wcomp_name)) {
				*empty_comp = wcomp_name
					? wcomp_name : el->Identifier;
				res = 1;
				goto done;
			}
		}
	}

done:
	free(flat.items);
	free(nexcs.items);
	free(wcomps.items);
	free(wcomp.items);
	return res;
}

static int
inner_is_empty(arg_t *arg, asn1p_expr_t *comp, asn1p_expr_t *terminal,
	       asn1p_constraint_t *ct, const char **empty_comp) {
	if(!ct) return 0;
	switch(ct->type) {
	case ACT_CT_WCOMPS:
	case ACT_CT_WCOMP:
	case ACT_CA_SET:
	case ACT_CA_INT:
	case ACT_CA_UNI:
	case ACT_CA_CSV:
	case ACT_CA_EXC:
		if(is_assoc_type(terminal)) {
			/*
			 * With the constraints of the associated type, and on
			 * a copy with its values resolved.
			 */
			asn1p_constraint_t *both[2];
			asn1p_constraint_t *copy = asn1p_constraint_clone(ct);
			int res;

			assert(copy);
			terminal = assoc_terminal(arg, terminal);
			(void)inner_walk(arg, comp, terminal, copy, 0);
			both[0] = terminal->constraints;
			both[1] = copy;
			res = isect_is_empty(arg, comp, terminal, both, 2,
					     NULL, 0, empty_comp, 0);
			asn1p_constraint_free(copy);
			return res;
		}
		return isect_is_empty(arg, comp, terminal, &ct, 1, NULL, 0,
				      empty_comp, 0);
	default:
		return 0;
	}
}

int
asn1constraint_inner(arg_t *arg, asn1p_expr_t *terminal) {
	asn1p_expr_t *expr = arg->expr;
	const char *empty_comp = NULL;
	int rvalue = 0;
	int ret;

	if(!terminal) return 0;
	if(expr->lhs_params && expr->spec_index == -1) return 0;
	if(terminal->expr_type == A1TC_INVALID
	   || terminal->expr_type == A1TC_REFERENCE
	   || (terminal->expr_type & ASN_CLASSFIELD_MASK))
		return 0;
	ret = inner_walk(arg, expr, terminal, expr->constraints, 1);
	RET2RVAL(ret, rvalue);
	if(rvalue) return rvalue;
	/* The constraints inherited from the parents: only to resolve */
	ret = inner_walk(arg, expr, terminal, expr->combined_constraints, 0);
	RET2RVAL(ret, rvalue);
	if(rvalue) return rvalue;
	if(!(expr->lhs_params && expr->spec_index >= 0)
	   && inner_is_empty(arg, expr, terminal,
			     expr->combined_constraints
				     ? expr->combined_constraints
				     : expr->constraints,
			     &empty_comp)) {
		if(empty_comp) {
			FATAL("Constraint set for \"%s\" (component \"%s\") "
			      "at line %d is empty (X.680 49.7, 51.8)",
			      expr->Identifier ? expr->Identifier : "?",
			      empty_comp, expr->_lineno);
		} else {
			FATAL("Constraint set for \"%s\" at line %d is empty "
			      "(X.680 49.7, 51.8)",
			      expr->Identifier ? expr->Identifier : "?",
			      expr->_lineno);
		}
		return -1;
	}
	return rvalue;
}

/*
 * Is the type written here (`constraints`, then the type that `ref` names and
 * its parents) constrained to base 2: WITH COMPONENTS { ..., base (2) } boxes
 * only, at any level (X.680 21.5 NOTE 2; serial application keeps it)?
 * Reads the constraints as parsed; what it cannot read it does not count.
 */
static int
real_chain_base2(arg_t *arg, asn1p_module_t *mod,
		const asn1p_constraint_t *constraints, const asn1p_ref_t *ref) {
	int depth;

	for(depth = 0; depth < 32; depth++) {
		asn1p_expr_t *type;
		const char *name;
		int hops;

		if(constraints) {
			asn1cnst_real_set_t set;
			int b;
			asn1constraint_real_set(constraints, &set);
			if(!set.universe && set.n_boxes > 0) {
				for(b = 0; b < set.n_boxes; b++)
					if(set.box[b].bases != ASN1CNST_REAL_BASE2)
						break;
				if(b == set.n_boxes)
					return 1;
			}
		}
		if(!ref || ref->comp_count != 1)
			return 0;
		name = ref->components[0].name;
		for(type = NULL, hops = 0; hops < 8 && mod && !type; hops++) {
			type = asn1f_lookup_in_module(mod, name);
			if(!type) mod = asn1f_lookup_in_imports(arg, mod, name);
		}
		if(!type || (type->meta_type != AMT_TYPE
		   && type->meta_type != AMT_TYPEREF) || type->lhs_params)
			return 0;
		constraints = type->constraints;
		ref = type->expr_type == A1TC_REFERENCE ? type->reference : NULL;
		mod = type->module;
	}
	return 0;
}

/*
 * A realnumber that is value notation of a type constrained to base 2 is the
 * base 2 value (X.680 21.8, last sentence): keep it as that, M x 2^E with M
 * odd (to the precision of a double), so that every use of the value, also
 * through a value reference, has its base.
 */
static void
real_mark_base2(asn1p_value_t *v) {
	char b2m[64], b2e[32];
	double d, f;
	long long m;
	int e;

	if(!v || v->real_b2m)
		return;
	if(v->type == ATV_INTEGER) {
		asn1c_integer_t i = v->value.v_integer;
		d = (double)i;
		if(!i || (asn1c_integer_t)d != i)
			return;
		if(!v->real_text)
			v->real_text = strdup(asn1p_itoa(i));
		v->type = ATV_REAL;
		v->value.v_double = d;
	} else if(v->type == ATV_REAL) {
		d = v->value.v_double;
	} else {
		return;
	}
	/* zero and the special values have no base; nor a number that a
	 * double does not hold */
	if(d == 0.0 || d - d != 0.0)
		return;
	f = frexp(d, &e);
	m = (long long)ldexp(f, 53);
	e -= 53;
	while(!(m % 2)) {
		m /= 2;
		e++;
	}
	snprintf(b2m, sizeof(b2m), "%lld", m);
	snprintf(b2e, sizeof(b2e), "%d", e);
	v->real_b2m = strdup(b2m);
	v->real_b2e = strdup(b2e);
}

void
asn1f_mark_real_base2(arg_t *arg, asn1p_module_t *mod,
		const asn1p_constraint_t *constraints, const asn1p_ref_t *ref,
		asn1p_value_t *value) {
	/*
	 * This only looks: what is wrong with a name is said once, by the
	 * checks which follow. A look-up says it with arg->expr, unless that is
	 * TM_BROKEN; here arg->expr may not be set yet.
	 */
	arg_t quiet = *arg;
	asn1p_expr_t none;

	if(!value || (value->type != ATV_REAL && value->type != ATV_INTEGER))
		return;
	memset(&none, 0, sizeof(none));
	none._mark = TM_BROKEN;
	quiet.expr = &none;
	quiet.eh = NULL;
	if(real_chain_base2(&quiet, mod, constraints, ref))
		real_mark_base2(value);
}

/*
 * A copy of the inner constraint `ct` of such a type with the values which it
 * names resolved (the written one is not rewritten), for the code generator.
 */
extern arg_t a1f_replace_me_with_proper_interface_arg;

asn1p_constraint_t *
asn1f_resolve_associated(asn1p_t *asn, asn1_namespace_t *ns,
		asn1p_expr_t *expr, asn1p_expr_t *assoc,
		const asn1p_constraint_t *ct) {
	arg_t arg;
	asn1p_constraint_t *copy =
		asn1p_constraint_clone((asn1p_constraint_t *)(uintptr_t)ct);

	if(!copy) return NULL;
	memset(&arg, 0, sizeof(arg));
	arg.asn = asn;
	arg.ns = ns;
	arg.mod = expr->module;
	arg.expr = expr;
	arg.eh = a1f_replace_me_with_proper_interface_arg.eh;
	arg.debug = a1f_replace_me_with_proper_interface_arg.debug;
	(void)inner_walk(&arg, expr, assoc, copy, 0);
	return copy;
}
