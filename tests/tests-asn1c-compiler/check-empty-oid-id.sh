#!/bin/sh

# The id of an object of a table is a value of the id type of the class. The
# empty braces { } are no value of RELATIVE-OID (X.680 33.3: the value
# notation has at least one component, RelativeOIDComponentsList) and none of
# OBJECT IDENTIFIER (32.11: two or more), so the generator stops, and its
# message says it is about the value of the type: it does not call the id a
# DEFAULT (test 348).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-empty-oid-id.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# case <label> <id type> <id value> <expected text>
try() {
	label=$1; idt=$2; idv=$3; want=$4
	mkdir "$tmp/$label" "$tmp/$label/c" || exit 99
	cat >"$tmp/$label/m.asn" <<EOT
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
	CL ::= CLASS { &id $idt UNIQUE, &Value }
		WITH SYNTAX { ID &id VALUE &Value }
	S CL ::= { { ID $idv VALUE BOOLEAN } }
	T ::= SEQUENCE { id CL.&id ({S}), v CL.&Value ({S}{@id}) }
END
EOT
	out=$(cd "$tmp/$label" && "$asn1c" -S "$skel" -D c m.asn 2>&1)
	rc=$?
	if [ $rc = 0 ]; then
		echo "FAIL: $label accepted"; fail=1
	elif ! echo "$out" | grep -q -- "$want"; then
		echo "FAIL: $label: no \"$want\" in:"; echo "$out"; fail=1
	elif echo "$out" | grep -q "DEFAULT"; then
		echo "FAIL: $label: the message names a DEFAULT:"; echo "$out"; fail=1
	fi
}

try relative "RELATIVE-OID" '{ }' 'a value of a RELATIVE-OID needs at least one arc'
try oid "OBJECT IDENTIFIER" '{ }' 'a value of an OBJECT IDENTIFIER needs at least two arcs'
try oid1 "OBJECT IDENTIFIER" '{ 1 }' 'a value of an OBJECT IDENTIFIER needs at least two arcs'

# a value with an arc is fine
mkdir "$tmp/ok" "$tmp/ok/c" || exit 99
cat >"$tmp/ok/m.asn" <<'EOT'
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
	CL ::= CLASS { &id RELATIVE-OID UNIQUE, &Value }
		WITH SYNTAX { ID &id VALUE &Value }
	S CL ::= { { ID { 1 } VALUE BOOLEAN } }
	T ::= SEQUENCE { id CL.&id ({S}), v CL.&Value ({S}{@id}) }
END
EOT
(cd "$tmp/ok" && "$asn1c" -S "$skel" -D c m.asn >log 2>&1) || {
	echo "FAIL: { 1 } refused"; cat "$tmp/ok/log"; fail=1; }

[ $fail = 0 ] && echo PASS
exit $fail
