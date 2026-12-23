#!/bin/sh

# Numbers at and beyond the edges of what the compiler and the C types hold.
# asn1c must end (no loop, no running out of memory), and must not write a C
# constant that the type of the member cannot hold: it refuses the
# specification and says so (-fwide-types holds any number).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-1710.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0
n=0

# A memory limit for asn1c where the build runs under one (a sanitizer build
# does not), and a time limit where there is a timeout(1).
limit=
(ulimit -v 4000000 && "$asn1c" -h) >"$tmp/h" 2>&1
[ $? -lt 126 ] && ! grep -q Sanitizer "$tmp/h" && limit="ulimit -v 4000000"
timeout=
command -v timeout >/dev/null 2>&1 && timeout="timeout 60"

# run <module-body> <flags...>: generate into a fresh directory, rc in $rc
run() {
	body=$1; shift
	n=$((n + 1))
	d="$tmp/$n"; mkdir "$d"
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%s\nEND\n' "$body" > "$d/m.asn1"
	(cd "$d" && mkdir out && { [ -z "$limit" ] || $limit; } &&
		$timeout "$asn1c" -S "$skel" -gen-PER -gen-OER "$@" -D out m.asn1 >log 2>&1)
	rc=$?
	log="$d/log"
}

accepted() {	# <module body> [flags]
	body=$1; shift
	run "$body" "$@"
	if [ $rc != 0 ]; then
		echo "FAIL: '$body' $*: rc=$rc"; tail -5 "$log"
		fail=1
	fi
}

refused() {	# <text in the message> <module body> [flags]
	what=$1; body=$2; shift 2
	run "$body" "$@"
	if [ $rc = 0 ] || [ $rc -ge 124 ] || ! grep -q "$what" "$log"; then
		echo "FAIL: '$body' $*: rc=$rc, wanted the refusal '$what'"
		tail -5 "$log"
		fail=1
	fi
}

max=170141183460469231731687303715884105727
min=-170141183460469231731687303715884105728

# SIZE at the edge of 128 bits (asn1c did not end)
accepted "T ::= IA5String (FROM (\"a\"..\"z\")) (SIZE (1..$max))"
accepted "T ::= OCTET STRING (SIZE (0..$max))"
accepted "T ::= SEQUENCE (SIZE (1..$max)) OF INTEGER"

# EXCEPT and unions at the ends (asn1c ran out of memory)
accepted "T ::= INTEGER (ALL EXCEPT $min)"
accepted "T ::= INTEGER (ALL EXCEPT $max)"
accepted "T ::= INTEGER (ALL EXCEPT ($min..5))"
accepted "T ::= INTEGER (ALL EXCEPT $min, ...)"
accepted "T ::= SEQUENCE { a INTEGER (ALL EXCEPT ($min | 7)) }"
accepted "T ::= INTEGER ($max | $min)"

# A DEFAULT that the native member cannot hold
for v in 9223372036854775808 -9223372036854775809 $min; do
	refused "does not fit the asn_int_t.*-fwide-types" \
		"T ::= SEQUENCE { a INTEGER DEFAULT $v }"
	refused "does not fit the asn_int_t.*-fwide-types" \
		"v INTEGER ::= $v
		T ::= SET { a INTEGER DEFAULT v }"
	accepted "T ::= SEQUENCE { a INTEGER DEFAULT $v }" -fwide-types
done
refused "does not fit the asn_uint_t.*-fwide-types" \
	"T ::= SEQUENCE { a INTEGER (0..MAX) DEFAULT 18446744073709551616 }"
accepted "T ::= SEQUENCE { a INTEGER (0..MAX) DEFAULT 18446744073709551616 }" \
	-fwide-types
accepted "T ::= SEQUENCE { a INTEGER (0..MAX) DEFAULT 18446744073709551615 }"

# A value of a class field that types refer to
cl="CL ::= CLASS { &id INTEGER UNIQUE, &Type } WITH SYNTAX { ID &id TYPE &Type }
P ::= SEQUENCE { id CL.&id({Set}), v CL.&Type({Set}{@id}) }"
refused "class field &id.*does not fit the asn_int_t.*-fwide-types" \
	"$cl
	Set CL ::= { { ID 18446744073709551616 TYPE BOOLEAN } | { ID 0 TYPE NULL } }"
accepted "$cl
	Set CL ::= { { ID 18446744073709551616 TYPE BOOLEAN } | { ID 0 TYPE NULL } }" \
	-fwide-types

exit $fail
