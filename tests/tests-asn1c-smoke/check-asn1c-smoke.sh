#!/usr/bin/env bash

set -x
set -e
set -o pipefail

top_builddir=${top_builddir:-../..}
top_srcdir=${top_srcdir:-../..}

cleanup() {
    rm -rf *.[acho] Makefile.am.* *.mk *.txt *.asn
    rm -f converter-example
}

print_state() {
    local err=$?
    set +x
    set +e
    trap "" EXIT ERR
    echo "Error $err while processing:"
    cat test.asn
    cat status.txt
    echo "FAILED"
    exit $err
}

# The skeleton objects are compiled once per key (flags, ASN_MODULE_CFLAGS)
# and copied into the project, see tests/skel-cache.mk. The first type
# (INTEGER) is built the plain way, with the generated converter-example.mk
# alone, in every variant; set ASN1C_TEST_SKEL_CACHE=0 to build all that way.
skel_src_dir=$(cd "${top_srcdir}/skeletons" && pwd)
skel_key=$(printf '%s\n' "${CC:-cc}" "-O0" "${skel_src_dir}" | cksum | cut -d' ' -f1)
use_skel_cache=yes
case "${ASN1C_TEST_SKEL_CACHE:-1}" in 0|no|off|false) use_skel_cache=no;; esac

verify() {
    local type="$1"
    local flags="$2"

    cleanup

    asncmd="${top_builddir}/asn1c/asn1c -Wdebug-compiler -flink-skeletons -S ${top_srcdir}/skeletons $flags test.asn"

    {
    echo "$asncmd"
    echo "${MAKE:-make} -f converter-example.mk"
    } > status.txt

    echo "Module DEFINITIONS::=BEGIN T::=$type END" > test.asn
    $asncmd
    if [ "${use_skel_cache}" = yes ] && [ "${plain_build:-no}" = no ]; then
        {
        echo "SKEL_SRC_DIR = ${skel_src_dir}"
        echo "SKEL_CACHE_DIR = $(pwd)/skel-cache/${skel_key}"
        echo "SKEL_BASE_CFLAGS = -O0"
        echo "include converter-example.mk"
        echo "include $(cd "${top_srcdir}" && pwd)/tests/skel-cache.mk"
        } > smoke.mk
        CFLAGS=-O0 ${MAKE:-make} -f smoke.mk | tail -10
    else
        CFLAGS=-O0 ${MAKE:-make} -f converter-example.mk | tail -10
    fi
}

verify_type_with_variants() {
    local type="$1"
    for flags in "-no-gen-PER" "-no-gen-OER" "-no-gen-PER -no-gen-OER" ""; do
        for native in "" "-fwide-types"; do
            verify "$type" "$flags $native"
        done
    done
}

verify_compile_and_link_variants() {
    plain_build=yes
    for type in INTEGER "INTEGER(0..1)" "ENUMERATED{foo}" NULL BOOLEAN \
                "BIT STRING" \
                "OBJECT IDENTIFIER" "RELATIVE-OID" \
                "SEQUENCE{f INTEGER}" \
                "CHOICE{f INTEGER}" \
                "OCTET STRING" IA5String "IA5String(SIZE(1))" UTF8String \
                REAL "SET OF INTEGER" "SEQUENCE OF INTEGER"; do
        verify_type_with_variants "$type"
        plain_build=no
    done
}

trap print_state EXIT ERR
if [ "x$*" = "x" ]; then
    verify_compile_and_link_variants
else
    for type in "$@"; do
        verify_type_with_variants "$type"
    done
fi
set +x
trap '' EXIT ERR

cleanup
echo "OK"
