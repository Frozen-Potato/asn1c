#!/bin/sh

# Row 845: a template given a set in braces, which the body combines, has to
# compile with output. The modules have no expected output here, so that
# check-parsing.sh does not read them.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
mods="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2374.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

for m in 316c 329 336 347; do
	mkdir "$tmp/$m"
	(cd "$tmp/$m" && "$asn1c" -S "$skel" -fcompound-names "$mods"/$m-*-OK.asn1) \
		> "$tmp/$m.log" 2>&1 || {
		echo "FAIL: $m does not compile"; tail -3 "$tmp/$m.log"; fail=1; }
done

exit $fail
