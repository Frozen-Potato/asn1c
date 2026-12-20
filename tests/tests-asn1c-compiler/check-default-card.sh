#!/bin/sh

# A DEFAULT is a value of the member's type (X.680 25.12):
#  - the component values of a SEQUENCE OF / SET OF are counted against its SIZE
#    (51.5.4), also the empty DEFAULT and an extensible SIZE (50.2 NOTE 6),
#  - NULL is the only value of NULL (24.3),
#  - the characters of a UTF8String, BMPString, UniversalString, IA5String
#    DEFAULT, also the Quadruple and the Tuple (41.8, 41.14), are judged by the
#    permitted alphabet and the SIZE (51.5, 51.7.3),
#  - the number of an enumerator is not an enumerated value (20.8),
#  - INTEGER DEFAULT 1.5 gets one message.
# The modules ending in -SE are refused by the fixer, those ending in -OK by
# the code generator (a value inside the braces of a constructed DEFAULT), or
# accepted.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
fail=0

m="${top_srcdir}/tests/tests-asn1c-compiler"

# bad <label> <message-regex> <module file>
bad() {
	label=$1; msg=$2; file=$3
	out=$("$asn1c" -S "$skel" -P "$m/$file" 2>&1 >/dev/null)
	rc=$?
	[ $rc != 0 ] || { echo "FAIL: $label accepted"; fail=1; }
	echo "$out" | grep -q -- "$msg" || {
		echo "FAIL: $label: message lacks $msg"; echo "$out"; fail=1; }
}

# good <label> <module file>
good() {
	label=$1; file=$2
	out=$("$asn1c" -S "$skel" -P "$m/$file" 2>&1 >/dev/null)
	rc=$?
	[ $rc = 0 ] || { echo "FAIL: $label refused"; echo "$out"; fail=1; }
}


bad seqof-size 'The DEFAULT { 1, 2, 3 } of "s" .* outside the subtype of its type (the SIZE)' \
	343-default-seqof-size-SE.asn1
bad setof-size-ext 'The DEFAULT { 1, 2, 3 } of "s" .* outside the subtype of its type (the SIZE)' \
	343b-default-setof-size-ext-SE.asn1
bad seqof-empty 'The DEFAULT { } of "s" .* outside the subtype of its type (the SIZE)' \
	343c-default-seqof-empty-SE.asn1
bad seqof-param 'The DEFAULT { "a,b" } of "x" .* outside the subtype of its type (the SIZE)' \
	343d-default-seqof-param-SE.asn1
good seqof-valid 343e-default-seqof-size-OK.asn1
bad braces-seqof 'DEFAULT of member a: a.s: the length 2 of the value is outside the SIZE' \
	343f-default-braces-seqof-size-OK.asn1
bad braces-seqof-nested 'DEFAULT of member a: a\[0\]: the length 2 of the value is outside the SIZE' \
	343g-default-braces-seqof-nested-OK.asn1

bad null-integer 'The DEFAULT 1 of "t" .* is not a value of its NULL type' \
	344-default-null-integer-SE.asn1
bad null-true 'The DEFAULT TRUE of "t" .* is not a value of its NULL type' \
	344b-default-null-true-SE.asn1
bad null-string 'The DEFAULT a of "x" .* is not a value of its NULL type' \
	344c-default-null-string-SE.asn1
good null-valid 344d-default-null-OK.asn1
bad braces-null 'The DEFAULT { n 1 } of "a" at line 5 is outside the subtype of its type (component n)' \
	344e-default-braces-null-SE.asn1

bad utf8-alphabet 'outside the subtype of its type (the permitted alphabet)' \
	345-default-utf8-alphabet-SE.asn1
bad bmp-alphabet 'outside the subtype of its type (the permitted alphabet)' \
	345b-default-bmp-alphabet-SE.asn1
bad universal-alphabet 'outside the subtype of its type (the permitted alphabet)' \
	345c-default-universal-alphabet-SE.asn1
bad quadruple-alphabet 'outside the subtype of its type (the permitted alphabet)' \
	345d-default-quadruple-alphabet-SE.asn1
bad quadruple-size 'outside the subtype of its type (the SIZE)' \
	345e-default-quadruple-size-SE.asn1
bad tuple-alphabet 'outside the subtype of its type (the permitted alphabet)' \
	345f-default-tuple-alphabet-SE.asn1
bad tuple-size 'outside the subtype of its type (the SIZE)' \
	345g-default-tuple-size-SE.asn1
good string-valid 345h-default-string-alphabet-OK.asn1
bad braces-utf8 'The DEFAULT { s "abd" } of "a" at line 6 is outside the subtype of its type (component s)' \
	345i-default-braces-utf8-alphabet-SE.asn1

bad enum-number 'The DEFAULT 1 of "e" .* is not a value of its ENUMERATED type' \
	346-default-enum-number-SE.asn1
bad enum-number-param 'The DEFAULT 1 of "x" .* is not a value of its ENUMERATED type' \
	346b-default-enum-number-param-SE.asn1
bad braces-enum-number 'DEFAULT of member a: a.e: the number 1 is not a value of an ENUMERATED' \
	346c-default-braces-enum-number-OK.asn1
bad seqof-enum-number 'DEFAULT of member i: i\[0\]: the number 1 is not a value of an ENUMERATED' \
	346d-default-braces-seqof-enum-number-OK.asn1
bad choice-enum-number 'DEFAULT of member y: y.c: the number 1 is not a value of an ENUMERATED' \
	346e-default-choice-enum-number-OK.asn1
good enum-name-valid 346f-default-enum-name-OK.asn1
good external-value 347b-external-value-in-constraint-OK.asn1

# INTEGER DEFAULT 1.5: one message
d="$(pwd)/.default-card.tmp"
mkdir -p "$d" || exit 99
printf '%s\n' 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN' \
	'T ::= SEQUENCE { i INTEGER DEFAULT 1.5, z BOOLEAN }' 'END' > "$d/m.asn1"
out=$(cd "$d" && "$asn1c" -S "$skel" -P m.asn1 2>&1 >/dev/null)
[ $? != 0 ] || { echo "FAIL: integer 1.5 accepted"; fail=1; }
n=$(echo "$out" | grep -c 'FATAL')
[ "$n" = 1 ] || { echo "FAIL: integer 1.5: $n messages, expected 1"; echo "$out"; fail=1; }
echo "$out" | grep -q 'is a REAL value, not a value of the type INTEGER' || {
	echo "FAIL: integer 1.5: no REAL message"; echo "$out"; fail=1; }

exit $fail
