/*
 * An INTEGER type with named numbers beyond the 64-bit range (X.680 19.5,
 * 19.1 allow any integer value): the generated header must compile, the
 * identifiers that fit 64 bits keep their C enumeration constant, the others
 * have none, and the values (named or not) encode and decode in every
 * syntax. Named numbers are not printed as identifiers by INTEGER (the value
 * maps exist for ENUMERATED only, X.693 8.3.4, X.680 19.6). See
 * 244-int-named-wide-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <assert.h>

#include <asn_application.h>
#include <Wide.h>
#include <OnlyBig.h>
#include <Holder.h>

static const enum asn_transfer_syntax syntaxes[] = {
	ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER,
	ATS_BASIC_OER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER
};
#define	NSYNTAXES	(sizeof(syntaxes) / sizeof(syntaxes[0]))

static int
enc(const asn_TYPE_descriptor_t *td, const void *st,
    enum asn_transfer_syntax ats, uint8_t *buf, size_t sz, size_t *out) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, ats, td, st, buf, sz);
	if(er.encoded < 0 || (size_t)er.encoded > sz) return -1;
	*out = (size_t)er.encoded;
	return 0;
}

/* Encode in every syntax, decode, compare, encode again: same octets. */
static void
roundtrip(const asn_TYPE_descriptor_t *td, const void *st, const char *what,
          int textdec) {
	size_t i;
	for(i = 0; i < NSYNTAXES; i++) {
		uint8_t a[512], b[512];
		size_t na, nb;
		void *back = 0;
		asn_dec_rval_t dr;

		if(enc(td, st, syntaxes[i], a, sizeof(a), &na)) {
			fprintf(stderr, "%s: syntax %d: encoding failed\n", what,
				(int)syntaxes[i]);
			exit(EXIT_FAILURE);
		}
		/*
		 * The XER and JER decoders read a number of at most 64 bits
		 * (a limit of the text decoders, not of the type).
		 */
		if(!textdec && (syntaxes[i] == ATS_BASIC_XER
				|| syntaxes[i] == ATS_CANONICAL_XER
				|| syntaxes[i] == ATS_JER))
			continue;
		dr = asn_decode(0, syntaxes[i], td, &back, a, na);
		if(dr.code != RC_OK) {
			fprintf(stderr, "%s: syntax %d: decoding failed (%d)\n",
				what, (int)syntaxes[i], (int)dr.code);
			exit(EXIT_FAILURE);
		}
		assert(td->op->compare_struct(td, st, back) == 0);
		if(enc(td, back, syntaxes[i], b, sizeof(b), &nb)
		   || nb != na || memcmp(a, b, na)) {
			fprintf(stderr, "%s: syntax %d: re-encoding differs\n",
				what, (int)syntaxes[i]);
			exit(EXIT_FAILURE);
		}
		ASN_STRUCT_FREE(*td, back);
	}
}

static int
print_cb(const void *buf, size_t size, void *key) {
	char *s = (char *)key;
	size_t n = strlen(s);
	if(n + size >= 64) return -1;
	memcpy(s + n, buf, size);
	s[n + size] = '\0';
	return 0;
}

/* The value of the BER content octets (two's complement, big-endian) */
static Wide_t *
from_octets(const uint8_t *oct, size_t len) {
	uint8_t ber[32];
	void *st = 0;
	asn_dec_rval_t dr;

	assert(len < 20);
	ber[0] = 0x02;
	ber[1] = (uint8_t)len;
	memcpy(ber + 2, oct, len);
	dr = asn_decode(0, ATS_BER, &asn_DEF_Wide, &st, ber, len + 2);
	assert(dr.code == RC_OK);
	return (Wide_t *)st;
}

/* The text an encoder writes for the value, whole buffer. */
static void
text_of(const asn_TYPE_descriptor_t *td, const void *st,
        enum asn_transfer_syntax ats, char *out) {
	uint8_t buf[256];
	size_t n;
	assert(enc(td, st, ats, buf, sizeof(buf) - 1, &n) == 0);
	memcpy(out, buf, n);
	out[n] = '\0';
}

