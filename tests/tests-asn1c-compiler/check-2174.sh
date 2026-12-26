#!/bin/sh
# KNOWN-ISSUES rows 746 and 745: the size of a BIT STRING value without a
# NamedBitList counts its trailing 0 bits (X.680 22.6, 22.7); a value of a type
# which is not identical is no DEFAULT of it (X.680 C.4.1, C.6.1); broken input
# is refused without a crash.
set -eu
compiler=$(cd "${top_builddir:-../..}" && pwd)/asn1c/asn1c
skeletons=$(cd "${top_srcdir:-../..}" && pwd)/skeletons
dir=.check-2174.tmp
rm -rf .check-2174.tmp
mkdir .check-2174.tmp
cd "$dir"

# run <definitions> [imports]
run() {
    cat >m.asn1 <<MODULE
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
${2:-}
$1
END
N DEFINITIONS AUTOMATIC TAGS ::= BEGIN
EXPORTS L, v;
L ::= SEQUENCE OF INTEGER
v L ::= { 1 }
hidden L ::= { 2 }
END
MODULE
    status=0
    out=$("$compiler" -S "$skeletons" -no-gen-example m.asn1 2>&1 >/dev/null) || status=$?
}
accepted() {
    run "$1" "${2:-}"
    if test "$status" != 0; then
        echo "$1 ($status): $out"
        exit 1
    fi
}
# refused <definitions> <message> [imports]
refused() {
    run "$1" "${3:-}"
    if test "$status" != 65 || ! echo "$out" | grep -F "$2" >/dev/null; then
        echo "$1 ($status): $out"
        exit 1
    fi
}

z="z BIT STRING ::= '10'B"
refused "$z
y BIT STRING (SIZE(1)) ::= z" '(the SIZE)'
refused "$z
T ::= SEQUENCE { m BIT STRING (SIZE(1)) DEFAULT z }" '(the SIZE)'
refused "$z
T ::= SEQUENCE { m BIT STRING ('1'B) DEFAULT z }" 'is outside the subtype'
accepted "$z
y BIT STRING (SIZE(2)) ::= z
T ::= SEQUENCE { m BIT STRING (SIZE(2)) DEFAULT z }"
accepted "F ::= BIT STRING { a(0) }
$z
y F (SIZE(1)) ::= z
T ::= SEQUENCE { m F (SIZE(1)) DEFAULT z }"

same='Possibly incompatible type'
for b in 'SEQUENCE { c INTEGER }' 'SEQUENCE { a BOOLEAN }' \
    'SEQUENCE { a INTEGER OPTIONAL }' 'SEQUENCE { a INTEGER DEFAULT 1 }' \
    'SEQUENCE { a INTEGER, b NULL OPTIONAL }' 'SET { a INTEGER }'; do
    refused "r SEQUENCE { a INTEGER } ::= { a 1 }
T ::= SEQUENCE { m $b DEFAULT r }" "$same"
done
refused "P{X} ::= SEQUENCE OF X
r P{INTEGER} ::= { 1 }
T ::= SEQUENCE { m P{BOOLEAN} DEFAULT r }" "$same"
# identical CHOICE types have value mappings (X.680 C.4.1; row 775)
accepted "r CHOICE { a INTEGER } ::= a : 1
T ::= SEQUENCE { m CHOICE { a INTEGER } DEFAULT r }"
refused "r CHOICE { a INTEGER } ::= a : 1
T ::= SEQUENCE { m CHOICE { a BOOLEAN } DEFAULT r }" "$same"
refused "r SEQUENCE OF INTEGER (0..9) ::= { 7 }
T ::= SEQUENCE { m SEQUENCE OF INTEGER (0..5) DEFAULT r }" 'is outside the subtype'

t='T ::= SEQUENCE { m SEQUENCE OF INTEGER DEFAULT v }'
accepted "$t" 'IMPORTS v FROM N;'
refused "$t" 'FATAL' ''
refused "$t" 'FATAL' 'IMPORTS v FROM Nowhere;'
refused 'T ::= SEQUENCE { m SEQUENCE OF INTEGER DEFAULT w }' 'FATAL' 'IMPORTS w FROM N;'
refused 'T ::= SEQUENCE { m SEQUENCE OF INTEGER DEFAULT hidden }' 'FATAL' 'IMPORTS hidden FROM N;'
refused "r SEQUENCE { a Nope } ::= { a 1 }
T ::= SEQUENCE { m SEQUENCE { a Nope } DEFAULT r }" 'FATAL'

cd ..
rm -rf .check-2174.tmp
