#!/bin/sh

# The [[ ]] groups of a CHOICE (X.680 29.1) and version numbers (X.680 25.16):
# what is refused, and -E output which asn1c reads again with the same meaning.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
top="$(cd "${top_srcdir}" && pwd)"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2040.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# run MESSAGE BODY: "" is accepted, else refused with that message
run() {
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\nEND\n' "$2" \
		>"$tmp/m.asn1"
	"$asn1c" -S "$top/skeletons" -E -F "$tmp/m.asn1" \
		>"$tmp/out" 2>"$tmp/err"
	rc=$?
	if [ -z "$1" ]; then
		[ $rc = 0 ] || { echo "FAIL: refused: $2"; cat "$tmp/err"; fail=1; }
	elif [ $rc = 0 ] || [ $rc -gt 125 ] || ! grep -q "$1" "$tmp/err"; then
		echo "FAIL: exit $rc, not \"$1\": $2"; cat "$tmp/err"; fail=1
	fi
}

O='not among the extension additions'
run "$O" 'C ::= CHOICE { a NULL, [[ b BOOLEAN ]] }'
run "$O" 'C ::= CHOICE { a NULL, ..., b NULL, ..., [[ c BOOLEAN ]] }'
run '"\.\.\." in a \[\[ \]\] group' 'C ::= CHOICE { a NULL, ..., [[ b BOOLEAN, ... ]] }'
run 'syntax error' 'C ::= CHOICE { a NULL, ..., [[ [[ b BOOLEAN ]] ]] }'
run 'Clash detected: "b"' 'C ::= CHOICE { a NULL, ..., [[ b BOOLEAN ]], [[ b NULL ]] }'
run 'Clash detected: "a"' 'C ::= CHOICE { a NULL, ..., [[ a BOOLEAN ]] }'
run 'Clash detected: "b"' 'C ::= CHOICE { a NULL, ..., [[ b BOOLEAN, b NULL ]] }'
run 'less than 2' 'C ::= CHOICE { a NULL, ..., [[ 1: b BOOLEAN ]] }'
run 'not greater' 'C ::= CHOICE { a NULL, ..., [[ 3: b BOOLEAN ]], [[ 3: c NULL ]] }'
run 'not greater' 'C ::= SEQUENCE { a NULL, ..., [[ 3: b BOOLEAN ]], [[ 2: c NULL ]] }'
run 'follows one with' 'C ::= CHOICE { a NULL, ..., [[ 3: b BOOLEAN ]], c NULL }'
run 'follows one with' 'C ::= SEQUENCE { a NULL, ..., [[ 3: b BOOLEAN ]], [[ c NULL ]] }'
run 'follows an extension addition without' 'C ::= CHOICE { a NULL, ..., c NULL, [[ 3: b BOOLEAN ]] }'
run 'outside the extension' 'C ::= SEQUENCE { a NULL, [[ 2: b BOOLEAN ]] }'
run '' 'C ::= SEQUENCE { a NULL, ..., [[ 2: b BOOLEAN ]], ..., d NULL }'
run '' 'C ::= SEQUENCE { a [0] NULL, ..., [[2: b [2] BOOLEAN ]], [[10: c NULL ]] }'
run '' 'C ::= CHOICE { a NULL, ..., [[ 5: b BOOLEAN ]], [[ 4294967298: c NULL ]], [[ 18446744073709551615: d NULL ]] }'
run 'not greater' 'C ::= CHOICE { a NULL, ..., [[ 4294967298: b BOOLEAN ]], [[ 5: c NULL ]] }'
run '' 'C ::= SEQUENCE { a NULL, ..., [[ 5: b BOOLEAN ]], [[ 18446744073709551615: d NULL ]] }'
grep -q '\[\[ 18446744073709551615:' "$tmp/out" \
	|| { echo 'FAIL: -E changes a large version number'; fail=1; }

# -E and -E -F of the module read again, and print the same once more
src="$top/tests/tests-asn1c-compiler/2040-choice-ext-groups-SW.asn1"
for f in -E "-E -F"; do
	"$asn1c" -S "$top/skeletons" $f "$src" >"$tmp/1.asn1" 2>"$tmp/err" \
		|| { echo "FAIL: $f"; cat "$tmp/err"; fail=1; }
	"$asn1c" -S "$top/skeletons" $f "$tmp/1.asn1" >"$tmp/2.asn1" \
		2>"$tmp/err" || { echo "FAIL: $f twice"; cat "$tmp/err"; fail=1; }
	# the temporary file has another name in the comments
	for n in 1 2; do grep -v '^--' "$tmp/$n.asn1" >"$tmp/$n.cmp"; done
	cmp -s "$tmp/1.cmp" "$tmp/2.cmp" \
		|| { echo "FAIL: $f changes"; diff "$tmp/1.cmp" "$tmp/2.cmp"; fail=1; }
	grep -q '\[\[ 3:' "$tmp/1.asn1" \
		|| { echo "FAIL: $f lost the group"; fail=1; }
done

exit $fail
