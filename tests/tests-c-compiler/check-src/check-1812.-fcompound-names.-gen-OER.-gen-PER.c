/*
 * Recursive types: every decoder stops at the stack limit of the codec
 * context. The XER decoders of SEQUENCE, SET, SET OF / SEQUENCE OF and CHOICE
 * and the OER decoder of CHOICE did not check it, so deeply nested input
 * overflowed the stack.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <List.h>
#include <SetList.h>
#include <Choice.h>
#include <ChoiceExt.h>
#include <Seq.h>
#include <Set.h>

#define DEEP 100000
#define SHALLOW 20

static enum asn_dec_rval_code_e
decode(const asn_codec_ctx_t *ctx, enum asn_transfer_syntax syntax,
       const asn_TYPE_descriptor_t *td, const void *buf, size_t size) {
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(ctx, syntax, td, &st, buf, size);
	/* a refused value is partly built: release it */
	ASN_STRUCT_FREE(*td, st);
	return rv.code;
}

/* <type> <item> <item> ... : opened depth times, closed when "whole" */
static size_t
xml(char *buf, const char *type, const char *item, const char *core,
    int depth, int whole) {
	size_t o = 0;
	int i;
	o += sprintf(buf + o, "<%s>", type);
	for(i = 0; i < depth; i++) o += sprintf(buf + o, "<%s>", item);
	if(whole) {
		o += sprintf(buf + o, "%s", core);
		for(i = 0; i < depth; i++)
			o += sprintf(buf + o, "</%s>", item);
		o += sprintf(buf + o, "</%s>", type);
	}
	return o;
}

static void
check_xer(const asn_TYPE_descriptor_t *td, const char *item,
          const char *core) {
	char *buf = (char *)malloc((size_t)DEEP * 24 + 100);
	size_t n;
	assert(buf);
	printf("XER %s\n", td->name);
	fflush(stdout);
	n = xml(buf, td->name, item, core, SHALLOW, 1);
	assert(decode(0, ATS_BASIC_XER, td, buf, n) == RC_OK);
	n = xml(buf, td->name, item, core, DEEP, 0);
	assert(decode(0, ATS_BASIC_XER, td, buf, n) == RC_FAIL);
	/* a limit of the caller's */
	{
		asn_codec_ctx_t ctx = {0};
		ctx.max_stack_size = 3000;
		n = xml(buf, td->name, item, core, SHALLOW * 10, 1);
		assert(decode(&ctx, ATS_BASIC_XER, td, buf, n) == RC_FAIL);
	}
	free(buf);
}

/* "head" repeated depth times, then "tail" */
static void
check_oer(const asn_TYPE_descriptor_t *td, const uint8_t *head, size_t hlen,
          const uint8_t *tail, size_t tlen) {
	uint8_t *buf = (uint8_t *)malloc((size_t)DEEP * hlen + tlen);
	int depth, i;
	assert(buf);
	printf("OER %s\n", td->name);
	fflush(stdout);
	for(depth = SHALLOW; depth <= DEEP; depth += DEEP - SHALLOW) {
		for(i = 0; i < depth; i++) memcpy(buf + i * hlen, head, hlen);
		memcpy(buf + depth * hlen, tail, tlen);
		assert(decode(0, ATS_CANONICAL_OER, td, buf,
		              depth * hlen + tlen)
		       == (depth == SHALLOW ? RC_OK : RC_FAIL));
	}
	free(buf);
}

/*
 * ChoiceExt: each level is the tag of b, then the length of the value as an
 * open type. Built from the inside out.
 */
static void
check_oer_ext(const asn_TYPE_descriptor_t *td, int depth, int code) {
	size_t cap = (size_t)depth * 8 + 8, at = cap, len;
	uint8_t *buf = (uint8_t *)malloc(cap);
	int i;
	assert(buf);
	buf[--at] = 0x80; /* a NULL */
	for(i = 0; i < depth; i++) {
		len = cap - at;
		if(len < 128) {
			buf[--at] = (uint8_t)len;
		} else {
			int n = 0;
			for(; len; len >>= 8, n++) buf[--at] = (uint8_t)len;
			buf[--at] = (uint8_t)(0x80 | n);
		}
		buf[--at] = 0x81; /* b */
	}
	printf("OER %s %d\n", td->name, depth);
	fflush(stdout);
	assert(decode(0, ATS_CANONICAL_OER, td, buf + at, cap - at)
	       == (enum asn_dec_rval_code_e)code);
	free(buf);
}

int
main(void) {
	static const uint8_t list_head[] = {1, 1}, list_tail[] = {1, 0};
	static const uint8_t choice_head[] = {0x81}, choice_tail[] = {0x80};
	static const uint8_t seq_head[] = {0x80}, seq_tail[] = {0x00};

	check_xer(&asn_DEF_List, "List", "");
	check_xer(&asn_DEF_SetList, "SetList", "");
	check_xer(&asn_DEF_Choice, "b", "<a/>");
	check_xer(&asn_DEF_ChoiceExt, "b", "<a/>");
	check_xer(&asn_DEF_Seq, "a", "");
	check_xer(&asn_DEF_Set, "a", "");

	check_oer(&asn_DEF_Choice, choice_head, 1, choice_tail, 1);
	check_oer(&asn_DEF_List, list_head, 2, list_tail, 2);
	check_oer(&asn_DEF_SetList, list_head, 2, list_tail, 2);
	check_oer(&asn_DEF_Seq, seq_head, 1, seq_tail, 1);
	check_oer(&asn_DEF_Set, seq_head, 1, seq_tail, 1);
	check_oer_ext(&asn_DEF_ChoiceExt, SHALLOW, RC_OK);
	check_oer_ext(&asn_DEF_ChoiceExt, 20000, RC_FAIL);

	printf("OK\n");
	return 0;
}
