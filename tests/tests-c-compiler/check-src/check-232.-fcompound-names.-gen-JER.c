/*
 * An open type that comes before the id that selects its type, in the BER,
 * DER and XER decoders of SEQUENCE and SET (see 232-open-type-order-OK.asn1):
 * X.682 10.10 lets "@id" name any component of the enclosing type, a later
 * one included. The decoders keep the open type aside until the id is known,
 * so every order that X.690 (a SET: any order) and X.693 permit decodes, and
 * a decoder that is fed in pieces gets RC_WMORE and then the value.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Seq-ExtRev.h>
#include <Seq-RootExt.h>
#include <Seq-RootRev.h>
#include <Seq-ExtRevX.h>
#include <Seq-Root.h>
#include <Seq-ExtOrder.h>
#include <Seq-GrpSame.h>
#include <Seq-GrpLater.h>
#include <Seq-GrpRev.h>
#include <Seq-GrpBack.h>
#include <Seq-GrpOrder.h>
#include <Set-RootExt.h>
#include <Set-Root.h>
#include <Set-GrpSame.h>
#include <Set-GrpLater.h>
#include <Set-GrpRev.h>
#include <Set-GrpBack.h>
#include <Set-GrpOrder.h>
#include <Set-GrpRevX.h>
#include <List-Seq.h>
#include <List-Set.h>

struct tcase {
	asn_TYPE_descriptor_t *td;
	int is_set;
	size_t nalts;	/* the alternatives its object set has */
	/* JER, "@ID@" and "@VAL@" are replaced by the alternative */
	const char *jer;
};

#define SEQ 0
#define SET 1

static const struct tcase cases[] = {
	{&asn_DEF_Seq_ExtRev, SEQ, 3, "{\"x\":true,\"value\":@VAL@,\"id\":@ID@}"},
	{&asn_DEF_Seq_RootExt, SEQ, 3, "{\"value\":@VAL@,\"id\":@ID@}"},
	{&asn_DEF_Seq_RootRev, SEQ, 3,
	 "{\"a\":false,\"value\":@VAL@,\"id\":@ID@,\"b\":true}"},
	{&asn_DEF_Seq_ExtRevX, SEQ, 2, "{\"x\":true,\"value\":@VAL@,\"id\":@ID@}"},
	{&asn_DEF_Seq_Root, SEQ, 3, "{\"id\":@ID@,\"value\":@VAL@,\"flag\":true}"},
	{&asn_DEF_Seq_ExtOrder, SEQ, 3, "{\"id\":@ID@,\"value\":@VAL@,\"flag\":true}"},
	{&asn_DEF_Seq_GrpSame, SEQ, 3, "{\"a\":true,\"value\":@VAL@,\"id\":@ID@}"},
	{&asn_DEF_Seq_GrpLater, SEQ, 3,
	 "{\"a\":true,\"value\":@VAL@,\"gx\":true,\"id\":@ID@}"},
	{&asn_DEF_Seq_GrpRev, SEQ, 3, "{\"a\":true,\"value\":@VAL@,\"id\":@ID@}"},
	{&asn_DEF_Seq_GrpBack, SEQ, 3, "{\"value\":@VAL@,\"id\":@ID@,\"gx\":true}"},
	{&asn_DEF_Seq_GrpOrder, SEQ, 3, "{\"a\":true,\"id\":@ID@,\"value\":@VAL@}"},
	{&asn_DEF_Set_RootExt, SET, 3, "{\"value\":@VAL@,\"id\":@ID@}"},
	{&asn_DEF_Set_Root, SET, 3, "{\"id\":@ID@,\"value\":@VAL@,\"flag\":true}"},
	{&asn_DEF_Set_GrpSame, SET, 3, "{\"a\":true,\"value\":@VAL@,\"id\":@ID@}"},
	{&asn_DEF_Set_GrpLater, SET, 3,
	 "{\"a\":true,\"value\":@VAL@,\"gx\":true,\"id\":@ID@}"},
	{&asn_DEF_Set_GrpRev, SET, 3, "{\"a\":true,\"value\":@VAL@,\"id\":@ID@}"},
	{&asn_DEF_Set_GrpBack, SET, 3, "{\"value\":@VAL@,\"id\":@ID@,\"gx\":true}"},
	{&asn_DEF_Set_GrpOrder, SET, 3, "{\"a\":true,\"id\":@ID@,\"value\":@VAL@}"},
	{&asn_DEF_Set_GrpRevX, SET, 2, "{\"a\":true,\"value\":@VAL@,\"id\":@ID@}"},
	{&asn_DEF_List_Seq, SEQ, 3,
	 "[{\"x\":true,\"value\":@VAL@,\"id\":@ID@},{\"x\":false,\"value\":7,\"id\":2}]"},
	{&asn_DEF_List_Set, SEQ, 3,
	 "[{\"a\":true,\"value\":@VAL@,\"id\":@ID@},{\"a\":false,\"value\":\"hi\",\"id\":3}]"}
};
#define NCASES (sizeof(cases) / sizeof(cases[0]))

