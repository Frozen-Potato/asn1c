#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <T.h>

static unsigned char buf[256];
static size_t len;

static int
save(const void *data, size_t size, void *key) {
	(void)key;
	assert(len + size <= sizeof(buf));
	memcpy(buf + len, data, size);
	len += size;
	return 0;
}

/* Encode the value, decode it again, return the number of octets */
static size_t
round_trip(enum asn_transfer_syntax syntax, const char *xml) {
	T_t *a = 0, *b = 0;
	asn_dec_rval_t rd;
	asn_enc_rval_t er;

	rd = xer_decode(0, &asn_DEF_T, (void **)&a, xml, strlen(xml));
	assert(rd.code == RC_OK);
	assert(asn_check_constraints(&asn_DEF_T, a, 0, 0) == 0);
	len = 0;
	er = asn_encode(0, syntax, &asn_DEF_T, a, save, 0);
	assert(er.encoded == (ssize_t)len);
	rd = asn_decode(0, syntax, &asn_DEF_T, (void **)&b, buf, len);
	assert(rd.code == RC_OK);
	assert(asn_DEF_T.op->compare_struct(&asn_DEF_T, a, b) == 0);
	ASN_STRUCT_FREE(asn_DEF_T, a);
	ASN_STRUCT_FREE(asn_DEF_T, b);
	return len;
}

int
main(void) {
	static const enum asn_transfer_syntax syntax[] = {
		ATS_DER, ATS_UNALIGNED_CANONICAL_PER,
		ATS_ALIGNED_CANONICAL_PER, ATS_CANONICAL_OER
	};
	/* the DEFAULT values, SET OF in another order */
	const char *dflt = "<T><a><INTEGER>1</INTEGER><INTEGER>9</INTEGER></a>"
		"<b><My>2</My><My>3</My></b>"
		"<c><SEQUENCE><z>1</z></SEQUENCE></c><d><x>4</x></d>"
		"<e><r/><p/></e></T>";
	const char *other = "<T><a><INTEGER>9</INTEGER><INTEGER>1</INTEGER></a>"
		"</T>";
	unsigned int i;

	for(i = 0; i < sizeof(syntax) / sizeof(syntax[0]); i++) {
		size_t absent = round_trip(syntax[i], "<T/>");
		assert(round_trip(syntax[i], dflt) == absent);
		assert(round_trip(syntax[i], other) > absent);
	}

	return 0;
}
