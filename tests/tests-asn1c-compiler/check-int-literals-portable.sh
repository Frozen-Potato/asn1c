#!/bin/sh

# Integer constants written into generated C must be portable. The most
# negative 64-bit value cannot be a plain decimal literal (it is unary minus
# applied to 9223372036854775808, which no signed type holds: gcc says
# "integer constant is so large that it is unsigned", clang's
# -Wimplicitly-unsigned-literal is an error under -Werror), and a value that
# does not fit a 32-bit long (the long of Windows) is a warning under
# -std=c89 -pedantic. Values beyond the 32-bit range are therefore written
# with the <stdint.h> macros INT64_C() and UINT64_C(). Generate a module with
# such values in PER constraints, DEFAULTs, a value assignment, an ENUMERATED
# and an information object, check that no bare out-of-range literal appears
# in the generated code and compile the result with warnings as errors, both
# as C99 (gnu99, -Wall -Wextra) and as C89 (-std=c89 -pedantic; -Wno-long-long
# because INT64_C expands to a long long literal where long has 32 bits, which
# C89 pedantic flags in the system header's own macro; the generated code has
# no such literal).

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
	Above31 ::= INTEGER (2147483648..4294967295)
	Below31 ::= INTEGER (-4294967296..-2147483649)
	Big ::= INTEGER (9223372036854775808..9223372036854775810)
	I32 ::= INTEGER (-2147483648..2147483647)
	Seq ::= SEQUENCE {
		a INTEGER (-9223372036854775808..5) DEFAULT -9223372036854775808,
		b INTEGER (0..18446744073709551615) DEFAULT 5,
		c INTEGER (-2147483648..5) DEFAULT -2147483648,
		d INTEGER (0..9223372036854775807) DEFAULT 4294967296,
		e INTEGER (-9223372036854775807..0) DEFAULT -4294967296,
		f INTEGER (0..9223372036854775807) DEFAULT 9223372036854775807,
		g INTEGER (0..18446744073709551615) DEFAULT 18446744073709551615
	}
	Enm2 ::= ENUMERATED { p(-4294967296), q(0), r(4294967296), s(9223372036854775807) }
	Enm ::= ENUMERATED { x(-2147483648), y(0), z(2147483647) }
	-- Named numbers beyond 64 bits (X.680 19.5) have no C constant
	NamedBig ::= INTEGER { nz(0), nb(18446744073709551616), nn(-9223372036854775809) }
	OnlyBig ::= INTEGER { ob(18446744073709551616), on(-9223372036854775809) }
	minval INTEGER ::= -9223372036854775808
	maxval INTEGER ::= 9223372036854775807
	bigval INTEGER ::= 4294967296
	bigneg INTEGER ::= -4294967296
	umaxval INTEGER ::= 18446744073709551615
	OP ::= CLASS {
		&id INTEGER (-9223372036854775808..9223372036854775807) UNIQUE,
		&Val
	} WITH SYNTAX { ID &id VAL &Val }
	Ops OP ::= { { ID -9223372036854775808 VAL INTEGER }
		   | { ID 4294967296 VAL NULL }
		   | { ID -4294967296 VAL OCTET STRING }
		   | { ID 9223372036854775807 VAL BOOLEAN } }
	Msg ::= SEQUENCE { id OP.&id({Ops}), v OP.&Val({Ops}{@id}) }
END
EOF_ASN

# The same without the information object set: -fwide-types does not
# support it.
sed -e '/OP ::= CLASS/,/Msg ::= /d' "$tmp/t.asn1" >"$tmp/w.asn1"

mods="S64 U64 Neg64 Mid Above31 Below31 Big I32 Seq Enm NamedBig OnlyBig"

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
			sed -e 's|/\*.*\*/||g' -e '/^#error/d' -e 's/U\{0,1\}INT64_C([-0-9]*)//g' |
			grep -nE -- '(^|[^A-Za-z0-9_])-(9223372036854775808|2147483648)([^0-9]|$)|(^|[^A-Za-z0-9_])([1-9][0-9]{19,}|92233720368547758(0[89]|[1-9][0-9]))([^0-9U]|$)' |
			sed "s|^|$name/$f: |" >"$d/bad"
		if [ -s "$d/bad" ]; then
			echo "FAIL: $name/$f: bare out-of-range integer literal"
			cat "$d/bad"; fail=1
		fi
	done
	for t in $types; do
		# An enumerator beyond int is an extension before C23: no -pedantic.
		pedantic=-pedantic
		[ "$t" = Enm2 ] && pedantic=
		$cc -std=gnu99 -Wall -Wextra -Wno-unused-parameter -Werror $pedantic \
			-I"$skel" -I"$d" -c "$d/$t.c" -o "$d/$t.o" 2>"$d/cc.err" || {
			echo "FAIL: $name: $t.c does not compile with -std=gnu99 -Werror"
			cat "$d/cc.err"; fail=1; }
		# ENUMERATED values beyond int are not C89 (enumerators are ints).
		[ "$t" = Enm2 ] && continue
		# asn_ioc.h (runtime) ends an enumerator list with a comma:
		# Msg is compiled as C89 without -pedantic.
		pedantic=-pedantic
		[ "$t" = Msg ] && pedantic=
		$cc -std=c89 $pedantic -Wall -Wextra -Wno-long-long \
			-Wno-unused-parameter -Werror -I"$skel" -I"$d" -c "$d/$t.c" -o "$d/$t.o" 2>"$d/cc.err" || {
			echo "FAIL: $name: $t.c does not compile with -std=c89 -pedantic -Werror"
			cat "$d/cc.err"; fail=1; }
	done
	# asn_constant.h is standalone: it must carry its own <stdint.h>.
	if [ -f "$d/asn_constant.h" ]; then
		cat >"$d/k.c" <<'EOF_K'
