#!/bin/sh
# INSTANCE OF (X.681 Annex C, X.682 Annex A, KNOWN-ISSUES row 558): what is
# generated, what is refused and with which message, -E and -E -F.
set -u
top_builddir=${top_builddir:-../..}
top_srcdir=${top_srcdir:-../..}
asn1c=$(cd "$top_builddir" && pwd)/asn1c/asn1c
skel=$(cd "$top_srcdir" && pwd)/skeletons
d=$(pwd)/.tmp.check-1792.$$
trap 'rm -rf "$d"' EXIT
mkdir "$d" || exit 99
cd "$d" || exit 99
fail=0
n=0

tags='AUTOMATIC TAGS'
header='CL ::= TYPE-IDENTIFIER
Set CL ::= { {INTEGER IDENTIFIED BY {1 2 3}}, ... }'

module() {
	n=$((n + 1))
	mkdir "$d/$n" || exit 99
	cd "$d/$n" || exit 99
	printf 'M DEFINITIONS %s ::= BEGIN\n%s\n%s\nEND\n' "$tags" "$header" \
		"$1" > m.asn1
}

# run <exit code> <message or -> <body> [options]
run() {
	code=$1
	msg=$2
	module "$3"
	shift 3
	"$asn1c" -S "$skel" -D . -fcompound-names "$@" m.asn1 >log 2>&1
	rc=$?
	[ $rc = "$code" ] || {
		echo "$n: exit $rc, not $code: $(cat m.asn1)"; cat log; fail=1; }
	if [ "$msg" != - ]; then
		grep -q "FATAL: $msg" log || {
			echo "$n: message is not: $msg"; cat log; fail=1; }
	fi
}

ok() {
	run 0 - "$@"
}

t='INSTANCE OF CL ({Set})'
unc='INSTANCE OF without a table constraint is not supported with PER and OER'
a2='INSTANCE OF takes only a simple table constraint (X.682 A.2)'
ref='A table constraint on a reference to INSTANCE OF is not supported'
cls='INSTANCE OF BAD at line [0-9]*: the class is not TYPE-IDENTIFIER'

ok "S ::= SEQUENCE { a $t OPTIONAL }"
ok "S ::= SEQUENCE OF $t"
ok "S ::= SET OF $t"
ok "S ::= CHOICE { a [1] $t, b BOOLEAN }"
ok "S ::= SEQUENCE { a INTEGER, ..., b $t }"
ok "R ::= $t  S ::= SEQUENCE { a R, b R OPTIONAL }"
ok "P{X} ::= SEQUENCE { m X }  S ::= P{$t}"
ok "P{CL:Objects} ::= INSTANCE OF CL ({Objects})  S ::= P{{Set}}"
ok "CV ::= CLASS { &v $t }  S ::= SEQUENCE { a CV.&v }"
ok "Alias ::= CL  A2 ::= Alias  S ::= INSTANCE OF A2 ({Set})"
ok "OWN ::= CLASS { &id OBJECT IDENTIFIER UNIQUE, &Type }
Objects OWN ::= { {&Type BOOLEAN, &id {1 2}} }  S ::= INSTANCE OF OWN ({Objects})"
ok "S ::= INSTANCE OF CL ({Set}) (WITH COMPONENTS {..., type-id ({1 2 3})})"
ok "S ::= SEQUENCE { a INSTANCE OF CL }" -no-gen-PER -no-gen-OER

# The value without a table constraint: an ANY
run 70 "$unc" "S ::= INSTANCE OF CL"
run 70 "$unc" "S ::= SEQUENCE { a INSTANCE OF CL }" -no-gen-PER
run 70 "$unc" "S ::= SEQUENCE OF INSTANCE OF CL" -no-gen-OER
run 70 "$unc" "CV ::= CLASS { &v INSTANCE OF CL }  S ::= SEQUENCE { a CV.&v }"
run 70 "$unc" "Objects CL ::= { {INSTANCE OF CL IDENTIFIED BY {1 2}} }
S ::= SEQUENCE { id CL.&id ({Objects}), v CL.&Type ({Objects}{@id}) }"

