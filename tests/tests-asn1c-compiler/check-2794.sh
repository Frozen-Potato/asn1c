#!/bin/sh

# The DEFAULT of an open type is written as Type : Value (X.681 14.8): a value
# alone was accepted and dropped, it is refused.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2794.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# module "assignments": whether asn1c takes it
module() {
	cat > "$tmp/m.asn1" <<EOT
Module2794 DEFINITIONS AUTOMATIC TAGS ::= BEGIN
CL ::= CLASS { &id INTEGER UNIQUE, &T, &v &T OPTIONAL }
	WITH SYNTAX { ID &id TY &T [V &v] }
$1
END
EOT
	"$asn1c" -S "$skel" -E -F "$tmp/m.asn1" > "$tmp/log" 2>&1
}

for bad in 'T ::= SEQUENCE { a CL.&T DEFAULT 5 }' \
	'T ::= SEQUENCE { a CL.&v DEFAULT TRUE }' \
	'O ::= CL.&T  T ::= SEQUENCE { a O DEFAULT 5 }' \
	'P{INTEGER:x} ::= SEQUENCE { a CL.&T DEFAULT x }  U ::= P{5}'
do
	if module "$bad" || ! grep -F '(X.681 14.8)' "$tmp/log" > /dev/null; then
		echo "not refused: $bad"
		fail=1
	fi
done

for good in 'T ::= SEQUENCE { a CL.&T DEFAULT INTEGER : 5 }' \
	'P{CL.&T:x} ::= SEQUENCE { a CL.&T DEFAULT x }
w CL.&T ::= INTEGER : 5
U ::= P{w}'
do
	if ! module "$good"; then
		echo "refused: $good"
		fail=1
	fi
done

exit $fail
