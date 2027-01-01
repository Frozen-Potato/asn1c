#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <assert.h>

#include "asn1parser.h"

static asn1p_expr_t *asn1p_expr_clone_impl(asn1p_expr_t *expr, int skip_extensions, int copy_actuals, asn1p_expr_t *(*)(asn1p_expr_t *, void *), void *);
static asn1p_value_t *value_resolver(asn1p_value_t *, void *arg);

void
asn1p_expr_set_source(asn1p_expr_t *expr, asn1p_module_t *module, int lineno) {
    if(expr) {
        expr->module = module;
        expr->_lineno = lineno;
        asn1p_ref_set_source(expr->reference, module, lineno);
        asn1p_value_set_source(expr->value, module, lineno);
        asn1p_value_set_source(expr->marker.default_value, module, lineno);
        asn1p_constraint_set_source(expr->constraints, module, lineno);
        asn1p_constraint_set_source(expr->combined_constraints, module, lineno);
        asn1p_expr_set_source(expr->rhs_pspecs, module, lineno);

        asn1p_expr_t *memb;

        TQ_FOR(memb, &(expr->members), next) {
            asn1p_expr_set_source(memb, module, lineno);
        }
    }
}

int
asn1p_expr_compare(const asn1p_expr_t *a, const asn1p_expr_t *b) {
    if((a && !b) || (!a && b)) {
        return -1;
    }

    if(a->meta_type != b->meta_type || a->expr_type != b->expr_type) {
        return -1;
    }

    if((!a->Identifier && b->Identifier) || (a->Identifier && !b->Identifier)) {
        return -1;
    } else if(a->Identifier && strcmp(a->Identifier, b->Identifier)) {
        return -1;
    }

    if((!a->reference && b->reference) || (a->reference && !b->reference)) {
        return -1;
    } else if(a->reference
              && asn1p_ref_compare(a->reference, b->reference) != 0) {
        return -1;
    }

    if((!a->value && b->value) || (a->value && !b->value)) {
        return -1;
    } else if(a->value && asn1p_value_compare(a->value, b->value)) {
        return -1;
    }

    if((!a->constraints && b->constraints) || (a->constraints && !b->constraints)) {
        return -1;
    } else if(a->constraints && asn1p_constraint_compare(a->constraints, b->constraints)) {
        return -1;
    }

    if((!a->rhs_pspecs && b->rhs_pspecs) || (a->rhs_pspecs && !b->rhs_pspecs)) {
        return -1;
    } else if(a->rhs_pspecs && asn1p_expr_compare(a->rhs_pspecs, b->rhs_pspecs) != 0) {
        return -1;
    }

    if(a->jer_base64 != b->jer_base64) return -1;
    for(unsigned i = 0; i < A1J_KIND_COUNT; i++) {
        const struct asn1p_jer_instruction *ia = a->jer_prefix.instructions[i];
        const struct asn1p_jer_instruction *ib = b->jer_prefix.instructions[i];
        if(ia == ib) continue;
        if(!ia || !ib || ia->negate != ib->negate) return -1;
        const struct asn1p_jer_change *ca = ia->changes, *cb = ib->changes;
        for(; ca && cb; ca = ca->next, cb = cb->next) {
            if(ca->casing != cb->casing || (!!ca->literal != !!cb->literal)
               || (ca->literal && strcmp(ca->literal, cb->literal))
               || (!!ca->identifier != !!cb->identifier)
               || (ca->identifier && strcmp(ca->identifier, cb->identifier))) return -1;
        }
        if(ca || cb) return -1;
    }

    if(!asn1p_tag_equal(&a->tag, &b->tag)) {
        return -1;
    }

    if((a->marker.flags != b->marker.flags)
       || (a->marker.default_value && !b->marker.default_value)
       || (!a->marker.default_value && b->marker.default_value)
       || (a->marker.default_value
           && asn1p_value_compare(a->marker.default_value,
                                  b->marker.default_value))) {
        return -1;
    }

    if(a->unique != b->unique) {
        return -1;
    }

    const asn1p_expr_t *am = TQ_FIRST(&a->members);
    const asn1p_expr_t *bm = TQ_FIRST(&b->members);
    for(; am || bm; am = TQ_NEXT(am, next), bm = TQ_NEXT(bm, next)) {
        if((am && !bm) || (!am && bm)) {
            return -1;
        } else if(asn1p_expr_compare(am, bm) != 0) {
            return -1;
        }
    }

    return 0;
}

