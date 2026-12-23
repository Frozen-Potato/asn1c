/*
 * A type that names a REAL type and narrows its values to what a binary32
 * holds (N ::= Base (WITH COMPONENTS {...}), Base ::= REAL) is a double in C,
 * or a REAL_t with -fwide-types, as the type it names. Its descriptor read
 * and wrote four octets of the eight, so the decoder allocated four octets,
 * every codec saw the wrong value (1.5 was sent as 0) and the program that
 * wrote the value past them overwrote the heap.
 * See 1680-real-named-narrowed-OK.asn1 (KNOWN-ISSUES row 603).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <NativeReal.h>
#include <REAL.h>
#include <N.h>
#include <N2.h>
#include <N3.h>
#include <N4.h>
#include <Single.h>
#include <Single2.h>
#include <Single3.h>
#include <Double.h>
#include <Double2.h>
#include <Holder.h>
#include <Tags.h>
#include <Many.h>
#include <Bag.h>
#include <Pick.h>
#include <Tagged.h>
#include <Itagged.h>
#include <Wrapped.h>
#include <WrappedSingle.h>
#include <WrappedN.h>
#include <ParN.h>
#include <ParS.h>
#include <Frame.h>

static int wide;	/* N is a REAL_t */

enum kind { K_N, K_FLOAT, K_DOUBLE };

#define MAX_SLOTS 8
struct slot {
	void *p;
	enum kind kind;
};

static double
get(const struct slot *s) {
	double d = 0;
	switch(s->kind) {
	case K_FLOAT: return *(const float *)s->p;
	case K_DOUBLE: return *(const double *)s->p;
	default:
		if(wide) assert(asn_REAL2double(s->p, &d) == 0);
		else d = *(const double *)s->p;
		return d;
	}
}

static void
set(const struct slot *s, double d) {
	switch(s->kind) {
	case K_FLOAT: *(float *)s->p = (float)d; break;
	case K_DOUBLE: *(double *)s->p = d; break;
	default:
		if(wide) assert(asn_double2REAL(s->p, d) == 0);
		else *(double *)s->p = d;
	}
}

/*
 * The octets of each shape with 1.5 in every member, in DER, OER, unaligned
 * and aligned PER (worked out by hand from X.690 8.5, X.696 12.2 and X.691 15;
 * bits.py of the round does the bit packing) and the XER text if it is short.
 */
static const struct shape {
	const asn_TYPE_descriptor_t *td;
	const char *der, *oer, *uper, *aper, *xer;
} shapes[] = {
	{ &asn_DEF_N, "090380ff03", "3fc00000", "0380ff03", "0380ff03",
	  "<N>1.5E0</N>" },
	{ &asn_DEF_N4, "090380ff03", "3fc00000", "0380ff03", "0380ff03",
	  "<N4>1.5E0</N4>" },
	{ &asn_DEF_Double2, "090380ff03", "3fc00000", "0380ff03", "0380ff03",
	  "<Double2>1.5E0</Double2>" },
	{ &asn_DEF_Tagged, "6505090380ff03", "3fc00000", "0380ff03",
	  "0380ff03", "<Tagged>1.5E0</Tagged>" },
	{ &asn_DEF_Itagged, "460380ff03", "3fc00000", "0380ff03", "0380ff03",
	  "<Itagged>1.5E0</Itagged>" },
	{ &asn_DEF_Many, "300a090380ff03090380ff03", "01023fc000003fc00000",
	  "020380ff030380ff03", "020380ff030380ff03",
	  "<Many><N>1.5E0</N><N>1.5E0</N></Many>" },
	{ &asn_DEF_Holder,
	  "301e800380ff03810380ff03820380ff03830380ff03840380ff03850380ff03",
	  "60" "3fc00000" "3fc00000" "3fc00000" "3fc00000" "3fc00000"
	  "3fc00000",
	  "60701fe060701fe060701fe060701fe060701fe060701fe060",
	  "600380ff030380ff030380ff030380ff030380ff030380ff03", 0 },
	{ &asn_DEF_Tags,
	  "3015be05090380ff039f1f0380ff03bf2005090380ff03",
	  "3fc000003fc000003fc00000",
	  "0380ff030380ff030380ff03", "0380ff030380ff030380ff03", 0 },
	{ &asn_DEF_Pick, "800380ff03", "803fc00000", "00e03fc0c0",
	  "000380ff03", 0 },
	{ &asn_DEF_Pick, "a705090380ff03", "873fc00000", "c0e03fc0c0",
	  "c00380ff03", 0 },
	{ &asn_DEF_Wrapped, "3007a005090380ff03", "3fc00000", "0380ff03",
	  "0380ff03", 0 },
	{ &asn_DEF_WrappedN, "3007a005090380ff03", "3fc00000", "0380ff03",
	  "0380ff03", 0 },
	{ &asn_DEF_ParN, "090380ff03", "3fc00000", "0380ff03", "0380ff03",
	  0 },
	{ &asn_DEF_Frame, "300f800101a105090380ff03820380ff03",
	  "800101043fc000003fc00000", "80808201c07f8181c07f8180",
	  "800101040380ff030380ff03", 0 },
};

