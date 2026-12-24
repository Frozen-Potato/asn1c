#!/bin/sh
# EMBEDDED PDV and CHARACTER STRING (KNOWN-ISSUES rows 558, 581):
# the predefined form (X.691 28.1, 31.1, X.696 25.1, 28.1) is generated, but
# where it cannot be it is refused when PER or OER is generated and only then
# (check-1741.sh has more of these); DEFAULT is refused, -Fgo takes the general and predefined forms; and
# WITH COMPONENTS of EXTERNAL and of these two is checked against the
# associated types of X.680 36.5, 37.5 and 44.5.
set -u
top_builddir=${top_builddir:-../..}
top_srcdir=${top_srcdir:-../..}
asn1c=$(cd "$top_builddir" && pwd)/asn1c/asn1c
skel=$(cd "$top_srcdir" && pwd)/skeletons
d=$(pwd)/.tmp.check-1692.$$
trap 'rm -rf "$d"' EXIT
mkdir "$d" || exit 99
cd "$d" || exit 99
fail=0
n=0

# module <body>: m.asn1 in a directory of its own
module() {
	n=$((n + 1))
	mkdir "$d/$n" || exit 99
	cd "$d/$n" || exit 99
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\nEND\n' "$1" > m.asn1
}

F='identification (WITH COMPONENTS {fixed})'
P="B ::= EMBEDDED PDV (WITH COMPONENTS {..., $F})"
CL='CL ::= CLASS { &id INTEGER UNIQUE, &T } WITH SYNTAX { &T ID &id }'
OPEN='S ::= SEQUENCE { id CL.&id({Set}), v CL.&T({Set}{@id}) }'

# Refused with PER or OER (exit 70, nothing written); generated without both
predefined() {
	module "$1"
	"$asn1c" -S "$skel" -D . m.asn1 >log 2>&1
	rc=$?
	[ $rc = 70 ] || { echo "$n: exit $rc: $1"; fail=1; }
	[ "$(grep -c 'FATAL: .* with a predefined identification (X.691' log)" = 1 ] \
		|| { echo "$n: message: $1"; cat log; fail=1; }
	[ "$(ls | grep -c '\.[ch]$')" = 0 ] || { echo "$n: output written"; fail=1; }
	"$asn1c" -S "$skel" -P -no-gen-PER m.asn1 >log 2>&1
	[ $? = 70 ] || { echo "$n: accepted with OER: $1"; fail=1; }
	"$asn1c" -S "$skel" -D . -no-gen-PER -no-gen-OER m.asn1 >log 2>&1 \
		|| { echo "$n: refused without PER and OER: $1"; cat log; fail=1; }
	"$asn1c" -S "$skel" -E -F m.asn1 >log 2>&1 \
		|| { echo "$n: -E -F failed: $1"; fail=1; }
}

# The predefined form, generated with its own PER and OER operations
supported() {
	module "$1"
	"$asn1c" -S "$skel" -D . m.asn1 >log 2>&1 \
		|| { echo "$n: refused: $1"; cat log; fail=1; }
	grep -l 'asn_OP_PDV_predefined,' *.c | grep -q -v '^PDV_predefined' \
		|| { echo "$n: no predefined descriptor: $1"; fail=1; }
}

# Encodings are those of the general case: generated
general() {
	module "$1"
	"$asn1c" -S "$skel" -D . m.asn1 >log 2>&1 \
		|| { echo "$n: refused: $1"; cat log; fail=1; }
}