/*
 * Construct a new empty types collection.
 */
asn1p_expr_t *
asn1p_expr_new(int _lineno, asn1p_module_t *mod) {
	static unsigned long last_serial;
	asn1p_expr_t *expr;

	expr = calloc(1, sizeof *expr);
	if(expr) {
		expr->serial = ++last_serial;
		TQ_INIT(&(expr->members));
		expr->spec_index = -1;
		expr->module = mod;
		expr->_lineno = _lineno;
		expr->ref_cnt = 0;
	}

	return expr;
}

asn1p_expr_t *
asn1p_expr_clone(asn1p_expr_t *expr, int skip_extensions) {
	return asn1p_expr_clone_impl(expr, skip_extensions, 0, 0, 0);
}

asn1p_expr_t *
asn1p_expr_clone_with_actuals(asn1p_expr_t *expr, int skip_extensions) {
	return asn1p_expr_clone_impl(expr, skip_extensions, 1, 0, 0);
}

asn1p_expr_t *
asn1p_expr_clone_with_resolver(asn1p_expr_t *expr, asn1p_expr_t *(*r)(asn1p_expr_t *, void *), void *rarg) {
	return asn1p_expr_clone_impl(expr, 0, 1, r, rarg);
}

static asn1p_expr_t *
asn1p_expr_clone_impl(asn1p_expr_t *expr, int skip_extensions, int copy_actuals, asn1p_expr_t *(*r)(asn1p_expr_t *, void *), void *rarg) {
	asn1p_value_t *(*vr)(asn1p_value_t *, void *) = 0;
	asn1p_expr_t *clone = 0;
	asn1p_expr_t *tcmemb;	/* Child of tc */
	int hit_ext = 0;

#define	CLCOPY(field)	do { clone->field = expr->field; } while(0)
#define	CLCLONE(field, func)	do { if(expr->field) {			\
			clone->field = func(expr->field);		\
			if(clone->field == NULL) {			\
				asn1p_expr_free(clone);			\
				return NULL;				\
			}						\
		} } while(0)
