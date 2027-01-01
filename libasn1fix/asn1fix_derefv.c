#include <math.h>
#include "asn1fix_internal.h"
#include "asn1fix_retrieve.h"

/*
 * A realnumber (X.680 12.9) or a special real value is a value of the REAL
 * type only (X.680 21.6): the value of an integer type is a SignedNumber or
 * an identifier (19.9), of ENUMERATED an identifier (20.4), of BOOLEAN TRUE
 * or FALSE (18.2), and so on. The lexer reads "-0" as the REAL minus zero
 * (21.8) and "1.5" as a realnumber, so such a value of another type would
 * otherwise be read as the bits of a double.
 */
static int
real_literal_for_other_type(arg_t *arg, asn1p_expr_t *expr,
                            asn1p_value_t *v) {
	asn1p_expr_type_e t;
	asn1p_expr_t *type_expr;

	if(!v || v->type != ATV_REAL)
		return 0;
	type_expr = asn1f_find_terminal_type(arg, expr);
	if(!type_expr)
		return 0;
	t = type_expr->expr_type;
	switch(t) {
	case ASN_BASIC_INTEGER:
	case ASN_BASIC_ENUMERATED:
	case ASN_BASIC_BOOLEAN:
	case ASN_BASIC_NULL:
	case ASN_BASIC_BIT_STRING:
	case ASN_BASIC_OCTET_STRING:
	case ASN_BASIC_OBJECT_IDENTIFIER:
	case ASN_BASIC_RELATIVE_OID:
	case ASN_BASIC_UTCTime:
	case ASN_BASIC_GeneralizedTime:
	case ASN_BASIC_TIME:
	case ASN_BASIC_DATE:
	case ASN_BASIC_TIME_OF_DAY:
	case ASN_BASIC_DATE_TIME:
	case ASN_BASIC_DURATION:
		break;
	default:
		if(!(t & ASN_STRING_MASK))
			return 0;
		break;
	}
	FATAL("Value %s of \"%s\" at line %d is a REAL value, not a value of "
	      "the type %s (X.680 19.9, 21.6)",
		asn1f_printable_value(v),
		expr->Identifier ? expr->Identifier : "?", expr->_lineno,
		ASN_EXPR_TYPE2STR(t));
	return 1;
}

/*
 * Dereference DefinedValues:
 */
int
asn1f_fix_dereference_values(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	int r_value = 0;

	/* The enum pass resolves NamedNumbers with the INTEGER governor.
	 * Retrying a failed lookup here loses that type and its diagnostic. */
	if(expr->expr_type == A1TC_UNIVERVAL && expr->parent_expr
	   && expr->parent_expr->expr_type == ASN_BASIC_ENUMERATED)
		return 0;

	if(expr->value && expr->meta_type == AMT_VALUE) {
		if(real_literal_for_other_type(arg, expr, expr->value))
			return -1;
		if(expr->value->type == ATV_UNPARSED
		   && !(expr->_mark & TM_OID_CHECKED)) {
			asn1p_expr_t *type_expr = asn1f_find_terminal_type(arg, expr);
			if(type_expr
			   && type_expr->expr_type == ASN_BASIC_OBJECT_IDENTIFIER) {
				expr->_mark |= TM_OID_CHECKED;
				if(asn1f_check_oid_value(arg, expr->value,
							 expr->_lineno))
					return -1;
			} else if(type_expr
				  && type_expr->expr_type == ASN_BASIC_RELATIVE_OID) {
				expr->_mark |= TM_OID_CHECKED;
				if(asn1f_check_roid_value(arg, expr->value,
							  expr->_lineno))
					return -1;
			}
		}
		if(asn1f_value_resolve(arg, expr, 0)) {
			/* This function will emit messages */
			r_value = -1;
		}
	}

	return r_value;
}


/* The first name of a marked reference becomes the module's */
static void
bv_set_module(arg_t *arg, asn1p_ref_t *ref) {
	asn1p_ref_t *t;
	char full[256];
	int ret;
	/* a name the module does not export keeps its mark for the lookup */
	if(snprintf(full, sizeof(full), "%s.%s",
		    ref->components[0].name + strlen(ASN1F_BODY_VALUE),
		    ref->components[1].name) < (int)sizeof(full)
	   && asn1f_body_name_unexported(arg->asn, full))
		return;
	t = asn1p_ref_new(0, ref->module);
	assert(t);
	/* RLT_UNKNOWN: the kind of the name, which a clone checks */
	ret = asn1p_ref_add_component(t,
		ref->components[0].name + strlen(ASN1F_BODY_VALUE), RLT_UNKNOWN);
	assert(!ret);
	free(ref->components[0].name);
	ref->components[0] = t->components[0];
	t->comp_count = 0;
	asn1p_ref_free(t);
}

