#!/bin/sh

# unber and tag and length octets which are longer than usual: it wrote past
# its buffer for more than 32 of them.

set -e

UNBER=${top_builddir:-../..}/asn1c/unber
tmp=check-2721.ber
trap 'rm -f check-2721.ber check-2721.out' 0

zeros() {	# $1 octets of value $2 (octal)
	n=0
	while [ $n -lt $1 ]; do printf "\\$2"; n=$((n + 1)); done
}

# A length of 126 octets is BER (X.690 8.1.3.5)
{ printf '\004\376'; zeros 125 000; printf '\001A'; } > $tmp
"${UNBER}" $tmp > check-2721.out
grep -q 'TL="128" V="1"' check-2721.out

# A padded tag number (X.690 8.1.2.4.2 c) of 2000 octets ends with a message
{ printf '\237'; zeros 2000 200; printf '\037\001\000'; } > $tmp
r=0
"${UNBER}" $tmp > check-2721.out 2>&1 || r=$?
test $r = 65
grep -q 'Too long TL' check-2721.out

# A file which ends inside of a tag or length is an error, as one which ends
# inside of a value is; what was read before is printed
for cut in '\002' '\037\201' '\002\202\000' '\005\000\002'; do
	printf "$cut" > $tmp
	r=0
	"${UNBER}" $tmp > check-2721.out 2>&1 || r=$?
	test $r = 65
	grep -q 'Unexpected end of file (TL)' check-2721.out
done
grep -q 'A="NULL"' check-2721.out
# the empty file and whole values are none
: > $tmp
"${UNBER}" $tmp > check-2721.out
printf '\005\000\005\000' > $tmp
"${UNBER}" $tmp > check-2721.out

echo OK