#define	CLVRCLONE(field, func)	do { if(expr->field) {			\
			clone->field = func(expr->field, vr, rarg);	\
			if(clone->field == NULL) {			\
				asn1p_expr_free(clone);			\
				return NULL;				\
			}						\
		} } while(0)

	if(r) {
		vr = value_resolver;
		clone = r(expr, rarg);
		if(clone) {
			/* Merge constraints */
			/* a dummy set which is all there was of expr has no
			 * constraint of its own to add to an object written
			 * in braces (it would put elements under that object) */
			/* nor to an extensible set ("{S, ...}"): what is put
			 * behind "..." is an addition to it, a second copy of
			 * the set (X.681 12.3) */
			if(expr->constraints
			   && !(expr->meta_type == AMT_VALUESET
				&& expr->constraints->type == ACT_EL_TYPE
				&& clone->constraints
				&& (clone->constraints->type == ACT_EL_EXT
				    || clone->constraints->type == ACT_CA_CSV
				    || (clone->constraints->type == ACT_EL_VALUE
					&& clone->constraints->value
					&& clone->constraints->value->type == ATV_UNPARSED)))) {
				asn1p_constraint_t *tmpct = asn1p_constraint_clone_with_resolver(expr->constraints, vr, rarg);
				if(clone->constraints) {
					if(asn1p_constraint_insert(clone->constraints, tmpct)) {
						asn1p_constraint_free(tmpct);
						asn1p_expr_free(clone);
						return NULL;
					}
				} else {
					clone->constraints = tmpct;
				}
				assert(expr->combined_constraints == 0);
			}
			/* Merge defaults */
			CLCOPY(marker.flags);
			CLVRCLONE(marker.default_value,
				asn1p_value_clone_with_resolver);
			if(clone->tag.tag_class == TC_NOCLASS) {
				CLCOPY(tag);
			} else if(expr->tag.tag_class != TC_NOCLASS) {
				/*
				 * "[1] T" and a tagged actual (X.680 31.2.1).
				 * A tag written on a dummy reference without
				 * a mode is EXPLICIT (31.2.7 c).
				 */
				struct asn1p_type_tag_s around = expr->tag;
				enum asn1p_tag_mode_e *mode
					= asn1p_tag_type_mode(&around);
				if(*mode == TM_DEFAULT) *mode = TM_EXPLICIT;
				if(asn1p_tag_wrap(&clone->tag, &around)) {
					fprintf(stderr, "too many tags at "
						"line %d\n", expr->_lineno);
					asn1p_expr_free(clone);
					return NULL;
				}
			}
			if(expr->jer_base64) CLCOPY(jer_base64);
			for(unsigned i = 0; i < A1J_KIND_COUNT; i++) {
			    struct asn1p_jer_instruction *ins = expr->jer_prefix.instructions[i];
			    if(ins) asn1p_jer_set(&clone->jer_prefix, asn1p_jer_retain(ins));
			}
			return clone;
		} else if(errno != ESRCH) {
			return NULL;	/* Hard error */
		}
	}
	if(!clone) clone = asn1p_expr_new(expr->_lineno, expr->module);
	if(!clone) return NULL;

	/*
	 * Copy simple fields.
	 */
	CLCOPY(meta_type);
	CLCOPY(expr_type);
	CLCOPY(tag);
	CLCOPY(jer_base64);
	for(unsigned i = 0; i < A1J_KIND_COUNT; i++) {
	    struct asn1p_jer_instruction *ins = expr->jer_prefix.instructions[i];
	    if(ins) asn1p_jer_set(&clone->jer_prefix, asn1p_jer_retain(ins));
	}
	CLCOPY(marker.flags);		/* OPTIONAL/DEFAULT */
	CLCOPY(_mark);
	CLCOPY(parent_expr);
	CLCOPY(name_module);
	CLCOPY(defaults_of);
	CLCOPY(_type_unique_index);
	CLCOPY(_actual);
	CLCOPY(ext_version);
	CLCOPY(choice_group);
	CLCOPY(value_field);

	clone->data = 0;	/* Do not clone this */
	clone->data_free = 0;	/* Do not clone this */

	/*
	 * Clone complex fields.
	 */
	CLCLONE(Identifier, strdup);
	CLCLONE(selection, strdup);
	CLCLONE(reference, asn1p_ref_clone);
	CLVRCLONE(constraints, asn1p_constraint_clone_with_resolver);
	CLVRCLONE(type_constraints, asn1p_constraint_clone_with_resolver);
	CLVRCLONE(combined_constraints, asn1p_constraint_clone_with_resolver);
	CLCLONE(lhs_params, asn1p_paramlist_clone);
	CLVRCLONE(value, asn1p_value_clone_with_resolver);
	CLVRCLONE(exception, asn1p_value_clone_with_resolver);
	CLVRCLONE(marker.default_value, asn1p_value_clone_with_resolver);
	CLCLONE(with_syntax, asn1p_wsyntx_clone);
	if(copy_actuals && expr->rhs_pspecs) {
		clone->rhs_pspecs = asn1p_expr_clone_impl(expr->rhs_pspecs, 0,
		                                        copy_actuals, r, rarg);
		if(!clone->rhs_pspecs) {
			asn1p_expr_free(clone);
			return NULL;
		}
	}

	/*
	 * Copy all the children of this expr.
	 */
	TQ_FOR(tcmemb, &(expr->members), next) {
		asn1p_expr_t *cmemb;

		if(skip_extensions
		&& tcmemb->expr_type == A1TC_EXTENSIBLE) {
			hit_ext++; /* Even if hit_ext wraps around, we're OK. */
			continue;
		}
		if(hit_ext == 1) continue;	/* Skip between ...'s */

		/* The types written inside keep theirs (X.680 25.5) */
		cmemb = asn1p_expr_clone_impl(tcmemb, 0, copy_actuals, r, rarg);
		if(cmemb == NULL) {
			asn1p_expr_free(clone);
			return NULL;
		}
		asn1p_expr_add(clone, cmemb);
	}

	return clone;
}