/*
 * Undo ASN1F_BODY_VALUE. In a value of an integer or enumerated type a name
 * which is one of the identifiers of the type is that identifier, not a
 * value reference (X.680 19.12, 20.11); else it is the value of that name of
 * the module of the body.
 */
static void
bv_typed_reference(arg_t *arg, asn1p_expr_t *type_expr, asn1p_ref_t *ref) {
	const size_t len = strlen(ASN1F_BODY_VALUE);
	asn1p_expr_t *m;

	if(ref->comp_count != 2
	   || strncmp(ref->components[0].name, ASN1F_BODY_VALUE, len))
		return;

	if(type_expr && (type_expr->expr_type == ASN_BASIC_INTEGER
			 || type_expr->expr_type == ASN_BASIC_ENUMERATED)) {
		TQ_FOR(m, &(type_expr->members), next) {
			if(m->expr_type == A1TC_UNIVERVAL && m->Identifier
			   && !strcmp(m->Identifier, ref->components[1].name)) {
				free(ref->components[0].name);
				ref->components[0] = ref->components[1];
				ref->comp_count = 1;
				return;
			}
		}
	}

	bv_set_module(arg, ref);
}

static void
body_value_reference(arg_t *arg, asn1p_expr_t *expr, asn1p_ref_t *ref) {
	if(ref->comp_count == 2
	   && !strncmp(ref->components[0].name, ASN1F_BODY_VALUE,
		       strlen(ASN1F_BODY_VALUE)))
		bv_typed_reference(arg, asn1f_find_terminal_type(arg, expr), ref);
}

/*
 * DEFAULT values of a parameterized object set body used from another module
 * (row 732).  In the instance text a name written in the body which means
 * another value in the using module is marked ASN1F_BODY_VALUE with the
 * body's module (a name of an actual parameter is not, X.683 9.8).  Inside
 * "{ ... }" and "identifier : Value" the type tells whether the name is an
 * identifier of the type or a value reference; a reference is replaced by the
 * notation of the value of the module of the body, where that differs from the
 * value the name has in the using module.
 */
typedef struct {
	char *buf;
	size_t len;
} bv_text_t;

#define BV_MAX_DEPTH 16

static int bv_walk(arg_t *arg, asn1p_expr_t *te, asn1p_expr_t *term,
		   const char *p, const char *e, asn1p_module_t *dm,
		   int depth, bv_text_t *out);
static int bv_render_value(arg_t *arg, const asn1p_value_t *v,
			   asn1p_expr_t *te, asn1p_expr_t *term,
			   asn1p_module_t *dm, int depth, bv_text_t *out);

static void
bv_put(bv_text_t *out, const char *s, size_t n) {
	char *b = realloc(out->buf, out->len + n + 1);
	assert(b);
	memcpy(b + out->len, s, n);
	out->buf = b;
	out->len += n;
	b[out->len] = '\0';
}

static void
bv_puts(bv_text_t *out, const char *s) {
	bv_put(out, s, strlen(s));
}

static int
bv_isident(int c) {
	return isalnum(c) || c == '-';
}

/* The end of the white space and comments at p */
static const char *
bv_space(const char *p, const char *e) {
	for(;;) {
		while(p < e && isspace((unsigned char)*p)) p++;
		if(e - p >= 2 && p[0] == '-' && p[1] == '-') {
			for(p += 2; p < e && *p != '\n'; p++) {
				if(e - p >= 2 && p[0] == '-' && p[1] == '-') {
					p += 2;
					break;
				}
			}
		} else if(e - p >= 2 && p[0] == '/' && p[1] == '*') {
			for(p += 2; p < e; p++) {
				if(e - p >= 2 && p[0] == '*' && p[1] == '/') {
					p += 2;
					break;
				}
			}
		} else {
			return p;
		}
	}
}

/* The first of the characters of (stop) at the top level of p .. e, or e */
static const char *
bv_find(const char *p, const char *e, const char *stop) {
	int depth = 0;
	while(p < e) {
		const char *q = bv_space(p, e);
		if(q != p) {
			/* white space is a separator of its own */
			if(!depth && strchr(stop, ' ')) return p;
			p = q;
			continue;
		}
		if(!depth && strchr(stop, *p)) return p;
		if(*p == '"' || *p == '\'') {
			const char quote = *p++;
			while(p < e && *p != quote) p++;
		} else if(*p == '{' || *p == '(') {
			depth++;
		} else if(*p == '}' || *p == ')') {
			depth--;
		}
		if(p < e) p++;
	}
	return e;
}

