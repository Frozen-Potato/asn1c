/*
 * Chains of types which reach the next link by two names, where asn1c drops
 * the parts of a union which it holds already (X.680 50.2): each value of
 * the chain is permitted, no other.
 */
#undef	NDEBUG
#include <assert.h>
#include <stdio.h>

#include <Chain-a.h>
#include <Chain-b.h>
#include <Chain-d.h>
#include <BU1.h>

static int
ok(const asn_TYPE_descriptor_t *td, const void *v) {
	return asn_check_constraints(td, v, NULL, NULL) == 0;
}

int
main(void) {
	asn_int_t n;
	int i;

	for(n = -2; n < 600; n++) {
		Chain_a_t a = n;
		Chain_b_t b = n;
		BU1_t u = n;

		assert(ok(&asn_DEF_Chain_a, &a)
		       == ((n >= 0 && n <= 200) || (n >= 300 && n <= 500)));
		/* "ALL EXCEPT" of the links leaves all numbers */
		assert(ok(&asn_DEF_Chain_b, &b));
		assert(ok(&asn_DEF_BU1, &u) == (n == 1));
	}

	for(i = 0; i < 32; i++) {
		uint8_t one = (uint8_t)i;
		uint8_t two[2] = { 0, 0 };
		Chain_d_t d;

		two[1] = (uint8_t)i;
		memset(&d, 0, sizeof(d));
		d.buf = &one;
		d.size = 1;
		assert(ok(&asn_DEF_Chain_d, &d) == (i == 1 || i == 2));
		d.buf = two;
		d.size = 2;
		assert(ok(&asn_DEF_Chain_d, &d) == (i >= 2 && i <= 11));
	}

	return 0;
}
