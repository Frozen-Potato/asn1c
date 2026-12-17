#!/bin/sh
# The type TIME and the SETTINGS constraint of X.680 38 and 51.10: what is
# accepted, what is refused with which diagnostic, each refusal next to a
# valid neighbour, and the SETTINGS text inside EXCEPT, ALL EXCEPT, unions,
# intersections and parameters.
set -eu

srcdir=${srcdir:-.}
top_srcdir=${top_srcdir:-../..}
top_builddir=${top_builddir:-../..}
asn1c=${ASN1C:-$(cd "$top_builddir" && pwd)/asn1c/asn1c}
skel=$(cd "$top_srcdir" && pwd)/skeletons
tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-802-809.XXXXXX") || exit 99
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

# The property and the setting of a pair, and the pairs, as 51.10.2-4 say
accept 'T ::= TIME (SETTINGS "Basic=Date")'
accept 'T ::= TIME (SETTINGS "Basic=Date Date=YMD Year=Basic")'
accept 'T ::= TIME (SETTINGS "  Basic=Date   Date=YMD  ")'
reject 'T ::= TIME (SETTINGS "Basic")' 'pairs'
reject 'T ::= TIME (SETTINGS "")' 'pairs'
reject 'T ::= TIME (SETTINGS "Basic=")' 'pairs'
reject 'T ::= TIME (SETTINGS "Basics=Date")' 'unknown property'
reject 'T ::= TIME (SETTINGS "Basic=Datetime")' 'unknown setting'
reject 'T ::= TIME (SETTINGS "Basic=Date Basic=Date")' 'twice'
reject 'T ::= TIME (SETTINGS "Year=L4")' 'unknown setting'
accept 'T ::= TIME (SETTINGS "Year=L5")'
reject 'T ::= TIME (SETTINGS "Time=HF0")' 'unknown setting'
accept 'T ::= TIME (SETTINGS "Time=HF1")'
reject 'T ::= TIME (SETTINGS "Recurrence=R0")' 'unknown setting'
accept 'T ::= TIME (SETTINGS "Recurrence=R1")'
# Table 13
reject 'T ::= TIME (SETTINGS "Basic=Date Time=HMS")' 'Table 13'
accept 'T ::= TIME (SETTINGS "Basic=Time Time=HMS")'
reject 'T ::= TIME (SETTINGS "Basic=Time Year=Basic")' 'Table 13'
accept 'T ::= TIME (SETTINGS "Basic=Date Year=Basic")'
reject 'T ::= TIME (SETTINGS "Basic=Interval Recurrence=R1")' 'Table 13'
accept 'T ::= TIME (SETTINGS "Basic=Rec-Interval Recurrence=R1")'
# The SETTINGS text is checked wherever it stands
reject 'T ::= TIME (SETTINGS "Basic=Date" EXCEPT SETTINGS "Basics=Date")' 'unknown property'
accept 'T ::= TIME (SETTINGS "Basic=Date" EXCEPT SETTINGS "Basic=Date Date=YMD")'
reject 'T ::= TIME (ALL EXCEPT SETTINGS "Year=L4")' 'unknown setting'
accept 'T ::= TIME (ALL EXCEPT SETTINGS "Year=L5")'
reject 'T ::= TIME (SETTINGS "Basic=Date" | SETTINGS "Basic=Rec-interval")' 'unknown setting'
accept 'T ::= TIME (SETTINGS "Basic=Date" | SETTINGS "Basic=Rec-Interval")'
reject 'T ::= TIME (SETTINGS "Basic=Date" ^ SETTINGS "Time=HMS Time=HMS")' 'twice'
accept 'T ::= TIME (SETTINGS "Basic=Date" ^ SETTINGS "Year=Basic")'
reject 'T ::= TIME (SETTINGS "Basic=Date", ..., SETTINGS "Basic=Dat")' 'unknown setting'
accept 'T ::= TIME (SETTINGS "Basic=Date", ..., SETTINGS "Basic=Time")'
reject 'T ::= TIME (SETTINGS "Basic=Date") (SETTINGS "Basic=Dat")' 'unknown setting'
accept 'T ::= TIME (SETTINGS "Basic=Date") (SETTINGS "Year=Basic")'
# The types it applies to (X.680 51.10.1)
accept 'T ::= DATE (SETTINGS "Year=Basic")'
accept 'T ::= TIME-OF-DAY (SETTINGS "Time=HMS")'
accept 'T ::= DATE-TIME (SETTINGS "Year=Basic")'
accept 'T ::= DURATION (SETTINGS "Basic=Interval")'
reject 'T ::= UTCTime (SETTINGS "Basic=Date-Time")' 'not applicable'
reject 'T ::= GeneralizedTime (SETTINGS "Basic=Date-Time")' 'not applicable'
accept 'D ::= DATE
T ::= D (SETTINGS "Year=Basic")'
reject 'T ::= INTEGER (SETTINGS "Basic=Date")' 'not applicable'
reject 'T ::= IA5String (SETTINGS "Basic=Date")' 'not applicable'
reject 'T ::= OCTET STRING (SETTINGS "Basic=Date")' 'not applicable'
# Contradiction with the type itself leaves nothing (X.680 51.10.5)
reject 'T ::= DATE (SETTINGS "Year=Negative")' 'empty'
accept 'T ::= TIME (SETTINGS "Year=Negative")'
# Time point ranges and duration ranges (51.11, 51.12)
accept 'T ::= TIME ("1985-04-12".."1985-06-25")'
reject 'T ::= TIME ("1985-04-12".."15:27:46")' 'X.680 51'
reject 'T ::= TIME ("P1D".."1985-04-12")' 'X.680 51'
accept 'T ::= TIME ("P1D".."P5D")'
accept 'T ::= TIME ("P1D"<..<"P5D")'
reject 'T ::= TIME ("1985-04-12T10:00+01".."1985-04-13T10:00+02")' 'X.680 51'
# What stays refused for now
reject 'T ::= TIME (WITH COMPONENTS { a ABSENT })' 'X.680 38.4.4'
# A TIME value must be one
reject 'v TIME ::= "1985-02-29"' 'is not a value of TIME'
reject 'v TIME ::= "24:00:01"' 'is not a value of TIME'
reject 'v TIME ::= "R05/P1D"' 'is not a value of TIME'
reject 'v TIME ::= "-0000-01-01"' 'is not a value of TIME'
accept 'v TIME ::= "R5/P1D"'
accept 'v TIME ::= "+11985-04-12"'
accept 'v TIME ::= "1985-04-12T24:00:00,0"'
reject 'T ::= TIME (SETTINGS "Basic=Date")
v T ::= "15:27:46"' 'outside the subtype'
accept 'T ::= TIME (SETTINGS "Basic=Date")
v T ::= "1985-04-12"'
# One setting for both points of an interval (Table 6 NOTEs, 38.2.1)
reject 'v TIME ::= "1581-01-01/1582-01-01"' 'is not a value of TIME'
accept 'v TIME ::= "1582-01-01/1583-01-01"'
reject 'v TIME ::= "1985-04-12/1985-102"' 'is not a value of TIME'
reject 'v TIME ::= "10:00/10:00:30"' 'is not a value of TIME'
reject 'v TIME ::= "10:00:00,5/10:00:00,55"' 'is not a value of TIME'
accept 'v TIME ::= "10:00:00,5/10:00:01,5"'
reject 'v TIME ::= "10:00:00Z/10:00:00"' 'is not a value of TIME'
accept 'v TIME ::= "10:00:00Z/11:00:00Z"'
# No time of day after a date of reduced accuracy (ISO 8601 4.3.3 c))
reject 'v TIME ::= "1985-04T10:15"' 'is not a value of TIME'
reject 'v TIME ::= "19CT12"' 'is not a value of TIME'
accept 'v TIME ::= "1985-04-12T10:15"'
accept 'v TIME ::= "1985-102T10:15"'
accept 'v TIME ::= "1985-W15-5T10:15"'
# Such SETTINGS are legal text (Table 13) that selects no value: an empty
# subtype, refused as the other empty subtypes are (X.680 51.10.5)
reject 'T ::= TIME (SETTINGS "Basic=Date-Time Date=YM")' 'is empty'
reject 'T ::= TIME (SETTINGS "Basic=Interval Interval-type=SE SE-point=Date-Time Date=YW")' 'is empty'
reject 'T ::= TIME (SETTINGS "Basic=Rec-Interval Interval-type=SD SE-point=Date-Time Date=C")' 'is empty'
accept 'T ::= TIME (SETTINGS "Basic=Date-Time Date=YD")'
accept 'T ::= TIME (SETTINGS "Date=YM")'
accept 'T ::= TIME (SETTINGS "Basic=Interval Interval-type=SE SE-point=Date Date=YM")'
accept 'T ::= TIME (ALL EXCEPT SETTINGS "Basic=Date-Time Date=C")'
accept 'T ::= TIME ((SETTINGS "Basic=Date-Time Date=YM") | (SETTINGS "Basic=Date"))'
reject 'v T ::= "1985-04T10:15"
T ::= TIME ((SETTINGS "Basic=Date-Time Date=YM") | (SETTINGS "Basic=Date"))' 'is not a value of'
# The useful types keep their settings: a SETTINGS constraint on them is checked
accept 'T ::= DATE (SETTINGS "Year=Basic")
v T ::= "1985-04-12"'
reject 'T ::= DATE (SETTINGS "Year=Basic")
v T ::= "1500-04-12"' 'is not a value of'

