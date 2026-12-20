#!/bin/sh

# A DEFAULT that X.680 does not allow stops generation with a message that
# names the member (nothing is written, -P prints):
#  - a REAL literal for an INTEGER inside the braces of a DEFAULT (19.9, 21.6),
#  - an unknown member or alternative, a value of another type, a value
#    outside the subtype, a braced list for a CHOICE (25.12, 25.20, 29.11,
#    29.12); a component outside its subtype (324e, 324h) and an unknown
#    member of a SEQUENCE or SET (324g) are refused by the fixer, with a
#    message that names the component,
#  - a DEFAULT outside the subtype of a plain member (25.12) and the ends of an
#    INTEGER range that are REAL numbers (51.4.2); both are refused by the
#    fixer already, see 325-default-outside-subtype-SE.asn1 and its siblings.
# The neighbours that are valid are accepted.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
fail=0

m="${top_srcdir}/tests/tests-asn1c-compiler"

# bad <label> <message-regex> <module file>
bad() {
	label=$1; msg=$2; file=$3
	out=$("$asn1c" -S "$skel" -P "$m/$file" 2>&1 >/dev/null)
	rc=$?
	[ $rc != 0 ] || { echo "FAIL: $label accepted"; fail=1; }
	echo "$out" | grep -q -- "$msg" || {
		echo "FAIL: $label: message lacks $msg"; echo "$out"; fail=1; }
}

# good <label> <module file>
good() {
	label=$1; file=$2
	out=$("$asn1c" -S "$skel" -P "$m/$file" 2>&1 >/dev/null)
	rc=$?
	[ $rc = 0 ] || { echo "FAIL: $label refused"; echo "$out"; fail=1; }
}

bad seq-real 'DEFAULT of member b: b.c: `1.5` is a REAL value, not a value of the type INTEGER' \
	324-default-seq-real-for-integer-OK.asn1
bad seqof-real 'DEFAULT of member s: s.*`1.5` is a REAL value, not a value of the type INTEGER' \
	324b-default-seqof-real-for-integer-OK.asn1
bad choice-alt 'DEFAULT of member c: c: `q` is not an alternative' \
	324c-default-choice-unknown-alt-OK.asn1
bad choice-type 'The DEFAULT n: TRUE of "c" at line 6 is outside the subtype of its type (component n)' 324d-default-choice-wrong-type-SE.asn1
bad choice-range 'The DEFAULT n: 30 of "c" at line 6 is outside the subtype of its type (component n)' \
	324e-default-choice-out-of-range-SE.asn1
bad choice-braces 'DEFAULT of member c: c: a CHOICE value must be written identifier : value' \
	324f-default-choice-braces-OK.asn1
bad seq-unknown 'The DEFAULT { q 1 } of "a" at line 6 is not a value of its type: "q" is not a component of the type (X.680 25.20)' \
	324g-default-seq-unknown-member-SE.asn1
bad seq-range 'The DEFAULT { x 300 } of "a" at line 6 is outside the subtype of its type (component x)' \
	324h-default-seq-member-out-of-range-SE.asn1
bad seq-type 'The DEFAULT { x TRUE } of "a" at line 6 is outside the subtype of its type (component x)' 324i-default-seq-member-wrong-type-SE.asn1
good valid 324j-default-constructed-valid-OK.asn1

bad outside 'The DEFAULT 7 of "a" .* outside the subtype' 325-default-outside-subtype-SE.asn1
bad outside-real 'The DEFAULT 3 of "r" .* outside the subtype' 325b-default-outside-real-subtype-SE.asn1
bad outside-named 'The DEFAULT 0 of "s" .* outside the subtype' 325c-default-outside-named-subtype-SE.asn1
bad outside-union 'The DEFAULT 2 of "r" .* outside the subtype' 325d-default-outside-real-union-SE.asn1
good inside 325e-default-inside-subtype-OK.asn1
bad int-real-bound 'The REAL value 1.5 is invalid in a ValueRange constraint' \
	325f-integer-real-bound-SE.asn1

exit $fail
