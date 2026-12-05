/*
 * A SEQUENCE open type that is an extension addition, in every codec (see
 * 228-seq-open-ext-OK.asn1): X.691 19.9 and X.696 16.5.1 write it as the
 * value of an open type field whose value is an open type field.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Ext-Open.h>
#include <Ext-Open-X.h>
#include <Ext-Both.h>
#include <Root-Open.h>
#include <Ext-Three.h>
#include <Root-Both.h>

static void
decode_ok(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax, void **st,
          const void *buf, size_t len) {
	asn_dec_rval_t rv;
	*st = 0;
	rv = asn_decode(0, syntax, td, st, buf, len);
	if(rv.code != RC_OK) {
		fprintf(stderr, "%s: decoder failed (syntax %d, code %d)\n", td->name,
		        (int)syntax, (int)rv.code);
		assert(0);
	}
}

static int
decode_fails(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
             const void *buf, size_t len) {
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, syntax, td, &st, buf, len);
	ASN_STRUCT_FREE(*td, st);
	return rv.code != RC_OK;
}

/* Encode, compare with the golden bytes (when given), decode, encode again. */
static void *
round_trip(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
           const void *st, const uint8_t *golden, size_t golden_len) {
	asn_encode_to_new_buffer_result_t er;
	asn_encode_to_new_buffer_result_t er2;
	void *back = 0;

	er = asn_encode_to_new_buffer(0, syntax, td, st);
	assert(er.buffer && er.result.encoded > 0);
	if(golden) {
		if((size_t)er.result.encoded != golden_len
		   || memcmp(er.buffer, golden, golden_len)) {
			size_t i;
			fprintf(stderr, "%s syntax %d:", td->name, (int)syntax);
			for(i = 0; i < (size_t)er.result.encoded; i++)
				fprintf(stderr, " %02x", ((uint8_t *)er.buffer)[i]);
			fprintf(stderr, "\n");
			assert(0);
		}
	}
	decode_ok(td, syntax, &back, er.buffer, (size_t)er.result.encoded);
	er2 = asn_encode_to_new_buffer(0, syntax, td, back);
	assert(er2.buffer && er2.result.encoded == er.result.encoded);
	assert(memcmp(er.buffer, er2.buffer, (size_t)er.result.encoded) == 0);
	free(er.buffer);
	free(er2.buffer);
	return back;
}

/* Every shorter prefix of an encoding is refused (never OK, never a crash). */
static void
prefixes_fail(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
              const uint8_t *buf, size_t len) {
	size_t n;
	for(n = 0; n < len; n++)
		assert(decode_fails(td, syntax, buf, n));
}

static const enum asn_transfer_syntax all_syntaxes[] = {
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
	ATS_DER, ATS_BASIC_XER, ATS_JER_MINIFIED
};
#define NSYN (sizeof(all_syntaxes) / sizeof(all_syntaxes[0]))

