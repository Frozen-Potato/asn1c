#!/bin/sh
# A refused actual parameter is parsed once: one syntax error per bad instance,
# not one at every lookup of it (X.683 9.6).
set -u
top_builddir=${top_builddir:-../..}
top_srcdir=${top_srcdir:-../..}
asn1c=$(cd "$top_builddir" && pwd)/asn1c/asn1c
skel=$(cd "$top_srcdir" && pwd)/skeletons
d=$(pwd)/.tmp.check-1591.$$
trap 'rm -rf "$d"' EXIT
mkdir "$d" || exit 99
cd "$d" || exit 99
fail=0

module() {
	printf '%s DEFINITIONS ::=\nBEGIN\n%s\nEND\n' "$2" "$3" >"$1"
}

# expect <file> <syntax errors> <message> <count of it>
expect() {
	"$asn1c" -S "$skel" -E -F "$1" >/dev/null 2>err
	rc=$?
	[ $rc != 0 ] || { echo "FAIL: $1: accepted"; fail=1; }
	n=$(grep -c 'syntax error' err)
	[ "$n" = "$2" ] || { echo "FAIL: $1: $n syntax errors, not $2"; fail=1; }
	n=$(grep -c "$3" err)
	[ "$n" = "$4" ] || { echo "FAIL: $1: $n times '$3', not $4"; fail=1; }
}

ungov='P { T } ::= SEQUENCE { f T }'
gov='P { INTEGER:S } ::= SEQUENCE { f INTEGER (S) }'
module type.asn1 M "$ungov
Bad ::= P { { a 1 } }"
module nested.asn1 M "$ungov
Q { T } ::= SEQUENCE { g P { T } }
Bad ::= Q { { a 1 } }"
module two.asn1 M "$ungov
Bad ::= P { { a 1 } }
Bad2 ::= P { { a 1 } }"
module set.asn1 M "$gov
Bad ::= P { { a 1 } }"
module sets.asn1 M "$gov
Bad ::= SEQUENCE { x P { { a 1 } } OPTIONAL, y P { { a 1 } } }"
module objset.asn1 M "C ::= CLASS { &id INTEGER } WITH SYNTAX { ID &id }
P { C:S } ::= SEQUENCE { f C.&id({S}) }
Bad ::= P { { ID ID ID } }"
module inline.asn1 M "$gov
Bad ::= OCTET STRING (CONTAINING P { { a 1 } })"
module m1.asn1 M "$gov
Bad ::= P { { a 1 } }"
module m2.asn1 N "$gov
Bad ::= P { { a 1 } }"
cat m1.asn1 m2.asn1 >modules.asn1

expect type.asn1 1 'no governor' 1
expect nested.asn1 1 'no governor' 1
expect two.asn1 2 'no governor' 2
expect set.asn1 1 'Cannot parse value/object set' 1
expect sets.asn1 2 'Cannot parse value/object set' 2
expect objset.asn1 1 'Cannot parse value/object set' 1
expect inline.asn1 1 'Cannot parse value/object set' 1
expect modules.asn1 2 'Cannot parse value/object set' 2

exit $fail
