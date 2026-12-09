/*
 * A component whose type is a class field, or a defined type that is a class
 * field, with a DEFAULT (i CL.&i DEFAULT 7; Top ::= CL.&i, t Top DEFAULT 4;
 * see 286-class-field-default-OK.asn1) is a pointer in the C structure
 * exactly as the component written with the type of the field is: decoding
 * it absent stores the default through the member table (it stored a
 * pointer into an integer member of the structure), and the value is
 * encoded as that of the inline type in every syntax. DER omits a value equal
 * to the default (X.690 11.5). Run under AddressSanitizer to see the memory
 * error of the former behavior.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Cs.h>
#include <Cp.h>
#include <Ss.h>
#include <Sp.h>
#include <Gs.h>
#include <Gp.h>

static const enum asn_transfer_syntax syns[] = {
	ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER,
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
	ATS_CANONICAL_OER
};
#define	NSYN	(sizeof(syns) / sizeof(syns[0]))

static int
is_xer(enum asn_transfer_syntax s) {
	return s == ATS_BASIC_XER || s == ATS_CANONICAL_XER;
}

/*
 * A member of an extension group that is absent from the document stays
 * absent in the structure, so a value that gives its default compares unequal
 * to one that leaves it out, for the inline type as well; the bytes are
 * still compared (canonical XER and OER write the default of such a member).
 */
static int compare_structs = 1;

/* -fno-constraints leaves no function to check the constraints */
static int
check(const asn_TYPE_descriptor_t *td, const void *st) {
	char errbuf[128];
	size_t errlen = sizeof(errbuf);
	if(!td->encoding_constraints.general_constraints)
		return 0;
	return asn_check_constraints(td, st, errbuf, &errlen);
}

typedef struct {
	char *buf;
	size_t len;
} blob_t;

static blob_t
enc(enum asn_transfer_syntax syn, const asn_TYPE_descriptor_t *td,
    const void *st) {
	blob_t b;
	asn_encode_to_new_buffer_result_t r =
		asn_encode_to_new_buffer(0, syn, td, st);
	assert(r.buffer && r.result.encoded >= 0);
	b.buf = (char *)r.buffer;
	b.len = (size_t)r.result.encoded;
	return b;
}

/* the part of an XER document between the root tags */
static blob_t
xer_inner(blob_t b) {
	blob_t r;
	size_t i, j;
	for(i = 0; i < b.len && b.buf[i] != '>'; i++) ;
	for(j = b.len; j > 0 && b.buf[j - 1] != '<'; j--) ;
	assert(i < b.len && j > i);
	r.buf = b.buf + i + 1;
	r.len = j - 1 - (i + 1);
	return r;
}

static void
same_bytes(enum asn_transfer_syntax syn, const char *what, blob_t a, blob_t b) {
	if(is_xer(syn)) {
		a = xer_inner(a);
		b = xer_inner(b);
	}
	if(a.len != b.len || memcmp(a.buf, b.buf, a.len)) {
		fprintf(stderr, "%s: syntax %d: bytes differ\n", what, (int)syn);
		abort();
	}
}

static void *
from_xer(const asn_TYPE_descriptor_t *td, const char *fmt) {
	char doc[1024];
	void *st = 0;
	asn_dec_rval_t rv;
	snprintf(doc, sizeof(doc), fmt, td->name, td->name);
	rv = asn_decode(0, ATS_BASIC_XER, td, &st, doc, strlen(doc));
	if(rv.code != RC_OK) {
		fprintf(stderr, "%s: %s: cannot decode\n", td->name, doc);
		abort();
	}
	return st;
}

/*
 * One value, written as XER for the type with the class fields and for the
 * type with the types of the fields: the same bytes in every syntax, and
 * every syntax decodes to the value.
 */
static void
one(const asn_TYPE_descriptor_t *tcl, const asn_TYPE_descriptor_t *tpl,
    const char *xer, const char *what) {
	size_t i;
	void *a = from_xer(tcl, xer);
	void *p = from_xer(tpl, xer);

	assert(check(tcl, a) == 0);
	assert(tcl->op->compare_struct(tcl, a, a) == 0);

	for(i = 0; i < NSYN; i++) {
		blob_t ba = enc(syns[i], tcl, a);
		blob_t bp = enc(syns[i], tpl, p);
		void *back = 0;
		asn_dec_rval_t rv;
		blob_t bb;

		same_bytes(syns[i], what, ba, bp);

		rv = asn_decode(0, syns[i], tcl, &back, ba.buf, ba.len);
		if(rv.code != RC_OK) {
			fprintf(stderr, "%s: syntax %d: cannot decode\n", what,
				(int)syns[i]);
			abort();
		}
		if(compare_structs && tcl->op->compare_struct(tcl, a, back) != 0) {
			fprintf(stderr, "%s: syntax %d: decoded value differs\n",
				what, (int)syns[i]);
			abort();
		}
		bb = enc(syns[i], tcl, back);
		same_bytes(syns[i], what, ba, bb);
		assert(check(tcl, back) == 0);
		ASN_STRUCT_FREE(*tcl, back);
		free(ba.buf);
		free(bp.buf);
		free(bb.buf);
	}
	ASN_STRUCT_FREE(*tcl, a);
	ASN_STRUCT_FREE(*tpl, p);
}

/*
 * A document that leaves the components out and one that gives the defaults
 * are the same value; DER and the canonical encodings write the same bytes
 * for both (X.690 11.5), and the bytes of either decode to that value.
 */
