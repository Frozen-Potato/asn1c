#include "asn1fix_internal.h"
#include "asn1fix_objfield.h"

enum ftt_what {
    FTT_CHECK,  /* Type dereference with cycle diagnostics */
    FTT_CLASS,  /* Follow class aliases without changing PDU selection */
	FTT_TYPE,	/* Find the type of the given expression */
	FTT_VALUE,	/* Find the value of the given expression */
	FTT_CONSTR_TYPE /* Find the type of the given expression having constraint */ 
};

static asn1p_expr_t *asn1f_find_terminal_thing(arg_t *arg, asn1p_expr_t *expr, enum ftt_what);
static int asn1f_compatible_with_exports(arg_t *arg, asn1p_module_t *mod, const char *name);

static int
exports_name(const asn1p_module_t *mod, const char *name, size_t len) {
	asn1p_xports_t *exports = TQ_FIRST(&(mod->exports));
	asn1p_expr_t *item;

	/* No EXPORTS section or EXPORTS ALL; */
	if(exports == NULL) return 1;

	TQ_FOR(item, &(exports->xp_members), next) {
		if(strlen(item->Identifier) == len
		   && !memcmp(item->Identifier, name, len))
			return 1;
	}
	return 0;
}

int
asn1f_body_name_unexported(asn1p_t *asn, const char *text) {
	const char *dot = strchr(text, '.');
	asn1p_module_t *mod;
	size_t len = 0;

	if(!dot) return 0;
	while(isalnum((unsigned char)dot[1 + len]) || dot[1 + len] == '-') len++;
	TQ_FOR(mod, &(asn->modules), mod_next) {
		if(strlen(mod->ModuleName) == (size_t)(dot - text)
		   && !memcmp(mod->ModuleName, text, dot - text))
			return !exports_name(mod, dot + 1, len);
	}
	return 0;
}


/*
 * Lookup a child by its name.
 */
asn1p_expr_t *
asn1f_lookup_child(asn1p_expr_t *tc, const char *name) {
	asn1p_expr_t *child_tc;

	TQ_FOR(child_tc, &(tc->members), next) {
		if(child_tc->Identifier
		&& strcmp(child_tc->Identifier, name) == 0) {
			return child_tc;
		}
	}

	errno = ESRCH;
	return NULL;
}

asn1p_expr_t *
asn1f_lookup_in_module(asn1p_module_t *mod, const char *name) {
    asn1p_expr_t *expr = genhash_get(mod->members_hash, name);
    if(!expr) {
        asn1p_expr_t *memb;
        TQ_FOR(memb, &mod->members, next) {
            if(memb->expr_type == ASN_BASIC_ENUMERATED) {
                asn1p_expr_t *v = asn1f_lookup_child(memb, name);
                if(v) return v;
            }
        }
    }

    return expr;
}

/*
 * X.680 14.4: a module uses the name of an assignment only where it assigns
 * or imports it. Published modules leave names out of their IMPORTS, so such
 * a name is still taken from a module named there for other symbols. One
 * such module: warned of. Several: the order of the clauses would choose the
 * meaning, refused. An identifier of a NamedNumberList, Enumeration or
 * NamedBitList (13.18) where the type of that list governs is resolved by
 * the governor and does not come here.
 */
struct unimported {
	asn1p_module_t *mod;		/* Where the name is written */
	char *name;
	int lineno;
	int written;			/* On that line of the module's file */
	struct unimported *next;
};
static struct unimported *g_unimported;

void
asn1f_forget_unimported(void) {
	while(g_unimported) {
		struct unimported *u = g_unimported;
		g_unimported = u->next;
		free(u->name);
		free(u);
	}
}

/* The next character of the file, with one of look-ahead */
struct text {
	FILE *f;
	int next;
};

static int
text_get(struct text *t) {
	int c = t->next;
	t->next = getc(t->f);
	return c;
}

/*
 * Is (name) written at this place of the file, outside comments (X.680 12.6)
 * and strings? A name in the text of a parameterized definition is looked up
 * where the instance is made, with the lines of that place: it is not there.
 * The line of a reference may be the one after it (so the last line with text
 * before is read too), or the first one of a braced block which holds it (so
 * that block is read). A file may hold several modules: only the text of
 * (module) counts.
 */