static void
check_ext_open(void) {
	/* Ext-Open ::= SEQUENCE { aid, ..., avalue }: the value is an addition. */
	static const uint8_t uper[] = {0x80, 0x01, 0x00, 0x81, 0x00, 0x83, 0x80};
	static const uint8_t aper[] = {0x80, 0x00, 0x02, 0x01, 0x02, 0x01, 0x07};
	static const uint8_t oer[] = {0x80, 0x00, 0x02, 0x02, 0x07, 0x80,
	                              0x02, 0x01, 0x07};
	Ext_Open_t *a;
	Ext_Open_t *b;
	size_t i;
	char err[100];
	size_t errlen = sizeof(err);
	const char *json = "{\"aid\":2,\"avalue\":7}";

	decode_ok(&asn_DEF_Ext_Open, ATS_JER, (void **)&a, json, strlen(json));
	assert(a->aid == 2 && a->avalue
	       && a->avalue->present == avalue_PR_INTEGER_0_255_
	       && a->avalue->choice.INTEGER_0_255_ == 7);
	assert(asn_check_constraints(&asn_DEF_Ext_Open, a, err, &errlen) == 0);

	b = round_trip(&asn_DEF_Ext_Open, ATS_UNALIGNED_BASIC_PER, a, uper,
	               sizeof(uper));
	assert(b->aid == 2 && b->avalue->choice.INTEGER_0_255_ == 7);
	ASN_STRUCT_FREE(asn_DEF_Ext_Open, b);
	b = round_trip(&asn_DEF_Ext_Open, ATS_ALIGNED_BASIC_PER, a, aper,
	               sizeof(aper));
	assert(b->aid == 2 && b->avalue->choice.INTEGER_0_255_ == 7);
	ASN_STRUCT_FREE(asn_DEF_Ext_Open, b);
	b = round_trip(&asn_DEF_Ext_Open, ATS_BASIC_OER, a, oer, sizeof(oer));
	assert(b->aid == 2 && b->avalue->choice.INTEGER_0_255_ == 7);
	ASN_STRUCT_FREE(asn_DEF_Ext_Open, b);
	for(i = 3; i < NSYN; i++) {
		b = round_trip(&asn_DEF_Ext_Open, all_syntaxes[i], a, 0, 0);
		assert(b->aid == 2 && b->avalue->choice.INTEGER_0_255_ == 7);
		ASN_STRUCT_FREE(asn_DEF_Ext_Open, b);
	}
	ASN_STRUCT_FREE(asn_DEF_Ext_Open, a);

	/* A truncated encoding is refused */
	prefixes_fail(&asn_DEF_Ext_Open, ATS_UNALIGNED_BASIC_PER, uper,
	              sizeof(uper));
	prefixes_fail(&asn_DEF_Ext_Open, ATS_ALIGNED_BASIC_PER, aper,
	              sizeof(aper));
	prefixes_fail(&asn_DEF_Ext_Open, ATS_BASIC_OER, oer, sizeof(oer));

	/* The other alternatives */
	json = "{\"aid\":3,\"avalue\":\"hi\"}";
	decode_ok(&asn_DEF_Ext_Open, ATS_JER, (void **)&a, json, strlen(json));
	for(i = 0; i < NSYN; i++) {
		b = round_trip(&asn_DEF_Ext_Open, all_syntaxes[i], a, 0, 0);
		assert(b->aid == 3
		       && b->avalue->present == avalue_PR_UTF8String_SIZE_0_8_
		       && b->avalue->choice.UTF8String_SIZE_0_8_.size == 2
		       && memcmp(b->avalue->choice.UTF8String_SIZE_0_8_.buf, "hi", 2)
		              == 0);
		ASN_STRUCT_FREE(asn_DEF_Ext_Open, b);
	}
	ASN_STRUCT_FREE(asn_DEF_Ext_Open, a);
	json = "{\"aid\":1,\"avalue\":true}";
	decode_ok(&asn_DEF_Ext_Open, ATS_JER, (void **)&a, json, strlen(json));
	for(i = 0; i < NSYN; i++) {
		b = round_trip(&asn_DEF_Ext_Open, all_syntaxes[i], a, 0, 0);
		assert(b->aid == 1 && b->avalue
		       && b->avalue->present == avalue_PR_BOOLEAN
		       && b->avalue->choice.BOOLEAN);
		ASN_STRUCT_FREE(asn_DEF_Ext_Open, b);
	}
	ASN_STRUCT_FREE(asn_DEF_Ext_Open, a);

	/* Without the addition */
	json = "{\"aid\":1}";
	decode_ok(&asn_DEF_Ext_Open, ATS_JER, (void **)&a, json, strlen(json));
	assert(a->aid == 1 && a->avalue == 0);
	for(i = 0; i < NSYN; i++) {
		b = round_trip(&asn_DEF_Ext_Open, all_syntaxes[i], a, 0, 0);
		assert(b->aid == 1 && b->avalue == 0);
		ASN_STRUCT_FREE(asn_DEF_Ext_Open, b);
	}
	ASN_STRUCT_FREE(asn_DEF_Ext_Open, a);

	/* An identifier the (not extensible) set does not have is refused */
	json = "{\"aid\":9,\"avalue\":7}";
	assert(decode_fails(&asn_DEF_Ext_Open, ATS_JER, json, strlen(json)));
	{
		static const uint8_t uper9[] = {0x80, 0x04, 0x80, 0x81, 0x00, 0x83,
		                                0x80};
		static const uint8_t oer9[] = {0x80, 0x00, 0x09, 0x02, 0x07, 0x80,
		                               0x02, 0x01, 0x07};
		assert(decode_fails(&asn_DEF_Ext_Open, ATS_UNALIGNED_BASIC_PER, uper9,
		                    sizeof(uper9)));
		assert(decode_fails(&asn_DEF_Ext_Open, ATS_BASIC_OER, oer9,
		                    sizeof(oer9)));
	}
}

