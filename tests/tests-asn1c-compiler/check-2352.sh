#!/bin/sh

# Rows 836, 852: the table constraint of a defined type holds as well as the
# component relation (X.682 10.21). A list of the types which it allows is made
# only when it excludes a type of the set of the relation: not when the sets
# cannot differ or the first set is extensible. No warning.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2352.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

module() {
	cat <<EOT
ModuleLimit DEFINITIONS AUTOMATIC TAGS ::= BEGIN
	CL ::= CLASS { &id INTEGER UNIQUE, &Type } WITH SYNTAX { &id &Type }
	Sq ::= SEQUENCE { a INTEGER }
	Al ::= Sq
	Narrow CL ::= { {1 BOOLEAN} | {2 Sq} | {3 UTF8String} }
	Wide CL ::= { Narrow | {4 REAL} }
	Some CL ::= { {5 Al} | {6 UTF8String} }
	Open CL ::= { {1 BOOLEAN}, ... }
	Val ::= CL.&Type ({$1})
	T ::= SEQUENCE { id CL.&id ({$2}), v Val ({$2}{@id}) }
END
EOT
}

# first set, set of the relation, number of lists of allowed types
n=0
while read first second want; do
	n=$((n + 1))
	mkdir "$tmp/$n"
	module "$first" "$second" > "$tmp/$n/m.asn1"
	(cd "$tmp/$n" && "$asn1c" -S "$skel" -fcompound-names m.asn1) \
		> "$tmp/$n/log" 2>&1 || {
		echo "FAIL: $first $second refused"; cat "$tmp/$n/log"; exit 1; }
	got=$(grep -c '^static const unsigned char asn_TC_' "$tmp/$n/T.c")
	[ "$got" = "$want" ] || {
		echo "FAIL: $first $second: $got lists, not $want"; fail=1; }
	! grep 'table constraint' "$tmp/$n/log" || fail=1
done <<EOT
Narrow Narrow 0
Wide Narrow 0
Narrow Some 0
Narrow Wide 1
Open Wide 0
EOT

exit $fail
