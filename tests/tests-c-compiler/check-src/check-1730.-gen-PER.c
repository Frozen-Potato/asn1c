/*
 * The aligned PER decoder added the SIZE lower bound to an unconstrained
 * length (X.691 11.9.3.5: "n" itself is encoded): a value did not decode, or
 * decoded as another one. The expected bytes are built here from X.691 11.9
 * and 30.5, without the library, and compared with what the encoder writes and
 * given to the decoder. See 1730-aper-size-lower-bound-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <OM.h>
#include <BM.h>
#include <IM.h>
#include <FM.h>
#include <NM.h>
#include <PM.h>
#include <VM.h>
#include <HM.h>
#include <UM.h>
#include <LM.h>
#include <O70.h>
#include <B70.h>
#include <I70.h>
#include <O36.h>
#include <B36.h>
#include <I36.h>
#include <O35.h>
#include <B35.h>
#include <I35.h>
#include <OF1.h>
#include <BF1.h>
#include <IF1.h>
#include <OF2.h>
#include <BF2.h>
#include <IF2.h>
#include <OF3.h>
#include <BF3.h>
#include <IF3.h>
#include <OX.h>
#include <BX.h>
#include <IX.h>
#include <OX70.h>
#include <OXS.h>
#include <BXS.h>
#include <IXS.h>
#include <W.h>

#define BUFSZ	400000

/* The expected encoding, written bit by bit */
static uint8_t expect[BUFSZ];
static size_t bits;

static void
put(unsigned long v, int n) {
	while(n-- > 0) {
		assert(bits / 8 < BUFSZ);
		if((v >> n) & 1) expect[bits / 8] |= 0x80 >> (bits % 8);
		bits++;
	}
}
static void align(void) { bits = (bits + 7) & ~(size_t)7; }
static void reset(void) { memset(expect, 0, sizeof(expect)); bits = 0; }
static size_t length(void) { return bits ? (bits + 7) / 8 : 1; }

/* Unit i of the value: an octet, a bit or a character, as encoded */
static unsigned long
unit(char kind, size_t i) {
	switch(kind) {
	case 'O': return (i * 7 + 1) & 0xff;
	case 'B': return (i % 3) == 0;
	case 'I': return 'a' + i % 26;
	case 'N': return 1 + i % 10;	/* index in " 0123456789" */
	case 'H': return 0x100 + i % 500;
	case 'U': return 0x10000 + i % 100;
	}
	return (i & 1);	/* 'L': BOOLEAN */
}
static int
unit_bits(char kind) {
	switch(kind) {
	case 'B': case 'L': return 1;
	case 'N': return 4;
	case 'H': return 16;
	case 'U': return 32;
	}
	return 8;
}

static void
put_units(char kind, size_t from, size_t count) {
	size_t i;
	for(i = from; i < from + count; i++)
		put(unit(kind, i), unit_bits(kind));
}

/* X.691 11.9.3.5 to 11.9.3.8: an unconstrained length of n, with the units */
static void
put_unconstrained(char kind, size_t n) {
	size_t done = 0;
	for(;;) {
		size_t left = n - done;
		align();
		if(left >= 16384) {
			size_t m = left / 16384 > 4 ? 4 : left / 16384;
			put(0xc0 | m, 8);
			put_units(kind, done, m * 16384);
			done += m * 16384;
			continue;
		}
		if(left < 128) put(left, 8);
		else put(0x8000 | left, 16);
		put_units(kind, done, left);
		return;
	}
}

/*
 * form: 'u' unconstrained length; 'c' constrained whole number, lb..65535;
 * 's' constrained, 3..6; 'f' fixed size below 64K, no length.
 */
static void
put_value(char kind, char form, size_t lb, size_t n) {
	switch(form) {
	case 'u':
		put_unconstrained(kind, n);
		return;
	case 'c':	/* 11.5.7.3: two octets */
		align(); put(n - lb, 16); break;
	case 's':	/* 11.5.7.1: range 4, two bits */
		put(n - lb, 2); break;
	}
	align();
	put_units(kind, 0, n);
}

/* The library value of n units */
static void *
value(char kind, size_t n) {
	OCTET_STRING_t *st;
	size_t i, w = unit_bits(kind);

	if(kind == 'L') {
		LM_t *l = calloc(1, sizeof(*l));
		for(i = 0; i < n; i++) {
			BOOLEAN_t *b = calloc(1, sizeof(*b));
			*b = unit(kind, i);
			assert(ASN_SEQUENCE_ADD(&l->list, b) == 0);
		}
		return l;
	}

	if(kind == 'B') {
		BIT_STRING_t *b = calloc(1, sizeof(*b));
		b->size = (n + 7) / 8;
		b->bits_unused = b->size * 8 - n;
		b->buf = calloc(1, b->size + 1);
		for(i = 0; i < n; i++)
			if(unit(kind, i)) b->buf[i / 8] |= 0x80 >> (i % 8);
		return b;
	}

	st = calloc(1, sizeof(*st));
	w = w == 4 ? 1 : w / 8;
	st->size = n * w;
	st->buf = calloc(1, st->size + 1);
	for(i = 0; i < n; i++) {
		unsigned long c = unit(kind, i);
		size_t j;
		if(kind == 'N') c = '0' + i % 10;
		for(j = 0; j < w; j++)
			st->buf[i * w + j] = c >> (8 * (w - 1 - j));
	}
	return st;
}

