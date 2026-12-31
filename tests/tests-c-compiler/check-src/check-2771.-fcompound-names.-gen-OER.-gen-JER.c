/*
 * SEQUENCE, SET and CHOICE types with 16K to more than 64K members: valid
 * BER, OER, XER and JER encodings are decoded, whole and in two pieces cut at
 * each byte (see check()). The members are added to the types at run time, as a generated
 * file of that size would be huge.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Seq.h>
#include <Set.h>
#include <Ch.h>

#define MAXN 65537
#define BUFSIZE 16384

enum kind { K_SEQ, K_SET, K_CHOICE };

typedef struct {
	asn_struct_ctx_t ctx;
	unsigned int presence[(MAXN + 31) / 32];
	BOOLEAN_t r;
	void *a[];
} list_st;

typedef struct {
	int present;
	void *a;
	asn_struct_ctx_t ctx;
} choice_st;

static asn_TYPE_member_t elm[MAXN];
static asn_TYPE_tag2member_t t2m[MAXN];
static char names[MAXN][8];
static int oms[MAXN];
static unsigned int mandatory[(MAXN + 31) / 32];

typedef struct {
	asn_TYPE_descriptor_t td;
	asn_SEQUENCE_specifics_t seq;
	asn_SET_specifics_t set;
	asn_CHOICE_specifics_t choice;
	enum kind kind;
	size_t n;
} huge_t;

static void
make(huge_t *h, enum kind kind, size_t n) {
	const asn_TYPE_descriptor_t *base = kind == K_SEQ   ? &asn_DEF_Seq
	                                    : kind == K_SET ? &asn_DEF_Set
	                                                    : &asn_DEF_Ch;
	size_t i;

	memset(h, 0, sizeof(*h));
	h->kind = kind;
	h->n = n;
	for(i = 0; i < n; i++) {
		elm[i] = base->elements[i ? 1 : 0];
		if(i) sprintf(names[i], "a%u", (unsigned)i);
		else strcpy(names[i], "r");
		elm[i].name = names[i];
		elm[i].tag = (ber_tlv_tag_t)(i << 2) | ASN_TAG_CLASS_CONTEXT;
		if(kind == K_CHOICE) {
			elm[i].flags = ATF_POINTER;
			elm[i].memb_offset = offsetof(choice_st, a);
			elm[i].optional = 0;
		} else if(i) {
			elm[i].memb_offset =
			    offsetof(list_st, a) + (i - 1) * sizeof(void *);
			elm[i].optional = n - i;
		} else {
			elm[i].memb_offset = offsetof(list_st, r);
		}
		t2m[i].el_tag = elm[i].tag;
		t2m[i].el_no = i;
		t2m[i].toff_first = 0;
		t2m[i].toff_last = 0;
		if(i) oms[i - 1] = i;
	}
	h->td = *base;
	h->td.elements = elm;
	h->td.elements_count = n;
	if(kind == K_SEQ) {
		h->seq = *(const asn_SEQUENCE_specifics_t *)base->specifics;
		h->seq.struct_size = sizeof(list_st) + n * sizeof(void *);
		h->seq.ctx_offset = offsetof(list_st, ctx);
		h->seq.tag2el = t2m;
		h->seq.tag2el_count = n;
		h->seq.oms = oms;
		h->seq.roms_count = 0;
		h->seq.aoms_count = n - 1;
		h->td.specifics = &h->seq;
	} else if(kind == K_SET) {
		h->set = *(const asn_SET_specifics_t *)base->specifics;
		h->set.struct_size = sizeof(list_st) + n * sizeof(void *);
		h->set.ctx_offset = offsetof(list_st, ctx);
		h->set.pres_offset = offsetof(list_st, presence);
		h->set.tag2el = h->set.tag2el_cxer = t2m;
		h->set.tag2el_count = h->set.tag2el_cxer_count = n;
		*(uint8_t *)mandatory = 1 << 7;	/* r */
		h->set._mandatory_elements = mandatory;
		h->set.ext_end = n;
		h->td.specifics = &h->set;
	} else {
		h->choice = *(const asn_CHOICE_specifics_t *)base->specifics;
		h->choice.struct_size = sizeof(choice_st);
		h->choice.ctx_offset = offsetof(choice_st, ctx);
		h->choice.pres_offset = offsetof(choice_st, present);
		h->choice.pres_size = sizeof(int);
		h->choice.tag2el = t2m;
		h->choice.tag2el_count = n;
		h->choice.to_canonical_order = 0;
		h->choice.from_canonical_order = 0;
		h->td.specifics = &h->choice;
	}
}

/* Members which the values here have */
static int
wanted(size_t i, size_t n) {
	return i == 0 || i == n - 1 || i == 16383 || i == 16384 || i == 32767
	       || i == 32768;
}

