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
 * Maximum redraws of a member whose WITH COMPONENT(S) constraint is broken.
 */
#define ASN__INNER_REDRAWS 1000

/*
 * Single draw of a member without inner-constraint redraws.
 */
asn_random_fill_result_t asn_random_fill_once(
    const struct asn_TYPE_descriptor_s *td, void **struct_ptr,
    const struct asn_encoding_constraints_s *memb_constraints,
    size_t max_length);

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

/*
 * Same for unsigned bounds: a value in [min, max], where max may exceed
 * INTMAX_MAX. Requires min <= max.
 */
uintmax_t asn_random_between_unsigned(uintmax_t min, uintmax_t max);

#endif	/* ASN_RANDOM_FILL */
