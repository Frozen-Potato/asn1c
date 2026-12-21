#!/bin/sh
set -eu
compiler=${top_builddir:-../..}/asn1c/asn1c
src=${top_srcdir:-../..}
limit=
if command -v timeout >/dev/null 2>&1 && timeout 60 true 2>/dev/null; then
    limit="timeout 60"
fi
file=.check-parsing.1571.tmp
for kind in constants fields; do
    awk -v kind="$kind" 'BEGIN {
        print "M DEFINITIONS AUTOMATIC TAGS ::= BEGIN"
        if(kind == "fields") {
            printf "T ::= SEQUENCE { a INTEGER OPTIONAL"
            for(i=1; i<60000; i++) printf ",x%d INTEGER OPTIONAL", i
        } else {
            printf "T ::= INTEGER { a(0)"
            for(i=1; i<50000; i++) printf ",x%d(%d)", i,i
        }
        print " }"
        print "END"
    }' >"$file"
    $limit "$compiler" -S "$src/skeletons" -P "$file" >/dev/null
done
