#!/bin/sh

# Round YF: the modules 1490-1492.
# - 1490, 1491: the type of a contained subtype is derived from the same
#   built-in type as the parent type (X.680 51.3.2): every refused form gives
#   one error that names both types and the line of the constraint; the valid
#   neighbours are accepted and generate C that compiles;
# - 1492: two modules of one name with different OBJECT IDENTIFIERs (X.680
#   13.10, NOTE): accepted with a warning, their C names carry all the arcs of
#   the OID where types of one name meet; an import or "M.T" by the name alone
#   which either could mean is refused, as are two modules with one OID or
#   without one.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
m="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"
cc="${CC:-cc}"	# may hold options (clang -std=gnu23): not quoted below

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-1490.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# 1490: one error for each of the forms, in the line of the form
out=$(cd "$tmp" && "$asn1c" -S "$skel" -E -F "$m/1490-contained-SE.asn1" 2>&1 >/dev/null)
rc=$?
out=$(printf '%s\n' "$out" | tr -d '\r')
[ $rc = 65 ] || { echo "FAIL: 1490: rc=$rc"; fail=1; }
n=$(printf '%s\n' "$out" | grep -c 'FATAL')
[ "$n" = 33 ] || { echo "FAIL: 1490: $n errors, want 33"; printf '%s\n' "$out" | head -40; fail=1; }
for l in 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 26 27 28 30 31 32 33 34 35 36 39 40 41 44 45; do
	n=$(printf '%s\n' "$out" | grep -c "FATAL: .* at line $l: .* is not a contained subtype of .*: it is not derived from the same built-in type as the parent type (X.680 51.3.2)")
	[ "$n" = 1 ] || { echo "FAIL: 1490: $n errors for line $l, want 1"; fail=1; }
done
want() {
	printf '%s\n' "$out" | grep -F -- "$1" >/dev/null || { echo "FAIL: 1490: no '$1'"; fail=1; }
}
want 'FATAL: T01 at line 9: Bo (BOOLEAN) is not a contained subtype of INTEGER: '
want 'FATAL: T03 at line 11: BOOLEAN is not a contained subtype of INTEGER: '
want 'FATAL: T11 at line 19: Bo (BOOLEAN) is not a contained subtype of IA5String: '
want 'FATAL: T12 at line 20: Bo (BOOLEAN) is not a contained subtype of the INTEGER of a SIZE: '
want 'FATAL: T21 at line 30: Se (SET) is not a contained subtype of SEQUENCE: '
want 'FATAL: T22 at line 31: RELATIVE-OID is not a contained subtype of OBJECT IDENTIFIER: '
want 'FATAL: T23 at line 32: NULL is not a contained subtype of IA5String: '
want 'FATAL: T25 at line 34: INTEGER is not a contained subtype of TIME: '
want 'FATAL: T28 at line 39: A2 (BOOLEAN) is not a contained subtype of INTEGER: '
want 'FATAL: T31 at line 44: A1 (BOOLEAN) is not a contained subtype of INTEGER: '
want 'FATAL: v27 at line 36: Bo (BOOLEAN) is not a contained subtype of INTEGER: '

# the accepted module, and C that compiles
out=$(cd "$tmp" && "$asn1c" -S "$skel" -E -F "$m/1491-contained-OK.asn1" 2>&1 >/dev/null | grep -v 'not fully supported')
[ -z "$out" ] || { echo "FAIL: 1491: $out"; fail=1; }
mkdir -p "$tmp/g"
(cd "$tmp/g" && "$asn1c" -S "$skel" -fcompound-names -gen-PER -gen-OER \
	-gen-JER "$m/1491-contained-OK.asn1" >log 2>&1) || {
	echo "FAIL: generation of 1491"; head -5 "$tmp/g/log"; fail=1; }
