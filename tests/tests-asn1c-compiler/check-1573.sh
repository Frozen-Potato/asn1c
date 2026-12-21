#!/bin/sh
set -eu
compiler=${top_builddir:-../..}/asn1c/asn1c
src=${top_srcdir:-../..}
file=.check-parsing.1573.tmp
body="INTEGER (0..v)"
check() {
    cat >"$file" <<MODULE
M DEFINITIONS ::= BEGIN
B{X,Y} ::= [0] EXPLICIT X
V{INTEGER:v} ::= $body
T ::= $1
END
MODULE
    status=0
    out=$("$compiler" -S "$src/skeletons" -EF "$file" 2>&1 >/dev/null) || status=$?
    test "$status" = 65
    if test "$out" != "FATAL: $2 in $file"; then
        echo "$out"
        exit 1
    fi
}
arity='Parameterization of B at line 4: there must be exactly one actual parameter for each parameter (X.683 9.6)'
check 'B{INTEGER}' "$arity"
check 'B{INTEGER,NULL,NULL}' "$arity"
check 'B{Missing,NULL}' 'Unknown type "Missing" referenced by "B" at line 4'
check 'V{missing}' 'Terminal value for V->missing not found'
check 'Gone{INTEGER}' 'Unknown type "Gone" referenced by "T" at line 4'
check 'SEQUENCE { m B{INTEGER} }' "$arity"
check 'SEQUENCE OF B{INTEGER}' "$arity"
check 'CHOICE { a B{INTEGER} }' "$arity"
body='SEQUENCE { x INTEGER (0..v) }'
check 'V{missing}' 'Terminal value for x->missing not found'
body='SEQUENCE { x INTEGER DEFAULT v }'
check 'V{missing}' 'Terminal value for x->missing not found'
