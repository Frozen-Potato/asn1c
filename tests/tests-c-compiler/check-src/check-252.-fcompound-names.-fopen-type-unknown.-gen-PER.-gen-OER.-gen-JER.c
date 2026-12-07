/*
 * With -fopen-type-unknown an extensible CHOICE keeps an alternative that
 * a later version of the module added (X.680 6 b) as <T>_PR_unknown, in
 * every transfer syntax. The new version's value c, d or e of Msg2 is
 * encoded in each codec and decoded with the old version (Msg1, in Wrap1):
 *   - the decoder returns RC_OK, consumes exactly the octets of the value
 *     (the members after the CHOICE are read), and keeps the alternative;
 *   - the encoder of the same codec writes identical octets (BER and DER
 *     count as one codec; PER keeps the extension addition number), and a
 *     decoder of the new version reads the original value;
 *   - the encoder of any other codec refuses it;
 *   - the constraint check accepts it, it can be printed, compared, freed.
 * The same for an inline CHOICE, the items of a SEQUENCE OF and an alias of
 * a CHOICE. A CHOICE without an extension marker has no such alternative and
 * refuses what it does not know. Random fill never picks the alternative.
 * See 252-choice-unknown-ext-OK.asn1 and, for no flag, check-253.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <Wrap1.h>
#include <Wrap2.h>
#include <Fixed1.h>
#include <Fixed2.h>
#include <Inl1.h>
#include <Inl2.h>

struct codec {
	const char *name;
	enum asn_transfer_syntax ats;
	int kind;	/* CHOICE_unknown_codec_e of the kept alternative */
	int per;	/* PER: the extension addition number is kept */
};

static const struct codec codecs[] = {
	{"BER", ATS_BER, CHOICE_UNKNOWN_BER, 0},
	{"DER", ATS_DER, CHOICE_UNKNOWN_BER, 0},
	{"XER", ATS_BASIC_XER, CHOICE_UNKNOWN_XER, 0},
	{"CXER", ATS_CANONICAL_XER, CHOICE_UNKNOWN_XER, 0},
	{"OER", ATS_BASIC_OER, CHOICE_UNKNOWN_OER, 0},
	{"COER", ATS_CANONICAL_OER, CHOICE_UNKNOWN_OER, 0},
	{"UPER", ATS_UNALIGNED_BASIC_PER, CHOICE_UNKNOWN_UPER, 1},
	{"APER", ATS_ALIGNED_BASIC_PER, CHOICE_UNKNOWN_APER, 1},
	{"JER", ATS_JER, CHOICE_UNKNOWN_JER, 0},
	{"JERmin", ATS_JER_MINIFIED, CHOICE_UNKNOWN_JER, 0}
};
#define N_CODECS (sizeof(codecs) / sizeof(codecs[0]))

static const char *alt_names[] = {"c", "d", "e"};

