#!/bin/sh
# The DEFAULT of a SEQUENCE OF / SET OF a class field is generated
# (X.681 14.10 names the elements).

top_builddir=${top_builddir:-../..}
top_srcdir=${top_srcdir:-../..}
srcdir=${srcdir:-$(dirname "$0")}
tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2843.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT

"$top_builddir/asn1c/asn1c" -S "$top_srcdir/skeletons" -R -fcompound-names \
	-D "$tmp" "$srcdir/2843-list-of-class-field-default-OK.asn1" \
	>/dev/null 2>"$tmp/err" || { cat "$tmp/err"; exit 1; }
if grep 'is not generated\|is not known' "$tmp/err"; then
	exit 1
fi
n=$(grep -c 'asn_DFL_[0-9]*_set,' "$tmp/T.c")
[ "$n" -ge 5 ] || { echo "Only $n DEFAULT values are filled in"; exit 1; }
