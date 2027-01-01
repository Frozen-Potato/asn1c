#!/bin/sh

# X.680 25.12, 16.3, 51.2: a DEFAULT or value of a constructed type outside of
# its single values is refused.

top_builddir="${top_builddir:-../..}"
top_srcdir="${top_srcdir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2842.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# $1: a type; $2: its single values; $3: a value which is none of them
refuse() {
    for body in "U ::= SEQUENCE { x T ($2) DEFAULT $3 }" "T2 ::= T ($2)
t T2 ::= $3"; do
        cat >"$tmp/m.asn1" <<EOM
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
T ::= $1
$body
END
EOM
        if "$asn1c" -S "$skel" -E -F "$tmp/m.asn1" >/dev/null 2>"$tmp/err" \
            || ! grep -q 'outside the subtype' "$tmp/err"; then
            echo "FAIL: $1: $body"
            head -3 "$tmp/err"
            fail=1
        fi
    done
}

refuse 'SEQUENCE { a INTEGER }' '{a 1} | {a 2}' '{a 3}'
refuse 'SEQUENCE OF INTEGER' '{1, 2} | {3}' '{2, 1}'
refuse 'SET OF INTEGER' '{1, 2}' '{2, 2}'
refuse 'CHOICE { a INTEGER, b BOOLEAN }' 'a : 1 | b : TRUE' 'a : 2'
refuse 'SEQUENCE { a INTEGER DEFAULT 5 }' '{a 5}' '{a 6}'
refuse 'SEQUENCE { a INTEGER OPTIONAL, b BOOLEAN OPTIONAL }' '{a 1}' '{b TRUE}'
refuse 'SEQUENCE { s IA5String, o OCTET STRING, i OBJECT IDENTIFIER }' \
    "{s \"a\", o 'AB'H, i {1 2 3}}" "{s \"a\", o 'AB'H, i {1 2 4}}"
refuse 'SEQUENCE { t UTCTime }' '{t "270101000000Z"}' '{t "270101000001Z"}'
refuse 'SEQUENCE OF SEQUENCE { a INTEGER }' '{{a 1}}' '{{a 2}}'

# certainly excluded, not among root and additions (X.680 17.14), and one
# member which differs, whatever the others are
refuse 'SEQUENCE { a INTEGER }' 'ALL EXCEPT {a 1}' '{a 1}'
refuse 'SEQUENCE { a INTEGER }' '({a 1} | {a 2}) EXCEPT {a 1}' '{a 1}'
refuse 'SEQUENCE { a INTEGER }' '{a 1}, ..., {a 9}' '{a 8}'
refuse 'SEQUENCE { a INTEGER }' '{a 1}, ...' '{a 9}'
refuse 'SEQUENCE { a INTEGER, r REAL OPTIONAL }' '{a 1}' '{a 3}'
refuse 'SEQUENCE { a INTEGER, b BIT STRING }' "{a 1, b '1'B}" "{a 3, b '1'B}"
refuse 'SET OF SEQUENCE { a INTEGER, r REAL }' '{{a 1, r 1.5}}' \
    '{{a 1, r 1.5}, {a 1, r 1.5}}'
refuse 'UTCTime' '"270101000000Z", ...' '"270101000001Z"'
refuse 'OBJECT IDENTIFIER' '{1 2 3}, ...' '{1 2 4}'
refuse 'RELATIVE-OID' '{1 2}, ...' '{1 3}'
refuse 'BOOLEAN' 'TRUE, ...' 'FALSE'
refuse 'GeneralizedTime' 'ALL EXCEPT "20270101000000Z"' '"202701010000Z"'

exit $fail
