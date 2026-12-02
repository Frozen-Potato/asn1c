#!/bin/sh

# Constants outside the 32-bit range (PER bounds, value comparisons, DEFAULT
# and ENUMERATED values, SIZE bounds) are written as int64_t/uint64_t
# constants, so the generated C does not depend on the width of long: it has
# no guard that stops the build where long is 32 bits (Windows LLP64), and
# it works there. This generates 196-long-guard-OK.asn1, checks that no
# guard (LONG_MAX, LONG_MIN, #error) is written, compiles the result with
# warnings as errors and runs a driver on the wide values: the constraint
# check accepts the bounds and refuses the values next to them (including
# the one a 32-bit truncation of a bound would admit), and the values
# survive DER, UPER, APER and OER round trips. On Windows this is the test
# of the LLP64 claim.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
src="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler/196-long-guard-OK.asn1"
# $cc may carry flags (e.g. "clang -std=gnu23"): use it unquoted.
cc="${CC:-gcc}"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-long-guard.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT

types="Narrow WrapsToRange Above32 Below32 Huge Unsigned64 Dflt Enum Sz"

mkdir "$tmp/c" || exit 99
(cd "$tmp/c" && "$asn1c" -S "$skel" -gen-PER -gen-OER -fcompound-names "$src" >../gen.log 2>&1) || {
	echo "FAIL: asn1c"; cat "$tmp/gen.log"; exit 1; }

for t in $types; do
	[ -f "$tmp/c/$t.c" ] || { echo "FAIL: no $t.c"; exit 1; }
	if grep -q 'LONG_M\|#error\|64-bit long' "$tmp/c/$t.c"; then
		echo "FAIL: $t.c has a guard"; exit 1
	fi
	(cd "$tmp/c" && $cc -std=gnu99 -Wall -Wextra -Werror -Wno-unused-parameter -I. -c -o /dev/null "$t.c") \
		>"$tmp/cc.log" 2>&1 || {
		echo "FAIL: $t.c does not compile cleanly"; cat "$tmp/cc.log"; exit 1; }
done

cat > "$tmp/c/driver.c" <<'EOF_C'
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <asn_application.h>
#include <Narrow.h>
#include <WrapsToRange.h>
#include <Above32.h>
#include <Below32.h>
#include <Huge.h>
#include <Unsigned64.h>
#include <Dflt.h>
#include <Enum.h>
#include <Sz.h>

static const enum asn_transfer_syntax syn[] = {
	ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER };
static const char *const sn[] = { "der", "uper", "aper", "oer" };
#define	NSYN	(sizeof(syn) / sizeof(syn[0]))

static int failures;

static void
fail(const char *name, const char *what) {
	printf("%s: %s: FAIL\n", name, what);
	failures++;
}

static int
valid(const asn_TYPE_descriptor_t *td, const void *obj) {
	char err[128];
	size_t el = sizeof(err);
	return asn_check_constraints(td, obj, err, &el) == 0;
}

/* Encode, decode and compare the value, which the type must hold. */
static void
round_trips(const asn_TYPE_descriptor_t *td, const void *obj, const char *name,
            int (*same)(const void *, const void *)) {
	size_t i;
	for(i = 0; i < NSYN; i++) {
		uint8_t buf[256];
		asn_enc_rval_t er;
		asn_dec_rval_t dr;
		void *back = 0;
		er = asn_encode_to_buffer(0, syn[i], td, obj, buf, sizeof(buf));
		if(er.encoded < 0) { fail(name, sn[i]); continue; }
		dr = asn_decode(0, syn[i], td, &back, buf, (size_t)er.encoded);
		if(dr.code != RC_OK || !back || !same(obj, back))
			fail(name, sn[i]);
		if(back) ASN_STRUCT_FREE(*td, back);
	}
}

static int
same_int(const void *a, const void *b) {
	int64_t x, y;
	return asn_INTEGER2int64(a, &x) == 0 && asn_INTEGER2int64(b, &y) == 0
	       && x == y;
}

static int
same_uint(const void *a, const void *b) {
	uint64_t x, y;
	return asn_INTEGER2uint64(a, &x) == 0 && asn_INTEGER2uint64(b, &y) == 0
	       && x == y;
}

/* An INTEGER_t holding v: is it valid, and does it round trip */
static void
check_int(const asn_TYPE_descriptor_t *td, const char *tn, int64_t v, int want) {
	INTEGER_t i;
	char name[96];
	memset(&i, 0, sizeof(i));
	snprintf(name, sizeof(name), "%s %lld", tn, (long long)v);
	if(asn_int642INTEGER(&i, v)) { fail(name, "set"); return; }
	if(valid(td, &i) != want) fail(name, want ? "refused" : "accepted");
	else {
		if(want) round_trips(td, &i, name, same_int);
		printf("%s: %s\n", name, want ? "valid" : "invalid");
	}
	ASN_STRUCT_RESET(*td, &i);
}

