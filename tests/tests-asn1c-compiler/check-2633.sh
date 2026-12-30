#!/bin/sh

# The values excluded by EXCEPT are values of the parent type too (X.680 50.2,
# 51.4): an end point outside of it was said in a FATAL line, the exclusion was
# left out and the exit status was 0.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2633.XXXXXX") || exit 99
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
pre='Big ::= INTEGER (20..30)
P ::= INTEGER (0..10, ..., 20..30)'

cause='not within a parent constraint range'
refused "$cause" 'A ::= INTEGER (0..10)(3..5 EXCEPT 20)'
refused "$cause" 'A ::= INTEGER (0..10)(0..10 EXCEPT 11..12)'
refused "$cause" 'A ::= INTEGER (0..10)((0..10) EXCEPT (-5..2))'
refused "$cause" 'A ::= INTEGER (0..10)(1 | (3..9 EXCEPT 11))'
refused "$cause" 'A ::= INTEGER (0..10)((1..9 EXCEPT 30) ^ (2..8))'
refused "$cause" 'A ::= INTEGER (0..10)((1..9) EXCEPT (2 EXCEPT 30))'
refused "$cause" 'A ::= INTEGER (0..10)(1..9 EXCEPT (2 | 30))'
refused "$cause" 'A ::= INTEGER (0..120|150|180..300)((101..214) EXCEPT (33..149))'
refused "$cause" 'A ::= P (5..8 EXCEPT 45)'
accepted 'A ::= INTEGER (0..10)(1..9 EXCEPT 3)'
accepted 'A ::= INTEGER (0..10)(MIN..5 EXCEPT MIN..2)'
accepted 'A ::= INTEGER (0..10)(0..10 EXCEPT 0<..<11)'
accepted 'A ::= INTEGER (0..10)(ALL EXCEPT (2..8))'
accepted 'A ::= INTEGER (0..120|150|180..300)((101..214) EXCEPT (33..150))'
accepted 'A ::= INTEGER (0..10)(3..5 EXCEPT INCLUDES Big)'
accepted 'A ::= INTEGER (Big)(21..25 EXCEPT 22)'
accepted 'A ::= IA5String (SIZE(1..5))(SIZE(1..5 EXCEPT 3))'
accepted 'A ::= IA5String (SIZE(1..5) EXCEPT SIZE(2))'
accepted 'A ::= IA5String (FROM("a".."f" EXCEPT "c"))'
accepted 'A ::= REAL (0..10)(1..5 EXCEPT 3)'

exit $fail
