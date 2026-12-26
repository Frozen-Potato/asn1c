#!/bin/sh

# Go: a value of an ENUMERATED type named as one of its enumerators
# (KNOWN-ISSUES row 704). With the number of the enumerator the enumerator
# constant is the value; with another number the value gets <Type><Value>Value.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
top="$(cd "${top_srcdir}" && pwd)"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2221.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT

cat >"$tmp/m.asn1" <<'EOM'
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
W ::= ENUMERATED { s, t, u, a-1, a1 }
t W ::= s
u W ::= u
a-1 W ::= s
a1 W ::= a1
S ::= SEQUENCE { w W }
END
EOM
mkdir "$tmp/c" "$tmp/gout"
ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test \
ASN1CGO_RT_LOCAL="$top/libasn1compiler_go/rt/go" \
"$asn1c" -S "$top/skeletons" -fcompound-names -gen-PER -D "$tmp/c" \
	"-Fgo=$tmp/gout" "$tmp/m.asn1" >"$tmp/out" 2>&1 || {
	echo "FAIL: asn1c"; grep asn1cgo "$tmp/out"; exit 1; }

sed -n '/^const (/,/^)/p' "$tmp"/gout/*/types.go |
	awk 'NF == 4 { print $1, $4 }' >"$tmp/got"
cat >"$tmp/want" <<'EOM'
WS 0
WT 1
WU 2
WA_1 3
WA1 4
WTValue 0
WA_1Value 0
EOM
cmp -s "$tmp/want" "$tmp/got" || {
	echo "FAIL: constants"; diff "$tmp/want" "$tmp/got"; exit 1; }

if command -v go >/dev/null 2>&1; then
	(cd "$tmp/gout" && GOTOOLCHAIN=local go vet ./...) >"$tmp/vet" 2>&1 || {
		echo "FAIL: go vet"; head "$tmp/vet"; exit 1; }
fi
echo PASS
