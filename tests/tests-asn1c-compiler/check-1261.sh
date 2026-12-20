#!/bin/sh

# Row 508: a message about an assignment that only names another type
# (Cy ::= CE, U ::= W { Q }) gives the line of the assignment, not the line
# of the token that follows it (the next definition or END); the line of an
# assignment of a constrained reference is the one it always was.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-1261.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# line <message> <module body>: asn1c -E -F gives exactly that message
line() {
	want=$1; body=$2
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\nEND\n' "$body" > "$tmp/m.asn"
	out=$(cd "$tmp" && "$asn1c" -S "$skel" -E -F m.asn 2>&1 >/dev/null | grep '^FATAL')
	[ "$out" = "FATAL: $want in m.asn" ] || {
		echo "FAIL: want '$want'"; echo "got '$out'"; fail=1; }
}

line 'Unknown type "Nope" referenced by "Cy" at line 4' '
Z0 ::= INTEGER
Cy ::= Nope


Z ::= INTEGER'
line 'Unknown type "Nope" referenced by "Cy" at line 2' 'Cy ::= Nope

Z ::= INTEGER'
line 'Unknown type "Wn" referenced by "U" at line 4' '
Z0 ::= INTEGER
U ::= Wn {
	INTEGER
}

Z ::= INTEGER'
line 'Unknown type "Wm" referenced by "V" at line 2' 'V ::= Wm { INTEGER }


Z ::= INTEGER'
line 'Unknown type "Nope" referenced by "Cy" at line 4' '
Z0 ::= INTEGER
Cy ::= Nope (1..3)


Z ::= INTEGER'
exit $fail
