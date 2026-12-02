#!/bin/sh

# The generated constraint check of an INTEGER whose bounds no C integer type
# holds (outside -2^63..2^64-1, or a range with a negative bound and one
# above 2^63-1; a semi-constrained range (lb..MAX) with lb above 2^63-1)
# compares the INTEGER_t by value with asn_INTEGER_cmp_bound().
# The check used to compare against truncated C constants. With OER alone
# such ranges are accepted: generate, compile the result with warnings as
# errors, and ask asn_check_constraints() about the bounds, the values next to
# them and one in the middle. The OER octets of every value are listed as
# well: they are the same as before the check was fixed (the OER encoder does
# not check the range).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
# $cc may carry flags (e.g. "clang -std=gnu23"): use it unquoted.
cc="${CC:-gcc}"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-int-wide.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT

cat > "$tmp/m.asn1" <<'EOF_ASN'
TestWide DEFINITIONS AUTOMATIC TAGS ::= BEGIN
  TA ::= INTEGER (0..18446744073709551616)
  TB ::= INTEGER (1..18446744073709551616)
  TE ::= INTEGER (18446744073709551616..18446744073709551620)
  TF ::= INTEGER (-9223372036854775809..0)
  TG ::= INTEGER (-1..18446744073709551615)
  TI ::= INTEGER (-100000000000000000000000000000..100000000000000000000000000000)
  TJ ::= INTEGER (0..170141183460469231731687303715884105727)
  TK ::= INTEGER (-170141183460469231731687303715884105728..0)
  TU ::= INTEGER (0..5 | 18446744073709551616..18446744073709551625)
  TX ::= INTEGER (0..18446744073709551616, ...)
  TM ::= INTEGER (-1..9223372036854775808)
  TN ::= INTEGER (9223372036854775808..MAX)
  TS ::= SEQUENCE { a INTEGER (0..1), v INTEGER (18446744073709551616..18446744073709551620) }
END
EOF_ASN

cat > "$tmp/driver.c" <<'EOF_C'
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <TA.h>
#include <TB.h>
#include <TE.h>
#include <TF.h>
#include <TG.h>
#include <TI.h>
#include <TJ.h>
#include <TK.h>
#include <TU.h>
#include <TX.h>
#include <TM.h>
#include <TN.h>
#include <TS.h>