static void
check_ext_open_x(void) {
	/* The same over an extensible object set (X.681 12.9): an object of
	 * the set decodes; one the set does not know is an unknown extension
	 * the decoder may refuse or keep, but never crashes on. */
	static const uint8_t uper9[] = {0x80, 0x04, 0x80, 0x81, 0x00, 0x83, 0x80};
	static const uint8_t oer9[] = {0x80, 0x00, 0x09, 0x02, 0x07, 0x80,
	                               0x02, 0x01, 0x07};
	Ext_Open_X_t *a;
	const char *json = "{\"xid\":2,\"xvalue\":7}";
	size_t i;
	void *st = 0;

	decode_ok(&asn_DEF_Ext_Open_X, ATS_JER, (void **)&a, json, strlen(json));
	for(i = 0; i < NSYN; i++) {
		Ext_Open_X_t *b = round_trip(&asn_DEF_Ext_Open_X, all_syntaxes[i], a,
		                             0, 0);
		assert(b->xid == 2 && b->xvalue
		       && b->xvalue->present == xvalue_PR_INTEGER_0_255_
		       && b->xvalue->choice.INTEGER_0_255_ == 7);
		ASN_STRUCT_FREE(asn_DEF_Ext_Open_X, b);
	}
	ASN_STRUCT_FREE(asn_DEF_Ext_Open_X, a);

	(void)asn_decode(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_Ext_Open_X, &st,
	                 uper9, sizeof(uper9));
	ASN_STRUCT_FREE(asn_DEF_Ext_Open_X, st);
	st = 0;
	(void)asn_decode(0, ATS_BASIC_OER, &asn_DEF_Ext_Open_X, &st, oer9,
	                 sizeof(oer9));
	ASN_STRUCT_FREE(asn_DEF_Ext_Open_X, st);
}

/*
 * The syntaxes that take an open type before its identifier: the PER and OER
 * decoders and the JER decoder set it aside; the BER/DER and XER decoders of
 * a SEQUENCE read the members in order (KNOWN-ISSUES).
 */
static const enum asn_transfer_syntax id_after_syntaxes[] = {
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
	ATS_JER_MINIFIED
};
#define NIDAFTER (sizeof(id_after_syntaxes) / sizeof(id_after_syntaxes[0]))

static void
check_ext_both(void) {
	/* Ext-Both ::= SEQUENCE { bx, ..., bvalue, bid }: the open type comes
	 * before its identifier, both are additions. */
	const char *json = "{\"bx\":true,\"bid\":2,\"bvalue\":7}";
	Ext_Both_t *a;
	size_t i;

	decode_ok(&asn_DEF_Ext_Both, ATS_JER, (void **)&a, json, strlen(json));
	assert(a->bx && a->bid && *a->bid == 2 && a->bvalue
	       && a->bvalue->present == bvalue_PR_INTEGER_0_255_
	       && a->bvalue->choice.INTEGER_0_255_ == 7);
	for(i = 0; i < NIDAFTER; i++) {
		Ext_Both_t *b = round_trip(&asn_DEF_Ext_Both, id_after_syntaxes[i], a, 0,
		                           0);
		assert(b->bx && b->bid && *b->bid == 2 && b->bvalue
		       && b->bvalue->choice.INTEGER_0_255_ == 7);
		ASN_STRUCT_FREE(asn_DEF_Ext_Both, b);
	}
	ASN_STRUCT_FREE(asn_DEF_Ext_Both, a);
}

