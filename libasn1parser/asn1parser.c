#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <assert.h>
#include <errno.h>
#include <limits.h>

#include "asn1parser.h"
#include "asn1p_list.h"

int asn1p_parse(void **param);

void *asn1p__scan_bytes(const char *, int len);
void *asn1p__delete_buffer(void *);
void asn1p_lex_wrap_reset(void);

extern int asn1p_lineno;

extern int asn1p_buffer_tags;
extern int asn1p_quiet;
static int _asn1p_set_flags(enum asn1p_flags flags);
static int _asn1p_fix_modules(asn1p_t *a, const char *fname);
static int _asn1p_expand_types(asn1p_t *a);

int asn1p_expand_instance_of;

/*
 * Parse the given buffer.
 */
asn1p_t *
asn1p_parse_buffer(const char *buffer, int size /* = -1 */, const char *debug_filename, int initial_lineno, enum asn1p_flags flags) {
	asn1p_t *a = 0;
	void *ap;
	void *ybuf;
	int ret;

	if(_asn1p_set_flags(flags)) {
		/* EINVAL */
		return 0;
	}

	if(size < 0)
		size = (int)strlen(buffer);

	ybuf = asn1p__scan_bytes(buffer, size);
	if(!ybuf) {
		assert(ybuf);
		return 0;
	}

	asn1p_lineno = initial_lineno;
	asn1p_lex_wrap_reset();

	ap = (void *)&a;
	asn1p_parse_debug_filename = debug_filename;
	ret = asn1p_parse(ap);
	asn1p_parse_debug_filename = NULL;

	asn1p__delete_buffer(ybuf);

	if(ret == 0) {
		assert(a);
		if(_asn1p_fix_modules(a, "-") || _asn1p_expand_types(a)) {
			asn1p_delete(a);
			return NULL;	/* FIXME: destroy (a) */
		}
	} else if(a) {
		asn1p_delete(a);
		a = NULL;
	}

	return a;
}


/*
 * The whole of fp, or NULL: the lexer looks ahead in its input (the field
 * names after actual parameters), so it shall have all of it.
 */
static char *
_asn1p_read_all(FILE *fp, int *size) {
	size_t len = 0, cap = 65536, n;
	char *buf = malloc(cap);

	while(buf) {
		n = fread(buf + len, 1, cap - len, fp);
		len += n;
		if(len < cap) {
			if(ferror(fp)) break;
			if(feof(fp)) {
				*size = (int)len;
				return buf;
			}
		} else {
			char *bigger = cap <= INT_MAX / 4
				? realloc(buf, cap *= 2) : NULL;
			if(!bigger) {
				errno = ENOMEM;
				break;
			}
			buf = bigger;
		}
	}
	free(buf);
	return NULL;
}

/*
 * Parse the file identified by its name.
 */
asn1p_t *
asn1p_parse_file(const char *filename, enum asn1p_flags flags) {
#ifndef	_WIN32
	struct stat sb;
#endif
	asn1p_t *a = 0;
	void *ap;
	FILE *fp;
	char *text;
	void *ybuf;
	int size;
	int ret;

	if(_asn1p_set_flags(flags)) {
		/* EINVAL */
		return 0;
	}

	fp = fopen(filename, "r");
	if(fp == NULL) {
		perror(filename);
		return NULL;
	}

#ifndef	_WIN32
	if(fstat(fileno(fp), &sb)
	|| !S_ISREG(sb.st_mode)) {
		fclose(fp);
		fprintf(stderr, "%s file not recognized: Bad file format\n",
			filename);
		errno = EINVAL;
		return NULL;
	}
#endif	/* _WIN32 */

	text = _asn1p_read_all(fp, &size);
	if(!text) {
		perror(filename);
		fclose(fp);
		return NULL;
	}
	fclose(fp);

	ybuf = asn1p__scan_bytes(text, size);
	free(text);	/* the lexer has its own copy */
	if(!ybuf) return NULL;
	asn1p_lineno = 1;
	asn1p_lex_wrap_reset();

	ap = (void *)&a;
	asn1p_parse_debug_filename = filename;
	ret = asn1p_parse(ap);
	asn1p_parse_debug_filename = NULL;

	asn1p__delete_buffer(ybuf);

	if(ret == 0) {
		assert(a);
		if(_asn1p_fix_modules(a, filename) || _asn1p_expand_types(a)) {
			asn1p_delete(a);
			return NULL;	/* FIXME: destroy (a) */
		}
	} else if(a) {
		asn1p_delete(a);
		a = NULL;
	}

	return a;
}

