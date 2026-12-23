#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <Pdv.h>
#include <Str.h>
#include <Tagged.h>
#include <Retagged.h>
#include <Restricted.h>
#include <S.h>
#include <O.h>

/*
 * EMBEDDED PDV and CHARACTER STRING (KNOWN-ISSUES row 558), the general case.
 * The bytes are worked out from the associated types of X.680 36.5 and 44.5:
 * X.690 8.17.1, 8.24.1 (the data-value keeps the tag [2]), X.691 28.3, 31.3
 * and X.696 25.3, 28.3 (no presence bitmap for data-value-descriptor),
 * X.697 36, 39.  DER, APER, OER and JER agree with asn1tools on the sequence
 * type written by hand.
 */

enum codec { DER, UPER, APER, OER, XER, JER, NCODECS };
static const enum asn_transfer_syntax syntax[NCODECS] = {
	ATS_DER, ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
	ATS_CANONICAL_OER, ATS_CANONICAL_XER, ATS_JER_MINIFIED
};
static const char *const name[NCODECS] = {
	"DER", "UPER", "APER", "OER", "XER", "JER"
};

static ssize_t
encode(enum codec c, asn_TYPE_descriptor_t *td, const void *st, uint8_t **out) {
	asn_encode_to_new_buffer_result_t r
		= asn_encode_to_new_buffer(NULL, syntax[c], td, st);
	*out = r.buffer;
	if(r.result.encoded < 0) {
		free(r.buffer);
		*out = NULL;
	}
	return r.result.encoded;
}

static void *
decode(enum codec c, asn_TYPE_descriptor_t *td, const void *buf, size_t size) {
	void *st = NULL;
	asn_dec_rval_t rv = asn_decode(NULL, syntax[c], td, &st, buf, size);
	if(rv.code != RC_OK) {
		ASN_STRUCT_FREE(*td, st);
		return NULL;
	}
	return st;
}

/* Every codec: encode, decode, compare, encode again */
static void
round_trip(asn_TYPE_descriptor_t *td, const void *st) {
	enum codec c;
	char err[256];
	size_t errlen = sizeof(err);

	if(asn_check_constraints(td, st, err, &errlen)) {
		fprintf(stderr, "%s: %s\n", td->name, err);
		assert(!"constraint");
	}
	for(c = DER; c < NCODECS; c++) {
		uint8_t *buf, *again;
		void *got;
		ssize_t n = encode(c, td, st, &buf), m;

		if(n < 0) {
			fprintf(stderr, "%s: %s encode failed\n", td->name, name[c]);
			assert(n >= 0);
		}
		got = decode(c, td, buf, (size_t)n);
		if(!got) {
			fprintf(stderr, "%s: %s decode failed\n", td->name, name[c]);
			assert(got);
		}
		assert(td->op->compare_struct(td, st, got) == 0);
		m = encode(c, td, got, &again);
		assert(m == n && !memcmp(buf, again, (size_t)n));
		ASN_STRUCT_FREE(*td, got);
		free(buf);
		free(again);
	}
}

static void
set_oid(OBJECT_IDENTIFIER_t *oid, asn_oid_arc_t a, asn_oid_arc_t b,
	asn_oid_arc_t c) {
	asn_oid_arc_t arcs[3];
	arcs[0] = a;
	arcs[1] = b;
	arcs[2] = c;
	assert(OBJECT_IDENTIFIER_set_arcs(oid, arcs, 3) == 0);
}

/* EMBEDDED_PDV_t and CHARACTER_STRING_t differ in their names only */
#define	FILL(pdv, member, alt, data, size) do {				\
	switch(alt) {							\
	case 1:								\
		set_oid(&(pdv)->identification.choice.syntaxes.abstract, 1, 2, 3); \
		set_oid(&(pdv)->identification.choice.syntaxes.transfer, 2, 1, 1); \
		break;							\
	case 2:								\
		set_oid(&(pdv)->identification.choice.syntax, 1, 2, 3);	\
		break;							\
	case 3:								\
		assert(asn_long2INTEGER(&(pdv)->identification.choice	\
				.presentation_context_id, 5) == 0);	\
		break;							\
	case 4:								\
		assert(asn_long2INTEGER(&(pdv)->identification.choice	\
				.context_negotiation			\
				.presentation_context_id, 5) == 0);	\
		set_oid(&(pdv)->identification.choice.context_negotiation \
				.transfer_syntax, 2, 1, 1);		\
		break;							\
	case 5:								\
		set_oid(&(pdv)->identification.choice.transfer_syntax, 2, 1, 1); \
		break;							\
	}								\
	(pdv)->identification.present = alt;				\
	assert(OCTET_STRING_fromBuf(&(pdv)->member, data, size) == 0);	\
} while(0)

