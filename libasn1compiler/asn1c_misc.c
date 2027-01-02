#include "asn1c_internal.h"
#include "asn1c_misc.h"

#include <asn1fix_crange.h>	/* constraint groker from libasn1fix */
#include <asn1fix_export.h>	/* other exportable stuff from libasn1fix */

/*
 * Checks that the given string is not a reserved C/C++ keyword [1],[2].
 * _* keywords not included, since asn1 identifiers cannot begin with hyphen [3]
 * [1] ISO/IEC 9899:2011 (C11), 6.4.1
 * [2] ISO/IEC 14882:2014 (C++14), 2.12
 * [3] ISO/IEC 8824-1:2003 (asn1) 11.3
 */
static char *res_kwd[] = {
		/* C */
	"auto", "break", "case", "char", "const", "continue", "default", "do",
	"double", "else", "enum", "extern", "float", "for", "goto", "if",
	"inline", "int", "long", "register", "restrict", "return", "short",
	"signed", "sizeof", "static", "struct", "switch", "typedef", "union",
	"unsigned", "void", "volatile", "while",
		/* C++ */
	"alignas", "alignof", "and", "and_eq", "asm", "bitand", "bitor", "bool",
	"catch", "char16_t", "char32_t", "class", "compl", "const_cast",
	"constexpr", "decltype", "delete", "delete", "dynamic_cast",
	"explicit", "export", "false", "friend", "mutable", "namespace", "new",
	"noexcept", "not", "not_eq", "nullptr", "operator", "or", "or_eq",
	"private", "protected", "public", "reinterpret_cast", "static_assert",
	"static_cast", "template", "this", "thread_local", "throw", "true", "try",
	"typeid", "typename", "using", "virtual", "wchar_t", "xor", "xor_eq"
};
static int
reserved_keyword(const char *str) {
	size_t i;
	for(i = 0 ; i < sizeof(res_kwd)/sizeof(res_kwd[0]); i++) {
		if(strcmp(str, res_kwd[i]) == 0)
			return 1;
	}
	return 0;
}

const char *
asn1c_prefix()
{
	const char *prefix = getenv("ASN1C_PREFIX");

	if(!prefix) prefix = "";

	return prefix;
}

/*
 * Construct identifier from multiple parts.
 * Convert unsafe characters to underscores.
 */
const char *
asn1c_make_identifier(enum ami_flags_e flags, asn1p_expr_t *expr, ...) {
	static char *storage;
	static int storage_size;
	int nodelimiter = 0;
	int null_macro;
	va_list ap;
	char *str;
	char *nextstr;
	char *first = 0;
	ssize_t size = 0;
	char *p;
	const char *prefix = NULL;
	char *sptr[4], **psptr = &sptr[0];
	int sptr_cnt = 0;

	if(flags & AMI_USE_PREFIX)
		prefix = asn1c_prefix();

	if(expr) {
		/*
		 * Estimate the necessary storage size
		 */
		if(expr->Identifier == NULL)
			return "Member";
		/*
		 * Add MODULE name to resolve clash
		 */
		if(expr->_mark & TM_NAMECLASH) {
			asn1p_module_t *m = expr->name_module
				? expr->name_module : expr->module;
			char *mn = (char *)(uintptr_t)asn1p_module_name_of(m);
			size += strlen(mn) + 2;
			sptr[sptr_cnt++] = mn;
		}
		sptr[sptr_cnt++] = expr->Identifier;

		size += strlen(expr->Identifier);
		if(expr->spec_index != -1 && expr->_lineno) {
			/*
			 * An instance of a parameterized type: Name_P<index>,
			 * the index of the instance among those of its type.
			 */
			static char buf[32];
			size += 1 + snprintf(buf, sizeof buf, "P%d",
				expr->spec_index);
			sptr[sptr_cnt++] = (char *)&buf;
		}
	} else {
		size = -1;
	}
	sptr[sptr_cnt++] = (char *)0;

	va_start(ap, expr);
	while((str = va_arg(ap, char *)))
		size += 1 + strlen(str);
	va_end(ap);
	if(size == -1) return NULL;

	if(prefix)
		size += 1 + strlen(prefix);
	size += 1;	/* The '_' after a lone NULL, see below */
	/*
	 * Make sure we have the required amount of storage.
	 */
	if(storage_size <= size) {
        char *tmp = malloc(size + 1);
        if(tmp) {
            free(storage);
            storage = tmp;
            storage_size = size + 1;
        } else {
            return NULL;
        }
	}

	/*
	 * Fill-in the storage.
	 */
	va_start(ap, expr);
	p = storage;
	if(prefix) {
		strcpy(storage, prefix);
		p += strlen(prefix);
		nodelimiter = 1;
	}
	nextstr = "";
	for(str = 0; str || nextstr; str = nextstr) {
		int subst_made = 0;
		nextstr = *(psptr) ? *(psptr++) : va_arg(ap, char *);

		if(str == 0) {
			str = first = nextstr;
			nextstr = *(psptr) ? *(psptr++) : va_arg(ap, char *);
			if (!first) continue;
		}

		if(str[0] == '\0') {
			nodelimiter = 1;	/* No delimiter */
			continue;
		}

		if(str[0] == ' ' && str[1] == '\0') {
			*p++ = ' ';
			nodelimiter = 1;	/* No delimiter */
			continue;
		}

		if(str != first && !nodelimiter && !(flags & AMI_NODELIMITER))
			*p++ = '_';	/* Delimiter between tokens */
		nodelimiter = 0;

		/*
		 * If it is a single argument, check that it does not clash
		 * with C/C++ language keywords.
		 */
		if((flags & AMI_CHECK_RESERVED)
		&& str == first && !nextstr && reserved_keyword(str)) {
			*p++ = toupper(*str++);
			/* Fall through */
		}

		/*
		 * NULL alone is the name asn1c gives the open type alternative of
		 * a NULL written in an information object; in C it is a macro.
		 * Spell it NULL_ (no ASN.1 name can end in '-', so this cannot
		 * collide with another member).
		 */
		null_macro = (flags & AMI_CHECK_RESERVED) && str == first
			&& !nextstr && strcmp(str, "NULL") == 0;

		for(; *str; str++) {
			if(isalnum(*str)) {
				*p++ = *str;
				subst_made = 0;
			} else if(!subst_made++) {
				if((flags & AMI_MASK_ONLY_SPACES)
						&& !isspace(*str)) {
					*p ++ = *str;
				} else {
					*p++ = '_';
				}
			}
		}
		if(null_macro) *p++ = '_';
	}
	va_end(ap);
	*p = '\0';

	assert((p - storage) <= storage_size);

	return storage;
}

