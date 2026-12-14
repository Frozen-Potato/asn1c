#!/bin/sh

# Value set reference as actual parameter (X.683 9.5, 9.6):
# - no spurious "Parameterized type S expected" warning
# - out-of-governor FATAL names the parameterized type ("F"), not "S".

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
src="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"

d="$(pwd)/.valueset-param-ref.tmp"
mkdir -p "$d/ok" "$d/se" "$d/gout" || exit 99
fail=0

out=$(cd "$d/ok" && "$asn1c" -S "$skel" -D "$d/ok" -Fgo="$d/gout" \
	"$src/505-valueset-param-ref-OK.asn1" 2>&1)
rc=$?
[ $rc = 0 ] || { echo "FAIL: 505-OK exit $rc"; echo "$out"; fail=1; }
echo "$out" | grep -q 'WARNING' && {
	echo "FAIL: spurious warning on 505-OK"; echo "$out"; fail=1; }

out=$(cd "$d/se" && "$asn1c" -S "$skel" -D "$d/se" \
	"$src/505b-valueset-param-ref-SE.asn1" 2>&1)
rc=$?
[ $rc != 0 ] && [ $rc -lt 128 ] || {
	echo "FAIL: 505b-SE exit $rc"; echo "$out"; fail=1; }
echo "$out" | grep -q 'WARNING' && {
	echo "FAIL: spurious warning on 505b-SE"; echo "$out"; fail=1; }
echo "$out" | grep -qF 'for "VS" of "F"' || {
	echo "FAIL: 505b-SE missing 'for \"VS\" of \"F\"'"; echo "$out"; fail=1; }

[ $fail = 0 ] || exit 1
echo PASS
