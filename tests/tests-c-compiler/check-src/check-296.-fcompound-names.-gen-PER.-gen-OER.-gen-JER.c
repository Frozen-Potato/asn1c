/*
 * Canonical XER of a SET writes a DEFAULT component that is absent, or
 * present with its default value, textually present with that value, in
 * the canonical order of the SET (X.693 9.6.3, 9.2.2), as it does for a
 * SEQUENCE. Basic XER, DER and the other canonical encodings are unchanged.
 * See 296-set-cxer-default-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Sd.h>
#include <Qd.h>
#include <Sr.h>
#include <Sx.h>

static void *
from_xer(const asn_TYPE_descriptor_t *td, const char *xml) {
	void *st = 0;
	asn_dec_rval_t rv =
		asn_decode(0, ATS_BASIC_XER, td, &st, xml, strlen(xml));
	if(rv.code != RC_OK) {
		fprintf(stderr, "%s: %s: cannot decode\n", td->name, xml);
		abort();
	}
	return st;
}

/* Make the DEFAULT member *slot (of type mtd) absent, as a program does */
static void
absent(const asn_TYPE_descriptor_t *mtd, void *slot) {
	void **p = (void **)slot;
	ASN_STRUCT_FREE(*mtd, *p);
	*p = 0;
}

static void
text_is(enum asn_transfer_syntax syn, const asn_TYPE_descriptor_t *td,
        const void *st, const char *want) {
	asn_encode_to_new_buffer_result_t r =
		asn_encode_to_new_buffer(0, syn, td, st);
	char got[512];
	assert(r.buffer && r.result.encoded >= 0 && r.result.encoded < 500);
	memcpy(got, r.buffer, (size_t)r.result.encoded);
	got[r.result.encoded] = 0;
	if(strcmp(got, want)) {
		fprintf(stderr, "%s: syntax %d:\ngot  %s\nwant %s\n", td->name,
			(int)syn, got, want);
		abort();
	}
	free(r.buffer);
}

static void
hex_is(enum asn_transfer_syntax syn, const asn_TYPE_descriptor_t *td,
       const void *st, const char *want) {
	static const char d[] = "0123456789ABCDEF";
	asn_encode_to_new_buffer_result_t r =
		asn_encode_to_new_buffer(0, syn, td, st);
	char got[512];
	size_t i;
	assert(r.buffer && r.result.encoded > 0 && r.result.encoded < 200);
	for(i = 0; i < (size_t)r.result.encoded; i++) {
		got[2 * i] = d[((uint8_t *)r.buffer)[i] >> 4];
		got[2 * i + 1] = d[((uint8_t *)r.buffer)[i] & 15];
	}
	got[2 * i] = 0;
	if(strcmp(got, want)) {
		fprintf(stderr, "%s: syntax %d: got %s, want %s\n", td->name,
			(int)syn, got, want);
		abort();
	}
	free(r.buffer);
}

/*
 * st encodes in canonical XER as cx and in basic XER as bx, and in DER as
 * der; the canonical text decodes to a value that compares equal to st
 * when st holds every default (a decoder makes absent DEFAULTs present).
 */
static void
check(const asn_TYPE_descriptor_t *td, const void *st, const char *cx,
      const char *bx, const char *der) {
	text_is(ATS_CANONICAL_XER, td, st, cx);
	text_is(ATS_BASIC_XER, td, st, bx);
	hex_is(ATS_DER, td, st, der);
}

/* The same value written with each default, and with them absent */
static void
both(const asn_TYPE_descriptor_t *td, const char *full, void (*drop)(void *),
     const char *cx, const char *bx_absent, const char *bx_full,
     const char *der) {
	void *a = from_xer(td, full);
	void *b = from_xer(td, full);
	void *back = 0;
	asn_dec_rval_t rv;
	drop(b);
	check(td, a, cx, bx_full, der);
	check(td, b, cx, bx_absent, der);
	rv = asn_decode(0, ATS_CANONICAL_XER, td, &back, cx, strlen(cx));
	assert(rv.code == RC_OK);
	assert(td->op->compare_struct(td, a, back) == 0);
	assert(td->op->compare_struct(td, back, a) == 0);
	assert(td->op->compare_struct(td, b, back) == 0);
	ASN_STRUCT_FREE(*td, back);
	ASN_STRUCT_FREE(*td, a);
	ASN_STRUCT_FREE(*td, b);
}

static void
drop_Sd(void *p) {
	Sd_t *s = (Sd_t *)p;
	absent(&asn_DEF_UTF8String, &s->s);
	absent(&asn_DEF_NULL, &s->n);
	absent(&asn_DEF_Color, &s->e);
	absent(&asn_DEF_BOOLEAN, &s->b);
	absent(&asn_DEF_NativeInteger, &s->i);
}

