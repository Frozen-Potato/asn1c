#!/bin/sh

# Identifiers which a [[ ]] group repeats (X.680 25.14), and comments in the
# text of braces (X.680 12.6): a brace or "::=" in one, and a line comment
# before the end of a component value.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
top="$(cd "${top_srcdir}" && pwd)"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2030.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# run WANTED-EXIT-ZERO(yes|no) BODY
run() {
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\nEND\n' "$2" \
		>"$tmp/m.asn1"
	"$asn1c" -S "$top/skeletons" -E -F "$tmp/m.asn1" \
		>"$tmp/out" 2>"$tmp/err"
	rc=$?
	if [ $1 = yes ] && [ $rc != 0 ]; then
		echo "FAIL: refused: $2"; cat "$tmp/err"; fail=1
	fi
	if [ $1 = no ] && { [ $rc = 0 ] || [ $rc -gt 125 ]; }; then
		echo "FAIL: exit $rc: $2"; cat "$tmp/err"; fail=1
	fi
}
# clash COUNT BODY: so many messages, each for "x", with both lines
clash() {
	run no "$2"
	n=$(grep -c 'Clash detected: "x" at line [0-9]* has similar identifier with "x" at line [0-9]*' "$tmp/err")
	[ "$n" = "$1" ] || { echo "FAIL: $n messages, not $1: $2"; cat "$tmp/err"; fail=1; }
}

R='R ::= SEQUENCE { x BOOLEAN }'
clash 1 'S ::= SEQUENCE { x NULL, ..., [[ x BOOLEAN ]] }'
clash 1 'S ::= SET { x NULL, ..., [[ x BOOLEAN ]] }'
clash 1 'S ::= SEQUENCE { a NULL, ..., [[ x BOOLEAN ]], [[ x NULL ]] }'
clash 1 'S ::= SEQUENCE { a NULL, ..., [[ x BOOLEAN ]], x NULL }'
clash 1 'S ::= SEQUENCE { a NULL, ..., [[ x BOOLEAN ]], ..., x NULL }'
clash 1 'S ::= SEQUENCE { a NULL, ..., [[ x BOOLEAN, x NULL ]] }'
clash 1 "S ::= SEQUENCE { x NULL, ..., [[ COMPONENTS OF R ]] } $R"
clash 1 "S ::= SEQUENCE { COMPONENTS OF R, ..., [[ x NULL ]] } $R"
clash 1 "S ::= SEQUENCE { x NULL, COMPONENTS OF R, ..., [[ y NULL ]] } $R"
run yes 'S ::= SEQUENCE { x NULL, ..., [[ y SEQUENCE { x NULL, ..., [[ z NULL ]] } ]] }'

# Braces, "::=" and quotes in comments and strings of a braced value.
L='L ::= SEQUENCE SIZE(2) OF INTEGER (1..2)'
for c in '/* } , { */' '-- } , { --' '/* a /* " */ } */' '/* ::= */' \
	'-- - } --'; do
	run yes "$L  l L ::= { 1 $c, 2 $c }"
	run yes "$L  T ::= SEQUENCE { a L DEFAULT { 1 $c, 2 } }"
	run no "$L  T ::= SEQUENCE { a L DEFAULT { 1 $c, 5 } }"
done
# "----" is an empty comment: what follows it is not one (X.680 12.6.3).
run yes 'l L ::= { ---- 1, 2 } L ::= SEQUENCE OF INTEGER'
run yes 'l L ::= { 1 -- } ---- } --, 2 } L ::= SEQUENCE OF INTEGER'
S='T ::= SEQUENCE { x INTEGER (1..2), y IA5String (SIZE(4)) }'
run yes "$S  v T ::= { x 1, y \"}--{\" }"
run yes "$S  U ::= SEQUENCE { b T DEFAULT { x 1, y \"}/*{\" } }"

# A line comment before the end of a component value.
run yes "$S  v T ::= { x 1 -- c
 , y \"abcd\" -- d
 }"
run yes "$S  U ::= SEQUENCE { b T DEFAULT { x 2 -- }
 , y \"abcd\" } }"
run no "$S  U ::= SEQUENCE { b T DEFAULT { x 3 -- c
 , y \"abcd\" } }"

exit $fail
