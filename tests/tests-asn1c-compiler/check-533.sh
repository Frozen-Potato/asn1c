#!/bin/sh
set -eu

srcdir=${srcdir:-.}
top_srcdir=${top_srcdir:-../..}
top_builddir=${top_builddir:-../..}
asn1c=${ASN1C:-$(cd "$top_builddir" && pwd)/asn1c/asn1c}
skel=$(cd "$top_srcdir" && pwd)/skeletons
module=$(cd "$srcdir" && pwd)/533-contents-oid-names-OK.asn1
tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-533.XXXXXX") || exit 99
cd "$tmp" || exit 99

"$asn1c" -S "$skel" -R "$module" >stdout.log 2>stderr.log
grep -Fq 'ENCODED BY arc `nope` is not a known value or registered name (X.680 32.7)' stderr.log
if grep -F 'ENCODED BY arc' stderr.log | grep -Fv '`nope`'; then
    exit 1
fi
