/*
 * A base 2 REAL and a base 10 one of the same number are told equal exactly
 * (the base 10 value is the lower one, X.680 21.3 NOTE) beyond the sizes the
 * exact comparison takes: 5^100001 x 2^100001 is 1E100001 (a decimal exponent
 * over 100000), and 2^-100001 is 5^100001 x 10^-100001 (a text of 69898
 * digits). The mantissa is made here by the schoolbook method. A number one
 * exponent away is told by its size. See 441-real-tie-run-time-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Big.h>

#define	K	100001

/* 5^k as limbs of 2^32 (little endian); the number of limbs in *n */
static uint32_t *
pow5(int k, size_t *n) {
	uint32_t *l = calloc((size_t)k / 13 + 8, sizeof(uint32_t));
	size_t len = 1, i;
	int j;

	assert(l);
	l[0] = 1;
	for(j = 0; j < k; j++) {
		uint64_t c = 0;
		for(i = 0; i < len; i++) {
			uint64_t t = (uint64_t)l[i] * 5u + c;
			l[i] = (uint32_t)(t & 0xFFFFFFFFu);
			c = t >> 32;
		}
		if(c) l[len++] = (uint32_t)c;
	}
	*n = len;
	return l;
}

/* the content octets of N x 2^e, N the limbs, e of 3 octets: 0x82 e2 e1 e0 N... */
static uint8_t *
binary(const uint32_t *l, size_t len, long e, size_t *size) {
	size_t nb = len * 4, i, o = 0;
	uint8_t *b = malloc(nb + 8);
	uint8_t e3[3];

	assert(b);
	e3[0] = (uint8_t)((e >> 16) & 0xFF);
	e3[1] = (uint8_t)((e >> 8) & 0xFF);
	e3[2] = (uint8_t)(e & 0xFF);
	b[o++] = 0x82;
	b[o++] = e3[0];
	b[o++] = e3[1];
	b[o++] = e3[2];
	for(i = len; i > 0; i--) {
		int k;
		for(k = 3; k >= 0; k--) {
			uint8_t v = (uint8_t)((l[i - 1] >> (8 * k)) & 0xFF);
			if(o > 4 || v) b[o++] = v;
		}
	}
	*size = o;
	return b;
}

/* the decimal digits of limbs (radix 10^9 by repeated division) */
static char *
digits(const uint32_t *l, size_t len, size_t *nd) {
	uint32_t *w = malloc(len * sizeof(uint32_t));
	char *out = malloc(len * 10 + 2), *p;
	size_t n = len, cnt = 0, i;

	assert(w && out);
	memcpy(w, l, len * sizeof(uint32_t));
	p = out + len * 10 + 1;
	*p = '\0';
	while(n) {
		uint64_t r = 0;
		int j;
		for(i = n; i > 0; i--) {
			uint64_t cur = (r << 32) | w[i - 1];
			w[i - 1] = (uint32_t)(cur / 1000000000u);
			r = cur % 1000000000u;
		}
		while(n && !w[n - 1]) n--;
		for(j = 0; j < 9; j++) {
			if(!n && !r) break;
			*--p = (char)('0' + (int)(r % 10));
			r /= 10;
			cnt++;
		}
	}
	memmove(out, p, cnt + 1);
	free(w);
	*nd = cnt;
	return out;
}

static void
mk(Big_t *r, const uint8_t *o, size_t n) {
	r->buf = MALLOC(n + 1);
	assert(r->buf);
	memcpy(r->buf, o, n);
	r->buf[n] = 0;
	r->size = n;
}

static void
dec(Big_t *r, const char *prefix, int e, const char *mid) {
	char *t = malloc(strlen(prefix) + strlen(mid) + 32);

	assert(t);
	sprintf(t, "%s%s%d", prefix, mid, e);
	memset(r, 0, sizeof(*r));
	assert(asn_REAL_set_decimal(r, t, strlen(t)) == 0);
	free(t);
}

int
main(void) {
	size_t n5, nb, nb1, nd;
	uint32_t *l = pow5(K, &n5);
	uint8_t *oct = binary(l, n5, K, &nb);		/* 5^K x 2^K = 1E100001 */
	uint8_t *oct1 = binary(l, n5, K + 1, &nb1);	/* twice that */
	uint8_t tiny[5];				/* 2^-K */
	char *dg = digits(l, n5, &nd);
	char *big;
	Big_t bin, bin2, d1, d2, small, two;

	tiny[0] = 0x82;
	tiny[1] = (uint8_t)(((-K) >> 16) & 0xFF);
	tiny[2] = (uint8_t)(((-K) >> 8) & 0xFF);
	tiny[3] = (uint8_t)((-K) & 0xFF);
	tiny[4] = 0x01;
	memset(&bin, 0, sizeof(bin));
	memset(&bin2, 0, sizeof(bin2));
	memset(&two, 0, sizeof(two));
	mk(&bin, oct, nb);
	mk(&bin2, oct1, nb1);
	mk(&two, tiny, sizeof(tiny));
	dec(&d1, "1E", K, "");
	dec(&d2, "1E", K + 1, "");

	/* equal numbers: the base 10 value is below the base 2 one */
	assert(REAL_compare(&asn_DEF_Big, &d1, &bin) < 0);
	assert(REAL_compare(&asn_DEF_Big, &bin, &d1) > 0);
	/* 2E100001 against 1E100001 and 1E100002: told by their size */
	assert(REAL_compare(&asn_DEF_Big, &bin2, &d1) > 0);
	assert(REAL_compare(&asn_DEF_Big, &d1, &bin2) < 0);
	assert(REAL_compare(&asn_DEF_Big, &bin2, &d2) < 0);
	assert(REAL_compare(&asn_DEF_Big, &d2, &bin2) > 0);
	assert(REAL_compare(&asn_DEF_Big, &bin, &d2) < 0);
	/* against the content octets of the number: equal exactly */
	assert(asn_REAL_cmp_base2(&d1, (const char *)oct, nb) == 0);
	assert(asn_REAL_cmp_base2(&bin, (const char *)oct, nb) == 0);
	assert(asn_REAL_cmp_base2(&d2, (const char *)oct, nb) > 0);
	assert(asn_REAL_cmp_base2(&d1, (const char *)oct1, nb1) < 0);
	/* a base 2 value against the literal of its number: above it (a tie) */
	assert(asn_REAL_cmp_literal(&bin, "1E100001") > 0);
	assert(asn_REAL_cmp_literal(&bin, "1E100002") < 0);
	assert(asn_REAL_cmp_literal(&bin2, "1E100001") > 0);

	/* 2^-K against 5^K E-K, a text of 69898 digits */
	big = malloc(nd + 32);
	assert(big);
	sprintf(big, "%sE-%d", dg, K);
	memset(&small, 0, sizeof(small));
	assert(asn_REAL_set_decimal(&small, big, strlen(big)) == 0);
	assert(REAL_compare(&asn_DEF_Big, &small, &two) < 0);
	assert(REAL_compare(&asn_DEF_Big, &two, &small) > 0);
	assert(asn_REAL_cmp_base2(&small, (const char *)tiny, sizeof(tiny)) == 0);
	assert(asn_REAL_cmp_base2(&two, (const char *)tiny, sizeof(tiny)) == 0);

	free(big);
	free(bin.buf);
	free(bin2.buf);
	free(two.buf);
	free(d1.buf);
	free(d2.buf);
	free(small.buf);
	free(oct);
	free(oct1);
	free(dg);
	free(l);
	return 0;
}
