#!/bin/sh
# -P exits with the code of the run without -P (name clashes).
set -u
top_builddir=${top_builddir:-../..}
top_srcdir=${top_srcdir:-../..}
asn1c=$(cd "$top_builddir" && pwd)/asn1c/asn1c
skel=$(cd "$top_srcdir" && pwd)/skeletons
real=$(cd "$top_srcdir" && pwd)/tests/tests-asn1c-compiler/166-compound-real-clash-OK.asn1
d=$(pwd)/.tmp.check-1590.$$
trap 'rm -rf "$d"' EXIT
mkdir "$d" || exit 99
cd "$d" || exit 99
fail=0

cat >clash.asn1 <<'ASN'
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
B{X} ::= SEQUENCE { x X }
T1 ::= B{INTEGER { a(1) }}
T2 ::= B{ENUMERATED { a, b }}
END
ASN
cat >clean.asn1 <<'ASN'
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
T ::= SEQUENCE { a INTEGER }
END
ASN

# run <label> <module> <flags...>: with and without -P
same() {
	label=$1; mod=$2; shift 2
	mkdir "out-$label" || exit 99
	"$asn1c" -S "$skel" "$@" -D "out-$label" "$mod" >plain.out 2>plain.err
	plain=$?
	"$asn1c" -S "$skel" "$@" -P "$mod" >print.out 2>print.err
	print=$?
	if [ $plain != $print ]; then
		echo "FAIL: $label: exit $plain without -P, $print with -P"
		fail=1
	fi
	n=$(grep -c '^FATAL' plain.err)
	m=$(grep -c '^FATAL' print.err)
	if [ "$n" != "$m" ]; then
		echo "FAIL: $label: $n FATAL lines without -P, $m with -P"
		fail=1
	fi
}

same clash clash.asn1
[ $plain = 0 ] && { echo "FAIL: clash: exit 0"; fail=1; }
grep -q 'T2_t' print.out || { echo "FAIL: clash: -P output missing"; fail=1; }
same real "$real" -fcompound-names
[ $plain = 0 ] && { echo "FAIL: real clash: exit 0"; fail=1; }
[ -s print.out ] || { echo "FAIL: real clash: -P output empty"; fail=1; }
same compound clash.asn1 -fcompound-names
[ $plain = 0 ] || { echo "FAIL: compound: exit $plain"; fail=1; }
same clean clean.asn1
[ $plain = 0 ] || { echo "FAIL: clean: exit $plain"; fail=1; }

exit $fail