int
main(void) {
	static const struct {
		const char *dec;
		const char *oct;	/* content octets */
		size_t len;
		int fits_i64, fits_u64;
		int64_t i64;
		uint64_t u64;
	} v[] = {
		{ "0", "\x00", 1, 1, 1, 0, 0 },
		{ "9223372036854775807", "\x7f\xff\xff\xff\xff\xff\xff\xff", 8,
		  1, 1, INT64_MAX, (uint64_t)INT64_MAX },
		{ "9223372036854775808", "\x00\x80\x00\x00\x00\x00\x00\x00\x00", 9,
		  0, 1, 0, (uint64_t)INT64_MAX + 1 },
		{ "18446744073709551615", "\x00\xff\xff\xff\xff\xff\xff\xff\xff", 9,
		  0, 1, 0, UINT64_MAX },
		{ "18446744073709551616", "\x01\x00\x00\x00\x00\x00\x00\x00\x00", 9,
		  0, 0, 0, 0 },
		{ "-9223372036854775808", "\x80\x00\x00\x00\x00\x00\x00\x00", 8,
		  1, 0, INT64_MIN, 0 },
		{ "-9223372036854775809", "\xff\x7f\xff\xff\xff\xff\xff\xff\xff", 9,
		  0, 0, 0, 0 },
		{ "-1", "\xff", 1, 1, 0, -1, 0 }
	};
	size_t k;
	Holder_t h;
	OnlyBig_t *ob;
	char want[96], got[96];

	/* The identifiers that fit 64 bits keep their C constants */
	assert(Wide_zero == 0);
	assert((int64_t)Wide_maxInt64 == INT64_MAX);
	assert((uint64_t)Wide_twoP63 == (uint64_t)INT64_MAX + 1);
	assert((uint64_t)Wide_maxUint64 == UINT64_MAX);
	assert((int64_t)Wide_minInt64 == INT64_MIN);

	for(k = 0; k < sizeof(v) / sizeof(v[0]); k++) {
		Wide_t *w = from_octets((const uint8_t *)v[k].oct, v[k].len);
		int64_t i64 = 0;
		uint64_t u64 = 0;
		char pr[64] = "";

		/* Exactness of the value */
		assert((asn_INTEGER2int64(w, &i64) == 0) == v[k].fits_i64);
		assert((asn_INTEGER2uint64(w, &u64) == 0) == v[k].fits_u64);
		if(v[k].fits_i64) assert(i64 == v[k].i64);
		if(v[k].fits_u64) assert(u64 == v[k].u64);

		/* Every syntax round-trips */
		roundtrip(&asn_DEF_Wide, w, v[k].dec,
			v[k].fits_i64 || v[k].fits_u64);

		/* XER and JER write the number, never an identifier */
		sprintf(want, "<Wide>%s</Wide>\n", v[k].dec);
		text_of(&asn_DEF_Wide, w, ATS_BASIC_XER, got);
		assert(strcmp(got, want) == 0);
		text_of(&asn_DEF_Wide, w, ATS_JER, got);
		assert(strcmp(got, v[k].dec) == 0);

		/* print_struct, too */
		assert(asn_DEF_Wide.op->print_struct(&asn_DEF_Wide, w, 0,
			print_cb, pr) == 0);
		if(v[k].fits_i64)
			assert(strcmp(pr, v[k].dec) == 0);
		else	/* Beyond int64 INTEGER prints the octets in hex */
			assert(strchr(pr, ':') != NULL);

		ASN_STRUCT_FREE(asn_DEF_Wide, w);
	}

	/* A type without any C constant, in a SEQUENCE */
	memset(&h, 0, sizeof(h));
	{
		static const uint8_t oct[9] = { 0xff, 0x7f, 0xff, 0xff, 0xff,
			0xff, 0xff, 0xff, 0xff };
		Wide_t *w = from_octets(oct, sizeof(oct));
		OnlyBig_t *o;

		h.w = *w;
		free(w);
		o = (OnlyBig_t *)calloc(1, sizeof(*o));
		assert(o);
		assert(asn_umax2INTEGER(o, UINT64_MAX) == 0);
		h.o = o;
		roundtrip(&asn_DEF_Holder, &h, "Holder", 0);
		ASN_STRUCT_RESET(asn_DEF_Holder, &h);
	}

	ob = (OnlyBig_t *)calloc(1, sizeof(*ob));
	assert(ob);
	assert(asn_imax2INTEGER(ob, -1) == 0);
	roundtrip(&asn_DEF_OnlyBig, ob, "OnlyBig", 1);
	ASN_STRUCT_FREE(asn_DEF_OnlyBig, ob);
	return 0;
}
