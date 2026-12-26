#!/bin/sh

# Value macros (KNOWN-ISSUES row 704): names longer than any fixed buffer are
# told apart; a named number beyond the C constants has no enumerator, so a
# value of that name keeps it.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
top="$(cd "${top_srcdir}" && pwd)"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2225.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT

long=a$(printf '%0700d' 0 | tr 0 b)
cat >"$tmp/m.asn1" <<EOM
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
V ::= INTEGER { $long(1), big(123456789012345678901234567890) }
$long V ::= 5
big V ::= 2
END
EOM
"$asn1c" -S "$top/skeletons" -P "$tmp/m.asn1" >"$tmp/out" 2>"$tmp/err" || {
	echo "FAIL: asn1c"; cat "$tmp/err"; exit 1; }
grep -q "^#define V_${long}_[	 ]" "$tmp/out" || {
	echo "FAIL: the long value macro is not renamed"; exit 1; }
grep -q "^#define V_big[	 ]" "$tmp/out" || {
	echo "FAIL: V_big is renamed although it hides nothing"; exit 1; }
echo PASS
