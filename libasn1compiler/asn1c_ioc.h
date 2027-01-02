#ifndef	ASN1_IOC_H
#define	ASN1_IOC_H

#include "asn1compiler.h"
#include "asn1p_class.h"
#include "asn1c_out.h"

typedef struct asn1c_ioc_table_and_objset_s {
    asn1p_ioc_table_t *ioct;
    asn1p_expr_t *objset;
    int fatal_error; /* if ioct == NULL then specifies error or 0. */
} asn1c_ioc_table_and_objset_t;

/* The object set which has the columns of the link fields a type names */
asn1p_expr_t *asn1c_path_set(arg_t *arg, asn1p_expr_t *holder,
			     asn1p_expr_t *set);
asn1c_ioc_table_and_objset_t asn1c_get_ioc_table(arg_t *arg);
asn1c_ioc_table_and_objset_t asn1c_get_ioc_table_c(arg_t *arg);
asn1c_ioc_table_and_objset_t asn1c_get_ioc_table_open(arg_t *arg,
    asn1p_expr_t *memb);

/* Like asn1c_get_ioc_table_open(), but says nothing when the set is missing
 * or the constraint has an odd form (the type is not being generated). */
asn1c_ioc_table_and_objset_t asn1c_get_ioc_table_open_quiet(arg_t *arg,
    asn1p_expr_t *memb);

asn1c_ioc_table_and_objset_t asn1c_get_ioc_table_for_member(arg_t *arg,
    asn1p_expr_t *memb);

const char *asn1c_ioc_strict_compare_fn(arg_t *arg, asn1p_expr_t *objset,
    const asn1p_ioc_table_t *ioct, size_t column, const char *suffix, char *buf, size_t size);

/* "" or the suffix of the second table of the set, for the component memb */
const char *asn1c_ioc_table_suffix(arg_t *arg, asn1p_expr_t *objset,
                                   ssize_t column, asn1p_expr_t *memb);

/* Does the column hold values of a SEQUENCE, SET, CHOICE, SEQUENCE OF or SET OF? */
int asn1c_ioc_column_composite(arg_t *arg, const asn1p_ioc_table_t *ioct,
    size_t column);

asn1p_expr_t *asn1c_inline_field_type(arg_t *arg, asn1p_expr_t *ft);

/* The descriptor of the member of the type being compiled typed by the class
 * field type `fe` (written in the class), see asn1c_C.c. */
const char *asn1c_class_field_member_desc(arg_t *arg, asn1p_expr_t *context,
    asn1p_expr_t *fe, char *buf, size_t size);

/* -fall-defs-global: the types written in the objects of the table get names
 * no other type has, see asn1c_C.c. */
void asn1c_gdef_object_types(arg_t *arg, asn1c_ioc_table_and_objset_t ioc_tao);

/* Is the alternative `alt` (the type of an object) a pointer in the CHOICE of
 * the open type of `holder`, because it can contain the type that has the
 * open type again? (asn1c_C.c) */
int asn1c_open_alt_is_pointer(arg_t *arg, asn1p_expr_t *holder,
    asn1p_expr_t *alt);

/* Give the alternative `m` which is added to `choice` a name of its own,
 * as in the CHOICE of an open type (asn1c_C.c) */
void asn1c_open_type_name_alternative(asn1p_t *asn, asn1p_expr_t *choice,
                                      asn1p_expr_t *m);

/*
 * Whether the type `a` of an open type alternative is the type `t` written
 * in a value `Type : Value` (X.681 14.6): the same tags and the same
 * built-in type or components, whatever subtype constraint either one has.
 */
int asn1c_open_type_is(arg_t *arg, const asn1p_expr_t *a,
    const asn1p_expr_t *t);

/*
 * The built-in type which `t`, written in a value `Type : Value`, is, where
 * its DER tag names it: the universal tag of a type which is not constructed
 * and not ENUMERATED (every such type has the same tag), and no tag written.
 * Else 0.
 */
asn1p_expr_type_e asn1c_open_type_builtin(arg_t *arg, const asn1p_expr_t *t);

/* Do the types `a` and `b` of two objects of a set mean the same? Only then
 * do they share one alternative of the open type. */
int asn1c_open_type_same(asn1p_t *asn, const asn1p_expr_t *a,
    const asn1p_expr_t *b);

