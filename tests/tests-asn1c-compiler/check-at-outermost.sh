#!/bin/sh

# X.682 10.10 a): "@id" names a component of the OUTERMOST textually enclosing
# set, sequence or choice type; 10.10 b): "@.id" one of the innermost enclosing
# set or sequence type. The compiler looks "@id" up in the SEQUENCE or SET that
# holds the open type, which is the right one only when that is the outermost
# type. So:
#  - both have the identifier: refused (the inner one would be read);
#  - only the inner one has it (invalid, X.682 10.9): a warning, read as "@.id";
#  - "@.id", an identifier in the outermost type itself, a named type used in
#    another type, a [[ ]] group: no message.
# SEQUENCE OF, SET OF are no level (they are no set, sequence or choice type),
# a CHOICE or a SET is.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
srcdir_t="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-at-outermost.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# 1. The accepted module: two warnings, nothing refused.
mkdir "$tmp/ok" || exit 99
out=$(cd "$tmp/ok" && "$asn1c" -S "$skel" -fcompound-names "$srcdir_t/260-at-outermost-OK.asn1" 2>&1)
rc=$?
[ $rc = 0 ] || { echo "FAIL: 260-at-outermost-OK exited $rc"; echo "$out"; fail=1; }
n=$(echo "$out" | grep -c 'is not a component of the outermost type')
[ "$n" = 2 ] || { echo "FAIL: expected 2 warnings, got $n"; echo "$out"; fail=1; }
echo "$out" | grep -q 'FATAL' && { echo "FAIL: FATAL in 260-at-outermost-OK"; echo "$out"; fail=1; }
echo "$out" | grep 'WARNING: "@id": "id" is not a component of the outermost type WarnNested ' >/dev/null || {
	echo "FAIL: no warning for WarnNested"; fail=1; }
echo "$out" | grep 'WARNING: "@id": "id" is not a component of the outermost type WarnSeqOf ' >/dev/null || {
	echo "FAIL: no warning for WarnSeqOf"; fail=1; }
[ -f "$tmp/ok/WarnNested.c" ] || { echo "FAIL: WarnNested.c not written"; fail=1; }

# 2. Refused: the identifier is in the outermost type and in the holder.
refuse() {
	name=$1; shift
	mkdir "$tmp/$name" || exit 99
	printf '%s\n' "$1" > "$tmp/$name.asn1"
	out=$(cd "$tmp/$name" && "$asn1c" -S "$skel" "$tmp/$name.asn1" 2>&1)
	rc=$?
	[ $rc != 0 ] || { echo "FAIL: $name was accepted"; fail=1; }
	echo "$out" | grep -q 'refers to component "id" of the outermost type Outer (X.682 10.10 a))' || {
		echo "FAIL: $name: no refusal message"; echo "$out"; fail=1; }
}

hdr='M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
C ::= CLASS { &id INTEGER UNIQUE, &Type } WITH SYNTAX { &Type IDENTIFIED BY &id }
S C ::= { { INTEGER IDENTIFIED BY 1 } | { UTF8String IDENTIFIED BY 2 } }'
inn='id C.&id({S}), val C.&Type({S}{@id})'

mkdir "$tmp/file" || exit 99
out=$(cd "$tmp/file" && "$asn1c" -S "$skel" "$srcdir_t/260-at-outermost-nested-SE.asn1" 2>&1)
rc=$?
[ $rc != 0 ] || { echo "FAIL: 260-at-outermost-nested-SE was accepted"; fail=1; }
echo "$out" | grep -q 'refers to component "id" of the outermost type Outer (X.682 10.10 a))' || {
	echo "FAIL: 260-at-outermost-nested-SE: no refusal message"; echo "$out"; fail=1; }

refuse choice "$hdr
Outer ::= SEQUENCE { id C.&id({S}), c CHOICE { x SEQUENCE { $inn } } }
END"
refuse choice-outer "$hdr
Outer ::= CHOICE { id C.&id({S}), c SEQUENCE { $inn } }
END"
refuse set "$hdr
Outer ::= SET { id C.&id({S}), s SET { $inn } }
END"
refuse group "$hdr
Outer ::= SEQUENCE { id C.&id({S}), ..., [[ g SEQUENCE { $inn } ]] }
END"

[ $fail = 0 ] || exit 1
echo PASS
