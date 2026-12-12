/*
 * A class whose value fields are of the type E, named with capital letters
 * only, with a constraint (see 374-class-capital-type-constraint-OK.asn1)
 * is accepted, and the constraint of the member of type E applies.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Msg.h>

int
main(void) {
	Msg_t m;
	char err[128];
	size_t el = sizeof(err);

	memset(&m, 0, sizeof(m));
	m.id = 1;
	m.val.present = Msg__val_PR_INTEGER;
	m.val.choice.INTEGER = 5;
	m.e = E_b;
	assert(asn_check_constraints(&asn_DEF_Msg, &m, err, &el) == 0);
	m.e = E_c;
	assert(asn_check_constraints(&asn_DEF_Msg, &m, err, &el) == 0);
	m.e = E_a;	/* outside (b | c) */
	assert(asn_check_constraints(&asn_DEF_Msg, &m, err, &el) != 0);
	return 0;
}
