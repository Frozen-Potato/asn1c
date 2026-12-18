#!/bin/sh
# The cycle is diagnosed once, including when referenced as a class.
set -eu
src=${top_srcdir:-../..}
build=${top_builddir:-../..}
rc=0
out=$("$build/asn1c/asn1c" -S "$src/skeletons" -EF \
    "$src/tests/tests-asn1c-compiler/1012-cycle-SE.asn1" 2>&1) || rc=$?
echo "$out"
test "$rc" = 65
test "$(echo "$out" | grep -c 'FATAL:')" = 1
echo "$out" | grep 'FATAL: Circular reference'

# Name the terminal SEQUENCE through one or two aliases.
check_nonclass() {
    rc=0
    out=$("$build/asn1c/asn1c" -S "$src/skeletons" -EF \
        "$src/tests/tests-asn1c-compiler/$1" 2>&1) || rc=$?
    echo "$out"
    test "$rc" = 65
    test "$(echo "$out" | grep -c 'FATAL:')" = 1
    echo "$out" | grep -F "something that is not a class: NOTCLASS at line $2 "
}
check_nonclass 101-class-ref-SE.asn1 14
check_nonclass 1012b-nonclass-SE.asn1 3
