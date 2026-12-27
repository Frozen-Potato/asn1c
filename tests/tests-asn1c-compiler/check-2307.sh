#!/bin/sh

# Row 618: a tag number above 2^30-1 does not fit ber_tlv_tag_t. The module is
# compiled as before, with one warning line for each type or component which
# has such a tag; tag numbers up to 2^30-1 give none.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-2307.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

cat > "$tmp/small.asn1" <<'EOT'
ModuleSmallTags DEFINITIONS IMPLICIT TAGS ::= BEGIN
	Edge ::= [1073741823] INTEGER
	Pick ::= CHOICE { a [APPLICATION 1073741823] INTEGER, b [0] INTEGER }
END
EOT
cat > "$tmp/big.asn1" <<'EOT'
ModuleBigTags DEFINITIONS IMPLICIT TAGS ::= BEGIN
	Over ::= [1073741824] INTEGER
	Far ::= [PRIVATE 4294967296] INTEGER
	Pick ::= CHOICE {
		x [APPLICATION 1073741824] INTEGER,
		y [APPLICATION 0] INTEGER }
	Box{T} ::= SEQUENCE { t [2147483648] T }
	One ::= Box{INTEGER}
	Two ::= Box{BOOLEAN}
END
EOT

for m in small big; do
	mkdir "$tmp/$m"
	(cd "$tmp/$m" && "$asn1c" -S "$skel" -fcompound-names "../$m.asn1") \
		> "$tmp/$m.log" 2>&1 || {
		echo "FAIL: $m refused"; cat "$tmp/$m.log"; exit 1; }
done
if grep -q 'does not fit ber_tlv_tag_t' "$tmp/small.log"; then
	echo "FAIL: a warning for 2^30-1"; fail=1
fi
for want in '\[1073741824\] of Over at line 2' \
	'\[PRIVATE 4294967296\] of Far at line 3' \
	'\[APPLICATION 1073741824\] of x at line 5' \
	'\[2147483648\] of t at line 7'; do
	n=$(grep -c "WARNING: The tag $want in module ModuleBigTags" "$tmp/big.log")
	[ "$n" = 1 ] || { echo "FAIL: $n lines for $want"; fail=1; }
done
n=$(grep -c 'does not fit ber_tlv_tag_t' "$tmp/big.log")
[ "$n" = 4 ] || { echo "FAIL: $n warnings, not 4"; fail=1; }
[ $fail = 0 ] || cat "$tmp/big.log"

# The Go API has PER, XER and JER alone, which are right: no warning
mkdir "$tmp/go" "$tmp/go/c"
(cd "$tmp/go" && env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test "$asn1c" -S "$skel" -fincludes-quoted -fcompound-names \
	-findirect-choice -fno-include-deps -gen-PER -no-gen-OER -pdu=all \
	-D c -Fgo=gobig ../big.asn1) > "$tmp/go.log" 2>&1 || {
	echo "FAIL: refused with -Fgo"; cat "$tmp/go.log"; exit 1; }
if grep -q 'does not fit ber_tlv_tag_t' "$tmp/go.log"; then
	echo "FAIL: a warning with -Fgo"; fail=1
fi

exit $fail
