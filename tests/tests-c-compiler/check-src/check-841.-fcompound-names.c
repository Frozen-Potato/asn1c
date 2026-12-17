#undef NDEBUG
#include <assert.h>
#include <string.h>
#include <Rec.h>

/*
 * A parameterized value of another module (X.683 9.2): its body is read in the
 * module of the assignment, its actual parameters in the module that uses it.
 * PvDecl has kint 5 and kstr "dk", PvUse has kint 99 and kstr "uk".
 */

static void
check_string_default(const asn_TYPE_member_t *member, const char *expect) {
	void *value = NULL;
	const UTF8String_t *s;
	assert(member->default_value_set(&value) == 0);
	s = value;
	assert(s && s->size == strlen(expect)
	       && memcmp(s->buf, expect, s->size) == 0);
	assert(member->default_value_cmp(value) == 0);
	ASN_STRUCT_FREE(*member->type, value);
}

int
main(void) {
	/* s2{kstr} = { kstr of PvDecl, kstr of PvUse } */
	check_string_default(&asn_DEF_Rec.elements[1], "dkuk");
	/* s3{kstr} = { x, s2{x} } */
	check_string_default(&asn_DEF_Rec.elements[2], "ukdkuk");

	return 0;
}
