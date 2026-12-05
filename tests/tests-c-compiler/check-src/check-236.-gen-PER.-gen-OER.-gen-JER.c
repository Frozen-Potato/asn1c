/*
 * A SET with no components (X.680 27.1, "SetType ::= SET { } | SET {
 * ExtensionAndException OptionalExtensionMarker } | ...") compiles and
 * codes in every codec: BER/DER (X.690 8.11: the contents of a set are the
 * encodings of its components, here none, so "31 00"), BASIC-XER, CXER, JER,
 * UPER/APER, BASIC-OER and CANONICAL-OER (X.696 18.1: as a SEQUENCE; 16.2.2:
 * the extension bit is present exactly when the type has an extension
 * marker), also nested, as the element of SET OF and SEQUENCE OF, as an
 * OPTIONAL member and as a member of a SET. The extensible empty SET skips
 * the extension additions of a value from a newer version in BER, XER, JER,
 * UPER, APER and OER.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Empty.h>
#include <Ext.h>
#include <Outer.h>
#include <Group.h>
#include <Empties.h>
#include <Exts.h>

typedef struct {
	uint8_t buf[512];
	size_t size;
} bytes_t;

static const enum asn_transfer_syntax syntaxes[] = {
	ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER,
	ATS_JER_MINIFIED, ATS_BASIC_OER, ATS_CANONICAL_OER,
	ATS_UNALIGNED_BASIC_PER, ATS_UNALIGNED_CANONICAL_PER,
	ATS_ALIGNED_BASIC_PER, ATS_ALIGNED_CANONICAL_PER
};
#define	NSYNTAXES	(sizeof(syntaxes) / sizeof(syntaxes[0]))

static int
enc(const asn_TYPE_descriptor_t *td, const void *st,
    enum asn_transfer_syntax ats, bytes_t *out) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, ats, td, st, out->buf,
						 sizeof(out->buf));
	/* A value larger than the buffer is reported by its size. */
	if(er.encoded < 0 || (size_t)er.encoded > sizeof(out->buf)) return -1;
	out->size = (size_t)er.encoded;
	return 0;
}

static void
dump(const char *what, const bytes_t *b) {
	size_t i;
	fprintf(stderr, "%s (%u):", what, (unsigned)b->size);
	for(i = 0; i < b->size; i++) fprintf(stderr, " %02x", b->buf[i]);
	fprintf(stderr, "\n");
}

/*
 * Encode, compare with the golden bytes, decode, compare the structures,
 * encode again and compare with the golden bytes once more.
 */
static void
rt(const char *name, const asn_TYPE_descriptor_t *td, const void *st,
   enum asn_transfer_syntax ats, const void *gold, size_t gsize) {
	bytes_t a, b;
	void *back = 0;
	asn_dec_rval_t dr;
	char err[128];
	size_t errlen = sizeof(err);

	if(enc(td, st, ats, &a) || a.size != gsize
	   || memcmp(a.buf, gold, gsize)) {
		fprintf(stderr, "%s syntax %d: wrong encoding\n", name,
			(int)ats);
		dump("got", &a);
		exit(EXIT_FAILURE);
	}
	/* The size estimate agrees. */
	{
		asn_enc_rval_t er = asn_encode_to_buffer(0, ats, td, st, 0, 0);
		assert(er.encoded == (ssize_t)gsize);
	}
	/* Decode from a copy ending right after the value. */
	memcpy(b.buf, a.buf, a.size);
	b.buf[a.size] = 0;
	dr = asn_decode(0, ats, td, &back, b.buf, a.size);
	if(dr.code != RC_OK) {
		fprintf(stderr, "%s syntax %d: decode failed (%d)\n", name,
			(int)ats, (int)dr.code);
		exit(EXIT_FAILURE);
	}
	assert(td->op->compare_struct(td, st, back) == 0);
	assert(asn_check_constraints(td, back, err, &errlen) == 0);
	if(enc(td, back, ats, &b) || b.size != gsize
	   || memcmp(b.buf, gold, gsize)) {
		fprintf(stderr, "%s syntax %d: re-encoding differs\n", name,
			(int)ats);
		exit(EXIT_FAILURE);
	}
	ASN_STRUCT_FREE(*td, back);
}

