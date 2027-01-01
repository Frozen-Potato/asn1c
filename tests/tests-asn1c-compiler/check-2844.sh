#!/bin/sh
# MIN and MAX in FROM generate the code of the characters written out
# (X.680 51.4.4).

top_builddir=${top_builddir:-../..}
top_srcdir=${top_srcdir:-../..}
tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2844.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

generate() {
	printf 'M DEFINITIONS AUTOMATIC TAGS ::= BEGIN\nT ::= SEQUENCE { s %s }\nEND\n' \
		"$1" >"$tmp/$2.asn1"
	mkdir "$tmp/$2"
	"$top_builddir/asn1c/asn1c" -S "$top_srcdir/skeletons" -R -gen-PER \
		-gen-OER -D "$tmp/$2" "$tmp/$2.asn1" >/dev/null 2>"$tmp/err" \
		|| { echo "Refused: $1"; cat "$tmp/err"; fail=1; }
	# all but the header comment, which names the files
	sed '/^ \*/d; /^\/\*/d' "$tmp/$2/T.c" >"$tmp/$2.c"
}

# $1 with MIN or MAX, $2 written out
same() {
	generate "$1" m
	generate "$2" h
	cmp -s "$tmp/m.c" "$tmp/h.c" || { echo "Differs: $1 and $2"; fail=1; }
	rm -rf "$tmp/m" "$tmp/h"
}

same 'IA5String (FROM (MIN.."z"))' 'IA5String (FROM ({0,0}.."z"))'
same 'IA5String (FROM (MIN<.."z"))' 'IA5String (FROM ({0,1}.."z"))'
same 'IA5String (FROM ("a"<..<MAX))' 'IA5String (FROM ("b"..{7,14}))'
same 'VisibleString (FROM ("x"..MAX))' 'VisibleString (FROM ("x".."~"))'
same 'NumericString (FROM (MIN<..<MAX))' 'NumericString (FROM ("0".."8"))'
same 'NumericString (FROM (MIN.."4"))' 'NumericString (FROM (" " | "0".."4"))'
same 'PrintableString (FROM ("y"..MAX))' 'PrintableString (FROM ("y".."z"))'
same 'BMPString (FROM (MIN<.."z"))' 'BMPString (FROM ({0,0,0,1}.."z"))'
same 'IA5String (FROM ("a".."f")) (FROM (MIN<.."c"))' \
	'IA5String (FROM ("a".."f")) (FROM ("b".."c"))'
same 'BMPString (FROM ("a"..<MAX))' 'BMPString (FROM ("a"..{0,0,255,252}))'
same 'UniversalString (FROM ("a"..MAX))' \
	'UniversalString (FROM ("a"..{127,255,255,255}))'
same 'UTF8String (FROM (MIN.."z"))' 'UTF8String (FROM ({0,0,0,0}.."z"))'
same 'ISO646String (FROM ("x"..MAX))' 'ISO646String (FROM ("x".."~"))'

# the other string types take no range in FROM: exit 65, naming the clause
for type in TeletexString T61String VideotexString GeneralString \
		GraphicString ObjectDescriptor; do
	for range in 'MIN.."5"' '"5"..MAX' 'MIN..MAX' 'MIN<.."5"' '"5"..<MAX'; do
		printf 'M DEFINITIONS ::= BEGIN\nA ::= %s\nT ::= A (FROM (%s))\nEND\n' \
			"$type" "$range" >"$tmp/r.asn1"
		"$top_builddir/asn1c/asn1c" -S "$top_srcdir/skeletons" -E -F \
			"$tmp/r.asn1" >/dev/null 2>"$tmp/err"
		rc=$?
		if [ $rc != 65 ] || ! grep -q '51\.4\.2' "$tmp/err"; then
			echo "$type (FROM ($range)): exit $rc"
			fail=1
		fi
	done
done

# an inner FROM leaves the ends out too
printf 'M DEFINITIONS ::= BEGIN\nL ::= SEQUENCE OF NumericString\nT ::= L (WITH COMPONENT (FROM (MIN<..<MAX)))\nEND\n' >"$tmp/w.asn1"
mkdir "$tmp/w"
"$top_builddir/asn1c/asn1c" -S "$top_srcdir/skeletons" -R -D "$tmp/w" \
	"$tmp/w.asn1" >/dev/null 2>"$tmp/err" \
	&& grep -q 'cv >= 48 && cv <= 56' "$tmp/w/T.c" \
	|| { echo "Inner FROM"; cat "$tmp/err"; fail=1; }

# a refusal with a message ends the run too, in an inner constraint and for a
# component which REAL does not have (X.680 21.5)
for module in 'S ::= SEQUENCE { a TeletexString }\nT ::= S (WITH COMPONENTS { a (FROM (MIN..MAX)) })' \
		'L ::= SEQUENCE OF GeneralString\nT ::= L (WITH COMPONENT (FROM ("a"..MAX)))' \
		'T ::= REAL (WITH COMPONENTS {a})'; do
	printf "M DEFINITIONS ::= BEGIN\n$module\nEND\n" >"$tmp/i.asn1"
	"$top_builddir/asn1c/asn1c" -S "$top_srcdir/skeletons" -E -F \
		"$tmp/i.asn1" >/dev/null 2>"$tmp/err"
	rc=$?
	[ $rc = 65 ] || { echo "$module: exit $rc"; fail=1; }
done

exit $fail
