#!/bin/sh

# A DEFAULT is a value of the member's type with all its constraints (X.680
# 25.12, 51.2 - 51.7). The fixer refuses the plain DEFAULTs and the components
# inside the braces of a constructed DEFAULT (the modules 332-334 ending in
# -SE, also checked here for the message, which names the component):
#  - a REAL, OCTET STRING, BIT STRING or character string value outside the
#    SIZE, the permitted alphabet or the range of its member (29.12, 51.4 -
#    51.7),
#  - an INTEGER in the gap of a union or in an EXCEPT part of its subtype
#    (51.2).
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

bad param-outside 'The DEFAULT 0 of "c" .* outside the subtype' \
	332b-default-param-instance-outside-SE.asn1
bad param-boolean 'The DEFAULT 0 of "c" .* is not a value of its BOOLEAN type' \
	332c-default-param-instance-boolean-SE.asn1
bad param-gap 'The DEFAULT 5 of "c" .* outside the subtype' \
	332d-default-param-instance-gap-SE.asn1
bad param-nested 'The DEFAULT 5 of "c" .* outside the subtype' \
	332e-default-param-instance-nested-SE.asn1
bad param-string 'The DEFAULT abcd of "c" .* outside the subtype .* (the SIZE)' \
	332f-default-param-instance-string-SE.asn1
good valid 332-default-subtype-valid-OK.asn1

bad octets 'outside the subtype of its type (the SIZE)' 333-default-octets-size-SE.asn1
bad bits 'outside the subtype of its type (the SIZE)' 333b-default-bits-size-SE.asn1
bad string-size 'outside the subtype of its type (the SIZE)' 333c-default-string-size-SE.asn1
bad alphabet 'outside the subtype of its type (the permitted alphabet)' \
	333d-default-string-alphabet-SE.asn1
bad alphabet-except 'outside the subtype of its type (the permitted alphabet)' \
	333e-default-string-alphabet-except-SE.asn1
bad braces-real 'The DEFAULT { r 4.0 } of "a" at line 5 is outside the subtype of its type (component r)' \
	333f-default-braces-real-SE.asn1
bad braces-octets 'The DEFAULT { o .01.H } of "a" at line 5 is outside the subtype of its type (component o)' \
	333g-default-braces-octets-SE.asn1
bad braces-bits 'The DEFAULT { b .1011.B } of "a" at line 5 is outside the subtype of its type (component b)' \
	333h-default-braces-bits-SE.asn1
bad braces-string-size 'The DEFAULT { s "abc" } of "a" at line 5 is outside the subtype of its type (component s)' \
	333i-default-braces-string-size-SE.asn1
bad braces-alphabet 'The DEFAULT { s "ad" } of "a" at line 5 is outside the subtype of its type (component s)' \
	333j-default-braces-string-alphabet-SE.asn1
bad braces-seqof-real 'The DEFAULT { 1.0, 2.5 } of "a" at line 5 is outside the subtype of its type (component item)' \
	333k-default-braces-seqof-real-SE.asn1

bad union-gap 'The DEFAULT 5 of "a" .* outside the subtype' 334-default-int-union-gap-SE.asn1
bad except 'The DEFAULT 2 of "a" .* outside the subtype' 334b-default-int-except-SE.asn1
bad intersection 'The DEFAULT 5 of "a" .* outside the subtype' \
	334c-default-int-intersection-SE.asn1
bad named-gap 'outside the subtype' 334d-default-int-named-gap-SE.asn1
bad type-gap 'The DEFAULT 5 of "a" .* outside the subtype' 334e-default-int-type-except-SE.asn1
bad braces-gap 'The DEFAULT { x 5 } of "a" at line 5 is outside the subtype of its type (component x)' \
	334f-default-int-braces-gap-SE.asn1
bad braces-except 'The DEFAULT { x 2 } of "a" at line 5 is outside the subtype of its type (component x)' \
	334g-default-int-braces-except-SE.asn1

bad enum-braces 'The DEFAULT .* of "e" .* is not a value of its ENUMERATED type' \
	334h-default-enum-braces-SE.asn1
bad int-choice-id 'The DEFAULT .* of "f" .* is not a value of its INTEGER type' \
	334i-default-int-choice-id-SE.asn1
bad int-braces 'The DEFAULT .* of "f" .* is not a value of its INTEGER type' \
	334j-default-int-braces-SE.asn1
bad boolean-braces 'The DEFAULT .* of "b" .* is not a value of its BOOLEAN type' \
	334k-default-boolean-braces-SE.asn1
bad boolean-integer 'The DEFAULT 1 of "b" .* is not a value of its BOOLEAN type' \
	334l-default-boolean-integer-SE.asn1
bad int-true 'The DEFAULT .* of "f" .* is not a value of its INTEGER type' \
	334m-default-int-true-SE.asn1
bad enum-true 'The DEFAULT .* of "e" .* is not a value of its ENUMERATED type' \
	334n-default-enum-true-SE.asn1
bad enum-ref-choice-id 'The DEFAULT .* of "e" .* is not a value of its ENUMERATED type' \
	334o-default-enum-choice-id-SE.asn1
bad enum-number 'The DEFAULT 5 of "e" .* is not a value of its ENUMERATED type' \
	334p-default-enum-number-SE.asn1
good enum-valid 334q-default-enum-valid-OK.asn1

bad ext-octets 'outside the subtype of its type (the SIZE)' 333l-default-octets-size-ext-SE.asn1
bad ext-alphabet 'outside the subtype of its type (the permitted alphabet)' \
	333m-default-string-alphabet-ext-SE.asn1
bad ext-string-size 'outside the subtype of its type (the SIZE)' 333n-default-string-size-ext-SE.asn1
bad ext-bits 'outside the subtype of its type (the SIZE)' 333o-default-bits-size-ext-SE.asn1
bad ext-braces-real 'The DEFAULT { r 5.0 } of "a" at line 5 is outside the subtype of its type (component r)' \
	333p-default-braces-real-ext-SE.asn1
bad ext-braces-string 'The DEFAULT { s "d" } of "a" at line 5 is outside the subtype of its type (component s)' \
	333q-default-braces-string-ext-SE.asn1
bad ext-int 'The DEFAULT 5 of "a" .* outside the subtype' 334r-default-int-ext-SE.asn1
bad ext-int-value 'The DEFAULT 5 of "a" .* outside the subtype' 334s-default-int-ext-addition-value-SE.asn1
bad ext-int-range 'The DEFAULT 5 of "a" .* outside the subtype' 334t-default-int-ext-addition-range-SE.asn1
bad ext-serial 'The DEFAULT 7 of "a" .* outside the subtype' 334u-default-int-serial-drops-additions-SE.asn1
bad ext-except 'The DEFAULT 3 of "a" .* outside the subtype' 334v-default-int-except-ext-SE.asn1
bad ext-braces-int 'The DEFAULT { x 5 } of "a" at line 5 is outside the subtype of its type (component x)' \
	334w-default-int-braces-ext-SE.asn1
bad ext-real 'The DEFAULT 5 of "a" .* outside the subtype' 334x-default-real-ext-SE.asn1
good ext-valid 334y-default-ext-valid-OK.asn1

exit $fail