supported "T ::= EMBEDDED PDV (WITH COMPONENTS {..., $F})"
supported "T ::= CHARACTER STRING (WITH COMPONENTS {..., identification (WITH COMPONENTS {..., fixed PRESENT})})"
supported "T ::= EMBEDDED PDV (WITH COMPONENTS {..., identification (fixed : NULL)})"
supported "T ::= CHARACTER STRING (WITH COMPONENTS {..., identification (WITH COMPONENTS {..., syntaxes ABSENT, syntax ABSENT, presentation-context-id ABSENT, context-negotiation ABSENT, transfer-syntax ABSENT})})"
supported "oa OBJECT IDENTIFIER ::= {1 2 3}
T ::= EMBEDDED PDV (WITH COMPONENTS {..., identification (WITH COMPONENTS {syntaxes (WITH COMPONENTS {abstract (oa), transfer ({2 1 1})})})})"
predefined "T ::= EMBEDDED PDV (WITH COMPONENTS {..., identification (WITH COMPONENTS {..., syntaxes ({abstract {1 2 3}, transfer {2 1 1}})})})"
supported "B ::= EMBEDDED PDV (WITH COMPONENTS {..., identification (WITH COMPONENTS {syntaxes (WITH COMPONENTS {..., abstract ({1 2})})})})
T ::= B (WITH COMPONENTS {..., identification (WITH COMPONENTS {..., syntaxes (WITH COMPONENTS {..., transfer ({1 3})})})})"
supported "$P
T ::= B"
supported "$P
S ::= SEQUENCE { m B OPTIONAL }"
supported "S ::= SEQUENCE OF CHARACTER STRING (WITH COMPONENTS {..., $F})"
supported "S ::= CHOICE { a NULL, ..., b EMBEDDED PDV (WITH COMPONENTS {..., $F}) }"
supported "$P
P{X} ::= SEQUENCE { x X }
T ::= P{B}"
supported "G{OBJECT IDENTIFIER:o} ::= EMBEDDED PDV (WITH COMPONENTS {..., identification (WITH COMPONENTS {syntaxes (WITH COMPONENTS {abstract (o), transfer (o)})})})
T ::= G{ {1 2} }"
predefined "B ::= SEQUENCE { m SEQUENCE { n CHARACTER STRING } }
T ::= B (WITH COMPONENTS {..., m (WITH COMPONENTS {..., n (WITH COMPONENTS {..., $F})})})"
predefined "B ::= SEQUENCE { a NULL, ..., [[ m EMBEDDED PDV ]] }
T ::= B (WITH COMPONENTS {..., m (WITH COMPONENTS {..., $F})})"
predefined "T ::= SEQUENCE (WITH COMPONENT (WITH COMPONENTS {..., $F})) OF EMBEDDED PDV"
supported "$P
T ::= EMBEDDED PDV (B)"
supported "T ::= EMBEDDED PDV (WITH COMPONENTS {..., $F} ^ WITH COMPONENTS {..., data-value (SIZE(1))})"
supported "T ::= EMBEDDED PDV (WITH COMPONENTS {..., $F} EXCEPT WITH COMPONENTS {..., data-value (SIZE(1))})"
supported "$CL
Set CL ::= { {EMBEDDED PDV (WITH COMPONENTS {..., $F}) ID 1} }
$OPEN"

general "T ::= EMBEDDED PDV (WITH COMPONENTS {..., identification (WITH COMPONENTS {..., fixed})})"
general "T ::= EMBEDDED PDV (WITH COMPONENTS {..., identification (WITH COMPONENTS {fixed, syntax})})"
general "T ::= EMBEDDED PDV (WITH COMPONENTS {..., identification (WITH COMPONENTS {syntaxes})})"
general "T ::= EMBEDDED PDV (WITH COMPONENTS {..., identification (WITH COMPONENTS {syntaxes (WITH COMPONENTS {abstract ({1 2}), transfer})})})"
general "T ::= EMBEDDED PDV (WITH COMPONENTS {..., identification (WITH COMPONENTS {syntaxes (WITH COMPONENTS {abstract ({1 2} | {1 4}), transfer ({1 3})})})})"
general "T ::= CHARACTER STRING (WITH COMPONENTS {..., identification (WITH COMPONENTS {syntax ({1 2})}), string-value (SIZE(1..4))})"
general "T ::= EMBEDDED PDV (WITH COMPONENTS {..., $F} | WITH COMPONENTS {..., data-value (SIZE(1))})"
general "T ::= EMBEDDED PDV (ALL EXCEPT WITH COMPONENTS {..., $F})"
general "T ::= EMBEDDED PDV (WITH COMPONENTS {..., data-value (SIZE(1))} EXCEPT WITH COMPONENTS {..., $F})"

# DEFAULT has no comparison
for type in "EMBEDDED PDV" "CHARACTER STRING"; do
	module "E ::= $type
v E ::= { identification fixed : NULL, $([ "$type" = "EMBEDDED PDV" ] && echo data || echo string)-value '00'H }
S ::= SEQUENCE { a E DEFAULT v }"
	"$asn1c" -S "$skel" -D . m.asn1 >log 2>&1
	[ $? = 70 ] || { echo "$n: DEFAULT of $type accepted"; fail=1; }
	grep -q "FATAL: DEFAULT of an* $type is not supported: \"S\" at line" log \
		|| { echo "$n: DEFAULT message"; cat log; fail=1; }
done

# -Fgo takes them, but INSTANCE OF without a table constraint (check-1851.sh)
for type in "EMBEDDED PDV" "CHARACTER STRING" EXTERNAL; do
	module "S ::= SEQUENCE { a $type }"
	"$asn1c" -S "$skel" -Fgo=gen m.asn1 >log 2>&1 \
		|| { echo "$n: -Fgo refused $type"; cat log; fail=1; }