static uint8_t got[BUFSZ];

static void
decode_same(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
		const uint8_t *buf, size_t size, const void *st) {
	void *back = 0;
	asn_dec_rval_t rv = asn_decode(0, syntax, td, &back, buf, size);

	if(rv.code != RC_OK || rv.consumed != size) {
		fprintf(stderr, "%s: decode code %d, consumed %zu of %zu\n",
			td->name, (int)rv.code, rv.consumed, size);
		assert(!"decode");
	}
	if(td->op->compare_struct(td, st, back) != 0) {
		fprintf(stderr, "%s: another value decoded from %zu octets\n",
			td->name, size);
		assert(!"value");
	}
	ASN_STRUCT_FREE(*td, back);
}

/* Encode st, compare with expect[], decode in APER and in UPER */
static void
check_expected(const asn_TYPE_descriptor_t *td, const void *st, size_t n) {
	asn_enc_rval_t er;

	er = asn_encode_to_buffer(0, ATS_ALIGNED_CANONICAL_PER, td, st, got,
			sizeof(got));
	if(er.encoded != (ssize_t)length()
	   || memcmp(got, expect, length()) != 0) {
		fprintf(stderr, "%s n=%zu: %zd octets, expected %zu: "
			"%02x %02x %02x, expected %02x %02x %02x\n",
			td->name, n, er.encoded, length(),
			got[0], got[1], got[2],
			expect[0], expect[1], expect[2]);
		assert(!"encode");
	}
	decode_same(td, ATS_ALIGNED_CANONICAL_PER, expect, length(), st);

	er = asn_encode_to_buffer(0, ATS_UNALIGNED_CANONICAL_PER, td, st, got,
			sizeof(got));
	assert(er.encoded > 0);
	decode_same(td, ATS_UNALIGNED_CANONICAL_PER, got, er.encoded, st);
}

/* ext: -1 not extensible, else the value of the extension bit */
static void
one(const asn_TYPE_descriptor_t *td, char kind, char form, int ext, size_t n) {
	void *st = value(kind, n);
	char errbuf[128];
	size_t errlen = sizeof(errbuf);

	assert(asn_check_constraints(td, st, errbuf, &errlen) == 0);
	reset();
	if(ext >= 0) put(ext, 1);
	put_value(kind, form, 3, n);
	check_expected(td, st, n);
	ASN_STRUCT_FREE(*td, st);
}

static const size_t lengths[] = { 3, 4, 127, 128, 16383, 16384, 16385,
	32768, 65535, 65536, 65537, 70000 };

static void
upto(const asn_TYPE_descriptor_t *td, char kind, char form, int ext,
		size_t ub) {
	size_t i;
	for(i = 0; i < sizeof(lengths) / sizeof(lengths[0]); i++)
		if(lengths[i] <= ub)
			one(td, kind, form, ext, lengths[i]);
}

/* A length outside the root: unconstrained, the extension bit 1 (16.6, 17.3) */
static void
outside(const asn_TYPE_descriptor_t *td, char kind, size_t n) {
	void *st = value(kind, n);

	reset();
	put(1, 1);
	put_unconstrained(kind, n);
	check_expected(td, st, n);
	ASN_STRUCT_FREE(*td, st);
}

/* The bit of an extensible SIZE with no upper bound below 64K: decoder only */
static void
outside_decode(const asn_TYPE_descriptor_t *td, char kind, size_t n) {
	void *st = value(kind, n);

	reset();
	put(1, 1);
	put_unconstrained(kind, n);
	decode_same(td, ATS_ALIGNED_CANONICAL_PER, expect, length(), st);
	ASN_STRUCT_FREE(*td, st);
}

/* A length below the root: decoded as it is, the constraint check refuses it */
static void
below(const asn_TYPE_descriptor_t *td, char kind, size_t n) {
	void *st = value(kind, n);
	void *back = 0;
	char errbuf[128];
	size_t errlen = sizeof(errbuf);
	asn_dec_rval_t rv;

	reset();
	put_unconstrained(kind, n);
	rv = asn_decode(0, ATS_ALIGNED_CANONICAL_PER, td, &back, expect,
			length());
	assert(rv.code == RC_OK && rv.consumed == length());
	assert(td->op->compare_struct(td, st, back) == 0);
	assert(asn_check_constraints(td, back, errbuf, &errlen) != 0);
	ASN_STRUCT_FREE(*td, back);
	ASN_STRUCT_FREE(*td, st);
}

