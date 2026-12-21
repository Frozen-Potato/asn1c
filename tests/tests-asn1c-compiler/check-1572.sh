#!/bin/sh
set -eu
compiler=${top_builddir:-../..}/asn1c/asn1c
src=${top_srcdir:-../..}
limit=
if command -v timeout >/dev/null 2>&1 && timeout 60 true 2>/dev/null; then
    limit="timeout 60"
fi
file=.check-parsing.1572.tmp
# Keep individual opaque tokens short while growing the braced value.
awk 'BEGIN {
    print "M DEFINITIONS ::= BEGIN"
    print "T ::= SEQUENCE OF SEQUENCE { a INTEGER }"
    print "v T ::= { { a 0 }"
    for(i=1; i<30000; i++) printf ",{ a %512d }\n", i
    print "} END"
}' >"$file"
$limit "$compiler" -S "$src/skeletons" -E "$file" >/dev/null