#include "asn_constant.h"
int k(void);
int k(void) {
	return (minval < 0) + (bigval > 0) + (bigneg < 0) + (umaxval > 0);
}
EOF_K
		for std in c89 gnu99; do
			$cc -std=$std -pedantic -Wall -Wextra -Wno-long-long -Werror \
				-I"$d" -c "$d/k.c" -o "$d/k.o" 2>"$d/cc.err" || {
				echo "FAIL: $name: asn_constant.h does not compile with -std=$std"
				cat "$d/cc.err"; fail=1; }
		done
	fi
}

check native "$tmp/t.asn1" "-gen-PER -gen-OER" "$mods Enm2 Msg"
check wide "$tmp/w.asn1" "-gen-PER -fwide-types" "$mods Enm2"

# The value assignment and the descriptors carry the portable spelling.
grep -qF '(-INT64_C(9223372036854775807) - 1)' "$tmp/native/S64.c" || {
	echo "FAIL: S64.c: no (-INT64_C(9223372036854775807) - 1) in the PER constraint"; fail=1; }
grep -qF 'define minval ((-INT64_C(9223372036854775807) - 1))' "$tmp/native/asn_constant.h" || {
	echo "FAIL: asn_constant.h: minval is not portable"; fail=1; }
grep -qF 'define bigval (INT64_C(4294967296))' "$tmp/native/asn_constant.h" || {
	echo "FAIL: asn_constant.h: bigval is not INT64_C"; fail=1; }
grep -qF 'define bigneg ((-INT64_C(4294967296)))' "$tmp/native/asn_constant.h" || {
	echo "FAIL: asn_constant.h: bigneg is not (-INT64_C)"; fail=1; }
grep -qF 'define umaxval (UINT64_C(18446744073709551615))' "$tmp/native/asn_constant.h" || {
	echo "FAIL: asn_constant.h: umaxval is not UINT64_C"; fail=1; }
grep -qF 'include <stdint.h>' "$tmp/native/asn_constant.h" || {
	echo "FAIL: asn_constant.h: no <stdint.h>"; fail=1; }
grep -qF 'INT64_C(4294967296)' "$tmp/native/Mid.c" || {
	echo "FAIL: Mid.c: no INT64_C in the PER constraint"; fail=1; }
grep -qF 'UINT64_C(18446744073709551615)' "$tmp/native/U64.c" || {
	echo "FAIL: U64.c: no UINT64_C in the PER constraint"; fail=1; }
grep -qF '(-INT64_C(4294967296))' "$tmp/native/Below31.c" || {
	echo "FAIL: Below31.c: no (-INT64_C) in the PER constraint"; fail=1; }

# An ENUMERATED item beyond the 64 bits of the run time cannot be generated:
# it is refused by name, not written as a constant that no compiler accepts.
cat >"$tmp/e.asn1" <<'EOF_E'
Big DEFINITIONS AUTOMATIC TAGS ::= BEGIN
	E ::= ENUMERATED { a(0), b(18446744073709551616) }
END
EOF_E
mkdir "$tmp/e"
if (cd "$tmp/e" && "$asn1c" -S "$skel" -D . "$tmp/e.asn1" >out 2>err </dev/null); then
	echo "FAIL: ENUMERATED item beyond 64 bits was accepted"; fail=1
elif ! grep -q "ENUMERATED E: item b(18446744073709551616" "$tmp/e/err"; then
	echo "FAIL: ENUMERATED item beyond 64 bits: no message naming it"
	cat "$tmp/e/err"; fail=1
fi

[ $fail = 0 ] || exit 1
echo "OK"
