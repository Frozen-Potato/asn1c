#!/bin/sh

# Parameterized object sets, parameterized values and braced values
# (X.683 8.2, 8.3, 9.2, 9.5 - 9.7):
#  960   a wrong number of actual parameters of an object set is said so, also
#        when the braces are read as a tuple or quadruple, and below EXCEPT
#  961   a type with members or constraints as an actual parameter of an object
#        set gives the C of the objects written out (961b)
#  962   a parameterized value with a constrained or cross-module actual type
#  963   a name followed by braces is a component or a use by the type that
#        governs the value, in a constraint and in an actual parameter

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
srcdir="${srcdir:-.}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
src="$(cd "${srcdir}" && pwd)"

d="$(pwd)/.param-objset-actual.tmp"
mkdir -p "$d" || exit 99
cd "$d" || exit 99

fail=0
want() {
	grep -q -F -- "$2" "$1" || { echo "FAIL: missing: $2"; fail=1; }
}
unwanted() {
	grep -q -F -- "$2" "$1" && { echo "FAIL: unexpected: $2"; fail=1; }
}

# 960: the message names the set, the numbers and the line
f="$src/960-param-objset-actual-count-SE.asn1"
if "$asn1c" -S "$skel" "$f" > /dev/null 2> err960.txt; then
	echo "FAIL: 960 is accepted"; fail=1
fi
line() { grep -n "^	$1 " "$f" | head -1 | cut -d: -f1; }
for c in "T1 A 1 2" "T2 A 1 4" "T3 B 2 1" "T4 A 1 2" "T5 A 1 2" "T6 A 1 2" \
	 "X1 A 1 2" "X2 B 2 1"; do
	set -- $c
	want err960.txt "The parameterized information object set $2 takes $3 actual parameter(s), $4 given, at line $(line $1) (X.683 9.2)"
done
want err960.txt "The parameterized information object set A has an empty actual parameter at line $(line T7) (X.683 9.5)"
unwanted err960.txt "is not a value of INTEGER"

# 961: the same objects, written out
mkdir -p g961a g961b
(cd g961a && "$asn1c" -S "$skel" -fcompound-names "$src/961-param-objset-type-actual-OK.asn1" > ../out961a.txt 2>&1) || {
	echo "FAIL: 961 is refused"; cat out961a.txt; exit 1; }
(cd g961b && "$asn1c" -S "$skel" -fcompound-names "$src/961b-param-objset-type-actual-inline-OK.asn1" > ../out961b.txt 2>&1) || {
	echo "FAIL: 961b is refused"; cat out961b.txt; exit 1; }
for t in T1 T2 T3 T4 T5 I1 I2 I3 I4 I5; do
	for e in c h; do
		# the text of a type in a comment is printed, not copied
		sed '/found in/d;s/[ 	]//g' g961a/$t.$e > a.tmp
		sed '/found in/d;s/[ 	]//g' g961b/$t.$e > b.tmp
		cmp -s a.tmp b.tmp || { echo "FAIL: $t.$e differs from the objects written out"; fail=1; }
	done
done

# 962: forms that are accepted, and no complaint about the dummy names
"$asn1c" -S "$skel" -E -F "$src/962-param-value-actual-forms-OK.asn1" > out962.txt 2> err962.txt || {
	echo "FAIL: 962 is refused"; cat err962.txt; exit 1; }
unwanted err962.txt "Terminal value"
want out962.txt 'u1 Pr ::= { a 3, b TRUE }'
want out962.txt 'u2 Li ::= { 3, 3 }'
want out962.txt 'u4 LiP{ K} ::= { 5, 5 }'
want out962.txt 'u5 Pr ::= { a 4, b TRUE }'
want out962.txt 'DEFAULT { a 2, b TRUE }'
want out962.txt 'd2 Li ::= { 3, 3 }'
for t in 962b-param-value-actual-size 962c-param-value-actual-range; do
	if "$asn1c" -S "$skel" "$src/$t-SE.asn1" > /dev/null 2> err.txt; then
		echo "FAIL: $t is accepted"; fail=1
	elif ! grep -q 'is outside the subtype of its type' err.txt; then
		echo "FAIL: $t is refused for another reason"; cat err.txt; fail=1
	elif grep -q 'Terminal value' err.txt; then
		echo "FAIL: $t complains about a dummy name"; fail=1
	fi
done

# 963
"$asn1c" -S "$skel" -E -F "$src/963-param-value-braced-typed-OK.asn1" > out963.txt 2> err963.txt || {
	echo "FAIL: 963 is refused"; cat err963.txt; exit 1; }
want out963.txt 'C1 ::= Lp ({{ a 7 } })'
want out963.txt 'C2 ::= Lp ({{ a 7 } | { { a 1 } } })'
want out963.txt 'C3 ::= Sx ({p { 1 } })'
want out963.txt 'C4 ::= Sx ({p { 1 }, q 3 } | { p { 2 } })'
want out963.txt 'C5 ::= Ch ({p : { 1 } })'
want out963.txt 'W1 ::= W{{ p { 1 } }, { { a 8 } }}'
want out963.txt 'W2 ::= W{{ p { 1 }, q 3 }, { { a 8 }, { a 9 } }}'
want out963.txt 'VS Sx ::= {{ p { 1 } } | { p { 2 } }}'
want out963.txt 'VS2 P ::= {{ a 5 } | { a 6 }}'

exit $fail
