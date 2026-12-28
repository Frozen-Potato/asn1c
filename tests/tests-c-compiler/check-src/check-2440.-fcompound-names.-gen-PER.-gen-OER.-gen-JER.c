/*
 * 2440: parameterized objects and object sets (X.683). The octets are those
 * of the module written without parameters: the names and the tagging default
 * of the template's module (IMPLICIT) hold in its body, those of the other
 * (EXPLICIT) in the actual parameters (X.683 9.8).
 */
#undef NDEBUG
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <asn_application.h>
#include <A.h>
#include <B.h>

#define V(...) (const uint8_t[]){__VA_ARGS__}, sizeof((uint8_t[]){__VA_ARGS__})

static void
check(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
		const uint8_t *in, size_t len) {
	uint8_t out[100];
	void *st = 0;
	asn_dec_rval_t d = asn_decode(0, syntax, td, &st, in, len);
	asn_enc_rval_t e;

	assert(d.code == RC_OK && d.consumed == len);
	assert(asn_check_constraints(td, st, 0, 0) == 0);
	e = asn_encode_to_buffer(0, syntax, td, st, out, sizeof(out));
	assert(e.encoded == (ssize_t)len);
	assert(!memcmp(in, out, len));
	ASN_STRUCT_FREE(*td, st);
}

static void
refused(const asn_TYPE_descriptor_t *td, const uint8_t *in, size_t len) {
	void *st = 0;
	asn_dec_rval_t d = asn_decode(0, ATS_BER, td, &st, in, len);

	assert(d.code != RC_OK || asn_check_constraints(td, st, 0, 0) != 0);
	ASN_STRUCT_FREE(*td, st);
}

#define BER(...) check(&asn_DEF_A, ATS_DER, V(__VA_ARGS__)); \
	check(&asn_DEF_B, ATS_DER, V(__VA_ARGS__))
#define UPER(...) check(&asn_DEF_A, ATS_UNALIGNED_BASIC_PER, V(__VA_ARGS__))

int main(void) {
	/* a type parameter: BOOLEAN */
	BER(0x30, 6, 2, 1, 1, 1, 1, 0xff);
	/* "[5] INTEGER" written where tags are explicit */
	BER(0x30, 8, 2, 1, 2, 0xa5, 3, 2, 1, 7);
	/* "[0] Ty": a tag on a dummy reference is explicit (X.680 31.2.7) */
	BER(0x30, 8, 2, 1, 3, 0xa0, 3, 1, 1, 0xff);
	/* Foo and ob of the template's module, "[1]" implicit there */
	BER(0x30, 14, 2, 1, 4, 0x30, 9, 1, 1, 0xff, 0x81, 1, 7, 1, 1, 0);
	/* "[1] Foo" of the actual: explicit, and Foo is NULL */
	BER(0x30, 9, 2, 1, 5, 0x30, 4, 0xa1, 2, 5, 0);
	/* "o.&T" of the actual object: INTEGER (0..7) */
	BER(0x30, 6, 2, 1, 6, 2, 1, 5);
	/* an object set dummy in an inline type */
	BER(0x30, 8, 2, 1, 7, 0x30, 3, 2, 1, 2);
	/* a dummy passed on */
	BER(0x30, 5, 2, 1, 8, 5, 0);
	/* "pn{n}" in a parameterized object set */
	BER(0x30, 6, 2, 1, 9, 1, 1, 0xff);
	/* "SEQUENCE OF Ty", the actual Foo of this module */
	BER(0x30, 7, 2, 1, 10, 0x30, 2, 5, 0);
	/* a value set parameter */
	BER(0x30, 6, 2, 1, 11, 2, 1, 6);
	/* a class parameter */
	BER(0x30, 8, 2, 1, 12, 0x30, 3, 2, 1, 5);

	/* a type written in the template's module: "[1]" implicit there */
	BER(0x30, 11, 2, 1, 14, 0x30, 6, 0x81, 1, 0xff, 0x0a, 1, 1);
	/* automatic tags: [0] implicit, [1] explicit on the dummy */
	BER(0x30, 13, 2, 1, 15, 0x30, 8, 0x80, 1, 7, 0xa1, 3, 1, 1, 0xff);

	UPER(1, 1, 1, 0x80);
	UPER(1, 6, 1, 0xa0);	/* INTEGER (0..7), 5 */
	UPER(1, 11, 1, 0x40);	/* INTEGER (4..9), 6 */

	/* outside of the set {S1} and of the value set {4..9} */
	refused(&asn_DEF_A, V(0x30, 8, 2, 1, 7, 0x30, 3, 2, 1, 3));
	refused(&asn_DEF_A, V(0x30, 6, 2, 1, 11, 2, 1, 3));
	/* the tag of the wrong default */
	refused(&asn_DEF_A, V(0x30, 6, 2, 1, 2, 0x85, 1, 7));

	return 0;
}