static int
written_at(const char *file, const char *module, int lineno,
		const char *name) {
	/* Longer words are none of those looked for */
	size_t size = strlen(name) + strlen(module) + sizeof("DEFINITIONS") + 1;
	char *word = malloc(size);
	size_t at = 0;			/* Length of the word read */
	int inside = 0, mine = 0, headed = 0, macro = 0;
	int line = 1, depth = 0;
	int dashes = 0, comments = 0, quote = 0;
	int text = 0, has = 0;		/* Of this line */
	int before = 0, found = 0;
	struct text t;

	if(!word || !file || lineno < 1 || !(t.f = fopen(file, "rb"))) {
		free(word);
		return 0;
	}
	t.next = getc(t.f);
	while(!found) {
		int c = text_get(&t);
		int code = !dashes && !comments && !quote;
		int in_word = code && c != EOF && (isalnum(c)
			|| (c == '-' && t.next != '-'));

		if(in_word) {
			if(at < size - 1) word[at] = c;
			at++;
			text = 1;
			continue;
		}
		if(at) {
			word[at < size ? at : size - 1] = '\0';
			at = 0;
			if(!inside) {
				/* "Name { ... } DEFINITIONS" */
				if(!strcmp(word, "DEFINITIONS")) {
					inside = 1;
					text = has = before = 0;
				} else if(!headed && !depth) {
					headed = 1;
					mine = !strcmp(word, module);
				}
			} else if(!strcmp(word, "MACRO")) {
				macro = 1;	/* It has an END of its own */
			} else if(!strcmp(word, "END")) {
				if(!macro) inside = headed = 0;
				macro = 0;
			} else if(mine && !strcmp(word, name)) {
				has = 1;
			}
		}

		if(c == '\n' || c == EOF) {
			if(line >= lineno) {
				found = has || (line == lineno && before);
				if(depth <= 0 || c == EOF) break;
			} else if(text) {
				before = has;
			}
			if(c == EOF) break;
			line++;
			dashes = text = has = 0;
		} else if(quote) {
			if(c == quote) quote = 0;
		} else if(dashes) {
			if(c == '-' && t.next == '-') {
				text_get(&t);
				dashes = 0;
			}
		} else if(c == '/' && t.next == '*') {
			text_get(&t);
			comments++;
		} else if(comments) {
			if(c == '*' && t.next == '/') {
				text_get(&t);
				comments--;
			}
		} else if(c == '-' && t.next == '-') {
			text_get(&t);
			dashes = 1;
		} else {
			if(c == '"' || c == '\'') quote = c;
			/* the braces of a module header, or of the block */
			if((!inside || line >= lineno) && c == '{') depth++;
			if((!inside || line >= lineno) && c == '}') depth--;
			if(!isspace(c)) text = 1;
		}
	}
	fclose(t.f);
	free(word);
	return found;
}

static void
note_unimported(asn1p_module_t *mod, const char *name, int lineno) {
	struct unimported *u;

	for(u = g_unimported; u; u = u->next)
		if(u->mod == mod && !strcmp(u->name, name)
		   && (u->written || u->lineno == lineno))
			return;
	u = calloc(1, sizeof(*u));
	if(!u || !(u->name = strdup(name))) {
		free(u);
		return;
	}
	u->mod = mod;
	u->lineno = lineno;
	u->written = written_at(mod->source_file_name,
		asn1p_module_written_name(mod), lineno, name);
	u->next = g_unimported;
	g_unimported = u;
}

static int
imports_list_has(const asn1p_module_t *mod, const char *name) {
	asn1p_xports_t *xp;
	asn1p_expr_t *tc;

	TQ_FOR(xp, &(mod->imports), xp_next) {
		TQ_FOR(tc, &(xp->xp_members), next) {
			if(!strcmp(name, tc->Identifier)) return 1;
		}
	}
	return 0;
}

