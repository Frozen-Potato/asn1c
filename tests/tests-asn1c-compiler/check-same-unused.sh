#!/bin/sh

# A table whose id column is REAL or composite gets a function that tells
# plus and minus zero apart (asn_IOS_<set>_<n>_same_<col>). A type whose only
# constraint is the table constraint uses it in its constraint check; with
# -fno-constraints there is no check and no use. The function is marked unused
# then, so the C compiler does not warn (-Wunused-function, which fails
# go vet of a Go package that has such a type) (test 350).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
cc="${CC:-gcc}"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-same-unused.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

cat >"$tmp/m.asn" <<'EOT'
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
	Pr ::= SEQUENCE { a INTEGER (0..9), r REAL }
	CLC ::= CLASS { &id Pr UNIQUE, &Value }
		WITH SYNTAX { ID &id VALUE &Value }
	SC CLC ::= { { ID { a 1, r 0 } VALUE BOOLEAN } | { ID { a 1, r -0 } VALUE NULL } }
	TopC ::= CLC.&id ({SC})
	TopD ::= SEQUENCE { id CLC.&id ({SC}) }
	CLR ::= CLASS { &id REAL UNIQUE, &Value }
		WITH SYNTAX { ID &id VALUE &Value }
	SR CLR ::= { { ID 0 VALUE BOOLEAN } | { ID -0 VALUE NULL } }
	TopR ::= CLR.&id ({SR})
	TopS ::= SEQUENCE { id CLR.&id ({SR}) }
END
EOT

for flags in "-fno-constraints" ""; do
	d="$tmp/c$(echo "$flags" | tr -d ' -')"
	mkdir "$d" || exit 99
	(cd "$d" && "$asn1c" -S "$skel" -fcompound-names $flags -no-gen-example ../m.asn >log 2>&1) || {
		echo "FAIL: asn1c $flags"; cat "$d/log"; fail=1; continue; }
	for t in TopC TopD TopR TopS; do
		(cd "$d" && $cc -std=gnu99 -Wall -Wextra -Werror -Wno-unused-parameter \
			-Wno-missing-field-initializers -I. -c -o /dev/null "$t.c") \
			>"$d/cc.log" 2>&1 || {
			echo "FAIL: $t.c $flags does not compile cleanly"; cat "$d/cc.log"; fail=1; }
	done
done

[ $fail = 0 ] && echo PASS
exit $fail
