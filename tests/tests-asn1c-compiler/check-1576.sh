#!/bin/sh
set -eu
src=${top_srcdir:-../..}
build=${top_builddir:-../..}
reject() {
    rc=0
    out=$("$build/asn1c/asn1c" -S "$src/skeletons" -EF \
        "$src/tests/tests-asn1c-compiler/1576$1-num-SE.asn1" 2>&1) || rc=$?
    echo "$out"
    test "$rc" = 65
    echo "$out" | grep -F "$2"
}
reject a 'with "flag" (BOOLEAN)'
reject b 'with "flag" (REAL)'
reject c 'Terminal value for a->flag not found'
reject d 'Explicit value "b(5)" collides with previous values'
