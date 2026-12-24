#!/bin/sh

# Small fixes of the parser, the fixer, the printer and the Go names.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
top="$(cd "${top_srcdir}" && pwd)"
src="$top/tests/tests-asn1c-compiler"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2000.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# check NAME WANTED-EXIT-ZERO(yes|no) FLAGS... ; the module is $tmp/NAME.asn1
run() {
	name=$1; want=$2; shift 2
	"$asn1c" -S "$top/skeletons" "$@" "$tmp/$name.asn1" \
		>"$tmp/$name.out" 2>"$tmp/$name.err"
	rc=$?
	if [ $want = yes ] && [ $rc != 0 ]; then
		echo "FAIL: $name exited $rc"; cat "$tmp/$name.err"; fail=1
	fi
	if [ $want = no ] && { [ $rc = 0 ] || [ $rc -gt 125 ]; }; then
		echo "FAIL: $name exited $rc"; fail=1
	fi
}
says() {
	grep -qF "$2" "$tmp/$1.err" || {
		echo "FAIL: $1 does not say: $2"; cat "$tmp/$1.err"; fail=1; }
}

# -print-constraints of braced and literal actual parameters does not abort.
cp "$src/106-param-constr-OK.asn1" "$tmp/print.asn1"
run print yes -E -F -print-constraints

# The line of an element and of COMPONENTS OF is their own.
cat >"$tmp/line.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
C ::= CHOICE { a NULL }
T ::= SEQUENCE OF
    [1] IMPLICIT C

S ::= SEQUENCE {
    COMPONENTS OF
    C
}
W ::= NULL
END
EOF
run line no -E -F
says line 'tagged in IMPLICIT mode but must be EXPLICIT at line 3 '
says line 'COMPONENTS OF at line 7 must reference'

# A refused braced actual parameter is said once.
cat >"$tmp/once.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
V { INTEGER:S } INTEGER ::= { S | 1 }
Bad INTEGER ::= { V { { a 1 } } }
END
EOF
run once no -E -F
says once 'Cannot parse value/object set'
grep -qF 'Cannot find type' "$tmp/once.err" && {
	echo "FAIL: once: extra lines"; fail=1; }

# A stray comma, and commas which only comments hold.
cp "$src/2002-braced-value-comma-SE.asn1" "$tmp/comma.asn1"
run comma no -E -F
says comma 'a SequenceValue is a list of values'
cat >"$tmp/comment.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
R ::= SEQUENCE { a INTEGER, b UTF8String }
L ::= SEQUENCE OF INTEGER
r R ::= { a 1 --,
 ,b "x,," }
l L ::= { 1 /* ,, */ , 2 --,
 }
END
EOF
run comment yes -E -F

# COMPONENTS OF the type itself: an error, no endless replacement.
cp "$src/2001-components-of-itself-SE.asn1" "$tmp/self.asn1"
run self no -E -F
says self 'contains itself through COMPONENTS OF'
cat >"$tmp/nested.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
S ::= SEQUENCE { b BOOLEAN, COMPONENTS OF T }
T ::= SEQUENCE { a SEQUENCE { COMPONENTS OF T } OPTIONAL }
END
EOF
run nested no -E -F
says nested 'contains itself through COMPONENTS OF'
cat >"$tmp/param.asn1" <<'EOF'
M DEFINITIONS ::= BEGIN
P{X} ::= SEQUENCE { COMPONENTS OF P{SEQUENCE OF X} }
T ::= P{NULL}
END
EOF
run param no -E -F
says param 'contains itself through COMPONENTS OF'

# COMPONENTS OF leaves out extension additions (X.680 25.5): this one ends.
cat >"$tmp/addition.asn1" <<'EOF'
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
U ::= SEQUENCE { u BOOLEAN, ..., a SEQUENCE { COMPONENTS OF U } OPTIONAL }
END
EOF
run addition yes -E -F

# Two lists of a float-narrowed REAL written in place do not clash.
F='REAL (WITH COMPONENTS { mantissa (-16777215..16777215), base (2),
	exponent (-149..104) })'
cat >"$tmp/reals.asn1" <<EOF
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
A ::= SEQUENCE OF $F
B ::= SEQUENCE OF $F
END
EOF
run reals yes -P

# Go: fields of tagged types written in an object do not begin with a digit.
cat >"$tmp/go.asn1" <<'EOF'
M DEFINITIONS EXPLICIT TAGS ::= BEGIN
C ::= CLASS { &id INTEGER UNIQUE, &Type } WITH SYNTAX { ID &id TYPE &Type }
S C ::= { { ID 1 TYPE [1] EXPLICIT BOOLEAN } | { ID 2 TYPE [2] NULL }
	| { ID 3 TYPE [3] IMPLICIT INTEGER }, ... }
P ::= SEQUENCE { id C.&id({S}), v C.&Type({S}{@id}) }
END
EOF
mkdir "$tmp/c" "$tmp/gout"
ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test \
ASN1CGO_RT_LOCAL="$top/libasn1compiler_go/rt/go" \
run go yes -fcompound-names -findirect-choice -fno-include-deps -gen-PER \
	-no-gen-OER -pdu=auto -D "$tmp/c" "-Fgo=$tmp/gout"
if command -v go >/dev/null 2>&1; then
	(cd "$tmp/gout" && GOTOOLCHAIN=local go vet ./...) >"$tmp/vet" 2>&1 || {
		echo "FAIL: go vet"; head "$tmp/vet"; fail=1; }
fi

[ $fail = 0 ] || exit 1
echo PASS
