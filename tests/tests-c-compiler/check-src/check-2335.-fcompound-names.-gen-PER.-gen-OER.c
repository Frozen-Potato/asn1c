#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <S.h>
#include <Q1.h>
#include <Q2.h>
#include <Q3.h>
#include <Q4.h>
#include <R1.h>

/* The value which the DEFAULT of member "name" sets */
static void *
dflt(const asn_TYPE_descriptor_t *td, const char *name) {
	unsigned i;
	for(i = 0; i < td->elements_count; i++) {
		if(!strcmp(td->elements[i].name, name)) {
			void *v = 0;
			assert(td->elements[i].default_value_set);
			assert(td->elements[i].default_value_set(&v) == 0);
			assert(v);
			assert(td->elements[i].default_value_cmp(v) == 0);
			return v;
		}
	}
	assert(!"member");
	return 0;
}

static long
num(const asn_TYPE_descriptor_t *td, const char *name) {
	asn_int_t *v = dflt(td, name);
	long n = (long)*v;
	free(v);
	return n;
}

int
main(void) {
	BIT_STRING_t *bs;
	uint8_t buf[64];
	asn_enc_rval_t er;

	assert(num(&asn_DEF_S, "a") == 0);
	assert(num(&asn_DEF_S, "b") == 3);
	bs = dflt(&asn_DEF_S, "c");
	assert(bs->size == 1 && bs->bits_unused == 5 && bs->buf[0] == 0x20);
	free(bs->buf);
	free(bs);
	assert(num(&asn_DEF_S, "d") == 1);
	assert(num(&asn_DEF_S, "e") == 7);
	assert(num(&asn_DEF_S, "f") == 7);
	assert(num(&asn_DEF_S, "k") == 3);
	{
		S_t s;
		asn_int_t v = 4;
		char err[128];
		size_t len = sizeof(err);
		memset(&s, 0, sizeof(s));
		s.l = &v;	/* (0..3) */
		assert(asn_check_constraints(&asn_DEF_S, &s, err, &len) != 0);
		v = 3;
		len = sizeof(err);
		assert(asn_check_constraints(&asn_DEF_S, &s, err, &len) == 0);
	}
	assert(num(&asn_DEF_Q1, "e") == 1);
	assert(num(&asn_DEF_Q2, "e") == 1);
	assert(num(&asn_DEF_Q3, "e") == 4);
	assert(num(&asn_DEF_Q4, "e") == 9);
	assert(num(&asn_DEF_R1, "a") == 5);

	{
		/* g, h, i, j: encode the DEFAULT and decode it back */
		S_t *s = 0;
		asn_dec_rval_t rv;
		/* thirteen presence bits, all members absent */
		static const uint8_t absent[] = { 0x00, 0x00 };
		rv = asn_decode(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_S,
				(void **)&s, absent, sizeof(absent));
		assert(rv.code == RC_OK);
		assert(s->g && s->g->e == 1 && s->g->i == 7);
		assert(s->h && s->h->present == 1 && s->h->choice.x == 1);
		assert(s->i && s->i->present == 2 && s->i->choice.y == 7);
		assert(s->j && *s->j == 1);
		er = asn_encode_to_buffer(0, ATS_CANONICAL_OER, &asn_DEF_S, s,
				buf, sizeof(buf));
		assert(er.encoded == 2 && buf[0] == 0 && buf[1] == 0);
		ASN_STRUCT_FREE(asn_DEF_S, s);
	}

	return 0;
}
