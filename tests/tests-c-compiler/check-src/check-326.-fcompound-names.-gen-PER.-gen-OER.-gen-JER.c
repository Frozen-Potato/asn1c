/*
 * A DEFAULT whose parts are all inside their subtypes is converted (see
 * 326-default-in-range-OK.asn1): an absent member decodes to the default
 * and a member holding the default is not written by DER (X.690 11.5).
 * Values outside the subtype are refused by the generator (check-default-wrong.sh)
 * and by asn_check_constraints() in a decoded value.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <T.h>

static void *
from_xer(const char *xml) {
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, ATS_BASIC_XER, &asn_DEF_T, &st, xml,
	                               strlen(xml));
	assert(rv.code == RC_OK);
	return st;
}

static void
der_is(const void *st, const char *want) {
	static const char d[] = "0123456789ABCDEF";
	asn_encode_to_new_buffer_result_t r =
		asn_encode_to_new_buffer(0, ATS_DER, &asn_DEF_T, st);
	char got[128];
	size_t i;
	assert(r.buffer && r.result.encoded > 0 && r.result.encoded < 60);
	for(i = 0; i < (size_t)r.result.encoded; i++) {
		got[2 * i] = d[((uint8_t *)r.buffer)[i] >> 4];
		got[2 * i + 1] = d[((uint8_t *)r.buffer)[i] & 15];
	}
	got[2 * i] = 0;
	if(strcmp(got, want)) {
		fprintf(stderr, "got %s, want %s\n", got, want);
		abort();
	}
	free(r.buffer);
}

int
main(void) {
	void *a = from_xer("<T><z><true/></z></T>");
	void *f = from_xer("<T><c><n>9</n></c><a><x>255</x><y>7</y></a>"
	                   "<i>3</i><z><true/></z></T>");
	void *o = from_xer("<T><c><n>8</n></c><i>2</i><z><true/></z></T>");
	void *bad = from_xer("<T><i>7</i><z><true/></z></T>");
	char errbuf[128];
	size_t errlen = sizeof(errbuf);

	assert(asn_DEF_T.op->compare_struct(&asn_DEF_T, a, f) == 0);
	assert(asn_DEF_T.op->compare_struct(&asn_DEF_T, f, a) == 0);
	assert(asn_DEF_T.op->compare_struct(&asn_DEF_T, a, o) != 0);
	der_is(a, "300383" "01FF");
	der_is(f, "300383" "01FF");
	der_is(o, "300BA00380010882010283" "01FF");
	assert(asn_check_constraints(&asn_DEF_T, a, errbuf, &errlen) == 0);
	assert(asn_check_constraints(&asn_DEF_T, o, errbuf, &errlen) == 0);
	errlen = sizeof(errbuf);
	assert(asn_check_constraints(&asn_DEF_T, bad, errbuf, &errlen) != 0);

	ASN_STRUCT_FREE(asn_DEF_T, a);
	ASN_STRUCT_FREE(asn_DEF_T, f);
	ASN_STRUCT_FREE(asn_DEF_T, o);
	ASN_STRUCT_FREE(asn_DEF_T, bad);
	printf("OK\n");
	return 0;
}
