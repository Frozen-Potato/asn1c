/*
 * KNOWN-ISSUES row 679: the OER encoder of a BIT STRING writes the unused
 * bits as 0 (X.696 13.2.2, 13.3.3), and a value with a 1 bit beyond a fixed
 * size is not a value of the type: it fails, as in PER (13.2.4 removes only
 * 0 bits).
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <N12.h>
#include <U12.h>
#include <UX.h>
#include <UV.h>
#include <S.h>

static const struct {
	const asn_TYPE_descriptor_t *td;
	unsigned char bits[3];
	int size, unused;
	const char *oer; /* NULL: cannot be encoded */
} cases[] = {
	/* 16 and 13 bits, a 1 bit at position 12 or later */
	{&asn_DEF_N12, {0xe0, 0x0f}, 2, 0, 0},
	{&asn_DEF_U12, {0xe0, 0x0f}, 2, 0, 0},
	{&asn_DEF_N12, {0xe0, 0x08}, 2, 3, 0},
	{&asn_DEF_U12, {0xe0, 0x08}, 2, 3, 0},
	{&asn_DEF_N12, {0xe0, 0x08, 0}, 3, 0, 0},
	/* 0 bits beyond the size are removed (named bits) */
	{&asn_DEF_N12, {0xe0, 0x00}, 2, 0, "e000"},
	{&asn_DEF_N12, {0xe0, 0x00, 0}, 3, 0, "e000"},
	/* without named bits they are bits of the value (X.680 22.6, row 763) */
	{&asn_DEF_U12, {0xe0, 0x00}, 2, 0, 0},
	{&asn_DEF_U12, {0xe0, 0x00, 0}, 3, 0, 0},
	/* 12 bits with 1s in the unused bits */
	{&asn_DEF_N12, {0xe0, 0x0f}, 2, 4, "e000"},
	{&asn_DEF_U12, {0xe0, 0x0f}, 2, 4, "e000"},
	{&asn_DEF_U12, {0xe1, 0x2f}, 2, 4, "e120"},
	{&asn_DEF_UX, {0xe0, 0x0f}, 2, 4, "0304e000"},
	{&asn_DEF_UV, {0xe0, 0x0f}, 2, 4, "0304e000"},
	/* other lengths of an extensible size are values */
	{&asn_DEF_UX, {0xe0, 0x0f}, 2, 0, "0300e00f"},
};

static void
check(const asn_TYPE_descriptor_t *td, const void *st, const char *want) {
	unsigned char out[32];
	char hex[65] = "";
	asn_enc_rval_t er;
	ssize_t i;

	er = asn_encode_to_buffer(0, ATS_CANONICAL_OER, td, st, out, sizeof(out));
	for(i = 0; i < er.encoded; i++) sprintf(hex + 2 * i, "%02x", out[i]);
	if(want ? strcmp(hex, want) || er.encoded < 0 : er.encoded >= 0) {
		printf("%s: \"%s\", want \"%s\"\n", td->name, hex,
			   want ? want : "(failure)");
		assert(0);
	}
}

int
main(void) {
	unsigned char n[] = {0xe0, 0x0f}, u[] = {0xe0, 0x0f};
	size_t i;
	S_t s;

	for(i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
		unsigned char buf[3];
		BIT_STRING_t st;
		memset(&st, 0, sizeof(st));
		memcpy(buf, cases[i].bits, sizeof(buf));
		st.buf = buf;
		st.size = cases[i].size;
		st.bits_unused = cases[i].unused;
		printf("case %d\n", (int)i);
		check(cases[i].td, &st, cases[i].oer);
		assert(!memcmp(buf, cases[i].bits, sizeof(buf)));
	}

	memset(&s, 0, sizeof(s));
	s.n.buf = n, s.n.size = 2, s.n.bits_unused = 4;
	s.u.buf = u, s.u.size = 2, s.u.bits_unused = 4;
	check(&asn_DEF_S, &s, "e000e000");
	s.u.bits_unused = 0;
	check(&asn_DEF_S, &s, 0);
	return 0;
}
