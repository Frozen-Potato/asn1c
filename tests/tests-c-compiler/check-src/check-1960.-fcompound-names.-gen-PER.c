/*
 * UPER and APER encoded a value whose length is outside a non-extensible SIZE
 * with no upper bound below 64K (below "lb", above a large "ub", or a fixed
 * size of 64K or more): there is no such encoding (X.691 16.6, 17.3, 20.4,
 * 30.4), and the encoder now fails. An extensible SIZE takes the extension
 * form, and a constraint that is not PER-visible (X.691 10.3) refuses
 * nothing. See 1960-per-size-outside-root-OK.asn1. The expected octets are
 * worked from these clauses, not taken from the library.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <BOOLEAN.h>
#include <O3M.h>
#include <O3B.h>
#include <OF64.h>
#include <O35.h>
#include <OE.h>
#include <B3M.h>
#include <B3B.h>
#include <BF64.h>
#include <B35.h>
#include <N3M.h>
#include <N3B.h>
#include <I3M.h>
#include <I3B.h>
#include <I35.h>
#include <Bm.h>
#include <Un.h>
#include <Nu.h>
#include <Pf.h>
#include <L3M.h>
#include <L3B.h>
#include <LF64.h>
#include <T3M.h>
#include <Inh.h>
#include <Par4.h>
#include <Serial.h>
#include <Except.h>
#include <Union.h>
#include <Utf.h>
#include <Value.h>
#include <All.h>
#include <User.h>
#include <With.h>
#include <Nest.h>

static const enum asn_transfer_syntax per[] = {
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER
};

enum kind {
	K_OCTETS,	/* n octets 'a' */
	K_U16,		/* n characters "a" of 2 octets */
	K_U32,
	K_BITS,		/* n bits, the first one set, the rest 0 */
	K_LASTBIT,	/* n bits, the last one set */
	K_LIST		/* n elements TRUE */
};

static void *
make(const asn_TYPE_descriptor_t *td, enum kind kind, size_t n) {
	if(kind == K_LIST) {
		const asn_SET_OF_specifics_t *specs =
			(const asn_SET_OF_specifics_t *)td->specifics;
		void *st = calloc(1, specs->struct_size);
		size_t i;
		assert(st);
		for(i = 0; i < n; i++) {
			BOOLEAN_t *b = (BOOLEAN_t *)malloc(sizeof(*b));
			assert(b);
			*b = 1;
			assert(ASN_SET_ADD(_A_SET_FROM_VOID(st), b) == 0);
		}
		return st;
	} else if(kind == K_BITS || kind == K_LASTBIT) {
		BIT_STRING_t *st = (BIT_STRING_t *)calloc(1, sizeof(*st));
		assert(st);
		st->size = (n + 7) / 8;
		st->buf = (uint8_t *)calloc(1, st->size + 1);
		assert(st->buf);
		st->bits_unused = (int)(st->size * 8 - n);
		if(n && kind == K_BITS) st->buf[0] = 0x80;
		if(n && kind == K_LASTBIT)
			st->buf[(n - 1) / 8] |= 0x80 >> ((n - 1) % 8);
		return st;
	} else {
		OCTET_STRING_t *st = (OCTET_STRING_t *)calloc(1, sizeof(*st));
		size_t width = kind == K_U16 ? 2 : kind == K_U32 ? 4 : 1;
		size_t i;
		assert(st);
		st->size = n * width;
		st->buf = (uint8_t *)calloc(1, st->size + 1);
		assert(st->buf);
		for(i = 0; i < n; i++) st->buf[i * width + width - 1] = 'a';
		return st;
	}
}

/* The number of characters, bits or elements */
static size_t
length(const void *st, enum kind kind) {
	if(kind == K_LIST) return (size_t)_A_CSET_FROM_VOID(st)->count;
	if(kind == K_BITS || kind == K_LASTBIT) {
		const BIT_STRING_t *bs = (const BIT_STRING_t *)st;
		return (size_t)bs->size * 8 - bs->bits_unused;
	}
	return (size_t)((const OCTET_STRING_t *)st)->size
		/ (kind == K_U16 ? 2 : kind == K_U32 ? 4 : 1);
}