int
asn1c_bit_string_has_named_bits(const asn1p_expr_t *expr) {
	const asn1p_expr_t *v;
	if(!expr || expr->expr_type != ASN_BASIC_BIT_STRING) return 0;
	TQ_FOR(v, &(expr->members), next) {
		if(v->expr_type == A1TC_UNIVERVAL) return 1;
	}
	return 0;
}

const char *
asn1c_type_name_def(arg_t *arg, asn1p_expr_t *expr) {
	const char *n = asn1c_type_name(arg, expr, TNF_SAFE);
	const asn1p_expr_t *named = expr;
	if(n && strcmp(n, "BIT_STRING") == 0
	   && expr->expr_type == A1TC_REFERENCE && expr->reference
	   && expr->reference->comp_count
	   && expr->reference->components[expr->reference->comp_count - 1]
			.name[0] == '&') {
		/* A member typed by a class field is the field's type (X.681
		 * 14.3): the named bits of the field are those of the member */
		named = WITH_MODULE_NAMESPACE(
			expr->module, expr_ns,
			asn1f_class_access_ex(arg->asn, expr->module, expr_ns,
					      expr, expr->rhs_pspecs,
					      expr->reference));
	}
	if(n && asn1c_bit_string_has_named_bits(named)
	   && strcmp(n, "BIT_STRING") == 0)
		return "BIT_STRING_named";
	return n;
}

/*
 * An open type whose type nothing selects: "CL.&Type", with a simple table
 * constraint or without a table constraint, and no component relation
 * (X.681 14.2, X.682 10.6 a). Its value is kept as its encoding
 * (OPEN_TYPE_raw.h).
 */
int
asn1c_is_open_value(arg_t *arg, asn1p_expr_t *expr) {
	const asn1p_constraint_t *crc;
	asn1p_expr_t *field;

	if(expr->expr_type != A1TC_REFERENCE || !expr->reference
	   || expr->reference->comp_count != 2
	   || expr->reference->components[1].lex_type != RLT_AmpUppercase)
		return 0;
	crc = asn1p_get_component_relation_constraint(expr->combined_constraints);
	if(crc && crc->el_count > 1) return 0;	/* an open type CHOICE */
	/* INSTANCE OF (X.681 C.7) keeps its own form */
	if(expr->parent_expr && (expr->parent_expr->_mark & TM_INSTANCE_OF))
		return 0;
	field = WITH_MODULE_NAMESPACE(
		expr->module, expr_ns,
		asn1f_class_access_ex(arg->asn, expr->module, expr_ns, expr,
				      expr->rhs_pspecs, expr->reference));
	/* not a value set field (X.681 14.3), which names a type */
	return field && field->expr_type == ASN_TYPE_ANY;
}

/* asn1c_is_open_value() of expr, or of the defined type which it names */
int
asn1c_is_open_value_type(arg_t *arg, asn1p_expr_t *expr) {
	int depth;

	for(depth = 0; expr && depth < 100; depth++) {
		const asn1p_ref_t *ref = expr->reference;
		if(asn1c_is_open_value(arg, expr)) return 1;
		if(expr->expr_type != A1TC_REFERENCE || !ref || !ref->comp_count
		   || ref->components[ref->comp_count - 1].name[0] == '&')
			return 0;
		expr = WITH_MODULE_NAMESPACE(
			expr->module, expr_ns,
			asn1f_lookup_symbol_ex(arg->asn, expr_ns, expr, ref));
	}
	return 0;
}

asn1p_expr_t *asn1c_include_pspecs;

/* The parameterized type that the instance `inst` is a specialization of */
asn1p_expr_t *
asn1c_instance_template(arg_t *arg, const asn1p_expr_t *inst) {
	asn1p_module_t *mod;
	asn1p_expr_t *e;
	int i;

	TQ_FOR(mod, &arg->asn->modules, mod_next)
	TQ_FOR(e, &mod->members, next) {
		if(!e->lhs_params || e->spec_index != -1) continue;
		for(i = 0; i < e->specializations.pspecs_count; i++)
			if(e->specializations.pspec[i].my_clone == inst)
				return e;
	}
	return NULL;
}

