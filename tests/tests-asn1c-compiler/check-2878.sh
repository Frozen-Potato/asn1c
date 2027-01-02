#!/bin/sh

# Object sets of 2000 objects (X.681 12), written with "|", EXCEPT, "^",
# "..." and through a parameter (X.683), are read in a time which does not
# grow with the square of their size for every "|". Reading one took over 90
# seconds; the limit here is generous, for slow machines. The result must
# still be checked: two objects with one identifier are refused (X.681 9.7).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2878.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# module <form> <key type>: a module with a set S of 2000 objects
module() {
	awk -v form="$1" -v key="$2" 'BEGIN {
	n = 2000
	printf "M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n"
	printf "CL ::= CLASS {&id %s UNIQUE, &T}\n", key
	for(i = 0; i <= n; i++) {
		id[i] = key == "INTEGER" ? i : "{1 2 " i "}"
		printf "o%d CL ::= {&id %s, &T INTEGER}\n", i, id[i]
	}
	# another object with the identifier of the first one
	printf "twice CL ::= {&id %s, &T BOOLEAN}\n", id[0]
	all = "o0"
	half = "o0"
	for(i = 1; i < n; i++) {
		all = all " | o" i
		if(i % 2 == 0) half = half " | o" i
	}
	printf "A CL ::= {%s}\nB CL ::= {%s}\n", all, half
	if(form == "union") set = all
	if(form == "except") set = "A EXCEPT B"
	if(form == "inter") set = "A ^ B"
	if(form == "ext") set = half ", ..., " all
	if(form == "param") {
		set = "P{INTEGER}"
		printf "P{T} CL ::= {{&id %s, &T T}", id[0]
		for(i = 1; i < n; i++) printf " | {&id %s, &T T}", id[i]
		printf "}\n"
	}
	printf "S CL ::= {%s}\n", set
	printf "R CL ::= {S | o%d}\n", n
	printf "F ::= SEQUENCE { id CL.&id ({R}), v CL.&T ({R}{@id}) }\n"
	printf "END\n"
	}'
}

# run <file> <expected exit: 0 or 1>
run() {
	start=$(date +%s)
	"$asn1c" -S "$skel" -E -F "$tmp/$1" >/dev/null 2>"$tmp/log"
	rc=$?
	seconds=$(($(date +%s) - start))
	[ "$rc" -ne 0 ] && rc=1
	if [ "$rc" -ne "$2" ]; then
		echo "$1: exit $rc instead of $2"
		grep FATAL "$tmp/log" | head -3
		fail=1
	fi
	if [ "$seconds" -gt 20 ]; then
		echo "$1: $seconds seconds"
		fail=1
	fi
}

for form in union except inter ext param; do
	module $form INTEGER > "$tmp/$form.asn1"
	run $form.asn1 0
done
module union "OBJECT IDENTIFIER" > "$tmp/oid.asn1"
run oid.asn1 0

# the same sets with the second object of the first identifier
for form in union ext param; do
	sed 's/^R CL ::= {S | o2000}$/R CL ::= {S | twice}/' \
		"$tmp/$form.asn1" > "$tmp/$form-twice.asn1"
	run $form-twice.asn1 1
	grep 'two .*objects with the value\|unambiguous' "$tmp/log" >/dev/null || {
		echo "$form-twice.asn1: not refused for the identifier"
		fail=1
	}
done

exit $fail
