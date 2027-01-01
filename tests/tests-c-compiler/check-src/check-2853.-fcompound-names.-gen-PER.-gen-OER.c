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

/*
 * With EXTENSIBILITY IMPLIED a [[ ]] group has no extension marker of its
 * own (X.680 13.4, X.691 19.9, X.696 16.5.2): these are the octets of the
 * module with every marker written out.
 */
int
main(void) {
	static const struct {
		enum asn_transfer_syntax syntax;
		const char *data;
		size_t len;
	} expect[] = {
		{ ATS_DER,
		  "\x30\x22\xa0\x09\x80\x01\x01\x81\x01\x02\x82\x01"
		  "\xff\xa1\x0b\x80\x01\x01\x81\x01\x02\x82\x01\xff"
		  "\x83\x00\xa2\x08\x80\x01\x01\xa1\x03\x80\x01\x03", 36 },
		{ ATS_CANONICAL_OER,
		  "\x00\x80\x01\x01\x02\x07\x80\x04\x80\x01\x02\xff"
		  "\x80\x01\x01\x02\x06\xc0\x04\x80\x01\x02\xff\x01"
		  "\x80\x80\x01\x01\x02\x07\x80\x03\x00\x01\x03", 35 },
		{ ATS_UNALIGNED_CANONICAL_PER,
		  "\x40\x40\x40\x40\xe0\x20\x50\x20\x20\x20\x70\x38"
		  "\x08\x14\x00\x18\x08\x08\x08\x08\x18\x04\x0c\x00", 24 },
		{ ATS_ALIGNED_CANONICAL_PER,
		  "\x40\x01\x01\x01\x04\x80\x01\x02\x80\x80\x01\x01"
		  "\x03\x80\x04\x80\x01\x02\x80\x01\x80\x80\x01\x01"
		  "\x01\x03\x00\x01\x03", 29 },
	};
	const char *xml =
		"<T><g><a>1</a><b>2</b><c><true/></c></g>"
		"<s><a>1</a><b>2</b><c><true/></c><d/></s>"
		"<n><a>1</a><b><x>3</x></b></n></T>";
	T_t *a = 0;
	asn_dec_rval_t rd;
	unsigned int i;

	rd = xer_decode(0, &asn_DEF_T, (void **)&a, xml, strlen(xml));
	assert(rd.code == RC_OK);

	for(i = 0; i < sizeof(expect) / sizeof(expect[0]); i++) {
		T_t *b = 0;
		asn_enc_rval_t er;

		len = 0;
		er = asn_encode(0, expect[i].syntax, &asn_DEF_T, a, save, 0);
		assert(er.encoded == (ssize_t)len);
		assert(len == expect[i].len);
		assert(memcmp(buf, expect[i].data, len) == 0);

		rd = asn_decode(0, expect[i].syntax, &asn_DEF_T, (void **)&b,
			expect[i].data, expect[i].len);
		assert(rd.code == RC_OK && rd.consumed == expect[i].len);
		assert(asn_DEF_T.op->compare_struct(&asn_DEF_T, a, b) == 0);
		ASN_STRUCT_FREE(asn_DEF_T, b);
	}
	ASN_STRUCT_FREE(asn_DEF_T, a);

	return 0;
}
