#!/bin/sh

# The generated constraint check of an extensible INTEGER value constraint
# accepts every value: X.680 allows values outside the root of an extensible
# constraint and PER encodes them as extension values. A non-extensible
# constraint keeps rejecting them. Generate with PER, build with warnings as
# errors, native and with -fwide-types, and check: asn_check_constraints()
# for a value inside and outside the root of each type, and the UPER and APER
# round trip of every value (the decoder runs the check as well).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
# $cc may carry flags (e.g. "clang -std=gnu23"): use it unquoted.
cc="${CC:-gcc}"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-int-ext.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT

cat > "$tmp/m.asn1" <<'EOF_ASN'
TestExt DEFINITIONS AUTOMATIC TAGS ::= BEGIN
  TA ::= INTEGER (0..10, ...)
  TB ::= INTEGER (0..10, ..., 20..30)
  TC ::= INTEGER (0..10)
  TD ::= INTEGER (-5..5, ...)
  TE ::= TA
  TF ::= INTEGER (0..10) (2..5, ...)
  TG ::= INTEGER (0..10, ...) (2..5)
  TS ::= SEQUENCE { a INTEGER (0..10, ...), b INTEGER (0..10) }
END
EOF_ASN

cat > "$tmp/driver.c" <<'EOF_C'
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <TA.h>
#include <TB.h>
#include <TC.h>
#include <TD.h>
#include <TE.h>
#include <TF.h>
#include <TG.h>
#include <TS.h>

/* An extensible INTEGER is an INTEGER_t with -fwide-types, others stay native */
#ifdef WIDE
#define SETW(p, v) (void)asn_long2INTEGER(&(p), (v))
#define GETW(p, v) (void)asn_INTEGER2long(&(p), &(v))
#else
#define SETW(p, v) ((p) = (v))
#define GETW(p, v) ((v) = (p))
#endif
#define SETN(p, v) ((p) = (v))
#define GETN(p, v) ((v) = (p))

static int
chk(const asn_TYPE_descriptor_t *td, const void *obj) {
	char err[128];
	size_t errlen = sizeof(err);
	return asn_check_constraints(td, obj, err, &errlen) ? -1 : 0;
}

/* check result, then UPER and APER: encoded size or -1, decoded value */
static void
run(const char *name, const asn_TYPE_descriptor_t *td, void *obj,
    void *(*mk)(void), long (*get)(const void *), long v) {
	enum asn_transfer_syntax syn[2] = { ATS_UNALIGNED_BASIC_PER,
					    ATS_ALIGNED_BASIC_PER };
	const char *sn[2] = { "uper", "aper" };
	int i;

	printf("%s %ld chk=%d", name, v, chk(td, obj));
	for(i = 0; i < 2; i++) {
		uint8_t buf[64];
		asn_enc_rval_t er;
		asn_dec_rval_t dr;
		void *back = 0;

		er = asn_encode_to_buffer(0, syn[i], td, obj, buf, sizeof(buf));
		printf(" %s=", sn[i]);
		if(er.encoded < 0) {
			printf("ERR");
			continue;
		}
		dr = asn_decode(0, syn[i], td, &back, buf, (size_t)er.encoded);
		if(dr.code != RC_OK) {
			printf("DECERR");
		} else {
			printf("%s", get(back) == get(obj) ? "same" : "DIFF");
		}
		if(back) ASN_STRUCT_FREE(*td, back);
	}
	printf("\n");
	(void)mk;
}

