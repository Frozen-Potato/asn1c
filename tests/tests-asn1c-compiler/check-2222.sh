#!/bin/sh

# The WARNING about a value macro which no longer has the name it had, where
# that name was an enumerator with another number (KNOWN-ISSUES row 704), and
# about no other renamed macro.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
top="$(cd "${top_srcdir}" && pwd)"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2222.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT

"$asn1c" -S "$top/skeletons" -P \
	"$top/tests/tests-asn1c-compiler/2220-value-macro-names-OK.asn1" \
	>/dev/null 2>"$tmp/err" || { echo "FAIL: asn1c"; cat "$tmp/err"; exit 1; }
sed -n 's/^WARNING: Value "\([^"]*\)".*its macro is \([^,]*\), no longer \([^,]*\),.*/\1 \2 \3/p' \
	"$tmp/err" >"$tmp/got"
cat >"$tmp/want" <<'EOM'
a Num_a_ Num_a
s Enu_s_ Enu_s
t Enu_t__ Enu_t_
EOM
cmp -s "$tmp/want" "$tmp/got" || {
	echo "FAIL: warnings"; diff "$tmp/want" "$tmp/got"; exit 1; }
echo PASS
