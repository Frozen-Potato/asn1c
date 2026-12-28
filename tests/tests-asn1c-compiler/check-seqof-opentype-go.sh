#!/bin/sh

# SEQUENCE OF TYPE-IDENTIFIER.&Type (KNOWN-ISSUES rows 359, 883): nothing
# selects the type of an element, the Go backend keeps each as its encoding
# (rt.OpenTypeRaw). It was refused before.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
src="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"

d="$(pwd)/.seqof-opentype-go.tmp"
mkdir -p "$d/c" "$d/gout" || exit 99
fail=0

out=$(cd "$d/c" && "$asn1c" -S "$skel" -D "$d/c" -Fgo="$d/gout" \
	"$src/506-seqof-opentype-OK.asn1" 2>&1)
rc=$?
[ $rc = 0 ] || { echo "FAIL: expected exit 0, got $rc"; echo "$out"; fail=1; }
echo "$out" | grep -qF "conv: unresolved" && {
	echo "FAIL: internal conv: unresolved message leaked"; echo "$out"; fail=1; }
test -f "$d/c/U.c" || { echo "FAIL: no C output"; fail=1; }
grep -rqF "rt.OpenTypeRaw" "$d/gout" || {
	echo "FAIL: the elements are not rt.OpenTypeRaw"; fail=1; }

[ $fail = 0 ] || exit 1
echo PASS