/* One message for each name and module; -1 if one is refused */
int
asn1f_report_unimported(arg_t *arg) {
	struct unimported *u;
	asn1p_module_t *saved = arg->mod;
	int ret = 0;

	for(u = g_unimported; u; u = u->next) {
		asn1p_module_t **source = NULL;
		size_t count = 0, size = 0, i, length = 0;
		asn1p_xports_t *xp;
		char *list;

		if(!u->written)
			continue;
		TQ_FOR(xp, &(u->mod->imports), xp_next) {
			asn1p_module_t *from;
			arg->mod = u->mod;
			from = asn1f_lookup_module(arg, xp->fromModuleName,
					xp->identifier.oid);
			if(!from || !genhash_get(from->members_hash, u->name)
			   || !exports_name(from, u->name, strlen(u->name)))
				continue;
			for(i = 0; i < count && source[i] != from; i++);
			if(i < count) continue;
			if(count == size) {
				asn1p_module_t **more;
				size = size ? 2 * size : 4;
				more = realloc(source, size * sizeof(source[0]));
				if(!more) break;
				source = more;
			}
			source[count++] = from;
			length += strlen(from->ModuleName) + 5;
		}
		if(!count || !(list = malloc(length + 1))) {
			free(source);
			continue;
		}
		list[0] = '\0';
		/* In the order of the names, not of the IMPORTS clauses */
		for(i = 0; i < count; i++) {
			size_t j, first = i;
			asn1p_module_t *m;
			for(j = i + 1; j < count; j++)
				if(strcmp(source[j]->ModuleName,
					  source[first]->ModuleName) < 0)
					first = j;
			m = source[first];
			source[first] = source[i];
			source[i] = m;
			if(i) strcat(list, i + 1 < count ? ", " : " and ");
			strcat(list, m->ModuleName);
		}
		arg->mod = u->mod;
		if(count > 1) {
			FATAL("\"%s\", used in module %s at line %d, is neither "
				"assigned nor imported there (X.680 14.4), and "
				"modules %s each assign it: import it from one "
				"of them", u->name, u->mod->ModuleName,
				u->lineno, list);
			ret = -1;
		} else {
			WARNING("\"%s\", used in module %s at line %d, is neither "
				"assigned nor imported there (X.680 14.4): it is "
				"taken from module %s. Add it to IMPORTS",
				u->name, u->mod->ModuleName, u->lineno, list);
		}
		free(list);
		free(source);
	}
	arg->mod = saved;
	asn1f_forget_unimported();
	return ret;
}

asn1p_module_t *
asn1f_lookup_in_imports(arg_t *arg, asn1p_module_t *mod, const char *name) {
	asn1p_xports_t *xp;

	/*
	 * Search in which exactly module this name is defined: the symbol
	 * list of a FROM clause decides (X.680 13.16, 13.20).
	 */
	TQ_FOR(xp, &(mod->imports), xp_next) {
		asn1p_expr_t *tc = (asn1p_expr_t *)0;

		TQ_FOR(tc, &(xp->xp_members), next) {
			if(strcmp(name, tc->Identifier) == 0)
				break;
		}
		if(tc) break;
	}
	if(xp) {
		/* A symbol of two FROM clauses is for external references only */
		asn1p_xports_t *xp2 = xp;
		while((xp2 = TQ_NEXT(xp2, xp_next))) {
			asn1p_expr_t *tc2;
			TQ_FOR(tc2, &(xp2->xp_members), next) {
				if(strcmp(name, tc2->Identifier) == 0
				&& strcmp(xp2->fromModuleName, xp->fromModuleName)) {
					if(!(arg->expr->_mark & TM_BROKEN)) {
						arg->expr->_mark |= TM_BROKEN;
						FATAL("Symbol \"%s\" is imported from "
							"both %s and %s; the reference at line %d "
							"must name the module (X.680 13.20)",
							name, xp->fromModuleName,
							xp2->fromModuleName,
							arg->expr->_lineno);
					}
					errno = EPERM;
					return NULL;
				}
			}
		}
	}
	if(xp == NULL) {
		/*
		 * The identifiers of an imported ENUMERATED are imported with
		 * it (X.680 13.18): search the imported modules for one.
		 */
		TQ_FOR(xp, &(mod->imports), xp_next) {
			asn1p_module_t *fromModule =
				asn1f_lookup_module(arg, xp->fromModuleName, NULL);
			if(fromModule && asn1f_lookup_in_module(fromModule, name))
				break;
		}
	}
	if(xp == NULL) {
		errno = ESRCH;
		return NULL;
	}

	/*
	 * Okay, right now we have a module name and, hopefully, an OID.
	 * Search the arg->asn for the specified module.
	 */
	mod = asn1f_lookup_module(arg, xp->fromModuleName, xp->identifier.oid);
	if(mod == NULL) {
		/* Conditional debug */
		if(!(arg->expr->_mark & TM_BROKEN)) {
			arg->expr->_mark |= TM_BROKEN;
			FATAL("Cannot find external module \"%s\" "
				"mentioned for "
				"\"%s\" at line %d. "
				"Obtain this module and instruct compiler to process it too.",
				xp->fromModuleName, name, arg->expr->_lineno);
		}
		/* ENOENT/ETOOMANYREFS */
		return NULL;
	}

	/*
	 * Check that the EXPORTS section of this module contains
	 * the symbol we care about, or it is EXPORTS ALL.
	 */
	if(asn1f_compatible_with_exports(arg, mod, name)) {
		errno = EPERM;
		return NULL;
	}

	return mod;
}

