#!/bin/sh

# Go: a value whose Go name is that of a type, of an enumerator of another
# type or of an earlier value (KNOWN-ISSUES row 792) is <Name>Value.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
top="$(cd "${top_srcdir}" && pwd)"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2224.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT

mkdir "$tmp/c" "$tmp/gout"
ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test \
ASN1CGO_RT_LOCAL="$top/libasn1compiler_go/rt/go" \
"$asn1c" -S "$top/skeletons" -fcompound-names -gen-PER -D "$tmp/c" \
	"-Fgo=$tmp/gout" \
	"$top/tests/tests-asn1c-compiler/2220-value-macro-names-OK.asn1" \
	>"$tmp/out" 2>&1 || {
	echo "FAIL: asn1c"; grep asn1cgo "$tmp/out"; exit 1; }

sed -n '/^const (/,/^)/p' "$tmp"/gout/*/types.go |
	awk 'NF == 4 && $1 ~ /Value$|^ValX|^MacLM/ { print $1, $2, $4 }' \
	>"$tmp/got"
cat >"$tmp/want" <<'EOM'
EnuSValue Enu 2
EnuTValue Enu 0
OthYZValue Oth 0
ValXValue Val 1
ValXT Val 2
ValXFree Val 3
MacLMValue Mac 6
MacLM MacL 4
EOM
cmp -s "$tmp/want" "$tmp/got" || {
	echo "FAIL: constants"; diff "$tmp/want" "$tmp/got"; exit 1; }

if command -v go >/dev/null 2>&1; then
	(cd "$tmp/gout" && GOTOOLCHAIN=local go vet ./...) >"$tmp/vet" 2>&1 || {
		echo "FAIL: go vet"; head "$tmp/vet"; exit 1; }
fi
echo PASS