for c in "$tmp"/g/*.c; do
	case $c in */converter-example.c|*/pdu_collection.c) continue;; esac
	(cd "$tmp/g" && $cc -fsyntax-only -w -I. -I"$skel" "$c" 2>"$tmp/cc.err") || {
		echo "FAIL: $c does not compile"; head -5 "$tmp/cc.err"; fail=1; }
done

# a form on its own: refused with one error, or accepted
form() {
	# form <0 accepted | 1 refused> <the definitions>
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n Bo ::= BOOLEAN\n Ia ::= IA5String\n Ex ::= EXTERNAL\n Pd ::= EMBEDDED PDV\n Cs ::= CHARACTER STRING\n Ob ::= OBJECT IDENTIFIER\n Rl ::= REAL\n%s\nEND\n' "$2" > "$tmp/f.asn1"
	o=$(cd "$tmp" && "$asn1c" -S "$skel" -E -F f.asn1 2>&1 >/dev/null | tr -d '\r' | grep -v 'not fully supported')
	if [ "$1" = 1 ]; then
		n=$(printf '%s\n' "$o" | grep -c FATAL)
		[ "$n" = 1 ] && printf '%s\n' "$o" | grep -F '(X.680 51.3.2)' >/dev/null || {
			echo "FAIL: not refused once: $2"; printf '%s\n' "$o" | head -3; fail=1; }
	else
		[ -z "$o" ] || { echo "FAIL: refused: $2"; printf '%s\n' "$o" | head -3; fail=1; }
	fi
}
form 1 'T ::= Ex (INCLUDES Bo)'
form 1 'T ::= Pd (INCLUDES Ex)'
form 1 'T ::= Cs (Pd)'
form 1 'T ::= Rl (Ob)'
form 1 'T ::= INTEGER (1..9 | (INCLUDES Bo) | 20)'
form 1 'T ::= SEQUENCE { a INTEGER (0..5 EXCEPT (Bo)) }'
form 0 'T ::= Ex (INCLUDES Ex)'
form 0 'T ::= Pd (Pd)'
form 0 'T ::= Cs (Cs)'
form 0 'T ::= Rl (Rl)'
form 0 'T ::= Rl (Rl EXCEPT Rl)'
form 0 'T ::= SEQUENCE { a TYPE-IDENTIFIER.&Type (INCLUDES Bo) }'
form 0 'P { Tx } ::= SEQUENCE { a Tx (INCLUDES Bo) }'
form 0 'P { Tx, Ty } ::= SEQUENCE { a Tx (INCLUDES Ty) }
 T ::= P { INTEGER, INTEGER }'
form 1 'P { Ty } ::= SEQUENCE { a INTEGER (INCLUDES Ty) }
 T ::= P { BOOLEAN }'
form 1 'P { Ty } ::= SEQUENCE { a INTEGER (INCLUDES Ty) }
 T ::= P { Bo }'

# 1492: accepted; the names carry the module name and the arcs of its OID
mkdir -p "$tmp/h"
(cd "$tmp/h" && "$asn1c" -S "$skel" -fcompound-names "$m/1492-modname-SW.asn1" >log 2>&1) ||
	{ echo "FAIL: 1492"; head -5 "$tmp/h/log"; fail=1; }
for h in M1492_1_3_6_1_4_1_9363_1_5_1_1492_1_T1 \
	M1492_1_3_6_1_4_1_9363_1_5_1_1492_2_T1 Only1 Only2; do
	[ -f "$tmp/h/$h.h" ] || { echo "FAIL: 1492: no $h.h"; fail=1; }
done
grep -F 'WARNING: ASN.1 module M1492 is defined more than once, with different OIDs' "$tmp/h/log" >/dev/null ||
	{ echo "FAIL: 1492: the warning is gone"; fail=1; }

