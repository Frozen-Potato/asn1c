#!/bin/sh

# SEQUENCE OF TYPE-IDENTIFIER.&Type (KNOWN-ISSUES row 359):
# Go backend refuses it early with the clear open-type message (exit 70)
# instead of "conv: unresolved seqof elem", and restores C output.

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
[ $rc = 70 ] || { echo "FAIL: expected exit 70, got $rc"; echo "$out"; fail=1; }
echo "$out" | grep -qF "asn1cgo: open type element of U: the member its component relation constraint names is not a member of the SEQUENCE or SET" || {
	echo "FAIL: missing clear open type element message"; echo "$out"; fail=1; }
echo "$out" | grep -qF "conv: unresolved" && {
	echo "FAIL: internal conv: unresolved message leaked"; echo "$out"; fail=1; }
test -f "$d/c/U.c" && { echo "FAIL: C output not restored"; fail=1; }

[ $fail = 0 ] || exit 1
echo PASS
