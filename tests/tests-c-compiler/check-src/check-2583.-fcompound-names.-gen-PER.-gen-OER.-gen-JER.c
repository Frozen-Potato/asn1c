/*
 * Several tags around the open type of a component with a component relation,
 * see 2583-open-type-two-tags-OK.asn1: BER and DER have all the tags which are
 * written (X.680 31.2.7), the other rules none of them.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Hand34.h>
#include <Plain.h>
#include <Ea.h>
#include <Eb.h>
#include <Ec.h>
#include <Ed.h>
#include <Ej.h>
#include <Ek.h>
#include <E3.h>
#include <Etwice.h>
#include <Epar.h>
#include <Eset.h>
#include <Ech.h>
#include <Elist.h>
#include <Ia.h>
#include <Ib.h>
#include <Ii.h>
#include <Ij.h>
#include <Aa.h>
#include <Ab.h>
#include <Ad.h>
#include <Aj.h>

/* The id and the value 5 of INTEGER; the DER encoding of the whole value */
static const struct {
	const asn_TYPE_descriptor_t *td;
	const char *der;
	int tags;	/* the number of tags around the value */
	int same;	/* encoded like Plain by the rules without tags */
} rows[] = {
	{&asn_DEF_Ea, "300a020101a305a403020105", 2, 1},
	{&asn_DEF_Eb, "300a020101a305a403020105", 2, 1},
	{&asn_DEF_Ec, "3008020101a303020105", 1, 1},
	{&asn_DEF_Ed, "3008020101a503020105", 1, 1},
	{&asn_DEF_Ej, "300a020101a305a503020105", 2, 1},
	{&asn_DEF_Ek, "3008020101a303020105", 1, 1},
	{&asn_DEF_E3, "300c020101a207a305a403020105", 3, 1},
	{&asn_DEF_Etwice, "300a020101a605a503020105", 2, 1},
	{&asn_DEF_Epar, "300a020101a305a403020105", 2, 1},
	{&asn_DEF_Eset, "310ca003020101a305a403020105", 2, 0},
	{&asn_DEF_Ech, "300a020101a305a403020105", 2, 0},
	{&asn_DEF_Elist, "300c0201013007a305a403020105", 2, 0},
	{&asn_DEF_Ia, "3008020101a303020105", 1, 1},
	{&asn_DEF_Ib, "300a020101a305a403020105", 2, 1},
	{&asn_DEF_Ii, "3008020101a303020105", 1, 1},
	{&asn_DEF_Ij, "300a020101a305a503020105", 2, 1},
	{&asn_DEF_Aa, "3008020101a303020105", 1, 1},
	{&asn_DEF_Ab, "300a020101a305a403020105", 2, 1},
	{&asn_DEF_Ad, "3008800101a103020105", 1, 1},
	{&asn_DEF_Aj, "300a020101a305a503020105", 2, 1},
};

static size_t
unhex(uint8_t *out, const char *in) {
	size_t n;
	for(n = 0; in[2 * n]; n++) {
		unsigned v;
		int r = sscanf(in + 2 * n, "%2x", &v);
		assert(r == 1);
		out[n] = (uint8_t)v;
	}
	return n;
}

/* Every constructed TLV of (in) with the indefinite length, as in CER */
static size_t
indefinite(uint8_t *out, const uint8_t *in, size_t size) {
	size_t n = 0;
	while(size) {
		size_t len = in[1];
		assert(len < 0x80 && len + 2 <= size);
		if(in[0] & 0x20) {
			out[n++] = in[0];
			out[n++] = 0x80;
			n += indefinite(out + n, in + 2, len);
			out[n++] = 0;
			out[n++] = 0;
		} else {
			memcpy(out + n, in, len + 2);
			n += len + 2;
		}
		in += len + 2;
		size -= len + 2;
	}
	return n;
}

/*
 * Decode, the first (split) octets alone at first. Returns the code, and the
 * DER encoding of a value which is read.
 */