static void
absent_equals_default(const asn_TYPE_descriptor_t *tcl, const char *xer_absent,
                      const char *xer_dflt, const char *what) {
	size_t i;
	void *a = from_xer(tcl, xer_absent);
	void *d = from_xer(tcl, xer_dflt);

	assert(!compare_structs || tcl->op->compare_struct(tcl, a, d) == 0);
	for(i = 0; i < NSYN; i++) {
		blob_t ba = enc(syns[i], tcl, a);
		blob_t bd = enc(syns[i], tcl, d);
		void *back = 0;
		asn_dec_rval_t rv;
		if(syns[i] == ATS_DER
		   || (compare_structs && (syns[i] == ATS_CANONICAL_XER
					   || syns[i] == ATS_CANONICAL_OER))) {
			same_bytes(syns[i], what, ba, bd);
		}
		rv = asn_decode(0, syns[i], tcl, &back, bd.buf, bd.len);
		assert(rv.code == RC_OK);
		assert(!compare_structs
		       || tcl->op->compare_struct(tcl, a, back) == 0);
		ASN_STRUCT_FREE(*tcl, back);
		free(ba.buf);
		free(bd.buf);
	}
	ASN_STRUCT_FREE(*tcl, a);
	ASN_STRUCT_FREE(*tcl, d);
}

#define	ABSENT	"<%s><a>5</a></%s>"
#define	NONDFL	"<%s><a>5</a><i>8</i><b><false/></b><r>2.5</r>" \
		"<o>0102</o><s>xy</s><c>4</c><z>6</z><t>5</t><u>3</u>" \
		"<big>6000000000</big></%s>"
#define	DFLT	"<%s><a>5</a><i>7</i><b><true/></b><r>1.5</r>" \
		"<o>0A0B</o><s>ab</s><c>3</c><z>0</z><t>4</t><u>2</u>" \
		"<big>5000000000</big></%s>"
#define	CNONDFL	"<%s><a>5</a><i>8</i><b><false/></b><e><red/></e><r>2.5</r>" \
		"<o>0102</o><s>xy</s><c>4</c><z>6</z><t>5</t><u>3</u>" \
		"<big>6000000000</big></%s>"
#define	CDFLT	"<%s><a>5</a><i>7</i><b><true/></b><e><green/></e><r>1.5</r>" \
		"<o>0A0B</o><s>ab</s><c>3</c><z>0</z><t>4</t><u>2</u>" \
		"<big>5000000000</big></%s>"
#define	SOMEC	"<%s><a>5</a><i>9</i><z>1</z><u>5</u></%s>"
#define	GNONDFL	"<%s><a>5</a><i>8</i><b><false/></b><z>6</z><c>4</c><t>5</t></%s>"
#define	GDFLT	"<%s><a>5</a><i>7</i><b><true/></b><z>0</z><c>3</c><t>4</t></%s>"
#define	GSOME	"<%s><a>5</a><b><false/></b><c>9</c></%s>"
#define	GHALF	"<%s><a>5</a><i>7</i><b><true/></b><t>4</t></%s>"

int
main(void) {
	/*
	 * Decoding a component that is absent stores the default, in the
	 * member, which is a pointer (b, c and u have the same C type with
	 * every flag).
	 */
	{
		static const uint8_t ber[] = { 0x30, 0x03, 0x80, 0x01, 0x05 };
		static const uint8_t ber_set[] = { 0x31, 0x03, 0x80, 0x01, 0x05 };
		Cs_t *cs = 0;
		Ss_t *ss = 0;
		asn_dec_rval_t rv = asn_decode(0, ATS_BER, &asn_DEF_Cs,
					       (void **)&cs, ber, sizeof(ber));
		assert(rv.code == RC_OK);
		assert(cs->b && *cs->b == 1);
		assert(cs->c && *cs->c == 3);
		assert(cs->u && *cs->u == 2);
		ASN_STRUCT_FREE(asn_DEF_Cs, cs);
		rv = asn_decode(0, ATS_BER, &asn_DEF_Ss, (void **)&ss, ber_set,
				sizeof(ber_set));
		assert(rv.code == RC_OK);
		assert(ss->b && *ss->b == 1);
		assert(ss->c && *ss->c == 3);
		assert(ss->u && *ss->u == 2);
		ASN_STRUCT_FREE(asn_DEF_Ss, ss);
	}

	one(&asn_DEF_Cs, &asn_DEF_Cp, ABSENT, "Cs absent");
	one(&asn_DEF_Cs, &asn_DEF_Cp, CNONDFL, "Cs present");
	one(&asn_DEF_Cs, &asn_DEF_Cp, CDFLT, "Cs default");
	one(&asn_DEF_Cs, &asn_DEF_Cp, SOMEC, "Cs some");
	absent_equals_default(&asn_DEF_Cs, ABSENT, CDFLT, "Cs");
	one(&asn_DEF_Ss, &asn_DEF_Sp, ABSENT, "Ss absent");
	one(&asn_DEF_Ss, &asn_DEF_Sp, NONDFL, "Ss present");
	one(&asn_DEF_Ss, &asn_DEF_Sp, DFLT, "Ss default");
	one(&asn_DEF_Ss, &asn_DEF_Sp, SOMEC, "Ss some");
	absent_equals_default(&asn_DEF_Ss, ABSENT, DFLT, "Ss");
	compare_structs = 0;
	one(&asn_DEF_Gs, &asn_DEF_Gp, ABSENT, "Gs absent");
	one(&asn_DEF_Gs, &asn_DEF_Gp, GNONDFL, "Gs present");
	one(&asn_DEF_Gs, &asn_DEF_Gp, GDFLT, "Gs default");
	one(&asn_DEF_Gs, &asn_DEF_Gp, GSOME, "Gs some");
	one(&asn_DEF_Gs, &asn_DEF_Gp, GHALF, "Gs half");
	absent_equals_default(&asn_DEF_Gs, ABSENT, GDFLT, "Gs");

	printf("OK\n");
	return 0;
}
