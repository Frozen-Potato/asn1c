#!/bin/sh

# Parameter governor diagnostics print the full governor including its
# constraints (e.g. INTEGER (1..5), IA5String (SIZE (1..3)), Small (1..3)),
# and plain Small when the defined type has no constraint on the governor
# itself (X.683 8.12).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
m="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"
d="$(pwd)/.param-gov-diag.tmp"
fail=0
mkdir -p "$d" || exit 99

check_fatal() {
	label="$1"
	file="$2"
	pat="$3"
	out=$(cd "$d" && "$asn1c" -S "$skel" "$file" 2>&1 >/dev/null)
	rc=$?
	if [ $rc -eq 0 ] || [ $rc -ge 128 ]; then
		echo "FAIL: $label: exit status $rc"
		echo "$out"
		fail=1
	fi
	echo "$out" | grep -qF -- "$pat" || {
		echo "FAIL: $label: missing \"$pat\""
		echo "$out"
		fail=1
	}
}

check_accept() {
	label="$1"
	file="$2"
	out=$(cd "$d" && "$asn1c" -S "$skel" -E -F "$file" 2>&1 >/dev/null) || {
		echo "FAIL: $label: exit status $?"
		echo "$out"
		fail=1
	}
}

check_fatal int_val "$m/465b-param-gov-range-SE.asn1" \
	'is not a value of its governor INTEGER (1..5)'
check_fatal str_val "$m/500e-param-gov-str-SE.asn1" \
	'is not a value of its governor IA5String (SIZE (1..3))'
check_fatal vs_int "$m/501b-valueset-gov-int-SE.asn1" \
	'is not a value of its governor INTEGER (1..5)'
check_fatal vs_str "$m/501f-valueset-gov-str-SE.asn1" \
	'is not a value of its governor IA5String (SIZE (1..3))'
check_fatal vs_def "$m/501j-valueset-gov-def-SE.asn1" \
	'is not a value of its governor Small (X.683'

cat > "$d/def_constr.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
	Small ::= INTEGER (1..10)
	F { Small (1..3):l } ::= INTEGER (l)
	I ::= F { 5 }
END
EOF
check_fatal def_constr "$d/def_constr.asn1" \
	'is not a value of its governor Small (1..3)'

cat > "$d/ext_constr.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
	F { INTEGER (1..5, ...):l } ::= INTEGER (l)
	I ::= F { 6 }
END
EOF
check_fatal ext_constr "$d/ext_constr.asn1" \
	'is not a value of its governor INTEGER (1..5, ...)'

cat > "$d/enum_constr.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
	E ::= ENUMERATED { a(0), b(1), c(2) }
	F { E (a | b):VS } ::= E (VS)
	I ::= F { { c } }
END
EOF
check_fatal enum_constr "$d/enum_constr.asn1" \
	'is not a value of its governor E (a | b)'

check_fatal with_components "$m/508-param-gov-components-SE.asn1" \
	'The actual parameter { { a 7 } } for "VS" of "F" at line 4 is not a value of its governor Q (WITH COMPONENTS { a (1..3) }) (X.683 8.12, 9.6)'

check_fatal with_component "$m/512-param-gov-with-component-SE.asn1" \
	'is not a value of its governor Q (WITH COMPONENT (1..3))'
check_accept with_component_valid "$m/513-param-gov-with-component-OK.asn1"
check_fatal nested_components "$m/514-param-gov-nested-components-SE.asn1" \
	'is not a value of its governor Q (WITH COMPONENTS { a (WITH COMPONENTS { n (1..3) }) PRESENT, b ABSENT, c OPTIONAL })'
check_accept nested_components_valid "$m/515-param-gov-nested-components-OK.asn1"
check_fatal named_bit_size "$m/516-param-gov-named-bit-size-SE.asn1" \
	'is not a value of its governor B (SIZE (1))'
check_accept named_bit_size_valid "$m/517-param-gov-named-bit-size-OK.asn1"

[ $fail = 0 ] || exit 1
echo PASS
