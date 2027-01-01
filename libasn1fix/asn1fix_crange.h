#ifndef	ASN1FIX_CRANGE_H
#define	ASN1FIX_CRANGE_H

typedef struct asn1cnst_edge_s {
	enum asn1cnst_range_edge {
		ARE_MIN,
		ARE_MAX,
		ARE_VALUE,
	} type;
	int lineno;	/* Line where the corresponding token was found */
	asn1c_integer_t value;	/* Value when type is ARE_VALUE */
} asn1cnst_edge_t;

typedef struct asn1cnst_range_s {
	asn1cnst_edge_t left;	/* MIN from (MIN..10) */
	asn1cnst_edge_t right;	/* 10 from (MIN..10) */

    enum asn1cnst_range_narrowing {
        /* Sorted from softest to strictest narrowing */
        NOT_NARROW,
        NARROW_DOUBLE64,
        NARROW_FLOAT32,
    } narrowing; /* Constrained to a known narrow type */

    /* If range is split in parts, these are the parts */
	struct asn1cnst_range_s **elements;
	int el_count;
	int el_size;

	int empty_constraint;	/* If yes, too bad. */
	int extensible;		/* Extension marker (...) is in effect. */

	int incompatible;	/* Constraint incompatible with argument */
	int not_OER_visible;	/* Contains not OER-visible components */
	int not_PER_visible;	/* Contains not PER-visible components */
	int empty_root;		/* Extensible with empty root and non-empty additions */
} asn1cnst_range_t;

/*
 * Compute the constraint range with variable visibility restrictions.
 * 
 * (expr_type) must have the type of the top-level parent ASN.1 type.
 * (required_type) must be one of ACT_EL_RANGE, ACT_CT_SIZE or ACT_CT_FROM.
 * (minmax) and (expectation_met) should be 0.
 * ERRORS:
 * 	EINVAL:	Mandatory arguments missing.
 * 	ENOMEM:	Memory allocation failure.
 * 	EPERM:	Invalid constraint reference.
 */
enum cpr_flags {
	CPR_noflags			= 0x00,
	CPR_strict_OER_visibility	= 0x01,
	CPR_strict_PER_visibility	= 0x02,
	CPR_simulate_fbless_SIZE	= 0x04,
	CPR_per_range			= 0x08,
	CPR_root_only			= 0x10,
	CPR_contained_subtype		= 0x20,
	CPR_quiet_unparsed		= 0x40,
	CPR_quiet_real			= 0x80, /* a REAL value in a range */
	/*
	 * For what EXCEPT takes away from sizes: it must not be taken for
	 * larger than it is, so an EXCEPT inside of its SIZE() counts too
	 * (X.680 50.2 d, 51.5.3).
	 */
	CPR_exact_sizes			= 0x100,
	CPR_in_size			= 0x200
};
asn1cnst_range_t *asn1constraint_compute_OER_range(const char *dbg_name,
	asn1p_expr_type_e expr_type,
	const asn1p_constraint_t *ct,
	enum asn1p_constraint_type_e required_type,
	const asn1cnst_range_t *minmax,
	int *expectation_met,
	enum cpr_flags);
asn1cnst_range_t *asn1constraint_compute_PER_range(const char *dbg_name,
	asn1p_expr_type_e expr_type,
	const asn1p_constraint_t *ct,
	enum asn1p_constraint_type_e required_type,
	const asn1cnst_range_t *minmax,
	int *expectation_met,
	enum cpr_flags);
/* Base implementation */
asn1cnst_range_t *asn1constraint_compute_constraint_range(const char *dbg_name,
	asn1p_expr_type_e expr_type,
	const asn1p_constraint_t *ct,
	enum asn1p_constraint_type_e required_type,
	const asn1cnst_range_t *minmax,
	int *expectation_met,
	enum cpr_flags);

void asn1constraint_range_free(asn1cnst_range_t *);

/*
 * The value set of a REAL type, as far as it is described by X.680 21.5
 * inner subtyping (WITH COMPONENTS { mantissa, base, exponent }) and the
 * special values 0, PLUS-INFINITY, MINUS-INFINITY and NOT-A-NUMBER, combined
 * by UNION, INTERSECTION and serial application.
 *
 * The set is a union of at most ASN1CNST_REAL_MAX_BOXES boxes (one per
 * WITH COMPONENTS) plus a mask of special values. A box admits the finite
 * non-zero value M x B^E if the base B is in (bases) and both the mantissa M
 * and the exponent E are inside their bounds. (universe) is set when the
 * constraint cannot be described this way (an extension marker, a part of
 * a constraint that is not understood, too many boxes): then no value is
 * refused, which is always a safe over-approximation of the permitted set.
 */
