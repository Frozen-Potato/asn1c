#!/bin/sh
# KNOWN-ISSUES row 786: a type or value set whose constraint includes its own
# values was followed without end (a crash).  It is refused.  A set named
# twice, and a type which names itself in an inner constraint only (a recursive
# definition, X.680 3.8.61), are accepted.
set -eu
compiler=$(cd "${top_builddir:-../..}" && pwd)/asn1c/asn1c
skeletons=$(cd "${top_srcdir:-../..}" && pwd)/skeletons
rm -rf .check-2205.tmp
mkdir .check-2205.tmp
cd .check-2205.tmp

# Each type and set is followed once: these take no time (where there is no
# timeout(1), a regression hangs instead of failing).
limit=
if command -v timeout >/dev/null 2>&1; then limit="timeout 60"; fi

# run <definitions of M> [definitions after M]
run() {
    printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%b\nEND\n%b' "$1" "${2:-}" >m.asn1
    status=0
    out=$($limit "$compiler" -S "$skeletons" -E -F m.asn1 2>&1 >/dev/null) || status=$?
}
refused() {
    run "$@"
    if test "$status" != 65 ||
        ! echo "$out" | grep -F 'is defined in terms of itself' >/dev/null; then
        echo "$1 ($status): $out"
        exit 1
    fi
}
accepted() {
    run "$@"
    if test "$status" != 0; then
        echo "$1 ($status): $out"
        exit 1
    fi
}

refused 'A INTEGER ::= { B }\nB INTEGER ::= { A }\nC ::= INTEGER (A)'
refused 'A INTEGER ::= { A }'
refused 'A INTEGER ::= { 1 | B }\nB INTEGER ::= { 2 | C }\nC INTEGER ::= { 3 | A }'
refused 'A ::= INTEGER (B)\nB ::= INTEGER (A)'
refused 'A ::= INTEGER (INCLUDES A)'
refused 'A ::= IA5String (SIZE(B))\nB INTEGER ::= { B }'
refused 'A ::= IA5String (A)'
refused 'A ::= IA5String (FROM(B))\nB ::= IA5String (FROM(A))'
refused 'A ::= SEQUENCE (SIZE(1..2)) OF INTEGER (B)\nB ::= INTEGER (C)\nC ::= B (1..5)'
refused 'A ::= SEQUENCE { n INTEGER } (WITH COMPONENTS { ..., n (B) })\nB INTEGER ::= { B }'
refused 'T ::= SEQUENCE { n T OPTIONAL } (T)'
refused 'IMPORTS B FROM N;\nA INTEGER ::= { B }' \
    'N DEFINITIONS ::= BEGIN\nIMPORTS A FROM M;\nB INTEGER ::= { A }\nEND\n'

accepted 'B INTEGER ::= { 1 }\nA INTEGER ::= { B | B }\nD ::= INTEGER (B | A | B)\nE ::= D (D) (A)'
accepted 'T ::= SEQUENCE { n T OPTIONAL } (WITH COMPONENTS { ..., n (T) })'
accepted 'T ::= SEQUENCE { a T OPTIONAL, b T OPTIONAL, c T OPTIONAL, d T OPTIONAL,
    e T OPTIONAL, f T OPTIONAL, g T OPTIONAL, h T OPTIONAL } (WITH COMPONENTS
    { ..., a (T), b (T), c (T), d (T), e (T), f (T), g (T), h (T) })'
accepted 'R ::= SEQUENCE { x T, y T } (WITH COMPONENTS { ..., x (T), y (T) })
T ::= SEQUENCE { n T OPTIONAL, v INTEGER } (WITH COMPONENTS { ..., n (T), v (1..5) })'
accepted 'T ::= SEQUENCE { a U OPTIONAL, b U OPTIONAL } (WITH COMPONENTS { ..., a (U), b (U) })
U ::= SEQUENCE { a T OPTIONAL, b T OPTIONAL } (WITH COMPONENTS { ..., a (T), b (T) })'

# eight ways into itself at every step of the depth
refused 'CL ::= CLASS { &id INTEGER UNIQUE, &v INTEGER } WITH SYNTAX { ID &id V &v }
Sa CL ::= { Sa | Sa | Sa | Sa | Sa | Sa | Sa | Sa }
A ::= INTEGER (Sa.&v)'
# a parameterized set whose body leads back to it
refused 'CL ::= CLASS { &id INTEGER UNIQUE, &T } WITH SYNTAX { ID &id TYPE &T }
PS{C, T} C ::= { QS{C, T} | QS{C, T} }
QS{C, T} C ::= { PS{C, T} | {ID 1 TYPE T} }
S CL ::= { PS{CL, BOOLEAN} }'

cd ..
rm -rf .check-2205.tmp
