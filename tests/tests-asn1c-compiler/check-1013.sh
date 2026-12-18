#!/bin/sh
# Checking for class aliases must not instantiate another FRealSpec.
set -eu
src=${top_srcdir:-../..}
build=${top_builddir:-../..}
out=$("$build/asn1c/asn1c" -S "$src/skeletons" -P \
    -fcompound-names -gen-PER -gen-OER -gen-JER \
    "$src/tests/tests-asn1c-compiler/507-valueset-gov-real-constr-OK.asn1")
case "$out" in
    *asn_DEF_FRealSpec_P7*) echo "Unexpected asn_DEF_FRealSpec_P7"; exit 1 ;;
    *asn_DEF_FRealSpec_P0*) ;;
    *) echo "Missing FRealSpec output"; exit 1 ;;
esac
