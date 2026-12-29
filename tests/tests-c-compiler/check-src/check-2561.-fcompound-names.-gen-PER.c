/*
 * A chain of value sets, types and object sets each naming the next one
 * twice, or by two names, has the values of its last links.
 */
#undef	NDEBUG
#include <assert.h>

#include <A.h>
#include <T1.h>
#include <U1.h>
#include <X1.h>
#include <C.h>
#include <D.h>

int
main() {
	asn_int_t v;

	for(v = 0; v < 11; v++) {
		D_t d = {0};

		d.a = v;
		assert(!asn_check_constraints(&asn_DEF_X1, &v, NULL, NULL)
			== ((v >= 1 && v <= 3) || (v >= 7 && v <= 9)));
		assert(!asn_check_constraints(&asn_DEF_C, &v, NULL, NULL)
			== (v == 1 || v == 2));
		assert(!asn_check_constraints(&asn_DEF_D, &d, NULL, NULL)
			== (v == 1 || v == 2));
		assert(!asn_check_constraints(&asn_DEF_A, &v, NULL, NULL)
			== (v == 1 || v == 2));
		assert(!asn_check_constraints(&asn_DEF_T1, &v, NULL, NULL)
			== (v >= 1 && v <= 5));
		assert(!asn_check_constraints(&asn_DEF_U1, &v, NULL, NULL)
			== (v >= 1 && v <= 6));
	}
	return 0;
}