asn1p_module_t *
asn1f_lookup_module(arg_t *arg, const char *module_name, const asn1p_oid_t *oid) {
	asn1p_module_t *mod;

	assert(module_name);

	/*
	 * If OID is given, the module_name is unused.
	 * If OID is not given, the module_name may mean
	 * either the real module's name, or the symbol which is the
	 * result of renaming. Check this first.
	 */
	if(oid == 0) {
		asn1p_xports_t *xp;
		/*
		 * Check inside the IMPORTS section for possible renaming.
		 * Renaming practically means that a module_name is mentioned
		 * somewhere in the IMPORTS section AND OID is given.
		 */
		TQ_FOR(xp, &(arg->mod->imports), xp_next) {
			if(strcmp(module_name, xp->fromModuleName))
				continue;
			if(oid) {
				FATAL("Ambiguous reference: "
					"%s "
					"matches several modules",
					module_name);
				errno = ETOOMANYREFS;
				return NULL;
			}
			/*
			 * Yes, there is a renaming.
			 * Make lookup use OID instead.
			 */
			oid = xp->identifier.oid;
		}
	}

	/* A module's own name means itself, though another one has it too */
	if(!oid && arg->mod && arg->mod->OutputName
	   && !strcmp(module_name, asn1p_module_written_name(arg->mod)))
		return arg->mod;

	/*
	 * Perform lookup using OID or module_name.
	 */
	TQ_FOR(mod, &(arg->asn->modules), mod_next) {
		if(oid) {
			if(mod->module_oid) {
				if(asn1p_oid_compare(oid,
					mod->module_oid)) {
					continue;
				} else {
					/* Match! Even if name doesn't. */
					return mod;
				}
			} else {
				/* Not match, even if name is the same. */
				continue;
			}
		}
	
		/* (its name in generated code: see asn1p_ref_t.via_module) */
		if(strcmp(module_name, mod->ModuleName) == 0
		   || strcmp(module_name, asn1p_module_written_name(mod)) == 0
		   || (mod->OutputName
		       && strcmp(module_name, mod->OutputName) == 0))
			return mod;
	}

	DEBUG("\tModule \"%s\" not found", module_name);

	errno = ENOENT;
	return NULL;
}

/*
 * Is "name.symbol", written in the module of arg, the symbol of either of two
 * modules?  Both have that name, and no IMPORTS gives it with an OID.
 */
static int
ambiguous_external(arg_t *arg, const char *name, const char *symbol) {
	asn1p_module_t *mod;
	asn1p_xports_t *xp;
	int found = 0;

	if(!strcmp(name, asn1p_module_written_name(arg->mod))) return 0;
	TQ_FOR(xp, &(arg->mod->imports), xp_next) {
		if(xp->identifier.oid && !strcmp(name, xp->fromModuleName))
			return 0;
	}
	TQ_FOR(mod, &(arg->asn->modules), mod_next) {
		asn1p_expr_t *e;
		if(!mod->OutputName
		   || strcmp(name, asn1p_module_written_name(mod)))
			continue;
		TQ_FOR(e, &(mod->members), next) {
			if(!strcmp(e->Identifier, symbol)) {
				found++;
				break;
			}
		}
	}
	return found > 1;
}

