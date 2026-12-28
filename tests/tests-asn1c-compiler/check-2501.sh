#!/bin/sh

# The text printed by -E is read again, and gives the same C code: IMPORTS and
# EXPORTS (X.680 13), REAL values (21), integers beyond 64 bits, INSTANCE OF
# (X.681 Annex C) and unnamed components (X.208).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2501.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

cat >"$tmp/lib.asn1" <<'EOM'
Lib { iso 2 3 } DEFINITIONS AUTOMATIC TAGS ::= BEGIN
EXPORTS T, v, CL, obj, Objs, P{};
T ::= INTEGER (0..18446744073709551615)
v INTEGER ::= 3
CL ::= CLASS { &id INTEGER UNIQUE, &T } WITH SYNTAX { &T ID &id }
obj CL ::= { BOOLEAN ID 1 }
Objs CL ::= { obj }
P{INTEGER:x} ::= INTEGER (0..x)
Hidden ::= BOOLEAN
END
Closed DEFINITIONS ::= BEGIN
EXPORTS;
N ::= NULL
END
EOM
cat >"$tmp/use.asn1" <<'EOM'
Use DEFINITIONS AUTOMATIC TAGS ::= BEGIN
IMPORTS T, v, CL, obj, Objs, P{} FROM Lib { iso 2 3 };
S ::= SEQUENCE {
	a T, b INTEGER (0..v), c P{v},
	d CL.&id({Objs}), e CL.&T({Objs}{@d}),
	f INSTANCE OF TYPE-IDENTIFIER ({Ti}) OPTIONAL
}
Ti TYPE-IDENTIFIER ::= { {BOOLEAN IDENTIFIED BY {1 2 7}} }
R ::= SEQUENCE {
	a REAL (0..3.14159265) OPTIONAL,
	b REAL (1.0E30..1.0E300 | -1.5E-300..2.5) OPTIONAL,
	c REAL (MINUS-INFINITY | PLUS-INFINITY | NOT-A-NUMBER | -0) OPTIONAL,
	d REAL DEFAULT { mantissa 3, base 2, exponent -1 },
	e REAL DEFAULT 0.1000000000000000055511151231257827
}
o CL ::= obj
END
Old DEFINITIONS ::= BEGIN
O ::= SEQUENCE { OBJECT IDENTIFIER, RELATIVE-OID }
END
EOM

# generate DIR FILES: the C code of the files
generate() {
	dir=$1; shift
	mkdir "$tmp/$dir"
	(cd "$tmp/$dir" && "$asn1c" -S "$skel" -R -fcompound-names "$@" \
		>"$tmp/$dir.log" 2>&1) || {
		echo "FAIL: not compiled: $dir"; cat "$tmp/$dir.log"; exit 1; }
}
print() {
	"$asn1c" -S "$skel" -E "$@" 2>"$tmp/err" || {
		echo "FAIL: -E $*"; cat "$tmp/err"; exit 1; }
}

print "$tmp/lib.asn1" "$tmp/use.asn1" >"$tmp/one.asn1"
print "$tmp/one.asn1" >"$tmp/two.asn1"
cmp "$tmp/one.asn1" "$tmp/two.asn1" || { echo "FAIL: -E twice"; fail=1; }
print "$tmp/lib.asn1" >"$tmp/plib.asn1"
print "$tmp/use.asn1" >"$tmp/puse.asn1"

generate orig "$tmp/lib.asn1" "$tmp/use.asn1"
generate one "$tmp/one.asn1"
generate two "$tmp/plib.asn1" "$tmp/puse.asn1"
for d in one two; do
	diff -r -I 'found in' -I 'asn1c -S' "$tmp/orig" "$tmp/$d" || {
		echo "FAIL: other C code: $d"; fail=1; }
done

# "EXPORTS;" exports nothing (X.680 13.13), no clause everything (13.14)
grep '^EXPORTS;' "$tmp/one.asn1" >/dev/null || {
	echo "FAIL: EXPORTS; is lost"; fail=1; }

exit $fail
