/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef	ASN_RANDOM_FILL
#define	ASN_RANDOM_FILL

/* Forward declarations */
struct asn_TYPE_descriptor_s;
struct asn_encoding_constraints_s;
struct asn_ioc_key_s;
struct asn_TYPE_member_s;

/*
 * Initialize a structure with random data according to the type specification
 * and optional member constraints.
 * ARGUMENTS:
 *  (max_length)        - See (approx_max_length_limit).
 *  (memb_constraints)  - Member constraints, if exist.
 *                        The type can be constrained differently according
 *                        to PER and OER specifications, so we find a value
 *                        at the intersection of these constraints.
 * In case the return differs from ARFILL_OK, the (struct_ptr) contents
 * and (current_length) value remain in their original state.
 */
typedef struct asn_random_fill_result_s {
    enum {
        ARFILL_FAILED = -1, /* System error (memory?) */
        ARFILL_OK = 0,      /* Initialization succeeded */
        ARFILL_SKIPPED = 1  /* Not done due to (length?) constraint */
    } code;
    size_t length; /* Approximate number of bytes created. */
} asn_random_fill_result_t;
typedef asn_random_fill_result_t(asn_random_fill_f)(
    const struct asn_TYPE_descriptor_s *td, void **struct_ptr,
    const struct asn_encoding_constraints_s *memb_constraints,
    size_t max_length);

/*
 * Make *sptr one of the single values which `listing` gives when it is called
 * with asn_value_fill_request. Returns 1 if it did.
 */
int asn_random_fill_listed(const struct asn_TYPE_descriptor_s *td, void *sptr,
    int (*listing)(const struct asn_TYPE_descriptor_s *, const void *,
        void (*)(void *, const struct asn_TYPE_descriptor_s *, const void *,
            const char *, ...),
        void *));

/*
 * The random fill of a member (or element, or alternative) of a constructed
 * type. It is td->op->random_fill(), except that a value with a simple table
 * constraint (an identifier of a component relation, X.682 10.6, 10.7), which
 * the constraints (memb_constraints, else those of td) tie to a column of
 * an object set (ioc_key), is one of the values of that column, each object
 * of the set equally likely, whatever the range of the type is. The value
 * is the plain random fill when the set cannot be used.
 */
asn_random_fill_result_t asn_random_fill_member(
    const struct asn_TYPE_descriptor_s *td, void **struct_ptr,
    const struct asn_encoding_constraints_s *memb_constraints,
    size_t max_length);

/*
 * The constraints a random fill of a component of type td has to meet: the
 * constraints of the component, and for what it gives none (an alternative of
 * an open type, which has no constraints of its own) those of the type td (the
 * range of `Small ::= INTEGER (0..7)`). Returns memb_constraints when it has
 * the PER constraints already; else a copy of them with those of the type in
 * *tmp (which the caller owns); NULL when neither has any.
 */
const struct asn_encoding_constraints_s *asn_random_fill_constraints(
    const struct asn_TYPE_descriptor_s *td,
    const struct asn_encoding_constraints_s *memb_constraints,
    struct asn_encoding_constraints_s *tmp);

/*
 * Make *struct_ptr, a filled value of td, the value of the cell of the column
 * of key (asn_ioc_key_t) that holds value_sptr: the value that the row a
 * component relation constraint ({S}{@id}) selects has in the column of the
 * component (asn_type_selector_result_t.value_sptr). Returns 0 if it is done,
 * -1 if not (the value is then undefined: fill it again).
 */
int asn_random_fill_cell(const struct asn_TYPE_descriptor_s *td,
                         void *struct_ptr, const struct asn_ioc_key_s *key,
                         const void *value_sptr);

/*
 * A SIZE lower bound that no C value reaches (the compiler emits INT64_MAX for
 * a bound above it): no memory holds that many units.
 */
#define ASN__SIZE_UNREACHABLE(pc) \
    ((pc)->lower_bound > 0 && (uintmax_t)(pc)->lower_bound >= SIZE_MAX / 2)

/*
 * Maximum redraws of a member whose WITH COMPONENT(S) constraint is broken.
 */
#define ASN__INNER_REDRAWS 1000
/* The least length given to the last of these redraws */
#define ASN__RFILL_INNER_ROOM 64

/*
 * Single draw of a member without inner-constraint redraws.
 */
asn_random_fill_result_t asn_random_fill_once(
    const struct asn_TYPE_descriptor_s *td, void **struct_ptr,
    const struct asn_encoding_constraints_s *memb_constraints,
    size_t max_length);

