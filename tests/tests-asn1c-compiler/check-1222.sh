#!/bin/sh

# Row 506: the numbers of the ENUMERATED items without a number (X.680 20.3,
# 20.5, 20.6), given as text and as refusals:
# - a root item without a number takes the successive integers from 0 that no
#   named number of the root uses, wherever the named number stands (20.3);
# - an addition without a number takes the smallest value that the root does
#   not use and that is above the preceding additions (20.6);
# - the invalid examples of 20.5 are still refused with one message, a root
#   that names the same number twice too; an addition that is not above the
#   preceding additions too;
# - the same in a SEQUENCE, a SEQUENCE OF, a CHOICE and an instance of a
#   parameterized type.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-1222.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0
n=0

# ok  <text printed by -E -F, spaces squeezed> <definitions>
ok() {
	want=$1; def=$2
	n=$((n + 1))
	mkdir "$tmp/$n" || exit 99
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\nEND\n' "$def" > "$tmp/$n.asn1"
	out=$(cd "$tmp/$n" && "$asn1c" -S "$skel" -E -F "$tmp/$n.asn1" 2>&1)
	rc=$?
	[ $rc = 0 ] || { echo "FAIL: $def: refused"; echo "$out"; fail=1; return; }
	flat=$(printf '%s\n' "$out" | tr -s ' \t\n' ' ')
	case "$flat" in
	*"$want"*) ;;
	*) echo "FAIL: $def: no '$want'"; echo "$flat"; fail=1 ;;
	esac
}

# bad <the only FATAL text> <definitions>
bad() {
	want=$1; def=$2
	n=$((n + 1))
	mkdir "$tmp/$n" || exit 99
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\nEND\n' "$def" > "$tmp/$n.asn1"
	out=$(cd "$tmp/$n" && "$asn1c" -S "$skel" -E -F "$tmp/$n.asn1" 2>&1 >/dev/null)
	rc=$?
	[ $rc != 0 ] || { echo "FAIL: $def: accepted"; fail=1; return; }
	printf '%s\n' "$out" | grep -F -q -- "$want" \
		|| { echo "FAIL: $def: no '$want'"; echo "$out"; fail=1; }
}

# X.680 20.3
ok 'a(5), b(0), c(2) }' 'T ::= ENUMERATED { a(5), b, c(2) }'
ok 'a(1), b(0) }' 'T ::= ENUMERATED { a, b(0) }'
ok 'a(1), b(2), c(0), ..., d(3) }' 'T ::= ENUMERATED { a, b, c(0), ..., d }'
ok 'a(0), b(2), c(1), d(3) }' 'T ::= ENUMERATED { a(0), b(2), c, d }'
ok 'a(-1), b(0) }' 'T ::= ENUMERATED { a(-1), b }'
ok 'a(0), b(1), c(2) }' 'T ::= ENUMERATED { a, b, c }'
ok 'a(3), b(1), c(2) }' 'T ::= ENUMERATED { a(3), b(1), c(2) }'
ok 'a(0), b(1), c(5), d(2) }' 'T ::= ENUMERATED { a, b, c(5), d }'
# X.680 20.6
ok 'a(0), z(25), ..., d(1) }' 'T ::= ENUMERATED { a, z(25), ..., d }'
ok 'a(0), b(1), ..., c(3), d(4) }' 'T ::= ENUMERATED { a, b, ..., c(3), d }'
ok 'a(0), b(1), ..., c(2) }' 'T ::= ENUMERATED { a, b, ..., c }'
ok 'a(1), b(2), ..., c(0), d(3) }' 'T ::= ENUMERATED { a(1), b(2), ..., c, d }'
ok 'a(0), b(4), c(1), ..., d(2), e(3), f(5) }' 'T ::= ENUMERATED { a, b(4), c, ..., d(2), e, f }'
ok 'a(0), b(1), ... }' 'T ::= ENUMERATED { a, b, ... }'
# X.680 20.5, the valid examples
ok 'a(0), b(3), ..., c(1) }' 'T ::= ENUMERATED { a, b(3), ..., c(1) }'
ok 'a(0), b(1), ..., c(2) }' 'T ::= ENUMERATED { a, b, ..., c(2) }'
# in other types
ok 'ENUMERATED { p(3), q(1), r(0) }' 'T ::= SEQUENCE { x ENUMERATED { p(3), q, r(0) } }'
ok 'SEQUENCE OF ENUMERATED { s(2), t(0) }' 'T ::= SEQUENCE OF ENUMERATED { s(2), t }'
ok 'ENUMERATED { s(2), t(0) }' 'T ::= CHOICE { c ENUMERATED { s(2), t } }'
ok 'T ::= ENUMERATED { k(1), l(2), m(0) }' 'T ::= ENUMERATED { k(1), l, m(0) }
P { X } ::= SEQUENCE { f X }
U ::= P { T }'
ok 'x(0), y(2), z(1) }' 'T ::= SEQUENCE { f ENUMERATED { x, y(2), z } OPTIONAL }'

# X.680 20.5, the invalid examples, and the other refusals
bad 'collides with previous values' 'T ::= ENUMERATED { a, b, ..., c(0) }'
bad 'collides with previous values' 'T ::= ENUMERATED { a, b, ..., c, d(2) }'
bad 'collides with previous values' 'T ::= ENUMERATED { a(1), b(1) }'
bad 'collides with previous values' 'T ::= ENUMERATED { a(1), b, c(1) }'
ok 'a(2), b(3), c(1), d(0) }' 'T ::= ENUMERATED { a, b, c(1), d(0) }'
bad 'is not greater than previous values' 'T ::= ENUMERATED { a, ..., b(5), c(4) }'
bad 'Second extension marker' 'T ::= ENUMERATED { a, ..., b, ..., c }'
bad 'collides with previous values' 'T ::= SEQUENCE { x ENUMERATED { a(2), b(2) } }'

[ $fail = 0 ] && echo "check-1222: $n cases passed"
exit $fail