static void
sequence(size_t n) {
	W_t *w = calloc(1, sizeof(*w));
	OM_t *o = value('O', n);
	BM_t *b = value('B', n);
	IM_t *i = value('I', n);
	HM_t *h = value('H', n);

	w->f = 1;
	w->o = *o; w->b = *b; w->i = *i; w->h = *h;
	w->tail = 0xa5;
	free(o); free(b); free(i); free(h);

	reset();
	put(1, 1);
	put_unconstrained('O', n);
	put_unconstrained('B', n);
	put_unconstrained('I', n);
	put_unconstrained('H', n);
	align(); put(0xa5, 8);
	check_expected(&asn_DEF_W, w, n);
	ASN_STRUCT_FREE(asn_DEF_W, w);
}

int
main(void) {
	size_t i;

	/* The literal case of the report */
	{
		OM_t *st = value('O', 3);
		uint8_t buf[] = { 0x03, 0x01, 0x08, 0x0f };
		reset();
		put_value('O', 'u', 3, 3);
		assert(length() == 4 && memcmp(expect, buf, 4) == 0);
		check_expected(&asn_DEF_OM, st, 3);
		ASN_STRUCT_FREE(asn_DEF_OM, st);
	}

	upto(&asn_DEF_OM, 'O', 'u', -1, 70000);
	upto(&asn_DEF_BM, 'B', 'u', -1, 70000);
	upto(&asn_DEF_IM, 'I', 'u', -1, 70000);
	upto(&asn_DEF_FM, 'I', 'u', -1, 70000);
	upto(&asn_DEF_NM, 'N', 'u', -1, 70000);
	upto(&asn_DEF_PM, 'I', 'u', -1, 70000);
	upto(&asn_DEF_VM, 'I', 'u', -1, 70000);
	upto(&asn_DEF_HM, 'H', 'u', -1, 70000);
	upto(&asn_DEF_UM, 'U', 'u', -1, 70000);
	upto(&asn_DEF_LM, 'L', 'u', -1, 70000);

	upto(&asn_DEF_O70, 'O', 'u', -1, 70000);
	upto(&asn_DEF_B70, 'B', 'u', -1, 70000);
	upto(&asn_DEF_I70, 'I', 'u', -1, 70000);
	upto(&asn_DEF_O36, 'O', 'u', -1, 65536);
	upto(&asn_DEF_B36, 'B', 'u', -1, 65536);
	upto(&asn_DEF_I36, 'I', 'u', -1, 65536);
	upto(&asn_DEF_O35, 'O', 'c', -1, 65535);
	upto(&asn_DEF_B35, 'B', 'c', -1, 65535);
	upto(&asn_DEF_I35, 'I', 'c', -1, 65535);

	one(&asn_DEF_OF1, 'O', 'f', -1, 65535);
	one(&asn_DEF_BF1, 'B', 'f', -1, 65535);
	one(&asn_DEF_IF1, 'I', 'f', -1, 65535);
	one(&asn_DEF_OF2, 'O', 'u', -1, 65536);
	one(&asn_DEF_BF2, 'B', 'u', -1, 65536);
	one(&asn_DEF_IF2, 'I', 'u', -1, 65536);
	one(&asn_DEF_OF3, 'O', 'u', -1, 70000);
	one(&asn_DEF_BF3, 'B', 'u', -1, 70001);
	one(&asn_DEF_IF3, 'I', 'u', -1, 70000);

	upto(&asn_DEF_OX, 'O', 'u', 0, 70000);
	upto(&asn_DEF_BX, 'B', 'u', 0, 70000);
	upto(&asn_DEF_IX, 'I', 'u', 0, 70000);
	upto(&asn_DEF_OX70, 'O', 'u', 0, 70000);
	for(i = 3; i <= 6; i++) {
		one(&asn_DEF_OXS, 'O', 's', 0, i);
		one(&asn_DEF_BXS, 'B', 's', 0, i);
		one(&asn_DEF_IXS, 'I', 's', 0, i);
	}
	outside(&asn_DEF_OXS, 'O', 7);
	outside(&asn_DEF_OXS, 'O', 1);
	outside(&asn_DEF_BXS, 'B', 20000);
	outside(&asn_DEF_IXS, 'I', 70000);
	outside_decode(&asn_DEF_OX, 'O', 1);
	outside_decode(&asn_DEF_BX, 'B', 1);
	outside_decode(&asn_DEF_OX70, 'O', 70001);

	below(&asn_DEF_OM, 'O', 1);
	below(&asn_DEF_BM, 'B', 2);
	below(&asn_DEF_IM, 'I', 1);
	below(&asn_DEF_O70, 'O', 2);

	sequence(3);
	sequence(200);
	sequence(16385);
	sequence(65536);

	printf("OK\n");
	return 0;
}