/*
 * The rest is for the random_fill operations of the constructed types.
 *
 * A fill has a state (asn_random_fill_ctx_t), which the operations get along
 * with the constraints: asn_random_fill_ctx() returns it, or NULL when the
 * operation is called directly; then asn_random_fill_start() calls it again
 * with a new state.
 *
 * A mandatory component always gets a value (else there is no valid value
 * of the type), also when the length is used up. The fill is then in the
 * "finishing" mode, in which each CHOICE takes an alternative with the
 * least value (the one made of the fewest constructed values, each such
 * alternative equally likely), an OPTIONAL component is left out and a list has
 * its least size. Every component then has a smaller least value than the type
 * it is in, so a recursive type ends too. A type without a finite value
 * (T ::= SEQUENCE { a T }), or with a least value over
 * ASN__RFILL_LEAST_MAX, has no random value: ARFILL_SKIPPED, and
 * asn_random_fill() returns -1. A value that holds ASN__RFILL_RECURSION
 * values of its own type one in the other or is nested ASN__RFILL_DEPTH deep, and a fill
 * that made very many values (types such as
 * T ::= SEQUENCE { l T OPTIONAL, r T OPTIONAL } use up no length), are
 * finished as well.
 *
 * A WITH COMPONENT(S) constraint can need what finishing leaves out, so a
 * value whose draws all break it gets some length and some free choices again,
 * and can get deeper. A component that has no draw that meets its constraint
 * is taken for one without a value in the rest of the fill:
 * N ::= SEQUENCE { n N (WITH COMPONENTS { n PRESENT }) OPTIONAL } asks for a
 * value that never ends, so n is left out.
 *
 * The limits of any fill, whatever the type is:
 *  - ASN__RFILL_DEPTH_MAX constructed values one in the other, and of one type
 *    ASN__RFILL_RECURSION_MAX (counted in the outer ASN__RFILL_DEPTH levels).
 *    A level takes about 1 KB of the stack, 2.5 KB with the sanitizers. A type
 *    of which each value is nested deeper has no random value;
 *  - ASN__RFILL_REDRAWS draws (and one for each byte of the length) that
 *    repeat one which breaks its constraint, and ASN__RFILL_WORK draws of any
 *    component (and 8 for each byte of the length), also those that are
 *    dropped. They are counted for the whole fill, not for each component.
 *    What is needed after that has no random value.
 */
#define ASN__RFILL_RECURSION    12
#define ASN__RFILL_RECURSION_MAX 16
#define ASN__RFILL_DEPTH        100
#define ASN__RFILL_DEPTH_MAX    500
#define ASN__RFILL_REDRAWS      200000
#define ASN__RFILL_WORK         4000000
#define ASN__RFILL_LEAST_MAX    100000

typedef struct asn_random_fill_ctx_s asn_random_fill_ctx_t;

enum asn_random_fill_kind_e {
    ASN_RFILL_PRIMITIVE,    /* And every type that does not say otherwise */
    ASN_RFILL_SEQUENCE,     /* SEQUENCE, SET */
    ASN_RFILL_CHOICE,
    ASN_RFILL_LIST,         /* SEQUENCE OF, SET OF */
    ASN_RFILL_OPEN          /* An open type, which has no operation */
};

/* For a component that has to know the structure st that holds it: called
 * before each draw, prepares *memb_ptr2 (see SEQUENCE_outer_ref_set()). */
typedef struct asn_random_fill_holder_s {
    int (*prepare)(const struct asn_TYPE_member_s *elm, void **memb_ptr2,
                   const void *st);
    const struct asn_TYPE_member_s *elm;
    const void *st;
} asn_random_fill_holder_t;

/*
 * Draw the next values of object set columns from the row (row - 1), so that
 * several ids of one component relation (X.682 10.7) agree; 0 for any row.
 */
void asn_random_fill_key_row(asn_random_fill_ctx_t *ctx, size_t row);
/* The same row for a component whose relations refer to one outside of it
 * (X.682 10.10): the keys inside of it are of that row too, 0 is none */
void asn_random_fill_set_outer_row(asn_random_fill_ctx_t *ctx, size_t row);
size_t asn_random_fill_outer_row(const asn_random_fill_ctx_t *ctx);
/* Whether another draw of a value with table constraints may be made: their
 * number is bounded over all levels of a fill */
int asn_random_fill_retry(asn_random_fill_ctx_t *ctx);
int asn_random_fill_again(asn_random_fill_ctx_t *ctx);
/* Whether no simple value of the alternative passes the further table check
 * with that selected row, as recorded before (add records it) */
