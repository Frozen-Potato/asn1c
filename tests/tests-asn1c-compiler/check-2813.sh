#!/bin/sh

# X.681 15: information from objects through object and object set fields.
# What Table 1 does not permit, and objects which are taken from themselves,
# are refused with the clause.

top_builddir="${top_builddir:-../..}"
top_srcdir="${top_srcdir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2813.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

module() {
    cat >"$tmp/m.asn1" <<EOM
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
ERR ::= CLASS { &code INTEGER UNIQUE, &Par OPTIONAL }
    WITH SYNTAX { CODE &code [PAR &Par] }
OP ::= CLASS { &id INTEGER UNIQUE, &err ERR OPTIONAL, &Errs ERR OPTIONAL,
    &Linked OP OPTIONAL }
    WITH SYNTAX { ID &id [ERR &err] [ERRS &Errs] [LINKED &Linked] }
e1 ERR ::= { CODE 1 PAR BOOLEAN }
o1 OP ::= { ID 1 ERR e1 ERRS {e1} }
Ops OP ::= { o1 }
$1
END
EOM
}

# $1: the clause, $2: the assignments, which asn1c refuses
refuse() {
    module "$2"
    "$asn1c" -S "$skel" -E -F "$tmp/m.asn1" >/dev/null 2>"$tmp/err"
    if [ $? -ne 65 ] || ! grep -q "$1" "$tmp/err"; then
        echo "FAIL: $2"
        head -3 "$tmp/err"
        fail=1
    fi
}

accept() {
    module "$1"
    if ! "$asn1c" -S "$skel" -E -F "$tmp/m.asn1" >"$tmp/out" 2>"$tmp/err" \
        || ! "$asn1c" -S "$skel" -E -F "$tmp/out" >/dev/null 2>"$tmp/err"; then
        echo "FAIL: $1"
        head -3 "$tmp/err"
        fail=1
    fi
}

refuse 'X\.681 15\.5' 'T ::= SEQUENCE { a Ops.&Errs.&Par }'
refuse 'X\.681 15\.5' 'T ::= INTEGER (Ops.&Errs)'
refuse 'X\.681 15\.5' 'T ::= SEQUENCE { a o1.&Errs.&Par }'
refuse 'X\.681 15\.4' 'S ERR ::= { o1.&nope } T ::= ERR.&code ({S})'
refuse 'X\.681 15\.13' 'o2 OP ::= { ID 2 } T ::= ERR.&code ({o2.&err})'
refuse 'X\.681 15\.12' 'o2 OP ::= { ID 2 } S ERR ::= { o2.&Errs }
    T ::= ERR.&code ({S})'
refuse 'X\.681 12\.10' 'S ERR ::= { Ops.&Linked } T ::= ERR.&code ({S})'
refuse 'X\.681 12\.10' 'Ps{OP:X} ERR ::= { X } T ::= ERR.&code ({Ps{{Ops}}})'
refuse 'X\.681 11\.2' 'x ERR ::= x.&err T ::= ERR.&code ({x})'
refuse 'X\.681 1[12]\.2' 'x ERR ::= y y ERR ::= x T ::= ERR.&code ({x})'
refuse 'X\.681 12\.2' 'S ERR ::= { S.&Errs } T ::= ERR.&code ({S})'
refuse 'X\.681 12\.2' 'A OP ::= { B.&Linked } B OP ::= { A.&Linked | o1 }
    T ::= OP.&id ({A})'
refuse 'X\.681 11\.2' 'a OP ::= { ID 2 LINKED {b.&Linked} }
    b OP ::= { ID 3 LINKED {a.&Linked} } S OP ::= { a.&Linked }
    T ::= OP.&id ({S})'
refuse 'X\.681 9\.10' 'D ::= CLASS { &err ERR DEFAULT nope } d D ::= { }'

accept 'x ERR ::= y.&err y OP ::= { ID 2 ERR z } z ERR ::= e1
    T ::= ERR.&code ({x})'
accept 'D ::= CLASS { &id INTEGER, &err ERR DEFAULT e1 }
    d D ::= { &id 1 } T ::= ERR.&code ({d.&err})'

# a chain of 40 sets, each written before the one which it takes from
chain='S OP ::= { S40 }'
k=40
while [ $k -gt 1 ]; do
    chain="$chain
S$k OP ::= { S$((k - 1)).&Linked | o$k }
o$k OP ::= { ID $k LINKED {o$((k - 1))} }"
    k=$((k - 1))