extern int asn1p_lexer_types_year;
extern int asn1p_lexer_constructs_year;
extern int asn1p_lexer_extended_values;
extern int asn1p__flex_debug;
extern int asn1p_debug;

static int
_asn1p_set_flags(enum asn1p_flags flags) {

	asn1p_lexer_types_year = 0;
	asn1p_lexer_constructs_year = 0;
	asn1p__flex_debug = 0;
	asn1p_debug = 0;
	asn1p_buffer_tags = 0;
	asn1p_quiet = 0;

	if(flags & A1P_DEBUG_LEXER) {
		flags &= ~A1P_DEBUG_LEXER;
		asn1p__flex_debug = 1;
    }

	if(flags & A1P_DEBUG_PARSER) {
		flags &= ~A1P_DEBUG_PARSER;
		asn1p_debug = 1;
    }

    if(flags & A1P_EXTENDED_VALUES) {
        flags &= ~A1P_EXTENDED_VALUES;
        asn1p_lexer_extended_values = 1;
    } else {
        asn1p_lexer_extended_values = 0;
    }

    if(flags & A1P_IMPLICIT_TAGS) {
        flags &= ~A1P_IMPLICIT_TAGS;
        asn1p_buffer_tags = MSF_IMPLICIT_TAGS;
    }

    if(flags & A1P_QUIET) {
        flags &= ~A1P_QUIET;
        asn1p_quiet = 1;
    }

    /*
	 * Check that we haven't missed an unknown flag.
	 */
	if(flags) {
		errno = EINVAL;
		return -1;
	}

	return 0;
}

static int
_asn1p_fix_modules(asn1p_t *a, const char *fname) {
	asn1p_module_t *mod;
	TQ_FOR(mod, &(a->modules), mod_next) {
		mod->source_file_name = strdup(fname);
		if(mod->source_file_name == NULL)
			return -1;
		mod->asn1p = a;
	}
	return 0;
}

/*
 * Sort the constraints of an INSTANCE OF into the simple table constraints
 * (into "table") and the subtype constraints (into "rest").
 * Returns 1 for another general constraint, -1 if out of memory.
 */
static int
instance_of_constraints(asn1p_constraint_t *ct, asn1p_constraint_t *table,
			asn1p_constraint_t *rest) {
	asn1p_constraint_t *into, *copy;
	unsigned int i;
	int ret;

	switch(ct->type) {
	case ACT_CA_SET:
		for(i = 0; i < ct->el_count; i++) {
			ret = instance_of_constraints(ct->elements[i], table,
						      rest);
			if(ret) return ret;
		}
		return 0;
	case ACT_CA_CRC:
		if(ct->el_count != 1) return 1; /* A component relation */
		into = table;
		break;
	case ACT_CT_CTDBY:
		return 1;
	default:
		into = rest;
		break;
	}
	copy = asn1p_constraint_clone(ct);
	if(!copy || asn1p_constraint_insert(into, copy)) return -1;
	return 0;
}

/* The component "name" of the type &field of the class (cls) */
static asn1p_expr_t *
instance_of_member(asn1p_expr_t *expr, const char *name, const char *field,
		   enum asn1p_ref_lex_type_e lex_type) {
	asn1p_expr_t *memb = asn1p_expr_new(expr->_lineno, expr->module);
	asn1p_ref_t *ref;

	if(!memb) return NULL;
	memb->Identifier = strdup(name);
	memb->meta_type = AMT_TYPEREF;
	memb->expr_type = A1TC_REFERENCE;
	memb->reference = asn1p_ref_clone(expr->reference);
	ref = memb->reference;
	/* "M.CL.&f" keeps the module aside, as the parser does */
	if(ref && ref->comp_count == 2) {
		ref->via_module = ref->components[0].name;
		ref->components[0] = ref->components[1];
		ref->comp_count = 1;
	}
	if(!memb->Identifier || !memb->reference
	   || asn1p_ref_add_component(memb->reference, field, lex_type)) {
		asn1p_expr_free(memb);
		return NULL;
	}
	return memb;
}