/*
 * A value reference at p: the name, perhaps marked.  Returns its end, or NULL;
 * *mod is the module of the mark, else unchanged.
 */
static const char *
bv_name(arg_t *arg, const char *p, const char *e, char *name, size_t size,
	asn1p_module_t **mod) {
	const size_t mark = strlen(ASN1F_BODY_VALUE);
	const char *q;

	if((size_t)(e - p) > mark && !memcmp(p, ASN1F_BODY_VALUE, mark)) {
		asn1p_module_t *m;
		const char *dot;
		p += mark;
		dot = memchr(p, '.', e - p);
		if(!dot) return NULL;
		TQ_FOR(m, &(arg->asn->modules), mod_next) {
			if(strlen(m->ModuleName) == (size_t)(dot - p)
			   && !memcmp(m->ModuleName, p, dot - p))
				break;
		}
		if(!m) return NULL;
		*mod = m;
		p = dot + 1;
	}
	if(p >= e || !islower((unsigned char)*p)) return NULL;
	for(q = p; q < e && bv_isident((unsigned char)*q); q++) ;
	if((size_t)(q - p) >= size) return NULL;
	memcpy(name, p, q - p);
	name[q - p] = '\0';
	return q;
}

static asn1p_expr_t *
bv_member(asn1p_expr_t *type, const char *name) {
	asn1p_expr_t *m, *f;
	TQ_FOR(m, &(type->members), next) {
		if(m->Identifier) {
			if(!strcmp(m->Identifier, name)) return m;
		} else if((f = bv_member(m, name))) {
			return f;
		}
	}
	return NULL;
}

static asn1p_expr_t *
bv_terminal(arg_t *arg, asn1p_expr_t *te) {
	if(!te) return NULL;
	if(!te->module) return asn1f_find_terminal_type(arg, te);
	return WITH_MODULE(te->module, asn1f_find_terminal_type(arg, te));
}

/* The value assignment that the name means in the module */
static asn1p_expr_t *
bv_lookup(arg_t *arg, asn1p_module_t *mod, const char *name) {
	asn1p_module_t *from = asn1f_lookup_in_module(mod, name)
		? mod : asn1f_lookup_in_imports(arg, mod, name);
	asn1p_expr_t *v = from ? asn1f_lookup_in_module(from, name) : NULL;
	return v && v->meta_type == AMT_VALUE && v->expr_type != A1TC_UNIVERVAL
		&& !v->lhs_params && v->value ? v : NULL;
}

/* The module whose names the generator reads in the DEFAULT of the member */
static asn1p_module_t *
bv_user(arg_t *arg) {
	return arg->expr->module ? arg->expr->module : arg->mod;
}

static int
bv_group_a(asn1p_expr_type_e t) {
	return t == ASN_STRING_UTF8String || t == ASN_STRING_NumericString
	    || t == ASN_STRING_PrintableString || t == ASN_STRING_IA5String
	    || t == ASN_STRING_VisibleString || t == ASN_STRING_ISO646String
	    || t == ASN_STRING_UniversalString || t == ASN_STRING_BMPString;
}

/* The notation of the value (name) of the module (mod), for the type */
static int
bv_render_name(arg_t *arg, asn1p_module_t *mod, const char *name,
	       asn1p_expr_t *term, int depth, bv_text_t *out) {
	asn1p_expr_t *v = bv_lookup(arg, mod, name);
	asn1p_expr_t *vterm = bv_terminal(arg, v);

	if(!vterm || depth > BV_MAX_DEPTH) return -1;
	/*
	 * A value of another type is not one the generator takes, nor one of
	 * a constructed or ENUMERATED type which is not identical (X.680
	 * C.4.1).  Character strings of group A map to one another (C.5).
	 */
	if(vterm->expr_type != term->expr_type
	   && !(bv_group_a(vterm->expr_type) && bv_group_a(term->expr_type)))
		return -1;
	if((term->expr_type == ASN_CONSTR_SEQUENCE
	    || term->expr_type == ASN_CONSTR_SET
	    || term->expr_type == ASN_CONSTR_SEQUENCE_OF
	    || term->expr_type == ASN_CONSTR_SET_OF
	    || term->expr_type == ASN_CONSTR_CHOICE
	    || term->expr_type == ASN_BASIC_ENUMERATED)
	   && vterm != term && !asn1f_identical_types(arg, term, vterm))
		return -1;
	return bv_render_value(arg, v->value, v, term, v->module, depth + 1,
			       out);
}

