#!/bin/sh

# A module that uses only one string type (ISO646String, which is implemented
# by VisibleString) generated into an empty directory compiles and links:
# the files of the runtime that the type needs are copied with it.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
src="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"
cc="${CC:-cc}"	# may hold options (clang -std=gnu23): not quoted below

base="$(pwd)/.t1477.$$"
mkdir -p "$base" || exit 99
fail=0
n=0

check() {	# name, the type
	n=$((n + 1))
	d="$base/$1"
	mkdir -p "$d/out" || exit 99
	printf 'M DEFINITIONS ::= BEGIN\nT ::= %s\nEND\n' "$2" > "$d/m.asn1"
	( cd "$d" && "$asn1c" -S "$skel" -fcompound-names -gen-PER -gen-OER \
		-gen-JER -no-gen-example -D out m.asn1 ) > "$d/gen.log" 2>&1 || {
		echo "FAIL: asn1c $2"; cat "$d/gen.log"; fail=1; return; }
	printf '#include <T.h>\nint main(void) { return asn_DEF_T.name == 0; }\n' \
		> "$d/out/main.c"
	objs=
	for f in "$d"/out/*.c; do
		o="${f%.c}.o"
		$cc -I"$d/out" -c "$f" -o "$o" > "$d/cc.log" 2>&1 || {
			echo "FAIL: compile $(basename "$f") for $2"
			cat "$d/cc.log"; fail=1; return; }
		objs="$objs $o"
	done
	# shellcheck disable=SC2086
	$cc -o "$d/out/prog" $objs -lm > "$d/ld.log" 2>&1 || {
		echo "FAIL: link $2"; cat "$d/ld.log"; fail=1; return; }
}

check iso1 'ISO646String'
check iso2 'ISO646String (SIZE(2..7))'
check iso3 'ISO646String (FROM("a" | "z"))'
check iso4 'ISO646String (SIZE(2..7)) (FROM("a" | "z"))'
check vis1 'VisibleString (SIZE(2..7)) (FROM("a" | "z"))'
check obj1 'ObjectDescriptor'

# The module of this test, as the row has it
d="$base/mod"
mkdir -p "$d/out" || exit 99
( cd "$d" && "$asn1c" -S "$skel" -fcompound-names -gen-PER -gen-OER -gen-JER \
	-no-gen-example -D out "$src/1477-iso646-alone-OK.asn1" ) > "$d/gen.log" 2>&1 || {
	echo "FAIL: asn1c 1477"; cat "$d/gen.log"; fail=1; }
[ -f "$d/out/VisibleString.c" ] && [ -f "$d/out/VisibleString.h" ] || {
	echo "FAIL: VisibleString is not copied"; fail=1; }

rm -rf "$base"
[ $fail = 0 ] || exit 1
echo PASS
