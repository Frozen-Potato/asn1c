/*
 * ISO646String is a synonym of VisibleString: the same encodings under
 * every codec, the same PER-visible SIZE and FROM constraints, the same
 * constraint check (see 213-iso646string-OK.asn1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <IPlain.h>
#include <VPlain.h>
#include <ISized.h>
#include <VSized.h>
#include <IFrom.h>
#include <VFrom.h>
#include <IBoth.h>
#include <VBoth.h>
#include <ISeq.h>
#include <VSeq.h>
#include <IList.h>
#include <VList.h>

typedef struct {
	uint8_t buf[256];
	size_t size;
} bytes_t;

static int
chk(const asn_TYPE_descriptor_t *td, const void *st) {
	char err[200];
	size_t errlen = sizeof(err);
	return asn_check_constraints(td, st, err, &errlen);
}

static int
enc(const asn_TYPE_descriptor_t *td, const void *st, enum asn_transfer_syntax ts,
    bytes_t *out) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, ts, td, st, out->buf,
						 sizeof(out->buf));
	if(er.encoded < 0) return -1;
	out->size = (size_t)er.encoded;
	return 0;
}

/* Cut the outermost start and end tags off an XER encoding, in place. */
static void
xer_inner(bytes_t *x) {
	size_t from, to;
	char *p;
	assert(x->size >= 3 && x->buf[0] == '<');
	for(from = 0; from < x->size && x->buf[from] != '>'; from++) ;
	assert(from < x->size);
	if(x->buf[from - 1] == '/') {		/* an empty element */
		x->size = 0;
		return;
	}
	to = x->size;
	while(to > from + 1 && x->buf[to - 1] != '<') to--;
	to = to > from + 1 ? to - 1 : from + 1;	/* the '<' of the end tag */
	memmove(x->buf, x->buf + from + 1, to - (from + 1));
	x->size = to - (from + 1);
	x->buf[x->size] = '\0';
	/* a SEQUENCE OF element is tagged with its type name */
	while((p = strstr((char *)x->buf, "ISO646String")) != 0) {
		memmove(p + 13, p + 12, strlen(p + 12) + 1);
		memcpy(p, "VisibleString", 13);
		x->size++;
	}
}

static void
same_bytes(const asn_TYPE_descriptor_t *itd, const void *ist,
	   const asn_TYPE_descriptor_t *vtd, const void *vst) {
	static const enum asn_transfer_syntax syn[] = {
		ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_BASIC_OER,
		ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER,
		ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER
	};
	size_t i;
	for(i = 0; i < sizeof(syn) / sizeof(syn[0]); i++) {
		bytes_t a, b;
		memset(&a, 0, sizeof(a));
		memset(&b, 0, sizeof(b));
		assert(enc(itd, ist, syn[i], &a) == 0);
		assert(enc(vtd, vst, syn[i], &b) == 0);
		if(syn[i] == ATS_BASIC_XER || syn[i] == ATS_CANONICAL_XER) {
			/* The XML tags carry the type names, which differ:
			 * compare what is between the outermost tags. */
			xer_inner(&a);
			xer_inner(&b);
		}
		assert(a.size == b.size);
		assert(memcmp(a.buf, b.buf, a.size) == 0);
	}
}

static void
set_str(OCTET_STRING_t *os, const char *s) {
	assert(OCTET_STRING_fromString(os, s) == 0);
}

/* Decode the bytes of an ISO646String back and compare with the source. */
static void
roundtrip(const asn_TYPE_descriptor_t *td, const void *st,
	  enum asn_transfer_syntax ts) {
	bytes_t a;
	void *back = 0;
	asn_dec_rval_t rv;
	memset(&a, 0, sizeof(a));
	assert(enc(td, st, ts, &a) == 0);
	rv = asn_decode(0, ts, td, &back, a.buf, a.size);
	assert(rv.code == RC_OK);
	assert(back);
	assert(td->op->compare_struct(td, st, back) == 0);
	ASN_STRUCT_FREE(*td, back);
}

static void
check_pair(const asn_TYPE_descriptor_t *itd, OCTET_STRING_t *ist,
	   const asn_TYPE_descriptor_t *vtd, OCTET_STRING_t *vst,
	   const char *s, int valid) {
	set_str(ist, s);
	set_str(vst, s);
	assert((chk(itd, ist) == 0) == valid);
	assert((chk(vtd, vst) == 0) == valid);
	if(valid) {
		same_bytes(itd, ist, vtd, vst);
		roundtrip(itd, ist, ATS_DER);
		roundtrip(itd, ist, ATS_BASIC_XER);
		roundtrip(itd, ist, ATS_BASIC_OER);
		roundtrip(itd, ist, ATS_UNALIGNED_BASIC_PER);
		roundtrip(itd, ist, ATS_ALIGNED_BASIC_PER);
	}
	OCTET_STRING_free(itd, ist, ASFM_FREE_UNDERLYING);
	OCTET_STRING_free(vtd, vst, ASFM_FREE_UNDERLYING);
	memset(ist, 0, sizeof(*ist));
	memset(vst, 0, sizeof(*vst));
}

