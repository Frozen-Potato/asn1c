#!/bin/sh
# Duration components and recurrence digits.
set -eu

srcdir=${srcdir:-.}
top_srcdir=${top_srcdir:-../..}
top_builddir=${top_builddir:-../..}
asn1c=${ASN1C:-$(cd "$top_builddir" && pwd)/asn1c/asn1c}
skel=$(cd "$top_srcdir" && pwd)/skeletons
tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-1290.XXXXXX") || exit 99
cd "$tmp" || exit 99

module() {
    printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\nEND\n' "$1" > m.asn1
}

accept() {
    module "$1"
    if ! "$asn1c" -S "$skel" -EF m.asn1 >out 2>err; then
        echo "FAIL: refused: $1"
        cat err
        exit 1
    fi
}

reject() {
    module "$1"
    if "$asn1c" -S "$skel" -EF m.asn1 >out 2>err; then
        echo "FAIL: accepted: $1"
        exit 1
    fi
    if ! grep -Fq "$2" err; then
        echo "FAIL: missing diagnostic '$2' for: $1"
        cat err
        exit 1
    fi
}

accept 'D ::= DURATION (WITH COMPONENTS { years }) x D ::= "P0Y"'
accept 'D ::= DURATION (WITH COMPONENTS { months }) x D ::= "P0Y1M"'
accept 'D ::= TIME ("P1D".."P3D") (WITH COMPONENTS { days })'
accept 'D ::= TIME ("P1D" | "P2W") (WITH COMPONENTS { ..., years ABSENT })'
accept 'D ::= DURATION (WITH COMPONENTS { days }, ..., WITH COMPONENTS { weeks }) x D ::= "P2W"'
accept 'D ::= DURATION ((WITH COMPONENTS { days }) EXCEPT "P3D")'
accept 'D ::= DURATION (ALL EXCEPT (WITH COMPONENTS { ..., weeks PRESENT }))'
accept 'D ::= DURATION (WITH COMPONENTS { ..., days (3..9) OPTIONAL }) x D ::= "PT5S"'
accept 'D ::= DURATION (WITH COMPONENTS { ..., days (3) PRESENT }) V D ::= { "P3D" }'
reject 'D ::= DURATION (WITH COMPONENTS { days }) x D ::= "P1Y"' 'outside the subtype'
reject 'D ::= DURATION (WITH COMPONENTS { days }) S ::= SEQUENCE { d D DEFAULT "P1Y" }' 'outside the subtype'
reject 'D ::= DURATION (WITH COMPONENTS { days }) CL ::= CLASS { &d D } obj CL ::= { &d "P3Y" }' 'outside the subtype'
reject 'D ::= DURATION (WITH COMPONENTS { days }) V D ::= { "P3Y" }' 'outside its parent'
reject 'D ::= TIME (WITH COMPONENTS { years })' 'duration subtype'
reject 'D ::= DATE (WITH COMPONENTS { years })' 'duration subtype'
for fields in 'day' 'days, days' 'days, years' 'weeks, hours' 'days ABSENT' \
    'days ("x")' 'days (-1)' 'days (SIZE (1))' \
    'days, fractional-part (WITH COMPONENTS { number-of-digits (0) })'; do
    c="WITH COMPONENTS { $fields }"
    for form in "($c)" "ALL EXCEPT ($c)" "\"P1D\" EXCEPT ($c)" "($c) | \"P2W\""; do
        reject "T ::= DURATION ($form)" 'FATAL:'
    done
done

