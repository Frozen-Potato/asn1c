#!/bin/sh

# Value notations that a type does not have, and a table that a C double
# cannot hold, stop generation with a message (nothing is written, -P prints):
#  - a REAL literal is the value of no other type, also as a setting of an
#    object (X.680 19.9, 21.6; the fixer refuses it in a value assignment and
#    a DEFAULT, see 309-real-literal-integer-SE.asn1 and its siblings);
#  - an object set with the base 10 value and the base 2 value of one number
#    as identifiers is accepted with -fwide-types and refused without it
#    (X.680 21.3 NOTE, X.681 9.7; see 313-real-id-bases-OK.asn1).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
fail=0

m="${top_srcdir}/tests/tests-asn1c-compiler"

# bad <label> <flags> <message-regex> <module file>
bad() {
	label=$1; flags=$2; msg=$3; file=$4
	out=$("$asn1c" -S "$skel" $flags -P "$m/$file" 2>&1 >/dev/null)
	rc=$?
	[ $rc != 0 ] || { echo "FAIL: $label accepted"; fail=1; }
	echo "$out" | grep -q -- "$msg" || {
		echo "FAIL: $label: message lacks $msg"; echo "$out"; fail=1; }
}

# good <label> <flags> <module file>
good() {
	label=$1; flags=$2; file=$3
	out=$("$asn1c" -S "$skel" $flags -P "$m/$file" 2>&1 >/dev/null)
	rc=$?
	[ $rc = 0 ] || { echo "FAIL: $label refused"; echo "$out"; fail=1; }
}

bad int-object-id '' 'is a REAL value, not a value of the type INTEGER' \
	309h-real-literal-object-integer-OK.asn1
bad int-object-minus-zero '' 'is a REAL value, not a value of the type INTEGER' \
	309i-real-literal-object-minus-zero-OK.asn1
bad bool-object-id '' 'is a REAL value, not a value of the type BOOLEAN' \
	309j-real-literal-object-boolean-OK.asn1

bad real-id-bases '' 'use -fwide-types' 313-real-id-bases-OK.asn1
good real-id-bases-wide '-fwide-types' 313-real-id-bases-OK.asn1
bad real-id-digits '' 'use -fwide-types' 356-real-id-digits-OK.asn1
good real-id-digits-wide '-fwide-types' 356-real-id-digits-OK.asn1
# other numbers are no clash
good real-id-other '' 313b-real-id-other-OK.asn1
good real-id-other-wide '-fwide-types' 313b-real-id-other-OK.asn1

# { mantissa M, base B, exponent E } beyond a double, or with more bits than
# a double holds: refused as a C double, the exact value with -fwide-types
# (check-393)
bad binary-beyond-double '' 'beyond the range of a double' \
	393-real-default-binary-exact-OK.asn1
good binary-beyond-double-wide '-fwide-types' 393-real-default-binary-exact-OK.asn1
bad binary-beyond-double-b '' 'beyond the range of a double' \
	393b-real-default-binary-beyond-double-OK.asn1
good binary-beyond-double-b-wide '-fwide-types' 393b-real-default-binary-beyond-double-OK.asn1
bad decimal-beyond-double '' 'beyond the range of a double' \
	393f-real-default-decimal-beyond-double-OK.asn1
good decimal-beyond-double-wide '-fwide-types' 393f-real-default-decimal-beyond-double-OK.asn1
bad binary-inexact '' 'beyond the range of a double' \
	393e-real-default-binary-subtype-exact-OK.asn1
good binary-exact-subtype-wide '-fwide-types' 393e-real-default-binary-subtype-exact-OK.asn1

# a number beyond the range of a double (X.680 12.9): a C double holds no
# DEFAULT or identifier of it, -fwide-types does (see check-369)
bad beyond-double-default '' 'beyond the range of a double' \
	369-real-beyond-double-OK.asn1
