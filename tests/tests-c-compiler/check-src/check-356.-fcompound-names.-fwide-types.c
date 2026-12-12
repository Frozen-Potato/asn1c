/*
 * The ids 0.1 and 0.1000000000000000055511151231257827 of two objects (see
 * 356-real-id-digits-OK.asn1) read back as one double but are two base 10
 * values (X.680 21.3, 21.8). With -fwide-types a REAL is REAL_t and the
 * table keeps the digits: the decimal encoding of 0.1 selects the BOOLEAN
 * object and that of the long number the NULL object, each refused with the
 * other's value. Without -fwide-types asn1c refuses the set
 * (check-real-literal.sh).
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
setid(Seq_t *st, const char *nr3) {
	/* ISO 6093 NR3 with a decimal mark (X.690 8.5.8) after the form octet */
	size_t n = strlen(nr3) + 1;
	memset(&st->id, 0, sizeof(st->id));
	st->id.buf = calloc(n + 1, 1);
	assert(st->id.buf);
	st->id.buf[0] = 0x03;
	memcpy(st->id.buf + 1, nr3, n - 1);
	st->id.size = n;
}

int
main(void) {
	Seq_t s;

	memset(&s, 0, sizeof(s));
	s.value.present = Seq__value_PR_BOOLEAN;
	s.value.choice.BOOLEAN = 1;
	setid(&s, "1.E-1");
	assert(accepted(&s));
	free(s.id.buf);

	/* spelled another way, the same value */
	setid(&s, "10.E-2");
	assert(accepted(&s));
	free(s.id.buf);

	setid(&s, "1000000000000000055511151231257827.E-34");
	assert(!accepted(&s));
	s.value.present = Seq__value_PR_NULL;
	assert(accepted(&s));
	free(s.id.buf);

	setid(&s, "1.E-1");
	assert(!accepted(&s));
	free(s.id.buf);

	/* the number between is neither */
	setid(&s, "1000000000000000055511151231257828.E-34");
	assert(!accepted(&s));
	free(s.id.buf);

	printf("OK\n");
	return 0;
}
