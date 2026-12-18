#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <Plain980.h>
#include <Named980.h>
#include <Key980.h>
#include <KeyNamed980.h>

#include "../check-src/round-trip-940.h"

/* The table constraint of the key member, with the type written in the class
 * and defined apart: the same verdict and the same DER */
static void
key(const char *k, const char *v, int valid) {
	asn_TYPE_descriptor_t *tds[2] = { &asn_DEF_Key980, &asn_DEF_KeyNamed980 };
	const char *names[2] = { "Key980", "KeyNamed980" };
	uint8_t buf[2][4096];
	size_t size[2];
	int i;
	for(i = 0; i < 2; i++) {
		char xer[2048];
		void *st = NULL;
		asn_dec_rval_t rv;
		asn_enc_rval_t er;
		snprintf(xer, sizeof(xer), "<%s><k>%s</k><val>%s</val></%s>",
			names[i], k, v, names[i]);
		rv = asn_decode(NULL, ATS_CANONICAL_XER, tds[i], &st, xer,
			strlen(xer));
		if(!valid) {
			/* a key that is not of the set selects no type for the
			 * open type: refused, as with the type defined apart */
			assert(rv.code != RC_OK);
			ASN_STRUCT_FREE(*tds[i], st);
			continue;
		}
		assert(rv.code == RC_OK);
		assert(asn_check_constraints(tds[i], st, NULL, NULL) == 0);
		er = asn_encode_to_buffer(NULL, ATS_DER, tds[i], st, buf[i], sizeof(buf[i]));
		assert(er.encoded > 0);
		size[i] = (size_t)er.encoded;
		ASN_STRUCT_FREE(*tds[i], st);
	}
	if(!valid) return;
	assert(size[0] == size[1]);
	assert(memcmp(buf[0], buf[1], size[0]) == 0);
}

int
main(void) {
#define OPEN(T, id, v) check(&asn_DEF_##T, "<" #T "><id>" id "</id><val>" v "</val></" #T ">")
	OPEN(Plain980, "1", "<BOOLEAN><true/></BOOLEAN>");
	OPEN(Plain980, "2", "<INTEGER>5</INTEGER>");
	OPEN(Named980, "1", "<BOOLEAN><true/></BOOLEAN>");
	OPEN(Named980, "2", "<INTEGER>5</INTEGER>");
	key("<a>1</a>", "<BOOLEAN><true/></BOOLEAN>", 1);
	key("<a>2</a>", "<INTEGER>7</INTEGER>", 1);
	key("<a>3</a>", "<BOOLEAN><true/></BOOLEAN>", 0);
	key("<a>0</a>", "<INTEGER>7</INTEGER>", 0);
	key("<a>1</a>", "<INTEGER>7</INTEGER>", 0);
	return 0;
}
