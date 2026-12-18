#!/bin/sh

# A parameterized value assignment whose type is a type parameter (X.683 8.2,
# 8.3 a, 9.7) is read with the actual type, and a component named like a
# parameterized value assignment is a component with its value (X.680 25.x,
# NamedValue), not a use of the assignment. The printed (-E -F) values of
# 900-param-value-type-dummy-OK.asn1 and 901-param-value-component-name-OK.asn1
# show how each use was read. Refused modules (900b - 900d) say why.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
srcdir="${srcdir:-.}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
src="$(cd "${srcdir}" && pwd)"

d="$(pwd)/.param-dummy-type.tmp"
mkdir -p "$d" || exit 99
cd "$d" || exit 99

fail=0
want() {
	grep -q -F -- "$2" "$1" || { echo "FAIL: missing: $2"; fail=1; }
}

"$asn1c" -S "$skel" -E -F "$src/900-param-value-type-dummy-OK.asn1" > out900.txt 2> err900.txt || {
	echo "FAIL: 900 is refused"; cat err900.txt; exit 1; }
want out900.txt 'x1 Pr ::= { a 6, b TRUE }'
want out900.txt 'x3 Li ::= { 4, 4 }'
want out900.txt 'x4 SEQUENCE OF INTEGER ::= { 5, 5 }'
want out900.txt 'x5 Pr ::= { a 8, b TRUE }'
want out900.txt 'x6 Pr ::= { a 1, b TRUE }'
want out900.txt 'DEFAULT { a 2, b TRUE }'

"$asn1c" -S "$skel" -E -F "$src/901-param-value-component-name-OK.asn1" > out901.txt 2> err901.txt || {
	echo "FAIL: 901 is refused"; cat err901.txt; exit 1; }
want out901.txt 'v1 S ::= { p { a 1 } }'
want out901.txt 'v2 S ::= { p { a 1 }, c p : { a 5 } }'
want out901.txt 'v3 S ::= { p { a 1 }, l { { p { a 2 } } } }'
want out901.txt 'v4 Lp ::= { { a 7 }, { a 8 } }'
want out901.txt 'v6 T ::= { p { a 1 }, d { a 9 } }'
want out901.txt 'v7 S ::= { p { a 3 } }'
want out901.txt 'Os CL ::= {{ ID 1 V { p { a 1 } } } | { ID 2 V { p { a 5 } } }}'
want out901.txt 'e	 [2] IMPLICIT P DEFAULT { a 9 }'

for t in 900b-param-value-type-dummy-value-for-type 900c-param-value-type-dummy-unknown-type 900d-value-unknown-type; do
	if "$asn1c" -S "$skel" "$src/$t-SE.asn1" > /dev/null 2> err.txt; then
		echo "FAIL: $t is accepted"; fail=1
	elif ! grep -q -E 'FATAL: (Unknown type|Parameterization)' err.txt; then
		echo "FAIL: $t is refused without a message"; cat err.txt; fail=1
	fi
done

# a type imported from a module that is not given: that cause only
if "$asn1c" -S "$skel" "$src/903-value-imported-missing-module-SE.asn1" > /dev/null 2> err.txt; then
	echo "FAIL: 903 is accepted"; fail=1
elif ! grep -q 'Cannot find external module' err.txt; then
	echo "FAIL: 903 does not say the module is missing"; cat err.txt; fail=1
elif grep -q 'Unknown type' err.txt; then
	echo "FAIL: 903 reports an unknown type besides the missing module"; cat err.txt; fail=1
fi

exit $fail
