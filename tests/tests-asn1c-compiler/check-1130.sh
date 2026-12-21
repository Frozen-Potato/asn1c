#!/bin/sh

# Rows 481, 484, 488-493 (object sets, classes and parameters):
# - the name of an information object class has no lower-case letters
#   (X.681 7.1), also when the class is unused, an alias, an instance of a
#   parameterized class or written in place; a type assignment of such a name
#   that is not a class stays accepted;
# - an undefined governor of a parameter is one message with its name
#   (X.683 8.3);
# - an information object set in a subtype constraint of a type or in the body
#   of a parameterized value set is one message, also below EXCEPT, ALL EXCEPT
#   and in parentheses (X.680 51.2, 51.3); an object set in a table constraint
#   and a value set in a subtype constraint stay accepted;
# - an object set starts with the extension marker (X.681 12.3), a value set
#   does not (X.680 50.1); the additional elements are in the C table;
# - an external reference to a parameterized object set (X.683 9.2) gives
#   the C that the imported one gives;
# - an ENUMERATED written in place as an actual parameter of a class;
# - NOT-A-NUMBER twice is one instance of a parameterized type.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
src="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-1130.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

hdr='M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
CL ::= CLASS { &id INTEGER (1..20) UNIQUE, &Type } WITH SYNTAX { ID &id TYPE &Type }
PA { INTEGER : x, INTEGER : y } CL ::= { { ID x TYPE BOOLEAN } | { ID y TYPE INTEGER } }
OA CL ::= { { ID 3 TYPE BOOLEAN } | { ID 4 TYPE INTEGER } }
VV INTEGER ::= { 1 | 2 | 3 }
PV { INTEGER : x } INTEGER ::= { 1 | x }
CE ::= CLASS { &id INTEGER UNIQUE }
Ty ::= INTEGER'

n=0
# $1 the only FATAL text ("-" for an accepted module), $2 the assignments
run() {
	want=$1; def=$2
	n=$((n + 1))
	mkdir "$tmp/$n" || exit 99
	printf '%s\n%s\nEND\n' "$hdr" "$def" > "$tmp/$n.asn1"
	out=$(cd "$tmp/$n" && "$asn1c" -S "$skel" -E -F "$tmp/$n.asn1" 2>&1 >/dev/null)
	rc=$?
	if [ "$want" = - ]; then
		[ $rc = 0 ] || { echo "FAIL: $def: refused"; echo "$out"; fail=1; }
	else
		[ $rc != 0 ] || { echo "FAIL: $def: accepted"; fail=1; }
		[ "$(printf '%s\n' "$out" | grep -c 'FATAL:')" = 1 ] \
			|| { echo "FAIL: $def: not one message"; echo "$out"; fail=1; }
		printf '%s\n' "$out" | grep -F -q -- "$want" \
			|| { echo "FAIL: $def: no '$want'"; echo "$out"; fail=1; }
	fi
}

# row 484: the header has 8 lines, the definitions start at line 9
cn='is the name of an information object class, which has no lower-case letters (X.681 7.1)'
# an alias is at the line of its name (row 508; it was the line of the token after it)
run "\"Cp\" at line" 'Cp ::= CE'
run "\"Cp\" at line 9 $cn" 'Cp ::= CLASS { &id INTEGER UNIQUE }'
run "\"Pc\" at line 9 $cn" 'Pc { T } ::= CLASS { &v T UNIQUE }'
run "\"Pq\" at line" 'PC { T } ::= CLASS { &v T UNIQUE }
Pq { T } ::= PC { T }'
run "\"Cx\" at line" 'PC { T } ::= CLASS { &v T UNIQUE }
Cx ::= PC { INTEGER }'
run "\"Cy2\" at line" 'CY ::= CE
Cy2 ::= CY'
run - 'Cp ::= INTEGER'
run - 'Cp ::= SEQUENCE { a Ty }
Cq ::= Cp'
run - 'CY ::= CE
CZ ::= CY'
run - 'PC { T } ::= CLASS { &v T UNIQUE }
Pm { CL : A } CL ::= { A | OA }'

# row 493: the governor is not defined; one message, the line of the template
gu='is not defined: it shall be a type or a class (X.683 8.3)'
run "The governor \"Type\" of the parameter \"T\" of \"W\" at line 9 $gu" 'W { Type : T } ::= SEQUENCE { f T }
U ::= W { Ty }'
run "The governor \"Type\" of the parameter \"T\" of \"W\" at line 9 $gu" 'W { Type : T } ::= SEQUENCE { f T }
U ::= W { INTEGER }
U2 ::= W { Ty }'
run - 'W { T } ::= SEQUENCE { f T }
U ::= W { Ty }'
run - 'W { Ty : v } ::= SEQUENCE { f INTEGER (v) }
U ::= W { 3 }'
run - 'W { CL : Set } ::= SEQUENCE { id CL.&id({Set}) }
U ::= W { { OA } }'
run - 'W { INTEGER : v, Ty : w } ::= SEQUENCE { f INTEGER (v | w) }
U ::= W { 3, 4 }'

