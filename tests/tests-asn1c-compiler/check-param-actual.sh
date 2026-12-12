#!/bin/sh

# The actual parameter of a parameterized type (X.683 9.6): a value for a
# parameter that is a type, a type for a parameter that has a governor and
# the wrong number of actual parameters are refused with a message, never an
# assertion; the DEFAULT of a member of an instance names the instance
# (Name_P<index>) and the line of its actual parameters.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
m="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"
d="$(pwd)/.param-actual.tmp"
fail=0
mkdir -p "$d/a" || exit 99

# $1 label, $2 file, $3 text the FATAL must contain
refused() {
	out=$(cd "$d/a" && "$asn1c" -S "$skel" "$m/$2" 2>&1 >/dev/null)
	rc=$?
	{ [ $rc != 0 ] && [ $rc -lt 128 ]; } || { echo "FAIL: $1: exit status $rc"; echo "$out"; fail=1; }
	echo "$out" | grep -q -- "FATAL: .*$3" || {
		echo "FAIL: $1: no FATAL with \"$3\""; echo "$out"; fail=1; }
	echo "$out" | grep -qi 'assert' && { echo "FAIL: $1: assertion"; fail=1; }
}
refused value 359b-param-value-for-type-SE.asn1 'a value is given for a parameter that has no governor'
refused number 359c-param-value-number-for-type-SE.asn1 'a value is given for a parameter that has no governor'
refused count 359d-param-count-SE.asn1 'exactly one actual parameter for each parameter'
refused type 359e-param-type-for-value-SE.asn1 'a type is given for a parameter that has a governor'
refused quad 360b-default-quadruple-ia5-SE.asn1 'is a Quadruple, which can only be used in value notation for UniversalString, UTF8String or BMPString'
refused tuple 360c-default-tuple-bmp-SE.asn1 'is a Tuple, which can only be used in value notation for IA5String'
refused list 360d-default-tuple-in-list-SE.asn1 'a Quadruple is only for UniversalString'
refused alpha 361b-default-charlist-alphabet-SE.asn1 'permitted alphabet'
refused size 361c-default-charlist-size-SE.asn1 '(the SIZE)'
refused comma 361d-default-seqof-comma-end-SE.asn1 'a comma that no component value precedes or follows'
refused comma2 361e-default-seqof-comma-start-SE.asn1 'a comma that no component value precedes or follows'

cat > "$d/inst.asn1" <<'MODEND'
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
	P { T } ::= SEQUENCE { x T DEFAULT 1 }
	B ::= P { BOOLEAN }
END
MODEND
out=$(cd "$d/a" && "$asn1c" -S "$skel" "$d/inst.asn1" 2>&1 >/dev/null)
echo "$out" | grep -q 'DEFAULT 1 of "x" at line [0-9]* (a member of the instance P_P0 of the parameterized type P, actual parameters at line 3)' || {
	echo "FAIL: the message does not name the instance"; echo "$out"; fail=1; }

exit $fail
