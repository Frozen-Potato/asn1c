/*
 * Inner subtyping constraints, X.680 51.8: WITH COMPONENTS on a SEQUENCE,
 * SET or CHOICE, WITH COMPONENT on a SEQUENCE OF or SET OF.
 *
 * The constraints of a type are checked by the functions that the code
 * generator emits for it; the ones of a type that is defined by another one
 * (Alias ::= Parent (WITH COMPONENTS ...), a member with such a constraint)
 * call their parent's after their own; the inner constraints of the combined
 * constraints (those inherited with the extension markers removed, X.680
 * 46.4, and its own) are emitted for a type that writes a constraint. The
 * check of each is a static function that finds the components by name with
 * asn_inner_component() (asn_inner_component.h), so that the components of
 * extension addition groups and of types defined elsewhere are found as the
 * type describes them. The value constraint of a component is the code of
 * asn1c_emit_constraint_checking_code() for the component's own type, with
 * the inner constraint in place of its constraints.
 * The constraints that are joined by a serial application or an intersection
 * are all required; constraints of an extensible set (X.680 50.2) are not
 * checked. Constraints joined by UNION, EXCEPT or ALL EXCEPT are not checked
 * yet, nor are nested WITH COMPONENT(S) and inner types that are not simple.
 */
#include "asn1c_internal.h"
#include "asn1c_constraint.h"
#include "asn1c_misc.h"
#include "asn1c_out.h"
#include "asn1c_naming.h"

#include <asn1fix_export.h>

/* Numbers the names of the functions and tables; far from the unique indices */
static int inner_counter = 900000;

typedef struct {
	asn1p_constraint_t **leaf;
	int count;
	int size;
} leaves_t;

static void
leaves_add(leaves_t *l, asn1p_constraint_t *ct) {
	if(l->count == l->size) {
		int ns = l->size ? l->size * 2 : 4;
		asn1p_constraint_t **nl = realloc(l->leaf, ns * sizeof(*nl));
		if(!nl) abort();
		l->leaf = nl;
		l->size = ns;
	}
	l->leaf[l->count++] = ct;
}

static void
leaves_collect(leaves_t *l, asn1p_constraint_t *ct) {
	unsigned int i;

	if(!ct) return;
	switch(ct->type) {
	case ACT_CT_WCOMP:
	case ACT_CT_WCOMPS:
		leaves_add(l, ct);
		return;
	case ACT_CA_SET:
	case ACT_CA_INT:
	case ACT_CA_CSV:
		/* An extension marker: the set is extensible, no value check */
		for(i = 0; i < ct->el_count; i++)
			if(ct->elements[i]->type == ACT_EL_EXT) return;
		for(i = 0; i < ct->el_count; i++)
			leaves_collect(l, ct->elements[i]);
		return;
	default:
		return;	/* UNION, EXCEPT, ...: not checked yet */
	}
}

static const char *
cname(const asn1p_constraint_t *c) {
	if(c->type == ACT_EL_VALUE && c->value
	   && c->value->type == ATV_REFERENCED && c->value->value.reference
	   && c->value->value.reference->comp_count == 1)
		return c->value->value.reference->components[0].name;
	return NULL;
}

/*
 * Can the inner value constraint of a component of this type be emitted?
 * (Not for a type whose constraint is itself an inner subtyping.)
 */
static int
inner_value_ok(arg_t *arg, asn1p_expr_t *comp) {
	asn1p_expr_t *t = asn1f_find_terminal_type_ex(arg->asn, arg->ns, comp);
	if(!t) return 0;
	switch(t->expr_type) {
	case ASN_BASIC_BOOLEAN:
	case ASN_BASIC_INTEGER:
	case ASN_BASIC_ENUMERATED:
	case ASN_BASIC_BIT_STRING:
	case ASN_BASIC_OCTET_STRING:
	case ASN_BASIC_REAL:
	case ASN_CONSTR_SEQUENCE_OF:
	case ASN_CONSTR_SET_OF:
		return 1;
	default:
		return (t->expr_type & ASN_STRING_MASK) ? 1 : 0;
	}
}

/*
 * Emit "static int <name>(td, sptr, ctfailcb, app_key)" that checks the
 * constraint `ct` of the value of the type of `comp`. Returns -1 on failure.
 */
static int
emit_value_check(arg_t *arg, asn1p_expr_t *comp, asn1p_constraint_t *ct,
		 const char *name) {
	arg_t tmp_arg = *arg;
	int idx = inner_counter++;
	int r;

	tmp_arg.expr = comp;
	OUT("static int\n");
	OUT("%s(const asn_TYPE_descriptor_t *td, const void *sptr,\n", name);
	INDENT(+1);
	OUT("\t\tasn_app_constraint_failed_f *ctfailcb, void *app_key) {\n");
	asn1c_constraint_override(ct, idx);
	r = asn1c_emit_constraint_checking_code(&tmp_arg, 0);
	asn1c_constraint_override(NULL, 0);
	if(r == 1) OUT("return 0;\n");
	INDENT(-1);
	OUT("}\n");
	OUT("\n");
	return 0;
}

