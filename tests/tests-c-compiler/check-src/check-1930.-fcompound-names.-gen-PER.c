#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <time.h>
#ifndef	_WIN32
#include <sys/resource.h>
#endif

#include <Nest2.h>
#include <Nest3.h>
#include <Nest4.h>
#include <Single.h>
#include <TooLong.h>
#include <Integers.h>
#include <Constants.h>
#include <EmptyLists.h>
#include <OneChoice.h>
#include <ExtChoice.h>
#include <Addition.h>
#include <Group.h>
#include <Frames.h>
#include <Rows.h>
#include <Message.h>
#include <Letters.h>
#include <Blocks.h>

/*
 * A PER message of b bits may hold 10000 + 200 * b elements that take none
 * of them, and a list at most 200 such elements. A short message of nested
 * lists is refused before it takes memory or time to speak of.
 */

#define	UNALIGNED	ATS_UNALIGNED_BASIC_PER
#define	ALIGNED		ATS_ALIGNED_BASIC_PER

/* Decode, and release what was decoded */
static void
decode(const char *name, const asn_TYPE_descriptor_t *td,
       enum asn_transfer_syntax syntax, const uint8_t *buf, size_t size,
       int accept, void (*check)(const void *)) {
	asn_codec_ctx_t ctx;
	asn_dec_diag_t diag;
	asn_dec_rval_t rv;
	void *st = NULL;
	clock_t start = clock();

	memset(&ctx, 0, sizeof(ctx));
	memset(&diag, 0, sizeof(diag));
	ctx.diag = &diag;
	rv = asn_decode(&ctx, syntax, td, &st, buf, size);
	fprintf(stderr, "%s %s, %lu octets: code %d, reason %d\n", name,
	        syntax == ALIGNED ? "APER" : "UPER", (unsigned long)size,
	        (int)rv.code, (int)diag.reason);
	if(accept) {
		assert(rv.code == RC_OK);
		assert(rv.consumed == size);
		if(check) check(st);
	} else {
		assert(rv.code == RC_FAIL);
		assert(diag.reason == ASN_DDR_LENGTH);
	}
	ASN_STRUCT_FREE(*td, st);
	/* Generous, for slow machines with sanitizers */
	assert((double)(clock() - start) / CLOCKS_PER_SEC < 30);
}

static void
both(const char *name, const asn_TYPE_descriptor_t *td, const uint8_t *buf,
     size_t size, int accept) {
	decode(name, td, UNALIGNED, buf, size, accept, NULL);
	decode(name, td, ALIGNED, buf, size, accept, NULL);
}

static void
check_rows(const Rows_t *rows, int count) {
	int i;
	assert(rows->list.count == count);
	for(i = 0; i < count; i++) {
		assert(rows->list.array[i]->n.list.count == 200);
	}
}

static void check_300(const void *st) { check_rows(st, 300); }
static void check_2000(const void *st) { check_rows(st, 2000); }

static void
check_message(const void *st) {
	const Message_t *m = st;
	assert(m->value.present == Message__value_PR_Mid);
	assert(m->value.choice.Mid.list.count == 25);
	assert(m->value.choice.Mid.list.array[24]->list.count == 200);
	check_rows(&m->rows, 300);
}

static void
check_frames(const void *st) {
	const Frames_t *frames = st;
	assert(frames->list.count == 100);
	assert(frames->list.array[99]->value.choice.Mid.list.count == 25);
}

/* (count) frames of the identifier (id), each with a value of one octet */
static size_t
frames(uint8_t *buf, int count, int id) {
	size_t size = 0;
	int i;
	buf[size++] = (uint8_t)count;
	for(i = 0; i < count; i++) {
		buf[size++] = 1;	/* Length of id */
		buf[size++] = (uint8_t)id;
		buf[size++] = 1;	/* Length of value */
		buf[size++] = 0;
	}
	return size;
}

/* (count) rows of x = FALSE, after a two-octet length determinant */
static size_t
rows(uint8_t *buf, int count) {
	size_t octets = (size_t)(count + 7) / 8;
	buf[0] = (uint8_t)(0x80 | (count >> 8));
	buf[1] = (uint8_t)count;
	memset(buf + 2, 0, octets);
	return 2 + octets;
}

