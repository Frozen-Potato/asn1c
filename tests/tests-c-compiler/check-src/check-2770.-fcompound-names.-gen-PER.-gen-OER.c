/*
 * X.691 19.8 and 11.9.3.4: the presence bitmap of the extension additions,
 * from 16K additions on in fragments (11.9.3.8). The bytes expected here are
 * written from these clauses, and from X.696 16.4 for OER. The additions are
 * added to the types at run time, as a generated file of that size would be
 * huge. The generated types, with one addition, are the older version.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Seq.h>
#include <Set.h>

#define MAXN 81921
#define BUFSIZE (MAXN / 2)

typedef struct {
	BOOLEAN_t r;
	asn_struct_ctx_t ctx;
	unsigned int presence[(MAXN + 1 + 31) / 32];
	void *a[];
} huge_st;

typedef struct {
	asn_TYPE_descriptor_t td;
	asn_SEQUENCE_specifics_t seq;
	asn_SET_specifics_t set;
	asn_TYPE_member_t *elm;
	size_t n;			/* Extension additions */
} huge_t;

static void
make(huge_t *h, int is_set, size_t n) {
	const asn_TYPE_descriptor_t *base = is_set ? &asn_DEF_Set : &asn_DEF_Seq;
	static unsigned int mandatory[(MAXN + 1 + 31) / 32];
	static int oms[MAXN];
	size_t i;

	memset(h, 0, sizeof(*h));
	h->n = n;
	h->td = *base;
	h->elm = calloc(n + 1, sizeof(h->elm[0]));
	assert(h->elm);
	h->elm[0] = base->elements[0];
	h->elm[0].memb_offset = offsetof(huge_st, r);
	for(i = 1; i <= n; i++) {
		h->elm[i] = base->elements[1];
		h->elm[i].memb_offset = offsetof(huge_st, a) + (i - 1) * sizeof(void *);
		h->elm[i].optional = n - i + 1;
	}
	h->td.elements = h->elm;
	h->td.elements_count = n + 1;
	if(is_set) {
		h->set = *(const asn_SET_specifics_t *)base->specifics;
		h->set.struct_size = sizeof(huge_st) + n * sizeof(void *);
		h->set.ctx_offset = offsetof(huge_st, ctx);
		h->set.pres_offset = offsetof(huge_st, presence);
		*(uint8_t *)mandatory = 1 << 7;	/* r */
		h->set._mandatory_elements = mandatory;
		h->set.ext_end = n + 1;
		h->td.specifics = &h->set;
	} else {
		h->seq = *(const asn_SEQUENCE_specifics_t *)base->specifics;
		h->seq.struct_size = sizeof(huge_st) + n * sizeof(void *);
		h->seq.ctx_offset = offsetof(huge_st, ctx);
		assert(n <= MAXN);
		for(i = 0; i < n; i++) oms[i] = i + 1;
		h->seq.oms = oms;
		h->seq.roms_count = 0;
		h->seq.aoms_count = n;
		h->td.specifics = &h->seq;
	}
}

/* Additions which the values here have: first, last and around fragments */
static int
wanted(size_t i, size_t n) {
	return i == 0 || i == n - 1 || i == 16383 || i == 16384 || i == 65535
	       || i == 65536;
}

typedef struct {
	uint8_t *buf;
	size_t bits;
} out_t;

static void
put(out_t *o, unsigned value, int width) {
	while(width--) {
		if((value >> width) & 1)
			o->buf[o->bits >> 3] |= 0x80 >> (o->bits & 7);
		o->bits++;
	}
}

static void
align(out_t *o, int aligned) {
	if(aligned) o->bits = (o->bits + 7) & ~(size_t)7;
}

static void
bitmap(out_t *o, size_t from, size_t count, size_t n) {
	size_t i;
	for(i = from; i < from + count; i++) put(o, wanted(i, n), 1);
}

