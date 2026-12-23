#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <Pdv.h>
#include <Str.h>
#include <Alias.h>
#include <S.h>
#include <X.h>
#include <L.h>
#include <C.h>
#include <O.h>
#include <P.h>
#include <R.h>
#include <General.h>
#include <constr_CHOICE.h>

/*
 * EMBEDDED PDV and CHARACTER STRING (KNOWN-ISSUES row 558), the predefined
 * case: PER and OER encode data-value or string-value alone, as an OCTET
 * STRING (X.691 28.2, 31.2, X.696 25.2, 28.2).  The expected bytes are those
 * of asn1tools for the same types with OCTET STRING in their place (UPER,
 * APER, OER), and for the associated sequence written by hand (DER).
 */

struct vector {
	const char *name;
	const asn_TYPE_descriptor_t *td;
	const char *der, *uper, *aper, *oer;
};

static const struct vector vectors[] = {
	{ "Pdv", &asn_DEF_Pdv,
	  "2b08a002850082026162",
	  "026162", "026162", "026162" },
	{ "Str", &asn_DEF_Str,
	  "3d10a00aa00880022a038102510182026364",
	  "026364", "026364", "026364" },
	{ "Alias", &asn_DEF_Alias,
	  "2b06a00285008200",
	  "00", "00", "00" },
	{ "S", &asn_DEF_S,
	  "303aa008a002850082026162a110a00aa00880022a038102510182026364a208a002850082026566a308a002850082026768a408a00285008202696a",
	  "e04c2c404c6c804cacc04ced0020604d2d40",
	  "e0026162026364026566026768010302696a",
	  "e00261620263640265660267680207800302696a" },
	{ "S root only", &asn_DEF_S,
	  "3019a006a00285008200a10fa00aa00880022a0381025101820178",
	  "00002f00", "00000178", "00000178" },
	{ "X", &asn_DEF_X,
	  "3032a0123d10a00aa00880022a038102510182026b6ca110a00aa00880022a038102510182026d6ea20a2b08a002850082026f70",
	  "026b6c026d6e026f70", "026b6c026d6e026f70", "026b6c026d6e026f70" },
	{ "L", &asn_DEF_L,
	  "30242b10a00aa00880022a0381025101820261622b10a00aa00880022a038102510182026364",
	  "02026162026364", "02026162026364", "0102026162026364" },
	{ "C b", &asn_DEF_C,
	  "a108a002850082026162",
	  "40985880", "40026162", "81026162" },
	{ "C c", &asn_DEF_C,
	  "a208a002850082026364",
	  "8003026364", "8003026364", "8203026364" },
	{ "O 1", &asn_DEF_O,
	  "3019800101a10a2b08a002850082026162a208a002850082026364",
	  "8080818130b10131b200",
	  "80010103026162026364", "80010103026162026364" },
	{ "O 2", &asn_DEF_O,
	  "300f800102a10a3d08a002850082026566",
	  "0081018132b300", "00010203026566", "00010203026566" },
	{ "P", &asn_DEF_P,
	  "300ca00a2b08a002850082026162",
	  "026162", "026162", "026162" },
	/* The identification of the module which writes the constraint */
	{ "R", &asn_DEF_R,
	  "2b11a00ba00980022a0981032a090182026162",
	  "026162", "026162", "026162" },
};

#define	NVECTORS	(sizeof(vectors) / sizeof(vectors[0]))

static const enum asn_transfer_syntax wire[] = {
	ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
	ATS_CANONICAL_OER
};
static const enum asn_transfer_syntax all[] = {
	ATS_DER, ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
	ATS_CANONICAL_OER, ATS_CANONICAL_XER, ATS_JER_MINIFIED
};

static size_t
unhex(const char *hex, uint8_t *out) {
	size_t n;
	for(n = 0; hex[2 * n]; n++) {
		unsigned v;
		assert(sscanf(hex + 2 * n, "%2x", &v) == 1);
		out[n] = (uint8_t)v;
	}
	return n;
}

static ssize_t
encode(enum asn_transfer_syntax syn, const asn_TYPE_descriptor_t *td,
	   const void *st, uint8_t **out) {
	asn_encode_to_new_buffer_result_t r
		= asn_encode_to_new_buffer(NULL, syn, td, st);
	*out = r.buffer;
	if(r.result.encoded < 0) {
		free(r.buffer);
		*out = NULL;
	}
	return r.result.encoded;
}