static const struct { const char *id; const char *val; } alts[] = {
	{"1", "true"}, {"2", "7"}, {"3", "\"hi\""}
};

static char *
subst(const char *tmpl, const char *id, const char *val) {
	char *out = (char *)calloc(1, strlen(tmpl) + 64);
	char *o = out;
	assert(out);
	while(*tmpl) {
		if(strncmp(tmpl, "@ID@", 4) == 0) {
			strcpy(o, id); o += strlen(id); tmpl += 4;
		} else if(strncmp(tmpl, "@VAL@", 5) == 0) {
			strcpy(o, val); o += strlen(val); tmpl += 5;
		} else {
			*o++ = *tmpl++;
		}
	}
	return out;
}

/* The JER text of a value (minified), to compare two values. */
static char *
jer_of(asn_TYPE_descriptor_t *td, const void *st) {
	asn_encode_to_new_buffer_result_t er =
		asn_encode_to_new_buffer(0, ATS_JER_MINIFIED, td, st);
	char *s;
	assert(er.buffer && er.result.encoded > 0);
	s = (char *)calloc(1, (size_t)er.result.encoded + 1);
	assert(s);
	memcpy(s, er.buffer, (size_t)er.result.encoded);
	free(er.buffer);
	return s;
}

static void *
from_jer(asn_TYPE_descriptor_t *td, const char *jer) {
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, ATS_JER, td, &st, jer, strlen(jer));
	if(rv.code != RC_OK) {
		fprintf(stderr, "%s: JER %s refused\n", td->name, jer);
		assert(0);
	}
	return st;
}

static size_t
trim_tail(const uint8_t *buf, size_t len) {
	while(len && (buf[len - 1] == '\n' || buf[len - 1] == ' '
	              || buf[len - 1] == '\r' || buf[len - 1] == '\t'))
		len--;
	return len;
}

/* Decode buf; the JER of the result is expected to be want ("" if it must be
 * refused). */
static void
decode_expect(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syn,
              const uint8_t *buf, size_t len, const char *want, const char *what) {
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, syn, td, &st, buf, len);
	if(!*want) {
		if(rv.code == RC_OK) {
			fprintf(stderr, "%s %s: accepted\n", td->name, what);
			assert(0);
		}
	} else {
		char *got;
		if(rv.code != RC_OK) {
			fprintf(stderr, "%s %s: refused (code %d)\n", td->name, what,
			        (int)rv.code);
			assert(0);
		}
		got = jer_of(td, st);
		if(strcmp(got, want)) {
			fprintf(stderr, "%s %s: got %s want %s\n", td->name, what, got,
			        want);
			assert(0);
		}
		free(got);
	}
	ASN_STRUCT_FREE(*td, st);
}

/* Feed the input in pieces of step octets, as a caller with a short buffer
 * does: the octets reported consumed are dropped, the rest is presented again
 * with more behind it. RC_WMORE until the last piece, then the value. */
static void
feed(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syn,
     const uint8_t *buf, size_t len, size_t step, const char *want) {
	void *st = 0;
	size_t off = 0;
	size_t n = 0;
	char *got;
	size_t trimmed = (syn == ATS_BASIC_XER) ? trim_tail(buf, len) : len;
	for(;;) {
		asn_dec_rval_t rv;
		n += step;
		if(n > len) n = len;
		rv = asn_decode(0, syn, td, &st, buf + off, n - off);
		assert(rv.consumed <= n - off);
		if(rv.code == RC_WMORE) {
			assert(n < len);
			off += rv.consumed;
			continue;
		}
		if(rv.code != RC_OK) {
			fprintf(stderr, "%s fed %d: code %d at %d of %d\n", td->name,
			        (int)step, (int)rv.code, (int)n, (int)len);
			assert(0);
		}
		assert(n >= trimmed);
		break;
	}
	got = jer_of(td, st);
	assert(strcmp(got, want) == 0);
	free(got);
	ASN_STRUCT_FREE(*td, st);
}

