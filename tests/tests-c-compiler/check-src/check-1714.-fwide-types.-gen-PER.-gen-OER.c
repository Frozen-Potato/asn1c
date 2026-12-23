/*
 * With -fwide-types DEFAULT and object values beyond 64 bits are held as
 * INTEGER_t, in every codec. See 1714-int-default-wide-types-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <S.h>
#include <P.h>

static const enum asn_transfer_syntax syntaxes[4] = {
	ATS_DER, ATS_CANONICAL_OER, ATS_UNALIGNED_BASIC_PER,
	ATS_ALIGNED_BASIC_PER };

static void
check_xer(const void *st, const char *want) {
	char buf[512];
	asn_enc_rval_t er = asn_encode_to_buffer(0, ATS_CANONICAL_XER,
		&asn_DEF_S, st, buf, sizeof(buf));
	assert(er.encoded > 0 && (size_t)er.encoded < sizeof(buf));
	buf[er.encoded] = '\0';
	printf("%s\n", buf);
	assert(strcmp(buf, want) == 0);
}

int
main() {
	const char *want =
		"<S><a>-1267650600228229401496703205376</a>"
		"<b>9223372036854775808</b><c>18446744073709551616</c>"
		"<x><true/></x></S>";
	const char *xer = "<P><id>1267650600228229401496703205376</id>"
			  "<value><BOOLEAN><true/></BOOLEAN></value></P>";
	int i;

	for(i = 0; i < 4; i++) {
		S_t s;
		S_t *back = 0;
		P_t *p = 0, *q = 0;
		uint8_t buf[128];
		asn_enc_rval_t er;
		asn_dec_rval_t rv;

		memset(&s, 0, sizeof(s));
		s.x = 1;
		er = asn_encode_to_buffer(0, syntaxes[i], &asn_DEF_S, &s, buf,
					  sizeof(buf));
		assert(er.encoded > 0 && er.encoded <= 5);
		rv = asn_decode(0, syntaxes[i], &asn_DEF_S, (void **)&back,
				buf, (size_t)er.encoded);
		assert(rv.code == RC_OK);
		check_xer(back, want);
		ASN_STRUCT_FREE(asn_DEF_S, back);

		rv = asn_decode(0, ATS_BASIC_XER, &asn_DEF_P, (void **)&p,
				xer, strlen(xer));
		assert(rv.code == RC_OK);
		er = asn_encode_to_buffer(0, syntaxes[i], &asn_DEF_P, p, buf,
					  sizeof(buf));
		assert(er.encoded > 0);
		rv = asn_decode(0, syntaxes[i], &asn_DEF_P, (void **)&q, buf,
				(size_t)er.encoded);
		assert(rv.code == RC_OK);
		assert(asn_DEF_P.op->compare_struct(&asn_DEF_P, p, q) == 0);
		ASN_STRUCT_FREE(asn_DEF_P, p);
		ASN_STRUCT_FREE(asn_DEF_P, q);
	}

	return 0;
}