good beyond-double-default-wide '-fwide-types' 369-real-beyond-double-OK.asn1
good beyond-double-ranges '' 369b-real-beyond-double-doubles-OK.asn1
good beyond-double-ranges-wide '-fwide-types' 369b-real-beyond-double-doubles-OK.asn1
# the ids 2 and 2.0000000000000000001 are one double
bad real-id-integer-real '' 'use -fwide-types' 373b-real-id-integer-real-other-OK.asn1
good real-id-integer-real-wide '-fwide-types' 373b-real-id-integer-real-other-OK.asn1

# a composite identifier with a REAL member: the base 10 and the base 2 value
# of one number are two values (the fixer accepts). With -fwide-types the table
# holds the base (a REAL_t); a REAL held as a double has no base, so a base 2
# member is refused without it, also in a set of one object (see check-394)
bad composite-real-id-bases '' 'use -fwide-types' \
	342c-real-composite-id-bases-OK.asn1
good composite-real-id-bases-wide '-fwide-types' \
	342c-real-composite-id-bases-OK.asn1
bad composite-real-id-base2 '-fcompound-names' 'use -fwide-types' \
	394-real-composite-id-base2-OK.asn1
good composite-real-id-base2-wide '-fcompound-names -fwide-types' \
	394-real-composite-id-base2-OK.asn1
bad composite-real-id-base2-more '-fcompound-names' 'use -fwide-types' \
	395-real-composite-id-base2-more-OK.asn1
good composite-real-id-base2-more-wide '-fcompound-names -fwide-types' \
	395-real-composite-id-base2-more-OK.asn1
bad composite-real-id-base2-single '' 'use -fwide-types' \
	396-real-composite-id-base2-single-OK.asn1
good composite-real-id-base2-single-wide '-fwide-types' \
	396-real-composite-id-base2-single-OK.asn1
# a base 2 value beyond a double is held by the table of a composite id with
# -fwide-types (its content octets, the subtype by its exact digits, check-406)
# and refused without it, as a C double has no base
bad composite-real-id-base2-beyond '' 'use -fwide-types' \
	398-real-composite-id-base2-beyond-double-OK.asn1
good composite-real-id-base2-beyond-wide '-fwide-types' \
	398-real-composite-id-base2-beyond-double-OK.asn1
bad composite-real-id-base2-beyond-2 '' 'use -fwide-types' \
	406-real-composite-id-base2-beyond-wide-OK.asn1
good composite-real-id-base2-beyond-2-wide '-fwide-types' \
	406-real-composite-id-base2-beyond-wide-OK.asn1
bad composite-real-id-base2-beyond-subtype-wide '-fwide-types' \
	'outside the subtype' 406b-real-composite-id-base2-beyond-subtype-OK.asn1
good composite-real-id-other '' 342d-real-composite-id-other-OK.asn1
good composite-real-id-other-wide '-fwide-types' \
	342d-real-composite-id-other-OK.asn1

# realnumbers of any number of digits (X.680 12.9, check-404, check-405): ids
# that differ beyond 17 exponent digits or 47 mantissa digits are different
# values, written differently one value is one identifier twice
bad real-id-huge '' 'use -fwide-types' 404-real-id-huge-text-OK.asn1
good real-id-huge-wide '-fwide-types' 404-real-id-huge-text-OK.asn1
bad real-id-huge-same-exp '-fwide-types' 'unambiguous' \
	404b-real-id-huge-exponent-same-SE.asn1
bad real-id-huge-same-mant '-fwide-types' 'unambiguous' \
	404c-real-id-huge-mantissa-same-SE.asn1
bad real-braces-long '' 'out of the range of a double' \
	405-real-braces-long-text-OK.asn1
good real-braces-long-wide '-fwide-types' 405-real-braces-long-text-OK.asn1
bad real-braces-long-same '-fwide-types' 'unambiguous' \
	405b-real-braces-long-text-same-SE.asn1

# a { mantissa M, base 10, exponent E } DEFAULT with an exponent of any length
# is the exact value with -fwide-types (check-414) and refused as a C double
# (it is beyond one, X.680 12.9); never dropped. A base 2 exponent of any
# length is judged by the fixer (439, 440, X.680 21.5); the generated code holds
# an exponent of up to 2^61 (check-422) and refuses a larger one with a message
bad default-huge-exponent '' 'beyond the range of a double' \
	414-real-default-huge-exponent-OK.asn1
