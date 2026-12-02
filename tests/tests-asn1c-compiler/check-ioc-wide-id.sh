#!/bin/sh

# An information object class whose identifier field has a type held in an
# INTEGER_t (here INTEGER (0..5000000000) and INTEGER (-5000000000..5000000000))
# may carry any identifier the type admits, negative ones included. The rows
# are written as minimal two's complement octets, which is what the run time
# compares against; this checks that the row of every identifier is selected:
# the XER text of a message is decoded, encoded as BER, UPER, APER and OER,
# decoded back from each and written as XER again, which must be equal
# to the original text (the alternative the identifier selects is in it).
# Native and -fwide-types.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
# $cc may carry flags (e.g. "clang -std=gnu23"): use it unquoted.
cc="${CC:-gcc}"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-ioc-wide-id.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT

cat > "$tmp/m.asn1" <<'EOF_ASN'
TestIoc DEFINITIONS AUTOMATIC TAGS ::= BEGIN
  BigId ::= INTEGER (0..5000000000)
  SgnId ::= INTEGER (-5000000000..5000000000)
  C1 ::= CLASS { &id BigId UNIQUE, &Val } WITH SYNTAX { ID &id TYPE &Val }
  C2 ::= CLASS { &id SgnId UNIQUE, &Val } WITH SYNTAX { ID &id TYPE &Val }
  Va ::= SEQUENCE { a INTEGER (0..255) }
  Vb ::= SEQUENCE { b INTEGER (0..255) }
  Vc ::= SEQUENCE { c INTEGER (0..255) }
  Vd ::= SEQUENCE { d INTEGER (0..255) }
  Ve ::= SEQUENCE { e INTEGER (0..255) }
  Vf ::= SEQUENCE { f INTEGER (0..255) }
  Vg ::= SEQUENCE { g INTEGER (0..255) }
  Set1 C1 ::= { {ID 127 TYPE Va} | {ID 128 TYPE Vb} | {ID 32767 TYPE Vc} |
                {ID 32768 TYPE Vd} | {ID 65536 TYPE Ve} |
                {ID 4294967296 TYPE Vf} | {ID 5000000000 TYPE Vg}, ... }
  Set2 C2 ::= { {ID -5000000000 TYPE Va} | {ID -32769 TYPE Vb} |
                {ID -129 TYPE Vc} | {ID -128 TYPE Vd} | {ID -1 TYPE Ve} |
                {ID 0 TYPE Vf} | {ID 4294967296 TYPE Vg}, ... }
  M1 ::= SEQUENCE { id1 C1.&id ({Set1}), val1 C1.&Val ({Set1}{@id1}) }
  M2 ::= SEQUENCE { id2 C2.&id ({Set2}), val2 C2.&Val ({Set2}{@id2}) }
END
EOF_ASN

cat > "$tmp/driver.c" <<'EOF_C'
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <M1.h>
#include <M2.h>

static const enum asn_transfer_syntax syn[] = {
	ATS_BER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER };
static const char *const sn[] = { "ber", "uper", "aper", "oer" };

/* The XER text of an object, or -1 */
static int
to_xer(const asn_TYPE_descriptor_t *td, const void *obj, char *buf, size_t n) {
	asn_enc_rval_t er =
	    asn_encode_to_buffer(0, ATS_CANONICAL_XER, td, obj, buf, n - 1);
	if(er.encoded < 0 || (size_t)er.encoded >= n) return -1;
	buf[er.encoded] = '\0';
	return 0;
}

/* Returns the number of failures */
static int
one(const asn_TYPE_descriptor_t *td, const char *msg, const char *id, char alt) {
	char xml[256], got[256];
	void *obj = 0;
	size_t i;
	int bad = 0;
	asn_dec_rval_t dr;

	{
		const char *idf = msg[1] == '1' ? "id1" : "id2";
		const char *valf = msg[1] == '1' ? "val1" : "val2";
		int lower = alt + ('a' - 'A');
		snprintf(xml, sizeof(xml),
		         "<%s><%s>%s</%s><%s><V%c><%c>7</%c></V%c></%s></%s>", msg,
		         idf, id, idf, valf, lower, lower, lower, lower, valf, msg);
	}
	dr = asn_decode(0, ATS_BASIC_XER, td, &obj, xml, strlen(xml));
	if(dr.code != RC_OK || to_xer(td, obj, got, sizeof(got))) {
		printf("%s id %s: XER decode failed\n", msg, id);
		return 1;
	}
	if(strcmp(got, xml) != 0) {
		printf("%s id %s: XER differs\n  %s\n  %s\n", msg, id, xml, got);
		bad++;
	}
	for(i = 0; i < sizeof(syn) / sizeof(syn[0]); i++) {
		uint8_t buf[128];
		asn_enc_rval_t er;
		void *back = 0;
		er = asn_encode_to_buffer(0, syn[i], td, obj, buf, sizeof(buf));
		if(er.encoded < 0) {
			printf("%s id %s: %s encode failed\n", msg, id, sn[i]);
			bad++;
			continue;
		}
		dr = asn_decode(0, syn[i], td, &back, buf, (size_t)er.encoded);
		if(dr.code != RC_OK || to_xer(td, back, got, sizeof(got))
		   || strcmp(got, xml) != 0) {
			printf("%s id %s: %s round trip failed\n", msg, id, sn[i]);
			bad++;
		}
		if(back) ASN_STRUCT_FREE(*td, back);
	}
	printf("%s id %s alt V%c %s\n", msg, id, alt, bad ? "FAIL" : "ok");
	ASN_STRUCT_FREE(*td, obj);
	return bad;
}

