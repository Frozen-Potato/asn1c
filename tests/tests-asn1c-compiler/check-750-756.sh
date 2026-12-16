#!/bin/sh
set -eu

srcdir=${srcdir:-.}
top_srcdir=${top_srcdir:-../..}
top_builddir=${top_builddir:-../..}
asn1c=${ASN1C:-$(cd "$top_builddir" && pwd)/asn1c/asn1c}
skel=$(cd "$top_srcdir" && pwd)/skeletons
srcabs=$(cd "$srcdir" && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-750-756.XXXXXX") || exit 99
cd "$tmp" || exit 99

accept() {
    if ! "$asn1c" -S "$skel" -EF "$srcabs/$1" >out 2>err; then
        echo "FAIL: $1 refused"
        cat err
        exit 1
    fi
}

reject() {
    file=$1
    message=$2
    if "$asn1c" -S "$skel" -EF "$srcabs/$file" >out 2>err; then
        echo "FAIL: $file accepted"
        exit 1
    fi
    if ! grep -Fq "$message" err; then
        echo "FAIL: $file missing diagnostic: $message"
        cat err
        exit 1
    fi
}

reject 751-charlist-pattern-SE.asn1 'The value { "12", tail } of "value"'
reject 752-charlist-default-SE.asn1 'The DEFAULT { {4,1}, "2" } of "x"'
reject 753-charlist-except-SE.asn1 'The value { x { "1", "2" } } of "bad"'
reject 754-charlist-actual-SE.asn1 'is not a value of its governor UTF8String (PATTERN "[0-9]+")'
reject 755-charlist-extension-SE.asn1 'The value { "c" } of "bad"'
reject 756-charlist-size-SE.asn1 'outside the subtype of its type (the SIZE)'
echo "PASS: CharacterStringList diagnostics for values, defaults, and actual parameters"

accept 757-charlist-param-OK.asn1
accept 757a-charlist-param-from-OK.asn1
accept 757b-charlist-param-default-OK.asn1
accept 757d-charlist-param-scopes-OK.asn1
reject 758-charlist-param-size-SE.asn1 'outside the subtype of its type (the SIZE)'
reject 759-charlist-param-single-SE.asn1 'The value ab of "h"'

"$asn1c" -S "$skel" -no-gen-example "$srcabs/757c-charlist-param-generated-OK.asn1" >out 2>err
for generated in G.c H.c; do
    if ! grep -Fq '{ 0x61, 0x62, 0x78 }' "$generated" ||
       grep -Fq '{ 0x7a, 0x7a, 0x78 }' "$generated"; then
        echo "FAIL: $generated uses the wrong CharacterStringList value"
        exit 1
    fi
done
echo "PASS: CharacterStringList dummy references use the instance's actual parameters"
