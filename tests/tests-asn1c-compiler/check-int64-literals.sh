#!/bin/sh

# A plain -9223372036854775808 is an unsigned constant in C (the magnitude
# does not fit long): clang evaluates `value >= -9223372036854775808` to false
# for every non-negative value. The value checks that asn1c generates must
# write the lowest 64-bit bound as (-INT64_C(9223372036854775807) - 1).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-int64-literals.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

cat >"$tmp/t.asn1" <<'EOF2'
L DEFINITIONS AUTOMATIC TAGS ::= BEGIN
	Neg64 ::= INTEGER (-9223372036854775808..0)
	S64 ::= INTEGER (-9223372036854775808..9223372036854775807)
	Low ::= INTEGER (-9223372036854775808..5)
END
EOF2

(cd "$tmp" && mkdir c && "$asn1c" -S "$skel" -gen-PER -no-gen-OER -D c t.asn1 >out 2>err) || {
	echo "FAIL: asn1c"; cat "$tmp/err"; exit 1; }

for t in Neg64 S64 Low; do
	if grep -q 'value >= -9223372036854775808' "$tmp/c/$t.c"; then
		echo "FAIL: $t.c compares with a bare -9223372036854775808"; fail=1
	fi
	grep -q 'value >= (-INT64_C(9223372036854775807) - 1) && ' "$tmp/c/$t.c" || {
		echo "FAIL: $t.c: no (-INT64_C(9223372036854775807) - 1) in the value check"; fail=1; }
done

[ $fail = 0 ] || exit 1
echo "OK"