int
main(void) {
	static const uint8_t zero[1] = {0};
	/* The extension bit, the alternative, an open type of one octet */
	static const uint8_t ext_choice[] = {0x80, 0x01, 0x00};
	/* The extension bit, x, one addition, present: an open type */
	static const uint8_t addition_uper[] = {0x80, 0x40, 0x40, 0x00};
	static const uint8_t addition_aper[] = {0x80, 0x40, 0x01, 0x00};
	static uint8_t buf[4096];
	size_t size;
	int i;

	/* Nested lists from one octet */
	both("Nest2", &asn_DEF_Nest2, zero, 1, 0);
	both("Nest3", &asn_DEF_Nest3, zero, 1, 0);
	both("Nest4", &asn_DEF_Nest4, zero, 1, 0);
	both("Integers", &asn_DEF_Integers, zero, 1, 0);
	both("Constants", &asn_DEF_Constants, zero, 1, 0);
	both("EmptyLists", &asn_DEF_EmptyLists, zero, 1, 0);
	both("OneChoice", &asn_DEF_OneChoice, zero, 1, 0);

	/* Through an open type */
	both("ExtChoice", &asn_DEF_ExtChoice, ext_choice, sizeof(ext_choice), 0);
	decode("Addition", &asn_DEF_Addition, UNALIGNED, addition_uper, 4, 0, NULL);
	decode("Addition", &asn_DEF_Addition, ALIGNED, addition_aper, 4, 0, NULL);
	decode("Group", &asn_DEF_Group, UNALIGNED, addition_uper, 4, 0, NULL);
	decode("Group", &asn_DEF_Group, ALIGNED, addition_aper, 4, 0, NULL);

	/* The open types of one message share its limit: one frame of 10100
	 * elements is within it, ten are not */
	size = frames(buf, 1, 1);
	both("one Wide frame", &asn_DEF_Frames, buf, size, 1);
	size = frames(buf, 10, 1);
	both("ten Wide frames", &asn_DEF_Frames, buf, size, 0);
	size = frames(buf, 1, 2);
	both("Nest3 frame", &asn_DEF_Frames, buf, size, 0);

	/* The bits before an open type count for what it holds */
	size = frames(buf, 100, 3);
	decode("Mid frames", &asn_DEF_Frames, UNALIGNED, buf, size, 1,
	       check_frames);
	decode("Mid frames", &asn_DEF_Frames, ALIGNED, buf, size, 1, check_frames);

	/* Long messages of many short lists, each behind a bit of its own */
	size = rows(buf, 300);
	decode("300 rows", &asn_DEF_Rows, UNALIGNED, buf, size, 1, check_300);
	decode("300 rows", &asn_DEF_Rows, ALIGNED, buf, size, 1, check_300);
	size = rows(buf, 2000);
	decode("2000 rows", &asn_DEF_Rows, UNALIGNED, buf, size, 1, check_2000);
	decode("2000 rows", &asn_DEF_Rows, ALIGNED, buf, size, 1, check_2000);

	/* An open type decoded after the rows that follow it */
	buf[0] = 1;	/* Length of id */
	buf[1] = 3;	/* Mid */
	buf[2] = 1;	/* Length of value */
	buf[3] = 0;
	size = 4 + rows(buf + 4, 300);
	decode("Message", &asn_DEF_Message, UNALIGNED, buf, size, 1,
	       check_message);
	decode("Message", &asn_DEF_Message, ALIGNED, buf, size, 1, check_message);

	/* One list: 200 elements that take no bit, as before */
	both("Single", &asn_DEF_Single, zero, 1, 1);
	both("TooLong", &asn_DEF_TooLong, zero, 1, 0);

	/* Characters that take no bit (UNALIGNED only): fragments of 64K */
	memset(buf, 0xc4, 4);
	buf[4] = 0;
	decode("4 fragments", &asn_DEF_Letters, UNALIGNED, buf, 5, 1, NULL);
	for(i = 0; i < 100; i++) buf[i] = 0xc4;
	buf[100] = 0;
	decode("100 fragments", &asn_DEF_Letters, UNALIGNED, buf, 101, 0, NULL);
	decode("Blocks", &asn_DEF_Blocks, UNALIGNED, zero, 1, 0, NULL);

#ifndef	_WIN32
	{
		struct rusage ru;
		long megabytes;
		assert(getrusage(RUSAGE_SELF, &ru) == 0);
#ifdef	__APPLE__
		megabytes = ru.ru_maxrss / (1024 * 1024);
#else
		megabytes = ru.ru_maxrss / 1024;
#endif
		fprintf(stderr, "Peak memory %ld MB\n", megabytes);
		assert(megabytes < 1000);
	}
#endif

	return 0;
}
