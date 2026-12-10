/*
 * The ids of check-302 with -fwide-types, where a REAL is REAL_t (the content
 * octets of X.690 8.5; see 302-real-number-forms-OK.asn1). An id written as a
 * realnumber, with an exponent or not, or as { mantissa M, base 10, exponent
 * E } is a base 10 value (X.680 21.8), so it is accepted in the decimal
 * encoding (X.690 8.5.8) and not in a binary one of the same number; the id
 * written { mantissa 3, base 2, exponent -2 } is the base 2 value 0.75
 * (X.680 21.3 NOTE: the base 2 and the base 10 value of a number are two
 * values), so it is accepted in a binary encoding (8.5.7) and not as 7.5E-1.
 * "-0" is minus zero (8.5.9), which plus zero (no content octets) is not.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <SeqId.h>

static int
accepted(const asn_TYPE_descriptor_t *td, const void *st) {
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	return asn_check_constraints(td, st, errbuf, &errlen) == 0;
}

typedef struct {
	char form;	/* z: plus zero, m: minus zero, d: decimal text, b: base 2 */
	const char *text;	/* the decimal form: the octets after the NR3 octet */
	double num;	/* the base 2 form */
	int ok;
} cand_t;

static void
setid(REAL_t *p, const cand_t *c) {
	memset(p, 0, sizeof(*p));
	switch(c->form) {
	case 'z':
		p->buf = malloc(1);
		assert(p->buf);
		p->buf[0] = 0;
		p->size = 0;
		break;
	case 'm':
		p->buf = malloc(2);
		assert(p->buf);
		p->buf[0] = 0x43;
		p->buf[1] = 0;
		p->size = 1;
		break;
	case 'd':
		p->size = strlen(c->text) + 1;
		p->buf = malloc(p->size + 1);
		assert(p->buf);
		p->buf[0] = 0x03;	/* NR3 */
		memcpy(p->buf + 1, c->text, p->size - 1);
		p->buf[p->size] = 0;
		break;
	default:
		assert(asn_double2REAL(p, c->num) == 0);
	}
}

int
main(void) {
	static const cand_t cand[] = {
		{ 'd', "1.5E+0", 0, 1 },	/* 1.5E0 */
		{ 'd', "15.0E-1", 0, 1 },	/* the spelling does not matter */
		{ 'm', 0, 0, 1 },		/* -0 */
		{ 'z', 0, 0, 0 },		/* plus zero */
		{ 'd', "2.5E+0", 0, 1 },	/* { mantissa 25, base 10, exponent -1 } */
		{ 'd', "3.0E+2", 0, 1 },	/* 3e2 */
		{ 'd', "2.0E+3", 0, 1 },	/* 2.e3 */
		{ 'd', "-1.5E+0", 0, 1 },	/* -15e-1 */
		{ 'b', 0, 0.75, 1 },		/* { mantissa 3, base 2, exponent -2 } */
		{ 'd', "7.5E-1", 0, 0 },	/* the base 10 value 0.75 */
		{ 'b', 0, 1.5, 0 },		/* base 2: another value than 1.5E0 */
		{ 'b', 0, 2.5, 0 }, { 'b', 0, 300.0, 0 }, { 'b', 0, -1.5, 0 },
		{ 'd', "1.0E+0", 0, 0 }, { 'd', "1.5000000000000002E+0", 0, 0 }
	};
	size_t i;

	for(i = 0; i < sizeof(cand) / sizeof(cand[0]); i++) {
		SeqId_t v;
		memset(&v, 0, sizeof(v));
		setid(&v.id, &cand[i]);
		if(accepted(&asn_DEF_SeqId, &v) != cand[i].ok) {
			fprintf(stderr, "id %d (%c) is %saccepted\n", (int)i,
				cand[i].form, cand[i].ok ? "not " : "");
			abort();
		}
		free(v.id.buf);
	}

	printf("OK\n");
	return 0;
}
