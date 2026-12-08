#!/bin/sh

# An open type selected by a component that may be decoded after the
# component that leads to it (X.682 10.10; X.690 8.9.2, 8.11.2; X.691 19, 21;
# X.696 16): the decoders decode that component twice. This works when the
# component is a root component. When it is an extension addition or a [[ ]]
# group (its encoding is length-prefixed and decoded after the roots) and the
# identifier may follow it, the compiler refuses it with a message (exit
# status 70) rather than generate a decoder that selects no type.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

d="$(pwd)/.at-late.tmp"
mkdir -p "$d" || exit 99
fail=0

hdr='M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
C ::= CLASS { &id INTEGER UNIQUE, &Type } WITH SYNTAX { ID &id TYPE &Type }
S C ::= { { ID 1 TYPE BOOLEAN } | { ID 2 TYPE UTF8String } }
Idv ::= C.&id({S})
Val ::= C.&Type({S}{@id})'

# $1 name, $2 expected exit status, $3 text of the type
run() {
	name=$1; rc_want=$2; body=$3
	printf '%s\n' "$hdr
T ::= $body
END" > "$d/m.asn1"
	out=$(cd "$d" && "$asn1c" -S "$skel" -D "$d" m.asn1 2>&1)
	rc=$?
	[ $rc = "$rc_want" ] || { echo "FAIL: $name: exit status $rc, expected $rc_want"; echo "$out"; fail=1; }
	if [ "$rc_want" = 70 ]; then
		echo "$out" | grep -q 'FATAL: .*that may be decoded after the' || {
			echo "FAIL: $name: no refusal message"; echo "$out"; fail=1; }
	fi
	echo "$out" | grep -qi 'assert' && { echo "FAIL: $name: assertion"; echo "$out"; fail=1; }
}

inn='SEQUENCE { v C.&Type({S}{@id}) }'
id='id C.&id({S})'

run root-after 0 "SEQUENCE { s $inn, $id }"
run set-after 0 "SET { s $inn, $id }"
run id-first 0 "SEQUENCE { $id, s $inn }"
run link-ext-id-root 0 "SEQUENCE { $id, ..., s $inn, ..., a BOOLEAN }"
run link-ext-id-ext 70 "SEQUENCE { a BOOLEAN, ..., s $inn, $id }"
run link-group 70 "SEQUENCE { a BOOLEAN, ..., [[ s $inn ]], $id }"
run link-set-ext 70 "SET { a BOOLEAN, ..., s $inn, $id }"

[ $fail = 0 ] || exit 1
echo PASS