/*
 * A value of n units is encoded by both PER variants and decodes to "back"
 * units, or both refuse it.
 */
static void
run(const asn_TYPE_descriptor_t *td, enum kind kind, size_t n, int ok,
    size_t back) {
	void *st = make(td, kind, n);
	int i;

	for(i = 0; i < 2; i++) {
		asn_encode_to_new_buffer_result_t er =
			asn_encode_to_new_buffer(0, per[i], td, st);
		if((er.result.encoded >= 0) != ok) {
			fprintf(stderr, "%s, %zu units, syntax %d: %zd\n",
				td->name, n, i, er.result.encoded);
			assert(!"accepted or refused");
		}
		if(ok) {
			void *got = 0;
			asn_dec_rval_t rv = asn_decode(0, per[i], td, &got,
				er.buffer, er.result.encoded);
			assert(rv.code == RC_OK);
			assert(rv.consumed == (size_t)er.result.encoded);
			if(length(got, kind) != back) {
				fprintf(stderr, "%s, %zu units: %zu back\n",
					td->name, n, length(got, kind));
				assert(!"length");
			}
			ASN_STRUCT_FREE(*td, got);
		} else {
			assert(er.result.failed_type);
		}
		free(er.buffer);
	}
	ASN_STRUCT_FREE(*td, st);
}

#define	OK(t, k, n)	run(&asn_DEF_##t, k, n, 1, n)
#define	NO(t, k, n)	run(&asn_DEF_##t, k, n, 0, 0)

static size_t
unhex(uint8_t *out, size_t max, const char *h) {
	size_t n = 0;
	for(; h[0] && h[1]; h += 2) {
		unsigned x;
		assert(n < max);
		assert(sscanf(h, "%2x", &x) == 1);
		out[n++] = (uint8_t)x;
	}
	return n;
}

/* The octets of a value of 3 units, or of n */
static void
bytes(const asn_TYPE_descriptor_t *td, enum kind kind, size_t n,
      const char *uper, const char *aper) {
	void *st = make(td, kind, n);
	int i;

	for(i = 0; i < 2; i++) {
		uint8_t want[32];
		size_t nwant = unhex(want, sizeof(want), i ? aper : uper);
		asn_encode_to_new_buffer_result_t er =
			asn_encode_to_new_buffer(0, per[i], td, st);
		if(er.result.encoded != (ssize_t)nwant
		   || memcmp(er.buffer, want, nwant)) {
			ssize_t j;
			fprintf(stderr, "%s, syntax %d: wanted %s, got ",
				td->name, i, i ? aper : uper);
			for(j = 0; j < er.result.encoded && j < 16; j++)
				fprintf(stderr, "%02x",
					((uint8_t *)er.buffer)[j]);
			fprintf(stderr, "\n");
			assert(!"encoding");
		}
		free(er.buffer);
	}
	ASN_STRUCT_FREE(*td, st);
}

/* A decoder is given "hex": RC_OK, or not. */
static void
decode(const asn_TYPE_descriptor_t *td, int aligned, const char *hex, int ok,
       int valid) {
	uint8_t in[32];
	size_t n = unhex(in, sizeof(in), hex);
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, per[aligned], td, &st, in, n);
	if((rv.code == RC_OK) != ok) {
		fprintf(stderr, "%s <- %s: %d\n", td->name, hex, rv.code);
		assert(!"decoding");
	}
	if(ok) {
		char err[128];
		size_t errlen = sizeof(err);
		assert((asn_check_constraints(td, st, err, &errlen) == 0)
		       == valid);
	}
	ASN_STRUCT_FREE(*td, st);
}

