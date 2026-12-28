#!/bin/sh

# A name which is not defined, in a union in an inner constraint, is refused
# (X.680 51.2), also for a component of the type REAL.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
top="$(cd "${top_srcdir}" && pwd)"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2452.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# run TYPE VALUES
run() {
	printf 'M DEFINITIONS ::= BEGIN\nW ::= SEQUENCE { r %s }\nA ::= W (WITH COMPONENTS { r (%s) })\nEND\n' \
		"$1" "$2" >"$tmp/m.asn1"
	"$asn1c" -S "$top/skeletons" -E -F "$tmp/m.asn1" \
		>"$tmp/out" 2>"$tmp/err"
	rc=$?
	if [ $rc = 0 ] || [ $rc -gt 125 ]; then
		echo "FAIL: exit $rc: $1 ($2)"; cat "$tmp/err"; fail=1
	fi
}

run REAL '1.5 | nothing'
run REAL 'nothing'
run INTEGER '1 | nothing'
run IA5String '"a" | nothing'
run 'ENUMERATED { a, b }' 'a | nothing'
run 'OBJECT IDENTIFIER' '{ 1 2 } | nothing'
run REAL 'WITH COMPONENTS { mantissa (1..nothing) }'
run REAL '0 | WITH COMPONENTS { ..., exponent (nothing), base (2) }'

# type TYPE: a REAL type, not only a component
type() {
	printf 'M DEFINITIONS ::= BEGIN\n%s\nEND\n' "$1" >"$tmp/m.asn1"
	"$asn1c" -S "$top/skeletons" -E -F "$tmp/m.asn1" \
		>"$tmp/out" 2>"$tmp/err"
	rc=$?
	if [ $rc = 0 ] || [ $rc -gt 125 ]; then
		echo "FAIL: exit $rc: $1"; cat "$tmp/err"; fail=1
	fi
}

type 'R ::= REAL (WITH COMPONENTS { ..., mantissa (1..nothing), base (10) })'
type 'V REAL ::= { WITH COMPONENTS { ..., mantissa (1..nothing) } } R ::= REAL (V)'
type 'S ::= SEQUENCE OF REAL (WITH COMPONENTS { ..., base (nothing) })'

exit $fail