static int
decode(const asn_TYPE_descriptor_t *td, const uint8_t *buf, size_t size,
	   size_t split, uint8_t *der, size_t der_size, size_t *der_len) {
	void *st = 0;
	uint8_t *copy = malloc(split ? split : 1);
	asn_dec_rval_t rv;

	assert(copy);
	memcpy(copy, buf, split);
	rv = ber_decode(0, td, &st, copy, split);
	free(copy);
	if(rv.code == RC_WMORE && split < size) {
		size_t used = rv.consumed;
		copy = malloc(size - used);
		assert(copy);
		memcpy(copy, buf + used, size - used);
		rv = ber_decode(0, td, &st, copy, size - used);
		free(copy);
	}
	if(rv.code == RC_OK) {
		asn_enc_rval_t er = der_encode_to_buffer(td, st, der, der_size);
		assert(er.encoded >= 0);
		*der_len = (size_t)er.encoded;
	}
	ASN_STRUCT_FREE(*td, st);
	return rv.code;
}

static void
check_ber(const asn_TYPE_descriptor_t *td, const uint8_t *buf, size_t size,
		  const uint8_t *der, size_t der_len) {
	size_t split;
	for(split = size; split > 0; split--) {
		uint8_t out[64];
		size_t len = 0;
		int code = decode(td, buf, size, split, out, sizeof(out), &len);
		if(code != RC_OK || len != der_len || memcmp(out, der, len)) {
			printf("%s: split %zu of %zu: rc %d len %zu\n", td->name,
				split, size, code, len);
			assert(!"decoding");
		}
		/* All but the whole of it wants more */
		if(split < size) {
			void *st = 0;
			asn_dec_rval_t rv = ber_decode(0, td, &st, buf, split);
			assert(rv.code == RC_WMORE);
			ASN_STRUCT_FREE(*td, st);
		}
	}
}

/* Each octet of the tags and lengths wrong, one at a time */
static void
check_broken(const asn_TYPE_descriptor_t *td, const uint8_t *der, size_t len,
			 size_t tags) {
	uint8_t buf[64], out[64];
	size_t olen, i;
	/* the value is the last three octets, the wrappers stand before it */
	size_t first = len - 3 - 2 * tags;

	for(i = first; i < len - 3; i++) {
		memcpy(buf, der, len);
		buf[i] ^= (i - first) & 1 ? 1 : 2;	/* a length, or a tag */
		if(decode(td, buf, len, len, out, sizeof(out), &olen) == RC_OK) {
			printf("%s: octet %zu changed, accepted\n", td->name, i);
			assert(!"accepted");
		}
	}
}

static void
round_trip(const asn_TYPE_descriptor_t *td, const void *st,
		   enum asn_transfer_syntax syntax, const uint8_t *der, size_t der_len) {
	uint8_t buf[256], out[64];
	void *back = 0;
	asn_enc_rval_t er;
	asn_dec_rval_t rv;
	asn_encode_to_new_buffer_result_t r =
		asn_encode_to_new_buffer(0, syntax, td, st);

	if(r.result.encoded <= 0) printf("%s: syntax %d not encoded\n", td->name, (int)syntax);
	assert(r.result.encoded > 0 && (size_t)r.result.encoded <= sizeof(buf));
	rv = asn_decode(0, syntax, td, &back, r.buffer, (size_t)r.result.encoded);
	if(rv.code != RC_OK) {
		printf("%s: syntax %d: rc %d\n", td->name, (int)syntax, (int)rv.code);
		assert(rv.code == RC_OK);
	}
	er = der_encode_to_buffer(td, back, out, sizeof(out));
	assert(er.encoded == (ssize_t)der_len && !memcmp(out, der, der_len));
	ASN_STRUCT_FREE(*td, back);
	free(r.buffer);
}

/* The bytes of the value by a rule without tags */
static size_t
encoded(const asn_TYPE_descriptor_t *td, const void *st,
		enum asn_transfer_syntax syntax, uint8_t *out, size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, syntax, td, st, out, size);
	assert(er.encoded > 0 && (size_t)er.encoded <= size);
	return (size_t)er.encoded;
}