# The defined time types of X.680 Annex B (skeletons/standard-modules) are
# there only for a module that imports them
module 'YEAR ::= INTEGER
HOURS ::= SEQUENCE { a INTEGER }
CENTURY ::= BOOLEAN
S ::= SEQUENCE { y YEAR, h HOURS, c CENTURY }'
mkdir -p plain && (cd plain && "$asn1c" -S "$skel" -no-gen-example ../m.asn1 >../out 2>../err) || {
    echo "FAIL: user types named like the defined time types"; cat err; exit 1; }
if grep -Eq 'WARNING|clash|FATAL' err; then
    echo "FAIL: a diagnostic for user types named like the defined time types"; cat err; exit 1
fi
for f in YEAR.c HOURS.c CENTURY.c S.c; do
    test -f "plain/$f" || { echo "FAIL: plain/$f not generated"; exit 1; }
done
test ! -f plain/ANY-YEAR.c || { echo "FAIL: a defined time type generated unused"; exit 1; }
test ! -f plain/MINUTES.c || { echo "FAIL: a defined time type generated unused"; exit 1; }
module 'IMPORTS YEAR-MONTH-DAY, SECONDS-UTC FROM DefinedTimeTypes {joint-iso-itu-t asn1(1) specification(0) modules(0) defined-types-module(3)};
S ::= SEQUENCE { d YEAR-MONTH-DAY, t SECONDS-UTC }'
mkdir -p imp && (cd imp && "$asn1c" -S "$skel" -no-gen-example ../m.asn1 >../out 2>../err) || {
    echo "FAIL: importing the defined time types"; cat err; exit 1; }