static asn1p_expr_t *
asn1f_lookup_symbol_impl(arg_t *arg, asn1p_expr_t *rhs_pspecs, const asn1p_ref_t *ref, int recursion_depth) {
    asn1_namespace_t *initial_namespace = arg->ns;
	asn1p_ref_t tmp_ref;
	asn1p_module_t *imports_from;
	char *modulename;
	char *identifier;

    if(ref->module && arg->mod != ref->module) {
        return WITH_MODULE(
            ref->module,
            asn1f_lookup_symbol_impl(arg, rhs_pspecs, ref, recursion_depth));
    }

	/*
	 * First of all, a reference to a symbol may be specified
	 * using several possible forms:
	 * a) simple identifier
	 *	v INTEGER ::= value
	 * b) external reference
	 * 	v INTEGER ::= Module1.value
	 * c) class-related stuff (the most complex stuff)
	 * 	v ::= <[A-Z][A-Z0-9a-z-]*>.&<[A-Z0-9a-z-]+>.
	 * All other forms are not implemented at this moment.
	 */

	DEBUG("Lookup (%s) in %s for line %d",
		asn1f_printable_reference(ref),
		asn1_namespace_string(initial_namespace),
		ref->_lineno);

	if(recursion_depth++ > 30 /* Arbitrary constant */) {
        FATAL(
            "Excessive circular referencing detected in namespace %s for %s at "
            "line %d",
            asn1_namespace_string(initial_namespace),
            asn1f_printable_reference(ref), ref->_lineno);
        errno = ETOOMANYREFS;
		return NULL;
	}

	if(asn1f_is_object_field_value(ref))
		return asn1f_object_field_value(arg, rhs_pspecs
			&& !(rhs_pspecs->_mark & TM_PSPECS_INHERITED)
			? rhs_pspecs : NULL, ref);

	if(ref->comp_count == 1) {
		/* "M.CL.&f": the class CL of module M (X.681 14.1) */
		modulename = ref->via_module;
		identifier = ref->components[0].name;
	} else if(ref->comp_count == 2
		&& ref->components[1].name[0] != '&') {
		modulename = ref->components[0].name;
		identifier = ref->components[1].name;
	} else if(ref->comp_count > 1
		&& isupper(ref->components[0].name[0])
		&& ref->components[1].name[0] == '&') {
		asn1p_expr_t *extract;
		/*
		 * This is a reference to a CLASS-related stuff.
		 * Employ a separate function for that.
		 */
		extract = asn1f_class_access(arg, rhs_pspecs, ref);
		
		return extract;
	} else {
		DEBUG("\tToo many components: %d", ref->comp_count);
		errno = EINVAL;
		return NULL;
	}

    if(modulename && !ref->via_module) {
        /*
         * The modulename is specified inside this reference.
         * To avoid recursion, reformat the reference
         * as it were local to that module.
         */
        tmp_ref = *ref;
        tmp_ref.components++; /* Hide the first element */
        tmp_ref.comp_count--;
        assert(tmp_ref.comp_count > 0);
        ref = &tmp_ref;
    }

    asn1_namespace_t *my_namespace = initial_namespace;

#define DISPOSE_OF_MY_NAMESPACE()               \
    do {                                        \
        int tmp_errno = errno;                  \
        if(my_namespace != initial_namespace) { \
            asn1_namespace_free(my_namespace);  \
            my_namespace = NULL;                \
        }                                       \
        errno = tmp_errno;                      \
    } while(0)

    /*
     * If module name is specified explicitly
     * OR the current module's IMPORTS clause contains the identifier,
     * switch namespace to that module.
     */
    if(modulename) {
        /*
         * A mark left in place: a name written in the body of a template of
         * that module, which may use what it does not export.
         */
        int body = 0;
        if(!strncmp(modulename, ASN1F_BODY_TYPE, strlen(ASN1F_BODY_TYPE))) {
            modulename += strlen(ASN1F_BODY_TYPE);
            body = 1;
        } else if(!strncmp(modulename, ASN1F_BODY_VALUE,
                           strlen(ASN1F_BODY_VALUE))) {
            modulename += strlen(ASN1F_BODY_VALUE);
            body = 1;
        }
        imports_from = asn1f_lookup_module(arg, modulename, 0);
        if(imports_from == NULL) {
            FATAL(
                "Module \"%s\" "
                "mentioned at line %d is not found",
                modulename, ref->_lineno);
            return NULL;
        }
        if(ambiguous_external(arg, modulename, identifier)) {
            FATAL("\"%s.%s\" at line %d is ambiguous: two modules are "
                  "named %s and define it; import it with the OBJECT "
                  "IDENTIFIER of one (X.680 13.10)",
                  modulename, identifier, ref->_lineno, modulename);
            errno = ETOOMANYREFS;
            return NULL;
        }

        /*
         * Check that the EXPORTS section of this module contains
         * the symbol we care about, or it is EXPORTS ALL.
         */
        if(!body
           && asn1f_compatible_with_exports(arg, imports_from, identifier)) {
            errno = EPERM;
            return NULL;
        }

        DISPOSE_OF_MY_NAMESPACE();
        my_namespace = asn1_namespace_new_from_module(imports_from, 1);
        DEBUG("Lookup (%s) in %s for line %d", asn1f_printable_reference(ref),
              asn1_namespace_string(my_namespace), ref->_lineno);
    }

    size_t namespace_switches = 0;

    /*
     * Search through all layers of the namespace.
     */
    for(ssize_t ns_item = my_namespace->elements_count - 1; ns_item >= 0;
        ns_item--) {
        struct asn1_namespace_element_s *ns_el =
            &my_namespace->elements[ns_item];

        switch(ns_el->selector) {
        case NAM_SYMBOL:
            if(modulename) {
                /*
                 * Trying to match a fully specified "Module.Symbol"
                 * against the "Symbol" parameter. Doesn't match.
                 */
                continue;
            }
            if(strcmp(ns_el->u.symbol.identifier, identifier) != 0) {
                continue;
            } else {
                DEBUG("Lookup (%s) in %s for line %d => found as parameter",
                      asn1f_printable_reference(ref),
                      asn1_namespace_string(my_namespace), ref->_lineno);
                DISPOSE_OF_MY_NAMESPACE();
                return ns_el->u.symbol.resolution;
            }
        case NAM_SPACE: {
            asn1p_expr_t *ref_tc; /* Referenced tc */
            /*
             * Do a direct symbol search in the given module.
             */
            ref_tc = asn1f_lookup_in_module(ns_el->u.space.module, identifier);
            /* An identifier of an ENUMERATED is no reference (X.680 12.3,
             * 20): it does not hide an imported object */
            if(ref_tc && !(asn1f_looking_for_object
                           && ref_tc->expr_type == A1TC_UNIVERVAL)) {
                /* "obj.&Type", not yet replaced */
                /* (the "ob.&Type" of a template is that of its instance) */
                if(!ref_tc->lhs_params
                   && asn1f_resolve_object_field_of(arg,
                        ns_el->u.space.module, ref_tc)) {
                    DISPOSE_OF_MY_NAMESPACE();
                    errno = EPERM;
                    return NULL;
                }
                /* It is acceptable that we don't use input parameters */
                if(rhs_pspecs && !ref_tc->lhs_params
                   && !(rhs_pspecs->_mark & TM_PSPECS_INHERITED)) {
                    WARNING(
                        "Parameterized type %s expected "
                        "for %s at line %d",
                        ref_tc->Identifier, asn1f_printable_reference(ref),
                        ref->_lineno);
                }
                if(!rhs_pspecs && ref_tc->lhs_params) {
                    /* one name at one line is looked up again and again */
                    static const asn1p_expr_t *told;
                    static int told_line;
                    if(!(ref_tc->_mark & TM_INSTANCE_FAILED)
                       && (told != ref_tc || told_line != ref->_lineno)) {
                        told = ref_tc;
                        told_line = ref->_lineno;
                        FATAL(
                            "Type %s expects specialization "
                            "from %s at line %d",
                            ref_tc->Identifier,
                            asn1f_printable_reference(ref), ref->_lineno);
                    }
                    errno = EPERM;
                    DISPOSE_OF_MY_NAMESPACE();
                    return NULL;
                }
                if(rhs_pspecs && ref_tc->lhs_params) {
                    /* Specialize the target */
                    ref_tc =
                        asn1f_parameterization_fork(arg, ref_tc, rhs_pspecs);
                    if(ref_tc && asn1f_resolve_object_field_of(arg,
                                    ref_tc->module, ref_tc)) {
                        errno = EPERM;
                        ref_tc = NULL;
                    }
                }

                DISPOSE_OF_MY_NAMESPACE();
                return ref_tc;
            }
        }

    /*
            if(!expr && !(arg->expr->_mark & TM_BROKEN)
               && !(imports_from->_tags & MT_STANDARD_MODULE)) {
                arg->expr->_mark |= TM_BROKEN;
                if(modulename) {
                } else {
                    FATAL(
                        "Module %s referred in IMPORTS section "
                        "for %s of module %s does not contain "
                        "the requested symbol",
                        imports_from->ModuleName,
                        asn1f_printable_reference(ref), mod->ModuleName);
                }
            }
        */

            /* Search inside the IMPORTS section of the given module */
            imports_from =
                asn1f_lookup_in_imports(arg, ns_el->u.space.module, identifier);
            if(imports_from && ref->module == ns_el->u.space.module
               && !(ref->module->_tags & MT_STANDARD_MODULE)
               && !imports_list_has(ref->module, identifier)
               && genhash_get(imports_from->members_hash, identifier))
                note_unimported(ref->module, identifier, ref->_lineno);
            if(imports_from) {

                if(namespace_switches++ > 10 /* Arbitrary constant */) {
                    FATAL(
                        "Excessive circular referencing detected in namespace "
                        "%s for %s at "
                        "line %d",
                        asn1_namespace_string(arg->ns),
                        asn1f_printable_reference(ref), ref->_lineno);
                    errno = ETOOMANYREFS;
                    DISPOSE_OF_MY_NAMESPACE();
                    return NULL;
                }

                /* Switch namespace */
                DISPOSE_OF_MY_NAMESPACE();
                my_namespace = asn1_namespace_new_from_module(imports_from, 1);
                DEBUG("Lookup (%s) in %s for line %d",
                      asn1f_printable_reference(ref),
                      asn1_namespace_string(my_namespace), ref->_lineno);
                ns_item = my_namespace->elements_count;

                continue;
            } else if(errno != ESRCH) {
                /*
                 * Return only if the name was not found.
                 * If module was not found or more serious error
                 * encountered, just return preserving the errno.
                 */
                DISPOSE_OF_MY_NAMESPACE();
                return NULL;
            }

            if(modulename) {
                FATAL(
                    "Module %s referred by %s in module %s "
                    "does not contain the requested symbol",
                    ns_el->u.space.module->ModuleName,
                    asn1f_printable_reference(ref), modulename);
                break;
            }

            /* Search failed in the given namespace */
            continue;
        }
    }

    DEBUG(
        "Namespace %s does not contain \"%s\" "
        "mentioned at line %d: %s",
        asn1_namespace_string(my_namespace), identifier, ref->_lineno,
        strerror(errno));

    DISPOSE_OF_MY_NAMESPACE();

    if(asn1f_check_known_external_type(identifier) == 0) {
		errno = EEXIST; /* Exists somewhere */
	} else {
		errno = ESRCH;
	}
	return NULL;
}


