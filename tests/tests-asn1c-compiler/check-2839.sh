#!/bin/sh

# X.680 41.8, 51.2.2: "{1,2}" and "{0,0,1,2}" are no value of these types (they
# were taken for a number). X.680 49.2: the constraint after SEQUENCE OF or
# SET OF is one of the element type.

top_builddir="${top_builddir:-../..}"
top_srcdir="${top_srcdir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2839.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# $1: the assignments, which asn1c refuses
refuse() {
    cat >"$tmp/m.asn1" <<EOM
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
$1
END
EOM
    if "$asn1c" -S "$skel" -E -F "$tmp/m.asn1" >/dev/null 2>"$tmp/err" \
        || ! grep -q 'X\.680 41\.8' "$tmp/err"; then
        echo "FAIL: $1"
        head -3 "$tmp/err"
        fail=1
    fi
}

for v in '{1,2}' '{0,0,1,2}'; do
    for t in INTEGER BOOLEAN 'ENUMERATED {a,b}' REAL NULL 'BIT STRING' \
            'OCTET STRING' 'OBJECT IDENTIFIER' RELATIVE-OID \
            'SEQUENCE { a INTEGER OPTIONAL }' 'SET { a INTEGER OPTIONAL }' \
            'CHOICE { a INTEGER }' UTCTime GeneralizedTime DATE; do
        refuse "T ::= $t ($v)"
    done
    refuse "T ::= INTEGER ($v..100)"
    refuse "T ::= INTEGER (0..$v)"
    refuse "T ::= INTEGER (ALL EXCEPT $v)"
    refuse "T ::= INTEGER (0..9 EXCEPT $v)"
    refuse "T ::= INTEGER (0, ..., $v)"
    refuse "T ::= SEQUENCE OF INTEGER ($v)"
    refuse "T ::= SET OF INTEGER ($v)"
    refuse "V INTEGER ::= { $v }"
    refuse "T ::= IA5String (SIZE ($v))"
done

# a Tuple is for IA5String only, a Quadruple for UniversalString,
# UTF8String and BMPString only
for t in VisibleString PrintableString NumericString ObjectDescriptor \
        TeletexString; do
    refuse "T ::= $t ({1,2})"
    refuse "T ::= $t ({0,0,1,2})"
done
for t in UTF8String BMPString UniversalString; do
    refuse "T ::= $t ({1,2})"
done
refuse 'T ::= IA5String ({0,0,1,2})'

# the same inside FROM
refuse 'T ::= VisibleString (FROM ({4,1}..{5,1}))'
refuse 'T ::= NumericString (FROM ({3,1}))'
refuse 'T ::= IA5String (FROM ({0,0,0,65}))'
refuse 'T ::= PrintableString (FROM ("a" | {4,1}))'
refuse 'T ::= UTF8String (FROM ({4,1}..{5,1}))'
refuse 'T ::= SEQUENCE { a VisibleString } (WITH COMPONENTS { a (FROM ({4,1})) })'
refuse 'T ::= VisibleString ({{4,1}, "b"})'

exit $fail