static void
check_uint(const asn_TYPE_descriptor_t *td, const char *tn, uint64_t v, int want) {
	INTEGER_t i;
	char name[96];
	memset(&i, 0, sizeof(i));
	snprintf(name, sizeof(name), "%s %llu", tn, (unsigned long long)v);
	if(asn_uint642INTEGER(&i, v)) { fail(name, "set"); return; }
	if(valid(td, &i) != want) fail(name, want ? "refused" : "accepted");
	else {
		if(want) round_trips(td, &i, name, same_uint);
		printf("%s: %s\n", name, want ? "valid" : "invalid");
	}
	ASN_STRUCT_RESET(*td, &i);
}

static int
same_dflt(const void *a, const void *b) {
	const Dflt_t *x = a, *y = b;
	return x->v && y->v && *x->v == *y->v && x->w && y->w && *x->w == *y->w;
}

static int
same_octets(const void *a, const void *b) {
	const OCTET_STRING_t *x = a, *y = b;
	return x->size == y->size && memcmp(x->buf, y->buf, x->size) == 0;
}

int
main(void) {
	int64_t i;

	/* Narrow: the 32-bit bounds, DEFAULTs and ENUMERATED value */
	{
		Narrow_t n;
		memset(&n, 0, sizeof(n));
		n.signed32 = INT32_MIN;
		n.unsigned32 = UINT32_MAX;
		n.e = INT32_MAX;
		if(!valid(&asn_DEF_Narrow, &n)) fail("Narrow", "refused");
		else printf("Narrow: valid\n");
		n.signed32 = (int64_t)INT32_MIN - 1;
		if(valid(&asn_DEF_Narrow, &n)) fail("Narrow", "accepted");
		else printf("Narrow: invalid\n");
	}

	/* The bounds of a 32-bit truncation (1294967296..1294967306) */
	check_int(&asn_DEF_WrapsToRange, "WrapsToRange", -3000000000LL, 1);
	check_int(&asn_DEF_WrapsToRange, "WrapsToRange", -2999999990LL, 1);
	check_int(&asn_DEF_WrapsToRange, "WrapsToRange", -2999999995LL, 1);
	check_int(&asn_DEF_WrapsToRange, "WrapsToRange", 1294967296LL, 0);
	check_int(&asn_DEF_WrapsToRange, "WrapsToRange", 1294967300LL, 0);
	check_int(&asn_DEF_WrapsToRange, "WrapsToRange", -3000000001LL, 0);
	check_int(&asn_DEF_WrapsToRange, "WrapsToRange", -2999999989LL, 0);

	check_int(&asn_DEF_Above32, "Above32", 0, 1);
	check_int(&asn_DEF_Above32, "Above32", 4294967296LL, 1);
	check_int(&asn_DEF_Above32, "Above32", 5000000000LL, 1);
	check_int(&asn_DEF_Above32, "Above32", 5000000001LL, 0);
	check_int(&asn_DEF_Above32, "Above32", -1, 0);

	check_int(&asn_DEF_Below32, "Below32", -4000000001LL, 1);
	check_int(&asn_DEF_Below32, "Below32", 5, 1);
	check_int(&asn_DEF_Below32, "Below32", -4000000002LL, 0);
	check_int(&asn_DEF_Below32, "Below32", 6, 0);

	check_int(&asn_DEF_Huge, "Huge", 0, 1);
	check_int(&asn_DEF_Huge, "Huge", INT64_MAX, 1);
	check_int(&asn_DEF_Huge, "Huge", -1, 0);

	check_uint(&asn_DEF_Unsigned64, "Unsigned64", 0, 1);
	check_uint(&asn_DEF_Unsigned64, "Unsigned64", UINT64_C(1) << 63, 1);
	check_uint(&asn_DEF_Unsigned64, "Unsigned64", UINT64_MAX, 1);
	check_int(&asn_DEF_Unsigned64, "Unsigned64", -1, 0);

	/* DEFAULT 5000000000 is installed when the member is absent */
	{
		Dflt_t *d = calloc(1, sizeof(*d));
		int64_t w = 7000000000LL;
		uint8_t buf[64];
		asn_enc_rval_t er;
		asn_dec_rval_t dr;
		Dflt_t *back = 0;
		size_t k;

		for(k = 0; k < 2; k++) {
			er = asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER,
			                          &asn_DEF_Dflt, d, buf, sizeof(buf));
			dr = asn_decode(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_Dflt,
			                (void **)&back, buf, er.encoded > 0 ? (size_t)(er.encoded + 7) / 8 : 0);
			if(er.encoded < 0 || dr.code != RC_OK || !back || !back->v
			   || !back->w || *back->v != 5 || *back->w != 5000000000LL)
				fail("Dflt absent", "default");
			else
				printf("Dflt %s: DEFAULT %lld\n", k ? "explicit equal" : "absent",
				       (long long)*back->w);
			if(back) ASN_STRUCT_FREE(asn_DEF_Dflt, back);
			back = 0;
			if(k == 0) {	/* the same value given explicitly */
				d->w = calloc(1, sizeof(*d->w));
				*d->w = 5000000000LL;
			}
		}
		*d->w = w;
		d->v = calloc(1, sizeof(*d->v));
		*d->v = 6;
		if(!valid(&asn_DEF_Dflt, d)) fail("Dflt 7000000000", "refused");
		else {
			round_trips(&asn_DEF_Dflt, d, "Dflt 7000000000", same_dflt);
			printf("Dflt 7000000000: valid\n");
		}
		ASN_STRUCT_FREE(asn_DEF_Dflt, d);
	}

	/* ENUMERATED { a(0), b(5000000000) } */
	for(i = 0; i < 2; i++) {
		ENUMERATED_t e;
		char name[32];
		int64_t v = i ? 5000000000LL : 0;
		memset(&e, 0, sizeof(e));
		snprintf(name, sizeof(name), "Enum %lld", (long long)v);
		if(asn_int642INTEGER(&e, v)) { fail(name, "set"); continue; }
		round_trips(&asn_DEF_Enum, &e, name, same_int);
		printf("%s: round trips\n", name);
		ASN_STRUCT_RESET(asn_DEF_Enum, &e);
	}

	/* OCTET STRING (SIZE(0..5000000000)) */
	{
		OCTET_STRING_t s;
		memset(&s, 0, sizeof(s));
		if(OCTET_STRING_fromBuf(&s, "abc", 3)) fail("Sz", "set");
		else {
			if(!valid(&asn_DEF_Sz, &s)) fail("Sz 3", "refused");
			else {
				round_trips(&asn_DEF_Sz, &s, "Sz 3", same_octets);
				printf("Sz 3: valid\n");
			}
		}
		ASN_STRUCT_RESET(asn_DEF_Sz, &s);
	}

	return failures ? 1 : 0;
}
EOF_C

