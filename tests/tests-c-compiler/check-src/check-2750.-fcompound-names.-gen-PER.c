/*
 * X.691 19.3 and 11.9.3.8: 64K or more optional root components. The bytes
 * expected here are written by hand from these clauses. The types have their
 * members added at run time, as a generated file of that size would be huge.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Seq.h>
#include <Set.h>

#define MAXN 131073
#define BUFSIZE (MAXN / 8 + 32)

typedef struct {
	asn_TYPE_descriptor_t td;
	asn_SEQUENCE_specifics_t seq;
	asn_SET_specifics_t set;
	asn_TYPE_member_t *elm;
	size_t n;
} huge_t;

static void
make(huge_t *h, int is_set, int ext, size_t n) {
	const asn_TYPE_descriptor_t *base = is_set ? &asn_DEF_Set : &asn_DEF_Seq;
	size_t end = n * sizeof(void *);
	size_t i;

	memset(h, 0, sizeof(*h));
	h->n = n;
	h->td = *base;
	h->elm = calloc(n, sizeof(h->elm[0]));
	assert(h->elm);
	for(i = 0; i < n; i++) {
		h->elm[i] = base->elements[0];
		h->elm[i].memb_offset = i * sizeof(void *);
		h->elm[i].optional = n - i;
	}
	h->td.elements = h->elm;
	h->td.elements_count = n;

	if(is_set) {
		asn_TYPE_tag2member_t *t2m = calloc(n, sizeof(t2m[0]));
		unsigned *mandatory = calloc((n + 31) / 32, sizeof(unsigned));
		assert(t2m && mandatory);
		for(i = 0; i < n; i++) {
			t2m[i].el_tag = ASN_TAG_CLASS_CONTEXT | (i << 2);
			t2m[i].el_no = i;
		}
		h->set = *(const asn_SET_specifics_t *)base->specifics;
		h->set.pres_offset = end;
		h->set.ctx_offset = end + (n + 31) / 32 * sizeof(unsigned)
		                    + sizeof(void *);
		h->set.ctx_offset -= h->set.ctx_offset % sizeof(void *);
		h->set.struct_size = h->set.ctx_offset + sizeof(asn_struct_ctx_t);
		h->set.tag2el = t2m;
		h->set.tag2el_count = n;
		h->set.tag2el_cxer = t2m;
		h->set.tag2el_cxer_count = n;
		h->set._mandatory_elements = mandatory;
		h->set.first_extension = ext ? (int)n : -1;
		h->set.ext_end = n;
		h->td.specifics = &h->set;
	} else {
		int *oms = calloc(n, sizeof(oms[0]));
		assert(oms);
		for(i = 0; i < n; i++) oms[i] = i;
		h->seq = *(const asn_SEQUENCE_specifics_t *)base->specifics;
		h->seq.ctx_offset = end;
		h->seq.struct_size = end + sizeof(asn_struct_ctx_t);
		h->seq.oms = oms;
		h->seq.roms_count = n;
		h->seq.aoms_count = 0;
		h->seq.first_extension = ext ? (int)n : -1;
		h->td.specifics = &h->seq;
	}
}

static void
unmake(huge_t *h, int is_set) {
	if(is_set) {
		free((void *)h->set.tag2el);
		free((void *)h->set._mandatory_elements);
	} else {
		free((void *)h->seq.oms);
	}
	free(h->elm);
}

/* Which members are present */
static int
present(size_t i, size_t n) {
	size_t r = i % 16384;
	return i % 997 == 0 || r == 0 || r == 16383 || i == n - 1;
}

/* The encoding by the clauses, one bit at a time */
static uint8_t expect[BUFSIZE];
static size_t expect_bits;
static size_t mark[16];		/* Octets at which a length determinant begins */
static int marks;

static void
put(unsigned v, int bits) {
	while(bits--) {
		if((v >> bits) & 1)
			expect[expect_bits / 8] |= 0x80 >> (expect_bits % 8);
		expect_bits++;
	}
}

static size_t
make_expected(size_t n, int aligned, int ext) {
	size_t done = 0, i;

	memset(expect, 0, sizeof(expect));
	expect_bits = 0;
	marks = 0;
	if(ext) put(0, 1);	/* 19.1 */
	if(n < 65536) {
		for(i = 0; i < n; i++) put(present(i, n), 1);
	} else {
		for(;;) {
			size_t left = n - done, m;
			if(aligned) expect_bits = (expect_bits + 7) / 8 * 8;
			mark[marks++] = expect_bits / 8;
			if(left >= 16384) {		/* 11.9.3.8 */
				size_t k = left / 16384;
				if(k > 4) k = 4;
				put(0xC0 | k, 8);
				m = k * 16384;
			} else {
				if(left < 128) put(left, 8);	/* 11.9.3.6 */
				else put(0x8000 | left, 16);	/* 11.9.3.7 */
				m = left;
			}
			for(i = 0; i < m; i++) put(present(done + i, n), 1);
			done += m;
			if(left < 16384) break;
		}
	}
	return (expect_bits + 7) / 8;
}

