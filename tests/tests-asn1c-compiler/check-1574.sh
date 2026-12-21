#!/bin/sh
# A type defined twice in one module is reported as a clash of the two types
# (exit 65 with a message), also in a module with an OBJECT IDENTIFIER; two
# modules of one name are said to have different OIDs only when both have one.
set -eu
compiler=${top_builddir:-../..}/asn1c/asn1c
src=${top_srcdir:-../..}
file=.check-parsing.1574.tmp
fail=0
run() {
    status=0
    out=$("$compiler" -S "$src/skeletons" -E -F "$file" 2>&1 >/dev/null) || status=$?
    [ "$status" = 65 ] || { echo "FAIL: $1: exit $status, not 65"; fail=1; }
}
has() {
    printf '%s\n' "$out" | grep -F -- "$2" >/dev/null ||
        { echo "FAIL: $1: no '$2': $out"; fail=1; }
}
hasnot() {
    printf '%s\n' "$out" | grep -F -- "$2" >/dev/null &&
        { echo "FAIL: $1: '$2': $out"; fail=1; }
    return 0
}
for oid in '' ' { 1 2 3 }'; do
    printf '%s\n' "M1574$oid DEFINITIONS ::= BEGIN" 'T ::= INTEGER (1..2)' \
        'U ::= BOOLEAN' 'T ::= BOOLEAN' 'END' >"$file"
    run "one module$oid"
    has "one module$oid" 'clashes with expression "T"'
    hasnot "one module$oid" 'is defined twice'
done
printf '%s\n' 'M1574 DEFINITIONS ::= BEGIN' 'T ::= INTEGER (1..2)' 'END' \
    'M1574 { 1 2 } DEFINITIONS ::= BEGIN' 'T ::= INTEGER (1..2)' 'END' >"$file"
run "two modules, one OID"
has "two modules, one OID" 'ASN.1 module M1574 is defined more than once'
hasnot "two modules, one OID" 'different OBJECT IDENTIFIERs'
exit $fail
