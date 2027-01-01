#!/bin/sh

# X.680 51.4.2, Table 11: a value range of a character string type outside of
# FROM is refused; asn1c dropped it.

top_builddir="${top_builddir:-../..}"
top_srcdir="${top_srcdir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2840.XXXXXX") || exit 99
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
        || ! grep -q 'X\.680 51\.4\.2' "$tmp/err"; then
        echo "FAIL: $1"
        head -3 "$tmp/err"
        fail=1
    fi
}

refuse 'T ::= NumericString ("1".."5")'
refuse 'T ::= IA5String ("a"<..<"z" | "0")'
refuse 'T ::= UTF8String (MIN.."z")'
refuse 'T ::= SEQUENCE OF VisibleString ("a".."z")'
refuse 'T ::= SEQUENCE { a IA5String } (WITH COMPONENTS { a ("a".."z") })'
refuse 'T ::= IA5String (ALL EXCEPT "a".."z")'
refuse 'T ::= IA5String (SIZE (1..3) ^ "a".."z")'
refuse 'T ::= ObjectDescriptor ("a".."z")'
refuse 'T ::= IA5String ("a".."z", ...)'

exit $fail
