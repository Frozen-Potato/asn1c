#!/bin/sh

# X.696 #10.2: the OER encoding of a constrained INTEGER is of a fixed number
# of octets only if the bounds fit into 1, 2, 4 or 8 octets. A range that
# needs more than 64 bits is length-prefixed ({ 0, 1 } in the generated
# constraint table). Only the tables are checked here: see
# 198-oer-width-above64-OK.asn1.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
src="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler/198-oer-width-above64-OK.asn1"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-oer-width.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

(cd "$tmp" && mkdir c && "$asn1c" -S "$skel" -gen-OER -no-gen-PER -D c "$src" >out 2>err) || {
	echo "FAIL: asn1c"; cat "$tmp/err"; exit 1; }

expect() {
	row=$(grep -m1 '^	{ [0-9]*, [01] }' "$tmp/c/$1.c" | sed -e 's/^[[:space:]]*//' -e 's/[[:space:]]*\/\*.*//')
	if [ "$row" != "$2" ]; then
		echo "FAIL: $1: got \"$row\", expected \"$2\""
		fail=1
	fi
}

expect W1 "{ 1, 1 }"
expect W2 "{ 2, 1 }"
expect W4 "{ 4, 1 }"
expect W8a "{ 8, 1 }"
expect W8b "{ 8, 1 }"
expect W8c "{ 8, 1 }"
for t in V1 V2 V3 V4 V5 V6; do
	expect $t "{ 0, 1 }"
done
expect N8 "{ 8, 0 }"
expect N0a "{ 0, 0 }"
expect N0b "{ 0, 0 }"

[ $fail = 0 ] || exit 1
echo "OK"
