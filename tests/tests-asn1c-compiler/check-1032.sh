#!/bin/sh

# The message for a value of an instance of a parameterized value assignment
# that is outside the subtype of its type prints the value with the actual
# parameters in the place of the dummy references and the instance as it is
# written in the use, not the text of the template and the name rep_P0 that
# the compiler gives the instance (X.683 9.2, 9.7).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
src="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-1032.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# $1 file, $2 the lines that must be in the message
run() {
	f=$1; shift
	if (cd "$tmp" && "$asn1c" -S "$skel" "$f" > /dev/null 2> err.txt); then
		echo "FAIL: $f is accepted"; fail=1; return
	fi
	if [ "$(grep -c 'FATAL:' "$tmp/err.txt")" != 1 ]; then
		echo "FAIL: $f: not one message"; cat "$tmp/err.txt"; fail=1
	fi
	for want in "$@"; do
		grep -F -q -- "$want" "$tmp/err.txt" \
			|| { echo "FAIL: $f: no '$want'"; cat "$tmp/err.txt"; fail=1; }
	done
	if grep -q -e '_P[0-9]' -e '{ v, v }' "$tmp/err.txt"; then
		echo "FAIL: $f: the message has the template or the name of the instance"
		cat "$tmp/err.txt"; fail=1
	fi
}

run "$src/1032-valinst-msg-SE.asn1" \
	'The value { 3, 3 } of "rep1032" at line 7' \
	'the instance rep1032 { 3, Li1032 (SIZE(1)) } of the parameterized value assignment rep1032, actual parameters at line 8' \
	'is outside the subtype of its type (the SIZE)'

# a DEFAULT: the same text
cat > "$tmp/d.asn1" <<'EOF_ASN'
M DEFINITIONS AUTOMATIC TAGS ::=
BEGIN
	Li ::= SEQUENCE OF INTEGER
	rep { INTEGER : v, Y } Y ::= { v, v }
	T ::= SEQUENCE { a Li DEFAULT rep { 4, Li (SIZE(3)) } }
END
EOF_ASN
run "$tmp/d.asn1" 'The value { 4, 4 } of "rep"' \
	'the instance rep { 4, Li (SIZE(3)) } of the parameterized value assignment rep'

exit $fail
