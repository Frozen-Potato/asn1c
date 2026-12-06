#!/bin/sh

# Named numbers whose values differ by a multiple of 2^32 (or by more than an
# int holds) are distinct values (X.680 19.5, 20.2, 22.4): the module compiles.
# Equal values still clash. The checker used to compare the values by
# subtracting them and truncating the difference to an int.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
srcdir_t="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-named-values.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/ok" || exit 99
fail=0

# 1. The accepted module.
out=$(cd "$tmp/ok" && "$asn1c" -S "$skel" "$srcdir_t/240-int-named-diff-OK.asn1" 2>&1)
rc=$?
[ $rc = 0 ] || { echo "FAIL: 240 exited $rc"; echo "$out"; fail=1; }
echo "$out" | grep -q "Clash detected" && { echo "FAIL: 240 reports a clash"; fail=1; }
[ -f "$tmp/ok/Big.h" ] || { echo "FAIL: Big.h not written"; fail=1; }

# 1b. Values beyond 64 bits (the checker works on 128-bit numbers there).
mkdir "$tmp/wide" || exit 99
printf 'M DEFINITIONS ::= BEGIN\n  T ::= INTEGER { a(0), b(36893488147419103232), c(-18446744073709551616) }\nEND\n' > "$tmp/wide.asn1"
out=$(cd "$tmp/wide" && "$asn1c" -S "$skel" "$tmp/wide.asn1" 2>&1)
rc=$?
[ $rc = 0 ] || { echo "FAIL: wide values exited $rc"; echo "$out"; fail=1; }

# 2. Equal values still clash: INTEGER, BIT STRING, ENUMERATED.
n=0
for body in \
	'T ::= INTEGER { a(4294967296), b(4294967296) }' \
	'T ::= INTEGER { a(-9223372036854775808), b(-9223372036854775808) }' \
	'T ::= INTEGER { a(36893488147419103232), b(36893488147419103232) }' \
	'T ::= BIT STRING { a(4294967296), b(4294967296) }' \
	'T ::= ENUMERATED { a(4294967296), b(4294967296) }'
do
	n=$((n + 1))
	mkdir "$tmp/bad$n" || exit 99
	printf 'M DEFINITIONS ::= BEGIN\n  %s\nEND\n' "$body" > "$tmp/bad$n.asn1"
	out=$(cd "$tmp/bad$n" && "$asn1c" -S "$skel" "$tmp/bad$n.asn1" 2>&1)
	rc=$?
	[ $rc != 0 ] || { echo "FAIL: duplicate accepted: $body"; fail=1; }
done

[ $fail = 0 ] && echo "PASS: check-named-values"
exit $fail
