#!/bin/sh

# A selection type is printed by -E as it is written and read again; one of no
# CHOICE alternative, or a type which contains itself through it, is refused.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
src="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2513.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

"$asn1c" -S "$skel" -E "$src/2513-selection-type-OK.asn1" >"$tmp/p.asn1" || fail=1
grep -q 'e < d < CH' "$tmp/p.asn1" || { echo "not printed"; fail=1; }
"$asn1c" -S "$skel" -E "$tmp/p.asn1" >"$tmp/q.asn1" \
	&& "$asn1c" -S "$skel" -E -F "$tmp/p.asn1" >/dev/null \
	|| { echo "not read again"; fail=1; }

# $1 message, $2 assignments
refused() {
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\nEND\n' "$2" \
		>"$tmp/m.asn1"
	if "$asn1c" -S "$skel" -E -F "$tmp/m.asn1" >/dev/null 2>"$tmp/err" \
	   || ! grep -q "$1" "$tmp/err"; then
		echo "Not refused with \"$1\": $2"
		cat "$tmp/err"
		fail=1
	fi
}

refused "not a CHOICE with that alternative" 'CH ::= CHOICE { a NULL }
T ::= z < CH'
refused "not a CHOICE with that alternative" 'T ::= a < INTEGER'
refused "contains itself" 'CH ::= CHOICE { a SEQUENCE { y a < CH OPTIONAL }, b NULL }'
refused "contains itself" 'CH ::= CHOICE { a SEQUENCE { y b < CH, z a < CH OPTIONAL }, b NULL }
T ::= a < CH'

exit $fail
