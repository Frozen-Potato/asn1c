#!/bin/sh
# EMBEDDED PDV and CHARACTER STRING (KNOWN-ISSUES row 558): which inner type
# constraints give the predefined case in PER and OER (generated), which give
# the general case, and which are refused because the case cannot be
# generated or decided (X.691 10.3.15, 10.3.19-10.3.21, 28.1, 31.1; X.696
# 8.2, 25.1, 28.1).  An extensible constraint and a partial constraint of
# syntaxes to one value, which leaves the other alternatives, are refused.
set -u
top_builddir=${top_builddir:-../..}
top_srcdir=${top_srcdir:-../..}
asn1c=$(cd "$top_builddir" && pwd)/asn1c/asn1c
skel=$(cd "$top_srcdir" && pwd)/skeletons
d=$(pwd)/.tmp.check-1741.$$
trap 'rm -rf "$d"' EXIT
mkdir "$d" || exit 99
cd "$d" || exit 99
fail=0
n=0

module() {
	n=$((n + 1))
	mkdir "$d/$n" || exit 99
	cd "$d/$n" || exit 99
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\noa OBJECT IDENTIFIER ::= {1 2 3}\n%s\nEND\n' "$1" > m.asn1
}

# How many generated descriptors have the predefined operations
descriptors() {
	cat ./*.c | grep -v '^asn_TYPE_operation_t' \
		| grep -c '&asn_OP_PDV_predefined,'
}

# gen <options>: exit code of the generator
gen() {
	"$asn1c" -S "$skel" -D . "$@" m.asn1 >log 2>&1
}

# predefined <descriptors> <module body>
predefined() {
	module "$2"
	gen || { echo "$n: refused: $2"; cat log; fail=1; }
	[ "$(descriptors)" = "$1" ] \
		|| { echo "$n: $(descriptors) descriptors, not $1: $2"; fail=1; }
}

general() {
	module "$1"
	gen || { echo "$n: refused: $1"; cat log; fail=1; }
	[ "$(descriptors)" = 0 ] || { echo "$n: predefined: $1"; fail=1; }
}

refused() {
	module "$1"
	gen
	rc=$?
	[ $rc = 70 ] || { echo "$n: exit $rc: $1"; fail=1; }
	grep -q 'FATAL: .* with a predefined identification (X.691' log \
		|| { echo "$n: message: $1"; cat log; fail=1; }
	[ "$(ls | grep -c '\.[ch]$')" = 0 ] || { echo "$n: output written"; fail=1; }
	gen -no-gen-PER -no-gen-OER \
		|| { echo "$n: refused without PER and OER: $1"; cat log; fail=1; }
}

W='WITH COMPONENTS {..., identification'
F="$W (WITH COMPONENTS {fixed})}"
V='syntaxes ({abstract {1 2 3}, transfer {2 1 1}})'
A='syntaxes (WITH COMPONENTS {abstract (oa), transfer (oa)})'
T="T ::= EMBEDDED PDV ($W"

# One alternative alone, with its values known
predefined 1 "$T (WITH COMPONENTS {$V})})"
predefined 1 "$T (WITH COMPONENTS {..., $V PRESENT})})"
predefined 1 "$T (WITH COMPONENTS {..., $V, syntax ABSENT, presentation-context-id ABSENT, context-negotiation ABSENT, transfer-syntax ABSENT, fixed ABSENT})})"
predefined 1 "$T (syntaxes : {abstract oa, transfer {2 1 1}})})"
predefined 1 "vs Syn ::= {abstract oa, transfer oa}
Syn ::= SEQUENCE {abstract OBJECT IDENTIFIER, transfer OBJECT IDENTIFIER}
$T (WITH COMPONENTS {syntaxes (vs)})})"
# Equal values are one value
predefined 1 "$T (WITH COMPONENTS {syntaxes (WITH COMPONENTS {abstract (oa | {1 2 3}), transfer (oa)})})})"
predefined 1 "$T (WITH COMPONENTS {$A})} | WITH COMPONENTS {..., identification (WITH COMPONENTS {syntaxes (WITH COMPONENTS {abstract ({1 2 3}), transfer ({1 2 3})})})})"
# A later constraint removes the extensibility (X.680 50.8)
predefined 1 "$T (WITH COMPONENTS {fixed})}, ...) (WITH COMPONENTS {..., data-value (SIZE(1))})"
# Every component whose own constraint makes it predefined
predefined 6 "S ::= SEQUENCE {
	a EMBEDDED PDV ($F),
	b [1] EXPLICIT CHARACTER STRING ($F) OPTIONAL,
	c SEQUENCE OF EMBEDDED PDV ($F),
	d CHOICE { x CHARACTER STRING ($F), y NULL },
	...,
	e EMBEDDED PDV ($F) OPTIONAL,
	[[ f CHARACTER STRING ($F) ]] }"
# A component predefined by itself, constrained from outside only in data
predefined 1 "B ::= SEQUENCE { m EMBEDDED PDV ($F) }
T ::= B (WITH COMPONENTS {..., m (WITH COMPONENTS {..., data-value (SIZE(1))})})"

# The values differ: the union fixes neither
general "$T (WITH COMPONENTS {$A})} | WITH COMPONENTS {..., identification (WITH COMPONENTS {syntaxes (WITH COMPONENTS {abstract ({1 2 4}), transfer (oa)})})})"
general "$T (WITH COMPONENTS {..., syntaxes PRESENT})})"

# A partial constraint of syntaxes to one value
refused "$T (WITH COMPONENTS {..., $V})})"
# fixed or one value of syntaxes: two alternatives
refused "$T (WITH COMPONENTS {fixed})} | WITH COMPONENTS {..., identification (WITH COMPONENTS {$V})})"
refused "$T (WITH COMPONENTS {fixed, syntaxes ({abstract {1 2 3}, transfer {2 1 1}})})})"
# Through WITH COMPONENTS of an outer type
refused "B ::= SEQUENCE { m EMBEDDED PDV }
T ::= B (WITH COMPONENTS {..., m ($F)})"
refused "B ::= SEQUENCE { m EMBEDDED PDV ($W (WITH COMPONENTS {syntaxes (WITH COMPONENTS {..., abstract (oa)})})}) }
T ::= B (WITH COMPONENTS {..., m ($W (WITH COMPONENTS {syntaxes (WITH COMPONENTS {..., transfer (oa)})})})})"

# An extensible constraint: refused with PER, not OER-visible (X.696 8.2.2 g)
module "$T (WITH COMPONENTS {fixed})}, ...)"
gen; [ $? = 70 ] || { echo "$n: extensible accepted"; fail=1; }
gen -no-gen-OER; [ $? = 70 ] || { echo "$n: extensible, PER"; fail=1; }
gen -no-gen-PER || { echo "$n: extensible, OER only"; cat log; fail=1; }
[ "$(descriptors)" = 0 ] || { echo "$n: extensible is visible to OER"; fail=1; }

# One codec alone, and none
module "T ::= EMBEDDED PDV ($F)"
gen -no-gen-PER || { echo "$n: OER only"; cat log; fail=1; }
[ "$(descriptors)" = 1 ] || { echo "$n: OER only: general"; fail=1; }
module "T ::= EMBEDDED PDV ($F)"
gen -no-gen-OER || { echo "$n: PER only"; cat log; fail=1; }
[ "$(descriptors)" = 1 ] || { echo "$n: PER only: general"; fail=1; }
module "T ::= EMBEDDED PDV ($F)"
gen -no-gen-PER -no-gen-OER || { echo "$n: no PER, OER"; cat log; fail=1; }
[ "$(descriptors)" = 0 ] || { echo "$n: predefined without PER, OER"; fail=1; }

exit $fail