int asn1f_looking_for_object;

asn1p_expr_t *
asn1f_lookup_symbol(arg_t *arg, asn1p_expr_t *rhs_pspecs,
                    const asn1p_ref_t *ref) {
    return asn1f_lookup_symbol_impl(arg, rhs_pspecs, ref, 0);
}

asn1p_expr_t *
asn1f_check_type(arg_t *arg, asn1p_expr_t *expr) {
    return asn1f_find_terminal_thing(arg, expr, FTT_CHECK);
}

asn1p_expr_t *
asn1f_class_target(arg_t *arg, asn1p_expr_t *expr) {
    return WITH_MODULE(expr->module,
                       asn1f_find_terminal_thing(arg, expr, FTT_CLASS));
}

asn1p_expr_t *
asn1f_find_terminal_type(arg_t *arg, asn1p_expr_t *expr) {
	return asn1f_find_terminal_thing(arg, expr, FTT_TYPE);
}

asn1p_expr_t *
asn1f_find_terminal_value(arg_t *arg, asn1p_expr_t *expr) {
	return asn1f_find_terminal_thing(arg, expr, FTT_VALUE);
}

asn1p_expr_t *
asn1f_find_ancestor_type_with_PER_constraint(arg_t *arg, asn1p_expr_t *expr) {
	return asn1f_find_terminal_thing(arg, expr, FTT_CONSTR_TYPE);
}

