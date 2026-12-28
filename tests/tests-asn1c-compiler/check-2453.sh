#!/bin/sh

# A braced value which begins with two braces, in a constraint of a type which
# is no class field, is a value of the type (X.680 26.3, 51.2), not an object
# set. An object set of a class field type is read as before. The generated
# code does not check such a single value, and asn1c says so.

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

# warns BODY: one warning for each constrained type
warns() {
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\nEND\n' "$1" \
		>"$tmp/m.asn1"
	"$asn1c" -S "$top/skeletons" -E -F "$tmp/m.asn1" \
		>"$tmp/out" 2>"$tmp/err"
	if [ $? != 0 ] \
	   || [ "$(grep -c 'does not check the single' "$tmp/err")" != $2 ]; then
		echo "FAIL: not $2 warnings: $1"; cat "$tmp/err"; fail=1
	fi
}
warns "$L A ::= L ({ {1,2,3} })" 1
warns 'L ::= SEQUENCE OF INTEGER
A ::= L ({1,2,3} | {4})' 1
warns 'S ::= SEQUENCE { a INTEGER, b BOOLEAN } A ::= S ({a 1, b TRUE})' 1
warns 'C ::= CHOICE { a INTEGER, b BOOLEAN } A ::= C (ALL EXCEPT a : 1)' 1
warns 'L ::= SEQUENCE OF INTEGER A ::= L (SIZE(1))' 0

exit $fail
