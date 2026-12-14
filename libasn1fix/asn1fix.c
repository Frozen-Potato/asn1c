#include "asn1fix_internal.h"
#include "asn1fix.h"

/* Print everything to stderr */
static void _default_error_logger(int _severity, const char *fmt, ...);

/*
 * Internal check functions.
 */
static int asn1f_fix_module__phase_1(arg_t *arg);
static int asn1f_fix_module__phase_2(arg_t *arg);
static void asn1f_mark_instance_name_clashes(asn1p_t *asn);
static int asn1f_fix_simple(arg_t *arg);	/* For INTEGER/ENUMERATED */
static int asn1f_fix_constructed(arg_t *arg);	/* For SEQUENCE/SET/CHOICE */
static int asn1f_resolve_constraints(arg_t *arg); /* For subtype constraints */
static int asn1f_check_constraints(arg_t *arg);	/* For subtype constraints */
static int asn1f_check_default_in_subtype(arg_t *arg);
static int asn1f_check_param_governors(arg_t *arg);
static int asn1f_check_duplicate(arg_t *arg);
static int asn1f_apply_unique_index(arg_t *arg);
static int phase_1_1(arg_t *arg, int prm2);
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

static int a1f_unique_index;

arg_t a1f_replace_me_with_proper_interface_arg;