static int
bv_render_value(arg_t *arg, const asn1p_value_t *v, asn1p_expr_t *te,
		asn1p_expr_t *term, asn1p_module_t *dm, int depth,
		bv_text_t *out) {
	asn1p_expr_t *m;
	char tmp[64];

	if(!v || depth > BV_MAX_DEPTH) return -1;
	switch(v->type) {
	case ATV_INTEGER:
		if(term->expr_type == ASN_BASIC_ENUMERATED) {
			TQ_FOR(m, &(term->members), next) {
				if(m->expr_type == A1TC_UNIVERVAL && m->value
				   && m->value->type == ATV_INTEGER
				   && m->value->value.v_integer == v->value.v_integer) {
					bv_puts(out, m->Identifier);
					return 0;
				}
			}
			return -1;
		}
		bv_puts(out, asn1p_itoa(v->value.v_integer));
		return 0;
	case ATV_TRUE: bv_puts(out, "TRUE"); return 0;
	case ATV_FALSE: bv_puts(out, "FALSE"); return 0;
	case ATV_NULL: bv_puts(out, "NULL"); return 0;
	case ATV_STRING: {
		const char *s = (const char *)v->value.string.buf;
		int i;
		bv_puts(out, "\"");
		for(i = 0; i < v->value.string.size; i++) {
			if(!s[i] || strchr("\n\v\f\r", s[i])) return -1;
			bv_put(out, s + i, 1);
			if(s[i] == '"') bv_put(out, s + i, 1);
		}
		bv_puts(out, "\"");
		return 0;
	}
	case ATV_BITVECTOR: {
		int i;
		bv_puts(out, "'");
		for(i = 0; i < v->value.binary_vector.size_in_bits; i++)
			bv_puts(out, (v->value.binary_vector.bits[i >> 3]
				      & (0x80 >> (i & 7))) ? "1" : "0");
		bv_puts(out, "'B");
		return 0;
	}
	case ATV_REAL:
		if(v->real_text) {
			bv_puts(out, v->real_text);
		} else if(isnan(v->value.v_double)) {
			bv_puts(out, "NOT-A-NUMBER");
		} else if(isinf(v->value.v_double)) {
			bv_puts(out, v->value.v_double < 0 ? "MINUS-INFINITY"
							   : "PLUS-INFINITY");
		} else {
			snprintf(tmp, sizeof(tmp), "%.17g", v->value.v_double);
			bv_puts(out, tmp);
		}
		return 0;
	case ATV_REFERENCED: {
		const asn1p_ref_t *ref = v->value.reference;
		const char *name = ref->components[ref->comp_count - 1].name;
		asn1p_module_t *mod = dm;
		if(ref->comp_count == 1
		   && (term->expr_type == ASN_BASIC_INTEGER
		       || term->expr_type == ASN_BASIC_ENUMERATED)
		   && bv_member(term, name)) {
			bv_puts(out, name);
			return 0;
		}
		if(ref->comp_count == 2) {
			TQ_FOR(mod, &(arg->asn->modules), mod_next) {
				if(!strcmp(mod->ModuleName, ref->components[0].name))
					break;
			}
		} else if(ref->comp_count != 1) {
			return -1;
		}
		return mod ? bv_render_name(arg, mod, name, term, depth, out) : -1;
	}
	case ATV_UNPARSED: {
		const char *s = (const char *)v->value.string.buf;
		if(term->expr_type & ASN_STRING_MASK) {
			/* a CharacterStringList is one string (X.680 41.8) */
			asn1p_value_t *cs = asn1f_charlist_value(arg->asn,
				arg->ns, v->unparsed_module ? v->unparsed_module : dm,
				te, v, term->expr_type);
			int ret = cs && cs->type == ATV_STRING
				? bv_render_value(arg, cs, te, term, dm,
						  depth + 1, out)
				: -1;
			asn1p_value_free(cs);
			return ret;
		}
		return bv_walk(arg, te, term, s, s + strlen(s),
			       v->unparsed_module ? v->unparsed_module : dm,
			       depth + 1, out);
	}
	case ATV_CHOICE_IDENTIFIER:
		m = bv_member(term, v->value.choice_identifier.identifier);
		if(!m) return -1;
		bv_puts(out, m->Identifier);
		bv_puts(out, " : ");
		return bv_render_value(arg, v->value.choice_identifier.value, m,
				       bv_terminal(arg, m), dm, depth + 1, out);
	default:
		return -1;
	}
}

/*
 * A name where a value of the type is written: a value reference unless it is
 * an identifier of the type.
 */
