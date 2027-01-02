#!/bin/sh

# X.682 10.15: the components referenced by a component relation constraint
# are constrained by the same object set as the referencing component. The
# modules below break it (a different set, no table constraint, the id of
# a defined type with another set, an id of an outer SEQUENCE, a further
# relation); the code
# generator stops with the message and exit status 70. No file is written
# (-P).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
srcdir_t="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"
fail=0

# $1 module file, $2 text the FATAL must contain
run() {
	file=$1; want=$2
	out=$("$asn1c" -S "$skel" -fcompound-names -P "$srcdir_t/$file" 2>&1 >/dev/null)
	rc=$?
	[ $rc = 70 ] || { echo "FAIL: $file: exit status $rc, expected 70"; echo "$out"; fail=1; }
	echo "$out" | grep -q "FATAL: .*$want" || {
		echo "FAIL: $file: no FATAL with \"$want\""; echo "$out"; fail=1; }
	echo "$out" | grep -qi 'assert' && { echo "FAIL: $file: assertion"; echo "$out"; fail=1; }
}

run 327b-table-relation-other-set-OK.asn1 'is constrained by the object set S1, not by S2.*X.682 10.15'
run 327c-table-relation-no-table-OK.asn1 'has no table constraint.*X.682 10.15'
run 327d-table-relation-other-set-nested-OK.asn1 'is constrained by the object set S1, not by S2.*X.682 10.15'
run 327e-table-relation-other-set-type-OK.asn1 'is constrained by the object set S1, not by S2.*X.682 10.15'

# a further relation too
run 2872-further-relation-other-set-OK.asn1 'is constrained by the object set S, not by S2.*X.682 10.15'

# and these are accepted, every relation checked
file=2873-further-relation-same-set-OK.asn1
out=$("$asn1c" -S "$skel" -fcompound-names -P "$srcdir_t/$file" 2>&1 >/dev/null) ||
	{ echo "FAIL: $file: refused"; echo "$out"; fail=1; }
echo "$out" | grep -q 'cannot be checked' && {
	echo "FAIL: $file: a relation is not checked"; echo "$out"; fail=1; }

[ $fail = 0 ] && echo "check-relation-sets: PASS"
exit $fail
