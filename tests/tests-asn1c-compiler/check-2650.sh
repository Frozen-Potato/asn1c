#!/bin/sh

# A number, a name which is no enumerator of the type, a value of another type
# are no values of a parameter which an imported ENUMERATED type governs
# (X.683 8.12, X.680 20.8).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2650.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

for actual in 1 z n w y; do
	cat >"$tmp/m.asn1" <<EOT
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
IMPORTS E, G, P FROM M2;
n INTEGER ::= 1
w G ::= y
F ::= P{ $actual }
END
M2 DEFINITIONS ::= BEGIN
E ::= ENUMERATED { a, b, c }
G ::= ENUMERATED { x, y }
P{E:d} ::= SEQUENCE { f E DEFAULT d }
END
EOT
	if "$asn1c" -S "$skel" -E -F "$tmp/m.asn1" >/dev/null 2>"$tmp/err"; then
		echo "Not refused: $actual"
		fail=1
	fi
done

exit $fail