int
main(void) {
	static const struct { const char *id; char alt; } r1[] = {
		{ "127", 'A' }, { "128", 'B' }, { "32767", 'C' }, { "32768", 'D' },
		{ "65536", 'E' }, { "4294967296", 'F' }, { "5000000000", 'G' } };
	static const struct { const char *id; char alt; } r2[] = {
		{ "-5000000000", 'A' }, { "-32769", 'B' }, { "-129", 'C' },
		{ "-128", 'D' }, { "-1", 'E' }, { "0", 'F' }, { "4294967296", 'G' } };
	size_t i;
	int bad = 0;
	for(i = 0; i < sizeof(r1) / sizeof(r1[0]); i++)
		bad += one(&asn_DEF_M1, "M1", r1[i].id, r1[i].alt);
	for(i = 0; i < sizeof(r2) / sizeof(r2[0]); i++)
		bad += one(&asn_DEF_M2, "M2", r2[i].id, r2[i].alt);
	return bad ? 1 : 0;
}
EOF_C

san=""
echo 'int main(void) { return 0; }' > "$tmp/probe.c"
if $cc -fsanitize=undefined -o "$tmp/probe" "$tmp/probe.c" >/dev/null 2>&1; then
	san="-fsanitize=undefined -fno-sanitize-recover=undefined"
fi

for mode in native wide; do
	flags=""
	if [ $mode = wide ]; then flags="-fwide-types"; fi
	d="$tmp/$mode"
	mkdir "$d" || exit 99
	(cd "$d" && "$asn1c" -S "$skel" -gen-PER -gen-OER $flags ../m.asn1 >../gen-$mode.log 2>&1) || {
		echo "FAIL: asn1c ($mode)"; cat "$tmp/gen-$mode.log"; exit 1; }

	for f in "$d"/M[12].c; do
		(cd "$d" && $cc -std=gnu99 -Wall -Wextra -Werror -Wno-unused-parameter -I. -c -o /dev/null "$f") \
			>"$tmp/cc.log" 2>&1 || {
			echo "FAIL: $mode: $f does not compile cleanly"; cat "$tmp/cc.log"; exit 1; }
	done

	cp "$tmp/driver.c" "$d/driver.c"
	srcs=$(cd "$d" && ls *.c | grep -v '^converter-example' | grep -v '^pdu_collection')
	(cd "$d" && $cc -w -O1 $san -I. -o ../driver-$mode $srcs -lm) >"$tmp/cc.log" 2>&1 || {
		echo "FAIL: $mode: cannot build the driver"; cat "$tmp/cc.log"; exit 1; }

	"$tmp/driver-$mode" > "$tmp/actual.raw" 2>"$tmp/stderr"
	rc=$?
	# Windows (MSYS2) writes CRLF line ends.
	tr -d '\r' < "$tmp/actual.raw" > "$tmp/actual-$mode"
	[ -s "$tmp/stderr" ] && { echo "FAIL: $mode: driver diagnostics"; cat "$tmp/stderr"; exit 1; }
	[ $rc -eq 0 ] || { echo "FAIL: $mode: driver"; cat "$tmp/actual-$mode"; exit 1; }
done

cat > "$tmp/expected" <<'EOF_EXP'
M1 id 127 alt VA ok
M1 id 128 alt VB ok
M1 id 32767 alt VC ok
M1 id 32768 alt VD ok
M1 id 65536 alt VE ok
M1 id 4294967296 alt VF ok
M1 id 5000000000 alt VG ok
M2 id -5000000000 alt VA ok
M2 id -32769 alt VB ok
M2 id -129 alt VC ok
M2 id -128 alt VD ok
M2 id -1 alt VE ok
M2 id 0 alt VF ok
M2 id 4294967296 alt VG ok
EOF_EXP
for mode in native wide; do
	diff "$tmp/expected" "$tmp/actual-$mode" >"$tmp/diff" || {
		echo "FAIL: $mode: unexpected output (expected < > actual)"; cat "$tmp/diff"; exit 1; }
done
echo PASS
