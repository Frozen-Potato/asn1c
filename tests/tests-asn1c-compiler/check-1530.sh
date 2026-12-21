#!/bin/sh
set -eu
compiler=${top_builddir:-../..}/asn1c/asn1c
src=${top_srcdir:-../..}
limit=
if command -v timeout >/dev/null 2>&1 && timeout 60 true 2>/dev/null; then
    limit="timeout 60"
fi
$limit "$compiler" -S "$src/skeletons" -P -fcompound-names \
    "$src/tests/tests-asn1c-compiler/1530-walk-OK.asn1" >/dev/null
