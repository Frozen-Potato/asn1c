/*
 * A constrained BOOLEAN is read as BOOLEAN_t (see
 * 202-boolean-constraint-OK.asn1). Each value is heap-allocated with exactly
 * sizeof(BOOLEAN_t) bytes so that an over-wide read is reported by the
 * address sanitizer. TRUE passes the (TRUE) constraint, FALSE fails it, and
 * any non-zero value counts as TRUE.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <B.h>
#include <C.h>
#include <S.h>

static int
check_bool(const asn_TYPE_descriptor_t *td, BOOLEAN_t v) {
	BOOLEAN_t *p = (BOOLEAN_t *)malloc(sizeof(BOOLEAN_t));
	int ret;
	assert(p);
	*p = v;
	ret = asn_check_constraints(td, p, 0, 0);
	free(p);
	return ret;
}

static int
check_seq(BOOLEAN_t b, BOOLEAN_t c) {
	S_t *s = (S_t *)calloc(1, sizeof(S_t));
	int ret;
	assert(s);
	s->b = b;
	s->c = c;
	ret = asn_check_constraints(&asn_DEF_S, s, 0, 0);
	free(s);
	return ret;
}

int
main(void) {
	assert(check_bool(&asn_DEF_B, 1) == 0);
	assert(check_bool(&asn_DEF_B, 2) == 0);
	assert(check_bool(&asn_DEF_B, -1) == 0);
	assert(check_bool(&asn_DEF_B, 0) != 0);

	assert(check_bool(&asn_DEF_C, 1) == 0);
	assert(check_bool(&asn_DEF_C, 2) == 0);
	assert(check_bool(&asn_DEF_C, 0) != 0);

	assert(check_seq(1, 1) == 0);
	assert(check_seq(2, 2) == 0);
	assert(check_seq(0, 1) != 0);
	assert(check_seq(1, 0) != 0);
	assert(check_seq(0, 0) != 0);

	return 0;
}
