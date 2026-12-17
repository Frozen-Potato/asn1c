#!/bin/sh

# The tables of an information object set hold their values as the C
# structures of the types: the OCTET_STRING_t of an OCTET STRING, a character
# string, UTCTime, GeneralizedTime or one of the four time types, and the
# BIT_STRING_t of a BIT STRING, have a parsing context (_asn_ctx) after the
# members written, and an initializer that leaves it out makes -Wextra warn
# (-Wmissing-field-initializers). The generated C of every kind of value
# compiles without that warning, as C99 and as C89.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
# $cc may carry flags (e.g. "clang -std=gnu23"): use it unquoted.
cc="${CC:-cc}"

d="$(pwd)/.ioc-ctx-init.tmp"
mkdir -p "$d" || exit 99
cd "$d" || exit 99

# gcc and clang know the option; another compiler may not: nothing to test
echo 'int x;' > probe.c
wq="-Wextra -Wno-unused-parameter -Wmissing-field-initializers -Werror"
$cc -c $wq probe.c -o probe.o >/dev/null 2>&1 || { echo PASS; exit 0; }

cat > m.asn1 <<'EOF_ASN1'
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
C1 ::= CLASS { &id DATE UNIQUE }
C2 ::= CLASS { &id TIME-OF-DAY UNIQUE }
C3 ::= CLASS { &id DATE-TIME UNIQUE }
C4 ::= CLASS { &id DURATION UNIQUE }
C5 ::= CLASS { &id UTCTime UNIQUE }
C6 ::= CLASS { &id GeneralizedTime UNIQUE }
C7 ::= CLASS { &id OCTET STRING UNIQUE }
C8 ::= CLASS { &id UTF8String UNIQUE }
C9 ::= CLASS { &id BIT STRING UNIQUE }
C10 ::= CLASS { &id INTEGER UNIQUE, &v INTEGER (0..MAX), &w INTEGER (1..2) }
C11 ::= CLASS { &id OBJECT IDENTIFIER UNIQUE }
C12 ::= CLASS { &id RELATIVE-OID UNIQUE }
C13 ::= CLASS { &id IA5String UNIQUE }
C14 ::= CLASS { &id BMPString UNIQUE }
C15 ::= CLASS { &id REAL UNIQUE }
C17 ::= CLASS { &id BIT STRING {a(0),b(3)} UNIQUE }
C18 ::= CLASS { &id INTEGER UNIQUE, &v OCTET STRING, &w BIT STRING, &x OBJECT IDENTIFIER }
S1 C1 ::= { { &id "2020-01-01" } }
S2 C2 ::= { { &id "10:00:00" } }
S3 C3 ::= { { &id "2020-01-01T10:00:00" } }
S4 C4 ::= { { &id "P1D" } }
S5 C5 ::= { { &id "200101010000Z" } }
S6 C6 ::= { { &id "20200101000000Z" } }
S7 C7 ::= { { &id '0102'H } }
S8 C8 ::= { { &id "abc" } }
S9 C9 ::= { { &id '0101'B } }
S10 C10 ::= { { &id 1, &v 3, &w 1 } }
S11 C11 ::= { { &id {1 2 3} } }
S12 C12 ::= { { &id {1 2 3} } }
S13 C13 ::= { { &id "abc" } }
S14 C14 ::= { { &id "abc" } }
S15 C15 ::= { { &id 1.5 } }
S17 C17 ::= { { &id {a,b} } }
S18 C18 ::= { { &id 1, &v '01'H, &w '1'B, &x {1 2} } }
T1 ::= SEQUENCE { a C1.&id ({S1}), b C2.&id ({S2}), c C3.&id({S3}), d C4.&id({S4}),
  e C5.&id({S5}), f C6.&id({S6}), g C7.&id({S7}), h C8.&id({S8}), i C9.&id({S9}),
  j C10.&id({S10}), k C11.&id({S11}), l C12.&id({S12}), m C13.&id({S13}),
  n C14.&id({S14}), o C15.&id({S15}), q C17.&id({S17}), r C18.&id({S18}),
  s C18.&v({S18}{@r}), t C18.&w({S18}{@r}), u C18.&x({S18}{@r}) }
END
EOF_ASN1

"$asn1c" -S "$skel" -fcompound-names -D "$d" m.asn1 >gen.log 2>&1 || {
	echo "FAIL: asn1c"; cat gen.log; exit 1; }
fail=0
# the tables are really there (a regression of the test, not of the code)
grep -q 'static const OCTET_STRING_t asn_VAL_' T1.c || {
	echo "FAIL: no OCTET_STRING_t value in T1.c"; fail=1; }
grep -q 'static const BIT_STRING_t asn_VAL_' T1.c || {
	echo "FAIL: no BIT_STRING_t value in T1.c"; fail=1; }
$cc -c -I"$d" -I"$skel" -Wall $wq -o T1.o T1.c >cc.log 2>&1 || {
	echo "FAIL: T1.c"; cat cc.log; fail=1; }
# C89 where the compiler takes the option
std="-std=c89"
if $cc -c $std probe.c -o probe.o >/dev/null 2>&1; then
	$cc -c -I"$d" -I"$skel" $std -Wno-long-long $wq -o T1c89.o T1.c >cc89.log 2>&1 || {
		echo "FAIL: T1.c as C89"; cat cc89.log; fail=1; }
fi
[ $fail = 0 ] || exit 1
echo PASS
