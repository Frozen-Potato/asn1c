#!/bin/sh

# EXCEPT and ^ between instances of parameterized object sets (X.681 12.3,
# X.680 50): the table of the generated C holds exactly the objects of the
# result, the same as the same module written with named sets. Objects whose
# key is a value reference are the objects with the value (X.680 16.2). The
# objects that are not in the table are looked for as well.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
src="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-1030.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

(cd "$tmp" && "$asn1c" -S "$skel" "$src/1030-objset-vref-OK.asn1" > out.txt 2>&1) || {
	echo "FAIL: 1030-objset-vref-OK is refused"; cat "$tmp/out.txt"; exit 1; }

# The values of the identifier field of the rows of the table of a type
ids() {
	sed -n 's/^static const asn_int_t asn_VAL_[A-Za-z0-9_-]* = \(-\{0,1\}[0-9][0-9]*\);.*/\1/p' \
	    "$tmp/$1.c" | tr '\n' ' '
}

# $1 the type with parameterized sets, $2 the same with named sets, $3 the
# ids that must be in the table (and no others)
same() {
	p=$(ids "$1"); n=$(ids "$2")
	[ "$p" = "$3" ] || { echo "FAIL: $1 has the objects '$p', expected '$3'"; fail=1; }
	[ "$n" = "$3" ] || { echo "FAIL: $2 has the objects '$n', expected '$3'"; fail=1; }
}

same P1 N1 '3 '
same P2 N2 '3 '
same P3 N3 '17 '
same P4 N4 '3 '
same P5 N5 '17 '
same P6 N6 '3 5 '
same P7 N7 '3 '
same C1 C2 '3 17 '
same P8 N8 '3 '
same P9 N9 '3 17 '

# The objects of B differ from those of A: the intersection is empty
for t in 1030b-objset-empty 1030c-objset-empty; do
	if (cd "$tmp" && "$asn1c" -S "$skel" "$src/$t-SE.asn1" > err.txt 2>&1); then
		echo "FAIL: $t is accepted"; fail=1
	elif [ "$(grep -c 'FATAL:' "$tmp/err.txt")" != 1 ] \
	    || ! grep -q 'has no objects and is not extensible' "$tmp/err.txt"; then
		echo "FAIL: $t is refused for another reason"; cat "$tmp/err.txt"; fail=1
	fi
done

exit $fail
