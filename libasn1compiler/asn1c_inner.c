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
 * The constraints that are joined by a serial application or an
 * intersection are all required; those that are combined by UNION, EXCEPT or
 * ALL EXCEPT are a boolean expression of the checks of their parts (a part
 * that is not an inner constraint or a SIZE of a list is taken as the value
 * set that it may be: all values where it is added, none where it is taken
 * away, so that no value of the type is refused for it); constraints of an
 * extensible set (X.680 50.2 NOTE 6) are the same as its root's, the added
 * values are not known. A component's constraint may be an inner constraint
 * itself, at any depth. An absent component with a DEFAULT has the default
 * value in the abstract value (X.680 25.9), which a value constraint of the
 * component is checked against.
 */
#include "asn1c_internal.h"
#include "asn1c_constraint.h"
#include "asn1c_misc.h"
#include "asn1c_out.h"
#include "asn1c_naming.h"
#include "asn1c_ioc.h"

#include <asn1fix_export.h>

/* Numbers the names of the functions and tables; far from the unique indices */
static int inner_counter = 900000;

/* The associated type of EXTERNAL while its checks are emitted */
static const asn1p_expr_t *external_assoc;
/* Is the leaf in the making part of a set which is added (not taken away)? */
static int inner_upper = 1;

/*
 * The function that makes the inner checks of an expression, as emitted for
 * it last (the descriptor of the type names it for random filling).
 */
static struct named_s {
	const asn1p_expr_t *expr;
	const void *target;	/* the output it was emitted into */
	char name[100];
} *named;
static int named_count, named_size;

static void
named_set(const asn1p_expr_t *expr, const void *target, const char *name) {
	int i;
	for(i = 0; i < named_count; i++) {
		if(named[i].expr != expr) continue;
		named[i].target = target;
		snprintf(named[i].name, sizeof(named[i].name), "%s",
			 name ? name : "");
		return;
	}
	if(!name) return;
	if(named_count == named_size) {
		int ns = named_size ? named_size * 2 : 16;
		struct named_s *nn = realloc(named, ns * sizeof(*nn));
		if(!nn) abort();
		named = nn;
		named_size = ns;
	}
	named[named_count].expr = expr;
	named[named_count].target = target;
	snprintf(named[named_count].name, sizeof(named[named_count].name), "%s",
		 name);
	named_count++;
}

const char *
asn1c_inner_name(arg_t *arg, const asn1p_expr_t *expr) {
	int i;
	for(i = 0; i < named_count; i++)
		if(named[i].expr == expr && named[i].target == (const void *)arg->target)
			return named[i].name[0] ? named[i].name : NULL;
	return NULL;
}

/* The C expression of a set of values, as a boolean tree; "0" and "1" fold. */
static char *
e_dup(const char *s) {
	char *r = strdup(s);
	if(!r) abort();
	return r;
}

static char *
e_and(char *a, char *b) {
	char *r;
	if(!strcmp(a, "0") || !strcmp(b, "0")) {
		free(a); free(b);
		return e_dup("0");
	}
	if(!strcmp(a, "1")) { free(a); return b; }
	if(!strcmp(b, "1")) { free(b); return a; }
	r = malloc(strlen(a) + strlen(b) + 8);
	if(!r) abort();
	sprintf(r, "(%s && %s)", a, b);
	free(a); free(b);
	return r;
}

static char *
e_or(char *a, char *b) {
	char *r;
	if(!strcmp(a, "1") || !strcmp(b, "1")) {
		free(a); free(b);
		return e_dup("1");
	}
	if(!strcmp(a, "0")) { free(a); return b; }
	if(!strcmp(b, "0")) { free(b); return a; }
	r = malloc(strlen(a) + strlen(b) + 8);
	if(!r) abort();
	sprintf(r, "(%s || %s)", a, b);
	free(a); free(b);
	return r;
}

static char *
e_not(char *a) {
	char *r;
	if(!strcmp(a, "0")) { free(a); return e_dup("1"); }
	if(!strcmp(a, "1")) { free(a); return e_dup("0"); }
	r = malloc(strlen(a) + 8);
	if(!r) abort();
	sprintf(r, "!(%s)", a);
	free(a);
	return r;
}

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

static int
is_inner_leaf(const asn1p_constraint_t *ct) {
	return ct->type == ACT_CT_WCOMP || ct->type == ACT_CT_WCOMPS;
}

static int
has_ext(const asn1p_constraint_t *ct) {
	unsigned int i;
	for(i = 0; i < ct->el_count; i++)
		if(ct->elements[i]->type == ACT_EL_EXT) return 1;
	return 0;
}

/* Is there a WITH COMPONENT(S) in the set of values `ct` writes? */
static int
tree_has_inner(const asn1p_constraint_t *ct) {
	unsigned int i;

	if(!ct) return 0;
	switch(ct->type) {
	case ACT_CT_WCOMP:
	case ACT_CT_WCOMPS:
		return 1;
	case ACT_CA_SET:
	case ACT_CA_INT:
	case ACT_CA_CSV:
	case ACT_CA_UNI:
	case ACT_CA_EXC:
	case ACT_CA_AEX:
		for(i = 0; i < ct->el_count; i++)
			if(tree_has_inner(ct->elements[i])) return 1;
		return 0;
	default:
		return 0;
	}
}

/*
 * The parts of a constraint that are all required (serial application and
 * intersection, not of an extensible set), and are not made of the others.
 */
static void
flatten(leaves_t *l, asn1p_constraint_t *ct) {
	unsigned int i;

	if(!ct) return;
	if((ct->type == ACT_CA_SET || ct->type == ACT_CA_INT) && !has_ext(ct)) {
		for(i = 0; i < ct->el_count; i++)
			flatten(l, ct->elements[i]);
		return;
	}
	leaves_add(l, ct);
}

static const char *
cname(const asn1p_constraint_t *c) {
	if(c->type == ACT_EL_VALUE && c->value
	   && c->value->type == ATV_REFERENCED && c->value->value.reference
	   && c->value->value.reference->comp_count == 1)
		return c->value->value.reference->components[0].name;
	return NULL;
}

static int
is_list_type(asn1p_expr_type_e t) {
	return t == ASN_CONSTR_SEQUENCE_OF || t == ASN_CONSTR_SET_OF;
}

static int
is_structured_type(asn1p_expr_type_e t) {
	return t == ASN_CONSTR_SEQUENCE || t == ASN_CONSTR_SET
	       || t == ASN_CONSTR_CHOICE || is_list_type(t);
}

static asn1p_expr_t *
term_of(arg_t *arg, asn1p_expr_t *e) {
	return asn1f_find_terminal_type_ex(arg->asn, arg->ns, e);
}

/*
 * Can the inner value constraint of a component of this type be emitted?
 * (A constraint of a type that is itself inner subtyped is made by other
 * functions.)
 */
static int
inner_value_ok(arg_t *arg, asn1p_expr_t *comp) {
	asn1p_expr_t *t = term_of(arg, comp);
	if(!t) return 0;
	switch(t->expr_type) {
	case ASN_BASIC_BOOLEAN:
	case ASN_BASIC_INTEGER:
	case ASN_BASIC_ENUMERATED:
	case ASN_BASIC_BIT_STRING:
	case ASN_BASIC_OCTET_STRING:
	case ASN_BASIC_REAL:
	case ASN_BASIC_UTCTime:
	case ASN_BASIC_GeneralizedTime:
	case ASN_BASIC_TIME:
	case ASN_BASIC_DATE:
	case ASN_BASIC_TIME_OF_DAY:
	case ASN_BASIC_DATE_TIME:
	case ASN_BASIC_DURATION:
	case ASN_CONSTR_SEQUENCE_OF:
	case ASN_CONSTR_SET_OF:
	case ASN_CONSTR_SEQUENCE:
	case ASN_CONSTR_SET:
	case ASN_CONSTR_CHOICE:
	case ASN_BASIC_OBJECT_IDENTIFIER:
	case ASN_BASIC_RELATIVE_OID:
		return 1;
	default:
		return (t->expr_type & ASN_STRING_MASK) ? 1 : 0;
	}
}

/*
 * Emit "static int <name>(td, sptr, ctfailcb, app_key)" that checks the
 * constraint `ct` of the value of the type of `comp`. Returns -1 on failure.
 */