done
accept "$chain
S1 OP ::= { o1 } T ::= OP.&id ({S})"


# Objects which differ only in what their link fields lead to are different
# objects (X.681 13.4; 12.3, 12.10)
links='N ::= CLASS { &id INTEGER, &v INTEGER } WITH SYNTAX { ID &id V &v }
C ::= CLASS { &k INTEGER, &Many N OPTIONAL } WITH SYNTAX { K &k [MANY &Many] }
x N ::= { ID 1 V 10 }
y N ::= { ID 2 V 11 }
m1 C ::= { K 7 MANY {x} }
m2 C ::= { K 7 MANY {y} }
m3 C ::= { K 7 MANY {x | x} }'

# $1: the values of the numbers left, $2: the object set
left() {
    module "$links
S C ::= { $2 }
R N ::= { S.&Many }
V ::= SEQUENCE { a N.&v ({R}) }"
    rm -rf "$tmp/c" && mkdir "$tmp/c"
    got=$(cd "$tmp/c" && "$asn1c" -S "$skel" "$tmp/m.asn1" >/dev/null 2>&1 \
        && sed -n 's/^static const asn_int_t asn_VAL_.* = \([0-9]*\);.*/\1/p' \
            V.c | tr '\n' ' ')
    if [ "$got" != "$1" ]; then
        echo "FAIL: $2: '$got', not '$1'"
        fail=1
    fi
}

left "2 11 " "(m1 | m2) EXCEPT m1"
left "2 11 " "(m1 | m2) ^ m2"
left "1 10 " "m1 EXCEPT m2"
left "" "m1 EXCEPT m3, ..."

# columns through two link fields take both settings from one object
module "N ::= CLASS { &id INTEGER, &v INTEGER } WITH SYNTAX { ID &id V &v }
C ::= CLASS { &k INTEGER, &a N, &b N } WITH SYNTAX { K &k A &a B &b }
x N ::= { ID 1 V 10 }
y N ::= { ID 2 V 11 }
z N ::= { ID 1 V 20 }
w N ::= { ID 2 V 21 }
o2 C ::= { K 7 A x B z }
o3 C ::= { K 7 A y B w }
S C ::= { o2 | o3 }
V ::= SEQUENCE { k C.&k ({S}), a C.&a.&v ({S}{@k}), b C.&b.&v ({S}{@k}) }"
rm -rf "$tmp/c" && mkdir "$tmp/c"
got=$(cd "$tmp/c" && "$asn1c" -S "$skel" "$tmp/m.asn1" >/dev/null 2>&1 \
    && sed -n 's/^static const asn_int_t asn_VAL_.* = \([0-9]*\);.*/\1/p' \
        V.c | tr '\n' ' ')
if [ "$got" != "7 10 20 7 11 21 " ]; then
    echo "FAIL: columns through two links: '$got'"
    fail=1
fi

refuse "X.681 9.7" "U ::= CLASS { &k INTEGER UNIQUE, &Many ERR OPTIONAL }
    WITH SYNTAX { K &k [MANY &Many] }
e2 ERR ::= { CODE 2 }
u1 U ::= { K 7 MANY {e1} }
u2 U ::= { K 7 MANY {e2} }
US U ::= { u1 | u2 } T ::= U.&k ({US})"
accept "U ::= CLASS { &k INTEGER UNIQUE, &Many ERR OPTIONAL }
    WITH SYNTAX { K &k [MANY &Many] }
u1 U ::= { K 7 MANY {e1} }
u2 U ::= { K 7 MANY {e1 | e1} }
US U ::= { u1 | u2 } T ::= U.&k ({US})"


# ExternalObjectReference with a module name in capitals (X.680 14.6)
cat >"$tmp/m.asn1" <<EOM
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
IMPORTS NODE, b FROM MMM;
S NODE ::= { MMM.b.&next }
T ::= SEQUENCE { a NODE.&id ({S}), b INTEGER (MMM.b.&next.&id),
    c INTEGER (MMM.b.&id) }
END
MMM DEFINITIONS ::= BEGIN
NODE ::= CLASS { &id INTEGER UNIQUE, &next NODE OPTIONAL }
    WITH SYNTAX { ID &id [NEXT &next] }
a NODE ::= { ID 1 }
b NODE ::= { ID 2 NEXT a }
END
EOM
if ! "$asn1c" -S "$skel" -E -F "$tmp/m.asn1" >/dev/null 2>"$tmp/err"; then
    echo "FAIL: module name in capitals"
    head -3 "$tmp/err"
    fail=1
fi

exit $fail
