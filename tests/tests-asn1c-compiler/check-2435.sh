#!/bin/sh

# An object which does not match the WITH SYNTAX of its class (X.681 11.5,
# 11.6) is refused with one message of its own. Some of these modules made the compiler
# run without an end, so each run has a time limit.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="${top_builddir}/asn1c/asn1c"
skel="${top_srcdir}/skeletons"
m="${top_srcdir}/tests/tests-asn1c-compiler"
fail=0

limit=
command -v timeout >/dev/null 2>&1 && limit="timeout 60"

# bad <module> <what was expected>
bad() {
	out=$($limit "$asn1c" -S "$skel" -P "$m/2435-object-syntax-$1-SE.asn1" 2>&1 >/dev/null)
	rc=$?
	n=$(printf '%s\n' "$out" | grep -c '^FATAL')
	if [ $rc != 65 ] || [ "$n" != 1 ] \
	   || ! printf '%s\n' "$out" | grep -q -- "at line [0-9]*: Expected: $2, found: "; then
		echo "FAIL: $1: exit $rc, $n messages"
		printf '%s\n' "$out"
		fail=1
	fi
}

bad 01-word '"TYPE"'
bad 02-second '"TYPE"'
bad 03-object '"TYPE"'
bad 04-rest '"TYPE"'
bad 05-group 'a setting of &id'
bad 06-group-end '"C"'
bad 07-param '"TYPE"'
bad 08-default '"TYPE"'

# one message for each error, however often the text is read
out=$($limit "$asn1c" -S "$skel" -P "$m/2435-object-syntax-09-several-SE.asn1" 2>&1 >/dev/null)
rc=$?
if [ $rc != 65 ] || [ "$(printf '%s\n' "$out" | grep -c '^FATAL')" != 3 ] \
   || ! printf '%s\n' "$out" | grep -q '^FATAL: While .* value S at' \
   || ! printf '%s\n' "$out" | grep -q '^FATAL: While .* value S2 at' \
   || ! printf '%s\n' "$out" | grep -q '^FATAL: Unknown type "Undefined"'; then
	echo "FAIL: 09-several: exit $rc"
	printf '%s\n' "$out"
	fail=1
fi

if ! $limit "$asn1c" -S "$skel" -P "$m/2435-object-syntax-OK.asn1" >/dev/null; then
	echo "FAIL: the valid module is refused"
	fail=1
fi

exit $fail
