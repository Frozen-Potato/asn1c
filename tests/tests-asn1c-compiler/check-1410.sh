#!/bin/sh

# Round VP: the modules 1410-1420.
# - 1410, 1411: modules told apart by their OBJECT IDENTIFIER (X.680 13.7, 13.8);
# - 1412, 1413: the class and the object set of another module written with the
#   name of the module (X.681 8.3, X.682 10.3, X.680 13.20);
# - 1414, 1415: an instance of a parameterized object set as the actual
#   parameter of another one, and an actual set in braces in a table constraint
#   (X.683 9.2, 9.5);
# - 1416, 1417: a built-in type in a contained subtype constraint (X.680 51.3);
# - 1418, 1419: the value of a type of more than 64 components (X.680 25.20,
#   27.9);
# - 1420: a name that is imported and defined (X.680 13.20).
# The accepted modules generate C that compiles.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
m="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"
cc="${CC:-cc}"	# may hold options (clang -std=gnu23): not quoted below

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-1410.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# bad <file> <the end of the message, after "FATAL: ">: exit 65, that message
bad() {
	file=$1; want=$2
	out=$(cd "$tmp" && "$asn1c" -S "$skel" -E -F "$m/$file" 2>&1 >/dev/null)
	rc=$?
	[ $rc = 65 ] || { echo "FAIL: $file: rc=$rc"; fail=1; }
	printf '%s\n' "$out" | tr -d '\r' | grep -F -- "$want" >/dev/null || {
		echo "FAIL: $file: no '$want'"; printf '%s\n' "$out" | head -5; fail=1; }
}

# gen <dir> <file>...: generate C (UPER, OER, JER) of the files, compile the
# modules
gen() {
	d=$tmp/$1; shift
	mkdir -p "$d"
	for f in "$@"; do
		case $f in /*) ;; *) f=$m/$f;; esac
		files="$files $f"
	done
	(cd "$d" && "$asn1c" -S "$skel" -fcompound-names -gen-PER -gen-OER \
		-gen-JER $files >log 2>&1) || {
		echo "FAIL: generation of $*"; head -5 "$d/log"; fail=1; return 1; }
	for c in "$d"/*.c; do
		case $c in */converter-example.c|*/pdu_collection.c) continue;; esac
		(cd "$d" && $cc -fsyntax-only -w -I. -I"$skel" "$c" 2>"$d/cc.err") || {
			echo "FAIL: $c does not compile"; head -5 "$d/cc.err"; fail=1; }
	done
}

bad 1411-oid-named-arcs-SE.asn1 \
	'has the same OBJECT IDENTIFIER as module M1411b in '
bad 1417-contained-time-SE.asn1 \
	'T at line 4: a DURATION type cannot be a contained subtype of a DATE-TIME type (X.680 51.3.2) in '
bad 1418-value-many-comps-SE.asn1 \
	'is not a value of its type: the component "c66" has no value (X.680 25.20) in '

for f in 1410-oid-same-name-OK 1412-class-module-OK 1413-class-module-caps-OK \
	1414-pset-nested-OK 1415-pset-braced-actual-OK 1416-contained-builtin-OK \
	1419-value-many-comps-OK 1420-import-and-define-OK; do
	files=
	gen "$f" "$f.asn1"
done

# 1410: the types of one name of the three modules are three types
for t in M1410a_Pr M1410b_Pr M1410c_Pr; do
	[ -f "$tmp/1410-oid-same-name-OK/$t.h" ] || { echo "FAIL: no $t.h"; fail=1; }
done
grep -q 'M1410c_Pr_t' "$tmp/1410-oid-same-name-OK/X.h" || {
	echo "FAIL: X has no M1410c_Pr_t"; fail=1; }

# 1420: the bare name is the definition of the module, M1420a.Pr the import
grep -q 'M1420b_Pr_t' "$tmp/1420-import-and-define-OK/X.h" &&
	grep -q 'M1420a_Pr_t' "$tmp/1420-import-and-define-OK/X.h" || {
	echo "FAIL: X of 1420 is not (M1420b_Pr_t a, M1420a_Pr_t b)"; fail=1; }

# 1412: the classes of the two modules have different field types
grep -q 'asn_int_t' "$tmp/1412-class-module-OK/A.h" &&
	grep -q 'UTF8String_t' "$tmp/1412-class-module-OK/B.h" &&
	grep -q 'UTF8String_t' "$tmp/1412-class-module-OK/D.h" || {
	echo "FAIL: 1412: A is not INTEGER or B, D are not UTF8String"; fail=1; }

# the cells of a table: the file of a type without the line of the compiler
cells() {
	grep -h '{ "&\|{ [0-9]*, [0-9]*, asn_IOS' "$1" |
		sed 's/asn_VAL_[0-9_]*/V/; s/asn_IOS_[A-Za-z0-9_]*/R/'
}

