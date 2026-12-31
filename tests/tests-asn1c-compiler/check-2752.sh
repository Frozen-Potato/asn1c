#!/bin/sh

# X.680 14.4, names which are assigned nowhere or are taken from the using
# module: a list of characters in a permitted alphabet is refused; CONSTRAINED
# BY in a parameterized type and the body of an object with a name of its own
# are warned of.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
top="$(cd "${top_srcdir}" && pwd)"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2752.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# run NAME EXIT BODY: the output is in $tmp/NAME.err
run() {
	printf '%s DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\nEND\n' \
		"$1" "$3" >"$tmp/$1.asn1"
	"$asn1c" -S "$top/skeletons" -E -F "$tmp/$1.asn1" \
		>/dev/null 2>"$tmp/$1.err"
	rc=$?
	if [ $rc != "$2" ]; then
		echo "FAIL: $1 exited $rc"; cat "$tmp/$1.err"; fail=1
	fi
}
# count NAME NUMBER TEXT
count() {
	n=$(grep -cF "$3" "$tmp/$1.err")
	if [ "$n" != "$2" ]; then
		echo "FAIL: $1 says $n times: $3"; cat "$tmp/$1.err"; fail=1
	fi
}

run F1 65 'T ::= IA5String (FROM({"ab", nochars}))'
run F2 65 'T ::= SEQUENCE { a IA5String (SIZE(1..2) ^ FROM({"ab", nochars})) }'
run F3 65 'P{INTEGER:n} ::= SEQUENCE { a INTEGER (0..n),
	b IA5String (FROM({"ab", nochars})) }
T ::= P{3}'
grep -qF 'names "nochars", which is not a defined value' "$tmp/F1.err" ||
	{ echo "FAIL: F1"; fail=1; }
# assigned in a module from which the module of the list imports nothing
run F5 65 'T ::= IA5String (FROM({"ab", far}))
END
Z DEFINITIONS ::= BEGIN
far IA5String ::= "xyz"'
# names which are assigned, and parameters
run F4 0 'T ::= IA5String (FROM({"ab", other}))
other IA5String ::= "c"
P{IA5String:s} ::= SEQUENCE { b IA5String (FROM({s, "x"})),
	c SEQUENCE { d IA5String (FROM({s})) } }
U ::= P{"ab"}'

run C1 0 'P{INTEGER:n} ::= SEQUENCE { a INTEGER (0..n),
	b BOOLEAN (CONSTRAINED BY {Undef : undefv}),
	c BOOLEAN (CONSTRAINED BY {undefv}) }
T ::= P{3}'
count C1 1 '"undefv" in CONSTRAINED BY'
count C1 1 '"Undef" in CONSTRAINED BY'
# text, built-in types, dummies and assigned names
run C2 0 'P{INTEGER:n} ::= SEQUENCE {
	a INTEGER (0..n) (CONSTRAINED BY {-- free text --}),
	b BOOLEAN (CONSTRAINED BY {INTEGER : n, BOOLEAN : other}),
	c BOOLEAN (CONSTRAINED BY {Other}) }
Other ::= BOOLEAN
other BOOLEAN ::= TRUE
T ::= P{3}'
count C2 0 '14.4'

# an object with a name of its own takes "undefv" of the using module
for body in '{ &id undefv }' '{ &id n, &T SEQUENCE { a INTEGER (0..undefv) } }'; do
	cat >"$tmp/o.asn1" <<EOM
Body DEFINITIONS AUTOMATIC TAGS ::= BEGIN
C ::= CLASS { &id INTEGER UNIQUE, &T OPTIONAL }
p{INTEGER:n} C ::= $body
END
Use DEFINITIONS AUTOMATIC TAGS ::= BEGIN
IMPORTS p{}, C FROM Body;
undefv INTEGER ::= 5
Zz ::= SEQUENCE { undefv NULL, x NULL }
o C ::= p{1}
T ::= SEQUENCE { i C.&id({o}) }
END
EOM
	"$asn1c" -S "$top/skeletons" -E -F "$tmp/o.asn1" >/dev/null 2>"$tmp/o.err" ||
		{ echo "FAIL: $body"; cat "$tmp/o.err"; fail=1; }
	count o 1 '"undefv" in the parameterized definition'
done

exit $fail
