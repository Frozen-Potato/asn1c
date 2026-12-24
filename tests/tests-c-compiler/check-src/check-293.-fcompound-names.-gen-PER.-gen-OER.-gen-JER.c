/*
 * The element of a SEQUENCE OF or SET OF typed by a class field written in
 * the class (SEQUENCE OF CL.&e with &e ENUMERATED { alpha, beta, gamma };
 * see 293-class-field-list-element-OK.asn1) is generated: the list
 * descriptor referred to the descriptor of the element, which was not
 * emitted. The element is the type of the field, so the bytes are those of
 * the list written with that type in every syntax. A component or an
 * alternative typed by a class field is named after its parent as the type
 * written inline is (-fcompound-names), so two types with a component e
 * of this kind do not clash, and the enumerated type has the name of the
 * inline one.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <KofE.h>
#include <PofE.h>
#include <KetE.h>
#include <PetE.h>
#include <KofS.h>
#include <PofS.h>
#include <KofC.h>
#include <PofC.h>
#include <KofB.h>
#include <PofB.h>
#include <KofI.h>
#include <PofI.h>
#include <KofU.h>
#include <PofU.h>
#include <Ks.h>
#include <Ps.h>
#include <Kt.h>
#include <Pt.h>
#include <Kc.h>
#include <Pc.h>
#include <Ke.h>
#include <Pe.h>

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
	/* An empty value in canonical XER is the empty-element tag alone */
	if(i + 1 == b.len && i > 0 && b.buf[i - 1] == '/') {
		r.buf = b.buf;
		r.len = 0;
		return r;
	}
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
		if(tcl->op->compare_struct(tcl, a, back) != 0) {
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


static void
bad(const asn_TYPE_descriptor_t *tcl, const asn_TYPE_descriptor_t *tpl,
    const char *xer, const char *what) {
	void *a = from_xer(tcl, xer);
	void *p = from_xer(tpl, xer);
	if(!tcl->encoding_constraints.general_constraints) return;
	if(check(tcl, a) == 0 || check(tpl, p) == 0) {
		fprintf(stderr, "%s: a value out of the range is accepted\n", what);
		abort();
	}
	ASN_STRUCT_FREE(*tcl, a);
	ASN_STRUCT_FREE(*tpl, p);
}

#define	ONE(K, P, xer) one(&asn_DEF_##K, &asn_DEF_##P, xer, #K " " xer)

int
main(void) {
	/* the names of the enumerated types: those of the inline types */
	{
		Ke_t k;
		Pe_t p;
		k.e = Ke__e_gamma;
		k.i = Ke__i_two;
		p.e = Pe__e_gamma;
		p.i = Pe__i_two;
		assert(sizeof(k) == sizeof(p));
		assert((int)k.e == (int)p.e && (int)k.i == (int)p.i);
	}

	ONE(KofE, PofE, "<%s></%s>");
	ONE(KofE, PofE, "<%s><alpha/><gamma/><beta/><alpha/></%s>");
	ONE(KetE, PetE, "<%s><beta/><alpha/></%s>");
	ONE(KofS, PofS, "<%s></%s>");
	ONE(KofS, PofS, "<%s><SEQUENCE><a>1</a><b><true/></b></SEQUENCE>"
		"<SEQUENCE><a>-2</a><b><false/></b></SEQUENCE></%s>");
	ONE(KofC, PofC, "<%s><x>5</x><y><true/></y><x>-3</x></%s>");
	ONE(KofB, PofB, "<%s><BIT_STRING>101</BIT_STRING>"
		"<BIT_STRING>010</BIT_STRING></%s>");
	ONE(KofI, PofI, "<%s><INTEGER>0</INTEGER><INTEGER>2</INTEGER>"
		"<INTEGER>255</INTEGER></%s>");
	ONE(KofU, PofU, "<%s><INTEGER>0</INTEGER>"
		"<INTEGER>18446744073709551615</INTEGER></%s>");
	bad(&asn_DEF_KofI, &asn_DEF_PofI,
		"<%s><INTEGER>1</INTEGER><INTEGER>256</INTEGER></%s>",
		"KofI range");

	ONE(Ks, Ps, "<%s><l/><m/><e><beta/></e><n/><s><a>3</a><b><true/></b></s>"
		"<u>18446744073709551615</u></%s>");
	ONE(Ks, Ps, "<%s><l><alpha/><beta/></l><m><gamma/></m><e><gamma/></e>"
		"<f><alpha/></f><g><gamma/></g>"
		"<n><SEQUENCE><a>1</a><b><false/></b></SEQUENCE></n>"
		"<s><a>3</a><b><true/></b></s><u>7</u></%s>");
	ONE(Kt, Pt, "<%s><l><beta/></l><e><alpha/></e></%s>");
	ONE(Kt, Pt, "<%s><l/><e><gamma/></e><g><alpha/></g></%s>");
	ONE(Kc, Pc, "<%s><l><alpha/><beta/></l></%s>");
	ONE(Kc, Pc, "<%s><e><gamma/></e></%s>");
	ONE(Kc, Pc, "<%s><s><a>4</a><b><true/></b></s></%s>");
	ONE(Kc, Pc, "<%s><c><y><false/></y></c></%s>");
	ONE(Ke, Pe, "<%s><e><beta/></e><i>2</i><b>010</b>"
		"<u>18446744073709551615</u></%s>");
	ONE(Ke, Pe, "<%s><e><alpha/></e><i>0</i><b>101</b><u>1</u></%s>");

	printf("OK\n");
	return 0;
}