# rows 491, 492: an object set is no element of a subtype constraint
os='is an information object set, not a value set or a type: it cannot be an element of the constraint of'
run "\"OA\" at line 9 $os T" 'T ::= INTEGER (OA)'
run "\"PA\" at line 9 $os T" 'T ::= INTEGER (PA{3, 4})'
run "\"OA\" at line 9 $os a" 'T ::= SEQUENCE { a INTEGER (1..4 | OA) }'
run "\"OA\" at line 9 $os a" 'T ::= SEQUENCE { a INTEGER (1..4 EXCEPT OA) }'
run "\"OA\" at line 9 $os a" 'T ::= SEQUENCE { a INTEGER (ALL EXCEPT OA) }'
run "\"OA\" at line 9 $os a" 'T ::= SEQUENCE { a INTEGER ((OA)) }'
run "\"OA\" at line 9 $os a" 'T ::= SEQUENCE { a INTEGER (1 | 2) (OA) }'
run "\"OA\" at line 9 $os T" 'T ::= OCTET STRING (SIZE (OA))'
run "\"OA\" at line 9 $os T" 'T ::= IA5String (FROM (OA))'
run "\"OA\" at line 9 $os PVS" 'PVS { INTEGER : x } INTEGER ::= { x | OA }
T ::= INTEGER (PVS{4})'
run "\"PA\" at line 9 $os PVS" 'PVS { INTEGER : x } INTEGER ::= { x | PA{3, 4} }
T ::= INTEGER (PVS{4})'
run - 'T ::= INTEGER (VV)'
run - 'T ::= INTEGER (VV EXCEPT 3)'
run - 'T ::= INTEGER (ALL EXCEPT VV)'
run - 'T ::= INTEGER (1 | PV{3})'
run - 'T ::= SEQUENCE { a INTEGER (1..4 EXCEPT VV) }'
run - 'PVS { INTEGER : x } INTEGER ::= { x | VV }
T ::= INTEGER (PVS{4})'
run - 'T ::= SEQUENCE { id CL.&id({OA}), v CL.&Type({OA}{@id}) }'
run - 'T ::= SEQUENCE { id CL.&id({OA | PA{5, 6}}) }'

# row 489: the marker first in an object set, not in a value set
run - 'S CL ::= { ..., OA }'
run - 'S CL ::= { ..., OA | PA{5, 6} }'
run - 'S CL ::= { ... }'
run - 'T ::= SEQUENCE { id CL.&id({ ..., OA }) }'
run - 'PS { CL : Set } CL ::= { ..., Set }
S CL ::= { PS{OA} }'
run "The value set \"VS\" at line 9 starts with the extension marker: only an information object set can (X.680 50.1, X.681 12.3)" 'VS INTEGER ::= { ..., 1 }'
run - 'VS INTEGER ::= { 1, ..., 2 }'

# the modules refused as written
for t in 1130-class-name 1130b-class-name 1131-gov-undef 1132-os-subtype \
	1132b-os-subtype 1133-pvs-objset 1134-vs-ext-first; do
	if (cd "$tmp" && "$asn1c" -S "$skel" "$src/$t-SE.asn1" > err.txt 2>&1); then
		echo "FAIL: $t is accepted"; fail=1
	elif [ "$(grep -c 'FATAL:' "$tmp/err.txt")" != 1 ]; then
		echo "FAIL: $t is not refused with one message"; cat "$tmp/err.txt"; fail=1
	fi
done

gen() { # $1 directory, then the files
	d=$1; shift
	mkdir "$tmp/$d" || exit 99
	(cd "$tmp/$d" && "$asn1c" -S "$skel" -fcompound-names -gen-PER -gen-OER \
		-D "$tmp/$d" "$@" > "$tmp/$d.log" 2>&1) || {
		echo "FAIL: $d: generation"; cat "$tmp/$d.log"; fail=1; }
}

# row 489: "..., A" gives the table of "A, ..." (without the lines that name
# the temporary directory: its random name may hold S1 or T2)
cat > "$tmp/e1.asn1" <<'EOF'
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
CL ::= CLASS { &id INTEGER (1..20) UNIQUE, &Type } WITH SYNTAX { ID &id TYPE &Type }
A CL ::= { { ID 3 TYPE BOOLEAN } | { ID 4 TYPE INTEGER } }
S1 CL ::= { A, ... }
S2 CL ::= { ..., A }
T1 ::= SEQUENCE { id CL.&id({S1}), v CL.&Type({S1}{@id}) }
T2 ::= SEQUENCE { id CL.&id({S2}), v CL.&Type({S2}{@id}) }
T3 ::= SEQUENCE { id CL.&id({ ..., A }) }
END
EOF
gen c1 "$tmp/e1.asn1"
[ -f "$tmp/c1/T1.c" ] && [ -f "$tmp/c1/T2.c" ] && {
	sed '/found in/d;/`asn1c /d;s/S1/SX/g;s/T1/TX/g' "$tmp/c1/T1.c" > "$tmp/t1.c"
	sed '/found in/d;/`asn1c /d;s/S2/SX/g;s/T2/TX/g' "$tmp/c1/T2.c" > "$tmp/t2.c"
	cmp -s "$tmp/t1.c" "$tmp/t2.c" || { echo "FAIL: ..., A and A, ... differ"; diff "$tmp/t1.c" "$tmp/t2.c" | head; fail=1; }
	grep -q 'asn_VAL_2_4' "$tmp/c1/T2.c" || { echo "FAIL: the additional object is not in the table"; fail=1; }
}