static void
emit_ctfail(arg_t *arg, const char *what, const char *comp) {
	OUT("ASN__CTFAIL(app_key, td, sptr,\n");
	OUT("\t\"%%s: WITH COMPONENTS: component %s %s (%%s:%%d)\",\n", comp, what);
	OUT("\ttd->name, __FILE__, __LINE__);\n");
	OUT("return -1;\n");
}

static void
emit_wcomp(arg_t *arg, asn1p_expr_t *terminal, asn1p_constraint_t *ct,
	   const char *name) {
	char vname[100];
	asn1p_expr_t *el = TQ_FIRST(&terminal->members);
	int has_value = 0;

	if(el && ct->el_count == 1 && inner_value_ok(arg, el)) {
		snprintf(vname, sizeof(vname), "%s_v", name);
		emit_value_check(arg, el, ct->elements[0], vname);
		has_value = 1;
	}
	OUT("static int\n");
	OUT("%s(const asn_TYPE_descriptor_t *td, const void *sptr,\n", name);
	INDENT(+1);
	OUT("\t\tasn_app_constraint_failed_f *ctfailcb, void *app_key) {\n");
	OUT("size_t i;\n");
	OUT("\n");
	OUT("(void)td; (void)sptr; (void)ctfailcb; (void)app_key;\n");
	if(has_value) {
		OUT("for(i = 0; i < asn_inner_list_count(sptr); i++) {\n");
		INDENT(+1);
		OUT("const void *ep = asn_inner_list_element(sptr, i);\n");
		OUT("if(ep && %s_v(td->elements[0].type, ep, ctfailcb, app_key))\n",
		    name);
		OUT("\treturn -1;\n");
		INDENT(-1);
		OUT("}\n");
	} else {
		OUT("(void)i;\n");
	}
	OUT("return 0;\n");
	INDENT(-1);
	OUT("}\n");
	OUT("\n");
}

static void
emit_wcomps(arg_t *arg, asn1p_expr_t *terminal, asn1p_constraint_t *ct,
	    const char *name) {
	int is_choice = (terminal->expr_type == ASN_CONSTR_CHOICE);
	int full = !(ct->el_count && ct->elements[0]->type == ACT_EL_EXT);
	unsigned int first = full ? 0 : 1;
	unsigned int i;
	int idx, flags;
	asn1p_expr_t *m;
	char vname[120];
	char *has_v;

	has_v = calloc(ct->el_count + 1, 1);
	if(!has_v) abort();

	/* The value checks, before the function that calls them */
	for(i = first; i < ct->el_count; i++) {
		asn1p_constraint_t *nc = ct->elements[i];
		const char *n = cname(nc);
		if(!n || nc->el_count != 1) continue;
		m = asn1f_inner_component(terminal, n, &flags, &idx);
		if(!m || !inner_value_ok(arg, m)) continue;
		snprintf(vname, sizeof(vname), "%s_v%u", name, i);
		emit_value_check(arg, m, nc->elements[0], vname);
		has_v[i] = 1;
	}

	OUT("static int\n");
	OUT("%s(const asn_TYPE_descriptor_t *td, const void *sptr,\n", name);
	INDENT(+1);
	OUT("\t\tasn_app_constraint_failed_f *ctfailcb, void *app_key) {\n");
	OUT("const asn_TYPE_member_t *elm;\n");
	OUT("const void *cptr;\n");
	OUT("int st;\n");
	OUT("\n");
	OUT("(void)td; (void)sptr; (void)ctfailcb; (void)app_key;\n");
	OUT("(void)elm; (void)cptr; (void)st;\n");

	/* The listed components */
	for(i = first; i < ct->el_count; i++) {
		asn1p_constraint_t *nc = ct->elements[i];
		const char *n = cname(nc);
		enum asn1p_constr_pres_e pres;
		int require_present = 0, require_absent = 0;

		if(!n) continue;
		m = asn1f_inner_component(terminal, n, &flags, &idx);
		if(!m) continue;
		pres = nc->presence;
		if(pres == ACPRES_PRESENT) require_present = 1;
		else if(pres == ACPRES_ABSENT) require_absent = 1;
		else if(pres == ACPRES_DEFAULT && full && !is_choice
			&& (flags & ASN1F_INNER_MARKED))
			require_present = 1;	/* X.680 51.8.10.3 a */
		if(!require_present && !require_absent && !has_v[i]) continue;
		OUT("\n");
		OUT("st = asn_inner_component(td, sptr, \"%s\", %d, &elm, &cptr);\n",
		    n, is_choice);
		if(require_present) {
			OUT("if(st != ASN_INNER_PRESENT) {\n");
			INDENT(+1);
			emit_ctfail(arg, "is not present", n);
			INDENT(-1);
			OUT("}\n");
		}
		if(require_absent) {
			OUT("if(st == ASN_INNER_PRESENT) {\n");
			INDENT(+1);
			emit_ctfail(arg, "is present", n);
			INDENT(-1);
			OUT("}\n");
		}
		if(has_v[i]) {
			OUT("if(st == ASN_INNER_PRESENT\n");
			OUT("   && %s_v%u(elm->type, cptr, ctfailcb, app_key))\n",
			    name, i);
			OUT("\treturn -1;\n");
		}
	}

	/* The components that a FullSpecification implies ABSENT for */
	if(full) {
		for(idx = 0; (m = asn1f_inner_component_at(terminal, idx, &flags));
		    idx++) {
			int listed = 0;
			if(!m->Identifier) continue;
			for(i = 0; i < ct->el_count; i++) {
				const char *n = cname(ct->elements[i]);
				if(n && !strcmp(n, m->Identifier)) listed = 1;
			}
			if(listed) continue;
			if(!is_choice && !(flags & ASN1F_INNER_OPTIONAL))
				continue;
			OUT("\n");
			OUT("st = asn_inner_component(td, sptr, \"%s\", %d, &elm, &cptr);\n",
			    m->Identifier, is_choice);
			OUT("if(st == ASN_INNER_PRESENT) {\n");
			INDENT(+1);
			emit_ctfail(arg, "is present", m->Identifier);
			INDENT(-1);
			OUT("}\n");
		}
	}

	OUT("\n");
	OUT("return 0;\n");
	INDENT(-1);
	OUT("}\n");
	OUT("\n");
	free(has_v);
}