# X.682 A.2: a simple table constraint only
run 70 "$a2" "S ::= SEQUENCE { x OBJECT IDENTIFIER, a INSTANCE OF CL ({Set}{@x}) }"
run 70 "$a2" "S ::= INSTANCE OF CL (CONSTRAINED BY {-- x --})"
run 70 "$a2" "S ::= INSTANCE OF CL ({Set}) (CONSTRAINED BY {-- x --})"
run 70 "$ref" "R ::= $t  S ::= SEQUENCE { a R ({Set}) }"

run 70 'DEFAULT of INSTANCE OF is not supported: "S" at line' \
	"S ::= SEQUENCE { a $t DEFAULT { type-id {1 2 3}, value INTEGER : 1 } }"
run 70 'DEFAULT of INSTANCE OF is not supported: "S" at line' \
	"R ::= $t  S ::= SEQUENCE { a R DEFAULT { type-id {1 2 3}, value INTEGER : 1 } }"

# The class (X.681 C.1, A.2), also for -E -F
for bad in 'CLASS { &id INTEGER UNIQUE, &Type }' \
	'CLASS { &id OBJECT IDENTIFIER, &Type }' \
	'CLASS { &id OBJECT IDENTIFIER UNIQUE, &Type OPTIONAL }' \
	'CLASS { &id OBJECT IDENTIFIER UNIQUE, &Type, &x INTEGER OPTIONAL }' \
	'CLASS { &code OBJECT IDENTIFIER UNIQUE, &Type }'; do
	run 65 "$cls" "BAD ::= $bad  S ::= SEQUENCE { a INSTANCE OF BAD }"
	run 65 "$cls" "BAD ::= $bad  S ::= SEQUENCE { a INSTANCE OF BAD }" -E -F
done

# Without automatic tagging from here
tags=

# Not a sequence type (X.680 25.5)
run 65 'COMPONENTS OF at line [0-9]* must reference a SEQUENCE type' \
	"R ::= $t  S ::= SEQUENCE { COMPONENTS OF R }"

# The tag UNIVERSAL 8 is that of EXTERNAL
for body in "S ::= CHOICE { a $t, b EXTERNAL }" \
	"S ::= SET { a $t, b $t }" \
	"S ::= SEQUENCE { a $t OPTIONAL, b EXTERNAL }"; do
	run 65 '.*has the same tag as component' "$body"
	run 65 '.*has the same tag as component' "$body" -E -F
done

tags='AUTOMATIC TAGS'

# WITH COMPONENTS is checked against the associated type, -E -F too
for body in "S ::= $t (WITH COMPONENTS {..., nosuch ABSENT})" \
	"S ::= INSTANCE OF CL (WITH COMPONENTS {..., nosuch ABSENT})" \
	"R ::= $t  S ::= SEQUENCE { a R (WITH COMPONENTS {..., nosuch ABSENT}) }" \
	"S ::= $t (WITH COMPONENTS {..., type-id ABSENT})"; do
	run 65 '.*WITH COMPONENTS' "$body"
	run 65 '.*WITH COMPONENTS' "$body" -E -F
done

# Go refuses it as before
module "S ::= SEQUENCE { a $t }"
"$asn1c" -S "$skel" -Fgo=gen m.asn1 >log 2>&1
[ $? = 70 ] || { echo "$n: -Fgo accepted"; fail=1; }
grep -q "asn1cgo: " log || { echo "$n: -Fgo message"; cat log; fail=1; }

# -E and -E -F keep the notation: no SEQUENCE is printed for it
module "S ::= SEQUENCE { a $t }"
for opt in "-E" "-E -F"; do
	"$asn1c" -S "$skel" $opt m.asn1 >log 2>&1 || {
		echo "$n: $opt failed"; cat log; fail=1; }
	if grep -q 'type-id' log; then
		echo "$n: $opt printed the associated type"; fail=1
	fi
done

exit $fail