/* type, value label, the value as hex octets (two's complement) */
static const struct {
	const char *type;
	const char *label;
	const char *hex;
} cases[] = {
	{ "TA", "m1", "ff" },
	{ "TA", "p0", "00" },
	{ "TA", "p1", "01" },
	{ "TA", "p9223372036854775808", "008000000000000000" },
	{ "TA", "p18446744073709551615", "00ffffffffffffffff" },
	{ "TA", "p18446744073709551616", "010000000000000000" },
	{ "TA", "p18446744073709551617", "010000000000000001" },
	{ "TB", "p0", "00" },
	{ "TB", "p1", "01" },
	{ "TB", "p2", "02" },
	{ "TB", "p9223372036854775808", "008000000000000000" },
	{ "TB", "p18446744073709551615", "00ffffffffffffffff" },
	{ "TB", "p18446744073709551616", "010000000000000000" },
	{ "TB", "p18446744073709551617", "010000000000000001" },
	{ "TE", "p18446744073709551615", "00ffffffffffffffff" },
	{ "TE", "p18446744073709551616", "010000000000000000" },
	{ "TE", "p18446744073709551617", "010000000000000001" },
	{ "TE", "p18446744073709551618", "010000000000000002" },
	{ "TE", "p18446744073709551619", "010000000000000003" },
	{ "TE", "p18446744073709551620", "010000000000000004" },
	{ "TE", "p18446744073709551621", "010000000000000005" },
	{ "TF", "m9223372036854775810", "ff7ffffffffffffffe" },
	{ "TF", "m9223372036854775809", "ff7fffffffffffffff" },
	{ "TF", "m9223372036854775808", "8000000000000000" },
	{ "TF", "m4611686018427387905", "bfffffffffffffff" },
	{ "TF", "m1", "ff" },
	{ "TF", "p0", "00" },
	{ "TF", "p1", "01" },
	{ "TG", "m2", "fe" },
	{ "TG", "m1", "ff" },
	{ "TG", "p0", "00" },
	{ "TG", "p9223372036854775807", "7fffffffffffffff" },
	{ "TG", "p18446744073709551614", "00fffffffffffffffe" },
	{ "TG", "p18446744073709551615", "00ffffffffffffffff" },
	{ "TG", "p18446744073709551616", "010000000000000000" },
	{ "TI", "m100000000000000000000000000001", "febce1f051928de8355fffffff" },
	{ "TI", "m100000000000000000000000000000", "febce1f051928de83560000000" },
	{ "TI", "m99999999999999999999999999999", "febce1f051928de83560000001" },
	{ "TI", "p0", "00" },
	{ "TI", "p99999999999999999999999999999", "01431e0fae6d7217ca9fffffff" },
	{ "TI", "p100000000000000000000000000000", "01431e0fae6d7217caa0000000" },
	{ "TI", "p100000000000000000000000000001", "01431e0fae6d7217caa0000001" },
	{ "TJ", "m1", "ff" },
	{ "TJ", "p0", "00" },
	{ "TJ", "p1", "01" },
	{ "TJ", "p85070591730234615865843651857942052863", "3fffffffffffffffffffffffffffffff" },
	{ "TJ", "p170141183460469231731687303715884105726", "7ffffffffffffffffffffffffffffffe" },
	{ "TJ", "p170141183460469231731687303715884105727", "7fffffffffffffffffffffffffffffff" },
	{ "TJ", "p170141183460469231731687303715884105728", "0080000000000000000000000000000000" },
	{ "TK", "m170141183460469231731687303715884105729", "ff7fffffffffffffffffffffffffffffff" },
	{ "TK", "m170141183460469231731687303715884105728", "80000000000000000000000000000000" },
	{ "TK", "m170141183460469231731687303715884105727", "80000000000000000000000000000001" },
	{ "TK", "m85070591730234615865843651857942052864", "c0000000000000000000000000000000" },
	{ "TK", "m1", "ff" },
	{ "TK", "p0", "00" },
	{ "TK", "p1", "01" },
	{ "TU", "m1", "ff" },
	{ "TU", "p0", "00" },
	{ "TU", "p1", "01" },
	{ "TU", "p2", "02" },
	{ "TU", "p4", "04" },
	{ "TU", "p5", "05" },
	{ "TU", "p6", "06" },
	{ "TU", "p18446744073709551615", "00ffffffffffffffff" },
	{ "TU", "p18446744073709551616", "010000000000000000" },
	{ "TU", "p18446744073709551617", "010000000000000001" },
	{ "TU", "p18446744073709551620", "010000000000000004" },
	{ "TU", "p18446744073709551624", "010000000000000008" },
	{ "TU", "p18446744073709551625", "010000000000000009" },
	{ "TU", "p18446744073709551626", "01000000000000000a" },
	{ "TX", "m1", "ff" },
	{ "TX", "p0", "00" },
	{ "TX", "p1", "01" },
	{ "TX", "p9223372036854775808", "008000000000000000" },
	{ "TX", "p18446744073709551615", "00ffffffffffffffff" },
	{ "TX", "p18446744073709551616", "010000000000000000" },
	{ "TX", "p18446744073709551617", "010000000000000001" },
	{ "TS", "p18446744073709551615", "00ffffffffffffffff" },
	{ "TS", "p18446744073709551616", "010000000000000000" },
	{ "TS", "p18446744073709551617", "010000000000000001" },
	{ "TS", "p18446744073709551618", "010000000000000002" },
	{ "TS", "p18446744073709551619", "010000000000000003" },
	{ "TS", "p18446744073709551620", "010000000000000004" },
	{ "TS", "p18446744073709551621", "010000000000000005" },
	{ "TM", "m2", "fe" },
	{ "TM", "m1", "ff" },
	{ "TM", "p0", "00" },
	{ "TM", "p9223372036854775807", "7fffffffffffffff" },
	{ "TM", "p9223372036854775808", "008000000000000000" },
	{ "TM", "p9223372036854775809", "008000000000000001" },
	{ "TN", "m1", "ff" },
	{ "TN", "p0", "00" },
	{ "TN", "p9223372036854775807", "7fffffffffffffff" },
	{ "TN", "p9223372036854775808", "008000000000000000" },
	{ "TN", "p18446744073709551615", "00ffffffffffffffff" },
	{ "TN", "p18446744073709551616", "010000000000000000" },
	{ "TA", "nonmin-00-00-05", "000005" },
	{ "TA", "empty-is-zero", "" },
	{ "TB", "empty-is-zero", "" },
	{ "TG", "nonmin-ff-ff-ff", "ffffff" },
};

