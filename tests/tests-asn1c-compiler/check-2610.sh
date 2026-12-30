#!/bin/sh

# A value set as the setting of a value set field (X.681 11.7, X.680 16.7) may
# be any element set: a valid one is read without a message.  A text which is
# no value set is refused or warned about, never passed over in silence.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2610.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# module TYPE SETTING [MEMBER]
module() {
	cat >"$tmp/m.asn1" <<EOM
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
CL ::= CLASS { &id INTEGER UNIQUE, &Vals $1 } WITH SYNTAX { ID &id V &Vals }
a INTEGER ::= 5
Ex ::= INTEGER (1..9)
S CL ::= { {ID 1 V $2} }
A ::= SEQUENCE { id CL.&id ({S})${3:-} }
END
EOM
}
member=', v CL.&Vals ({S}{@id}), t Td OPTIONAL }
Td ::= SEQUENCE { w CL.&Vals ({S})'

run() {
	"$asn1c" -S "$skel" -P "$tmp/m.asn1" >/dev/null 2>"$tmp/err"
}

valid() {
	for use in "" "$member"; do
		module "$1" "$2" "$use"
		if ! run; then
			echo "valid set refused: $1 $2"; fail=1
		elif grep -E 'parse error|FATAL|as a value set|is invalid' \
				"$tmp/err"; then
			echo "message for the valid set: $1 $2"; fail=1
		fi
	done
}

valid INTEGER '{ALL EXCEPT a}'
valid INTEGER '{(1|2) EXCEPT 2}'
valid INTEGER '{1 | (3..5) EXCEPT 4}'
valid INTEGER '{Ex}'
valid INTEGER '{Ex ^ (2..20)}'
valid INTEGER '{INCLUDES Ex}'
valid INTEGER '{(MIN..0) | (10..MAX)}'
valid INTEGER '{1 | 2, ..., 3}'
valid IA5String '{ALL EXCEPT "a"}'
valid IA5String '{("x"|"y") EXCEPT "y"}'
valid IA5String '{SIZE(2)}'
valid IA5String '{FROM("a".."c")}'
valid 'SEQUENCE { m INTEGER }' '{{m 1} | {m 2}}'
valid 'SEQUENCE OF INTEGER' '{SIZE(2)}'
valid REAL '{1.5 | 2.5}'

# Refused, as before, where the field is used
for junk in '{ALL ALL 5}' '{5 EXCEPT}' '{(5}' '{5 6}' '{"x" 5}' '{SIZE}' \
		'{5, 6}' '{Foo Bar}'; do
	module INTEGER "$junk" "$member"
	if run; then
		echo "junk accepted: $junk"; fail=1
	elif grep 'parse error' "$tmp/err"; then
		echo "grammar message for: $junk"; fail=1
	elif ! grep -q 'FATAL.*line 5' "$tmp/err"; then
		echo "no message with the line for: $junk"; fail=1
	fi
done

# Where nothing uses the field, the module is accepted with a warning
for junk in 'INTEGER@{ALL ALL 5}' 'INTEGER@{5 EXCEPT}' \
		'SEQUENCE { m INTEGER }@{{m 1} {m 2}}'; do
	module "${junk%%@*}" "${junk#*@}"
	if ! run; then
		echo "refused now: $junk"; fail=1
	elif [ "$(grep -c 'WARNING.*line 5 does not parse as a value set' \
			"$tmp/err")" != 1 ]; then
		echo "not one warning for: $junk"; fail=1
	fi
done

exit $fail
