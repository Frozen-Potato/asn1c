/*
 * Don't look into this file. First, because it's a mess, and second, because
 * it's a brain of the compiler, and you don't wanna mess with brains do you? ;)
 */
#include <stdarg.h>
#include <genhash.h>
#include <math.h>	/* HUGE_VAL */
#include <ctype.h>
#include "asn1c_internal.h"
#include "asn1c_C.h"
#include "asn1c_constraint.h"
#include "asn1c_out.h"
#include "asn1c_misc.h"
#include "asn1c_ioc.h"
#include "asn1c_predefined.h"
#include "asn1c_naming.h"
#include <asn1print.h>
#include <asn1fix_crange.h>	/* constraint groker from libasn1fix */
#include <asn1fix_export.h>	/* other exportables from libasn1fix */
#include <asn1fix_compat.h>	/* asn1f_same_type() */
#include <asn1parser.h>

typedef struct tag2el_s {
	struct asn1p_type_tag_s el_tag;
	int el_no;
	int toff_first;
	int toff_last;
	asn1p_expr_t *from_expr;
} tag2el_t;

typedef enum fte {
	FTE_ALLTAGS,
	FTE_CANONICAL_XER,
} fte_e;
/* DATE, TIME-OF-DAY, DATE-TIME and DURATION (X.680 38.4), held as text */
#define	IS_USEFUL_TIME(t)	((t) >= ASN_BASIC_TIME && (t) <= ASN_BASIC_DURATION)

static int _fill_tag2el_map(arg_t *arg, tag2el_t **tag2el, int *count, int el_no, fte_e flags);
static int _add_tag2el_member(arg_t *arg, tag2el_t **tag2el, int *count, int el_no, fte_e flags);

enum onc_flags {
	ONC_noflags		= 0x00,
	ONC_avoid_keywords	= 0x01,
	ONC_force_compound_name	= 0x02,
};
static int out_name_chain(arg_t *arg, enum onc_flags);
static int asn1c_lang_C_type_SEQUENCE_def(
    arg_t *arg, asn1c_ioc_table_and_objset_t *);
static int asn1c_lang_C_type_SET_def(arg_t *arg, asn1c_ioc_table_and_objset_t *opt_ioc);
static int asn1c_lang_C_type_CHOICE_def(arg_t *arg);
static ssize_t member_key_column(arg_t *arg, asn1p_expr_t *expr,
    asn1c_ioc_table_and_objset_t *opt_ioc);
static ssize_t member_draw_column(arg_t *arg, asn1p_expr_t *expr,
    asn1c_ioc_table_and_objset_t *opt_ioc);
static asn1c_ioc_table_and_objset_t member_own_table(arg_t *arg,
    asn1p_expr_t *v);
static int emit_member_own_table(arg_t *arg, asn1p_expr_t *v);
static unsigned predefined_identification(arg_t *arg, asn1p_expr_t *expr, asn1c_predefined_t *info);
static int asn1c_inline_predefined(arg_t *arg, asn1p_expr_t *expr);

/*
 * The copy of a class field's type which is being written for a member
 * (asn1c_lang_C_type_REFERENCE()), and that member: the constraints of the
 * member are not on the copy.
 */
static const asn1p_expr_t *predefined_copy;
static asn1p_expr_t *predefined_member;
static asn1p_expr_t *table_check_holder(arg_t *arg, asn1p_expr_t *expr);
static const char *named_value_field(arg_t *arg, asn1p_expr_t *expr);
static const char *written_value_field(arg_t *arg, asn1p_expr_t *expr);
static void emit_table_key_function(arg_t *arg, const char *name,
    const char *suffix, int member_index, const char *base_fn,
    asn1p_expr_t *objset, ssize_t key_column, asn1p_expr_t *memb);
static int asn1c_lang_C_type_SEx_OF_def(arg_t *arg, int seq_of);
static int asn1c_lang_C_OpenType(arg_t *arg, asn1c_ioc_table_and_objset_t *opt_ioc, const char *column_name);
static int open_type_raw_default(const asn1p_expr_t *expr);
static int check_written_default(arg_t *arg, asn1p_expr_t *memb);
static int written_in_part(const asn1p_expr_t *type);
#define	DEFAULT_NOT_IN_SET                                                \
	"The DEFAULT of \"%s\" at line %d does not satisfy its table "     \
	"constraint: no object of the set gives a type which has this "    \
	"value (X.682 10.6 a)%s%s"
static int try_inline_raw_default(arg_t *arg, asn1p_expr_t *expr, int out);
static int emit_open_type_default(arg_t *arg, asn1p_expr_t *choice,
                                  const asn1p_ioc_table_t *ioct);
static int _print_tag(arg_t *arg, struct asn1p_type_tag_s *tag_p);
static int compute_extensions_start(asn1p_expr_t *expr);
static int expr_break_recursion(arg_t *arg, asn1p_expr_t *expr);
static int expr_as_xmlvaluelist(arg_t *arg, asn1p_expr_t *expr);
static int expr_elements_count(arg_t *arg, asn1p_expr_t *expr);
static asn1p_expr_t *class_field_own_type(arg_t *arg, asn1p_expr_t *memb);
static int class_field_copy_index(arg_t *arg, asn1p_expr_t *memb, asn1p_expr_t *fe);
static int class_field_copy_defines_names(const asn1p_expr_t *e);
static void all_defs_global_unique(arg_t *arg);
static int choice_has_unknown_alt(arg_t *arg, asn1p_expr_t *expr);
static int emit_single_member_OER_constraint_value(arg_t *arg, asn1p_expr_type_e etype, asn1cnst_range_t *range);
static int emit_single_member_OER_constraint_size(arg_t *arg, asn1cnst_range_t *range);
static int emit_single_member_PER_constraint(arg_t *arg, asn1cnst_range_t *range, int juscountvalues, const char *type);
static int emit_member_OER_constraints(arg_t *arg, asn1p_expr_t *expr, const char *pfx);
static int emit_member_PER_constraints(arg_t *arg, asn1p_expr_t *expr, const char *pfx);
static int emit_member_JER_constraints(arg_t *arg, asn1p_expr_t *expr, const char *pfx);
static int jer_fixed_bit_string_size(arg_t *arg, asn1p_expr_t *expr, long long *size);
static int jer_real_base_flag(arg_t *arg, asn1p_expr_t *expr);
static const asn1p_constraint_t *real_base_ct(const asn1p_expr_t *expr);
static int real_mixed(arg_t *arg, asn1p_expr_t *expr);
static void emit_real_base10_values(arg_t *arg, asn1p_expr_t *expr);
static const asn1p_constraint_t *real_expanded_ct(arg_t *arg,
	asn1p_expr_t *ctx, const asn1p_constraint_t *ct);

/*
 * The member tables of a constructed type which constraints on references to it
 * need (asn1c_mark_outer_real_base()).
 */
typedef struct {
	asn1p_expr_t *member;
	asn1p_constraint_t *outer;	/* of a REAL member, or NULL */
	int child;		/* the table of a member of constructed type */
	int desc_index;		/* of its second descriptor */
} real_override_t;
typedef struct {
	real_override_t *ovr;
	size_t n;
} real_table_t;
typedef struct {
	real_table_t *table;	/* variant k is table[k - 1] */
	int count;
} real_tables_t;

/* The object set table of the members, for the tables made in emit_type_DEF() */
static asn1c_ioc_table_and_objset_t *real_tables_ioc;
static int emit_real_tables(arg_t *arg, asn1p_expr_t *expr);
/* The specifics of the SEQUENCE being emitted, for those of its other tables */
static struct {
	int tag2el_count, roms_count, aoms_count, first_extension;
} real_tail_spec;
/* Give the copy of a type the marks and tables of its REAL components */
static void real_mark_copy(arg_t *arg, asn1p_expr_t *copy,
		const asn1p_expr_t *user);
/* The index of another descriptor of a member typed by a class field, while
 * emit_real_tables() makes it */
static int real_desc_copy;
static asn1p_expr_t *real_class_field(arg_t *arg, asn1p_expr_t *m);
/* Set while they are made: what their entries name is written already */
static int real_table_emitting;
static int real_constraint_base2_only(arg_t *arg, asn1p_expr_t *expr,
		const asn1p_constraint_t *ct);
static int is_object_cell_type(const asn1p_expr_t *expr);
static const char *open_type_alt_type_name(const asn1p_expr_t *expr);
static const char *builtin_xml_name(arg_t *arg, asn1p_expr_t *expr);
static int is_instance_type(arg_t *arg, const asn1p_expr_t *expr);
static void mark_optional_additions(asn1p_expr_t *type);
static int is_relation_open_type(arg_t *arg, asn1p_expr_t *expr);
static char *relation_type_cases(arg_t *arg, asn1p_expr_t *expr,
    asn1c_ioc_table_and_objset_t *ioc);
static void emit_relation_type_check(arg_t *arg, const char *cases);
static int emit_member_table(arg_t *arg, asn1p_expr_t *expr,
                             asn1c_ioc_table_and_objset_t *);
static int emit_tag2member_map(arg_t *arg, tag2el_t *tag2el, int tag2el_count, const char *opt_modifier);
static int emit_include_dependencies(arg_t *arg);
static asn1p_expr_t *terminal_structable(arg_t *arg, asn1p_expr_t *expr);
static int expr_defined_recursively(arg_t *arg, asn1p_expr_t *expr);
static asn1p_expr_type_e expr_get_type(arg_t *arg, asn1p_expr_t *expr);
/*
 * The identifier of a scalar element of SEQUENCE OF / SET OF is taken off the
 * expression when its type is written out. A DEFAULT converted after that
 * needs it (X.680 26.12, and it is the element's XML tag).
 */
static struct element_name { const asn1p_expr_t *el; char *name; } *element_names;
static size_t element_names_n;

static void
remember_element_name(const asn1p_expr_t *el, const char *name) {
	struct element_name *a = realloc(element_names,
		(element_names_n + 1) * sizeof(*a));
	if(!a) return;
	element_names = a;
	a[element_names_n].el = el;
	if((a[element_names_n].name = strdup(name))) element_names_n++;
}

/* The identifier the specification gives the element, or NULL */
static const char *
element_identifier(const asn1p_expr_t *el) {
	size_t i;
	if(el->Identifier && !(el->_anonymous_type
			&& !strcmp(el->Identifier, "Member")))
		return el->Identifier;
	for(i = 0; i < element_names_n; i++)
		if(element_names[i].el == el) return element_names[i].name;
	return NULL;
}

static int try_inline_default(arg_t *arg, asn1p_expr_t *expr, int out);
static int try_inline_null_default(arg_t *arg, asn1p_expr_t *expr, int out);
static int try_inline_real_default(arg_t *arg, asn1p_expr_t *expr, int out);
static int *compute_canonical_members_order(arg_t *arg, int el_count);

/*
 * An anonymous constructed type (an inline SEQUENCE OF / SET OF element, ...)
 * is emitted as a typedef into the forward definitions stream, and its name
 * is then written into the enclosing declaration. When such a type occurs
 * inside another one that is itself still being written to that stream
 * (SEQUENCE OF SEQUENCE OF SEQUENCE {...}), the inner typedef must be
 * complete before the text of the outer one: the stream is stashed while the
 * type is written and put back in the right order by anon_typedef_end().
 */
typedef struct {
	TQ_HEAD(out_chunk_t) stash;
	int nested;
	int indent_level;
	int indented;
} anon_typedef_t;

static void
anon_typedef_begin(arg_t *arg, anon_typedef_t *at, int saved_target) {
	struct compiler_stream_destination_s *dst =
		&arg->target->destination[OT_FWD_DEFS];

	at->nested = (saved_target == OT_FWD_DEFS);
	at->indent_level = dst->indent_level;
	at->indented = dst->indented;
	TQ_MOVE(&at->stash, &dst->chunks);
	if(at->nested) {
		dst->indent_level = 0;
		dst->indented = 0;
	}
	arg->target->target = OT_FWD_DEFS;
}

static void
anon_typedef_end(arg_t *arg, anon_typedef_t *at) {
	struct compiler_stream_destination_s *dst =
		&arg->target->destination[OT_FWD_DEFS];
	TQ_HEAD(out_chunk_t) own;

	TQ_MOVE(&own, &dst->chunks);
	if(at->nested) {
		/* The enclosing text goes after this complete typedef. */
		TQ_CONCAT(&own, &at->stash, next);
		TQ_MOVE(&dst->chunks, &own);
		dst->indent_level = at->indent_level;
		dst->indented = at->indented;
	} else {
		TQ_CONCAT(&at->stash, &own, next);
		TQ_MOVE(&dst->chunks, &at->stash);
	}
}

enum tvm_compat {
	_TVM_SAME	= 0,	/* tags and all_tags are same */
	_TVM_SUBSET	= 1,	/* tags are subset of all_tags */
	_TVM_DIFFERENT	= 2,	/* tags and all_tags are different */
};
static enum tvm_compat emit_tags_vectors(arg_t *arg, asn1p_expr_t *expr, int *tc, int *atc);

enum etd_spec {
	ETD_NO_SPECIFICS,
	ETD_HAS_SPECIFICS
};
static const char *named_type_skeleton(arg_t *arg, asn1p_expr_t *expr,
				       asn1p_expr_t *terminal);
static char *name_copy(const char *name);
static void name_set(char **place, const char *name);
static int emit_type_DEF(arg_t *arg, asn1p_expr_t *expr, enum tvm_compat tv_mode, int tags_count, int all_tags_count, int elements_count, enum etd_spec);
static int expr_is_ext_group(const asn1p_expr_t *e);
static asn1p_expr_t *class_field_own_type(arg_t *arg, asn1p_expr_t *memb);
static int open_type_alt_defines_names(const asn1p_expr_t *e);
static int expr_is_link(const asn1p_expr_t *expr);
/* The selector of a further component relation is being made: its number
 * (from 1), else 0, and the name it got */
static int further_selector;
static char *further_selector_name;
/* The key of the selected rows made with the last selector, when the types of
 * several rows are permitted (X.682 10.19), and the further checks which it
 * takes along */
static char *rows_key_name;
static char *rows_checks_name;
/* A type is generated from a copy of it, which has no lists of its own */
static const asn1p_expr_t *tables_clone, *tables_origin;
#define	FURTHER_MAX	32
static size_t further_value_sets(arg_t *arg, asn1p_expr_t *expr,
    asn1p_expr_t **sets, ssize_t *cols);
static void draw_from_closed_set(arg_t *arg, asn1p_expr_t *expr,
    asn1c_ioc_table_and_objset_t *tao, ssize_t *column);

#define	C99_MODE	(!(arg->flags & A1C_NO_C99))
#define	UNNAMED_UNIONS	(arg->flags & A1C_UNNAMED_UNIONS)
#define	HIDE_INNER_DEFS	(arg->embed && !(arg->flags & A1C_ALL_DEFS_GLOBAL))

#define	PCTX_DEF INDENTED(		\
	if(expr_is_link(expr)) {	\
		OUT("\n");		\
		OUT("/* The structure that holds this one (set by the decoders) */\n");	\
		OUT("const void *_asn_outer;\n");	\
	}				\
	OUT("\n");			\
	OUT("/* Context for parsing across buffer boundaries */\n");	\
	OUT("asn_struct_ctx_t _asn_ctx;\n"));


#define	DEPENDENCIES	do {						\
	emit_include_dependencies(arg);					\
	if(expr->expr_type == ASN_CONSTR_SET_OF)			\
		GEN_INCLUDE_STD("asn_SET_OF");				\
	if(expr->expr_type == ASN_CONSTR_SEQUENCE_OF)			\
		GEN_INCLUDE_STD("asn_SEQUENCE_OF");			\
} while(0)

/* MKID_safe() without checking for reserved keywords */
#define	MKID(expr)	(asn1c_make_identifier(AMI_USE_PREFIX, expr, 0))
#define	MKID_safe(expr)	(asn1c_make_identifier(AMI_CHECK_RESERVED, expr, 0))

int
asn1c_lang_C_type_REAL(arg_t *arg) {
	return asn1c_lang_C_type_SIMPLE_TYPE(arg);
}

struct value2enum {
	asn1c_integer_t	 value;
	const char	*name;
	int		 idx;
	int		 add;	/* an addition, after the extension marker */
};
static int compar_enumMap_byName(const void *ap, const void *bp) {
	const struct value2enum *a = (const struct value2enum *)ap;
	const struct value2enum *b = (const struct value2enum *)bp;
	return strcmp(a->name, b->name);
}
static int compar_enumMap_byValue(const void *ap, const void *bp) {
	const struct value2enum *a = (const struct value2enum *)ap;
	const struct value2enum *b = (const struct value2enum *)bp;
	/*
	 * The root, sorted by value, then the additions, sorted by value: the
	 * PER index of an item is its position in its own group (X.691 14.1).
	 */
	if(a->add != b->add)
		return a->add < b->add ? -1 : 1;
	if(a->value < b->value)
		return -1;
	else if(a->value == b->value)
		return 0;
	return 1;
}

/* A named number that has a C enum constant: INT64_MIN..UINT64_MAX */
static int
value_fits_c_enum(asn1c_integer_t v) {
	if(sizeof(v) <= 8)
		return 1;
	if(v < 0)
		return v >= (asn1c_integer_t)(-9223372036854775807LL - 1);
	return v <= (asn1c_integer_t)18446744073709551615ULL;
}

/* A value that fits asn_int_t, the native integer of the run time */
static int
value_fits_int64(asn1c_integer_t v) {
	if(sizeof(v) <= 8)
		return 1;
	return v >= (asn1c_integer_t)(-9223372036854775807LL - 1)
	    && v <= (asn1c_integer_t)9223372036854775807LL;
}

/*
 * Text of the specification inside a C comment: a string may hold the
 * beginning or the end of one, whose two characters are written apart.
 */
static void
out_comment_text(arg_t *arg, const char *t) {
	for(; *t; t++) {
		OUT("%c", *t);
		if((*t == '*' && t[1] == '/') || (*t == '/' && t[1] == '*'))
			OUT(" ");
	}
}

int
asn1c_lang_C_type_common_INTEGER(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *v;
	int el_count = expr_elements_count(arg, expr);
	struct value2enum *v2e;
	int map_extensions = (expr->expr_type == ASN_BASIC_INTEGER);
	int eidx;
	int saved_target = arg->target->target;

	v2e = calloc(el_count + 1, sizeof(*v2e));
	assert(v2e);

	/*
	 * For all ENUMERATED types and for those INTEGER types which
	 * have identifiers, print out an enumeration table.
	 */
	if(expr->expr_type == ASN_BASIC_ENUMERATED || el_count) {
		int enum_count = 0;	/* members that have a C enum constant */
		extern const asn1p_expr_t *asn1c_checked_constants[2];
		int constants_fit = 1;
		int enum_seen = 0;
		int is_enumerated = (expr->expr_type == ASN_BASIC_ENUMERATED);
		eidx = 0;
		/*
		 * X.680 19.1 allows any integer value for a named number, but
		 * the C constant of an INTEGER's identifier has to be a
		 * 64-bit one. A named number of an INTEGER beyond that range
		 * has no C constant: it is listed in a comment instead.
		 */
		/*
		 * The value of an ENUMERATED item is kept in a native
		 * 64-bit integer (asn_int_t) by the run time: a value beyond
		 * it cannot be represented, so it is refused (X.680 20.2
		 * allows it).
		 */
		if(is_enumerated) TQ_FOR(v, &(expr->members), next) {
			if(v->expr_type == A1TC_UNIVERVAL
			&& !value_fits_int64(v->value->value.v_integer)) {
				FATAL("%s: ENUMERATED %s: item %s(%s) at line %d "
					"is outside the 64-bit range that the "
					"C run time represents (INT64_MIN..INT64_MAX)",
					expr->module->ModuleName,
					expr->Identifier, v->Identifier,
					asn1p_itoa(v->value->value.v_integer),
					v->_lineno);
				return -1;
			}
		}
		TQ_FOR(v, &(expr->members), next) {
			if(v->expr_type == A1TC_UNIVERVAL
			&& (v->value->value.v_integer < -2147483647 - 1
			    || v->value->value.v_integer > 2147483647))
				constants_fit = 0;
			if(v->expr_type == A1TC_UNIVERVAL
			&& (is_enumerated
			    || value_fits_c_enum(v->value->value.v_integer)))
				enum_count++;
		}
		REDIR(OT_DEPS);
		if(enum_count || is_enumerated)
			OUT("typedef %s {\n", c_name(arg).members_enum);
		/* c_member_name also reserves each name. Keep that call in
		 * order, but avoid rescanning the constants for its base. */
		asn1c_checked_constants[constants_fit] = expr;
		TQ_FOR(v, &(expr->members), next) {
			switch(v->expr_type) {
			case A1TC_UNIVERVAL:
				if(!is_enumerated
				&& !value_fits_c_enum(v->value->value.v_integer)) {
					char nbuf[64];
					size_t nl;
					snprintf(nbuf, sizeof(nbuf), "%s",
						asn1p_itoa(v->value->value.v_integer));
					nl = strlen(nbuf);
					if(nl && nbuf[nl - 1] == 'U')
						nbuf[nl - 1] = '\0';
					OUT("\t/* %s\t= %s: no C constant */\n",
						c_member_name(arg, v), nbuf);
				} else {
					enum_seen++;
					OUT("\t");
					OUT("%s", c_member_name(arg, v));
					OUT("\t= %s%s\n",
						asn1p_c_literal(v->value->value.v_integer),
						(enum_seen < enum_count) ? "," : "");
				}
				v2e[eidx].name = v->Identifier;
				v2e[eidx].value = v->value->value.v_integer;
				v2e[eidx].add = (map_extensions
					&& expr->expr_type != ASN_BASIC_INTEGER);
				eidx++;
				break;
			case A1TC_EXTENSIBLE:
				OUT("\t/*\n");
				OUT("\t * Enumeration is extensible\n");
				OUT("\t */\n");
				if(!map_extensions)
					map_extensions = eidx + 1;
				break;
			default:
				asn1c_checked_constants[constants_fit] = NULL;
				free(v2e);
				return -1;
			}
		}
		asn1c_checked_constants[constants_fit] = NULL;
		if(enum_count || is_enumerated)
			OUT("} %s;\n", c_name(arg).members_name);
		assert(eidx == el_count);
	}

	/*
	 * For all ENUMERATED types print out a mapping table
	 * between identifiers and associated values.
	 * This is prohibited for INTEGER types by by X.693:8.3.4.
	 */
	if(expr->expr_type == ASN_BASIC_ENUMERATED) {

		/*
		 * Generate a enumerationName<->value map for XER codec.
		 */
		REDIR(OT_STAT_DEFS);

		OUT("static const asn_INTEGER_enum_map_t asn_MAP_%s_value2enum_%d[] = {\n",
			MKID(expr), expr->_type_unique_index);
		qsort(v2e, el_count, sizeof(v2e[0]), compar_enumMap_byValue);
		for(eidx = 0; eidx < el_count; eidx++) {
			v2e[eidx].idx = eidx;
			OUT("\t{ %s,\t%ld,\t\"%s\" }%s\n",
				asn1p_c_literal(v2e[eidx].value),
				(long)strlen(v2e[eidx].name), v2e[eidx].name,
				(eidx + 1 < el_count) ? "," : "");
		}
		if(map_extensions)
			OUT("\t/* This list is extensible */\n");
		OUT("};\n");

		OUT("static const unsigned int asn_MAP_%s_enum2value_%d[] = {\n",
			MKID(expr), expr->_type_unique_index);
		qsort(v2e, el_count, sizeof(v2e[0]), compar_enumMap_byName);
		for(eidx = 0; eidx < el_count; eidx++) {
			OUT("\t%d%s\t/* %s(%s) */\n",
				v2e[eidx].idx,
				(eidx + 1 < el_count) ? "," : "",
				v2e[eidx].name, asn1p_itoa(v2e[eidx].value));
		}
		if(map_extensions)
			OUT("\t/* This list is extensible */\n");
		OUT("};\n");

		if(!(expr->_type_referenced)) OUT("static ");
		OUT("const asn_INTEGER_specifics_t asn_SPC_%s_specs_%d = {\n",
			MKID(expr), expr->_type_unique_index);
		INDENT(+1);
		OUT("asn_MAP_%s_value2enum_%d,\t"
			"/* \"tag\" => N; sorted by tag */\n",
			MKID(expr),
			expr->_type_unique_index);
		OUT("asn_MAP_%s_enum2value_%d,\t"
			"/* N => \"tag\"; sorted by N */\n",
			MKID(expr),
			expr->_type_unique_index);
		OUT("%d,\t/* Number of elements in the maps */\n",
			el_count);
		if(map_extensions) {
			OUT("%d,\t/* Extensions before this member */\n",
				map_extensions);
		} else {
			OUT("0,\t/* Enumeration is not extensible */\n");
		}
		if(expr->expr_type == ASN_BASIC_ENUMERATED)
			OUT("1,\t/* Strict enumeration */\n");
		else
			OUT("0,\n");
		OUT("0,\t/* Native long size */\n");
		OUT("0\n");
		INDENT(-1);
		OUT("};\n");
	}

	if(expr->expr_type == ASN_BASIC_INTEGER
	&& asn1c_type_fits_long(arg, expr) == FL_FITS_UNSIGN) {
		REDIR(OT_STAT_DEFS);
		if(!(expr->_type_referenced)) OUT("static ");
		OUT("const asn_INTEGER_specifics_t asn_SPC_%s_specs_%d = {\n",
			MKID(expr), expr->_type_unique_index);
		INDENT(+1);
		OUT("0,\t");
		OUT("0,\t");
		OUT("0,\t");
		OUT("0,\t");
		OUT("0,\n");
		OUT("0,\t/* Native long size */\n");
		OUT("1\t/* Unsigned representation */\n");
		INDENT(-1);
		OUT("};\n");
	}

	REDIR(saved_target);

	free(v2e);
	return asn1c_lang_C_type_SIMPLE_TYPE(arg);
}

int
asn1c_lang_C_type_BIT_STRING(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *v;
	int el_count = expr_elements_count(arg, expr);
	int saved_target = arg->target->target;

	if(el_count) {
		int eidx = 0;
		REDIR(OT_DEPS);
		OUT("typedef %s {\n", c_name(arg).members_enum);
		TQ_FOR(v, &(expr->members), next) {
			if(v->expr_type != A1TC_UNIVERVAL) {
				OUT("/* Unexpected BIT STRING element: %s */\n",
				v->Identifier);
				continue;
			}
			eidx++;
			OUT("\t");
			OUT("%s", c_member_name(arg, v));
			OUT("\t= %s%s\n",
				asn1p_c_literal(v->value->value.v_integer),
				(eidx < el_count) ? "," : "");
		}
		OUT("} %s;\n", c_name(arg).members_name);
		assert(eidx == el_count);
	}

	REDIR(saved_target);

	return asn1c_lang_C_type_SIMPLE_TYPE(arg);
}

/*
 * Check if it is a true open type. That is, type is taken from
 * the Information Object Set driven constraints.
 */
static int
is_open_type(arg_t *arg, asn1p_expr_t *expr, asn1c_ioc_table_and_objset_t *opt_ioc) {

    (void)arg;

    const asn1p_constraint_t *crc;

    if(!opt_ioc) {
        return 0;
    }

    if(expr->meta_type == AMT_TYPEREF
       && expr->expr_type == A1TC_REFERENCE
       && expr->reference->comp_count == 2
       && expr->reference->components[1].lex_type
              == RLT_AmpUppercase) {
        /* Without a component relation nothing selects the type: an ANY, a
         * value of any of the types (X.681 14.2, X.682 10.6 a) */
        crc = asn1p_get_component_relation_constraint(
            expr->combined_constraints);
        if(!crc || crc->el_count <= 1) return 0;

        DEBUG("%s is a true open type", MKID(expr));
        return 1;
    }

    return 0;
}


/*
 * The element of a SET OF or SEQUENCE OF that is an open type constrained by a
 * component relation ("C.&Type({S}{@id})"), or NULL. Such an element is
 * selected by a component of the enclosing SEQUENCE (X.682 10.10 a): SET OF
 * and SEQUENCE OF are no level of their own).
 */
static asn1p_expr_t *
sof_open_element(const asn1p_expr_t *sof) {
    asn1p_expr_t *m;
    const asn1p_constraint_t *crc;

    if(sof->expr_type != ASN_CONSTR_SET_OF
       && sof->expr_type != ASN_CONSTR_SEQUENCE_OF)
        return NULL;
    m = TQ_FIRST(&sof->members);
    if(!m || m->meta_type != AMT_TYPEREF || m->expr_type != A1TC_REFERENCE
       || !m->reference || m->reference->comp_count != 2
       || m->reference->components[1].lex_type != RLT_AmpUppercase)
        return NULL;
    crc = asn1p_get_component_relation_constraint(m->combined_constraints);
    if(!crc || crc->el_count <= 1) return NULL;
    return m;
}

/*
 * The SET OF / SEQUENCE OF `sof` has an open type element (sof_open_element).
 * Its type is selected by a component of an enclosing SEQUENCE, SET or
 * CHOICE (X.682 10.10; SET OF and SEQUENCE OF are no level of their own for
 * "@.x"): the decoders of the types between tell it (_asn_outer,
 * ATF_OUTER_REF). The structure that holds the list must be a SEQUENCE, a
 * SET or a [[ ]] group (not another list). Gets the object set's table in
 * *tao. Returns 0, or -1 after a FATAL.
 */
static int
sof_open_check(arg_t *arg, asn1p_expr_t *sof, asn1p_expr_t *elem,
               asn1c_ioc_table_and_objset_t *tao) {
    asn1p_expr_t *holder = sof->parent_expr;
    arg_t harg = *arg;

    if(!holder
       || (holder->expr_type != ASN_CONSTR_SEQUENCE
           && holder->expr_type != ASN_CONSTR_SET)) {
        FATAL("The open type element of %s at line %d is selected by a "
              "component of an enclosing type (X.682 10.10), which is not "
              "supported unless %s is a component of a SEQUENCE or SET "
              "(not a CHOICE, another SET OF or a type of its own)",
              MKID(sof), sof->_lineno, MKID(sof));
        return -1;
    }
    (void)elem;
    harg.expr = holder;
    /* the table of the element's own constraint (a SEQUENCE may have open
     * types of several object sets, X.682 10.15) */
    *tao = asn1c_get_ioc_table_open(&harg, elem);
    if(tao->fatal_error) return -1;
    if(!tao->ioct) {
        FATAL("The open type element of %s at line %d: no object set found",
              MKID(sof), sof->_lineno);
        return -1;
    }
    return 0;
}

/*
 * The table of the object set of the open type `v` (a member of arg->expr or
 * an element of an inline list): the set its own constraint names, which is
 * not the one of another open type of the type when the type has open types
 * of several sets (X.682 10.15). *out is `dflt` when it is that set or `v`
 * names none. Returns -1 after a FATAL.
 */
static int
open_member_tao(arg_t *arg, asn1p_expr_t *v,
                asn1c_ioc_table_and_objset_t *dflt,
                asn1c_ioc_table_and_objset_t *store,
                asn1c_ioc_table_and_objset_t **out) {
    *out = dflt;
    *store = asn1c_get_ioc_table_open(arg, v);
    if(store->fatal_error) return -1;
    if(store->ioct && (!dflt || !dflt->ioct || store->objset != dflt->objset))
        *out = store;
    return 0;
}

/* The character after "&" of the last name of a field, "&o.&x" (X.681 9.14) */
static char
field_initial(const char *name) {
    const char *amp = strrchr(name, '&');
    return amp ? amp[1] : '\0';
}

static ssize_t find_column_index(arg_t *arg,
    const asn1c_ioc_table_and_objset_t *opt_ioc, const char *column_name);
static int column_is_value_set(const asn1p_ioc_table_t *ioct, ssize_t column);

/*
 * Whether all that the table constraints of the members of holder do is to
 * limit values to a value set field (CL.&Vals ({S})): their checks and random
 * filling have tables of their own, that of the object set is not used.
 */
static int
only_value_set_members(arg_t *arg, const asn1p_expr_t *holder) {
    asn1p_expr_t *v;
    int found = 0;

    TQ_FOR(v, &(holder->members), next) {
        const asn1p_constraint_t *crc;
        const asn1p_ref_t *ref = v->reference;
        /* a constructed one may have open types of its own */
        if(v->expr_type & ASN_CONSTR_MASK) return 0;
        if(!v->combined_constraints) continue;
        crc = asn1p_get_component_relation_constraint(
            v->combined_constraints);
        if(!crc) continue;
        if(crc->el_count != 1 || v->meta_type != AMT_TYPEREF
           || v->expr_type != A1TC_REFERENCE || !ref)
            return 0;
        {
            const char *field = ref->comp_count == 2
                    && ref->components[1].name[0] == '&'
                ? ref->components[1].name : named_value_field(arg, v);
            asn1c_ioc_table_and_objset_t tao =
                asn1c_get_ioc_table_for_member(arg, v);
            ssize_t column = field && tao.ioct
                ? find_column_index(arg, &tao, field) : -1;
            if(column < 0 || !column_is_value_set(tao.ioct, column))
                return 0;
        }
        found = 1;
    }
    return found;
}

/*
 * Put the tables of the object sets of all open types of arg->expr into the
 * file (they may differ from the table asn1c_get_ioc_table_c() returns). The
 * output is left at OT_IOC_TABLES when a table was looked at.
 */
static int
emit_open_member_tables(arg_t *arg) {
    asn1p_expr_t *v;
    if(only_value_set_members(arg, arg->expr)) return 0;
    TQ_FOR(v, &(arg->expr->members), next) {
        asn1p_expr_t *cm = sof_open_element(v);
        asn1c_ioc_table_and_objset_t t;
        if(!cm) cm = v;
        if(v->expr_type == A1TC_EXTENSIBLE) continue;
        t = asn1c_get_ioc_table_open(arg, cm);
        if(t.fatal_error) return -1;
        if(t.ioct && emit_ioc_table(arg, arg->expr, t)) return -1;
    }
    return 0;
}

int
asn1c_lang_C_type_SEQUENCE(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *v;
	int comp_mode = 0;	/* {root,ext=1,root,root,...} */
	int saved_target = arg->target->target;
	anon_typedef_t anon;
    asn1c_ioc_table_and_objset_t ioc_tao;
	int ext_num = 1;

	/*
	 * Without a table constraint the value of INSTANCE OF is an ANY, which
	 * has no OER and writes wrong APER.
	 */
	if((expr->_mark & TM_INSTANCE_OF)
	   && (arg->flags
	       & (A1C_GEN_PER | A1C_GEN_OER | A1C_GO_BACKEND))) {
		v = TQ_FIRST(&expr->members);
		if(v) v = TQ_NEXT(v, next);
		if(v && !v->constraints) {
			/* Go has no type for it; the Go checks before this
			 * pass do not see the types of open types */
			if(arg->flags & A1C_GO_BACKEND) {
				FATAL("asn1cgo: INSTANCE OF without a table "
				      "constraint is not supported: type %s "
				      "at line %d",
				      expr->Identifier ? expr->Identifier : "?",
				      expr->_lineno);
				return -1;
			}
			FATAL("INSTANCE OF without a table constraint is not "
			      "supported with PER and OER (use -no-gen-PER "
			      "-no-gen-OER) at line %d", expr->_lineno);
			return -1;
		}
	}

	DEPENDENCIES;
	all_defs_global_unique(arg);

    ioc_tao = asn1c_get_ioc_table_c(arg);
    if(ioc_tao.ioct && !only_value_set_members(arg, expr)) {
        if(emit_ioc_table(arg, expr, ioc_tao)) {
            return -1;
        }
        /*
         * emit_ioc_table() leaves the output at OT_IOC_TABLES. A
         * [[ ]] group is embedded and has no redirection of its own
         * below, so go back to where the enclosing type writes.
         */
        REDIR(saved_target);
    } else if(ioc_tao.fatal_error) {
        return -1;
    }
    /*
     * The ids with a simple table constraint of another set than the table
     * above (X.682 10.6 b) need the table of their own set, and so do the
     * open types of other sets (X.682 10.15).
     */
    if(emit_open_member_tables(arg)) return -1;
    TQ_FOR(v, &(expr->members), next) {
        if(emit_member_own_table(arg, v)) return -1;
    }
    REDIR(saved_target);

	/*
	 * Name the [[ ]] groups (ext<N>) before any of them is compiled: the
	 * selector of an open type in one group looks for its identifier in
	 * the others (X.682 10.10), so each must be known as a group.
	 */
	TQ_FOR(v, &(expr->members), next) {
		char ext_name[20];
		if((v->expr_type == ASN_CONSTR_SEQUENCE) &&
		   (v->marker.flags & EM_OPTIONAL) &&
		   (v->Identifier == NULL)) {
			sprintf(ext_name, "ext%d", ext_num++);
			v->Identifier = strdup(ext_name);
			v->marker.flags |= EM_EXTENSION_GROUP;
		}
	}
	/*
	 * The extension additions are pointers (EM_INDIRECT): flag them before
	 * any member is compiled, the selector of an open type inside a
	 * component reads the identifier, which may be a later addition.
	 */
	{
		int ext_mode = 0;
		TQ_FOR(v, &(expr->members), next) {
			if(v->expr_type == A1TC_EXTENSIBLE)
				if(ext_mode < 3) ext_mode++;
			if(ext_mode == 1)
				v->marker.flags |= EM_OMITABLE | EM_INDIRECT;
		}
	}
	ext_num = 1;

	if(arg->embed) {

		/* Use _anonymous_type field to indicate it's called from
		 * asn1c_lang_C_type_SEx_OF() */
		if (expr->_anonymous_type) {
			anon_typedef_begin(arg, &anon, saved_target);
			OUT("typedef ");
		}
		OUT("%s {\n", c_name(arg).full_name);
	} else {
		REDIR(OT_TYPE_DECLS);
		OUT("typedef %s {\n", c_name(arg).full_name);
	}

	TQ_FOR(v, &(expr->members), next) {
	  if(v->expr_type == A1TC_EXTENSIBLE)
	    if(comp_mode < 3) comp_mode++;
	  if(comp_mode == 1)
	    v->marker.flags |= EM_OMITABLE | EM_INDIRECT;
	  if(try_inline_default(arg, v, 1) < 0) return -1;
	  if(is_open_type(arg, v, ioc_tao.ioct ? &ioc_tao : 0)) {
            arg_t tmp_arg = *arg;
            tmp_arg.embed++;
            INDENT(+1);
            tmp_arg.expr = v;

            const char *column_name = v->reference->components[1].name;
            asn1c_ioc_table_and_objset_t own_store;
				asn1c_ioc_table_and_objset_t *own_tao;
            if(open_member_tao(arg, v, &ioc_tao, &own_store, &own_tao))
                return -1;
            if(asn1c_lang_C_OpenType(&tmp_arg, own_tao, column_name)) {
                return -1;
            }
            INDENT(-1);
            tmp_arg.embed--;
	  } else {
            char ext_name[20];
	    
            if((v->expr_type == ASN_CONSTR_SEQUENCE) &&
               (v->marker.flags & EM_OPTIONAL) &&
               (v->Identifier == NULL)) {
	      sprintf(ext_name, "ext%d", ext_num++);
	      v->Identifier = strdup(ext_name);
	      v->marker.flags |= EM_EXTENSION_GROUP;
            }

            EMBED_WITH_IOCT(v, ioc_tao);
	  }
	}

	PCTX_DEF;

	if (arg->embed && expr->_anonymous_type) {
		OUT("} %s%s;\n", (expr->marker.flags & EM_INDIRECT)?"*":"",
			c_name(arg).base_name);

		anon_typedef_end(arg, &anon);
		REDIR(saved_target);

		OUT("%s%s", (expr->marker.flags & EM_INDIRECT)?"*":"",
			c_name(arg).base_name);
	} else {
		OUT("} %s%s", (expr->marker.flags & EM_INDIRECT)?"*":"",
			arg->embed ? c_name(arg).as_member : c_name(arg).short_name);
		if(!expr->_anonymous_type) OUT(";\n");
	}

	return asn1c_lang_C_type_SEQUENCE_def(arg, ioc_tao.ioct ? &ioc_tao : 0);
}

static void
emit_tag2member_reference(arg_t *arg, asn1p_expr_t *expr,
                          unsigned tag2el_count) {
    if(tag2el_count) {
        if(C99_MODE) OUT(".tag2el = ");
        OUT("asn_MAP_%s_tag2el_%d,\n", MKID(expr), expr->_type_unique_index);
        if(C99_MODE) OUT(".tag2el_count = ");
        OUT("%d,\t/* Count of tags in the map */\n", tag2el_count);
    } else {
        OUT("0,\t/* No top level tags */\n");
        OUT("0,\t/* No tags in the map */\n");
    }
}

/*
 * The defined type (a copy of the type of the class field) whose constraint
 * function also checks its value against the table of an object set (a
 * simple table constraint, asn1c_lang_C_type_REFERENCE()).
 */
static asn1p_expr_t *table_check_expr;
static asn1c_ioc_table_and_objset_t table_check_tao;
/* A defined type over a value set field (Td ::= CL.&Vals ({S})) whose check
 * looks the value up in the sets of the rows (X.682 10.6 c), its copy and
 * the column */
static asn1p_expr_t *table_vset_expr, *table_vset_origin;
static asn1c_ioc_table_and_objset_t table_vset_tao;
static size_t table_vset_column;
static ssize_t member_vset_column(arg_t *arg, asn1p_expr_t *expr,
	const asn1c_ioc_table_and_objset_t *ioc);
static int emit_vset_check(arg_t *arg, asn1p_expr_t *expr, const char *set,
	const asn1c_ioc_table_and_objset_t *ioc, size_t column);
static void emit_vset_rows_check(arg_t *arg, const char *name,
	const char *base, const char *suffix, const char *set,
	const asn1c_ioc_table_and_objset_t *ioc);
static ssize_t table_check_column;
/* The defined type whose descriptor tells random filling the column to draw
 * its value from (a simple table constraint, also of an extensible set) */
static asn1p_expr_t *table_draw_expr;
static asn1c_ioc_table_and_objset_t table_draw_tao;
static ssize_t table_draw_column;

/* Set while the second table of the members of a SEQUENCE is emitted */
static int member_table_again;
/* Set while the descriptor of a SEQUENCE with trailing roots is emitted */
static int sequence_with_tail_roots;

static void
seq_add_member(asn1p_expr_t *expr, asn1p_expr_t *v) {
	TQ_NEXT(v, next) = 0;
	TQ_ADD(&(expr->members), v, next);
}

/* Whether (expr) is a SEQUENCE with root components after its second marker */
static int
seq_has_tail_roots(const asn1p_expr_t *expr) {
	const asn1p_expr_t *v;
	int marker = 0, tail = 0;

	if(expr->expr_type != ASN_CONSTR_SEQUENCE) return 0;
	TQ_FOR(v, &(expr->members), next) {
		if(v->expr_type == A1TC_EXTENSIBLE)
			marker = 1;
		else if(v->_mark & TM_TAILROOT)
			tail = 1;
	}
	return marker && tail;
}

/*
 * The root components written after the second extension marker are listed
 * before the first one (the PER and OER order, X.691 19.9 NOTE 2) by the
 * fixer, which marks them (TM_TAILROOT). The BER, DER and XER order is the
 * textual one (X.690 8.9.2, X.680 25.20): the root components, the extension
 * additions, these. Arrange (expr->members) in that order, returning the
 * original one in (*orig) (of (*count) entries) for seq_restore_members(), or
 * return 0 and set nothing when there is nothing to arrange.
 */
static int
seq_textual_members(asn1p_expr_t *expr, asn1p_expr_t ***orig, int *count) {
	asn1p_expr_t *v;
	asn1p_expr_t **arr;
	int n = 0, i, marker = -1;

	if(!seq_has_tail_roots(expr)) return 0;
	TQ_FOR(v, &(expr->members), next) {
		if(v->expr_type == A1TC_EXTENSIBLE && marker < 0) marker = n;
		n++;
	}
	arr = (asn1p_expr_t **)malloc(n * sizeof(*arr));
	if(!arr) return -1;
	i = 0;
	TQ_FOR(v, &(expr->members), next) arr[i++] = v;
	TQ_INIT(&(expr->members));
	for(i = 0; i < n; i++)	/* The roots before the first marker */
		if(i < marker && !(arr[i]->_mark & TM_TAILROOT))
			seq_add_member(expr, arr[i]);
	for(i = marker; i < n; i++)	/* The marker and the additions */
		if(!(arr[i]->_mark & TM_TAILROOT) || arr[i]->expr_type == A1TC_EXTENSIBLE)
			seq_add_member(expr, arr[i]);
	for(i = 0; i < n; i++)	/* The trailing roots */
		if(arr[i]->expr_type != A1TC_EXTENSIBLE && (arr[i]->_mark & TM_TAILROOT))
			seq_add_member(expr, arr[i]);
	*orig = arr;
	*count = n;
	return 1;
}

static void
seq_restore_members(asn1p_expr_t *expr, asn1p_expr_t **orig, int count) {
	int i;
	TQ_INIT(&(expr->members));
	for(i = 0; i < count; i++)
		seq_add_member(expr, orig[i]);
	free(orig);
}

static int
asn1c_lang_C_type_SEQUENCE_def(arg_t *arg, asn1c_ioc_table_and_objset_t *opt_ioc) {
	int def_failed;
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *v;
	int elements;	/* Number of elements */
	int first_extension = -1;
	tag2el_t *tag2el = NULL;
	int tag2el_count = 0;
	int tags_count;
	int all_tags_count;
	enum tvm_compat tv_mode;
	int roms_count;		/* Root optional members */
	int aoms_count;		/* Additions optional members */
	int has_view = 0;	/* Members listed textually, too */
	int saved_target = arg->target->target;

	/*
	 * Fetch every inner tag from the tag to elements map.
	 */
	if(_fill_tag2el_map(arg, &tag2el, &tag2el_count, -1, FTE_ALLTAGS)) {
		if(tag2el) free(tag2el);
		return -1;
	}

	GEN_INCLUDE_STD("constr_SEQUENCE");
	if(!arg->embed)
		GEN_DECLARE(seq_has_tail_roots(expr) ? "SEQUENCE_tail" : "SEQUENCE",
			expr);	/* asn_DEF_xxx */

	REDIR(OT_STAT_DEFS);

	/*
	 * Print out the table according to which parsing is performed.
	 */
	if(expr_elements_count(arg, expr)) {
		int comp_mode = 0;	/* {root,ext=1,root,root,...} */

		if(!(expr->_type_referenced)) OUT("static ");
		mark_optional_additions(expr);
		OUT("asn_TYPE_member_t asn_MBR_%s_%d[] = {\n",
			c_name(arg).part_name, expr->_type_unique_index);

		elements = 0;
		roms_count = 0;
		aoms_count = 0;

		INDENTED(TQ_FOR(v, &(expr->members), next) {
			if(v->expr_type == A1TC_EXTENSIBLE) {
				if((++comp_mode) == 1)
					first_extension = elements;
				continue;
			}
			if(v->marker.flags & EM_OMITABLE)
			    comp_mode == 1 ? ++aoms_count : ++roms_count;
			if(emit_member_table(arg, v, opt_ioc) < 0)
				return -1;
			elements++;
		});
		OUT("};\n");

		if((roms_count + aoms_count) && (arg->flags & (A1C_GEN_OER|A1C_GEN_PER))) {
			int elm = 0;
			int comma = 0;
			comp_mode = 0;
			OUT("static const int asn_MAP_%s_oms_%d[] = {",
				MKID(expr),
				expr->_type_unique_index);
			TQ_FOR(v, &(expr->members), next) {
				if(v->expr_type == A1TC_EXTENSIBLE) {
					++comp_mode;
					continue;
				}
				if((v->marker.flags & EM_OMITABLE)
				&& comp_mode != 1) {
					if(!comma) comma++;
					else OUT(",");
					OUT(" %d", elm);
				}
				++elm;
			}
			elm = 0;
			comp_mode = 0;
			TQ_FOR(v, &(expr->members), next) {
				if(v->expr_type == A1TC_EXTENSIBLE) {
					++comp_mode;
					continue;
				}
				if((v->marker.flags & EM_OMITABLE)
				&& comp_mode == 1) {
					if(!comma) comma++;
					else OUT(",");
					OUT(" %d", elm);
				}
				++elm;
			}
			OUT(" };\n");
		} else {
			roms_count = 0;
			aoms_count = 0;
		}
	} else {
		elements = 0;
		roms_count = 0;
		aoms_count = 0;
		/*
		 * SEQUENCE { ... } has no member but is extensible: its
		 * extension bit is still present (X.691 19.1, X.696 16.2.2).
		 */
		TQ_FOR(v, &(expr->members), next) {
			if(v->expr_type == A1TC_EXTENSIBLE) {
				first_extension = 0;
				break;
			}
		}
	}

	/*
	 * The textual order of the members, when the type has root components
	 * after the second extension marker: BER, DER and XER use it.
	 */
	if(expr_elements_count(arg, expr)) {
		asn1p_expr_t **orig = 0;
		int ocount = 0;
		int r = seq_textual_members(expr, &orig, &ocount);
		if(r < 0) return -1;
		if(r) {
			tag2el_t *view_t2e = NULL;
			int view_t2e_count = 0;
			int view_comp = 0, view_elements = 0, view_first = -1;
			int view_tail = 0;

			if(_fill_tag2el_map(arg, &view_t2e, &view_t2e_count, -1,
					FTE_ALLTAGS)) {
				if(view_t2e) free(view_t2e);
				seq_restore_members(expr, orig, ocount);
				return -1;
			}
			mark_optional_additions(expr);
			OUT("static asn_TYPE_member_t asn_MBR_%s_view_%d[] = {\n",
				c_name(arg).part_name, expr->_type_unique_index);
			member_table_again = 1;
			INDENTED(TQ_FOR(v, &(expr->members), next) {
				if(v->expr_type == A1TC_EXTENSIBLE) {
					if((++view_comp) == 1) view_first = view_elements;
					continue;
				}
				if(v->_mark & TM_TAILROOT) view_tail++;
				if(emit_member_table(arg, v, opt_ioc) < 0) {
					member_table_again = 0;
					free(view_t2e);
					seq_restore_members(expr, orig, ocount);
					return -1;
				}
				view_elements++;
			});
			member_table_again = 0;
			OUT("};\n");
			emit_tag2member_map(arg, view_t2e, view_t2e_count, "_view");
			OUT("static asn_SEQUENCE_tail_specifics_t asn_SPC_%s_view_%d = {\n",
				MKID(expr), expr->_type_unique_index);
			INDENT(+1);
			OUT("{\n");
			INDENT(+1);
			OUT("sizeof(%s),\n", c_name(arg).full_name);
			OUT("offsetof(%s, _asn_ctx),\n", c_name(arg).full_name);
			if(view_t2e_count) {
				OUT("asn_MAP_%s_tag2el_view_%d,\n", MKID(expr),
					expr->_type_unique_index);
				OUT("%d,\t/* Count of tags in the map */\n", view_t2e_count);
			} else {
				OUT("0,\t/* No top level tags */\n");
				OUT("0,\t/* No tags in the map */\n");
			}
			OUT("0, 0, 0,\t/* Optional elements (not needed) */\n");
			OUT("%d,\t/* First extension addition */\n", view_first);
			INDENT(-1);
			OUT("},\n");
			OUT("0, 0,\t/* No textual order of its own */\n");
			OUT("%d\t/* Trailing root components */\n", view_tail);
			INDENT(-1);
			OUT("};\n");
			free(view_t2e);
			seq_restore_members(expr, orig, ocount);
			has_view = 1;
		}
	}

	/*
	 * Print out asn_DEF_<type>_[all_]tags[] vectors.
	 */
	tv_mode = emit_tags_vectors(arg, expr, &tags_count, &all_tags_count);

	/*
	 * Tags to elements map.
	 */
	emit_tag2member_map(arg, tag2el, tag2el_count, 0);

	if(!(expr->_type_referenced)) OUT("static ");
	OUT("asn_SEQUENCE_%sspecifics_t asn_SPC_%s_specs_%d = {\n",
		has_view ? "tail_" : "", MKID(expr), expr->_type_unique_index);
	INDENT(+1);
	if(has_view) {
		OUT("{\n");
		INDENT(+1);
	}
	OUT("sizeof(%s),\n", c_name(arg).full_name);
	OUT("offsetof(%s, _asn_ctx),\n", c_name(arg).full_name);
    emit_tag2member_reference(arg, expr, tag2el_count);
	if(roms_count + aoms_count) {
		OUT("asn_MAP_%s_oms_%d,\t/* Optional members */\n",
			MKID(expr), expr->_type_unique_index);
		OUT("%d, %d,\t/* Root/Additions */\n", roms_count, aoms_count);
	} else {
		OUT("0, 0, 0,\t/* Optional elements (not needed) */\n");
	}
	OUT("%d,\t/* First extension addition */\n", first_extension);
	if(has_view) {
		INDENT(-1);
		OUT("},\n");
		OUT("asn_MBR_%s_view_%d,\t/* Members in the textual order */\n",
			c_name(arg).part_name, expr->_type_unique_index);
		OUT("&asn_SPC_%s_view_%d,\n", MKID(expr), expr->_type_unique_index);
		OUT("0\t/* Trailing root components: see the view */\n");
	}
	INDENT(-1);
	OUT("};\n");

	/*
	 * Emit asn_DEF_xxx table.
	 */
	real_tail_spec.tag2el_count = tag2el_count;
	real_tail_spec.roms_count = roms_count;
	real_tail_spec.aoms_count = aoms_count;
	real_tail_spec.first_extension = first_extension;
	sequence_with_tail_roots = has_view;
	real_tables_ioc = opt_ioc;
	def_failed = emit_type_DEF(arg, expr, tv_mode, tags_count,
			all_tags_count, elements, ETD_HAS_SPECIFICS);
	sequence_with_tail_roots = 0;

	REDIR(saved_target);

	if(tag2el) free(tag2el);

	return def_failed ? -1 : 0;
} /* _SEQUENCE_def() */

int
asn1c_lang_C_type_SET(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *v;
	long mcount;
	const char *id;
	int comp_mode = 0;	/* {root,ext=1,root,root,...} */
	int saved_target = arg->target->target;
	anon_typedef_t anon;
	int ext_num = 1;
	asn1c_ioc_table_and_objset_t ioc_tao;

	DEPENDENCIES;
	all_defs_global_unique(arg);

	/*
	 * The members that are governed by an information object set
	 * (id C.&id ({S}), value C.&Value ({S}{@id})) get the object set
	 * table, the type selectors and the open type CHOICE, as in SEQUENCE.
	 */
	ioc_tao = asn1c_get_ioc_table_c(arg);
	if(ioc_tao.ioct && !only_value_set_members(arg, expr)) {
		if(emit_ioc_table(arg, expr, ioc_tao)) {
			return -1;
		}
	} else if(ioc_tao.fatal_error) {
		return -1;
	}
	if(emit_open_member_tables(arg)) return -1;
	TQ_FOR(v, &(expr->members), next) {
		if(emit_member_own_table(arg, v)) return -1;
	}

	REDIR(OT_DEPS);

	/*
	 * Name the [[ ]] groups (ext<N>) before their presence constants
	 * use the names (two groups were both named Member there).
	 */
	TQ_FOR(v, &(expr->members), next) {
		char ext_name[20];
		if((v->expr_type == ASN_CONSTR_SEQUENCE) &&
		   (v->marker.flags & EM_OPTIONAL) &&
		   (v->Identifier == NULL)) {
			sprintf(ext_name, "ext%d", ext_num++);
			v->Identifier = strdup(ext_name);
			v->marker.flags |= EM_EXTENSION_GROUP;
		}
	}
	/*
	 * The extension additions are pointers (EM_INDIRECT): flag them before
	 * any member is compiled, the selector of an open type inside a
	 * component reads the identifier, which may be a later addition.
	 */
	{
		int ext_mode = 0;
		TQ_FOR(v, &(expr->members), next) {
			if(v->expr_type == A1TC_EXTENSIBLE)
				if(ext_mode < 3) ext_mode++;
			if(ext_mode == 1)
				v->marker.flags |= EM_OMITABLE | EM_INDIRECT;
		}
	}

	OUT("\n");
	OUT("/*\n");
	OUT(" * Method of determining the components presence\n");
	OUT(" */\n");
	mcount = 0;
	OUT("typedef %s {\n", c_name(arg).presence_enum);
	TQ_FOR(v, &(expr->members), next) {
		if(v->expr_type == A1TC_EXTENSIBLE) continue;
		INDENTED(
			OUT("%s,", c_presence_name(arg, v));
			OUT("\t/* Member %s is present */\n", MKID(v));
		);
		mcount++;
	}
	if(mcount == 0) {
		/* An empty SET has no members: C forbids an empty enum. */
		INDENTED(
			OUT("%s\t/* No members */\n",
				c_presence_unknown_name(arg));
		);
	}
	OUT("} %s;\n", c_name(arg).presence_name);

	REDIR(saved_target);

	if(arg->embed) {
		if (expr->_anonymous_type) {
			anon_typedef_begin(arg, &anon, saved_target);
			OUT("typedef ");
		}
		OUT("%s {\n", c_name(arg).full_name);
	} else {
		REDIR(OT_TYPE_DECLS);
		OUT("typedef %s {\n", c_name(arg).full_name);
	}

	TQ_FOR(v, &(expr->members), next) {
		char ext_name[20];

		if(v->expr_type == A1TC_EXTENSIBLE)
			if(comp_mode < 3) comp_mode++;
		if(comp_mode == 1)
			v->marker.flags |= EM_OMITABLE | EM_INDIRECT;
		if(try_inline_default(arg, v, 1) < 0) return -1;

		if((v->expr_type == ASN_CONSTR_SEQUENCE) &&
		   (v->marker.flags & EM_OPTIONAL) &&
		   (v->Identifier == NULL)) {
			sprintf(ext_name, "ext%d", ext_num++);
			v->Identifier = strdup(ext_name);
		v->marker.flags |= EM_EXTENSION_GROUP;
		}
		if(is_open_type(arg, v, ioc_tao.ioct ? &ioc_tao : 0)) {
			arg_t tmp_arg = *arg;
			tmp_arg.embed++;
			INDENT(+1);
			tmp_arg.expr = v;

			const char *column_name = v->reference->components[1].name;
			asn1c_ioc_table_and_objset_t own_store;
				asn1c_ioc_table_and_objset_t *own_tao;
			if(open_member_tao(arg, v, &ioc_tao, &own_store, &own_tao))
				return -1;
			if(asn1c_lang_C_OpenType(&tmp_arg, own_tao, column_name)) {
				return -1;
			}
			INDENT(-1);
			tmp_arg.embed--;
		} else {
			EMBED_WITH_IOCT(v, ioc_tao);
		}
	}

	INDENTED(
		id = MKID(expr);
		OUT("\n");
		OUT("/* Presence bitmask: ASN_SET_ISPRESENT(p%s, %s_PR_x) */\n",
			id, id);
		OUT("unsigned int _presence_map\n");
		/* C forbids a zero-size array: an empty SET keeps one word. */
		OUT("\t[((%ld+(8*sizeof(unsigned int))-1)/(8*sizeof(unsigned int)))];\n", mcount ? mcount : 1);
	);

	PCTX_DEF;

	if (arg->embed && expr->_anonymous_type) {
		OUT("} %s%s;\n", (expr->marker.flags & EM_INDIRECT)?"*":"",
			c_name(arg).base_name);

		anon_typedef_end(arg, &anon);
		REDIR(saved_target);

		OUT("%s%s", (expr->marker.flags & EM_INDIRECT)?"*":"",
			c_name(arg).base_name);
	} else {
		OUT("} %s%s", (expr->marker.flags & EM_INDIRECT)?"*":"",
			arg->embed ? c_name(arg).as_member : c_name(arg).short_name);
		if(!expr->_anonymous_type) OUT(";\n");
	}

	return asn1c_lang_C_type_SET_def(arg, ioc_tao.ioct ? &ioc_tao : 0);
}

/*
 * Do two tag maps print the same table? The fields are compared one by one:
 * the padding of the structure is not defined.
 */
static int
tag2el_maps_equal(const tag2el_t *a, const tag2el_t *b, int count) {
	int i;
	for(i = 0; i < count; i++) {
		if(a[i].el_tag.tag_class != b[i].el_tag.tag_class
		|| a[i].el_tag.tag_value != b[i].el_tag.tag_value
		|| a[i].el_no != b[i].el_no
		|| a[i].toff_first != b[i].toff_first
		|| a[i].toff_last != b[i].toff_last)
			return 0;
	}
	return 1;
}

static int
asn1c_lang_C_type_SET_def(arg_t *arg, asn1c_ioc_table_and_objset_t *opt_ioc) {
	int def_failed;
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *v;
	int elements;
	tag2el_t *tag2el = NULL;
	int tag2el_count = 0;
	tag2el_t *tag2el_cxer = NULL;
	int tag2el_cxer_count = 0;
	int tags_count;
	int all_tags_count;
	enum tvm_compat tv_mode;
	const char *p;
	int first_extension = -1;	/* First extension addition */
	int ext_end = 0;		/* One past the last addition */
	int saved_target = arg->target->target;

	/*
	 * Fetch every inner tag from the tag to elements map.
	 */
	if(_fill_tag2el_map(arg, &tag2el, &tag2el_count, -1, FTE_ALLTAGS)) {
		if(tag2el) free(tag2el);
		return -1;
	}
	if(_fill_tag2el_map(arg, &tag2el_cxer, &tag2el_cxer_count, -1, FTE_CANONICAL_XER)) {
		if(tag2el) free(tag2el);
		if(tag2el_cxer) free(tag2el_cxer);
		return -1;
	}
	if(tag2el_cxer_count == tag2el_count
	&& tag2el_maps_equal(tag2el, tag2el_cxer, tag2el_count)) {
		free(tag2el_cxer);
		tag2el_cxer = 0;
	}

	GEN_INCLUDE_STD("constr_SET");
	if(!arg->embed)
		GEN_DECLARE("SET", expr);	/* asn_DEF_xxx */

	REDIR(OT_STAT_DEFS);

	/*
	 * Print out the table according to which parsing is performed.
	 */
	if(expr_elements_count(arg, expr)) {
		int comp_mode = 0;	/* {root,ext=1,root,root,...} */

		if(!(expr->_type_referenced)) OUT("static ");
		mark_optional_additions(expr);
		OUT("asn_TYPE_member_t asn_MBR_%s_%d[] = {\n",
			c_name(arg).part_name, expr->_type_unique_index);

		elements = 0;
		INDENTED(TQ_FOR(v, &(expr->members), next) {
			if(v->expr_type == A1TC_EXTENSIBLE) {
				if(comp_mode < 3) comp_mode++;
				if(comp_mode == 1)
					first_extension = elements;
				if(comp_mode == 2)
					ext_end = elements;
			} else {
				if(emit_member_table(arg, v, opt_ioc))
					return -1;
				elements++;
			}
		});
		if(first_extension >= 0 && comp_mode < 2)
			ext_end = elements;
		OUT("};\n");
	} else {
		elements = 0;
		/*
		 * SET { ... } has no member but is extensible: its
		 * extension bit is still present (X.691 19.1, X.696 16.2.2).
		 */
		TQ_FOR(v, &(expr->members), next) {
			if(v->expr_type == A1TC_EXTENSIBLE) {
				first_extension = 0;
				break;
			}
		}
	}

	/*
	 * Print out asn_DEF_<type>_[all_]tags[] vectors.
	 */
	tv_mode = emit_tags_vectors(arg, expr, &tags_count, &all_tags_count);

	/*
	 * Tags to elements map.
	 */
	emit_tag2member_map(arg, tag2el, tag2el_count, 0);
	if(tag2el_cxer)
	emit_tag2member_map(arg, tag2el_cxer, tag2el_cxer_count, "_cxer");

	/*
	 * Emit a map of mandatory elements.
	 */
	OUT("static const uint8_t asn_MAP_%s_mmap_%d",
		MKID(expr), expr->_type_unique_index);
	p = MKID_safe(expr);
	OUT("[(%d + (8 * sizeof(unsigned int)) - 1) / 8]", elements);
	OUT(" = {\n");
	INDENTED(
	if(elements) {
		int el = 0;
		TQ_FOR(v, &(expr->members), next) {
			if(v->expr_type == A1TC_EXTENSIBLE) continue;
			if(el) {
				if((el % 8) == 0)
					OUT(",\n");
				else
					OUT(" | ");
			}
			OUT("(%d << %d)",
				(v->marker.flags & EM_OMITABLE) != EM_OMITABLE,
				7 - (el % 8));
			el++;
		}
	} else {
		OUT("0");
	}
	);
	OUT("\n");
	OUT("};\n");

	if(!(expr->_type_referenced)) OUT("static \n");
	OUT("asn_SET_specifics_t asn_SPC_%s_specs_%d = {\n",
		MKID(expr), expr->_type_unique_index);
	INDENTED(
		OUT("sizeof(%s),\n", c_name(arg).full_name);
		OUT("offsetof(%s, _asn_ctx),\n", c_name(arg).full_name);
		OUT("offsetof(%s, _presence_map),\n", c_name(arg).full_name);
		emit_tag2member_reference(arg, expr, tag2el_count);
		p = MKID(expr);
		if(tag2el_cxer)
			OUT("asn_MAP_%s_tag2el_cxer_%d,\n",
				p, expr->_type_unique_index);
		else if(!tag2el_count)
			OUT("0,\t/* No tags in the CXER map */\n");
		else
			OUT("asn_MAP_%s_tag2el_%d,\t/* Same as above */\n",
				p, expr->_type_unique_index);
		OUT("%d,\t/* Count of tags in the CXER map */\n",
			tag2el_cxer_count);
		OUT("%d,\t/* Whether extensible */\n",
			compute_extensions_start(expr) == -1 ? 0 : 1);
		OUT("(const unsigned int *)asn_MAP_%s_mmap_%d,\t/* Mandatory elements map */\n",
			p, expr->_type_unique_index);
		OUT("%d,\t/* First extension addition */\n", first_extension);
		OUT("%d\t/* One past the last extension addition */\n", ext_end);
	);
	OUT("};\n");

	/*
	 * Emit asn_DEF_xxx table.
	 */
	real_tables_ioc = opt_ioc;
	def_failed = emit_type_DEF(arg, expr, tv_mode, tags_count,
			all_tags_count, elements, ETD_HAS_SPECIFICS);

	REDIR(saved_target);

	if (tag2el) free(tag2el);
	if (tag2el_cxer) free(tag2el_cxer);

	return def_failed ? -1 : 0;
} /* _SET_def() */

/* A fixed field can itself be typed by a class field (X.681 14.3).
 * Use the same inline type for the member and the table descriptor.
 * A named type outside the class retains its own descriptor. */
asn1p_expr_t *
asn1c_inline_field_type(arg_t *arg, asn1p_expr_t *ft) {
	if(ft && ft->reference && ft->reference->comp_count > 1
	   && ft->reference->components[1].name[0] == '&') {
		asn1p_expr_t *t = asn1f_find_terminal_type_ex(arg->asn, arg->ns, ft);
		if(t && t->parent_expr && t->parent_expr->meta_type == AMT_OBJECTFIELD)
			return t;
	}
	return ft;
}

/*
 * A member or element CL.&f whose field's type is the name of a REAL type and
 * whose constraints (its own, or those of a holder) fix a base which the
 * named type does not: it has a descriptor of its own, as `f Amount (...)`
 * has (X.690 8.5.4, X.680 21.8).
 */
static int
class_field_ref_real_base(arg_t *arg, asn1p_expr_t *memb, asn1p_expr_t *fe) {
	asn1p_expr_t tmp;
	asn1p_expr_t *named;
	const asn1p_constraint_t *ct = real_base_ct(memb);
	asn1p_ref_t *ref = fe->reference;
	int base10;

	if(!ct || (!memb->constraints && !memb->outer_real_constraints)
	   || !ref || !ref->comp_count
	   || ref->components[ref->comp_count - 1].name[0] == '&'
	   || expr_get_type(arg, memb) != ASN_BASIC_REAL)
		return 0;
	tmp = *fe;
	tmp.outer_real_constraints = (asn1p_constraint_t *)(uintptr_t)ct;
	if(!asn1c_inline_real_base(arg, &tmp))
		return 0;
	named = WITH_MODULE_NAMESPACE(fe->module, expr_ns,
		asn1f_lookup_symbol_ex(arg->asn, expr_ns, fe, ref));
	if(!named)
		return 0;
	if(real_mixed(arg, &tmp))
		return real_mixed(arg, &tmp) != real_mixed(arg, named);
	base10 = asn1c_real_base10(arg, &tmp);
	return base10 ? !asn1c_real_base10(arg, named)
		      : !real_type_base2_only(arg, named);
}

/*
 * The class field's type when a member (or the element of a SEQUENCE OF /
 * SET OF) typed by a class field (CL.&f) has a type of its own that is
 * written in the class (an ENUMERATED with its values, a constructed type,
 * an INTEGER or a REAL that has a descriptor of its own): the member is
 * emitted as a copy of it, with its own descriptor. NULL otherwise.
 */
static asn1p_expr_t *
class_field_own_type(arg_t *arg, asn1p_expr_t *memb) {
	asn1p_expr_t *fe;
	asn1p_ref_t *ref = memb->reference;

	if(memb->expr_type != A1TC_REFERENCE || !ref || !ref->comp_count
	   || ref->components[ref->comp_count - 1].name[0] != '&')
		return NULL;
	fe = WITH_MODULE_NAMESPACE(
		memb->module, expr_ns,
		asn1f_class_access_ex(arg->asn, memb->module, expr_ns, memb,
				      memb->rhs_pspecs, ref));
	if(fe && fe->meta_type == AMT_TYPEREF
	   && (memb->real_variant
	       || class_field_ref_real_base(arg, memb, fe)))
		return fe;
	fe = asn1c_inline_field_type(arg, fe);
	if(!fe || fe->meta_type != AMT_TYPE)
		return NULL;
	return ((fe->expr_type & ASN_CONSTR_MASK)
		|| (fe->expr_type == ASN_BASIC_ENUMERATED
		    && expr_elements_count(arg, fe))
		|| (fe->expr_type == ASN_BASIC_INTEGER
		    && asn1c_type_fits_long(arg, fe) == FL_FITS_UNSIGN)
		|| (fe->expr_type == ASN_BASIC_REAL
		    && asn1c_REAL_storage(arg, fe) == RL_FITS_FLOAT32)
		|| asn1c_inline_real_base(arg, fe)
		/* the member's own constraint (CL.&real (...)) */
		|| (fe->expr_type == ASN_BASIC_REAL
		    && (memb->constraints || memb->outer_real_constraints)
		    && (asn1c_real_base10(arg, memb) || real_mixed(arg, memb)
			|| ((arg->flags & A1C_USE_WIDE_TYPES)
			    && real_constraint_base2_only(arg, memb,
				real_base_ct(memb)))))
		|| asn1c_inline_named_bits_padded(arg, fe)
		/* predefined in PER and OER, by the class or by the member */
		|| asn1c_inline_predefined(arg, fe)
		|| asn1c_inline_predefined(arg, memb)) ? fe : NULL;
}

/*
 * Is the member typed by a class field (CL.&f) whose type is a SEQUENCE, SET,
 * CHOICE, SEQUENCE OF or SET OF written in the class? Its C structure has a
 * name of its own, not the name of a type.
 */
static int
class_field_own_composite(arg_t *arg, asn1p_expr_t *memb) {
	asn1p_expr_t *fe = class_field_own_type(arg, memb);
	return fe && (fe->expr_type & ASN_CONSTR_MASK);
}

/*
 * The first member of `t`, or of a type written inside it, whose type is the
 * class field type `fe` written in the class (see class_field_own_type()).
 */
static asn1p_expr_t *
find_class_field_member(arg_t *arg, asn1p_expr_t *t, asn1p_expr_t *fe) {
	asn1p_expr_t *m, *sub;
	TQ_FOR(m, &(t->members), next) {
		if(class_field_own_type(arg, m) == fe) return m;
		sub = find_class_field_member(arg, m, fe);
		if(sub) return sub;
	}
	return NULL;
}

/*
 * The name of the descriptor that a member of the type being compiled (or a
 * type inside it) typed by the class field type `fe`, written in the class,
 * has in this file: the table of the values of an identifier field of such a
 * type refers to it (all members are copies of the one field type). NULL when
 * the file has no such member.
 */
const char *
asn1c_class_field_member_desc(arg_t *arg, asn1p_expr_t *context,
		asn1p_expr_t *fe, char *buf, size_t size) {
	asn1p_expr_t *top = context, *m;
	while(top->parent_expr) top = top->parent_expr;
	m = find_class_field_member(arg, top, fe);
	if(!m) return NULL;
	/* MKID() has a buffer of its own that class_field_copy_index() may
	 * reuse: call it first */
	int idx = class_field_copy_index(arg, m, fe);
	snprintf(buf, size, "asn_DEF_%s_%d", MKID(m), idx);
	return buf;
}

int
asn1c_lang_C_type_SEx_OF(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *memb = TQ_FIRST(&expr->members);
	int saved_target = arg->target->target;
	anon_typedef_t anon;
	asn1p_expr_t *open_el = sof_open_element(expr);
	asn1c_ioc_table_and_objset_t open_tao = { 0, 0, 0 };

	DEPENDENCIES;
	all_defs_global_unique(arg);

	if(open_el && sof_open_check(arg, expr, open_el, &open_tao)) return -1;

	if(arg->embed) {
		if (expr->_anonymous_type) {
			anon_typedef_begin(arg, &anon, saved_target);
			OUT("typedef ");
		}
		OUT("%s {\n", c_name(arg).full_name);
	} else {
		OUT("typedef %s {\n", c_name(arg).full_name);
	}

	INDENT(+1);
	OUT("A_%s_OF(",
		(arg->expr->expr_type == ASN_CONSTR_SET_OF)
			? "SET" : "SEQUENCE");

	/*
	 * README README
	 * The implementation of the A_SET_OF() macro is already indirect.
	 */
	memb->marker.flags |= EM_INDIRECT;

	/*
	 * An element typed by a class field (CL.&f) is a copy of the field's
	 * type (asn1c_lang_C_type_REFERENCE()): it is written out as the
	 * field's type is, when that is written in the class.
	 */
	if(open_el
	|| memb->expr_type & ASN_CONSTR_MASK
	|| ((memb->expr_type == ASN_BASIC_ENUMERATED
		|| (0 /* -- prohibited by X.693:8.3.4 */
			&& memb->expr_type == ASN_BASIC_INTEGER))
	    	&& expr_elements_count(arg, memb))
	/*
	 * An INTEGER that fits an unsigned long has its own type descriptor
	 * (see emit_member_table() and asn1c_lang_C_type_SIMPLE_TYPE()).
	 */
	|| (memb->expr_type == ASN_BASIC_INTEGER
		&& asn1c_type_fits_long(arg, memb) == FL_FITS_UNSIGN)
	/* A float-narrowed REAL likewise (NativeReal with specifics). */
	|| (memb->expr_type == ASN_BASIC_REAL
		&& asn1c_REAL_storage(arg, memb) == RL_FITS_FLOAT32)
	/* and one of base 10 values only */
	|| asn1c_inline_real_base(arg, memb)
	/* a named-bit BIT STRING with a size lower bound likewise */
	|| asn1c_inline_named_bits_padded(arg, memb)
	/* and one which its own constraint makes predefined */
	|| asn1c_inline_predefined(arg, memb)
	|| class_field_own_type(arg, memb)
	/* and one with a member table of its own */
	|| (memb->expr_type == A1TC_REFERENCE && memb->real_variant)
	/* and one with a tag before a tag, which the member cannot say */
	|| memb->tag.inner_count) {
		arg_t tmp;
		asn1p_expr_t *tmp_memb = memb;
		enum asn1p_expr_marker_e flags = memb->marker.flags;
		arg->embed++;
			tmp = *arg;
			tmp.expr = tmp_memb;
			tmp_memb->marker.flags &= ~EM_INDIRECT;
			tmp_memb->_anonymous_type = 1;
			if(tmp_memb->Identifier == 0) {
				tmp_memb->Identifier = strdup("Member");
				if(0)
				tmp_memb->Identifier = strdup(
					asn1c_make_identifier(0,
						expr, "Member", 0));
				assert(tmp_memb->Identifier);
			}
			/*
			 * An error in the element (FATAL) leaves the output
			 * wherever the element was writing: stop here.
			 */
			if(open_el
				? asn1c_lang_C_OpenType(&tmp, &open_tao,
					tmp_memb->reference->components[1].name)
				: tmp.default_cb(&tmp, NULL)) {
				tmp_memb->marker.flags = flags;
				arg->embed--;
				return -1;
			}
			tmp_memb->marker.flags = flags;
		arg->embed--;
		assert(arg->target->target == OT_TYPE_DECLS ||
				arg->target->target == OT_FWD_DEFS);
	} else {
		OUT("%s", asn1c_type_name(arg, memb,
			(memb->marker.flags & EM_UNRECURSE)
				? TNF_RSAFE : TNF_CTYPE));
	}
	/* README README (above) */
	if(0 && (memb->marker.flags & EM_INDIRECT))
		OUT(" *");
	OUT(") list;\n");
	INDENT(-1);

	PCTX_DEF;

	if (arg->embed && expr->_anonymous_type) {
		OUT("} %s%s;\n", (expr->marker.flags & EM_INDIRECT)?"*":"",
			c_name(arg).base_name);

		anon_typedef_end(arg, &anon);
		REDIR(saved_target);

		OUT("%s%s", (expr->marker.flags & EM_INDIRECT)?"*":"",
			c_name(arg).base_name);
	} else {
		OUT("} %s%s", (expr->marker.flags & EM_INDIRECT)?"*":"",
			arg->embed ? c_name(arg).as_member : c_name(arg).short_name);
		if(!expr->_anonymous_type) OUT(";\n");
	}

	/*
	 * SET OF/SEQUENCE OF definition
	 */
	return asn1c_lang_C_type_SEx_OF_def(arg,
		(arg->expr->expr_type == ASN_CONSTR_SEQUENCE_OF));
}

static int
asn1c_lang_C_type_SEx_OF_def(arg_t *arg, int seq_of) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *v;
	int tags_count;
	int all_tags_count;
	enum tvm_compat tv_mode;
	int saved_target = arg->target->target;

	/*
	 * Print out the table according to which parsing is performed.
	 */
	if(seq_of) {
		GEN_INCLUDE_STD("constr_SEQUENCE_OF");
	} else {
		GEN_INCLUDE_STD("constr_SET_OF");
	}
	if(!arg->embed)
		GEN_DECLARE("SET_OF", expr);	/* asn_DEF_xxx */

	/*
	 * An element with a simple table constraint (CL.&id ({S})) is
	 * restricted to the ids of the set (X.682 10.6 b), as a component of a
	 * SEQUENCE is: its object set table is needed by its constraint.
	 */
	if(!sof_open_element(expr)
	   && emit_member_own_table(arg, TQ_FIRST(&(expr->members))))
		return -1;

	REDIR(OT_STAT_DEFS);

	/*
	 * Print out the table according to which parsing is performed.
	 */
	if(!(expr->_type_referenced)) OUT("static ");
	mark_optional_additions(expr);
	OUT("asn_TYPE_member_t asn_MBR_%s_%d[] = {\n",
		c_name(arg).part_name, expr->_type_unique_index);
	INDENT(+1);
		v = TQ_FIRST(&(expr->members));
		/*
		 * The name of a constructed element is part of the C names of its
		 * type and stays: the Go backend reads it after this pass.
		 */
		/* "Member" is the name that the type above gave an unnamed one */
		int keep_name = v->Identifier != NULL
				&& (v->expr_type & ASN_CONSTR_MASK)
				&& strcmp(v->Identifier, "Member") != 0;
		if(!v->Identifier) {
			v->Identifier = strdup("Member");
			assert(v->Identifier);
		}
		v->_anonymous_type = 1;
		arg->embed++;
		if(sof_open_element(expr)) {
			/* An open type element (checked when the type was declared) */
			arg_t harg = *arg;
			asn1c_ioc_table_and_objset_t otao;
			harg.expr = expr->parent_expr;
			otao = asn1c_get_ioc_table_open(&harg, v);
			if(!otao.ioct || emit_member_table(arg, v, &otao)) {
				arg->embed--;
				return -1;
			}
		} else {
			asn1c_ioc_table_and_objset_t mtao = member_own_table(arg, v);
			if(emit_member_table(arg, v, mtao.ioct ? &mtao : NULL)) {
				arg->embed--;
				return -1;
			}
		}
		arg->embed--;
		if(!keep_name) {
			if(strcmp(v->Identifier, "Member"))
				remember_element_name(v, v->Identifier);
			free(v->Identifier);
			v->Identifier = (char *)NULL;
		}
	INDENT(-1);
	OUT("};\n");

	/*
	 * Print out asn_DEF_<type>_[all_]tags[] vectors.
	 */
	tv_mode = emit_tags_vectors(arg, expr, &tags_count, &all_tags_count);

	if(!(expr->_type_referenced)) OUT("static ");
	OUT("asn_SET_OF_specifics_t asn_SPC_%s_specs_%d = {\n",
		MKID(expr), expr->_type_unique_index);
	INDENTED(
		OUT("sizeof(%s),\n", c_name(arg).full_name);
		OUT("offsetof(%s, _asn_ctx),\n", c_name(arg).full_name);
		{
		int as_xvl = expr_as_xmlvaluelist(arg, v);
		OUT("%d,\t/* XER encoding is %s */\n",
			as_xvl,
			as_xvl ? "XMLValueList" : "XMLDelimitedItemList");
		}
	);
	OUT("};\n");

	/*
	 * Emit asn_DEF_xxx table.
	 */
	real_tables_ioc = 0;
	if(emit_type_DEF(arg, expr, tv_mode, tags_count, all_tags_count, 1,
			ETD_HAS_SPECIFICS)) {
		REDIR(saved_target);
		return -1;
	}

	REDIR(saved_target);

	return 0;
} /* _SEx_OF_def() */

/*
 * -fopen-type-unknown: a CHOICE with an extension marker keeps an extension
 * addition it does not know (X.680 6 b) as the alternative <T>_PR_unknown,
 * a CHOICE_unknown_t as received (skeletons/CHOICE_unknown.h). An open type
 * CHOICE has its own (TM_OTUNKNOWN, OPEN_TYPE_raw_t).
 */
static int
choice_has_unknown_alt(arg_t *arg, asn1p_expr_t *expr) {
	return (arg->flags & A1C_OPEN_TYPE_UNKNOWN)
	       && expr->expr_type == ASN_CONSTR_CHOICE
	       && !(expr->_mark & TM_OTUNKNOWN)
	       && compute_extensions_start(expr) != -1;
}

static int open_member_test(const asn1p_expr_t *m);
static int asn1c_lang_C_OpenType(arg_t *arg,
                                 asn1c_ioc_table_and_objset_t *opt_ioc,
                                 const char *column_name);

/*
 * The CHOICE has an alternative that is an open type selected by a component
 * relation ("v C.&Value({S}{@id})"): its identifier is a component of an
 * enclosing SEQUENCE or SET, outside the CHOICE (X.682 10.9, 10.14), and
 * the CHOICE gets the object set table, the type selector and the open type
 * structure, as a SEQUENCE with such a member does.
 */
static int
choice_has_open_alt(const asn1p_expr_t *expr) {
	const asn1p_expr_t *m;
	if(expr->expr_type != ASN_CONSTR_CHOICE) return 0;
	TQ_FOR(m, &(expr->members), next) {
		const asn1p_constraint_t *crc;
		if(m->expr_type == A1TC_EXTENSIBLE || !open_member_test(m)) continue;
		crc = asn1p_get_component_relation_constraint(m->combined_constraints);
		if(crc && crc->el_count > 1) return 1;
	}
	return 0;
}

int
asn1c_lang_C_type_CHOICE(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *v;
	int saved_target = arg->target->target;
	anon_typedef_t anon;
	asn1c_ioc_table_and_objset_t ioc_tao = { 0, 0, 0 };

	DEPENDENCIES;
	all_defs_global_unique(arg);

	if(choice_has_open_alt(expr)) {
		ioc_tao = asn1c_get_ioc_table_c(arg);
		if(ioc_tao.ioct && !only_value_set_members(arg, expr)) {
			if(emit_ioc_table(arg, expr, ioc_tao)) return -1;
			if(emit_open_member_tables(arg)) return -1;
			/* emit_ioc_table() leaves the output at OT_IOC_TABLES */
			REDIR(saved_target);
		} else if(ioc_tao.fatal_error) {
			return -1;
		}
	}

	if(choice_has_unknown_alt(arg, expr)) {
		TQ_FOR(v, &(expr->members), next) {
			if(v->Identifier && strcmp(v->Identifier, "unknown") == 0) {
				FATAL("Alternative \"unknown\" of %s clashes with the "
					"alternative kept by -fopen-type-unknown (%s_PR_unknown)",
					expr->Identifier ? expr->Identifier : "CHOICE",
					expr->Identifier ? expr->Identifier : "CHOICE");
				return -1;
			}
		}
	}

	REDIR(OT_DEPS);

	OUT("typedef %s {\n", c_name(arg).presence_enum);
	INDENTED(
		int skipComma = 1;
		int ot_unknown = (expr->_mark & TM_OTUNKNOWN)
		                 || choice_has_unknown_alt(arg, expr);
		OUT("%s", c_presence_name(arg, 0));
		OUT("%s\t/* No components present */\n",
			(!TQ_FIRST(&(expr->members)) && !ot_unknown) ? "" : ",");
		TQ_FOR(v, &(expr->members), next) {
			if(skipComma) skipComma = 0;
			else if (v->expr_type == A1TC_EXTENSIBLE && !TQ_NEXT(v, next)) OUT("\n");
			else OUT(",\n");
			if(v->expr_type == A1TC_EXTENSIBLE) {
				OUT("/* Extensions may appear below */\n");
				skipComma = 1;
				continue;
			}
            OUT("%s", c_presence_name(arg, v));
		}
		if(ot_unknown) {
			/* -fopen-type-unknown: an id the object set does not know */
			if(TQ_FIRST(&(expr->members))) OUT(",\n");
			OUT("%s", c_presence_unknown_name(arg));
		}
		OUT("\n");
	);
	OUT("} %s;\n", c_name(arg).presence_name);

	REDIR(saved_target);

	if(arg->embed) {
		if (expr->_anonymous_type) {
			anon_typedef_begin(arg, &anon, saved_target);
			OUT("typedef ");
		}
		OUT("%s {\n", c_name(arg).full_name);
	} else {
		REDIR(OT_TYPE_DECLS);
		OUT("typedef %s {\n", c_name(arg).full_name);
	}

	INDENTED(
		OUT("%s present;\n", c_name(arg).presence_name);
		OUT("union ");
		if(UNNAMED_UNIONS == 0) {
			out_name_chain(arg, ONC_force_compound_name);
			OUT("_u ");
		}
		OUT("{\n");
		TQ_FOR(v, &(expr->members), next) {
			if(ioc_tao.ioct && is_open_type(arg, v, &ioc_tao)) {
				arg_t tmp_arg = *arg;
				tmp_arg.embed++;
				INDENT(+1);
				tmp_arg.expr = v;
				asn1c_ioc_table_and_objset_t own_store;
				asn1c_ioc_table_and_objset_t *own_tao;
				if(open_member_tao(arg, v, &ioc_tao, &own_store, &own_tao))
					return -1;
				if(asn1c_lang_C_OpenType(&tmp_arg, own_tao,
				                         v->reference->components[1].name))
					return -1;
				INDENT(-1);
			} else {
				EMBED_WITH_IOCT(v, ioc_tao);
			}
		}
		if(expr->_mark & TM_OTUNKNOWN)
			INDENTED(OUT("OPEN_TYPE_raw_t\t unknown;\n"));
		else if(choice_has_unknown_alt(arg, expr))
			INDENTED(OUT("CHOICE_unknown_t\t unknown;\n"));
		if(UNNAMED_UNIONS)	OUT("};\n");
		else			OUT("} choice;\n");
	);

	PCTX_DEF;

	if (arg->embed && expr->_anonymous_type) {
		OUT("} %s%s;\n", (expr->marker.flags & EM_INDIRECT)?"*":"",
			c_name(arg).base_name);

		anon_typedef_end(arg, &anon);
		REDIR(saved_target);

		OUT("%s%s", (expr->marker.flags & EM_INDIRECT)?"*":"",
			c_name(arg).base_name);
	} else {
		OUT("} %s%s", (expr->marker.flags & EM_INDIRECT)?"*":"",
			arg->embed ? c_name(arg).as_member : c_name(arg).short_name);
	}
	if(!expr->_anonymous_type) OUT(";\n");

	return asn1c_lang_C_type_CHOICE_def(arg);
}

static ssize_t
find_column_index(arg_t *arg, const asn1c_ioc_table_and_objset_t *opt_ioc,
                  const char *column_name) {
    (void)arg;

    if(!opt_ioc || !opt_ioc->ioct || !column_name) {
        return -1;
    }

    if(opt_ioc->ioct->rows == 0) {
        return 0;   /* No big deal. Just no data */
    } else {
        for(size_t clmn = 0; clmn < opt_ioc->ioct->row[0]->columns; clmn++) {
            if(strcmp(opt_ioc->ioct->row[0]->column[clmn].field->Identifier,
                      column_name) == 0) {
                return clmn;
            }
        }
        return -1;
    }

}

/*
 * Every open type member of one top-level type gets its own CHOICE whose
 * alternatives are copies of the objects' types. A copy keeps the unique
 * index of its original, and the names of the static tables, helper
 * functions and nested definitions of an alternative are made of that
 * index, so a second use of the same alternative in the same top-level type
 * (two open type members or lists of open type elements of one object set)
 * would define the same names twice. The second and later copies get
 * indices of their own, the first keeps the original (and its names).
 */
struct ot_alt_seen {
	const asn1p_expr_t *root;
	int index;
	char *id;
};
static struct ot_alt_seen *ot_alt_seen_list;
static size_t ot_alt_seen_count;
static size_t ot_alt_seen_size;
#define OT_ALT_FIRST_INDEX 1000000
static int ot_alt_next_index = OT_ALT_FIRST_INDEX;

static void
open_type_alt_renumber(asn1p_expr_t *e) {
	asn1p_expr_t *v;
	e->_type_unique_index = ot_alt_next_index++;
	TQ_FOR(v, &(e->members), next) {
		open_type_alt_renumber(v);
	}
}

/*
 * With -fall-defs-global the descriptor of a type written inside a type
 * (asn_DEF_<name>_<index>, also that of an open type) is a global symbol,
 * but the index only numbers the type inside its top-level type: two types
 * with a member of the same name at the same place define it twice. The
 * first type keeps its names; a node of a later type that repeats a name
 * takes a fresh index from the counter that numbers the alternatives of the
 * open types, which no type of the module has.
 */
struct gdef_claim {
	const void *unit;
	const void *root;
	char *id;
	int index;
};
static struct gdef_claim *gdef_list;
static size_t gdef_count;
static size_t gdef_size;

static int
gdef_has_global_desc(arg_t *arg, asn1p_expr_t *e) {
	const asn1p_ref_t *r = e->reference;
	return asn1c_type_has_inline_desc(arg, e)
	       /* the element of a list typed by a class field type written in
		* the class (its copy has a descriptor of its own) */
	       || (e->expr_type == A1TC_REFERENCE && e->parent_expr
		   && (e->parent_expr->expr_type == ASN_CONSTR_SEQUENCE_OF
		       || e->parent_expr->expr_type == ASN_CONSTR_SET_OF)
		   && class_field_own_type(arg, e) != NULL)
	       /* a [[ ]] group */
	       || expr_is_ext_group(e)
	       /* the element of a list, with a descriptor of its own */
	       || (e->_anonymous_type && open_type_alt_defines_names(e))
	       /* an open type: C.&Type, a type field (its name is capitalized) */
	       || (e->expr_type == A1TC_REFERENCE && r && r->comp_count
		   && r->components[r->comp_count - 1].name[0] == '&'
		   && strrchr(r->components[r->comp_count - 1].name, '&')[1] >= 'A'
		   && strrchr(r->components[r->comp_count - 1].name, '&')[1] <= 'Z');
}

/* Static descriptors share a namespace only within one output file. */
static const void *
gdef_unit(const arg_t *arg) {
	return (arg->flags & A1C_ALL_DEFS_GLOBAL) ? NULL : arg->target;
}

/* Has a type other than `root` the name asn_DEF_<id>_<index>? */
static int
gdef_taken(arg_t *arg, const void *root, const char *id, int index) {
	size_t k;
	for(k = 0; k < gdef_count; k++) {
		const struct gdef_claim *o = &gdef_list[k];
		if(o->unit != gdef_unit(arg)) continue;
		if(o->root != root && o->index == index && !strcmp(o->id, id))
			return 1;
	}
	return 0;
}

static void
gdef_claim(arg_t *arg, const void *root, const char *id, int index) {
	size_t k;
	for(k = 0; k < gdef_count; k++) {
		const struct gdef_claim *o = &gdef_list[k];
		if(o->unit != gdef_unit(arg)) continue;
		if(o->root == root && o->index == index && !strcmp(o->id, id))
			return;
	}
	if(gdef_count == gdef_size) {
		size_t ns = gdef_size ? gdef_size * 2 : 32;
		struct gdef_claim *nl = realloc(gdef_list, ns * sizeof(*nl));
		if(!nl) return;
		gdef_list = nl;
		gdef_size = ns;
	}
	gdef_list[gdef_count].id = strdup(id);
	if(!gdef_list[gdef_count].id) return;
	gdef_list[gdef_count].unit = gdef_unit(arg);
	gdef_list[gdef_count].root = root;
	gdef_list[gdef_count].index = index;
	gdef_count++;
}

static void
gdef_visit(arg_t *arg, const asn1p_expr_t *root, asn1p_expr_t *e) {
	asn1p_expr_t *v;
	if(gdef_has_global_desc(arg, e)) {
		char id[320];
		snprintf(id, sizeof(id), "%s", MKID(e));
		if(gdef_taken(arg, root, id, e->_type_unique_index))
			e->_type_unique_index = ot_alt_next_index++;
		gdef_claim(arg, root, id, e->_type_unique_index);
	}
	TQ_FOR(v, &(e->members), next) {
		gdef_visit(arg, root, v);
	}
}

/*
 * The names of the descriptors inside the copy of a class field type for
 * the member `memb` (see class_field_copy_make_unique()): does another
 * member have one of them? With `claim`, they are the member's.
 */
static int
gdef_copy_names(arg_t *arg, const void *root, asn1p_expr_t *copy, int claim) {
	asn1p_expr_t *v;
	int taken = 0;
	TQ_FOR(v, &(copy->members), next) {
		if(gdef_has_global_desc(arg, v)) {
			char id[320];
			snprintf(id, sizeof(id), "%s", MKID(v));
			if(claim) gdef_claim(arg, root, id, v->_type_unique_index);
			else if(gdef_taken(arg, root, id, v->_type_unique_index))
				taken = 1;
		}
		if(gdef_copy_names(arg, root, v, claim)) taken = 1;
	}
	return taken;
}

/*
 * With -fall-defs-global, the types written in the objects of an object set
 * (TYPE SEQUENCE OF BOOLEAN) are inline members of the open type of every
 * type that uses the set, and the table of the set in the file of each type
 * refers to the descriptor of the first use. The object value is shared by
 * all of them: the first type that finds its name taken by another type gives
 * the value an index of its own, before the table is written and the
 * alternative is made from it. (The types that follow find the new index
 * taken in turn.)
 */
static void
gdef_object_types(arg_t *arg, const asn1p_ioc_table_t *ioct) {
	const asn1p_expr_t *root;
	size_t rn, cn;
	if(!(arg->flags & A1C_ALL_DEFS_GLOBAL) || !ioct || !arg->expr) return;
	root = arg->expr;
	while(root->parent_expr) root = root->parent_expr;
	for(rn = 0; rn < ioct->rows; rn++) {
		for(cn = 0; cn < ioct->row[rn]->columns; cn++) {
			asn1p_expr_t *v = ioct->row[rn]->column[cn].value;
			char id[320];
			if(!v || v->meta_type != AMT_TYPE
			   || !((v->expr_type & ASN_CONSTR_MASK)
				|| v->expr_type == ASN_BASIC_ENUMERATED))
				continue;
			snprintf(id, sizeof(id), "%s", MKID(v));
			if(gdef_taken(arg, root, id, v->_type_unique_index))
				v->_type_unique_index = ot_alt_next_index++;
			gdef_claim(arg, root, id, v->_type_unique_index);
		}
	}
}

/* Does the type `e`, or a type inside it, have an open type (C.&Type) that
 * is selected through the object set `objset`? */
static int
gdef_uses_objset(arg_t *arg, asn1p_expr_t *e, const asn1p_expr_t *objset) {
	asn1p_expr_t *v;
	TQ_FOR(v, &(e->members), next) {
		const asn1p_ref_t *r = v->reference;
		if(v->expr_type == A1TC_REFERENCE && r && r->comp_count
		   && r->components[r->comp_count - 1].name[0] == '&'
		   && strrchr(r->components[r->comp_count - 1].name, '&')[1] >= 'A'
		   && strrchr(r->components[r->comp_count - 1].name, '&')[1] <= 'Z') {
			asn1c_ioc_table_and_objset_t t =
				asn1c_get_ioc_table_for_member(arg, v);
			if(t.ioct && t.objset == objset) return 1;
		}
		if(gdef_uses_objset(arg, v, objset)) return 1;
	}
	return 0;
}

void
asn1c_gdef_object_types(arg_t *arg, asn1c_ioc_table_and_objset_t ioc_tao) {
	const asn1p_expr_t *root;
	if(!(arg->flags & A1C_ALL_DEFS_GLOBAL) || !ioc_tao.ioct || !arg->expr)
		return;
	root = arg->expr;
	while(root->parent_expr) root = root->parent_expr;
	/* The table of a type without such an open type refers to the
	 * descriptor of the type that defines it: it keeps what it finds */
	if(!gdef_uses_objset(arg, (asn1p_expr_t *)(uintptr_t)root,
			     ioc_tao.objset))
		return;
	gdef_object_types(arg, ioc_tao.ioct);
}

static void
all_defs_global_unique(arg_t *arg) {
	asn1p_expr_t *v;
	if(arg->embed || !(arg->flags & A1C_ALL_DEFS_GLOBAL)) return;
	TQ_FOR(v, &(arg->expr->members), next) {
		gdef_visit(arg, arg->expr, v);
	}
}

/*
 * Does the node define static tables, helper functions or nested
 * definitions whose names are made of its identifier and unique index?
 * (A plain unconstrained member of a built-in type defines none.)
 */
static int
open_type_alt_defines_names(const asn1p_expr_t *e) {
	return e->constraints || e->combined_constraints
	       || TQ_FIRST(&(e->members))
	       || e->expr_type == ASN_CONSTR_SEQUENCE_OF
	       || e->expr_type == ASN_CONSTR_SET_OF;
}

/*
 * The components of an object's inline type were never numbered (they all
 * have index 0), so two alternatives with a component of the same name, or
 * a component and a nested component of one alternative with the same name,
 * define the same names. Collect the alternative and every descendant that
 * defines names (their identifier and unique index make the names).
 */
static size_t
open_type_alt_collect(const asn1p_expr_t *e, int is_alt,
                      const asn1p_expr_t **out, size_t n) {
	const asn1p_expr_t *v;
	/* (a type with several tags has a descriptor of its own) */
	if(is_alt || open_type_alt_defines_names(e) || e->tag.inner_count) {
		if(out) out[n] = e;
		n++;
	}
	TQ_FOR(v, &(e->members), next) {
		n = open_type_alt_collect(v, 0, out, n);
	}
	return n;
}

static int
open_type_alt_key_equal(const asn1p_expr_t *a, const asn1p_expr_t *b) {
	return a->_type_unique_index == b->_type_unique_index
	       && strcmp(a->Identifier ? a->Identifier : "",
	                 b->Identifier ? b->Identifier : "") == 0;
}

static int
open_type_alt_seen(const asn1p_expr_t *root, const asn1p_expr_t *e) {
	const char *id = e->Identifier ? e->Identifier : "";
	size_t k;
	for(k = 0; k < ot_alt_seen_count; k++) {
		const struct ot_alt_seen *o = &ot_alt_seen_list[k];
		/* The instances of a parameterized type share one file, and
		 * so their names: compare the type, not the instance. */
		if(o->root->module == root->module
		   && strcmp(o->root->Identifier, root->Identifier) == 0
		   && o->index == e->_type_unique_index
		   && strcmp(o->id, id) == 0)
			return 1;
	}
	return 0;
}

static void
open_type_alt_remember(const asn1p_expr_t *root, const asn1p_expr_t *e) {
	struct ot_alt_seen *o;
	if(ot_alt_seen_count == ot_alt_seen_size) {
		size_t ns = ot_alt_seen_size ? ot_alt_seen_size * 2 : 16;
		struct ot_alt_seen *nl = realloc(ot_alt_seen_list, ns * sizeof(*nl));
		if(!nl) return;
		ot_alt_seen_list = nl;
		ot_alt_seen_size = ns;
	}
	o = &ot_alt_seen_list[ot_alt_seen_count];
	o->root = root;
	o->index = e->_type_unique_index;
	o->id = strdup(e->Identifier ? e->Identifier : "");
	if(o->id) ot_alt_seen_count++;
}

/*
 * The element of a list whose type is a class field type written in the
 * class (SEQUENCE OF CL.&s) is not numbered either, but has a descriptor of
 * its own: asn_DEF_Member_0 is defined twice when another list element of
 * the type has one. The later one gets an index of its own.
 */
static void
open_type_alt_number_elements(arg_t *arg, const asn1p_expr_t *root,
                              asn1p_expr_t *e) {
	asn1p_expr_t *v;
	TQ_FOR(v, &(e->members), next) {
		if(e->expr_type == ASN_CONSTR_SEQUENCE_OF
		   || e->expr_type == ASN_CONSTR_SET_OF) {
			int of_class = class_field_own_type(arg, v) != NULL;
			if(of_class || (v->expr_type & ASN_CONSTR_MASK)
			   || v->expr_type == ASN_BASIC_ENUMERATED) {
				static char any_name[] = "\1element";
				static char class_name[] = "\1class element";
				asn1p_expr_t key = *v;
				key.Identifier = of_class ? any_name : class_name;
				if(open_type_alt_seen(root, &key))
					v->_type_unique_index =
						key._type_unique_index =
							ot_alt_next_index++;
				key.Identifier = any_name;
				open_type_alt_remember(root, &key);
				if(of_class) {
					key.Identifier = class_name;
					open_type_alt_remember(root, &key);
				}
			}
		}
		open_type_alt_number_elements(arg, root, v);
	}
}

/*
 * The alternative itself is a second use if its names were seen: all of it
 * is renumbered. Otherwise its own names stay (the object set's table refers
 * to its descriptor) and only the descendants whose names were seen, or
 * repeat within the alternative, get indices of their own.
 */
static void
open_type_alt_make_unique(const arg_t *arg, asn1p_expr_t *alt) {
	const asn1p_expr_t *root = arg->expr;
	const asn1p_expr_t **nodes;
	asn1p_expr_t *v;
	size_t count, i, j;
	int collide = 0;

	while(root->parent_expr) root = root->parent_expr;

	if(open_type_alt_seen(root, alt)) {
		open_type_alt_renumber(alt);
		return;
	}

	count = open_type_alt_collect(alt, 1, NULL, 0);
	nodes = calloc(count, sizeof(*nodes));
	if(!nodes) return;
	open_type_alt_collect(alt, 1, nodes, 0);

	for(i = 1; i < count && !collide; i++) {
		if(open_type_alt_seen(root, nodes[i])) collide = 1;
		for(j = 0; j < i && !collide; j++) {
			if(open_type_alt_key_equal(nodes[i], nodes[j])) collide = 1;
		}
	}

	if(collide) {
		TQ_FOR(v, &(alt->members), next) {
			open_type_alt_renumber(v);
		}
		open_type_alt_remember(root, alt);
	} else {
		for(i = 0; i < count; i++) open_type_alt_remember(root, nodes[i]);
	}
	free(nodes);
	open_type_alt_number_elements((arg_t *)(uintptr_t)arg, root, alt);
}

/*
 * The name of the type of an open type alternative which names one and has a
 * descriptor of its own: the XML name of its values (X.681 14.12), not the
 * identifier which open_type_disambiguate_id() made unique. Any other type:
 * its identifier.
 */
static const char *
open_type_alt_type_name(const asn1p_expr_t *expr) {
	const asn1p_ref_t *ref = expr->reference;

	if(expr->parent_expr
	   && expr->parent_expr->expr_type == ASN_CONSTR_OPEN_TYPE
	   && expr->meta_type == AMT_TYPEREF
	   && expr->expr_type == A1TC_REFERENCE && ref && ref->comp_count
	   && ref->components[ref->comp_count - 1].name[0] != '&')
		return ref->components[ref->comp_count - 1].name;
	return expr->Identifier;
}

/* 0 if the two names differ in the case of letters at most */
static int
open_type_nocase_cmp(const char *a, const char *b) {
    while(*a && tolower((unsigned char)*a) == tolower((unsigned char)*b))
        a++, b++;
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

/*
 * The C names of an alternative: its member in the union (with the check for
 * C keywords) and the name in the presence enum (without).
 */
static int
open_type_same_c_names(asn1p_expr_t *a, asn1p_expr_t *b,
                       int (*cmp)(const char *, const char *)) {
    static const enum ami_flags_e flags[] = { AMI_CHECK_RESERVED, 0 };
    for(size_t i = 0; i < sizeof(flags) / sizeof(flags[0]); i++) {
        char *id = strdup(asn1c_make_identifier(flags[i], a, (char *)0));
        int same = id && !cmp(id, asn1c_make_identifier(flags[i], b, (char *)0));
        free(id);
        if(same) return 1;
    }
    return 0;
}

static int
open_type_c_name_taken(asn1p_expr_t *choice, asn1p_expr_t *m,
                       int (*cmp)(const char *, const char *)) {
    asn1p_expr_t *v;
    TQ_FOR(v, &(choice->members), next) {
        if(v->Identifier && open_type_same_c_names(v, m, cmp)) return 1;
    }
    return 0;
}

/* Is the C name of `m` that of a type or value of one of the modules? */
static int
open_type_module_name_taken(asn1p_t *asn, asn1p_expr_t *m) {
    asn1p_module_t *mod;
    asn1p_expr_t *e;
    TQ_FOR(mod, &(asn->modules), mod_next) {
        TQ_FOR(e, &(mod->members), next) {
            if(e->Identifier && open_type_same_c_names(e, m, open_type_nocase_cmp))
                return 1;
        }
    }
    return 0;
}

/*
 * Give the alternative `m` a name that no earlier alternative of the open
 * type has, as ASN.1 text and as C name: _2, _3, ... in the order of the
 * objects. Two different types can have one C name: (0..5) and (0 | 5).
 * A name made only because of the C name also differs from the others and
 * from the names of the modules when the case of the letters is ignored.
 * The XML and JSON names of the value are those of its type and do not use
 * this identifier.
 */
static void
open_type_disambiguate_id(asn1p_t *asn, asn1p_expr_t *choice,
                          asn1p_expr_t *m) {
    int same_text, same_c_name;
    if(!m->Identifier)
        return;
    same_text = asn1p_lookup_child(choice, m->Identifier) != NULL;
    same_c_name = open_type_c_name_taken(choice, m, strcmp);
    if(!same_text && !same_c_name)
        return;
    char *id = m->Identifier;
    size_t len = strlen(id) + 16;
    char *buf = malloc(len);
    if(!buf) return;
    for(unsigned int k = 2; ; k++) {
        snprintf(buf, len, "%s_%u", id, k);
        if(asn1p_lookup_child(choice, buf)) continue;
        m->Identifier = buf;
        if(!open_type_c_name_taken(choice, m, strcmp)
           && (same_text
               || (!open_type_c_name_taken(choice, m, open_type_nocase_cmp)
                   && !open_type_module_name_taken(asn, m))))
            break;
    }
    free(id);
}

/* The name of the alternative `m` which is added to the CHOICE `choice` of an
 * open type: the Go backend names its alternatives by the same rule */
void
asn1c_open_type_name_alternative(asn1p_t *asn, asn1p_expr_t *choice,
                                 asn1p_expr_t *m) {
    open_type_disambiguate_id(asn, choice, m);
}

static int
asn1c_lang_C_OpenType(arg_t *arg, asn1c_ioc_table_and_objset_t *opt_ioc,
                      const char *column_name) {
    arg_t tmp_arg = *arg;
    int ret;

    ssize_t column_index = find_column_index(arg, opt_ioc, column_name);
    if(column_index < 0) {
        FATAL("Open type generation attempted for %s, incomplete", column_name);
        return -1;
    }

    asn1p_expr_t *open_type_choice =
        asn1p_expr_new(arg->expr->_lineno, arg->expr->module);

    open_type_choice->Identifier = strdup(arg->expr->Identifier);
    open_type_choice->meta_type = AMT_TYPE;
    open_type_choice->expr_type = ASN_CONSTR_OPEN_TYPE;
    open_type_choice->_type_unique_index = arg->expr->_type_unique_index;
    open_type_choice->parent_expr = arg->expr->parent_expr;
    /* The element of a SET OF / SEQUENCE OF is an anonymous type */
    open_type_choice->_anonymous_type = arg->expr->_anonymous_type;
    /* An OPTIONAL (or extension) open type is a pointer in the structure,
     * as its member table entry (ATF_POINTER) says */
    open_type_choice->marker.flags |= arg->expr->marker.flags & EM_INDIRECT;
    /* With "[1] [2] CL.&Type" (X.680 31.2.1) the member has the outermost
     * tag and the open type itself the others, all of them EXPLICIT */
    for(int n = 1; n <= arg->expr->tag.inner_count; n++) {
        struct asn1p_type_tag_s t = asn1p_tag_nth(&arg->expr->tag, n);
        if(n == 1) {
            open_type_choice->tag = t;
        } else {
            struct asn1p_inner_tag_s *in = &open_type_choice->tag
                .inner[open_type_choice->tag.inner_count++];
            in->tag_class = t.tag_class;
            in->tag_mode = t.tag_mode;
            in->tag_value = t.tag_value;
        }
    }

    /* the member of the CHOICE that holds the type of each row */
    asn1p_expr_t **row_memb =
        calloc(opt_ioc->ioct->rows ? opt_ioc->ioct->rows : 1,
               sizeof(*row_memb));
    if(!row_memb) return -1;

    size_t compound_alts = asn1c_compound_alts();

    for(size_t row = 0; row < opt_ioc->ioct->rows; row++) {
        struct asn1p_ioc_cell_s *cell =
            &opt_ioc->ioct->row[row]->column[column_index];
        size_t prev;

        if(!cell->value) continue;

        for(prev = 0; prev < row; prev++) {
            struct asn1p_ioc_cell_s *pcell =
                &opt_ioc->ioct->row[prev]->column[column_index];
            if(pcell->value && asn1c_open_type_same(arg->asn, pcell->value,
                                        cell->value))
                break;
        }
        if(prev < row) {
            row_memb[row] = row_memb[prev];
            continue;
        }

        asn1p_expr_t *m = asn1p_expr_clone_with_actuals(cell->value, 0);
        row_memb[row] = m;
        /* the constraints written in the object */
        if(m && ((m->expr_type & ASN_CONSTR_MASK)
                 || m->expr_type == A1TC_REFERENCE))
            real_mark_copy(arg, m, 0);
        open_type_disambiguate_id(arg->asn, open_type_choice, m);
        gdef_object_types(arg, opt_ioc->ioct);
        open_type_alt_make_unique(arg, m);
        asn1p_expr_add(open_type_choice, m);
        asn1c_name_as_compound(arg, m);
        if(arg->flags & A1C_ALL_DEFS_GLOBAL) {
            /* the names inside the alternative, among all the types */
            const asn1p_expr_t *groot = arg->expr;
            while(groot->parent_expr) groot = groot->parent_expr;
            gdef_visit(arg, groot, m);
        }
    }

    if((arg->flags & A1C_OPEN_TYPE_UNKNOWN) && opt_ioc->ioct->extensible) {
        /* X.681 14.10: an extensible set may carry ids this module does not
         * know; keep such a value as received (OPEN_TYPE_raw) */
        open_type_choice->_mark |= TM_OTUNKNOWN;
        GEN_INCLUDE_STD("OPEN_TYPE_raw");
    }

    tmp_arg.expr = open_type_choice;
    GEN_INCLUDE_STD("OPEN_TYPE");
    ret = asn1c_lang_C_type_CHOICE(&tmp_arg);
    for(size_t row = 0; ret == 0 && row < opt_ioc->ioct->rows; row++) {
        if(row_memb[row])
            asn1c_ioc_record_alternative(&tmp_arg, opt_ioc->objset,
                                         column_index, row, row_memb[row]);
    }
    free(row_memb);
    if(ret == 0 && arg->expr->marker.default_value
       && arg->expr->marker.default_value->type == ATV_OPEN_TYPE)
        ret = emit_open_type_default(arg, open_type_choice,
                                     opt_ioc->ioct);
    asn1c_compound_alts_drop(compound_alts);
    asn1p_expr_free(tmp_arg.expr);
    return ret;
}

static int
asn1c_lang_C_type_CHOICE_def(arg_t *arg) {
	int def_failed;
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *v;
	int elements;	/* Number of elements */
	tag2el_t *tag2el = NULL;
	int tag2el_count = 0;
	int tags_count;
	int all_tags_count;
	enum tvm_compat tv_mode;
	int *cmap = 0;
	int saved_target = arg->target->target;
	int ot_unknown;
	int ch_unknown;
	asn1c_ioc_table_and_objset_t ioc_tao = { 0, 0, 0 };

	/*
	 * Fetch every inner tag from the tag to elements map.
	 */
	if(_fill_tag2el_map(arg, &tag2el, &tag2el_count, -1, FTE_ALLTAGS)) {
		if(tag2el) free(tag2el);
		return -1;
	}

	/* An open type alternative: the table of its object set */
	if(choice_has_open_alt(expr)) {
		ioc_tao = asn1c_get_ioc_table_c(arg);
		if(ioc_tao.fatal_error) {
			if(tag2el) free(tag2el);
			return -1;
		}
	}

	GEN_INCLUDE_STD("constr_CHOICE");
	if(choice_has_unknown_alt(arg, expr))
		GEN_INCLUDE_STD("CHOICE_unknown");
	if(!arg->embed)
		GEN_DECLARE("CHOICE", expr);	/* asn_DEF_xxx */

	/*
	 * An alternative with a simple table constraint (id C.&id ({S})) is
	 * restricted to the ids of the set (X.682 10.6 b), as a component of a
	 * SEQUENCE is: its object set table is needed by its constraint.
	 */
	TQ_FOR(v, &(expr->members), next) {
		if(emit_member_own_table(arg, v))
			return -1;
	}

	REDIR(OT_STAT_DEFS);

	/*
	 * Print out the table according to which parsing is performed.
	 */
	ot_unknown = (expr->_mark & TM_OTUNKNOWN) ? 1 : 0;
	ch_unknown = choice_has_unknown_alt(arg, expr);
	if(expr_elements_count(arg, expr) || ot_unknown || ch_unknown) {

		if(!(expr->_type_referenced)) OUT("static ");
		OUT("asn_TYPE_member_t asn_MBR_%s_%d[] = {\n",
			c_name(arg).part_name, expr->_type_unique_index);

		elements = 0;
		INDENTED(TQ_FOR(v, &(expr->members), next) {
			asn1c_ioc_table_and_objset_t mtao;
			if(v->expr_type == A1TC_EXTENSIBLE)
				continue;
			mtao = ioc_tao.ioct ? ioc_tao : member_own_table(arg, v);
			if(emit_member_table(arg, v, mtao.ioct ? &mtao : NULL))
				return -1;
			elements++;
		});
		if(ot_unknown) {
			/* -fopen-type-unknown: the value of an id the object set does
			 * not know, kept as received (last, after every row) */
			INDENTED(
			OUT("{ ATF_NOFLAGS, 0, offsetof(%s, %sunknown),\n",
				c_name(arg).full_name, UNNAMED_UNIONS ? "" : "choice.");
			INDENT(+1);
			OUT("-1 /* Any tag: the id is not in the object set */,\n");
			OUT("0,\n");
			OUT("&asn_DEF_OPEN_TYPE_raw,\n");
			OUT("0,\n");
			OUT("{ 0, 0, 0, 0, 0, 0 },\n");
			OUT("0, 0, /* No default value */\n");
			OUT("\"unknown\"\n");
			OUT("},\n");
			INDENT(-1);
			);
		}
		if(ch_unknown) {
			/* -fopen-type-unknown: an extension addition this module does
			 * not know, kept as received (last, after every alternative) */
			INDENTED(
			OUT("{ ATF_NOFLAGS, 0, offsetof(%s, %sunknown),\n",
				c_name(arg).full_name, UNNAMED_UNIONS ? "" : "choice.");
			INDENT(+1);
			OUT("-1 /* Any tag: it is not one of ours */,\n");
			OUT("0,\n");
			OUT("&asn_DEF_CHOICE_unknown,\n");
			OUT("0,\n");
			OUT("{ 0, 0, 0, 0, 0, 0 },\n");
			OUT("0, 0, /* No default value */\n");
			OUT("\"unknown\"\n");
			OUT("},\n");
			INDENT(-1);
			);
		}
		OUT("};\n");
	} else {
		elements = 0;
	}

    /* Create a canonical elements map */
    if(elements && (arg->flags & A1C_GEN_PER)) {
        cmap = compute_canonical_members_order(arg, elements);
        if(cmap) {
            OUT("static const unsigned asn_MAP_%s_to_canonical_%d[] = {",
                MKID(expr), expr->_type_unique_index);
            for(int i = 0; i < elements; i++) {
                if(i) OUT(",");
                OUT(" %d", cmap[i]);
            }
            if(ot_unknown || ch_unknown) OUT(", %d", elements);
            OUT(" };\n");
            OUT("static const unsigned asn_MAP_%s_from_canonical_%d[] = {",
                MKID(expr), expr->_type_unique_index);
            for(int i = 0; i < elements; i++) {
                if(i) OUT(",");
                int j;
                for(j = 0; j < elements; j++) {
                    if(cmap[j] == i) {
                        OUT(" %d", j);
                        break;
                    }
                }
                assert(j < elements);
            }
            if(ot_unknown || ch_unknown) OUT(", %d", elements);
            OUT(" };\n");
            free(cmap);
        }
    }
    elements += ot_unknown + ch_unknown;   /* the unknown member is the last */

	/* An open type given tags of its own has the inner ones of its member */
	if(arg->embed && !expr->tag.inner_count
	   && !(expr->expr_type == ASN_CONSTR_OPEN_TYPE && expr->tag.tag_class)) {
		/*
		 * Our parent structure has already taken this into account.
		 * (It cannot, when there is a tag before a tag.)
		 */
		tv_mode = _TVM_SAME;
		tags_count = all_tags_count = 0;
	} else {
		tv_mode = emit_tags_vectors(arg, expr,
			&tags_count, &all_tags_count);
	}

	/*
	 * Tags to elements map.
	 */
	emit_tag2member_map(arg, tag2el, tag2el_count, 0);

    if(!(expr->_type_referenced)) OUT("static ");
    OUT("asn_CHOICE_specifics_t asn_SPC_%s_specs_%d = {\n", MKID(expr),
        expr->_type_unique_index);
    INDENTED(
        OUT("sizeof(%s),\n", c_name(arg).full_name);
        OUT("offsetof(%s, _asn_ctx),\n", c_name(arg).full_name);
        OUT("offsetof(%s, present),\n", c_name(arg).full_name);
        OUT("sizeof(((%s *)0)->present),\n", c_name(arg).full_name);
        emit_tag2member_reference(arg, expr, tag2el_count);
        if(cmap) {
            if(C99_MODE) OUT(".to_canonical_order = ");
            OUT("asn_MAP_%s_to_canonical_%d,\n", MKID(expr),
                expr->_type_unique_index);
            if(C99_MODE) OUT(".from_canonical_order = ");
            OUT("asn_MAP_%s_from_canonical_%d,\n", MKID(expr),
                expr->_type_unique_index);
        } else { OUT("0, 0,\n"); }
        if(C99_MODE) OUT(".first_extension = ");
        OUT("%d\t/* Extensions start */\n", compute_extensions_start(expr));
    );
    OUT("};\n");

	/*
	 * Emit asn_DEF_xxx table.
	 */
	real_tables_ioc = ioc_tao.ioct ? &ioc_tao : 0;
	def_failed = emit_type_DEF(arg, expr, tv_mode, tags_count,
			all_tags_count, elements, ETD_HAS_SPECIFICS);

	REDIR(saved_target);

	if (tag2el) free(tag2el);

	return def_failed ? -1 : 0;
} /* _CHOICE_def() */

/*
 * The body of the macro of a value which is written as the string of its
 * decimal digits: `unheld` names the type which does not hold it and gets a
 * warning, or is null for a value beyond 64 bits, which no C constant holds.
 */
void
asn1c_value_string_literal(arg_t *arg, const asn1p_expr_t *expr,
			   const char *unheld, char *buf, size_t size) {
	/* asn1p_itoa() writes a U after a large value */
	const char *lit = asn1p_itoa(expr->value->value.v_integer);
	int digits = (int)strspn(lit, "-0123456789");

	if(unheld) {
		snprintf(buf, size,
			 "\"%.*s\"\t/* %s cannot hold it, see -fwide-types */",
			 digits, lit, unheld);
		WARNING("The value %s at line %d of module %s does not fit its "
			"type %s: its macro is a string of digits, see "
			"-fwide-types",
			expr->Identifier, expr->_lineno,
			expr->module->ModuleName, unheld);
	} else {
		snprintf(buf, size, "\"%.*s\"\t/* beyond 64 bits */",
			 digits, lit);
	}
}

/*
 * What the macro of the value `expr` of the type `type` stands for: the value
 * as that type. The type may be the struct INTEGER_t (or ENUMERATED_t), by its
 * bounds, its named numbers or -fwide-types, which nothing can be cast to: the
 * macro is the integer constant alone, or, for a value beyond 64 bits, which
 * no C constant holds, the string of its decimal digits. A value which the
 * native type does not hold (INTEGER is not bounded, X.680 19.1) is written
 * the same way, with a warning: a cast would change it, or not compile.
 */
static void
emit_value_macro_body(arg_t *arg, asn1p_expr_t *type, asn1p_expr_t *expr) {
	asn1c_integer_t v = expr->value->value.v_integer;
	char text[256];
	int cast = !c_value_macro_is_bare(arg, type);
	const char *unheld = NULL;

	if(cast && (v < (asn1c_integer_t)(-9223372036854775807LL - 1)
		    || v > (asn1c_integer_t)9223372036854775807LL)) {
		arg_t tmp = *arg;
		tmp.expr = type;
		/* asn_uint_t holds a value up to 2^64-1 */
		if(!(asn1c_type_fits_long(&tmp, type) == FL_FITS_UNSIGN
		     && v > 0
		     && v <= (asn1c_integer_t)18446744073709551615ULL))
			unheld = asn1c_type_name(arg, expr, TNF_CTYPE);
	}

	if(!unheld && cast) {
		OUT("((%s)", asn1c_type_name(arg, expr, TNF_CTYPE));
		OUT("%s)\n", asn1p_c_literal(v));
		return;
	}

	if(!unheld
	   && v >= (asn1c_integer_t)(-9223372036854775807LL - 1)
	   && (v <= (asn1c_integer_t)9223372036854775807LL
	       || v <= (asn1c_integer_t)18446744073709551615ULL)) {
		OUT("(%s)\n", asn1p_c_literal(v));
		return;
	}

	asn1c_value_string_literal(arg, expr, unheld, text, sizeof(text));
	OUT("%s\n", text);
}

int
asn1c_lang_C_type_REFERENCE_Value(arg_t *arg) {
	arg_t tmp = *arg;
	asn1p_expr_t *expr, *ref_type;
	int saved_target;

	expr = arg->expr;
	ref_type = WITH_MODULE_NAMESPACE(
			tmp.expr->module, expr_ns,
			asn1f_lookup_symbol_ex(tmp.asn, expr_ns, tmp.expr,
			arg->expr->reference));
	if(!ref_type)
		return 0;

	if(!ref_type->data)
		asn1c_attach_streams(ref_type);

	arg->target = ref_type->data;
	saved_target = arg->target->target;
	REDIR(OT_FUNC_DECLS);

	if((ref_type->expr_type == ASN_BASIC_INTEGER) ||
		(ref_type->expr_type == ASN_BASIC_ENUMERATED)) {
		(void)c_name(arg);	/* registers the names of the value */
		OUT("#define %s\t", c_value_macro_name(arg, ref_type));
		emit_value_macro_body(arg, ref_type, expr);
	}

	REDIR(saved_target);
	arg->target = tmp.target;
	return 0;
}

/* Is there a WITH COMPONENT(S) in the constraint? */
static int
writes_inner(const asn1p_constraint_t *ct) {
	unsigned int i;
	if(!ct) return 0;
	if(ct->type == ACT_CT_WCOMP || ct->type == ACT_CT_WCOMPS) return 1;
	for(i = 0; i < ct->el_count; i++)
		if(writes_inner(ct->elements[i])) return 1;
	return 0;
}

/*
 * A copy of a constraint without its component relation constraints
 * (the table constraint of a defined type is handled apart). *out is
 * always a set, or NULL when nothing is left. Returns -1 if out of memory.
 */
static int
constraint_clone_without_crc(const asn1p_constraint_t *src,
			     asn1p_constraint_t **out) {
	asn1p_constraint_t *c;
	unsigned int i, j = 0;

	*out = NULL;
	if(src->type == ACT_CA_CRC)
		return 0;
	c = asn1p_constraint_clone((asn1p_constraint_t *)(uintptr_t)src);
	if(!c)
		return -1;
	if(c->type != ACT_CA_SET) {
		asn1p_constraint_t *set = asn1p_constraint_new(src->_lineno,
								src->module);
		if(!set || asn1p_constraint_insert(set, c)) {
			if(set) asn1p_constraint_free(set);
			asn1p_constraint_free(c);
			return -1;
		}
		*out = set;
		return 0;
	}
	for(i = 0; i < c->el_count; i++) {
		if(c->elements[i]->type == ACT_CA_CRC) {
			asn1p_constraint_free(c->elements[i]);
			continue;
		}
		c->elements[j++] = c->elements[i];
	}
	c->el_count = j;
	if(!j) {
		asn1p_constraint_free(c);
		return 0;
	}
	*out = c;
	return 0;
}

/*
 * The names of the static functions and tables of a member are made of its
 * identifier and the index of its container. A component of a type written
 * in an object set and a component of a type which uses the set can have
 * both alike, in one file: the second takes an index of its own. Names
 * which are defined once stay.
 *
 * The names of a file are kept with its output (cs->memb_names): "f:name:
 * index" for the constraint functions, "k:name:index" for the key table,
 * and for the member which took them "m:name:index:expression" with the index
 * that it uses.
 */
static void
memb_name_add(compiler_streams_t *cs, const char *key, int value) {
	char *k = strdup(key);
	int *v = malloc(sizeof(*v));
	if(v) *v = value;
	if(!k || !v || genhash_add(cs->memb_names, k, v)) {
		free(k);
		free(v);
	}
}

/*
 * A key of memb_names, of any length: the name of a member may be long
 * (an alternative of an open type is named after its constraints).
 */
static char *
memb_key(const char *kind, const char *name, int index, const void *expr) {
	size_t size = strlen(kind) + strlen(name) + 64;
	char *key = malloc(size);
	if(!key) abort();
	snprintf(key, size, "%s:%s:%d:%p", kind, name, index, expr);
	return key;
}

/*
 * The index for the names which `expr` defines, `index` unless another
 * component of the file has them. The second table of a member (`again`)
 * defines nothing and takes what its first one did; `expr` is alive from
 * one to the other, and every first table replaces what an expression
 * freed since then may have left at its address.
 */
static int
memb_claim(arg_t *arg, const asn1p_expr_t *expr, const char *name,
	   int functions, int key_table, int index, int again) {
	compiler_streams_t *cs = arg->target;
	char *member, *function, *key;
	const int *v;
	int used = index;

	if(!cs->memb_names) {
		cs->memb_names = genhash_new(cmpf_string, hashf_string, free,
					     free);
		if(!cs->memb_names) return index;
	}
	member = memb_key("m", name, index, expr);
	if(again) {
		v = genhash_get(cs->memb_names, member);
		if(v) used = *v;
		free(member);
		return used;
	}
	genhash_del(cs->memb_names, member);
	if(functions || key_table) {
		function = memb_key("f", name, index, 0);
		key = memb_key("k", name, index, 0);
		if((functions && genhash_get(cs->memb_names, function))
		   || (key_table && genhash_get(cs->memb_names, key))) {
			used = ot_alt_next_index++;
		} else {
			if(functions) memb_name_add(cs, function, used);
			if(key_table) memb_name_add(cs, key, used);
		}
		memb_name_add(cs, member, used);
		free(function);
		free(key);
	}
	free(member);
	return used;
}

/*
 * The index in the names of the constraint function and the tables of a
 * member: that of its container, but for a component of a second copy of a
 * class field type (class_field_copy_make_unique()), whose container keeps
 * the index of the field and whose own index is a new one.
 */
static int
memb_name_index(const arg_t *arg, const asn1p_expr_t *expr) {
	if(expr->_type_unique_index >= OT_ALT_FIRST_INDEX
	   && arg->expr->_type_unique_index < OT_ALT_FIRST_INDEX
	   && arg->expr != expr)
		return expr->_type_unique_index;
	return arg->expr->_type_unique_index;
}

/*
 * Every member (or list element) typed by the same class field type is
 * emitted as a copy of it, and the copies of its components keep the unique
 * indices of the original, which make the names of their constraint
 * functions and tables (and a copy of a member that is not a list element
 * keeps the index of the field, which is in the names of its descriptor and
 * tables). A second copy in one file would define those names again: the
 * second and later copies get indices of their own for every component and
 * for the copy itself (a list element has an index of its own). The new
 * indices are remembered by the member, as the copy and the table that
 * refers to it have to agree on the descriptor's name.
 */
struct cfc_use {
	const void *unit;		/* The output of the file */
	const asn1p_expr_t *field;	/* The class field type */
	const asn1p_expr_t *memb;	/* The member typed by it */
	int first;			/* The first use keeps all indices */
	int index;			/* The index of the copy, or 0 */
	int start;			/* The first index of the components */
};
static struct cfc_use *class_field_copy_use(arg_t *arg, asn1p_expr_t *memb,
					  asn1p_expr_t *field);

/*
 * A member typed by a class field that is itself typed by a class field
 * (CE.&v with &v BE.&x) is emitted from a clone of the first field's type,
 * which is then emitted as a member of its own typed by the second field.
 * The clone stands for the member: it has the member's name and position,
 * and its uses of the field type are the member's (one definition, one
 * name, whichever of the two the caller holds). The stack lists the clones
 * being emitted, innermost last, with the members they stand for.
 */
struct cfc_origin {
	const asn1p_expr_t *clone;
	asn1p_expr_t *memb;
};
static struct cfc_origin cfc_origin_stack[64];
static size_t cfc_origin_depth;

static asn1p_expr_t *
class_field_copy_origin(asn1p_expr_t *memb) {
	size_t k;
	for(k = cfc_origin_depth; k > 0; k--) {
		if(cfc_origin_stack[k - 1].clone == memb)
			return cfc_origin_stack[k - 1].memb;
	}
	return memb;
}
static struct cfc_use *cfc_use_list;
static size_t cfc_use_count;
static size_t cfc_use_size;

/* The index in the names of the descriptor of a copy of the field type fe */
static int
class_field_copy_index(arg_t *arg, asn1p_expr_t *memb, asn1p_expr_t *fe) {
	size_t k;
	memb = class_field_copy_origin(memb);
	fe = asn1c_inline_field_type(arg, fe);
	if(memb->_anonymous_type) return memb->_type_unique_index;
	for(k = 0; k < cfc_use_count; k++) {
		if(cfc_use_list[k].memb == memb && cfc_use_list[k].field == fe
		   && !cfc_use_list[k].first)
			return cfc_use_list[k].index;
	}
	{
		const struct cfc_use *u = class_field_copy_use(arg, memb, fe);
		if(u && !u->first) return u->index;
	}
	return fe->_type_unique_index;
}

static int
class_field_copy_count(const asn1p_expr_t *e) {
	const asn1p_expr_t *v;
	int n = 0;
	TQ_FOR(v, &(e->members), next) {
		n += 1 + class_field_copy_count(v);
	}
	return n;
}

/*
 * Does a component of the copy define names (constraint functions, tables,
 * nested types) that a second copy would define again? A copy of plain
 * components (a INTEGER, b BOOLEAN) does not, and keeps all its names.
 */
static int
class_field_copy_defines_names(const asn1p_expr_t *e) {
	const asn1p_expr_t *v;
	TQ_FOR(v, &(e->members), next) {
		if(open_type_alt_defines_names(v)
		   || class_field_copy_defines_names(v))
			return 1;
	}
	return 0;
}

static void
class_field_copy_renumber(asn1p_expr_t *e, int *next) {
	asn1p_expr_t *v;
	TQ_FOR(v, &(e->members), next) {
		v->_type_unique_index = (*next)++;
		class_field_copy_renumber(v, next);
	}
}

/*
 * The components of a copy which have a mark of their own for a REAL (or
 * another member table) define names which the unmarked copy of the same
 * field type does not: they take indices of their own.
 */
static void
real_renumber_marked(asn1p_expr_t *e) {
	asn1p_expr_t *v;
	TQ_FOR(v, &(e->members), next) {
		if(v->outer_real_constraints || v->real_variant)
			v->_type_unique_index = ot_alt_next_index++;
		real_renumber_marked(v);
	}
}

/*
 * The use of the class field type `field` by the member `memb` (see above),
 * made when the member or the table of the values of its identifier field
 * first asks. NULL: the member keeps the names of the field type.
 *
 * With -fall-defs-global the descriptors inside the copy and its own
 * (asn_DEF_<member>_<index of the field type>) are global symbols, which
 * the unit of the file does not make unique: id CQ.&v of one type and id
 * CE.&v of another (field types of the same index) would define them twice.
 * The first member keeps the names; a member that would repeat one takes
 * fresh indices from the counter that numbers the alternatives of the open
 * types, which no type of the module has.
 */
static struct cfc_use *
class_field_copy_use(arg_t *arg, asn1p_expr_t *memb,
                     asn1p_expr_t *field) {
	const void *unit = arg->target;
	int global = (arg->flags & A1C_ALL_DEFS_GLOBAL) != 0;
	int defines;
	int own;
	struct cfc_use *u;
	size_t k;
	int first = 1;
	int registered = 0;
	asn1p_expr_t *container;
	char mid[320];

	/* One owner and one field type for all callers (see cfc_origin) */
	memb = class_field_copy_origin(memb);
	field = asn1c_inline_field_type(arg, field);
	defines = class_field_copy_defines_names(field);
	own = !memb->_anonymous_type && (global || memb->parent_expr)
	      && class_field_own_type(arg, memb) != NULL;
	snprintf(mid, sizeof(mid), "%s", MKID(memb));
	for(k = 0; k < cfc_use_count; k++) {
		struct cfc_use *o = &cfc_use_list[k];
		if(o->unit == unit) registered = 1;
		if(o->field == field && o->memb == memb
		   && (global || o->unit == unit))
			return o;
	}
	if(!defines && !own) return NULL;

	/* A copied component can collide with a list element of the
	 * enclosing type, even on the first use of the field. Reserve
	 * descriptors for the whole file, including later instances.
	 * Global mode handles these as it goes in gdef_visit(). */
	if(!global && !registered) {
		container = memb;
		while(container->parent_expr) container = container->parent_expr;
		if(arg->target->unit) {
			asn1p_expr_t *p;
			TQ_FOR(p, &container->module->members, next) {
				if(p->data != unit) continue;
				for(int i = 0; i < p->specializations.pspecs_count; i++) {
					asn1p_expr_t *inst = p->specializations.pspec[i].my_clone;
					gdef_copy_names(arg, inst, inst, 1);
				}
				break;
			}
		} else {
			gdef_copy_names(arg, container, container, 1);
		}
	}
	if(defines) {
		for(k = 0; k < cfc_use_count; k++) {
			if(cfc_use_list[k].unit == unit
			   && cfc_use_list[k].field == field) first = 0;
		}
		if(first) {
			if(gdef_copy_names(arg, memb, field, 0)
			   || (own && gdef_taken(arg, memb, mid,
						 field->_type_unique_index))) {
				first = 0;
			} else {
				gdef_copy_names(arg, memb, field, 1);
				if(own)
					gdef_claim(arg, memb, mid,
						   field->_type_unique_index);
			}
		}
	} else {
		first = !gdef_taken(arg, memb, mid,
				    field->_type_unique_index);
		if(first)
			gdef_claim(arg, memb, mid,
				   field->_type_unique_index);
	}
	if(cfc_use_count == cfc_use_size) {
		size_t ns = cfc_use_size ? cfc_use_size * 2 : 16;
		struct cfc_use *nl = realloc(cfc_use_list, ns * sizeof(*nl));
		if(!nl) return NULL;
		cfc_use_list = nl;
		cfc_use_size = ns;
	}
	u = &cfc_use_list[cfc_use_count++];
	u->unit = unit;
	u->field = field;
	u->memb = memb;
	u->first = first;
	u->index = 0;
	u->start = 0;
	if(!first) {
		if(defines) {
			u->start = ot_alt_next_index;
			ot_alt_next_index += class_field_copy_count(field);
		}
		if(!memb->_anonymous_type)
			u->index = ot_alt_next_index++;
	}
	return u;
}

static void
class_field_copy_make_unique(arg_t *arg, asn1p_expr_t *field,
                             asn1p_expr_t *copy) {
	asn1p_expr_t *memb = class_field_copy_origin(arg->expr);
	struct cfc_use *u;
	int next;

	u = class_field_copy_use(arg, memb, field);
	if(!u || u->first) return;
	if(class_field_copy_defines_names(copy)) {
		next = u->start;
		class_field_copy_renumber(copy, &next);
	}
	/* an instance of a parameterized type has a name of its own, and
	 * whatever names it uses the index of the field type */
	if(!memb->_anonymous_type && memb->spec_index == -1)
		copy->_type_unique_index = u->index;
}

/*
 * A type without a C representation: refused wherever code would be made for
 * it, the types of the objects of an open type among them.
 */
int
asn1c_lang_C_type_UNSUPPORTED(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;

	FATAL("%s at line %d is not supported",
	      expr->expr_type == A1TC_INSTANCE
		      ? "INSTANCE OF" : ASN_EXPR_TYPE2STR(expr->expr_type),
	      expr->_lineno);
	return -1;
}

int
asn1c_lang_C_type_REFERENCE(arg_t *arg) {
	asn1p_ref_t *ref;

	ref = arg->expr->reference;
	if(ref->components[ref->comp_count-1].name[0] == '&'
	   && !asn1c_is_open_value(arg, arg->expr)) {
		asn1p_expr_t *extract;
		arg_t tmp;
		int ret;
		int pushed = 0;

        extract = WITH_MODULE_NAMESPACE(
            arg->expr->module, expr_ns,
            asn1f_class_access_ex(arg->asn, arg->expr->module, expr_ns,
                                  arg->expr, arg->expr->rhs_pspecs, ref));
        if(extract == NULL)
			return -1;

		{
			asn1p_expr_t *field = extract;
			extract = asn1p_expr_clone(extract, 0);
			if(extract && field->rhs_pspecs && !extract->rhs_pspecs) {
				/* The clone has no actual parameters of its own:
				 * a field typed by an instance of a parameterized
				 * type (&v PT{INTEGER}) would name the template */
				extract->rhs_pspecs = asn1p_expr_clone_with_resolver(
					field->rhs_pspecs, NULL, NULL);
				if(!extract->rhs_pspecs) {
					asn1p_expr_free(extract);
					return -1;
				}
			}
			if(extract && !real_desc_copy)
				class_field_copy_make_unique(arg, field, extract);
			if(extract && real_desc_copy)
				extract->_type_unique_index = real_desc_copy;
		}
		if(extract) {
			/* OPTIONAL, DEFAULT and the pointer of the member (the
			 * class field's type is not optional of itself): the
			 * member is a pointer exactly when its table entry says
			 * ATF_POINTER, whatever the field's type */
			if((arg->expr->marker.flags & (EM_DEFAULT & ~EM_INDIRECT))
					== (EM_DEFAULT & ~EM_INDIRECT)
			   && arg->expr->marker.default_value) {
				asn1p_value_t *dv = asn1p_value_clone(
					arg->expr->marker.default_value);
				if(!dv) {
					asn1p_expr_free(extract);
					return -1;
				}
				if(extract->marker.default_value)
					asn1p_value_free(
						extract->marker.default_value);
				extract->marker.default_value = dv;
				extract->marker.flags = arg->expr->marker.flags;
			} else {
				extract->marker.flags =
					arg->expr->marker.flags & EM_OPTIONAL;
			}
			/* one of several instances of a parameterized type keeps
			 * its index, which is in its C name (Name_P<index>) */
			if(arg->expr->spec_index != -1 && arg->expr->_lineno)
				extract->spec_index = arg->expr->spec_index;
			if((arg->expr->_mark & TM_INSTANCE_FIELD)
			   || is_instance_type(arg, arg->expr))
				extract->_mark |= TM_INSTANCE_FIELD;
			/* the element of a list is anonymous, as the inline type */
			extract->_anonymous_type = arg->expr->_anonymous_type;
			/* and is named after the member's parent, not the class
			 * (-fcompound-names), as the inline type */
			extract->parent_expr = arg->expr->parent_expr;
			if(arg->expr->_anonymous_type && !real_desc_copy)
				extract->_type_unique_index =
					arg->expr->_type_unique_index;
			/* a defined type whose specifics or members' table
			 * another type uses: not static when one names it */
			if(!arg->embed
			   && ((extract->expr_type & ASN_CONSTR_MASK)
			       || extract->expr_type == ASN_BASIC_ENUMERATED
			       || (extract->expr_type == ASN_BASIC_INTEGER
				   && asn1c_type_fits_long(arg, arg->expr)
					      == FL_FITS_UNSIGN)))
				extract->_type_referenced =
					arg->expr->_type_referenced;
			free(extract->Identifier);
			extract->Identifier = strdup(arg->expr->Identifier);
			if(extract->Identifier == NULL) {
				asn1p_expr_free(extract);
				return -1;
			}
			/* and, as an ordinary type, has the module of the
			 * assignment in its name when another module defines a
			 * type of the same name */
			if(arg->expr->_mark & TM_NAMECLASH) {
				extract->_mark |= TM_NAMECLASH;
				extract->name_module = arg->expr->name_module
					? arg->expr->name_module
					: arg->expr->module;
			}
		} else {
			return -1;
		}

		/* A member CL.&f whose field's type is constructed or names a
		 * constructed type: the tables of its REAL components */
		if(extract->meta_type == AMT_TYPEREF
		   && extract->expr_type == A1TC_REFERENCE) {
			extract->real_variant = arg->expr->real_variant;
			/* the element of a list which names a type: the same
			 * C type as without the variant */
			if(extract->real_variant)
				extract->marker.flags |=
					arg->expr->marker.flags & EM_UNRECURSE;
		} else if(extract->expr_type & ASN_CONSTR_MASK) {
			real_mark_copy(arg, extract, arg->expr);
			/* two copies of one field type may differ now */
			real_renumber_marked(extract);
		}

		/*
		 * A defined type Top ::= CL.&id (1..5) denotes the type of the
		 * class field with the constraint of its own serially applied
		 * (X.681 14.3, X.680 50.1): the type is emitted from the field's
		 * type, so its constraints are replaced by the combined ones of
		 * the defined type (the fixer put those of the field in front of
		 * its own), but for the component relation constraint, which
		 * is taken over below.
		 */
		/* A member or element CL.&real with a constraint of its own that
		 * leaves base 10 only: its copy of the type has that too */
		if(arg->embed && extract->meta_type == AMT_TYPEREF) {
			asn1p_expr_t *fe = class_field_own_type(arg, arg->expr);
			if(fe && fe->meta_type == AMT_TYPEREF
			   && !arg->expr->real_variant
			   && constraint_clone_without_crc(real_base_ct(arg->expr),
				&extract->outer_real_constraints)) {
				asn1p_expr_free(extract);
				return -1;
			}
		}
		if(extract->expr_type == ASN_BASIC_REAL
		   && arg->expr->outer_real_constraints) {
			extract->outer_real_constraints = asn1p_constraint_clone(
				arg->expr->outer_real_constraints);
			if(!extract->outer_real_constraints) {
				asn1p_expr_free(extract);
				return -1;
			}
		}
		if((!arg->embed || (extract->expr_type == ASN_BASIC_REAL
				    && arg->expr->constraints
				    && (asn1c_real_base10(arg, arg->expr)
					|| real_mixed(arg, arg->expr)
					|| ((arg->flags & A1C_USE_WIDE_TYPES)
					    && real_type_base2_only(arg,
						arg->expr)))))
		   && arg->expr->combined_constraints) {
			asn1p_constraint_t *own;
			if(constraint_clone_without_crc(
				arg->expr->combined_constraints, &own)) {
				asn1p_expr_free(extract);
				return -1;
			}
			if(extract->combined_constraints)
				asn1p_constraint_free(extract->combined_constraints);
			extract->combined_constraints = own;
			/* WITH COMPONENT(S) is checked for a type which writes a
			 * constraint (inner_emit()): the defined type does */
			if(!arg->embed && writes_inner(arg->expr->constraints)
			   && !extract->constraints
			   && constraint_clone_without_crc(arg->expr->constraints,
				&extract->constraints)) {
				asn1p_expr_free(extract);
				return -1;
			}
		}

		tmp = *arg;
		tmp.asn = arg->asn;
		tmp.expr = extract;

		/*
		 * A defined type with a simple table constraint (Top ::=
		 * CL.&id ({S}), X.682 10.6 b): its descriptor's constraint
		 * function also looks the value up in the table of the set,
		 * wherever Top is used. Only the table constraint is taken
		 * over (the other constraints of the type are not: they
		 * would change the PER encoding).
		 */
		table_check_expr = NULL;
		table_draw_expr = NULL;
		/* (the members of a constructed type pass here too) */
		asn1p_expr_t *outer_vset_expr = table_vset_expr;
		asn1p_expr_t *outer_vset_origin = table_vset_origin;
		asn1c_ioc_table_and_objset_t outer_vset_tao = table_vset_tao;
		size_t outer_vset_column = table_vset_column;
		table_vset_expr = NULL;
		tables_clone = NULL;
		if(!arg->embed && asn1c_further_tables(arg->expr)) {
			tables_clone = extract;
			tables_origin = arg->expr;
		}
		if(!arg->embed) {
			asn1c_ioc_table_and_objset_t ttao =
				member_own_table(arg, arg->expr);
			ssize_t col = ttao.ioct
				? member_key_column(arg, arg->expr, &ttao) : -1;
			asn1p_expr_t *fsets[FURTHER_MAX];
			ssize_t fcols[FURTHER_MAX];
			const asn1p_constraint_t *crc =
				col < 0 && !(tables_clone
					&& further_value_sets(arg, extract,
						fsets, fcols))
				? NULL
				: asn1p_get_component_relation_constraint(
					arg->expr->combined_constraints);
			ssize_t dcol = ttao.ioct
				? member_draw_column(arg, arg->expr, &ttao) : -1;
			ssize_t vcol = ttao.ioct
				? member_vset_column(arg, arg->expr, &ttao) : -1;
			if(vcol >= 0) {
				table_vset_expr = extract;
				table_vset_origin = arg->expr;
				table_vset_tao = ttao;
				table_vset_column = vcol;
			}
			if(dcol >= 0) {
				int saved_target = arg->target->target;
				/* the table of a set that has no check */
				if(col < 0 && !column_is_value_set(ttao.ioct, dcol)
				   && emit_ioc_table(arg, arg->expr, ttao)) {
					asn1p_expr_free(extract);
					return -1;
				}
				REDIR(saved_target);
				table_draw_expr = extract;
				table_draw_tao = ttao;
				table_draw_column = dcol;
			}
			if(crc && (!extract->combined_constraints
				   || extract->combined_constraints->type
					== ACT_CA_SET)) {
				asn1p_constraint_t *c = asn1p_constraint_clone((asn1p_constraint_t *)(uintptr_t)crc);
				int saved_target = arg->target->target;
				if(!c) {
					asn1p_expr_free(extract);
					return -1;
				}
				if(!extract->combined_constraints) {
					/*
					 * Like the parser and the fixer, keep
					 * the constraints of a type in a set: a
					 * bare component relation constraint
					 * is judged "incompatible" by the range
					 * code, and the PER tables of the
					 * type then lose the permitted
					 * alphabet (X.691 10.3.4: table
					 * constraints are not PER-visible).
					 */
					asn1p_constraint_t *set =
						asn1p_constraint_new(
							c->_lineno, c->module);
					if(!set || asn1p_constraint_insert(set, c)) {
						if(set) asn1p_constraint_free(set);
						asn1p_constraint_free(c);
						asn1p_expr_free(extract);
						return -1;
					}
					set->type = ACT_CA_SET;
					extract->combined_constraints = set;
				} else if(asn1p_constraint_insert(
					extract->combined_constraints, c)) {
					asn1p_constraint_free(c);
					asn1p_expr_free(extract);
					return -1;
				}
				if(emit_ioc_table(arg, arg->expr, ttao)) {
					asn1p_expr_free(extract);
					return -1;
				}
				REDIR(saved_target);
				table_check_expr = extract;
				table_check_tao = ttao;
				table_check_column = col;
			}
		}

		if(cfc_origin_depth < sizeof(cfc_origin_stack)
				/ sizeof(cfc_origin_stack[0])) {
			cfc_origin_stack[cfc_origin_depth].clone = extract;
			cfc_origin_stack[cfc_origin_depth].memb =
				class_field_copy_origin(arg->expr);
			cfc_origin_depth++;
			pushed = 1;
		}
		{
			const asn1p_expr_t *saved_copy = predefined_copy;
			asn1p_expr_t *saved_member = predefined_member;

			/* A constraint of the member which may make it
			 * predefined is judged on the member */
			if(arg->expr->constraints) {
				predefined_copy = extract;
				predefined_member = arg->expr;
			}
			ret = arg->default_cb(&tmp, NULL);
			predefined_copy = saved_copy;
			predefined_member = saved_member;
		}
		if(pushed) cfc_origin_depth--;
		table_check_expr = NULL;
		table_draw_expr = NULL;
		table_vset_expr = outer_vset_expr;
		table_vset_origin = outer_vset_origin;
		table_vset_tao = outer_vset_tao;
		table_vset_column = outer_vset_column;
		tables_clone = NULL;

		/* the descriptor of an alternative of an open type is that of
		 * the copy: the tables of the object set name it */
		if(arg->expr->parent_expr
		   && arg->expr->parent_expr->expr_type == ASN_CONSTR_OPEN_TYPE
		   && ((extract->expr_type & ASN_CONSTR_MASK)
		       || extract->expr_type == ASN_BASIC_ENUMERATED))
			arg->expr->_type_unique_index =
				extract->_type_unique_index;

		asn1p_expr_free(extract);

		return ret;
	}


	return asn1c_lang_C_type_SIMPLE_TYPE(arg);
}

/*
 * X.690 11.2.2 NOTE 1, X.693 9.3.2, X.696 31.6: a BIT STRING with a NamedBitList
 * is written without its trailing 0 bits, so the decoders add 0 bits up to the
 * lower bound of the SIZE constraint (BIT_STRING__pad_decoded()). They read
 * the lower bound from the PER constraints of the type descriptor, so a BIT
 * STRING written in place in a member, whose size constraint has a lower
 * bound, needs a descriptor of its own that carries the constraints, as the
 * type of a type name has.
 */
int
asn1c_inline_named_bits_padded(arg_t *arg, asn1p_expr_t *expr) {
	asn1cnst_range_t *range;
	int padded;

	if(!(arg->flags & A1C_GEN_PER)
	   || !expr->combined_constraints)
		return 0;
	if(expr->expr_type == A1TC_REFERENCE) {
		/*
		 * A name of a type with a NamedBitList and a size constraint
		 * of the member (`m A (SIZE (5..8))`): the descriptor of A has
		 * the lower bound of A, the member's counts.
		 */
		asn1p_expr_t *term;
		asn1p_ref_t *ref = expr->reference;
		if(!expr->constraints || !ref || !ref->comp_count
		   || ref->components[ref->comp_count - 1].name[0] == '&')
			return 0;
		term = asn1f_find_terminal_type_ex(arg->asn, arg->ns, expr);
		if(!term || term->expr_type != ASN_BASIC_BIT_STRING
		   || !asn1c_bit_string_has_named_bits(term))
			return 0;
	} else if(expr->expr_type != ASN_BASIC_BIT_STRING
		  || !asn1c_bit_string_has_named_bits(expr)) {
		return 0;
	}
	range = asn1constraint_compute_PER_range(expr->Identifier,
			ASN_BASIC_BIT_STRING, expr->combined_constraints,
			ACT_CT_SIZE, 0, 0, 0);
	if(!range) return 0;
	padded = !range->incompatible && !range->not_PER_visible
		 && range->left.type == ARE_VALUE && range->left.value > 0;
	asn1constraint_range_free(range);
	return padded;
}

int
asn1c_lang_C_type_SIMPLE_TYPE(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	int tags_count;
	int all_tags_count;
	enum tvm_compat tv_mode;
	enum etd_spec etd_spec;
	const char *p;
	int saved_target = arg->target->target;

	/* The types of the objects of an open type are not scanned */
	if(asn1c_refuse_predefined(arg, expr,
			expr->Identifier ? expr->Identifier : "?",
			expr->_lineno))
		return -1;

	if(arg->embed) {
		enum tnfmt tnfmt = TNF_CTYPE;

		/*
		 * If this is an optional compound type,
		 * refer it using "struct X" convention,
		 * as it may recursively include the current structure.
		 */
		if(expr->marker.flags & (EM_INDIRECT | EM_UNRECURSE)) {
			if(terminal_structable(arg, expr)) {
				tnfmt = TNF_RSAFE;
				if(saved_target != OT_FWD_DECLS) {
					REDIR(OT_FWD_DECLS);
					OUT("%s;\n",
						asn1c_type_name(arg, arg->expr, tnfmt));
				}
				REDIR(saved_target);
			}
		}

		OUT("%s", asn1c_type_name(arg, arg->expr, tnfmt));

		if(!expr->_anonymous_type) {
			OUT("%s", (expr->marker.flags&EM_INDIRECT)?"\t*":"\t ");
			OUT("%s;", MKID_safe(expr));
			if((expr->marker.flags & (EM_DEFAULT & ~EM_INDIRECT))
					== (EM_DEFAULT & ~EM_INDIRECT)) {
				const char *t = asn1f_printable_value(
						expr->marker.default_value);
				if(open_type_raw_default(expr))
					t = asn1f_printable_value(expr->marker
						.default_value->value.open_type.value);
				OUT("\t/* DEFAULT ");
				out_comment_text(arg, t ? t : "(null)");
				if(open_type_raw_default(expr))
					OUT(": not filled in, NULL if absent. The C value does "
					    "not tell its type: only DER may leave it out");
				OUT(" */");
			} else if((expr->marker.flags & EM_OPTIONAL)
					== EM_OPTIONAL)
				OUT("\t/* OPTIONAL */");
			OUT("\n");
		}

	} else {
		GEN_POS_INCLUDE_BASE(OT_INCLUDES, expr);

		REDIR(OT_TYPE_DECLS);

		OUT("typedef %s\t",
			asn1c_type_name(arg, arg->expr, TNF_CTYPE));
		OUT("%s%s_t%s",
			(expr->marker.flags & EM_INDIRECT)?"*":" ",
			MKID(expr),
			expr->_anonymous_type ? "":";\n");
	}

	if((expr->expr_type == ASN_BASIC_ENUMERATED)
	|| (0 /* -- prohibited by X.693:8.3.4 */
		&& expr->expr_type == ASN_BASIC_INTEGER
		&& expr_elements_count(arg, expr))
	|| (expr->expr_type == ASN_BASIC_INTEGER
		&& asn1c_type_fits_long(arg, expr) == FL_FITS_UNSIGN)
	/*
	 * A member that merely references a float-narrowed REAL type uses that
	 * type's descriptor; only an inline REAL gets its own.
	 */
	|| ((!arg->embed || expr->expr_type == ASN_BASIC_REAL)
		&& asn1c_REAL_storage(arg, expr) == RL_FITS_FLOAT32)
	/* the list of its base 10 values; a member which merely references
	 * the type uses the type's descriptor */
	|| ((!arg->embed || expr->constraints || expr->expr_type == ASN_BASIC_REAL)
		&& real_mixed(arg, expr))
	)
		etd_spec = ETD_HAS_SPECIFICS;
	else
		etd_spec = ETD_NO_SPECIFICS;

	/*
	 * If this type just blindly refers the other type, alias it.
	 * 	Type1 ::= Type2
	 */
	if(arg->embed && !asn1c_type_has_inline_desc(arg, expr)) {
		REDIR(saved_target);
		return 0;
	}

	REDIR(OT_CODE);

	/* T ::= Top ({S}), Top ::= CL.&id: the check of the table, as for
	 * T ::= CL.&id ({S}) */
	int named_check = 0;
	if(!(arg->flags & A1C_NO_CONSTRAINTS) && !arg->embed
	   && expr != table_check_expr && written_value_field(arg, expr)) {
		asn1c_ioc_table_and_objset_t ttao = member_own_table(arg, expr);
		ssize_t col = ttao.ioct
			? member_key_column(arg, expr, &ttao) : -1;
		if(col >= 0) {
			int saved_target = arg->target->target;
			if(emit_ioc_table(arg, expr, ttao))
				return -1;
			REDIR(saved_target);
			table_check_tao = ttao;
			table_check_column = col;
			named_check = 1;
		} else if(ttao.ioct
			  && (col = member_vset_column(arg, expr, &ttao)) >= 0) {
			table_vset_expr = table_vset_origin = expr;
			table_vset_tao = ttao;
			table_vset_column = col;
		}
	}

	/*
	 * Constraint checking.
	 */
	if(!(arg->flags & A1C_NO_CONSTRAINTS) && expr->combined_constraints) {
		/* the table check function is the constraint function of the
		 * descriptor, which calls this one first */
		/* (no column: an extensible first set, further ones only) */
		int tcheck = ((expr == table_check_expr
			       && table_check_column >= 0) || named_check)
			&& !arg->embed;
		/* a type defined as the type with the table check (Alias ::=
		 * Top, maybe with more constraints) is checked against the
		 * table too: after its own constraints it calls its parent's */
		int vcheck = expr == table_vset_expr && !arg->embed;
		int tchain = !tcheck && !vcheck && !arg->embed
			&& table_check_holder(arg, expr) != NULL;
		asn1p_expr_t *fsets[FURTHER_MAX];
		ssize_t fcols[FURTHER_MAX];
		size_t nfurther = arg->embed ? 0
			: further_value_sets(arg, expr, fsets, fcols);
		char *pname;
		const char *inner_name;
		int ret_cc;
		/* MKID() returns the same buffer each time and the constraint
		 * code (a string type's character check) reuses it: keep the
		 * name for the functions that follow */
		pname = asn1c_strprintf("%s", MKID(expr));
		if(!pname) return -1;
		p = pname;
		/* WITH COMPONENT(S) of this type (X.680 51.8) */
		inner_name = asn1c_inner_emit(arg, expr, NULL);
		char *contained = asn1c_contained_test(arg, expr);
		if(HIDE_INNER_DEFS || tcheck || vcheck || tchain || nfurther)
			OUT("static ");
		OUT("int\n");
		OUT("%s", p);
        /* an inline type's names carry _<index>, -fall-defs-global or not */
        if(arg->embed) OUT("_%d", expr->_type_unique_index);
		OUT(tcheck || vcheck || tchain || nfurther ? "_value_constraint"
							   : "_constraint");
		OUT("(const asn_TYPE_descriptor_t *td, const void *sptr,\n");
		INDENT(+1);
		OUT("\t\tasn_app_constraint_failed_f *ctfailcb, void *app_key) {");
		OUT("\n");
		DEBUG("expr constraint checking code for %s", p);
		{
			asn1c_predefined_t info;
			if(predefined_identification(arg, expr, &info)) {
				OUT("if(PDV_predefined_identification_check(td, sptr,\n");
				OUT("\t\tctfailcb, app_key))\n");
				OUT("\treturn -1;\n");
			}
		}
		asn1c_constraint_inner_call(inner_name);
		asn1c_constraint_contained(contained);
		ret_cc = asn1c_emit_constraint_checking_code(arg, 1);
		asn1c_constraint_contained(NULL);
		asn1c_constraint_inner_call(NULL);
		free(contained);
		if(ret_cc < 0) {
			free(pname);
			return -1;
		}
		if(ret_cc == 1) {
			OUT("return asn_DEF_%s.encoding_constraints."
				"general_constraints(td, sptr, ctfailcb, app_key);\n",
				c_name(arg).type.base_name);
		}
		INDENT(-1);
		OUT("}\n");
		OUT("\n");
		if(tcheck) {
			char *vname = asn1c_strprintf("%s_value_constraint", p);
			if(!vname) {
				free(pname);
				return -1;
			}
			emit_table_key_function(arg, p,
				nfurther ? "_key1_constraint" : "_constraint",
				nfurther ? -2 : -1, vname,
				table_check_tao.objset, table_check_column, expr);
			free(vname);
		} else if(vcheck) {
			char *set = asn1c_strprintf("asn_VST_%s", p);
			if(!set || emit_vset_check(arg, table_vset_origin, set,
					&table_vset_tao, table_vset_column)) {
				free(set);
				free(pname);
				return -1;
			}
			OUT("int\n");
			emit_vset_rows_check(arg, p, p, "_value_constraint",
				set, &table_vset_tao);
			free(set);
		} else if(tchain) {
			OUT(nfurther ? "static int\n" : "int\n");
			OUT("%s%s_constraint(const asn_TYPE_descriptor_t *td, const void *sptr,\n",
				p, nfurther ? "_key1" : "");
			OUT("\t\tasn_app_constraint_failed_f *ctfailcb, void *app_key) {\n");
			INDENT(+1);
			OUT("if(%s_value_constraint(td, sptr, ctfailcb, app_key))\n", p);
			OUT("\treturn -1;\n");
			OUT("return asn_DEF_%s.encoding_constraints."
				"general_constraints(td, sptr, ctfailcb, app_key);\n",
				c_name(arg).type.base_name);
			INDENT(-1);
			OUT("}\n");
			OUT("\n");
		}
		if(nfurther) {
			/* the further simple table constraints, one after
			 * the other; the last has the public name */
			char *base = asn1c_strprintf("%s%s_constraint", p,
				tcheck || tchain ? "_key1" : "_value");
			size_t i;
			for(i = 0; base && i < nfurther; i++) {
				asn1c_ioc_table_and_objset_t tao = { 0, 0, 0 };
				char suffix[48];
				tao.objset = fsets[i];
				tao.ioct = fsets[i]->ioc_table;
				asn1c_ioc_further_only = 1;
				int failed = emit_ioc_table(arg, expr, tao);
				asn1c_ioc_further_only = 0;
				if(failed) {
					free(base);
					free(pname);
					return -1;
				}
				REDIR(OT_CODE);
				if(i + 1 < nfurther)
					snprintf(suffix, sizeof(suffix),
						"_key%zu_constraint", i + 2);
				else
					strcpy(suffix, "_constraint");
				emit_table_key_function(arg, p, suffix,
					i + 1 < nfurther ? -2 : -1, base,
					fsets[i], fcols[i], expr);
				free(base);
				base = asn1c_strprintf("%s%s", p, suffix);
			}
			free(base);
		}
		free(pname);
	}

	REDIR(OT_STAT_DEFS);

    /*
     * By default, NativeReal is double. We only override this if
     * (OER) constraints suggested that we may use float.
     */
	if(asn1c_REAL_storage(arg, expr) == RL_FITS_FLOAT32) {
		if(!(expr->_type_referenced)) OUT("static ");
		OUT("const asn_NativeReal_specifics_t asn_SPC_%s_specs_%d = {\n",
			MKID(expr), expr->_type_unique_index);
		INDENT(+1);
		OUT("4\t/* Use 'float' type. */\n");
		INDENT(-1);
		OUT("};\n");
	} else if(etd_spec == ETD_HAS_SPECIFICS && real_mixed(arg, expr)) {
		emit_real_base10_values(arg, expr);
		if(!(expr->_type_referenced)) OUT("static ");
		OUT("const asn_NativeReal_mixed_specifics_t "
			"asn_SPC_%s_specs_%d = {\n",
			MKID(expr), expr->_type_unique_index);
		INDENT(+1);
		OUT("{ 0 },\t/* a double */\n");
		OUT("asn_SPC_%s_base10_%d\n", MKID(expr),
			expr->_type_unique_index);
		INDENT(-1);
		OUT("};\n");
	}

	/*
	 * Print out asn_DEF_<type>_[all_]tags[] vectors.
	 */
	tv_mode = emit_tags_vectors(arg, expr, &tags_count, &all_tags_count);
	DEBUG("emit tag vectors for %s %d, %d, %d", expr->Identifier,
		tv_mode, tags_count, all_tags_count);

	if(emit_type_DEF(arg, expr, tv_mode, tags_count, all_tags_count,
		0, etd_spec))
		return -1;

	REDIR(OT_CODE);

	/*
	 * Emit suicidal functions.
	 */

	/*
	 * This function replaces certain fields from the definition
	 * of a type with the corresponding fields from the basic type
	 * (from which the current type is inherited).
	 */
	OUT("/*\n");
	OUT(" * This type is implemented using %s,\n", c_name(arg).type.base_name);
	OUT(" * so here we adjust the DEF accordingly.\n");
	OUT(" */\n");

	REDIR(OT_FUNC_DECLS);

	p = MKID(expr);
	if(HIDE_INNER_DEFS) {
		OUT("/* extern asn_TYPE_descriptor_t asn_DEF_%s_%d;"
			"\t// (Use -fall-defs-global to expose) */\n",
			p, expr->_type_unique_index);
	} else {
        if(arg->embed)    /* -fall-defs-global */
            OUT("extern asn_TYPE_descriptor_t asn_DEF_%s_%d;\n", p,
                expr->_type_unique_index);
        else
            OUT("extern asn_TYPE_descriptor_t asn_DEF_%s;\n", p);
        if(etd_spec == ETD_HAS_SPECIFICS && expr->_type_referenced) {
            if((expr->expr_type == ASN_BASIC_ENUMERATED)
               || (expr->expr_type == ASN_BASIC_INTEGER)) {
                /* the name of the definition (MKID), not the compound name:
                 * a compound name differs for an instance of a parameterized
                 * type (KNOWN-ISSUES row 543) */
                OUT("extern const asn_INTEGER_specifics_t "
                    "asn_SPC_%s_specs_%d;\n",
                    MKID(expr), expr->_type_unique_index);
            } else {
                asn1p_expr_t *terminal = WITH_MODULE_NAMESPACE(
                    expr->module, expr_ns,
                    asn1f_find_terminal_type_ex(arg->asn, expr_ns, expr));
                OUT("extern const asn_%s%s_specifics_t ",
                    real_mixed(arg, expr) ? "NativeReal_mixed"
                        : named_type_skeleton(arg, expr, terminal),
                    seq_has_tail_roots(terminal) ? "_tail" : "");
                OUT("asn_SPC_%s_specs_%d;\n", MKID(expr),
                    expr->_type_unique_index);
            }
        }
		OUT("asn_struct_free_f %s_free;\n", p);
		OUT("asn_struct_print_f %s_print;\n", p);
		OUT("asn_constr_check_f %s_constraint;\n", p);
		OUT("ber_type_decoder_f %s_decode_ber;\n", p);
		OUT("der_type_encoder_f %s_encode_der;\n", p);
		OUT("xer_type_decoder_f %s_decode_xer;\n", p);
		OUT("xer_type_encoder_f %s_encode_xer;\n", p);
		if(arg->flags & A1C_GEN_OER) {
			OUT("oer_type_decoder_f %s_decode_oer;\n", p);
			OUT("oer_type_encoder_f %s_encode_oer;\n", p);
		}
		if(arg->flags & A1C_GEN_PER) {
			OUT("per_type_decoder_f %s_decode_uper;\n", p);
			OUT("per_type_encoder_f %s_encode_uper;\n", p);
			OUT("per_type_decoder_f %s_decode_aper;\n", p);
			OUT("per_type_encoder_f %s_encode_aper;\n", p);
		}
	}

	REDIR(saved_target);

	return 0;
}

int
asn1c_lang_C_type_EXTENSIBLE(arg_t *arg) {

	OUT("/*\n");
	OUT(" * This type is extensible,\n");
	OUT(" * possible extensions are below.\n");
	OUT(" */\n");

	return 0;
}

static int
compute_extensions_start(asn1p_expr_t *expr) {
	asn1p_expr_t *v;
	int eidx = 0;
	TQ_FOR(v, &(expr->members), next) {
		if(v->expr_type == A1TC_EXTENSIBLE)
			return eidx;
		eidx++;
	}
	return -1;
}

/*
 * A tag number above 2^62-1 does not fit ber_tlv_tag_t (64 bits, two of them
 * the class): the tag which the C compiler makes of it is another one. Those
 * which are written into the output are kept, with the type which was being
 * written, for asn1c_warn_wide_tags().
 */
#define	WIDE_TAG_LIMIT	((asn1c_integer_t)0x3FFFFFFFFFFFFFFFULL)

static struct wide_tag {
	struct asn1p_type_tag_s tag;
	const asn1p_expr_t *context;
	int reported;
} *wide_tags;
static size_t wide_tags_count;

static void
wide_tag_written(arg_t *arg, const struct asn1p_type_tag_s *tag) {
	struct wide_tag *w;
	size_t i;

	for(i = 0; i < wide_tags_count; i++)
		if(wide_tags[i].tag.tag_class == tag->tag_class
		   && wide_tags[i].tag.tag_value == tag->tag_value)
			return;
	w = realloc(wide_tags, (wide_tags_count + 1) * sizeof(*w));
	if(!w) return;
	wide_tags = w;
	w[wide_tags_count].tag = *tag;
	w[wide_tags_count].context = arg->expr;
	w[wide_tags_count].reported = 0;
	wide_tags_count++;
}

static void
wide_tag_warning(arg_t *arg, const struct asn1p_type_tag_s *tag,
		 const asn1p_expr_t *expr) {
	static const char *const classes[] = { "", "UNIVERSAL ",
		"APPLICATION ", "", "PRIVATE " };
	const char *name = expr->Identifier;
	/* (without the "U" of a constant above 2^63-1) */
	const char *number = asn1p_itoa(tag->tag_value);

	/* (the names which the compiler gives) */
	if(!name || (expr->_anonymous_type && !strcmp(name, "Member")))
		name = "an element";
	else if(!strncmp(name, "Actual-", 7)
		|| !strncmp(name, "TaggedActual-", 13))
		name = "an actual parameter";

	WARNING("The tag [%s%.*s] of %s at line %d in module %s is above "
		"4611686018427387903 and does not fit ber_tlv_tag_t: BER, DER, "
		"CER and the OER of a CHOICE with it are wrong (PER, XER and JER are not "
		"affected)",
		classes[tag->tag_class],
		(int)strcspn(number, "U"), number,
		name, expr->_lineno,
		expr->module ? expr->module->ModuleName : "?");
}

/* A line for each type or component which has one of the written tags */
static void
wide_tags_walk(arg_t *arg, const asn1p_expr_t *expr,
	       const asn1p_expr_t ***seen, size_t *count, int depth) {
	const asn1p_expr_t *m;
	size_t i, before;

	if(!expr || depth >= 64) return;
	for(i = 0; i < wide_tags_count; i++) {
		const asn1p_expr_t **s;
		size_t k;
		if(!expr->tag.tag_class
		   || wide_tags[i].tag.tag_class != expr->tag.tag_class
		   || wide_tags[i].tag.tag_value != expr->tag.tag_value)
			continue;
		wide_tags[i].reported = 1;
		/* copies of a type */
		for(k = 0; k < *count; k++)
			if((*seen)[k]->module == expr->module
			   && (*seen)[k]->_lineno == expr->_lineno
			   && (*seen)[k]->tag.tag_value == expr->tag.tag_value
			   && (*seen)[k]->tag.tag_class == expr->tag.tag_class)
				return;
		s = realloc(*seen, (*count + 1) * sizeof(*s));
		if(!s) return;
		*seen = s;
		s[(*count)++] = expr;
		wide_tag_warning(arg, &expr->tag, expr);
	}
	before = *count;
	TQ_FOR(m, &(expr->members), next)
		wide_tags_walk(arg, m, seen, count, depth + 1);
	/* The instances of a parameterized type, for a tag which is not
	 * written in it (its lines stand for theirs) */
	if(*count == before && expr->lhs_params && expr->spec_index == -1)
		for(i = 0; i < (size_t)expr->specializations.pspecs_count; i++)
			wide_tags_walk(arg,
				expr->specializations.pspec[i].my_clone,
				seen, count, depth + 1);
}

void
asn1c_warn_wide_tags(arg_t *arg) {
	const asn1p_expr_t **seen = NULL;
	asn1p_module_t *mod;
	asn1p_expr_t *expr;
	size_t count = 0, i;

	/* the Go API has no BER, DER or OER: nothing of it is wrong */
	if(!wide_tags_count || (arg->flags & A1C_GO_BACKEND)) return;
	TQ_FOR(mod, &(arg->asn->modules), mod_next) {
		TQ_FOR(expr, &(mod->members), next)
			wide_tags_walk(arg, expr, &seen, &count, 0);
	}
	/* a type written where the walk does not go (in an object) */
	for(i = 0; i < wide_tags_count; i++)
		if(!wide_tags[i].reported && wide_tags[i].context)
			wide_tag_warning(arg, &wide_tags[i].tag,
					 wide_tags[i].context);
	free(seen);
	free(wide_tags);
	wide_tags = NULL;
	wide_tags_count = 0;
}

static int
_print_tag(arg_t *arg, struct asn1p_type_tag_s *tag) {

	if(tag->number_ref) {
		FATAL("The number of a tag of %s at line %d is not resolved",
			arg->expr->Identifier, arg->expr->_lineno);
		exit(70);	/* EX_SOFTWARE */
	}
	OUT("(");
	switch(tag->tag_class) {
	case TC_UNIVERSAL:		OUT("ASN_TAG_CLASS_UNIVERSAL"); break;
	case TC_APPLICATION:		OUT("ASN_TAG_CLASS_APPLICATION"); break;
	case TC_CONTEXT_SPECIFIC:	OUT("ASN_TAG_CLASS_CONTEXT"); break;
	case TC_PRIVATE:		OUT("ASN_TAG_CLASS_PRIVATE"); break;
	case TC_NOCLASS:
		break;
	}
	/* from 2^29 the shift does not fit an int */
	if(tag->tag_value < 0x20000000)
		OUT(" | (%s << 2))", asn1p_itoa(tag->tag_value));
	else {
		/* asn1p_itoa() writes the U itself above 2^63-1 */
		const char *n = asn1p_itoa(tag->tag_value);
		OUT(" | ((ber_tlv_tag_t)%s%s << 2))", n,
		    strchr(n, 'U') ? "" : "U");
	}
	if(tag->tag_value > WIDE_TAG_LIMIT) wide_tag_written(arg, tag);

	return 0;
}


static int
_tag2el_cmp(const void *ap, const void *bp) {
	const tag2el_t *a = ap;
	const tag2el_t *b = bp;
	const struct asn1p_type_tag_s *ta = &a->el_tag;
	const struct asn1p_type_tag_s *tb = &b->el_tag;

	if(ta->tag_class == tb->tag_class) {
		if(ta->tag_value == tb->tag_value) {
			/*
			 * Sort by their respective positions.
			 */
			if(a->el_no < b->el_no)
				return -1;
			else if(a->el_no > b->el_no)
				return 1;
			return 0;
		} else if(ta->tag_value < tb->tag_value)
			return -1;
		else
			return 1;
	} else if(ta->tag_class < tb->tag_class) {
		return -1;
	} else {
		return 1;
	}
}

/*
 * For constructed types, number of external tags may be greater than
 * number of elements in the type because of CHOICE type.
 * T ::= SET {		-- Three possible tags:
 *     a INTEGER,	-- One tag is here...
 *     b Choice1	-- ... and two more tags are there.
 * }
 * Choice1 ::= CHOICE {
 *     s1 IA5String,
 *     s2 ObjectDescriptor
 * }
 */
static int
_fill_tag2el_map(arg_t *arg, tag2el_t **tag2el, int *count, int el_no, fte_e flags) {
	asn1p_expr_t *expr = arg->expr;
	arg_t tmparg = *arg;
	asn1p_expr_t *v;
	int element = 0;
	int original_count = *count;
	int sort_until = -1;

	TQ_FOR(v, &(expr->members), next) {
		if(v->expr_type == A1TC_EXTENSIBLE) {
			/*
			 * CXER mandates sorting
			 * only for the root part.
			 */
			if(flags == FTE_CANONICAL_XER
			&& sort_until == -1)
				sort_until = *count;
			continue;
		}

		tmparg.expr = v;

		if(_add_tag2el_member(&tmparg, tag2el, count,
				(el_no==-1)?element:el_no, flags)) {
			return -1;
		}

		element++;
	}


	if(flags == FTE_CANONICAL_XER) {
		if(sort_until == -1) sort_until = *count;
		if(sort_until - original_count > 1)
		qsort((*tag2el) + original_count,
			sort_until - original_count,
				sizeof(**tag2el), _tag2el_cmp);
		if(arg->expr->expr_type == ASN_CONSTR_CHOICE
		&& (sort_until - original_count) >= 1) {
			/* Only take in account the root component */
			*count = original_count + 1;
		}
	} else {
		/*
		 * Sort the map according to canonical order of their
		 * tags and element numbers.
		 */
		if(*count > 1)
			qsort(*tag2el, *count, sizeof(**tag2el), _tag2el_cmp);
	}

	/*
	 * Initialize .toff_{first|last} members.
	 */
	if(*count) {
		struct asn1p_type_tag_s *cur_tag = 0;
		tag2el_t *cur = *tag2el;
		tag2el_t *end = cur + *count;
		int occur, i;
		for(occur = 0; cur < end; cur++) {
			if(cur_tag == 0
			|| cur_tag->tag_value != cur->el_tag.tag_value
			|| cur_tag->tag_class != cur->el_tag.tag_class) {
				cur_tag = &cur->el_tag;
				occur = 0;
			} else {
				occur++;
			}
			cur->toff_first = -occur;
			for(i = 0; i >= -occur; i--)
				cur[i].toff_last = -i;
		}
	}

	return 0;
}

static int
_add_tag2el_member(arg_t *arg, tag2el_t **tag2el, int *count, int el_no, fte_e flags) {
	struct asn1p_type_tag_s tag;
	int ret;

	assert(el_no >= 0);

	/*
	 * The components of a [[ ]] group, each mapped to the group.
	 */
	if(arg->expr->marker.flags & EM_EXTENSION_GROUP) {
		return _fill_tag2el_map(arg, tag2el, count, el_no, flags);
	}

    ret = WITH_MODULE_NAMESPACE(
        arg->expr->module, expr_ns,
        asn1f_fetch_outmost_tag(arg->asn, expr_ns, arg->expr->module, arg->expr,
                                &tag, AFT_IMAGINARY_ANY));
    if(ret == 0) {
		tag2el_t *te;
		int new_count = (*count) + 1;
		void *p;

		if(tag.tag_value == -1) {
			/*
			 * This is an untagged ANY type,
			 * proceed without adding a tag
			 */
			return 0;
		}

		p = realloc(*tag2el, new_count * sizeof(tag2el_t));
		if(p)	*tag2el = p;
		else	return -1;

		if(0) DEBUG("Found tag for %s: %ld",
			arg->expr->Identifier,
			(long)tag.tag_value);

		te = &((*tag2el)[*count]);
		te->el_tag = tag;
		te->el_no = el_no;
		te->from_expr = arg->expr;
		*count = new_count;
		return 0;
	}

	DEBUG("Searching tag in complex expression %s:%x at line %d",
		arg->expr->Identifier,
		arg->expr->expr_type,
		arg->expr->_lineno);

	/*
	 * Iterate over members of CHOICE type.
	 */
	if(arg->expr->expr_type == ASN_CONSTR_CHOICE) {
		return _fill_tag2el_map(arg, tag2el, count, el_no, flags);
	}

	if(arg->expr->expr_type == A1TC_REFERENCE) {
		arg_t tmp = *arg;
		asn1p_expr_t *expr;
        expr = WITH_MODULE_NAMESPACE(
            tmp.expr->module, expr_ns,
            asn1f_lookup_symbol_ex(tmp.asn, expr_ns, tmp.expr,
                                   arg->expr->reference));
        if(expr) {
			tmp.expr = expr;
			return _add_tag2el_member(&tmp, tag2el, count, el_no, flags);
		} else {
			FATAL("Cannot dereference %s at line %d",
				arg->expr->Identifier,
				arg->expr->_lineno);
			return -1;
		}
	}

	DEBUG("No tag for %s at line %d",
		arg->expr->Identifier,
		arg->expr->_lineno);

	return -1;
}

static int
emit_tag2member_map(arg_t *arg, tag2el_t *tag2el, int tag2el_count, const char *opt_modifier) {
	asn1p_expr_t *expr = arg->expr;
	int i;

	if(!tag2el_count) return 0;	/* No top level tags */

	OUT("static const asn_TYPE_tag2member_t asn_MAP_%s_tag2el%s_%d[] = {\n",
		MKID(expr), opt_modifier?opt_modifier:"",
		expr->_type_unique_index);
	for(i = 0; i < tag2el_count; i++) {
		OUT("    { ");
		_print_tag(arg, &tag2el[i].el_tag);
		OUT(", ");
		OUT("%d, ", tag2el[i].el_no);
		OUT("%d, ", tag2el[i].toff_first);
		OUT("%d ", tag2el[i].toff_last);
		OUT("}%s /* ",
			(i + 1 < tag2el_count) ? "," : "");
		/*
		 * The name of a type written in an object is its whole text:
		 * a comment in it must not end this one.
		 */
		for(const char *p = tag2el[i].from_expr->Identifier; *p; p++)
			OUT(((p[0] == '*' && p[1] == '/')
			    || (p[0] == '/' && p[1] == '*')) ? "%c " : "%c", *p);
        if(arg->flags & A1C_LINE_REFS)
            OUT("at %d", tag2el[i].from_expr->_lineno);
        OUT(" */\n");
	}
	OUT("};\n");

	return 0;
}

static enum tvm_compat
emit_tags_vectors(arg_t *arg, asn1p_expr_t *expr, int *tags_count_r, int *all_tags_count_r) {
	struct asn1p_type_tag_s *tags = 0;	/* Effective tags */
	struct asn1p_type_tag_s *all_tags = 0;	/* The full array */
	int tags_count = 0;
	int all_tags_count = 0;
	enum tvm_compat tv_mode = _TVM_SAME;
	int aft = 0;
	int i;

	/* Cleanup before proceeding. */
	*tags_count_r = 0;
	*all_tags_count_r = 0;

	/* A tagged defined type of an open type has the tags written around it
	 * (X.680 31.2.7 c): the open type itself has none */
	if(asn1c_is_open_value_type(arg, expr))
		aft = AFT_IMAGINARY_ANY;

	/* The tags which asn1c_lang_C_OpenType() gave to an open type: they are
	 * all there is, an open type has none of its own (X.681 14.2) */
	if(expr->expr_type == ASN_CONSTR_OPEN_TYPE && expr->tag.tag_class) {
		tags_count = all_tags_count = expr->tag.inner_count + 1;
		tags = calloc(tags_count, sizeof(*tags));
		all_tags = calloc(tags_count, sizeof(*all_tags));
		assert(tags && all_tags);
		for(i = 0; i < tags_count; i++)
			tags[i] = all_tags[i] = asn1p_tag_nth(&expr->tag, i);
	} else {
		/* Fetch a chain of tags */
	    tags_count = WITH_MODULE_NAMESPACE(
	        expr->module, expr_ns,
	        asn1f_fetch_tags(arg->asn, expr_ns, expr->module, expr, &tags, aft));
	    if(tags_count < 0) {
			DEBUG("fail to fetch tags for %s", expr->Identifier);
			return -1;
		}

		/* Fetch a chain of tags */
	    all_tags_count = WITH_MODULE_NAMESPACE(
	        expr->module, expr_ns,
	        asn1f_fetch_tags(arg->asn, expr_ns, expr->module, expr, &all_tags,
	                         aft | AFT_FULL_COLLECT));
	    if(all_tags_count < 0) {
			free(tags);
			DEBUG("fail to fetch tags chain for %s", expr->Identifier);
			return -1;
		}
	}

	/* the tag which stands for the open type is not one */
	if(tags_count && tags[tags_count - 1].tag_value == -1)
		tags_count--;
	if(all_tags_count && all_tags[all_tags_count - 1].tag_value == -1)
		all_tags_count--;

	assert(tags_count <= all_tags_count);
	assert((tags_count?0:1) == (all_tags_count?0:1));

	if(tags_count <= all_tags_count) {
		for(i = 0; i < tags_count; i++) {
			if(tags[i].tag_value != all_tags[i].tag_value
			|| tags[i].tag_class != all_tags[i].tag_class) {
				tv_mode = _TVM_DIFFERENT;
				break;
			}
		}
		if(i == tags_count && tags_count < all_tags_count)
			tv_mode = _TVM_SUBSET;
	} else {
		tv_mode = _TVM_DIFFERENT;
	}

#define	EMIT_TAGS_TABLE(name, tags, tags_count)	do {			\
		OUT("static const ber_tlv_tag_t asn_DEF_%s%s_tags_%d[] = {\n",\
			MKID(expr), name,			\
			expr->_type_unique_index);			\
		INDENT(+1);						\
		/* Print the array of collected tags */			\
		for(i = 0; i < tags_count; i++) {			\
			if(i) OUT(",\n");				\
			_print_tag(arg, &tags[i]);			\
		}							\
		OUT("\n");						\
		INDENT(-1);						\
		OUT("};\n");						\
	} while(0)

	if(tags_count) {
		if(tv_mode == _TVM_SUBSET)
			EMIT_TAGS_TABLE("", all_tags, all_tags_count);
		else
			EMIT_TAGS_TABLE("", tags, tags_count);
	}

	if(all_tags_count) {
		if(tv_mode == _TVM_DIFFERENT)
			EMIT_TAGS_TABLE("_all", all_tags, all_tags_count);
	}

	free(tags);
	free(all_tags);

	*tags_count_r = tags_count;
	*all_tags_count_r = all_tags_count;

	return tv_mode;
}

static int
expr_elements_count(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_expr_t *topmost_parent;
	asn1p_expr_t *v;
	int elements = 0;

    topmost_parent = WITH_MODULE_NAMESPACE(
        expr->module, expr_ns,
        asn1f_find_terminal_type_ex(arg->asn, expr_ns, expr));
    if(!topmost_parent) return 0;

	if(!(topmost_parent->expr_type & ASN_CONSTR_MASK)
	&& !(topmost_parent->expr_type == ASN_BASIC_INTEGER)
	&& !(topmost_parent->expr_type == ASN_BASIC_ENUMERATED)
	&& !(topmost_parent->expr_type == ASN_BASIC_BIT_STRING))
		return 0;

	TQ_FOR(v, &(topmost_parent->members), next) {
		if(v->expr_type != A1TC_EXTENSIBLE)
			elements++;
	}
	/* -fopen-type-unknown: <T>_PR_unknown is the last member of the table */
	if(choice_has_unknown_alt(arg, topmost_parent))
		elements++;

	return elements;
}

static asn1p_expr_type_e
expr_get_type(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_expr_t *terminal;
	terminal = asn1f_find_terminal_type_ex(arg->asn, arg->ns, expr);
	if(terminal) return terminal->expr_type;
	return A1TC_INVALID;
}

static asn1c_integer_t
PER_FROM_alphabet_characters(asn1cnst_range_t *range) {
	asn1c_integer_t numchars = 0;
	if(range->el_count) {
		int i;
		for(i = 0; i < range->el_count; i++)
			numchars
			+= PER_FROM_alphabet_characters(range->elements[i]);
	} else {
		assert(range->left.type == ARE_VALUE);
		assert(range->right.type == ARE_VALUE);
		numchars = 1 + (range->right.value - range->left.value);
	}
	return numchars;
}

static void
emit_single_member_OER_constraint_comment(arg_t *arg, asn1cnst_range_t *range, char *type) {

	/*
	 * Print some courtesy debug information.
	 */
    if(range
       && (range->left.type == ARE_VALUE || range->right.type == ARE_VALUE)) {
        OUT("\t/* ");
		if(type) OUT("(%s", type);
		OUT("(");
		if(range->left.type == ARE_VALUE)
			OUT("%s", asn1p_itoa(range->left.value));
		else
			OUT("MIN");
		OUT("..");
		if(range->right.type == ARE_VALUE)
			OUT("%s", asn1p_itoa(range->right.value));
		else
			OUT("MAX");
		if(range->extensible) OUT(",...");
		if(type) OUT(")");
		OUT(") */");
	}
}

static int
emit_single_member_OER_constraint_value(arg_t *arg, asn1p_expr_type_e etype,
                                        asn1cnst_range_t *range) {
    if(!range) {
        /* oer_support.h: asn_oer_constraint_s */
        OUT("{ 0, 0 }");
        return 0;
    }

	if(range->incompatible || range->not_OER_visible) {
		OUT("{ 0, 0 }");
    } else if(etype == ASN_BASIC_REAL) {
        /* etype is the type of the member being described: arg->expr is the
         * enclosing type when this is a member table */
        if(range->narrowing == NARROW_FLOAT32) {
            OUT("{ sizeof(float), 0 }");
        } else if(range->narrowing == NARROW_DOUBLE64) {
            OUT("{ sizeof(double), 0 }");
        } else {
            OUT("{ 0, 0 }");
        }
    } else if(range->left.type == ARE_VALUE && range->left.value >= 0
              && range->right.type == ARE_MAX) {
        OUT("{ 0, 1 }");
	} else if(range->left.type == ARE_VALUE &&
            range->right.type == ARE_VALUE) {
        asn1c_integer_t lb = range->left.value;
        asn1c_integer_t ub = range->right.value;
        unsigned width = 0;
        unsigned positive = 0;


        if(lb >= 0) {
            /* X.969 08/2015 10.2(a) */
            if(ub <= 255) {
                width = 1;
            } else if(ub <= 65535) {
                width = 2;
            } else if(ub <= (asn1c_integer_t)4294967295UL) {
                width = 4;
#ifdef HAVE_128_BIT_INT
            } else if(ub <= (asn1c_integer_t)18446744073709551615ULL) {
                width = 8;
            }   /* else: wider than 64 bits, variable length (width 0) */
#else
            } else {
                width = 8;  /* ub never exceeds INT64_MAX here */
            }
#endif
            positive = 1;
        } else {
            positive = 0;
            /* X.969 08/2015 10.2(b) - no lower bound or negative lower bound */
            if(lb >= -128 && ub <= 127) {
                width = 1;
            } else if(lb >= -32768 && ub <= 32767) {
                width = 2;
            } else if(lb >= -2147483648L && ub <= 2147483647L) {
                width = 4;
            } else if(lb >= (-9223372036854775807LL-1)
                      && ub <= 9223372036854775807LL) {
                width = 8;
            }
        }
        OUT("{ %u, %u }", width, positive);
    } else {
        OUT("{ 0, 0 }");
    }

    return 0;
}

static int
emit_single_member_OER_constraint_size(arg_t *arg, asn1cnst_range_t *range) {
    if(!range) {
        /* oer_support.h: asn_oer_constraint_s */
		OUT("-1");
		return 0;
    }

    if(range->incompatible || range->not_OER_visible) {
        OUT("-1");
    } else {
        if(range->left.type == ARE_VALUE && range->right.type == ARE_VALUE
           && range->left.value == range->right.value
           && range->left.value >= 0
           /* ssize_t: no length of such a size exists */
           && range->left.value <= (asn1c_integer_t)INT64_MAX) {
            OUT("%s", asn1p_c_literal(range->left.value));
        } else {
            OUT("-1");
        }
    }

	return 0;
}

/*
 * PER encodes a constrained INTEGER as an offset from the lower bound in at
 * most 64 bits (asn_per_constraint_t holds the bounds in 64 bits, signed or,
 * with APC_UNSIGNED_BOUNDS, unsigned). Refuse a value constraint
 *  - whose bounds are outside -2^63..2^64-1, or which spans more than 2^64
 *    values (reason 1);
 *  - which has a negative lower bound and an upper bound above 2^63-1, so
 *    that the bounds are neither all signed nor all unsigned (reason 2);
 *  - which is semi-constrained (lb..MAX) with a lower bound above 2^63-1
 *    (reason 3).
 * Nothing is computed beyond ub - lb, which fits in the compiler's integer
 * after the bounds have been checked. Returns 0 when the range is supported.
 */
static int
PER_value_range_too_wide(const asn1cnst_range_t *range) {
	asn1c_integer_t lb = range->left.value;
	asn1c_integer_t ub = range->right.value;

	if(sizeof(asn1c_integer_t) <= 8)
		return 0;
	if(range->empty_constraint)
		return 0;
	if(lb < (asn1c_integer_t)INT64_MIN
	|| lb > (asn1c_integer_t)UINT64_MAX)
		return 1;
	if(range->right.type != ARE_VALUE)
		return lb > (asn1c_integer_t)INT64_MAX ? 3 : 0;
	if(ub < (asn1c_integer_t)INT64_MIN
	|| ub > (asn1c_integer_t)UINT64_MAX)
		return 1;
	if((ub - lb) >= ((asn1c_integer_t)UINT64_MAX) + 1)
		return 1;
	if(lb < 0 && ub > (asn1c_integer_t)INT64_MAX)
		return 2;
	return 0;
}

static const char *
PER_bound_string(char *buf, size_t size, asn1c_integer_t v) {
	size_t len;
	snprintf(buf, size, "%s", asn1p_itoa(v));
	len = strlen(buf);
	if(len && buf[len - 1] == 'U') buf[len - 1] = '\0';
	return buf;
}

/*
 * The number of bits of ub - lb (0 for lb == ub): the width of a constrained
 * whole number of the range lb..ub (X.691 11.5.3).
 */
static int
PER_range_bits(asn1c_integer_t lb, asn1c_integer_t ub) {
#ifdef HAVE_128_BIT_INT
	unsigned __int128 d = (unsigned __int128)ub - (unsigned __int128)lb;
#else
	uintmax_t d = (uintmax_t)ub - (uintmax_t)lb;
#endif
	int bits = 0;
	while(d) { bits++; d >>= 1; }
	return bits;
}

/*
 * The bounds of an INTEGER_t constraint that the 64-bit bound fields cannot
 * hold are 128-bit numbers (APC_BIG_BOUNDS in per_support.h): the value member
 * holds the lower bound, the size member (unused by INTEGER) the upper one,
 * as the low and the high 64 bits.
 */
static int per_big_active;
static asn1c_integer_t per_big_ub;

static void
PER_split_bound(asn1c_integer_t v, int64_t *hi, int64_t *lo) {
#ifdef HAVE_128_BIT_INT
	unsigned __int128 u = (unsigned __int128)v;
	uint64_t h = (uint64_t)(u >> 64), l = (uint64_t)u;
	/* the same bits, as signed numbers */
	*hi = h > (uint64_t)INT64_MAX ? -(int64_t)(~h) - 1 : (int64_t)h;
	*lo = l > (uint64_t)INT64_MAX ? -(int64_t)(~l) - 1 : (int64_t)l;
#else
	*hi = v < 0 ? -1 : 0;
	*lo = (int64_t)v;
#endif
}

static void
PER_emit_split(arg_t *arg, asn1c_integer_t v) {
	int64_t hi, lo;
	PER_split_bound(v, &hi, &lo);
	OUT("%s, ", asn1p_c_literal((asn1c_integer_t)lo));
	OUT("%s", asn1p_c_literal((asn1c_integer_t)hi));
}

static int
emit_single_member_PER_constraint(arg_t *arg, asn1cnst_range_t *range, int alphabetsize, const char *type) {
    int too_wide;

    if(type && per_big_active) {
		/* the upper bound of the INTEGER_t value constraint */
		per_big_active = 0;
		OUT("{ APC_UNCONSTRAINED,\t-1, -1, ");
		PER_emit_split(arg, per_big_ub);
		OUT(" }");
		return 0;
	}

    if(!range || range->incompatible || range->not_PER_visible) {
        OUT("{ APC_UNCONSTRAINED,\t-1, -1,  0,  0 }");
		return 0;
    }

    if(expr_get_type(arg, arg->expr) == ASN_BASIC_REAL) {
        /* Unsupported */
        OUT("{ APC_UNCONSTRAINED,\t-1, -1,  0,  0 }");
        return 0;
    }

    if(!alphabetsize && !type
	&& range->left.type == ARE_VALUE
	&& (too_wide = PER_value_range_too_wide(range)) != 0
	&& per_big_active) {
		/*
		 * X.691 11.5.6, 11.5.7, 11.7, 13.2.2, 13.2.3: any bounds and
		 * range are encoded, from the octets of the INTEGER_t.
		 */
		OUT("{ APC_%s | APC_BIG_BOUNDS%s, %d, -1, ",
			range->right.type == ARE_VALUE
				? "CONSTRAINED" : "SEMI_CONSTRAINED",
			range->extensible ? " | APC_EXTENSIBLE" : "",
			range->right.type == ARE_VALUE
				? PER_range_bits(range->left.value,
						range->right.value)
				: -1);
		PER_emit_split(arg, range->left.value);
		OUT(" }");
		goto pcmt;
	}

    if(!alphabetsize && !type
	&& range->left.type == ARE_VALUE
	&& (too_wide = PER_value_range_too_wide(range)) != 0) {
		char lbuf[48], rbuf[48];
		FATAL("%s: %s at line %d: PER cannot encode the constraint "
			"(%s..%s): %s%s",
			arg->expr->module->ModuleName, arg->expr->Identifier,
			arg->expr->_lineno,
			PER_bound_string(lbuf, sizeof lbuf, range->left.value),
			range->right.type == ARE_VALUE
				? PER_bound_string(rbuf, sizeof rbuf,
						range->right.value)
				: "MAX",
			too_wide == 2
			? "its bounds mix negative values with values above "
			  "9223372036854775807"
			: too_wide == 3
			? "a lower bound above 9223372036854775807 is not "
			  "supported without an upper bound"
			: "its bounds must lie within "
			  "-9223372036854775808..18446744073709551615 and "
			  "span at most 2^64 values",
			(arg->flags & A1C_GO_BACKEND) ? ""
				: " (use -no-gen-PER, or narrower bounds)");
		return -1;
	}

    if(range->left.type == ARE_VALUE) {
		if(range->right.type == ARE_VALUE) {
			/*
			 * The values of the range are counted as ub - lb (unsigned,
			 * as 1 + ub - lb does not fit the compiler's integer at
			 * the edge of it).
			 */
			size_t rbits;	/* Value range bits */
			ssize_t ebits;	/* Value effective range bits */
			int unsigned_bounds;

			/* Compute real constraint */
			if(alphabetsize) {
				/* X.691: 27.5.2 */
				asn1c_integer_t r =
					PER_FROM_alphabet_characters(range);
				rbits = r > 1 ? PER_range_bits(1, r) : 0;
			} else if(range->empty_constraint) {
				rbits = 0;
			} else {
				rbits = PER_range_bits(range->left.value,
							range->right.value);
			}

			if(alphabetsize) {
				ebits = rbits;
			} else {
				/* X.691, #10.9.4.1 */
				ebits = rbits;
				if(rbits > 16
				|| range->right.value >= 65536)
					ebits = -1;
			}

			/*
			 * A value range 0 <= lb, ub > INT64_MAX does not fit
			 * the signed bound fields: the bounds are emitted as
			 * unsigned literals and flagged for the runtime.
			 */
			unsigned_bounds = !alphabetsize && !type
				&& range->left.value >= 0
				&& range->right.value
					> (asn1c_integer_t)0x7fffffffffffffffLL
				&& range->right.value
					<= (asn1c_integer_t)UINT64_MAX;

			OUT("{ APC_CONSTRAINED%s%s,%s% d, % d, ",
				unsigned_bounds ? " | APC_UNSIGNED_BOUNDS" : "",
				range->extensible
					? " | APC_EXTENSIBLE" : "",
				(range->extensible || unsigned_bounds) ? " " : "\t",
				(int)rbits, (int)ebits);

			if(alphabetsize) {
				asn1c_integer_t lv = range->left.value;
				asn1c_integer_t rv = range->right.value;
				int gcmt = 0;
				if(lv > 0x7fffffff) { lv = 0x7fffffff; gcmt++; }
				if(rv > 0x7fffffff) { rv = 0x7fffffff; gcmt++; }
				if(gcmt) {
					OINTS(lv); OUT(", "); OINTS(rv); OUT(" }");
					goto pcmt;
				}
			}
		} else {
			if(range->extensible) {
				OUT("{ APC_SEMI_CONSTRAINED | APC_EXTENSIBLE, "
					"-1, -1, ");
			} else {
				OUT("{ APC_SEMI_CONSTRAINED,\t-1, -1, ");
			}
		}
		{
			asn1c_integer_t lb = range->left.value;
			asn1c_integer_t ub = range->right.value;
			/*
			 * The run time holds the bounds of a SIZE in asn_int_t.
			 * No length is above INT64_MAX-1, so a larger upper bound
			 * is emitted as that (and ub - lb + 1 does not overflow
			 * in APER). A lower bound above INT64_MAX is one no
			 * length reaches; it is emitted as INT64_MAX, which no
			 * length reaches either, so that the PER encoders refuse
			 * every length (X.691 17.4: there is no encoding below
			 * "lb") and the random fill makes none. With an extension
			 * marker every length is outside the root (X.691 17.3).
			 */
			if(type && !alphabetsize) {
				if(lb > (asn1c_integer_t)INT64_MAX)
					lb = (asn1c_integer_t)INT64_MAX;
				if(ub > (asn1c_integer_t)INT64_MAX - 1)
					ub = (asn1c_integer_t)INT64_MAX - 1;
			}
			OINTS(lb); OUT(", ");
			OINTS(ub); OUT(" }");
		}
	} else if(range->empty_root && range->extensible) {
		OUT("{ APC_UNCONSTRAINED | APC_EXTENSIBLE,\t-1, -1,  0,  0 }");
	} else {
		OUT("{ APC_UNCONSTRAINED,\t-1, -1,  0,  0 }");
	}

  pcmt:

	/*
	 * Print some courtesy debug information.
	 */
	if(range->left.type == ARE_VALUE
	|| range->right.type == ARE_VALUE) {
		OUT("\t/* ");
		if(type) OUT("(%s", type);
		OUT("(");
		if(range->left.type == ARE_VALUE)
			OUT("%s", asn1p_itoa(range->left.value));
		else
			OUT("MIN");
		OUT("..");
		if(range->right.type == ARE_VALUE)
			OUT("%s", asn1p_itoa(range->right.value));
		else
			OUT("MAX");
		if(range->extensible) OUT(",...");
		if(type) OUT(")");
		OUT(") */");
	}

	return 0;
}

static int
emit_member_OER_constraints(arg_t *arg, asn1p_expr_t *expr, const char *pfx) {
    int save_target = arg->target->target;
    asn1cnst_range_t *range;
	asn1p_expr_type_e etype;

    etype = expr_get_type(arg, expr);

    if((arg->flags & A1C_GEN_OER)
       && (expr->combined_constraints || etype == ASN_BASIC_ENUMERATED
           || etype == ASN_CONSTR_CHOICE)) {
        /* Fall through */
    } else {
        return 0;
    }

    REDIR(OT_CTDEFS);

    OUT("static asn_oer_constraints_t "
        "asn_OER_%s_%s_constr_%d CC_NOTUSED = {\n",
        pfx, MKID(expr), expr->_type_unique_index);

    INDENT(+1);

    if(etype == ASN_BASIC_TIME) {
        /* X.696 29.1: the form that all the values share (see TIME_type.c) */
        asn_time_rowsel_t sel;
        asn1c_time_rows(expr->combined_constraints, &sel);
        OUT("{ %u, ASN_TIME_CT_MAGIC },\t/* TIME: form %u of X.696 29.1 */\n",
            (unsigned)(sel.oer_form | (sel.oer_date << 4)
                       | (sel.oer_time << 8) | (sel.oer_local << 12)),
            (unsigned)sel.oer_form);
        OUT("%ld\t/* the n of Time=HMSFn */\n", (long)sel.oer_n);
        INDENT(-1);
        OUT("};\n");
        REDIR(save_target);
        return 0;
    }

    /* .value{.width,.positive} */
    range = asn1constraint_compute_OER_range(expr->Identifier, etype,
                                             expr->combined_constraints,
                                             ACT_EL_RANGE, 0, 0, 0);
    if(emit_single_member_OER_constraint_value(arg, etype, range)) {
        return -1;
    }
    emit_single_member_OER_constraint_comment(arg, range, 0);
    asn1constraint_range_free(range);

	OUT(",\n");

    /* .size */
    range = asn1constraint_compute_OER_range(expr->Identifier, etype,
                                             expr->combined_constraints,
                                             ACT_CT_SIZE, 0, 0, 0);
    if(emit_single_member_OER_constraint_size(arg, range)) {
        return -1;
    }
    emit_single_member_OER_constraint_comment(arg, range, "SIZE");
    asn1constraint_range_free(range);

    INDENT(-1);

    OUT("};\n");

    REDIR(save_target);

    return 0;
}

/*
 * X.697: a BIT STRING with a fixed size is encoded as a plain hex string.
 * The visibility rule is the one of OER: SIZE(12) is fixed; SIZE(1..16),
 * SIZE(8,...) and the absence of a constraint are not.
 * Returns 1 and sets (*size) if (expr) is a fixed-size BIT STRING under
 * -gen-JER, else 0. This is the single place deciding whether a JER
 * constraints table is emitted and referred to.
 */
static int
jer_fixed_bit_string_size(arg_t *arg, asn1p_expr_t *expr, long long *size) {
	asn1p_expr_type_e etype;
	asn1cnst_range_t *range;
	int fixed;

	if(!(arg->flags & A1C_GEN_JER) || !expr->combined_constraints)
		return 0;

	etype = expr_get_type(arg, expr);
	if(etype != ASN_BASIC_BIT_STRING)
		return 0;

	range = asn1constraint_compute_OER_range(expr->Identifier, etype,
			expr->combined_constraints, ACT_CT_SIZE, 0, 0, 0);
	if(!range)
		return 0;
	fixed = !range->incompatible && !range->not_OER_visible
		&& !range->extensible
		&& range->left.type == ARE_VALUE && range->right.type == ARE_VALUE
		&& range->left.value == range->right.value
		&& range->left.value >= 0
		&& range->left.value <= (asn1c_integer_t)INT64_MAX;
	if(fixed && size)
		*size = range->left.value;
	asn1constraint_range_free(range);
	return fixed;
}

/*
 * X.697 23.1.3, 23.1.4: a REAL whose JER-visible effective value constraint
 * of the base is exactly {10} has its base 10 values written as a JSON
 * number, not as the object of 23.4. The value set that the constraint check
 * uses is read for it (WITH COMPONENTS boxes, special values) with the
 * visibility rules of X.697 7.2:
 *  - 7.2.1 b): a visible single value 0 / -0 / special value has no base
 *    and does not widen the base of a union with base 10 boxes: the
 *    examples of 23.3 and A.4 write REAL (0 | WITH COMPONENTS { ..., base
 *    (10), ... }) as a JSON number;
 *  - 7.2.5, 7.2.2 g), m): a union with another single value, or an
 *    extensible constraint, is not JER-visible: the set is then the
 *    universe, "not only 10";
 *  - 7.2.4: the parts of an INTERSECTION that are not visible are ignored;
 *  - 7.2.6: EXCEPT is ignored.
 */
static int real_part_base(arg_t *arg, const asn1p_constraint_t *ct, int base,
		int singles);

static int
real_constraint_extensible(const asn1p_constraint_t *ct) {
	unsigned int i;
	if(ct->type == ACT_EL_EXT)
		return 1;
	for(i = 0; i < ct->el_count; i++)
		if(real_constraint_extensible(ct->elements[i]))
			return 1;
	return 0;
}

/*
 * A REAL held as REAL_t (-fwide-types) whose value set has base 2 values only:
 * base 2 boxes (WITH COMPONENTS { ..., base (2) }), or single values written
 * { mantissa M, base 2, exponent E } (with zeros and special values). The type
 * is constrained to base 2 (X.680 21.8). An extensible constraint with single
 * values is not judged.
 */
static int
real_base2_only(arg_t *arg, asn1p_expr_t *expr, const asn1p_constraint_t *ct,
		const asn1cnst_real_set_t *rs) {
	int b;

	if(!(arg->flags & A1C_USE_WIDE_TYPES))
		return 0;
	/* only a REAL held as REAL_t reads the text of XER */
	if(asn1c_REAL_storage(arg, expr) != RL_NOTFIT)
		return 0;
	if(!rs->universe && rs->n_boxes > 0) {
		for(b = 0; b < rs->n_boxes; b++)
			if(rs->box[b].bases != ASN1CNST_REAL_BASE2)
				break;
		if(b == rs->n_boxes)
			return 1;
	}
	return !real_constraint_extensible(ct)
		&& real_part_base(arg, ct, ASN1CNST_REAL_BASE2, 0) == 2;
}

/*
 * The constraint that fixes the base of a REAL: its own, or with those of the
 * types that hold it.
 */
static const asn1p_constraint_t *
real_base_ct(const asn1p_expr_t *expr) {
	return expr->outer_real_constraints
		? expr->outer_real_constraints : expr->combined_constraints;
}

static int
real_constraint_base2_only(arg_t *arg, asn1p_expr_t *expr,
		const asn1p_constraint_t *ct) {
	asn1cnst_real_set_t real_set;

	if(!ct || expr_get_type(arg, expr) != ASN_BASIC_REAL)
		return 0;
	asn1constraint_real_set(ct, &real_set);
	return real_base2_only(arg, expr, ct, &real_set);
}

/* By its own constraint: what its value notation (a DEFAULT) goes by */
int
real_type_base2_only(arg_t *arg, asn1p_expr_t *expr) {
	return real_constraint_base2_only(arg, expr,
		expr->combined_constraints);
}

/* Whether a part of a REAL's constraint has all the values of one base. */
static int
real_part_all_base(const asn1p_constraint_t *ct, int base) {
	asn1cnst_real_set_t set;
	unsigned int i;
	int b;

	if(ct->type == ACT_CA_UNI || ct->type == ACT_CA_CSV) {
		for(i = 0; i < ct->el_count; i++)
			if(real_part_all_base(ct->elements[i], base))
				return 1;
		return 0;
	}
	if((ct->type == ACT_CA_SET || ct->type == ACT_CA_INT)
	   && ct->el_count == 1)	/* parentheses */
		return real_part_all_base(ct->elements[0], base);
	if(ct->type != ACT_CT_WCOMPS)
		return 0;
	asn1constraint_real_set(ct, &set);
	if(set.universe)
		return 0;
	for(b = 0; b < set.n_boxes; b++)
		if((set.box[b].bases & base)
		   && !set.box[b].has_mant_min && !set.box[b].has_mant_max
		   && !set.box[b].has_exp_min && !set.box[b].has_exp_max)
			return 1;
	return 0;
}

static int real_value_in_base2(arg_t *arg, double d);

/*
 * The finite non-zero values that a part of a REAL's constraint allows:
 * 0 not known to be of `base` only, 1 there are none (special values only),
 * 2 of `base` only. asn1constraint_real_set() gives up on an extensible set,
 * which the walk reads through: the values are the root and the additions,
 * `...` adds none (X.680 50.2 NOTE 6). A single value written as a
 * realnumber is a base 10 value (X.680 21.8) when `singles` is set.
 */
static int
real_part_base(arg_t *arg, const asn1p_constraint_t *ct, int base,
		int singles) {
	asn1cnst_real_set_t set;
	const asn1p_value_t *v;
	unsigned int i;
	int b, r, best = 0;

	switch(ct->type) {
	case ACT_CA_SET:	/* serial application */
	case ACT_CA_INT:
		/* a part constrained to base 2 reads a realnumber beside it
		 * as the base 2 value (X.680 21.8, last sentence) */
		if(singles && real_part_base(arg, ct,
				ASN1CNST_REAL_BASE2, 0) == 2)
			return 0;
		for(i = 0; i < ct->el_count; i++) {
			r = real_part_base(arg, ct->elements[i], base, singles);
			if(r > best) best = r;
		}
		return best;
	case ACT_CA_UNI:
	case ACT_CA_CSV:
		for(i = 0; i < ct->el_count; i++) {
			if(ct->elements[i]->type == ACT_EL_EXT)
				continue;
			r = real_part_base(arg, ct->elements[i], base, singles);
			if(!r) return 0;
			if(r > best) best = r;
		}
		return best;
	case ACT_CA_EXC:	/* A EXCEPT B: at most A, and none of B */
		if(!ct->el_count)
			return 0;
		r = real_part_base(arg, ct->elements[0], base, singles);
		if(!r && ct->el_count > 1 && real_part_all_base(ct->elements[1],
				base ^ (ASN1CNST_REAL_BASE2 | ASN1CNST_REAL_BASE10)))
			r = 2;
		return r;
	case ACT_CA_AEX:	/* ALL EXCEPT B */
		return (ct->el_count && real_part_all_base(ct->elements[0],
				base ^ (ASN1CNST_REAL_BASE2 | ASN1CNST_REAL_BASE10)))
			? 2 : 0;
	case ACT_EL_VALUE:
		v = ct->value;
		/* { mantissa M, base 2, exponent E }, not zero: that base */
		if(v && v->type == ATV_REAL && v->real_b2m
		   && v->value.v_double != 0.0)
			return base == ASN1CNST_REAL_BASE2 ? 2 : 0;
		if(v && ((v->type == ATV_INTEGER && v->value.v_integer != 0)
		   || (v->type == ATV_REAL && v->value.v_double != 0.0
		       && v->value.v_double - v->value.v_double == 0.0))) {
			double d = v->type == ATV_INTEGER
				? (double)v->value.v_integer : v->value.v_double;
			/* a base 2 SequenceValue is that base only; a value
			 * that may name a base 2 value reference is unknown */
			if(!singles || base != ASN1CNST_REAL_BASE10 || v->real_b2m
			   || real_value_in_base2(arg, d))
				return 0;
			return 2;
		}
		/* fall through */
	case ACT_CT_WCOMPS:
		asn1constraint_real_set(ct, &set);
		if(set.universe)
			return 0;
		for(b = 0; b < set.n_boxes; b++)
			if(set.box[b].bases != base)
				return 0;
		return set.n_boxes ? 2 : 1;
	default:
		return 0;
	}
}

/*
 * Is a value governed by this type (the reference `ref`, or `inl` with the
 * constraint of a type written in place) a base 2 value (X.680 21.8)?
 */
static int
real_governor_base2(arg_t *arg, asn1p_module_t *mod, asn1p_expr_t *at,
		const asn1p_ref_t *ref, const asn1p_constraint_t *inl) {
	asn1p_expr_t *t;

	if(inl && real_part_base(arg, inl, ASN1CNST_REAL_BASE2, 0) == 2)
		return 1;
	if(!ref)
		return 0;
	t = WITH_MODULE_NAMESPACE(mod, ns,
		asn1f_lookup_symbol_ex(arg->asn, ns, at, ref));
	return t && t->combined_constraints
		&& real_part_base(arg, t->combined_constraints,
			ASN1CNST_REAL_BASE2, 0) == 2;
}

/*
 * The numbers of the REAL values that are given with a type constrained to
 * base 2 (x R2 ::= 1.5, or the actual of a dummy value R2:v): such a
 * realnumber is the base 2 value (X.680 21.8), and a constraint that names
 * it holds its number only.
 */
static int
real_value_in_base2(arg_t *arg, double d) {
	static const asn1p_t *scanned;
	static double *num;
	static size_t count, size;
	size_t i;

#define	ADD_VALUE(val) do {                                             \
		/* (a value with real_b2m says its base itself) */      \
		if((val) && !(val)->real_b2m && ((val)->type == ATV_REAL\
		    || (val)->type == ATV_INTEGER)) {                   \
			if(count == size) {                             \
				size = size ? 2 * size : 16;            \
				num = realloc(num, size * sizeof(*num));\
				if(!num) abort();                       \
			}                                               \
			num[count++] = (val)->type == ATV_INTEGER       \
				? (double)(val)->value.v_integer        \
				: (val)->value.v_double;                \
		}                                                       \
	} while(0)

	if(scanned != arg->asn) {
		asn1p_module_t *mod;
		asn1p_expr_t *v;

		scanned = arg->asn;
		count = 0;
		TQ_FOR(mod, &arg->asn->modules, mod_next) {
			TQ_FOR(v, &mod->members, next) {
				int k, p;

				if(v->meta_type == AMT_VALUE && !v->lhs_params
				   && real_governor_base2(arg, v->module, v,
					v->expr_type == A1TC_REFERENCE
						? v->reference : NULL,
					v->constraints))
					ADD_VALUE(v->value);
				if(!v->lhs_params)
					continue;
				for(p = 0; p < v->lhs_params->params_count; p++) {
					struct asn1p_param_s *par =
						&v->lhs_params->params[p];
					if(!real_governor_base2(arg, v->module, v,
						par->governor,
						par->governor_expr
						? par->governor_expr->constraints
						: NULL))
						continue;
					for(k = 0; k < v->specializations.pspecs_count;
					    k++) {
						asn1p_expr_t *rhs = v->specializations
							.pspec[k].rhs_pspecs;
						asn1p_expr_t *act;
						int n = 0;
						if(!rhs) continue;
						TQ_FOR(act, &rhs->members, next)
							if(n++ == p)
								ADD_VALUE(act->value);
					}
				}
			}
		}
	}
#undef	ADD_VALUE
	for(i = 0; i < count; i++)
		if(num[i] == d)
			return 1;
	return 0;
}

/*
 * A union of single values which has base 10 and base 2 values, `(1.5 | z)`
 * with z a base 2 value: its base is not one for all (X.680 21.3 NOTE, 21.8).
 * A double which only a base 10 value of the set equals is that value, and
 * DER, OER and PER write it in base 10 (X.690 8.5.4). The descriptor lists
 * those doubles. A number which the set has in both bases, and a set with
 * anything else (a range, WITH COMPONENTS), are left as they are.
 */
typedef struct real_doubles_s {
	double *d;
	size_t n, size;
} real_doubles_t;

static void
real_doubles_add(real_doubles_t *list, double d) {
	size_t i;

	for(i = 0; i < list->n; i++)
		if(list->d[i] == d)
			return;
	if(list->n == list->size) {
		list->size = list->size ? 2 * list->size : 8;
		list->d = realloc(list->d, list->size * sizeof(*list->d));
		if(!list->d) abort();
	}
	list->d[list->n++] = d;
}

/*
 * The base 10 and base 2 doubles of a constraint (one of unknown base is in
 * both). Returns 0 if the constraint is not known to be single values only.
 * Of the parts of a serial application or an intersection, any part which is
 * known says the base of its values.
 */
static int
real_single_bases(arg_t *arg, const asn1p_constraint_t *ct,
		real_doubles_t *b10, real_doubles_t *b2) {
	const asn1p_value_t *v;
	unsigned int i;
	int known = 0;
	double d;

	switch(ct->type) {
	case ACT_CA_SET:
	case ACT_CA_INT:
		for(i = 0; i < ct->el_count; i++) {
			real_doubles_t p10 = { 0, 0, 0 }, p2 = { 0, 0, 0 };
			size_t k;

			if(real_single_bases(arg, ct->elements[i],
					&p10, &p2)) {
				known = 1;
				for(k = 0; k < p10.n; k++)
					real_doubles_add(b10, p10.d[k]);
				for(k = 0; k < p2.n; k++)
					real_doubles_add(b2, p2.d[k]);
			}
			free(p10.d);
			free(p2.d);
		}
		return known;
	case ACT_CA_UNI:
	case ACT_CA_CSV:
		for(i = 0; i < ct->el_count; i++) {
			if(ct->elements[i]->type == ACT_EL_EXT)
				continue;
			if(!real_single_bases(arg, ct->elements[i], b10, b2))
				return 0;
		}
		return 1;
	case ACT_CA_EXC:
		return ct->el_count
			&& real_single_bases(arg, ct->elements[0], b10, b2);
	case ACT_EL_VALUE:
		v = ct->value;
		if(!v || (v->type != ATV_REAL && v->type != ATV_INTEGER))
			return 0;
		d = v->type == ATV_INTEGER
			? (double)v->value.v_integer : v->value.v_double;
		/* zeros and special values have no base */
		if(d == 0.0 || d - d != 0.0)
			return 1;
		if(v->real_b2m) {
			real_doubles_add(b2, d);
		} else {
			real_doubles_add(b10, d);
			if(real_value_in_base2(arg, d))
				real_doubles_add(b2, d);
		}
		return 1;
	default:
		return 0;
	}
}

/*
 * The doubles which the type writes in base 10 while other values of it are
 * base 2 values. Returns 0 if there are none, else the number (from 1) of the
 * list, equal for equal lists.
 */
static int
real_mixed(arg_t *arg, asn1p_expr_t *expr) {
	static real_doubles_t *lists;
	static size_t count;
	real_doubles_t b10 = { 0, 0, 0 }, b2 = { 0, 0, 0 }, list = { 0, 0, 0 };
	/* (with what its contained subtypes name) */
	const asn1p_constraint_t *ct =
		real_expanded_ct(arg, expr, real_base_ct(expr));
	size_t i, k;

	if(!ct || expr_get_type(arg, expr) != ASN_BASIC_REAL
	   || asn1c_REAL_storage(arg, expr) == RL_FITS_FLOAT32
	   || (asn1c_REAL_storage(arg, expr) == RL_NOTFIT
	       && (arg->flags & A1C_USE_WIDE_TYPES)))
		return 0;
	if(real_single_bases(arg, ct, &b10, &b2) && b2.n) {
		for(i = 0; i < b10.n; i++) {
			for(k = 0; k < b2.n; k++)
				if(b2.d[k] == b10.d[i])
					break;
			if(k == b2.n)
				real_doubles_add(&list, b10.d[i]);
		}
	}
	free(b10.d);
	free(b2.d);
	if(!list.n)
		return 0;
	for(i = 0; i < count; i++) {
		if(lists[i].n == list.n
		   && !memcmp(lists[i].d, list.d, list.n * sizeof(*list.d))) {
			free(list.d);
			return (int)i + 1;
		}
	}
	lists = realloc(lists, (count + 1) * sizeof(*lists));
	if(!lists) abort();
	lists[count++] = list;
	return (int)count;
}

/* The doubles of real_mixed() as a C array ended by 0 (no value of a list) */
static void
emit_real_base10_values(arg_t *arg, asn1p_expr_t *expr) {
	real_doubles_t b10 = { 0, 0, 0 }, b2 = { 0, 0, 0 };
	size_t i, k;

	real_single_bases(arg,
		real_expanded_ct(arg, expr, real_base_ct(expr)), &b10, &b2);
	OUT("static const double asn_SPC_%s_base10_%d[] = {",
		MKID(expr), expr->_type_unique_index);
	for(i = 0; i < b10.n; i++) {
		for(k = 0; k < b2.n; k++)
			if(b2.d[k] == b10.d[i])
				break;
		if(k == b2.n)
			OUT(" %.17g,", b10.d[i]);
	}
	OUT(" 0 };\t/* base 10, X.690 8.5.4 */\n");
	free(b10.d);
	free(b2.d);
}

/*
 * A REAL held as a C float or double (NativeReal) whose values, but for the
 * zeros, the infinities and NOT-A-NUMBER (which have no base), are base 10
 * values: DER, OER and PER write them in base 10 (X.690 8.5.4, X.691 15.1).
 * A REAL_t keeps the base of the value it holds.
 */
int
asn1c_real_base10(arg_t *arg, asn1p_expr_t *expr) {
	if(!real_base_ct(expr)
	   || expr_get_type(arg, expr) != ASN_BASIC_REAL)
		return 0;
	/* (a float is chosen for base 2 values only) */
	switch(asn1c_REAL_storage(arg, expr)) {
	case RL_FITS_FLOAT32:
		return 0;
	case RL_NOTFIT:
		if(arg->flags & A1C_USE_WIDE_TYPES)
			return 0;
		break;
	default:
		break;
	}
	return real_part_base(arg, real_base_ct(expr),
			ASN1CNST_REAL_BASE10, 1) == 2;
}

/*
 * A REAL written in place (a member, an element) whose base 10 only values
 * need a descriptor of its own to carry that to the encoders: the shared
 * asn_DEF_NativeReal, or the descriptor of the type it names, does not say it.
 * The same for a REAL_t whose own constraint leaves base 2 values only: the
 * XER decoder reads a realnumber as the base 2 value (X.680 21.8) only when
 * the descriptor says so.
 */
int
asn1c_inline_real_base(arg_t *arg, asn1p_expr_t *expr) {
	int base2 = 0;

	if(!asn1c_real_base10(arg, expr) && !real_mixed(arg, expr)) {
		if(!(arg->flags & A1C_USE_WIDE_TYPES)
		   || (!expr->constraints && !expr->outer_real_constraints)
		   || expr_get_type(arg, expr) != ASN_BASIC_REAL
		   || !real_constraint_base2_only(arg, expr, real_base_ct(expr)))
			return 0;
		base2 = 1;
	}
	if(expr->expr_type == A1TC_REFERENCE) {
		asn1p_expr_t *term;
		asn1p_ref_t *ref = expr->reference;
		/* (C.&Type members are copies of the field's type) */
		if((!expr->constraints && !expr->outer_real_constraints)
		   || !ref || !ref->comp_count
		   || ref->components[ref->comp_count - 1].name[0] == '&')
			return 0;
		if(base2) {
			/* the named type says it already */
			asn1p_expr_t *named = WITH_MODULE_NAMESPACE(expr->module,
				expr_ns, asn1f_lookup_symbol_ex(arg->asn,
					expr_ns, expr, ref));
			if(named && real_type_base2_only(arg, named))
				return 0;
		}
		term = asn1f_find_terminal_type_ex(arg->asn, arg->ns, expr);
		return term && term->expr_type == ASN_BASIC_REAL;
	}
	return expr->expr_type == ASN_BASIC_REAL;
}

/*
 * X.680 51.8: an inner type constraint of a SEQUENCE, SET or CHOICE, or of a
 * list, may leave a REAL component values of one base only, which its encoding
 * then has (X.690 8.5.4, X.691 15.1). The constraints are followed down
 * through the types written in place, and such a component gets them
 * (outer_real_constraints). A type that is referred to by name has its member
 * table and descriptor shared by all who name it, and is left as it is.
 */

/* Constraints that all hold */
typedef struct {
	const asn1p_constraint_t **ct;
	size_t n, size;
} real_parts_t;

/* The nodes made while following the constraints down */
typedef struct {
	asn1p_constraint_t **ct;
	size_t n, size;
} real_pool_t;

static void
real_parts_add(real_parts_t *p, const asn1p_constraint_t *ct) {
	if(p->n == p->size) {
		p->size = p->size ? 2 * p->size : 4;
		p->ct = realloc(p->ct, p->size * sizeof(*p->ct));
		if(!p->ct) abort();
	}
	p->ct[p->n++] = ct;
}

/* The parts of a serial application or an intersection */
static void
real_parts_flatten(real_parts_t *p, const asn1p_constraint_t *ct) {
	unsigned int i;

	if(!ct || ct->type == ACT_EL_EXT)
		return;
	if(ct->type == ACT_CA_SET || ct->type == ACT_CA_INT
	   || ((ct->type == ACT_CA_CSV || ct->type == ACT_CA_UNI)
	       && ct->el_count == 1)) {
		for(i = 0; i < ct->el_count; i++)
			real_parts_flatten(p, ct->elements[i]);
		return;
	}
	real_parts_add(p, ct);
}

/*
 * A contained subtype inside an inner type constraint (`r (R10)`, `r (Vs)`
 * with a value set parameter) is not expanded by the fixer: its values are
 * those of the named set (X.680 51.3), which may fix the base of a REAL.
 */
static asn1p_expr_t *real_spec_top;	/* the instance whose body is read */

static int
real_has_contained(const asn1p_constraint_t *ct) {
	unsigned int i;

	if(ct->type == ACT_EL_TYPE && ct->containedSubtype)
		return 1;
	for(i = 0; i < ct->el_count; i++)
		if(real_has_contained(ct->elements[i]))
			return 1;
	return 0;
}

static asn1p_constraint_t *real_expand(arg_t *arg, asn1p_expr_t *ctx,
		const asn1p_constraint_t *ct, int depth);

static int real_strip_extensions(asn1p_constraint_t *ct);

/*
 * The constraint of the set which the contained subtype `ct`, written in
 * `ctx`, names, and in *where the type or actual parameter it is written in.
 */
static const asn1p_constraint_t *
real_contained_set(arg_t *arg, asn1p_expr_t *ctx, const asn1p_constraint_t *ct,
		asn1p_expr_t **where) {
	const asn1p_value_t *cs = ct->containedSubtype;
	const asn1p_ref_t *ref = 0;
	asn1p_expr_t *spec, *t, from;

	*where = ctx;
	if(cs->type == ATV_VALUESET)
		return cs->value.constraint;
	if(cs->type == ATV_REFERENCED) {
		ref = cs->value.reference;
	} else if(cs->type == ATV_TYPE) {
		if(cs->value.v_type->rhs_pspecs)
			return 0;
		if(cs->value.v_type->expr_type != A1TC_REFERENCE) {
			*where = cs->value.v_type;
			return cs->value.v_type->constraints;
		}
		ref = cs->value.v_type->reference;
	}
	if(!ref || !ref->comp_count)
		return 0;

	spec = ctx->lhs_params && ctx->spec_index >= 0 ? ctx : real_spec_top;
	if(spec && spec->lhs_params && spec->rhs_pspecs && ref->comp_count == 1) {
		asn1p_expr_t *actual = TQ_FIRST(&spec->rhs_pspecs->members);
		int i;
		for(i = 0; actual && i < spec->lhs_params->params_count;
		    i++, actual = TQ_NEXT(actual, next)) {
			if(strcmp(spec->lhs_params->params[i].argument,
					ref->components[0].name))
				continue;
			if(actual->meta_type == AMT_VALUESET) {
				*where = actual;
				return actual->constraints;
			}
			if(!actual->reference)
				return 0;
			ctx = actual;
			ref = actual->reference;
			break;
		}
	}
	from = *ctx;
	if(ct->module) from.module = ct->module;
	from.rhs_pspecs = 0;
	t = WITH_MODULE_NAMESPACE(from.module, expr_ns,
		asn1f_lookup_symbol_ex(arg->asn, expr_ns, &from, ref));
	if(!t || t->lhs_params)
		return 0;
	*where = t;
	return t->combined_constraints ? t->combined_constraints
				       : t->constraints;
}

/* A copy of `ct` with its contained subtypes replaced by what they name */
static asn1p_constraint_t *
real_expand(arg_t *arg, asn1p_expr_t *ctx, const asn1p_constraint_t *ct,
		int depth) {
	asn1p_constraint_t *copy;
	unsigned int i;

	if(ct->type == ACT_EL_TYPE && ct->containedSubtype && depth < 16) {
		/* the sets being expanded: one which names itself ends */
		static const asn1p_constraint_t *open_set[16];
		asn1p_expr_t *where;
		const asn1p_constraint_t *set =
			real_contained_set(arg, ctx, ct, &where);
		for(i = 0; set && i < (unsigned)depth; i++)
			if(open_set[i] == set)
				set = 0;
		if(set) {
			asn1p_constraint_t *sub;
			open_set[depth] = set;
			sub = real_expand(arg, where, set, depth + 1);
			copy = asn1p_constraint_new(ct->_lineno, ct->module);
			if(!copy) abort();
			copy->type = ACT_CA_SET;
			/* X.680 51.3.3: the root values of the set */
			real_strip_extensions(sub);
			if(asn1p_constraint_insert(copy, sub)) abort();
			return copy;
		}
	}
	copy = asn1p_constraint_clone((asn1p_constraint_t *)(uintptr_t)ct);
	if(!copy) abort();
	for(i = 0; i < ct->el_count; i++) {
		if(real_has_contained(ct->elements[i])) {
			asn1p_constraint_free(copy->elements[i]);
			copy->elements[i] = real_expand(arg, ctx,
				ct->elements[i], depth);
		}
	}
	return copy;
}

/* The expanded copies made so far: the parts are compared by address */
static struct real_expanded {
	const asn1p_constraint_t *from;
	const asn1p_constraint_t *to;
} *real_expanded;
static size_t real_expanded_count, real_expanded_size;

static const asn1p_constraint_t *
real_expanded_ct(arg_t *arg, asn1p_expr_t *ctx, const asn1p_constraint_t *ct) {
	size_t i;

	if(!ct || !real_has_contained(ct))
		return ct;
	for(i = 0; i < real_expanded_count; i++)
		if(real_expanded[i].from == ct)
			return real_expanded[i].to;
	if(real_expanded_count == real_expanded_size) {
		real_expanded_size = real_expanded_size
			? 2 * real_expanded_size : 16;
		real_expanded = realloc(real_expanded,
			real_expanded_size * sizeof(*real_expanded));
		if(!real_expanded) abort();
	}
	real_expanded[real_expanded_count].from = ct;
	real_expanded[real_expanded_count].to = real_expand(arg, ctx, ct, 0);
	return real_expanded[real_expanded_count++].to;
}

/* The constraints of the type `expr`, as parts that all hold */
static void
real_parts_of(arg_t *arg, asn1p_expr_t *expr, real_parts_t *out) {
	real_parts_flatten(out,
		real_expanded_ct(arg, expr, expr->combined_constraints));
}

static asn1p_constraint_t *
real_node(const asn1p_constraint_t *origin, enum asn1p_constraint_type_e type,
		const real_parts_t *parts) {
	asn1p_constraint_t *node = asn1p_constraint_new(origin->_lineno,
		origin->module);
	size_t i;

	if(!node) abort();
	node->type = type;
	for(i = 0; parts && i < parts->n; i++) {
		asn1p_constraint_t *c = asn1p_constraint_clone(
			(asn1p_constraint_t *)(uintptr_t)parts->ct[i]);
		if(!c || asn1p_constraint_insert(node, c)) abort();
	}
	return node;
}

/* The component whose values are followed down */
typedef struct {
	const char *name;	/* NULL: the elements of a list */
	int choice;		/* an alternative of a CHOICE */
	int omissible;		/* it can be constrained to be ABSENT */
} real_comp_t;

static int
real_named(const asn1p_constraint_t *nc, const char *name) {
	return nc->type == ACT_EL_VALUE && nc->el_count == 1 && nc->value
		&& nc->value->type == ATV_REFERENCED
		&& nc->value->value.reference->comp_count == 1
		&& !strcmp(nc->value->value.reference->components[0].name,
			name);
}

/*
 * Whether no value the constraint `ct` permits has the component: it is made
 * ABSENT, by the keyword, by a FullSpecification which does not list it
 * (X.680 51.8.7), or, in a CHOICE, by another alternative being PRESENT
 * (51.8.10.2). Such an alternative of a union says nothing against the base.
 */
static int
real_comp_absent(const asn1p_constraint_t *ct, const real_comp_t *comp) {
	unsigned int i;
	int full, listed = 0, other = 0, n = 0;

	if(!comp->name)
		return 0;
	switch(ct->type) {
	case ACT_CT_WCOMPS:
		full = !(ct->el_count && ct->elements[0]->type == ACT_EL_EXT);
		for(i = 0; i < ct->el_count; i++) {
			const asn1p_constraint_t *nc = ct->elements[i];
			if(nc->type == ACT_EL_EXT)
				continue;
			if(real_named(nc, comp->name)) {
				if(nc->presence == ACPRES_ABSENT)
					return 1;
				listed = 1;
			} else if(nc->presence == ACPRES_PRESENT) {
				other = 1;
			}
		}
		return (comp->choice && other)
			|| (full && comp->omissible && !listed);
	case ACT_CA_SET:
	case ACT_CA_INT:
		for(i = 0; i < ct->el_count; i++)
			if(real_comp_absent(ct->elements[i], comp))
				return 1;
		return 0;
	case ACT_CA_UNI:
	case ACT_CA_CSV:
		for(i = 0; i < ct->el_count; i++) {
			if(ct->elements[i]->type == ACT_EL_EXT)
				continue;
			if(!real_comp_absent(ct->elements[i], comp))
				return 0;
			n++;
		}
		return n > 0;
	case ACT_CA_EXC:
		return ct->el_count
			&& real_comp_absent(ct->elements[0], comp);
	default:
		return 0;
	}
}

/*
 * What the constraints `in` of a type say of the values of its component
 * `comp` (WITH COMPONENTS), or of the elements of a list (WITH COMPONENT).
 * An extension marker of a constraint of the type is kept: the result is as
 * extensible as the constraint it is taken from.
 */
static void
real_parts_project(const real_parts_t *in, const real_comp_t *comp,
		real_parts_t *out, real_pool_t *pool) {
	const char *name = comp->name;
	size_t k;

	for(k = 0; k < in->n; k++) {
		const asn1p_constraint_t *ct = in->ct[k];
		unsigned int i;

		switch(ct->type) {
		case ACT_CT_WCOMP:
			if(!name && ct->el_count == 1)
				real_parts_flatten(out, ct->elements[0]);
			break;
		case ACT_CT_WCOMPS:
			for(i = 0; name && i < ct->el_count; i++) {
				const asn1p_constraint_t *nc = ct->elements[i];
				if(real_named(nc, name))
					real_parts_flatten(out, nc->elements[0]);
			}
			break;
		case ACT_CA_EXC:	/* what follows only removes values */
			if(ct->el_count) {
				real_parts_t first = { 0, 0, 0 };
				real_parts_flatten(&first, ct->elements[0]);
				real_parts_project(&first, comp, out, pool);
				free(first.ct);
			}
			break;
		case ACT_CA_UNI:
		case ACT_CA_CSV: {
			/* every alternative which has the component must say
			 * something */
			asn1p_constraint_t *uni = real_node(ct, ct->type, 0);
			int alternatives = 0;
			for(i = 0; i < ct->el_count; i++) {
				real_parts_t alt = { 0, 0, 0 };
				real_parts_t got = { 0, 0, 0 };
				asn1p_constraint_t *node = 0;

				if(ct->elements[i]->type == ACT_EL_EXT) {
					node = asn1p_constraint_clone(
						ct->elements[i]);
					if(!node) abort();
				} else if(real_comp_absent(ct->elements[i],
						comp)) {
					continue;
				} else {
					real_parts_flatten(&alt,
						ct->elements[i]);
					real_parts_project(&alt, comp, &got,
						pool);
					if(got.n) {
						node = real_node(ct,
							ACT_CA_SET, &got);
						alternatives++;
					}
					free(alt.ct);
					free(got.ct);
					if(!node) break;
				}
				if(asn1p_constraint_insert(uni, node))
					abort();
			}
			if(i < ct->el_count || !alternatives) {
				asn1p_constraint_free(uni);
				break;
			}
			if(pool->n == pool->size) {
				pool->size = pool->size ? 2 * pool->size : 4;
				pool->ct = realloc(pool->ct,
					pool->size * sizeof(*pool->ct));
				if(!pool->ct) abort();
			}
			pool->ct[pool->n++] = uni;
			real_parts_add(out, uni);
			break;
		}
		default:
			break;
		}
	}
}

/*
 * A serial application drops the extension markers and additions of the type
 * it is applied to (X.680 50.11): remove them from `ct`. Says whether there
 * were any. The "..." of a PartialSpecification is not one.
 */
static int
real_strip_extensions(asn1p_constraint_t *ct) {
	unsigned int i;
	int stripped = 0;

	if(ct->type == ACT_CT_WCOMP || ct->type == ACT_CT_WCOMPS)
		return 0;
	for(i = 0; i < ct->el_count; i++) {
		if(ct->elements[i]->type == ACT_EL_EXT)
			break;
		stripped |= real_strip_extensions(ct->elements[i]);
	}
	while(i < ct->el_count) {
		asn1p_constraint_free(ct->elements[--ct->el_count]);
		ct->elements[ct->el_count] = 0;
		stripped = 1;
	}
	return stripped;
}

/*
 * The constraints a REAL component has with `in` of its holders, if they fix
 * its base where its own do not; NULL otherwise.
 */
static asn1p_constraint_t *
real_component_constraint(arg_t *arg, asn1p_expr_t *expr,
		const real_parts_t *in) {
	const asn1p_constraint_t *own =
		real_expanded_ct(arg, expr, expr->combined_constraints);
	asn1p_constraint_t *all;
	int mixed;

	if(!in->n || expr->outer_real_constraints
	   || expr_get_type(arg, expr) != ASN_BASIC_REAL)
		return 0;
	all = real_node(in->ct[0], ACT_CA_SET, in);
	if(own) {
		asn1p_constraint_t *c = asn1p_constraint_clone(
			(asn1p_constraint_t *)(uintptr_t)own);
		int extensible;

		if(!c) abort();
		/* the constraints `in` are applied to the component's type */
		extensible = real_strip_extensions(c);
		/* one whose own constraint fixes the base already is left
		 * alone; an extensible one does not fix base 2 */
		if(real_part_base(arg, own, ASN1CNST_REAL_BASE10, 1) == 2
		   || (!extensible && real_part_base(arg, own,
				ASN1CNST_REAL_BASE2, 0) == 2)) {
			asn1p_constraint_free(c);
			asn1p_constraint_free(all);
			return 0;
		}
		if(asn1p_constraint_insert(all, c)) abort();
	}
	if(real_part_base(arg, all, ASN1CNST_REAL_BASE10, 1) == 2
	   || real_part_base(arg, all, ASN1CNST_REAL_BASE2, 0) == 2)
		return all;
	/* or list values which are base 10 among others which are base 2 */
	expr->outer_real_constraints = all;
	mixed = real_mixed(arg, expr);
	expr->outer_real_constraints = 0;
	if(mixed)
		return all;
	asn1p_constraint_free(all);
	return 0;
}

static void real_mark_type(arg_t *arg, asn1p_expr_t *expr,
		const real_parts_t *inherited);

/* The components of `expr`, a type written in place with constraints `all` */
static void
real_mark_members(arg_t *arg, asn1p_expr_t *expr, const real_parts_t *all) {
	asn1p_expr_t *m;

	TQ_FOR(m, &(expr->members), next) {
		real_parts_t part = { 0, 0, 0 };
		real_pool_t pool = { 0, 0, 0 };
		size_t i;

		if(m->expr_type == A1TC_EXTENSIBLE)
			continue;
		/* the components of a [[ ]] group are those of the holder */
		if(asn1f_is_ext_group(m)) {
			real_mark_members(arg, m, all);
			continue;
		}
		{
			real_comp_t comp = { 0, 0, 0 };
			int list = expr->expr_type == ASN_CONSTR_SEQUENCE_OF
				|| expr->expr_type == ASN_CONSTR_SET_OF;

			if(!list) {
				comp.name = m->Identifier;
				comp.choice =
					expr->expr_type == ASN_CONSTR_CHOICE;
				/* X.680 51.8.10.1, 51.8.10.2 */
				comp.omissible = comp.choice
					|| (m->marker.flags & EM_DEFAULT)
						== EM_OPTIONAL;
			}
			if(list || comp.name)
				real_parts_project(all, &comp, &part, &pool);
		}
		if(part.n) {
			asn1p_constraint_t *ct =
				real_component_constraint(arg, m, &part);
			if(ct) m->outer_real_constraints = ct;
		}
		real_mark_type(arg, m, &part);
		free(part.ct);
		for(i = 0; i < pool.n; i++)
			asn1p_constraint_free(pool.ct[i]);
		free(pool.ct);
	}
}

static void
real_mark_type(arg_t *arg, asn1p_expr_t *expr, const real_parts_t *inherited) {
	real_parts_t all = { 0, 0, 0 };
	size_t i;

	if(expr->expr_type != ASN_CONSTR_SEQUENCE
	   && expr->expr_type != ASN_CONSTR_SET
	   && expr->expr_type != ASN_CONSTR_CHOICE
	   && expr->expr_type != ASN_CONSTR_SEQUENCE_OF
	   && expr->expr_type != ASN_CONSTR_SET_OF)
		return;
	real_parts_of(arg, expr, &all);
	for(i = 0; inherited && i < inherited->n; i++)
		real_parts_add(&all, inherited->ct[i]);
	real_mark_members(arg, expr, &all);
	free(all.ct);
}

/*
 * The second pass, over the references: a constraint on a reference to a
 * constructed type does not reach the type's own member table, which all who
 * name the type share. Where it fixes the base of a REAL component, the type
 * gets another table (a "variant"), and the reference a descriptor with it.
 */

static void
real_parts_add_new(real_parts_t *p, const asn1p_constraint_t *ct) {
	size_t i;

	for(i = 0; i < p->n; i++)
		if(p->ct[i] == ct)
			return;
	real_parts_add(p, ct);
}

/* The name of a type, not of a class field */
static int
real_type_reference(const asn1p_expr_t *expr) {
	const asn1p_ref_t *ref = expr->reference;
	return expr->expr_type == A1TC_REFERENCE && ref && ref->comp_count
		&& ref->components[ref->comp_count - 1].name[0] != '&';
}

/*
 * The constructed type which the reference `expr` names, and the constraints
 * of the names on the way to it, the reference's own included.
 */
static asn1p_expr_t *
real_referred(arg_t *arg, asn1p_expr_t *expr, real_parts_t *chain) {
	int depth;

	for(depth = 0; depth < 32 && expr && real_type_reference(expr);
			depth++) {
		real_parts_t own = { 0, 0, 0 };
		asn1p_expr_t *next;
		size_t i;

		real_parts_of(arg, expr, &own);
		for(i = 0; i < own.n; i++)
			real_parts_add_new(chain, own.ct[i]);
		free(own.ct);
		next = WITH_MODULE_NAMESPACE(expr->module, expr_ns,
			asn1f_lookup_symbol_ex(arg->asn, expr_ns, expr,
				expr->reference));
		/* an instance of a parameterized type */
		if(next && next->lhs_params && next->spec_index == -1)
			next = WITH_MODULE_NAMESPACE(expr->module, expr_ns,
				asn1f_find_terminal_type_ex(arg->asn, expr_ns,
					expr));
		expr = next;
	}
	if(!expr || !(expr->expr_type & ASN_CONSTR_MASK))
		return 0;
	return expr;
}

/* How the base of a REAL component is told to the codecs */
static void
real_component_form(arg_t *arg, asn1p_expr_t *m, asn1p_constraint_t *outer,
		int *desc, int *jer10) {
	asn1p_constraint_t *saved = m->outer_real_constraints;

	if(outer) m->outer_real_constraints = outer;
	*desc = asn1c_inline_real_base(arg, m)
		? (asn1c_real_base10(arg, m) ? 10
		   : real_mixed(arg, m) ? 10 + real_mixed(arg, m) : 2) : 0;
	*jer10 = jer_real_base_flag(arg, m) == 1;
	m->outer_real_constraints = saved;
}

static int real_variant_of(arg_t *arg, asn1p_expr_t *type,
		const real_parts_t *inherited, int depth);

/* The class field's type of a member or element CL.&f, or NULL */
static asn1p_expr_t *
real_class_field(arg_t *arg, asn1p_expr_t *m) {
	asn1p_ref_t *ref = m->reference;
	asn1p_expr_t *fe;

	if(m->expr_type != A1TC_REFERENCE || !ref || !ref->comp_count
	   || ref->components[ref->comp_count - 1].name[0] != '&')
		return 0;
	fe = WITH_MODULE_NAMESPACE(m->module, expr_ns,
		asn1f_class_access_ex(arg->asn, m->module, expr_ns, m,
				      m->rhs_pspecs, ref));
	return asn1c_inline_field_type(arg, fe);
}

/*
 * The constructed type which a member names, by itself or through the type of
 * its class field (X.681 14.3), with the constraints on the way, the member's
 * own included.
 */
static asn1p_expr_t *
real_member_referred(arg_t *arg, asn1p_expr_t *m, real_parts_t *chain) {
	asn1p_expr_t *fe = real_class_field(arg, m);

	if(!fe)
		return real_referred(arg, m, chain);
	if(fe->meta_type != AMT_TYPEREF || !real_type_reference(fe))
		return 0;
	real_parts_of(arg, m, chain);
	return real_referred(arg, fe, chain);
}

/* The overrides of the members of `holder` under the constraints `all` */
static void
real_variant_members(arg_t *arg, asn1p_expr_t *holder, const real_parts_t *all,
		real_table_t *table, int depth) {
	asn1p_expr_t *m;

	TQ_FOR(m, &(holder->members), next) {
		real_parts_t part = { 0, 0, 0 };
		real_pool_t pool = { 0, 0, 0 };
		real_override_t o = { m, 0, 0, 0 };
		real_comp_t comp = { 0, 0, 0 };
		int list = holder->expr_type == ASN_CONSTR_SEQUENCE_OF
			|| holder->expr_type == ASN_CONSTR_SET_OF;

		if(m->expr_type == A1TC_EXTENSIBLE)
			continue;
		if(asn1f_is_ext_group(m)) {
			o.child = real_variant_of(arg, m, all, depth + 1);
		} else {
			if(!list) {
				if(!m->Identifier)
					continue;
				comp.name = m->Identifier;
				comp.choice =
					holder->expr_type == ASN_CONSTR_CHOICE;
				comp.omissible = comp.choice
					|| (m->marker.flags & EM_DEFAULT)
						== EM_OPTIONAL;
			}
			real_parts_project(all, &comp, &part, &pool);
			if(!part.n) {
				;
			} else if(expr_get_type(arg, m) == ASN_BASIC_REAL) {
				asn1p_constraint_t *ct =
					real_component_constraint(arg, m, &part);
				int desc, jer10, desc0, jer100;
				if(ct) {
					real_component_form(arg, m, 0,
						&desc0, &jer100);
					real_component_form(arg, m, ct,
						&desc, &jer10);
					if((desc && desc != desc0)
					   || jer10 != jer100)
						o.outer = ct;
					else
						asn1p_constraint_free(ct);
				}
			} else if(m->expr_type & ASN_CONSTR_MASK) {
				o.child = real_variant_of(arg, m, &part,
					depth + 1);
			} else if(real_type_reference(m)
				  || real_class_field(arg, m)) {
				real_parts_t chain = { 0, 0, 0 };
				asn1p_expr_t *type =
					real_member_referred(arg, m, &chain);
				if(type) {
					/* what the member has by itself */
					int base = real_variant_of(arg, type,
						&chain, depth + 1);
					size_t i;
					for(i = 0; i < part.n; i++)
						real_parts_add_new(&chain,
							part.ct[i]);
					o.child = real_variant_of(arg, type,
						&chain, depth + 1);
					if(o.child == base)
						o.child = 0;
				}
				free(chain.ct);
			}
		}
		free(part.ct);
		/* (the pool's constraints are referred to by the overrides) */
		free(pool.ct);
		if(o.outer || o.child) {
			table->ovr = realloc(table->ovr,
				(table->n + 1) * sizeof(*table->ovr));
			if(!table->ovr) abort();
			table->ovr[table->n++] = o;
		}
	}
}

static int
real_same_table(arg_t *arg, const real_table_t *a, const real_table_t *b) {
	size_t i;

	if(a->n != b->n)
		return 0;
	for(i = 0; i < a->n; i++) {
		const real_override_t *x = &a->ovr[i], *y = &b->ovr[i];
		int xd, xj, yd, yj;
		if(x->member != y->member || x->child != y->child
		   || !x->outer != !y->outer)
			return 0;
		if(!x->outer)
			continue;
		real_component_form(arg, x->member, x->outer, &xd, &xj);
		real_component_form(arg, y->member, y->outer, &yd, &yj);
		if(xd != yd || xj != yj)
			return 0;
	}
	return 1;
}

/*
 * The variants found so far, by the type and the constraints on it: the
 * references of a type that refers to itself ask for the same ones again and
 * again. The constraints live as long as the compiler, so they are compared by
 * address. A question which is being answered has the answer 0.
 */
static struct real_memo {
	const asn1p_expr_t *type;
	const asn1p_constraint_t **ct;
	size_t n;
	int variant;
} *real_memo;
static size_t real_memo_count, real_memo_size;

static int
real_memo_find(const asn1p_expr_t *type, const real_parts_t *all) {
	size_t m, i, j;

	for(m = 0; m < real_memo_count; m++) {
		if(real_memo[m].type != type || real_memo[m].n != all->n)
			continue;
		for(i = 0; i < all->n; i++) {
			for(j = 0; j < all->n; j++)
				if(real_memo[m].ct[j] == all->ct[i])
					break;
			if(j == all->n)
				break;
		}
		if(i == all->n)
			return (int)m;
	}
	return -1;
}

/*
 * The variant of the member table of `type` under the constraints of the names
 * and holders that refer to it, 0 if its own table says the same.
 */
static int
real_variant_of(arg_t *arg, asn1p_expr_t *type, const real_parts_t *inherited,
		int depth) {
	static int desc_index = 900000;
	real_parts_t all = { 0, 0, 0 };
	real_table_t table = { 0, 0 };
	real_tables_t *tables;
	asn1_namespace_t *saved_ns;
	size_t i, slot;
	int k;

	/* A type which refers to itself ends here. */
	if(!inherited->n || depth > 16
	   || !(type->expr_type & ASN_CONSTR_MASK)
	   || (type->lhs_params && type->spec_index == -1))
		return 0;
	real_parts_of(arg, type, &all);
	for(i = 0; i < inherited->n; i++)
		real_parts_add_new(&all, inherited->ct[i]);

	k = real_memo_find(type, &all);
	if(k >= 0) {
		free(all.ct);
		return real_memo[k].variant;
	}
	if(real_memo_count == real_memo_size) {
		real_memo_size = real_memo_size ? 2 * real_memo_size : 64;
		real_memo = realloc(real_memo,
			real_memo_size * sizeof(*real_memo));
		if(!real_memo) abort();
	}
	slot = real_memo_count++;
	real_memo[slot].type = type;
	real_memo[slot].ct = all.ct;	/* kept */
	real_memo[slot].n = all.n;
	real_memo[slot].variant = 0;

	saved_ns = arg->ns;
	arg->ns = asn1_namespace_new_from_module(type->module, 0);
	asn1p_expr_t *saved_spec = real_spec_top;
	if(type->lhs_params && type->spec_index >= 0)
		real_spec_top = type;
	real_variant_members(arg, type, &all, &table, depth);
	real_spec_top = saved_spec;

	k = 0;
	if(table.n) {
		if(!type->real_variants) {
			type->real_variants = calloc(1, sizeof(real_tables_t));
			if(!type->real_variants) abort();
		}
		tables = type->real_variants;
		for(k = 0; k < tables->count; k++)
			if(real_same_table(arg, &tables->table[k], &table))
				break;
		if(k < tables->count) {
			free(table.ovr);
		} else {
			for(i = 0; i < table.n; i++)
				table.ovr[i].desc_index = ++desc_index;
			tables->table = realloc(tables->table,
				(tables->count + 1) * sizeof(*tables->table));
			if(!tables->table) abort();
			tables->table[tables->count++] = table;
		}
		k++;
	}
	asn1_namespace_free(arg->ns);
	arg->ns = saved_ns;
	real_memo[slot].variant = k;
	return k;
}

/* The references written in the type `expr`, constraints `in` of holders */
static void
real_variant_uses(arg_t *arg, asn1p_expr_t *expr, const real_parts_t *in,
		int member) {
	if(real_type_reference(expr)) {
		real_parts_t chain = { 0, 0, 0 };
		asn1p_expr_t *type;
		size_t i;

		/* a member with no constraint of its own or of a holder has
		 * the descriptor of the type it names */
		if(member && !expr->constraints && !in->n)
			return;
		type = real_referred(arg, expr, &chain);
		for(i = 0; type && i < in->n; i++)
			real_parts_add_new(&chain, in->ct[i]);
		if(type)
			expr->real_variant = real_variant_of(arg, type,
				&chain, 0);
		free(chain.ct);
	} else if(real_class_field(arg, expr)) {
		asn1p_expr_t *fe = real_class_field(arg, expr);
		real_parts_t own = { 0, 0, 0 };
		size_t i;

		real_parts_of(arg, expr, &own);
		for(i = 0; i < in->n; i++)
			real_parts_add_new(&own, in->ct[i]);
		if(fe->meta_type == AMT_TYPEREF && real_type_reference(fe)) {
			real_parts_t chain = { 0, 0, 0 };
			asn1p_expr_t *type = real_referred(arg, fe, &chain);
			for(i = 0; type && i < own.n; i++)
				real_parts_add_new(&chain, own.ct[i]);
			if(type)
				expr->real_variant = real_variant_of(arg, type,
					&chain, 0);
			free(chain.ct);
		} else if(fe->meta_type == AMT_TYPE
			  && (fe->expr_type & ASN_CONSTR_MASK)) {
			/* the member is a copy of the field's type: make the
			 * tables which the copy will need */
			asn1p_expr_t *copy = asn1p_expr_clone(fe, 0);
			if(!copy) abort();
			if(in->n) {
				real_parts_t *keep = calloc(1, sizeof(*keep));
				if(!keep) abort();
				for(i = 0; i < in->n; i++)
					real_parts_add(keep, in->ct[i]);
				expr->real_field_parts = keep;
			}
			real_mark_copy(arg, copy, expr);
		}
		free(own.ct);
	} else if(expr->expr_type & ASN_CONSTR_MASK) {
		real_parts_t all = { 0, 0, 0 };
		asn1p_expr_t *m;
		size_t i;
		int list = expr->expr_type == ASN_CONSTR_SEQUENCE_OF
			|| expr->expr_type == ASN_CONSTR_SET_OF;

		real_parts_of(arg, expr, &all);
		for(i = 0; i < in->n; i++)
			real_parts_add_new(&all, in->ct[i]);
		TQ_FOR(m, &(expr->members), next) {
			real_parts_t part = { 0, 0, 0 };
			real_pool_t pool = { 0, 0, 0 };
			real_comp_t comp = { 0, 0, 0 };

			if(m->expr_type == A1TC_EXTENSIBLE)
				continue;
			if(asn1f_is_ext_group(m)) {
				real_variant_uses(arg, m, &all, 1);
				continue;
			}
			if(!list) {
				comp.name = m->Identifier;
				comp.choice =
					expr->expr_type == ASN_CONSTR_CHOICE;
				comp.omissible = comp.choice
					|| (m->marker.flags & EM_DEFAULT)
						== EM_OPTIONAL;
			}
			if(list || comp.name)
				real_parts_project(&all, &comp, &part, &pool);
			real_variant_uses(arg, m, &part, 1);
			free(part.ct);
			free(pool.ct);
		}
		free(all.ct);
	}
}

/*
 * The copy of a type which is compiled: of a class field's type for a member
 * CL.&f, of the type written in an object for an open type. Constraints of the
 * member (`user`) and of the copy itself give REAL components their marks and
 * references their tables. The same is done on a throw-away copy before any
 * file is written, so that the tables exist in the files of the types named.
 */
static void
real_mark_copy(arg_t *arg, asn1p_expr_t *copy, const asn1p_expr_t *user) {
	real_parts_t in = { 0, 0, 0 };
	size_t memo_count = real_memo_count;
	size_t expanded_count = real_expanded_count;
	asn1p_expr_t *saved_spec = real_spec_top;

	if(user) {
		const real_parts_t *keep = user->real_field_parts;
		size_t i;
		real_parts_of(arg, (asn1p_expr_t *)(uintptr_t)user, &in);
		for(i = 0; keep && i < keep->n; i++)
			real_parts_add_new(&in, keep->ct[i]);
	}
	real_mark_type(arg, copy, &in);
	real_variant_uses(arg, copy, &in, 0);
	free(in.ct);
	/* (the copy goes away: forget what was found by its addresses) */
	real_memo_count = memo_count;
	real_expanded_count = expanded_count;
	real_spec_top = saved_spec;
}

/* The types written in the objects of the object sets (X.680 51.8) */
static void
real_mark_objects(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_expr_t *m;
	size_t r, c;

	for(r = 0; expr->ioc_table && r < expr->ioc_table->rows; r++) {
		asn1p_ioc_row_t *row = expr->ioc_table->row[r];
		for(c = 0; c < row->columns; c++) {
			asn1p_expr_t *v = row->column[c].value;
			asn1p_expr_t *copy;
			if(!v || (v->meta_type != AMT_TYPE
				  && v->meta_type != AMT_TYPEREF))
				continue;
			if(!(v->expr_type & ASN_CONSTR_MASK)
			   && !(v->expr_type == A1TC_REFERENCE))
				continue;
			copy = asn1p_expr_clone_with_actuals(v, 0);
			if(!copy) abort();
			real_mark_copy(arg, copy, 0);
		}
	}
	TQ_FOR(m, &(expr->members), next)
		real_mark_objects(arg, m);
}

/*
 * One type assignment, or the instances of a parameterized one: the marks of
 * its components (pass 0), then the variants its references need (pass 1).
 */
void
asn1c_mark_outer_real_base(arg_t *arg, asn1p_expr_t *expr, int pass) {
	int i;

	if(expr->meta_type != AMT_TYPE && expr->meta_type != AMT_TYPEREF) {
		if(pass == 1 && !expr->lhs_params)
			real_mark_objects(arg, expr);
		return;
	}
	if(expr->lhs_params && expr->spec_index == -1) {
		for(i = 0; i < expr->specializations.pspecs_count; i++)
			asn1c_mark_outer_real_base(arg,
				expr->specializations.pspec[i].my_clone, pass);
		return;
	}
	real_spec_top = expr->lhs_params && expr->spec_index >= 0 ? expr : 0;
	if(pass == 0) {
		real_mark_type(arg, expr, 0);
	} else {
		real_parts_t none = { 0, 0, 0 };
		real_variant_uses(arg, expr, &none, 0);
		real_mark_objects(arg, expr);
	}
	real_spec_top = 0;
}

/* The entries of another member table, in the order (expr->members) has */
static int
emit_real_table_body(arg_t *arg, asn1p_expr_t *expr, const real_table_t *t,
		asn1c_ioc_table_and_objset_t *ioc, int list) {
	asn1p_expr_t *m;
	size_t i;
	int failed = 0;

	mark_optional_additions(arg->expr);
	INDENT(+1);
	member_table_again = 1;
	real_table_emitting = 1;
	TQ_FOR(m, &(expr->members), next) {
		const real_override_t *o = 0;
		asn1c_ioc_table_and_objset_t mtao;
		asn1p_expr_t saved;
		char *name = 0;

		if(m->expr_type == A1TC_EXTENSIBLE)
			continue;
		for(i = 0; i < t->n; i++)
			if(t->ovr[i].member == m)
				o = &t->ovr[i];
		saved = *m;
		if(o) {
			if(o->outer) {
				m->outer_real_constraints = o->outer;
				m->real_desc_index = o->desc_index;
			}
			m->real_variant = o->child;
			if(!(m->expr_type & ASN_CONSTR_MASK))
				m->real_desc_index = o->desc_index;
		}
		if(list) {
			m->_anonymous_type = 1;
			if(!m->Identifier)
				m->Identifier = name = strdup("Member");
			arg->embed++;
		}
		mtao = ioc ? *ioc : member_own_table(arg, m);
		if(!failed && emit_member_table(arg, m,
				mtao.ioct ? &mtao : NULL) < 0)
			failed = 1;
		if(list) arg->embed--;
		m->outer_real_constraints = saved.outer_real_constraints;
		m->real_variant = saved.real_variant;
		m->real_desc_index = saved.real_desc_index;
		m->_anonymous_type = saved._anonymous_type;
		m->Identifier = saved.Identifier;
		free(name);
	}
	member_table_again = 0;
	real_table_emitting = 0;
	INDENT(-1);
	OUT("};\n");
	return failed ? -1 : 0;
}

/* The other member tables of the type `expr`, after its own */
static int
emit_real_tables(arg_t *arg, asn1p_expr_t *expr) {
	real_tables_t *tables = expr->real_variants;
	asn1c_ioc_table_and_objset_t *ioc = real_tables_ioc;
	int list = expr->expr_type == ASN_CONSTR_SEQUENCE_OF
		|| expr->expr_type == ASN_CONSTR_SET_OF;
	int saved_target = arg->target->target;
	int k;

	for(k = 0; k < tables->count; k++) {
		const real_table_t *t = &tables->table[k];
		asn1p_expr_t *m;
		size_t i;
		int failed = 0;
		int saved_tail = sequence_with_tail_roots;

		/* the second descriptors of the members */
		sequence_with_tail_roots = 0;
		for(i = 0; i < t->n && !failed; i++) {
			const real_override_t *o = &t->ovr[i];
			asn1p_expr_t saved;
			char *name = 0;

			m = o->member;
			saved = *m;
			if(o->outer) m->outer_real_constraints = o->outer;
			m->real_variant = o->child;
			m->_type_unique_index = o->desc_index;
			m->_anonymous_type = list;
			if(list && !m->Identifier)
				m->Identifier = name = strdup("Member");
			arg->embed++;
			if(!(m->expr_type & ASN_CONSTR_MASK)
			   && (real_class_field(arg, m)
				? class_field_own_type(arg, m) != NULL
				: asn1c_type_has_inline_desc(arg, m))) {
				arg_t tmp = *arg;
				tmp.expr = m;
				m->marker.flags &= ~EM_INDIRECT;
				/* its C declaration is written already */
				REDIR(OT_IGNORE);
				if(real_class_field(arg, m))
					real_desc_copy = o->desc_index;
				failed = real_desc_copy
					? asn1c_lang_C_type_REFERENCE(&tmp)
					: asn1c_lang_C_type_SIMPLE_TYPE(&tmp);
				real_desc_copy = 0;
				REDIR(saved_target);
				m->marker.flags = saved.marker.flags;
			}
			if(!failed && o->outer
			   && jer_real_base_flag(arg, m)) {
				m->real_desc_index = 0;
				failed = emit_member_JER_constraints(arg, m,
					"memb");
			}
			arg->embed--;
			m->outer_real_constraints = saved.outer_real_constraints;
			m->real_variant = saved.real_variant;
			m->_type_unique_index = saved._type_unique_index;
			m->_anonymous_type = saved._anonymous_type;
			m->Identifier = saved.Identifier;
			free(name);
		}
		sequence_with_tail_roots = saved_tail;
		if(failed) return -1;

		/* other files name those of a type which has a name */
		if(arg->embed) OUT("static ");
		OUT("asn_TYPE_member_t asn_MBR_%s_%d_v%d[] = {\n",
			c_name(arg).part_name, expr->_type_unique_index, k + 1);
		if(emit_real_table_body(arg, expr, t, ioc, list))
			return -1;
		/*
		 * Root components after the second extension marker: BER, DER
		 * and XER use the textual table, which is another one too.
		 */
		asn1p_expr_t **orig = 0;
		int ocount = 0;
		int tail = seq_textual_members(expr, &orig, &ocount);
		if(tail < 0) return -1;
		if(tail) {
			OUT("static asn_TYPE_member_t asn_MBR_%s_view_%d_v%d[] = {\n",
				c_name(arg).part_name, expr->_type_unique_index,
				k + 1);
			failed = emit_real_table_body(arg, expr, t, ioc, list);
			seq_restore_members(expr, orig, ocount);
			if(failed) return -1;
			if(arg->embed) OUT("static ");
			OUT("asn_SEQUENCE_tail_specifics_t asn_SPC_%s_specs_%d_v%d = {\n",
				MKID(expr), expr->_type_unique_index, k + 1);
			INDENT(+1);
			OUT("{\n");
			INDENT(+1);
			OUT("sizeof(%s),\n", c_name(arg).full_name);
			OUT("offsetof(%s, _asn_ctx),\n", c_name(arg).full_name);
			emit_tag2member_reference(arg, expr,
				real_tail_spec.tag2el_count);
			if(real_tail_spec.roms_count + real_tail_spec.aoms_count) {
				OUT("asn_MAP_%s_oms_%d,\t/* Optional members */\n",
					MKID(expr), expr->_type_unique_index);
				OUT("%d, %d,\t/* Root/Additions */\n",
					real_tail_spec.roms_count,
					real_tail_spec.aoms_count);
			} else {
				OUT("0, 0, 0,\t/* Optional elements (not needed) */\n");
			}
			OUT("%d,\t/* First extension addition */\n",
				real_tail_spec.first_extension);
			INDENT(-1);
			OUT("},\n");
			OUT("asn_MBR_%s_view_%d_v%d,\t/* Members in the textual order */\n",
				c_name(arg).part_name, expr->_type_unique_index,
				k + 1);
			OUT("&asn_SPC_%s_view_%d,\n", MKID(expr),
				expr->_type_unique_index);
			OUT("0\t/* Trailing root components: see the view */\n");
			INDENT(-1);
			OUT("};\n");
		}
	}
	return 0;
}

/*
 * Whether a type written in place (a member, an element, the type of an
 * object) gets a type descriptor of its own, not the descriptor of the type
 * it names: the one rule for the code that defines the descriptor and the
 * code that refers to it (the object set tables).
 */
int
asn1c_type_has_inline_desc(arg_t *arg, asn1p_expr_t *expr) {
	return (expr->expr_type & ASN_CONSTR_MASK)
	       /* its enumerator map lives in that descriptor */
	       || expr->expr_type == ASN_BASIC_ENUMERATED
	       || (expr->expr_type == ASN_BASIC_INTEGER
		   && asn1c_type_fits_long(arg, expr) == FL_FITS_UNSIGN)
	       || (expr->expr_type == ASN_BASIC_REAL
		   && asn1c_REAL_storage(arg, expr) == RL_FITS_FLOAT32)
	       /* its encoders need to know that the base is 10 (row 572) */
	       || asn1c_inline_real_base(arg, expr)
	       /* it names another member table of its type */
	       || (expr->expr_type == A1TC_REFERENCE && expr->real_variant)
	       || expr->tag.inner_count
	       /* its decoders need the size lower bound (row 545) */
	       || asn1c_inline_named_bits_padded(arg, expr)
	       /* EMBEDDED PDV, CHARACTER STRING with the predefined case */
	       || asn1c_inline_predefined(arg, expr);
}

/*
 * The fixed identification of an EMBEDDED PDV or CHARACTER STRING which is
 * predefined in PER and OER, 0 for any other type.
 */
static unsigned
predefined_identification(arg_t *arg, asn1p_expr_t *expr,
		asn1c_predefined_t *info) {
	if(expr == predefined_copy) expr = predefined_member;
	asn1p_expr_type_e etype =
		asn1c_predefined_identification(arg, expr, info);

	if(etype != ASN_BASIC_EMBEDDED_PDV
	   && etype != ASN_BASIC_CHARACTER_STRING)
		return 0;
	return info->identification;
}

/*
 * A component which is predefined by a constraint of its own has a descriptor
 * of its own: that of the type it names would encode the general case.
 */
static int
asn1c_inline_predefined(arg_t *arg, asn1p_expr_t *expr) {
	asn1c_predefined_t info;

	if(expr == predefined_copy) expr = predefined_member;
	return expr->constraints
		&& predefined_identification(arg, expr, &info) != 0;
}

/*
 * The contents octets of an OBJECT IDENTIFIER (X.690 8.19) as a C array, from
 * its arcs "1.2.3".
 */
static int
emit_oid_contents(arg_t *arg, const char *arcs, const char *name, int index,
		const char *which) {
	uint64_t value = 0, first = 0;
	unsigned n = 0;
	const char *p;

	OUT("static const uint8_t asn_OID_%s_%d_%s[] = {", name, index, which);
	for(p = arcs; ; p++) {
		if(*p >= '0' && *p <= '9') {
			value = value * 10 + (*p - '0');
			continue;
		}
		if(n == 0) {
			first = value;
		} else {
			int shift = 63;
			if(n == 1) value += first * 40;
			while(shift && !(value >> shift)) shift -= 7;
			for(; shift >= 0; shift -= 7)
				OUT(" 0x%02x,", (unsigned)(((value >> shift) & 0x7f)
					| (shift ? 0x80 : 0)));
		}
		n++;
		value = 0;
		if(!*p) break;
	}
	OUT(" };\n");
	return 0;
}

/* The specifics of a predefined type, with the identification it fixes */
static void
emit_predefined_specifics(arg_t *arg, const asn1c_predefined_t *info,
		const char *skel, const char *name, int index) {
	GEN_INCLUDE_STD("PDV_predefined");
	if(info->identification == 1) {
		emit_oid_contents(arg, info->abstract, name, index, "abstract");
		emit_oid_contents(arg, info->transfer, name, index, "transfer");
	}
	OUT("static asn_PDV_predefined_specifics_t asn_SPC_%s_predefined_%d = {\n",
		name, index);
	INDENT(+1);
	OUT("%s_SPECIFICS,\n", skel);
	if(info->identification == 1) {
		OUT("ASN_PDV_PREDEFINED_SYNTAXES,\n");
		OUT("asn_OID_%s_%d_abstract,\n", name, index);
		OUT("sizeof(asn_OID_%s_%d_abstract),\n", name, index);
		OUT("asn_OID_%s_%d_transfer,\n", name, index);
		OUT("sizeof(asn_OID_%s_%d_transfer)\n", name, index);
	} else {
		OUT("ASN_PDV_PREDEFINED_FIXED,\n");
		OUT("0, 0, 0, 0\n");
	}
	INDENT(-1);
	OUT("};\n");
}

/*
 * A native REAL of base 10 values whose base 10 boxes are joined with zero or
 * special values (REAL (0 | WITH COMPONENTS { ..., base (10) }), MyReal of
 * X.697 A.4, which writes a JSON number): kept a number, as before.
 */
static int
jer_native_base10_boxes(const asn1p_expr_t *expr) {
	asn1cnst_real_set_t set;
	int b;

	asn1constraint_real_set(real_base_ct(expr), &set);
	if(set.universe || set.n_boxes <= 0 || !set.special)
		return 0;
	for(b = 0; b < set.n_boxes; b++)
		if(set.box[b].bases != ASN1CNST_REAL_BASE10)
			return 0;
	return 1;
}

static int
jer_real_base_flag(arg_t *arg, asn1p_expr_t *expr) {
	asn1cnst_real_set_t real_set;
	int b, only10 = 1;

	if(!real_base_ct(expr))
		return 0;
	if(expr_get_type(arg, expr) != ASN_BASIC_REAL)
		return 0;
	asn1constraint_real_set(real_base_ct(expr), &real_set);
	/* X.680 21.8: a type constrained to base 2 reads a realnumber as the
	 * base 2 value, which XER decoding of a REAL_t must know */
	if(real_base2_only(arg, expr, real_base_ct(expr), &real_set))
		return 2;
	if(real_set.universe || real_set.n_boxes <= 0)
		return 0;
	if(!(arg->flags & A1C_GEN_JER))
		return 0;
	for(b = 0; b < real_set.n_boxes; b++)
		if(real_set.box[b].bases != ASN1CNST_REAL_BASE10)
			only10 = 0;
	return only10;
}

/* Only serial constraints are visible here, never an inner component's. */
static int
jer_plain_contents(const asn1p_constraint_t *ct) {
	if(!ct) return 0;
	if(ct->type == ACT_CT_CTNG) return ct->value && !ct->encoding;
	if(ct->type == ACT_CA_SET) {
		for(unsigned int i = 0; i < ct->el_count; i++)
			if(jer_plain_contents(ct->elements[i])) return 1;
	}
	return 0;
}

static int
jer_has_contents(arg_t *arg, const asn1p_expr_t *expr) {
	return (arg->flags & A1C_GEN_JER)
	    && jer_plain_contents(expr->combined_constraints);
}

static int
jer_has_type_override(arg_t *arg, const asn1p_expr_t *expr) {
    return (arg->flags & A1C_GEN_JER)
        && (expr->jer_base64_final || expr->jer_text_final
            || expr->jer_unwrapped_final || expr->jer_array_final
            || expr->jer_object_final);
}

static int
jer_has_member_override(arg_t *arg, const asn1p_expr_t *expr) {
    return jer_has_type_override(arg, expr)
        || ((arg->flags & A1C_GEN_JER) && expr->jer_name);
}

static void
emit_jer_string(arg_t *arg, const char *name) {
    const unsigned char *p = (const unsigned char *)name;
    OUT("\"");
    for(; *p; p++) {
        if(*p == '"' || *p == '\\' || *p == '?' || *p < 0x20 || *p >= 0x7f)
            OUT("\\%03o", *p);
        else
            OUT("%c", *p);
    }
    OUT("\"");
}

static int
emit_member_JER_constraints(arg_t *arg, asn1p_expr_t *expr, const char *pfx) {
	int save_target = arg->target->target;
	long long size = 0;
	int fixed = jer_fixed_bit_string_size(arg, expr, &size);
	int rflag = jer_real_base_flag(arg, expr);
	/* the encoders read it from the descriptor of the type only */
	int base10 = !strcmp(pfx, "type") && asn1c_real_base10(arg, expr);

	int base64 = (arg->flags & A1C_GEN_JER) && expr->jer_base64_final;
    int text = (arg->flags & A1C_GEN_JER) && expr->jer_text_final;
    int form = (arg->flags & A1C_GEN_JER)
            && (expr->jer_unwrapped_final || expr->jer_array_final
                || expr->jer_object_final);
    int alts = form && expr->jer_unwrapped_final == A1J_BASE64_ENABLE
            && expr->jer_alt_kinds;
    int containing = !fixed && jer_has_contents(arg, expr);
    const char *name = (arg->flags & A1C_GEN_JER) && !strcmp(pfx, "memb")
                     ? expr->jer_name : NULL;

	if(!fixed && !rflag && !base10 && !containing && !base64 && !name && !text
	   && !form)
		return 0;
	if(!fixed) size = -1;

	if(expr->_type_referenced) {
		REDIR(OT_FUNC_DECLS);
		OUT("extern asn_jer_constraints_t "
			"asn_JER_%s_%s_constr_%d;\n",
			pfx, MKID(expr), expr->_type_unique_index);
	}

	REDIR(OT_CTDEFS);

    if(text && expr->jer_text_names) {
        asn1p_expr_t *terminal = asn1f_find_terminal_type_ex(arg->asn, arg->ns, expr);
        asn1p_expr_t *member;
        size_t i = 0;
        if(!terminal) return -1;
        OUT("static const asn_jer_enum_text_t asn_JER_text_%s_%s_%d[] = {\n",
            pfx, MKID(expr), expr->_type_unique_index);
        INDENT(+1);
        TQ_FOR(member, &terminal->members, next) {
            if(member->expr_type == A1TC_EXTENSIBLE) continue;
            OUT("{ %s, ", asn1p_c_literal(member->value->value.v_integer));
            emit_jer_string(arg, expr->jer_text_names[i++]);
            OUT(" },\n");
        }
        OUT("{ 0, 0 }\n");
        INDENT(-1);
        OUT("};\n");
    }

    if(alts) {
        size_t i;
        OUT("static const unsigned int asn_JER_alts_%s_%s_%d[] = {",
            pfx, MKID(expr), expr->_type_unique_index);
        for(i = 0; i < expr->jer_alt_count; i++)
            OUT("%s0x%02xu", i ? ", " : "", expr->jer_alt_kinds[i]);
        OUT("%s};\n", expr->jer_alt_count ? "" : "0");
    }

	if(!(expr->_type_referenced)) OUT("static ");
	OUT("asn_jer_constraints_t "
		"asn_JER_%s_%s_constr_%d CC_NOTUSED = {\n",
		pfx, MKID(expr), expr->_type_unique_index);
	INDENT(+1);
	if(size < 0)
		OUT("-1,\t/* No fixed size */\n");
	else
		OUT("%lld,\t/* Fixed size in bits */\n", size);
    if(name) {
        emit_jer_string(arg, name);
        OUT(",\n");
    } else {
        OUT("0,\t/* No NAME override */\n");
    }
    if(base10) {
        OUT("%s,\t/* ASN_JER_REAL_ENCODE_BASE10, X.690 8.5.4%s */\n",
            (rflag == 1 || jer_native_base10_boxes(expr)) ? "0x81" : "0x80",
            rflag == 1 || jer_native_base10_boxes(expr)
                ? "; BASE10_ONLY" : "");
    } else if(rflag == 1) {
        OUT("1,\t/* ASN_JER_REAL_BASE10_ONLY, X.697 23.1.4 */\n");
    } else if(rflag == 2) {
        OUT("2,\t/* ASN_JER_REAL_BASE2_ONLY, X.680 21.8 */\n");
    } else if(base64 && expr->jer_base64_final == A1J_BASE64_ENABLE) {
        OUT("ASN_JER_BASE64,\n");
    } else if(containing) {
        OUT("ASN_JER_CONTAINING,\n");
    } else if(form && expr->jer_unwrapped_final == A1J_BASE64_ENABLE) {
        OUT("ASN_JER_UNWRAPPED,\t/* X.697 19, 31.2 */\n");
    } else if(form && expr->jer_array_final == A1J_BASE64_ENABLE) {
        OUT("ASN_JER_ARRAY,\t/* X.697 14, 27.2 */\n");
    } else if(form && expr->jer_object_final == A1J_BASE64_ENABLE) {
        OUT("ASN_JER_OBJECT,\t/* X.697 17, 30.3 */\n");
    } else {
        OUT("0,\t/* No flags */\n");
    }
    if(text && expr->jer_text_names) {
        OUT("asn_JER_text_%s_%s_%d,\n", pfx, MKID(expr), expr->_type_unique_index);
    } else {
        OUT("0,\n");
    }
    if(alts) {
        OUT("asn_JER_alts_%s_%s_%d\n", pfx, MKID(expr), expr->_type_unique_index);
    } else {
        OUT("0\n");
    }
	INDENT(-1);
	OUT("};\n");

	REDIR(save_target);

	return 0;
}

/*
 * GeneralizedTime and UTCTime are VisibleString-like (X.680 46.3, 47.3): PER
 * encodes them as VisibleString (X.691 30.5), 7 bits per character unaligned.
 * A type reference to them must carry the same per-type constraints that the
 * built-in descriptors do, otherwise OCTET STRING rules (8 bits) apply.
 */
static asn1p_expr_type_e
expr_get_PER_type(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_expr_type_e etype = expr_get_type(arg, expr);

	if(etype == ASN_BASIC_UTCTime || etype == ASN_BASIC_GeneralizedTime)
		return ASN_STRING_VisibleString;
	return etype;
}

static int
emit_member_PER_constraints(arg_t *arg, asn1p_expr_t *expr, const char *pfx) {
	int save_target = arg->target->target;
	asn1cnst_range_t *range;
	asn1p_expr_type_e etype;
	int from_run = 0; /* FROM() of consecutive characters */

	etype = expr_get_PER_type(arg, expr);

	if((arg->flags & A1C_GEN_PER)
	&& (expr->combined_constraints
		|| etype == ASN_BASIC_ENUMERATED
		|| etype == ASN_CONSTR_CHOICE
		|| (etype & ASN_STRING_KM_MASK)
        )
	) {
		/* Fall through */
	} else {
		return 0;
	}

	per_big_active = 0;
	if(etype == ASN_BASIC_INTEGER && expr->combined_constraints) {
		range = asn1constraint_compute_PER_range(expr->Identifier,
				etype, expr->combined_constraints,
				ACT_EL_RANGE, 0, 0, 0);
		if(range && !range->incompatible && !range->not_PER_visible
		   && range->left.type == ARE_VALUE
		   && PER_value_range_too_wide(range)) {
			per_big_active = 1;
			per_big_ub = range->right.type == ARE_VALUE
					? range->right.value : 0;
		}
		asn1constraint_range_free(range);
	}

	if(expr->_type_referenced) {
		REDIR(OT_FUNC_DECLS);

		OUT("extern asn_per_constraints_t "
			"asn_PER_%s_%s_constr_%d;\n",
			pfx, MKID(expr), expr->_type_unique_index);
	}

	REDIR(OT_CTDEFS);

	if(!(expr->_type_referenced)) OUT("static ");
	OUT("asn_per_constraints_t "
		"asn_PER_%s_%s_constr_%d CC_NOTUSED = {\n",
		pfx, MKID(expr), expr->_type_unique_index);

	INDENT(+1);

	/*
	 * ENUMERATED and CHOICE are special.
	 */
	if(etype == ASN_BASIC_ENUMERATED
	|| etype == ASN_CONSTR_CHOICE) {
		asn1cnst_range_t tmprng;
		asn1p_expr_t *v;
		int extensible = 0;
		int eidx = -1;

		expr = asn1f_find_terminal_type_ex(arg->asn, arg->ns, expr);
		assert(expr);

		TQ_FOR(v, &(expr->members), next) {
			if(v->expr_type == A1TC_EXTENSIBLE) {
				extensible++;
				break;
			}
			eidx++;
		}

		memset(&tmprng, 0, sizeof (tmprng));
		tmprng.extensible = extensible;
		if(eidx < 0) tmprng.empty_constraint = 1;
		tmprng.left.type = ARE_VALUE;
		tmprng.left.value = 0;
		tmprng.right.type = ARE_VALUE;
		tmprng.right.value = eidx < 0 ? 0 : eidx;
		if(emit_single_member_PER_constraint(arg, &tmprng, 0, 0))
			return -1;
	} else if(etype == ASN_BASIC_TIME) {
		/*
		 * X.691 32.1.2: the row that all the values of the visible
		 * settings share, or 0 for MIXED-ENCODING (32.11). The runtime
		 * reads the row from here (see asn_time_any_encode_per()).
		 */
		asn_time_rowsel_t sel;
		asn1c_time_rows(expr->combined_constraints, &sel);
		OUT("{ APC_UNCONSTRAINED,\t%u, %u, %lu, ASN_TIME_CT_MAGIC }"
			" /* TIME: row %u of X.691 Table 2, 0 for 32.11 */",
			(unsigned)sel.per_row,
			(unsigned)(sel.per_drow | (sel.per_trow << 8)),
			(unsigned long)sel.per_n, (unsigned)sel.per_row);
		OUT(",\n");
		OUT("{ APC_UNCONSTRAINED,\t-1, -1, 0, 0 } /* No PER visible constraints */");
		OUT(",\n");
		OUT("0, 0\t/* No PER value map */\n");
		INDENT(-1);
		OUT("};\n");
		REDIR(save_target);
		return 0;
	} else if(etype & ASN_STRING_KM_MASK) {
		range = asn1constraint_compute_PER_range(expr->Identifier, etype,
				expr->combined_constraints, ACT_CT_FROM,
				0, 0, 0);
		DEBUG("Emitting FROM constraint for %s", expr->Identifier);

		if((range->left.type == ARE_MIN && range->right.type == ARE_MAX)
		|| range->not_PER_visible) {
			if(range->el_count) {
				int i;
				for(i = 0; i < range->el_count; i++)
					asn1constraint_range_free(range->elements[i]);
				free(range->elements);
				range->elements = 0;
				range->el_count = 0;
			}
			switch(etype) {
			case ASN_STRING_BMPString:
				range->left.type = ARE_VALUE;
				range->left.value = 0;
				range->right.type = ARE_VALUE;
				range->right.value = 65535;
				range->not_PER_visible = 0;
				range->extensible = 0;
				break;
			case ASN_STRING_UniversalString:
				OUT("{ APC_CONSTRAINED,\t32, 32,"
					" 0, 2147483647 }"
					" /* special case 1 */\n");
				goto avoid;
			default: {
				/*
				 * X.691 10.3.11-10.3.12: an extensible permitted
				 * alphabet is not PER-visible; keep the
				 * unconstrained alphabet of the string type.
				 */
				asn1cnst_range_t *def =
					asn1constraint_default_alphabet(etype);
				if(def && !def->not_PER_visible) {
					if(emit_single_member_PER_constraint(
						arg, def, 1, 0))
						return -1;
					goto avoid;
				}
				break;
			}
			}
		}
		if(emit_single_member_PER_constraint(arg, range, 1, 0))
			return -1;
		/* a FROM of consecutive characters: no map, value - "lb" */
		from_run = range->left.type == ARE_VALUE && !range->el_count;
		avoid:
		asn1constraint_range_free(range);
	} else {
		range = asn1constraint_compute_PER_range(expr->Identifier, etype,
				expr->combined_constraints, ACT_EL_RANGE,
				0, 0, 0);
		if(emit_single_member_PER_constraint(arg, range, 0, 0))
			return -1;
		asn1constraint_range_free(range);
	}
	OUT(",\n");

	range = asn1constraint_compute_PER_range(expr->Identifier, etype,
			expr->combined_constraints, ACT_CT_SIZE, 0, 0, 0);
	if(emit_single_member_PER_constraint(arg, range, 0, "SIZE"))
		return -1;
	asn1constraint_range_free(range);
	OUT(",\n");

	if((etype & ASN_STRING_KM_MASK) && (expr->_mark & TM_PERFROMCT)) {
		int old_target = arg->target->target;
		REDIR(OT_CODE);
		out_chunk_t **maps_mark = asn1c_output_mark(arg);

		OUT("static int asn_PER_MAP_%s_%d_v2c(unsigned int value) {\n",
			MKID(expr), expr->_type_unique_index);
		if(expr->_mark & TM_PERFROMFN) {
			OUT("\treturn permitted_alphabet_v2c_%d(value);\n",
				asn1c_static_index(arg, expr, "v2c", 0));
		} else {
			OUT("\tif(value >= sizeof(permitted_alphabet_table_%d)/"
				"sizeof(permitted_alphabet_table_%d[0]))\n",
				asn1c_static_index(arg, expr, "table", 0),
				asn1c_static_index(arg, expr, "table", 0));
			OUT("\t\treturn -1;\n");
			OUT("\treturn permitted_alphabet_table_%d[value] - 1;\n",
				asn1c_static_index(arg, expr, "table", 0));
		}
		OUT("}\n");

		OUT("static int asn_PER_MAP_%s_%d_c2v(unsigned int code) {\n",
			MKID(expr), expr->_type_unique_index);
		if(expr->_mark & TM_PERFROMFN) {
			OUT("\treturn permitted_alphabet_c2v_%d(code);\n",
				asn1c_static_index(arg, expr, "v2c", 0));
		} else {
			OUT("\tif(code >= sizeof(permitted_alphabet_code2value_%d)/"
				"sizeof(permitted_alphabet_code2value_%d[0]))\n",
				asn1c_static_index(arg, expr, "code2value", 0),
				asn1c_static_index(arg, expr, "code2value", 0));
			OUT("\t\treturn -1;\n");
			OUT("\treturn permitted_alphabet_code2value_%d[code];\n",
				asn1c_static_index(arg, expr, "code2value", 0));
		}
		OUT("}\n");

		/* (the type and its component may share them) */
		asn1c_drop_repeated_output(arg, maps_mark);
		REDIR(old_target);

		OUT("asn_PER_MAP_%s_%d_v2c,\t/* Value to PER code map */\n",
			MKID(expr), expr->_type_unique_index);
		OUT("asn_PER_MAP_%s_%d_c2v\t/* PER code to value map */\n",
			MKID(expr), expr->_type_unique_index);
	} else if(etype == ASN_STRING_NumericString && !from_run) {
		/*
		 * No PER-visible FROM(): the alphabet is the whole
		 * NumericString one (space, '0'..'9'), 4 bits per character,
		 * sent as its index (X.691 #30.5.4), as in NumericString.c.
		 */
		int old_target = arg->target->target;
		REDIR(OT_CODE);

		OUT("static int asn_PER_MAP_%s_%d_v2c(unsigned int value) {\n",
			MKID(expr), expr->_type_unique_index);
		OUT("\tif(value == 0x20) return 0;\n");
		OUT("\tif(value >= 0x30 && value <= 0x39) return value - 0x2f;\n");
		OUT("\treturn -1;\n");
		OUT("}\n");

		OUT("static int asn_PER_MAP_%s_%d_c2v(unsigned int code) {\n",
			MKID(expr), expr->_type_unique_index);
		OUT("\tif(code == 0) return 0x20;\n");
		OUT("\tif(code <= 10) return code + 0x2f;\n");
		OUT("\treturn -1;\n");
		OUT("}\n");

		REDIR(old_target);

		OUT("asn_PER_MAP_%s_%d_v2c,\t/* NumericString value to PER code */\n",
			MKID(expr), expr->_type_unique_index);
		OUT("asn_PER_MAP_%s_%d_c2v\t/* PER code to NumericString value */\n",
			MKID(expr), expr->_type_unique_index);
	} else if(etype & ASN_STRING_KM_MASK) {
		DEBUG("No PER value map necessary for %s", MKID(expr));
		OUT("0, 0\t/* No PER character map necessary */\n");
	} else {
		OUT("0, 0\t/* No PER value map */\n");
	}

	INDENT(-1);

	OUT("};\n");

	REDIR(save_target);

	return 0;
}

static int
safe_string(const uint8_t *buf, int size) {
	const uint8_t *end = buf + size;
	for(; buf < end; buf++) {
		int ch = *buf;
		if((ch < 0x20 || ch > 0x7e) || ch == '"')
			return 0;
	}
	return 1;
}

/*
 * Character width of the DEFAULT value as stored in the C structure:
 * BMPString holds UCS-2 and UniversalString UCS-4, both big-endian; the other
 * known-multiplier strings hold one byte per character.
 */
int
default_string_width(asn1p_expr_type_e etype) {
	if(etype == ASN_STRING_BMPString) return 2;
	if(etype == ASN_STRING_UniversalString) return 4;
	return 1;
}

/*
 * Convert the quoted-string DEFAULT of a BMPString / UniversalString to
 * big-endian UCS-2 / UCS-4. The lexer copies the bytes of the quoted string
 * as they are in the specification file, so a non-ASCII character arrives as
 * its UTF-8 sequence (ATV_STRING buf/size, no escapes, no transcoding).
 * Returns a malloc'ed buffer (*outlen bytes), or NULL with *why set when the
 * literal is not valid UTF-8 or a character does not fit the type.
 */
uint8_t *
default_ucs_convert(asn1p_expr_type_e etype, const asn1p_value_t *v,
		    size_t *outlen, const char **why) {
	int width = default_string_width(etype);
	const uint8_t *b = v->value.string.buf;
	const uint8_t *e = b + v->value.string.size;
	uint8_t *out = malloc((size_t)v->value.string.size * width + 1);
	size_t n = 0;

	if(!out) { *why = "out of memory"; return NULL; }
	while(b < e) {
		uint32_t cp;
		int len, i;
		if(*b < 0x80) { cp = *b; len = 1; }
		else if(*b >= 0xc2 && *b <= 0xdf) { cp = *b & 0x1f; len = 2; }
		else if(*b >= 0xe0 && *b <= 0xef) { cp = *b & 0x0f; len = 3; }
		else if(*b >= 0xf0 && *b <= 0xf4) { cp = *b & 0x07; len = 4; }
		else { *why = "the quoted string is not valid UTF-8"; goto bad; }
		if(e - b < len) { *why = "the quoted string is not valid UTF-8"; goto bad; }
		for(i = 1; i < len; i++) {
			if((b[i] & 0xc0) != 0x80) {
				*why = "the quoted string is not valid UTF-8";
				goto bad;
			}
			cp = (cp << 6) | (b[i] & 0x3f);
		}
		if((len == 3 && cp < 0x800) || (len == 4 && cp < 0x10000)
		   || cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff)) {
			*why = "the quoted string is not valid UTF-8";
			goto bad;
		}
		if(width == 2 && cp > 0xffff) {
			*why = "a character above U+FFFF does not fit a BMPString";
			goto bad;
		}
		for(i = width - 1; i >= 0; i--)
			out[n++] = (cp >> (8 * i)) & 0xff;
		b += len;
	}
	*outlen = n;
	return out;
bad:
	free(out);
	return NULL;
}

static void
emit_default_string_value(arg_t *arg, asn1p_expr_type_e etype, asn1p_value_t *v) {

	OUT("static const uint8_t defv[] = ");
	assert(v->type == ATV_STRING);

	if(default_string_width(etype) > 1) {
		const char *why = "";
		size_t n = 0, i;
		uint8_t *u = default_ucs_convert(etype, v, &n, &why);
		/* Already validated by try_inline_default(). */
		assert(u);
		OUT("{ ");
		for(i = 0; i < n; i++)
			OUT("0x%02x, ", u[i]);
		OUT("0 };\n");
		free(u);
	} else if(safe_string(v->value.string.buf, v->value.string.size)) {
		OUT("\"%s\";\n", v->value.string.buf);
	} else {
		uint8_t *b = v->value.string.buf;
		uint8_t *e = v->value.string.size + b;
		OUT("{ ");
		for(;b < e; b++)
			OUT("0x%02x, ", *b);
		OUT("0 };\n");
	}
}

/*
 * Build the suffix used in generated DEFAULT callback names. A negative value
 * would put '-' into a C identifier, so it is replaced with 'm' (-1 -> m1).
 * Every place that emits asn_DFL_<idx>_{cmp,set}_<suffix> must use this.
 */
static const char *
default_name_suffix(asn1c_integer_t v) {
	static char buf[128];
	const char *s = asn1p_itoa(v);
	if(!s) s = "0";
	snprintf(buf, sizeof(buf), "%s", s);
	if(buf[0] == '-') buf[0] = 'm';
	return buf;
}

/*
 * C literal for a DEFAULT integer. The most negative 64-bit value cannot be
 * written as a plain decimal literal in C (the magnitude overflows long).
 */
static const char *
default_c_literal(asn1c_integer_t v) {
	static char buf[128];
	const char *s = asn1p_c_literal(v);
	snprintf(buf, sizeof(buf), "%s", s ? s : "0");
	return buf;
}

/*
 * DEFAULT for OCTET STRING / BIT STRING given as a hstring or bstring
 * (ATV_BITVECTOR). Returns 1 if callbacks are (to be) generated, 0 if not.
 *  - OCTET STRING: the last octet is filled with 0 bits (X.680 23.6, 23.8).
 *  - BIT STRING: only without named bits (those use ATV_UNPARSED etc).
 */
static int
try_inline_blob_default(arg_t *arg, asn1p_expr_t *expr, asn1p_expr_type_e etype, int out) {
	int save_target = arg->target->target;
	asn1p_value_t *dv = expr->marker.default_value;
	int is_bit = (etype == ASN_BASIC_BIT_STRING);
	int bits, nbytes, unused, i;

	/* The caller has already checked asn1c_default_callbacks_supported(). */
	bits = dv->value.binary_vector.size_in_bits;
	nbytes = (bits + 7) / 8;
	unused = (8 - bits % 8) % 8;

	if(!out) {
		const char *pv = asn1f_printable_value(dv);
		if(C99_MODE) OUT(".default_value_cmp = ");
		OUT("&asn_DFL_%d_cmp,\t/* Compare DEFAULT %s */\n",
			asn1c_static_index(arg, expr, "DFL", 0), pv);
		if(C99_MODE) OUT(".default_value_set = ");
		OUT("&asn_DFL_%d_set,\t/* Set DEFAULT %s */\n",
			asn1c_static_index(arg, expr, "DFL", 0), pv);
		return 1;
	}
	REDIR(OT_STAT_DEFS);

#define	EMIT_DEFV()	do {						\
		OUT("static const uint8_t defv[] = { ");		\
		for(i = 0; i < nbytes; i++) {				\
			unsigned v = dv->value.binary_vector.bits[i];	\
			if(i == nbytes - 1)				\
				v &= (0xff << unused) & 0xff;		\
			OUT("0x%02x, ", v);				\
		}							\
		OUT("0 };\n");						\
		OUT("const size_t defsz = %d;\n", nbytes);		\
	} while(0)

	OUT("static int asn_DFL_%d_cmp(const void *sptr) {\n",
		asn1c_static_index(arg, expr, "DFL", 0));
	INDENT(+1);
	EMIT_DEFV();
	OUT("const %s *st = sptr;\n", asn1c_type_name(arg, expr, TNF_CTYPE));
	OUT("\n");
	OUT("if(!st) {\n");
	OUT("\treturn -1; /* No value is not a default value */\n");
	OUT("}\n");
	OUT("\n");
	OUT("if(st->size != defsz)\n");
	OUT("\treturn 1;\n");
	if(is_bit) {
		OUT("if(st->bits_unused != %d)\n", unused);
		OUT("\treturn 1;\n");
	}
	if(nbytes == 0) {
		OUT("return 0;\n");
	} else {
		OUT("if(!st->buf)\n");
		OUT("\treturn 1;\n");
		if(is_bit) {
			/* Unused bits are masked as the BIT STRING codec does */
			OUT("if(memcmp(st->buf, defv, defsz - 1) != 0)\n");
			OUT("\treturn 1;\n");
			OUT("return ((st->buf[defsz - 1] & 0x%02x) != defv[defsz - 1]);\n",
				(0xff << unused) & 0xff);
		} else {
			OUT("return (memcmp(st->buf, defv, defsz) != 0);\n");
		}
	}
	INDENT(-1);
	OUT("}\n");

	OUT("static int asn_DFL_%d_set(void **sptr) {\n",
		asn1c_static_index(arg, expr, "DFL", 0));
	INDENT(+1);
	EMIT_DEFV();
	OUT("%s *st = *sptr;\n", asn1c_type_name(arg, expr, TNF_CTYPE));
	OUT("uint8_t *nstr = MALLOC(defsz + 1);\n");
	OUT("\n");
	OUT("if(!nstr) return -1;\n");
	OUT("memcpy(nstr, defv, defsz);\n");
	OUT("nstr[defsz] = 0;\n");
	OUT("\n");
	OUT("if(st) {\n");
	OUT("\tFREEMEM(st->buf);\n");
	OUT("} else {\n");
	OUT("\tst = asn__struct_new(sptr, sizeof(*st));\n");
	OUT("\tif(!st) { FREEMEM(nstr); return -1; }\n");
	OUT("}\n");
	OUT("st->buf = nstr;\n");
	OUT("st->size = defsz;\n");
	if(is_bit)
		OUT("st->bits_unused = %d;\n", unused);
	OUT("\n");
	OUT("return 0;\n");
	INDENT(-1);
	OUT("}\n");
#undef	EMIT_DEFV

	REDIR(save_target);
	return 1;
}

/*
 * The { mantissa M, base B, exponent E } value of a REAL (X.680 21.5, 21.6)
 * is kept as opaque ATV_UNPARSED text, with the braces. Reads M, B and E (the
 * three integers, in this order, as numbers): the mantissa is any integer
 * (X.680 21.5), returned as a malloc'ed text of its digits without leading
 * zeros and with a minus sign if it is negative (the caller frees it); *base
 * and *e are the base (2 or 10) and the exponent (up to 18 digits). The
 * mantissa is not 0 (zero is written 0 or -0, 21.6 NOTE).
 * Returns 1, or 0 with *why set.
 */
int
real_mantissa_form(const asn1p_value_t *dv, char **mant, int *base,
		long long *e, char **etxt, const char **why) {
	static const char *const names[3] = { "mantissa", "base", "exponent" };
	long long v[3];
	char *mtxt = NULL;
	const char *b = (const char *)dv->value.string.buf;
	const char *x = b + dv->value.string.size;
	int i;

	if(etxt) *etxt = NULL;
#define	SKIPWS	while(b < x && (*b == ' ' || *b == '\t' || *b == '\r' || *b == '\n')) b++
	SKIPWS;
	if(b == x || *b != '{') goto bad;
	b++;
	for(i = 0; i < 3; i++) {
		size_t l = strlen(names[i]);
		int neg = 0;
		unsigned long long u = 0;
		int nd = 0;
		int ehuge = 0;
		const char *ds;
		SKIPWS;
		if(i) {
			if(b == x || *b != ',') goto bad;
			b++;
			SKIPWS;
		}
		if((size_t)(x - b) < l || memcmp(b, names[i], l)) goto bad;
		b += l;
		if(b < x && ((*b >= 'a' && *b <= 'z') || (*b >= 'A' && *b <= 'Z')
		   || (*b >= '0' && *b <= '9') || *b == '-'))
			goto bad;
		SKIPWS;
		if(b < x && *b == '-') { neg = 1; b++; SKIPWS; }
		ds = b;
		if(i == 2 && etxt) {
			/* an exponent of more than 17 digits is kept as its text */
			const char *z = b, *s0;
			while(z < x && *z >= '0' && *z <= '9') z++;
			for(s0 = b; s0 + 1 < z && *s0 == '0'; s0++) ;
			if(z - s0 > 17) {
				char *t = malloc((size_t)(z - s0) + 2);
				if(!t) { *why = "out of memory"; free(mtxt); return 0; }
				sprintf(t, "%s%.*s", neg ? "-" : "", (int)(z - s0), s0);
				*etxt = t;
				nd = (int)(z - b);
				b = z;
				ehuge = 1;
			}
		}
		while(!ehuge && b < x && *b >= '0' && *b <= '9') {
			if(i && u > 100000000000000000ULL) {
				*why = "a number of the { mantissa, base, exponent } "
				       "value of a REAL is too large";
				free(mtxt);
				if(etxt) { free(*etxt); *etxt = NULL; }
				return 0;
			}
			if(!i) {
				/* the mantissa has any number of digits: kept as text */
				if(!mtxt) {
					mtxt = malloc((size_t)(x - ds) + 2);
					if(!mtxt) { *why = "out of memory"; return 0; }
				}
				if(nd || *b != '0') mtxt[nd++ + neg] = *b;
			} else {
				u = u * 10 + (unsigned)(*b - '0');
				nd++;
			}
			b++;
		}
		if(!i) {
			if(!mtxt || (ds == b)) goto bad;
			if(neg) mtxt[0] = '-';
			if(!nd) { mtxt[neg] = '0'; nd = 1; }
			mtxt[nd + neg] = '\0';
			v[0] = 1;	/* not zero is checked below */
			if(nd == 1 && mtxt[neg] == '0') v[0] = 0;
		} else {
			if(!nd) goto bad;
			v[i] = neg ? -(long long)u : (long long)u;
		}
	}
	SKIPWS;
	if(b == x || *b != '}') goto bad;
	b++;
	SKIPWS;
	if(b != x) goto bad;
#undef	SKIPWS
	if(v[1] != 2 && v[1] != 10) {
		*why = "the base of a REAL value { mantissa, base, exponent } "
		       "must be 2 or 10 (X.680 21.5)";
		free(mtxt);
		if(etxt) { free(*etxt); *etxt = NULL; }
		return 0;
	}
	if(v[0] == 0) {
		*why = "the mantissa of a REAL value { mantissa, base, exponent } "
		       "is not 0: plus and minus zero are written 0 and -0 "
		       "(X.680 21.3, 21.6)";
		free(mtxt);
		if(etxt) { free(*etxt); *etxt = NULL; }
		return 0;
	}
	*mant = mtxt;
	*base = (int)v[1];
	*e = v[2];
	return 1;
bad:
	free(mtxt);
	if(etxt) { free(*etxt); *etxt = NULL; }
	*why = "a REAL value in braces must be written "
	       "{ mantissa M, base B, exponent E } with numbers";
	return 0;
}

/*
 * A REAL value as the double it stands for: the decimal literal or integer,
 * PLUS-INFINITY, MINUS-INFINITY and NOT-A-NUMBER (the lexer turns them into
 * +inf / -inf / NaN), minus zero ("-0"), and { mantissa M, base B, exponent E }
 * (M x B^E, rounded to the nearest double when it has no exact one). Used for
 * DEFAULT and for the values of an object. Returns 1 and stores the value in
 * *out, or 0 with *why set. *base_out, if given, is 0 for the notations
 * that say no base, and 2 or 10 for the braces form (X.680 21.3 NOTE: the
 * abstract values of the two bases are distinct).
 */
int
default_real_value_ex(const asn1p_value_t *dv, double *out, int *base_out,
		char **m_out, long long *e_out, char **etxt_out, const char **why) {
	if(base_out) *base_out = 0;
	if(dv && dv->type == ATV_REAL) {
		*out = dv->value.v_double;
		/* a value of a type constrained to base 2, by its reference:
		 * the base 2 value M x 2^E (X.680 21.8) */
		if(dv->real_b2m && base_out && m_out && e_out
		   && asn1p_real2_exponent_i64(dv->real_b2e, e_out)) {
			*m_out = strdup(dv->real_b2m);
			*base_out = *m_out ? 2 : 0;
		}
		return 1;
	}
	if(dv && dv->type == ATV_INTEGER) {
		asn1c_integer_t i = dv->value.v_integer;
		/* Only integers a double holds exactly (|i| <= 2^53). */
		if(i > (asn1c_integer_t)9007199254740992LL
		   || i < -(asn1c_integer_t)9007199254740992LL) {
			*why = "an integer DEFAULT of a REAL type is not exactly "
			       "representable as a double";
			return 0;
		}
		*out = (double)i;
		return 1;
	}
	if(dv && dv->type == ATV_UNPARSED) {
		long long e;
		int base;
		char *m = NULL, *t, *et = NULL;
		if(etxt_out) *etxt_out = NULL;
		if(!real_mantissa_form(dv, &m, &base, &e, etxt_out ? &et : NULL, why))
			return 0;
		if(base == 2 && et) {
			/* the generated code holds an exponent of 2^61 at the most */
			if(!asn1p_real2_exponent_i64(et, &e)) {
				*why = "the exponent of the base 2 REAL value is beyond "
				       "2^61 (about 2.3E18), more than the generated code "
				       "holds";
				free(m);
				free(et);
				return 0;
			}
			free(et);
			et = NULL;
		}
		t = malloc(strlen(m) + (et ? strlen(et) : 0) + 32);
		if(!t) {
			*why = "out of memory";
			free(m);
			free(et);
			return 0;
		}
		if(base == 10) {
			/* any exponent: the digits are the value, the double is the nearest */
			if(et)
				snprintf(t, strlen(m) + strlen(et) + 32, "%sE%s", m, et);
			else
				snprintf(t, strlen(m) + 32, "%sE%lld", m, e);
			*out = strtod(t, NULL);
		} else {
			/* scaling by 2 is exact until it over- or underflows */
			double x = strtod(m, NULL);
			long long k = e;
			for(; k > 0 && x != 0.0 && x - x == 0.0; k--) x *= 2.0;
			for(; k < 0 && x != 0.0; k++) x /= 2.0;
			*out = x;
		}
		free(t);
		if(base_out) *base_out = base;
		if(m_out) *m_out = m;
		else free(m);
		if(e_out) *e_out = e;
		if(etxt_out) *etxt_out = et;
		return 1;
	}
	*why = "only a decimal number, PLUS-INFINITY, MINUS-INFINITY, "
	       "NOT-A-NUMBER or { mantissa M, base B, exponent E } is "
	       "supported as a REAL value";
	return 0;
}

/*
 * The text of a finite non-zero REAL or INTEGER value as it was written (the
 * digits of a realnumber are not those of its double), else the shortest text
 * that reads back as the same double. 1 and the text in out, or 0.
 */
int
real_literal_text(const asn1p_value_t *dv, char *out, size_t size) {
	double d;
	int prec;

	if(!dv || size < 2) return 0;
	if(dv->type == ATV_INTEGER) {
		snprintf(out, size, "%s", asn1p_itoa(dv->value.v_integer));
		return dv->value.v_integer != 0;
	}
	if(dv->type != ATV_REAL) return 0;
	d = dv->value.v_double;
	if(d != d || d == 0.0 || d > 1.7976931348623157e308
	   || d < -1.7976931348623157e308)
		return 0;
	if(dv->real_text && strlen(dv->real_text) < size) {
		snprintf(out, size, "%s", dv->real_text);
		return 1;
	}
	for(prec = 15; prec <= 17; prec++) {
		snprintf(out, size, "%.*g", prec, d);
		if(strtod(out, NULL) == d) break;
	}
	return 1;
}

/*
 * For a member that is a C double: a number beyond the range of a double
 * (1E400) is no value of it (X.680 12.9 allows it; -fwide-types holds it).
 */
int
default_real_value(const asn1p_value_t *dv, double *out, const char **why) {
	if(asn1p_value_real_beyond(dv)) {
		*why = "the REAL value is beyond the range of a double; "
		       "-fwide-types holds it";
		return 0;
	}
	{
		int base = 0, ok;
		char *m = NULL, *et = NULL;
		long long e = 0;
		if(!default_real_value_ex(dv, out, &base, &m, &e, &et, why))
			return 0;
		free(et);	/* a double does not hold such an exponent: judged below */
		ok = 1;
		if(base && m) {
			/* { mantissa M, base B, exponent E } is a double or no value of it */
			double x = *out, mm = strtod(m, NULL);
			char chk[400];
			if(x - x != 0.0 || x == 0.0) {
				ok = 0;
			} else if(base == 2) {
				long long k;
				double y = x;
				if(strlen(m) < 300 && mm - mm == 0.0) {
					snprintf(chk, sizeof(chk), "%.0f", mm);
					if(strcmp(chk, m)) ok = 0;	/* more bits than a double holds */
				} else ok = 0;
				for(k = 0; ok && k < e; k++) y /= 2.0;
				for(k = 0; ok && k > e; k--) y *= 2.0;
				if(ok && y != mm) ok = 0;	/* a subnormal lost bits */
			}
		}
		free(m);
		if(!ok) {
			*why = "the REAL value is beyond the range of a double; "
			       "-fwide-types holds it";
			return 0;
		}
		return 1;
	}
}

/* The REAL DEFAULT as ASN.1 text that reads back exactly (also the C comment). */
static const char *
default_real_text(double d) {
	asn1p_value_t v;
	memset(&v, 0, sizeof(v));
	v.type = ATV_REAL;
	v.value.v_double = d;
	return asn1f_printable_value(&v);
}

/* The same value as a C double literal ("1000" -> "1000.0"). */
static const char *
default_real_c_literal(double d) {
	static char buf[64];
	const char *t = default_real_text(d);
	snprintf(buf, sizeof(buf), "%s", t);
	if(!strpbrk(buf, ".eE")) strcat(buf, ".0");
	return buf;
}

/*
 * The opaque text of a DEFAULT given in braces is kept with them ("{ x }").
 * Point *p / *e at what is inside; returns 0 if there are no braces.
 */
static int
default_unbrace(const asn1p_value_t *dv, const char **p, const char **e) {
	const char *b = (const char *)dv->value.string.buf;
	const char *x = b + dv->value.string.size;
	while(b < x && (*b == ' ' || *b == '\t' || *b == '\r' || *b == '\n')) b++;
	while(x > b && (x[-1] == ' ' || x[-1] == '\t' || x[-1] == '\r' || x[-1] == '\n')) x--;
	if(b == x || *b != '{' || x[-1] != '}') return 0;
	*p = b + 1;
	*e = x - 1;
	return 1;
}

/*
 * A named-bit BIT STRING DEFAULT is either 'B / 'H text (ATV_BITVECTOR) or the
 * opaque text of "{ id, id, ... }" (ATV_UNPARSED, braces already stripped).
 * Walk the identifiers of the latter: look every one up in the type's bit list
 * (`term`), report the highest bit position in *maxpos and, when `bits` is
 * given, set the bits. Returns 1, or 0 with *why set.
 */
int
default_named_bits(asn1p_expr_t *term, const asn1p_value_t *dv, uint8_t *bits,
		int *maxpos, char *text, size_t textsz, const char **why) {
	static char msg[320];
	const char *p, *e;
	int expect_ident = 0;	/* after a comma */
	int count = 0;
	size_t tl = 0;

	*maxpos = -1;
	text[0] = '\0';
	if(!default_unbrace(dv, &p, &e)) {
		*why = "a named-bit BIT STRING DEFAULT must be written in braces";
		return 0;
	}
	for(;;) {
		char name[128];
		size_t n = 0;
		asn1p_expr_t *bit;
		while(p < e && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n'))
			p++;
		if(p == e) {
			if(expect_ident) {
				*why = "a comma in a named-bit DEFAULT must be "
				       "followed by a bit name";
				return 0;
			}
			break;
		}
		if(count && !expect_ident) {
			if(*p != ',') {
				snprintf(msg, sizeof(msg), "unexpected `%c` in a "
					"named-bit BIT STRING DEFAULT: write "
					"{ name, name, ... }", *p);
				*why = msg;
				return 0;
			}
			p++;
			expect_ident = 1;
			continue;
		}
		if(!(*p >= 'a' && *p <= 'z')) {
			snprintf(msg, sizeof(msg), "unexpected `%c` in a "
				"named-bit BIT STRING DEFAULT: write "
				"{ name, name, ... } with the bit names of the type",
				*p);
			*why = msg;
			return 0;
		}
		while(p < e && n + 1 < sizeof(name)
		   && ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z')
		       || (*p >= '0' && *p <= '9') || *p == '-'))
			name[n++] = *p++;
		name[n] = '\0';
		if(p < e && ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z')
		   || (*p >= '0' && *p <= '9') || *p == '-')) {
			*why = "a bit name in a named-bit DEFAULT is too long";
			return 0;
		}
		bit = asn1p_lookup_child(term, name);
		if(!bit || bit->expr_type == A1TC_EXTENSIBLE) {
			snprintf(msg, sizeof(msg), "unknown bit name `%s` in a "
				"DEFAULT of a named-bit BIT STRING", name);
			*why = msg;
			return 0;
		}
		if(!bit->value || bit->value->type != ATV_INTEGER
		   || bit->value->value.v_integer < 0
		   || bit->value->value.v_integer > 1024 * 1024 * 8) {
			snprintf(msg, sizeof(msg), "the bit `%s` has no usable "
				"position (0..8388608) for a DEFAULT", name);
			*why = msg;
			return 0;
		}
		if((int)bit->value->value.v_integer > *maxpos)
			*maxpos = (int)bit->value->value.v_integer;
		if(bits) {
			int pos = (int)bit->value->value.v_integer;
			bits[pos >> 3] |= 0x80 >> (pos & 7);
		}
		if(tl + n + 4 < textsz)
			tl += snprintf(text + tl, textsz - tl, "%s%s",
				count ? ", " : "", name);
		count++;
		expect_ident = 0;
	}
	return 1;
}

/*
 * The DEFAULT of a BIT STRING as the bytes default_value_set stores.
 *  - Plain BIT STRING: the 'B / 'H value as written (unused bits zeroed).
 *  - Named-bit BIT STRING: { id, ... } or 'B / 'H. Trailing 0 bits are not
 *    significant (X.680 22.7), so they are dropped (*sig_bits); then, as
 *    PER does (X.691 16.2-16.3), the value is padded with 0 bits up to the
 *    lower bound of a SIZE constraint (a fixed (SIZE (8)) gives 8 bits).
 * On success returns 1; *obuf (malloc'ed, (*obits + 7) / 8 bytes plus one) and
 * *obits describe the stored value, *sig_bits the significant length, *text the
 * DEFAULT as ASN.1 text. Each of them may be NULL. On failure returns 0 and
 * sets *why; *fatal = 1 when the value is wrong (not merely out of scope).
 */
static int
default_bit_string(arg_t *arg, asn1p_expr_t *expr, uint8_t **obuf, int *obits,
		int *sig_bits, const char **text, const char **why, int *fatal) {
	asn1p_value_t *dv = expr->marker.default_value;
	asn1p_expr_t *term = asn1f_find_terminal_type_ex(arg->asn, arg->ns, expr);
	int named = expr_elements_count(arg, expr) > 0;
	static char txt[512];
	uint8_t *buf = NULL;
	int nbits = 0, nbytes, canon, i;

	if(text) *text = "";
	if(!dv) {
		*why = "only an hstring/bstring DEFAULT value is supported "
		       "for OCTET STRING / BIT STRING";
		return 0;
	}
	if(dv->type == ATV_BITVECTOR) {
		nbits = dv->value.binary_vector.size_in_bits;
		nbytes = (nbits + 7) / 8;
		if(nbits < 0 || (nbytes && !dv->value.binary_vector.bits)) {
			*why = "malformed hstring/bstring DEFAULT value";
			return 0;
		}
		buf = calloc(1, nbytes + 1);
		if(!buf) { *why = "out of memory"; return 0; }
		if(nbytes)
			memcpy(buf, dv->value.binary_vector.bits, nbytes);
		if(nbits % 8)
			buf[nbytes - 1] &= (0xff << (8 - nbits % 8)) & 0xff;
		if(text) *text = asn1f_printable_value(dv);
	} else if(named && term && dv->type == ATV_UNPARSED) {
		int maxpos;
		char names[400];
		if(!default_named_bits(term, dv, NULL, &maxpos, names,
				sizeof(names), why)) {
			*fatal = 1;
			return 0;
		}
		nbits = maxpos + 1;
		buf = calloc(1, (nbits + 7) / 8 + 1);
		if(!buf) { *why = "out of memory"; return 0; }
		(void)default_named_bits(term, dv, buf, &maxpos, names,
				sizeof(names), why);
		snprintf(txt, sizeof(txt), "{ %s%s}", names, names[0] ? " " : "");
		if(text) *text = txt;
	} else if(dv->type == ATV_CONTAINING) {
		*why = "CONTAINING DEFAULT value depends on the encoding rules "
		       "(X.682 11.4) and cannot be represented as a single bit/octet string";
		*fatal = 1;
		return 0;
	} else {
		*why = named
		   ? "a DEFAULT of a named-bit BIT STRING must be { name, ... }, "
		     "an hstring or a bstring"
		   : "only an hstring/bstring DEFAULT value is supported "
		     "for OCTET STRING / BIT STRING";
		if(named) *fatal = 1;
		return 0;
	}

	canon = nbits;
	if(named) {
		asn1cnst_range_t *range;
		/* Trailing 0 bits carry no information */
		while(nbits > 0
		   && !(buf[(nbits - 1) >> 3] & (0x80 >> ((nbits - 1) & 7))))
			nbits--;
		canon = nbits;
		range = asn1constraint_compute_PER_range(expr->Identifier,
				ASN_BASIC_BIT_STRING, expr->combined_constraints,
				ACT_CT_SIZE, 0, 0, 0);
		if(range && !range->not_PER_visible) {
			if(range->right.type == ARE_VALUE
			   && nbits > range->right.value) {
				free(buf);
				asn1constraint_range_free(range);
				*why = "the DEFAULT sets a bit beyond the upper bound "
				       "of the SIZE constraint";
				*fatal = 1;
				return 0;
			}
			if(range->left.type == ARE_VALUE
			   && range->left.value > canon
			   && range->left.value <= 1024 * 1024 * 8)
				canon = (int)range->left.value;
		}
		if(range) asn1constraint_range_free(range);
		{
			/* The stored form: significant bits plus the padding */
			uint8_t *nb = calloc(1, (canon + 7) / 8 + 1);
			if(!nb) { free(buf); *why = "out of memory"; return 0; }
			for(i = 0; i < (nbits + 7) / 8; i++) nb[i] = buf[i];
			if(nbits % 8)
				nb[(nbits - 1) / 8] &= (0xff << (8 - nbits % 8)) & 0xff;
			free(buf);
			buf = nb;
		}
	}
	if(sig_bits) *sig_bits = nbits;
	if(obits) *obits = canon;
	if(obuf) *obuf = buf; else free(buf);
	return 1;
}

/*
 * OBJECT IDENTIFIER / RELATIVE-OID DEFAULT (X.680 ObjIdComponents /
 * RelativeOIDComponents). The DEFAULT is either a reference to a value, or
 * the opaque text of "{ arc ... }". An arc is a number, name(number),
 * name(value-of-INTEGER), the name of a value (of OBJECT IDENTIFIER type as
 * the first arc of an OBJECT IDENTIFIER, of RELATIVE-OID type anywhere, of
 * INTEGER type as a single arc), or, as the first arc of an OBJECT
 * IDENTIFIER, one of iso, itu-t, ccitt, joint-iso-itu-t, joint-iso-ccitt.
 * Names are looked up in the namespace of the module that holds the
 * expression the DEFAULT belongs to (so imported values resolve).
 */
#define OID_MAX_DEPTH 16

typedef struct { uint32_t *a; size_t n, cap; } oid_vec_t;

static char oid_msg[320];

static int
oid_push(oid_vec_t *v, unsigned long long x) {
	if(x > 0xffffffffULL) {
		snprintf(oid_msg, sizeof(oid_msg),
			"an arc of the DEFAULT is larger than 4294967295");
		return 0;
	}
	if(v->n == v->cap) {
		size_t nc = v->cap ? v->cap * 2 : 16;
		uint32_t *na = realloc(v->a, nc * sizeof(*na));
		if(!na) { snprintf(oid_msg, sizeof(oid_msg), "out of memory"); return 0; }
		v->a = na;
		v->cap = nc;
	}
	v->a[v->n++] = (uint32_t)x;
	return 1;
}

/*
 * The actual parameters of the braced value whose text is being read, when it
 * is written in a parameterized type (X.683 8.4): a dummy reference in the
 * text stands for them, not for a value of the module with that name.
 */
static asn1p_expr_t *xd_actuals;

static asn1p_expr_t *
xd_binding(const char *name) {
	asn1p_expr_t *b;
	if(!xd_actuals) return NULL;
	TQ_FOR(b, &(xd_actuals->members), next) {
		if(b->Identifier && !strcmp(b->Identifier, name)) return b;
	}
	return NULL;
}

static int oid_append(arg_t *arg, asn1p_expr_t *ctx, const asn1p_value_t *dv,
		int relative, oid_vec_t *v, int depth);

/* The arcs of the value f, whose text reads its own names */
static int
oid_append_of(arg_t *arg, asn1p_expr_t *f, int relative, oid_vec_t *v,
		int depth) {
	asn1p_expr_t *saved = xd_actuals;
	int ok;
	xd_actuals = f->value && f->value->type == ATV_UNPARSED
		? f->value->charlist_actuals : NULL;
	ok = oid_append(arg, f, f->value, relative, v, depth);
	xd_actuals = saved;
	return ok;
}

/* Look the value `name` (or `ref0`) up from `ctx`; its terminal type goes to *tt. */
static asn1p_expr_t *
oid_lookup(arg_t *arg, asn1p_expr_t *ctx, const char *name,
		const asn1p_ref_t *ref0, asn1p_expr_type_e *tt) {
	asn1p_ref_t *ref = NULL;
	asn1p_expr_t *found, *term = NULL;
	if(!ref0 && (found = xd_binding(name))) {
		const asn1p_value_t *av = found->value;
		*tt = A1TC_INVALID;
		if(!av) return NULL;
		if(av->type == ATV_REFERENCED) {
			asn1p_expr_t *saved = xd_actuals;
			xd_actuals = NULL;	/* written outside */
			found = oid_lookup(arg, found, NULL, av->value.reference, tt);
			xd_actuals = saved;
			return found;
		}
		if(av->type == ATV_INTEGER) *tt = ASN_BASIC_INTEGER;
		else if(av->type == ATV_UNPARSED) *tt = ASN_BASIC_OBJECT_IDENTIFIER;
		return found;
	}
	if(!ref0) {
		const char *dot = strchr(name, '.');
		ref = asn1p_ref_new(0, ctx->module);
		if(!ref) return NULL;
		if(dot) {	/* "Module.name" (X.680 14.4) */
			char mod[128];
			snprintf(mod, sizeof(mod), "%.*s", (int)(dot - name), name);
			asn1p_ref_add_component(ref, mod, RLT_UNKNOWN);
			name = dot + 1;
		}
		asn1p_ref_add_component(ref, name, RLT_lowercase);
		ref0 = ref;
	}
	found = WITH_MODULE_NAMESPACE(ctx->module, ns,
		asn1f_lookup_symbol_ex(arg->asn, ns, ctx, ref0));
	if(ref) asn1p_ref_free(ref);
	*tt = A1TC_INVALID;
	if(!found || found->meta_type != AMT_VALUE) return NULL;
	term = WITH_MODULE_NAMESPACE(found->module, ns,
		asn1f_find_terminal_type_ex(arg->asn, ns, found));
	if(term) *tt = term->expr_type;
	return found;
}

/* The value of INTEGER type `name` becomes one arc. */
static int
oid_integer_arc(arg_t *arg, asn1p_expr_t *ctx, const char *name,
		oid_vec_t *v, unsigned long long *out) {
	asn1p_expr_type_e tt;
	asn1p_expr_t *f = oid_lookup(arg, ctx, name, NULL, &tt);
	if(!f || tt != ASN_BASIC_INTEGER) {
		snprintf(oid_msg, sizeof(oid_msg), "`%s` in the DEFAULT is not "
			"the name of an INTEGER value", name);
		return 0;
	}
	if(!f->value || f->value->type != ATV_INTEGER
	   || f->value->value.v_integer < 0) {
		snprintf(oid_msg, sizeof(oid_msg), "the INTEGER value `%s` "
			"used as an arc is not a non-negative number", name);
		return 0;
	}
	*out = (unsigned long long)f->value->value.v_integer;
	(void)v;
	return 1;
}

/* A whole value (reference or braces) of an OID / RELATIVE-OID value. */
static int
oid_append(arg_t *arg, asn1p_expr_t *ctx, const asn1p_value_t *dv, int relative,
		oid_vec_t *v, int depth) {
	const char *p, *e;
	const char *what = relative ? "a RELATIVE-OID" : "an OBJECT IDENTIFIER";

	if(depth > OID_MAX_DEPTH) {
		snprintf(oid_msg, sizeof(oid_msg), "the DEFAULT of %s refers to "
			"values nested deeper than %d levels at `%s` (a cycle?)",
			what, OID_MAX_DEPTH, ctx->Identifier ? ctx->Identifier : "?");
		return 0;
	}
	if(dv && dv->type == ATV_REFERENCED) {
		asn1p_expr_type_e tt;
		const char *nm = asn1f_printable_reference(dv->value.reference);
		asn1p_expr_t *f;
		if(v->n) {
			snprintf(oid_msg, sizeof(oid_msg), "`%s` must stand alone "
				"or inside braces", nm);
			return 0;
		}
		f = oid_lookup(arg, ctx, NULL, dv->value.reference, &tt);
		if(!f || tt != (relative ? ASN_BASIC_RELATIVE_OID
					 : ASN_BASIC_OBJECT_IDENTIFIER)) {
			snprintf(oid_msg, sizeof(oid_msg), "`%s` in the DEFAULT of "
				"%s is not the name of %s value", nm, what,
				relative ? "a RELATIVE-OID" : "an OBJECT IDENTIFIER");
			return 0;
		}
		return oid_append_of(arg, f, relative, v, depth + 1);
	}
	if(!dv || dv->type != ATV_UNPARSED) {
		snprintf(oid_msg, sizeof(oid_msg), "the DEFAULT of %s must be "
			"written as { arc arc ... } or be a value reference; the "
			"parser gives %s", what,
			!dv ? "no value" : "a value of another form");
		return 0;
	}
	if(!default_unbrace(dv, &p, &e)) {
		snprintf(oid_msg, sizeof(oid_msg), "the DEFAULT of %s must be "
			"written in braces", what);
		return 0;
	}
	for(;;) {
		unsigned long long val = 0;
		char name[128];
		size_t nl = 0;
		int have_num = 0;
		while(p < e && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n'))
			p++;
		if(p == e) break;
		if(*p >= 'a' && *p <= 'z') {
			const char *q;
			while(p < e && nl + 1 < sizeof(name)
			   && ((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z')
			       || (*p >= '0' && *p <= '9') || *p == '-'))
				name[nl++] = *p++;
			name[nl] = '\0';
			q = p;
			while(q < e && (*q == ' ' || *q == '\t' || *q == '\r' || *q == '\n'))
				q++;
			if(q < e && *q == '(') {
				q++;
				while(q < e && (*q == ' ' || *q == '\t'))
					q++;
				if(q < e && *q >= '0' && *q <= '9') {
					while(q < e && *q >= '0' && *q <= '9') {
						val = val * 10 + (*q++ - '0');
						if(val > 0xffffffffULL) {
							snprintf(oid_msg, sizeof(oid_msg),
								"the arc of `%s` is larger "
								"than 4294967295", name);
							return 0;
						}
					}
				} else if(q < e && *q >= 'a' && *q <= 'z') {
					char rn[128];
					size_t rl = 0;
					while(q < e && rl + 1 < sizeof(rn)
					   && ((*q >= 'a' && *q <= 'z') || (*q >= 'A' && *q <= 'Z')
					       || (*q >= '0' && *q <= '9') || *q == '-'))
						rn[rl++] = *q++;
					rn[rl] = '\0';
					if(!oid_integer_arc(arg, ctx, rn, v, &val))
						return 0;
				} else {
					snprintf(oid_msg, sizeof(oid_msg), "the arc "
						"`%s(...)` must hold a number or the name "
						"of an INTEGER value", name);
					return 0;
				}
				while(q < e && (*q == ' ' || *q == '\t'))
					q++;
				if(!(q < e && *q == ')')) {
					snprintf(oid_msg, sizeof(oid_msg), "the arc "
						"`%s(...)` is not closed by `)`", name);
					return 0;
				}
				p = q + 1;
				have_num = 1;
			}
			if(!have_num) {
				asn1p_expr_type_e tt;
				asn1p_expr_t *f;
				/* a registered name goes before a value of that
				 * name (X.680 32.7, 32.8) */
				if(!relative && v->n <= 2) {
					long r = asn1p_oid_registered_arc(v->n,
						v->n > 0 ? v->a[0] : 0,
						v->n > 1 ? v->a[1] : 0,
						name, nl);
					if(r >= 0) {
						val = (unsigned long long)r;
						have_num = 1;
					}
				}
				if(!have_num) {
					f = oid_lookup(arg, ctx, name, NULL, &tt);
					if(!f) {
						snprintf(oid_msg, sizeof(oid_msg), "the name "
							"`%s` in the DEFAULT of %s is not a value "
							"that can be found (write the arc as a "
							"number or name(number))", name, what);
						return 0;
					}
					if(tt == ASN_BASIC_OBJECT_IDENTIFIER) {
						if(relative || v->n) {
							snprintf(oid_msg, sizeof(oid_msg), "the "
								"OBJECT IDENTIFIER value `%s` can only "
								"be the first component of an OBJECT "
								"IDENTIFIER", name);
							return 0;
						}
						if(!oid_append_of(arg, f, 0, v, depth + 1))
							return 0;
						continue;
					} else if(tt == ASN_BASIC_RELATIVE_OID) {
						if(!oid_append_of(arg, f, 1, v, depth + 1))
							return 0;
						continue;
					} else if(tt == ASN_BASIC_INTEGER) {
						if(!oid_integer_arc(arg, ctx, name, v, &val))
							return 0;
					} else {
						snprintf(oid_msg, sizeof(oid_msg), "the name "
							"`%s` in the DEFAULT of %s is not a value "
							"of OBJECT IDENTIFIER, RELATIVE-OID or "
							"INTEGER type", name, what);
						return 0;
					}
				}
			}
		} else if(*p >= '0' && *p <= '9') {
			while(p < e && *p >= '0' && *p <= '9') {
				val = val * 10 + (*p++ - '0');
				if(val > 0xffffffffULL) {
					snprintf(oid_msg, sizeof(oid_msg), "an arc of the "
						"DEFAULT is larger than 4294967295");
					return 0;
				}
			}
		} else {
			snprintf(oid_msg, sizeof(oid_msg), "unexpected `%c` in the "
				"DEFAULT of %s: write { arc arc ... } with numbers, "
				"name(number) or names of values", *p, what);
			return 0;
		}
		if(!oid_push(v, val)) return 0;
	}
	return 1;
}

static int
oid_value_arcs(arg_t *arg, asn1p_expr_t *expr, const asn1p_value_t *dv,
		int relative, uint32_t **oarcs, size_t *on, const char **text,
		const char **why) {
	static char txt[512];
	oid_vec_t vec = { NULL, 0, 0 };
	uint32_t *arcs;
	size_t n, i, tl;

	if(text) *text = "";
	if(!oid_append(arg, expr, dv, relative, &vec, 0))
		goto bad;
	arcs = vec.a;
	n = vec.n;
	if(relative ? n < 1 : n < 2) {
		/* X.680 32.11: an OBJECT IDENTIFIER value has at least two
		 * components; 33.3: a RELATIVE-OID value has at least one
		 * (RelativeOIDComponentsList), so { } is no value of either.
		 * The value may be a DEFAULT or the id of an object. */
		snprintf(oid_msg, sizeof(oid_msg), "a value of %s needs at least %s",
			relative ? "a RELATIVE-OID" : "an OBJECT IDENTIFIER",
			relative ? "one arc" : "two arcs");
		goto bad;
	}
	if(!relative) {
		if(arcs[0] > 2) {
			snprintf(oid_msg, sizeof(oid_msg), "the first arc of an OBJECT "
				"IDENTIFIER DEFAULT must be 0, 1 or 2");
			goto bad;
		}
		if(arcs[0] < 2 && arcs[1] >= 40) {
			snprintf(oid_msg, sizeof(oid_msg), "the second arc of an OBJECT "
				"IDENTIFIER DEFAULT under root %u must be below 40",
				(unsigned)arcs[0]);
			goto bad;
		}
		if(arcs[0] == 2 && arcs[1] > 0xffffffffU - 80) {
			snprintf(oid_msg, sizeof(oid_msg), "the second arc of an OBJECT "
				"IDENTIFIER DEFAULT under root 2 is too large");
			goto bad;
		}
	}
	tl = snprintf(txt, sizeof(txt), "{");
	for(i = 0; i < n && tl + 16 < sizeof(txt); i++)
		tl += snprintf(txt + tl, sizeof(txt) - tl, " %u", (unsigned)arcs[i]);
	if(i < n) tl += snprintf(txt + tl, sizeof(txt) - tl, " ...");
	snprintf(txt + tl, sizeof(txt) - tl, " }");
	if(text) *text = txt;
	if(oarcs) *oarcs = arcs; else free(arcs);
	if(on) *on = n;
	return 1;
bad:
	free(vec.a);
	*why = oid_msg;
	return 0;
}

static int
default_oid_value(arg_t *arg, asn1p_expr_t *expr, int relative, uint32_t **oarcs,
		size_t *on, const char **text, const char **why) {
	return oid_value_arcs(arg, expr, expr->marker.default_value, relative,
		oarcs, on, text, why);
}

/*
 * The arcs of the OBJECT IDENTIFIER / RELATIVE-OID value `expr` (a value
 * expression: braces, or a reference to another value), used by the
 * information object set key emission.
 */
int
asn1c_oid_value_arcs(arg_t *arg, asn1p_expr_t *expr, int relative,
		uint32_t **arcs, size_t *n, const char **why) {
	const char *dummy;
	if(!why) why = &dummy;
	return oid_value_arcs(arg, expr, expr->value, relative, arcs, n, NULL, why);
}

/*
 * The arcs of the OBJECT IDENTIFIER value `v` written at `ctx` (in a
 * constraint). Returns non-zero if it is no such value.
 */
int
asn1c_oid_arcs_of(arg_t *arg, asn1p_expr_t *ctx, const asn1p_value_t *v,
		uint32_t **arcs, size_t *n) {
	const char *why;
	return !oid_value_arcs(arg, ctx, v, 0, arcs, n, NULL, &why);
}

/*
 * DEFAULT of a SEQUENCE, SET, SEQUENCE OF or SET OF member.
 *
 * The DEFAULT value notation is converted, at generation time, into an XER
 * document of the member's type. The generated default_value_set decodes that
 * document (so the nested DEFAULTs are filled by the decoder itself) and
 * default_value_cmp compares the member with a freshly decoded default.
 * Each step of the conversion either appends XER text or fails with a reason
 * that names the member path.
 */
#define XD_MAX_DEPTH 32

typedef struct { char *b; size_t n, cap; } xd_buf_t;

typedef enum {
	XV_INT, XV_IDENT, XV_STR, XV_BITS, XV_BRACE, XV_TRUE, XV_FALSE, XV_NULL,
	XV_REF, XV_NUMS, XV_CHOICE, XV_REAL
} xv_kind;

typedef struct {
	xv_kind k;
	const char *p, *e;	/* INT / IDENT text; BRACE: the text inside */
	const char *op, *oe;	/* BRACE: the text with the braces */
	char num[128];		/* INT written from a parsed value */
	uint8_t *s;		/* STR bytes / BITS bits */
	size_t sl;		/* STR length */
	int nbits;
	int own;		/* s is malloc()ed */
	const asn1p_ref_t *ref;	/* XV_REF */
	long nums[4];
	int nnums;
	const char *cp, *ce;	/* CHOICE: the value text after the ':' */
	const asn1p_value_t *cdv;	/* CHOICE: or the parsed value */
	int lit;		/* INT: a number as written, not an enumerator name
				 * that the fixer turned into its number */
	int from_dv;		/* made of a parsed value, not of text in one */
	asn1p_expr_t *actuals;	/* and that value's actual parameters */
} xv_t;

typedef struct { const char *p, *e; } xd_range_t;

static char xd_msg[512];
static asn1p_expr_t *xd_active[XD_MAX_DEPTH];
static int xd_nactive;
static int xd_cycle;
static int xd_fatal;	/* the failure is an error in the DEFAULT, not a limit */
/*
 * Set while a single value of a constraint is converted: it need not be in
 * the other constraints of the type (X.680 50.2), so none is checked.
 */
static int xd_unchecked;
/* ... and a REAL converted there is kept as a REAL_t (-fwide-types) */
static int xd_wide_real;
/* ... and a GeneralizedTime converted there is a local time (X.680 46.2) */
static int xd_local_time;
/* whether the last value of asn1c_single_value_xer() holds one inside it */
int asn1c_local_time_inside;
/* A required component was not given (check_written_default()) */
static int xd_missing;

static int
xd_fail(const char *path, const char *fmt, ...) {
	size_t l = snprintf(xd_msg, sizeof(xd_msg), "%s: ", path);
	va_list ap;
	va_start(ap, fmt);
	if(l < sizeof(xd_msg))
		vsnprintf(xd_msg + l, sizeof(xd_msg) - l, fmt, ap);
	va_end(ap);
	return 0;
}

/* As xd_fail(), for a value that X.680 does not allow (the DEFAULT is wrong). */
static int
xd_fail_fatal(const char *path, const char *fmt, ...) {
	size_t l = snprintf(xd_msg, sizeof(xd_msg), "%s: ", path);
	va_list ap;
	va_start(ap, fmt);
	if(l < sizeof(xd_msg))
		vsnprintf(xd_msg + l, sizeof(xd_msg) - l, fmt, ap);
	va_end(ap);
	xd_fatal = 1;
	return 0;
}

static int
xd_put(xd_buf_t *x, const char *s, size_t n) {
	if(x->n + n + 1 > x->cap) {
		size_t nc = x->cap ? x->cap * 2 : 128;
		char *nb;
		while(nc < x->n + n + 1) nc *= 2;
		nb = realloc(x->b, nc);
		if(!nb) { snprintf(xd_msg, sizeof(xd_msg), "out of memory"); return 0; }
		x->b = nb;
		x->cap = nc;
	}
	memcpy(x->b + x->n, s, n);
	x->n += n;
	x->b[x->n] = '\0';
	return 1;
}

static int xd_puts(xd_buf_t *x, const char *s) { return xd_put(x, s, strlen(s)); }

static int xd_is_ws(int c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }
static int xd_is_idc(int c) {
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')
		|| (c >= '0' && c <= '9') || c == '-';
}

static void xv_free(xv_t *v) { if(v->own) free(v->s); v->s = NULL; v->own = 0; }

static void
xd_trim(const char **p, const char **e) {
	while(*p < *e && xd_is_ws(**p)) (*p)++;
	while(*e > *p && xd_is_ws((*e)[-1])) (*e)--;
}

/* The shortest text of a finite double that reads back as the same double. */
static void
xd_real_text(double d, char *out, size_t sz) {
	int prec;
	if(d == 0.0) {
		snprintf(out, sz, "%s", (1.0 / d < 0.0) ? "-0" : "0");
		return;
	}
	for(prec = 1; prec <= 17; prec++) {
		snprintf(out, sz, "%.*g", prec, d);
		if(strtod(out, NULL) == d) break;
	}
}

/* "-"? digits, no leading zero unless it is the one digit: a realnumber mantissa */
static int
xd_is_plain_integer(const char *s) {
	const char *p = s;
	if(*p == '-') p++;
	if(!*p) return 0;
	if(*p == '0') return p[1] == '\0';
	for(; *p; p++)
		if(*p < '0' || *p > '9') return 0;
	return 1;
}

/* A parsed value as a value of the converter. */
static int
xv_from_dv(const asn1p_value_t *dv, xv_t *v, const char *path) {
	memset(v, 0, sizeof(*v));
	v->from_dv = 1;
	if(!dv)
		return xd_fail(path, "the parser kept no value here");
	switch(dv->type) {
	case ATV_INTEGER:
		v->k = XV_INT;
		snprintf(v->num, sizeof(v->num), "%s", asn1p_itoa(dv->value.v_integer));
		v->p = v->num;
		v->e = v->num + strlen(v->num);
		return 1;
	case ATV_REAL: {
		/* the shortest text that reads back as the same double */
		double d = dv->value.v_double;
		v->k = XV_REAL;
		if(d != d) snprintf(v->num, sizeof(v->num), "NOT-A-NUMBER");
		else if(d > 1.7976931348623157e308)
			snprintf(v->num, sizeof(v->num), "PLUS-INFINITY");
		else if(d < -1.7976931348623157e308)
			snprintf(v->num, sizeof(v->num), "MINUS-INFINITY");
		else if(dv->real_text && strlen(dv->real_text) < sizeof(v->num))
			snprintf(v->num, sizeof(v->num), "%s", dv->real_text);
		else
			xd_real_text(d, v->num, sizeof(v->num));
		v->p = v->num;
		v->e = v->num + strlen(v->num);
		return 1;
	}
	case ATV_TRUE: v->k = XV_TRUE; return 1;
	case ATV_FALSE: v->k = XV_FALSE; return 1;
	case ATV_NULL: v->k = XV_NULL; return 1;
	case ATV_STRING:
		v->k = XV_STR;
		v->s = dv->value.string.buf;
		v->sl = dv->value.string.size;
		return 1;
	case ATV_BITVECTOR:
		v->k = XV_BITS;
		v->s = dv->value.binary_vector.bits;
		v->nbits = dv->value.binary_vector.size_in_bits;
		if(v->nbits < 0 || (v->nbits && !v->s))
			return xd_fail(path, "malformed hstring/bstring value");
		return 1;
	case ATV_REFERENCED:
		v->k = XV_REF;
		v->ref = dv->value.reference;
		return 1;
	case ATV_CHOICE_IDENTIFIER:
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		v->k = XV_CHOICE;
		v->p = dv->value.choice_identifier.identifier;
		v->e = v->p + strlen(v->p);
		v->cdv = dv->value.choice_identifier.value;
		if(!v->cdv)
			return xd_fail(path, "the CHOICE value has no value");
		return 1;
	case ATV_UNPARSED: {
		const char *p, *e;
		if(!default_unbrace(dv, &p, &e))
			return xd_fail(path, "the value is not written in braces");
		v->actuals = dv->charlist_actuals;
		v->k = XV_BRACE;
		v->p = p;
		v->e = e;
		v->op = p - 1;
		v->oe = e + 1;
		return 1;
	}
	case ATV_TUPLE: {
		long x = (long)dv->value.v_integer;
		v->k = XV_NUMS;
		v->nnums = 2;
		v->nums[0] = x >> 4;
		v->nums[1] = x & 15;
		return 1;
	}
	case ATV_QUADRUPLE: {
		long x = (long)dv->value.v_integer;
		v->k = XV_NUMS;
		v->nnums = 4;
		v->nums[0] = (x >> 24) & 255;
		v->nums[1] = (x >> 16) & 255;
		v->nums[2] = (x >> 8) & 255;
		v->nums[3] = x & 255;
		return 1;
	}
	default:
		return xd_fail(path, "this form of value is not supported");
	}
}

/* A value written in the text of an enclosing "{ ... }". */
static int
xv_from_text(const char *p, const char *e, xv_t *v, const char *path) {
	memset(v, 0, sizeof(*v));
	xd_trim(&p, &e);
	if(p == e)
		return xd_fail(path, "a value is missing");
	if(*p == '"') {
		const char *q = p + 1;
		uint8_t *s = malloc((e - p) + 1);
		size_t n = 0;
		int closed = 0;
		if(!s) return xd_fail(path, "out of memory");
		while(q < e) {
			if(*q == '"') {
				if(q + 1 < e && q[1] == '"') { s[n++] = '"'; q += 2; continue; }
				closed = 1;
				q++;
				break;
			}
			s[n++] = (uint8_t)*q++;
		}
		if(!closed || q != e) {
			free(s);
			return xd_fail(path, "malformed string value");
		}
		/* the text of a braced value is as written (X.680 12.14.1) */
		n = asn1p_cstring_fold((char *)s, n);
		v->k = XV_STR;
		v->s = s;
		v->sl = n;
		v->own = 1;
		return 1;
	}
	if(*p == '\'') {
		const char *q = p + 1;
		const char *c;
		uint8_t *bits;
		int n = 0, hex;
		while(q < e && *q != '\'') q++;
		if(q >= e || q + 2 != e || (q[1] != 'H' && q[1] != 'B'))
			return xd_fail(path, "malformed hstring/bstring value");
		hex = (q[1] == 'H');
		bits = calloc(((q - p) * (hex ? 4 : 1)) / 8 + 2, 1);
		if(!bits) return xd_fail(path, "out of memory");
		for(c = p + 1; c < q; c++) {
			int d;
			if(xd_is_ws(*c)) continue;
			if(hex) {
				if(*c >= '0' && *c <= '9') d = *c - '0';
				else if(*c >= 'A' && *c <= 'F') d = *c - 'A' + 10;
				else if(*c >= 'a' && *c <= 'f') d = *c - 'a' + 10;
				else { free(bits); return xd_fail(path, "malformed hstring"); }
				bits[n / 8] |= (n % 8 == 0) ? (d << 4) : d;
				n += 4;
			} else {
				if(*c != '0' && *c != '1') {
					free(bits);
					return xd_fail(path, "malformed bstring");
				}
				if(*c == '1') bits[n / 8] |= 0x80 >> (n % 8);
				n++;
			}
		}
		v->k = XV_BITS;
		v->s = bits;
		v->nbits = n;
		v->own = 1;
		return 1;
	}
	if(*p == '{') {
		const char *q;
		int depth = 0, instr = 0, inq = 0;
		for(q = p; q < e; q++) {
			if(instr) { if(*q == '"') instr = 0; continue; }
			if(inq) { if(*q == '\'') inq = 0; continue; }
			if(*q == '"') instr = 1;
			else if(*q == '\'') inq = 1;
			else if(*q == '{') depth++;
			else if(*q == '}') {
				if(--depth == 0) { q++; break; }
			}
		}
		if(depth != 0 || q != e || e[-1] != '}')
			return xd_fail(path, "unbalanced braces in the value");
		v->k = XV_BRACE;
		v->p = p + 1;
		v->e = e - 1;
		v->op = p;
		v->oe = e;
		return 1;
	}
	if((*p >= '0' && *p <= '9') || (*p == '-' && p + 1 < e && p[1] >= '0' && p[1] <= '9')) {
		const char *q = p + 1;
		while(q < e && *q >= '0' && *q <= '9') q++;
		if(q != e && (*q == '.' || *q == 'e' || *q == 'E')) {
			/* realnumber: digits [. digits] [E [-] digits] (X.680 12.9) */
			const char *r = q;
			if(*r == '.') {
				r++;
				while(r < e && *r >= '0' && *r <= '9') r++;
			}
			if(r < e && (*r == 'e' || *r == 'E')) {
				r++;
				if(r < e && (*r == '-' || *r == '+')) r++;
				if(r == e || *r < '0' || *r > '9')
					return xd_fail(path, "`%.*s` is not a number",
						(int)(e - p), p);
				while(r < e && *r >= '0' && *r <= '9') r++;
			}
			if(r != e)
				return xd_fail(path, "`%.*s` is not a number", (int)(e - p), p);
			v->k = XV_REAL;
			v->p = p;
			v->e = e;
			return 1;
		}
		if(q != e)
			return xd_fail(path, "`%.*s` is not a whole number", (int)(e - p), p);
		v->k = XV_INT;
		v->lit = 1;
		v->p = p;
		v->e = e;
		return 1;
	}
	if((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z')) {
		const char *q = p;
		while(q < e && xd_is_idc(*q)) q++;
		if(q != e && *p >= 'a' && *p <= 'z') {
			/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
			const char *c = q;
			while(c < e && xd_is_ws(*c)) c++;
			if(c < e && *c == ':' && (c + 1 >= e || c[1] != ':')) {
				v->k = XV_CHOICE;
				v->p = p;
				v->e = q;
				v->cp = c + 1;
				v->ce = e;
				return 1;
			}
		}
		/* ExternalValueReference "Module.name" */
		if(*p >= 'A' && *p <= 'Z' && q + 1 < e && *q == '.'
		   && q[1] >= 'a' && q[1] <= 'z') {
			const char *r = q + 1;
			while(r < e && xd_is_idc(*r)) r++;
			if(r == e) {
				v->k = XV_IDENT;
				v->p = p;
				v->e = e;
				return 1;
			}
		}
		if(q != e)
			return xd_fail(path, "`%.*s` is a notation the generator does "
				"not convert", (int)(e - p), p);
		if(e - p == 4 && !memcmp(p, "TRUE", 4)) v->k = XV_TRUE;
		else if(e - p == 5 && !memcmp(p, "FALSE", 5)) v->k = XV_FALSE;
		else if(e - p == 4 && !memcmp(p, "NULL", 4)) v->k = XV_NULL;
		else if(*p >= 'a' && *p <= 'z') {
			v->k = XV_IDENT;
			v->p = p;
			v->e = e;
		} else if((e - p == 13 && !memcmp(p, "PLUS-INFINITY", 13))
		          || (e - p == 14 && !memcmp(p, "MINUS-INFINITY", 14))
		          || (e - p == 12 && !memcmp(p, "NOT-A-NUMBER", 12))) {
			v->k = XV_REAL;
			v->p = p;
			v->e = e;
		} else
			return xd_fail(path, "`%.*s` is not a value notation the "
				"generator converts", (int)(e - p), p);
		return 1;
	}
	return xd_fail(path, "unexpected `%c` in the value", *p);
}

/* Split the inside of braces at top-level commas. */
static int
xd_split(const char *p, const char *e, xd_range_t **out, int *n,
		const char *path) {
	xd_range_t *r = NULL;
	int cnt = 0, cap = 0, depth = 0, instr = 0, inq = 0;
	const char *start = p, *q;
	*out = NULL;
	*n = 0;
	{
		const char *a = p, *b = e;
		xd_trim(&a, &b);
		if(a == b) return 1;
	}
	for(q = p; q <= e; q++) {
		int cut = 0;
		if(q == e) cut = 1;
		else if(instr) { if(*q == '"') instr = 0; }
		else if(inq) { if(*q == '\'') inq = 0; }
		else if(*q == '"') instr = 1;
		else if(*q == '\'') inq = 1;
		else if(*q == '{') depth++;
		else if(*q == '}') depth--;
		else if(*q == ',' && depth == 0) cut = 1;
		if(!cut) continue;
		{
			const char *a = start, *b = q;
			xd_trim(&a, &b);
			if(a == b) { free(r); return xd_fail(path, "an empty element between commas"); }
			if(cnt == cap) {
				xd_range_t *nr;
				cap = cap ? cap * 2 : 8;
				nr = realloc(r, cap * sizeof(*r));
				if(!nr) { free(r); return xd_fail(path, "out of memory"); }
				r = nr;
			}
			r[cnt].p = a;
			r[cnt].e = b;
			cnt++;
		}
		start = q + 1;
	}
	if(depth || instr || inq) {
		free(r);
		return xd_fail(path, "unbalanced braces or quotes in the value");
	}
	*out = r;
	*n = cnt;
	return 1;
}

static asn1p_expr_t *
xd_terminal(arg_t *arg, asn1p_expr_t *te) {
	return WITH_MODULE_NAMESPACE(te->module, ns,
		asn1f_find_terminal_type_ex(arg->asn, ns, te));
}

static int
xd_is_constructed4(asn1p_expr_type_e t) {
	return t == ASN_CONSTR_SEQUENCE || t == ASN_CONSTR_SET
	    || t == ASN_CONSTR_SEQUENCE_OF || t == ASN_CONSTR_SET_OF;
}

static int xd_conv(arg_t *arg, asn1p_expr_t *ctx, asn1p_expr_t *te, xv_t *v,
		xd_buf_t *x, const char *path, int depth);

/*
 * An INTEGER value (the text p..e, else `num`) of the member or element `te`
 * must lie in the subtype of its type (X.680 25.12, 29.12: a value of the type
 * with its constraints, 51.2 - 51.7). The outer bounds of a root that is not
 * extensible are compared, then the whole constraint is evaluated (the gaps of
 * a union, the EXCEPT parts); what is not understood is accepted.
 */
static int
xd_int_in_range(asn1p_expr_t *te, const char *p, const char *e,
		asn1c_integer_t num, const char *path) {
	asn1cnst_range_t *r;
	char tmp[40];
	int bad = 0;

	if(p) {
		char *end;
		size_t n = e - p;
		if(n == 0 || n >= sizeof(tmp)) return 1;
		memcpy(tmp, p, n);
		tmp[n] = '\0';
		errno = 0;
		num = strtoimax(tmp, &end, 10);
		if(errno || *end) return 1;
	}
	if(!te->combined_constraints || xd_unchecked) return 1;
	r = asn1constraint_compute_constraint_range(te->Identifier,
		ASN_BASIC_INTEGER, te->combined_constraints, ACT_EL_RANGE, 0, 0,
		CPR_noflags);
	if(r) {
		if(!r->extensible && !r->incompatible && !r->empty_constraint) {
			if(r->left.type == ARE_VALUE && num < r->left.value) bad = 1;
			if(r->right.type == ARE_VALUE && num > r->right.value) bad = 1;
		}
		asn1constraint_range_free(r);
	}
	if(asn1constraint_int_in_subtype(te->combined_constraints, num) == 0)
		bad = 1;
	if(bad)
		return xd_fail_fatal(path, "the value %s is outside the subtype of "
			"the member (X.680 25.12, 29.12)", asn1p_itoa(num));
	return 1;
}

/* A REAL value of `te` must be in the subtype of its type (X.680 21.5, 51.4.2). */
static int
xd_real_in_range_text(asn1p_expr_t *te, double d, const char *text,
		const char *path) {
	if(te->combined_constraints && !xd_unchecked
	   && (text ? asn1constraint_real_text_in_subtype(
			te->combined_constraints, d, text)
	            : asn1constraint_real_in_subtype(te->combined_constraints, d))
	      == 0)
		return xd_fail_fatal(path, "the REAL value is outside the subtype of "
			"the member (X.680 25.12, 29.12, 51.4.2)");
	return 1;
}

/* The base 2 value M x 2^E (d the double next to it) in the subtype, by its exact value. */
static int
xd_real_in_range_b2(asn1p_expr_t *te, double d, const char *m, const char *e,
		const char *path) {
	if(te->combined_constraints && !xd_unchecked
	   && asn1constraint_real_b2_in_subtype(te->combined_constraints, d, m, e)
	      == 0)
		return xd_fail_fatal(path, "the REAL value is outside the subtype of "
			"the member (X.680 25.12, 29.12, 51.4.2)");
	return 1;
}

static int
xd_real_in_range(asn1p_expr_t *te, double d, const char *path) {
	return xd_real_in_range_text(te, d, NULL, path);
}

/* A time value: a notation of the type, in the subtype of the member */
static int
xd_time_value(asn1p_expr_t *te, asn1p_expr_type_e t, const xv_t *v,
		const char *path) {
	asn1p_value_t value;
	char *canon;
	int in;

	memset(&value, 0, sizeof(value));
	value.type = ATV_STRING;
	value.value.string.buf = (uint8_t *)v->s;
	value.value.string.size = v->sl;
	canon = asn1f_time_canon(asn1f_time_kind(t), &value);
	if(!canon)
		return xd_fail_fatal(path, "a component value is not a value of %s "
			"(X.680 38.3, 38.4)", ASN_EXPR_TYPE2STR(t));
	in = asn1f_time_in_subtype(te->combined_constraints,
		asn1f_time_kind(t), canon, 0);
	free(canon);
	if(!in)
		return xd_fail_fatal(path, "a component value is outside the subtype "
			"of its type (X.680 51.2 - 51.12)");
	return 1;
}

/*
 * The length of a string (bits, octets or characters, X.680 51.5.4) and, for a
 * character string, its characters (51.7.3) must be in the subtype of the type.
 */
static int
xd_size_in_range(asn1p_expr_t *te, asn1c_integer_t size, const uint8_t *s,
		size_t n, int utf8, const char *path) {
	if(!te->combined_constraints || xd_unchecked) return 1;
	if(asn1constraint_size_in_subtype(te->combined_constraints, size) == 0)
		return xd_fail_fatal(path, "the length %s of the value is outside the "
			"SIZE of the member (X.680 25.12, 29.12, 51.5)", asn1p_itoa(size));
	if(s && (utf8 ? asn1constraint_alphabet_utf8_in_subtype(
				te->combined_constraints, s, n)
		      : asn1constraint_alphabet_in_subtype(
				te->combined_constraints, s, n)) == 0)
		return xd_fail_fatal(path, "the value holds a character outside the "
			"permitted alphabet of the member (X.680 25.12, 29.12, 51.7)");
	return 1;
}
static int xd_default_xml(arg_t *arg, asn1p_expr_t *expr, xd_buf_t *x);

/* A built-in type other than a class field, open type or reference */
static int
xd_is_builtin(asn1p_expr_type_e t) {
	return t != ASN_TYPE_ANY
	    && ((t & (ASN_BASIC_MASK | ASN_STRING_MASK)) || (t & ASN_CONSTR_MASK));
}

static int
xd_is_textual(asn1p_expr_type_e t) {
	return (t & ASN_STRING_MASK) || t == ASN_BASIC_UTCTime
	    || t == ASN_BASIC_GeneralizedTime || IS_USEFUL_TIME(t);
}

/* The group A character string types of X.680 C.5.2 */
static int
xd_is_group_a(asn1p_expr_type_e t) {
	return t == ASN_STRING_UTF8String || t == ASN_STRING_NumericString
	    || t == ASN_STRING_PrintableString || t == ASN_STRING_IA5String
	    || t == ASN_STRING_VisibleString || t == ASN_STRING_ISO646String
	    || t == ASN_STRING_UniversalString || t == ASN_STRING_BMPString;
}

/* The answers of the compiler to asn1f_same_type() */
static asn1p_expr_t *
xd_view_terminal(void *arg, asn1p_expr_t *te) {
	return xd_terminal(arg, te);
}

int
asn1c_same_type(arg_t *arg, asn1p_expr_t *a, asn1p_expr_t *b) {
	asn1f_type_view_t view = { xd_view_terminal, element_identifier, arg };
	return asn1f_same_type(&view, a, b);
}

/* The characters of a value of another group A type, used for `t` */
static int
xd_group_a_chars(asn1p_expr_type_e t, const xv_t *v, const char *path) {
	size_t i;
	for(i = 0; i < v->sl; i++) {
		uint8_t c = v->s[i];
		int ok = 1;
		if(t == ASN_STRING_NumericString)
			ok = c == ' ' || (c >= '0' && c <= '9');
		else if(t == ASN_STRING_PrintableString)
			ok = c && (isalnum(c) || strchr(" '()+,-./:=?", c)) && c < 0x80;
		else if(t == ASN_STRING_IA5String)
			ok = c < 0x80;
		else if(t == ASN_STRING_VisibleString || t == ASN_STRING_ISO646String)
			ok = c >= 0x20 && c < 0x7f;
		if(!ok)
			return xd_fail_fatal(path, "the string holds a character which "
				"is not one of %s (X.680 C.5, C.6.1)", ASN_EXPR_TYPE2STR(t));
	}
	return 1;
}

/*
 * The names inside a braced value mean the module that wrote it (X.680 14.4),
 * which is not the module of `ctx` when the fixer copied the value here from
 * an imported one. Returns `ctx`, or `tmp` made to stand for that module.
 */
static asn1p_expr_t *
xd_value_ctx(asn1p_expr_t *ctx, const asn1p_value_t *dv, asn1p_expr_t *tmp) {
	if(!dv || dv->type != ATV_UNPARSED || !dv->unparsed_module
	   || dv->unparsed_module == ctx->module)
		return ctx;
	*tmp = *ctx;
	tmp->module = dv->unparsed_module;
	return tmp;
}

/* A value reference (a name or a reference) stands for the value it names. */
static int
xd_deref(arg_t *arg, asn1p_expr_t *ctx, asn1p_expr_t *te, asn1p_expr_t *term,
		const char *name,
		size_t namelen, const asn1p_ref_t *ref, xd_buf_t *x,
		const char *path, int depth) {
	char nm[128];
	asn1p_expr_type_e tt;
	asn1p_expr_t *f, *fterm, *as;
	asn1p_expr_t vctx;
	xv_t nv;
	int r, group_a = 0;
	const char *shown;

	if(depth >= XD_MAX_DEPTH)
		return xd_fail(path, "values refer to each other too deeply (a cycle?)");
	if(!ref) {
		if(namelen >= sizeof(nm))
			return xd_fail(path, "a name in the value is too long");
		memcpy(nm, name, namelen);
		nm[namelen] = '\0';
		shown = nm;
	} else {
		shown = asn1f_printable_reference(ref);
	}
	if(!ref && (f = xd_binding(nm))) {
		/* a dummy reference: the actual parameter (X.683 8.4) */
		if(!f->value)
			return xd_fail(path, "the actual parameter of `%s` is not a value", nm);
		if(!xv_from_dv(f->value, &nv, path)) return 0;
		if(nv.k == XV_REF && nv.ref->comp_count == 1
		   && (term->expr_type == ASN_BASIC_ENUMERATED
		       || term->expr_type == ASN_BASIC_INTEGER)) {
			/* may be an enumerator or a named number of the type */
			asn1p_expr_t *m;
			TQ_FOR(m, &(term->members), next) {
				if(m->Identifier && !strcmp(m->Identifier,
						nv.ref->components[0].name)) {
					nv.k = XV_IDENT;
					nv.p = m->Identifier;
					nv.e = nv.p + strlen(nv.p);
					break;
				}
			}
		}
		r = xd_conv(arg, f, term, &nv, x, path, depth + 1);
		xv_free(&nv);
		return r;
	}
	f = oid_lookup(arg, ctx, ref ? NULL : nm, ref, &tt);
	if(!f)
		return xd_fail(path, "`%s` is not the name of a value that can be found", shown);
	fterm = xd_terminal(arg, f);
	if(!fterm)
		return xd_fail(path, "the type of the value `%s` cannot be resolved", shown);
	/*
	 * The value must have a value mapping into the type it is used for
	 * (X.680 C.6.1). A scalar is converted as its own type, whose checks
	 * the fixer has made; a constructed one against the type here.
	 */
	as = f;
	if(fterm->expr_type != term->expr_type) {
		if(xd_is_group_a(term->expr_type) && xd_is_group_a(fterm->expr_type)) {
			group_a = 1;
			as = te;
		} else if(!xd_is_builtin(fterm->expr_type)
			|| !xd_is_builtin(term->expr_type)
			|| (xd_is_textual(fterm->expr_type)
				&& xd_is_textual(term->expr_type))) {
			/* some of these are one another with a tag (C.4.2) */
			return xd_fail(path, "the value `%s` is not of the type it "
				"is used for", shown);
		} else {
			return xd_fail_fatal(path, "`%s` is a value of %s, not of %s "
				"(X.680 14.9, C.6.1)", shown,
				ASN_EXPR_TYPE2STR(fterm->expr_type),
				ASN_EXPR_TYPE2STR(term->expr_type));
		}
	} else if(fterm != term && (xd_is_constructed4(term->expr_type)
			|| term->expr_type == ASN_CONSTR_CHOICE
			|| term->expr_type == ASN_BASIC_ENUMERATED)) {
		r = asn1c_same_type(arg, term, fterm);
		if(r == 0)
			return xd_fail_fatal(path, "the type of the value `%s` is not "
				"identical to the %s it is used for (X.680 C.4.1, C.6.1)",
				shown, ASN_EXPR_TYPE2STR(term->expr_type));
		if(r < 0)
			return xd_fail(path, "the value `%s` is not of the type it is "
				"used for", shown);
		if(term->expr_type != ASN_BASIC_ENUMERATED) as = te;
	} else if(xd_is_constructed4(term->expr_type)
			|| term->expr_type == ASN_CONSTR_CHOICE
			|| (term->expr_type & ASN_STRING_MASK)) {
		as = te;
	}
	if(!f->value)
		return xd_fail(path, "the value `%s` has no value", shown);
	if(!xv_from_dv(f->value, &nv, path)) return 0;
	if(group_a && nv.k == XV_STR
	   && !xd_group_a_chars(term->expr_type, &nv, path)) {
		xv_free(&nv);
		return 0;
	}
	/* the fixer does not look at every reference inside braces */
	if(term->expr_type == ASN_BASIC_INTEGER && nv.k == XV_INT
	   && !xd_int_in_range(te, nv.p, nv.e, 0, path)) {
		xv_free(&nv);
		return 0;
	}
	/*
	 * A value used for a type with a NamedBitList is written without its
	 * trailing 0 bits (X.680 22.7), whatever its own type keeps.
	 */
	if(term->expr_type == ASN_BASIC_BIT_STRING && nv.k == XV_BITS
	   && expr_elements_count(arg, term) > 0) {
		while(nv.nbits > 0 && !(nv.s[(nv.nbits - 1) >> 3]
				& (0x80 >> ((nv.nbits - 1) & 7))))
			nv.nbits--;
	}
	r = xd_conv(arg, xd_value_ctx(f, f->value, &vctx), as, &nv, x, path,
		depth + 1);
	xv_free(&nv);
	return r;
}

/* The XML element name of an element of a built-in type */
static int
xd_builtin_tag(asn1p_expr_type_e type, char *buf, size_t sz) {
	const char *s = ASN_EXPR_TYPE2STR(type);
	size_t i;
	if(!s) return 0;
	snprintf(buf, sz, "%s", s);
	for(i = 0; buf[i]; i++)
		if(buf[i] == ' ' || buf[i] == '-') buf[i] = '_';
	return 1;
}

/* The XML element name SET OF / SEQUENCE OF gives an element. */
static int
xd_elem_tag(arg_t *arg, asn1p_expr_t *el, char *buf, size_t sz) {
	if(element_identifier(el)) {
		snprintf(buf, sz, "%s", element_identifier(el));
		return 1;
	}
	if(el->expr_type == A1TC_REFERENCE && el->reference
	   && el->reference->comp_count
	   && el->reference->components[el->reference->comp_count - 1].name[0]
		== '&') {
		/*
		 * CL.&field: the name is that of the type written in the class
		 * (X.681 14.10). That of an open type (14.11) is left unknown.
		 */
		asn1p_expr_t *fe = WITH_MODULE_NAMESPACE(el->module, ns,
			asn1f_class_access_ex(arg->asn, el->module, ns, el,
				el->rhs_pspecs, el->reference));
		const asn1p_ref_t *r;
		if(fe && fe->expr_type == A1TC_CLASSFIELD_FTVFS)
			fe = TQ_FIRST(&fe->members);
		if(!fe) return 0;
		if(fe->meta_type == AMT_TYPEREF) {
			r = fe->reference;
			if(!r || !r->comp_count
			   || r->components[r->comp_count - 1].name[0] == '&')
				return 0;
			snprintf(buf, sz, "%s",
				r->components[r->comp_count - 1].name);
			return 1;
		}
		if(fe->meta_type != AMT_TYPE
		   || (fe->expr_type & ASN_CLASSFIELD_MASK)) return 0;
		return xd_builtin_tag(fe->expr_type, buf, sz);
	}
	if(el->expr_type == A1TC_REFERENCE) {
		asn1p_expr_t *f = WITH_MODULE_NAMESPACE(el->module, ns,
			asn1f_lookup_symbol_ex(arg->asn, ns, el, el->reference));
		if(!f || !f->Identifier) return 0;
		snprintf(buf, sz, "%s", f->Identifier);
		return 1;
	} else {
		return xd_builtin_tag(el->expr_type, buf, sz);
	}
}

/*
 * A member that the value omits but that has a DEFAULT of its own: the XER
 * decoder does not fill it, so its default is written into the document
 * (this is also where a default that is filled from itself shows up). A
 * default the generator cannot convert is left out: that member has no
 * callbacks and stays absent, which compares equal to its default.
 */
static int
xd_fill_default(arg_t *arg, asn1p_expr_t *m, xd_buf_t *x, const char *path,
		int depth) {
	xd_buf_t tmp = { NULL, 0, 0 };
	asn1p_expr_t *mt = xd_terminal(arg, m);
	int r;
	int fatal0 = xd_fatal;
	if(!m->marker.default_value || !mt)
		return 1;
	if(xd_is_constructed4(mt->expr_type)) {
		r = xd_default_xml(arg, m, &tmp);
		if(!r && xd_cycle) {
			free(tmp.b);
			xd_fatal = fatal0;
			return xd_fail(path, "filling the omitted member `%s` from its "
				"DEFAULT leads back to a DEFAULT being converted (a "
				"recursive type)", m->Identifier ? m->Identifier : "?");
		}
	} else {
		xv_t dv;
		char msg[sizeof(xd_msg)];
		memcpy(msg, xd_msg, sizeof(msg));
		r = xv_from_dv(m->marker.default_value, &dv, path)
		    && xd_conv(arg, m, m, &dv, &tmp, path, depth + 1);
		if(r) xv_free(&dv);
		if(!r) memcpy(xd_msg, msg, sizeof(msg));
	}
	if(r) {
		r = xd_puts(x, "<") && xd_puts(x, m->Identifier) && xd_puts(x, ">")
		 && xd_put(x, tmp.b ? tmp.b : "", tmp.n)
		 && xd_puts(x, "</") && xd_puts(x, m->Identifier) && xd_puts(x, ">");
		free(tmp.b);
		return r;
	}
	free(tmp.b);
	xd_fatal = fatal0;	/* that member's own DEFAULT is checked on its own */
	return 1;	/* not convertible: no callbacks for that member */
}

static int
xd_name_eq(const xd_range_t *r, const char *id) {
	size_t n = r->e - r->p;
	return id && strlen(id) == n && !memcmp(id, r->p, n);
}

/*
 * The members of a SEQUENCE or SET in the order of the XER document: the
 * members of a [[ ]] extension addition group are members of the type there
 * (X.693 17), the group is no element of its own. The "..." markers stay in
 * the list. *n is 0 when memory is out.
 */
static asn1p_expr_t **
xd_flat_members(const asn1p_expr_t *term, int *n) {
	asn1p_expr_t **a = NULL, **t;
	int cnt = 0, cap = 0;
	asn1p_expr_t *m, *gm;
	*n = 0;
	TQ_FOR(m, &(term->members), next) {
		/* the compiler may not have named the group yet */
		int group = asn1f_is_ext_group(m);
		for(gm = group ? TQ_FIRST(&(m->members)) : m; gm;
		    gm = group ? TQ_NEXT(gm, next) : NULL) {
			if(cnt == cap) {
				cap = cap ? cap * 2 : 16;
				t = realloc(a, cap * sizeof(*a));
				if(!t) { free(a); return NULL; }
				a = t;
			}
			a[cnt++] = gm;
		}
	}
	*n = cnt;
	if(!a) a = malloc(sizeof(*a));
	return a;
}

/*
 * A member of an open type, typed by a type field of a class under a
 * component relation constraint: v CL.&T ({Set}{@id}).
 */
static int
xd_open_member(const asn1p_expr_t *m) {
	return m->meta_type == AMT_TYPEREF && m->expr_type == A1TC_REFERENCE
		&& m->reference && m->reference->comp_count == 2
		&& m->reference->components[1].lex_type == RLT_AmpUppercase
		&& asn1p_get_component_relation_constraint(m->constraints);
}

/* The type which `name`, written in the module of `ctx`, stands for */
static asn1p_expr_t *
xd_type_named(arg_t *arg, asn1p_expr_t *ctx, const char *name) {
	asn1p_ref_t *ref = asn1p_ref_new(ctx->_lineno, ctx->module);
	asn1p_expr_t *f = NULL;

	if(ref && !asn1p_ref_add_component(ref, name, RLT_UNKNOWN)) {
		ref->module = NULL;
		f = WITH_MODULE_NAMESPACE(ctx->module, ns,
			asn1f_lookup_symbol_ex(arg->asn, ns, ctx, ref));
	}
	if(ref) asn1p_ref_free(ref);
	return f;
}

/* The XML text of the value of the identifier in a row of the table */
static int
xd_row_id(arg_t *arg, asn1p_expr_t *im, asn1p_expr_t *cell, xd_buf_t *x,
		const char *path, int depth) {
	xv_t v;
	int r;

	if(!cell || cell->meta_type != AMT_VALUE || !cell->value
	   || !xv_from_dv(cell->value, &v, path))
		return 0;
	r = xd_conv(arg, cell, im, &v, x, path, depth);
	xv_free(&v);
	return r;
}

/*
 * The value "Type : value" (X.681 14.6) of the open type member `m` of `term`.
 * The row of the object set is the one with the value that the identifier has
 * in this DEFAULT; Type must be the type of that row. The XML element of the
 * value is named after the type. Only a relation to one component of `term`
 * itself is converted.
 */
static int
xd_open(arg_t *arg, asn1p_expr_t *ctx, asn1p_expr_t *term, asn1p_expr_t *m,
		asn1p_expr_t **fm, int nf, const xd_range_t *nm,
		const xd_range_t *vt, int n, const xd_range_t *val,
		xd_buf_t *x, const char *path, int depth) {
	const asn1p_constraint_t *crc =
		asn1p_get_component_relation_constraint(m->constraints);
	asn1c_ioc_table_and_objset_t tao;
	asn1c_at_res_t at;
	asn1p_expr_t *im = NULL, *row_type = NULL;
	xd_buf_t want = { NULL, 0, 0 };
	xv_t v;
	arg_t a = *arg;
	ssize_t idcol, typecol;
	const char *p = val->p, *q = val->e, *colon;
	char type[128], tag[128], msg[300];
	size_t i, k;
	int fi, r, depth_b = 0, str = 0, bits = 0;

	for(colon = p; colon < q; colon++) {
		if(str) { str = *colon != '"'; continue; }
		if(bits) { bits = *colon != '\''; continue; }
		if(*colon == '"') str = 1;
		else if(*colon == '\'') bits = 1;
		else if(*colon == '{') depth_b++;
		else if(*colon == '}') depth_b--;
		else if(*colon == ':' && !depth_b) break;
	}
	if(colon == q)
		return xd_fail(path, "a value of an open type must be written "
			"Type : value");
	/* the type, its words one space apart */
	{
		const char *te = colon;
		xd_trim(&p, &te);
		for(k = 0; p < te && k + 1 < sizeof(type); p++) {
			if(!xd_is_ws(*p)) type[k++] = *p;
			else if(k && type[k - 1] != ' ') type[k++] = ' ';
		}
		type[k] = '\0';
		if(!k || p < te)
			return xd_fail(path, "the type of the open type value is not "
				"converted");
	}
	if(!crc || crc->el_count != 2 || crc->elements[1]->type != ACT_EL_VALUE
	   || crc->elements[1]->value->type != ATV_REFERENCED
	   || crc->elements[1]->value->value.reference->comp_count != 1
	   || asn1c_at_resolve(m,
		crc->elements[1]->value->value.reference->components[0].name,
		&at, msg, sizeof(msg)) < 0
	   || at.target != term || at.nlinks || strchr(at.id, '.'))
		return xd_fail(path, "an open type value is converted only when one "
			"component of the same type identifies its type");
	for(fi = 0; fi < nf; fi++)
		if(fm[fi]->Identifier && strlen(fm[fi]->Identifier) == at.idlen
		   && !memcmp(fm[fi]->Identifier, at.id, at.idlen))
			im = fm[fi];
	if(!im || !im->reference || im->reference->comp_count != 2)
		return xd_fail(path, "the identifier of the open type value is not "
			"found");
	a.expr = term;
	tao = asn1c_get_ioc_table_for_member(&a, m);
	if(!tao.ioct || !tao.ioct->rows)
		return xd_fail(path, "the object set of the open type value has no "
			"object");
	idcol = find_column_index(&a, &tao, im->reference->components[1].name);
	typecol = find_column_index(&a, &tao, m->reference->components[1].name);
	if(idcol < 0 || typecol < 0)
		return xd_fail(path, "the object set of the open type value has no "
			"column for it");

	/* the identifier: as written, else its own DEFAULT */
	for(i = 0; i < (size_t)n; i++)
		if(xd_name_eq(&nm[i], im->Identifier)) break;
	if(i < (size_t)n)
		r = xv_from_text(vt[i].p, vt[i].e, &v, path);
	else if(im->marker.default_value)
		r = xv_from_dv(im->marker.default_value, &v, path);
	else
		return xd_fail(path, "the identifier `%s` of the open type value is "
			"not given", im->Identifier);
	if(!r) return 0;
	r = xd_conv(arg, i < (size_t)n ? ctx : im, im, &v, &want, path, depth + 1);
	xv_free(&v);
	if(!r) goto failed;

	for(i = 0; i < tao.ioct->rows; i++) {
		asn1p_expr_t *cell = tao.ioct->row[i]->column[idcol].value;
		asn1p_expr_t *t = tao.ioct->row[i]->column[typecol].value;
		xd_buf_t got = { NULL, 0, 0 };
		int same;
		if(!cell) continue;
		if(!xd_row_id(arg, im, cell, &got, path, depth + 1)) {
			free(got.b);
			goto failed;
		}
		same = got.n == want.n && !memcmp(got.b ? got.b : "",
			want.b ? want.b : "", got.n);
		free(got.b);
		if(!same) continue;
		if(!t || (row_type && !asn1c_open_type_same(arg->asn, row_type, t))) {
			xd_fail(path, "the identifier selects no one type");
			goto failed;
		}
		row_type = t;
	}
	free(want.b);
	want.b = NULL;
	if(!row_type)
		return xd_fail(path, "no object of the set has the identifier of the "
			"open type value");

	if(row_type->expr_type == A1TC_REFERENCE) {
		asn1p_expr_t *named, *written;
		if(!row_type->reference || row_type->reference->comp_count != 1
		   || row_type->rhs_pspecs || strchr(type, ' ')
		   || !(named = WITH_MODULE_NAMESPACE(row_type->module, ns,
			asn1f_lookup_symbol_ex(arg->asn, ns, row_type,
				row_type->reference)))
		   || !(written = xd_type_named(arg, ctx, type))
		   || named != written)
			return xd_fail(path, "`%s` is not the type that the identifier "
				"selects", type);
		snprintf(tag, sizeof(tag), "%s", type);
	} else {
		const char *s = ASN_EXPR_TYPE2STR(row_type->expr_type);
		if(!s || strcmp(s, type) || (row_type->expr_type & ASN_CONSTR_MASK)
		   || row_type->expr_type == ASN_BASIC_ENUMERATED)
			return xd_fail(path, "`%s` is not a type that is converted for "
				"the identifier", type);
		snprintf(tag, sizeof(tag), "%s", s);
		for(k = 0; tag[k]; k++)
			if(tag[k] == ' ' || tag[k] == '-') tag[k] = '_';
	}

	p = colon + 1;
	if(!xv_from_text(p, q, &v, path)) return 0;
	r = xd_puts(x, "<") && xd_puts(x, tag) && xd_puts(x, ">")
		&& xd_conv(arg, ctx, row_type, &v, x, path, depth + 1)
		&& xd_puts(x, "</") && xd_puts(x, tag) && xd_puts(x, ">");
	xv_free(&v);
	return r;
failed:
	free(want.b);
	return 0;
}

static int
xd_seq(arg_t *arg, asn1p_expr_t *ctx, asn1p_expr_t *term, xv_t *v, xd_buf_t *x,
		const char *path, int depth, int is_set) {
	xd_range_t *el = NULL;
	xd_range_t *nm = NULL, *vt = NULL;
	char *used = NULL;
	asn1p_expr_t *m;
	asn1p_expr_t **fm = NULL;
	int nf = 0, fi;
	int n = 0, i, gi = 0, ext = 0, ok = 0;
	char sub[320];

	if(!xd_split(v->p, v->e, &el, &n, path)) return 0;
	fm = xd_flat_members(term, &nf);
	if(!fm) { free(el); return xd_fail(path, "out of memory"); }
	nm = calloc(n + 1, sizeof(*nm));
	vt = calloc(n + 1, sizeof(*vt));
	used = calloc(n + 1, 1);
	if(!nm || !vt || !used) { xd_fail(path, "out of memory"); goto out; }
	for(i = 0; i < n; i++) {
		const char *p = el[i].p, *q = p;
		if(!(*p >= 'a' && *p <= 'z'))
			{ xd_fail(path, "`%.*s` does not start with a member name",
				(int)(el[i].e - p > 20 ? 20 : el[i].e - p), p); goto out; }
		while(q < el[i].e && xd_is_idc(*q)) q++;
		nm[i].p = p; nm[i].e = q;
		vt[i].p = q; vt[i].e = el[i].e;
		xd_trim(&vt[i].p, &vt[i].e);
		if(vt[i].p == vt[i].e)
			{ xd_fail(path, "member `%.*s` has no value", (int)(q - p), p); goto out; }
		if(*vt[i].p == ':')
			{ xd_fail(path, "member `%.*s`: `:` marks a CHOICE value, which is not "
				"converted", (int)(q - p), p); goto out; }
	}
	/* Name every unknown or repeated identifier before judging the members. */
	for(i = 0; i < n; i++) {
		int known = 0, j;
		for(fi = 0; fi < nf; fi++)
			if(fm[fi]->Identifier && xd_name_eq(&nm[i], fm[fi]->Identifier)) known = 1;
		if(!known) {
			xd_fail_fatal(path, "`%.*s` is not a member of the type "
				"(X.680 25.20, 27.9)",
				(int)(nm[i].e - nm[i].p), nm[i].p);
			goto out;
		}
		for(j = 0; j < i; j++) {
			if((nm[j].e - nm[j].p) == (nm[i].e - nm[i].p)
			&& memcmp(nm[j].p, nm[i].p, nm[i].e - nm[i].p) == 0) {
				xd_fail(path, "member `%.*s` is given twice",
					(int)(nm[i].e - nm[i].p), nm[i].p);
				goto out;
			}
		}
	}
	for(fi = 0; fi < nf; fi++) {
		int idx = -1;
		size_t pl;
		m = fm[fi];
		if(m->expr_type == A1TC_EXTENSIBLE) { ext++; continue; }
		if(!m->Identifier || m->expr_type == A1TC_COMPONENTS_OF) {
			xd_fail(path, "the type has an extension addition group or "
				"COMPONENTS OF, which is not converted");
			goto out;
		}
		if(is_set) {
			for(i = 0; i < n; i++)
				if(xd_name_eq(&nm[i], m->Identifier)) {
					if(idx >= 0) {
						xd_fail(path, "member `%s` is given twice", m->Identifier);
						goto out;
					}
					idx = i;
				}
		} else if(gi < n && xd_name_eq(&nm[gi], m->Identifier)) {
			idx = gi++;
		}
		if(idx >= 0) {
			xv_t mv;
			int r;
			used[idx] = 1;
			pl = snprintf(sub, sizeof(sub), "%s.%s", path, m->Identifier);
			(void)pl;
			if(xd_open_member(m)) {
				/* what is not converted here leaves the DEFAULT out,
				 * with a warning, and refuses nothing */
				int fatal = xd_fatal;
				if(!xd_puts(x, "<") || !xd_puts(x, m->Identifier)
				   || !xd_puts(x, ">")
				   || !xd_open(arg, ctx, term, m, fm, nf, nm, vt, n,
						&vt[idx], x, sub, depth)
				   || !xd_puts(x, "</") || !xd_puts(x, m->Identifier)
				   || !xd_puts(x, ">")) {
					xd_fatal = fatal;
					goto out;
				}
				continue;
			}
			if(!xv_from_text(vt[idx].p, vt[idx].e, &mv, sub)) goto out;
			if(!xd_puts(x, "<") || !xd_puts(x, m->Identifier) || !xd_puts(x, ">")) {
				xv_free(&mv);
				goto out;
			}
			r = xd_conv(arg, ctx, m, &mv, x, sub, depth + 1);
			xv_free(&mv);
			if(!r) goto out;
			if(!xd_puts(x, "</") || !xd_puts(x, m->Identifier) || !xd_puts(x, ">"))
				goto out;
		} else {
			if(!is_set) {
				/* given, but not at this position: it came later */
				for(i = gi; i < n; i++)
					if(xd_name_eq(&nm[i], m->Identifier)) {
						xd_fail(path, "member `%s` is given out of order",
							m->Identifier);
						goto out;
					}
			}
			/* a [[ ]] group is all there or all absent (X.680 25.9.1) */
			if(m->parent_expr && asn1f_is_ext_group(m->parent_expr)
			   && (m->marker.flags & EM_OPTIONAL) != EM_OPTIONAL
			   && !m->marker.default_value) {
				asn1p_expr_t *gm;
				TQ_FOR(gm, &(m->parent_expr->members), next) {
					for(i = 0; i < n; i++)
						if(gm->Identifier && xd_name_eq(&nm[i], gm->Identifier)) {
							xd_fail(path, "the required member `%s` of the "
								"extension addition group is not given, but "
								"`%s` of the group is", m->Identifier,
								gm->Identifier);
							goto out;
						}
				}
			}
			/* EM_OPTIONAL is also set for DEFAULT (EM_DEFAULT includes it) */
			if(!(ext == 1) && (m->marker.flags & EM_OPTIONAL) != EM_OPTIONAL
			&& !m->marker.default_value) {
				xd_missing = 1;
				xd_fail(path, "the required member `%s` is not given", m->Identifier);
				goto out;
			}
			snprintf(sub, sizeof(sub), "%s.%s", path, m->Identifier);
			if(!xd_fill_default(arg, m, x, sub, depth)) goto out;
		}
	}
	for(i = 0; i < n; i++) {
		if(used[i]) continue;
		{
			int known = 0;
			for(fi = 0; fi < nf; fi++)
				if(fm[fi]->Identifier && xd_name_eq(&nm[i], fm[fi]->Identifier)) known = 1;
			if(known)
				xd_fail(path, "member `%.*s` is %s", (int)(nm[i].e - nm[i].p),
					nm[i].p, "given out of order or twice");
			else
				xd_fail_fatal(path, "`%.*s` is not a member of the type "
					"(X.680 25.20, 27.9)",
					(int)(nm[i].e - nm[i].p), nm[i].p);
		}
		goto out;
	}
	ok = 1;
out:
	free(el); free(nm); free(vt); free(used); free(fm);
	return ok;
}

static int xd_canonical;	/* write a SET OF with its elements sorted */
static int xd_mark;	/* write a base 2 REAL value with its mark (XD_BASE2_MARK) */
static int xd_mark_soft;	/* ... only in a REAL_t (-fwide-types): the DEFAULT of a constructed type */

/*
 * A text of a REAL base 10 value in a form that is the same for one value
 * (X.680 21.3, 21.8): 0, 0.0 and 0e5 are one, 1.50 and 15e-1 and 0.15E1 are
 * one: "[-]d.dddEx", the zeros of the mantissa that do not count dropped, and
 * "0" or "-0", of any length. Malloc'ed; NULL if the text is no realnumber.
 */
#define XD_BASE2_MARK "~b2"	/* a base 2 value, written by { mantissa .. } */
static char *
xd_real_canon(const char *t, size_t n) {
	char *dg = NULL, *ex = NULL, *out;
	size_t nd, o = 0;
	int neg;

	if(!asn1p_value_real_split(t, n, &neg, &dg, &nd, &ex)) return NULL;
	if(!nd) {
		free(dg); free(ex);
		return strdup(neg ? "-0" : "0");
	}
	out = malloc(nd + strlen(ex) + 8);
	if(out) {
		if(neg) out[o++] = '-';
		out[o++] = dg[0];
		out[o++] = '.';
		memcpy(out + o, dg + 1, nd - 1);
		o += nd - 1;
		sprintf(out + o, "E%s", ex);
	}
	free(dg);
	free(ex);
	return out;
}

static int
xd_cmp_buf(const void *pa, const void *pb) {
	const xd_buf_t *a = pa, *b = pb;
	size_t n = a->n < b->n ? a->n : b->n;
	int c = n ? memcmp(a->b, b->b, n) : 0;
	if(c) return c;
	return a->n < b->n ? -1 : a->n > b->n;
}

/*
 * The text of an element of "{ ... }" as a NamedValue "identifier Value"
 * (X.680 26.3): the start of the Value and the end of the identifier in *ne,
 * else NULL. "identifier : value" is a CHOICE value.
 */
static const char *
xd_named_value(const xd_range_t *r, const char **ne) {
	const char *q = r->p, *w;
	if(!(q < r->e && *q >= 'a' && *q <= 'z')) return NULL;
	while(q < r->e && xd_is_idc(*q)) q++;
	for(w = q; w < r->e && xd_is_ws(*w); w++);
	if(w == r->e || *w == ':') return NULL;
	if(w == q && *w != '{' && *w != '"' && *w != '\'') return NULL;
	*ne = q;
	return w;
}

/*
 * The elements of a SequenceOfValue or SetOfValue are all Values or all
 * NamedValues of the element's identifier (X.680 26.3, 26.11, 26.12, 28).
 * The NamedValues are cut to their Values.
 */
static int
xd_seqof_names(const asn1p_expr_t *el, xd_range_t *rg, int n,
		const char *path) {
	const char *id = element_identifier(el);
	int i, named = 0;
	for(i = 0; i < n; i++) {
		const char *ne, *w = xd_named_value(&rg[i], &ne);
		xd_range_t nm;
		if(!w) continue;
		nm.p = rg[i].p;
		nm.e = ne;
		if(!id || !xd_name_eq(&nm, id)) {
			/* "name { .. }" may be a reference with parameters */
			if(*w == '{') continue;
			return xd_fail_fatal(path, "`%.*s` is not the identifier of the "
				"element type (X.680 26.11, 26.12)",
				(int)(nm.e - nm.p), nm.p);
		}
		rg[i].p = w;
		named++;
	}
	if(named && named != n)
		return xd_fail_fatal(path, "the elements are all values or all "
			"named values (X.680 26.3)");
	return 1;
}

static int
xd_seqof(arg_t *arg, asn1p_expr_t *ctx, asn1p_expr_t *term, asn1p_expr_t *te,
		xv_t *v, xd_buf_t *x, const char *path, int depth) {
	asn1p_expr_t *el = TQ_FIRST(&(term->members));
	xd_range_t *rg = NULL;
	xd_buf_t *eb = NULL;
	int n = 0, i, valuelist, ok = 0;
	int canon = xd_canonical && term->expr_type == ASN_CONSTR_SET_OF;
	char tag[160], sub[320];
	asn1p_expr_t *elt;

	if(!el || el->expr_type == A1TC_EXTENSIBLE) return xd_fail(path, "no element type");
	elt = xd_terminal(arg, el);
	if(!elt) return xd_fail(path, "the element type cannot be resolved");
	valuelist = (elt->expr_type == ASN_BASIC_BOOLEAN
		  || elt->expr_type == ASN_BASIC_ENUMERATED
		  || elt->expr_type == ASN_BASIC_NULL
		  || elt->expr_type == ASN_CONSTR_CHOICE);	/* X.680 25.5 */
	if(!valuelist || elt->expr_type == ASN_BASIC_NULL) {
		if(!xd_elem_tag(arg, el, tag, sizeof(tag)))
			return xd_fail(path, "the XML name of the elements is not known");
	}
	if(v->k == XV_NUMS) n = v->nnums;
	else if(!xd_split(v->p, v->e, &rg, &n, path)) return 0;
	if(rg && !xd_seqof_names(el, rg, n, path)) {
		free(rg);
		return 0;
	}
	/* the unit of the SIZE is the component value (X.680 51.5.4) */
	if(!xd_size_in_range(te, (asn1c_integer_t)n, NULL, 0, 0, path)) {
		free(rg);
		return 0;
	}
	if(canon) {
		eb = calloc(n + 1, sizeof(*eb));
		if(!eb) { free(rg); return xd_fail(path, "out of memory"); }
	}
	for(i = 0; i < n; i++) {
		xv_t ev;
		xd_buf_t *ox = canon ? &eb[i] : x;
		size_t before = x->n;
		int r;
		const char *name = element_identifier(el)
			? element_identifier(el) : tag;
		snprintf(sub, sizeof(sub), "%s[%d]", path, i);
		if(v->k == XV_NUMS) {
			memset(&ev, 0, sizeof(ev));
			ev.k = XV_INT;
			snprintf(ev.num, sizeof(ev.num), "%ld", v->nums[i]);
			ev.p = ev.num;
			ev.e = ev.num + strlen(ev.num);
		} else if(!xv_from_text(rg[i].p, rg[i].e, &ev, sub)) goto out;
		if(!valuelist) {
			if(!xd_puts(ox, "<") || !xd_puts(ox, name) || !xd_puts(ox, ">")) {
				xv_free(&ev); goto out;
			}
		}
		before = ox->n;
		r = xd_conv(arg, ctx, el, &ev, ox, sub, depth + 1);
		xv_free(&ev);
		if(!r) goto out;
		if(!valuelist) {
			if(!xd_puts(ox, "</") || !xd_puts(ox, name) || !xd_puts(ox, ">")) goto out;
		} else if(ox->n == before) {
			if(!xd_puts(ox, "<") || !xd_puts(ox, tag) || !xd_puts(ox, "/>")) goto out;
		}
	}
	if(canon) {
		qsort(eb, n, sizeof(*eb), xd_cmp_buf);
		for(i = 0; i < n; i++)
			if(!xd_put(x, eb[i].b ? eb[i].b : "", eb[i].n)) goto out;
	}
	ok = 1;
out:
	if(eb) {
		for(i = 0; i < n; i++) free(eb[i].b);
		free(eb);
	}
	free(rg);
	return ok;
}

static int
xd_text(xd_buf_t *x, const uint8_t *s, size_t n, int allow8, const char *path) {
	size_t i;
	for(i = 0; i < n; i++) {
		uint8_t c = s[i];
		const char *r = NULL;
		if(c == '&') r = "&amp;";
		else if(c == '<') r = "&lt;";
		else if(c == '>') r = "&gt;";
		else if((c < 0x20 && c != '\t' && c != '\n') || c == 0x7f
			|| (c >= 0x80 && !allow8))
			return xd_fail(path, "the string holds a character (0x%02x) that the "
				"generator does not write into XER", c);
		if(r) { if(!xd_puts(x, r)) return 0; }
		else if(!xd_put(x, (const char *)&c, 1)) return 0;
	}
	return 1;
}

/* Whether p..e is the name of a value which can be found from ctx */
static int
xd_names_value(arg_t *arg, asn1p_expr_t *ctx, const char *p, const char *e) {
	char nm[128];
	asn1p_expr_type_e tt;
	if((size_t)(e - p) >= sizeof(nm)) return 0;
	memcpy(nm, p, e - p);
	nm[e - p] = '\0';
	return oid_lookup(arg, ctx, nm, NULL, &tt) != NULL;
}

/*
 * The mantissa, base or exponent of a REAL value may be a reference to an
 * INTEGER value (X.680 21.5, 21.6). Returns the number's text, malloc()ed:
 * a copy of p..e if that is no name. NULL with a message on failure.
 */
static char *
xd_real_part(arg_t *arg, asn1p_expr_t *ctx, const char *p, const char *e,
		const char *path) {
	asn1p_expr_t *f;
	asn1p_expr_type_e tt;
	char nm[128];
	const char *q = p;
	int depth;
	char *r;

	if(p < e && *p >= 'a' && *p <= 'z')
		while(q < e && xd_is_idc(*q)) q++;
	if(p == e || q != e) {
		r = malloc((size_t)(e - p) + 1);
		if(!r) { xd_fail(path, "out of memory"); return NULL; }
		memcpy(r, p, e - p);
		r[e - p] = '\0';
		return r;
	}
	if((size_t)(e - p) >= sizeof(nm)) {
		xd_fail(path, "a name in the value is too long");
		return NULL;
	}
	memcpy(nm, p, e - p);
	nm[e - p] = '\0';
	f = oid_lookup(arg, ctx, nm, NULL, &tt);
	for(depth = 0; f && tt == ASN_BASIC_INTEGER && f->value
			&& f->value->type == ATV_REFERENCED && depth < XD_MAX_DEPTH;
			depth++)
		f = oid_lookup(arg, f, NULL, f->value->value.reference, &tt);
	if(!f || tt != ASN_BASIC_INTEGER || !f->value
	   || f->value->type != ATV_INTEGER) {
		xd_fail_fatal(path, "`%s` in the REAL value is not the name of an "
			"INTEGER value (X.680 21.5, 21.6)", nm);
		return NULL;
	}
	r = strdup(asn1p_itoa(f->value->value.v_integer));
	if(!r) xd_fail(path, "out of memory");
	return r;
}

/*
 * The value { mantissa M, base B, exponent E } of a REAL (X.680 21.7), written
 * into x. The texts of M and E and the text written have any length.
 */
static int
xd_real_braces(arg_t *arg, asn1p_expr_t *ctx, asn1p_expr_t *te,
		asn1p_expr_t *term, xv_t *v, xd_buf_t *x, const char *path) {
	xd_range_t *el = NULL;
	int cnt = 0, i, have_m = 0, have_b = 0, have_e = 0, rc = 0;
	char *mt = NULL, *ex = NULL, *exn = NULL, *dtext = NULL, *tmp = NULL;
	char *rb = NULL, *cn;
	char small[48];
	int base = 0, wide, digits10 = 0, b2wide = 0, b2exact = 0, mark;
	double d, m;
	char *endp = NULL;
	long long e10;
	size_t mlen;

	if(!xd_split(v->p, v->e, &el, &cnt, path)) return 0;
	for(i = 0; i < cnt; i++) {
		const char *p = el[i].p, *q = p, *e = el[i].e;
		xd_range_t nm;
		while(q < e && xd_is_idc(*q)) q++;
		nm.p = p; nm.e = q;
		while(q < e && xd_is_ws(*q)) q++;
		if(xd_name_eq(&nm, "mantissa") && !mt) {
			mt = xd_real_part(arg, ctx, q, e, path);
			if(!mt) goto out;
			have_m++;
		} else if(xd_name_eq(&nm, "exponent") && !ex) {
			ex = xd_real_part(arg, ctx, q, e, path);
			if(!ex) goto out;
			have_e++;
		} else {
			char *bs = xd_name_eq(&nm, "base")
				? xd_real_part(arg, ctx, q, e, path) : NULL;
			if(bs && !strcmp(bs, "2")) {
				base = 2; have_b++;
			} else if(bs && !strcmp(bs, "10")) {
				base = 10; have_b++;
			} else {
				free(bs);
				xd_fail(path, "a REAL value in braces is "
					"{ mantissa M, base 2 or 10, exponent E }");
				goto out;
			}
			free(bs);
		}
	}
	if(have_m != 1 || have_b != 1 || have_e != 1) {
		xd_fail(path, "a REAL value in braces is "
			"{ mantissa M, base 2 or 10, exponent E }");
		goto out;
	}
	wide = (arg->flags & A1C_USE_WIDE_TYPES)
		&& asn1c_REAL_storage(arg, term) == RL_NOTFIT;
	m = strtod(mt, &endp);
	mlen = strlen(mt);
	/* the exponent as the text of an integer of any length */
	exn = asn1p_value_decimal_add(ex, 0);
	if(!*mt || *endp || !exn) {
		xd_fail(path, "the mantissa or the exponent of "
			"the REAL value is not a number");
		goto out;
	}
	e10 = strlen(exn) <= 18 ? strtoll(exn, NULL, 10)
		: (*exn == '-' ? -1000000000LL : 1000000000LL);
	/*
	 * -fwide-types: a base 10 value is its digits, so M and E are kept as
	 * written even beyond a double (X.680 21.3)
	 */
	digits10 = base == 10 && xd_is_plain_integer(mt) && wide;
	mark = xd_mark && (!xd_mark_soft || wide);
	b2wide = base == 2 && mark && wide && xd_is_plain_integer(mt);
	if(base == 2) {
		/* the generated code holds an exponent of 2^61 at the most */
		long long e2;
		if(!asn1p_real2_exponent_i64(exn, &e2)) {
			xd_fail_fatal(path, "the exponent of the base 2 REAL value is "
				"beyond 2^61 (about 2.3E18), more than the generated code "
				"holds");
			goto out;
		}
		e10 = e2;
	}
	if(base == 2 && mark) {
		/*
		 * the base 2 value is kept by its content octets in the mark: it
		 * needs a REAL_t (a double has no base) and an integer mantissa
		 */
		if(!wide) {
			xd_fail(path, "a REAL value written in base "
				"2 is a different value than the base 10 value "
				"of the same number (X.680 21.3 NOTE), and a "
				"REAL held as a C double has no base: use "
				"-fwide-types");
			goto out;
		}
		if(!xd_is_plain_integer(mt)) {
			xd_fail(path, "the mantissa of a base 2 REAL "
				"value is an integer (X.680 21.7)");
			goto out;
		}
	}
	if(base == 2) {
		long long k;
		d = m;
		for(k = 0; k < e10 && d != 0.0 && d <= 1.7976931348623157e308
		           && d >= -1.7976931348623157e308; k++)
			d *= 2.0;
		for(k = 0; k > e10 && d != 0.0; k--)
			d /= 2.0;
		if(b2wide) {
			/*
			 * M x 2^E exactly, beyond a double too: the subtype is
			 * judged by M and E (any exponent), the double is the one
			 * next to it (as the DEFAULT of a scalar is, X.680 21.3)
			 */
			int bey = asn1p_real2_to_double(mt, exn, &d);
			if(bey == 2) {
				xd_fail_fatal(path, "the base 2 REAL value is out of "
					"the range the compiler handles");
				goto out;
			}
			if(mlen > 15 || bey || e10 > 900 || e10 < -900)
				b2exact = 1;
		}
	} else {
		tmp = malloc(mlen + strlen(exn) + 4);
		if(!tmp) { xd_fail(path, "out of memory"); goto out; }
		sprintf(tmp, "%sE%s", mt, digits10 ? exn : asn1p_itoa(e10));
		d = strtod(tmp, NULL);
		if(digits10) {
			double dn = d;
			d = asn1p_value_real_clamp(tmp, d);
			if(d != dn) {
				dtext = tmp;
				tmp = NULL;
			}
		}
	}
	if(d != d || d > 1.7976931348623157e308 || d < -1.7976931348623157e308
	   || (d == 0.0 && strtod(mt, NULL) != 0.0)) {
		if(base == 2)
			xd_fail_fatal(path, "the base 2 REAL value is not a C double, "
				"and the DEFAULT of a constructed type is kept as XER text, "
				"which holds no base (X.680 21.8)");
		else
			xd_fail_fatal(path, "the REAL value is out of the range of a "
				"double; -fwide-types holds it");
		goto out;
	}
	if(b2exact) {
		if(!xd_real_in_range_b2(te, d, mt, exn, path)) goto out;
	} else if(!xd_real_in_range_text(te, d, dtext, path)) goto out;
	if(base == 10 && d != 0.0 && xd_is_plain_integer(mt)) {
		/*
		 * the base 10 value is its digits, not those of the double
		 * (X.680 21.3, 21.8): M and E as written
		 */
		rb = malloc(mlen + strlen(exn) + 4);
		if(rb) sprintf(rb, "%sE%s", mt, exn);
	} else {
		xd_real_text(d, small, sizeof(small));
		rb = strdup(small);
	}
	if(!rb) { xd_fail(path, "out of memory"); goto out; }
	if(xd_canonical) {
		/* base 2 and base 10 are two values (X.680 21.3 NOTE) */
		cn = xd_real_canon(rb, strlen(rb));
		if(cn) { free(rb); rb = cn; }
	}
	if(mark && base == 2 && d != 0.0) {
		/* the mark and the content octets, in hex (exact) */
		uint8_t *oct = NULL;
		size_t no = real_content_octets_base2(mt, e10, &oct), k;
		char *r2 = oct && no ? malloc(strlen(rb) + 3 + 2 * no + 1) : NULL;
		if(!r2) {
			free(oct);
			xd_fail(path, "the base 2 REAL value is too long "
				"for the table of an identifier");
			goto out;
		}
		sprintf(r2, "%s%s", rb, XD_BASE2_MARK);
		for(k = 0; k < no; k++)
			sprintf(r2 + strlen(r2), "%02X", oct[k]);
		free(oct);
		free(rb);
		rb = r2;
	}
	rc = xd_puts(x, rb);
out:
	free(el); free(mt); free(ex); free(exn); free(dtext); free(tmp); free(rb);
	return rc;
}

/*
 * "{ a, b }", a value of a BIT STRING with a NamedBitList: ones at the named
 * positions and no trailing 0 bits (X.680 22.9, 22.13, 22.7).
 */
static int
xd_named_bits(asn1p_expr_t *term, const xv_t *v, xd_buf_t *x,
		const char *path) {
	xd_range_t *el = NULL;
	asn1p_expr_t *m;
	asn1c_integer_t *bit, size = 0, i;
	int n = 0, k, ok = 1;

	if(!xd_split(v->p, v->e, &el, &n, path)) return 0;
	bit = calloc(n + 1, sizeof(*bit));
	if(!bit) { free(el); return xd_fail(path, "out of memory"); }
	for(k = 0; k < n && ok; k++) {
		TQ_FOR(m, &(term->members), next) {
			if(m->expr_type == A1TC_UNIVERVAL && m->Identifier
			   && m->value && m->value->type == ATV_INTEGER
			   && xd_name_eq(&el[k], m->Identifier))
				break;
		}
		if(!m || m->value->value.v_integer < 0
		   || m->value->value.v_integer > 65535) {
			ok = xd_fail(path, "`%.*s` is not the name of a bit of the "
				"type", (int)(el[k].e - el[k].p), el[k].p);
			break;
		}
		bit[k] = m->value->value.v_integer;
		if(bit[k] >= size) size = bit[k] + 1;
	}
	/* trailing 0 bits make up any SIZE (X.680 22.7): none is checked */
	for(i = 0; i < size && ok; i++) {
		for(k = 0; k < n && bit[k] != i; k++) ;
		ok = xd_puts(x, k < n ? "1" : "0");
	}
	free(bit);
	free(el);
	return ok;
}

static int
xd_conv1(arg_t *arg, asn1p_expr_t *ctx, asn1p_expr_t *te, xv_t *v, xd_buf_t *x,
		const char *path, int depth) {
	asn1p_expr_t *term = xd_terminal(arg, te);
	asn1p_expr_type_e t;
	asn1p_expr_t *m;
	char buf[96];

	if(depth > XD_MAX_DEPTH)
		return xd_fail(path, "the value is nested deeper than %d levels (a cycle?)",
			XD_MAX_DEPTH);
	if(!term) return xd_fail(path, "the type cannot be resolved");
	t = term->expr_type;

	if(v->k == XV_REF && v->ref->comp_count == 1
	   && (t == ASN_BASIC_ENUMERATED || t == ASN_BASIC_INTEGER)) {
		/* an enumerator or a named number of the type, as the value of
		 * a CHOICE alternative is parsed (X.680 19.9, 20.8) */
		TQ_FOR(m, &(term->members), next) {
			if(m->expr_type == A1TC_UNIVERVAL && m->Identifier
			   && !strcmp(m->Identifier, v->ref->components[0].name)) {
				v->k = XV_IDENT;
				v->p = m->Identifier;
				v->e = v->p + strlen(v->p);
				break;
			}
		}
	}

	if(v->k == XV_REF)
		return xd_deref(arg, ctx, te, term, NULL, 0, v->ref, x, path, depth);

	if(v->k == XV_REAL && t != ASN_BASIC_REAL) {
		/* X.680 21.6: a realnumber is a value of the REAL type only */
		return xd_fail_fatal(path, "`%.*s` is a REAL value, not a value of "
			"the type %s (X.680 19.9, 21.6)", (int)(v->e - v->p), v->p,
			ASN_EXPR_TYPE2STR(t) ? ASN_EXPR_TYPE2STR(t) : "of the member");
	}

	switch(t) {
	case ASN_BASIC_BOOLEAN:
		if(v->k == XV_TRUE) return xd_puts(x, "<true/>");
		if(v->k == XV_FALSE) return xd_puts(x, "<false/>");
		if(v->k == XV_IDENT)
			return xd_deref(arg, ctx, te, term, v->p, v->e - v->p, NULL, x, path, depth);
		return xd_fail_fatal(path, "a BOOLEAN value must be TRUE or FALSE "
			"(X.680 18.2)");
	case ASN_BASIC_NULL:
		if(v->k == XV_NULL) return 1;
		if(v->k == XV_IDENT)
			return xd_deref(arg, ctx, te, term, v->p, v->e - v->p, NULL, x, path, depth);
		return xd_fail_fatal(path, "a NULL value must be NULL (X.680 24.3)");
	case ASN_BASIC_INTEGER:
		if(v->k == XV_INT) {
			if(!xd_int_in_range(te, v->p, v->e, 0, path)) return 0;
			return xd_put(x, v->p, v->e - v->p);
		}
		if(v->k == XV_IDENT) {
			TQ_FOR(m, &(term->members), next) {
				if(m->expr_type == A1TC_UNIVERVAL && m->Identifier
				   && xd_name_eq(&(xd_range_t){ v->p, v->e }, m->Identifier)
				   && m->value && m->value->type == ATV_INTEGER) {
					if(!xd_int_in_range(te, NULL, NULL,
							m->value->value.v_integer, path))
						return 0;
					return xd_puts(x, asn1p_itoa(m->value->value.v_integer));
				}
			}
			return xd_deref(arg, ctx, te, term, v->p, v->e - v->p, NULL, x, path, depth);
		}
		return xd_fail_fatal(path, "an INTEGER value must be a number or a name "
			"(X.680 19.9)");
	case ASN_BASIC_ENUMERATED:
		if(v->k == XV_INT && v->lit)
			/* the value of an enumerated type is an identifier */
			return xd_fail_fatal(path, "the number %.*s is not a value of an "
				"ENUMERATED type: it must be an enumerator name (X.680 20.8)",
				(int)(v->e - v->p), v->p);
		if(v->k == XV_INT) {
			/* A DEFAULT the parser resolved to the enumerator's number */
			TQ_FOR(m, &(term->members), next) {
				if(m->expr_type == A1TC_UNIVERVAL && m->Identifier && m->value
				   && m->value->type == ATV_INTEGER
				   && !strncmp(asn1p_itoa(m->value->value.v_integer), v->p,
						v->e - v->p)
				   && strlen(asn1p_itoa(m->value->value.v_integer))
						== (size_t)(v->e - v->p))
					return xd_puts(x, "<") && xd_puts(x, m->Identifier)
						&& xd_puts(x, "/>");
			}
			return xd_fail_fatal(path, "no enumerator has the value %.*s",
				(int)(v->e - v->p), v->p);
		}
		if(v->k == XV_IDENT) {
			TQ_FOR(m, &(term->members), next) {
				if(m->expr_type == A1TC_UNIVERVAL && m->Identifier
				   && xd_name_eq(&(xd_range_t){ v->p, v->e }, m->Identifier)) {
					return xd_puts(x, "<") && xd_puts(x, m->Identifier)
						&& xd_puts(x, "/>");
				}
			}
			/* else a reference to a value (X.680 14.9) */
			if(xd_actuals || xd_names_value(arg, ctx, v->p, v->e))
				return xd_deref(arg, ctx, te, term, v->p, v->e - v->p, NULL, x,
						path, depth);
			return xd_fail_fatal(path, "`%.*s` is not an enumerator of the type",
				(int)(v->e - v->p), v->p);
		}
		return xd_fail_fatal(path, "an ENUMERATED value must be an enumerator "
			"name (X.680 20.4)");
	case ASN_BASIC_REAL: {
		if((arg->flags & A1C_USE_WIDE_TYPES)
		   && asn1c_REAL_storage(arg, te) == RL_NOTFIT)
			xd_wide_real = 1;
		/* X.693 8.3.? / REAL_decode_xer(): a number's text, or an element */
		size_t n = v->e - v->p;
		if(v->k == XV_IDENT)
			return xd_deref(arg, ctx, te, term, v->p, v->e - v->p, NULL, x, path, depth);
		if(v->k == XV_INT || v->k == XV_REAL) {
			char *tmp;
			if(v->k == XV_REAL && n == 13 && !memcmp(v->p, "PLUS-INFINITY", 13)) {
				if(!xd_real_in_range(te, HUGE_VAL, path)) return 0;
				return xd_puts(x, "<PLUS-INFINITY/>");
			}
			if(v->k == XV_REAL && n == 14 && !memcmp(v->p, "MINUS-INFINITY", 14)) {
				if(!xd_real_in_range(te, -HUGE_VAL, path)) return 0;
				return xd_puts(x, "<MINUS-INFINITY/>");
			}
			if(v->k == XV_REAL && n == 12 && !memcmp(v->p, "NOT-A-NUMBER", 12))
				return xd_puts(x, "<NOT-A-NUMBER/>");
			tmp = malloc(n + 1);
			if(!tmp) return xd_fail(path, "out of memory");
			{
				double dn, dc;
				memcpy(tmp, v->p, n);
				tmp[n] = '\0';
				/* beyond a double: the double next to it, not an infinity */
				dn = strtod(tmp, NULL);
				dc = asn1p_value_real_clamp(tmp, dn);
				if(dc != dn && !((arg->flags & A1C_USE_WIDE_TYPES)
				   && asn1c_REAL_storage(arg, term) == RL_NOTFIT)) {
					free(tmp);
					return xd_fail_fatal(path, "the REAL value is out of "
						"the range of a double; -fwide-types holds it");
				}
				if(!xd_real_in_range_text(te, dc, dc != dn ? tmp : NULL,
						path)) { free(tmp); return 0; }
			}
			free(tmp);
			if(xd_canonical) {
				/* one text for one value (see xd_real_canon) */
				char *cn = xd_real_canon(v->p, n);
				if(cn) {
					int ok = xd_puts(x, cn);
					free(cn);
					return ok;
				}
			}
			return xd_put(x, v->p, n);
		}
		if(v->k == XV_BRACE)
			return xd_real_braces(arg, ctx, te, term, v, x, path);
		return xd_fail(path, "a REAL value must be a number, "
			"PLUS-INFINITY, MINUS-INFINITY or NOT-A-NUMBER");
	}
	case ASN_BASIC_OCTET_STRING:
	case ASN_BASIC_BIT_STRING: {
		int i;
		if(v->k == XV_IDENT)
			return xd_deref(arg, ctx, te, term, v->p, v->e - v->p, NULL, x, path, depth);
		if(v->k == XV_BRACE && t == ASN_BASIC_BIT_STRING
		   && expr_elements_count(arg, term) > 0)
			return xd_named_bits(term, v, x, path);
		if(v->k != XV_BITS)
			return xd_fail(path, "only an hstring/bstring value is converted here");
		if(t == ASN_BASIC_OCTET_STRING) {
			/* the last octet is filled with 0 bits (X.680 23.6, 23.8) */
			int octets = (v->nbits + 7) / 8;
			if(!xd_size_in_range(te, octets, NULL, 0, 0, path)) return 0;
			for(i = 0; i < octets; i++) {
				int left = v->nbits - 8 * i;
				snprintf(buf, sizeof(buf), "%02X", left < 8
					? v->s[i] & (0xff00 >> left) & 0xff : v->s[i]);
				if(!xd_puts(x, buf)) return 0;
			}
		} else {
			if(!xd_size_in_range(te, v->nbits, NULL, 0, 0, path)) return 0;
			for(i = 0; i < v->nbits; i++)
				if(!xd_puts(x, (v->s[i / 8] & (0x80 >> (i % 8))) ? "1" : "0"))
					return 0;
		}
		return 1;
	}
	case ASN_BASIC_OBJECT_IDENTIFIER:
	case ASN_BASIC_RELATIVE_OID: {
		int relative = (t == ASN_BASIC_RELATIVE_OID);
		asn1p_value_t tmp;
		asn1p_ref_t *nref = NULL;
		oid_vec_t vec = { NULL, 0, 0 };
		size_t i;
		int ok;
		memset(&tmp, 0, sizeof(tmp));
		if(v->k == XV_IDENT && xd_actuals && (size_t)(v->e - v->p) < 128) {
			char nm[128];
			memcpy(nm, v->p, v->e - v->p);
			nm[v->e - v->p] = '\0';
			if(xd_binding(nm))
				return xd_deref(arg, ctx, te, term, v->p, v->e - v->p, NULL, x,
						path, depth);
		}
		if(v->k == XV_BRACE) {
			tmp.type = ATV_UNPARSED;
			tmp.value.string.buf = (uint8_t *)(uintptr_t)v->op;
			tmp.value.string.size = (int)(v->oe - v->op);
		} else if(v->k == XV_IDENT) {
			char nm[128];
			if((size_t)(v->e - v->p) >= sizeof(nm))
				return xd_fail(path, "a name in the value is too long");
			memcpy(nm, v->p, v->e - v->p);
			nm[v->e - v->p] = '\0';
			nref = asn1p_ref_new(0, ctx->module);
			if(!nref) return xd_fail(path, "out of memory");
			asn1p_ref_add_component(nref, nm, RLT_lowercase);
			tmp.type = ATV_REFERENCED;
			tmp.value.reference = nref;
		} else
			return xd_fail(path, "an OBJECT IDENTIFIER value must be written "
				"{ arc arc ... } or be a value reference");
		ok = oid_append(arg, ctx, &tmp, relative, &vec, 0);
		if(nref) asn1p_ref_free(nref);
		if(!ok) {
			free(vec.a);
			return xd_fail(path, "%s", oid_msg);
		}
		if(vec.n < (relative ? 1u : 2u)) {
			free(vec.a);
			return xd_fail(path, "too few arcs in the object identifier value");
		}
		for(i = 0; i < vec.n; i++) {
			snprintf(buf, sizeof(buf), "%s%u", i ? "." : "", (unsigned)vec.a[i]);
			if(!xd_puts(x, buf)) { free(vec.a); return 0; }
		}
		free(vec.a);
		return 1;
	}
	case ASN_CONSTR_SEQUENCE:
	case ASN_CONSTR_SET:
		if(v->k == XV_IDENT)
			return xd_deref(arg, ctx, te, term, v->p, v->e - v->p, NULL, x, path, depth);
		if(v->k != XV_BRACE)
			return xd_fail(path, "a SEQUENCE / SET value must be written in braces");
		return xd_seq(arg, ctx, term, v, x, path, depth, t == ASN_CONSTR_SET);
	case ASN_CONSTR_SEQUENCE_OF:
	case ASN_CONSTR_SET_OF:
		if(v->k == XV_IDENT)
			return xd_deref(arg, ctx, te, term, v->p, v->e - v->p, NULL, x, path, depth);
		if(v->k != XV_BRACE && v->k != XV_NUMS)
			return xd_fail(path, "a SEQUENCE OF / SET OF value must be written "
				"in braces");
		return xd_seqof(arg, ctx, term, te, v, x, path, depth);
	case ASN_CONSTR_CHOICE: {
		asn1p_expr_t vctx;
		xv_t sv;
		char sub[320];
		int r;
		if(v->k == XV_IDENT)
			return xd_deref(arg, ctx, te, term, v->p, v->e - v->p, NULL, x, path, depth);
		if(v->k != XV_CHOICE)
			return xd_fail_fatal(path, "a CHOICE value must be written "
				"identifier : value (X.680 29.11)");
		TQ_FOR(m, &(term->members), next) {
			if(m->expr_type != A1TC_EXTENSIBLE && m->Identifier
			   && xd_name_eq(&(xd_range_t){ v->p, v->e }, m->Identifier))
				break;
		}
		if(!m)
			return xd_fail_fatal(path, "`%.*s` is not an alternative of the "
				"CHOICE (X.680 29.12)",
				(int)(v->e - v->p), v->p);
		snprintf(sub, sizeof(sub), "%s.%s", path, m->Identifier);
		if(v->cdv) {
			if(!xv_from_dv(v->cdv, &sv, sub)) return 0;
			/* braces copied from another module keep its names */
			ctx = xd_value_ctx(ctx, v->cdv, &vctx);
			sv.lit = sv.k == XV_INT;	/* not resolved by the fixer */
		} else if(!xv_from_text(v->cp, v->ce, &sv, sub)) {
			return 0;
		}
		if(!xd_puts(x, "<") || !xd_puts(x, m->Identifier) || !xd_puts(x, ">")) {
			xv_free(&sv);
			return 0;
		}
		r = xd_conv(arg, ctx, m, &sv, x, sub, depth + 1);
		xv_free(&sv);
		return r && xd_puts(x, "</") && xd_puts(x, m->Identifier)
			&& xd_puts(x, ">");
	}
	default:
		if((t & ASN_STRING_MASK) || t == ASN_BASIC_UTCTime
		   || t == ASN_BASIC_GeneralizedTime || IS_USEFUL_TIME(t)) {
			int utf8;
			if(v->k == XV_IDENT)
				return xd_deref(arg, ctx, te, term, v->p, v->e - v->p, NULL, x,
					path, depth);
			if(t == ASN_BASIC_GeneralizedTime && v->k == XV_STR
			   && !memchr(v->s, 'Z', v->sl) && !memchr(v->s, '+', v->sl)
			   && !memchr(v->s, '-', v->sl))
				xd_local_time = 1;
			if((v->k == XV_BRACE || v->k == XV_NUMS)
			   && (t & ASN_STRING_MASK)) {
				/*
				 * A CharacterStringList (X.680 41.8) is that text, and
				 * so is a Tuple or a Quadruple on its own (41.8).
				 */
				asn1p_value_t list, *text;
				char one[96];
				const char *op = v->op, *oe = v->oe;
				const char *in = v->k == XV_BRACE ? op + 1 : op;
				while(v->k == XV_BRACE && in < oe && isspace((unsigned char)*in))
					in++;
				if(v->k == XV_BRACE && in < oe && isdigit((unsigned char)*in)
				   && oe - op < (ptrdiff_t)sizeof(one) - 8) {
					int n = snprintf(one, sizeof(one), "{ %.*s }",
						(int)(oe - op), op);
					op = one;
					oe = one + n;
				} else if(v->k == XV_NUMS) {
					int n = v->nnums == 2
						? snprintf(one, sizeof(one), "{ {%ld,%ld} }",
							v->nums[0], v->nums[1])
						: snprintf(one, sizeof(one),
							"{ {%ld,%ld,%ld,%ld} }", v->nums[0],
							v->nums[1], v->nums[2], v->nums[3]);
					op = one;
					oe = one + n;
				}
				memset(&list, 0, sizeof(list));
				list.type = ATV_UNPARSED;
				list.value.string.buf = (uint8_t *)(uintptr_t)op;
				list.value.string.size = (int)(oe - op);
				list.charlist_actuals = xd_actuals;
				/* its names mean the module which wrote it (X.680 14.4) */
				list.unparsed_module = ctx->module;
				text = asn1f_charlist_value(arg->asn, arg->ns, ctx->module,
						ctx, &list, t);
				if(text) {
					xv_t sv;
					int r = xv_from_dv(text, &sv, path)
						&& xd_conv(arg, ctx, te, &sv, x, path, depth + 1);
					asn1p_value_free(text);
					return r;
				}
			}
			if(v->k != XV_STR)
				return xd_fail(path, "only a quoted string value or a list of "
					"characters and strings is converted for a character "
					"string type");
			/* their text is UTF-8, as in the XML of the value */
			utf8 = t == ASN_STRING_UTF8String || default_string_width(t) > 1;
			if(default_string_width(t) > 1) {
				asn1p_value_t lit;
				const char *why = "";
				size_t n;
				uint8_t *u;
				memset(&lit, 0, sizeof(lit));
				lit.type = ATV_STRING;
				lit.value.string.buf = (uint8_t *)(uintptr_t)v->s;
				lit.value.string.size = (int)v->sl;
				u = default_ucs_convert(t, &lit, &n, &why);
				if(!u) return xd_fail_fatal(path, "%s", why);
				free(u);
			}
			{
				/* a multi-octet character counts once */
				size_t k, cnt = 0;
				for(k = 0; k < v->sl; k++)
					if(!utf8 || (v->s[k] & 0xC0) != 0x80)
						cnt++;
				if(!xd_size_in_range(te, (asn1c_integer_t)cnt, v->s, v->sl,
						utf8, path))
					return 0;
			}
			if(IS_USEFUL_TIME(t) && !xd_time_value(te, t, v, path))
				return 0;
			return xd_text(x, v->s, v->sl, utf8, path);
		}
		return xd_fail(path, "a value of this type is not converted inside a "
			"constructed DEFAULT");
	}
}

/*
 * The XER text of the DEFAULT of `expr` (a member of SEQUENCE, SET,
 * SEQUENCE OF or SET OF type), without the enclosing element.
 */
static int
xd_conv(arg_t *arg, asn1p_expr_t *ctx, asn1p_expr_t *te, xv_t *v, xd_buf_t *x,
		const char *path, int depth) {
	asn1p_expr_t *saved = xd_actuals;
	int r;
	if(v->from_dv) xd_actuals = v->actuals;
	r = xd_conv1(arg, ctx, te, v, x, path, depth);
	xd_actuals = saved;
	return r;
}

static int
xd_default_xml(arg_t *arg, asn1p_expr_t *expr, xd_buf_t *x) {
	asn1p_expr_t tmp, *vctx;
	xv_t v;
	char path[160];
	int k, r, save_mark, save_soft;

	if(xd_nactive == 0) { xd_cycle = 0; xd_fatal = 0; }
	if(!expr->marker.default_value) {
		snprintf(xd_msg, sizeof(xd_msg), "no DEFAULT value");
		return 0;
	}
	snprintf(path, sizeof(path), "%s", expr->Identifier ? expr->Identifier : "?");
	for(k = 0; k < xd_nactive; k++)
		if(xd_active[k] == expr) {
			xd_cycle = 1;
			return xd_fail(path, "the DEFAULT is filled from itself (a recursive "
				"type)");
		}
	if(xd_nactive >= XD_MAX_DEPTH) {
		xd_cycle = 1;
		return xd_fail(path, "DEFAULT values nest too deeply (a recursive type?)");
	}
	if(!xv_from_dv(expr->marker.default_value, &v, path)) return 0;
	xd_active[xd_nactive++] = expr;
	vctx = xd_value_ctx(expr, expr->marker.default_value, &tmp);
	/*
	 * A base 2 REAL of a REAL_t keeps its base (X.680 21.3 NOTE): its text
	 * carries the mark that the decoder of the DEFAULT reads (REAL.c)
	 */
	save_mark = xd_mark;
	save_soft = xd_mark_soft;
	if(!xd_mark) { xd_mark = 1; xd_mark_soft = 1; }
	r = xd_conv(arg, vctx, expr, &v, x, path, 0);
	xd_mark = save_mark;
	xd_mark_soft = save_soft;
	xd_nactive--;
	xv_free(&v);
	return r;
}

/*
 * The value `dv` of the type `te` (a value that an information object gives
 * to a value field) as an XER document body (no enclosing element), as the
 * values of a constructed DEFAULT are converted. With `canonical` the
 * elements of a SET OF are sorted, so that two texts of equal abstract
 * values are equal strings (X.680 SET OF: the order is not significant).
 * Returns the malloc()ed text, or NULL with *why set.
 */
char *
asn1c_value_xer_text(arg_t *arg, asn1p_expr_t *ctx, asn1p_expr_t *te,
		const asn1p_value_t *dv, int canonical, const char **why) {
	asn1p_expr_t tmp;
	xd_buf_t x = { NULL, 0, 0 };
	xv_t v;
	char path[160];
	int ok;

	snprintf(path, sizeof(path), "%s", ctx->Identifier ? ctx->Identifier : "?");
	xd_nactive = 0;
	xd_cycle = 0;
	xd_fatal = 0;
	if(!xv_from_dv(dv, &v, path)) {
		*why = xd_msg;
		return NULL;
	}
	xd_canonical = canonical & ASN1C_XT_CANONICAL;
	xd_mark = canonical & ASN1C_XT_MARK_BASE2;
	ok = xd_conv(arg, xd_value_ctx(ctx, dv, &tmp), te, &v, &x, path, 0);
	xd_canonical = 0;
	xd_mark = 0;
	xv_free(&v);
	if(!ok) {
		free(x.b);
		*why = xd_msg;
		return NULL;
	}
	if(!x.b && !xd_put(&x, "", 0)) {
		*why = xd_msg;
		return NULL;
	}
	return x.b;
}

/*
 * NULL if two values of the type are the same value exactly when their DER
 * octets are the same (X.690 11.5, 11.6, 11.2.2), else why not.
 */
static const char *
sv_type_why(arg_t *arg, asn1p_expr_t *expr, const asn1p_expr_t **seen,
		int *nseen, int max) {
	asn1p_expr_t *term, *m;
	const char *why;
	int i;

	if(asn1c_is_open_value_type(arg, expr))
		return "it holds an open type";
	if(class_field_own_composite(arg, expr)) {
		asn1p_expr_t *fe = class_field_own_type(arg, expr);
		if(!fe) return "the type of a class field is not known";
		expr = fe;
	}
	term = xd_terminal(arg, expr);
	if(!term || (term->expr_type & ASN_CLASSFIELD_MASK)
	   || term->expr_type == A1TC_REFERENCE)
		return "a type in it is not known";
	switch(term->expr_type) {
	case ASN_TYPE_ANY:
	case ASN_CONSTR_OPEN_TYPE:
	case ASN_BASIC_EXTERNAL:
	case ASN_BASIC_EMBEDDED_PDV:
	case ASN_BASIC_CHARACTER_STRING:
		return "it holds an open type";
	default:
		break;
	}
	if(!(term->expr_type & ASN_CONSTR_MASK)) return NULL;
	for(i = 0; i < *nseen; i++)
		if(seen[i] == term) return NULL;
	if(*nseen >= max) return "its type is too large";
	seen[(*nseen)++] = term;
	TQ_FOR(m, &(term->members), next) {
		if(m->expr_type == A1TC_EXTENSIBLE) continue;
		if((m->marker.flags & EM_DEFAULT) == EM_DEFAULT) {
			const char *dwhy;
			/* without them DER writes a member which is the DEFAULT */
			if(!asn1c_default_callbacks_supported(arg, m, &dwhy))
				return "a DEFAULT of its members is not supported";
		}
		why = sv_type_why(arg, m, seen, nseen, max);
		if(why) return why;
	}
	return NULL;
}

char *
asn1c_single_value_xer(arg_t *arg, const asn1p_value_t *v,
		asn1p_module_t *writer, const char **why) {
	const asn1p_expr_t *seen[256];
	asn1p_expr_t ctx = *arg->expr;
	int nseen = 0;
	char *text;

	*why = sv_type_why(arg, arg->expr, seen, &nseen, 256);
	if(*why) return NULL;
	if(!v) { *why = "there is no value"; return NULL; }
	/* the names in a braced value are those of the module which wrote the
	 * constraint (X.680 14.4) */
	if(writer) ctx.module = writer;
	xd_unchecked = 1;
	xd_wide_real = 0;
	xd_local_time = 0;
	text = asn1c_value_xer_text(arg, &ctx, arg->expr, v, 0, why);
	xd_unchecked = 0;
	if(text && xd_wide_real) {
		/* a REAL_t tells the base, which the text does not */
		free(text);
		*why = "the value holds a REAL kept as REAL_t (-fwide-types)";
		return NULL;
	}
	/*
	 * Values are compared by their DER octets, where a local time gets
	 * the "Z" of the time zone it was converted in: inside a value it may
	 * be taken for UTC. One on its own is told apart (asn1c_constraint.c).
	 */
	asn1c_local_time_inside = 0;
	if(text && xd_local_time) {
		asn1p_expr_t *term = xd_terminal(arg, arg->expr);
		asn1c_local_time_inside = !term
			|| term->expr_type != ASN_BASIC_GeneralizedTime;
	}
	return text;
}

/*
 * A REAL DEFAULT "{ mantissa two, base 10, exponent two }" whose names the
 * fixer has not replaced (a type written in an information object): put the
 * numbers in their place (X.680 21.5). Left as it is if that fails.
 */
static void
xd_real_default_names(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_value_t *dv = expr->marker.default_value;
	asn1p_expr_t *saved = xd_actuals;
	xd_range_t *el = NULL;
	xd_buf_t x = { NULL, 0, 0 };
	const char *p, *e;
	int n = 0, i, names = 0;
	char msg[sizeof(xd_msg)];
	int fatal = xd_fatal;

	if(!dv || dv->type != ATV_UNPARSED || !default_unbrace(dv, &p, &e)) return;
	memcpy(msg, xd_msg, sizeof(msg));
	xd_actuals = dv->charlist_actuals;
	if(!xd_split(p, e, &el, &n, "") || n != 3 || !xd_puts(&x, "{ ")) goto out;
	for(i = 0; i < n; i++) {
		const char *q = el[i].p, *w;
		char *num;
		while(q < el[i].e && xd_is_idc(*q)) q++;
		for(w = q; w < el[i].e && xd_is_ws(*w); w++);
		if(w < el[i].e && *w >= 'a' && *w <= 'z') names = 1;
		num = xd_real_part(arg, expr, w, el[i].e, "");
		if(!num || !xd_put(&x, el[i].p, q - el[i].p) || !xd_puts(&x, " ")
		   || !xd_puts(&x, num) || !xd_puts(&x, i + 1 < n ? ", " : " }")) {
			free(num);
			goto out;
		}
		free(num);
	}
	if(names) {
		free(dv->value.string.buf);
		dv->value.string.buf = (uint8_t *)x.b;
		dv->value.string.size = (int)x.n;
		x.b = NULL;
	}
out:
	free(x.b);
	free(el);
	xd_actuals = saved;
	memcpy(xd_msg, msg, sizeof(msg));
	xd_fatal = fatal;
}

/*
 * The ONE decision "does the C generator emit default_value_cmp/default_value_set
 * for this member's DEFAULT". try_inline_default() emits the callbacks iff this
 * returns 1; the Go backend's pre-flight calls it too, so the two can never
 * disagree. It reads only the parsed/fixed AST (marker, default_value, the
 * terminal type, named-bit membership) -- nothing the C pass stamps.
 * Returns 1 when callbacks are generated. Otherwise returns 0 and, when
 * `why` is non-NULL, stores a static string naming the reason.
 */
static int
default_callbacks_check(arg_t *arg, asn1p_expr_t *expr, const char **why, int *fatal) {
	asn1p_expr_type_e etype = expr_get_type(arg, expr);
	asn1p_value_t *dv;
	const char *dummy;
	if(!why) why = &dummy;
	*fatal = 0;

	/* Of an open type: made by the C generator apart from these (see
	 * emit_open_type_default()), and not by the Go backend yet */
	if(expr->marker.default_value
	   && expr->marker.default_value->type == ATV_OPEN_TYPE) {
		*why = "a DEFAULT \"Type : Value\" of an open type is not "
		       "supported";
		*fatal = 0;
		return 0;
	}

	/* a CharacterStringList DEFAULT (X.680 41.8) is the quoted string of the same text */
	if(expr->marker.default_value
	   && expr->marker.default_value->type == ATV_UNPARSED
	   && (etype & ASN_STRING_MASK))
		asn1f_default_charlist_to_string(arg->asn, arg->ns,
			expr->module, expr);
	if(etype == ASN_BASIC_REAL)
		xd_real_default_names(arg, expr);
	dv = expr->marker.default_value;

	switch(etype) {
	case ASN_BASIC_BOOLEAN:
	case ASN_BASIC_INTEGER:
	case ASN_BASIC_ENUMERATED:
		if(dv == NULL || (dv->type != ATV_INTEGER &&
		    dv->type != ATV_TRUE && dv->type != ATV_FALSE)) {
			*why = "the DEFAULT value is not a plain INTEGER/BOOLEAN/"
			       "enumerator value (the C generator emits no default "
			       "callbacks for it)";
			return 0;
		}
		return 1;
	case ASN_BASIC_NULL:
		if(dv == NULL || dv->type != ATV_NULL) {
			*why = "the DEFAULT value of a NULL member must be NULL";
			return 0;
		}
		return 1;
	case ASN_BASIC_REAL: {
		double d;
		if((arg->flags & A1C_USE_WIDE_TYPES)
		   && asn1c_REAL_storage(arg, expr) == RL_NOTFIT)
		{
			char *et = NULL;
			int r = default_real_value_ex(dv, &d, NULL, NULL, NULL, &et, why);
			free(et);
			if(!r && dv && dv->type == ATV_UNPARSED)
				*fatal = 1;	/* a REAL in braces is refused, not dropped */
			return r;
		}
		if(!default_real_value(dv, &d, why)) {
			*fatal = asn1p_value_real_beyond(dv)
				|| (dv && dv->type == ATV_UNPARSED)	/* braces: refused, not dropped */
				|| !strncmp(*why, "the REAL value is beyond", 24);
			return 0;
		}
		return 1;
	}
	case ASN_BASIC_BIT_STRING:
		return default_bit_string(arg, expr, NULL, NULL, NULL, NULL, why,
			fatal);
	case ASN_BASIC_OCTET_STRING: {
		int bits;
		if(dv && dv->type == ATV_CONTAINING) {
			*why = "CONTAINING DEFAULT value depends on the encoding rules "
			       "(X.682 11.4) and cannot be represented as a single bit/octet string";
			*fatal = 1;
			return 0;
		}
		if(!dv || dv->type != ATV_BITVECTOR) {
			*why = "only an hstring/bstring DEFAULT value is supported "
			       "for OCTET STRING / BIT STRING";
			return 0;
		}
		bits = dv->value.binary_vector.size_in_bits;
		if(bits < 0) {
			*why = "malformed hstring/bstring DEFAULT value";
			return 0;
		}
		if(((bits + 7) / 8) && !dv->value.binary_vector.bits) {
			*why = "malformed hstring/bstring DEFAULT value";
			return 0;
		}
		return 1;
	}
	case ASN_BASIC_OBJECT_IDENTIFIER:
	case ASN_BASIC_RELATIVE_OID:
		if(!default_oid_value(arg, expr, etype == ASN_BASIC_RELATIVE_OID, NULL,
				NULL, NULL, why)) {
			*fatal = 1;
			return 0;
		}
		return 1;
	case ASN_CONSTR_SEQUENCE:
	case ASN_CONSTR_SET:
	case ASN_CONSTR_SEQUENCE_OF:
	case ASN_CONSTR_SET_OF:
	case ASN_CONSTR_CHOICE: {
		xd_buf_t xb = { NULL, 0, 0 };
		int ok;
		if(dv == NULL) {
			*why = "the member has no DEFAULT value";
			return 0;
		}
		ok = xd_default_xml(arg, expr, &xb);
		free(xb.b);
		if(!ok) {
			*why = xd_msg;
			/* a value X.680 does not allow is refused, a value the
			 * generator cannot convert is treated like OPTIONAL */
			*fatal = xd_fatal;
			return 0;
		}
		return 1;
	}
	case ASN_BASIC_UTCTime:
	case ASN_BASIC_GeneralizedTime:
	case ASN_BASIC_TIME:
	case ASN_BASIC_DATE:
	case ASN_BASIC_TIME_OF_DAY:
	case ASN_BASIC_DATE_TIME:
	case ASN_BASIC_DURATION:
	default:
		if((etype & ASN_STRING_MASK) || etype == ASN_BASIC_UTCTime
		   || etype == ASN_BASIC_GeneralizedTime || IS_USEFUL_TIME(etype)) {
			if(dv == NULL || dv->type != ATV_STRING) {
				*why = "only a quoted-string DEFAULT value is supported "
				       "for a character string type";
				return 0;
			}
			if(default_string_width(etype) > 1) {
				size_t n;
				uint8_t *u = default_ucs_convert(etype, dv, &n, why);
				if(!u) { *fatal = 1; return 0; }
				free(u);
			}
			return 1;
		}
		*why = "the C generator emits no default callbacks for a DEFAULT "
		       "of this type (it handles BOOLEAN, INTEGER, ENUMERATED, "
		       "NULL, REAL, OCTET STRING, BIT STRING, OBJECT "
		       "IDENTIFIER, RELATIVE-OID, character strings, UTCTime "
		       "and GeneralizedTime)";
		return 0;
	}
}

int
asn1c_default_callbacks_supported(arg_t *arg, asn1p_expr_t *expr, const char **why) {
	int fatal;
	/*
	 * A CHOICE value (X.680 29.8) as a DEFAULT or inside the braces of one is
	 * converted like any other: the Go backend reads it from the C default.
	 */
	return default_callbacks_check(arg, expr, why, &fatal);
}

/* The bytes / bits default_value_set stores for a BIT STRING DEFAULT. */
int
asn1c_default_bit_string(arg_t *arg, asn1p_expr_t *expr, uint8_t **buf,
		int *bits, const char **why) {
	const char *dummy;
	int fatal;
	if(!why) why = &dummy;
	if(expr_get_type(arg, expr) != ASN_BASIC_BIT_STRING) {
		*why = "not a BIT STRING";
		return 0;
	}
	return default_bit_string(arg, expr, buf, bits, NULL, NULL, why, &fatal);
}

/* The arcs default_value_set stores for an OBJECT IDENTIFIER / RELATIVE-OID DEFAULT. */
int
asn1c_default_oid_arcs(arg_t *arg, asn1p_expr_t *expr, uint32_t **arcs,
		size_t *n, const char **why) {
	const char *dummy;
	asn1p_expr_type_e etype = expr_get_type(arg, expr);
	if(!why) why = &dummy;
	if(etype != ASN_BASIC_OBJECT_IDENTIFIER && etype != ASN_BASIC_RELATIVE_OID) {
		*why = "not an OBJECT IDENTIFIER / RELATIVE-OID";
		return 0;
	}
	return default_oid_value(arg, expr,
		etype == ASN_BASIC_RELATIVE_OID, arcs, n, NULL, why);
}

/* Emit (out) or name (!out) the callbacks of a NULL / REAL DEFAULT. */
static void
default_callbacks_ref(arg_t *arg, asn1p_expr_t *expr, const char *pv) {
	if(C99_MODE) OUT(".default_value_cmp = ");
	OUT("&asn_DFL_%d_cmp,\t/* Compare DEFAULT %s */\n",
		asn1c_static_index(arg, expr, "DFL", 0), pv);
	if(C99_MODE) OUT(".default_value_set = ");
	OUT("&asn_DFL_%d_set,\t/* Set DEFAULT %s */\n",
		asn1c_static_index(arg, expr, "DFL", 0), pv);
}

/*
 * NULL has one value, so a present NULL always equals the default: cmp says
 * "default" for any present value (the encoder omits it) and set allocates
 * the member (the decoder fills it when absent).
 */
static int
try_inline_null_default(arg_t *arg, asn1p_expr_t *expr, int out) {
	int save_target = arg->target->target;

	if(!out) {
		default_callbacks_ref(arg, expr, "NULL");
		return 1;
	}
	REDIR(OT_STAT_DEFS);

	OUT("static int asn_DFL_%d_cmp(const void *sptr) {\n",
		asn1c_static_index(arg, expr, "DFL", 0));
	INDENT(+1);
	OUT("if(!sptr) {\n");
	OUT("\treturn -1; /* No value is not a default value */\n");
	OUT("}\n");
	OUT("\n");
	OUT("return 0; /* NULL has a single value: the default */\n");
	INDENT(-1);
	OUT("}\n");

	OUT("static int asn_DFL_%d_set(void **sptr) {\n",
		asn1c_static_index(arg, expr, "DFL", 0));
	INDENT(+1);
	OUT("%s *st = *sptr;\n", asn1c_type_name(arg, expr, TNF_CTYPE));
	OUT("\n");
	OUT("if(!st) {\n");
	OUT("\tst = asn__struct_new(sptr, sizeof(*st));\n");
	OUT("\tif(!st) return -1;\n");
	OUT("}\n");
	OUT("\n");
	OUT("*st = 0;\n");
	OUT("return 0;\n");
	INDENT(-1);
	OUT("}\n");

	REDIR(save_target);
	return 1;
}

/*
 * Which C type a REAL member has: float, or (is_wide) REAL_t; else double.
 * The C type name may be a typedef (Rf_t) that stands for one of them.
 */
static void
real_member_rep(arg_t *arg, asn1p_expr_t *expr, int *is_float, int *is_wide) {
	const char *rep = asn1c_type_name(arg, expr, TNF_CTYPE);
	if(strcmp(rep, "double") && strcmp(rep, "float")
	   && strcmp(rep, "REAL_t")) {
		/* a typedef: the storage of the type it names */
		enum asn1c_fitsfloat_e fits = asn1c_REAL_storage(arg, expr);
		rep = fits == RL_FITS_FLOAT32 ? "float"
		      : fits == RL_NOTFIT && (arg->flags & A1C_USE_WIDE_TYPES)
			      ? "REAL_t" : "double";
	}
	*is_float = !strcmp(rep, "float");
	*is_wide = strcmp(rep, "float") && strcmp(rep, "double");
}

/*
 * REAL DEFAULT. The member is a native double, a float (REAL constrained to
 * fit a float) or, under -fwide-types, a REAL_t. The comparison is exact on
 * the double value: NaN equals NaN, and -0.0 is NOT the default 0.0 (they are
 * distinct ASN.1 REAL values with different encodings). A float member is
 * compared with the default rounded to float, which is what set stores.
 */
static int
try_inline_real_default(arg_t *arg, asn1p_expr_t *expr, int out) {
	int save_target = arg->target->target;
	const char *ctype;
	const char *why = "";
	const char *pv;
	const char *lit;
	int is_float, is_wide;
	double d = 0.0;
	int base = 0, special, dec10, want2, exact2 = 0;
	long long expo = 0;
	uint8_t *oct2 = NULL;
	size_t noct2 = 0;
	char *mant = NULL, *dtxt, *etxt = NULL;
	size_t dsz = 128;

	/* Already validated by asn1c_default_callbacks_supported(). */
	if(!default_real_value_ex(expr->marker.default_value, &d, &base, &mant,
	                          &expo, &etxt, &why))
		return 0;
	if(mant) dsz += strlen(mant);
	if(etxt) dsz += strlen(etxt);
	if(expr->marker.default_value->real_text)
		dsz += strlen(expr->marker.default_value->real_text);
	dtxt = malloc(dsz);
	if(!dtxt) {
		free(mant);
		free(etxt);
		return 0;
	}
	pv = default_real_text(d);
	if(!out) {
		default_callbacks_ref(arg, expr, pv);
		free(mant);
		free(etxt);
		free(dtxt);
		return 1;
	}

	/*
	 * ctype is the member's C type: double, float, REAL_t, or a typedef
	 * name (Rf_t) that stands for one of them -- the terminal REAL type
	 * says which.
	 */
	ctype = asn1c_type_name(arg, expr, TNF_CTYPE);
	real_member_rep(arg, expr, &is_float, &is_wide);
	lit = default_real_c_literal(d);

	/*
	 * X.680 21.8: a realnumber is the base 10 value, kept with its digits
	 * as written (REAL_t); but the base 2 value if the type is constrained
	 * to base 2, and { mantissa M, base 2, exponent E } is a base 2 value
	 * (21.3 NOTE: two abstract values).
	 */
	special = d != d || d > 1.7976931348623157e308
		|| d < -1.7976931348623157e308 || d == 0.0;
	if(is_wide && base == 10 && mant)
		special = 0;	/* { mantissa M, base 10, exponent E }: its digits, also beyond a double */
	if(is_wide && base == 2 && mant) {
		/* { mantissa M, base 2, exponent E }: exactly, not by its double */
		noct2 = real_content_octets_base2(mant, expo, &oct2);
		if(!oct2) {
			free(mant);
			free(etxt);
			free(dtxt);
			return 0;
		}
		exact2 = 1;
		special = 0;
		pv = dtxt;
		snprintf(dtxt, dsz, "{ mantissa %s, base 2, exponent %lld }", mant, expo);
	}
	want2 = is_wide && !special && !exact2
		&& (base == 2 || real_type_base2_only(arg, expr));
	dec10 = is_wide && !special && !want2 && !exact2;
	if(!exact2) dtxt[0] = '\0';
	if(dec10) {
		if(base == 10 && etxt)
			snprintf(dtxt, dsz, "%sE%s", mant, etxt);
		else if(base == 10)
			snprintf(dtxt, dsz, "%sE%lld", mant, expo);
		else if(!real_literal_text(expr->marker.default_value, dtxt, dsz))
			snprintf(dtxt, dsz, "%s", lit);
		if(d != d || d - d != 0.0 || d == 0.0) pv = dtxt;
	}

	REDIR(OT_STAT_DEFS);

	OUT("static int asn_DFL_%d_cmp(const void *sptr) {\n",
		asn1c_static_index(arg, expr, "DFL", 0));
	INDENT(+1);
	OUT("const %s *st = sptr;\n", ctype);
	if(!dec10 && !exact2) OUT("double v;\n");
	OUT("\n");
	OUT("if(!st) {\n");
	OUT("\treturn -1; /* No value is not a default value */\n");
	OUT("}\n");
	OUT("\n");
	if(dec10 || exact2) {
		/* nothing: compared by the digits or the bits */
	} else if(is_wide) {
		OUT("if(asn_REAL2double(st, &v))\n");
		OUT("\treturn -1;\n");
	} else {
		OUT("v = *st;\n");
	}
	OUT("/* Test default value %s */\n", pv);
	if(exact2) {
		size_t oi;
		OUT("{\n");
		OUT("\tstatic uint8_t defc[] = {");
		for(oi = 0; oi < noct2; oi++) OUT("%s0x%02x", oi ? ", " : "", (int)oct2[oi]);
		OUT("};\n");
		OUT("\tREAL_t defr;\n");
		OUT("\tmemset(&defr, 0, sizeof(defr));\n");
		OUT("\tdefr.buf = (uint8_t *)defc;\n");
		OUT("\tdefr.size = sizeof(defc);\n");
		OUT("\t/* exactly, by the bits: not through a double */\n");
		OUT("\treturn !asn_REAL_is_base2(st) || REAL_compare(&asn_DEF_REAL, st, &defr) != 0;\n");
		OUT("}\n");
	} else if(dec10 && (d != d || d - d != 0.0 || d == 0.0)) {
		/* { mantissa M, base 10, exponent E } beyond a double */
		OUT("return !asn_REAL_equals_decimal(st, \"%s\");\n", dtxt);
	} else if(d != d) {
		OUT("return (v == v);\n");
	} else if(d > 1.7976931348623157e308) {
		OUT("return !(v > 1.7976931348623157e308);\n");
	} else if(d < -1.7976931348623157e308) {
		OUT("return !(v < -1.7976931348623157e308);\n");
	} else if(d == 0.0) {
		/* Tell -0.0 from 0.0 by the bit pattern */
		OUT("{\n");
		OUT("\tstatic const double defv = %s;\n", lit);
		OUT("\treturn (memcmp(&v, &defv, sizeof(v)) != 0);\n");
		OUT("}\n");
	} else if(is_float) {
		OUT("return (v != (double)(float)%s);\n", lit);
	} else if(dec10) {
		/* X.680 21.8: the base 10 value, not the base 2 one (21.3 NOTE) */
		OUT("return !asn_REAL_equals_decimal(st, \"%s\");\n", dtxt);
	} else if(want2) {
		OUT("return (v != %s) || !asn_REAL_is_base2(st);\n", lit);
	} else {
		OUT("return (v != %s);\n", lit);
	}
	INDENT(-1);
	OUT("}\n");

	OUT("static int asn_DFL_%d_set(void **sptr) {\n",
		asn1c_static_index(arg, expr, "DFL", 0));
	INDENT(+1);
	OUT("%s *st = *sptr;\n", ctype);
	if(!dec10 && !exact2 && (d != d || d > 1.7976931348623157e308
	   || d < -1.7976931348623157e308)) {
		/* No portable literal without <math.h>: use the IEEE bits. */
		OUT("static const uint64_t defbits = 0x%s;\n",
			(d != d) ? "7ff8000000000000ULL"
			: (d > 0) ? "7ff0000000000000ULL" : "fff0000000000000ULL");
		OUT("double defv;\n");
	} else if(exact2) {
		size_t oi;
		OUT("static const uint8_t defc[] = {");
		for(oi = 0; oi < noct2; oi++) OUT("%s0x%02x", oi ? ", " : "", (int)oct2[oi]);
		OUT("};\n");
	} else if(!(is_wide && d != 0.0) || want2) {
		OUT("const double defv = %s;\n", lit);
	}
	OUT("\n");
	OUT("if(!st) {\n");
	OUT("\tst = asn__struct_new(sptr, sizeof(*st));\n");
	OUT("\tif(!st) return -1;\n");
	OUT("}\n");
	OUT("\n");
	if(!dec10 && !exact2 && (d != d || d > 1.7976931348623157e308
	   || d < -1.7976931348623157e308)) {
		OUT("if(sizeof(defv) != sizeof(defbits)) return -1;\n");
		OUT("memcpy(&defv, &defbits, sizeof(defv));\n");
	}
	OUT("/* Install default value %s */\n", pv);
	if(exact2) {
		OUT("uint8_t *nb = MALLOC(sizeof(defc) + 1);\n");
		OUT("if(!nb) return -1;\n");
		OUT("memcpy(nb, defc, sizeof(defc));\n");
		OUT("nb[sizeof(defc)] = 0;\n");
		OUT("FREEMEM(st->buf);\n");
		OUT("st->buf = nb;\n");
		OUT("st->size = sizeof(defc);\n");
		OUT("return 0;\n");
	} else if(dec10) {
		/* X.680 21.8: the realnumber is the base 10 value */
		OUT("return asn_REAL_set_decimal(st, \"%s\", %d);\n",
			dtxt, (int)strlen(dtxt));
	} else if(is_wide) {
		OUT("return asn_double2REAL(st, defv);\n");
	} else {
		if(is_float)
			OUT("*st = (float)defv;\n");
		else
			OUT("*st = defv;\n");
		OUT("return 0;\n");
	}
	INDENT(-1);
	OUT("}\n");

	REDIR(save_target);
	free(mant);
	free(etxt);
	free(oct2);
	free(dtxt);
	return 1;
}

/*
 * Named-bit BIT STRING DEFAULT. Values that differ only in trailing 0 bits
 * are equal (X.680 22.7), so cmp compares the significant bits; set stores the
 * form PER would produce (padded to the lower bound of a SIZE constraint).
 */
static int
try_inline_namedbit_default(arg_t *arg, asn1p_expr_t *expr, int out) {
	int save_target = arg->target->target;
	const char *why = "";
	const char *pv = "";
	uint8_t *buf = NULL;
	int nbits = 0, sig = 0, fatal = 0, i, nbytes, unused, signb;

	if(!default_bit_string(arg, expr, &buf, &nbits, &sig, &pv, &why, &fatal))
		return 0;
	if(!out) {
		default_callbacks_ref(arg, expr, pv);
		free(buf);
		return 1;
	}
	nbytes = (nbits + 7) / 8;
	unused = (8 - nbits % 8) % 8;
	signb = (sig + 7) / 8;

	REDIR(OT_STAT_DEFS);

	OUT("static int asn_DFL_%d_cmp(const void *sptr) {\n",
		asn1c_static_index(arg, expr, "DFL", 0));
	INDENT(+1);
	if(sig) {
		OUT("static const uint8_t defv[] = { ");
		for(i = 0; i < signb; i++) OUT("0x%02x, ", buf[i]);
		OUT("0 };\n");
	}
	OUT("const %s *st = sptr;\n", asn1c_type_name(arg, expr, TNF_CTYPE));
	OUT("size_t bits;\n");
	OUT("\n");
	OUT("if(!st) {\n");
	OUT("\treturn -1; /* No value is not a default value */\n");
	OUT("}\n");
	OUT("\n");
	OUT("if(st->size && !st->buf)\n");
	OUT("\treturn 1;\n");
	OUT("bits = st->size ? st->size * 8 - (st->bits_unused & 7) : 0;\n");
	OUT("/* Trailing 0 bits are not significant (X.680 22.7) */\n");
	OUT("while(bits && !(st->buf[(bits - 1) >> 3] & (0x80 >> ((bits - 1) & 7))))\n");
	OUT("\tbits--;\n");
	OUT("if(bits != %d)\n", sig);
	OUT("\treturn 1;\n");
	if(!sig) {
		OUT("return 0;\n");
	} else {
		if(signb > 1) {
			OUT("if(memcmp(st->buf, defv, %d) != 0)\n", signb - 1);
			OUT("\treturn 1;\n");
		}
		/* Bits past the last significant one are unused or 0 */
		OUT("return ((st->buf[%d] & 0x%02x) != defv[%d]);\n", signb - 1,
			(0xff << ((8 - sig % 8) % 8)) & 0xff, signb - 1);
	}
	INDENT(-1);
	OUT("}\n");

	OUT("static int asn_DFL_%d_set(void **sptr) {\n",
		asn1c_static_index(arg, expr, "DFL", 0));
	INDENT(+1);
	OUT("static const uint8_t defv[] = { ");
	for(i = 0; i < nbytes; i++) OUT("0x%02x, ", buf[i]);
	OUT("0 };\n");
	OUT("const size_t defsz = %d;\n", nbytes);
	OUT("%s *st = *sptr;\n", asn1c_type_name(arg, expr, TNF_CTYPE));
	OUT("uint8_t *nstr = MALLOC(defsz + 1);\n");
	OUT("\n");
	OUT("if(!nstr) return -1;\n");
	OUT("memcpy(nstr, defv, defsz);\n");
	OUT("nstr[defsz] = 0;\n");
	OUT("\n");
	OUT("if(st) {\n");
	OUT("\tFREEMEM(st->buf);\n");
	OUT("} else {\n");
	OUT("\tst = asn__struct_new(sptr, sizeof(*st));\n");
	OUT("\tif(!st) { FREEMEM(nstr); return -1; }\n");
	OUT("}\n");
	OUT("st->buf = nstr;\n");
	OUT("st->size = defsz;\n");
	OUT("st->bits_unused = %d;\n", unused);
	OUT("\n");
	OUT("return 0;\n");
	INDENT(-1);
	OUT("}\n");

	REDIR(save_target);
	free(buf);
	return 1;
}

/*
 * OBJECT IDENTIFIER / RELATIVE-OID DEFAULT: the arcs are compared, and set
 * uses the runtime arc setter.
 */
static int
try_inline_oid_default(arg_t *arg, asn1p_expr_t *expr, int relative, int out) {
	int save_target = arg->target->target;
	const char *why = "";
	const char *pv = "";
	const char *T = relative ? "RELATIVE_OID" : "OBJECT_IDENTIFIER";
	uint32_t *arcs = NULL;
	size_t n = 0, i;

	if(!default_oid_value(arg, expr, relative, &arcs, &n,
			&pv, &why))
		return 0;
	if(!out) {
		default_callbacks_ref(arg, expr, pv);
		free(arcs);
		return 1;
	}
	REDIR(OT_STAT_DEFS);

	OUT("static int asn_DFL_%d_cmp(const void *sptr) {\n",
		asn1c_static_index(arg, expr, "DFL", 0));
	INDENT(+1);
	OUT("static const asn_oid_arc_t defv[] = { ");
	for(i = 0; i < n; i++) OUT("%uU, ", (unsigned)arcs[i]);
	OUT("};\n");
	OUT("const %s_t *st = sptr;\n", T);
	OUT("asn_oid_arc_t arcs[%d];\n", (int)n + 1);
	OUT("ssize_t count;\n");
	OUT("\n");
	OUT("if(!st) {\n");
	OUT("\treturn -1; /* No value is not a default value */\n");
	OUT("}\n");
	OUT("\n");
	OUT("count = %s_get_arcs(st, arcs, %d);\n", T, (int)n + 1);
	OUT("if(count != %d)\n", (int)n);
	OUT("\treturn 1;\n");
	OUT("return (memcmp(arcs, defv, sizeof(defv)) != 0);\n");
	INDENT(-1);
	OUT("}\n");

	OUT("static int asn_DFL_%d_set(void **sptr) {\n",
		asn1c_static_index(arg, expr, "DFL", 0));
	INDENT(+1);
	OUT("static const asn_oid_arc_t defv[] = { ");
	for(i = 0; i < n; i++) OUT("%uU, ", (unsigned)arcs[i]);
	OUT("};\n");
	OUT("%s_t *st = *sptr;\n", T);
	OUT("\n");
	OUT("if(!st) {\n");
	OUT("\tst = asn__struct_new(sptr, sizeof(*st));\n");
	OUT("\tif(!st) return -1;\n");
	OUT("}\n");
	OUT("\n");
	OUT("return %s_set_arcs(st, defv, %d);\n", T, (int)n);
	INDENT(-1);
	OUT("}\n");

	REDIR(save_target);
	free(arcs);
	return 1;
}

/*
 * DEFAULT of a SEQUENCE / SET / SEQUENCE OF / SET OF member: the value is
 * converted to XER (xd_default_xml) and decoded by the generated callbacks.
 */
static const char *
default_comment_text(const asn1p_value_t *dv, char *buf, size_t sz) {
	const char *src;
	size_t i, o = 0;
	if(dv->type == ATV_UNPARSED)
		src = (const char *)dv->value.string.buf;
	else
		src = asn1f_printable_value((asn1p_value_t *)(uintptr_t)dv);
	if(!src) src = "";
	for(i = 0; src[i] && o + 5 < sz; i++) {
		unsigned char c = (unsigned char)src[i];
		if(c < 0x20 || c == 0x7f) { if(o && buf[o-1] != ' ') buf[o++] = ' '; continue; }
		if(c == '*' && src[i+1] == '/') { buf[o++] = '*'; buf[o++] = ' '; continue; }
		if(c == '/' && src[i+1] == '*') { buf[o++] = '/'; buf[o++] = ' '; continue; }
		buf[o++] = c;
	}
	if(src[i]) { buf[o++] = '.'; buf[o++] = '.'; buf[o++] = '.'; }
	buf[o] = '\0';
	return buf;
}

/* Whether an XER text holds a marked base 2 REAL (XD_BASE2_MARK). */
static int
xd_has_mark(const char *b, size_t n) {
	size_t i;
	for(i = 0; b && i + 3 <= n; i++)
		if(b[i] == '~' && b[i + 1] == 'b' && b[i + 2] == '2') return 1;
	return 0;
}

static int
type_contains_time(arg_t *arg, asn1p_expr_t *expr,
                   const asn1p_expr_t **seen, int depth) {
	asn1p_expr_t *term;
	asn1p_expr_t *m;
	int i;

	if(!expr || depth >= 64) return 0;
	for(i = 0; i < depth; i++) {
		if(seen[i] == expr) return 0;
	}
	seen[depth] = expr;

	if(class_field_own_composite(arg, expr)) {
		asn1p_expr_t *fe = class_field_own_type(arg, expr);
		if(fe && type_contains_time(arg, fe, seen, depth + 1))
			return 1;
	}

	term = asn1f_find_terminal_type_ex(arg->asn, arg->ns, expr);
	if(!term) return 0;
	if(term->expr_type == ASN_BASIC_UTCTime
	   || term->expr_type == ASN_BASIC_GeneralizedTime
	   || IS_USEFUL_TIME(term->expr_type))
		return 1;

	if(term->expr_type & ASN_CONSTR_MASK) {
		for(i = 0; i < depth + 1; i++) {
			if(i < depth && seen[i] == term) return 0;
		}
		if(depth + 1 >= 64) return 0;
		seen[depth + 1] = term;
		TQ_FOR(m, &(term->members), next) {
			if(type_contains_time(arg, m, seen, depth + 2))
				return 1;
		}
	}
	return 0;
}

/*
 * The descriptor expression emit_member_table prints for ".type" of a member
 * with a constructed DEFAULT, put in dsc. Returns 1 when the descriptor is an
 * inline one (defined in this file after the callbacks).
 */
static int
constructed_default_descriptor(arg_t *arg, asn1p_expr_t *expr, char *dsc,
                               size_t dsc_size) {
	int complex_type = (expr->expr_type & ASN_CONSTR_MASK) != 0;

	if(!complex_type && class_field_own_composite(arg, expr)) {
		/* A member typed by a class field whose type is written in the
		 * class: a copy with a descriptor of its own, named after the
		 * member */
		asn1p_expr_t *fe = class_field_own_type(arg, expr);
		int idx = class_field_copy_index(arg, expr, fe);
		snprintf(dsc, dsc_size, "asn_DEF_%s_%d", MKID(expr), idx);
		complex_type = 1;
	} else if(complex_type) {
		snprintf(dsc, dsc_size, "asn_DEF_%s_%d", MKID(expr),
			expr->_type_unique_index);
	} else {
		snprintf(dsc, dsc_size, "asn_DEF_%s",
			asn1c_type_name_def(arg, expr));
	}
	return complex_type;
}

/* The declaration of an inline descriptor ahead of its definition */
static void
emit_constructed_default_decl(arg_t *arg, int complex_type, const char *dsc) {
	if(!complex_type) return;
	if(arg->flags & A1C_ALL_DEFS_GLOBAL)
		OUT("extern asn_TYPE_descriptor_t %s;\n", dsc);
	else
		OUT("static asn_TYPE_descriptor_t %s;\n", dsc);
}

static int
try_inline_constructed_default(arg_t *arg, asn1p_expr_t *expr, int out) {
	int save_target = arg->target->target;
	xd_buf_t x = { NULL, 0, 0 };
	char pv[160], dsc[320];
	size_t i;
	int complex_type;

	if(!xd_default_xml(arg, expr, &x)) {
		free(x.b);
		return 0;
	}
	default_comment_text(expr->marker.default_value, pv, sizeof(pv));
	if(!out) {
		default_callbacks_ref(arg, expr, pv);
		free(x.b);
		return 1;
	}
	complex_type = constructed_default_descriptor(arg, expr, dsc, sizeof(dsc));

	REDIR(OT_STAT_DEFS);
	emit_constructed_default_decl(arg, complex_type, dsc);
	OUT("static int asn_DFL_%d_set(void **sptr) {\n", asn1c_static_index(arg, expr, "DFL", 0));
	INDENT(+1);
	OUT("/* DEFAULT %s */\n", pv);
	OUT("static const char lit[] =\n");
	OUT("\t\"<d>");
	for(i = 0; i < x.n; i++) {
		unsigned char c = (unsigned char)x.b[i];
		if(c == '"' || c == '\\' || c == '?' || c < 0x20 || c >= 0x7f)
			OUT("\\%03o", c);
		else
			OUT("%c", c);
	}
	OUT("</d>\";\n");
	if(xd_has_mark(x.b, x.n)) {
		/* a base 2 REAL of the value keeps its base: its marked text */
		OUT("extern const asn_codec_ctx_t asn_xer_mark_base_ctx;\n");
		OUT("asn_dec_rval_t rv;\n");
		OUT("\n");
		OUT("if(*sptr) ASN_STRUCT_RESET(%s, *sptr);\n", dsc);
		OUT("rv = %s.op->xer_decoder(&asn_xer_mark_base_ctx, &%s, sptr, \"d\",\n", dsc, dsc);
	} else {
		OUT("asn_codec_ctx_t ctx;\n");
		OUT("asn_dec_rval_t rv;\n");
		OUT("\n");
		OUT("memset(&ctx, 0, sizeof(ctx));\n");
		OUT("if(*sptr) ASN_STRUCT_RESET(%s, *sptr);\n", dsc);
		OUT("rv = %s.op->xer_decoder(&ctx, &%s, sptr, \"d\",\n", dsc, dsc);
	}
	OUT("\tlit, sizeof(lit) - 1);\n");
	OUT("return rv.code == RC_OK ? 0 : -1;\n");
	INDENT(-1);
	OUT("}\n");

	OUT("static int asn_DFL_%d_cmp(const void *sptr) {\n", asn1c_static_index(arg, expr, "DFL", 0));
	INDENT(+1);
	OUT("void *dv = 0;\n");
	OUT("int r;\n");
	OUT("\n");
	OUT("if(!sptr) {\n");
	OUT("\treturn -1; /* No value is not a default value */\n");
	OUT("}\n");
	OUT("if(asn_DFL_%d_set(&dv)) {\n", asn1c_static_index(arg, expr, "DFL", 0));
	OUT("\tASN_STRUCT_FREE(%s, dv);\n", dsc);
	OUT("\treturn -1;\n");
	OUT("}\n");
	{
		const asn1p_expr_t *seen[64];
		if(type_contains_time(arg, expr, seen, 0))
			OUT("r = asn_default_cmp(&%s, sptr, dv);\n", dsc);
		else
			OUT("r = %s.op->compare_struct(&%s, sptr, dv);\n", dsc, dsc);
	}
	OUT("ASN_STRUCT_FREE(%s, dv);\n", dsc);
	OUT("return r;\n");
	INDENT(-1);
	OUT("}\n");
	REDIR(save_target);
	free(x.b);
	return 1;
}

/* A C string literal of the XER document <d>...</d> */
static void
emit_default_xml_literal(arg_t *arg, const xd_buf_t *x) {
	size_t i;

	OUT("\"<d>");
	for(i = 0; i < x->n; i++) {
		unsigned char c = (unsigned char)x->b[i];
		if(c == '"' || c == '\\' || c == '?' || c < 0x20 || c >= 0x7f)
			OUT("\\%03o", c);
		else
			OUT("%c", c);
	}
	OUT("</d>\"");
}

/*
 * A DEFAULT "Type : Value" of a member with a table constraint: the callbacks
 * set and compare the alternatives of the open type which are of that type and
 * permit the value (X.680 25.12). There may be none: in an extensible object
 * set the value then stays absent; in a closed one it breaks the constraint
 * (X.682 10.6 a) and is refused.
 */
static int
emit_open_type_default(arg_t *arg, asn1p_expr_t *choice,
                       const asn1p_ioc_table_t *ioct) {
	asn1p_expr_t *memb = arg->expr;
	asn1p_value_t *dv;
	asn1p_expr_t *type, *alt;
	int save_target = arg->target->target;
	struct { unsigned present, flags; xd_buf_t x; } *alts;
	int n = 0, present = 0, typed = 0, failed = 0, ret = 0, idx, i;
	char why[512] = "";
	char pv[160];

	TQ_FOR(alt, &(choice->members), next) typed++;
	dv = memb->marker.default_value;
	type = dv->value.open_type.type->value.v_type;
	alts = calloc(typed ? typed : 1, sizeof(*alts));
	if(!alts) return -1;
	typed = 0;

	if(check_written_default(arg, memb)) {
		free(alts);
		return -1;
	}

	TQ_FOR(alt, &(choice->members), next) {
		asn1p_expr_t tmp = *alt;
		if(alt->expr_type == A1TC_EXTENSIBLE) continue;
		present++;
		if(!asn1c_open_type_is(arg, alt, type)) continue;
		typed++;
		tmp.marker.default_value = dv->value.open_type.value;
		tmp.marker.flags |= EM_DEFAULT & ~EM_INDIRECT;
		if(xd_default_xml(arg, &tmp, &alts[n].x)) {
			const asn1p_expr_t *seen[64];
			alts[n].present = present;
			if(xd_has_mark(alts[n].x.b, alts[n].x.n)) alts[n].flags |= 1;
			if(type_contains_time(arg, alt, seen, 0)) alts[n].flags |= 2;
			n++;
		} else {
			free(alts[n].x.b);
			alts[n].x.b = NULL;
			alts[n].x.n = alts[n].x.cap = 0;
			snprintf(why, sizeof(why), "%s", xd_msg);
			if(!xd_fatal) failed = 1;
		}
	}

	default_comment_text(dv->value.open_type.value, pv, sizeof(pv));
	if(!n && !ioct->extensible && !written_in_part(type)) {
		if(failed) {
			FATAL("DEFAULT of member %s at line %d is not supported: %s",
			      memb->Identifier, memb->_lineno, why);
		} else {
			FATAL(DEFAULT_NOT_IN_SET, memb->Identifier, memb->_lineno,
			      typed ? ": " : "", typed ? why : "");
		}
		ret = -1;
	} else if(failed) {
		WARNING("DEFAULT of member %s at line %d is not used%s: %s",
			memb->Identifier, memb->_lineno,
			n ? " for every object" : "", why);
	}

	if(ret == 0 && n) {
		const char *dsc_name;
		char dsc[320];
		snprintf(dsc, sizeof(dsc), "asn_DEF_%s_%d", MKID(choice),
			 choice->_type_unique_index);
		dsc_name = dsc;
		memb->_mark |= TM_OPEN_DEFAULT;
		if(n == 1) memb->_mark |= TM_OPEN_DEFAULT_ONE;
		idx = asn1c_static_index(arg, memb, "DFL", 0);

		REDIR(OT_STAT_DEFS);
		if(!choice->_type_referenced)
			OUT("static ");
		else
			OUT("extern ");
		OUT("asn_TYPE_descriptor_t %s;\n", dsc_name);
		OUT("/* DEFAULT %s */\n", pv);
		OUT("static const asn_open_type_default_t asn_DFL_%d_alts[] = {\n",
		    idx);
		for(i = 0; i < n; i++) {
			OUT("\t{ %u, %u, ", alts[i].present, alts[i].flags);
			emit_default_xml_literal(arg, &alts[i].x);
			OUT(" },\n");
		}
		OUT("};\n");
		OUT("static int asn_DFL_%d_cmp(const void *sptr) {\n", idx);
		OUT("\treturn OPEN_TYPE_default_cmp(&%s, sptr,\n", dsc_name);
		OUT("\t\tasn_DFL_%d_alts, %d);\n", idx, n);
		OUT("}\n");
		OUT("static int asn_DFL_%d_set(void **sptr) {\n", idx);
		OUT("\treturn OPEN_TYPE_default_set(&%s, sptr,\n", dsc_name);
		OUT("\t\tasn_DFL_%d_alts, %d);\n", idx, n);
		OUT("}\n");
		REDIR(save_target);
	}

	for(i = 0; i < n; i++) free(alts[i].x.b);
	free(alts);
	return ret;
}

/*
 * A DEFAULT "Type : Value" of an open type which no component relation selects
 * a type for: the member holds the bytes of some type.
 */
static int
open_type_raw_default(const asn1p_expr_t *expr) {
	const asn1p_constraint_t *crc;

	if(!expr->marker.default_value
	   || expr->marker.default_value->type != ATV_OPEN_TYPE)
		return 0;
	crc = asn1p_get_component_relation_constraint(
		expr->combined_constraints);
	return !crc || crc->el_count <= 1;
}

/* COMPONENTS OF in a type written in a value is not expanded: nothing can be
 * told of such a type */
static int
written_in_part(const asn1p_expr_t *type) {
	const asn1p_expr_t *m;

	TQ_FOR(m, &(type->members), next) {
		if(m->expr_type == A1TC_COMPONENTS_OF || written_in_part(m))
			return 1;
	}
	return 0;
}

/* The value of a DEFAULT "Type : Value" shall be a value of the type written
 * with it (X.681 14.8). -1 where it is not; what cannot be told is accepted. */
static int
check_written_default(arg_t *arg, asn1p_expr_t *memb) {
	const asn1p_value_t *dv = memb->marker.default_value;
	asn1p_expr_t *type = dv->value.open_type.type->value.v_type;
	asn1p_expr_t tmp = *type;
	xd_buf_t x = { NULL, 0, 0 };
	int ret = 0;

	tmp.marker.default_value = dv->value.open_type.value;
	tmp.marker.flags |= EM_DEFAULT & ~EM_INDIRECT;
	if(!tmp.Identifier) tmp.Identifier = memb->Identifier;
	/* a type written in place is of the module of the member */
	if(!tmp.module) tmp.module = memb->module;
	xd_missing = 0;
	if(written_in_part(type)) return 0;
	if(!xd_default_xml(arg, &tmp, &x) && (xd_fatal || xd_missing)) {
		FATAL("DEFAULT of member %s at line %d: %s", memb->Identifier,
		      memb->_lineno, xd_msg);
		ret = -1;
	}
	free(x.b);
	return ret;
}

/*
 * X.682 10.6 a) for CL.&T ({S}) without a component relation: 0 where the
 * closed set S gives no type which has the DEFAULT, else (also where this
 * cannot be told) 1.
 */
static int
raw_default_permitted(arg_t *arg, asn1p_expr_t *memb) {
	const asn1p_value_t *dv = memb->marker.default_value;
	asn1p_expr_t *type = dv->value.open_type.type->value.v_type;
	const asn1p_constraint_t *crc;
	const asn1p_ref_t *ref;
	const asn1p_ioc_table_t *ioct;
	asn1p_expr_t *objset;
	const char *field;
	size_t row, col;

	crc = asn1p_get_component_relation_constraint(memb->constraints);
	if(!crc || crc->el_count < 1 || !crc->elements[0]
	   || crc->elements[0]->type != ACT_EL_VALUE
	   || !crc->elements[0]->value
	   || crc->elements[0]->value->type != ATV_REFERENCED)
		return 1;
	if(!memb->reference || memb->reference->comp_count != 2
	   || memb->reference->components[1].lex_type != RLT_AmpUppercase)
		return 1;
	field = memb->reference->components[1].name;
	ref = crc->elements[0]->value->value.reference;
	objset = WITH_MODULE_NAMESPACE(
		arg->expr->module, expr_ns,
		asn1f_lookup_symbol_ex(arg->asn, expr_ns, arg->expr, ref));
	if(!objset || !objset->ioc_table) return 1;
	ioct = objset->ioc_table;
	if(ioct->extensible || written_in_part(type)) return 1;

	for(row = 0; row < ioct->rows; row++) {
		for(col = 0; col < ioct->row[row]->columns; col++) {
			const struct asn1p_ioc_cell_s *cell =
				&ioct->row[row]->column[col];
			asn1p_expr_t tmp;
			xd_buf_t x = { NULL, 0, 0 };
			int ok;

			if(!cell->field->Identifier
			   || strcmp(cell->field->Identifier, field)
			   || !cell->value
			   || !asn1c_open_type_is(arg, cell->value, type))
				continue;
			/* the type of the row may be subtyped (X.680 51.1) */
			tmp = *cell->value;
			tmp.marker.default_value = dv->value.open_type.value;
			tmp.marker.flags |= EM_DEFAULT & ~EM_INDIRECT;
			if(!tmp.Identifier) tmp.Identifier = memb->Identifier;
			if(!tmp.module) tmp.module = memb->module;
			ok = xd_default_xml(arg, &tmp, &x) || !xd_fatal;
			free(x.b);
			if(ok) return 1;
		}
	}
	return 0;
}

/*
 * Its bytes prove that they are the value of the DEFAULT only in DER, for a
 * built-in type with a universal tag of its own: there DER leaves the value
 * out (X.690 11.5). All else is written as it is, and nothing is filled in.
 */
static int
try_inline_raw_default(arg_t *arg, asn1p_expr_t *expr, int out) {
	const asn1p_value_t *dv = expr->marker.default_value;
	asn1p_expr_t *type = dv->value.open_type.type->value.v_type;
	asn1p_expr_t tmp = *type;
	int save_target = arg->target->target;
	xd_buf_t x = { NULL, 0, 0 };
	char name[64], pv[160];
	const char *s;
	size_t i;
	asn1p_expr_type_e etype;
	int idx;

	if(out) {
		if(check_written_default(arg, expr)) return -1;
		if(!raw_default_permitted(arg, expr)) {
			FATAL(DEFAULT_NOT_IN_SET, expr->Identifier, expr->_lineno,
			      "", "");
			return -1;
		}
	}
	etype = asn1c_open_type_builtin(arg, type);
	s = etype ? ASN_EXPR_TYPE2STR(etype) : NULL;
	if(!s) return 0;
	for(i = 0; s[i] && i + 1 < sizeof(name); i++)
		name[i] = (s[i] == ' ' || s[i] == '-') ? '_' : s[i];
	name[i] = '\0';

	tmp.marker.default_value = dv->value.open_type.value;
	tmp.marker.flags |= EM_DEFAULT & ~EM_INDIRECT;
	if(!tmp.Identifier) tmp.Identifier = expr->Identifier;
	if(!xd_default_xml(arg, &tmp, &x)) {
		free(x.b);
		if(!out) return 0;
		if(xd_fatal) {
			FATAL("DEFAULT of member %s: %s", expr->Identifier, xd_msg);
			return -1;
		}
		WARNING("DEFAULT of member %s at line %d is not used: %s",
			expr->Identifier, expr->_lineno, xd_msg);
		return 0;
	}
	default_comment_text(dv->value.open_type.value, pv, sizeof(pv));
	idx = asn1c_static_index(arg, expr, "DFL", 0);
	if(!out) {
		if(C99_MODE) OUT(".default_value_cmp = ");
		OUT("&asn_DFL_%d_cmp,\t/* Compare DEFAULT %s */\n", idx, pv);
		if(C99_MODE) OUT(".default_value_set = ");
		OUT("0,\t/* not filled in */\n");
		free(x.b);
		return 1;
	}
	GEN_INCLUDE_STD("OPEN_TYPE_raw");
	/* the header of the type, as for a member of it: not always the name
	 * of its descriptor (TIME_type.h, RELATIVE-OID.h) */
	{
		asn1p_expr_t builtin = *type;
		char buf[80];
		const char *inc = buf;
		builtin.expr_type = etype;
		builtin.meta_type = AMT_TYPE;
		builtin.reference = NULL;
		if(etype == ASN_BASIC_INTEGER || etype == ASN_BASIC_ENUMERATED
		   || etype == ASN_BASIC_REAL) {
			/* not the Native type of a member */
			snprintf(buf, sizeof(buf),
				 arg->flags & A1C_INCLUDES_QUOTED
				 ? "\"%s.h\"" : "<%s.h>", name);
		} else {
			inc = asn1c_type_name(arg, &builtin, TNF_INCLUDE);
		}
		GEN_INCLUDE(inc);
	}
	REDIR(OT_STAT_DEFS);
	OUT("static int asn_DFL_%d_cmp(const void *sptr) {\n", idx);
	OUT("\t/* DEFAULT %s */\n", pv);
	OUT("\treturn OPEN_TYPE_raw_default_cmp(&asn_DEF_%s,\n", name);
	OUT("\t\t");
	emit_default_xml_literal(arg, &x);
	OUT(", sptr);\n");
	OUT("}\n");
	REDIR(save_target);
	free(x.b);
	return 1;
}

/*
 * Emit `static const uint8_t defv[] = { ... };` holding the minimal
 * two's-complement big-endian representation of v (X.690 8.3.2).
 */
static void
emit_default_integer_bytes(arg_t *arg, asn1c_integer_t v) {
	uint8_t buf[sizeof(v) + 1];
	uint8_t *bp = buf;
	const uint8_t *p;

	do {
		*bp++ = (uint8_t)(v & 0xff);
		v >>= 8;
	} while(!((v == 0 && !(bp[-1] & 0x80))
		  || (v == -1 && (bp[-1] & 0x80))));

	OUT("static const uint8_t defv[] = { ");
	for(p = bp - 1; p >= buf; p--) {
		OUT("0x%02x%s", *p, (p > buf) ? ", " : "");
	}
	OUT(" };\n");
}

/*
 * A DEFAULT of a constructed type which the generator does not convert is
 * left out: a value equal to it is then encoded (X.690 11.5, X.691 19.5,
 * X.696 31.9) and an absent member is not filled in. Say so, once.
 */
static void
warn_default_not_generated(arg_t *arg, asn1p_expr_t *expr, const char *why) {
	static char **warned;
	static size_t nwarned;
	const char *mod = expr->module ? expr->module->ModuleName : "?";
	char key[512], **w;
	size_t i;

	snprintf(key, sizeof(key), "%s:%d:%s", mod, expr->_lineno,
		expr->Identifier ? expr->Identifier : "?");
	for(i = 0; i < nwarned; i++)
		if(!strcmp(warned[i], key)) return;
	w = realloc(warned, (nwarned + 1) * sizeof(*warned));
	if(w) {
		warned = w;
		if((warned[nwarned] = strdup(key))) nwarned++;
	}
	WARNING("The DEFAULT of member %s at line %d of module %s is not "
		"generated (%s): a value equal to it is encoded and an absent "
		"member is not filled in",
		expr->Identifier ? expr->Identifier : "?", expr->_lineno, mod, why);
}

static int
try_inline_default(arg_t *arg, asn1p_expr_t *expr, int out) {
	int save_target = arg->target->target;
	asn1p_expr_type_e etype = expr_get_type(arg, expr);
	int fits_long = 0;
	int fits_int64 = 0;
	int dfl_unsigned = 0;
	const char *why = NULL;
	int fatal = 0;

	/* Made with the alternatives of the open type, see
	 * emit_open_type_default() */
	if(expr->_mark & TM_OPEN_DEFAULT) {
		if(!out) {
			char pv[160];
			default_comment_text(
				expr->marker.default_value->value.open_type.value,
				pv, sizeof(pv));
			default_callbacks_ref(arg, expr, pv);
		}
		return 1;
	}

	if(expr->marker.default_value
	   && expr->marker.default_value->type == ATV_OPEN_TYPE)
		return open_type_raw_default(expr)
			       ? try_inline_raw_default(arg, expr, out)
			       : 0;

	if(!default_callbacks_check(arg, expr, &why, &fatal)) {
		/* A DEFAULT that is wrong (a BMPString / UniversalString
		 * literal that cannot be converted, an unknown bit name, an
		 * unresolvable OBJECT IDENTIFIER arc) must stop the
		 * generation, not drop the DEFAULT. */
		if(fatal && why && expr->marker.default_value) {
			if(!out)
				return 0;
			FATAL("DEFAULT of member %s: %s", expr->Identifier, why);
			return -1;
		}
		if(out && why && expr->marker.default_value
		   && (xd_is_constructed4(etype) || etype == ASN_CONSTR_CHOICE))
			warn_default_not_generated(arg, expr, why);
		return 0;
	}

	switch(etype) {
	case ASN_BASIC_BOOLEAN:
		fits_long = 1;
        /* Fall through */
	case ASN_BASIC_INTEGER:
	case ASN_BASIC_ENUMERATED: {
		asn1c_integer_t dv_int = expr->marker.default_value->value.v_integer;
		if(!fits_long)
			fits_long = asn1c_type_fits_long(arg, expr)!=FL_NOTFIT;
		/* A native member (asn_int_t, asn_uint_t) cannot hold every
		 * number: never write another one. */
		if(out && etype == ASN_BASIC_INTEGER && fits_long) {
			int u = asn1c_type_fits_long(arg, expr) == FL_FITS_UNSIGN;
			if(dv_int < (u ? 0 : (asn1c_integer_t)INT64_MIN)
			   || dv_int > (u ? (asn1c_integer_t)UINT64_MAX
					  : (asn1c_integer_t)INT64_MAX)) {
				char nbuf[48];
				FATAL("%s: the DEFAULT %s of member %s at line %d "
					"does not fit the %s that holds it in C%s",
					expr->module->ModuleName,
					PER_bound_string(nbuf, sizeof nbuf, dv_int),
					expr->Identifier, expr->_lineno,
					u ? "asn_uint_t" : "asn_int_t",
					(arg->flags & A1C_USE_WIDE_TYPES)
						? "" : "; use -fwide-types");
				return -1;
			}
		}
		dfl_unsigned = dv_int > (asn1c_integer_t)9223372036854775807LL;
		fits_int64 = (dv_int >= (asn1c_integer_t)(-9223372036854775807LL - 1)
			      && dv_int <= (asn1c_integer_t)18446744073709551615ULL);
		if(fits_long && !dv_int)
			expr->marker.flags &= ~EM_INDIRECT;
		if(!out) {
            if(C99_MODE) OUT(".default_value_cmp = ");
			OUT("&asn_DFL_%d_cmp_%s,",
				asn1c_static_index(arg, expr, default_name_suffix(dv_int), 0),
				default_name_suffix(dv_int));
            OUT("\t/* Compare DEFAULT %s */\n",
				asn1p_itoa(dv_int));
            if(C99_MODE) OUT(".default_value_set = ");
			OUT("&asn_DFL_%d_set_%s,",
				asn1c_static_index(arg, expr, default_name_suffix(dv_int), 0),
				default_name_suffix(dv_int));
            OUT("\t/* Set DEFAULT %s */\n",
				asn1p_itoa(dv_int));
			return 1;
		}
		REDIR(OT_STAT_DEFS);

		OUT("static int asn_DFL_%d_cmp_%s(const void *sptr) {\n",
			asn1c_static_index(arg, expr, default_name_suffix(dv_int), 0),
			default_name_suffix(dv_int));
		INDENT(+1);
		if(!fits_long && !fits_int64)
			emit_default_integer_bytes(arg, dv_int);
		OUT("const %s *st = sptr;\n", asn1c_type_name(arg, expr, TNF_CTYPE));
		if(!fits_long && fits_int64)	/* declared before any statement (C89) */
			OUT("%s value;\n", dfl_unsigned ? "asn_uint_t" : "asn_int_t");
		OUT("\n");
		if(!fits_long && !fits_int64) {
			OUT("if(!st || !st->buf || st->size == 0) {\n");
			OUT("\treturn -1; /* No value is not a default value */\n");
			OUT("}\n");
			OUT("\n");
			OUT("/* Test default value %s */\n", asn1p_itoa(dv_int));
			OUT("return (asn_INTEGER_cmp_bound(st, defv, sizeof(defv)) != 0);\n");
		} else {
			OUT("if(!st) {\n");
			OUT("\treturn -1; /* No value is not a default value */\n");
			OUT("}\n");
			OUT("\n");
			OUT("/* Test default value %s */\n", asn1p_itoa(dv_int));
			if(etype == ASN_BASIC_BOOLEAN && dv_int) {
				/* Any non-zero value of a BOOLEAN_t is TRUE */
				OUT("return (*st == 0);\n");
			} else if(fits_long) {
				OUT("return (*st != %s);\n", default_c_literal(dv_int));
			} else {
				OUT("if(asn_INTEGER2%s64(st, &value))\n",
					dfl_unsigned ? "uint" : "int");
				OUT("\treturn -1;\n");
				OUT("return (value != %s);\n", default_c_literal(dv_int));
			}
		}
		INDENT(-1);
		OUT("}\n");

		OUT("static int asn_DFL_%d_set_%s(void **sptr) {\n",
			asn1c_static_index(arg, expr, default_name_suffix(dv_int), 0),
			default_name_suffix(dv_int));
		INDENT(+1);
		if(!fits_long && !fits_int64)
			emit_default_integer_bytes(arg, dv_int);
		OUT("%s *st = *sptr;\n", asn1c_type_name(arg, expr, TNF_CTYPE));
		if(!fits_long && !fits_int64) {
			OUT("uint8_t *buf = MALLOC(sizeof(defv));\n");
			OUT("\n");
			OUT("if(!buf) return -1;\n");
			OUT("memcpy(buf, defv, sizeof(defv));\n");
			OUT("\n");
			OUT("if(st) {\n");
			OUT("\tFREEMEM(st->buf);\n");
			OUT("} else {\n");
			OUT("\tst = asn__struct_new(sptr, sizeof(*st));\n");
			OUT("\tif(!st) { FREEMEM(buf); return -1; }\n");
			OUT("}\n");
			OUT("\n");
			OUT("/* Install default value %s */\n", asn1p_itoa(dv_int));
			OUT("st->buf = buf;\n");
			OUT("st->size = sizeof(defv);\n");
			OUT("return 0;\n");
		} else {
			OUT("\n");
			OUT("if(!st) {\n");
			OUT("\tst = asn__struct_new(sptr, sizeof(*st));\n");
			OUT("\tif(!st) return -1;\n");
			OUT("}\n");
			OUT("\n");
			OUT("/* Install default value %s */\n", asn1p_itoa(dv_int));
			if(fits_long) {
				OUT("*st = %s;\n", default_c_literal(dv_int));
				OUT("return 0;\n");
			} else {
				OUT("return asn_%s642INTEGER(st, %s);\n",
					dfl_unsigned ? "uint" : "int",
					default_c_literal(dv_int));
			}
		}
		INDENT(-1);
		OUT("}\n");

		REDIR(save_target);
		return 1;
	}
	case ASN_BASIC_NULL:
		return try_inline_null_default(arg, expr, out);
	case ASN_BASIC_REAL:
		return try_inline_real_default(arg, expr, out);
	case ASN_BASIC_BIT_STRING:
		if(expr_elements_count(arg, expr))
			return try_inline_namedbit_default(arg, expr, out);
		return try_inline_blob_default(arg, expr, etype, out);
	case ASN_BASIC_OCTET_STRING:
		return try_inline_blob_default(arg, expr, etype, out);
	case ASN_BASIC_OBJECT_IDENTIFIER:
	case ASN_BASIC_RELATIVE_OID:
		return try_inline_oid_default(arg, expr,
			etype == ASN_BASIC_RELATIVE_OID, out);
	case ASN_CONSTR_SEQUENCE:
	case ASN_CONSTR_SET:
	case ASN_CONSTR_SEQUENCE_OF:
	case ASN_CONSTR_SET_OF:
	case ASN_CONSTR_CHOICE:
		return try_inline_constructed_default(arg, expr, out);
	case ASN_BASIC_UTCTime:
	case ASN_BASIC_GeneralizedTime:
	case ASN_BASIC_TIME:
	case ASN_BASIC_DATE:
	case ASN_BASIC_TIME_OF_DAY:
	case ASN_BASIC_DATE_TIME:
	case ASN_BASIC_DURATION:
	default:
	  if((etype & ASN_STRING_MASK) || etype == ASN_BASIC_UTCTime
	     || etype == ASN_BASIC_GeneralizedTime || IS_USEFUL_TIME(etype)) {
		if(!out) {
            if(C99_MODE) OUT(".default_value_cmp = ");
			OUT("&asn_DFL_%d_cmp,\t/* Compare DEFAULT \"",
				asn1c_static_index(arg, expr, "DFL", 0));
			out_comment_text(arg, (const char *)
				expr->marker.default_value->value.string.buf);
			OUT("\" */\n");
            if(C99_MODE) OUT(".default_value_set = ");
			OUT("&asn_DFL_%d_set,\t/* Set DEFAULT \"",
				asn1c_static_index(arg, expr, "DFL", 0));
			out_comment_text(arg, (const char *)
				expr->marker.default_value->value.string.buf);
			OUT("\" */\n");
			return 1;
		}
		REDIR(OT_STAT_DEFS);

        OUT("static int asn_DFL_%d_cmp(const void *sptr) {\n",
            asn1c_static_index(arg, expr, "DFL", 0));
        INDENT(+1);
        emit_default_string_value(arg, etype, expr->marker.default_value);
        OUT("const %s *st = sptr;\n", asn1c_type_name(arg, expr, TNF_CTYPE));
        OUT("\n");
        OUT("if(!st) {\n");
        OUT("\treturn -1; /* No value is not a default value */\n");
        OUT("}\n");
		OUT("\n");
        if(etype == ASN_BASIC_UTCTime) {
            OUT("return UTCTime_default_cmp(st, defv, sizeof(defv) - 1);\n");
        } else if(etype == ASN_BASIC_GeneralizedTime) {
            OUT("return GeneralizedTime_default_cmp(st, defv, sizeof(defv) - 1);\n");
        } else if(IS_USEFUL_TIME(etype)) {
            OUT("return %s_default_cmp(st, defv, sizeof(defv) - 1);\n",
                etype == ASN_BASIC_TIME ? "TIME"
                : etype == ASN_BASIC_DATE ? "DATE"
                : etype == ASN_BASIC_TIME_OF_DAY ? "TIME_OF_DAY"
                : etype == ASN_BASIC_DATE_TIME ? "DATE_TIME" : "DURATION");
        } else {
            OUT("if(st->size == (sizeof(defv) - 1)\n");
            OUT("&& memcmp(st->buf, &defv, sizeof(defv) - 1) == 0)\n");
            OUT("\treturn 0;\n");
            OUT("return 1;\n");
        }
		INDENT(-1);
		OUT("}\n");

        OUT("static int asn_DFL_%d_set(void **sptr) {\n",
            asn1c_static_index(arg, expr, "DFL", 0));
        INDENT(+1);
		emit_default_string_value(arg, etype, expr->marker.default_value);
		OUT("%s *st = *sptr;\n", asn1c_type_name(arg, expr, TNF_CTYPE));
        OUT("uint8_t *nstr = MALLOC(sizeof(defv));\n");
		OUT("\n");
        OUT("if(!nstr) return -1;\n");
        OUT("memcpy(nstr, defv, sizeof(defv));\n");
        OUT("\n");
		OUT("if(st) {\n");
		OUT("\tFREEMEM(st->buf);\n");
		OUT("} else {\n");
		OUT("\tst = asn__struct_new(sptr, sizeof(*st));\n");
		OUT("\tif(!st) { FREEMEM(nstr); return -1; }\n");
		OUT("}\n");
		OUT("st->buf = nstr;\n");
        OUT("st->size = sizeof(defv) - 1;\n");
		OUT("\n");
		OUT("return 0;\n");
		INDENT(-1);
		OUT("}\n");

		REDIR(save_target);
		return 1;
	  }
	  break;
	}
	return 0;
}

/*
 * -fopen-type-unknown: the number of alternatives of the open type CHOICE
 * built over column `column` of the set (asn1c_lang_C_OpenType: one per
 * distinct type, rows without one skipped). <T>_PR_unknown is one more.
 */
static int
open_type_alt_count(asn1p_t *asn,
                    const asn1c_ioc_table_and_objset_t *opt_ioc,
                    size_t column) {
    int n = 0;
    for(size_t row = 0; row < opt_ioc->ioct->rows; row++) {
        const asn1p_expr_t *v = opt_ioc->ioct->row[row]->column[column].value;
        size_t prev;
        if(!v) continue;
        for(prev = 0; prev < row; prev++) {
            const asn1p_expr_t *pv =
                opt_ioc->ioct->row[prev]->column[column].value;
            if(pv && asn1c_open_type_same(asn, pv, v)) break;
        }
        if(prev == row) n++;
    }
    return n;
}

/*
 * True when `memb` has a DEFAULT value (EM_DEFAULT without being just
 * OPTIONAL; matches go_member_is_default).
 */
static int
selector_member_is_default(const asn1p_expr_t *memb) {
    return memb && memb->marker.default_value
           && (memb->marker.flags & (EM_DEFAULT & ~EM_INDIRECT))
                  == (EM_DEFAULT & ~EM_INDIRECT);
}

/* The outermost type that holds the component e (the C file it is made in) */
static const asn1p_expr_t *
selector_top_type(const asn1p_expr_t *e) {
    while(e->parent_expr) e = e->parent_expr;
    return e;
}

/*
 * A REAL or constructed DEFAULT of an indirect key member cannot be written
 * as a constant in the selector: the selector builds the value with the
 * set callback of the member's DEFAULT (asn_DFL_<n>_set), which the member
 * table uses to the same end, and frees it before it returns. True when the
 * member has such callbacks in the file of the selector; *dsc is then the
 * descriptor expression that frees the value, *decl is 1 when it is an inline
 * descriptor that is declared ahead of its definition.
 */
static int
selector_dynamic_default(arg_t *arg, asn1p_expr_t *memb, char *dsc,
                         size_t dsc_size, int *decl) {
    asn1p_expr_type_e etype;
    const char *why = NULL;
    int fatal = 0;

    *decl = 0;
    if(!selector_member_is_default(memb)
       || !(memb->marker.flags & EM_INDIRECT)
       || selector_top_type(memb) != selector_top_type(arg->expr))
        return 0;
    etype = expr_get_type(arg, memb);
    switch(etype) {
    case ASN_BASIC_REAL: {
        int is_float, is_wide;
        if(!default_callbacks_check(arg, memb, &why, &fatal)) return 0;
        real_member_rep(arg, memb, &is_float, &is_wide);
        snprintf(dsc, dsc_size, "%s",
                 is_wide ? "asn_DEF_REAL" : "asn_DEF_NativeReal");
        return 1;
    }
    case ASN_CONSTR_SEQUENCE:
    case ASN_CONSTR_SET:
    case ASN_CONSTR_SEQUENCE_OF:
    case ASN_CONSTR_SET_OF:
    case ASN_CONSTR_CHOICE:
        if(!default_callbacks_check(arg, memb, &why, &fatal)) return 0;
        *decl = constructed_default_descriptor(arg, memb, dsc, dsc_size);
        return 1;
    default:
        return 0;
    }
}

/*
 * Ahead of select_*_type: what its use of the callbacks of the DEFAULT of
 * the key member needs declared (the callbacks follow the selector).
 */
static void
emit_selector_default_decls(arg_t *arg, asn1p_expr_t *memb) {
    char dsc[320];
    int decl;
    if(!selector_dynamic_default(arg, memb, dsc, sizeof(dsc), &decl)) return;
    emit_constructed_default_decl(arg, decl, dsc);
    OUT("static int asn_DFL_%d_set(void **sptr);\n", asn1c_static_index(arg, memb, "DFL", 0));
}

/* Free the default value that emit_selector_default_or_absent() made */
static void
emit_selector_default_free(arg_t *arg, asn1p_expr_t *memb) {
    char dsc[320];
    int decl;
    if(!selector_dynamic_default(arg, memb, dsc, sizeof(dsc), &decl)) return;
    OUT("if(dfl_ptr) ASN_STRUCT_FREE(%s, dfl_ptr);\n", dsc);
}

/*
 * Emit the null-check (or DEFAULT substitution) for an indirect
 * constraining key member inside select_*_type. An omitted DEFAULT member
 * has its default value (X.680 25.12, 27.4), so it is not absent in the
 * sense of X.682 10.18.
 */
static void
emit_selector_default_or_absent(arg_t *arg, asn1p_expr_t *memb) {
    asn1p_expr_type_e etype;
    asn1p_value_t *dv;

    if(!selector_member_is_default(memb)) {
        OUT("if(!memb_ptr) { result.id_absent = 1; return result; }\n");
        OUT("\n");
        return;
    }

    etype = expr_get_type(arg, memb);
    dv = memb->marker.default_value;

    {
        char dsc[320];
        int decl;
        if(selector_dynamic_default(arg, memb, dsc, sizeof(dsc), &decl)) {
            OUT("\n");
            OUT("void *dfl_ptr = 0;\n");
            OUT("if(!memb_ptr) {\n");
            INDENT(+1);
            OUT("if(asn_DFL_%d_set(&dfl_ptr)) {\n",
                asn1c_static_index(arg, memb, "DFL", 0));
            OUT("\tif(dfl_ptr) ASN_STRUCT_FREE(%s, dfl_ptr);\n", dsc);
            OUT("\tresult.id_absent = 1;\n");
            OUT("\treturn result;\n");
            OUT("}\n");
            OUT("memb_ptr = dfl_ptr;\n");
            INDENT(-1);
            OUT("}\n");
            OUT("\n");
            return;
        }
    }

    switch(etype) {
    case ASN_BASIC_BOOLEAN:
        OUT("if(!memb_ptr) {\n");
        INDENT(+1);
        OUT("static const BOOLEAN_t dfl_val = %s;\n",
            dv->value.v_integer ? "1" : "0");
        OUT("memb_ptr = &dfl_val;\n");
        INDENT(-1);
        OUT("}\n");
        OUT("\n");
        return;
    case ASN_BASIC_INTEGER:
    case ASN_BASIC_ENUMERATED: {
        asn1c_integer_t dv_int = dv->value.v_integer;
        enum asn1c_fitslong_e fl = asn1c_type_fits_long(arg, memb);
        OUT("if(!memb_ptr) {\n");
        INDENT(+1);
        if(fl == FL_PRESUMED || fl == FL_FITS_SIGNED) {
            OUT("static const asn_int_t dfl_val = %s;\n",
                default_c_literal(dv_int));
        } else if(fl == FL_FITS_UNSIGN) {
            OUT("static const asn_uint_t dfl_val = %s;\n",
                default_c_literal(dv_int));
        } else {
            emit_default_integer_bytes(arg, dv_int);
            OUT("static const INTEGER_t dfl_val = { (uint8_t *)defv, sizeof(defv) };\n");
        }
        OUT("memb_ptr = &dfl_val;\n");
        INDENT(-1);
        OUT("}\n");
        OUT("\n");
        return;
    }
    case ASN_BASIC_NULL:
        OUT("if(!memb_ptr) {\n");
        INDENT(+1);
        OUT("static const NULL_t dfl_val = 0;\n");
        OUT("memb_ptr = &dfl_val;\n");
        INDENT(-1);
        OUT("}\n");
        OUT("\n");
        return;
    case ASN_BASIC_BIT_STRING: {
        uint8_t *buf = NULL;
        int nbits = 0, fatal = 0;
        const char *why = NULL;
        if(default_bit_string(arg, memb, &buf, &nbits, NULL, NULL, &why,
                              &fatal)) {
            int nbytes = (nbits + 7) / 8;
            int unused = (8 - nbits % 8) % 8;
            OUT("if(!memb_ptr) {\n");
            INDENT(+1);
            if(nbytes > 0) {
                int i;
                OUT("static const uint8_t defv[] = { ");
                for(i = 0; i < nbytes; i++)
                    OUT("0x%02x%s", buf[i], (i + 1 < nbytes) ? ", " : "");
                OUT(" };\n");
                OUT("static const BIT_STRING_t dfl_val = { (uint8_t *)defv, %d, %d, { 0, 0, 0, 0, 0 } };\n",
                    nbytes, unused);
            } else {
                OUT("static const BIT_STRING_t dfl_val = { 0, 0, 0, { 0, 0, 0, 0, 0 } };\n");
            }
            OUT("memb_ptr = &dfl_val;\n");
            INDENT(-1);
            OUT("}\n");
            OUT("\n");
            free(buf);
            return;
        }
        free(buf);
        break;
    }
    case ASN_BASIC_OBJECT_IDENTIFIER:
    case ASN_BASIC_RELATIVE_OID: {
        uint32_t *arcs = NULL;
        size_t na = 0;
        const char *why = NULL;
        int rel = (etype == ASN_BASIC_RELATIVE_OID);
        if(default_oid_value(arg, memb, rel, &arcs, &na, NULL, &why)) {
            uint8_t *oct = calloc(na * 5 + 1, 1);
            size_t n = 0;
            if(oct) {
                for(size_t i = 0; i < na; i++) {
                    uint64_t a = arcs[i];
                    uint8_t tmp[10];
                    size_t t = 0;
                    if(!rel && i == 0) {
                        a = (uint64_t)arcs[0] * 40 + arcs[1];
                        i++;
                    }
                    do {
                        tmp[t++] = (uint8_t)(a & 0x7f);
                        a >>= 7;
                    } while(a);
                    while(t) {
                        uint8_t b = tmp[--t];
                        oct[n++] = (uint8_t)(t ? (b | 0x80) : b);
                    }
                }
                OUT("if(!memb_ptr) {\n");
                INDENT(+1);
                if(n > 0) {
                    OUT("static const uint8_t defv[] = { ");
                    for(size_t i = 0; i < n; i++)
                        OUT("0x%02x%s", oct[i], (i + 1 < n) ? ", " : "");
                    OUT(" };\n");
                    OUT("static const %s dfl_val = { (uint8_t *)defv, %zu };\n",
                        rel ? "RELATIVE_OID_t" : "OBJECT_IDENTIFIER_t", n);
                } else {
                    OUT("static const %s dfl_val = { 0, 0 };\n",
                        rel ? "RELATIVE_OID_t" : "OBJECT_IDENTIFIER_t");
                }
                OUT("memb_ptr = &dfl_val;\n");
                INDENT(-1);
                OUT("}\n");
                OUT("\n");
                free(oct);
                free(arcs);
                return;
            }
            free(arcs);
        }
        break;
    }
    case ASN_BASIC_OCTET_STRING:
        if(dv->type == ATV_BITVECTOR) {
            int bits = dv->value.binary_vector.size_in_bits;
            {
                /* the last octet is filled with 0 bits (X.680 23.6, 23.8) */
                int nbytes = (bits + 7) / 8;
                unsigned last = (0xff << ((8 - bits % 8) % 8)) & 0xff;
                OUT("if(!memb_ptr) {\n");
                INDENT(+1);
                if(nbytes > 0) {
                    int i;
                    OUT("static const uint8_t defv[] = { ");
                    for(i = 0; i < nbytes; i++)
                        OUT("0x%02x%s",
                            dv->value.binary_vector.bits[i]
                                & (i + 1 < nbytes ? 0xff : last),
                            (i + 1 < nbytes) ? ", " : "");
                    OUT(" };\n");
                    OUT("static const OCTET_STRING_t dfl_val = { (uint8_t *)defv, %d, { 0, 0, 0, 0, 0 } };\n",
                        nbytes);
                } else {
                    OUT("static const OCTET_STRING_t dfl_val = { 0, 0, { 0, 0, 0, 0, 0 } };\n");
                }
                OUT("memb_ptr = &dfl_val;\n");
                INDENT(-1);
                OUT("}\n");
                OUT("\n");
                return;
            }
        }
        /* fall through for ATV_STRING */
    default:
        if(dv->type == ATV_STRING
           && ((etype & ASN_STRING_MASK) || etype == ASN_BASIC_UTCTime
               || etype == ASN_BASIC_GeneralizedTime
               || IS_USEFUL_TIME(etype))) {
            const char *why = NULL;
            int fatal = 0;
            if(default_callbacks_check(arg, memb, &why, &fatal)) {
                OUT("if(!memb_ptr) {\n");
                INDENT(+1);
                emit_default_string_value(arg, etype, dv);
                OUT("static const OCTET_STRING_t dfl_val = { (uint8_t *)defv, sizeof(defv) - 1, { 0, 0, 0, 0, 0 } };\n");
                OUT("memb_ptr = &dfl_val;\n");
                INDENT(-1);
                OUT("}\n");
                OUT("\n");
                return;
            }
        }
        break;
    }

    /* Unsupported DEFAULT key type: fall back to existing behavior. */
    OUT("if(!memb_ptr) { result.id_absent = 1; return result; }\n");
    OUT("\n");
}

/*
 * Whether some object has nothing for the field of the column: its cell has
 * no value to compare with and no descriptor (X.681 13.1), the object is not
 * selected by it (X.682 10.19)
 */
static int
column_lacks_values(const asn1p_ioc_table_t *ioct, size_t column) {
    size_t r;
    for(r = 0; r < ioct->rows; r++)
        if(!ioct->row[r]->column[column].value) return 1;
    return 0;
}

/*
 * -fopen-type-unknown: when no object of the extensible set has the id,
 * select <T>_PR_unknown (OPEN_TYPE_raw). An id that is in the set but whose
 * object has no type keeps the decoding failure, but not where the object is of
 * an extensible linked set (ioct->row[r]->open_row): another object of that set
 * may give any type (X.681 12.5, 12.9).
 */
static void
emit_selector_unknown_fallback(arg_t *arg, int n_alts, const char *set_name,
                               const char *cmp, asn1p_expr_t *key, int lacks,
                               const asn1p_ioc_table_t *ioct) {
    char dsc[320];
    int open = 0;
    for(size_t r = 0; r < ioct->rows; r++) open |= ioct->row[r]->open_row;
    int decl;
    OUT("if(!result.presence_index) {\n");
    INDENT(+1);
    OUT("/* not an id of the extensible set %s: keep the value as received */\n", set_name);
    OUT("for(row=0; row < itable->rows_count; row++) {\n");
    OUT("    const asn_ioc_cell_t *constraining_cell = &itable->rows[row * itable->columns_count + constraining_column];\n");
    if(lacks) OUT("    if(!constraining_cell->value_sptr) continue;\n");
    if(open) {
        OUT("    static const unsigned char open_row[] = {");
        for(size_t r = 0; r < ioct->rows; r++)
            OUT("%s%d", r ? ", " : " ", ioct->row[r]->open_row);
        OUT(" };\n");
        OUT("    if(open_row[row]) continue;\n");
    }
    OUT("    if(%s(constraining_cell->type_descriptor, constraining_value, constraining_cell->value_sptr) == 0)\n", cmp);
    if(selector_dynamic_default(arg, key, dsc, sizeof(dsc), &decl)) {
        OUT("    {\n");
        OUT("        if(dfl_ptr) ASN_STRUCT_FREE(%s, dfl_ptr);\n", dsc);
        OUT("        return result;\n");
        OUT("    }\n");
    } else {
        OUT("        return result;\n");
    }
    OUT("}\n");
    OUT("result.type_descriptor = &asn_DEF_OPEN_TYPE_raw;\n");
    OUT("result.presence_index = %d;\t/* _PR_unknown */\n", n_alts + 1);
    INDENT(-1);
    OUT("}\n");
}

/* A [[ ]] extension addition group (a SEQUENCE written in version brackets) */
static int
expr_is_ext_group(const asn1p_expr_t *e) {
    return e->expr_type == ASN_CONSTR_SEQUENCE
           && (e->marker.flags & EM_EXTENSION_GROUP) != 0;
}

/*
 * The component of `e` that the identifier `name` names; `name` may be the
 * start of a dotted path ("n.id"): then its first identifier is looked for.
 */
static asn1p_expr_t *
find_component_named(asn1p_expr_t *e, const char *name) {
    asn1p_expr_t *m;
    size_t len = strcspn(name, ".");
    TQ_FOR(m, &(e->members), next) {
        if(m->Identifier && strlen(m->Identifier) == len
           && strncmp(m->Identifier, name, len) == 0)
            return m;
    }
    return NULL;
}

/*
 * Like find_component_named(), but also looks in the [[ ]] extension addition
 * groups of `e` (X.680 25.14: their components are components of `e`). The
 * group that holds the component is put in *group, or NULL.
 */
static asn1p_expr_t *
find_component_or_group(asn1p_expr_t *e, const char *name,
                        asn1p_expr_t **group) {
    asn1p_expr_t *m, *g;
    *group = NULL;
    m = find_component_named(e, name);
    if(m) return m;
    TQ_FOR(g, &(e->members), next) {
        if(!expr_is_ext_group(g)) continue;
        m = find_component_named(g, name);
        if(m) {
            *group = g;
            return m;
        }
    }
    return NULL;
}

/*
 * The name that the component relation constraint of `memb` gives to the
 * component k it refers to ("@id", "@.id", "@..id"), or NULL (not an open
 * type, or it has no more of them).
 */
static const char *
component_relation_at(const asn1p_expr_t *memb, size_t k) {
    const asn1p_constraint_t *crc =
        asn1p_get_component_relation_constraint(memb->combined_constraints);
    if(!crc) crc = asn1p_get_component_relation_constraint(memb->constraints);
    return asn1c_relation_at(crc, k);
}

static int
inline_constructed(const asn1p_expr_t *m) {
    return m->meta_type == AMT_TYPE
           && (m->expr_type == ASN_CONSTR_SEQUENCE
               || m->expr_type == ASN_CONSTR_SET
               || m->expr_type == ASN_CONSTR_CHOICE
               || m->expr_type == ASN_CONSTR_SET_OF
               || m->expr_type == ASN_CONSTR_SEQUENCE_OF);
}

static int
open_member_test(const asn1p_expr_t *m) {
    return m->meta_type == AMT_TYPEREF && m->expr_type == A1TC_REFERENCE
           && m->reference && m->reference->comp_count == 2
           && m->reference->components[1].lex_type == RLT_AmpUppercase;
}

/* Whether some open type or value field member below `e` (through inline
 * types) has `q` among the types between it and the type with one of its
 * identifiers. */
static int
relation_links(const asn1p_expr_t *m, const char *at, const asn1p_expr_t *q) {
    asn1c_at_res_t r;
    char msg[300];
    if(at && asn1c_at_resolve(m, at, &r, msg, sizeof(msg)) >= 0 && r.target) {
        size_t i;
        for(i = 0; i < r.nlinks; i++)
            if(r.links[i] == q) return 1;
    }
    return 0;
}

static int
link_walk(const asn1p_expr_t *e, const asn1p_expr_t *q) {
    const asn1p_expr_t *m;
    /* Every link is an ancestor of the referring member. */
    if(!TQ_FIRST(&q->members)) return 0;
    TQ_FOR(m, &(e->members), next) {
        if(m->expr_type == A1TC_EXTENSIBLE) continue;
        const asn1c_tables_t *further = asn1c_further_tables(m);
        size_t fi;
        for(fi = 0; further && fi < further->count; fi++) {
            const char *at;
            for(size_t k = 0;
                (at = asn1c_relation_at(further->item[fi].relation, k)); k++)
                if(relation_links(m, at, q)) return 1;
        }
        /* (a component relation is on a class field, X.682 10.15, which a
         * defined type may name) */
        if(m->meta_type == AMT_TYPEREF && m->expr_type == A1TC_REFERENCE
           && m->reference) {
            const char *at;
            for(size_t k = 0; (at = component_relation_at(m, k)); k++)
                if(relation_links(m, at, q)) return 1;
        } else if(inline_constructed(m) && link_walk(m, q)) {
            return 1;
        }
    }
    return 0;
}

/*
 * The inline type `expr` is between an open type and the type that has the
 * identifier its component relation names (X.682 10.10), so its structure has
 * the member _asn_outer, which the decoders set to the structure that holds
 * it (the selector of the open type follows the chain up).
 */
static int
expr_is_link(const asn1p_expr_t *expr) {
    const asn1p_expr_t *root = expr;
    while(root->parent_expr) root = root->parent_expr;
    if(root == expr) return 0;
    return link_walk(root, expr);
}

static asn1p_expr_t *asn1c_selector_container(arg_t *arg, asn1p_expr_t *m);

/* The name an AtNotation gives to the component: "@..a.b" -> "a.b". */
static const char *
at_name(const char *at) {
    if(*at == '@') at++;
    while(*at == '.') at++;
    return at;
}

/*
 * The components named by the identifier path of the AtNotation of an open
 * type (X.682 10.8, 10.9: "a.b.id"), the first being a component of the type
 * that has the identifier, or of its [[ ]] group *group; the last holds the
 * identifier. 0, or -1 (nothing printed) if the path does not resolve.
 */
static int
at_id_path(arg_t *arg, const asn1c_at_res_t *res, const char *cname,
           asn1p_expr_t **path, size_t maxpath, size_t *npath,
           asn1p_expr_t **group) {
    asn1p_expr_t *m, *g;
    const char *dot;
    *group = NULL;
    *npath = 0;
    if(!res->target) return -1;
    m = find_component_named(res->target, cname);
    if(!m) {
        TQ_FOR(g, &(res->target->members), next) {
            if(!expr_is_ext_group(g)) continue;
            m = find_component_named(g, cname);
            if(m) {
                *group = g;
                break;
            }
        }
    }
    if(!m) return -1;
    path[(*npath)++] = m;
    for(dot = strchr(cname, '.'); dot; dot = strchr(dot + 1, '.')) {
        asn1p_expr_t *cont = asn1c_selector_container(arg, path[*npath - 1]);
        asn1p_expr_t *next;
        if(!cont || *npath >= maxpath) return -1;
        asn1p_expr_t *hop;
        next = find_component_or_group(cont, dot + 1, &hop);
        if(!next) return -1;
        /* a component of a [[ ]] group of the container: the group is a
         * step of the path, as the group of the type with the identifier */
        if(hop) {
            if(*npath + 1 >= maxpath) return -1;
            path[(*npath)++] = hop;
        }
        path[(*npath)++] = next;
    }
    return 0;
}

/* The position of the component x among the components of e (the extension
 * markers do not count), and whether it is an extension addition (between the
 * first two markers); -1 if it is not a component of e. */
static int
at_position(const asn1p_expr_t *e, const asn1p_expr_t *x, int *ext) {
    const asn1p_expr_t *m;
    int pos = 0, nmark = 0;
    TQ_FOR(m, &(e->members), next) {
        if(m->expr_type == A1TC_EXTENSIBLE) {
            nmark++;
            continue;
        }
        if(m == x) {
            *ext = (nmark == 1);
            return pos;
        }
        pos++;
    }
    return -1;
}

/*
 * The link that its holder has to decode twice (ATF_OUTER_LATE): the
 * component, among the types between the open type and the type with its
 * identifier, below the type that has the identifier (or the first type on
 * the path of the identifier that is not on the chain) while the identifier
 * may be decoded after it: a SET (the members come in any order, X.690
 * 8.11.2), a SEQUENCE whose component with the identifier is declared after
 * it or is an extension addition (X.690 8.9.2, X.691 19, X.696 16). The open
 * type is then skipped by the first decoding and decoded by the second, when
 * the identifier is in. The link may be an extension addition or a [[ ]] group
 * (decoded after the roots by PER and OER); the first of the decoders to
 * decode the type with the identifier decodes it again. NULL: no such link.
 */
static asn1p_expr_t *
at_late_link(const asn1c_at_res_t *res, asn1p_expr_t **path, size_t npath,
             asn1p_expr_t *group) {
    asn1p_expr_t *idp[20];
    size_t nidp = 0, lev;
    asn1p_expr_t *oth = res->target;

    if(!res->target || res->nlinks == 0) return NULL;
    /* An open type directly in a [[ ]] group, its identifier a component of
     * T or of the same group: the decoders set the open type aside. If the
     * identifier is in another group, that one may follow. */
    if(res->first == 0 && res->nlinks == 1 && asn1c_at_is_group(res->links[0])
       && (!group || group == res->links[0]))
        return NULL;
    if(group) idp[nidp++] = group;
    for(lev = 0; lev < npath && nidp < 20; lev++) idp[nidp++] = path[lev];
    for(lev = 0; lev < nidp && lev < res->nlinks; lev++) {
        asn1p_expr_t *e = res->links[res->nlinks - 1 - lev];
        int epos, ipos, eext = 0, iext = 0, late;
        epos = at_position(oth, e, &eext);
        if(epos < 0) return NULL;
        if(idp[lev] == e) {
            oth = e;    /* the same component: look inside (the alternative
                         * of a CHOICE that holds the open type, X.682 10.14) */
            continue;
        }
        /* a CHOICE has one alternative at a time: no order */
        if(oth->expr_type == ASN_CONSTR_CHOICE) return NULL;
        ipos = at_position(oth, idp[lev], &iext);
        if(ipos < 0) return NULL;
        if(oth->expr_type == ASN_CONSTR_SET)
            late = 1;   /* any order in BER and XER (X.690 8.11.2) */
        else
            /* BER and XER: the order of the definition (X.690 8.9.2); PER
             * and OER: the roots (those after the second marker, too), then
             * the additions (X.691 19.7, X.696 16.4): the later counts */
            late = ipos > epos || (!eext && iext)
                   || (eext && !iext && (idp[lev]->_mark & TM_TAILROOT));
        if(!late) return NULL;
        return e;
    }
    return NULL;
}

/* Whether some open type below `e` (through inline types) has `q` as its
 * link to decode twice (at_late_link). */
static int
link_walk_late(arg_t *arg, const asn1p_expr_t *e, const asn1p_expr_t *q) {
    const asn1p_expr_t *m;
    TQ_FOR(m, &(e->members), next) {
        if(m->expr_type == A1TC_EXTENSIBLE) continue;
        if(open_member_test(m)) {
            const char *at;
            for(size_t k = 0; (at = component_relation_at(m, k)); k++) {
                asn1c_at_res_t r;
                char msg[300];
                asn1p_expr_t *path[16], *group;
                size_t npath;
                if(asn1c_at_resolve(m, at, &r, msg, sizeof(msg)) >= 0
                   && r.target && r.nlinks > 0
                   && at_id_path(arg, &r, at_name(at), path, 16, &npath,
                                 &group) == 0
                   && at_late_link(&r, path, npath, group) == q)
                    return 1;
            }
        } else if(inline_constructed(m) && link_walk_late(arg, m, q)) {
            return 1;
        }
    }
    return 0;
}

/* The inline type `expr` is a link that its holder decodes twice. */
static int
expr_is_late_link(arg_t *arg, const asn1p_expr_t *expr) {
    const asn1p_expr_t *root = expr;
    while(root->parent_expr) root = root->parent_expr;
    if(root == expr) return 0;
    return link_walk_late(arg, root, expr);
}

/*
 * Copies of names, which may be long (a member of a member path, the name
 * of a type written in place): no fixed buffer is enough for them.
 */
static char *
name_copy(const char *name) {
	char *copy = strdup(name);
	if(!copy) abort();
	return copy;
}

static void
name_set(char **place, const char *name) {
	char *copy = name_copy(name);
	free(*place);
	*place = copy;
}

/*
 * Emit the pointer, in a selector function, from which the component that
 * holds the identifier is reached (the selector gets the structure of the
 * type holding the open type as parent_sptr). Returns the name of the
 * pointer variable and puts the structure it points to in cont.
 */
static const char *
emit_selector_base(arg_t *arg, const asn1c_at_res_t *res, asn1p_expr_t *group,
                   char **cont) {
    const char *cur = "parent_sptr";
    size_t j;
    asn1p_expr_t *start =
        res->nlinks > res->first ? res->links[res->first] : res->target;

    if(!res->target) {
        name_set(cont, c_name(arg).full_name);
        return cur;
    }
    name_set(cont, c_expr_name(arg, start).full_name);
    /* up through the types between the open type and the one with the id:
     * each has the member _asn_outer, set by the decoders (or by the copy
     * that the constraint check and the JER encoder make) */
    for(j = res->first; j < res->nlinks; j++) {
        asn1p_expr_t *next =
            (j + 1 < res->nlinks) ? res->links[j + 1] : res->target;
        OUT("%s = *(const void *const *)"
            "((const char *)%s + offsetof(%s, _asn_outer));\n",
            j == res->first ? "const void *cbase" : "cbase", cur, *cont);
        OUT("if(!cbase) return result;\n");
        if(expr_is_late_link(arg, res->links[j])) {
            /* its holder is decoding it for the first time: the id may
             * follow, the open type is skipped */
            OUT("if(cbase == (const void *)&OPEN_TYPE_outer_late) "
                "{ result.late = 1; return result; }\n");
        }
        cur = "cbase";
        name_set(cont, c_expr_name(arg, next).full_name);
    }
    if(group) {
        if(res->nlinks <= res->first) OUT("const void *cbase = parent_sptr;\n");
        if(group->marker.flags & EM_INDIRECT) {
            OUT("cbase = *(const void *const *)((const char *)cbase "
                "+ offsetof(%s, %s));\n", *cont, MKID_safe(group));
            OUT("if(!cbase) { result.id_absent = 1; return result; }\n");
        } else {
            OUT("cbase = (const char *)cbase + offsetof(%s, %s);\n", *cont,
                MKID_safe(group));
        }
        name_set(cont, c_expr_name(arg, group).full_name);
        cur = "cbase";
    }
    return cur;
}

/*
 * The SEQUENCE, SET or CHOICE type that the component `m` is (inline or by a
 * reference), or NULL.
 */
static asn1p_expr_t *
asn1c_selector_container(arg_t *arg, asn1p_expr_t *m) {
    asn1p_expr_t *t = m;
    if(m->expr_type == A1TC_REFERENCE || m->meta_type == AMT_TYPEREF)
        t = asn1f_find_terminal_type_ex(arg->asn, arg->ns, m);
    if(t && (t->expr_type == ASN_CONSTR_SEQUENCE
             || t->expr_type == ASN_CONSTR_SET
             || t->expr_type == ASN_CONSTR_CHOICE))
        return t;
    return NULL;
}

/*
 * Whether a component is a pointer (EM_INDIRECT: -findirect-choice, or a
 * recursive reference) is decided when the type that has it is generated
 * (expr_break_recursion()). A selector is generated with the component that
 * holds the open type, which may precede the type with the components that
 * its path walks through (an identifier declared after the open type): decide
 * it now, the result is the same as when that type is generated.
 */
static void
selector_settle_member(arg_t *arg, asn1p_expr_t *m) {
    arg_t sub = *arg;
    if(!m->parent_expr) return;
    sub.expr = m->parent_expr;
    expr_break_recursion(&sub, m);
}

/*
 * Step, in a selector function, from the structure that has the component
 * path[0] (base, of type cont) into the components path[0] .. path[n-2], so
 * that the last component, which holds the identifier, is a member of the
 * structure the returned pointer points to. For a CHOICE the alternative
 * must be the present one, else no type is selected. *pre is the prefix of
 * the member designator of the last component ("choice." in a CHOICE).
 */
static const char *
emit_selector_path(arg_t *arg, asn1p_expr_t **path, size_t n,
                   const char *base, char **cont,
                   const char **pre, asn1p_expr_t *start_choice) {
    size_t i;
    int in_choice = start_choice != NULL; /* the structure of cont is a CHOICE */
    asn1p_expr_t *cexpr = start_choice;   /* the type of that CHOICE */
    char *desig = NULL;

    *pre = "";
    if(n <= 1 && !in_choice) return base;
    if(strcmp(base, "cbase") != 0) {
        OUT("const void *cbase = %s;\n", base);
        base = "cbase";
    }
    for(i = 0; i < n; i++) {
        asn1p_expr_t *m = path[i];
        asn1p_expr_t *t;
        if(in_choice) {
            arg_t sub = *arg;
            sub.expr = cexpr;
            OUT("if(((const %s *)cbase)->present != %s) "
                "{ result.id_absent = 1; return result; }\n",
                *cont, c_presence_name(&sub, m));
            const char *id = MKID_safe(m);
            free(desig);
            desig = malloc(strlen(id) + sizeof("choice."));
            if(!desig) abort();
            sprintf(desig, "choice.%s", id);
        } else {
            name_set(&desig, MKID_safe(m));
        }
        if(i + 1 == n) {
            if(in_choice) *pre = "choice.";
            break;
        }
        /* offsetof() needs the whole type, which -findirect-choice and
         * recursion leave to the file of the member's type */
        if(m->expr_type == A1TC_REFERENCE || m->meta_type == AMT_TYPEREF)
            GEN_POS_INCLUDE_BASE(OT_POST_INCLUDE, m);
        if(m->marker.flags & EM_INDIRECT) {
            OUT("cbase = *(const void *const *)((const char *)cbase "
                "+ offsetof(%s, %s));\n", *cont, desig);
            OUT("if(!cbase) { result.id_absent = 1; return result; }\n");
        } else {
            OUT("cbase = (const char *)cbase + offsetof(%s, %s);\n", *cont,
                desig);
        }
        t = asn1c_selector_container(arg, m);
        name_set(cont, c_expr_name(arg, t).full_name);
        in_choice = (t->expr_type == ASN_CONSTR_CHOICE);
        cexpr = t;
    }
    free(desig);
    return base;
}

/*
 * The CLASS value field (the name after the &) whose values the component
 * `memb` holds: `memb` is C.&id, or a defined type that is one (Top ::=
 * C.&id ({S}), also through other defined types). NULL when it is not.
 */
static const char *
component_class_value_field(arg_t *arg, asn1p_expr_t *memb) {
    int depth;
    for(depth = 0; depth < 32; depth++) {
        const asn1p_ref_t *ref = memb->reference;
        if(memb->meta_type != AMT_TYPEREF || memb->expr_type != A1TC_REFERENCE
           || !ref || ref->comp_count < 1)
            return NULL;
        if(ref->comp_count == 2 && ref->components[1].lex_type == RLT_Amplowercase)
            return ref->components[1].name;
        if(ref->components[ref->comp_count - 1].name[0] == '&')
            return NULL;
        memb = WITH_MODULE_NAMESPACE(
            memb->module, expr_ns,
            asn1f_lookup_symbol_ex(arg->asn, expr_ns, memb, ref));
        if(!memb) return NULL;
    }
    return NULL;
}

/*
 * The C type of a member that is a REAL ("double" or "REAL_t"), which has no
 * <name>_t type name of its own (NativeReal_t does not exist, REAL_t is
 * spelled out): copied into `buf`. Returns 0 when it is no REAL.
 */
static int
member_real_ctype(arg_t *arg, asn1p_expr_t *memb, char *buf, size_t size) {
    asn1p_expr_t *t = asn1f_find_terminal_type_ex(arg->asn, arg->ns, memb);
    if(!t || t->expr_type != ASN_BASIC_REAL) return 0;
    snprintf(buf, size, "%s", asn1c_type_name(arg, memb, TNF_CTYPE));
    return 1;
}

/*
 * X.682 10.15: "The referenced components are required to be value fields or
 * value set fields constrained by the same object set as the referencing
 * component." The object set of the table constraint of `memb` (its own, or
 * that of its defined type), or NULL when it has none or cannot be found
 * here. *has_set tells whether the component has a table constraint.
 */
static const asn1p_expr_t *
member_table_objset(arg_t *arg, asn1p_expr_t *memb, int *has_set) {
    const asn1p_constraint_t *cr = asn1p_get_component_relation_constraint(
        memb->constraints);
    const asn1p_ref_t *ref;
    asn1p_expr_t *set;
    if(!cr)
        cr = asn1p_get_component_relation_constraint(
            memb->combined_constraints);
    *has_set = cr != NULL;
    if(!cr) return NULL;
    ref = asn1c_get_information_object_set_reference_from_constraint(arg, cr);
    if(!ref) return NULL;
    set = WITH_MODULE_NAMESPACE(
        memb->module, expr_ns,
        asn1f_lookup_symbol_ex(arg->asn, expr_ns, memb, ref));
    return (set && set->ioc_table) ? set : NULL;
}

/* The two sets hold the same objects (the same object set, X.681 12.1). */
static int
objsets_same(const asn1p_expr_t *a, const asn1p_expr_t *b) {
    const asn1p_ioc_table_t *ta, *tb;
    /* a set with link columns stands for the set it was made from */
    if(a->path_of) a = a->path_of;
    if(b->path_of) b = b->path_of;
    if(a == b) return 1;
    ta = a->ioc_table;
    tb = b->ioc_table;
    if(ta->extensible != tb->extensible) return 0;
    for(int pass = 0; pass < 2; pass++) {
        const asn1p_ioc_table_t *x = pass ? tb : ta;
        const asn1p_ioc_table_t *y = pass ? ta : tb;
        for(size_t i = 0; i < x->rows; i++) {
            size_t j;
            for(j = 0; j < y->rows; j++)
                if(asn1p_ioc_row_match(x->row[i], y->row[j]) == 0) break;
            if(j == y->rows) return 0;
        }
    }
    return 1;
}

/*
 * The comparison of the value field member of a component relation whose
 * referenced field is not UNIQUE (X.682 10.19, 10.20): b is the value of the
 * first row selected, and the member a may be that of any row with the same
 * value of the referenced field. 0 when it is.
 */
static void
emit_selector_rows_cmp(arg_t *arg, const char *name,
                       const asn1c_ioc_table_and_objset_t *ioc,
                       const char *tsfx, ssize_t constraining_column,
                       ssize_t for_column, const char *key_cmp,
                       const char *value_cmp) {
    OUT("static int\n");
    OUT("%s(const asn_TYPE_descriptor_t *td, const void *a, const void *b) {\n",
        name);
    INDENT(+1);
    OUT("const asn_ioc_set_t *itable = asn_IOS_%s_%d%s;\n",
        MKID(ioc->objset), ioc->objset->_type_unique_index, tsfx);
    OUT("const asn_ioc_cell_t *first = 0, *cell;\n");
    OUT("size_t row;\n");
    OUT("\n");
    OUT("for(row=0; row < itable->rows_count && !first; row++) {\n");
    OUT("    cell = &itable->rows[row * itable->columns_count];\n");
    OUT("    if(cell[%zd].value_sptr == b)\n", for_column);
    OUT("        first = cell;\n");
    OUT("}\n");
    OUT("if(!first) return 1;\n");
    OUT("for(row=0; row < itable->rows_count; row++) {\n");
    OUT("    const asn_ioc_cell_t *constraining_cell;\n");
    OUT("    const asn_ioc_cell_t *type_cell;\n");
    OUT("    cell = &itable->rows[row * itable->columns_count];\n");
    OUT("    constraining_cell = &cell[%zd];\n", constraining_column);
    OUT("    type_cell = &cell[%zd];\n", for_column);
    OUT("    if(constraining_cell->value_sptr && type_cell->value_sptr\n");
    OUT("       && %s(constraining_cell->type_descriptor, first[%zd].value_sptr, constraining_cell->value_sptr) == 0\n",
        key_cmp, constraining_column);
    OUT("       && %s(td, a, type_cell->value_sptr) == 0)\n",
        value_cmp ? value_cmp : "td->op->compare_struct");
    OUT("        return 0;\n");
    OUT("}\n");
    OUT("return 1;\n");
    INDENT(-1);
    OUT("}\n");
    OUT("\n");
}

/* The ranges of the values of the value sets of one column, row by row */
struct vset_range {
    size_t row;
    intmax_t lo, hi;
    int flags;      /* 1: from MIN, 2: to MAX */
};

struct vset {
    struct vset_range *range;
    size_t ranges;
    unsigned char *any;     /* per row: its values cannot be told */
    /* a set of another type than INTEGER has no ranges: */
    int other;
    asn1p_constraint_t **node;  /* per row, the set as a constraint */
};

static int vset_collect(arg_t *arg, const asn1c_ioc_table_and_objset_t *ioc,
                        size_t column, const asn1p_expr_t *expr,
                        struct vset *vs, int key);

/*
 * One "@" of a component relation: the component it names, how a selector
 * reaches it, and the column of the table its value is looked up in.
 */
#define SELECTOR_KEYS_MAX 16
struct selector_key {
    asn1c_at_res_t at_res;
    asn1p_expr_t *memb;
    asn1p_expr_t *group;    /* the group of the target with the id */
    asn1p_expr_t *path[16];
    size_t path_len;
    const char *cfield;
    ssize_t column;         /* -1: the table has none */
    const char *tsfx;
    const char *cmp;
    char cmp_buf[300];
    int is_time;
    int is_set;             /* the column is of a value set field */
    struct vset vs;         /* its value sets, then */
};

/* Whether some value may be in the value sets of both rows */
static int
vsets_overlap(const struct vset *vs, size_t i, size_t j) {
    size_t a, b;
    /* sets which are not INTEGER are not compared here */
    if(vs->other || vs->any[i] || vs->any[j]) return 1;
    for(a = 0; a < vs->ranges; a++) {
        if(vs->range[a].row != i) continue;
        for(b = 0; b < vs->ranges; b++) {
            const struct vset_range *x = &vs->range[a], *y = &vs->range[b];
            if(y->row == j
               && ((x->flags & 2) || (y->flags & 1) || x->hi >= y->lo)
               && ((y->flags & 2) || (x->flags & 1) || y->hi >= x->lo))
                return 1;
        }
    }
    return 0;
}

/*
 * With no field which is UNIQUE a relation may select several rows and any of
 * their types is permitted (X.682 10.19, 10.20): whether two of them differ.
 */
static int
rows_of_other_types(arg_t *arg,
                    const asn1c_ioc_table_and_objset_t *ioc,
                    const struct selector_key *keys, size_t nkeys,
                    ssize_t for_column) {
    const asn1p_ioc_table_t *it = ioc->ioct;
    for(size_t i = 0; i < it->rows; i++) {
        const struct asn1p_ioc_cell_s *ta = &it->row[i]->column[for_column];
        for(size_t kn = 0; kn < nkeys; kn++)
            if(it->row[i]->column[keys[kn].column].field->unique) return 0;
        if(!ta->value) continue;
        for(size_t j = i + 1; j < it->rows; j++) {
            const struct asn1p_ioc_cell_s *tb =
                &it->row[j]->column[for_column];
            size_t kn;
            if(!tb->value) continue;
            for(kn = 0; kn < nkeys; kn++) {
                const struct asn1p_ioc_cell_s *ka =
                    &it->row[i]->column[keys[kn].column];
                const struct asn1p_ioc_cell_s *kb =
                    &it->row[j]->column[keys[kn].column];
                if(keys[kn].is_set) {
                    if(vsets_overlap(&keys[kn].vs, i, j)) continue;
                    break;
                }
                if(!ka->value || !kb->value
                   /* a time is selected by its text first */
                   || (keys[kn].is_time
                       && asn1p_expr_compare(ka->value, kb->value))
                   || !asn1f_ioc_values_same_ex(arg->asn, ioc->objset->module,
                                                ka->field, ka->value,
                                                kb->value))
                    break;
            }
            if(kn < nkeys
               || asn1c_open_type_same(arg->asn, ta->value, tb->value))
                continue;
            return 1;
        }
    }
    return 0;
}

/*
 * In a selector function, constraining_value: the value of the referenced
 * component, a member of the structure sel_base.
 */
static void
emit_selector_value(arg_t *arg, asn1p_expr_t *constraining_memb,
                    const char *sel_base, const char *sel_cont,
                    const char *sel_pre) {
    char real_ctype[64];
      /*
       * asn1c_type_name() returns a pointer into a buffer that every later
       * MKID() / MKID_safe() overwrites: keep a copy.
       */
      char *tname = name_copy(
          asn1c_type_name(arg, constraining_memb, TNF_SAFE));
      if(constraining_memb->marker.flags & EM_INDIRECT) {
        OUT("const void *memb_ptr = *(const void *const *)");
        OUT("((const char *)%s + offsetof(%s", sel_base, sel_cont);
        OUT(", %s%s));", sel_pre, MKID_safe(constraining_memb));
        emit_selector_default_or_absent(arg, constraining_memb);
      }

      switch(asn1c_type_fits_long(arg, constraining_memb)) {
      case FL_NOTFIT:
        if(member_real_ctype(arg, constraining_memb, real_ctype,
                             sizeof(real_ctype)))
            OUT("const %s *constraining_value = (const %s *)", real_ctype,
                real_ctype);
        else if(class_field_own_composite(arg, constraining_memb))
            /* a structure written in the class: it has no type name */
            OUT("const void *constraining_value = (const void *)");
        else
            OUT("const %s_t *constraining_value = (const %s_t *)", tname, tname);
        break;
      case FL_PRESUMED:
      case FL_FITS_SIGNED:
        OUT("const asn_int_t *constraining_value = (const asn_int_t *)");
        break;
      case FL_FITS_UNSIGN:
        OUT("const asn_uint_t *constraining_value = (const asn_uint_t *)");
        break;
      }
      if(constraining_memb->marker.flags & EM_INDIRECT) {
        OUT("memb_ptr;\n");
      } else {
        OUT("((const char *)%s + offsetof(%s", sel_base, sel_cont);
        OUT(", %s%s));\n", sel_pre, MKID_safe(constraining_memb));
      }
}

static int column_is_other_set(arg_t *arg,
                               const asn1c_ioc_table_and_objset_t *ioc,
                               ssize_t column);
static void emit_member_descriptor(arg_t *arg, const asn1p_expr_t *memb);
static int has_table_of(arg_t *arg, asn1p_expr_t *holder, asn1p_expr_t *memb,
                        const asn1p_expr_t *set);
static int column_is_value_set(const asn1p_ioc_table_t *ioct,
                               ssize_t column);

static int
selector_key(arg_t *arg, asn1p_expr_t *expr, asn1p_expr_t *parent_expr,
             asn1c_ioc_table_and_objset_t *opt_ioc, const char *at,
             struct selector_key *key) {
    const char *cname = at;
    asn1c_at_res_t at_res;
    char at_msg[600];
    int at_rc;

    cname += 1;
    while(*cname == '.') cname++;

    /*
     * X.682 10.10: the type that has the identifier: the outermost
     * textually enclosing set, sequence or choice type for "@x" (a), the
     * type k levels up from the innermost SET or SEQUENCE for "@.x" followed
     * by k dots (b). at_res.links are the types between the open type and
     * that type; each has the member _asn_outer, set by the decoders, which
     * the selector follows (a [[ ]] group is no level, it has its
     * _asn_outer when its component is typed by one outside it).
     */
    at_rc = asn1c_at_resolve(expr, at, &at_res, at_msg,
                             sizeof(at_msg));
    if(at_rc < 0) {
        FATAL("%s at line %d", at_msg, parent_expr->_lineno);
        return -1;
    }
    if(at_rc > 0) {
        static const asn1p_expr_t *warned[256];
        static size_t nwarned;
        size_t wi;
        for(wi = 0; wi < nwarned; wi++)
            if(warned[wi] == expr) break;
        if(wi == nwarned) {
            if(nwarned < sizeof(warned) / sizeof(warned[0]))
                warned[nwarned++] = expr;
            WARNING("%s at line %d", at_msg, parent_expr->_lineno);
        }
    }
    asn1p_expr_t *constraining_memb = NULL;
    asn1p_expr_t *sel_group = NULL;    /* the group of the target with the id */
    if(at_res.target) {
        asn1p_expr_t *tg = at_res.target;
        constraining_memb = find_component_named(tg, cname);
        if(!constraining_memb) {
            asn1p_expr_t *g;
            TQ_FOR(g, &(tg->members), next) {
                if(!expr_is_ext_group(g)) continue;
                constraining_memb = find_component_named(g, cname);
                if(constraining_memb) {
                    sel_group = g;
                    break;
                }
            }
        }
    } else {
        constraining_memb = find_component_named(parent_expr, cname);
    }
    if(!constraining_memb) {
        FATAL("Can not find \"%s\" in %s at line %d", cname,
              MKID(at_res.target ? at_res.target : parent_expr),
              parent_expr->_lineno);
        return -1;
    }

    /*
     * X.682 10.8, 10.9: "@a.b.id" steps into a component that is a SEQUENCE,
     * SET or CHOICE (inline or by a reference). path[0] is `a`, the
     * component of the SEQUENCE or SET; the last is the component that
     * holds the identifier.
     */
    asn1p_expr_t *sel_path[16];
    size_t sel_path_len = 1;
    sel_path[0] = constraining_memb;
    for(const char *dot = strchr(cname, '.'); dot; dot = strchr(dot + 1, '.')) {
        asn1p_expr_t *cont = sel_path[sel_path_len - 1];
        asn1p_expr_t *next;
        if(!asn1c_selector_container(arg, cont)
           || sel_path_len >= sizeof(sel_path) / sizeof(sel_path[0])) {
            FATAL("\"%s\" is not a SEQUENCE, SET or CHOICE in the "
                  "constraint \"@%s\" at line %d", MKID(cont), cname,
                  parent_expr->_lineno);
            return -1;
        }
        asn1p_expr_t *hop;
        next = find_component_or_group(asn1c_selector_container(arg, cont),
                                       dot + 1, &hop);
        if(next && hop) {
            if(sel_path_len + 1 >= sizeof(sel_path) / sizeof(sel_path[0])) {
                FATAL("The constraint \"@%s\" at line %d is nested too deep",
                      cname, parent_expr->_lineno);
                return -1;
            }
            sel_path[sel_path_len++] = hop;
        }
        if(!next) {
            FATAL("Can not find \"%s\" in %s in the constraint \"@%s\" at "
                  "line %d", dot + 1, MKID(cont), cname,
                  parent_expr->_lineno);
            return -1;
        }
        sel_path[sel_path_len++] = next;
        constraining_memb = next;
    }
    {
        size_t pi;
        for(pi = 0; pi < sel_path_len; pi++)
            selector_settle_member(arg, sel_path[pi]);
        if(sel_group) selector_settle_member(arg, sel_group);
    }

    {
        int has_set = 0;
        const asn1p_expr_t *idset =
            member_table_objset(arg, constraining_memb, &has_set);
        /* (a further relation: judged by further_relation_set()) */
        if(!has_set && !further_selector) {
            FATAL("The component %s at line %d, referenced by the constraint "
                  "\"@%s\" of %s at line %d, has no table constraint: the "
                  "referenced components shall be constrained by the same "
                  "object set as the referencing component (X.682 10.15)",
                  constraining_memb->Identifier ? constraining_memb->Identifier : "?",
                  constraining_memb->_lineno, cname,
                  expr->Identifier ? expr->Identifier : "?", expr->_lineno);
            return -1;
        }
        /* It may have further table constraints, e.g. through its type */
        if(idset && !further_selector
           && !has_table_of(arg, parent_expr, constraining_memb,
                            opt_ioc->objset)) {
            FATAL("The component %s at line %d, referenced by the constraint "
                  "\"@%s\" of %s at line %d, is constrained by the object "
                  "set %s, not by %s: the referenced components shall be "
                  "constrained by the same object set as the referencing "
                  "component (X.682 10.15)",
                  constraining_memb->Identifier ? constraining_memb->Identifier : "?",
                  constraining_memb->_lineno, cname,
                  expr->Identifier ? expr->Identifier : "?", expr->_lineno, idset->Identifier,
                  opt_ioc->objset->Identifier);
            return -1;
        }
    }

    const char *cfield = component_class_value_field(arg, constraining_memb);
    if(!cfield) {
        FATAL(
            "Does not look like %s is a CLASS field reference (%s) on line "
            "%d",
            MKID(constraining_memb),
            constraining_memb->reference
                ? asn1p_ref_string(constraining_memb->reference)
                : "<no reference>",
            constraining_memb->_lineno);
        return -1;
    }

    ssize_t constraining_column = -1;

    // ?? rows columns mismatch 
    for(size_t cn = 0; cn < (opt_ioc->ioct->rows ? opt_ioc->ioct->row[0]->columns : 0);
        cn++) {
        if(strcmp(cfield, opt_ioc->ioct->row[0]->column[cn].field->Identifier)
           == 0) {
            constraining_column = cn;
            break;
        }
    }
    /* the table which holds its values as the constraining member does */
    const char *tsfx = asn1c_ioc_table_suffix(
        arg, opt_ioc->objset, constraining_column, constraining_memb);
    char sel_cmp_buf[300];
    const char *sel_cmp = "constraining_cell->type_descriptor->op->compare_struct";
    if(constraining_column >= 0) {
        const char *fn = asn1c_ioc_strict_compare_fn(arg, opt_ioc->objset,
            opt_ioc->ioct, (size_t)constraining_column, tsfx, sel_cmp_buf,
            sizeof(sel_cmp_buf));
        if(fn) sel_cmp = fn;
    }
    asn1p_expr_t *cm_term = asn1f_find_terminal_type_ex(arg->asn, arg->ns,
                                                        constraining_memb);
    int cm_is_time = cm_term && (cm_term->expr_type == ASN_BASIC_UTCTime
                                 || cm_term->expr_type == ASN_BASIC_GeneralizedTime
                                 || IS_USEFUL_TIME(cm_term->expr_type));
    /* X.682 10.19 b: a row is selected if the value of the component is
     * one of the values of its value set */
    key->is_set = column_is_value_set(opt_ioc->ioct, constraining_column);
    memset(&key->vs, 0, sizeof(key->vs));
    if(key->is_set
       && vset_collect(arg, opt_ioc, (size_t)constraining_column, expr,
                       &key->vs, 1))
        return -1;
    key->cmp = sel_cmp;
    if(sel_cmp == sel_cmp_buf) {
        memcpy(key->cmp_buf, sel_cmp_buf, sizeof(key->cmp_buf));
        key->cmp = key->cmp_buf;
    }
    key->at_res = at_res;
    key->memb = constraining_memb;
    key->group = sel_group;
    memcpy(key->path, sel_path, sizeof(sel_path));
    key->path_len = sel_path_len;
    key->cfield = cfield;
    key->column = constraining_column;
    key->tsfx = tsfx;
    key->is_time = cm_is_time;
    return 0;
}

/*
 * The indexToPresence table of a selector whose set has one type in several
 * rows: the alternative of the CHOICE for each row which has a type.
 */
static void
emit_index_to_presence(arg_t *arg, asn1p_expr_t *expr,
                       asn1c_ioc_table_and_objset_t *opt_ioc,
                       size_t for_column) {
    const asn1p_ioc_table_t *iocTable = opt_ioc->ioct;
    int indexCount = 0;

    for(size_t i = 0; i < iocTable->rows; i++)
        if(iocTable->row[i]->column[for_column].value) indexCount++;

    /* Build the alternatives types of the CHOICE. */
    arg_t new_arg = *arg;
    new_arg.expr = expr;

    asn1p_expr_t *open_type_choice =
        asn1p_expr_new(new_arg.expr->_lineno, new_arg.expr->module);

    open_type_choice->Identifier = strdup(new_arg.expr->Identifier);
    open_type_choice->meta_type = AMT_TYPE;
    open_type_choice->expr_type = ASN_CONSTR_OPEN_TYPE;
    open_type_choice->_type_unique_index = new_arg.expr->_type_unique_index;
    open_type_choice->parent_expr = new_arg.expr->parent_expr;
    new_arg.expr = open_type_choice;

    asn1p_expr_t **row_alts = calloc(iocTable->rows, sizeof(*row_alts));
    if(!row_alts) abort();
    for(size_t row = 0; row < iocTable->rows; row++) {
        struct asn1p_ioc_cell_s *cell = &iocTable->row[row]->column[for_column];
        size_t prev;

        if(!cell->value) continue;

        for(prev = 0; prev < row; prev++) {
            struct asn1p_ioc_cell_s *pcell =
                &iocTable->row[prev]->column[for_column];
            if(pcell->value
               && asn1c_open_type_same(arg->asn, pcell->value, cell->value)) {
                row_alts[row] = row_alts[prev];
                break;
            }
        }
        if(prev < row) continue;

        asn1p_expr_t *m = asn1p_expr_clone_with_actuals(cell->value, 0);
        open_type_disambiguate_id(arg->asn, open_type_choice, m);
        asn1p_expr_add(open_type_choice, m);
        row_alts[row] = m;
    }

    OUT("const int indexToPresence[%d] = {\n", indexCount + 1);
    INDENT(1);
    OUT("%s,\n", c_presence_name(&new_arg, 0));

    for(size_t i = 0; i < iocTable->rows; i++) {
        if(iocTable->row[i]->column[for_column].value) {
            if(i != 0) {
                OUT(",\n");
            }
            OUT("%s", c_presence_name(&new_arg, row_alts[i]));
        }
    }

    OUT("\n");
    INDENT(-1);
    OUT("};\n");
    OUT("\n");
    free(row_alts);
    asn1p_expr_free(new_arg.expr);
}

/*
 * The comparison of a value field which several keys select, none of them
 * UNIQUE (X.682 10.19, 10.20): the member a may be the value of any row with
 * the values of the keys that the first row selected, the one of b, has.
 */
static void
emit_selector_keys_rows_cmp(arg_t *arg, const char *name,
                            const asn1c_ioc_table_and_objset_t *ioc,
                            const char *tsfx,
                            const struct selector_key *keys, size_t nkeys,
                            ssize_t for_column, const char *value_cmp) {
    OUT("static int\n");
    OUT("%s(const asn_TYPE_descriptor_t *td, const void *a, const void *b) {\n",
        name);
    INDENT(+1);
    OUT("const asn_ioc_set_t *itable = asn_IOS_%s_%d%s;\n",
        MKID(ioc->objset), ioc->objset->_type_unique_index, tsfx);
    OUT("size_t first, row;\n");
    OUT("\n");
    OUT("for(first=0; first < itable->rows_count; first++) {\n");
    OUT("    if(itable->rows[first * itable->columns_count + %zd].value_sptr == b)\n",
        for_column);
    OUT("        break;\n");
    OUT("}\n");
    OUT("if(first == itable->rows_count) return 1;\n");
    OUT("for(row=0; row < itable->rows_count; row++) {\n");
    INDENT(+1);
    OUT("const asn_ioc_cell_t *cell = &itable->rows[row * itable->columns_count + %zd];\n",
        for_column);
    OUT("if(!cell->value_sptr) continue;\n");
    for(size_t kn = 0; kn < nkeys; kn++) {
        const struct selector_key *key = &keys[kn];
        OUT("{\n");
        INDENT(+1);
        OUT("const asn_ioc_set_t *ktable = asn_IOS_%s_%d%s;\n",
            MKID(ioc->objset), ioc->objset->_type_unique_index, key->tsfx);
        OUT("const asn_ioc_cell_t *constraining_cell = &ktable->rows[row * ktable->columns_count + %zd];\n",
            key->column);
        OUT("const void *value = ktable->rows[first * ktable->columns_count + %zd].value_sptr;\n",
            key->column);
        OUT("if(!constraining_cell->value_sptr\n");
        OUT("   || %s(constraining_cell->type_descriptor, value, constraining_cell->value_sptr) != 0)\n",
            key->cmp);
        OUT("    continue;\n");
        INDENT(-1);
        OUT("}\n");
    }
    OUT("if(%s(td, a, cell->value_sptr) == 0)\n",
        value_cmp ? value_cmp : "td->op->compare_struct");
    OUT("    return 0;\n");
    INDENT(-1);
    OUT("}\n");
    OUT("return 1;\n");
    INDENT(-1);
    OUT("}\n");
    OUT("\n");
}

static int column_has_empty_cells(const asn1p_ioc_table_t *ioct,
                                  size_t column);
static void emit_value_set_ranges(arg_t *arg, const char *name,
                                  size_t rows, const struct vset *vs);
static void emit_value_set_has(arg_t *arg, const char *name, size_t ranges);
static void emit_value_range_samples(arg_t *arg, const char *name,
                                     const struct vset *vs, int wide);
static const char *integer_read(arg_t *arg, const asn1p_expr_t *memb,
                                const char *a, const char *failed, char *buf,
                                size_t size);
static void emit_selector_row_values(arg_t *arg, const asn1p_expr_t *expr,
                                     asn1c_ioc_table_and_objset_t *opt_ioc,
                                     size_t id_column, size_t type_column);
static void emit_selector_keys_verdict(arg_t *arg,
                                       const asn1p_ioc_table_t *ioct,
                                       const char *name,
                                       const struct selector_key *keys,
                                       size_t nkeys, ssize_t for_column,
                                       int extensible);

/* The sample values of the member whose selector was emitted last */
static const asn1p_expr_t *value_set_member_of;
static char *value_set_member_name;
/* the samples of the further relation emitted last */
static char *further_set_name;

/*
 * Whether the column of the constrained component is UNIQUE, in an extensible
 * set: a value of it which is in the set is that of its object only (X.681
 * 12.9, E.2)
 */
static int
own_value_unique(const asn1p_ioc_table_t *ioct, ssize_t column) {
    size_t r;
    if(!ioct->extensible || !ioct->rows
       || !ioct->row[0]->column[column].field->unique
       || ioct->row[0]->column[column].field->expr_type == A1TC_CLASSFIELD_TFS)
        return 0;
    for(r = 0; r < ioct->rows; r++)
        if(ioct->row[r]->column[column].value) return 1;
    return 0;
}

/*
 * value_cmp where a value set field is one of the columns: the member a is a
 * value of one of the rows which the referenced components of the structure b
 * select (X.682 10.19, 10.20).
 */
/* A value set field whose type is not INTEGER */
static int
column_is_other_set(arg_t *arg, const asn1c_ioc_table_and_objset_t *ioc,
                    ssize_t column) {
    asn1p_expr_t *type, *term;
    if(!ioc->ioct->rows || !column_is_value_set(ioc->ioct, column)) return 0;
    type = TQ_FIRST(&ioc->ioct->row[0]->column[column].field->members);
    term = type ? WITH_MODULE_NAMESPACE(type->module, ns,
        asn1f_find_terminal_type_ex(arg->asn, ns, type)) : NULL;
    return !term || term->expr_type != ASN_BASIC_INTEGER;
}

/*
 * The descriptor of the member of a value set field: its values are compared
 * as it encodes them.
 */
static void
emit_member_descriptor(arg_t *arg, const asn1p_expr_t *memb) {
    OUT("for(size_t m = 0; m < parent_type->elements_count; m++)\n");
    OUT("    if(!strcmp(parent_type->elements[m].name, \"%s\"))\n",
        memb->Identifier ? memb->Identifier : "");
    OUT("        result.type_descriptor = parent_type->elements[m].type;\n");
}

/*
 * The values of each row of a value set field which is not INTEGER, as the
 * constraint check of a type with that value set (X.682 10.19, 10.20), and
 * <name>_has() which calls the one of a row. A set which cannot be told or
 * is extensible permits any value.
 */
/*
 * A descriptor which encodes the value of memb as its own does, for the
 * comparison of single values.
 */
static const char *
value_check_descriptor(arg_t *arg, asn1p_expr_t *memb) {
    asn1p_expr_t *t = asn1f_find_terminal_type_ex(arg->asn, arg->ns, memb);
    switch(t ? t->expr_type : A1TC_INVALID) {
    case ASN_BASIC_OCTET_STRING: return "&asn_DEF_OCTET_STRING";
    case ASN_BASIC_BIT_STRING: return "&asn_DEF_BIT_STRING";
    case ASN_BASIC_OBJECT_IDENTIFIER: return "&asn_DEF_OBJECT_IDENTIFIER";
    case ASN_BASIC_RELATIVE_OID: return "&asn_DEF_RELATIVE_OID";
    default: return "0";    /* not read by the check */
    }
}

static int
emit_value_set_checks(arg_t *arg, const asn1p_expr_t *memb, const char *name,
                      size_t rows, const struct vset *vs) {
    size_t r;

    for(r = 0; r < rows; r++) {
        char *fn;
        if(!vs->node[r]) continue;
        fn = asn1c_strprintf("%s_row%zu", name, r);
        if(!fn) return -1;
        asn1c_emit_value_check(arg, (asn1p_expr_t *)(uintptr_t)memb,
                               vs->node[r], fn);
        free(fn);
    }
    OUT("static int\n");
    OUT("%s_has(size_t row, const asn_TYPE_descriptor_t *td, const void *sptr) {\n",
        name);
    INDENT(+1);
    OUT("(void)td; (void)sptr;\n");
    OUT("switch(row) {\n");
    for(r = 0; r < rows; r++)
        if(vs->node[r])
            OUT("case %zu: return %s_row%zu(td, sptr, 0, 0) ? 0 : 2;\n",
                r, name, r);
    OUT("default: return %s_any[row] != 0;\n", name);
    OUT("}\n");
    INDENT(-1);
    OUT("}\n");
    OUT("\n");
    return 0;
}

/*
 * The values random filling tries for a row: those written in its value set,
 * or else some of the sizes and characters it permits (X.680 51.5, 51.7).
 */
static void
emit_row_literals(arg_t *arg, asn1p_expr_t *memb,
                  const asn1p_constraint_t *node, char ***list,
                  size_t *count) {
    char **own = NULL;
    size_t n = 0, i, j;

    asn1c_single_value_literals(arg, memb, node, &own, &n);
    if(!n) asn1c_size_from_literals(arg, memb, node, &own, &n);
    for(i = 0; i < n; i++) {
        char **l;
        for(j = 0; j < *count; j++)
            if(!strcmp((*list)[j], own[i])) break;
        l = j == *count ? realloc(*list, (j + 1) * sizeof(*l)) : NULL;
        if(l) {
            *list = l;
            l[j] = own[i];
            (*count)++;
        } else {
            free(own[i]);
        }
    }
    free(own);
}

/*
 * The table of the values written in the sets which are not INTEGER: random
 * filling tries them for the selected row.
 */
static void
emit_value_set_texts(arg_t *arg, const asn1p_expr_t *memb, const char *name,
                       size_t rows, const struct vset *vs) {
    char **list = NULL;
    size_t count = 0, j, r;

    for(r = 0; r < rows; r++)
        if(vs->node[r])
            emit_row_literals(arg, (asn1p_expr_t *)(uintptr_t)memb,
                              vs->node[r], &list, &count);
    GEN_INCLUDE_STD("asn_ioc");
    OUT("static const asn_ioc_cell_t %s_cells[] = {\n", name);
    for(j = 0; j < count; j++) {
        OUT("\t{ \"&v\", aioc__xer_value, 0, %s, { 0, 0 } },\n", list[j]);
        free(list[j]);
    }
    if(!count) OUT("\t{ \"&v\", aioc__undefined, 0, 0, { 0, 0 } }\n");
    OUT("};\n");
    OUT("static const asn_ioc_set_t %s_set[] = {\n", name);
    OUT("\t{ %zu, 1, %s_cells }\n", count, name);
    OUT("};\n");
    OUT("\n");
    free(list);
}

/*
 * The column of a value set field which is not INTEGER, of a member with a
 * simple table constraint of a closed set (X.682 10.6 c), when every row's
 * set can be told, or -1.  Sets of the types which the check of the member
 * itself covers (the union of the rows) are not counted.
 */
static ssize_t
member_vset_column(arg_t *arg, asn1p_expr_t *expr,
                   const asn1c_ioc_table_and_objset_t *ioc) {
    const asn1p_constraint_t *crc;
    asn1p_expr_t *type, *term;
    const char *field;
    ssize_t column;
    struct vset vs;
    size_t r;
    int named;

    if((arg->flags & A1C_NO_CONSTRAINTS) || !ioc || !ioc->ioct
       || !ioc->ioct->rows || ioc->ioct->extensible
       || expr->meta_type != AMT_TYPEREF || expr->expr_type != A1TC_REFERENCE
       || !expr->reference)
        return -1;
    named = expr->reference->comp_count != 2
        || expr->reference->components[1].name[0] != '&';
    /* a defined type over the field, constrained here (X.682 10.1, X.681
     * 14.3): its own constraint has no value of the rows */
    field = named ? written_value_field(arg, expr)
                  : expr->reference->components[1].name;
    if(!field || !expr->constraints) {
        if(named) return -1;
    }
    crc = asn1p_get_component_relation_constraint(
        named ? expr->constraints : expr->combined_constraints);
    if(!crc || crc->el_count != 1) return -1;
    column = find_column_index(arg, ioc, field);
    if(column < 0 || !column_is_value_set(ioc->ioct, column)) return -1;
    type = TQ_FIRST(&ioc->ioct->row[0]->column[column].field->members);
    term = type ? WITH_MODULE_NAMESPACE(type->module, ns,
        asn1f_find_terminal_type_ex(arg->asn, ns, type)) : NULL;
    if(!term || (!named && (term->expr_type == ASN_BASIC_INTEGER
       || term->expr_type == ASN_BASIC_ENUMERATED
       || term->expr_type == ASN_BASIC_BOOLEAN
       || term->expr_type == ASN_BASIC_REAL
       || (term->expr_type & ASN_STRING_MASK))))
        return -1;
    if(vset_collect(arg, ioc, (size_t)column, expr, &vs, -2)) return -1;
    for(r = 0; r < ioc->ioct->rows; r++) {
        static const asn1p_expr_t *warned;
        if(vs.any[r] == 1 && warned != expr) {
            WARNING("%s at line %d: the values of a value set of %s cannot "
                    "be told: the table constraint is not checked (X.682 "
                    "10.6 c)", expr->Identifier, expr->_lineno,
                    ioc->objset->Identifier);
            warned = expr;
        }
        if(vs.any[r]) column = -1;
        asn1p_constraint_free(vs.node[r]);
    }
    free(vs.node);
    free(vs.range);
    free(vs.any);
    return column;
}

/*
 * <name>_constraint(), from the second line: the checks of <base><suffix>,
 * then the value sets of all rows (X.682 10.6 c).
 */
static void
emit_vset_rows_check(arg_t *arg, const char *name, const char *base,
                     const char *suffix, const char *set,
                     const asn1c_ioc_table_and_objset_t *ioc) {
    OUT("%s_constraint(const asn_TYPE_descriptor_t *td, const void *sptr,\n",
        name);
    OUT("\t\tasn_app_constraint_failed_f *ctfailcb, void *app_key) {\n");
    INDENT(+1);
    OUT("size_t row;\n");
    OUT("if(%s%s(td, sptr, ctfailcb, app_key))\n", base, suffix);
    OUT("\treturn -1;\n");
    OUT("if(!sptr) return 0;\t/* a request for the values */\n");
    OUT("for(row = 0; row < %zu; row++)\n", ioc->ioct->rows);
    OUT("    if(%s_has(row, td, sptr)) return 0;\n", set);
    OUT("ASN__CTFAIL(app_key, td, sptr,\n");
    OUT("\t\"%%s: table constraint failed, not a value of the object set %s (%%s:%%d)\",\n",
        ioc->objset->Identifier);
    OUT("\ttd->name, __FILE__, __LINE__);\n");
    OUT("return -1;\n");
    INDENT(-1);
    OUT("}\n");
    OUT("\n");
}

/*
 * memb_<name>_vset_<index>: the checks of the member itself, then the value
 * sets of all rows (X.682 10.6 c).
 */
/*
 * <set>_has(): whether the value is in the value set of a row.
 */
static int
emit_vset_check(arg_t *arg, asn1p_expr_t *expr, const char *set,
                const asn1c_ioc_table_and_objset_t *ioc, size_t column) {
    size_t rows = ioc->ioct->rows;
    struct vset vs;
    size_t r;

    if(vset_collect(arg, ioc, column, expr, &vs, -2)) return -1;
    emit_value_set_ranges(arg, set, rows, &vs);
    if(emit_value_set_checks(arg, expr, set, rows, &vs)) return -1;
    for(r = 0; r < rows; r++) asn1p_constraint_free(vs.node[r]);
    free(vs.node);
    free(vs.range);
    free(vs.any);
    return 0;
}

static int
emit_member_vset_check(arg_t *arg, asn1p_expr_t *expr, const char *name,
                       int name_index,
                       const asn1c_ioc_table_and_objset_t *ioc, size_t column) {
    size_t rows = ioc->ioct->rows;
    char *set = asn1c_strprintf("asn_VST_%s_%d", name, name_index);

    if(!set || emit_vset_check(arg, expr, set, ioc, column)) return -1;
    OUT("static int\n");
    OUT("memb_%s_vset_%d(const asn_TYPE_descriptor_t *td, const void *sptr,\n",
        name, name_index);
    OUT("\t\tasn_app_constraint_failed_f *ctfailcb, void *app_key) {\n");
    INDENT(+1);
    OUT("size_t row;\n");
    OUT("if(memb_%s_constraint_%d(td, sptr, ctfailcb, app_key))\n",
        name, name_index);
    OUT("\treturn -1;\n");
    OUT("if(!sptr) return 0;\t/* a request for the values */\n");
    OUT("for(row = 0; row < %zu; row++)\n", rows);
    OUT("    if(%s_has(row, td, sptr)) return 0;\n", set);
    OUT("ASN__CTFAIL(app_key, td, sptr,\n");
    OUT("\t\"%%s: table constraint failed, not a value of the object set %s (%%s:%%d)\",\n",
        ioc->objset->Identifier);
    OUT("\ttd->name, __FILE__, __LINE__);\n");
    OUT("return -1;\n");
    INDENT(-1);
    OUT("}\n");
    OUT("\n");
    free(set);
    return 0;
}

static int
emit_selected_rows_cmp(arg_t *arg, const asn1p_expr_t *expr, const char *name,
                       const char *keys_name,
                       const asn1c_ioc_table_and_objset_t *ioc,
                       const char *tsfx,
                       const struct selector_key *keys, size_t nkeys,
                       ssize_t for_column, const char *value_cmp) {
    int own_unique = own_value_unique(ioc->ioct, for_column);
    int unique = 0;
    int set_column = column_is_value_set(ioc->ioct, for_column);
    struct vset vs;
    char *set = NULL;
    char read[200];

    if(set_column) {
        if(vset_collect(arg, ioc, (size_t)for_column, expr, &vs, 0))
            return -1;
        set = asn1c_strprintf("asn_VS_%s", name);
        if(!set) return -1;
        emit_value_set_ranges(arg, set, ioc->ioct->rows, &vs);
        if(vs.other) {
            if(emit_value_set_checks(arg, expr, set, ioc->ioct->rows, &vs))
                return -1;
        } else {
            emit_value_set_has(arg, set, vs.ranges);
        }
        /* random filling draws from the samples */
        if(vs.other)
            emit_value_set_texts(arg, expr, set, ioc->ioct->rows, &vs);
        else
            emit_value_range_samples(arg, set, &vs,
                asn1c_type_fits_long(arg, (asn1p_expr_t *)(uintptr_t)expr)
                    == FL_NOTFIT);
        /* a further relation: the member keeps the values of its first,
         * emit_table_checks() takes these for its own */
        if(further_selector) {
            free(further_set_name);
            further_set_name = strdup(set);
        } else {
            value_set_member_of = expr;
            free(value_set_member_name);
            value_set_member_name = strdup(set);
        }
    }
    OUT("static int\n");
    OUT("%s(const asn_TYPE_descriptor_t *td, const void *a, const void *b) {\n",
        name);
    INDENT(+1);
    OUT("const asn_ioc_set_t *itable = asn_IOS_%s_%d%s;\n",
        MKID(ioc->objset), ioc->objset->_type_unique_index, tsfx);
    OUT("size_t row;\n");
    if(set_column && vs.ranges) {
        OUT("intmax_t value;\n");
        OUT("%s\n", integer_read(arg, expr, "a", "return 1", read,
            sizeof(read)));
    } else if(set_column && !vs.other) {
        OUT("intmax_t value = 0;\n");
        OUT("(void)a;\n");
    }
    OUT("(void)td;\n");
    if(own_unique) {
        for(size_t kn = 0; kn < nkeys; kn++)
            if(ioc->ioct->row[0]->column[keys[kn].column].field->unique)
                unique = 1;
        OUT("int other = 0%s;\n", unique ? ", found = 0" : "");
    }
    OUT("for(row=0; row < itable->rows_count; row++) {\n");
    INDENT(+1);
    if(own_unique) {
        OUT("const asn_ioc_cell_t *cell = &itable->rows[row * itable->columns_count + %zd];\n",
            for_column);
        OUT("if(cell->value_sptr\n");
        OUT("   && %s(td, a, cell->value_sptr) == 0) {\n",
            value_cmp ? value_cmp : "td->op->compare_struct");
        OUT("    if(%s_key1(b, row).presence_index", keys_name);
        for(size_t kn = 1; kn < nkeys; kn++) {
            OUT("\n");
            OUT("       && %s_key%zu(b, row).presence_index", keys_name, kn + 1);
        }
        OUT(")\n");
        OUT("        return 0;\n");
        OUT("    other = 1;\t/* its object is not selected */\n");
        OUT("}\n");
        for(size_t kn = 0; kn < nkeys; kn++) {
            if(!ioc->ioct->row[0]->column[keys[kn].column].field->unique)
                continue;
            OUT("if(%s_key%zu(b, row).presence_index)\n", keys_name, kn + 1);
            OUT("    found = 1;\n");
        }
        INDENT(-1);
        OUT("}\n");
        OUT("/* a new object of the extensible set may have both (X.681 12.9) */\n");
        OUT("return %s;\n", unique ? "found || other" : "other");
        INDENT(-1);
        OUT("}\n");
        OUT("\n");
        return 0;
    }
    if(!set_column)
        OUT("const asn_ioc_cell_t *cell = &itable->rows[row * itable->columns_count + %zd];\n",
            for_column);
    OUT("if(!%s_key1(b, row).presence_index", keys_name);
    for(size_t kn = 1; kn < nkeys; kn++) {
        OUT("\n");
        OUT("   || !%s_key%zu(b, row).presence_index", keys_name, kn + 1);
    }
    OUT(")\n");
    OUT("    continue;\n");
    if(set_column && vs.other) {
        OUT("if(%s_has(row, td, a))\n", set);
    } else if(set_column) {
        OUT("if(%s_has(row, value))\n", set);
    } else {
        OUT("if(cell->value_sptr\n");
        OUT("   && %s(td, a, cell->value_sptr) == 0)\n",
            value_cmp ? value_cmp : "td->op->compare_struct");
    }
    OUT("    return 0;\n");
    INDENT(-1);
    OUT("}\n");
    OUT("return 1;\n");
    INDENT(-1);
    OUT("}\n");
    OUT("\n");
    if(set_column) {
        free(set);
        for(size_t r = 0; r < ioc->ioct->rows; r++)
            asn1p_constraint_free(vs.node[r]);
        free(vs.node);
        free(vs.range);
        free(vs.any);
    }
    return 0;
}

/* The condition that the row has the value of every referenced component */
static void
emit_selector_row_has_keys(arg_t *arg, const char *name, size_t nkeys) {
    for(size_t kn = 0; kn < nkeys; kn++) {
        OUT("\n");
        OUT("   && %s_key%zu(parent_sptr, row).presence_index", name, kn + 1);
    }
}

/*
 * Skips a row without a type and counts the others: presence_index is the
 * alternative of the open type. The table of a further relation is by all
 * rows: a type which is defined nowhere makes its cell undefined too.
 */
static void
emit_row_count(arg_t *arg, const char *indent, int blank) {
    if(further_selector) OUT("%spresence_index++;\n", indent);
    OUT("%sif(type_cell->cell_kind == aioc__undefined)\n", indent);
    OUT("%s    continue;\n", indent);
    if(blank) OUT("\n");
    if(!further_selector) OUT("%spresence_index++;\n", indent);
}

static int column_is_key(const asn1p_ioc_table_t *ioct, size_t column);

/* Whether the set itself is extensible, not only one behind its links */
static int
written_set_extensible(const asn1c_ioc_table_and_objset_t *tao) {
    const asn1p_expr_t *set = tao->objset->path_of ? tao->objset->path_of
                                                   : tao->objset;
    return set->ioc_table && set->ioc_table->extensible;
}

/*
 * -fopen-type-unknown: whether a value of the column which no listed type
 * decodes is kept as received. 1: for the rows behind a link to an extensible
 * object set (X.681 12.5, 12.9), unless the linked UNIQUE field is referred to
 * (a value of it found in that set decides the type, E.2). 2: for all rows:
 * the set is extensible (`extensible`) and no referenced field is UNIQUE, so
 * another object may have these values and any type (X.681 12.9).
 */
static int
column_may_be_unlisted(const asn1p_ioc_table_t *ioct, size_t column,
                       const struct selector_key *keys, size_t nkeys,
                       int extensible) {
    int open = 0, unique = 0;
    for(size_t kn = 0; kn < nkeys; kn++)
        unique |= column_is_key(ioct, keys[kn].column);
    if(extensible && !unique && ioct->rows) return 2;
    for(size_t r = 0; r < ioct->rows; r++) {
        open |= ioct->row[r]->column[column].linked_open;
        for(size_t kn = 0; kn < nkeys; kn++)
            if(ioct->row[r]->column[keys[kn].column].link_unique) return 0;
    }
    return open;
}

/* 1: a value which the row's listed type does not decode may be of another */
static void
emit_unlisted_rows(arg_t *arg, const asn1p_ioc_table_t *ioct, size_t column,
                   int all) {
    OUT("static const unsigned char unlisted_row[] = {");
    for(size_t r = 0; r < ioct->rows; r++)
        OUT("%s%d", r ? ", " : " ",
            all == 2 || ioct->row[r]->column[column].linked_open);
    OUT(" };\n");
}

/* "if(" every key selects the row `row`, after `first` */
static void
emit_selector_row_matches(arg_t *arg, const char *first, const char *name,
                          size_t nkeys, const char *row) {
    OUT("if(%s", first);
    for(size_t kn = 0; kn < nkeys; kn++) {
        if(kn) OUT("\n");
        OUT("%s%s_key%zu(parent_sptr, %s).presence_index",
            kn ? "   && " : "", name, kn + 1, row);
    }
    OUT(")");
}

/* the member's rows function is there for <T>_PR_unknown alone */
static int rows_for_unlisted;

/*
 * The rows function of a selector (asn_type_rows_f) and the ioc_key which
 * gives it to the decoders and the constraint checks. unlisted: after the
 * listed types, <T>_PR_unknown for the selected rows of extensible linked sets.
 */
static void
emit_selector_rows(arg_t *arg, asn1p_expr_t *expr,
                   asn1c_ioc_table_and_objset_t *opt_ioc, const char *name, size_t nkeys, ssize_t for_column,
                   const char *tsfx, int dup, int unlisted) {
    OUT("static asn_type_selector_result_t\n");
    OUT("%s_rows(const asn_TYPE_descriptor_t *parent_type, const void *parent_sptr, size_t *row) {\n", name);
    INDENT(+1);
    OUT("asn_type_selector_result_t result = {0, 0, 0, 0, 0, 0};\n");
    OUT("const asn_ioc_set_t *itable = asn_IOS_%s_%d%s;\n",
        MKID(opt_ioc->objset), opt_ioc->objset->_type_unique_index, tsfx);
    OUT("size_t next, presence_index = 0;\n");
    if(dup) emit_index_to_presence(arg, expr, opt_ioc, (size_t)for_column);
    OUT("\n");
    OUT("for(next=0; next < itable->rows_count; next++) {\n");
    INDENT(+1);
    OUT("const asn_ioc_cell_t *type_cell = &itable->rows[next * itable->columns_count + %zd];\n",
        for_column);
    emit_row_count(arg, "", 0);
    OUT("if(next < *row\n");
    for(size_t kn = 0; kn < nkeys; kn++)
        OUT("   || !%s_key%zu(parent_sptr, next).presence_index%s\n", name,
            kn + 1, kn + 1 < nkeys ? "" : ")");
    OUT("    continue;\n");
    OUT("result.type_descriptor = type_cell->type_descriptor;\n");
    OUT("result.presence_index = %s;\n",
        dup ? "indexToPresence[presence_index]" : "presence_index");
    OUT("break;\n");
    INDENT(-1);
    OUT("}\n");
    if(unlisted) {
        /* once, after the last of the listed types */
        OUT("if(next == itable->rows_count && *row <= next) {\n");
        INDENT(+1);
        emit_unlisted_rows(arg, opt_ioc->ioct, (size_t)for_column, unlisted);
        OUT("size_t r;\n");
        OUT("for(r=0; r < itable->rows_count; r++) {\n");
        INDENT(+1);
        emit_selector_row_matches(arg, "unlisted_row[r] && ", name, nkeys, "r");
        OUT(" {\n");
        OUT("    result.type_descriptor = &asn_DEF_OPEN_TYPE_raw;\n");
        OUT("    result.presence_index = %d;\t/* _PR_unknown */\n",
            open_type_alt_count(arg->asn, opt_ioc, (size_t)for_column) + 1);
        OUT("    break;\n");
        OUT("}\n");
        INDENT(-1);
        OUT("}\n");
        INDENT(-1);
        OUT("}\n");
    }
    OUT("*row = next + 1;\n");
    OUT("(void)parent_type;\n");
    OUT("return result;\n");
    INDENT(-1);
    OUT("}\n");
    OUT("static const asn_type_rows_key_t %s_rows_key = {\n", name);
    OUT("\t{ { 0, 1 }, 0, %s, 0 }, %s_rows\n",
        rows_checks_name && !further_selector ? rows_checks_name : "0", name);
    OUT("};\n");
    OUT("\n");
    free(rows_key_name);
    rows_key_name = asn1c_strprintf("%s_rows_key", name);
}

/*
 * The selector of a component relation with several "@" (X.682 10.7): the row
 * is the first one which has the value of every referenced component (10.19,
 * 10.20), and one of them absent is told apart from no row (10.18). Each has
 * a function that reaches its component and compares it with a row; its
 * presence_index is 2 when it has the value of the row, 1 when a time has it
 * in another notation, else 0. A row past the last one only looks whether the
 * component is there.
 */
static int
emit_selector_of_keys(arg_t *arg, asn1p_expr_t *expr,
                      asn1c_ioc_table_and_objset_t *opt_ioc,
                      const char *sel_id,
                      struct selector_key *keys, size_t nkeys,
                      ssize_t for_column, const char *for_field,
                      int value_field, const char *for_cmp, int dup,
                      int ot_unknown, int several) {
    int save_target = arg->target->target;
    /* the table of the types and values of the rows */
    const char *tsfx = value_field
        ? asn1c_ioc_table_suffix(arg, opt_ioc->objset, for_column, expr)
        : keys[0].tsfx;
    char *name = asn1c_strprintf("select_%s_%s_type",
                                 c_name(arg).compound_name, sel_id);
    char *rows_cmp = NULL;
    int unique = 0;
    /* whether a value set field is one of the columns */
    int set_column = column_is_value_set(opt_ioc->ioct, for_column);
    int set_mode = set_column;
    int own_unique = value_field
                     && own_value_unique(opt_ioc->ioct, for_column);

    if(!name) return -1;
    for(size_t kn = 0; kn < nkeys; kn++) {
        if(opt_ioc->ioct->row[0]->column[keys[kn].column].field->unique)
            unique = 1;
        if(keys[kn].is_set) set_mode = 1;
    }
    /* its comparison looks for the selected rows itself */
    if(own_unique) set_mode = 1;

    /* a second table of the members names the selector made */
    REDIR(real_table_emitting ? OT_IGNORE : OT_CODE);
    for(size_t kn = 0; kn < nkeys; kn++) {
        struct selector_key *key = &keys[kn];
        char *sel_cont = NULL;
        const char *sel_pre = "";
        const char *sel_base;

        if(key->is_set) {
            char *kset = asn1c_strprintf("%s_set%zu", name, kn + 1);
            if(!kset) return -1;
            emit_value_set_ranges(arg, kset, opt_ioc->ioct->rows, &key->vs);
            if(key->vs.other) {
                if(emit_value_set_checks(arg, key->memb, kset,
                                         opt_ioc->ioct->rows, &key->vs))
                    return -1;
            } else {
                emit_value_set_has(arg, kset, key->vs.ranges);
            }
            free(kset);
        }
        emit_selector_default_decls(arg, key->memb);
        OUT("static asn_type_selector_result_t\n");
        OUT("%s_key%zu(const void *parent_sptr, size_t row) {\n", name, kn + 1);
        INDENT(+1);
        OUT("asn_type_selector_result_t result = {0, 0, 0, 0, 0, 0};\n");
        OUT("const asn_ioc_set_t *itable = asn_IOS_%s_%d%s;\n",
            MKID(opt_ioc->objset), opt_ioc->objset->_type_unique_index,
            key->tsfx);
        sel_base = emit_selector_base(arg, &key->at_res, key->group,
                                      &sel_cont);
        if(!sel_base) return -1;
        sel_base = emit_selector_path(arg, key->path, key->path_len, sel_base,
            &sel_cont, &sel_pre,
            key->at_res.target
                && key->at_res.target->expr_type == ASN_CONSTR_CHOICE
                && !key->group ? key->at_res.target : NULL);
        if(!sel_base) return -1;
        emit_selector_value(arg, key->memb, sel_base, sel_cont, sel_pre);
        OUT("\n");
        OUT("if(row < itable->rows_count) {\n");
        INDENT(+1);
        if(key->is_set) {
            /* X.682 10.19 b */
            char read[200];
            if(!key->vs.other) OUT("intmax_t value;\n");
            if(key->vs.other) {
                OUT("result.presence_index = %s_set%zu_has(row, %s,\n",
                    name, kn + 1, value_check_descriptor(arg, key->memb));
                OUT("    constraining_value);\n");
            } else if(key->vs.ranges) {
                OUT("%s\n", integer_read(arg, key->memb, "constraining_value",
                    "{ result.presence_index = 1; return result; }",
                    read, sizeof(read)));
            } else {
                /* no range: the value does not matter */
                OUT("(void)constraining_value;\n");
                OUT("value = 0;\n");
            }
            if(!key->vs.other)
                OUT("result.presence_index = %s_set%zu_has(row, value);\n",
                    name, kn + 1);
            INDENT(-1);
            OUT("}\n");
        } else {
            OUT("const asn_ioc_cell_t *constraining_cell = &itable->rows[row * itable->columns_count + %zd];\t/* %s */\n",
                key->column, key->cfield);
            OUT("if(constraining_cell->value_sptr) {\n");
            if(key->is_time) {
                OUT("    if(OCTET_STRING_compare(constraining_cell->type_descriptor, constraining_value, constraining_cell->value_sptr) == 0)\n");
                OUT("        result.presence_index = 2;\n");
                OUT("    else if(%s(constraining_cell->type_descriptor, constraining_value, constraining_cell->value_sptr) == 0)\n",
                    key->cmp);
                OUT("        result.presence_index = 1;\n");
            } else {
                OUT("    if(%s(constraining_cell->type_descriptor, constraining_value, constraining_cell->value_sptr) == 0)\n",
                    key->cmp);
                OUT("        result.presence_index = 2;\n");
            }
            OUT("}\n");
            INDENT(-1);
            OUT("}\n");
        }
        emit_selector_default_free(arg, key->memb);
        OUT("return result;\n");
        INDENT(-1);
        OUT("}\n");
        OUT("\n");
        free(sel_cont);
    }

    /* value sets: the comparison looks for the selected rows itself */
    if(set_mode && value_field) {
        rows_cmp = asn1c_strprintf("select_%s_%s_rows_cmp",
                                   c_name(arg).compound_name, sel_id);
        if(!rows_cmp) return -1;
        if(emit_selected_rows_cmp(arg, expr, rows_cmp, name, opt_ioc, tsfx,
                                  keys, nkeys, for_column, for_cmp))
            return -1;
    } else
    /* none of the keys is UNIQUE: several rows may be selected */
    if(value_field && !unique) {
        rows_cmp = asn1c_strprintf("select_%s_%s_rows_cmp",
                                   c_name(arg).compound_name, sel_id);
        if(!rows_cmp) return -1;
        emit_selector_keys_rows_cmp(arg, rows_cmp, opt_ioc, tsfx, keys, nkeys,
                                    for_column, for_cmp);
    }

    OUT("static asn_type_selector_result_t\n");
    OUT("%s(const asn_TYPE_descriptor_t *parent_type, const void *parent_sptr) {\n", name);
    INDENT(+1);
    OUT("asn_type_selector_result_t result = {0, 0, 0, 0, 0, 0};\n");
    OUT("asn_type_selector_result_t key;\n");
    OUT("const asn_ioc_set_t *itable = asn_IOS_%s_%d%s;\n",
        MKID(opt_ioc->objset), opt_ioc->objset->_type_unique_index, tsfx);
    OUT("size_t for_column = %zd; /* %s */\n", for_column, for_field);
    OUT("size_t row, presence_index = 0;\n");
    OUT("unsigned score, best = 0;\n");
    if(expr->value_field) OUT("size_t taken = itable->rows_count;\n");
    if(dup) emit_index_to_presence(arg, expr, opt_ioc, (size_t)for_column);
    OUT("\n");
    OUT("/* every referenced component has to be there */\n");
    for(size_t kn = 0; kn < nkeys; kn++) {
        OUT("key = %s_key%zu(parent_sptr, itable->rows_count);\n", name, kn + 1);
        OUT("if(key.id_absent || key.late) return key;\n");
    }
    OUT("\n");
    OUT("for(row=0; row < itable->rows_count && best < 2; row++) {\n");
    INDENT(+1);
    OUT("const asn_ioc_cell_t *type_cell = &itable->rows[row * itable->columns_count + for_column];\n");
    OUT("\n");
    if(set_column) {
        /* a value set field has no cells: the comparison reads the sets */
        OUT("(void)type_cell;\n");
        OUT("(void)presence_index;\n");
        OUT("\n");
        OUT("presence_index++;\n");
    } else {
        emit_row_count(arg, "", 1);
    }
    OUT("score = %s_key1(parent_sptr, row).presence_index;\n", name);
    for(size_t kn = 1; kn < nkeys; kn++) {
        OUT("if(score) {\n");
        OUT("    key = %s_key%zu(parent_sptr, row);\n", name, kn + 1);
        OUT("    if(key.presence_index < score) score = key.presence_index;\n");
        OUT("}\n");
    }
    OUT("if(score <= best)\n");
    OUT("    continue;\n");
    OUT("best = score;\n");
    if(expr->value_field) OUT("taken = row;\n");
    if(set_column) {
        GEN_INCLUDE_STD("NativeInteger");
        OUT("result.type_descriptor = &asn_DEF_NativeInteger;\n");
        OUT("result.presence_index = 1;\n");
        if(column_is_other_set(arg, opt_ioc, for_column))
            emit_member_descriptor(arg, expr);
    } else {
        OUT("result.type_descriptor = type_cell->type_descriptor;\n");
        OUT("result.presence_index = %s;\n",
            dup ? "indexToPresence[presence_index]" : "presence_index");
    }
    if(value_field && set_mode) {
        OUT("result.value_sptr = parent_sptr;\n");
        OUT("result.value_cmp = %s;\n", rows_cmp);
    } else if(value_field) {
        OUT("result.value_sptr = type_cell->value_sptr;\n");
        if(rows_cmp || for_cmp)
            OUT("result.value_cmp = %s;\n", rows_cmp ? rows_cmp : for_cmp);
    }
    INDENT(-1);
    OUT("}\n");
    if(expr->value_field) {
        /* with one UNIQUE key the referenced values select one object */
        size_t id_column = keys[0].column;
        for(size_t kn = 0; kn < nkeys; kn++)
            if(opt_ioc->ioct->row[0]->column[keys[kn].column].field->unique)
                id_column = keys[kn].column;
        OUT("row = taken;\n");
        emit_selector_row_values(arg, expr, opt_ioc, id_column, for_column);
    }
    if(!set_column && column_has_empty_cells(opt_ioc->ioct, for_column)) {
        OUT("if(!result.presence_index) {\n");
        INDENT(+1);
        OUT("/* a selected row without the field permits no value */\n");
        OUT("for(row=0; row < itable->rows_count; row++) {\n");
        INDENT(+1);
        OUT("if(itable->rows[row * itable->columns_count + for_column].cell_kind == aioc__undefined");
        emit_selector_row_has_keys(arg, name, nkeys);
        OUT(")\n");
        OUT("    result.value_cmp = asn_no_permitted_value;\n");
        INDENT(-1);
        OUT("}\n");
        INDENT(-1);
        OUT("}\n");
    }
    emit_selector_keys_verdict(arg, opt_ioc->ioct, name, keys, nkeys,
                               for_column, written_set_extensible(opt_ioc));
    /* further table constraints are looked at by the runtime */
    int unlisted = ot_unknown
        ? column_may_be_unlisted(opt_ioc->ioct, (size_t)for_column, keys,
                                 nkeys, written_set_extensible(opt_ioc))
        : 0;
    /* one listed type: asn_check_constraints() permits another one of a
     * selected extensible linked set, as emit_selector_verdict() does */
    /* a further relation (X.682 10.21) permits any type in the same case */
    if((unlisted && !several && nkeys == 1
        && column_is_key(opt_ioc->ioct, keys[0].column))
       || (further_selector && !value_field
           && column_may_be_unlisted(opt_ioc->ioct, (size_t)for_column, keys,
                                     nkeys, 0))) {
        OUT("for(row=0; row < itable->rows_count; row++) {\n");
        INDENT(+1);
        emit_unlisted_rows(arg, opt_ioc->ioct, (size_t)for_column, unlisted);
        emit_selector_row_matches(arg, "unlisted_row[row] && ", name, nkeys,
                                  "row");
        OUT("\n");
        OUT("    result.value_cmp = asn_any_permitted_value;\n");
        INDENT(-1);
        OUT("}\n");
    }
    if(own_unique) {
        /* also where no row is selected */
        size_t r = 0;
        while(!opt_ioc->ioct->row[r]->column[for_column].value) r++;
        OUT("if(result.value_cmp != asn_no_permitted_value) {\n");
        OUT("    result.type_descriptor = itable->rows[%zu * itable->columns_count + for_column].type_descriptor;\n", r);
        OUT("    result.value_sptr = parent_sptr;\n");
        OUT("    result.value_cmp = %s;\n", rows_cmp);
        OUT("}\n");
    }
    if(ot_unknown) {
        /* -fopen-type-unknown: no object of the set has these values */
        OUT("if(!result.presence_index) {\n");
        INDENT(+1);
        OUT("for(row=0; row < itable->rows_count; row++) {\n");
        INDENT(+1);
        if(unlisted)
            emit_unlisted_rows(arg, opt_ioc->ioct, (size_t)for_column,
                               unlisted);
        emit_selector_row_matches(arg, unlisted ? "!unlisted_row[row] && " : "",
                                  name, nkeys, "row");
        OUT("\n");
        OUT("    return result;\t/* an object without a type */\n");
        INDENT(-1);
        OUT("}\n");
        OUT("result.type_descriptor = &asn_DEF_OPEN_TYPE_raw;\n");
        OUT("result.presence_index = %d;\t/* _PR_unknown */\n",
            open_type_alt_count(arg->asn, opt_ioc, (size_t)for_column) + 1);
        INDENT(-1);
        OUT("}\n");
    }
    OUT("(void)parent_type;\n");
    OUT("return result;\n");
    INDENT(-1);
    OUT("}\n");
    OUT("\n");
    free(rows_cmp);
    if(unlisted && !several) rows_for_unlisted = 1;
    if(several || unlisted)
        emit_selector_rows(arg, expr, opt_ioc, name, nkeys, for_column, tsfx,
                           dup, unlisted);

    REDIR(save_target);
    OUT("%s", name);
    if(further_selector) {
        free(further_selector_name);
        further_selector_name = name;
    } else {
        free(name);
    }
    return 0;
}

/* A UNIQUE field, also one whose values repeat (X.681 13.4) */
static int
column_is_key(const asn1p_ioc_table_t *ioct, size_t column) {
    return ioct->row[0]->column[column].field->unique
           || ioct->row[0]->column[column].key;
}

/*
 * The end of the selector of a relation with one "@".  A constraint of an
 * extensible set which is not satisfied is an error only if a value of a
 * UNIQUE field is found in the set (X.681 12.9, E.2): with another referenced
 * field every value is permitted.  A further constraint of a closed set
 * permits none when no object has the referenced value (X.682 10.19); the
 * first one is the identifier's own constraint.
 */
static void
emit_selector_verdict(arg_t *arg, const asn1p_ioc_table_t *ioct,
                      size_t column, const char *cmp, int extensible) {
    if(!ioct->rows) return;
    /* a UNIQUE field: its value tells whether the constraint applies */
    if(column_is_key(ioct, column)) extensible = ioct->extensible;
    if(extensible) {
        /* X.681 12.5, 12.9: the linked set of the object is extensible, so
         * another object of it may have any value */
        int open = 0;
        for(size_t r = 0; r < ioct->rows; r++) open |= ioct->row[r]->open_row;
        if(open && column_is_key(ioct, column)) {
            OUT("for(row=0; row < itable->rows_count; row++) {\n");
            OUT("    static const unsigned char open_row[] = {");
            for(size_t r = 0; r < ioct->rows; r++)
                OUT("%s%d", r ? ", " : " ", ioct->row[r]->open_row);
            OUT(" };\n");
            OUT("    const asn_ioc_cell_t *constraining_cell = &itable->rows[row * itable->columns_count + %zu];\n", column);
            OUT("    if(open_row[row] && constraining_cell->value_sptr\n");
            OUT("       && %s(constraining_cell->type_descriptor, constraining_value, constraining_cell->value_sptr) == 0)\n", cmp);
            OUT("        result.value_cmp = asn_any_permitted_value;\n");
            OUT("}\n");
        }
        if(!column_is_key(ioct, column)) {
            OUT("/* another object of the extensible set may have this value */\n");
            OUT("result.value_cmp = asn_any_permitted_value;\n");
        }
        return;
    }
    if(ioct->extensible) {
        /* a closed set with an extensible linked set: any value where a
         * selected object has one (X.681 12.5, 12.9), else as that of
         * any closed set (12.8) */
        for(size_t r = 0; r < ioct->rows; r++) {
            if(!ioct->row[r]->column[column].linked_open) continue;
            /* the referenced value is of the linked set: another object
             * of it may have any */
            OUT("result.value_cmp = asn_any_permitted_value;\n");
            return;
        }
        OUT("for(row=0; row < itable->rows_count; row++) {\n");
        OUT("    static const unsigned char open_row[] = {");
        for(size_t r = 0; r < ioct->rows; r++)
            OUT("%s%d", r ? ", " : " ", ioct->row[r]->open_row);
        OUT(" };\n");
        OUT("    const asn_ioc_cell_t *constraining_cell = &itable->rows[row * itable->columns_count + %zu];\n", column);
        OUT("    if(open_row[row] && constraining_cell->value_sptr\n");
        OUT("       && %s(constraining_cell->type_descriptor, constraining_value, constraining_cell->value_sptr) == 0)\n", cmp);
        OUT("        result.value_cmp = asn_any_permitted_value;\n");
        OUT("}\n");
    }
    if(further_selector) {
        OUT("for(row=0; row < itable->rows_count; row++) {\n");
        OUT("    const asn_ioc_cell_t *constraining_cell = &itable->rows[row * itable->columns_count + %zu];\n", column);
        OUT("    if(constraining_cell->value_sptr\n");
        OUT("       && %s(constraining_cell->type_descriptor, constraining_value, constraining_cell->value_sptr) == 0)\n", cmp);
        OUT("        break;\n");
        OUT("}\n");
        OUT("/* no object has this value: none is permitted */\n");
        OUT("if(row == itable->rows_count)\n");
        OUT("    result.value_cmp = asn_no_permitted_value;\n");
    }
}

static int value_cell_is_empty(const struct asn1p_ioc_cell_s *c);

/*
 * The same for several "@" (X.682 10.7): the constraint needs a row with the
 * values of all of them (10.19).  In an extensible set that is so only when
 * the value of a UNIQUE one is found (X.681 12.9, E.2).
 */
static void
emit_selector_keys_verdict(arg_t *arg, const asn1p_ioc_table_t *ioct,
                           const char *name,
                           const struct selector_key *keys, size_t nkeys,
                           ssize_t for_column, int extensible) {
    size_t row, kn, unique = 0, empty = 0;
    int open = 0;

    if(!ioct->rows) return;
    for(kn = 0; kn < nkeys; kn++)
        if(column_is_key(ioct, keys[kn].column)) unique++;
    /* a UNIQUE field: its value tells whether the constraint applies */
    if(unique) extensible = ioct->extensible;
    if(extensible && !unique) {
        OUT("/* another object of the extensible set may have these values */\n");
        OUT("result.value_cmp = asn_any_permitted_value;\n");
        return;
    }
    /* a value set column has no cells to tell a row without one at run time */
    if(column_is_value_set(ioct, for_column))
        for(row = 0; row < ioct->rows; row++)
            empty += value_cell_is_empty(&ioct->row[row]->column[for_column]);

    OUT("{\n");
    INDENT(+1);
    OUT("int selected = 0%s;\n", extensible ? ", found = 0" : "");
    for(row = 0; ioct->extensible && row < ioct->rows; row++)
        open |= ioct->row[row]->open_row;
    if(open) {
        OUT("/* 1: of an extensible linked set (X.681 12.5, 12.9) */\n");
        OUT("static const unsigned char open_row[] = {");
        for(row = 0; row < ioct->rows; row++)
            OUT("%s%d", row ? ", " : " ", ioct->row[row]->open_row);
        OUT(" };\n");
    }
    for(kn = 0; open && !extensible && kn < nkeys; kn++) {
        int linked = 0, all = 1;
        for(row = 0; row < ioct->rows; row++) {
            if(!ioct->row[row]->open_row) continue;
            if(ioct->row[row]->column[keys[kn].column].linked_open)
                linked = 1;
            else
                all = 0;
        }
        if(!linked || all) continue;
        OUT("/* 1: the referenced value is of the linked set */\n");
        OUT("static const unsigned char linked%zu[] = {", kn + 1);
        for(row = 0; row < ioct->rows; row++)
            OUT("%s%d", row ? ", " : " ",
                ioct->row[row]->column[keys[kn].column].linked_open);
        OUT(" };\n");
    }
    if(empty) {
        OUT("/* 1: the row has no value set */\n");
        OUT("static const unsigned char no_set[] = {");
        for(row = 0; row < ioct->rows; row++)
            OUT("%s%d", row ? ", " : " ",
                value_cell_is_empty(&ioct->row[row]->column[for_column]));
        OUT(" };\n");
    }
    OUT("for(row=0; row < itable->rows_count; row++) {\n");
    INDENT(+1);
    OUT("if(%s_key1(parent_sptr, row).presence_index", name);
    for(kn = 1; kn < nkeys; kn++) {
        OUT("\n");
        OUT("   && %s_key%zu(parent_sptr, row).presence_index", name, kn + 1);
    }
    OUT(")\n");
    if(empty)
        OUT("    selected |= !no_set[row];\n");
    else
        OUT("    selected = 1;\n");
    if(open && !extensible) {
        /* see emit_selector_verdict(): another object of a linked set may
         * have any value of the referenced fields which are in it */
        OUT("if(open_row[row]");
        for(kn = 0; kn < nkeys; kn++) {
            int linked = 0, all = 1;
            for(row = 0; row < ioct->rows; row++) {
                if(!ioct->row[row]->open_row) continue;
                if(ioct->row[row]->column[keys[kn].column].linked_open)
                    linked = 1;
                else
                    all = 0;
            }
            if(all) continue;
            OUT("\n");
            if(linked)
                OUT("   && (linked%zu[row] || %s_key%zu(parent_sptr, row).presence_index)",
                    kn + 1, name, kn + 1);
            else
                OUT("   && %s_key%zu(parent_sptr, row).presence_index", name,
                    kn + 1);
        }
        OUT(") {\n");
        OUT("    selected = 1;\n");
        OUT("    result.value_cmp = asn_any_permitted_value;\n");
        OUT("}\n");
    }
    if(extensible) {
        for(kn = 0; kn < nkeys; kn++) {
            if(!column_is_key(ioct, keys[kn].column)) continue;
            OUT("if(%s%s_key%zu(parent_sptr, row).presence_index)\n",
                open ? "!open_row[row] && " : "", name, kn + 1);
            OUT("    found = 1;\n");
        }
    }
    INDENT(-1);
    OUT("}\n");
    OUT("/* no selected object permits a value */\n");
    OUT("if(%s!selected)\n", extensible ? "found && " : "");
    OUT("    result.value_cmp = asn_no_permitted_value;\n");
    INDENT(-1);
    OUT("}\n");
}

/*
 * Whether some object of the table has no setting for the field of the column
 * (its cell is empty, X.681 13.1: an OPTIONAL field left out, one with a
 * DEFAULT is not empty, 9.5, 9.6) and every other object's value is known.
 */
static int
column_has_empty_cells(const asn1p_ioc_table_t *ioct, size_t column) {
    size_t r;
    int empty = 0;
    for(r = 0; r < ioct->rows; r++) {
        const struct asn1p_ioc_cell_s *c = &ioct->row[r]->column[column];
        if(c->value) continue;
        if(c->given || c->setting
           || (c->field->marker.flags & EM_DEFAULT) == EM_DEFAULT
           || (c->field->marker.flags & EM_OPTIONAL) != EM_OPTIONAL)
            return 0;
        empty = 1;
    }
    return empty;
}

/*
 * In a type selector, after the search: when rows are selected and all of
 * them are empty in the column, there is no permissible value (X.682 10.6
 * NOTE, 10.20).
 */
static void
emit_selector_empty_rows(arg_t *arg, const char *cmp) {
    OUT("if(!result.presence_index) {\n");
    INDENT(+1);
    OUT("/* a selected row without the field permits no value */\n");
    OUT("for(row=0; row < itable->rows_count; row++) {\n");
    OUT("    const asn_ioc_cell_t *constraining_cell = &itable->rows[row * itable->columns_count + constraining_column];\n");
    OUT("    const asn_ioc_cell_t *type_cell = &itable->rows[row * itable->columns_count + for_column];\n");
    OUT("    if(type_cell->cell_kind == aioc__undefined && constraining_cell->value_sptr\n");
    OUT("       && %s(constraining_cell->type_descriptor, constraining_value, constraining_cell->value_sptr) == 0)\n", cmp);
    OUT("        result.value_cmp = asn_no_permitted_value;\n");
    OUT("}\n");
    INDENT(-1);
    OUT("}\n");
}

/*
 * Whether the column is of a fixed-type value set field: its cells hold no
 * value, the values are in the text of the settings.
 */
static int
column_is_value_set(const asn1p_ioc_table_t *ioct, ssize_t column) {
    return column >= 0 && ioct->rows
           && ioct->row[0]->column[column].field->expr_type
                  == A1TC_CLASSFIELD_FTVSFS;
}

static int
vset_bound(const asn1cnst_edge_t *e, intmax_t *v, int *flags, int flag) {
    *v = 0;
    if(e->type == ARE_MIN || e->type == ARE_MAX
       /* no bound beyond what a selector compares (flag 1: the lower) */
       || (flag == 1 && e->value < INTMAX_MIN)
       || (flag == 2 && e->value > INTMAX_MAX)) {
        *flags |= flag;
        return 0;
    }
    if(e->value < INTMAX_MIN || e->value > INTMAX_MAX) return -1;
    *v = (intmax_t)e->value;
    return 0;
}

/* Whether v is within a long of 32 bits (asn_int_t on Windows) */
static int
fits_32(intmax_t v) {
    return v >= -2147483647 - 1 && v <= 2147483647;
}

/* A value of the range: a bound, one of 32 bits where there is one */
static intmax_t
vset_sample(const struct vset_range *r) {
    intmax_t v = r->flags & 1 ? r->hi : r->lo;
    if(!fits_32(v) && !(r->flags & 3) && fits_32(r->hi)) v = r->hi;
    return v;
}

/*
 * The values for random filling: vset_sample() of each range first (the type
 * selector takes the value of a row from the range's own place), then the
 * bounds of each range and some values between them.
 */
#define VSET_SAMPLES 5
static intmax_t *
vset_samples(const struct vset *vs, size_t *count) {
    intmax_t *v = malloc((vs->ranges * VSET_SAMPLES + 1) * sizeof(*v));
    size_t n = 0, j;

    assert(v);
    for(j = 0; j < vs->ranges; j++)
        v[n++] = vset_sample(&vs->range[j]);
    for(j = 0; j < vs->ranges; j++) {
        const struct vset_range *r = &vs->range[j];
        intmax_t lo = r->lo, hi = r->hi, more[VSET_SAMPLES];
        size_t first = n, i, k;

        /* (beside an open end: up to 100 from the other one) */
        if(r->flags & 1)
            lo = fits_32(hi) && fits_32(hi - 100) ? hi - 100 : hi;
        if(r->flags & 2)
            hi = fits_32(lo) && fits_32(lo + 100) ? lo + 100 : lo;
        /* (only values which a long of 32 bits holds) */
        if((r->flags & 3) == 3 || !fits_32(lo) || !fits_32(hi) || lo > hi)
            continue;
        more[0] = lo;
        more[1] = hi;
        more[2] = lo + (hi - lo) / 2;
        more[3] = lo < hi ? lo + 1 : lo;
        more[4] = lo < hi ? hi - 1 : hi;
        for(i = 0; i < VSET_SAMPLES; i++) {
            for(k = first; k < n && v[k] != more[i]; k++)
                ;
            if(k == n && more[i] != v[j]) v[n++] = more[i];
        }
    }
    *count = n;
    return v;
}

static int
vset_add_row(struct vset *vs, size_t row, const asn1cnst_range_t *r) {
    struct vset_range *n;
    struct vset_range one = {0, 0, 0, 0};
    one.row = row;
    if(vset_bound(&r->left, &one.lo, &one.flags, 1)
       || vset_bound(&r->right, &one.hi, &one.flags, 2))
        return -1;
    n = realloc(vs->range, (vs->ranges + 1) * sizeof(*n));
    if(!n) return -1;
    vs->range = n;
    vs->range[vs->ranges++] = one;
    return 0;
}

static int
vset_collect(arg_t *arg, const asn1c_ioc_table_and_objset_t *ioc,
             size_t column, const asn1p_expr_t *expr, struct vset *vs,
             int key) {
    const asn1p_ioc_table_t *it = ioc->ioct;
    asn1p_expr_t *type = TQ_FIRST(&it->row[0]->column[column].field->members);
    asn1p_expr_t *term = type ? WITH_MODULE_NAMESPACE(type->module, ns,
        asn1f_find_terminal_type_ex(arg->asn, ns, type)) : NULL;
    /* key -2: a check of each row's constraint, INTEGER too */
    int integer = key != -2 && term && term->expr_type == ASN_BASIC_INTEGER;
    size_t r;

    memset(vs, 0, sizeof(*vs));
    vs->any = calloc(it->rows, 1);
    vs->node = calloc(it->rows, sizeof(*vs->node));
    if(!vs->any || !vs->node) return -1;
    vs->other = !integer;
    for(r = 0; r < it->rows; r++) {
        int any = 0;
        asn1p_constraint_t *node;
        asn1cnst_range_t *range;
        /* the check of a key has no descriptor for a constructed one */
        if(!integer && key > 0
           && (!term || (term->expr_type & ASN_CONSTR_MASK))) {
            vs->any[r] = 1;
            continue;
        }
        node = asn1f_row_value_set(arg->asn, ioc->objset,
                                   &it->row[r]->column[column], &any);
        if(!node) {
            vs->any[r] = any;
            continue;
        }
        if(!integer) {
            vs->node[r] = node;
            continue;
        }
        range = asn1constraint_compute_constraint_range(
            expr->Identifier, ASN_BASIC_INTEGER, node, ACT_EL_RANGE, 0, 0, 0);
        if(!range || range->incompatible || range->extensible) {
            vs->any[r] = 1;
        } else if(!range->empty_constraint) {
            size_t before = vs->ranges;
            int bad = 0, i;
            if(!range->el_count) bad = vset_add_row(vs, r, range);
            for(i = 0; i < range->el_count && !bad; i++)
                bad = vset_add_row(vs, r, range->elements[i]);
            if(bad) {
                vs->ranges = before;
                vs->any[r] = 1;
            }
        }
        if(range) asn1constraint_range_free(range);
        asn1p_constraint_free(node);
    }
    for(r = 0; r < it->rows && key >= 0; r++) {
        if(vs->any[r] == 1) {
            WARNING("%s at line %d: the values of %s in an object of %s "
                    "cannot be tabled: %s (X.682 %s is not checked)",
                    expr->Identifier, expr->_lineno,
                    it->row[r]->column[column].field->Identifier,
                    ioc->objset->Identifier,
                    key ? "that object is selected by any value"
                        : "any value of the field passes for that object",
                    key ? "10.19 b" : "10.20");
            break;
        }
    }
    return 0;
}

/*
 * One sample value laid out as the member holds it: asn_int_t, or for a wide
 * one an INTEGER_t with the DER contents octets.
 */
static void
emit_value_sample(arg_t *arg, const char *name, size_t j, intmax_t v,
                  int wide) {
    if(wide && !fits_32(v)) {
        uint64_t u = (uint64_t)v;
        int skip = 0, k;
        GEN_INCLUDE_STD("INTEGER");
        /* (DER has no needless leading octet) */
        while(skip < 7
              && ((((u >> (56 - 8 * skip)) & 0xff) == 0
                   && !((u >> (55 - 8 * skip)) & 1))
                  || (((u >> (56 - 8 * skip)) & 0xff) == 0xff
                      && ((u >> (55 - 8 * skip)) & 1))))
            skip++;
        OUT("static uint8_t %s_%zub[] = {", name, j);
        for(k = 56; k >= 0; k -= 8)
            OUT("%s%u", k < 56 ? ", " : " ", (unsigned)((u >> k) & 0xff));
        OUT(" };\n");
        OUT("static const INTEGER_t %s_%zu = { %s_%zub + %d, %d };\n",
            name, j, name, j, skip, 8 - skip);
    } else if(wide) {
        uint32_t u = (uint32_t)v;
        GEN_INCLUDE_STD("INTEGER");
        OUT("static uint8_t %s_%zub[] = { %u, %u, %u, %u };\n", name, j,
            (u >> 24) & 0xff, (u >> 16) & 0xff, (u >> 8) & 0xff, u & 0xff);
        /* (DER has no needless leading octet) */
        {
            int skip = 0;
            while(skip < 3
                  && ((((u >> (24 - 8 * skip)) & 0xff) == 0
                       && !((u >> (23 - 8 * skip)) & 1))
                      || (((u >> (24 - 8 * skip)) & 0xff) == 0xff
                          && ((u >> (23 - 8 * skip)) & 1))))
                skip++;
            OUT("static const INTEGER_t %s_%zu = { %s_%zub + %d, %d };\n",
                name, j, name, j, skip, 4 - skip);
        }
    } else {
        GEN_INCLUDE_STD("NativeInteger");
        OUT("static const asn_int_t %s_%zu = %s;\n", name, j,
            asn1p_c_literal(v));
    }
}

/* The object set table of the sample values, one column */
static void
emit_value_sample_set(arg_t *arg, const char *name, const intmax_t *values,
                      size_t n, int wide) {
    size_t j;
    GEN_INCLUDE_STD("asn_ioc");
    for(j = 0; j < n; j++)
        emit_value_sample(arg, name, j, values[j], wide);
    OUT("static const asn_ioc_cell_t %s_cells[] = {\n", name);
    for(j = 0; j < n; j++)
        OUT("\t{ \"&v\", aioc__value, &asn_DEF_%s, &%s_%zu, { 0, 0 } },\n",
            wide ? "INTEGER" : "NativeInteger", name, j);
    if(!n) OUT("\t{ \"&v\", aioc__undefined, 0, 0, { 0, 0 } }\n");
    OUT("};\n");
    OUT("static const asn_ioc_set_t %s_set[] = {\n", name);
    OUT("\t{ %zu, 1, %s_cells }\n", n, name);
    OUT("};\n");
}

/*
 * The tables of the values of each row, the comparison of a member with those
 * of the rows which have the referenced value of the first one found (X.682
 * 10.6 c, 10.20), and one value of each range for random filling.
 */
static void
emit_value_set_ranges(arg_t *arg, const char *name, size_t rows, const struct vset *vs) {
    size_t j;

    OUT("static const unsigned char %s_any[] = {", name);
    for(j = 0; j < rows; j++)
        OUT("%s%d", j ? ", " : " ", vs->any[j]);
    OUT(" };\n");
    if(vs->other) return;
    /* the bounds of each range */
    int big = 0;
    for(j = 0; j < vs->ranges; j++)
        big |= !fits_32(vs->range[j].lo) || !fits_32(vs->range[j].hi);
    OUT("static const %s %s_v[][2] = {\n", big ? "intmax_t" : "asn_int_t",
        name);
    for(j = 0; j < vs->ranges; j++) {
        const struct vset_range *r = &vs->range[j];
        OUT("\t{ %s, ", asn1p_c_literal(r->lo));
        OUT("%s },\n", asn1p_c_literal(r->hi));
    }
    if(!vs->ranges) OUT("\t{ 0, 0 }\n");
    OUT("};\n");
    OUT("static const struct { size_t row; unsigned open; } %s_r[] = {\n", name);
    for(j = 0; j < vs->ranges; j++)
        OUT("\t{ %zu, %d },\n", vs->range[j].row, vs->range[j].flags);
    if(!vs->ranges) OUT("\t{ (size_t)-1, 0 }\n");
    OUT("};\n");
}

/* One value of each range, for random filling */
static void
emit_value_range_samples(arg_t *arg, const char *name, const struct vset *vs,
                         int wide) {
    {
        size_t count;
        intmax_t *one = vset_samples(vs, &count);
        emit_value_sample_set(arg, name, one, count, wide);
        free(one);
    }
    OUT("\n");
}

/* Reads the integer which a points to into value; else does `failed` */
static const char *
integer_read(arg_t *arg, const asn1p_expr_t *memb, const char *a,
             const char *failed, char *buf, size_t size) {
    switch(asn1c_type_fits_long(arg, (asn1p_expr_t *)(uintptr_t)memb)) {
    case FL_NOTFIT:
        GEN_INCLUDE_STD("INTEGER");
        snprintf(buf, size, "if(asn_INTEGER2imax((const INTEGER_t *)%s, "
                 "&value)) %s;", a, failed);
        break;
    case FL_FITS_UNSIGN:
        snprintf(buf, size, "value = *(const asn_uint_t *)%s > "
                 "(asn_uint_t)INTMAX_MAX ? INTMAX_MAX : "
                 "(intmax_t)*(const asn_uint_t *)%s;", a, a);
        break;
    default:
        snprintf(buf, size, "value = *(const asn_int_t *)%s;", a);
        break;
    }
    return buf;
}

/*
 * The function which tells whether a value is in the value set of a row:
 * 2 when it is, 1 when the set cannot be told or is extensible, else 0.
 */
static void
emit_value_set_has(arg_t *arg, const char *name, size_t ranges) {
    OUT("static unsigned\n");
    OUT("%s_has(size_t row, intmax_t value) {\n", name);
    INDENT(+1);
    if(ranges) {
        OUT("size_t j;\n");
        OUT("for(j=0; j < %zu; j++) {\n", ranges);
        OUT("    if(%s_r[j].row == row\n", name);
        OUT("       && ((%s_r[j].open & 1) || value >= %s_v[j][0])\n", name, name);
        OUT("       && ((%s_r[j].open & 2) || value <= %s_v[j][1]))\n", name, name);
        OUT("        return 2;\n");
        OUT("}\n");
    } else {
        OUT("(void)value;\n");
        OUT("(void)%s_r;\n", name);
        OUT("(void)%s_v;\n", name);
    }
    OUT("return %s_any[row] != 0;\n", name);
    INDENT(-1);
    OUT("}\n");
    OUT("\n");
}

static void
emit_value_set_tables(arg_t *arg, const char *name,
                      const asn1c_ioc_table_and_objset_t *ioc,
                      const struct vset *vs, const char *tsfx,
                      ssize_t constraining_column, const char *key_cmp,
                      const char *read, int wide) {
    emit_value_set_ranges(arg, name, ioc->ioct->rows, vs);
    emit_value_range_samples(arg, name, vs, wide);

    OUT("static int\n");
    OUT("%s_cmp(const asn_TYPE_descriptor_t *td, const void *a, const void *b) {\n", name);
    INDENT(+1);
    OUT("const asn_ioc_set_t *itable = asn_IOS_%s_%d%s;\n",
        MKID(ioc->objset), ioc->objset->_type_unique_index, tsfx);
    OUT("size_t i = 0;\n");
    OUT("const asn_ioc_cell_t *first;\n");
    OUT("size_t j;\n");
    OUT("intmax_t value;\n");
    OUT("\n");
    OUT("while(i + 1 < %zu && %s_cells[i].value_sptr != b) i++;\n",
        vs->ranges, name);
    OUT("first = &itable->rows[%s_r[i].row * itable->columns_count + %zd];\n",
        name, constraining_column);
    OUT("(void)td;\n");
    OUT("%s\n", read);
    OUT("for(j=0; j < %zu; j++) {\n", vs->ranges);
    OUT("    const asn_ioc_cell_t *constraining_cell = &itable->rows[%s_r[j].row * itable->columns_count + %zd];\n",
        name, constraining_column);
    if(column_lacks_values(ioc->ioct, constraining_column))
        OUT("    if(!constraining_cell->value_sptr) continue;\n");
    OUT("    if(%s(constraining_cell->type_descriptor, first->value_sptr, constraining_cell->value_sptr) == 0\n", key_cmp);
    OUT("       && ((%s_r[j].open & 1) || value >= %s_v[j][0])\n", name, name);
    OUT("       && ((%s_r[j].open & 2) || value <= %s_v[j][1]))\n", name, name);
    OUT("        return 0;\n");
    OUT("}\n");
    OUT("return 1;\n");
    INDENT(-1);
    OUT("}\n");
    OUT("\n");
}

/*
 * "CL.&val ({S}{@id})", an open type by the type field of the value field
 * (X.681 14.4): a row which gives the type and no value of the value field
 * (13.1) has no permitted value (X.682 10.6 NOTE).  With an id which is not
 * UNIQUE another row may give one: not checked then.
 */
static int
value_cell_is_empty(const struct asn1p_ioc_cell_s *c) {
    return !c->value && !c->setting && !c->given
        && (c->field->marker.flags & EM_DEFAULT) != EM_DEFAULT;
}

/* The arcs of "{ 1 2 3 }" or "{ iso(1) 2 }" as "1.2.3" */
static int
oid_arcs_text(const char *p, char *out, size_t size) {
    size_t len = 0, arcs = 0;
    unsigned long long head[2] = { 0, 0 };    /* the first two arcs */

    while(isspace((unsigned char)*p)) p++;
    if(*p++ != '{') return -1;
    for(;;) {
        const char *digits;
        while(isspace((unsigned char)*p)) p++;
        if(*p == '}') break;
        if(isalpha((unsigned char)*p)) {    /* name(number), or a name */
            const char *name = p;
            size_t name_len;
            while(isalnum((unsigned char)*p) || *p == '-') p++;
            name_len = (size_t)(p - name);
            while(isspace((unsigned char)*p)) p++;
            if(*p != '(') {    /* registered alone (X.680 32.7) */
                long r = arcs <= 2 ? asn1p_oid_registered_arc(arcs,
                             head[0], head[1], name, name_len) : -1;
                if(r < 0 || len + 24 > size) return -1;
                if(arcs < 2) head[arcs] = (unsigned long long)r;
                len += snprintf(out + len, size - len, "%s%ld",
                                arcs ? "." : "", r);
                arcs++;
                continue;
            }
            p++;
            while(isspace((unsigned char)*p)) p++;
            digits = p;
            while(isdigit((unsigned char)*p)) p++;
            if(p == digits) return -1;
            if(len + (p - digits) + 2 > size) return -1;
            len += snprintf(out + len, size - len, "%s%.*s", arcs ? "." : "",
                            (int)(p - digits), digits);
            if(arcs < 2) head[arcs] = strtoull(digits, NULL, 10);
            while(isspace((unsigned char)*p)) p++;
            if(*p++ != ')') return -1;
        } else {
            digits = p;
            while(isdigit((unsigned char)*p)) p++;
            if(p == digits) return -1;
            if(len + (p - digits) + 2 > size) return -1;
            len += snprintf(out + len, size - len, "%s%.*s", arcs ? "." : "",
                            (int)(p - digits), digits);
            if(arcs < 2) head[arcs] = strtoull(digits, NULL, 10);
        }
        arcs++;
    }
    return arcs ? 0 : -1;
}

/*
 * The XER contents of the value v of the type t, or -1 if it is not read
 * here (a value reference, a constructed value, ...).
 */
static int
value_as_xer(const asn1p_expr_t *t, const asn1p_value_t *v, char *out,
             size_t size) {
    const asn1p_expr_t *e;
    const char *name = NULL;

    if(v->type == ATV_REFERENCED && v->value.reference->comp_count == 1)
        name = v->value.reference->components[0].name;

    switch(t->expr_type) {
    case ASN_BASIC_INTEGER:
    case ASN_BASIC_ENUMERATED:
        if(t->expr_type == ASN_BASIC_INTEGER && v->type == ATV_INTEGER) {
            snprintf(out, size, "%s", asn1p_itoa(v->value.v_integer));
            return 0;
        }
        if(!name) return -1;
        TQ_FOR(e, &(t->members), next) {
            if(e->expr_type != A1TC_UNIVERVAL || !e->Identifier
               || strcmp(e->Identifier, name))
                continue;
            if(t->expr_type == ASN_BASIC_ENUMERATED) {
                snprintf(out, size, "<%s/>", name);
            } else {
                if(!e->value || e->value->type != ATV_INTEGER) return -1;
                snprintf(out, size, "%s", asn1p_itoa(e->value->value.v_integer));
            }
            return 0;
        }
        return -1;
    case ASN_BASIC_BOOLEAN:
        if(v->type != ATV_TRUE && v->type != ATV_FALSE) return -1;
        snprintf(out, size, v->type == ATV_TRUE ? "<true/>" : "<false/>");
        return 0;
    case ASN_BASIC_OBJECT_IDENTIFIER:
        if(v->type != ATV_UNPARSED) return -1;
        return oid_arcs_text((const char *)v->value.string.buf, out, size);
    case ASN_STRING_IA5String:
    case ASN_STRING_VisibleString:
    case ASN_STRING_ISO646String:
    case ASN_STRING_PrintableString:
    case ASN_STRING_NumericString:
    case ASN_STRING_UTF8String: {
        size_t i, len = 0;
        if(v->type != ATV_STRING) return -1;
        for(i = 0; i < (size_t)v->value.string.size; i++) {
            unsigned char c = v->value.string.buf[i];
            const char *esc = c == '&' ? "&amp;" : c == '<' ? "&lt;"
                            : c == '>' ? "&gt;" : NULL;
            if(c < 0x20 || c == 0x7f || len + 8 > size) return -1;
            if(esc) len += snprintf(out + len, size - len, "%s", esc);
            else out[len++] = c;
        }
        out[len] = '\0';
        return 0;
    }
    default:
        return -1;
    }
}

/*
 * The XER document of the value which the row gives, for the type it gives
 * in the column of the type field (X.682 10.6 b).  1: nothing to compare
 * (NULL), -1: the setting is not read.
 */
static int
row_value_xer(arg_t *arg, const struct asn1p_ioc_cell_s *type_cell,
              const struct asn1p_ioc_cell_s *value_cell, char *out,
              size_t size) {
    const char *setting = value_cell->setting;
    asn1p_expr_t *t, *val;
    asn1p_module_t *mod;
    asn1p_t *parsed;
    char *text;
    char body[1000];
    size_t len;
    int n, ret = -1;

    if(!setting || strchr(setting, '\1') || !type_cell->value) return -1;
    t = WITH_MODULE_NAMESPACE(type_cell->value->module, expr_ns,
        asn1f_find_terminal_type_ex(arg->asn, expr_ns, type_cell->value));
    if(!t) return -1;
    if(t->expr_type == ASN_BASIC_NULL) return 1;

    len = strlen(setting) + 64;
    text = malloc(len);
    assert(text);
    n = snprintf(text, len, "M DEFINITIONS ::=\nBEGIN\nv NULL ::= %s\nEND\n",
                 setting);
    parsed = asn1p_parse_buffer(text, n, arg->expr->module->source_file_name,
                                arg->expr->_lineno, A1P_NOFLAGS);
    free(text);
    if(!parsed) return -1;
    mod = TQ_FIRST(&(parsed->modules));
    val = mod ? TQ_FIRST(&(mod->members)) : NULL;
    if(val && val->value
       && !value_as_xer(t, val->value, body, sizeof(body))) {
        snprintf(out, size, "<d>%s</d>", body);
        ret = 0;
    }
    asn1p_delete(parsed);
    return ret;
}

static void
emit_selector_row_values(arg_t *arg, const asn1p_expr_t *expr,
                         asn1c_ioc_table_and_objset_t *opt_ioc,
                         size_t id_column, size_t type_column) {
    asn1p_ioc_table_t *ioct = opt_ioc->ioct;
    ssize_t column;
    size_t row, empty = 0, readable = 0;
    char **xer;

    if(!expr->value_field || !ioct->rows
       || !ioct->row[0]->column[id_column].field->unique)
        return;
    for(column = ioct->row[0]->columns - 1; column >= 0; column--) {
        if(!strcmp(ioct->row[0]->column[column].field->Identifier,
                   expr->value_field))
            break;
    }
    if(column < 0) return;

    xer = calloc(ioct->rows, sizeof(*xer));
    assert(xer);
    for(row = 0; row < ioct->rows; row++) {
        const struct asn1p_ioc_cell_s *c = &ioct->row[row]->column[column];
        const struct asn1p_ioc_cell_s *tc = &ioct->row[row]->column[type_column];
        char doc[1024];
        int ret;

        if(value_cell_is_empty(c)) {
            empty++;
            continue;
        }
        if(!tc->value) continue;
        ret = c->field->expr_type == A1TC_CLASSFIELD_VTVFS
            ? row_value_xer(arg, tc, c, doc, sizeof(doc)) : -1;
        if(!ret) {
            xer[row] = strdup(doc);
            assert(xer[row]);
            readable++;
        } else if(ret < 0) {
            WARNING("%s at line %d: the setting of %s in an object of %s is "
                    "not compared: any value of its type passes for that "
                    "object (X.682 10.6 b is not checked)",
                    expr->Identifier, expr->_lineno, expr->value_field,
                    opt_ioc->objset->Identifier);
        }
    }

    if(empty || readable) {
        OUT("if(result.presence_index && row < itable->rows_count) {\n");
        INDENT(+1);
        if(empty) {
            OUT("/* 1: the row has no value of %s */\n", expr->value_field);
            OUT("static const unsigned char no_value[] = {");
            for(row = 0; row < ioct->rows; row++)
                OUT("%s%d", row ? ", " : " ",
                    value_cell_is_empty(&ioct->row[row]->column[column]));
            OUT(" };\n");
        }
        if(readable) {
            OUT("/* the value of %s of the row, in XER */\n",
                expr->value_field);
            OUT("static const char *const row_value[] = {\n");
            for(row = 0; row < ioct->rows; row++) {
                const char *p = xer[row];
                if(!p) {
                    OUT("\t0,\n");
                    continue;
                }
                OUT("\t\"");
                for(; *p; p++) {
                    unsigned char u = (unsigned char)*p;
                    if(u == '"' || u == '\\' || u == '?' || u >= 0x7f)
                        OUT("\\%03o", u);
                    else
                        OUT("%c", u);
                }
                OUT("\",\n");
            }
            OUT("};\n");
        }
        if(empty)
            OUT("if(no_value[row]) result.value_cmp = asn_no_permitted_value;\n");
        if(readable) {
            OUT("if(row_value[row]) {\n");
            OUT("    result.value_sptr = row_value[row];\n");
            OUT("    result.value_cmp = asn_xer_value_differs;\n");
            OUT("}\n");
        }
        INDENT(-1);
        OUT("}\n");
    }
    for(row = 0; row < ioct->rows; row++) free(xer[row]);
    free(xer);
}

/* The search of the selector of a value set field, after its locals */
static void
emit_value_set_search(arg_t *arg, const char *name, const char *sel_cmp) {
    OUT("int matched = 0, any = 0;\n");
    OUT("\n");
    OUT("for(row=0; row < itable->rows_count; row++) {\n");
    OUT("    const asn_ioc_cell_t *constraining_cell = &itable->rows[row * itable->columns_count + constraining_column];\n");
    OUT("    size_t j;\n");
    OUT("    if(!constraining_cell->value_sptr\n");
    OUT("       || %s(constraining_cell->type_descriptor, constraining_value, constraining_cell->value_sptr) != 0)\n", sel_cmp);
    OUT("        continue;\n");
    OUT("    matched = 1;\n");
    OUT("    if(%s_any[row]) any = 1;\n", name);
    /* (the set has more values than ranges, for random filling) */
    OUT("    for(j=0; !result.value_sptr && j < sizeof(%s_r)/sizeof(%s_r[0]); j++)\n", name, name);
    OUT("        if(%s_r[j].row == row) result.value_sptr = %s_cells[j].value_sptr;\n", name, name);
    OUT("}\n");
    OUT("(void)for_column;\n");
    OUT("(void)presence_index;\n");
    OUT("if(matched) {\n");
    OUT("    result.type_descriptor = &asn_DEF_NativeInteger;\n");
    OUT("    result.presence_index = 1;\n");
    OUT("    if(any) {\n");
    OUT("        result.value_sptr = 0;\n");
    OUT("    } else if(result.value_sptr) {\n");
    OUT("        result.value_cmp = %s_cmp;\n", name);
    OUT("    } else {\n");
    OUT("        /* no object selected has the field (X.682 10.6 NOTE) */\n");
    OUT("        result.value_cmp = asn_no_permitted_value;\n");
    OUT("    }\n");
    OUT("}\n");
}

/* Whether a component relation in t refers to a component of this name */
static int
named_by_relation(const asn1p_expr_t *t, const char *name, int depth) {
    const asn1p_expr_t *m;
    if(depth > 32) return 0;
    TQ_FOR(m, &(t->members), next) {
        const asn1p_constraint_t *crc =
            asn1p_get_component_relation_constraint(m->combined_constraints);
        size_t k, nkeys = crc ? asn1c_relation_keys(crc) : 0;
        for(k = 0; k < nkeys; k++) {
            const char *at = asn1c_relation_at(crc, k) + 1;
            const char *dot;
            while(*at == '.') at++;
            dot = strrchr(at, '.');
            if(strcmp(dot ? dot + 1 : at, name) == 0) return 1;
        }
        if(named_by_relation(m, name, depth + 1)) return 1;
    }
    return 0;
}

/*
 * emit_value_set_row_samples() for sets which are not INTEGER: the values
 * written in the set of each row, as their XER documents.
 */
static int
emit_value_set_row_texts(arg_t *arg, const asn1p_expr_t *expr,
                         const char *name, int name_index, size_t rows,
                         const struct vset *vs) {
    char ***of = calloc(rows, sizeof(*of));
    size_t *n = calloc(rows, sizeof(*n));
    size_t r, b, blocks = 0;

    assert(of && n);
    for(r = 0; r < rows; r++) {
        if(vs->node[r])
            asn1c_single_value_literals(arg,
                (asn1p_expr_t *)(uintptr_t)expr, vs->node[r], &of[r], &n[r]);
        if(n[r] > blocks) blocks = n[r] < 4 ? n[r] : 4;
    }
    if(blocks) {
        GEN_INCLUDE_STD("asn_ioc");
        OUT("static const asn_ioc_cell_t asn_VS_%s_%d_cells[] = {\n",
            name, name_index);
        for(b = 0; b < blocks; b++)
            for(r = 0; r < rows; r++) {
                if(n[r])
                    OUT("\t{ \"&v\", aioc__xer_value, 0, %s, { 0, 0 } },\n",
                        of[r][b % n[r]]);
                else
                    OUT("\t{ \"&v\", aioc__undefined, 0, 0, { 0, 0 } },\n");
            }
        OUT("};\n");
        OUT("static const asn_ioc_set_t asn_VS_%s_%d_set[] = {\n",
            name, name_index);
        OUT("\t{ %zu, 1, asn_VS_%s_%d_cells }\n", blocks * rows, name,
            name_index);
        OUT("};\n");
        OUT("static const asn_ioc_key_t asn_IOK_%s_%d = { asn_VS_%s_%d_set, 0 };\n",
            name, name_index, name, name_index);
    }
    for(r = 0; r < rows; r++) {
        for(b = 0; b < n[r]; b++) free(of[r][b]);
        free(of[r]);
    }
    free(of);
    free(n);
    return blocks != 0;
}

/*
 * The key of a value set field which a component relation refers to: the
 * table of sample values is laid out as blocks of the object set's rows, each
 * with a value of the value set of its row, so that keys drawn of one row
 * (asn_random_fill_key_row()) select it, also in an extensible set.
 * Returns 0 when there is no value to draw.
 */
static int
emit_value_set_row_samples(arg_t *arg, const asn1p_expr_t *expr,
                           const char *name, int name_index,
                           const asn1c_ioc_table_and_objset_t *ioc,
                           size_t column) {
    int wide = asn1c_type_fits_long(arg, (asn1p_expr_t *)(uintptr_t)expr)
               == FL_NOTFIT;
    size_t rows = ioc->ioct->rows;
    size_t j, r, b, blocks = 0;
    const struct vset_range **of;    /* [block][row] */
    struct vset vs;
    char *set;

    if(vset_collect(arg, ioc, column, expr, &vs, -1)
       || (!vs.ranges && !vs.other)) {
        free(vs.range);
        free(vs.any);
        free(vs.node);
        return 0;
    }
    if(vs.other) {
        int r_ = emit_value_set_row_texts(arg, expr, name, name_index, rows,
                                          &vs);
        for(r = 0; r < rows; r++) asn1p_constraint_free(vs.node[r]);
        free(vs.node);
        free(vs.any);
        return r_;
    }
    free(vs.node);
    of = calloc(4 * rows, sizeof(*of));
    assert(of);
    for(r = 0; r < rows; r++) {
        size_t n = 0;
        for(j = 0; j < vs.ranges && n < 4; j++)
            if(vs.range[j].row == r && (vs.range[j].flags & 3) != 3)
                of[n++ * rows + r] = &vs.range[j];
        if(n > blocks) blocks = n;
        for(b = n; n && b < 4; b++) of[b * rows + r] = of[(b % n) * rows + r];
    }
    set = asn1c_strprintf("asn_VS_%s_%d", name, name_index);
    assert(set);
    GEN_INCLUDE_STD("asn_ioc");
    for(j = 0; j < blocks * rows; j++)
        if(of[j]) emit_value_sample(arg, set, j, vset_sample(of[j]), wide);
    OUT("static const asn_ioc_cell_t %s_cells[] = {\n", set);
    for(j = 0; j < blocks * rows; j++) {
        if(of[j])
            OUT("\t{ \"&v\", aioc__value, &asn_DEF_%s, &%s_%zu, { 0, 0 } },\n",
                wide ? "INTEGER" : "NativeInteger", set, j);
        else
            OUT("\t{ \"&v\", aioc__undefined, 0, 0, { 0, 0 } },\n");
    }
    if(!blocks) OUT("\t{ \"&v\", aioc__undefined, 0, 0, { 0, 0 } }\n");
    OUT("};\n");
    OUT("static const asn_ioc_set_t %s_set[] = {\n", set);
    OUT("\t{ %zu, 1, %s_cells }\n", blocks * rows, set);
    OUT("};\n");
    OUT("static const asn_ioc_key_t asn_IOK_%s_%d = { %s_set, 0 };\n",
        name, name_index, set);
    free(set);
    free(of);
    free(vs.range);
    free(vs.any);
    return 1;
}

/*
 * The key of a member of a value set field with no component relation: one
 * value of each range that its constraints leave, for random filling.
 */
static void
emit_value_set_samples(arg_t *arg, const asn1p_expr_t *expr,
                       const char *name, int name_index, int closed,
                       const asn1c_ioc_table_and_objset_t *ioc,
                       ssize_t drawn) {
    asn1p_expr_t *t = asn1f_find_terminal_type_ex(arg->asn, arg->ns,
        (asn1p_expr_t *)(uintptr_t)expr);
    /* the values of a REAL type are no range of integers, and no error */
    asn1cnst_range_t *range = asn1constraint_compute_constraint_range(
        expr->Identifier, ASN_BASIC_INTEGER, expr->combined_constraints,
        ACT_EL_RANGE, 0, 0,
        (t && t->expr_type == ASN_BASIC_REAL) ? CPR_quiet_real : 0);
    struct vset vs;
    size_t j;
    int i;

    /*
     * No value of another type than INTEGER is made up: of a closed set a
     * random one is refused (X.682 10.6 c), so none is given (a set with one
     * row which has nothing)
     */
    if(closed && t && t->expr_type != ASN_BASIC_INTEGER) {
        ssize_t column;
        char **list = NULL;
        size_t count = 0, r;

        if(range) asn1constraint_range_free(range);
        /* the values written in the sets of the rows; the copy of a
         * defined type has lost the name of the field */
        column = drawn >= 0 ? drawn
            : expr->reference && expr->reference->comp_count == 2
            ? find_column_index(arg, ioc,
                expr->reference->components[1].name) : -1;
        if(column >= 0
           && !vset_collect(arg, ioc, (size_t)column, expr, &vs, -1)) {
            for(r = 0; r < ioc->ioct->rows; r++) {
                if(!vs.node[r]) continue;
                emit_row_literals(arg, (asn1p_expr_t *)(uintptr_t)expr,
                    vs.node[r], &list, &count);
                asn1p_constraint_free(vs.node[r]);
            }
            free(vs.node);
            free(vs.range);
            free(vs.any);
        }
        if(count) {
            GEN_INCLUDE_STD("asn_ioc");
            OUT("static const asn_ioc_cell_t asn_VS_%s_%d_cells[] = {\n",
                name, name_index);
            for(r = 0; r < count; r++) {
                OUT("\t{ \"&v\", aioc__xer_value, 0, %s, { 0, 0 } },\n",
                    list[r]);
                free(list[r]);
            }
            free(list);
            OUT("};\n");
            OUT("static const asn_ioc_set_t asn_VS_%s_%d_set[] = {\n",
                name, name_index);
            OUT("\t{ %zu, 1, asn_VS_%s_%d_cells }\n", count, name,
                name_index);
            OUT("};\n");
            OUT("static const asn_ioc_key_t asn_IOK_%s_%d = { asn_VS_%s_%d_set, 0 };\n",
                name, name_index, name, name_index);
            return;
        }
        GEN_INCLUDE_STD("asn_ioc");
        OUT("static const asn_ioc_cell_t asn_VS_%s_%d_cells[] = {\n",
            name, name_index);
        OUT("\t{ \"&v\", aioc__undefined, 0, 0, { 0, 0 } }\n");
        OUT("};\n");
        OUT("static const asn_ioc_set_t asn_VS_%s_%d_set[] = {\n",
            name, name_index);
        OUT("\t{ 1, 1, asn_VS_%s_%d_cells }\n", name, name_index);
        OUT("};\n");
        OUT("static const asn_ioc_key_t asn_IOK_%s_%d = { asn_VS_%s_%d_set, 0 };\n",
            name, name_index, name, name_index);
        return;
    }
    memset(&vs, 0, sizeof(vs));
    /* Top ({S}), Top ::= CL.&Vals: its constraint has no value of the rows,
     * take the ranges of their sets */
    if(drawn >= 0 && t && t->expr_type == ASN_BASIC_INTEGER
       && written_value_field(arg, (asn1p_expr_t *)(uintptr_t)expr)) {
        if(!vset_collect(arg, ioc, (size_t)drawn, expr, &vs, -1)) {
            /* within the bounds of the type's own constraints */
            struct vset_range own = {0, 0, 0, 3};
            size_t n = 0;
            if(range && !range->incompatible && !range->empty_constraint) {
                own.flags = 0;
                if(vset_bound(&range->left, &own.lo, &own.flags, 1)
                   || vset_bound(&range->right, &own.hi, &own.flags, 2))
                    own.flags = 3;
            }
            for(j = 0; j < vs.ranges; j++) {
                struct vset_range v = vs.range[j];
                v.row = 0;
                if(!(own.flags & 1) && ((v.flags & 1) || v.lo < own.lo)) {
                    v.lo = own.lo;
                    v.flags &= ~1;
                }
                if(!(own.flags & 2) && ((v.flags & 2) || v.hi > own.hi)) {
                    v.hi = own.hi;
                    v.flags &= ~2;
                }
                if((v.flags & 3) || v.lo <= v.hi) vs.range[n++] = v;
            }
            vs.ranges = n;
            free(vs.node);
            free(vs.any);
        }
    } else if(range && !range->incompatible && !range->empty_constraint) {
        if(!range->el_count) (void)vset_add_row(&vs, 0, range);
        for(i = 0; i < range->el_count; i++)
            (void)vset_add_row(&vs, 0, range->elements[i]);
    }
    if(range) asn1constraint_range_free(range);
    /*
     * No sample of a range without a bound: a set without rows then, random
     * filling keeps its own value (a key without a set is an asn_table_key_t)
     */
    for(j = 0; j < vs.ranges; j++)
        if((vs.range[j].flags & 3) == 3) vs.ranges = 0;
    {
        char *set = asn1c_strprintf("asn_VS_%s_%d", name, name_index);
        size_t count;
        intmax_t *one = vset_samples(&vs, &count);
        assert(set);
        emit_value_sample_set(arg, set, one, count,
            asn1c_type_fits_long(arg, (asn1p_expr_t *)(uintptr_t)expr)
                == FL_NOTFIT);
        OUT("static const asn_ioc_key_t asn_IOK_%s_%d = { %s_set, 0 };\n",
            name, name_index, set);
        free(one);
        free(set);
    }
    free(vs.range);
}

/* Does "module" import from "target" under the name "name" (X.680 13.10)? */
static int
is_import_name(const asn1p_module_t *module, const char *name,
		const asn1p_module_t *target) {
	const asn1p_xports_t *xp;

	if(!module || !target->module_oid) return 0;
	TQ_FOR(xp, &(module->imports), xp_next) {
		if(xp->identifier.oid && !strcmp(name, xp->fromModuleName)
		   && !asn1p_oid_compare(xp->identifier.oid,
					target->module_oid))
			return 1;
	}
	return 0;
}

/*
 * A value field of the class itself, selected by fields of the class itself,
 * has the value of the selected object (X.682 10.19): that a linked object set
 * is extensible (X.681 12.5, 12.9) says nothing about it. While its selector
 * is emitted the table is then only as extensible as the written set. Returns
 * what own_fields_restore() takes back, or NULL.
 */
static unsigned char *
own_fields_only(const asn1c_ioc_table_and_objset_t *tao, size_t for_column,
                const struct selector_key *keys, size_t nkeys) {
    asn1p_ioc_table_t *ioct = tao->ioct;
    unsigned char *saved;
    size_t r, kn;
    if(!ioct->rows || !ioct->extensible
       || strchr(ioct->row[0]->column[for_column].field->Identifier, '.'))
        return NULL;
    for(kn = 0; kn < nkeys; kn++)
        if(strchr(ioct->row[0]->column[keys[kn].column].field->Identifier, '.'))
            return NULL;
    saved = malloc(ioct->rows);
    if(!saved) return NULL;
    for(r = 0; r < ioct->rows; r++) {
        saved[r] = ioct->row[r]->open_row;
        ioct->row[r]->open_row = 0;
    }
    ioct->extensible = written_set_extensible(tao);
    return saved;
}

static void
own_fields_restore(asn1p_ioc_table_t *ioct, unsigned char *saved) {
    size_t r;
    if(!saved) return;
    for(r = 0; r < ioct->rows; r++) ioct->row[r]->open_row = saved[r];
    ioct->extensible = 1;
    free(saved);
}

static int
emit_member_type_selector(arg_t *arg, asn1p_expr_t *expr, asn1c_ioc_table_and_objset_t *opt_ioc) {
	int save_target = arg->target->target;
    asn1p_expr_t *parent_expr = arg->expr;
    arg_t holder_arg;
    char *sel_id = NULL;

    const asn1p_constraint_t *crc =
        asn1p_get_component_relation_constraint(expr->combined_constraints);
    if(!crc || crc->el_count <= 1) {
        /* Not an Open Type, it seems. */
        OUT("0");
        return 0;
    }

    /*
     * The element of a SET OF or SEQUENCE OF: the id is a component of the
     * SEQUENCE that holds it (X.682 10.10 a, sof_open_check()), the
     * decoders hand that structure to the selector, which is named after the
     * SET OF.
     */
    name_set(&sel_id, MKID(expr));
    if(parent_expr->expr_type == ASN_CONSTR_SET_OF
       || parent_expr->expr_type == ASN_CONSTR_SEQUENCE_OF) {
        name_set(&sel_id, MKID(parent_expr));
        holder_arg = *arg;
        parent_expr = parent_expr->parent_expr;
        holder_arg.expr = parent_expr;
        arg = &holder_arg;
        if(!parent_expr) {
            FATAL("The open type element at line %d has no enclosing "
                  "SEQUENCE", expr->_lineno);
            return -1;
        }
    }

    if(further_selector) {
        char *n = asn1c_strprintf("%s_c%d", sel_id, further_selector);
        if(!n) return -1;
        free(sel_id);
        sel_id = n;
    }

    const asn1p_ref_t *objset_ref =
        asn1c_get_information_object_set_reference_from_constraint(arg, crc);

    if(!objset_ref) {
        FATAL("Constraint %s does not look like it referst to a set type %s",
              asn1p_constraint_string(crc),
              opt_ioc->objset->Identifier);
        return -1;
    }

    const char *objset_name;
    if(objset_ref->comp_count == 1) {
        objset_name = objset_ref->components[0].name;
    } else if(objset_ref->comp_count == 2) {
        if(strcmp(objset_ref->components[0].name,
                  opt_ioc->objset->module->ModuleName)
               != 0
           && !is_import_name(arg->expr->module,
                              objset_ref->components[0].name,
                              opt_ioc->objset->module)) {
            FATAL(
                "Composite reference %s (from %s) does not look like it refers "
                "to the same module as %s from an object set type %s",
                asn1p_ref_string(objset_ref), asn1p_constraint_string(crc),
                opt_ioc->objset->module->ModuleName,
                opt_ioc->objset->Identifier);
            return -1;
        }
        objset_name = objset_ref->components[1].name;
    } else {
        FATAL("Reference %s (from %s) does not look like an object set type %s",
              asn1p_ref_string(objset_ref), asn1p_constraint_string(crc),
              opt_ioc->objset->Identifier);
        return -1;
    }
    if(strcmp(objset_name, opt_ioc->objset->path_of
                               ? opt_ioc->objset->path_of->Identifier
                               : opt_ioc->objset->Identifier) != 0) {
        FATAL("Object Set references do not match: %s != %s", objset_name,
              opt_ioc->objset->Identifier);
        return -1;
    }

    size_t nkeys = asn1c_relation_keys(crc);
    if(!nkeys) {
        FATAL("Do not know how to handle the component relation constraint "
              "%s of %s at line %d", asn1p_constraint_string(crc),
              MKID(parent_expr), parent_expr->_lineno);
        OUT("0");
        return -1;
    }
    assert(opt_ioc != NULL);
    if(nkeys > SELECTOR_KEYS_MAX) {
        FATAL("The component relation constraint of %s at line %d names more "
              "than %d components", MKID(parent_expr), parent_expr->_lineno,
              SELECTOR_KEYS_MAX);
        return -1;
    }
    struct selector_key keys[SELECTOR_KEYS_MAX];
    for(size_t kn = 0; kn < nkeys; kn++) {
        if(selector_key(arg, expr, parent_expr, opt_ioc,
                        asn1c_relation_at(crc, kn), &keys[kn]))
            return -1;
    }
    /* the first one; the others are looked at only when there are several */
    asn1c_at_res_t at_res = keys[0].at_res;
    asn1p_expr_t *constraining_memb = keys[0].memb;
    asn1p_expr_t *sel_group = keys[0].group;
    asn1p_expr_t **sel_path = keys[0].path;
    size_t sel_path_len = keys[0].path_len;
    const char *cfield = keys[0].cfield;
    ssize_t constraining_column = keys[0].column;
    const char *tsfx = keys[0].tsfx;
    const char *sel_cmp = keys[0].cmp;
    int cm_is_time = keys[0].is_time;
    int ot_unknown = (arg->flags & A1C_OPEN_TYPE_UNKNOWN)
                     && opt_ioc->ioct->extensible && !further_selector;
    if(constraining_column < 0) {
        if(opt_ioc->ioct->rows == 0 && ot_unknown) {
            /* an empty extensible set, { ... }: every id is unknown */
            /* a second table of the members names the selector made */
            REDIR(real_table_emitting ? OT_IGNORE : OT_CODE);
            OUT("static asn_type_selector_result_t\n");
            OUT("select_%s_", c_name(arg).compound_name);
            OUT("%s_type(const asn_TYPE_descriptor_t *parent_type, const void *parent_sptr) {\n", sel_id);
            INDENT(+1);
            OUT("asn_type_selector_result_t result = {0, 0, 0, 0, 0, 0};\n");
            OUT("(void)parent_type;\n");
            OUT("(void)parent_sptr;\n");
            for(size_t kn = 0; kn < nkeys; kn++) {
              /* an id that is absent is not an unknown id (X.682 10.18) */
              struct selector_key *key = &keys[kn];
              char *sel_cont = NULL;
              const char *sel_pre = "";
              if(nkeys > 1) OUT("{\n");
              const char *sel_base = emit_selector_base(arg, &key->at_res,
                  key->group, &sel_cont);
              if(!sel_base) return -1;
              sel_base = emit_selector_path(arg, key->path, key->path_len,
                  sel_base, &sel_cont, &sel_pre,
                  key->at_res.target
                      && key->at_res.target->expr_type == ASN_CONSTR_CHOICE
                      && !key->group ? key->at_res.target : NULL);
              if(!sel_base) return -1;
              if((key->memb->marker.flags & EM_INDIRECT)
                 && !selector_member_is_default(key->memb)) {
                OUT("if(!*(const void *const *)((const char *)%s + offsetof(%s, %s%s)))\n",
                    sel_base, sel_cont, sel_pre, MKID_safe(key->memb));
                OUT("    { result.id_absent = 1; return result; }\n");
              }
              if(nkeys > 1) OUT("}\n");
            }
            OUT("/* the extensible set %s has no object: keep every value as received */\n",
                opt_ioc->objset->Identifier);
            OUT("result.type_descriptor = &asn_DEF_OPEN_TYPE_raw;\n");
            OUT("result.presence_index = 1;\t/* _PR_unknown */\n");
            OUT("return result;\n");
            INDENT(-1);
            OUT("}\n");
            OUT("\n");
            REDIR(save_target);
            OUT("select_%s_", c_name(arg).compound_name);
            OUT("%s_type", sel_id);
            return 0;
        } else if(opt_ioc->ioct->rows == 0) {
            OUT("0");
            return 0;
        } else {
            FATAL("Can not find referenced object class %s column %s\n",
                  asn1p_ref_string(objset_ref), cfield);
            return -1;
        }
    }

    /* the field of the open type, or of a value field, which the member may
     * name through a defined type (TopC ::= CL.&crit, `c TopC ({S}{@id})`) */
    const char *for_field = NULL;
    if(expr->meta_type == AMT_TYPEREF && expr->expr_type == A1TC_REFERENCE) {
        if(expr->reference->comp_count == 2
           && (expr->reference->components[1].lex_type == RLT_AmpUppercase
               || expr->reference->components[1].lex_type
                      == RLT_Amplowercase))
            for_field = expr->reference->components[1].name;
        else
            for_field = component_class_value_field(arg, expr);
    }
    if(!for_field) {
        FATAL(
            "Does not look like %s is a CLASS field reference (%s) denoting a type on line "
            "%d",
            MKID(expr),
            expr->reference
                ? asn1p_ref_string(expr->reference)
                : "<no reference>",
            expr->_lineno);
        return -1;
    }
    /* &name: a value field (the value of the row), &Name: not */
    int value_field = field_initial(for_field) >= 'a'
                      && field_initial(for_field) <= 'z';

    ssize_t for_column = -1;
    for(size_t cn = 0; cn < (opt_ioc->ioct->rows ? opt_ioc->ioct->row[0]->columns : 0);
        cn++) {
        if(strcmp(for_field,
                  opt_ioc->ioct->row[0]->column[cn].field->Identifier)
           == 0) {
            for_column = cn;
            break;
        }
    }
    for(size_t kn = 1; kn < nkeys; kn++) {
        if(keys[kn].column < 0) {
            if(opt_ioc->ioct->rows == 0) {
                OUT("0");
                return 0;
            }
            FATAL("Can not find referenced object class %s column %s\n",
                  asn1p_ref_string(objset_ref), keys[kn].cfield);
            return -1;
        }
    }
    if(for_column < 0) {
        FATAL("Can not find referenced object class column %s\n", for_field);
        return -1;
    }
    /* a value set field has the Type of its field (X.681 14.3) */
    if(column_is_value_set(opt_ioc->ioct, for_column)) value_field = 1;
    /* only an open type has an alternative for an unknown identifier */
    if(value_field) ot_unknown = 0;
    unsigned char *own_saved = NULL;
    if(value_field)
        own_saved = own_fields_only(opt_ioc, (size_t)for_column, keys, nkeys);
    char for_cmp_buf[300];
    const char *for_cmp = NULL;
    if(value_field && !column_is_value_set(opt_ioc->ioct, for_column)) {
        for_cmp = asn1c_ioc_strict_compare_fn(arg, opt_ioc->objset,
            opt_ioc->ioct, (size_t)for_column,
            asn1c_ioc_table_suffix(arg, opt_ioc->objset, for_column, expr),
            for_cmp_buf, sizeof(for_cmp_buf));
    }
    
    int hasDuplicatedVariable = 0;

    // First check that this is a type.
    // A CHOICE of type is a set of all alternatives type.
    // There is no duplicate.
    if (!value_field && !further_selector) {
      asn1p_ioc_table_t *iocTable = opt_ioc->ioct;
      
      for (int i = 0; i < (iocTable->rows - 1); i++) {
	asn1p_ioc_row_t* rowBase = iocTable->row[i];
	if (rowBase->column[for_column].value == NULL) {
	  continue;
	} else {
	  for (int j = i + 1; j < iocTable->rows; j++) {
	    asn1p_ioc_row_t* rowCheck = iocTable->row[j];

	    if (rowCheck->column[for_column].value == NULL) {
	      continue;
	    } else {
	      if (asn1c_open_type_same(arg->asn,
				      rowBase->column[for_column].value,
				      rowCheck->column[for_column].value)) {
		hasDuplicatedVariable = 1;
		break;
	      }
	    }
	  }
        }

	if (hasDuplicatedVariable != 0) {
	  // Exit from the external for loop.
	  break;
	}
      }
    }


    int several = !value_field
                  && rows_of_other_types(arg, opt_ioc, keys, nkeys,
                                         for_column);

    /* a further relation of a value set field, too: the rows it selects */
    if(nkeys > 1 || keys[0].is_set || several
       || column_is_other_set(arg, opt_ioc, for_column)
       || (value_field && own_value_unique(opt_ioc->ioct, for_column))
       || (further_selector
           && column_is_value_set(opt_ioc->ioct, for_column))
       /* the rows function gives <T>_PR_unknown after the listed type */
       || (ot_unknown
           && column_may_be_unlisted(opt_ioc->ioct, for_column, keys, nkeys,
                                     written_set_extensible(opt_ioc)))) {
        int ret = emit_selector_of_keys(arg, expr, opt_ioc, sel_id, keys,
                                        nkeys, for_column, for_field,
                                        value_field, for_cmp,
                                        hasDuplicatedVariable, ot_unknown,
                                        several);
        own_fields_restore(opt_ioc->ioct, own_saved);
        return ret;
    }

    if (hasDuplicatedVariable != 0) {
      /* a second table of the members names the selector made */
      REDIR(real_table_emitting ? OT_IGNORE : OT_CODE);
      emit_selector_default_decls(arg, constraining_memb);
      OUT("static asn_type_selector_result_t\n");
      OUT("select_%s_", c_name(arg).compound_name);
      OUT("%s_type(const asn_TYPE_descriptor_t *parent_type, const void *parent_sptr) {\n", sel_id);
      INDENT(+1);

      OUT("asn_type_selector_result_t result = {0, 0, 0, 0, 0, 0};\n");
      OUT("const asn_ioc_set_t *itable = asn_IOS_%s_%d%s;\n",
        MKID(opt_ioc->objset), opt_ioc->objset->_type_unique_index, tsfx);
      OUT("size_t constraining_column = %zu; /* %s */\n", constraining_column, cfield);
      OUT("size_t for_column = %zu; /* %s */\n", for_column, for_field);
      OUT("size_t row, presence_index = 0;\n");

      char *sel_cont = NULL;
      const char *sel_base = emit_selector_base(arg, &at_res, sel_group,
                                                &sel_cont);
      if(!sel_base) return -1;
      const char *sel_pre = "";
      sel_base = emit_selector_path(arg, sel_path, sel_path_len, sel_base,
                                    &sel_cont, &sel_pre,
                  at_res.target && at_res.target->expr_type == ASN_CONSTR_CHOICE
                      && !sel_group ? at_res.target : NULL);
      if(!sel_base) return -1;
      emit_selector_value(arg, constraining_memb, sel_base, sel_cont, sel_pre);

      emit_index_to_presence(arg, expr, opt_ioc, (size_t)for_column);

      OUT("for(row=0; row < itable->rows_count; row++) {\n");
      OUT("    const asn_ioc_cell_t *constraining_cell = &itable->rows[row * itable->columns_count + constraining_column];\n");
      OUT("    const asn_ioc_cell_t *type_cell = &itable->rows[row * itable->columns_count + for_column];\n");
      OUT("\n");
      emit_row_count(arg, "    ", 1);
      if(column_lacks_values(opt_ioc->ioct, constraining_column))
        OUT("    if(!constraining_cell->value_sptr) continue;\n");
      if(cm_is_time) {
        OUT("    if(constraining_cell->value_sptr\n");
        OUT("       && OCTET_STRING_compare(constraining_cell->type_descriptor, constraining_value, constraining_cell->value_sptr) == 0) {\n");
        OUT("        result.type_descriptor = type_cell->type_descriptor;\n");
        OUT("        result.presence_index = indexToPresence[presence_index];\n");
        OUT("        break;\n");
        OUT("    }\n");
        OUT("    if(!result.presence_index\n");
        OUT("       && %s(constraining_cell->type_descriptor, constraining_value, constraining_cell->value_sptr) == 0) {\n", sel_cmp);
        OUT("        result.type_descriptor = type_cell->type_descriptor;\n");
        OUT("        result.presence_index = indexToPresence[presence_index];\n");
        OUT("    }\n");
      } else {
        OUT("    if(%s(constraining_cell->type_descriptor, constraining_value, constraining_cell->value_sptr) == 0) {\n", sel_cmp);
        OUT("        result.type_descriptor = type_cell->type_descriptor;\n");
        OUT("        result.presence_index = indexToPresence[presence_index];\n");
        OUT("        break;\n");
        OUT("    }\n");
      }
      OUT("}\n");
      if(column_has_empty_cells(opt_ioc->ioct, for_column))
        emit_selector_empty_rows(arg, sel_cmp);
      emit_selector_row_values(arg, expr, opt_ioc, constraining_column,
        for_column);
      emit_selector_verdict(arg, opt_ioc->ioct, constraining_column, sel_cmp,
                            written_set_extensible(opt_ioc));
      if(ot_unknown)
        emit_selector_unknown_fallback(arg,
          open_type_alt_count(arg->asn, opt_ioc, (size_t)for_column),
          opt_ioc->objset->Identifier, sel_cmp, constraining_memb,
          column_lacks_values(opt_ioc->ioct, constraining_column),
          opt_ioc->ioct);

      OUT("\n");
      emit_selector_default_free(arg, constraining_memb);
      OUT("(void)parent_type;\n");
      OUT("return result;\n");
      INDENT(-1);
      OUT("}\n");
      OUT("\n");

      REDIR(save_target);
      OUT("select_%s_", c_name(arg).compound_name);
      OUT("%s_type", sel_id);
    } else {
      // Either it is not a variable, or there is no duplicate types.
      REDIR(real_table_emitting ? OT_IGNORE : OT_CODE);
      /*
       * A value field selected by a field which is not UNIQUE: several rows
       * may be selected (X.682 10.19), the member may hold the value of any
       * of them. The selector gives the first one, with a comparison which
       * looks at all of them.
       */
      char *rows_cmp = NULL;
      char *vs_name = NULL;
      if(value_field && column_is_value_set(opt_ioc->ioct, for_column)) {
        struct vset vs;
        const char *read;
        int wide = asn1c_type_fits_long(arg, expr) == FL_NOTFIT;
        if(vset_collect(arg, opt_ioc, (size_t)for_column, expr, &vs, 0))
          return -1;
        switch(asn1c_type_fits_long(arg, expr)) {
        case FL_NOTFIT:
          GEN_INCLUDE_STD("INTEGER");
          read = "if(asn_INTEGER2imax((const INTEGER_t *)a, &value)) return 1;";
          break;
        case FL_FITS_UNSIGN:
          read = "value = *(const asn_uint_t *)a > (asn_uint_t)INTMAX_MAX ? INTMAX_MAX : (intmax_t)*(const asn_uint_t *)a;";
          break;
        default:
          read = "value = *(const asn_int_t *)a;";
          break;
        }
        /* the selector names it */
        GEN_INCLUDE_STD("NativeInteger");
        vs_name = asn1c_strprintf("asn_VS_%s_%s", c_name(arg).compound_name,
            sel_id);
        if(!vs_name) return -1;
        emit_value_set_tables(arg, vs_name, opt_ioc, &vs, tsfx,
            constraining_column, sel_cmp, read, wide);
        value_set_member_of = expr;
        free(value_set_member_name);
        value_set_member_name = strdup(vs_name);
        free(vs.range);
        free(vs.any);
      }
      if(!vs_name && value_field && opt_ioc->ioct->rows
         && !opt_ioc->ioct->row[0]->column[constraining_column].field->unique) {
        rows_cmp = asn1c_strprintf("select_%s_%s_rows_cmp",
            c_name(arg).compound_name, sel_id);
        if(!rows_cmp) return -1;
        emit_selector_rows_cmp(arg, rows_cmp, opt_ioc, tsfx,
            constraining_column, for_column, sel_cmp, for_cmp);
      }
      emit_selector_default_decls(arg, constraining_memb);
      OUT("static asn_type_selector_result_t\n");
      OUT("select_%s_", c_name(arg).compound_name);
      OUT("%s_type(const asn_TYPE_descriptor_t *parent_type, const void *parent_sptr) {\n", sel_id);
      INDENT(+1);

      OUT("asn_type_selector_result_t result = {0, 0, 0, 0, 0, 0};\n");
      OUT("const asn_ioc_set_t *itable = asn_IOS_%s_%d%s;\n",
        MKID(opt_ioc->objset), opt_ioc->objset->_type_unique_index, tsfx);
      OUT("size_t constraining_column = %zu; /* %s */\n", constraining_column, cfield);
      OUT("size_t for_column = %zu; /* %s */\n", for_column, for_field);
      OUT("size_t row, presence_index = 0;\n");

      char *sel_cont = NULL;
      const char *sel_base = emit_selector_base(arg, &at_res, sel_group,
                                                &sel_cont);
      if(!sel_base) return -1;
      const char *sel_pre = "";
      sel_base = emit_selector_path(arg, sel_path, sel_path_len, sel_base,
                                    &sel_cont, &sel_pre,
                  at_res.target && at_res.target->expr_type == ASN_CONSTR_CHOICE
                      && !sel_group ? at_res.target : NULL);
      if(!sel_base) return -1;
      emit_selector_value(arg, constraining_memb, sel_base, sel_cont, sel_pre);
      OUT("\n");

      if(vs_name) {
        emit_value_set_search(arg, vs_name, sel_cmp);
        emit_selector_verdict(arg, opt_ioc->ioct, constraining_column,
            sel_cmp, written_set_extensible(opt_ioc));
      } else {
      OUT("for(row=0; row < itable->rows_count; row++) {\n");
      OUT("    const asn_ioc_cell_t *constraining_cell = &itable->rows[row * itable->columns_count + constraining_column];\n");
      OUT("    const asn_ioc_cell_t *type_cell = &itable->rows[row * itable->columns_count + for_column];\n");
      OUT("\n");
      emit_row_count(arg, "    ", 1);
      if(column_lacks_values(opt_ioc->ioct, constraining_column))
        OUT("    if(!constraining_cell->value_sptr) continue;\n");
      if(cm_is_time) {
        OUT("    if(constraining_cell->value_sptr\n");
        OUT("       && OCTET_STRING_compare(constraining_cell->type_descriptor, constraining_value, constraining_cell->value_sptr) == 0) {\n");
        OUT("        result.type_descriptor = type_cell->type_descriptor;\n");
        OUT("        result.presence_index = presence_index;\n");
        if(value_field) {
          OUT("        result.value_sptr = type_cell->value_sptr;\n");
          if(rows_cmp || for_cmp)
            OUT("        result.value_cmp = %s;\n",
                rows_cmp ? rows_cmp : for_cmp);
        }
        OUT("        break;\n");
        OUT("    }\n");
        OUT("    if(!result.presence_index\n");
        OUT("       && %s(constraining_cell->type_descriptor, constraining_value, constraining_cell->value_sptr) == 0) {\n", sel_cmp);
        OUT("        result.type_descriptor = type_cell->type_descriptor;\n");
        OUT("        result.presence_index = presence_index;\n");
        if(value_field) {
          OUT("        result.value_sptr = type_cell->value_sptr;\n");
          if(rows_cmp || for_cmp)
            OUT("        result.value_cmp = %s;\n",
                rows_cmp ? rows_cmp : for_cmp);
        }
        OUT("    }\n");
      } else {
        OUT("    if(%s(constraining_cell->type_descriptor, constraining_value, constraining_cell->value_sptr) == 0) {\n", sel_cmp);
        OUT("        result.type_descriptor = type_cell->type_descriptor;\n");
        OUT("        result.presence_index = presence_index;\n");
        if(value_field) {
          OUT("        result.value_sptr = type_cell->value_sptr;\n");
          if(rows_cmp || for_cmp)
            OUT("        result.value_cmp = %s;\n",
                rows_cmp ? rows_cmp : for_cmp);
        }
        OUT("        break;\n");
        OUT("    }\n");
      }
      OUT("}\n");
      if(column_has_empty_cells(opt_ioc->ioct, for_column))
        emit_selector_empty_rows(arg, sel_cmp);
      emit_selector_row_values(arg, expr, opt_ioc, constraining_column,
        for_column);
      emit_selector_verdict(arg, opt_ioc->ioct, constraining_column, sel_cmp,
                            written_set_extensible(opt_ioc));
      if(ot_unknown)
        emit_selector_unknown_fallback(arg,
          open_type_alt_count(arg->asn, opt_ioc, (size_t)for_column),
          opt_ioc->objset->Identifier, sel_cmp, constraining_memb,
          column_lacks_values(opt_ioc->ioct, constraining_column),
          opt_ioc->ioct);


      }
      free(vs_name);
      OUT("\n");
      emit_selector_default_free(arg, constraining_memb);
      OUT("(void)parent_type;\n");
      OUT("return result;\n");
      INDENT(-1);
      OUT("}\n");
      OUT("\n");
      free(rows_cmp);

      REDIR(save_target);
      OUT("select_%s_", c_name(arg).compound_name);
      OUT("%s_type", sel_id);
      if(further_selector) {
        free(further_selector_name);
        further_selector_name = asn1c_strprintf("select_%s_%s_type",
            c_name(arg).compound_name, sel_id);
        if(!further_selector_name) return -1;
      }
    }

    own_fields_restore(opt_ioc->ioct, own_saved);
    return 0;
}

/*
 * A simple table constraint on a value field (id C.&id ({S}), X.682 10.6 b)
 * restricts the member to the &id values of the objects of {S}. When the set
 * is not extensible the member gets a constraint function that also looks the
 * value up in the table. Returns the column of the field, or -1 when the
 * member needs no such check (a set that is extensible or empty, a type
 * field, a component relation constraint).
 */
/*
 * The value field that `expr` has as its type through the name of a defined
 * type (m Top ({S}), Top ::= CL.&id (0..5), X.680 17.3), or NULL.
 */
static const char *
named_value_field(arg_t *arg, asn1p_expr_t *expr) {
    asn1p_expr_t *e = expr;
    int depth;

    for(depth = 0; depth < 32; depth++) {
        const asn1p_ref_t *ref = e->reference;
        if(e->meta_type != AMT_TYPEREF || e->expr_type != A1TC_REFERENCE
           || !ref || !ref->comp_count || e->rhs_pspecs)
            return NULL;
        if(ref->components[ref->comp_count - 1].name[0] == '&') {
            if(!depth || ref->comp_count != 2
               || ref->components[1].lex_type != RLT_Amplowercase)
                return NULL;
            return ref->components[1].name;
        }
        e = WITH_MODULE_NAMESPACE(e->module, ns,
            asn1f_lookup_symbol_ex(arg->asn, ns, e, ref));
        if(!e) return NULL;
    }
    return NULL;
}

/*
 * named_value_field(), or that of a parameterized type on whose name a table
 * constraint is written (a P{{S1}} ({S2}), X.680 49.1: both sets apply).
 */
static const char *
written_value_field(arg_t *arg, asn1p_expr_t *expr) {
    if(expr->rhs_pspecs
       && asn1p_get_component_relation_constraint(expr->constraints))
        return component_class_value_field(arg, expr);
    return named_value_field(arg, expr);
}

static ssize_t
member_table_column(arg_t *arg, asn1p_expr_t *expr,
                    asn1c_ioc_table_and_objset_t *opt_ioc, int for_draw) {
    const asn1p_constraint_t *crc;

    if(!opt_ioc || !opt_ioc->ioct || opt_ioc->ioct->rows == 0
       || !expr->constraints)
        return -1;
    /* The check is not made of an extensible set (a value that is not in
     * it may be valid), but a value is drawn from its rows all the same */
    if(!for_draw && (opt_ioc->ioct->extensible
                     || (arg->flags & A1C_NO_CONSTRAINTS)))
        return -1;
    if(expr->meta_type != AMT_TYPEREF || expr->expr_type != A1TC_REFERENCE
       || !expr->reference)
        return -1;
    if(expr->reference->comp_count != 2
       || expr->reference->components[1].lex_type != RLT_Amplowercase) {
        /* a defined type over the field: the check of a table constraint
         * written on it (X.682 10.1, 10.6).  A value set field: the check
         * is in the member's constraint, see member_vset_column() */
        const char *field = written_value_field(arg, expr);
        ssize_t column;
        if(!field)
            return -1;
        crc = asn1p_get_component_relation_constraint(expr->constraints);
        if(!crc || crc->el_count != 1)
            return -1;
        column = find_column_index(arg, opt_ioc, field);
        if(!column_is_value_set(opt_ioc->ioct, column))
            /* (of an extensible set any value may be made: that of the
             * type's own constraint is left) */
            return for_draw && opt_ioc->ioct->extensible ? -1 : column;
        /* drawn from only when the value is checked */
        return for_draw ? member_vset_column(arg, expr, opt_ioc) : -1;
    }
    crc = asn1p_get_component_relation_constraint(expr->combined_constraints);
    if(!crc || crc->el_count != 1)
        return -1;
    {
        ssize_t column = find_column_index(arg, opt_ioc,
            expr->reference->components[1].name);
        /* a value set field: the check is in the member's constraint */
        return !for_draw && column_is_value_set(opt_ioc->ioct, column)
                   ? -1 : column;
    }
}

static ssize_t
member_key_column(arg_t *arg, asn1p_expr_t *expr,
                  asn1c_ioc_table_and_objset_t *opt_ioc) {
    return member_table_column(arg, expr, opt_ioc, 0);
}

/*
 * The column of the table that random filling draws the value of the
 * component from (see member_table_column()), or -1.
 */
static ssize_t
member_draw_column(arg_t *arg, asn1p_expr_t *expr,
                   asn1c_ioc_table_and_objset_t *opt_ioc) {
    ssize_t column = member_table_column(arg, expr, opt_ioc, 1);
    /* An extensible set permits other values than those of its objects:
     * a column where all are empty is not one to draw from */
    if(column >= 0 && opt_ioc->ioct->extensible) {
        size_t r;
        for(r = 0; r < opt_ioc->ioct->rows; r++)
            if(opt_ioc->ioct->row[r]->column[column].value
               || opt_ioc->ioct->row[r]->column[column].setting)
                return column;
        return -1;
    }
    return column;
}

/*
 * The column of the table that holds the values of a component typed by a
 * value field with a component relation constraint (n C.&n({S}{@id}), X.682
 * 10.19, 10.20), or -1. The value of such a component is the value of this
 * column in the row that the id selects: random filling finds that row's cell
 * (asn_type_selector_result_t.value_sptr) in the column.
 */
static ssize_t
member_rel_column(arg_t *arg, asn1p_expr_t *expr,
                  asn1c_ioc_table_and_objset_t *opt_ioc) {
    const asn1p_constraint_t *crc;
    const char *field;

    if(!opt_ioc || !opt_ioc->ioct || opt_ioc->ioct->rows == 0
       || !expr->combined_constraints)
        return -1;
    crc = asn1p_get_component_relation_constraint(expr->combined_constraints);
    if(!crc || crc->el_count <= 1)
        return -1;
    field = component_class_value_field(arg, expr);
    return field ? find_column_index(arg, opt_ioc, field) : -1;
}

/*
 * The object set table of the simple table constraint of the component `v`
 * of arg->expr (id C.&id ({S}), X.682 10.6 b), whatever the other components
 * say: an alternative of a CHOICE or the element of a SEQUENCE OF has no
 * sibling that names the set. Nothing is reported for a component without
 * such a constraint.
 */
static asn1c_ioc_table_and_objset_t
member_own_table(arg_t *arg, asn1p_expr_t *v) {
	asn1c_ioc_table_and_objset_t mtao = { 0, 0, 0 };
	if(!v || v->expr_type == A1TC_EXTENSIBLE || !v->constraints
	   || v->meta_type != AMT_TYPEREF || v->expr_type != A1TC_REFERENCE)
		return mtao;
	/* An open type (CL.&Type ({S})): its type is selected by the holder of
	 * a component relation; here, without one, it is an ANY */
	if(open_member_test(v))
		return mtao;
	return asn1c_get_ioc_table_for_member(arg, v);
}

/*
 * Put the table of member_own_table() into the file when the check of the
 * component needs it (member_key_column()): a set that is not extensible.
 */
static int
emit_member_own_table(arg_t *arg, asn1p_expr_t *v) {
	asn1c_ioc_table_and_objset_t mtao = member_own_table(arg, v);
	if(v && v->constraints && v->expr_type == A1TC_REFERENCE
	   && open_member_test(v) && asn1c_is_open_value(arg, v)) {
		asn1c_ioc_table_and_objset_t utao =
			asn1c_get_ioc_table_for_member(arg, v);
		if(utao.fatal_error) return -1;
		if(utao.objset) asn1c_ioc_record_unheld(arg, utao.objset);
	}
	if(mtao.ioct && (member_draw_column(arg, v, &mtao) >= 0
			 || member_key_column(arg, v, &mtao) >= 0))
	{
		/* not the table of a set which random filling does not draw
		 * from (draw_from_closed_set()) */
		asn1c_ioc_table_and_objset_t draw = mtao;
		ssize_t column = member_draw_column(arg, v, &mtao);
		if(column >= 0 && member_key_column(arg, v, &mtao) < 0)
			draw_from_closed_set(arg, v, &draw, &column);
		if(draw.objset == mtao.objset
		   && !column_is_value_set(mtao.ioct, column))
			return emit_ioc_table(arg, arg->expr, mtao);
	}
	return 0;
}

static const char *
member_name_again(arg_t *arg, asn1p_expr_t *expr) {
	if(expr->_anonymous_type && !strcmp(expr->Identifier, "Member"))
		return asn1c_type_name(arg, expr, TNF_SAFE);
	return MKID(expr);
}

/*
 * The type that the defined type `expr` is (Alias ::= Top, through other
 * defined types) whose descriptor checks a simple table constraint (see
 * table_check_expr), or NULL.
 */
static asn1p_expr_t *
table_check_holder(arg_t *arg, asn1p_expr_t *expr) {
	int depth;
	if(arg->flags & A1C_NO_CONSTRAINTS) return NULL;
	for(depth = 0; depth < 32; depth++) {
		asn1p_expr_t *parent;
		arg_t parg = *arg;
		asn1c_ioc_table_and_objset_t ttao;
		const asn1p_ref_t *ref = expr->reference;
		if(expr->expr_type != A1TC_REFERENCE || expr->meta_type != AMT_TYPEREF
		   || !ref || ref->comp_count < 1
		   || ref->components[ref->comp_count - 1].name[0] == '&')
			return NULL;
		parent = WITH_MODULE_NAMESPACE(
			expr->module, expr_ns,
			asn1f_lookup_symbol_ex(arg->asn, expr_ns, expr, ref));
		if(!parent || parent->meta_type != AMT_TYPEREF
		   || parent->expr_type != A1TC_REFERENCE || !parent->reference)
			return NULL;
		parg.expr = parent;
		ref = parent->reference;
		ttao = member_own_table(&parg, parent);
		if(ttao.ioct && (member_key_column(&parg, parent, &ttao) >= 0
				 || member_vset_column(&parg, parent, &ttao) >= 0))
			return parent;
		{
			asn1p_expr_t *sets[FURTHER_MAX];
			ssize_t cols[FURTHER_MAX];
			if(further_value_sets(&parg, parent, sets, cols))
				return parent;
		}
		if(ref->components[ref->comp_count - 1].name[0] == '&')
			return NULL;
		expr = parent;
	}
	return NULL;
}

/*
 * The defined type that is `expr` (Alias ::= Top, through other defined types)
 * whose descriptor tells random filling the column of an object set to draw
 * from (Top ::= CL.&id ({S}), see table_draw_expr), with its table and column.
 * The check of the table is no matter here: an extensible set and
 * -fno-constraints draw from the set too.
 */
static asn1p_expr_t *
table_draw_holder(arg_t *arg, asn1p_expr_t *expr,
                  asn1c_ioc_table_and_objset_t *tao, ssize_t *column) {
	int depth;
	for(depth = 0; depth < 32; depth++) {
		asn1p_expr_t *parent;
		arg_t parg = *arg;
		asn1c_ioc_table_and_objset_t ttao;
		const asn1p_ref_t *ref = expr->reference;
		if(expr->expr_type != A1TC_REFERENCE || expr->meta_type != AMT_TYPEREF
		   || !ref || ref->comp_count < 1
		   || ref->components[ref->comp_count - 1].name[0] == '&')
			return NULL;
		parent = WITH_MODULE_NAMESPACE(
			expr->module, expr_ns,
			asn1f_lookup_symbol_ex(arg->asn, expr_ns, expr, ref));
		if(!parent || parent->meta_type != AMT_TYPEREF
		   || parent->expr_type != A1TC_REFERENCE || !parent->reference)
			return NULL;
		parg.expr = parent;
		ref = parent->reference;
		if(ref->components[ref->comp_count - 1].name[0] == '&'
		   || named_value_field(&parg, parent)) {
			ssize_t col;
			ttao = member_own_table(&parg, parent);
			col = ttao.ioct ? member_draw_column(&parg, parent, &ttao) : -1;
			if(col >= 0) {
				*tao = ttao;
				*column = col;
				return parent;
			}
			if(ref->components[ref->comp_count - 1].name[0] == '&')
				return NULL;
		}
		expr = parent;
	}
	return NULL;
}

/*
 * A constraint function that first calls `base_fn` (the checks of the value
 * itself) and then looks the value up in the key column of the table of the
 * object set: a simple table constraint (X.682 10.3-10.6) restricts it to
 * the values of the column. A value is not refused while some object of the
 * set has no value in the column (it may have this one). The function is
 * memb_<name>_key_<member_index> for a component, else (-1) <name>_constraint
 * (external). The same code checks a component of a SEQUENCE, SET or CHOICE,
 * the element of a SEQUENCE OF or SET OF and a defined type.
 */
static void
emit_table_key_function(arg_t *arg, const char *name, const char *suffix,
                        int member_index, const char *base_fn,
                        asn1p_expr_t *objset, ssize_t key_column,
                        asn1p_expr_t *memb) {
	char *setid;
	char *nm;
	const char *tsfx =
		asn1c_ioc_table_suffix(arg, objset, key_column, memb);
	/* name may point into the buffer that MKID() reuses */
	nm = name_copy(name);
	name = nm;
	setid = name_copy(MKID(objset));
	if(member_index >= 0) {
		OUT("static int\n");
		OUT("memb_%s%s_%d(const asn_TYPE_descriptor_t *td, const void *sptr,\n",
			name, suffix, member_index);
	} else {
		/* -2: one of several of a type */
		OUT(member_index == -2 ? "static int\n" : "int\n");
		OUT("%s%s(const asn_TYPE_descriptor_t *td, const void *sptr,\n",
			name, suffix);
	}
	INDENT(+1);
	OUT("\t\tasn_app_constraint_failed_f *ctfailcb, void *app_key) {\n");
	OUT("const asn_ioc_set_t *itable = asn_IOS_%s_%d%s;\n", setid,
		objset->_type_unique_index, tsfx);
	OUT("size_t row;\n");
	OUT("int unknown_cell = 0;\n");
	OUT("\n");
	OUT("if(%s(td, sptr, ctfailcb, app_key))\n", base_fn);
	OUT("\treturn -1;\n");
	OUT("for(row=0; row < itable->rows_count; row++) {\n");
	OUT("    const asn_ioc_cell_t *cell = &itable->rows[row * itable->columns_count + %zd];\n", key_column);
	OUT("\n");
	if(column_has_empty_cells(objset->ioc_table, (size_t)key_column)) {
		/* X.682 10.6 b: the values of the rows; an empty cell has none */
		OUT("    if(cell->cell_kind == aioc__undefined)\n");
		OUT("        continue;\n");
	}
	OUT("    if((cell->cell_kind != aioc__value && cell->cell_kind != aioc__xer_value) || !cell->value_sptr) {\n");
	OUT("        unknown_cell = 1;\n");
	OUT("        continue;\n");
	OUT("    }\n");
	{
		char cb[300];
		const char *fn = asn1c_ioc_strict_compare_fn(arg, objset,
			objset->ioc_table, (size_t)key_column, tsfx, cb, sizeof(cb));
		OUT("    if(%s(%s, sptr, cell->value_sptr) == 0)\n",
			fn ? fn : "cell->type_descriptor->op->compare_struct",
			asn1c_ioc_column_composite(arg, objset->ioc_table,
				(size_t)key_column) ? "td" : "cell->type_descriptor");
	}
	OUT("        return 0;\n");
	OUT("}\n");
	OUT("if(unknown_cell)\n");
	OUT("\treturn 0;\t/* a value that is not known here */\n");
	OUT("ASN__CTFAIL(app_key, td, sptr,\n");
	OUT("\t\"%%s: table constraint failed, not a value of the object set %s (%%s:%%d)\",\n", objset->Identifier);
	OUT("\ttd->name, __FILE__, __LINE__);\n");
	OUT("return -1;\n");
	INDENT(-1);
	OUT("}\n");
	OUT("\n");
}

/*
 * Does the member have constraints that its tables and checking function
 * must carry? Those it is written with, or those of the class field that
 * is its type (e CL.&id, X.681 14.3: the notation denotes the field's type,
 * its constraint included), which the descriptor of the copy of the field's
 * type does not give to a member.
 */
static int
member_has_constraints(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_expr_t *fe;

	/* a table constraint only: the check of the value's type (a codec and
	 * octets, OPEN_TYPE_raw.c) is the check of the member */
	if(asn1c_is_open_value_type(arg, expr))
		return asn1c_has_contained(arg, expr);
	if(expr->constraints)
		return 1;
	if(expr->expr_type != A1TC_REFERENCE || !expr->reference
	   || !expr->combined_constraints
	   || expr->reference->components[expr->reference->comp_count - 1]
			.name[0] != '&')
		return 0;
	fe = WITH_MODULE_NAMESPACE(
		expr->module, expr_ns,
		asn1f_class_access_ex(arg->asn, expr->module, expr_ns, expr,
				      expr->rhs_pspecs, expr->reference));
	return fe && fe->constraints ? 1 : 0;
}

/* The further table constraints of the component, element or type */
static const asn1c_tables_t *
further_tables_of(const asn1p_expr_t *expr) {
	return asn1c_further_tables(expr == tables_clone ? tables_origin
							 : expr);
}

/* The class field which is the type of expr, maybe through defined types */
static const char *
table_field_name(arg_t *arg, asn1p_expr_t *expr) {
	const asn1p_ref_t *ref = expr->reference;
	if(expr->expr_type != A1TC_REFERENCE || !ref || !ref->comp_count)
		return NULL;
	if(ref->comp_count == 2 && ref->components[1].name[0] == '&')
		return ref->components[1].name;
	return component_class_value_field(arg, expr);
}

/* Whether the column is behind a link to an extensible object set */
static int
column_is_open(const asn1p_ioc_table_t *ioct, size_t column) {
	for(size_t r = 0; r < ioct->rows; r++)
		if(ioct->row[r]->column[column].linked_open) return 1;
	return 0;
}

/*
 * The object sets of the further simple table constraints of a value field,
 * each with its column: their checks are part of general_constraints.
 */
static size_t
further_value_sets(arg_t *arg, asn1p_expr_t *expr, asn1p_expr_t **sets,
		   ssize_t *cols) {
	const asn1c_tables_t *list = further_tables_of(expr);
	const char *field;
	size_t i, n = 0;

	if(!list || (arg->flags & A1C_NO_CONSTRAINTS)) return 0;
	/* (a copy of a type has lost the reference to the field) */
	field = table_field_name(arg, expr == tables_clone
		? (asn1p_expr_t *)(uintptr_t)tables_origin : expr);
	if(!field || field_initial(field) < 'a' || field_initial(field) > 'z')
		return 0;
	for(i = 0; i < list->count && n < FURTHER_MAX; i++) {
		asn1c_ioc_table_and_objset_t tao = { 0, 0, 0 };
		tao.objset = list->item[i].set;
		if(!tao.objset) continue;
		tao.objset = asn1c_path_set(arg, expr, tao.objset);
		if(!tao.objset) continue;
		tao.ioct = tao.objset->ioc_table;
		cols[n] = tao.ioct->rows
			? find_column_index(arg, &tao, field) : -1;
		/* (only the column of the component is read) */
		if(!tao.ioct->rows
		   || (cols[n] >= 0 && !asn1c_ioc_column_supported(arg,
						tao.ioct, cols[n]))) {
			static const asn1p_expr_t *warned;
			if(warned != expr)
				WARNING("%s at line %d: the object set %s also "
					"limits its values (X.682 10.21) and "
					"cannot be checked: a value outside it "
					"is not refused",
					expr->Identifier ? expr->Identifier
							 : "?",
					expr->_lineno, tao.objset->Identifier);
			warned = expr;
			continue;
		}
		if(cols[n] < 0 || column_is_open(tao.ioct, cols[n])) continue;
		sets[n++] = tao.objset;
	}
	return n;
}

/*
 * Whether one of the table constraints of the component is of the set: all of
 * them apply, those of its type too (X.680 49.1, X.682 10.15).
 */
static int
has_table_of(arg_t *arg, asn1p_expr_t *holder, asn1p_expr_t *memb,
	     const asn1p_expr_t *set) {
	const asn1c_tables_t *list = further_tables_of(memb);
	int has_set = 0;
	const asn1p_expr_t *first = member_table_objset(arg, memb, &has_set);
	size_t i;

	if(!has_set) return 0;
	if(!first || objsets_same(first, set)) return 1;
	for(i = 0; list && i < list->count; i++) {
		const asn1p_expr_t *s = list->item[i].set;
		if(s && objsets_same(s, set)) return 1;
	}
	/* those written on the component and on the types which it names */
	for(int depth = 0; memb && depth < 32; depth++) {
		const asn1p_ref_t *r = memb->reference;
		asn1p_expr_t *s;
		for(i = 0; (s = asn1c_written_table(arg, holder, memb, i)); i++)
			if(objsets_same(s, set)) return 1;
		if(memb->expr_type != A1TC_REFERENCE || !r || !r->comp_count
		   || r->components[r->comp_count - 1].name[0] == '&')
			break;
		memb = WITH_MODULE_NAMESPACE(memb->module, expr_ns,
			asn1f_lookup_symbol_ex(arg->asn, expr_ns, memb, r));
		holder = memb;
	}
	return 0;
}

/*
 * The object set of a further component relation constraint, NULL when the
 * relation cannot be checked: it is not one which the first could be
 * (X.682 10.10, 10.15).
 */
static asn1p_expr_t *
further_relation_set(arg_t *arg, asn1p_expr_t *expr,
		     const asn1p_constraint_t *crc, const char **why,
		     int *unique) {
	asn1p_expr_t *holder = expr->parent_expr, *set, *m = NULL, *g;
	const asn1p_ref_t *ref;
	const char *at, *name, *dot, *cfield;
	asn1c_ioc_table_and_objset_t tao = { 0, 0, 0 };
	asn1c_at_res_t res;
	char msg[600];
	if(holder && (holder->expr_type == ASN_CONSTR_SEQUENCE_OF
		      || holder->expr_type == ASN_CONSTR_SET_OF))
		holder = holder->parent_expr;
	if(!asn1c_relation_keys(crc) || !holder) return NULL;
	ref = asn1c_get_information_object_set_reference_from_constraint(arg,
									 crc);
	if(!ref) return NULL;
	set = WITH_MODULE_NAMESPACE(
		expr->module, expr_ns,
		asn1f_lookup_symbol_ex(arg->asn, expr_ns, holder, ref));
	/* the columns behind link fields (X.681 13.4) */
	set = asn1c_path_set(arg, holder, set);
	if(!set || !set->ioc_table || !set->ioc_table->rows)
		return NULL;
	for(size_t k = 0; (at = asn1c_relation_at(crc, k)); k++) {
	asn1p_expr_t *top = holder;
	if(asn1c_at_resolve(expr, at, &res, msg, sizeof(msg)) < 0) return NULL;
	if(res.target) top = res.target;
	name = at_name(at);
	m = find_component_named(top, name);
	TQ_FOR(g, &(top->members), next) {
		if(m) break;
		if(expr_is_ext_group(g)) m = find_component_named(g, name);
	}
	for(dot = strchr(name, '.'); m && dot; dot = strchr(dot + 1, '.')) {
		asn1p_expr_t *cont = asn1c_selector_container(arg, m);
		asn1p_expr_t *hop;
		m = cont ? find_component_or_group(cont, dot + 1, &hop) : NULL;
	}
	if(!m) return NULL;
	if(!has_table_of(arg, holder, m, set)) {
		int has_set = 0;
		const asn1p_expr_t *other =
			member_table_objset(arg, m, &has_set);
		/* refused, as for the first relation; *why tells the caller */
		*why = NULL;
		if(unique) return NULL;	/* the first one: refused there */
		if(!has_set) {
			FATAL("The component %s at line %d, referenced by the "
				"constraint \"@%s\" of %s at line %d, has no "
				"table constraint: the referenced components "
				"shall be constrained by the same object set as "
				"the referencing component (X.682 10.15)",
				m->Identifier, m->_lineno, name,
				expr->Identifier ? expr->Identifier : "?",
				expr->_lineno);
		} else {
			FATAL("The component %s at line %d, referenced by the "
				"constraint \"@%s\" of %s at line %d, is "
				"constrained by the object set %s, not by %s: "
				"the referenced components shall be constrained "
				"by the same object set as the referencing "
				"component (X.682 10.15)",
				m->Identifier, m->_lineno, name,
				expr->Identifier ? expr->Identifier : "?",
				expr->_lineno,
				other && other->Identifier ? other->Identifier
							   : "?",
				set->path_of ? set->path_of->Identifier
					     : set->Identifier);
		}
		return NULL;
	}
	cfield = component_class_value_field(arg, m);
	tao.objset = set;
	tao.ioct = set->ioc_table;
	ssize_t key = cfield ? find_column_index(arg, &tao, cfield) : -1;
	if(unique && key >= 0) *unique |= column_is_key(tao.ioct, key);
	if(key < 0 || !table_field_name(arg, expr))
		return NULL;
	ssize_t own = find_column_index(arg, &tao, table_field_name(arg, expr));
	/* (only these columns are read) */
	if(own < 0 || !asn1c_ioc_column_supported(arg, tao.ioct, own)
	   || !asn1c_ioc_column_supported(arg, tao.ioct, key))
		return NULL;
	}
	return set;
}

/*
 * Whether a value of the type `a` in one row is one of the type `b` of
 * another: their values map (X.680 Annex C; tags and constraints do not make
 * them differ, C.4.2, C.4.3). What cannot be told counts as yes.
 */
static int
table_types_agree(arg_t *arg, asn1p_expr_t *a, asn1p_expr_t *b) {
	asn1p_expr_t *ta, *tb;
	if(asn1c_open_type_same(arg->asn, a, b)) return 1;
	ta = xd_terminal(arg, a);
	tb = xd_terminal(arg, b);
	if(ta && tb && xd_is_group_a(ta->expr_type)
	   && xd_is_group_a(tb->expr_type))
		return 1;	/* C.5.2 */
	return asn1c_same_type(arg, a, b) != 0;
}

/* Whether a value of the type u is read by the alternative of the type v */
static int
same_alternative_type(arg_t *arg, asn1p_expr_t *v, asn1p_expr_t *u) {
	struct asn1p_type_tag_s tag[2];
	int has[2];
	asn1p_expr_t *e[2] = { v, u };
	if(asn1c_open_type_same(arg->asn, v, u)) return 1;
	if(asn1c_same_type(arg, v, u) <= 0) return 0;
	/* (values map between tagged types, their encodings differ) */
	for(int i = 0; i < 2; i++)
		has[i] = !WITH_MODULE_NAMESPACE(e[i]->module, ns,
			asn1f_fetch_outmost_tag(arg->asn, ns, e[i]->module,
				e[i], &tag[i], AFT_IMAGINARY_ANY));
	if(has[0] != has[1]
	   || (has[0] && (tag[0].tag_class != tag[1].tag_class
			  || tag[0].tag_value != tag[1].tag_value)))
		return 0;
	return 1;
}

/*
 * The table `name` of which types of the column `col` of `set` each
 * alternative of the open type of `opt_ioc` may be: with one entry per row
 * (a further component relation selects one of them), or one
 * for all of them (a simple table constraint). Where the type of a row has
 * constraints which the alternative does not have, the value has to satisfy
 * them too (X.682 10.6 a, 10.20): the function <name>_is (*checked) tells.
 * Returns 0 when nothing is excluded, else 1 with the two sizes.
 */
static int
emit_allowed_types(arg_t *arg, asn1c_ioc_table_and_objset_t *opt_ioc,
		   asn1p_expr_t *expr, size_t own_col, asn1p_expr_t *set,
		   size_t col, int simple, const char *name, int name_index,
		   size_t number, size_t *alternatives, size_t *rows,
		   int *checked, int *others) {
	const asn1p_ioc_table_t *own = opt_ioc->ioct, *t = set->ioc_table;
	size_t r, q, prev, alts = 0, width = 0;
	unsigned char *a;
	char **test;	/* of the value, where the type of a row asks */
	int excluded = 0, tests = 0;

	for(q = 0; q < t->rows; q++) {
		if(t->row[q]->column[col].value)
			width = t->rows;
		else if(simple && !column_has_empty_cells(t, col))
			return 0;	/* an object which may have any type */
	}
	if(simple) width = 1;
	if(!own->rows || !width) return 0;
	a = calloc(own->rows, width);
	test = calloc(own->rows * width, sizeof(*test));
	if(!a || !test) {
		free(a);
		free(test);
		return 0;
	}
	for(r = 0; r < own->rows; r++) {
		asn1p_expr_t *v = own->row[r]->column[own_col].value;
		if(!v) continue;
		for(prev = 0; prev < r; prev++) {
			asn1p_expr_t *p = own->row[prev]->column[own_col].value;
			if(p && asn1c_open_type_same(arg->asn, p, v)) break;
		}
		if(prev < r) continue;	/* one alternative */
		int any = 0;	/* a row which every value is of */
		for(q = 0; q < t->rows; q++) {
			asn1p_expr_t *u = t->row[q]->column[col].value;
			const char *why = NULL;
			char *one = NULL;
			size_t cell;
			int same;
			if(!u) continue;
			same = table_types_agree(arg, v, u);
			cell = alts * width + (simple ? 0 : q);
			a[cell] |= same;
			if(!same) continue;
			if(!asn1c_open_type_same(arg->asn, v, u)) {
				if(asn1c_same_type(arg, v, u) < 0)
					why = "types which cannot be compared";
				else
					one = asn1c_row_type_test(arg, expr, v,
								  u, &why);
			}
			if(why)
				WARNING("%s at line %d: a type of the object "
					"set %s cannot be fully checked, %s: "
					"a value outside it may pass "
					"(X.682 10.20)",
					expr->Identifier ? expr->Identifier
							 : "?",
					expr->_lineno, set->Identifier, why);
			if(!simple) {
				test[cell] = one;
			} else if(!one) {
				any = 1;
			} else if(!test[cell]) {
				test[cell] = one;
			} else {	/* one of them (10.6 a) */
				char *both = asn1c_strprintf("%s\n\t\t|| %s",
							     test[cell], one);
				free(test[cell]);
				free(one);
				test[cell] = both;
			}
		}
		if(any) {
			free(test[alts * width]);
			test[alts * width] = NULL;
		}
		for(q = 0; q < width; q++)
			if(!a[alts * width + q]) excluded = 1;
		alts++;
	}
	for(r = 0; r < alts * width; r++)
		if(test[r]) tests = 1;
	/* -fopen-type-unknown: whether the row (or the set) has a type which
	 * is no alternative, so that a value kept as received may be of it */
	unsigned char *o = others ? calloc(width, 1) : NULL;
	int closes = 0;
	for(q = 0; o && q < t->rows; q++) {
		asn1p_expr_t *u = t->row[q]->column[col].value;
		if(!u) continue;
		for(r = 0; r < own->rows; r++) {
			asn1p_expr_t *v = own->row[r]->column[own_col].value;
			if(v && same_alternative_type(arg, v, u)) break;
		}
		if(r == own->rows) o[simple ? 0 : q] = 1;
	}
	for(q = 0; o && q < width; q++)
		if(!o[q]) closes = 1;
	if(!excluded && !tests && simple && !closes) {
		free(o);
		free(a);
		free(test);
		return 0;
	}
	OUT("static const unsigned char asn_TC_%s_%d_%zu[] = {\n", name,
		name_index, number);
	for(r = 0; r < alts * width; r++) {
		if(r % width == 0) OUT("\t");
		OUT("%d%s", a[r], r + 1 < alts * width || o ? "," : "");
		if(r % width == width - 1) OUT("\n");
	}
	if(o) {	/* see ASN_TABLE_OTHER */
		OUT("\t");
		for(q = 0; q < width; q++)
			OUT("%d%s", o[q], q + 1 < width ? "," : "\n");
		free(o);
		*others = 1;
	}
	OUT("};\n");
	free(a);
	if(tests) {
		OUT("static int\n");
		OUT("asn_TC_%s_%d_%zu_is(unsigned alternative, unsigned row,\n",
			name, name_index, number);
		OUT("\t\tconst asn_TYPE_descriptor_t *vtd, const void *v) {\n");
		OUT("\t(void)vtd;\n");
		OUT("\t(void)v;\n");
		int fills = 0;	/* see asn1c_row_type_test() */
		for(r = 0; r < alts * width; r++)
			if(test[r] && strstr(test[r], "fill ?")) fills = 1;
		if(fills) {
			GEN_INCLUDE_STD("asn_inner_component");
			OUT("\tint fill = !!(alternative & ASN_TABLE_FILL);\n");
			OUT("\talternative &= ~ASN_TABLE_FILL;\n");
		}
		OUT("\tswitch((row - 1) * %zu + alternative) {\n", alts);
		for(q = 0; q < width; q++) {
			for(r = 0; r < alts; r++) {
				if(!test[r * width + q]) continue;
				OUT("\tcase %zu: return %s;\n", q * alts + r + 1,
					test[r * width + q]);
				free(test[r * width + q]);
			}
		}
		OUT("\tdefault: return 1;\n");
		OUT("\t}\n");
		OUT("}\n");
		GEN_INCLUDE_STD("OPEN_TYPE_raw");
		asn1c_row_tests_emitted = 1;
	}
	free(test);
	*checked = tests;
	*alternatives = alts;
	*rows = width;
	return 1;
}

/*
 * The list asn_TC_<name>_<index> of the further table constraints of a
 * component or element (see asn_table_check_t), which also tells random
 * filling that it has some. *listed: there is one.
 */
static int
emit_table_checks(arg_t *arg, asn1p_expr_t *expr,
		  asn1c_ioc_table_and_objset_t *opt_ioc, const char *name,
		  int name_index, int *listed) {
	const asn1c_tables_t *list = further_tables_of(expr);
	asn1p_expr_t *sets[FURTHER_MAX];
	ssize_t cols[FURTHER_MAX];
	struct {
		char *selector;
		char *rows_key;
		int key;
		int allowed;
		int checked;
		int others;
		size_t number, alternatives, rows;
	} entry[FURTHER_MAX];
	int save_target = arg->target->target;
	int saved_emitting = real_table_emitting;
	int is_open = is_open_type(arg, expr, opt_ioc);
	int set_field;
	const char *field;
	ssize_t own_col = -1;
	int keeps_unlisted = 0;
	size_t i, n = 0;
	arg_t holder_arg = *arg;
	int ret = -1;

	*listed = 0;
	if(arg->flags & A1C_NO_CONSTRAINTS) return 0;
	if(!list) {
		/* a set of its own besides that of its type, which both
		 * their checks know: random filling has to */
		asn1c_ioc_table_and_objset_t tao = member_own_table(arg, expr);
		if(!tao.ioct || member_key_column(arg, expr, &tao) < 0
		   || !written_value_field(arg, expr)
		   || !table_check_holder(arg, expr))
			return 0;
		REDIR(member_table_again ? OT_IGNORE : OT_CODE);
		OUT("static const asn_table_check_t asn_TC_%s_%d[] = {\n",
			name, name_index);
		OUT("\t{ 0, 0, 0, 0, 0, 0 }\n");
		OUT("};\n");
		REDIR(save_target);
		*listed = 1;
		return 0;
	}
	field = table_field_name(arg, expr);
	if(!field) return 0;
	/* a value set field: further relations are checked */
	set_field = opt_ioc && opt_ioc->ioct && !is_open
		&& column_is_value_set(opt_ioc->ioct,
			find_column_index(arg, opt_ioc, field));
	if(is_open) {
		own_col = find_column_index(arg, opt_ioc, field);
		if(own_col < 0) return 0;
		/* whether column_may_be_unlisted() is to be expected */
		const asn1p_constraint_t *first =
			asn1p_get_component_relation_constraint(
				expr->combined_constraints);
		if((arg->flags & A1C_OPEN_TYPE_UNKNOWN)
		   && opt_ioc->ioct->extensible && first) {
			const char *why = "";
			int unique = 0;
			arg_t holder = *arg;
			if(holder.expr->expr_type == ASN_CONSTR_SEQUENCE_OF
			   || holder.expr->expr_type == ASN_CONSTR_SET_OF)
				holder.expr = holder.expr->parent_expr;
			if(holder.expr)
				further_relation_set(&holder, expr, first,
						     &why, &unique);
			keeps_unlisted = !unique
				|| column_is_open(opt_ioc->ioct, own_col);
		}
	} else if((field_initial(field) < 'a' || field_initial(field) > 'z')
		  && !set_field) {
		return 0;
	}
	/* the component which holds the list of an element */
	if(arg->expr->expr_type == ASN_CONSTR_SEQUENCE_OF
	   || arg->expr->expr_type == ASN_CONSTR_SET_OF)
		holder_arg.expr = arg->expr->parent_expr;

	REDIR(member_table_again ? OT_IGNORE : OT_CODE);
	for(i = 0; i < list->count && n < FURTHER_MAX; i++) {
		const asn1p_constraint_t *crc = list->item[i].relation;
		asn1p_expr_t *set = list->item[i].set;
		asn1c_ioc_table_and_objset_t tao = { 0, 0, 0 };
		ssize_t col;

		memset(&entry[n], 0, sizeof(entry[n]));
		entry[n].number = i + 1;
		if(crc) {
			const char *why = "";
			if(!holder_arg.expr) continue;
			set = further_relation_set(&holder_arg, expr, crc,
						   &why, 0);
			if(!set && !why) goto out;	/* X.682 10.15 */
			if(!set) {
				if(!member_table_again)
					WARNING("%s at line %d: the component "
						"relation constraint at line "
						"%d, one more, cannot be "
						"checked%s",
						expr->Identifier
							? expr->Identifier : "?",
						expr->_lineno, crc->_lineno,
						why);
				continue;
			}
		} else if(!is_open) {
			continue;
		} else {
			set = asn1c_path_set(arg, expr, set);
			if(!set) continue;
		}
		tao.objset = set;
		tao.ioct = set->ioc_table;
		col = find_column_index(arg, &tao, field);
		if(col < 0) continue;
		/* a simple table of an extensible linked set limits nothing
		 * (X.681 12.5, 12.9) */
		if(!crc && column_is_open(tao.ioct, col)) continue;
		if(is_open) {
			REDIR(member_table_again ? OT_IGNORE : OT_CODE);
			entry[n].allowed = emit_allowed_types(arg, opt_ioc,
				expr, own_col, set, col, !crc, name,
				name_index, i + 1, &entry[n].alternatives,
				&entry[n].rows, &entry[n].checked,
				keeps_unlisted ? &entry[n].others : 0);
			if(!entry[n].allowed && !crc) continue;
		}
		/* the column of the values which random filling takes the
		 * selected one from */
		if(crc) asn1c_ioc_further_only = 1;
		if(crc && !is_open && !set_field) {
			REDIR(OT_IGNORE);
			if(emit_ioc_table(arg, holder_arg.expr, tao))
				goto out;
			REDIR(member_table_again ? OT_IGNORE : OT_CODE);
			OUT("static const asn_ioc_key_t asn_TC_%s_%d_%zu_key"
				" = { asn_IOS_%s_%d%s, %zd };\n",
				name, name_index, i + 1, MKID(set),
				set->_type_unique_index,
				asn1c_ioc_table_suffix(arg, set, col, expr),
				col);
			entry[n].key = 1;
		}
		if(crc) {
			asn1p_constraint_t *saved = expr->combined_constraints;
			int r;

			if(is_open) asn1c_ioc_record_further(arg, set);
			if(emit_ioc_table(arg, holder_arg.expr, tao)) goto out;
			REDIR(OT_IGNORE);	/* the name it gives there */
			expr->combined_constraints =
				(asn1p_constraint_t *)(uintptr_t)crc;
			further_selector = (int)i + 1;
			if(member_table_again) real_table_emitting = 1;
			free(rows_key_name);
			rows_key_name = NULL;
			r = emit_member_type_selector(arg, expr, &tao);
			real_table_emitting = saved_emitting;
			further_selector = 0;
			expr->combined_constraints = saved;
			asn1c_ioc_further_only = 0;
			if(r < 0 || !further_selector_name) goto out;
			entry[n].selector = further_selector_name;
			further_selector_name = NULL;
			entry[n].rows_key = rows_key_name;
			rows_key_name = NULL;
			if(set_field && further_set_name) {
				REDIR(member_table_again ? OT_IGNORE : OT_CODE);
				OUT("static const asn_ioc_key_t asn_TC_%s_%d_%zu_key"
					" = { %s_set, 0 };\n", name,
					name_index, i + 1, further_set_name);
				entry[n].key = 1;
				free(further_set_name);
				further_set_name = NULL;
			}
		}
		n++;
	}
	if(n || (!is_open && further_value_sets(arg, expr, sets, cols))) {
		REDIR(member_table_again ? OT_IGNORE : OT_CODE);
		OUT("static const asn_table_check_t asn_TC_%s_%d[] = {\n",
			name, name_index);
		for(i = 0; i < n; i++) {
			OUT("\t{ %s, ", entry[i].selector ? entry[i].selector
							 : "0");
			if(entry[i].allowed)
				OUT("asn_TC_%s_%d_%zu, %zu%s, %zu, ", name,
					name_index, entry[i].number,
					entry[i].alternatives,
					entry[i].others
						? " | ASN_TABLE_OTHER" : "",
					entry[i].rows);
			else
				OUT("0, 0, 0, ");
			if(entry[i].key)
				OUT("&asn_TC_%s_%d_%zu_key", name,
					name_index, entry[i].number);
			else if(entry[i].rows_key)
				OUT("&%s.table.none", entry[i].rows_key);
			else
				OUT("0");
			if(entry[i].checked)
				OUT(", asn_TC_%s_%d_%zu_is", name,
					name_index, entry[i].number);
			else
				OUT(", 0");
			OUT(" },\n");
		}
		OUT("\t{ 0, 0, 0, 0, 0, 0 }\n");
		OUT("};\n");
		OUT("\n");
		*listed = 1;
	}
	ret = 0;
out:
	asn1c_ioc_further_only = 0;
	for(i = 0; i < n; i++) {
		free(entry[i].selector);
		free(entry[i].rows_key);
	}
	REDIR(save_target);
	return ret;
}

/* An open type whose type a component relation selects */
static int
is_relation_open_type(arg_t *arg, asn1p_expr_t *expr) {
    asn1p_expr_t *term;
    if(asn1c_is_open_value_type(arg, expr)) return 0;
    term = asn1f_find_terminal_type_ex(arg->asn, arg->ns, expr);
    return term && (term->expr_type == ASN_TYPE_ANY
                    || term->expr_type == ASN_CONSTR_OPEN_TYPE);
}

/* The cases of asn1c_relation_type_cases() for the member, or NULL */
static char *
relation_type_cases(arg_t *arg, asn1p_expr_t *expr,
                    asn1c_ioc_table_and_objset_t *ioc) {
    const asn1p_ref_t *ref = expr->reference;
    ssize_t column = -1;

    if(ioc && ioc->ioct && ioc->ioct->rows && ref && ref->comp_count == 2
       && asn1p_get_component_relation_constraint(expr->combined_constraints))
        column = find_column_index(arg, ioc, ref->components[1].name);
    if(column < 0) {
        WARNING("%s at line %d: the type constraint of an open type with a "
                "component relation is not checked (X.680 51.6)",
                expr->Identifier, expr->_lineno);
        return NULL;
    }
    return asn1c_relation_type_cases(arg, expr, ioc->ioct, (size_t)column);
}

/* "td" and "sptr" are those of the open type, a CHOICE of the row types */
static void
emit_relation_type_check(arg_t *arg, const char *cases) {
    OUT("if(sptr) {\n");
    INDENT(+1);
    /* a test of asn1c_row_type_test() which random filling shares */
    if(strstr(cases, "fill ?")) {
        GEN_INCLUDE_STD("asn_inner_component");
        OUT("const int fill = 0;\n");
    }
    OUT("unsigned k = CHOICE_variant_get_presence(td, sptr);\n");
    OUT("int ok = 1;\n");
    OUT("if(k > 0 && k <= td->elements_count) {\n");
    OUT("    const asn_TYPE_member_t *m = &td->elements[k - 1];\n");
    OUT("    const asn_TYPE_descriptor_t *vtd = m->type;\n");
    OUT("    const void *v = (const char *)sptr + m->memb_offset;\n");
    OUT("    if(m->flags & ATF_POINTER) v = *(const void *const *)v;\n");
    OUT("    (void)vtd;\n");
    OUT("    if(v) switch(k) {\n");
    OUT("%s", cases);
    OUT("    }\n");
    OUT("}\n");
    OUT("if(!ok) {\n");
    OUT("    ASN__CTFAIL(app_key, td, sptr,\n");
    OUT("        \"%%s: type constraint failed (%%s:%%d)\",\n");
    OUT("        td->name, __FILE__, __LINE__);\n");
    OUT("    return -1;\n");
    OUT("}\n");
    INDENT(-1);
    OUT("}\n");
}

/*
 * Mark the members of `type` which follow exactly one extension marker, in the
 * order the list has now, and are no root components after the additions (the
 * textual order has no second marker). Each function which emits a member
 * table of a SEQUENCE or SET calls this before its first entry.
 */
static void
mark_optional_additions(asn1p_expr_t *type) {
	asn1p_expr_t *m;
	int extensions = 0;

	TQ_FOR(m, &(type->members), next) {
		m->optional_addition = extensions == 1
			&& !(m->_mark & TM_TAILROOT);
		if(m->expr_type == A1TC_EXTENSIBLE) extensions++;
	}
}

static const asn1p_expr_t *
first_component(const asn1p_expr_t *expr) {
	const asn1p_expr_t *m;

	TQ_FOR(m, &(expr->members), next)
		if(m->expr_type != A1TC_EXTENSIBLE) return m;
	return NULL;
}

static int expr_is_link(const asn1p_expr_t *expr);

/*
 * Whether an open type of expr, or of a SEQUENCE or SET written in it (a
 * [[ ]] group too), has a DEFAULT which decoders fill in. A CHOICE, SEQUENCE
 * OF or SET OF counts where it is a link of a component relation: the
 * encoders need the identifier through it to leave the DEFAULT out.
 */
static int
has_open_default(const asn1p_expr_t *expr) {
	const asn1p_expr_t *m;

	TQ_FOR(m, &(expr->members), next) {
		if(m->_mark & TM_OPEN_DEFAULT) return 1;
		if((m->expr_type == ASN_CONSTR_SEQUENCE
		    || m->expr_type == ASN_CONSTR_SET
		    || ((m->expr_type == ASN_CONSTR_CHOICE
			 || m->expr_type == ASN_CONSTR_SEQUENCE_OF
			 || m->expr_type == ASN_CONSTR_SET_OF)
			&& expr_is_link(m)))
		   && has_open_default(m))
			return 1;
	}
	return 0;
}

static int
emit_member_table(arg_t *arg, asn1p_expr_t *expr, asn1c_ioc_table_and_objset_t *opt_ioc) {
	int save_target;
	arg_t tmp_arg;
	struct asn1p_type_tag_s outmost_tag_s;
	struct asn1p_type_tag_s *outmost_tag;
	int complex_contents;
	const char *p;
	ssize_t key_column;
	int mchain;
	asn1c_ioc_table_and_objset_t own_tao;
	asn1c_ioc_table_and_objset_t open_tao;
	asn1c_ioc_table_and_objset_t *key_ioc;
	const char *inner_name = NULL;
	int inner_done = 0;
	char inner_buf[120];
	int ret_cc;
	int name_index;
	int listed = 0;
	size_t nfurther = 0;

	/*
	 * An open type is selected through the table of the set its own
	 * constraint names (X.682 10.15: other open types of the holder may
	 * use other sets).
	 */
	/* Each set written in place, "({P{4}})", is a set of its own: a value
	 * field component relates through the set it names, as an open type */
	if(opt_ioc && (is_open_type(arg, expr, opt_ioc)
		   || asn1p_get_component_relation_constraint(
			      expr->combined_constraints))) {
		arg_t oarg = *arg;
		if(expr->_anonymous_type && arg->expr->parent_expr)
			oarg.expr = arg->expr->parent_expr;
		if(open_member_tao(&oarg, expr, opt_ioc, &open_tao, &opt_ioc))
			return -1;
	}
	key_ioc = opt_ioc;

    if(WITH_MODULE_NAMESPACE(
           expr->module, expr_ns,
           asn1f_fetch_outmost_tag(arg->asn, expr_ns, expr->module, expr,
                                   &outmost_tag_s, AFT_IMAGINARY_ANY))) {
        outmost_tag = 0;
	} else {
		outmost_tag = &outmost_tag_s;
	}

	/*
	 * The key check of an id looks in the set of its own constraint (X.682
	 * 10.6 b), which is not the table of the open types of the holder when
	 * the holder has ids of several sets.
	 */
	own_tao = member_own_table(arg, expr);
	if(own_tao.ioct && (!opt_ioc || !opt_ioc->ioct
			    || own_tao.objset != opt_ioc->objset))
		key_ioc = &own_tao;

	/* The index in the names which this member defines */
	name_index = memb_claim(arg, expr, member_name_again(arg, expr),
		member_has_constraints(arg, expr)
			&& !(arg->flags & A1C_NO_CONSTRAINTS),
		member_has_constraints(arg, expr)
			&& (member_draw_column(arg, expr, key_ioc) >= 0
			    || member_rel_column(arg, expr, key_ioc) >= 0),
		memb_name_index(arg, expr), member_table_again);

	{
		char *tcname = name_copy(member_name_again(arg, expr));
		asn1p_expr_t *sets[FURTHER_MAX];
		ssize_t cols[FURTHER_MAX];
		if(emit_table_checks(arg, expr, opt_ioc, tcname, name_index,
				     &listed)) {
			free(tcname);
			return -1;
		}
		free(tcname);
		nfurther = further_value_sets(arg, expr, sets, cols);
	}

	OUT("{ ");

	/* A [[ ]] group: its components are encoded as components of the
	 * holder in BER, DER, XER and JER (X.690 8.9.2, 8.11.2; X.693 25.2) */
	if(expr->marker.flags & EM_EXTENSION_GROUP) {
        OUT("ATF_EXTENSION_GROUP | ");
        if(expr_is_link(expr)) {
            OUT("ATF_GROUP_OUTER | ");
            /* its holder decodes it twice (the id may follow it) */
            if(expr_is_late_link(arg, expr)) OUT("ATF_OUTER_LATE | ");
        }
    }
	/* the first member says whether there is anything to fill in, or to
	 * leave out */
	if((arg->expr->expr_type == ASN_CONSTR_SEQUENCE
	    || arg->expr->expr_type == ASN_CONSTR_SET
	    || expr_is_link(arg->expr))
	   && expr == first_component(arg->expr)
	   && has_open_default(arg->expr))
		OUT("ATF_OPEN_DEFAULTS | ");
    if(is_open_type(arg, expr, opt_ioc)) {
        OUT("ATF_OPEN_TYPE | ");
    } else if(outmost_tag && outmost_tag->tag_value == -1) {
        OUT("ATF_ANY_TYPE | ");
    }
    /* A type between an open type and the type with the component that
     * selects it (X.682 10.10): its structure has _asn_outer, set by the
     * decoders of the type that holds it. (A group has ATF_GROUP_OUTER.) */
    if(!(expr->marker.flags & EM_EXTENSION_GROUP) && expr_is_link(expr)) {
        OUT("ATF_OUTER_REF | ");
        /* its holder decodes it twice (the id may follow it) */
        if(expr_is_late_link(arg, expr)) OUT("ATF_OUTER_LATE | ");
    }
	/*
	 * A single extension addition marked OPTIONAL (not DEFAULT, not a
	 * [[ ]] group), for the random fill (X.680 25.15). The compiler makes
	 * every addition omitable and a pointer; only the parser's mark has
	 * the other bits of EM_OPTIONAL.
	 */
	if((arg->expr->expr_type == ASN_CONSTR_SEQUENCE
	    || arg->expr->expr_type == ASN_CONSTR_SET)
	   && (expr->marker.flags & (EM_DEFAULT & ~EM_INDIRECT))
		      == (EM_OPTIONAL & ~EM_INDIRECT)
	   && !(expr->marker.flags & EM_EXTENSION_GROUP)) {
		if(expr->optional_addition)
			OUT("ATF_OPTIONAL_ADDITION | ");
	}
    OUT("%s, ",
		(expr->marker.flags & EM_INDIRECT)?"ATF_POINTER":"ATF_NOFLAGS");
	if((expr->marker.flags & EM_OMITABLE) == EM_OMITABLE) {
		/* Tables are emitted in list order, including the separate
		 * textual view. Reuse only the immediate successor's count.
		 * A marker or a new table always starts a fresh scan. */
		static uintptr_t expected;
		static int remaining;
		asn1p_expr_t *tv;
		int opts = 0;
		tv = TQ_FIRST(&arg->expr->members);
		while(tv && tv->expr_type == A1TC_EXTENSIBLE) tv = TQ_NEXT(tv, next);
		if(expected == (uintptr_t)expr && tv && tv != expr) {
			opts = remaining;
		} else {
			for(tv = expr;
			    tv && (tv->marker.flags & EM_OMITABLE) == EM_OMITABLE;
			    tv = TQ_NEXT(tv, next)) {
				if(tv->expr_type != A1TC_EXTENSIBLE) opts++;
			}
		}
		expected = opts > 1 ? (uintptr_t)TQ_NEXT(expr, next) : 0;
		remaining = opts - 1;
		OUT("%d, ", opts);
	} else {
		OUT("0, ");
	}
    if(expr->_anonymous_type) {
        assert(arg->expr->expr_type == ASN_CONSTR_SET_OF
               || arg->expr->expr_type == ASN_CONSTR_SEQUENCE_OF);
        OUT("0,\n");
    } else {
        OUT("offsetof(%s, ", c_name(arg).full_name);
        if((arg->expr->expr_type == ASN_CONSTR_CHOICE
            || arg->expr->expr_type == ASN_CONSTR_OPEN_TYPE)
           && (!UNNAMED_UNIONS))
            OUT("choice.");
        OUT("%s),\n", MKID_safe(expr));
    }

    INDENT(+1);
	if(C99_MODE) OUT(".tag = ");
	if(expr->marker.flags & EM_EXTENSION_GROUP) {
		/* No tag of its own: the components' tags are in the tag map */
		OUT("-1 /* Extension addition group [[ ]] */");
	} else if(outmost_tag) {
		if(outmost_tag->tag_value == -1)
			OUT("-1 /* Ambiguous tag (ANY?) */");
		else
			_print_tag(arg, outmost_tag);
	} else {
		OUT("-1 /* Ambiguous tag (CHOICE?) */");
	}

	OUT(",\n");
	complex_contents =
		is_open_type(arg, expr, opt_ioc)
		|| (expr->expr_type & ASN_CONSTR_MASK)
		|| expr->expr_type == ASN_BASIC_ENUMERATED
		|| (0 /* -- prohibited by X.693:8.3.4 */
			&& expr->expr_type == ASN_BASIC_INTEGER
			&& expr_elements_count(arg, expr))
		|| (expr->expr_type == ASN_BASIC_INTEGER
			&& asn1c_type_fits_long(arg, expr) == FL_FITS_UNSIGN)
		|| (expr->expr_type == ASN_BASIC_REAL
			&& asn1c_REAL_storage(arg, expr) == RL_FITS_FLOAT32)
		|| asn1c_inline_real_base(arg, expr)
		|| expr->real_variant
		|| expr->tag.inner_count
		|| asn1c_inline_named_bits_padded(arg, expr)
		/* (a member typed by a class field is judged below) */
		|| (!(expr->expr_type == A1TC_REFERENCE && expr->reference
		      && expr->reference->components[
				expr->reference->comp_count - 1].name[0] == '&')
		    && asn1c_inline_predefined(arg, expr));
	if(C99_MODE) OUT(".tag_mode = ");
	/*
	 * An inline scalar descriptor already carries its written tag.
	 * Read and write explicit tags through that descriptor, as for
	 * inline elements of SET OF / SEQUENCE OF.
	 */
	if((!(expr->expr_type &  ASN_CONSTR_MASK)
	   || expr->expr_type == ASN_CONSTR_CHOICE)
	&& expr->tag.tag_class
	/* with several tags, the descriptor has them all */
	&& (!expr->tag.inner_count || is_open_type(arg, expr, opt_ioc))
	/* the descriptor of a base 10 REAL written in place has the tag
	 * (also when the member is a reference with a constraint) */
	&& !(expr->tag.tag_mode == TM_EXPLICIT
	     && asn1c_inline_real_base(arg, expr))
	/* nor that of a reference with a member table of its own */
	&& !(expr->tag.tag_mode == TM_EXPLICIT && expr->real_variant
	     && expr->expr_type == A1TC_REFERENCE)
	/* nor that of a predefined EMBEDDED PDV or CHARACTER STRING */
	&& !(expr->tag.tag_mode == TM_EXPLICIT
	     && asn1c_inline_predefined(arg, expr))
	&& !(complex_contents
		&& expr->expr_type != ASN_CONSTR_CHOICE
		&& expr->expr_type != A1TC_REFERENCE
		&& !is_open_type(arg, expr, opt_ioc)
		&& ((expr->tag.tag_mode == TM_EXPLICIT
		     && (expr->expr_type == ASN_BASIC_ENUMERATED
		         || expr->expr_type == ASN_BASIC_INTEGER
		         || expr->expr_type == ASN_BASIC_REAL
		         || expr->expr_type == ASN_BASIC_BIT_STRING))
			|| arg->expr->expr_type == ASN_CONSTR_SET_OF
			|| arg->expr->expr_type == ASN_CONSTR_SEQUENCE_OF))) {
		if(expr->tag.tag_mode == TM_IMPLICIT)
		OUT("-1,\t/* IMPLICIT tag at current level */\n");
		else
		OUT("+1,\t/* EXPLICIT tag at current level */\n");
	} else {
		OUT("0,\n");
	}

	if(C99_MODE) OUT(".type = ");

    OUT("&asn_DEF_");
    if((!complex_contents || expr->real_variant)
       && expr->expr_type == A1TC_REFERENCE
       && expr->reference
       && expr->reference->components[expr->reference->comp_count - 1]
                  .name[0] == '&') {
        /*
         * A member typed by a class field (C.&crit): the member is emitted
         * as a copy of the field's type (asn1c_lang_C_type_REFERENCE()),
         * and when that type is written inline in the class (ENUMERATED {
         * a, b }) the copy has a descriptor of its own, named after the
         * member.
         */
        asn1p_expr_t *fe = class_field_own_type(arg, expr);
        if(fe) complex_contents = 1;
        if(complex_contents) {
            /* the element of a list has the index of its own: two lists
             * of a type have two elements of the same field */
            int idx = expr->real_desc_index ? expr->real_desc_index
                : class_field_copy_index(arg, expr, fe);
            OUT("%s_%d", MKID(expr), idx);
            OUT(",\n");
            goto selector;
        }
    }
    if(complex_contents) {
        /* An inline type's descriptor is asn_DEF_<name>_<index>, with or
         * without -fall-defs-global (which only drops its "static") */
        OUT("%s_%d", MKID(expr), expr->real_desc_index
            ? expr->real_desc_index : expr->_type_unique_index);
        /* the other descriptor of a type written in place */
        if(expr->real_variant && (expr->expr_type & ASN_CONSTR_MASK))
            OUT("_v%d", expr->real_variant);
    } else {
        OUT("%s", asn1c_type_name_def(arg, expr));
    }
    OUT(",\n");

selector:
	free(rows_key_name);
	rows_key_name = NULL;
	rows_for_unlisted = 0;
	free(rows_checks_name);
	rows_checks_name = listed ? asn1c_strprintf("asn_TC_%s_%d",
		member_name_again(arg, expr), name_index) : NULL;
    if(C99_MODE) OUT(".type_selector = ");
    if(opt_ioc) {
        if(emit_member_type_selector(arg, expr, opt_ioc) < 0)
            return -1;
    } else {
        OUT("0");
    }
	OUT(",\n");

    OUT("{ ");
	if(C99_MODE) OUT(".oer_constraints = ");
	if(arg->flags & A1C_GEN_OER) {
		if(member_has_constraints(arg, expr)) {
			OUT("&asn_OER_memb_%s_constr_%d",
				MKID(expr),
				expr->_type_unique_index);
		} else {
			OUT("0");
		}
	} else {
        OUT("0");
	}
    OUT(", ");
	if(C99_MODE) OUT(".per_constraints = ");
	if(arg->flags & A1C_GEN_PER) {
		if(member_has_constraints(arg, expr)) {
			OUT("&asn_PER_memb_%s_constr_%d",
				MKID(expr),
				expr->_type_unique_index);
		} else {
			OUT("0");
		}
	} else {
		OUT("0");
	}
    OUT(", ");
	if(C99_MODE) OUT(".general_constraints = ");
	if(member_has_constraints(arg, expr)) {
		if(arg->flags & A1C_NO_CONSTRAINTS) {
			OUT("0");
		} else {
			const char *id = MKID(expr);
			if(expr->_anonymous_type
					&& !strcmp(expr->Identifier, "Member"))
				id = asn1c_type_name(arg, expr, TNF_SAFE);
			if(nfurther)
				OUT(" memb_%s_key%zu_%d", id, nfurther + 1,
					name_index);
			else
				OUT(" memb_%s_%s_%d", id,
					member_key_column(arg, expr, key_ioc) >= 0
						? "key"
					: member_vset_column(arg, expr, key_ioc) >= 0
						? "vset" : "constraint",
					name_index);
		}
	} else {
		OUT("0");
	}
    OUT(", ");
	if(C99_MODE) OUT(".jer_constraints = ");
	if(jer_has_member_override(arg, expr)
       || ((member_has_constraints(arg, expr) || expr->outer_real_constraints)
	   && (jer_fixed_bit_string_size(arg, expr, 0)
				 || jer_real_base_flag(arg, expr)
				 || jer_has_contents(arg, expr)))) {
		OUT("&asn_JER_memb_%s_constr_%d",
			MKID(expr), expr->real_desc_index
			? expr->real_desc_index : expr->_type_unique_index);
	} else {
		OUT("0");
	}
	/* The column random filling draws the value from, when it is a table;
	 * with several table constraints a wrapper of it (asn_table_key_t) */
	if(rows_key_name) {
		OUT(", ");
		if(C99_MODE) OUT(".ioc_key = ");
		OUT("&%s.table.none", rows_key_name);
	} else if(listed) {
		OUT(", ");
		if(C99_MODE) OUT(".ioc_key = ");
		OUT("&asn_TK_%s_%d.none", member_name_again(arg, expr),
			name_index);
	} else if(member_draw_column(arg, expr, key_ioc) >= 0
	   || member_rel_column(arg, expr, key_ioc) >= 0) {
		OUT(", ");
		if(C99_MODE) OUT(".ioc_key = ");
		OUT("&asn_IOK_%s_%d", member_name_again(arg, expr),
			name_index);
	} else if(!C99_MODE) {
		OUT(", 0");
	}
	/* The checks of its WITH COMPONENT(S), for random filling */
	if(!(arg->flags & A1C_NO_CONSTRAINTS)
	   && !(expr->expr_type & ASN_CONSTR_MASK)
	   && member_has_constraints(arg, expr)) {
		/* its functions are emitted here, the function of the member
		 * that calls them below uses the same */
		if(!inner_done) {
			inner_name = asn1c_inner_emit(arg, expr, NULL);
			if(inner_name) {
				snprintf(inner_buf, sizeof(inner_buf), "%s", inner_name);
				inner_name = inner_buf;
			}
			inner_done = 1;
		}
		if(inner_name) {
			OUT(", ");
			if(C99_MODE) OUT(".inner_constraints = ");
			OUT("%s", inner_name);
		} else if(!C99_MODE) {
			OUT(", 0");
		}
	} else if(!C99_MODE) {
		OUT(", 0");
	}
    OUT(" },\n");

	if(try_inline_default(arg, expr, 0)) {
	} else {
		OUT("0, 0, /* No default value */\n");
	}
	if(C99_MODE) OUT(".name = ");
	if(expr->_anonymous_type && !strcmp(expr->Identifier, "Member")
	   && is_open_type(arg, expr, opt_ioc)) {
		/* X.681 14.11: the delimiter of an open type value in a SET OF or
		 * SEQUENCE OF is OPEN_TYPE */
		OUT("\"OPEN_TYPE\"\n");
	} else if(expr->_anonymous_type && !strcmp(expr->Identifier, "Member")) {
		OUT("\"\"\n");
	} else if(is_object_cell_type(expr)) {
		/* X.693: the XML element of an open type value is the type's
		 * xmlasn1typename (OCTET_STRING, SEQUENCE_OF, ...), the same
		 * name its descriptor's xml_tag carries, which the decoder
		 * expects (no AMI_CHECK_RESERVED: a type name is no C keyword,
		 * and NULL stays NULL here, unlike the C member NULL_) */
		OUT("\"%s\"\n", asn1c_make_identifier(0, 0,
			ASN_EXPR_TYPE2STR(expr->expr_type), 0));
	} else {
		OUT("\"%s\"\n", expr->Identifier);
	}
	OUT("},\n");
	INDENT(-1);

	/* The second table of the members of a SEQUENCE: the helpers are there */
	if(member_table_again)
		return 0;

	if(!member_has_constraints(arg, expr)) {
        return jer_has_member_override(arg, expr)
	       || expr->outer_real_constraints
            ? emit_member_JER_constraints(arg, expr, "memb") : 0;
    }

	save_target = arg->target->target;
	/* The tables are referred to by the member (they are the PER and OER
	 * constraints), but the constraint functions are not with
	 * -fno-constraints */
	{
		int first_key = 0;
		ssize_t draw_column = member_draw_column(arg, expr, key_ioc);
		if(draw_column < 0)
			draw_column = member_rel_column(arg, expr, key_ioc);
		if(draw_column >= 0) {
			char *kname = name_copy(member_name_again(arg, expr));
			asn1c_ioc_table_and_objset_t draw_tao = *key_ioc;
			if(member_rel_column(arg, expr, key_ioc) < 0)
				draw_from_closed_set(arg, expr, &draw_tao,
						     &draw_column);
			/* both are named below: with a link field the type has
			 * the tables of the path sets only */
			if(draw_tao.objset != key_ioc->objset
			   && (emit_ioc_table(arg, arg->expr, draw_tao)
			       || emit_ioc_table(arg, arg->expr, *key_ioc))) {
				free(kname);
				return -1;
			}
			REDIR(OT_CODE);
			const char *tsfx = asn1c_ioc_table_suffix(
				arg, draw_tao.objset, draw_column, expr);
			const asn1p_expr_t *top = expr;
			while(top->parent_expr) top = top->parent_expr;
			if(column_is_value_set(draw_tao.ioct, draw_column)
			   && value_set_member_of != expr
			   && member_rel_column(arg, expr, key_ioc) < 0
			   && expr->Identifier
			   && named_by_relation(top, expr->Identifier, 0)
			   && emit_value_set_row_samples(arg, expr, kname,
					name_index, &draw_tao, draw_column))
				;
			else if(column_is_value_set(draw_tao.ioct, draw_column)
			   && value_set_member_of != expr)
				emit_value_set_samples(arg, expr, kname,
						       name_index,
						       !draw_tao.ioct->extensible, &draw_tao,
						       draw_column);
			else if(column_is_value_set(draw_tao.ioct, draw_column))
				OUT("static const asn_ioc_key_t asn_IOK_%s_%d = { %s_set, 0 };\n",
					kname, name_index,
					value_set_member_name);
			else
			OUT("static const asn_ioc_key_t asn_IOK_%s_%d = { asn_IOS_%s_%d%s, %zd };\n",
				kname, name_index,
				MKID(draw_tao.objset),
				draw_tao.objset->_type_unique_index,
				tsfx, draw_column);
			OUT("\n");
			if(draw_tao.objset != key_ioc->objset) {
				OUT("static const asn_ioc_key_t asn_IOK_%s_%d_first"
					" = { asn_IOS_%s_%d, %zd };\n",
					kname, name_index,
					MKID(key_ioc->objset),
					key_ioc->objset->_type_unique_index,
					member_draw_column(arg, expr, key_ioc));
				OUT("\n");
				first_key = 1;
			}
			REDIR(save_target);
		}
		/* (with that rows function, it has the checks) */
		if(listed && !(rows_key_name && rows_for_unlisted)) {
			char *kname = name_copy(member_name_again(arg, expr));
			REDIR(OT_CODE);
			OUT("static const asn_table_key_t asn_TK_%s_%d = "
				"{ { 0, 0 }, ", kname, name_index);
			if(draw_column >= 0)
				OUT("&asn_IOK_%s_%d", kname, name_index);
			else
				OUT("0");
			OUT(", asn_TC_%s_%d, ", kname, name_index);
			if(first_key)
				OUT("&asn_IOK_%s_%d_first };\n", kname,
					name_index);
			else
				OUT("0 };\n");
			OUT("\n");
			REDIR(save_target);
			free(kname);
		}
	}
	if(arg->flags & A1C_NO_CONSTRAINTS)
		goto tables;
	REDIR(OT_CODE);

	/* WITH COMPONENT(S) of the member (X.680 51.8); the type of a member
	 * that is constructed has them in its own constraint function */
	if(!(expr->expr_type & ASN_CONSTR_MASK) && !inner_done)
		inner_name = asn1c_inner_emit(arg, expr, NULL);
	if(expr->_anonymous_type && !strcmp(expr->Identifier, "Member"))
		p = asn1c_type_name(arg, expr, TNF_SAFE);
	else
		p = MKID(expr);
	/* A component of a defined type that has a table constraint, with a
	 * constraint of its own (m Top (1..3)): the table check of the type
	 * is made after the constraints of the component */
	mchain = table_check_holder(arg, expr) != NULL;
	char *contained;
	{
		/* (it reuses the buffer of the name) */
		char *keep = strdup(p);
		contained = asn1c_contained_test(arg, expr);
		p = expr->_anonymous_type && !strcmp(expr->Identifier, "Member")
			? asn1c_type_name(arg, expr, TNF_SAFE) : MKID(expr);
		assert(keep && !strcmp(keep, p));
		free(keep);
	}
	/* the type constraint of an open type beside a component relation */
	char *cases = NULL;
	if(asn1c_has_contained(arg, expr) && is_relation_open_type(arg, expr)) {
		char *keep = strdup(p);
		cases = relation_type_cases(arg, expr, key_ioc);
		p = expr->_anonymous_type && !strcmp(expr->Identifier, "Member")
			? asn1c_type_name(arg, expr, TNF_SAFE) : MKID(expr);
		assert(keep && !strcmp(keep, p));
		free(keep);
	}
	OUT("static int\n");
	OUT("memb_%s_%sconstraint_%d(const asn_TYPE_descriptor_t *td, const void *sptr,\n", p, mchain ? "value_" : "", name_index);
	INDENT(+1);
	OUT("\t\tasn_app_constraint_failed_f *ctfailcb, void *app_key) {\n");
	tmp_arg = *arg;
	tmp_arg.expr = expr;
	DEBUG("member constraint checking code for %s", p);
	if(cases) emit_relation_type_check(arg, cases);
	free(cases);
	asn1c_constraint_inner_call(inner_name);
	asn1c_constraint_contained(contained);
	ret_cc = asn1c_emit_constraint_checking_code(&tmp_arg, 0);
	asn1c_constraint_contained(NULL);
	asn1c_constraint_inner_call(NULL);
	free(contained);
	if(ret_cc < 0) return -1;
	if(ret_cc == 1) {
		OUT("return td->encoding_constraints.general_constraints"
			"(td, sptr, ctfailcb, app_key);\n");
	}
	INDENT(-1);
	OUT("}\n");
	OUT("\n");
	if(mchain) {
		const char *mp = member_name_again(arg, expr);
		OUT("static int\n");
		OUT("memb_%s_constraint_%d(const asn_TYPE_descriptor_t *td, const void *sptr,\n", mp, name_index);
		OUT("\t\tasn_app_constraint_failed_f *ctfailcb, void *app_key) {\n");
		INDENT(+1);
		OUT("if(memb_%s_value_constraint_%d(td, sptr, ctfailcb, app_key))\n", mp, name_index);
		OUT("\treturn -1;\n");
		OUT("return td->encoding_constraints.general_constraints"
			"(td, sptr, ctfailcb, app_key);\n");
		INDENT(-1);
		OUT("}\n");
		OUT("\n");
	}

	key_column = member_key_column(arg, expr, key_ioc);
	if(key_column >= 0) {
		/* The key of the table constraint must be one of the set's.
		 * p points into a buffer that the code above reused. */
		const char *mp = member_name_again(arg, expr);
		size_t vsize = strlen(mp) + 64;
		char *vname = malloc(vsize);
		if(!vname) abort();
		snprintf(vname, vsize, "memb_%s_constraint_%d", mp,
			name_index);
		emit_table_key_function(arg, mp, "_key", name_index,
			vname, key_ioc->objset, key_column, expr);
	}

	if(member_vset_column(arg, expr, key_ioc) >= 0) {
		char *mp = name_copy(member_name_again(arg, expr));
		if(emit_member_vset_check(arg, expr, mp, name_index, key_ioc,
				member_vset_column(arg, expr, key_ioc)))
			return -1;
		free(mp);
	}

	if(nfurther) {
		asn1p_expr_t *sets[FURTHER_MAX];
		ssize_t cols[FURTHER_MAX];
		char *mp = name_copy(member_name_again(arg, expr));
		char *base = asn1c_strprintf("memb_%s_%s_%d", mp,
			key_column >= 0 ? "key" : "constraint", name_index);
		size_t i, n = further_value_sets(arg, expr, sets, cols);

		for(i = 0; base && i < n; i++) {
			asn1c_ioc_table_and_objset_t tao = { 0, 0, 0 };
			char suffix[32];
			tao.objset = sets[i];
			tao.ioct = sets[i]->ioc_table;
			asn1c_ioc_further_only = 1;
			int failed = emit_ioc_table(arg, arg->expr, tao);
			asn1c_ioc_further_only = 0;
			if(failed) return -1;
			REDIR(OT_CODE);
			snprintf(suffix, sizeof(suffix), "_key%zu", i + 2);
			emit_table_key_function(arg, mp, suffix, name_index,
				base, sets[i], cols[i], expr);
			free(base);
			base = asn1c_strprintf("memb_%s%s_%d", mp, suffix,
				name_index);
		}
		free(base);
		free(mp);
	}

tables:
	if(emit_member_OER_constraints(arg, expr, "memb"))
		return -1;

	if(emit_member_PER_constraints(arg, expr, "memb"))
		return -1;

	if((member_has_constraints(arg, expr) || jer_has_member_override(arg, expr))
       && emit_member_JER_constraints(arg, expr, "memb"))
		return -1;

	REDIR(save_target);

	return 0;
}

/*
 * Generate "asn_DEF_XXX" type definition.
 */
/*
 * A type written directly in an information object (TYPE INTEGER (0..7),
 * TYPE SEQUENCE {...}): an alternative of an open type's union whose
 * "identifier" is the type's text. XER names it like an anonymous type.
 */
static int
is_object_cell_type(const asn1p_expr_t *expr) {
	return expr->meta_type == AMT_TYPE && expr->parent_expr
		   && expr->parent_expr->expr_type == ASN_CONSTR_OPEN_TYPE;
}

/*
 * The types whose sequence type is a skeleton, with its number of elements.
 */
static const char *
skeleton_sequence(asn1p_expr_type_e etype, int *elements) {
	switch(etype) {
	case ASN_BASIC_EXTERNAL:
		*elements = 4;
		return "EXTERNAL";
	case ASN_BASIC_EMBEDDED_PDV:
		*elements = 2;
		return "EMBEDDED_PDV";
	case ASN_BASIC_CHARACTER_STRING:
		*elements = 2;
		return "CHARACTER_STRING";
	default:
		return NULL;
	}
}

/*
 * The skeleton of the type which expr names, whose first definition is
 * terminal. The storage of a number is that of expr: it is not that of
 * terminal when terminal is written in a class (asn1c_class_field_type()).
 */
static const char *
named_type_skeleton(arg_t *arg, asn1p_expr_t *expr, asn1p_expr_t *terminal) {
	switch(terminal->expr_type) {
	case ASN_BASIC_INTEGER:
		return asn1c_type_fits_long(arg, expr) ? "NativeInteger"
						       : "INTEGER";
	case ASN_BASIC_ENUMERATED:
		return asn1c_type_fits_long(arg, expr) ? "NativeEnumerated"
						       : "ENUMERATED";
	case ASN_BASIC_REAL:
		return !(arg->flags & A1C_USE_WIDE_TYPES)
				       || asn1c_REAL_storage(arg, expr) != RL_NOTFIT
			       ? "NativeReal"
			       : "REAL";
	default:
		return asn1c_type_name(arg, terminal, TNF_SAFE);
	}
}

/*
 * X.680 14.2: an XML tag name made of a type's name which begins with the
 * letters "XML" has a LOW LINE before it. Only typereferences can: an
 * identifier begins with a lower case letter.
 */
static const char *
xml_name_prefix(const char *name) {
	return name && strncmp(name, "XML", 3) == 0 ? "_" : "";
}

/*
 * Whether the values of the type `expr` have to be in more than one object
 * set, by its own constraints or those of the types which it names: random
 * filling then draws again (asn_table_check_t).
 */
static int
type_has_several_sets(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_expr_t *sets[FURTHER_MAX];
	ssize_t cols[FURTHER_MAX];
	int depth;

	if(arg->flags & A1C_NO_CONSTRAINTS) return 0;
	for(depth = 0; expr && depth < 32; depth++) {
		const asn1p_ref_t *ref = expr->reference;
		arg_t targ = *arg;
		targ.expr = expr;
		if(further_value_sets(&targ, expr, sets, cols)) return 1;
		if(expr->expr_type != A1TC_REFERENCE || !ref || !ref->comp_count
		   || ref->components[ref->comp_count - 1].name[0] == '&')
			return 0;
		if(written_value_field(arg, expr)) {
			asn1c_ioc_table_and_objset_t tao =
				member_own_table(&targ, expr);
			if(tao.ioct && member_key_column(&targ, expr, &tao) >= 0
			   && table_check_holder(&targ, expr))
				return 1;
		}
		expr = WITH_MODULE_NAMESPACE(expr->module, expr_ns,
			asn1f_lookup_symbol_ex(arg->asn, expr_ns, expr, ref));
	}
	return 0;
}

/*
 * Random filling draws a value from the object set of its table constraint.
 * An extensible set limits nothing: when the type or one which it names has a
 * further set, which is not extensible, *tao and *column become its.
 */
static void
draw_from_closed_set(arg_t *arg, asn1p_expr_t *expr,
		     asn1c_ioc_table_and_objset_t *tao, ssize_t *column) {
	int depth;

	if(!tao->ioct || !tao->ioct->extensible) return;
	for(depth = 0; expr && depth < 32; depth++) {
		asn1p_expr_t *sets[FURTHER_MAX];
		ssize_t cols[FURTHER_MAX];
		const asn1p_ref_t *ref = expr->reference;
		arg_t targ = *arg;
		targ.expr = expr;
		if(further_value_sets(&targ, expr, sets, cols)) {
			tao->objset = sets[0];
			tao->ioct = sets[0]->ioc_table;
			*column = cols[0];
			return;
		}
		if(expr->expr_type != A1TC_REFERENCE || !ref || !ref->comp_count
		   || ref->components[ref->comp_count - 1].name[0] == '&')
			return;
		expr = WITH_MODULE_NAMESPACE(expr->module, expr_ns,
			asn1f_lookup_symbol_ex(arg->asn, expr_ns, expr, ref));
	}
}

/*
 * X.680 14.1: "P{...}" is a ParameterizedType, neither a typereference nor
 * an ExternalTypeReference, so X.680 26.10 and X.681 14.12 name the XML
 * element of its values by the xmlasn1typename of the built-in type
 * (X.680 12.36, Table 4).  Of a class field type that is the name of the
 * "Type" written in the class (X.681 14.10), of an open type OPEN_TYPE
 * (14.11).  NULL: there is none (ANY).
 */
static const char *
builtin_xml_name(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_expr_type_e type;
	const char *name;
	int depth;
	int n;

	for(depth = 0; depth < 64; depth++) {
		const asn1p_ref_t *ref = expr->reference;
		asn1p_expr_t *next;

		if(expr->expr_type != A1TC_REFERENCE || !ref || !ref->comp_count
		   || expr->selection)
			break;
		if(ref->components[ref->comp_count - 1].name[0] == '&') {
			if(asn1c_is_open_value(arg, expr)) return "OPEN_TYPE";
			next = WITH_MODULE_NAMESPACE(expr->module, expr_ns,
				asn1f_class_access_ex(arg->asn, expr->module,
					expr_ns, expr, expr->rhs_pspecs, ref));
			if(next && next->expr_type == A1TC_REFERENCE
			   && !next->rhs_pspecs && next->reference
			   && next->reference->comp_count) {
				ref = next->reference;
				name = ref->components[ref->comp_count - 1].name;
				if(name[0] != '&') return name;
			}
		} else {
			next = WITH_MODULE_NAMESPACE(expr->module, expr_ns,
				asn1f_lookup_symbol_ex(arg->asn, expr_ns, expr,
						       ref));
		}
		if(!next || next == expr) break;
		expr = next;
	}

	type = expr->expr_type;
	if(type == A1TC_REFERENCE) type = expr_get_type(arg, expr);
	if(skeleton_sequence(type, &n)) return "SEQUENCE";
	if(type == ASN_CONSTR_OPEN_TYPE) return "OPEN_TYPE";
	if(type == A1TC_INVALID || type == ASN_TYPE_ANY) return NULL;
	name = ASN_EXPR_TYPE2STR(type);
	return name ? asn1c_make_identifier(0, 0, name, 0) : NULL;
}

/* Is this the type made for "P{...}", not one inside it? */
static int
is_instance_type(arg_t *arg, const asn1p_expr_t *expr) {
	return expr->spec_index >= 0 && !expr->parent_expr
		&& asn1c_instance_template(arg, expr) != NULL;
}

/*
 * The XML name of the copy of a class field's type which stands for "P{...}":
 * that of the "Type" written in the class (X.681 14.10).
 */
static const char *
instance_field_xml_name(arg_t *arg, asn1p_expr_t *expr) {
	const asn1p_ref_t *ref = expr->reference;

	if(expr->expr_type == A1TC_REFERENCE && !expr->rhs_pspecs && ref
	   && ref->comp_count
	   && ref->components[ref->comp_count - 1].name[0] != '&')
		return ref->components[ref->comp_count - 1].name;
	return builtin_xml_name(arg, expr);
}

/*
 * Is the type written here "P{...}"?  An element may keep actual parameters
 * of the template around it without being so.
 */
static int
writes_instance(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_expr_t *named;

	if(!expr->rhs_pspecs || !expr->reference) return 0;
	named = WITH_MODULE_NAMESPACE(expr->module, expr_ns,
		asn1f_lookup_symbol_ex(arg->asn, expr_ns, expr, expr->reference));
	return named && (named->lhs_params
			 || asn1c_instance_template(arg, named));
}

/*
 * X.680 26.10: the name of an element of a list in XML is the typereference
 * below the tags and constraints, or else that of the built-in type.  The
 * names which the compiler gives to actual parameters are neither.
 * NULL: the type has a name of its own.
 */
static const char *
actual_xml_name(arg_t *arg, asn1p_expr_t *expr) {
	const char *name = NULL;
	int depth;

	for(depth = 0; depth < 64 && expr && expr->_actual; depth++) {
		const asn1p_ref_t *ref = expr->reference;

		if(expr->expr_type != A1TC_REFERENCE) {
			int n;
			if(skeleton_sequence(expr->expr_type, &n))
				return "SEQUENCE";
			name = ASN_EXPR_TYPE2STR(expr->expr_type);
			return name ? asn1c_make_identifier(0, 0, name, 0) : NULL;
		}
		/* a dummy for which "P{...}" was given (X.680 14.1) */
		if(writes_instance(arg, expr))
			return builtin_xml_name(arg, expr);
		if(!ref || !ref->comp_count) return NULL;
		name = ref->components[ref->comp_count - 1].name;
		if(name[0] == '&' || !ref->module) return NULL;
		expr = genhash_get(ref->module->members_hash, name);
	}
	return name;
}

static int
emit_type_DEF(arg_t *arg, asn1p_expr_t *expr, enum tvm_compat tv_mode, int tags_count, int all_tags_count, int elements_count, enum etd_spec spec) {
	asn1p_expr_t *terminal;
	int using_type_name = 0;
	char *expr_id = strdup(MKID(expr));
	char *p = expr_id;
	char *p2 = (char *)0;
	asn1c_ioc_table_and_objset_t draw_tao = { 0, 0, 0 };
	ssize_t draw_column = -1;
	int draw_key = 0;
	char inner_wrap[120];
	char inner_desc[120];

	terminal = asn1f_find_terminal_type_ex(arg->asn, arg->ns, expr);
	/* The members and specifics of these types are in their skeletons */
	int skel_elements;
	const char *skel = skeleton_sequence(
		(terminal ? terminal : expr)->expr_type, &skel_elements);
	asn1c_predefined_t predefined;
	unsigned is_predefined = skel
		? predefined_identification(arg, expr, &predefined) : 0;

	/*
	 * A SEQUENCE, SET, CHOICE, SEQUENCE OF or SET OF with WITH COMPONENT(S)
	 * written in its own constraint (X.680 51.8): its constraint function
	 * checks them before it does what the skeleton's does.
	 */
	inner_wrap[0] = '\0';
	if(!(arg->flags & A1C_NO_CONSTRAINTS) && expr->combined_constraints
	   && (expr->expr_type == ASN_CONSTR_SEQUENCE
	       || expr->expr_type == ASN_CONSTR_SET
	       || expr->expr_type == ASN_CONSTR_CHOICE
	       || expr->expr_type == ASN_CONSTR_SEQUENCE_OF
	       || expr->expr_type == ASN_CONSTR_SET_OF)) {
		char base[120];
		const char *iw;
		snprintf(base, sizeof(base), "%s_constraint",
			 asn1c_type_name(arg, arg->expr, TNF_SAFE));
		iw = asn1c_inner_emit(arg, expr, base);
		if(iw) snprintf(inner_wrap, sizeof(inner_wrap), "%s", iw);
	}

	/* A constructed type over a value set field: the check of the
	 * skeleton, then the value sets of the rows */
	char *vset_wrap = NULL;
	if(expr == table_vset_expr && (expr->expr_type & ASN_CONSTR_MASK)) {
		int saved_target = arg->target->target;
		char *set = asn1c_strprintf("asn_VST_%s", expr_id);
		char *base = name_copy(inner_wrap[0] ? inner_wrap
			: asn1c_type_name(arg, arg->expr, TNF_SAFE));
		REDIR(OT_CODE);
		if(!set || !base || emit_vset_check(arg, table_vset_origin, set,
				&table_vset_tao, table_vset_column)) {
			free(set);
			free(base);
			free(expr_id);
			return -1;
		}
		vset_wrap = asn1c_strprintf("%s_constraint", set);
		if(!vset_wrap) {
			free(set);
			free(base);
			free(expr_id);
			return -1;
		}
		OUT("static int\n");
		emit_vset_rows_check(arg, set, base,
			inner_wrap[0] ? "" : "_constraint", set,
			&table_vset_tao);
		REDIR(saved_target);
		free(set);
		free(base);
	}

	/* The same checks alone, for random filling (see asn_random_fill.c) */
	inner_desc[0] = '\0';
	if(!(arg->flags & A1C_NO_CONSTRAINTS) && expr->combined_constraints) {
		const char *nm = asn1c_inner_name(arg, expr);
		if(!nm && expr->expr_type == A1TC_REFERENCE)
			nm = asn1c_inner_emit_fill(arg, expr);
		if(nm) snprintf(inner_desc, sizeof(inner_desc), "%s", nm);
	}

	/* (a copy of a type: the lists are those of the type) */
	int several = !arg->embed && type_has_several_sets(arg,
		expr == tables_clone ? (asn1p_expr_t *)(uintptr_t)tables_origin
				     : expr);
	if(several) {
		int saved_target = arg->target->target;
		REDIR(OT_CODE);
		OUT("static const asn_table_check_t asn_TC_type_%s_%d[] = {\n",
			expr_id, expr->_type_unique_index);
		OUT("\t{ 0, 0, 0, 0, 0, 0 }\n");
		OUT("};\n");
		REDIR(saved_target);
	}

	if(emit_member_OER_constraints(arg, expr, "type"))
		return -1;

	if(emit_member_PER_constraints(arg, expr, "type"))
		return -1;

	if(emit_member_JER_constraints(arg, expr, "type"))
		return -1;

	if(!arg->embed && expr == table_draw_expr) {
		draw_tao = table_draw_tao;
		draw_column = table_draw_column;
		draw_key = 1;
	} else if(!arg->embed && written_value_field(arg, expr)
		  && (draw_tao = member_own_table(arg, expr)).ioct
		  && (draw_column = member_draw_column(arg, expr,
						       &draw_tao)) >= 0) {
		/* T ::= Top ({S}): drawn from the rows as a member is */
		int saved_target = arg->target->target;
		if(!column_is_value_set(draw_tao.ioct, draw_column)
		   && emit_ioc_table(arg, expr, draw_tao)) {
			free(expr_id);
			return -1;
		}
		REDIR(saved_target);
		draw_key = 1;
	} else if(!arg->embed
		  && table_draw_holder(arg, expr, &draw_tao, &draw_column)) {
		/* an alias of such a type (Alias ::= Top) draws from the same
		 * column of the same set; its file has the table too */
		int saved_target = arg->target->target;
		if(!column_is_value_set(draw_tao.ioct, draw_column)
		   && emit_ioc_table(arg, expr, draw_tao)) {
			free(expr_id);
			return -1;
		}
		REDIR(saved_target);
		draw_key = 1;
	}
	asn1p_expr_t *first_set = 0;
	ssize_t first_column = 0;
	if(draw_key && draw_tao.ioct && draw_tao.ioct->extensible) {
		int saved_target = arg->target->target;
		asn1p_expr_t *was = draw_tao.objset;
		ssize_t was_column = draw_column;
		draw_from_closed_set(arg,
			expr == tables_clone
				? (asn1p_expr_t *)(uintptr_t)tables_origin : expr,
			&draw_tao, &draw_column);
		if(draw_tao.objset != was) {
			first_set = was;
			first_column = was_column;
		}
		if(!column_is_value_set(draw_tao.ioct, draw_column)
		   && emit_ioc_table(arg, expr, draw_tao)) {
			free(expr_id);
			return -1;
		}
		REDIR(saved_target);
	}
	if(draw_key) {
		/* MKID() returns the same buffer each time */
		char *tname = name_copy(MKID(expr));
		char *sname = name_copy(MKID(draw_tao.objset));
		const char *tsfx = asn1c_ioc_table_suffix(
			arg, draw_tao.objset, draw_column, expr);
		if(column_is_value_set(draw_tao.ioct, draw_column)) {
			char *kname = asn1c_strprintf("type_%s", tname);
			assert(kname);
			emit_value_set_samples(arg, expr, kname,
				expr->_type_unique_index,
				!draw_tao.ioct->extensible, &draw_tao, draw_column);
			free(kname);
		} else {
			OUT("static const asn_ioc_key_t asn_IOK_type_%s_%d = { asn_IOS_%s_%d%s, %zd };\n",
				tname, expr->_type_unique_index, sname,
				draw_tao.objset->_type_unique_index, tsfx,
				draw_column);
		}
		OUT("\n");
		if(several && first_set) {
			OUT("static const asn_ioc_key_t asn_IOK_type_%s_%d_first"
				" = { asn_IOS_%s_%d, %zd };\n", tname,
				expr->_type_unique_index, MKID(first_set),
				first_set->_type_unique_index, first_column);
			OUT("\n");
		}
	}

	if(several) {
		char *tname = name_copy(MKID(expr));
		OUT("static const asn_table_key_t asn_TK_type_%s_%d = "
			"{ { 0, 0 }, ", tname, expr->_type_unique_index);
		if(draw_key)
			OUT("&asn_IOK_type_%s_%d", tname,
				expr->_type_unique_index);
		else
			OUT("0");
		OUT(", asn_TC_type_%s_%d, ", tname, expr->_type_unique_index);
		if(first_set)
			OUT("&asn_IOK_type_%s_%d_first };\n", tname,
				expr->_type_unique_index);
		else
			OUT("0 };\n");
		OUT("\n");
		free(tname);
	}

	if(is_predefined)
		emit_predefined_specifics(arg, &predefined, skel, expr_id,
			expr->_type_unique_index);

	/*
	 * A type written in place which has other member tables has a
	 * descriptor for each of them.
	 */
	int variants = 0;
	if((expr->expr_type & ASN_CONSTR_MASK) && expr->real_variants) {
		if(emit_real_tables(arg, expr)) {
			free(vset_wrap);
	free(expr_id);
			return -1;
		}
		if(arg->embed)
			variants = ((real_tables_t *)expr->real_variants)->count;
	}
	/* The table of another type which this reference uses */
	if(expr->expr_type == A1TC_REFERENCE && expr->real_variant) {
		OUT("extern asn_TYPE_member_t asn_MBR_%s_%d_v%d[];\n",
			MKID(terminal), terminal->_type_unique_index,
			expr->real_variant);
		/* and the specifics with its textual table */
		if(seq_has_tail_roots(terminal))
			OUT("extern asn_SEQUENCE_tail_specifics_t "
				"asn_SPC_%s_specs_%d_v%d;\n",
				c_expr_name(arg, terminal).part_name,
				terminal->_type_unique_index,
				expr->real_variant);
	}

	char *expr_name = p;
	char *expr_id_name = expr_id;
	for(int variant = 0; variant <= variants; variant++) {
	p = expr_name;
	p2 = 0;
	expr_id = expr_id_name;
	using_type_name = 0;

	if(HIDE_INNER_DEFS)
		OUT("static /* Use -fall-defs-global to expose */\n");
	OUT("asn_TYPE_descriptor_t asn_DEF_%s", p);
    if(arg->embed)
        OUT("_%d", expr->_type_unique_index);
    if(variant)
        OUT("_v%d", variant);
    OUT(" = {\n");
	INDENT(+1);

		if(expr->_anonymous_type || is_object_cell_type(expr)) {
			if(expr->expr_type == A1TC_REFERENCE && expr->reference
			   && expr->reference->comp_count) {
				/* an element that names a type (a BIT STRING with
				 * named bits and a size of its own): the XER tag
				 * and the name are those of the type it names */
				p = strdup(expr->reference->components[
					expr->reference->comp_count - 1].name);
				OUT("\"%s\",\n", p?p:"");
				const char *xn = writes_instance(arg, expr)
					? builtin_xml_name(arg, expr) : NULL;
				if(!xn) xn = p ? p : "";
				OUT("\"%s%s\",\n", xml_name_prefix(xn), xn);
			} else {
				p = strdup(ASN_EXPR_TYPE2STR(expr->expr_type));
				OUT("\"%s\",\n", p?p:"");
				/* X.680 12.36: the XML name of EXTERNAL,
				 * EMBEDDED PDV and CHARACTER STRING */
				int n;
				OUT("\"%s\",\n",
					skeleton_sequence(expr->expr_type, &n)
					? "SEQUENCE"
					: p ? asn1c_make_identifier(0, 0, p, 0) : "");
			}
		} else {
			const char *tn = open_type_alt_type_name(expr);
			const char *xn = (expr->_mark & TM_INSTANCE_FIELD)
				? instance_field_xml_name(arg, expr)
				: is_instance_type(arg, expr)
					? builtin_xml_name(arg, expr)
					: actual_xml_name(arg, expr);
			OUT("\"%s\",\n", tn);
			if(!xn) xn = tn;
			OUT("\"%s%s\",\n", xml_name_prefix(xn), xn);
		}

		if(expr->expr_type & ASN_CONSTR_MASK) {
			using_type_name = 1;
			p = strdup(asn1c_type_name(arg, arg->expr, TNF_SAFE));
		} else {
			if (asn1c_is_open_value_type(arg, expr)) {
				p2 = strdup("OPEN_TYPE_value");
			} else if (expr->expr_type == A1TC_REFERENCE) {
				p2 = strdup(named_type_skeleton(arg, expr, terminal));
			} else {
				p2 = strdup(asn1c_type_name(arg, expr, TNF_SAFE));
			}
			p = strdup(expr_id);
		}
		if (!p2)
			p2 = strdup(p);

        if(is_predefined) {
            OUT("&asn_OP_PDV_predefined,\n");
        } else
        OUT("&asn_OP_%s%s,\n", p2,
            (sequence_with_tail_roots
             || (expr->expr_type == A1TC_REFERENCE && terminal
                 && seq_has_tail_roots(terminal)))
                ? "_TAIL" : "");

		if(tags_count) {
			OUT("asn_DEF_%s_tags_%d,\n",
				expr_id, expr->_type_unique_index);
			OUT("sizeof(asn_DEF_%s_tags_%d)\n",
				expr_id, expr->_type_unique_index);
			OUT("\t/sizeof(asn_DEF_%s_tags_%d[0])",
				expr_id, expr->_type_unique_index);
			if(tv_mode == _TVM_SUBSET
			&& tags_count != all_tags_count)
				OUT(" - %d", all_tags_count - tags_count);
			OUT(", /* %d */\n", tags_count);
		} else {
			OUT("0,\t/* No effective tags (pointer) */\n");
			OUT("0,\t/* No effective tags (count) */\n");
		}

		if(all_tags_count && tv_mode == _TVM_DIFFERENT) {
			OUT("asn_DEF_%s_all_tags_%d,\n",
				expr_id, expr->_type_unique_index);
			OUT("sizeof(asn_DEF_%s_all_tags_%d)\n",
				expr_id, expr->_type_unique_index);
			OUT("\t/sizeof(asn_DEF_%s_all_tags_%d[0]), /* %d */\n",
				expr_id, expr->_type_unique_index, all_tags_count);
		} else if(all_tags_count) {
			OUT("asn_DEF_%s_tags_%d,\t/* Same as above */\n",
				expr_id, expr->_type_unique_index);
			OUT("sizeof(asn_DEF_%s_tags_%d)\n",
				expr_id, expr->_type_unique_index);
			OUT("\t/sizeof(asn_DEF_%s_tags_%d[0]), /* %d */\n",
				expr_id, expr->_type_unique_index, all_tags_count);
		} else {
			OUT("0,\t/* No tags (pointer) */\n");
			OUT("0,\t/* No tags (count) */\n");
		}

        /*
         * The same test as emit_member_OER_constraints() and
         * emit_member_PER_constraints(), which decide by the terminal
         * type: an alias of an ENUMERATED or a CHOICE (ChA ::= Ch) has
         * constraints of its own (the enumerators, the alternatives).
         */
        asn1p_expr_type_e etype = expr_get_type(arg, expr);
        asn1p_expr_type_e per_etype = expr_get_PER_type(arg, expr);
		OUT("{ ");
		if(arg->flags & A1C_GEN_OER) {
			if(expr->combined_constraints
            || etype == ASN_BASIC_ENUMERATED
            || etype == ASN_CONSTR_CHOICE) {
				OUT("&asn_OER_type_%s_constr_%d",
					expr_id, expr->_type_unique_index);
			} else {
				OUT("0");
			}
		} else {
			OUT("0");
		}
        OUT(", ");

		if(arg->flags & A1C_GEN_PER) {
            if(expr->combined_constraints
               || etype == ASN_BASIC_ENUMERATED
               || etype == ASN_CONSTR_CHOICE
               || (per_etype & ASN_STRING_KM_MASK)) {
                OUT("&asn_PER_type_%s_constr_%d",
					expr_id, expr->_type_unique_index);
			} else {
				OUT("0");
			}
		} else {
			OUT("0");
		}
		OUT(", ");
#define FUNCREF(foo)                              \
    do {                                          \
        OUT("%s", p);                             \
        if(arg->embed && !using_type_name)        \
            OUT("_%d", expr->_type_unique_index); \
        OUT("_" #foo "");                         \
    } while(0)

#define FUNCREF2(foo)  \
    do {               \
        OUT("%s", p2); \
        OUT("_" #foo); \
    } while(0)

        if (arg->flags & A1C_NO_CONSTRAINTS) {
			OUT("0");
		} else if(vset_wrap) {
			OUT("%s", vset_wrap);
		} else {
			if (is_predefined && !expr->combined_constraints)
				OUT("PDV_predefined_constraint");
			else if (!expr->combined_constraints)
				FUNCREF2(constraint);
			else if(inner_wrap[0])
				OUT("%s", inner_wrap);
			else
				FUNCREF(constraint);
		}
        OUT(", ");
        if(jer_fixed_bit_string_size(arg, expr, 0)
           || jer_real_base_flag(arg, expr) || asn1c_real_base10(arg, expr)
           || jer_has_contents(arg, expr)
           || jer_has_type_override(arg, expr)) {
            OUT("&asn_JER_type_%s_constr_%d",
                expr_id, expr->_type_unique_index);
        } else {
            OUT("0");
        }
        if(several) {
            OUT(", ");
            if(C99_MODE) OUT(".ioc_key = ");
            OUT("&asn_TK_type_%s_%d.none", expr_id, expr->_type_unique_index);
        } else if(draw_key) {
            OUT(", ");
            if(C99_MODE) OUT(".ioc_key = ");
            OUT("&asn_IOK_type_%s_%d", expr_id, expr->_type_unique_index);
        } else if(!C99_MODE) {
            OUT(", 0");
        }
        if(inner_desc[0]) {
            OUT(", ");
            if(C99_MODE) OUT(".inner_constraints = ");
            OUT("%s", inner_desc);
        } else if(!C99_MODE) {
            OUT(", 0");
        }
        OUT(" },\n");

        if(p != expr_name)
            free(p);
        p = NULL;
        free(p2);
        p2 = NULL;
        expr_id = NULL;

		if(skel) {
			OUT("asn_MBR_%s,\n", skel);
			OUT("%d,\t/* Elements count */\n", skel_elements);
		} else if(elements_count ||
			((expr->expr_type == A1TC_REFERENCE) &&
				(terminal->expr_type & ASN_CONSTR_MASK) &&
				expr_elements_count(arg, terminal))) {

			if (expr->expr_type == A1TC_REFERENCE) {
				/* the tables of a type written in a class are
				 * those of the defined type made from it */
				asn1p_expr_t *named =
					asn1c_class_field_type(arg, expr);
				OUT("asn_MBR_%s_%d",
				    MKID(named ? named : terminal),
				    terminal->_type_unique_index);
				if(expr->real_variant)
					OUT("_v%d", expr->real_variant);
				OUT(",\n");

				if(terminal->expr_type == ASN_CONSTR_SEQUENCE_OF
				|| terminal->expr_type == ASN_CONSTR_SET_OF) {
					OUT("%d,\t/* Single element */\n",
						expr_elements_count(arg, terminal));
					assert(expr_elements_count(arg, terminal) == 1);
				} else {
					OUT("%d,\t/* Elements count */\n",
						expr_elements_count(arg, terminal));
				}
			} else {
                OUT("asn_MBR_%s_%d", c_name(arg).part_name,
                    expr->_type_unique_index);
                if(variant)
                    OUT("_v%d", variant);
                OUT(",\n");

                if(expr->expr_type == ASN_CONSTR_SEQUENCE_OF
				|| expr->expr_type == ASN_CONSTR_SET_OF) {
					OUT("%d,\t/* Single element */\n",
						elements_count);
					assert(elements_count == 1);
				} else {
					OUT("%d,\t/* Elements count */\n",
						elements_count);
				}
			}
		} else {
			if(expr_elements_count(arg, expr))
				OUT("0, 0,\t/* Defined elsewhere */\n");
			else
				OUT("0, 0,\t/* No members */\n");
		}

		if(is_predefined) {
			char *sname = strdup(MKID(expr));
			OUT("&asn_SPC_%s_predefined_%d.spec\t/* Additional specs */\n",
				sname, expr->_type_unique_index);
			free(sname);
		} else if(asn1c_is_open_value_type(arg, expr)) {
			OUT("0\t/* No specifics */\n");
		} else if(skel) {
			OUT("&asn_SPC_%s_specs\t/* Additional specs */\n", skel);
		} else switch(spec) {
		case ETD_NO_SPECIFICS:
			if ((expr->expr_type == A1TC_REFERENCE) &&
				((terminal->expr_type & ASN_CONSTR_MASK) ||
				(terminal->expr_type == ASN_BASIC_ENUMERATED) ||
				((terminal->expr_type == ASN_BASIC_INTEGER) &&
				(asn1c_type_fits_long(arg, expr) == FL_FITS_UNSIGN)))) {
                /* a type written in a class has the specifics of the
                 * defined type made from it */
                asn1p_expr_t *named = asn1c_class_field_type(arg, expr);
                OUT("&asn_SPC_%s_specs_%d",
                    named ? MKID(named)
                          : c_expr_name(arg, terminal).part_name,
                    terminal->_type_unique_index);
                if(expr->real_variant && seq_has_tail_roots(terminal))
                    OUT("_v%d.spec", expr->real_variant);
                OUT("\t/* Additional specs */\n");
            } else if (asn1c_bit_string_has_named_bits(expr)
                       || ((expr->expr_type == A1TC_REFERENCE)
                           && asn1c_bit_string_has_named_bits(terminal))) {
                /* X.680 22.7: trailing 0 bits are not significant */
                OUT("&asn_SPC_BIT_STRING_named_specs\t/* Additional specs */\n");
            } else if ((expr->expr_type == ASN_TYPE_ANY) ||
					(expr->expr_type == ASN_BASIC_BIT_STRING) ||
					(expr->expr_type == ASN_STRING_BMPString) ||
					(expr->expr_type == ASN_BASIC_OCTET_STRING) ||
					(expr->expr_type == ASN_STRING_UniversalString)) {
                OUT("&asn_SPC_%s_specs\t/* Additional specs */\n",
                    c_name(arg).type.part_name);
            } else if ((expr->expr_type == A1TC_REFERENCE) &&
					((terminal->expr_type == ASN_TYPE_ANY) ||
					(terminal->expr_type == ASN_BASIC_BIT_STRING) ||
					(terminal->expr_type == ASN_STRING_BMPString) ||
					(terminal->expr_type == ASN_BASIC_OCTET_STRING) ||
					(terminal->expr_type == ASN_STRING_UniversalString))) {
                /* a type written in a class has no identifier, and
                 * c_expr_name() would claim the name "Member" for it */
                OUT("&asn_SPC_%s_specs\t/* Additional specs */\n",
                    terminal->Identifier
                        ? c_expr_name(arg, terminal).type.part_name
                        : asn1c_type_name(arg, terminal, TNF_SAFE));
            } else {
				OUT("0\t/* No specifics */\n");
			}
			break;
		case ETD_HAS_SPECIFICS:
			OUT("&asn_SPC_%s_specs_%d",
				c_name(arg).part_name, expr->_type_unique_index);
			if(variant && sequence_with_tail_roots)
				OUT("_v%d.spec", variant);
			OUT("\t/* Additional specs */\n");
		}
	INDENT(-1);
	OUT("};\n");
	OUT("\n");
	}
	free(expr_id_name);

	return 0;
}

static int
expr_as_xmlvaluelist(arg_t *arg, asn1p_expr_t *expr) {
	/*
	 * X.680, 25.5, Table 5
	 */
	switch(expr_get_type(arg, expr)) {
	case ASN_BASIC_BOOLEAN:
	case ASN_BASIC_ENUMERATED:
	case ASN_BASIC_NULL:
		return 1;
	case ASN_CONSTR_CHOICE:
		return 2;
	default:
		return 0;
	}
}

static int
out_name_chain(arg_t *arg, enum onc_flags onc_flags) {
	asn1p_expr_t *expr = arg->expr;
	const char *id;

	if((arg->flags & A1C_COMPOUND_NAMES
	   || onc_flags & ONC_force_compound_name
	   || (0 && arg->embed /* Not yet */))
	&& ((expr->expr_type & ASN_CONSTR_MASK)
	   || expr->expr_type == ASN_BASIC_ENUMERATED
	   || ((expr->expr_type == ASN_BASIC_INTEGER
	   	|| expr->expr_type == ASN_BASIC_BIT_STRING)
		&& expr_elements_count(arg, expr))
	   )
	&& expr->parent_expr) {

		arg_t tmparg = *arg;

		tmparg.expr = expr->parent_expr;
		if(0) tmparg.flags &= ~A1C_COMPOUND_NAMES;

		out_name_chain(&tmparg, onc_flags);

		if(expr->parent_expr->Identifier) OUT("__");	/* a separator between id components */

		/* Fall through */
	}

	if(onc_flags & ONC_avoid_keywords)
		id = MKID_safe(expr);
	else
		id = MKID(expr);
	OUT("%s", id);

	return 0;
}

static int
emit_include_dependencies(arg_t *arg) {
	asn1p_expr_t *expr = arg->expr;
	asn1p_expr_t *memb;

	/* Avoid recursive definitions. */
	TQ_FOR(memb, &(expr->members), next) {
		expr_break_recursion(arg, memb);
	}

	TQ_FOR(memb, &(expr->members), next) {

		if(memb->marker.flags & (EM_INDIRECT | EM_UNRECURSE)) {
			if(terminal_structable(arg, memb)) {
				int saved_target = arg->target->target;
				if(saved_target != OT_FWD_DECLS) {
					REDIR(OT_FWD_DECLS);
					OUT("%s;\n",
						asn1c_type_name(arg, memb, TNF_RSAFE));
				}
				REDIR(saved_target);
			}
		}

		if((!(memb->expr_type & ASN_CONSTR_MASK)
			&& memb->expr_type > ASN_CONSTR_MASK)
		|| memb->meta_type == AMT_TYPEREF) {
			GEN_POS_INCLUDE_BASE((memb->marker.flags & EM_UNRECURSE) ?
					OT_POST_INCLUDE : OT_INCLUDES, memb);
		}
	}

	return 0;
}

/*
 * The instances of one parameterized type are written to one file pair. A
 * header includes the header of a type that it holds by value before its own
 * text, and that of a type that it holds by a pointer after it, so a cycle of
 * files (P1 holds P2{..}, P2 holds P3{..}, P3 refers to P1{INTEGER}) needs a
 * pointer where the cycle of the instances (which the recursion walk sees)
 * has none: P2.h includes P3.h, which includes P1.h, which needs the type
 * of P2.h before it is defined. A member that a type in the same file cycle
 * follows by value gets a pointer: every file of the cycle that keeps a
 * by-value member leaves only one by-value step, whose header is complete
 * when the next file is entered.
 */
struct pcyc_walk {
	const asn1p_expr_t *file;
	genhash_t *seen[2];	/* the types visited, by a path with a pointer */
};

static int
pcyc_same_file(const asn1p_expr_t *a, const asn1p_expr_t *b) {
	return !a->parent_expr && !b->parent_expr && a->module == b->module
	       && a->Identifier && b->Identifier
	       && strcmp(a->Identifier, b->Identifier) == 0;
}

/* Is the member `m` of `container` held by value (not a pointer)? */
static int
pcyc_by_value(arg_t *arg, asn1p_expr_t *container, asn1p_expr_t *m) {
	arg_t tmp = *arg;
	tmp.expr = container;
	if(m->marker.flags & (EM_OPTIONAL | EM_INDIRECT | EM_UNRECURSE
			      | EM_DEFAULT))
		return 0;
	if(container->expr_type == ASN_CONSTR_SET_OF
	   || container->expr_type == ASN_CONSTR_SEQUENCE_OF)
		return 0;
	if(m->expr_type != A1TC_REFERENCE && m->meta_type != AMT_TYPEREF)
		return 0;
	if(!terminal_structable(&tmp, m)) return 0;
	if((arg->flags & A1C_INDIRECT_CHOICE)
	   && container->expr_type == ASN_CONSTR_CHOICE
	   && (expr_get_type(&tmp, m) & ASN_CONSTR_MASK))
		return 0;
	return expr_defined_recursively(&tmp, m) == 0;
}

/*
 * Does `e` (a type, or a type inside it) refer to a type of the file by a
 * path that holds a type by a pointer (`viaptr`, or a step of the path)? A
 * ring of headers that use each other by value only is merged into one
 * header (asn1c_save.c): it needs no pointer.
 */
static int
pcyc_reaches(arg_t *arg, asn1p_expr_t *e, int viaptr, struct pcyc_walk *w) {
	asn1p_expr_t *m, *t;
	arg_t tmp = *arg;
	genhash_t *seen = w->seen[viaptr ? 1 : 0];
	if(genhash_get(seen, e)) return 0;
	if(genhash_add(seen, e, e) < 0) return 0;
	if(viaptr && pcyc_same_file(e, w->file)) return 1;
	TQ_FOR(m, &(e->members), next) {
		int p = viaptr;
		if(m->expr_type == A1TC_REFERENCE && !pcyc_by_value(arg, e, m))
			p = 1;
		if(pcyc_reaches(arg, m, p, w)) return 1;
	}
	tmp.expr = e;
	t = e->parent_expr ? terminal_structable(&tmp, e) : NULL;
	if(t && t != e && pcyc_reaches(arg, t, viaptr, w)) return 1;
	return 0;
}

/* Does a type held by value inside `container` (a type, or a type written
 * inside it) refer to a type of the file? */
static int
pcyc_value_reaches(arg_t *arg, asn1p_expr_t *container,
		   struct pcyc_walk *w) {
	asn1p_expr_t *m;
	TQ_FOR(m, &(container->members), next) {
		asn1p_expr_t *z;
		arg_t tmp = *arg;
		if(m->expr_type & ASN_CONSTR_MASK) {
			if(pcyc_value_reaches(arg, m, w)) return 1;
			continue;
		}
		if(!pcyc_by_value(arg, container, m)) continue;
		tmp.expr = m;
		z = terminal_structable(&tmp, m);
		if(z && pcyc_reaches(arg, z, 0, w)) return 1;
	}
	return 0;
}

static int
expr_param_cycle(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_expr_t *terminal, *topmost;
	struct pcyc_walk w;
	arg_t tmp = *arg;
	int ret = 0;

	if(!expr->parent_expr || expr->expr_type != A1TC_REFERENCE) return 0;
	if(!pcyc_by_value(arg, arg->expr, expr)) return 0;
	tmp.expr = expr;
	terminal = terminal_structable(&tmp, expr);
	if(!terminal) return 0;
	for(topmost = expr; topmost->parent_expr; )
		topmost = topmost->parent_expr;
	if(terminal->spec_index == -1 && topmost->spec_index == -1) return 0;
	if(pcyc_same_file(terminal, topmost)) return 0;
	w.file = topmost;
	w.seen[0] = genhash_new(cmpf_void, hashf_void, NULL, NULL);
	w.seen[1] = genhash_new(cmpf_void, hashf_void, NULL, NULL);
	if(w.seen[0] && w.seen[1])
		ret = pcyc_value_reaches(arg, terminal, &w);
	if(w.seen[0]) genhash_destroy(w.seen[0]);
	if(w.seen[1]) genhash_destroy(w.seen[1]);
	return ret;
}

/*
 * Check if it is better to make this type indirectly accessed via
 * a pointer.
 * This may be the case for the following recursive definition:
 * Type ::= CHOICE { member Type };
 */
static int
expr_break_recursion(arg_t *arg, asn1p_expr_t *expr) {
	int ret;

	if(expr->marker.flags & EM_UNRECURSE)
		return 1;	/* Already broken */

	/* -findirect-choice compiles members of CHOICE as indirect pointers */
	if((arg->flags & A1C_INDIRECT_CHOICE)
	 && arg->expr->expr_type == ASN_CONSTR_CHOICE
	 && (expr_get_type(arg, expr) & ASN_CONSTR_MASK)
	) {
		/* Break cross-reference */
		expr->marker.flags |= EM_INDIRECT | EM_UNRECURSE;
		return 1;
	}

	if((expr->marker.flags & EM_INDIRECT)
	|| arg->expr->expr_type == ASN_CONSTR_SET_OF
	|| arg->expr->expr_type == ASN_CONSTR_SEQUENCE_OF) {
		if(terminal_structable(arg, expr)) {
			expr->marker.flags |= EM_UNRECURSE;

			if(arg->expr->expr_type == ASN_CONSTR_SET_OF
			|| arg->expr->expr_type == ASN_CONSTR_SEQUENCE_OF) {
				/* Don't put EM_INDIRECT even if recursion */
				return 1;
			}

			/* Fall through */
		}
	}

	/* Look for recursive back-references */
	ret = expr_defined_recursively(arg, expr);
	if(ret == 0 && expr_param_cycle(arg, expr)) ret = 1;
	switch(ret) {
	case 2: /* Explicitly break the recursion */
	case 1: /* Use safer typing */
		expr->marker.flags |= EM_INDIRECT;
		expr->marker.flags |= EM_UNRECURSE;
		break;
	}

	return 0;
}

/*
 * Check if the type can be represented using simple `struct TYPE`.
 */
static asn1p_expr_t *
terminal_structable(arg_t *arg, asn1p_expr_t *expr) {
    asn1p_expr_t *terminal =
        asn1f_find_terminal_type_ex(arg->asn, arg->ns, expr);
    if(terminal
	&& !terminal->parent_expr
	&& (terminal->expr_type & ASN_CONSTR_MASK)) {
		return terminal;
	}
	/* Plain ::= CL.&f of a field type written in place has a struct of
	 * its own; a header included after its use must declare it */
	if(expr->marker.flags & EM_UNRECURSE
	   && expr->expr_type == A1TC_REFERENCE && terminal
	   && terminal->parent_expr && (terminal->expr_type & ASN_CONSTR_MASK)) {
		asn1p_expr_t *named = WITH_MODULE_NAMESPACE(
			expr->module, ref_ns,
			asn1f_lookup_symbol_ex(arg->asn, ref_ns, expr,
					       expr->reference));
		if(named && !named->parent_expr && named->reference
		   && named->expr_type == A1TC_REFERENCE
		   && named->reference->comp_count == 2
		   && named->reference->components[1].lex_type
			      == RLT_Amplowercase)
			return named;
	}
	return 0;
}

struct open_walk_seen {
	const asn1p_ioc_table_t *ioct;
	size_t column;
};

/* One query takes the maximum over all reachable references. A hit
 * belongs to this query, not to every node on its current DFS path. */
struct recursion_walk {
	const asn1p_expr_t *root;
	int open_mode;
	int result;
	genhash_t *seen;
	struct open_walk_seen *columns;
	size_t count, capacity;
};

static void asn1c_recurse(arg_t *, asn1p_expr_t *, struct recursion_walk *);

/*
 * The open type `expr` ("C.&Type({S}{@id})", X.682 10.12) holds every type
 * of the column of the object set S: the types of the objects are the
 * alternatives of the generated open type CHOICE (asn1c_lang_C_OpenType),
 * so a type of the set that contains the holder again needs a pointer.
 * Walk them as members of `expr`. A set is walked once.
 */
static void
asn1c_recurse_open_alternatives(arg_t *arg, asn1p_expr_t *expr,
		struct recursion_walk *walk) {
	asn1c_ioc_table_and_objset_t tao;
	arg_t tmp = *arg;
	ssize_t column;
	size_t row, k;

	if(expr->meta_type != AMT_TYPEREF || expr->expr_type != A1TC_REFERENCE
	   || !expr->reference || expr->reference->comp_count != 2
	   || expr->reference->components[1].lex_type != RLT_AmpUppercase)
		return;
	tmp.expr = expr;
	tao = asn1c_get_ioc_table_open_quiet(&tmp, expr);
	if(!tao.ioct) return;
	column = find_column_index(&tmp, &tao, expr->reference->components[1].name);
	if(column < 0) return;

	for(k = 0; k < walk->count; k++) {
		if(walk->columns[k].ioct == tao.ioct
		   && walk->columns[k].column == (size_t)column)
			return;
	}
	if(walk->count == walk->capacity) {
		size_t ns = walk->capacity ? walk->capacity * 2 : 8;
		struct open_walk_seen *nl =
			realloc(walk->columns, ns * sizeof(*nl));
		if(nl) {
			walk->columns = nl;
			walk->capacity = ns;
		}
	}
	/* Without space, still visit the cells under the active path guard. */
	if(walk->count < walk->capacity) {
		walk->columns[k].ioct = tao.ioct;
		walk->columns[k].column = column;
		walk->count++;
	}
	for(row = 0; row < tao.ioct->rows && walk->result < 2; row++) {
		asn1p_expr_t *cv = tao.ioct->row[row]->column[column].value;
		if(cv && cv->meta_type != AMT_VALUE)
			asn1c_recurse(&tmp, cv, walk);
	}
}

static void
check_is_refer_to(arg_t *arg, struct recursion_walk *walk) {
	asn1p_expr_t *terminal = terminal_structable(arg, arg->expr);
	if(terminal == walk->root) {
		walk->result = (arg->expr->marker.flags & EM_INDIRECT) ? 1 : 2;
	} else if(terminal) {
		asn1c_recurse(arg, terminal, walk);
	}
}

static void
asn1c_recurse(arg_t *arg, asn1p_expr_t *expr, struct recursion_walk *walk) {
	arg_t tmp = *arg;

	if(expr->_mark & TM_RECURSION) return;
	/* The namespace and open mode stay fixed. Each specialization has
	 * its own expression. An active ancestor will finish its own edges,
	 * so a second visit can add nothing to the query's maximum. */
	if(walk->seen) {
		if(genhash_get(walk->seen, expr)) return;
		/* Failure only costs a repeat visit. */
		(void)genhash_add(walk->seen, expr, expr);
	}
	expr->_mark |= TM_RECURSION;
	tmp.expr = expr;
	check_is_refer_to(&tmp, walk);
	TQ_FOR(tmp.expr, &(expr->members), next) {
		if(walk->result == 2) break;
		asn1c_recurse(&tmp, tmp.expr, walk);
	}
	if(walk->open_mode && walk->result < 2)
		asn1c_recurse_open_alternatives(arg, expr, walk);
	expr->_mark &= ~TM_RECURSION;
}

static int
walk_recursion(arg_t *arg, asn1p_expr_t *terminal,
		const asn1p_expr_t *root, int open_mode) {
	struct recursion_walk walk = {0};
	walk.root = root;
	walk.open_mode = open_mode;
	walk.seen = genhash_new(cmpf_void, hashf_void, NULL, NULL);
	asn1c_recurse(arg, terminal, &walk);
	if(walk.seen) genhash_destroy(walk.seen);
	free(walk.columns);
	return walk.result;
}

/*
 * Check if the possibly inner expression defined recursively.
 */
static int
expr_defined_recursively(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_expr_t *terminal;
	asn1p_expr_t *topmost;
	int open_mode = 0;

	/* If expression is top-level, there's no way it can be recursive. */
	if(expr->parent_expr == 0) return 0;
	if(expr->expr_type != A1TC_REFERENCE)
		return 0;	/* Basic types are never recursive */

	terminal = terminal_structable(arg, expr);
	if(!terminal) return 0;	/* Terminal cannot be indirected */

	/* Search for the parent container for the given expression */
	topmost = expr;
	while(topmost->parent_expr)
		topmost = topmost->parent_expr;

	/* Look inside the terminal type if it mentions the parent expression */
	/* a type in an open type CHOICE (the alternative itself, or a member
	 * of a type written in an object): the open types it can reach count */
	{
		const asn1p_expr_t *anc;
		for(anc = arg->expr; anc; anc = anc->parent_expr) {
			if(anc->expr_type == ASN_CONSTR_OPEN_TYPE) {
				open_mode = 1;
				break;
			}
		}
	}
	return walk_recursion(arg, terminal, topmost, open_mode);
}

/*
 * Is the alternative `alt` (the type of an object of the object set, a value
 * of the &Type column) a pointer in the open type CHOICE that asn1c makes for
 * an open type of `holder`, as asn1c_lang_C_OpenType() and
 * expr_defined_recursively() decide it for the CHOICE: it is when the type
 * can contain the type that has the open type again? The Go backend asks it
 * to give the same slot to the flat form.
 */
int
asn1c_open_alt_is_pointer(arg_t *arg, asn1p_expr_t *holder, asn1p_expr_t *alt) {
	arg_t tmp = *arg;
	asn1p_expr_t *terminal;
	asn1p_expr_t *topmost = holder;
	int ret;

	if(!holder || !alt || alt->expr_type != A1TC_REFERENCE)
		return 0;	/* not a reference: embedded */
	tmp.expr = alt;
	terminal = terminal_structable(&tmp, alt);
	if(!terminal) return 0;
	while(topmost->parent_expr)
		topmost = topmost->parent_expr;
	ret = walk_recursion(&tmp, terminal, topmost, 1);
	return ret == 1 || ret == 2;
}

struct canonical_map_element {
	int eidx;
	asn1p_expr_t *expr;
};
static int compar_cameo(const void *ap, const void *bp);
static arg_t *cameo_arg;
static int *
compute_canonical_members_order(arg_t *arg, int el_count) {
	struct canonical_map_element *cmap;
	int *rmap;
	asn1p_expr_t *v;
	int eidx = 0;
	int first_extension = -1;
	int nextmax = -1;
	int already_sorted = 1;

	cmap = calloc(el_count, sizeof *cmap);
	assert(cmap);

	TQ_FOR(v, &(arg->expr->members), next) {
		if(v->expr_type != A1TC_EXTENSIBLE) {
			cmap[eidx].eidx = eidx;
			cmap[eidx].expr = v;
			eidx++;
		} else if(first_extension == -1)
			first_extension = eidx;
	}

	cameo_arg = arg;
	if(first_extension == -1) {
		/* Sort the whole thing */
		qsort(cmap, el_count, sizeof(*cmap), compar_cameo);
	} else {
		/* Sort root and extensions independently */
		qsort(cmap, first_extension, sizeof(*cmap), compar_cameo);
		qsort(cmap + first_extension, el_count - first_extension,
			sizeof(*cmap), compar_cameo);
	}

	/* move data back to a simpler map */
	rmap = calloc(el_count, sizeof *rmap);
	assert(rmap);
	for(eidx = 0; eidx < el_count; eidx++) {
		rmap[eidx] = cmap[eidx].eidx;
		if(rmap[eidx] <= nextmax)
			already_sorted = 0;
		else
			nextmax = rmap[eidx];
	}
	free(cmap);

	if(already_sorted) { free(rmap); rmap = 0; }
	return rmap;
}
static int compar_cameo(const void *ap, const void *bp) {
	const struct canonical_map_element *a = (const void *)ap;
	const struct canonical_map_element *b = (const void *)bp;
	struct asn1p_type_tag_s atag, btag;
	arg_t *arg = cameo_arg;

    if(WITH_MODULE_NAMESPACE(a->expr->module, expr_ns,
                             asn1f_fetch_outmost_tag(
                                 arg->asn, expr_ns, a->expr->module, a->expr,
                                 &atag, AFT_IMAGINARY_ANY | AFT_CANON_CHOICE)))
        return 1;

    if(WITH_MODULE_NAMESPACE(
           b->expr->module, expr_ns,
           asn1f_fetch_outmost_tag(arg->asn, expr_ns, b->expr->module, b->expr,
                                   &btag,
                                   AFT_IMAGINARY_ANY | AFT_CANON_CHOICE))) {
        return -1;
    }

    if(atag.tag_class < btag.tag_class)
		return -1;
	if(atag.tag_class > btag.tag_class)
		return 1;
	if(atag.tag_value < btag.tag_value)
		return -1;
	if(atag.tag_value > btag.tag_value)
		return 1;
	/*
	 * Equal tags (an error for a SET, unordered anyway): keep the
	 * declaration order. qsort(3) is not stable on every C library.
	 */
	if(a->eidx < b->eidx)
		return -1;
	if(a->eidx > b->eidx)
		return 1;
	return 0;

}