static void
strings(void) {
	static const size_t big[] = { 3, 4, 127, 128, 16383, 16384, 16385,
		65535, 65536, 65537, 70000 };
	size_t i;

	for(i = 0; i < sizeof(big) / sizeof(big[0]); i++) {
		OK(O3M, K_OCTETS, big[i]);
		OK(O3B, K_OCTETS, big[i]);
		OK(B3M, K_BITS, big[i]);
		OK(B3B, K_BITS, big[i]);
		OK(I3M, K_OCTETS, big[i]);
		OK(I3B, K_OCTETS, big[i]);
	}
	for(i = 0; i < 3; i++) {
		NO(O3M, K_OCTETS, i);
		NO(O3B, K_OCTETS, i);
		NO(B3M, K_BITS, i);
		NO(B3B, K_BITS, i);
		NO(I3M, K_OCTETS, i);
		NO(I3B, K_OCTETS, i);
		NO(Bm, K_U16, i);
		NO(Un, K_U32, i);
		NO(Nu, K_OCTETS, 0);
		NO(Pf, K_OCTETS, i);
		NO(O35, K_OCTETS, i);
		NO(B35, K_BITS, i);
		NO(I35, K_OCTETS, i);
	}
	NO(O3B, K_OCTETS, 70001);
	NO(O3B, K_OCTETS, 131072);
	NO(B3B, K_BITS, 70001);
	NO(I3B, K_OCTETS, 70001);
	NO(OF64, K_OCTETS, 0);
	NO(OF64, K_OCTETS, 65535);
	OK(OF64, K_OCTETS, 65536);
	NO(OF64, K_OCTETS, 65537);
	NO(BF64, K_BITS, 65535);
	OK(BF64, K_BITS, 65536);
	NO(BF64, K_BITS, 65537);
	OK(Bm, K_U16, 3);
	OK(Un, K_U32, 3);
	OK(Pf, K_OCTETS, 3);
	OK(O35, K_OCTETS, 3);
	OK(O35, K_OCTETS, 5);
	NO(O35, K_OCTETS, 6);
	NO(B35, K_BITS, 6);
	NO(I35, K_OCTETS, 6);

	/* extensible: the extension form */
	for(i = 0; i < 6; i++) OK(OE, K_OCTETS, i);
	OK(OE, K_OCTETS, 70000);

	/*
	 * A NamedBitList value: 0 bits are removed or added to fit the size
	 * (X.691 16.2, 16.3); only a 1 bit beyond "ub" is refused.
	 */
	run(&asn_DEF_N3M, K_BITS, 0, 1, 3);
	run(&asn_DEF_N3M, K_BITS, 1, 1, 3);
	run(&asn_DEF_N3M, K_BITS, 70001, 1, 3);
	OK(N3M, K_LASTBIT, 70001);
	run(&asn_DEF_N3B, K_BITS, 2, 1, 3);
	run(&asn_DEF_N3B, K_BITS, 70001, 1, 3);
	OK(N3B, K_LASTBIT, 70000);
	NO(N3B, K_LASTBIT, 70001);
}

static void
lists(void) {
	static const size_t big[] = { 3, 127, 128, 16383, 16384, 16385,
		65535, 65536, 70000 };
	size_t i;

	for(i = 0; i < sizeof(big) / sizeof(big[0]); i++) {
		OK(L3M, K_LIST, big[i]);
		OK(L3B, K_LIST, big[i]);
		OK(T3M, K_LIST, big[i]);
	}
	for(i = 0; i < 3; i++) {
		NO(L3M, K_LIST, i);
		NO(L3B, K_LIST, i);
		NO(T3M, K_LIST, i);
	}
	NO(L3B, K_LIST, 70001);
	NO(LF64, K_LIST, 0);
	NO(LF64, K_LIST, 65535);
	OK(LF64, K_LIST, 65536);
	NO(LF64, K_LIST, 65537);
}

