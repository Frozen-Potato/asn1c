#!/bin/sh

# X.680 49.6: the exception specifications of 2400 compile; a constraint
# without an extension marker or a dummy reference which is no CONSTRAINED BY
# may not end with one.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
mods="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2400.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

(cd "$tmp" && "$asn1c" -S "$skel" -fcompound-names -gen-PER -gen-OER \
	"$mods"/2400-exception-specification-OK.asn1) > "$tmp/log" 2>&1 || {
	echo "FAIL: 2400 does not compile"; tail -3 "$tmp/log"; fail=1; }

refused() {
	cat > "$tmp/bad.asn1" <<EOF2
M DEFINITIONS ::= BEGIN
CL ::= CLASS { &id INTEGER UNIQUE }
Set CL ::= { { &id 1 }, ... }
$1
END
EOF2
	if "$asn1c" -E "$tmp/bad.asn1" > "$tmp/log" 2>&1; then
		echo "FAIL: accepted: $1"; fail=1
	elif ! grep -q 'X\.680 49\.6' "$tmp/log"; then
		echo "FAIL: message for: $1"; cat "$tmp/log"; fail=1
	fi
}

refused 'T ::= INTEGER (0..7 ! 5)'
refused 'T ::= SEQUENCE { id CL.&id ({Set} ! 5) }'
refused 'T ::= SEQUENCE { id CL.&id ({Set}), n CL.&id ({Set}{@id} ! 5) }'
refused 'T ::= SEQUENCE { a INTEGER OPTIONAL } (WITH COMPONENTS { ..., a PRESENT } ! 1)'
refused 'P{INTEGER:max} ::= SEQUENCE { a INTEGER (0..max), b INTEGER (0..7 ! 5) }'

exit $fail
