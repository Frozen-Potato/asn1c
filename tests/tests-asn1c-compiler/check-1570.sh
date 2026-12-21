#!/bin/sh
set -eu
compiler=${top_builddir:-../..}/asn1c/asn1c
src=${top_srcdir:-../..}
limit=
if command -v timeout >/dev/null 2>&1 && timeout 60 true 2>/dev/null; then
    limit="timeout 60"
fi
file=.check-parsing.1570.tmp
for kind in rows numbers assignments components; do
    awk -v kind="$kind" 'BEGIN {
        print "M DEFINITIONS AUTOMATIC TAGS ::= BEGIN"
        if(kind == "rows") {
            print "K ::= CLASS { &id INTEGER UNIQUE, &Type }"
            printf "S K ::= { { &id 0, &Type INTEGER }"
            for(i=1; i<16000; i++) printf " | { &id %d, &Type INTEGER }", i
            print " }"
        } else if(kind == "numbers") {
            printf "T ::= ENUMERATED { a(0)"
            for(i=1; i<150000; i++) printf ",x%d(%d)", i,i
            print " }"
        } else if(kind == "assignments") {
            for(i=0; i<160000; i++) print "T" i " ::= INTEGER"
        } else {
            print "V ::= SEQUENCE { a INTEGER }"
            printf "T ::= SEQUENCE { b V"
            for(i=1; i<120000; i++) printf ",x%d V", i
            print " }"
            printf "v T ::= { b { a 1 }"
            for(i=1; i<120000; i++) printf ",x%d { a 1 }", i
            print " }"
        }
        print "END"
    }' >"$file"
    $limit "$compiler" -S "$src/skeletons" -EF "$file" >/dev/null
done
