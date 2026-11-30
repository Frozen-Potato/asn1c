#!/bin/sh

# PER encodes a constrained INTEGER as an offset of at most 64 bits, so
# asn1c refuses to generate PER code for a value constraint whose bounds are
# outside -2^63..2^64-1 or which spans more than 2^64 values. The bounds are
# held in 64 bits, signed or (APC_UNSIGNED_BOUNDS) unsigned, so a range with a
# negative bound and a bound above 2^63-1 is refused too, and so is a
# semi-constrained range (lb..MAX) with lb above 2^63-1. The same constraints
# are fine for OER alone (see 198-oer-width-above64-OK.asn1).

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

refused() {	# <what> <module body> [extra flags]
	extra=$3
	for flags in "-gen-PER $extra" "-gen-PER -gen-OER $extra"; do
		run "$2" $flags
		if [ $rc != 70 ] || ! grep -q 'FATAL: M: .* at line [0-9]*: PER cannot encode the constraint' "$log"; then
			echo "FAIL: $1 with $flags: rc=$rc, expected a refusal (70)"
			fail=1
		fi
	done
	run "$2" -gen-OER -no-gen-PER $extra
	if [ $rc != 0 ]; then
		echo "FAIL: $1 with -gen-OER -no-gen-PER: rc=$rc"
		fail=1
	fi
}

accepted() {	# <what> <module body> [extra flags]
	run "$2" -gen-PER -gen-OER $3
	if [ $rc != 0 ]; then
		echo "FAIL: $1 refused: rc=$rc"; cat "$log"
		fail=1
	fi
}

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
	refused "T ($r)" "T ::= INTEGER ($r)"
done
refused "SEQUENCE member" "S ::= SEQUENCE { a BOOLEAN, b INTEGER (0..18446744073709551616) OPTIONAL }"
refused "SEQUENCE OF element" "L ::= SEQUENCE OF INTEGER (-1..18446744073709551615)"
refused "member of a SET" "S ::= SET { a SEQUENCE OF INTEGER (0..18446744073709551616) }"
refused "CHOICE alternative" "C ::= CHOICE { a INTEGER (1..18446744073709551616) }"
refused "referenced type" "R ::= INTEGER (0..18446744073709551616)
S ::= SEQUENCE { a R }"
refused "parameterized instance" "P { X } ::= SEQUENCE { v X }
S ::= SEQUENCE { a P { INTEGER (0..18446744073709551616) } }"
refused "open type" "C ::= CLASS { &id INTEGER UNIQUE, &T } WITH SYNTAX { ID &id TYPE &T }
O C ::= { { ID 1 TYPE INTEGER (0..18446744073709551616) } }
S ::= SEQUENCE { id C.&id ({O}), v C.&T ({O}{@id}) }"

refused "SEQUENCE member (mixed signs)" "S ::= SEQUENCE { a BOOLEAN, b INTEGER (-1..9223372036854775808) OPTIONAL }"
refused "SEQUENCE member (high semi-constrained)" "S ::= SEQUENCE { a BOOLEAN, b INTEGER (9223372036854775808..MAX) OPTIONAL }"
refused "referenced type (mixed signs)" "R ::= INTEGER (-1..9223372036854775808)
S ::= SEQUENCE { a R }"
refused "referenced type (high semi-constrained)" "R ::= INTEGER (9223372036854775808..MAX)
S ::= SEQUENCE { a R }"
refused "SEQUENCE OF element (high semi-constrained)" "L ::= SEQUENCE OF INTEGER (9223372036854775808..MAX)"
refused "CHOICE alternative (mixed signs)" "C ::= CHOICE { a INTEGER (-1..9223372036854775808) }"
refused "wide types, mixed signs" "T ::= INTEGER (-1..9223372036854775808)" -fwide-types
refused "wide types, high semi-constrained" "S ::= SEQUENCE { a INTEGER (9223372036854775808..MAX) }" -fwide-types

# The message says why.
run "T ::= INTEGER (-1..9223372036854775808)" -gen-PER
grep -q 'FATAL: M: T at line 2: PER cannot encode the constraint (-1..9223372036854775808): its bounds mix negative values with values above 9223372036854775807 (use' "$log" || {
	echo "FAIL: message (mixed signs)"; cat "$log"; fail=1; }
run "T ::= INTEGER (9223372036854775808..MAX)" -gen-PER
grep -q 'FATAL: M: T at line 2: PER cannot encode the constraint (9223372036854775808..MAX): a lower bound above 9223372036854775807 is not supported without an upper bound (use' "$log" || {
	echo "FAIL: message (high semi-constrained)"; cat "$log"; fail=1; }

# The message names the module, the type, the line and the range.
run "T ::= INTEGER (-9223372036854775809..0)" -gen-PER
grep -q 'FATAL: M: T at line [0-9]*: PER cannot encode the constraint (-9223372036854775809..0)' "$log" || {
	echo "FAIL: message"; cat "$log"; fail=1; }

# The hint to use -no-gen-PER is given only without -Fgo (the Go backend
# refuses such a range as well, so the hint would not help there).
grep -q 'span at most 2^64 values (use -no-gen-PER, or narrower bounds)$' "$log" || {
	echo "FAIL: hint missing without -Fgo"; cat "$log"; fail=1; }
n=$((n + 1))
d="$tmp/$n"; mkdir "$d" "$d/c"
printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\nT ::= INTEGER (-9223372036854775809..0)\nEND\n' > "$d/m.asn1"
(cd "$d" && ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test "$asn1c" -S "$skel" -gen-PER -D c -Fgo=gotree m.asn1 >log 2>&1)
rc=$?
if [ $rc != 70 ] || ! grep -q 'FATAL: M: T at line 2: PER cannot encode the constraint (-9223372036854775809..0)' "$d/log"; then
	echo "FAIL: -Fgo: rc=$rc, expected a refusal (70)"; cat "$d/log"; fail=1
fi
if grep -q 'no-gen-PER' "$d/log"; then
	echo "FAIL: -Fgo: the -no-gen-PER hint is given"; fail=1
fi

# -Fgo refuses the two new kinds as well, without the hint.
for r in "-1..9223372036854775808" "9223372036854775808..MAX"; do
	n=$((n + 1))
	d="$tmp/$n"; mkdir "$d" "$d/c"
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\nT ::= INTEGER (%s)\nEND\n' "$r" > "$d/m.asn1"
	(cd "$d" && ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test "$asn1c" -S "$skel" -gen-PER -D c -Fgo=gotree m.asn1 >log 2>&1)
	rc=$?
	if [ $rc != 70 ] || ! grep -q "FATAL: M: T at line 2: PER cannot encode the constraint ($r)" "$d/log" \
	|| grep -q 'no-gen-PER' "$d/log"; then
		echo "FAIL: -Fgo ($r): rc=$rc"; cat "$d/log"; fail=1
	fi
done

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