const char *
asn1c_type_name(arg_t *arg, asn1p_expr_t *expr, enum tnfmt _format) {
	asn1p_expr_t *exprid = 0;
	asn1p_expr_t *top_parent;
	asn1p_expr_t *terminal = 0;
	int stdname = 0;
	const char *typename;
	const char *prefix;

	/* Rewind to the topmost parent expression */
	if((top_parent = expr->parent_expr))
		while(top_parent->parent_expr)
			top_parent = top_parent->parent_expr;

	if(0) DEBUG("asn1c_type_name(%s: 0x%x)",
		expr->Identifier, expr->expr_type);

	if(asn1c_is_open_value(arg, expr)) {
		switch(_format) {
		case TNF_CTYPE:
		case TNF_RSAFE:
			return "OPEN_TYPE_raw_t";
		case TNF_INCLUDE:
			return "<OPEN_TYPE_raw.h>";
		default:
			return "OPEN_TYPE_value";
		}
	}

	switch(expr->expr_type) {
	case A1TC_REFERENCE:
		typename = expr->reference->components[
			expr->reference->comp_count-1].name;
		if(typename[0] == '&') {
			arg_t tmp = *arg;

			/*
			 * This is a reference to a type defined in a class.
			 * Resolve it and use instead.
			 */
            tmp.expr = WITH_MODULE_NAMESPACE(
                arg->expr->module, expr_ns,
                asn1f_class_access_ex(arg->asn, arg->expr->module, expr_ns,
                                      arg->expr, expr->rhs_pspecs,
                                      expr->reference));
            if(!tmp.expr) return NULL;

			return asn1c_type_name(&tmp, tmp.expr, _format);
		}

        terminal = WITH_MODULE_NAMESPACE(
            expr->module, expr_ns,
            (expr->meta_type == AMT_TYPEREF) ? 
                asn1f_lookup_symbol_ex(arg->asn, expr_ns, expr, expr->reference) :
                asn1f_find_terminal_type_ex(arg->asn, expr_ns, expr));

        if(_format == TNF_INCLUDE && !terminal && asn1c_include_pspecs
           && !expr->rhs_pspecs && expr->meta_type == AMT_TYPEREF) {
            /* An instance whose name carries its module (the clash of
             * Flag{T} of two modules): the file of its template does too */
            asn1p_expr_t *inst;
            expr->rhs_pspecs = asn1c_include_pspecs;
            inst = WITH_MODULE_NAMESPACE(
                expr->module, expr_ns,
                asn1f_lookup_symbol_ex(arg->asn, expr_ns, expr,
                                       expr->reference));
            expr->rhs_pspecs = NULL;
            if(inst && inst->spec_index != -1 && inst->_lineno) {
                if(inst->_mark & TM_NAMECLASH) {
                    terminal = inst;
                } else {
                    /* the file of an instance is the file of its template,
                     * which carries the name of its module when the name of
                     * the template clashes with that of a type of another
                     * module */
                    asn1p_expr_t *tmpl = asn1c_instance_template(arg, inst);
                    if(tmpl && (tmpl->_mark & TM_NAMECLASH))
                        terminal = tmpl;
                }
            } else if(inst && inst->spec_index != -1 && !inst->_lineno) {
                /* an instance which is a class field reference
                 * (class_field_instance_names()): the same */
                asn1p_expr_t *tmpl = asn1c_instance_template(arg, inst);
                if(tmpl && (tmpl->_mark & TM_NAMECLASH))
                    terminal = tmpl;
            }
        }

        if(_format == TNF_RSAFE && terminal
           && !(terminal->expr_type & ASN_CONSTR_MASK)) {
            /*
             * "struct X" must name a struct that exists. An alias of an
             * alias (PFL ::= Freq) has none of its own: follow plain type
             * references to the constructed type they end in. Anything
             * else (parameterized, class field, non-constructed end)
             * keeps the directly referenced symbol.
             */
            asn1p_expr_t *cur = terminal;
            int hops;
            for(hops = 0; hops < 64 && cur; hops++) {
                asn1p_expr_t *next;
                if(cur->expr_type & ASN_CONSTR_MASK) break;
                /* CL.&f of a field whose type is a type reference is that
                 * type: C.h has no "struct Plain" for Plain ::= CL.&f */
                if(cur->expr_type == A1TC_REFERENCE
                   && cur->meta_type == AMT_TYPEREF && cur->reference
                   && cur->reference->comp_count == 2
                   && cur->reference->components[1].lex_type
                          == RLT_Amplowercase) {
                    next = WITH_MODULE_NAMESPACE(
                        cur->module, ref_ns,
                        asn1f_class_access_ex(arg->asn, cur->module, ref_ns,
                                              cur, cur->rhs_pspecs,
                                              cur->reference));
                    if(!next || next->expr_type != A1TC_REFERENCE) {
                        cur = 0;
                        break;
                    }
                    cur = next;
                    continue;
                }
                if(cur->expr_type != A1TC_REFERENCE
                   || cur->meta_type != AMT_TYPEREF
                   || cur->lhs_params || cur->rhs_pspecs
                   || !cur->reference
                   || cur->reference->comp_count < 1
                   || cur->reference->components[
                          cur->reference->comp_count-1].name[0] == '&') {
                    cur = 0;
                    break;
                }
                next = WITH_MODULE_NAMESPACE(
                    cur->module, ref_ns,
                    asn1f_lookup_symbol_ex(arg->asn, ref_ns, cur,
                                           cur->reference));
                cur = next;
            }
            if(cur && (cur->expr_type & ASN_CONSTR_MASK))
                terminal = cur;
        }

        if(_format == TNF_RSAFE) {
			if(terminal && terminal->expr_type & ASN_CONSTR_MASK) {
				typename = terminal->Identifier;
			}
		}

		if(_format == TNF_CTYPE || _format == TNF_CONSTYPE) {
			/*
			 * If the component references the type itself,
			 * switch to a recursion-safe type naming
			 * ("struct foo" instead of "foo_t").
			 */
			if(terminal && terminal == top_parent) {
				_format = TNF_RSAFE;
			}
		}

		if(_format != TNF_RSAFE  && terminal && ((terminal->spec_index != -1) || (terminal->_mark & TM_NAMECLASH))) {
			exprid = terminal;
			typename = 0;
		} else if(_format == TNF_RSAFE && typename && terminal
			&& terminal->spec_index == -1
			&& (terminal->_mark & TM_NAMECLASH)) {
			/*
			 * "struct X" must match the definition, which carries
			 * the module prefix ("struct ModA_Item"). Only the
			 * module prefix is added (MODULE_NAME_OF(exprid));
			 * parameterized instances keep their historic name.
			 */
			exprid = terminal;
		} else if(_format == TNF_RSAFE && typename && terminal
			&& terminal->spec_index != -1 && terminal->_lineno
			&& (terminal->expr_type & ASN_CONSTR_MASK)) {
			/*
			 * A specialization of a parameterized type
			 * (SEQUENCE OF Pair{INTEGER}): "struct Pair_<N>P<k>",
			 * the name of its definition, not of the template.
			 */
			exprid = terminal;
		}

		break;
	case ASN_BASIC_INTEGER:
	case ASN_BASIC_ENUMERATED:
	case ASN_BASIC_REAL:
        if((expr->expr_type == ASN_BASIC_REAL
            && (_format == TNF_CONSTYPE || !(arg->flags & A1C_USE_WIDE_TYPES)
                || asn1c_REAL_storage(arg, expr) != RL_NOTFIT))
           || asn1c_type_fits_long(arg, expr)) {
            switch(_format) {
	    case TNF_CONSTYPE:
	        if(expr->expr_type == ASN_BASIC_REAL) {
		    return "double";
		} else if(asn1c_type_fits_long(arg, expr) == FL_FITS_UNSIGN) {
		    return "asn_uint_t";
		} else {
		    return "asn_int_t";
	      }
            case TNF_CTYPE:
            case TNF_RSAFE:
                if(expr->expr_type == ASN_BASIC_REAL) {
                    asn1cnst_range_t *range = asn1constraint_compute_OER_range(
                        expr->Identifier, ASN_BASIC_REAL,
                        expr->combined_constraints, ACT_EL_RANGE, 0, 0, 0);
                    if(range->narrowing == NARROW_FLOAT32) {
                        asn1constraint_range_free(range);
                        return "float";
                    } else {
                        asn1constraint_range_free(range);
                        return "double";
                    }
                } else if(asn1c_type_fits_long(arg, expr) == FL_FITS_UNSIGN) {
                    return "asn_uint_t";
                } else {
                    return "asn_int_t";
                }
            default:
				typename = 0;
				switch(expr->expr_type) {
				case ASN_BASIC_INTEGER:
					typename = "NativeInteger"; break;
				case ASN_BASIC_ENUMERATED:
					typename = "NativeEnumerated"; break;
				case ASN_BASIC_REAL:
					typename = "NativeReal"; break;
				default:
					break;
				}
				break;
			}
			if(typename) {
				if(_format != TNF_INCLUDE)
					return typename;
				stdname = 1;
				break;
			}
		}
		/* Fall through */
	default:
		if(expr->expr_type
		& (ASN_CONSTR_MASK | ASN_BASIC_MASK | ASN_STRING_MASK)) {
			if(_format == TNF_RSAFE)
				_format = TNF_CTYPE;
			stdname = 1;
			typename = ASN_EXPR_TYPE2STR(expr->expr_type);
			if(_format == TNF_INCLUDE) {
				if(expr->expr_type == ASN_CONSTR_SEQUENCE)
					typename = "constr_SEQUENCE";
				else if(expr->expr_type == ASN_BASIC_EXTERNAL)
					/* External.h of a type External would be
					 * the same file where names fold case */
					typename = "EXTERNAL_type";
				else if(expr->expr_type == ASN_BASIC_TIME)
					/* TIME.h would shadow <time.h> where file names
					 * are case insensitive */
					typename = "TIME_type";
				else if(expr->expr_type == ASN_CONSTR_CHOICE)
					typename = "constr_CHOICE";
				else if(expr->expr_type == ASN_CONSTR_SET)
					typename = "constr_SET";
				else if(expr->expr_type == ASN_CONSTR_SEQUENCE_OF)
					typename = "constr_SEQUENCE_OF";
				else if(expr->expr_type == ASN_CONSTR_SET_OF)
					typename = "constr_SET_OF";
				else if(expr->expr_type == ASN_CONSTR_OPEN_TYPE)
					typename = "OPEN_TYPE";
			}
		} else {
			_format = TNF_RSAFE;
			typename = expr->Identifier;
		}
	}

	prefix = stdname ? "" : asn1c_prefix();

	switch(_format) {
	case TNF_UNMODIFIED:
		return asn1c_make_identifier(AMI_MASK_ONLY_SPACES | AMI_NODELIMITER | (stdname ? 0 : AMI_USE_PREFIX),
			0, prefix, MODULE_NAME_OF(exprid), exprid ? exprid->Identifier : typename, (char*)0);
	case TNF_INCLUDE:
		return asn1c_make_identifier(
			AMI_MASK_ONLY_SPACES | AMI_NODELIMITER,
			0, ((!stdname || (arg->flags & A1C_INCLUDES_QUOTED))
				? "\"" : "<"),
			prefix, MODULE_NAME_OF(exprid),
			exprid ? exprid->Identifier : typename,
			((!stdname || (arg->flags & A1C_INCLUDES_QUOTED))
				? ".h\"" : ".h>"), (char*)0);
	case TNF_SAFE:
		return asn1c_make_identifier(stdname ? 0 : AMI_USE_PREFIX, exprid, typename, (char*)0);
	case TNF_CTYPE:	/* C type */
	case TNF_CONSTYPE:	/* C type */
		return asn1c_make_identifier(stdname ? 0 : AMI_USE_PREFIX, exprid,
				exprid?"t":typename, exprid?0:"t", (char*)0);
	case TNF_RSAFE:	/* Recursion-safe type */
		if(exprid && exprid->spec_index != -1 && exprid->_lineno) {
			char *id = strdup(asn1c_make_identifier(0, exprid, (char *)0));
			const char *r;
			if(!id) return NULL;
			r = asn1c_make_identifier(AMI_CHECK_RESERVED | AMI_NODELIMITER,
				0, "struct", " ", prefix, id, (char *)0);
			free(id);
			return r;
		}
		return asn1c_make_identifier(AMI_CHECK_RESERVED | AMI_NODELIMITER, 0,
			"struct", " ", prefix, MODULE_NAME_OF(exprid), typename, (char*)0);
	}

	assert(!"unreachable");
	return typename;
}

