#!/bin/sh
set -eu

srcdir=${srcdir:-.}
top_srcdir=${top_srcdir:-../..}
top_builddir=${top_builddir:-../..}
asn1c=${ASN1C:-$(cd "$top_builddir" && pwd)/asn1c/asn1c}
skel=$(cd "$top_srcdir" && pwd)/skeletons
module=$(cd "$srcdir" && pwd)/531-contents-inner-warning-OK.asn1
tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-531.XXXXXX") || exit 99
cd "$tmp" || exit 99

"$asn1c" -S "$skel" -R "$module" >stdout.log 2>stderr.log
for name in 'A.o' 'B.<element>' 'o' 'D.o' 'E.p.o' 'Constrained.o'; do
    count=$(grep -Fc "WARNING: Contents.$name at line" stderr.log || :)
    if [ "$count" -ne 1 ]; then
        cat stderr.log >&2
        exit 1
    fi
done
