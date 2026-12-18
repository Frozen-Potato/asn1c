#!/bin/sh

# Value set fields of an inline ENUMERATED type, of a parameterized type and
# of the type of a fixed-type field of another class are read (X.681 9.9, 11.7,
# 14.3); a junk element is refused with the exit status 65 and a message with
# the clause. The value set fields have no value in the tables (the cells are
# undefined), as for the value set fields that were read before. A list of
# character strings is refused for a field that is no character string type
# (X.680 41.8).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
src="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"

d="$(pwd)/.vs-field-types.tmp"
mkdir -p "$d" || exit 99
fail=0

# $1 module, $2 expected exit status, $3 text of the FATAL ("" for none)
run() {
	mkdir -p "$d/$1"
	out=$(cd "$d/$1" && "$asn1c" -S "$skel" -fcompound-names -no-gen-example \
		"$src/$1.asn1" 2>&1)
	rc=$?
	[ $rc = "$2" ] || { echo "FAIL: $1: exit status $rc, expected $2"; echo "$out"; fail=1; }
	[ -z "$3" ] || echo "$out" | grep -q 'FATAL: .*'"$3" || {
		echo "FAIL: $1: no FATAL with \"$3\""; echo "$out"; fail=1; }
	echo "$out" | grep -qi 'assert' && { echo "FAIL: $1: assertion"; echo "$out"; fail=1; }
}

run 863-valueset-field-types-OK 0 ''
run 863b-valueset-enum-junk-SE 65 'The name c in the setting of the field &E .*X.681 11.7'
run 863c-valueset-enum-number-SE 65 'not a value of its ENUMERATED type'
run 863d-valueset-enum-except-junk-SE 65 'The name q in the setting of the field &E'
run 863e-valueset-type-field-type-SE 65 'denotes an open type.*X.681 14.2 a'
run 863f-valueset-class-field-range-SE 65 'value 99 of "&N" .* outside the subtype'
run 861-charlist-object-setting-OK 0 ''
run 861b-charlist-integer-field-SE 65 'X.680 41.8'
run 861c-charlist-octet-string-field-SE 65 'X.680 41.8'
run 861d-charlist-number-item-SE 65 'not a CharacterStringList (X.680 41.8)'
run 861e-charlist-tuple-utf8-SE 65 'a Tuple only for IA5String types (X.680 41.8)'

# the cells of the value set fields hold nothing
c="$d/863-valueset-field-types-OK/Msg.c"
[ -f "$c" ] && grep -q '"&E", aioc__undefined' "$c" || {
	echo "FAIL: the value set field E is not an undefined cell"; fail=1; }
[ -f "$c" ] && grep -q '"&S", aioc__undefined' "$c" || {
	echo "FAIL: the value set field S is not an undefined cell"; fail=1; }
[ -f "$c" ] && grep -q '"&N", aioc__undefined' "$c" || {
	echo "FAIL: the value set field N is not an undefined cell"; fail=1; }

[ $fail = 0 ] || exit 1
echo PASS