static Pdv_t *
make_pdv(int alt, const char *data, int size) {
	Pdv_t *p = calloc(1, sizeof(*p));
	assert(p);
	FILL(p, data_value, alt, data, size);
	return p;
}

static Str_t *
make_str(int alt, const char *data, int size) {
	Str_t *s = calloc(1, sizeof(*s));
	assert(s);
	FILL(s, string_value, alt, data, size);
	return s;
}

static size_t
unhex(const char *h, uint8_t *out) {
	size_t n;
	for(n = 0; h[2 * n]; n++) {
		unsigned v;
		assert(sscanf(h + 2 * n, "%2x", &v) == 1);
		out[n] = (uint8_t)v;
	}
	return n;
}

struct vector {
	const char *der, *uper, *aper, *oer;
	const char *xer, *jer;	/* The identification */
};

/* One per alternative; the data-value is "ab" */
static const struct vector vectors[6] = {
	{ "10a00aa00880022a03810251018202 6162",
	  "004540604a20 204c2c40", "00022a03025101026162", "80022a03025101026162",
	  "<syntaxes><abstract>1.2.3</abstract><transfer>2.1.1</transfer></syntaxes>",
	  "{\"syntaxes\":{\"abstract\":\"1.2.3\",\"transfer\":\"2.1.1\"}}" },
	{ "0aa00481022a0382026162",
	  "204540604c2c40", "20022a03026162", "81022a03026162",
	  "<syntax>1.2.3</syntax>", "{\"syntax\":\"1.2.3\"}" },
	{ "09a00382010582026162",
	  "4020a04c2c40", "400105026162", "820105026162",
	  "<presentation-context-id>5</presentation-context-id>",
	  "{\"presentation-context-id\":5}" },
	{ "0fa009a30780010581025101 82026162",
	  "6020a04a20204c2c40", "600105025101026162", "830105025101026162",
	  "<context-negotiation><presentation-context-id>5</presentation-context-id><transfer-syntax>2.1.1</transfer-syntax></context-negotiation>",
	  "{\"context-negotiation\":{\"presentation-context-id\":5,\"transfer-syntax\":\"2.1.1\"}}" },
	{ "0aa0048402510182026162",
	  "804a20204c2c40", "80025101026162", "84025101026162",
	  "<transfer-syntax>2.1.1</transfer-syntax>",
	  "{\"transfer-syntax\":\"2.1.1\"}" },
	{ "08a002850082026162",
	  "a04c2c40", "a0026162", "85026162",
	  "<fixed></fixed>", "{\"fixed\":null}" },
};

static void
check_bytes(asn_TYPE_descriptor_t *td, const void *st, enum codec c,
	    const uint8_t *want, size_t len) {
	uint8_t *buf;
	ssize_t n = encode(c, td, st, &buf);
	void *got;

	if(n != (ssize_t)len || memcmp(buf, want, len)) {
		ssize_t i;
		fprintf(stderr, "%s %s:", td->name, name[c]);
		for(i = 0; i < n; i++) fprintf(stderr, " %02x", buf[i]);
		fprintf(stderr, "\n");
		assert(!"bytes");
	}
	got = decode(c, td, want, len);
	assert(got);
	assert(td->op->compare_struct(td, st, got) == 0);
	ASN_STRUCT_FREE(*td, got);
	free(buf);
}

static void
check_vector(asn_TYPE_descriptor_t *td, const void *st, int alt,
	     const char *root, const char *member, const char *tag) {
	const struct vector *v = &vectors[alt - 1];
	uint8_t want[512];
	char hex[256], text[512];
	const char *from;
	char *to;
	size_t n;

	/* The spaces only separate the parts */
	for(from = v->der, to = hex; *from; from++)
		if(*from != ' ') *to++ = *from;
	*to = 0;
	n = unhex(tag, want);
	n += unhex(hex, want + n);
	check_bytes(td, st, DER, want, n);
	for(from = v->uper, to = hex; *from; from++)
		if(*from != ' ') *to++ = *from;
	*to = 0;
	check_bytes(td, st, UPER, want, unhex(hex, want));
	check_bytes(td, st, APER, want, unhex(v->aper, want));
	check_bytes(td, st, OER, want, unhex(v->oer, want));
	n = (size_t)snprintf(text, sizeof(text),
		"<%s><identification>%s</identification><%s>6162</%s></%s>",
		root, v->xer, member, member, root);
	check_bytes(td, st, XER, (const uint8_t *)text, n);
	n = (size_t)snprintf(text, sizeof(text),
		"{\"identification\":%s,\"%s\":\"6162\"}", v->jer, member);
	check_bytes(td, st, JER, (const uint8_t *)text, n);
}