static asn1p_value_t *
value_resolver(asn1p_value_t *value, void *rarg) {
	asn1p_value_t *cval;
	asn1p_expr_t *tmpexpr;
	asn1p_expr_t *target;
	asn1p_ref_t *ref;
	struct {
		asn1p_expr_t *(*expr_resolve)(asn1p_expr_t *, void *arg);
	} *varg = rarg;

	if(!value) {
		errno = ESRCH;
		return NULL;
	}

	if(value->type == ATV_TYPE && value->value.v_type) {
		target = asn1p_expr_clone_impl(value->value.v_type, 0, 1,
		                             varg->expr_resolve, rarg);
		if(!target)
			return NULL;
		if(target->meta_type == AMT_VALUESET) {
			if(!target->constraints) {
				fprintf(stderr,
				"FATAL: Parameterization did not resolve "
				"value set reference at line %d\n",
				value->value.v_type->_lineno);
				asn1p_expr_free(target);
				errno = EPERM;
				return NULL;
			}
			cval = asn1p_value_fromconstr(target->constraints, 1);
			asn1p_expr_free(target);
			return cval;
		}
		cval = asn1p_value_fromtype(target);
		asn1p_expr_free(target);
		return cval;
	}

	if(value->type == ATV_UNPARSED) {
		asn1p_expr_t opaque = {0};
		opaque.meta_type = AMT_VALUE;
		opaque.expr_type = A1TC_INVALID;
		opaque.value = value;
		target = varg->expr_resolve(&opaque, rarg);
		if(!target) return NULL;
		cval = target->value;
		target->value = NULL;
		asn1p_expr_free(target);
		return cval;
	}

	if(value->type != ATV_REFERENCED) {
		errno = ESRCH;
		return NULL;
	}

	ref = value->value.reference;
	tmpexpr = asn1p_expr_new(ref->_lineno, 0);
	tmpexpr->meta_type = AMT_TYPEREF;
	tmpexpr->expr_type = A1TC_REFERENCE;
	tmpexpr->reference = ref;
	target = varg->expr_resolve(tmpexpr, rarg);
	tmpexpr->reference = 0;
	asn1p_expr_free(tmpexpr);

	if(!target)
		return NULL;	/* errno's are compatible */

	if(target->meta_type == AMT_VALUE) {
		if(!target->value) {
			fprintf(stderr,
			"FATAL: Parameterization did not resolve "
			"value reference at line %d\n", ref->_lineno);
			asn1p_expr_free(target);
			errno = EPERM;
			return NULL;
		}
		cval = asn1p_value_clone(target->value);
	} else if(target->meta_type == AMT_VALUESET) {
		if(!target->constraints) {
			fprintf(stderr,
			"FATAL: Parameterization did not resolve "
			"value set reference at line %d\n", ref->_lineno);
			asn1p_expr_free(target);
			errno = EPERM;
			return NULL;
		}
		cval = asn1p_value_fromconstr(target->constraints, 1);
	} else {
		errno = EPERM;
		cval = NULL;
	}

	asn1p_expr_free(target);
	return cval;
}

