#!/bin/sh

# asn1c warns of each two files which it writes or copies and whose names
# differ only in case: a file system such as that of Windows or macOS keeps
# one of them. Only the messages are looked at, nothing is built.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2691.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# $1 the module body, then the options of asn1c
compile() {
	printf 'Module2691 DEFINITIONS AUTOMATIC TAGS ::= BEGIN\n%b\nEND\n' \
		"$1" >"$tmp/m.asn1"
	shift
	rm -rf "$tmp/out"
	mkdir "$tmp/out"
	if ! (cd "$tmp/out" && "$asn1c" -S "$skel" "$@" ../m.asn1 \
	      >../log 2>&1); then
		echo "asn1c failed: $*"
		grep FATAL "$tmp/log" | head -5
		fail=1
	fi
	grep '^WARNING: The files ' "$tmp/log" >"$tmp/warnings"
}

# $1 the number of warnings
count() {
	got=$(($(wc -l <"$tmp/warnings")))
	if [ "$got" -ne "$1" ]; then
		echo "$got warnings instead of $1"
		cat "$tmp/warnings"
		fail=1
	fi
}

# $1 the two files of one warning, as described
has() {
	if ! grep -F "The files $1 differ only in case" "$tmp/warnings" \
	     >/dev/null; then
		echo "No warning of: $1"
		cat "$tmp/warnings"
		fail=1
	fi
}

type_of() {
	echo "$1.$2 (type $1 at line $3 of module Module2691)"
}

# A type and a skeleton
compile 'Boolean ::= INTEGER\nT ::= SEQUENCE { a Boolean, b BOOLEAN }'
count 2
has "$(type_of Boolean h 2) and BOOLEAN.h (support file)"
has "$(type_of Boolean c 2) and BOOLEAN.c (support file)"

# Two types
compile 'Foo ::= INTEGER\nFOO ::= BOOLEAN\nT ::= SEQUENCE { a Foo, b FOO }'
count 2
has "$(type_of Foo h 2) and $(type_of FOO h 3)"

# A skeleton and the example of the converter
compile 'Converter-Example ::= BOOLEAN'
count 1
has "$(type_of Converter-Example c 2) and converter-example.c (support file)"

# The second file is not written
compile 'Converter-Example ::= BOOLEAN' -no-gen-example
count 0
compile 'Boolean ::= INTEGER\nT ::= SEQUENCE { a Boolean }'
count 0
compile 'Boolean ::= INTEGER\nb BOOLEAN ::= TRUE' -R
count 0
compile 'Boolean ::= INTEGER\nT ::= SEQUENCE { a Boolean, b BOOLEAN }' -P
count 0
# Neither a name which is that of no skeleton
compile 'BOOLEANx ::= BOOLEAN\nReal ::= INTEGER\nT ::= SEQUENCE { a Real }'
count 0

exit $fail