/* No proper prefix (up to the closing tag, for XER) is accepted. */
static void
prefixes_fail(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syn,
              const uint8_t *buf, size_t len) {
	size_t n;
	size_t top = (syn == ATS_BASIC_XER) ? trim_tail(buf, len) : len;
	for(n = 0; n < top; n++) {
		void *st = 0;
		asn_dec_rval_t rv = asn_decode(0, syn, td, &st, buf, n);
		assert(rv.code != RC_OK);
		ASN_STRUCT_FREE(*td, st);
	}
}

/* The top level members of a SET encoding, as TLVs (BER: short form lengths
 * and low tag numbers, which is all these types need). */
struct piece { const uint8_t *p; size_t n; };

static size_t
split_ber(const uint8_t *buf, size_t len, struct piece *out, size_t max) {
	size_t hdr = 2;
	size_t pos;
	size_t k = 0;
	assert(len > 2 && (buf[0] & 0x1f) < 0x1f && buf[1] < 0x80);
	assert(buf[1] + hdr == len);
	for(pos = hdr; pos < len;) {
		size_t l;
		assert(k < max);
		assert((buf[pos] & 0x1f) < 0x1f && buf[pos + 1] < 0x80);
		l = 2 + buf[pos + 1];
		assert(pos + l <= len);
		out[k].p = buf + pos;
		out[k].n = l;
		k++;
		pos += l;
	}
	return k;
}

/* The top level elements of an XER SET: "<name>" ... "</name>" or "<name/>". */
static size_t
split_xer(const char *buf, size_t len, struct piece *out, size_t max,
          const char **tail) {
	size_t pos = 0;
	size_t k = 0;
	int depth = 0;
	size_t start = 0;
	int top_open = 0;
	while(pos < len) {
		if(buf[pos] == '<') {
			size_t e = pos;
			int closing = (buf[pos + 1] == '/');
			int selfc;
			while(e < len && buf[e] != '>') e++;
			assert(e < len);
			selfc = (buf[e - 1] == '/');
			if(!top_open) {
				top_open = 1;	/* The SET's own opening tag */
				pos = e + 1;
				continue;
			}
			if(closing) {
				if(depth == 0) {	/* The SET's own closing tag */
					*tail = buf + pos;
					return k;
				}
				depth--;
				if(depth == 0) {
					assert(k < max);
					out[k].p = (const uint8_t *)buf + start;
					out[k].n = e + 1 - start;
					k++;
				}
			} else if(selfc) {
				if(depth == 0) {
					assert(k < max);
					out[k].p = (const uint8_t *)buf + pos;
					out[k].n = e + 1 - pos;
					k++;
				}
			} else {
				if(depth == 0) start = pos;
				depth++;
			}
			pos = e + 1;
		} else {
			pos++;
		}
	}
	assert(0);
	return 0;
}

/* Every order of the members of a SET decodes to the same value. */
static void
permute(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syn,
        const uint8_t *head, size_t head_len, const uint8_t *tail,
        size_t tail_len, struct piece *pc, size_t k, size_t from,
        const char *want, int indef) {
	size_t i;
	if(from + 1 >= k) {
		uint8_t out[512];
		size_t o = 0;
		size_t total = 0;
		size_t j;
		const char *what = indef ? "indefinite permutation" : "permutation";
		if(syn == ATS_BASIC_XER) {
			memcpy(out, head, head_len); o = head_len;
			for(j = 0; j < k; j++) {
				memcpy(out + o, pc[j].p, pc[j].n); o += pc[j].n;
			}
			memcpy(out + o, tail, tail_len); o += tail_len;
		} else {
			for(j = 0; j < k; j++) total += pc[j].n;
			if(indef) {
				out[o++] = head[0]; out[o++] = 0x80;
			} else {
				assert(total < 0x80);
				out[o++] = head[0]; out[o++] = (uint8_t)total;
			}
			for(j = 0; j < k; j++) {
				memcpy(out + o, pc[j].p, pc[j].n); o += pc[j].n;
			}
			if(indef) { out[o++] = 0; out[o++] = 0; }
		}
		assert(o < sizeof(out));
		decode_expect(td, syn, out, o, want, what);
		if(syn != ATS_BASIC_XER) {
			/* ... also in pieces */
			feed(td, syn, out, o, 1, want);
			feed(td, syn, out, o, 5, want);
		}
		return;
	}
	for(i = from; i < k; i++) {
		struct piece t = pc[from];
		pc[from] = pc[i];
		pc[i] = t;
		permute(td, syn, head, head_len, tail, tail_len, pc, k, from + 1,
		        want, indef);
		t = pc[from];
		pc[from] = pc[i];
		pc[i] = t;
	}
}

