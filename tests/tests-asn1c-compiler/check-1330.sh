#!/bin/sh
# DATE, TIME-OF-DAY, DATE-TIME, DURATION as a contained subtype of TIME: the
# same answer as for a type with their SETTINGS (X.680 38.4, 51.3.2).
set -eu

srcdir=${srcdir:-.}
top_srcdir=${top_srcdir:-../..}
top_builddir=${top_builddir:-../..}
asn1c=${ASN1C:-$(cd "$top_builddir" && pwd)/asn1c/asn1c}
skel=$(cd "$top_srcdir" && pwd)/skeletons
tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-1330.XXXXXX") || exit 99
cd "$tmp" || exit 99

plain='D ::= DURATION A ::= DATE O ::= TIME-OF-DAY B ::= DATE-TIME'
full='D ::= TIME (SETTINGS "Basic=Interval Interval-type=D")
A ::= TIME (SETTINGS "Basic=Date Date=YMD Year=Basic")
O ::= TIME (SETTINGS "Basic=Time Time=HMS Local-or-UTC=L")
B ::= TIME (SETTINGS "Basic=Date-Time Date=YMD Year=Basic Time=HMS Local-or-UTC=L")'

compile() {
    printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\n%s\nEND\n' "$1" "$2" > m.asn1 || exit 99
    "$asn1c" -S "$skel" -EF m.asn1 >out 2>err
}

accept() {
    for defs in "$plain" "$full"; do
        if ! compile "$defs" "$1"; then
            echo "FAIL: refused: $1"
            cat err
            exit 1
        fi
    done
}

reject() {
    for defs in "$plain" "$full"; do
        if compile "$defs" "$1"; then
            echo "FAIL: accepted: $1"
            exit 1
        fi
        if ! grep -Fq "$2" err; then
            echo "FAIL: missing diagnostic '$2' for: $1"
            cat err
            exit 1
        fi
    done
}

out='outside the subtype'
for pair in 'D P1D' 'A 2020-01-01' 'O 12:34:56' 'B 2020-01-01T12:34:56'; do
    t=${pair% *}
    v=${pair#* }
    accept "T ::= TIME ($t) x T ::= \"$v\""
    accept "T ::= TIME (INCLUDES $t) x T ::= \"$v\""
    accept "T ::= TIME (ALL EXCEPT (ALL EXCEPT $t)) x T ::= \"$v\""
    accept "T ::= TIME ($t | \"2020\") x T ::= \"2020\""
    reject "T ::= TIME (ALL EXCEPT $t) x T ::= \"$v\"" "$out"
    for other in 2020 R5/P1D 12:34Z 2020-01-01T12:34:56Z; do
        reject "T ::= TIME ($t) x T ::= \"$other\"" "$out"
        reject "T ::= TIME (INCLUDES $t) x T ::= \"$other\"" "$out"
        reject "T ::= TIME (ALL EXCEPT (ALL EXCEPT $t)) x T ::= \"$other\"" "$out"
        reject "T ::= TIME ($t, ...) x T ::= \"$other\"" "$out"
        accept "T ::= TIME (ALL EXCEPT $t) x T ::= \"$other\""
        accept "T ::= TIME ($t, ..., \"$other\") x T ::= \"$other\""
    done
done

reject 'T ::= TIME (D | A) x T ::= "12:00:00"' "$out"
accept 'T ::= TIME (D | A) x T ::= "2020-01-01"'
reject 'T ::= TIME (D EXCEPT "P1D") x T ::= "P1D"' "$out"
accept 'T ::= TIME (D EXCEPT "P1D") x T ::= "P2D"'
reject 'T ::= TIME (D) U ::= TIME (T) x U ::= "2020"' "$out"
reject 'V TIME ::= { D } x TIME (V) ::= "2020"' "$out"
accept 'V TIME ::= { D } x TIME (V) ::= "P1D"'
reject 'T ::= TIME (D) S ::= SEQUENCE { a T DEFAULT "2020" }' "$out"
accept 'T ::= TIME (D) S ::= SEQUENCE { a T DEFAULT "P1D" }'
reject 'T ::= TIME (D) CL ::= CLASS { &v T } o CL ::= { &v "2020" }' "$out"
reject 'P {TIME:n} ::= SEQUENCE { a TIME (D) DEFAULT n } S ::= P { "2020" }' "$out"
accept 'P {TIME:n} ::= SEQUENCE { a TIME (D) DEFAULT n } S ::= P { "P1D" }'
reject 'S ::= SEQUENCE { a TIME } T ::= S (WITH COMPONENTS { a (D) }) x T ::= { a "2020" }' "$out"
accept 'S ::= SEQUENCE { a TIME } T ::= S (WITH COMPONENTS { a (D) }) x T ::= { a "P1D" }'
reject 'S ::= SEQUENCE OF TIME T ::= S (WITH COMPONENT (D)) x T ::= { "P1D", "2020" }' "$out"
# Serial constraints and an intersection that leave nothing are not judged
accept 'T ::= TIME (D) (SETTINGS "Basic=Date")'
accept 'T ::= TIME (D ^ A)'
# "2020" is a date (Basic=Date), but not one of DATE
accept 'T ::= TIME ((SETTINGS "Basic=Date") EXCEPT A) x T ::= "2020"'
reject 'T ::= TIME ((SETTINGS "Basic=Date") EXCEPT A) x T ::= "2020-01-01"' "$out"
# A governor that is a useful time type itself
accept 'T ::= TIME (D) U ::= DURATION (T) x U ::= "P1D"'
echo 'PASS: useful time types as contained subtypes of TIME'