static asn_dec_rval_t
decode(const huge_t *h, int aligned, void **st, const uint8_t *buf,
       size_t size) {
	/* An exact copy, so that a read beyond the end is seen */
	uint8_t *copy = malloc(size ? size : 1);
	asn_dec_rval_t rv;
	assert(copy);
	memcpy(copy, buf, size);
	rv = aligned ? aper_decode_complete(0, &h->td, st, copy, size)
	             : uper_decode_complete(0, &h->td, st, copy, size);
	free(copy);
	return rv;
}

static void
refused(const huge_t *h, int aligned, const uint8_t *buf, size_t size) {
	void *st = 0;
	asn_dec_rval_t rv = decode(h, aligned, &st, buf, size);
	assert(rv.code != RC_OK);
	ASN_STRUCT_FREE(h->td, st);
}

static void
run(int is_set, int ext, size_t n, int aligned) {
	static uint8_t out[BUFSIZE], bad[BUFSIZE];
	huge_t h;
	size_t size = make_expected(n, aligned, ext);
	asn_dec_rval_t rv;
	asn_enc_rval_t er;
	void *st;
	size_t i;
	int k;

	make(&h, is_set, ext, n);

	st = 0;
	rv = decode(&h, aligned, &st, expect, size);
	assert(rv.code == RC_OK && rv.consumed == size);
	for(i = 0; i < n; i++)
		assert(!((void **)st)[i] == !present(i, n));

	er = aligned ? aper_encode_to_buffer(&h.td, 0, st, out, sizeof(out))
	             : uper_encode_to_buffer(&h.td, 0, st, out, sizeof(out));
	assert(er.encoded >= 0 && (size_t)(er.encoded + 7) / 8 == size);
	assert(!memcmp(out, expect, size));
	ASN_STRUCT_FREE(h.td, st);

	/* The input ends early */
	refused(&h, aligned, expect, 0);
	refused(&h, aligned, expect, size / 2);
	refused(&h, aligned, expect, size - 1);
	for(k = 0; k < marks; k++) {
		refused(&h, aligned, expect, mark[k]);
		if(mark[k] + 1 < size)
			refused(&h, aligned, expect, mark[k] + 1);
	}

	/* Length determinants which are not possible (not for shifted octets) */
	if(n >= 65536 && (aligned || !ext)) {
		static const uint8_t wrong[] = { 0xC0, 0xC5, 0xFF };
		for(i = 0; i < sizeof(wrong); i++) {
			memcpy(bad, expect, size);
			bad[mark[0]] = wrong[i];
			refused(&h, aligned, bad, size);
		}
		/* The last length says one bit too many, or too few */
		if(n % 16384 < 128) {
			size_t at = mark[marks - 1];
			memcpy(bad, expect, size);
			bad[at] = n % 16384 + 1;
			refused(&h, aligned, bad, size);
			if(n % 16384) {
				bad[at] = n % 16384 - 1;
				refused(&h, aligned, bad, size);
			}
			/* More than is left */
			bad[at] = 0xC4;
			refused(&h, aligned, bad, size);
		}
	}

	unmake(&h, is_set);
}

int
main(void) {
	static const size_t counts[] = {
		65535, 65536, 65537, 81920, 131072, MAXN };
	size_t c;
	int aligned;

	/* The first octets as the clauses give them */
	make_expected(65536, 0, 0);
	assert(expect[0] == 0xC4 && expect[1 + 8192] == 0x00);
	make_expected(65537, 1, 1);
	assert(expect[0] == 0x00 && expect[1] == 0xC4 && expect[2 + 8192] == 0x01);
	make_expected(81920, 0, 0);
	assert(expect[1 + 8192] == 0xC1 && expect[2 + 8192 + 2048] == 0x00);

	for(c = 0; c < sizeof(counts) / sizeof(counts[0]); c++) {
		for(aligned = 0; aligned < 2; aligned++) {
			run(0, 0, counts[c], aligned);
			run(0, 1, counts[c], aligned);
		}
		/* The SET code is shared; fewer cases are enough */
		run(1, 0, counts[c], c & 1);
		run(1, 1, counts[c], !(c & 1));
	}

	return 0;
}
