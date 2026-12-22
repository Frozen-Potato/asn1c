/*
 * A type written in an object of an object set is decoded with the descriptor
 * of the open type member that holds it (KNOWN-ISSUES row 595). The shared
 * descriptor of REAL stored 8 octets into a float, over the decoder context
 * after the union, and it has no EXPLICIT tag and no SIZE lower bound.
 * See 1660-object-set-own-descriptor-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Holder.h>
#include <Third.h>

static const enum asn_transfer_syntax syntaxes[4] = {
	ATS_DER, ATS_CANONICAL_OER, ATS_UNALIGNED_CANONICAL_PER,
	ATS_ALIGNED_CANONICAL_PER };

static const struct row {
	const char *value;	/* the XER of the open type */
	const char *octets[4];	/* of the value of <v> in Holder */
} rows[] = {
	{ "<id>1</id><v><REAL>1.5E0</REAL></v>",
	  { "300a800101a105090380ff03", "0101043fc00000",
	    "0101040380ff03", "0101040380ff03" } },
	{ "<id>2</id><v><INTEGER>4294967295</INTEGER></v>",
	  { "300c800102a107020500ffffffff", "010204ffffffff",
	    "010204ffffffff", "010205c0ffffffff" } },
	{ "<id>3</id><v><INTEGER>18446744073709551615</INTEGER></v>",
	  { "3010800103a10b020900ffffffffffffffff", "010308ffffffffffffffff",
	    "010308ffffffffffffffff", "010309e0ffffffffffffffff" } },
	{ "<id>4</id><v><REAL>1.5E0</REAL></v>",
	  { "300c800104a107a105090380ff03", "0104043fc00000",
	    "0104040380ff03", "0104040380ff03" } },
	{ "<id>5</id><v><INTEGER>4294967295</INTEGER></v>",
	  { "300e800105a109a407020500ffffffff", "010504ffffffff",
	    "010504ffffffff", "010505c0ffffffff" } },
	/* one bit is sent, the decoder adds 0 bits up to SIZE (3..8), which
	 * flags_padded() checks: CANONICAL-XER leaves the trailing 0 bits out */
	{ "<id>6</id><v><Flags>1</Flags></v>",
	  { "3009800106a10403020780", "010603020580", "01060110",
	    "0106020080" } },
};

static size_t
unhex(const char *h, unsigned char *out) {
	size_t n;
	unsigned int b;
	for(n = 0; h[2 * n]; n++) {
		assert(sscanf(h + 2 * n, "%2x", &b) == 1);
		out[n] = b;
	}
	return n;
}

static void
flags_padded(size_t row, const BIT_STRING_t *bs) {
	if(row == 5) assert(bs->size * 8 - bs->bits_unused == 3);
}

static size_t
encode(enum asn_transfer_syntax ts, asn_TYPE_descriptor_t *td,
	   const void *s, unsigned char *buf, size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, ts, td, s, buf, size);
	assert(er.encoded > 0 && (size_t)er.encoded <= size);
	return er.encoded;
}

static void *
decode(enum asn_transfer_syntax ts, asn_TYPE_descriptor_t *td,
	   const void *buf, size_t size) {
	void *s = 0;
	asn_dec_rval_t rv = asn_decode(0, ts, td, &s, buf, size);
	assert(rv.code == RC_OK);
	assert(rv.consumed == size);
	return s;
}

static void
untouched(const void *ctx, size_t size) {
	const unsigned char *p = ctx;
	size_t i;
	for(i = 0; i < size; i++) assert(p[i] == 0);
}

static void
check_xer(asn_TYPE_descriptor_t *td, const void *s, const char *want) {
	unsigned char buf[1024];
	size_t n = encode(ATS_CANONICAL_XER, td, s, buf, sizeof(buf));
	if(n != strlen(want) || memcmp(buf, want, n)) {
		printf("XER %.*s, want %s\n", (int)n, buf, want);
		fflush(stdout);
		assert(!"the value came back changed");
	}
}

int
main(void) {
	size_t i, k;

	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		char xer[300];
		unsigned char octets[64], buf[64];
		Holder_t *h;

		printf("row %zu: %s\n", i, rows[i].value);
		snprintf(xer, sizeof(xer), "<Holder>%s</Holder>", rows[i].value);

		h = decode(ATS_CANONICAL_XER, &asn_DEF_Holder, xer, strlen(xer));
		untouched(&h->v._asn_ctx, sizeof(h->v._asn_ctx));
		flags_padded(i, (const BIT_STRING_t *)&h->v.choice.Flags);
		check_xer(&asn_DEF_Holder, h, xer);
		for(k = 0; k < 4; k++) {
			size_t n = unhex(rows[i].octets[k], octets);
			Holder_t *d;
			assert(encode(syntaxes[k], &asn_DEF_Holder, h, buf,
					sizeof(buf)) == n);
			assert(!memcmp(buf, octets, n));
			d = decode(syntaxes[k], &asn_DEF_Holder, octets, n);
			untouched(&d->v._asn_ctx, sizeof(d->v._asn_ctx));
			flags_padded(i, (const BIT_STRING_t *)&d->v.choice.Flags);
			check_xer(&asn_DEF_Holder, d, xer);
			ASN_STRUCT_FREE(asn_DEF_Holder, d);
		}
		ASN_STRUCT_FREE(asn_DEF_Holder, h);
	}

	/* the second field of Pairs and the set Only have no open type: their
	 * tables name shared descriptors, and the type that uses them works */
	{
		static const char xer[] =
			"<Third><id>1</id><p><BOOLEAN><true/></BOOLEAN></p>"
			"<o>1</o></Third>";
		Third_t *t = decode(ATS_CANONICAL_XER, &asn_DEF_Third,
			xer, sizeof(xer) - 1);
		check_xer(&asn_DEF_Third, t, xer);
		ASN_STRUCT_FREE(asn_DEF_Third, t);
	}

	return 0;
}
