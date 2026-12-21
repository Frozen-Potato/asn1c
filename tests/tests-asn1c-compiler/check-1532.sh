#!/bin/sh
set -eu
compiler=${top_builddir:-../..}/asn1c/asn1c
src=${top_srcdir:-../..}
limit=
if command -v timeout >/dev/null 2>&1 && timeout 60 true 2>/dev/null; then
    limit="timeout 60"
fi
# The successful list exercises both shortcuts. A late clash must still
# name the first matching component and the line of the repeated one.
for kind in ok name tag; do
    status=0
    awk -v kind="$kind" 'BEGIN {
        print "M DEFINITIONS ::= BEGIN"
        print "T ::= SEQUENCE {"
        n = kind == "ok" ? 60000 : 500
        for(i = 0; i < n; i++)
            printf "x%d [%d] INTEGER OPTIONAL,\n", i, i
        printf "x%d [%d] INTEGER OPTIONAL }\n", kind == "name" ? 1 : n, kind == "tag" ? 1 : n
        print "END"
    }' >.check-parsing.1532.tmp
    out=$($limit "$compiler" -S "$src/skeletons" -EF .check-parsing.1532.tmp 2>&1 >/dev/null) || status=$?
    case "$kind" in
        ok) test "$status" = 0 && continue || { echo "$out"; exit 1; } ;;
        name) want='"x1" at line 4 has similar identifier with "x1" at line 503' ;;
        tag) want='"x1" at line 4 has the same tag as component "x500" at line 503' ;;
    esac
    test "$status" = 65
    printf '%s\n' "$out" | grep -F "$want"
done
