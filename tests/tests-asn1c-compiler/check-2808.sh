#!/bin/sh

# X.680 53.4: an exception value which is a number or a DefinedValue is an
# integer, and in "Type : Value" the value is one of the type.

top_builddir="${top_builddir:-../..}"
top_srcdir="${top_srcdir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2808.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# $1: the assignments, which asn1c refuses with the clause
refuse() {
    cat >"$tmp/m.asn1" <<EOM
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
IMPORTS Ix, W{} FROM N;
b BOOLEAN ::= TRUE
s PrintableString ::= "x"
En ::= ENUMERATED { a, c }
e En ::= a
Flag ::= BOOLEAN
n INTEGER ::= 3
$1
END
N DEFINITIONS ::= BEGIN
Ix ::= INTEGER
b INTEGER ::= 1
w BOOLEAN ::= TRUE
W{INTEGER:k} ::= INTEGER (0..k, ... ! w)
END
EOM
    if "$asn1c" -S "$skel" -E -F "$tmp/m.asn1" >/dev/null 2>"$tmp/err" \
        || ! grep -q 'X\.680 53\.4' "$tmp/err"; then
        echo "FAIL: $1"
        head -3 "$tmp/err"
        fail=1
    fi
}

for v in b s e 'BOOLEAN : 3' 'INTEGER : TRUE' 'INTEGER : b' 'Flag : n' \
        'En : 7' 'NULL : 1' 'Ix : b'; do
    refuse "A ::= INTEGER (0..5, ... ! $v)"
done
refuse 'A ::= SEQUENCE { x INTEGER, ... ! b }'
refuse 'A ::= SET { x INTEGER, ... ! b }'
refuse 'A ::= CHOICE { x INTEGER, ... ! INTEGER : "y" }'
refuse 'A ::= ENUMERATED { x, ... ! b }'
refuse 'A ::= ENUMERATED { x, ... ! BOOLEAN : 1, y }'
refuse 'A ::= OCTET STRING (SIZE(1, ... ! b))'
refuse 'A ::= SEQUENCE OF INTEGER (0..5, ... ! b)'
refuse 'A ::= SEQUENCE { x INTEGER (0..5) (CONSTRAINED BY {} ! b) }'
# the actual parameters take the place of the dummies
refuse 'D{INTEGER:v} ::= INTEGER (0..5, ... ! BOOLEAN : v)
A ::= D{3}'
refuse 'D{BOOLEAN:v} ::= INTEGER (0..5, ... ! v)
A ::= D{TRUE}'
refuse 'D{BOOLEAN:v} ::= SEQUENCE { x INTEGER, ... ! v }
A ::= D{b}'
refuse 'D{T} ::= INTEGER (0..5, ... ! T : 3)
A ::= D{Flag}'
# a name in the body of another module means what it means there
refuse 'A ::= W{1}'

# what asn1c prints of the accepted modules is read again
ok="${top_srcdir}/tests/tests-asn1c-compiler/2808-exception-values-OK.asn1"
"$asn1c" -S "$skel" -E "$ok" >"$tmp/printed.asn1" 2>"$tmp/err" \
    && "$asn1c" -S "$skel" -E "$tmp/printed.asn1" >/dev/null 2>"$tmp/err" \
    || {
        echo "FAIL: printed module"
        head -3 "$tmp/err"
        fail=1
    }

exit $fail
