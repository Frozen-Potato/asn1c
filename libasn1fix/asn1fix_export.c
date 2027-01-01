#include "asn1fix_internal.h"
#include "asn1fix_export.h"

extern arg_t a1f_replace_me_with_proper_interface_arg;

static asn1p_t *asn1f_ssn_asn_;

static void
_add_standard_namespaces(asn1_namespace_t *ns) {
    asn1p_oid_t *uioc_oid;
    asn1p_oid_arc_t arcs[] = {{1, "iso"},           {3, "org"},
                              {6, "dod"},           {1, "internet"},
                              {4, "private"},       {1, "enterprise"},
                              {9363, "spelio"},     {1, "software"},
                              {5, "asn1c"},         {3, "standard-modules"},
                              {0, "auto-imported"}, {1, 0}};

    uioc_oid = asn1p_oid_construct(arcs, sizeof(arcs) / sizeof(arcs[0]));

    asn1p_module_t *module = asn1f_lookup_module_ex(
        asn1f_ssn_asn_, "ASN1C-UsefulInformationObjectClasses", uioc_oid);
    asn1p_oid_free(uioc_oid);

    if(module) {
        asn1_namespace_add_module(ns, module, 0);
    }
}

void
asn1f_use_standard_namespaces(asn1p_t *asn) {
    asn1f_ssn_asn_ = asn;
    asn1_namespace_add_standard_namespaces_callback(_add_standard_namespaces);
}

asn1p_module_t *
asn1f_lookup_module_ex(asn1p_t *asn, const char *module_name,
                       const asn1p_oid_t *oid) {
    arg_t arg;

    memset(&arg, 0, sizeof(arg));

    arg.asn = asn;
    arg.eh = a1f_replace_me_with_proper_interface_arg.eh;
    arg.debug = a1f_replace_me_with_proper_interface_arg.debug;
    return asn1f_lookup_module(&arg, module_name, oid);
}

/*
 * A reference is read with the names of the module it is written in
 * (X.680 9.1). A caller that walks the types of one module can reach a type
 * that another module writes (an object's type, an imported type's member):
 * its namespace gives way to that module's. Returns the namespace to free,
 * or NULL when `ns` is the one to use.
 */
static asn1_namespace_t *
other_module_namespace(const asn1_namespace_t *ns, const asn1p_expr_t *expr) {
    asn1p_module_t *mod = expr->module;
    if(!ns || !ns->elements_count || !mod) return NULL;
    /* The names that parameterization gives to actual parameters are
     * numbered in each module: such a name means the actual of the module
     * of its reference, which is where the actual is written (X.683 9.8) */
    if(expr->reference && expr->reference->comp_count
       && expr->reference->module) {
        const char *name = expr->reference->components[0].name;
        if(strncmp(name, "Actual-", 7) == 0
           || strncmp(name, "TaggedActual-", 13) == 0)
            mod = expr->reference->module;
    }
    /* Only a namespace of modules alone: not one that binds parameters */
    for(size_t i = 0; i < ns->elements_count; i++) {
        if(ns->elements[i].selector != NAM_SPACE) return NULL;
    }
    /* the module of the namespace comes after the standard ones */
    if(ns->elements[ns->elements_count - 1].u.space.module == mod)
        return NULL;
    return asn1_namespace_new_from_module(mod, 1);
}

asn1p_expr_t *
asn1f_lookup_symbol_ex(asn1p_t *asn, asn1_namespace_t *ns, asn1p_expr_t *expr,
                       const asn1p_ref_t *ref) {
    arg_t arg;
    asn1_namespace_t *own;
    asn1p_expr_t *found;

    memset(&arg, 0, sizeof(arg));

    arg.asn = asn;
    arg.ns = ns;
    arg.mod = expr->module;
    arg.expr = expr;
    arg.eh = a1f_replace_me_with_proper_interface_arg.eh;
    arg.debug = a1f_replace_me_with_proper_interface_arg.debug;

    own = other_module_namespace(ns, expr);
    if(own) arg.ns = own;
    found = asn1f_lookup_symbol(&arg, expr->rhs_pspecs, ref);
    if(own) asn1_namespace_free(own);
    return found;
}

asn1p_expr_t *
asn1f_path_set_ex(asn1p_t *asn, asn1p_expr_t *set, const asn1p_ref_t *ref,
		const char **names, size_t count) {
	arg_t arg;
	asn1p_expr_t *res;

	memset(&arg, 0, sizeof(arg));
	arg.asn = asn;
	arg.mod = set->module;
	arg.expr = set;
	arg.eh = a1f_replace_me_with_proper_interface_arg.eh;
	arg.debug = a1f_replace_me_with_proper_interface_arg.debug;
	arg.ns = asn1_namespace_new_from_module(set->module, 1);
	if(!arg.ns) return NULL;
	res = asn1f_path_set(&arg, set, ref, names, count);
	asn1_namespace_free(arg.ns);
	return res;
}

