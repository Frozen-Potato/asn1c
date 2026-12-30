#!/bin/sh

# An instance of a parameterized value assignment which is refused gets the
# message of its cause, not also "Type p expects specialization" for each
# later lookup of its name (X.683 8.7, 9.6).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2611.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# refused CAUSE COUNT ASSIGNMENTS
refused() {
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\nEND\n' "$3" \
		>"$tmp/m.asn1"
	if "$asn1c" -S "$skel" -P "$tmp/m.asn1" >/dev/null 2>"$tmp/err"; then
		echo "accepted: $3"; fail=1
	elif ! grep -q "$1" "$tmp/err"; then
		echo "cause not said: $3"; fail=1
	elif [ "$(grep -c 'expects specialization' "$tmp/err")" != "$2" ]; then
		echo "not $2 lines on specialization: $3"; fail=1
		grep 'expects specialization' "$tmp/err"
	fi
}

refused 'exactly one actual parameter' 0 \
	'p{INTEGER:n} INTEGER ::= 5
A ::= INTEGER (0..p{5,6})'
refused 'within its own instances' 0 \
	'p{INTEGER:n} INTEGER ::= p{n}
A ::= INTEGER (0..p{5})'
# where the name is written without actual parameters, this is the cause
refused 'expects specialization' 1 \
	'p{INTEGER:n} INTEGER ::= 5
A ::= INTEGER (0..p)'

exit $fail
