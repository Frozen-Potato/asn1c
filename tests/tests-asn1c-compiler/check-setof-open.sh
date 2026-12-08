#!/bin/sh

# An open type that is the element of a SET OF or SEQUENCE OF is selected by
# a component of an enclosing SEQUENCE (X.682 10.10 a)). The decoders know
# that component only when it is declared before the list; the other
# placements (the identifier after the list, in a SET, a list in a CHOICE or
# in another list) are refused with a message (exit status 70) instead of a
# list of ANY or a wrong decoder.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

d="$(pwd)/.setof-open.tmp"
mkdir -p "$d" || exit 99
fail=0

hdr='M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
ATTR ::= CLASS { &id INTEGER UNIQUE, &Type } WITH SYNTAX { ID &id TYPE &Type }
S ATTR ::= { {ID 1 TYPE BOOLEAN} | {ID 2 TYPE INTEGER} }'
id='id ATTR.&id({S})'
el='ATTR.&Type({S}{@id})'

# $1 name, $2 expected exit status, $3 text of the message ("" for none), $4 type
run() {
	name=$1; rc_want=$2; want=$3; elem=$4
	printf '%s\n' "$hdr
T ::= $elem
END" > "$d/m.asn1"
	out=$(cd "$d" && "$asn1c" -S "$skel" -D "$d" m.asn1 2>&1)
	rc=$?
	[ $rc = "$rc_want" ] || { echo "FAIL: $name: exit status $rc, expected $rc_want"; echo "$out"; fail=1; }
	[ -z "$want" ] || echo "$out" | grep -q 'FATAL: .*'"$want" || {
		echo "FAIL: $name: no FATAL with \"$want\""; echo "$out"; fail=1; }
	echo "$out" | grep -qi 'assert' && { echo "FAIL: $name: assertion"; echo "$out"; fail=1; }
}

run ok 0 '' "SEQUENCE { $id, values SET OF $el }"
run ok-seqof 0 '' "SEQUENCE { a BOOLEAN, $id, values SEQUENCE OF $el OPTIONAL, ..., b BOOLEAN }"
run id-after 70 'after the component that holds' "SEQUENCE { values SET OF $el, $id }"
run in-set 70 'of the SET' "SET { $id, values SET OF $el }"
run alone 70 'not supported' "SET OF $el"
run in-choice 70 'not supported' "CHOICE { a SEQUENCE { $id, v SET OF $el }, b BOOLEAN, c SET OF $el }"
run after-marker 0 '' "SEQUENCE { $id, ..., values SET OF $el }"
run in-group 0 '' "SEQUENCE { $id, ..., [[ values SET OF $el ]] }"
run id-in-ext 0 '' "SEQUENCE { ..., $id, values SET OF $el }"
run nested-of 70 'not supported' "SEQUENCE { $id, l SEQUENCE OF SET OF $el }"
run unknown-id 70 'Can not find' "SEQUENCE { $id, values SET OF ATTR.&Type({S}{@zz}) }"

[ $fail = 0 ] || exit 1
echo PASS
