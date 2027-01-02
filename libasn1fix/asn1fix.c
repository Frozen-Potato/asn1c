#include "asn1fix_internal.h"
#include <ctype.h>
#include "asn1fix_objfield.h"
#include "asn1fix.h"
#include <asn1print.h>
#include <asn1_buffer.h>
#include <limits.h>

static int check_class_name(arg_t *arg);
static int check_instance_of_class(arg_t *arg);
static int check_value_set_marker_first(arg_t *arg);

/* Print everything to stderr */
static void _default_error_logger(int _severity, const char *fmt, ...);

/*
 * Internal check functions.
 */
static int asn1f_fix_module__phase_1(arg_t *arg);
static int asn1f_fix_module__phase_2(arg_t *arg);
static int asn1f_fix_value_set_types(arg_t *arg);
static int compose_value_set(asn1p_expr_t *vs);
static int check_notation_as_written(arg_t *arg);
static int asn1f_fix_jer(arg_t *arg);
static int asn1f_check_jer_targets(arg_t *arg);
static int asn1f_has_jer(asn1p_t *asn);
static void asn1f_mark_instance_name_clashes(asn1p_t *asn);
static int asn1f_fix_simple(arg_t *arg);	/* For INTEGER/ENUMERATED */
static int asn1f_fix_constructed(arg_t *arg);	/* For SEQUENCE/SET/CHOICE */
static int asn1f_resolve_constraints(arg_t *arg); /* For subtype constraints */
static int asn1f_check_constraints(arg_t *arg);	/* For subtype constraints */
static int asn1f_check_contents_inline_types(arg_t *arg);
static int asn1f_check_param_governors(arg_t *arg);
static int asn1f_check_duplicate(arg_t *arg);
static int asn1f_apply_unique_index(arg_t *arg);
static int phase_1_1(arg_t *arg, int first_name);
static int asn1f_fix_late_specializations(arg_t *arg, int with_phase_2);
static void asn1f_clear_spec_marks(asn1p_t *asn);

/*
 * Marks on the root of a specialization (the clone of a parameterized type
 * made for one set of actual parameters), private to asn1f_process():
 * set when phase I (phase_1_1) and phase II (unique indexes) have processed
 * it. A specialization made after that phase passed its parameterized type
 * (first used from another module, or from a type defined after it) gets
 * the phase late, from asn1f_fix_late_specializations().
 */
#define    A1F_SPEC_PHASE1    (1u << 14)
#define    A1F_SPEC_PHASE2    (1u << 15)
#define    A1F_IS_SPEC_ROOT(e)    ((e)->spec_index >= 0)
/* An assignment made of an actual parameter (name_binding()) */
#define    is_made_actual(e)    (((e)->_mark & TM_MADE_ACTUAL) != 0)

static int a1f_unique_index;

arg_t a1f_replace_me_with_proper_interface_arg;

/*
 * Expand the ParameterizedValue of arg->expr without a message: what fails
 * here is reported by the phases, as if it had not been tried.  So the marks
 * which say "already reported" are put back.
 */
static void
_asn1f_expand_quietly(arg_t *arg) {
    error_logger_f eh = arg->eh;
    asn1p_expr_t *expr = arg->expr, *t;
    asn1p_expr_t *ps = expr->value->pspecs;
    const int mark = expr->_mark;
    const int psmark = ps->_mark;
    asn1p_module_t *m;
    int n = 0, i = 0;
    char *broken;

    TQ_FOR(m, &(arg->asn->modules), mod_next)
        TQ_FOR(t, &(m->members), next)
            if(t->lhs_params) n++;
    broken = calloc(n + 1, 1);
    if(!broken) return;
    TQ_FOR(m, &(arg->asn->modules), mod_next)
        TQ_FOR(t, &(m->members), next)
            if(t->lhs_params) broken[i++] = !!(t->_mark & TM_BROKEN);

    arg->eh = NULL;
    (void)asn1f_expand_value_instances(arg);
    arg->eh = eh;

    i = 0;
    TQ_FOR(m, &(arg->asn->modules), mod_next)
        TQ_FOR(t, &(m->members), next)
            if(t->lhs_params && !broken[i++]) t->_mark &= ~TM_BROKEN;
    if(!(mark & TM_BROKEN)) expr->_mark &= ~TM_BROKEN;
    /* the value which took the place of the reference has freed them */
    if(expr->value->pspecs == ps && !(psmark & TM_BROKEN))
        ps->_mark &= ~TM_BROKEN;
    free(broken);
}

/*
 * Scan every module defined here in search for inconsistences.
 */
/* Are the two names one in C or in Go, where "A-1" and "A1" meet? */
static int
same_output_name(const char *a, const char *b) {
	for(;;) {
		while(*a == '-' || *a == '_') a++;
		while(*b == '-' || *b == '_') b++;
		if(!*a || !*b) return !*a && !*b;
		if(tolower((unsigned char)*a++) != tolower((unsigned char)*b++))
			return 0;
	}
}

/*
 * A symbol imported by the name alone which two modules of that name define
 * (X.680 13.10, 13.12): no one can tell which is meant.
 */
static int
import_is_ambiguous(arg_t *arg, asn1p_module_t *mod,
		const asn1p_xports_t *xp) {
	asn1p_expr_t *symbol, *e;
	asn1p_module_t *other;

	TQ_FOR(symbol, &xp->xp_members, next) {
		int found = 0;
		TQ_FOR(other, &arg->asn->modules, mod_next) {
			if(strcmp(other->ModuleName, xp->fromModuleName))
				continue;
			TQ_FOR(e, &other->members, next) {
				if(!strcmp(e->Identifier, symbol->Identifier)) {
					found++;
					break;
				}
			}
		}
		if(found > 1) {
			arg->mod = mod;
			FATAL("Module %s imports %s from %s without an OBJECT "
				"IDENTIFIER, and two modules of that name "
				"define it (X.680 13.10, 13.12)",
				mod->ModuleName, symbol->Identifier,
				xp->fromModuleName);
			arg->mod = NULL;
			return 1;
		}
	}
	return 0;
}

/*
 * Two modules of one name and different OIDs (X.680 13.10, NOTE) need names
 * of their own in C and Go: the module name and all the arcs of the OID.  It
 * does not depend on which modules import them.  "_x" is added while another
 * module has that name already.
 */
struct shared_name {
	asn1p_module_t *mod;
	char *name;
	size_t room;
};

static int
shared_name_cmp(const void *a, const void *b) {
	const struct shared_name *x = a, *y = b;
	int r = strcmp(x->mod->ModuleName, y->mod->ModuleName);
	return r ? r : strcmp(x->name, y->name);
}

static int
name_shared_modules(arg_t *arg) {
	asn1p_module_t *mod, *other;
	struct shared_name *list = NULL;
	size_t count = 0, k;

	TQ_FOR(mod, &arg->asn->modules, mod_next) {
		struct shared_name *ns;
		int shared = 0;
		size_t size, used;
		char *name;
		int i;

		if(!mod->module_oid) continue;
		TQ_FOR(other, &arg->asn->modules, mod_next) {
			if(other != mod && other->module_oid
			   && !strcmp(other->ModuleName, mod->ModuleName)
			   && asn1p_oid_compare(other->module_oid,
						mod->module_oid))
				shared = 1;
		}
		if(!shared) continue;

		size = strlen(mod->ModuleName) + 1;
		for(i = 0; i < mod->module_oid->arcs_count; i++) {
			const asn1p_oid_arc_t *arc = &mod->module_oid->arcs[i];
			size += arc->name ? strlen(arc->name) + 1 : 0;
			size += 24;
		}
		name = malloc(size + 64);
		if(!name) return -1;
		used = sprintf(name, "%s", mod->ModuleName);
		for(i = 0; i < mod->module_oid->arcs_count; i++) {
			const asn1p_oid_arc_t *arc = &mod->module_oid->arcs[i];
			long long n = arc->number;
			/* the root arcs may be written by name (X.660) */
			if(n < 0 && i == 0)
				n = !strcmp(arc->name, "iso") ? 1
				    : !strncmp(arc->name, "joint-", 6) ? 2 : 0;
			if(n >= 0)
				used += sprintf(name + used, "_%lld", n);
			else
				used += sprintf(name + used, "_%s", arc->name);
		}
		ns = realloc(list, (count + 1) * sizeof(*list));
		if(!ns) return -1;
		list = ns;
		list[count].mod = mod;
		list[count].name = name;
		list[count].room = size + 64;
		count++;
	}

	/* the names must not depend on the order of the files */
	if(count) qsort(list, count, sizeof(*list), shared_name_cmp);
	for(k = 0; k < count; k++) {
		char *name = list[k].name;
		size_t used = strlen(name);

		while(used + 3 <= list[k].room) {
			TQ_FOR(other, &arg->asn->modules, mod_next) {
				if(same_output_name(other->ModuleName, name)
				   || (other->OutputName && same_output_name(
					other->OutputName, name)))
					break;
			}
			if(!other) break;
			strcpy(name + used, "_x");
			used += 2;
		}
		list[k].mod->OutputName = name;
	}
	free(list);

	/* (a name alone does not say which of them is meant) */
	TQ_FOR(mod, &arg->asn->modules, mod_next) {
		asn1p_xports_t *xp;
		TQ_FOR(xp, &mod->imports, xp_next) {
			if(xp->identifier.oid || xp->identifier.value) continue;
			TQ_FOR(other, &arg->asn->modules, mod_next) {
				if(strcmp(other->ModuleName, xp->fromModuleName))
					continue;
				if(!other->OutputName) continue;
				if(import_is_ambiguous(arg, mod, xp)) return -1;
				arg->mod = mod;
				WARNING("Module %s imports from %s without an "
					"OBJECT IDENTIFIER, and there are two "
					"modules of that name: the first one is "
					"meant (X.680 13.12)",
					mod->ModuleName, xp->fromModuleName);
				arg->mod = NULL;
				break;
			}
		}
	}

	return 0;
}

int
asn1f_process(asn1p_t *asn, enum asn1f_flags flags,
		error_logger_f error_logger) {
	arg_t arg;
	int fatals = 0;
	int warnings = 0;
	int ret;

	/*
	 * Check validity of arguments.
	 */
	if(asn == NULL) {
		errno = EINVAL;
		return -1;
	}

	/*
	 * If errors handler is not specified, default to internal one.
	 */
	if(error_logger == 0) {
		error_logger = _default_error_logger;
	}

	memset(&arg, 0, sizeof(arg));
	arg.asn = asn;
	arg.eh = error_logger;
	asn1f_forget_mismatches();
	asn1f_forget_unimported();

	if(flags & A1F_DEBUG) {
		arg.debug = arg.eh;
		arg.debug(-1, "Called %s() with flags %d", __func__, flags);
		flags &= ~A1F_DEBUG;
	}

	/* Allow SIZE() constraint for INTEGER and other types */
	if(flags & A1F_EXTENDED_SizeConstraint) {
		arg.flags |= A1F_EXTENDED_SizeConstraint;
		flags &= ~A1F_EXTENDED_SizeConstraint;
		if(arg.debug) {
			arg.debug(-1,
				"Extended SizeConstraint support enabled");
		}
	}
	a1f_replace_me_with_proper_interface_arg = arg;

	/*
	 * Check that we haven't missed an unknown flag.
	 */
	if(flags) {
		errno = EINVAL;
		return -1;
	}

    /* X.680 16.8: before anything reads the constraints of a value set */
    TQ_FOR(arg.mod, &asn->modules, mod_next) {
        asn1p_expr_t *expr;
        TQ_FOR(expr, &arg.mod->members, next) {
            if(compose_value_set(expr)) return -1;
        }
    }

	/* before anything is copied: one warning for each place written */
	if(check_notation_as_written(&arg)) warnings++;

	if(name_shared_modules(&arg)) return -1;
	/* before any lookup in an IMPORTS clause */
	asn1f_resolve_imports(&arg);

	/* before any instance is made of a parameterized definition */
	if(asn1f_check_body_names(&arg)) fatals++;

	/* its lookups would tell of a missing module before its time */
	if(asn1f_all_modules_there(&arg)) {
		TQ_FOR(arg.mod, &asn->modules, mod_next) {
			asn1p_expr_t *expr;
			arg.ns = asn1_namespace_new_from_module(arg.mod, 0);
			TQ_FOR(expr, &arg.mod->members, next) {
				arg.expr = expr;
				if(asn1f_recurse_expr(&arg,
						asn1f_check_table_type))
					fatals++;
			}
			asn1_namespace_free(arg.ns);
			arg.ns = NULL;
		}
	}

	/* "[n]" is "[7]" from here on (X.680 31.2.1) */
	ret = 0;
	TQ_FOR(arg.mod, &asn->modules, mod_next) {
		asn1p_expr_t *expr;
		arg.ns = asn1_namespace_new_from_module(arg.mod, 0);
		TQ_FOR(expr, &arg.mod->members, next) {
			arg.expr = expr;
			if(asn1f_resolve_tag_numbers(&arg, expr)) ret = -1;
		}
		asn1_namespace_free(arg.ns);
		arg.ns = NULL;
	}
	if(ret) {
		memset(&a1f_replace_me_with_proper_interface_arg, 0,
		       sizeof(arg_t));
		return -1;
	}

    TQ_FOR(arg.mod, &asn->modules, mod_next) {
        arg.ns = asn1_namespace_new_from_module(arg.mod, 0);
        ret = asn1f_resolve_parameterized_sets(&arg);
        if(ret >= 0) ret = asn1f_resolve_class_field_types(&arg);
        asn1_namespace_free(arg.ns);
        arg.ns = NULL;
        if(ret < 0) {
            memset(&a1f_replace_me_with_proper_interface_arg, 0, sizeof(arg_t));
            return -1;
        }
    }

    /* "obj.&Type" of the types of all modules, before one of them looks
     * at another's; those of specializations follow in phase_1_1(). */
    TQ_FOR(arg.mod, &asn->modules, mod_next) {
        asn1p_expr_t *expr;
        arg.ns = asn1_namespace_new_from_module(arg.mod, 0);
        ret = 0;
        TQ_FOR(expr, &arg.mod->members, next) {
            if(expr->lhs_params || expr->meta_type == AMT_OBJECTCLASS)
                continue;
            arg.expr = expr;
            if(asn1f_recurse_expr(&arg, asn1f_warn_object_set_type)
               || asn1f_recurse_expr(&arg, asn1f_fix_object_field_type))
                ret = -1;
            arg.expr = expr;
        }
        asn1_namespace_free(arg.ns);
        arg.ns = NULL;
        if(ret < 0) {
            memset(&a1f_replace_me_with_proper_interface_arg, 0, sizeof(arg_t));
            return -1;
        }
    }

    /* X.680 21.8: a number given for a type constrained to base 2 is the
     * base 2 value; said before the value is copied to its uses. */
    TQ_FOR(arg.mod, &asn->modules, mod_next) {
        asn1p_expr_t *expr;
        TQ_FOR(expr, &arg.mod->members, next) {
            if(expr->meta_type == AMT_VALUE && !expr->lhs_params)
                asn1f_mark_real_base2(&arg, arg.mod, expr->constraints,
                    expr->expr_type == A1TC_REFERENCE
                        ? expr->reference : NULL,
                    expr->value);
        }
    }

    /*
     * A value assignment which is a ParameterizedValue (X.683 9.2) may be
     * used by an earlier module, also in an object of it: it is put in
     * place before any module is processed.
     */
    TQ_FOR(arg.mod, &asn->modules, mod_next) {
        asn1p_expr_t *expr;
        arg.ns = asn1_namespace_new_from_module(arg.mod, 0);
        TQ_FOR(expr, &arg.mod->members, next) {
            if(expr->meta_type != AMT_VALUE || expr->lhs_params
               || !expr->value || expr->value->type != ATV_REFERENCED
               || !expr->value->pspecs)
                continue;
            arg.expr = expr;
            _asn1f_expand_quietly(&arg);
        }
        asn1_namespace_free(arg.ns);
        arg.ns = NULL;
    }

    /*
     * Process each module in the list.
     * PHASE I.
     */
    TQ_FOR(arg.mod, &(asn->modules), mod_next) {
        arg.ns = asn1_namespace_new_from_module(arg.mod, 0);
        ret = asn1f_fix_module__phase_1(&arg);
        /*
         * These lines are used for illustration purposes.
         * RET2RVAL() is used everywhere else.
         */
        if(ret == -1) fatals++;
        if(ret == 1) warnings++;
        asn1_namespace_free(arg.ns);
        arg.ns = 0;
    }
    /* Specializations first used from a later module. */
    if(asn1f_fix_late_specializations(&arg, 0) == -1) fatals++;
    /*
     * Check for tags distinctness, when the automatic tags of every module
     * are there: the type of an alternative may be of a later module.
     */
    TQ_FOR(arg.mod, &(asn->modules), mod_next) {
        asn1p_expr_t *expr;
        arg.ns = asn1_namespace_new_from_module(arg.mod, 0);
        TQ_FOR(expr, &(arg.mod->members), next) {
            arg.expr = expr;
            ret = asn1f_recurse_expr(&arg, asn1f_check_constr_tags_distinct);
            if(ret == -1) fatals++;
            if(ret == 1) warnings++;
        }
        asn1_namespace_free(arg.ns);
        arg.ns = 0;
    }
    if(asn1f_fix_value_set_types(&arg) == -1) fatals++;
    /* PHASE II. */
    TQ_FOR(arg.mod, &(asn->modules), mod_next) {
        arg.ns = asn1_namespace_new_from_module(arg.mod, 0);
        ret = asn1f_fix_module__phase_2(&arg);
        if(ret == -1) fatals++;
        if(ret == 1) warnings++;
        asn1_namespace_free(arg.ns);
        arg.ns = 0;
    }
    /* The name of an information object class has no lower-case letters. */
    TQ_FOR(arg.mod, &(asn->modules), mod_next) {
        asn1p_expr_t *expr;
        arg.ns = asn1_namespace_new_from_module(arg.mod, 0);
        TQ_FOR(expr, &arg.mod->members, next) {
            arg.expr = expr;
            if(check_class_name(&arg) == -1) fatals++;
            arg.expr = expr;
            if(asn1f_recurse_expr(&arg, check_instance_of_class) < 0)
                fatals++;
        }
        asn1_namespace_free(arg.ns);
        arg.ns = 0;
    }
    /* Specializations made during phase II (both phases). */
    ret = asn1f_fix_late_specializations(&arg, 1);
    if(ret == -1) fatals++;
    if(ret == 1) warnings++;
    if(!fatals && asn1f_has_jer(asn)) {
        TQ_FOR(arg.mod, &asn->modules, mod_next) {
            asn1p_expr_t *expr;
            arg.ns = asn1_namespace_new_from_module(arg.mod, 0);
            if(asn1f_check_jer_targets(&arg) < 0) fatals++;
            TQ_FOR(expr, &arg.mod->members, next) {
                arg.expr = expr;
                if(asn1f_recurse_expr(&arg, asn1f_fix_jer) < 0)
                    fatals++;
            }
            asn1_namespace_free(arg.ns);
            arg.ns = NULL;
        }
    }
    if(asn1f_report_unimported(&arg) == -1) fatals++;
    if(asn1f_tell_held_names(&arg, fatals)) fatals++;
    asn1f_strip_body_marks(asn);
    asn1f_clear_spec_marks(asn);
    asn1f_mark_instance_name_clashes(asn);

    memset(&a1f_replace_me_with_proper_interface_arg, 0, sizeof(arg_t));

	/*
	 * Compute a return value.
	 */
	return fatals?-1:warnings?1:0;
}

/*
 * Two modules that each define a parameterized type of one name and both
 * instantiate it generate the same name for the instances (Flag_P0): the
 * instances get the name of their module in front, as the types of the
 * same name in two modules do (asn1f_check_duplicate). Only the instances
 * that would clash are marked, no other name changes.
 */
static void
mark_template_instances(asn1p_expr_t *tmpl) {
    int i;
    /* the file of the template holds all its instances: all or none */
    tmpl->_mark |= TM_NAMECLASH;
    for(i = 0; i < tmpl->specializations.pspecs_count; i++)
        if(tmpl->specializations.pspec[i].my_clone)
            tmpl->specializations.pspec[i].my_clone->_mark |= TM_NAMECLASH;
}

static void
asn1f_mark_instance_name_clashes(asn1p_t *asn) {
    asn1p_module_t *ma, *mb;
    asn1p_expr_t *ea, *eb;
    int ia, ib;

    TQ_FOR(ma, &asn->modules, mod_next)
    TQ_FOR(ea, &ma->members, next) {
        for(ia = 0; ia < ea->specializations.pspecs_count; ia++) {
            asn1p_expr_t *ca = ea->specializations.pspec[ia].my_clone;
            if(!ca || !ca->Identifier) continue;
            TQ_FOR(mb, &asn->modules, mod_next)
            TQ_FOR(eb, &mb->members, next) {
                for(ib = 0; ib < eb->specializations.pspecs_count; ib++) {
                    asn1p_expr_t *cb = eb->specializations.pspec[ib].my_clone;
                    if(!cb || cb == ca || !cb->Identifier) continue;
                    if(ma == mb || strcmp(ca->Identifier, cb->Identifier))
                        continue;
                    if(ca->spec_index != cb->spec_index
                       || !ca->_lineno != !cb->_lineno)
                        continue;
                    if(ma->module_oid && mb->module_oid
                       ? asn1p_oid_compare(ma->module_oid, mb->module_oid) == 0
                       : strcmp(ma->ModuleName, mb->ModuleName) == 0)
                        continue;
                    mark_template_instances(ea);
                    mark_template_instances(eb);
                }
            }
        }
    }
}

/*
 * The assignment a reference names, following the names of type
 * references (also imported) without instantiating anything. The result is
 * the class definition when the chain ends in one, NULL otherwise.
 */
static asn1p_expr_t *
class_of_reference_chain(arg_t *arg, asn1p_expr_t *target) {
	asn1p_module_t *mod = arg->mod;
	int hops;

	for(hops = 0; hops < 16 && target; hops++) {
		const char *name;
		asn1p_expr_t *next = NULL;
		asn1p_module_t *m = mod;
		int imp;
		if(target->meta_type == AMT_OBJECTCLASS)
			return target->expr_type == A1TC_CLASSDEF ? target : NULL;
		if(target->meta_type != AMT_TYPE && target->meta_type != AMT_TYPEREF
		   && !(hops == 0 && target->meta_type == AMT_VALUESET))
			return NULL;
		if(target->expr_type != A1TC_REFERENCE || !target->reference
		   || target->reference->comp_count > 2
		   || (target->reference->comp_count == 2
		       && target->reference->components[1].name[0] == '&'))
			return NULL;
		if(target->reference->comp_count == 2) {
			/* "M.CE": the class of the module M */
			asn1p_module_t *xm;
			name = target->reference->components[1].name;
			TQ_FOR(xm, &arg->asn->modules, mod_next) {
				if(!strcmp(xm->ModuleName,
					   target->reference->components[0].name))
					break;
			}
			if(!xm) return NULL;
			next = asn1f_lookup_in_module(xm, name);
			if(!next) return NULL;
			mod = next->module ? next->module : xm;
			target = next;
			continue;
		}
		name = target->reference->components[0].name;
		for(imp = 0; imp < 8 && m && !next; imp++) {
			next = asn1f_lookup_in_module(m, name);
			if(!next) m = asn1f_lookup_in_imports(arg, m, name);
		}
		if(!next) return NULL;
		mod = next->module ? next->module : m;
		target = next;
	}
	return NULL;
}

/*
 * An objectclassreference has no lower-case letters (X.681 7.1), also when
 * the class is only another name of a class or an instance of a
 * parameterized class (X.681 9.1, X.683 9.2).
 */
static int
check_class_name(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	const char *p;

	/* A parameterized object set is written as a reference to its class. */
	if(!expr->Identifier || expr->spec_index >= 0 || expr->constraints)
		return 0;
	for(p = expr->Identifier; *p && !islower((unsigned char)*p); p++)
		;
	if(!*p) return 0;
	if(!class_of_reference_chain(arg, expr)) return 0;
	FATAL("\"%s\" at line %d is the name of an information object class, "
	      "which has no lower-case letters (X.681 7.1)",
	      expr->Identifier, expr->_lineno);
	return -1;
}

/*
 * The class of INSTANCE OF is TYPE-IDENTIFIER, or has its two fields
 * (X.681 C.1, A.2).
 */
static int
is_type_identifier_class(arg_t *arg, asn1p_expr_t *cls) {
	asn1p_expr_t *f;
	int n = 0, id = 0, type = 0;

	TQ_FOR(f, &cls->members, next) {
		n++;
		if(f->marker.flags != EM_NOMARK) continue;
		if(!strcmp(f->Identifier, "&Type")) {
			type = f->expr_type == A1TC_CLASSFIELD_TFS;
		} else if(!strcmp(f->Identifier, "&id") && f->unique
			  && f->expr_type == A1TC_CLASSFIELD_FTVFS
			  && TQ_FIRST(&f->members)) {
			arg_t carg = *arg;
			asn1p_expr_t *t;
			carg.mod = cls->module;
			t = asn1f_find_terminal_type(&carg,
						     TQ_FIRST(&f->members));
			id = t && t->expr_type == ASN_BASIC_OBJECT_IDENTIFIER;
		}
	}
	return n == 2 && id && type;
}

static int
check_instance_of_class(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *cls, *target;
	asn1p_ref_t *ref;
	const char *name;
	int ret = 0;

	if(expr->meta_type != AMT_TYPE) return 0;
	if(expr->expr_type == A1TC_INSTANCE) {
		ref = asn1p_ref_clone(expr->reference);
		if(!ref) return -1;
	} else if((expr->_mark & TM_INSTANCE_OF)
		  && TQ_FIRST(&expr->members)) {
		/* "CL" of the member "CL.&id" */
		ref = asn1p_ref_clone(TQ_FIRST(&expr->members)->reference);
		if(!ref) return -1;
		free(ref->components[--ref->comp_count].name);
	} else {
		return 0;
	}
	name = ref->components[ref->comp_count - 1].name;
	target = asn1f_lookup_symbol(arg, NULL, ref);
	cls = target ? class_of_reference_chain(arg, target) : NULL;
	if(cls && !is_type_identifier_class(arg, cls)) {
		FATAL("INSTANCE OF %s at line %d: the class is not "
		      "TYPE-IDENTIFIER and does not have just its fields "
		      "&id OBJECT IDENTIFIER UNIQUE and &Type "
		      "(X.681 C.1, A.2)", name, expr->_lineno);
		ret = -1;
	}
	asn1p_ref_free(ref);
	return ret;
}

/*
 * A value set has no "..." before its first element: ElementSetSpecs of
 * X.680 50.1 has the extension marker after the root, only the object set
 * of X.681 12.3 may start with it.
 */
static int
check_value_set_marker_first(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	const asn1p_constraint_t *ct = expr->constraints;

	if(expr->meta_type != AMT_VALUESET || expr->lhs_params || !ct
	   || !expr->Identifier)
		return 0;
	/* { E } is the last of (C) (E) */
	if(ct->type == ACT_CA_SET && ct->el_count)
		ct = ct->elements[ct->el_count - 1];
	if(ct->type != ACT_CA_CSV || ct->el_count < 2
	   || ct->elements[0]->type != ACT_EL_EXT)
		return 0;
	if(class_of_reference_chain(arg, expr)) return 0;
	FATAL("The value set \"%s\" at line %d starts with the extension "
	      "marker: only an information object set can (X.680 50.1, "
	      "X.681 12.3)", expr->Identifier, ct->_lineno);
	expr->_mark |= TM_BROKEN;
	return -1;
}

/* What a module shows of the version numbers of X.680 25.16 */
struct versions {
	int used;			/* some addition has one */
	const asn1p_expr_t *without;	/* some addition has none */
};

static int check_written_expr(arg_t *arg, const asn1p_expr_t *expr,
	struct versions *v);

static int
check_written_constraint(arg_t *arg, const asn1p_constraint_t *ct,
		struct versions *v) {
	const asn1p_value_t *t;
	unsigned i;
	int ret = 0;

	if(!ct) return 0;
	t = ct->containedSubtype;
	if(t && t->type == ATV_TYPE && t->value.v_type)
		ret |= check_written_expr(arg, t->value.v_type, v);
	t = ct->value;
	if(t && t->type == ATV_TYPE && t->value.v_type)
		ret |= check_written_expr(arg, t->value.v_type, v);
	for(i = 0; i < ct->el_count; i++)
		ret |= check_written_constraint(arg, ct->elements[i], v);
	return ret;
}

static int
check_written_expr(arg_t *arg, const asn1p_expr_t *expr, struct versions *v) {
	const asn1p_expr_t *m;
	int markers = 0;
	int ret = 0;
	int n;

	/* X.680 31.2.5: UNIVERSAL is for the types of the Recommendation */
	for(n = 0; n <= expr->tag.inner_count; n++) {
		struct asn1p_type_tag_s tag = asn1p_tag_nth(&expr->tag, n);
		if(tag.tag_class != TC_UNIVERSAL) continue;
		/* (a number which is a reference is not known yet) */
		WARNING("[UNIVERSAL %s] at line %d: only the types of "
			"X.680 have tags of class UNIVERSAL (X.680 31.2.5)",
			tag.number_ref
				? asn1f_printable_value(tag.number_ref)
				: asn1p_itoa(tag.tag_value),
			expr->_lineno);
		ret = 1;
	}

	TQ_FOR(m, &(expr->members), next) {
		if(m->expr_type == A1TC_EXTENSIBLE) {
			markers++;
		} else if(markers == 1 && expr->meta_type != AMT_OBJECTCLASS
			  && (expr->expr_type == ASN_CONSTR_SEQUENCE
			      || expr->expr_type == ASN_CONSTR_SET
			      || expr->expr_type == ASN_CONSTR_CHOICE)) {
			if(m->ext_version > 0)
				v->used = 1;
			else if(!v->without)
				v->without = m;
		}
		ret |= check_written_expr(arg, m, v);
	}
	if(expr->rhs_pspecs)
		ret |= check_written_expr(arg, expr->rhs_pspecs, v);
	ret |= check_written_constraint(arg, expr->type_constraints, v);
	ret |= check_written_constraint(arg, expr->constraints, v);
	return ret;
}

/*
 * X.680 31.2.5 and 25.16 of the modules as written.  Both are warnings:
 * the meaning of such a module is clear.
 */
static int
check_notation_as_written(arg_t *arg) {
	int ret = 0;

	TQ_FOR(arg->mod, &(arg->asn->modules), mod_next) {
		struct versions v = { 0, NULL };
		const asn1p_expr_t *expr;

		if(arg->mod->_tags & MT_STANDARD_MODULE) continue;
		TQ_FOR(expr, &(arg->mod->members), next) {
			ret |= check_written_expr(arg, expr, &v);
		}
		/* NOTE 2 of 25.16: within one module */
		if(v.used && v.without) {
			WARNING("Module %s uses version numbers, but not "
				"every extension addition is a [[ ]] group with "
				"one, such as at line %d (X.680 25.16)",
				arg->mod->ModuleName, v.without->_lineno);
			ret = 1;
		}
	}
	return ret;
}

/*
 * X.680 16.8: "Vs T (C) ::= { E }" is "Vs ::= T (C) (E)", also where only
 * constraints name Vs: its constraints are (C) and then (E).  type_constraints
 * stays for -E, which prints (C) before the "::=".
 */
static int
compose_value_set(asn1p_expr_t *vs) {
	asn1p_constraint_t *c = vs->type_constraints;
	asn1p_constraint_t *set;
	unsigned i, n;

	if(vs->meta_type != AMT_VALUESET || !c || !vs->constraints
	   || (vs->_mark & TM_VS_COMPOSED))
		return 0;
	set = asn1p_constraint_new(vs->constraints->_lineno, vs->module);
	if(!set) return -1;
	set->type = ACT_CA_SET;
	n = c->type == ACT_CA_SET ? c->el_count : 1;
	for(i = 0; i < n; i++) {
		asn1p_constraint_t *el = asn1p_constraint_clone(
			c->type == ACT_CA_SET ? c->elements[i] : c);
		if(!el || asn1p_constraint_insert(set, el)) return -1;
	}
	if(asn1p_constraint_insert(set, vs->constraints)) return -1;
	vs->constraints = set;
	vs->_mark |= TM_VS_COMPOSED;
	return 0;
}

/*
 * X.680 16.8: "Vs T ::= { E }" is exactly "Vs ::= T (E)". A value set which
 * is used as a type becomes that type, and so gets a type of its own in the
 * generated code; one which only constraints name stays a value set.
 */
static int value_set_types_in(arg_t *arg, asn1p_expr_t *expr);

static int
value_set_to_type(arg_t *arg, asn1p_expr_t *vs) {
	asn1p_constraint_t *ct = vs->constraints;

	vs->meta_type = vs->expr_type == A1TC_REFERENCE
		? AMT_TYPEREF : AMT_TYPE;
	/* what was computed for it as a set is computed again */
	asn1p_constraint_free(vs->combined_constraints);
	vs->combined_constraints = NULL;
	/* "constraints" has the (C) already (compose_value_set()) */
	asn1p_constraint_free(vs->type_constraints);
	vs->type_constraints = NULL;
	vs->_mark &= ~TM_VS_COMPOSED;
	if(ct && ct->type != ACT_CA_SET) {
		asn1p_constraint_t *set =
			asn1p_constraint_new(ct->_lineno, vs->module);
		if(!set) return -1;
		set->type = ACT_CA_SET;
		if(asn1p_constraint_insert(set, ct)) return -1;
		vs->constraints = set;
	}
	return value_set_types_in(arg, vs);
}

static void
value_set_unheard(int severity, const char *fmt, ...) {
	(void)severity;
	(void)fmt;
}

/* What "ref" written in "expr" names; the phases report what is wrong */
static asn1p_expr_t *
value_set_lookup(arg_t *arg, asn1p_expr_t *expr, const asn1p_ref_t *ref) {
	arg_t quiet = *arg;
	asn1p_expr_t *found;
	int saved = errno;

	quiet.eh = value_set_unheard;
	quiet.mod = expr->module;
	quiet.expr = expr;
	if(expr->module != arg->mod)
		quiet.ns = asn1_namespace_new_from_module(expr->module, 0);
	found = asn1f_lookup_symbol(&quiet, expr->rhs_pspecs, ref);
	if(quiet.ns != arg->ns)
		asn1_namespace_free(quiet.ns);
	errno = saved;
	return found;
}

/* Convert the value set which "expr" refers to, if it does refer to one */
static int
value_set_types_of(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_expr_t *target = value_set_lookup(arg, expr, expr->reference);
	if(target && target->meta_type == AMT_VALUESET && !target->ioc_table
	   && !asn1f_is_class_assignment(target))
		return value_set_to_type(arg, target);
	/* "CL.&val": the type of the field (X.681 14.2) */
	if(target && target != expr && target->parent_expr
	   && target->parent_expr->meta_type == AMT_OBJECTCLASS)
		return value_set_types_in(arg, target);
	return 0;
}

static int
value_set_types_in(arg_t *arg, asn1p_expr_t *expr) {
	const asn1p_constraint_t *crc;
	asn1p_expr_t *member;
	int ret = 0;

	if(expr->lhs_params && expr->spec_index == -1) {
		for(int i = 0; i < expr->specializations.pspecs_count; i++)
			ret |= value_set_types_in(arg,
				expr->specializations.pspec[i].my_clone);
		return ret;
	}
	if(expr->reference
	   && (expr->meta_type == AMT_TYPEREF || expr->meta_type == AMT_TYPE))
		ret |= value_set_types_of(arg, expr);

	/* The types in the objects of the set which selects an open type */
	crc = asn1p_get_component_relation_constraint(expr->constraints);
	if(crc && crc->el_count && crc->elements[0]
	   && crc->elements[0]->type == ACT_EL_VALUE && crc->elements[0]->value
	   && crc->elements[0]->value->type == ATV_REFERENCED) {
		asn1p_expr_t *set = value_set_lookup(arg, expr,
			crc->elements[0]->value->value.reference);
		if(set && set->ioc_table) {
			asn1p_ioc_table_t *t = set->ioc_table;
			for(size_t r = 0; r < t->rows; r++)
				for(size_t c = 0; c < t->row[r]->columns; c++) {
					asn1p_expr_t *v =
						t->row[r]->column[c].value;
					if(v)
						ret |= value_set_types_in(arg, v);
				}
		}
	}

	TQ_FOR(member, &(expr->members), next)
		ret |= value_set_types_in(arg, member);
	return ret;
}

static int
asn1f_fix_value_set_types(arg_t *arg) {
	int ret = 0;

	TQ_FOR(arg->mod, &(arg->asn->modules), mod_next) {
		asn1p_expr_t *expr;
		arg->ns = asn1_namespace_new_from_module(arg->mod, 0);
		TQ_FOR(expr, &(arg->mod->members), next) {
			if(expr->meta_type == AMT_TYPE
			   || expr->meta_type == AMT_TYPEREF)
				ret |= value_set_types_in(arg, expr);
		}
		asn1_namespace_free(arg->ns);
		arg->ns = NULL;
	}
	return ret ? -1 : 0;
}

/*
 * Check the internals of a single module.
 */