san=""
echo 'int main(void) { return 0; }' > "$tmp/probe.c"
if $cc -fsanitize=undefined -o "$tmp/probe" "$tmp/probe.c" >/dev/null 2>&1; then
	san="-fsanitize=undefined -fno-sanitize-recover=undefined"
fi

srcs=$(cd "$tmp/c" && ls *.c | grep -v '^converter-example' | grep -v '^pdu_collection')
(cd "$tmp/c" && $cc -std=gnu99 -w -O1 $san -I. -o ../driver $srcs -lm) >"$tmp/cc.log" 2>&1 || {
	echo "FAIL: cannot build the driver"; cat "$tmp/cc.log"; exit 1; }

"$tmp/driver" > "$tmp/actual.raw" 2>"$tmp/stderr"
rc=$?
# Windows (MSYS2) writes CRLF line ends.
tr -d '\r' < "$tmp/actual.raw" > "$tmp/actual"
[ -s "$tmp/stderr" ] && { echo "FAIL: driver diagnostics"; cat "$tmp/stderr"; exit 1; }
[ $rc -eq 0 ] || { echo "FAIL: driver"; cat "$tmp/actual"; exit 1; }

cat > "$tmp/expected" <<'EOF_EXP'
Narrow: valid
Narrow: invalid
WrapsToRange -3000000000: valid
WrapsToRange -2999999990: valid
WrapsToRange -2999999995: valid
WrapsToRange 1294967296: invalid
WrapsToRange 1294967300: invalid
WrapsToRange -3000000001: invalid
WrapsToRange -2999999989: invalid
Above32 0: valid
Above32 4294967296: valid
Above32 5000000000: valid
Above32 5000000001: invalid
Above32 -1: invalid
Below32 -4000000001: valid
Below32 5: valid
Below32 -4000000002: invalid
Below32 6: invalid
Huge 0: valid
Huge 9223372036854775807: valid
Huge -1: invalid
Unsigned64 0: valid
Unsigned64 9223372036854775808: valid
Unsigned64 18446744073709551615: valid
Unsigned64 -1: invalid
Dflt absent: DEFAULT 5000000000
Dflt explicit equal: DEFAULT 5000000000
Dflt 7000000000: valid
Enum 0: round trips
Enum 5000000000: round trips
Sz 3: valid
EOF_EXP
diff "$tmp/expected" "$tmp/actual" >"$tmp/diff" || {
	echo "FAIL: unexpected output (expected < > actual)"; cat "$tmp/diff"; exit 1; }
echo PASS
