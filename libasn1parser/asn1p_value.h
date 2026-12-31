/*
 * A generic value of different syntaxes.
 */
#ifndef	ASN1_PARSER_VALUE_H
#define	ASN1_PARSER_VALUE_H

struct asn1p_constraint_s;	/* Forward declaration */
struct asn1p_module_s;
struct asn1p_expr_s;

/*
 * A wrapper around various kinds of values.
 */
typedef struct asn1p_value_s {
	/*
	 * The value of the element.
	 */
	enum {
		ATV_NOVALUE,
		ATV_TYPE,	/* A type (as in CONTAINING Type) */
		ATV_NULL,	/* A "NULL" value of type NULL. */
		ATV_REAL,	/* A constant floating-point value */
		ATV_INTEGER,	/* An integer constant */
		ATV_MAX,
		ATV_MIN,
		ATV_TRUE,
		ATV_FALSE,
		ATV_TUPLE,	/* { 1, 15 } */
		ATV_QUADRUPLE,	/* { 0, 14, 0, 255 } */
		ATV_STRING,	/* "abcdef" */
		ATV_UNPARSED,
		ATV_BITVECTOR,
		ATV_VALUESET,	/* { 1 | 2 | 3 } */
		ATV_REFERENCED,	/* Reference to a value defined elsewhere */
		ATV_CHOICE_IDENTIFIER,	/* ChoiceIdentifier value */
		ATV_CONTAINING,	/* CONTAINING Value (X.680 22.3, 23.3) */
		ATV_OPEN_TYPE,	/* Type ":" Value (X.681 14.6) */
	} type;	/* Value type and location */

	union {
		struct asn1p_constraint_s *constraint;	/* ValueSet */
		struct asn1p_expr_s	*v_type;	/* Type */
		asn1p_ref_t	*reference;
		asn1c_integer_t	 v_integer;
		double		 v_double;
		/*
		 * Binary bits vector.
		 */
		struct {
			uint8_t *buf;
			int size;
		} string;
		struct {
			uint8_t *bits;
			int size_in_bits;
		} binary_vector;
		struct {
			char *identifier;
			struct asn1p_value_s *value;
		} choice_identifier;
		struct asn1p_value_s *v_value;	/* ATV_CONTAINING */
		struct {
			struct asn1p_value_s *type;	/* ATV_TYPE */
			struct asn1p_value_s *value;
		} open_type;
	} value;

	/* Lookup scope of references in opaque values copied from another module. */
	struct asn1p_module_s *unparsed_module;
	/* Actual parameters referenced by name in an opaque character list. */
	struct asn1p_expr_s *charlist_actuals;
	/*
	 * The actual parameters of a ParameterizedValue p{ ... } (X.683 9.2),
	 * on an ATV_REFERENCED value: its members are the actuals.
	 */
	struct asn1p_expr_s *pspecs;
	int unresolved_charlist;
	/*
	 * ATV_REFERENCED given as an actual parameter and read there: a
	 * template which gets it through a dummy reference does not take it
	 * for a named number of its own governor (X.683 9.8).
	 */
	int outer_meaning;
	/*
	 * ATV_STRING read as a "cstring" which had an end of line (X.680
	 * 12.14.1): the text is folded, but it was not written as a "tstring"
	 * of a time type (X.680 12.18), which has none.
	 */
	int string_folded;
	/*
	 * ATV_UNPARSED: the text as it was with the marks of the names which
	 * are those of another module (X.683 9.8), once these are taken out of
	 * the text above.
	 */
	char *marked_text;

	/*
	 * ATV_REAL read from the source: the number as it was written (the
	 * digits, a minus sign, an exponent), else NULL. A double cannot hold
	 * the digits of 0.1000000000000000055511151231257827.
	 */
	char *real_text;

	/*
	 * ATV_REAL made from a bound { mantissa M, base 2, exponent E } of a
	 * REAL subtype (X.680 51.4.2): the exact value M x 2^E, M the text of
	 * a signed integer of any length, else NULL. v_double is the double
	 * next to it (see asn1p_real2_to_double()).
	 */
	char *real_b2m;
	/* its exponent E: the text of a signed integer of any number of digits, no leading zeros */
	char *real_b2e;

	/*
	 * ATV_UNPARSED: the text as it was written, when it had comments.
	 * value.string has them blanked (X.680 12.6.1: a comment has no
	 * syntactic significance); -E prints this one.
	 */
	char *source_text;

	/*
	 * ATV_INTEGER made from the name of an enumerator (X.680 20.8): -E
	 * prints the name, a number is not a value of the ENUMERATED type.
	 */
	char *enum_name;
} asn1p_value_t;

/*
 * Destructor and constructors for value.
 * If ref, bits or buffer are omitted, the corresponding function returns
 * (asn1p_value_t *)0 with errno = EINVAL.
 * Allocated value (where applicable) is guaranteed to be NUL-terminated.
 */
void asn1p_value_free(asn1p_value_t *);

