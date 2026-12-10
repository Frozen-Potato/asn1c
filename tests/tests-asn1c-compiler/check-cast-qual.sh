#!/bin/sh

# The selector of an open type whose identifier is an OPTIONAL component (a
# pointer in the C structure) reads the pointer through const: the generated C
# compiles without a -Wcast-qual warning (the selector's cast to
# `const void *const *`), in a plain member, in a [[ ]] group, in a SET, in a
# CHOICE alternative and for an identifier of another type than INTEGER.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
cc="${CC:-cc}"

d="$(pwd)/.cast-qual.tmp"
mkdir -p "$d" || exit 99
cd "$d" || exit 99

# gcc and clang know the option; another compiler may not: nothing to test
echo 'int x;' > probe.c
"$cc" -c -Wcast-qual -Werror probe.c -o probe.o >/dev/null 2>&1 || {
	echo "SKIP: the compiler does not take -Wcast-qual -Werror"
	exit 0
}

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
Oid ::= SEQUENCE { id AO.&id({SO}) OPTIONAL, v AO.&Type({SO}{@id}) OPTIONAL }
Nest ::= SEQUENCE { inner SEQUENCE { id ATTR.&id({S}) OPTIONAL }, v ATTR.&Type({S}{@inner.id}) OPTIONAL }
END
EOF_ASN1

"$asn1c" -S "$skel" -fcompound-names -D "$d" m.asn1 >gen.log 2>&1 || {
	echo "FAIL: asn1c"; cat gen.log; exit 1; }
fail=0
for t in Opt Grp St Ch Oid Nest; do
	"$cc" -c -I"$d" -I"$skel" -Wall -Wcast-qual -Werror -o "$t.o" "$t.c" >cc.log 2>&1 || {
		echo "FAIL: $t.c"; cat cc.log; fail=1; }
done
# the selectors are really there (a regression of the test, not of the code)
grep -q 'const void \*const \*' Opt.c || { echo "FAIL: no selector in Opt.c"; fail=1; }
[ $fail = 0 ] || exit 1
echo PASS
