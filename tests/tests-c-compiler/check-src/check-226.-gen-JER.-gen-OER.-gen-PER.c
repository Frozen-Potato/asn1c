/*
 * A SET open type that is an extension addition, in every codec (see
 * 226-set-open-ext-OK.asn1), the order of the members of a JER object, and
 * a [[ ]] group that holds an open type and its identifier.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Ext-Open.h>
#include <Ext-Both.h>
#include <Root-Open.h>
#include <Ext-Three.h>
#include <Grp-Pair.h>
#include <Shape.h>

static void
decode_ok(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax, void **st,
          const void *buf, size_t len) {
	asn_dec_rval_t rv;
	*st = 0;
	rv = asn_decode(0, syntax, td, st, buf, len);
	if(rv.code != RC_OK) {
		fprintf(stderr, "%s: decoder failed (syntax %d)\n", td->name,
		        (int)syntax);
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

static const enum asn_transfer_syntax all_syntaxes[] = {
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
	ATS_DER, ATS_JER_MINIFIED
};
#define NSYN (sizeof(all_syntaxes) / sizeof(all_syntaxes[0]))

static void
check_ext_open(void) {
	/* Ext-Open ::= SET { aid, ..., avalue }: the value is an addition. */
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
	const char *swapped = "{\"avalue\":7,\"aid\":2}";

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

	/* The object members in the other order (X.697 puts no order) */
	decode_ok(&asn_DEF_Ext_Open, ATS_JER, (void **)&a, swapped,
	          strlen(swapped));
	assert(a->aid == 2 && a->avalue->choice.INTEGER_0_255_ == 7);
	ASN_STRUCT_FREE(asn_DEF_Ext_Open, a);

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

	/* Without the addition; with an id the set does not know */
	json = "{\"aid\":1}";
	decode_ok(&asn_DEF_Ext_Open, ATS_JER, (void **)&a, json, strlen(json));
	assert(a->aid == 1 && a->avalue == 0);
	for(i = 0; i < NSYN; i++) {
		b = round_trip(&asn_DEF_Ext_Open, all_syntaxes[i], a, 0, 0);
		assert(b->aid == 1 && b->avalue == 0);
		ASN_STRUCT_FREE(asn_DEF_Ext_Open, b);
	}
	ASN_STRUCT_FREE(asn_DEF_Ext_Open, a);
	json = "{\"aid\":9,\"avalue\":7}";
	assert(decode_fails(&asn_DEF_Ext_Open, ATS_JER, json, strlen(json)));
}

static void
check_ext_both(void) {
	/* Ext-Both ::= SET { bx, ..., bvalue, bid }: the open type comes
	 * before its identifier, both are additions. */
	static const char *json[] = {
		"{\"bx\":true,\"bvalue\":7,\"bid\":2}",
		"{\"bid\":2,\"bx\":true,\"bvalue\":7}",
	};
	size_t i, j;

	for(j = 0; j < 2; j++) {
		Ext_Both_t *a;
		decode_ok(&asn_DEF_Ext_Both, ATS_JER, (void **)&a, json[j],
		          strlen(json[j]));
		assert(a->bx && a->bid && *a->bid == 2 && a->bvalue
		       && a->bvalue->present == bvalue_PR_INTEGER_0_255_
		       && a->bvalue->choice.INTEGER_0_255_ == 7);
		for(i = 0; i < NSYN; i++) {
			Ext_Both_t *b = round_trip(&asn_DEF_Ext_Both, all_syntaxes[i],
			                           a, 0, 0);
			assert(b->bx && b->bid && *b->bid == 2 && b->bvalue
			       && b->bvalue->choice.INTEGER_0_255_ == 7);
			ASN_STRUCT_FREE(asn_DEF_Ext_Both, b);
		}
		ASN_STRUCT_FREE(asn_DEF_Ext_Both, a);
	}
}

static void
check_root_open(void) {
	/* Root-Open ::= SET { cvalue, ..., cid }: a root open type whose
	 * identifier is an addition. */
	const char *json = "{\"cid\":3,\"cvalue\":\"abc\"}";
	Root_Open_t *a;
	size_t i;

	decode_ok(&asn_DEF_Root_Open, ATS_JER, (void **)&a, json, strlen(json));
	assert(a->cid && *a->cid == 3
	       && a->cvalue.present == cvalue_PR_UTF8String_SIZE_0_8_
	       && a->cvalue.choice.UTF8String_SIZE_0_8_.size == 3);
	for(i = 0; i < NSYN; i++) {
		Root_Open_t *b = round_trip(&asn_DEF_Root_Open, all_syntaxes[i], a,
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

/*
 * A SET whose extension group [[ ]] holds an open type and its identifier.
 * asn1c does not generate that, so the descriptor of Shape is copied and its
 * group is given the type of the SEQUENCE Grp-Pair.
 */
static void
check_group(void) {
	asn_TYPE_member_t members[2];
	asn_TYPE_descriptor_t td;
	static const char *good[] = {
		"{\"sa\":1,\"gid\":2,\"gvalue\":7}",
		"{\"sa\":1,\"gvalue\":7,\"gid\":2}",
		"{\"gvalue\":7,\"sa\":1,\"gid\":2}",
		"{\"gvalue\":7,\"gid\":2,\"sa\":1}",
	};
	static const char *bad[] = {
		"{\"sa\":1,\"gvalue\":7}",              /* no identifier */
		"{\"sa\":1,\"gvalue\":7,\"gid\":9}",    /* no such object */
		"{\"sa\":1,\"gvalue\":7,\"gid\":2,\"gvalue\":7}", /* twice */
		"{\"sa\":1,\"gid\":2}",                 /* no value */
	};
	size_t i;

	assert(asn_DEF_Shape.elements_count == 2);
	memcpy(members, asn_DEF_Shape.elements, sizeof(members));
	assert(members[1].flags & ATF_EXTENSION_GROUP);
	members[1].type = &asn_DEF_Grp_Pair;
	td = asn_DEF_Shape;
	td.elements = members;

	for(i = 0; i < sizeof(good) / sizeof(good[0]); i++) {
		Shape_t *s = 0;
		Grp_Pair_t *g;
		decode_ok(&td, ATS_JER, (void **)&s, good[i], strlen(good[i]));
		g = *(Grp_Pair_t **)((char *)s + members[1].memb_offset);
		assert(s->sa == 1 && g && g->gid == 2
		       && g->gvalue.present == gvalue_PR_INTEGER_0_255_
		       && g->gvalue.choice.INTEGER_0_255_ == 7);
		ASN_STRUCT_FREE(td, s);
	}
	for(i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
		assert(decode_fails(&td, ATS_JER, bad[i], strlen(bad[i])));
}

int
main(void) {
	check_ext_open();
	check_ext_both();
	check_root_open();
	check_ext_three();
	check_group();
	return 0;
}