#define ASN1CNST_REAL_MAX_BOXES	32
#define ASN1CNST_REAL_BASE2	1
#define ASN1CNST_REAL_BASE10	2
#define ASN1CNST_REAL_ZERO	1	/* plus zero */
#define ASN1CNST_REAL_PINF	2	/* PLUS-INFINITY */
#define ASN1CNST_REAL_MINF	4	/* MINUS-INFINITY */
#define ASN1CNST_REAL_NAN	8	/* NOT-A-NUMBER */
#define ASN1CNST_REAL_NEGZERO	16	/* minus zero */
typedef struct asn1cnst_real_box_s {
	int bases;	/* ASN1CNST_REAL_BASE2 | ASN1CNST_REAL_BASE10 */
	int has_mant_min, has_mant_max, has_exp_min, has_exp_max;
	asn1c_integer_t mant_min, mant_max, exp_min, exp_max;
} asn1cnst_real_box_t;
typedef struct asn1cnst_real_set_s {
	int universe;	/* No restriction can be derived */
	int special;	/* ASN1CNST_REAL_ZERO | ... */
	int n_boxes;
	asn1cnst_real_box_t box[ASN1CNST_REAL_MAX_BOXES];
} asn1cnst_real_set_t;

/* Compute the value set of a REAL type from its combined constraints. */
void asn1constraint_real_set(const asn1p_constraint_t *ct,
	asn1cnst_real_set_t *out);

/*
 * Whether one value is in the set of values that a subtype constraint (a
 * type's combined constraints) describes: 1 it is, 0 it is not, -1 not
 * known (a part that is not understood). Exact: unions with gaps and EXCEPT
 * parts are evaluated; a value in the extension additions is in the set, and a
 * value in neither the root nor the additions is not (X.680 50.2 NOTE 6).
 *  - int: an INTEGER value,
 *  - real: a REAL value, in the order of X.680 51.4.2,
 *  - size: the length (bits, octets, characters, components) judged by the
 *    SIZE parts only (X.680 51.5),
 *  - alphabet: the string (one byte per character) judged by the FROM parts
 *    only (X.680 51.7).
 */
int asn1constraint_int_in_subtype(const asn1p_constraint_t *ct, asn1c_integer_t v);
int asn1constraint_real_in_subtype(const asn1p_constraint_t *ct, double d);
int asn1constraint_real_text_in_subtype(const asn1p_constraint_t *ct, double d,
                                        const char *text);
/* The same for the base 2 value M x 2^E (M the text of an integer, any length; d the double next to it). */
int asn1constraint_real_b2_in_subtype(const asn1p_constraint_t *ct, double d,
                                      const char *mtxt, const char *e);
int asn1constraint_size_in_subtype(const asn1p_constraint_t *ct, asn1c_integer_t size);
int asn1constraint_alphabet_in_subtype(const asn1p_constraint_t *ct,
	const unsigned char *s, size_t n);
/* The same for a string of code points written as UTF-8 (UTF8String,
 * BMPString, UniversalString), and for the one character `ch` that a
 * Quadruple or a Tuple value stands for. */
int asn1constraint_alphabet_utf8_in_subtype(const asn1p_constraint_t *ct,
	const unsigned char *s, size_t n);
int asn1constraint_alphabet_char_in_subtype(const asn1p_constraint_t *ct,
	asn1c_integer_t ch);
int asn1constraint_string_in_subtype(const asn1p_constraint_t *ct,
	const unsigned char *s, size_t n, int wide);
int asn1constraint_string_char_in_subtype(const asn1p_constraint_t *ct,
	asn1c_integer_t ch, int wide);
/* The code points up to maxcp that the alphabet part of the constraint
 * permits, as intervals (*out holds 2 * *out_n bounds, to free): 1 when some
 * character is not permitted, 0 when all are, -1 on failure. wide: the
 * strings of the constraint are UTF-8. */
int asn1constraint_alphabet_intervals(const asn1p_constraint_t *ct, int wide,
	asn1c_integer_t maxcp, asn1c_integer_t **out, size_t *out_n);

/*
 * Check that a specific constraint is compatible
 * with the given expression type.
 */
int asn1constraint_compatible(asn1p_expr_type_e expr_type,
	enum asn1p_constraint_type_e constr_type, int fbless_SIZE);

/*
 * Fetch a default alphabet for this type.
 */
asn1cnst_range_t *asn1constraint_default_alphabet(asn1p_expr_type_e expr_type);

/* Whether a value range applies in FROM of the type (X.680 51.4.2) */
int asn1f_takes_from_range(asn1p_expr_type_e type);

/* set once a constraint holds values taken from a table (_table_values) */
extern int asn1constraint_table_values_used;

#endif	/* ASN1FIX_CRANGE_H */
