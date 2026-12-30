#!/bin/sh

# A value which no object of a closed set has in the field is no value of the
# type of a table constraint (X.682 10.6 b, c); an extensible set permits it
# (X.681 12.9).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2635.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

compile() {
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\n%s\nEND\n' \
		"$pre" "$1" >"$tmp/m.asn1"
	"$asn1c" -S "$skel" -E -F "$tmp/m.asn1" >/dev/null 2>"$tmp/err"
}
# refused CAUSE ASSIGNMENTS
refused() {
	if compile "$2"; then
		echo "accepted: $2"; fail=1
	elif ! grep -q "$1" "$tmp/err"; then
		echo "cause not said: $2"; head -3 "$tmp/err"; fail=1
	fi
}
accepted() {
	compile "$1" || { echo "refused: $1"; head -3 "$tmp/err"; fail=1; }
}
pre='one INTEGER ::= 1'

cause='is in no object of the set'
# set TYPE FIELD ROW1 ROW2: a closed and an extensible set

# rows CLASSFIELD A B
rows() { echo "CL ::= CLASS { &id INTEGER UNIQUE, $1 }
S CL ::= { {&id 1, $2} | {&id 2, $3}$4 }"; }
# field TYPE ROWVALUE ROWVALUE BAD GOOD
field() {
	s=$(rows "&v $1" "&v $2" "&v $3")
	x=$(rows "&v $1" "&v $2" "&v $3" ", ...")
	refused "$cause" "$s
A ::= SEQUENCE { v CL.&v ({S}) DEFAULT $4 }"
	refused "$cause" "$s
A ::= SEQUENCE { i CL.&id ({S}), v CL.&v ({S}{@i}) DEFAULT $4 }"
	refused "$cause" "$s
Td ::= CL.&v ({S})
v Td ::= $4"
	accepted "$s
A ::= SEQUENCE { v CL.&v ({S}) DEFAULT $5 }"
	accepted "$x
A ::= SEQUENCE { v CL.&v ({S}) DEFAULT $4 }"
}
field INTEGER 1 2 9 one
field 'OCTET STRING' ''"'"'01'"'"'H' ''"'"'0A'"'"'H' ''"'"'09'"'"'H' ''"'"'00001010'"'"'B'
field 'BIT STRING' ''"'"'01'"'"'B' ''"'"'F'"'"'H' ''"'"'1'"'"'B' ''"'"'1111'"'"'B'
field 'OBJECT IDENTIFIER' '{1 2}' '{1 member-body(2) 5}' '{1 4}' '{1 2 5}'
field RELATIVE-OID '{1 2}' '{3}' '{3 1}' '{3}'
field BOOLEAN TRUE TRUE FALSE TRUE
field IA5String '"a"' '"b"' '"c"' '"b"'
field REAL 1.5 2 3.5 2.0
field 'ENUMERATED {a, b, c}' a b c b
field 'SEQUENCE { x INTEGER, y BOOLEAN OPTIONAL }' '{x 1}' '{x 2, y TRUE}' '{x 2}' '{x one}'
field 'SET OF INTEGER' '{1, 2}' '{3}' '{1}' '{2, 1}'
field 'SEQUENCE OF INTEGER' '{1, 2}' '{}' '{2, 1}' '{}'
field 'CHOICE { x INTEGER, y NULL }' 'x : 1' 'y : NULL' 'x : 2' 'y : NULL'
field UTCTime '"9912312359Z"' '"0001010000Z"' '"9901012359Z"' '"991231235900Z"'

# a value set field: the union of the sets of the rows
s=$(rows "&V OCTET STRING" "&V {'01'H}" "&V {'02'H | '03'H}")
refused "$cause" "$s
Td ::= CL.&V ({S})
A ::= SEQUENCE { v Td DEFAULT '09'H }"
refused "$cause" "$s
Top ::= CL.&V
A ::= SEQUENCE { v Top ({S}) DEFAULT '09'H }"
refused "$cause" "$s
Td ::= CL.&V ({S})
v Td ::= '09'H"
accepted "$s
Td ::= CL.&V ({S})
A ::= SEQUENCE { v Td DEFAULT '03'H }"
# not known, so accepted: a name alone as an arc, a row without a value
accepted 'CL ::= CLASS { &v OBJECT IDENTIFIER }
S CL ::= { {&v {iso standard 1}} }
A ::= SEQUENCE { v CL.&v ({S}) DEFAULT {1 0 1} }'
accepted 'CL ::= CLASS { &v INTEGER DEFAULT 4 }
S CL ::= { {&v 1} | {} }
A ::= SEQUENCE { v CL.&v ({S}) DEFAULT 4 }'

exit $fail