#define SIMPLE(T, K)							\
static long get_##T(const void *p) {					\
	long v;								\
	GET##K(*(const T##_t *)p, v);					\
	return v;							\
}									\
static void do_##T(long v) {						\
	T##_t x;							\
	memset(&x, 0, sizeof(x));					\
	SET##K(x, v);							\
	run(#T, &asn_DEF_##T, &x, 0, get_##T, v);			\
	ASN_STRUCT_RESET(asn_DEF_##T, &x);				\
}

SIMPLE(TA, W) SIMPLE(TB, W) SIMPLE(TC, N) SIMPLE(TD, W) SIMPLE(TE, W)
SIMPLE(TF, W) SIMPLE(TG, N)

static long get_TS(const void *p) {
	long v;
	GETW(((const TS_t *)p)->a, v);
	return v;
}
static void do_TS(long v) {
	TS_t x;
	memset(&x, 0, sizeof(x));
	SETW(x.a, v);
	SETN(x.b, 5);
	run("TS.a", &asn_DEF_TS, &x, 0, get_TS, v);
	ASN_STRUCT_RESET(asn_DEF_TS, &x);
}

int
main(void) {
	static const long vals[] = { -1000, -6, -1, 0, 5, 10, 11, 25, 100, 70000 };
	size_t i;
	for(i = 0; i < sizeof(vals) / sizeof(vals[0]); i++) {
		do_TA(vals[i]); do_TB(vals[i]); do_TC(vals[i]); do_TD(vals[i]);
		do_TE(vals[i]); do_TF(vals[i]); do_TG(vals[i]); do_TS(vals[i]);
	}
	return 0;
}
EOF_C

san=""
echo 'int main(void) { return 0; }' > "$tmp/probe.c"
if $cc -fsanitize=undefined -o "$tmp/probe" "$tmp/probe.c" >/dev/null 2>&1; then
	san="-fsanitize=undefined -fno-sanitize-recover=undefined"
fi

for mode in native wide; do
	flags=""
	defs=""
	if [ $mode = wide ]; then flags="-fwide-types"; defs="-DWIDE"; fi
	d="$tmp/$mode"
	mkdir "$d" || exit 99
	(cd "$d" && "$asn1c" -S "$skel" -gen-PER $flags ../m.asn1 >../gen-$mode.log 2>&1) || {
		echo "FAIL: asn1c ($mode)"; cat "$tmp/gen-$mode.log"; exit 1; }

	for f in "$d"/T[A-Z].c; do
		(cd "$d" && $cc -std=gnu99 -Wall -Wextra -Werror -Wno-unused-parameter -I. -c -o /dev/null "$f") \
			>"$tmp/cc.log" 2>&1 || {
			echo "FAIL: $mode: $f does not compile cleanly"; cat "$tmp/cc.log"; exit 1; }
	done

	cp "$tmp/driver.c" "$d/driver.c"
	srcs=$(cd "$d" && ls *.c | grep -v '^converter-example' | grep -v '^pdu_collection')
	(cd "$d" && $cc -w -O1 $san $defs -I. -o ../driver-$mode $srcs -lm) >"$tmp/cc.log" 2>&1 || {
		echo "FAIL: $mode: cannot build the driver"; cat "$tmp/cc.log"; exit 1; }

	"$tmp/driver-$mode" > "$tmp/actual.raw" 2>"$tmp/stderr" || {
		echo "FAIL: $mode: driver"; cat "$tmp/stderr"; exit 1; }
	# Windows (MSYS2) writes CRLF line ends.
	tr -d '\r' < "$tmp/actual.raw" > "$tmp/actual-$mode"
	[ -s "$tmp/stderr" ] && { echo "FAIL: $mode: driver diagnostics"; cat "$tmp/stderr"; exit 1; }
done

# Same results with and without -fwide-types.
diff "$tmp/actual-native" "$tmp/actual-wide" >"$tmp/diff" || {
	echo "FAIL: native and wide results differ (native < > wide)"; cat "$tmp/diff"; exit 1; }

cp "$tmp/actual-native" "$tmp/actual"
cat > "$tmp/expected" <<'EOF_EXP'
TA -1000 chk=0 uper=same aper=same
TB -1000 chk=0 uper=same aper=same
TC -1000 chk=-1 uper=ERR aper=ERR
TD -1000 chk=0 uper=same aper=same
TE -1000 chk=0 uper=same aper=same
TF -1000 chk=0 uper=same aper=same
TG -1000 chk=-1 uper=ERR aper=ERR
TS.a -1000 chk=0 uper=same aper=same
TA -6 chk=0 uper=same aper=same
TB -6 chk=0 uper=same aper=same
TC -6 chk=-1 uper=ERR aper=ERR
TD -6 chk=0 uper=same aper=same
TE -6 chk=0 uper=same aper=same
TF -6 chk=0 uper=same aper=same
TG -6 chk=-1 uper=ERR aper=ERR
TS.a -6 chk=0 uper=same aper=same
TA -1 chk=0 uper=same aper=same
TB -1 chk=0 uper=same aper=same
TC -1 chk=-1 uper=ERR aper=ERR
TD -1 chk=0 uper=same aper=same
TE -1 chk=0 uper=same aper=same
TF -1 chk=0 uper=same aper=same
TG -1 chk=-1 uper=ERR aper=ERR
TS.a -1 chk=0 uper=same aper=same
TA 0 chk=0 uper=same aper=same
TB 0 chk=0 uper=same aper=same
TC 0 chk=0 uper=same aper=same
TD 0 chk=0 uper=same aper=same
TE 0 chk=0 uper=same aper=same
TF 0 chk=0 uper=same aper=same
TG 0 chk=-1 uper=ERR aper=ERR
TS.a 0 chk=0 uper=same aper=same
TA 5 chk=0 uper=same aper=same
TB 5 chk=0 uper=same aper=same
TC 5 chk=0 uper=same aper=same
TD 5 chk=0 uper=same aper=same
TE 5 chk=0 uper=same aper=same
TF 5 chk=0 uper=same aper=same
TG 5 chk=0 uper=same aper=same
TS.a 5 chk=0 uper=same aper=same
TA 10 chk=0 uper=same aper=same
TB 10 chk=0 uper=same aper=same
TC 10 chk=0 uper=same aper=same
TD 10 chk=0 uper=same aper=same
TE 10 chk=0 uper=same aper=same
TF 10 chk=0 uper=same aper=same
TG 10 chk=-1 uper=ERR aper=ERR
TS.a 10 chk=0 uper=same aper=same
TA 11 chk=0 uper=same aper=same
TB 11 chk=0 uper=same aper=same
TC 11 chk=-1 uper=ERR aper=ERR
TD 11 chk=0 uper=same aper=same
TE 11 chk=0 uper=same aper=same
TF 11 chk=0 uper=same aper=same
TG 11 chk=-1 uper=ERR aper=ERR
TS.a 11 chk=0 uper=same aper=same
TA 25 chk=0 uper=same aper=same
TB 25 chk=0 uper=same aper=same
TC 25 chk=-1 uper=ERR aper=ERR
TD 25 chk=0 uper=same aper=same
TE 25 chk=0 uper=same aper=same
TF 25 chk=0 uper=same aper=same
TG 25 chk=-1 uper=ERR aper=ERR
TS.a 25 chk=0 uper=same aper=same
TA 100 chk=0 uper=same aper=same
TB 100 chk=0 uper=same aper=same
TC 100 chk=-1 uper=ERR aper=ERR
TD 100 chk=0 uper=same aper=same
TE 100 chk=0 uper=same aper=same
TF 100 chk=0 uper=same aper=same
TG 100 chk=-1 uper=ERR aper=ERR
TS.a 100 chk=0 uper=same aper=same
TA 70000 chk=0 uper=same aper=same
TB 70000 chk=0 uper=same aper=same
TC 70000 chk=-1 uper=ERR aper=ERR
TD 70000 chk=0 uper=same aper=same
TE 70000 chk=0 uper=same aper=same
TF 70000 chk=0 uper=same aper=same
TG 70000 chk=-1 uper=ERR aper=ERR
TS.a 70000 chk=0 uper=same aper=same
EOF_EXP

diff "$tmp/expected" "$tmp/actual" >"$tmp/diff" || {
	echo "FAIL: results differ (expected < > actual)"; cat "$tmp/diff"; exit 1; }

echo "OK"