# 1414, 1415: an instance as an actual parameter, an actual set in braces:
# the table is the one of the set written out
mkdir -p "$tmp/cmp"
cat > "$tmp/cmp/a.asn1" <<'EOT'
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
	CL ::= CLASS { &id INTEGER UNIQUE, &T }
	OA CL ::= { { &id 1, &T BOOLEAN } | { &id 2, &T INTEGER } }
	OB CL ::= { { &id 3, &T NULL } }
	P { CL : S } CL ::= { S }
	Q { CL : S } CL ::= { S, ... }
	R { CL : S1, CL : S2 } CL ::= { S1 | S2 }
	W CL ::= { OA | OB }
	A1 ::= SEQUENCE { id CL.&id({ P{{OA}} | P{{OB}} }) }
	A2 ::= SEQUENCE { id CL.&id({ R{P{OA}, Q{{OB}}} }) }
	A3 ::= SEQUENCE { id CL.&id({ Q{P{{OA}}} | OB }) }
	A4 ::= SEQUENCE { id CL.&id({ P{ { OA | OB } } }) }
	A5 ::= SEQUENCE { id CL.&id({ P{P{R{OA, P{{OB}}}}} }) }
	B1 ::= SEQUENCE { id CL.&id({W}) }
	B2 ::= SEQUENCE { id CL.&id({W}) }
	B3 ::= SEQUENCE { id CL.&id({ OA | OB, ... }) }
	B4 ::= SEQUENCE { id CL.&id({W}) }
	B5 ::= SEQUENCE { id CL.&id({W}) }
END
EOT
(cd "$tmp/cmp" && "$asn1c" -S "$skel" -fcompound-names a.asn1 >log 2>&1) || {
	echo "FAIL: cmp"; head -5 "$tmp/cmp/log"; fail=1; }
for p in A1:B1 A2:B2 A3:B3 A4:B4 A5:B5; do
	a=${p%:*}; b=${p#*:}
	# B3 is extensible: the rows are the same, the flag is not compared
	[ "$(cells "$tmp/cmp/$a.c" | sed 's/, *[01] *}$/ }/')" = \
	  "$(cells "$tmp/cmp/$b.c" | sed 's/, *[01] *}$/ }/')" ] || {
		echo "FAIL: the cells of $a and $b differ"; fail=1; }
done

# 1416: the same as the name of a type
for pair in 'TIME|DURATION' 'TIME|DATE-TIME' 'INTEGER|INTEGER (0..5)' \
	'IA5String|NumericString' 'OCTET STRING|OCTET STRING (SIZE (2))' \
	'REAL|REAL (0..5)' 'BIT STRING|BIT STRING (SIZE (4))' \
	'BOOLEAN|BOOLEAN' 'UTF8String|IA5String (SIZE (3))'; do
	parent=${pair%%|*}; inner=${pair#*|}
	for inc in INCLUDES ''; do
		mkdir -p "$tmp/p1" "$tmp/p2"
		printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n T ::= %s (%s %s)\nEND\n' \
			"$parent" "$inc" "$inner" > "$tmp/p1/m.asn1"
		printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n D ::= %s\n T ::= %s (%s D)\nEND\n' \
			"$inner" "$parent" "$inc" > "$tmp/p2/m.asn1"
		for k in p1 p2; do
			(cd "$tmp/$k" && "$asn1c" -S "$skel" -fcompound-names -gen-PER \
				-gen-OER -gen-JER m.asn1 >log 2>&1) || {
				echo "FAIL: $k: $parent ($inc $inner)"; head -3 "$tmp/$k/log"
				fail=1; }
		done
		for ext in c h; do
			if ! diff "$tmp/p1/T.$ext" "$tmp/p2/T.$ext" >"$tmp/diff" 2>&1 && \
			   [ "$(diff "$tmp/p1/T.$ext" "$tmp/p2/T.$ext" | grep -c '^[<>]')" != \
			     "$(diff "$tmp/p1/T.$ext" "$tmp/p2/T.$ext" | grep '^[<>]' | grep -c 'asn1c\|found in\|Generated')" ]; then
				echo "FAIL: T.$ext differs for $parent ($inc $inner)"; head -8 "$tmp/diff"
				fail=1
			fi
		done
	done
done

# 1417: the refusal of a time type in place, in every form
for expr in 'INCLUDES DURATION' 'DURATION' 'ALL EXCEPT DURATION' \
	'DURATION | "2020"' '(DURATION)' '(INCLUDES DURATION) | DATE' \
	'ALL EXCEPT (INCLUDES DURATION)' 'DATE-TIME EXCEPT DURATION'; do
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n T ::= DATE-TIME (%s)\nEND\n' \
		"$expr" > "$tmp/t.asn1"
	out=$(cd "$tmp" && "$asn1c" -S "$skel" -E -F t.asn1 2>&1 >/dev/null)
	rc=$?
	[ $rc = 65 ] || { echo "FAIL: $expr: rc=$rc"; fail=1; }
	printf '%s\n' "$out" | grep -F 'a DURATION type cannot be a contained subtype of a DATE-TIME type (X.680 51.3.2)' >/dev/null || {
		echo "FAIL: $expr: no message"; echo "$out" | head -3; fail=1; }
done
# and the valid neighbours
for pair in 'DATE-TIME|INCLUDES TIME' 'DATE-TIME|DATE-TIME' 'TIME|INCLUDES DURATION' \
	'TIME|ALL EXCEPT DATE' 'DURATION|INCLUDES DURATION' 'DATE|DATE'; do
	parent=${pair%%|*}; expr=${pair#*|}
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n T ::= %s (%s)\nEND\n' \
		"$parent" "$expr" > "$tmp/t.asn1"
	out=$(cd "$tmp" && "$asn1c" -S "$skel" -E -F t.asn1 2>&1 >/dev/null)
	[ $? = 0 ] || { echo "FAIL: $parent ($expr) refused"; echo "$out" | head -3; fail=1; }
done

exit $fail
