#!/bin/sh

# X.681 15.1: "p{a}.&Type" is found by looking ahead in the input, so it is
# read the same wherever it stands in the file, also across 8192 byte borders
# and with actual parameters longer than that.

top_builddir="${top_builddir:-../..}"
top_srcdir="${top_srcdir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2763.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

cat >"$tmp/head" <<'EOM'
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
C ::= CLASS { &id INTEGER UNIQUE, &TY OPTIONAL } WITH SYNTAX { ID &id [TY &TY] }
pob{INTEGER:k} C ::= { ID k TY BOOLEAN }
EOM

# $1: bytes before the type assignment, $2: the assignment
module() {
    awk -v need="$1" -v used="$(wc -c <"$tmp/head")" -v last="$2" '
        BEGIN {
            x = "--"; while(length(x) < 80) x = x "x"
            need -= used
            while(need > 162) { print x; need -= 81 }
            y = "--"; while(length(y) < need - 1) y = y "y"
            if(need > 3) print y
            print last
            print "END"
        }' | cat "$tmp/head" - >"$tmp/m.asn1"
}

check() {
    "$asn1c" -S "$skel" -E -F "$tmp/m.asn1" >"$tmp/out" 2>&1 || {
        echo "FAIL: $1"
        head -3 "$tmp/out"
        fail=1
    }
}

for border in 8192 16384 32768 65536; do
    off=-30
    while [ $off -le 2 ]; do
        module $((border + off)) 'T ::= SEQUENCE { h pob{ 3 }.&TY }'
        check "border $border, offset $off"
        off=$((off + 2))
    done
done

long=$(awk 'BEGIN { for(i = 0; i < 300; i++) print "-- a comment inside the actual parameters" }')
module 100 "T ::= SEQUENCE { h pob{
$long
3 }.&TY }"
check "actual parameters of more than 8192 bytes"

exit $fail
