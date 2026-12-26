#!/bin/sh

# Row 575: the look for the bases that inner type constraints give REAL
# components runs only on an accepted tree. Broken input with such a
# constraint is refused with a message, with and without -S, and nothing
# crashes (exit status 65, not a signal).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2134.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0
n=0
B10='(WITH COMPONENTS { r (WITH COMPONENTS { ..., base (10) }) })'

# bad <a FATAL text> <modules>
bad() {
	want=$1
	n=$((n + 1))
	mkdir "$tmp/$n" || exit 99
	printf '%s\n' "$2" > "$tmp/$n.asn1"
	for s in "-S $skel" ""; do
		out=$(cd "$tmp/$n" && ASN1C_DATA_DIR="$skel" \
			"$asn1c" $s "$tmp/$n.asn1" 2>&1 >/dev/null)
		rc=$?
		[ $rc = 65 ] || { echo "FAIL: case $n ($s): status $rc"; fail=1; }
		printf '%s\n' "$out" | grep -F -q -- "$want" \
			|| { echo "FAIL: case $n ($s): no '$want'"; echo "$out"; fail=1; }
	done
}

head='DEFINITIONS AUTOMATIC TAGS ::= BEGIN'

# a missing module
bad 'Cannot find external module "Nowhere"' "M $head
IMPORTS R FROM Nowhere;
S ::= SEQUENCE { r R } $B10
END"
# an unknown name
bad 'Unknown type "Unknown"' "M $head
S ::= SEQUENCE { r Unknown } $B10
END"
# a module that does not export the name
bad 'does not mention R' "M $head
IMPORTS R FROM N;
S ::= SEQUENCE { r R } $B10
END
N $head
EXPORTS Q;
Q ::= INTEGER
R ::= REAL
END"
# a component that the type does not have
bad 'which is no component of the type' "M $head
S ::= SEQUENCE { r REAL } (WITH COMPONENTS { nope (WITH COMPONENTS { ..., base (10) }) })
END"

[ $fail = 0 ] && echo "check-2134: $n cases passed"
exit $fail
