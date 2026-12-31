#!/bin/sh

# A parameterized object set whose actual parameter writes a tag, used by a
# module with another tagging default: the set's own tags cannot take their
# module's default, and asn1c says so (X.680 31.2.7).

set -e

ASN1C=${top_builddir:-../..}/asn1c/asn1c
trap 'rm -f check-2723.asn1 check-2723.out' 0

module() {	# $1 the actual parameter
	cat > check-2723.asn1 <<EOT
L DEFINITIONS IMPLICIT TAGS ::= BEGIN
CL ::= CLASS { &id INTEGER UNIQUE, &T } WITH SYNTAX { &id &T }
N ::= [5] BOOLEAN
PS{T} CL ::= { {1 [4] BOOLEAN} | {2 T} }
END
U DEFINITIONS EXPLICIT TAGS ::= BEGIN
IMPORTS CL, PS, N FROM L;
A ::= SEQUENCE { i CL.&id ({PS{$1}}), v CL.&T ({PS{$1}}{@i}) }
END
EOT
	"${ASN1C}" -S "${top_srcdir:-../..}/skeletons" -E -F check-2723.asn1 \
		> /dev/null 2> check-2723.out
}

module '[5] BOOLEAN'
grep -q 'WARNING: The parameterized object set PS of module L' check-2723.out
test "$(grep -c WARNING check-2723.out)" = 1
# a type with a name keeps its own default
module 'N'
if grep -q WARNING check-2723.out; then exit 1; fi

echo OK