done
module "S ::= SEQUENCE { a INSTANCE OF TYPE-IDENTIFIER }"
"$asn1c" -S "$skel" -Fgo=gen m.asn1 >log 2>&1
[ $? = 70 ] || { echo "$n: -Fgo accepted INSTANCE OF"; fail=1; }
grep -q "asn1cgo: " log || { echo "$n: -Fgo message"; cat log; fail=1; }

# fixer <exit code> <body>: -E -F, the C generator not reached
fixer() {
	module "$2"
	"$asn1c" -S "$skel" -E -F m.asn1 >log 2>&1
	rc=$?
	[ $rc = "$1" ] || { echo "$n: fixer exit $rc, not $1: $2"; cat log; fail=1; }
}

for type in "EMBEDDED PDV" "CHARACTER STRING" EXTERNAL; do
	data=data-value
	[ "$type" = "CHARACTER STRING" ] && data=string-value
	other=string-value
	[ "$type" = "CHARACTER STRING" ] && other=data-value
	for bad in 'nosuch ABSENT' "$other (SIZE(1))" "$data PRESENT" \
		'identification ABSENT' 'identification, identification' \
		'identification (WITH COMPONENTS {..., nosuch})' \
		'identification (WITH COMPONENTS {..., syntax OPTIONAL})' \
		'identification (WITH COMPONENTS {..., syntax PRESENT, fixed PRESENT})' \
		'identification (WITH COMPONENTS {..., syntaxes (WITH COMPONENTS {transfer, abstract})})' \
		'identification (WITH COMPONENTS {..., syntaxes (WITH COMPONENTS {..., abstract PRESENT})})' \
		'identification (WITH COMPONENT (SIZE(1)))'; do
		fixer 65 "T ::= $type (WITH COMPONENTS {..., $bad})"
		fixer 65 "S ::= SEQUENCE { p $type }
T ::= S (WITH COMPONENTS {..., p (WITH COMPONENTS {..., $bad})})"
	done
	fixer 65 "T ::= $type (WITH COMPONENTS {$data, identification})"
	fixer 65 "T ::= $type (WITH COMPONENT (SIZE(1)))"
	for good in "$data (SIZE(1..2))" 'data-value-descriptor ABSENT' \
		'identification (WITH COMPONENTS {syntax})' \
		'identification (WITH COMPONENTS {..., context-negotiation (WITH COMPONENTS {..., presentation-context-id (0..10)})})'; do
		fixer 0 "T ::= $type (WITH COMPONENTS {..., $good})"
	done
	# A value reference of the module, which -E -F keeps
	fixer 0 "oa OBJECT IDENTIFIER ::= {1 2 3}
T ::= $type (WITH COMPONENTS {..., identification (WITH COMPONENTS {..., syntax (oa)})})"
	grep -q 'syntax (oa)' log || { echo "$n: value rewritten"; fail=1; }
	fixer 65 "lo INTEGER ::= 5
hi INTEGER ::= 3
T ::= $type (WITH COMPONENTS {identification (WITH COMPONENTS {presentation-context-id (lo..hi)}), $data})"
done

# ABSENT in the associated type: EXTERNAL has no syntaxes, transfer-syntax
# or fixed; EMBEDDED PDV and CHARACTER STRING have no descriptor
for alt in syntaxes transfer-syntax fixed; do
	fixer 65 "T ::= EXTERNAL (WITH COMPONENTS {..., identification (WITH COMPONENTS {..., $alt PRESENT})})"
	fixer 0 "T ::= EMBEDDED PDV (WITH COMPONENTS {..., identification (WITH COMPONENTS {..., $alt PRESENT})})"
done
fixer 65 "T ::= EMBEDDED PDV (WITH COMPONENTS {..., data-value-descriptor PRESENT})"
fixer 65 "T ::= CHARACTER STRING (WITH COMPONENTS {..., data-value-descriptor PRESENT})"
fixer 0 "T ::= EXTERNAL (WITH COMPONENTS {..., data-value-descriptor PRESENT})"
fixer 0 "T ::= EMBEDDED PDV (WITH COMPONENTS {..., data-value-descriptor PRESENT} | WITH COMPONENTS {..., data-value (SIZE(1))})"
fixer 0 "S ::= SEQUENCE { p EXTERNAL OPTIONAL }
T ::= S (WITH COMPONENTS {..., p (WITH COMPONENTS {..., identification (WITH COMPONENTS {..., fixed PRESENT})})})"

exit $fail