static void
drop_Qd(void *p) {
	Qd_t *s = (Qd_t *)p;
	absent(&asn_DEF_UTF8String, &s->s);
	absent(&asn_DEF_NULL, &s->n);
	absent(&asn_DEF_Color, &s->e);
	absent(&asn_DEF_BOOLEAN, &s->b);
	absent(&asn_DEF_NativeInteger, &s->i);
}

static void
drop_Sr(void *p) {
	Sr_t *s = (Sr_t *)p;
	absent(&asn_DEF_NativeInteger, &s->x);
	absent(&asn_DEF_NativeInteger, &s->y);
}

static void
drop_Sx(void *p) {
	Sx_t *s = (Sx_t *)p;
	absent(&asn_DEF_NativeInteger, &s->i);
	absent(&asn_DEF_NativeInteger, &s->c);
	/* the group is absent as a whole */
	absent(&asn_DEF_NativeInteger, &s->ext1->d);
	absent(&asn_DEF_UTF8String, &s->ext1->g);
	free(s->ext1);
	s->ext1 = 0;
}

int
main(void) {
	both(&asn_DEF_Sd,
	     "<Sd><s>hi</s><n/><e><green/></e><b><true/></b><i>7</i><a>5</a></Sd>",
	     drop_Sd,
	     "<Sd><s>hi</s><n></n><e><green/></e><b><true/></b><i>7</i><a>5</a></Sd>",
	     "<Sd>\n    <a>5</a>\n</Sd>\n",
	     "<Sd>\n    <s>hi</s>\n    <n></n>\n    <e><green/></e>\n"
	     "    <b><true/></b>\n    <i>7</i>\n    <a>5</a>\n</Sd>\n",
	     "3103850105");
	both(&asn_DEF_Qd,
	     "<Qd><a>5</a><i>7</i><b><true/></b><e><green/></e><n/><s>hi</s></Qd>",
	     drop_Qd,
	     "<Qd><a>5</a><i>7</i><b><true/></b><e><green/></e><n></n><s>hi</s></Qd>",
	     "<Qd>\n    <a>5</a>\n    <i>7</i>\n    <b><true/></b>\n"
	     "    <e><green/></e>\n    <n></n>\n    <s>hi</s>\n</Qd>\n",
	     "<Qd>\n    <a>5</a>\n    <i>7</i>\n    <b><true/></b>\n"
	     "    <e><green/></e>\n    <n></n>\n    <s>hi</s>\n</Qd>\n",
	     "3003800105");
	both(&asn_DEF_Sr, "<Sr><y>2</y><x>1</x><z>3</z></Sr>", drop_Sr,
	     "<Sr><y>2</y><x>1</x><z>3</z></Sr>",
	     "<Sr>\n    <z>3</z>\n</Sr>\n",
	     "<Sr>\n    <y>2</y>\n    <x>1</x>\n    <z>3</z>\n</Sr>\n",
	     "3103890103");
	both(&asn_DEF_Sx, "<Sx><a>5</a><i>7</i><c>9</c><d>4</d><g>z</g></Sx>", drop_Sx,
	     "<Sx><a>5</a><i>7</i><c>9</c><d>4</d><g>z</g></Sx>",
	     "<Sx>\n    <a>5</a>\n</Sx>\n",
	     "<Sx>\n    <a>5</a>\n    <i>7</i>\n    <c>9</c>\n    <d>4</d>\n"
	     "    <g>z</g>\n</Sx>\n",
	     "3103800105");
	{
		/* some absent, some present and not the default */
		Sd_t *st = (Sd_t *)from_xer(&asn_DEF_Sd,
			"<Sd><s>x</s><n/><e><blue/></e><b><false/></b><i>8</i><a>5</a></Sd>");
		absent(&asn_DEF_NULL, &st->n);
		absent(&asn_DEF_NativeInteger, &st->i);
		text_is(ATS_CANONICAL_XER, &asn_DEF_Sd, st,
			"<Sd><s>x</s><n></n><e><blue/></e><b><false/></b><i>7</i>"
			"<a>5</a></Sd>");
		text_is(ATS_BASIC_XER, &asn_DEF_Sd, st,
			"<Sd>\n    <s>x</s>\n    <e><blue/></e>\n"
			"    <b><false/></b>\n    <a>5</a>\n</Sd>\n");
		ASN_STRUCT_FREE(asn_DEF_Sd, st);
	}
	printf("OK\n");
	return 0;
}
