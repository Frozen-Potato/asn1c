#!/bin/sh

# The fixer refuses, with a message that names the value and the line and the
# exit code 65 (never the 70 of the generator), in every mode:
#  - 1190: the DEFAULT of a structured type has a component outside the
#    subtype of its member (X.680 25.12); also with -E -F,
#  - 1191: a SEQUENCE or SET value names a component the type does not have,
#    gives one twice or out of order, or leaves a required one out (X.680 25.13,
#    25.20, 27.9), also in the field setting of an object,
#  - 1192: a BMPString Quadruple outside the Basic Multilingual Plane (X.680
#    41.15),
#  - 1193: the braced setting of a value field typed by an instance of a
#    parameterized type is judged against the instance.
# The valid neighbours (-OK) are accepted by the fixer and by the generator.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
src="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-1190.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# bad <flags> <file> <regex>...: refused with 65, every regex is in the messages
bad() {
	fl=$1; f=$2; shift; shift
	(cd "$tmp" && "$asn1c" -S "$skel" $fl "$src/$f" > /dev/null 2> err.txt)
	rc=$?
	[ $rc = 65 ] || { echo "FAIL: $f ($fl): exit $rc, not 65"; fail=1; }
	for want in "$@"; do
		grep -q -- "$want" "$tmp/err.txt" || {
			echo "FAIL: $f ($fl): no message for $want"; fail=1; }
	done
}

# good <file>: accepted, also by the generator
good() {
	f=$1
	(cd "$tmp" && "$asn1c" -S "$skel" -D "$tmp" "$src/$f" > /dev/null 2> err.txt)
	rc=$?
	[ $rc = 0 ] || { echo "FAIL: $f refused ($rc)"; cat "$tmp/err.txt"; fail=1; }
	grep -q FATAL "$tmp/err.txt" && { echo "FAIL: $f: FATAL with exit 0"; cat "$tmp/err.txt"; fail=1; }
	(cd "$tmp" && "$asn1c" -S "$skel" -E -F "$src/$f" > /dev/null 2> err.txt)
	rc=$?
	[ $rc = 0 ] || { echo "FAIL: $f refused with -E -F ($rc)"; cat "$tmp/err.txt"; fail=1; }
}

for mode in "-P" "-E -F" "-fcompound-names"; do
	bad "$mode" 1190-dflt-oor-SE.asn1 \
		'DEFAULT { a 8, b TRUE } of "n" at line 12 .*(component a)' \
		'DEFAULT { 6 } of "l" at line 13 .*(component item)' \
		'DEFAULT { b TRUE, a 0 } of "s" at line 14 .*(component a)' \
		'DEFAULT a: 9 of "c" at line 15 .*(component a)' \
		'DEFAULT { i { a 1, b TRUE }, c a : 7 } of "o" at line 16 .*(component c.a)' \
		'DEFAULT { i { a 6, b TRUE }, c b : TRUE } of "p" at line 17 .*(component i.a)' \
		'DEFAULT { a 4, b TRUE } of "w" at line 18' \
		'DEFAULT { q 10 } of "z" at line 19 .*(component q)'
done
good 1190b-dflt-oor-OK.asn1

bad "-P" 1191-comps-SE.asn1 \
	'value { q 5 } of "v1" at line 8 .*"q" is not a component' \
	'value { b TRUE } of "v2" at line 9 .*"a" has no value' \
	'value { c 1, a 2 } of "v3" at line 10 .*"a" is not in the order of the type' \
	'value { a 1, a 2 } of "v4" at line 11 .*"a" has two values' \
	'value { } of "v5" at line 12 .*"a" has no value' \
	'value { s3 1 } of "v6" at line 14 .*"s1" has no value' \
	'value { s3 1, s1 2, s1 3 } of "v7" at line 15 .*"s1" has two values' \
	'value { s3 1, s1 2, zz 3 } of "v8" at line 16 .*"zz" is not a component' \
	'value { x 1, w 2 } of "v9" at line 18 .*"z" has no value (X.680 25.13)' \
	'value { x 1, nope 2 } of "v10" at line 19 .*"nope" is not a component' \
	'value { r 1 } of "v11" at line 21 .*"r2" has no value' \
	'of "v12" at line 23 .*"a" has no value .* in the component n1' \
	'of "v13" at line 24 .*"q" is not a component .* in the component n2.item' \
	'of "v14" at line 25 .*"a" has no value .* in the component n3.z' \
	'value { a 1, zz TRUE } of "&id" at line 27 .*"zz" is not a component' \
	'value { b TRUE } of "&id" at line 28 .*"a" has no value'
good 1191b-comps-OK.asn1

bad "-P" 1192-bmp-SE.asn1 \
	'value {1, 2, 3, 4} of "v1" at line 6 .*Basic Multilingual Plane' \
	'value {0, 1, 3, 4} of "v2" at line 7 .*Basic Multilingual Plane' \
	'value { "a", {1,0,1,2} } of "v3" at line 8 .*Basic Multilingual Plane' \
	'DEFAULT {1, 0, 0, 65} of "a" at line 10 .*Basic Multilingual Plane' \
	'DEFAULT { "x", { 0, 1, 0, 65 } } of "b" at line 11 .*Basic Multilingual Plane' \
	'Constraint value for "VS1192" at line 13' \
	'Constraint value for "T1192" at line 14' \
	'value { s { 0, 5, 0, 65 } } of "v4" at line 16' \
	'value { s { "a", { 0, 5, 0, 65 } } } of "v5" at line 17'
good 1192b-bmp-OK.asn1

bad "-P" 1193-pinst-SE.asn1 \
	'value { x 9 } of "&v" at line 9 .*outside the subtype' \
	'value { q 1 } of "&v" at line 10 .*"q" is not a component' \
	'value { y TRUE } of "&v" at line 11 .*"x" has no value' \
	'value { x TRUE } of "&v" at line 12 .*outside the subtype'
for f in 1193-pinst-SE.asn1; do
	(cd "$tmp" && "$asn1c" -S "$skel" -P "$src/$f" > /dev/null 2> err.txt)
	grep -q 'expects specialization' "$tmp/err.txt" && {
		echo "FAIL: $f: a specialization is expected"; fail=1; }
done
good 1193b-pinst-OK.asn1

[ $fail = 0 ] || exit 1
echo PASS
