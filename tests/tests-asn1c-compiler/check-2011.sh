#!/bin/sh

# Identifiers which COMPONENTS OF makes occur twice (X.680 25.14), and commas
# in comments of a braced list value (X.680 12.6).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
top="$(cd "${top_srcdir}" && pwd)"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2011.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# run WANTED-EXIT-ZERO(yes|no) BODY
run() {
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\nEND\n' "$2" \
		>"$tmp/m.asn1"
	"$asn1c" -S "$top/skeletons" -E -F "$tmp/m.asn1" \
		>"$tmp/out" 2>"$tmp/err"
	rc=$?
	if [ $1 = yes ] && [ $rc != 0 ]; then
		echo "FAIL: refused: $2"; cat "$tmp/err"; fail=1
	fi
	if [ $1 = no ] && { [ $rc = 0 ] || [ $rc -gt 125 ]; }; then
		echo "FAIL: exit $rc: $2"; cat "$tmp/err"; fail=1
	fi
}
clash() {
	run no "$1"
	grep -q 'Clash detected: "x" at line [0-9]* has similar identifier with "x" at line [0-9]* (COMPONENTS OF' \
		"$tmp/err" || { echo "FAIL: no clash said: $1"; fail=1; }
}

R='R ::= SEQUENCE { x BOOLEAN }'
clash "S ::= SEQUENCE { x NULL, COMPONENTS OF R } $R"
clash "S ::= SEQUENCE { COMPONENTS OF R, x NULL } $R"
clash "S ::= SEQUENCE { COMPONENTS OF R, COMPONENTS OF R } $R"
clash "S ::= SEQUENCE { COMPONENTS OF R, ..., x NULL } $R"
clash "S ::= SEQUENCE { COMPONENTS OF R, ..., [[ x NULL ]] } $R"
clash "S ::= SEQUENCE { x NULL, ..., [[ COMPONENTS OF R ]] } $R"
clash "S ::= SEQUENCE { COMPONENTS OF T } T ::= SEQUENCE { x NULL, COMPONENTS OF R } $R"
clash "S ::= SEQUENCE { COMPONENTS OF P { INTEGER }, x NULL } P { D } ::= SEQUENCE { x D }"
clash "S ::= SET { COMPONENTS OF T, x NULL } T ::= SET { x BOOLEAN }"

# Distinct identifiers: extension additions and inner lists are not copied.
run yes "S ::= SEQUENCE { a SEQUENCE { x NULL }, x NULL, COMPONENTS OF T }
T ::= SEQUENCE { y BOOLEAN, ..., x NULL }"
run yes "S ::= SEQUENCE { x NULL, COMPONENTS OF T, ..., [[ z NULL ]] }
T ::= SEQUENCE { y SEQUENCE { x NULL } }"

# The SIZE of a braced list value.
L='L ::= SEQUENCE SIZE(1) OF INTEGER'
run yes "$L  l L ::= { 1 /* , */ }"
run yes "$L  l L ::= { /* , */ 1 -- , -- }"
run yes "$L  P { L:v } ::= SEQUENCE { a L DEFAULT v } T ::= P { { 1 /* , */ } }"
run yes "L ::= SEQUENCE SIZE(2) OF INTEGER  l L ::= { 1 /* , */ , 2 }"
run yes "L ::= SEQUENCE SIZE(0) OF INTEGER  l L ::= { /* 5 */ }"
run no "L ::= SEQUENCE SIZE(2) OF INTEGER  l L ::= { 1 /* , */ }"
run no "$L  l L ::= { 1 /* */ , 2 }"

exit $fail
