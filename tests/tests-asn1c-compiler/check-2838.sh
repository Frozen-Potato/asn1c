#!/bin/sh

# X.680 25.12, 16.3, 51.2: a DEFAULT or value of UTCTime or GeneralizedTime
# outside of the single values is refused.

top_builddir="${top_builddir:-../..}"
top_srcdir="${top_srcdir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2838.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# $1: the assignments, which asn1c refuses
refuse() {
    cat >"$tmp/m.asn1" <<EOM
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
U ::= UTCTime ("270101000000Z" | "280101000000Z")
G ::= GeneralizedTime ("20270101000000Z")
$1
END
EOM
    if "$asn1c" -S "$skel" -E -F "$tmp/m.asn1" >/dev/null 2>"$tmp/err" \
        || ! grep -q 'outside the subtype' "$tmp/err"; then
        echo "FAIL: $1"
        head -3 "$tmp/err"
        fail=1
    fi
}

refuse 'S ::= SEQUENCE { x U DEFAULT "270101000001Z" }'
refuse 't U ::= "2901010000Z"'
refuse 't G ::= "20270101000000"'
refuse 't G ::= "20270101000000.5Z"'
refuse 'V UTCTime ::= { "270101000000Z" }
S ::= SEQUENCE { x UTCTime (V) DEFAULT "270101000001Z" }'

# A constructed single value which holds a local time: every other value is
# refused, with a warning that the time with "Z" may be taken for it.
# run TZ VALUE STATUS: the check of VALUE in the time zone TZ
cat >"$tmp/y.asn1" <<EOM
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
S ::= SEQUENCE { z GeneralizedTime }
T ::= S ({z "20270101000000"})
C ::= CLASS { &id GeneralizedTime UNIQUE }
Ids C ::= { {&id "20270101000000Z"} }
U ::= SEQUENCE { i C.&id ({Ids}) }
L ::= GeneralizedTime ("20270101000000")
END
EOM
cat >"$tmp/y.c" <<EOM
#include <string.h>
#include <T.h>
#include <U.h>
#include <L.h>
static unsigned char buf[100];
static size_t len;
static int out(const void *p, size_t n, void *key) {
    (void)key;
    if(len + n > sizeof(buf)) return -1;
    memcpy(buf + len, p, n);
    len += n;
    return 0;
}
/* the value of L; with "rt", as it arrives by each transfer syntax */
static int local(const char *value, int rt) {
    static const enum asn_transfer_syntax syntax[] = { ATS_BER, ATS_DER,
        ATS_BASIC_OER, ATS_CANONICAL_OER, ATS_UNALIGNED_BASIC_PER };
    char xer[100] = "<L>";
    char err[100];
    size_t n, i;
    strcat(strcat(xer, value), "</L>");
    for(i = 0; i < (rt ? sizeof(syntax) / sizeof(syntax[0]) : 1); i++) {
        L_t *st = 0, *back = 0;
        if(xer_decode(0, &asn_DEF_L, (void **)&st, xer, strlen(xer)).code
            != RC_OK)
            return 2;
        n = sizeof(err);
        if(asn_check_constraints(&asn_DEF_L, st, err, &n)) return 1;
        if(rt) {
            len = 0;
            if(asn_encode(0, syntax[i], &asn_DEF_L, st, out, 0).encoded < 0
               || asn_decode(0, syntax[i], &asn_DEF_L, (void **)&back, buf,
                             len).code != RC_OK)
                return 2;
            n = sizeof(err);
            if(asn_check_constraints(&asn_DEF_L, back, err, &n)) return 1;
        }
    }
    return 0;
}
int main(int argc, char **argv) {
    char xer[100] = "<T><z>";
    char err[100];
    size_t n = sizeof(err);
    T_t *st = 0;
    if(argc == 3 && !strcmp(argv[2], "rt")) return local(argv[1], 1);
    if(argc == 3 && !strcmp(argv[2], "local")) return local(argv[1], 0);
    if(argc == 3) {     /* the identifier of U */
        U_t *u = 0;
        strcat(strcat(strcpy(xer, "<U><i>"), argv[1]), "</i></U>");
        if(xer_decode(0, &asn_DEF_U, (void **)&u, xer, strlen(xer)).code
            != RC_OK)
            return 2;
        return asn_check_constraints(&asn_DEF_U, u, err, &n) ? 1 : 0;
    }
    if(argc != 2) return 2;
    strcat(strcat(xer, argv[1]), "</z></T>");
    if(xer_decode(0, &asn_DEF_T, (void **)&st, xer, strlen(xer)).code != RC_OK)
        return 2;
    return asn_check_constraints(&asn_DEF_T, st, err, &n) ? 1 : 0;
}
EOM
mkdir "$tmp/y"
"$asn1c" -S "$skel" -D "$tmp/y" "$tmp/y.asn1" >/dev/null 2>"$tmp/err"
grep -q 'X\.680 46\.2' "$tmp/err" || { echo "FAIL: no warning"; fail=1; }
rm "$tmp/y/converter-example.c"
if ${CC:-cc} $CFLAGS -I"$tmp/y" -o "$tmp/y/t" "$tmp/y.c" "$tmp"/y/*.c -lm \
    >"$tmp/err" 2>&1
then
    run() {
        TZ="$1" "$tmp/y/t" "$2"
        [ $? -eq "$3" ] || { echo "FAIL: TZ=$1 $2"; fail=1; }
    }
    for tz in UTC0 XXX-2; do
        run "$tz" 20270101000000 0
        run "$tz" 20280101000000 1
        run "$tz" 20280101000000Z 1
    done
    run XXX-2 20270101000000Z 1
    # on a machine on UTC a local time still selects the identifier with "Z"
    TZ=XXX-2 "$tmp/y/t" 20270101000000 id
    [ $? -eq 1 ] || { echo "FAIL: local identifier"; fail=1; }
    for tz in UTC0 XXX-2; do
        TZ="$tz" "$tmp/y/t" 20270101000000Z id
        [ $? -eq 0 ] || { echo "FAIL: TZ=$tz identifier"; fail=1; }
    done
    # expect TZ VALUE MODE STATUS
    expect() {
        TZ="$1" "$tmp/y/t" "$2" "$3"
        [ $? -eq "$4" ] || { echo "FAIL: TZ=$1 L $2 $3"; fail=1; }
    }
    # our encodings write a local time with "Z": that is accepted
    for tz in UTC0 XXX-2; do
        expect "$tz" 20270101000000 rt 0
        expect "$tz" 20280101000000 local 1
    done
    expect UTC0 20270101000000Z local 0
    expect XXX-2 20270101000000+0200 local 0
    expect XXX-2 20270101000000Z local 1
else
    echo "FAIL: compile"
    head -5 "$tmp/err"
    fail=1
fi

exit $fail
