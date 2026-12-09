/*
 * An open type that is an alternative of a CHOICE, selected by a component
 * outside the CHOICE, with an extensible object set and -fopen-type-unknown
 * (see 285-open-type-choice-alt-unknown-OK.asn1): an id the set does not know
 * selects the alternative OPEN_TYPE_raw, which keeps the value as received
 * (DER and XER here) and writes it back with that codec only, as for a member
 * of a SEQUENCE (X.681 12.9, 14.10). The id before and after the CHOICE; a
 * known id works as before.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <UnkFirst.h>
#include <UnkAfter.h>

static int
is_raw(const OPEN_TYPE_raw_t *r, int codec, const void *buf, size_t len) {
	return r->codec == codec && r->raw.size == len
	       && memcmp(r->raw.buf, buf, len) == 0;
}

static void
der_back(asn_TYPE_descriptor_t *td, const uint8_t *der, size_t len,
         void **stp) {
	asn_dec_rval_t rv = asn_decode(0, ATS_BER, td, stp, der, len);
	asn_encode_to_new_buffer_result_t er;
	assert(rv.code == RC_OK);
	er = asn_encode_to_new_buffer(0, ATS_DER, td, *stp);
	assert(er.buffer && (size_t)er.result.encoded == len);
	assert(memcmp(er.buffer, der, len) == 0);
	free(er.buffer);
	/* it is written back with the codec it came from only */
	er = asn_encode_to_new_buffer(0, ATS_BASIC_XER, td, *stp);
	assert(!er.buffer || er.result.encoded <= 0);
	free(er.buffer);
	er = asn_encode_to_new_buffer(0, ATS_JER_MINIFIED, td, *stp);
	assert(!er.buffer || er.result.encoded <= 0);
	free(er.buffer);
}

static void
xer_back(asn_TYPE_descriptor_t *td, const char *xml, void **stp) {
	asn_dec_rval_t rv = asn_decode(0, ATS_BASIC_XER, td, stp, xml, strlen(xml));
	asn_encode_to_new_buffer_result_t er;
	assert(rv.code == RC_OK);
	er = asn_encode_to_new_buffer(0, ATS_BASIC_XER, td, *stp);
	assert(er.buffer && er.result.encoded > 0);
	assert(strstr((const char *)er.buffer, "<X/>") != 0);
	free(er.buffer);
	er = asn_encode_to_new_buffer(0, ATS_DER, td, *stp);
	assert(!er.buffer || er.result.encoded <= 0);
	free(er.buffer);
}

int
main(void) {
	static const uint8_t first[] = {0x30, 0x0a, 0x80, 0x01, 0x09, 0xa1,
	                                0x05, 0xa0, 0x03, 0x04, 0x01, 0x41};
	static const uint8_t after[] = {0x30, 0x0a, 0xa0, 0x05, 0xa0, 0x03,
	                                0x04, 0x01, 0x41, 0x81, 0x01, 0x09};
	static const uint8_t known[] = {0x30, 0x0a, 0x80, 0x01, 0x02, 0xa1,
	                                0x05, 0xa0, 0x03, 0x02, 0x01, 0x4d};
	UnkFirst_t *f = 0;
	UnkAfter_t *a = 0;
	asn_dec_rval_t rv;
	char err[200];
	size_t errlen = sizeof(err);

	der_back(&asn_DEF_UnkFirst, first, sizeof(first), (void **)&f);
	assert(f->id == 9 && f->c.present == UnkFirst__c_PR_v);
	assert(f->c.choice.v.present == UnkFirst__c__v_PR_unknown);
	assert(is_raw(&f->c.choice.v.choice.unknown, OPEN_TYPE_RAW_BER,
	              first + 9, 3));
	errlen = sizeof(err);
	assert(asn_check_constraints(&asn_DEF_UnkFirst, f, err, &errlen) == 0);
	ASN_STRUCT_FREE(asn_DEF_UnkFirst, f);
	f = 0;

	der_back(&asn_DEF_UnkAfter, after, sizeof(after), (void **)&a);
	assert(a->id == 9 && a->c.present == UnkAfter__c_PR_v);
	assert(a->c.choice.v.present == UnkAfter__c__v_PR_unknown);
	ASN_STRUCT_FREE(asn_DEF_UnkAfter, a);
	a = 0;

	xer_back(&asn_DEF_UnkFirst, "<UnkFirst><id>9</id><c><v><X/></v></c></UnkFirst>",
	         (void **)&f);
	assert(f->c.choice.v.present == UnkFirst__c__v_PR_unknown);
	ASN_STRUCT_FREE(asn_DEF_UnkFirst, f);
	f = 0;
	xer_back(&asn_DEF_UnkAfter, "<UnkAfter><c><v><X/></v></c><id>9</id></UnkAfter>",
	         (void **)&a);
	assert(a->c.choice.v.present == UnkAfter__c__v_PR_unknown);
	ASN_STRUCT_FREE(asn_DEF_UnkAfter, a);
	a = 0;

	/* a known id: INTEGER 77, in every codec */
	rv = asn_decode(0, ATS_BER, &asn_DEF_UnkFirst, (void **)&f, known,
	                sizeof(known));
	assert(rv.code == RC_OK);
	assert(f->id == 2 && f->c.choice.v.present == UnkFirst__c__v_PR_INTEGER_0_255_);
	assert(f->c.choice.v.choice.INTEGER_0_255_ == 77);
	{
		static const enum asn_transfer_syntax syn[] = {
			ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
			ATS_DER, ATS_BASIC_XER, ATS_JER_MINIFIED};
		size_t i;
		for(i = 0; i < sizeof(syn) / sizeof(syn[0]); i++) {
			asn_encode_to_new_buffer_result_t er =
			    asn_encode_to_new_buffer(0, syn[i], &asn_DEF_UnkFirst, f);
			UnkFirst_t *back = 0;
			assert(er.buffer && er.result.encoded > 0);
			rv = asn_decode(0, syn[i], &asn_DEF_UnkFirst, (void **)&back,
			                er.buffer, (size_t)er.result.encoded);
			assert(rv.code == RC_OK);
			assert(back->c.choice.v.choice.INTEGER_0_255_ == 77);
			ASN_STRUCT_FREE(asn_DEF_UnkFirst, back);
			free(er.buffer);
		}
	}
	ASN_STRUCT_FREE(asn_DEF_UnkFirst, f);

	printf("Ok\n");
	return 0;
}
