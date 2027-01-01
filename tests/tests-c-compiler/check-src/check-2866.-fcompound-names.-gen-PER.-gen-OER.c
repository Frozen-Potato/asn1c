#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <T.h>
#include <U.h>
#include <V.h>
#include <W.h>

/* A type written as an actual parameter keeps its module's defaults */

static const enum asn_transfer_syntax syntax[] = {
	ATS_DER, ATS_UNALIGNED_CANONICAL_PER,
	ATS_ALIGNED_CANONICAL_PER, ATS_CANONICAL_OER
};

static size_t
encode(enum asn_transfer_syntax s, const asn_TYPE_descriptor_t *td,
	const void *sptr, uint8_t *buf, size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, s, td, sptr, buf, size);
	assert(er.encoded > 0 && (size_t)er.encoded <= size);
	return er.encoded;
}

/* Decode the XER, check that every codec gives the value back */
static void *
value(const asn_TYPE_descriptor_t *td, const char *xml) {
	uint8_t buf[256];
	void *st = 0;
	unsigned int i;
	asn_dec_rval_t rv;

	rv = xer_decode(0, td, &st, xml, strlen(xml));
	assert(rv.code == RC_OK);
	assert(asn_check_constraints(td, st, 0, 0) == 0);
	for(i = 0; i < sizeof(syntax) / sizeof(syntax[0]); i++) {
		size_t len = encode(syntax[i], td, st, buf, sizeof(buf));
		void *back = 0;
		rv = asn_decode(0, syntax[i], td, &back, buf, len);
		assert(rv.code == RC_OK);
		assert(td->op->compare_struct(td, st, back) == 0);
		ASN_STRUCT_FREE(*td, back);
	}
	return st;
}

static void
expect(const asn_TYPE_descriptor_t *td, const void *sptr,
	enum asn_transfer_syntax s, const char *bytes, size_t n) {
	uint8_t buf[256];
	assert(encode(s, td, sptr, buf, sizeof(buf)) == n);
	assert(memcmp(buf, bytes, n) == 0);
}

#define	EXPECT(td, st, s, b)	expect(td, st, s, b, sizeof(b) - 1)

static const void *
member(const asn_TYPE_descriptor_t *td, const void *st, unsigned int i) {
	const asn_TYPE_member_t *elm = &td->elements[i];
	const char *p = (const char *)st + elm->memb_offset;
	return (elm->flags & ATF_POINTER)
		? *(const void *const *)p : (const void *)p;
}

#define	V1(e, x)	"<" #e "><v>" x "</v></" #e ">"

int
main(void) {
	const char *xml = "<T>"
		V1(seqi, "<a>1</a><b><true/></b>")
		V1(seqd, "<a>1</a><b><true/></b>")
		V1(seti, "<b>1</b><a><true/></a>")
		V1(setd, "<b>1</b><a><true/></a>")
		V1(choi, "<b>1</b>")
		V1(chod, "<b>1</b>")
		V1(lsti, "<b>1</b><a><true/></a>")
		V1(lstd, "<b>1</b><a><true/></a>")
		V1(enui, "<l/>")
		V1(enud, "<l/>")
		V1(grpi, "<a>1</a><b>2</b>")
		V1(grpd, "<a>1</a><b>2</b>")
		"<reci><v><a>1</a></v><n><v><a>2</a></v></n></reci>"
		"<recd><v><a>1</a></v><n><v><a>2</a></v></n></recd>"
		"<obji><i>1</i><v><SEQUENCE><a>1</a><b><true/></b></SEQUENCE></v></obji>"
		"<objd><i>1</i><v><Nin><a>1</a><b><true/></b></Nin></v></objd>"
		"</T>";
	uint8_t a[256], b[256];
	void *t, *u, *v, *w;
	unsigned int i, k;

	t = value(&asn_DEF_T, xml);
	assert(asn_DEF_T.elements_count == 16);
	for(i = 0; i + 1 < asn_DEF_T.elements_count; i += 2) {
		for(k = 0; k < sizeof(syntax) / sizeof(syntax[0]); k++) {
			size_t n = encode(syntax[k], asn_DEF_T.elements[i].type,
				member(&asn_DEF_T, t, i), a, sizeof(a));
			size_t m = encode(syntax[k],
				asn_DEF_T.elements[i + 1].type,
				member(&asn_DEF_T, t, i + 1), b, sizeof(b));
			assert(n == m && memcmp(a, b, n) == 0);
		}
	}
	/* automatic tags, not the EXPLICIT TAGS of the template's module */
	EXPECT(asn_DEF_T.elements[0].type, member(&asn_DEF_T, t, 0), ATS_DER,
		"\x30\x08\x30\x06\x80\x01\x01\x81\x01\xff");

	/* the same actual written in a module with other defaults */
	u = value(&asn_DEF_U,
		"<U><here><v><a>1</a></v></here><there><v><a>1</a></v></there></U>");
	EXPECT(asn_DEF_U.elements[0].type, member(&asn_DEF_U, u, 0), ATS_DER,
		"\x30\x05\x30\x03\x80\x01\x01");
	EXPECT(asn_DEF_U.elements[1].type, member(&asn_DEF_U, u, 1), ATS_DER,
		"\x30\x05\x30\x03\x02\x01\x01");
	/* EXTENSIBILITY IMPLIED: an extension bit, only "here" */
	EXPECT(asn_DEF_U.elements[0].type, member(&asn_DEF_U, u, 0),
		ATS_UNALIGNED_CANONICAL_PER, "\x00\x80\x80");
	EXPECT(asn_DEF_U.elements[1].type, member(&asn_DEF_U, u, 1),
		ATS_UNALIGNED_CANONICAL_PER, "\x01\x01");

	v = value(&asn_DEF_V,
		"<V><v><a><q>5</q></a><b>6</b></v></V>");
	w = value(&asn_DEF_W,
		"<W><v><a><q>5</q></a><b>6</b></v></W>");
	for(k = 0; k < sizeof(syntax) / sizeof(syntax[0]); k++) {
		size_t n = encode(syntax[k], &asn_DEF_V, v, a, sizeof(a));
		size_t m = encode(syntax[k], &asn_DEF_W, w, b, sizeof(b));
		assert(n == m && memcmp(a, b, n) == 0);
	}

	ASN_STRUCT_FREE(asn_DEF_T, t);
	ASN_STRUCT_FREE(asn_DEF_U, u);
	ASN_STRUCT_FREE(asn_DEF_V, v);
	ASN_STRUCT_FREE(asn_DEF_W, w);
	return 0;
}
