/*
 * A DEFAULT that is a value of its type with the whole constraint is
 * converted (see 332-default-subtype-valid-OK.asn1): the parts of a union,
 * outside an EXCEPT part, an extension addition, a value of an extensible root
 * leaves open, a string with its SIZE and permitted alphabet, and the same
 * inside an instance of a parameterized type and inside the braces. An absent
 * member decodes to the default and DER omits a member that holds it
 * (X.690 11.5). Values outside the subtype are refused (check-default-subtype.sh).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <U.h>

static void *
from_xer(const char *xml) {
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, ATS_BASIC_XER, &asn_DEF_U, &st, xml,
	                               strlen(xml));
	assert(rv.code == RC_OK);
	return st;
}

static void
der_is(const void *st, const char *want) {
	static const char d[] = "0123456789ABCDEF";
	asn_encode_to_new_buffer_result_t r =
		asn_encode_to_new_buffer(0, ATS_DER, &asn_DEF_U, st);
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
	void *a = from_xer("<U><t><z><true/></z></t><z><true/></z></U>");
	void *f = from_xer("<U><a>8</a><b>4</b><c>8</c><d>2</d><o>010203</o>"
	                   "<s>ba</s><p><x>8</x><s>ab</s></p>"
	                   "<t><c>8</c><z><true/></z></t><z><true/></z></U>");
	void *o = from_xer("<U><a>7</a><b>9</b><c>5</c><t><c>1</c><z><true/></z></t>"
	                   "<z><true/></z></U>");
	char errbuf[128];
	size_t errlen = sizeof(errbuf);

	assert(asn_DEF_U.op->compare_struct(&asn_DEF_U, a, f) == 0);
	assert(asn_DEF_U.op->compare_struct(&asn_DEF_U, f, a) == 0);
	assert(asn_DEF_U.op->compare_struct(&asn_DEF_U, a, o) != 0);
	/* a: t { z TRUE }, z TRUE; every other member is its default */
	der_is(a, "3008" "A7038101FF" "8801FF");
	der_is(f, "3008" "A7038101FF" "8801FF");
	/* o: a 7, b 9, c 5, t { c 1, z } and z */
	der_is(o, "3016" "800107" "810109" "820105" "A708A0030201018101FF" "8801FF");
	assert(asn_check_constraints(&asn_DEF_U, a, errbuf, &errlen) == 0);

	ASN_STRUCT_FREE(asn_DEF_U, a);
	ASN_STRUCT_FREE(asn_DEF_U, f);
	ASN_STRUCT_FREE(asn_DEF_U, o);
	printf("OK\n");
	return 0;
}
