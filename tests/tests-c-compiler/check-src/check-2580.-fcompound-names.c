/*
 * The order of the components in BER and XER (X.690 8.9.2), see
 * 2580-extension-order-OK.asn1: a known component which comes late or again
 * is refused, unless it can be an addition of a later version.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <All.h>
#include <Held.h>
#include <Two.h>
#include <Root.h>
#include <Tail.h>
#include <Pick.h>
#include <Long.h>
#include <Single.h>
#include <Must.h>

#define OK 1
#define NO 0

/*
 * The content octets of the SEQUENCE in hexadecimal, and the DER encoding of
 * what is read, without the outer tag and length (0: refused).
 */
static const struct {
	const asn_TYPE_descriptor_t *td;
	const char *in;
	const char *out;
} ber[] = {
#define A "020101"
#define O "a003020102"
#define B "0101ff"
#define C "0500"
#define D "0900"
#define E "a103020105"
	/* In order */
	{&asn_DEF_All, A O B C D E, A O B C D E},
	{&asn_DEF_All, A B D, A B D},
	/* Late, in one group or in an earlier one */
	{&asn_DEF_All, A C B, 0},
	{&asn_DEF_All, A D B, 0},
	{&asn_DEF_All, A E D, 0},
	{&asn_DEF_All, A B O, 0},
	{&asn_DEF_All, A E C, 0},
	/* Again */
	{&asn_DEF_All, A O O, 0},
	{&asn_DEF_All, A B B, 0},
	{&asn_DEF_All, A B D B, 0},
	/* After the last component */
	{&asn_DEF_All, A B C D E B, 0},
	/* Anything may follow an unknown element (here [9]) */
	{&asn_DEF_All, A "a9020500" B, A},
	{&asn_DEF_All, A D "a9020500" B, A D},
	{&asn_DEF_All, A B C D E "a9020500" B, A B C D E},
	/* "c" is mandatory: a later version may add either tag after it */
	{&asn_DEF_Held, A B "020102", A B "020102"},
	/* "b" after "c" is such an addition: it is not stored in "b" */
	{&asn_DEF_Held, A "020102" B, A "020102"},
	/* neither does a second "b" replace the first */
	{&asn_DEF_Held, A B "020102" B, A B "020102"},
	/* Additions outside [[ ]] */
	{&asn_DEF_Single, A B C D E, A B C D E},
	{&asn_DEF_Single, A C B, 0},
	{&asn_DEF_Single, A D B, 0},
	{&asn_DEF_Single, A E D, 0},
	{&asn_DEF_Single, A B B, 0},
	{&asn_DEF_Single, A "a9020500" B, A},
	/* "u" (here C) is mandatory: "b" may follow as a later addition */
	{&asn_DEF_Must, A B C E D, A B C E D},
	{&asn_DEF_Must, A C B, A C},
	{&asn_DEF_Must, A C D E, 0},
	/* [1] after "z" is a later addition, so [0] after it is one too */
	{&asn_DEF_Two, A "a103020105" "a303020102" "a003020103" "a103020106"
		"a003020107", A "a103020105" "a303020102" "a003020103"},
	{&asn_DEF_Two, A "a303020102" "a103020105" "a403020104",
		A "a303020102"},
	/* The root */
	{&asn_DEF_Root, A, A},
	{&asn_DEF_Root, A A, 0},
	{&asn_DEF_Root, A B A, A},
	/* With components after the additions */
	{&asn_DEF_Tail, A B C "a2020500", A B C "a2020500"},
	{&asn_DEF_Tail, A C B "a2020500", 0},
	{&asn_DEF_Tail, B A "a2020500", 0},
	{&asn_DEF_Tail, A B "a9020500" A "a2020500", A B "a2020500"},
	/* An untagged CHOICE has the tags of its alternatives */
	{&asn_DEF_Pick, A "a3020500" C, A "a3020500" C},
	{&asn_DEF_Pick, A C "a3020500", 0},
	{&asn_DEF_Pick, A C "a4020500", 0},
	/* Far apart */
	{&asn_DEF_Long, A "aa020500" "b3020500", A "aa020500" "b3020500"},
	{&asn_DEF_Long, A "b3020500" "aa020500", 0},
	{&asn_DEF_Long, A "ab020500" "aa020500", 0},
	{&asn_DEF_Long, A "aa020500" "b3020500" "aa020500", 0},
#undef A
#undef O
#undef B
#undef C
#undef D
#undef E
};

