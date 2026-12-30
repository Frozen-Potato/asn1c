#!/bin/sh

# The setting of a value set field is a value set with one value or more
# (X.681 11.7 c, X.680 16.7, 50.1); any other text was accepted with a
# warning or with no message.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2632.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

compile() {
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\n%s\nEND\n' \
		"$pre" "$1" >"$tmp/m.asn1"
	"$asn1c" -S "$skel" -E -F "$tmp/m.asn1" >/dev/null 2>"$tmp/err"
}
# refused CAUSE ASSIGNMENTS
refused() {
	if compile "$2"; then
		echo "accepted: $2"; fail=1
	elif ! grep -q "$1" "$tmp/err"; then
		echo "cause not said: $2"; head -3 "$tmp/err"; fail=1
	fi
}
accepted() {
	compile "$1" || { echo "refused: $1"; head -3 "$tmp/err"; fail=1; }
}
pre='CL ::= CLASS { &id INTEGER UNIQUE, &V INTEGER } WITH SYNTAX { ID &id V &V }
iv INTEGER ::= 3
IVS INTEGER ::= {1 | 2}'

s() { echo "S CL ::= { {ID 1 V $1} }"; }
cause="not a value set"
refused "$cause" "$(s '{ALL ALL 5}')"
refused "$cause" "$(s '{1 EXCEPT}')"
refused "$cause" "$(s '{1 ^ ^ 2}')"
refused "$cause" "$(s '{(1|2}')"
refused "$cause" "$(s '{1..}')"
refused "$cause" "$(s '{..5}')"
refused "$cause" "$(s '{1..2..3}')"
refused "$cause" "$(s '{SIZE}')"
refused "$cause" "$(s '{EXCEPT 5}')"
refused "$cause" "$(s '{FROM 5}')"
refused "$cause" "$(s '{1 EXCEPT 2 EXCEPT 3}')"
refused "$cause" "$(s '{1 ! 5}')"
refused "$cause" "$(s '{}')"
refused "$cause" "$(s '{ -- none -- }')"
accepted "$(s '{1..5}')"
accepted "$(s '{iv}')"
accepted "$(s '{IVS | 7}')"
accepted "$(s '{1 | 3..5, ...}')"
accepted "$(s '{1, ..., 2 | 3}')"
accepted "$(s '{ALL EXCEPT IVS}')"
accepted "$(s '{(1..9) EXCEPT (3 | 4)}')"
accepted "$(s '{MIN<..<MAX}')"
accepted "$(s '{INCLUDES IVS}')"
accepted "$(s '{...}')"

# X.683 9.6: a value set put in the place of a dummy reference
accepted 'OS{INTEGER:Vs, INTEGER:v} CL ::= { {ID 1 V {INCLUDES Vs EXCEPT v}} }
A ::= SEQUENCE { i CL.&id ({OS{{IVS}, 1}}) }'

exit $fail
