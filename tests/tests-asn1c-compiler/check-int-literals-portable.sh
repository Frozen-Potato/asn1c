#!/bin/sh

# Integer constants written into generated C must be portable. The most
# negative 64-bit value cannot be a plain decimal literal (it is unary minus
# applied to 9223372036854775808, which no signed type holds: gcc says
# "integer constant is so large that it is unsigned", clang's
# -Wimplicitly-unsigned-literal is an error under -Werror), and a value above
# the signed 64-bit maximum needs the U suffix. Generate a module with such
# values in PER constraints, DEFAULTs, a value assignment, an ENUMERATED and
# an information object, check that no bare out-of-range literal appears in
# the generated code and compile the result with warnings as errors.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
# $cc may carry flags (e.g. "clang -std=gnu23"): use it unquoted.
cc="${CC:-gcc}"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-int-lit.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

cat >"$tmp/t.asn1" <<'EOF_ASN'
Lit DEFINITIONS AUTOMATIC TAGS ::= BEGIN
	S64 ::= INTEGER (-9223372036854775808..9223372036854775807)
	U64 ::= INTEGER (0..18446744073709551615)
	Neg64 ::= INTEGER (-9223372036854775808..0)
	Mid ::= INTEGER (4294967296..9223372036854775807)
	Big ::= INTEGER (9223372036854775808..9223372036854775810)
	I32 ::= INTEGER (-2147483648..2147483647)
	Seq ::= SEQUENCE {
		a INTEGER (-9223372036854775808..5) DEFAULT -9223372036854775808,
		b INTEGER (0..18446744073709551615) DEFAULT 5,
		c INTEGER (-2147483648..5) DEFAULT -2147483648
	}
	Enm ::= ENUMERATED { x(-2147483648), y(0), z(2147483647) }
	minval INTEGER ::= -9223372036854775808
	maxval INTEGER ::= 9223372036854775807
	OP ::= CLASS {
		&id INTEGER (-9223372036854775808..9223372036854775807) UNIQUE,
		&Val
	} WITH SYNTAX { ID &id VAL &Val }
	Ops OP ::= { { ID -9223372036854775808 VAL INTEGER }
		   | { ID 9223372036854775807 VAL BOOLEAN } }
	Msg ::= SEQUENCE { id OP.&id({Ops}), v OP.&Val({Ops}{@id}) }
END
EOF_ASN

# The same without the information object set: -fwide-types does not
# support it.
sed -e '/OP ::= CLASS/,/Msg ::= /d' "$tmp/t.asn1" >"$tmp/w.asn1"

mods="S64 U64 Neg64 Mid Big I32 Seq Enm"

check() {	# name, asn1 file, asn1c flags, types
	name=$1; src=$2; flags=$3; types=$4
	d="$tmp/$name"
	mkdir "$d"
	# shellcheck disable=SC2086
	(cd "$d" && "$asn1c" -S "$skel" $flags -D . "$src" >out 2>err </dev/null) || {
		echo "FAIL: $name: asn1c"; cat "$d/err"; fail=1; return; }
	files=""
	for t in $types; do files="$files $t.c $t.h"; done
	files="$files asn_constant.h"
	# A bare -9223372036854775808 or -2147483648 outside a comment or an
	# identifier, and a decimal constant of 2^63 or more without U.
	for f in $files; do
		[ -f "$d/$f" ] || continue
		tr -d '\r' <"$d/$f" |
			sed -e 's|/\*.*\*/||g' -e '/^#error/d' |
			grep -nE -- '(^|[^A-Za-z0-9_])-(9223372036854775808|2147483648)([^0-9]|$)|(^|[^A-Za-z0-9_])([1-9][0-9]{19,}|92233720368547758(0[89]|[1-9][0-9]))([^0-9U]|$)' |
			sed "s|^|$name/$f: |" >"$d/bad"
		if [ -s "$d/bad" ]; then
			echo "FAIL: $name/$f: bare out-of-range integer literal"
			cat "$d/bad"; fail=1
		fi
	done
	for t in $types; do
		$cc -std=c99 -Wall -Wextra -Wno-unused-parameter -Werror -pedantic \
			-I"$skel" -I"$d" -c "$d/$t.c" -o "$d/$t.o" 2>"$d/cc.err" || {
			echo "FAIL: $name: $t.c does not compile with -Werror"
			cat "$d/cc.err"; fail=1; }
	done
}

check native "$tmp/t.asn1" "-gen-PER -gen-OER" "$mods Msg"
check wide "$tmp/w.asn1" "-gen-PER -fwide-types" "$mods"

# The value assignment and the descriptors carry the portable spelling.
grep -q '(-9223372036854775807L - 1)' "$tmp/native/S64.c" || {
	echo "FAIL: S64.c: no (-9223372036854775807L - 1) in the PER constraint"; fail=1; }
grep -q 'define minval .*(-9223372036854775807L - 1)' "$tmp/native/asn_constant.h" || {
	echo "FAIL: asn_constant.h: minval is not portable"; fail=1; }

[ $fail = 0 ] || exit 1
echo "OK"
