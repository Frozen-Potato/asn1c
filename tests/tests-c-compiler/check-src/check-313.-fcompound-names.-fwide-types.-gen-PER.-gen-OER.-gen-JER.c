/*
 * The base 10 value 1.5 and the base 2 value { mantissa 3, base 2, exponent
 * -1 } of the identifiers of two objects (see 313-real-id-bases-OK.asn1) are
 * two values, told apart with -fwide-types where a REAL is REAL_t: the
 * decimal encoding of 1.5 selects the BOOLEAN object, the binary encoding the
 * NULL object, and each is refused with the other object's value. Without
 * -fwide-types asn1c refuses the set (check-real-literal.sh).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Seq.h>

static int
accepted(const Seq_t *st) {
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	return asn_check_constraints(&asn_DEF_Seq, st, errbuf, &errlen) == 0;
}

static void
setid(Seq_t *st, const uint8_t *oct, size_t n) {
	memset(&st->id, 0, sizeof(st->id));
	/* the buffer of an ASN.1 primitive is NUL terminated */
	st->id.buf = calloc(n + 1, 1);
	assert(st->id.buf);
	memcpy(st->id.buf, oct, n);
	st->id.size = n;
}

int
main(void) {
	/* decimal NR3 "1.5E+0" (X.690 8.5.8), and binary 3 x 2^-1 (8.5.7) */
	static const uint8_t dec[] = { 0x03, '1', '.', '5', 'E', '+', '0' };
	static const uint8_t bin[] = { 0x80, 0xff, 0x03 };
	Seq_t s;

	memset(&s, 0, sizeof(s));
	s.value.present = Seq__value_PR_BOOLEAN;
	s.value.choice.BOOLEAN = 1;
	setid(&s, dec, sizeof(dec));
	assert(accepted(&s));
	free(s.id.buf);

	/* the binary form of the same number is the other object */
	setid(&s, bin, sizeof(bin));
	assert(!accepted(&s));
	s.value.present = Seq__value_PR_NULL;
	assert(accepted(&s));

	/* and the decimal form is not that object's */
	free(s.id.buf);
	setid(&s, dec, sizeof(dec));
	assert(!accepted(&s));
	free(s.id.buf);

	printf("OK\n");
	return 0;
}
