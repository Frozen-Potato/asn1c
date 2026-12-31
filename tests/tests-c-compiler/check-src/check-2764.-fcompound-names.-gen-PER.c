/*
 * "Q{CL, CL:o}" (X.683 8.3 c): the class of the object written out, or of the
 * parameterized object, is the actual parameter of CL.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <T1.h>
#include <T2.h>
#include <T3.h>
#include <T4.h>
#include <T5.h>
#include <T6.h>
#include <T7.h>
#include <T8.h>

/* "g INTEGER (0..o.&id)": of -1..40, only 0..id */
static void
only(const asn_TYPE_descriptor_t *td, const void *st, asn_int_t *g, int id) {
	int v;
	for(v = -1; v <= 40; v++) {
		*g = v;
		assert((asn_check_constraints(td, st, NULL, NULL) == 0)
			== (v >= 0 && v <= id));
	}
}

int
main() {
	T1_t t1; T2_t t2; T3_t t3; T4_t t4; T5_t t5; T6_t t6; T7_t t7;
	T8_t t8;

	memset(&t1, 0, sizeof(t1)); memset(&t2, 0, sizeof(t2));
	memset(&t3, 0, sizeof(t3)); memset(&t4, 0, sizeof(t4));
	memset(&t5, 0, sizeof(t5)); memset(&t6, 0, sizeof(t6));
	memset(&t7, 0, sizeof(t7)); memset(&t8, 0, sizeof(t8));

	only(&asn_DEF_T1, &t1, &t1.g, 4);
	only(&asn_DEF_T2, &t2, &t2.g, 5);
	only(&asn_DEF_T3, &t3, &t3.g, 4);
	only(&asn_DEF_T4, &t4, &t4.g, 7);
	only(&asn_DEF_T5, &t5, &t5.g, 8);
	only(&asn_DEF_T6, &t6, &t6.q.g, 14);
	only(&asn_DEF_T7, &t7, &t7.q.g, 15);
	only(&asn_DEF_T8, &t8, &t8.q.g, 17);
	return 0;
}