/* ({Set}{@.type-id}) from ({Set}) (X.682 A.2) */
static int
instance_of_relate(asn1p_constraint_t *crc) {
	asn1p_constraint_t *at;
	asn1p_ref_t *ref;

	at = asn1p_constraint_new(crc->_lineno, crc->module);
	ref = asn1p_ref_new(crc->_lineno, crc->module);
	if(!at || !ref || asn1p_ref_add_component(ref, "@.type-id", 0))
		return -1;
	at->type = ACT_EL_VALUE;
	at->value = asn1p_value_fromref(ref, 0);
	if(!at->value) return -1;
	return asn1p_constraint_insert(crc, at);
}

int
asn1p_instance_of_expand(asn1p_expr_t *expr) {
	asn1p_constraint_t *table, *rest, *value_ct = NULL;
	asn1p_expr_t *id, *value;
	unsigned int i;
	int ret = 0;

	table = asn1p_constraint_new(expr->_lineno, expr->module);
	rest = asn1p_constraint_new(expr->_lineno, expr->module);
	if(!table || !rest) return -1;
	table->type = rest->type = ACT_CA_SET;
	if(expr->constraints)
		ret = instance_of_constraints(expr->constraints, table, rest);
	if(ret) {
		asn1p_constraint_free(table);
		asn1p_constraint_free(rest);
		return ret;
	}

	id = instance_of_member(expr, "type-id", "&id", RLT_Amplowercase);
	value = instance_of_member(expr, "value", "&Type", RLT_AmpUppercase);
	if(!id || !value) return -1;
	value->tag.tag_class = TC_CONTEXT_SPECIFIC;
	value->tag.tag_mode = TM_EXPLICIT;
	value->tag.tag_value = 0;

	if(table->el_count) {
		value_ct = asn1p_constraint_clone(table);
		if(!value_ct) return -1;
		for(i = 0; i < value_ct->el_count; i++)
			if(instance_of_relate(value_ct->elements[i])) return -1;
		id->constraints = table;
		value->constraints = value_ct;
	} else {
		asn1p_constraint_free(table);
	}

	if(expr->constraints) asn1p_constraint_free(expr->constraints);
	if(rest->el_count) {
		expr->constraints = rest;
	} else {
		asn1p_constraint_free(rest);
		expr->constraints = NULL;
	}
	asn1p_ref_free(expr->reference);
	expr->reference = NULL;
	expr->expr_type = ASN_CONSTR_SEQUENCE;
	expr->_mark |= TM_INSTANCE_OF;
	asn1p_expr_add(expr, id);
	asn1p_expr_add(expr, value);
	return 0;
}

/* Every type written in (expr) */
static int
expand_types(asn1p_expr_t *expr) {
	asn1p_expr_t *m;

	if(expr->expr_type == A1TC_INSTANCE && expr->meta_type == AMT_TYPE
	   && asn1p_instance_of_expand(expr) < 0)
		return -1;
	TQ_FOR(m, &expr->members, next) {
		if(expand_types(m)) return -1;
	}
	/* The actual parameters of a parameterized reference */
	if(expr->rhs_pspecs && expand_types(expr->rhs_pspecs)) return -1;
	return 0;
}

static int
_asn1p_expand_types(asn1p_t *a) {
	asn1p_module_t *mod;
	asn1p_expr_t *expr;

	if(!asn1p_expand_instance_of) return 0;
	TQ_FOR(mod, &(a->modules), mod_next) {
		TQ_FOR(expr, &(mod->members), next) {
			if(expand_types(expr)) return -1;
		}
	}
	return 0;
}
