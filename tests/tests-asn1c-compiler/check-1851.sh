#!/bin/sh
# -Fgo and EXTERNAL, EMBEDDED PDV, CHARACTER STRING and INSTANCE OF
# (KNOWN-ISSUES row 558): generated in every position of check-1610.sh;
# INSTANCE OF without a table constraint refused with one message naming the
# line, and no output; DEFAULT and the predefined forms refused as in C; the
# names of the module do not collide with those of the built-in types.
# The generated Go is compiled and run by the e2e test 1850_builtin.
set -u
top_builddir=${top_builddir:-../..}
top_srcdir=${top_srcdir:-../..}
asn1c=$(cd "$top_builddir" && pwd)/asn1c/asn1c
skel=$(cd "$top_srcdir" && pwd)/skeletons
d=$(pwd)/.tmp.check-1851.$$
trap 'rm -rf "$d"' EXIT
mkdir "$d" || exit 99
cd "$d" || exit 99
fail=0
n=0

header='M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
CL ::= CLASS { &id INTEGER UNIQUE, &T OPTIONAL } WITH SYNTAX { ID &id [TYPE &T] }
TI ::= TYPE-IDENTIFIER
TISet TI ::= { {INTEGER IDENTIFIED BY {1 2 3}}, ... }'

# module <body>: m.asn1 in its own directory
module() {
	n=$((n + 1))
	mkdir "$d/$n" || exit 99
	cd "$d/$n" || exit 99
	printf '%s\n%s\nEND\n' "$header" "$1" > m.asn1
}

gen() {
	"$asn1c" -S "$skel" "$@" -Fgo=gen m.asn1 >log 2>&1
}

accepted() {
	module "$1"
	gen || { echo "$n: refused: $1"; cat log; fail=1; }
	[ -f gen/m/types.go ] || { echo "$n: no types.go: $1"; fail=1; }
}

# refused <message> <body> [options]
refused() {
	msg=$1
	module "$2"
	shift 2
	gen "$@"
	rc=$?
	[ $rc = 70 ] || { echo "$n: exit $rc"; fail=1; }
	[ "$(grep -c "$msg" log)" = 1 ] || { echo "$n: message"; cat log; fail=1; }
	[ ! -f gen/m/types.go ] || { echo "$n: output written"; fail=1; }
}

bodies() {
	cat <<'LIST'
A ::= TT
S ::= SEQUENCE { a TT }
S ::= SEQUENCE { a TT OPTIONAL }
S ::= SEQUENCE OF TT
S ::= SET OF TT
C ::= CHOICE { a TT, b BOOLEAN }
Set CL ::= { {ID 1 TYPE TT} | {ID 2 TYPE BOOLEAN} } S ::= SEQUENCE { id CL.&id({Set}), v CL.&T({Set}{@id}) }
CV ::= CLASS { &v TT } S ::= SEQUENCE { a CV.&v }
P{X} ::= SEQUENCE { m X } S ::= P{TT}
R ::= TT S ::= SEQUENCE { a R }
S ::= SEQUENCE { a INTEGER, ..., x TT }
S ::= SEQUENCE { a [3] TT }
S ::= SEQUENCE { l SEQUENCE OF CHOICE { z TT } }
A ::= [APPLICATION 1] TT
LIST
}

for type in "EMBEDDED PDV" "CHARACTER STRING" "INSTANCE OF TI ({TISet})" EXTERNAL; do
	bodies >"$d/bodies"
	while IFS= read -r body; do
		accepted "$(printf %s "$body" | sed "s/TT/$type/g")"
	done <"$d/bodies"
done

bodies >"$d/bodies"
while IFS= read -r body; do
	body=$(printf %s "$body" | sed "s/TT/INSTANCE OF TI/g")
	for opts in "" "-no-gen-PER -no-gen-OER"; do
		# shellcheck disable=SC2086
		refused 'asn1cgo: INSTANCE OF without a table constraint is not supported: .*line [0-9]' \
			"$body" $opts
	done
done <"$d/bodies"

# A type that is only in an unused template makes no code
accepted 'P{X} ::= SEQUENCE { a X, b INSTANCE OF TI }
T ::= BOOLEAN'

for type in EXTERNAL "EMBEDDED PDV" "CHARACTER STRING"; do
	case $type in
	EXTERNAL) v="{ identification presentation-context-id : 1, data-value '00'H }" ;;
	"EMBEDDED PDV") v="{ identification fixed : NULL, data-value '00'H }" ;;
	*) v="{ identification fixed : NULL, string-value '00'H }" ;;
	esac
	refused 'asn1cgo: DEFAULT member S.a is out of model' "E ::= $type
v E ::= $v
S ::= SEQUENCE { a E DEFAULT v }"
done

# The predefined form that cannot be generated (X.691 28.1, 31.1)
refused 'with a predefined identification (X.691' \
	"T ::= EMBEDDED PDV (WITH COMPONENTS {..., identification (WITH COMPONENTS {..., syntaxes ({abstract {1 2 3}, transfer {2 1 1}})})})"

# The built-in types give way to the names of the module
accepted 'External ::= INTEGER
EmbeddedPDV ::= BOOLEAN
CharacterString ::= NULL
S ::= SEQUENCE { a External, b EmbeddedPDV, c CharacterString,
	e EXTERNAL, p EMBEDDED PDV, s CHARACTER STRING }'
for t in External EmbeddedPDV CharacterString; do
	grep -q "^type Asn1$t struct" gen/asn1builtin/types.go \
		|| { echo "$n: no Asn1$t"; fail=1; }
done

exit $fail