static asn1p_expr_type_e
expr_get_type(arg_t *arg, asn1p_expr_t *expr) {
        asn1p_expr_t *terminal;
        terminal = asn1f_find_terminal_type_ex(arg->asn, arg->ns, expr);
        if(terminal) return terminal->expr_type;
        return A1TC_INVALID;
}

/*
 * Which width OER gives the REAL type: what the constraints of this very
 * expression allow (X.696 12.2, 12.3). It is no statement about the C type.
 */
static enum asn1c_fitsfloat_e
REAL_constraint_width(arg_t *arg, asn1p_expr_t *expr) {
    asn1p_expr_type_e etype = expr_get_type(arg, expr);
    if(etype == ASN_BASIC_REAL) {
        asn1cnst_range_t *range = asn1constraint_compute_OER_range(
            expr->Identifier, etype, expr->combined_constraints, ACT_EL_RANGE,
            0, 0, 0);
        enum asn1c_fitsfloat_e fits;
        switch(range->narrowing) {
        case NARROW_FLOAT32:
            fits = RL_FITS_FLOAT32;
            break;
        case NARROW_DOUBLE64:
            fits = RL_FITS_DOUBLE64;
            break;
        default:
            fits = RL_NOTFIT;
            break;
        }
        asn1constraint_range_free(range);
        return fits;
    } else {
        return 0;
    }
}

