#!/bin/sh

# The module of an IMPORTS clause named by a value, "FROM M id", and WITH
# SUCCESSORS / WITH DESCENDANTS (X.680 13.1, 13.9, 13.16 f).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2502.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# Modules B (1), C (1 5), D (3) and E (1 2 0) below { 1 2 } each define T.
others='
B { iso(1) test(2) 1 } DEFINITIONS ::= BEGIN T ::= BOOLEAN END
C { iso(1) test(2) 1 5 } DEFINITIONS ::= BEGIN T ::= NULL END
D { iso(1) test(2) 3 } DEFINITIONS ::= BEGIN T ::= INTEGER END
E { iso(1) test(2) 1 2 0 } DEFINITIONS ::= BEGIN T ::= OCTET STRING END
V DEFINITIONS ::= BEGIN idB OBJECT IDENTIFIER ::= { iso(1) test(2) 3 } END'

# run IMPORTS-AND-ASSIGNMENTS
run() {
	rm -rf "$tmp/c"; mkdir "$tmp/c"
	printf 'A DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\nA ::= SEQUENCE { t T }\nEND\n%s\n' \
		"$1" "$others" >"$tmp/m.asn1"
	(cd "$tmp/c" && "$asn1c" -S "$skel" -R "$tmp/m.asn1" >"$tmp/log" 2>&1)
}

# takes MODULE IMPORTS: T is that of MODULE, also when -E output is read
takes() {
	if ! run "$2" || ! grep "[^A-Za-z_]$1_T_t" "$tmp/c/A.h" >/dev/null; then
		echo "FAIL: T is not of $1: $2"; cat "$tmp/log"; fail=1
		return
	fi
	"$asn1c" -S "$skel" -E "$tmp/m.asn1" >"$tmp/one" 2>>"$tmp/log" \
	&& "$asn1c" -S "$skel" -E "$tmp/one" >"$tmp/two" 2>>"$tmp/log" \
	&& cmp "$tmp/one" "$tmp/two" \
	&& (cd "$tmp/c" && "$asn1c" -S "$skel" -R "$tmp/one" >>"$tmp/log" 2>&1) \
	&& grep "[^A-Za-z_]$1_T_t" "$tmp/c/A.h" >/dev/null || {
		echo "FAIL: -E: $2"; cat "$tmp/log"; fail=1; }
}

# refuses TEXT IMPORTS
refuses() {
	if run "$2" || ! grep "$1" "$tmp/log" >/dev/null; then
		echo "FAIL: not refused: $2"; cat "$tmp/log"; fail=1
	fi
}

B='IMPORTS T FROM B { iso(1) test(2)'
takes D "$B 1 } WITH SUCCESSORS;"
takes D "$B 0 } WITH SUCCESSORS;"
takes C "$B 1 } WITH DESCENDANTS;"
takes B "IMPORTS T FROM B idB; idB OBJECT IDENTIFIER ::= { iso(1) test(2) 1 }"
takes B "IMPORTS T FROM B idB;
base OBJECT IDENTIFIER ::= { iso test(2) } idB OBJECT IDENTIFIER ::= { base 1 }"
takes D "IMPORTS T FROM B idB WITH SUCCESSORS;
n INTEGER ::= 1 idB OBJECT IDENTIFIER ::= { 1 2 n }"
takes D "IMPORTS idB FROM V T FROM B idB;"
takes D "IMPORTS T FROM B V.idB;"
takes D "IMPORTS T FROM D idB FROM V;"
# ParameterizedReference of a value reference: "idB{}" (X.683 9.1)
takes D "EXPORTS x{}; IMPORTS idB {} FROM V T FROM B idB;
x INTEGER ::= 1"
refuses 'Cannot find external module' "$B 4 } WITH SUCCESSORS;"
refuses 'Cannot find external module' \
	"IMPORTS T FROM B idB; idB OBJECT IDENTIFIER ::= { 1 2 99 }"
refuses 'need the object identifier' "IMPORTS T FROM B WITH SUCCESSORS;"
refuses 'SUCCESSORS or DESCENDANTS expected' "$B 1 } WITH OTHERS;"

# SUCCESSORS and DESCENDANTS are no reserved words (X.680 12.38)
others='SUCCESSORS DEFINITIONS ::= BEGIN T ::= NULL END'
run "IMPORTS T FROM SUCCESSORS;
DESCENDANTS ::= T" || { echo "FAIL: SUCCESSORS as a name"; cat "$tmp/log"; fail=1; }

exit $fail
