#!/bin/sh

# A DEFAULT of a SEQUENCE / SET member that names a component twice, out of
# the order of the type, or leaves out one that has no DEFAULT, is refused by
# the fixer in every mode (X.680 25.12, 25.20), as the same value of a value
# assignment is (exit 65, one message, nothing is written).
# A DEFAULT that the generator cannot convert but that X.680 allows (a
# recursive or mutual default, which leaves out only the components that have
# a DEFAULT, ...) is not an error: asn1c exits 0, prints a WARNING for each
# such member and nothing else on stderr besides the names of the files it
# writes, and the member keeps "0, 0, /* No default value */" like before.
# The accepted forms are in 175-default-constructed-OK.asn1. A value that
# X.680 does not allow (an unknown member or alternative, a value of another
# type, one outside the subtype) is refused: see check-default-wrong.sh.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-default-constructed.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# fallback <label> <file with the member> <module body>
fallback() {
	label=$1; file=$2; body=$3
	mkdir "$tmp/$label" "$tmp/$label/c"
	cat >"$tmp/$label/m.asn" <<EOT
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
$body
END
EOT
	(cd "$tmp/$label" && "$asn1c" -S "$skel" -gen-PER -no-gen-OER -D c m.asn \
		>out 2>err)
	rc=$?
	[ $rc = 0 ] || { echo "FAIL: $label: rc=$rc"; cat "$tmp/$label/err"; fail=1; }
	# asn1c reports the files it writes on stderr; anything else is new
	warn='^WARNING: The DEFAULT of member [a-z]+ at line [0-9]+ of module M is not generated '
	grep -q -E "$warn" "$tmp/$label/err" || {
		echo "FAIL: $label: no WARNING"; cat "$tmp/$label/err"; fail=1; }
	extra=$(grep -v -E "^(Compiled|Copied|Generated) |$warn" "$tmp/$label/err")
	[ -z "$extra" ] || {
		echo "FAIL: $label: unexpected stderr"; echo "$extra"; fail=1; }
	grep -q "0, 0, /\* No default value \*/" "$tmp/$label/c/$file" || {
		echo "FAIL: $label: no 'No default value' member in $file"; fail=1; }
	if grep -q "asn_DFL_" "$tmp/$label/c/$file"; then
		echo "FAIL: $label: default callbacks were generated"; fail=1
	fi
}

# refused <label> <message> <module body>
refused() {
	label=$1; want=$2; body=$3
	mkdir "$tmp/$label" "$tmp/$label/c"
	cat >"$tmp/$label/m.asn" <<EOT
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
$body
END
EOT
	for mode in "-E -F" "-gen-PER -no-gen-OER -D c"; do
		(cd "$tmp/$label" && "$asn1c" -S "$skel" $mode m.asn >out 2>err)
		rc=$?
		[ $rc = 65 ] || { echo "FAIL: $label ($mode): rc=$rc, want 65"; fail=1; }
		grep -qF -- "$want" "$tmp/$label/err" || {
			echo "FAIL: $label ($mode): no '$want'"; cat "$tmp/$label/err"; fail=1; }
	done
	[ -z "$(ls -A "$tmp/$label/c")" ] || {
		echo "FAIL: $label: wrote output"; fail=1; }
}

PT='Pt ::= SEQUENCE { x INTEGER (0..255), y INTEGER (0..255) DEFAULT 7 }'

refused missing 'The DEFAULT { y 2 } of "a" at line 3 is not a value of its type: the component "x" has no value (X.680 25.20)' "$PT
T ::= SEQUENCE { a Pt DEFAULT { y 2 }, z BOOLEAN }"
refused order 'The DEFAULT { y 2, x 1 } of "a" at line 3 is not a value of its type: the component "x" is not in the order of the type (X.680 25.20)' "$PT
T ::= SEQUENCE { a Pt DEFAULT { y 2, x 1 }, z BOOLEAN }"
refused twice 'The DEFAULT { x 1, x 2 } of "a" at line 3 is not a value of its type: the component "x" has two values (X.680 25.20)' "$PT
T ::= SEQUENCE { a Pt DEFAULT { x 1, x 2 }, z BOOLEAN }"
fallback recursive R.c "R ::= SEQUENCE { v INTEGER, r R DEFAULT { v 1 } }"
fallback mutual A.c "A ::= SEQUENCE { v INTEGER, b B DEFAULT { v 1 } }
B ::= SEQUENCE { v INTEGER, a A DEFAULT { v 2 } }"

exit $fail