/*
 * A defined type which names a class field (Top ::= CL.&id (1..5)) is made
 * from the field's type and its own constraints together (X.681 14.3,
 * X.680 50.1). When the field's type is written in the class (not the name of
 * a type, whose C type it then has), this is the first definition of the C
 * type: the storage is chosen by its constraints, and whatever names it has
 * that storage and uses its descriptor's specifics. Returns that defined type
 * when expr is or names it, else NULL.
 */
asn1p_expr_t *
asn1c_class_field_type(arg_t *arg, asn1p_expr_t *expr) {
    asn1p_expr_t *own = NULL; /* the defined type which names a class field */
    int depth;
    for(depth = 0; expr && depth < 1000; depth++) {
        const asn1p_ref_t *ref = expr->reference;
        if(expr->meta_type != AMT_TYPEREF || expr->expr_type != A1TC_REFERENCE
           || !ref || !ref->comp_count)
            return NULL;
        if(ref->components[ref->comp_count - 1].name[0] == '&') {
            asn1p_expr_t *field;
            if(!own) {
                if(expr->parent_expr) return NULL; /* a member */
                own = expr;
            }
            field = WITH_MODULE_NAMESPACE(
                expr->module, expr_ns,
                asn1f_class_access_ex(arg->asn, expr->module, expr_ns, expr,
                                      expr->rhs_pspecs, ref));
            if(!field) return NULL;
            if(field->meta_type != AMT_TYPEREF
               || field->expr_type != A1TC_REFERENCE)
                return own; /* the type is written in the class */
            expr = field;
            continue;
        }
        /* the class field has the name of a type: its C type */
        if(own) return NULL;
        expr = WITH_MODULE_NAMESPACE(
            expr->module, expr_ns,
            asn1f_lookup_symbol_ex(arg->asn, expr_ns, expr, ref));
    }
    return NULL;
}

/*
 * Which C storage the REAL has: the C type, the specifics of the descriptor
 * and the code that reads and writes the value all follow the FIRST definition
 * of the REAL, the one that is no reference: a type that names a REAL type
 * has the C type of that type, also if its own constraints narrow the values
 * to what a float holds (N ::= Base (WITH COMPONENTS {...}) is a double when
 * Base ::= REAL), and a type that names a float one stays a float.
 * RL_FITS_FLOAT32: a float, RL_FITS_DOUBLE64: a double, RL_NOTFIT: a double,
 * or REAL_t with -fwide-types. Zero: no REAL.
 */
enum asn1c_fitsfloat_e
asn1c_REAL_storage(arg_t *arg, asn1p_expr_t *expr) {
    asn1p_expr_t *own = asn1c_class_field_type(arg, expr);
    if(own) return REAL_constraint_width(arg, own);
    asn1p_expr_t *terminal =
        asn1f_find_terminal_type_ex(arg->asn, arg->ns, expr);
    if(terminal && terminal->expr_type == ASN_BASIC_REAL)
        return REAL_constraint_width(arg, terminal);
    return REAL_constraint_width(arg, expr);
}

/* Only while emitting one constant list. Index 1 if all fit int32_t. */
const asn1p_expr_t *asn1c_checked_constants[2];

/*
 * X.680 51.4: whether an extension addition of an extensible constraint
 * lists a negative value, which an asn_uint_t can not hold. Not if some
 * listed value does not fit asn_int_t either.
 */
