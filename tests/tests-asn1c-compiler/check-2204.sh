#!/bin/sh
# KNOWN-ISSUES row 785: the constraints of WITH COMPONENTS of a SEQUENCE are in
# the order of the type as written (X.680 51.8.6), not in the order of the PER
# encoding, which has the root components after the second marker first.  A SET
# and a CHOICE have no order.
set -eu
compiler=$(cd "${top_builddir:-../..}" && pwd)/asn1c/asn1c
skeletons=$(cd "${top_srcdir:-../..}" && pwd)/skeletons
dir=.check-2204.tmp
rm -rf .check-2204.tmp
mkdir .check-2204.tmp
cd "$dir"

# run <type> <components> <full or empty>
run() {
    list=""
    for n in $2; do list="$list${list:+, }$n (0..9)"; done
    cat >m.asn1 <<MODULE
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
Q ::= SEQUENCE { a INTEGER, ..., x INTEGER OPTIONAL, ..., c INTEGER }
G ::= SEQUENCE { a INTEGER, ..., [[ x INTEGER OPTIONAL, y INTEGER OPTIONAL ]],
    z INTEGER OPTIONAL, ..., c INTEGER, d INTEGER OPTIONAL }
CO ::= SEQUENCE { p INTEGER, COMPONENTS OF Q, r INTEGER }
S2 ::= SEQUENCE { m INTEGER, n INTEGER }
CT ::= SEQUENCE { a INTEGER, ..., e INTEGER OPTIONAL, ..., COMPONENTS OF S2 }
N ::= SEQUENCE { in Q, t INTEGER }
St ::= SET { a INTEGER, ..., x INTEGER OPTIONAL, ..., c INTEGER }
Ch ::= CHOICE { a INTEGER, b INTEGER, ..., x INTEGER }
P{T} ::= SEQUENCE { a T, ..., x T OPTIONAL, ..., c T }
V ::= $1 (WITH COMPONENTS { ${3:-..., }$list })
W ::= SEQUENCE { w N (WITH COMPONENTS { ..., in (WITH COMPONENTS
    { ..., x (0..9), c (0..9) }), t (0..9) }) }
END
MODULE
    status=0
    out=$("$compiler" -S "$skeletons" -E -F m.asn1 2>&1 >/dev/null) || status=$?
}
accepted() {
    for form in "" " "; do
        run "$1" "$2" "$form"
        if test "$status" != 0; then
            echo "$1: $2 ($status): $out"
            exit 1
        fi
    done
}
refused() {
    for form in "" " "; do
        run "$1" "$2" "$form"
        if test "$status" != 65 || ! echo "$out" |
            grep -F 'is not in the order of the components' >/dev/null; then
            echo "$1: $2 ($status): $out"
            exit 1
        fi
    done
}

accepted Q 'a x c'
accepted Q 'x c'
refused Q 'c x'
refused Q 'a c x'
refused Q 'c a'
accepted G 'a x y z c d'
accepted G 'y c'
refused G 'c z'
refused G 'd x'
refused G 'z y'
refused G 'd c'
accepted CO 'p a c r'
refused CO 'c a'
refused CO 'r c'
accepted CT 'a e m n'
refused CT 'm e'
refused CT 'n m'
accepted St 'c x a'
accepted 'P{INTEGER}' 'a x c'
refused 'P{INTEGER}' 'c x'
run Ch 'x b a'
test "$status" = 0 || { echo "$out"; exit 1; }

cd ..
rm -rf .check-2204.tmp