/*
 * Add expression as a member of another.
 */
void
asn1p_expr_add(asn1p_expr_t *to, asn1p_expr_t *what) {
	TQ_ADD(&(to->members), what, next);
	if(what->expr_type == A1TC_EXTENSIBLE) to->ext_markers++;
	what->parent_expr = to;
}

/*
 * Add inner expressions as members of another.
 */
void
asn1p_expr_add_many(asn1p_expr_t *to, asn1p_expr_t *from_what) {
	asn1p_expr_t *expr;
	TQ_FOR(expr, &(from_what->members), next) {
		expr->parent_expr = to;
	}
	TQ_CONCAT(&(to->members), &(from_what->members), next);
}

/*
 * Lookup a child by its name.
 */
asn1p_expr_t *
asn1p_lookup_child(asn1p_expr_t *tc, const char *name) {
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

/*
 * Destruct the types collection structure.
 */
void
asn1p_expr_free(asn1p_expr_t *expr) {
	if(expr) {
		asn1p_expr_t *tm;

		if (expr->ref_cnt) {
			/* Decrease reference count only */
			expr->ref_cnt--;
			return;
		}

		/* Remove all children */
		while((tm = TQ_REMOVE(&(expr->members), next))) {
			if(tm->parent_expr != expr)
				printf("<%s:%p !-> %s:%p>\n",
					tm->Identifier, tm->parent_expr,
					expr->Identifier, expr);
			assert(tm->parent_expr == expr);
			asn1p_expr_free(tm);
		}

		free(expr->Identifier);
		free(expr->selection);
        asn1p_jer_clear(&expr->jer_prefix);
        free(expr->jer_name);
        for(size_t i = 0; i < expr->jer_text_count; i++) free(expr->jer_text_names[i]);
        free(expr->jer_text_names);
        free(expr->jer_alt_kinds);
		asn1p_ref_free(expr->reference);
		asn1p_constraint_free(expr->constraints);
		asn1p_constraint_free(expr->combined_constraints);
		asn1p_constraint_free(expr->type_constraints);
		asn1p_constraint_free(expr->outer_real_constraints);
		asn1p_paramlist_free(expr->lhs_params);
		asn1p_expr_free(expr->rhs_pspecs);
		asn1p_value_free(expr->value);
		asn1p_value_free(expr->exception);
		asn1p_value_free(expr->marker.default_value);
		asn1p_wsyntx_free(expr->with_syntax);
	asn1p_expr_free(expr->path_set);
		if(expr->specializations.pspec) {
			int pspec;
			for(pspec = 0; pspec < expr->specializations.pspecs_count; pspec++) {
				asn1p_expr_free(expr->specializations.pspec[pspec].rhs_pspecs);
				asn1p_expr_free(expr->specializations.pspec[pspec].my_clone);
			}
			free(expr->specializations.pspec);
		}
		asn1p_ioc_table_free(expr->ioc_table);

		if(expr->data && expr->data_free)
			expr->data_free(expr->data);

		memset(expr, 0, sizeof(*expr));
		free(expr);
	}
}


enum asn1p_tag_mode_e *
asn1p_tag_type_mode(struct asn1p_type_tag_s *tag) {
	return tag->inner_count ? &tag->inner[tag->inner_count - 1].tag_mode
		: &tag->tag_mode;
}

struct asn1p_type_tag_s
asn1p_tag_nth(const struct asn1p_type_tag_s *tag, int n) {
	struct asn1p_type_tag_s t;

	memset(&t, 0, sizeof(t));
	t.tag_class = n ? tag->inner[n - 1].tag_class : tag->tag_class;
	t.tag_mode = n ? tag->inner[n - 1].tag_mode : tag->tag_mode;
	t.tag_value = n ? tag->inner[n - 1].tag_value : tag->tag_value;
	t.number_ref = n ? tag->inner[n - 1].number_ref : tag->number_ref;
	return t;
}

int
asn1p_tag_wrap(struct asn1p_type_tag_s *tag,
		const struct asn1p_type_tag_s *outer) {
	struct asn1p_type_tag_s around = *outer;	/* may be "tag" */
	int n;

	for(n = around.inner_count; n >= 0; n--) {
		struct asn1p_type_tag_s o = asn1p_tag_nth(&around, n);
		if(o.tag_class == TC_NOCLASS) continue;
		if(tag->tag_class == TC_NOCLASS) {
			*tag = o;
		} else if(o.tag_mode == TM_IMPLICIT) {
			/* X.690 8.14.4: it replaces the tag inside */
			tag->tag_class = o.tag_class;
			tag->tag_value = o.tag_value;
			tag->number_ref = o.number_ref;
		} else {
			if(tag->inner_count == ASN1P_INNER_TAGS_MAX) return -1;
			memmove(&tag->inner[1], &tag->inner[0],
				tag->inner_count * sizeof(tag->inner[0]));
			tag->inner[0].tag_class = tag->tag_class;
			tag->inner[0].tag_mode = tag->tag_mode;
			tag->inner[0].tag_value = tag->tag_value;
			tag->inner[0].number_ref = tag->number_ref;
			tag->inner_count++;
			tag->tag_class = o.tag_class;
			tag->tag_value = o.tag_value;
			tag->number_ref = o.number_ref;
			tag->tag_mode = TM_EXPLICIT;
		}
	}
	return 0;
}

int
asn1p_tag_equal(const struct asn1p_type_tag_s *a,
		const struct asn1p_type_tag_s *b) {
	int n;

	if(a->inner_count != b->inner_count) return 0;
	for(n = 0; n <= a->inner_count; n++) {
		struct asn1p_type_tag_s x = asn1p_tag_nth(a, n);
		struct asn1p_type_tag_s y = asn1p_tag_nth(b, n);
		if(x.tag_class != y.tag_class || x.tag_mode != y.tag_mode
		   || x.tag_value != y.tag_value)
			return 0;
	}
	return 1;
}

const char *asn1p_tag2string(const struct asn1p_type_tag_s *tag, char *buf) {
	static char buf_stat[TAG2STRING_BUFFER_SIZE];
	char *start;
	char *end;

	if(!buf) buf = buf_stat;
	start = buf;
	end = buf + TAG2STRING_BUFFER_SIZE;

	if(tag->tag_class == TC_NOCLASS) {
		*buf = 0;
		return buf;
	}

	strcpy(buf, "[");
	switch(tag->tag_class) {
	case TC_NOCLASS:
		assert(tag->tag_class != TC_NOCLASS);
		break;
	case TC_UNIVERSAL:	strcat(buf, "UNIVERSAL ");	break;
	case TC_PRIVATE:	strcat(buf, "PRIVATE ");	break;
	case TC_APPLICATION:	strcat(buf, "APPLICATION ");	break;
	case TC_CONTEXT_SPECIFIC:
		break;
	}
	buf += snprintf(buf + strlen(buf), end - buf,
		"%s]", asn1p_itoa(tag->tag_value));
	assert((unsigned int)(buf - end) > sizeof(" IMPLICIT "));

	switch(tag->tag_mode) {
	case TM_DEFAULT: break;
	case TM_IMPLICIT: strcat(buf, " IMPLICIT"); break;
	case TM_EXPLICIT: strcat(buf, " EXPLICIT"); break;
	}

	return start;
}

asn1p_paramlist_t *
asn1p_get_namespace(asn1p_expr_t *expr) {
    if(!expr) return NULL;
    if(expr->lhs_params) return expr->lhs_params;
    return asn1p_get_namespace(expr->parent_expr);
}

int
asn1p_expr_module_flags(const asn1p_expr_t *expr,
		const struct asn1p_module_s *fallback) {
	return (expr->defaults_of ? expr->defaults_of : fallback)->module_flags;
}
