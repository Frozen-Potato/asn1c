#!/bin/sh

# A number is no value of an ENUMERATED type (X.680 20.8, X.681 11.7 b,
# X.683 9.6): the number of an enumerator was accepted in an object.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2634.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

compile() {
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\n%s\nEND\n' \
		"$pre" "$1" >"$tmp/m.asn1"
	"$asn1c" -S "$skel" -E -F "$tmp/m.asn1" >/dev/null 2>"$tmp/err"
}
# refused CAUSE ASSIGNMENTS
refused() {
	if compile "$2"; then
		echo "accepted: $2"; fail=1
	elif ! grep -q "$1" "$tmp/err"; then
		echo "cause not said: $2"; head -3 "$tmp/err"; fail=1
	fi
}
accepted() {
	compile "$1" || { echo "refused: $1"; head -3 "$tmp/err"; fail=1; }
}
pre='E ::= ENUMERATED {a, b, c}
ev E ::= b
iv INTEGER ::= 1
c INTEGER ::= 1
CL ::= CLASS { &id INTEGER UNIQUE, &e E OPTIONAL, &i INTEGER OPTIONAL }'

cause='not a value of its ENUMERATED type'
refused "$cause.*write b" 'S CL ::= { {&id 1, &e 1} }'
refused "$cause" 'S CL ::= { {&id 1, &e iv} }'
refused "$cause" 'o{INTEGER:p} CL ::= {&id 1, &e p}
S CL ::= { o{1} }'
# an INTEGER actual parameter is no enumerator, whatever its name is
refused "$cause" 'o{INTEGER:p} CL ::= {&id 1, &e p}
S CL ::= { o{c} }'
refused "$cause" 'C2 ::= CLASS { &id INTEGER UNIQUE, &e E DEFAULT 1 }
S C2 ::= { {&id 1} }'
refused "$cause" 'C2 ::= CLASS { &id INTEGER UNIQUE, &S E }
S C2 ::= { {&id 1, &S {1 | 2}} }'
refused "$cause" 'o1 CL ::= {&id 1, &i 2}
o2 CL ::= {&id 2, &e o1.&i}'

accepted 'S CL ::= { {&id 1, &e b, &i 1} | {&id 2, &e ev, &i c} }'
accepted 'o{E:p} CL ::= {&id 1, &e p}
S CL ::= { o{b} }'
accepted 'o{E:p} CL ::= {&id 1, &e p}
S CL ::= { o{ev} }'
accepted 'o{E:p} CL ::= {&id 1, &e p}
S CL ::= { o{c} }'
accepted 'OS{E:p} CL ::= { {&id 1, &e p} }
A ::= SEQUENCE { i CL.&id ({OS{b}}), e CL.&e ({OS{b}}{@i}) }'
accepted 'T{E:p} ::= SEQUENCE { i CL.&id ({ {&id 1, &e p} }) }
A ::= T{a}'
accepted 'o1 CL ::= {&id 1, &e b}
o2 CL ::= {&id 2, &e o1.&e}'

exit $fail
