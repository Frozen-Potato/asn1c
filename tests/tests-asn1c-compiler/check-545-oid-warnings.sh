#!/bin/sh
set -eu

srcdir=${srcdir:-.}
top_srcdir=${top_srcdir:-../..}
top_builddir=${top_builddir:-../..}
asn1c=${ASN1C:-$(cd "$top_builddir" && pwd)/asn1c/asn1c}
skel=$(cd "$top_srcdir" && pwd)/skeletons
mod_ok=$(cd "$srcdir" && pwd)/546-oid-valid-OK.asn1
tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-545.XXXXXX") || exit 99
cd "$tmp" || exit 99

cat > warn.asn1 <<'EOF'
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
v1 OBJECT IDENTIFIER ::= { 1 2 nope1 }
v2 OBJECT IDENTIFIER ::= { iso nope2 3 }
END
EOF

"$asn1c" -S "$skel" -E -F warn.asn1 >stdout.log 2>stderr.log
test "$(grep -Fc 'OBJECT IDENTIFIER arc `nope1` is not a known value or registered name (X.680 32.7)' stderr.log)" -eq 1
test "$(grep -Fc 'OBJECT IDENTIFIER arc `nope2` is not a known value or registered name (X.680 32.7)' stderr.log)" -eq 1

"$asn1c" -S "$skel" -E -F "$mod_ok" >ok.out 2>ok.err
if grep -F 'OBJECT IDENTIFIER arc' ok.err; then
    exit 1
fi
