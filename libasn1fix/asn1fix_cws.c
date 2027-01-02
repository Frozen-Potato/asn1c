#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include <asn1_buffer.h>
#include "asn1fix_internal.h"
#include "asn1fix_cws.h"
#include "asn1fix_retrieve.h"
#include "asn1fix_objfield.h"
#include "asn1fix_param.h"
#include <asn1print.h>

static int _asn1f_parse_class_object_data(arg_t *, asn1p_expr_t *eclass,
		struct asn1p_ioc_row_s *row, asn1p_wsyntx_t *syntax,
		const uint8_t *buf, const uint8_t *bend,
		int optional_mode, const uint8_t **newpos, int counter, ptrdiff_t written);
extern arg_t a1f_replace_me_with_proper_interface_arg;
static void _asn1f_unmark_body_values(asn1p_t *asn, char *text);
static char *_asn1f_unglue_comments(const char *t, size_t len);
static char *_asn1f_unglue_names(arg_t *arg, asn1p_expr_t *pset,
                                asn1p_module_t *pmod, const char *t,
                                size_t len);
static int _asn1f_class_literal(arg_t *arg, asn1p_module_t *mod,
                                const asn1p_expr_t *pset, const char *word);
static void _asn1f_unmark_body_types(asn1p_t *asn, char *text, int all);
static void _asn1f_type_marks(arg_t *arg, asn1p_expr_t *expr);
/* before an actual parameter written as "M.name" (_asn1f_tell_actual) */
#define ASN1F_ACTUAL_VALUE "Asn1cActualValue-"
static int _asn1f_assign_cell_value(arg_t *arg, struct asn1p_ioc_cell_s *cell, const uint8_t *buf, const uint8_t *bend, int counter, const asn1p_value_t *dflt);

/* A type whose keyword alone is no type: it takes a body (X.680 25, 26, 27, 28, 29). */
static int
_asn1f_cell_inline_composite(asn1p_expr_type_e t) {
	return t == ASN_CONSTR_SEQUENCE || t == ASN_CONSTR_SET
	    || t == ASN_CONSTR_CHOICE || t == ASN_CONSTR_SEQUENCE_OF
	    || t == ASN_CONSTR_SET_OF;
}
static int _asn1f_field_has_class_type(arg_t *arg, const asn1p_expr_t *field);
static int _asn1f_isident(int c);
static void _asn1f_blank_comments(char *t);
static char *_asn1f_canonical_text(const char *t);
static const uint8_t *_asn1f_skip_space(const uint8_t *p, const uint8_t *bend);
static size_t _asn1f_lex_end(const char *t, size_t len, size_t i);
static int _asn1f_takes_links(const asn1p_constraint_t *ct);
static asn1p_expr_t *_asn1f_class_named(arg_t *arg, asn1p_module_t *mod,
        asn1p_expr_t *expr);
static int _asn1f_text_add(char **out, size_t *len, const char *t, size_t n);
static asn1p_expr_t *_asn1f_setting_symbol(arg_t *arg, const char *name);
static int _asn1f_check_setting_only(arg_t *arg, struct asn1p_ioc_cell_s *cell, const uint8_t *buf, const uint8_t *bend);
static int _asn1f_parse_object_text(arg_t *, asn1p_expr_t *eclass,
		struct asn1p_ioc_row_s *row, const uint8_t *buf,
		const uint8_t *bend, int counter);
static int _asn1f_check_setting_names(arg_t *arg, struct asn1p_ioc_cell_s *cell, int kind, const uint8_t *buf, const uint8_t *bend);
static int _asn1f_setting_due(const asn1p_wsyntx_t *syntax,
		const asn1p_wsyntx_chunk_t *field);
static asn1p_wsyntx_chunk_t *asn1f_next_literal_chunk(asn1p_wsyntx_t *root, asn1p_wsyntx_t *syntax, asn1p_wsyntx_chunk_t *chunk, const uint8_t *buf, const uint8_t *bend);
int asn1f_cells_as_written;

static int _asn1f_cell_type_constraints(arg_t *arg, asn1p_expr_t *expr);
static int _asn1f_hoist_cell_type(arg_t *arg, asn1p_expr_t *expr);
static asn1p_expr_t *_asn1f_find_pset(arg_t *arg, asn1p_module_t *from, const char *name, size_t len, asn1p_module_t **pmod);
static void _asn1f_pset_body(const asn1p_expr_t *pset, const char **btxt, size_t *blen);
static char *_asn1f_pset_instantiate(arg_t *arg, asn1p_expr_t *pset,
                                     asn1p_module_t *pmod, char **actual,
                                     asn1p_module_t *writer,
                                     const char *body, size_t blen,
                                     int qualify);
static int _asn1f_pset_param_raw(arg_t *arg, asn1p_module_t *pmod,
                                 const struct asn1p_param_s *p);
static asn1p_ioc_table_t *_ot_copy(const asn1p_ioc_table_t *t);
static const asn1p_ref_t *_objset_element_ref(const asn1p_constraint_t *ct);

/* Set while the text of an object is read again, for a check only */
static int _cell_reading_again;

/*
 * The text of an object is read more than once, so what was said about a
 * mismatch is kept: an equal one is not said again.
 */
struct mismatch_said {
	struct mismatch_said *next;
	char key[];
};
static struct mismatch_said *_mismatches_said;
int asn1f_mismatches;

void
asn1f_forget_mismatches(void) {
	while(_mismatches_said) {
		struct mismatch_said *m = _mismatches_said;
		_mismatches_said = m->next;
		free(m);
	}
	asn1f_mismatches = 0;
}

/* Is this the first time? Runs of white space count as one space */
static int
_asn1f_mismatch_is_new(const char *text) {
	struct mismatch_said *m =
		malloc(sizeof(*m) + strlen(text) + 1), *old;
	char *to;

	assert(m);
	for(to = m->key; *text; text++) {
		if(!isspace((unsigned char)*text))
			*to++ = *text;
		else if(to > m->key && to[-1] != ' ')
			*to++ = ' ';
	}
	*to = '\0';
	for(old = _mismatches_said; old; old = old->next)
		if(!strcmp(old->key, m->key)) {
			free(m);
			return 0;
		}
	m->next = _mismatches_said;
	_mismatches_said = m;
	return 1;
}

/*
 * The object (or the set which holds it) does not match the WITH SYNTAX of
 * its class (X.681 11.6): say what was expected and what is there.
 */
static void
_asn1f_mismatch(arg_t *arg, const char *expected, const char *field,
                const uint8_t *found, const uint8_t *end) {
	const char *file = arg->expr->module
		? arg->expr->module->source_file_name : "";
	char *key;
	size_t size;
	int len;

	asn1f_mismatches++;
	while(found < end && isspace(*found)) found++;
	while(end > found && isspace(end[-1])) end--;
	len = (int)(end - found);
	size = strlen(file) + strlen(arg->expr->Identifier) + strlen(expected)
		+ (field ? strlen(field) : 0) + len + 32;
	key = malloc(size);
	assert(key);
	snprintf(key, size, "%s:%d %s %s %s %.*s", file, arg->expr->_lineno,
		 arg->expr->Identifier, expected, field ? field : "", len,
		 (const char *)found);
	if(_asn1f_mismatch_is_new(key))
		FATAL("While parsing object class value %s at line %d: "
		      "Expected: %s%s%s, found: \"%.*s\"",
		      arg->expr->Identifier, arg->expr->_lineno, expected,
		      field ? " " : "", field ? field : "",
		      len > 60 ? 60 : len, (const char *)found);
	free(key);
}

int
asn1f_check_class_object(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *eclass;
	asn1p_ioc_row_t *row;
	int ret;

	if(expr->meta_type != AMT_VALUESET
	|| expr->expr_type != A1TC_REFERENCE
	|| !expr->value
	|| expr->value->type != ATV_UNPARSED) {
		return 0;
    }

	eclass = asn1f_find_terminal_type(arg, expr);
	if(!eclass
	|| eclass->meta_type != AMT_OBJECTCLASS
	|| eclass->expr_type != A1TC_CLASSDEF) {
		return 0;
	}

	row = asn1p_ioc_row_new(eclass);
	assert(row);

	_cell_reading_again++;
	ret = _asn1f_parse_object_text(arg, eclass, row,
		expr->value->value.string.buf + 1,
		expr->value->value.string.buf
			+ expr->value->value.string.size - 1,
		0);
	_cell_reading_again--;

	asn1p_ioc_row_delete(row);

	return ret;
}

/*
 * DefaultSyntax (X.681 11.5): "{" FieldSetting "," * "}", a FieldSetting being
 * a PrimitiveFieldName and its Setting. One setting for each field that is
 * not OPTIONAL and has no DEFAULT, at most one for the others, in any order.
 */
static int
_asn1f_parse_default_syntax(arg_t *arg, asn1p_expr_t *eclass,
                            struct asn1p_ioc_row_s *row, const uint8_t *buf,
                            const uint8_t *bend, int counter) {
    const uint8_t *p = buf;

    for(;;) {
        const uint8_t *start = p;
        const uint8_t *name;
        const uint8_t *val;
        const uint8_t *last = p;    /* past the last item of the setting */
        char *fname;
        size_t nlen;
        int depth = 0, in_str = 0;
        struct asn1p_ioc_cell_s *cell;

        for(; p < bend; p++) {
            if(in_str) {
                if(*p == '"') in_str = 0;
                last = p + 1;
                continue;
            }
            if(*p == '-' || *p == '/') {
                /* commas and braces in a comment (X.680 12.6) are not ours */
                const size_t end = _asn1f_lex_end((const char *)buf,
                                                  bend - buf, p - buf);
                if(buf + end != p) { p = buf + end - 1; continue; }
            }
            if(*p == '"') in_str = 1;
            else if(*p == '{' || *p == '(' || *p == '[') depth++;
            else if(*p == '}' || *p == ')' || *p == ']') depth--;
            else if(*p == ',' && depth == 0) break;
            if(!isspace(*p)) last = p + 1;
        }
        start = _asn1f_skip_space(start, p);
        if(start == p) {
            if(p == bend && p == buf) break; /* "{ }" */
            FATAL("Empty field setting in the object %s at line %d "
                  "(X.681 11.5)",
                  arg->expr->Identifier, arg->expr->_lineno);
            return -1;
        }
        if(*start != '&') {
            FATAL("Expected a field name (&name) at the start of a field "
                  "setting of the object %s of class %s at line %d, as the "
                  "class has no WITH SYNTAX (X.681 11.4, 11.5)",
                  arg->expr->Identifier, eclass->Identifier,
                  arg->expr->_lineno);
            return -1;
        }
        name = start++;
        while(start < p && (isalnum(*start) || *start == '-')) start++;
        nlen = start - name;
        fname = malloc(nlen + 1);
        assert(fname);
        memcpy(fname, name, nlen);
        fname[nlen] = '\0';
        val = start;
        cell = asn1p_ioc_row_cell_fetch(row, fname);
        if(!cell) {
            FATAL("Field %s in the object %s at line %d is not a field of "
                  "class %s (X.681 11.5)",
                  fname, arg->expr->Identifier, arg->expr->_lineno,
                  eclass->Identifier);
            free(fname);
            return -1;
        }
        if(cell->value || cell->given) {
            FATAL("Field %s is set twice in the object %s at line %d: at "
                  "most one setting for a field (X.681 11.5)",
                  fname, arg->expr->Identifier, arg->expr->_lineno);
            free(fname);
            return -1;
        }
        free(fname);
        val = _asn1f_skip_space(val, p);
        if(_asn1f_assign_cell_value(arg, cell, val, last > val ? last : val,
                                    counter, NULL))
            return -1;
        if(p == bend) break;
        p++; /* the comma */
    }

    for(size_t i = 0; i < row->columns; i++) {
        const struct asn1p_ioc_cell_s *c = &row->column[i];
        if(c->value || c->given) continue;
        if((c->field->marker.flags & EM_DEFAULT) == EM_DEFAULT
           || (c->field->marker.flags & EM_OPTIONAL) == EM_OPTIONAL)
            continue;
        FATAL("The object %s of class %s at line %d has no setting for the "
              "field %s, which is neither OPTIONAL nor DEFAULT (X.681 11.5)",
              arg->expr->Identifier, eclass->Identifier, arg->expr->_lineno,
              c->field->Identifier);
        return -1;
    }
    return 0;
}

/*
 * An object that leaves out a fixed-type value field that has a DEFAULT has
 * the default as the value of the field (X.681 9.6: "in the DEFAULT case,
 * that omission produces the following Value"; 9.7: a value of an identifier
 * field is the one the object has, a default included): the cell gets the
 * value, so the table of a set finds the object by it and a table constraint
 * on the field admits the default.
 */
static int
_asn1f_default_id_cells(arg_t *arg, struct asn1p_ioc_row_s *row,
                        int counter) {
    for(size_t i = 0; i < row->columns; i++) {
        struct asn1p_ioc_cell_s *c = &row->column[i];
        const char *txt;
        char *copy;
        int ret;
        if(c->value || c->given) continue;
        if(c->field->expr_type != A1TC_CLASSFIELD_FTVFS
           || (c->field->marker.flags & EM_DEFAULT) != EM_DEFAULT
           || !c->field->marker.default_value
           || _asn1f_field_has_class_type(arg, c->field))
            continue;
        txt = asn1f_printable_value(c->field->marker.default_value);
        copy = strdup(txt);
        assert(copy);
        ret = _asn1f_assign_cell_value(arg, c, (const uint8_t *)copy,
                                       (const uint8_t *)copy + strlen(copy),
                                       counter,
                                       c->field->marker.default_value);
        free(copy);
        if(ret) return ret;
    }
    return 0;
}

/*
 * An object that leaves out a type field that has a DEFAULT Type has the
 * default type as the type of the field (X.681 9.3 TypeOptionalitySpec, 11.5):
 * the cell gets a copy of the type, which is then used by the table and the
 * open type as if the object had written it.
 */
static int _asn1f_cell_type_constraints(arg_t *arg, asn1p_expr_t *expr);

static void
_asn1f_mark_names_home(asn1p_expr_t *expr, int depth) {
    asn1p_expr_t *m;
    if(depth > 64) return;
    expr->_mark |= TM_NAMES_HOME;
    TQ_FOR(m, &(expr->members), next)
        _asn1f_mark_names_home(m, depth + 1);
}

static int
_asn1f_default_type_cells(arg_t *arg, struct asn1p_ioc_row_s *row,
                          int counter) {
    for(size_t i = 0; i < row->columns; i++) {
        struct asn1p_ioc_cell_s *c = &row->column[i];
        const asn1p_value_t *dv;
        asn1p_expr_t *expr;
        if(c->value || c->given
           || c->field->expr_type != A1TC_CLASSFIELD_TFS
           || (c->field->marker.flags & EM_DEFAULT) != EM_DEFAULT)
            continue;
        dv = c->field->marker.default_value;
        if(!dv || dv->type != ATV_TYPE || !dv->value.v_type) continue;
        expr = asn1p_expr_clone(dv->value.v_type, 0);
        assert(expr);
        expr->_type_unique_index = counter;
        if(expr->module != arg->mod)    /* (names are the class's) */
            _asn1f_mark_names_home(expr, 0);
        free(expr->Identifier);
        if(expr->reference)
            expr->Identifier = strdup(
                expr->reference->components[expr->reference->comp_count - 1]
                    .name);
        else if(TQ_FIRST(&expr->members) || expr->constraints
                || (expr->expr_type & ASN_CONSTR_MASK))
            expr->Identifier = strdup(c->field->Identifier);
        else
            expr->Identifier = strdup(_asn1p_expr_type2string(expr->expr_type));
        assert(expr->Identifier);
        if((expr->meta_type == AMT_TYPE || expr->meta_type == AMT_TYPEREF)
           && _asn1f_cell_type_constraints(arg, expr)) {
            FATAL("Cannot process the DEFAULT type of the field %s at line %d",
                  c->field->Identifier, c->field->_lineno);
            asn1p_expr_free(expr);
            return -1;
        }
        c->value = expr;
        c->new_ref = 1;
    }
    return 0;
}

/* An object written by another module is being marked */
static int g_foreign_object;

/* Where the types of the object text being parsed were written (NULL: here) */
static asn1p_module_t *g_text_defaults;

/*
 * Blank the leading ASN1F_DEFAULTS mark of an object text, and take its
 * module.  Returns the offset of the mark, or -1.
 */
static ssize_t
_asn1f_defaults_mark(const uint8_t *buf, const uint8_t *bend,
                     size_t *mark_len) {
    const size_t skip = strlen(ASN1F_DEFAULTS);
    const uint8_t *p = buf, *e;
    while(p < bend && (isspace(*p) || *p == '{')) p++;
    if((size_t)(bend - p) <= skip || memcmp(p, ASN1F_DEFAULTS, skip))
        return -1;
    for(e = p + skip; e + 1 < bend && (e[0] != '*' || e[1] != '/'); e++) ;
    if(e + 1 >= bend) return -1;
    *mark_len = e + 2 - p;
    return p - buf;
}

static int
_asn1f_parse_object_text(arg_t *arg, asn1p_expr_t *eclass,
                         struct asn1p_ioc_row_s *row, const uint8_t *buf,
                         const uint8_t *bend, int counter) {
    int ret;
    asn1p_module_t *const outer_defaults = g_text_defaults;
    uint8_t *unmarked = NULL;
    size_t mark_len = 0;
    const ssize_t mark = _asn1f_defaults_mark(buf, bend, &mark_len);

    if(mark >= 0) {
        const size_t len = bend - buf;
        const size_t skip = strlen(ASN1F_DEFAULTS)
            + (buf[mark + strlen(ASN1F_DEFAULTS)] == '\002');
        asn1p_module_t *m;
        TQ_FOR(m, &(arg->asn->modules), mod_next)
            if(strlen(m->ModuleName) == mark_len - skip - 2
               && !memcmp(m->ModuleName, buf + mark + skip, mark_len - skip - 2))
                break;
        unmarked = malloc(len + 1);
        assert(unmarked);
        memcpy(unmarked, buf, len);
        unmarked[len] = '\0';
        memset(unmarked + mark, ' ', mark_len);
        buf = unmarked;
        bend = unmarked + len;
        g_text_defaults = m;
    }
    if(eclass->with_syntax) {
        /*
         * The words and literals of the syntax are found in a copy without
         * comments, which may stand directly against them (X.680 12.6); the
         * settings are taken from the text as written.
         */
        const size_t len = bend - buf;
        char *bare = malloc(len + 1);
        assert(bare);
        memcpy(bare, buf, len);
        bare[len] = '\0';
        asn1p_text_blank_comments(bare, len);
        const uint8_t *end = (const uint8_t *)bare;
        ret = _asn1f_parse_class_object_data(
            arg, eclass, row, eclass->with_syntax, (const uint8_t *)bare,
            (const uint8_t *)bare + len, 0, &end, counter,
            buf - (const uint8_t *)bare);
        while(ret == 0 && end < (const uint8_t *)bare + len && isspace(*end))
            end++;
        if(ret == 0 && end < (const uint8_t *)bare + len && *end) {
            _asn1f_mismatch(arg, "the end of the object", NULL,
                            buf + (end - (const uint8_t *)bare), bend);
            ret = -1;
        }
        free(bare);
    } else {
        ret = _asn1f_parse_default_syntax(arg, eclass, row, buf, bend,
                                          counter);
    }
    g_text_defaults = outer_defaults;
    free(unmarked);
    if(ret == 0)
        ret = _asn1f_default_id_cells(arg, row, counter);
    if(ret == 0)
        ret = _asn1f_default_type_cells(arg, row, counter);
    return ret;
}

/*
 * The row `from` repeats `to` and is dropped: its settings of variable-type
 * value fields, which the comparison of rows does not see, stay to be checked.
 */
static void
_asn1f_merge_settings(asn1p_ioc_row_t *to, const asn1p_ioc_row_t *from) {
    for(size_t i = 0; i < to->columns && i < from->columns; i++) {
        const char *add = from->column[i].setting;
        char *old = to->column[i].setting;
        char *both;
        size_t len;
        if(!add || (old && !strcmp(old, add))) continue;
        len = (old ? strlen(old) + 1 : 0) + strlen(add) + 1;
        both = malloc(len);
        assert(both);
        snprintf(both, len, "%s%s%s", old ? old : "", old ? "\1" : "", add);
        free(old);
        to->column[i].setting = both;
    }
}

static int
_asn1f_is_ioc_row_duplicate(asn1p_ioc_table_t *it, asn1p_ioc_row_t *row) {
    if(!it) {
        return 0;
    }

    for(size_t i = 0; i < it->rows; i++) {
        switch(asn1p_ioc_row_match(it->row[i], row)) {
        default:
        case -1:
            return -1;
        case 1:
            continue;
        case 0:
            _asn1f_merge_settings(it->row[i], row);
            asn1p_ioc_row_add_objects(it->row[i], row);
            return 1; /* Duplicate! */
        }
    }
    return 0;
}

/* A different INTEGER UNIQUE field excludes a row match. Index only
 * rows already owned by the table, never the incoming (possibly dropped)
 * row. A repeated number still needs the complete comparison. */
struct row_index {
    genhash_t *keys;
    size_t indexed;
};

static asn1c_integer_t *
row_number(const asn1p_ioc_row_t *first, const asn1p_ioc_row_t *row) {
    asn1p_expr_t *v;
    size_t key = row->columns;
    if(row->columns != first->columns) return NULL;
    for(size_t i = 0; i < row->columns; i++) {
        asn1p_expr_t *field = row->column[i].field;
        if(field != first->column[i].field) return NULL;
        if(!field->unique) continue;
        if(key != row->columns || !TQ_FIRST(&field->members)
           || TQ_FIRST(&field->members)->expr_type != ASN_BASIC_INTEGER)
            return NULL;
        key = i;
    }
    if(key == row->columns) return NULL;
    v = row->column[key].value;
    return v && v->value && v->value->type == ATV_INTEGER
               ? &v->value->value.v_integer : NULL;
}

static int
new_number(struct row_index *idx, const asn1p_ioc_table_t *it,
           const asn1p_ioc_row_t *row) {
    asn1c_integer_t *n;
    if(!idx || !idx->keys || !it->rows) return 0;
    while(idx->indexed < it->rows) {
        n = row_number(it->row[0], it->row[idx->indexed]);
        if(!n) return 0;
        asn1f_first_key(&idx->keys, n);
        if(!idx->keys) return 0;
        idx->indexed++;
    }
    n = row_number(it->row[0], row);
    return n && !genhash_get(idx->keys, n);
}

struct parse_object_key {
    struct row_index class_rows, set_rows;
    arg_t *arg;
    asn1p_expr_t *expr;   /* InformationObjectSet */
    asn1p_expr_t *eclass; /* CLASS */
    int sequence;          /* Sequence counter */
};

/*
 * Add to the IoC table if the row is unique.
 */
static int
_asn1f_add_unique_row(struct row_index *idx, arg_t *arg, asn1p_expr_t *expr, asn1p_ioc_row_t *row) {
    assert(expr->ioc_table);

    /* Look for duplicates */
    switch(new_number(idx, expr->ioc_table, row)
               ? 0 : _asn1f_is_ioc_row_duplicate(expr->ioc_table, row)) {
    case -1:
        DEBUG("Found Information Object Duplicate in %s", expr->Identifier,
              expr->_lineno);
        return -1;
    case 0:
        /* Not a duplicate */
        break;
    case 1:
        /* Proper duplicate detected; ignore */
        asn1p_ioc_row_delete(row);
        return 0;
        }

    asn1p_ioc_table_add(expr->ioc_table, row);

    return 0;
}

/*
 * Given a single blob of unparsed Information Object specification, parse it
 * into a given InformationObjectSet.
 */
static int
_asn1f_parse_object_cb(const uint8_t *buf, size_t size, void *keyp) {
    struct parse_object_key *key = keyp;
    arg_t *arg = key->arg;
    asn1p_expr_t *expr = key->expr;
    asn1p_expr_t *eclass = key->eclass;
	asn1p_ioc_row_t *row;
    int ret;

    key->sequence++;

	row = asn1p_ioc_row_new(eclass);
	assert(row);

    ret = _asn1f_parse_object_text(arg, eclass, row, buf, buf + size,
                                   key->sequence);
    if(ret) {
        LOG(ret, "Cannot parse %s of CLASS %s found at line %d",
            expr->Identifier, eclass->Identifier, expr->_lineno);
        asn1p_ioc_row_delete(row);
		return ret;
	}

    /* Add object to a CLASS. */
    if(_asn1f_add_unique_row(&key->class_rows, arg, eclass, row) != 0)
        return -1;

    /*
     * Add a copy of the object to the Information Object Set.
     */
    row = asn1p_ioc_row_new(eclass);
    assert(row);
    ret = _asn1f_parse_object_text(arg, eclass, row, buf, buf + size,
                                   key->sequence);
    assert(ret == 0);

    if(_asn1f_add_unique_row(&key->set_rows, arg, expr, row) != 0)
        return -1;

    return 0;
}

static int
_asn1f_foreach_unparsed_union(const asn1p_constraint_t *ct_union,
                              int (*process)(const uint8_t *buf, size_t size,
                                             void *key),
                              void *key) {
    assert(ct_union->type == ACT_CA_UNI);

    for(size_t j = 0; j < ct_union->el_count; j++) {
        const asn1p_constraint_t *ct2 = ct_union->elements[j];
        if(ct2->type == ACT_EL_VALUE && ct2->value->type == ATV_UNPARSED) {
            if(process
               && process(ct2->value->value.string.buf + 1,
                          ct2->value->value.string.size - 2, key)
                      != 0) {
                return -1;
            }
            continue;
        }
        return -1;
    }

    return 0;
}

static int
_asn1f_foreach_unparsed(arg_t *arg, const asn1p_constraint_t *ct,
                        int (*process)(const uint8_t *buf, size_t size,
                                       void *key),
                        void *keyp) {
    struct parse_object_key *key = keyp;
    if(!ct) return -1;

    switch(ct->type) {
    default:
        DEBUG("Constraint is of unknown type %d for CWS", ct->type);
        return -1;
    case ACT_EL_EXT:    /* ... */
        if(key) {
            asn1p_ioc_table_t *it = key->expr->ioc_table;
            if(!it->extensible) it->root_rows = it->rows;
            it->extensible = 1;
        }
        return 0;
    case ACT_CA_UNI:    /* | */
        return _asn1f_foreach_unparsed_union(ct, process, keyp);
    case ACT_CA_CSV:    /* , */
        break;
    case ACT_EL_VALUE:
        if(ct->value->type == ATV_UNPARSED) {
            if(process
               && process(ct->value->value.string.buf + 1,
                          ct->value->value.string.size - 2, key)
                      != 0) {
                return -1;
            }
        }
        return 0;
    }

    for(size_t i = 0; i < ct->el_count; i++) {
        const asn1p_constraint_t *ct1 = ct->elements[i];
        if(_asn1f_foreach_unparsed(arg, ct1, process, keyp) != 0) {
            return -1;
        }
    }

    return 0;
}

static int
_asn1f_constraint_looks_like_object_set(arg_t *arg,
                                        const asn1p_constraint_t *ct) {
    return 0 == _asn1f_foreach_unparsed(arg, ct, NULL, NULL);
}

/*
 * Object set arithmetic (X.681 12.3, X.680 50). An ObjectSetSpec that names
 * other sets or objects, or uses INTERSECTION, EXCEPT or parentheses, is
 * evaluated here on its constraint tree, before references are resolved in
 * it (asn1constraint_resolve() leaves such a set alone), into the table of
 * the set. The elements of a set are objects; two objects are the same when
 * all their fields have the same values (the rule by which a class table
 * already drops a duplicate), X.681 leaves object identity to the
 * definitions. Every operand is kept as its root rows followed by its
 * extension additions (X.680 50.5) so that the result is computed on the
 * roots and on the roots with additions as that clause says.
 */
static const asn1p_constraint_t *
_objset_find_complex(const asn1p_constraint_t *ct) {
    if(!ct) return NULL;
    switch(ct->type) {
    case ACT_CA_INT:
    case ACT_CA_EXC:
    case ACT_CA_AEX:
        return ct;
    case ACT_CA_SET:
        if(ct->el_count) return ct;
        break;
    case ACT_EL_TYPE:
        return ct;
    case ACT_EL_VALUE:
        if(ct->value && ct->value->type == ATV_REFERENCED) return ct;
        return NULL;
    default:
        break;
    }
    for(size_t i = 0; i < ct->el_count; i++) {
        const asn1p_constraint_t *c = _objset_find_complex(ct->elements[i]);
        if(c) return c;
    }
    return NULL;
}

/* Is "obj.&o" or "Set.&Os" an element here (X.681 15)? */
static int
_asn1f_takes_links(const asn1p_constraint_t *ct) {
    const asn1p_ref_t *ref = _objset_element_ref(ct);
    if(ref) {
        for(size_t i = 1; i < ref->comp_count && i <= 2; i++)
            if(ref->components[i].name[0] == '&') return 1;
    }
    for(size_t i = 0; i < ct->el_count; i++)
        if(_asn1f_takes_links(ct->elements[i])) return 1;
    return 0;
}

int
asn1f_object_set_is_arithmetic(arg_t *arg, const asn1p_constraint_t *ct) {
    asn1p_expr_t *expr = arg->expr;
    asn1p_expr_t *eclass;

    if(!ct || ct != expr->constraints) return 0;
    /* Once evaluated, the references may be resolved for the printed form;
     * not what is taken from objects, which is no name of a value or type */
    if(expr->ioc_table && expr->ioc_table->state == 2
       && !_asn1f_takes_links(ct))
        return 0;
    if(expr->meta_type != AMT_VALUESET || expr->expr_type != A1TC_REFERENCE
       || expr->value)
        return 0;
    eclass = asn1f_find_terminal_type(arg, expr);
    if(!eclass || eclass->meta_type != AMT_OBJECTCLASS
       || eclass->expr_type != A1TC_CLASSDEF)
        return 0;
    return _objset_find_complex(ct) != NULL;
}

static size_t
_ot_root_rows(const asn1p_ioc_table_t *t) {
    return t->extensible ? t->root_rows : t->rows;
}

/* The compilation of the object set being evaluated, for the references */
static arg_t *g_ot_arg;
static int _asn1f_unique_same(arg_t *arg, asn1p_expr_t *field, asn1p_expr_t *a,
                              asn1p_expr_t *b);

/*
 * Whether two rows are one object: all the fields have the same values. A
 * value reference stands for the value it is assigned (X.680 16.2), so the
 * object that names kk is the object that has the number kk stands for.
 */
static int
_ot_row_same(const asn1p_ioc_row_t *a, const asn1p_ioc_row_t *b) {
    int m;
    if(asn1p_ioc_row_numbers_differ(a, b)) return 0;
    m = asn1p_ioc_row_match(a, b);
    if(m == 0) return 1;
    if(m != 1 || !g_ot_arg) return 0;
    for(size_t i = 0; i < a->columns; i++) {
        asn1p_expr_t *va = a->column[i].value;
        asn1p_expr_t *vb = b->column[i].value;
        if(!va && !vb) {
            /* a value set is kept as text */
            const char *s = a->column[i].setting, *t = b->column[i].setting;
            if((s || t) && (!s || !t || strcmp(s, t))
               && !asn1p_ioc_cell_same_text(&a->column[i], &b->column[i]))
                return 0;
            continue;
        }
        if(!va || !vb) return 0;
        if(asn1p_expr_compare(va, vb) == 0
           || asn1p_ioc_cell_same_text(&a->column[i], &b->column[i]))
            continue;
        if(va->value && vb->value
           && (va->value->type == ATV_REFERENCED
               || vb->value->type == ATV_REFERENCED)
           && _asn1f_unique_same(g_ot_arg, a->column[i].field, va, vb))
            continue;
        return 0;
    }
    return 1;
}

/* The row of rows with the values of this one, else n */
static size_t
_ot_find(const asn1p_ioc_row_t *const *rows, size_t n,
         const asn1p_ioc_row_t *row) {
    for(size_t i = 0; i < n; i++) {
        if(_ot_row_same(rows[i], row)) return i;
    }
    return n;
}

/* Above 0 while two objects are compared by what their links lead to */
static int g_comparing;

static int _asn1f_same_object(asn1p_ioc_row_t *a, asn1p_ioc_row_t *b);

/* Is the object a one of those of the rows of t? 1, 0, -1: cannot tell */
static int
_asn1f_object_in(asn1p_ioc_row_t *a, const asn1p_ioc_table_t *t) {
    int found = 0;
    for(size_t i = 0; i < t->rows; i++) {
        if(!_ot_row_same(a, t->row[i])) continue;
        for(asn1p_ioc_row_t *o = t->row[i]; o; o = o->twin) {
            int same = _asn1f_same_object(a, o);
            if(same == 1) return 1;
            if(same < 0) found = -1;
        }
    }
    return found;
}

/*
 * Two objects with the same values are one when their object and object set
 * fields lead to the same objects, however that is written (X.681 13.4).
 * 1: one, 0: two, -1: this cannot be told.
 */
static int
_asn1f_same_object(asn1p_ioc_row_t *a, asn1p_ioc_row_t *b) {
    /* pairs being compared are taken to be the same: objects which refer
     * to one another are told apart by something else, if at all */
    static const asn1p_ioc_row_t *pairs[64][2];
    static unsigned npairs;
    int result = 1;

    if(asn1p_ioc_row_same_links(a, b)) return 1;
    if(!g_ot_arg || npairs == 64) return -1;
    for(unsigned d = 0; d < npairs; d++)
        if(asn1p_ioc_row_same_links(pairs[d][0], a)
           && asn1p_ioc_row_same_links(pairs[d][1], b))
            return 1;
    pairs[npairs][0] = a;
    pairs[npairs][1] = b;
    npairs++;
    g_comparing++;
    for(size_t c = 0; result && c < a->columns; c++) {
        asn1p_expr_t *field = a->column[c].field;
        asn1p_ioc_table_t *ta, *tb;
        if(field->expr_type != A1TC_CLASSFIELD_OFS
           && field->expr_type != A1TC_CLASSFIELD_OSFS)
            continue;
        ta = asn1f_row_link_table(g_ot_arg, g_ot_arg->expr,
                 field->parent_expr, a, field->Identifier,
                 g_ot_arg->expr->_lineno, NULL);
        tb = asn1f_row_link_table(g_ot_arg, g_ot_arg->expr,
                 field->parent_expr, b, field->Identifier,
                 g_ot_arg->expr->_lineno, NULL);
        if(!ta || !tb) {
            result = -1;
        } else {
            for(int side = 0; result && side < 2; side++) {
                const asn1p_ioc_table_t *from = side ? tb : ta;
                const asn1p_ioc_table_t *in = side ? ta : tb;
                for(size_t i = 0; result && i < from->rows; i++)
                    for(asn1p_ioc_row_t *o = from->row[i]; result && o;
                        o = o->twin) {
                        int found = _asn1f_object_in(o, in);
                        if(found != 1) result = found;
                    }
            }
        }
        asn1p_ioc_table_free(ta);
        asn1p_ioc_table_free(tb);
    }
    g_comparing--;
    npairs--;
    return result;
}

/* A row which is there already takes the objects of this one */
static int
_ot_has(const asn1p_ioc_row_t *const *rows, size_t n,
        const asn1p_ioc_row_t *row) {
    size_t i = _ot_find(rows, n, row);
    if(i == n) return 0;
    asn1p_ioc_row_add_objects((asn1p_ioc_row_t *)(uintptr_t)rows[i], row);
    return 1;
}

enum objset_op { OSO_UNION, OSO_INTERSECTION, OSO_EXCEPT };

/*
 * A copy of the row a with those of its objects which are (keep) or are not
 * objects of the row of b with its values; NULL: none.
 */
static asn1p_ioc_row_t *
_ot_select(const asn1p_ioc_row_t *a, const asn1p_ioc_row_t *b, int keep) {
    asn1p_ioc_row_t *row = asn1p_ioc_row_clone(
        (asn1p_ioc_row_t *)(uintptr_t)a);
    asn1p_ioc_row_t **link = &row;

    while(*link) {
        asn1p_ioc_row_t *o = *link;
        int in = 0;
        for(const asn1p_ioc_row_t *q = b; q && !in; q = q->twin)
            /* (what cannot be told is one object) */
            in = _asn1f_same_object(o, (asn1p_ioc_row_t *)(uintptr_t)q) != 0;
        if(in == keep) {
            link = &o->twin;
        } else {
            *link = o->twin;
            o->twin = NULL;
            asn1p_ioc_row_delete(o);
        }
    }
    return row;
}

/* Rows of the operation on a[0..na) and b[0..nb), no duplicates; new ones. */
static size_t
_ot_apply(enum objset_op op, const asn1p_ioc_row_t *const *a, size_t na,
          const asn1p_ioc_row_t *const *b, size_t nb,
          asn1p_ioc_row_t **out) {
    size_t n = 0;
    for(size_t k = 0; k < na + (op == OSO_UNION ? nb : 0); k++) {
        const asn1p_ioc_row_t *from = k < na ? a[k] : b[k - na];
        asn1p_ioc_row_t *row;
        if(op == OSO_UNION) {
            row = NULL;
        } else {
            size_t j = _ot_find(b, nb, from);
            if(j == nb && op == OSO_INTERSECTION) continue;
            row = j < nb ? _ot_select(from, b[j], op == OSO_INTERSECTION)
                         : asn1p_ioc_row_clone(
                               (asn1p_ioc_row_t *)(uintptr_t)from);
            if(!row) continue;
        }
        if(_ot_has((const asn1p_ioc_row_t *const *)out, n,
                   row ? row : from)) {
            asn1p_ioc_row_delete(row);
            continue;
        }
        out[n++] = row ? row
                       : asn1p_ioc_row_clone(
                             (asn1p_ioc_row_t *)(uintptr_t)from);
    }
    return n;
}

/* Result of an operation (X.680 50.2, 50.4, 50.5, 50.9). */
static asn1p_ioc_table_t *
_ot_combine(enum objset_op op, const asn1p_ioc_table_t *a,
            const asn1p_ioc_table_t *b) {
    asn1p_ioc_table_t *r = asn1p_ioc_table_new();
    asn1p_ioc_row_t **root, **all;
    size_t nroot, nall;

    root = calloc(a->rows + b->rows + 1, sizeof(*root));
    all = calloc(a->rows + b->rows + 1, sizeof(*all));
    assert(root && all);
    nroot = _ot_apply(op, (const asn1p_ioc_row_t *const *)a->row,
                      _ot_root_rows(a),
                      (const asn1p_ioc_row_t *const *)b->row,
                      _ot_root_rows(b), root);
    nall = _ot_apply(op, (const asn1p_ioc_row_t *const *)a->row, a->rows,
                     (const asn1p_ioc_row_t *const *)b->row, b->rows, all);
    for(size_t i = 0; i < nroot; i++)
        asn1p_ioc_table_add(r, root[i]);
    r->root_rows = nroot;
    for(size_t i = 0; i < nall; i++) {
        if(_ot_has((const asn1p_ioc_row_t *const *)r->row, r->root_rows,
                   all[i]))
            asn1p_ioc_row_delete(all[i]);
        else
            asn1p_ioc_table_add(r, all[i]);
    }
    r->extensible = a->extensible || b->extensible;
    free(root);
    free(all);
    return r;
}

/*
 * a = a | b (X.680 50.2), with the result of _ot_combine(), but b alone is
 * searched for. a is a result of _ot_combine() or of this: no duplicates.
 */
static void
_ot_union(asn1p_ioc_table_t *a, const asn1p_ioc_table_t *b) {
    const asn1p_ioc_row_t *const *rows;
    size_t nroot = _ot_root_rows(a), broot = _ot_root_rows(b), nmoved = 0;
    struct {
        asn1p_ioc_row_t *from, *to;
    } *moved = calloc(broot + 1, sizeof(*moved));
    assert(moved);

    for(size_t j = 0; j < broot; j++) {
        asn1p_ioc_row_t *row;
        size_t i, k;
        rows = (const asn1p_ioc_row_t *const *)a->row;
        if(_ot_has(rows, nroot, b->row[j])) continue;
        row = asn1p_ioc_row_clone(b->row[j]);
        /* an addition which is in the root too is not an addition */
        i = a->rows - nroot;
        k = nroot + (i ? _ot_find(rows + nroot, i, b->row[j]) : 0);
        if(k < a->rows) {
            moved[nmoved].from = a->row[k];
            moved[nmoved++].to = row;
        } else {
            asn1p_ioc_table_add(a, NULL);
            k = a->rows - 1;
        }
        memmove(a->row + nroot + 1, a->row + nroot,
                (k - nroot) * sizeof(a->row[0]));
        a->row[nroot++] = row;
    }
    for(size_t i = 0; i < nmoved; i++) {
        asn1p_ioc_row_add_objects(moved[i].to, moved[i].from);
        asn1p_ioc_row_delete(moved[i].from);
    }
    free(moved);
    for(size_t j = broot; j < b->rows; j++) {
        if(!_ot_has((const asn1p_ioc_row_t *const *)a->row, a->rows,
                    b->row[j]))
            asn1p_ioc_table_add(a, asn1p_ioc_row_clone(b->row[j]));
    }
    a->root_rows = nroot;
    a->extensible = a->extensible || b->extensible;
}

static asn1p_expr_t *
_objset_lookup(arg_t *arg, asn1p_expr_t *set, const asn1p_constraint_t *ct) {
    asn1p_ref_t *ref = NULL;
    asn1p_expr_t *r;

    if(ct->type == ACT_EL_VALUE) {
        ref = ct->value->value.reference;
    } else if(ct->containedSubtype) {
        if(ct->containedSubtype->type == ATV_REFERENCED)
            ref = ct->containedSubtype->value.reference;
        else if(ct->containedSubtype->type == ATV_TYPE
                && ct->containedSubtype->value.v_type->expr_type
                       == A1TC_REFERENCE)
            ref = ct->containedSubtype->value.v_type->reference;
    }
    if(!ref) {
        FATAL("Unsupported element of information object set %s at line %d",
              set->Identifier, ct->_lineno);
        return NULL;
    }
    asn1f_looking_for_object++;
    r = asn1f_lookup_symbol(arg, set->rhs_pspecs, ref);
    asn1f_looking_for_object--;
    if(!r) {
        FATAL("Cannot find \"%s\" in information object set %s at line %d",
              asn1f_printable_reference(ref), set->Identifier, ct->_lineno);
    }
    return r;
}

static asn1p_ioc_table_t *_objset_eval(arg_t *arg, asn1p_expr_t *set,
                                       asn1p_expr_t *eclass,
                                       const asn1p_constraint_t *ct);

static asn1p_ioc_table_t *_asn1f_actual_object_table(arg_t *, asn1p_expr_t *,
        asn1p_expr_t *, const asn1p_expr_t *, int);

/* The table of the object or object set r, an element of the set. */
static const asn1p_ioc_table_t *
_objset_table_of(arg_t *arg, asn1p_expr_t *set, asn1p_expr_t *eclass,
                 asn1p_expr_t *r, int lineno) {
    asn1p_expr_t *saved_expr = arg->expr;
    asn1p_module_t *saved_mod = arg->mod;
    asn1p_expr_t *rclass;
    int mismatches = asn1f_mismatches;

    if(!r) return NULL;
    /* "x CL ::= obj.&o", also one whose turn has not come (X.681 15) */
    if(r->meta_type == AMT_VALUE && r->value && !r->ioc_table
       && r->value->type == ATV_REFERENCED
       && asn1f_find_terminal_type(arg, r) == eclass) {
        asn1p_ioc_table_t *table;
        r->ioc_table = asn1p_ioc_table_new();
        r->ioc_table->state = 1;
        if(r->module && r->module != saved_mod) {
            table = WITH_MODULE(r->module, _asn1f_actual_object_table(
                                    arg, r, eclass, r, r->_lineno));
        } else {
            table = _asn1f_actual_object_table(arg, r, eclass, r,
                                               r->_lineno);
        }
        asn1p_ioc_table_free(r->ioc_table);
        r->ioc_table = table;
        if(!table) return NULL;
        table->state = 2;
    }
    if(r->ioc_table && r->ioc_table->state == 1) {
        FATAL("Information object set %s is defined in terms of itself "
              "at line %d (X.681 12.2)",
              r->Identifier, r->_lineno);
        return NULL;
    }
    if(!r->ioc_table || r->ioc_table->state != 2) {
        if(r->meta_type == AMT_VALUESET || r->meta_type == AMT_VALUE) {
            arg->expr = r;
            /* A set which is read before its turn: the references to
             * parameterized objects written in it are not yet replaced
             * (X.683 9.2) */
            if(r->meta_type == AMT_VALUESET && !r->lhs_params) {
                if(r->module && r->module != saved_mod) {
                    (void)WITH_MODULE(r->module,
                                      asn1f_expand_value_instances(arg));
                } else {
                    (void)asn1f_expand_value_instances(arg);
                }
            }
            /* An object of another module: its text is read with the names
             * of that module (X.680 13.19), not with those of the set's */
            if(r->module && r->module != saved_mod) {
                (void)WITH_MODULE(r->module, asn1f_parse_class_object(arg));
            } else {
                (void)asn1f_parse_class_object(arg);
            }
            arg->expr = saved_expr;
        }
    }
    rclass = asn1f_find_terminal_type(arg, r);
    if(!r->ioc_table || r->ioc_table->state != 2 || rclass != eclass) {
        /* an object which does not match its syntax was said so */
        if(rclass == eclass && mismatches != asn1f_mismatches) return NULL;
        FATAL("\"%s\" at line %d in information object set %s is not an "
              "object or object set of class %s (X.681 12.10)",
              r->Identifier, lineno, set->Identifier, eclass->Identifier);
        return NULL;
    }
    return r->ioc_table;
}

/* The table of an object or object set that an element refers to. */
static const asn1p_ioc_table_t *
_objset_operand_table(arg_t *arg, asn1p_expr_t *set, asn1p_expr_t *eclass,
                      const asn1p_constraint_t *ct) {
    return _objset_table_of(arg, set, eclass, _objset_lookup(arg, set, ct),
                            ct->_lineno);
}

/*
 * A parameterized information object set used where an object set element
 * can be written (X.683 8.1, 9.2): "P { S0 }", "P { { S0 | S1 } }". Its body
 * (kept as text by the scanner, see asn1f_hoist_table_object_sets()) is
 * evaluated in the module that defines it, with each parameter standing for
 * the table of its actual parameter (X.683 9.6).
 */
struct pset_env {
    const asn1p_paramlist_t *params;
    const asn1p_ioc_table_t **tables;
    asn1p_expr_t **classes;  /* the class of each dummy's governor */
};
static const struct pset_env *g_pset_env;

/* The reference an element of an object set expression is made of, if any. */
static const asn1p_ref_t *
_objset_element_ref(const asn1p_constraint_t *ct) {
    if(ct->type == ACT_EL_VALUE && ct->value
       && ct->value->type == ATV_REFERENCED)
        return ct->value->value.reference;
    if(ct->type == ACT_EL_TYPE && ct->containedSubtype) {
        if(ct->containedSubtype->type == ATV_REFERENCED)
            return ct->containedSubtype->value.reference;
        if(ct->containedSubtype->type == ATV_TYPE
           && ct->containedSubtype->value.v_type->expr_type == A1TC_REFERENCE
           && !ct->containedSubtype->value.v_type->rhs_pspecs)
            return ct->containedSubtype->value.v_type->reference;
    }
    return NULL;
}

/* Is this a dummy of the parameterized set being read? */
static int
_pset_env_has(const char *name) {
    for(int k = 0; g_pset_env && k < g_pset_env->params->params_count; k++)
        if(g_pset_env->tables[k]
           && !strcmp(g_pset_env->params->params[k].argument, name))
            return 1;
    return 0;
}

/* The table of the actual parameter the element names, or NULL. */
static const asn1p_ioc_table_t *
_pset_env_table(const asn1p_constraint_t *ct) {
    const asn1p_ref_t *ref = _objset_element_ref(ct);
    if(!g_pset_env || !ref || ref->comp_count != 1) return NULL;
    for(int k = 0; k < g_pset_env->params->params_count; k++) {
        if(strcmp(g_pset_env->params->params[k].argument,
                  ref->components[0].name) == 0)
            return g_pset_env->tables[k];
    }
    return NULL;
}

/* The class of that dummy */
static const asn1p_expr_t *
_pset_env_class(const asn1p_constraint_t *ct) {
    const asn1p_ref_t *ref = _objset_element_ref(ct);
    for(int k = 0; k < g_pset_env->params->params_count; k++) {
        if(strcmp(g_pset_env->params->params[k].argument,
                  ref->components[0].name) == 0)
            return g_pset_env->classes[k];
    }
    return NULL;
}

static int _asn1f_pset_param_valueset(arg_t *, asn1p_module_t *,
                                      const struct asn1p_param_s *);

/* "C:o", a dummy object: it has a governor and a small first letter */
static int
_asn1f_pset_param_object(const struct asn1p_param_s *p) {
    return (p->governor || p->governor_expr) && p->argument
           && islower((unsigned char)p->argument[0]);
}

/*
 * The text of an actual parameter which is a value or a type, as it is
 * written in the place of a dummy reference (X.683 9.5, 9.6): a malloc()ed
 * string, NULL for another form.
 */
static char *
_asn1f_raw_actual_text(const asn1p_expr_t *a) {
    int plain = !a->constraints && !TQ_FIRST(&a->members)
                && !a->rhs_pspecs && !a->tag.tag_class;
    if(a->meta_type == AMT_VALUE && a->value) {
        if(a->value->type == ATV_STRING) {
            /* a cstring: its quotes, a quote inside twice (X.680 12.14) */
            const char *v = (const char *)a->value->value.string.buf;
            char *t = malloc(2 * a->value->value.string.size + 3);
            char *o = t;
            assert(t);
            *o++ = '"';
            for(int i = 0; i < a->value->value.string.size; i++) {
                if(v[i] == '"') *o++ = '"';
                *o++ = v[i];
            }
            *o++ = '"';
            *o = '\0';
            return t;
        }
        /* an enumerator stays its name: a number is none (X.680 20.8) */
        return strdup(a->value->enum_name
                      ? a->value->enum_name
                      : asn1f_printable_value(a->value));
    } else if(a->meta_type == AMT_TYPEREF && a->reference && plain) {
        return strdup(asn1f_printable_reference(a->reference));
    } else if(a->meta_type == AMT_TYPE && plain) {
        return strdup(ASN_EXPR_TYPE2STR(a->expr_type));
    } else if(a->meta_type == AMT_TYPE || a->meta_type == AMT_TYPEREF) {
        /*
         * A Type with members, constraints or a tag (X.683 9.5
         * ActualParameter ::= Type): its text takes the place of
         * the dummy reference (9.6, 9.7).
         */
        abuf *tb = abuf_new();
        char *t;
        asn1print_type_append(tb, (asn1p_expr_t *)(uintptr_t)a);
        t = strdup(tb->buffer ? tb->buffer : "");
        abuf_free(tb);
        return t;
    }
    return NULL;
}

/* The table of the object which is an actual parameter (X.683 9.5 Object) */
static asn1p_ioc_table_t *
_asn1f_actual_object_table(arg_t *arg, asn1p_expr_t *set, asn1p_expr_t *eclass,
                           const asn1p_expr_t *a, int line) {
    asn1p_constraint_t *el = asn1p_constraint_new(line, arg->mod);
    asn1p_ioc_table_t *t = NULL;

    if(!el) return NULL;
    el->type = ACT_EL_VALUE;
    el->value = asn1p_value_clone(a->value);
    /* "p{a}": the object which the actuals make */
    if(el->value && (!el->value->pspecs
                     || !asn1f_expand_instance(arg, el->value)))
        t = _objset_eval(arg, set, eclass, el);
    asn1p_constraint_free(el);
    return t;
}

/* The instance "P { A, ... }" that the type vt is, written at the given line. */
static asn1p_ioc_table_t *
_objset_pset_instance_of(arg_t *arg, asn1p_expr_t *set, asn1p_expr_t *eclass,
                         asn1p_expr_t *vt, int line) {
    const asn1p_ref_t *ref = vt->reference;
    const char *name = ref->components[ref->comp_count - 1].name;
    asn1p_module_t *pmod = NULL;
    asn1p_expr_t *pset = NULL;
    asn1p_expr_t *a;
    asn1p_ioc_table_t **act = NULL;
    asn1p_expr_t **classes = NULL;
    char **vals = NULL;
    char *inst = NULL;
    asn1p_ioc_table_t *result = NULL;
    int cap, nact = 0, k;
    const char *btxt;
    size_t blen;

    if(ref->comp_count == 1) {
        pset = _asn1f_find_pset(arg, arg->mod, name, strlen(name), &pmod);
    } else if(ref->comp_count == 2 && name[0] != '&') {
        /* M.A { ... }: ExternalObjectSetReference (X.683 9.2, X.681 3.?) */
        asn1p_module_t *xm;
        const char *mname = ref->components[0].name;
        TQ_FOR(xm, &arg->asn->modules, mod_next) {
            if(!strcmp(xm->ModuleName, mname)) break;
        }
        if(xm) pset = _asn1f_find_pset(arg, xm, name, strlen(name), &pmod);
    }
    if(!pset) {
        FATAL("\"%s\" at line %d in information object set %s is not a "
              "parameterized information object set (X.683 8.1)",
              name, line, set->Identifier);
        return NULL;
    }
    cap = pset->lhs_params->params_count;
    TQ_FOR(a, &vt->rhs_pspecs->members, next) nact++;
    if(nact != cap) {
        FATAL("The parameterized information object set %s takes %d actual "
              "parameter(s), %d given, at line %d (X.683 9.2)",
              pset->Identifier, cap, nact, line);
        return NULL;
    }
    act = calloc(cap + 1, sizeof(*act));
    assert(act);
    k = 0;
    vals = calloc(cap + 1, sizeof(*vals));
    assert(vals);
    classes = calloc(cap + 1, sizeof(*classes));
    assert(classes);
    asn1p_expr_t *const result_class = eclass;
    TQ_FOR(a, &vt->rhs_pspecs->members, next) {
        const asn1p_ioc_table_t *opt = NULL;
        /* an actual is of the class of its governor (X.683 8.3), which
         * need not be that of the set */
        const asn1p_ref_t *gov = pset->lhs_params->params[k].governor;
        asn1p_expr_t *eclass = result_class;
        if(gov) {
            arg_t other = *arg;
            asn1p_expr_t *g;
            other.mod = pmod;
            other.ns = asn1_namespace_new_from_module(pmod, 0);
            g = asn1f_lookup_symbol(&other, NULL, gov);
            if(g) g = asn1f_find_terminal_type(&other, g);
            asn1_namespace_free(other.ns);
            if(g && g->meta_type == AMT_OBJECTCLASS) eclass = g;
        }
        classes[k] = eclass;
        if(_asn1f_pset_param_raw(arg, pmod, &pset->lhs_params->params[k])) {
            /* a value or a type: written into the body (X.683 9.6) */
            vals[k] = _asn1f_raw_actual_text(a);
            if(!vals[k]) {
                FATAL("The actual parameter %d of %s at line %d cannot be "
                      "written into the body of the parameterized "
                      "information object set (X.683 9.6)",
                      k + 1, pset->Identifier, line);
                goto done;
            }
            k++;
            continue;
        }
        if(_asn1f_pset_param_valueset(arg, pmod,
                                      &pset->lhs_params->params[k])) {
            /* a value set: its text, too (X.683 9.5, 9.6) */
            if(a->meta_type == AMT_VALUESET && a->constraints) {
                abuf *tb = abuf_new();
                asn1print_constraint_append(tb, a->constraints);
                vals[k] = strdup(tb->buffer ? tb->buffer : "");
                abuf_free(tb);
            } else if(a->meta_type == AMT_VALUE && a->value) {
                vals[k] = strdup(asn1f_printable_value(a->value));
            } else if(a->meta_type == AMT_TYPEREF && a->reference
                      && !a->rhs_pspecs && !a->constraints) {
                vals[k] = strdup(asn1f_printable_reference(a->reference));
            } else {
                FATAL("The actual parameter %d of %s at line %d is not a "
                      "value set (X.683 9.5)",
                      k + 1, pset->Identifier, line);
                goto done;
            }
            k++;
            continue;
        }
        if(_asn1f_pset_param_object(&pset->lhs_params->params[k])
           && a->meta_type == AMT_VALUE && a->value) {
            act[k] = _asn1f_actual_object_table(arg, set, eclass, a, line);
            if(!act[k]) goto done;
            k++;
            continue;
        }
        /* a name, of an object set or of an object (X.683 9.5) */
        const asn1p_ref_t *aref =
            a->meta_type == AMT_TYPEREF && !a->rhs_pspecs ? a->reference
            : a->meta_type == AMT_VALUE && a->value
              && a->value->type == ATV_REFERENCED && !a->value->pspecs
              ? a->value->value.reference : NULL;
        if(aref && aref->comp_count == 1 && g_pset_env) {
            /* a parameter of the set this instance is written in */
            for(int q = 0; q < g_pset_env->params->params_count; q++) {
                if(strcmp(g_pset_env->params->params[q].argument,
                          aref->components[0].name) == 0)
                    opt = g_pset_env->tables[q];
            }
        }
        if(opt) {
            act[k] = _ot_copy(opt);
        } else if(a->meta_type == AMT_TYPEREF && a->reference
                  && a->rhs_pspecs) {
            /* an instance as the actual parameter of another (X.683 9.2) */
            act[k] = _objset_pset_instance_of(arg, set, eclass, a, line);
        } else if(a->meta_type == AMT_TYPEREF && a->reference) {
            opt = _objset_table_of(
                arg, set, eclass,
                asn1f_lookup_symbol(arg, NULL, a->reference), line);
            act[k] = opt ? _ot_copy(opt) : NULL;
        } else if(aref && a->meta_type == AMT_VALUE
                  && asn1f_lookup_symbol(arg, NULL, aref)) {
            /* a named object for an object dummy */
            opt = _objset_table_of(arg, set, eclass,
                                   asn1f_lookup_symbol(arg, NULL, aref), line);
            act[k] = opt ? _ot_copy(opt) : NULL;
        } else if(a->meta_type == AMT_VALUESET && a->constraints) {
            act[k] = _objset_eval(arg, set, eclass, a->constraints);
        } else if(a->meta_type == AMT_VALUE && a->value
                  && a->value->type == ATV_UNPARSED
                  && a->value->value.string.buf) {
            asn1p_constraint_t *uct = asn1f_parse_valueset_buf(
                (const char *)a->value->value.string.buf,
                (size_t)a->value->value.string.size,
                arg->mod, line);
            if(uct) {
                act[k] = _objset_eval(arg, set, eclass, uct);
                asn1p_constraint_free(uct);
            } else {
                FATAL("The actual parameter %d of %s at line %d is not an "
                      "information object set (X.683 9.2)",
                      k + 1, pset->Identifier, line);
            }
        } else {
            FATAL("The actual parameter %d of %s at line %d is not an "
                  "information object set (X.683 9.2)",
                  k + 1, pset->Identifier, line);
        }
        if(!act[k]) goto done;
        k++;
    }

    for(int q = 0; q < pset->lhs_params->params_count; q++) {
        char *name = vals && vals[q]
            ? asn1f_hide_actual(arg, vals[q], arg->mod, pmod, 0) : NULL;
        if(name) { free(vals[q]); vals[q] = name; }
    }
    _asn1f_pset_body(pset, &btxt, &blen);
    inst = _asn1f_pset_instantiate(arg, pset, pmod, vals, arg->mod,
                                    btxt, blen, 0);
    {
        char *text = malloc(strlen(inst) + 128);
        asn1p_t *asn;
        asn1p_module_t *tmod;
        asn1p_expr_t *body;
        int n;
        assert(text);
        n = snprintf(text, strlen(inst) + 128,
                     "M DEFINITIONS ::=\nBEGIN\nX C ::= { %s }\nEND\n",
                     inst);
        asn = asn1p_parse_buffer(text, n, pmod->source_file_name,
                                 line, A1P_TAGS_OF(pmod));
        free(text);
        tmod = asn ? TQ_FIRST(&(asn->modules)) : NULL;
        body = tmod ? TQ_REMOVE(&(tmod->members), next) : NULL;
        if(!body || !body->constraints) {
            FATAL("Cannot parse the body of the parameterized information "
                  "object set %s (X.683 8.1)", pset->Identifier);
            if(body) asn1p_expr_free(body);
            if(asn) asn1p_delete(asn);
            goto done;
        }
        body->parent_expr = NULL;
        asn1p_expr_set_source(body, pmod, pset->_lineno);
        if(body->constraints->type == ACT_CA_SET
           && body->constraints->el_count == 1) {
            asn1p_constraint_t *inner = body->constraints->elements[0];
            body->constraints->elements[0] = NULL;
            body->constraints->el_count = 0;
            asn1p_constraint_free(body->constraints);
            body->constraints = inner;
        }
        asn1p_delete(asn);
        {
            struct pset_env env;
            const struct pset_env *saved_env = g_pset_env;
            asn1p_module_t *saved_mod = arg->mod;
            asn1_namespace_t *saved_ns = arg->ns;
            env.params = pset->lhs_params;
            env.tables = (const asn1p_ioc_table_t **)(uintptr_t)act;
            env.classes = classes;
            /*
             * A body which leads back to its own set has no end: there
             * is nothing in it which could stop (X.681 12.2).
             */
            static const asn1p_expr_t *active[64];
            static unsigned nactive;
            unsigned depth;
            for(depth = 0; depth < nactive; depth++)
                if(active[depth] == pset) break;
            if(depth < nactive || nactive == 64) {
                FATAL("Information object set %s is defined in terms of "
                      "itself at line %d (X.681 12.2)",
                      pset->Identifier, pset->_lineno);
                asn1p_expr_free(body);
                goto done;
            }
            active[nactive++] = pset;
            g_pset_env = &env;
            if(pmod != saved_mod) {
                arg->mod = pmod;
                arg->ns = asn1_namespace_new_from_module(pmod, 1);
            }
            result = _objset_eval(arg, set, eclass, body->constraints);
            nactive--;
            if(pmod != saved_mod) {
                asn1_namespace_free(arg->ns);
                arg->ns = saved_ns;
                arg->mod = saved_mod;
            }
            g_pset_env = saved_env;
        }
        asn1p_expr_free(body);
    }
done:
    for(k = 0; k < cap; k++) {
        asn1p_ioc_table_free(act[k]);
        if(vals) free(vals[k]);
    }
    free(act);
    free(classes);
    free(vals);
    free(inst);
    return result;
}

static asn1p_ioc_table_t *
_objset_pset_instance(arg_t *arg, asn1p_expr_t *set, asn1p_expr_t *eclass,
                      const asn1p_constraint_t *ct) {
    return _objset_pset_instance_of(arg, set, eclass,
                                    ct->containedSubtype->value.v_type,
                                    ct->_lineno);
}

static asn1p_ioc_table_t *
_ot_copy(const asn1p_ioc_table_t *t) {
    asn1p_ioc_table_t *r = asn1p_ioc_table_new();
    asn1p_ioc_table_append(r, (asn1p_ioc_table_t *)(uintptr_t)t);
    r->extensible = t->extensible;
    r->root_rows = t->root_rows;
    return r;
}

/* Does the reference go on to "&field"s of objects or object sets? */
static int
_asn1f_link_at(const asn1p_ref_t *ref) {
    for(size_t i = 1; ref && i < ref->comp_count && i <= 2; i++)
        if(ref->components[i].name[0] == '&') return (int)i;
    return 0;
}


/* The objects which the setting "text", written in mod, gives */
static asn1p_ioc_table_t *
_asn1f_link_table(arg_t *arg, asn1p_expr_t *set, asn1p_expr_t *fclass,
                  asn1p_module_t *mod, const char *text, int braced,
                  int line) {
    size_t len = strlen(text);
    char *buf = malloc(len + 3);
    asn1p_constraint_t *ct;
    asn1p_ioc_table_t *table = NULL;
    arg_t other = *arg;

    assert(buf);
    snprintf(buf, len + 3, braced ? "%s" : "{%s}", text);
    other.mod = mod;
    other.ns = asn1_namespace_new_from_module(mod, 1);
    ct = asn1f_parse_valueset_buf(buf, strlen(buf), mod, line);
    if(ct) {
        arg_t *saved_ot_arg = g_ot_arg;
        if(!g_ot_arg) g_ot_arg = &other;
        table = _objset_eval(&other, set, fclass, ct);
        g_ot_arg = saved_ot_arg;
    }
    else
        FATAL("Cannot read %s at line %d (X.681 12.3)", buf, line);
    asn1p_constraint_free(ct);
    asn1_namespace_free(other.ns);
    free(buf);
    return table;
}

/* The class of the object or object set field "name" of eclass; else NULL */
asn1p_expr_t *
asn1f_link_class(arg_t *arg, asn1p_expr_t *eclass, const char *name,
                  asn1p_expr_t **pfield) {
    asn1p_expr_t *field = asn1f_lookup_child(eclass, name);
    asn1p_expr_t *fclass = NULL;

    if(field && (field->expr_type == A1TC_CLASSFIELD_OFS
                 || field->expr_type == A1TC_CLASSFIELD_OSFS)
       && field->reference) {
        arg_t other = *arg;
        other.mod = eclass->module;
        other.ns = asn1_namespace_new_from_module(eclass->module, 0);
        fclass = asn1f_lookup_symbol(&other, NULL, field->reference);
        if(fclass) fclass = asn1f_find_terminal_type(&other, fclass);
        asn1_namespace_free(other.ns);
    }
    if(pfield) *pfield = field;
    return fclass && fclass->meta_type == AMT_OBJECTCLASS ? fclass : NULL;
}

/*
 * The objects in the object or object set field "name" of one row of a table
 * of class eclass (X.681 13.4 b); none when the field is left out and has no
 * DEFAULT. "set" is named in messages. NULL: said.
 */
asn1p_ioc_table_t *
asn1f_row_link_table(arg_t *arg, asn1p_expr_t *set, asn1p_expr_t *eclass,
                     asn1p_ioc_row_t *row, const char *name, int line,
                     asn1p_expr_t **cls) {
    asn1p_expr_t *field = NULL;
    asn1p_expr_t *fclass = asn1f_link_class(arg, eclass, name, &field);
    struct asn1p_ioc_cell_s *cell = asn1p_ioc_row_cell_fetch(row, name);
    struct asn1p_ioc_link_s defaulted = {NULL, NULL, NULL};
    const struct asn1p_ioc_link_s *link;
    const asn1p_value_t *dflt;
    asn1p_ioc_table_t *table;

    if(!fclass) {
        FATAL("%s.%s at line %d in %s: not an object or object set field "
              "(X.681 15.4, 15.5, Table 1)", eclass->Identifier, name, line,
              arg->mod->source_file_name);
        return NULL;
    }
    if(cls) *cls = fclass;
    link = cell ? cell->links : NULL;
    /* the DEFAULT object or set of the class (X.681 9.10, 9.11) */
    dflt = field->marker.default_value;
    if(!link && (field->marker.flags & EM_DEFAULT) == EM_DEFAULT && dflt) {
        defaulted.module = eclass->module;
        defaulted.text = strdup(
            dflt->type == ATV_UNPARSED
                ? (const char *)dflt->value.string.buf
                : asn1f_printable_value((asn1p_value_t *)(uintptr_t)dflt));
        link = &defaulted;
    }
    table = asn1p_ioc_table_new();
    for(; table && link; link = link->next) {
        /* the settings which are being read, to find one which takes
         * from itself (X.681 11.2, 12.2) */
        static struct {
            const asn1p_module_t *module;
            const char *text;
        } active[1000];
        static unsigned nactive;
        asn1p_ioc_table_t *sub;
        unsigned d;

        for(d = 0; d < nactive; d++)
            if(active[d].module == link->module
               && !strcmp(active[d].text, link->text))
                break;
        if(d < nactive && g_comparing) {
            sub = NULL;
        } else if(d < nactive) {
            FATAL("\"%s\" at line %d is defined in terms of itself "
                  "(X.681 11.2, 12.2)", link->text, line);
            sub = NULL;
        } else if(nactive == 1000) {
            /* this only keeps the stack */
            FATAL("More than 1000 settings which take from one another "
                  "are not followed, at line %d", line);
            sub = NULL;
        } else {
            active[nactive].module = link->module;
            active[nactive].text = link->text;
            nactive++;
            sub = _asn1f_link_table(
                arg, set, fclass, link->module, link->text,
                field->expr_type == A1TC_CLASSFIELD_OSFS, line);
            nactive--;
        }
        if(sub) {
            _ot_union(table, sub);
        } else {
            asn1p_ioc_table_free(table);
            table = NULL;
        }
        asn1p_ioc_table_free(sub);
    }
    free(defaulted.text);
    return table;
}

/*
 * "obj.&o", "Set.&o.&Os" (X.681 15.4, 15.10): the objects which the object or
 * object set fields lead to, from the first one of ref up to the component
 * "end". Their class is put in *cls. An addition of an extensible set gives
 * additions, and the result is then extensible (X.681 12.5). NULL: said.
 */
asn1p_ioc_table_t *
asn1f_linked_objects(arg_t *arg, asn1p_expr_t *set, const asn1p_ref_t *ref,
                     asn1p_expr_t *source, asn1p_expr_t *actuals,
                     size_t end, int line, asn1p_expr_t **cls) {
    const int at = _asn1f_link_at(ref);
    const asn1p_ioc_table_t *first = NULL;
    asn1p_ioc_table_t *table = NULL;
    asn1p_expr_t *eclass = NULL;
    int many = 0;   /* is a set of objects taken from? */

    /* a dummy object set of the parameterized set being read */
    for(int k = 0; !source && at == 1 && g_pset_env
                   && k < g_pset_env->params->params_count; k++) {
        const struct asn1p_param_s *p = &g_pset_env->params->params[k];
        if(g_pset_env->tables[k] && p->governor
           && !strcmp(p->argument, ref->components[0].name)) {
            eclass = g_pset_env->classes[k];
            first = g_pset_env->tables[k];
        }
    }
    if(!first) {
        asn1p_module_t *mod = NULL;
        asn1p_expr_t *r = source;
        if(!r) r = asn1f_path_source(arg, ref, actuals, at, &mod);
        if(r) eclass = _asn1f_class_named(arg, r->module ? r->module : mod, r);
        many = r && r->meta_type == AMT_VALUESET;
        if(r && eclass && eclass->meta_type == AMT_OBJECTCLASS)
            first = _objset_table_of(arg, set, eclass, r, line);
    } else {
        many = 1;
    }
    if(!first || !eclass) {
        if(!first)
            FATAL("%s at line %d in %s: no object or object set is found to "
                  "take from (X.681 15.4)", asn1f_printable_reference(ref),
                  line, arg->mod->source_file_name);
        return NULL;
    }
    table = _ot_copy(first);

    for(size_t i = at; table && i < end; i++) {
        const char *name = ref->components[i].name;
        asn1p_expr_t *field = NULL;
        asn1p_expr_t *fclass = asn1f_link_class(arg, eclass, name, &field);
        asn1p_ioc_table_t *next;

        if(!fclass) {
            FATAL("%s at line %d in %s: %s is not an object or object set "
                  "field of the class %s (X.681 15.4, 15.5, Table 1)",
                  asn1f_printable_reference(ref), line,
                  arg->mod->source_file_name, name, eclass->Identifier);
            asn1p_ioc_table_free(table);
            table = NULL;
            break;
        }
        if(field->expr_type == A1TC_CLASSFIELD_OSFS) many = 1;
        next = asn1p_ioc_table_new();    /* empty: no duplicates */
        next->extensible = table->extensible;
        for(size_t k = 0; next && k < table->rows; k++) {
            asn1p_ioc_row_t *o;
            for(o = table->row[k]; next && o; o = o->twin) {
                asn1p_ioc_table_t *sub = asn1f_row_link_table(
                    arg, set, eclass, o, name, line, NULL);
                if(sub) {
                    if(table->extensible && k >= table->root_rows) {
                        sub->extensible = 1;
                        sub->root_rows = 0;
                    }
                    _ot_union(next, sub);
                } else {
                    asn1p_ioc_table_free(next);
                    next = NULL;
                }
                asn1p_ioc_table_free(sub);
            }
        }
        asn1p_ioc_table_free(table);
        table = next;
        eclass = fclass;
    }
    /* ObjectFromObject takes an object, which is there (X.681 15.13) */
    if(table && !many && !table->rows && end == ref->comp_count) {
        FATAL("%s at line %d in %s: the object has no setting to take "
              "(X.681 15.13)", asn1f_printable_reference(ref), line,
              arg->mod->source_file_name);
        asn1p_ioc_table_free(table);
        table = NULL;
    }
    if(cls) *cls = eclass;
    return table;
}

static asn1p_ioc_table_t *
_objset_eval(arg_t *arg, asn1p_expr_t *set, asn1p_expr_t *eclass,
             const asn1p_constraint_t *ct) {
    asn1p_ioc_table_t *acc = NULL;
    asn1p_ioc_table_t *sub;
    const asn1p_ioc_table_t *opt;
    enum objset_op op;
    int seen_ext = 0;
    size_t root_at_ext = 0;
    int own = 0;    /* acc is new rows without duplicates */

    /* "pn{n}" in the body of a parameterized set: the object of a
     * parameterized object assignment (X.683 9.2) takes its place */
    if(g_pset_env && ct->type == ACT_EL_VALUE && ct->value
       && ct->value->type == ATV_REFERENCED && ct->value->pspecs
       && asn1f_expand_instance(arg, ct->value))
        return NULL;

    /* the same for one written inside an object in braces */
    if(g_pset_env && ct->type == ACT_EL_VALUE && ct->value
       && ct->value->type == ATV_UNPARSED && !ct->value->charlist_actuals
       && asn1f_text_has_object_instance(arg,
              (const char *)ct->value->value.string.buf)
       && asn1f_expand_instance(arg, ct->value))
        return NULL;

    {
        /* objects taken from an object or an object set (X.681 12.10) */
        const asn1p_ref_t *ref = _objset_element_ref(ct);
        if(ref && _asn1f_link_at(ref)) {
            asn1p_expr_t *cls = NULL;
            acc = asn1f_linked_objects(
                arg, set, ref, NULL,
                ct->type == ACT_EL_VALUE ? ct->value->pspecs : NULL,
                ref->comp_count, ct->_lineno, &cls);
            if(acc && cls != eclass) {
                FATAL("\"%s\" at line %d in information object set %s is "
                      "not an object or object set of class %s (X.681 12.10)",
                      asn1f_printable_reference(ref), ct->_lineno,
                      set->Identifier, eclass->Identifier);
                asn1p_ioc_table_free(acc);
                return NULL;
            }
            return acc;
        }
    }

    switch(ct->type) {
    case ACT_EL_EXT:
        acc = asn1p_ioc_table_new();
        acc->extensible = 1;
        return acc;
    case ACT_EL_VALUE:
        if(ct->value->type == ATV_UNPARSED) {
            asn1p_ioc_row_t *row = asn1p_ioc_row_new(eclass);
            int ret;
            assert(row);
            eclass->_type_unique_index++;
            ret = _asn1f_parse_object_text(
                arg, eclass, row, ct->value->value.string.buf + 1,
                ct->value->value.string.buf + ct->value->value.string.size - 1,
                eclass->_type_unique_index);
            if(ret) {
                LOG(ret, "Cannot parse %s of CLASS %s found at line %d",
                    set->Identifier, eclass->Identifier, set->_lineno);
                asn1p_ioc_row_delete(row);
                return NULL;
            }
            if(!eclass->ioc_table) eclass->ioc_table = asn1p_ioc_table_new();
            {
                asn1p_ioc_row_t *copy = asn1p_ioc_row_clone(row);
                if(_asn1f_add_unique_row(NULL, arg, eclass, copy) != 0) {
                    asn1p_ioc_row_delete(row);
                    return NULL;
                }
            }
            acc = asn1p_ioc_table_new();
            asn1p_ioc_table_add(acc, row);
            return acc;
        }
        /* FALLTHROUGH */
    case ACT_EL_TYPE:
        if(ct->containedSubtype && ct->containedSubtype->type == ATV_TYPE
           && ct->containedSubtype->value.v_type->rhs_pspecs)
            return _objset_pset_instance(arg, set, eclass, ct);
        opt = _pset_env_table(ct);
        if(opt && _pset_env_class(ct) != eclass) {
            FATAL("\"%s\" at line %d in information object set %s is not "
                  "an object or object set of class %s (X.681 12.10)",
                  asn1f_printable_reference(_objset_element_ref(ct)),
                  ct->_lineno, set->Identifier, eclass->Identifier);
            return NULL;
        }
        if(!opt) opt = _objset_operand_table(arg, set, eclass, ct);
        return opt ? _ot_copy(opt) : NULL;
    case ACT_CA_AEX:
        FATAL("ALL EXCEPT in information object set %s at line %d: it "
              "shall not be used when the elements are information objects "
              "(X.680 50.3)",
              set->Identifier, ct->_lineno);
        return NULL;
    case ACT_CA_UNI:
        op = OSO_UNION;
        break;
    case ACT_CA_INT:
        op = OSO_INTERSECTION;
        break;
    case ACT_CA_EXC:
        op = OSO_EXCEPT;
        break;
    case ACT_CA_SET:
    case ACT_CA_CSV:
        op = OSO_UNION;
        break;
    default:
        FATAL("Unsupported element of information object set %s at line %d",
              set->Identifier, ct->_lineno);
        return NULL;
    }

    if(ct->type == ACT_CA_EXC && ct->el_count != 2) {
        FATAL("Malformed EXCEPT in information object set %s at line %d",
              set->Identifier, ct->_lineno);
        return NULL;
    }

    acc = asn1p_ioc_table_new();
    for(size_t i = 0; i < ct->el_count; i++) {
        asn1p_ioc_table_t *next;
        if(ct->elements[i]->type == ACT_EL_EXT) {
            /* "...": what precedes is the root (X.681 12.3) */
            seen_ext = 1;
            root_at_ext = acc->rows;
            continue;
        }
        sub = _objset_eval(arg, set, eclass, ct->elements[i]);
        if(!sub) {
            asn1p_ioc_table_free(acc);
            return NULL;
        }
        if(i == 0) {
            asn1p_ioc_table_free(acc);
            acc = sub;
            continue;
        }
        if(seen_ext) {
            /* the additional element set joins as additions: the root is
             * what precedes the marker, so union only of "all" rows */
            if(!own) {
                asn1p_ioc_table_t *r = asn1p_ioc_table_new();
                asn1p_ioc_table_append(r, acc);
                asn1p_ioc_table_free(acc);
                acc = r;
                own = 1;
            }
            acc->root_rows = root_at_ext;
            for(size_t k = 0; k < sub->rows; k++) {
                if(!_ot_has((const asn1p_ioc_row_t *const *)acc->row,
                            acc->rows, sub->row[k]))
                    asn1p_ioc_table_add(acc,
                                        asn1p_ioc_row_clone(sub->row[k]));
            }
            acc->extensible = 1;
            asn1p_ioc_table_free(sub);
            continue;
        }
        if(op == OSO_UNION && own) {
            _ot_union(acc, sub);
            asn1p_ioc_table_free(sub);
            continue;
        }
        next = _ot_combine(op, acc, sub);
        asn1p_ioc_table_free(acc);
        asn1p_ioc_table_free(sub);
        acc = next;
        own = 1;
    }
    if(seen_ext) {
        if(!acc->extensible) acc->root_rows = root_at_ext < acc->rows
                                                  ? root_at_ext
                                                  : acc->rows;
        acc->extensible = 1;
    }
    return acc;
}

static int
_asn1f_parse_object_set_arithmetic(arg_t *arg, asn1p_expr_t *expr,
                                   asn1p_expr_t *eclass) {
    asn1p_ioc_table_t *result;
    arg_t *saved_ot_arg;

    expr->ioc_table->state = 1;
    saved_ot_arg = g_ot_arg;
    g_ot_arg = arg;
    result = _objset_eval(arg, expr, eclass, expr->constraints);
    g_ot_arg = saved_ot_arg;
    if(!result) {
        asn1p_ioc_table_free(expr->ioc_table);
        expr->ioc_table = NULL;
        return -1;
    }
    if(result->rows == 0 && !result->extensible) {
        FATAL("Information object set %s at line %d has no objects and is "
              "not extensible: an object set has at least one object "
              "(X.681 12.3), and an empty inextensible set is allowed in "
              "set arithmetic but shall not be used in a table constraint "
              "(X.681 15.12)",
              expr->Identifier, expr->_lineno);
        asn1p_ioc_table_free(result);
        asn1p_ioc_table_free(expr->ioc_table);
        expr->ioc_table = NULL;
        return -1;
    }
    asn1p_ioc_table_free(expr->ioc_table);
    expr->ioc_table = result;
    result->state = 2;
    return 0;
}

/*
 * A value assigned to an identifier (UNIQUE) field shall be unambiguous within
 * a defined information object set (X.681 9.7): two different objects of the
 * set (extension additions included) shall not have the same value there.
 * Equal objects were already dropped as duplicates. The values are compared
 * as the comparison of a duplicate row does.
 */
static const asn1p_value_t *
_asn1f_unique_abstract_value(arg_t *arg, asn1p_expr_t *cv) {
    asn1p_expr_t *term;
    if(!cv->value || cv->value->type != ATV_REFERENCED) return cv->value;
    term = asn1f_find_terminal_value(arg, cv);
    return (term && term->value) ? term->value : cv->value;
}


/*
 * The abstract value of a value of a SEQUENCE, SET, CHOICE, SEQUENCE OF or
 * SET OF identifier field (X.682 10.19 a, X.680 25.6, 27.4 a SET's components
 * in any order, 28.4 a SET OF's too): a text that is the same for two values
 * that are one value of the type, written in the order of the type, the
 * DEFAULT members filled in, the elements of a SET OF sorted, a value
 * reference and a named number replaced by the value they stand for. NULL
 * when the value is not understood: it is then not said to equal another.
 */
#define CV_DEPTH 24

static const char *_cv_isws = " \t\r\n";

static void
_cv_trim(const char **p, const char **e) {
    while(*p < *e && strchr(_cv_isws, **p)) (*p)++;
    while(*e > *p && strchr(_cv_isws, (*e)[-1])) (*e)--;
}

/* Text of a parsed value, malloc()ed; NULL when it has no text form here. */
static char *
_cv_value_text(const asn1p_value_t *dv) {
    char tmp[64];
    char *r = NULL;
    size_t l = 0;
    if(!dv) return NULL;
    switch(dv->type) {
    case ATV_INTEGER:
        snprintf(tmp, sizeof(tmp), "%s", asn1p_itoa(dv->value.v_integer));
        return strdup(tmp);
    case ATV_TRUE: return strdup("TRUE");
    case ATV_FALSE: return strdup("FALSE");
    case ATV_NULL: return strdup("NULL");
    case ATV_STRING: {
        /* the string, quoted */
        _asn1f_text_add(&r, &l, "\"", 1);
        for(int i = 0; i < dv->value.string.size; i++) {
            char c = (char)dv->value.string.buf[i];
            if(_asn1f_text_add(&r, &l, &c, 1)) return NULL;
            if(c == '"' && _asn1f_text_add(&r, &l, "\"", 1)) return NULL;
        }
        _asn1f_text_add(&r, &l, "\"", 1);
        return r;
    }
    case ATV_TUPLE:
        snprintf(tmp, sizeof(tmp), "{%d, %d}",
                 (int)(dv->value.v_integer >> 4),
                 (int)(dv->value.v_integer & 0x0f));
        return strdup(tmp);
    case ATV_QUADRUPLE:
        snprintf(tmp, sizeof(tmp), "{%d, %d, %d, %d}",
                 (int)((dv->value.v_integer >> 24) & 0xff),
                 (int)((dv->value.v_integer >> 16) & 0xff),
                 (int)((dv->value.v_integer >> 8) & 0xff),
                 (int)(dv->value.v_integer & 0xff));
        return strdup(tmp);
    case ATV_UNPARSED:
        return strndup((const char *)dv->value.string.buf,
                       dv->value.string.size);
    case ATV_REAL:
        /* as written: the digits of a realnumber are not those of its double */
        if(dv->real_text && dv->value.v_double == dv->value.v_double
           && dv->value.v_double - dv->value.v_double == 0.0)
            return strdup(dv->real_text);
        return strdup(asn1f_printable_value((asn1p_value_t *)(uintptr_t)dv));
    case ATV_BITVECTOR:
        return strdup(asn1f_printable_value((asn1p_value_t *)(uintptr_t)dv));
    case ATV_REFERENCED:
        return strdup(asn1f_printable_reference(dv->value.reference));
    case ATV_CHOICE_IDENTIFIER: {
        char *sub = _cv_value_text(dv->value.choice_identifier.value);
        if(!sub) return NULL;
        _asn1f_text_add(&r, &l, dv->value.choice_identifier.identifier,
                        strlen(dv->value.choice_identifier.identifier));
        _asn1f_text_add(&r, &l, " : ", 3);
        if(_asn1f_text_add(&r, &l, sub, strlen(sub))) { free(sub); return NULL; }
        free(sub);
        return r;
    }
    default:
        return NULL;
    }
}

static char *_cv_canon(arg_t *arg, asn1p_expr_t *te, const char *p,
                       const char *e, int depth);
static int _cv_split(const char *p, const char *e, const char ***ps,
                     const char ***es, int *n);

/*
 * The abstract value of a REAL (X.680 21.3, 21.8): a realnumber is the base
 * 10 value of the number whatever its spelling (0, 0.0 and 0e5 are plus zero,
 * 1.50 and 15e-1 and 0.15E1 one value), { mantissa M, base 10, exponent E }
 * is the base 10 value M x 10^E, and { mantissa M, base 2, exponent E } the
 * base 2 value, a different value from the base 10 one of the same number
 * (21.3 NOTE). The result is a text that is the same for the same value:
 * "[-]d.dddEx" for base 10, "b2:[-]MxE" (M odd) for base 2, "0" and "-0",
 * or the name of a special value. NULL when it is not understood.
 */
static char *
_cv_real_digits(int neg, const char *ip, size_t il, const char *fp, size_t fl,
                const char *evtxt) {
    size_t k, first = 0, last = 0, total = il + fl;
    int any = 0;
    char *out, *ex;
    size_t n = 0;
    for(k = 0; k < total; k++) {
        char c = k < il ? ip[k] : fp[k - il];
        if(c != '0') {
            if(!any) first = k;
            last = k;
            any = 1;
        }
    }
    if(!any) return strdup(neg ? "-0" : "0");
    /* the exponent of the first digit, of any number of digits */
    ex = asn1p_value_decimal_add(evtxt, (long long)il - 1 - (long long)first);
    if(!ex) return NULL;
    out = malloc(last - first + strlen(ex) + 8);
    if(!out) { free(ex); return NULL; }
    if(neg) out[n++] = '-';
    out[n++] = first < il ? ip[first] : fp[first - il];
    out[n++] = '.';
    for(k = first + 1; k <= last; k++)
        out[n++] = k < il ? ip[k] : fp[k - il];
    sprintf(out + n, "E%s", ex);
    free(ex);
    return out;
}

/*
 * An integer text "-"? digits (a "+" too, blanks around it) of any length:
 * its sign and its digits, without leading zeros ("0" for 0, no sign for 0).
 */
static int
_cv_int_text(const char *a, const char *b, int *neg, const char **ds,
             size_t *dl) {
    _cv_trim(&a, &b);
    *neg = 0;
    if(a < b && (*a == '-' || *a == '+')) *neg = (*a++ == '-');
    if(a == b) return 0;
    for(*ds = a; a < b; a++)
        if(!isdigit((unsigned char)*a)) return 0;
    while(*ds + 1 < b && **ds == '0') (*ds)++;
    *dl = (size_t)(b - *ds);
    if(*dl == 1 && **ds == '0') *neg = 0;
    return 1;
}

static char *
_cv_real_canon(const char *p, const char *e) {
    _cv_trim(&p, &e);
    if(p == e) return NULL;
    if(e - p == 13 && !memcmp(p, "PLUS-INFINITY", 13)) return strdup("PLUS-INFINITY");
    if(e - p == 14 && !memcmp(p, "MINUS-INFINITY", 14)) return strdup("MINUS-INFINITY");
    if(e - p == 12 && !memcmp(p, "NOT-A-NUMBER", 12)) return strdup("NOT-A-NUMBER");
    if(*p == '{') {
        /* { mantissa M, base B, exponent E } */
        const char **sp = NULL, **ep = NULL;
        int n = 0, i, have = 0;
        const char *md = NULL, *xd = NULL;
        size_t ml = 0, xl = 0;
        int mneg = 0, xneg = 0;
        int base = 0;
        char *r = NULL, *xt, *mt;
        if(e[-1] != '}' || _cv_split(p + 1, e - 1, &sp, &ep, &n)) {
            free(sp); free(ep);
            return NULL;
        }
        for(i = 0; i < n; i++) {
            const char *a = sp[i], *b = ep[i];
            size_t l = (size_t)(b - a);
            if(l > 8 && !memcmp(a, "mantissa", 8)) {
                if(!_cv_int_text(a + 8, b, &mneg, &md, &ml)) have = -100;
                else have |= 1;
            } else if(l > 8 && !memcmp(a, "exponent", 8)) {
                if(!_cv_int_text(a + 8, b, &xneg, &xd, &xl)) have = -100;
                else have |= 4;
            } else if(l > 4 && !memcmp(a, "base", 4)) {
                char t[16], *endp;
                if(l - 4 >= sizeof(t)) { have = -100; break; }
                memcpy(t, a + 4, l - 4); t[l - 4] = '\0';
                base = (int)strtol(t, &endp, 10);
                if(*endp || endp == t || (base != 2 && base != 10))
                    have = -100;
                else have |= 2;
            } else {
                have = -100;
            }
        }
        if(have != 7) { free(sp); free(ep); return NULL; }
        /* the texts outlive sp, ep: they point into the value text */
        free(sp); free(ep);
        if(ml == 1 && *md == '0') return strdup("0");
        xt = malloc(xl + 2);
        if(!xt) return NULL;
        sprintf(xt, "%s%.*s", xneg ? "-" : "", (int)xl, xd);
        if(base == 10) {
            r = _cv_real_digits(mneg, md, ml, "", 0, xt);
            free(xt);
            return r;
        }
        {
            /* an odd mantissa: halve the digits while they end in 0, 2, 4, 6, 8 */
            size_t len = ml, k, z;
            long long shifts = 0;
            char *ex2;
            mt = malloc(ml + 1);
            if(!mt) { free(xt); return NULL; }
            memcpy(mt, md, ml);
            mt[ml] = '\0';
            z = 0;	/* the digits start at mt + z */
            while(((mt[z + len - 1] - '0') & 1) == 0) {
                unsigned carry = 0;
                for(k = 0; k < len; k++) {
                    unsigned v = carry * 10u + (unsigned)(mt[z + k] - '0');
                    mt[z + k] = (char)('0' + v / 2);
                    carry = v % 2;
                }
                while(len > 1 && mt[z] == '0') { z++; len--; }
                shifts++;
            }
            ex2 = asn1p_value_decimal_add(xt, shifts);
            free(xt);
            if(!ex2) { free(mt); return NULL; }
            r = malloc(len + strlen(ex2) + 16);
            if(r) sprintf(r, "b2:%s%.*sX%s", mneg ? "-" : "", (int)len, mt + z, ex2);
            free(mt);
            free(ex2);
            return r;
        }
    }
    {
        /* a realnumber, with an optional minus sign */
        const char *q = p, *ip, *fp = NULL, *xs = NULL;
        size_t il, fl = 0, xl = 0;
        int neg = 0, eneg = 0;
        char *evt, *r;
        if(*q == '-') { neg = 1; q++; }
        ip = q;
        while(q < e && isdigit((unsigned char)*q)) q++;
        il = (size_t)(q - ip);
        if(!il) return NULL;
        fp = q;
        if(q < e && *q == '.') {
            fp = ++q;
            while(q < e && isdigit((unsigned char)*q)) q++;
            fl = (size_t)(q - fp);
        }
        if(q < e && (*q == 'e' || *q == 'E')) {
            q++;
            if(q < e && (*q == '+' || *q == '-')) eneg = (*q++ == '-');
            xs = q;
            while(q < e && isdigit((unsigned char)*q)) q++;
            if(q == xs) return NULL;
            while(xs + 1 < q && *xs == '0') xs++;
            xl = (size_t)(q - xs);
            if(xl == 1 && *xs == '0') eneg = 0;
        }
        if(q != e) return NULL;
        evt = malloc(xl + 3);
        if(!evt) return NULL;
        if(xl) sprintf(evt, "%s%.*s", eneg ? "-" : "", (int)xl, xs);
        else strcpy(evt, "0");
        r = _cv_real_digits(neg, ip, il, fp, fl, evt);
        free(evt);
        return r;
    }
}


/* The elements of "{ a, b, c }" split at the top-level commas. */
static int
_cv_split(const char *p, const char *e, const char ***ps, const char ***es,
          int *n) {
    int cap = 0, cnt = 0, depth = 0;
    const char *start = p, *q;
    const char **sp = NULL, **ep = NULL;
    *n = 0;
    for(q = p; q <= e; q++) {
        if(q < e && (*q == '"' || *q == '\'')) {
            const char *c = q + 1;
            while(c < e && *c != *q) c++;
            q = c;
            continue;
        }
        if(q < e && *q == '{') depth++;
        else if(q < e && *q == '}') depth--;
        if(q == e || (*q == ',' && depth == 0)) {
            const char *a = start, *b = q;
            _cv_trim(&a, &b);
            if(a < b || q < e) {
                if(cnt == cap) {
                    cap = cap ? cap * 2 : 8;
                    sp = realloc(sp, cap * sizeof(*sp));
                    ep = realloc(ep, cap * sizeof(*ep));
                    if(!sp || !ep) return -1;
                }
                sp[cnt] = a;
                ep[cnt] = b;
                cnt++;
            }
            start = q + 1;
        }
    }
    *ps = sp; *es = ep; *n = cnt;
    return 0;
}

static int
_cv_cmp_str(const void *a, const void *b) {
    return strcmp(*(char *const *)a, *(char *const *)b);
}

/*
 * Set while a value is compared with single values: a part which is
 * not judged is written as CV_UNKNOWN, so that another part can still tell
 * two values apart.
 */
static int cv_wild;
#define CV_UNKNOWN "\001"

static int cv_faithful(arg_t *arg, asn1p_expr_t *te, int depth);

static char *
_cv_canon_seq(arg_t *arg, asn1p_expr_t *term, const char *p, const char *e,
              int depth) {
    const char **sp = NULL, **ep = NULL;
    int n = 0, i;
    char *out = NULL;
    size_t ol = 0;
    asn1p_expr_t *m, *gm;
    char *used = NULL;
    int bad = 0;
    if(*p != '{' || e[-1] != '}') return NULL;
    p++; e--;
    if(_cv_split(p, e, &sp, &ep, &n)) { free(sp); free(ep); return NULL; }
    used = calloc(n + 1, 1);
    _asn1f_text_add(&out, &ol, "{", 1);
    TQ_FOR(m, &(term->members), next) {
        int group = m->expr_type == ASN_CONSTR_SEQUENCE
                    && (m->marker.flags & EM_EXTENSION_GROUP);
        for(gm = group ? TQ_FIRST(&(m->members)) : m; gm && !bad;
            gm = group ? TQ_NEXT(gm, next) : NULL) {
            size_t nl;
            int found = -1;
            char *c = NULL;
            if(gm->expr_type == A1TC_EXTENSIBLE || !gm->Identifier) continue;
            nl = strlen(gm->Identifier);
            for(i = 0; i < n; i++) {
                if((size_t)(ep[i] - sp[i]) >= nl
                   && !memcmp(sp[i], gm->Identifier, nl)
                   && (ep[i] - sp[i] == (long)nl
                       || strchr(_cv_isws, sp[i][nl]) || sp[i][nl] == '{'
                       || sp[i][nl] == '"')) {
                    found = i;
                    break;
                }
            }
            _asn1f_text_add(&out, &ol, gm->Identifier, nl);
            _asn1f_text_add(&out, &ol, "=", 1);
            if(found >= 0) {
                const char *a = sp[found] + nl, *b = ep[found];
                used[found] = 1;
                _cv_trim(&a, &b);
                c = _cv_canon(arg, gm, a, b, depth + 1);
            } else if(gm->marker.default_value) {
                char *t = _cv_value_text(gm->marker.default_value);
                if(t) {
                    c = _cv_canon(arg, gm, t, t + strlen(t), depth + 1);
                    free(t);
                }
            } else {
                c = strdup("-");
            }
            if(!c && cv_wild) c = strdup(CV_UNKNOWN);
            if(!c) { bad = 1; break; }
            _asn1f_text_add(&out, &ol, c, strlen(c));
            _asn1f_text_add(&out, &ol, ";", 1);
            free(c);
        }
    }
    for(i = 0; i < n; i++)
        if(!used[i]) bad = 1;
    free(sp); free(ep); free(used);
    if(bad) { free(out); return NULL; }
    _asn1f_text_add(&out, &ol, "}", 1);
    return out;
}

static char *
_cv_canon_seqof(arg_t *arg, asn1p_expr_t *term, const char *p, const char *e,
                int depth) {
    const char **sp = NULL, **ep = NULL;
    int n = 0, i, bad = 0;
    char **c;
    char *out = NULL;
    size_t ol = 0;
    asn1p_expr_t *el = TQ_FIRST(&(term->members));
    if(!el || *p != '{' || e[-1] != '}') return NULL;
    p++; e--;
    if(_cv_split(p, e, &sp, &ep, &n)) { free(sp); free(ep); return NULL; }
    c = calloc(n + 1, sizeof(*c));
    for(i = 0; i < n; i++) {
        c[i] = _cv_canon(arg, el, sp[i], ep[i], depth + 1);
        if(!c[i] && cv_wild) c[i] = strdup(CV_UNKNOWN);
        if(!c[i]) bad = 1;
    }
    if(!bad && term->expr_type == ASN_CONSTR_SET_OF)
        qsort(c, n, sizeof(*c), _cv_cmp_str);
    /* the order of unknown elements is not known: only their number */
    for(i = 0; i < n && !bad && term->expr_type == ASN_CONSTR_SET_OF; i++) {
        if(strchr(c[i], *CV_UNKNOWN)) {
            char num[32];
            snprintf(num, sizeof(num), "[%d;" CV_UNKNOWN ";]", n);
            _asn1f_text_add(&out, &ol, num, strlen(num));
            for(i = 0; i < n; i++) free(c[i]);
            free(c); free(sp); free(ep);
            return out;
        }
    }
    _asn1f_text_add(&out, &ol, "[", 1);
    for(i = 0; i < n && !bad; i++) {
        _asn1f_text_add(&out, &ol, c[i], strlen(c[i]));
        _asn1f_text_add(&out, &ol, ";", 1);
    }
    _asn1f_text_add(&out, &ol, "]", 1);
    for(i = 0; i < n; i++) free(c[i]);
    free(c); free(sp); free(ep);
    if(bad) { free(out); return NULL; }
    return out;
}

static int
_cv_days_in_month(int64_t y, int m) {
    static const int mdays[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    int d = mdays[m - 1];
    if(m == 2 && ((y % 4 == 0 && y % 100 != 0) || (y % 400 == 0)))
        d = 29;
    return d;
}

static int64_t
_cv_days_from_civil(int64_t y, int m, int d) {
    int64_t era, yoe, doy, doe;
    y -= (m <= 2);
    era = (y >= 0 ? y : y - 399) / 400;
    yoe = y - era * 400;
    doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

static void
_cv_civil_from_days(int64_t z, int64_t *y_out, int *m_out, int *d_out) {
    int64_t era, doe, yoe, y, doy, mp;
    int d, m;
    z += 719468;
    era = (z >= 0 ? z : z - 146096) / 146097;
    doe = z - era * 146097;
    yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    y = yoe + era * 400;
    doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    mp = (5 * doy + 2) / 153;
    d = (int)(doy - (153 * mp + 2) / 5 + 1);
    m = (int)(mp + (mp < 10 ? 3 : -9));
    *y_out = y + (m <= 2);
    *m_out = m;
    *d_out = d;
}

static int
_cv_parse_digits(const char *p, const char *e, int n, int *out) {
    int v = 0, i;
    if(e - p < n) return 0;
    for(i = 0; i < n; i++) {
        if(!isdigit((unsigned char)p[i])) return 0;
        v = v * 10 + (p[i] - '0');
    }
    *out = v;
    return 1;
}

static int
_cv_mul_frac(char *buf, size_t len, int k) {
    int carry = 0;
    size_t i;
    for(i = len; i > 0; i--) {
        int v = (buf[i - 1] - '0') * k + carry;
        buf[i - 1] = (char)('0' + (v % 10));
        carry = v / 10;
    }
    return carry;
}

static char *
_cv_time_canon(int is_utc, const char *p, const char *e) {
    int64_t year;
    int month, day, hh, mm = 0, ss = 0;
    int have_min = 0, have_sec = 0, is_sec60 = 0;
    int has_tz = 0, off_sec = 0;
    char *frac = NULL;
    size_t frac_len = 0;
    char out[128];
    char *res = NULL;
    size_t rl = 0;

    _cv_trim(&p, &e);
    if(e - p >= 2 && *p == '"' && e[-1] == '"') {
        p++;
        e--;
    }

    if(is_utc) {
        int yy;
        if(!_cv_parse_digits(p, e, 2, &yy)) return NULL;
        p += 2;
        year = (yy >= 50) ? (1900 + yy) : (2000 + yy);
        if(!_cv_parse_digits(p, e, 2, &month)) return NULL;
        p += 2;
        if(!_cv_parse_digits(p, e, 2, &day)) return NULL;
        p += 2;
        if(!_cv_parse_digits(p, e, 2, &hh)) return NULL;
        p += 2;
        if(!_cv_parse_digits(p, e, 2, &mm)) return NULL;
        p += 2;
        if(e - p >= 2 && isdigit((unsigned char)p[0]) && isdigit((unsigned char)p[1])) {
            if(!_cv_parse_digits(p, e, 2, &ss)) return NULL;
            p += 2;
        }
        if(p >= e) return NULL;
        if(*p == 'Z') {
            p++;
            has_tz = 1;
        } else if(*p == '+' || *p == '-') {
            int sign = (*p == '+') ? 1 : -1;
            int oh, om;
            p++;
            if(!_cv_parse_digits(p, e, 2, &oh)) return NULL;
            p += 2;
            if(!_cv_parse_digits(p, e, 2, &om)) return NULL;
            p += 2;
            if(oh > 23 || om > 59) return NULL;
            off_sec = sign * (oh * 3600 + om * 60);
            has_tz = 1;
        } else {
            return NULL;
        }
        if(p != e) return NULL;
        if(month < 1 || month > 12 || day < 1 || day > _cv_days_in_month(year, month))
            return NULL;
        if(hh > 23 || mm > 59 || ss > 59) return NULL;
        (void)has_tz;
    } else {
        int y4;
        if(!_cv_parse_digits(p, e, 4, &y4)) return NULL;
        p += 4;
        year = y4;
        if(!_cv_parse_digits(p, e, 2, &month)) return NULL;
        p += 2;
        if(!_cv_parse_digits(p, e, 2, &day)) return NULL;
        p += 2;
        if(!_cv_parse_digits(p, e, 2, &hh)) return NULL;
        p += 2;
        if(e - p >= 2 && isdigit((unsigned char)p[0]) && isdigit((unsigned char)p[1])) {
            if(!_cv_parse_digits(p, e, 2, &mm)) return NULL;
            p += 2;
            have_min = 1;
            if(e - p >= 2 && isdigit((unsigned char)p[0]) && isdigit((unsigned char)p[1])) {
                if(!_cv_parse_digits(p, e, 2, &ss)) return NULL;
                p += 2;
                have_sec = 1;
            }
        }
        if(p < e && (*p == '.' || *p == ',')) {
            const char *fp;
            p++;
            fp = p;
            while(p < e && isdigit((unsigned char)*p)) p++;
            if(p == fp) return NULL;
            frac_len = (size_t)(p - fp);
            frac = malloc(frac_len + 1);
            if(!frac) return NULL;
            memcpy(frac, fp, frac_len);
            frac[frac_len] = '\0';
        }
        if(p < e) {
            if(*p == 'Z') {
                p++;
                has_tz = 1;
            } else if(*p == '+' || *p == '-') {
                int sign = (*p == '+') ? 1 : -1;
                int oh, om = 0;
                p++;
                if(!_cv_parse_digits(p, e, 2, &oh)) { free(frac); return NULL; }
                p += 2;
                if(e - p >= 2 && isdigit((unsigned char)p[0]) && isdigit((unsigned char)p[1])) {
                    if(!_cv_parse_digits(p, e, 2, &om)) { free(frac); return NULL; }
                    p += 2;
                }
                if(oh > 23 || om > 59) { free(frac); return NULL; }
                off_sec = sign * (oh * 3600 + om * 60);
                has_tz = 1;
            } else {
                free(frac);
                return NULL;
            }
        }
        if(p != e) { free(frac); return NULL; }
        if(month < 1 || month > 12 || day < 1 || day > _cv_days_in_month(year, month)) {
            free(frac);
            return NULL;
        }
        if(hh > 23 || mm > 59 || ss > 60 || (ss == 60 && !have_sec)) {
            free(frac);
            return NULL;
        }
        if(frac && !have_sec) {
            int extra = _cv_mul_frac(frac, frac_len, have_min ? 60 : 3600);
            if(have_min) {
                ss += extra;
            } else {
                mm += extra / 60;
                ss += extra % 60;
            }
        }
        if(frac) {
            while(frac_len > 0 && frac[frac_len - 1] == '0') frac_len--;
        }
        if(ss == 60) {
            is_sec60 = 1;
            ss = 59;
        }
    }

    if(is_utc || has_tz) {
        int64_t days = _cv_days_from_civil(year, month, day);
        int64_t tod = (int64_t)hh * 3600 + (int64_t)mm * 60 + ss - off_sec;
        while(tod < 0) { tod += 86400; days--; }
        while(tod >= 86400) { tod -= 86400; days++; }
        _cv_civil_from_days(days, &year, &month, &day);
        hh = (int)(tod / 3600);
        mm = (int)((tod % 3600) / 60);
        ss = (int)(tod % 60);
    }

    snprintf(out, sizeof(out), "%c:%04lld-%02d-%02dT%02d:%02d:%02d",
             is_utc ? 'U' : (has_tz ? 'Z' : 'L'),
             (long long)year, month, day, hh, mm, is_sec60 ? 60 : ss);
    _asn1f_text_add(&res, &rl, out, strlen(out));
    if(frac && frac_len > 0) {
        _asn1f_text_add(&res, &rl, ".", 1);
        _asn1f_text_add(&res, &rl, frac, frac_len);
    }
    free(frac);
    return res;
}

/* The canonical form of the quoted notation of a time value (X.680 38) */
static char *
_cv_text_time_canon(int kind, const char *p, const char *e) {
    char *out;
    int n;
    _cv_trim(&p, &e);
    if(e - p < 2 || *p != '"' || e[-1] != '"') return NULL;
    p++;
    e--;
    out = malloc((size_t)(e - p) + 1);
    if(!out) return NULL;
    n = asn_time_canonical((asn_time_kind_e)kind, p, (size_t)(e - p), out);
    if(n < 0) {
        free(out);
        return NULL;
    }
    out[n] = '\0';
    return out;
}

/*
 * Set while a value is compared with those of an object set: a text is then
 * given only where two different texts are two values.
 */
static arg_t *cv_strict;

static char *cv_oid(const char *p, int relative);

/*
 * A cstring as it is written; NULL for the other notations of a string and
 * where it has a line break (X.680 12.14.1).
 */
static char *
cv_cstring(const char *p, const char *e) {
    while(p < e && isspace((unsigned char)*p)) p++;
    while(e > p && isspace((unsigned char)e[-1])) e--;
    if(e - p < 2 || *p != '"' || e[-1] != '"' || memchr(p, '\n', e - p))
        return NULL;
    return strndup(p, e - p);
}

/*
 * The octets of an hstring or a bstring as hexadecimal digits, the last
 * octet filled with 0 bits (X.680 23.3); NULL for another notation.
 */
static char *
cv_octets(const char *p, const char *e) {
    char *r, *o;
    int bits, digits = 0, byte = 0;
    while(p < e && isspace((unsigned char)*p)) p++;
    while(e > p && isspace((unsigned char)e[-1])) e--;
    if(e - p < 3 || *p != '\'' || e[-2] != '\''
       || (e[-1] != 'H' && e[-1] != 'B'))
        return NULL;
    bits = e[-1] == 'H' ? 4 : 1;
    r = o = malloc((size_t)(e - p) + 3);
    if(!r) return NULL;
    for(p++; p < e - 2; p++) {
        int d;
        if(isspace((unsigned char)*p)) continue;
        if(*p >= '0' && *p <= '9') d = *p - '0';
        else if(*p >= 'A' && *p <= 'F') d = *p - 'A' + 10;
        else d = 16;
        if(d >= (1 << bits)) {
            free(r);
            return NULL;
        }
        byte = (byte << bits) | d;
        digits += bits;
        if(digits == 8) {
            o += sprintf(o, "%02X", byte);
            digits = byte = 0;
        }
    }
    if(digits) o += sprintf(o, "%02X", byte << (8 - digits));
    *o = '\0';
    return r;
}

static char *
_cv_canon(arg_t *arg, asn1p_expr_t *te, const char *p, const char *e,
          int depth) {
    asn1p_expr_t *term;
    char *r = NULL;
    size_t rl = 0;
    _cv_trim(&p, &e);
    if(p == e || depth > CV_DEPTH) return NULL;
    term = WITH_MODULE(te->module ? te->module : arg->mod,
                       asn1f_find_terminal_type_ex(arg->asn, arg->ns, te));
    if(!term) return NULL;
    if(cv_wild && depth > 0 && !(term->expr_type & ASN_CONSTR_MASK)
       && !cv_faithful(arg, te, depth))
        return strdup(CV_UNKNOWN);
    /* a name: a value reference or a named number, an enumerator */
    if(islower((unsigned char)*p)) {
        const char *q = p;
        char nm[128];
        while(q < e && (isalnum((unsigned char)*q) || *q == '-')) q++;
        if(q == e && (size_t)(e - p) < sizeof(nm)) {
            asn1p_expr_t *m, *sym;
            memcpy(nm, p, e - p);
            nm[e - p] = '\0';
            if(term->expr_type == ASN_BASIC_INTEGER
               || term->expr_type == ASN_BASIC_ENUMERATED) {
                TQ_FOR(m, &(term->members), next) {
                    if(m->expr_type == A1TC_UNIVERVAL && m->Identifier
                       && !strcmp(m->Identifier, nm) && m->value
                       && m->value->type == ATV_INTEGER) {
                        char t[64];
                        snprintf(t, sizeof(t), "%s",
                                 asn1p_itoa(m->value->value.v_integer));
                        return strdup(t);
                    }
                }
            }
            sym = _asn1f_setting_symbol(arg, nm);
            if(sym && sym->meta_type == AMT_VALUE && sym->value) {
                char *t = _cv_value_text(sym->value);
                if(t) {
                    r = _cv_canon(arg, te, t, t + strlen(t), depth + 1);
                    free(t);
                    return r;
                }
            }
            return NULL;
        }
    }
    switch(term->expr_type) {
    case ASN_CONSTR_SEQUENCE:
    case ASN_CONSTR_SET:
        return _cv_canon_seq(arg, term, p, e, depth);
    case ASN_CONSTR_SEQUENCE_OF:
    case ASN_CONSTR_SET_OF:
        return _cv_canon_seqof(arg, term, p, e, depth);
    case ASN_CONSTR_CHOICE: {
        const char *q = p;
        asn1p_expr_t *m;
        while(q < e && (isalnum((unsigned char)*q) || *q == '-')) q++;
        TQ_FOR(m, &(term->members), next) {
            const char *c = q, *a;
            char *sub;
            if(!m->Identifier || (size_t)(q - p) != strlen(m->Identifier)
               || memcmp(p, m->Identifier, q - p))
                continue;
            while(c < e && strchr(_cv_isws, *c)) c++;
            if(c >= e || *c != ':') return NULL;
            a = c + 1;
            sub = _cv_canon(arg, m, a, e, depth + 1);
            if(!sub) return NULL;
            _asn1f_text_add(&r, &rl, m->Identifier, strlen(m->Identifier));
            _asn1f_text_add(&r, &rl, ":", 1);
            _asn1f_text_add(&r, &rl, sub, strlen(sub));
            free(sub);
            return r;
        }
        return NULL;
    }
    case ASN_BASIC_REAL:
        return _cv_real_canon(p, e);
    case ASN_BASIC_UTCTime:
    case ASN_BASIC_GeneralizedTime:
        return _cv_time_canon(term->expr_type == ASN_BASIC_UTCTime, p, e);
    case ASN_BASIC_TIME:
    case ASN_BASIC_DATE:
    case ASN_BASIC_TIME_OF_DAY:
    case ASN_BASIC_DATE_TIME:
    case ASN_BASIC_DURATION:
        /* The same abstract value however written (X.680 38.2.3, 38.3) */
        return _cv_text_time_canon(asn1f_time_kind(term->expr_type), p, e);
    case ASN_BASIC_INTEGER: {
        char *endp;
        char *t = strndup(p, e - p);
        long long v;
        char out[64];
        if(!t) return NULL;
        v = strtoll(t, &endp, 10);
        if(*endp || endp == t) { free(t); return NULL; }
        free(t);
        snprintf(out, sizeof(out), "%lld", v);
        return strdup(out);
    }
    case ASN_BASIC_OBJECT_IDENTIFIER:
    case ASN_BASIC_RELATIVE_OID:
        if(cv_strict) {
            char *t = strndup(p, e - p);
            r = t ? cv_oid(t, term->expr_type == ASN_BASIC_RELATIVE_OID) : NULL;
            free(t);
            return r;
        }
        /* FALL THROUGH */
    default:
        if(cv_strict && term->expr_type == ASN_BASIC_OCTET_STRING)
            return cv_octets(p, e);
        if(cv_strict && (term->expr_type & ASN_STRING_MASK))
            return cv_cstring(p, e);
        /* the spaces of a cstring are characters of it (X.680 12.14) */
        if((term->expr_type & ASN_STRING_MASK) && (r = cv_cstring(p, e)))
            return r;
        /* everything else is compared as it is written, without the spaces */
        for(; p < e; p++)
            if(!strchr(_cv_isws, *p) && _asn1f_text_add(&r, &rl, p, 1))
                return NULL;
        return r;
    }
}

/*
 * Are the values of one composite field one value (X.682 10.19 a)? -1 when
 * the field is not of a composite type or a value cannot be read.
 */
static int
_asn1f_composite_same(arg_t *arg, asn1p_expr_t *field, const asn1p_value_t *va,
                      const asn1p_value_t *vb) {
    asn1p_expr_t *ft = TQ_FIRST(&field->members);
    asn1p_expr_t *term;
    char *ta, *tb, *ca, *cb;
    int same = -1;
    if(!ft || field->expr_type != A1TC_CLASSFIELD_FTVFS) return -1;
    /* not one of the types below, told without a look-up for each pair of
     * objects of a large set */
    if(ft->expr_type == ASN_BASIC_INTEGER
       || ft->expr_type == ASN_BASIC_OBJECT_IDENTIFIER
       || ft->expr_type == ASN_BASIC_RELATIVE_OID)
        return -1;
    term = WITH_MODULE(field->module ? field->module : arg->mod,
                       asn1f_find_terminal_type_ex(arg->asn, arg->ns, ft));
    if(!term) return -1;
    switch(term->expr_type) {
    case ASN_CONSTR_SEQUENCE:
    case ASN_CONSTR_SET:
    case ASN_CONSTR_CHOICE:
    case ASN_CONSTR_SEQUENCE_OF:
    case ASN_CONSTR_SET_OF:
    case ASN_BASIC_UTCTime:
    case ASN_BASIC_GeneralizedTime:
    case ASN_BASIC_TIME:
    case ASN_BASIC_DATE:
    case ASN_BASIC_TIME_OF_DAY:
    case ASN_BASIC_DATE_TIME:
    case ASN_BASIC_DURATION:
        break;
    default:
        return -1;
    }
    ta = _cv_value_text(va);
    tb = _cv_value_text(vb);
    if(ta && tb) {
        ca = _cv_canon(arg, ft, ta, ta + strlen(ta), 0);
        cb = _cv_canon(arg, ft, tb, tb + strlen(tb), 0);
        if(ca && cb) same = strcmp(ca, cb) == 0;
        free(ca); free(cb);
    }
    free(ta); free(tb);
    return same;
}

/*
 * Whether two values of the type which _cv_canon() writes differently are two
 * values: not where a leaf is compared as it is written (strings have more
 * than one notation), and OBJECT IDENTIFIER is read by cv_oid() alone.
 */
static int
cv_faithful(arg_t *arg, asn1p_expr_t *te, int depth) {
    asn1p_expr_t *term, *m;
    if(depth > CV_DEPTH) return 0;
    term = WITH_MODULE(te->module ? te->module : arg->mod,
                       asn1f_find_terminal_type_ex(arg->asn, arg->ns, te));
    if(!term) return 0;
    switch(term->expr_type) {
    case ASN_BASIC_INTEGER:
    case ASN_BASIC_ENUMERATED:
    case ASN_BASIC_BOOLEAN:
    case ASN_BASIC_NULL:
    case ASN_BASIC_UTCTime:
    case ASN_BASIC_GeneralizedTime:
        return 1;
    case ASN_CONSTR_SEQUENCE:
    case ASN_CONSTR_SET:
    case ASN_CONSTR_CHOICE:
    case ASN_CONSTR_SEQUENCE_OF:
    case ASN_CONSTR_SET_OF:
        TQ_FOR(m, &(term->members), next) {
            if(m->expr_type != A1TC_EXTENSIBLE
               && !cv_faithful(arg, m, depth + 1))
                return 0;
        }
        return 1;
    case ASN_BASIC_OBJECT_IDENTIFIER:
    case ASN_BASIC_RELATIVE_OID:
    case ASN_BASIC_OCTET_STRING:
        return cv_strict != NULL;
    default:
        if(cv_strict && (term->expr_type & ASN_STRING_MASK)) return 1;
        return asn1f_time_kind(term->expr_type) >= 0;
    }
}

/*
 * "{ 1 name(2) 3 }" as "1 2 3"; NULL where an arc is written another way
 * (X.680 32.3: a name alone needs the OID tree or a value reference).
 */
static char *
cv_oid(const char *p, int relative) {
    char *r = NULL;
    size_t rl = 0;
    size_t arcs = 0;
    unsigned long long head[2] = { 0, 0 };    /* the first two arcs */
    _asn1f_text_add(&r, &rl, "", 0);
    while(isspace((unsigned char)*p)) p++;
    if(*p++ != '{') goto unknown;
    for(;;) {
        const char *num;
        int paren = 0;
        while(isspace((unsigned char)*p)) p++;
        if(*p == '}') return r;
        if(islower((unsigned char)*p)) {
            const char *name = p;
            size_t name_len;
            while(isalnum((unsigned char)*p) || *p == '-') p++;
            name_len = (size_t)(p - name);
            while(isspace((unsigned char)*p)) p++;
            if(*p != '(') {    /* registered alone (X.680 32.7, 32.8) */
                char out[24];
                long n = !relative && arcs <= 2 ? asn1p_oid_registered_arc(arcs,
                             head[0], head[1], name, name_len) : -1;
                if(n < 0) goto unknown;
                if(arcs < 2) head[arcs] = (unsigned long long)n;
                arcs++;
                snprintf(out, sizeof(out), "%ld ", n);
                if(_asn1f_text_add(&r, &rl, out, strlen(out))) goto unknown;
                continue;
            }
            p++;
            paren = 1;
            while(isspace((unsigned char)*p)) p++;
        }
        num = p;
        while(isdigit((unsigned char)*p)) p++;
        if(p == num || _asn1f_text_add(&r, &rl, num, p - num)
           || _asn1f_text_add(&r, &rl, " ", 1))
            goto unknown;
        if(arcs < 2) head[arcs] = strtoull(num, NULL, 10);
        arcs++;
        while(isspace((unsigned char)*p)) p++;
        if(paren && *p++ != ')') goto unknown;
    }
unknown:
    free(r);
    return NULL;
}

/*
 * The canonical text of a value of the type, an ASN_BASIC_ type kind; NULL
 * where it is not known.  REAL numbers of base 2 and 10 are not told apart.
 */
static char *
cv_of_value(arg_t *arg, asn1p_expr_t *type, asn1p_expr_type_e kind,
            const asn1p_value_t *v) {
    char *text;
    char *c = NULL;
    if(kind == ASN_BASIC_REAL) {
        char num[40];
        if(v->type == ATV_REAL)
            snprintf(num, sizeof(num), "%.17g", v->value.v_double);
        else if(v->type == ATV_INTEGER)
            snprintf(num, sizeof(num), "%.17g", (double)v->value.v_integer);
        else if(v->type == ATV_UNPARSED) {
            /* { mantissa, base, exponent } which a double holds exactly */
            double d = 0.0;
            char *text10 = NULL, *b2m = NULL, *b2e = NULL;
            int exact = asn1f_real_mantissa_value(v, &d, &text10, &b2m,
                                                  &b2e) == 1
                        && !text10
                        /* base 2: a mantissa and a value which fit */
                        && (!b2m || (strlen(b2m) <= 15 && d > -1e300
                                     && d < 1e300
                                     && (d > 1e-300 || d < -1e-300)));
            free(text10);
            free(b2m);
            free(b2e);
            if(!exact) return NULL;
            snprintf(num, sizeof(num), "%.17g", d);
        } else
            return NULL;
        return strdup(num);
    }
    text = _cv_value_text(v);
    if(text)
        c = (kind == ASN_BASIC_OBJECT_IDENTIFIER
             || kind == ASN_BASIC_RELATIVE_OID)
                ? cv_oid(text, kind == ASN_BASIC_RELATIVE_OID)
                : _cv_canon(arg, type, text, text + strlen(text), 0);
    free(text);
    return c;
}

/* 0 where two canonical texts differ in a part which is known in both */
static int
cv_may_be(const char *a, const char *b) {
    while(*a || *b) {
        if(*a == *CV_UNKNOWN || *b == *CV_UNKNOWN) {
            const char **other = *a == *CV_UNKNOWN ? &b : &a;
            int level = 0, quoted = 0;
            if(*a == *CV_UNKNOWN) a++; else b++;
            for(; **other; (*other)++) {
                char ch = **other;
                if(ch == '"') quoted = !quoted;
                else if(quoted) continue;
                else if(ch == '{' || ch == '[') level++;
                else if((ch == '}' || ch == ']') && level) level--;
                else if(!level && (ch == ';' || ch == '}' || ch == ']'))
                    break;
            }
        } else if(*a++ != *b++) {
            return 0;
        }
    }
    return 1;
}

/* Whether c is among the values of ct */
enum cv_in { CV_NOT, CV_MAYBE, CV_IS };

/*
 * all: the extension additions listed are all there are, as for the notation
 * of a value (X.680 17.14); else an extension marker admits any.
 */
static enum cv_in
cv_among(arg_t *arg, asn1p_expr_t *type, const asn1p_constraint_t *ct,
         const char *c, asn1p_expr_type_e kind, int all) {
    enum cv_in in = CV_NOT, x, y;
    char *other;

    switch(ct->type) {
    case ACT_CA_SET:
        if(ct->el_count != 1) return CV_MAYBE;
        /* FALL THROUGH */
    case ACT_CA_UNI:
    case ACT_CA_CSV:
        for(unsigned i = 0; i < ct->el_count; i++) {
            if(all && ct->elements[i]->type == ACT_EL_EXT) continue;
            x = cv_among(arg, type, ct->elements[i], c, kind, all);
            if(x > in) in = x;
        }
        return in;
    case ACT_CA_EXC:
        if(ct->el_count != 2) return CV_MAYBE;
        x = cv_among(arg, type, ct->elements[0], c, kind, all);
        y = cv_among(arg, type, ct->elements[1], c, kind, all);
        if(x == CV_NOT || y == CV_IS) return CV_NOT;
        return x == CV_IS && y == CV_NOT ? CV_IS : CV_MAYBE;
    case ACT_CA_AEX:
        if(ct->el_count != 1) return CV_MAYBE;
        x = cv_among(arg, type, ct->elements[0], c, kind, all);
        return x == CV_IS ? CV_NOT : x == CV_NOT ? CV_IS : CV_MAYBE;
    case ACT_EL_VALUE:
        other = cv_of_value(arg, type, kind, ct->value);
        if(!other || !cv_may_be(other, c)) {
            in = other ? CV_NOT : CV_MAYBE;
        } else {
            in = strchr(other, *CV_UNKNOWN) || strchr(c, *CV_UNKNOWN)
                ? CV_MAYBE : CV_IS;
        }
        free(other);
        return in;
    default:
        return CV_MAYBE;
    }
}

int
asn1f_value_is_none_of(arg_t *arg, asn1p_expr_t *type, const asn1p_value_t *v,
                       const asn1p_constraint_t *values, int all) {
    asn1p_expr_t *term = WITH_MODULE(type->module ? type->module : arg->mod,
        asn1f_find_terminal_type_ex(arg->asn, arg->ns, type));
    char *c;
    int none;

    if(!term) return 0;
    cv_strict = arg;
    if(term->expr_type != ASN_BASIC_REAL
       && term->expr_type != ASN_BASIC_OBJECT_IDENTIFIER
       && term->expr_type != ASN_BASIC_RELATIVE_OID
       && !(term->expr_type & ASN_CONSTR_MASK)
       && !cv_faithful(arg, type, 0)) {
        cv_strict = NULL;
        return 0;
    }
    cv_wild = 1;
    c = cv_of_value(arg, type, term->expr_type, v);
    none = c && cv_among(arg, type, values, c, term->expr_type, all) == CV_NOT;
    free(c);
    cv_wild = 0;
    cv_strict = NULL;
    return none;
}

static int
_asn1f_unique_same(arg_t *arg, asn1p_expr_t *field, asn1p_expr_t *a,
                   asn1p_expr_t *b) {
    if(a->value && b->value) {
        const asn1p_value_t *va = _asn1f_unique_abstract_value(arg, a);
        const asn1p_value_t *vb = _asn1f_unique_abstract_value(arg, b);
        int r = _asn1f_composite_same(arg, field, va, vb);
        if(r >= 0) return r;
        if((a->value->type == ATV_REFERENCED
            || b->value->type == ATV_REFERENCED)
           && va->type != ATV_REFERENCED && vb->type != ATV_REFERENCED)
            return asn1p_value_compare(va, vb) == 0;
    }
    return asn1p_expr_compare(a, b) == 0;
}

int
asn1f_unique_values_same(arg_t *arg, asn1p_expr_t *field, asn1p_expr_t *a,
                         asn1p_expr_t *b) {
    return _asn1f_unique_same(arg, field, a, b);
}

/*
 * The value of an identifier field in an object: the setting or, when the
 * object omits it, the DEFAULT of the field (X.681 9.7: the value an object
 * has in the field, a default included). NULL when it has none.
 */
static const asn1p_value_t *
_asn1f_unique_cell_value(arg_t *arg, const struct asn1p_ioc_cell_s *c) {
    if(c->value) return _asn1f_unique_abstract_value(arg, c->value);
    if((c->field->marker.flags & EM_DEFAULT) == EM_DEFAULT
       && c->field->marker.default_value) {
        asn1p_expr_t tmp = *c->field;
        tmp.meta_type = AMT_VALUE;
        tmp.value = c->field->marker.default_value;
        return _asn1f_unique_abstract_value(arg, &tmp);
    }
    return NULL;
}

/* Only a single, direct INTEGER UNIQUE with every setting present.
 * On any uncertainty preserve the original (i,j,column) error order. */
static int
distinct_numbers(const asn1p_ioc_table_t *it) {
    const asn1p_ioc_row_t *first = it->row[0];
    genhash_t *keys;
    size_t i;
    keys = asn1f_integer_index();
    for(i = 0; i < it->rows; i++) {
        asn1c_integer_t *n = row_number(first, it->row[i]);
        if(!n || !asn1f_first_key(&keys, n)) break;
    }
    genhash_destroy(keys);
    return i == it->rows;
}

static int
_asn1f_check_unique_fields(arg_t *arg, asn1p_expr_t *set) {
    const asn1p_ioc_table_t *it = set->ioc_table;

    if(!it) return 0;
    /* objects which differ only in their links share every value */
    for(size_t i = 0; i < it->rows; i++) {
        const asn1p_ioc_row_t *a = it->row[i];
        for(size_t c = 0; a->twin && c < a->columns; c++) {
            const struct asn1p_ioc_cell_s *cell = &a->column[c];
            const asn1p_value_t *v;
            arg_t *saved_ot_arg = g_ot_arg, here = *arg;
            int same = 1;

            if(!cell->field->unique) continue;
            v = cell->value ? cell->value->value
                            : _asn1f_unique_cell_value(arg, cell);
            if(!v) continue;
            here.expr = set;
            g_ot_arg = &here;
            for(asn1p_ioc_row_t *o = a->twin; o && same != 0; o = o->twin)
                same = _asn1f_same_object(it->row[i], o);
            g_ot_arg = saved_ot_arg;
            if(same != 0) continue;
            FATAL("Information object set %s at line %d has two different "
                  "objects with the value %s in the identifier field %s: a "
                  "value of an identifier field shall be unambiguous within "
                  "an information object set (X.681 9.7)",
                  set->Identifier, set->_lineno,
                  asn1f_printable_value((asn1p_value_t *)(uintptr_t)v),
                  cell->field->Identifier);
            return -1;
        }
    }
    if(!arg->debug && it->rows && distinct_numbers(it)) return 0;
    for(size_t i = 0; i < it->rows; i++) {
        const asn1p_ioc_row_t *a = it->row[i];
        for(size_t j = i + 1; j < it->rows; j++) {
            const asn1p_ioc_row_t *b = it->row[j];
            if(a->columns != b->columns) continue;
            if(asn1p_ioc_row_match(a, b) == 0) continue;
            for(size_t c = 0; c < a->columns; c++) {
                const struct asn1p_ioc_cell_s *ca = &a->column[c];
                const struct asn1p_ioc_cell_s *cb = &b->column[c];
                const asn1p_value_t *va;
                if(!ca->field->unique) continue;
                if(ca->value && cb->value) {
                    if(!_asn1f_unique_same(arg, ca->field, ca->value, cb->value))
                        continue;
                    va = ca->value->value;
                } else {
                    /* an omitted field has its DEFAULT, if it has one */
                    const asn1p_value_t *vb;
                    va = _asn1f_unique_cell_value(arg, ca);
                    vb = _asn1f_unique_cell_value(arg, cb);
                    int cs;
                    if(!va || !vb) continue;
                    cs = _asn1f_composite_same(arg, ca->field, va, vb);
                    if(cs == 0) continue;
                    if(cs < 0
                       && (va->type == ATV_REFERENCED
                           || vb->type == ATV_REFERENCED
                           || asn1p_value_compare(va, vb) != 0))
                        continue;
                }
                FATAL("Information object set %s at line %d has two "
                      "different objects with the value %s in the "
                      "identifier field %s%s: a value of an identifier "
                      "field shall be unambiguous within an information "
                      "object set (X.681 9.7)",
                      set->Identifier, set->_lineno,
                      asn1f_printable_value((asn1p_value_t *)(uintptr_t)va),
                      ca->field->Identifier,
                      (ca->value && cb->value) ? ""
                                               : " (an omitted field has "
                                                 "its DEFAULT)");
                return -1;
            }
        }
    }
    return 0;
}

/*
 * The type of a value or value set field written as the ObjectClassFieldType
 * CL.&f (X.681 14.1) denotes the Type of the fixed-type field f (14.3). When f
 * is a type field or a variable-type field the notation is an open type, and
 * an open type shall not be used, directly or indirectly, in the definition
 * of the type of a value or value set field of an information object class
 * (X.681 14.2 a, 14.4).
 */
static int
_asn1f_check_class_field_types(arg_t *arg) {
	asn1p_expr_t *eclass = arg->expr;
	asn1p_expr_t *fld;

	TQ_FOR(fld, &(eclass->members), next) {
		asn1p_expr_t *ft;
		asn1p_expr_t *oc, *of;
		const asn1p_ref_t *r;
		asn1p_ref_t first;
		if(fld->meta_type != AMT_OBJECTFIELD
		   || (fld->expr_type != A1TC_CLASSFIELD_FTVFS
		       && fld->expr_type != A1TC_CLASSFIELD_FTVSFS))
			continue;
		ft = TQ_FIRST(&(fld->members));
		r = ft ? ft->reference : NULL;
		if(!r || r->comp_count < 2
		   || r->components[0].lex_type != RLT_CAPITALS
		   || (r->components[1].lex_type != RLT_AmpUppercase
		       && r->components[1].lex_type != RLT_Amplowercase))
			continue;
		first = *r;
		first.comp_count = 1;
		oc = WITH_MODULE(fld->module ? fld->module : arg->mod,
				 asn1f_lookup_symbol(arg, NULL, &first));
		if(oc && oc->expr_type == A1TC_REFERENCE && oc->reference)
			oc = WITH_MODULE(oc->module ? oc->module : arg->mod,
				asn1f_lookup_symbol(arg, oc->rhs_pspecs,
						    oc->reference));
		if(!oc || oc->expr_type != A1TC_CLASSDEF) continue;
		of = asn1f_class_ref_field(arg, oc, r);
		if(!of) continue;
		if(of->expr_type == A1TC_CLASSFIELD_TFS
		   || of->expr_type == A1TC_CLASSFIELD_VTVFS
		   || of->expr_type == A1TC_CLASSFIELD_VTVSFS) {
			FATAL("The type of the field %s of the class %s at line %d "
			      "is %s.%s, which denotes an open type (the field %s "
			      "of %s is a %s field): the notation shall not be used "
			      "in the definition of the type of a value or value "
			      "set field of a class (X.681 14.2 a, 14.4)",
			      fld->Identifier, eclass->Identifier, fld->_lineno,
			      first.components[0].name, r->components[1].name,
			      r->components[1].name, oc->Identifier,
			      of->expr_type == A1TC_CLASSFIELD_TFS
				  ? "type" : "variable-type value");
			return -1;
		}
	}
	return 0;
}

/* The class "cls" stands for, named in module mod */
static asn1p_expr_t *
_asn1f_class_named(arg_t *arg, asn1p_module_t *mod, asn1p_expr_t *expr) {
    arg_t other = *arg;
    other.mod = mod;
    other.ns = asn1_namespace_new_from_module(mod, 0);
    expr = asn1f_find_terminal_type(&other, expr);
    asn1_namespace_free(other.ns);
    return expr;
}

/*
 * The DEFAULT object of an object field is an object of the class of the
 * field (X.681 9.11), so it matches the syntax of that class (11.6). It is
 * read to check that, the settings are not kept.
 */
static int
_asn1f_check_default_objects(arg_t *arg) {
	asn1p_expr_t *eclass = arg->expr;
	asn1p_expr_t *fld;

	if(eclass->lhs_params) return 0;	/* read in the instances */

	TQ_FOR(fld, &(eclass->members), next) {
		const asn1p_value_t *dv = fld->marker.default_value;
		asn1p_expr_t *oc, obj;
		struct asn1p_ioc_row_s *row;
		arg_t sub;
		int ret;
		char name[128];
		const uint8_t *text, *end;

		if(fld->expr_type == A1TC_CLASSFIELD_OFS && dv
		   && dv->type == ATV_REFERENCED && fld->reference) {
			asn1p_expr_t *o, *want;
			asn1p_module_t *m = fld->module ? fld->module
							: arg->mod;
			oc = WITH_MODULE(m,
				asn1f_lookup_symbol(arg, NULL, fld->reference));
			want = oc ? _asn1f_class_named(arg, m, oc) : NULL;
			o = WITH_MODULE(m, asn1f_lookup_symbol(arg, NULL,
						dv->value.reference));
			if(want && want->meta_type == AMT_OBJECTCLASS
			   && (!o || _asn1f_class_named(arg, o->module, o)
						!= want)) {
				FATAL("The DEFAULT %s of %s.%s at line %d is "
					"not an object of class %s (X.681 "
					"9.10)",
					asn1f_printable_value((asn1p_value_t *)
						(uintptr_t)dv),
					eclass->Identifier, fld->Identifier,
					fld->_lineno, want->Identifier);
				return -1;
			}
			continue;
		}
		if(fld->meta_type != AMT_OBJECTFIELD || !dv
		   || dv->type != ATV_UNPARSED || !fld->reference
		   || (fld->expr_type != A1TC_CLASSFIELD_OFS
		       && !_asn1f_field_has_class_type(arg, fld)))
			continue;
		oc = WITH_MODULE(fld->module ? fld->module : arg->mod,
			asn1f_lookup_symbol(arg, NULL, fld->reference));
		if(!oc || oc->meta_type != AMT_OBJECTCLASS
		   || oc->expr_type != A1TC_CLASSDEF || !oc->with_syntax)
			continue;
		text = dv->value.string.buf;
		end = text + dv->value.string.size;
		if(end - text < 2 || *text != '{' || end[-1] != '}') continue;

		obj = *eclass;
		snprintf(name, sizeof(name), "%s.%s", eclass->Identifier,
			 fld->Identifier);
		obj.Identifier = name;
		obj._lineno = fld->_lineno;
		sub = *arg;
		sub.expr = &obj;

		row = asn1p_ioc_row_new(oc);
		assert(row);
		ret = _asn1f_parse_object_text(&sub, oc, row, text + 1,
					       end - 1, 0);
		asn1p_ioc_row_delete(row);
		if(ret) return -1;
	}
	return 0;
}

int
asn1f_parse_class_object(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *eclass;
    enum {
        FROM_VALUE,
        FROM_CONSTRAINT,
        FROM_ARITHMETIC,
    } source = FROM_VALUE;

	if(expr->meta_type == AMT_OBJECTCLASS && expr->expr_type == A1TC_CLASSDEF
	   && (_asn1f_check_class_field_types(arg) != 0
	       || _asn1f_check_default_objects(arg) != 0))
		return -1;

	if(expr->ioc_table && expr->ioc_table->state == 2)
		return 0;	/* Already computed (as an operand of another set) */

	if(expr->meta_type == AMT_VALUE
	&& expr->expr_type == A1TC_REFERENCE
	&& expr->value && expr->value->type == ATV_UNPARSED) {
        source = FROM_VALUE;
    } else if(expr->meta_type != AMT_VALUESET
	|| expr->expr_type != A1TC_REFERENCE) {
        return 0;
    } else if(expr->value && expr->value->type == ATV_UNPARSED) {
        source = FROM_VALUE;
    } else if(!expr->value) {
        if(asn1f_object_set_is_arithmetic(arg, expr->constraints)) {
            source = FROM_ARITHMETIC;
        } else if(_asn1f_constraint_looks_like_object_set(arg, expr->constraints)) {
            source = FROM_CONSTRAINT;
        } else {
            return 0;
        }
    } else {
        return 0;
    }

	/*
	 * Find the governing class.
	 */
	eclass = asn1f_find_terminal_type(arg, expr);
	if(!eclass
	|| eclass->meta_type != AMT_OBJECTCLASS
	|| eclass->expr_type != A1TC_CLASSDEF) {
		return 0;
	}

	DEBUG("Value %s of CLASS %s found at line %d",
		expr->Identifier, eclass->Identifier, expr->_lineno);

    struct parse_object_key key = {
        .arg = arg,
        .expr = expr,
        .eclass = eclass,
        .sequence = eclass->_type_unique_index
    };

    if(!expr->ioc_table) {
        expr->ioc_table = asn1p_ioc_table_new();
    }

    if(!eclass->ioc_table) {
        eclass->ioc_table = asn1p_ioc_table_new();
    }

    switch(source) {
    case FROM_ARITHMETIC:
        if(_asn1f_parse_object_set_arithmetic(arg, expr, eclass) != 0) {
            return -1;
        }
        return _asn1f_check_unique_fields(arg, expr);
    case FROM_VALUE:
        if(_asn1f_parse_object_cb(expr->value->value.string.buf + 1,
                           expr->value->value.string.size - 2, &key)
           != 0) {
            return -1;
        }
        break;
    case FROM_CONSTRAINT:
        key.class_rows.keys = asn1f_integer_index();
        key.set_rows.keys = asn1f_integer_index();
        int rc = _asn1f_foreach_unparsed(arg, expr->constraints,
                                         _asn1f_parse_object_cb, &key);
        genhash_destroy(key.class_rows.keys);
        genhash_destroy(key.set_rows.keys);
        if(rc != 0) {
            return -1;
        }
    }

    eclass->_type_unique_index = key.sequence;
    expr->ioc_table->state = 2;

	return _asn1f_check_unique_fields(arg, expr);
}

#define	SKIPSPACES	for(; buf < bend && isspace(*buf); buf++)

/*
 * The next occurrence of the literal `token` of a WITH SYNTAX in the text
 * of an object, as a word of its own (OBJECT is not the start of OBJECTS) and
 * outside the braces and the strings of a setting; NULL when there is none.
 */
static const uint8_t *
_asn1f_find_literal(const uint8_t *buf, const uint8_t *bend,
                    const char *token) {
    size_t tl = strlen(token);
    int depth = 0;
    const uint8_t *q;
    for(q = buf; q < bend; q++) {
        if(*q == '"' || *q == '\'') {
            const uint8_t *c = q + 1;
            while(c < bend && *c != *q) c++;
            q = c;
            continue;
        }
        if(*q == '{') depth++;
        else if(*q == '}') depth--;
        if(depth > 0 || (size_t)(bend - q) < tl) continue;
        if(memcmp(q, token, tl)) continue;
        if(_asn1f_isident((unsigned char)token[0]) && q > buf
           && _asn1f_isident(q[-1]))
            continue;
        /* "M.ID" is a reference, its second word is no literal */
        if(_asn1f_isident((unsigned char)token[0]) && q > buf + 1
           && q[-1] == '.' && _asn1f_isident(q[-2]))
            continue;
        if(_asn1f_isident((unsigned char)token[tl - 1]) && q + tl < bend
           && _asn1f_isident(q[tl]))
            continue;
        return q;
    }
    return NULL;
}

/*
 * Where one "Setting" (X.681 11.7: a type, value, value set, object or object
 * set) ends. Needed when the defined syntax has no literal before the next
 * setting (X.681 10.8, 11.6), so that nothing but the notation itself says so.
 */
static const uint8_t *
_asn1f_skip_space(const uint8_t *p, const uint8_t *bend) {
    while(p < bend) {
        /* white space and comments (X.680 12.6) only separate items */
        const size_t n = *p == '-' || *p == '/'
            ? _asn1f_lex_end((const char *)p, bend - p, 0) : 0;
        if(n) p += n;
        else if(isspace(*p)) p++;
        else break;
    }
    return p;
}

/* Past the bracketed group that starts at p, strings skipped. */
static const uint8_t *
_asn1f_skip_group(const uint8_t *p, const uint8_t *bend) {
    int depth = 0;
    for(; p < bend; p++) {
        if(*p == '"' || *p == '\'') {
            uint8_t q = *p;
            for(p++; p < bend && *p != q; p++);
            if(p >= bend) break;
        } else if(*p == '{' || *p == '(' || *p == '[') {
            depth++;
        } else if(*p == '}' || *p == ')' || *p == ']') {
            if(--depth <= 0) return p + 1;
        }
    }
    return bend;
}

static const uint8_t *
_asn1f_word_end(const uint8_t *p, const uint8_t *bend) {
    while(p < bend && (_asn1f_isident(*p) || *p == '&')) p++;
    return p;
}

/* Past `word` if it is the next word after p, else p. */
static const uint8_t *
_asn1f_skip_word(const uint8_t *p, const uint8_t *bend, const char *word) {
    const uint8_t *s = _asn1f_skip_space(p, bend);
    const uint8_t *e = _asn1f_word_end(s, bend);
    if((size_t)(e - s) == strlen(word) && !memcmp(s, word, e - s)) return e;
    return p;
}

/*
 * The "{" at p opens a named number or bit list, "{ name(n), ... }", and not
 * the braced value of the next setting.
 */
static int
_asn1f_named_list(const uint8_t *p, const uint8_t *bend) {
    const uint8_t *s = _asn1f_skip_space(p + 1, bend);
    const uint8_t *e = _asn1f_word_end(s, bend);
    if(e == s || !islower(*s)) return 0;
    e = _asn1f_skip_space(e, bend);
    return e < bend && *e == '(';
}

static const uint8_t *
_asn1f_setting_end(arg_t *arg, const uint8_t *buf, const uint8_t *bend) {
    const uint8_t *p, *e, *n;
    char name[128];
    size_t len;

    p = _asn1f_skip_space(buf, bend);
    if(p >= bend) return p;
    if(*p == '[') {	/* a tagged type */
        p = _asn1f_skip_group(p, bend);
        p = _asn1f_skip_word(p, bend, "IMPLICIT");
        p = _asn1f_skip_word(p, bend, "EXPLICIT");
        return _asn1f_setting_end(arg, p, bend);
    }
    if(*p == '{') return _asn1f_skip_group(p, bend);
    if(*p == '"' || *p == '\'') {
        uint8_t q = *p;
        for(p++; p < bend && *p != q; p++);
        if(p < bend) p++;
        if(q == '\'' && p < bend && (*p == 'H' || *p == 'B')) p++;
        return p;
    }
    if(*p == '-' || isdigit(*p)) {
        if(*p == '-') p = _asn1f_skip_space(p + 1, bend);
        while(p < bend && isdigit(*p)) p++;
        if(p + 1 < bend && *p == '.' && isdigit(p[1]))
            for(p++; p < bend && isdigit(*p); p++);
        if(p + 1 < bend && (*p == 'e' || *p == 'E')
           && (isdigit(p[1]) || p[1] == '-' || p[1] == '+'))
            for(p += 2; p < bend && isdigit(*p); p++);
        return p;
    }

    e = _asn1f_word_end(p, bend);
    if(e == p) return p;
    len = (size_t)(e - p) < sizeof(name) ? (size_t)(e - p) : sizeof(name) - 1;
    memcpy(name, p, len);
    name[len] = '\0';
    p = e;
    if(!strcmp(name, "CONTAINING"))
        return _asn1f_setting_end(arg, p, bend);
    /* Module.name, object.&field, CLASS.&field */
    for(;;) {
        n = _asn1f_skip_space(p, bend);
        if(n >= bend || *n != '.') break;
        n = _asn1f_skip_space(n + 1, bend);
        e = _asn1f_word_end(n, bend);
        if(e == n) break;
        p = e;
    }
    n = _asn1f_skip_space(p, bend);
    if(n < bend && (*n == ':' || *n == '<'))	/* CHOICE value, selection */
        return _asn1f_setting_end(arg, n + 1, bend);

    if(!strcmp(name, "BIT") || !strcmp(name, "OCTET")
       || !strcmp(name, "CHARACTER")) {
        p = _asn1f_skip_word(p, bend, "STRING");
        n = _asn1f_skip_space(p, bend);
        if(!strcmp(name, "BIT") && n < bend && *n == '{'
           && _asn1f_named_list(n, bend))
            p = _asn1f_skip_group(n, bend);
    } else if(!strcmp(name, "OBJECT")) {
        p = _asn1f_skip_word(p, bend, "IDENTIFIER");
    } else if(!strcmp(name, "EMBEDDED")) {
        p = _asn1f_skip_word(p, bend, "PDV");
    } else if(!strcmp(name, "INSTANCE")) {
        return _asn1f_setting_end(arg, _asn1f_skip_word(p, bend, "OF"), bend);
    } else if(!strcmp(name, "SEQUENCE") || !strcmp(name, "SET")) {
        n = _asn1f_skip_space(p, bend);
        if(n < bend && *n == '{') return _asn1f_skip_group(n, bend);
        if(n < bend && *n == '(') n = _asn1f_skip_group(n, bend);
        e = _asn1f_skip_word(n, bend, "SIZE");
        if(e != n) n = _asn1f_skip_group(_asn1f_skip_space(e, bend), bend);
        n = _asn1f_skip_word(n, bend, "OF");
        /* the optional identifier of the element */
        e = _asn1f_skip_space(n, bend);
        if(e < bend && islower(*e)) n = _asn1f_word_end(e, bend);
        return _asn1f_setting_end(arg, n, bend);
    } else if(!strcmp(name, "CHOICE") || !strcmp(name, "INTEGER")
              || !strcmp(name, "ENUMERATED")) {
        n = _asn1f_skip_space(p, bend);
        if(n < bend && *n == '{'
           && (strcmp(name, "INTEGER") || _asn1f_named_list(n, bend)))
            p = _asn1f_skip_group(n, bend);
    } else {
        /* actual parameters, only for a name which takes them */
        n = _asn1f_skip_space(p, bend);
        if(n < bend && *n == '{') {
            asn1p_expr_t *sym = _asn1f_setting_symbol(arg, name);
            if(sym && sym->lhs_params) p = _asn1f_skip_group(n, bend);
        }
    }
    /* the constraints of a type */
    for(;;) {
        n = _asn1f_skip_space(p, bend);
        if(n >= bend || *n != '(') return p;
        p = _asn1f_skip_group(n, bend);
    }
}

/*
 * Can the setting of another field come directly after the field `target`?
 * 1: yes, 0: a literal is required first, -1: `target` was not passed yet or
 * nothing follows it in this list.
 */
static int
_asn1f_field_follows(const asn1p_wsyntx_t *syntax,
                     const asn1p_wsyntx_chunk_t *target, int *passed) {
    asn1p_wsyntx_chunk_t *c, *g;
    TQ_FOR(c, (&syntax->chunks), next) {
        if(!*passed) {
            if(c == target) {
                *passed = 1;
            } else if(c->type == WC_OPTIONALGROUP) {
                int r = _asn1f_field_follows(c->content.syntax, target, passed);
                if(r >= 0) return r;
            }
            continue;
        }
        if(c->type == WC_FIELD) return 1;
        if(c->type == WC_LITERAL) return 0;
        if(c->type == WC_OPTIONALGROUP) {
            TQ_FOR(g, (&c->content.syntax->chunks), next) {
                if(g->type == WC_WHITESPACE) continue;
                if(g->type != WC_LITERAL) return 1;
                break;
            }
        }
    }
    return -1;
}

/* Does the text at p begin with a literal of the syntax (X.681 10.6 NOTE)? */
static int
_asn1f_at_literal(const asn1p_wsyntx_t *syntax, const uint8_t *p,
                  const uint8_t *bend) {
    asn1p_wsyntx_chunk_t *c;
    TQ_FOR(c, (&syntax->chunks), next) {
        if(c->type == WC_OPTIONALGROUP) {
            if(_asn1f_at_literal(c->content.syntax, p, bend)) return 1;
        } else if(c->type == WC_LITERAL) {
            size_t tl = strlen(c->content.token);
            if((size_t)(bend - p) >= tl && !memcmp(p, c->content.token, tl)
               && (!_asn1f_isident((unsigned char)c->content.token[tl - 1])
                   || p + tl >= bend || !_asn1f_isident(p[tl])))
                return 1;
        }
    }
    return 0;
}

/*
 * Whether only a setting can come at the place of this field: a literal of
 * the same list stands directly before it.
 */
static int
_asn1f_setting_due(const asn1p_wsyntx_t *syntax,
                   const asn1p_wsyntx_chunk_t *field) {
    const asn1p_wsyntx_chunk_t *c, *last = NULL;
    TQ_FOR(c, (&syntax->chunks), next) {
        if(c == field) break;
        if(c->type != WC_WHITESPACE) last = c;
    }
    return last && last->type == WC_LITERAL;
}

static int
_asn1f_parse_class_object_data(arg_t *arg, asn1p_expr_t *eclass,
		struct asn1p_ioc_row_s *row, asn1p_wsyntx_t *syntax,
		const uint8_t *buf, const uint8_t *bend,
		int optional_mode, const uint8_t **newpos, int counter,
		ptrdiff_t written) {
	/* buf is in a copy without comments; buf + written as written */
	struct asn1p_wsyntx_chunk_s *chunk;
	int ret;

	TQ_FOR(chunk, (&syntax->chunks), next) {
		switch(chunk->type) {
		case WC_LITERAL: {
			int token_len = strlen(chunk->content.token);
			SKIPSPACES;
			if(bend - buf < token_len
			|| memcmp(buf, chunk->content.token, token_len)
			|| (_asn1f_isident((unsigned char)chunk->content.token[token_len - 1])
			    && bend - buf > token_len
			    && _asn1f_isident((unsigned char)buf[token_len]))) {
				if(!optional_mode) {
					char want[128];
					snprintf(want, sizeof(want), "\"%s\"",
						chunk->content.token);
					_asn1f_mismatch(arg, want, NULL,
						buf + written, bend + written);
				}
				if(newpos) *newpos = buf;
				return -1;
			}
			buf += token_len;
			/* X.681 11.6: the group is there, the rest of it
			 * is required */
			optional_mode = 0;
		    } break;
		case WC_WHITESPACE: break;	/* Ignore whitespace */
		case WC_FIELD: {
			struct asn1p_ioc_cell_s *cell;
			asn1p_wsyntx_chunk_t *next_literal;
			const uint8_t *buf_old = buf;
			const uint8_t *p = 0;

			SKIPSPACES;
			if(optional_mode && buf >= bend) {	/* absent */
				if(newpos) *newpos = buf_old;
				return -1;
			}

			next_literal = asn1f_next_literal_chunk(eclass->with_syntax, syntax, chunk, buf, bend);
			int passed = 0;
			if(_asn1f_field_follows(eclass->with_syntax, chunk,
						&passed) == 1) {
				/* no literal ends the setting (X.681 10.8, 11.6) */
				p = _asn1f_at_literal(eclass->with_syntax, buf, bend)
					? buf : _asn1f_setting_end(arg, buf, bend);
				if(p == buf) {
					if(!optional_mode)
						_asn1f_mismatch(arg,
							"a setting of",
							chunk->content.token,
							buf + written,
							bend + written);
					if(newpos) *newpos = buf_old;
					return -1;
				}
			} else if(!next_literal) {
				p = bend;	/* the rest of the setting */
			} else {
				p = (uint8_t *)(uintptr_t)_asn1f_find_literal(buf, bend,
						next_literal->content.token);
				/*
				 * The setting is spelled like the literal which
				 * follows it: after a literal the word is the
				 * setting (X.681 10.12, 11.6).
				 */
				if(p == buf && buf < bend
				   && _asn1f_setting_due(syntax, chunk)) {
					const uint8_t *after =
						_asn1f_setting_end(arg, buf, bend);
					next_literal = asn1f_next_literal_chunk(
						eclass->with_syntax, syntax, chunk, after, bend);
					p = next_literal ? _asn1f_find_literal(after,
						bend, next_literal->content.token) : NULL;
					if(!p) p = bend;
				}
				if(!p) {
					if (!optional_mode) {
						char want[128];
						snprintf(want, sizeof(want),
							"\"%s\"",
							next_literal->content.token);
						_asn1f_mismatch(arg, want, NULL,
							buf + written,
							bend + written);
					}

					if(newpos) *newpos = buf_old;
					return -1;
				}
			}
			if(optional_mode && p == buf) {	/* absent */
				if(newpos) *newpos = buf_old;
				return -1;
			}
			cell = asn1p_ioc_row_cell_fetch(row,
					chunk->content.token);
			if(cell == NULL) {
				FATAL("Field reference %s found in WITH SYNAX {} clause does not match actual field in Object Class %s",
					chunk->content.token,
					eclass->Identifier, eclass->_lineno);
				if(newpos) *newpos = buf;
				return -1;
			}
			DEBUG("Reference %s satisfied by %s (%d)",
				chunk->content.token,
				buf, p - buf);
			/* comments around the setting, spaces here, are not
			 * part of it (X.680 12.6) */
			const uint8_t *end = p;
			while(end > buf && isspace(end[-1])) end--;
			ret = _asn1f_assign_cell_value(arg, cell, buf + written,
					end + written, counter, NULL);
			if(ret) return ret;
			buf = p;
			if(newpos) *newpos = buf;
			optional_mode = 0;
		    } break;
		case WC_OPTIONALGROUP: {
			const uint8_t *np = 0;
			SKIPSPACES;
			ret = _asn1f_parse_class_object_data(arg, eclass, row,
				chunk->content.syntax, buf, bend, 1, &np, counter,
				written);
			if(newpos) *newpos = np;
			if(ret && np != buf)
				return ret;
			if(np != buf) optional_mode = 0;
			buf = np;
		    } break;
		}
	}


	if(newpos) *newpos = buf;
	return 0;
}


/*
 * A field written "&obj Class" or "&Objs Class" is read by the grammar as a
 * fixed type value (set) field, as a class is written as a type is: it is an
 * object (set) field when the name after the field name is a class (X.681 9.8,
 * 9.9).
 */
static int
_asn1f_field_has_class_type(arg_t *arg, const asn1p_expr_t *field) {
    asn1p_expr_t *ft = TQ_FIRST(&field->members);
    asn1p_expr_t *r;
    if(field->expr_type != A1TC_CLASSFIELD_FTVFS
       && field->expr_type != A1TC_CLASSFIELD_FTVSFS)
        return 0;
    if(!ft || !ft->reference) return 0;
    r = WITH_MODULE(field->module ? field->module : arg->mod,
                    asn1f_lookup_symbol(arg, ft->rhs_pspecs, ft->reference));
    return r && r->meta_type == AMT_OBJECTCLASS;
}


/* The symbol `name` as the module of the object set sees it. */
static asn1p_expr_t *
_asn1f_setting_symbol(arg_t *arg, const char *name) {
    asn1p_expr_t *sym = asn1f_lookup_in_module(arg->mod, name);
    if(!sym) {
        asn1p_module_t *im = asn1f_lookup_in_imports(arg, arg->mod, name);
        if(im) sym = asn1f_lookup_in_module(im, name);
    }
    return sym;
}

/* The class that the object or object set `sym` belongs to, or NULL. */
asn1p_expr_t *
_asn1f_symbol_class(arg_t *arg, asn1p_expr_t *sym) {
    asn1p_expr_t *c;
    if(sym->meta_type != AMT_VALUE && sym->meta_type != AMT_VALUESET)
        return NULL;
    if(sym->expr_type != A1TC_REFERENCE) return NULL;
    c = WITH_MODULE(sym->module ? sym->module : arg->mod,
                    asn1f_find_terminal_type(arg, sym));
    return (c && c->meta_type == AMT_OBJECTCLASS) ? c : NULL;
}

/*
 * Is `name` an enumerator or a named number of the type of the value set
 * field (X.680 20.1, 19.1)? The type is written in the class (ENUMERATED
 * { a, b }, INTEGER { x(1) }) or is a reference to a type that has them.
 */
static int
_asn1f_governor_has_name(arg_t *arg, const asn1p_expr_t *field,
                         const char *name) {
    asn1p_expr_t *ft = TQ_FIRST(&field->members);
    asn1p_expr_t *term, *m;
    if(!ft) return 0;
    term = WITH_MODULE(field->module ? field->module : arg->mod,
                       asn1f_find_terminal_type_ex(arg->asn, arg->ns, ft));
    if(!term) term = ft;
    TQ_FOR(m, &(term->members), next) {
        if(m->Identifier && m->expr_type == A1TC_UNIVERVAL
           && strcmp(m->Identifier, name) == 0)
            return 1;
    }
    return 0;
}

/* The end of the braces which start at p, or NULL. */
static const uint8_t *
_asn1f_braces_end(const uint8_t *p, const uint8_t *bend) {
    for(int depth = 0; p < bend; p++) {
        if(*p == '"' || *p == '\'') {
            const uint8_t q = *p++;
            while(p < bend && *p != q) p++;
        } else if(*p == '{') {
            depth++;
        } else if(*p == '}' && !--depth) {
            return p + 1;
        }
    }
    return NULL;
}

/* Is "Name{...}" an object set of the class eclass? Says why not. */
static int
_asn1f_check_pset_text(arg_t *arg, asn1p_expr_t *eclass, const uint8_t *p,
                       size_t len) {
    char *text = malloc(len + 3);
    asn1p_constraint_t *ct;
    asn1p_ioc_table_t *table = NULL;
    assert(text);
    snprintf(text, len + 3, "{%.*s}", (int)len, (const char *)p);
    ct = asn1f_parse_valueset_buf(text, len + 2, arg->mod,
                                  arg->expr->_lineno);
    if(ct) table = _objset_eval(arg, arg->expr, eclass, ct);
    else
        FATAL("Cannot read %s at line %d (X.681 12.3)", text,
              arg->expr->_lineno);
    if(table) asn1p_ioc_table_free(table);
    asn1p_constraint_free(ct);
    free(text);
    return table ? 0 : -1;
}

/*
 * The names in the setting of a field are looked up (X.681 11.7; 12.1 an
 * object is a DefinedObject or an ObjectDefn; 12.3 the elements of an object
 * set are objects and object sets of the class of the field; 15 the value
 * set and value elements). An object written in braces is parsed as an
 * object of the class of the field. Names written as a value (a number, a
 * string, a composite value) are not looked at: their type depends on
 * another field of the object.
 */
enum { SK_VALUE, SK_VALSET, SK_OBJECT, SK_OBJSET };

static int
_asn1f_check_setting_names(arg_t *arg, struct asn1p_ioc_cell_s *cell,
                           int kind, const uint8_t *buf,
                           const uint8_t *bend) {
    asn1p_expr_t *fclass = NULL;
    const uint8_t *p = buf;
    const int is_class = kind == SK_OBJECT || kind == SK_OBJSET;
    const int is_object = kind == SK_OBJECT;
    const int is_set = kind == SK_OBJSET;
    const int is_vset = kind == SK_VALSET;
    if(is_class) {
        asn1p_expr_t *ft = TQ_FIRST(&cell->field->members);
        const asn1p_ref_t *cref = NULL;
        if(cell->field->expr_type == A1TC_CLASSFIELD_OFS
           || cell->field->expr_type == A1TC_CLASSFIELD_OSFS)
            cref = cell->field->reference;	/* the class is the governor */
        else if(ft)
            cref = ft->reference;
        if(cref)
            fclass = WITH_MODULE(
                cell->field->module ? cell->field->module : arg->mod,
                asn1f_lookup_symbol(arg, NULL, cref));
        if(fclass && fclass->meta_type != AMT_OBJECTCLASS) fclass = NULL;
    }
    if(is_set || is_vset) {
        /* the braces of the set itself */
        p = buf + 1;
        buf = p;
        bend--;
    }
    while(p < bend) {
        const size_t at = p - buf;
        const size_t end = _asn1f_lex_end((const char *)buf, bend - buf, at);
        if((*p == '-' || *p == '/') && end != at) {
            p = buf + end;  /* a comment (X.680 12.6) has no names */
        } else if(isspace(*p) || *p == '|' || *p == '^' || *p == '('
                  || *p == ')' || *p == ',') {
            p++;
        } else if(*p == '{') {
            /* an object written in braces (an element of an object set) */
            const uint8_t *q = p;
            int depth = 0;
            do {
                if(*q == '{') depth++;
                else if(*q == '}') depth--;
                q++;
            } while(q < bend && depth > 0);
            if(depth == 0 && fclass && q > p + 1 && (is_object || is_set)) {
                struct asn1p_ioc_row_s *row = asn1p_ioc_row_new(fclass);
                int ret;
                assert(row);
                ret = _asn1f_parse_object_text(arg, fclass, row, p + 1,
                                               q - 1, 0);
                asn1p_ioc_row_delete(row);
                if(ret) return -1;
            }
            p = q;
        } else if(*p == '"' || *p == '\'') {
            const uint8_t *q = p + 1;
            while(q < bend && *q != *p) q++;
            p = q < bend ? q + 1 : bend;
        } else if(isalpha(*p) || *p == '&') {
            const uint8_t *q = p;
            char name[128];
            asn1p_expr_t *sym;
            while(q < bend && (isalnum(*q) || *q == '-' || *q == '_'
                               || *q == '&' || *q == '.'))
                q++;
            if(q > p && q[-1] == '-') q--;
            if((size_t)(q - p) < sizeof(name)) {
                memcpy(name, p, q - p);
                name[q - p] = '\0';
            } else {
                name[0] = '\0';
            }
            /* "M . name" is one reference (X.680 12.1.4, 14.1) */
            const uint8_t *dot = _asn1f_skip_space(q, bend);
            if(dot + 1 < bend && *dot == '.' && dot[1] != '.') {
                p = _asn1f_skip_space(dot + 1, bend);
                while(p < bend && (isalnum(*p) || *p == '-' || *p == '&')) p++;
                continue;
            }
            /* a name followed by ":" or "{" or "." belongs to a notation */
            if(name[0] && !strchr(name, '.') && name[0] != '&'
               && (is_class || (kind == SK_VALUE && p == buf && q == bend
                                && islower((unsigned char)name[0]))
                   || (is_vset && islower((unsigned char)name[0])
                                && (q >= bend || isspace(*q) || *q == '|'
                                    || *q == '^' || *q == ')')
                                && (p == buf || p[-1] == ' ' || p[-1] == '|'
                                    || p[-1] == '{' || p[-1] == '(' )))) {
                const uint8_t *r = _asn1f_skip_space(q, bend);
                if(r < bend && *r == ':') {
                    /* a CHOICE value */
                } else if(strcmp(name, "EXCEPT") == 0
                          || strcmp(name, "ALL") == 0
                          || strcmp(name, "UNION") == 0
                          || strcmp(name, "INTERSECTION") == 0) {
                    /* the operators */
                } else {
                    sym = _asn1f_setting_symbol(arg, name);
                    if(sym && sym->lhs_params && is_class && !is_object
                       && fclass && sym->meta_type != AMT_VALUE
                       && r < bend && *r == '{') {
                        /* an instance of a parameterized object set
                         * (X.681 12.10, X.683 9.2): read as a set of the
                         * class of the field, which checks its actuals */
                        const uint8_t *e = _asn1f_braces_end(r, bend);
                        asn1p_expr_t *oc = WITH_MODULE(
                            sym->module, asn1f_find_terminal_type(arg, sym));
                        if(!e) return -1;
                        if(oc != fclass) {
                            FATAL("%s in the setting of the field %s of %s "
                                  "at line %d belongs to the class %s, the "
                                  "field to the class %s (X.681 11.7)", name,
                                  cell->field->Identifier,
                                  arg->expr->Identifier, arg->expr->_lineno,
                                  oc ? oc->Identifier : "?",
                                  fclass->Identifier);
                            return -1;
                        }
                        if(_asn1f_check_pset_text(arg, fclass, p, e - p))
                            return -1;
                        p = e;
                        continue;
                    }
                    if(!sym && _pset_env_has(name)) {
                        /* a dummy of the parameterized set whose body this
                         * is (X.683 8.3): its actual was read above */
                    } else if(!sym && is_vset
                       && _asn1f_governor_has_name(arg, cell->field, name)) {
                        /* an enumerator or a named number of the type */
                    } else if(!sym) {
                        FATAL("The name %s in the setting of the field %s "
                              "of %s at line %d is not defined (X.681 11.7)",
                              name, cell->field->Identifier,
                              arg->expr->Identifier, arg->expr->_lineno);
                        return -1;
                    }
                    if(is_class && fclass && sym) {
                        asn1p_expr_t *oc = _asn1f_symbol_class(arg, sym);
                        if(!oc) {
                            FATAL("%s in the setting of the field %s of %s "
                                  "at line %d is not an object or an object "
                                  "set (X.681 11.7)", name,
                                  cell->field->Identifier,
                                  arg->expr->Identifier, arg->expr->_lineno);
                            return -1;
                        }
                        if(oc != fclass) {
                            FATAL("%s in the setting of the field %s of %s "
                                  "at line %d belongs to the class %s, the "
                                  "field to the class %s (X.681 11.7)", name,
                                  cell->field->Identifier,
                                  arg->expr->Identifier, arg->expr->_lineno,
                                  oc->Identifier, fclass->Identifier);
                            return -1;
                        }
                        if(is_object && sym->meta_type == AMT_VALUESET) {
                            FATAL("%s in the setting of the field %s of %s "
                                  "at line %d is an object set, the field "
                                  "takes an object (X.681 11.7)", name,
                                  cell->field->Identifier,
                                  arg->expr->Identifier, arg->expr->_lineno);
                            return -1;
                        }
                    }
                }
            }
            p = q > p ? q : p + 1;
        } else {
            p++;
        }
    }
    return 0;
}

/*
 * An element of a value set setting that is one value (a name, a number, a
 * string or a braced value), not a range, a set operation, a subtype
 * constraint or a field of an object: only such an element is refused when it
 * does not parse as a value (an operator written there is not examined, so
 * a valid set is never refused for the notation of X.680 50.x).
 */
static int
_asn1f_element_is_plain(const uint8_t *s, size_t n) {
    size_t i = 0;
    int depth = 0;
    /* a name that starts with a capital is a value set reference */
    if(n && isupper(s[0])) return 0;
    while(i < n) {
        uint8_t c = s[i];
        if(c == '"' || c == '\'') {
            uint8_t q = c;
            i++;
            while(i < n && s[i] != q) i++;
            i++;
            continue;
        }
        if(c == '{') { depth++; i++; continue; }
        if(c == '}') { if(depth) depth--; i++; continue; }
        if(depth) { i++; continue; }
        if(c == '(' || c == ')' || c == '^' || c == '<' || c == '&'
           || c == '.' || c == '!' || c == ':' || c == ',')
            return 0;
        if(isalpha(c)) {
            size_t j = i;
            while(j < n && (isalnum(s[j]) || s[j] == '-')) j++;
            if((j - i == 6 && !memcmp(s + i, "EXCEPT", 6))
               || (j - i == 3 && (!memcmp(s + i, "ALL", 3)
                                  || !memcmp(s + i, "MIN", 3)
                                  || !memcmp(s + i, "MAX", 3)))
               || (j - i == 5 && !memcmp(s + i, "UNION", 5))
               || (j - i == 8 && !memcmp(s + i, "INCLUDES", 8))
               || (j - i == 12 && !memcmp(s + i, "INTERSECTION", 12)))
                return 0;
            i = j;
            continue;
        }
        i++;
    }
    return 1;
}

/*
 * A set of values has no lone or doubled separator: "|" has an element on
 * both sides and "," a set or "..." on both sides (X.680 51.1). Returns the
 * number of the offending separator character or 0 when the text is fine.
 */
static char
_asn1f_separators_bad(const uint8_t *s, const uint8_t *e) {
    const uint8_t *p = s;
    const uint8_t *seg = s;      /* start of the current element */
    int depth = 0;
    char last = '|';
    while(p < e && isspace(*p)) p++;
    if(p == e) return 0;         /* the empty set */
    p = s;
    for(;; p++) {
        int at_end = (p >= e);
        if(!at_end) {
            if(*p == '"' || *p == '\'') {
                uint8_t q = *p++;
                while(p < e && *p != q) p++;
                continue;
            }
            if(*p == '(' || *p == '{') { depth++; continue; }
            if((*p == ')' || *p == '}') && depth > 0) { depth--; continue; }
        }
        if(at_end || (depth == 0 && (*p == '|' || *p == ','))) {
            const uint8_t *a = seg, *b = p;
            while(a < b && isspace(*a)) a++;
            while(b > a && isspace(b[-1])) b--;
            if(a == b)
                return at_end ? last : (char)*p;
            if(!at_end) last = (char)*p;
            seg = p + 1;
        }
        if(at_end) break;
    }
    return 0;
}

/*
 * An object is read more than once: whether nothing was said yet about the
 * field of the object at this line.  Past the size of the list it is said
 * again.
 */
static int
_asn1f_first_time(const void *mod, int line, const void *field) {
    static struct { const void *mod, *field; int line; } told[64];
    static int count;
    int i;
    for(i = 0; i < count; i++)
        if(told[i].mod == mod && told[i].line == line && told[i].field == field)
            return 0;
    if(count < (int)(sizeof(told) / sizeof(told[0]))) {
        told[count].mod = mod;
        told[count].line = line;
        told[count++].field = field;
    }
    return 1;
}

/*
 * A value range, "3..5" or "0<..<8" (X.680 51.4): ".." outside of strings and
 * braces. It is not a value, so it is not read as one.
 */
static int
_asn1f_element_is_range(const uint8_t *s, size_t n) {
    size_t i;
    int depth = 0, quote = 0;
    for(i = 0; i + 1 < n; i++) {
        if(quote) {
            if(s[i] == quote) quote = 0;
        } else if(s[i] == '"' || s[i] == '\'') {
            quote = s[i];
        } else if(s[i] == '{') {
            depth++;
        } else if(s[i] == '}') {
            depth--;
        } else if(!depth && s[i] == '.' && s[i + 1] == '.') {
            return 1;
        }
    }
    return 0;
}

/*
 * The setting of a value set field is a "ValueSet", "{" ElementSetSpecs "}"
 * with one value or more (X.681 11.7 c, X.680 16.7, 50.1).  The syntax does
 * not depend on the governor, so it is read with NULL for a governor.
 */
static int
_asn1f_check_value_set(arg_t *arg, const struct asn1p_ioc_cell_s *cell,
                       const uint8_t *buf, const uint8_t *bend) {
    size_t len = bend - buf;
    size_t wsz = len + 64;
    char *w = malloc(wsz);
    asn1p_t *asn;
    int n;

    if(!w) return 0;
    n = snprintf(w, wsz, "M DEFINITIONS ::=\nBEGIN\nV NULL ::= %.*s\nEND\n",
                 (int)len, (const char *)buf);
    asn = asn1p_parse_buffer(w, n, arg->expr->module->source_file_name,
                             arg->expr->_lineno,
                             (enum asn1p_flags)(A1P_TAGS_OF(arg->expr->module)
                                                | A1P_QUIET));
    free(w);
    if(asn) {
        asn1p_delete(asn);
        return 0;
    }
    /*
     * An actual parameter put in the place of a dummy reference stands in
     * " ( " and " ) " (X.683 9), which is not the syntax of every element:
     * such a text is not refused.
     */
    for(n = 0; (size_t)n + 3 <= len; n++) {
        if(memcmp(buf + n, " ( ", 3) == 0) {
            if(_asn1f_first_time(arg->expr->module, arg->expr->_lineno,
                                 cell->field))
                WARNING("The setting of the value set field %s of %s at "
                        "line %d does not parse as a value set (X.680 16.7, "
                        "X.681 11.7); it is not examined",
                        cell->field->Identifier, arg->expr->Identifier,
                        arg->expr->_lineno);
            return 0;
        }
    }
    FATAL("The setting %.*s%s of the value set field %s of %s at line %d is "
          "not a value set with a value in it (X.680 16.7, 50.1, X.681 11.7)",
          (int)(len > 60 ? 60 : len), (const char *)buf, len > 60 ? "..." : "",
          cell->field->Identifier, arg->expr->Identifier, arg->expr->_lineno);
    return -1;
}

/*
 * Whether the text of an object, or an element of the braces of an object
 * set, is written as a number or a string. Neither is a DefinedObject, an
 * ObjectDefn or a set of them (X.681 11.7 d, e, 11.3, 12.3).
 */
static int
_asn1f_literal_for_object(const uint8_t *buf, const uint8_t *bend, int set) {
    const uint8_t *p = buf + (set ? 1 : 0);
    int depth = 0;
    int first = 1; /* at the start of an element */

    if(set) bend--;
    while(p < bend) {
        const size_t at = p - buf;
        const size_t end = _asn1f_lex_end((const char *)buf, bend - buf, at);
        if((*p == '-' || *p == '/') && end != at) {
            p = buf + end; /* a comment */
            continue;
        }
        if(isspace(*p)) {
            p++;
            continue;
        }
        if(first && depth == 0
           && (isdigit(*p) || *p == '-' || *p == '"' || *p == '\''))
            return 1;
        first = 0;
        if(*p == '"' || *p == '\'') {
            const uint8_t *q = p + 1;
            while(q < bend && *q != *p) q++;
            p = q < bend ? q + 1 : bend;
        } else if(isalpha(*p) || *p == '&') {
            while(p < bend && (isalnum(*p) || *p == '-' || *p == '&')) p++;
        } else {
            if(*p == '{' || *p == '(') depth++;
            else if(*p == '}' || *p == ')') depth--;
            else if(*p == '|' || *p == ',' || *p == '^') first = 1;
            p++;
        }
    }
    return 0;
}

/*
 * The setting of a field that is not a type field or a fixed type value field
 * (a variable-type value field, a value set field, an object field, an
 * object set field; X.681 9.4, 9.5, 9.6, 9.8, 9.9, 11.7): no table of
 * the code generator is built on such a field, so the setting is checked
 * for its shape and noted as given, and the cell keeps no value (it is
 * emitted as undefined, as for an OPTIONAL field left out).
 */
static int
_asn1f_check_setting_only(arg_t *arg, struct asn1p_ioc_cell_s *cell,
                          const uint8_t *buf, const uint8_t *bend) {
    const char *what;
    int braces = 0;
    int kind;
    int is_class = _asn1f_field_has_class_type(arg, cell->field);

    while(bend > buf && isspace(bend[-1])) bend--;
    for(; buf < bend && isspace(*buf); buf++);
    switch(cell->field->expr_type) {
    case A1TC_CLASSFIELD_FTVSFS:
        if(is_class) {
            what = "an object set"; braces = 1; kind = SK_OBJSET; break;
        }
        /* FALLTHROUGH */
    case A1TC_CLASSFIELD_VTVSFS:
        what = "a value set"; braces = 1; kind = SK_VALSET; break;
    case A1TC_CLASSFIELD_OSFS:
        what = "an object set"; braces = 1; kind = SK_OBJSET; break;
    case A1TC_CLASSFIELD_OFS:
        what = "an object"; kind = SK_OBJECT; break;
    case A1TC_CLASSFIELD_FTVFS:
        what = is_class ? "an object" : "a value";
        kind = is_class ? SK_OBJECT : SK_VALUE; break;
    default:
        what = "a value"; kind = SK_VALUE; break;
    }
    if(buf >= bend || (braces && (*buf != '{' || bend[-1] != '}'))
       || ((kind == SK_OBJECT || kind == SK_OBJSET)
           && _asn1f_literal_for_object(buf, bend, kind == SK_OBJSET))) {
        FATAL("The setting of the field %s in %s at line %d is not %s "
              "(X.681 11.7)",
              cell->field->Identifier, arg->expr->Identifier,
              arg->expr->_lineno, what);
        return -1;
    }
    if(cell->field->expr_type != A1TC_CLASSFIELD_VTVFS
       && _asn1f_check_setting_names(arg, cell, kind, buf, bend))
        return -1;
    if(cell->field->expr_type == A1TC_CLASSFIELD_FTVSFS && !is_class
       && bend - buf >= 2) {
        asn1p_expr_t *ft = TQ_FIRST(&(cell->field->members));
        if(ft) {
            const char *tname = ft->reference
                ? ft->reference->components[0].name
                : _asn1p_expr_type2string(ft->expr_type);
            if(tname) {
                const uint8_t *p = buf + 1;
                const uint8_t *e = bend - 1;
                asn1p_expr_t *cont = asn1p_expr_new(arg->expr->_lineno,
                                                    arg->expr->module);
                int type_ok = 1;
                enum asn1p_flags trial = (enum asn1p_flags)
                    (A1P_TAGS_OF(arg->expr->module) | A1P_QUIET);
                char badsep = cont ? _asn1f_separators_bad(p, e) : 0;
                if(badsep) {
                    FATAL("The setting of the value set field %s of %s at "
                          "line %d has a \"%c\" without an element before "
                          "or after it (X.680 51.1, X.681 11.7)",
                          cell->field->Identifier, arg->expr->Identifier,
                          arg->expr->_lineno, badsep);
                    asn1p_expr_free(cont);
                    return -1;
                }
                if(cont) {
                    /*
                     * An inline type (SEQUENCE, SET OF, ...) has no name the
                     * helper text can use: when the type alone does not
                     * parse, no element is called junk
                     */
                    char tp[256];
                    int tn = snprintf(tp, sizeof tp,
                        "M DEFINITIONS ::=\nBEGIN\nv %s ::= 0\nEND\n", tname);
                    if(tn > 0 && (size_t)tn < sizeof tp) {
                        asn1p_t *ta = asn1p_parse_buffer(tp, tn,
                            arg->expr->module->source_file_name,
                            arg->expr->_lineno, trial);
                        if(ta) asn1p_delete(ta); else type_ok = 0;
                    } else type_ok = 0;
                }
                if(cont) {
                    while(p < e) {
                        const uint8_t *start = p;
                        const uint8_t *end, *last = p;
                        int depth = 0, sq = 0;
                        while(p < e) {
                            const size_t n = *p == '-' || *p == '/'
                                ? _asn1f_lex_end((const char *)p, e - p, 0) : 0;
                            if(n) { p += n; continue; }     /* a comment */
                            if(*p == '"' || *p == '\'') {
                                uint8_t q = *p++;
                                while(p < e && *p != q) p++;
                                if(p < e) p++;
                                last = p;
                                continue;
                            }
                            if(*p == '(' || *p == '{') depth++;
                            else if((*p == ')' || *p == '}') && depth > 0) depth--;
                            else if(*p == '|' && depth == 0 && !sq) break;
                            if(!isspace(*p)) last = p + 1;
                            p++;
                        }
                        if(p < e && *p == '|') p++;
                        start = _asn1f_skip_space(start, last);
                        end = last;
                        if(start < end
                           && !_asn1f_element_is_range(start, end - start)
                           && !(end - start == 3 && memcmp(start, "...", 3) == 0)) {
                            size_t elen = (size_t)(end - start);
                            size_t psz = strlen(tname) + elen + 64;
                            char *pp = malloc(psz);
                            if(pp) {
                                int n = snprintf(pp, psz,
                                    "M DEFINITIONS ::=\nBEGIN\nv %s ::= %.*s\nEND\n",
                                    tname, (int)elen, (const char *)start);
                                asn1p_t *asn = (n > 0 && (size_t)n < psz)
                                    ? asn1p_parse_buffer(pp, n,
                                        arg->expr->module->source_file_name,
                                        arg->expr->_lineno, trial)
                                    : NULL;
                                free(pp);
                                if(!asn && type_ok && _asn1f_element_is_plain(start, elen)) {
                                    /*
                                     * An element that is no value of the
                                     * field's type is no value set (X.681
                                     * 9.9, 11.7).
                                     */
                                    FATAL("The setting of the value set "
                                          "field %s of %s at line %d has "
                                          "the element %.*s, which is no "
                                          "value of the type %s (X.681 9.9, "
                                          "11.7)",
                                          cell->field->Identifier,
                                          arg->expr->Identifier,
                                          arg->expr->_lineno, (int)elen,
                                          (const char *)start, tname);
                                    asn1p_expr_free(cont);
                                    return -1;
                                }
                                if(asn) {
                                    asn1p_module_t *mod = TQ_FIRST(&(asn->modules));
                                    asn1p_expr_t *ve = mod
                                        ? TQ_REMOVE(&(mod->members), next) : NULL;
                                    if(ve) {
                                        ve->parent_expr = NULL;
                                        asn1p_expr_set_source(ve, arg->expr->module,
                                                              arg->expr->_lineno);
                                        asn1p_expr_add(cont, ve);
                                    }
                                    asn1p_delete(asn);
                                }
                            }
                        }
                    }
                    cell->value = cont;
                }
            }
        }
    }
    if(kind == SK_VALSET && _asn1f_check_value_set(arg, cell, buf, bend))
        return -1;
    cell->given = 1;
    /* an object field: "obj.&o.&T" reads the object's text */
    /* (a value set field: "{obj.&Set}" reads it too) */
    if((cell->field->expr_type == A1TC_CLASSFIELD_VTVFS
        || cell->field->expr_type == A1TC_CLASSFIELD_OFS
        || cell->field->expr_type == A1TC_CLASSFIELD_FTVSFS) && !cell->setting) {
        cell->setting = strndup((const char *)buf, bend - buf);
        free(cell->canon);
        cell->canon = _asn1f_canonical_text(cell->setting);
    }
    /* what "obj.&o" and "Set.&Os" take (X.681 15) */
    if(cell->field->expr_type == A1TC_CLASSFIELD_OFS
       || cell->field->expr_type == A1TC_CLASSFIELD_OSFS) {
        char *text = strndup((const char *)buf, bend - buf);
        assert(text);
        asn1p_ioc_cell_add_link(cell, arg->mod, text);
        free(text);
    }
    return 0;
}

/*
 * The number of the identifier id in the list of the type, in place of the
 * value reference of expr.  Nothing is changed when the list has no such name.
 */
static void
_asn1f_value_from_list(arg_t *arg, asn1p_expr_t *expr,
                       const asn1p_expr_t *type, const char *id) {
    const asn1p_expr_t *list = type;
    asn1p_expr_t *m;
    asn1p_expr_t *numbered = NULL;

    /*
     * An ENUMERATED written as the actual parameter of a parameterized class
     * has no numbers yet (X.680 20.3, 20.4): they are given in a copy that
     * only this lookup reads.
     */
    if(type->expr_type == ASN_BASIC_ENUMERATED) {
        TQ_FOR(m, &(type->members), next) {
            if(m->Identifier && m->expr_type == A1TC_UNIVERVAL && !m->value)
                break;
        }
        if(m && (numbered = asn1p_expr_clone((asn1p_expr_t *)(uintptr_t)type, 0))) {
            arg_t narg = *arg;
            int saved_errno = errno;
            narg.expr = numbered;
            if(asn1f_fix_enum(&narg) == 0) list = numbered;
            errno = saved_errno;
        }
    }
    TQ_FOR(m, &(list->members), next) {
        if(m->Identifier && m->expr_type == A1TC_UNIVERVAL && m->value
           && m->value->type == ATV_INTEGER && strcmp(m->Identifier, id) == 0) {
            asn1p_value_t *nv = asn1p_value_fromint(m->value->value.v_integer);
            if(nv) {
                /* -E prints the name (X.680 20.8) */
                if(type->expr_type == ASN_BASIC_ENUMERATED)
                    nv->enum_name = strdup(m->Identifier);
                asn1p_value_free(expr->value);
                expr->value = nv;
            }
            break;
        }
    }
    if(numbered) asn1p_expr_free(numbered);
}

static asn1p_expr_t *_asn1f_quiet_lookup(arg_t *arg, asn1p_module_t *mod,
        const char *name, int hops);

/*
 * The type of a value field or value set field is the one which the class
 * names, in the module of the class (X.681 9.6), not one of the same name
 * in the module of the object.
 */
static void
_asn1f_field_type_at_home(arg_t *arg, const asn1p_expr_t *field,
                          const asn1p_expr_t *type_expr, asn1p_expr_t *expr) {
    asn1p_module_t *home;
    const char *name;
    asn1p_expr_t *there, *here;

    if(field->expr_type != A1TC_CLASSFIELD_FTVFS
       && field->expr_type != A1TC_CLASSFIELD_FTVSFS)
        return;
    if(!type_expr || !type_expr->reference || !expr->reference
       || type_expr->reference->comp_count != 1
       || expr->reference->comp_count != 1)
        return;
    home = type_expr->reference->module;
    name = type_expr->reference->components[0].name;
    if(!home || !expr->reference->module || home == expr->reference->module
       || strcmp(name, expr->reference->components[0].name))
        return;
    there = _asn1f_quiet_lookup(arg, home, name, 0);
    here = _asn1f_quiet_lookup(arg, expr->reference->module, name, 0);
    if(there && there != here)
        asn1p_ref_set_source(expr->reference, home, expr->reference->_lineno);
}

static void
_asn1f_set_defaults(asn1p_expr_t *expr, struct asn1p_module_s *mod, int depth) {
    asn1p_expr_t *m;
    if(depth > 64) return;
    if(expr->_mark & TM_NAMES_HOME) return;  /* an actual parameter */
    expr->defaults_of = mod;
    TQ_FOR(m, &(expr->members), next)
        _asn1f_set_defaults(m, mod, depth + 1);
}

/* (told): the setting is one actual parameter marked ASN1F_ACTUAL_VALUE */
static int
_asn1f_assign_unmarked(arg_t *arg, struct asn1p_ioc_cell_s *cell,
                       const uint8_t *buf, const uint8_t *bend, int counter,
                       const asn1p_value_t *dflt, int told) {
    asn1p_expr_t *expr = (asn1p_expr_t *)NULL;
	char *mivr; /* Most Immediate Value Representation */
	int new_ref = 1;
	asn1p_t *asn;
	asn1p_expr_t *type_expr = (asn1p_expr_t *)NULL;
	int i, ret = 0, psize;
	char *pp;

	if((bend - buf) <= 0) {
		_asn1f_mismatch(arg, "a setting of", cell->field->Identifier,
			buf, buf);
		return -1;
	}

	mivr = malloc(bend - buf + 1);
	assert(mivr);
	memcpy(mivr, buf, bend - buf);
	mivr[bend - buf] = '\0';

	/* the settings of other fields are read as "M.name" */
	if(cell->field->expr_type != A1TC_CLASSFIELD_TFS
	   && strstr(mivr, ASN1F_BODY_TYPE)
	   && (cell->field->expr_type != A1TC_CLASSFIELD_FTVFS
	       || _asn1f_field_has_class_type(arg, cell->field))) {
		_asn1f_unmark_body_types(arg->asn, mivr, 0);
		/* a mark which stays is that of a name the lookup needs it for */
		if(strlen(mivr) != (size_t)(bend - buf)) {
			ret = _asn1f_assign_unmarked(arg, cell, (const uint8_t *)mivr,
				(const uint8_t *)mivr + strlen(mivr), counter, dflt, told);
			free(mivr);
			return ret;
		}
	}

	/*
	 * A value name of the body of a parameterized object set is marked in
	 * the setting of a value field too.  The setting of a fixed-type value
	 * field is resolved below, with its type; from the other settings
	 * nothing is made that a mark could be resolved with.
	 */
	if(cell->field->expr_type != A1TC_CLASSFIELD_TFS
	   && (cell->field->expr_type != A1TC_CLASSFIELD_FTVFS
	       || _asn1f_field_has_class_type(arg, cell->field))
	   && strstr(mivr, ASN1F_BODY_VALUE)) {
		_asn1f_unmark_body_values(arg->asn, mivr);
		/* a mark which stays is that of a name the lookup needs it for */
		if(strlen(mivr) != (size_t)(bend - buf)) {
			ret = _asn1f_assign_unmarked(arg, cell, (const uint8_t *)mivr,
				(const uint8_t *)mivr + strlen(mivr), counter, dflt, told);
			free(mivr);
			return ret;
		}
	}

	if(cell->field->expr_type != A1TC_CLASSFIELD_TFS
	   && (cell->field->expr_type != A1TC_CLASSFIELD_FTVFS
	       || _asn1f_field_has_class_type(arg, cell->field))) {
		ret = _asn1f_check_setting_only(arg, cell, buf, bend);
		free(mivr);
		return ret;
	}

	/* remove trailing space */
	for (i = (int)strlen(mivr) - 1; (i > 0) && isspace(mivr[i]); i--)
		mivr[i] = '\0';

	/* This value 100 should be larger than following formatting string */
	psize = bend - buf + 100;
	pp = calloc(1, psize);
	if(pp == NULL) {
		free(mivr);
		return -1;
	}

	if(cell->field->expr_type == A1TC_CLASSFIELD_TFS) {
		ret = snprintf(pp, psize,
			"M DEFINITIONS ::=\nBEGIN\n"
			"V ::= %s\n"
			"END\n",
			dflt ? "0" : mivr
		);
	} else if(cell->field->expr_type == A1TC_CLASSFIELD_FTVFS) {
		const char *tname;
		type_expr = TQ_FIRST(&(cell->field->members));
		/* X.681 14.3: C.&x denotes the type of the fixed field.
		 * Follow the chain in the defining modules before constructing
		 * the helper assignment, whose type would otherwise be C. */
		if(type_expr->reference && type_expr->reference->comp_count > 1
		   && type_expr->reference->components[1].name[0] == '&') {
			asn1p_expr_t *t = asn1f_find_terminal_type(arg, type_expr);
			if(t) type_expr = t;
		}
		if(type_expr->reference)
			tname = type_expr->reference->components[0].name;
		else if(_asn1f_cell_inline_composite(type_expr->expr_type))
			/*
			 * The value of a SEQUENCE, SET, CHOICE, SEQUENCE OF or SET
			 * OF type written in the class: its notation does not
			 * depend on the type (X.680 25.3, 29.8, 30.3), so the
			 * type's keyword, which is not a type of its own without
			 * its body, is replaced by a type the grammar takes; the
			 * generator reads the value against the field's type.
			 */
			tname = "NULL";
		else
			tname = _asn1p_expr_type2string(type_expr->expr_type);
		ret = snprintf(pp, psize,
				"M DEFINITIONS ::=\nBEGIN\n"
				"v %s ::= %s\n"
				"END\n",
				tname, dflt ? "0" : mivr
			);
	} else {
		assert(!"unreachable: other field kinds are handled above");
	}
	DEBUG("ASN.1:\n\n%s\n", pp);

	assert(ret < psize);
	psize = ret;

	asn = asn1p_parse_buffer(pp, psize,
		arg->expr->module->source_file_name, arg->expr->_lineno, A1P_TAGS_OF(arg->expr->module));
	free(pp);
	if(asn == NULL) {
		_asn1f_mismatch(arg, "a setting of", cell->field->Identifier,
			(const uint8_t *)mivr,
			(const uint8_t *)mivr + strlen(mivr));
		free(mivr);
		return -1;
	} else {
        asn1p_module_t *mod = TQ_FIRST(&(asn->modules));
        assert(mod);

        /* This member removal is safe with respect to members hash since the
         * entire asn module will be deleted down below.
         */
        expr = TQ_REMOVE(&(mod->members), next);
		assert(expr);

        expr->parent_expr = NULL;
        asn1p_expr_set_source(expr, arg->expr->module, arg->expr->_lineno);
        if(asn1f_resolve_parsed_tag_numbers(arg, expr)) {
            asn1p_delete(asn);
            free(mivr);
            return -1;
        }
        _asn1f_type_marks(arg, expr);
        expr->_type_unique_index = counter;
        _asn1f_field_type_at_home(arg, cell->field, type_expr, expr);
        DEBUG("Parsed identifier %s, mivr [%s], reference [%s] value [%s]",
              expr->Identifier, mivr, asn1p_ref_string(expr->reference),
              asn1f_printable_value(expr->value));
        free(expr->Identifier);
        if(expr->value) {
			expr->Identifier = strdup(asn1f_printable_value(expr->value));
			/* names are made of the value as written */
			_asn1f_unmark_body_values(NULL, expr->Identifier);
			if(told && strrchr(expr->Identifier, '.')) {
				/* C names are made of the name alone */
				char *dot = strrchr(expr->Identifier, '.');
				memmove(expr->Identifier, dot + 1, strlen(dot + 1) + 1);
			}
        } else if (expr->reference) {
			expr->Identifier = strdup(expr->reference->components[expr->reference->comp_count - 1].name);
		} else {
			expr->Identifier = mivr;
		}
		asn1p_delete(asn);
		/* names are made of the text as written (ASN1F_BODY_VALUE) */
		_asn1f_unmark_body_values(NULL, mivr);
		_asn1f_unmark_body_types(NULL, mivr, 1);
		/* without its comments: they are not part of the type */
		if(expr->Identifier == mivr) {
			_asn1f_blank_comments(mivr);
			/* compared with those of other objects */
			free(cell->canon);
			cell->canon = _asn1f_canonical_text(mivr);
		}
		/* the value of the module of the body (X.683 9.8), by its type */
		if(cell->field->expr_type == A1TC_CLASSFIELD_FTVFS)
			asn1f_resolve_body_setting(arg, type_expr, expr->value);
		/*
		 * The field is typed by an instance of a parameterized type
		 * (&v PT{INTEGER}): the helper above names the type without its
		 * actual parameters, so the value takes those of the field.
		 */
		if(type_expr && type_expr->rhs_pspecs && expr->reference
		   && !expr->rhs_pspecs && expr->reference->comp_count == 1
		   && type_expr->reference
		   && type_expr->reference->comp_count == 1) {
			expr->rhs_pspecs = asn1p_expr_clone(type_expr->rhs_pspecs, 0);
		}
	}

	/* before any lookup of the type: that specializes a parameterized one */
	if(expr->meta_type == AMT_TYPE || expr->meta_type == AMT_TYPEREF)
		asn1f_set_body_modules(arg, expr);

	if(cell->field->expr_type == A1TC_CLASSFIELD_TFS)
		asn1f_unmark_dummies(expr);
	/* actual parameters of the body, with their defaults (X.683 9.8) */
	if(cell->field->expr_type == A1TC_CLASSFIELD_TFS
	   && asn1f_unhide_actuals(arg, expr,
			g_text_defaults ? g_text_defaults : arg->mod)) {
		if(expr->Identifier != mivr) free(mivr);
		asn1p_expr_free(expr);
		return -1;
	}
	char *shown = asn1f_shown_name(expr->Identifier);
	if(shown) {
		if(expr->Identifier != mivr) free(expr->Identifier);
		expr->Identifier = shown;
	}

	/*
	 * "TYPE o.&T": the type which the object o was given (X.681 15.1),
	 * also where o is the actual parameter of an object dummy.
	 */
	if(cell->field->expr_type == A1TC_CLASSFIELD_TFS
	   && expr->meta_type == AMT_TYPEREF && expr->reference
	   && expr->reference->comp_count > 1
	   && asn1f_is_object_field_type(expr)) {
		if(asn1f_resolve_object_field_of(arg, arg->mod, expr)) {
			if(expr->Identifier != mivr) free(mivr);
			asn1p_expr_free(expr);
			return -1;
		}
		/* names are those of the type written there */
		abuf *tb = abuf_new();
		if(expr->reference)
			abuf_str(tb, expr->reference->components[
				expr->reference->comp_count - 1].name);
		else {
			/* without the name of the field it came from */
			char *id = expr->Identifier;
			expr->Identifier = NULL;
			asn1print_type_append(tb, expr);
			expr->Identifier = id;
		}
		if(expr->Identifier != mivr) free(expr->Identifier);
		const char *p = tb->buffer ? tb->buffer : "";
		while(isspace((unsigned char)*p)) p++;
		size_t n = strlen(p);
		while(n && isspace((unsigned char)p[n - 1])) n--;
		expr->Identifier = strndup(p, n);
		abuf_free(tb);
	}

	if(dflt) {
		/* the DEFAULT of the field is the value (a clone, not its text) */
		asn1p_value_t *dv = asn1p_value_clone((asn1p_value_t *)(uintptr_t)dflt);
		assert(dv);
		if(expr->value) asn1p_value_free(expr->value);
		expr->value = dv;
		free(expr->Identifier);
		expr->Identifier = strdup(asn1f_printable_value(dv));
	}

	/*
	 * The value of a field whose type is written inline with named
	 * numbers (ENUMERATED { a, b }, INTEGER { x(1) }, BIT STRING { f(0) })
	 * is an identifier of that type: the parse above saw only the type's
	 * keyword, so resolve the identifier against the field's own list.
	 */
	if(type_expr && !type_expr->reference && expr->value
	   && expr->value->type == ATV_REFERENCED
	   && (expr->value->value.reference->comp_count == 1
	       /* an INTEGER actual is no enumerator, but the module is read */
	       || (type_expr->expr_type == ASN_BASIC_ENUMERATED
		   && told))
	   && (type_expr->expr_type == ASN_BASIC_ENUMERATED
	       || type_expr->expr_type == ASN_BASIC_INTEGER
	       || type_expr->expr_type == ASN_BASIC_BIT_STRING)) {
		if(expr->value->value.reference->comp_count == 2)
			WARNING("The actual parameter \"%s\" of \"%s\" at line %d "
				"is a value where \"%s\" takes an enumerator: it "
				"is read as the enumerator of that name",
				expr->value->value.reference->components[1].name,
				arg->expr->Identifier, arg->expr->_lineno,
				cell->field->Identifier);
		_asn1f_value_from_list(arg, expr, type_expr,
			expr->value->value.reference->components[
			expr->value->value.reference->comp_count - 1].name);
	}

	/*
	 * So it is where the type is named: an identifier of its list is what
	 * the name means, also where a value of that name exists (X.680 19.12,
	 * 20.11).
	 */
	if(type_expr && type_expr->reference && expr->value
	   && expr->value->type == ATV_REFERENCED
	   && expr->value->value.reference->comp_count == 1
	   && expr->meta_type == AMT_VALUE) {
		const char *id = expr->value->value.reference->components[0].name;
		asn1p_expr_t *tt = WITH_MODULE(
			cell->field->module ? cell->field->module : arg->mod,
			asn1f_find_terminal_type_ex(arg->asn, arg->ns, type_expr));
		if(tt && (tt->expr_type == ASN_BASIC_INTEGER
			  || tt->expr_type == ASN_BASIC_ENUMERATED))
			_asn1f_value_from_list(arg, expr, tt, id);
	}

	/*
	 * A CharacterStringList (X.680 41.8) is a value of a restricted
	 * character string type: it is read as the string of the same text, as
	 * for a DEFAULT, so that the table, the check of the identifier field
	 * and the lookup see one string value. A list whose text is not known
	 * stays as written; the generator then refuses it.
	 */
	if(type_expr && expr->value && expr->value->type == ATV_UNPARSED
	   && expr->meta_type == AMT_VALUE) {
		asn1p_expr_t *tt = WITH_MODULE(
			cell->field->module ? cell->field->module : arg->mod,
			asn1f_find_terminal_type_ex(arg->asn, arg->ns, type_expr));
		if(tt && !(tt->expr_type & ASN_STRING_MASK)
		   && (tt->expr_type == ASN_BASIC_INTEGER
		       || tt->expr_type == ASN_BASIC_ENUMERATED
		       || tt->expr_type == ASN_BASIC_BOOLEAN
		       || tt->expr_type == ASN_BASIC_NULL
		       || tt->expr_type == ASN_BASIC_REAL
		       || tt->expr_type == ASN_BASIC_OCTET_STRING
		       || tt->expr_type == ASN_BASIC_BIT_STRING
		       || tt->expr_type == ASN_BASIC_OBJECT_IDENTIFIER
		       || tt->expr_type == ASN_BASIC_RELATIVE_OID)
		   && expr->value->value.string.buf
		   && expr->value->value.string.size > 1) {
			const uint8_t *b = expr->value->value.string.buf + 1;
			const uint8_t *be = expr->value->value.string.buf
				+ expr->value->value.string.size;
			while(b < be && isspace(*b)) b++;
			if(b < be && *b == '"') {
				FATAL("The value %s of the field %s of %s at line %d "
				      "is a list of character strings, which is a "
				      "value of a restricted character string type "
				      "only (X.680 41.8); the type of the field is "
				      "not one",
				      asn1f_printable_value(expr->value),
				      cell->field->Identifier, arg->expr->Identifier,
				      arg->expr->_lineno);
				if(expr->Identifier != mivr) free(mivr);
				asn1p_expr_free(expr);
				return -1;
			}
		}
		if(tt && (tt->expr_type & ASN_STRING_MASK)) {
			asn1p_value_t *nv = asn1f_charlist_value(arg->asn, arg->ns,
				arg->expr->module, arg->expr, expr->value,
				tt->expr_type);
			if(nv) {
				asn1p_value_free(expr->value);
				expr->value = nv;
				free(expr->Identifier);
				expr->Identifier =
					strdup(asn1f_printable_value(nv));
			}
		}
	}

	if(expr->reference &&
		!asn1f_lookup_symbol(arg, expr->rhs_pspecs, expr->reference)) {

		if(!type_expr) {
			FATAL("Cannot find %s referenced by %s at line %d",
				mivr, arg->expr->Identifier,
				arg->expr->_lineno);
			asn1p_expr_free(expr);
			free(mivr);
			return -1;
		}
		asn1p_ref_free(expr->reference);
		new_ref = 0;
		expr->reference = type_expr->reference;
		if (asn1f_value_resolve(arg, expr, 0)) {
			expr->reference = 0;
			asn1p_expr_free(expr);
			FATAL("Cannot find %s referenced by %s at line %d",
				mivr, arg->expr->Identifier,
				arg->expr->_lineno);
			free(mivr);
			return -1;
		}
	}

	DEBUG("Field %s assignment of %s got %s",
		cell->field->Identifier, mivr, expr->Identifier);

	/*
	 * A type written directly in the object (TYPE INTEGER (0..7),
	 * TYPE SEQUENCE { a INTEGER (0..3) }) was parsed on its own, after the
	 * module's fixing passes: run their per-type steps on it now, or it
	 * misses the module's tagging (AUTOMATIC TAGS), enumerator numbering,
	 * PER constraints and constraint checks.
	 */
	/* written in the body of a parameterized object of another module */
	if(g_text_defaults)
		_asn1f_set_defaults(expr, g_text_defaults, 0);
	if((expr->meta_type == AMT_TYPE || expr->meta_type == AMT_TYPEREF)
	   && !asn1f_cells_as_written
	   && _asn1f_cell_type_constraints(arg, expr)) {
		FATAL("Cannot process the type %s at line %d",
			mivr, arg->expr->_lineno);
		if(expr->Identifier != mivr) free(mivr);
		asn1p_expr_free(expr);
		return -1;
	}

	cell->value = expr;
	cell->new_ref = new_ref;

	if(expr->Identifier != mivr) {
		free(mivr);
    }

	return 0;
}

static int
_asn1f_assign_cell_value(arg_t *arg, struct asn1p_ioc_cell_s *cell,
                         const uint8_t *buf, const uint8_t *bend, int counter,
                         const asn1p_value_t *dflt) {
    const size_t skip = strlen(ASN1F_ACTUAL_VALUE);
    char *text, *at;
    int told = 0, ret;

    if(bend - buf <= 0)
        return _asn1f_assign_unmarked(arg, cell, buf, bend, counter, dflt, 0);
    text = strndup((const char *)buf, bend - buf);
    assert(text);
    if(!strstr(text, ASN1F_ACTUAL_VALUE)) {
        free(text);
        return _asn1f_assign_unmarked(arg, cell, buf, bend, counter, dflt, 0);
    }
    for(at = text; isspace((unsigned char)*at); at++) ;
    if(!strncmp(at, ASN1F_ACTUAL_VALUE, skip)) {
        for(at += skip; _asn1f_isident((unsigned char)*at) || *at == '.'; at++) ;
        while(isspace((unsigned char)*at)) at++;
        told = !*at;
    }
    /*
     * The mark goes, and "M.name" stays: what was told apart is a value.  In
     * the setting of a type field the actual stays as it was written: inline
     * types are named after their text.
     */
    while((at = strstr(text, ASN1F_ACTUAL_VALUE))) {
        char *end = at + skip;
        if(cell->field->expr_type == A1TC_CLASSFIELD_TFS && strchr(end, '.'))
            end = strchr(end, '.') + 1;
        memmove(at, end, strlen(end) + 1);
    }
    ret = _asn1f_assign_unmarked(arg, cell, (const uint8_t *)text,
        (const uint8_t *)text + strlen(text), counter, dflt, told);
    free(text);
    return ret;
}

/* The list of root, or of a group inside it, which holds chunk; else NULL */
static asn1p_wsyntx_t *
_asn1f_syntax_of(asn1p_wsyntx_t *root, const asn1p_wsyntx_chunk_t *chunk) {
	asn1p_wsyntx_chunk_t *c;

	TQ_FOR(c, (&root->chunks), next) {
		asn1p_wsyntx_t *in;
		if(c == chunk) return root;
		if(c->type != WC_OPTIONALGROUP) continue;
		in = _asn1f_syntax_of(c->content.syntax, chunk);
		if(in) return in;
	}
	return NULL;
}

static asn1p_wsyntx_chunk_t *
asn1f_next_literal_chunk(asn1p_wsyntx_t *root, asn1p_wsyntx_t *syntax, asn1p_wsyntx_chunk_t *chunk, const uint8_t *buf, const uint8_t *bend)
{
	asn1p_wsyntx_chunk_t *next_chunk = TQ_NEXT(chunk, next);

	/* Every step goes forward in the syntax, so the search ends */
	for(;;) {
		if(next_chunk && next_chunk->type == WC_WHITESPACE) {
			next_chunk = TQ_NEXT(next_chunk, next);
		} else if(next_chunk && next_chunk->type == WC_OPTIONALGROUP) {
			syntax = next_chunk->content.syntax;
			next_chunk = TQ_FIRST(((&next_chunk->content.syntax->chunks)));
		} else if(next_chunk
			  && (next_chunk->type != WC_LITERAL || !syntax->parent
			      || _asn1f_find_literal(buf, bend,
						     next_chunk->content.token))) {
			return next_chunk;
		} else if(syntax->parent) {
			/* a group which is not there, or its end: on after it,
			 * in the list which holds it */
			next_chunk = TQ_NEXT(syntax->parent, next);
			syntax = _asn1f_syntax_of(root, syntax->parent);
			assert(syntax);
		} else {
			return NULL;
		}
	}
}

/* The per-type steps of the module fixing pipeline (asn1fix.c: fix_simple,
 * dereference types, top-level and constructed tagging / extensibility /
 * COMPONENTS OF, automatic tagging, BIT STRING, constraint resolution,
 * constraint pull-up), for a type that
 * was parsed from an object cell after that pipeline had run. Tagging uses
 * the module of the object set (arg->mod), so AUTOMATIC TAGS apply as they
 * do to the module's own types. */
static int
_cell_fix_simple(arg_t *arg) {
	int rvalue = 0;
	int ret = asn1f_fix_enum(arg);
	RET2RVAL(ret, rvalue);
	ret = asn1f_fix_integer(arg);
	RET2RVAL(ret, rvalue);
	return rvalue;
}

static int
_cell_fix_constructed(arg_t *arg) {
	int rvalue = 0;
	int ret;
	switch(arg->expr->expr_type) {
	case ASN_CONSTR_SEQUENCE:
	case ASN_CONSTR_SET:
	case ASN_CONSTR_CHOICE:
		break;
	case ASN_CONSTR_SEQUENCE_OF:
	case ASN_CONSTR_SET_OF:
		/* the tag of the element (X.680 31.2.7), as in a named type */
		return asn1f_fix_constr_tag(arg, 0);
	default:
		return 0;
	}
	ret = asn1f_check_unique_expr(arg);
	RET2RVAL(ret, rvalue);
	ret = asn1f_fix_constr_ext(arg);
	RET2RVAL(ret, rvalue);
	ret = asn1f_fix_constr_tag(arg, 0);
	RET2RVAL(ret, rvalue);
	ret = asn1f_pull_components_of(arg);
	RET2RVAL(ret, rvalue);
	return rvalue;
}

static int
_cell_resolve_constraints(arg_t *arg) {
	asn1p_expr_t *top = asn1f_find_terminal_type(arg, arg->expr);
	return asn1constraint_resolve(arg, arg->expr->constraints,
								  top ? top->expr_type : A1TC_INVALID, 0);
}

static int
_cell_pullup_constraints(arg_t *arg) {
	return asn1constraint_pullup(arg);
}

static int
_cell_inner_constraints(arg_t *arg) {
	asn1p_expr_t *top = asn1f_find_terminal_type(arg, arg->expr);
	return asn1constraint_inner(arg, top);
}

/* Of the messages of a check of a copy, only the errors are of interest */
static error_logger_f _cell_errors_to;

static void
_cell_errors_only(int severity, const char *fmt, ...) {
	char buf[1024];
	va_list ap;

	if(severity <= 0 || !_cell_errors_to) return;
	va_start(ap, fmt);
	vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);
	_cell_errors_to(severity, "%s", buf);
}

/*
 * A DEFAULT written out is a value of the member's type with its constraints
 * as well (X.680 25.12): it is checked as in a type assigned by name.  The
 * check is made on a copy, so what is generated stays as it was.
 */
static int
_cell_check_default(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *copy = asn1p_expr_clone(expr, 0);
	error_logger_f eh = arg->eh;
	error_logger_f outer = _cell_errors_to;
	int ret;

	if(!copy) return -1;
	/* the messages of the diagnostics name the place */
	copy->parent_expr = expr->parent_expr;
	if(eh != _cell_errors_only) _cell_errors_to = eh;
	arg->eh = _cell_errors_only;
	arg->expr = copy;
	ret = asn1f_fix_dereference_defaults(arg);
	if(ret >= 0) ret = asn1f_check_default_in_subtype(arg);
	arg->expr = expr;
	arg->eh = eh;
	_cell_errors_to = outer;
	asn1p_expr_free(copy);
	return ret < 0 ? -1 : 0;
}

/*
 * A DEFAULT written as a reference to a value (X.680 25.1: "DEFAULT" Value,
 * and 16.7 DefinedValue) is replaced by the value, as the module pipeline
 * does for a type assigned by name; without this the member has no default
 * value (X.690 11.5). The value must be one of the member's subtype.
 */
static int
_cell_fix_default_reference(arg_t *arg) {
	const asn1p_value_t *dv = arg->expr->marker.default_value;
	/*
	 * Not where the text of an object is read again
	 * (asn1f_check_class_object()): an object of another module may then
	 * be read with the names of the module which uses it.  Its DEFAULT is
	 * checked where it is read with its own (X.680 13.19).
	 */
	if(!dv || _cell_reading_again) return 0;
	/* names of a parameterized set's body inside a value (row 732) */
	asn1f_resolve_body_values(arg);
	if(dv->type != ATV_REFERENCED) return _cell_check_default(arg);
	/* 1 is a warning, as for a type assigned by name */
	int ret = asn1f_fix_dereference_defaults(arg);
	if(ret < 0) return ret;
	int sub = asn1f_check_default_in_subtype(arg);
	return sub ? sub : ret;
}

static int
_asn1f_cell_type_constraints(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_expr_t *saved = arg->expr;
	int rvalue = 0;
	int ret;

	arg->expr = expr;
	if(_asn1f_hoist_cell_type(arg, expr)) {
		arg->expr = saved;
		return -1;
	}
	/* a ParameterizedValue p{ actuals } (X.683 9.2) written in it */
	{
		/* quietly: what cannot be expanded is reported where it is used */
		error_logger_f eh = arg->eh;
		arg->eh = NULL;
		(void)asn1f_recurse_expr(arg, asn1f_expand_value_instances);
		arg->eh = eh;
	}
	/* "obj.&T" as a component's type */
	ret = asn1f_recurse_expr(arg, asn1f_fix_object_field_type);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(arg, asn1f_fix_selection);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(arg, _cell_fix_simple);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(arg, asn1f_fix_dereference_types);
	RET2RVAL(ret, rvalue);
	ret = asn1f_fix_constr_tag(arg, 1);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(arg, _cell_fix_constructed);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(arg, asn1f_fix_constr_autotag);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(arg, asn1f_fix_bit_string);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(arg, _cell_resolve_constraints);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(arg, _cell_pullup_constraints);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(arg, _cell_inner_constraints);
	RET2RVAL(ret, rvalue);
	ret = asn1f_recurse_expr(arg, _cell_fix_default_reference);
	RET2RVAL(ret, rvalue);
	arg->expr = saved;

	return rvalue < 0 ? -1 : 0;
}


/*
 * Parameterized information object sets (X.683 8.1, 9.2) are kept as the
 * parameterized type "Name { Class : Param } ::= Class (CONSTRAINED BY
 * { --PSET-- ObjectSetSpec })" (asn1p_lex_wrap.c). A use "Name { Actual, ... }"
 * in an object set expression is replaced here by the ObjectSetSpec with each
 * parameter replaced by "( Actual )" (X.683 9.6: the actual parameter takes
 * the place of the parameter), before the text is parsed as a set.
 */
/* Whether m is a parameterized information object set assignment. */
static int
_asn1f_is_pset(const asn1p_expr_t *m) {
    const asn1p_constraint_t *ct;
    if(!m->lhs_params || !m->Identifier || !m->constraints) return 0;
    ct = m->constraints;
    if(ct->type == ACT_CA_SET && ct->el_count == 1) ct = ct->elements[0];
    return ct->type == ACT_CT_CTDBY && ct->value
           && ct->value->type == ATV_UNPARSED
           && ct->value->value.string.size > 12
           && strncmp((const char *)ct->value->value.string.buf + 1,
                      " --PSET-- ", 10) == 0;
}

/*
 * The parameterized set of that name: one of this module or, as for any
 * symbol, one imported into it (X.683 8.1: it is an assignment like the
 * others), perhaps through several modules. *pmod is the module that has it.
 */
static asn1p_expr_t *
_asn1f_find_pset(arg_t *arg, asn1p_module_t *from, const char *name,
                 size_t len, asn1p_module_t **pmod) {
    char ident[128];
    asn1p_module_t *mod = from;
    int hops;

    if(len == 0 || len >= sizeof(ident)) return NULL;
    memcpy(ident, name, len);
    ident[len] = '\0';
    for(hops = 0; hops < 8 && mod; hops++) {
        asn1p_expr_t *m = asn1f_lookup_in_module(mod, ident);
        if(m && m->module == mod && _asn1f_is_pset(m)) {
            if(pmod) *pmod = mod;
            return m;
        }
        if(m) return NULL;
        mod = asn1f_lookup_in_imports(arg, mod, ident);
    }
    return NULL;
}

/*
 * Whether the reference names an information object set (1) or an information
 * object (2), parameterized or not (X.681 11.1, 12.1), found where the name
 * is assigned and not by instantiating it. 0 when it names something else or
 * is not found.
 */
int
asn1f_ref_names_object_or_set(arg_t *arg, const asn1p_ref_t *ref) {
    asn1p_module_t *mod = arg->mod;
    asn1p_expr_t *m = NULL;
    const char *name;
    int hops;

    if(!ref || ref->comp_count != 1) return 0;
    name = ref->components[0].name;
    /* a marked name which its module does not export */
    if(ref->module && ref->module != mod
       && asn1f_lookup_in_module(ref->module, name)
       && !asn1f_lookup_in_module(mod, name))
        mod = ref->module;
    for(hops = 0; hops < 8 && mod; hops++) {
        m = asn1f_lookup_in_module(mod, name);
        if(m) break;
        mod = asn1f_lookup_in_imports(arg, mod, name);
    }
    if(!m) return 0;
    if(_asn1f_is_pset(m)) return 1;
    if(m->lhs_params) return 0;
    if(m->meta_type == AMT_VALUESET || m->meta_type == AMT_VALUE) {
        arg_t tmp = *arg;
        asn1p_expr_t *t;
        int saved = errno;
        tmp.mod = m->module ? m->module : arg->mod;
        tmp.expr = m;
        t = asn1f_find_terminal_type(&tmp, m);
        errno = saved;
        if(t && t->meta_type == AMT_OBJECTCLASS
           && t->expr_type == A1TC_CLASSDEF)
            return m->meta_type == AMT_VALUESET ? 1 : 2;
    }
    return 0;
}

/* The text between the braces of "{ --PSET-- body }" */
static void
_asn1f_pset_body(const asn1p_expr_t *pset, const char **btxt, size_t *blen) {
    const asn1p_constraint_t *ct = pset->constraints;
    if(ct->type == ACT_CA_SET && ct->el_count == 1) ct = ct->elements[0];
    *btxt = (const char *)ct->value->value.string.buf + 1 + 10;
    *blen = ct->value->value.string.size - 1 - 10 - 1;
}

/*
 * Whether the body starts like an object written in braces: "{ Word" or
 * "{ &field".  "{ M.x" is a value.
 */
static int
_asn1f_pset_body_is_objects(arg_t *arg, const asn1p_expr_t *pset) {
    const char *p, *end;
    size_t len;
    _asn1f_pset_body(pset, &p, &len);
    end = p + len;
    while(p < end && isspace((unsigned char)*p)) p++;
    if(p < end && *p != '{') {
        /* "{ P{K, U} ...": another parameterized set, handed K on */
        const char *name = p;
        while(p < end && _asn1f_isident((unsigned char)*p)) p++;
        return _asn1f_find_pset(arg, arg->mod, name, p - name, NULL) != NULL;
    }
    if(p >= end || *p++ != '{') return 0;
    while(p < end && isspace((unsigned char)*p)) p++;
    if(p < end && *p == '&') return 1;
    if(p >= end || !isupper((unsigned char)*p)) return 0;
    while(p < end && _asn1f_isident((unsigned char)*p)) p++;
    while(p < end && isspace((unsigned char)*p)) p++;
    return p >= end || *p != '.';
}

/*
 * A reference followed by ::= { ... } can govern either kind of set.
 * The scanner keeps ambiguous bodies for object-set expansion. Once the
 * modules are available, use the value-set grammar for type governors.
 */
int
asn1f_resolve_parameterized_sets(arg_t *arg) {
    asn1p_expr_t *expr;
    TQ_FOR(expr, &arg->mod->members, next) {
        if(!expr->reference || !_asn1f_is_pset(expr)) continue;

        const char *name = expr->reference->components[0].name;
        int dummy = 0;
        int classlike = 0;
        for(int i = 0; i < expr->lhs_params->params_count; i++) {
            const struct asn1p_param_s *param = &expr->lhs_params->params[i];
            if(strcmp(name, param->argument) == 0) {
                dummy = 1;
                /* a parameter without a governor: a type or a class
                 * (X.683 8.3 a) */
                classlike = !param->governor && !param->governor_expr;
                break;
            }
        }
        /* "PS{C, T} C ::= { {ID 1 TYPE T} }" is a set of objects of C */
        if(classlike && _asn1f_pset_body_is_objects(arg, expr)) continue;
        arg->expr = expr;
        asn1p_expr_t *governor = dummy ? NULL : asn1f_find_terminal_type(arg, expr);
        if(governor && governor->meta_type == AMT_OBJECTCLASS) continue;

        const char *body;
        size_t len;
        _asn1f_pset_body(expr, &body, &len);
        abuf *text = abuf_new();
        abuf_str(text, "{");
        abuf_add_bytes(text, body, len);
        abuf_str(text, "}");
        asn1p_constraint_t *values = asn1f_parse_valueset_buf(
            text->buffer, text->length, expr->module, expr->_lineno);
        abuf_free(text);
        if(!values) return -1;

        expr->_mark |= TM_VALUESET_TEMPLATE;
        asn1p_constraint_t *subtype = expr->constraints;
        if(subtype->type == ACT_CA_SET) {
            asn1p_constraint_free(subtype->elements[0]);
            subtype->elements[0] = values;
        } else {
            asn1p_constraint_free(subtype);
            expr->constraints = values;
        }
    }
    return 0;
}

/*
 * Whether a parameter of a parameterized object set stands for a value or a
 * type (X.683 8.3 a, b), whose text takes its place in the body, and not for
 * an object set, whose table does (a class governs it, 8.3 c).
 */
static int
_asn1f_pset_param_raw(arg_t *arg, asn1p_module_t *pmod,
                      const struct asn1p_param_s *p) {
    const asn1p_ref_t *gref = p->governor;
    asn1p_expr_t *sym = NULL;
    if(!gref && !p->governor_expr) return 1;
    if(!gref && p->governor_expr->expr_type == A1TC_REFERENCE)
        gref = p->governor_expr->reference;
    if(gref) {
        int saved = errno;
        sym = WITH_MODULE(pmod, asn1f_lookup_symbol(arg, NULL, gref));
        errno = saved;
    }
    if(sym && sym->meta_type == AMT_OBJECTCLASS) return 0;
    return p->argument && islower((unsigned char)p->argument[0]);
}

/*
 * Whether a parameter stands for a value set: an upper-case dummy reference
 * with a type as its governor (X.683 8.3 b).  Its actual is written into the
 * body too; it is no object set.
 */
static int
_asn1f_pset_param_valueset(arg_t *arg, asn1p_module_t *pmod,
                           const struct asn1p_param_s *p) {
    const asn1p_ref_t *gref = p->governor;
    asn1p_expr_t *sym;
    int saved;
    if(!p->argument || !isupper((unsigned char)p->argument[0])) return 0;
    if(p->governor_expr
       && p->governor_expr->expr_type != A1TC_REFERENCE)
        return 1;           /* a built-in type, braces and all */
    if(!gref && p->governor_expr)
        gref = p->governor_expr->reference;
    if(!gref) return 0;
    saved = errno;
    sym = WITH_MODULE(pmod, asn1f_lookup_symbol(arg, NULL, gref));
    errno = saved;
    return sym && sym->meta_type != AMT_OBJECTCLASS;
}

static int
_asn1f_isident(int c) {
    return isalnum(c) || c == '-';
}

/*
 * The text before position i ends with a dot, white space apart ("M . A"),
 * which is not that of a range or of "..." (X.680 12.18, 12.19): a name after
 * ".." is the upper bound.
 */
static int
_asn1f_after_dot(const char *s, size_t i) {
    while(i && isspace((unsigned char)s[i - 1])) i--;
    return i && s[i - 1] == '.' && (i < 2 || s[i - 2] != '.');
}

static char *_asn1f_expand_psets(arg_t *arg, asn1p_module_t *ctx,
                                 const char *in, size_t len,
                                 int depth, int line);
static int _asn1f_actual_text(const asn1p_constraint_t *ct, char **out,
                              size_t *len);
static size_t _asn1f_lex_end(const char *t, size_t len, size_t i);
static int _asn1f_text_add(char **out, size_t *len, const char *t, size_t n);

/*
 * The text has the extension marker or names a parameterized object set
 * whose body has it (an instance of it cannot be put in parentheses).
 */
static int
_asn1f_text_has_ext(arg_t *arg, asn1p_module_t *ctx, const char *t, size_t len,
                    int depth) {
    size_t i;
    if(depth > 8) return 0;
    for(i = 0; i < len; i++) {
        const size_t lex = _asn1f_lex_end(t, len, i);
        if(lex != i) {
            i = lex - 1;
        } else if(t[i] == '.' && i + 2 < len && t[i + 1] == '.'
                  && t[i + 2] == '.') {
            return 1;
        } else if(isupper((unsigned char)t[i])
                  && (!i || (!_asn1f_isident((unsigned char)t[i - 1])
                             && t[i - 1] != '&'
                             && !_asn1f_after_dot(t, i)))) {
            size_t j = i;
            asn1p_module_t *pm = NULL;
            asn1p_expr_t *ps;
            const char *bt;
            size_t bl;
            while(j < len && _asn1f_isident((unsigned char)t[j])) j++;
            ps = _asn1f_find_pset(arg, ctx, t + i, j - i, &pm);
            if(ps) {
                char *body;
                int has;
                _asn1f_pset_body(ps, &bt, &bl);
                body = _asn1f_unglue_comments(bt, bl);
                has = _asn1f_text_has_ext(arg, pm ? pm : ctx, body,
                                          strlen(body), depth + 1);
                free(body);
                if(has) return 1;
            }
            i = j - 1;
        }
    }
    return 0;
}


/*
 * Remove each "Asn1cBodyValue-M." from the text; with (asn), for a text which
 * is read again, not of a name which M does not export.
 */
static void
_asn1f_unmark_body_values(asn1p_t *asn, char *text) {
    char *at, *from = text;
    while((at = strstr(from, ASN1F_BODY_VALUE))) {
        char *dot = strchr(at, '.');
        if(!dot) break;
        if(asn && asn1f_body_name_unexported(asn,
                at + strlen(ASN1F_BODY_VALUE))) {
            from = dot;
            continue;
        }
        memmove(at, dot + 1, strlen(dot + 1) + 1);
    }
}

/* Remove each "Asn1cBodyType-" of the text, or with (all) the module too */
static void
_asn1f_unmark_body_types(asn1p_t *asn, char *text, int all) {
    char *at, *from = text;
    while((at = strstr(from, ASN1F_BODY_TYPE))) {
        char *end = at + strlen(ASN1F_BODY_TYPE);
        /* the same for a type, set or object which M does not export */
        if(asn && asn1f_body_name_unexported(asn, end)) {
            from = end;
            continue;
        }
        if(!strncmp(end, ASN1F_AS_DUMMY, strlen(ASN1F_AS_DUMMY)))
            end += strlen(ASN1F_AS_DUMMY);
        if(all && strchr(end, '.')) end = strchr(end, '.') + 1;
        memmove(at, end, strlen(end) + 1);
    }
}

static void _asn1f_strip_marks(asn1p_expr_t *expr, int depth);

static void
_asn1f_strip_marks_value(asn1p_value_t *v, int depth) {
    if(!v || depth > 32) return;
    if(v->type == ATV_UNPARSED && v->value.string.buf
       && (strstr((char *)v->value.string.buf, ASN1F_DEFAULTS)
           || strstr((char *)v->value.string.buf, ASN1F_BODY_VALUE)
           || strstr((char *)v->value.string.buf, ASN1F_BODY_TYPE))) {
        /* without memory the lookups tell instances apart by the text */
        if(!v->marked_text)
            v->marked_text = strdup((char *)v->value.string.buf);
        _asn1f_unmark_body_values(NULL, (char *)v->value.string.buf);
        _asn1f_unmark_body_types(NULL, (char *)v->value.string.buf, 1);
        char *at;
        while((at = strstr((char *)v->value.string.buf, ASN1F_DEFAULTS))) {
            char *end = strstr(at, "*/");
            if(!end) break;
            end += 2;
            memmove(at, end, strlen(end) + 1);
        }
        v->value.string.size = strlen((char *)v->value.string.buf);
    } else if(v->type == ATV_TYPE) {
        _asn1f_strip_marks(v->value.v_type, depth + 1);
    } else if(v->type == ATV_CHOICE_IDENTIFIER) {
        _asn1f_strip_marks_value(v->value.choice_identifier.value, depth + 1);
    }
}

static void
_asn1f_strip_marks_constraint(asn1p_constraint_t *ct, int depth) {
    if(!ct || depth > 32) return;
    _asn1f_strip_marks_value(ct->containedSubtype, depth + 1);
    _asn1f_strip_marks_value(ct->value, depth + 1);
    _asn1f_strip_marks_value(ct->range_start, depth + 1);
    _asn1f_strip_marks_value(ct->range_stop, depth + 1);
    for(unsigned int i = 0; i < ct->el_count; i++)
        _asn1f_strip_marks_constraint(ct->elements[i], depth + 1);
}

static void
_asn1f_strip_marks(asn1p_expr_t *expr, int depth) {
    asn1p_expr_t *m;
    if(!expr || depth > 32) return;
    _asn1f_strip_marks_value(expr->value, depth);
    _asn1f_strip_marks_value(expr->marker.default_value, depth);
    _asn1f_strip_marks_constraint(expr->constraints, depth);
    TQ_FOR(m, &(expr->members), next)
        _asn1f_strip_marks(m, depth + 1);
    if(expr->rhs_pspecs)
        TQ_FOR(m, &(expr->rhs_pspecs->members), next)
            _asn1f_strip_marks(m, depth + 1);
}

/* The text of objects without the marks of bodies, for what comes after */
void
asn1f_strip_body_marks(asn1p_t *asn) {
    asn1p_module_t *mod;
    asn1p_expr_t *expr;
    TQ_FOR(mod, &asn->modules, mod_next)
        TQ_FOR(expr, &mod->members, next)
            _asn1f_strip_marks(expr, 0);
}

/*
 * A marked type reference is one of the module of the mark: the name is
 * looked up there, whatever that module exports.
 */
static void
_asn1f_type_mark_ref(arg_t *arg, asn1p_ref_t *ref) {
    const size_t skip = strlen(ASN1F_BODY_TYPE);
    asn1p_module_t *m;

    if(!ref || ref->comp_count < 2
       || strncmp(ref->components[0].name, ASN1F_BODY_TYPE, skip))
        return;
    TQ_FOR(m, &(arg->asn->modules), mod_next)
        if(!strcmp(m->ModuleName, ref->components[0].name + skip)) break;
    if(!m) return;
    free(ref->components[0].name);
    memmove(ref->components, ref->components + 1,
            (ref->comp_count - 1) * sizeof(ref->components[0]));
    ref->comp_count--;
    ref->module = m;
}

static void
_asn1f_type_marks_value(arg_t *arg, asn1p_value_t *v) {
    if(!v) return;
    if(v->type == ATV_REFERENCED) {
        _asn1f_type_mark_ref(arg, v->value.reference);
    } else if(v->type == ATV_TYPE) {
        _asn1f_type_marks(arg, v->value.v_type);
    } else if(v->type == ATV_UNPARSED && v->value.string.buf
              && strstr((char *)v->value.string.buf, ASN1F_BODY_TYPE)) {
        _asn1f_unmark_body_types(arg->asn, (char *)v->value.string.buf, 0);
        v->value.string.size = strlen((char *)v->value.string.buf);
    } else if(v->type == ATV_CHOICE_IDENTIFIER) {
        _asn1f_type_marks_value(arg, v->value.choice_identifier.value);
    }
}

static void
_asn1f_type_marks_constraint(arg_t *arg, asn1p_constraint_t *ct) {
    if(!ct) return;
    _asn1f_type_marks_value(arg, ct->containedSubtype);
    _asn1f_type_marks_value(arg, ct->value);
    _asn1f_type_marks_value(arg, ct->range_start);
    _asn1f_type_marks_value(arg, ct->range_stop);
    for(unsigned int i = 0; i < ct->el_count; i++)
        _asn1f_type_marks_constraint(arg, ct->elements[i]);
}

/* The marks of a parsed setting */
static void
_asn1f_type_marks(arg_t *arg, asn1p_expr_t *expr) {
    asn1p_expr_t *m;
    if(expr->reference && expr->reference->comp_count > 1
       && !strncmp(expr->reference->components[0].name,
                   ASN1F_BODY_TYPE ASN1F_AS_DUMMY,
                   strlen(ASN1F_BODY_TYPE ASN1F_AS_DUMMY))) {
        char *name = expr->reference->components[0].name;
        const size_t at = strlen(ASN1F_BODY_TYPE);
        memmove(name + at, name + at + strlen(ASN1F_AS_DUMMY),
                strlen(name + at + strlen(ASN1F_AS_DUMMY)) + 1);
        expr->_mark |= TM_TYPE_DUMMY;
    }
    _asn1f_type_mark_ref(arg, expr->reference);
    if(expr->Identifier && strstr(expr->Identifier, ASN1F_BODY_TYPE))
        _asn1f_unmark_body_types(NULL, expr->Identifier, 1);
    _asn1f_type_marks_value(arg, expr->value);
    _asn1f_type_marks_value(arg, expr->marker.default_value);
    _asn1f_type_marks_constraint(arg, expr->constraints);
    TQ_FOR(m, &(expr->members), next)
        _asn1f_type_marks(arg, m);
    if(expr->rhs_pspecs)
        TQ_FOR(m, &(expr->rhs_pspecs->members), next)
            _asn1f_type_marks(arg, m);
}

/* The module of the value assignment which name means in mod, if any */
static asn1p_module_t *
_asn1f_value_module(arg_t *arg, asn1p_module_t *mod, const char *name) {
    asn1p_module_t *from = asn1f_lookup_in_module(mod, name)
        ? mod : asn1f_lookup_in_imports(arg, mod, name);
    asn1p_expr_t *v = from ? asn1f_lookup_in_module(from, name) : NULL;
    return v && v->meta_type == AMT_VALUE && v->expr_type != A1TC_UNIVERVAL
        ? from : NULL;
}

/* The end of the comment (X.680 12.6) at i, or i if there is none */
static size_t
_asn1f_comment_end(const char *t, size_t len, size_t i) {
    if(i + 1 >= len) return i;
    if(t[i] == '-' && t[i + 1] == '-') {
        for(i += 2; i < len && t[i] != '\n'; i++)
            if(t[i] == '-' && i + 1 < len && t[i + 1] == '-') return i + 2;
    } else if(t[i] == '/' && t[i + 1] == '*') {
        int depth = 1;  /* they nest (X.680 12.6.4) */
        for(i += 2; i < len; i++) {
            if(i + 1 >= len) continue;
            if(t[i] == '*' && t[i + 1] == '/') {
                if(!--depth) return i + 2;
                i++;
            } else if(t[i] == '/' && t[i + 1] == '*') {
                depth++;
                i++;
            }
        }
    }
    return i;
}

/* The end of the white space and comments at i */
static size_t
_asn1f_space_end(const char *t, size_t len, size_t i) {
    for(;;) {
        size_t j;
        while(i < len && isspace((unsigned char)t[i])) i++;
        j = _asn1f_comment_end(t, len, i);
        if(j == i) return i;
        i = j;
    }
}

/*
 * The end of the Value written at i, after DEFAULT: "identifier :" any number
 * of times, then "{ ... }" or one word.
 */
static size_t
_asn1f_default_value_end(const char *t, size_t len, size_t i) {
    for(;;) {
        size_t j, c;
        int depth = 0;
        i = _asn1f_space_end(t, len, i);
        if(i < len && t[i] == '{') {
            while(i < len) {
                c = _asn1f_comment_end(t, len, i);
                if(c != i) {
                    i = c;
                    continue;
                }
                if(t[i] == '"' || t[i] == '\'') {
                    const char quote = t[i];
                    for(i++; i < len && t[i] != quote; i++) ;
                } else if(t[i] == '{') {
                    depth++;
                } else if(t[i] == '}' && --depth == 0) {
                    return i + 1;
                }
                i++;
            }
            return len;
        }
        for(j = i; j < len && (_asn1f_isident((unsigned char)t[j])
                               || t[j] == '.'); j++) ;
        c = _asn1f_space_end(t, len, j);
        if(j > i && c < len && t[c] == ':'
           && (c + 1 >= len || t[c + 1] != ':')) {
            i = c + 1;
            continue;
        }
        return j;
    }
}

/* Whether the module exports the name (X.680 13.2) */
static int
_asn1f_quiet_exports(const asn1p_module_t *mod, const char *name) {
    const asn1p_xports_t *exports = TQ_FIRST(&(mod->exports));
    const asn1p_expr_t *item;
    if(!exports) return 1;
    TQ_FOR(item, &(exports->xp_members), next)
        if(!strcmp(item->Identifier, name)) return 1;
    return 0;
}

/*
 * The assignment that the name means in the module, without a message: the
 * checks of the module report what is wrong with it.  With (listed) the module
 * must define the name or list it in a FROM clause; else the other modules it
 * imports from are searched too, as asn1f_lookup_in_imports() does.
 */
static asn1p_expr_t *
_asn1f_quiet_lookup(arg_t *arg, asn1p_module_t *mod, const char *name,
                    int listed) {
    asn1p_expr_t *m = NULL;
    int hops, pass;

    for(hops = 0; !m && mod && hops < 8; hops++) {
        asn1p_module_t *next = NULL;    /* which lists the name further on */
        m = asn1f_lookup_in_module(mod, name);
        for(pass = 0; !m && !next && pass < (listed ? 1 : 2); pass++) {
            asn1p_xports_t *xp;
            TQ_FOR(xp, &(mod->imports), xp_next) {
                asn1p_module_t *from;
                asn1p_expr_t *tc = NULL;
                if(!pass) {
                    TQ_FOR(tc, &(xp->xp_members), next)
                        if(!strcmp(name, tc->Identifier)) break;
                    if(!tc) continue;
                }
                TQ_FOR(from, &(arg->asn->modules), mod_next)
                    if(!strcmp(from->ModuleName, xp->fromModuleName)) break;
                /* a name the module does not export is not imported */
                if(!from || !_asn1f_quiet_exports(from, name)) continue;
                m = asn1f_lookup_in_module(from, name);
                if(!pass) next = from;
                if(m) break;
            }
        }
        mod = next;
    }
    return m;
}

/*
 * The braces that are open while the body of a parameterized object set is
 * copied tell what a name is there.
 */
enum pset_brace {
    PB_SET,     /* a set of objects, or the actual parameters of a set */
    PB_OBJECT,  /* an object: the settings of its value fields */
    PB_VALUE,   /* a value */
    PB_TYPE     /* a type or a constraint: its names are identifiers */
};
#define PB_MAX 64

/* The "{" at i follows the word w[0 .. wl), or the character c */
static enum pset_brace
_asn1f_pset_brace(arg_t *arg, asn1p_module_t *pmod, const char *body,
                  size_t blen, size_t i, int c, const char *w, size_t wl,
                  int parent, int in_parens) {
    static const char *const types[] = { "SEQUENCE", "SET", "CHOICE",
        "INTEGER", "ENUMERATED", "STRING", "CLASS", "INSTANCE", NULL };
    char name[128];
    size_t k;
    int depth = 0;

    if(parent == PB_TYPE || parent == PB_VALUE)
        return (enum pset_brace)parent;
    if(parent == PB_OBJECT && in_parens) return PB_TYPE;
    if(c == 'w') {
        asn1p_expr_t *m;
        for(k = 0; types[k]; k++)
            if(strlen(types[k]) == wl && !memcmp(types[k], w, wl))
                return PB_TYPE;
        if(!wl || wl >= sizeof(name) || !isupper((unsigned char)w[0]))
            return PB_VALUE;
        memcpy(name, w, wl);
        name[wl] = '\0';
        m = _asn1f_quiet_lookup(arg, pmod, name, 1);
        if(!m || !m->lhs_params) return PB_VALUE;
        /* a parameterized type: its actual parameters stay as they are */
        return _asn1f_is_pset(m) ? PB_SET : PB_TYPE;
    }
    if(c && !strchr("{}|,(^)", c)) return PB_VALUE;
    /* a set begins with an object in braces or has a union at its top */
    k = _asn1f_space_end(body, blen, i + 1);
    if(k < blen && body[k] == '{') return PB_SET;
    for(; k < blen; k++) {
        if(body[k] == '"') {
            for(k++; k < blen && body[k] != '"'; k++) ;
        } else if(body[k] == '{' || body[k] == '(') {
            depth++;
        } else if(body[k] == '}' || body[k] == ')') {
            if(!depth--) break;
        } else if(body[k] == '|' && !depth) {
            return PB_SET;
        }
    }
    return PB_OBJECT;
}

/* Whether the value assignment is that of an information object */
static int
_asn1f_quiet_object(arg_t *arg, asn1p_expr_t *v) {
    int hops;
    for(hops = 0; hops < 8 && v && v->reference && v->module; hops++) {
        const asn1p_ref_t *ref = v->reference;
        v = _asn1f_quiet_lookup(arg, v->module,
                                ref->components[ref->comp_count - 1].name, 0);
        if(v && v->meta_type == AMT_OBJECTCLASS) return 1;
    }
    return 0;
}

/*
 * The module of the value that the name means in pmod, where that is not the
 * one it means in the module of the use (there), else NULL.  Information
 * objects are not values.  In an actual parameter (nested) a name the module
 * of the use does not know would be taken from the set it is passed to.
 * (setting) is for a place other than a DEFAULT.
 */
static asn1p_module_t *
_asn1f_body_value_of(arg_t *arg, asn1p_module_t *pmod, asn1p_module_t *there,
                     const char *s, size_t n, int nested, int setting) {
    char tok[128];
    asn1p_module_t *here, *other;
    asn1p_expr_t *v, *o;

    if(pmod == there || n >= sizeof(tok)) return NULL;
    if(g_foreign_object) nested = 1;
    memcpy(tok, s, n);
    tok[n] = '\0';
    if(!setting) {
        here = _asn1f_value_module(arg, pmod, tok);
        other = _asn1f_value_module(arg, there, tok);
        return here && here != other && (other || nested) ? here : NULL;
    }
    v = _asn1f_quiet_lookup(arg, pmod, tok, 1);
    if(!v || v->meta_type != AMT_VALUE || v->expr_type == A1TC_UNIVERVAL
       || _asn1f_quiet_object(arg, v))
        return NULL;
    here = v->module;
    o = _asn1f_quiet_lookup(arg, there, tok, 0);
    other = o && o->meta_type == AMT_VALUE && o->expr_type != A1TC_UNIVERVAL
        ? o->module : NULL;
    /* a name which pmod imports is not found in "there" by itself */
    return here != other && (other || nested || here != pmod) ? here : NULL;
}

/*
 * Whether the text declares the name as an identifier, "name (": in a
 * constraint of that type the name is the identifier (X.680 19.12).
 */
static int
_asn1f_named_in(const char *body, size_t blen, const char *s, size_t n) {
    size_t i;
    for(i = 0; i + n < blen; i++) {
        size_t c = _asn1f_lex_end(body, blen, i);
        if(c != i) {
            i = c - 1;
            continue;
        }
        if(memcmp(body + i, s, n)
           || (i && (_asn1f_isident((unsigned char)body[i - 1])
                     || body[i - 1] == '.'))
           || _asn1f_isident((unsigned char)body[i + n]))
            continue;
        c = _asn1f_space_end(body, blen, i + n);
        if(c < blen && body[c] == '(') return 1;
    }
    return 0;
}

/*
 * The end of the comment, cstring, bstring or hstring (X.680 12.6, 12.10,
 * 12.12, 12.14) that begins at i, or i if there is none: no name is in them.
 * A quotation mark in a cstring is a pair of them: two strings here.
 */
static size_t
_asn1f_lex_end(const char *t, size_t len, size_t i) {
    if(i < len && (t[i] == '"' || t[i] == '\'')) {
        const char quote = t[i];
        for(i++; i < len && t[i] != quote; i++) ;
        return i < len ? i + 1 : len;
    }
    return _asn1f_comment_end(t, len, i);
}

/* Whether the module defines or imports the name */
static int
_asn1f_module_knows(const asn1p_module_t *m, const char *s, size_t n) {
    const asn1p_expr_t *e;
    const asn1p_xports_t *x;
    TQ_FOR(e, &m->members, next)
        if(e->Identifier && strlen(e->Identifier) == n
           && !memcmp(e->Identifier, s, n))
            return 1;
    TQ_FOR(x, &m->imports, xp_next)
        TQ_FOR(e, &x->xp_members, next)
            if(e->Identifier && strlen(e->Identifier) == n
               && !memcmp(e->Identifier, s, n))
                return 1;
    return 0;
}

/*
 * Whether a scanner of this file has to find a name next to the comment at
 * [i, j): a parameter of the set (pset), a parameterized set, a word of its
 * class syntax, or, where the set is of another module (pmod), a reference
 * which may get a mark.
 */
static int
_asn1f_comment_matters(arg_t *arg, asn1p_expr_t *pset, asn1p_module_t *pmod,
                       const char *t, size_t len, size_t i, size_t j) {
    size_t from[2], to[2];
    from[0] = to[0] = i;
    while(from[0]
          && (isalnum((unsigned char)t[from[0] - 1])
              || (t[from[0] - 1] == '-' && from[0] > 1
                  && isalnum((unsigned char)t[from[0] - 2]))))
        from[0]--;
    from[1] = to[1] = j;
    while(to[1] < len
          && (isalnum((unsigned char)t[to[1]])
              || (t[to[1]] == '-' && to[1] + 1 < len
                  && isalnum((unsigned char)t[to[1] + 1]))))
        to[1]++;
    for(int w = 0; w < 2; w++) {
        const char *s = t + from[w];
        const size_t n = to[w] - from[w];
        asn1p_module_t *m = NULL;
        if(!n) continue;
        for(int k = 0; pset && k < pset->lhs_params->params_count; k++) {
            const char *a = pset->lhs_params->params[k].argument;
            if(a && strlen(a) == n && !memcmp(a, s, n)) return 1;
        }
        if(_asn1f_find_pset(arg, pmod ? pmod : arg->mod, s, n, &m)) return 1;
        /* a word of the class syntax: ID--c--6 */
        if(pset && n < 64) {
            char word[64];
            memcpy(word, s, n);
            word[n] = '\0';
            if(_asn1f_class_literal(arg, pmod, pset, word)) return 1;
        }
        if(pmod && pmod != arg->mod
           && (_asn1f_module_knows(pmod, s, n)
               || _asn1f_module_knows(arg->mod, s, n)))
            return 1;
    }
    return 0;
}

/*
 * A copy of the text without the comments written against a word, with a
 * space only between two words.  A comment has no syntactic significance
 * (X.680 12.6.1) and a name ends before two hyphens (12.3), but the scanners
 * of this file take a hyphen for a part of a name.  Line numbers stay.  An
 * inline type is named after its text, so no other white space is added.
 */
static char *
_asn1f_unglue(arg_t *arg, asn1p_expr_t *pset, asn1p_module_t *pmod,
              const char *t, size_t len) {
    char *out = malloc(len + 1);
    size_t o = 0, i = 0;
    assert(out);
    while(i < len) {
        const size_t j = _asn1f_lex_end(t, len, i);
        if(j != i && t[i] != '"' && t[i] != '\''
           && ((i && isalnum((unsigned char)t[i - 1]))
               || (j < len && isalnum((unsigned char)t[j])))
           && (!arg || _asn1f_comment_matters(arg, pset, pmod, t, len, i, j))) {
            const size_t at = o;
            const int left = i && (isalnum((unsigned char)t[i - 1])
                                   || t[i - 1] == '-');
            const int right = j < len && (isalnum((unsigned char)t[j])
                                          || t[j] == '-' || t[j] == '&');
            for(; i < j; i++)
                if(t[i] == '\n') out[o++] = '\n';
            if(left && right && o == at) out[o++] = ' ';
        } else if(j != i) {
            memcpy(out + o, t + i, j - i);
            o += j - i;
            i = j;
        } else {
            out[o++] = t[i++];
        }
    }
    out[o] = '\0';
    return out;
}

static char *
_asn1f_unglue_comments(const char *t, size_t len) {
    return _asn1f_unglue(NULL, NULL, NULL, t, len);
}

static char *
_asn1f_unglue_names(arg_t *arg, asn1p_expr_t *pset, asn1p_module_t *pmod,
                    const char *t, size_t len) {
    return _asn1f_unglue(arg, pset, pmod, t, len);
}

/*
 * Each comment of the text becomes one space (X.680 12.6.1: a comment has no
 * syntactic significance), for a text which names a type. Strings stay.
 */
static void
_asn1f_blank_comments(char *t) {
    const size_t len = strlen(t);
    size_t i = 0, o = 0;
    while(i < len) {
        size_t j = _asn1f_lex_end(t, len, i);
        if(j == i) {
            t[o++] = t[i++];
        } else if(t[i] == '"' || t[i] == '\'') {
            while(i < j) t[o++] = t[i++];
        } else {
            t[o++] = ' ';
            i = j;
        }
    }
    t[o] = '\0';
}

/*
 * The text without comments, with one space where white space or comments
 * stand between two words (X.680 12.1.4 to 12.1.6, 12.6.1) and none
 * elsewhere. What is in quotes stays, but for the white space which has no
 * significance there (12.10, 12.12, 12.14.1). free() the result.
 */
static char *
_asn1f_canonical_text(const char *t) {
    const size_t len = strlen(t);
    char *out = malloc(len + 1);
    size_t i = 0, o = 0;
    int gap = 0;
    assert(out);
    while(i < len) {
        const unsigned char c = t[i];
        size_t j = _asn1f_lex_end(t, len, i);
        if(isspace(c) || (j != i && c != '"' && c != '\'')) {
            i = j != i ? j : i + 1;
            gap = 1;
            continue;
        }
        if(gap && o && (isalnum((unsigned char)out[o - 1]) || out[o - 1] == '-')
           && (isalnum(c) || c == '-'))
            out[o++] = ' ';
        gap = 0;
        if(j == i) j = i + 1;
        if(c == '\'' && j < len && (t[j] == 'B' || t[j] == 'H')) {
            /* a bstring or hstring (12.10, 12.12) */
            for(; i < j; i++)
                if(!isspace((unsigned char)t[i])) out[o++] = t[i];
        } else if(c == '"') {
            /* a cstring: no spacing at the line ends (12.14.1) */
            const size_t n = j - i;
            memcpy(out + o, t + i, n);
            o += asn1p_cstring_fold(out + o, n);
            i = j;
        }
        while(i < j) out[o++] = t[i++];
    }
    out[o] = '\0';
    return out;
}

/* The braces after this word list identifiers (X.680 19, 20, 22, 25, 29) */
static int
_asn1f_identifier_list(const char *w, size_t wl) {
    static const char *const words[] = { "SEQUENCE", "SET", "CHOICE",
        "INTEGER", "ENUMERATED", "STRING", "COMPONENTS", NULL };
    size_t k;
    for(k = 0; words[k]; k++)
        if(strlen(words[k]) == wl && !memcmp(words[k], w, wl)) return 1;
    return 0;
}

/*
 * Whether the text declares the name as an identifier of a member, an
 * enumerator, a named number or a named bit, at the start of an item of such
 * a list.  With (members) only as a member or alternative, a type after it.
 */
static int
_asn1f_declares(const char *t, size_t len, const char *s, size_t n,
                int members) {
    char list[PB_MAX];
    int depth = 0, lastc = 0;
    size_t i = 0, ws = 0, we = 0;
    list[0] = 0;
    while(i < len) {
        size_t j = _asn1f_lex_end(t, len, i);
        const int c = (unsigned char)t[i];
        if(j != i) {
            if(c == '"' || c == '\'') lastc = c;
            i = j;
            continue;
        }
        if(_asn1f_isident(c)) {
            for(j = i; j < len && _asn1f_isident((unsigned char)t[j]); j++) ;
            if(j - i == n && !memcmp(t + i, s, n) && depth < PB_MAX
               && list[depth] && (lastc == '{' || lastc == ','
                                  || lastc == '[')) {
                size_t k = _asn1f_space_end(t, len, j);
                if(!members || (k < len && (isupper((unsigned char)t[k])
                                            || t[k] == '[')))
                    return 1;
            }
            ws = i;
            we = j;
            lastc = 'w';
            i = j;
            continue;
        }
        if(c == '{') {
            if(++depth < PB_MAX)
                list[depth] = lastc == 'w'
                    && _asn1f_identifier_list(t + ws, we - ws);
        } else if(c == '}' && depth) {
            depth--;
        }
        if(!isspace(c)) lastc = c;
        i++;
    }
    return 0;
}

/*
 * The text of an actual parameter written in the module (writer), before it
 * takes the place of its dummy reference in a body which is read in another
 * module: each value name that means something else in one of the modules
 * (there) is marked with the writer's (X.683 9.8).
 */
static char *
_asn1f_mark_actual(arg_t *arg, asn1p_module_t *writer, asn1p_module_t *body,
                   asn1p_module_t *use, const char *t) {
    const size_t len = strlen(t);
    char *out = NULL;
    size_t olen = 0, i = 0;

    if(_asn1f_text_add(&out, &olen, "", 0)) return NULL;
    while(i < len) {
        size_t j = _asn1f_lex_end(t, len, i);
        if(j != i) {
            ;
        } else if(isalpha((unsigned char)t[i])
                  && (!i || (!_asn1f_isident((unsigned char)t[i - 1])
                             && t[i - 1] != '&'
                             && !_asn1f_after_dot(t, i)))) {
            size_t c;
            for(j = i; j < len && _asn1f_isident((unsigned char)t[j]); j++) ;
            c = _asn1f_space_end(t, len, j);
            if(islower((unsigned char)t[i])
               && (c >= len || (t[c] != ':' && t[c] != '('
                                && (t[c] != '<' || t[c + 1] == '.')))
               && !_asn1f_declares(t, len, t + i, j - i, 0)) {
                asn1p_module_t *here = _asn1f_body_value_of(arg, writer, body,
                    t + i, j - i, 1, 1);
                if(!here)
                    here = _asn1f_body_value_of(arg, writer, use, t + i,
                                                j - i, 1, 1);
                /* "0.. Asn1cBodyValue-M.name"; else the text as it is */
                if(here
                   && ((olen && out[olen - 1] == '.'
                        && _asn1f_text_add(&out, &olen, " ", 1))
                       || _asn1f_text_add(&out, &olen, ASN1F_BODY_VALUE,
                                          strlen(ASN1F_BODY_VALUE))
                       || _asn1f_text_add(&out, &olen, here->ModuleName,
                                          strlen(here->ModuleName))
                       || _asn1f_text_add(&out, &olen, ".", 1)))
                    return NULL;
            }
        } else {
            j = i + 1;
        }
        if(_asn1f_text_add(&out, &olen, t + i, j - i)) return NULL;
        i = j;
    }
    return out;
}

/*
 * Whether the word t[ws .. we) before a "{" is a parameterized reference of
 * the module of the body which is not an object set: the braces have its
 * actual parameters (X.683 9.2).
 */
static int
_asn1f_has_actuals(arg_t *arg, asn1p_module_t *pmod, const char *t,
                   size_t ws, size_t we) {
    char name[128];
    asn1p_expr_t *m;
    if(we <= ws || we - ws >= sizeof(name) || !isalpha((unsigned char)t[ws]))
        return 0;
    memcpy(name, t + ws, we - ws);
    name[we - ws] = '\0';
    m = _asn1f_quiet_lookup(arg, pmod, name, 1);
    return m && m->lhs_params && !_asn1f_is_pset(m);
}

/*
 * Whether the type written before the position (a DEFAULT, or the "(" of a
 * constraint) has the name among its named numbers, enumerators or named
 * bits: in a value of the type the name is that identifier (X.680 19.12,
 * 20.11) and not a reference.
 */
static int
_asn1f_type_declares(arg_t *arg, asn1p_module_t *pmod, const char *body,
                     size_t at, const char *s, size_t n) {
    char name[128];
    asn1p_expr_t *m;
    size_t e = at, b;
    int hops, depth = 0;

    for(;;) {       /* the constraints of the type */
        while(e && isspace((unsigned char)body[e - 1])) e--;
        if(!e || body[e - 1] != ')') break;
        do {
            e--;
            depth += body[e] == ')' ? 1 : body[e] == '(' ? -1 : 0;
        } while(e && depth);
    }
    if(!e) return 0;
    if(body[e - 1] == '}') {    /* "INTEGER { ... }" */
        b = e;
        do {
            b--;
            depth += body[b] == '}' ? 1 : body[b] == '{' ? -1 : 0;
        } while(b && depth);
        while(b && isspace((unsigned char)body[b - 1])) b--;
        for(at = b; at && _asn1f_isident((unsigned char)body[at - 1]); at--) ;
        return _asn1f_identifier_list(body + at, b - at)
               && _asn1f_declares(body + at, e - at, s, n, 0);
    }
    for(b = e; b && _asn1f_isident((unsigned char)body[b - 1]); b--) ;
    if(e <= b || e - b >= sizeof(name) || !isupper((unsigned char)body[b]))
        return 0;
    memcpy(name, body + b, e - b);
    name[e - b] = '\0';
    m = _asn1f_quiet_lookup(arg, pmod, name, 1);
    for(hops = 0; m && m->expr_type == A1TC_REFERENCE && hops < 8; hops++) {
        const asn1p_ref_t *ref = m->reference;
        if(!ref || !m->module) return 0;
        m = _asn1f_quiet_lookup(arg, m->module,
                                ref->components[ref->comp_count - 1].name, 1);
    }
    if(m && (m->expr_type == ASN_BASIC_INTEGER
             || m->expr_type == ASN_BASIC_ENUMERATED
             || m->expr_type == ASN_BASIC_BIT_STRING)) {
        const asn1p_expr_t *id;
        TQ_FOR(id, &(m->members), next)
            if(id->Identifier && strlen(id->Identifier) == n
               && !memcmp(id->Identifier, s, n))
                return 1;
    }
    return 0;
}

/*
 * Whether the type that name means in mod has the identifier among its named
 * numbers, here or in a component written in it.
 */
static int
_asn1f_type_has_name(arg_t *arg, const asn1p_expr_t *t, asn1p_module_t *mod,
                     const char *name, int depth) {
    const asn1p_expr_t *m;
    if(!t || depth > 8) return 0;
    if(t->expr_type == A1TC_REFERENCE && t->reference) {
        const asn1p_ref_t *ref = t->reference;
        const asn1p_expr_t *to = _asn1f_quiet_lookup(arg, mod,
            ref->components[ref->comp_count - 1].name, 0);
        if(to && to != t
           && _asn1f_type_has_name(arg, to, to->module ? to->module : mod,
                                   name, depth + 1))
            return 1;
    }
    TQ_FOR(m, &(t->members), next) {
        if(m->expr_type == A1TC_UNIVERVAL) {
            if(m->Identifier && !strcmp(m->Identifier, name)) return 1;
        } else if(_asn1f_type_has_name(arg, m, mod, name, depth + 1)) {
            return 1;
        }
    }
    return 0;
}

/* The place in a body where the actual parameter of a dummy is written */
struct pset_place {
    asn1p_module_t *pmod;
    const char *body;
    size_t blen;
    size_t at;          /* where the dummy is */
    size_t dend, dpos;  /* the last DEFAULT */
    /* the parameterized reference whose actual parameters it is in */
    size_t ts, te;
};

/*
 * Whether the type of the member whose DEFAULT is at (at) in the body has the
 * name among its identifiers, at any depth: written in place, or in a type
 * named there.  Any part of the DEFAULT value may be of such a type.
 */
static int
_asn1f_member_has_name(arg_t *arg, asn1p_module_t *pmod, const char *body,
                       size_t at, const char *name) {
    const size_t n = strlen(name);
    size_t b, i;
    int depth = 0;

    for(b = at; b; b--) {
        const char c = body[b - 1];
        if(c == '}' || c == ')') {
            depth++;
        } else if(c == '{' || c == '(') {
            if(!depth) break;
            depth--;
        } else if(c == ',' && !depth) {
            break;
        }
    }
    if(_asn1f_declares(body + b, at - b, name, n, 0)) return 1;
    for(i = b; i < at;) {
        size_t j = _asn1f_lex_end(body, at, i);
        if(j != i) {
            i = j;
            continue;
        }
        for(j = i; j < at && _asn1f_isident((unsigned char)body[j]); j++) ;
        if(j == i) {
            i++;
            continue;
        }
        if(isupper((unsigned char)body[i])) {
            char tname[128];
            if(j - i < sizeof(tname)) {
                const asn1p_expr_t *t;
                memcpy(tname, body + i, j - i);
                tname[j - i] = '\0';
                t = _asn1f_quiet_lookup(arg, pmod, tname, 1);
                if(t && _asn1f_type_has_name(arg, t,
                        t->module ? t->module : pmod, name, 0))
                    return 1;
            }
        }
        i = j;
    }
    return 0;
}

/*
 * Whether the body declares the name, and each time as that number.
 */
static int
_asn1f_numbered_as(const char *body, const char *name, asn1c_integer_t num) {
    const size_t len = strlen(body), n = strlen(name);
    size_t i = 0;
    int found = 0;

    while(i < len) {
        size_t j = _asn1f_lex_end(body, len, i);
        if(j != i) {
            i = j;
            continue;
        }
        for(j = i; j < len && _asn1f_isident((unsigned char)body[j]); j++) ;
        if(j == i) {
            i++;
            continue;
        }
        if(j - i == n && !memcmp(body + i, name, n)) {
            size_t c = _asn1f_space_end(body, len, j);
            if(c < len && body[c] == '(') {
                char *end;
                const char *digits =
                    body + _asn1f_space_end(body, len, c + 1);
                long long v = strtoll(digits, &end, 10);
                if(end == digits || (asn1c_integer_t)v != num) return 0;
                c = _asn1f_space_end(body, len, end - body);
                if(c >= len || body[c] != ')') return 0;
                found = 1;
            }
        }
        i = j;
    }
    return found;
}

/*
 * Whether the name, written at that place, would be read as an identifier of
 * the type there (X.680 19.12) and not as a value reference.
 */
static int
_asn1f_identifier_at(arg_t *arg, const struct pset_place *pl,
                     const char *name) {
    const size_t n = strlen(name);
    const char *body = pl->body;
    size_t i;
    int depth = 0;

    if(pl->at < pl->dend
       && (_asn1f_type_declares(arg, pl->pmod, body, pl->dpos, name, n)
           || _asn1f_member_has_name(arg, pl->pmod, body, pl->dpos, name)))
        return 1;
    /* the constraints the place is in */
    for(i = pl->at; i; i--) {
        if(body[i - 1] == ')') {
            depth++;
        } else if(body[i - 1] == '(') {
            size_t w;
            if(depth) { depth--; continue; }
            if(_asn1f_type_declares(arg, pl->pmod, body, i - 1, name, n))
                return 1;
            /* the values of SIZE are not of the type */
            for(w = i - 1; w && isspace((unsigned char)body[w - 1]); w--) ;
            if(w >= 4 && !memcmp(body + w - 4, "SIZE", 4)) break;
        }
    }
    /* an actual parameter of a parameterized type: the type it goes into */
    if(pl->te > pl->ts) {
        char tname[128];
        if(pl->te - pl->ts < sizeof(tname)) {
            const asn1p_expr_t *t;
            memcpy(tname, body + pl->ts, pl->te - pl->ts);
            tname[pl->te - pl->ts] = '\0';
            t = _asn1f_quiet_lookup(arg, pl->pmod, tname, 1);
            if(t && _asn1f_type_has_name(arg, t,
                    t->module ? t->module : pl->pmod, name, 0))
                return 1;
        }
    }
    return 0;
}

/* The number of the integer value that name means in mod, if it can be told */
static int
_asn1f_integer_of(arg_t *arg, asn1p_module_t *mod, const char *name,
                  asn1c_integer_t *num, int depth) {
    const asn1p_expr_t *v;
    const asn1p_ref_t *ref;
    const char *to;

    if(!mod || depth > 8) return 0;
    v = _asn1f_quiet_lookup(arg, mod, name, 0);
    if(!v || v->meta_type != AMT_VALUE || v->expr_type == A1TC_UNIVERVAL
       || v->lhs_params || !v->value)
        return 0;
    if(v->value->type == ATV_INTEGER) {
        *num = v->value->value.v_integer;
        return 1;
    }
    if(v->value->type != ATV_REFERENCED) return 0;
    ref = v->value->value.reference;
    to = ref->components[ref->comp_count - 1].name;
    mod = v->module;
    if(ref->comp_count == 1) {
        /* an identifier of the type of the value (X.680 19.12) */
        const asn1p_expr_t *t = v;
        for(int hops = 0; t && hops < 8; hops++) {
            const asn1p_expr_t *m;
            const asn1p_ref_t *tr;
            TQ_FOR(m, &(t->members), next) {
                if(m->expr_type != A1TC_UNIVERVAL || !m->Identifier
                   || strcmp(m->Identifier, to) || !m->value)
                    continue;
                if(m->value->type == ATV_INTEGER) {
                    *num = m->value->value.v_integer;
                    return 1;
                }
                if(m->value->type != ATV_REFERENCED) return 0;
                tr = m->value->value.reference;
                return _asn1f_integer_of(arg, t->module,
                    tr->components[tr->comp_count - 1].name, num, depth + 1);
            }
            if(t->expr_type != A1TC_REFERENCE || !t->reference) break;
            tr = t->reference;
            t = _asn1f_quiet_lookup(arg, t->module,
                    tr->components[tr->comp_count - 1].name, 0);
        }
    } else if(ref->comp_count == 2) {
        TQ_FOR(mod, &(arg->asn->modules), mod_next)
            if(!strcmp(mod->ModuleName, ref->components[0].name)) break;
    }
    return _asn1f_integer_of(arg, mod, to, num, depth + 1);
}

/*
 * The named number, bit or enumerator of that name of the governor of a
 * parameter, the governor being written in mod: NULL when it has none.
 */
static const asn1p_expr_t *
_asn1f_governor_item(arg_t *arg, asn1p_module_t *mod,
                     const struct asn1p_param_s *p, const char *name,
                     const asn1p_expr_t **type, asn1p_module_t **tmod) {
    const asn1p_expr_t *t = p->governor_expr;
    const asn1p_ref_t *ref = p->governor;
    *type = NULL;
    for(int hops = 0; hops < 8; hops++) {
        const asn1p_expr_t *m;
        if(t) {
            if(t->expr_type != A1TC_REFERENCE) {
                *type = t;
                *tmod = mod;
                TQ_FOR(m, &(t->members), next)
                    if(m->expr_type == A1TC_UNIVERVAL && m->Identifier
                       && !strcmp(m->Identifier, name))
                        return m;
                return NULL;
            }
            ref = t->reference;
            if(t->module) mod = t->module;
        }
        if(!ref) return NULL;
        t = _asn1f_quiet_lookup(arg, mod,
                ref->components[ref->comp_count - 1].name, 0);
        if(!t) return NULL;
        if(t->module) mod = t->module;
    }
    return NULL;
}

/*
 * The named number, bit or enumerator of that name of the governor of
 * parameter p of tmpl; *gov and *gmod are the governor type and its module.
 * A governor which is itself a dummy reference is the type given for it in
 * pspecs (X.683 8.3).
 */
static const asn1p_expr_t *
_asn1f_param_item(arg_t *arg, asn1p_expr_t *tmpl,
                  const struct asn1p_param_s *p, const asn1p_expr_t *pspecs,
                  const char *name, const asn1p_expr_t **gov,
                  asn1p_module_t **gmod) {
    struct asn1p_param_s given;
    int i;

    *gov = NULL;
    *gmod = tmpl->module;
    if(p->governor && p->governor->comp_count == 1)
        for(i = 0; i < tmpl->lhs_params->params_count; i++) {
            const char *a = tmpl->lhs_params->params[i].argument;
            const asn1p_expr_t *ap;
            int j;
            if(!a || strcmp(a, p->governor->components[0].name)) continue;
            ap = pspecs ? TQ_FIRST(&pspecs->members) : NULL;
            for(j = 0; ap && j < i; j++) ap = TQ_NEXT(ap, next);
            if(!ap) return NULL;
            memset(&given, 0, sizeof(given));
            given.governor_expr = (asn1p_expr_t *)(uintptr_t)ap;
            p = &given;
            if(ap->module) *gmod = ap->module;
            break;
        }
    return _asn1f_governor_item(arg, *gmod, p, name, gov, gmod);
}

/* The number of a named number. */
static int
_asn1f_item_number(arg_t *arg, asn1p_module_t *mod, const asn1p_expr_t *item,
                   asn1c_integer_t *num) {
    const asn1p_ref_t *ref;
    if(!item->value) return 0;
    if(item->value->type == ATV_INTEGER) {
        *num = item->value->value.v_integer;
        return 1;
    }
    if(item->value->type != ATV_REFERENCED) return 0;
    ref = item->value->value.reference;
    return _asn1f_integer_of(arg, mod,
                             ref->components[ref->comp_count - 1].name, num, 0);
}

/*
 * The same for a parameterized type, whose body is not instantiated as text:
 * the number that the actual value reference v of parameter p of tmpl stands
 * for.  A named number of the governor is what the name means, also where a
 * value of that name exists (X.680 19.12).  Another value name is written as
 * its number where the body has a type with the name among its identifiers,
 * which the generator would otherwise read (X.683 9.8).  NULL when the name
 * can stay.
 */
asn1p_value_t *
asn1f_actual_number(arg_t *arg, asn1p_expr_t *tmpl,
                    const struct asn1p_param_s *p, const asn1p_value_t *v,
                    asn1p_module_t *writer, const asn1p_expr_t *pspecs) {
    const asn1p_expr_t *gov, *item;
    asn1p_module_t *gmod;
    const char *name;
    asn1c_integer_t num;

    if(!v || v->type != ATV_REFERENCED
       || v->value.reference->comp_count != 1)
        return NULL;
    name = v->value.reference->components[0].name;
    if(v->value.reference->module) writer = v->value.reference->module;
    item = _asn1f_param_item(arg, tmpl, p, pspecs, name, &gov, &gmod);
    /* handed on by a dummy reference, it keeps the meaning which it had
     * where it was written (X.683 9.8) */
    if(v->outer_meaning) item = NULL;
    if(gov && (gov->expr_type == ASN_BASIC_BIT_STRING
               || gov->expr_type == ASN_BASIC_ENUMERATED))
        return NULL;
    if(item) {
        if(!_asn1f_item_number(arg, gmod, item, &num)) return NULL;
    } else if(!_asn1f_type_has_name(arg, tmpl, tmpl->module, name, 0)
              || !_asn1f_integer_of(arg, writer, name, &num, 0)) {
        return NULL;
    }
    return asn1p_value_fromint(num);
}

/*
 * The same for the named numbers of the governor written in a value set
 * which is the actual parameter (X.680 19.12).
 */
void
asn1f_number_valueset(arg_t *arg, asn1p_expr_t *tmpl,
                      const struct asn1p_param_s *p,
                      const asn1p_expr_t *pspecs, asn1p_constraint_t *ct) {
    asn1p_value_t **values[3];
    unsigned int i;

    if(!ct) return;
    values[0] = &ct->value;
    values[1] = &ct->range_start;
    values[2] = &ct->range_stop;
    for(i = 0; i < 3; i++) {
        asn1p_value_t *v = *values[i];
        const asn1p_expr_t *gov, *item;
        asn1p_module_t *gmod;
        asn1c_integer_t num;
        asn1p_value_t *n;
        if(!v || v->type != ATV_REFERENCED
           || v->value.reference->comp_count != 1
           || v->outer_meaning)	/* handed on by a dummy (X.683 9.8) */
            continue;
        item = _asn1f_param_item(arg, tmpl, p, pspecs,
                   v->value.reference->components[0].name, &gov, &gmod);
        if(!item || gov->expr_type != ASN_BASIC_INTEGER
           || !_asn1f_item_number(arg, gmod, item, &num)
           || !(n = asn1p_value_fromint(num))) {
            v->outer_meaning = 1;	/* a value: it stays one */
            continue;
        }
        asn1p_value_free(*values[i]);
        *values[i] = n;
    }
    for(i = 0; i < ct->el_count; i++)
        asn1f_number_valueset(arg, tmpl, p, pspecs, ct->elements[i]);
}

/*
 * The actual parameter is value notation of the governor of its dummy
 * reference, and its value takes the place of the dummy (X.683 9.7, 9.8).
 * Where a value name of its text would be read at that place as an identifier
 * of the type there (X.680 19.12), the number is written instead.  NULL when
 * the text can stay.
 */
static char *
_asn1f_number_actual(arg_t *arg, asn1p_module_t *writer,
                     const struct pset_place *pl,
                     const struct asn1p_param_s *p, const char *t) {
    const size_t len = strlen(t), skip = strlen(ASN1F_BODY_VALUE);
    char *out = NULL;
    size_t olen = 0, i = 0;
    int changed = 0;

    if(_asn1f_text_add(&out, &olen, "", 0)) return NULL;
    while(i < len) {
        size_t j = _asn1f_lex_end(t, len, i);
        if(j != i) {
            ;
        } else if(isalpha((unsigned char)t[i])) {
            asn1p_module_t *mod = writer;
            char mname[128], name[128];
            size_t ns = i, c;
            for(j = i; j < len && _asn1f_isident((unsigned char)t[j]); j++) ;
            /* "M.name", perhaps marked: of a body, or an actual told apart */
            if(isupper((unsigned char)t[i]) && j + 1 < len && t[j] == '.'
               && islower((unsigned char)t[j + 1])) {
                const size_t ms =
                    !strncmp(t + i, ASN1F_BODY_VALUE, skip) ? i + skip
                    : !strncmp(t + i, ASN1F_ACTUAL_VALUE,
                               strlen(ASN1F_ACTUAL_VALUE))
                        ? i + strlen(ASN1F_ACTUAL_VALUE) : i;
                if(j - ms < sizeof(mname)) {
                    memcpy(mname, t + ms, j - ms);
                    mname[j - ms] = '\0';
                    TQ_FOR(mod, &(arg->asn->modules), mod_next)
                        if(!strcmp(mod->ModuleName, mname)) break;
                    ns = j + 1;
                    for(j = ns; j < len
                                && _asn1f_isident((unsigned char)t[j]); j++) ;
                }
            }
            c = _asn1f_space_end(t, len, j);
            if(mod && islower((unsigned char)t[ns]) && j - ns < sizeof(name)
               && (ns != i || !_asn1f_after_dot(t, i))
               && (c >= len || (t[c] != ':' && t[c] != '('
                                && (t[c] != '<' || t[c + 1] == '.')))
               && !_asn1f_declares(t, len, t + ns, j - ns, 0)) {
                asn1c_integer_t num;
                const asn1p_expr_t *gov, *item;
                asn1p_module_t *gmod = pl->pmod;
                int number = 0;
                memcpy(name, t + ns, j - ns);
                name[j - ns] = '\0';
                /*
                 * An identifier of the INTEGER governor is that (19.12):
                 * its number is written.  An enumerator and the names of a bit
                 * string value stay (20.11, 22.9).  Any other name is a
                 * value reference, also where it is an identifier at the
                 * place of the dummy reference.
                 */
                item = _asn1f_governor_item(arg, pl->pmod, p, name, &gov,
                                            &gmod);
                if(gov && (gov->expr_type == ASN_BASIC_BIT_STRING
                           || gov->expr_type == ASN_BASIC_ENUMERATED)) {
                    ;
                } else if(item) {
                    /*
                     * The number of the governor, also where the type at
                     * the place has the name with another one.
                     */
                    if(item->value) {
                        if(item->value->type == ATV_INTEGER) {
                            num = item->value->value.v_integer;
                            number = 1;
                        } else if(item->value->type == ATV_REFERENCED) {
                            const asn1p_ref_t *r =
                                item->value->value.reference;
                            number = _asn1f_integer_of(arg, gmod,
                                r->components[r->comp_count - 1].name,
                                &num, 0);
                        }
                    }
                    /*
                     * Unless the type at the place numbers the name the
                     * same: then it stays, as C names are made of this text.
                     */
                    if(number && _asn1f_identifier_at(arg, pl, name)
                       && _asn1f_numbered_as(pl->body, name, num))
                        number = 0;
                } else if(_asn1f_identifier_at(arg, pl, name)) {
                    number = _asn1f_integer_of(arg, mod, name, &num, 0);
                }
                if(number) {
                    const char *s = asn1p_itoa(num);
                    if(_asn1f_text_add(&out, &olen, " ", 1)
                       || _asn1f_text_add(&out, &olen, s, strlen(s))
                       || _asn1f_text_add(&out, &olen, " ", 1))
                        break;
                    changed = 1;
                    i = j;
                    continue;
                }
            }
        } else {
            j = i + 1;
        }
        if(_asn1f_text_add(&out, &olen, t + i, j - i)) break;
        i = j;
    }
    if(changed && i >= len) return out;
    free(out);
    return NULL;
}

/* Whether the word is one of the literals of the defined syntax */
static int
_asn1f_syntax_has(const asn1p_wsyntx_t *syntax, const char *word) {
    const asn1p_wsyntx_chunk_t *c;
    if(!syntax) return 0;
    TQ_FOR(c, &(syntax->chunks), next) {
        if(c->type == WC_LITERAL && !strcmp(c->content.token, word)) return 1;
        if(c->type == WC_OPTIONALGROUP
           && _asn1f_syntax_has(c->content.syntax, word))
            return 1;
    }
    return 0;
}

/* The same for the class of a parameterized object set (X.681 10) */
static int
_asn1f_class_literal(arg_t *arg, asn1p_module_t *mod,
                     const asn1p_expr_t *pset, const char *word) {
    const asn1p_ref_t *ref = pset->reference;
    for(int hops = 0; ref && hops < 8; hops++) {
        const asn1p_expr_t *cls = _asn1f_quiet_lookup(arg, mod,
            ref->components[ref->comp_count - 1].name, 0);
        if(!cls) return 0;
        if(cls->with_syntax)
            return _asn1f_syntax_has(cls->with_syntax, word);
        if(cls->module) mod = cls->module;
        ref = cls->reference;
    }
    return 0;
}

/* Whether some NamedNumberList or Enumeration under (e) has (name) */
static int
_asn1f_declared_identifier(const asn1p_expr_t *e, const char *name) {
    const asn1p_expr_t *m;
    TQ_FOR(m, &(e->members), next) {
        if(m->expr_type == A1TC_UNIVERVAL && m->Identifier
           && !strcmp(m->Identifier, name)
           && (e->expr_type == ASN_BASIC_INTEGER
               || e->expr_type == ASN_BASIC_ENUMERATED))
            return 1;
        if(_asn1f_declared_identifier(m, name)) return 1;
    }
    return 0;
}

/*
 * A value name given as actual parameter which is also an identifier of some
 * type: at a place of that type the plain name would be read as the
 * identifier (X.680 19.12, 20.11), while the actual keeps the meaning it has
 * where it was written (X.683 9.8).  It takes the place of the dummy as
 * "M.name", which leaves the plain names of the body their own.  NULL where
 * there is nothing to tell apart.
 */
static char *
_asn1f_tell_actual(arg_t *arg, const char *actual) {
    const asn1p_expr_t *v, *e;
    asn1p_module_t *m;
    const char *p = actual;
    char *name, *out = NULL;
    size_t n = 0, olen = 0;
    int found = 0;

    while(isspace((unsigned char)*p)) p++;
    while(_asn1f_isident((unsigned char)p[n])) n++;
    if(!n || !islower((unsigned char)*p)) return NULL;
    for(size_t i = n; p[i]; i++)
        if(!isspace((unsigned char)p[i])) return NULL;
    name = strndup(p, n);
    assert(name);
    TQ_FOR(m, &(arg->asn->modules), mod_next) {
        TQ_FOR(e, &(m->members), next)
            if((found = _asn1f_declared_identifier(e, name))) break;
        if(found) break;
    }
    v = found ? _asn1f_quiet_lookup(arg, arg->mod, name, 0) : NULL;
    free(name);
    /* an enumerator is no value reference: its name stays (X.680 20.8) */
    if(!v || v->meta_type != AMT_VALUE || v->expr_type == A1TC_UNIVERVAL
       || !v->module)
        return NULL;
    /* "M.name": an ExternalValueReference is no identifier.  The mark tells
     * it from one which the module wrote. */
    if(_asn1f_text_add(&out, &olen, ASN1F_ACTUAL_VALUE,
                       strlen(ASN1F_ACTUAL_VALUE))
       || _asn1f_text_add(&out, &olen, v->module->ModuleName,
                          strlen(v->module->ModuleName))
       || _asn1f_text_add(&out, &olen, ".", 1)
       || _asn1f_text_add(&out, &olen, p, n)) {
        free(out);
        return NULL;
    }
    return out;
}

/*
 * Where the text of a parameterized object set writes its objects, a word of
 * the class syntax is a literal at its place and nowhere else (X.681 10.12,
 * 11.6): the same word as a setting is a reference.  "where" is filled with
 * LW_LITERAL and LW_SETTING for the objects which follow the syntax; it stays
 * 0 where this cannot be told.  A setting which is an identifier of the type
 * of its field is LW_IDENTIFIER.
 */
enum { LW_LITERAL = 1, LW_SETTING = 2, LW_IDENTIFIER = 3 };

static void _asn1f_find_literals(arg_t *arg, asn1p_expr_t *cls,
        const uint8_t *base, const uint8_t *buf, const uint8_t *bend,
        uint8_t *where, int depth);
static asn1p_expr_t *_asn1f_quiet_lookup(arg_t *arg, asn1p_module_t *mod,
        const char *name, int listed);

/* asn1f_template_identifiers(): where the names of dummies were kept */
static uint8_t *g_kept_dummies;
/* and which module of the body each name there needs, "Asn1cBodyType-M" */
static char **g_body_marks;
/* and the dummies which the type of a parameterized value may name */
static const asn1p_paramlist_t *g_value_dummies;

static int
_asn1f_is_dummy_name(const asn1p_paramlist_t *pl, const char *name) {
    for(int i = 0; pl && i < pl->params_count; i++)
        if(pl->params[i].argument && !strcmp(pl->params[i].argument, name))
            return 1;
    return 0;
}

/* Past white space and comments */
static const uint8_t *
_asn1f_skip_blank(const uint8_t *base, const uint8_t *p,
                  const uint8_t *bend) {
    for(;;) {
        p = _asn1f_skip_space(p, bend);
        if(bend - p < 2 || (p[0] != '-' && p[0] != '/')
           || (p[1] != '-' && p[1] != '*'))
            return p;
        size_t j = _asn1f_lex_end((const char *)base, bend - base, p - base);
        if(j == (size_t)(p - base)) return p;
        p = base + j;
    }
}

/* The end of the element of a list which starts at p: a "," or bend */
static const uint8_t *
_asn1f_item_end(const uint8_t *base, const uint8_t *p, const uint8_t *bend) {
    int depth = 0;
    while(p < bend) {
        size_t j = _asn1f_lex_end((const char *)base, bend - base, p - base);
        if(j != (size_t)(p - base)) {
            p = base + j;
            continue;
        }
        if(*p == '{' || *p == '(' || *p == '[') depth++;
        else if(*p == '}' || *p == ')' || *p == ']') depth--;
        else if(*p == ',' && !depth) break;
        p++;
    }
    return p;
}

/* The member, alternative or named item of t of that name */
static const asn1p_expr_t *
_asn1f_value_member(const asn1p_expr_t *t, const uint8_t *name, size_t len,
                    int depth) {
    const asn1p_expr_t *m, *found;
    TQ_FOR(m, &(t->members), next) {
        if(m->Identifier) {
            if(strlen(m->Identifier) == len
               && !memcmp(m->Identifier, name, len))
                return m;
        } else if(depth < 8 && TQ_FIRST(&m->members)) {
            /* an extension addition group */
            found = _asn1f_value_member(m, name, len, depth + 1);
            if(found) return found;
        }
    }
    return NULL;
}

/*
 * Follow the value notation at buf along its type, written in mod, and mark
 * the words which are identifiers there: of a component or an alternative,
 * a named number, a named bit or an enumerator (X.680 19.12, 20.11, 22.9).
 * None of them is the dummy reference of the same spelling (X.683 8.4).
 */
static void
_asn1f_value_identifiers(arg_t *arg, asn1p_module_t *mod,
                         const asn1p_expr_t *type, const uint8_t *base,
                         const uint8_t *buf, const uint8_t *bend,
                         uint8_t *where, int depth) {
    const uint8_t *p, *e, *w;

    for(int hops = 0; type && type->expr_type == A1TC_REFERENCE; hops++) {
        const asn1p_ref_t *ref = type->reference;
        if(hops >= 8 || !ref || ref->comp_count > 2
           || ref->components[ref->comp_count - 1].name[0] == '&'
           || _asn1f_is_dummy_name(g_value_dummies, ref->components[0].name))
            return;     /* not known here: nothing is kept */
        if(type->module) mod = type->module;
        type = _asn1f_quiet_lookup(arg, mod,
            ref->components[ref->comp_count - 1].name, 0);
    }
    if(!type || depth > 16) return;
    if(type->module) mod = type->module;
    buf = _asn1f_skip_blank(base, buf, bend);
    while(bend > buf && isspace(bend[-1])) bend--;
    if(buf >= bend) return;
    for(w = buf; w < bend && _asn1f_isident(*w); w++) ;

    if(*buf != '{') {
        if(type->expr_type == ASN_CONSTR_CHOICE) {
            const asn1p_expr_t *m =
                _asn1f_value_member(type, buf, w - buf, 0);
            p = _asn1f_skip_blank(base, w, bend);
            if(m && p < bend && *p == ':') {
                memset(where + (buf - base), LW_IDENTIFIER, w - buf);
                _asn1f_value_identifiers(arg, mod, m, base, p + 1, bend,
                                         where, depth + 1);
            }
        } else if(w == bend
                  && (type->expr_type == ASN_BASIC_INTEGER
                      || type->expr_type == ASN_BASIC_ENUMERATED)
                  && _asn1f_value_member(type, buf, w - buf, 0)) {
            memset(where + (buf - base), LW_IDENTIFIER, w - buf);
        }
        return;
    }
    if(bend[-1] != '}') return;
    for(p = buf + 1, bend--; p < bend; p = e + 1) {
        e = _asn1f_item_end(base, p, bend);
        p = _asn1f_skip_blank(base, p, e);
        for(w = p; w < e && _asn1f_isident(*w); w++) ;
        switch(type->expr_type) {
        case ASN_CONSTR_SEQUENCE:
        case ASN_CONSTR_SET: {
            const asn1p_expr_t *m = _asn1f_value_member(type, p, w - p, 0);
            if(!m) break;
            memset(where + (p - base), LW_IDENTIFIER, w - p);
            _asn1f_value_identifiers(arg, mod, m, base, w, e, where,
                                     depth + 1);
            break;
        }
        case ASN_CONSTR_SEQUENCE_OF:
        case ASN_CONSTR_SET_OF: {
            const asn1p_expr_t *m = TQ_FIRST(&type->members);
            if(!m) break;
            if(m->Identifier && strlen(m->Identifier) == (size_t)(w - p)
               && !memcmp(m->Identifier, p, w - p)
               && _asn1f_skip_blank(base, w, e) < e) {
                memset(where + (p - base), LW_IDENTIFIER, w - p);
                p = w;
            }
            _asn1f_value_identifiers(arg, mod, m, base, p, e, where,
                                     depth + 1);
            break;
        }
        case ASN_BASIC_BIT_STRING:
            if(_asn1f_value_member(type, p, w - p, 0))
                memset(where + (p - base), LW_IDENTIFIER, w - p);
            break;
        default:
            break;
        }
    }
}

/* The class that the reference of a class, written in mod, leads to */
static asn1p_expr_t *
_asn1f_syntax_class(arg_t *arg, asn1p_module_t *mod, const asn1p_ref_t *ref) {
    for(int hops = 0; ref && hops < 8; hops++) {
        asn1p_expr_t *cls = _asn1f_quiet_lookup(arg, mod,
            ref->components[ref->comp_count - 1].name, 0);
        if(!cls) return NULL;
        if(cls->with_syntax) return cls;
        if(cls->module) mod = cls->module;
        ref = cls->reference;
    }
    return NULL;
}

/* The class of an object or object set field, NULL for another field */
static asn1p_expr_t *
_asn1f_field_syntax_class(arg_t *arg, asn1p_expr_t *cls, const char *name) {
    asn1p_expr_t *f;
    const asn1p_ref_t *ref = NULL;
    TQ_FOR(f, &(cls->members), next) {
        if(f->Identifier && !strcmp(f->Identifier, name)) break;
    }
    if(!f) return NULL;
    if(f->expr_type == A1TC_CLASSFIELD_OFS
       || f->expr_type == A1TC_CLASSFIELD_OSFS)
        ref = f->reference;
    else if(TQ_FIRST(&f->members))
        ref = TQ_FIRST(&f->members)->reference;
    return _asn1f_syntax_class(arg, f->module ? f->module : cls->module, ref);
}

/*
 * Whether the word, the whole setting of the field, is a named number, a
 * named bit or an enumerator of the type of that field: it is that identifier
 * and not the parameter of the same name (X.680 19.12, 20.11; X.683 8.4).
 */
static int
_asn1f_field_names(arg_t *arg, const asn1p_expr_t *cls, const char *field,
                   size_t flen, const uint8_t *word, size_t len) {
    const asn1p_expr_t *f;
    char name[128];
    size_t i;

    if(!len || len >= sizeof(name) || !islower(word[0])) return 0;
    for(i = 0; i < len; i++)
        if(!_asn1f_isident(word[i])) return 0;
    TQ_FOR(f, &(cls->members), next) {
        if(f->Identifier && strlen(f->Identifier) == flen
           && !memcmp(f->Identifier, field, flen)) break;
    }
    if(!f || f->expr_type != A1TC_CLASSFIELD_FTVFS) return 0;
    memcpy(name, word, len);
    name[len] = '\0';
    return _asn1f_governor_has_name(arg, f, name);
}

/*
 * The same for "{ &en n }", the default syntax: whether the word at i of the
 * body of pset follows the name of such a field.
 */
static int
_asn1f_default_syntax_identifier(arg_t *arg, asn1p_module_t *mod,
                                 const asn1p_expr_t *pset, const char *text,
                                 size_t i, size_t len) {
    const asn1p_ref_t *ref = pset->reference;
    asn1p_expr_t *cls = NULL;
    size_t s, e;

    for(e = i; e && isspace((unsigned char)text[e - 1]); e--) ;
    for(s = e; s && _asn1f_isident((unsigned char)text[s - 1]); s--) ;
    if(s == e || !s || text[s - 1] != '&') return 0;
    for(int hops = 0; ref && hops < 8; hops++) {
        cls = _asn1f_quiet_lookup(arg, mod,
            ref->components[ref->comp_count - 1].name, 0);
        if(!cls || cls->expr_type == A1TC_CLASSDEF) break;
        if(cls->module) mod = cls->module;
        ref = cls->reference;
    }
    return cls && cls->expr_type == A1TC_CLASSDEF
        && _asn1f_field_names(arg, cls, text + s - 1, e - s + 1,
                              (const uint8_t *)text + i, len);
}

/* The value of a fixed type value field of cls */
static void
_asn1f_field_value_identifiers(arg_t *arg, const asn1p_expr_t *cls,
                               const char *field, size_t flen,
                               const uint8_t *base, const uint8_t *buf,
                               const uint8_t *bend, uint8_t *where) {
    const asn1p_expr_t *f;

    TQ_FOR(f, &(cls->members), next) {
        if(f->Identifier && strlen(f->Identifier) == flen
           && !memcmp(f->Identifier, field, flen)) break;
    }
    if(!f || f->expr_type != A1TC_CLASSFIELD_FTVFS) return;
    _asn1f_value_identifiers(arg, f->module ? f->module : cls->module,
        TQ_FIRST(&f->members), base, buf, bend, where, 0);
}

/*
 * Follow one object along the syntax, as _asn1f_parse_class_object_data()
 * does.  The end of what was read; NULL where the text does not follow.
 */
static const uint8_t *
_asn1f_walk_object(arg_t *arg, asn1p_expr_t *cls, asn1p_wsyntx_t *syntax,
                   const uint8_t *base, const uint8_t *buf,
                   const uint8_t *bend, uint8_t *where, int optional,
                   int depth) {
    asn1p_wsyntx_chunk_t *chunk;

    TQ_FOR(chunk, (&syntax->chunks), next) {
        switch(chunk->type) {
        case WC_LITERAL: {
            const size_t n = strlen(chunk->content.token);
            buf = _asn1f_skip_space(buf, bend);
            if((size_t)(bend - buf) < n
               || memcmp(buf, chunk->content.token, n)
               || (_asn1f_isident((unsigned char)chunk->content.token[n - 1])
                   && (size_t)(bend - buf) > n && _asn1f_isident(buf[n])))
                return NULL;
            memset(where + (buf - base), LW_LITERAL, n);
            buf += n;
            break;
        }
        case WC_WHITESPACE:
            break;
        case WC_FIELD: {
            const uint8_t *p;
            asn1p_expr_t *inner;
            int passed = 0;
            buf = _asn1f_skip_space(buf, bend);
            if(buf >= bend) return NULL;
            if(_asn1f_field_follows(cls->with_syntax, chunk, &passed) == 1) {
                p = _asn1f_at_literal(cls->with_syntax, buf, bend)
                    ? buf : _asn1f_setting_end(arg, buf, bend);
            } else {
                asn1p_wsyntx_chunk_t *next =
                    asn1f_next_literal_chunk(cls->with_syntax, syntax, chunk, buf, bend);
                p = next ? _asn1f_find_literal(buf, bend, next->content.token)
                         : bend;
                if(p == buf && _asn1f_setting_due(syntax, chunk)) {
                    const uint8_t *after = _asn1f_setting_end(arg, buf, bend);
                    next = asn1f_next_literal_chunk(cls->with_syntax, syntax, chunk, after,
                                                    bend);
                    p = next ? _asn1f_find_literal(after, bend,
                                                   next->content.token) : NULL;
                    if(!p) p = bend;
                }
            }
            if(!p || p == buf) return NULL;
            inner = _asn1f_field_syntax_class(arg, cls, chunk->content.token);
            if(inner && *buf == '{') {
                _asn1f_find_literals(arg, inner, base, buf, p, where,
                                     depth + 1);
            } else if(!inner) {
                const uint8_t *e = p;
                while(e > buf && isspace(e[-1])) e--;
                if(_asn1f_field_names(arg, cls, chunk->content.token,
                        strlen(chunk->content.token), buf, e - buf))
                    memset(where + (buf - base), LW_IDENTIFIER, e - buf);
                else
                    _asn1f_field_value_identifiers(arg, cls,
                        chunk->content.token, strlen(chunk->content.token),
                        base, buf, e, where);
            }
            buf = p;
            break;
        }
        case WC_OPTIONALGROUP: {
            const uint8_t *np = _asn1f_walk_object(arg, cls,
                chunk->content.syntax, base, buf, bend, where, 1, depth);
            if(np) buf = np;
            else if(!optional) buf = _asn1f_skip_space(buf, bend);
            break;
        }
        }
    }
    return buf;
}

/* The braced groups of the text: each one which is an object of cls */
static void
_asn1f_find_literals(arg_t *arg, asn1p_expr_t *cls, const uint8_t *base,
                     const uint8_t *buf, const uint8_t *bend,
                     uint8_t *where, int depth) {
    const uint8_t *p;

    if(depth > 16) return;
    for(p = buf; p < bend; p++) {
        const size_t i = p - base;
        const size_t j = _asn1f_lex_end((const char *)base, bend - base, i);
        const uint8_t *e, *in, *ie, *r;
        if(j != i) {    /* a comment or a string */
            p = base + j - 1;
            continue;
        }
        if(*p != '{') continue;
        e = _asn1f_skip_group(p, bend);
        if(e <= p + 1 || e[-1] != '}') return;
        in = p + 1;
        ie = e - 1;
        r = _asn1f_walk_object(arg, cls, cls->with_syntax, base, in, ie,
                               where, 0, depth);
        if(r && _asn1f_skip_space(r, ie) >= ie) {
            for(size_t k = in - base; k < (size_t)(ie - base); k++)
                if(!where[k]) where[k] = LW_SETTING;
        } else {
            memset(where + (in - base), 0, ie - in);
            _asn1f_find_literals(arg, cls, base, in, ie, where, depth + 1);
        }
        p = e - 1;
    }
}

/* Where the literals are in a text for the objects of the class of pset */
static uint8_t *
_asn1f_literal_places(arg_t *arg, asn1p_module_t *mod,
                      const asn1p_expr_t *pset, const char *text,
                      size_t len) {
    uint8_t *where = calloc(1, len + 1);
    asn1p_expr_t *cls = _asn1f_syntax_class(arg, mod, pset->reference);
    if(where && cls)
        _asn1f_find_literals(arg, cls, (const uint8_t *)text,
            (const uint8_t *)text, (const uint8_t *)text + len, where, 0);
    return where;
}

/* Whether the word at i of such a text is a literal of the class syntax */
static int
_asn1f_is_literal_at(arg_t *arg, asn1p_module_t *mod,
                     const asn1p_expr_t *pset, const uint8_t *where, size_t i,
                     const char *word) {
    if(where && where[i]) return where[i] == LW_LITERAL;
    return _asn1f_class_literal(arg, mod, pset, word);
}

/*
 * A name of the body which its module neither defines nor imports is taken
 * from the module which uses the set, which X.680 14.4 does not allow.
 * asn1f_check_body_names() refuses it, but cannot when the same word is an
 * identifier somewhere. Here, where the instance is made, it is told unless
 * it is an identifier of the type which governs it.
 */
static void
_asn1f_tell_taken(arg_t *arg, asn1p_expr_t *pset, asn1p_module_t *pmod,
                  asn1p_module_t *there, const uint8_t *places,
                  const char *body, size_t blen, size_t i, size_t j,
                  size_t dpos, const char *name) {
    static const asn1p_expr_t *told;
    static char told_name[128];
    const asn1p_expr_t *v;
    size_t c = _asn1f_space_end(body, blen, j);
    size_t open = i;

    if(places && places[i]) {
        if(places[i] != LW_SETTING) return;
    }
    /* a component, an alternative or a named number is followed by
     * its type, value or number */
    if(c < blen && !strchr("|},^).<", body[c])
       && !isupper((unsigned char)body[c]))
        return;
    /* defined in pmod or imported into it, exported or not */
    if(asn1f_lookup_in_module(pmod, name)
       || _asn1f_quiet_lookup(arg, pmod, name, 1))
        return;
    v = _asn1f_quiet_lookup(arg, there, name, 0);
    if(!v || v->expr_type == A1TC_UNIVERVAL) return;
    if(_asn1f_declares(body, blen, body + i, j - i, 0)) return;
    /* "Type (name)" and "Type DEFAULT name" */
    while(open && (isspace((unsigned char)body[open - 1])
                   || body[open - 1] == '.'
                   || isdigit((unsigned char)body[open - 1]))) open--;
    if(dpos != i
       && _asn1f_type_declares(arg, pmod, body, dpos, body + i, j - i))
        return;
    if(open && body[open - 1] == '('
       && _asn1f_type_declares(arg, pmod, body, open - 1, body + i, j - i))
        return;
    if(told == pset && !strcmp(told_name, name)) return;
    told = pset;
    snprintf(told_name, sizeof(told_name), "%s", name);
    WARNING("\"%s\" in the parameterized definition \"%s\" of module "
            "\"%s\" is neither defined in that module nor imported into it: "
            "it is taken from module \"%s\", which uses the definition "
            "(X.680 14.4)", name, pset->Identifier, pmod->ModuleName,
            v->module->ModuleName);
}

/* Replace the identifiers of the parameters in the body. */
static char *
_asn1f_pset_instance_text(arg_t *arg, asn1p_expr_t *pset,
                          asn1p_module_t *pmod, char **actual,
                          const char *body, size_t blen, int qualify) {
    char *out = NULL;
    size_t olen = 0;
    size_t i = 0;
    size_t dend = 0;    /* the end of the DEFAULT value being copied */
    size_t dpos = 0;    /* where that DEFAULT is */
    int idlist[PB_MAX]; /* the braces list identifiers */
    /* the open braces, with the parentheses open in each */
    int kind[PB_MAX], parens[PB_MAX], actuals[PB_MAX];
    int depth = 0, deeper = 0;  /* deeper: braces beyond PB_MAX */
    int args = 0;       /* the open braces of actual parameters */
    /* and those of parameterized references which are not object sets */
    int targs[PB_MAX], targ = 0;
    size_t tws[PB_MAX], twe[PB_MAX];    /* and their names */
    int lastc = 0;      /* the token before: a character, 'w' for a word */
    size_t ws = 0, we = 0;     /* the last word */
    int named = 0;      /* "identifier (" was the last */
    /* the module whose names the settings are read in (X.683 9.8) */
    asn1p_module_t *there_mod =
        arg->expr && arg->expr->module ? arg->expr->module : arg->mod;
    uint8_t *places = _asn1f_literal_places(arg, pmod, pset, body, blen);
    kind[0] = PB_SET;
    parens[0] = actuals[0] = targs[0] = idlist[0] = 0;
    tws[0] = twe[0] = 0;
    while(i < blen) {
        /* a comment or a string: no name is in it */
        const size_t lex = _asn1f_lex_end(body, blen, i);
        if(lex != i) {
            if(body[i] == '"' || body[i] == '\'') lastc = (unsigned char)body[i];
            out = realloc(out, olen + (lex - i) + 1);
            memcpy(out + olen, body + i, lex - i);
            olen += lex - i;
            i = lex;
        } else if(isalpha((unsigned char)body[i]) && (!i || !_asn1f_isident((unsigned char)body[i - 1])) && (!i || (body[i - 1] != '&' && !_asn1f_after_dot(body, i)))) {
            size_t j = i;
            /* a name here is a value that a setting or an actual writes */
            int setting = depth && kind[depth] != PB_TYPE && !parens[depth];
            int k, hit = -1;
            int identifier = places && places[i] == LW_IDENTIFIER;
            while(j < blen && _asn1f_isident((unsigned char)body[j])) j++;
            if(j - i == 7 && !memcmp(body + i, "DEFAULT", 7)) {
                dend = _asn1f_default_value_end(body, blen, j);
                dpos = i;
            }
            for(k = 0; k < pset->lhs_params->params_count; k++) {
                const char *a = pset->lhs_params->params[k].argument;
                if(strlen(a) == j - i && strncmp(a, body + i, j - i) == 0)
                    hit = k;
            }
            /* a literal of the class syntax is no reference */
            if(places && places[i] == LW_LITERAL) hit = -1;
            /* nor is an identifier of the type of the field */
            if(!identifier && islower((unsigned char)body[i]))
                identifier = _asn1f_default_syntax_identifier(arg, pmod,
                    pset, body, i, j - i);
            if(identifier) hit = -1;
            const int is_dummy_name = hit >= 0 || identifier;
            /*
             * An identifier with the spelling of a parameter is not the
             * reference: the parameter does not hide it (X.683 8.4 NOTE).
             * It names a member, an alternative, a named number or bit or
             * an enumerator, where one is declared or used.
             */
            if(hit >= 0 && islower((unsigned char)body[i])) {
                const size_t c = _asn1f_space_end(body, blen, j);
                const int after = c < blen ? body[c] : 0;
                const int item = depth && !parens[depth]
                    && (lastc == '{' || lastc == ',' || lastc == '[');
                size_t open = i;
                while(open && (isspace((unsigned char)body[open - 1])
                               || body[open - 1] == '.')) open--;
                if(!(lastc == '[' && after == ']')	/* "[k]" */
                   && (after == '('
                   || (after == ':' && (c + 1 >= blen || body[c + 1] != ':'))
                   || (item && idlist[depth])
                   /* "{ name value }" of a member the body declares */
                   || (item && kind[depth] == PB_VALUE && after != ','
                       && after != '}' && after != '|'
                       && _asn1f_declares(body, blen, body + i, j - i, 1))
                   || (i < dend && _asn1f_type_declares(arg, pmod, body,
                            dpos, body + i, j - i))
                   || (open && body[open - 1] == '('
                       && _asn1f_type_declares(arg, pmod, body, open - 1,
                            body + i, j - i))))
                    hit = -1;
            }
            if(g_kept_dummies && is_dummy_name && hit < 0)
                memset(g_kept_dummies + i, 1, j - i);
            if(hit >= 0 && !actual[hit]) {
                /* a parameter that stays a name (its table is the actual) */
                out = realloc(out, olen + (j - i) + 1);
                memcpy(out + olen, body + i, j - i);
                olen += j - i;
            } else if(hit >= 0 && _asn1f_pset_param_raw(arg, pmod,
                                      &pset->lhs_params->params[hit])) {
                /* a value or a type: the text of the actual takes its place */
                /*
                 * An instance made to be evaluated is read in the module of
                 * the body: the names of the actual keep theirs (9.8).  The
                 * one made in the module of the use (qualify) has them.
                 */
                const struct pset_place pl = { pmod, body, blen, i, dend,
                    dpos, tws[depth], twe[depth] };
                char *numbered = pset->lhs_params->params[hit].governor_expr
                        || pset->lhs_params->params[hit].governor
                    ? _asn1f_number_actual(arg, arg->mod, &pl,
                        &pset->lhs_params->params[hit], actual[hit])
                    : NULL;
                const char *written = numbered ? numbered : actual[hit];
                char *told = numbered ? NULL
                    : _asn1f_tell_actual(arg, written);
                char *marked_actual = !qualify && !told
                    ? _asn1f_mark_actual(arg, arg->mod, pmod, there_mod,
                                         written)
                    : NULL;
                const char *at = told ? told
                                 : marked_actual ? marked_actual : written;
                size_t al = strlen(at);
                out = realloc(out, olen + al + 4);
                out[olen++] = ' ';
                memcpy(out + olen, at, al);
                olen += al;
                out[olen++] = ' ';
                free(marked_actual);
                free(told);
                free(numbered);
            } else if(hit >= 0
                      && _asn1f_pset_param_object(&pset->lhs_params
                          ->params[hit])) {
                /*
                 * An object (X.683 9.5 Object), a name, "p{a}" or
                 * braces, takes the place of the reference as it is.
                 * A field is not taken of braces: they get a name.
                 */
                const struct asn1p_param_s *pm =
                    &pset->lhs_params->params[hit];
                const size_t c = _asn1f_space_end(body, blen, j);
                const char *at = actual[hit];
                char *name = NULL;
                size_t al;
                while(isspace((unsigned char)*at)) at++;
                if(*at == '{' && c + 1 < blen && body[c] == '.'
                   && body[c + 1] != '.' && pm->governor)
                    name = asn1f_name_braced_object(arg, pm->governor, pmod,
                        at);
                at = actual[hit];
                al = strlen(at);
                if(name) {
                    /* read in arg->mod, where the braces are written */
                    al = strlen(name);
                    if(!qualify && pmod != there_mod) {
                        at = NULL;
                        al += strlen(ASN1F_BODY_VALUE)
                            + strlen(arg->mod->ModuleName) + 1;
                    } else {
                        at = name;
                    }
                }
                out = realloc(out, olen + al + 4);
                out[olen++] = ' ';
                if(at)
                    memcpy(out + olen, at, al);
                else
                    snprintf(out + olen, al + 1, "%s%s.%s", ASN1F_BODY_VALUE,
                        arg->mod->ModuleName, name);
                olen += al;
                out[olen++] = ' ';
                free(name);
            } else if(hit >= 0) {
                /*
                 * The actual of an object set parameter is the set with its
                 * braces (X.683 9.5 ObjectSet, X.681 12.3): "{ S0 | S1 }"
                 * takes the place of the element as "( S0 | S1 )".
                 */
                const int vs = _asn1f_pset_param_valueset(arg, pmod,
                    &pset->lhs_params->params[hit]);
                const struct pset_place pl = { pmod, body, blen, i, dend,
                    dpos, tws[depth], twe[depth] };
                char *numbered = vs
                    ? _asn1f_number_actual(arg, arg->mod, &pl,
                        &pset->lhs_params->params[hit], actual[hit])
                    : NULL;
                const char *written = numbered ? numbered : actual[hit];
                char *marked_actual = vs && !qualify
                    ? _asn1f_mark_actual(arg, arg->mod, pmod, there_mod,
                                         written)
                    : NULL;
                const char *at = marked_actual ? marked_actual : written;
                size_t al = strlen(at);
                int dd = 0;
                /* a value set passed on whole stays one, in its braces */
                const size_t c = _asn1f_space_end(body, blen, j);
                const int passed = vs && depth && actuals[depth]
                    && !parens[depth] && (lastc == '{' || lastc == ',')
                    && c < blen && (body[c] == ',' || body[c] == '}');
                while(al && isspace((unsigned char)*at)) { at++; al--; }
                while(al && isspace((unsigned char)at[al - 1])) al--;
                if(al >= 2 && at[0] == '{' && at[al - 1] == '}') {
                    size_t q;
                    for(q = 0; q < al; q++) {
                        if(at[q] == '{') dd++;
                        else if(at[q] == '}' && --dd == 0) break;
                    }
                    if(q == al - 1) { at++; al -= 2; }
                }
                out = realloc(out, olen + al + 8);
                memcpy(out + olen, passed ? " { " : " ( ", 3);
                memcpy(out + olen + 3, at, al);
                memcpy(out + olen + 3 + al, passed ? " } " : " ) ", 3);
                olen += al + 6;
                free(marked_actual);
                free(numbered);
            } else {
                /*
                 * A name of the body means what it means in the module of
                 * the parameterized set: write it with that module when it
                 * is used from another one.
                 */
                const char *qual = NULL;
                char tok[128];
                /*
                 * An instance evaluated as part of the set which uses it
                 * reads the types of its objects in the module of that set:
                 * a type name of the body which means something else there,
                 * or nothing, is marked with its module (X.683 9.8).  The
                 * module need not export it.
                 */
                char typed[256];
                if(!qualify && pmod != there_mod
                   && isupper((unsigned char)body[i]) && j - i < sizeof(tok)) {
                    const asn1p_expr_t *here, *there;
                    memcpy(tok, body + i, j - i);
                    tok[j - i] = '\0';
                    here = _asn1f_quiet_lookup(arg, pmod, tok, 0);
                    there = _asn1f_quiet_lookup(arg, there_mod, tok, 0);
                    if(here && here != there && here->module
                       && (here->meta_type == AMT_TYPE
                           || here->meta_type == AMT_TYPEREF
                           || here->meta_type == AMT_VALUESET)
                       && !_asn1f_is_pset(here)
                       && !_asn1f_is_literal_at(arg, pmod, pset, places, i,
                                               tok)
                       && (size_t)snprintf(typed, sizeof(typed), "%s%s",
                              ASN1F_BODY_TYPE, here->module->ModuleName)
                              < sizeof(typed))
                        qual = typed;
                }
                if(qualify && pmod != arg->mod && isupper((unsigned char)body[i])
                   && !(places && places[i] == LW_LITERAL)
                   && j - i < sizeof(tok)) {
                    memcpy(tok, body + i, j - i);
                    tok[j - i] = '\0';
                    if(_asn1f_find_pset(arg, pmod, tok, strlen(tok), NULL)) {
                        qual = NULL; /* expanded in the module of pset */
                    } else if(asn1f_lookup_in_module(pmod, tok)) {
                        qual = pmod->ModuleName;
                    } else {
                        asn1p_module_t *im =
                            asn1f_lookup_in_imports(arg, pmod, tok);
                        if(im) qual = im->ModuleName;
                    }
                    /*
                     * "M.T" is not found where M does not export T: the
                     * name of a type is marked with the module then.
                     */
                    if(qual) {
                        const asn1p_expr_t *t =
                            _asn1f_quiet_lookup(arg, pmod, tok, 0);
                        if(t && t->module
                           && (t->meta_type == AMT_TYPE
                               || t->meta_type == AMT_TYPEREF)
                           && !strcmp(t->module->ModuleName, qual)
                           && !_asn1f_quiet_exports(t->module, tok)
                           && (size_t)snprintf(typed, sizeof(typed), "%s%s",
                                  ASN1F_BODY_TYPE, qual) < sizeof(typed))
                            qual = typed;
                    }
                }
                /*
                 * So does the name of a value written as a DEFAULT. It is
                 * marked with the module only where the using module has
                 * another value of that name: else it is found as written.
                 * "name : Value" is a CHOICE value, not a value reference.
                 * Inside "{ ... }" the name may be an identifier of the
                 * type: asn1f_resolve_body_values() tells.
                 */
                char marked[256];
                /*
                 * A value name in a setting of a value field or in an actual
                 * parameter of a nested set is marked in the same way.  The
                 * value of a named number or named bit, and the number of a
                 * NameAndNumberForm (X.680 32.3), is always a reference
                 * (X.680 19.4, 22.3), and so is a name in a constraint of an
                 * actual parameter.
                 */
                if(islower((unsigned char)body[i]) && !identifier) {
                    int number = named && lastc == '(';
                    /* the upper bound of a range in an actual parameter */
                    int upper = args && i >= 2 && body[i - 1] == '.';
                    int place = i < dend || setting || (number && depth)
                        || upper;
                    /*
                     * A constraint of an instance made in the module of the
                     * use, or of an actual parameter of a nested set, and an
                     * actual parameter of another parameterized reference.
                     */
                    size_t c = _asn1f_space_end(body, blen, j);
                    int other = !number
                        && (targ || (parens[depth]
                                     && (args || (qualify && pmod != arg->mod)
                                         /* of a parameterized object */
                                         || g_body_marks || g_foreign_object)))
                        && !(c < blen && body[c] == '(')
                        && !_asn1f_named_in(body, blen, body + i, j - i)
                        && !_asn1f_declares(body, blen, body + i, j - i, 0);
                    if((place || other)
                       && (c >= blen || (body[c] != ':'
                           && (body[c] != '<'
                               || (c + 1 < blen && body[c + 1] == '.'))))) {
                        asn1p_module_t *here = _asn1f_body_value_of(arg, pmod,
                            there_mod, body + i, j - i,
                            (args || other) && i >= dend,
                            other || i >= dend);
                        if(here
                           && (size_t)snprintf(marked, sizeof(marked), "%s%s",
                                  ASN1F_BODY_VALUE,
                                  here->ModuleName) < sizeof(marked))
                            qual = marked;
                    }
                }
                /*
                 * A value which the module does not export, in a setting:
                 * it is not found from the using module without its mark.
                 */
                if(!qual && setting && pmod != there_mod
                   && islower((unsigned char)body[i]) && !identifier
                   && j - i < sizeof(tok)) {
                    memcpy(tok, body + i, j - i);
                    tok[j - i] = '\0';
                    if(asn1f_lookup_in_module(pmod, tok)
                       && !asn1f_lookup_in_module(there_mod, tok)
                       && !_asn1f_quiet_exports(pmod, tok)
                       && !_asn1f_is_literal_at(arg, pmod, pset, places, i,
                                                tok)
                       && (size_t)snprintf(marked, sizeof(marked), "%s%s",
                              ASN1F_BODY_VALUE, pmod->ModuleName)
                              < sizeof(marked))
                        qual = marked;
                }
                /*
                 * An information object which the body names is the one of
                 * its module, imported or not (X.680 13.19, 14.4): the using
                 * module may have another of that name, or none.
                 */
                if(!qual && pmod != there_mod && !identifier
                   && islower((unsigned char)body[i]) && !parens[depth]
                   && kind[depth] != PB_TYPE && kind[depth] != PB_VALUE
                   && j - i < sizeof(tok)) {
                    const size_t c = _asn1f_space_end(body, blen, j);
                    asn1p_expr_t *here;
                    memcpy(tok, body + i, j - i);
                    tok[j - i] = '\0';
                    here = _asn1f_quiet_lookup(arg, pmod, tok, 1);
                    /* "po{ actuals }" of a parameterized object too */
                    if(here && here->module
                       && (c >= blen || strchr("|},^)", body[c])
                           || (here->lhs_params && body[c] == '{'))
                       && _asn1f_quiet_object(arg, here)
                       && here != _asn1f_quiet_lookup(arg, there_mod, tok, 0)
                       && (size_t)snprintf(marked, sizeof(marked), "%s%s",
                              ASN1F_BODY_TYPE, here->module->ModuleName)
                              < sizeof(marked))
                        qual = marked;
                }
                if(!qual && pmod != there_mod && !identifier
                   && islower((unsigned char)body[i]) && j - i < sizeof(tok)) {
                    memcpy(tok, body + i, j - i);
                    tok[j - i] = '\0';
                    _asn1f_tell_taken(arg, pset, pmod, there_mod, places,
                        body, blen, i, j, i < dend ? dpos : i, tok);
                }
                if(qual && g_body_marks
                   && (!strncmp(qual, ASN1F_BODY_TYPE, strlen(ASN1F_BODY_TYPE))
                       || !strncmp(qual, ASN1F_BODY_VALUE,
                                   strlen(ASN1F_BODY_VALUE))))
                    g_body_marks[i] = strdup(qual);
                if(qual) {
                    size_t ql = strlen(qual);
                    out = realloc(out, olen + ql + 2 + (j - i) + 1);
                    /* "0.. Asn1cBodyValue-M.name" */
                    if(olen && out[olen - 1] == '.') out[olen++] = ' ';
                    memcpy(out + olen, qual, ql);
                    out[olen + ql] = '.';
                    olen += ql + 1;
                }
                out = realloc(out, olen + (j - i) + 1);
                memcpy(out + olen, body + i, j - i);
                olen += j - i;
            }
            lastc = 'w';
            ws = i;
            we = j;
            named = 0;
            i = j;
        } else {
            const int c = (unsigned char)body[i];
            if(_asn1f_isident(c)) {
                if(!i || we != i || !_asn1f_isident((unsigned char)body[i - 1]))
                    ws = i;
                we = i + 1;
                lastc = 'w';
            } else if(!isspace(c)) {
                if(c == '{' && depth + 1 < PB_MAX && !deeper) {
                    enum pset_brace b = _asn1f_pset_brace(arg, pmod, body,
                        blen, i, lastc, body + ws, we - ws,
                        depth ? kind[depth] : -1, parens[depth] != 0);
                    depth++;
                    kind[depth] = b;
                    parens[depth] = 0;
                    idlist[depth] = lastc == 'w'
                        && _asn1f_identifier_list(body + ws, we - ws);
                    /* the actual parameters of a nested set */
                    actuals[depth] = b == PB_SET && lastc == 'w';
                    args += actuals[depth];
                    targs[depth] = lastc == 'w'
                        && _asn1f_has_actuals(arg, pmod, body, ws, we);
                    targ += targs[depth];
                    tws[depth] = targs[depth] ? ws : tws[depth - 1];
                    twe[depth] = targs[depth] ? we : twe[depth - 1];
                } else if(c == '{') {
                    deeper++;
                } else if(c == '}' && deeper) {
                    deeper--;
                } else if(c == '}' && depth) {
                    args -= actuals[depth];
                    targ -= targs[depth];
                    depth--;
                } else if(c == '(') {
                    parens[depth]++;
                } else if(c == ')' && parens[depth]) {
                    parens[depth]--;
                }
                named = c == '(' && lastc == 'w' && we > ws
                    && islower((unsigned char)body[ws]);
                lastc = c;
            }
            out = realloc(out, olen + 2);
            out[olen++] = body[i++];
        }
        out[olen] = '\0';
    }
    free(places);
    if(!out) out = strdup("");
    out[olen] = '\0';
    return out;
}

/*
 * In the body of a parameterized object or value, the words which are
 * identifiers of the type at their place, or names declared there, are not
 * the dummy references of the same spelling (X.683 8.4).  A byte for each
 * byte of text, not zero in such a word; NULL on no memory.
 *
 * A reference of the body of an object means what it means in the module of
 * the parameterized object (X.680 13.18, X.683 9.8).  Where the module the
 * object is used in (there) reads a name otherwise, marks[] gets at its
 * place the mark of the module of the body, a malloc()ed string.
 */
uint8_t *
asn1f_template_identifiers(arg_t *arg, asn1p_expr_t *tmpl, const char *text,
                           size_t len, asn1p_module_t *there, char **marks) {
    arg_t tmp = *arg;
    const uint8_t *base = (const uint8_t *)text;
    const uint8_t *bend = base + len;
    const asn1p_ref_t *ref;
    asn1p_module_t *mod = tmpl->module;
    asn1p_expr_t *cls = NULL;
    uint8_t *where = calloc(1, len + 1);
    uint8_t *mask = calloc(1, len + 1);
    int i;

    if(!where || !mask || !tmpl->lhs_params || !mod) {
        free(where);
        free(mask);
        return NULL;
    }
    tmp.mod = there ? there : mod;
    tmp.expr = NULL;
    ref = tmpl->reference;
    if(ref && ref->comp_count == 1
       && _asn1f_is_dummy_name(tmpl->lhs_params, ref->components[0].name)) {
        free(where);    /* governed by a dummy: not known here */
        return mask;
    }
    for(int hops = 0; ref && hops < 8; hops++) {
        cls = _asn1f_quiet_lookup(&tmp, mod,
            ref->components[ref->comp_count - 1].name, 0);
        if(!cls || cls->expr_type == A1TC_CLASSDEF) break;
        if(cls->module) mod = cls->module;
        ref = cls->reference;
    }

    if(cls && cls->expr_type == A1TC_CLASSDEF) {
        char **none = calloc(tmpl->lhs_params->params_count + 1,
                             sizeof(*none));
        if(none) {
            g_kept_dummies = mask;
            g_body_marks = there ? marks : NULL;
            free(_asn1f_pset_instance_text(&tmp, tmpl, tmpl->module, none,
                                           text, len, 0));
            g_kept_dummies = NULL;
            g_body_marks = NULL;
            free(none);
        }
        /* "{ &v { ... }, ... }", the default syntax */
        base = _asn1f_skip_blank(base, base, bend);
        if(!cls->with_syntax && base < bend && *base == '{'
           && bend[-1] == '}') {
            const uint8_t *p, *e, *w;
            for(p = base + 1; p < bend - 1; p = e + 1) {
                e = _asn1f_item_end((const uint8_t *)text, p, bend - 1);
                p = _asn1f_skip_blank((const uint8_t *)text, p, e);
                w = _asn1f_word_end(p, e);
                _asn1f_field_value_identifiers(&tmp, cls, (const char *)p,
                    w - p, (const uint8_t *)text, w, e, where);
            }
        }
    } else {
        /* a value: value notation of its type */
        g_value_dummies = tmpl->lhs_params;
        _asn1f_value_identifiers(&tmp, tmpl->module, tmpl, base, base, bend,
                                 where, 0);
        g_value_dummies = NULL;
    }
    /* a word of WITH SYNTAX is not a dummy of the same spelling, which
     * is one where a setting stands (X.681 10.6, X.683 8.4) */
    if(cls && cls->with_syntax)
        _asn1f_find_literals(&tmp, cls, (const uint8_t *)text,
            (const uint8_t *)text, (const uint8_t *)text + len, where, 0);
    for(i = 0; i < (int)len; i++)
        if(where[i] == LW_IDENTIFIER || where[i] == LW_LITERAL) mask[i] = 1;
    free(where);
    return mask;
}

/*
 * Whether the text writes a tag without IMPLICIT or EXPLICIT, and a list of
 * components or alternatives: what the TagDefault of its module decides
 * (X.680 13.3, 31.2.7).  Each is counted; strings and comments are skipped.
 */
void
asn1f_count_defaulted(const char *t, size_t len, int *tags, int *lists) {
    size_t i = 0, j;
    *tags = *lists = 0;
    while(i < len) {
        j = _asn1f_lex_end(t, len, i);
        if(j != i) { i = j; continue; }
        if(t[i] == '[' && i + 1 < len && t[i + 1] == '[') {
            i += 2;            /* a version bracket */
        } else if(t[i] == '[') {
            while(i < len && t[i] != ']') i++;
            j = _asn1f_space_end(t, len, i < len ? i + 1 : i);
            if(len - j < 8 || (strncmp(t + j, "IMPLICIT", 8)
                               && strncmp(t + j, "EXPLICIT", 8)))
                (*tags)++;
        } else if(isalpha((unsigned char)t[i])) {
            for(j = i; j < len && _asn1f_isident((unsigned char)t[j]); j++) ;
            if((j - i == 3 && !strncmp(t + i, "SET", 3))
               || (j - i == 6 && !strncmp(t + i, "CHOICE", 6))
               || (j - i == 8 && !strncmp(t + i, "SEQUENCE", 8))) {
                size_t k = _asn1f_space_end(t, len, j);
                if(k < len && t[k] == '{') (*lists)++;
            }
            i = j;
        } else {
            i++;
        }
    }
}

/* Whether text of module "a" reads otherwise with the defaults of "b" */
int
asn1f_defaults_differ(const asn1p_module_t *a, const asn1p_module_t *b,
                      int tags, int lists) {
    const int x = a->module_flags & MSF_MASK_TAGS;
    const int y = b->module_flags & MSF_MASK_TAGS;
    const int impl = MSF_IMPLICIT_TAGS | MSF_AUTOMATIC_TAGS;
    return (tags && !(x & impl) != !(y & impl))
           || (lists && !(x & MSF_AUTOMATIC_TAGS) != !(y & MSF_AUTOMATIC_TAGS));
}

/*
 * The body of a parameterized object set of module "pmod" which is read in
 * another module: each object written in it gets the ASN1F_DEFAULTS mark, so
 * that its types have the defaults of "pmod" (X.680 31.2.7, 13.3).  An actual
 * parameter keeps its own (asn1f_hide_actual()).  NULL if the body is to stay
 * as it is.
 */
static char *
_asn1f_mark_defaults(arg_t *arg, const asn1p_expr_t *pset,
                     asn1p_module_t *pmod,
                     const char *body, size_t blen) {
    int tags, lists;
    size_t i = 0, j, len = 0, ml;
    int depth = 0, place = 1;  /* an object may start here */
    char *out;

    if(!pmod || pmod == arg->mod) return NULL;
    asn1f_count_defaulted(body, blen, &tags, &lists);
    if(!asn1f_defaults_differ(pmod, arg->mod, tags, lists)) return NULL;
    ml = strlen(ASN1F_DEFAULTS_KEPT) + strlen(pmod->ModuleName) + 2;
    out = malloc(blen + (blen / 2 + 1) * ml + 1);
    assert(out);
    while(i < blen) {
        j = _asn1f_lex_end(body, blen, i);
        if(j == i) {
            const char c = body[i];
            j = i + 1;
            if(isalpha((unsigned char)c)) {
                while(j < blen && _asn1f_isident((unsigned char)body[j])) j++;
                place = (j - i == 5 && !strncmp(body + i, "UNION", 5))
                        || (j - i == 12 && !strncmp(body + i, "INTERSECTION", 12))
                        || (j - i == 6 && !strncmp(body + i, "EXCEPT", 6));
            } else if(c == '{') {
                if(!depth++ && place) {
                    len += sprintf(out + len, "{%s%s*/", ASN1F_DEFAULTS_KEPT,
                                   pmod->ModuleName);
                    i = j;
                    place = 0;
                    continue;
                }
                place = 0;
            } else if(c == '}') {
                depth--;
                place = 0;
            } else if(!isspace((unsigned char)c)) {
                place = (c == '|' || c == '(' || c == ',' || c == '^');
            }
        }
        memcpy(out + len, body + i, j - i);
        len += j - i;
        i = j;
    }
    out[len] = '\0';
    return out;
}

/*
 * What is before the name at "at" of a body: ASN1F_PLACE_* of the token
 * before it.  Comments and strings are no tokens here. "scan" is where the
 * last call on this body left off (zero at first): the names of a large set
 * are asked for in order, and the body is read once.
 */
int
asn1f_dummy_place(struct asn1f_place_scan *scan, const char *body,
                  size_t at) {
    char *lists = scan->lists;  /* per brace: of a SEQUENCE, SET or CHOICE */
    size_t i = scan->i, j, w = scan->w, wl = scan->wl;  /* the last word */
    char last = scan->last, before = scan->before; /* tokens: 'w': a word */
    int depth = scan->depth, place = 0;

    while(i < at) {
        j = _asn1f_lex_end(body, at + 1, i);
        if(j != i || isspace((unsigned char)body[i])) {
            if(j > at) return 0;        /* "at" is in a comment */
            i = j != i ? j : i + 1;
            continue;
        }
        before = last;
        last = body[i];
        j = i + 1;
        if(isalnum((unsigned char)last)) {
            while(j < at && _asn1f_isident((unsigned char)body[j])
                  && !(body[j] == '-' && body[j + 1] == '-'))
                j++;
            w = i;
            wl = j - i;
            last = 'w';
        } else if(last == '{') {
            if(depth < (int)sizeof(scan->lists))
                lists[depth] = before == 'w'
                    && ((wl == 3 && !memcmp(body + w, "SET", wl))
                        || (wl == 6 && !memcmp(body + w, "CHOICE", wl))
                        || (wl == 8 && !memcmp(body + w, "SEQUENCE", wl)));
            depth++;
        } else if(last == '}') {
            depth--;
        }
        i = j;
    }
    scan->i = i;
    scan->w = w;
    scan->wl = wl;
    scan->last = last;
    scan->before = before;
    scan->depth = depth;
    if(last == ']') place |= ASN1F_PLACE_TAG;
    if(last == '{' || last == ',') place |= ASN1F_PLACE_ACTUAL;
    if(last == 'w' && wl == 8 && !memcmp(body + w, "IMPLICIT", wl))
        place |= ASN1F_PLACE_IMPLICIT;
    if(last == 'w' && islower((unsigned char)body[w])) {
        place |= ASN1F_PLACE_NAME;
        /* "[[ 2: name Type": a group with a version number */
        if(before && strchr("{,[:", before) && depth > 0
           && depth <= (int)sizeof(scan->lists) && lists[depth - 1])
            place |= ASN1F_PLACE_COMPONENT;
    }
    return place;
}

/*
 * The dummy types of the body which a tag is put on: a written one is
 * explicit, and so is the automatic one of a component (X.680 31.2.7 c),
 * whatever the actual parameter is.  The actual takes the dummy's place in
 * this text, so it is told here.  free() the result.
 */
static char *
_asn1f_mark_dummies(arg_t *arg, const asn1p_expr_t *pset,
                    asn1p_module_t *pmod, char **actual,
                    asn1p_module_t *writer, const char *body, size_t blen) {
    const int n = pset->lhs_params->params_count;
    const int flags = pmod ? pmod->module_flags : 0;
    const int untagged = (flags | arg->mod->module_flags)
        & (MSF_IMPLICIT_TAGS | MSF_AUTOMATIC_TAGS);
    abuf *ab = abuf_new();
    size_t i = 0, j;
    struct asn1f_place_scan scan = {{0}, 0, 0, 0, 0, 0, 0};
    char *out;

    while(i < blen) {
        j = _asn1f_lex_end(body, blen, i);
        if(j == i) {
            j = i + 1;
            if(isalpha((unsigned char)body[i])) {
                while(j < blen && _asn1f_isident((unsigned char)body[j])) j++;
                for(int k = 0; k < n; k++) {
                    const struct asn1p_param_s *p =
                        &pset->lhs_params->params[k];
                    const size_t e = _asn1f_space_end(body, blen, j);
                    char *name;
                    if(p->governor || !actual || !actual[k]
                       || strlen(p->argument) != j - i
                       || strncmp(p->argument, body + i, j - i)
                       || (e < blen && body[e] == '.'))
                        continue;
                    const int place = asn1f_dummy_place(&scan, body, i);
                    const char *a = actual[k];
                    while(isspace((unsigned char)*a)) a++;
                    /*
                     * A tagged actual passed on to another definition may
                     * get a second tag there: keep it, with its writer.
                     */
                    if((place & ASN1F_PLACE_ACTUAL) && *a == '['
                       && (name = asn1f_hide_actual(arg, a, writer, pmod, 1))) {
                        abuf_str(ab, name);
                        free(name);
                        i = j;
                    } else if((place & ASN1F_PLACE_TAG) && untagged) {
                        abuf_str(ab, "EXPLICIT ");
                    } else if((flags & MSF_AUTOMATIC_TAGS)
                              && (place & ASN1F_PLACE_COMPONENT)) {
                        abuf_str(ab, ASN1F_DUMMY_TAG);
                        if(*a == '[' && (name = asn1f_hide_actual(arg, a,
                                writer, pmod, 1))) {
                            abuf_str(ab, name);
                            free(name);
                            i = j;
                        }
                    }
                    break;
                }
            }
        }
        abuf_add_bytes(ab, body + i, j - i);
        i = j;
    }
    out = strdup(ab->buffer ? ab->buffer : "");
    assert(out);
    abuf_free(ab);
    return out;
}

/* The body with each parameter replaced, the comments not in the way */
static char *
_asn1f_pset_instantiate(arg_t *arg, asn1p_expr_t *pset,
                        asn1p_module_t *pmod, char **actual,
                        asn1p_module_t *writer,
                        const char *body, size_t blen, int qualify) {
    const int n = pset->lhs_params->params_count;
    char **act = calloc(n + 1, sizeof(*act));
    char *marked = _asn1f_mark_defaults(arg, pset, pmod, body, blen);
    char *unglued = _asn1f_unglue_names(arg, pset, pmod,
                                        marked ? marked : body,
                                        marked ? strlen(marked) : blen);
    char *text = _asn1f_mark_dummies(arg, pset, pmod, actual, writer,
                                     unglued, strlen(unglued));
    char *out;
    assert(act);
    free(marked);
    free(unglued);
    for(int k = 0; k < n; k++)
        if(actual && actual[k])
            act[k] = _asn1f_unglue_names(arg, pset, pmod, actual[k],
                                        strlen(actual[k]));
    out = _asn1f_pset_instance_text(arg, pset, pmod, act, text, strlen(text),
                                    qualify);
    for(int k = 0; k < n; k++) free(act[k]);
    free(act);
    free(text);
    return out;
}

static char *
_asn1f_expand_text(arg_t *arg, asn1p_module_t *ctx, const char *in,
                   size_t len, int depth,
                   int line);

static char *
_asn1f_expand_psets(arg_t *arg, asn1p_module_t *ctx, const char *in,
                    size_t len, int depth,
                    int line) {
    char *text = _asn1f_unglue_names(arg, NULL, ctx, in, len);
    char *out = _asn1f_expand_text(arg, ctx, text, strlen(text), depth, line);
    free(text);
    return out;
}

static char *
_asn1f_expand_text(arg_t *arg, asn1p_module_t *ctx, const char *in,
                   size_t len, int depth,
                   int line) {
    char *out = NULL;
    size_t olen = 0, i = 0;

    if(depth > 8) {
        FATAL("A parameterized information object set at line %d is "
              "defined in terms of itself (X.683)", line);
        return NULL;
    }
    out = malloc(1);
    out[0] = '\0';
    while(i < len) {
        size_t start = i, j;
        asn1p_expr_t *pset = NULL;
        asn1p_module_t *pmod = NULL;
        j = _asn1f_lex_end(in, len, i);
        if(j != i) {
            ;
        } else if(isalpha((unsigned char)in[i]) && (!i || (!_asn1f_isident((unsigned char)in[i - 1]) && in[i - 1] != '&' && !_asn1f_after_dot(in, i)))) {
            j = i;
            while(j < len && _asn1f_isident((unsigned char)in[j])) j++;
            pset = _asn1f_find_pset(arg, ctx, in + i, j - i, &pmod);
            if(!pset && isupper((unsigned char)in[i])) {
                /*
                 * "M.A { ... }": an external reference to a parameterized
                 * object set of the module M (X.683 9.2, X.680 13.1).
                 */
                size_t k = j, e;
                while(k < len && isspace((unsigned char)in[k])) k++;
                if(k < len && in[k] == '.') {
                    k++;
                    while(k < len && isspace((unsigned char)in[k])) k++;
                    e = k;
                    while(e < len && _asn1f_isident((unsigned char)in[e])) e++;
                    if(e > k && isupper((unsigned char)in[k])) {
                        asn1p_module_t *xm;
                        TQ_FOR(xm, &arg->asn->modules, mod_next) {
                            if(strlen(xm->ModuleName) == j - i
                               && !strncmp(xm->ModuleName, in + i, j - i))
                                break;
                        }
                        if(xm) {
                            pset = _asn1f_find_pset(arg, xm, in + k, e - k,
                                                    &pmod);
                            if(pset) j = e;
                        }
                    }
                }
            }
        } else {
            j = i + 1;
        }
        if(pset) {
            size_t k = j;
            int nact = 0, d = 0, cap = pset->lhs_params->params_count;
            char **actual = calloc(cap + 1, sizeof(char *));
            size_t astart;
            const char *btxt;
            size_t blen;
            char *inst, *exp;

            /* a comment may be there (X.680 12.6.1) */
            k = _asn1f_space_end(in, len, k);
            if(k >= len || in[k] != '{') {
                FATAL("The parameterized information object set %s needs "
                      "%d actual parameter(s) at line %d (X.683 9.2)",
                      pset->Identifier, cap, line);
                free(actual); free(out);
                return NULL;
            }
            k++;
            astart = k;
            for(; k < len; k++) {
                if(in[k] == '{' || in[k] == '(') d++;
                else if((in[k] == '}' || in[k] == ')') && d > 0) d--;
                else if(in[k] == ',' || in[k] == '}') {
                    if(d) continue;
                    if(nact < cap) {
                        actual[nact] = malloc(k - astart + 1);
                        memcpy(actual[nact], in + astart, k - astart);
                        actual[nact][k - astart] = '\0';
                    }
                    nact++;
                    astart = k + 1;
                    if(in[k] == '}') break;
                }
            }
            if(k >= len || nact != cap) {
                FATAL("The parameterized information object set %s takes "
                      "%d actual parameter(s), %d given, at line %d "
                      "(X.683 9.2)", pset->Identifier, cap, nact, line);
                for(k = 0; k < (size_t)cap; k++) free(actual[k]);
                free(actual); free(out);
                return NULL;
            }
            /*
             * An instance whose body has the extension marker cannot be put
             * in parentheses: it is kept as written and the set is
             * evaluated like an object set assignment, where an extensible
             * set that is referenced passes its marker on (X.681 12.5).
             */
            if(depth == 0 && ctx == arg->mod) {
                const char *bt;
                size_t bl;
                int has_ext = 0;
                _asn1f_pset_body(pset, &bt, &bl);
                has_ext = _asn1f_text_has_ext(arg, pmod, bt, bl, 0);
                /*
                 * an actual set with the marker ("P{{ A, ... }}") or an
                 * instance in an actual whose set has it the same
                 */
                for(size_t q = 0; q < (size_t)cap && !has_ext; q++)
                    if(actual[q])
                        has_ext = _asn1f_text_has_ext(arg, ctx, actual[q],
                                                      strlen(actual[q]), 0);
                if(has_ext) {
                    for(size_t q = 0; q < (size_t)cap; q++) free(actual[q]);
                    free(actual);
                    out = realloc(out, olen + (k + 1 - start) + 2);
                    memcpy(out + olen, in + start, k + 1 - start);
                    olen += k + 1 - start;
                    out[olen] = '\0';
                    i = k + 1;
                    continue;
                }
            }
            /* ActualParameterList: at least one, none of them empty (9.5) */
            for(size_t q = 0; q < (size_t)cap; q++) {
                const char *t = actual[q];
                while(*t && isspace((unsigned char)*t)) t++;
                if(*t) continue;
                FATAL("The parameterized information object set %s has an "
                      "empty actual parameter at line %d (X.683 9.5)",
                      pset->Identifier, line);
                for(size_t r = 0; r < (size_t)cap; r++) free(actual[r]);
                free(actual); free(out);
                return NULL;
            }
            /* the actual parameters are written in the module of the use */
            for(size_t q = 0; q < (size_t)cap; q++) {
                char *e = _asn1f_expand_psets(arg, ctx, actual[q],
                                              strlen(actual[q]), depth + 1,
                                              line);
                if(!e) {
                    for(size_t r = 0; r < (size_t)cap; r++) free(actual[r]);
                    free(actual); free(out);
                    return NULL;
                }
                free(actual[q]);
                actual[q] = e;
            }
            /* "{ --PSET-- body }" without the braces and the marker */
            _asn1f_pset_body(pset, &btxt, &blen);
            for(size_t q = 0; q < (size_t)cap; q++) {
                char *name = asn1f_hide_actual(arg, actual[q], ctx, pmod, 0);
                if(name) { free(actual[q]); actual[q] = name; }
            }
            inst = _asn1f_pset_instantiate(arg, pset, pmod, actual, ctx,
                                           btxt, blen, 1);
            for(size_t q = 0; q < (size_t)cap; q++) free(actual[q]);
            free(actual);
            exp = _asn1f_expand_psets(arg, pmod, inst, strlen(inst), depth + 1,
                                      line);
            free(inst);
            if(!exp) { free(out); return NULL; }
            out = realloc(out, olen + strlen(exp) + 8);
            memcpy(out + olen, " ( ", 3);
            strcpy(out + olen + 3, exp);
            olen += 3 + strlen(exp);
            memcpy(out + olen, " ) ", 4);
            olen += 3;
            free(exp);
            i = k + 1;
            continue;
        }
        out = realloc(out, olen + (j - start) + 1);
        memcpy(out + olen, in + start, j - start);
        olen += j - start;
        out[olen] = '\0';
        i = j;
    }
    return out;
}

/*
 * A type written in an object setting is read once for each set the object is
 * in: the object sets written in place in it become one set each.
 */
static int g_hoist_in_cell;

/* The set of the module which was made of the same text, or NULL */
static const char *
_asn1f_hoisted_before(arg_t *arg, asn1p_expr_t *set, int lineno) {
    const asn1p_expr_t *m;
    char prefix[32];
    abuf *want = abuf_new();
    const char *found = NULL;

    snprintf(prefix, sizeof(prefix), "ObjectSet-%d-", lineno);
    TQ_FOR(m, &(arg->mod->members), next) {
        char *name = set->Identifier;
        abuf *have;
        if(found || !m->Identifier
           || strncmp(m->Identifier, prefix, strlen(prefix)))
            continue;
        set->Identifier = m->Identifier;
        abuf_clear(want);
        asn1print_type_append(want, set);
        set->Identifier = name;
        have = abuf_new();
        asn1print_type_append(have, (asn1p_expr_t *)(uintptr_t)m);
        if(want->buffer && have->buffer && !strcmp(want->buffer, have->buffer))
            found = m->Identifier;
        abuf_free(have);
    }
    abuf_free(want);
    return found;
}

/*
 * The text of an object set expression becomes an information object set of
 * the class of the field of `expr`, a hidden member of the module of the use;
 * its name (owned by the set) is returned, NULL after a message.
 */
static char *
_asn1f_hoist_text(arg_t *arg, asn1p_expr_t *expr, const char *intext,
                  size_t len, int lineno, int *counter) {
    const asn1p_ref_t *fref = expr->reference;
    asn1p_ref_t *cref;
    asn1p_expr_t *set;
    asn1p_t *asn;
    asn1p_module_t *tmod;
    char *text, *name, *expanded;
    int ret;

    /* intext is "{ --OBJSET-- ... }" */
    const size_t skip = 1 + 12;
    char *notation = NULL;

    expanded = _asn1f_expand_psets(arg, arg->mod, intext, len, 0, lineno);
    if(!expanded) return NULL;
    /*
     * A name marked with its module (ASN1F_BODY_VALUE) is one of a
     * parameterized set's body: the expanded text cannot be written in this
     * module, the notation as written can (X.683 9.8).
     */
    if(len > skip && (strstr(expanded, ASN1F_BODY_VALUE)
                      || strstr(expanded, ASN1F_BODY_TYPE)))
        notation = strndup(intext + skip, len - skip - 1);
    len = strlen(expanded);
    text = malloc(len + 128);
    assert(text);
    ret = snprintf(text, len + 128,
                   "M DEFINITIONS ::=\nBEGIN\nX C ::= %.*s\nEND\n",
                   (int)len, expanded);
    free(expanded);
    asn = asn1p_parse_buffer(text, ret, arg->mod->source_file_name,
                             lineno, A1P_TAGS_OF(arg->mod));
    free(text);
    if(!asn) {
        FATAL("Cannot parse the object set in the table constraint at "
              "line %d (X.682 10.3)", lineno);
        free(notation);
        return NULL;
    }
    tmod = TQ_FIRST(&(asn->modules));
    set = tmod ? TQ_REMOVE(&(tmod->members), next) : NULL;
    if(!set || set->meta_type != AMT_VALUESET || !set->constraints) {
        FATAL("The object set in the table constraint at line %d is not "
              "an ObjectSet (X.682 10.3)", lineno);
        asn1p_delete(asn);
        free(notation);
        return NULL;
    }
    set->parent_expr = NULL;
    asn1p_expr_set_source(set, arg->mod, lineno);
    if(asn1f_resolve_parsed_tag_numbers(arg, set)) {
        asn1p_delete(asn);
        free(notation);
        return NULL;
    }
    /* the class: the reference of the field without its last component */
    cref = asn1p_ref_clone((asn1p_ref_t *)(uintptr_t)fref);
    free(cref->components[cref->comp_count - 1].name);
    cref->comp_count--;
    asn1p_ref_free(set->reference);
    set->reference = cref;
    /* a single "{ ... }" body is a constraint set with one element */
    if(set->constraints->type == ACT_CA_SET && set->constraints->el_count == 1) {
        asn1p_constraint_t *inner = set->constraints->elements[0];
        set->constraints->elements[0] = NULL;
        set->constraints->el_count = 0;
        asn1p_constraint_free(set->constraints);
        set->constraints = inner;
    }
    free(set->Identifier);
    name = malloc(48);
    assert(name);
    set->Identifier = NULL;
    if(g_hoist_in_cell) {
        const char *before = _asn1f_hoisted_before(arg, set, lineno);
        if(before) {
            free(name);
            asn1p_delete(asn);
            asn1p_expr_free(set);
            free(notation);
            return (char *)(uintptr_t)before;
        }
    }
    do {
        const asn1p_expr_t *m;
        snprintf(name, 48, "ObjectSet-%d-%d", lineno, ++*counter);
        TQ_FOR(m, &(arg->mod->members), next)
            if(g_hoist_in_cell && m->Identifier
               && !strcmp(m->Identifier, name))
                break;
        if(!m) break;
    } while(1);
    set->Identifier = name;
    set->_mark |= TM_HOISTED_SET;
    asn1p_delete(asn);
    asn1p_module_member_add(arg->mod, set);
    if(notation) {
        asn1print_set_notation(set, notation);
        free(notation);
    }
    return name;
}

/*
 * Table constraint with an object set expression (X.682 10.3
 * SimpleTableConstraint ::= ObjectSet): "CL.&id({ S0 ^ S1 })". The scanner
 * hands "{ ... }" to the grammar as CONSTRAINED BY { --OBJSET-- ... }
 * (asn1p_lex_wrap.c). Here the text becomes an information object set of
 * the class of the field, a hidden member of the module, and the constraint
 * becomes the table constraint of that set, as if it was written by name.
 */
static int
_asn1f_hoist_one(arg_t *arg, asn1p_expr_t *expr, asn1p_constraint_t *ct,
                 size_t at, int *counter, int in_spec) {
    asn1p_constraint_t *el = ct->elements[at];
    asn1p_ref_t *sref;
    asn1p_constraint_t *crc, *ref_ct;
    char *name;
    size_t len = el->value->value.string.size;

    /*
     * An expression that names a parameter of the parameterized type the
     * constraint is written in differs in each specialization: it is left as
     * it is here and becomes a set of the module when the specialization is
     * made, with the actual parameter in its place (asn1f_hoist_pspec()).
     */
    if(!in_spec) {
    for(const asn1p_expr_t *pe = expr; pe; pe = pe->parent_expr) {
        char *glued;
        const char *buf;
        size_t blen;
        int named = 0;
        if(!pe->lhs_params) continue;
        glued = _asn1f_unglue_comments(
            (const char *)el->value->value.string.buf, len);
        buf = glued;
        blen = strlen(buf);
        for(size_t i = 0; i < blen && !named; i++) {
            size_t j = _asn1f_lex_end(buf, blen, i);
            if(j != i) {
                i = j - 1;
                continue;
            }
            if(!isalpha((unsigned char)buf[i])
               || (i && (_asn1f_isident((unsigned char)buf[i - 1])
                         || buf[i - 1] == '&'
                         || _asn1f_after_dot(buf, i))))
                continue;
            while(j < blen && _asn1f_isident((unsigned char)buf[j])) j++;
            for(int k = 0; k < pe->lhs_params->params_count; k++) {
                const char *a = pe->lhs_params->params[k].argument;
                if(a && strlen(a) == j - i && strncmp(a, buf + i, j - i) == 0)
                    named = 1;
            }
            i = j;
        }
        free(glued);
        if(named) return 1;
    }
    }
    name = _asn1f_hoist_text(arg, expr,
                             (const char *)el->value->value.string.buf, len,
                             el->_lineno, counter);
    if(!name) return -1;

    sref = asn1p_ref_new(el->_lineno, arg->mod);
    asn1p_ref_add_component(sref, name, 0);
    ref_ct = asn1p_constraint_new(el->_lineno, arg->mod);
    ref_ct->type = ACT_EL_VALUE;
    ref_ct->value = asn1p_value_fromref(sref, 0);
    /* -E prints the set where it was written, without the scanner's mark */
    if(len > sizeof("{ --OBJSET-- }") - 1) {
        const size_t skip = sizeof("{ --OBJSET-- ") - 1;
        ref_ct->written = asn1p_value_frombuf(
            (char *)el->value->value.string.buf + skip,
            (int)(len - skip - 1), 1);
        if(!ref_ct->written) return -1;
        ref_ct->written->type = ATV_UNPARSED;
    }
    if(ct->type == ACT_CA_CRC && at == 0) {
        /* "({P{a}}{@id})": the set of a component relation constraint */
        crc = ref_ct;
    } else {
        crc = asn1p_constraint_new(el->_lineno, arg->mod);
        crc->type = ACT_CA_CRC;
        asn1p_constraint_insert(crc, ref_ct);
    }
    asn1p_constraint_free(el);
    ct->elements[at] = crc;
    return 0;
}

/*
 * The type which "name" or "Module.name" means in module *mod, and *mod set
 * to the module which has it. Says nothing about what is not found, and
 * leaves no trace of the search: it is reported where the type is fixed.
 */
static const asn1p_expr_t *
_asn1f_quiet_type(const arg_t *arg, asn1p_module_t **mod,
                  const asn1p_ref_t *ref) {
    const char *name = ref->components[ref->comp_count - 1].name;
    const char *from = ref->comp_count == 2 ? ref->components[0].name : NULL;
    asn1p_module_t *m = *mod;
    const asn1p_xports_t *xp;
    const asn1p_expr_t *e;

    if(!from) {
        TQ_FOR(e, &(m->members), next)
            if(e->Identifier && !strcmp(e->Identifier, name)) return e;
        TQ_FOR(xp, &(m->imports), xp_next) {
            TQ_FOR(e, &(xp->xp_members), next) {
                if(e->Identifier && !strcmp(e->Identifier, name))
                    from = xp->fromModuleName;
            }
        }
        if(!from) return NULL;
    }
    TQ_FOR(m, &(arg->asn->modules), mod_next) {
        if(strcmp(m->ModuleName, from)) continue;
        TQ_FOR(e, &(m->members), next) {
            if(e->Identifier && !strcmp(e->Identifier, name)) {
                *mod = m;
                return e;
            }
        }
    }
    return NULL;
}

/*
 * The class field which is the type of expr: written in place ("CL.&T"), or
 * through types defined as it ("Val ::= CL.&T  v Val"). NULL if the type is
 * no class field.
 */
static const asn1p_ref_t *
_asn1f_field_type_ref(const arg_t *arg, const asn1p_expr_t *expr) {
    asn1p_module_t *mod = arg->mod;

    for(int depth = 0; depth < 32; depth++) {
        const asn1p_ref_t *ref = expr->reference;

        if(!ref || ref->comp_count < 1) return NULL;
        if(ref->comp_count >= 2
           && ref->components[ref->comp_count - 1].name[0] == '&')
            return ref;
        if(expr->meta_type != AMT_TYPEREF || ref->comp_count > 2) return NULL;
        if(ref->module) mod = ref->module;
        expr = _asn1f_quiet_type(arg, &mod, ref);
        if(!expr) return NULL;
    }
    return NULL;
}

/*
 * The parameter of expr, or of a type which holds it, that "name" is: it
 * hides any other reference of the name (X.683 8.4). 1 if it is an object, a
 * lower-case dummy reference with a class as its governor (8.3), -1 if it is
 * another parameter, 0 if the name is no parameter.
 */
static int
_asn1f_dummy_object(const arg_t *arg, const asn1p_expr_t *expr,
                    const char *name) {
    for(const asn1p_expr_t *pe = expr; pe; pe = pe->parent_expr) {
        const asn1p_paramlist_t *pl = pe->lhs_params;
        for(int k = 0; pl && k < pl->params_count; k++) {
            const char *a = pl->params[k].argument;
            const asn1p_ref_t *gref = pl->params[k].governor;
            asn1p_module_t *mod = pe->module ? pe->module : arg->mod;
            const asn1p_expr_t *gov;
            if(!a || strcmp(a, name)) continue;
            if(!gref && pl->params[k].governor_expr
               && pl->params[k].governor_expr->expr_type == A1TC_REFERENCE)
                gref = pl->params[k].governor_expr->reference;
            gov = gref ? _asn1f_quiet_type(arg, &mod, gref) : NULL;
            /* the governor may be a class defined as another one */
            for(int depth = 0; gov && depth < 32; depth++) {
                if(gov->meta_type == AMT_OBJECTCLASS)
                    return islower((unsigned char)name[0]) ? 1 : -1;
                gov = gov->reference
                    ? _asn1f_quiet_type(arg, &mod, gov->reference) : NULL;
            }
            return -1;
        }
    }
    return 0;
}

/*
 * Whether "{ a | b }", which the scanner reads as a value, names information
 * objects first: then it is an ObjectSet written in place (X.682 10.3, X.681
 * 12.3).  An identifier list of a value of the field starts with no object.
 */
static int
_asn1f_braced_objects(const arg_t *arg, const asn1p_expr_t *expr,
                      const asn1p_value_t *v) {
    const char *p, *s, *dot = NULL;
    char name[128];
    asn1p_module_t *mod = arg->mod;
    const asn1p_expr_t *e;
    asn1p_ref_t *ref;
    size_t len;

    if(v->type != ATV_UNPARSED || !v->value.string.buf) return 0;
    p = (const char *)v->value.string.buf;
    if(*p++ != '{') return 0;
    while(isspace((unsigned char)*p)) p++;
    for(s = p; _asn1f_isident((unsigned char)*p); p++) ;
    if(*p == '.' && isupper((unsigned char)*s)
       && islower((unsigned char)p[1])) {   /* "M.o" */
        dot = p;
        for(p++; _asn1f_isident((unsigned char)*p); p++) ;
    } else if(!islower((unsigned char)*s)) {
        /* "Set.&o...&Os}" or "...&o}": objects taken from a set */
        const char *f = p, *last = NULL;
        if(*s == '\0' || !isupper((unsigned char)*s)) return 0;
        while(f[0] == '.' && f[1] == '&') {
            last = f + 2;
            for(f += 2; _asn1f_isident((unsigned char)*f); f++) ;
        }
        while(isspace((unsigned char)*f)) f++;
        return last && (*f == '}' || *f == '|' || *f == '^' || *f == ',');
    }
    len = p - s;
    if(len >= sizeof(name)) return 0;
    memcpy(name, s, len);
    name[len] = '\0';

    if(!dot) {
        int dummy = _asn1f_dummy_object(arg, expr, name);
        if(dummy) return dummy > 0;
    }

    ref = asn1p_ref_new(0, arg->mod);
    if(!ref) return 0;
    if(dot) name[dot - s] = '\0';
    if(asn1p_ref_add_component(ref, name, RLT_UNKNOWN)
       || (dot && asn1p_ref_add_component(ref, name + (dot - s) + 1,
                                          RLT_lowercase))) {
        asn1p_ref_free(ref);
        return 0;
    }
    e = _asn1f_quiet_type(arg, &mod, ref);
    asn1p_ref_free(ref);
    if(!e || e->meta_type != AMT_VALUE) return 0;
    e = e->reference ? _asn1f_quiet_type(arg, &mod, e->reference) : NULL;
    /* an object is governed by a class */
    for(int depth = 0; e && depth < 32; depth++) {
        if(e->meta_type == AMT_OBJECTCLASS) return 1;
        e = e->reference ? _asn1f_quiet_type(arg, &mod, e->reference) : NULL;
    }
    return 0;
}

/* Give such an element the form of the other object set expressions */
static int
_asn1f_mark_object_set(asn1p_constraint_t *el) {
    static const char mark[] = "{ --OBJSET-- ";
    const char *text = (const char *)el->value->value.string.buf + 1;
    char *buf = malloc(strlen(text) + sizeof(mark));
    asn1p_value_t *v;

    if(!buf) return -1;
    strcpy(buf, mark);
    strcat(buf, text);
    v = asn1p_value_frombuf(buf, strlen(buf), 0);
    if(!v) return -1;
    v->type = ATV_UNPARSED;
    asn1p_value_free(el->value);
    el->value = v;
    el->type = ACT_CT_CTDBY;
    return 0;
}

/* Make the value constraint again of a braced value which the scanner took
 * for an object set expression */
static int
_asn1f_value_from_objset_text(asn1p_constraint_t *el) {
    const size_t mark = sizeof("{ --OBJSET-- ") - 1;
    size_t len = el->value->value.string.size - mark;
    char *text = malloc(len + 2);
    asn1p_value_t *v;

    if(!text) return -1;
    text[0] = '{';
    memcpy(text + 1, el->value->value.string.buf + mark, len);
    text[len + 1] = '\0';
    v = asn1p_value_frombuf(text, len + 1, 1);
    free(text);
    if(!v) return -1;
    v->type = ATV_UNPARSED;
    asn1p_value_free(el->value);
    el->value = v;
    el->type = ACT_EL_VALUE;
    return 0;
}

/* "{ a }" as an operand: an object set in braces, hoisted or not */
static int
_asn1f_is_braced_set(const asn1p_constraint_t *el) {
    return el->type == ACT_CA_CRC
           || (el->type == ACT_CT_CTDBY && el->value
               && el->value->type == ATV_UNPARSED
               && el->value->value.string.size > 14
               && strncmp((const char *)el->value->value.string.buf + 1,
                          " --OBJSET-- ", 12) == 0);
}

/* An operand of | ^ EXCEPT which is an object set in braces, or NULL */
static const asn1p_constraint_t *
_asn1f_joined_set(const asn1p_constraint_t *ct) {
    const asn1p_constraint_t *found = NULL;
    const int op = ct->type == ACT_CA_UNI || ct->type == ACT_CA_INT
                   || ct->type == ACT_CA_EXC;
    for(size_t i = 0; i < ct->el_count && !found; i++) {
        if(op && _asn1f_is_braced_set(ct->elements[i]))
            return ct->elements[i];
        found = _asn1f_joined_set(ct->elements[i]);
    }
    return found;
}

static int
_asn1f_hoist_in_constraint(arg_t *arg, asn1p_expr_t *expr,
                           asn1p_constraint_t *ct, int *counter, int in_spec) {
    int rvalue = 0;
    if(!ct) return 0;
    for(size_t i = 0; i < ct->el_count; i++) {
        asn1p_constraint_t *el = ct->elements[i];
        if(el->type == ACT_EL_VALUE && el->value
           && _asn1f_field_type_ref(arg, expr)
           && _asn1f_braced_objects(arg, expr, el->value)
           && _asn1f_mark_object_set(el))
            return -1;
        if(el->type == ACT_CT_CTDBY && el->value
           && el->value->type == ATV_UNPARSED
           && el->value->value.string.size > 14
           && strncmp((const char *)el->value->value.string.buf + 1,
                      " --OBJSET-- ", 12) == 0) {
            const asn1p_ref_t *fref = _asn1f_field_type_ref(arg, expr);
            asn1p_expr_t field;
            /* "({ {1, 2, 3} })" of a type which is no class field: a value
             * of the type, which begins with two braces (X.680 26.3, 51.2) */
            if(!fref && el->value->value.string.buf[13] == '{') {
                if(_asn1f_value_from_objset_text(el)) rvalue = -1;
                continue;
            }
            if(!fref) {
                FATAL("An object set expression is written in a constraint "
                      "of %s at line %d, which is not a field of a class: a "
                      "table constraint is for a class field type (X.682 "
                      "10.3)",
                      expr->Identifier ? expr->Identifier : "?",
                      el->_lineno);
                rvalue = -1;
                continue;
            }
            field = *expr;  /* its class is that of the field */
            field.reference = (asn1p_ref_t *)(uintptr_t)fref;
            if(_asn1f_hoist_one(arg, &field, ct, i, counter, in_spec) < 0)
                rvalue = -1;
        } else if(_asn1f_hoist_in_constraint(arg, expr, el, counter, in_spec)) {
            rvalue = -1;
        }
    }
    return rvalue;
}

static int
_asn1f_hoist_walk(arg_t *arg, asn1p_expr_t *expr, int *counter, int in_spec) {
    asn1p_expr_t *m;
    int rvalue = 0;
    if(_asn1f_hoist_in_constraint(arg, expr, expr->constraints, counter,
                                  in_spec))
        rvalue = -1;
    /* "({a} | {b})" is no ObjectSet (X.682 10.3): the operators belong
     * inside the braces. No table is made of it. */
    if(!in_spec && expr->constraints && _asn1f_field_type_ref(arg, expr)) {
        const asn1p_constraint_t *el = _asn1f_joined_set(expr->constraints);
        if(el)
            WARNING("Object sets in braces joined outside the braces, in a "
                    "constraint of %s at line %d in module %s, are no "
                    "ObjectSet (X.682 10.3): this constraint is not checked",
                    expr->Identifier ? expr->Identifier : "?", el->_lineno,
                    arg->mod->ModuleName);
    }
    TQ_FOR(m, &(expr->members), next) {
        if(_asn1f_hoist_walk(arg, m, counter, in_spec)) rvalue = -1;
    }
    return rvalue;
}

/*
 * A type written in an object setting is parsed after the object sets written
 * in place (X.682 10.3) in the module became sets of their own: do that for
 * its table constraints here, and read the objects of the new sets.
 */
static int
_asn1f_hoist_cell_type(arg_t *arg, asn1p_expr_t *expr) {
    asn1p_expr_t *m;
    asn1p_expr_t *last = NULL;
    asn1p_expr_t *saved = arg->expr;
    int counter = 0;
    int rvalue = 0;
    int added = 0;

    TQ_FOR(m, &(arg->mod->members), next) last = m;
    g_hoist_in_cell++;
    if(_asn1f_hoist_walk(arg, expr, &counter, 1)) rvalue = -1;
    g_hoist_in_cell--;

    TQ_FOR(m, &(arg->mod->members), next) {
        if(added) {
            arg->expr = m;
            if(asn1f_parse_class_object(arg)) rvalue = -1;
        }
        if(m == last) added = 1;
    }
    arg->expr = saved;
    return rvalue;
}

int
asn1f_hoist_table_object_sets(arg_t *arg) {
    asn1p_expr_t *expr;
    asn1p_expr_t *last = NULL;
    int counter = 0;
    int rvalue = 0;

    /* New sets are added at the end: walk only the members present now */
    TQ_FOR(expr, &(arg->mod->members), next) last = expr;
    TQ_FOR(expr, &(arg->mod->members), next) {
        if(_asn1f_hoist_walk(arg, expr, &counter, 0)) rvalue = -1;
        if(expr == last) break;
    }
    return rvalue;
}

/* Append text to a malloc()ed buffer. */
static int
_asn1f_text_add(char **out, size_t *len, const char *t, size_t n) {
    char *p = realloc(*out, *len + n + 1);
    if(!p) return -1;
    memcpy(p + *len, t, n);
    *len += n;
    p[*len] = '\0';
    *out = p;
    return 0;
}

/*
 * The module in which the text of an actual object set is read, while that
 * text is made.  A part of the actual which another module wrote means what
 * it meant there (X.683 9.8).
 */
static const asn1p_module_t *_asn1f_text_module;

/* What an object written in braces by another module is read with */
static arg_t *_asn1f_text_arg;
static const asn1p_ref_t *_asn1f_text_field;    /* "CLASS.&field" */

static int
_asn1f_written_elsewhere(const asn1p_constraint_t *ct) {
    return _asn1f_text_module && ct->module && ct->module != _asn1f_text_module;
}

/* "Module." before a name which another module wrote */
static int
_asn1f_add_name_module(const asn1p_constraint_t *ct, const asn1p_ref_t *ref,
                       char **out, size_t *len) {
    const char *m;
    if(ref->comp_count != 1 || !_asn1f_written_elsewhere(ct)) return 0;
    m = ct->module->ModuleName;
    return _asn1f_text_add(out, len, m, strlen(m))
           || _asn1f_text_add(out, len, ".", 1);
}

/*
 * A word of the class syntax is not marked, so a type of the writing module
 * which is spelled like one ("TYPE ID", with "ID" a literal) would be read in
 * the other module.
 */
static int
_asn1f_literal_is_type(arg_t *arg, asn1p_module_t *writer,
                       const asn1p_expr_t *object_set, const char *t,
                       size_t len) {
    size_t i, j;
    int found = 0;
    uint8_t *places = _asn1f_literal_places(arg, writer, object_set, t, len);
    for(i = 0; i < len && !found; i = j) {
        char tok[128];
        const asn1p_expr_t *here, *there;
        j = _asn1f_lex_end(t, len, i);
        if(j != i) continue;
        j = i + 1;
        if(!isupper((unsigned char)t[i])
           || (i && _asn1f_isident((unsigned char)t[i - 1])))
            continue;
        while(j < len && _asn1f_isident((unsigned char)t[j])) j++;
        if(j - i >= sizeof(tok)) continue;
        memcpy(tok, t + i, j - i);
        tok[j - i] = '\0';
        if((places && places[i])
           || !_asn1f_class_literal(arg, writer, object_set, tok))
            continue;
        here = _asn1f_quiet_lookup(arg, writer, tok, 0);
        there = _asn1f_quiet_lookup(arg, arg->mod, tok, 0);
        if(here && here != there) found = 1;
    }
    free(places);
    return found;
}

/*
 * An object written in braces by another module than the one the text is made
 * in: the names of its settings mean that module (X.683 9.8).  They are marked
 * as those of the body of a parameterized object set of that module are; the
 * words of the class syntax and the identifiers are not names to mark.
 */
static int
_asn1f_add_foreign_object(const asn1p_constraint_t *ct, char **out,
                          size_t *len) {
    arg_t *arg = _asn1f_text_arg;
    asn1p_paramlist_t params;
    asn1p_expr_t object_set, *saved;
    asn1p_ref_t *cls;
    char *marked;
    int ret;

    if(!arg || !_asn1f_text_field || _asn1f_text_field->comp_count < 2
       || ct->module == arg->mod)
        return -1;
    cls = asn1p_ref_clone(
        (asn1p_ref_t *)(uintptr_t)_asn1f_text_field);
    if(!cls) return -1;
    free(cls->components[cls->comp_count - 1].name);
    cls->comp_count--;
    memset(&params, 0, sizeof(params));
    memset(&object_set, 0, sizeof(object_set));
    object_set.lhs_params = &params;
    object_set.reference = cls;
    if(_asn1f_literal_is_type(arg, ct->module, &object_set,
            (const char *)ct->value->value.string.buf,
            (size_t)ct->value->value.string.size)) {
        asn1p_ref_free(cls);
        return -1;
    }
    saved = arg->expr;
    arg->expr = NULL;
    /* a value of that module need not be visible where this is read */
    g_foreign_object++;
    marked = _asn1f_pset_instantiate(arg, &object_set, ct->module, NULL,
        NULL, (const char *)ct->value->value.string.buf,
        (size_t)ct->value->value.string.size, 0);
    g_foreign_object--;
    arg->expr = saved;
    asn1p_ref_free(cls);
    ret = !marked || _asn1f_text_add(out, len, marked, strlen(marked));
    free(marked);
    return ret ? -1 : 0;
}

/*
 * " { A, ... }": the actual parameters of a reference in an object set which
 * is written back as text (X.683 9.2).  A name which another module wrote
 * than the one the text is made in is written with it (X.683 9.8).
 */
static int
_asn1f_actual_pspecs_text(const asn1p_constraint_t *ct,
                          const asn1p_expr_t *vt, char **out, size_t *len) {
    const asn1p_expr_t *ap;
    int first = 1;
    if(_asn1f_text_add(out, len, " {", 2)) return -1;
    TQ_FOR(ap, &vt->rhs_pspecs->members, next) {
        const asn1p_ref_t *ref = NULL;
        if(_asn1f_text_add(out, len, first ? " " : ", ", first ? 1 : 2))
            return -1;
        first = 0;
        if(ap->meta_type == AMT_VALUESET && ap->constraints) {
            const size_t mark = *len;
            if(_asn1f_text_add(out, len, "{ ", 2)) return -1;
            if(!_asn1f_actual_text(ap->constraints, out, len)) {
                if(_asn1f_text_add(out, len, " }", 2)) return -1;
            } else {
                /* a value set of a type, with ranges and the like */
                abuf *tb = abuf_new();
                int ret;
                *len = mark;
                asn1print_constraint_append(tb, ap->constraints);
                ret = !tb->buffer || _asn1f_text_add(out, len, tb->buffer,
                                                     strlen(tb->buffer));
                abuf_free(tb);
                if(ret) return -1;
            }
            continue;
        }
        if(ap->meta_type == AMT_VALUE && ap->value
           && ap->value->type == ATV_UNPARSED) {
            if(!ap->value->value.string.buf
               || _asn1f_text_add(out, len,
                      (const char *)ap->value->value.string.buf,
                      (size_t)ap->value->value.string.size))
                return -1;
            continue;
        }
        if(ap->meta_type == AMT_VALUE && ap->value
           && ap->value->type == ATV_REFERENCED)
            ref = ap->value->value.reference;
        else if(ap->meta_type == AMT_TYPEREF)
            ref = ap->reference;
        if(ref && _asn1f_add_name_module(ct, ref, out, len)) return -1;
        if(ap->meta_type == AMT_TYPEREF && ref && ap->rhs_pspecs
           && !ap->constraints) {
            const char *r = asn1f_printable_reference(ref);
            if(_asn1f_text_add(out, len, r, strlen(r))
               || _asn1f_actual_pspecs_text(ct, ap, out, len))
                return -1;
        } else {
            char *t = _asn1f_raw_actual_text(ap);
            int ret = !t || _asn1f_text_add(out, len, t, strlen(t));
            free(t);
            if(ret) return -1;
        }
    }
    return _asn1f_text_add(out, len, " }", 2);
}

/*
 * The object set notation of an actual parameter that is an object set (the
 * constraint of the value set the parser made of "{ ... }"): a reference, an
 * object written in braces, "...", or the union, intersection and EXCEPT of
 * such operands (X.681 12.3, 12.4). -1 for a form that is not written back.
 */
static int
_asn1f_actual_text(const asn1p_constraint_t *ct, char **out, size_t *len) {
    const char *op = NULL;
    size_t i;
    if(!ct) return -1;
    switch(ct->type) {
    case ACT_EL_TYPE: {
        const asn1p_value_t *cs = ct->containedSubtype;
        const asn1p_ref_t *ref = NULL;
        const char *r;
        /* a dummy set of the enclosing template, with what was given for it
         * (bind_set_values()) */
        if(cs && cs->type == ATV_VALUESET)
            return _asn1f_actual_text(cs->value.constraint, out, len);
        if(cs && cs->type == ATV_REFERENCED) ref = cs->value.reference;
        else if(cs && cs->type == ATV_TYPE
                && cs->value.v_type->expr_type == A1TC_REFERENCE)
            ref = cs->value.v_type->reference;
        if(!ref) return -1;
        r = asn1f_printable_reference(ref);
        if(_asn1f_add_name_module(ct, ref, out, len)
           || _asn1f_text_add(out, len, r, strlen(r)))
            return -1;
        if(cs->type == ATV_TYPE && cs->value.v_type->rhs_pspecs)
            /* a parameterized set with its actual parameters: P { S0 } */
            return _asn1f_actual_pspecs_text(ct, cs->value.v_type, out, len);
        return 0;
    }
    case ACT_EL_VALUE:
        if(ct->value && ct->value->type == ATV_REFERENCED) {
            const char *r = asn1f_printable_reference(
                ct->value->value.reference);
            if(_asn1f_add_name_module(ct, ct->value->value.reference, out, len))
                return -1;
            return _asn1f_text_add(out, len, r, strlen(r));
        }
        if(ct->value && ct->value->type == ATV_UNPARSED) {
            if(_asn1f_written_elsewhere(ct))
                return _asn1f_add_foreign_object(ct, out, len);
            return _asn1f_text_add(out, len,
                                   (const char *)ct->value->value.string.buf,
                                   ct->value->value.string.size);
        }
        return -1;
    case ACT_EL_EXT:
        return _asn1f_text_add(out, len, "...", 3);
    case ACT_CA_SET:
    case ACT_CA_CSV:
        /* the root, "..." and the additional objects (X.681 12.3) */
        for(i = 0; i < ct->el_count; i++) {
            if(i && _asn1f_text_add(out, len, ", ", 2)) return -1;
            if(_asn1f_actual_text(ct->elements[i], out, len)) return -1;
        }
        return ct->el_count ? 0 : -1;
    case ACT_CA_UNI: op = " | "; break;
    case ACT_CA_INT: op = " ^ "; break;
    case ACT_CA_EXC: op = " EXCEPT "; break;
    case ACT_CA_AEX:
        if(ct->el_count != 1) return -1;
        if(_asn1f_text_add(out, len, "ALL EXCEPT ( ", 13)) return -1;
        if(_asn1f_actual_text(ct->elements[0], out, len)) return -1;
        return _asn1f_text_add(out, len, " )", 2);
    default:
        return -1;
    }
    for(i = 0; i < ct->el_count; i++) {
        /* an operand that is an operation has its own parentheses; an
         * object written in braces has none (they are no part of its form) */
        int paren = ct->elements[i]->type != ACT_EL_VALUE
                    || !ct->elements[i]->value
                    || ct->elements[i]->value->type != ATV_UNPARSED;
        if(i && _asn1f_text_add(out, len, op, strlen(op))) return -1;
        if(paren && _asn1f_text_add(out, len, "( ", 2)) return -1;
        if(_asn1f_actual_text(ct->elements[i], out, len)) return -1;
        if(paren && _asn1f_text_add(out, len, " )", 2)) return -1;
    }
    return ct->el_count ? 0 : -1;
}

/* The text of an object set expression with the parameters replaced. */
/* Is ".&" what follows at i? */
static int
_asn1f_dot_field(const char *in, size_t len, size_t i) {
    return i + 1 < len && in[i] == '.' && in[i + 1] == '&';
}

/* "name" or "Module.name" */
static int
_asn1f_is_plain_name(const char *t) {
    if(!isalpha((unsigned char)*t)) return 0;
    for(; *t; t++)
        if(!_asn1f_isident((unsigned char)*t) && *t != '.') return 0;
    return 1;
}

static char *
_asn1f_subst_params(const char *in, size_t len, const asn1p_paramlist_t *pl,
                    char **actual) {
    char *out = NULL;
    size_t olen = 0, i = 0;
    if(_asn1f_text_add(&out, &olen, "", 0)) return NULL;
    while(i < len) {
        if(_asn1f_lex_end(in, len, i) != i) {
            const size_t j = _asn1f_lex_end(in, len, i);
            if(_asn1f_text_add(&out, &olen, in + i, j - i)) return NULL;
            i = j;
        } else if(isalpha((unsigned char)in[i])
                  && (!i || (!_asn1f_isident((unsigned char)in[i - 1])
                             && in[i - 1] != '&'
                             && !_asn1f_after_dot(in, i)))) {
            size_t j = i;
            int k, hit = -1;
            while(j < len && _asn1f_isident((unsigned char)in[j])) j++;
            for(k = 0; k < pl->params_count; k++) {
                const char *a = pl->params[k].argument;
                if(a && strlen(a) == j - i && strncmp(a, in + i, j - i) == 0)
                    hit = k;
            }
            if(hit >= 0 && actual[hit] && _asn1f_dot_field(in, len, j)
               && _asn1f_is_plain_name(actual[hit])) {
                /* "S.&Os": no parentheses in front of a field (X.681 15) */
                if(_asn1f_text_add(&out, &olen, actual[hit],
                                   strlen(actual[hit])))
                    return NULL;
            } else if(hit >= 0 && actual[hit]) {
                if(_asn1f_text_add(&out, &olen, " ( ", 3)
                   || _asn1f_text_add(&out, &olen, actual[hit],
                                      strlen(actual[hit]))
                   || _asn1f_text_add(&out, &olen, " ) ", 3))
                    return NULL;
            } else if(_asn1f_text_add(&out, &olen, in + i, j - i)) {
                return NULL;
            }
            i = j;
        } else {
            if(_asn1f_text_add(&out, &olen, in + i, 1)) return NULL;
            i++;
        }
    }
    return out;
}

static int
_asn1f_is_objset_expr(const asn1p_constraint_t *el) {
    return el->type == ACT_CT_CTDBY && el->value
           && el->value->type == ATV_UNPARSED
           && el->value->value.string.size > 14
           && strncmp((const char *)el->value->value.string.buf + 1,
                      " --OBJSET-- ", 12) == 0;
}

/*
 * The names of the set expression of a parameterized type that is used in
 * another module than its own: a name (set, object) of the module of the type
 * is written with the module it comes from (Module.name, X.680 13.1,
 * X.681 3.1.9) so that the set made in the module of the use finds it; an
 * object is written Module.object too (X.681 12.3, ExternalObjectReference).
 * Names of the parameters and the contents of objects written in braces stay.
 */
static char *
_asn1f_qualify_text(arg_t *arg, asn1p_module_t *home, const char *in,
                    size_t len, const asn1p_paramlist_t *pl) {
    static const char *const kw[] = { "EXCEPT", "ALL", "UNION",
                                      "INTERSECTION", "CLASS", NULL };
    char *out = NULL;
    size_t olen = 0, i = 0;
    int depth = 0;
    if(_asn1f_text_add(&out, &olen, "", 0)) return NULL;
    while(i < len) {
        if(_asn1f_lex_end(in, len, i) != i) {
            const size_t j = _asn1f_lex_end(in, len, i);
            if(_asn1f_text_add(&out, &olen, in + i, j - i)) return NULL;
            i = j;
        } else if(isalpha((unsigned char)in[i]) && depth == 1
                  && (!i || (!_asn1f_isident((unsigned char)in[i - 1])
                             && in[i - 1] != '&' && in[i - 1] != '.'))) {
            size_t j = i;
            char *id;
            const asn1p_module_t *from = NULL;
            int k, skip = 0;
            while(j < len && _asn1f_isident((unsigned char)in[j])) j++;
            if(j < len && in[j] == '.') skip = 1; /* written with a module */
            for(k = 0; k < pl->params_count; k++) {
                const char *a = pl->params[k].argument;
                if(a && strlen(a) == j - i && strncmp(a, in + i, j - i) == 0)
                    skip = 1;
            }
            for(k = 0; kw[k]; k++)
                if(strlen(kw[k]) == j - i && strncmp(kw[k], in + i, j - i) == 0)
                    skip = 1;
            id = malloc(j - i + 1);
            if(!id) return NULL;
            memcpy(id, in + i, j - i);
            id[j - i] = '\0';
            if(!skip) {
                if(asn1f_lookup_in_module(home, id)) {
                    from = home;
                } else {
                    asn1p_module_t *saved = arg->mod;
                    arg->mod = home;
                    from = asn1f_lookup_in_imports(arg, home, id);
                    arg->mod = saved;
                }
            }
            if(from && (_asn1f_text_add(&out, &olen, from->ModuleName,
                                        strlen(from->ModuleName))
                        || _asn1f_text_add(&out, &olen, ".", 1))) {
                free(id);
                return NULL;
            }
            free(id);
            if(_asn1f_text_add(&out, &olen, in + i, j - i)) return NULL;
            i = j;
        } else {
            if(in[i] == '{') depth++;
            else if(in[i] == '}') depth--;
            if(_asn1f_text_add(&out, &olen, in + i, 1)) return NULL;
            i++;
        }
    }
    return out;
}

static int
_asn1f_qualify_ct(arg_t *arg, asn1p_module_t *home, asn1p_constraint_t *ct,
                  const asn1p_paramlist_t *pl) {
    for(size_t i = 0; ct && i < ct->el_count; i++) {
        asn1p_constraint_t *el = ct->elements[i];
        if(_asn1f_is_objset_expr(el)) {
            char *t = _asn1f_qualify_text(
                arg, home, (const char *)el->value->value.string.buf,
                el->value->value.string.size, pl);
            if(!t) return -1;
            free(el->value->value.string.buf);
            el->value->value.string.buf = (uint8_t *)t;
            el->value->value.string.size = (int)strlen(t);
        } else if(_asn1f_qualify_ct(arg, home, el, pl)) {
            return -1;
        }
    }
    return 0;
}

static int
_asn1f_qualify_expr(arg_t *arg, asn1p_module_t *home, asn1p_expr_t *e,
                    const asn1p_paramlist_t *pl) {
    asn1p_expr_t *m;
    if(_asn1f_qualify_ct(arg, home, e->constraints, pl)) return -1;
    TQ_FOR(m, &(e->members), next)
        if(_asn1f_qualify_expr(arg, home, m, pl)) return -1;
    return 0;
}

/* Whether the text names the parameter as a reference could */
static int
_asn1f_text_names(const char *in, const char *name) {
    const size_t len = strlen(in), n = strlen(name);
    size_t i;
    for(i = 0; i + n <= len; i++) {
        const size_t j = _asn1f_lex_end(in, len, i);
        if(j != i) {
            i = j - 1;
        } else if(!strncmp(in + i, name, n)
                  && !_asn1f_isident((unsigned char)in[i + n])
                  && (!i || (!_asn1f_isident((unsigned char)in[i - 1])
                             && in[i - 1] != '&'
                             && !_asn1f_after_dot(in, i)))) {
            return 1;
        }
    }
    return 0;
}

/*
 * "{ --OBJSET-- body }" of a parameterized type with the actual parameters in
 * the place of the dummy references.  values[] marks those which are values,
 * types or value sets: with one of them the body is written as the body of a
 * parameterized object set is, all parameters at once, so that identifiers,
 * field names and strings spelled like a dummy reference stay (X.683 8.4).
 */
static char *
_asn1f_subst_objset(arg_t *arg, asn1p_expr_t *orig, const char *in,
                    size_t len, char **actual, const char *values) {
    const asn1p_paramlist_t *pl = orig->lhs_params;
    char *out = NULL, *body, *inst;
    size_t olen = 0;
    int k;

    /*
     * "S.&Os" with an actual parameter which is not a name: the set gets a
     * name of its own, for the field to follow (X.683 9.6, X.681 15.4).
     */
    for(k = 0; k < pl->params_count; k++) {
        const char *d = pl->params[k].argument;
        const char *p;
        static int counter = 1000;
        asn1p_expr_t fake;
        char *text, *name;
        size_t dlen, tlen;

        if(!actual[k] || !d || !pl->params[k].governor
           || !isupper((unsigned char)*d)
           || _asn1f_is_plain_name(actual[k]))
            continue;
        dlen = strlen(d);
        for(p = in; (p = strstr(p, d)); p += dlen)
            if((p == in || !_asn1f_isident((unsigned char)p[-1]))
               && _asn1f_dot_field(in, len, p - in + dlen))
                break;
        if(!p) continue;
        memset(&fake, 0, sizeof(fake));
        fake.reference = asn1p_ref_clone(pl->params[k].governor);
        tlen = strlen(actual[k]) + 20;
        text = malloc(tlen);
        assert(text);
        snprintf(text, tlen, "{ --OBJSET-- %s}", actual[k]);
        name = NULL;
        if(fake.reference
           && !asn1p_ref_add_component(fake.reference, "&x",
                                       RLT_Amplowercase))
            name = _asn1f_hoist_text(arg, &fake, text, strlen(text),
                                     orig->_lineno, &counter);
        asn1p_ref_free(fake.reference);
        free(text);
        if(!name) return NULL;
        free(actual[k]);
        actual[k] = strdup(name);
    }

    for(k = 0; k < pl->params_count; k++)
        if(values[k] && actual[k]
           && _asn1f_text_names(in, pl->params[k].argument))
            break;
    if(k == pl->params_count || len <= 14)
        return _asn1f_subst_params(in, len, pl, actual);

    /* the text between "{ --OBJSET-- " and "}" */
    body = strndup(in + 13, len - 14);
    assert(body);
    {
        asn1p_expr_t *saved = arg->expr;
        arg->expr = NULL;
        inst = _asn1f_pset_instantiate(arg, orig, arg->mod, actual,
                                       arg->mod, body, strlen(body), 0);
        arg->expr = saved;
    }
    free(body);
    if(!inst
       || _asn1f_text_add(&out, &olen, in, 13)
       || _asn1f_text_add(&out, &olen, inst, strlen(inst))
       || _asn1f_text_add(&out, &olen, "}", 1)) {
        free(out);
        out = NULL;
    }
    free(inst);
    return out;
}

static int
_asn1f_pspec_subst_ct(arg_t *arg, asn1p_expr_t *orig, asn1p_constraint_t *ct,
                      char **actual, const char *values) {
    for(size_t i = 0; ct && i < ct->el_count; i++) {
        asn1p_constraint_t *el = ct->elements[i];
        if(_asn1f_is_objset_expr(el)) {
            char *t = _asn1f_subst_objset(arg, orig,
                (const char *)el->value->value.string.buf,
                el->value->value.string.size, actual, values);
            if(!t) return -1;
            free(el->value->value.string.buf);
            el->value->value.string.buf = (uint8_t *)t;
            el->value->value.string.size = (int)strlen(t);
        } else if(_asn1f_pspec_subst_ct(arg, orig, el, actual, values)) {
            return -1;
        }
    }
    return 0;
}

static int
_asn1f_pspec_subst_expr(arg_t *arg, asn1p_expr_t *orig, asn1p_expr_t *e,
                        char **actual, const char *values) {
    asn1p_expr_t *m;
    if(_asn1f_pspec_subst_ct(arg, orig, e->constraints, actual, values))
        return -1;
    TQ_FOR(m, &(e->members), next)
        if(_asn1f_pspec_subst_expr(arg, orig, m, actual, values)) return -1;
    return 0;
}

static int
_asn1f_has_objset_expr(const asn1p_constraint_t *ct) {
    for(size_t i = 0; ct && i < ct->el_count; i++)
        if(_asn1f_is_objset_expr(ct->elements[i])
           || _asn1f_has_objset_expr(ct->elements[i]))
            return 1;
    return 0;
}

static int
_asn1f_has_objset_expr_expr(const asn1p_expr_t *e) {
    const asn1p_expr_t *m;
    if(_asn1f_has_objset_expr(e->constraints)) return 1;
    TQ_FOR(m, &(e->members), next)
        if(_asn1f_has_objset_expr_expr(m)) return 1;
    return 0;
}

/*
 * A table constraint that is a parameter alone ({ Set }, { Set }{ @id }) of a
 * specialization whose actual parameter is not the name of an object set
 * (objects written in braces, a set expression: X.683 9.2, 9.3) holds that
 * set as a value set: the set becomes a set of the module, as the object set
 * expression does, and the constraint names it.
 */
/* a type that is a field of a class (CL.&id): its constraint is a table
 * constraint */
static int
_asn1f_is_field_type(const asn1p_expr_t *e) {
    return e->reference && e->reference->comp_count >= 2
           && e->reference->components[e->reference->comp_count - 1].name[0]
                  == '&';
}

/*
 * The actual parameter is one set which is not written by its name: an
 * instance "PS { A }" of a parameterized object set, which becomes a set of
 * the module like a union does.
 */
static int
_asn1f_is_pset_instance(arg_t *arg, const asn1p_constraint_t *ct) {
    const asn1p_value_t *cs = ct->containedSubtype;
    const asn1p_ref_t *ref;
    asn1p_module_t *saved = arg->mod;
    int ret = 0;
    if(ct->type != ACT_EL_TYPE || !cs || cs->type != ATV_TYPE
       || !cs->value.v_type->rhs_pspecs)
        return 0;
    ref = cs->value.v_type->reference;
    if(!ref) return 0;
    if(ct->module) arg->mod = ct->module;
    if(ref->comp_count == 1) {
        ret = _asn1f_find_pset(arg, arg->mod, ref->components[0].name,
                               strlen(ref->components[0].name), NULL) != NULL;
    } else if(ref->comp_count == 2) {
        asn1p_module_t *xm;
        TQ_FOR(xm, &arg->asn->modules, mod_next)
            if(!strcmp(xm->ModuleName, ref->components[0].name)) break;
        ret = xm && _asn1f_find_pset(arg, xm, ref->components[1].name,
                          strlen(ref->components[1].name), NULL) != NULL;
    }
    arg->mod = saved;
    return ret;
}

static int
_asn1f_has_valueset_crc(arg_t *arg, const asn1p_expr_t *e,
                        const asn1p_constraint_t *ct) {
    if(!_asn1f_is_field_type(e)) return 0;
    for(size_t i = 0; ct && i < ct->el_count; i++) {
        const asn1p_constraint_t *el = ct->elements[i];
        if(el->type == ACT_CA_CRC && el->el_count >= 1
           && el->elements[0]->type == ACT_EL_VALUE
           && el->elements[0]->value
           && el->elements[0]->value->type == ATV_VALUESET
           && el->elements[0]->value->value.constraint
           && (el->elements[0]->value->value.constraint->type != ACT_EL_TYPE
               || _asn1f_is_pset_instance(
                      arg, el->elements[0]->value->value.constraint)))
            return 1;
        /* "({S})" where S is "{Set.&Os}" (X.681 15) */
        if(el->type == ACT_EL_VALUE && el->value
           && el->value->type == ATV_VALUESET
           && el->value->value.constraint
           && _asn1f_takes_links(el->value->value.constraint))
            return 1;
        if(_asn1f_has_valueset_crc(arg, e, el)) return 1;
    }
    return 0;
}

static int
_asn1f_has_valueset_crc_expr(arg_t *arg, const asn1p_expr_t *e) {
    const asn1p_expr_t *m;
    if(_asn1f_has_valueset_crc(arg, e, e->constraints)) return 1;
    TQ_FOR(m, &(e->members), next)
        if(_asn1f_has_valueset_crc_expr(arg, m)) return 1;
    return 0;
}

/* The sets made for one specialization: one set for one actual parameter, so
 * that a component and the component that its {@id} names have the same set
 * (X.682 10.9). */
struct hv_cache {
    char *text[8];
    const char *name[8];
    int n;
};

static int
_asn1f_hoist_valueset_crc(arg_t *arg, asn1p_expr_t *expr,
                          asn1p_constraint_t *ct, int *counter,
                          struct hv_cache *hc) {
    int rvalue = 0;
    if(!_asn1f_is_field_type(expr)) return 0;
    for(size_t i = 0; ct && i < ct->el_count; i++) {
        asn1p_constraint_t *el = ct->elements[i];
        asn1p_constraint_t *v0;
        if((el->type == ACT_CA_CRC && el->el_count >= 1
            && (v0 = el->elements[0])->type == ACT_EL_VALUE
            && v0->value && v0->value->type == ATV_VALUESET
            && v0->value->value.constraint
            && (v0->value->value.constraint->type != ACT_EL_TYPE
                || _asn1f_is_pset_instance(arg, v0->value->value.constraint)
                || _asn1f_takes_links(v0->value->value.constraint)))
           || ((v0 = el)->type == ACT_EL_VALUE
               && v0->value && v0->value->type == ATV_VALUESET
               && v0->value->value.constraint
               && _asn1f_takes_links(v0->value->value.constraint))) {
            char *t = NULL, *name;
            size_t tl = 0;
            asn1p_ref_t *sref;
            _asn1f_text_module = arg->mod;
            _asn1f_text_arg = arg;
            _asn1f_text_field = expr->reference;
            if(_asn1f_text_add(&t, &tl, "{ ", 2)
               || _asn1f_actual_text(v0->value->value.constraint, &t, &tl)
               || _asn1f_text_add(&t, &tl, " }", 2)) {
                _asn1f_text_module = NULL;
                _asn1f_text_arg = NULL;
                free(t);
                FATAL("The actual parameter of the table constraint at line "
                      "%d is an object set that is not understood (X.683 "
                      "9.2)", el->_lineno);
                rvalue = -1;
                continue;
            }
            _asn1f_text_module = NULL;
            _asn1f_text_arg = NULL;
            name = NULL;
            for(int k = 0; k < hc->n; k++)
                if(strcmp(hc->text[k], t) == 0)
                    name = (char *)(uintptr_t)hc->name[k];
            if(name) {
                free(t);
            } else {
                name = _asn1f_hoist_text(arg, expr, t, tl, el->_lineno,
                                         counter);
                if(!name) {
                    free(t);
                    rvalue = -1;
                    continue;
                }
                if(hc->n < 8) {
                    hc->text[hc->n] = t;
                    hc->name[hc->n++] = name;
                } else {
                    free(t);
                }
            }
            sref = asn1p_ref_new(el->_lineno, arg->mod);
            asn1p_ref_add_component(sref, name, 0);
            asn1p_value_free(v0->value);
            v0->value = asn1p_value_fromref(sref, 0);
        } else if(_asn1f_hoist_valueset_crc(arg, expr, el, counter, hc)) {
            rvalue = -1;
        }
    }
    return rvalue;
}

static int
_asn1f_hoist_valueset_walk(arg_t *arg, asn1p_expr_t *expr, int *counter,
                           struct hv_cache *hc) {
    asn1p_expr_t *m;
    int rvalue = 0;
    if(_asn1f_hoist_valueset_crc(arg, expr, expr->constraints, counter, hc))
        rvalue = -1;
    TQ_FOR(m, &(expr->members), next)
        if(_asn1f_hoist_valueset_walk(arg, m, counter, hc)) rvalue = -1;
    return rvalue;
}

/*
 * A specialization (clone) of a parameterized type whose table constraints
 * have an object set expression that names a parameter of the type (X.683
 * 8.1): the actual parameters are written in the expression, which becomes a
 * set of the module, as a table constraint of a type that is not
 * parameterized does (X.682 10.3). `orig` is the parameterized type, `clone`
 * the specialization and `rhs` its actual parameters.
 */
static int
_asn1f_hoist_pspec_exprs(arg_t *arg, asn1p_expr_t *orig, asn1p_expr_t *clone,
                         asn1p_expr_t *rhs, int *counterp) {
    asn1p_paramlist_t *pl = orig->lhs_params;
    char **actual;
    char *values;
    asn1p_expr_t *a;
    int i = 0, rvalue = 0;

    if(!pl || !_asn1f_has_objset_expr_expr(clone)) return 0;
    if(orig->module != arg->mod
       && _asn1f_qualify_expr(arg, orig->module, clone, pl)) {
        FATAL("The object set expression in a table constraint of the "
              "parameterized type %s (module %s) names a parameter and is "
              "specialized in module %s: its names cannot be resolved",
              orig->Identifier, orig->module->ModuleName,
              arg->mod->ModuleName);
        return -1;
    }
    actual = calloc(pl->params_count + 1, sizeof(char *));
    assert(actual);
    values = calloc(pl->params_count + 1, 1);
    assert(values);
    TQ_FOR(a, &rhs->members, next) {
        size_t l = 0;
        if(i >= pl->params_count) break;
        if(_asn1f_pset_param_raw(arg, orig->module, &pl->params[i])
           || (a->meta_type != AMT_VALUESET && pl->params[i].argument
               && _asn1f_dummy_object(arg, orig,
                                      pl->params[i].argument) > 0)) {
            /* a value, a type or an object (X.683 9.5) */
            if(a->meta_type == AMT_VALUE && a->value
               && a->value->type == ATV_UNPARSED)
                /* an object written in braces: its notation */
                actual[i] = strndup((const char *)a->value->value.string.buf,
                                    a->value->value.string.size);
            else
                actual[i] = _asn1f_raw_actual_text(a);
            /* an object is an element of a set, as a set is */
            values[i] = _asn1f_pset_param_raw(arg, orig->module,
                                              &pl->params[i]);
        } else if(a->meta_type == AMT_VALUESET && a->constraints) {
            values[i] = _asn1f_pset_param_valueset(arg, orig->module,
                                                   &pl->params[i]);
            _asn1f_text_module = arg->mod;
            /* an object in braces of another module is read with its
             * names: its class is the governor */
            asn1p_ref_t *field = NULL;
            if(pl->params[i].governor) {
                field = asn1p_ref_clone(pl->params[i].governor);
                if(field && asn1p_ref_add_component(field, "&x",
                                                    RLT_Amplowercase)) {
                    asn1p_ref_free(field);
                    field = NULL;
                }
            }
            _asn1f_text_arg = arg;
            _asn1f_text_field = field;
            if(_asn1f_actual_text(a->constraints, &actual[i], &l)) {
                free(actual[i]);
                actual[i] = NULL;
                if(values[i]) {
                    /* a value set of a type, with ranges and the like */
                    abuf *tb = abuf_new();
                    asn1print_constraint_append(tb, a->constraints);
                    if(tb->buffer) actual[i] = strdup(tb->buffer);
                    abuf_free(tb);
                }
            }
            _asn1f_text_module = NULL;
            _asn1f_text_arg = NULL;
            _asn1f_text_field = NULL;
            asn1p_ref_free(field);
        }
        i++;
    }
    if(_asn1f_pspec_subst_expr(arg, orig, clone, actual, values)) rvalue = -1;
    for(i = 0; i < pl->params_count; i++) free(actual[i]);
    free(actual);
    free(values);
    if(rvalue) return -1;
    {
        asn1p_expr_t *saved = arg->expr;
        asn1p_expr_t *last = NULL;
        asn1p_expr_t *m;
        TQ_FOR(m, &(arg->mod->members), next) last = m;
        (void)last;
        rvalue = _asn1f_hoist_walk(arg, clone, counterp, 1);
        arg->expr = saved;
    }
    return rvalue;
}

int
asn1f_hoist_pspec(arg_t *arg, asn1p_expr_t *orig, asn1p_expr_t *clone,
                  asn1p_expr_t *rhs) {
    static int counter = 100000;
    int rvalue = _asn1f_hoist_pspec_exprs(arg, orig, clone, rhs, &counter);
    if(rvalue == 0 && orig->lhs_params
       && _asn1f_has_valueset_crc_expr(arg, clone)) {
        struct hv_cache hc;
        memset(&hc, 0, sizeof(hc));
        rvalue = _asn1f_hoist_valueset_walk(arg, clone, &counter, &hc);
        for(int i = 0; i < hc.n; i++) free(hc.text[i]);
    }
    return rvalue;
}

/*
 * The names in the body of a parameterized definition are those of its
 * module: a reference shall be assigned there or imported into it (X.680
 * 13.19, 14.4, 14.5; only the names written in an actual parameter are
 * those of the module of the actual, X.683 9.8).  Looked up later, from an
 * instance, such a name would be found in the module which uses it.
 */

struct body_names {
    arg_t *arg;
    genhash_t *known;   /* identifiers of all modules */
    genhash_t *literals;    /* syntax literals of all classes */
    genhash_t *assigned;    /* the reference names of all modules */
    genhash_t *told;    /* names already reported for this definition */
    asn1p_expr_t *def;
    asn1p_module_t *there;  /* set when an instance is made: the user */
    asn1p_expr_t *cls;  /* of def, an object or an object set */
    int failed;
    int constrained_by;     /* In the braces of CONSTRAINED BY */
    int nowhere_only;       /* only the names which nothing assigns */
    int in_table;           /* in the set of a table constraint */
};

/*
 * The messages about names which nothing assigns wait until the other checks
 * are done: where something else is refused, it says more.
 */
struct held_message {
    struct held_message *next;
    int severity;
    char text[600];
};
static struct held_message *held_first, **held_last = &held_first;

static void
_bn_hold(int severity, const char *fmt, ...) {
    struct held_message *h = calloc(1, sizeof(*h));
    va_list ap;

    if(!h) return;
    h->severity = severity;
    va_start(ap, fmt);
    vsnprintf(h->text, sizeof(h->text), fmt, ap);
    va_end(ap);
    *held_last = h;
    held_last = &h->next;
}

/* Says what was held; -1 where a name is then the reason to refuse */
int
asn1f_tell_held_names(arg_t *arg, int refused_already) {
    struct held_message *h, *next;
    int rvalue = 0;

    for(h = held_first; h; h = next) {
        next = h->next;
        if(h->severity != 1) {    /* a warning */
            arg->eh(h->severity, "%s", h->text);
        } else if(!refused_already) {
            arg->eh(h->severity, "%s", h->text);
            rvalue = -1;
        }
        free(h);
    }
    held_first = 0;
    held_last = &held_first;
    return rvalue;
}

/* Without memory the answer is never "all right" */
static void
_bn_no_memory(struct body_names *bn) {
    arg_t *arg = bn->arg;
    if(!bn->failed)
        FATAL("No memory to check the names of parameterized definitions");
    bn->failed = 1;
}

static void
_bn_add(struct body_names *bn, genhash_t *h, char *name) {
    if(!genhash_get(h, name) && genhash_add(h, name, name))
        _bn_no_memory(bn);
}

static void
_bn_add_literals(struct body_names *bn, const asn1p_wsyntx_t *syntax) {
    const asn1p_wsyntx_chunk_t *c;
    if(!syntax) return;
    TQ_FOR(c, &(syntax->chunks), next) {
        if(c->type == WC_LITERAL)
            _bn_add(bn, bn->literals, c->content.token);
        else if(c->type == WC_OPTIONALGROUP)
            _bn_add_literals(bn, c->content.syntax);
    }
}

static void _bn_add_known(struct body_names *bn, const asn1p_expr_t *e,
                          int depth);

/* Those of the types written before ":" in a value */
static void
_bn_add_of_value(struct body_names *bn, const asn1p_value_t *v) {
    if(!v || v->type != ATV_OPEN_TYPE) return;
    _bn_add_known(bn, v->value.open_type.type->value.v_type, 1);
    _bn_add_of_value(bn, v->value.open_type.value);
}

/* Those of the types written in a constraint */
static void
_bn_add_of_constraint(struct body_names *bn, const asn1p_constraint_t *ct) {
    unsigned int i;
    if(!ct) return;
    _bn_add_of_value(bn, ct->exception);
    _bn_add_of_value(bn, ct->value);
    _bn_add_of_value(bn, ct->containedSubtype);
    if(ct->containedSubtype && ct->containedSubtype->type == ATV_TYPE)
        _bn_add_known(bn, ct->containedSubtype->value.v_type, 1);
    for(i = 0; i < ct->el_count; i++)
        _bn_add_of_constraint(bn, ct->elements[i]);
}

/* Component, alternative, enumerator, named number and bit names */
static void
_bn_add_known(struct body_names *bn, const asn1p_expr_t *e, int depth) {
    const asn1p_expr_t *m;
    if(!e) return;
    _bn_add_literals(bn, e->with_syntax);
    if(depth && e->Identifier) _bn_add(bn, bn->known, e->Identifier);
    TQ_FOR(m, &(e->members), next) _bn_add_known(bn, m, depth + 1);
    _bn_add_known(bn, e->rhs_pspecs, 0);
    _bn_add_of_constraint(bn, e->constraints);
    _bn_add_of_value(bn, e->value);
    _bn_add_of_value(bn, e->marker.default_value);
    _bn_add_of_value(bn, e->exception);
}

static int
_bn_listed(const char *const *list, const char *name) {
    for(; *list; list++)
        if(!strcmp(*list, name)) return 1;
    return 0;
}

/* Is every module named in an IMPORTS there? */
int
asn1f_all_modules_there(arg_t *arg) {
    asn1p_module_t *mod, *saved = arg->mod;
    asn1p_xports_t *xp;
    int there = 1, err = errno;

    TQ_FOR(mod, &arg->asn->modules, mod_next) {
        TQ_FOR(xp, &(mod->imports), xp_next) {
            arg->mod = mod;
            if(!asn1f_lookup_module(arg, xp->fromModuleName,
                                    xp->identifier.oid))
                there = 0;
        }
    }
    arg->mod = saved;
    errno = err;
    return there;
}

/* assigned_only: a name which is assigned nowhere is left to others */
static void
_bn_check(struct body_names *bn, const char *name, int assigned_only) {
    /* X.680 12.38, and the classes of X.681 Annexes A and B */
    static const char *const reserved[] = {
        "ABSENT", "ABSTRACT-SYNTAX", "ALL", "ANY", "APPLICATION", "AUTOMATIC",
        "BEGIN", "BIT", "BMPString", "BOOLEAN", "BY", "CHARACTER", "CHOICE",
        "CLASS", "COMPONENT", "COMPONENTS", "CONSTRAINED", "CONTAINING",
        "DATE", "DATE-TIME", "DEFAULT", "DEFINED", "DEFINITIONS", "DURATION",
        "EMBEDDED", "ENCODED", "ENCODING-CONTROL", "END", "ENUMERATED",
        "EXCEPT", "EXPLICIT", "EXPORTS", "EXTENSIBILITY", "EXTERNAL", "FALSE",
        "FROM", "GeneralizedTime", "GeneralString", "GraphicString",
        "HAS", "IDENTIFIED", "PROPERTY",    /* X.681 A.2, B.2 */
        "IA5String", "IDENTIFIER", "IMPLICIT", "IMPLIED", "IMPORTS",
        "INCLUDES", "INSTANCE", "INSTRUCTIONS", "INTEGER", "INTERSECTION",
        "ISO646String", "MAX", "MIN", "MINUS-INFINITY", "NOT-A-NUMBER",
        "NULL", "NumericString", "OBJECT", "ObjectDescriptor", "OCTET", "OF",
        "OID-IRI", "OPTIONAL", "PATTERN", "PDV", "PLUS-INFINITY", "PRESENT",
        "PrintableString", "PRIVATE", "REAL", "RELATIVE-OID",
        "RELATIVE-OID-IRI", "SEQUENCE", "SET", "SETTINGS", "SIZE", "STRING",
        "SYNTAX", "T61String", "TAGS", "TeletexString", "TIME",
        "TIME-OF-DAY", "TRUE", "TYPE-IDENTIFIER", "UNION", "UNIQUE",
        "UNIVERSAL", "UniversalString", "UTCTime", "UTF8String",
        "VideotexString", "VisibleString", "WITH", 0 };
    /* identifiers of built-in types and of the X.660 name forms */
    static const char *const builtin[] = {
        "mantissa", "base", "exponent", "identification", "syntaxes",
        "abstract", "transfer", "syntax", "presentation-context-id",
        "context-negotiation", "transfer-syntax", "fixed",
        "data-value-descriptor", "data-value", "string-value",
        "direct-reference", "indirect-reference", "encoding",
        "single-ASN1-type", "octet-aligned", "arbitrary", "type-id", "value",
        "itu-t", "ccitt", "iso", "joint-iso-itu-t", "joint-iso-ccitt",
        "recommendation", "question", "administration", "network-operator",
        "identified-organization", "standard", "member-body",
        "registration-authority", "data-country",
        /* the components of the time settings (X.680 38) */
        "years", "months", "weeks", "days", "hours", "minutes", "seconds",
        "fraction", "number-of-digits", "fractional-part", 0 };
    arg_t *arg = bn->arg;
    asn1p_module_t *mod = bn->def->module;
    asn1p_xports_t *xp;
    asn1p_expr_t *tc;
    int i, nowhere;

    for(i = 0; bn->def->lhs_params
            && i < bn->def->lhs_params->params_count; i++)
        if(bn->def->lhs_params->params[i].argument
           && !strcmp(bn->def->lhs_params->params[i].argument, name))
            return;     /* X.683 8.4 */
    if(islower((unsigned char)name[0])) {
        /* one letter: a Recommendation arc */
        if(!name[1] || _bn_listed(builtin, name)) return;
    } else if(_bn_listed(reserved, name)
              || !asn1f_check_known_external_type(name)) {
        return;
    }
    /* a name assigned nowhere is left to others, but told of where it is
     * written for CONSTRAINED BY: nothing else reads that */
    nowhere = assigned_only && !genhash_get(bn->assigned, name);
    if(bn->nowhere_only) {
        /* undefined for certain: neither assigned in a module nor an
         * identifier of a type */
        if(genhash_get(bn->assigned, name) || genhash_get(bn->known, name))
            return;     /* the same test is made early by _bn_text() */
        /* warned of with the parameterized definitions */
        if(bn->constrained_by && bn->def->lhs_params) return;
        /* modules are in use which leave a table set out: warned of */
        nowhere = bn->constrained_by || bn->in_table;
    }
    /* a reference in upper case is never an identifier */
    if((islower((unsigned char)name[0]) && genhash_get(bn->known, name))
       || (nowhere && !bn->constrained_by && !bn->nowhere_only)
       || asn1f_lookup_in_module(mod, name))
        return;
    TQ_FOR(xp, &(mod->imports), xp_next) {
        TQ_FOR(tc, &(xp->xp_members), next) {
            if(!strcmp(tc->Identifier, name)) return;
        }
    }
    if(genhash_get(bn->told, name)) return;
    if(nowhere) {
        /* one warning; a later use may still refuse the name */
        char *key = malloc(strlen(name) + 2);
        if(key) sprintf(key, "?%s", name);
        if(!key || genhash_get(bn->told, key)
           || genhash_add(bn->told, key, key)) {
            free(key);
            return;
        }
        arg->mod = mod;
        WARNING("\"%s\" in %s of %s\"%s\" at line %d of "
                "module \"%s\" is not defined (X.680 14.4)",
                name, bn->in_table ? "the table constraint" : "CONSTRAINED BY",
                bn->def->lhs_params ? "the parameterized definition " : "",
                bn->def->Identifier, bn->def->_lineno, mod->ModuleName);
        return;
    }
    {
        char *key = strdup(name);
        if(!key || genhash_add(bn->told, key, key)) {
            free(key);
            _bn_no_memory(bn);
        }
    }
    bn->failed = 1;
    arg->mod = mod;
    FATAL("\"%s\" in %s\"%s\" at line %d of module \"%s\" is neither "
          "defined in that module nor imported into it (X.680 14.4)",
          name, bn->def->lhs_params ? "the parameterized definition " : "",
          bn->def->Identifier, bn->def->_lineno, mod->ModuleName);
}

/*
 * A name in braces which are those of an OBJECT IDENTIFIER value, where it
 * may be a NameForm (X.680 32.3): no comma, and a number or a root arc.
 */
static int
_bn_name_form(const char *t, size_t len, size_t at) {
    static const char *const roots[] = { "itu-t", "ccitt", "iso",
        "joint-iso-itu-t", "joint-iso-ccitt", 0 };
    size_t i = at, j;
    int depth = 0, arc = 0;

    while(i && !(t[i - 1] == '{' && !depth)) {
        i--;
        if(t[i] == '}') depth++;
        else if(t[i] == '{') depth--;
    }
    if(!i) return 0;
    for(depth = 0; i < len && !(t[i] == '}' && !depth); i = j > i ? j : i + 1) {
        j = _asn1f_lex_end(t, len, i);
        if(j != i) continue;
        if(t[i] == '{') depth++;
        else if(t[i] == '}') depth--;
        else if(t[i] == ',' && !depth) return 0;
        if(!isalnum((unsigned char)t[i])) continue;
        for(j = i + 1; j < len && _asn1f_isident((unsigned char)t[j]); j++) ;
        /* a literal of a class syntax: braces of an object */
        if(isupper((unsigned char)t[i]) && (j >= len || t[j] != '.'))
            return 0;
        if(isdigit((unsigned char)t[i])) arc = 1;
        for(int r = 0; roots[r]; r++)
            if(strlen(roots[r]) == j - i && !memcmp(roots[r], t + i, j - i))
                arc = 1;
    }
    return arc;
}

static void
_bn_ref(struct body_names *bn, const asn1p_ref_t *ref) {
    if(bn->there || !ref || !ref->comp_count || ref->via_module) return;
    /* "M.name" (X.680 14.5); "CL.&f" and "obj.&f" name the first */
    if(ref->comp_count > 1 && ref->components[1].name[0] != '&') return;
    if(!isalpha((unsigned char)ref->components[0].name[0])) return;
    _bn_check(bn, ref->components[0].name, 0);
}

/*
 * Whether the upper-case word is a literal of a class syntax. Where the text
 * follows the syntax the walk tells (where). Elsewhere a literal of another
 * class hides only a name which is assigned nowhere.
 */
static int
_bn_literal(struct body_names *bn, const char *name, int where) {
    if(where == LW_LITERAL) return 1;
    if(!genhash_get(bn->literals, name)) return 0;
    if(!genhash_get(bn->assigned, name)) return 1;
    if(where == LW_SETTING) return 0;
    return !bn->cls || _asn1f_syntax_has(bn->cls->with_syntax, name);
}

/* The names in a text which is not read yet */
static void
_bn_text(struct body_names *bn, const char *t, size_t len) {
    size_t i, j, k;
    int brackets = 0;
    char *copy = malloc(len + 1);
    uint8_t *where = calloc(1, len + 1);    /* literals and settings */

    if(!copy || !where) {
        free(copy);
        free(where);
        _bn_no_memory(bn);
        return;
    }
    memcpy(copy, t, len);
    copy[len] = 0;
    /* a comment may be written against a word (X.680 12.6) */
    for(i = 0; i < len; i = j > i ? j : i + 1) {
        j = _asn1f_lex_end(t, len, i);
        if(j > i && (t[i] == '-' || t[i] == '/')) memset(copy + i, ' ', j - i);
    }
    t = copy;
    if(bn->cls && bn->cls->with_syntax)
        _asn1f_find_literals(bn->arg, bn->cls,
            (const uint8_t *)t, (const uint8_t *)t, (const uint8_t *)t + len,
            where, 0);

    for(i = 0; i < len; i = j) {
        j = _asn1f_lex_end(t, len, i);
        if(j != i) continue;
        j = i + 1;
        if(t[i] == '[') brackets++;
        else if(t[i] == ']' && brackets) brackets--;
        if(!isalnum((unsigned char)t[i])) continue;
        while(j < len && _asn1f_isident((unsigned char)t[j])) j++;
        /* the content of an XMLValue (X.680 16.11) */
        for(k = i; k && isspace((unsigned char)t[k - 1]); k--) ;
        if(k && t[k - 1] == '>') continue;
        /* "'0A'H" is one item */
        if(!isalpha((unsigned char)t[i]) || j - i >= 256
           || (i && t[i - 1] == '\''))
            continue;
        /* "@a", "&f", "<tag>", and what follows "M." or "@." */
        if(i && (t[i - 1] == '@' || t[i - 1] == '&' || t[i - 1] == '<'
                 || (t[i - 1] == '/' && i > 1 && t[i - 2] == '<')
                 || (t[i - 1] == '.' && (i < 2 || t[i - 2] != '.'))))
            continue;
        k = _asn1f_space_end(t, len, j);
        if(k < len && t[k] == '.' && k + 1 < len && t[k + 1] != '.'
           && t[k + 1] != '&')
            continue;   /* the module of "M.name" */
        /* tag classes and encoding instructions in "[ ]" */
        if(brackets && isupper((unsigned char)t[i])) continue;
        /* "name : Value", "name < Type", "name(1)" are identifiers */
        if(islower((unsigned char)t[i]) && k < len
           && (t[k] == ':' || t[k] == '('
               || (t[k] == '<' && k + 1 < len && t[k + 1] != '.')))
            continue;
        if(bn->nowhere_only) {
            /* the tests below look through the text: only where needed */
            char word[256];
            memcpy(word, t + i, j - i);
            word[j - i] = 0;
            if(genhash_get(bn->assigned, word)
               || genhash_get(bn->known, word)
               || (islower((unsigned char)t[i]) && _bn_name_form(t, len, i)))
                continue;
        }
        /* declared by a type written in this text */
        if(islower((unsigned char)t[i])
           && _asn1f_declares(t, len, t + i, j - i, 0))
            continue;
        {
            char name[256];
            memcpy(name, t + i, j - i);
            name[j - i] = 0;
            if(isupper((unsigned char)t[i])
               && _bn_literal(bn, name, where[i]))
                continue;
            if(!bn->there) {
                _bn_check(bn, name, !bn->cls);
            } else if(islower((unsigned char)name[0])
                      && !_asn1f_is_dummy_name(bn->def->lhs_params, name)) {
                for(k = i; k >= 7 && memcmp(t + k - 7, "DEFAULT", 7); k--) ;
                _asn1f_tell_taken(bn->arg, bn->def,
                    bn->def->module, bn->there, where, t, len, i, j,
                    k >= 7 ? k - 7 : i, name);
            }
        }
    }
    free(copy);
    free(where);
}

static asn1p_expr_t *_bn_class_of(arg_t *arg, asn1p_module_t *mod,
                                 const asn1p_ref_t *ref);
static void _bn_expr(struct body_names *bn, const asn1p_expr_t *e);
static void _bn_constraint(struct body_names *bn, const asn1p_constraint_t *ct);

static void
_bn_value(struct body_names *bn, const asn1p_value_t *v) {
    if(!v) return;
    switch(v->type) {
    case ATV_TYPE:
        _bn_expr(bn, v->value.v_type);
        break;
    case ATV_REFERENCED:
        _bn_ref(bn, v->value.reference);
        if(v->pspecs) _bn_expr(bn, v->pspecs);
        break;
    case ATV_UNPARSED:
        _bn_text(bn, (const char *)v->value.string.buf, v->value.string.size);
        break;
    case ATV_VALUESET:
        _bn_constraint(bn, v->value.constraint);
        break;
    case ATV_CHOICE_IDENTIFIER:
        _bn_value(bn, v->value.choice_identifier.value);
        break;
    case ATV_CONTAINING:
        _bn_value(bn, v->value.v_value);
        break;
    case ATV_OPEN_TYPE:
        _bn_value(bn, v->value.open_type.type);
        _bn_value(bn, v->value.open_type.value);
        break;
    default:
        break;
    }
}

/* component: an element of WITH COMPONENTS, whose value is its name */
static void
_bn_element(struct body_names *bn, const asn1p_constraint_t *ct,
            int component) {
    unsigned int i;
    if(!ct) return;
    _bn_value(bn, ct->containedSubtype);
    _bn_value(bn, ct->exception);
    if(!component) {
        /* "{ {...} }" of a table constraint has the form too, marked */
        int ctdby = ct->type == ACT_CT_CTDBY && ct->value
            && ct->value->type == ATV_UNPARSED
            && strncmp((const char *)ct->value->value.string.buf,
                       "{ --OBJSET--", 12);
        bn->constrained_by += ctdby;
        _bn_value(bn, ct->value);
        bn->constrained_by -= ctdby;
    }
    _bn_value(bn, ct->encoding);
    _bn_value(bn, ct->range_start);
    _bn_value(bn, ct->range_stop);
    bn->in_table += ct->type == ACT_CA_CRC;
    for(i = 0; i < ct->el_count; i++)
        _bn_element(bn, ct->elements[i], ct->type == ACT_CT_WCOMPS);
    bn->in_table -= ct->type == ACT_CA_CRC;
}

static void
_bn_constraint(struct body_names *bn, const asn1p_constraint_t *ct) {
    _bn_element(bn, ct, 0);
}

static void
_bn_expr(struct body_names *bn, const asn1p_expr_t *e) {
    const asn1p_expr_t *m;
    asn1p_expr_t *cls;
    if(!e) return;
    cls = bn->cls;
    /* what is written after "CL.&f" is for objects of CL */
    if(bn->there && e->reference && e->reference->comp_count == 2
       && e->reference->components[1].name[0] == '&') {
        asn1p_ref_t first = *e->reference;
        first.comp_count = 1;
        bn->cls = _bn_class_of(bn->arg, bn->def->module, &first);
    }
    _bn_ref(bn, e->reference);
    _bn_constraint(bn, e->constraints);
    /* a value of these types may name arcs (X.680 32.3, 33.3) */
    if(!bn->nowhere_only
       || (e->expr_type != ASN_BASIC_OBJECT_IDENTIFIER
           && e->expr_type != ASN_BASIC_RELATIVE_OID)) {
        _bn_value(bn, e->value);
        _bn_value(bn, e->marker.default_value);
    }
    _bn_value(bn, e->exception);
    _bn_value(bn, e->tag.number_ref);
    TQ_FOR(m, &(e->members), next) _bn_expr(bn, m);
    _bn_expr(bn, e->rhs_pspecs);
    bn->cls = cls;
}

/* The class of expr, an information object or object set assignment */
static asn1p_expr_t *
_bn_class_of(arg_t *arg, asn1p_module_t *mod, const asn1p_ref_t *ref) {
    for(int hops = 0; ref && ref->comp_count && hops < 8; hops++) {
        asn1p_expr_t *cls = _asn1f_quiet_lookup(arg, mod,
            ref->components[ref->comp_count - 1].name, 0);
        if(!cls) return 0;
        if(cls->expr_type == A1TC_CLASSDEF) return cls;
        if(cls->module) mod = cls->module;
        ref = cls->reference;
    }
    return 0;
}

int
asn1f_check_body_names(arg_t *arg) {
    struct body_names bn;
    asn1p_module_t *mod, *saved_mod = arg->mod;
    asn1p_expr_t *saved_expr = arg->expr;
    asn1p_expr_t *expr;
    arg_t held, *held_origin = arg;
    int i, passes, failed = 0;

    memset(&bn, 0, sizeof(bn));
    bn.arg = arg;
    bn.known = genhash_new(cmpf_string, hashf_string, NULL, NULL);
    bn.literals = genhash_new(cmpf_string, hashf_string, NULL, NULL);
    bn.assigned = genhash_new(cmpf_string, hashf_string, NULL, NULL);
    if(!bn.known || !bn.literals || !bn.assigned) {
        _bn_no_memory(&bn);
    } else {
        TQ_FOR(mod, &arg->asn->modules, mod_next) {
            TQ_FOR(expr, &mod->members, next) {
                _bn_add_known(&bn, expr, 0);
                if(expr->Identifier)
                    _bn_add(&bn, bn.assigned, expr->Identifier);
            }
        }
    }

    /*
     * First the parameterized definitions; then every definition, for the
     * names which nothing anywhere assigns. With a module missing, its
     * names are not known: the second pass says nothing then.
     */
    passes = asn1f_all_modules_there(arg) ? 2 : 1;
    for(bn.nowhere_only = 0; bn.nowhere_only < passes; bn.nowhere_only++) {
    if(bn.nowhere_only) {
        failed = bn.failed;
        held = *arg;
        held.eh = _bn_hold;
        bn.arg = &held;
        arg = &held;
    }
    TQ_FOR(mod, &arg->asn->modules, mod_next) {
        if((mod->_tags & MT_STANDARD_MODULE) || !bn.known || !bn.literals
           || !bn.assigned || (bn.nowhere_only && bn.failed))
            continue;
        TQ_FOR(expr, &mod->members, next) {
            if(!expr->lhs_params && !bn.nowhere_only) continue;
            bn.told = genhash_new(cmpf_string, hashf_string, free, NULL);
            if(!bn.told) {
                _bn_no_memory(&bn);
                break;
            }
            bn.def = arg->expr = expr;
            arg->mod = mod;
            bn.cls = _bn_class_of(arg, mod, expr->reference);
            _bn_expr(&bn, expr);
            for(i = 0; expr->lhs_params
                    && i < expr->lhs_params->params_count; i++) {
                const asn1p_expr_t *g = expr->lhs_params->params[i].governor_expr;
                if(g) _bn_constraint(&bn, g->constraints);
            }
            genhash_destroy(bn.told);
        }
    }
    }
    if(bn.nowhere_only > 1) {
        bn.failed = failed;
        arg = bn.arg = held_origin;
    }
    if(bn.known) genhash_destroy(bn.known);
    if(bn.literals) genhash_destroy(bn.literals);
    if(bn.assigned) genhash_destroy(bn.assigned);
    arg->mod = saved_mod;
    arg->expr = saved_expr;
    return bn.failed ? -1 : 0;
}

/* An instance of def is being made for the module "there" */
void
asn1f_tell_body_names(arg_t *arg, asn1p_expr_t *def, asn1p_module_t *there) {
    struct body_names bn;
    arg_t told;

    if(!def->module || !there || def->module == there
       || (def->module->_tags & MT_STANDARD_MODULE))
        return;
    memset(&bn, 0, sizeof(bn));
    /* an instance which is made by a lookup without messages is made
     * once: its names are told all the same */
    told = *arg;
    if(!told.eh) told.eh = a1f_replace_me_with_proper_interface_arg.eh;
    bn.arg = &told;
    bn.def = def;
    bn.there = there;
    bn.cls = _bn_class_of(arg, def->module, def->reference);
    /* only _bn_text() asks: no literal is a name in lower case */
    bn.literals = genhash_new(cmpf_string, hashf_string, NULL, NULL);
    if(!bn.literals) {
        _bn_no_memory(&bn);
        return;
    }
    _bn_expr(&bn, def);
    genhash_destroy(bn.literals);
}
