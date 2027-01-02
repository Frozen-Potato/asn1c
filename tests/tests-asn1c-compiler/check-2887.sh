#!/bin/sh

# White space in a bstring or hstring and the spacing at a line end of a
# cstring have no significance (X.680 12.10, 12.12, 12.14.1): objects which
# differ only in that are one object. A space inside a cstring line is a
# character of it: two objects with one identifier are refused (X.681 9.7).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="${top_builddir}/asn1c/asn1c"
tests="${top_srcdir}/tests/tests-asn1c-compiler"

if ! "$asn1c" -S "${top_srcdir}/skeletons" -E -F \
	"$tests/2887-white-space-strings-OK.asn1" >/dev/null 2>&1; then
	echo "2887: refused"
	exit 1
fi
out=$("$asn1c" -S "${top_srcdir}/skeletons" -E -F \
	"$tests/2888-space-inside-cstring-SE.asn1" 2>&1 >/dev/null) && {
	echo "2888: accepted"
	exit 1
}
case "$out" in
*"two different objects"*) ;;
*) echo "2888: $out"; exit 1 ;;
esac