static void
bv_reference(arg_t *arg, asn1p_expr_t *term, const char *name,
	     asn1p_module_t *mod, asn1p_module_t *dm, int depth,
	     bv_text_t *out) {
	bv_text_t body = { NULL, 0 }, user = { NULL, 0 };

	/* X.680 19.12, 20.11: an identifier of the type stays one */
	if(((term->expr_type == ASN_BASIC_INTEGER
	     || term->expr_type == ASN_BASIC_ENUMERATED)
	    && bv_member(term, name))
	   || !mod || bv_render_name(arg, mod, name, term, depth, &body)) {
		bv_puts(out, name);
	} else if(dm) {
		/* inside a value of the body's module: all of it is written */
		bv_put(out, body.buf, body.len);
	} else if(!bv_render_name(arg, bv_user(arg), name, term, depth, &user)
		  && !strcmp(user.buf, body.buf)) {
		bv_puts(out, name);
	} else {
		bv_put(out, body.buf, body.len);
	}
	free(body.buf);
	free(user.buf);
}

/* The arcs that a name in an OBJECT IDENTIFIER value stands for, in (mod) */
static int
bv_arcs(arg_t *arg, asn1p_module_t *mod, const char *name, int relative,
	int first, int depth, bv_text_t *out) {
	asn1p_expr_t *v = bv_lookup(arg, mod, name);
	asn1p_expr_t *vterm = bv_terminal(arg, v);
	bv_text_t t = { NULL, 0 };
	char *s, *e;

	if(!vterm) return -1;
	if(vterm->expr_type == ASN_BASIC_INTEGER)
		return bv_render_name(arg, mod, name, vterm, depth, out);
	if(vterm->expr_type != ASN_BASIC_RELATIVE_OID
	   && !(vterm->expr_type == ASN_BASIC_OBJECT_IDENTIFIER
		&& first && !relative))
		return -1;
	if(bv_render_name(arg, mod, name, vterm, depth, &t)) {
		free(t.buf);
		return -1;
	}
	s = t.buf ? strchr(t.buf, '{') : NULL;
	e = t.buf ? strrchr(t.buf, '}') : NULL;
	if(!s || !e || e < s) {
		free(t.buf);
		return -1;
	}
	for(s++; s < e && isspace((unsigned char)*s); s++) ;
	while(e > s && isspace((unsigned char)e[-1])) e--;
	bv_put(out, s, e - s);
	free(t.buf);
	return 0;
}

/* ObjIdComponents (X.680 32.3), p .. e being the inside of the braces */
static void
bv_oid(arg_t *arg, const char *p, const char *e, int relative,
       asn1p_module_t *dm, int depth, bv_text_t *out) {
	static asn1p_expr_t integer;
	int first = 1;

	integer.expr_type = ASN_BASIC_INTEGER;
	while(p < e) {
		asn1p_module_t *mod = dm;
		char name[128];
		const char *q = bv_space(p, e);
		const char *n;

		bv_put(out, p, q - p);
		p = q;
		if(p >= e) break;
		n = bv_name(arg, p, e, name, sizeof(name), &mod);
		if(!n) {	/* a number, or not understood */
			q = bv_find(p, e, " ");
			if(q == p) q = p + 1;
			bv_put(out, p, q - p);
			p = q;
			first = 0;
			continue;
		}
		q = bv_space(n, e);
		if(q < e && *q == '(') {	/* NameAndNumberForm */
			char inner[128];
			asn1p_module_t *imod = dm;
			const char *i = bv_space(q + 1, e);
			const char *ie = bv_name(arg, i, e, inner, sizeof(inner),
						 &imod);
			bv_puts(out, name);
			bv_put(out, n, i - n);
			if(ie) {
				bv_reference(arg, &integer, inner, imod, dm, depth,
					     out);
				i = ie;
			}
			q = bv_find(i, e, ")");
			if(q < e) q++;
			bv_put(out, i, q - i);
			p = q;
		} else {
			bv_text_t body = { NULL, 0 }, user = { NULL, 0 };
			int root = first && !relative
				&& (!strcmp(name, "itu-t") || !strcmp(name, "ccitt")
				    || !strcmp(name, "iso")
				    || !strcmp(name, "joint-iso-itu-t")
				    || !strcmp(name, "joint-iso-ccitt"));
			/* X.680 32.8: the X.660 identifier wins */
			if(root || !mod
			   || bv_arcs(arg, mod, name, relative, first, depth, &body))
				bv_puts(out, name);
			else if(!dm
				&& !bv_arcs(arg, bv_user(arg), name, relative, first,
					    depth, &user)
				&& !strcmp(user.buf, body.buf))
				bv_puts(out, name);
			else
				bv_put(out, body.buf, body.len);
			free(body.buf);
			free(user.buf);
			p = n;
		}
		first = 0;
	}
}