static int
asn1c_lists_negative_addition(asn1p_expr_t *expr,
                              const asn1p_constraint_t *constraints) {
	asn1cnst_range_t *range;
	int negative;

	/* Without CPR_* flags the range holds the additions too */
	range = asn1constraint_compute_constraint_range(expr->Identifier,
		expr->expr_type, constraints, ACT_EL_RANGE, 0, 0, CPR_noflags);
	if(!range) return 0;
	negative = !range->incompatible && !range->empty_constraint
		&& (range->left.type == ARE_MIN
		    || (range->left.type == ARE_VALUE && range->left.value < 0))
		&& (range->right.type != ARE_VALUE
		    || range->right.value <= (asn1c_integer_t)INT64_MAX);
	asn1constraint_range_free(range);
	return negative;
}

/*
 * Check whether the specified INTEGER or ENUMERATED type can be represented
 * using the generic 'long' or 'unsigned long' type.
 */
enum asn1c_fitslong_e
asn1c_type_fits_long(arg_t *arg, asn1p_expr_t *expr) {
	asn1cnst_range_t *range = 0;
	asn1cnst_edge_t left;
	asn1cnst_edge_t right;
	asn1p_expr_t *v;
	asn1p_expr_t *own;
	asn1p_constraint_t *constraints;
	int extensible;

/*
 * Since we don't know the sizeof(long) on the possible target platform
 * which will be compiling the code generated by asn1c, let's play it
 * simple: long's range is equal to or greater than int32_t.
 * NOTE: the most negative integer cannot be written in C, as the C99
 * standard will give it an unsigned type.
 * It is defined here as a constant expression.
 */
#define	RIGHTMAX	2147483647	/* of 32-bit integer type */
#define	LEFTMIN		(-RIGHTMAX-1)	/* of 32-bit integer type */

	/* Descend to the terminal type */
    own = asn1c_class_field_type(arg, expr);
    expr = WITH_MODULE_NAMESPACE(
        expr->module, expr_ns,
        asn1f_find_terminal_type_ex(arg->asn, expr_ns, expr));
    if(expr == 0) return FL_NOTFIT;

	/* The "fits into long" operation is relevant only for integer types */
	switch(expr->expr_type) {
	case ASN_BASIC_INTEGER:
	case ASN_BASIC_ENUMERATED:
		break;
	default:
		return FL_NOTFIT;
	}

	/*
	 * First, evaluate the range of explicitly given identifiers.
	 * Compare after namespace resolution. Constraints and wide-type
	 * flags below are still evaluated on each call.
	 */
	if(expr == asn1c_checked_constants[0]) return FL_NOTFIT;
	if(expr != asn1c_checked_constants[1])
	TQ_FOR(v, &(expr->members), next) {
		if(v->expr_type != A1TC_UNIVERVAL)
			continue;
		if(v->value->value.v_integer < LEFTMIN
		|| v->value->value.v_integer > RIGHTMAX)
			return FL_NOTFIT;
	}

	constraints = own && own->combined_constraints
		? own->combined_constraints : expr->combined_constraints;
	if(!constraints)
		return (arg->flags & A1C_USE_WIDE_TYPES)
			? FL_NOTFIT : FL_PRESUMED;

	/*
	 * Second, if -fbless-SIZE is given, the (SIZE()) constraint may be
	 * applied (non-standard! but we can deal with this) to the type.
	 * Check the range.
	 */
	range = asn1constraint_compute_constraint_range(expr->Identifier,
		expr->expr_type,
		constraints, ACT_CT_SIZE, 0, 0,
		CPR_simulate_fbless_SIZE);
	if(range) {
		if(!range->incompatible) {
			right = range->right;
			/* Use 4 instead of sizeof(long) is justified! */
			if(right.type == ARE_VALUE && right.value <= 4)
				return FL_FITS_SIGNED;
		}
		asn1constraint_range_free(range);
	}

	/*
	 * Third, pull up the PER visible range of the INTEGER.
	 */
	range = asn1constraint_compute_PER_range(expr->Identifier, expr->expr_type,
		constraints, ACT_EL_RANGE, 0, 0, 0);

	if(!range
	/* Commenting out
    || range->extensible
     * because this may or may not indicate wide type.
     */
    || (range->extensible && (arg->flags & A1C_USE_WIDE_TYPES))
	|| range->empty_constraint
	|| range->incompatible
	|| range->not_PER_visible
	) {
		asn1constraint_range_free(range);
		return (arg->flags & A1C_USE_WIDE_TYPES)
			? FL_NOTFIT : FL_PRESUMED;
	}

	left = range->left;
	right = range->right;
	extensible = range->extensible;
	asn1constraint_range_free(range);

	/* A root of non-negative numbers beside a negative addition */
	if(extensible && left.type == ARE_VALUE && left.value >= 0
	   && (right.type == ARE_MAX || right.value > RIGHTMAX)
	   && asn1c_lists_negative_addition(expr, constraints))
		return right.type == ARE_MAX ? FL_PRESUMED : FL_FITS_SIGNED;

	/* Special case for unsigned */
    if(!(arg->flags & A1C_USE_WIDE_TYPES) && left.type == ARE_VALUE
       && left.value >= 0 && left.value <= 2147483647
       && right.type == ARE_MAX) {
        return FL_FITS_UNSIGN;
    }

    if(left.type == ARE_VALUE
		&& left.value >= 0
	&& right.type == ARE_VALUE
		&& right.value > 2147483647
		&& right.value <= (asn1c_integer_t)(4294967295UL))
		return FL_FITS_UNSIGN;
		

	/* If some fixed value is outside of target range, not fit */
	if(left.type == ARE_VALUE
			&& (left.value < LEFTMIN || left.value > RIGHTMAX))
		return FL_NOTFIT;

	if(right.type == ARE_VALUE
			&& (right.value > RIGHTMAX || right.value < LEFTMIN))
		return FL_NOTFIT;

	/* If the range is open, fits only unless -fwide-types is given */
	if(left.type != ARE_VALUE || right.type != ARE_VALUE) {
		return (arg->flags & A1C_USE_WIDE_TYPES)
			? FL_NOTFIT : FL_PRESUMED;
	}

	return FL_FITS_SIGNED;
}

