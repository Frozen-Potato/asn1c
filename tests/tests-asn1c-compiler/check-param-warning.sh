#!/bin/sh

# The warning "Parameterized type X expected for X" is for a reference that
# is written with actual parameters (X { 5 }) to a type that has no
# parameters. A type without parameters used inside a parameterized type
# (385-param-no-spurious-warning-OK.asn1) is not such a reference and gets no
# warning; the reference with actual parameters still does.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
src="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"

d="$(pwd)/.param-warning.tmp"
mkdir -p "$d" || exit 99
fail=0

out=$(cd "$d" && "$asn1c" -S "$skel" -D "$d" \
	"$src/385-param-no-spurious-warning-OK.asn1" 2>&1)
rc=$?
[ $rc = 0 ] || { echo "FAIL: exit status $rc"; echo "$out"; fail=1; }
echo "$out" | grep -q 'WARNING' && {
	echo "FAIL: a warning for a type that is not parameterized"
	echo "$out" | grep 'WARNING'; fail=1; }

cat > "$d/w.asn1" <<'EOF'
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
Plain ::= BOOLEAN
X ::= Plain { 5 }
END
EOF
out=$(cd "$d" && "$asn1c" -S "$skel" -D "$d" w.asn1 2>&1)
echo "$out" | grep -q 'WARNING: Parameterized type Plain expected for Plain' || {
	echo "FAIL: no warning for Plain { 5 }"; echo "$out"; fail=1; }

[ $fail = 0 ] || exit 1
echo PASS