int
asn1c_emit_value_check(arg_t *arg, asn1p_expr_t *comp, asn1p_constraint_t *ct,
		 const char *name) {
	arg_t tmp_arg = *arg;
	int idx = inner_counter++;
	int r;

	tmp_arg.expr = comp;
	OUT("static int CC_NOTUSED\n");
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

static char *emit_checks(arg_t *arg, asn1p_expr_t *comp, asn1p_constraint_t *ct,
			 int with_value);

/* One name of a check function made by emit_checks() */
static char *
new_name(void) {
	char buf[64];
	snprintf(buf, sizeof(buf), "asn_inner_%d", inner_counter++);
	return e_dup(buf);
}

/* A function that makes the checks of names[0..n) all, returns its name */
/* Does the constraint have a SIZE? */
static int
inner_has_size(const asn1p_constraint_t *ct) {
	unsigned int i;

	if(!ct) return 0;
	if(ct->type == ACT_CT_SIZE) return 1;
	for(i = 0; i < ct->el_count; i++)
		if(inner_has_size(ct->elements[i])) return 1;
	return 0;
}

/* Does the constraint name a single value of a component? */
static int
inner_has_values(const asn1p_constraint_t *ct) {
	unsigned int i;

	if(!ct || ct->type == ACT_CT_SIZE || ct->type == ACT_CT_FROM
	   || ct->type == ACT_CA_CRC)
		return 0;
	if(ct->type == ACT_EL_VALUE) return 1;
	for(i = 0; i < ct->el_count; i++)
		if(inner_has_values(ct->elements[i])) return 1;
	return 0;
}

static char *
emit_all(arg_t *arg, char **names, int n, int fills) {
	char *name;
	int i;

	if(n == 0) return NULL;
	if(n == 1) return e_dup(names[0]);
	name = new_name();
	OUT("static int CC_NOTUSED\n");
	OUT("%s(const asn_TYPE_descriptor_t *td, const void *sptr,\n", name);
	INDENT(+1);
	OUT("\t\tasn_app_constraint_failed_f *ctfailcb, void *app_key) {\n");
	if(fills) {
		/* each part fills its components, whatever another says */
		OUT("if(ctfailcb == asn_inner_fill_request) {\n");
		for(i = 0; i < n; i++)
			OUT("\t(void)%s(td, sptr, ctfailcb, app_key);\n",
			    names[i]);
		OUT("\treturn 0;\n");
		OUT("}\n");
	}
	for(i = 0; i < n; i++) {
		OUT("if(%s(td, sptr, ctfailcb, app_key))\n", names[i]);
		OUT("\treturn -1;\n");
	}
	OUT("return 0;\n");
	INDENT(-1);
	OUT("}\n");
	OUT("\n");
	return name;
}

/* WITH COMPONENT of the SEQUENCE OF or SET OF `terminal` */
/* MIN<.. and ..<MAX of an inner FROM end where the inner type does */
static void
close_inner_ends(arg_t *arg, asn1p_expr_t *el, asn1p_constraint_t *ct) {
	asn1p_expr_t *t = WITH_MODULE_NAMESPACE(el->module, ns,
		asn1f_find_terminal_type_ex(arg->asn, ns, el));

	if(t && asn1f_close_open_ends(ct, el->combined_constraints,
				      t->expr_type))
		abort();
}

static char *
emit_wcomp(arg_t *arg, asn1p_expr_t *terminal, asn1p_constraint_t *ct) {
	asn1p_expr_t *el = TQ_FIRST(&terminal->members);
	char *name = new_name();
	char *vfn = NULL;

	if(el && ct->el_count == 1) {
		close_inner_ends(arg, el, ct->elements[0]);
		vfn = emit_checks(arg, el, ct->elements[0], 1);
	}
	OUT("static int CC_NOTUSED\n");
	OUT("%s(const asn_TYPE_descriptor_t *td, const void *sptr,\n", name);
	INDENT(+1);
	OUT("\t\tasn_app_constraint_failed_f *ctfailcb, void *app_key) {\n");
	OUT("size_t i;\n");
	OUT("\n");
	OUT("(void)td; (void)sptr; (void)ctfailcb; (void)app_key;\n");
	if(vfn && inner_has_values(ct)) {
		OUT("if(ctfailcb == asn_inner_fill_request) {\n");
		INDENT(+1);
		OUT("for(i = 0; i < asn_inner_list_count(sptr); i++)\n");
		OUT("\tasn_inner_fill(td->elements[0].type,\n");
		OUT("\t\tasn_inner_list_element(sptr, i), %s, %d);\n", vfn,
		    inner_has_size(ct));
		OUT("return 0;\n");
		INDENT(-1);
		OUT("}\n");
	}
	if(vfn) {
		OUT("for(i = 0; i < asn_inner_list_count(sptr); i++) {\n");
		INDENT(+1);
		OUT("const void *ep = asn_inner_list_element(sptr, i);\n");
		OUT("if(ep && %s(td->elements[0].type, ep, ctfailcb, app_key)) {\n",
		    vfn);
		INDENT(+1);
		OUT("ASN__CTFAIL(app_key, td, sptr,\n");
		OUT("\t\"%%s: WITH COMPONENT: an element does not satisfy it (%%s:%%d)\",\n");
		OUT("\ttd->name, __FILE__, __LINE__);\n");
		OUT("return -1;\n");
		INDENT(-1);
		OUT("}\n");
		INDENT(-1);
		OUT("}\n");
	} else {
		OUT("(void)i;\n");
	}
	OUT("return 0;\n");
	INDENT(-1);
	OUT("}\n");
	OUT("\n");
	free(vfn);
	return name;
}

/* Look for the component `name` of the value */
static void
emit_find(arg_t *arg, const asn1p_expr_t *terminal, const char *name,
	  int is_choice) {
	/* the one component of EXTERNAL_t which the view does not hold */
	if(terminal == external_assoc && !strcmp(name, "data-value-descriptor")) {
		OUT("st = asn_inner_component(&asn_DEF_EXTERNAL,\n");
		OUT("\t((const asn_EXTERNAL_associated_t *)sptr)->external,\n");
		OUT("\t\"%s\", 0, &elm, &cptr);\n", name);
	} else {
		OUT("st = asn_inner_component(td, sptr, \"%s\", %d, &elm, &cptr);\n",
		    name, is_choice);
	}
}

/* WITH COMPONENTS of the SEQUENCE, SET or CHOICE `terminal` */
static char *
emit_wcomps(arg_t *arg, asn1p_expr_t *terminal, asn1p_constraint_t *ct) {
	int is_choice = (terminal->expr_type == ASN_CONSTR_CHOICE);
	int full = !(ct->el_count && ct->elements[0]->type == ACT_EL_EXT);
	unsigned int first = full ? 0 : 1;
	unsigned int i;
	int idx, flags;
	asn1p_expr_t *m;
	char *name = new_name();
	char **vfn;

	vfn = calloc(ct->el_count + 1, sizeof(*vfn));
	if(!vfn) abort();

	/* The value checks, before the function that calls them */
	for(i = first; i < ct->el_count; i++) {
		asn1p_constraint_t *nc = ct->elements[i];
		const char *n = cname(nc);
		if(!n || nc->el_count != 1) continue;
		m = asn1f_inner_component(terminal, n, &flags, &idx);
		if(!m) continue;
		close_inner_ends(arg, m, nc->elements[0]);
		vfn[i] = emit_checks(arg, m, nc->elements[0], 1);
	}

	OUT("static int CC_NOTUSED\n");
	OUT("%s(const asn_TYPE_descriptor_t *td, const void *sptr,\n", name);
	INDENT(+1);
	OUT("\t\tasn_app_constraint_failed_f *ctfailcb, void *app_key) {\n");
	OUT("const asn_TYPE_member_t *elm;\n");
	OUT("const void *cptr;\n");
	OUT("int st;\n");
	OUT("\n");
	OUT("(void)td; (void)sptr; (void)ctfailcb; (void)app_key;\n");
	OUT("(void)elm; (void)cptr; (void)st;\n");

	/* Random filling: listed values for the components which need one */
	if(inner_has_values(ct)) {
		OUT("\n");
		OUT("if(ctfailcb == asn_inner_fill_request) {\n");
		INDENT(+1);
		for(i = first; i < ct->el_count; i++) {
			const char *n = cname(ct->elements[i]);
			if(!vfn[i] || !inner_has_values(ct->elements[i]))
				continue;
			emit_find(arg, terminal, n, is_choice);
			OUT("if(st == ASN_INNER_PRESENT");
			if(terminal == external_assoc && !strcmp(n, "data-value"))
				OUT(" && asn_EXTERNAL_data_known(cptr)");
			OUT(")\n");
			OUT("\tasn_inner_fill(elm->type, cptr, %s, %d);\n",
			    vfn[i], inner_has_size(ct->elements[i]));
		}
		OUT("return 0;\n");
		INDENT(-1);
		OUT("}\n");
	}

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
		if(!require_present && !require_absent && !vfn[i]) continue;
		OUT("\n");
		emit_find(arg, terminal, n, is_choice);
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
		if(vfn[i]) {
			/*
			 * The octets of data-value of an EXTERNAL may not be
			 * known: then it is in the set where the set is added,
			 * and not in it where the set is taken away.
			 */
			int unknown = terminal == external_assoc
				&& !strcmp(n, "data-value");
			if(unknown && !inner_upper) {
				OUT("if(!asn_EXTERNAL_data_known(cptr))\n");
				OUT("\treturn -1;\n");
			}
			OUT("if(st == ASN_INNER_PRESENT\n");
			if(unknown && inner_upper)
				OUT("   && asn_EXTERNAL_data_known(cptr)\n");
			OUT("   && %s(elm->type, cptr, ctfailcb, app_key))\n", vfn[i]);
			OUT("\treturn -1;\n");
			if((flags & ASN1F_INNER_DEFAULT) && !is_choice) {
				/* absent, also with its [[ ]] group absent (X.680 25.12): the
				 * abstract value has the DEFAULT one */
				OUT("if(st == ASN_INNER_ABSENT || st == ASN_INNER_NO_HOLDER) {\n");
				INDENT(+1);
				OUT("void *dv;\n");
				OUT("if(asn_inner_default(elm, &dv) == 0) {\n");
				INDENT(+1);
				OUT("int r = %s(elm->type, dv, ctfailcb, app_key);\n",
				    vfn[i]);
				OUT("asn_inner_default_free(elm, dv);\n");
				OUT("if(r) return -1;\n");
				INDENT(-1);
				OUT("}\n");
				INDENT(-1);
				OUT("}\n");
			}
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
			emit_find(arg, terminal, m->Identifier, is_choice);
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
	for(i = 0; i < ct->el_count; i++) free(vfn[i]);
	free(vfn);
	return name;
}

/* The leaf `ct`, one of WITH COMPONENT(S) or SIZE: its function, or NULL */
static char *
emit_leaf(arg_t *arg, asn1p_expr_t *comp, asn1p_expr_t *term,
	  asn1p_constraint_t *ct) {
	if(ct->type == ACT_CT_WCOMP && is_list_type(term->expr_type))
		return emit_wcomp(arg, term, ct);
	if(ct->type == ACT_CT_WCOMPS && !is_list_type(term->expr_type)
	   && is_structured_type(term->expr_type))
		return emit_wcomps(arg, term, ct);
	if(ct->type == ACT_CT_SIZE && is_list_type(term->expr_type)) {
		char *name = new_name();
		asn1c_emit_value_check(arg, comp, ct, name);
		return name;
	}
	return NULL;
}

/*
 * The C expression (true if the value is in the set `ct` writes) of a
 * constraint that combines inner ones by UNION, EXCEPT, ALL EXCEPT, with the
 * checks that it uses emitted if `emit`. The set that the value is in has
 * parts that are not known (a part that is not checked here, the values added
 * by an extension marker): `upper` takes them for all values (it is
 * the set where it is added), else for none (where it is taken away).
 */
static char *
tree_expr(arg_t *arg, asn1p_expr_t *comp, asn1p_expr_t *term,
	  asn1p_constraint_t *ct, int upper, int emit) {
	unsigned int i;
	char *r, *name;

	switch(ct->type) {
	case ACT_CT_WCOMP:
	case ACT_CT_WCOMPS:
	case ACT_CT_SIZE: {
		char buf[160];
		int applies = ct->type == ACT_CT_WCOMPS
			? (!is_list_type(term->expr_type)
			   && is_structured_type(term->expr_type))
			: is_list_type(term->expr_type);
		if(!applies) return e_dup(upper ? "1" : "0");
		if(!emit) return e_dup("f");
		{
			int outer = inner_upper;
			inner_upper = upper;
			name = emit_leaf(arg, comp, term, ct);
			inner_upper = outer;
		}
		if(!name) return e_dup(upper ? "1" : "0");
		snprintf(buf, sizeof(buf), "%s(td, sptr, 0, 0) == 0", name);
		free(name);
		return e_dup(buf);
	}
	case ACT_EL_VALUE: {
		char buf[160];
		/* a single value beside inner constraints (X.680 51.2) */
		/* not where it is taken away: a check passes a value which it
		 * cannot tell */
		if(!upper || !is_structured_type(term->expr_type)
		   || comp == external_assoc || !inner_value_ok(arg, comp))
			return e_dup(upper ? "1" : "0");
		if(!emit) return e_dup("f");
		name = new_name();
		asn1c_emit_value_check(arg, comp, ct, name);
		snprintf(buf, sizeof(buf), "%s(td, sptr, 0, 0) == 0", name);
		free(name);
		return e_dup(buf);
	}
	case ACT_CA_SET:
	case ACT_CA_INT:
		if(has_ext(ct) && upper) return e_dup("1");
		r = e_dup("1");
		for(i = 0; i < ct->el_count; i++) {
			if(ct->elements[i]->type == ACT_EL_EXT) continue;
			r = e_and(r, tree_expr(arg, comp, term, ct->elements[i],
					       upper, emit));
		}
		return r;
	case ACT_CA_UNI:
	case ACT_CA_CSV:
		if(has_ext(ct) && upper) return e_dup("1");
		r = e_dup("0");
		for(i = 0; i < ct->el_count; i++) {
			/* the root, not the additions, is for sure in the set */
			if(ct->elements[i]->type == ACT_EL_EXT) break;
			r = e_or(r, tree_expr(arg, comp, term, ct->elements[i],
					      upper, emit));
		}
		return r;
	case ACT_CA_EXC: {
		char *b, *a;
		if(ct->el_count != 2) return e_dup(upper ? "1" : "0");
		/* Evaluate right operand first to match GCC's historic order. */
		b = e_not(tree_expr(arg, comp, term, ct->elements[1],
				    !upper, emit));
		a = tree_expr(arg, comp, term, ct->elements[0], upper, emit);
		return e_and(a, b);
	}
	case ACT_CA_AEX:
		if(ct->el_count != 1) return e_dup(upper ? "1" : "0");
		return e_not(tree_expr(arg, comp, term, ct->elements[0], !upper,
				       emit));
	default:
		return e_dup(upper ? "1" : "0");
	}
}

/* A function that checks `ct`, which combines inner constraints, as a set */
static char *
emit_tree(arg_t *arg, asn1p_expr_t *comp, asn1p_expr_t *term,
	  asn1p_constraint_t *ct) {
	char *e = tree_expr(arg, comp, term, ct, 1, 0);
	char *name;

	if(!strcmp(e, "1")) {	/* every value is in the set */
		free(e);
		return NULL;
	}
	free(e);
	e = tree_expr(arg, comp, term, ct, 1, 1);
	name = new_name();
	OUT("static int CC_NOTUSED\n");
	OUT("%s(const asn_TYPE_descriptor_t *td, const void *sptr,\n", name);
	INDENT(+1);
	OUT("\t\tasn_app_constraint_failed_f *ctfailcb, void *app_key) {\n");
	OUT("(void)td; (void)sptr; (void)ctfailcb; (void)app_key;\n");
	OUT("if(!(%s)) {\n", e);
	INDENT(+1);
	OUT("ASN__CTFAIL(app_key, td, sptr,\n");
	OUT("\t\"%%s: WITH COMPONENT(S): the value is not in the set (%%s:%%d)\",\n");
	OUT("\ttd->name, __FILE__, __LINE__);\n");
	OUT("return -1;\n");
	INDENT(-1);
	OUT("}\n");
	OUT("return 0;\n");
	INDENT(-1);
	OUT("}\n");
	OUT("\n");
	free(e);
	return name;
}

/*
 * The function that checks the value of the type of `comp` against the
 * constraint `ct`: its inner constraints always and, with `with_value`, the
 * rest (the value constraint of a component, by the code that checks a
 * constraint of the type of the component). NULL if there is nothing to
 * check. The caller frees the name.
 */
static char *emit_associated(arg_t *arg, asn1p_expr_t *term,
	asn1p_expr_t *assoc, asn1p_constraint_t *ct);

static char *
emit_checks(arg_t *arg, asn1p_expr_t *comp, asn1p_constraint_t *ct,
	    int with_value) {
	asn1p_expr_t *term = term_of(arg, comp);
	leaves_t items = { 0, 0, 0 }, rest = { 0, 0, 0 };
	char *names[64];
	int n = 0, i;
	char *r;

	if(!ct || !term) return NULL;
	if(tree_has_inner(ct)) {
		asn1p_expr_t *assoc =
			asn1f_associated_type(arg->expr->module, term);
		if(assoc) return emit_associated(arg, term, assoc, ct);
	}
	if(!is_structured_type(term->expr_type) || !tree_has_inner(ct)) {
		/* Not made of inner constraints: only a value check */
		if(!with_value || !inner_value_ok(arg, comp)) return NULL;
		r = new_name();
		asn1c_emit_value_check(arg, comp, ct, r);
		return r;
	}

	flatten(&items, ct);
	for(i = 0; i < items.count && n < 62; i++) {
		asn1p_constraint_t *it = items.leaf[i];
		char *nm = NULL;
		if(!tree_has_inner(it)) {
			leaves_add(&rest, it);
		} else if(is_inner_leaf(it)) {
			nm = emit_leaf(arg, comp, term, it);
		} else {
			nm = emit_tree(arg, comp, term, it);
		}
		if(nm) names[n++] = nm;
	}
	if(with_value && rest.count && inner_value_ok(arg, comp)) {
		/* The value constraint that the others make, first */
		asn1p_constraint_t tmp;
		char *vn = new_name();
		memset(&tmp, 0, sizeof(tmp));
		tmp.type = ACT_CA_SET;
		tmp.elements = rest.leaf;
		tmp.el_count = rest.count;
		tmp.el_size = rest.count;
		asn1c_emit_value_check(arg, comp, &tmp, vn);
		memmove(names + 1, names, n * sizeof(names[0]));
		names[0] = vn;
		n++;
	}
	free(items.leaf);
	free(rest.leaf);
	r = emit_all(arg, names, n, inner_has_values(ct));
	for(i = 0; i < n; i++) free(names[i]);
	return r;
}

/*
 * The inner constraints of EXTERNAL, EMBEDDED PDV and CHARACTER STRING are
 * those of the associated type (X.680 37.5, 36.5, 44.5), whose components are
 * the ones of the C structure.  EXTERNAL_t has others: its check is made of
 * a view of the value as the associated type.
 */
static char *
emit_associated(arg_t *arg, asn1p_expr_t *term, asn1p_expr_t *assoc,
		asn1p_constraint_t *ct) {
	const asn1p_expr_t *outer = external_assoc;
	asn1p_constraint_t *values;
	arg_t tmp = *arg;
	char *inner, *name;

	/* the components are INTEGER_t, not native numbers */
	tmp.flags |= A1C_USE_WIDE_TYPES;
	external_assoc = term->expr_type == ASN_BASIC_EXTERNAL ? assoc : NULL;
	if(external_assoc) GEN_INCLUDE_STD("EXTERNAL_associated");
	/* the values which the constraint names, by their values */
	values = asn1f_resolve_associated(arg->asn, arg->ns, arg->expr, assoc,
		ct);
	inner = emit_checks(&tmp, assoc, values ? values : ct, 0);
	asn1p_constraint_free(values);
	external_assoc = outer;
	if(!inner || term->expr_type != ASN_BASIC_EXTERNAL) return inner;

	name = new_name();
	OUT("static int CC_NOTUSED\n");
	OUT("%s(const asn_TYPE_descriptor_t *td, const void *sptr,\n", name);
	INDENT(+1);
	OUT("\t\tasn_app_constraint_failed_f *ctfailcb, void *app_key) {\n");
	OUT("asn_TYPE_descriptor_t type = asn_DEF_EMBEDDED_PDV;\n");
	OUT("asn_EXTERNAL_associated_t view;\n");
	OUT("\n");
	OUT("type.name = td->name;\n");
	OUT("asn_EXTERNAL_associate(&view, (const EXTERNAL_t *)sptr);\n");
	if(inner_has_values(ct)) {
		OUT("if(ctfailcb == asn_inner_fill_request) {\n");
		INDENT(+1);
		OUT("(void)%s(&type, &view, ctfailcb, app_key);\n", inner);
		OUT("asn_EXTERNAL_write_back(&view,\n");
		OUT("\t(EXTERNAL_t *)(uintptr_t)sptr);\n");
		OUT("return 0;\n");
		INDENT(-1);
		OUT("}\n");
	}
	OUT("return %s(&type, &view, ctfailcb, app_key);\n", inner);
	INDENT(-1);
	OUT("}\n");
	OUT("\n");
	free(inner);
	return name;
}

/*
 * Emit the checks of the inner subtyping constraints that `expr` writes. If
 * there are some returns the name of the function that makes them (valid
 * until the next call), else NULL. With `base`, a function that makes them
 * and then calls `base` (a function of the skeletons) is emitted instead.
 * `fill_only` emits them for the descriptor of a type that has no
 * constraint of its own, which random filling draws values for, but the
 * check of the value is its parent's.
 */
static const char *
inner_emit(arg_t *arg, asn1p_expr_t *expr, const char *base, int fill_only) {
	static char fname[100];
	asn1p_expr_t *terminal;
	char *inner, *wrap = NULL;
	int saved_target;
	int values;
	int sized;	/* a list whose sizes have exclusions */
	int associated;	/* EXTERNAL, EMBEDDED PDV, CHARACTER STRING */

	named_set(expr, arg->target, NULL);
	if(arg->flags & A1C_NO_CONSTRAINTS) return NULL;
	/* Only a type that has constraints of its own: a type that is just
	 * another one is checked by it */
	if(!expr->combined_constraints) return NULL;
	if(!expr->constraints && !fill_only) return NULL;
	if(expr->lhs_params && expr->spec_index == -1) return NULL;
	terminal = term_of(arg, expr);
	if(!terminal) return NULL;
	associated = asn1f_associated_type(expr->module, terminal) != NULL;
	if(!associated && !is_structured_type(terminal->expr_type))
		return NULL;
	/* The single values of the type's own assignment (X.680 51.2): those
	 * written in place are checked with the component or element */
	values = base && !arg->embed && !associated
		&& asn1c_constraint_has_single_value(expr->combined_constraints);
	sized = base && asn1c_list_has_excluded_sizes(arg, expr);
	if(!values && !sized && !tree_has_inner(expr->combined_constraints))
		return NULL;

	saved_target = arg->target->target;
	REDIR(OT_CODE);
	if(tree_has_inner(expr->combined_constraints))
		GEN_INCLUDE_STD("asn_inner_component");
	inner = emit_checks(arg, expr, expr->combined_constraints, values);
	if(!inner && !sized) {
		REDIR(saved_target);
		return NULL;
	}
	named_set(expr, arg->target, inner);
	if(base) {
		wrap = new_name();
		OUT("static int\n");
		OUT("%s(const asn_TYPE_descriptor_t *td, const void *sptr,\n", wrap);
		INDENT(+1);
		OUT("\t\tasn_app_constraint_failed_f *ctfailcb, void *app_key) {\n");
		asn1c_constraint_fill_values(arg, terminal->expr_type,
			expr->combined_constraints);
		if(sized) asn1c_emit_list_size_check(arg, expr);
		if(inner) {
			OUT("if(%s(td, sptr, ctfailcb, app_key))\n", inner);
			OUT("\treturn -1;\n");
		}
		OUT("return %s(td, sptr, ctfailcb, app_key);\n", base);
		INDENT(-1);
		OUT("}\n");
		OUT("\n");
	}
	snprintf(fname, sizeof(fname), "%s", wrap ? wrap : inner);
	free(inner);
	free(wrap);
	REDIR(saved_target);
	return fname;
}

const char *
asn1c_inner_emit(arg_t *arg, asn1p_expr_t *expr, const char *base) {
	return inner_emit(arg, expr, base, 0);
}

/* The descriptor of a type with no constraint of its own, see inner_emit() */
const char *
asn1c_inner_emit_fill(arg_t *arg, asn1p_expr_t *expr) {
	inner_emit(arg, expr, NULL, 1);
	return asn1c_inner_name(arg, expr);
}

/*
 * The type constraint of an open type (X.680 51.6): the value is kept as its
 * encoding (OPEN_TYPE_raw_t), and the check of a value received in BER, XER
 * or JER decodes it as the type (OPEN_TYPE_value_is(), OPEN_TYPE_raw.c).
 */

/* Is there a type, or a value of a type, in the set of values `ct` writes? */
static int
oc_written(const asn1p_constraint_t *ct) {
	unsigned int i;

	if(!ct) return 0;
	if(ct->type == ACT_CA_CRC) return 0;
	if(ct->type == ACT_EL_TYPE || ct->type == ACT_EL_VALUE) return 1;
	for(i = 0; i < ct->el_count; i++)
		if(oc_written(ct->elements[i])) return 1;
	return 0;
}

int
asn1c_has_contained(arg_t *arg, asn1p_expr_t *expr) {
	return !(arg->flags & A1C_NO_CONSTRAINTS) && expr->constraints
		&& oc_written(expr->combined_constraints);
}

struct oc {
	arg_t *arg;
	asn1p_expr_t *expr;	/* the component */
	const char *unchecked;	/* why a part is not checked, for the warning */
	int checks;		/* the number of OPEN_TYPE_value_is() calls */
	/* beside a component relation: the type of the row, whose value
	 * "v" points to; its descriptor is "vtd" */
	asn1p_expr_t *alt;
};

static asn1p_expr_t *
oc_referred(arg_t *arg, asn1p_expr_t *e) {
	asn1p_expr_t *ref = WITH_MODULE_NAMESPACE(e->module, ns,
		asn1f_lookup_symbol_ex(arg->asn, ns, e, e->reference));
	return ref;
}

/*
 * Does the type hold an open type, whose value could be checked again from
 * the check of the value, without a bound? (later): it holds an extensible
 * ENUMERATED, whose values of a later version XER and JER do not decode.
 */
static int
oc_holds_open(arg_t *arg, asn1p_expr_t *e, const asn1p_expr_t **seen,
	      int *nseen, int *later) {
	asn1p_expr_t *m;
	int i;

	for(i = 0; i < *nseen; i++)
		if(seen[i] == e) return 0;
	if(*nseen >= 512) return 1;
	seen[(*nseen)++] = e;

	if(e->expr_type == ASN_CONSTR_OPEN_TYPE
	   || e->expr_type == ASN_TYPE_ANY || asn1c_is_open_value(arg, e))
		return 1;
	if(e->expr_type == A1TC_REFERENCE && e->reference) {
		const asn1p_ref_t *ref = e->reference;
		const char *last = ref->components[ref->comp_count - 1].name;
		/* a type field of a class: an open type */
		if(last[0] == '&' && last[1] >= 'A' && last[1] <= 'Z') return 1;
		m = last[0] == '&' ? term_of(arg, e) : oc_referred(arg, e);
		if(!m || oc_holds_open(arg, m, seen, nseen, later)) return 1;
	}
	if(e->expr_type == ASN_BASIC_ENUMERATED) {
		TQ_FOR(m, &e->members, next)
			if(m->expr_type == A1TC_EXTENSIBLE) *later = 1;
		return 0;
	}
	TQ_FOR(m, &e->members, next)
		if(oc_holds_open(arg, m, seen, nseen, later)) return 1;
	return 0;
}

static char *oc_expr(struct oc *oc, const asn1p_constraint_t *ct);

static int
oc_extensible(const asn1p_constraint_t *ct) {
	unsigned int i;

	if(!ct) return 0;
	if(ct->type == ACT_EL_EXT) return 1;
	for(i = 0; i < ct->el_count; i++)
		if(oc_extensible(ct->elements[i])) return 1;
	return 0;
}

/* The C string literal of an XER text */
static char *
oc_literal(const char *text) {
	const unsigned char *p = (const unsigned char *)text;
	char *s = malloc(4 * strlen(text) + 32), *o = s;

	if(!s) return NULL;
	o += sprintf(o, "\"<d>");
	for(; *p; p++) {
		if(*p == '"' || *p == '\\' || *p == '?' || *p < 0x20
		   || *p >= 0x7f)
			o += sprintf(o, "\\%03o", *p);
		else
			*o++ = *p;
	}
	strcpy(o, "</d>\"");
	return s;
}

/* A test of "v", a value of oc->alt, against the constraint `ct` */
static char *
oc_alt_check(struct oc *oc, const asn1p_constraint_t *ct) {
	arg_t tmp = *oc->arg;
	char check[64];

	tmp.expr = oc->alt;
	snprintf(check, sizeof(check), "asn_contained_%d", inner_counter++);
	asn1c_emit_value_check(&tmp, oc->alt,
		(asn1p_constraint_t *)(uintptr_t)ct, check);
	return asn1c_strprintf("!%s(vtd, v, 0, 0)", check);
}

/* TIME and the useful time types, "[UNIVERSAL n] IMPLICIT TIME" (38.4) */
static int
oc_is_time(asn1p_expr_type_e t) {
	return t >= ASN_BASIC_TIME && t <= ASN_BASIC_DURATION;
}

/* Tagged VisibleString (X.680 46.3, 47.3) */
static int
oc_is_clock(asn1p_expr_type_e t) {
	return t == ASN_BASIC_UTCTime || t == ASN_BASIC_GeneralizedTime;
}

/* Does `type`, or a type which it is defined from, have a constraint? */
static int
oc_constrained(struct oc *oc, asn1p_expr_t *e) {
	int i;

	for(i = 0; i < 100 && e; i++) {
		if(e->combined_constraints || e->constraints) return 1;
		e = e->expr_type == A1TC_REFERENCE && !e->rhs_pspecs
			? oc_referred(oc->arg, e) : NULL;
	}
	return 0;
}

/*
 * oc_extensible(), where "..." first in WITH COMPONENTS is not an extension
 * marker: it makes a partial specification (X.680 51.8.7).
 */
static int
oc_definition_extensible(const asn1p_constraint_t *ct) {
	unsigned int i;

	if(!ct) return 0;
	if(ct->type == ACT_EL_EXT) return 1;
	for(i = 0; i < ct->el_count; i++) {
		if(ct->type == ACT_CT_WCOMPS && ct->elements[i]->type == ACT_EL_EXT)
			continue;
		if(oc_definition_extensible(ct->elements[i])) return 1;
	}
	return 0;
}

/* Is a constraint of `e`, or of a type it is defined from to `term`, so? */
static int
oc_chain_extensible(struct oc *oc, asn1p_expr_t *e, const asn1p_expr_t *term) {
	int i;

	for(i = 0; i < 100 && e && e != term; i++) {
		if(oc_definition_extensible(e->combined_constraints
					    ? e->combined_constraints
					    : e->constraints))
			return 1;
		e = e->expr_type == A1TC_REFERENCE && !e->rhs_pspecs
			? oc_referred(oc->arg, e) : NULL;
	}
	return 0;
}

/* The place of the item `name` of an ENUMERATED: 0 before "...", 1 after it,
 * -1 when there is no such item */
static int
oc_enum_item(const asn1p_expr_t *e, const char *name) {
	const asn1p_expr_t *m;
	int after = 0;

	TQ_FOR(m, &(e->members), next) {
		if(m->expr_type == A1TC_EXTENSIBLE) after = 1;
		else if(m->Identifier && !strcmp(m->Identifier, name))
			return after;
	}
	return -1;
}

static int
oc_enum_extensible(const asn1p_expr_t *e) {
	const asn1p_expr_t *m;

	TQ_FOR(m, &(e->members), next)
		if(m->expr_type == A1TC_EXTENSIBLE) return 1;
	return 0;
}

/*
 * Are two ENUMERATED definitions identical type definitions (X.680 C.4.1): the
 * same items with the same numbers, extensible alike, the same root?
 */
static int
oc_same_enumeration(struct oc *oc, asn1p_expr_t *a, asn1p_expr_t *b) {
	const asn1p_expr_t *m;

	if(a->expr_type != ASN_BASIC_ENUMERATED
	   || b->expr_type != ASN_BASIC_ENUMERATED
	   || asn1c_same_type(oc->arg, a, b) != 1
	   || oc_enum_extensible(a) != oc_enum_extensible(b))
		return 0;
	TQ_FOR(m, &(a->members), next) {
		if(m->expr_type == A1TC_EXTENSIBLE || !m->Identifier) continue;
		if(oc_enum_item(a, m->Identifier)
		   != oc_enum_item(b, m->Identifier))
			return 0;
	}
	return 1;
}

/*
 * The constraints which a constructed or ENUMERATED type of a row adds to the
 * definition `term` which it shares with the value "v" (X.682 10.20): the
 * value is held in the same C type, so their checks can be made.  A type which
 * has a name is checked by its descriptor, a type written in an object by
 * functions of its own.  What an extensible constraint refuses is not known.
 */
static char *
oc_definition_test(struct oc *oc, asn1p_expr_t *type, asn1p_expr_t *term) {
	arg_t tmp = *oc->arg;
	arg_t *arg = oc->arg;	/* of OUT() */
	asn1p_expr_t *e = type, *from = NULL;
	char *test = NULL, *one, *both;
	int i;

	for(i = 0; i < 100 && e && e != term; i++) {
		asn1p_constraint_t *c = e->combined_constraints
			? e->combined_constraints : e->constraints;
		int named = from && !e->parent_expr && oc_constrained(oc, e)
			&& !oc_chain_extensible(oc, e, term);

		one = NULL;
		if(named) {
			char *name;
			tmp.expr = from;
			name = e_dup(asn1c_type_name(&tmp, from, TNF_SAFE));
			GEN_INCLUDE(asn1c_type_name(&tmp, from, TNF_INCLUDE));
			OUT("extern asn_TYPE_descriptor_t asn_DEF_%s;\n", name);
			one = asn1c_strprintf("(fill ? asn_inner_fill(\n"
				"\t\t\t&asn_DEF_%s, v, asn_DEF_%s.encoding_constraints"
				".general_constraints, 0)\n\t\t: (void)0,\n"
				"\t\t!asn_DEF_%s.encoding_constraints"
				".general_constraints(&asn_DEF_%s, v, 0, 0))",
				name, name, name, name);
			free(name);
		} else if(c && !oc_definition_extensible(c)) {
			char check[64];
			const char *inner;
			tmp.expr = e;
			snprintf(check, sizeof(check), "asn_contained_%d",
				 inner_counter++);
			asn1c_emit_value_check(&tmp, e, c, check);
			inner = asn1c_inner_emit(&tmp, e, check);
			if(!inner) inner = check;
			one = asn1c_strprintf("(fill ? asn_inner_fill(vtd, v, "
				"%s, 0) : (void)0,\n\t\t!%s(vtd, v, 0, 0))",
				inner, inner);
		}
		if(one) {
			both = test ? asn1c_strprintf("%s && %s", test, one)
				    : one;
			if(test) { free(test); free(one); }
			test = both;
		}
		if(named) return test;	/* it checks the rest */
		from = e;
		e = e->expr_type == A1TC_REFERENCE && !e->rhs_pspecs
			? oc_referred(oc->arg, e) : NULL;
	}
	if(e != term)
		oc->unchecked = "another constructed or ENUMERATED type, or "
			"one with a constraint";
	return test;
}

/*
 * The constraints which the type "u" of a row adds to "v", a type written
 * again with the same components, which asn1c_same_type() has told (X.682
 * 10.6 a: a value of the row's type has to satisfy them).  They are
 * those of a further inner subtype of v, which reads the components by name,
 * so the C types of the two definitions do not matter.  Returns 0 with *out,
 * NULL where nothing is added, and -1 where it cannot be told.
 */
static int
oc_row_added(struct oc *oc, asn1p_expr_t *u, asn1p_expr_t *v, int depth,
	     asn1p_constraint_t **out) {
	asn1p_expr_t *tu = term_of(oc->arg, u);
	asn1p_expr_t *tv = term_of(oc->arg, v);
	asn1p_constraint_t *all, *comps = NULL;
	asn1p_expr_t *e, *mu, *mv;
	int i;

	*out = NULL;
	if(depth > 16 || !tu || !tv || tu->expr_type != tv->expr_type
	   || asn1c_is_open_value(oc->arg, tu)
	   || tu->expr_type == ASN_CONSTR_OPEN_TYPE
	   || (tu->expr_type == ASN_BASIC_ENUMERATED
	       && !oc_same_enumeration(oc, tu, tv)))
		return -1;
	all = asn1p_constraint_new(u->_lineno, u->module);
	if(!all) return -1;
	all->type = ACT_CA_SET;
	for(i = 0, e = u; i < 100 && e; i++) {
		asn1p_constraint_t *c = e->combined_constraints
			? e->combined_constraints : e->constraints;
		if(e->rhs_pspecs) goto unknown;
		if(c && !oc_definition_extensible(c))
			asn1p_constraint_insert(all, asn1p_constraint_clone(c));
		e = e->expr_type == A1TC_REFERENCE ? oc_referred(oc->arg, e)
						   : NULL;
	}
	if(tu != tv && (tu->expr_type & ASN_CONSTR_MASK)) {
		int list = is_list_type(tu->expr_type);
		comps = asn1p_constraint_new(u->_lineno, u->module);
		if(!comps) goto unknown;
		comps->type = list ? ACT_CT_WCOMP : ACT_CT_WCOMPS;
		if(!list) {
			asn1p_constraint_t *ext =
				asn1p_constraint_new(u->_lineno, u->module);
			if(!ext) goto unknown;
			ext->type = ACT_EL_EXT;
			asn1p_constraint_insert(comps, ext);
		}
		mu = TQ_FIRST(&tu->members);
		mv = TQ_FIRST(&tv->members);
		for(;;) {
			asn1p_constraint_t *one, *named;
			asn1p_ref_t *ref;
			while(mu && mu->expr_type == A1TC_EXTENSIBLE)
				mu = TQ_NEXT(mu, next);
			while(mv && mv->expr_type == A1TC_EXTENSIBLE)
				mv = TQ_NEXT(mv, next);
			if(!mu || !mv) break;
			/* (a SET or CHOICE may be written in another order) */
			if(!list && (!mu->Identifier || !mv->Identifier
				     || strcmp(mu->Identifier, mv->Identifier)))
				goto unknown;
			if(oc_row_added(oc, mu, mv, depth + 1, &one))
				goto unknown;
			if(one && list) {
				asn1p_constraint_insert(comps, one);
			} else if(one) {
				named = asn1p_constraint_new(mu->_lineno, mu->module);
				ref = asn1p_ref_new(mu->_lineno, mu->module);
				if(!named || !ref
				   || asn1p_ref_add_component(ref, mu->Identifier,
							      RLT_lowercase))
					goto unknown;
				named->type = ACT_EL_VALUE;
				named->value = asn1p_value_fromref(ref, 0);
				asn1p_constraint_insert(named, one);
				asn1p_constraint_insert(comps, named);
			}
			mu = TQ_NEXT(mu, next);
			mv = TQ_NEXT(mv, next);
		}
		if(mu || mv) goto unknown;
		if(comps->el_count > (list ? 0 : 1))
			asn1p_constraint_insert(all, comps);
		else
			asn1p_constraint_free(comps);
		comps = NULL;
	}
	if(all->el_count)
		*out = all;
	else
		asn1p_constraint_free(all);
	return 0;
unknown:
	asn1p_constraint_free(comps);
	asn1p_constraint_free(all);
	return -1;
}

/*
 * The test of "v", a value of the type "alt", against the type of another row
 * which is not its definition: what that type adds.  NULL when nothing, or
 * when it cannot be told (oc->unchecked then says why).
 */
static char *
oc_written_again_test(struct oc *oc, asn1p_expr_t *type, asn1p_expr_t *term,
		      asn1p_expr_t *aterm) {
	arg_t tmp = *oc->arg;
	asn1p_constraint_t *added;
	asn1p_expr_t *copy;
	const char *inner;
	char check[64];

	if(term->expr_type == ASN_BASIC_ENUMERATED) {
		/* every value is one of an extensible type, else one of its
		 * items; an item is known by its name and number */
		const asn1p_expr_t *m, *n;
		char *test = NULL, *one;
		if((oc->arg->flags & A1C_USE_WIDE_TYPES) || type != term
		   || term->constraints || aterm->expr_type != term->expr_type)
			goto unknown;
		TQ_FOR(m, &(term->members), next) {
			if(m->expr_type == A1TC_EXTENSIBLE) continue;
			TQ_FOR(n, &(aterm->members), next) {
				if(n->expr_type == A1TC_EXTENSIBLE) continue;
				if(!m->Identifier || !n->Identifier || !m->value
				   || !n->value || m->value->type != ATV_INTEGER
				   || n->value->type != ATV_INTEGER
				   || (!strcmp(m->Identifier, n->Identifier)
				       != (m->value->value.v_integer
					   == n->value->value.v_integer)))
					goto unknown;
			}
		}
		if(oc_enum_extensible(term)) return NULL;
		TQ_FOR(m, &(term->members), next) {
			one = asn1c_strprintf("%s%s*(const asn_int_t *)v == %s",
				test ? test : "", test ? " || " : "",
				asn1p_itoa(m->value->value.v_integer));
			free(test);
			test = one;
		}
		one = test ? asn1c_strprintf("(%s)", test) : NULL;
		free(test);
		return one;
	unknown:
		free(test);
		goto cannot;
	}
	if(oc_row_added(oc, type, aterm, 0, &added)) goto cannot;
	if(!added) return NULL;
	copy = malloc(sizeof(*copy));
	if(!copy) goto cannot;
	*copy = *aterm;
	copy->constraints = copy->combined_constraints = added;
	tmp.expr = copy;
	snprintf(check, sizeof(check), "asn_contained_%d", inner_counter++);
	asn1c_emit_value_check(&tmp, copy, added, check);
	inner = asn1c_inner_emit(&tmp, copy, check);
	if(!inner) inner = check;
	return asn1c_strprintf("(fill ? asn_inner_fill(vtd, v, %s, 0) "
		": (void)0,\n\t\t!%s(vtd, v, 0, 0))", inner, inner);
cannot:
	oc->unchecked = "another constructed or ENUMERATED type, or "
		"one with a constraint";
	return NULL;
}

/*
 * oc_type() where the type of the value is known: a value of the type of the
 * row is a value of `type` (and is the value `value`) or not.  Tags and the
 * constraints of the row do not change what the values are.  "0" where no
 * value of the row type is one, NULL where every one passes or it cannot be
 * told (then oc->unchecked says so).
 */
static char *
oc_alt_type(struct oc *oc, asn1p_expr_t *type, asn1p_expr_t *term,
	    const asn1p_value_t *value, const asn1p_module_t *writer) {
	asn1p_expr_t *aterm = term_of(oc->arg, oc->alt);
	asn1p_expr_t *e = type;
	char *a = NULL, *b = NULL, *both;
	int i;

	if(!aterm || asn1c_is_open_value(oc->arg, aterm)
	   || aterm->expr_type == ASN_CONSTR_OPEN_TYPE) {
		oc->unchecked = "the type of a row is an open type";
		return NULL;
	}
	/*
	 * Tags do not tell values apart: the time types are all TIME, the
	 * character strings, GeneralizedTime, UTCTime (and ObjectDescriptor,
	 * X.680 48.3) have their characters in common.
	 */
	if(term->expr_type != aterm->expr_type) {
		asn1p_expr_type_e t = term->expr_type, r = aterm->expr_type;

		/* INSTANCE OF is a SEQUENCE (X.681 C.7) */
		if((t == A1TC_INSTANCE && (r == ASN_CONSTR_SEQUENCE))
		   || (r == A1TC_INSTANCE && (t == ASN_CONSTR_SEQUENCE))) {
			oc->unchecked = "another constructed type";
			return NULL;
		}
		if(!(oc_is_time(t) && oc_is_time(r))
		   && !(((t & ASN_STRING_MASK) || oc_is_clock(t))
			&& ((r & ASN_STRING_MASK) || oc_is_clock(r))))
			return strdup("0");
		/* which time values or character strings are of the other
		 * useful type is not checked */
		if(oc_is_time(t) || oc_is_clock(t) || oc_is_clock(r)) {
			if(value || oc_constrained(oc, type)
			   || !(t == ASN_BASIC_TIME
				|| (oc_is_clock(r) && !oc_is_clock(t))))
				oc->unchecked = "another time type, or one "
					"with a constraint";
			return NULL;
		}
	}
	/* the constraints of the type and of those it is defined from */
	for(i = 0; i < 100 && e; i++) {
		const asn1p_constraint_t *c = e->combined_constraints
			? e->combined_constraints : e->constraints;
		if(c && !oc_extensible(c)
		   && !((term->expr_type & ASN_CONSTR_MASK)
			|| term->expr_type == ASN_BASIC_ENUMERATED)) {
			char *one = oc_alt_check(oc, c);
			both = a ? asn1c_strprintf("%s && %s", a, one) : one;
			if(a) { free(a); free(one); }
			a = both;
		}
		e = e->expr_type == A1TC_REFERENCE && !e->rhs_pspecs
			? oc_referred(oc->arg, e) : NULL;
	}
	if((term->expr_type & ASN_CONSTR_MASK)
	   || term->expr_type == ASN_BASIC_ENUMERATED) {
		/* one definition: its values, and what constraints add */
		if(term == aterm && !value)
			return oc_definition_test(oc, type, term);
		/* written again: the values map (C.4.1, C.4.3), and those of
		 * the row are what its own constraints allow (X.682 10.6 a) */
		if(!value && oc_same_enumeration(oc, term, aterm))
			return oc_definition_test(oc, type, NULL);
		if(!value)
			return oc_written_again_test(oc, type, term, aterm);
		oc->unchecked = "another constructed or ENUMERATED type, or "
			"one with a constraint";
		return NULL;
	}
	if(value) {
		asn1p_constraint_t *one = asn1p_constraint_new(
			oc->alt->_lineno, oc->alt->module);
		if(one) {
			one->type = ACT_EL_VALUE;
			one->value = asn1p_value_clone(
				(asn1p_value_t *)(uintptr_t)value);
			one->module = (asn1p_module_t *)(uintptr_t)writer;
			b = oc_alt_check(oc, one);
		}
	}
	if(!b) {
		if(!a) return NULL;
		both = asn1c_strprintf("(%s)", a);
		free(a);
		return both;
	}
	if(!a) return b;
	both = asn1c_strprintf("(%s && %s)", a, b);
	free(a);
	free(b);
	return both;
}

/*
 * The test of the value against the type `type`, and against the value
 * `value` of it; NULL if every value passes.
 */
static char *
oc_type(struct oc *oc, asn1p_expr_t *type, const asn1p_value_t *value,
	const asn1p_module_t *writer) {
	arg_t tmp = *oc->arg;
	asn1p_constraint_t *written;
	const asn1p_expr_t *seen[512];
	asn1p_expr_t *term, *e = type;
	char check[64] = "0";
	char *name, *text = NULL, *literal = NULL, *r;
	int nseen = 0, later = 0, named, check_skip;
	int i;
	arg_t *arg = oc->arg;	/* of OUT() */

	for(i = 0; i < 100 && e && e->expr_type == A1TC_REFERENCE
		   && !e->rhs_pspecs && !e->combined_constraints
		   && e->tag.tag_class == TC_NOCLASS; i++)
		e = oc_referred(oc->arg, e);
	/* another name of INTEGER: every INTEGER, also beyond a long */
	if(e && e->expr_type == ASN_BASIC_INTEGER && !e->combined_constraints
	   && e->tag.tag_class == TC_NOCLASS)
		type = e;
	term = term_of(oc->arg, type);
	if(!term || type->rhs_pspecs) {
		oc->unchecked = "a parameterized type";
		return NULL;
	}
	if(asn1c_is_open_value(oc->arg, term))
		return value ? NULL : oc_expr(oc, term->combined_constraints);
	if(oc->alt) return oc_alt_type(oc, type, term, value, writer);
	named = type->expr_type == A1TC_REFERENCE;
	/* (a tag written here is not in the descriptor of the built-in) */
	if(!named && ((term->expr_type & ASN_CONSTR_MASK)
		      || term->expr_type == ASN_BASIC_ENUMERATED
		      || type->tag.tag_class != TC_NOCLASS)) {
		oc->unchecked = "a type written in the constraint";
		return NULL;
	}
	if(oc_holds_open(oc->arg, type, seen, &nseen, &later)) {
		oc->unchecked = "the type holds an open type";
		return NULL;
	}
	/* the types of the skeletons which hold any value of the built-in */
	if(!named) tmp.flags |= A1C_USE_WIDE_TYPES;
	tmp.expr = type;
	/* a range whose values a long of the check may not hold */
	if(!named && term->expr_type == ASN_BASIC_INTEGER && type->constraints
	   && asn1c_type_fits_long(&tmp, type) == FL_FITS_UNSIGN) {
		oc->unchecked = "an unsigned range written in the constraint";
		return NULL;
	}
	if(value) {
		const char *why = NULL;
		text = asn1c_single_value_xer(&tmp, value,
			(asn1p_module_t *)(uintptr_t)writer, &why);
		if(text) literal = oc_literal(text);
		free(text);
		if(!literal) {
			oc->unchecked = why ? why : "out of memory";
			return NULL;
		}
	}
	/* "Range (1..3)": the further constraint is not pulled up */
	written = type->combined_constraints ? type->combined_constraints
					     : type->constraints;
	check_skip = !named && oc_extensible(written);
	name = e_dup(check_skip && term->expr_type == ASN_BASIC_INTEGER
		     ? "INTEGER" : asn1c_type_name(&tmp, type, TNF_SAFE));
	if(!named) {
		if(check_skip && term->expr_type == ASN_BASIC_INTEGER)
			GEN_INCLUDE_STD("INTEGER");
		else
			GEN_INCLUDE(asn1c_type_name(&tmp, type, TNF_INCLUDE));
	}
	OUT("extern asn_TYPE_descriptor_t asn_DEF_%s;\n", name);
	/* an extensible constraint written here has no value to refuse */
	if(!check_skip && type->constraints) {
		if(named) {
			const char *inc = asn1c_type_name(&tmp, type,
							  TNF_INCLUDE);
			GEN_INCLUDE(inc);
		}
		snprintf(check, sizeof(check), "asn_contained_%d",
			 inner_counter++);
		asn1c_emit_value_check(&tmp, type, written, check);
	}
	r = asn1c_strprintf("OPEN_TYPE_value_is(sptr, &asn_DEF_%s, %s, "
		"%s, %s%s%s, %d)", name, check, literal ? literal : "0",
		literal ? "sizeof(" : "0", literal ? literal : "",
		literal ? ") - 1" : "", later);
	oc->checks++;
	free(name);
	free(literal);
	return r;
}

static char *
oc_expr(struct oc *oc, const asn1p_constraint_t *ct) {
	char *r = NULL, *part;
	int any = 0;
	unsigned int i;

	if(!ct) return NULL;
	switch(ct->type) {
	case ACT_EL_TYPE:
		if(ct->containedSubtype && ct->containedSubtype->type == ATV_TYPE)
			return oc_type(oc, ct->containedSubtype->value.v_type,
				       NULL, ct->module);
		oc->unchecked = "a set of values named in it";
		return NULL;
	case ACT_EL_VALUE:
		if(ct->value && ct->value->type == ATV_OPEN_TYPE)
			return oc_type(oc,
				ct->value->value.open_type.type->value.v_type,
				ct->value->value.open_type.value, ct->module);
		oc->unchecked = "a value not written as Type : value";
		return NULL;
	case ACT_CA_SET:
	case ACT_CA_INT:
	case ACT_CA_UNI:
	case ACT_CA_CSV:
		for(i = 0; i < ct->el_count; i++)
			if(ct->elements[i]->type == ACT_EL_EXT) {
				/* values of a later version are not known */
				if(oc_written(ct))
					oc->unchecked = "an extensible constraint";
				return NULL;
			}
		if(ct->type == ACT_CA_UNI || ct->type == ACT_CA_CSV) any = 1;
		for(i = 0; i < ct->el_count; i++) {
			part = oc_expr(oc, ct->elements[i]);
			if(!part) {
				if(!any) continue;
				free(r);	/* a part which admits all */
				return NULL;
			}
			if(!r) {
				r = part;
			} else {
				char *both = asn1c_strprintf("(%s\n\t%s %s)",
					r, any ? "||" : "&&", part);
				free(r);
				free(part);
				r = both;
			}
		}
		return r;
	case ACT_CA_EXC:
	case ACT_CA_AEX:
		if(oc_written(ct)) oc->unchecked = "EXCEPT";
		return NULL;
	default:
		return NULL;
	}
}

/* One warning for each component and reason */
static void
oc_warn(arg_t *arg, const asn1p_expr_t *expr, const char *what) {
	static struct warned {
		const asn1p_module_t *mod;
		int line;
		const char *name;
		const char *what;
		struct warned *next;
	} *list;
	struct warned *w;
	const char *name = expr->Identifier ? expr->Identifier : "A component";

	for(w = list; w; w = w->next)
		if(w->mod == expr->module && w->line == expr->_lineno
		   && !strcmp(w->name, name) && !strcmp(w->what, what))
			return;
	w = malloc(sizeof(*w));
	if(!w) return;
	w->mod = expr->module;
	w->line = expr->_lineno;
	w->name = strdup(name);
	w->what = strdup(what);
	w->next = list;
	list = w;
	WARNING("%s at line %d: %s", name, expr->_lineno, what);
}

/* Does the constraint list values of the open type (X.681 14.6)? */
static int
oc_has_open_value(const asn1p_constraint_t *ct) {
	unsigned int i;

	if(!ct) return 0;
	if(ct->value && ct->value->type == ATV_OPEN_TYPE) return 1;
	for(i = 0; i < ct->el_count; i++)
		if(oc_has_open_value(ct->elements[i])) return 1;
	return 0;
}

/*
 * The type constraint of an open type beside a component relation (X.680
 * 51.6.2, X.682 10.7): the row which the id selects gives the type, so what
 * is a value of the constraint is told from the alternative of the CHOICE.
 * Writes the functions the test calls and returns the cases of a switch on
 * the alternative which set "ok"; NULL if nothing is checked.
 */
char *
asn1c_relation_type_cases(arg_t *arg, asn1p_expr_t *expr,
		const asn1p_ioc_table_t *ioct, size_t column) {
	abuf *cases = abuf_new();
	const char *unchecked = NULL;
	size_t row, prev, alternatives = 0, refused = 0;
	char *result = NULL;

	if(oc_has_open_value(expr->combined_constraints)) {
		abuf_free(cases);
		oc_warn(arg, expr, "the type constraint of an open type with "
			"a component relation is not checked (X.680 51.6)");
		return NULL;
	}
	for(row = 0; row < ioct->rows; row++) {
		asn1p_expr_t *type = ioct->row[row]->column[column].value;
		struct oc oc = { arg, expr, NULL, 0, type };
		char *test;

		if(!type) continue;
		for(prev = 0; prev < row; prev++) {
			asn1p_expr_t *p = ioct->row[prev]->column[column].value;
			if(p && asn1c_open_type_same(arg->asn, p, type)) break;
		}
		if(prev < row) continue;	/* one alternative */
		alternatives++;
		test = oc_expr(&oc, expr->combined_constraints);
		if(oc.unchecked) unchecked = oc.unchecked;
		if(!test) continue;
		if(!strcmp(test, "0")) refused++;
		abuf_printf(cases, "\tcase %zu: ok = %s; break;\n",
			alternatives, test);
		free(test);
	}
	if(unchecked) {
		char what[256];
		snprintf(what, sizeof(what), "a part of the type constraint "
			 "is not checked (X.680 51.6): %s", unchecked);
		oc_warn(arg, expr, what);
	}
	if(alternatives && refused == alternatives)
		oc_warn(arg, expr, "no type of the object set is a type of "
			"the type constraint (X.680 51.6)");
	if(cases->length) result = strdup(cases->buffer);
	abuf_free(cases);
	return result;
}

/*
 * The test whether "v", a value of the row type `alt`, is a value of `type`,
 * the type of another row, its constraints included (X.682 10.20); NULL when
 * every value is one, or when that cannot be told (*unchecked then says why).
 * Writes the functions the test calls; the caller frees it.
 */
char *
asn1c_row_type_test(arg_t *arg, asn1p_expr_t *expr, asn1p_expr_t *alt,
		asn1p_expr_t *type, const char **unchecked) {
	struct oc oc = { arg, expr, NULL, 0, alt };
	char *test = oc_type(&oc, type, NULL, type->module);

	*unchecked = oc.unchecked;
	/* the types agree (table_types_agree()), but oc_type() cannot tell */
	if(test && !strcmp(test, "0")) {
		*unchecked = "another type";
		free(test);
		return NULL;
	}
	return test;
}

/*
 * The test of the type constraint of the open type `expr`, with the functions
 * it calls written to the output: the caller frees it, NULL if nothing is
 * checked.
 */
char *
asn1c_contained_test(arg_t *arg, asn1p_expr_t *expr) {
	struct oc oc = { arg, expr, NULL, 0 };
	char *test;
	int raw;

	if(!asn1c_has_contained(arg, expr)) return NULL;
	raw = asn1c_is_open_value_type(arg, expr);
	if(!raw) {
		/* beside a component relation: asn1c_relation_type_cases() */
		return NULL;
	}
	test = oc_expr(&oc, expr->combined_constraints);
	if(oc.unchecked) {
		char what[256];
		snprintf(what, sizeof(what), "a part of the type constraint "
			 "is not checked (X.680 51.6): %s", oc.unchecked);
		oc_warn(arg, expr, what);
	}
	if(test && (arg->flags & (A1C_GEN_PER | A1C_GEN_OER)))
		oc_warn(arg, expr, "the type constraint is not checked for "
			"values received in PER or OER "
			"(X.691 11.2.1, X.681 14.8)");
	if(test) GEN_INCLUDE_STD("OPEN_TYPE_raw");
	return test;
}
