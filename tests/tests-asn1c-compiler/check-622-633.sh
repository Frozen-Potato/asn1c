#!/bin/sh
set -eu

srcdir=${srcdir:-.}
top_srcdir=${top_srcdir:-../..}
top_builddir=${top_builddir:-../..}
asn1c=${ASN1C:-$(cd "$top_builddir" && pwd)/asn1c/asn1c}
skel=$(cd "$top_srcdir" && pwd)/skeletons
srcabs=$(cd "$srcdir" && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-622-633.XXXXXX") || exit 99
cd "$tmp" || exit 99

# Row 399: UNIQUE time identifiers (X.681 9.7)
for f in \
    622-unique-gt-offset-SE.asn1 \
    623-unique-utc-ext-SE.asn1 \
    624-unique-gt-local-union-SE.asn1 \
    626-unique-gt-import-SE.asn1; do
    if "$asn1c" -S "$skel" -P "$srcabs/$f" >out 2>err; then
        echo "FAIL: $f accepted"
        exit 1
    fi
    grep -Fq 'X.681 9.7' err
done
"$asn1c" -S "$skel" -P "$srcabs/625-unique-gt-distinct-OK.asn1" >out 2>err

# Row 402: fixed-type value field constraint check (X.681 9.6, 11.7)
for f in \
    627-ioc-ftvfs-obj-SE.asn1 \
    628-ioc-ftvfs-set-SE.asn1 \
    629-ioc-ftvfs-dflt-SE.asn1 \
    630-ioc-ftvsfs-SE.asn1 \
    631-ioc-ftvfs-param-SE.asn1; do
    if "$asn1c" -S "$skel" -P "$srcabs/$f" >out 2>err; then
        echo "FAIL: $f accepted"
        exit 1
    fi
    grep -Fq 'outside the subtype' err
done
"$asn1c" -S "$skel" -P "$srcabs/632-ioc-ftvfs-ok-OK.asn1" >out 2>err

# Row 405: X.660 Annex A letter arcs below itu-t recommendation (X.680 32.7)
"$asn1c" -S "$skel" -P "$srcabs/633-oid-rec-letter-OK.asn1" >out 2>err
if grep -Fq 'not a known' err; then
    echo "FAIL: unexpected warning on 633-oid-rec-letter-OK.asn1"
    cat err >&2
    exit 1
fi

cat > warn.asn1 <<'EOF'
MWarn { itu-t x 680 } DEFINITIONS ::= BEGIN
o OBJECT IDENTIFIER ::= { itu-t recommendation xy 680 }
END
EOF
"$asn1c" -S "$skel" -P warn.asn1 >out 2>err
grep -Fq 'DefinitiveIdentifier arc `x` is not a known registered name' err
grep -Fq 'OBJECT IDENTIFIER arc `xy` is not a known value or registered name' err
