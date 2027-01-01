#!/bin/sh

# A name after a field which is no object or object set field is refused
# (X.681 9.14, 14.1), and what is not supported is said to be so.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2784.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0
n=0

# refused "assignment" "text of the message"
refused() {
	n=$((n + 1))
	mkdir "$tmp/$n"
	cat > "$tmp/$n/m.asn1" <<EOT
Module2784 DEFINITIONS AUTOMATIC TAGS ::= BEGIN
IN ::= CLASS { &x INTEGER } WITH SYNTAX { X &x }
OC ::= CLASS { &id INTEGER UNIQUE, &o IN, &Os IN OPTIONAL }
	WITH SYNTAX { ID &id O &o [OS &Os] }
obj OC ::= { ID 1 O { X 5 } OS { { X 6 } } }
S OC ::= { obj }
$1
END
EOT
	if (cd "$tmp/$n" && "$asn1c" -S "$skel" m.asn1 > log 2>&1); then
		echo "accepted: $1"
		fail=1
	elif ! grep -F "$2" "$tmp/$n/log" > /dev/null; then
		echo "no \"$2\" for: $1"
		grep FATAL "$tmp/$n/log"
		fail=1
	fi
}

refused 'T ::= OC.&id.&x' 'no object or object set field &id'
refused 'T ::= SEQUENCE { a OC.&id.&nosuch }' 'no object or object set field &id'
refused 'T ::= SEQUENCE { a OC.&id.&x ({S}) }' '(X.681 9.14, 14.1)'
refused 'T ::= OC.&o.&nosuch' 'has no field &nosuch (X.681 14.1)'
refused 'T ::= OC.&o' 'is not permitted as a type (X.681 14.5)'

# information from objects through object and object set fields (X.681 15)
for a in 'T ::= INTEGER (obj.&Os.&x)' 'T ::= SEQUENCE { a IN.&x ({S.&o}) }'; do
	n=$((n + 1))
	mkdir "$tmp/$n"
	cat > "$tmp/$n/m.asn1" <<EOT
Module2784 DEFINITIONS AUTOMATIC TAGS ::= BEGIN
IN ::= CLASS { &x INTEGER } WITH SYNTAX { X &x }
OC ::= CLASS { &id INTEGER UNIQUE, &o IN, &Os IN OPTIONAL }
	WITH SYNTAX { ID &id O &o [OS &Os] }
obj OC ::= { ID 1 O { X 5 } OS { { X 6 } } }
S OC ::= { obj }
$a
END
EOT
	if ! (cd "$tmp/$n" && "$asn1c" -S "$skel" m.asn1 > log 2>&1); then
		echo "refused: $a"
		grep FATAL "$tmp/$n/log"
		fail=1
	fi
done

exit $fail