# row 490: M.A{3} gives the C of A{3} imported
mk() {
	cat <<EOF
M2 DEFINITIONS AUTOMATIC TAGS ::= BEGIN
IMPORTS CL, A, P, B FROM M1;
S1 CL ::= { $1{3} | B }
T ::= SEQUENCE { id CL.&id({S1}), v CL.&Type({S1}{@id}) }
T4 ::= SEQUENCE { id CL.&id({ $1{3} }) }
T2 ::= SEQUENCE { id CL.&id({ $2{3, 4} ^ B }) }
T3 ::= SEQUENCE { id CL.&id({ S1 | $1{5} }) }
END
M1 DEFINITIONS AUTOMATIC TAGS ::= BEGIN
EXPORTS ALL;
CL ::= CLASS { &id INTEGER (1..20) UNIQUE, &Type } WITH SYNTAX { ID &id TYPE &Type }
A { INTEGER : x } CL ::= { { ID x TYPE BOOLEAN } }
P { INTEGER : x, INTEGER : y } CL ::= { { ID x TYPE BOOLEAN } | { ID y TYPE INTEGER } }
B CL ::= { { ID 3 TYPE BOOLEAN } | { ID 9 TYPE NULL } }
END
EOF
}
mk A P > "$tmp/imp.asn1"
mk M1.A M1.P > "$tmp/ext.asn1"
gen ci "$tmp/imp.asn1"
gen ce "$tmp/ext.asn1"
for f in T.c T2.c T3.c T4.c; do
	sed '/found in/d;/`asn1c /d' "$tmp/ci/$f" > "$tmp/x1.c"
	sed '/found in/d;/`asn1c /d' "$tmp/ce/$f" > "$tmp/x2.c"
	cmp -s "$tmp/x1.c" "$tmp/x2.c" || { echo "FAIL: $f of M1.A{3} differs from A{3}"; diff "$tmp/x1.c" "$tmp/x2.c" | head -5; fail=1; }
done

# row 481: the key of an ENUMERATED in place is its number
gen cn "$src/1137-enum-actual-OK.asn1"
grep -q 'asn_VAL_1_q = 1;' "$tmp/cn/Prm1137.c" \
	|| { echo "FAIL: the value of q is not 1"; fail=1; }
grep -q 'asn_VAL_[0-9]*_d = 7;' "$tmp/cn/Prq1137.c" \
	|| { echo "FAIL: the value of d is not 7"; fail=1; }

# row 488: NOT-A-NUMBER written twice is one instance
gen cr "$src/1139-nan-actual-OK.asn1"
for t in I1139a I1139b I1139c I1139d I1139e I1139f; do
	p=$(grep -o 'F1139_P[0-9]*' "$tmp/cr/$t.c" | sort -u | tr '\n' ' ')
	eval "p_$t=\$p"
done
[ "$p_I1139a" = "$p_I1139b" ] && [ "$p_I1139c" = "$p_I1139d" ] \
	&& [ "$p_I1139e" = "$p_I1139f" ] \
	|| { echo "FAIL: two equal value sets are two instances"; fail=1; }
[ "$p_I1139a" != "$p_I1139c" ] \
	|| { echo "FAIL: two other value sets are one instance"; fail=1; }
nI=$(grep -c 'F1139_P[0-9]*_constraint(' "$tmp/cr/F1139.c")
[ "$nI" -le 7 ] || { echo "FAIL: $nI instances of F1139"; fail=1; }
p7=$(grep -o 'F1139_P[0-9]*' "$tmp/cr/I1139g.c" | sort -u | tr '\n' ' ')
p8=$(grep -o 'F1139_P[0-9]*' "$tmp/cr/I1139h.c" | sort -u | tr '\n' ' ')
[ "$p7" != "$p8" ] || { echo "FAIL: plus zero and minus zero are one instance"; fail=1; }
gen c507 "$src/507-valueset-gov-real-constr-OK.asn1"
[ "$(grep -c 'FRealSpec_P[0-9]*_constraint(' "$tmp/c507/FRealSpec.c")" = 1 ] \
	|| { echo "FAIL: 507 has more than one instance of FRealSpec"; fail=1; }

exit $fail