static void
combined(void) {
	size_t i;

	NO(Inh, K_OCTETS, 3);
	OK(Inh, K_OCTETS, 4);
	NO(Par4, K_OCTETS, 3);
	OK(Par4, K_OCTETS, 4);
	NO(Serial, K_OCTETS, 2);
	OK(Serial, K_OCTETS, 3);
	OK(Serial, K_OCTETS, 5);
	NO(Serial, K_OCTETS, 6);
	/* EXCEPT: only the first set is PER-visible */
	NO(Except, K_OCTETS, 2);
	OK(Except, K_OCTETS, 5);
	/* the effective size of a union: 1..MAX */
	NO(Union, K_OCTETS, 0);
	OK(Union, K_OCTETS, 1);
	OK(Union, K_OCTETS, 2);
	for(i = 0; i < 5; i++) {
		OK(Utf, K_OCTETS, i);
		OK(Value, K_OCTETS, i);
		OK(All, K_OCTETS, i);
		OK(User, K_OCTETS, i);
	}
}

static void
constructed(void) {
	With_t w;
	Nest_t n;
	O3M_t shorty;
	uint8_t two[] = "aa";
	int i;

	/* inner subtype constraints are not PER-visible here */
	memset(&w, 0, sizeof(w));
	memset(&n, 0, sizeof(n));
	memset(&shorty, 0, sizeof(shorty));
	shorty.buf = two;
	shorty.size = 2;
	for(i = 0; i < 2; i++) {
		asn_encode_to_new_buffer_result_t er;
		er = asn_encode_to_new_buffer(0, per[i], &asn_DEF_With, &w);
		assert(er.result.encoded == 2);
		free(er.buffer);
		/* a refused component or element fails the whole value */
		n.v = &shorty;
		er = asn_encode_to_new_buffer(0, per[i], &asn_DEF_Nest, &n);
		assert(er.result.encoded == -1 && er.result.failed_type);
		free(er.buffer);
		n.v = 0;
		assert(ASN_SEQUENCE_ADD(&n.l.list, &shorty) == 0);
		er = asn_encode_to_new_buffer(0, per[i], &asn_DEF_Nest, &n);
		assert(er.result.encoded == -1 && er.result.failed_type);
		free(er.buffer);
		asn_sequence_del(&n.l.list, 0, 0);
	}
	free(n.l.list.array);
}

static void
wire(void) {
	bytes(&asn_DEF_O3M, K_OCTETS, 3, "03616161", "03616161");
	bytes(&asn_DEF_O3B, K_OCTETS, 3, "03616161", "03616161");
	bytes(&asn_DEF_B3M, K_BITS, 3, "0380", "0380");
	bytes(&asn_DEF_I3M, K_OCTETS, 3, "03c38708", "03616161");
	bytes(&asn_DEF_Bm, K_U16, 3, "03006100610061", "03006100610061");
	bytes(&asn_DEF_Pf, K_OCTETS, 3, "0300", "0300");
	bytes(&asn_DEF_L3M, K_LIST, 3, "03e0", "03e0");
	bytes(&asn_DEF_T3M, K_LIST, 3, "03e0", "03e0");
	bytes(&asn_DEF_N3M, K_BITS, 1, "0380", "0380");
	bytes(&asn_DEF_O35, K_OCTETS, 3, "18585840", "00616161");
	/* extension bit, then the semi-constrained length */
	bytes(&asn_DEF_OE, K_OCTETS, 1, "80b080", "800161");

	/*
	 * A length field of lb..ub (3..5, 2 bits) holding 3, that is 6 units:
	 * the string decoders take it and the constraint check refuses it.
	 */
	decode(&asn_DEF_O35, 0, "d8585858585840", 1, 0);
	decode(&asn_DEF_O35, 1, "c0616161616161", 1, 0);
	decode(&asn_DEF_B35, 0, "ff", 1, 0);
	decode(&asn_DEF_B35, 1, "c0fc", 1, 0);
	decode(&asn_DEF_I35, 0, "f0e1c3870e10", 1, 0);
	decode(&asn_DEF_I35, 1, "c0616161616161", 1, 0);
	/* lb..MAX: any length is well formed; the constraint check is apart */
	decode(&asn_DEF_O3M, 0, "0161", 1, 0);
	decode(&asn_DEF_O3M, 1, "0161", 1, 0);
}

int
main(void) {
	strings();
	lists();
	combined();
	constructed();
	wire();
	return 0;
}