/* BER tag [UNIVERSAL 11] and [UNIVERSAL 29], constructed */
static void
alternatives(void) {
	static const int sizes[] = { 0, 1, 127, 128, 16383, 16384, 16385,
				     65535, 65536, 140000 };
	static char data[140000];
	size_t i;
	int alt;

	for(i = 0; i < sizeof(data); i++) data[i] = (char)(i * 7);
	for(alt = 1; alt <= 6; alt++) {
		Pdv_t *p = make_pdv(alt, "ab", 2);
		Str_t *s = make_str(alt, "ab", 2);

		check_vector(&asn_DEF_Pdv, p, alt, "Pdv", "data-value", "2b");
		check_vector(&asn_DEF_Str, s, alt, "Str", "string-value", "3d");
		round_trip(&asn_DEF_Pdv, p);
		round_trip(&asn_DEF_Str, s);
		ASN_STRUCT_FREE(asn_DEF_Pdv, p);
		ASN_STRUCT_FREE(asn_DEF_Str, s);
	}
	for(i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
		Pdv_t *p = make_pdv(2, data, sizes[i]);
		Str_t *s = make_str(6, data, sizes[i]);
		round_trip(&asn_DEF_Pdv, p);
		round_trip(&asn_DEF_Str, s);
		ASN_STRUCT_FREE(asn_DEF_Pdv, p);
		ASN_STRUCT_FREE(asn_DEF_Str, s);
	}
}

static void
tagged(void) {
	uint8_t want[64];
	Pdv_t *p = make_pdv(2, "ab", 2);
	Str_t *s = make_str(2, "ab", 2);

	/* [APPLICATION 3] EXPLICIT around, [APPLICATION 4] instead */
	check_bytes(&asn_DEF_Tagged, p, DER, want,
		    unhex("630c2b0aa00481022a0382026162", want));
	check_bytes(&asn_DEF_Retagged, s, DER, want,
		    unhex("640aa00481022a0382026162", want));
	round_trip(&asn_DEF_Tagged, p);
	round_trip(&asn_DEF_Retagged, s);
	/* The inner constraint changes no byte */
	check_bytes(&asn_DEF_Restricted, p, APER, want,
		    unhex("20022a03026162", want));
	round_trip(&asn_DEF_Restricted, p);
	ASN_STRUCT_FREE(asn_DEF_Pdv, p);
	ASN_STRUCT_FREE(asn_DEF_Str, s);
}

/* The open type, and the members of S */
static void
positions(void) {
	O_t *o = calloc(1, sizeof(*o));
	S_t *s = calloc(1, sizeof(*s));
	Pdv_t *p;
	Str_t *c;

	assert(o && s);
	o->id = 1;
	o->value.present = 1;	/* EMBEDDED PDV */
	FILL(&o->value.choice.EMBEDDED_PDV, data_value, 4, "xy", 2);
	round_trip(&asn_DEF_O, o);
	ASN_STRUCT_RESET(asn_DEF_O, o);
	o->id = 2;
	o->value.present = 2;	/* CHARACTER STRING */
	FILL(&o->value.choice.CHARACTER_STRING, string_value, 1, "xy", 2);
	round_trip(&asn_DEF_O, o);

	FILL(&s->identification, data_value, 6, "", 0);
	s->syntaxes = make_str(1, "ab", 2);
	s->fixed = make_pdv(2, "ab", 2);
	s->data_value = make_str(3, "ab", 2);
	s->a = 5;
	s->b = 1;
	p = make_pdv(4, "ab", 2);
	assert(ASN_SEQUENCE_ADD(&s->list, p) == 0);
	c = make_str(5, "ab", 2);
	assert(ASN_SET_ADD(&s->set, c) == 0);
	s->choice.present = 2;	/* c */
	FILL(&s->choice.choice.c, string_value, 2, "ab", 2);
	s->x = make_pdv(3, "ab", 2);
	round_trip(&asn_DEF_S, s);

	ASN_STRUCT_FREE(asn_DEF_O, o);
	ASN_STRUCT_FREE(asn_DEF_S, s);
}

/* Random values are valid values; print; the empty input */
static void
others(void) {
	asn_TYPE_descriptor_t *types[] = { &asn_DEF_Pdv, &asn_DEF_Str,
		&asn_DEF_Tagged, &asn_DEF_Retagged, &asn_DEF_S };
	FILE *f = tmpfile();
	size_t t;
	int i;

	assert(f);
	for(t = 0; t < sizeof(types) / sizeof(types[0]); t++) {
		int filled = 0;
		for(i = 0; i < 100; i++) {
			void *st = NULL;
			if(asn_random_fill(types[t], &st, 200) != 0)
				continue;
			filled++;
			round_trip(types[t], st);
			assert(asn_fprint(f, types[t], st) == 0);
			ASN_STRUCT_FREE(*types[t], st);
		}
		assert(filled > 50);
		for(i = DER; i < NCODECS; i++)
			assert(!decode((enum codec)i, types[t], "", 0));
	}
	fclose(f);
}

int
main(void) {
	alternatives();
	tagged();
	positions();
	others();
	return 0;
}