good default-huge-exponent-wide '-fwide-types' \
	414-real-default-huge-exponent-OK.asn1
bad default-binary-huge-exponent '' 'beyond the range of a double' \
	416-real-default-binary-huge-exponent-OK.asn1
good default-binary-huge-exponent-wide '-fwide-types' \
	416-real-default-binary-huge-exponent-OK.asn1
bad default-binary-huge-digits '' 'beyond 2^61' \
	416b-real-default-binary-huge-digits-OK.asn1
bad default-binary-huge-digits-wide '-fwide-types' \
	'beyond 2^61' 416b-real-default-binary-huge-digits-OK.asn1
bad default-base2-long-exponent-wide '-fwide-types' 'beyond 2^61' \
	439-real-default-base2-long-exponent-OK.asn1
bad bound-base2-long-exponent '' 'beyond 2^61' \
	442-real-bound-base2-long-exponent-OK.asn1
bad bound-base2-long-exponent-wide '-fwide-types' 'beyond 2^61' \
	442-real-bound-base2-long-exponent-OK.asn1

# two ids that differ beyond 17 exponent digits: the message names each of them
# (it printed the second one twice)
bad real-id-huge-two-texts '' \
	'identifier &id is 1E1000000000000000000 and 1E1000000000000000001:' \
	404-real-id-huge-text-OK.asn1

# a base 2 value with any exponent (X.680 21.5): the DEFAULT is judged against
# the subtype exactly (the fixer, 419 and 419b to 419e), a composite id with
# it is generated with -fwide-types (check-420) and the exact DEFAULT is held
# with it (check-422); a C double holds none of them
bad default-base2-huge '' 'beyond the range of a double' \
	419-real-default-base2-huge-exponent-OK.asn1
good default-base2-huge-wide '-fwide-types' \
	419-real-default-base2-huge-exponent-OK.asn1
bad composite-real-id-base2-huge '' 'use -fwide-types' \
	420-real-composite-id-base2-huge-exponent-OK.asn1
good composite-real-id-base2-huge-wide '-fwide-types' \
	420-real-composite-id-base2-huge-exponent-OK.asn1
bad composite-real-id-base2-huge-subtype-wide '-fwide-types' \
	'outside the subtype' 420b-real-composite-id-base2-huge-exponent-subtype-OK.asn1
bad default-base2-huge-wide-off '' 'beyond the range of a double' \
	422-real-default-base2-huge-exponent-wide-OK.asn1
good default-base2-huge-exact-wide '-fwide-types' \
	422-real-default-base2-huge-exponent-wide-OK.asn1

# the DEFAULT of a constructed type with an inner REAL beyond a double is
# exact with -fwide-types (check-421) and refused with a message without it;
# a base 2 inner REAL beyond a double is exact with -fwide-types (its XER text
# carries the base, check-437) and refused with a message without it
bad default-constructed-beyond '' 'out of the range of a double' \
	421-real-default-constructed-beyond-OK.asn1
good default-constructed-beyond-wide '-fwide-types' \
	421-real-default-constructed-beyond-OK.asn1
bad default-constructed-beyond-list '' 'out of the range of a double' \
	421b-real-default-constructed-beyond-list-OK.asn1
good default-constructed-beyond-list-wide '-fwide-types' \
	421b-real-default-constructed-beyond-list-OK.asn1
bad default-constructed-base2 '' 'holds no base' \
	421c-real-default-constructed-base2-beyond-OK.asn1
good default-constructed-base2-wide '-fwide-types' \
	421c-real-default-constructed-base2-beyond-OK.asn1

# a base 2 bound beyond a double: exact in a REAL_t, refused for a double
bad bound-base2-beyond '' 'beyond the range of a double' \
	436c-real-base2-bound-beyond-OK.asn1
good bound-base2-beyond-wide '-fwide-types' 436c-real-base2-bound-beyond-OK.asn1

exit $fail