/* The golden encodings of one value in each of the syntaxes above. */
struct gold {
	const char *ber, *der, *xer, *cxer, *jer, *jerm, *oer, *coer;
	const char *uper, *cuper, *aper, *caper;
};

static size_t
unhex(const char *s, uint8_t *out) {
	size_t n = 0;
	unsigned v;
	int used;
	while(sscanf(s, " %2x%n", &v, &used) == 1) {
		out[n++] = (uint8_t)v;
		s += used;
	}
	return n;
}

/*
 * A golden entry is either "hex bytes" or "|text" for the text syntaxes;
 * an empty string is an empty encoding.
 */
static void
all(const char *name, const asn_TYPE_descriptor_t *td, const void *st,
    const struct gold *g) {
	const char *e[NSYNTAXES];
	size_t i;
	e[0] = g->ber; e[1] = g->der; e[2] = g->xer; e[3] = g->cxer;
	e[4] = g->jer; e[5] = g->jerm; e[6] = g->oer; e[7] = g->coer;
	e[8] = g->uper; e[9] = g->cuper; e[10] = g->aper; e[11] = g->caper;
	for(i = 0; i < NSYNTAXES; i++) {
		uint8_t raw[512];
		const char *s = e[i];
		if(s[0] == '|') {
			size_t len = strlen(s) - 1;
			memcpy(raw, s + 1, len);
			rt(name, td, st, syntaxes[i], raw, len);
		} else {
			size_t n = unhex(s, raw);
			rt(name, td, st, syntaxes[i], raw, n);
		}
	}
}

static void
decode_ok(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
	  const char *what, const void *in, size_t n, const void *expect) {
	void *back = 0;
	asn_dec_rval_t dr = asn_decode(0, ats, td, &back, in, n);
	if(dr.code != RC_OK) {
		fprintf(stderr, "%s refused by %s (%d)\n", what, td->name,
			(int)dr.code);
		exit(EXIT_FAILURE);
	}
	assert(td->op->compare_struct(td, expect, back) == 0);
	ASN_STRUCT_FREE(*td, back);
}

static void
decode_bad(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
	   const char *what, const void *in, size_t n) {
	void *back = 0;
	asn_dec_rval_t dr = asn_decode(0, ats, td, &back, in, n);
	if(dr.code == RC_OK) {
		fprintf(stderr, "%s accepted by %s\n", what, td->name);
		exit(EXIT_FAILURE);
	}
	ASN_STRUCT_FREE(*td, back);
}

#define	OK(td, ats, what, expect, ...)	do {				\
	static const uint8_t in[] = { __VA_ARGS__ };			\
	decode_ok(&asn_DEF_##td, ats, what, in, sizeof(in), expect);	\
} while(0)
#define	BAD(td, ats, what, ...)	do {					\
	static const uint8_t in[] = { __VA_ARGS__ };			\
	decode_bad(&asn_DEF_##td, ats, what, in, sizeof(in));		\
} while(0)

static void
fill_checks(const asn_TYPE_descriptor_t *td) {
	int i;
	for(i = 0; i < 20; i++) {
		void *p = 0;
		bytes_t b;
		char err[128];
		size_t errlen = sizeof(err);
		size_t s;
		if(asn_random_fill(td, &p, 100) < 0) {
			fprintf(stderr, "%s: random fill failed\n", td->name);
			exit(EXIT_FAILURE);
		}
		assert(p);
		assert(asn_check_constraints(td, p, err, &errlen) == 0);
		assert(td->op->compare_struct(td, p, p) == 0);
		for(s = 0; s < NSYNTAXES; s++) {
			void *back = 0;
			asn_dec_rval_t dr;
			if(enc(td, p, syntaxes[s], &b)) {
				/* a random fill may exceed the buffer */
				continue;
			}
			if(b.size == 0) continue;
			dr = asn_decode(0, syntaxes[s], td, &back, b.buf,
					b.size);
			assert(dr.code == RC_OK);
			assert(td->op->compare_struct(td, p, back) == 0);
			ASN_STRUCT_FREE(*td, back);
		}
		ASN_STRUCT_FREE(*td, p);
	}
}