static const struct {
	const char *name;
	const asn_TYPE_descriptor_t *td;
} types[] = {
	{ "TA", &asn_DEF_TA }, { "TB", &asn_DEF_TB }, { "TE", &asn_DEF_TE },
	{ "TF", &asn_DEF_TF }, { "TG", &asn_DEF_TG }, { "TI", &asn_DEF_TI },
	{ "TJ", &asn_DEF_TJ }, { "TK", &asn_DEF_TK }, { "TU", &asn_DEF_TU },
	{ "TX", &asn_DEF_TX }, { "TM", &asn_DEF_TM },
	{ "TN", &asn_DEF_TN }, { "TS", &asn_DEF_TS }
};

int
main(void) {
	size_t n, t, i;

	for(n = 0; n < sizeof(cases) / sizeof(cases[0]); n++) {
		const asn_TYPE_descriptor_t *td = 0;
		uint8_t val[32];
		uint8_t out[80];
		char err[128];
		size_t errlen = sizeof(err);
		size_t len = strlen(cases[n].hex) / 2;
		asn_enc_rval_t r;
		TS_t seq;
		INTEGER_t num;
		void *obj;
		int chk;

		for(t = 0; t < sizeof(types) / sizeof(types[0]); t++)
			if(!strcmp(types[t].name, cases[n].type))
				td = types[t].td;
		if(!td || len > sizeof(val)) return 2;
		for(i = 0; i < len; i++) {
			unsigned int b;
			if(sscanf(cases[n].hex + 2 * i, "%2x", &b) != 1) return 2;
			val[i] = (uint8_t)b;
		}
		memset(&num, 0, sizeof(num));
		memset(&seq, 0, sizeof(seq));
		if(td == &asn_DEF_TS) {
			seq.a = 1;
			seq.v.buf = val;
			seq.v.size = len;
			obj = &seq;
		} else {
			num.buf = val;
			num.size = len;
			obj = &num;
		}
		chk = asn_check_constraints(td, obj, err, &errlen);
		r = asn_encode_to_buffer(0, ATS_BASIC_OER, td, obj, out, sizeof(out));
		printf("%s %s chk=%d oer=", cases[n].type, cases[n].label, chk ? -1 : 0);
		if(r.encoded < 0) {
			printf("ERR");
		} else {
			for(i = 0; i < (size_t)r.encoded; i++) printf("%02x", out[i]);
		}
		printf("\n");
	}
	return 0;
}
EOF_C