static int
buf_cb(const void *b, size_t n, void *key) {
	(void)b;
	(void)n;
	(void)key;
	return 0;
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

/* XER names the outermost element after the type: Wrap2 <-> Wrap1 */
static void
rename_root(uint8_t *buf, size_t len, const char *from, const char *to) {
	size_t i, n = strlen(from);
	for(i = 0; i + n <= len; i++)
		if(memcmp(buf + i, from, n) == 0) memcpy(buf + i, to, n);
}

static asn_enc_rval_t
enc(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
    const void *st, uint8_t *buf, size_t size) {
	return asn_encode_to_buffer(0, ats, td, st, buf, size);
}

static void
check_alt(int alt) {
	size_t i, j;

	for(i = 0; i < N_CODECS; i++) {
		const struct codec *c = &codecs[i];
		Wrap2_t *w2 = make_wrap2(alt);
		uint8_t orig[512], again[512], other[512];
		asn_enc_rval_t er;
		asn_dec_rval_t dr;
		Wrap1_t *w1 = 0;
		Wrap2_t *back = 0;
		size_t olen;

		er = enc(&asn_DEF_Wrap2, c->ats, w2, orig, sizeof(orig));
		if(er.encoded <= 0 || (size_t)er.encoded > sizeof(orig)) {
			fprintf(stderr, "%s alt %s: cannot encode (%ld)\n", c->name,
				alt_names[alt], (long)er.encoded);
			exit(EXIT_FAILURE);
		}
		olen = (size_t)er.encoded;
		if(c->kind == CHOICE_UNKNOWN_XER) rename_root(orig, olen, "Wrap2", "Wrap1");

		/* The old version decodes it: OK, and nothing after it is lost */
		dr = asn_decode(0, c->ats, &asn_DEF_Wrap1, (void **)&w1, orig, olen);
		if(dr.code != RC_OK) {
			fprintf(stderr, "%s alt %s: v1 decode failed (%d)\n", c->name,
				alt_names[alt], (int)dr.code);
			exit(EXIT_FAILURE);
		}
		/* PER counts bits, the others octets; none leaves octets behind */
		/* (XER leaves the newline after the last element) */
		if(!c->per && dr.consumed != olen
		   && !(c->kind == CHOICE_UNKNOWN_XER && dr.consumed + 1 == olen)) {
			fprintf(stderr, "%s alt %s: consumed %lu of %lu\n", c->name,
				alt_names[alt], (unsigned long)dr.consumed,
				(unsigned long)olen);
			exit(EXIT_FAILURE);
		}
		assert(w1->x == 5);
		assert(w1->y != 0);
		assert(w1->m.present == Msg1_PR_unknown);
		assert(w1->m.choice.unknown.codec == c->kind);
		assert(w1->m.choice.unknown.raw.size > 0);
		if(c->per)
			assert(w1->m.choice.unknown.index == alt);	/* c=0 d=1 e=2 */
		else
			assert(w1->m.choice.unknown.index == 0);
		assert(asn_check_constraints(&asn_DEF_Wrap1, w1, 0, 0) == 0);

		/* The same codec writes it back, byte for byte */
		er = enc(&asn_DEF_Wrap1, c->ats, w1, again, sizeof(again));
		if(er.encoded != (ssize_t)olen || memcmp(orig, again, olen)) {
			fprintf(stderr, "%s alt %s: re-encoded %ld vs %lu octets\n",
				c->name, alt_names[alt], (long)er.encoded,
				(unsigned long)olen);
			exit(EXIT_FAILURE);
		}

		/* The new version reads the original value from it */
		if(c->kind == CHOICE_UNKNOWN_XER) rename_root(again, olen, "Wrap1", "Wrap2");
		dr = asn_decode(0, c->ats, &asn_DEF_Wrap2, (void **)&back, again,
				olen);
		assert(dr.code == RC_OK);
		assert(asn_DEF_Wrap2.op->compare_struct(&asn_DEF_Wrap2, w2, back)
		       == 0);
		ASN_STRUCT_FREE(asn_DEF_Wrap2, back);

		/* Any other codec refuses it */
		for(j = 0; j < N_CODECS; j++) {
			if(codecs[j].kind == c->kind) continue;
			er = enc(&asn_DEF_Wrap1, codecs[j].ats, w1, other,
				 sizeof(other));
			if(er.encoded != -1) {
				fprintf(stderr, "%s alt %s kept, %s wrote %ld\n", c->name,
					alt_names[alt], codecs[j].name, (long)er.encoded);
				exit(EXIT_FAILURE);
			}
		}

		/* Copy, compare, print */
		{
			Wrap1_t *w1b = 0;
			dr = asn_decode(0, c->ats, &asn_DEF_Wrap1, (void **)&w1b, orig,
					olen);
			assert(dr.code == RC_OK);
			assert(asn_DEF_Wrap1.op->compare_struct(&asn_DEF_Wrap1, w1,
								w1b) == 0);
			w1b->m.choice.unknown.raw.buf[0] ^= 1;
			assert(asn_DEF_Wrap1.op->compare_struct(&asn_DEF_Wrap1, w1,
								w1b) != 0);
			ASN_STRUCT_FREE(asn_DEF_Wrap1, w1b);
		}
		assert(asn_DEF_Wrap1.op->print_struct(&asn_DEF_Wrap1, w1, 1,
						      buf_cb, 0) == 0);

		ASN_STRUCT_FREE(asn_DEF_Wrap1, w1);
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
	size_t i, j;

	for(i = 0; i < N_CODECS; i++) {
		const struct codec *c = &codecs[i];
		Inl2_t *v2 = make_inl2();
		Inl1_t *v1 = 0;
		Inl2_t *back = 0;
		uint8_t orig[512], again[512], other[512];
		asn_enc_rval_t er;
		asn_dec_rval_t dr;
		size_t olen;

		er = enc(&asn_DEF_Inl2, c->ats, v2, orig, sizeof(orig));
		assert(er.encoded > 0 && (size_t)er.encoded <= sizeof(orig));
		olen = (size_t)er.encoded;
		if(c->kind == CHOICE_UNKNOWN_XER) {
			rename_root(orig, olen, "Inl2", "Inl1");
			rename_root(orig, olen, "Msg2", "Msg1");
		}
		dr = asn_decode(0, c->ats, &asn_DEF_Inl1, (void **)&v1, orig, olen);
		if(dr.code != RC_OK) {
			fprintf(stderr, "%s nested: v1 decode failed (%d)\n", c->name,
				(int)dr.code);
			exit(EXIT_FAILURE);
		}
		assert(v1->s.present == Inl1__s_PR_unknown);
		assert(v1->s.choice.unknown.codec == c->kind);
		assert(v1->l.list.count == 3);
		assert(v1->l.list.array[0]->present == Msg1_PR_unknown);
		assert(v1->l.list.array[1]->present == Msg1_PR_a);
		assert(v1->l.list.array[1]->choice.a == 9);
		assert(v1->l.list.array[2]->present == Msg1_PR_unknown);
		assert(v1->al.present == Msg1_PR_unknown);
		assert(asn_check_constraints(&asn_DEF_Inl1, v1, 0, 0) == 0);
		if(c->per) {
			assert(v1->s.choice.unknown.index == 0);	/* z */
			assert(v1->l.list.array[0]->choice.unknown.index == 0);
			assert(v1->l.list.array[2]->choice.unknown.index == 1);
			assert(v1->al.choice.unknown.index == 2);
		}
		er = enc(&asn_DEF_Inl1, c->ats, v1, again, sizeof(again));
		if(er.encoded != (ssize_t)olen || memcmp(orig, again, olen)) {
			fprintf(stderr, "%s nested: re-encoded %ld vs %lu octets\n",
				c->name, (long)er.encoded, (unsigned long)olen);
			exit(EXIT_FAILURE);
		}
		if(c->kind == CHOICE_UNKNOWN_XER) {
			rename_root(again, olen, "Inl1", "Inl2");
			rename_root(again, olen, "Msg1", "Msg2");
		}
		dr = asn_decode(0, c->ats, &asn_DEF_Inl2, (void **)&back, again,
				olen);
		assert(dr.code == RC_OK);
		assert(asn_DEF_Inl2.op->compare_struct(&asn_DEF_Inl2, v2, back) == 0);
		ASN_STRUCT_FREE(asn_DEF_Inl2, back);
		for(j = 0; j < N_CODECS; j++) {
			if(codecs[j].kind == c->kind) continue;
			er = enc(&asn_DEF_Inl1, codecs[j].ats, v1, other, sizeof(other));
			assert(er.encoded == -1);
		}
		ASN_STRUCT_FREE(asn_DEF_Inl1, v1);
		ASN_STRUCT_FREE(asn_DEF_Inl2, v2);
	}
}

/* The alternatives the old version knows are decoded as before */
static void
check_known(void) {
	size_t i;
	for(i = 0; i < N_CODECS; i++) {
		Wrap1_t w1;
		Wrap1_t *back = 0;
		uint8_t buf[512];
		asn_enc_rval_t er;
		asn_dec_rval_t dr;

		memset(&w1, 0, sizeof(w1));
		w1.x = 7;
		w1.y = 0;
		w1.m.present = Msg1_PR_b;
		assert(OCTET_STRING_fromBuf(&w1.m.choice.b, "abc", 3) == 0);
		er = enc(&asn_DEF_Wrap1, codecs[i].ats, &w1, buf, sizeof(buf));
		assert(er.encoded > 0);
		dr = asn_decode(0, codecs[i].ats, &asn_DEF_Wrap1, (void **)&back, buf,
				(size_t)er.encoded);
		assert(dr.code == RC_OK);
		assert(back->m.present == Msg1_PR_b);
		assert(back->m.choice.b.size == 3);
		ASN_STRUCT_FREE(asn_DEF_Wrap1, back);
		ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_Wrap1, &w1);
	}
}

/* An alternative that was never decoded, built by the application */
static void
check_built(void) {
	Wrap1_t w1;
	uint8_t buf[64];
	asn_enc_rval_t er;

	memset(&w1, 0, sizeof(w1));
	w1.m.present = Msg1_PR_unknown;
	/* no codec, no octets: the constraint check refuses it */
	assert(asn_check_constraints(&asn_DEF_Wrap1, &w1, 0, 0) == -1);
	/* BER: an explicit tag is the TLV the application supplies */
	w1.m.choice.unknown.codec = CHOICE_UNKNOWN_BER;
	w1.m.choice.unknown.raw.buf = (uint8_t *)"\x83\x01\x07";
	w1.m.choice.unknown.raw.size = 3;
	assert(asn_check_constraints(&asn_DEF_Wrap1, &w1, 0, 0) == 0);
	er = enc(&asn_DEF_Wrap1, ATS_BER, &w1, buf, sizeof(buf));
	assert(er.encoded > 0);
	er = enc(&asn_DEF_Wrap1, ATS_BASIC_OER, &w1, buf, sizeof(buf));
	assert(er.encoded == -1);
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
		er = enc(&asn_DEF_Fixed2, codecs[i].ats, &f2, buf, sizeof(buf));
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

static void
check_random(void) {
	int i;
	for(i = 0; i < 300; i++) {
		Msg1_t *m = 0;
		if(asn_random_fill(&asn_DEF_Msg1, (void **)&m, 40) == 0) {
			assert(m->present != Msg1_PR_unknown);
			assert(m->present != Msg1_PR_NOTHING);
		}
		ASN_STRUCT_FREE(asn_DEF_Msg1, m);
	}
}

int
main(void) {
	int alt;
	for(alt = 0; alt < 3; alt++)
		check_alt(alt);
	check_nested();
	check_known();
	check_built();
	check_fixed();
	check_random();
	return 0;
}