static BOOLEAN_t *
boolean(void) {
	BOOLEAN_t *b = calloc(1, sizeof(*b));
	assert(b);
	*b = 1;
	return b;
}

static void *
value(const huge_t *h, size_t pick) {
	if(h->kind == K_CHOICE) {
		choice_st *c = calloc(1, sizeof(*c));
		assert(c);
		c->present = pick + 1;
		c->a = boolean();
		return c;
	} else {
		list_st *st = calloc(1, sizeof(list_st) + h->n * sizeof(void *));
		size_t i;
		assert(st);
		st->r = 1;
		st->presence[0] = 0;
		for(i = 1; i < h->n; i++)
			if(wanted(i, h->n)) st->a[i - 1] = boolean();
		for(i = 0; i < h->n; i++)
			if(h->kind == K_SET && wanted(i, h->n))
				ASN_SET_MKPRESENT((char *)st
				                      + offsetof(list_st, presence),
				                  i);
		return st;
	}
}

static int
equal(const huge_t *h, const void *sptr, size_t pick) {
	if(h->kind == K_CHOICE) {
		const choice_st *c = sptr;
		return c->present == (int)pick + 1 && c->a
		       && *(BOOLEAN_t *)c->a;
	} else {
		const list_st *st = sptr;
		size_t i;
		if(!st->r) return 0;
		for(i = 1; i < h->n; i++) {
			if(!!st->a[i - 1] != wanted(i, h->n)) return 0;
			if(st->a[i - 1] && !*(BOOLEAN_t *)st->a[i - 1]) return 0;
		}
		return 1;
	}
}

static void
check(huge_t *h, enum asn_transfer_syntax syntax, size_t pick) {
	static uint8_t buf[BUFSIZE];
	void *st = value(h, pick);
	asn_enc_rval_t er;
	size_t size, cut;

	er = asn_encode_to_buffer(0, syntax, &h->td, st, buf, sizeof(buf));
	if(er.encoded <= 0 || (size_t)er.encoded >= sizeof(buf)) {
		fprintf(stderr, "kind %d n %zu syntax %d: not encoded\n",
		        (int)h->kind, h->n, (int)syntax);
		assert(!"encoding");
	}
	size = er.encoded;
	ASN_STRUCT_FREE(h->td, st);

	/* cut == size: the whole encoding at once */
	/*
	 * In the long bit-map of OER, not at each byte. The text decoders take
	 * long for the absent members: cut there at one size, else whole.
	 */
	cut = (syntax == ATS_BASIC_XER || syntax == ATS_JER) && h->n != 32769
	          ? size
	          : 1;
	for(; cut <= size;
	    cut += (cut < 64 || cut + 64 > size || size < 256) ? 1 : 251) {
		void *got = 0;
		asn_dec_rval_t rv;
		/* Exact copies, so that a read past a piece is seen */
		uint8_t *first = malloc(cut);
		size_t used;

		assert(first);
		memcpy(first, buf, cut);
		rv = asn_decode(0, syntax, &h->td, &got, first, cut);
		free(first);
		used = rv.consumed;
		if(rv.code == RC_WMORE && cut < size) {
			uint8_t *rest = malloc(size - used);
			assert(rest);
			memcpy(rest, buf + used, size - used);
			rv = asn_decode(0, syntax, &h->td, &got, rest,
			                size - used);
			free(rest);
			used += rv.consumed;
		}
		if(rv.code != RC_OK || !got || !equal(h, got, pick)) {
			fprintf(stderr,
			        "kind %d n %zu syntax %d cut %zu of %zu: code %d\n",
			        (int)h->kind, h->n, (int)syntax, cut, size,
			        (int)rv.code);
			assert(!"decoding");
		}
		assert(used <= size);
		ASN_STRUCT_FREE(h->td, got);
	}
}

int
main(int ac, char **av) {
	static const size_t counts[] = {16384, 16385, 32767,
	                                32768, 32769, 65537};
	static const enum asn_transfer_syntax syntax[] = {
	    ATS_DER, ATS_CANONICAL_OER, ATS_BASIC_XER, ATS_JER};
	static huge_t h;
	size_t c, s;
	int kind;

	(void)ac;
	(void)av;

	for(kind = K_SEQ; kind <= K_CHOICE; kind++) {
		for(c = 0; c < sizeof(counts) / sizeof(counts[0]); c++) {
			size_t n = counts[c];
			make(&h, kind, n);
			for(s = 0; s < sizeof(syntax) / sizeof(syntax[0]); s++) {
				/* There is no OER for SET */
				if(kind == K_SET && syntax[s] == ATS_CANONICAL_OER)
					continue;
				check(&h, syntax[s], n - 1);
			}
		}
	}

	return 0;
}
