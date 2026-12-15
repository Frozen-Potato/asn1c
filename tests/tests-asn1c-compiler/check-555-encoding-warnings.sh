#!/bin/sh
set -eu

srcdir=${srcdir:-.}
top_srcdir=${top_srcdir:-../..}
top_builddir=${top_builddir:-../..}
asn1c=${ASN1C:-$(cd "$top_builddir" && pwd)/asn1c/asn1c}
skel=$(cd "$top_srcdir" && pwd)/skeletons
mod_ok=$(cd "$srcdir" && pwd)/556-encoding-instructions-OK.asn1
tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-555.XXXXXX") || exit 99
cd "$tmp" || exit 99

cat > bare_tag.asn1 <<'EOF'
ModuleEncodingBareTagSE DEFINITIONS JER INSTRUCTIONS AUTOMATIC TAGS ::= BEGIN
A ::= [5] INTEGER
END
EOF

cat > bare_instr.asn1 <<'EOF'
ModuleEncodingBareInstrSE DEFINITIONS AUTOMATIC TAGS ::= BEGIN
A ::= [BASE64] OCTET STRING
END
EOF

cat > jer_only.asn1 <<'EOF'
M DEFINITIONS JER INSTRUCTIONS AUTOMATIC TAGS ::= BEGIN
A ::= INTEGER
END
EOF

"$asn1c" -S "$skel" -E -F jer_only.asn1 >j.out 2>j.err
if grep -Fi 'unrecognized' j.err; then
    exit 1
fi

"$asn1c" -S "$skel" -E -F "$mod_ok" >ok.out 2>ok.err
if grep -Eq 'WARNING: \[(JER:)?BASE64\] encoding instruction' ok.err; then
    exit 1
fi
grep -Fq '[JER:BASE64] OCTET STRING' ok.out
grep -Fq 'WARNING: [XER:BASE64] encoding instruction' ok.err
grep -Fq 'WARNING: [FOO:bar] encoding instruction' ok.err
grep -Fq '[NAME AS "foo END bar"] ALL' ok.out
grep -Fq 'encodings do not follow it' ok.err

if cat > forms.asn1 <<'EOF'
M3 DEFINITIONS JER INSTRUCTIONS AUTOMATIC TAGS ::= BEGIN
A ::= [UNWRAPPED] CHOICE { a INTEGER, b UTF8String }
B ::= [JER:ARRAY] SEQUENCE { a INTEGER }
C ::= [OBJECT] SET OF SEQUENCE { key UTF8String, value INTEGER }
D ::= [NOT UNWRAPPED] [XER:UNWRAPPED] CHOICE { a INTEGER }
END
EOF
"$asn1c" -S "$skel" -E -F forms.asn1 >forms.out 2>forms.err
# UNWRAPPED, ARRAY and OBJECT are honoured (X.697 14, 17, 19), not ignored
if grep -Eq 'WARNING: \[(JER:)?(UNWRAPPED|ARRAY|OBJECT)\] encoding instruction' forms.err; then
    exit 1
fi
grep -Fq 'A ::= [JER:UNWRAPPED] CHOICE' forms.out
grep -Fq 'B ::= [JER:ARRAY] SEQUENCE' forms.out
grep -Fq 'C ::= [JER:OBJECT] SET OF' forms.out
grep -Fq 'D ::= [JER:NOT UNWRAPPED] CHOICE' forms.out
grep -Fq 'WARNING: [XER:UNWRAPPED] encoding instruction' forms.err

"$asn1c" -S "$skel" -E -F bare_tag.asn1 >se.out 2>se.err; then
    exit 1
fi
grep -Fq 'write [TAG:5]' se.err

if "$asn1c" -S "$skel" -E -F bare_instr.asn1 >se2.out 2>se2.err; then
    exit 1
fi