/* The value notation p .. e of a value of the type (te) */
static int
bv_walk(arg_t *arg, asn1p_expr_t *te, asn1p_expr_t *term, const char *p,
	const char *e, asn1p_module_t *dm, int depth, bv_text_t *out) {
	asn1p_module_t *mod = dm;
	char name[128];
	const char *q, *n, *end;
	asn1p_expr_type_e t;

	(void)te;
	if(!term || depth > BV_MAX_DEPTH) return -1;
	t = term->expr_type;
	q = bv_space(p, e);
	bv_put(out, p, q - p);
	p = q;
	for(end = e; end > p && isspace((unsigned char)end[-1]); end--) ;

	if(p < end && *p == '{') {
		const char *close = bv_find(p + 1, end, "}");
		const char *s = p + 1;
		bv_put(out, p, 1);
		if(t == ASN_BASIC_OBJECT_IDENTIFIER
		   || t == ASN_BASIC_RELATIVE_OID) {
			bv_oid(arg, s, close, t == ASN_BASIC_RELATIVE_OID, dm,
			       depth, out);
			s = close;
		} else if(t != ASN_CONSTR_SEQUENCE && t != ASN_CONSTR_SET
			  && t != ASN_CONSTR_SEQUENCE_OF && t != ASN_CONSTR_SET_OF
			  && !(t & ASN_STRING_MASK)) {
			/* named bits are identifiers; REAL takes numbers only */
			bv_put(out, s, close - s);
			s = close;
		}
		while(s < close) {
			const char *comma = bv_find(s, close, ",");
			const char *v = bv_space(s, comma);
			asn1p_expr_t *m = NULL;
			char id[128];
			asn1p_module_t *none = NULL;

			n = bv_name(arg, v, comma, id, sizeof(id), &none);
			if(t == ASN_CONSTR_SEQUENCE || t == ASN_CONSTR_SET) {
				/* NamedValue: the identifier is not a reference */
				m = n ? bv_member(term, id) : NULL;
			} else if(t == ASN_CONSTR_SEQUENCE_OF
				  || t == ASN_CONSTR_SET_OF) {
				m = TQ_FIRST(&term->members);
				if(!(m && n && m->Identifier
				     && !strcmp(m->Identifier, id)
				     && bv_space(n, comma) > n
				     && bv_space(n, comma) < comma))
					n = v;
			} else {
				m = term;	/* CharacterStringList */
				n = v;
			}
			if(m && n) {
				bv_put(out, s, v - s);
				if(n != v) {
					bv_puts(out, id);
					v = n;
				}
				if(bv_walk(arg, m, m == term ? term
						: bv_terminal(arg, m),
					   v, comma, dm, depth + 1, out))
					return -1;
			} else {
				bv_put(out, s, comma - s);
			}
			if(comma < close) bv_put(out, comma++, 1);
			s = comma;
		}
		bv_put(out, s, e - s);
		return 0;
	}

	n = bv_name(arg, p, end, name, sizeof(name), &mod);
	if(n && n == end) {
		bv_reference(arg, term, name, mod, dm, depth, out);
		bv_put(out, end, e - end);
		return 0;
	}
	if(n && t == ASN_CONSTR_CHOICE) {
		q = bv_space(n, end);
		if(q < end && *q == ':') {
			asn1p_expr_t *m = bv_member(term, name);
			if(m) {
				bv_puts(out, name);
				bv_put(out, n, q + 1 - n);
				return bv_walk(arg, m, bv_terminal(arg, m), q + 1, e,
					       dm, depth + 1, out);
			}
		}
	}
	bv_put(out, p, e - p);
	return 0;
}

/* Remove the marks that are left: the name means what it did before */
static void
bv_unmark(char *text) {
	char *at;
	while((at = strstr(text, ASN1F_BODY_VALUE))) {
		char *dot = strchr(at, '.');
		if(!dot) break;
		memmove(at, dot + 1, strlen(dot + 1) + 1);
	}
}

