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

# A value reference as the actual parameter of a parameter with a governor
# (459-param-value-ref-no-warning-OK.asn1) names a value: no warning.
out=$(cd "$d" && "$asn1c" -S "$skel" -D "$d" \
	"$src/459-param-value-ref-no-warning-OK.asn1" 2>&1)
rc=$?
[ $rc = 0 ] || { echo "FAIL: 459 exit status $rc"; echo "$out"; fail=1; }
echo "$out" | grep -q 'WARNING' && {
	echo "FAIL: a warning for a value reference as an actual parameter"
	echo "$out" | grep 'WARNING'; fail=1; }

# A type with actual parameters is still told when it has none, and a value
# given where the parameter has no governor is still refused.
cat > "$d/v.asn1" <<'EOF2'
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
lim INTEGER ::= 5
F { INTEGER:l } ::= INTEGER (0..l)
Plain ::= BOOLEAN
X ::= F { lim }
Y ::= Plain { lim }
END
EOF2
out=$(cd "$d" && "$asn1c" -S "$skel" -D "$d" v.asn1 2>&1)
echo "$out" | grep -q 'WARNING: Parameterized type lim expected for lim' && {
	echo "FAIL: warning for lim in F { lim }"; echo "$out"; fail=1; }
echo "$out" | grep -q 'WARNING: Parameterized type Plain expected for Plain' || {
	echo "FAIL: no warning for Plain { lim }"; echo "$out"; fail=1; }

[ $fail = 0 ] || exit 1
echo PASS