static void
check_case(const struct tcase *c, size_t alt) {
	asn_TYPE_descriptor_t *td = c->td;
	char *jer = subst(c->jer, alts[alt].id, alts[alt].val);
	void *v = from_jer(td, jer);
	char *want = jer_of(td, v);
	static const enum asn_transfer_syntax syns[] = {
		ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER
	};
	size_t s;

	for(s = 0; s < sizeof(syns) / sizeof(syns[0]); s++) {
		asn_encode_to_new_buffer_result_t er =
			asn_encode_to_new_buffer(0, syns[s], td, v);
		asn_encode_to_new_buffer_result_t er2;
		void *back = 0;
		asn_dec_rval_t rv;
		assert(er.buffer && er.result.encoded > 0);
		rv = asn_decode(0, syns[s], td, &back, er.buffer,
		                (size_t)er.result.encoded);
		if(rv.code != RC_OK) {
			fprintf(stderr, "%s: syntax %d refused (%s)\n", td->name,
			        (int)syns[s], jer);
			assert(0);
		}
		{
			char *got = jer_of(td, back);
			assert(strcmp(got, want) == 0);
			free(got);
		}
		/* The encoding of the decoded value is the same */
		er2 = asn_encode_to_new_buffer(0, syns[s], td, back);
		assert(er2.buffer && er2.result.encoded == er.result.encoded);
		assert(memcmp(er.buffer, er2.buffer,
		              (size_t)er.result.encoded) == 0);
		free(er2.buffer);
		ASN_STRUCT_FREE(*td, back);

		if(syns[s] != ATS_CANONICAL_XER) {
			/* In pieces, and every prefix refused */
			feed(td, syns[s], (const uint8_t *)er.buffer,
			     (size_t)er.result.encoded, 1, want);
			feed(td, syns[s], (const uint8_t *)er.buffer,
			     (size_t)er.result.encoded, 7, want);
			prefixes_fail(td, syns[s], (const uint8_t *)er.buffer,
			              (size_t)er.result.encoded);
		}

		if(c->is_set && syns[s] != ATS_CANONICAL_XER) {
			/* A SET: its members in any order, definite and indefinite */
			struct piece pc[8];
			size_t k;
			if(syns[s] == ATS_DER) {
				k = split_ber((const uint8_t *)er.buffer,
				              (size_t)er.result.encoded, pc, 8);
				permute(td, syns[s], (const uint8_t *)er.buffer, 2, 0, 0,
				        pc, k, 0, want, 0);
				permute(td, syns[s], (const uint8_t *)er.buffer, 2, 0, 0,
				        pc, k, 0, want, 1);
			} else {
				const char *tail = 0;
				const char *b = (const char *)er.buffer;
				const char *first;
				k = split_xer(b, (size_t)er.result.encoded, pc, 8, &tail);
				first = (const char *)pc[0].p;
				/* The head ends where the first member starts */
				{
					const char *h = b;
					size_t head_len = 0;
					size_t i;
					for(i = 0; i < k; i++)
						if((const char *)pc[i].p < first) first = (const char *)pc[i].p;
					head_len = (size_t)(first - h);
					permute(td, syns[s], (const uint8_t *)h, head_len,
					        (const uint8_t *)tail,
					        (size_t)er.result.encoded - (size_t)(tail - b),
					        pc, k, 0, want, 0);
				}
			}
		}
		free(er.buffer);
	}

	/* A SEQUENCE in the indefinite length form */
	if(!c->is_set) {
		asn_encode_to_new_buffer_result_t er =
			asn_encode_to_new_buffer(0, ATS_DER, td, v);
		uint8_t out[512];
		const uint8_t *b = (const uint8_t *)er.buffer;
		assert(er.buffer && b[1] < 0x80 && (size_t)er.result.encoded < 400);
		out[0] = b[0]; out[1] = 0x80;
		memcpy(out + 2, b + 2, (size_t)er.result.encoded - 2);
		out[er.result.encoded] = 0; out[er.result.encoded + 1] = 0;
		decode_expect(td, ATS_BER, out, (size_t)er.result.encoded + 2, want,
		              "indefinite length");
		feed(td, ATS_BER, out, (size_t)er.result.encoded + 2, 1, want);
		free(er.buffer);
	}

	free(want);
	free(jer);
	ASN_STRUCT_FREE(*td, v);
}