cat > "$tmp/expected" <<'EOF_EXP'
TA m1 chk=-1 oer=ERR
TA p0 chk=0 oer=0100
TA p1 chk=0 oer=0101
TA p9223372036854775808 chk=0 oer=088000000000000000
TA p18446744073709551615 chk=0 oer=08ffffffffffffffff
TA p18446744073709551616 chk=0 oer=09010000000000000000
TA p18446744073709551617 chk=-1 oer=09010000000000000001
TB p0 chk=-1 oer=0100
TB p1 chk=0 oer=0101
TB p2 chk=0 oer=0102
TB p9223372036854775808 chk=0 oer=088000000000000000
TB p18446744073709551615 chk=0 oer=08ffffffffffffffff
TB p18446744073709551616 chk=0 oer=09010000000000000000
TB p18446744073709551617 chk=-1 oer=09010000000000000001
TE p18446744073709551615 chk=-1 oer=08ffffffffffffffff
TE p18446744073709551616 chk=0 oer=09010000000000000000
TE p18446744073709551617 chk=0 oer=09010000000000000001
TE p18446744073709551618 chk=0 oer=09010000000000000002
TE p18446744073709551619 chk=0 oer=09010000000000000003
TE p18446744073709551620 chk=0 oer=09010000000000000004
TE p18446744073709551621 chk=-1 oer=09010000000000000005
TF m9223372036854775810 chk=-1 oer=09ff7ffffffffffffffe
TF m9223372036854775809 chk=0 oer=09ff7fffffffffffffff
TF m9223372036854775808 chk=0 oer=088000000000000000
TF m4611686018427387905 chk=0 oer=08bfffffffffffffff
TF m1 chk=0 oer=01ff
TF p0 chk=0 oer=0100
TF p1 chk=-1 oer=0101
TG m2 chk=-1 oer=01fe
TG m1 chk=0 oer=01ff
TG p0 chk=0 oer=0100
TG p9223372036854775807 chk=0 oer=087fffffffffffffff
TG p18446744073709551614 chk=0 oer=0900fffffffffffffffe
TG p18446744073709551615 chk=0 oer=0900ffffffffffffffff
TG p18446744073709551616 chk=-1 oer=09010000000000000000
TI m100000000000000000000000000001 chk=-1 oer=0dfebce1f051928de8355fffffff
TI m100000000000000000000000000000 chk=0 oer=0dfebce1f051928de83560000000
TI m99999999999999999999999999999 chk=0 oer=0dfebce1f051928de83560000001
TI p0 chk=0 oer=0100
TI p99999999999999999999999999999 chk=0 oer=0d01431e0fae6d7217ca9fffffff
TI p100000000000000000000000000000 chk=0 oer=0d01431e0fae6d7217caa0000000
TI p100000000000000000000000000001 chk=-1 oer=0d01431e0fae6d7217caa0000001
TJ m1 chk=-1 oer=ERR
TJ p0 chk=0 oer=0100
TJ p1 chk=0 oer=0101
TJ p85070591730234615865843651857942052863 chk=0 oer=103fffffffffffffffffffffffffffffff
TJ p170141183460469231731687303715884105726 chk=0 oer=107ffffffffffffffffffffffffffffffe
TJ p170141183460469231731687303715884105727 chk=0 oer=107fffffffffffffffffffffffffffffff
TJ p170141183460469231731687303715884105728 chk=-1 oer=1080000000000000000000000000000000
TK m170141183460469231731687303715884105729 chk=-1 oer=11ff7fffffffffffffffffffffffffffffff
TK m170141183460469231731687303715884105728 chk=0 oer=1080000000000000000000000000000000
TK m170141183460469231731687303715884105727 chk=0 oer=1080000000000000000000000000000001
TK m85070591730234615865843651857942052864 chk=0 oer=10c0000000000000000000000000000000
TK m1 chk=0 oer=01ff
TK p0 chk=0 oer=0100
TK p1 chk=-1 oer=0101
TU m1 chk=-1 oer=ERR
TU p0 chk=0 oer=0100
TU p1 chk=0 oer=0101
TU p2 chk=0 oer=0102
TU p4 chk=0 oer=0104
TU p5 chk=0 oer=0105
TU p6 chk=-1 oer=0106
TU p18446744073709551615 chk=-1 oer=08ffffffffffffffff
TU p18446744073709551616 chk=0 oer=09010000000000000000
TU p18446744073709551617 chk=0 oer=09010000000000000001
TU p18446744073709551620 chk=0 oer=09010000000000000004
TU p18446744073709551624 chk=0 oer=09010000000000000008
TU p18446744073709551625 chk=0 oer=09010000000000000009
TU p18446744073709551626 chk=-1 oer=0901000000000000000a
TX m1 chk=0 oer=01ff
TX p0 chk=0 oer=0100
TX p1 chk=0 oer=0101
TX p9223372036854775808 chk=0 oer=09008000000000000000
TX p18446744073709551615 chk=0 oer=0900ffffffffffffffff
TX p18446744073709551616 chk=0 oer=09010000000000000000
TX p18446744073709551617 chk=0 oer=09010000000000000001
TS p18446744073709551615 chk=-1 oer=0108ffffffffffffffff
TS p18446744073709551616 chk=0 oer=0109010000000000000000
TS p18446744073709551617 chk=0 oer=0109010000000000000001
TS p18446744073709551618 chk=0 oer=0109010000000000000002
TS p18446744073709551619 chk=0 oer=0109010000000000000003
TS p18446744073709551620 chk=0 oer=0109010000000000000004
TS p18446744073709551621 chk=-1 oer=0109010000000000000005
TM m2 chk=-1 oer=01fe
TM m1 chk=0 oer=01ff
TM p0 chk=0 oer=0100
TM p9223372036854775807 chk=0 oer=087fffffffffffffff
TM p9223372036854775808 chk=0 oer=09008000000000000000
TM p9223372036854775809 chk=-1 oer=09008000000000000001
TN m1 chk=-1 oer=ERR
TN p0 chk=-1 oer=0100
TN p9223372036854775807 chk=-1 oer=087fffffffffffffff
TN p9223372036854775808 chk=0 oer=088000000000000000
TN p18446744073709551615 chk=0 oer=08ffffffffffffffff
TN p18446744073709551616 chk=0 oer=09010000000000000000
TA nonmin-00-00-05 chk=0 oer=0105
TA empty-is-zero chk=0 oer=ERR
TB empty-is-zero chk=-1 oer=ERR
TG nonmin-ff-ff-ff chk=0 oer=01ff
EOF_EXP

