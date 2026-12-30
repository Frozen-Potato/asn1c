/*-
 * Copyright (c) 2004-2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef	ASN1_CONSTRAINTS_VALIDATOR_H
#define	ASN1_CONSTRAINTS_VALIDATOR_H

#include <asn_system.h>		/* Platform-dependent types */

#ifdef __cplusplus
extern "C" {
#endif

struct asn_TYPE_descriptor_s;		/* Forward declaration */

/*
 * Validate the structure according to the ASN.1 constraints.
 * If errbuf and errlen are given, they shall be pointing to the appropriate
 * buffer space and its length before calling this function. Alternatively,
 * they could be passed as NULL's. If constraints validation fails,
 * errlen will contain the actual number of bytes taken from the errbuf
 * to encode an error message (properly 0-terminated).
 * 
 * RETURN VALUES:
 * This function returns 0 in case all ASN.1 constraints are met
 * and -1 if one or more constraints were failed.
 */
int asn_check_constraints(
    const struct asn_TYPE_descriptor_s *type_descriptor,
    const void *struct_ptr, /* Target language's structure */
    char *errbuf,           /* Returned error description */
    size_t *errlen          /* Length of the error description */
);


/*
 * Generic type for constraint checking callback,
 * associated with every type descriptor.
 */
typedef int(asn_constr_check_f)(
    const struct asn_TYPE_descriptor_s *type_descriptor, const void *struct_ptr,
    asn_app_constraint_failed_f *optional_callback, /* Log the error */
    void *optional_app_key /* Opaque key passed to a callback */
);

/*******************************
 * INTERNALLY USEFUL FUNCTIONS *
 *******************************/

asn_constr_check_f asn_generic_no_constraint;	/* No constraint whatsoever */
asn_constr_check_f asn_generic_unknown_constraint; /* Not fully supported */

/*
 * A single value of a constraint (X.680 51.2), given as XER with the element
 * name "d", is compared with *sptr by their DER octets. Returns 1 if it is
 * that value, 0 if it is another one, -1 if that cannot be told. The octets
 * of *sptr are made once and kept in *der, which starts as all zeros.
 */
typedef struct asn_value_octets_s {
    uint8_t *buf;
    size_t size;
    int state;    /* 0: not made yet, 1: made, -1: cannot be made */
} asn_value_octets_t;

int asn_single_value(const struct asn_TYPE_descriptor_s *type_descriptor,
                     const void *sptr, asn_value_octets_t *der,
                     const char *xer, size_t xer_size);
void asn_value_octets_free(asn_value_octets_t *der);

/* The single values written in the constraint of a type, as XER texts: a
 * constraint check gives them when it is called with this callback, for
 * asn_random_fill(). */
typedef struct asn_value_fill_s {
	const char *const *values;
	size_t count;
	/* The parts of a union beside the values, which a fill also takes:
	 * the least length of each, and the octets of a character */
	const size_t *least;
	size_t others, unit;
} asn_value_fill_t;
void asn_value_fill_request(void *key, const struct asn_TYPE_descriptor_s *td,
	const void *sptr, const char *fmt, ...);

/*
 * The check of inner constraints (X.680 51.8) called with this function
 * gives the components of *sptr, which it may change, listed values where
 * they have none of their set: for asn_random_fill().
 */
void asn_inner_fill_request(void *key,
	const struct asn_TYPE_descriptor_s *td,
	const void *sptr, const char *fmt, ...);

/*
 * The same for the sizes of a list or a BIT STRING whose SIZE constraint has
 * exclusions: called with this function and a null sptr, the check lists
 * the sizes it permits.
 */
typedef struct asn_size_fill_s {
	const size_t (*lengths)[2];
	size_t nlengths;
} asn_size_fill_t;
void asn_size_fill_request(void *key, const struct asn_TYPE_descriptor_s *td,
	const void *sptr, const char *fmt, ...);

/*
 * Invoke the callback with a complete error message.
 */
#define	ASN__CTFAIL	if(ctfailcb) ctfailcb

#ifdef __cplusplus
}
#endif

#endif	/* ASN1_CONSTRAINTS_VALIDATOR_H */
