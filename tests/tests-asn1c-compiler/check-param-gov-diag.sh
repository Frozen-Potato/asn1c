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
check_fatal octet_size "$m/521-param-gov-octet-size-SE.asn1" \
	'is not a value of its governor OCTET STRING (SIZE (1))'
check_accept octet_size_valid "$m/522-param-gov-octet-size-OK.asn1"
check_fatal bit_val_and "$m/523-param-gov-bit-val-SE.asn1" \
	"is not a value of its governor B (SIZE (1) ^ '01'B)"
check_accept bit_val_or_valid "$m/524-param-gov-bit-val-OK.asn1"
check_fatal octet_val_or "$m/525-param-gov-octet-val-SE.asn1" \
	"is not a value of its governor OCTET STRING ('AB'H | 'CD'H)"

cat > "$d/bit_val_eq_bad.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
	B ::= BIT STRING { a(0), b(1) }
	F { B ('01'B):VS } ::= B (VS)
	I ::= F { { { a } } }
END
EOF
check_fatal bit_val_eq_bad "$d/bit_val_eq_bad.asn1" \
	"is not a value of its governor B ('01'B)"

cat > "$d/bit_val_eq_ok.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
	B ::= BIT STRING { a(0), b(1) }
	F { B ('01'B):VS } ::= B (VS)
	I ::= F { { { b } } }
END
EOF
check_accept bit_val_eq_ok "$d/bit_val_eq_ok.asn1"

cat > "$d/bit_plain_or_bad.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
	F { BIT STRING ('01'B | '10'B):VS } ::= BIT STRING (VS)
	I ::= F { { '11'B } }
END
EOF
check_fatal bit_plain_or_bad "$d/bit_plain_or_bad.asn1" \
	"is not a value of its governor BIT STRING ('01'B | '10'B)"

cat > "$d/octet_odd_hex_bad.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
	F { OCTET STRING (SIZE (1)):VS } ::= OCTET STRING (VS)
	I ::= F { { 'ABC'H } }
END
EOF
check_fatal octet_odd_hex_bad "$d/octet_odd_hex_bad.asn1" \
	'is not a value of its governor OCTET STRING (SIZE (1))'

cat > "$d/bit_aex_bad.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
	B ::= BIT STRING { a(0), b(1) }
	F { B (ALL EXCEPT '01'B):VS } ::= B (VS)
	I ::= F { { { b } } }
END
EOF
check_fatal bit_aex_bad "$d/bit_aex_bad.asn1" \
	"is not a value of its governor B (ALL EXCEPT '01'B)"

cat > "$d/bit_aex_ok.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
	B ::= BIT STRING { a(0), b(1) }
	F { B (ALL EXCEPT '01'B):VS } ::= B (VS)
	I ::= F { { { a } } }
END
EOF
check_accept bit_aex_ok "$d/bit_aex_ok.asn1"

cat > "$d/bit_named_aex_size_ok.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
	B ::= BIT STRING { a(0), b(1), c(2), big(70000) }
	F { B (ALL EXCEPT SIZE (1)):VS } ::= B (VS)
	I ::= F { { { a } } }
END
EOF
check_accept bit_named_aex_size_ok "$d/bit_named_aex_size_ok.asn1"

cat > "$d/bit_named_exc_size_ok1.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
	B ::= BIT STRING { a(0), b(1), c(2), big(70000) }
	F { B (SIZE (1..3) EXCEPT SIZE (1)):VS } ::= B (VS)
	I ::= F { { { a } } }
END
EOF
check_accept bit_named_exc_size_ok1 "$d/bit_named_exc_size_ok1.asn1"

cat > "$d/bit_named_exc_size_bad.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
	B ::= BIT STRING { a(0), b(1), c(2), big(70000) }
	F { B (SIZE (1..3) EXCEPT SIZE (3)):VS } ::= B (VS)
	I ::= F { { { c } } }
END
EOF
check_fatal bit_named_exc_size_bad "$d/bit_named_exc_size_bad.asn1" \
	'is not a value of its governor B (SIZE (1..3) EXCEPT SIZE (3))'

cat > "$d/bit_named_exc_size_ok2.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
	B ::= BIT STRING { a(0), b(1), c(2), big(70000) }
	F { B (SIZE (1..3) EXCEPT SIZE (3)):VS } ::= B (VS)
	I ::= F { { { a } } }
END
EOF
check_accept bit_named_exc_size_ok2 "$d/bit_named_exc_size_ok2.asn1"

cat > "$d/bit_named_aex_range_ok.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
	B ::= BIT STRING { a(0), b(1), c(2), big(70000) }
	F { B (ALL EXCEPT SIZE (1..5)):VS } ::= B (VS)
	I ::= F { { { a } } }
END
EOF
check_accept bit_named_aex_range_ok "$d/bit_named_aex_range_ok.asn1"

cat > "$d/bit_named_big_bad.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
	B ::= BIT STRING { a(0), b(1), c(2), big(70000) }
	F { B (SIZE (1)):VS } ::= B (VS)
	I ::= F { { { big } } }
END
EOF
check_fatal bit_named_big_bad "$d/bit_named_big_bad.asn1" \
	'is not a value of its governor B (SIZE (1))'

cat > "$d/bit_named_lit_s1_ok.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
	B ::= BIT STRING { a(0), b(1), c(2), big(70000) }
	F { B (SIZE (1)):VS } ::= B (VS)
	I ::= F { { '10'B } }
END
EOF
check_accept bit_named_lit_s1_ok "$d/bit_named_lit_s1_ok.asn1"

cat > "$d/bit_named_lit_s4_ok.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
	B ::= BIT STRING { a(0), b(1), c(2), big(70000) }
	F { B (SIZE (4)):VS } ::= B (VS)
	I ::= F { { '01'B } }
END
EOF
check_accept bit_named_lit_s4_ok "$d/bit_named_lit_s4_ok.asn1"

cat > "$d/bit_named_lit_s2_bad.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
	B ::= BIT STRING { a(0), b(1), c(2), big(70000) }
	F { B (SIZE (2)):VS } ::= B (VS)
	I ::= F { { '011'B } }
END
EOF
check_fatal bit_named_lit_s2_bad "$d/bit_named_lit_s2_bad.asn1" \
	'is not a value of its governor B (SIZE (2))'

cat > "$d/bit_plain_eq_bad.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
	F { BIT STRING ('01'B):VS } ::= BIT STRING (VS)
	I ::= F { { '010'B } }
END
EOF
check_fatal bit_plain_eq_bad "$d/bit_plain_eq_bad.asn1" \
	"is not a value of its governor BIT STRING ('01'B)"

cat > "$d/bit_plain_aex_ok.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
	F { BIT STRING (ALL EXCEPT SIZE (2)):VS } ::= BIT STRING (VS)
	I ::= F { { '010'B } }
END
EOF
check_accept bit_plain_aex_ok "$d/bit_plain_aex_ok.asn1"

cat > "$d/bit_plain_aex_bad.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
	F { BIT STRING (ALL EXCEPT SIZE (2)):VS } ::= BIT STRING (VS)
	I ::= F { { '01'B } }
END
EOF
check_fatal bit_plain_aex_bad "$d/bit_plain_aex_bad.asn1" \
	'is not a value of its governor BIT STRING (ALL EXCEPT SIZE (2))'

[ $fail = 0 ] || exit 1
echo PASS
