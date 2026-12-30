#!/bin/sh

# A chain of types which reaches each link by two names with different values
# doubled the work with each link: 30 links compile.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2646.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0
# No "ulimit -t": the shell of MSYS2 (Windows) refuses it
limit=""
if command -v timeout >/dev/null 2>&1; then limit="timeout 60"; fi

# $1 type, $2 and $3 the last links, $4 the second link: @ is "(T | U)" of
# the next link, % its number
chain() {
	{
		echo 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN'
		echo "E ::= ENUMERATED {a, b, c$(i=1; while [ $i -lt 30 ]; do
			printf ', c%d' $i; i=$((i + 1)); done)}"
		echo 'A ::= T1'
		i=1
		while [ $i -lt 30 ]; do
			n="(T$((i + 1)) | U$((i + 1)))"
			link=$(echo "$4" | sed "s/@/$n/; s/%/$i/")
			echo "T$i ::= $1 $n"
			echo "U$i ::= $1 $link"
			i=$((i + 1))
		done
		echo "T30 ::= $1 ($2)"
		echo "U30 ::= $1 ($3)"
		echo END
	} >"$tmp/m.asn1"
	rm -rf "$tmp/out"
	mkdir "$tmp/out"
	if ! (cd "$tmp/out" && $limit "$asn1c" -S "$skel" -gen-PER \
	      -gen-OER -no-gen-example ../m.asn1 >../log 2>&1); then
		echo "Not compiled in time: $1 $4"
		grep FATAL "$tmp/log" | head -5
		fail=1
	fi
}

chain INTEGER 0..200 300..500 '(@ EXCEPT %, ...)'
chain INTEGER 0..200 300..500 '(@ ^ (ALL EXCEPT %))'
chain INTEGER 0..200 300..500 '(ALL EXCEPT (@ EXCEPT %))'
chain 'OCTET STRING' 'SIZE(0..200)' 'SIZE(300..500)' '(@ EXCEPT SIZE(%))'
chain IA5String 'FROM("a".."m")' 'FROM("n".."z")' '(@ ^ SIZE(0..90))'
chain E a b '(@ EXCEPT c%)'

exit $fail