static void *
decode(enum asn_transfer_syntax syn, const asn_TYPE_descriptor_t *td,
	   const void *buf, size_t size) {
	void *st = NULL;
	asn_dec_rval_t rv = asn_decode(NULL, syn, td, &st, buf, size);
	if(rv.code != RC_OK) {
		ASN_STRUCT_FREE(*td, st);
		return NULL;
	}
	return st;
}

static void
expect(enum asn_transfer_syntax syn, const asn_TYPE_descriptor_t *td,
	   const void *st, const uint8_t *want, size_t len) {
	uint8_t *buf;
	ssize_t n = encode(syn, td, st, &buf);

	if(n != (ssize_t)len || memcmp(buf, want, len)) {
		ssize_t i;
		fprintf(stderr, "%s syntax %d:", td->name, (int)syn);
		for(i = 0; i < n; i++) fprintf(stderr, " %02x", buf[i]);
		fprintf(stderr, "\n");
		assert(!"bytes");
	}
	free(buf);
}

static void
check_vector(const struct vector *v) {
	uint8_t der[256], want[256];
	size_t der_len = unhex(v->der, der);
	const char *hex[3];
	void *st;
	unsigned i;

	fprintf(stderr, "%s\n", v->name);
	hex[0] = v->uper;
	hex[1] = v->aper;
	hex[2] = v->oer;
	st = decode(ATS_DER, v->td, der, der_len);
	assert(st);
	assert(asn_check_constraints(v->td, st, 0, 0) == 0);
	expect(ATS_DER, v->td, st, der, der_len);
	for(i = 0; i < 3; i++) {
		size_t len = unhex(hex[i], want);
		void *got;
		size_t cut;

		expect(wire[i], v->td, st, want, len);
		/* Decoding sets identification to the fixed value */
		got = decode(wire[i], v->td, want, len);
		assert(got);
		assert(v->td->op->compare_struct(v->td, st, got) == 0);
		expect(ATS_DER, v->td, got, der, der_len);
		ASN_STRUCT_FREE(*v->td, got);
		for(cut = 0; cut + 1 < len; cut++) {
			got = decode(wire[i], v->td, want, cut);
			ASN_STRUCT_FREE(*v->td, got);
		}
	}
	/* The text codecs encode identification */
	for(i = 4; i < 6; i++) {
		uint8_t *buf;
		ssize_t n = encode(all[i], v->td, st, &buf);
		void *got;

		assert(n > 0);
		assert(strstr((const char *)buf, "identification"));
		got = decode(all[i], v->td, buf, (size_t)n);
		assert(got);
		assert(v->td->op->compare_struct(v->td, st, got) == 0);
		ASN_STRUCT_FREE(*v->td, got);
		free(buf);
	}
	ASN_STRUCT_FREE(*v->td, st);
}

/* PER and OER refuse the value: another identification would be lost */
static void
refused(const asn_TYPE_descriptor_t *td, const void *st) {
	unsigned i;
	char err[256];
	size_t errlen = sizeof(err);

	for(i = 0; i < 3; i++) {
		uint8_t *buf;
		assert(encode(wire[i], td, st, &buf) < 0);
	}
	assert(asn_check_constraints(td, st, err, &errlen) != 0);
}

