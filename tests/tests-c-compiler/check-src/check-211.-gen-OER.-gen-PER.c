/*
 * The constraint check of a SET looks at every member, not only at the
 * first present one (see 211-set-constraint-all-OK.asn1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <S.h>

static int
check(asn_int_t a, const char *b, asn_int_t c, const asn_int_t *d, int drop_b) {
	S_t *s = (S_t *)calloc(1, sizeof(*s));
	int ret;
	assert(s);
	s->a = a;
	if(!drop_b) {
		assert(OCTET_STRING_fromString(&s->b, b) == 0);
	}
	s->c = c;
	if(d) {
		s->d = (asn_int_t *)calloc(1, sizeof(asn_int_t));
		assert(s->d);
		*s->d = *d;
	}
	ret = asn_check_constraints(&asn_DEF_S, s, 0, 0);
	ASN_STRUCT_FREE(asn_DEF_S, s);
	return ret;
}

int
main(void) {
	asn_int_t d_ok = 5, d_bad = 6;

	assert(check(3, "ab", 150, 0, 0) == 0);
	assert(check(3, "ab", 150, &d_ok, 0) == 0);
	/* Violation in the first, second, third and fourth member */
	assert(check(11, "ab", 150, 0, 0) != 0);
	assert(check(3, "abcd", 150, 0, 0) != 0);
	assert(check(3, "", 150, 0, 0) != 0);
	assert(check(3, "ab", 99, 0, 0) != 0);
	assert(check(3, "ab", 201, 0, 0) != 0);
	assert(check(3, "ab", 150, &d_bad, 0) != 0);
	/* Several violations */
	assert(check(11, "abcd", 99, &d_bad, 0) != 0);
	/* Only the last of the checked members is wrong, first ones fine */
	assert(check(0, "a", 100, &d_bad, 0) != 0);
	assert(check(10, "abc", 200, &d_ok, 0) == 0);
	/* An empty mandatory member (a mandatory member is never a pointer) */
	assert(check(3, 0, 150, 0, 1) != 0);
	printf("OK\n");
	return 0;
}
