#!/bin/sh

# Round AF: the text and the line of the message of each refusal of the
# modules 1241-1257, in every mode (-E -F and generation): exit 65, the one
# message, and nothing written.
# - 1241 - 1243: the numbers of the additions of an ENUMERATED (X.680 20.4,
#   20.5);
# - 1245, 1246: a symbol of two FROM clauses used by itself (13.20), the value
#   of the type of the FROM that names it (13.16);
# - 1250 - 1251c: the setting of a field "&v P" is a value of P (X.681 9.6, 9.11);
# - 1253 - 1257: a DEFAULT of a SEQUENCE or SET names its components as a
#   value does (X.680 25.12, 25.20, 27.9).
# - 2116: a value of a type whose import fails (one message, no crash).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
m="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-1260.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# bad <file> <the message, after "FATAL: ">
bad() {
	file=$1; want=$2
	for mode in "-E -F" "-gen-PER -no-gen-OER -D $tmp/c"; do
		mkdir -p "$tmp/c"
		out=$(cd "$tmp" && "$asn1c" -S "$skel" $mode "$m/$file" 2>&1 >/dev/null)
		rc=$?
		[ $rc = 65 ] || { echo "FAIL: $file ($mode): rc=$rc"; fail=1; }
		got=$(printf '%s\n' "$out" | grep -c '^FATAL')
		[ "$got" = 1 ] || { echo "FAIL: $file ($mode): $got FATAL lines"; echo "$out"; fail=1; }
		# The directory is not compared: MSYS2 gives a native program
		# D:/a for the /d/a of the shell.
		printf '%s\n' "$out" | tr -d '\r' | grep -F -- "FATAL: $want in " |
			grep -q -- "/$file\$" || {
			echo "FAIL: $file ($mode): no '$want'"; echo "$out"; fail=1; }
		[ -z "$(ls -A "$tmp/c")" ] || { echo "FAIL: $file: wrote output"; fail=1; }
	done
}

bad 1241-enum-add-order-SE.asn1 \
	'Enumeration E at line 4: Explicit value "c(2)" is not greater than previous values (max 3)'
bad 1242-enum-add-root-SE.asn1 \
	'Enumeration E at line 4: Explicit value "c(1)" collides with previous values'
bad 1243-enum-neg-add-after-SE.asn1 \
	'Enumeration E at line 4: Explicit value "d(-6)" is not greater than previous values (max 0)'
bad 1245-import-two-from-SE.asn1 \
	'Symbol "Pr" is imported from both M1245b and M1245a; the reference at line 14 must name the module (X.680 13.20)'
bad 1246-import-value-outside-SE.asn1 \
	'The value 12 of "u" at line 14 is outside the subtype of its type; it must be a value of the type including its constraints (X.680 16.2, 16.3, 51.2 - 51.7)'
bad 1250-field-seqtype-unknown-SE.asn1 \
	'The value { zz 9 } of "&v" at line 7 is not a value of its type: "zz" is not a component of the type (X.680 25.20)'
bad 1251-field-seqtype-range-SE.asn1 \
	'The value { a 9 } of "&v" at line 7 is outside the subtype of its type; it must be a value of the type including its constraints (X.680 16.2, 16.3, 51.2 - 51.7)'
bad 1251b-field-choice-wrong-SE.asn1 \
	'The value n: 9 of "&c" at line 5 is outside the subtype of its type; it must be a value of the type including its constraints (X.680 16.2, 16.3, 51.2 - 51.7)'
bad 1251c-field-set-missing-SE.asn1 \
	'The value { b TRUE } of "&v" at line 6 is not a value of its type: the component "a" has no value (X.680 27.9)'
bad 1253-default-seq-order-SE.asn1 \
	'The DEFAULT { y 2, x 1 } of "a" at line 5 is not a value of its type: the component "x" is not in the order of the type (X.680 25.20)'
bad 1254-default-seq-twice-SE.asn1 \
	'The DEFAULT { x 1, x 2 } of "a" at line 4 is not a value of its type: the component "x" has two values (X.680 25.20)'
bad 1255-default-seq-missing-SE.asn1 \
	'The DEFAULT { y 2 } of "a" at line 5 is not a value of its type: the component "x" has no value (X.680 25.20)'
bad 1256-default-set-missing-SE.asn1 \
	'The DEFAULT { y 3 } of "b" at line 5 is not a value of its type: the component "x" has no value (X.680 27.9)'
bad 1257-default-nested-unknown-SE.asn1 \
	'The DEFAULT { i { p 1, q TRUE }, s { { p 1, r TRUE } } } of "a" at line 6 is not a value of its type: "r" is not a component of the type (X.680 25.20) in the component s.item'

bad 2116-import-missing-real-value-SE.asn1 \
	'Cannot find external module "Module2116Missing" mentioned for "T" at line 15. Obtain this module and instruct compiler to process it too.'
# The same without the standard modules, which asn1c finds with -S
"$asn1c" -E -F "$m/2116-import-missing-real-value-SE.asn1" >/dev/null 2>&1
rc=$?
[ $rc = 65 ] || { echo "FAIL: 2116 without -S: rc=$rc"; fail=1; }

exit $fail
