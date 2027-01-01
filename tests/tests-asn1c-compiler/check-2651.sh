#!/bin/sh

# A DEFAULT of OBJECT IDENTIFIER or RELATIVE-OID which is none of the single
# values of the type is refused (X.680 25.12, 51.2).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2651.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# $1 the type, $2 the DEFAULT
refused() {
	cat >"$tmp/m.asn1" <<EOT
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
s OBJECT IDENTIFIER ::= {1 0 3}
w OBJECT IDENTIFIER ::= {1 0 4}
A ::= $1
B ::= SEQUENCE { a A DEFAULT $2 }
END
EOT
	if "$asn1c" -S "$skel" -E -F "$tmp/m.asn1" >/dev/null 2>"$tmp/err" \
	   || ! grep -q 'outside the subtype' "$tmp/err"; then
		echo "Not refused: $1 DEFAULT $2"
		cat "$tmp/err"
		fail=1
	fi
}

refused 'OBJECT IDENTIFIER ({1 0 3})' '{1 0 4}'
refused 'OBJECT IDENTIFIER ({1 0 3} | {1 0 5})' '{iso standard 4}'
refused 'OBJECT IDENTIFIER (s)' '{1 0 4}'
refused 'OBJECT IDENTIFIER ({1 0 3})' 'w'
refused 'OBJECT IDENTIFIER ({iso standard 3})' '{1 0 3 1}'
refused 'RELATIVE-OID ({1 0 3})' '{1 0 4}'
# "..." adds no value to those listed (X.680 17.14)
refused 'OBJECT IDENTIFIER ({1 0 3}, ...)' '{1 0 4}'
refused 'RELATIVE-OID ({1 0 3}, ...)' '{1 0 4}'

exit $fail
