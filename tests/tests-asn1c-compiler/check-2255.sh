#!/bin/sh

# Row 772: a DEFAULT with a value of an open type which is not converted (the
# type is not the one that the identifier selects, the identifier is not in the
# set, ...) is left out with a warning; the module is compiled and no default
# is half filled.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
src="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler/2254-open-type-default-OK.asn1"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2255.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

{
	sed '/^END/d' "$src" || exit 99
	cat <<'EOT'
	W1 ::= SEQUENCE { s I DEFAULT { id 1, v BOOLEAN : TRUE } }
	W2 ::= SEQUENCE { s I DEFAULT { id 9, v INTEGER : 1 } }
	W3 ::= SEQUENCE { s SEQUENCE { id CL.&id ({Set}), w SEQUENCE { v CL.&T ({Set}{@..id}) } } DEFAULT { id 1, w { v INTEGER : 1 } } }
	W4 ::= SEQUENCE { s I DEFAULT { id 7, v INTEGER : 8 } }
	W5 ::= SEQUENCE { s I DEFAULT { id 3, v INTEGER : 1 } }
END
EOT
} > "$tmp/m.asn1"

out=$(cd "$tmp" && "$asn1c" -S "$skel" -fcompound-names m.asn1 2>&1) || {
	echo "FAIL: refused"; echo "$out"; exit 1; }
for t in W1 W2 W3 W4 W5; do
	if grep -q 'asn_DFL_.*_set' "$tmp/$t.c"; then
		echo "FAIL: $t has a default"; fail=1
	fi
done
n=$(echo "$out" | grep -c 'WARNING: The DEFAULT of member s .* is not generated')
[ "$n" = 5 ] || { echo "FAIL: $n warnings, not 5"; echo "$out"; fail=1; }
grep -q 'asn_DFL_.*_set' "$tmp/T1.c" || { echo "FAIL: T1 has no default"; fail=1; }

exit $fail