/* X.681 9.7 for the SEQUENCE, SET, CHOICE, SEQUENCE OF, SET OF ids of a set */
int asn1c_ioc_check_composite_ids(arg_t *arg, asn1p_expr_t *objset);

/*
 * The member `memb` of an open type CHOICE holds the type of row `row` of
 * column `column` of the set: remember its descriptor, and give the tables of
 * the file the descriptors remembered before the file is written.
 */
void asn1c_ioc_record_alternative(arg_t *arg, asn1p_expr_t *objset,
    size_t column, size_t row, asn1p_expr_t *memb);
/*
 * A component kept as its encoding (asn1c_is_open_value()) takes the set
 * `objset`: no open type of the file holds the types written in its objects,
 * so a table must not name their descriptors.
 */
void asn1c_ioc_record_unheld(arg_t *arg, asn1p_expr_t *objset);
void asn1c_ioc_record_further(arg_t *arg, asn1p_expr_t *objset);
/* Returns -1 when out of memory: the tables are not complete. */
int asn1c_ioc_resolve_tables(compiler_streams_t *cs);
void asn1c_ioc_free(compiler_streams_t *cs);

/* The formatted text, however long, in a buffer to free(); NULL on no memory. */
char *asn1c_strprintf(const char *fmt, ...)
    __attribute__((format(ASN1_PRINTF, 1, 2)));

int emit_ioc_table(arg_t *arg, asn1p_expr_t *context,
                    asn1c_ioc_table_and_objset_t);

const asn1p_ref_t *asn1c_get_information_object_set_reference_from_constraint(
    arg_t *arg, const asn1p_constraint_t *ct);

/*
 * The bits of a named bit list "{ a, b }" (ATV_UNPARSED text) of a BIT STRING
 * type (asn1c_C.c): the highest set bit position in *maxpos (-1 for the empty
 * list) and, when `bits` is given, the bits set. Returns 0 with *why set.
 */
int default_named_bits(asn1p_expr_t *term, const asn1p_value_t *dv,
                       uint8_t *bits, int *maxpos, char *text, size_t textsz,
                       const char **why);

/*
 * The bytes of a quoted string value of a restricted character string type,
 * as the C structure holds them (asn1c_C.c): one byte per character, or UCS-2
 * (BMPString) / UCS-4 (UniversalString) big-endian.
 */
/*
 * The double of the value of a REAL (a decimal number, PLUS-INFINITY, ...):
 * returns 1 and stores it in *out, or 0 with *why set (asn1c_C.c).
 */
int default_real_value(const asn1p_value_t *dv, double *out, const char **why);
/* The canonical content octets (X.690 11.3.1) of the base 2 value M x 2^E; *outp is malloc'ed, NULL on no memory. */
size_t real_content_octets_base2(const char *mtxt, long long e, uint8_t **outp);
int default_real_value_ex(const asn1p_value_t *dv, double *out, int *base_out,
                          char **m_out, long long *e_out, char **etxt_out,
                          const char **why);
int real_literal_text(const asn1p_value_t *dv, char *out, size_t size);
/* Is the REAL type constrained to base 2 (X.680 21.8)? (asn1c_C.c) */
int real_type_base2_only(arg_t *arg, asn1p_expr_t *expr);
int real_mantissa_form(const asn1p_value_t *dv, char **m, int *base,
                       long long *e, char **etxt, const char **why);
int default_string_width(asn1p_expr_type_e etype);
uint8_t *default_ucs_convert(asn1p_expr_type_e etype, const asn1p_value_t *v,
                             size_t *outlen, const char **why);

/* Can every value of the table be written? */
int asn1c_ioc_table_values_supported(arg_t *arg, const asn1p_ioc_table_t *ioct);
/* ... and every value of one column? */
int asn1c_ioc_column_supported(arg_t *arg, const asn1p_ioc_table_t *ioct,
                               size_t column);
/* Set while a further table constraint's table is written: values which
 * cannot be written are left out of it */
extern int asn1c_ioc_further_only;
/* A check of row types includes OPEN_TYPE_raw.h: the Go runtime copies it */
extern int asn1c_row_tests_emitted;

/* asn1compiler.c */
asn1p_expr_t *asn1c_written_table(arg_t *arg, asn1p_expr_t *context,
				  asn1p_expr_t *m, size_t n);

#endif	/* ASN1_IOC_H */
