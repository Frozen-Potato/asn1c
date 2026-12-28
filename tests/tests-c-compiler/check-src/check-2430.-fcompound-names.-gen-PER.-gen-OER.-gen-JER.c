/*
 * 2430: tags on a tagged open type (X.680 31.2.7 c, X.690 8.14). The value
 * of the open type is the TLV inside all the tags.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Vt.h>
#include <Vu.h>
#include <Vx.h>
#include <Vy.h>
#include <Vz.h>
#include <A.h>
#include <B.h>
#include <L.h>
#include <C.h>
#include <W.h>
#include <R.h>
#include <Vh.h>
#include <Vi.h>
#include <H.h>
#include <Ch.h>
#include <BOOLEAN.h>

static uint8_t boolean[] = { 0x01, 0x01, 0xFF };

static size_t
unhex(const char *p, uint8_t *b) {
	size_t n = 0;
	unsigned x;

	for(; *p; p += 2) {
		assert(sscanf(p, "%2x", &x) == 1);
		b[n++] = x;
	}
	return n;
}

/* Decode in, expect the DER encoding out (0: refused) */
static void
check(const asn_TYPE_descriptor_t *td, const char *in, const char *out) {
	uint8_t i[100], o[100], w[100];
	size_t n = unhex(in, i);
	void *st = 0;
	asn_dec_rval_t d = asn_decode(0, ATS_BER, td, &st, i, n);

	fprintf(stderr, "%s %s\n", td->name, in);
	if(!out) {
		assert(d.code != RC_OK);
	} else {
		size_t wn = unhex(out, w);
		asn_enc_rval_t e;
		size_t k;

		assert(d.code == RC_OK && d.consumed == n);
		e = asn_encode_to_buffer(0, ATS_DER, td, st, o, sizeof(o));
		assert(e.encoded == (ssize_t)wn && !memcmp(o, w, wn));
		/* a prefix only asks for more */
		for(k = 0; k < n; k++) {
			void *part = 0;
			assert(asn_decode(0, ATS_BER, td, &part, i, k).code
			       == RC_WMORE);
			ASN_STRUCT_FREE(*td, part);
		}
	}
	ASN_STRUCT_FREE(*td, st);
}

#define	SAME(td, x)	check(&asn_DEF_##td, x, x)

