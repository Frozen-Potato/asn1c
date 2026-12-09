#!/bin/sh

# X.682 10.14: if the referencing component is in a CHOICE type at any depth,
# a referenced component cannot be in a different alternative of the same
# CHOICE. "{@id}" with the id an alternative of the outermost CHOICE (10.10 a))
# and "{@..id}" with the id an alternative of the CHOICE one level up (10.10 b))
# put the open type in another alternative than the id: refused. The same
# alternative (a path "@a.id", or an id below the alternative) is accepted.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

d="$(pwd)/.at-choice.tmp"
mkdir -p "$d" || exit 99
fail=0

hdr='M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
C ::= CLASS { &id INTEGER UNIQUE, &Type } WITH SYNTAX { ID &id TYPE &Type }
S C ::= { { ID 1 TYPE BOOLEAN } | { ID 2 TYPE UTF8String } }'

# $1 name, $2 expected exit status (0, or 70 for any refusal), $3 text of the type
run() {
	name=$1; rc_want=$2; body=$3
	printf '%s\n' "$hdr
T ::= $body
END" > "$d/m.asn1"
	out=$(cd "$d" && "$asn1c" -S "$skel" -D "$d" m.asn1 2>&1)
	rc=$?
	if [ "$rc_want" = 0 ]; then
		[ $rc = 0 ] || { echo "FAIL: $name: exit status $rc, expected 0"; echo "$out"; fail=1; }
	else
		[ $rc != 0 ] || { echo "FAIL: $name: accepted, expected a refusal"; fail=1; }
		echo "$out" | grep -q 'FATAL: .*X.682 10.14' || {
			echo "FAIL: $name: no refusal message"; echo "$out"; fail=1; }
	fi
	echo "$out" | grep -qi 'assert' && { echo "FAIL: $name: assertion"; echo "$out"; fail=1; }
}

id='id C.&id({S})'
inn='SEQUENCE { v C.&Type({S}{@id}) }'

run top-alt-id 70 "CHOICE { $id, s $inn }"
run top-alt-id-after 70 "CHOICE { s $inn, $id }"
run up-alt-id 70 "SEQUENCE { c CHOICE { $id, s SEQUENCE { v C.&Type({S}{@..id}) } } }"
run up-alt-id-deep 70 "SEQUENCE { c CHOICE { $id, s SEQUENCE { x SEQUENCE { v C.&Type({S}{@...id}) } } } }"
run top-alt-id-two 70 "CHOICE { a BOOLEAN, $id, s $inn }"
# the holder has an "id" of its own: "@id" is still the alternative (10.10 a))
run top-alt-id-shadow 70 "CHOICE { $id, c SEQUENCE { $id, v C.&Type({S}{@id}) } }"
# the id and the open type in one alternative
run same-alt 0 "CHOICE { a SEQUENCE { $id, v C.&Type({S}{@.id}) }, b NULL }"
run same-alt-path 0 "CHOICE { a SEQUENCE { $id, s SEQUENCE { v C.&Type({S}{@a.id}) } }, b NULL }"
run same-alt-up 0 "CHOICE { a SEQUENCE { $id, s SEQUENCE { v C.&Type({S}{@..id}) } }, b NULL }"
run below-alt 0 "SEQUENCE { $id, c CHOICE { x BOOLEAN, y $inn } }"
run below-alt-up 0 "SEQUENCE { c CHOICE { a SEQUENCE { $id, s SEQUENCE { v C.&Type({S}{@..id}) } }, b NULL } }"

# the open type is an alternative of the CHOICE itself: the id may not be
# another alternative of it (10.14), but may be outside it (10.9)
run alt-open-same-choice 70 "SEQUENCE { c CHOICE { $id, v C.&Type({S}{@c.id}) } }"
run alt-open-same-choice-nested 70 "SEQUENCE { c CHOICE { $id, n CHOICE { v C.&Type({S}{@c.id}) } } }"
run alt-open-outside 0 "SEQUENCE { $id, c CHOICE { v C.&Type({S}{@id}), o BOOLEAN } }"
run alt-open-outside-after 0 "SEQUENCE { c CHOICE { v C.&Type({S}{@id}), o BOOLEAN }, $id }"
run alt-open-outside-up 0 "SEQUENCE { $id, s SEQUENCE { c CHOICE { v C.&Type({S}{@..id}), o NULL } } }"
run alt-open-in-list 0 "SEQUENCE { $id, l SEQUENCE OF CHOICE { v C.&Type({S}{@id}), o NULL } }"

[ $fail = 0 ] || exit 1
echo PASS
