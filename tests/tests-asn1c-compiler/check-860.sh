#!/bin/sh

# The functions the generator writes for the object set tables (the type
# selectors of a component relation constraint, the table constraint checks)
# use all their parameters: the generated files of the module compile with
# -Wall -Wextra -Werror in C89 and C99, with gcc and, when it is there, clang.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
src="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"

d="$(pwd)/.ioc-unused.tmp"
mkdir -p "$d" || exit 99
fail=0

( cd "$d" && "$asn1c" -S "$skel" -fcompound-names -no-gen-example \
	"$src/860-ioc-unused-parameter-OK.asn1" ) > "$d/gen.log" 2>&1 || {
	echo "FAIL: asn1c"; cat "$d/gen.log"; exit 1; }

n=0
for cc in "${CC:-cc}" gcc clang; do
	command -v "$cc" > /dev/null 2>&1 || continue
	for std in c89 c99; do
		for f in "$d"/*.c; do
			b=$(basename "$f")
			[ -e "$skel/$b" ] && continue	# a skeleton, not the module
			out=$("$cc" -std=$std -Wall -Wextra -Werror \
				-Wno-missing-field-initializers -Wno-unused-function \
				-I"$d" -I"$skel" -c "$f" -o /dev/null 2>&1) || {
				echo "FAIL: $cc -std=$std $b"; echo "$out"; fail=1; }
			n=$((n + 1))
		done
	done
done
[ $n -gt 0 ] || { echo "FAIL: no compiler"; exit 1; }
grep -q 'select_' "$d"/Msg.c || { echo "FAIL: no selector was generated"; fail=1; }

[ $fail = 0 ] || exit 1
echo PASS