/* The expected PER encoding of a value with r TRUE; returns its size */
static size_t
expect_per(uint8_t *buf, size_t n, int aligned) {
	out_t o = {buf, 0};
	size_t done = 0, i;

	memset(buf, 0, BUFSIZE);
	put(&o, 1, 1);	/* 19.1: additions are present */
	put(&o, 1, 1);	/* r */
	if(n <= 64) {	/* 11.9.3.4 */
		put(&o, 0, 1);
		put(&o, n - 1, 6);
		bitmap(&o, 0, n, n);
	} else {
		put(&o, 1, 1);
		while(n - done >= 16384) {	/* 11.9.3.8.1 */
			size_t m = (n - done) / 16384;
			if(m > 4) m = 4;
			align(&o, aligned);
			put(&o, 0xc0 | m, 8);
			bitmap(&o, done, m * 16384, n);
			done += m * 16384;
		}
		/* 11.9.3.8.3: the rest, which may be nothing */
		align(&o, aligned);
		if(n - done <= 127)
			put(&o, n - done, 8);
		else
			put(&o, 0x8000 | (n - done), 16);
		bitmap(&o, done, n - done, n);
	}
	for(i = 0; i < n; i++) {	/* 19.9, 11.2: NULL in an open type */
		if(!wanted(i, n)) continue;
		align(&o, aligned);
		put(&o, 1, 8);
		put(&o, 0, 8);
	}
	return (o.bits + 7) / 8;
}

/* X.696 16: preamble, r, the presence bitmap, the open types */
static size_t
expect_oer(uint8_t *buf, size_t n) {
	out_t o = {buf, 0};
	size_t len = 1 + (n + 7) / 8, i;

	memset(buf, 0, BUFSIZE);
	put(&o, 0x80, 8);
	put(&o, 0xff, 8);
	if(len < 128)
		put(&o, len, 8);
	else if(len < 256)
		put(&o, 0x8100 | len, 16);
	else
		put(&o, 0x820000 | len, 24);
	put(&o, (8 - n % 8) % 8, 8);
	bitmap(&o, 0, n, n);
	align(&o, 1);
	for(i = 0; i < n; i++)
		if(wanted(i, n)) put(&o, 0, 8);
	return o.bits / 8;
}

static huge_st *
value(huge_t *h) {
	huge_st *st = calloc(1, sizeof(huge_st) + h->n * sizeof(void *));
	size_t i;

	assert(st);
	st->r = 1;
	for(i = 0; i < h->n; i++)
		if(wanted(i, h->n)) assert((st->a[i] = calloc(1, sizeof(NULL_t))));
	return st;
}

static asn_dec_rval_t
decode(huge_t *h, enum asn_transfer_syntax syntax, const uint8_t *buf,
       size_t size, huge_st **st) {
	/* An exact copy, so that a read past the input is seen */
	uint8_t *copy = malloc(size ? size : 1);
	asn_dec_rval_t rv;
	void *p = 0;

	assert(copy);
	memcpy(copy, buf, size);
	rv = asn_decode(0, syntax, &h->td, &p, copy, size);
	free(copy);
	*st = p;
	return rv;
}