static void
bv_value(arg_t *arg, asn1p_expr_t *te, asn1p_value_t *v, int depth) {
	asn1p_expr_t *term = bv_terminal(arg, te);

	if(!v || depth > BV_MAX_DEPTH) return;
	if(v->type == ATV_CHOICE_IDENTIFIER) {
		asn1p_value_t *inner = v->value.choice_identifier.value;
		asn1p_expr_t *m = term
			? bv_member(term, v->value.choice_identifier.identifier)
			: NULL;
		if(!inner) return;
		if(inner->type == ATV_REFERENCED) {
			const asn1p_ref_t *ref = inner->value.reference;
			asn1p_expr_t *mt = m ? bv_terminal(arg, m) : NULL;
			const size_t len = strlen(ASN1F_BODY_VALUE);
			if(ref->comp_count == 2
			   && !strncmp(ref->components[0].name, ASN1F_BODY_VALUE, len)) {
				asn1p_ref_t *r = inner->value.reference;
				if(mt && (mt->expr_type == ASN_BASIC_INTEGER
					  || mt->expr_type == ASN_BASIC_ENUMERATED)
				   && bv_member(mt, r->components[1].name)) {
					/* X.680 19.12, 20.11 */
					free(r->components[0].name);
					r->components[0] = r->components[1];
					r->comp_count = 1;
				} else {
					bv_set_module(arg, r);
				}
			}
		} else {
			bv_value(arg, m, inner, depth + 1);
		}
	} else if(v->type == ATV_UNPARSED && v->value.string.buf
		  && strstr((char *)v->value.string.buf, ASN1F_BODY_VALUE)) {
		const char *s = (const char *)v->value.string.buf;
		bv_text_t out = { NULL, 0 };
		if(!term || bv_walk(arg, te, term, s, s + strlen(s), NULL, 0,
				    &out)) {
			free(out.buf);
			out.buf = strdup(s);
			assert(out.buf);
		}
		bv_unmark(out.buf);
		free(v->value.string.buf);
		v->value.string.buf = (uint8_t *)out.buf;
		v->value.string.size = strlen(out.buf);
		if(v->source_text) {
			free(v->source_text);
			v->source_text = NULL;
		}
	}
}

/*
 * In a type: the value of a named number or named bit and a value name in a
 * constraint are references, so a mark is just the module of the name.
 * DEFAULT values are resolved with their types (asn1f_resolve_body_values()).
 */
static void
bv_set_value(arg_t *arg, asn1p_expr_t *type, asn1p_value_t *v) {
	if(!v) return;
	if(v->type == ATV_REFERENCED) {
		asn1p_ref_t *ref = v->value.reference;
		if(ref->comp_count == 2
		   && !strncmp(ref->components[0].name, ASN1F_BODY_VALUE,
			       strlen(ASN1F_BODY_VALUE))) {
			/* an identifier of the constrained type (X.680 19.12) */
			if(type)
				bv_typed_reference(arg, bv_terminal(arg, type), ref);
			else
				bv_set_module(arg, ref);
		}
	} else if(v->type == ATV_TYPE) {
		asn1f_set_body_modules(arg, v->value.v_type);
	} else if(v->type == ATV_UNPARSED && v->value.string.buf
		  && strstr((char *)v->value.string.buf, ASN1F_BODY_VALUE)) {
		bv_unmark((char *)v->value.string.buf);
		v->value.string.size = strlen((char *)v->value.string.buf);
	}
}

static void
bv_set_constraint(arg_t *arg, asn1p_expr_t *type, asn1p_constraint_t *ct) {
	size_t i;
	if(!ct) return;
	/* the values of an inner constraint are not of the type itself */
	if(ct->type == ACT_CT_SIZE || ct->type == ACT_CT_WCOMP
	   || ct->type == ACT_CT_WCOMPS)
		type = NULL;
	bv_set_value(arg, NULL, ct->containedSubtype);
	bv_set_value(arg, type, ct->value);
	bv_set_value(arg, type, ct->range_start);
	bv_set_value(arg, type, ct->range_stop);
	for(i = 0; i < ct->el_count; i++)
		bv_set_constraint(arg, type, ct->elements[i]);
}

void
asn1f_set_body_modules(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_expr_t *m;
	if(expr->expr_type == A1TC_UNIVERVAL
	   || (expr->meta_type == AMT_VALUE && expr->value))
		bv_set_value(arg, NULL, expr->value);
	bv_set_constraint(arg, expr, expr->constraints);
	TQ_FOR(m, &(expr->members), next)
		asn1f_set_body_modules(arg, m);
	/* the actual parameters of a parameterized reference */
	if(expr->rhs_pspecs && !(expr->_mark & TM_PSPECS_INHERITED)) {
		TQ_FOR(m, &(expr->rhs_pspecs->members), next)
			asn1f_set_body_modules(arg, m);
	}
}

int
asn1f_resolve_body_setting(arg_t *arg, asn1p_expr_t *type, asn1p_value_t *v) {
	if(!v) return 0;
	if(v->type == ATV_REFERENCED)
		bv_typed_reference(arg, bv_terminal(arg, type), v->value.reference);
	else
		bv_value(arg, type, v, 0);
	return 0;
}