mkdir "$tmp/c" || exit 99
(cd "$tmp/c" && "$asn1c" -S "$skel" -gen-OER -no-gen-PER ../m.asn1 >../gen.log 2>&1) || {
	echo "FAIL: asn1c"; cat "$tmp/gen.log"; exit 1; }

# The generated sources must compile without a single warning (the truncated
# constants used to draw "integer constant is too large").
for f in "$tmp"/c/T[A-Z].c; do
	(cd "$tmp/c" && $cc -std=gnu99 -Wall -Wextra -Werror -Wno-unused-parameter -I. -c -o /dev/null "$f") \
		>"$tmp/cc.log" 2>&1 || {
		echo "FAIL: $f does not compile cleanly"; cat "$tmp/cc.log"; exit 1; }
done

san=""
echo 'int main(void) { return 0; }' > "$tmp/probe.c"
if $cc -fsanitize=undefined -o "$tmp/probe" "$tmp/probe.c" >/dev/null 2>&1; then
	san="-fsanitize=undefined -fno-sanitize-recover=undefined"
fi

cp "$tmp/driver.c" "$tmp/c/driver.c"
srcs=$(cd "$tmp/c" && ls *.c | grep -v '^converter-example' | grep -v '^pdu_collection')
(cd "$tmp/c" && $cc -w -O1 $san -I. -o ../driver $srcs -lm) >"$tmp/cc.log" 2>&1 || {
	echo "FAIL: cannot build the driver"; cat "$tmp/cc.log"; exit 1; }

"$tmp/driver" > "$tmp/actual.raw" 2>"$tmp/stderr" || {
	echo "FAIL: driver"; cat "$tmp/stderr"; exit 1; }
# Windows (MSYS2) writes CRLF line ends.
tr -d '\r' < "$tmp/actual.raw" > "$tmp/actual"
[ -s "$tmp/stderr" ] && { echo "FAIL: driver diagnostics"; cat "$tmp/stderr"; exit 1; }

# The generated code must use the value comparison, not truncated constants.
grep -q asn_INTEGER_cmp_bound "$tmp/c/TA.c" || { echo "FAIL: TA does not use asn_INTEGER_cmp_bound"; exit 1; }

diff "$tmp/expected" "$tmp/actual" >"$tmp/diff" || {
	echo "FAIL: results differ (expected < > actual)"; cat "$tmp/diff"; exit 1; }

echo "OK"
