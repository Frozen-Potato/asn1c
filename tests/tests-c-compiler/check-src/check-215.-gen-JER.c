/*
 * JER of a SET with an open type member (see 215-set-open-type-OK.asn1 and
 * check-215.-gen-OER.-gen-PER.c): the open type is decoded after the other
 * members, so the object may name the open type before its id.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Field-Set.h>
#include <Field-Rev.h>

static const char set_jer[] =
	"{\"id\":2,\"crit\":\"ignore\",\"value\":7}";
static const char set_jer_swapped[] =
	"{\"value\":7,\"crit\":\"ignore\",\"id\":2}";
static const char set_jer_text[] =
	"{\"crit\":\"notify\",\"value\":\"hi\",\"id\":3}";
static const char set_jer_dup[] =
	"{\"value\":7,\"id\":2,\"crit\":\"ignore\",\"value\":8}";
static const char set_jer_noid[] =
	"{\"value\":7,\"crit\":\"ignore\"}";
static const char set_jer_badid[] =
	"{\"value\":7,\"crit\":\"ignore\",\"id\":9}";
static const char rev_jer[] =
	"{\"rvalue\":7,\"rcrit\":\"ignore\",\"rid\":2}";

static void *
decode(asn_TYPE_descriptor_t *td, const char *json, int ok) {
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, ATS_JER, td, &st, json, strlen(json));
	if(ok) {
		if(rv.code != RC_OK) {
			fprintf(stderr, "%s: %s\n", td->name, json);
			assert(0);
		}
		return st;
	}
	assert(rv.code != RC_OK);
	ASN_STRUCT_FREE(*td, st);
	return 0;
}

int
main(void) {
	asn_TYPE_descriptor_t *td = &asn_DEF_Field_Set;
	Field_Set_t *s;
	Field_Rev_t *r;
	asn_encode_to_new_buffer_result_t er;
	char err[100];
	size_t errlen;

	s = (Field_Set_t *)decode(td, set_jer, 1);
	assert(s->id == 2 && s->crit == Crit_ignore
	       && s->value.present == value_PR_INTEGER_0_255_
	       && s->value.choice.INTEGER_0_255_ == 7);
	er = asn_encode_to_new_buffer(0, ATS_JER_MINIFIED, td, s);
	assert(er.buffer && (size_t)er.result.encoded == strlen(set_jer));
	assert(memcmp(er.buffer, set_jer, strlen(set_jer)) == 0);
	free(er.buffer);
	ASN_STRUCT_FREE(*td, s);

	/* the open type before its id */
	s = (Field_Set_t *)decode(td, set_jer_swapped, 1);
	assert(s->id == 2 && s->crit == Crit_ignore
	       && s->value.present == value_PR_INTEGER_0_255_
	       && s->value.choice.INTEGER_0_255_ == 7);
	errlen = sizeof(err);
	assert(asn_check_constraints(td, s, err, &errlen) == 0);
	ASN_STRUCT_FREE(*td, s);

	s = (Field_Set_t *)decode(td, set_jer_text, 1);
	assert(s->id == 3 && s->value.present == value_PR_UTF8String_SIZE_0_8_
	       && s->value.choice.UTF8String_SIZE_0_8_.size == 2
	       && memcmp(s->value.choice.UTF8String_SIZE_0_8_.buf, "hi", 2) == 0);
	ASN_STRUCT_FREE(*td, s);

	decode(td, set_jer_dup, 0);
	decode(td, set_jer_noid, 0);
	decode(td, set_jer_badid, 0);

	r = (Field_Rev_t *)decode(&asn_DEF_Field_Rev, rev_jer, 1);
	assert(r->rid == 2 && r->rvalue.present == rvalue_PR_INTEGER_0_255_
	       && r->rvalue.choice.INTEGER_0_255_ == 7);
	ASN_STRUCT_FREE(asn_DEF_Field_Rev, r);
	return 0;
}