#define N_SHAPES (sizeof(shapes) / sizeof(shapes[0]))

/* The members of the decoded structure p of shape n that hold a REAL */
static int
slots(size_t n, void *p, struct slot s[MAX_SLOTS]) {
	const asn_TYPE_descriptor_t *td = shapes[n].td;
	int k = 0;

#define ADD(ptr, knd) do { s[k].p = (ptr); s[k].kind = (knd); k++; } while(0)
	if(td == &asn_DEF_N || td == &asn_DEF_N4 || td == &asn_DEF_Tagged
	   || td == &asn_DEF_Itagged || td == &asn_DEF_ParN)
		ADD(p, K_N);
	else if(td == &asn_DEF_Double2)
		ADD(p, K_DOUBLE);
	else if(td == &asn_DEF_Many) {
		Many_t *m = p;
		assert(m->list.count == 2);
		ADD(m->list.array[0], K_N);
		ADD(m->list.array[1], K_N);
	} else if(td == &asn_DEF_Holder) {
		Holder_t *h = p;
		assert(h->o && h->d);
		ADD(&h->m, K_N);
		ADD(h->o, K_N);
		ADD(h->d, K_N);
		ADD(&h->a, K_N);
		ADD(&h->s, K_FLOAT);
		ADD(&h->t, K_DOUBLE);
	} else if(td == &asn_DEF_Tags) {
		Tags_t *t = p;
		ADD(&t->e, K_N);
		ADD(&t->i, K_N);
		ADD(&t->a, K_N);
	} else if(td == &asn_DEF_Pick) {
		Pick_t *c = p;
		if(c->present == Pick_PR_n) ADD(&c->choice.n, K_N);
		else {
			assert(c->present == Pick_PR_e);
			ADD(&c->choice.e, K_N);
		}
	} else if(td == &asn_DEF_Wrapped) {
		ADD(&((Wrapped_t *)p)->p, K_N);
	} else if(td == &asn_DEF_WrappedN) {
		ADD(&((WrappedN_t *)p)->p, K_N);
	} else {
		Frame_t *f = p;
		assert(td == &asn_DEF_Frame && f->f);
		ADD(&f->val.choice.N, K_N);
		ADD(f->f, K_N);
	}
	assert(k <= MAX_SLOTS);
	return k;
}

static size_t
unhex(const char *h, unsigned char *out) {
	size_t n;
	unsigned int b;
	for(n = 0; h[2 * n]; n++) {
		assert(sscanf(h + 2 * n, "%2x", &b) == 1);
		out[n] = (unsigned char)b;
	}
	return n;
}

static ssize_t
encode(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
       const void *p, unsigned char *buf, size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, syntax, td, p, buf, size);
	return er.encoded;
}

static void *
decode(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
       const unsigned char *buf, size_t size) {
	void *p = 0;
	asn_dec_rval_t dr = asn_decode(0, syntax, td, &p, buf, size);
	assert(dr.code == RC_OK);
	assert(dr.consumed == size);
	return p;
}

/*
 * The descriptor says how many octets the decoder allocates and how a value
 * is read. The C type of these types is the one of the REAL type that they
 * name, so a descriptor of a float must not be among them.
 */
static void
check_size(const asn_TYPE_descriptor_t *td, size_t c_size) {
	const asn_NativeReal_specifics_t *sp = td->specifics;

	if(wide) return;
	assert(td->op == &asn_OP_NativeReal);
	assert(sp == 0 || sp->float_size == c_size);
}