int
asn1f_resolve_body_values(arg_t *arg) {
	bv_value(arg, arg->expr, arg->expr->marker.default_value, 0);
	return 0;
}

/*
 * Dereference DEFAULT values
 */
int
asn1f_fix_dereference_defaults_ex(arg_t *arg, const char *param_of,
                                  const char *param_gov) {
	asn1p_expr_t *expr = arg->expr;
	int r_value = 0;

	if(expr->marker.default_value) {
		arg_t tmparg = *arg;
		/*
		 * Here too: the actual parameter of a parameterized type written
		 * in the body is fixed with the type's specialization.
		 */
		bv_value(arg, expr, expr->marker.default_value, 0);
		if(expr->marker.default_value->type == ATV_REFERENCED)
			body_value_reference(arg, expr,
				expr->marker.default_value->value.reference);
		if(real_literal_for_other_type(arg, expr, expr->marker.default_value))
			return -1;
		if(expr->marker.default_value->type == ATV_UNPARSED
		   && !(expr->_mark & TM_OID_CHECKED)) {
			asn1p_expr_t *type_expr = asn1f_find_terminal_type(arg, expr);
			if(type_expr
			   && type_expr->expr_type == ASN_BASIC_OBJECT_IDENTIFIER) {
				expr->_mark |= TM_OID_CHECKED;
				if(asn1f_check_oid_value_who(
					   arg, expr->marker.default_value,
					   expr->_lineno,
					   "DEFAULT of member "))
					return -1;
			} else if(type_expr
				  && type_expr->expr_type == ASN_BASIC_RELATIVE_OID) {
				expr->_mark |= TM_OID_CHECKED;
				if(asn1f_check_roid_value_who(
					   arg, expr->marker.default_value,
					   expr->_lineno,
					   "DEFAULT of member "))
					return -1;
			}
		}
		asn1p_expr_t tmpexpr = *expr;

		/*
		 * The value of an enumerated type is an identifier (X.680 20.8,
		 * 25.12); a number is not one, even that of an enumerator. The
		 * name is turned into its number by the dereference below, so
		 * a number written here is still a literal.
		 */
		if(expr->marker.default_value->type == ATV_INTEGER
		   && !expr->marker.default_value->enum_name) {
			asn1p_expr_t *tt = asn1f_find_terminal_type(arg, expr);
			if(tt && tt->expr_type == ASN_BASIC_ENUMERATED) {
				if(param_of) {
					FATAL("The actual parameter %s for \"%s\" of \"%s\" at line %d "
						"is not a value of its governor %s (X.683 8.12, X.680 20.8)",
						asn1f_printable_value(expr->marker.default_value),
						expr->Identifier ? expr->Identifier : "?",
						param_of, expr->_lineno,
						param_gov ? param_gov : "ENUMERATED");
				} else {
					FATAL("The DEFAULT %s of \"%s\" at line %d is not a "
						"value of its ENUMERATED type: an enumerator "
						"name (X.680 25.12, 20.8)",
						asn1f_printable_value(expr->marker.default_value),
						expr->Identifier ? expr->Identifier : "?",
						expr->_lineno);
				}
				expr->_mark |= TM_BROKEN;	/* said */
				return -1;
			}
		}

		switch(expr->marker.default_value->type) {
		default:
			return r_value;
		case ATV_REFERENCED:
			break;
		}
		/* "DEFAULT obj" of an object field is an object, no value
		 * (X.681 9.10): asn1f_check_class_object() looks it up */
		if(expr->expr_type == A1TC_CLASSFIELD_OFS)
			return r_value;


		if(expr->expr_type == A1TC_CLASSFIELD_FTVFS) {
			asn1p_expr_t *child = TQ_FIRST(&expr->members);
			int ret;
			assert(child);
			assert(child->marker.default_value == 0);
			tmparg.expr = child;
			child->marker.default_value=expr->marker.default_value;
			ret = asn1f_fix_dereference_defaults(&tmparg);
			expr->marker.default_value = child->marker.default_value;
			child->marker.default_value = 0; /* ULB: trying to ensure there isn't another pointer to the same value object */
			if(ret == 0) return 0;	/* Finished */
		}

		tmparg.expr = &tmpexpr;
		tmpexpr.meta_type = AMT_VALUE;
		tmpexpr.marker.default_value = 0;
		tmpexpr.value = expr->marker.default_value;
		if(asn1f_value_resolve(&tmparg, &tmpexpr, 0))
			r_value = -1;
		expr->marker.default_value = tmpexpr.value;
	}

	return r_value;
}

int
asn1f_fix_dereference_defaults(arg_t *arg) {
	return asn1f_fix_dereference_defaults_ex(arg, NULL, NULL);
}

