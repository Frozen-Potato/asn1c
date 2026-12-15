#!/bin/sh
set -eu

srcdir=${srcdir:-.}
top_srcdir=${top_srcdir:-../..}
top_builddir=${top_builddir:-../..}
asn1c=${ASN1C:-$(cd "$top_builddir" && pwd)/asn1c/asn1c}
skel=$(cd "$top_srcdir" && pwd)/skeletons
srcabs=$(cd "$srcdir" && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-570-577.XXXXXX") || exit 99
cd "$tmp" || exit 99

# Row 397: infinite nested specialization refused cleanly (no loop/crash)
if "$asn1c" -S "$skel" -E -F "$srcabs/573b-nested-param-infinite-SE.asn1" >out 2>err; then
    echo "FAIL: 573b-nested-param-infinite-SE.asn1 accepted"
    exit 1
fi
grep -Fq 'FATAL:' err

# Row 395: g1 and g8 produce identical C code
cat > g1.asn1 <<'EOF'
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
A ::= OBJECT IDENTIFIER ({1 2 3} | {1 2 4})
END
EOF
cat > g8.asn1 <<'EOF'
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
A ::= OBJECT IDENTIFIER (({1 2 3}) | ({1 2 4}))
END
EOF
"$asn1c" -S "$skel" -P g1.asn1 >g1.c 2>/dev/null
"$asn1c" -S "$skel" -P g8.asn1 >g8.c 2>/dev/null
diff -u g1.c g8.c

# Row 388: value assignment error reported once even when v is used multiple times
cat > v_once.asn1 <<'EOF'
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
v INTEGER (1..10) ::= 20
S ::= SEQUENCE {
    a INTEGER (1..10) DEFAULT v,
    b INTEGER (1..10) DEFAULT v
}
T ::= INTEGER (v)
END
EOF
if "$asn1c" -S "$skel" -E -F v_once.asn1 >out 2>err; then
    echo "FAIL: v_once.asn1 accepted"
    exit 1
fi
cnt=$(grep -Fc 'The value 20 of "v"' err || true)
test "$cnt" -eq 1

# Row 390: c4/c10 warn once; silent for known arcs and standard module headers
cat > c4.asn1 <<'EOF'
M { iso foo 3 } DEFINITIONS ::= BEGIN T ::= INTEGER END
EOF
cat > c10.asn1 <<'EOF'
M { 1 2 foo(3) bar } DEFINITIONS ::= BEGIN T ::= INTEGER END
EOF
"$asn1c" -S "$skel" -E -F c4.asn1 >out 2>c4.err
test "$(grep -Fc 'DefinitiveIdentifier arc `foo` is not a known registered name' c4.err)" -eq 1
"$asn1c" -S "$skel" -E -F c10.asn1 >out 2>c10.err
test "$(grep -Fc 'DefinitiveIdentifier arc `bar` is not a known registered name' c10.err)" -eq 1

"$asn1c" -S "$skel" -E -F "$srcabs/577-module-oid-OK.asn1" >out 2>ok.err
if grep -F 'DefinitiveIdentifier' ok.err; then
    echo "FAIL: unexpected DefinitiveIdentifier warning on 577-module-oid-OK.asn1"
    exit 1
fi
