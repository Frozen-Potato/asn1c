#!/bin/sh

# A number or a string is no object and no object set (X.681 11.7 d, e):
# an error where the object is read, used or not. It was a crash where the
# value set of a field of such an object was read.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="${top_builddir}/asn1c/asn1c"
tests="${top_srcdir}/tests/tests-asn1c-compiler"
tmp=".check-2902.$$.asn1"
trap 'rm -f "$tmp"' 0

refused() {
	out=$("$asn1c" -S "${top_srcdir}/skeletons" -E -F "$1" 2>&1 >/dev/null)
	rc=$?
	case "$rc $out" in
	"65 "*"(X.681 11.7)"*) ;;
	*) echo "$2: $rc $out"; exit 1 ;;
	esac
}

refused "$tests/2902-object-field-literal-SE.asn1" 2902
for setting in '&o 1' '&o -1' '&o 1.5' '&o "x"' '&o o, &S {1|2}' \
	'&o o, &S {o, ..., -2}'; do
	printf '%s\n' 'M DEFINITIONS ::= BEGIN OT ::= CLASS { &v INTEGER }' \
		'o OT ::= { &v 1 }' \
		'CL ::= CLASS { &o OT, &S OT OPTIONAL }' \
		"c CL ::= { $setting } END" >"$tmp"
	refused "$tmp" "$setting"
done

if ! "$asn1c" -S "${top_srcdir}/skeletons" -E -F \
	"$tests/2903-object-field-forms-OK.asn1" >/dev/null 2>&1; then
	echo "2903: refused"
	exit 1
fi
