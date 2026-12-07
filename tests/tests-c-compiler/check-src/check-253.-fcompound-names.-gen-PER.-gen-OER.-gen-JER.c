/*
 * Without -fopen-type-unknown the decoder of an extensible CHOICE skips an
 * alternative that a later version of the module added (X.680 6 b), in
 * every transfer syntax: it returns RC_OK, consumes exactly the octets of
 * the value (the members after the CHOICE are read), and the CHOICE has no
 * alternative present (Msg1_PR_NOTHING), which cannot be encoded. The new
 * version's value c, d or e of Msg2 is encoded in each codec and decoded
 * with the old version (Msg1, in Wrap1); likewise an inline CHOICE, the
 * items of a SEQUENCE OF and an alias of a CHOICE. A CHOICE without an
 * extension marker refuses what it does not know.
 * See 253-choice-skip-ext-OK.asn1 and, for the flag, check-252.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Wrap1.h>
#include <Wrap2.h>
#include <Fixed1.h>
#include <Fixed2.h>
#include <Inl1.h>
#include <Inl2.h>

struct codec {
	const char *name;
	enum asn_transfer_syntax ats;
	int per;	/* the decoder counts bits */
};

static const struct codec codecs[] = {
	{"BER", ATS_BER, 0},
	{"DER", ATS_DER, 0},
	{"XER", ATS_BASIC_XER, 0},
	{"CXER", ATS_CANONICAL_XER, 0},
	{"OER", ATS_BASIC_OER, 0},
	{"COER", ATS_CANONICAL_OER, 0},
	{"UPER", ATS_UNALIGNED_BASIC_PER, 1},
	{"APER", ATS_ALIGNED_BASIC_PER, 1},
	{"JER", ATS_JER, 0},
	{"JERmin", ATS_JER_MINIFIED, 0}
};
#define N_CODECS (sizeof(codecs) / sizeof(codecs[0]))

/* XER names the outermost element after the type: Wrap2 <-> Wrap1 */
static void
rename_root(uint8_t *buf, size_t len, const char *from, const char *to) {
	size_t i, n = strlen(from);
	for(i = 0; i + n <= len; i++)
		if(memcmp(buf + i, from, n) == 0) memcpy(buf + i, to, n);
}

static Wrap2_t *
make_wrap2(int alt) {
	Wrap2_t *w = (Wrap2_t *)calloc(1, sizeof(*w));
	assert(w);
	w->x = 5;
	w->y = 1;
	switch(alt) {
	case 0:
		w->m.present = Msg2_PR_c;
		w->m.choice.c = 1;
		break;
	case 1:
		w->m.present = Msg2_PR_d;
		assert(OCTET_STRING_fromBuf(&w->m.choice.d, "\x01\x02\x03", 3) == 0);
		break;
	default:
		w->m.present = Msg2_PR_e;
		w->m.choice.e.p = 42;
		assert(OCTET_STRING_fromBuf(&w->m.choice.e.q, "hi", 2) == 0);
		break;
	}
	return w;
}

static void
check_alt(int alt) {
	size_t i;

	for(i = 0; i < N_CODECS; i++) {
		const struct codec *c = &codecs[i];
		Wrap2_t *w2 = make_wrap2(alt);
		uint8_t orig[512], again[512];
		asn_enc_rval_t er;
		asn_dec_rval_t dr;
		Wrap1_t *w1 = 0;
		size_t olen;

		er = asn_encode_to_buffer(0, c->ats, &asn_DEF_Wrap2, w2, orig,
					  sizeof(orig));
		assert(er.encoded > 0 && (size_t)er.encoded <= sizeof(orig));
		olen = (size_t)er.encoded;
		if(c->ats == ATS_BASIC_XER || c->ats == ATS_CANONICAL_XER)
			rename_root(orig, olen, "Wrap2", "Wrap1");

		dr = asn_decode(0, c->ats, &asn_DEF_Wrap1, (void **)&w1, orig, olen);
		if(dr.code != RC_OK) {
			fprintf(stderr, "%s alt %d: v1 decode failed (%d)\n", c->name,
				alt, (int)dr.code);
			exit(EXIT_FAILURE);
		}
		/* (XER leaves the newline after the last element) */
		if(!c->per && dr.consumed != olen
		   && !((c->ats == ATS_BASIC_XER || c->ats == ATS_CANONICAL_XER)
			&& dr.consumed + 1 == olen)) {
			fprintf(stderr, "%s alt %d: consumed %lu of %lu\n", c->name, alt,
				(unsigned long)dr.consumed, (unsigned long)olen);
			exit(EXIT_FAILURE);
		}
		/* what follows the CHOICE is read */
		assert(w1->x == 5);
		assert(w1->y != 0);
		/* nothing is kept: it passes the check, it cannot be written */
		assert(w1->m.present == Msg1_PR_NOTHING);
		assert(asn_check_constraints(&asn_DEF_Wrap1, w1, 0, 0) == 0);
		er = asn_encode_to_buffer(0, c->ats, &asn_DEF_Wrap1, w1, again,
					  sizeof(again));
		assert(er.encoded == -1);
		ASN_STRUCT_FREE(asn_DEF_Wrap1, w1);

		/* a CHOICE alone: the whole value is the skipped alternative */
		if(c->ats != ATS_BASIC_XER && c->ats != ATS_CANONICAL_XER) {
			Msg2_t *m2 = &w2->m;
			Msg1_t *m1 = 0;
			er = asn_encode_to_buffer(0, c->ats, &asn_DEF_Msg2, m2, orig,
						  sizeof(orig));
			assert(er.encoded > 0);
			dr = asn_decode(0, c->ats, &asn_DEF_Msg1, (void **)&m1, orig,
					(size_t)er.encoded);
			assert(dr.code == RC_OK);
			assert(m1->present == Msg1_PR_NOTHING);
			ASN_STRUCT_FREE(asn_DEF_Msg1, m1);
		}
		ASN_STRUCT_FREE(asn_DEF_Wrap2, w2);
	}
}

