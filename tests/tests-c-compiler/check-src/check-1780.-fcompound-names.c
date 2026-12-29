/*
 * A component of an extension addition group [[ ]] may appear once. A
 * constructed component held in place that was encoded again made the BER
 * decoder loop for ever; a primitive one silently replaced the first value.
 * The decoders of the types are wrapped to count the calls, so that a
 * decoder that loops fails this test instead of hanging it.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <RSeq.h>
#include <RSet.h>
#include <ROpen.h>
#include <RWide.h>

#define MAX_CALLS 2000	/* More than any of these messages can need */
#define MAX_OPS 32

static struct {
	asn_TYPE_operation_t *op;
	ber_type_decoder_f *ber;
	xer_type_decoder_f *xer;
} wrapped[MAX_OPS];
static size_t nwrapped;
static unsigned calls;

static size_t
slot_of(const asn_TYPE_operation_t *op) {
	size_t i;
	for(i = 0; i < nwrapped; i++)
		if(wrapped[i].op == op) break;
	return i;
}

static void
count_call(const char *name) {
	if(++calls > MAX_CALLS) {
		fprintf(stderr, "The decoder loops (at %s)\n", name);
		exit(1);
	}
}

static asn_dec_rval_t
count_ber(const asn_codec_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
          void **sptr, const void *ptr, size_t size, int tag_mode) {
	size_t i = slot_of(td->op);
	assert(i < nwrapped);
	count_call(td->name);
	return wrapped[i].ber(ctx, td, sptr, ptr, size, tag_mode);
}

static asn_dec_rval_t
count_xer(const asn_codec_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
          void **sptr, const char *mname, const void *ptr, size_t size) {
	size_t i = slot_of(td->op);
	assert(i < nwrapped);
	count_call(td->name);
	return wrapped[i].xer(ctx, td, sptr, mname, ptr, size);
}

static void
wrap(const asn_TYPE_descriptor_t *td, int depth) {
	size_t i;
	if(slot_of(td->op) == nwrapped) {
		assert(nwrapped < MAX_OPS);
		wrapped[nwrapped].op = td->op;
		wrapped[nwrapped].ber = td->op->ber_decoder;
		wrapped[nwrapped].xer = td->op->xer_decoder;
		td->op->ber_decoder = count_ber;
		td->op->xer_decoder = count_xer;
		nwrapped++;
	}
	if(depth < 4) {
		for(i = 0; i < td->elements_count; i++)
			wrap(td->elements[i].type, depth + 1);
	}
}

static size_t
unhex(const char *hex, uint8_t *buf, size_t size) {
	size_t n = strlen(hex) / 2, i;
	assert(n <= size);
	for(i = 0; i < n; i++) {
		unsigned v;
		int r = sscanf(hex + 2 * i, "%2x", &v);
		assert(r == 1);
		buf[i] = (uint8_t)v;
	}
	return n;
}

/* One call, or the input one octet at a time. */
static enum asn_dec_rval_code_e
decode(const asn_TYPE_descriptor_t *td, void **st, const uint8_t *buf,
       size_t size, int by_octet) {
	asn_dec_rval_t rv = {RC_WMORE, 0};
	size_t off = 0, end;
	for(end = by_octet ? 1 : size; end <= size; end++) {
		calls = 0;
		rv = ber_decode(0, td, st, buf + off, end - off);
		off += rv.consumed;
		if(rv.code != RC_WMORE) break;
	}
	if(rv.code == RC_OK) assert(off == size);
	return rv.code;
}