static int
asn1f_fix_module__phase_1(arg_t *arg) {
	asn1p_expr_t *expr;
	int rvalue = 0;
	int ret;
	asn1p_module_t *omod;

	/*
	 * Check that we don't have a similarly named module.
	 */
	ret = asn1f_check_module_oid(arg);
	RET2RVAL(ret, rvalue);

	TQ_FOR(omod, &arg->asn->modules, mod_next) {
		int sameNames;
		if(omod == arg->mod) break;
		sameNames = strcmp(omod->ModuleName, arg->mod->ModuleName)?0:1;
		if(omod->module_oid && arg->mod->module_oid) {
			/* Compare only the OID. */
			if(asn1p_oid_compare(omod->module_oid,
					arg->mod->module_oid) == 0) {
				FATAL("ASN.1 module %s in %s "
					"has the same OBJECT IDENTIFIER"
					" as module %s",
					omod->ModuleName,
					omod->source_file_name,
					arg->mod->ModuleName
				);
				RET2RVAL(-1, rvalue);
			} else if(sameNames) {
				WARNING("ASN.1 module %s is defined more than once, with different OIDs", omod->ModuleName);
				RET2RVAL(1, rvalue);
			}
		} else if(sameNames) {
			FATAL("ASN.1 module %s is defined more than once",
				omod->ModuleName);
			RET2RVAL(-1, rvalue);
		}
	}

	switch((arg->mod->module_flags & MSF_MASK_TAGS)) {
	case MSF_NOFLAGS:
	case MSF_EXPLICIT_TAGS:
	case MSF_IMPLICIT_TAGS:
	case MSF_AUTOMATIC_TAGS:
		break;
	default:
		FATAL("Module %s defined with ambiguous global tagging mode",
			arg->mod->ModuleName);
		RET2RVAL(-1, rvalue);
	}

	switch((arg->mod->module_flags & MSF_MASK_INSTRUCTIONS)) {
	case MSF_NOFLAGS:
		/*
		 * arg->mod->module_flags |= MSF_TAG_INSTRUCTIONS;
		 */
		break;
	case MSF_unk_INSTRUCTIONS:
		WARNING("Module %s defined with unrecognized "
			"encoding reference", arg->mod->ModuleName);
		RET2RVAL(1, rvalue);
		/* Fall through */
	case MSF_TAG_INSTRUCTIONS:
	case MSF_XER_INSTRUCTIONS:
	case MSF_JER_INSTRUCTIONS:
		break;
	default:
		FATAL("Module %s defined with ambiguous encoding reference",
			arg->mod->ModuleName);
		RET2RVAL(-1, rvalue);
	}

	TQ_FOR(expr, &(arg->mod->members), next) {
		arg->expr = expr;
		ret = check_value_set_marker_first(arg);
		RET2RVAL(ret, rvalue);
	}

	/*
	 * Table constraints written with an object set expression.
	 */
	ret = asn1f_hoist_table_object_sets(arg);
	RET2RVAL(ret, rvalue);

	/*
	 * Do various non-recursive transformations.
	 */
	/* The duplicate check visits earlier modules and the preceding
	 * members of this one, including templates. Only skip proven misses. */
	genhash_t *seen = genhash_new(cmpf_string, hashf_string, NULL, NULL);
	TQ_FOR(omod, &arg->asn->modules, mod_next) {
		if(omod == arg->mod) break;
		TQ_FOR(expr, &omod->members, next)
			asn1f_first_key(&seen, expr->Identifier);
	}
	TQ_FOR(expr, &(arg->mod->members), next) {
		arg->expr = expr;
		ret = phase_1_1(arg, asn1f_first_key(&seen, expr->Identifier));
		RET2RVAL(ret, rvalue);
		/*
		 * Make sure everybody's behaving well.
		 */
		assert(arg->expr == expr);
	}
	genhash_destroy(seen);
	/* Fixing a specialization can instantiate an earlier template in
	 * this module. Decide automatic tagging for those clones too, before
	 * the module-wide tag and distinctness passes visit them. */
	asn1p_expr_t *visited = NULL;
	TQ_FOR(expr, &(arg->mod->members), next) visited = expr;
	for(;;) {
		int progress = 0;
		/* an object set made of the actual parameter of a
		 * specialization is appended to the module (asn1f_hoist_pspec()):
		 * its table is built like that of any other set */
		while(visited && TQ_NEXT(visited, next)) {
			visited = TQ_NEXT(visited, next);
			if(visited->meta_type != AMT_VALUESET
			   && !is_made_actual(visited))
				continue;
			arg->expr = visited;
			ret = phase_1_1(arg, 0);
			RET2RVAL(ret, rvalue);
		}
		TQ_FOR(expr, &(arg->mod->members), next) {
			int i;
			if(!expr->lhs_params || expr->spec_index != -1) continue;
			for(i = 0; i < expr->specializations.pspecs_count; i++) {
				arg->expr = expr->specializations.pspec[i].my_clone;
				if(arg->expr->_mark & A1F_SPEC_PHASE1) continue;
				progress = 1;
				ret = phase_1_1(arg, 0);
				RET2RVAL(ret, rvalue);
			}
			arg->expr = expr;
		}
		if(!progress && !(visited && TQ_NEXT(visited, next))) break;
	}

	/*
	 * 5. Automatic tagging
	 */
	TQ_FOR(expr, &(arg->mod->members), next) {

		arg->expr = expr;

		ret = asn1f_recurse_expr(arg, asn1f_fix_constr_autotag);
		RET2RVAL(ret, rvalue);

		assert(arg->expr == expr);
	}

	/*
	 * 8. fix BIT STRING
	 * 9. fix spaces in cstrings
	 */
	TQ_FOR(expr, &(arg->mod->members), next) {
		arg->expr = expr;

		ret = asn1f_recurse_expr(arg, asn1f_fix_bit_string);
		RET2RVAL(ret, rvalue);

		assert(arg->expr == expr);
	}

	return rvalue;
}

static int
asn1f_fix_module__phase_2(arg_t *arg) {
	asn1p_expr_t *expr;
	int rvalue = 0;
	int ret;

	TQ_FOR(expr, &(arg->mod->members), next) {

		arg->expr = expr;

		/*
		 * Dereference DEFAULT values.
		 */
		ret = asn1f_recurse_expr(arg, asn1f_fix_dereference_defaults);
		RET2RVAL(ret, rvalue);

		/*
		 * Resolve references in constraints (the second pass).
		 */
		ret = asn1f_recurse_expr(arg, asn1f_resolve_constraints);
		RET2RVAL(ret, rvalue);

		/*
		 * Exception specifications (X.680 53.4).
		 */
		ret = asn1f_recurse_expr(arg, asn1f_check_exceptions);
		RET2RVAL(ret, rvalue);

		/*
		 * Check semantic validity of constraints.
		 */
		ret = asn1f_recurse_expr(arg, asn1f_check_constraints);
		RET2RVAL(ret, rvalue);

		/*
		 * A DEFAULT is a value of the type with its constraints
		 * (the instances of a parameterized type are visited, the
		 * definition itself is not).
		 */
		ret = asn1f_recurse_expr(arg, asn1f_check_default_in_subtype);
		RET2RVAL(ret, rvalue);

		ret = asn1f_recurse_expr(arg, asn1f_check_param_governors);
		RET2RVAL(ret, rvalue);

		ret = asn1f_recurse_expr(arg, asn1f_check_table_set);
		RET2RVAL(ret, rvalue);

		ret = asn1f_recurse_expr(arg, asn1f_check_contents_inline_types);
		RET2RVAL(ret, rvalue);

		/*
		 * Uniquely tag each inner type.
		 */
		asn1f_apply_unique_index(0);
		ret = asn1f_recurse_expr(arg, asn1f_apply_unique_index);
		RET2RVAL(ret, rvalue);

		assert(arg->expr == expr);
	}

	return rvalue;
}

static int
asn1f_has_jer(asn1p_t *asn) {
    asn1p_module_t *mod;
    TQ_FOR(mod, &asn->modules, mod_next) {
        if(mod->has_jer_prefix || mod->jer_targets)
            return 1;
    }
    return 0;
}

static int
asn1f_check_jer_targets(arg_t *arg) {
    const struct asn1p_jer_target *target;
    for(target = arg->mod->jer_targets; target; target = target->next) {
        asn1p_xports_t *imports;
        if(target->kind != A1J_TARGET_IMPORTS) continue;
        TQ_FOR(imports, &arg->mod->imports, xp_next) {
            if(!strcmp(imports->fromModuleName, target->from_module))
                break;
        }
        if(!imports) {
            FATAL("JER target ALL IMPORTS FROM %s has no matching IMPORTS "
                  "in %s (X.697 12.4.2)",
                  target->from_module, arg->mod->ModuleName);
            return -1;
        }
    }
    return 0;
}

static int
jer_target_matches(const struct asn1p_jer_target *target,
                   const asn1p_expr_t *expr) {
    switch(target->kind) {
    case A1J_TARGET_ALL:
        return !expr->parent_expr && expr->Identifier
               && expr->Identifier[0] >= 'A' && expr->Identifier[0] <= 'Z';
    case A1J_TARGET_CHOICE:
        return expr->expr_type == ASN_CONSTR_CHOICE;
    case A1J_TARGET_ENUMERATED:
        return expr->expr_type == ASN_BASIC_ENUMERATED;
    case A1J_TARGET_OCTET_STRING:
        return expr->expr_type == ASN_BASIC_OCTET_STRING;
    case A1J_TARGET_SEQUENCE:
        return expr->expr_type == ASN_CONSTR_SEQUENCE && !asn1f_is_ext_group(expr);
    case A1J_TARGET_SET_OF:
        return expr->expr_type == ASN_CONSTR_SET_OF;
    case A1J_TARGET_IMPORTS:
        break;  /* Applied to the inherited instructions, before local targets. */
    }
    return 0;
}

static int
jer_import_target_matches(const struct asn1p_jer_target *target,
                          asn1p_expr_t *expr) {
    asn1p_xports_t *imports;
    int count = expr->reference->comp_count;
    const char *name;
    if(count < 1 || count > 2) return 0;
    name = expr->reference->components[count - 1].name;
    if(count == 2 && strcmp(expr->reference->components[0].name,
                            target->from_module))
        return 0;
    TQ_FOR(imports, &expr->module->imports, xp_next) {
        asn1p_expr_t *symbol;
        if(strcmp(imports->fromModuleName, target->from_module)) continue;
        TQ_FOR(symbol, &imports->xp_members, next) {
            if(!strcmp(symbol->Identifier, name)) return 1;
        }
    }
    return 0;
}

/* X.697 13.1: local prefixes override targets, then inherited instructions. */
static enum asn1p_jer_base64
jer_base64_for_type(arg_t *arg, asn1p_expr_t *expr) {
    const struct asn1p_jer_target *target;
    enum asn1p_jer_base64 base64 = expr->jer_base64;
    if(base64) return base64;
    for(target = expr->module->jer_targets; target; target = target->next) {
        if(target->base64 && jer_target_matches(target, expr)) base64 = target->base64;
    }
    if(base64 || expr->expr_type != A1TC_REFERENCE || !expr->reference)
        return base64;
    if(expr->module != arg->mod)
        return WITH_MODULE(expr->module, jer_base64_for_type(arg, expr));
    for(target = expr->module->jer_targets; target; target = target->next) {
        if(target->base64 && target->kind == A1J_TARGET_IMPORTS
           && jer_import_target_matches(target, expr))
            base64 = target->base64;
    }
    if(!base64) {
        asn1p_expr_t *ref = asn1f_lookup_symbol(
            arg, expr->rhs_pspecs, expr->reference);
        if(ref && ref != expr)
            base64 = jer_base64_for_type(arg, ref);
    }
    return base64;
}

static const struct asn1p_jer_instruction *
jer_instruction_for_type(arg_t *arg, asn1p_expr_t *expr,
                         enum asn1p_jer_kind kind) {
    const struct asn1p_jer_instruction *ins = expr->jer_prefix.instructions[kind];
    const struct asn1p_jer_target *target;
    int reference = expr->expr_type == A1TC_REFERENCE && expr->reference;
    if(ins) return ins;
    for(target = expr->module->jer_targets; target; target = target->next) {
        if(target->kind == A1J_TARGET_IMPORTS && reference
           && target->instruction && target->instruction->kind == kind
           && jer_import_target_matches(target, expr)) ins = target->instruction;
    }
    for(target = expr->module->jer_targets; target; target = target->next) {
        if(target->instruction && target->instruction->kind == kind
           && jer_target_matches(target, expr)) ins = target->instruction;
    }
    if(ins || kind == A1J_NAME || !reference) return ins;
    if(expr->module != arg->mod)
        return WITH_MODULE(expr->module, jer_instruction_for_type(arg, expr, kind));
    {
        asn1p_expr_t *ref = asn1f_lookup_symbol(arg, expr->rhs_pspecs, expr->reference);
        if(ref && ref != expr) return jer_instruction_for_type(arg, ref, kind);
    }
    return NULL;
}

static int
string_append(char **buf, size_t *len, size_t *cap, const char *s, size_t n) {
    size_t need;
    if(n >= INT_MAX - *len) return -1;
    need = *len + n + 1;
    if(need > *cap) {
        size_t ncap = *cap ? *cap : 32;
        char *nb;
        while(ncap < need) ncap *= 2;
        nb = realloc(*buf, ncap);
        if(!nb) return -1;
        *buf = nb;
        *cap = ncap;
    }
    memcpy(*buf + *len, s, n);
    *len += n;
    (*buf)[*len] = '\0';
    return 0;
}

static int
string_append_utf8(char **buf, size_t *len, size_t *cap, uint32_t cp) {
    char tmp[4];
    size_t n = 0;
    if(cp <= 0x7Fu) {
        tmp[n++] = (char)cp;
    } else if(cp <= 0x7FFu) {
        tmp[n++] = (char)(0xC0u | (cp >> 6));
        tmp[n++] = (char)(0x80u | (cp & 0x3Fu));
    } else if(cp <= 0xFFFFu) {
        tmp[n++] = (char)(0xE0u | (cp >> 12));
        tmp[n++] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
        tmp[n++] = (char)(0x80u | (cp & 0x3Fu));
    } else {
        tmp[n++] = (char)(0xF0u | (cp >> 18));
        tmp[n++] = (char)(0x80u | ((cp >> 12) & 0x3Fu));
        tmp[n++] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
        tmp[n++] = (char)(0x80u | (cp & 0x3Fu));
    }
    return string_append(buf, len, cap, tmp, n);
}

static int
string_uses_utf8(asn1p_expr_type_e etype) {
    return etype == ASN_STRING_UTF8String || etype == ASN_STRING_BMPString
        || etype == ASN_STRING_UniversalString;
}

static int extract_charlist(arg_t *, const asn1p_value_t *, asn1p_expr_type_e,
                            const asn1p_paramlist_t *, int, char **, size_t *,
                            size_t *);

/* A1TC_INVALID keeps the existing JER NAME/TEXT literal rules. */
static int
extract_string_value(arg_t *arg, const asn1p_value_t *v, asn1p_expr_type_e etype,
                     int depth, char **buf, size_t *len, size_t *cap) {
    if(!v || depth > 32) return -1;
    switch(v->type) {
    case ATV_STRING: {
        const char *text = (const char *)v->value.string.buf;
        size_t size = v->value.string.size;
        size_t offset = *len;
        if(etype != A1TC_INVALID) size = strnlen(text, size);
        if(string_append(buf, len, cap, text, size)) return -1;
        if(etype != A1TC_INVALID)
            *len = offset + asn1f_cstring_strip_lines(*buf + offset, *len - offset);
        return 0;
    }
    case ATV_TUPLE: {
        asn1c_integer_t cp = v->value.v_integer;
        if(etype == A1TC_INVALID) {
            asn1c_integer_t col = cp >> 8, row = cp & 0xFF;
            if(col < 0 || col > 7 || row < 0 || row > 15) return -1;
            cp = (col << 4) | row;
            if(cp == 0) return -1;
        } else if(etype != ASN_STRING_IA5String) {
            return -2;
        }
        return string_append_utf8(buf, len, cap, (uint32_t)cp);
    }
    case ATV_QUADRUPLE: {
        uint32_t cp = (uint32_t)v->value.v_integer;
        if(etype != A1TC_INVALID && !string_uses_utf8(etype)) return -2;
        /* a BMPString has the characters of group 0, plane 0 (X.680 41.15) */
        if(etype == ASN_STRING_BMPString && cp > 0xFFFFu) return -5;
        if((etype == A1TC_INVALID && cp == 0) || cp > 0x10FFFFu
           || (cp >= 0xD800u && cp <= 0xDFFFu))
            return -1;
        return string_append_utf8(buf, len, cap, cp);
    }
    case ATV_REFERENCED: {
        asn1p_expr_t *ref = asn1f_lookup_symbol(arg, NULL, v->value.reference);
        if(!ref && etype != A1TC_INVALID) {
            /* an undefined name: *buf is replaced by the name */
            const char *nm = asn1p_ref_string(v->value.reference);
            free(*buf);
            *buf = nm ? strdup(nm) : NULL;
            *len = *cap = *buf ? strlen(*buf) : 0;
            return *buf ? -4 : -1;
        }
        if(!ref || ref->meta_type != AMT_VALUE || !ref->value) return -1;
        if(etype != A1TC_INVALID) {
            asn1p_expr_t *type = asn1f_find_terminal_type(arg, ref);
            if(!type) return -1;
            if(type->expr_type != etype)
                return type->expr_type & ASN_STRING_MASK ? -1 : -3;
            if(ref->module && ref->module != arg->mod)
                return WITH_MODULE(ref->module, extract_string_value(
                    arg, ref->value, etype, depth + 1, buf, len, cap));
        }
        return extract_string_value(arg, ref->value, etype, depth + 1,
                                    buf, len, cap);
    }
    case ATV_UNPARSED:
        if(etype != A1TC_INVALID) {
            return v->unparsed_module && v->unparsed_module != arg->mod
                ? WITH_MODULE(v->unparsed_module, extract_charlist(
                    arg, v, etype, NULL, depth, buf, len, cap))
                : extract_charlist(arg, v, etype, NULL, depth, buf, len, cap);
        }
        return -1;
    default:
        return -1;
    }
}

static int
jer_resolve_change_parts(arg_t *arg, struct asn1p_jer_change *change, int lineno) {
    char *buf = NULL;
    size_t len = 0, cap = 0;
    const struct asn1p_jer_strpart *part;

    if(change->literal || !change->parts) return 0;
    for(part = change->parts; part; part = part->next) {
        if(part->literal) {
            if(string_append(&buf, &len, &cap, part->literal,
                                  strlen(part->literal))) {
                free(buf);
                return -1;
            }
        } else if(part->ref) {
            asn1p_expr_t *ref = asn1f_lookup_symbol(arg, NULL, part->ref);
            if(!ref || ref->meta_type != AMT_VALUE || !ref->value
               || extract_string_value(arg, ref->value, A1TC_INVALID, 0, &buf, &len, &cap)) {
                free(buf);
                FATAL("JER NAME/TEXT at line %d references invalid or non-string value (X.680 41.8)",
                      lineno);
                return -1;
            }
        }
    }
    change->literal = buf ? buf : strdup("");
    return change->literal ? 0 : -1;
}