/* An inline CHOICE, SEQUENCE OF items and an alias, known and unknown mixed */
static Inl2_t *
make_inl2(void) {
	Inl2_t *v = (Inl2_t *)calloc(1, sizeof(*v));
	struct Msg2 *m;
	assert(v);
	v->s.present = Inl2__s_PR_z;
	assert(OCTET_STRING_fromBuf(&v->s.choice.z, "\xAA\xBB", 2) == 0);
	m = (struct Msg2 *)calloc(1, sizeof(*m));
	assert(m);
	m->present = Msg2_PR_c;
	m->choice.c = 1;
	assert(ASN_SEQUENCE_ADD(&v->l.list, m) == 0);
	m = (struct Msg2 *)calloc(1, sizeof(*m));
	assert(m);
	m->present = Msg2_PR_a;
	m->choice.a = 9;
	assert(ASN_SEQUENCE_ADD(&v->l.list, m) == 0);
	m = (struct Msg2 *)calloc(1, sizeof(*m));
	assert(m);
	m->present = Msg2_PR_d;
	assert(OCTET_STRING_fromBuf(&m->choice.d, "\x05", 1) == 0);
	assert(ASN_SEQUENCE_ADD(&v->l.list, m) == 0);
	v->al.present = Msg2_PR_e;
	v->al.choice.e.p = 7;
	assert(OCTET_STRING_fromBuf(&v->al.choice.e.q, "x", 1) == 0);
	return v;
}

static void
check_nested(void) {
	size_t i;

	for(i = 0; i < N_CODECS; i++) {
		const struct codec *c = &codecs[i];
		int xer = (c->ats == ATS_BASIC_XER || c->ats == ATS_CANONICAL_XER);
		Inl2_t *v2 = make_inl2();
		Inl1_t *v1 = 0;
		uint8_t orig[512], again[512];
		asn_enc_rval_t er;
		asn_dec_rval_t dr;
		size_t olen;

		er = asn_encode_to_buffer(0, c->ats, &asn_DEF_Inl2, v2, orig,
					  sizeof(orig));
		assert(er.encoded > 0 && (size_t)er.encoded <= sizeof(orig));
		olen = (size_t)er.encoded;
		if(xer) {
			rename_root(orig, olen, "Inl2", "Inl1");
			rename_root(orig, olen, "Msg2", "Msg1");
		}
		dr = asn_decode(0, c->ats, &asn_DEF_Inl1, (void **)&v1, orig, olen);
		if(dr.code != RC_OK) {
			fprintf(stderr, "%s nested: v1 decode failed (%d)\n", c->name,
				(int)dr.code);
			exit(EXIT_FAILURE);
		}
		/* every unknown alternative is skipped, the known one is read */
		assert(v1->s.present == Inl1__s_PR_NOTHING);
		assert(v1->l.list.count == 3);
		assert(v1->l.list.array[0]->present == Msg1_PR_NOTHING);
		assert(v1->l.list.array[1]->present == Msg1_PR_a);
		assert(v1->l.list.array[1]->choice.a == 9);
		assert(v1->l.list.array[2]->present == Msg1_PR_NOTHING);
		assert(v1->al.present == Msg1_PR_NOTHING);
		er = asn_encode_to_buffer(0, c->ats, &asn_DEF_Inl1, v1, again,
					  sizeof(again));
		assert(er.encoded == -1);
		ASN_STRUCT_FREE(asn_DEF_Inl1, v1);
		ASN_STRUCT_FREE(asn_DEF_Inl2, v2);
	}
}

/* A CHOICE with no extension marker refuses what it does not have */
static void
check_fixed(void) {
	Fixed2_t f2;
	size_t i;

	memset(&f2, 0, sizeof(f2));
	f2.present = Fixed2_PR_c;
	f2.choice.c = 1;
	for(i = 0; i < N_CODECS; i++) {
		uint8_t buf[64];
		asn_enc_rval_t er;
		asn_dec_rval_t dr;
		Fixed1_t *f1 = 0;

		/* PER cannot say it: the index would be another alternative */
		if(codecs[i].per) continue;
		er = asn_encode_to_buffer(0, codecs[i].ats, &asn_DEF_Fixed2, &f2, buf,
					  sizeof(buf));
		assert(er.encoded > 0);
		dr = asn_decode(0, codecs[i].ats, &asn_DEF_Fixed1, (void **)&f1, buf,
				(size_t)er.encoded);
		if(codecs[i].ats == ATS_BASIC_XER) {
			/* the element name is the only difference: decode again */
			ASN_STRUCT_FREE(asn_DEF_Fixed1, f1);
			f1 = 0;
			rename_root(buf, (size_t)er.encoded, "Fixed2", "Fixed1");
			dr = asn_decode(0, codecs[i].ats, &asn_DEF_Fixed1, (void **)&f1,
					buf, (size_t)er.encoded);
		}
		if(dr.code == RC_OK) {
			fprintf(stderr, "%s: Fixed1 accepted an unknown alternative\n",
				codecs[i].name);
			exit(EXIT_FAILURE);
		}
		ASN_STRUCT_FREE(asn_DEF_Fixed1, f1);
	}
}

int
main(void) {
	int alt;
	for(alt = 0; alt < 3; alt++)
		check_alt(alt);
	check_nested();
	check_fixed();
	return 0;
}