static const struct {
	const asn_TYPE_descriptor_t *td;
	const char *ber;
	int valid;
	const char *what;
	const char *kept;	/* the DER, if not the input */
} cases[] = {
	{ &asn_DEF_RSeq, "3020800105a103800107a20302010983010aa40380010b85014186010ca70380010d", 1,
	  "valid" },
	{ &asn_DEF_RSeq, "3018800105a103800107a20302010983010aa40380010b850141", 1,
	  "valid, no l, no m" },
	{ &asn_DEF_RSeq, "3025800105a103800107a103800107a20302010983010aa40380010b85014186010ca70380010d", 0,
	  "g twice" },
	{ &asn_DEF_RSeq, "3025800105a103800107a203020109a20302010983010aa40380010b85014186010ca70380010d", 0,
	  "h twice" },
	{ &asn_DEF_RSeq, "3023800105a103800107a20302010983010a83010aa40380010b85014186010ca70380010d", 0,
	  "i twice" },
	{ &asn_DEF_RSeq, "3025800105a103800107a20302010983010aa40380010ba40380010b85014186010ca70380010d", 0,
	  "j twice" },
	/* A later version may send the tag here (X.680 25.6.3, 52.1) */
	{ &asn_DEF_RSeq, "3023800105a103800107a20302010983010aa40380010b85014185014186010ca70380010d", 1,
	  "k twice",
	  "3018800105a103800107a20302010983010aa40380010b850141" /* what follows the
	   * second k is of later additions too (X.690 8.9.2): no l, no m */ },
	{ &asn_DEF_RSeq, "301e800105a103800107a20302010983010aa40380010b85014186010c86010c", 0,
	  "l again, in the last optional ones" },
	{ &asn_DEF_RSeq, "3023800105a103800107a20302010983010aa40380010b85014186010c86010ca70380010d", 0,
	  "l twice" },
	{ &asn_DEF_RSeq, "3025800105a103800107a20302010983010aa40380010b85014186010ca70380010da70380010d", 0,
	  "m twice" },
	{ &asn_DEF_RSeq, "301d800105a103800107a103800108a20302010983010aa40380010b850141", 0,
	  "g twice, another value" },
	{ &asn_DEF_RSeq, "301b800105a103800107a20302010983010a830163a40380010b850141", 0,
	  "i twice, another value" },
	{ &asn_DEF_RSeq, "301d800105a103800107a20302010983010aa103800107a40380010b850141", 0,
	  "g again after i" },
	/* A later version may send the tag here (X.680 25.6.3, 52.1) */
	{ &asn_DEF_RSeq, "3025800105a103800107a20302010983010aa40380010b85014186010ca70380010da40380010b", 1,
	  "j again after m",
	  "3020800105a103800107a20302010983010aa40380010b85014186010ca70380010d" },
	{ &asn_DEF_RSeq, "3025800105a103800107a20302010983010aa40380010b85014186010ca70380010da40380010c", 1,
	  "another j after m",
	  "3020800105a103800107a20302010983010aa40380010b85014186010ca70380010d" },
	{ &asn_DEF_RSeq, "3025800105a103800107a20302010983010aa40380010b85014186010ca70380010da103800108", 1,
	  "another g after m",
	  "3020800105a103800107a20302010983010aa40380010b85014186010ca70380010d" },
	{ &asn_DEF_RSeq, "3025800105a103800107a20302010983010aa40380010b85014186010ca70380010da203020108", 1,
	  "another h after m",
	  "3020800105a103800107a20302010983010aa40380010b85014186010ca70380010d" },
	{ &asn_DEF_RSeq, "3023800105a103800107a20302010983010aa40380010b85014186010ca70380010d850142", 1,
	  "another k after m",
	  "3020800105a103800107a20302010983010aa40380010b85014186010ca70380010d" },
	{ &asn_DEF_RSeq, "301a800105a103800107a20302010983010aa40380010ba40380010c", 0,
	  "j again, k missing (25.15)" },
	{ &asn_DEF_RSet, "3120800105a103800107a20302010983010aa40380010b85014186010ca70380010d", 1,
	  "valid" },
	{ &asn_DEF_RSet, "3118800105a103800107a20302010983010aa40380010b850141", 1,
	  "valid, no l, no m" },
	{ &asn_DEF_RSet, "3125800105a103800107a103800107a20302010983010aa40380010b85014186010ca70380010d", 0,
	  "g twice" },
	{ &asn_DEF_RSet, "3125800105a103800107a203020109a20302010983010aa40380010b85014186010ca70380010d", 0,
	  "h twice" },
	{ &asn_DEF_RSet, "3123800105a103800107a20302010983010a83010aa40380010b85014186010ca70380010d", 0,
	  "i twice" },
	{ &asn_DEF_RSet, "3125800105a103800107a20302010983010aa40380010ba40380010b85014186010ca70380010d", 0,
	  "j twice" },
	{ &asn_DEF_RSet, "3123800105a103800107a20302010983010aa40380010b85014185014186010ca70380010d", 0,
	  "k twice" },
	{ &asn_DEF_RSet, "3123800105a103800107a20302010983010aa40380010b85014186010c86010ca70380010d", 0,
	  "l twice" },
	{ &asn_DEF_RSet, "3125800105a103800107a20302010983010aa40380010b85014186010ca70380010da70380010d", 0,
	  "m twice" },
	{ &asn_DEF_RSet, "311d800105a103800107a103800108a20302010983010aa40380010b850141", 0,
	  "g twice, another value" },
	{ &asn_DEF_RSet, "311b800105a103800107a20302010983010a830163a40380010b850141", 0,
	  "i twice, another value" },
	{ &asn_DEF_RSet, "311d800105a103800107a20302010983010aa103800107a40380010b850141", 0,
	  "g again after i" },
	{ &asn_DEF_RSet, "3125800105a103800107a20302010983010aa40380010b85014186010ca70380010da40380010b", 0,
	  "j again after m" },
	{ &asn_DEF_RSet, "311d800105a103800107a20302010983010aa40380010b850141a103800107", 0,
	  "g again after the second group" },
	{ &asn_DEF_RSet, "311ba40380010b850141a103800107a20302010983010a80010583010a", 0,
	  "i again, the groups out of order" },
	{ &asn_DEF_ROpen, "300b800101a103020105820107", 1,
	  "valid" },
	{ &asn_DEF_ROpen, "3010800101a103020105a103020105820107", 0,
	  "v (open type) twice" },
	/* A later version may send the tag here (X.680 25.6.3, 52.1) */
	{ &asn_DEF_ROpen, "300e800101a103020105820107820107", 1,
	  "w twice",
	  "300b800101a103020105820107" },
	{ &asn_DEF_ROpen, "300e800101a103020105820107820108", 1,
	  "another w",
	  "300b800101a103020105820107" },
	{ &asn_DEF_ROpen, "300d800101a103020105a103020105", 0,
	  "v again, w missing (25.15)" },
	/* A later version may send the tag here (X.680 25.6.3, 52.1) */
	{ &asn_DEF_ROpen, "3010800101a103020105820107a103020105", 1,
	  "v again after w",
	  "300b800101a103020105820107" },
	{ &asn_DEF_ROpen, "3010800101a103020105820107a103020106", 1,
	  "another v after w",
	  "300b800101a103020105820107" },
	{ &asn_DEF_ROpen, "3010800101a103020105a103020106820107", 0,
	  "v again, w missing (25.15)" },
	{ &asn_DEF_RWide, "300a800105bf814803800107", 1,
	  "valid" },
	{ &asn_DEF_RWide, "300e8001059f480105bf814803800107", 1,
	  "valid, c62 present" },
	{ &asn_DEF_RWide, "3011800105bf814803800107bf814803800107", 0,
	  "z (the 64th component) twice" },
	{ &asn_DEF_RWide, "30128001059f4801059f480105bf814803800107", 0,
	  "c62 twice" },
};

