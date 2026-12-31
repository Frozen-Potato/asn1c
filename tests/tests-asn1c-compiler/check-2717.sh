#!/bin/sh
# A name of the body of a parameterized definition which is taken from the
# module which uses it is warned of where the instance is made (X.680 14.4),
# also when it is an identifier somewhere else.  A name which is an identifier
# of the type it is written for is not.
set -eu

top_srcdir=${top_srcdir:-../..}
top_builddir=${top_builddir:-../..}
asn1c=${ASN1C:-$(cd "$top_builddir" && pwd)/asn1c/asn1c}
skel=$(cd "$top_srcdir" && pwd)/skeletons
tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2717.XXXXXX") || exit 99
cd "$tmp" || exit 99

# run body-assignment use-imports use-assignments
run() {
    cat >m.asn1 <<EOM
Body DEFINITIONS AUTOMATIC TAGS ::= BEGIN
CL ::= CLASS { &id INTEGER UNIQUE, &Type OPTIONAL, &e E OPTIONAL,
    &n N OPTIONAL, &s Sq OPTIONAL }
    WITH SYNTAX { ID &id [TYPE &Type] [ENUM &e] [NUM &n] [SQ &s] }
E ::= ENUMERATED { red, green }
N ::= INTEGER { five(5) }
Sq ::= SEQUENCE { red E OPTIONAL, five N OPTIONAL }
$1
END
Use DEFINITIONS AUTOMATIC TAGS ::= BEGIN
IMPORTS $2 FROM Body;
$3
END
Other DEFINITIONS ::= BEGIN
F ::= ENUMERATED { undef }
END
EOM
    if ! "$asn1c" -S "$skel" -EF m.asn1 >out 2>err; then
        echo "FAIL: $1 refused"
        cat err
        exit 1
    fi
}

use='T ::= SEQUENCE { a CL.&id ({Set{1}}), v CL.&Type ({Set{1}}{@a}) OPTIONAL }'
set='Set{INTEGER:p} CL ::='

warned() {
    run "$@"
    if ! grep -Fq '"undef" in the parameterized definition' err; then
        echo "FAIL: $1: no warning"
        cat err
        exit 1
    fi
}

quiet() {
    run "$@"
    if grep -Fq '(X.680 14.4)' err; then
        echo "FAIL: $1: warned"
        cat err
        exit 1
    fi
}

warned "$set { {ID p} | {ID undef} }" 'CL, Set' "undef INTEGER ::= 2
$use"
warned "$set { {ID p} | undef }" 'CL, Set' "undef CL ::= {ID 9}
$use"
warned "$set { {ID p TYPE INTEGER (0..undef)} }" 'CL, Set' \
    "undef INTEGER ::= 2
$use"
warned 'po{INTEGER:p} CL ::= { ID undef }' 'CL, po' "undef INTEGER ::= 2
S CL ::= { po{1} }"
warned 'P{INTEGER:p} ::= SEQUENCE { a CL.&id ({ {ID p} | {ID undef} }) }' \
    'P' "undef INTEGER ::= 2
T ::= P{1}"

values='red INTEGER ::= 2
five INTEGER ::= 3
green INTEGER ::= 4'
quiet "$set { {ID p ENUM red NUM five} }" 'CL, Set' "$values
$use"
quiet "$set { {ID p SQ {red green, five five}} }" 'CL, Set' "$values
$use"
quiet "$set { {ID p TYPE E (red | green)} | {ID 2 TYPE N (five..10)} }" \
    'CL, Set' "$values
$use"
quiet "$set { {ID p TYPE SEQUENCE { a E DEFAULT red, b N DEFAULT five }} }" \
    'CL, Set' "$values
$use"
quiet "$set { {ID p TYPE SEQUENCE { red E, five N }} }" 'CL, Set' "$values
$use"
quiet 'P{INTEGER:p} ::= SEQUENCE { a E DEFAULT red, c N DEFAULT five,
    y CL.&id ({ {ID p SQ {red green}} | {ID 9 ENUM red NUM five} }) }' \
    'P' "$values
T ::= P{1}"
quiet 'po{INTEGER:p} CL ::= { ID p NUM five }' 'CL, po' "$values
S CL ::= { po{1} }"

cd / && rm -rf "${tmp:?}"
echo "PASS: warnings for names taken from the using module"
