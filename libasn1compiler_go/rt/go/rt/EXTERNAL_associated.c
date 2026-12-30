/*
 * See EXTERNAL_associated.h.
 */
#include <asn_internal.h>
#include <EXTERNAL_associated.h>

void
asn_EXTERNAL_associate(asn_EXTERNAL_associated_t *view,
                       const EXTERNAL_t *external) {
	struct EMBEDDED_PDV__identification *id = &view->pdv.identification;
	const BIT_STRING_t *bits;

	memset(view, 0, sizeof(*view));
	view->external = external;
	if(!external) return;

	/* X.690 8.18.4, Table 2 */
	if(external->direct_reference && external->indirect_reference) {
		id->present = EMBEDDED_PDV__identification_PR_context_negotiation;
		id->choice.context_negotiation.presentation_context_id =
			*external->indirect_reference;
		id->choice.context_negotiation.transfer_syntax =
			*external->direct_reference;
	} else if(external->direct_reference) {
		id->present = EMBEDDED_PDV__identification_PR_syntax;
		id->choice.syntax = *external->direct_reference;
	} else if(external->indirect_reference) {
		id->present = EMBEDDED_PDV__identification_PR_presentation_context_id;
		id->choice.presentation_context_id = *external->indirect_reference;
	}

	/*
	 * X.690 8.18.5 to 8.18.11: the data value is in one of three
	 * alternatives. The octets of data-value are those of octet-aligned,
	 * or of an arbitrary BIT STRING of whole octets. Those of a
	 * single-ASN1-type value depend on how the sender encoded it, and a
	 * BIT STRING of other lengths is no OCTET STRING (X.680 37.7).
	 */
	bits = &external->encoding.choice.arbitrary;
	if(external->encoding.present == EXTERNAL__encoding_PR_octet_aligned) {
		view->pdv.data_value = external->encoding.choice.octet_aligned;
	} else if(external->encoding.present == EXTERNAL__encoding_PR_arbitrary
		  && !(bits->bits_unused & 0x07)) {
		view->pdv.data_value.buf = bits->buf;
		view->pdv.data_value.size = bits->size;
	} else {
		view->pdv.data_value.size = (size_t)-1;
	}
}

/*
 * A reference of the value which the view has or has not now. When the view
 * changed its alternative, the octets of the old one are freed with it.
 */
static void *
reference(void *ref, int wanted, size_t size) {
	if(wanted)
		return ref ? ref : CALLOC(1, size);
	FREEMEM(ref);
	return 0;
}

void
asn_EXTERNAL_write_back(const asn_EXTERNAL_associated_t *view,
						EXTERNAL_t *external) {
	const struct EMBEDDED_PDV__identification *id;
	int direct, indirect;

	if(!external) return;
	id = &view->pdv.identification;
	direct = id->present == EMBEDDED_PDV__identification_PR_syntax
		|| id->present == EMBEDDED_PDV__identification_PR_context_negotiation;
	indirect = id->present
			== EMBEDDED_PDV__identification_PR_presentation_context_id
		|| id->present == EMBEDDED_PDV__identification_PR_context_negotiation;
	external->direct_reference = (OBJECT_IDENTIFIER_t *)reference(
		external->direct_reference, direct, sizeof(OBJECT_IDENTIFIER_t));
	external->indirect_reference = (INTEGER_t *)reference(
		external->indirect_reference, indirect, sizeof(INTEGER_t));
	if(id->present == EMBEDDED_PDV__identification_PR_context_negotiation) {
		if(external->indirect_reference)
			*external->indirect_reference =
				id->choice.context_negotiation.presentation_context_id;
		if(external->direct_reference)
			*external->direct_reference =
				id->choice.context_negotiation.transfer_syntax;
	} else if(direct && external->direct_reference) {
		*external->direct_reference = id->choice.syntax;
	} else if(indirect && external->indirect_reference) {
		*external->indirect_reference = id->choice.presentation_context_id;
	}
	if(!asn_EXTERNAL_data_known(&view->pdv.data_value)) return;
	if(external->encoding.present == EXTERNAL__encoding_PR_octet_aligned) {
		external->encoding.choice.octet_aligned = view->pdv.data_value;
	} else if(external->encoding.present == EXTERNAL__encoding_PR_arbitrary) {
		external->encoding.choice.arbitrary.buf = view->pdv.data_value.buf;
		external->encoding.choice.arbitrary.size = view->pdv.data_value.size;
	}
}

int
asn_EXTERNAL_data_known(const void *data_value) {
	const OCTET_STRING_t *st = (const OCTET_STRING_t *)data_value;
	return st->buf || st->size != (size_t)-1;
}
