/*
 * Access of a component of a SEQUENCE, SET or CHOICE value by its ASN.1
 * identifier, and of the elements of a SEQUENCE OF or SET OF value, for the
 * inner subtyping constraints of X.680 51.8 (WITH COMPONENTS, WITH COMPONENT)
 * in the code that asn1c generates. The components of a [[ ]] extension
 * addition group are found as the components of the holder (X.680 25.4).
 */
#ifndef	ASN_INNER_COMPONENT_H
#define	ASN_INNER_COMPONENT_H

#include <asn_application.h>

#ifdef __cplusplus
extern "C" {
#endif

enum asn_inner_state {
	ASN_INNER_NONE = 0,	/* The type has no component of this name */
	ASN_INNER_ABSENT = 1,	/* An OPTIONAL, DEFAULT or unused alternative */
	ASN_INNER_PRESENT = 2,	/* The component value is there */
	ASN_INNER_NO_HOLDER = 3	/* Absent: its [[ ]] group is not there (a
				 * DEFAULT component still has the default) */
};

/*
 * Find the component `name` of the SEQUENCE, SET (is_choice 0) or CHOICE
 * (is_choice 1) value `sptr` described by `td`. For a component of the type
 * (ASN_INNER_ABSENT or ASN_INNER_PRESENT) *elmp is its member description;
 * for a present one *ptrp is its value, for which elmp->type describes it.
 */
int asn_inner_component(const asn_TYPE_descriptor_t *td, const void *sptr,
			const char *name, int is_choice,
			const asn_TYPE_member_t **elmp, const void **ptrp);

/*
 * The value that an absent component stands for (X.680 25.9: an absent
 * component with a DEFAULT has the default value in the abstract value):
 * sets *valp to a new value and returns 0, or returns -1 if the member has
 * no DEFAULT or it cannot be made. Free the value with asn_inner_default_free().
 */
int asn_inner_default(const asn_TYPE_member_t *elm, void **valp);
void asn_inner_default_free(const asn_TYPE_member_t *elm, void *val);

/*
 * Random filling: where the value *ptr of type td does not pass `check`, give
 * its parts and then itself the single values which the check lists. With
 * `sized` (the check has a SIZE) a string is also drawn again alone.
 */
void asn_inner_fill(const asn_TYPE_descriptor_t *td, const void *ptr,
		    asn_constr_check_f *check, int sized);

/* The number of elements of a SEQUENCE OF or SET OF value */
size_t asn_inner_list_count(const void *sptr);

/* The element i of a SEQUENCE OF or SET OF value, NULL if there is none */
const void *asn_inner_list_element(const void *sptr, size_t i);

#ifdef __cplusplus
}
#endif

#endif	/* ASN_INNER_COMPONENT_H */
