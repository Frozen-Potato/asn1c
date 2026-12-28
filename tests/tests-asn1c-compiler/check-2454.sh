#!/bin/sh

# Comments are white-space also between the numbers of a Tuple or Quadruple
# (X.680 12.6.1, 41.8), block comments nest (12.6.4), and the lines inside
# them are counted.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
top="$(cd "${top_srcdir}" && pwd)"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2454.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

cat >"$tmp/m.asn1" <<'ASN'
M DEFINITIONS ::= BEGIN
a IA5String ::= { 4, 1 /* c */ }
b IA5String ::= { /* c */ 4 /* /* n */ */ , -- c -- 1 }
c UniversalString ::= { 0, 0, 0, 65 -- c -- }
d UniversalString ::= { 0, 0 /* a
b */ , 0, -- x
65 }
T ::= IA5String (FROM ({ {4,1 /* c */} }))
ASN
printf 'END\n' >>"$tmp/m.asn1"
"$asn1c" -S "$top/skeletons" -E -F "$tmp/m.asn1" >"$tmp/out" 2>"$tmp/err" \
	|| { echo "FAIL: refused"; cat "$tmp/err"; fail=1; }
for want in 'a IA5String ::= {4, 1}' 'b IA5String ::= {4, 1}' \
	'c UniversalString ::= {0, 0, 0, 65}' \
	'd UniversalString ::= {0, 0, 0, 65}' 'T ::= IA5String (FROM("A"))'; do
	grep -F "$want" "$tmp/out" >/dev/null \
		|| { echo "FAIL: no $want"; cat "$tmp/out"; fail=1; }
done

# the error is on line 6
printf 'M DEFINITIONS ::= BEGIN\nq UniversalString ::= { 0, 0, /* a\nb */ 0,\n-- z\n65 }\nA ::= Nothing\nEND\n' \
	>"$tmp/l.asn1"
"$asn1c" -S "$top/skeletons" -E -F "$tmp/l.asn1" >"$tmp/out" 2>"$tmp/err"
grep 'Nothing.*at line 6' "$tmp/err" >/dev/null \
	|| { echo "FAIL: line number"; cat "$tmp/err"; fail=1; }

exit $fail
