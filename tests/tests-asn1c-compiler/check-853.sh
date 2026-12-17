#!/bin/sh

# An instance of a parameterized type whose actual parameter is defined in a
# module that imports the module of the template (KNOWN-ISSUES row 438) is C
# the same as ever: one file per template and one type per instance, in the
# module of the template, for modules that use each other as well. The C output
# is not touched by the Go package rule.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
srcdir="${srcdir:-.}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
src="$(cd "${srcdir}" && pwd)"

d="$(pwd)/.param-home.tmp"
mkdir -p "$d" || exit 99
cd "$d" || exit 99
fail=0

mkdir -p c1 c2 || exit 99
"$asn1c" -S "$skel" -fcompound-names -D c1 "$src/853-param-home-OK.asn1" \
	> out1.txt 2>&1 || { echo "FAIL: 853 is refused"; cat out1.txt; exit 1; }
for f in G843Pair.h G843Pair.c G843Alt.h G843Lst.h G843Mem.h G843Alias.h; do
	[ -f "c1/$f" ] || { echo "FAIL: c1/$f missing"; fail=1; }
done
grep -q 'G843Pair_P0_t' c1/G843Pair.h || { echo "FAIL: no instance G843Pair_P0"; fail=1; }
grep -q 'G843Pair_P0_t' c1/G843Mem.h || { echo "FAIL: G843Mem does not use the instance"; fail=1; }

"$asn1c" -S "$skel" -fcompound-names -D c2 "$src/853b-param-home-cycle-OK.asn1" \
	> out2.txt 2>&1 || { echo "FAIL: 853b is refused"; cat out2.txt; exit 1; }
grep -q 'G849Pair_P0_t' c2/G849Pair.h || { echo "FAIL: no instance G849Pair_P0"; fail=1; }
[ $fail = 0 ] || exit 1
echo PASS
