#!/bin/sh

# A braced value which begins with two braces, in a constraint of a type which
# is no class field, is a value of the type (X.680 26.3, 51.2), not an object
# set. An object set of a class field type is read as before. The generated
# code checks such a single value: asn1c warns of none.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
top="$(cd "${top_srcdir}" && pwd)"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2453.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# run WANTED-EXIT-ZERO(yes|no) BODY
run() {
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\nEND\n' "$2" \
		>"$tmp/m.asn1"
	"$asn1c" -S "$top/skeletons" -E -F "$tmp/m.asn1" \
		>"$tmp/out" 2>"$tmp/err"
	rc=$?
	if [ $1 = yes ] && [ $rc != 0 ]; then
		echo "FAIL: refused: $2"; cat "$tmp/err"; fail=1
	fi
	if [ $1 = no ] && { [ $rc = 0 ] || [ $rc -gt 125 ]; }; then
		echo "FAIL: exit $rc: $2"; cat "$tmp/err"; fail=1
	fi
}

L='L ::= SEQUENCE OF SEQUENCE OF INTEGER'
run yes "$L A ::= L ({ {1,2,3} })"
run yes "$L A ::= L ({ {1 /* c */, 2} })"
run yes "$L A ::= L ({ {1,2,3} -- c --
 })"
run yes "$L A ::= L ({ {} })"
run yes "$L A ::= L (ALL EXCEPT { {1,2,3} })"
run yes "$L A ::= SEQUENCE { x L ({ {1,2,3} }) }"
run yes 'L ::= SEQUENCE OF SEQUENCE { a INTEGER, b BOOLEAN }
A ::= L ({ {a 1, b TRUE} })'
run no "$L A ::= L ({ {1,TRUE,3} })"
run no "$L A ::= L ({ {1,2}, 5 })"
run no 'A ::= INTEGER ({ {1,2,3} })'
C='C ::= CLASS { &id INTEGER UNIQUE, &T } WITH SYNTAX { &id &T }'
S='A ::= SEQUENCE { id C.&id ({ {1 BOOLEAN} | {2 NULL} }) }
O C ::= { {3 BOOLEAN} }
B ::= SEQUENCE { id C.&id ({ O }), v C.&T ({ { 4 NULL } }) }'
run yes "$C $S"

# checks BODY WANTED: the code of the module has a check of single values
# (yes|no), and there is no warning of one which is not checked
checks() {
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\nEND\n' "$1" \
		>"$tmp/m.asn1"
	rm -rf "$tmp/c"
	mkdir "$tmp/c"
	"$asn1c" -S "$top/skeletons" -no-gen-example -D "$tmp/c" "$tmp/m.asn1" \
		>"$tmp/out" 2>"$tmp/err"
	rc=$?
	has=no
	grep -q '^static int asn_value_set_' "$tmp"/c/*.c && has=yes
	if [ $rc != 0 ] || [ $has != $2 ] \
	   || grep -q 'does not check the single' "$tmp/err"; then
		echo "FAIL: checks $2: $1"; cat "$tmp/err"; fail=1
	fi
}
checks "$L A ::= L ({ {1,2,3} })" yes
checks 'L ::= SEQUENCE OF INTEGER
A ::= L ({1,2,3} | {4})' yes
checks 'S ::= SEQUENCE { a INTEGER, b BOOLEAN } A ::= S ({a 1, b TRUE})' yes
checks 'C ::= CHOICE { a INTEGER, b BOOLEAN } A ::= C (ALL EXCEPT a : 1)' yes
checks 'L ::= SEQUENCE OF INTEGER A ::= L (SIZE(1))' no

exit $fail