static void
check_shape(size_t n) {
	static const enum asn_transfer_syntax syntaxes[] = {
		ATS_DER, ATS_CANONICAL_OER, ATS_UNALIGNED_CANONICAL_PER,
		ATS_ALIGNED_CANONICAL_PER, ATS_CANONICAL_XER };
	const asn_TYPE_descriptor_t *td = shapes[n].td;
	const char *want_hex[5];
	unsigned char want[5][128], got[512], other[512];
	size_t wlen[5];
	struct slot slot[MAX_SLOTS];
	void *p, *q;
	size_t x;
	ssize_t len;
	char errbuf[128];
	size_t errlen;
	int i, nslots, nsyn;
	static const double values[] = { 2.5, -2.25, 0.0, -0.0,
		1.2676506002282294e30,	/* 2^100 */
		7.888609052210118e-31 };	/* 2^-100 */

	want_hex[0] = shapes[n].der;
	want_hex[1] = shapes[n].oer;
	want_hex[2] = shapes[n].uper;
	want_hex[3] = shapes[n].aper;
	want_hex[4] = shapes[n].xer;
	nsyn = shapes[n].xer ? 5 : 4;
	fprintf(stderr, "%s\n", td->name);
	for(x = 0; x < (size_t)nsyn; x++) {
		if(x == 4) {
			wlen[x] = strlen(want_hex[x]);
			memcpy(want[x], want_hex[x], wlen[x]);
		} else {
			wlen[x] = unhex(want_hex[x], want[x]);
		}
	}

	/* Each syntax: the fixed octets decode to 1.5, and 1.5 encodes to them */
	for(x = 0; x < (size_t)nsyn; x++) {
		/* (-fwide-types reads an XER realnumber as base 10) */
		if(wide && x == 4) continue;
		p = decode(td, syntaxes[x], want[x], wlen[x]);
		nslots = slots(n, p, slot);
		for(i = 0; i < nslots; i++) assert(get(&slot[i]) == 1.5);
		len = encode(td, syntaxes[x], p, got, sizeof(got));
		assert(len == (ssize_t)wlen[x]);
		assert(memcmp(got, want[x], wlen[x]) == 0);
		errlen = sizeof(errbuf);
		assert(asn_check_constraints(td, p, errbuf, &errlen) == 0);
		ASN_STRUCT_FREE(*td, p);
	}

	/* The program writes values into what the decoder allocated */
	p = decode(td, ATS_DER, want[0], wlen[0]);
	nslots = slots(n, p, slot);
	for(x = 0; x < sizeof(values) / sizeof(values[0]); x++) {
		for(i = 0; i < nslots; i++) set(&slot[i], values[x]);
		for(i = 0; i < nslots; i++)
			assert(get(&slot[i]) == values[x]);
		errlen = sizeof(errbuf);
		/* (0 and -0 are no value of a WITH COMPONENTS REAL: row 105) */
		assert(asn_check_constraints(td, p, errbuf, &errlen) == 0
		       || values[x] == 0.0);
		for(i = 0; i < nsyn; i++) {
			if(wide && i == 4) continue;
			len = encode(td, syntaxes[i], p, got, sizeof(got));
			assert(len > 0);
			q = decode(td, syntaxes[i], got, (size_t)len);
			assert(td->op->compare_struct(td, p, q) == 0);
			assert(encode(td, syntaxes[i], q, other, sizeof(other))
			       == len);
			assert(memcmp(got, other, (size_t)len) == 0);
			ASN_STRUCT_FREE(*td, q);
		}
	}

	/* What binary32 does not hold is refused by the check, not wrapped */
	for(i = 0; i < nslots; i++) {
		static const double refused[] = { 0.1, 1e300, -1e300 };
		if(slot[i].kind == K_FLOAT) continue;
		for(x = 0; x < sizeof(refused) / sizeof(refused[0]); x++) {
			set(&slot[i], refused[x]);
			errlen = sizeof(errbuf);
			assert(asn_check_constraints(td, p, errbuf, &errlen)
			       != 0);
			assert(encode(td, ATS_CANONICAL_OER, p, got,
				      sizeof(got)) == -1);
		}
		set(&slot[i], 1.5);
	}
	ASN_STRUCT_FREE(*td, p);

	/* Short input */
	for(x = 0; x < wlen[1]; x++) {
		asn_dec_rval_t dr;
		q = 0;
		dr = asn_decode(0, ATS_CANONICAL_OER, td, &q, want[1], x);
		assert(dr.code != RC_OK);
		ASN_STRUCT_FREE(*td, q);
	}
}

int
main(void) {
	size_t n;

	wide = asn_DEF_N.op == &asn_OP_REAL;

	check_size(&asn_DEF_N, sizeof(N_t));
	check_size(&asn_DEF_N2, sizeof(N2_t));
	check_size(&asn_DEF_N3, sizeof(N3_t));
	check_size(&asn_DEF_N4, sizeof(N4_t));
	check_size(&asn_DEF_Single, sizeof(Single_t));
	check_size(&asn_DEF_Single2, sizeof(Single2_t));
	check_size(&asn_DEF_Single3, sizeof(Single3_t));
	check_size(&asn_DEF_Double, sizeof(Double_t));
	check_size(&asn_DEF_Double2, sizeof(Double2_t));
	check_size(&asn_DEF_ParN, sizeof(ParN_t));
	check_size(&asn_DEF_ParS, sizeof(ParS_t));
	check_size(&asn_DEF_Tagged, sizeof(Tagged_t));
	check_size(&asn_DEF_Itagged, sizeof(Itagged_t));
	if(!wide) {
		/* the C types themselves */
		assert(sizeof(N_t) == sizeof(double));
		assert(sizeof(N4_t) == sizeof(double));
		assert(sizeof(Double2_t) == sizeof(double));
		assert(sizeof(ParN_t) == sizeof(double));
		assert(sizeof(Single_t) == sizeof(float));
		assert(sizeof(Single3_t) == sizeof(float));
		assert(sizeof(ParS_t) == sizeof(float));
	}

	for(n = 0; n < N_SHAPES; n++)
		check_shape(n);

	return 0;
}
