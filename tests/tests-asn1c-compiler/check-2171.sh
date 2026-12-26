#!/bin/sh
# KNOWN-ISSUES rows 743, 744, 745: a constructed DEFAULT which is no value of
# its type is refused; one which the generator cannot convert is left out with
# a warning, never silently.
set -eu
compiler=$(cd "${top_builddir:-../..}" && pwd)/asn1c/asn1c
skeletons=$(cd "${top_srcdir:-../..}" && pwd)/skeletons
dir=.check-2171.tmp
rm -rf .check-2171.tmp
mkdir .check-2171.tmp
cd "$dir"

# run <definitions> <type of the member> <DEFAULT>
run() {
    cat >m.asn1 <<MODULE
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
$1
T ::= SEQUENCE { a $2 DEFAULT $3, z NULL }
END
MODULE
    status=0
    out=$("$compiler" -S "$skeletons" -no-gen-example m.asn1 2>&1 >/dev/null) || status=$?
}
refused() {
    run "$1" "$2" "$3"
    if test "$status" = 0 || ! echo "$out" | grep -F "$4" >/dev/null; then
        echo "$2 DEFAULT $3 ($status): $out"
        exit 1
    fi
}
warned() {
    run "$1" "$2" "$3"
    if test "$status" != 0 || ! echo "$out" | grep -F "WARNING: The DEFAULT of member a " >/dev/null; then
        echo "$2 DEFAULT $3 ($status): $out"
        exit 1
    fi
}

refused '' 'SEQUENCE OF y INTEGER' '{ x 7 }' 'is not the identifier of the element type'
refused '' 'SEQUENCE OF INTEGER' '{ y 7 }' 'is not the identifier of the element type'
refused '' 'SEQUENCE OF y INTEGER' '{ y 7, 8 }' 'all values or all named values'
refused 'f BOOLEAN ::= TRUE' 'SEQUENCE OF INTEGER' '{ f }' 'is a value of BOOLEAN, not of INTEGER'
refused 'r SEQUENCE OF BOOLEAN ::= { TRUE }' 'SEQUENCE OF SEQUENCE OF INTEGER' '{ r }' 'is not identical to the SEQUENCE OF'
refused 'r SET OF INTEGER ::= { 1 }' 'SEQUENCE OF SEQUENCE OF INTEGER' '{ r }' 'is a value of SET OF, not of SEQUENCE OF'
refused 'r SEQUENCE OF INTEGER ::= { 9 }' 'SEQUENCE OF SEQUENCE OF INTEGER (0..3)' '{ r }' 'is outside the subtype'
refused 'E ::= ENUMERATED { a, b }
r E ::= a' 'SEQUENCE OF ENUMERATED { b, a }' '{ r }' 'is not identical to the ENUMERATED'
refused 'big INTEGER ::= 9
C ::= CLASS { &id INTEGER UNIQUE, &T } WITH SYNTAX { &id &T }
O C ::= { {1 SEQUENCE { d SEQUENCE OF INTEGER (0..3) DEFAULT { big } }} }
P ::= SEQUENCE { id C.&id({O}), v C.&T({O}{@id}) }' 'INTEGER' '0' 'is outside the subtype'
# a CONTAINING value is not converted (row 772)
warned '' 'SEQUENCE OF OCTET STRING (CONTAINING INTEGER)' '{ CONTAINING 1 }'

cd ..
rm -rf .check-2171.tmp
