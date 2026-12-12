#!/bin/sh

# PER encodes a constrained INTEGER as an offset from the lower bound in
# as many bits as the range needs (X.691 11.5.6, 11.5.7, 13.2.2) and a
# semi-constrained one as the offset in octets (11.7, 13.2.3), so asn1c
# generates PER code for every value constraint whose bounds the compiler can
# hold (128 bits): bounds beyond -2^63..2^64-1, a range of more than 2^64
# values, bounds that mix negative values with values above 2^63-1, and a
# lower bound above 2^63-1 without an upper bound are emitted as 128-bit
# bounds (APC_BIG_BOUNDS) and are encoded by the INTEGER_t run time (see
# check-364 for the bytes). They are fine for OER alone as well (see
# 198-oer-width-above64-OK.asn1).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-per-range.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0
n=0

# run <module-body> <flags...>: generate into a fresh directory, rc in $rc
run() {
	body=$1; shift
	n=$((n + 1))
	d="$tmp/$n"; mkdir "$d"
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\nEND\n' "$body" > "$d/m.asn1"
	(cd "$d" && mkdir out && "$asn1c" -S "$skel" "$@" -D out m.asn1 >log 2>&1)
	rc=$?
	log="$d/log"
}

accepted() {	# <what> <module body> [extra flags]
	run "$2" -gen-PER -gen-OER $3
	if [ $rc != 0 ]; then
		echo "FAIL: $1 refused: rc=$rc"; cat "$log"
		fail=1
	fi
}

# Every one of these used to be refused with "PER cannot encode the constraint"
for r in "0..18446744073709551616" "1..18446744073709551616" \
	"18446744073709551616..18446744073709551620" \
	"-9223372036854775809..0" "-1..18446744073709551615" \
	"-9223372036854775808..9223372036854775808" \
	"0..170141183460469231731687303715884105727" \
	"-170141183460469231731687303715884105728..0" \
	"0..18446744073709551616, ..." \
	"-1..9223372036854775808" "-1..9223372036854775808, ..." \
	"-9223372036854775808..18446744073709551615" \
	"-1..18446744073709551615, ..." \
	"9223372036854775808..MAX" "9223372036854775808..MAX, ..." \
	"18446744073709551615..MAX"; do
	accepted "T ($r)" "T ::= INTEGER ($r)"
	accepted "T ($r), -fwide-types" "T ::= INTEGER ($r)" -fwide-types
	run "T ::= INTEGER ($r)" -gen-OER -no-gen-PER
	[ $rc = 0 ] || { echo "FAIL: T ($r) with -gen-OER -no-gen-PER"; fail=1; }
done
accepted "SEQUENCE member" "S ::= SEQUENCE { a BOOLEAN, b INTEGER (0..18446744073709551616) OPTIONAL }"
accepted "SEQUENCE OF element" "L ::= SEQUENCE OF INTEGER (-1..18446744073709551615)"
accepted "member of a SET" "S ::= SET { a SEQUENCE OF INTEGER (0..18446744073709551616) }"
accepted "CHOICE alternative" "C ::= CHOICE { a INTEGER (1..18446744073709551616) }"
accepted "referenced type" "R ::= INTEGER (0..18446744073709551616)
S ::= SEQUENCE { a R }"
accepted "parameterized instance" "P { X } ::= SEQUENCE { v X }
S ::= SEQUENCE { a P { INTEGER (0..18446744073709551616) } }"
accepted "open type" "C ::= CLASS { &id INTEGER UNIQUE, &T } WITH SYNTAX { ID &id TYPE &T }
O C ::= { { ID 1 TYPE INTEGER (0..18446744073709551616) } }
S ::= SEQUENCE { id C.&id ({O}), v C.&T ({O}{@id}) }"
accepted "SEQUENCE member (mixed signs)" "S ::= SEQUENCE { a BOOLEAN, b INTEGER (-1..9223372036854775808) OPTIONAL }"
accepted "SEQUENCE member (high semi-constrained)" "S ::= SEQUENCE { a BOOLEAN, b INTEGER (9223372036854775808..MAX) OPTIONAL }"
accepted "referenced type (high semi-constrained)" "R ::= INTEGER (9223372036854775808..MAX)
S ::= SEQUENCE { a R }"
accepted "SEQUENCE OF element (high semi-constrained)" "L ::= SEQUENCE OF INTEGER (9223372036854775808..MAX)"
accepted "CHOICE alternative (mixed signs)" "C ::= CHOICE { a INTEGER (-1..9223372036854775808) }"

# The bounds are emitted as 128-bit bounds where the 64-bit fields cannot hold them
run "T ::= INTEGER (0..18446744073709551616)" -gen-PER
grep -q 'APC_CONSTRAINED | APC_BIG_BOUNDS, 65, -1, 0, 0' "$d/out/T.c" || {
	echo "FAIL: the big bounds are not emitted"; fail=1; }
run "T ::= INTEGER (-5..100)" -gen-PER
grep -q 'APC_BIG_BOUNDS' "$d/out/T.c" && {
	echo "FAIL: big bounds for a small range"; fail=1; }

# Within the limits.
accepted "(0..2^64-1)" "T ::= INTEGER (0..18446744073709551615)"
accepted "(-2^63..2^63-1)" "T ::= INTEGER (-9223372036854775808..9223372036854775807)"
accepted "(0..MAX)" "T ::= INTEGER (0..MAX)"
accepted "(-2^63..MAX)" "T ::= INTEGER (-9223372036854775808..MAX)"
accepted "(MIN..0)" "T ::= INTEGER (MIN..0)"
accepted "(-5..MAX)" "T ::= INTEGER (-5..MAX)"
accepted "(2^63-1..MAX)" "T ::= INTEGER (9223372036854775807..MAX)"
accepted "(2^63..2^64-1)" "T ::= INTEGER (9223372036854775808..18446744073709551615)"
accepted "(-2^63..2^63-1)" "T ::= INTEGER (-9223372036854775808..9223372036854775807)"
accepted "(-2^63..2^63-1) wide" "T ::= INTEGER (-9223372036854775808..9223372036854775807)" -fwide-types
accepted "(0..MAX) wide" "T ::= INTEGER (0..MAX)" -fwide-types
accepted "SEQUENCE OF element" "L ::= SEQUENCE OF INTEGER (0..18446744073709551615)"

[ $fail = 0 ] || exit 1
echo "OK"