/*
 * Emit the checks of the inner subtyping constraints that `expr` writes. If
 * there are some returns the name of the function that makes them (valid
 * until the next call), else NULL. With `base`, a function that makes them
 * and then calls `base` (a function of the skeletons) is emitted instead.
 */
const char *
asn1c_inner_emit(arg_t *arg, asn1p_expr_t *expr, const char *base) {
	static char fname[100];
	leaves_t l = { 0, 0, 0 };
	asn1p_expr_t *terminal;
	char names[64][100];
	int i, n = 0;
	int saved_target;

	if(arg->flags & A1C_NO_CONSTRAINTS) return NULL;
	/* Only a type that has constraints of its own: a type that is just
	 * another one is checked by it */
	if(!expr->constraints || !expr->combined_constraints) return NULL;
	if(expr->lhs_params && expr->spec_index == -1) return NULL;
	terminal = asn1f_find_terminal_type_ex(arg->asn, arg->ns, expr);
	if(!terminal) return NULL;
	switch(terminal->expr_type) {
	case ASN_CONSTR_SEQUENCE:
	case ASN_CONSTR_SET:
	case ASN_CONSTR_CHOICE:
	case ASN_CONSTR_SEQUENCE_OF:
	case ASN_CONSTR_SET_OF:
		break;
	default:
		return NULL;
	}

	leaves_collect(&l, expr->combined_constraints);
	saved_target = arg->target->target;
	REDIR(OT_CODE);
	{
		int has_wcomp = 0;
		for(i = 0; i < l.count && n < 64; i++) {
			asn1p_constraint_t *ct = l.leaf[i];
			int is_list = terminal->expr_type == ASN_CONSTR_SEQUENCE_OF
				|| terminal->expr_type == ASN_CONSTR_SET_OF;
			if((ct->type == ACT_CT_WCOMP) != is_list) continue;
			snprintf(names[n], sizeof(names[n]), "asn_inner_%d",
				 inner_counter++);
			if(!has_wcomp) {
				GEN_INCLUDE_STD("asn_inner_component");
				has_wcomp = 1;
			}
			if(is_list)
				emit_wcomp(arg, terminal, ct, names[n]);
			else
				emit_wcomps(arg, terminal, ct, names[n]);
			n++;
		}
	}
	free(l.leaf);
	if(n == 0) {
		REDIR(saved_target);
		return NULL;
	}
	if(n > 1 || base) {
		/* One function that calls them all */
		snprintf(fname, sizeof(fname), "asn_inner_%d", inner_counter++);
		OUT("static int\n");
		OUT("%s(const asn_TYPE_descriptor_t *td, const void *sptr,\n", fname);
		INDENT(+1);
		OUT("\t\tasn_app_constraint_failed_f *ctfailcb, void *app_key) {\n");
		for(i = 0; i < n; i++) {
			OUT("if(%s(td, sptr, ctfailcb, app_key))\n", names[i]);
			OUT("\treturn -1;\n");
		}
		if(base)
			OUT("return %s(td, sptr, ctfailcb, app_key);\n", base);
		else
			OUT("return 0;\n");
		INDENT(-1);
		OUT("}\n");
		OUT("\n");
	} else {
		snprintf(fname, sizeof(fname), "%s", names[0]);
	}
	REDIR(saved_target);
	return fname;
}
