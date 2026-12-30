/*
 * A value of EXTERNAL as one of its associated type (X.680 37.5), for the
 * check of the inner constraints of the type (X.680 51.8).
 */
#ifndef	ASN_SKELETON_EXTERNAL_ASSOCIATED_H_
#define	ASN_SKELETON_EXTERNAL_ASSOCIATED_H_

#include <EXTERNAL_type.h>
#include <EMBEDDED_PDV.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct asn_EXTERNAL_associated_s {
	/* identification and data-value, described by asn_DEF_EMBEDDED_PDV */
	EMBEDDED_PDV_t pdv;	/* The first member */
	const EXTERNAL_t *external;	/* It has data-value-descriptor */
} asn_EXTERNAL_associated_t;

/*
 * Fill `view` with what `external` holds. It owns nothing and is valid as
 * long as `external` is unchanged.
 */
void asn_EXTERNAL_associate(asn_EXTERNAL_associated_t *view,
	const EXTERNAL_t *external);

/* Put the values of the view back into the value it was made of */
void asn_EXTERNAL_write_back(const asn_EXTERNAL_associated_t *view,
	EXTERNAL_t *external);

/* Are the octets of this data-value known? */
int asn_EXTERNAL_data_known(const void *data_value);

#ifdef __cplusplus
}
#endif

#endif	/* ASN_SKELETON_EXTERNAL_ASSOCIATED_H_ */