static const struct {
	const asn_TYPE_descriptor_t *td;
	const char *in;		/* The components */
	int ok;
} xer[] = {
#define A "<a>1</a>"
#define O "<o>2</o>"
#define B "<b><true/></b>"
#define C "<c/>"
#define D "<d>0</d>"
#define E "<e>5</e>"
	{&asn_DEF_All, A O B C D E, OK},
	{&asn_DEF_All, A C B, NO},
	{&asn_DEF_All, A D B, NO},
	{&asn_DEF_All, A E D, NO},
	{&asn_DEF_All, A B O, NO},
	{&asn_DEF_All, A O O, NO},
	{&asn_DEF_All, A B B, NO},
	{&asn_DEF_All, A B D B, NO},
	{&asn_DEF_All, A B C D E B, NO},
	/* A later addition has a name of its own (X.680 25.14) */
	{&asn_DEF_All, A "<n/>" D "<n><b/></n>" E, OK},
	{&asn_DEF_All, A D "<n/>" B, NO},
	{&asn_DEF_Held, A B "<c>2</c>", OK},
	{&asn_DEF_Held, A "<c>2</c>" B, NO},
	{&asn_DEF_Root, A A, NO},
	{&asn_DEF_Single, A B C D E, OK},
	{&asn_DEF_Single, A C B, NO},
	{&asn_DEF_Single, A D B, NO},
	{&asn_DEF_Must, A C B, NO},
	{&asn_DEF_Root, A "<n/>", OK},
	{&asn_DEF_Tail, A B C "<z/>", OK},
	{&asn_DEF_Tail, A C B "<z/>", NO},
	{&asn_DEF_Pick, A "<h><x/></h>" C, OK},
	{&asn_DEF_Pick, A C "<h><x/></h>", NO},
	{&asn_DEF_Long, A "<m9/><m0/>", NO},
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

/*
 * Decode, the first (split) octets alone at first. A value which is read is
 * written in DER to (der), its length is returned, else -1.
 */
static ssize_t
decode(const asn_TYPE_descriptor_t *td, const uint8_t *buf, size_t size,
	   size_t split, uint8_t *der, size_t der_size) {
	void *st = 0;
	uint8_t *copy = malloc(split ? split : 1);
	asn_dec_rval_t rv;
	asn_enc_rval_t er;
	ssize_t len = -1;

	assert(copy);
	memcpy(copy, buf, split);	/* No reading beyond the first part */
	rv = ber_decode(0, td, &st, copy, split);
	free(copy);
	if(rv.code == RC_WMORE)
		rv = ber_decode(0, td, &st, buf + rv.consumed, size - rv.consumed);
	else if(split < size)
		rv.code = RC_FAIL;	/* Ends (or fails) before the end */
	if(rv.code == RC_OK) {
		er = der_encode_to_buffer(td, st, der, der_size);
		assert(er.encoded >= 0);
		len = er.encoded;
	}
	ASN_STRUCT_FREE(*td, st);
	return len;
}

static int
check_ber(size_t n, int indefinite) {
	uint8_t content[64], buf[80], want[80], der[80];
	size_t len = unhex(content, ber[n].in);
	size_t size = 0, split;
	size_t wlen = 0;
	int bad = 0;

	buf[size++] = 0x30;
	buf[size++] = indefinite ? 0x80 : (uint8_t)len;
	memcpy(buf + size, content, len);
	size += len;
	if(indefinite) {
		buf[size++] = 0;
		buf[size++] = 0;
	}
	if(ber[n].out) {
		wlen = unhex(want + 2, ber[n].out);
		want[0] = 0x30;
		want[1] = (uint8_t)wlen;
		wlen += 2;
	}
	/* Whole, and cut at every octet */
	for(split = size + 1; split-- > 1;) {
		ssize_t got = decode(ber[n].td, buf, size, split, der, sizeof(der));
		int ok = ber[n].out
			? got == (ssize_t)wlen && memcmp(der, want, wlen) == 0
			: got < 0;
		if(!ok) {
			printf("BER %zu %s %s %s split %zu of %zu: got %zd\n", n,
				ber[n].td->name, ber[n].in,
				indefinite ? "indefinite" : "definite", split, size, got);
			bad = 1;
			break;
		}
	}
	return bad;
}

static int
check_xer(size_t n) {
	char buf[256];
	size_t split;
	int len = snprintf(buf, sizeof(buf), "<%s>%s</%s>", xer[n].td->xml_tag,
		xer[n].in, xer[n].td->xml_tag);
	assert(len > 0 && (size_t)len < sizeof(buf));
	/* Whole, and cut at every octet */
	for(split = (size_t)len + 1; split-- > 1;) {
		void *st = 0;
		asn_dec_rval_t rv = xer_decode(0, xer[n].td, &st, buf, split);
		if(rv.code == RC_WMORE && split < (size_t)len)
			rv = xer_decode(0, xer[n].td, &st, buf + rv.consumed,
				(size_t)len - rv.consumed);
		else if(split < (size_t)len)
			rv.code = RC_FAIL;
		ASN_STRUCT_FREE(*xer[n].td, st);
		if((rv.code == RC_OK) != xer[n].ok) {
			printf("XER %zu %s split %zu: rc %d\n", n, buf, split,
				(int)rv.code);
			return 1;
		}
	}
	return 0;
}

int
main(void) {
	size_t n;
	int bad = 0;

	setvbuf(stdout, 0, _IONBF, 0);
	for(n = 0; n < sizeof(ber) / sizeof(ber[0]); n++) {
		bad += check_ber(n, 0);
		bad += check_ber(n, 1);
	}
	for(n = 0; n < sizeof(xer) / sizeof(xer[0]); n++)
		bad += check_xer(n);
	printf("%d wrong\n", bad);
	assert(!bad);
	return 0;
}
