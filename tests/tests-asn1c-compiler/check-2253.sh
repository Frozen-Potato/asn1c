#!/bin/sh

# Rows 773 and 780:
# - two types written in the objects of a set which have one C name but not one
#   structure are two members of the open type (row 813);
# - DEFAULT of EXTERNAL, EMBEDDED PDV and CHARACTER STRING is refused in a type
#   of a module; in a class field and in a type written in an object, where it
#   was left out without a word, there is a warning.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2253.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0
n=0

# try <exit: 0 or not> <text in the messages, or -> <definitions>
try() {
	rc_want=$1; want=$2; def=$3
	n=$((n + 1))
	mkdir "$tmp/$n" || exit 99
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\nEND\n' "$def" > "$tmp/$n.asn1"
	out=$(cd "$tmp/$n" && "$asn1c" -S "$skel" "$tmp/$n.asn1" 2>&1)
	rc=$?
	if [ "$rc_want" = 0 ]; then
		[ $rc = 0 ] || { echo "FAIL: $def: refused"; echo "$out"; fail=1; return; }
	else
		[ $rc != 0 ] || { echo "FAIL: $def: accepted"; fail=1; return; }
	fi
	if [ "$want" = - ]; then
		case "$out" in
		*WARNING*|*FATAL*) echo "FAIL: $def: a message"; echo "$out"; fail=1 ;;
		esac
	else
		case "$out" in
		*"$want"*) ;;
		*) echo "FAIL: $def: no '$want'"; echo "$out"; fail=1 ;;
		esac
	fi
}

set_of() {
	printf 'CL ::= CLASS { &id INTEGER UNIQUE, &T } WITH SYNTAX { ID &id TYPE &T }\n'
	printf 'Set CL ::= { { ID 1 TYPE %s } | { ID 2 TYPE %s } }\n' "$1" "$2"
	printf 'S ::= SEQUENCE { id CL.&id ({Set}), v CL.&T ({Set}{@id}) }\n'
}

# one structure
try 0 - "$(set_of 'SEQUENCE { m INTEGER (0..5) }' 'SEQUENCE { m INTEGER ( 0..5) }')"
try 0 - "$(set_of 'CHOICE { m INTEGER (0..5), n BOOLEAN }' 'CHOICE { m INTEGER (0..5) , n BOOLEAN }')"
# one C name, two structures
try 0 - "$(set_of 'SEQUENCE { m INTEGER (0..5) }' 'SEQUENCE { m INTEGER (0|5) }')"
try 0 - "$(set_of 'SEQUENCE { m INTEGER (0..5, ...) }' 'SEQUENCE { m INTEGER (0..5), ... }')"

D='is not generated: there is no comparison for'
CLS='CL ::= CLASS { &id INTEGER, &v EXTERNAL DEFAULT {} } WITH SYNTAX { ID &id [V &v] }'
try 0 "$D EXTERNAL" "$CLS
o CL ::= { ID 1 }
T ::= SEQUENCE { a INTEGER }"
try 0 "$D CHARACTER STRING" 'CL ::= CLASS { &id INTEGER, &v CHARACTER STRING DEFAULT {} } WITH SYNTAX { ID &id [V &v] }
T ::= SEQUENCE { a INTEGER }'
try 0 "$D EMBEDDED PDV" 'CL ::= CLASS { &id INTEGER, &T } WITH SYNTAX { ID &id TYPE &T }
Set CL ::= { { ID 1 TYPE SEQUENCE { a EMBEDDED PDV DEFAULT {} } } }
S ::= SEQUENCE { id CL.&id ({Set}), v CL.&T ({Set}{@id}) }'
try 0 "$D EXTERNAL" 'E ::= EXTERNAL
CL ::= CLASS { &id INTEGER, &v SEQUENCE { a E DEFAULT {} } OPTIONAL } WITH SYNTAX { ID &id [V &v] }
S ::= SEQUENCE { id CL.&id, v CL.&v }'
for t in EXTERNAL 'EMBEDDED PDV' 'CHARACTER STRING'; do
	try 1 'DEFAULT of a' "T ::= SEQUENCE { a $t DEFAULT {} }"
done

exit $fail
