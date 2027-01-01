#!/bin/sh

# X.680 51.8.4: WITH COMPONENT is for SEQUENCE OF and SET OF. Of a REAL it was
# accepted without effect; REAL takes WITH COMPONENTS.

top_builddir="${top_builddir:-../..}"
top_srcdir="${top_srcdir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2841.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# $1: refused or accepted; $2: the assignments
check() {
    cat >"$tmp/m.asn1" <<EOM
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
$2
END
EOM
    if "$asn1c" -S "$skel" -E -F "$tmp/m.asn1" >/dev/null 2>"$tmp/err"; then
        got=accepted
    else
        got=refused
        grep -q 'X\.680 51\.8\.4' "$tmp/err" || got='refused otherwise'
    fi
    if [ "$got" != "$1" ]; then
        echo "FAIL: $got: $2"
        head -3 "$tmp/err"
        fail=1
    fi
}

check refused 'T ::= REAL (WITH COMPONENT (1..2))'
check refused 'R ::= REAL
T ::= R (WITH COMPONENT (1..2))'
check refused 'T ::= SEQUENCE { r REAL (WITH COMPONENT (1..2)) }'
check refused 'T ::= REAL (1.0..2.0 | WITH COMPONENT (1..2))'
check refused 'T ::= SEQUENCE { r REAL } (WITH COMPONENTS { r (WITH COMPONENT (1..2)) })'
check refused 'T ::= SEQUENCE OF REAL (WITH COMPONENT (1..2))'
check accepted 'T ::= REAL (WITH COMPONENTS { mantissa (1..2), base (2), exponent (0) })'
check accepted 'T ::= SEQUENCE OF INTEGER (0..7)
U ::= T (WITH COMPONENT (1..2))'
check accepted 'L ::= SEQUENCE OF INTEGER
M ::= [1] L
T ::= SEQUENCE { a M (WITH COMPONENT (1..2)) }'

exit $fail