static int
print_cb(const void *b, size_t n, void *key) {
	(void)b;
	*(size_t *)key += n;
	return 0;
}

int
main(void) {
	Empty_t e;
	Ext_t x;
	size_t printed = 0;
	char err[128];
	size_t errlen = sizeof(err);

	memset(&e, 0, sizeof(e));
	memset(&x, 0, sizeof(x));

	/* Constraints and print function accept the empty values. */
	assert(asn_check_constraints(&asn_DEF_Empty, &e, err, &errlen) == 0);
	assert(asn_DEF_Empty.op->print_struct(&asn_DEF_Empty, &e, 0,
					      print_cb, &printed) == 0);
	assert(printed > 0);
	assert(asn_DEF_Empty.op->compare_struct(&asn_DEF_Empty, &e, &e) == 0);
	assert(asn_DEF_Ext.op->compare_struct(&asn_DEF_Ext, &x, &x) == 0);

	/*
	 * Not extensible: no preamble at all (X.696 16.2.2 and 16.2.4 note),
	 * so OER is empty; PER has nothing to put out (X.691 11.1: an empty
	 * encoding is a single zero octet).
	 */
	{
		struct gold g = {
			"31 00", "31 00", "|<Empty>\n</Empty>\n",
			"|<Empty></Empty>", "|{}", "|{}", "", "", "00", "00", "00", "00"
		};
		all("Empty", &asn_DEF_Empty, &e, &g);
	}
	/* Extensible: the extension bit, set to 0, makes one octet. */
	{
		struct gold g = {
			"31 00", "31 00", "|<Ext>\n</Ext>\n",
			"|<Ext></Ext>", "|{}", "|{}", "00", "00", "00", "00", "00", "00"
		};
		all("Ext", &asn_DEF_Ext, &x, &g);
	}

	/* Decoders accept the other encodings the rules permit. */
	OK(Empty, ATS_BER, "indefinite length", &e, 0x31, 0x80, 0, 0);
	OK(Ext, ATS_BER, "indefinite length", &x, 0x31, 0x80, 0, 0);
	OK(Empty, ATS_BER, "long form length", &e, 0x31, 0x81, 0x00);
	OK(Empty, ATS_BASIC_XER, "start and end tag", &e,
	   '<', 'E', 'm', 'p', 't', 'y', '>', '<', '/', 'E', 'm', 'p', 't',
	   'y', '>');
	OK(Empty, ATS_BASIC_XER, "spaces", &e,
	   '<', 'E', 'm', 'p', 't', 'y', '>', ' ', '\n', '<', '/', 'E', 'm',
	   'p', 't', 'y', '>');
	OK(Empty, ATS_JER, "spaces", &e, '{', ' ', '}');
	/* ... and refuse what is not an empty SET. */
	BAD(Empty, ATS_BER, "primitive form", 0x11, 0x00);
	BAD(Empty, ATS_BER, "wrong tag", 0x30, 0x00);
	BAD(Empty, ATS_BER, "a component", 0x31, 0x03, 0x01, 0x01, 0xff);
	BAD(Empty, ATS_BER, "short", 0x31, 0x01);
	BAD(Empty, ATS_BASIC_XER, "a component", '<', 'E', 'm', 'p', 't', 'y',
	    '>', '<', 'a', '/', '>', '<', '/', 'E', 'm', 'p', 't', 'y', '>');
	BAD(Empty, ATS_JER, "a component", '{', '"', 'a', '"', ':', '1', '}');

	/*
	 * The extensible SET skips the extension additions of a newer
	 * version (X.690 8.11 with 8.9.1 of X.680 26.x: the decoder is
	 * required to ignore them).
	 */
	OK(Ext, ATS_BER, "extension additions", &x, 0x31, 0x03, 0x01, 0x01,
	   0xff);
	OK(Ext, ATS_BER, "extension additions, indefinite", &x, 0x31, 0x80,
	   0x01, 0x01, 0xff, 0x04, 0x00, 0, 0);
	BAD(Empty, ATS_BER, "extension additions", 0x31, 0x03, 0x01, 0x01,
	    0xff);
	/* UPER and APER: extension bit 1, length 1, bitmap of 1 bit */
	OK(Ext, ATS_UNALIGNED_BASIC_PER, "UPER extension additions", &x,
	   0x80, 0x80, 0x00, 0x00);
	OK(Ext, ATS_ALIGNED_BASIC_PER, "APER extension additions", &x,
	   0x80, 0x01, 0x80, 0x01, 0x00);
	/* OER: extension bit 1, bitmap, additions as open types */
	OK(Ext, ATS_BASIC_OER, "OER extension additions", &x,
	   0x80, 0x02, 0x07, 0x80, 0x01, 0xff);
	OK(Ext, ATS_JER, "JER extension additions", &x,
	   '{', '"', 'z', '"', ':', '1', '}');
	OK(Ext, ATS_BASIC_XER, "XER extension additions", &x,
	   '<', 'E', 'x', 't', '>', '<', 'z', '/', '>', '<', '/', 'E', 'x',
	   't', '>');

	/* Nested: empty SETs among other members, present and absent. */
	{
		Outer_t o;
		struct Empty oe;
		struct Ext oy;
		struct z oz;

		memset(&o, 0, sizeof(o));
		memset(&oe, 0, sizeof(oe));
		memset(&oy, 0, sizeof(oy));
		memset(&oz, 0, sizeof(oz));
		o.a = 5;
		o.b = 1;
		assert(asn_check_constraints(&asn_DEF_Outer, &o, err, &errlen)
		       == 0);
		{
		static const struct gold g = {
			"30 0a 80 01 05 a1 00 a3 00 86 01 ff", "30 0a 80 01 05 a1 00 a3 00 86 01 ff",
			"|<Outer>\n    <a>5</a>\n    <e>\n    </e>\n    <x>\n    </x>\n    <b><true/></b>\n</Outer>\n",
			"|<Outer><a>5</a><e></e><x></x><b><true/></b></Outer>",
			"|{\n    \"a\": 5,\n    \"e\": {},\n    \"x\": {},\n    \"b\": true\n}",
			"|{\"a\":5,\"e\":{},\"x\":{},\"b\":true}",
			"00 05 00 ff", "00 05 00 ff",
			"00 a8", "00 a8", "00 05 40", "00 05 40"
		};
		all("Outer", &asn_DEF_Outer, &o, &g);
	}
		o.o = &oe;
		o.y = &oy;
		o.z = &oz;
		{
		static const struct gold g = {
			"30 10 80 01 05 a1 00 a2 00 a3 00 a4 00 a5 00 86 01 ff", "30 10 80 01 05 a1 00 a2 00 a3 00 a4 00 a5 00 86 01 ff",
			"|<Outer>\n    <a>5</a>\n    <e>\n    </e>\n    <o>\n    </o>\n    <x>\n    </x>\n    <y>\n    </y>\n    <z>\n    </z>\n    <b><true/></b>\n</Outer>\n",
			"|<Outer><a>5</a><e></e><o></o><x></x><y></y><z></z><b><true/></b></Outer>",
			"|{\n    \"a\": 5,\n    \"e\": {},\n    \"o\": {},\n    \"x\": {},\n    \"y\": {},\n    \"z\": {},\n    \"b\": true\n}",
			"|{\"a\":5,\"e\":{},\"o\":{},\"x\":{},\"y\":{},\"z\":{},\"b\":true}",
			"e0 05 00 00 ff", "e0 05 00 00 ff",
			"e0 a4", "e0 a4", "e0 05 20", "e0 05 20"
		};
		all("Outer", &asn_DEF_Outer, &o, &g);
	}
	}
	{
		Group_t gr;
		struct Ext gx;
		memset(&gr, 0, sizeof(gr));
		memset(&gx, 0, sizeof(gx));
		gr.a = 7;
		gr.b = 1;
		{
		static const struct gold g = {
			"31 08 80 01 07 a1 00 83 01 ff", "31 08 80 01 07 a1 00 83 01 ff",
			"|<Group>\n    <a>7</a>\n    <e>\n    </e>\n    <b><true/></b>\n</Group>\n",
			"|<Group><a>7</a><e></e><b><true/></b></Group>",
			"|{\n    \"a\": 7,\n    \"e\": {},\n    \"b\": true\n}",
			"|{\"a\":7,\"e\":{},\"b\":true}",
			"00 07 ff", "00 07 ff",
			"03 c0", "03 c0", "00 07 80", "00 07 80"
		};
		all("Group", &asn_DEF_Group, &gr, &g);
	}
		gr.x = &gx;
		{
		static const struct gold g = {
			"31 0a 80 01 07 a1 00 a2 00 83 01 ff", "31 0a 80 01 07 a1 00 a2 00 83 01 ff",
			"|<Group>\n    <a>7</a>\n    <e>\n    </e>\n    <x>\n    </x>\n    <b><true/></b>\n</Group>\n",
			"|<Group><a>7</a><e></e><x></x><b><true/></b></Group>",
			"|{\n    \"a\": 7,\n    \"e\": {},\n    \"x\": {},\n    \"b\": true\n}",
			"|{\"a\":7,\"e\":{},\"x\":{},\"b\":true}",
			"80 07 00 ff", "80 07 00 ff",
			"83 a0", "83 a0", "80 07 40", "80 07 40"
		};
		all("Group", &asn_DEF_Group, &gr, &g);
	}
	}
	{
		Empties_t *l = (Empties_t *)calloc(1, sizeof(*l));
		Exts_t *q = (Exts_t *)calloc(1, sizeof(*q));
		int i;
		for(i = 0; i < 3; i++) {
			struct Empty *ee = (struct Empty *)calloc(1, sizeof(*ee));
			struct Ext *xx = (struct Ext *)calloc(1, sizeof(*xx));
			assert(ee && xx);
			assert(ASN_SEQUENCE_ADD(&l->list, ee) == 0);
			assert(ASN_SEQUENCE_ADD(&q->list, xx) == 0);
		}
		{
		static const struct gold g = {
			"31 06 31 00 31 00 31 00", "31 06 31 00 31 00 31 00",
			"|<Empties>\n    <Empty>\n    </Empty>\n    <Empty>\n    </Empty>\n    <Empty>\n    </Empty>\n</Empties>\n",
			"|<Empties><Empty></Empty><Empty></Empty><Empty></Empty></Empties>",
			"|[\n    {},\n    {},\n    {}\n]",
			"|[{},{},{}]",
			"01 03", "01 03",
			"03", "03", "03", "03"
		};
		all("Empties", &asn_DEF_Empties, l, &g);
	}
		{
		static const struct gold g = {
			"30 06 31 00 31 00 31 00", "30 06 31 00 31 00 31 00",
			"|<Exts>\n    <Ext>\n    </Ext>\n    <Ext>\n    </Ext>\n    <Ext>\n    </Ext>\n</Exts>\n",
			"|<Exts><Ext></Ext><Ext></Ext><Ext></Ext></Exts>",
			"|[\n    {},\n    {},\n    {}\n]",
			"|[{},{},{}]",
			"01 03 00 00 00", "01 03 00 00 00",
			"03 00", "03 00", "03 00", "03 00"
		};
		all("Exts", &asn_DEF_Exts, q, &g);
	}
		ASN_STRUCT_FREE(asn_DEF_Empties, l);
		ASN_STRUCT_FREE(asn_DEF_Exts, q);
	}
	fill_checks(&asn_DEF_Empty);
	fill_checks(&asn_DEF_Ext);
	fill_checks(&asn_DEF_Outer);
	fill_checks(&asn_DEF_Group);
	fill_checks(&asn_DEF_Empties);
	fill_checks(&asn_DEF_Exts);
	return 0;
}