static void
check_refused(void) {
	Pdv_t *p;
	Str_t *s;
	S_t *seq;
	L_t *l;
	uint8_t buf[256];
	uint8_t *out;
	size_t n;

	/* Not set */
	p = calloc(1, sizeof(*p));
	assert(p);
	refused(&asn_DEF_Pdv, p);
	/* Another alternative; BER still sends it */
	assert(CHOICE_variant_set_presence(asn_DEF_Pdv.elements[0].type,
		&p->identification,
		EMBEDDED_PDV__identification_PR_syntax) == 0);
	p->identification.choice.syntax.buf = malloc(2);
	assert(p->identification.choice.syntax.buf);
	memcpy(p->identification.choice.syntax.buf, "\x2a\x03", 2);
	p->identification.choice.syntax.size = 2;
	refused(&asn_DEF_Pdv, p);
	assert(encode(ATS_DER, &asn_DEF_Pdv, p, &out) > 0);
	free(out);
	ASN_STRUCT_FREE(asn_DEF_Pdv, p);

	/* syntaxes with another transfer */
	n = unhex(vectors[1].der, buf);
	s = decode(ATS_DER, &asn_DEF_Str, buf, n);
	assert(s);
	assert(s->identification.choice.syntaxes.transfer.size == 2);
	s->identification.choice.syntaxes.transfer.buf[1] ^= 1;
	refused(&asn_DEF_Str, s);
	ASN_STRUCT_FREE(asn_DEF_Str, s);

	/* A component, and an element of a list */
	n = unhex(vectors[3].der, buf);
	seq = decode(ATS_DER, &asn_DEF_S, buf, n);
	assert(seq);
	seq->b.identification.choice.syntaxes.abstract.buf[0] ^= 1;
	refused(&asn_DEF_S, seq);
	ASN_STRUCT_FREE(asn_DEF_S, seq);
	n = unhex(vectors[6].der, buf);
	l = decode(ATS_DER, &asn_DEF_L, buf, n);
	assert(l && l->list.count == 2);
	l->list.array[1]->identification.choice.syntaxes.abstract.buf[0] ^= 1;
	refused(&asn_DEF_L, l);
	ASN_STRUCT_FREE(asn_DEF_L, l);
}

/* Random values have the fixed identification; long values are fragmented */
static void
check_random(void) {
	static const size_t sizes[] = { 0, 1, 127, 128, 16383, 16384, 65537 };
	unsigned t, i, c;

	for(t = 0; t < NVECTORS; t++) {
		const asn_TYPE_descriptor_t *td = vectors[t].td;
		for(i = 0; i < 40; i++) {
			void *st = NULL;
			if(asn_random_fill(td, &st, 200)) {
				ASN_STRUCT_FREE(*td, st);
				continue;
			}
			assert(asn_check_constraints(td, st, 0, 0) == 0);
			for(c = 0; c < 6; c++) {
				uint8_t *buf;
				ssize_t n = encode(all[c], td, st, &buf);
				void *got;
				assert(n >= 0);
				got = decode(all[c], td, buf, (size_t)n);
				assert(got);
				assert(td->op->compare_struct(td, st, got)
					   == 0);
				ASN_STRUCT_FREE(*td, got);
				free(buf);
			}
			ASN_STRUCT_FREE(*td, st);
		}
	}
	for(i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
		Pdv_t *p = calloc(1, sizeof(*p));
		uint8_t *data = malloc(sizes[i] + 1);
		assert(p && data);
		memset(data, 0x5a, sizes[i] + 1);
		p->identification.present = EMBEDDED_PDV__identification_PR_fixed;
		p->data_value.buf = data;
		p->data_value.size = sizes[i];
		for(c = 0; c < 6; c++) {
			uint8_t *buf;
			ssize_t n = encode(all[c], &asn_DEF_Pdv, p, &buf);
			void *got;
			assert(n > 0);
			got = decode(all[c], &asn_DEF_Pdv, buf, (size_t)n);
			assert(got);
			assert(asn_DEF_Pdv.op->compare_struct(&asn_DEF_Pdv, p,
				got) == 0);
			ASN_STRUCT_FREE(asn_DEF_Pdv, got);
			free(buf);
		}
		ASN_STRUCT_FREE(asn_DEF_Pdv, p);
	}
}

/* A type which is not constrained keeps the general case */
static void
check_general(void) {
	uint8_t der[64], want[64];
	void *st = decode(ATS_DER, &asn_DEF_General, der,
		unhex("2b0aa00481022a0382026162", der));

	assert(st);
	expect(ATS_ALIGNED_CANONICAL_PER, &asn_DEF_General, st, want,
		unhex("20022a03026162", want));
	ASN_STRUCT_FREE(asn_DEF_General, st);
}

int
main(void) {
	unsigned i;

	for(i = 0; i < NVECTORS; i++)
		check_vector(&vectors[i]);
	check_refused();
	check_random();
	check_general();

	return 0;
}