static asn1p_expr_t *
asn1f_find_terminal_thing(arg_t *arg, asn1p_expr_t *expr, enum ftt_what what) {
	asn1p_ref_t *ref = 0;
	asn1p_expr_t *tc;
	asn1p_expr_t *rhs_pspecs;

    if(arg->mod != expr->module) {
        return WITH_MODULE(expr->module,
                           asn1f_find_terminal_thing(arg, expr, what));
    }

    switch(what) {
    case FTT_CHECK:
    case FTT_CLASS:
    case FTT_TYPE:
    case FTT_CONSTR_TYPE:
        /* Expression may be a terminal type itself */
        if(expr->expr_type != A1TC_REFERENCE) {
            return expr;
        }
        ref = expr->reference;
        /* A class field denotes a type, not another class assignment. */
        if(what == FTT_CLASS && ref->comp_count > 1
           && ref->components[1].name[0] == '&')
            return expr;
        break;
    case FTT_VALUE:

	DEBUG("%s(%s->%s) meta %d for line %d",
		"VALUE", expr->Identifier, asn1f_printable_reference(ref),
		expr->meta_type, expr->_lineno);

        assert(expr->meta_type == AMT_VALUE);
        assert(expr->value);
        /* Expression may be a terminal type itself */
        if(expr->value->type != ATV_REFERENCED) {
            return expr;
        }
        ref = expr->value->value.reference;
        break;
    }

	DEBUG("%s(%s->%s) for line %d",
		(what == FTT_VALUE)?"VALUE":"TYPE",
		expr->Identifier, asn1f_printable_reference(ref),
		expr->_lineno);

	assert(ref);

	/*
	 * Lookup inside the type itself (ENUMERATED, INTEGER, etc).
	 */
	if(what == FTT_VALUE) {
		asn1p_expr_t *val_type_tc;
		val_type_tc = asn1f_find_terminal_type(arg, expr);
        if(val_type_tc
           && WITH_MODULE(val_type_tc->module,
                          asn1f_look_value_in_type(arg, val_type_tc, expr))) {
            return expr;
        }
		if(expr->value->type != ATV_REFERENCED) {
            return expr;
		}
		assert(ref == expr->value->value.reference);
		ref = expr->value->value.reference;
	}

	/*
	 * Lookup inside the default module and its IMPORTS section.
	 */
    /*
     * A value reference takes no actual parameters of its own: the ones
     * kept in expr are those of the instance it is written in
     * (G ::= F{ lim }, F{REAL:l} ::= REAL (l..9)), and the reference is a
     * value, not a parameterized type (X.683 9.6, X.680 9.1, 9.2).
     */
    rhs_pspecs = expr->rhs_pspecs;
    if(what == FTT_VALUE
       && (ref->comp_count == 1
           || (ref->comp_count == 2 && ref->components[1].name[0] != '&')))
        rhs_pspecs = NULL;
    tc = asn1f_lookup_symbol(arg, rhs_pspecs, ref);
    if(tc == NULL) {
		/*
	 	 * Lookup inside the ref's module and its IMPORTS section.
	 	 */
        tc = WITH_MODULE(ref->module,
                         asn1f_lookup_symbol(arg, rhs_pspecs, ref));
        if(tc == NULL) {
			DEBUG("\tSymbol \"%s\" not found: %s",
				asn1f_printable_reference(ref),
				strerror(errno));
            return NULL;
		}
	}

	/*
	 * Recursive loops detection.
	 */
    if(tc->_mark & TM_RECURSION) {
        DEBUG("Recursion loop detected for %s at line %d",
              asn1f_printable_reference(ref), ref->_lineno);
        if(what == FTT_CHECK || what == FTT_CLASS) {
            if(!(tc->_mark & TM_BROKEN))
                FATAL("Circular reference to %s at line %d",
                      tc->Identifier, ref->_lineno);
            tc->_mark |= TM_BROKEN;
        }
        errno = EPERM;
        return NULL;
    }

    if(what != FTT_CLASS && !arg->opaque_instances && !arg->check_only)
		tc->_type_referenced = 1;

    if((what == FTT_CONSTR_TYPE) && (tc->constraints)) {
        return tc;
    }

    tc->_mark |= TM_RECURSION;
    asn1p_expr_t *terminal =
        WITH_MODULE(tc->module, asn1f_find_terminal_thing(arg, tc, what));
    /* A defined instance is checked in its own right. If its body
     * names an unknown type, diagnose that reference at the instance. */
    if(!terminal && what == FTT_CHECK && rhs_pspecs && tc->spec_index >= 0
       && !arg->opaque_instances)
        expr->_mark |= TM_BROKEN;
    if(!terminal && (what == FTT_CHECK || what == FTT_CLASS)
       && (tc->_mark & TM_BROKEN))
        expr->_mark |= TM_BROKEN;
    tc->_mark &= ~TM_RECURSION;

    return terminal;
}


/*
 * Make sure that the specified name is present or otherwise does
 * not contradict with the EXPORTS clause of the specified module.
 */
static int
asn1f_compatible_with_exports(arg_t *arg, asn1p_module_t *mod, const char *name) {
	assert(mod);
	assert(name);

	if(exports_name(mod, name, strlen(name)))
		return 0;

	/* Conditional debug */
	if(!(arg->expr->_mark & TM_BROKEN)) {
		arg->expr->_mark |= TM_BROKEN;
		FATAL("EXPORTS section of module %s in %s "
			"does not mention %s at line %d",
			mod->ModuleName, mod->source_file_name, name,
			arg->expr->_lineno);
	}

	errno = ESRCH;
	return -1;
}