/* An id no object of the set has: refused, in any order, as it was. */
static void
check_unknown(const struct tcase *c) {
	asn_TYPE_descriptor_t *td = c->td;
	char *jer = subst(c->jer, "2", "7");
	void *v = from_jer(td, jer);
	asn_encode_to_new_buffer_result_t er =
		asn_encode_to_new_buffer(0, ATS_DER, td, v);
	uint8_t *b = (uint8_t *)er.buffer;
	size_t i;
	int patched = 0;
	assert(b);
	/* The id is a context tagged INTEGER 2: 8n 01 02 */
	for(i = 2; i + 2 < (size_t)er.result.encoded; i++) {
		if((b[i] & 0xc0) == 0x80 && b[i + 1] == 0x01 && b[i + 2] == 0x02) {
			b[i + 2] = 0x09;
			patched++;
			break;
		}
	}
	assert(patched);
	decode_expect(td, ATS_DER, b, (size_t)er.result.encoded, "", "unknown id");
	if(c->is_set) {
		struct piece pc[8];
		size_t k = split_ber(b, (size_t)er.result.encoded, pc, 8);
		/* The members the other way round */
		uint8_t out[256];
		size_t o = 2, j;
		out[0] = b[0];
		for(j = k; j > 0; j--) {
			memcpy(out + o, pc[j - 1].p, pc[j - 1].n);
			o += pc[j - 1].n;
		}
		out[1] = (uint8_t)(o - 2);
		decode_expect(td, ATS_DER, out, o, "", "unknown id, reversed");
	}
	free(b);
	free(jer);
	ASN_STRUCT_FREE(*td, v);
}

/* The DER of one of them, byte for byte: the encoders did not change. */
static void
check_golden(void) {
	/* Seq-ExtRev x TRUE, value 7, id 2: x [0], value [1] { INTEGER 7 }, id [2] */
	static const uint8_t golden[] = {0x30, 0x0b, 0x80, 0x01, 0xff, 0xa1, 0x03,
	                                 0x02, 0x01, 0x07, 0x82, 0x01, 0x02};
	char *jer = subst(cases[0].jer, "2", "7");
	void *v = from_jer(cases[0].td, jer);
	asn_encode_to_new_buffer_result_t er =
		asn_encode_to_new_buffer(0, ATS_DER, cases[0].td, v);
	assert(er.buffer && (size_t)er.result.encoded == sizeof(golden));
	assert(memcmp(er.buffer, golden, sizeof(golden)) == 0);
	/* and the decoder takes it */
	decode_expect(cases[0].td, ATS_DER, golden, sizeof(golden), "{\"x\":true,\"value\":7,\"id\":2}", "golden");
	free(er.buffer);
	free(jer);
	ASN_STRUCT_FREE(*cases[0].td, v);
}

int
main(void) {
	size_t i, a;
	check_golden();
	for(i = 0; i < NCASES; i++) {
		for(a = 0; a < cases[i].nalts; a++)
			check_case(&cases[i], a);
		printf("ok %s\n", cases[i].td->name);
	}
	/* closed set, extensible set */
	check_unknown(&cases[0]);	/* Seq-ExtRev */
	check_unknown(&cases[3]);	/* Seq-ExtRevX */
	check_unknown(&cases[4]);	/* Seq-Root */
	check_unknown(&cases[15]);	/* Set-GrpRev */
	check_unknown(&cases[18]);	/* Set-GrpRevX */
	check_unknown(&cases[11]);	/* Set-RootExt */
	return 0;
}