/* A [[ ]] group: flagged, or (before the compiler names and flags it) the
 * unnamed OPTIONAL SEQUENCE component of a SEQUENCE or SET. */
static int
at_is_group(const asn1p_expr_t *e) {
    return e->expr_type == ASN_CONSTR_SEQUENCE
           && ((e->marker.flags & EM_EXTENSION_GROUP)
               || (e->meta_type == AMT_TYPE && (e->marker.flags & EM_OPTIONAL)
                   && e->Identifier == NULL && e->parent_expr
                   && (e->parent_expr->expr_type == ASN_CONSTR_SEQUENCE
                       || e->parent_expr->expr_type == ASN_CONSTR_SET)));
}

static int
at_find_first_identifier(const asn1p_expr_t *e, const char *name, size_t len) {
    const asn1p_expr_t *m;
    TQ_FOR(m, &(e->members), next) {
        if(m->Identifier && strlen(m->Identifier) == len
           && strncmp(m->Identifier, name, len) == 0)
            return 1;
        if(at_is_group(m) && at_find_first_identifier(m, name, len))
            return 1;
    }
    return 0;
}

int
asn1c_at_is_group(const asn1p_expr_t *e) {
    return at_is_group(e);
}

static int
at_is_level_kind(const asn1p_expr_t *e) {
    return e->expr_type == ASN_CONSTR_SEQUENCE || e->expr_type == ASN_CONSTR_SET
           || e->expr_type == ASN_CONSTR_SET_OF
           || e->expr_type == ASN_CONSTR_SEQUENCE_OF
           || e->expr_type == ASN_CONSTR_CHOICE;
}

static int
at_is_list(const asn1p_expr_t *e) {
    return e->expr_type == ASN_CONSTR_SET_OF
           || e->expr_type == ASN_CONSTR_SEQUENCE_OF;
}

/*
 * X.682 10.10: the type whose component the AtNotation "at" of the open type
 * member names. a) "@x": the outermost textually enclosing set, sequence or
 * choice type. b) "@." and k more dots: k levels (set, set-of, sequence,
 * sequence-of, choice) up from the innermost set or sequence type. A [[ ]]
 * group is no level (X.680 25.14: it is part of its SEQUENCE or SET), and
 * a named type used in another type is its own outermost type (every type
 * assignment is textually separate: parent_expr ends at the assignment).
 * The string form is "@x", "@.x", "@..x" ... (asn1p_lex_wrap.c).
 */
int
asn1c_at_resolve(const asn1p_expr_t *om, const char *at, asn1c_at_res_t *r,
                 char *msg, size_t msg_size) {
    asn1p_expr_t *anc[ASN1C_AT_MAXLINKS + 2];
    asn1p_expr_t *lev[ASN1C_AT_MAXLINKS + 2];
    size_t nanc = 0, nlev = 0, i, i0 = 0, ti = 0, first = 0;
    asn1p_expr_t *p, *target = NULL;
    const char *name;
    size_t len, dots = 0, k;
    int rel;

    memset(r, 0, sizeof(*r));
    if(!om || !at || at[0] != '@' || !om->parent_expr) return 0;
    rel = (at[1] == '.');
    name = at + 1;
    if(rel) {
        while(*name == '.') { name++; dots++; }
        k = dots - 1;   /* "@." is the innermost set or sequence */
    } else {
        k = 0;
    }
    len = strcspn(name, ".");
    if(len == 0) return 0;

    for(p = (asn1p_expr_t *)om->parent_expr; p && nanc < ASN1C_AT_MAXLINKS + 1;
        p = p->parent_expr)
        anc[nanc++] = p;
    if(p) {
        snprintf(msg, msg_size, "the component relation constraint is nested "
                 "in more than %d types", ASN1C_AT_MAXLINKS);
        return -1;
    }
    if(at_is_list(anc[0])) first = 1;
    /* the levels, from the innermost set or sequence */
    for(i = 0; i < nanc; i++) {
        if(at_is_group(anc[i])) continue;
        if(anc[i]->expr_type == ASN_CONSTR_SEQUENCE
           || anc[i]->expr_type == ASN_CONSTR_SET) {
            i0 = i;
            break;
        }
    }
    if(i == nanc) {
        snprintf(msg, msg_size, "the component relation constraint is not "
                 "inside a SET or SEQUENCE type (X.682 10.10)");
        return -1;
    }
    for(i = i0; i < nanc; i++) {
        if(at_is_group(anc[i]) || !at_is_level_kind(anc[i])) continue;
        lev[nlev++] = anc[i];
    }
    if(rel) {
        if(k >= nlev) {
            snprintf(msg, msg_size,
                     "\"%s\" moves up %zu level(s) but only %zu construction(s) "
                     "(SET, SET OF, SEQUENCE, SEQUENCE OF, CHOICE) contain the "
                     "innermost SET or SEQUENCE type (X.682 10.10 b))",
                     at, k, nlev - 1);
            return -1;
        }
        target = lev[k];
        if(at_is_list(target)) {
            snprintf(msg, msg_size,
                     "\"%s\" reaches a %s, which has no components "
                     "(X.682 10.8, 10.9, 10.10 b))", at,
                     target->expr_type == ASN_CONSTR_SET_OF ? "SET OF"
                                                            : "SEQUENCE OF");
            return -1;
        }
    } else {
        for(i = 0; i < nlev; i++)
            if(!at_is_list(lev[i])) target = lev[i];
        /* X.682 10.9: the identifier is a component of that type; an older
         * reading took it in the holder: keep it, with a warning */
        if(target && !at_find_first_identifier(target, name, len)
           && at_find_first_identifier(lev[0], name, len)) {
            snprintf(msg, msg_size,
                     "\"@%.*s\": \"%.*s\" is not a component of the outermost "
                     "type %s (X.682 10.9, 10.10 a)); taken as \"@.%s\"",
                     (int)len, name, (int)len, name,
                     target->Identifier ? target->Identifier : "?", name);
            target = lev[0];
            r->lenient = 1;
        }
    }
    if(!target || !at_find_first_identifier(target, name, len)) {
        snprintf(msg, msg_size,
                 "Can not find \"%.*s\": it is not a component of the type %s "
                 "that \"%s\" names (X.682 10.9, 10.10)", (int)len, name,
                 target && target->Identifier ? target->Identifier : "?", at);
        return -1;
    }
    for(ti = 0; ti < nanc && anc[ti] != target; ti++) continue;
    /* X.682 10.14: if the referencing component is in a CHOICE at any depth,
     * a referenced component cannot be in a different alternative of that
     * CHOICE. Walk the path "a.b.id" down the types that hold the open type:
     * in a CHOICE it must name the alternative that holds it ("@a.id" stays
     * in one alternative); in a SEQUENCE or SET it may name any component,
     * and once it leaves the types that hold the open type there is no
     * CHOICE to check. */
    {
        const char *pp = name;
        size_t k = ti;
        while(1) {
            size_t l = strcspn(pp, ".");
            const asn1p_expr_t *nx = k > 0 ? anc[k - 1] : NULL;
            int holds;
            while(nx && at_is_group(nx) && k > 1) {
                /* a [[ ]] group is part of its SEQUENCE or SET */
                nx = anc[k - 2];
                k--;
            }
            holds = nx && nx->Identifier && strlen(nx->Identifier) == l
                    && strncmp(nx->Identifier, pp, l) == 0;
            if(anc[k]->expr_type == ASN_CONSTR_CHOICE && !holds) {
                snprintf(msg, msg_size,
                         "\"%s\" names the alternative \"%.*s\" of the CHOICE "
                         "%s, which is a different alternative than the one "
                         "that holds the open type (X.682 10.14)", at,
                         (int)l, pp,
                         anc[k]->Identifier ? anc[k]->Identifier : "?");
                return -1;
            }
            if(!holds || pp[l] != '.') break;
            pp += l + 1;
            k--;
        }
    }
    /* a component of the [[ ]] group that holds the open type: no hop */
    if(first < nanc && ti == first + 1 && at_is_group(anc[first])
       && at_find_first_identifier(anc[first], name, len)) {
        target = anc[first];
        ti = first;
    }
    for(i = 0; i < ti; i++) r->links[r->nlinks++] = anc[i];
    r->target = target;
    r->first = first;
    r->id = name;
    r->idlen = len;
    return r->lenient ? 1 : 0;
}

