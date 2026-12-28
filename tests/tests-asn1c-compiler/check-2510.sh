#!/bin/sh

# A constraint with a value of the wrong kind (X.680 51.2.1, 51.2.2), or one
# which contradicts the constraint of a component's type (49.7), is refused.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2510.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# $1 message, $2 assignments
refused() {
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\nEND\n' "$2" \
		>"$tmp/m.asn1"
	if "$asn1c" -S "$skel" -E -F "$tmp/m.asn1" >/dev/null 2>"$tmp/err" \
	   || [ "$(grep -c "$1" "$tmp/err")" != 1 ]; then
		echo "Not refused once with \"$1\": $2"
		cat "$tmp/err"
		fail=1
	fi
}

kind="is not a value of"
for t in BOOLEAN NULL "ENUMERATED { a, b }" UTF8String "OBJECT IDENTIFIER" \
    "OCTET STRING" "BIT STRING" "SEQUENCE { x INTEGER }" \
    "CHOICE { x INTEGER }"; do
	refused "$kind" "T ::= $t (5)"
	refused "$kind" "B ::= SEQUENCE { m $t }
T ::= B (WITH COMPONENTS { ..., m (5) })"
done
refused "$kind" 'T ::= INTEGER ("a")'
refused "$kind" 'T ::= INTEGER (TRUE..5)'
refused "$kind" "T ::= BOOLEAN ('01'B)"
refused "$kind" 'iv INTEGER ::= 5
T ::= BOOLEAN (iv)'
refused "$kind" 'B ::= SEQUENCE { m REAL }
T ::= B (WITH COMPONENTS { ..., m (TRUE) })'

# A DEFAULT and a value assignment (X.680 25.12, 16.2)
for v in "UTF8String DEFAULT 5" "OCTET STRING DEFAULT TRUE" \
    "BIT STRING DEFAULT \"a\"" "OBJECT IDENTIFIER DEFAULT 5" \
    "SEQUENCE OF INTEGER DEFAULT 5"; do
	refused "$kind" "S ::= SEQUENCE { m $v }"
done
refused "$kind" 'v UTF8String ::= 5'
refused FATAL 'v BIT STRING ::= 1.5'

empty="is empty"
b='B ::= SEQUENCE { a INTEGER OPTIONAL, b BOOLEAN }
	(WITH COMPONENTS { ..., a ABSENT })'
s='S ::= SEQUENCE { p B }'
t='T ::= S (WITH COMPONENTS { ..., p (WITH COMPONENTS { ..., a PRESENT }) })'
refused "$empty" "$b
$s
$t"
refused "$empty" "$t
$s
$b"

exit $fail
