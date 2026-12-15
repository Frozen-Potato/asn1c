#!/bin/sh
set -eu

srcdir=${srcdir:-.}
top_srcdir=${top_srcdir:-../..}
top_builddir=${top_builddir:-../..}
asn1c=${ASN1C:-$(cd "$top_builddir" && pwd)/asn1c/asn1c}
skel=$(cd "$top_srcdir" && pwd)/skeletons
srcabs=$(cd "$srcdir" && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-722-730.XXXXXX") || exit 99
cd "$tmp" || exit 99

check_fail() {
    f="$1"
    pat="$2"
    if "$asn1c" -S "$skel" -P "$srcabs/$f" >out 2>err; then
        echo "FAIL: $f accepted"
        exit 1
    fi
    grep -Fq "$pat" err || { echo "FAIL: $f missing '$pat'"; cat err; exit 1; }
}

# Row 410: NAME / TEXT collision with RestrictedCharacterStringValue forms
check_fail 722-jer-name-list-dup-SE.asn1 'X.697 16.2'
check_fail 723-jer-text-list-dup-SE.asn1 'X.697 18.2.3'

# Row 360: PATTERN and CONTAINING
check_fail 725-pattern-valueset-SE.asn1 'X.683 8.12, 9.6'
check_fail 726-pattern-value-SE.asn1 'The value '
check_fail 727-pattern-default-SE.asn1 'The DEFAULT '
check_fail 728-pattern-syntax-SE.asn1 'X.680 Annex A'
check_fail 729-containing-valueset-SE.asn1 'X.683 8.12, 9.6'
check_fail 730-containing-value-SE.asn1 'The value 99 of "v"'

# Follow-up 1: DEFAULT CONTAINING Value is accepted by fixer (-E) and refused by C codegen (exit 70)
cat > dflt_cont.asn1 << 'EOF'
DfltCont DEFINITIONS AUTOMATIC TAGS ::= BEGIN
S ::= SEQUENCE { o OCTET STRING (CONTAINING UTF8String) DEFAULT CONTAINING "x" }
B ::= SEQUENCE { b BIT STRING (CONTAINING BOOLEAN) DEFAULT CONTAINING TRUE }
END
EOF
"$asn1c" -S "$skel" -E dflt_cont.asn1 >/dev/null 2>err || { echo "FAIL: dflt_cont -E failed"; cat err; exit 1; }
mkdir -p c_out
rc=0
"$asn1c" -S "$skel" -D c_out dflt_cont.asn1 >out 2>err || rc=$?
if [ "$rc" != 70 ]; then
    echo "FAIL: dflt_cont C codegen exited $rc, want 70"
    cat err
    exit 1
fi
grep -Fq 'CONTAINING DEFAULT value' err || { echo "FAIL: dflt_cont missing diagnostic"; cat err; exit 1; }