for f in YEAR-MONTH-DAY.c SECONDS-UTC.c S.c; do
    test -f "imp/$f" || { echo "FAIL: imp/$f not generated"; exit 1; }
done
test ! -f imp/YEAR.c || { echo "FAIL: a defined time type that is not imported was generated"; exit 1; }
grep -Fq 'TIME: row 7 of X.691 Table 2' imp/YEAR-MONTH-DAY.c || { echo "FAIL: YEAR-MONTH-DAY is not row 7"; exit 1; }
grep -Fq 'TIME: row 22 of X.691 Table 2' imp/SECONDS-UTC.c || { echo "FAIL: SECONDS-UTC is not row 22"; exit 1; }
module 'IMPORTS NOT-THERE FROM DefinedTimeTypes {joint-iso-itu-t asn1(1) specification(0) modules(0) defined-types-module(3)};
S ::= SEQUENCE { d NOT-THERE }'
if "$asn1c" -S "$skel" -no-gen-example m.asn1 >out 2>err; then
    echo "FAIL: an import of a type that DefinedTimeTypes does not have"; exit 1
fi
# TIME is a reserved word, not a name
reject 'TIME ::= INTEGER' 'TIME is a reserved word'
echo "PASS: TIME and SETTINGS (X.680 38, 51.10-51.12)"
