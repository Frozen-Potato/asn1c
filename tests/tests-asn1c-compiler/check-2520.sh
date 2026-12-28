#!/bin/sh

# The text printed by -E and -E -F is read again, and gives the same C code:
# names of enumerators (X.680 20.8), contained subtypes and value sets (51.3),
# object sets written in place (X.682 10.3), extension additions of a type
# without root components (X.680 25.3, 25.7), ANY DEFINED BY (X.208) and
# extension addition groups with version numbers (X.680 25.1), also of a
# CHOICE (29.1), and root components after the second "..." where they were
# written (25.20).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2520.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

cat >"$tmp/m.asn1" <<'EOM'
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
E ::= ENUMERATED { red, green(5), blue }
dflt E ::= blue
CL ::= CLASS { &id INTEGER UNIQUE, &e E OPTIONAL } WITH SYNTAX { ID &id [E &e] }
o CL ::= { ID 1 E green }
A ::= SEQUENCE { a E DEFAULT green, b E DEFAULT dflt, c E DEFAULT o.&e }
S ::= IA5String (SIZE(1..10)) (FROM("a".."z"))
S2 ::= IA5String (S)
S3 ::= IA5String (S2)
V INTEGER ::= { 1 | 2 | 3 }
W ::= INTEGER (V EXCEPT 3)
oa CL ::= { ID 2 }
ob CL ::= { ID 3 }
B ::= SEQUENCE { i CL.&id ({oa} | {ob}), j CL.&id ({oa | ob} EXCEPT {ob}) }
R{CL:Set} ::= SEQUENCE {
	id CL.&id ({Set}), e CL.&id ({Set}{@id}) OPTIONAL }
T ::= R{{ {ID 4} | {ID 5} }}
P{X} ::= SEQUENCE { x X OPTIONAL, y INTEGER (0..9) }
U ::= P{NULL}
X ::= SEQUENCE { ..., a IA5String OPTIONAL, b BOOLEAN }
G ::= SEQUENCE { a INTEGER, ..., [[ 2: b BOOLEAN ]],
	[[ 3: c SEQUENCE { d BOOLEAN, ..., [[ 2: e NULL ]] } ]] }
H ::= SEQUENCE { a INTEGER, ..., [[ b BOOLEAN ]], [[ c NULL ]] }
I ::= CHOICE { a NULL, ..., [[ 2: b BOOLEAN, c INTEGER ]], [[ 3: d NULL ]] }
J ::= CHOICE { a NULL, ..., [[ b BOOLEAN ]], c INTEGER, [[ d NULL ]] }
K ::= SEQUENCE { a INTEGER, ..., b INTEGER, ..., c INTEGER }
k K ::= { a 1, b 2, c 3 }
END
N DEFINITIONS ::= BEGIN
Y ::= SEQUENCE { t INTEGER, a ANY DEFINED BY t }
END
EOM

# generate DIR FILE: the C code of the file
generate() {
	mkdir "$tmp/$1"
	(cd "$tmp/$1" && "$asn1c" -S "$skel" -R -fcompound-names -gen-PER \
		-gen-OER -gen-JER "$2" >"$tmp/err" 2>&1) || {
		echo "FAIL: $1"; cat "$tmp/err"; exit 1; }
}

generate orig "$tmp/m.asn1"
for mode in E EF; do
	opts=-E
	[ $mode = EF ] && opts="-E -F"
	"$asn1c" -S "$skel" $opts "$tmp/m.asn1" >"$tmp/$mode.asn1" || exit 1
	"$asn1c" -S "$skel" $opts "$tmp/$mode.asn1" >/dev/null || {
		echo "FAIL: $opts twice"; fail=1; }
	generate $mode "$tmp/$mode.asn1"
	# names made of line numbers differ, and the spacing of comments
	for d in orig $mode; do
		cat "$tmp/$d"/*.[ch] | sed -e '/found in/d' -e '/asn1c -S/d' \
			-e 's/_[0-9][0-9]*/_N/g' -e 's/ObjectSet-[0-9-]*/ObjectSet-N/g' -e 's/  */ /g' |
			sort >"$tmp/$d.c"
	done
	diff "$tmp/orig.c" "$tmp/$mode.c" >"$tmp/diff" || {
		echo "FAIL: other C code: $opts"; head -20 "$tmp/diff"; fail=1; }
	grep 'ObjectSet-[0-9]' "$tmp/$mode.asn1" && {
		echo "FAIL: internal object sets printed: $opts"; fail=1; }
done
for mode in E EF; do
	test "$(grep -c '\[\[' "$tmp/$mode.asn1")" = 9 || {
		echo "FAIL: [[ ]] groups: $mode"; fail=1; }
done
grep 'DEFAULT green' "$tmp/EF.asn1" >/dev/null || {
	echo "FAIL: enumerator printed as a number"; fail=1; }

exit $fail
