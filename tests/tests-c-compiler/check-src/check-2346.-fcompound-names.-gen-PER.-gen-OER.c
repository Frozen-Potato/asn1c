#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <S.h>

int
main(void) {
	static const long rows[3][3] = {{1, 1, 1}, {7, 1, 3}, {3, 0, 2}};
	static const int types[3] = {S__e_PR_BOOLEAN, S__e_PR_OCTET_STRING,
					S__e_PR_NULL};
	int r;

	/* the table holds values of the types of the class's module */
	for(r = 0; r < 3; r++) {
		S_t s, *d = 0;
		uint8_t buf[64];
		char err[128];
		size_t len = sizeof(err);
		asn_enc_rval_t er;
		asn_dec_rval_t rv;

		memset(&s, 0, sizeof(s));
		s.a = rows[r][0];
		s.b = rows[r][1];
		s.v = rows[r][2];
		s.e.present = (S__e_PR)types[r];
		if(r == 0) s.e.choice.BOOLEAN = 1;
		if(r == 1)
			assert(OCTET_STRING_fromString(
				&s.e.choice.OCTET_STRING, "x") == 0);
		assert(asn_check_constraints(&asn_DEF_S, &s, err, &len) == 0);
		er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER,
				&asn_DEF_S, &s, buf, sizeof(buf));
		assert(er.encoded > 0);
		rv = asn_decode(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_S,
				(void **)&d, buf, er.encoded);
		assert(rv.code == RC_OK);
		assert((int)d->e.present == types[r]);
		ASN_STRUCT_FREE(asn_DEF_S, d);
		ASN_STRUCT_RESET(asn_DEF_S, &s);
	}

	return 0;
}