static char *
jer_renamed_identifier(const char *id, enum asn1p_jer_case casing,
                       const char *literal) {
    char *result = strdup(casing == A1J_LITERAL ? literal : id);
    size_t i, j;
    int camel = casing == A1J_UPPERCAMELCASED || casing == A1J_LOWERCAMELCASED;
    if(!result || casing == A1J_LITERAL) return result;
    for(i = j = 0; id[i]; i++) {
        char ch = id[i];
        int upper = casing == A1J_UPPERCASED
                 || (!i && (casing == A1J_CAPITALIZED || casing == A1J_UPPERCAMELCASED))
                 || (camel && i && id[i - 1] == '-');
        if(camel && ch == '-') continue;
        if(upper && ch >= 'a' && ch <= 'z') ch += 'A' - 'a';
        if(casing == A1J_LOWERCASED && ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
        result[j++] = ch;
    }
    result[j] = 0;
    return result;
}

static int
jer_collect_member_names(arg_t *arg, asn1p_expr_t *container, genhash_t *names) {
    asn1p_expr_t *member;
    TQ_FOR(member, &container->members, next) {
        const struct asn1p_jer_instruction *ins;
        char *name;
        if(asn1f_is_ext_group(member)) {
            if(jer_collect_member_names(arg, member, names)) return -1;
            continue;
        }
        if(member->expr_type == A1TC_EXTENSIBLE || !member->Identifier) continue;
        ins = jer_instruction_for_type(arg, member, A1J_NAME);
        if(ins && !ins->negate && !member->jer_name) {
            if(jer_resolve_change_parts(arg, ins->changes, member->_lineno))
                return -1;
            member->jer_name = jer_renamed_identifier(member->Identifier,
                                                      ins->changes->casing, ins->changes->literal);
            if(!member->jer_name) return -1;
        }
        name = member->jer_name ? member->jer_name : member->Identifier;
        if(genhash_get(names, name)) {
            FATAL("Duplicate JER member name \"%s\" in %s (X.697 16.2)",
                  name, container->Identifier ? container->Identifier : "inline type");
            return -1;
        }
        if(genhash_add(names, name, member)) return -1;
    }
    return 0;
}

static int
jer_resolve_text(arg_t *arg, asn1p_expr_t *expr, asn1p_expr_t *terminal) {
    const struct asn1p_jer_instruction *ins = jer_instruction_for_type(arg, expr, A1J_TEXT);
    struct asn1p_jer_change *change, *all = NULL;
    asn1p_expr_t *member;
    size_t count = 0;
    genhash_t *names;
    int result = -1;

    expr->jer_text_final = ins;
    if(!ins || ins->negate || expr->jer_text_names) return 0;
    if(terminal->expr_type != ASN_BASIC_ENUMERATED) {
        FATAL("TEXT at line %d requires ENUMERATED (X.697 18.2.1)", expr->_lineno);
        return -1;
    }
    for(change = ins->changes; change; change = change->next) {
        const struct asn1p_jer_change *prev;
        if(!change->identifier) {
            if(all || change->literal || change->parts) {
                FATAL("TEXT ALL at line %d must occur once with a keyword (X.697 18.2.2)",
                      expr->_lineno);
                return -1;
            }
            all = change;
            continue;
        }
        for(prev = ins->changes; prev != change; prev = prev->next) {
            if(prev->identifier && !strcmp(prev->identifier, change->identifier)) {
                FATAL("TEXT at line %d names %s more than once (X.697 18.2.2)",
                      expr->_lineno, change->identifier);
                return -1;
            }
        }
    }

    TQ_FOR(member, &terminal->members, next)
        if(member->expr_type != A1TC_EXTENSIBLE) count++;
    expr->jer_text_names = calloc(count, sizeof(*expr->jer_text_names));
    if(!expr->jer_text_names) return -1;
    expr->jer_text_count = count;
    names = genhash_new(cmpf_string, hashf_string, NULL, NULL);
    if(!names) return -1;
    count = 0;
    TQ_FOR(member, &terminal->members, next) {
        char *name;
        if(member->expr_type == A1TC_EXTENSIBLE) continue;
        for(change = ins->changes; change; change = change->next)
            if(change->identifier && !strcmp(change->identifier, member->Identifier)) break;
        if(!change) change = all;
        if(change && jer_resolve_change_parts(arg, change, expr->_lineno))
            goto done;
        name = change ? jer_renamed_identifier(member->Identifier, change->casing,
                                              change->literal) : strdup(member->Identifier);
        if(!name) goto done;
        expr->jer_text_names[count++] = name;
        if(genhash_get(names, name)) {
            FATAL("Duplicate JER enumeration text \"%s\" at line %d (X.697 18.2.3)",
                  name, expr->_lineno);
            goto done;
        }
        if(genhash_add(names, name, member)) goto done;
    }
    result = 0;
done:
    genhash_destroy(names);
    return result;
}

static int
check_jer_contents(arg_t *arg, const asn1p_constraint_t *ct) {
    unsigned i;
    int result = 0;
    if(!ct) return 0;
    if(ct->type == ACT_CT_CTNG && ct->value && ct->value->type == ATV_TYPE) {
        arg_t contained = *arg;
        contained.expr = ct->value->value.v_type;
        RET2RVAL(asn1f_recurse_expr(&contained, asn1f_fix_jer), result);
    }
    for(i = 0; i < ct->el_count; i++) {
        RET2RVAL(check_jer_contents(arg, ct->elements[i]), result);
    }
    return result;
}

/*
 * The final UNWRAPPED, ARRAY and OBJECT instructions of a type (X.697 14, 17,
 * 19). A negating instruction leaves none: CANCEL tells the generator that a
 * descriptor which would inherit one must not.
 */
static enum asn1p_jer_base64
jer_form_for_type(arg_t *arg, asn1p_expr_t *expr, enum asn1p_jer_kind kind) {
    const struct asn1p_jer_instruction *ins = jer_instruction_for_type(arg, expr, kind);
    if(!ins) return A1J_BASE64_UNSET;
    return ins->negate ? A1J_BASE64_CANCEL : A1J_BASE64_ENABLE;
}

/* A component or alternative whose type is an open type (X.681 14.2). */
static int
jer_is_open_type(const asn1p_expr_t *expr) {
    if(expr->expr_type == ASN_TYPE_ANY || expr->expr_type == ASN_CONSTR_OPEN_TYPE)
        return 1;
    return expr->expr_type == A1TC_REFERENCE && expr->reference
           && expr->reference->comp_count == 2
           && expr->reference->components[1].lex_type == RLT_AmpUppercase;
}

static int
jer_is_extensible(const asn1p_expr_t *expr) {
    const asn1p_expr_t *member;
    TQ_FOR(member, &expr->members, next)
        if(member->expr_type == A1TC_EXTENSIBLE) return 1;
    return 0;
}

/* X.697 7.2.1 e): a contents constraint with CONTAINING, no ENCODED BY. */
static int
jer_kinds_plain_contents(const asn1p_constraint_t *ct) {
    if(!ct) return 0;
    if(ct->type == ACT_CT_CTNG) return ct->value && !ct->encoding;
    if(ct->type == ACT_CA_SET) {
        unsigned int i;
        for(i = 0; i < ct->el_count; i++)
            if(jer_kinds_plain_contents(ct->elements[i])) return 1;
    }
    return 0;
}

/* X.697 7.2.1 a), 24.1 a): a BIT STRING of one size has the fixed form. */
static int
jer_kinds_fixed_bits(const asn1p_expr_t *expr) {
    asn1cnst_range_t *range;
    int fixed;
    if(!expr->combined_constraints) return 0;
    range = asn1constraint_compute_OER_range(
        expr->Identifier, ASN_BASIC_BIT_STRING, expr->combined_constraints,
        ACT_CT_SIZE, 0, 0, 0);
    if(!range) return 0;
    fixed = !range->incompatible && !range->not_OER_visible
            && !range->extensible
            && range->left.type == ARE_VALUE && range->right.type == ARE_VALUE
            && range->left.value == range->right.value
            && range->left.value >= 0;
    asn1constraint_range_free(range);
    return fixed;
}

/* X.697 23: number, string (the special values) or object (base 10). */
static unsigned
jer_kinds_real(const asn1p_expr_t *expr) {
    asn1cnst_real_set_t set;
    unsigned kinds = 0;
    int b, only10 = 1;
    if(!expr->combined_constraints)
        return A1JK_NUMBER | A1JK_STRING | A1JK_OBJECT;
    asn1constraint_real_set(expr->combined_constraints, &set);
    if(set.universe || (set.n_boxes <= 0 && !set.special))
        return A1JK_NUMBER | A1JK_STRING | A1JK_OBJECT;
    for(b = 0; b < set.n_boxes; b++)
        if(set.box[b].bases != ASN1CNST_REAL_BASE10) only10 = 0;
    if(set.n_boxes > 0 && only10 && !set.special) return A1JK_NUMBER;
    for(b = 0; b < set.n_boxes; b++) {
        if(set.box[b].bases & ASN1CNST_REAL_BASE2) kinds |= A1JK_NUMBER;
        if(set.box[b].bases & ASN1CNST_REAL_BASE10) kinds |= A1JK_OBJECT;
    }
    if(set.special & ASN1CNST_REAL_ZERO) kinds |= A1JK_NUMBER;
    if(set.special & (ASN1CNST_REAL_PINF | ASN1CNST_REAL_MINF
                      | ASN1CNST_REAL_NAN | ASN1CNST_REAL_NEGZERO))
        kinds |= A1JK_STRING;
    return kinds;
}

#define JER_KINDS_DEPTH 32
struct jer_kinds_ctx {
    const asn1p_expr_t *stack[JER_KINDS_DEPTH];
    int depth;
};

/*
 * The kinds of JSON value that the JER encodings of a type can be (X.697 20
 * to 41), under the final encoding instructions and the JER-visible
 * constraints. Zero when the type cannot be resolved. A recursive choice
 * counts what it can produce without taking the recursion.
 */
static unsigned
jer_kinds(arg_t *arg, asn1p_expr_t *expr, struct jer_kinds_ctx *kc) {
    asn1p_expr_t *terminal;
    asn1p_expr_t *member;
    unsigned kinds = 0;
    int i;

    if(jer_is_open_type(expr))
        return A1JK_NULL | A1JK_FALSE | A1JK_TRUE | A1JK_NUMBER | A1JK_STRING
               | A1JK_ARRAY | A1JK_OBJECT;
    terminal = asn1f_find_terminal_type(arg, expr);
    if(!terminal) return 0;
    if(jer_is_open_type(terminal))
        return A1JK_NULL | A1JK_FALSE | A1JK_TRUE | A1JK_NUMBER | A1JK_STRING
               | A1JK_ARRAY | A1JK_OBJECT;

    switch(terminal->expr_type) {
    case ASN_BASIC_BOOLEAN:
        return A1JK_FALSE | A1JK_TRUE;
    case ASN_BASIC_NULL:
        return A1JK_NULL;
    case ASN_BASIC_INTEGER:
        return A1JK_NUMBER;
    case ASN_BASIC_REAL:
        return jer_kinds_real(expr);
    case ASN_BASIC_BIT_STRING:
        return jer_kinds_fixed_bits(expr) ? A1JK_STRING : A1JK_OBJECT;
    case ASN_BASIC_OCTET_STRING:
        if(jer_base64_for_type(arg, expr) == A1J_BASE64_ENABLE) return A1JK_STRING;
        return jer_kinds_plain_contents(expr->combined_constraints)
                   ? A1JK_STRING | A1JK_OBJECT : A1JK_STRING;
    case ASN_BASIC_EXTERNAL:
    case ASN_BASIC_EMBEDDED_PDV:
    case ASN_BASIC_CHARACTER_STRING:
    case ASN_CONSTR_SET:
        return A1JK_OBJECT;
    case ASN_CONSTR_SEQUENCE:
        return jer_form_for_type(arg, expr, A1J_ARRAY) == A1J_BASE64_ENABLE
                   ? A1JK_ARRAY : A1JK_OBJECT;
    case ASN_CONSTR_SEQUENCE_OF:
        return A1JK_ARRAY;
    case ASN_CONSTR_SET_OF:
        return jer_form_for_type(arg, expr, A1J_OBJECT) == A1J_BASE64_ENABLE
                   ? A1JK_OBJECT : A1JK_ARRAY;
    case ASN_CONSTR_CHOICE:
        if(jer_form_for_type(arg, expr, A1J_UNWRAPPED) != A1J_BASE64_ENABLE)
            return A1JK_OBJECT;
        for(i = 0; i < kc->depth; i++)
            if(kc->stack[i] == terminal) return 0;
        if(kc->depth == JER_KINDS_DEPTH) return 0;
        kc->stack[kc->depth++] = terminal;
        TQ_FOR(member, &terminal->members, next) {
            if(member->expr_type == A1TC_EXTENSIBLE) continue;
            kinds |= jer_kinds(arg, member, kc);
        }
        kc->depth--;
        return kinds;
    default:
        /* Enumerated, object identifiers, the character string types and
         * the time types are JSON strings (X.697 22, 32 to 35, 38, 40). */
        return A1JK_STRING;
    }
}

static const struct {
    unsigned bit;
    const char *name;
} jer_kind_names[] = {
    {A1JK_NULL, "null"}, {A1JK_FALSE, "false"}, {A1JK_TRUE, "true"},
    {A1JK_NUMBER, "number"}, {A1JK_STRING, "string"}, {A1JK_ARRAY, "array"},
};

/* The JSON member name of a component (X.697 27.3.2 a), 16.2). */
static char *
jer_wire_name(arg_t *arg, asn1p_expr_t *member) {
    const struct asn1p_jer_instruction *ins;
    if(member->jer_name) return strdup(member->jer_name);
    ins = jer_instruction_for_type(arg, member, A1J_NAME);
    if(ins && !ins->negate && ins->changes)
        return jer_renamed_identifier(member->Identifier, ins->changes->casing,
                                      ins->changes->literal);
    return strdup(member->Identifier);
}

/* Whether a component named like that is in the set or sequence type. */
static int
jer_has_wire_name(arg_t *arg, asn1p_expr_t *type, const char *name) {
    asn1p_expr_t *member;
    TQ_FOR(member, &type->members, next) {
        char *other;
        int same;
        if(member->expr_type == A1TC_EXTENSIBLE || !member->Identifier) continue;
        other = jer_wire_name(arg, member);
        if(!other) return 1;
        same = !strcmp(other, name);
        free(other);
        if(same) return 1;
    }
    return 0;
}

/* X.697 19.2.3: a mandatory component of a that b has no component of. */
static int
jer_distinguishes(arg_t *arg, asn1p_expr_t *a, asn1p_expr_t *b) {
    asn1p_expr_t *member;
    TQ_FOR(member, &a->members, next) {
        char *name;
        int found;
        if(member->expr_type == A1TC_EXTENSIBLE || !member->Identifier) continue;
        if(member->marker.flags & (EM_OPTIONAL | EM_DEFAULT)) continue;
        name = jer_wire_name(arg, member);
        if(!name) return 1;
        found = jer_has_wire_name(arg, b, name);
        free(name);
        if(!found) return 1;
    }
    return 0;
}

/* X.697 19.2: the restrictions of the final UNWRAPPED instruction. */
static int
jer_check_unwrapped(arg_t *arg, asn1p_expr_t *expr, asn1p_expr_t *terminal) {
    asn1p_expr_t *member;
    struct jer_kinds_ctx kc;
    const char *what = expr->Identifier ? expr->Identifier : "contained type";
    size_t count = 0, n = 0, i, j;
    unsigned seen_kinds = 0;
    size_t objects = 0;
    asn1p_expr_t **object_alt = NULL;
    int result = 0;

    memset(&kc, 0, sizeof(kc));
    if(terminal->expr_type != ASN_CONSTR_CHOICE) {
        FATAL("UNWRAPPED on %s at line %d requires a CHOICE type (X.697 19.2.1)",
              what, expr->_lineno);
        return -1;
    }
    TQ_FOR(member, &terminal->members, next)
        if(member->expr_type != A1TC_EXTENSIBLE) count++;
    free(expr->jer_alt_kinds);
    expr->jer_alt_kinds = calloc(count + 1, sizeof(*expr->jer_alt_kinds));
    object_alt = calloc(count + 1, sizeof(*object_alt));
    if(!expr->jer_alt_kinds || !object_alt) {
        free(object_alt);
        return -1;
    }
    expr->jer_alt_count = count;

    TQ_FOR(member, &terminal->members, next) {
        asn1p_expr_t *mterm;
        unsigned kinds;
        if(member->expr_type == A1TC_EXTENSIBLE) continue;
        memset(&kc, 0, sizeof(kc));
        kc.stack[kc.depth++] = terminal;
        kinds = jer_kinds(arg, member, &kc);
        expr->jer_alt_kinds[n++] = kinds;
        if(jer_is_open_type(member)) {
            FATAL("UNWRAPPED choice %s at line %d has the open type alternative %s "
                  "(X.697 19.2.4)", what, expr->_lineno,
                  member->Identifier ? member->Identifier : "?");
            result = -1;
            continue;
        }
        mterm = asn1f_find_terminal_type(arg, member);
        if(mterm && mterm->expr_type == ASN_CONSTR_CHOICE
           && jer_form_for_type(arg, member, A1J_UNWRAPPED) == A1J_BASE64_ENABLE
           && jer_is_extensible(mterm)) {
            FATAL("UNWRAPPED choice %s at line %d has the extensible UNWRAPPED "
                  "choice alternative %s (X.697 19.2.4)", what, expr->_lineno,
                  member->Identifier ? member->Identifier : "?");
            result = -1;
            continue;
        }
        /* 19.2.2: at most one alternative of each kind of JSON value */
        for(i = 0; i < sizeof(jer_kind_names) / sizeof(jer_kind_names[0]); i++) {
            if((kinds & jer_kind_names[i].bit)
               && (seen_kinds & jer_kind_names[i].bit)) {
                FATAL("UNWRAPPED choice %s at line %d has two alternatives that "
                      "produce a JSON %s, one is %s (X.697 19.2.2)", what,
                      expr->_lineno, jer_kind_names[i].name,
                      member->Identifier ? member->Identifier : "?");
                result = -1;
            }
        }
        seen_kinds |= kinds & ~A1JK_OBJECT;
        if(kinds & A1JK_OBJECT) object_alt[objects++] = member;
    }

    /* 19.2.3: several object alternatives must be told apart by names */
    if(objects > 1 && !result) {
        for(i = 0; i < objects && !result; i++) {
            asn1p_expr_t *mi = asn1f_find_terminal_type(arg, object_alt[i]);
            if(!mi || (mi->expr_type != ASN_CONSTR_SEQUENCE
                       && mi->expr_type != ASN_CONSTR_SET)
               || jer_is_extensible(mi)
               || jer_kinds(arg, object_alt[i], &kc) != A1JK_OBJECT) {
                FATAL("UNWRAPPED choice %s at line %d: the alternative %s is one of "
                      "several that produce a JSON object, it must be a SEQUENCE "
                      "or SET without an extension marker (X.697 19.2.3)", what,
                      expr->_lineno, object_alt[i]->Identifier ? object_alt[i]->Identifier : "?");
                result = -1;
            }
        }
        for(i = 0; i < objects && !result; i++) {
            for(j = i + 1; j < objects && !result; j++) {
                asn1p_expr_t *a = asn1f_find_terminal_type(arg, object_alt[i]);
                asn1p_expr_t *b = asn1f_find_terminal_type(arg, object_alt[j]);
                if(!jer_distinguishes(arg, a, b) && !jer_distinguishes(arg, b, a)) {
                    FATAL("UNWRAPPED choice %s at line %d: the alternatives %s and %s "
                          "both produce a JSON object, and neither has a mandatory "
                          "component whose JSON member name the other lacks "
                          "(X.697 19.2.3)", what, expr->_lineno,
                          object_alt[i]->Identifier ? object_alt[i]->Identifier : "?",
                          object_alt[j]->Identifier ? object_alt[j]->Identifier : "?");
                    result = -1;
                }
            }
        }
    }
    free(object_alt);
    return result;
}

/* X.697 14.2: the restrictions of the final ARRAY instruction. */
static int
jer_check_array_members(arg_t *arg, asn1p_expr_t *expr, asn1p_expr_t *type,
                        int in_group, int *additions) {
    asn1p_expr_t *member;
    int result = 0;
    const char *what = expr->Identifier ? expr->Identifier : "contained type";
    TQ_FOR(member, &type->members, next) {
        int restricted;
        struct jer_kinds_ctx kc;
        asn1p_expr_t *mterm;
        if(member->expr_type == A1TC_EXTENSIBLE) {
            if(!in_group) (*additions)++;
            continue;
        }
        if(asn1f_is_ext_group(member)) {
            if(jer_check_array_members(arg, expr, member, 1, additions))
                result = -1;
            continue;
        }
        restricted = in_group || (*additions == 1)
                     || (member->marker.flags & (EM_OPTIONAL | EM_DEFAULT));
        if(!restricted) continue;
        memset(&kc, 0, sizeof(kc));
        if(jer_is_open_type(member)) {
            FATAL("ARRAY on %s at line %d: the component %s that can be absent is "
                  "an open type (X.697 14.2)", what, expr->_lineno,
                  member->Identifier ? member->Identifier : "?");
            result = -1;
            continue;
        }
        mterm = asn1f_find_terminal_type(arg, member);
        if(mterm && mterm->expr_type == ASN_CONSTR_CHOICE
           && jer_form_for_type(arg, member, A1J_UNWRAPPED) == A1J_BASE64_ENABLE
           && jer_is_extensible(mterm)) {
            FATAL("ARRAY on %s at line %d: the component %s that can be absent is "
                  "an extensible UNWRAPPED choice (X.697 14.2)", what,
                  expr->_lineno, member->Identifier ? member->Identifier : "?");
            result = -1;
            continue;
        }
        if(jer_kinds(arg, member, &kc) & A1JK_NULL) {
            FATAL("ARRAY on %s at line %d: the component %s that can be absent "
                  "produces the JSON token null for one of its values (X.697 14.2)",
                  what, expr->_lineno,
                  member->Identifier ? member->Identifier : "?");
            result = -1;
        }
    }
    return result;
}

static int
jer_check_array(arg_t *arg, asn1p_expr_t *expr, asn1p_expr_t *terminal) {
    int additions = 0;
    if(terminal->expr_type != ASN_CONSTR_SEQUENCE) {
        FATAL("ARRAY on %s at line %d requires a SEQUENCE type (X.697 14.2)",
              expr->Identifier ? expr->Identifier : "contained type", expr->_lineno);
        return -1;
    }
    return jer_check_array_members(arg, expr, terminal, 0, &additions);
}

/* X.697 17.2: the restrictions of the final OBJECT instruction. */
static int
jer_check_object(arg_t *arg, asn1p_expr_t *expr, asn1p_expr_t *terminal) {
    const char *what = expr->Identifier ? expr->Identifier : "contained type";
    asn1p_expr_t *component, *pair, *member, *key, *keyterm;
    size_t count = 0;

    if(terminal->expr_type != ASN_CONSTR_SET_OF) {
        FATAL("OBJECT on %s at line %d requires a SET OF type (X.697 17.2)", what,
              expr->_lineno);
        return -1;
    }
    component = TQ_FIRST(&terminal->members);
    pair = component ? asn1f_find_terminal_type(arg, component) : NULL;
    if(!pair || pair->expr_type != ASN_CONSTR_SEQUENCE) {
        FATAL("OBJECT on %s at line %d requires a SET OF whose component is a "
              "SEQUENCE type (X.697 17.2)", what, expr->_lineno);
        return -1;
    }
    key = NULL;
    TQ_FOR(member, &pair->members, next) {
        if(member->expr_type == A1TC_EXTENSIBLE || asn1f_is_ext_group(member)) {
            FATAL("OBJECT on %s at line %d: the SEQUENCE component of the SET OF has "
                  "an extension marker (X.697 17.2)", what, expr->_lineno);
            return -1;
        }
        if(!count++) key = member;
        if(member->marker.flags & (EM_OPTIONAL | EM_DEFAULT)) {
            FATAL("OBJECT on %s at line %d: the component %s of the SEQUENCE is "
                  "OPTIONAL or DEFAULT (X.697 17.2)", what, expr->_lineno,
                  member->Identifier ? member->Identifier : "?");
            return -1;
        }
    }
    if(count != 2) {
        FATAL("OBJECT on %s at line %d: the SEQUENCE component of the SET OF must "
              "have two components, not %d (X.697 17.2)", what, expr->_lineno,
              (int)count);
        return -1;
    }
    keyterm = asn1f_find_terminal_type(arg, key);
    if(!keyterm) return 0;
    switch(keyterm->expr_type) {
    case ASN_STRING_IA5String:
    case ASN_STRING_ISO646String:
    case ASN_STRING_VisibleString:
    case ASN_STRING_NumericString:
    case ASN_STRING_PrintableString:
    case ASN_STRING_BMPString:
    case ASN_STRING_UniversalString:
    case ASN_STRING_UTF8String:
    case ASN_BASIC_ENUMERATED:
        return 0;
    default:
        FATAL("OBJECT on %s at line %d: the first component %s of the SEQUENCE must "
              "be a string type (IA5String, ISO646String, VisibleString, "
              "NumericString, PrintableString, BMPString, UniversalString or "
              "UTF8String) or ENUMERATED (X.697 17.2)", what, expr->_lineno,
              key->Identifier ? key->Identifier : "?");
        return -1;
    }
}

static int
jer_check_forms(arg_t *arg, asn1p_expr_t *expr, asn1p_expr_t *terminal) {
    expr->jer_unwrapped_final = jer_form_for_type(arg, expr, A1J_UNWRAPPED);
    expr->jer_array_final = jer_form_for_type(arg, expr, A1J_ARRAY);
    expr->jer_object_final = jer_form_for_type(arg, expr, A1J_OBJECT);
    if(expr->jer_unwrapped_final == A1J_BASE64_ENABLE
       && jer_check_unwrapped(arg, expr, terminal))
        return -1;
    if(expr->jer_array_final == A1J_BASE64_ENABLE
       && jer_check_array(arg, expr, terminal))
        return -1;
    if(expr->jer_object_final == A1J_BASE64_ENABLE
       && jer_check_object(arg, expr, terminal))
        return -1;
    return 0;
}

static int
asn1f_fix_jer(arg_t *arg) {
    asn1p_expr_t *expr = arg->expr;
    asn1p_expr_t *terminal;
    if(expr->meta_type != AMT_TYPE && expr->meta_type != AMT_TYPEREF)
        return 0;
    terminal = asn1f_find_terminal_type(arg, expr);
    /* An opaque external type cannot be checked here. */
    if(!terminal) return 0;
    expr->jer_base64_final = jer_base64_for_type(arg, expr);
    if(expr->jer_base64_final == A1J_BASE64_ENABLE
       && terminal->expr_type != ASN_BASIC_OCTET_STRING) {
        FATAL("BASE64 on %s at line %d requires OCTET STRING (X.697 15.2)",
              expr->Identifier ? expr->Identifier : "contained type", expr->_lineno);
        return -1;
    }
    if((expr->expr_type == ASN_CONSTR_SEQUENCE || expr->expr_type == ASN_CONSTR_SET
        || expr->expr_type == ASN_CONSTR_CHOICE) && !asn1f_is_ext_group(expr)) {
        genhash_t *names = genhash_new(cmpf_string, hashf_string, NULL, NULL);
        int result;
        if(!names) return -1;
        result = jer_collect_member_names(arg, expr, names);
        genhash_destroy(names);
        if(result) return -1;
    }
    if(jer_resolve_text(arg, expr, terminal)) return -1;
    if(jer_check_forms(arg, expr, terminal)) return -1;
    return check_jer_contents(arg, expr->constraints);
}

/*
 * X.683 8.10: in a parameterized assignment the right side of the "::=" shall
 * not consist solely of a DummyReference. A constraint or a tag in front of
 * the dummy (X (0..5), [1] X) makes the right side more than the dummy.
 */
static int
asn1f_check_dummy_only_rhs(arg_t *arg, asn1p_expr_t *expr) {
	const asn1p_ref_t *ref = NULL;
	int i;

	if(expr->meta_type == AMT_TYPEREF
	   && expr->expr_type == A1TC_REFERENCE
	   && !expr->constraints && !expr->rhs_pspecs
	   && expr->tag.tag_class == TC_NOCLASS
	   && TQ_FIRST(&expr->members) == NULL)
		ref = expr->reference;
	else if((expr->meta_type == AMT_VALUE || expr->meta_type == AMT_OBJECT)
	   && expr->value && expr->value->type == ATV_REFERENCED
	   && !expr->value->pspecs && !expr->value->charlist_actuals)
		ref = expr->value->value.reference;
	if(!ref || ref->comp_count != 1) return 0;
	for(i = 0; i < expr->lhs_params->params_count; i++) {
		if(!strcmp(expr->lhs_params->params[i].argument,
		           ref->components[0].name)) {
			FATAL("The right side of the parameterized assignment %s "
			      "at line %d is only the dummy reference %s "
			      "(X.683 8.10)",
			      expr->Identifier, expr->_lineno,
			      ref->components[0].name);
			return -1;
		}
	}
	return 0;
}

/* A set made of an actual parameter or of an expression (X.682 10.3) */
static int
is_hoisted_set(const asn1p_expr_t *expr) {
	return expr->meta_type == AMT_VALUESET && !expr->lhs_params
		&& expr->Identifier
		&& !strncmp(expr->Identifier, "ObjectSet-", 10);
}

static int
phase_1_1(arg_t *arg, int first_name) {
	asn1p_expr_t *expr = arg->expr;
	int rvalue = 0;
	int ret;

	if(expr->lhs_params && expr->spec_index == -1) {
		if(asn1f_check_dummy_only_rhs(arg, expr))
			return -1;
		return asn1f_check_dummy_tags(arg, expr, expr->lhs_params);
	}
	if(A1F_IS_SPEC_ROOT(expr) || is_hoisted_set(expr)
	   || is_made_actual(expr))
		expr->_mark |= A1F_SPEC_PHASE1;

	/* SelectionType (X.680 30), before the type is looked at */
	ret = asn1f_recurse_expr(arg, asn1f_fix_selection);
	RET2RVAL(ret, rvalue);
	if(ret < 0) return rvalue;

	/* ParameterizedValue p{ actuals } (X.683 9.2) written in the tree */
	ret = asn1f_recurse_expr(arg, asn1f_expand_value_instances);
	RET2RVAL(ret, rvalue);

	/* Check whether this type is a duplicate */
	if(!first_name && !expr->lhs_params) {
		ret = asn1f_check_duplicate(arg);
		RET2RVAL(ret, rvalue);
	}

	DEBUG("=== Now processing \"%s\" (%d/0x%x) at line %d ===",
		expr->Identifier, expr->meta_type, expr->expr_type,
		expr->_lineno);
	assert(expr->meta_type != AMT_INVALID);

	ret = asn1f_recurse_expr(arg, asn1f_fix_object_field_type);
	RET2RVAL(ret, rvalue);
	if(ret < 0) return rvalue;

	/*
	 * 2.1 Pre-process simple types (ENUMERATED, INTEGER, etc).
	 */
	ret = asn1f_recurse_expr(arg, asn1f_fix_simple);
	RET2RVAL(ret, rvalue);

	/*
	 * 2.5.4
	 */
	ret = asn1f_recurse_expr(arg, asn1f_fix_dereference_types);
	RET2RVAL(ret, rvalue);

	/*
	 * Fix tagging of top-level types.
	 */
	ret = asn1f_fix_constr_tag(arg, 1);
	RET2RVAL(ret, rvalue);

	/*
	 * 2.[234] Process SEQUENCE/SET/CHOICE types.
	 */
	ret = asn1f_recurse_expr(arg, asn1f_fix_constructed);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(arg, asn1f_check_constr_identifiers);
	RET2RVAL(ret, rvalue);

	/*
	 * 2.5.5
	 */
	ret = asn1f_recurse_expr(arg, asn1f_fix_dereference_values);
	RET2RVAL(ret, rvalue);

	/*
	 * Resolve references in constraints.
	 */
	ret = asn1f_recurse_expr(arg, asn1f_resolve_constraints);
	RET2RVAL(ret, rvalue);

	/*
	 * Parse class information object sets.  Not the specialization of a
	 * parameterized object, whose text still names the dummy references:
	 * the object which is used has the actual parameters written in
	 * (X.683 9.8), and is read where it is.
	 */
	if(!(expr->spec_index >= 0 && expr->meta_type == AMT_VALUE
	     && expr->value && expr->value->type == ATV_UNPARSED
	     && expr->value->charlist_actuals)) {
		ret = asn1f_parse_class_object(arg);
		RET2RVAL(ret, rvalue);
	}

	/*
	 * 6. INTEGER value processed at 2.5.4.
	 */

	return rvalue;
}

static int
asn1f_fix_simple(arg_t *arg) {
	int rvalue = 0;
	int ret;

	ret = asn1f_fix_enum(arg);
	RET2RVAL(ret, rvalue);

	ret = asn1f_fix_integer(arg);
	RET2RVAL(ret, rvalue);

	return rvalue;
}

static int
asn1f_fix_constructed(arg_t *arg) {
	int rvalue = 0;
	int ret;

	switch(arg->expr->expr_type) {
	case ASN_CONSTR_SEQUENCE:
	case ASN_CONSTR_SET:
	case ASN_CONSTR_CHOICE:
		break;
	case ASN_CONSTR_SEQUENCE_OF:
	case ASN_CONSTR_SET_OF:
		/* Fix tagging of the element */
		return asn1f_fix_constr_tag(arg, 0);
	default:
		return 0;
	}

	/* Check identifier distinctness */
	ret = asn1f_check_unique_expr(arg);
	RET2RVAL(ret, rvalue);

	/* Fix extensibility */
	ret = asn1f_fix_constr_ext(arg);
	RET2RVAL(ret, rvalue);

	/* Fix tagging */
	ret = asn1f_fix_constr_tag(arg, 0);
	RET2RVAL(ret, rvalue);

	/* Import COMPONENTS OF stuff */
	ret = asn1f_pull_components_of(arg);
	RET2RVAL(ret, rvalue);

	return rvalue;
}

static int
asn1f_resolve_constraints(arg_t *arg) {
	asn1p_expr_t *top_parent;
	asn1p_expr_type_e etype;
	int rvalue = 0;
	int ret;

	top_parent = asn1f_find_terminal_type(arg, arg->expr);
	if(top_parent)
		etype = top_parent->expr_type;
	else	etype = A1TC_INVALID;

	DEBUG("(%s)", arg->expr->Identifier);

    ret = asn1constraint_resolve(arg, arg->expr->constraints, etype, 0);
    RET2RVAL(ret, rvalue);

	return rvalue;
}

/*
 * The DEFAULT of a member is a value of the member's type with its subtype
 * constraints (X.680 25.12), so a DEFAULT that is not written as a value of
 * the type, or that lies outside the constraint, is an error. Judged for
 * INTEGER, REAL, OCTET STRING, BIT STRING and character string types (whole
 * constraint, 51.2 - 51.7); only what is understood is judged: a part that is
 * not a plain value, range, SIZE or FROM, leaves the DEFAULT accepted; an
 * extension marker adds no value (X.680 50.2 NOTE 6). An instance of a parameterized
 * type is judged as the member it became.
 */
static int
default_utf8_chars(const asn1p_value_t *dv) {
	int i, n = 0;
	for(i = 0; i < dv->value.string.size; i++)
		if((dv->value.string.buf[i] & 0xC0) != 0x80) n++;
	return n;
}

static const char *skip_value_space(const char *, const char *);

/*
 * The number of component values of a SEQUENCE OF / SET OF DEFAULT written
 * in braces: the top-level comma separated items (not inside quotes, braces
 * or brackets). -1 when the text is not understood.
 */
static int
default_brace_count(const asn1p_value_t *dv) {
	const uint8_t *p = dv->value.string.buf;
	const uint8_t *e;
	int depth = 0, instr = 0, inq = 0, n = 0, any = 0;

	if(!p || dv->value.string.size < 2)
		return -1;
	e = p + dv->value.string.size;
	while(p < e && isspace(*p)) p++;
	while(e > p && isspace(e[-1])) e--;
	if(e - p < 2 || *p != '{' || e[-1] != '}')
		return -1;
	for(p++, e--; p < e; p++) {
		if(instr) { if(*p == '"') instr = 0; continue; }
		if(inq) { if(*p == '\'') inq = 0; continue; }
		/* A comment separates, a comma in it does not (X.680 12.6) */
		const uint8_t *next = (const uint8_t *)skip_value_space(
			(const char *)p, (const char *)e);
		if(next != p) { p = next - 1; continue; }
		if(*p == '"') { instr = 1; any = 1; }
		else if(*p == '\'') { inq = 1; any = 1; }
		else if(*p == '{' || *p == '(' || *p == '[') { depth++; any = 1; }
		else if(*p == '}' || *p == ')' || *p == ']') depth--;
		else if(*p == ',' && depth == 0) {
			if(!any) return -2;
			n++; any = 0;
		} else if(!isspace(*p)) any = 1;
	}
	if(depth || instr || inq)
		return -1;
	if(any) n++;
	else if(n) return -2;	/* a comma at the end */
	return n;
}

/*
 * The number of a REAL DEFAULT { mantissa M, base B, exponent E } (X.680
 * 21.5, 21.6, kept as opaque text): M x B^E, base 2 or 10, M not zero.
 * 1 and the value (and, when a double does not hold it exactly, its exact
 * value: for base 10 the decimal text in *text, malloc'ed; for base 2 the
 * signed mantissa digits in *b2m, malloc'ed, and the exponent in *b2e, which
 * the subtype check reads exactly: the text of E, any number of digits),
 * 0 if it is not that notation, -1 if it cannot be judged.
 */
int
asn1f_real_mantissa_value(const asn1p_value_t *dv, double *out, char **text,
		char **b2m, char **b2e) {
	static const char *const names[3] = { "mantissa", "base", "exponent" };
	long long v[3] = { 0, 0, 0 };
	const char *b = (const char *)dv->value.string.buf;
	const char *x = b + dv->value.string.size;
	const char *mstart = NULL;
	size_t mlen = 0;
	int mneg = 0;
	int i;
	double d;
	const char *estart = NULL;	/* the digits of an exponent of more than 17 */
	size_t elen = 0;
	int eneg = 0;

	*text = NULL;
	*b2m = NULL;
	*b2e = NULL;
#define	SKIPWS	while(b < x && (*b == ' ' || *b == '\t' || *b == '\r' || *b == '\n')) b++
	SKIPWS;
	if(b == x || *b != '{') return 0;
	b++;
	for(i = 0; i < 3; i++) {
		size_t l = strlen(names[i]);
		int neg = 0, nd = 0;
		long long u = 0;
		SKIPWS;
		if(i) {
			if(b == x || *b != ',') return 0;
			b++;
			SKIPWS;
		}
		if((size_t)(x - b) < l || memcmp(b, names[i], l)) return 0;
		b += l;
		SKIPWS;
		if(b < x && *b == '-') { neg = 1; b++; SKIPWS; }
		if(i == 0) {
			/* the mantissa is any integer (X.680 21.5): its digits as text */
			mstart = b;
			while(b < x && *b >= '0' && *b <= '9') { b++; nd++; }
			mlen = (size_t)nd;
			mneg = neg;
			v[0] = 0;
			for(; mstart < b; mstart++)
				if(*mstart != '0') { v[0] = 1; break; }
			mstart = b - mlen;
		} else if(i == 2) {
			const char *z = b, *s0;
			while(z < x && *z >= '0' && *z <= '9') z++;
			for(s0 = b; s0 + 1 < z && *s0 == '0'; s0++) ;
			nd = (int)(z - b);
			if(z - s0 > 17) {
				/* its digits are the value (base 10), or too large to be judged */
				estart = s0;
				elen = (size_t)(z - s0);
				eneg = neg;
				v[2] = 0;
			} else {
				for(; b < z; b++) u = u * 10 + (*b - '0');
				v[2] = neg ? -u : u;
			}
			b = z;
		} else {
			while(b < x && *b >= '0' && *b <= '9') {
				if(u > 100000000000000000LL) return 0;
				u = u * 10 + (*b - '0');
				b++; nd++;
			}
			v[i] = neg ? -u : u;
		}
		if(!nd) return 0;
	}
	SKIPWS;
	if(b == x || *b != '}') return 0;
#undef	SKIPWS
	if((v[1] != 2 && v[1] != 10) || v[0] == 0) return 0;
	{
		/*
		 * M x B^E exactly: a double only when that is exact, else the
		 * digits (text), so a value beyond a double or with more
		 * digits than a double holds is judged as it is (X.680 21.3).
		 */
		char *t = malloc(mlen + 48);
		if(!t) return 0;
		snprintf(t, mlen + 48, "%s%.*s", mneg ? "-" : "", (int)mlen, mstart);
		if(v[1] == 10) {
			char *dt = malloc(mlen + elen + 48);
			if(!dt) { free(t); return 0; }
			if(estart)
				snprintf(dt, mlen + elen + 48, "%sE%s%.*s", t,
					eneg ? "-" : "", (int)elen, estart);
			else
				snprintf(dt, mlen + 48, "%sE%lld", t, v[2]);
			d = strtod(dt, NULL);
			if(mlen > 15 || d - d != 0.0 || d == 0.0) {
				*text = dt;
				d = asn1p_value_real_clamp(dt, d);
			} else {
				free(dt);
			}
		} else {
			/*
			 * base 2: the exponent is any integer (X.680 21.5); the
			 * value is kept as M and E, both as text of any length
			 */
			int beyond;
			char *et = malloc((estart ? elen : 1) + 24);
			if(!et) { free(t); return -1; }
			if(estart)
				snprintf(et, elen + 24, "%s%.*s", eneg ? "-" : "",
					(int)elen, estart);
			else
				snprintf(et, 24, "%lld", v[2]);
			beyond = asn1p_real2_to_double(t, et, &d);
			if(beyond == 2) { free(t); free(et); return -1; }
			/* always kept: the base 2 value is another value than the base 10 one */
			*b2m = t;
			t = NULL;
			*b2e = et;
		}
		free(t);
	}
	*out = d;
	return 1;
}

/*
 * The instance of a parameterized value (set) assignment as it is written in
 * the use: "rep { 3, Li (SIZE (1)) }", not the name "rep_P0" that the
 * compiler gives it (X.683 9.2, 9.7).
 */
static const char *
value_instance_name(const asn1p_expr_t *top, char *buf, size_t size) {
	abuf *ab = abuf_new();
	const asn1p_expr_t *ap;
	int first = 1;

	if(!ab) return top->Identifier;
	abuf_str(ab, top->Identifier);
	abuf_str(ab, " {");
	if(top->rhs_pspecs) {
		TQ_FOR(ap, &top->rhs_pspecs->members, next) {
			abuf_str(ab, first ? " " : ", ");
			first = 0;
			if(ap->meta_type == AMT_VALUE && ap->value)
				abuf_str(ab, asn1f_printable_value(ap->value));
			else {
				abuf *tb = abuf_new();
				const char *tt;
				if(!tb) continue;
				asn1print_type_append(tb, (asn1p_expr_t *)(uintptr_t)ap);
				tt = tb->buffer ? tb->buffer : "";
				while(isspace((unsigned char)*tt)) tt++;
				abuf_str(ab, tt);
				abuf_free(tb);
			}
		}
	}
	abuf_str(ab, " }");
	snprintf(buf, size, "%s", ab->buffer ? ab->buffer : "");
	abuf_free(ab);
	return buf;
}

static int
is_value_instance(const asn1p_expr_t *top) {
	return top->spec_index >= 0 && top->Identifier && top->lhs_params
	       && (top->meta_type == AMT_VALUE || top->meta_type == AMT_VALUESET);
}

/*
 * " in the instance X" for a member of an instance of a parameterized type,
 * so the message names what made the DEFAULT wrong.
 */
static const char *
default_instance_of(const asn1p_expr_t *expr, char *buf, size_t size) {
	const asn1p_expr_t *top = expr;
	char name[120];
	while(top->parent_expr) top = top->parent_expr;
	if(top->spec_index < 0 || !top->Identifier) return "";
	if(is_value_instance(top)) {
		snprintf(buf, size, " (the instance %s of the parameterized "
			"value assignment %s, actual parameters at line %d)",
			value_instance_name(top, name, sizeof(name)),
			top->Identifier,
			top->rhs_pspecs ? top->rhs_pspecs->_lineno : top->_lineno);
		return buf;
	}
	snprintf(buf, size, " (a member of the instance %s_P%d of the "
		"parameterized type %s, actual parameters at line %d)",
		top->Identifier, top->spec_index, top->Identifier,
		top->rhs_pspecs ? top->rhs_pspecs->_lineno : top->_lineno);
	return buf;
}

/*
 * The value of an instance of a parameterized value assignment is the text
 * of the template, in which a parameter is still a name (the use of the
 * assignment has the actual values, X.683 9.2, 9.7). A member of it cannot be
 * compared with the constraint of its type before the names are replaced.
 */
static int
value_has_dummy_name(const asn1p_expr_t *expr, const asn1p_value_t *dv) {
	const asn1p_expr_t *top = expr;
	const char *t;
	size_t n, i, j;
	int k;
	while(top->parent_expr) top = top->parent_expr;
	if(top->spec_index < 0 || !top->lhs_params
	   || dv->type != ATV_UNPARSED || !dv->value.string.buf)
		return 0;
	t = (const char *)dv->value.string.buf;
	n = (size_t)dv->value.string.size;
	for(i = 0; i < n; i++) {
		if(t[i] == '"') {
			for(i++; i < n && t[i] != '"'; i++) ;
			continue;
		}
		if(!isalpha((unsigned char)t[i])
		   || (i && (isalnum((unsigned char)t[i - 1]) || t[i - 1] == '-')))
			continue;
		for(j = i; j < n && (isalnum((unsigned char)t[j]) || t[j] == '-'); j++)
			;
		for(k = 0; k < top->lhs_params->params_count; k++) {
			const char *a = top->lhs_params->params[k].argument;
			if(a && strlen(a) == j - i && !memcmp(a, t + i, j - i))
				return 1;
		}
		i = j - 1;
	}
	return 0;
}

/*
 * The text of a value of an instance of a parameterized value assignment for
 * a message: the dummy references of the template are replaced by the actual
 * parameters of the use (X.683 9.7), as the value of the instance is.
 */
static const char *
instance_value_text(const asn1p_expr_t *expr, asn1p_value_t *dv, char *buf,
		    size_t size) {
	const asn1p_expr_t *top = expr;
	const char *t;
	size_t n, i, j;
	abuf *ab;
	while(top->parent_expr) top = top->parent_expr;
	if(!is_value_instance(top) || !top->rhs_pspecs
	   || !value_has_dummy_name(expr, dv))
		return asn1f_printable_value(dv);
	ab = abuf_new();
	if(!ab) return asn1f_printable_value(dv);
	t = (const char *)dv->value.string.buf;
	n = (size_t)dv->value.string.size;
	for(i = 0; i < n; i++) {
		if(t[i] == '"') {
			for(j = i + 1; j < n && t[j] != '"'; j++) ;
			abuf_add_bytes(ab, t + i, (j < n ? j + 1 : n) - i);
			i = j;
			continue;
		}
		if(isalpha((unsigned char)t[i])
		   && !(i && (isalnum((unsigned char)t[i - 1]) || t[i - 1] == '-'))) {
			const asn1p_expr_t *ap = TQ_FIRST(&top->rhs_pspecs->members);
			const asn1p_expr_t *hit = NULL;
			int k;
			for(j = i; j < n && (isalnum((unsigned char)t[j])
					     || t[j] == '-'); j++)
				;
			for(k = 0; k < top->lhs_params->params_count && ap;
			    k++, ap = TQ_NEXT(ap, next)) {
				const char *a = top->lhs_params->params[k].argument;
				if(a && strlen(a) == j - i && !memcmp(a, t + i, j - i)
				   && (top->lhs_params->params[k].governor
				       || top->lhs_params->params[k].governor_expr)
				   && ap->meta_type == AMT_VALUE && ap->value)
					hit = ap;
			}
			if(hit)
				abuf_str(ab, asn1f_printable_value(hit->value));
			else
				abuf_add_bytes(ab, t + i, j - i);
			i = j - 1;
			continue;
		}
		abuf_add_bytes(ab, t + i, 1);
	}
	snprintf(buf, size, "%s", ab->buffer ? ab->buffer : "");
	abuf_free(ab);
	return buf;
}

static int unbrace_value(const asn1p_value_t *, const char **, const char **);
static const char *skip_value_space(const char *, const char *);
static const char *value_identifier_end(const char *, const char *);
static int next_braced_value(const char **, const char *, const char **,
                            const char **);
static int named_bits_highest(const asn1p_expr_t *, const asn1p_value_t *,
                             asn1c_integer_t *);

/* Look up a component of the associated SEQUENCE in its original scope. */
static asn1p_expr_t *
real_component_reference(arg_t *arg, const asn1p_value_t *value,
                         const char *start, const char *end) {
	asn1p_module_t *module = value->unparsed_module
		? value->unparsed_module : arg->mod;
	const char *stop = value_identifier_end(start, end);
	const char *next = skip_value_space(stop, end);
	asn1p_expr_t *symbol = NULL;
	char *name;

	if(start == stop || !isalpha((unsigned char)*start)) return NULL;
	name = strndup(start, stop - start);
	if(!name) return NULL;
	if(next == end && value->charlist_actuals)
		symbol = asn1f_lookup_child(value->charlist_actuals, name);
	if(!symbol) {
		asn1p_ref_t *ref = asn1p_ref_new(arg->expr->_lineno, module);
		if(ref && !asn1p_ref_add_component(ref, name,
				next == end ? RLT_lowercase : RLT_UNKNOWN)) {
			if(next < end && *next == '.') {
				const char *local = skip_value_space(next + 1, end);
				stop = value_identifier_end(local, end);
				if(stop > local && skip_value_space(stop, end) == end) {
					char *part = strndup(local, stop - local);
					if(part && !asn1p_ref_add_component(ref, part, RLT_lowercase))
						next = end;
					free(part);
				}
			}
			if(next == end) symbol = asn1f_lookup_symbol(arg, NULL, ref);
		}
		asn1p_ref_free(ref);
		if(symbol) {
			asn1p_expr_t *type = asn1f_find_terminal_type(arg, symbol);
			if(!type || type->expr_type != ASN_BASIC_INTEGER) symbol = NULL;
		}
	}
	free(name);
	if(!symbol || !symbol->value) return NULL;
	if(symbol->value->type == ATV_REFERENCED) {
		symbol = asn1f_lookup_symbol(arg, NULL, symbol->value->value.reference);
		if(!symbol || symbol->meta_type != AMT_VALUE || !symbol->value)
			return NULL;
		symbol = asn1f_find_terminal_value(arg, symbol);
	}
	return symbol && symbol->value && symbol->value->type == ATV_INTEGER
		? symbol : NULL;
}

/* Replace references only when all three components can be read. Keep
 * already numeric values in their original notation. */
int
asn1f_resolve_real_components(arg_t *arg, asn1p_value_t *value) {
	static const char *const names[] = { "mantissa", "base", "exponent" };
	char numbers[3][48];
	const char *components[3];
	int lengths[3];
	const char *p, *end;
	int changed = 0;

	if(!unbrace_value(value, &p, &end)) return 0;
	for(int i = 0; i < 3; i++) {
		const char *start, *stop, *name_end;
		size_t len = strlen(names[i]);
		if(next_braced_value(&p, end, &start, &stop) != 1) return 0;
		name_end = value_identifier_end(start, stop);
		if((size_t)(name_end - start) != len || memcmp(start, names[i], len))
			return 0;
		start = skip_value_space(name_end, stop);
		if(start == stop) return 0;
		if(isalpha((unsigned char)*start)) {
			asn1p_expr_t *symbol = real_component_reference(arg, value,
			                                                start, stop);
			if(!symbol) return 0;
			lengths[i] = snprintf(numbers[i], sizeof(numbers[i]), "%s",
			                      asn1p_itoa(symbol->value->value.v_integer));
			components[i] = numbers[i];
			changed = 1;
		} else {
			components[i] = start;
			lengths[i] = stop - start;
		}
	}
	if(!changed || skip_value_space(p, end) != end) return 0;
	size_t size = (size_t)lengths[0] + lengths[1] + lengths[2] + 40;
	char *text = malloc(size);
	if(!text) return -1;
	int len = snprintf(text, size, "{ mantissa %.*s, base %.*s, exponent %.*s }",
	                   lengths[0], components[0], lengths[1], components[1],
	                   lengths[2], components[2]);
	free(value->value.string.buf);
	value->value.string.buf = (uint8_t *)text;
	value->value.string.size = len;
	return 0;
}

static int
extract_charlist_reference(arg_t *arg, const asn1p_value_t *list,
                           const asn1p_value_t *part, asn1p_expr_type_e etype,
                           const asn1p_paramlist_t *params, int depth,
                           char **buf, size_t *len, size_t *cap) {
    const asn1p_ref_t *ref = part->value.reference;
    if(ref->comp_count == 1 && ref->components[0].lex_type == RLT_lowercase) {
        const char *name = ref->components[0].name;
        if(list->charlist_actuals) {
            asn1p_expr_t *binding = asn1f_lookup_child(list->charlist_actuals, name);
            if(binding) {
                if(binding->value && binding->value->type == ATV_INTEGER)
                    return -3;
                return binding->module && binding->module != arg->mod
                    ? WITH_MODULE(binding->module, extract_string_value(
                        arg, binding->value, etype, depth, buf, len, cap))
                    : extract_string_value(arg, binding->value, etype, depth,
                                           buf, len, cap);
            }
        }
        for(int i = 0; params && i < params->params_count; i++) {
            if(strcmp(params->params[i].argument, name) == 0)
                return -1;
        }
    }
    return extract_string_value(arg, part, etype, depth, buf, len, cap);
}

/* "{ }", with nothing but white space and comments inside */
static int
empty_braces(const asn1p_value_t *v) {
    const char *p, *end;
    if(v->type != ATV_UNPARSED || !unbrace_value(v, &p, &end)) return 0;
    return skip_value_space(p, end) == end;
}

/* Parse one string list without changing its source notation. */
static int
extract_charlist(arg_t *arg, const asn1p_value_t *v, asn1p_expr_type_e etype,
                 const asn1p_paramlist_t *params, int depth, char **buf,
                 size_t *len, size_t *cap) {
    const char *p, *end;
    int unknown = 0;
    if(!unbrace_value(v, &p, &end)) return -3;
    do {
        asn1p_value_t part = {0};
        int ret;
        p = skip_value_space(p, end);
        if(p == end) return -3;
        if(*p == '"') {
            const char *chunk = ++p;
            size_t offset = *len;
            for(;;) {
                while(p < end && *p != '"') ++p;
                if(p == end) return -3;
                if(string_append(buf, len, cap, chunk, p - chunk)) return -1;
                ++p;
                if(p == end || *p != '"') break;
                chunk = p++;
            }
            *len = offset + asn1f_cstring_strip_lines(*buf + offset, *len - offset);
        } else if(*p == '{') {
            uint32_t coords[4], count = 0;
            do {
                uint32_t n = 0;
                p = skip_value_space(p + 1, end);
                if(count == 4 || p == end || *p < '0' || *p > '9')
                    return -3;
                do {
                    n = n * 10 + (*p++ - '0');
                    if(n > 255) return -3;
                } while(p < end && *p >= '0' && *p <= '9');
                coords[count++] = n;
                p = skip_value_space(p, end);
            } while(p < end && *p == ',');
            if(p == end || *p++ != '}') return -3;
            if(count == 2 && coords[0] <= 7 && coords[1] <= 15) {
                part.type = ATV_TUPLE;
                part.value.v_integer = (coords[0] << 4) | coords[1];
            } else if(count == 4 && coords[0] <= 127) {
                part.type = ATV_QUADRUPLE;
                part.value.v_integer = (coords[0] << 24) | (coords[1] << 16)
                                     | (coords[2] << 8) | coords[3];
            } else {
                return -3;
            }
            ret = extract_string_value(arg, &part, etype, depth + 1, buf,
                                       len, cap);
            if(ret == -2 || ret == -5) return ret;
            if(ret) unknown = 1;
        } else {
            const char *name_end = value_identifier_end(p, end);
            int lowercase = islower((unsigned char)*p);
            char *name;
            asn1p_ref_t *ref;
            if(name_end == p || !isalpha((unsigned char)*p)) return -3;
            ref = asn1p_ref_new(arg->expr->_lineno, arg->mod);
            if(!ref) return -1;
            name = strndup(p, name_end - p);
            if(!name) {
                asn1p_ref_free(ref);
                return -1;
            }
            ret = asn1p_ref_add_component(ref, name,
                lowercase ? RLT_lowercase : RLT_UNKNOWN);
            free(name);
            p = skip_value_space(name_end, end);
            if(!lowercase && (p == end || *p == ',')) {
                asn1p_ref_free(ref);
                return -3;
            }
            /* A ParameterizedValue is a DefinedValue. A ValueFromObject
             * is a separate ReferencedValue alternative (X.680 17.11). */
            if(!ret && p < end && *p == '{') {
                asn1p_ref_free(ref);
                return lowercase ? -1 : -3;
            }
            if(!ret && p < end && *p == '.' && lowercase) {
                asn1p_ref_free(ref);
                return -3;
            }
            if(!ret && p < end && *p == '.') {
                const char *name_start = skip_value_space(p + 1, end);
                if(name_start == end || !islower((unsigned char)*name_start)) {
                    asn1p_ref_free(ref);
                    return -3;
                }
                name_end = value_identifier_end(name_start, end);
                name = strndup(name_start, name_end - name_start);
                ret = !name || name_end == name_start
                    || asn1p_ref_add_component(ref, name, RLT_lowercase);
                free(name);
                p = skip_value_space(name_end, end);
                if(p < end && (*p == '.' || *p == '{')) {
                    asn1p_ref_free(ref);
                    return *p == '{' ? -1 : -3;
                }
            }
            part.type = ATV_REFERENCED;
            part.value.reference = ref;
            if(!ret)
                ret = extract_charlist_reference(arg, v, &part, etype, params,
                                                 depth + 1, buf, len, cap);
            asn1p_ref_free(ref);
            if(ret == -3 || ret == -4) return ret;
            if(ret) unknown = 1;
        }
        p = skip_value_space(p, end);
        if(p == end) return unknown ? -1 : 0;
    } while(*p++ == ',');
    return -3;
}

/* Return 1 with an owned string, 0 for unknown, -1 for the wrong governor,
 * -2 when the opaque text is not a character string list, -3 when it
 * names a value that is not defined: out then has that name in value.string
 * (owned), or -4 when it has a Quadruple outside the BMP for a BMPString. */
int
asn1f_charlist_string(arg_t *arg, const asn1p_value_t *v,
                      asn1p_expr_type_e etype, asn1p_value_t *out) {
    char *buf = NULL;
    size_t len = 0, cap = 0;
    const asn1p_paramlist_t *params = v->unparsed_module
        ? NULL : asn1p_get_namespace(arg->expr);
    int ret = v->unparsed_module && v->unparsed_module != arg->mod
        ? WITH_MODULE(v->unparsed_module, extract_charlist(
              arg, v, etype, params, 0, &buf, &len, &cap))
        : extract_charlist(arg, v, etype, params, 0, &buf, &len, &cap);

    if(ret == -5) {
        free(buf);
        return -4;
    }
    if(ret == -4 && buf) {
        out->type = ATV_STRING;
        out->value.string.buf = (uint8_t *)buf;
        out->value.string.size = (int)len;
        return -3;
    }
    if(ret || !buf) {
        free(buf);
        return ret == -2 ? -1 : ret == -3 ? -2 : 0;
    }
    out->type = ATV_STRING;
    out->value.string.buf = (uint8_t *)buf;
    out->value.string.size = (int)len;
    return 1;
}

/*
 * The text of the CharacterStringList v (X.680 41.8), written in the module
 * mod (in expr), for a value of the string type etype: an ATV_STRING value,
 * or NULL when v is no such list or its text is not known.
 */
asn1p_value_t *
asn1f_charlist_value(asn1p_t *asn, struct asn1_namespace_s *ns,
                     asn1p_module_t *mod, asn1p_expr_t *expr,
                     const asn1p_value_t *v, asn1p_expr_type_e etype) {
	arg_t arg;
	asn1p_value_t string;
	asn1p_value_t *nv;

	memset(&arg, 0, sizeof(arg));
	arg.asn = asn;
	arg.ns = ns;
	arg.mod = mod;
	arg.expr = expr;
	arg.eh = a1f_replace_me_with_proper_interface_arg.eh;
	arg.debug = a1f_replace_me_with_proper_interface_arg.debug;
	memset(&string, 0, sizeof(string));
	/*
	 * A list written in another module than the one of the namespace: its
	 * names are looked up there (X.680 14.4).
	 */
	asn1_namespace_t *own = NULL;
	asn1p_module_t *writer = v->unparsed_module ? v->unparsed_module : mod;
	if(ns && writer
	   && ns->elements[ns->elements_count - 1].u.space.module != writer) {
		own = asn1_namespace_new_from_module(writer, 1);
		if(own) arg.ns = own;
		arg.mod = writer;
	}
	int got = asn1f_charlist_string(&arg, v, etype, &string);
	if(own) asn1_namespace_free(own);
	if(got <= 0)
		return NULL;
	nv = asn1p_value_frombuf((char *)string.value.string.buf,
				 string.value.string.size, 1);
	free(string.value.string.buf);
	return nv;
}

/*
 * A restricted character string DEFAULT written as a CharacterStringList
 * (X.680 41.8, 25.12) is replaced by the quoted string of the same text, so
 * that the generators treat it like one. Returns 1 when it was replaced. The
 * fixed tree keeps the list as written (the -E output shows it).
 */
int
asn1f_default_charlist_to_string(asn1p_t *asn, struct asn1_namespace_s *ns,
                                 asn1p_module_t *mod, asn1p_expr_t *expr) {
	arg_t arg;
	asn1p_value_t *dv = expr->marker.default_value;
	asn1p_value_t *nv;
	asn1p_expr_t *tt;

	if(!dv || dv->type != ATV_UNPARSED)
		return 0;
	memset(&arg, 0, sizeof(arg));
	arg.asn = asn;
	arg.ns = ns;
	arg.mod = mod;
	arg.expr = expr;
	arg.eh = a1f_replace_me_with_proper_interface_arg.eh;
	arg.debug = a1f_replace_me_with_proper_interface_arg.debug;
	tt = asn1f_find_terminal_type(&arg, expr);
	if(!tt || !(tt->expr_type & ASN_STRING_MASK))
		return 0;
	nv = asn1f_charlist_value(asn, ns, mod, expr, dv, tt->expr_type);
	if(!nv)
		return 0;
	asn1p_value_free(dv);
	expr->marker.default_value = nv;
	return 1;
}

/*
 * The characters of the types with a fixed alphabet that the fixer knows
 * (X.680 41.2 Table 9, 41.4 Table 10, 41.1 Table 8): 0 for a character of
 * the alphabet, 1 for one outside it, -1 for a type it does not know.
 */
static int
builtin_alphabet_char(asn1p_expr_type_e etype, unsigned char c) {
    switch(etype) {
    case ASN_STRING_NumericString:
        return !(c == ' ' || (c >= '0' && c <= '9'));
    case ASN_STRING_PrintableString:
        return !(isalnum(c) && c < 0x80)
            && !(c && c < 0x80 && strchr(" '()+,-./:=?", c));
    case ASN_STRING_VisibleString:
    case ASN_STRING_ISO646String:
        return c < 0x20 || c > 0x7E;
    case ASN_STRING_IA5String:
        return c > 0x7F;
    default:
        return -1;
    }
}

/* NULL when the string has the characters of its type, or the type is unknown */
static const char *
builtin_alphabet_violation(asn1p_expr_type_e etype, const uint8_t *buf,
                           size_t len) {
    size_t i;
    if(!buf || builtin_alphabet_char(etype, 'a') < 0) return NULL;
    for(i = 0; i < len; i++) {
        if(builtin_alphabet_char(etype, buf[i]) > 0) {
            return etype == ASN_STRING_NumericString
                ? " (a NumericString has digits and spaces, X.680 41.2)"
                : etype == ASN_STRING_PrintableString
                ? " (a character outside the PrintableString characters, "
                  "X.680 41.4)"
                : etype == ASN_STRING_IA5String
                ? " (a character outside IA5String, X.680 41.1)"
                : " (a character outside VisibleString, X.680 41.1)";
        }
    }
    return NULL;
}

/* NULL means that the string satisfies the subtype, or its result is unknown. */
static const char *
string_subtype_violation(const asn1p_constraint_t *ct, const asn1p_value_t *v,
                         asn1p_expr_type_e etype) {
    int utf8 = string_uses_utf8(etype);
    const uint8_t *buf = v->value.string.buf;
    size_t len = v->value.string.size;
    asn1c_integer_t chars = utf8 ? default_utf8_chars(v) : v->value.string.size;
    const char *builtin = builtin_alphabet_violation(etype, buf, len);

    if(builtin) return builtin;
    if(!ct || !buf) return NULL;
    if(asn1constraint_size_in_subtype(ct, chars) == 0) return " (the SIZE)";
    if((utf8 ? asn1constraint_alphabet_utf8_in_subtype(ct, buf, len)
             : asn1constraint_alphabet_in_subtype(ct, buf, len)) == 0)
        return " (the permitted alphabet)";
    if(asn1constraint_string_in_subtype(ct, buf, len, utf8) == 0) return "";
    return NULL;
}

static int is_structured_value(asn1p_expr_type_e etype);
static int bit_or_octet_value_in_ct(const asn1p_constraint_t *gov_ct,
				    const asn1p_expr_t *gov_top,
				    const asn1p_value_t *v);
static int has_stray_comma(const asn1p_value_t *v);
static int check_struct_val_against_members(arg_t *arg, asn1p_expr_t *gov_top,
				 const asn1p_value_t *v,
				 asn1p_module_t *vs_mod, int lineno);
/* The path of the component that a structured value has wrong, for the message. */
static char value_fault_path[200];
/* The message of a SEQUENCE / SET value that names the wrong components. */
static char value_fault_msg[300];
/* Set while a DEFAULT is judged: the names of its components and a time component are left to the generator */
static int value_fault_constraints_only;
/* The value is the DEFAULT of a member of a type */
static int value_fault_in_member_default;
/* Set for an instance of a parameterized value assignment: its type is a parameter */
static int value_fault_no_names;
static void
value_fault_push(const char *name, size_t len) {
	size_t have = strlen(value_fault_path);
	if(!name || !len || len + have + 2 > sizeof(value_fault_path)) return;
	memmove(value_fault_path + len + (have ? 1 : 0), value_fault_path, have + 1);
	memcpy(value_fault_path, name, len);
	if(have) value_fault_path[len] = '.';
}
static int constr_val_satisfies_ct(arg_t *arg, asn1p_expr_t *gov_top,
				   const asn1p_constraint_t *gov_ct,
				   const asn1p_value_t *v,
				   asn1p_module_t *vs_mod, int lineno);
static asn1p_value_t *tuple_as_list(const asn1p_value_t *v);
static void _quiet_log(int severity, const char *fmt, ...);

/* The value which a value reference stands for; v itself where not found */
static const asn1p_value_t *
referenced_value(arg_t *arg, asn1p_module_t *mod, const asn1p_value_t *v) {
	const asn1p_value_t *t = v;
	int hops;
	for(hops = 0; t && t->type == ATV_REFERENCED && hops < 8; hops++) {
		arg_t quiet = *arg;
		asn1p_expr_t *sym;
		int saved = errno;
		if(t->pspecs) break;
		quiet.eh = _quiet_log;
		quiet.mod = mod ? mod : arg->mod;
		sym = asn1f_lookup_symbol(&quiet, NULL, t->value.reference);
		errno = saved;
		if(!sym || sym->meta_type != AMT_VALUE || sym->lhs_params) break;
		t = sym->value;
		mod = sym->module;
	}
	return t && t->type != ATV_REFERENCED ? t : v;
}

static int
asn1f_check_default_in_subtype_ex(arg_t *arg, const char *param_of,
                                  const char *param_gov, int is_val) {
	asn1p_expr_t *expr = arg->expr;
	double mantissa_value = 0.0;
	char *mantissa_text = NULL, *mantissa_b2 = NULL;
	char *mantissa_b2e = NULL;
	int mres;
	asn1p_expr_t *top_parent;
	asn1p_expr_type_e etype;
	asn1p_value_t *dv = is_val ? expr->value : expr->marker.default_value;
	const char *kind = is_val ? "value" : "DEFAULT";
	const char *what = "";
	char what_buf[240];
	int comps_wrong = 0;
	char instbuf[320];
	char vbuf[512];
	int bad = 0;

	if(!dv)
		return 0;
	if(is_val && expr->lhs_params && expr->spec_index == -1)
		return 0;
	top_parent = asn1f_find_terminal_type(arg, expr);
	if(!top_parent)
		return 0;
	etype = top_parent->expr_type;
	if(dv->type == ATV_OPEN_TYPE) {
		/* OpenTypeFieldVal (X.681 14.6) is the notation of a type field
		 * only; the terminal type of such a field is ANY */
		if(etype == ASN_TYPE_ANY || etype == A1TC_CLASSFIELD_TFS)
			return asn1f_check_open_type_value(arg, dv,
							   expr->_lineno);
		FATAL("The value of \"%s\" at line %d is written as "
		      "Type : Value, which is not a value of its %s type "
		      "(X.680 16.2)",
		      expr->Identifier ? expr->Identifier : "?", expr->_lineno,
		      ASN_EXPR_TYPE2STR(etype) ? ASN_EXPR_TYPE2STR(etype)
					       : "own");
		return -1;
	}
	/* A value of an open type is written as Type : Value (X.681 14.8).
	 * A name which is left unresolved is not judged. */
	if(!is_val && !param_of && dv->type != ATV_REFERENCED
	   && etype == ASN_TYPE_ANY && expr->expr_type != ASN_TYPE_ANY) {
		FATAL("The DEFAULT %s of \"%s\" at line %d is not a value of "
		      "an open type: it is written as Type : Value "
		      "(X.681 14.8)",
		      asn1f_printable_value(dv),
		      expr->Identifier ? expr->Identifier : "?",
		      expr->_lineno);
		return -1;
	}
	if(etype == ASN_BASIC_REAL && dv->type == ATV_UNPARSED
	   && asn1f_resolve_real_components(arg, dv))
		return -1;

	/* The time types of X.680 38: a notation of the type, in its subtype */
	if(asn1f_time_kind(etype) >= 0) {
		int tk = asn1f_time_kind(etype);
		char *canon;
		int in;
		if(dv->type == ATV_REFERENCED) return 0;
		canon = asn1f_time_canon(tk, dv);
		in = canon ? asn1f_time_in_subtype(expr->combined_constraints,
					tk, canon, 0) : 0;
		free(canon);
		if(!canon) {
			FATAL("The %s %s of \"%s\" at line %d%s is not a value of "
				"%s (X.680 38.3, 38.4)",
				param_of ? "actual parameter" : kind,
				instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
				expr->Identifier ? expr->Identifier : "?",
				expr->_lineno,
				default_instance_of(expr, instbuf, sizeof(instbuf)),
				ASN_EXPR_TYPE2STR(etype));
			return -1;
		}
		if(in == 0) {
			FATAL("The %s %s of \"%s\" at line %d%s is outside the "
				"subtype of its type (X.680 51.2 - 51.12)",
				param_of ? "actual parameter" : kind,
				instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
				expr->Identifier ? expr->Identifier : "?",
				expr->_lineno,
				default_instance_of(expr, instbuf, sizeof(instbuf)));
			return -1;
		}
		return 0;
	}

	/* X.680 18.3, 19.9, 20.8: the value notations of these types */
	if(etype == ASN_BASIC_BOOLEAN || etype == ASN_BASIC_INTEGER
	   || etype == ASN_BASIC_ENUMERATED || etype == ASN_BASIC_NULL) {
		switch(dv->type) {
		case ATV_UNPARSED:
		case ATV_VALUESET:
		case ATV_CHOICE_IDENTIFIER:
		case ATV_STRING:
		case ATV_BITVECTOR:
		case ATV_TUPLE:
		case ATV_QUADRUPLE:
			bad = 1;
			break;
		case ATV_NULL:
			/* NULL is the value of NULL only (X.680 24.3) */
			bad = etype != ASN_BASIC_NULL;
			break;
		case ATV_REAL:
			/* already refused by the dereference of the DEFAULT */
			bad = 0;
			break;
		case ATV_INTEGER:
			bad = etype == ASN_BASIC_BOOLEAN || etype == ASN_BASIC_NULL;
			if(etype == ASN_BASIC_ENUMERATED) {
				/*
				 * An enumerator name became its number and was
				 * kept with it; a number written here is no
				 * value (X.680 20.8).  Some enumerator of this
				 * type must have the number.
				 */
				asn1p_expr_t *m;
				bad = 1;
				TQ_FOR(m, &(top_parent->members), next) {
					if(dv->enum_name
					   && m->expr_type == A1TC_UNIVERVAL && m->value
					   && m->value->type == ATV_INTEGER
					   && m->value->value.v_integer
						== dv->value.v_integer)
						bad = 0;
				}
			}
			break;
		case ATV_TRUE:
		case ATV_FALSE:
			bad = etype != ASN_BASIC_BOOLEAN;
			break;
		default:
			break;
		}
		if(bad && etype == ASN_BASIC_NULL) {
			if(param_of) {
				FATAL("The actual parameter %s for \"%s\" of \"%s\" at line %d "
					"is not a value of its governor %s: NULL "
					"(X.683 8.12, X.680 24.3)",
					instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
					expr->Identifier ? expr->Identifier : "?",
					param_of, expr->_lineno,
					param_gov ? param_gov : "NULL");
			} else {
				FATAL("The %s %s of \"%s\" at line %d%s is not a value "
					"of its NULL type: NULL (X.680 %s, 24.3)",
					kind,
					instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
					expr->Identifier ? expr->Identifier : "?",
					expr->_lineno,
					default_instance_of(expr, instbuf, sizeof(instbuf)),
					is_val ? "16.2" : "25.12");
			}
			return -1;
		}
		if(bad && !is_val && etype == ASN_BASIC_ENUMERATED
		   && dv->type == ATV_INTEGER && !dv->enum_name
		   && (expr->_mark & TM_BROKEN))
			return -1;
		if(bad) {
			if(param_of) {
				FATAL("The actual parameter %s for \"%s\" of \"%s\" at line %d "
					"is not a value of its governor %s: %s "
					"(X.683 8.12, X.680 %s)",
					instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
					expr->Identifier ? expr->Identifier : "?",
					param_of, expr->_lineno,
					param_gov ? param_gov
					: (etype == ASN_BASIC_BOOLEAN ? "BOOLEAN"
					   : etype == ASN_BASIC_INTEGER ? "INTEGER"
					   : "ENUMERATED"),
					etype == ASN_BASIC_BOOLEAN ? "TRUE or FALSE"
					: etype == ASN_BASIC_INTEGER
					  ? "a number or a name of the type"
					  : "an enumerator name",
					etype == ASN_BASIC_BOOLEAN ? "18.3"
					: etype == ASN_BASIC_INTEGER ? "19.9" : "20.8");
			} else {
				/* { x } after a name in lower case is a value,
				 * not the value set it looks like (X.683 8.2) */
				const asn1p_expr_t *top = expr;
				while(top->parent_expr) top = top->parent_expr;
				const char *text = instance_value_text(expr, dv,
					vbuf, sizeof(vbuf));
				const char *hint = is_val && is_value_instance(top)
					&& text[0] == '{'
					? "; the name of a parameterized value set "
					  "begins with an upper-case letter "
					  "(X.680 12.2.1)"
					: "";
				FATAL("The %s %s of \"%s\" at line %d%s is not a value "
					"of its %s type: %s (X.680 %s, %s)%s",
					kind,
					text,
					expr->Identifier ? expr->Identifier : "?",
					expr->_lineno,
					default_instance_of(expr, instbuf, sizeof(instbuf)),
					etype == ASN_BASIC_BOOLEAN ? "BOOLEAN"
					: etype == ASN_BASIC_INTEGER ? "INTEGER" : "ENUMERATED",
					etype == ASN_BASIC_BOOLEAN ? "TRUE or FALSE"
					: etype == ASN_BASIC_INTEGER ? "a number or a name of the type"
					: "an enumerator name",
					is_val ? "16.2" : "25.12",
					etype == ASN_BASIC_BOOLEAN ? "18.3"
					: etype == ASN_BASIC_INTEGER ? "19.9" : "20.8",
					hint);
			}
			return -1;
		}
	}

	/* X.680 41.8: a Quadruple is for UniversalString, UTF8String and BMPString, a Tuple for IA5String */
	if((etype & ASN_STRING_MASK)
	   && ((dv->type == ATV_QUADRUPLE
		&& etype != ASN_STRING_UniversalString
		&& etype != ASN_STRING_UTF8String
		&& etype != ASN_STRING_BMPString)
	       || (dv->type == ATV_TUPLE && etype != ASN_STRING_IA5String))) {
		if(param_of) {
			FATAL("The actual parameter %s for \"%s\" of \"%s\" at line %d is a %s, "
				"which can only be used in value notation for %s, "
				"not its governor %s (X.683 8.12, X.680 41.8)",
				instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
				expr->Identifier ? expr->Identifier : "?",
				param_of, expr->_lineno,
				dv->type == ATV_TUPLE ? "Tuple" : "Quadruple",
				dv->type == ATV_TUPLE ? "IA5String types"
				: "UniversalString, UTF8String or BMPString types",
				param_gov ? param_gov : "?");
		} else {
			FATAL("The %s %s of \"%s\" at line %d%s is a %s, which can "
				"only be used in value notation for %s (X.680 41.8)",
				kind,
				instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
				expr->Identifier ? expr->Identifier : "?", expr->_lineno,
				default_instance_of(expr, instbuf, sizeof(instbuf)),
				dv->type == ATV_TUPLE ? "Tuple" : "Quadruple",
				dv->type == ATV_TUPLE ? "IA5String types"
				: "UniversalString, UTF8String or BMPString types");
		}
		return -1;
	}
	/* X.680 41.15: a BMPString has the characters of group 0, plane 0 only */
	if(etype == ASN_STRING_BMPString && dv->type == ATV_QUADRUPLE
	   && (uint32_t)dv->value.v_integer > 0xFFFFu) {
		if(param_of) {
			FATAL("The actual parameter %s for \"%s\" of \"%s\" at line %d "
				"is a Quadruple outside the Basic Multilingual Plane, "
				"which its governor %s does not have (X.683 8.12, "
				"X.680 41.15)",
				instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
				expr->Identifier ? expr->Identifier : "?",
				param_of, expr->_lineno, param_gov ? param_gov : "?");
		} else {
			FATAL("The %s %s of \"%s\" at line %d%s is a Quadruple outside "
				"the Basic Multilingual Plane, which a BMPString does "
				"not have (X.680 41.15)",
				kind,
				instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
				expr->Identifier ? expr->Identifier : "?", expr->_lineno,
				default_instance_of(expr, instbuf, sizeof(instbuf)));
		}
		return -1;
	}
	/*
	 * X.680 41.8: CharacterStringList ::= "{" CharSyms "}", CharSyms being
	 * at least one CharsDefn: an empty list is no character string value.
	 */
	if((etype & ASN_STRING_MASK) && empty_braces(dv)) {
		FATAL("The %s {} of \"%s\" at line %d%s is not a value of its "
			"character string type: a character string list has at "
			"least one item (X.680 41.8)",
			param_of ? "actual parameter" : kind,
			expr->Identifier ? expr->Identifier : "?", expr->_lineno,
			default_instance_of(expr, instbuf, sizeof(instbuf)));
		return -1;
	}
	if((etype & ASN_STRING_MASK) && dv->type == ATV_UNPARSED) {
		asn1p_value_t string = {0};
		int result = asn1f_charlist_string(arg, dv, etype, &string);
		if(result == -1) {
			if(param_of) {
				FATAL("The actual parameter %s for \"%s\" of \"%s\" at line %d "
					"has a Quadruple or a Tuple of a kind its governor %s "
					"does not allow (X.683 8.12, X.680 41.8)",
					instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
					expr->Identifier ? expr->Identifier : "?",
					param_of, expr->_lineno,
					param_gov ? param_gov : "?");
			} else {
				FATAL("The %s %s of \"%s\" at line %d%s has a "
					"Quadruple or a Tuple of a kind the type does "
					"not allow: a Quadruple is only for "
					"UniversalString, UTF8String or BMPString "
					"types, a Tuple only for IA5String types "
					"(X.680 41.8)",
					kind,
					instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
					expr->Identifier ? expr->Identifier : "?",
					expr->_lineno,
					default_instance_of(expr, instbuf, sizeof(instbuf)));
			}
			return -1;
		}
		if(result == -4) {
			FATAL("The %s %s of \"%s\" at line %d%s has a Quadruple outside "
			      "the Basic Multilingual Plane, which a BMPString does "
			      "not have (X.680 41.15)",
			      param_of ? "actual parameter" : kind,
			      instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
			      expr->Identifier ? expr->Identifier : "?", expr->_lineno,
			      default_instance_of(expr, instbuf, sizeof(instbuf)));
			return -1;
		}
		if(result == -3) {
			FATAL("The %s %s of \"%s\" at line %d%s names \"%s\", which "
			      "is not a defined value (X.680 41.8, 41.11)",
			      param_of ? "actual parameter" : kind,
			      instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
			      expr->Identifier ? expr->Identifier : "?", expr->_lineno,
			      default_instance_of(expr, instbuf, sizeof(instbuf)),
			      (const char *)string.value.string.buf);
			free(string.value.string.buf);
			return -1;
		}
		if(result == -2) {
			FATAL("The %s %s of \"%s\" at line %d is not a "
			      "CharacterStringList (X.680 41.8)",
			      param_of ? "actual parameter" : kind,
			      instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
			      expr->Identifier ? expr->Identifier : "?", expr->_lineno);
			return -1;
		}
		if(result > 0) {
			const char *violation = string_subtype_violation(
				expr->combined_constraints, &string, etype);
			free(string.value.string.buf);
			if(violation) {
				bad = 1;
				what = violation;
			}
		}
	}

	if((etype == ASN_CONSTR_SEQUENCE_OF || etype == ASN_CONSTR_SET_OF
	    || etype == ASN_CONSTR_SEQUENCE || etype == ASN_CONSTR_SET)
	   && dv->type == ATV_UNPARSED && has_stray_comma(dv)) {
		int named = etype == ASN_CONSTR_SEQUENCE
			|| etype == ASN_CONSTR_SET;
		if(param_of) {
			FATAL("The actual parameter %s for \"%s\" of \"%s\" at line %d "
				"has a comma that no component value precedes or follows "
				"for its governor %s (X.683 8.12, X.680 %s)",
				instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
				expr->Identifier ? expr->Identifier : "?",
				param_of, expr->_lineno,
				param_gov ? param_gov : "?",
				named ? "25.18" : "26.3");
		} else {
			FATAL("The %s %s of \"%s\" at line %d%s has a comma "
				"that no component value precedes or follows; "
				"a %s is a list of values "
				"(X.680 %s)",
				kind,
				instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
				expr->Identifier ? expr->Identifier : "?",
				expr->_lineno,
				default_instance_of(expr, instbuf, sizeof(instbuf)),
				named ? "SequenceValue" : "SequenceOfValue",
				named ? "25.18" : "26.3");
		}
		return -1;
	}

	if(dv->type == ATV_CONTAINING) {
		if(etype != ASN_BASIC_OCTET_STRING && etype != ASN_BASIC_BIT_STRING) {
			if(param_of) {
				FATAL("The actual parameter %s for \"%s\" of \"%s\" at line %d "
					"is a CONTAINING value, which is only valid for BIT STRING "
					"or OCTET STRING, not its governor %s "
					"(X.683 8.12, X.680 22.3, 23.3)",
					instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
					expr->Identifier ? expr->Identifier : "?",
					param_of, expr->_lineno,
					param_gov ? param_gov : "?");
			} else {
				FATAL("The %s %s of \"%s\" at line %d%s is a CONTAINING value, "
					"which is only valid for BIT STRING or OCTET STRING "
					"(X.680 22.3, 23.3)",
					kind,
					instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
					expr->Identifier ? expr->Identifier : "?",
					expr->_lineno,
					default_instance_of(expr, instbuf, sizeof(instbuf)));
			}
			return -1;
		}
		if(expr->combined_constraints) {
			const asn1p_expr_t *ctype = NULL;
			const asn1p_constraint_t *c = expr->combined_constraints;
			if(c->type == ACT_CT_CTNG && !c->encoding
			   && c->value && c->value->type == ATV_TYPE) {
				ctype = c->value->value.v_type;
			} else if(c->type == ACT_CA_SET) {
				for(unsigned int ci = 0; ci < c->el_count; ci++) {
					const asn1p_constraint_t *e = c->elements[ci];
					if(e && e->type == ACT_CT_CTNG && !e->encoding
					   && e->value && e->value->type == ATV_TYPE) {
						ctype = e->value->value.v_type;
						break;
					}
				}
			}
			if(ctype) {
				asn1p_expr_t *ce = asn1p_expr_clone(
					(asn1p_expr_t *)(uintptr_t)ctype, 0);
				if(!ce) return -1;
				free(ce->Identifier);
				ce->Identifier = strdup(expr->Identifier ? expr->Identifier : "?");
				ce->_lineno = expr->_lineno;
				if(!ce->module) ce->module = expr->module ? expr->module : arg->mod;
				asn1p_expr_meta_e orig_meta = ce->meta_type;
				if(is_val) {
					ce->value = asn1p_value_clone(dv->value.v_value);
					ce->marker.default_value = NULL;
				} else {
					ce->marker.default_value = asn1p_value_clone(dv->value.v_value);
				}
				arg_t carg = *arg;
				carg.expr = ce;
				carg.mod = ce->module;
				int cret;
				if(is_val) {
					ce->meta_type = AMT_VALUE;
					cret = asn1f_fix_dereference_values(&carg);
					ce->meta_type = orig_meta;
				} else {
					cret = asn1f_fix_dereference_defaults_ex(&carg, param_of, param_gov);
				}
				if(!cret) cret = asn1f_fix_simple(&carg);
				if(!cret) cret = asn1f_resolve_constraints(&carg);
				if(!cret) cret = asn1f_check_constraints(&carg);
				if(!cret) cret = asn1f_check_default_in_subtype_ex(&carg, param_of, param_gov, is_val);
				asn1p_expr_free(ce);
				if(cret) return -1;
			}
		}
		return 0;
	}

	/*
	 * The kind of notation, for the types not judged above (X.680 25.12,
	 * 16.2). Not of an actual parameter, whose governor may be another
	 * parameter. A REAL number for a simple type is judged where it is
	 * dereferenced.
	 */
	if(!bad && !param_of
	   && !(dv->type == ATV_REAL && !(etype & ASN_CONSTR_MASK))
	   && !asn1f_value_of_kind(arg, etype, dv)) {
		FATAL("The %s %s of \"%s\" at line %d%s is not a value of "
			"its %s type (X.680 %s)",
			kind, instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
			expr->Identifier ? expr->Identifier : "?",
			expr->_lineno,
			default_instance_of(expr, instbuf, sizeof(instbuf)),
			ASN_EXPR_TYPE2STR(etype), is_val ? "16.2" : "25.12");
		return -1;
	}

	if(!bad && !expr->combined_constraints
	   && !is_structured_value(etype)
	   && !(dv->type == ATV_STRING && (etype & ASN_STRING_MASK)
	        && builtin_alphabet_char(etype, 'a') >= 0))
		return 0;
	if(bad) {
		/* judged above */
	} else if((etype == ASN_BASIC_INTEGER
		   || etype == ASN_BASIC_ENUMERATED)
		  && dv->type == ATV_INTEGER) {
		if(etype == ASN_BASIC_INTEGER) {
			asn1cnst_range_t *r = asn1constraint_compute_constraint_range(
				expr->Identifier, etype, expr->combined_constraints,
				ACT_EL_RANGE, 0, 0, CPR_noflags);
			if(r) {
				if(!r->extensible && !r->incompatible && !r->empty_constraint) {
					if(r->left.type == ARE_VALUE
					   && dv->value.v_integer < r->left.value) bad = 1;
					if(r->right.type == ARE_VALUE
					   && dv->value.v_integer > r->right.value) bad = 1;
				}
				asn1constraint_range_free(r);
			}
		}
		/* the gaps of a union and the EXCEPT parts */
		if(expr->combined_constraints
		   && asn1constraint_int_in_subtype(expr->combined_constraints,
				dv->value.v_integer) == 0) bad = 1;
	} else if(etype == ASN_BASIC_REAL && dv->type == ATV_REAL
		  && dv->value.v_double == dv->value.v_double) {
		if((asn1p_value_real_beyond(dv)
		    ? asn1constraint_real_text_in_subtype(expr->combined_constraints,
				dv->value.v_double, dv->real_text)
		    : asn1constraint_real_in_subtype(expr->combined_constraints,
				dv->value.v_double)) == 0)
			bad = 1;
	} else if(etype == ASN_BASIC_REAL && dv->type == ATV_INTEGER) {
		if(asn1constraint_real_in_subtype(expr->combined_constraints,
				(double)dv->value.v_integer) == 0)
			bad = 1;
	} else if(etype == ASN_BASIC_REAL && dv->type == ATV_UNPARSED
		  && (mres = asn1f_real_mantissa_value(dv, &mantissa_value,
				&mantissa_text, &mantissa_b2, &mantissa_b2e)) != 0) {
		/* { mantissa M, base B, exponent E }: the number M x B^E (X.680 21.5) */
		if(mres < 0) {
			if(param_of) {
				FATAL("The actual parameter %s for \"%s\" of \"%s\" at line %d: "
					"the value cannot be checked against its governor %s "
					"(X.683 8.12, X.680 21.5, 51.4.2)",
					instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
					expr->Identifier ? expr->Identifier : "?",
					param_of, expr->_lineno,
					param_gov ? param_gov : "REAL");
			} else {
				FATAL("The DEFAULT %s of \"%s\" at line %d: the value cannot "
					"be checked against the subtype of the type (X.680 "
					"21.5, 51.4.2)",
					instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
					expr->Identifier ? expr->Identifier : "?", expr->_lineno);
			}
			return -1;
		}
		if((mantissa_b2
		    ? asn1constraint_real_b2_in_subtype(expr->combined_constraints,
				mantissa_value, mantissa_b2, mantissa_b2e)
		    : mantissa_text
		    ? asn1constraint_real_text_in_subtype(expr->combined_constraints,
				mantissa_value, mantissa_text)
		    : asn1constraint_real_in_subtype(expr->combined_constraints,
				mantissa_value)) == 0)
			bad = 1;
		free(mantissa_text);
		free(mantissa_b2);
		free(mantissa_b2e);
	} else if((etype == ASN_BASIC_OCTET_STRING || etype == ASN_BASIC_BIT_STRING)
		  && (dv->type == ATV_BITVECTOR
		      || (etype == ASN_BASIC_BIT_STRING
			  && dv->type == ATV_UNPARSED))) {
		if(bit_or_octet_value_in_ct(expr->combined_constraints,
					    top_parent, dv) == 0) {
			bad = 1;
			what = " (the SIZE)";
		}
	} else if((etype & ASN_STRING_MASK) && dv->type == ATV_STRING) {
		const char *violation = string_subtype_violation(
			expr->combined_constraints, dv, etype);
		if(violation) {
			bad = 1;
			what = violation;
		}
	} else if((etype & ASN_STRING_MASK)
		  && (dv->type == ATV_TUPLE || dv->type == ATV_QUADRUPLE)) {
		int utf8 = etype == ASN_STRING_UTF8String
			|| etype == ASN_STRING_BMPString
			|| etype == ASN_STRING_UniversalString;
		/* a Quadruple or a Tuple is a string of length one (X.680 41.8) */
		if(asn1constraint_size_in_subtype(expr->combined_constraints, 1) == 0) {
			bad = 1;
			what = " (the SIZE)";
		} else if(asn1constraint_alphabet_char_in_subtype(
				expr->combined_constraints, dv->value.v_integer) == 0) {
			bad = 1;
			what = " (the permitted alphabet)";
		} else if(asn1constraint_string_char_in_subtype(
				expr->combined_constraints, dv->value.v_integer, utf8) == 0) {
			bad = 1;
		}
	} else if((etype == ASN_CONSTR_SEQUENCE_OF || etype == ASN_CONSTR_SET_OF)
		  && (dv->type == ATV_UNPARSED
		      || dv->type == ATV_TUPLE
		      || dv->type == ATV_QUADRUPLE)) {
		/* the unit of the SIZE is the component value (X.680 51.5.4) */
		int n = (dv->type == ATV_TUPLE) ? 2
			: (dv->type == ATV_QUADRUPLE) ? 4
			: default_brace_count(dv);
		if(n >= 0 && expr->combined_constraints
		   && asn1constraint_size_in_subtype(
				expr->combined_constraints, n) == 0) {
			bad = 1;
			what = " (the SIZE)";
		}
	}
	if(!bad && is_structured_value(etype)
	   && !value_has_dummy_name(expr, dv)) {
		int cres;
		value_fault_path[0] = '\0';
		value_fault_msg[0] = '\0';
		value_fault_constraints_only = !is_val;
		value_fault_in_member_default = !is_val && expr->parent_expr
			&& is_structured_value(expr->parent_expr->expr_type);
		{
			const asn1p_expr_t *top = expr;
			while(top->parent_expr) top = top->parent_expr;
			value_fault_no_names = is_value_instance(top);
		}
		cres = check_struct_val_against_members(
				arg, top_parent, dv, expr->module,
				expr->_lineno);
		value_fault_constraints_only = 0;
		value_fault_no_names = 0;
		value_fault_in_member_default = 0;
		if(cres) {
			bad = 1;
			comps_wrong = value_fault_msg[0] != '\0';
			if(value_fault_path[0] && !*what && !is_val) {
				snprintf(what_buf, sizeof(what_buf),
					 " (component %s)", value_fault_path);
				what = what_buf;
			}
		}
	}
	/*
	 * The inner subtyping of the type itself (WITH COMPONENTS, WITH
	 * COMPONENT; X.680 51.8): a value that the constraint cannot judge is
	 * accepted.
	 */
	if(!bad && is_structured_value(etype) && expr->combined_constraints
	   && !value_has_dummy_name(expr, dv)
	   && (dv->type == ATV_UNPARSED || dv->type == ATV_CHOICE_IDENTIFIER
	       || dv->type == ATV_TUPLE || dv->type == ATV_QUADRUPLE)) {
		asn1p_value_t *list = (dv->type == ATV_TUPLE
				       || dv->type == ATV_QUADRUPLE)
			? tuple_as_list(dv) : NULL;
		if(!(dv->type == ATV_TUPLE || dv->type == ATV_QUADRUPLE) || list) {
			if(constr_val_satisfies_ct(arg, top_parent,
					expr->combined_constraints,
					list ? list : dv, expr->module,
					expr->_lineno) == 0)
				bad = 1;
			if(list) asn1p_value_free(list);
		}
	}
	/* the single values of BOOLEAN, OBJECT IDENTIFIER, RELATIVE-OID,
	 * UTCTime, GeneralizedTime and the constructed types: a value which is
	 * certainly none of them, the additions listed counted (X.680 51.2,
	 * 17.14) */
	if(!bad && (etype == ASN_BASIC_BOOLEAN
		    || etype == ASN_BASIC_OBJECT_IDENTIFIER
		    || etype == ASN_BASIC_RELATIVE_OID
		    || etype == ASN_BASIC_UTCTime
		    || etype == ASN_BASIC_GeneralizedTime
		    || is_structured_value(etype))
	   && expr->combined_constraints && !value_has_dummy_name(expr, dv)
	   && asn1f_value_is_none_of(arg, expr,
				     referenced_value(arg, expr->module, dv),
				     expr->combined_constraints, 1))
		bad = 1;
	if(bad && comps_wrong && !param_of) {
		FATAL("The %s %s of \"%s\" at line %d%s is not a value of its type: "
			"%s%s%s",
			kind, instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
			expr->Identifier ? expr->Identifier : "?", expr->_lineno,
			default_instance_of(expr, instbuf, sizeof(instbuf)),
			value_fault_msg,
			value_fault_path[0] ? " in the component " : "",
			value_fault_path);
		return -1;
	}
	if(bad) {
		if(param_of) {
			FATAL("The actual parameter %s for \"%s\" of \"%s\" at line %d "
				"is not a value of its governor %s%s "
				"(X.683 8.12, X.680 51.2 - 51.7)",
				instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
				expr->Identifier ? expr->Identifier : "?",
				param_of, expr->_lineno,
				param_gov ? param_gov : "?",
				what);
		} else {
			FATAL("The %s %s of \"%s\" at line %d%s is outside the "
				"subtype of its type%s; it must be a value of the type "
				"including its constraints (X.680 %s, 51.2 - 51.7)",
				kind,
				instance_value_text(expr, dv, vbuf, sizeof(vbuf)),
				expr->Identifier ? expr->Identifier : "?", expr->_lineno,
				default_instance_of(expr, instbuf, sizeof(instbuf)),
				what,
				is_val ? "16.2, 16.3" : "25.12");
		}
		return -1;
	}
	return 0;
}

static int
asn1f_check_ioc_cell_value(arg_t *arg, asn1p_expr_t *fld, asn1p_expr_t *ft,
                           asn1p_expr_t *val, asn1p_value_t *v) {
	arg_t farg = *arg;
	asn1p_expr_t tmp;
	asn1p_expr_t *term;
	asn1p_value_t *cloned = NULL;
	int ret;

	if(!ft || !v) return 0;
	if(v->type == ATV_REFERENCED) {
		asn1p_expr_t vtmp = *val;
		if(fld->expr_type == A1TC_CLASSFIELD_VTVFS) {
			vtmp = *ft;
			vtmp.meta_type = AMT_VALUE;
			vtmp.Identifier = fld->Identifier;
			vtmp._lineno = val->_lineno;
		}
		cloned = asn1p_value_clone(v);
		if(!cloned) return -1;
		vtmp.value = cloned;
		term = asn1f_find_terminal_value(arg, &vtmp);
		cloned = vtmp.value;
		if(term && term->value) {
			if(fld->expr_type == A1TC_CLASSFIELD_VTVFS && term != &vtmp) {
				asn1p_expr_t *governor = asn1f_find_terminal_type(arg, ft);
				asn1p_expr_t *source = asn1f_find_terminal_type(arg, term);
				if(governor && source
				   && governor->expr_type == ASN_BASIC_ENUMERATED
				   && source->expr_type == ASN_BASIC_INTEGER) {
					FATAL("The INTEGER reference %s in field %s at line %d "
					      "cannot supply an ENUMERATED value (X.681 11.8)",
					      asn1f_printable_value(cloned), fld->Identifier, val->_lineno);
					asn1p_value_free(cloned);
					return -1;
				}
			}
			v = term->value;
		} else if(fld->expr_type == A1TC_CLASSFIELD_VTVFS
		          && asn1f_find_terminal_type(arg, ft)) {
			FATAL("The name %s in the setting of field %s at line %d "
			      "is not defined for its governing type (X.681 11.8)",
			      asn1f_printable_value(cloned), fld->Identifier, val->_lineno);
			asn1p_value_free(cloned);
			return -1;
		}
	}
	if(fld->expr_type == A1TC_CLASSFIELD_VTVFS && v->type == ATV_UNPARSED) {
		asn1c_integer_t highest;
		term = asn1f_find_terminal_type(arg, ft);
		if(term && term->expr_type == ASN_BASIC_BIT_STRING
		   && !empty_braces(v) && !named_bits_highest(term, v, &highest)) {
			FATAL("The setting %s of field %s at line %d uses an invalid "
			      "named bit list (X.680 22.13, X.681 11.8)",
			      asn1f_printable_value(v), fld->Identifier, val->_lineno);
			asn1p_value_free(cloned);
			return -1;
		}
	}
	/*
	 * An enumerator name became its number and was kept with it.  A number
	 * written in the setting, or taken from an INTEGER value, has no name
	 * and is no value of an ENUMERATED type (X.680 20.8, X.681 11.7 b).
	 */
	if(v->type == ATV_INTEGER && !v->enum_name) {
		term = WITH_MODULE(ft->module ? ft->module : arg->mod,
			asn1f_find_terminal_type(arg, ft));
		if(term && term->expr_type == ASN_BASIC_ENUMERATED) {
			const char *name = NULL;
			asn1p_expr_t *m;
			TQ_FOR(m, &(term->members), next) {
				if(m->expr_type == A1TC_UNIVERVAL && m->value
				   && m->value->type == ATV_INTEGER
				   && m->value->value.v_integer == v->value.v_integer)
					name = m->Identifier;
			}
			FATAL("The value %s of \"%s\" at line %d is not a value of "
			      "its ENUMERATED type: an enumerator name (X.680 20.8, "
			      "X.681 11.7)%s%s",
			      asn1f_printable_value(v), fld->Identifier,
			      val->_lineno ? val->_lineno : arg->expr->_lineno,
			      name ? ", write " : "", name ? name : "");
			asn1p_value_free(cloned);
			return -1;
		}
	}
	tmp = *ft;
	tmp.Identifier = fld->Identifier ? fld->Identifier : ft->Identifier;
	tmp._lineno = val->_lineno ? val->_lineno : arg->expr->_lineno;
	tmp.meta_type = AMT_VALUE;
	tmp.value = v;
	tmp.module = arg->expr->module ? arg->expr->module : ft->module;
	farg.expr = &tmp;
	farg.mod = tmp.module;
	ret = asn1f_check_default_in_subtype_ex(&farg, NULL, NULL, 1);
	if(cloned) asn1p_value_free(cloned);
	return ret;
}

/*
 * The value of a variable-type value field is a value of the type which the
 * same object gives in the linked type field (X.681 9.8, 11.8). A setting
 * or a type which is not known is left alone.
 */
static int
asn1f_check_variable_cell(arg_t *arg, asn1p_ioc_row_t *row, size_t c) {
	asn1p_expr_t *fld = row->column[c].field;
	asn1p_expr_t *type = NULL;
	const char *setting = row->column[c].setting;
	size_t i;

	if(!fld || !fld->reference || fld->reference->comp_count != 1)
		return 0;
	for(i = 0; i < row->columns; i++) {
		if(row->column[i].field->expr_type == A1TC_CLASSFIELD_TFS
		   && !strcmp(row->column[i].field->Identifier,
			      fld->reference->components[0].name))
			type = row->column[i].value;
	}
	if(!type) return 0;

	while(setting) {
		const char *next = strchr(setting, '\1');
		int len = next ? (int)(next - setting) : (int)strlen(setting);
		size_t size = len + 64;
		char *text = malloc(size);
		asn1p_t *asn;
		int n, ret = 0;

		if(!text) return -1;
		n = snprintf(text, size,
			     "M DEFINITIONS ::=\nBEGIN\nv NULL ::= %.*s\nEND\n",
			     len, setting);
		asn = asn1p_parse_buffer(text, n,
					 arg->expr->module->source_file_name,
					 arg->expr->_lineno, A1P_NOFLAGS);
		free(text);
		if(asn) {
			asn1p_module_t *mod = TQ_FIRST(&(asn->modules));
			asn1p_expr_t *val =
				mod ? TQ_REMOVE(&(mod->members), next) : NULL;
			if(val) {
				val->parent_expr = NULL;
				asn1p_expr_set_source(val, arg->expr->module,
						      arg->expr->_lineno);
				if(val->value)
					ret = asn1f_check_ioc_cell_value(
						arg, fld, type, val, val->value);
				asn1p_expr_free(val);
			}
			asn1p_delete(asn);
		}
		if(ret) return ret;
		setting = next ? next + 1 : NULL;
	}
	return 0;
}

/* The type is named in an IMPORTS of the module: a missing module is reported already. */
static int
asn1f_name_is_imported(asn1p_module_t *mod, const asn1p_ref_t *ref) {
	asn1p_xports_t *xp;
	asn1p_expr_t *sym;
	if(!ref || ref->comp_count < 1 || !ref->components[0].name)
		return 0;
	TQ_FOR(xp, &mod->imports, xp_next) {
		TQ_FOR(sym, &xp->xp_members, next) {
			if(sym->Identifier
			   && !strcmp(sym->Identifier, ref->components[0].name))
				return 1;
		}
	}
	return 0;
}

/* Says nothing: a check whose answer is put in words by its caller */
static void
_quiet_log(int severity, const char *fmt, ...) {
	(void)severity;
	(void)fmt;
}

/*
 * A value outside of every object of a closed set of a table constraint is no
 * value of the type (X.682 10.6 b, c); an extensible set permits others
 * (X.681 12.9). Where the values of the set or the comparison are not known,
 * the value passes.
 */
static int
check_value_in_table(arg_t *arg, const asn1p_value_t *v, int is_val) {
	asn1p_expr_t *expr = arg->expr;
	const char *set_name = NULL;
	asn1p_constraint_t *values;
	asn1p_expr_t tmp;
	arg_t quiet = *arg;
	int ret;

	if(!v || (expr->lhs_params && expr->spec_index == -1)) return 0;
	values = asn1f_table_values(arg, expr, &set_name);
	if(!values) return 0;
	tmp = *expr;
	tmp.meta_type = AMT_VALUE;
	tmp.combined_constraints = values;
	tmp.value = asn1p_value_clone((asn1p_value_t *)(uintptr_t)v);
	quiet.expr = &tmp;
	quiet.eh = _quiet_log;
	ret = tmp.value ? asn1f_check_default_in_subtype_ex(&quiet, NULL, NULL, 1)
			: 0;
	/* that check does not compare the values of every type */
	if(!ret)
		ret = asn1f_value_is_none_of(arg, expr, v, values, 0);
	asn1p_value_free(tmp.value);
	asn1p_constraint_free(values);
	if(ret) {
		FATAL("The %s %s of \"%s\" at line %d is in no object of the "
		      "set %s of its table constraint (X.682 10.6, X.680 %s)",
		      is_val ? "value" : "DEFAULT",
		      asn1f_printable_value((asn1p_value_t *)(uintptr_t)v),
		      expr->Identifier ? expr->Identifier : "?", expr->_lineno,
		      set_name ? set_name : "?", is_val ? "16.2" : "25.12");
		return -1;
	}
	return 0;
}

/*
 * A number written in the DEFAULT of a value set field of an ENUMERATED type
 * (X.680 20.8).  The set is kept as text until an object needs it.
 */
static int
check_default_set_numbers(arg_t *arg) {
	const asn1p_value_t *dv = arg->expr->marker.default_value;
	asn1p_expr_t *ft = TQ_FIRST(&(arg->expr->members));
	asn1p_expr_t *term;
	asn1p_module_t *mod;
	asn1p_t *asn;
	char *text;
	size_t size;
	int n, ret = 0;

	if(!ft || !dv || dv->type != ATV_UNPARSED) return 0;
	term = WITH_MODULE(ft->module ? ft->module : arg->mod,
			   asn1f_find_terminal_type(arg, ft));
	if(!term || term->expr_type != ASN_BASIC_ENUMERATED) return 0;
	size = dv->value.string.size + 64;
	text = malloc(size);
	if(!text) return -1;
	n = snprintf(text, size, "M DEFINITIONS ::= BEGIN V INTEGER ::= %.*s END\n",
		     (int)dv->value.string.size,
		     (const char *)dv->value.string.buf);
	asn = asn1p_parse_buffer(text, n, arg->expr->module->source_file_name,
				 arg->expr->_lineno, A1P_NOFLAGS);
	free(text);
	if(!asn) return 0;
	mod = TQ_FIRST(&(asn->modules));
	if(mod && TQ_FIRST(&(mod->members)))
		ret = asn1f_check_enumerator_numbers(
			arg, TQ_FIRST(&(mod->members))->constraints);
	asn1p_delete(asn);
	return ret;
}

int
asn1f_check_default_in_subtype(arg_t *arg) {
	int ret = 0;
	if(arg->expr->meta_type == AMT_OBJECTFIELD
	   && arg->expr->expr_type == A1TC_CLASSFIELD_FTVFS
	   && arg->expr->marker.default_value) {
		asn1p_expr_t *ft = TQ_FIRST(&(arg->expr->members));
		if(ft) {
			arg_t farg = *arg;
			asn1p_expr_t tmp = *ft;
			tmp.Identifier = arg->expr->Identifier;
			tmp._lineno = arg->expr->_lineno;
			tmp.marker = arg->expr->marker;
			tmp.module = arg->expr->module ? arg->expr->module : ft->module;
			farg.expr = &tmp;
			farg.mod = tmp.module;
			ret = asn1f_check_default_in_subtype_ex(&farg, NULL, NULL, 0);
			if(ret) return ret;
		}
	}
	/* the DEFAULT of a value set field which no object needs */
	if(arg->expr->meta_type == AMT_OBJECTFIELD
	   && arg->expr->expr_type == A1TC_CLASSFIELD_FTVSFS
	   && check_default_set_numbers(arg))
		return -1;
	if(arg->expr->ioc_table && arg->expr->meta_type != AMT_OBJECTCLASS) {
		size_t r, c;
		for(r = 0; r < arg->expr->ioc_table->rows; r++) {
			asn1p_ioc_row_t *row = arg->expr->ioc_table->row[r];
			for(c = 0; c < row->columns; c++) {
				asn1p_expr_t *val = row->column[c].value;
				asn1p_expr_t *fld = row->column[c].field;
				asn1p_expr_t *ft;
				if(fld && fld->expr_type == A1TC_CLASSFIELD_VTVFS
				   && row->column[c].setting) {
					ret = asn1f_check_variable_cell(arg, row, c);
					if(ret) return ret;
				}
				if(!val || !fld) continue;
				ft = TQ_FIRST(&(fld->members));
				if(!ft) continue;
				if(fld->expr_type == A1TC_CLASSFIELD_FTVFS && val->value) {
					ret = asn1f_check_ioc_cell_value(arg, fld, ft, val,
					                                 val->value);
					if(ret) return ret;
				} else if(fld->expr_type == A1TC_CLASSFIELD_FTVSFS) {
					asn1p_expr_t *m;
					TQ_FOR(m, &(val->members), next) {
						if(m->value) {
							ret = asn1f_check_ioc_cell_value(
								arg, fld, ft, m, m->value);
							if(ret) return ret;
						}
					}
					asn1p_expr_free(val);
					row->column[c].value = NULL;
				}
			}
		}
	}
	if(arg->expr->marker.default_value) {
		ret = asn1f_check_default_in_subtype_ex(arg, NULL, NULL, 0);
		if(!ret)
			ret = check_value_in_table(arg,
				arg->expr->marker.default_value, 0);
	}
	if(!ret && arg->expr->meta_type == AMT_VALUE && arg->expr->value) {
		asn1p_expr_t *expr = arg->expr;
		int had_cc = (expr->combined_constraints != NULL);
		if(!had_cc && expr->expr_type == A1TC_REFERENCE && expr->reference
		   && !(expr->lhs_params && expr->spec_index == -1)) {
			/* a value whose type is not defined: say so (X.680 16.1) */
			errno = 0;
			if(!asn1f_find_terminal_type(arg, expr) && errno != EEXIST
			   && errno != EPERM
			   && !asn1f_name_is_imported(arg->mod, expr->reference)) {
				FATAL("Unknown type \"%s\" referenced by the value "
				      "\"%s\" at line %d",
				      asn1f_printable_reference(expr->reference),
				      expr->Identifier ? expr->Identifier : "?",
				      expr->_lineno);
				return -1;
			}
		}
		if(!had_cc) {
			expr->meta_type = (expr->expr_type == A1TC_REFERENCE)
				? AMT_TYPEREF : AMT_TYPE;
			ret = asn1constraint_pullup(arg);
			expr->meta_type = AMT_VALUE;
		}
		if(!ret)
			ret = asn1f_check_default_in_subtype_ex(
				arg, NULL, NULL, 1);
		if(!ret)
			ret = check_value_in_table(arg, expr->value, 1);
		if(!had_cc && expr->combined_constraints) {
			asn1p_constraint_free(expr->combined_constraints);
			expr->combined_constraints = NULL;
		}
	}
	return ret;
}

/*
 * The value of "Type : Value" is a value of that type with its constraints
 * (X.681 14.8): the check of a DEFAULT, on a copy of the written type.
 * What cannot be judged is accepted.
 */
int
asn1f_check_typed_value(arg_t *arg, const asn1p_expr_t *type,
			const asn1p_value_t *value, int lineno) {
	arg_t carg = *arg;
	asn1p_expr_t *ce;
	int ret;

	/* an instance which may not exist yet, a selection not yet made */
	if(type->rhs_pspecs || type->selection) return 0;
	ce = asn1p_expr_clone((asn1p_expr_t *)(uintptr_t)type, 0);
	if(!ce) return -1;
	free(ce->Identifier);
	ce->Identifier = strdup(arg->expr->Identifier ? arg->expr->Identifier
						      : "?");
	asn1p_expr_set_source(ce, arg->mod, lineno);
	ce->parent_expr = arg->expr->parent_expr;
	ce->marker.default_value =
		asn1p_value_clone((asn1p_value_t *)(uintptr_t)value);
	carg.expr = ce;
	carg.check_only = 1;
	/* the alternative of a CHOICE value must be one of it (X.680 29.12) */
	if(value->type == ATV_CHOICE_IDENTIFIER) {
		asn1p_expr_t *t = asn1f_find_terminal_type(arg, ce);
		if(t && t->expr_type == ASN_CONSTR_CHOICE) {
			int flags = 0, idx = -1;
			const char *alt = value->value.choice_identifier.identifier;
			if(alt && !asn1f_inner_component(t, alt, &flags, &idx)) {
				FATAL("\"%s\" at line %d is not an alternative of "
				      "the CHOICE (X.680 29.12)", alt, lineno);
				ce->parent_expr = NULL;
				asn1p_expr_free(ce);
				return -1;
			}
		}
	}
	ret = asn1f_fix_dereference_defaults_ex(&carg, NULL, NULL);
	if(!ret) ret = asn1f_fix_simple(&carg);
	/* the element and component types written with it too */
	if(!ret) ret = asn1f_recurse_expr(&carg, asn1f_resolve_constraints);
	if(!ret) ret = asn1f_recurse_expr(&carg, asn1f_check_constraints);
	if(!ret)
		ret = asn1f_check_default_in_subtype_ex(&carg, NULL, NULL, 0);
	ce->parent_expr = NULL;
	asn1p_expr_free(ce);
	return ret ? -1 : 0;
}

static const char *
param_governor_name(const struct asn1p_param_s *param, abuf *buf) {
	const asn1p_expr_t *gov = param->governor_expr;
	const char *base = NULL;

	if(param->governor)
		base = asn1p_ref_string(param->governor);
	else if(gov->expr_type == A1TC_REFERENCE && gov->reference)
		base = asn1p_ref_string(gov->reference);
	else
		base = ASN_EXPR_TYPE2STR(gov->expr_type);

	if(!base) base = "?";
	if(!gov || !gov->constraints)
		return base;

	int parens = gov->constraints->type != ACT_CA_SET;
	abuf_printf(buf, "%s %s", base, parens ? "(" : "");
	asn1print_constraint_append(buf, gov->constraints);
	if(parens) abuf_str(buf, ")");
	return buf->buffer;
}

static int
edge_cmp(asn1cnst_edge_t a, asn1cnst_edge_t b) {
	if(a.type != b.type) {
		if(a.type == ARE_MIN || b.type == ARE_MAX) return -1;
		return 1;
	}
	if(a.type != ARE_VALUE) return 0;
	if(a.value < b.value) return -1;
	if(a.value > b.value) return 1;
	return 0;
}

static int
interval_in_range(asn1cnst_edge_t l, asn1cnst_edge_t r,
		  const asn1cnst_range_t *sup) {
	const asn1cnst_range_t *single[1];
	const asn1cnst_range_t * const *elems;
	int count;
	int j;
	asn1cnst_edge_t cur = l;

	if(!sup) return 1;
	if(sup->empty_constraint) return 0;
	if(sup->el_count > 0) {
		elems = (const asn1cnst_range_t * const *)sup->elements;
		count = sup->el_count;
	} else {
		single[0] = sup;
		elems = single;
		count = 1;
	}

	for(j = 0; j < count; j++) {
		if(edge_cmp(elems[j]->left, cur) > 0)
			return 0;
		if(edge_cmp(elems[j]->right, cur) >= 0) {
			if(edge_cmp(elems[j]->right, r) >= 0)
				return 1;
			if(elems[j]->right.type == ARE_VALUE
			   && elems[j]->right.value < INTMAX_MAX) {
				cur.type = ARE_VALUE;
				cur.value = elems[j]->right.value + 1;
			} else {
				return 1;
			}
		}
	}
	return 0;
}

static int
range_is_subset(const asn1cnst_range_t *sub, const asn1cnst_range_t *sup) {
	const asn1cnst_range_t *single[1];
	const asn1cnst_range_t * const *elems;
	int count;
	int i;

	if(!sub) return 1;
	if(sub->incompatible) return 0;
	if(sub->empty_constraint) return 0;
	if(!sup) return 1;
	if(sup->incompatible || sup->empty_constraint) return 0;

	if(sub->el_count > 0) {
		elems = (const asn1cnst_range_t * const *)sub->elements;
		count = sub->el_count;
	} else {
		single[0] = sub;
		elems = single;
		count = 1;
	}
	for(i = 0; i < count; i++) {
		if(!interval_in_range(elems[i]->left, elems[i]->right, sup))
			return 0;
	}
	return 1;
}

static int
ct_has_type(const asn1p_constraint_t *ct, enum asn1p_constraint_type_e ctype) {
	unsigned int i;
	if(!ct) return 0;
	if(ct->type == ctype) return 1;
	for(i = 0; i < ct->el_count; i++) {
		if(ct_has_type(ct->elements[i], ctype))
			return 1;
	}
	return 0;
}

static int
real_nan_in_subtype(const asn1p_constraint_t *ct) {
	unsigned int i;
	if(!ct) return 0;
	switch(ct->type) {
	case ACT_EL_VALUE:
		return ct->value && ct->value->type == ATV_REAL
			&& ct->value->value.v_double != ct->value->value.v_double;
	case ACT_CA_SET:
	case ACT_CA_INT:
		for(i = 0; i < ct->el_count; i++) {
			if(ct->elements[i]->type == ACT_EL_EXT) continue;
			if(!real_nan_in_subtype(ct->elements[i])) return 0;
		}
		return ct->el_count > 0;
	case ACT_CA_UNI:
	case ACT_CA_CSV:
		for(i = 0; i < ct->el_count; i++) {
			if(ct->elements[i]->type == ACT_EL_EXT) continue;
			if(real_nan_in_subtype(ct->elements[i])) return 1;
		}
		return 0;
	case ACT_CA_EXC:
		if(ct->el_count != 2) return 0;
		return real_nan_in_subtype(ct->elements[0])
			&& !real_nan_in_subtype(ct->elements[1]);
	case ACT_CA_AEX:
		if(ct->el_count != 1) return 0;
		return !real_nan_in_subtype(ct->elements[0]);
	default:
		return 0;
	}
}

static int
real_val_to_double(const asn1p_value_t *v, double *out, int *is_nan) {
	double mv = 0.0;
	char *mt = NULL, *b2m = NULL, *b2e = NULL;
	int mres;

	*is_nan = 0;
	if(!v) return 0;
	switch(v->type) {
	case ATV_REAL:
		*out = v->value.v_double;
		if(*out != *out) *is_nan = 1;
		return 1;
	case ATV_INTEGER:
		*out = (double)v->value.v_integer;
		return 1;
	case ATV_MIN:
		*out = -1.0 / 0.0;
		return 1;
	case ATV_MAX:
		*out = 1.0 / 0.0;
		return 1;
	case ATV_UNPARSED:
		mres = asn1f_real_mantissa_value(v, &mv, &mt, &b2m, &b2e);
		free(mt);
		free(b2m);
		free(b2e);
		if(mres > 0) {
			*out = mv;
			return 1;
		}
		return 0;
	default:
		return 0;
	}
}

static int
check_real_value_in_subtype(const asn1p_value_t *v,
			    const asn1p_constraint_t *gov_ct) {
	if(!v || !gov_ct) return 0;
	if(v->type == ATV_REAL) {
		double d = v->value.v_double;
		if(d != d)
			return real_nan_in_subtype(gov_ct) ? 0 : 1;
		if(v->real_b2m)
			return asn1constraint_real_b2_in_subtype(
				gov_ct, d, v->real_b2m, v->real_b2e) == 0;
		if(v->real_text)
			return asn1constraint_real_text_in_subtype(
				gov_ct, d, v->real_text) == 0;
		return asn1constraint_real_in_subtype(gov_ct, d) == 0;
	}
	if(v->type == ATV_INTEGER)
		return asn1constraint_real_in_subtype(
			gov_ct, (double)v->value.v_integer) == 0;
	if(v->type == ATV_UNPARSED) {
		double mv = 0.0;
		char *mt = NULL, *b2m = NULL, *b2e = NULL;
		int mres = asn1f_real_mantissa_value(v, &mv, &mt, &b2m, &b2e);
		int bad = 0;
		if(mres > 0) {
			int ok = b2m
				? asn1constraint_real_b2_in_subtype(
					gov_ct, mv, b2m, b2e)
				: mt
				? asn1constraint_real_text_in_subtype(
					gov_ct, mv, mt)
				: asn1constraint_real_in_subtype(gov_ct, mv);
			if(ok == 0) bad = 1;
		}
		free(mt);
		free(b2m);
		free(b2e);
		return bad;
	}
	return 0;
}

static int
check_real_valueset_in_subtype(const asn1p_constraint_t *vs_ct,
			       const asn1p_constraint_t *gov_ct,
			       int check_exc_rhs) {
	unsigned int i;
	if(!vs_ct || !gov_ct) return 0;
	if(check_exc_rhs && vs_ct->_contained_subtype) return 0;
	switch(vs_ct->type) {
	case ACT_EL_VALUE:
		return check_real_value_in_subtype(vs_ct->value, gov_ct);
	case ACT_EL_RANGE:
	case ACT_EL_LLRANGE:
	case ACT_EL_RLRANGE:
	case ACT_EL_ULRANGE: {
		int lopen = (vs_ct->type == ACT_EL_LLRANGE
			     || vs_ct->type == ACT_EL_ULRANGE);
		int ropen = (vs_ct->type == ACT_EL_RLRANGE
			     || vs_ct->type == ACT_EL_ULRANGE);
		double lo = 0.0, hi = 0.0;
		int lo_nan = 0, hi_nan = 0;
		if(check_exc_rhs) {
			if(vs_ct->range_start
			   && vs_ct->range_start->type != ATV_MIN
			   && check_real_value_in_subtype(
					vs_ct->range_start, gov_ct))
				return 1;
			if(vs_ct->range_stop
			   && vs_ct->range_stop->type != ATV_MAX
			   && check_real_value_in_subtype(
					vs_ct->range_stop, gov_ct))
				return 1;
			return 0;
		}
		if(!real_val_to_double(vs_ct->range_start, &lo, &lo_nan)
		   || !real_val_to_double(vs_ct->range_stop, &hi, &hi_nan)
		   || lo_nan || hi_nan)
			return 0;
		if(!lopen) {
			if(asn1constraint_real_in_subtype(gov_ct, lo) == 0)
				return 1;
		} else {
			double eps = (lo == 0.0) ? 1e-12
				: ((lo < 0.0 ? -lo : lo) * 1e-12);
			double lo_in = (lo < -1e300) ? -1e300 : (lo + eps);
			if(hi - lo > 0.0 && lo_in >= hi)
				lo_in = (lo + hi) * 0.5;
			if(asn1constraint_real_in_subtype(gov_ct, lo_in) == 0)
				return 1;
		}
		if(!ropen) {
			if(asn1constraint_real_in_subtype(gov_ct, hi) == 0)
				return 1;
		} else {
			double eps = (hi == 0.0) ? 1e-12
				: ((hi < 0.0 ? -hi : hi) * 1e-12);
			double hi_in = (hi > 1e300) ? 1e300 : (hi - eps);
			if(hi - lo > 0.0 && hi_in <= lo)
				hi_in = (lo + hi) * 0.5;
			if(asn1constraint_real_in_subtype(gov_ct, hi_in) == 0)
				return 1;
		}
		if(lo > -1e300 && hi < 1e300 && lo < hi) {
			double mid = (lo < 0.0 && hi > 0.0)
				? 0.0 : ((lo + hi) * 0.5);
			if(asn1constraint_real_in_subtype(gov_ct, mid) == 0)
				return 1;
		}
		return 0;
	}
	case ACT_CA_UNI:
	case ACT_CA_CSV:
	case ACT_CA_SET:
	case ACT_CA_INT:
		for(i = 0; i < vs_ct->el_count; i++) {
			if(vs_ct->elements[i]->type == ACT_EL_EXT) continue;
			if(check_real_valueset_in_subtype(
					vs_ct->elements[i], gov_ct,
					check_exc_rhs))
				return 1;
		}
		return 0;
	case ACT_CA_EXC:
		if(vs_ct->el_count >= 1
		   && check_real_valueset_in_subtype(
				vs_ct->elements[0], gov_ct, check_exc_rhs))
			return 1;
		if(check_exc_rhs && vs_ct->el_count >= 2
		   && check_real_valueset_in_subtype(
				vs_ct->elements[1], gov_ct, check_exc_rhs))
			return 1;
		return 0;
	case ACT_CA_AEX:
		if(check_exc_rhs && vs_ct->el_count >= 1)
			return check_real_valueset_in_subtype(
				vs_ct->elements[0], gov_ct, check_exc_rhs);
		return 0;
	default:
		return 0;
	}
}

struct constr_comp_val {
	const char *name;
	size_t nlen;
	const char *val;
	size_t vlen;
};

/* Iterate the comma-separated fields of an opaque brace value. */
static int
unbrace_value(const asn1p_value_t *v, const char **start, const char **end) {
	const char *p, *e;

	if(!v || v->type != ATV_UNPARSED || !v->value.string.buf) return 0;
	p = (const char *)v->value.string.buf;
	e = p + v->value.string.size;
	while(p < e && isspace((unsigned char)*p)) p++;
	while(e > p && isspace((unsigned char)e[-1])) e--;
	if(p >= e || *p != '{' || e[-1] != '}') return 0;
	*start = p + 1;
	*end = e - 1;
	return 1;
}

static const char *
skip_value_space(const char *p, const char *end) {
	while(p < end) {
		if(isspace((unsigned char)*p)) {
			p++;
		} else if(end - p >= 2 && p[0] == '-' && p[1] == '-') {
			p += 2;
			while(p < end && *p != '\n') {
				if(end - p >= 2 && p[0] == '-' && p[1] == '-') {
					p += 2;
					break;
				}
				p++;
			}
		} else if(end - p >= 2 && p[0] == '/' && p[1] == '*') {
			int depth = 1;
			p += 2;
			while(end - p >= 2 && depth) {
				if(p[0] == '/' && p[1] == '*') {
					depth++;
					p += 2;
				} else if(p[0] == '*' && p[1] == '/') {
					depth--;
					p += 2;
				} else {
					p++;
				}
			}
			if(depth) return end;
		} else {
			break;
		}
	}
	return p;
}

static int
next_braced_value(const char **cursor, const char *end,
		  const char **start, const char **stop) {
	const char *p = skip_value_space(*cursor, end);
	int depth = 0;
	char quote = 0;

	if(p == end) return 0;
	*start = p;
	while(p < end) {
		char ch = *p;
		if(!quote) {
			const char *next = skip_value_space(p, end);
			if(next != p) {
				p = next;
				continue;
			}
		}
		if(quote) {
			if(ch == quote) quote = 0;
		} else if(ch == '"' || ch == '\'') {
			quote = ch;
		} else if(ch == '{' || ch == '(') {
			depth++;
		} else if(ch == '}' || ch == ')') {
			if(--depth < 0) return -1;
		} else if(ch == ',' && depth == 0) {
			break;
		}
		p++;
	}
	if(depth || quote || p == *start) return -1;
	*cursor = p == end ? end : p + 1;
	while(p > *start && isspace((unsigned char)p[-1])) p--;
	*stop = p;
	return 1;
}

static const char *
value_identifier_end(const char *p, const char *end) {
	while(p < end && (isalnum((unsigned char)*p) || *p == '-')) {
		if(*p == '-' && end - p >= 2 && p[1] == '-') break;
		p++;
	}
	return p;
}

/* An unqualified DefinedValue is an entire comma-separated list part. */
/*
 * Does the text of the braced value v mention the identifier `name`, at any
 * depth and outside strings and comments? (A component name counts too: only
 * a reader of a value position looks the name up.)
 */
int
asn1f_braced_mentions(const asn1p_value_t *v, const char *name) {
	const char *p, *end;
	size_t len = strlen(name);

	if(!unbrace_value(v, &p, &end)) return 0;
	while((p = skip_value_space(p, end)) < end) {
		if(*p == '"' || *p == '\'') {
			char quote = *p++;
			while(p < end && *p != quote) p++;
			if(p < end) p++;
		} else if(isalnum((unsigned char)*p)) {
			const char *start = p;
			while(p < end && (isalnum((unsigned char)*p)
			      || (*p == '-' && p + 1 < end
				  && isalnum((unsigned char)p[1]))))
				p++;
			if((size_t)(p - start) == len
			   && memcmp(start, name, len) == 0)
				return 1;
		} else {
			p++;
		}
	}
	return 0;
}

/*
 * A comma of a braced value that no component value precedes or follows.
 * Comments are still in the text of the value (X.680 12.6).
 */
static int
has_stray_comma(const asn1p_value_t *v) {
	const char *p, *e, *start, *stop;
	int ret, comma = 0;

	if(!unbrace_value(v, &p, &e)) return 0;
	while((ret = next_braced_value(&p, e, &start, &stop)) > 0) {
		stop = skip_value_space(stop, e);
		comma = stop < e && *stop == ',';
	}
	return ret < 0 || comma;
}

/* The components of a braced SEQUENCE or SET value: their number (-1: not
 * readable) and a list to free(), as long as the value has them. */
static int
parse_seq_value_comps(const asn1p_value_t *v, struct constr_comp_val **outp) {
	const char *p, *e, *start, *stop;
	struct constr_comp_val *out = NULL;
	int count = 0, cap = 0, ret;

	*outp = NULL;
	if(!unbrace_value(v, &p, &e)) return -1;
	while((ret = next_braced_value(&p, e, &start, &stop)) > 0) {
		const char *name_end = value_identifier_end(start, stop);
		if(name_end == start) { free(out); return -1; }
		if(count == cap) {
			struct constr_comp_val *t = realloc(out,
				(size_t)(cap ? cap * 2 : 16) * sizeof(*out));
			if(!t) { free(out); return -1; }
			out = t;
			cap = cap ? cap * 2 : 16;
		}
		out[count].name = start;
		out[count].nlen = (size_t)(name_end - start);
		name_end = skip_value_space(name_end, stop);
		out[count].val = name_end;
		out[count].vlen = (size_t)(stop - name_end);
		count++;
	}
	if(ret < 0) { free(out); return -1; }
	*outp = out;
	return count;
}

static int
is_collection(asn1p_expr_type_e etype) {
	return etype == ASN_CONSTR_SEQUENCE_OF || etype == ASN_CONSTR_SET_OF;
}

static int
is_structured_value(asn1p_expr_type_e etype) {
	return is_collection(etype) || etype == ASN_CONSTR_SEQUENCE
		|| etype == ASN_CONSTR_SET || etype == ASN_CONSTR_CHOICE;
}

static int
check_valueset_values_in_subtype(arg_t *arg,
				 const asn1p_constraint_t *vs_ct,
				 const asn1p_constraint_t *gov_ct,
				 asn1p_expr_t *gov_top,
				 int check_exc_rhs);

static int
check_constr_valueset_in_subtype(arg_t *arg, asn1p_expr_t *gov_top,
				 const asn1p_constraint_t *vs_ct,
				 const asn1p_constraint_t *gov_ct,
				 asn1p_module_t *vs_mod, int lineno,
				 int check_exc_rhs);

/*
 * A component of a value whose type is open is written as Type : Value
 * (X.681 14.6); the Value is one of that Type (14.8). A name or a type which
 * cannot be told here is accepted.
 */
static int
open_member_value_wrong(arg_t *arg, const asn1p_value_t *parsed,
			const char *raw, size_t rlen, asn1p_module_t *mod,
			int lineno) {
	asn1p_constraint_t *ct = NULL;
	const asn1p_value_t *v = parsed;
	const asn1p_expr_t *e, *type;
	arg_t quiet = *arg;
	int wrong = 0;

	/* the text of an instance may name dummies (X.683 8) */
	for(e = arg->expr; e; e = e->parent_expr)
		if(e->lhs_params || e->spec_index >= 0) return 0;
	if(!v && raw && rlen > 0) {
		char *buf = malloc(rlen + 5);
		if(!buf) return 0;
		memcpy(buf, "{ ", 2);
		memcpy(buf + 2, raw, rlen);
		memcpy(buf + 2 + rlen, "\n}", 3);
		ct = asn1f_parse_valueset_buf(buf, rlen + 4, mod, lineno);
		free(buf);
		v = ct && ct->type == ACT_EL_VALUE ? ct->value : NULL;
	}
	if(v && v->type == ATV_OPEN_TYPE) {
		type = v->value.open_type.type->value.v_type;
		quiet.eh = _quiet_log;
		quiet.mod = mod ? mod : arg->mod;
		quiet.check_only = 1;
		if(type->expr_type != A1TC_REFERENCE
		   || asn1f_lookup_symbol(&quiet, NULL, type->reference))
			wrong = asn1f_check_open_type_value(&quiet, v, lineno)
				!= 0;
	}
	asn1p_constraint_free(ct);
	return wrong;
}

static int
check_comp_val_against_ct(arg_t *arg, asn1p_expr_t *comp,
			  const asn1p_constraint_t *ct,
			  const asn1p_value_t *parsed_val,
			  const char *raw, size_t rlen,
			  asn1p_module_t *mod, int lineno) {
	asn1p_constraint_t *tmp_ct = NULL;
	asn1p_expr_t *cterm;
	asn1p_expr_t *probe;
	arg_t carg;
	int bad = 0;

	if(!comp) return 0;
	cterm = asn1f_find_terminal_type(arg, comp);
	if(!cterm || cterm->expr_type == A1TC_INVALID
	   || cterm->expr_type == A1TC_REFERENCE)
		return 0;
	/* A time value is a notation of its type, with or without subtype */
	if(!ct && asn1f_time_kind(cterm->expr_type) < 0) return 0;

	if(parsed_val) {
		tmp_ct = asn1p_constraint_new(lineno, mod);
		if(!tmp_ct) return 0;
		tmp_ct->type = ACT_EL_VALUE;
		tmp_ct->value = asn1p_value_clone(
			(asn1p_value_t *)(uintptr_t)parsed_val);
	} else if(raw && rlen > 0) {
		char *wbuf = malloc(rlen + 5);
		if(!wbuf) return 0;
		wbuf[0] = '{';
		wbuf[1] = ' ';
		memcpy(wbuf + 2, raw, rlen);
		/* a new line ends a "--" comment at the end of the text */
		wbuf[2 + rlen] = '\n';
		wbuf[3 + rlen] = '}';
		wbuf[4 + rlen] = '\0';
		tmp_ct = asn1f_parse_valueset_buf(wbuf, rlen + 4, mod, lineno);
		free(wbuf);
		if(!tmp_ct) return 0;
		/* "Type : Value" of a member of an open type is not judged */
		if(tmp_ct->type == ACT_EL_VALUE && tmp_ct->value
		   && tmp_ct->value->type == ATV_OPEN_TYPE) {
			asn1p_constraint_free(tmp_ct);
			return 0;
		}
	} else {
		return 0;
	}

	if(asn1f_time_kind(cterm->expr_type) >= 0) {
		int tk = asn1f_time_kind(cterm->expr_type);
		const asn1p_value_t *tv = tmp_ct->type == ACT_EL_VALUE
			? tmp_ct->value : NULL;
		if(tv && tv->type != ATV_REFERENCED) {
			char *canon = asn1f_time_canon(tk, tv);
			bad = !canon
			      || !asn1f_time_in_subtype(ct, tk, canon, 0);
			free(canon);
		}
		asn1p_constraint_free(tmp_ct);
		return bad;
	}

	probe = asn1p_expr_clone(cterm, 0);
	if(!probe) {
		asn1p_constraint_free(tmp_ct);
		return 0;
	}
	asn1p_constraint_free(probe->constraints);
	asn1p_constraint_free(probe->combined_constraints);
	probe->constraints = asn1p_constraint_clone(
		(asn1p_constraint_t *)(uintptr_t)ct);
	probe->combined_constraints = NULL;
	probe->module = ct->module ? ct->module : arg->mod;
	probe->_lineno = lineno;

	carg = *arg;
	carg.expr = probe;
	carg.mod = probe->module;
	if(!asn1f_resolve_constraints(&carg) && !asn1f_check_constraints(&carg)) {
		const asn1p_constraint_t *rct = probe->constraints;
		probe->module = mod ? mod : arg->mod;
		carg.mod = probe->module;
		if(asn1constraint_resolve(&carg, tmp_ct, cterm->expr_type, 0))
			goto done;
		if(cterm->expr_type == ASN_BASIC_INTEGER
		   || cterm->expr_type == ASN_BASIC_ENUMERATED) {
			asn1cnst_range_t *vr = asn1constraint_compute_constraint_range(
				probe->Identifier, cterm->expr_type, tmp_ct,
				ACT_EL_RANGE, 0, 0, CPR_noflags);
			asn1cnst_range_t *gr = asn1constraint_compute_constraint_range(
				probe->Identifier, cterm->expr_type, rct,
				ACT_EL_RANGE, 0, 0, CPR_noflags);
			if(vr && gr && !range_is_subset(vr, gr))
				bad = 1;
			asn1constraint_range_free(vr);
			asn1constraint_range_free(gr);
		} else if(cterm->expr_type == ASN_BASIC_REAL) {
			if(check_real_valueset_in_subtype(tmp_ct, rct, 0))
				bad = 1;
		} else if(is_structured_value(cterm->expr_type)) {
			bad = check_constr_valueset_in_subtype(
				arg, cterm, tmp_ct, rct, mod, lineno, 0);
		} else if(cterm->expr_type == ASN_BASIC_BOOLEAN
			  || (cterm->expr_type & ASN_STRING_MASK)
			  || cterm->expr_type == ASN_BASIC_BIT_STRING
			  || cterm->expr_type == ASN_BASIC_OCTET_STRING) {
			if(check_valueset_values_in_subtype(arg, tmp_ct, rct,
							    cterm, 0))
				bad = 1;
		}
	}
done:
	asn1p_expr_free(probe);
	asn1p_constraint_free(tmp_ct);
	return bad;
}

static int
constr_val_wcomps_seq(arg_t *arg, asn1p_expr_t *gov_top,
		      const asn1p_constraint_t *w, unsigned int first, int full,
		      const struct constr_comp_val *comps, int ncomps,
		      asn1p_module_t *vs_mod, int lineno);

static int
constr_val_satisfies_wcomps(arg_t *arg, asn1p_expr_t *gov_top,
			    const asn1p_constraint_t *w,
			    const asn1p_value_t *v,
			    asn1p_module_t *vs_mod, int lineno) {
	int full = !(w->el_count && w->elements[0]->type == ACT_EL_EXT);
	unsigned int first = full ? 0 : 1;
	unsigned int i;

	if(gov_top->expr_type == ASN_CONSTR_CHOICE) {
		const char *alt;
		const asn1p_value_t *aval;
		const asn1p_constraint_t *found = NULL;
		asn1p_expr_t *m;
		int flags = 0, idx = -1;

		if(!v || v->type != ATV_CHOICE_IDENTIFIER
		   || !v->value.choice_identifier.identifier)
			return -1;
		alt = v->value.choice_identifier.identifier;
		aval = v->value.choice_identifier.value;

		for(i = first; i < w->el_count; i++) {
			const asn1p_constraint_t *nc = w->elements[i];
			const char *n = (nc->value && nc->value->type == ATV_REFERENCED
					 && nc->value->value.reference
					 && nc->value->value.reference->comp_count == 1)
				? nc->value->value.reference->components[0].name
				: NULL;
			if(!n) continue;
			if(!strcmp(n, alt)) {
				found = nc;
			} else if(nc->presence == ACPRES_PRESENT) {
				return 0;
			}
		}
		if(!found)
			return full ? 0 : 1;
		if(found->presence == ACPRES_ABSENT)
			return 0;
		if(found->el_count == 1 && aval) {
			m = asn1f_inner_component(gov_top, alt, &flags, &idx);
			if(m && check_comp_val_against_ct(
					arg, m, found->elements[0], aval,
					NULL, 0, vs_mod, lineno))
				return 0;
		}
		return 1;
	}

	if(gov_top->expr_type == ASN_CONSTR_SEQUENCE
	   || gov_top->expr_type == ASN_CONSTR_SET) {
		struct constr_comp_val *comps = NULL;
		int ncomps;
		int wres;

		ncomps = parse_seq_value_comps(v, &comps);
		if(ncomps < 0)
			return -1;
		wres = constr_val_wcomps_seq(arg, gov_top, w, first, full,
					     comps, ncomps, vs_mod, lineno);
		free(comps);
		return wres;
	}
	return 1;
}

/* WITH COMPONENTS against the named components of a SEQUENCE or SET value */
static int
constr_val_wcomps_seq(arg_t *arg, asn1p_expr_t *gov_top,
		      const asn1p_constraint_t *w, unsigned int first, int full,
		      const struct constr_comp_val *comps, int ncomps,
		      asn1p_module_t *vs_mod, int lineno) {
	{
		int k;
		unsigned int i;
		asn1p_expr_t *m;
		int flags = 0, idx = -1;

		for(i = first; i < w->el_count; i++) {
			const asn1p_constraint_t *nc = w->elements[i];
			const char *n = (nc->value && nc->value->type == ATV_REFERENCED
					 && nc->value->value.reference
					 && nc->value->value.reference->comp_count == 1)
				? nc->value->value.reference->components[0].name
				: NULL;
			int present = -1;
			if(!n) continue;
			for(k = 0; k < ncomps; k++) {
				if(strlen(n) == comps[k].nlen
				   && !memcmp(n, comps[k].name, comps[k].nlen)) {
					present = k;
					break;
				}
			}
			if(nc->presence == ACPRES_ABSENT && present >= 0)
				return 0;
			m = asn1f_inner_component(gov_top, n, &flags, &idx);
			if(present < 0
			   && (nc->presence == ACPRES_PRESENT
			       || (m && full && nc->presence == ACPRES_DEFAULT
				   && (flags & ASN1F_INNER_OPTIONAL))))
				return 0;
			if(m && nc->el_count == 1) {
				if(present >= 0) {
					if(check_comp_val_against_ct(
							arg, m, nc->elements[0], NULL,
							comps[present].val, comps[present].vlen,
							vs_mod, lineno))
						return 0;
				} else if(m->marker.default_value
					  && check_comp_val_against_ct(
						arg, m, nc->elements[0],
						m->marker.default_value, NULL, 0,
						m->module, m->_lineno)) {
					return 0;
				}
			}
		}
		if(full) {
			for(k = 0; k < ncomps; k++) {
				int listed = 0;
				for(i = first; i < w->el_count; i++) {
					const asn1p_constraint_t *nc = w->elements[i];
					const char *n = (nc->value
							 && nc->value->type == ATV_REFERENCED
							 && nc->value->value.reference
							 && nc->value->value.reference->comp_count == 1)
						? nc->value->value.reference->components[0].name
						: NULL;
					if(n && strlen(n) == comps[k].nlen
					   && !memcmp(n, comps[k].name, comps[k].nlen)) {
						listed = 1;
						break;
					}
				}
				if(!listed) {
					/* A full specification implies ABSENT only
					 * for components that can be constrained to it. */
					for(idx = 0;
					    (m = asn1f_inner_component_at(gov_top, idx, &flags));
					    idx++) {
						if(m->Identifier
						   && strlen(m->Identifier) == comps[k].nlen
						   && !memcmp(m->Identifier, comps[k].name,
							      comps[k].nlen))
							break;
					}
					if(!m || (flags & ASN1F_INNER_OPTIONAL)) return 0;
				}
			}
		}
		return 1;
	}
	return 1;
}

static int
collection_satisfies_ct(arg_t *arg, asn1p_expr_t *gov_top,
			const asn1p_constraint_t *ct, const asn1p_value_t *v,
			asn1p_module_t *vs_mod, int lineno) {
	asn1p_expr_t *member = TQ_FIRST(&gov_top->members);
	const char *p, *e, *start, *stop;
	asn1c_integer_t count = 0;
	int ret;

	if(!member || !unbrace_value(v, &p, &e)) return -1;
	while((ret = next_braced_value(&p, e, &start, &stop)) > 0) {
		if(ct->type == ACT_CT_WCOMP) {
			if(member->Identifier) {
				size_t len = strlen(member->Identifier);
				if((size_t)(stop - start) <= len
				   || memcmp(start, member->Identifier, len)
				   || skip_value_space(start + len, stop) == start + len)
					return -1;
				start = skip_value_space(start + len, stop);
			}
			if(check_comp_val_against_ct(arg, member, ct->elements[0],
					NULL, start, (size_t)(stop - start), vs_mod, lineno))
				return 0;
		}
		count++;
	}
	if(ret < 0) return -1;
	return ct->type == ACT_CT_SIZE
		? asn1constraint_size_in_subtype(ct, count) : 1;
}

/* 1 = satisfies, 0 = violates, -1 = cannot be evaluated here. */
static int
constr_val_satisfies_ct(arg_t *arg, asn1p_expr_t *gov_top,
			const asn1p_constraint_t *gov_ct,
			const asn1p_value_t *v,
			asn1p_module_t *vs_mod, int lineno) {
	unsigned int i;
	int result, left, right;
	if(!gov_ct) return 1;
	switch(gov_ct->type) {
	case ACT_CT_WCOMPS:
		return constr_val_satisfies_wcomps(
			arg, gov_top, gov_ct, v, vs_mod, lineno);
	case ACT_CT_WCOMP:
	case ACT_CT_SIZE:
		if(is_collection(gov_top->expr_type) && gov_ct->el_count == 1)
			return collection_satisfies_ct(
				arg, gov_top, gov_ct, v, vs_mod, lineno);
		return -1;
	case ACT_CA_SET:
	case ACT_CA_INT:
	case ACT_CA_UNI:
	case ACT_CA_CSV: {
		int union_ct = gov_ct->type == ACT_CA_UNI
			|| gov_ct->type == ACT_CA_CSV;
		int decisive = union_ct ? 1 : 0;
		result = !decisive;
		for(i = 0; i < gov_ct->el_count; i++) {
			int child;
			if(gov_ct->elements[i]->type == ACT_EL_EXT) continue;
			child = constr_val_satisfies_ct(
				arg, gov_top, gov_ct->elements[i], v, vs_mod, lineno);
			if(child == decisive) return decisive;
			if(child < 0) result = -1;
		}
		return result;
	}
	case ACT_CA_EXC:
		if(gov_ct->el_count != 2) return -1;
		left = constr_val_satisfies_ct(
			arg, gov_top, gov_ct->elements[0], v, vs_mod, lineno);
		right = constr_val_satisfies_ct(
			arg, gov_top, gov_ct->elements[1], v, vs_mod, lineno);
		if(left == 0 || right == 1) return 0;
		return left == 1 && right == 0 ? 1 : -1;
	case ACT_CA_AEX:
		if(gov_ct->el_count != 1) return -1;
		result = constr_val_satisfies_ct(
			arg, gov_top, gov_ct->elements[0], v, vs_mod, lineno);
		return result < 0 ? -1 : !result;
	default:
		return -1;
	}
}

static int
check_constr_valueset_in_subtype(arg_t *arg, asn1p_expr_t *gov_top,
				 const asn1p_constraint_t *vs_ct,
				 const asn1p_constraint_t *gov_ct,
				 asn1p_module_t *vs_mod, int lineno,
				 int check_exc_rhs) {
	unsigned int i;
	if(!vs_ct || !gov_ct) return 0;
	if(check_exc_rhs && vs_ct->_contained_subtype) return 0;
	switch(vs_ct->type) {
	case ACT_EL_VALUE:
		return constr_val_satisfies_ct(
			arg, gov_top, gov_ct, vs_ct->value, vs_mod, lineno) == 0;
	case ACT_CA_UNI:
	case ACT_CA_CSV:
	case ACT_CA_SET:
	case ACT_CA_INT:
		for(i = 0; i < vs_ct->el_count; i++) {
			if(vs_ct->elements[i]->type == ACT_EL_EXT) continue;
			if(check_constr_valueset_in_subtype(
					arg, gov_top, vs_ct->elements[i],
					gov_ct, vs_mod, lineno, check_exc_rhs))
				return 1;
		}
		return 0;
	case ACT_CA_EXC:
		if(vs_ct->el_count >= 1
		   && check_constr_valueset_in_subtype(
				arg, gov_top, vs_ct->elements[0],
				gov_ct, vs_mod, lineno, check_exc_rhs))
			return 1;
		if(check_exc_rhs && vs_ct->el_count >= 2
		   && check_constr_valueset_in_subtype(
				arg, gov_top, vs_ct->elements[1],
				gov_ct, vs_mod, lineno, check_exc_rhs))
			return 1;
		return 0;
	case ACT_CA_AEX:
		if(check_exc_rhs && vs_ct->el_count >= 1)
			return check_constr_valueset_in_subtype(
				arg, gov_top, vs_ct->elements[0],
				gov_ct, vs_mod, lineno, check_exc_rhs);
		return 0;
	default:
		return 0;
	}
}

/*
 * Find the highest bit index of a named-bit `{ id1, id2, ... }` value
 * against gov_top->members (-1 for `{ }`). Returns 1 on success, 0 if
 * it cannot be resolved.
 */
static int
named_bits_highest(const asn1p_expr_t *gov_top, const asn1p_value_t *v,
		   asn1c_integer_t *highest_out) {
	const char *p, *e, *start, *stop;
	asn1c_integer_t highest = -1;
	int ret;

	if(!TQ_FIRST(&gov_top->members) || !unbrace_value(v, &p, &e))
		return 0;
	while((ret = next_braced_value(&p, e, &start, &stop)) > 0) {
		asn1p_expr_t *bit;
		const char *name_end = value_identifier_end(start, stop);
		size_t len;
		if(name_end == start || skip_value_space(name_end, stop) != stop)
			return 0;
		len = (size_t)(name_end - start);
		TQ_FOR(bit, &gov_top->members, next) {
			if(bit->Identifier && strlen(bit->Identifier) == len
			   && !memcmp(bit->Identifier, start, len))
				break;
		}
		if(!bit || !bit->value || bit->value->type != ATV_INTEGER)
			return 0;
		if(bit->value->value.v_integer < 0)
			return 0;
		if(bit->value->value.v_integer > highest)
			highest = bit->value->value.v_integer;
	}
	if(ret < 0) return 0;

	*highest_out = highest;
	return 1;
}

/*
 * Parse a named-bit `{ id1, id2, ... }` value into a bit vector.
 * Returns 1 on success, or 0 if it cannot be resolved or is too large.
 */
static int
named_bits_to_vec(const asn1p_expr_t *gov_top, const asn1p_value_t *v,
		  uint8_t **bits_out, asn1c_integer_t *nbits_out) {
	const char *p, *e, *start, *stop;
	asn1c_integer_t highest = -1;
	uint8_t *bits = NULL;

	if(!named_bits_highest(gov_top, v, &highest))
		return 0;
	if(highest > (1 << 20))
		return 0;

	if(highest >= 0) {
		size_t nbytes = (size_t)(highest / 8 + 1);
		bits = calloc(nbytes, 1);
		if(!bits) return 0;
		unbrace_value(v, &p, &e);
		while(next_braced_value(&p, e, &start, &stop) > 0) {
			asn1p_expr_t *bit;
			const char *name_end = value_identifier_end(start, stop);
			size_t len = (size_t)(name_end - start);
			asn1c_integer_t idx;
			TQ_FOR(bit, &gov_top->members, next) {
				if(bit->Identifier && strlen(bit->Identifier) == len
				   && !memcmp(bit->Identifier, start, len))
					break;
			}
			idx = bit->value->value.v_integer;
			bits[idx / 8] |= (uint8_t)(1u << (7 - (idx % 8)));
		}
	}

	*bits_out = bits;
	*nbits_out = highest + 1;
	return 1;
}

static int
bitstring_get_bit(const uint8_t *bits, asn1c_integer_t nbits,
		  asn1c_integer_t idx) {
	if(!bits || idx < 0 || idx >= nbits)
		return 0;
	return (bits[idx / 8] >> (7 - (idx % 8))) & 1;
}

static asn1c_integer_t
bitstring_last_one(const uint8_t *bits, asn1c_integer_t nbits) {
	asn1c_integer_t i;
	for(i = nbits - 1; i >= 0; i--) {
		if(bitstring_get_bit(bits, nbits, i))
			return i;
	}
	return -1;
}

static int
bitstring_values_equal(const asn1p_expr_t *gov_top,
		       const asn1p_value_t *a, const asn1p_value_t *b) {
	const uint8_t *bits_a = NULL, *bits_b = NULL;
	uint8_t *alloc_a = NULL, *alloc_b = NULL;
	asn1c_integer_t nbits_a = 0, nbits_b = 0;
	int has_named = (TQ_FIRST(&gov_top->members) != NULL);
	int strip_trailing;
	int eq = 1;

	if(a->type == ATV_BITVECTOR) {
		if(a->value.binary_vector.size_in_bits < 0) return -1;
		bits_a = a->value.binary_vector.bits;
		nbits_a = (asn1c_integer_t)a->value.binary_vector.size_in_bits;
	} else if(a->type == ATV_UNPARSED) {
		if(!named_bits_to_vec(gov_top, a, &alloc_a, &nbits_a))
			return -1;
		bits_a = alloc_a;
	} else {
		return -1;
	}

	if(b->type == ATV_BITVECTOR) {
		if(b->value.binary_vector.size_in_bits < 0) {
			free(alloc_a);
			return -1;
		}
		bits_b = b->value.binary_vector.bits;
		nbits_b = (asn1c_integer_t)b->value.binary_vector.size_in_bits;
	} else if(b->type == ATV_UNPARSED) {
		if(!named_bits_to_vec(gov_top, b, &alloc_b, &nbits_b)) {
			free(alloc_a);
			return -1;
		}
		bits_b = alloc_b;
	} else {
		free(alloc_a);
		return -1;
	}

	/*
	 * X.680 22.6, 22.7, 22.15, 22.18: with a NamedBitList (or `{ ... }`
	 * notation), trailing 0 bits do not distinguish abstract values;
	 * without a NamedBitList, literal bit lengths are significant.
	 */
	strip_trailing = has_named
		|| a->type == ATV_UNPARSED || b->type == ATV_UNPARSED;
	if(strip_trailing) {
		asn1c_integer_t la = bitstring_last_one(bits_a, nbits_a);
		asn1c_integer_t lb = bitstring_last_one(bits_b, nbits_b);
		asn1c_integer_t i;
		if(la != lb) {
			eq = 0;
		} else {
			for(i = 0; i <= la; i++) {
				if(bitstring_get_bit(bits_a, nbits_a, i)
				   != bitstring_get_bit(bits_b, nbits_b, i)) {
					eq = 0;
					break;
				}
			}
		}
	} else {
		asn1c_integer_t i;
		if(nbits_a != nbits_b) {
			eq = 0;
		} else {
			for(i = 0; i < nbits_a; i++) {
				if(bitstring_get_bit(bits_a, nbits_a, i)
				   != bitstring_get_bit(bits_b, nbits_b, i)) {
					eq = 0;
					break;
				}
			}
		}
	}

	free(alloc_a);
	free(alloc_b);
	return eq;
}

static int
octetstring_values_equal(const asn1p_value_t *a, const asn1p_value_t *b) {
	size_t len_a, len_b;
	int rem_a, rem_b;
	uint8_t mask_a, mask_b;

	if(a->type != ATV_BITVECTOR || b->type != ATV_BITVECTOR
	   || a->value.binary_vector.size_in_bits < 0
	   || b->value.binary_vector.size_in_bits < 0)
		return -1;

	/* X.680 23.6, 23.8: padded with trailing zero bits to full octets. */
	len_a = ((size_t)a->value.binary_vector.size_in_bits + 7) / 8;
	len_b = ((size_t)b->value.binary_vector.size_in_bits + 7) / 8;
	if(len_a != len_b) return 0;
	if(len_a == 0) return 1;
	if(len_a > 1
	   && memcmp(a->value.binary_vector.bits,
		     b->value.binary_vector.bits, len_a - 1) != 0)
		return 0;
	rem_a = a->value.binary_vector.size_in_bits % 8;
	rem_b = b->value.binary_vector.size_in_bits % 8;
	mask_a = rem_a ? (uint8_t)(0xFFu << (8 - rem_a)) : 0xFFu;
	mask_b = rem_b ? (uint8_t)(0xFFu << (8 - rem_b)) : 0xFFu;
	return ((a->value.binary_vector.bits[len_a - 1] & mask_a)
		== (b->value.binary_vector.bits[len_b - 1] & mask_b)) ? 1 : 0;
}

/*
 * Evaluate a governor constraint as a set expression for a BIT STRING or
 * OCTET STRING value at a fixed length `len`: 1 in set, 0 outside set, -1 unknown.
 */
static int
bit_or_octet_val_satisfies_ct(const asn1p_constraint_t *gov_ct,
			      const asn1p_expr_t *gov_top,
			      const asn1p_value_t *v,
			      asn1c_integer_t len) {
	asn1p_expr_type_e etype = gov_top->expr_type;
	unsigned int i;
	int result, left, right;

	if(!gov_ct) return 1;
	switch(gov_ct->type) {
	case ACT_CT_SIZE:
		return asn1constraint_size_in_subtype(gov_ct, len);
	case ACT_EL_VALUE:
		if(!gov_ct->value) return -1;
		if(etype == ASN_BASIC_OCTET_STRING)
			return octetstring_values_equal(v, gov_ct->value);
		if(etype == ASN_BASIC_BIT_STRING)
			return bitstring_values_equal(gov_top, v, gov_ct->value);
		return -1;
	case ACT_CA_UNI:
	case ACT_CA_CSV:
		result = 0;
		for(i = 0; i < gov_ct->el_count; i++) {
			int child;
			if(gov_ct->elements[i]->type == ACT_EL_EXT) continue;
			child = bit_or_octet_val_satisfies_ct(
				gov_ct->elements[i], gov_top, v, len);
			if(child == 1) return 1;
			if(child < 0) result = -1;
		}
		return result;
	case ACT_CA_SET:
	case ACT_CA_INT:
		result = 1;
		for(i = 0; i < gov_ct->el_count; i++) {
			int child;
			if(gov_ct->elements[i]->type == ACT_EL_EXT) continue;
			child = bit_or_octet_val_satisfies_ct(
				gov_ct->elements[i], gov_top, v, len);
			if(child == 0) return 0;
			if(child < 0) result = -1;
		}
		return result;
	case ACT_CA_EXC:
		if(gov_ct->el_count != 2) return -1;
		left = bit_or_octet_val_satisfies_ct(
			gov_ct->elements[0], gov_top, v, len);
		if(left == 0) return 0;
		right = bit_or_octet_val_satisfies_ct(
			gov_ct->elements[1], gov_top, v, len);
		if(right == 1) return 0;
		return (left == 1 && right == 0) ? 1 : -1;
	case ACT_CA_AEX:
		if(gov_ct->el_count != 1) return -1;
		result = bit_or_octet_val_satisfies_ct(
			gov_ct->elements[0], gov_top, v, len);
		return result < 0 ? -1 : !result;
	default:
		return -1;
	}
}

struct size_cand_list {
	asn1c_integer_t *vals;
	size_t count;
	size_t cap;
};

static int
add_size_cand(struct size_cand_list *list, asn1c_integer_t x) {
	size_t i;
	for(i = 0; i < list->count; i++) {
		if(list->vals[i] == x) return 0;
	}
	if(list->count == list->cap) {
		size_t ncap = list->cap ? list->cap * 2 : 16;
		asn1c_integer_t *nv = realloc(list->vals, ncap * sizeof(*nv));
		if(!nv) return -1;
		list->vals = nv;
		list->cap = ncap;
	}
	list->vals[list->count++] = x;
	return 0;
}

static int
collect_size_endpoints(const asn1p_constraint_t *ct, const asn1p_expr_t *gov_top,
		       asn1c_integer_t min_len, struct size_cand_list *list) {
	unsigned int i;
	if(!ct) return 0;
	if(ct->type == ACT_CT_SIZE) {
		asn1cnst_range_t *sizes = asn1constraint_compute_constraint_range(
			gov_top->Identifier, ASN_BASIC_BIT_STRING, ct,
			ACT_CT_SIZE, 0, 0, CPR_noflags);
		int k;
		if(!sizes) return 0;
		for(k = 0; k < (sizes->el_count ? sizes->el_count : 1); k++) {
			const asn1cnst_range_t *r = sizes->el_count
				? sizes->elements[k] : sizes;
			if(r->left.type == ARE_VALUE && r->left.value >= min_len) {
				if(add_size_cand(list, r->left.value)) {
					asn1constraint_range_free(sizes);
					return -1;
				}
			}
			if(r->right.type == ARE_VALUE) {
				if(r->right.value >= min_len
				   && add_size_cand(list, r->right.value)) {
					asn1constraint_range_free(sizes);
					return -1;
				}
				if(r->right.value < INT64_MAX
				   && r->right.value + 1 >= min_len
				   && add_size_cand(list, r->right.value + 1)) {
					asn1constraint_range_free(sizes);
					return -1;
				}
			}
		}
		asn1constraint_range_free(sizes);
		return 0;
	}
	for(i = 0; i < ct->el_count; i++) {
		if(collect_size_endpoints(ct->elements[i], gov_top, min_len, list))
			return -1;
	}
	return 0;
}

static int
bit_or_octet_value_in_ct(const asn1p_constraint_t *gov_ct,
			 const asn1p_expr_t *gov_top,
			 const asn1p_value_t *v) {
	asn1p_expr_type_e etype = gov_top->expr_type;
	asn1c_integer_t highest = -1;
	asn1c_integer_t min_len;
	struct size_cand_list list = { NULL, 0, 0 };
	size_t i;
	int has_unknown = 0;

	if(etype == ASN_BASIC_OCTET_STRING) {
		asn1c_integer_t sz;
		if(v->type != ATV_BITVECTOR
		   || v->value.binary_vector.size_in_bits < 0)
			return -1;
		sz = ((asn1c_integer_t)v->value.binary_vector.size_in_bits + 7)
			/ 8;
		return bit_or_octet_val_satisfies_ct(gov_ct, gov_top, v, sz);
	}
	if(etype != ASN_BASIC_BIT_STRING)
		return -1;

	/*
	 * Without a NamedBitList, a literal has its exact bit length
	 * (X.680 22.18 EXAMPLE).
	 */
	if(v->type == ATV_BITVECTOR && !TQ_FIRST(&gov_top->members)) {
		if(v->value.binary_vector.size_in_bits < 0) return -1;
		return bit_or_octet_val_satisfies_ct(
			gov_ct, gov_top, v,
			(asn1c_integer_t)v->value.binary_vector.size_in_bits);
	}

	/*
	 * With a NamedBitList (or `{ ... }` notation), trailing 0 bits are free
	 * (X.680 22.7, 22.18), so the value stands for all lengths L >= highest + 1.
	 * Accept if any L satisfies gov_ct; refuse only if every L fails.
	 */
	if(v->type == ATV_UNPARSED) {
		if(!named_bits_highest(gov_top, v, &highest))
			return -1;
	} else if(v->type == ATV_BITVECTOR) {
		if(v->value.binary_vector.size_in_bits < 0) return -1;
		highest = bitstring_last_one(
			v->value.binary_vector.bits,
			(asn1c_integer_t)v->value.binary_vector.size_in_bits);
	} else {
		return -1;
	}

	min_len = highest + 1;
	if(add_size_cand(&list, min_len)
	   || collect_size_endpoints(gov_ct, gov_top, min_len, &list)) {
		free(list.vals);
		return -1;
	}
	for(i = 0; i < list.count; i++) {
		int r = bit_or_octet_val_satisfies_ct(
			gov_ct, gov_top, v, list.vals[i]);
		if(r == 1) {
			free(list.vals);
			return 1;
		}
		if(r < 0) has_unknown = 1;
	}
	free(list.vals);
	return has_unknown ? -1 : 0;
}

static const asn1p_expr_t *
find_plain_containing_type(const asn1p_constraint_t *ct) {
	if(!ct) return NULL;
	if(ct->type == ACT_CT_CTNG && !ct->encoding
	   && ct->value && ct->value->type == ATV_TYPE)
		return ct->value->value.v_type;
	if(ct->type == ACT_CA_SET || ct->type == ACT_CA_INT
	   || ct->type == ACT_CA_CSV) {
		for(unsigned int i = 0; i < ct->el_count; i++) {
			const asn1p_expr_t *t = find_plain_containing_type(ct->elements[i]);
			if(t) return t;
		}
	}
	return NULL;
}

static int
check_valueset_values_in_subtype(arg_t *arg,
				 const asn1p_constraint_t *vs_ct,
				 const asn1p_constraint_t *gov_ct,
				 asn1p_expr_t *gov_top,
				 int check_exc_rhs) {
	asn1p_expr_type_e etype = gov_top->expr_type;
	unsigned int i;

	if(!vs_ct || !gov_ct) return 0;
	if(check_exc_rhs && vs_ct->_contained_subtype) return 0;
	switch(vs_ct->type) {
	case ACT_EL_VALUE: {
		asn1p_value_t *v = vs_ct->value;
		if(!v) return 0;
		if(asn1f_time_kind(etype) >= 0) {
			int kind = asn1f_time_kind(etype);
			char *canon = asn1f_time_canon(kind, v);
			int bad = canon && !asn1f_time_in_subtype(gov_ct, kind, canon, 0);
			free(canon);
			return bad;
		}
		if(v->type == ATV_TRUE || v->type == ATV_FALSE) {
			if(etype == ASN_BASIC_BOOLEAN) {
				if(asn1constraint_int_in_subtype(
					   gov_ct, v->type == ATV_TRUE ? 1 : 0) == 0)
					return 1;
			}
		} else if((etype & ASN_STRING_MASK) && v->type == ATV_STRING) {
			return string_subtype_violation(gov_ct, v, etype) != NULL;
		} else if((etype & ASN_STRING_MASK)
			  && (v->type == ATV_TUPLE || v->type == ATV_QUADRUPLE)) {
			int utf8 = (etype == ASN_STRING_UTF8String
				    || etype == ASN_STRING_BMPString
				    || etype == ASN_STRING_UniversalString);
			if(asn1constraint_size_in_subtype(gov_ct, 1) == 0)
				return 1;
			if(asn1constraint_alphabet_char_in_subtype(
					gov_ct, v->value.v_integer) == 0)
				return 1;
			if(asn1constraint_string_char_in_subtype(
					gov_ct, v->value.v_integer, utf8) == 0)
				return 1;
		} else if((etype == ASN_BASIC_OCTET_STRING
			   || etype == ASN_BASIC_BIT_STRING)
			  && v->type == ATV_CONTAINING && v->value.v_value) {
			const asn1p_expr_t *ctype = find_plain_containing_type(gov_ct);
			if(ctype && arg) {
				asn1p_expr_t *ce = asn1p_expr_clone(
					(asn1p_expr_t *)(uintptr_t)ctype, 0);
				if(!ce) return 0;
				ce->_lineno = vs_ct->_lineno;
				if(!ce->module) ce->module = arg->mod;
				ce->marker.default_value = asn1p_value_clone(v->value.v_value);
				arg_t carg = *arg;
				carg.expr = ce;
				carg.mod = ce->module;
				int cret = asn1f_fix_dereference_defaults_ex(&carg, NULL, NULL);
				if(!cret) cret = asn1f_fix_simple(&carg);
				if(!cret) cret = asn1f_resolve_constraints(&carg);
				if(!cret) cret = asn1f_check_constraints(&carg);
				if(!cret) cret = asn1f_check_default_in_subtype_ex(&carg, NULL, NULL, 0);
				asn1p_expr_free(ce);
				if(cret) return 1;
			}
		} else if((etype == ASN_BASIC_OCTET_STRING
			   || etype == ASN_BASIC_BIT_STRING)
			  && (v->type == ATV_BITVECTOR
			      || (etype == ASN_BASIC_BIT_STRING
				  && v->type == ATV_UNPARSED))) {
			return bit_or_octet_value_in_ct(gov_ct, gov_top, v) == 0;
		}
		return 0;
	}
	case ACT_CA_UNI:
	case ACT_CA_CSV:
	case ACT_CA_SET:
	case ACT_CA_INT:
		for(i = 0; i < vs_ct->el_count; i++) {
			if(check_valueset_values_in_subtype(
					arg, vs_ct->elements[i], gov_ct, gov_top,
					check_exc_rhs))
				return 1;
		}
		return 0;
	case ACT_CA_EXC:
		if(vs_ct->el_count >= 1
		   && check_valueset_values_in_subtype(
				arg, vs_ct->elements[0], gov_ct, gov_top,
				check_exc_rhs))
			return 1;
		if(check_exc_rhs && vs_ct->el_count >= 2
		   && check_valueset_values_in_subtype(
				arg, vs_ct->elements[1], gov_ct, gov_top,
				check_exc_rhs))
			return 1;
		return 0;
	case ACT_CA_AEX:
		if(check_exc_rhs && vs_ct->el_count >= 1)
			return check_valueset_values_in_subtype(
				arg, vs_ct->elements[0], gov_ct, gov_top,
				check_exc_rhs);
		return 0;
	default:
		return 0;
	}
}

static int
check_valueset_in_governor(arg_t *arg, asn1p_expr_t *expr,
			   struct asn1p_param_s *param, asn1p_expr_t *ap,
			   asn1p_expr_t *gov_expr, const asn1p_constraint_t *vs_ct,
			   const char *ap_str, const char *param_of,
			   const char *param_gov) {
	asn1p_expr_t *gov_top;
	asn1p_expr_t *vs_expr;
	const asn1p_constraint_t *gov_ct;
	const asn1p_constraint_t *vs_ct_res;
	asn1p_expr_type_e etype;
	arg_t garg, varg;
	int ret;
	int bad = 0;

	garg = *arg;
	garg.expr = gov_expr;
	garg.mod = gov_expr->module ? gov_expr->module : arg->mod;

	ret = asn1f_fix_simple(&garg);
	if(ret) return ret;
	ret = asn1f_resolve_constraints(&garg);
	if(ret) return ret;
	ret = asn1f_check_constraints(&garg);
	if(ret) return ret;

	gov_top = asn1f_find_terminal_type(&garg, gov_expr);
	if(!gov_top || gov_top->expr_type == A1TC_INVALID
	   || gov_top->expr_type == A1TC_REFERENCE
	   || (gov_top->expr_type & ASN_CLASSFIELD_MASK))
		return 0;

	etype = gov_top->expr_type;
	gov_ct = gov_expr->combined_constraints
		? gov_expr->combined_constraints : gov_expr->constraints;
	if(!gov_ct)
		return 0;

	vs_expr = asn1p_expr_clone(gov_top, 0);
	if(!vs_expr) return -1;
	asn1p_constraint_free(vs_expr->constraints);
	asn1p_constraint_free(vs_expr->combined_constraints);
	vs_expr->constraints = asn1p_constraint_clone(
		(asn1p_constraint_t *)(uintptr_t)vs_ct);
	vs_expr->combined_constraints = NULL;
	vs_expr->_lineno = ap->_lineno ? ap->_lineno : expr->rhs_pspecs->_lineno;
	vs_expr->module = ap->module ? ap->module : arg->mod;
	free(vs_expr->Identifier);
	vs_expr->Identifier = strdup(param->argument ? param->argument : "?");

	varg = *arg;
	varg.expr = vs_expr;
	varg.mod = vs_expr->module;
	ret = asn1f_resolve_constraints(&varg);
	if(!ret)
		ret = asn1f_check_constraints(&varg);
	if(ret) {
		asn1p_expr_free(vs_expr);
		return ret;
	}

	vs_ct_res = vs_expr->constraints;

	if(etype == ASN_BASIC_INTEGER || etype == ASN_BASIC_ENUMERATED) {
		asn1cnst_range_t *vs_r = asn1constraint_compute_constraint_range(
			vs_expr->Identifier, etype, vs_ct_res, ACT_EL_RANGE,
			0, 0, CPR_noflags);
		asn1cnst_range_t *gov_r = asn1constraint_compute_constraint_range(
			gov_expr->Identifier, etype, gov_ct, ACT_EL_RANGE,
			0, 0, CPR_noflags);
		if(vs_r && gov_r && !range_is_subset(vs_r, gov_r))
			bad = 1;
		asn1constraint_range_free(vs_r);
		asn1constraint_range_free(gov_r);
	}

	if(!bad && ct_has_type(vs_ct_res, ACT_CT_SIZE)
	   && ct_has_type(gov_ct, ACT_CT_SIZE)) {
		asn1cnst_range_t *vs_r = asn1constraint_compute_constraint_range(
			vs_expr->Identifier, etype, vs_ct_res, ACT_CT_SIZE,
			0, 0, CPR_noflags);
		asn1cnst_range_t *gov_r = asn1constraint_compute_constraint_range(
			gov_expr->Identifier, etype, gov_ct, ACT_CT_SIZE,
			0, 0, CPR_noflags);
		if(vs_r && gov_r && !range_is_subset(vs_r, gov_r))
			bad = 1;
		asn1constraint_range_free(vs_r);
		asn1constraint_range_free(gov_r);
	}

	if(!bad && (etype & ASN_STRING_MASK)
	   && ct_has_type(vs_ct_res, ACT_CT_FROM)
	   && ct_has_type(gov_ct, ACT_CT_FROM)) {
		asn1cnst_range_t *vs_r = asn1constraint_compute_constraint_range(
			vs_expr->Identifier, etype, vs_ct_res, ACT_CT_FROM,
			0, 0, CPR_noflags);
		asn1cnst_range_t *gov_r = asn1constraint_compute_constraint_range(
			gov_expr->Identifier, etype, gov_ct, ACT_CT_FROM,
			0, 0, CPR_noflags);
		if(vs_r && gov_r && !range_is_subset(vs_r, gov_r))
			bad = 1;
		asn1constraint_range_free(vs_r);
		asn1constraint_range_free(gov_r);
	}

	if(!bad && etype == ASN_BASIC_REAL) {
		if(check_real_valueset_in_subtype(vs_ct_res, gov_ct, 0))
			bad = 1;
	}

	if(!bad && is_structured_value(etype)) {
		if(check_constr_valueset_in_subtype(
				arg, gov_top, vs_ct_res, gov_ct,
				vs_expr->module, vs_expr->_lineno, 0))
			bad = 1;
	}

	if(!bad && check_valueset_values_in_subtype(arg, vs_ct_res, gov_ct, gov_top, 0))
		bad = 1;

	asn1p_expr_free(vs_expr);

	if(bad) {
		FATAL("The actual parameter %s for \"%s\" of \"%s\" at line %d "
			"is not a value of its governor %s (X.683 8.12, 9.6)",
			ap_str ? ap_str : "?",
			param->argument ? param->argument : "?",
			param_of,
			ap->_lineno ? ap->_lineno : expr->rhs_pspecs->_lineno,
			param_gov ? param_gov : "?");
		return -1;
	}
	return 0;
}

/*
 * Check each value / value set actual parameter of a parameterized
 * specialization against its parameter governor (X.683 8.12, 9.6).
 */
static int
asn1f_check_param_governors(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *ap;
	int pi;
	int rvalue = 0;

	if(!expr->lhs_params || expr->spec_index < 0 || !expr->rhs_pspecs)
		return 0;

	ap = TQ_FIRST(&expr->rhs_pspecs->members);
	for(pi = 0; ap && pi < expr->lhs_params->params_count;
			pi++, ap = TQ_NEXT(ap, next)) {
		struct asn1p_param_s *param = &expr->lhs_params->params[pi];
		asn1p_expr_t *gov_expr;
		arg_t garg;
		int ret;
		int is_value = (ap->meta_type == AMT_VALUE && ap->value);
		const asn1p_constraint_t *vs_ct = NULL;
		abuf *vs_buf = NULL;
		const char *vs_ap_str = NULL;

		if(!param->governor_expr && !param->governor)
			continue;

		if(!is_value) {
			if(ap->meta_type == AMT_VALUESET && ap->constraints) {
				vs_ct = ap->constraints;
				vs_buf = abuf_new();
				abuf_str(vs_buf, "{ ");
				asn1print_constraint_append(vs_buf, vs_ct);
				abuf_str(vs_buf, " }");
				vs_ap_str = vs_buf->buffer;
			} else if(ap->meta_type == AMT_TYPEREF
				  && ap->expr_type == A1TC_REFERENCE
				  && ap->reference) {
				arg_t larg = *arg;
				asn1p_expr_t *sym;
				larg.expr = ap;
				larg.mod = ap->module ? ap->module : arg->mod;
				sym = asn1f_lookup_symbol(&larg, ap->rhs_pspecs,
							  ap->reference);
				if(sym && sym->meta_type == AMT_VALUESET
				   && sym->constraints) {
					vs_ct = sym->constraints;
					vs_buf = abuf_new();
					abuf_str(vs_buf, asn1p_ref_string(ap->reference));
					vs_ap_str = vs_buf->buffer;
				}
			}
			if(!vs_ct)
				continue;
		}

		/* a governor which is a dummy reference, earlier or later in
		 * the list, is the type given for it (X.683 8.3, 8.4) */
		const asn1p_expr_t *given = NULL;
		if(is_value && ap->value->type == ATV_REFERENCED
		   && param->governor && param->governor->comp_count == 1
		   && (!param->governor_expr
		       || param->governor_expr->expr_type == A1TC_REFERENCE)) {
			int gi;
			for(gi = 0; gi < expr->lhs_params->params_count; gi++) {
				const char *a = expr->lhs_params->params[gi].argument;
				int gj;
				if(gi == pi || !a
				   || strcmp(a, param->governor->components[0].name))
					continue;
				given = TQ_FIRST(&expr->rhs_pspecs->members);
				for(gj = 0; given && gj < gi; gj++)
					given = TQ_NEXT(given, next);
				if(given && given->meta_type != AMT_TYPE
				   && given->meta_type != AMT_TYPEREF)
					given = NULL;
				break;
			}
		}

		if(given) {
			gov_expr = asn1p_expr_clone((asn1p_expr_t *)(uintptr_t)given, 0);
			if(gov_expr) {
				gov_expr->module = given->module;
				gov_expr->marker.flags = 0;
			}
		} else if(param->governor_expr) {
			gov_expr = asn1p_expr_clone(param->governor_expr, 0);
		} else {
			gov_expr = asn1p_expr_new(expr->lhs_params->_lineno, expr->module);
			if(gov_expr) {
				gov_expr->meta_type = AMT_TYPEREF;
				gov_expr->expr_type = A1TC_REFERENCE;
				gov_expr->reference = asn1p_ref_clone(param->governor);
			}
		}
		if(!gov_expr) {
			abuf_free(vs_buf);
			return -1;
		}

		free(gov_expr->Identifier);
		gov_expr->Identifier = strdup(param->argument ? param->argument : "?");
		gov_expr->_lineno = ap->_lineno ? ap->_lineno : expr->rhs_pspecs->_lineno;
		if(!gov_expr->module)
			gov_expr->module = expr->module ? expr->module : arg->mod;

		const char *param_of = expr->Identifier ? expr->Identifier : "?";
		abuf *gov_buf = abuf_new();
		const char *param_gov = param_governor_name(param, gov_buf);
		{
			asn1p_module_t *pm = expr->module ? expr->module : arg->mod;
			asn1p_expr_t *tm;
			if(pm) {
				TQ_FOR(tm, &pm->members, next) {
					if(tm->lhs_params
					   && expr->spec_index < tm->specializations.pspecs_count
					   && tm->specializations.pspec[expr->spec_index].my_clone == expr) {
						if(tm->Identifier)
							param_of = tm->Identifier;
						break;
					}
				}
			}
		}

		if(!is_value) {
			ret = check_valueset_in_governor(
				arg, expr, param, ap, gov_expr, vs_ct,
				vs_ap_str, param_of, param_gov);
			RET2RVAL(ret, rvalue);
			abuf_free(vs_buf);
			abuf_free(gov_buf);
			asn1p_expr_free(gov_expr);
			continue;
		}

		gov_expr->marker.default_value = asn1p_value_clone(ap->value);

		garg = *arg;
		garg.expr = gov_expr;
		garg.governed_actual = ap;
		garg.mod = ap->module ? ap->module : arg->mod;
		ret = asn1f_fix_dereference_defaults_ex(&garg, param_of, param_gov);
		RET2RVAL(ret, rvalue);

		garg.mod = gov_expr->module ? gov_expr->module : arg->mod;
		if(!ret) {
			ret = asn1f_fix_simple(&garg);
			RET2RVAL(ret, rvalue);
		}
		if(!ret) {
			ret = asn1f_resolve_constraints(&garg);
			RET2RVAL(ret, rvalue);
		}
		if(!ret) {
			ret = asn1f_check_constraints(&garg);
			RET2RVAL(ret, rvalue);
		}
		if(!ret) {
			ret = asn1f_check_default_in_subtype_ex(&garg, param_of, param_gov, 0);
			RET2RVAL(ret, rvalue);
		}

		abuf_free(gov_buf);
		asn1p_expr_free(gov_expr);
	}

	return rvalue;
}

static int
check_int_valueset_in_subtype(const asn1p_constraint_t *vs_ct,
			      const asn1p_constraint_t *gov_ct) {
	unsigned int i;
	if(!vs_ct || !gov_ct) return 0;
	switch(vs_ct->type) {
	case ACT_EL_VALUE:
		if(vs_ct->value && vs_ct->value->type == ATV_INTEGER) {
			if(asn1constraint_int_in_subtype(
				   gov_ct, vs_ct->value->value.v_integer) == 0)
				return 1;
		}
		return 0;
	case ACT_CA_UNI:
	case ACT_CA_CSV:
	case ACT_CA_SET:
	case ACT_CA_INT:
		for(i = 0; i < vs_ct->el_count; i++) {
			if(check_int_valueset_in_subtype(
					vs_ct->elements[i], gov_ct))
				return 1;
		}
		return 0;
	case ACT_CA_EXC:
		if(vs_ct->el_count >= 1
		   && check_int_valueset_in_subtype(
				vs_ct->elements[0], gov_ct))
			return 1;
		if(vs_ct->el_count >= 2
		   && check_int_valueset_in_subtype(
				vs_ct->elements[1], gov_ct))
			return 1;
		return 0;
	case ACT_CA_AEX:
		if(vs_ct->el_count >= 1)
			return check_int_valueset_in_subtype(
				vs_ct->elements[0], gov_ct);
		return 0;
	default:
		return 0;
	}
}

static int
is_time_member(arg_t *arg, asn1p_expr_t *m) {
	asn1p_expr_t *t = asn1f_find_terminal_type(arg, m);
	return t && asn1f_time_kind(t->expr_type) >= 0;
}

/*
 * "{ 6, 6 }" is a Tuple and "{ 1, 2, 3, 4 }" a Quadruple to the scanner, and a
 * list of INTEGER values to a SEQUENCE OF: the list, as an owned value.
 */
static asn1p_value_t *
tuple_as_list(const asn1p_value_t *v) {
	const char *text = asn1f_printable_value((asn1p_value_t *)(uintptr_t)v);
	asn1p_value_t *list = asn1p_value_frombuf(
		(char *)(uintptr_t)text, (int)strlen(text), 1);
	if(list) list->type = ATV_UNPARSED;
	return list;
}

/* The notation of a component value, as far as its first characters tell. */
enum vshape {
	VS_UNKNOWN, VS_CSTRING, VS_BHSTRING, VS_BRACE, VS_NUMBER, VS_TRUE,
	VS_FALSE, VS_NULL, VS_NAME, VS_CHOICE
};

static enum vshape
value_text_shape(const char *text, size_t len, const char **rest) {
	const char *p = skip_value_space(text, text + len);
	const char *end = text + len, *q;
	size_t n;

	while(end > p && isspace((unsigned char)end[-1])) end--;
	if(rest) *rest = p;
	if(p >= end) return VS_UNKNOWN;
	if(*p == '"') return end - p >= 2 && end[-1] == '"' ? VS_CSTRING : VS_UNKNOWN;
	if(*p == '\'')
		return end - p >= 3 && (end[-1] == 'B' || end[-1] == 'H')
			&& end[-2] == '\'' ? VS_BHSTRING : VS_UNKNOWN;
	if(*p == '{') return end[-1] == '}' ? VS_BRACE : VS_UNKNOWN;
	if(isdigit((unsigned char)*p)
	   || (*p == '-' && end - p > 1 && isdigit((unsigned char)p[1]))) {
		for(q = p + 1; q < end; q++)
			if(!isdigit((unsigned char)*q) && !strchr(".eE+-", *q))
				return VS_UNKNOWN;
		return VS_NUMBER;
	}
	if(isalpha((unsigned char)*p)) {
		q = value_identifier_end(p, end);
		n = (size_t)(q - p);
		if(skip_value_space(q, end) == end) {
			if(n == 4 && !memcmp(p, "TRUE", 4)) return VS_TRUE;
			if(n == 5 && !memcmp(p, "FALSE", 5)) return VS_FALSE;
			if(n == 4 && !memcmp(p, "NULL", 4)) return VS_NULL;
			return VS_NAME;
		}
		q = skip_value_space(q, end);
		if(islower((unsigned char)*p) && q < end && *q == ':'
		   && !(end - q > 1 && q[1] == '='))
			return VS_CHOICE;
	}
	return VS_UNKNOWN;
}

/*
 * The notation of a value cannot be that of a value of the type: a quoted
 * string for an INTEGER, a number for a character string type (X.680 19.2,
 * 18.3, 21.2, 22.2, 23.2, 24.2, 41.8). Only what the first characters decide
 * is judged; anything else is left to the other checks.
 */
static int
value_shape_not_of_type(asn1p_expr_type_e t, enum vshape sh) {
	int lit = sh == VS_TRUE || sh == VS_FALSE || sh == VS_NULL;
	if(sh == VS_UNKNOWN || sh == VS_NAME) return 0;
	if(t & ASN_STRING_MASK) return sh == VS_BHSTRING || sh == VS_NUMBER || lit;
	switch(t) {
	case ASN_BASIC_INTEGER:
	case ASN_BASIC_ENUMERATED:
		return sh == VS_CSTRING || sh == VS_BHSTRING || sh == VS_BRACE
			|| sh == VS_CHOICE || lit;
	case ASN_BASIC_BOOLEAN:
		return sh == VS_CSTRING || sh == VS_BHSTRING || sh == VS_BRACE
			|| sh == VS_CHOICE || sh == VS_NUMBER || sh == VS_NULL;
	case ASN_BASIC_NULL:
		return sh == VS_CSTRING || sh == VS_BHSTRING || sh == VS_BRACE
			|| sh == VS_CHOICE || sh == VS_NUMBER || sh == VS_TRUE
			|| sh == VS_FALSE;
	case ASN_BASIC_REAL:
		return sh == VS_CSTRING || sh == VS_BHSTRING || sh == VS_CHOICE
			|| lit;
	case ASN_BASIC_BIT_STRING:
		return sh == VS_CSTRING || sh == VS_NUMBER || sh == VS_CHOICE || lit;
	case ASN_BASIC_OCTET_STRING:
		return sh == VS_CSTRING || sh == VS_NUMBER || sh == VS_CHOICE || lit;
	case ASN_BASIC_OBJECT_IDENTIFIER:
	case ASN_BASIC_RELATIVE_OID:
		return sh == VS_CSTRING || sh == VS_BHSTRING || sh == VS_NUMBER
			|| sh == VS_CHOICE || lit;
	case ASN_CONSTR_SEQUENCE:
	case ASN_CONSTR_SET:
	case ASN_CONSTR_SEQUENCE_OF:
	case ASN_CONSTR_SET_OF:
		return sh == VS_CSTRING || sh == VS_BHSTRING || sh == VS_NUMBER
			|| sh == VS_CHOICE || lit;
	case ASN_CONSTR_CHOICE:
		return sh == VS_CSTRING || sh == VS_BHSTRING || sh == VS_NUMBER
			|| sh == VS_BRACE || lit;
	default:
		return 0;
	}
}

/*
 * A string written for a component of a type with a fixed alphabet has a
 * character outside it (X.680 41.2, 41.4, 41.1).
 */
static int
member_string_outside_alphabet(arg_t *arg, asn1p_expr_type_e etype,
			       const asn1p_value_t *parsed, const char *raw,
			       size_t rlen, enum vshape sh, int lineno) {
	asn1p_value_t string = {0};
	asn1p_value_t list = {0};
	int result = 0;

	if(parsed && parsed->type == ATV_STRING)
		return builtin_alphabet_violation(etype, parsed->value.string.buf,
				(size_t)parsed->value.string.size) != NULL;
	if(!raw) return 0;
	if(sh == VS_CSTRING && builtin_alphabet_char(etype, 'a') >= 0) {
		const char *p = skip_value_space(raw, raw + rlen);
		const char *e = raw + rlen;
		char *buf;
		size_t i, n = 0;
		while(e > p && isspace((unsigned char)e[-1])) e--;
		if(e - p < 2) return 0;
		buf = malloc((size_t)(e - p));
		if(!buf) return 0;
		for(i = 1; i + 1 < (size_t)(e - p); i++) {
			if(p[i] == '"' && p[i + 1] == '"') i++;
			buf[n++] = p[i];
		}
		result = builtin_alphabet_violation(etype, (uint8_t *)buf, n) != NULL;
		free(buf);
		return result;
	}
	if(sh == VS_BRACE && etype == ASN_STRING_BMPString) {
		/* a Quadruple written for the component itself */
		const char *q = skip_value_space(raw, raw + rlen);
		const char *qe = raw + rlen;
		unsigned long n[4];
		int k = 0;
		if(q < qe && *q == '{') {
			q++;
			while(k < 4) {
				char *endp;
				q = skip_value_space(q, qe);
				if(q >= qe || !isdigit((unsigned char)*q)) break;
				n[k++] = strtoul(q, &endp, 10);
				q = skip_value_space(endp, qe);
				if(k < 4 && (q >= qe || *q != ',')) break;
				if(k < 4) q++;
			}
			if(k == 4 && q < qe && *q == '}'
			   && skip_value_space(q + 1, qe) == qe && (n[0] || n[1]))
				return 1;
		}
	}
	if(sh == VS_BRACE) {
		int r;
		list.type = ATV_UNPARSED;
		list.value.string.buf = (uint8_t *)(uintptr_t)raw;
		list.value.string.size = (int)rlen;
		r = asn1f_charlist_string(arg, &list, etype, &string);
		if(r == -4) result = 1;
		if(r > 0)
			result = builtin_alphabet_violation(etype,
					string.value.string.buf,
					(size_t)string.value.string.size) != NULL;
		if(r == -3)
			FATAL("The value %.*s of the component at line %d names "
			      "\"%s\", which is not a defined value (X.680 41.8, "
			      "41.11)", (int)rlen, raw, lineno,
			      (const char *)string.value.string.buf);
		if(r > 0 || r == -3)
			free(string.value.string.buf);
		if(r == -3) result = 1;
	}
	return result;
}

/*
 * A component of a structured value, written as text or as a parsed value:
 * its notation is one of its type, it satisfies the constraints of the
 * component and, when the component is structured, so do its components
 * (X.680 25.12, 51.2, 51.8).
 */
/*
 * The name written for an ENUMERATED component is no identifier of the type
 * and means an INTEGER value, which is no value of it (X.680 20.8).  A name
 * which is not found is left alone.
 */
static int
names_integer_value(arg_t *arg, const asn1p_expr_t *type,
		    const asn1p_value_t *parsed, const char *raw, size_t rlen,
		    asn1p_module_t *vs_mod, int lineno) {
	asn1p_ref_t *ref;
	const asn1p_ref_t *given = NULL;
	asn1p_expr_t *value = NULL, *term, *m;
	int result = 0;

	if(!vs_mod) vs_mod = arg->mod;
	if(parsed && parsed->type == ATV_REFERENCED) {
		given = parsed->value.reference;
		if(given->comp_count > 2) return 0;
		ref = asn1p_ref_clone((asn1p_ref_t *)(uintptr_t)given);
	} else {
		/* "name" or "Module.name" */
		const char *p, *end, *dot;
		char buf[256];
		if(!raw) return 0;
		p = skip_value_space(raw, raw + rlen);
		end = raw + rlen;
		while(end > p && isspace((unsigned char)end[-1])) end--;
		if(end - p <= 0 || (size_t)(end - p) >= sizeof(buf)
		   || !isalpha((unsigned char)*p))
			return 0;
		memcpy(buf, p, (size_t)(end - p));
		buf[end - p] = '\0';
		if(buf[strspn(buf, "abcdefghijklmnopqrstuvwxyz"
				  "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.")])
			return 0;
		dot = strchr(buf, '.');
		if(dot) buf[dot - buf] = '\0';
		ref = asn1p_ref_new(lineno, vs_mod);
		if(!ref || asn1p_ref_add_component(ref, buf, RLT_UNKNOWN)
		   || (dot && asn1p_ref_add_component(ref, buf + (dot - buf) + 1,
						      RLT_UNKNOWN))) {
			asn1p_ref_free(ref);
			return 0;
		}
	}
	if(!ref) return 0;
	if(ref->comp_count == 1) {
		TQ_FOR(m, &(type->members), next) {
			if(m->expr_type == A1TC_UNIVERVAL && m->Identifier
			   && !strcmp(m->Identifier, ref->components[0].name)) {
				asn1p_ref_free(ref);
				return 0;
			}
		}
	}
	{
		arg_t quiet = *arg;
		quiet.eh = _quiet_log;
		value = WITH_MODULE(vs_mod,
			asn1f_lookup_symbol(&quiet, NULL, ref));
		if(value && value->meta_type == AMT_VALUE) {
			term = WITH_MODULE(value->module ? value->module : vs_mod,
				asn1f_find_terminal_type(&quiet, value));
			result = term && term->expr_type == ASN_BASIC_INTEGER;
		}
	}
	asn1p_ref_free(ref);
	return result;
}

static int
check_member_value(arg_t *arg, asn1p_expr_t *m, const asn1p_constraint_t *m_ct,
		   const asn1p_value_t *parsed, const char *raw, size_t rlen,
		   asn1p_module_t *vs_mod, int lineno) {
	asn1p_expr_t *cterm = m ? asn1f_find_terminal_type(arg, m) : NULL;
	enum vshape sh = VS_UNKNOWN;
	const char *body = NULL;
	asn1p_value_t *sub = NULL;
	int bad = 0;

	if(!m || !cterm) return 0;
	if(parsed) {
		switch(parsed->type) {
		case ATV_STRING: sh = VS_CSTRING; break;
		case ATV_INTEGER: sh = VS_NUMBER; break;
		case ATV_TRUE: sh = VS_TRUE; break;
		case ATV_FALSE: sh = VS_FALSE; break;
		case ATV_NULL: sh = VS_NULL; break;
		case ATV_UNPARSED:
			raw = (const char *)parsed->value.string.buf;
			rlen = (size_t)parsed->value.string.size;
			sh = value_text_shape(raw, rlen, &body);
			break;
		default: break;
		}
	} else if(raw) {
		sh = value_text_shape(raw, rlen, &body);
	}
	if(value_shape_not_of_type(cterm->expr_type, sh)) return 1;
	/* X.680 20.8: a number is no value of an ENUMERATED component */
	if(cterm->expr_type == ASN_BASIC_ENUMERATED && sh == VS_NUMBER
	   && !value_fault_in_member_default	/* asn1c -S says it */
	   && !(parsed && parsed->type == ATV_INTEGER && parsed->enum_name)) {
		if(!value_fault_msg[0])
			snprintf(value_fault_msg, sizeof(value_fault_msg),
				"a number is written for %s, which is not a "
				"value of its ENUMERATED type: an enumerator "
				"name (X.680 20.8)",
				m->Identifier ? m->Identifier : "a list element");
		return 1;
	}
	if(cterm->expr_type == ASN_BASIC_ENUMERATED
	   && !value_fault_in_member_default
	   && names_integer_value(arg, cterm, parsed, raw, rlen, vs_mod,
				  lineno)) {
		if(!value_fault_msg[0])
			snprintf(value_fault_msg, sizeof(value_fault_msg),
				"an INTEGER value is written for %s, which is "
				"not a value of its ENUMERATED type: an "
				"enumerator name (X.680 20.8)",
				m->Identifier ? m->Identifier : "a list element");
		return 1;
	}
	if((cterm->expr_type & ASN_STRING_MASK)
	   && member_string_outside_alphabet(arg, cterm->expr_type, parsed,
					     raw, rlen, sh, lineno))
		return 1;
	if((cterm->expr_type == ASN_TYPE_ANY
	    || cterm->expr_type == A1TC_CLASSFIELD_TFS)
	   && open_member_value_wrong(arg, parsed, raw, rlen, vs_mod, lineno))
		return 1;
	if((m_ct || (is_time_member(arg, m) && !value_fault_constraints_only))
	   && check_comp_val_against_ct(arg, m, m_ct,
			parsed && parsed->type == ATV_UNPARSED ? NULL : parsed,
			raw, rlen, vs_mod, lineno))
		return 1;
	if(!is_structured_value(cterm->expr_type) || !raw || !body) return 0;
	if(sh == VS_BRACE && cterm->expr_type != ASN_CONSTR_CHOICE) {
		sub = asn1p_value_frombuf((char *)(uintptr_t)body,
					  (int)(raw + rlen - body), 1);
		if(sub) sub->type = ATV_UNPARSED;
	} else if(sh == VS_CHOICE && cterm->expr_type == ASN_CONSTR_CHOICE) {
		const char *colon = strchr(body, ':');
		const char *id_end = value_identifier_end(body, raw + rlen);
		asn1p_value_t *inner;
		if(!colon || colon >= raw + rlen) return 0;
		inner = asn1p_value_frombuf((char *)(uintptr_t)(colon + 1),
					    (int)(raw + rlen - colon - 1), 1);
		sub = calloc(1, sizeof(*sub));
		if(inner && sub) {
			inner->type = ATV_UNPARSED;
			sub->type = ATV_CHOICE_IDENTIFIER;
			sub->value.choice_identifier.identifier =
				strndup(body, (size_t)(id_end - body));
			sub->value.choice_identifier.value = inner;
		} else {
			asn1p_value_free(inner);
			asn1p_value_free(sub);
			sub = NULL;
		}
	}
	if(sub) {
		bad = check_struct_val_against_members(arg, cterm, sub, vs_mod,
						       lineno);
		asn1p_value_free(sub);
	}
	return bad;
}


/*
 * The components of a SEQUENCE or SET type in the order of the type, the
 * members of a [[ ]] group in place of the group; ext is the number of
 * extension markers before the component (1: an extension addition).
 */
struct value_member {
	asn1p_expr_t *m;
	int ext;
	asn1p_expr_t *group;
	int rank;	/* 0: root, 1: extension addition, 2: root after the second marker */
};

static int
value_member_group(const asn1p_expr_t *v) {
	return (v->marker.flags & EM_EXTENSION_GROUP)
	       || (v->expr_type == ASN_CONSTR_SEQUENCE
		   && v->meta_type == AMT_TYPE
		   && (v->marker.flags & EM_OPTIONAL) == EM_OPTIONAL
		   && v->Identifier == NULL && v->parent_expr
		   && (v->parent_expr->expr_type == ASN_CONSTR_SEQUENCE
		       || v->parent_expr->expr_type == ASN_CONSTR_SET));
}

/* 0 on success, -1 when the list is unknown (COMPONENTS OF, no memory) */
static int
value_members_collect(asn1p_expr_t *holder, asn1p_expr_t *group, int *ext,
		      struct value_member **arr, int *n, int *cap) {
	asn1p_expr_t *m;
	TQ_FOR(m, &holder->members, next) {
		if(m->expr_type == A1TC_EXTENSIBLE) {
			if(!group) (*ext)++;
			continue;
		}
		if(m->expr_type == A1TC_COMPONENTS_OF) return -1;
		if(!group && value_member_group(m)) {
			if(value_members_collect(m, m, ext, arr, n, cap))
				return -1;
			continue;
		}
		if(!m->Identifier) return -1;
		if(*n == *cap) {
			struct value_member *t = realloc(*arr,
				(size_t)(*cap ? *cap * 2 : 16) * sizeof(**arr));
			if(!t) return -1;
			*arr = t;
			*cap = *cap ? *cap * 2 : 16;
		}
		(*arr)[*n].m = m;
		(*arr)[*n].ext = *ext;
		(*arr)[*n].group = group;
		(*arr)[*n].rank = (m->_mark & TM_TAILROOT) ? 2 : *ext >= 1 ? 1 : 0;
		(*n)++;
	}
	return 0;
}

/*
 * The components of a type, by name and by place in the text of the type
 * (the fixer moves the root after the second marker up): a value of a type
 * of many components is checked in the time of a sort.
 */
struct value_index {
	struct value_member *arr;
	int n;
	struct value_name { const char *name; int at; } *sorted;	/* by name */
	int *pos;	/* the place in the text of the type, by index */
};

static void
value_index_free(struct value_index *vi) {
	free(vi->arr);
	free(vi->sorted);
	free(vi->pos);
	memset(vi, 0, sizeof(*vi));
}

static int
value_index_cmp(const void *pa, const void *pb) {
	return strcmp(((const struct value_name *)pa)->name,
		      ((const struct value_name *)pb)->name);
}

/* 0 on success, -1 when the list is unknown (COMPONENTS OF, no memory) */
static int
value_index_build(asn1p_expr_t *gov_top, struct value_index *vi) {
	int ext = 0, cap = 0, i, start[3] = { 0, 0, 0 }, cnt[3] = { 0, 0, 0 };

	memset(vi, 0, sizeof(*vi));
	if(value_members_collect(gov_top, NULL, &ext, &vi->arr, &vi->n, &cap)) {
		value_index_free(vi);
		return -1;
	}
	vi->sorted = malloc(((size_t)vi->n + 1) * sizeof(*vi->sorted));
	vi->pos = malloc(((size_t)vi->n + 1) * sizeof(int));
	if(!vi->sorted || !vi->pos) {
		value_index_free(vi);
		return -1;
	}
	for(i = 0; i < vi->n; i++) {
		vi->sorted[i].name = vi->arr[i].m->Identifier;
		vi->sorted[i].at = i;
		cnt[vi->arr[i].rank]++;
	}
	start[1] = cnt[0];
	start[2] = cnt[0] + cnt[1];
	for(i = 0; i < vi->n; i++)
		vi->pos[i] = start[vi->arr[i].rank]++;
	qsort(vi->sorted, (size_t)vi->n, sizeof(*vi->sorted), value_index_cmp);
	return 0;
}

/* The index in arr of the component of that name, -1 if there is none. */
static int
value_index_find(const struct value_index *vi, const char *name, size_t nlen) {
	int lo = 0, hi = vi->n - 1;
	while(lo <= hi) {
		int mid = lo + (hi - lo) / 2;
		const char *id = vi->sorted[mid].name;
		size_t il = strlen(id);
		int c = memcmp(id, name, il < nlen ? il : nlen);
		if(!c && il != nlen) c = il < nlen ? -1 : 1;
		if(c == 0) return vi->sorted[mid].at;
		if(c < 0) lo = mid + 1; else hi = mid - 1;
	}
	return -1;
}

/*
 * The names of the components of a SEQUENCE or SET value are components of
 * its type, each one once, in the order of the type for a SEQUENCE, and every
 * component that is not OPTIONAL, DEFAULT or an extension addition has a value
 * (X.680 25.13, 25.19, 25.20, 27.8, 27.9). 1 with value_fault_msg set.
 */
static int
seq_value_components_wrong(const struct value_index *vi,
			   const struct constr_comp_val *comps, int ncomps,
			   int is_set) {
	const struct value_member *arr = vi->arr;
	int n = vi->n, k, i, last = -1, bad = 0;
	char *given;

	if(ncomps < 0) return 0;
	given = calloc((size_t)n + 1, 1);
	if(!given) return 0;
	for(k = 0; k < ncomps && !bad; k++) {
		int at = value_index_find(vi, comps[k].name, comps[k].nlen);
		if(at < 0) {
			snprintf(value_fault_msg, sizeof(value_fault_msg),
				 "\"%.*s\" is not a component of the type "
				 "(X.680 %s)", (int)comps[k].nlen, comps[k].name,
				 is_set ? "27.9" : "25.20");
			bad = 1;
		} else if(given[at]) {
			snprintf(value_fault_msg, sizeof(value_fault_msg),
				 "the component \"%s\" has two values "
				 "(X.680 %s)", arr[at].m->Identifier,
				 is_set ? "27.9" : "25.20");
			bad = 1;
		} else if(!is_set && vi->pos[at] < last) {
			snprintf(value_fault_msg, sizeof(value_fault_msg),
				 "the component \"%s\" is not in the order of "
				 "the type (X.680 25.20)", arr[at].m->Identifier);
			bad = 1;
		} else {
			given[at] = 1;
			if(!is_set) last = vi->pos[at];
		}
	}
	/* the members of the groups that have a value */
	{
		const asn1p_expr_t **gv = NULL;
		int ng = 0, gcap = 0, g;
		for(i = 0; i < n && !bad; i++) {
			if(!given[i] || !arr[i].group) continue;
			for(g = 0; g < ng && gv[g] != arr[i].group; g++)
				;
			if(g < ng) continue;
			if(ng == gcap) {
				const asn1p_expr_t **t = realloc(gv,
					(size_t)(gcap ? gcap * 2 : 8) * sizeof(*gv));
				if(!t) break;
				gv = t;
				gcap = gcap ? gcap * 2 : 8;
			}
			gv[ng++] = arr[i].group;
		}
		for(i = 0; i < n && !bad; i++) {
			asn1p_expr_t *m = arr[i].m;
			if(given[i] || (arr[i].ext == 1 && !arr[i].group)
			   || (m->marker.flags & EM_OPTIONAL) == EM_OPTIONAL
			   || m->marker.default_value)
				continue;
			if(arr[i].group) {
				for(g = 0; g < ng && gv[g] != arr[i].group; g++)
					;
				if(g == ng) continue;
			}
			snprintf(value_fault_msg, sizeof(value_fault_msg),
				 "the component \"%s\" has no value (X.680 %s)",
				 m->Identifier,
				 arr[i].group ? "25.13" : is_set ? "27.9" : "25.20");
			bad = 1;
		}
		free(gv);
	}
	free(given);
	return bad;
}

static int
check_struct_val_against_members(arg_t *arg, asn1p_expr_t *gov_top,
				 const asn1p_value_t *v,
				 asn1p_module_t *vs_mod, int lineno) {
	if(!v || !gov_top) return 0;
	if((v->type == ATV_TUPLE || v->type == ATV_QUADRUPLE)
	   && is_collection(gov_top->expr_type)) {
		asn1p_value_t *list = tuple_as_list(v);
		int bad;
		if(!list) return 0;
		bad = check_struct_val_against_members(arg, gov_top, list,
						       vs_mod, lineno);
		asn1p_value_free(list);
		return bad;
	}
	if(gov_top->expr_type == ASN_CONSTR_CHOICE) {
		int flags = 0, idx = -1;
		asn1p_expr_t *m;
		const asn1p_constraint_t *m_ct;
		if(v->type != ATV_CHOICE_IDENTIFIER
		   || !v->value.choice_identifier.identifier
		   || !v->value.choice_identifier.value)
			return 0;
		m = asn1f_inner_component(
			gov_top, v->value.choice_identifier.identifier,
			&flags, &idx);
		m_ct = m ? (m->combined_constraints
			    ? m->combined_constraints : m->constraints) : NULL;
		if(m && check_member_value(arg, m, m_ct,
				v->value.choice_identifier.value,
				NULL, 0, vs_mod, lineno)) {
			value_fault_push(v->value.choice_identifier.identifier,
				strlen(v->value.choice_identifier.identifier));
			return 1;
		}
		return 0;
	}
	if(gov_top->expr_type == ASN_CONSTR_SEQUENCE
	   || gov_top->expr_type == ASN_CONSTR_SET) {
		struct constr_comp_val *comps = NULL;
		int ncomps = parse_seq_value_comps(v, &comps);
		struct value_index vi;
		int have_index = ncomps >= 0 && !value_index_build(gov_top, &vi);
		int k, bad = 0;
		if(have_index && !value_fault_no_names
		   && seq_value_components_wrong(&vi, comps, ncomps,
				gov_top->expr_type == ASN_CONSTR_SET))
			bad = 1;
		for(k = 0; k < ncomps && !bad; k++) {
			char nbuf[128];
			int flags = 0, idx = -1;
			asn1p_expr_t *m;
			const asn1p_constraint_t *m_ct;
			if(comps[k].nlen == 0 || comps[k].nlen >= sizeof(nbuf))
				continue;
			memcpy(nbuf, comps[k].name, comps[k].nlen);
			nbuf[comps[k].nlen] = '\0';
			{
				int at = have_index ? value_index_find(&vi,
					comps[k].name, comps[k].nlen) : -1;
				m = at >= 0 ? vi.arr[at].m : asn1f_inner_component(
					gov_top, nbuf, &flags, &idx);
			}
			m_ct = m ? (m->combined_constraints
				    ? m->combined_constraints
				    : m->constraints) : NULL;
			if(m && check_member_value(arg, m, m_ct, NULL,
					comps[k].val, comps[k].vlen,
					vs_mod, lineno)) {
				value_fault_push(nbuf, strlen(nbuf));
				bad = 1;
			}
		}
		if(have_index) value_index_free(&vi);
		free(comps);
		return bad;
	}
	if(gov_top->expr_type == ASN_CONSTR_SEQUENCE_OF
	   || gov_top->expr_type == ASN_CONSTR_SET_OF) {
		asn1p_expr_t *member = TQ_FIRST(&gov_top->members);
		const asn1p_constraint_t *m_ct = member
			? (member->combined_constraints
			   ? member->combined_constraints
			   : member->constraints) : NULL;
		const char *p, *e, *start, *stop;
		int ret;
		if(!member || !unbrace_value(v, &p, &e))
			return 0;
		while((ret = next_braced_value(&p, e, &start, &stop)) > 0) {
			if(member->Identifier) {
				size_t len = strlen(member->Identifier);
				if((size_t)(stop - start) > len
				   && !memcmp(start, member->Identifier, len)
				   && skip_value_space(start + len, stop)
					!= start + len)
					start = skip_value_space(
						start + len, stop);
			}
			if(check_member_value(arg, member, m_ct, NULL,
					start, (size_t)(stop - start),
					vs_mod, lineno)) {
				value_fault_push("item", 4);
				return 1;
			}
		}
		return 0;
	}
	return 0;
}

static int
check_struct_ct_against_members(arg_t *arg, asn1p_expr_t *gov_top,
				const asn1p_constraint_t *vs_ct,
				asn1p_module_t *vs_mod, int lineno,
				int check_exc_rhs) {
	unsigned int i;
	if(!vs_ct || !gov_top) return 0;
	if(check_exc_rhs && vs_ct->_contained_subtype) return 0;
	switch(vs_ct->type) {
	case ACT_EL_VALUE:
		return check_struct_val_against_members(
			arg, gov_top, vs_ct->value, vs_mod, lineno);
	case ACT_CA_UNI:
	case ACT_CA_CSV:
	case ACT_CA_SET:
	case ACT_CA_INT:
		for(i = 0; i < vs_ct->el_count; i++) {
			if(vs_ct->elements[i]->type == ACT_EL_EXT) continue;
			if(check_struct_ct_against_members(
					arg, gov_top, vs_ct->elements[i],
					vs_mod, lineno, check_exc_rhs))
				return 1;
		}
		return 0;
	case ACT_CA_EXC:
		if(vs_ct->el_count >= 1
		   && check_struct_ct_against_members(
				arg, gov_top, vs_ct->elements[0],
				vs_mod, lineno, check_exc_rhs))
			return 1;
		if(vs_ct->el_count >= 2
		   && check_struct_ct_against_members(
				arg, gov_top, vs_ct->elements[1],
				vs_mod, lineno, check_exc_rhs))
			return 1;
		return 0;
	case ACT_CA_AEX:
		if(vs_ct->el_count >= 1)
			return check_struct_ct_against_members(
				arg, gov_top, vs_ct->elements[0],
				vs_mod, lineno, check_exc_rhs);
		return 0;
	default:
		return 0;
	}
}

static int check_ct_against_gov(arg_t *arg, asn1p_expr_t *expr,
				asn1p_expr_t *gov_top,
				const asn1p_constraint_t *gov_ct,
				const asn1p_constraint_t *c,
				int check_int_enum);

static int
check_inner_ct_values(arg_t *arg, asn1p_expr_t *gov_top,
		      const asn1p_constraint_t *vs_ct, asn1p_expr_t *expr,
		      int check_exc_rhs) {
	unsigned int i;
	if(!vs_ct || !gov_top) return 0;
	if(check_exc_rhs && vs_ct->_contained_subtype) return 0;
	switch(vs_ct->type) {
	case ACT_CT_WCOMP: {
		asn1p_expr_t *el, *el_top;
		const asn1p_constraint_t *el_ct;
		asn1p_constraint_t *el_gov = NULL;
		int bad;
		if((gov_top->expr_type != ASN_CONSTR_SEQUENCE_OF
		    && gov_top->expr_type != ASN_CONSTR_SET_OF)
		   || vs_ct->el_count != 1)
			return 0;
		el = TQ_FIRST(&gov_top->members);
		el_top = el ? asn1f_find_terminal_type(arg, el) : NULL;
		if(!el || !el_top) return 0;
		el_ct = el->combined_constraints
			? el->combined_constraints : el->constraints;
		if(el_ct) {
			el_gov = asn1p_constraint_clone(
				(asn1p_constraint_t *)(uintptr_t)el_ct);
			asn1constraint_strip_extensions(arg, el_gov);
		}
		bad = check_ct_against_gov(
			arg, expr, el_top, el_gov, vs_ct->elements[0], 1);
		asn1p_constraint_free(el_gov);
		return bad;
	}
	case ACT_CT_WCOMPS: {
		if(gov_top->expr_type != ASN_CONSTR_SEQUENCE
		   && gov_top->expr_type != ASN_CONSTR_SET
		   && gov_top->expr_type != ASN_CONSTR_CHOICE)
			return 0;
		for(i = 0; i < vs_ct->el_count; i++) {
			const asn1p_constraint_t *nc = vs_ct->elements[i];
			const char *name;
			int flags = 0, idx = -1;
			asn1p_expr_t *m, *m_top;
			const asn1p_constraint_t *m_ct;
			asn1p_constraint_t *m_gov = NULL;
			int bad;
			if(nc->type == ACT_EL_EXT || nc->el_count != 1)
				continue;
			name = (nc->value && nc->value->type == ATV_REFERENCED
				&& nc->value->value.reference
				&& nc->value->value.reference->comp_count == 1)
				? nc->value->value.reference->components[0].name
				: NULL;
			if(!name) continue;
			m = asn1f_inner_component(gov_top, name, &flags, &idx);
			m_top = m ? asn1f_find_terminal_type(arg, m) : NULL;
			if(!m || !m_top) continue;
			m_ct = m->combined_constraints
				? m->combined_constraints : m->constraints;
			if(m_ct) {
				m_gov = asn1p_constraint_clone(
					(asn1p_constraint_t *)(uintptr_t)m_ct);
				asn1constraint_strip_extensions(arg, m_gov);
			}
			bad = check_ct_against_gov(
				arg, expr, m_top, m_gov, nc->elements[0], 1);
			asn1p_constraint_free(m_gov);
			if(bad) return 1;
		}
		return 0;
	}
	case ACT_CA_UNI:
	case ACT_CA_CSV:
	case ACT_CA_SET:
	case ACT_CA_INT:
	case ACT_CA_EXC:
	case ACT_CA_AEX:
		for(i = 0; i < vs_ct->el_count; i++) {
			if(vs_ct->elements[i]->type == ACT_EL_EXT) continue;
			if(check_inner_ct_values(
					arg, gov_top, vs_ct->elements[i], expr,
					check_exc_rhs))
				return 1;
		}
		return 0;
	default:
		return 0;
	}
}

/*
 * A value in a value set or in a single value constraint is a value of the
 * governing type (X.680 50.7, 50.10): the set arithmetic and the Includes of
 * other types are searched for a string with a character outside the type.
 */
static int
builtin_alphabet_in_ct(const asn1p_constraint_t *c, asn1p_expr_type_e etype) {
	unsigned int i;
	if(!c) return 0;
	switch(c->type) {
	case ACT_EL_VALUE:
		if(c->value && c->value->type == ATV_QUADRUPLE
		   && etype == ASN_STRING_BMPString
		   && (uint32_t)c->value->value.v_integer > 0xFFFFu)
			return 1;
		return c->value && c->value->type == ATV_STRING
			&& !c->_contained_subtype
			&& builtin_alphabet_violation(etype, c->value->value.string.buf,
					c->value->value.string.size);
	case ACT_CA_UNI:
	case ACT_CA_CSV:
	case ACT_CA_SET:
	case ACT_CA_INT:
	case ACT_CA_EXC:
	case ACT_CA_AEX:
		for(i = 0; i < c->el_count; i++)
			if(builtin_alphabet_in_ct(c->elements[i], etype)) return 1;
		return 0;
	default:
		return 0;
	}
}

static int
check_ct_against_gov(arg_t *arg, asn1p_expr_t *expr, asn1p_expr_t *gov_top,
		     const asn1p_constraint_t *gov_ct,
		     const asn1p_constraint_t *c, int check_int_enum) {
	asn1p_expr_type_e etype = gov_top->expr_type;
	if(!c) return 0;
	if(!gov_ct && (etype & ASN_STRING_MASK)
	   && builtin_alphabet_in_ct(c, etype))
		return 1;
	if(gov_ct) {
		if(check_int_enum
		   && (etype == ASN_BASIC_INTEGER
		       || etype == ASN_BASIC_ENUMERATED)) {
			if(check_int_valueset_in_subtype(c, gov_ct))
				return 1;
		} else if(etype == ASN_BASIC_REAL) {
			if(check_real_valueset_in_subtype(c, gov_ct, 1))
				return 1;
		} else if(is_structured_value(etype)) {
			if(check_constr_valueset_in_subtype(
					arg, gov_top, c, gov_ct,
					expr->module, expr->_lineno, 1))
				return 1;
		} else if(etype == ASN_BASIC_BOOLEAN || asn1f_time_kind(etype) >= 0
			  || (etype & ASN_STRING_MASK)
			  || etype == ASN_BASIC_BIT_STRING
			  || etype == ASN_BASIC_OCTET_STRING) {
			if(check_valueset_values_in_subtype(
					arg, c, gov_ct, gov_top, 1))
				return 1;
		}
	}
	if(is_structured_value(etype)) {
		if(check_struct_ct_against_members(
				arg, gov_top, c, expr->module, expr->_lineno,
				1))
			return 1;
		if(check_inner_ct_values(arg, gov_top, c, expr, 1))
			return 1;
	}
	return 0;
}

static int
check_constraint_values_against_parent(arg_t *arg, asn1p_expr_t *expr,
				       asn1p_expr_t *top_parent) {
	asn1p_constraint_t *gov_set;
	unsigned int i, n;
	int rvalue = 0;

	if(!expr || !top_parent || !expr->constraints)
		return 0;
	if(expr->lhs_params && expr->spec_index == -1)
		return 0;
	if(top_parent->expr_type == A1TC_INVALID
	   || top_parent->expr_type == A1TC_REFERENCE
	   || (top_parent->expr_type & ASN_CLASSFIELD_MASK))
		return 0;

	gov_set = asn1p_constraint_new(expr->_lineno, arg->mod);
	if(!gov_set) return 0;
	gov_set->type = ACT_CA_SET;

	if(expr->expr_type == A1TC_REFERENCE && expr->reference) {
		asn1p_expr_t *parent_expr = asn1f_lookup_symbol(
			arg, expr->rhs_pspecs, expr->reference);
		if(parent_expr && parent_expr->combined_constraints) {
			asn1p_constraint_t *pc = asn1p_constraint_clone(
				parent_expr->combined_constraints);
			if(pc) {
				asn1constraint_strip_extensions(arg, pc);
				asn1p_constraint_insert(gov_set, pc);
			}
		}
	}

	n = (expr->constraints->type == ACT_CA_SET)
		? expr->constraints->el_count : 1;
	for(i = 0; i < n; i++) {
		const asn1p_constraint_t *c =
			(expr->constraints->type == ACT_CA_SET)
			? expr->constraints->elements[i]
			: expr->constraints;
		const asn1p_constraint_t *gov_ct =
			gov_set->el_count ? gov_set : NULL;
		if(check_ct_against_gov(arg, expr, top_parent, gov_ct, c, 0)) {
			FATAL("Constraint value for \"%s\" at line %d "
			      "is outside its parent type (X.680 50.7, 50.10)",
			      expr->Identifier ? expr->Identifier : "?",
			      c->_lineno ? c->_lineno : expr->_lineno);
			rvalue = -1;
			break;
		}
		if(i + 1 < n) {
			asn1p_constraint_t *cc = asn1p_constraint_clone(
				(asn1p_constraint_t *)(uintptr_t)c);
			if(cc) {
				asn1constraint_strip_extensions(arg, cc);
				asn1p_constraint_insert(gov_set, cc);
			}
		}
	}

	asn1p_constraint_free(gov_set);
	return rvalue;
}

static const asn1p_value_t *
_find_unparsed_in_ct(const asn1p_constraint_t *ct, int *lineno_out) {
	unsigned int i;
	if(!ct) return NULL;
	switch(ct->type) {
	case ACT_EL_VALUE:
		if(ct->value && ct->value->type == ATV_UNPARSED) {
			if(lineno_out) *lineno_out = ct->_lineno;
			return ct->value;
		}
		return NULL;
	case ACT_EL_RANGE:
	case ACT_EL_LLRANGE:
	case ACT_EL_RLRANGE:
	case ACT_EL_ULRANGE:
		if(ct->range_start && ct->range_start->type == ATV_UNPARSED) {
			if(lineno_out) *lineno_out = ct->_lineno;
			return ct->range_start;
		}
		if(ct->range_stop && ct->range_stop->type == ATV_UNPARSED) {
			if(lineno_out) *lineno_out = ct->_lineno;
			return ct->range_stop;
		}
		return NULL;
	case ACT_CT_SIZE:
	case ACT_CT_FROM:
	case ACT_CA_SET:
	case ACT_CA_INT:
	case ACT_CA_CSV:
	case ACT_CA_UNI:
	case ACT_CA_EXC:
	case ACT_CA_AEX:
		for(i = 0; i < ct->el_count; i++) {
			const asn1p_value_t *v =
				_find_unparsed_in_ct(ct->elements[i], lineno_out);
			if(v) return v;
		}
		return NULL;
	default:
		return NULL;
	}
}

static int
asn1f_check_constraints(arg_t *arg) {
	static enum asn1p_constraint_type_e test_types[] = {
		ACT_EL_RANGE, ACT_CT_SIZE, ACT_CT_FROM };
	asn1p_expr_t *top_parent;
	asn1cnst_range_t *range;
	asn1p_expr_type_e etype;
	unsigned int i;
	int rvalue = 0;
	int ret;

	DEBUG("(%s{%d/%d})",
		arg->expr->Identifier,
		arg->expr->meta_type, arg->expr->expr_type);

	top_parent = asn1f_find_terminal_type(arg, arg->expr);
	if(!top_parent)
		return 0;
	etype = top_parent->expr_type;

	ret = asn1constraint_pullup(arg);
	RET2RVAL(ret, rvalue);

	/* The time types (X.680 38) have no integer ranges to compute */
	if(etype >= ASN_BASIC_TIME && etype <= ASN_BASIC_DURATION) {
		if(!rvalue && asn1f_time_check_constraint(arg,
				arg->expr->combined_constraints, etype))
			rvalue = -1;
		if(!rvalue)
			return check_constraint_values_against_parent(arg, arg->expr, top_parent);
		return rvalue;
	}

	/* Inner subtyping (X.680 51.8): resolve and validate */
	if(!ret) {
		ret = asn1constraint_inner(arg, top_parent);
		RET2RVAL(ret, rvalue);
	}
	if(rvalue)
		return rvalue;

	if(arg->expr->lhs_params && arg->expr->spec_index >= 0) {
		ret = check_constraint_values_against_parent(
			arg, arg->expr, top_parent);
		RET2RVAL(ret, rvalue);
		return rvalue;
	}

	if((etype == ASN_BASIC_OBJECT_IDENTIFIER
	    || etype == ASN_BASIC_RELATIVE_OID)
	   && arg->expr->constraints
	   && !(arg->expr->_mark & TM_OID_CHECKED)) {
		arg->expr->_mark |= TM_OID_CHECKED;
		if((etype == ASN_BASIC_RELATIVE_OID
		    ? asn1f_check_roid_constraints(arg, arg->expr->constraints)
		    : asn1f_check_oid_constraints(arg, arg->expr->constraints)))
			return -1;
	}
	if(arg->expr->ioc_table && arg->expr->meta_type != AMT_OBJECTCLASS) {
		size_t r, c;
		for(r = 0; r < arg->expr->ioc_table->rows; r++) {
			const asn1p_ioc_row_t *row = arg->expr->ioc_table->row[r];
			for(c = 0; c < row->columns; c++) {
				asn1p_expr_t *val = row->column[c].value;
				asn1p_expr_t *fld = row->column[c].field;
				asn1p_expr_t *ftype;
				if(!val || !val->value
				   || val->value->type != ATV_UNPARSED
				   || (val->_mark & TM_OID_CHECKED) || !fld)
					continue;
				ftype = (fld->expr_type == A1TC_CLASSFIELD_FTVFS
					 && TQ_FIRST(&fld->members))
					? asn1f_find_terminal_type(
						  arg, TQ_FIRST(&fld->members))
					: asn1f_find_terminal_type(arg, fld);
				if(ftype
				   && ftype->expr_type == ASN_BASIC_OBJECT_IDENTIFIER) {
					val->_mark |= TM_OID_CHECKED;
					if(asn1f_check_oid_value(
						   arg, val->value,
						   val->_lineno
							   ? val->_lineno
							   : arg->expr->_lineno))
						return -1;
				} else if(ftype
					  && ftype->expr_type == ASN_BASIC_RELATIVE_OID) {
					val->_mark |= TM_OID_CHECKED;
					if(asn1f_check_roid_value(
						   arg, val->value,
						   val->_lineno
							   ? val->_lineno
							   : arg->expr->_lineno))
						return -1;
				}
			}
		}
	}

	if(etype == ASN_BASIC_REAL && !rvalue) {
		ret = check_constraint_values_against_parent(
			arg, arg->expr, top_parent);
		RET2RVAL(ret, rvalue);
		if(rvalue) return rvalue;
	}

	int warned_empty_root = 0;
	for(i = 0; i < sizeof(test_types)/sizeof(test_types[0]); i++) {
		range = asn1constraint_compute_constraint_range(
				arg->expr->Identifier,
				etype,
				arg->expr->combined_constraints,
				test_types[i], 0, 0,
				CPR_quiet_unparsed /* ignore -fbless-SIZE */);
		if(!range && errno == EPERM) {
			int vs_line = arg->expr->_lineno;
			const asn1p_value_t *vs = _find_unparsed_in_ct(
				arg->expr->combined_constraints, &vs_line);
			if(vs) {
				const char *vstr = asn1f_printable_value(
					(asn1p_value_t *)(uintptr_t)vs);
				const char *tname = ASN_EXPR_TYPE2STR(etype);
				if(vstr && vstr[0] == '{' && strstr(vstr, ".&")) {
					/* "({S.&o})": ObjectSetFromObjects */
					FATAL("%s at line %d: objects taken by way "
						"of an object or object set field "
						"(X.681 15) are not supported here",
						vstr, vs_line);
					return -1;
				}
				if(!arg->expr->Identifier && arg->expr->parent_expr
				   && (arg->expr->parent_expr->expr_type == ASN_CONSTR_SET_OF
				       || arg->expr->parent_expr->expr_type == ASN_CONSTR_SEQUENCE_OF)) {
					const char *of_kw =
						(arg->expr->parent_expr->expr_type == ASN_CONSTR_SET_OF)
						? "SET OF" : "SEQUENCE OF";
					FATAL("Value %s is not a value of %s at line %d "
						"(a constraint written after \"%s %s\" applies to %s, X.680 51.2)",
						vstr ? vstr : "?",
						tname ? tname : "?", vs_line,
						of_kw, tname ? tname : "?", tname ? tname : "?");
				} else {
					FATAL("Value %s is not a value of %s at line %d",
						vstr ? vstr : "?",
						tname ? tname : "?", vs_line);
				}
				return -1;
			}
			FATAL("This error happened for \"%s\" (meta %d) "
				"at line %d",
				arg->expr->Identifier ? arg->expr->Identifier : "?",
				arg->expr->meta_type,
				arg->expr->_lineno);
			return -1;
		}
		if(range && range->empty_constraint) {
			/* already refused with a more precise message */
			if(!(arg->expr->_mark & TM_BROKEN)) {
				FATAL("Constraint set for \"%s\" at line %d is empty "
					"(X.680 49.7, 51.4)",
					arg->expr->Identifier ? arg->expr->Identifier : "?",
					arg->expr->_lineno);
			}
			asn1constraint_range_free(range);
			return -1;
		}
		if(range && range->empty_root && !warned_empty_root) {
			WARNING("Extension root of \"%s\" at line %d is empty; "
				"every value is an extension addition "
				"(X.680 50.5, X.691 13.1)",
				arg->expr->Identifier ? arg->expr->Identifier : "?",
				arg->expr->_lineno);
			warned_empty_root = 1;
		}
		asn1constraint_range_free(range);
	}

	if(etype != ASN_BASIC_REAL && !rvalue) {
		ret = check_constraint_values_against_parent(
			arg, arg->expr, top_parent);
		RET2RVAL(ret, rvalue);
	}

	return rvalue;
}

static void
quiet_inline_eh(int severity, const char *fmt, ...) {
	(void)severity;
	(void)fmt;
}

static void
name_inline_exprs(asn1p_expr_t *expr, const char *fallback) {
	asn1p_expr_t *m;
	if(!expr) return;
	if(!expr->Identifier)
		expr->Identifier = strdup(fallback);
	TQ_FOR(m, &expr->members, next) {
		name_inline_exprs(m, fallback);
	}
}

static int
run_inline_checks(arg_t *carg) {
	int rvalue = 0;
	int ret;
	ret = asn1f_recurse_expr(carg, asn1f_fix_simple);
	RET2RVAL(ret, rvalue);
	ret = asn1f_fix_constr_tag(carg, 1);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(carg, asn1f_fix_constructed);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(carg, asn1f_check_constr_identifiers);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(carg, asn1f_check_constr_tags_distinct);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(carg, asn1f_fix_dereference_defaults);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(carg, asn1f_fix_dereference_values);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(carg, asn1f_resolve_constraints);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(carg, asn1f_check_constraints);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(carg, asn1f_check_default_in_subtype);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(carg, asn1f_check_param_governors);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(carg, asn1f_check_contents_inline_types);
	RET2RVAL(ret, rvalue);
	return rvalue;
}

static int
check_contents_ct_inline(arg_t *arg, const asn1p_constraint_t *ct) {
	int rvalue = 0;
	unsigned int i;

	if(!ct) return 0;
	if(ct->type == ACT_CT_CTNG && ct->value && ct->value->type == ATV_TYPE) {
		asn1p_expr_t *type = ct->value->value.v_type;
		if(type && (type->expr_type != A1TC_REFERENCE
			    || type->constraints != NULL)) {
			asn1p_expr_t *clone =
				asn1p_expr_clone_with_actuals(type, 0);
			if(clone) {
				asn1f_opaque_instance_t *instances = NULL;
				asn1f_opaque_instance_t *entry;
				const char *fallback = arg->expr->Identifier
					? arg->expr->Identifier : "?";
				arg_t carg = *arg;
				int ret;
				name_inline_exprs(clone, fallback);
				clone->parent_expr = arg->expr;
				clone->module = type->module
					? type->module : arg->mod;
				carg.expr = clone;
				carg.mod = clone->module;
				if(!carg.opaque_instances)
					carg.opaque_instances = &instances;

				carg.eh = quiet_inline_eh;
				ret = asn1f_recurse_expr(
					&carg, asn1f_fix_dereference_types);
				carg.eh = arg->eh;

				if(ret >= 0) {
					ret = run_inline_checks(&carg);
					RET2RVAL(ret, rvalue);
					for(entry = instances; entry;
					    entry = entry->next) {
						arg_t iarg = carg;
						if(entry->failed
						   || !entry->instance)
							continue;
						iarg.expr = entry->instance;
						iarg.mod = entry->instance->module
							? entry->instance->module
							: carg.mod;
						ret = run_inline_checks(&iarg);
						RET2RVAL(ret, rvalue);
					}
				}

				while(instances) {
					entry = instances;
					instances = entry->next;
					asn1p_expr_free(entry->actuals);
					asn1p_expr_free(entry->instance);
					free(entry);
				}
				asn1p_expr_free(clone);
			}
		}
	}
	for(i = 0; i < ct->el_count; i++) {
		int ret = check_contents_ct_inline(arg, ct->elements[i]);
		RET2RVAL(ret, rvalue);
	}
	return rvalue;
}

static int
asn1f_check_contents_inline_types(arg_t *arg) {
	if(!arg->expr || !arg->expr->constraints)
		return 0;
	if(arg->expr->lhs_params && arg->expr->spec_index == -1)
		return 0;
	return check_contents_ct_inline(arg, arg->expr->constraints);
}

static int
asn1f_check_duplicate(arg_t *arg) {
	arg_t tmparg = *arg;
	int rvalue = 0;

	/*
	 * This is a linear scan in search of a similar type.
	 * The linear scan is just fine for the task, no need to over-optimize.
	 */
	TQ_FOR(tmparg.mod, &arg->asn->modules, mod_next) {
		int critical = 1;	/* FATAL */

		if((arg->mod->_tags & MT_STANDARD_MODULE)
		!= (tmparg.mod->_tags & MT_STANDARD_MODULE)) {
			/* Ignore clashes with standard module */
			critical = 0;	/* WARNING */
		}

		TQ_FOR(tmparg.expr, &(tmparg.mod->members), next) {
			int diff_files;	/* different files */

			assert(tmparg.expr->Identifier);
			assert(arg->expr->Identifier);

			if(arg->expr->spec_index != -1)
				continue;

			if(tmparg.expr == arg->expr) break;

			if(strcmp(tmparg.expr->Identifier,
				  arg->expr->Identifier))
				continue;

			/* a type of a standard module that is not imported */
			if(asn1f_standard_type_unused(arg->asn, tmparg.mod,
						      tmparg.expr)
			|| asn1f_standard_type_unused(arg->asn, arg->mod,
						      arg->expr))
				continue;

			/* resolve clash of Identifier in different modules */
			/*
			 * Modules with an OID are told apart by it (X.680 13.8),
			 * the others by name (13.7). Modules of one name that
			 * differ in the OID have names of their own in what is
			 * generated (name_shared_modules()).
			 */
			int oid_exist = (tmparg.expr->module->module_oid && arg->expr->module->module_oid);
			int same_name = !strcmp(tmparg.expr->module->ModuleName, arg->expr->module->ModuleName);
			/* Two types of one module always clash (one OID). */
			int other_mod = (tmparg.mod != arg->mod);
			if (other_mod && (oid_exist || !same_name)) {

				tmparg.expr->_mark |= TM_NAMECLASH;
				arg->expr->_mark |= TM_NAMECLASH;
				continue;
			}

			diff_files = strcmp(arg->mod->source_file_name,
					tmparg.mod->source_file_name) ? 1 : 0;

			LOG(critical,
			"ASN.1 expression \"%s\" at line %d of module %s\n"
			"clashes with expression \"%s\" at line %d of module %s"
			"%s%s%s.\n"
			"Rename or remove either instance "
				"to resolve the conflict",
				arg->expr->Identifier,
				arg->expr->_lineno,
				arg->mod->ModuleName,
				tmparg.expr->Identifier,
				tmparg.expr->_lineno,
				tmparg.mod->ModuleName,
				diff_files ? " (" : "",
				diff_files ? tmparg.mod->source_file_name : "",
				diff_files ? ")" : "");
			if(critical)
				return -1;
			RET2RVAL(1, rvalue);
		}
		if(tmparg.mod == arg->mod) break;
	}

	return rvalue;
}

static int
asn1f_apply_unique_index(arg_t *arg) {
	if(!arg) { a1f_unique_index = 0; return 0; }

	if(A1F_IS_SPEC_ROOT(arg->expr))
		arg->expr->_mark |= A1F_SPEC_PHASE2;
	arg->expr->_type_unique_index = ++a1f_unique_index;

	return 0;
}

/* The largest unique index in expr, its members and its specializations */
static int
asn1f_max_unique_index(asn1p_expr_t *expr) {
    asn1p_expr_t *m;
    int max = expr->_type_unique_index;
    int i, v;
    for(i = 0; i < expr->specializations.pspecs_count; i++) {
        v = asn1f_max_unique_index(expr->specializations.pspec[i].my_clone);
        if(v > max) max = v;
    }
    TQ_FOR(m, &(expr->members), next) {
        v = asn1f_max_unique_index(m);
        if(v > max) max = v;
    }
    return max;
}

/*
 * Run phase I (and with with_phase_2, phase II) on every specialization that
 * missed it: a parameterized type defined in one module and first used from
 * a later one is cloned after its own module was processed, and a clone made
 * while phase II walks a type can belong to a type the walk already passed.
 * Without this the clone kept unresolved constraints and unique index 0, and
 * the C code referred to undefined asn_PER_memb_<x>_constr_0 tables.
 * Repeats until no new specialization appears (fixing one may create others).
 */
static int
asn1f_fix_late_specializations(arg_t *arg, int with_phase_2) {
    asn1p_module_t *mod;
    asn1p_expr_t *expr;
    int rvalue = 0;
    int progress;
    int ret;
    int i;

    do {
        progress = 0;
        TQ_FOR(mod, &(arg->asn->modules), mod_next) {
            arg->mod = mod;
            arg->ns = asn1_namespace_new_from_module(mod, 0);
            TQ_FOR(expr, &(mod->members), next) {
                /*
                 * An object set made of an actual parameter is appended to
                 * the module of the template (asn1f_hoist_pspec()). Where
                 * that module was processed before the one which uses the
                 * template, nothing has built the table of the set.
                 */
                if(is_hoisted_set(expr) && !expr->ioc_table
                   && !(expr->_mark & A1F_SPEC_PHASE1)) {
                    progress = 1;
                    arg->expr = expr;
                    ret = phase_1_1(arg, 0);
                    RET2RVAL(ret, rvalue);
                }
                /* so is an assignment made of an actual parameter */
                if(is_made_actual(expr)
                   && !(expr->_mark & A1F_SPEC_PHASE1)) {
                    progress = 1;
                    arg->expr = expr;
                    ret = phase_1_1(arg, 0);
                    RET2RVAL(ret, rvalue);
                    ret = asn1f_recurse_expr(arg, asn1f_fix_constr_autotag);
                    RET2RVAL(ret, rvalue);
                    ret = asn1f_recurse_expr(arg, asn1f_fix_bit_string);
                    RET2RVAL(ret, rvalue);
                    ret = asn1f_recurse_expr(arg,
                        asn1f_check_constr_tags_distinct);
                    RET2RVAL(ret, rvalue);
                }
                if(!expr->lhs_params || expr->spec_index != -1)
                    continue;
                for(i = 0; i < expr->specializations.pspecs_count; i++) {
                    asn1p_expr_t *clone =
                        expr->specializations.pspec[i].my_clone;
                    arg->expr = clone;
                    if(!(clone->_mark & A1F_SPEC_PHASE1)) {
                        progress = 1;
                        ret = phase_1_1(arg, 0);
                        RET2RVAL(ret, rvalue);
                        ret = asn1f_recurse_expr(arg,
                            asn1f_fix_constr_autotag);
                        RET2RVAL(ret, rvalue);
                        ret = asn1f_recurse_expr(arg, asn1f_fix_bit_string);
                        RET2RVAL(ret, rvalue);
                        ret = asn1f_recurse_expr(arg,
                            asn1f_check_constr_tags_distinct);
                        RET2RVAL(ret, rvalue);
                        clone->_mark |= A1F_SPEC_PHASE1;
                    }
                    if(with_phase_2 && !(clone->_mark & A1F_SPEC_PHASE2)) {
                        progress = 1;
                        ret = asn1f_recurse_expr(arg,
                            asn1f_fix_dereference_defaults);
                        RET2RVAL(ret, rvalue);
                        ret = asn1f_recurse_expr(arg, asn1f_resolve_constraints);
                        RET2RVAL(ret, rvalue);
                        ret = asn1f_recurse_expr(arg, asn1f_check_constraints);
                        RET2RVAL(ret, rvalue);
                        ret = asn1f_recurse_expr(arg, asn1f_check_default_in_subtype);
                        RET2RVAL(ret, rvalue);
                        ret = asn1f_recurse_expr(arg, asn1f_check_param_governors);
                        RET2RVAL(ret, rvalue);
                        /* Continue the numbering of the parameterized type */
                        a1f_unique_index = asn1f_max_unique_index(expr);
                        ret = asn1f_recurse_expr(arg, asn1f_apply_unique_index);
                        RET2RVAL(ret, rvalue);
                        clone->_mark |= A1F_SPEC_PHASE2;
                    }
                }
            }
            asn1_namespace_free(arg->ns);
            arg->ns = 0;
            if(rvalue == -1) return -1;
        }
    } while(progress);

    return rvalue;
}

static void
asn1f_clear_spec_marks(asn1p_t *asn) {
    asn1p_module_t *mod;
    asn1p_expr_t *expr;
    int i;
    TQ_FOR(mod, &(asn->modules), mod_next) {
        TQ_FOR(expr, &(mod->members), next) {
            if(is_hoisted_set(expr) || is_made_actual(expr))
                expr->_mark &= ~A1F_SPEC_PHASE1;
            for(i = 0; i < expr->specializations.pspecs_count; i++)
                expr->specializations.pspec[i].my_clone->_mark &=
                    ~(A1F_SPEC_PHASE1 | A1F_SPEC_PHASE2);
        }
    }
}

/*
 * Print everything to stderr
 */
static void
_default_error_logger(int _severity, const char *fmt, ...) {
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