const char *
asn1c_value_name_tail(const char *value, const asn1p_expr_t *type,
		      unsigned flags) {
	if(strcmp(value, "t") == 0) return "_";
	/* X_constraint is a function only of a constrained type */
	if(strcmp(value, "constraint") == 0 && type->combined_constraints
	   && !(flags & A1C_NO_CONSTRAINTS))
		return "_";
	return "";
}

/*
 * The components of a type written in an object were never numbered (they
 * all have index 0), so two of them in one file could name their helpers
 * alike. The first keeps the number 0, a later one gets a number that no
 * type has. Numbered types keep their numbers.
 */
struct static_name {
	const void *unit;	/* the output file */
	unsigned long serial;	/* of the expression */
	char *kind;
	int k;
	int index;
};

int
asn1c_static_index(const arg_t *arg, const asn1p_expr_t *expr,
		   const char *kind, int k) {
	static struct static_name *list;
	static size_t count, size;
	static int next_index = 2000000;
	int taken = 0;
	size_t i;

	if(expr->_type_unique_index) return expr->_type_unique_index;

	for(i = 0; i < count; i++) {
		const struct static_name *o = &list[i];
		if(o->unit != arg->target || o->k != k
		   || strcmp(o->kind, kind))
			continue;
		if(o->serial == expr->serial) return o->index;
		if(o->index == 0) taken = 1;
	}
	if(count == size) {
		size_t ns = size ? size * 2 : 16;
		struct static_name *nl = realloc(list, ns * sizeof(*nl));
		if(!nl) return 0;
		list = nl;
		size = ns;
	}
	list[count].kind = strdup(kind);
	if(!list[count].kind) return 0;
	list[count].unit = arg->target;
	list[count].serial = expr->serial;
	list[count].k = k;
	list[count].index = taken ? next_index++ : 0;
	return list[count++].index;
}

const char *
asn1c_relation_at(const asn1p_constraint_t *crc, size_t k) {
    const asn1p_constraint_t *list, *e;

    if(!crc || crc->type != ACT_CA_CRC || crc->el_count != 2) return NULL;
    list = crc->elements[1];
    if(list->type == ACT_CA_CSV) {
        if(k >= list->el_count) return NULL;
        e = list->elements[k];
    } else {
        if(k) return NULL;
        e = list;
    }
    if(e->type != ACT_EL_VALUE || !e->value || e->value->type != ATV_REFERENCED
       || e->value->value.reference->comp_count != 1
       || e->value->value.reference->components[0].name[0] != '@')
        return NULL;
    return e->value->value.reference->components[0].name;
}

size_t
asn1c_relation_keys(const asn1p_constraint_t *crc) {
    size_t n = 0;

    while(asn1c_relation_at(crc, n)) n++;
    /* all of them, or none */
    if(n && crc->elements[1]->type == ACT_CA_CSV
       && n != crc->elements[1]->el_count)
        return 0;
    return n;
}
