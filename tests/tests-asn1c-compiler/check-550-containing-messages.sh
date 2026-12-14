#!/bin/sh
set -eu

srcdir=${srcdir:-.}
top_srcdir=${top_srcdir:-../..}
top_builddir=${top_builddir:-../..}
asn1c=${ASN1C:-$(cd "$top_builddir" && pwd)/asn1c/asn1c}
skel=$(cd "$top_srcdir" && pwd)/skeletons
srcabs=$(cd "$srcdir" && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-550.XXXXXX") || exit 99
cd "$tmp" || exit 99

for f in \
    550c-containing-dup-enum-SE.asn1 \
    550d-containing-bad-constr-SE.asn1 \
    550f-containing-tag-clash-SE.asn1 \
    529d-contents-undefined-inline-SE.asn1
do
    if "$asn1c" -S "$skel" -E -F "$srcabs/$f" >out 2>err; then
        echo "FAIL: $f accepted"
        exit 1
    fi
    if grep -Fq '(null)' err; then
        echo "FAIL: (null) in $f:"
        cat err
        exit 1
    fi
done

cnt529=$("$asn1c" -S "$skel" -E -F "$srcabs/529d-contents-undefined-inline-SE.asn1" 2>&1 | grep -c 'FATAL:' || true)
test "$cnt529" -eq 1

cat > nbl.asn1 <<'EOF'
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
A ::= OCTET STRING (CONTAINING BIT STRING { a(0) } (CONTAINING INTEGER))
END
EOF
if "$asn1c" -S "$skel" -E -F nbl.asn1 >out 2>err; then
    exit 1
fi
test "$(grep -c 'FATAL:' err)" -eq 1
