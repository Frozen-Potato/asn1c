#!/bin/sh
# The line of an assignment, a member and a class field is the line of its name.
set -u
top_builddir=${top_builddir:-../..}
top_srcdir=${top_srcdir:-../..}
asn1c=$(cd "$top_builddir" && pwd)/asn1c/asn1c
skel=$(cd "$top_srcdir" && pwd)/skeletons
d=$(pwd)/.tmp.check-1592.$$
trap 'rm -rf "$d"' EXIT
mkdir "$d" || exit 99
cd "$d" || exit 99
fail=0

cat >lines.asn1 <<'ASN'
M DEFINITIONS AUTOMATIC TAGS ::=
BEGIN
T1 ::= INTEGER

T2
  ::= -- comment
  [1] BOOLEAN

T3 ::= SEQUENCE OF
  INTEGER

T4 ::= INTEGER
  (0..5)

T5 ::= SEQUENCE {
  m1 INTEGER,
  m2
   BOOLEAN OPTIONAL,
  ...,
  m3 SEQUENCE {
    m4 NULL
  }
}

T6 ::= CHOICE {
  a1 INTEGER,
  a2 NULL }

T7 { X } ::= SEQUENCE { x X }

CL ::= CLASS {
  &id INTEGER UNIQUE,
  &Type
    OPTIONAL,
  &val BOOLEAN DEFAULT TRUE
}

v1 INTEGER
  ::= 5

VS INTEGER ::=
  { 1 | 2 }

T8 ::= INTEGER { a(1),
 b(2) }

T9 ::=
  T1

obj CL ::= { &id 1 }

Set CL ::= { obj }

T10 ::= SET OF
   SEQUENCE {
     z INTEGER }
END
ASN

"$asn1c" -S "$skel" -E -print-lines lines.asn1 >out 2>err || {
	echo "FAIL: lines refused"; cat err; exit 1; }
got=$(tr -d '\r' <out | awk '
	/^[ \t]*-- #line [0-9]+[ \t]*$/ { n = $3; next }
	n { printf "%s:%s ", $1, n; n = 0 }')
want='T1:3 T2:5 T3:9 T4:12 T5:15 m1:16 m2:17 ...,:19 m3:20 m4:21 T6:25 a1:26'
want="$want a2:27 T7{X}:29 x:29 CL:31 &id:32 &Type:33 &val:35 v1:38 VS:41"
want="$want T8:44 a(1),:44 b(2):45 T9:47 obj:50 Set:52 T10:54 z:56 "
[ "$got" = "$want" ] || { echo "FAIL: lines: $got"; fail=1; }

# more names in one type than any fixed memory of them holds
awk 'BEGIN {
	print "M DEFINITIONS AUTOMATIC TAGS ::= BEGIN"
	print "A ::= INTEGER"
	print "Long ::= SEQUENCE {"
	for(i = 0; i < 3000; i++) printf " m%d A,\n", i
	print " last A }"
	print "Long ::= INTEGER"
	print ""
	print "END" }' >long.asn1
"$asn1c" -S "$skel" -E -F long.asn1 >/dev/null 2>err
[ $? != 0 ] || { echo "FAIL: long: accepted"; fail=1; }
grep -q 'expression "Long" at line 3005 of module M' err &&
grep -q 'expression "Long" at line 3 of module M' err || {
	echo "FAIL: long: wrong lines"; cat err; fail=1; }

exit $fail