accept 'T ::= TIME (MIN..2) x T ::= "R15/P1D"'
accept 'D ::= DURATION (WITH COMPONENTS { days (9223372036854775808..MAX) }) x D ::= "P9223372036854775808D"'
reject 'T ::= TIME (MIN<..2) x T ::= "R5/P1D"' "outside the subtype"
reject 'T ::= TIME (1..2) (SETTINGS "Basic=Date")' "empty recurrence"
accept 'T ::= TIME (3..MAX) x T ::= "R/P1D"'
accept 'T ::= TIME (ALL EXCEPT (4..2))'
accept 'T ::= TIME ("P2W" EXCEPT (4..2))'
accept 'T ::= TIME ((4..2) | "P2W")'
accept 'T ::= TIME (SETTINGS "Basic=Date") (ALL EXCEPT (1..3))'
accept 'T ::= TIME (1..2, ..., 4..5) x T ::= "R1234/P1D"'
accept 'T {INTEGER:n} ::= TIME (1..n) S ::= T {2} x S ::= "R5/P1D"'
reject 'T ::= TIME (1..2) x T ::= "R100/P1D"' 'outside the subtype'
reject 'T ::= TIME (1..2) V T ::= { "R100/P1D" }' 'outside its parent'
reject 'T ::= TIME (1..2) x T ::= "R/P1D"' 'outside the subtype'
reject 'T ::= TIME (1..2) x T ::= "P1D"' 'outside the subtype'
reject 'T ::= TIME (1<..<2)' 'empty recurrence'
reject 'T ::= TIME (3)' 'not a value'
for parent in DATE DURATION 'TIME (SETTINGS "Basic=Date")'; do
    reject "T ::= $parent (1..2)" 'empty recurrence'
done
for form in '(1.."P1D")' 'ALL EXCEPT (1.."P1D")' '"P1D" EXCEPT ("P1D"..1)' '("P1D"..1) | "P2W"'; do
    reject "T ::= TIME ($form)" 'both recurrence'
done
accept 'D ::= TIME (SETTINGS "Basic=Interval Interval-type=D") S ::= SEQUENCE { a D } (WITH COMPONENTS { a (WITH COMPONENTS { days }) })'
accept 'D ::= TIME ((SETTINGS "Basic=Interval") EXCEPT ((SETTINGS "Interval-type=SD") | (SETTINGS "Interval-type=DE") | (SETTINGS "Interval-type=SE"))) (WITH COMPONENTS { days })'
accept 'D ::= DURATION (WITH COMPONENTS { days ((5..1) | 7) })'
reject 'D ::= DURATION (WITH COMPONENTS { days (5..1) })' 'empty INTEGER'
reject 'T ::= TIME (SETTINGS "Basic=Rec-Interval Recurrence=R3") (1..2)' 'empty recurrence'
reject 'T ::= TIME (1..2) E ::= T ("R100/P1D")' 'outside its parent'
# A contained subtype: its built-in type counts, with constraints or not
accept 'D ::= DURATION T ::= TIME (D) (WITH COMPONENTS { days }) x T ::= "P2D"'
accept 'D ::= DURATION (WITH COMPONENTS { ..., days }) T ::= TIME (INCLUDES D) (WITH COMPONENTS { ..., days (2) }) x T ::= "P2D"'
accept 'D ::= DURATION (ALL EXCEPT "P1D") T ::= TIME (D) (WITH COMPONENTS { days })'
accept 'D ::= DURATION E ::= TIME (D) T ::= E (WITH COMPONENTS { days })'
accept 'D ::= DURATION T ::= TIME (D | (1..2)) x T ::= "R5/P1D"'
accept 'D ::= DURATION T ::= TIME (ALL EXCEPT D) (1..2)'
reject 'D ::= DATE T ::= TIME (D) (WITH COMPONENTS { days })' 'duration subtype'
reject 'D ::= DURATION E ::= DATE T ::= TIME (D | E) (WITH COMPONENTS { days })' 'duration subtype'
reject 'D ::= DATE T ::= TIME (D) (1..2)' 'empty recurrence'
accept 'I ::= INTEGER (-3..4) T ::= DURATION (WITH COMPONENTS { days (INCLUDES I) }) x T ::= "P4D"'
reject 'I ::= INTEGER (-3..4) T ::= DURATION (WITH COMPONENTS { days (I) }) x T ::= "P5D"' 'outside the subtype'
reject 'I ::= IA5String ("a") T ::= DURATION (WITH COMPONENTS { days (I) })' 'FATAL:'
echo 'PASS: duration components and recurrence digits'
