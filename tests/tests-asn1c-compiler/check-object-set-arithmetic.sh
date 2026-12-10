#!/bin/sh

# Information object set arithmetic that the standard forbids is refused with
# a message naming the clause: an empty result that is not extensible (X.681
# 12.3, 15.12), ALL EXCEPT on object sets (X.680 50.3), a set defined in terms
# of itself (X.681 12.2), an operand of another class (X.681 12.10). The
# empty result as an operand of further arithmetic is accepted.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-objset-arith.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

hdr='M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
CL ::= CLASS { &id INTEGER (0..255) UNIQUE, &Value }
 WITH SYNTAX { ID &id VALUE &Value }
CL2 ::= CLASS { &id INTEGER (0..255) UNIQUE } WITH SYNTAX { ID &id }
S0 CL ::= { { ID 1 VALUE BOOLEAN } | { ID 2 VALUE INTEGER } }
S1 CL ::= { { ID 2 VALUE INTEGER } | { ID 3 VALUE BOOLEAN } }
S2 CL ::= { { ID 7 VALUE BOOLEAN } }
O2 CL2 ::= { { ID 1 } }'

# $1 name, $2 expected text of the FATAL ("-" for success), $3 set definition
run() {
	name=$1; want=$2; def=$3
	mkdir "$tmp/$name" || exit 99
	printf '%s\n' "$hdr
$def
T ::= SEQUENCE { id CL.&id ({X}) }
END" > "$tmp/$name.asn1"
	out=$(cd "$tmp/$name" && "$asn1c" -S "$skel" "$tmp/$name.asn1" 2>&1)
	rc=$?
	if [ "$want" = - ]; then
		[ $rc = 0 ] || { echo "FAIL: $name: exit status $rc"; echo "$out"; fail=1; }
	else
		[ $rc != 0 ] || { echo "FAIL: $name: accepted"; fail=1; }
		echo "$out" | grep -q 'FATAL: .*'"$want" || {
			echo "FAIL: $name: no FATAL with \"$want\""; echo "$out"; fail=1; }
		echo "$out" | grep -qi 'assert' && { echo "FAIL: $name: assertion"; echo "$out"; fail=1; }
	fi
}

run except-self 'X.681 15.12' 'X CL ::= { S0 EXCEPT S0 }'
run intersect-disjoint 'X.681 15.12' 'X CL ::= { S0 ^ S2 }'
run nested-empty 'X.681 15.12' 'X CL ::= { (S0 | S1) EXCEPT (S1 | S0) }'
run all-except 'X.680 50.3' 'X CL ::= { ALL EXCEPT S0 }'
run all-except-paren 'X.680 50.3' 'X CL ::= { S0 | (ALL EXCEPT S1) }'
run itself 'X.681 12.2' 'X CL ::= { S0 | X }'
run other-class 'X.681 12.10' 'X CL ::= { S0 | O2 }'
run empty-operand - 'X CL ::= { (S0 EXCEPT S0) | S2 }'
run empty-extensible - 'X CL ::= { S0 EXCEPT S0, ... }'

[ $fail = 0 ] || exit 1
echo PASS