static void
check_ber(void) {
	size_t i;
	int by_octet;
	for(i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
		uint8_t buf[256], out[256];
		size_t size = unhex(cases[i].ber, buf, sizeof(buf));
		wrap(cases[i].td, 0);
		for(by_octet = 0; by_octet < 2; by_octet++) {
			void *st = 0;
			int round;
			/* The second round: into the same structure, reset */
			for(round = 0; round < 2; round++) {
				enum asn_dec_rval_code_e code =
					decode(cases[i].td, &st, buf, size, by_octet);
				fprintf(stderr, "%s: %s (%d): code %d\n",
					cases[i].td->name, cases[i].what, by_octet, (int)code);
				if(cases[i].valid) {
					asn_enc_rval_t er = der_encode_to_buffer(cases[i].td,
						st, out, sizeof(out));
					assert(code == RC_OK);
					if(cases[i].kept) {	/* without the repeated one */
						uint8_t kept[256];
						size_t n = unhex(cases[i].kept, kept, sizeof(kept));
						assert(er.encoded == (ssize_t)n);
						assert(memcmp(out, kept, n) == 0);
					} else {
						assert(er.encoded == (ssize_t)size);
						if(cases[i].td != &asn_DEF_RSet)
							assert(memcmp(out, buf, size) == 0);
					}
					ASN_STRUCT_RESET(*cases[i].td, st);
				} else {
					assert(code == RC_FAIL);
					ASN_STRUCT_FREE(*cases[i].td, st);
					st = 0;
				}
			}
			ASN_STRUCT_FREE(*cases[i].td, st);
		}
	}
}

/* Decode xml with the element from <name> to </name> repeated (or not). */
static void
check_xer(const asn_TYPE_descriptor_t *td, const char *xml,
          const char *name) {
	char doubled[512], open[16], shut[16];
	const char *from, *to;
	void *st = 0;
	asn_dec_rval_t rv;

	wrap(td, 0);
	if(name) {
		size_t head, len;
		sprintf(open, "<%s>", name);
		sprintf(shut, "</%s>", name);
		from = strstr(xml, open);
		assert(from);
		to = strstr(from, shut);
		assert(to);
		to += strlen(shut);
		head = (size_t)(to - xml);
		len = (size_t)(to - from);
		assert(strlen(xml) + len < sizeof(doubled));
		memcpy(doubled, xml, head);
		memcpy(doubled + head, from, len);
		strcpy(doubled + head + len, to);
		xml = doubled;
	}
	calls = 0;
	rv = xer_decode(0, td, &st, xml, strlen(xml));
	fprintf(stderr, "%s XER, %s twice: code %d\n", td->name,
		name ? name : "nothing", (int)rv.code);
	assert(rv.code == (name ? RC_FAIL : RC_OK));
	ASN_STRUCT_FREE(*td, st);
}

int
main(void) {
	static const char *const names[] = {"g", "h", "i", "j", "k", "l", "m"};
	static const char seq[] =
		"<RSeq><a>5</a><g><x>7</x></g><h><INTEGER>9</INTEGER></h>"
		"<i>10</i><j><p>11</p></j><k>41</k><l>12</l><m><x>13</x></m></RSeq>";
	static const char set[] =
		"<RSet><a>5</a><g><x>7</x></g><h><INTEGER>9</INTEGER></h>"
		"<i>10</i><j><p>11</p></j><k>41</k><l>12</l><m><x>13</x></m></RSet>";
	size_t i;

	check_ber();

	check_xer(&asn_DEF_RSeq, seq, 0);
	check_xer(&asn_DEF_RSet, set, 0);
	for(i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
		check_xer(&asn_DEF_RSeq, seq, names[i]);
		check_xer(&asn_DEF_RSet, set, names[i]);
	}

	printf("OK\n");
	return 0;
}