/*
 * Overwrite the comments of an ASN.1 text with spaces, in place (the ends of
 * lines stay). Returns 1 if there was a comment, else 0.
 */
int asn1p_text_blank_comments(char *text, size_t size);

/*
 * The same for the text of an ATV_UNPARSED value, which keeps the original
 * in source_text. Returns 0, or -1 when out of memory.
 */
int asn1p_value_blank_comments(asn1p_value_t *);
asn1p_value_t *asn1p_value_fromref(asn1p_ref_t *ref, int do_copy);
asn1p_value_t *asn1p_value_fromconstr(struct asn1p_constraint_s *ct, int dc);
asn1p_value_t *asn1p_value_frombits(uint8_t *bits, int size_in_bits, int dc);
asn1p_value_t *asn1p_value_frombuf(char *buffer, int size, int do_copy);

/*
 * The text of a "cstring" as written (X.680 12.14.1): the spacing characters
 * (HORIZONTAL TABULATION, SPACE, NO-BREAK SPACE) next to an end of line (any
 * combination of LINE FEED, VERTICAL TABULATION, FORM FEED, CARRIAGE RETURN)
 * and the end of line itself are not part of the character string.
 * Folds buf in place, returns the new length, and terminates it.
 */
size_t asn1p_cstring_fold(char *buf, size_t len);

/*
 * The text of a "simplestring" (X.680 12.16, the string of SETTINGS): the
 * characters representing an end of line are treated as spacing, each run
 * of them is one SPACE. Same calling convention.
 */
size_t asn1p_simplestring_fold(char *buf, size_t len);
asn1p_value_t *asn1p_value_fromdouble(double);
/* The lexer tells the text of the realnumber it has just read (see above). */
void asn1p_value_note_real_text(const char *text);
char *asn1p_value_take_real_text(void);
/*
 * A realnumber beyond the range of a double (1E400, -1E-400) is read as the
 * largest, or the smallest non-zero, double of its sign, with its digits in
 * real_text. asn1p_value_real_clamp() is that double (d if text is within a
 * double), asn1p_value_real_beyond() tells such a value.
 */
double asn1p_value_real_clamp(const char *text, double d);
int asn1p_value_real_beyond(const asn1p_value_t *);
/* The digits of a realnumber text as d.dddEexp (one text for one number); 0 if none. */
int asn1p_value_real_text_cmp(const char *a, const char *b);
/*
 * Base 2 REAL values M x 2^E (X.680 21.5), M the text of a signed integer
 * of any length, E the text of an integer of any length (X.680 21.5): compared
 * exactly, never as decimal text of the number (asn1p_value.c). The order
 * functions return -1, 0, 1 as the base 2 value is below, equal to or above
 * the other number, or 2 when it cannot be decided (see the code).
 */
/* 1 and E in *out if |E| is at most 2^61 (what the generated code holds), else 0 (also if e is no integer). */
int asn1p_real2_exponent_i64(const char *e, long long *out);
int asn1p_real2_cmp(const char *m1, const char *e1, const char *m2, const char *e2);
int asn1p_real2_cmp_double(const char *mtxt, const char *e, double d);
int asn1p_real2_cmp_dec(const char *mtxt, const char *e, const char *dtext);
/* The double next to the value: 0 within a double, 1 above, -1 below it (clamped, see the source). */
int asn1p_real2_to_double(const char *mtxt, const char *e, double *out);
/* The same, "d.dddEexp" malloc'ed, any length; NULL if none. */
char *asn1p_value_real_canon(const char *text);
/*
 * A realnumber text (n characters) as its sign, its significant digits (no
 * leading or trailing zeros, none for a zero) and the decimal exponent of the
 * first digit as the text of a signed integer, any number of digits. 1, or 0
 * if it is no finite realnumber. The caller frees *digits and *exp.
 */
int asn1p_value_real_split(const char *text, size_t n, int *neg,
                           char **digits, size_t *nd, char **exp);
/* The text of dec + delta for dec the text of a signed integer of any length; NULL on error. */
char *asn1p_value_decimal_add(const char *dec, long long delta);
asn1p_value_t *asn1p_value_fromint(asn1c_integer_t);
asn1p_value_t *asn1p_value_fromtype(struct asn1p_expr_s *);
asn1p_value_t *asn1p_value_clone(asn1p_value_t *);
asn1p_value_t *asn1p_value_clone_with_resolver(asn1p_value_t *,
		asn1p_value_t *(*resolver)(asn1p_value_t *, void *rarg),
		void *rarg);
int asn1p_value_compare(const asn1p_value_t *, const asn1p_value_t *);
/*
 * Whether two opaque texts are compared as they were marked: with 0 (the
 * default) the marked_text of a value is not looked at.
 */
int asn1p_value_set_compare_marked(int on);

/* NOT-A-NUMBER equals itself in the comparisons while set; the previous setting. */
int asn1p_value_set_nan_same(int same);
void asn1p_value_set_source(asn1p_value_t *, struct asn1p_module_s *, int line);

#endif	/* ASN1_PARSER_VALUE_H */
