#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include <U.h>

/*
 * X.680 51.3.2: a contained subtype written as a constructed type takes the
 * constraints of that type; no value of the parent type which is in it may
 * be refused.
 */
int
main(int ac, char **av) {
	U_t u;
	char errbuf[128];
	size_t errlen = sizeof(errbuf);

	(void)ac;
	(void)av;
	memset(&u, 0, sizeof(u));
	u.seq.a = 1;
	u.enu = 1;	/* y: the items of the type written are not compared */
	assert(asn_check_constraints(&asn_DEF_U, &u, errbuf, &errlen) != 0);

	{
		asn_int_t *el = calloc(1, sizeof(*el));
		assert(ASN_SEQUENCE_ADD(&u.list.list, el) == 0);
	}
	errlen = sizeof(errbuf);
	assert(asn_check_constraints(&asn_DEF_U, &u, errbuf, &errlen) == 0);

	ASN_STRUCT_RESET(asn_DEF_U, &u);
	return 0;
}