/*
 * Scan every module defined here in search for inconsistences.
 */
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
    /* PHASE II. */
    TQ_FOR(arg.mod, &(asn->modules), mod_next) {
        arg.ns = asn1_namespace_new_from_module(arg.mod, 0);
        ret = asn1f_fix_module__phase_2(&arg);
        if(ret == -1) fatals++;
        if(ret == 1) warnings++;
        asn1_namespace_free(arg.ns);
        arg.ns = 0;
    }
    /* Specializations made during phase II (both phases). */
    ret = asn1f_fix_late_specializations(&arg, 1);
    if(ret == -1) fatals++;
    if(ret == 1) warnings++;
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
		break;
	default:
		FATAL("Module %s defined with ambiguous encoding reference",
			arg->mod->ModuleName);
		RET2RVAL(-1, rvalue);
	}

	/*
	 * Table constraints written with an object set expression.
	 */
	ret = asn1f_hoist_table_object_sets(arg);
	RET2RVAL(ret, rvalue);

	/*
	 * Do various non-recursive transformations.
	 */
	TQ_FOR(expr, &(arg->mod->members), next) {
		arg->expr = expr;
		ret = phase_1_1(arg, 0);
		RET2RVAL(ret, rvalue);
		/*
		 * Make sure everybody's behaving well.
		 */
		assert(arg->expr == expr);
	}
	TQ_FOR(expr, &(arg->mod->members), next) {
		arg->expr = expr;
		ret = phase_1_1(arg, 1);
		RET2RVAL(ret, rvalue);
		assert(arg->expr == expr);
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

		ret = asn1f_recurse_expr(arg, asn1f_fix_cstring);
		RET2RVAL(ret, rvalue);

		assert(arg->expr == expr);
	}

	/*
	 * ... Check for tags distinctness.
	 */
	TQ_FOR(expr, &(arg->mod->members), next) {
		arg->expr = expr;

		ret = asn1f_recurse_expr(arg, asn1f_check_constr_tags_distinct);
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
phase_1_1(arg_t *arg, int prm2) {
	asn1p_expr_t *expr = arg->expr;
	int rvalue = 0;
	int ret;

	if(expr->lhs_params && expr->spec_index == -1) {
		int i;
		if(!prm2)
			/* Do not process the parameterized type just yet */
			return 0;
		for(i = 0; i < expr->specializations.pspecs_count; i++) {
			arg->expr = expr->specializations.pspec[i].my_clone;
			ret = phase_1_1(arg, 0);
			RET2RVAL(ret, rvalue);
		}
		arg->expr = expr;	/* revert */
		return rvalue;
	} else if(prm2) {
		return 0;	/* Already done! */
	}
	if(A1F_IS_SPEC_ROOT(expr))
		expr->_mark |= A1F_SPEC_PHASE1;

	/* Check whether this type is a duplicate */
	if(!expr->lhs_params) {
		ret = asn1f_check_duplicate(arg);
		RET2RVAL(ret, rvalue);
	}

	DEBUG("=== Now processing \"%s\" (%d/0x%x) at line %d ===",
		expr->Identifier, expr->meta_type, expr->expr_type,
		expr->_lineno);
	assert(expr->meta_type != AMT_INVALID);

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
	 * Parse class information object sets.
	 */
	ret = asn1f_parse_class_object(arg);
	RET2RVAL(ret, rvalue);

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
 * " in the instance X" for a member of an instance of a parameterized type,
 * so the message names what made the DEFAULT wrong.
 */
static const char *
default_instance_of(const asn1p_expr_t *expr, char *buf, size_t size) {
	const asn1p_expr_t *top = expr;
	while(top->parent_expr) top = top->parent_expr;
	if(top->spec_index < 0 || !top->Identifier) return "";
	snprintf(buf, size, " (a member of the instance %s_P%d of the "
		"parameterized type %s, actual parameters at line %d)",
		top->Identifier, top->spec_index, top->Identifier,
		top->rhs_pspecs ? top->rhs_pspecs->_lineno : top->_lineno);
	return buf;
}

/*
 * A CharacterStringList DEFAULT { "ab", {0,0,0,99}, {3,1} } kept as opaque text
 * (X.680 41.8: cstring, Quadruple, Tuple or defined value). Walks the parts:
 * *nchars is the length, *wrongtype is set for a Quadruple not in a
 * UniversalString, UTF8String or BMPString, or a Tuple not in an IA5String,
 * *alpha is cleared when a part is outside the permitted alphabet. Returns 0
 * when the text is not understood (a defined value, anything odd).
 */
static int
default_charlist(const asn1p_value_t *dv, int etype,
		const asn1p_constraint_t *ct, asn1c_integer_t *nchars,
		int *wrongtype, int *alpha) {
	const char *p = (const char *)dv->value.string.buf;
	const char *e;
	int utf8 = etype == ASN_STRING_UTF8String
		|| etype == ASN_STRING_BMPString
		|| etype == ASN_STRING_UniversalString;
	int expect = 1;	/* a part is expected */
	int any = 0;

	*nchars = 0; *wrongtype = 0; *alpha = 1;
	if(!p || dv->value.string.size < 2) return 0;
	e = p + dv->value.string.size;
	while(p < e && isspace((unsigned char)*p)) p++;
	while(e > p && isspace((unsigned char)e[-1])) e--;
	if(e - p < 2 || *p != '{' || e[-1] != '}') return 0;
	for(p++, e--; ; ) {
		while(p < e && isspace((unsigned char)*p)) p++;
		if(p == e) break;
		if(!expect) {
			if(*p != ',') return 0;
			p++; expect = 1;
			continue;
		}
		if(*p == '"') {
			unsigned char *buf = malloc(e - p);
			size_t n = 0;
			int ok = 0;
			if(!buf) return 0;
			for(p++; p < e; p++) {
				if(*p == '"') {
					if(p + 1 < e && p[1] == '"') {
						buf[n++] = '"'; p++;
						continue;
					}
					ok = 1; p++;
					break;
				}
				if(*p == '\r' || *p == '\n') continue;
				buf[n++] = (unsigned char)*p;
			}
			if(!ok) { free(buf); return 0; }
			if(utf8) {
				size_t i;
				for(i = 0; i < n; i++)
					if((buf[i] & 0xC0) != 0x80) (*nchars)++;
				if(asn1constraint_alphabet_utf8_in_subtype(ct, buf, n) == 0)
					*alpha = 0;
			} else {
				*nchars += n;
				if(asn1constraint_alphabet_in_subtype(ct, buf, n) == 0)
					*alpha = 0;
			}
			free(buf);
		} else if(*p == '{') {
			long long v[4];
			int nv = 0;
			for(p++; ; ) {
				long long u = 0;
				int nd = 0;
				while(p < e && isspace((unsigned char)*p)) p++;
				while(p < e && *p >= '0' && *p <= '9') {
					if(u > 100000000) return 0;
					u = u * 10 + (*p++ - '0'); nd++;
				}
				if(!nd || nv == 4) return 0;
				v[nv++] = u;
				while(p < e && isspace((unsigned char)*p)) p++;
				if(p < e && *p == ',') { p++; continue; }
				if(p < e && *p == '}') { p++; break; }
				return 0;
			}
			if(nv == 2) {
				if(v[0] > 7 || v[1] > 15) return 0;
				if(etype != ASN_STRING_IA5String) *wrongtype = 1;
				(*nchars)++;
				if(asn1constraint_alphabet_char_in_subtype(ct,
						(v[0] << 4) + v[1]) == 0)
					*alpha = 0;
			} else if(nv == 4) {
				if(v[0] > 127 || v[1] > 255 || v[2] > 255 || v[3] > 255)
					return 0;
				if(!utf8) *wrongtype = 1;
				(*nchars)++;
				if(asn1constraint_alphabet_char_in_subtype(ct,
						(v[0] << 24) | (v[1] << 16) | (v[2] << 8) | v[3]) == 0)
					*alpha = 0;
			} else return 0;
		} else {
			return 0;	/* a defined value */
		}
		any = 1; expect = 0;
	}
	return any && !expect;
}

static int
asn1f_check_default_in_subtype_ex(arg_t *arg, const char *param_of,
                                  const char *param_gov) {
	asn1p_expr_t *expr = arg->expr;
	double mantissa_value = 0.0;
	char *mantissa_text = NULL, *mantissa_b2 = NULL;
	char *mantissa_b2e = NULL;
	int mres;
	asn1p_expr_t *top_parent;
	asn1p_expr_type_e etype;
	asn1p_value_t *dv = expr->marker.default_value;
	const char *what = "";
	char instbuf[160];
	int bad = 0;

	if(!dv)
		return 0;
	top_parent = asn1f_find_terminal_type(arg, expr);
	if(!top_parent)
		return 0;
	etype = top_parent->expr_type;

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
				 * The parser turned the enumerator name into its
				 * number: some enumerator must have that number.
				 */
				asn1p_expr_t *m;
				bad = 1;
				TQ_FOR(m, &(top_parent->members), next) {
					if(m->expr_type == A1TC_UNIVERVAL && m->value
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
					asn1f_printable_value(dv),
					expr->Identifier ? expr->Identifier : "?",
					param_of, expr->_lineno,
					param_gov ? param_gov : "NULL");
			} else {
				FATAL("The DEFAULT %s of \"%s\" at line %d%s is not a value "
					"of its NULL type: NULL (X.680 25.12, 24.3)",
					asn1f_printable_value(dv),
					expr->Identifier ? expr->Identifier : "?",
					expr->_lineno,
					default_instance_of(expr, instbuf, sizeof(instbuf)));
			}
			return -1;
		}
		if(bad) {
			if(param_of) {
				FATAL("The actual parameter %s for \"%s\" of \"%s\" at line %d "
					"is not a value of its governor %s: %s "
					"(X.683 8.12, X.680 %s)",
					asn1f_printable_value(dv),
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
				FATAL("The DEFAULT %s of \"%s\" at line %d%s is not a value "
					"of its %s type: %s (X.680 25.12, %s)",
					asn1f_printable_value(dv),
					expr->Identifier ? expr->Identifier : "?",
					expr->_lineno,
					default_instance_of(expr, instbuf, sizeof(instbuf)),
					etype == ASN_BASIC_BOOLEAN ? "BOOLEAN"
					: etype == ASN_BASIC_INTEGER ? "INTEGER" : "ENUMERATED",
					etype == ASN_BASIC_BOOLEAN ? "TRUE or FALSE"
					: etype == ASN_BASIC_INTEGER ? "a number or a name of the type"
					: "an enumerator name",
					etype == ASN_BASIC_BOOLEAN ? "18.3"
					: etype == ASN_BASIC_INTEGER ? "19.9" : "20.8");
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
				asn1f_printable_value(dv),
				expr->Identifier ? expr->Identifier : "?",
				param_of, expr->_lineno,
				dv->type == ATV_TUPLE ? "Tuple" : "Quadruple",
				dv->type == ATV_TUPLE ? "IA5String types"
				: "UniversalString, UTF8String or BMPString types",
				param_gov ? param_gov : "?");
		} else {
			FATAL("The DEFAULT %s of \"%s\" at line %d%s is a %s, which can "
				"only be used in value notation for %s (X.680 41.8)",
				asn1f_printable_value(dv),
				expr->Identifier ? expr->Identifier : "?", expr->_lineno,
				default_instance_of(expr, instbuf, sizeof(instbuf)),
				dv->type == ATV_TUPLE ? "Tuple" : "Quadruple",
				dv->type == ATV_TUPLE ? "IA5String types"
				: "UniversalString, UTF8String or BMPString types");
		}
		return -1;
	}
	if((etype & ASN_STRING_MASK) && dv->type == ATV_UNPARSED) {
		asn1c_integer_t n;
		int wrongtype, alpha;
		if(default_charlist(dv, etype, expr->combined_constraints,
				&n, &wrongtype, &alpha)) {
			if(wrongtype) {
				if(param_of) {
					FATAL("The actual parameter %s for \"%s\" of \"%s\" at line %d "
						"has a Quadruple or a Tuple of a kind its governor %s "
						"does not allow (X.683 8.12, X.680 41.8)",
						asn1f_printable_value(dv),
						expr->Identifier ? expr->Identifier : "?",
						param_of, expr->_lineno,
						param_gov ? param_gov : "?");
				} else {
					FATAL("The DEFAULT %s of \"%s\" at line %d%s has a "
						"Quadruple or a Tuple of a kind the type does "
						"not allow: a Quadruple is only for "
						"UniversalString, UTF8String or BMPString "
						"types, a Tuple only for IA5String types "
						"(X.680 41.8)",
						asn1f_printable_value(dv),
						expr->Identifier ? expr->Identifier : "?",
						expr->_lineno,
						default_instance_of(expr, instbuf, sizeof(instbuf)));
				}
				return -1;
			}
			if(expr->combined_constraints
			   && asn1constraint_size_in_subtype(
					expr->combined_constraints, n) == 0) {
				bad = 1;
				what = " (the SIZE)";
			} else if(!alpha) {
				bad = 1;
				what = " (the permitted alphabet)";
			}
		}
	}

	if((etype == ASN_CONSTR_SEQUENCE_OF || etype == ASN_CONSTR_SET_OF)
	   && dv->type == ATV_UNPARSED && default_brace_count(dv) == -2) {
		if(param_of) {
			FATAL("The actual parameter %s for \"%s\" of \"%s\" at line %d "
				"has a comma that no component value precedes or follows "
				"for its governor %s (X.683 8.12, X.680 26.3)",
				asn1f_printable_value(dv),
				expr->Identifier ? expr->Identifier : "?",
				param_of, expr->_lineno,
				param_gov ? param_gov : "?");
		} else {
			FATAL("The DEFAULT %s of \"%s\" at line %d%s has a comma "
				"that no component value precedes or follows; "
				"a SequenceOfValue is a list of values "
				"(X.680 26.3)",
				asn1f_printable_value(dv),
				expr->Identifier ? expr->Identifier : "?",
				expr->_lineno,
				default_instance_of(expr, instbuf, sizeof(instbuf)));
		}
		return -1;
	}

	if(!bad && !expr->combined_constraints)
		return 0;
	if(bad) {
		/* judged above */
	} else if(etype == ASN_BASIC_INTEGER && dv->type == ATV_INTEGER) {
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
		/* the gaps of a union and the EXCEPT parts */
		if(asn1constraint_int_in_subtype(expr->combined_constraints,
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
					asn1f_printable_value(dv),
					expr->Identifier ? expr->Identifier : "?",
					param_of, expr->_lineno,
					param_gov ? param_gov : "REAL");
			} else {
				FATAL("The DEFAULT %s of \"%s\" at line %d: the value cannot "
					"be checked against the subtype of the type (X.680 "
					"21.5, 51.4.2)",
					asn1f_printable_value(dv),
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
		  && dv->type == ATV_BITVECTOR
		  && dv->value.binary_vector.size_in_bits >= 0) {
		asn1c_integer_t sz = dv->value.binary_vector.size_in_bits;
		if(etype == ASN_BASIC_OCTET_STRING) sz = (sz + 7) / 8;
		if(asn1constraint_size_in_subtype(expr->combined_constraints, sz) == 0) {
			bad = 1;
			what = " (the SIZE)";
		}
	} else if((etype & ASN_STRING_MASK) && dv->type == ATV_STRING
		  && dv->value.string.buf) {
		int utf8 = etype == ASN_STRING_UTF8String
			|| etype == ASN_STRING_BMPString
			|| etype == ASN_STRING_UniversalString;
		asn1c_integer_t sz = utf8 ? default_utf8_chars(dv)
					  : dv->value.string.size;
		if(asn1constraint_size_in_subtype(expr->combined_constraints, sz) == 0) {
			bad = 1;
			what = " (the SIZE)";
		} else if(!utf8 && asn1constraint_alphabet_in_subtype(
				expr->combined_constraints,
				dv->value.string.buf, dv->value.string.size) == 0) {
			bad = 1;
			what = " (the permitted alphabet)";
		} else if(utf8 && asn1constraint_alphabet_utf8_in_subtype(
				expr->combined_constraints,
				dv->value.string.buf, dv->value.string.size) == 0) {
			bad = 1;
			what = " (the permitted alphabet)";
		} else if(asn1constraint_string_in_subtype(
				expr->combined_constraints,
				dv->value.string.buf, dv->value.string.size, utf8) == 0) {
			bad = 1;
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
		  && dv->type == ATV_UNPARSED) {
		/* the unit of the SIZE is the component value (X.680 51.5.4) */
		int n = default_brace_count(dv);
		if(n >= 0 && asn1constraint_size_in_subtype(
				expr->combined_constraints, n) == 0) {
			bad = 1;
			what = " (the SIZE)";
		}
	}
	if(bad) {
		if(param_of) {
			FATAL("The actual parameter %s for \"%s\" of \"%s\" at line %d "
				"is not a value of its governor %s%s "
				"(X.683 8.12, X.680 51.2 - 51.7)",
				asn1f_printable_value(dv),
				expr->Identifier ? expr->Identifier : "?",
				param_of, expr->_lineno,
				param_gov ? param_gov : "?",
				what);
		} else {
			FATAL("The DEFAULT %s of \"%s\" at line %d%s is outside the "
				"subtype of its type%s; it must be a value of the type "
				"including its constraints (X.680 25.12, 51.2 - 51.7)",
				asn1f_printable_value(dv),
				expr->Identifier ? expr->Identifier : "?", expr->_lineno,
				default_instance_of(expr, instbuf, sizeof(instbuf)),
				what);
		}
		return -1;
	}
	return 0;
}

static int
asn1f_check_default_in_subtype(arg_t *arg) {
	return asn1f_check_default_in_subtype_ex(arg, NULL, NULL);
}

static const char *
param_governor_name(const struct asn1p_param_s *param) {
	if(param->governor)
		return asn1p_ref_string(param->governor);
	if(param->governor_expr) {
		if(param->governor_expr->expr_type == A1TC_REFERENCE
		   && param->governor_expr->reference)
			return asn1p_ref_string(param->governor_expr->reference);
		return ASN_EXPR_TYPE2STR(param->governor_expr->expr_type);
	}
	return "?";
}

/*
 * Check each value actual parameter of a parameterized specialization against
 * its parameter governor (X.683 8.3, 9.6).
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

		if(ap->meta_type != AMT_VALUE || !ap->value)
			continue;
		if(!param->governor_expr && !param->governor)
			continue;

		if(param->governor_expr) {
			gov_expr = asn1p_expr_clone(param->governor_expr, 0);
		} else {
			gov_expr = asn1p_expr_new(expr->lhs_params->_lineno, expr->module);
			if(gov_expr) {
				gov_expr->meta_type = AMT_TYPEREF;
				gov_expr->expr_type = A1TC_REFERENCE;
				gov_expr->reference = asn1p_ref_clone(param->governor);
			}
		}
		if(!gov_expr)
			return -1;

		free(gov_expr->Identifier);
		gov_expr->Identifier = strdup(param->argument ? param->argument : "?");
		gov_expr->_lineno = ap->_lineno ? ap->_lineno : expr->rhs_pspecs->_lineno;
		gov_expr->marker.default_value = asn1p_value_clone(ap->value);
		if(!gov_expr->module)
			gov_expr->module = expr->module ? expr->module : arg->mod;

		const char *param_of = expr->Identifier ? expr->Identifier : "?";
		const char *param_gov = param_governor_name(param);

		garg = *arg;
		garg.expr = gov_expr;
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
			ret = asn1f_check_default_in_subtype_ex(&garg, param_of, param_gov);
			RET2RVAL(ret, rvalue);
		}

		asn1p_expr_free(gov_expr);
	}

	return rvalue;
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

	/* Inner subtyping (X.680 51.8): resolve and validate */
	if(!ret) {
		ret = asn1constraint_inner(arg, top_parent);
		RET2RVAL(ret, rvalue);
	}

	if(arg->expr->lhs_params && arg->expr->spec_index >= 0)
		return rvalue;

	int warned_empty_root = 0;
	for(i = 0; i < sizeof(test_types)/sizeof(test_types[0]); i++) {
		range = asn1constraint_compute_constraint_range(
				arg->expr->Identifier,
				etype,
				arg->expr->combined_constraints,
				test_types[i], 0, 0,
				CPR_noflags /* ignore -fbless-SIZE */);
		if(!range && errno == EPERM) {
			FATAL("This error happened for \"%s\" (meta %d) "
				"at line %d",
				arg->expr->Identifier,
				arg->expr->meta_type,
				arg->expr->_lineno);
			return -1;
		}
		if(range && range->empty_constraint) {
			FATAL("Constraint set for \"%s\" at line %d is empty "
				"(X.680 49.7, 51.4)",
				arg->expr->Identifier ? arg->expr->Identifier : "?",
				arg->expr->_lineno);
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

	return rvalue;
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

			/* resolve clash of Identifier in different modules */
			int oid_exist = (tmparg.expr->module->module_oid && arg->expr->module->module_oid);
			if ((!oid_exist && strcmp(tmparg.expr->module->ModuleName, arg->expr->module->ModuleName)) ||
				(oid_exist && !asn1p_oid_compare(tmparg.expr->module->module_oid, arg->expr->module->module_oid))) {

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
                        ret = asn1f_recurse_expr(arg, asn1f_fix_cstring);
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
