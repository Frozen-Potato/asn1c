#!/bin/sh

# A CHOICE which is an alternative of itself with no tag on the way has no
# distinct tags (X.680 29.3): an error, not a crash. Recursive types with
# distinct tags compile.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="${top_builddir}/asn1c/asn1c"
tests="${top_srcdir}/tests/tests-asn1c-compiler"
tmp=".check-2900.$$.asn1"
trap 'rm -f "$tmp"' 0

refused() {
	out=$("$asn1c" -S "${top_srcdir}/skeletons" -E -F "$1" 2>&1 >/dev/null)
	rc=$?
	case "$rc $out" in
	"65 "*"is an alternative of itself"*) ;;
	*) echo "$2: $rc $out"; exit 1 ;;
	esac
}

refused "$tests/2900-choice-includes-itself-SE.asn1" 2900
for body in \
	'C ::= CHOICE { b C }' \
	'C ::= CHOICE { b C, n NULL }' \
	'C ::= CHOICE { b D, n NULL } D ::= CHOICE { c C, i INTEGER }' \
	'C ::= CHOICE { b CHOICE { x C, y BOOLEAN }, n NULL }' \
	'X ::= SET { c C } C ::= CHOICE { n NULL, b C }' \
	'P{T} ::= CHOICE { b P{T}, n T } X ::= SEQUENCE { c P{NULL} }'; do
	echo "M DEFINITIONS EXPLICIT TAGS ::= BEGIN $body END" >"$tmp"
	refused "$tmp" "$body"
done

if ! "$asn1c" -S "${top_srcdir}/skeletons" -E -F \
	"$tests/2901-recursive-choice-OK.asn1" >/dev/null 2>&1; then
	echo "2901: refused"
	exit 1
fi