int
main(void) {
	static const enum asn_transfer_syntax all[] = {
		ATS_DER, ATS_BER, ATS_UNALIGNED_BASIC_PER,
		ATS_ALIGNED_BASIC_PER, ATS_CANONICAL_OER, ATS_BASIC_XER,
		ATS_CANONICAL_XER, ATS_JER};
	static const enum asn_transfer_syntax untagged[] = {
		ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_CANONICAL_OER};
	uint8_t pbuf[64];
	size_t plen = unhex(pbuf, "3006020101020105");
	/* Plain has no tag around its value: its id, then INTEGER 5 */
	void *plain = 0;
	asn_dec_rval_t rv;
	size_t n, k;

	setvbuf(stdout, 0, _IONBF, 0);
	rv = ber_decode(0, &asn_DEF_Plain, &plain, pbuf, plen);
	assert(rv.code == RC_OK);

	for(n = 0; n < sizeof(rows) / sizeof(rows[0]); n++) {
		const asn_TYPE_descriptor_t *td = rows[n].td;
		uint8_t der[64], cer[128];
		size_t len = unhex(der, rows[n].der);
		size_t clen = indefinite(cer, der, len);
		void *st = 0;

		printf("%s\n", td->name);
		check_ber(td, der, len, der, len);
		check_ber(td, cer, clen, der, len);
		if(!strstr(td->name, "Elist"))
			check_broken(td, der, len, (size_t)rows[n].tags);
		/* an end-of-contents octet pair is missing */
		{
			uint8_t out[64];
			size_t olen;
			assert(decode(td, cer, clen - 2, clen - 2, out, sizeof(out),
					   &olen) == RC_WMORE);
		}

		rv = ber_decode(0, td, &st, der, len);
		assert(rv.code == RC_OK);
		assert(!asn_check_constraints(td, st, 0, 0));
		for(k = 0; k < sizeof(all) / sizeof(all[0]); k++)
			round_trip(td, st, all[k], der, len);
		for(k = 0; rows[n].same && k < 3; k++) {
			uint8_t a[64], b[64];
			size_t al = encoded(td, st, untagged[k], a, sizeof(a));
			size_t bl = encoded(&asn_DEF_Plain, plain, untagged[k], b,
				sizeof(b));
			assert(al == bl && !memcmp(a, b, al));
		}
		ASN_STRUCT_FREE(*td, st);
	}

	/* The same bytes as two written tags of a type which is no open type */
	{
		uint8_t der[64], out[64];
		size_t len = unhex(der, rows[0].der);
		void *st = 0;
		asn_enc_rval_t er;
		rv = ber_decode(0, &asn_DEF_Hand34, &st, der, len);
		assert(rv.code == RC_OK);
		er = der_encode_to_buffer(&asn_DEF_Hand34, st, out, sizeof(out));
		assert(er.encoded == (ssize_t)len && !memcmp(out, der, len));
		ASN_STRUCT_FREE(asn_DEF_Hand34, st);
	}

	/* An id which the extensible set does not have */
	{
		uint8_t der[64], cer[128], out[64];
		size_t len = unhex(der, "300a020109a305a403020105");
		size_t clen = indefinite(cer, der, len);
		size_t olen;
		/* -fopen-type-unknown adds an alternative which keeps it */
		if(asn_DEF_Ea.elements[1].type->elements_count > 2) {
		check_ber(&asn_DEF_Ea, der, len, der, len);
		check_ber(&asn_DEF_Ea, cer, clen, der, len);
		{
			uint8_t bad[64];
			memcpy(bad, der, len);
			bad[7] ^= 1;	/* the inner tag */
			assert(decode(&asn_DEF_Ea, bad, len, len, out, sizeof(out),
					   &olen) == RC_FAIL);
		}
		} else {
		assert(decode(&asn_DEF_Ea, der, len, len, out, sizeof(out), &olen)
			   == RC_FAIL);
		assert(decode(&asn_DEF_Ea, cer, clen, clen, out, sizeof(out), &olen)
			   == RC_FAIL);
		}
	}

	ASN_STRUCT_FREE(asn_DEF_Plain, plain);
	return 0;
}
