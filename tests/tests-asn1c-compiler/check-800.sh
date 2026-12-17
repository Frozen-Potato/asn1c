#!/bin/sh
set -eu

srcdir=${srcdir:-.}
top_srcdir=${top_srcdir:-../..}
top_builddir=${top_builddir:-../..}
asn1c=${ASN1C:-$(cd "$top_builddir" && pwd)/asn1c/asn1c}
skel=$(cd "$top_srcdir" && pwd)/skeletons
module=$(cd "$srcdir" && pwd)/800-time-wire-OK.asn1
tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-800.XXXXXX") || exit 99
cd "$tmp" || exit 99

"$asn1c" -S "$skel" -no-gen-example -gen-PER -gen-OER "$module"
for type in DATE TIME-OF-DAY DATE-TIME DURATION; do
    test -s "$type.c"
done
test -s asn_time_wire.c
echo 'PASS: C generation with PER and OER enabled for every useful time type'