static void
check_root_open(void) {
	/* Root-Open ::= SEQUENCE { cvalue, ..., cid }: a root open type whose
	 * identifier is an addition. */
	const char *json = "{\"cvalue\":\"abc\",\"cid\":3}";
	Root_Open_t *a;
	size_t i;

	decode_ok(&asn_DEF_Root_Open, ATS_JER, (void **)&a, json, strlen(json));
	assert(a->cid && *a->cid == 3
	       && a->cvalue.present == cvalue_PR_UTF8String_SIZE_0_8_
	       && a->cvalue.choice.UTF8String_SIZE_0_8_.size == 3);
	for(i = 0; i < NIDAFTER; i++) {
		Root_Open_t *b = round_trip(&asn_DEF_Root_Open, id_after_syntaxes[i], a,
		                            0, 0);
		assert(b->cid && *b->cid == 3
		       && b->cvalue.present == cvalue_PR_UTF8String_SIZE_0_8_
		       && memcmp(b->cvalue.choice.UTF8String_SIZE_0_8_.buf, "abc", 3)
		              == 0);
		ASN_STRUCT_FREE(asn_DEF_Root_Open, b);
	}
	ASN_STRUCT_FREE(asn_DEF_Root_Open, a);
}

static void
check_ext_three(void) {
	/* An addition after the open type, and a peer that knows fewer. */
	const char *json = "{\"did\":1,\"dvalue\":true,\"dflag\":true}";
	Ext_Three_t *a;
	size_t i;

	decode_ok(&asn_DEF_Ext_Three, ATS_JER, (void **)&a, json, strlen(json));
	assert(a->dvalue && a->dvalue->present == dvalue_PR_BOOLEAN
	       && a->dvalue->choice.BOOLEAN && a->dflag && *a->dflag);
	for(i = 0; i < NSYN; i++) {
		Ext_Three_t *b = round_trip(&asn_DEF_Ext_Three, all_syntaxes[i], a,
		                            0, 0);
		assert(b->did == 1 && b->dvalue
		       && b->dvalue->present == dvalue_PR_BOOLEAN
		       && b->dvalue->choice.BOOLEAN && b->dflag && *b->dflag);
		ASN_STRUCT_FREE(asn_DEF_Ext_Three, b);
	}
	ASN_STRUCT_FREE(asn_DEF_Ext_Three, a);

	/* Only the open type of the two additions */
	json = "{\"did\":2,\"dvalue\":9}";
	decode_ok(&asn_DEF_Ext_Three, ATS_JER, (void **)&a, json, strlen(json));
	assert(a->dvalue && a->dflag == 0);
	for(i = 0; i < NSYN; i++) {
		Ext_Three_t *b = round_trip(&asn_DEF_Ext_Three, all_syntaxes[i], a,
		                            0, 0);
		assert(b->dvalue && b->dvalue->choice.INTEGER_0_255_ == 9
		       && b->dflag == 0);
		ASN_STRUCT_FREE(asn_DEF_Ext_Three, b);
	}
	ASN_STRUCT_FREE(asn_DEF_Ext_Three, a);
}

static void
check_root_both(void) {
	/* An open type in the root, an addition after it. */
	const char *json = "{\"eid\":2,\"evalue\":7,\"eflag\":true}";
	Root_Both_t *a;
	size_t i;

	decode_ok(&asn_DEF_Root_Both, ATS_JER, (void **)&a, json, strlen(json));
	assert(a->eid == 2 && a->evalue.present == evalue_PR_INTEGER_0_255_
	       && a->evalue.choice.INTEGER_0_255_ == 7 && a->eflag && *a->eflag);
	for(i = 0; i < NSYN; i++) {
		Root_Both_t *b = round_trip(&asn_DEF_Root_Both, all_syntaxes[i], a, 0,
		                            0);
		assert(b->eid == 2 && b->evalue.choice.INTEGER_0_255_ == 7
		       && b->eflag && *b->eflag);
		ASN_STRUCT_FREE(asn_DEF_Root_Both, b);
	}
	/* Truncated input is refused, never a crash */
	for(i = 0; i < 3; i++) {
		asn_encode_to_new_buffer_result_t er = asn_encode_to_new_buffer(
		    0, all_syntaxes[i], &asn_DEF_Root_Both, a);
		assert(er.buffer && er.result.encoded > 0);
		prefixes_fail(&asn_DEF_Root_Both, all_syntaxes[i], er.buffer,
		              (size_t)er.result.encoded);
		free(er.buffer);
	}
	ASN_STRUCT_FREE(asn_DEF_Root_Both, a);
}

int
main(void) {
	check_ext_open();
	check_ext_open_x();
	check_ext_both();
	check_root_open();
	check_ext_three();
	check_root_both();
	return 0;
}
