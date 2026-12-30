/*
 * EXCEPT and unions in a SIZE constraint (X.680 50.2, 51.5): a value of a
 * size which is not permitted is refused, and random filling makes values of
 * the other sizes.
 */
#undef	NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <O.h>
#include <S.h>
#include <U.h>
#include <M.h>
#include <B.h>
#include <L.h>
#include <T.h>
#include <P.h>
#include <X.h>
#include <C.h>
#include <G.h>
#include <H.h>
#include <I.h>
#include <J.h>
#include <K.h>

static int
string_ok(const asn_TYPE_descriptor_t *td, int size, int unit) {
	uint8_t buf[64];
	OCTET_STRING_t st;
	int i;

	memset(&st, 0, sizeof(st));
	for(i = 0; i < size * unit; i++) buf[i] = (i % unit == unit - 1) ? 'a' : 0;
	st.buf = buf;
	st.size = size * unit;
	return asn_check_constraints(td, &st, NULL, NULL) == 0;
}

static int
bits_ok(const asn_TYPE_descriptor_t *td, int size) {
	uint8_t buf[4] = { 0xff, 0xff, 0xff, 0xff };
	B_t st;	/* J has the same structure */

	memset(&st, 0, sizeof(st));
	st.buf = buf;
	st.size = (size + 7) / 8;
	st.bits_unused = 8 * st.size - size;
	return asn_check_constraints(td, &st, NULL, NULL) == 0;
}

static int
list_ok(const asn_TYPE_descriptor_t *td, int size) {
	L_t list;	/* T and P have the same structure */
	int i, ok;

	memset(&list, 0, sizeof(list));
	for(i = 0; i < size; i++) {
		BOOLEAN_t *b = (BOOLEAN_t *)calloc(1, sizeof(*b));
		assert(b);
		assert(ASN_SEQUENCE_ADD(&list, b) == 0);
	}
	ok = asn_check_constraints(td, &list, NULL, NULL) == 0;
	ASN_STRUCT_RESET(asn_DEF_L, &list);
	return ok;
}

int
main(void) {
	const asn_TYPE_descriptor_t *const all[] = {
		&asn_DEF_O, &asn_DEF_S, &asn_DEF_U, &asn_DEF_M, &asn_DEF_B,
		&asn_DEF_L, &asn_DEF_T, &asn_DEF_P, &asn_DEF_X, &asn_DEF_C,
		&asn_DEF_G, &asn_DEF_H, &asn_DEF_I, &asn_DEF_J, &asn_DEF_K
	};
	size_t t;
	int n, i;

	for(n = 0; n <= 12; n++) {
		int range = n >= 1 && n <= 5 && n != 3;

		assert(string_ok(&asn_DEF_O, n, 1) == range);
		assert(string_ok(&asn_DEF_S, n, 1) == (n != 3));
		assert(string_ok(&asn_DEF_U, n, 1)
		       == ((n >= 1 && n <= 8 && n != 3) || n == 10));
		assert(string_ok(&asn_DEF_M, n, 2)
		       == (n >= 1 && n <= 8 && n != 3 && n != 4));
		assert(bits_ok(&asn_DEF_B, n) == (n >= 1 && n <= 9 && n != 3));
		assert(list_ok(&asn_DEF_L, n) == range);
		assert(list_ok(&asn_DEF_T, n) == (n != 3));
		assert(list_ok(&asn_DEF_P, n) == (n == 2 || n == 4));
		assert(string_ok(&asn_DEF_X, n, 1));
		assert(list_ok(&asn_DEF_G, n) == (n == 1 || n == 5));
		assert(list_ok(&asn_DEF_H, n) == (n == 1 || n == 5));
		assert(string_ok(&asn_DEF_I, n, 1)
		       == (n <= 2 || n == 7 || n >= 9));
		assert(bits_ok(&asn_DEF_J, n) == (n == 0 || n == 8 || n == 9));
		assert(string_ok(&asn_DEF_K, n, 1) == (n == 1));
	}

	for(t = 0; t < sizeof(all) / sizeof(all[0]); t++) {
		for(i = 0; i < 300; i++) {
			void *st = NULL;
			assert(asn_random_fill(all[t], &st, 64) == 0);
			assert(asn_check_constraints(all[t], st, NULL, NULL) == 0);
			ASN_STRUCT_FREE(*all[t], st);
		}
	}

	return 0;
}
