#!/bin/sh

# A DEFAULT "Type : Value" of an open type: what is refused and why, and what
# is accepted (X.680 25.12, X.682 10.6 a).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2793.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0
n=0

# module "object set" "assignments": sets $dir
module() {
	n=$((n + 1))
	dir="$tmp/$n"
	mkdir "$dir"
	imports=
	body="$2"
	case $body in IMPORTS*)
		imports=${body%%;*}';'
		body=${body#*;} ;;
	esac
	cat > "$dir/m.asn1" <<EOT
Module2793 DEFINITIONS AUTOMATIC TAGS ::= BEGIN
$imports
CL ::= CLASS { &id INTEGER UNIQUE, &T } WITH SYNTAX { ID &id TY &T }
S CL ::= $1
$body
END
Other2793 DEFINITIONS AUTOMATIC TAGS ::= BEGIN
C2 ::= CLASS { &T }
v C2.&T ::= INTEGER : 4
END
EOT
}

# refused "object set" "assignments" "text of the message"
refused() {
	module "$1" "$2"
	if (cd "$dir" && "$asn1c" -S "$skel" -fcompound-names m.asn1 > log 2>&1); then
		echo "accepted: $2"
		fail=1
	elif ! grep -F "$3" "$dir/log" > /dev/null; then
		echo "no \"$3\" for: $2"
		grep FATAL "$dir/log"
		fail=1
	fi
}

accepted() {
	module "$1" "$2"
	if ! (cd "$dir" && "$asn1c" -S "$skel" -fcompound-names m.asn1 > log 2>&1); then
		echo "refused: $2"
		grep FATAL "$dir/log"
		fail=1
	fi
}

set='{ {ID 1 TY INTEGER} | {ID 2 TY BOOLEAN}, ... }'
member='a CL.&T({S}{@id}) DEFAULT INTEGER : 5'
limit='a limit of asn1c, not an error of the module'

# X.682 10.6 a: a closed set which gives no type with this value
refused '{ {ID 2 TY BOOLEAN} }' \
	"T ::= SEQUENCE { id CL.&id({S}), $member }" '(X.682 10.6 a)'
refused '{ {ID 1 TY INTEGER (10..20)} }' \
	"T ::= SEQUENCE { id CL.&id({S}), $member }" '(X.682 10.6 a)'
# an extensible set may get such a type
accepted '{ {ID 2 TY BOOLEAN}, ... }' \
	"T ::= SEQUENCE { id CL.&id({S}), $member }"
accepted '{ {ID 1 TY INTEGER (10..20)}, ... }' \
	"T ::= SEQUENCE { id CL.&id({S}), $member }"

# the identifier out of the type which holds the open type
refused "$set" \
	"T ::= SET { id CL.&id({S}), in SEQUENCE { $member } }" "$limit"
refused "$set" \
	"T ::= SEQUENCE { id CL.&id({S}), in CHOICE { x SEQUENCE { $member } } }" \
	"$limit"
refused "$set" \
	"T ::= SEQUENCE { id CL.&id({S}), in SEQUENCE OF SEQUENCE { $member } }" \
	"$limit"
accepted "$set" \
	"T ::= SEQUENCE { id CL.&id({S}), m SEQUENCE { in SEQUENCE { $member } } }"
accepted "$set" "T ::= SET { id CL.&id({S}), $member }"

# the value of another module, defined for another class
accepted "$set" "IMPORTS v FROM Other2793;
T ::= SEQUENCE { id CL.&id({S}), a CL.&T({S}{@id}) DEFAULT v }"

# X.682 10.6 a without a component relation
refused '{ {ID 2 TY BOOLEAN} }' \
	'T ::= SEQUENCE { a CL.&T({S}) DEFAULT INTEGER : 5 }' '(X.682 10.6 a)'
refused '{ {ID 1 TY INTEGER (10..20)} }' \
	'T ::= SEQUENCE { a CL.&T({S}) DEFAULT INTEGER : 5 }' '(X.682 10.6 a)'
accepted '{ {ID 1 TY INTEGER (10..20)} }' \
	'T ::= SEQUENCE { a CL.&T({S}) DEFAULT INTEGER : 15 }'
accepted '{ {ID 2 TY BOOLEAN}, ... }' \
	'T ::= SEQUENCE { a CL.&T({S}) DEFAULT INTEGER : 5 }'

# X.681 14.8: the value is one of the type written with it, whatever the rows
bad='DEFAULT SEQUENCE {x INTEGER, y BOOLEAN} : {y TRUE}'
refused "$set" "T ::= SEQUENCE { id CL.&id({S}), a CL.&T({S}{@id}) $bad }" \
	'the required member `x` is not given'
refused "$set" "T ::= SEQUENCE { a CL.&T $bad }" \
	'the required member `x` is not given'
# COMPONENTS OF in the written type: nothing can be told
accepted '{ {ID 2 TY BOOLEAN} }' \
	'B ::= SEQUENCE { x INTEGER }
T ::= SEQUENCE { a CL.&T({S}) DEFAULT SEQUENCE {COMPONENTS OF B} : {x 1} }'

# the first member tells the decoders that there is something to fill in,
# through a [[ ]] group too; other types are left alone
module "$set" "T ::= SEQUENCE { id CL.&id({S}), ...,
	[[ a CL.&T({S}{@id}) DEFAULT INTEGER : 5 ]] }
U ::= SEQUENCE { id INTEGER, b INTEGER DEFAULT 5 }"
(cd "$dir" && "$asn1c" -S "$skel" -fcompound-names m.asn1 > log 2>&1)
# T and the group
if [ "$(grep -c 'ATF_OPEN_DEFAULTS' "$dir/T.c")" != 2 ] \
	|| grep 'ATF_OPEN_DEFAULTS' "$dir/U.c" > /dev/null; then
	echo "ATF_OPEN_DEFAULTS is not where it belongs"
	fail=1
fi

# Go: accepted too
module "$set" "T ::= SEQUENCE { id CL.&id({S}), $member }"
if ! (mkdir "$dir/c" && cd "$dir" && "$asn1c" -S "$skel" -fcompound-names -D c -Fgo=gen2793 m.asn1 > log 2>&1); then
	echo "-Fgo refused"
	grep asn1cgo "$dir/log"
	fail=1
fi

exit $fail
