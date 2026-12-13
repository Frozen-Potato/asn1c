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
	} value;

	/*
	 * ATV_REAL read from the source: the number as it was written (the
	 * digits, a minus sign, an exponent), else NULL. A double cannot hold
	 * the digits of 0.1000000000000000055511151231257827.
	 */
	char *real_text;
} asn1p_value_t;

/*
 * Destructor and constructors for value.
 * If ref, bits or buffer are omitted, the corresponding function returns
 * (asn1p_value_t *)0 with errno = EINVAL.
 * Allocated value (where applicable) is guaranteed to be NUL-terminated.
 */
void asn1p_value_free(asn1p_value_t *);
asn1p_value_t *asn1p_value_fromref(asn1p_ref_t *ref, int do_copy);
asn1p_value_t *asn1p_value_fromconstr(struct asn1p_constraint_s *ct, int dc);
asn1p_value_t *asn1p_value_frombits(uint8_t *bits, int size_in_bits, int dc);
asn1p_value_t *asn1p_value_frombuf(char *buffer, int size, int do_copy);
asn1p_value_t *asn1p_value_fromdouble(double);
/* The lexer tells the text of the realnumber it has just read (see above). */
void asn1p_value_note_real_text(const char *text);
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
/* The exact decimal text of M x 2^E (M signed decimal digits); NULL if |E| > 40000. Free it. */
char *asn1p_real_base2_text(const char *mtxt, long long e);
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
void asn1p_value_set_source(asn1p_value_t *, struct asn1p_module_s *, int line);

#endif	/* ASN1_PARSER_VALUE_H */