# two modules M: refused <the second header> <what N writes> <the message>
two() {
	printf 'M {1 2 3} DEFINITIONS ::= BEGIN T ::= INTEGER END\n%s DEFINITIONS ::= BEGIN T ::= BOOLEAN END\nN DEFINITIONS ::= BEGIN %s END\n' "$1" "$2" > "$tmp/t.asn1"
	o=$(cd "$tmp" && "$asn1c" -S "$skel" -E -F t.asn1 2>&1 >/dev/null | tr -d '\r')
	if [ -z "$3" ]; then
		printf '%s\n' "$o" | grep FATAL >/dev/null &&
			{ echo "FAIL: 1492: refused: $1 $2"; fail=1; }
	else
		printf '%s\n' "$o" | grep FATAL | grep -F -- "$3" >/dev/null ||
			{ echo "FAIL: 1492: not '$3': $1 $2"; fail=1; }
	fi
}
two 'M {1 2 4}' 'IMPORTS T FROM M; A ::= T' 'two modules of that name define it'
two 'M {1 2 4}' 'A ::= M.T' '"M.T" at line 3 is ambiguous'
two 'M {1 2 4}' 'IMPORTS T FROM M {1 2 4}; A ::= M.T' ''
two 'M {1 2 4}' 'IMPORTS T FROM Old {1 2 3} T FROM New {1 2 4}; A ::= SEQUENCE { o Old.T, n New.T }' ''
two 'M {1 2 4}' 'IMPORTS T FROM M {1 2 3} WITH SUCCESSORS; A ::= T' ''
two 'M {1 2 3 1}' 'IMPORTS T FROM M {1 2 3} WITH DESCENDANTS; A ::= T' ''
two 'M {1 2 3}' '' 'has the same OBJECT IDENTIFIER'
two 'M' '' 'is defined more than once'

# the same names of module, with no type of one name: a warning, accepted
cat > "$tmp/w1.asn1" <<'EOT'
M1492w { 1 2 3 } DEFINITIONS ::= BEGIN
 A1 ::= INTEGER
END
EOT
cat > "$tmp/w2.asn1" <<'EOT'
M1492w { 1 2 4 } DEFINITIONS ::= BEGIN
 A2 ::= BOOLEAN
END
EOT
out=$(cd "$tmp" && "$asn1c" -S "$skel" -E -F w1.asn1 w2.asn1 2>&1 >/dev/null | tr -d '\r')
rc=$?
printf '%s\n' "$out" | grep -F 'WARNING: ASN.1 module M1492w is defined more than once, with different OIDs' >/dev/null ||
	{ echo "FAIL: 1492: no warning for w1, w2"; fail=1; }
printf '%s\n' "$out" | grep FATAL >/dev/null && { echo "FAIL: 1492: w1, w2 refused"; fail=1; }


# 1492: the names do not depend on the order of the files, also where the
# names made from two OBJECT IDENTIFIERs differ by '_' alone
i=0
for oid in '1 23' '12 3' '1 2 3'; do
	i=$((i+1))
	printf 'M1492o { %s } DEFINITIONS ::= BEGIN\n T ::= INTEGER (0..%s)\nEND\n' "$oid" $i > "$tmp/o$i.asn1"
done
names() {
	(cd "$tmp" && "$asn1c" -S "$skel" -E -F "$@" 2>/dev/null >/dev/null) || return 1
	mkdir "$tmp/names" && (cd "$tmp/names" && for f in "$@"; do set -- "$@" "../$f"; shift; done &&
		"$asn1c" -S "$skel" -fcompound-names -no-gen-example "$@" >/dev/null 2>&1 &&
		ls M1492o*.[ch]) | sort
	rm -rf "$tmp/names"
}
a=$(names o1.asn1 o2.asn1 o3.asn1)
b=$(names o3.asn1 o2.asn1 o1.asn1)
c=$(names o2.asn1 o3.asn1 o1.asn1)
[ -n "$a" ] && [ "$a" = "$b" ] && [ "$a" = "$c" ] ||
	{ echo "FAIL: 1492: names depend on the order of the files"; fail=1; }

exit $fail