static void
check_strings(void) {
	IPlain_t ip; VPlain_t vp;
	ISized_t is; VSized_t vs;
	IFrom_t iff; VFrom_t vf;
	IBoth_t ib; VBoth_t vb;

	memset(&ip, 0, sizeof(ip)); memset(&vp, 0, sizeof(vp));
	memset(&is, 0, sizeof(is)); memset(&vs, 0, sizeof(vs));
	memset(&iff, 0, sizeof(iff)); memset(&vf, 0, sizeof(vf));
	memset(&ib, 0, sizeof(ib)); memset(&vb, 0, sizeof(vb));

	check_pair(&asn_DEF_IPlain, &ip, &asn_DEF_VPlain, &vp, "Hello, ~ world", 1);
	check_pair(&asn_DEF_IPlain, &ip, &asn_DEF_VPlain, &vp, "", 1);
	check_pair(&asn_DEF_IPlain, &ip, &asn_DEF_VPlain, &vp, "a\tb", 0);

	check_pair(&asn_DEF_ISized, &is, &asn_DEF_VSized, &vs, "ab", 1);
	check_pair(&asn_DEF_ISized, &is, &asn_DEF_VSized, &vs, "abcdef", 1);
	check_pair(&asn_DEF_ISized, &is, &asn_DEF_VSized, &vs, "a", 0);
	check_pair(&asn_DEF_ISized, &is, &asn_DEF_VSized, &vs, "abcdefg", 0);

	check_pair(&asn_DEF_IFrom, &iff, &asn_DEF_VFrom, &vf, "AF03", 1);
	check_pair(&asn_DEF_IFrom, &iff, &asn_DEF_VFrom, &vf, "", 1);
	check_pair(&asn_DEF_IFrom, &iff, &asn_DEF_VFrom, &vf, "AG", 0);
	check_pair(&asn_DEF_IFrom, &iff, &asn_DEF_VFrom, &vf, "4", 0);
	check_pair(&asn_DEF_IFrom, &iff, &asn_DEF_VFrom, &vf, "a", 0);

	check_pair(&asn_DEF_IBoth, &ib, &asn_DEF_VBoth, &vb, "abcd", 1);
	check_pair(&asn_DEF_IBoth, &ib, &asn_DEF_VBoth, &vb, "d", 1);
	check_pair(&asn_DEF_IBoth, &ib, &asn_DEF_VBoth, &vb, "", 0);
	check_pair(&asn_DEF_IBoth, &ib, &asn_DEF_VBoth, &vb, "abcde", 0);
	check_pair(&asn_DEF_IBoth, &ib, &asn_DEF_VBoth, &vb, "abe", 0);
}

static void
check_seq(void) {
	ISeq_t is;
	VSeq_t vs;
	memset(&is, 0, sizeof(is));
	memset(&vs, 0, sizeof(vs));
	set_str(&is.a, "xyz"); set_str(&vs.a, "xyz");
	set_str(&is.c, "tail~"); set_str(&vs.c, "tail~");
	assert(chk(&asn_DEF_ISeq, &is) == 0);
	assert(chk(&asn_DEF_VSeq, &vs) == 0);
	same_bytes(&asn_DEF_ISeq, &is, &asn_DEF_VSeq, &vs);	/* b absent */
	roundtrip(&asn_DEF_ISeq, &is, ATS_ALIGNED_BASIC_PER);

	is.b = (ISO646String_t *)calloc(1, sizeof(*is.b));
	vs.b = (VisibleString_t *)calloc(1, sizeof(*vs.b));
	assert(is.b && vs.b);
	set_str(is.b, "0129"); set_str(vs.b, "0129");
	assert(chk(&asn_DEF_ISeq, &is) == 0);
	same_bytes(&asn_DEF_ISeq, &is, &asn_DEF_VSeq, &vs);
	roundtrip(&asn_DEF_ISeq, &is, ATS_UNALIGNED_BASIC_PER);
	roundtrip(&asn_DEF_ISeq, &is, ATS_BASIC_OER);

	set_str(is.b, "01a"); set_str(vs.b, "01a");	/* outside FROM */
	assert(chk(&asn_DEF_ISeq, &is) != 0);
	assert(chk(&asn_DEF_VSeq, &vs) != 0);

	ASN_STRUCT_RESET(asn_DEF_ISeq, &is);
	ASN_STRUCT_RESET(asn_DEF_VSeq, &vs);
}

static void
check_list(void) {
	IList_t il;
	VList_t vl;
	const char *items[] = { "a", "bc", "def" };
	size_t i;
	memset(&il, 0, sizeof(il));
	memset(&vl, 0, sizeof(vl));
	for(i = 0; i < 3; i++) {
		ISO646String_t *a = (ISO646String_t *)calloc(1, sizeof(*a));
		VisibleString_t *b = (VisibleString_t *)calloc(1, sizeof(*b));
		assert(a && b);
		set_str(a, items[i]);
		set_str(b, items[i]);
		assert(ASN_SEQUENCE_ADD(&il.list, a) == 0);
		assert(ASN_SEQUENCE_ADD(&vl.list, b) == 0);
	}
	assert(chk(&asn_DEF_IList, &il) == 0);
	same_bytes(&asn_DEF_IList, &il, &asn_DEF_VList, &vl);
	roundtrip(&asn_DEF_IList, &il, ATS_UNALIGNED_BASIC_PER);
	roundtrip(&asn_DEF_IList, &il, ATS_ALIGNED_BASIC_PER);
	roundtrip(&asn_DEF_IList, &il, ATS_DER);

	{
		ISO646String_t *a = (ISO646String_t *)calloc(1, sizeof(*a));
		assert(a);
		set_str(a, "toolong");	/* SIZE(1..3) violated */
		assert(ASN_SEQUENCE_ADD(&il.list, a) == 0);
		assert(chk(&asn_DEF_IList, &il) != 0);
	}
	ASN_STRUCT_RESET(asn_DEF_IList, &il);
	ASN_STRUCT_RESET(asn_DEF_VList, &vl);
}

int
main(void) {
	assert(asn_DEF_ISO646String.op->ber_decoder
	       == asn_DEF_VisibleString.op->ber_decoder);
	check_strings();
	check_seq();
	check_list();
	return 0;
}
