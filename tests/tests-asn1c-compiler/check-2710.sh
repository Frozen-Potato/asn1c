#!/bin/sh
# A reference in the body of a parameterized definition which its module
# neither assigns nor imports is refused, also when the module which uses the
# definition assigns it (X.680 14.4).
set -eu

srcdir=${srcdir:-.}
top_srcdir=${top_srcdir:-../..}
top_builddir=${top_builddir:-../..}
asn1c=${ASN1C:-$(cd "$top_builddir" && pwd)/asn1c/asn1c}
skel=$(cd "$top_srcdir" && pwd)/skeletons
srcabs=$(cd "$srcdir" && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2710.XXXXXX") || exit 99
cd "$tmp" || exit 99

if ! "$asn1c" -S "$skel" -EF "$srcabs/2710-template-names-OK.asn1" \
        >out 2>err; then
    echo "FAIL: 2710-template-names-OK.asn1 refused"
    cat err
    exit 1
fi

# reject name definition body [assignments of the using module]
reject() {
    cat >m.asn1 <<EOM
Body DEFINITIONS AUTOMATIC TAGS ::= BEGIN
CL ::= CLASS { &id INTEGER UNIQUE, &Type OPTIONAL }
    WITH SYNTAX { ID &id [TYPE &Type] }
$3
END
Use DEFINITIONS AUTOMATIC TAGS ::= BEGIN
$4
undef INTEGER ::= 2
Undef ::= BOOLEAN
ob Body.CL ::= { ID 2 }
END
EOM
    rc=0
    "$asn1c" -S "$skel" -EF m.asn1 >out 2>err || rc=$?
    message="\"$1\" in the parameterized definition \"$2\""
    if [ $rc != 65 ] || ! grep -Fq "$message" err; then
        echo "FAIL ($rc): $3: missing diagnostic: $message"
        cat err
        exit 1
    fi
}

use='IMPORTS CL, Set FROM Body;'
tab='T ::= SEQUENCE { a CL.&id ({Set{1}}), v CL.&Type ({Set{1}}{@a}) OPTIONAL }'
set='Set{INTEGER:p} CL ::='

reject undef Set "$set { {ID p} | {ID undef} }" ""
reject Undef Set "$set { {ID p TYPE Undef} }" ""
reject undef Set "$set { {ID p TYPE INTEGER (0..undef)} }" ""
reject Undef Set "$set { {ID p TYPE SEQUENCE OF Undef} }" ""
reject ob Set "$set { {ID p} | ob }" ""
reject undef Set 'Set{CL:Q} CL ::= { Q | {ID undef} }' ""
reject undef po 'po{INTEGER:p} CL ::= { ID undef }' ""
reject undef Pt 'Pt{INTEGER:p} ::= INTEGER (p..undef)' ""
reject undef pv 'pv{INTEGER:p} INTEGER ::= undef' ""
reject Undef P 'P{INTEGER:p} ::= Undef.&id' ""
reject undef M 'B{INTEGER:k} ::= INTEGER (0..k)
M{INTEGER:m} ::= SEQUENCE { a B{m}, b B{undef} }' ""
# and where the definition is used
reject undef Set "$set { {ID p} | {ID undef} }" "$use
$tab"
reject Undef Set "$set { {ID p TYPE Undef} }" "$use
$tab"

cd / && rm -rf "${tmp:?}"
echo "PASS: names in the bodies of parameterized definitions"
