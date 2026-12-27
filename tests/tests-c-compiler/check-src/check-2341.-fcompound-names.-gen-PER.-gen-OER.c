#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <S.h>
#include <T.h>

static int
good(const S_t *s) {
	char err[128];
	size_t len = sizeof(err);
	return asn_check_constraints(&asn_DEF_S, s, err, &len) == 0;
}

int
main(void) {
	B_t one, three;
	B_t *elements[2];
	S_t s;

	memset(&s, 0, sizeof(s));
	memset(&one, 0, sizeof(one));
	memset(&three, 0, sizeof(three));
	/* I is the identifier 3, a plain INTEGER takes the actual 7 */
	s.a.e = 3;
	s.a.x = 7;
	s.b.c.e = 3;
	s.b.c.x = 7;
	one.e = 1;
	three.e = 3;
	elements[0] = &one;
	elements[1] = &three;
	s.b.l.list.array = elements;
	s.b.l.list.count = 2;
	s.c.e = 3;
	s.c.x = 7;
	s.d.n = 7;
	s.g.v = 3;
	s.i = 7;
	assert(good(&s));
	s.g.v = 5;
	assert(good(&s));
	s.g.v = 7;
	assert(!good(&s));
	s.g.v = 3;
#define	BAD(member, value) do {			\
		long was = (long)(member);		\
		(member) = (value);			\
		assert(!good(&s));			\
		(member) = was;				\
	} while(0)
	BAD(s.a.e, 7);
	BAD(s.a.x, 3);
	BAD(s.b.c.e, 7);
	BAD(s.b.c.x, 3);
	BAD(three.e, 7);
	BAD(s.c.e, 7);
	BAD(s.c.x, 3);
	BAD(s.d.n, 3);
	BAD(s.i, 3);
	assert(good(&s));

	{
		/* every member absent: six presence bits */
		static const uint8_t absent[] = { 0x00 };
		T_t *t = 0;
		asn_dec_rval_t rv;
		uint8_t buf[16];
		asn_enc_rval_t er;

		rv = asn_decode(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_T,
				(void **)&t, absent, sizeof(absent));
		assert(rv.code == RC_OK);
		assert(t->d.v && *t->d.v == 3);
		assert(t->f.e.v && *t->f.e.v == 3);
		assert(t->f.g.v && *t->f.g.v == 7);
		assert(t->h.v && *t->h.v == 3);
		assert(t->j.v && *t->j.v == 7);
		assert(t->k && *t->k == 7);
		er = asn_encode_to_buffer(0, ATS_UNALIGNED_CANONICAL_PER,
				&asn_DEF_T, t, buf, sizeof(buf));
		assert(er.encoded == 1 && buf[0] == 0x00);
		ASN_STRUCT_FREE(asn_DEF_T, t);
	}

	return 0;
}
