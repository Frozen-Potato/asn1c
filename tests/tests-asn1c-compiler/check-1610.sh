#!/bin/sh
# INSTANCE OF without a table constraint is refused in every position when
# PER or OER is generated, in the C and -P output, with one message naming
# the line, and no output is left; with -no-gen-PER -no-gen-OER it is
# compiled. -E keeps working (KNOWN-ISSUES row 558). EXTERNAL, EMBEDDED PDV
# and CHARACTER STRING are compiled in all these positions, but EXTERNAL not
# with DEFAULT (the other two: check-1692).
set -u
top_builddir=${top_builddir:-../..}
top_srcdir=${top_srcdir:-../..}
asn1c=$(cd "$top_builddir" && pwd)/asn1c/asn1c
skel=$(cd "$top_srcdir" && pwd)/skeletons
d=$(pwd)/.tmp.check-1610.$$
trap 'rm -rf "$d"' EXIT
mkdir "$d" || exit 99
cd "$d" || exit 99
fail=0

header='M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
CL ::= CLASS { &id INTEGER UNIQUE, &T OPTIONAL } WITH SYNTAX { ID &id [TYPE &T] }'

# run <name> <body>: m.asn1 in its own directory
module() {
	mkdir "$d/$1" || exit 99
	cd "$d/$1" || exit 99
	printf '%s\n%s\nEND\n' "$header" "$2" > m.asn1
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
S ::= SEQUENCE { l SEQUENCE OF c CHOICE { z TT } }
A ::= [APPLICATION 1] TT
LIST
}

for type in "EMBEDDED PDV" "CHARACTER STRING" "INSTANCE OF TYPE-IDENTIFIER" EXTERNAL; do
	name=${type% TYPE-IDENTIFIER}
	n=0
	bodies >"$d/bodies"
	while IFS= read -r body; do
		n=$((n + 1))
		dir="$(printf %s "$name" | tr ' ' _)-$n"
		module "$dir" "$(printf %s "$body" | sed "s/TT/$type/g")"
		"$asn1c" -S "$skel" -E -F m.asn1 >e.log 2>&1 || {
			echo "$dir: -E -F failed"; fail=1; }
		if [ "$name" != "INSTANCE OF" ]; then
			"$asn1c" -S "$skel" -D . m.asn1 >log 2>&1 || {
				echo "$dir: refused"; fail=1; }
			"$asn1c" -S "$skel" -P m.asn1 >p.log 2>&1 || {
				echo "$dir: -P refused"; fail=1; }
		else
			for mode in C P; do
				opt="-D ."
				[ $mode = P ] && opt=-P
				"$asn1c" -S "$skel" $opt m.asn1 >out.log 2>err.log
				rc=$?
				if [ $rc != 70 ]; then
					echo "$dir $mode: exit $rc"; fail=1
				fi
				if [ "$(grep -c "FATAL: $name .*line [0-9]\|FATAL: $name at line" err.log)" != 1 ]; then
					echo "$dir $mode: message"; cat err.log; fail=1
				fi
				if [ "$(ls | grep -c '\.[ch]$')" != 0 ]; then
					echo "$dir $mode: output written"; fail=1
				fi
			done
			"$asn1c" -S "$skel" -D . -no-gen-PER -no-gen-OER \
				m.asn1 >log 2>&1 || {
				echo "$dir: refused without PER and OER"; fail=1; }
		fi
		cd "$d" || exit 99
	done <"$d/bodies"
done

# A type that is only in an unused object set or template makes no code
module unused "Set CL ::= { {ID 1 TYPE EMBEDDED PDV} }
P{X} ::= SEQUENCE { a X, b CHARACTER STRING }
T ::= BOOLEAN"
"$asn1c" -S "$skel" -D . m.asn1 >log 2>&1 || { echo "unused: refused"; fail=1; }

# DEFAULT of an EXTERNAL has no comparison
module default 'E ::= EXTERNAL
S ::= SEQUENCE { a E DEFAULT { identification presentation-context-id : 1, data-value '"'"'00'"'"'H } }'
"$asn1c" -S "$skel" -D . m.asn1 >log 2>&1
[ $? = 70 ] || { echo "default: not refused"; fail=1; }
grep -q 'FATAL: DEFAULT of an EXTERNAL is not supported: "S" at line' log || {
	echo "default: message"; cat log; fail=1; }

# The names the skeleton uses are not those of the module
module clash 'External ::= INTEGER
EXTERNAL-type ::= BOOLEAN
S ::= SEQUENCE { encoding External, external EXTERNAL-type, e EXTERNAL }'
"$asn1c" -S "$skel" -D . -fcompound-names m.asn1 >log 2>&1 || {
	echo "clash: refused"; fail=1; }
if [ -n "$(ls | tr A-Z a-z | sort | uniq -d)" ]; then
	echo "clash: file names equal without case"; fail=1
fi
[ -f EXTERNAL_type.h ] || { echo "clash: no EXTERNAL_type.h"; fail=1; }

exit $fail
