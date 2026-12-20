#!/bin/sh

# The fixer refuses the values of rows 458, 459, 460 and 474 with a message
# that names the value and the line, exit code 65 (the code of every other
# refusal of the fixer, never the 70 of the generator):
#  - 1070: a name in a CharacterStringList that is not defined (X.680 41.8, 41.11),
#  - 1071: a character outside the characters of NumericString, PrintableString,
#    VisibleString or IA5String (X.680 41.1, 41.2, 41.4),
#  - 1072: a component of a SEQUENCE OF, SET, CHOICE or nested value, and a
#    value of a type with WITH COMPONENTS, outside its constraint (X.680 51.2, 51.8),
#  - 1073: a component of the wrong type, an element of a value set setting
#    and the components of a parameterized-instance type.
# The valid neighbours (-OK) are accepted by the fixer and by the generator.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
src="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-1070.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# bad <file> <regex>...: refused with 65, every regex is in the messages
bad() {
	f=$1; shift
	(cd "$tmp" && "$asn1c" -S "$skel" -P "$src/$f" > /dev/null 2> err.txt)
	rc=$?
	[ $rc = 65 ] || { echo "FAIL: $f: exit $rc, not 65"; fail=1; }
	for want in "$@"; do
		grep -q -- "$want" "$tmp/err.txt" || {
			echo "FAIL: $f: no message for $want"; fail=1; }
	done
}

# good <file>: accepted, also by the generator
good() {
	f=$1
	(cd "$tmp" && "$asn1c" -S "$skel" -D "$tmp" "$src/$f" > /dev/null 2> err.txt)
	rc=$?
	[ $rc = 0 ] || { echo "FAIL: $f refused ($rc)"; cat "$tmp/err.txt"; fail=1; }
}

bad 1070-cl-undef-SE.asn1 \
	'value { "a", fld1070 } of "&v" at line 9 names "fld1070"' \
	'value { "a", val1070 } of "v1070" at line 12 names "val1070"' \
	'DEFAULT { "a", dflt1070 } of "s" at line 13 names "dflt1070"' \
	'component at line 15 names "comp1070"' \
	'Value { "a", vset1070 } at line 16 names "vset1070"'
good 1070b-cl-undef-OK.asn1

bad 1071-alpha-SE.asn1 \
	'value 1a of "v1071" at line 7 .*NumericString' \
	'value 1a of "&v" at line 10 .*NumericString' \
	'DEFAULT 1a of "s" at line 13 .*NumericString' \
	'value { s "12", p "a@b" } of "p1071" at line 15' \
	'value { s { "1", "x" }, p "ab" } of "q1071" at line 16' \
	'Constraint value for "VS1071" at line 17' \
	'of "w1071" at line 18 .*VisibleString' \
	'of "i1071" at line 19 .*IA5String' \
	'Constraint value for "N1071" at line 20'
good 1071b-alpha-OK.asn1

bad 1072-member-SE.asn1 \
	'value {6, 6} of "a1072" at line 8' \
	'value { 1, 2, 9 } of "b1072" at line 9' \
	'value { { a 1, b TRUE }, { a 8, b TRUE } } of "c1072" at line 12' \
	'value { a 8, b TRUE } of "d1072" at line 14' \
	'value a: 8 of "e1072" at line 16' \
	'value { i { a 9, b TRUE }, c b : TRUE } of "f1072" at line 18' \
	'value { i { a 1, b TRUE }, c a : 9 } of "g1072" at line 19' \
	'value { 1, 2, 3 } of "h1072" at line 21 .*(the SIZE)' \
	'value { a 4, b TRUE } of "i1072" at line 23' \
	'value {1, 4} of "j1072" at line 25' \
	'DEFAULT { a 4, b TRUE } of "w" at line 26'
good 1072b-member-OK.asn1

bad 1073-wrongtype-SE.asn1 \
	'value { a "s", b TRUE, s "x" } of "a1073" at line 8' \
	'value { a 1, b 5, s "x" } of "b1073" at line 9' \
	'value { a 1, b TRUE, s 7 } of "c1073" at line 10' \
	'value { x { y "z" } } of "d1073" at line 12' \
	'value { x 5 } of "e1073" at line 13' \
	'value { x "s" } of "&S" at line 17' \
	'value { x 9 } of "&S" at line 23' \
	'value n: x of "f1073" at line 27' \
	'value s: 4 of "&S" at line 30' \
	'Constraint value for "VS1073" at line 33' \
	'value { x "s" } of "pi1073" at line 34'
good 1073b-wrongtype-OK.asn1

[ $fail = 0 ] || exit 1
echo PASS
