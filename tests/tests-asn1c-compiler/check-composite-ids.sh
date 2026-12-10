#!/bin/sh

# The values of an identifier field of a SEQUENCE, SET, CHOICE, SEQUENCE OF or
# SET OF type (X.681 9.5, 9.6) are equal when their abstract values are (X.682
# 10.19 a), and two objects of a set shall not have the same id (X.681 9.7):
# the modules below have objects whose ids are one value written differently
# (a SET in another order, an omitted DEFAULT member, a SET OF in another
# order), which the code generator refuses, and values it cannot write as a
# table (an identifier field of a type written in the class, a REAL member,
# a member or an alternative that the type does not have). The compiler stops
# with the message and exit status 70. No file is written (-P).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
srcdir_t="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"
fail=0

# $1 module file, $2 text the FATAL must contain
run() {
	file=$1; want=$2
	out=$("$asn1c" -S "$skel" -fcompound-names -P "$srcdir_t/$file" 2>&1 >/dev/null)
	rc=$?
	[ $rc = 70 ] || { echo "FAIL: $file: exit status $rc, expected 70"; echo "$out"; fail=1; }
	echo "$out" | grep -q "FATAL: .*$want" || {
		echo "FAIL: $file: no FATAL with \"$want\""; echo "$out"; fail=1; }
	echo "$out" | grep -qi 'assert' && { echo "FAIL: $file: assertion"; echo "$out"; fail=1; }
}

run 322-table-composite-id-clash-set-OK.asn1 'X.681 9.7'
run 322b-table-composite-id-clash-default-OK.asn1 'X.681 9.7'
run 322c-table-composite-id-clash-setof-OK.asn1 'X.681 9.7'
run 323-table-composite-id-inline-class-field-OK.asn1 'written inline in the class'
run 323b-table-composite-id-real-member-OK.asn1 'is a REAL value'
run 323c-table-composite-id-unknown-member-OK.asn1 'is not a member of the type'
run 323d-table-composite-id-unknown-alt-OK.asn1 'is not an alternative of the CHOICE'

[ $fail = 0 ] && echo "check-composite-ids: PASS"
exit $fail
