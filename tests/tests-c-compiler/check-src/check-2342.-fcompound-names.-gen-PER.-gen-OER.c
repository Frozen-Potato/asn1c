#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <S.h>
#include <T.h>

static int
good(const asn_TYPE_descriptor_t *td, const void *value) {
	char err[128];
	size_t len = sizeof(err);
	return asn_check_constraints(td, value, err, &len) == 0;
}

int
main(void) {
	S_t s;
	T_t t;

	/* the rows of the object sets, as the table constraints check them */
	memset(&s, 0, sizeof(s));
	s.a = 7;
	s.b = En_n;
	s.c = 3;
	s.d = 7;
	s.e.present = S__e_PR_BOOLEAN;
	s.e.choice.BOOLEAN = 1;
	assert(good(&asn_DEF_S, &s));
	s.b = En_m;
	assert(!good(&asn_DEF_S, &s));
	s.b = En_n;
	s.c = 7;
	assert(!good(&asn_DEF_S, &s));
	s.c = 3;
	s.d = 3;
	assert(!good(&asn_DEF_S, &s));

	/* "&en n" of the default syntax */
	memset(&t, 0, sizeof(t));
	t.a = 8;
	t.b = En_n;
	t.c.present = T__c_PR_BOOLEAN;
	t.c.choice.BOOLEAN = 1;
	assert(good(&asn_DEF_T, &t));
	t.b = En_m;
	assert(!good(&asn_DEF_T, &t));

	return 0;
}
