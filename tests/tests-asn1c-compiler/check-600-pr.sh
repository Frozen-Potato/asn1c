#!/bin/sh
set -eu

srcdir=${srcdir:-.}
top_srcdir=${top_srcdir:-../..}
top_builddir=${top_builddir:-../..}
asn1c=${ASN1C:-$(cd "$top_builddir" && pwd)/asn1c/asn1c}
skel=$(cd "$top_srcdir" && pwd)/skeletons
srcabs=$(cd "$srcdir" && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-600-pr.XXXXXX") || exit 99
cd "$tmp" || exit 99

# Row 401: open range parent/default refused
for f in 603-open-range-parent-SE.asn1 604-open-range-default-SE.asn1; do
    if "$asn1c" -S "$skel" -E -F "$srcabs/$f" >out 2>err; then
        echo "FAIL: $f accepted"
        exit 1
    fi
    grep -Fq 'FATAL:' err
done

# Row 404: SET OF INTEGER ({ ... }) gives one clear line, no "(null)"
for f in 606-setof-braced-val-SE.asn1 607-setof-braced-union-SE.asn1 608-setof-braced-empty-SE.asn1; do
    if "$asn1c" -S "$skel" -E -F "$srcabs/$f" >out 2>err; then
        echo "FAIL: $f accepted"
        exit 1
    fi
    if grep -Fq '(null)' err; then
        echo "FAIL: $f printed (null)"
        cat err
        exit 1
    fi
    if grep -Fq 'Unrecognized constraint range element type' err; then
        echo "FAIL: $f printed internal element type error"
        cat err
        exit 1
    fi
    grep -Fq 'is not a value of INTEGER at line 2' err
    grep -Fq 'a constraint written after "SET OF INTEGER" applies to INTEGER' err
    cnt=$(grep -Fc 'FATAL:' err)
    test "$cnt" -eq 1
done
