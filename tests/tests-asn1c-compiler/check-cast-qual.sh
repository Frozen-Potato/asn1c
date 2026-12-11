#!/bin/sh

# The selector of an open type whose identifier is an OPTIONAL component (a
# pointer in the C structure) reads the pointer through const: the generated C
# compiles without a -Wcast-qual warning (the selector's cast to
# `const void *const *`), in a plain member, in a [[ ]] group, in a SET, in a
# CHOICE alternative and for an identifier of another type than INTEGER.
#
# The selector also names the C type of the identifier it reads: that is the
# type of the identifier (OBJECT_IDENTIFIER_t, UTF8String_t, ...), never the
# name of the member (an OPTIONAL "id" gave "id_t", which compiles only where
# a system header happens to define id_t, and "key" gave key_t). A system type
# cannot be redefined by a macro here, so the generated C is searched for a
# type named after a member.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
# $cc may carry flags (e.g. "clang -std=gnu23"): use it unquoted.
cc="${CC:-cc}"

d="$(pwd)/.cast-qual.tmp"
mkdir -p "$d" || exit 99
cd "$d" || exit 99

# gcc and clang know the option; another compiler may not: nothing to test
echo 'int x;' > probe.c
wq="-Wcast-qual -Werror"
$cc -c $wq probe.c -o probe.o >/dev/null 2>&1 || wq=""

cat > m.asn1 <<'EOF_ASN1'
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
ATTR ::= CLASS { &id INTEGER UNIQUE, &Type } WITH SYNTAX { ID &id TYPE &Type }
S ATTR ::= { {ID 1 TYPE BOOLEAN} | {ID 2 TYPE INTEGER} }
AO ::= CLASS { &id OBJECT IDENTIFIER UNIQUE, &Type } WITH SYNTAX { ID &id TYPE &Type }
SO AO ::= { {ID { 1 2 3 } TYPE BOOLEAN} | {ID { 1 2 4 } TYPE INTEGER} }
Opt ::= SEQUENCE { id ATTR.&id({S}) OPTIONAL, v ATTR.&Type({S}{@id}) OPTIONAL }
Grp ::= SEQUENCE { a INTEGER, ...,
	[[ id ATTR.&id({S}) OPTIONAL, v ATTR.&Type({S}{@id}) OPTIONAL ]] }
St ::= SET { id ATTR.&id({S}) OPTIONAL, v ATTR.&Type({S}{@id}) OPTIONAL }
Ch ::= CHOICE { a Opt, b SEQUENCE { id ATTR.&id({S}) OPTIONAL, v ATTR.&Type({S}{@id}) OPTIONAL } }
AR ::= CLASS { &id RELATIVE-OID UNIQUE, &Type } WITH SYNTAX { ID &id TYPE &Type }
SR AR ::= { {ID { 1 2 } TYPE BOOLEAN} }
AU ::= CLASS { &id UTF8String UNIQUE, &Type } WITH SYNTAX { ID &id TYPE &Type }
SU AU ::= { {ID "a" TYPE BOOLEAN} }
Alias ::= OBJECT IDENTIFIER
AA ::= CLASS { &id Alias UNIQUE, &Type } WITH SYNTAX { ID &id TYPE &Type }
SA AA ::= { {ID { 1 2 } TYPE BOOLEAN} }
Oid ::= SEQUENCE { id AO.&id({SO}) OPTIONAL, v AO.&Type({SO}{@id}) OPTIONAL }
Rel ::= SEQUENCE { key AR.&id({SR}) OPTIONAL, v AR.&Type({SR}{@key}) OPTIONAL }
Str ::= SEQUENCE { ident AU.&id({SU}) OPTIONAL, v AU.&Type({SU}{@ident}) OPTIONAL }
Als ::= SEQUENCE { key AA.&id({SA}) OPTIONAL, v AA.&Type({SA}{@key}) OPTIONAL }
Man ::= SEQUENCE { id AO.&id({SO}), v AO.&Type({SO}{@id}) }
SetO ::= SET { id AO.&id({SO}) OPTIONAL, v AO.&Type({SO}{@id}) OPTIONAL }
GrpO ::= SEQUENCE { a INTEGER, ...,
	[[ id AO.&id({SO}) OPTIONAL, v AO.&Type({SO}{@id}) OPTIONAL ]] }
ChO ::= CHOICE { a SEQUENCE { id AO.&id({SO}) OPTIONAL, v AO.&Type({SO}{@id}) OPTIONAL } }
NestO ::= SEQUENCE { inner SEQUENCE { id AO.&id({SO}) OPTIONAL }, v AO.&Type({SO}{@inner.id}) OPTIONAL }
Nest ::= SEQUENCE { inner SEQUENCE { id ATTR.&id({S}) OPTIONAL }, v ATTR.&Type({S}{@inner.id}) OPTIONAL }
END
EOF_ASN1

"$asn1c" -S "$skel" -fcompound-names -D "$d" m.asn1 >gen.log 2>&1 || {
	echo "FAIL: asn1c"; cat gen.log; exit 1; }
fail=0
for t in Opt Grp St Ch Oid Nest Rel Str Als Man SetO GrpO ChO NestO; do
	$cc -c -I"$d" -I"$skel" -Wall $wq -o "$t.o" "$t.c" >cc.log 2>&1 || {
		echo "FAIL: $t.c"; cat cc.log; fail=1; }
done
# the selectors are really there (a regression of the test, not of the code)
for f in *.c; do
	if grep -E 'const (id|key|ident|inner|v)_t \*' "$f" >/dev/null; then
		echo "FAIL: $f names the identifier type after a member"
		grep -E 'const (id|key|ident|inner|v)_t \*' "$f"; fail=1
	fi
done
# and the type read is the type of the identifier
grep -q 'const OBJECT_IDENTIFIER_t \*constraining_value' Oid.c || {
	echo "FAIL: no OBJECT_IDENTIFIER_t in Oid.c"; fail=1; }
grep -q 'const RELATIVE_OID_t \*constraining_value' Rel.c || {
	echo "FAIL: no RELATIVE_OID_t in Rel.c"; fail=1; }
grep -q 'const UTF8String_t \*constraining_value' Str.c || {
	echo "FAIL: no UTF8String_t in Str.c"; fail=1; }
grep -q 'const Alias_t \*constraining_value' Als.c || {
	echo "FAIL: no Alias_t in Als.c"; fail=1; }
grep -q 'const void \*const \*' Opt.c || { echo "FAIL: no selector in Opt.c"; fail=1; }
[ $fail = 0 ] || exit 1
echo PASS
