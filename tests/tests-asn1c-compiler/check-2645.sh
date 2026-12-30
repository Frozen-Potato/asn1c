#!/bin/sh

# The value of an ENUMERATED type is an identifier (X.680 20.8): a number is
# refused in a value, a value set, a constraint, a DEFAULT of a class field
# and inside of a value of a structured type, as is the name of an INTEGER
# value there.  A ValueRange is not applicable to the type (X.680 51.4.2).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2645.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

module() {
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\n%s\nEND\n' \
		'E ::= ENUMERATED {a(1), b(2), c(5)}' "$1" >"$tmp/m.asn1"
	"$asn1c" -S "$skel" -E -F "$tmp/m.asn1" >/dev/null 2>"$tmp/err"
}

refused() {
	if module "$1" || ! grep -q "${2:-20\.8}" "$tmp/err"; then
		echo "Not refused: $1"
		cat "$tmp/err"
		fail=1
	fi
}

accepted() {
	if ! module "$1"; then
		echo "Refused: $1"
		cat "$tmp/err"
		fail=1
	fi
}

refused 'v E ::= 1'
refused 'F ::= E
v F ::= 2'
refused 'Vs E ::= {1 | 2}'
refused 'Vs E ::= {1..2}'
refused 'Vs E ::= {a | b}
Ws E ::= {Vs | 5}
A ::= SEQUENCE { e E (Ws) }'
refused 'A ::= E (1)'
refused 'A ::= E (1 | b)'
refused 'A ::= E (ALL EXCEPT 1)'
refused 'A ::= SEQUENCE OF E (1)'
refused 'u INTEGER ::= 1
A ::= E (u)'
refused 'S ::= SEQUENCE { e E }
A ::= S (WITH COMPONENTS { ..., e (1) })'
refused 'C ::= CLASS { &e E DEFAULT 1 }'
refused 'C ::= CLASS { &E E DEFAULT {1} }'
refused 'C ::= CLASS { &E E DEFAULT {a | 2} }'
refused 'v SEQUENCE { e E } ::= { e 1 }'
refused 'v SEQUENCE OF E ::= { a, 2 }'
refused 'v CHOICE { e E } ::= e : 1'
refused 'P { E : Vs } ::= SEQUENCE { e E (Vs) }
A ::= P { {1} }'
refused 'n INTEGER ::= 1
v SEQUENCE { e E } ::= { e n }'
refused 'n INTEGER ::= 1
v SEQUENCE OF E ::= { a, n }'
refused 'n INTEGER ::= 1
v CHOICE { e E } ::= e : n'
refused 'n INTEGER ::= 1
v SEQUENCE { e E } ::= { e M.n }'
refused 'A ::= E (a..b)' '51\.4\.2'
refused 'Vs E ::= {a..b}' '51\.4\.2'
refused 'C ::= CLASS { &E E DEFAULT {a..b} }' '51\.4\.2'

accepted 'w E ::= a
v SEQUENCE { e E } ::= { e w }
l SEQUENCE OF E ::= { w, M.w }
c CHOICE { e E } ::= e : w
d CHOICE { e E } ::= e : M.w
a INTEGER ::= 2
F ::= ENUMERATED { x, a }
s SEQUENCE { f F } ::= { f a }'

accepted 'v E ::= a
w E ::= v
Vs E ::= {a | b}
Ws E ::= {Vs | c}
A ::= E (a | v)
B ::= E (ALL EXCEPT a)
S ::= SEQUENCE { e E DEFAULT a, f E (a | b) DEFAULT w }
T ::= S (WITH COMPONENTS { ..., e (b) })
s S ::= { e b, f a }
l SEQUENCE OF E ::= { a, v }
x CHOICE { e E } ::= e : c
C ::= CLASS { &e E DEFAULT a, &E E DEFAULT {a | b} }
P { E : d, E : Ds } ::= SEQUENCE { e E (Ds) DEFAULT d }
U ::= P { b, {a | b} }'

# the value of another module, imported and as an external reference
cat >"$tmp/m.asn1" <<'EOT'
M1 DEFINITIONS AUTOMATIC TAGS ::= BEGIN
IMPORTS E, S, w FROM M2;
v S ::= { e w }
y S ::= { e M2.w }
c CHOICE { e E } ::= e : w
d CHOICE { e E } ::= e : M2.w
END
M2 DEFINITIONS AUTOMATIC TAGS ::= BEGIN
E ::= ENUMERATED { a, b }
S ::= SEQUENCE { e E }
w E ::= a
END
EOT
if ! "$asn1c" -S "$skel" -E -F "$tmp/m.asn1" >/dev/null 2>"$tmp/err"; then
	echo "Refused: an imported value"
	cat "$tmp/err"
	fail=1
fi

exit $fail