asn1p_expr_t *
asn1f_class_access_ex(asn1p_t *asn,
		asn1p_module_t *mod,
		asn1_namespace_t *ns,
		asn1p_expr_t *expr,
		asn1p_expr_t *rhs_pspecs,
		const asn1p_ref_t *ref) {
	arg_t arg;

	memset(&arg, 0, sizeof(arg));

	arg.asn = asn;
	arg.mod = mod;
	arg.ns = ns;
	arg.expr = expr;
	arg.eh = a1f_replace_me_with_proper_interface_arg.eh;
	arg.debug = a1f_replace_me_with_proper_interface_arg.debug;

    return asn1f_class_access(&arg, rhs_pspecs, ref);
}

asn1p_expr_t *
asn1f_find_terminal_type_ex(asn1p_t *asn, asn1_namespace_t *ns,
                            asn1p_expr_t *expr) {
    arg_t arg;
    asn1_namespace_t *own;
    asn1p_expr_t *found;

    memset(&arg, 0, sizeof(arg));

    arg.asn = asn;
    arg.ns = ns;
    arg.mod = expr->module;
    arg.expr = expr;
    arg.eh = a1f_replace_me_with_proper_interface_arg.eh;
    arg.debug = a1f_replace_me_with_proper_interface_arg.debug;

    own = other_module_namespace(ns, expr);
    if(own) arg.ns = own;
    found = asn1f_find_terminal_type(&arg, expr);
    if(own) asn1_namespace_free(own);
    return found;
}

asn1p_expr_t *
asn1f_find_ancestor_type_with_PER_constraint_ex(asn1p_t *asn, asn1p_expr_t *expr) {
	arg_t arg;

	memset(&arg, 0, sizeof(arg));

	arg.asn = asn;
	arg.mod = expr->module;
	arg.expr = expr;
	arg.eh = a1f_replace_me_with_proper_interface_arg.eh;
	arg.debug = a1f_replace_me_with_proper_interface_arg.debug;

	return asn1f_find_ancestor_type_with_PER_constraint(&arg, expr);
}

int
asn1f_ioc_values_same_ex(asn1p_t *asn, asn1p_module_t *mod,
        asn1p_expr_t *field, asn1p_expr_t *a, asn1p_expr_t *b) {
	arg_t arg;
	int same;

	memset(&arg, 0, sizeof(arg));

	arg.asn = asn;
	arg.mod = mod;
	arg.expr = field;
	arg.eh = a1f_replace_me_with_proper_interface_arg.eh;
	arg.debug = a1f_replace_me_with_proper_interface_arg.debug;

	arg.ns = asn1_namespace_new_from_module(mod, 1);
	if(!arg.ns) return 0;

	same = asn1f_unique_values_same(&arg, field, a, b);
	asn1_namespace_free(arg.ns);
	return same;
}

int
asn1f_fix_dereference_values_ex(asn1p_t *asn, asn1p_module_t *mod,
        asn1p_expr_t *expr) {
	arg_t arg;

	memset(&arg, 0, sizeof(arg));

	arg.asn = asn;
	arg.mod = mod;
	arg.expr = expr;
	arg.eh = a1f_replace_me_with_proper_interface_arg.eh;
	arg.debug = a1f_replace_me_with_proper_interface_arg.debug;

	return asn1f_fix_dereference_values(&arg);
}


/*
 * The types of the modules in skeletons/standard-modules (the defined time
 * types of X.680 Annex B) are visible and generated only when a module of the
 * user imports them: is `expr` of the standard module `mod` a type that no
 * module of the user imports?  The information object classes there are
 * always visible.
 */
int
asn1f_standard_type_unused(asn1p_t *asn, asn1p_module_t *mod,
                           const asn1p_expr_t *expr) {
	asn1p_module_t *user;
	asn1p_xports_t *xp;
	asn1p_expr_t *imported;

	if(!(mod->_tags & MT_STANDARD_MODULE)) return 0;
	if(expr->meta_type != AMT_TYPE && expr->meta_type != AMT_TYPEREF)
		return 0;
	TQ_FOR(user, &(asn->modules), mod_next) {
		if(user->_tags & MT_STANDARD_MODULE) continue;
		TQ_FOR(xp, &(user->imports), xp_next) {
			if(xp->identifier.oid && mod->module_oid) {
				if(asn1p_oid_compare(xp->identifier.oid, mod->module_oid))
					continue;
			} else if(strcmp(xp->fromModuleName, mod->ModuleName)) {
				continue;
			}
			TQ_FOR(imported, &(xp->xp_members), next) {
				if(imported->Identifier && expr->Identifier
				   && !strcmp(imported->Identifier, expr->Identifier))
					return 0;
			}
		}
	}
	return 1;
}

/*
 * Mark the types of the standard modules that no module of the user imports
 * (TM_STD_UNUSED): the compilers neither generate nor check them.
 */
void
asn1f_mark_unused_standard_types(asn1p_t *asn) {
	asn1p_module_t *mod;
	asn1p_expr_t *expr;

	TQ_FOR(mod, &(asn->modules), mod_next) {
		TQ_FOR(expr, &(mod->members), next) {
			if(asn1f_standard_type_unused(asn, mod, expr))
				expr->_mark |= TM_STD_UNUSED;
		}
	}
}
