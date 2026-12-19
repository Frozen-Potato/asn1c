#!/bin/sh

# An information object set, parameterized or not, written as an element of a
# value set is refused with ONE message that says it is an object set (X.683
# 9.2, 9.3, 9.4), with its line and without the follow-up messages that name
# types that are not found, also below EXCEPT, ALL EXCEPT, in parentheses and
# in a union. A value set with elements that are value sets is accepted in the
# same places, and the reverse (a parameterized value set where an object set
# is needed) is refused with one message as well.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
src="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-1031.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

hdr='M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
CL ::= CLASS { &id INTEGER (1..20) UNIQUE, &Type } WITH SYNTAX { ID &id TYPE &Type }
PA { INTEGER : x, INTEGER : y } CL ::= { { ID x TYPE BOOLEAN } | { ID y TYPE INTEGER } }
OA CL ::= { { ID 3 TYPE BOOLEAN } | { ID 4 TYPE INTEGER } }
PV { INTEGER : x } INTEGER ::= { 1 | x }
VV INTEGER ::= { 1 | 2 | 3 }'

n=0
# $1 expected text of the only FATAL ("-" for an accepted module), $2 the assignment
run() {
	want=$1; def=$2
	n=$((n + 1))
	mkdir "$tmp/$n" || exit 99
	printf '%s\n%s\nEND\n' "$hdr" "$def" > "$tmp/$n.asn1"
	out=$(cd "$tmp/$n" && "$asn1c" -S "$skel" -E -F "$tmp/$n.asn1" 2>&1 >/dev/null)
	rc=$?
	if [ "$want" = - ]; then
		[ $rc = 0 ] || { echo "FAIL: $def: refused"; echo "$out"; fail=1; }
	else
		[ $rc != 0 ] || { echo "FAIL: $def: accepted"; fail=1; }
		[ "$(printf '%s\n' "$out" | grep -c 'FATAL:')" = 1 ] \
			|| { echo "FAIL: $def: not one message"; echo "$out"; fail=1; }
		printf '%s\n' "$out" | grep -F -q -- "$want" \
			|| { echo "FAIL: $def: no '$want'"; echo "$out"; fail=1; }
	fi
}

os='is an information object set, not a value set or a type'
run "\"PA\" at line 7 $os" 'VS INTEGER ::= { PA{3, 4} }'
run "\"PA\" at line 7 $os" 'VS INTEGER ::= { 1 | PA{3, 4} }'
run "\"PA\" at line 7 $os" 'VS INTEGER ::= { (1..5) EXCEPT PA{3, 4} }'
run "\"PA\" at line 7 $os" 'VS INTEGER ::= { ALL EXCEPT PA{3, 4} }'
run "\"PA\" at line 7 $os" 'VS INTEGER ::= { (PA{3, 4}) }'
run "\"OA\" at line 7 $os" 'VS INTEGER ::= { OA }'
run "\"OA\" at line 7 $os" 'VS INTEGER ::= { 1 | OA }'
run "\"OA\" at line 7 $os" 'VS INTEGER ::= { (1..5) EXCEPT OA }'
run "\"OA\" at line 7 $os" 'VS INTEGER ::= { ALL EXCEPT OA }'
# value sets in the same places are fine
run - 'VS INTEGER ::= { ALL EXCEPT VV }'
run - 'VS INTEGER ::= { VV EXCEPT 3 }'
run - 'VS INTEGER ::= { VV | PV{5} }'
run - 'VS INTEGER ::= { (1..5) EXCEPT VV }'
# the reverse: one message, as before
run 'is not a parameterized information object set (X.683 8.1)' 'S CL ::= { PV{3} }'
run 'is not an object or object set of class CL (X.681 12.10)' 'S CL ::= { VV }'
run 'is not an object or object set of class CL (X.681 12.10)' 'S CL ::= { OA EXCEPT VV }'

# the modules refused as written
for t in 1031-vs-parobjset 1031b-vs-objset 1031c-os-parvs; do
	if (cd "$tmp" && "$asn1c" -S "$skel" "$src/$t-SE.asn1" > err.txt 2>&1); then
		echo "FAIL: $t is accepted"; fail=1
	elif [ "$(grep -c 'FATAL:' "$tmp/err.txt")" != 1 ]; then
		echo "FAIL: $t is not refused with one message"; cat "$tmp/err.txt"; fail=1
	fi
done

exit $fail