static void
check(int is_set, size_t n, enum asn_transfer_syntax syntax) {
	static uint8_t buf[BUFSIZE], exp[BUFSIZE];
	huge_t h, old;
	huge_st *st, *got;
	asn_enc_rval_t er;
	asn_dec_rval_t rv;
	size_t size, i;

	make(&h, is_set, n);
	make(&old, is_set, 1);
	size = syntax == ATS_CANONICAL_OER
	           ? expect_oer(exp, n)
	           : expect_per(exp, n, syntax == ATS_ALIGNED_CANONICAL_PER);
	st = value(&h);
	er = asn_encode_to_buffer(0, syntax, &h.td, st, buf, sizeof(buf));
	if(er.encoded != (ssize_t)size || memcmp(buf, exp, size)) {
		fprintf(stderr, "%s %zu syntax %d: %zd bytes, not %zu\n",
		        h.td.name, n, (int)syntax, er.encoded, size);
		assert(!"encoding");
	}

	/* The OER decoder counts members in a short: encode only from there */
	if(syntax == ATS_CANONICAL_OER && n >= 32767) {
		ASN_STRUCT_FREE(h.td, st);
		free(h.elm);
		free(old.elm);
		return;
	}

	rv = decode(&h, syntax, exp, size, &got);
	assert(rv.code == RC_OK && rv.consumed == size && got && got->r);
	for(i = 0; i < n; i++) assert(!!got->a[i] == wanted(i, n));
	ASN_STRUCT_FREE(h.td, got);

	/* The older version skips the additions it does not know */
	rv = decode(&old, syntax, exp, size, &got);
	assert(rv.code == RC_OK && rv.consumed == size && got && got->r);
	assert(got->a[0]);
	ASN_STRUCT_FREE(old.td, got);

	/* Truncated: at each fragment, around it, and at the end */
	for(i = 0; i <= n; i += 16384) {
		size_t at = i / 8;
		size_t k;
		for(k = 0; k < 6; k++) {
			if(at + k >= size) break;
			rv = decode(&h, syntax, exp, at + k, &got);
			assert(rv.code != RC_OK);
			ASN_STRUCT_FREE(h.td, got);
		}
	}
	rv = decode(&h, syntax, exp, size - 1, &got);
	assert(rv.code != RC_OK);
	ASN_STRUCT_FREE(h.td, got);

	ASN_STRUCT_FREE(h.td, st);
	free(h.elm);
	free(old.elm);
}

/* Lengths which X.691 does not have, and a long form below 65 */
static void
check_lengths(int is_set, enum asn_transfer_syntax syntax) {
	static const uint8_t bad[] = {0xc0, 0xc5, 0xff, 0x00};
	int aligned = syntax == ATS_ALIGNED_CANONICAL_PER;
	huge_t h;
	huge_st *got;
	asn_dec_rval_t rv;
	uint8_t buf[16];
	out_t o = {buf, 0};
	size_t i;

	make(&h, is_set, 3);
	for(i = 0; i < sizeof(bad); i++) {
		memset(buf, 0, sizeof(buf));
		o.bits = 0;
		put(&o, 7, 3);
		align(&o, aligned);
		put(&o, bad[i], 8);
		rv = decode(&h, syntax, buf, sizeof(buf), &got);
		assert(rv.code == RC_FAIL);
		ASN_STRUCT_FREE(h.td, got);
	}

	/* Long form with length 3, as was accepted before */
	memset(buf, 0, sizeof(buf));
	o.bits = 0;
	put(&o, 7, 3);
	align(&o, aligned);
	put(&o, 3, 8);
	put(&o, 4, 3);
	align(&o, aligned);
	put(&o, 1, 8);
	put(&o, 0, 8);
	rv = decode(&h, syntax, buf, (o.bits + 7) / 8, &got);
	assert(rv.code == RC_OK && got->a[0] && !got->a[1] && !got->a[2]);
	ASN_STRUCT_FREE(h.td, got);
	free(h.elm);
}

int
main(int ac, char **av) {
	static const size_t counts[] = {1,     64,    65,    127,   128,
	                                16383, 16384, 16385, 32768, 65535,
	                                65536, 65537, 81920, 81921};
	static const enum asn_transfer_syntax syntax[] = {
	    ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
	    ATS_CANONICAL_OER};
	size_t c;
	int is_set, s;

	(void)ac;
	(void)av;

	for(is_set = 0; is_set < 2; is_set++) {
		for(s = 0; s < 3; s++) {
			/* There is no OER for SET */
			if(is_set && s == 2) continue;
			for(c = 0; c < sizeof(counts) / sizeof(counts[0]); c++)
				check(is_set, counts[c], syntax[s]);
			if(s < 2) check_lengths(is_set, syntax[s]);
		}
	}

	return 0;
}
