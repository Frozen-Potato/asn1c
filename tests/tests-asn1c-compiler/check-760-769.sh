#!/bin/sh
# The time types of X.680 38: diagnostics of the refusals, the near valid
# values, what the code generator refuses and the names that unber prints.
set -eu

srcdir=${srcdir:-.}
top_srcdir=${top_srcdir:-../..}
top_builddir=${top_builddir:-../..}
asn1c=${ASN1C:-$(cd "$top_builddir" && pwd)/asn1c/asn1c}
unber=$(cd "$top_builddir" && pwd)/asn1c/unber
skel=$(cd "$top_srcdir" && pwd)/skeletons
srcabs=$(cd "$srcdir" && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-760-769.XXXXXX") || exit 99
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

diagnosed() {
    if ! grep -Fq "$1" err; then
        echo "FAIL: missing diagnostic: $1"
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
    diagnosed "$2"
}

reject_file() {
    if "$asn1c" -S "$skel" -EF "$srcabs/$1" >out 2>err; then
        echo "FAIL: $1 accepted"
        exit 1
    fi
    diagnosed "$2"
}

reject_file 762-time-reserved-type-NP.asn1 'DATE is a reserved word (X.680 12.38)'
reject_file 763-time-reserved-class-NP.asn1 'DURATION is a reserved word (X.680 12.38)'
reject_file 764-time-date-SE.asn1 'is not a value of DATE'
reject_file 765-time-duration-SE.asn1 'is not a value of DURATION'
reject_file 766-time-size-SE.asn1 'SizeConstraint is not applicable to DATE'
reject_file 767-time-range-SE.asn1 '(X.680 51.11.3)'
reject_file 768-time-unwrapped-SE.asn1 'produce a JSON string'
reject_file 769-time-subtype-SE.asn1 'outside the subtype of its type'
for word in TIME DATE TIME-OF-DAY DATE-TIME DURATION SETTINGS; do
    reject "$word ::= INTEGER" "$word is a reserved word"
done

for v in '"2000-02-29"' '"2024-02-29"' '"1582-01-01"' '"9999-12-31"'; do
    accept "x DATE ::= $v"
done
for v in '"2023-02-29"' '"1900-02-29"' '"1985-02-30"' '"1581-12-31"' \
        '"1985-13-01"' '"19850412"' '5' 'TRUE'; do
    reject "x DATE ::= $v" 'is not a value of DATE'
done
accept 'x TIME-OF-DAY ::= "24:00:00"'
accept 'x TIME-OF-DAY ::= "23:59:60"'
for v in 24:00:01 25:00:00 12:00:61 12:60:00 12:00 12:00:00Z; do
    reject "x TIME-OF-DAY ::= \"$v\"" 'is not a value of TIME-OF-DAY'
done
reject 'x DATE-TIME ::= "1985-04-12t10:15:30"' 'is not a value of DATE-TIME'
for v in P0D PT0.5S P1Y2M3DT4H5M6,7S P1W P0.5Y PT36H; do
    accept "x DURATION ::= \"$v\""
done
for v in P PT P1DT P1W2D P1WT1H P01Y P1.5Y2M p1d P1S PT1D P1M1Y P.5Y P1.Y; do
    reject "x DURATION ::= \"$v\"" 'is not a value of DURATION'
done

# X.680 Table 12, 51.3.2, 51.4, 51.12
reject 'A ::= DATE (FROM ("0".."9"))' 'PermittedAlphabet is not applicable'
reject 'A ::= DURATION (PATTERN "P1D")' 'PatternConstraint is not applicable'
reject 'A ::= INTEGER (SETTINGS "Basic=Date")' 'PropertySettings is not applicable'
reject 'A ::= DATE ("2000-01-01".."2000-13-01")' 'not a value of the type'
reject 'A ::= DATE ("2001-01-01".."2000-01-01")' 'is empty'
reject 'B ::= TIME-OF-DAY  A ::= DATE (B)' 'cannot be a contained subtype'
reject 'x DATE ::= "2000-01-01"  y TIME-OF-DAY ::= x' 'incompatible type'
reject 'A ::= DURATION (WITH COMPONENTS { years })' 'not supported yet'
reject 'A ::= DATE ("2000-01-01", ...)  x A ::= "2001-01-01"' 'outside the subtype'
accept 'A ::= DATE ("2000-01-01", ..., "2001-01-01")  x A ::= "2001-01-01"'
accept 'A ::= DATE (ALL EXCEPT "2000-01-01")  x A ::= "2000-01-02"'
reject 'A ::= DATE (ALL EXCEPT "2000-01-01")  x A ::= "2000-01-01"' 'outside the subtype'
accept 'B ::= DATE ("2000-01-01".."2000-12-31")  A ::= DATE (B EXCEPT ("2000-02-01".."2000-03-01"))  x A ::= "2000-04-01"'
accept 'A ::= DATE ("2000-01-01" EXCEPT ("2001-01-01".."2001-12-31"))'
accept 'A ::= DATE (("2000-01-01"..MAX) ^ (MIN.."2001-01-01"))  x A ::= "2000-06-01"'
accept 'A ::= DURATION ("PT2M0.000S".."PT2M59.000S")  x A ::= "PT2M1,500S"'
reject 'A ::= DURATION ("PT2M0.000S".."PT2M59.000S")  x A ::= "PT2M1.5S"' 'outside the subtype'
# the values and the inner constraints of the components of a value
reject 'S ::= CHOICE { x DATE }  v S ::= x : "bad"' 'outside the subtype'
reject 'S ::= SEQUENCE { x DATE }  v S ::= { x "bad" }' 'outside the subtype'
reject 'S ::= SEQUENCE { x DATE ("2000-01-01") }  v S ::= { x "2001-01-01" }' 'outside the subtype'
reject 'S ::= CHOICE { x DATE ("2000-01-01") }  v S ::= x : "2001-01-01"' 'outside the subtype'
reject 'S ::= SEQUENCE OF DURATION  v S ::= { "P1D", "P" }' 'outside the subtype'
accept 'S ::= SEQUENCE { x DATE ("2000-01-01") }  v S ::= { x "2000-01-01" }'
reject 'B ::= SEQUENCE { a DATE } (WITH COMPONENTS { a ("2000-13-01") })' 'not a value of the type'
reject 'B ::= SEQUENCE (WITH COMPONENT ("P")) OF DURATION' 'not a value of the type'
reject 'B ::= SEQUENCE { a DATE } (ALL EXCEPT (WITH COMPONENTS { a ("bad") }))' 'not a value of the type'
accept 'B ::= SEQUENCE { a DATE, b INTEGER } (WITH COMPONENTS { a ("2000-01-01".."2000-12-31"), b (1) })'

# equal abstract values in other words (X.680 38.2.3, 38.3.6.14)
accept 'A ::= DURATION ("P29MT0.00M")  x A ::= "P0Y29M0DT0H0,00M"'
reject 'A ::= DURATION ("P29M")  x A ::= "P29M0D"' 'outside the subtype'
reject 'C ::= CLASS { &id DURATION UNIQUE }  o1 C ::= { &id "PT0.5S" }  o2 C ::= { &id "PT0,5S" }  S C ::= { o1 | o2 }' 'X.681 9.7'

# The code generator: what is not supported yet, said in one line
generate_refused() {
    module "$1"
    shift
    message=$1
    shift
    if "$asn1c" -S "$skel" -no-gen-example "$@" m.asn1 >out 2>err; then
        echo "FAIL: generated: $message"
        exit 1
    fi
    diagnosed "$message"
}
# TIME and SETTINGS generate for every codec; a fraction of more
# than 16777216 digits is not supported with PER and OER
generate_refused 'A ::= TIME (SETTINGS "Basic=Time Time=HMSF16777217 Local-or-UTC=L")' \
    'above 16777216 is not supported with PER and OER'
generate_supported() {
    module "$1"
    shift
    if ! "$asn1c" -S "$skel" -no-gen-example "$@" m.asn1 >out 2>err; then
        echo "FAIL: the useful time type did not generate"
        cat err
        exit 1
    fi
}
generate_supported 'A ::= SEQUENCE { a SEQUENCE OF DURATION }'
generate_supported 'A ::= TIME' -no-gen-PER -no-gen-OER
generate_supported 'A ::= SEQUENCE { a DATE (SETTINGS "Year=Basic") }' \
    -no-gen-PER -no-gen-OER
generate_supported 'A ::= TIME'
generate_supported 'A ::= SEQUENCE { a DATE (SETTINGS "Year=Basic") }'
generate_supported 'A ::= TIME (SETTINGS "Basic=Time Time=HMSF16777216 Local-or-UTC=L")'
generate_supported 'A ::= TIME (SETTINGS "Basic=Time Time=HMSF16777217 Local-or-UTC=L")' -no-gen-PER -no-gen-OER
generate_supported 'A ::= DATE' -no-gen-PER
generate_supported 'A ::= DATE' -no-gen-OER
generate_supported 'C ::= CLASS { &T }  S C ::= { {&T TIME-OF-DAY} }  A ::= SEQUENCE { v C.&T ({S}) }'
# a component of a constructed DEFAULT
for v in 'SEQUENCE { a DATE } DEFAULT { a "bad" }|not a value of DATE' \
        'SEQUENCE OF DURATION DEFAULT { "P" }|not a value of DURATION' \
        'CHOICE { a TIME-OF-DAY } DEFAULT a : "24:00:01"|not a value of TIME-OF-DAY' \
        'SEQUENCE { a DATE ("2000-01-01") } DEFAULT { a "2001-01-01" }|outside the subtype'; do
    generate_refused "A ::= SEQUENCE { x ${v%|*} }" "${v#*|}" \
        -no-gen-PER -no-gen-OER
done
module 'd DATE ::= "2000-01-01"  A ::= SEQUENCE { x SEQUENCE { a DATE } DEFAULT { a d } }'
"$asn1c" -S "$skel" -no-gen-example -no-gen-PER -no-gen-OER m.asn1 >out 2>err || {
    echo "FAIL: DEFAULT with a value reference"; cat err; exit 1; }
module 'A ::= SEQUENCE { a INTEGER }  d DATE ::= "2000-01-01"'
"$asn1c" -S "$skel" -no-gen-example m.asn1 >out 2>err || {
    echo "FAIL: a time value alone stops the generator"; cat err; exit 1; }

# unber knows the tags 14 and 31 to 34
printf '\037\037\01019850412\037\040\006152746\037\041\01619850412101530\037\042\0041Y6M\016\00412:0' > t.ber
"$unber" t.ber > out 2>err
for name in DATE TIME-OF-DAY DATE-TIME DURATION TIME; do
    grep -Fq "\"$name\"" out || { echo "FAIL: unber: no $name"; cat out; exit 1; }
done
grep -Fq '19850412<' out || { echo "FAIL: unber: contents"; cat out; exit 1; }
echo "PASS: the time types of X.680 38"
