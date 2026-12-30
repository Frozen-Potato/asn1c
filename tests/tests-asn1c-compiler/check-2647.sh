#!/bin/sh

# A DEFAULT which no object of a closed set of a table constraint has is
# refused (X.682 10.6) also for OBJECT IDENTIFIER root arcs written as a name,
# strings and OCTET STRINGs in constructed values and REAL written as
# { mantissa, base, exponent }.  Extensible sets permit it (X.681 12.9).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2647.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# $1 field type, $2 the objects' first value, $3 the second, $4 DEFAULT,
# $5 "UNIQUE" or nothing, $6 ", ..." or nothing, $7 "v" or "s" field
module() {
	{
		echo 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN'
		if [ "$7" = s ]; then
			echo "CL ::= CLASS { &id INTEGER $5, &Vs $1 } WITH SYNTAX { ID &id V &Vs }"
			echo "S CL ::= { {ID 1 V {$2}} | {ID 2 V {$3}}$6 }"
			echo 'Td ::= CL.&Vs ({S})'
			echo "A ::= SEQUENCE { v Td DEFAULT $4 }"
		else
			echo "CL ::= CLASS { &id INTEGER $5, &v $1 } WITH SYNTAX { ID &id V &v }"
			echo "S CL ::= { {ID 1 V $2} | {ID 2 V $3}$6 }"
			echo "A ::= SEQUENCE { v CL.&v ({S}) DEFAULT $4 }"
		fi
		echo END
	} >"$tmp/m.asn1"
	"$asn1c" -S "$skel" -E -F "$tmp/m.asn1" >/dev/null 2>"$tmp/err"
}

# $1 type, $2 and $3 values of the set, $4 a value of no object, $5 one of an
# object written another way
table() {
	for f in v s; do
		for u in UNIQUE ''; do
			if module "$1" "$2" "$3" "$4" "$u" '' $f \
			   || ! grep -q 'X\.682 10\.6' "$tmp/err"; then
				echo "Not refused ($f $u): $1 DEFAULT $4"
				cat "$tmp/err"
				fail=1
			fi
			for v in "$5:" "$4:, ..."; do
				if ! module "$1" "$2" "$3" "${v%:*}" "$u" \
				     "${v##*:}" $f; then
					echo "Refused ($f $u): $1 $v"
					cat "$tmp/err"
					fail=1
				fi
			done
		done
	done
}

table 'OBJECT IDENTIFIER' '{iso standard(0) 3}' '{iso standard(0) 4}' \
	'{iso standard(0) 9}' '{1 0 3}'
table 'OBJECT IDENTIFIER' '{joint-iso-itu-t 2}' '{itu-t 0 1}' '{2 3}' '{0 0 1}'
table 'SEQUENCE {a INTEGER, s IA5String}' '{a 1, s "x y"}' '{a 2, s "y"}' \
	'{a 1, s "xy"}' '{a 1, s "x y"}'
table 'SEQUENCE {a INTEGER, s OCTET STRING}' "{a 1, s '01'H}" \
	"{a 2, s '02'H}" "{a 1, s '09'H}" "{a 1, s '00000001'B}"

# names registered for arcs; fewer than whole octets are filled with zero bits
table 'OBJECT IDENTIFIER' '{iso standard 3}' '{iso member-body 4}' \
	'{iso standard 9}' '{1 0 3}'
table 'SEQUENCE {a INTEGER, s OCTET STRING}' "{a 1, s '010'H}" \
	"{a 2, s '02'H}" "{a 1, s '0101'H}" "{a 1, s '0100'H}"

# a value field of REAL; the notations of one string; a registered name goes
# before a value of that name (X.680 32.8)
if module REAL '{mantissa 1, base 2, exponent 0}' \
	'{mantissa 3, base 2, exponent 0}' \
	'{mantissa 5, base 2, exponent 0}' UNIQUE '' v; then
	echo "Not refused: REAL"
	fail=1
fi
for v in '1.0:REAL:{mantissa 1, base 2, exponent 0}' \
	'"ab":IA5String:{"a", "b"}' '{1 2}:OBJECT IDENTIFIER:{iso 2}'; do
	d=${v%%:*}
	r=${v#*:}
	if ! { {
		echo 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN'
		echo 'iso OBJECT IDENTIFIER ::= {1 3}'
		echo "CL ::= CLASS { &id INTEGER UNIQUE, &v ${r%%:*} } WITH SYNTAX { ID &id V &v }"
		echo "S CL ::= { {ID 1 V ${r#*:}} }"
		echo "A ::= SEQUENCE { v CL.&v ({S}) DEFAULT $d }"
		echo END
	} >"$tmp/m.asn1"
	"$asn1c" -S "$skel" -E -F "$tmp/m.asn1" >/dev/null 2>"$tmp/err"; }; then
		echo "Refused: $v"
		cat "$tmp/err"
		fail=1
	fi
done

exit $fail
