#!/bin/sh

set -eu

top_srcdir=${top_srcdir:-../..}
top_builddir=${top_builddir:-../..}
asn1c=${ASN1C:-$(cd "$top_builddir" && pwd)/asn1c/asn1c}
skel=$(cd "$top_srcdir" && pwd)/skeletons
tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-518.XXXXXX") || exit 99
notice='No types found to generate code for'

cat >"$tmp/value.asn1" <<'ASN'
M DEFINITIONS ::= BEGIN
v INTEGER ::= 5
END
ASN
cat >"$tmp/template.asn1" <<'ASN'
M DEFINITIONS ::= BEGIN
PS { INTEGER:x } INTEGER ::= { 1 | x }
END
ASN
cat >"$tmp/type-template.asn1" <<'ASN'
M DEFINITIONS ::= BEGIN
T { S } ::= SEQUENCE OF S
END
ASN

for mode in c c-omit go; do
    for input in value template type-template; do
        dir="$tmp/$mode-$input"
        mkdir "$dir"
        (
            cd "$dir" || exit 99
            set --
            case "$mode" in
                c-omit) set -- -R ;;
                go) set -- -Fgo=go-out ;;
            esac
            rc=0
            "$asn1c" -S "$skel" "$@" "../$input.asn1" >stdout.log 2>stderr.log || rc=$?
            if [ "$rc" -ne 0 ] || [ "$(grep -Fxc "$notice" stderr.log)" -ne 1 ]; then
                printf '%s %s exited %s\n' "$mode" "$input" "$rc" >&2
                cat stderr.log >&2
                exit 1
            fi
            if [ "$input" = value ]; then
                test -f asn_constant.h
            else
                test ! -e asn_constant.h
            fi
            test ! -e T.c
            test ! -e T.h
            test ! -e Makefile.am.libasncodec
            if [ "$mode" = go ]; then
                test -f go-out/go.mod
            fi
        )
    done
done