int asn_random_fill_unfit(asn_random_fill_ctx_t *ctx, const void *check,
                          unsigned alternative, unsigned row, int add);
/* The values drawn next are replaced: not drawn again to be in the tables */
size_t asn_random_fill_fit_begin(asn_random_fill_ctx_t *ctx);
void asn_random_fill_fit_end(asn_random_fill_ctx_t *ctx, size_t before,
                             int found);
int asn_random_fill_fit_draw(asn_random_fill_ctx_t *ctx,
                             const struct asn_TYPE_descriptor_s *td,
                             void **sptr, size_t max_length);
void asn_random_fill_replaced(asn_random_fill_ctx_t *ctx, int replaced);

asn_random_fill_ctx_t *asn_random_fill_ctx(
    const struct asn_encoding_constraints_s *memb_constraints);
asn_random_fill_result_t asn_random_fill_start(
    const struct asn_TYPE_descriptor_s *td, void **struct_ptr,
    const struct asn_encoding_constraints_s *memb_constraints,
    size_t max_length);

/* The begin and the end of the fill of a constructed value. When enter returns
 * nonzero, nothing is to be filled: return ARFILL_SKIPPED (no leave). */
int asn_random_fill_enter(asn_random_fill_ctx_t *ctx,
                          const struct asn_TYPE_descriptor_s *td,
                          enum asn_random_fill_kind_e kind, size_t max_length);
void asn_random_fill_leave(asn_random_fill_ctx_t *ctx);
/* Whether ARFILL_SKIPPED was returned for the depth of the value, not because
 * the type has no value: the holder of the component then returns it too.
 * A holder that can do without the component calls asn_random_fill_absent(). */
int asn_random_fill_refused(const asn_random_fill_ctx_t *ctx);
void asn_random_fill_absent(asn_random_fill_ctx_t *ctx);
/* Count an element of a list. Nonzero: give up, too many values were made. */
int asn_random_fill_count(asn_random_fill_ctx_t *ctx);

/* Whether the fill is in the finishing mode */
int asn_random_fill_finishing(const asn_random_fill_ctx_t *ctx);
/* Whether to make a choice nevertheless that does not finish the value:
 * a WITH COMPONENT(S) constraint was broken by many draws. */
int asn_random_fill_spare(asn_random_fill_ctx_t *ctx);
/* An alternative of the CHOICE td that finishes the value, from 1 on;
 * 0 if there is none. */
unsigned asn_random_fill_least_alternative(
    asn_random_fill_ctx_t *ctx, const struct asn_TYPE_descriptor_s *td);
/* Whether the alternative presence of the open type elm can be taken to finish
 * the value. If not, another id has to be drawn. */
int asn_random_fill_open_ok(asn_random_fill_ctx_t *ctx,
                            const struct asn_TYPE_member_s *elm,
                            unsigned presence);

/*
 * asn_random_fill_member() for a component of a constructed type. With
 * required, it gets a value also when max_length is 0 or does not suffice;
 * ARFILL_SKIPPED then means that there is none. holder may be NULL.
 */
asn_random_fill_result_t asn_random_fill_component(
    asn_random_fill_ctx_t *ctx, const struct asn_TYPE_descriptor_s *td,
    void **struct_ptr,
    const struct asn_encoding_constraints_s *memb_constraints,
    size_t max_length, int required, const asn_random_fill_holder_t *holder);

/*
 * Returns 0 if the structure was properly initialized, -1 otherwise.
 * The (approx_max_length_limit) specifies the approximate limit of the
 * resulting structure in units closely resembling bytes. The actual result
 * might be several times larger or smaller than the length limit.
 */
int asn_random_fill(const struct asn_TYPE_descriptor_s *td, void **struct_ptr,
                    size_t approx_max_length_limit);

/*
 * Returns a random number between min and max.
 */
intmax_t asn_random_between(intmax_t min, intmax_t max);

/* One of the elements of an array (not of a pointer), each equally likely. */
#define ASN__RANDOM_OF(array) \
    (*((array)                \
       + asn_random_between(0, sizeof(array) / sizeof(*(array)) - 1)))

/*
 * Same for unsigned bounds: a value in [min, max], where max may exceed
 * INTMAX_MAX. Requires min <= max.
 */
uintmax_t asn_random_between_unsigned(uintmax_t min, uintmax_t max);

#endif	/* ASN_RANDOM_FILL */
