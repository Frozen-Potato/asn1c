#!/bin/sh

# X.680 14.4: a name which its module neither assigns nor imports, taken from
# a module named in IMPORTS for another symbol. One such module: a warning,
# once for each name and module. Two: refused. The identifiers of an imported
# type where it governs (13.18) and the names in the text of another module's parameterized
# definition: nothing.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
top="$(cd "${top_srcdir}" && pwd)"
src="$top/tests/tests-asn1c-compiler"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2751.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

cat >"$tmp/lib.asn1" <<'EOM'
W1 DEFINITIONS AUTOMATIC TAGS ::= BEGIN
a INTEGER ::= 1
max INTEGER ::= 7
red INTEGER ::= 5
T1 ::= INTEGER (0..30)
CLS ::= CLASS { &id INTEGER UNIQUE, &Type } WITH SYNTAX { ID &id TYPE &Type }
obj CLS ::= { ID 1 TYPE BOOLEAN }
Set1 CLS ::= { obj }
VS INTEGER ::= { 1 | 2 }
END
W2 DEFINITIONS AUTOMATIC TAGS ::= BEGIN
b INTEGER ::= 2
max INTEGER ::= 70000
END
L DEFINITIONS AUTOMATIC TAGS ::= BEGIN
Num ::= INTEGER { max(9), red(3) }
En ::= ENUMERATED { max, red }
Bits ::= BIT STRING { max(0), red(1) }
S ::= SEQUENCE { n Num OPTIONAL, e En OPTIONAL }
END
W3 DEFINITIONS AUTOMATIC TAGS ::= BEGIN
S3 ::= SEQUENCE { c Deep OPTIONAL }
Deep ::= SEQUENCE OF CHOICE { n INTEGER { max(9) }, e ENUMERATED { red } }
END
EOM

# module NAME IMPORTS BODY
module() {
	printf '%s DEFINITIONS AUTOMATIC TAGS ::= BEGIN\nIMPORTS %s;\n%s\nEND\n' \
		"$1" "$2" "$3" >"$tmp/$1.asn1"
}
# run NAME EXIT: the output is in $tmp/NAME.err
run() {
	"$asn1c" -S "$top/skeletons" -E -F "$tmp/$1.asn1" "$tmp/lib.asn1" \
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

module V1 'a FROM W1' 'X ::= INTEGER (0..max)
Y ::= INTEGER { z(max) }
s SEQUENCE (SIZE(1..max)) OF BOOLEAN ::= { TRUE }
v INTEGER ::= max

'
run V1 0
count V1 1 '"max", used in module V1'
count V1 1 'it is taken from module W1'

module V2 'a FROM W1' 'X ::= T1
Y ::= SEQUENCE { i CLS.&id ({Set1}), t CLS.&Type ({Set1}{@i}) }
S2 CLS ::= { obj }
Z ::= INTEGER (VS)'
run V2 0
for n in T1 CLS Set1 obj VS; do count V2 1 "\"$n\", used in module V2"; done

# the name in an object written in braces
module V3 'a FROM W1' 'CL ::= CLASS { &id INTEGER UNIQUE }
Set CL ::= {
	{ &id 1 } |
	-- a comment with no name
	{ &id max }
}
X ::= CL.&id ({Set})'
run V3 0
count V3 1 '"max", used in module V3'

# two modules assign it: the order of the clauses decides nothing
module D1 'a FROM W1 b FROM W2' 'X ::= INTEGER (0..max)'
module D2 'b FROM W2 a FROM W1' 'X ::= SEQUENCE {
	f INTEGER (0..
		-- a comment
		max) }'
for m in D1 D2; do
	run $m 65
	count $m 1 'modules W1 and W2 each assign it'
done

# Imported identifiers count only where their type governs (13.18): elsewhere
# the name is the other one, also when an imported type has an identifier
# spelled so
module I1 'a FROM W1 b FROM W2 S3 FROM W3' 'X ::= INTEGER (0..max)'
run I1 65
count I1 1 'modules W1 and W2 each assign it'

# governed by the type of the identifier: nothing
module I2 'a FROM W1 b FROM W2 Num, En, Bits, S FROM L' 'N ::= Num (0..max)
T ::= SEQUENCE {
	a Num DEFAULT max,
	b En DEFAULT red,
	c Bits DEFAULT {max, red},
	d SEQUENCE OF Num (red..max) OPTIONAL }
v En ::= red
w Num ::= max
s S ::= { n max, e red }
U ::= S (WITH COMPONENTS { ..., n (0..max), e (red) })'
run I2 0
count I2 0 '14.4'

# identifiers of the type itself
module I3 'a FROM W1 b FROM W2' 'X ::= SEQUENCE {
	e ENUMERATED { red, green } DEFAULT red,
	n INTEGER { max(1) } DEFAULT max,
	b BIT STRING { red(0) } DEFAULT { red } }'
run I3 0
count I3 0 '14.4'

# comments and strings are not the name, and do not hide it
module C1 'a FROM W1 b FROM W2' 'X ::= INTEGER (0 .. /* { " /* */
  */ max)'
run C1 65

# names of another module's parameterized definitions, where they are used
for f in 2141-body-actual-of-type-in-pset-OK 2180-pset-actual-not-identifier-OK \
	2182-pset-objects-of-one-parameterized-type-OK \
	2202-pset-body-value-names-OK 2336-param-object-literal-words-OK \
	2552-print-objects-of-another-module-OK 2710-template-names-OK \
	2718-imported-enum-settings-OK; do
	"$asn1c" -S "$top/skeletons" -E -F "$src/$f.asn1" \
		>/dev/null 2>"$tmp/e.err" || { echo "FAIL: $f"; fail=1; }
	grep -F 'X.680 14.4' "$tmp/e.err" && { echo "FAIL: $f"; fail=1; }
done

exit $fail
