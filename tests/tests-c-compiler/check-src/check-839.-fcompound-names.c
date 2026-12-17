#undef NDEBUG
#include <assert.h>
#include <string.h>
#include <Rec.h>
#include <Name.h>
#include <Short.h>
#include <T.h>

/* ParameterizedValueAssignment (X.683 8.2) and its instances (X.683 9.2). */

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

static int
check_string(const asn_TYPE_descriptor_t *td, const char *text) {
	UTF8String_t s;
	char errbuf[128];
	size_t errlen = sizeof(errbuf);
	memset(&s, 0, sizeof(s));
	s.buf = (uint8_t *)(uintptr_t)text;
	s.size = strlen(text);
	return asn_check_constraints(td, &s, errbuf, &errlen);
}

static int
check_t(asn_int_t id, const char *v) {
	T_t t;
	char errbuf[128];
	size_t errlen = sizeof(errbuf);
	memset(&t, 0, sizeof(t));
	t.id = id;
	t.v.buf = (uint8_t *)(uintptr_t)v;
	t.v.size = strlen(v);
	return asn_check_constraints(&asn_DEF_T, &t, errbuf, &errlen);
}

int
main(void) {
	check_string_default(&asn_DEF_Rec.elements[1], "hi");
	check_string_default(&asn_DEF_Rec.elements[2], "xy");

	/* FROM ("a" | p{"b"}) */
	assert(check_string(&asn_DEF_Name, "ab") == 0);
	assert(check_string(&asn_DEF_Name, "abc") != 0);
	/* ("a" | p{"bc"}) */
	assert(check_string(&asn_DEF_Short, "a") == 0);
	assert(check_string(&asn_DEF_Short, "bc") == 0);
	assert(check_string(&asn_DEF_Short, "b") != 0);

	/* the objects: ID 1 V p{"q"}, ID 2 V p{"r"}, obj{7, p{"o"}} */
	assert(check_t(1, "q") == 0);
	assert(check_t(2, "r") == 0);
	assert(check_t(7, "o") == 0);
	assert(check_t(7, "q") != 0);
	assert(check_t(3, "q") != 0);
	return 0;
}
