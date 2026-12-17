#!/bin/sh

# A parameterized value assignment of another module (X.683 9.2): the names in
# its body belong to the module of the assignment, the names in its actual
# parameters to the module that uses it. PvDecl has kint 5, PvUse has kint 99.
# The printed (-E -F) values of 841-param-value-scope-OK.asn1 are those of the
# module that gives each name its meaning; a body name that has no literal
# value in the using module is refused (841b).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
srcdir="${srcdir:-.}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
src="$(cd "${srcdir}" && pwd)"

d="$(pwd)/.param-scope.tmp"
mkdir -p "$d" || exit 99
cd "$d" || exit 99

"$asn1c" -S "$skel" -E -F "$src/841-param-value-scope-OK.asn1" > out.txt 2> err.txt || {
	echo "FAIL: 841 is refused"; cat err.txt; exit 1; }
fail=0
want() {
	grep -q -F -- "$1" out.txt || { echo "FAIL: missing: $1"; fail=1; }
}
want 'v1 Pr ::= { lo 5, hi 99 }'
want 'v2 Pr ::= { lo 99, hi 5 }'
want 'v3 Pr ::= { lo 5, hi 99 }'
want 'v4 Pr ::= { lo 33, hi 99 }'
want 'v5 Qe ::= { e green, n 99 }'
want 'v6 Wr ::= { c alt : 99, n 5 }'
want 'v7 Lst ::= { 5, 99, 33 }'
want 'v8 UTF8String ::= { "dk", "uk" }'
want 'v10 OBJECT IDENTIFIER ::= { 1 2 5 99 }'
want 'v11 Pr ::= { lo 41, hi 99 }'
want 'v12 Pr ::= { lo 41, hi 1 }'
want 'Nc ::= UTF8String ("dkuk")'
want 'DEFAULT { lo 5, hi 99 }'
want 'S C ::= {{ ID 1 V { "dk", "uk" } }'
"$asn1c" -S "$skel" -E -F "$src/841b-param-value-scope-nonliteral-SE.asn1" \
	> /dev/null 2> err2.txt && { echo "FAIL: 841b is accepted"; fail=1; }
grep -q "no literal form" err2.txt || { echo "FAIL: 841b: no message"; fail=1; }
[ $fail = 0 ] || exit 1
echo PASS