int
main(void) {
	uint8_t o[100];
	asn_enc_rval_t e;
	B_t b;
	B_t *st = 0;
	Vt_t vt;

	SAME(Vt, "A7030101FF");
	SAME(Vu, "A7030101FF");
	SAME(Vx, "A5030101FF");
	SAME(Vy, "A505A7030101FF");
	SAME(Vz, "7F64030101FF");
	SAME(B, "3005A7030101FF");
	SAME(A, "3005A1030101FF");
	SAME(A, "3005A2030101FF");
	SAME(A, "3005A3030101FF");
	SAME(A, "3005A4030101FF");
	SAME(L, "3005A5030101FF");
	SAME(C, "A1030101FF");
	SAME(C, "A2030101FF");
	SAME(C, "A7030101FF");
	SAME(C, "A5030101FF");
	SAME(W, "3012A5030101FFA505A7030101FF7F64030101FF");
	SAME(R, "3008020101A7030101FF");
	SAME(R, "3008020102A3030101FF");

	check(&asn_DEF_Vt, "A7800101FF0000", "A7030101FF");
	check(&asn_DEF_Vy, "A580A7800101FF00000000", "A505A7030101FF");
	check(&asn_DEF_Vy, "A507A7800101FF0000", "A505A7030101FF");
	check(&asn_DEF_Vy, "A580A7030101FF0000", "A505A7030101FF");
	check(&asn_DEF_A, "3080A1800101FF00000000", "3005A1030101FF");
	check(&asn_DEF_C, "A1800101FF0000", "A1030101FF");

	/* tags of several identifier octets (X.690 8.1.2.4) */
	SAME(Vh, "BF1F030101FF");
	SAME(Vi, "BF814806BF1F030101FF");
	SAME(H, "300CBF1F030101FFBF20030101FF");
	check(&asn_DEF_Vi, "BF814880BF1F800101FF00000000",
	      "BF814806BF1F030101FF");

	/* a CHOICE in the open type, indefinite lengths in it as well */
	SAME(Vt, "A705A1030101FF");
	/* (the octets of the value are kept as they are, DER or not) */
	check(&asn_DEF_Vt, "A780A18030800101FF000000000000",
	      "A70BA18030800101FF00000000");
	check(&asn_DEF_Vy, "A580A780A1800101FF000000000000",
	      "A509A707A1800101FF0000");

	check(&asn_DEF_Vt, "0101FF", 0);
	check(&asn_DEF_Vt, "A6030101FF", 0);
	check(&asn_DEF_Vt, "87030101FF", 0);
	check(&asn_DEF_Vt, "A7060101FF0101FF", 0);
	check(&asn_DEF_Vt, "A7800101FF0101FF0000", 0);
	check(&asn_DEF_Vy, "A5030101FF", 0);

	/* the value which the application gives is inside the tags */
	memset(&b, 0, sizeof(b));
	b.v.codec = OPEN_TYPE_RAW_BER;
	b.v.raw.buf = boolean;
	b.v.raw.size = sizeof(boolean);
	e = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_B, &b, o, sizeof(o));
	assert(e.encoded == 7 && !memcmp(o, "\x30\x05\xA7\x03\x01\x01\xFF", 7));
	memset(&vt, 0, sizeof(vt));
	vt = b.v;
	e = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_Vt, &vt, o, sizeof(o));
	assert(e.encoded == 5 && !memcmp(o, "\xA7\x03\x01\x01\xFF", 5));
	assert(asn_decode(0, ATS_BER, &asn_DEF_B, (void **)&st, o, 0).code
	       == RC_WMORE);
	ASN_STRUCT_FREE(asn_DEF_B, st);
	st = 0;
	assert(asn_decode(0, ATS_BER, &asn_DEF_B, (void **)&st,
			  "\x30\x05\xA7\x03\x01\x01\xFF", 7).code == RC_OK);
	assert(st->v.raw.size == 3 && !memcmp(st->v.raw.buf, boolean, 3));
	ASN_STRUCT_FREE(asn_DEF_B, st);

	/* a value filled from its type, and read into it again */
	{
		BOOLEAN_t yes = 1, *back = 0;
		Ch_t ch, *chb = 0;
		Vt_t *got = 0;

		memset(&vt, 0, sizeof(vt));
		assert(!OPEN_TYPE_raw_fromType(&vt, ATS_DER, &asn_DEF_BOOLEAN,
					       &yes));
		e = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_Vt, &vt, o,
					 sizeof(o));
		assert(e.encoded == 5);
		assert(asn_decode(0, ATS_BER, &asn_DEF_Vt, (void **)&got, o, 5)
			       .code == RC_OK);
		assert(!OPEN_TYPE_raw_toType(got, &asn_DEF_BOOLEAN,
					     (void **)&back));
		assert(*back);
		ASN_STRUCT_FREE(asn_DEF_BOOLEAN, back);

		memset(&ch, 0, sizeof(ch));
		ch.present = Ch_PR_b;
		ch.choice.b = 1;
		assert(!OPEN_TYPE_raw_fromType(&vt, ATS_DER, &asn_DEF_Ch, &ch));
		e = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_Vt, &vt, o,
					 sizeof(o));
		assert(e.encoded == 5
		       && !memcmp(o, "\xA7\x03\x80\x01\xFF", 5));
		assert(asn_decode(0, ATS_BER, &asn_DEF_Vt, (void **)&got, o, 5)
			       .code == RC_OK);
		assert(!OPEN_TYPE_raw_toType(got, &asn_DEF_Ch, (void **)&chb));
		assert(chb->present == Ch_PR_b && chb->choice.b);
		ASN_STRUCT_FREE(asn_DEF_Ch, chb);
		ASN_STRUCT_FREE(asn_DEF_Vt, got);
		ASN_STRUCT_RESET(asn_DEF_Vt, &vt);
	}

	memset(&vt, 0, sizeof(vt));
	vt = b.v;

	/* the tags are of BER only */
	e = asn_encode_to_buffer(0, ATS_BASIC_XER, &asn_DEF_Vt, &vt, o,
				 sizeof(o));
	assert(e.encoded > 0);

	return 0;
}
