#!/bin/sh

# INTEGER bounds near the 128-bit limits of the compiler must be parsed and
# fixed without looping (the range arithmetic used to compare the edges with
# the 64-bit limits and wrapped around until memory ran out), and the bounds
# must not be mangled in the generated code. See 201-int128-range-OK.asn1.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
src="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler/201-int128-range-OK.asn1"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-big-range.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# A regression shows up as an abort or a timeout rather than as a hang.
limit=""
command -v timeout >/dev/null 2>&1 && limit="timeout 60"

mkdir "$tmp/c"
(ulimit -v 4000000 2>/dev/null; cd "$tmp" && exec $limit "$asn1c" -S "$skel" -no-gen-OER -no-gen-PER -D c "$src" >out 2>err) || {
	echo "FAIL: asn1c"; cat "$tmp/err"; exit 1; }

for t in Top Bottom Wide Above; do
	[ -f "$tmp/c/$t.c" ] || { echo "FAIL: $t.c not generated"; fail=1; }
done

# The literals must be written once, as a whole, with the suffix at the end.
if grep -h '[0-9]U[0-9]' "$tmp"/c/*.c "$tmp"/c/*.h >/dev/null 2>&1; then
	echo "FAIL: a literal has a U suffix in the middle"
	fail=1
fi

[ $fail = 0 ] || exit 1
echo "OK"
