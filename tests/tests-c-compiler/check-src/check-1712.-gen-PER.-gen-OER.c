/*
 * DEFAULT and object values at the ends of asn_int_t and asn_uint_t, and an
 * object value beyond them in a field that no type refers to (it is held as
 * INTEGER_t). See 1712-int-default-wide-OK.asn1.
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

int
main() {
	const char *xer = "<P><id>18446744073709551615</id>"
			  "<value><BOOLEAN><true/></BOOLEAN></value></P>";
	int i;

	for(i = 0; i < 4; i++) {
		S_t s;
		S_t *back = 0;
		P_t *p = 0, *q = 0;
		uint8_t buf[128];
		asn_enc_rval_t er;
		asn_dec_rval_t rv;

		/* The members are absent: DEFAULT is not encoded, and the
		 * decoder gives the value of the specification */
		memset(&s, 0, sizeof(s));
		s.x = 1;
		er = asn_encode_to_buffer(0, syntaxes[i], &asn_DEF_S, &s, buf,
					  sizeof(buf));
		assert(er.encoded > 0 && er.encoded <= 5);
		rv = asn_decode(0, syntaxes[i], &asn_DEF_S, (void **)&back,
				buf, (size_t)er.encoded);
		assert(rv.code == RC_OK);
		assert(back->a && *back->a == INT64_MAX);
		assert(back->b && *back->b == INT64_MIN);
		assert(back->c && *back->c == UINT64_MAX);
		/* The default value written out is the same encoding */
		{
			uint8_t again[128];
			asn_enc_rval_t er2 = asn_encode_to_buffer(0,
				syntaxes[i], &asn_DEF_S, back, again,
				sizeof(again));
			assert(er2.encoded == er.encoded);
			assert(memcmp(buf, again, er.encoded) == 0);
		}
		ASN_STRUCT_FREE(asn_DEF_S, back);

		/* The open type of the object with the id 2^64-1 */
		rv = asn_decode(0, ATS_BASIC_XER, &asn_DEF_P, (void **)&p,
				xer, strlen(xer));
		assert(rv.code == RC_OK);
		assert(p->id == UINT64_MAX);
		er = asn_encode_to_buffer(0, syntaxes[i], &asn_DEF_P, p, buf,
					  sizeof(buf));
		assert(er.encoded > 0);
		rv = asn_decode(0, syntaxes[i], &asn_DEF_P, (void **)&q, buf,
				(size_t)er.encoded);
		assert(rv.code == RC_OK);
		assert(q->id == UINT64_MAX);
		assert(asn_DEF_P.op->compare_struct(&asn_DEF_P, p, q) == 0);
		ASN_STRUCT_FREE(asn_DEF_P, p);
		ASN_STRUCT_FREE(asn_DEF_P, q);
	}

	return 0;
}
