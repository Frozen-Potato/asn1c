#!/bin/sh

# "[n]" (X.680 31.2.1, 31.2.3): the same generated code as with the number,
# -E writes a form which is read again, and a reference which is no
# non-negative integer value is refused with a message.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2682.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

cat > "$tmp/ref.asn1" <<'EOT'
ModuleTagTwin DEFINITIONS IMPLICIT TAGS ::= BEGIN
	n INTEGER ::= 6
	m INTEGER ::= 8
	KIND ::= CLASS { &id INTEGER UNIQUE, &Type DEFAULT [n] INTEGER }
		WITH SYNTAX { &id [TYPE &Type] }
	Sa KIND ::= { { 1 } | { 2 TYPE INTEGER } }
	Fa ::= SEQUENCE { id KIND.&id({Sa}), v KIND.&Type({Sa}{@id}) }
	Ps{INTEGER:k} KIND ::= { { 8 TYPE SEQUENCE { z [k] INTEGER } } }
	F{KIND:S} ::= SEQUENCE { id KIND.&id({S}), v KIND.&Type({S}{@id}) }
	Fd ::= F{{Ps{n}}}
	D ::= SEQUENCE { d [m] INTEGER DEFAULT m,
		e [n] SEQUENCE { f [m] INTEGER OPTIONAL } OPTIONAL }
	C ::= CHOICE { a [m] INTEGER, b [n] NULL }
	S ::= SET { a [m] INTEGER, b [n] NULL }
	P{INTEGER:k} ::= SEQUENCE OF [k] INTEGER
	P1 ::= P{n}
	P2 ::= P{m}
END
EOT
sed -e 's/\[n\]/[6]/g' -e 's/\[m\]/[8]/g' "$tmp/ref.asn1" > "$tmp/num.asn1"

for m in ref num; do
	mkdir "$tmp/$m"
	cp "$tmp/$m.asn1" "$tmp/$m/m.asn1"
	(cd "$tmp/$m" && "$asn1c" -S "$skel" -fcompound-names -gen-PER -gen-OER \
		-no-gen-example m.asn1) > "$tmp/$m.log" 2>&1 || {
		echo "FAIL: $m refused"; cat "$tmp/$m.log"; exit 1; }
done
for f in "$tmp"/ref/*.[ch]; do
	b=${f##*/}
	[ -L "$f" ] || [ -f "$skel/$b" ] || cmp -s "$f" "$tmp/num/$b" || {
		echo "FAIL: $b differs"; fail=1; }
done

"$asn1c" -S "$skel" -E "$tmp/ref.asn1" > "$tmp/e.asn1" 2> "$tmp/e.log" \
	&& grep -q 'z \[k\] INTEGER' "$tmp/e.asn1" \
	&& "$asn1c" -S "$skel" -E "$tmp/e.asn1" > /dev/null 2>> "$tmp/e.log" \
	|| { echo "FAIL: -E"; cat "$tmp/e.log"; fail=1; }

# refused <why> <assignments>
refused() {
	printf 'M DEFINITIONS ::= BEGIN\n%s\nEND\n' "$2" > "$tmp/bad.asn1"
	"$asn1c" -S "$skel" -P "$tmp/bad.asn1" > /dev/null 2> "$tmp/bad.log"
	rc=$?
	if [ $rc != 65 ] || ! grep -q "The tag number .* $1" "$tmp/bad.log"; then
		echo "FAIL: $2 (exit $rc)"; cat "$tmp/bad.log"; fail=1
	fi
}
refused 'is not defined' 'T ::= [u] INTEGER'
refused 'is not defined' 'N ::= INTEGER { one(1) } T ::= [one] INTEGER'
refused 'is not defined' 'P{INTEGER:k} ::= [zz] INTEGER'
refused 'is not of type INTEGER' 'b BOOLEAN ::= TRUE T ::= [b] INTEGER'
refused 'is not of type INTEGER' \
	'E ::= ENUMERATED { a(1) } e E ::= a T ::= [e] INTEGER'
refused 'is negative' 'm INTEGER ::= -1 T ::= [m] INTEGER'
refused 'is negative' 'P{INTEGER:k} ::= [k] INTEGER T ::= P{-3}'
refused 'is defined in terms of itself' \
	'a INTEGER ::= b b INTEGER ::= a T ::= [a] INTEGER'

# a parameterized value assignment has no constant of its own (X.683 8.1)
printf 'M DEFINITIONS ::= BEGIN\none INTEGER ::= 1\n%s\nEND\n' \
	'val{INTEGER:k} INTEGER ::= one' > "$tmp/pv.asn1"
mkdir "$tmp/pv"
(cd "$tmp/pv" && "$asn1c" -S "$skel" -no-gen-example ../pv.asn1) \
	> "$tmp/pv.log" 2>&1 && ! grep -qw val "$tmp/pv/asn_constant.h" \
	|| { echo "FAIL: a constant for val"; cat "$tmp/pv.log"; fail=1; }

exit $fail
