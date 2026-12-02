#!/bin/sh

# A DEFAULT above 9223372036854775807 on an INTEGER_t member (a range that
# reaches 2^64-1 is held in an INTEGER_t) was compared as a signed value
# (-Wsign-compare under -Wextra) and installed through the signed setter,
# which stored -1 for 18446744073709551615. The generated callbacks now
# read and write it as an unsigned 64-bit value. Generate, compile with
# warnings as errors (gnu99, and c89 -pedantic), and check at run time that
# a value equal to the DEFAULT is omitted on encode and restored on decode
# (UPER, APER, DER; and OER, DER for a range that also holds -1, which PER
# refuses), that the value
# next to it is encoded, and that -1 is not mistaken for the DEFAULT.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
# $cc may carry flags (e.g. "clang -std=gnu23"): use it unquoted.
cc="${CC:-gcc}"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-dflu64.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT

cat >"$tmp/p.asn1" <<'EOF_ASN'
Dfl DEFINITIONS AUTOMATIC TAGS ::= BEGIN
	P ::= SEQUENCE {
		x INTEGER (0..18446744073709551615) DEFAULT 18446744073709551615,
		y INTEGER (0..18446744073709551615) DEFAULT 10000000000000000000,
		n INTEGER (0..255)
	}END
EOF_ASN

cat >"$tmp/common.h" <<'EOF_C'
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <INTEGER.h>
#include <asn_application.h>

enum { UPER, APER, DER };
#define DER_HOW DER
static int bad;
#define CHECK(c, what) do { if(!(c)) { printf("FAIL: %s\n", what); bad = 1; } } while(0)

static INTEGER_t *
mkint(int neg1, uint64_t v) {
	INTEGER_t *i = calloc(1, sizeof(*i));
	if(neg1 ? asn_int642INTEGER(i, -1) : asn_uint642INTEGER(i, v)) exit(2);
	return i;
}

/* BER does not install a DEFAULT: an absent member reads as the DEFAULT. */
static int
is_dflt(const INTEGER_t *i, uint64_t v, int how) {
	uint64_t u;
	if(!i) return how == DER_HOW;
	return asn_INTEGER2uint64(i, &u) == 0 && u == v;
}

static int
is_u64(const INTEGER_t *i, uint64_t v) {
	uint64_t u;
	return i && asn_INTEGER2uint64(i, &u) == 0 && u == v;
}


static size_t
enc(const asn_TYPE_descriptor_t *td, const void *s, int how, uint8_t *buf, size_t sz) {
	asn_enc_rval_t r;
	if(how == UPER) r = uper_encode_to_buffer(td, 0, s, buf, sz);
	else if(how == APER) r = aper_encode_to_buffer(td, 0, s, buf, sz);
	else r = der_encode_to_buffer(td, s, buf, sz);
	if(r.encoded < 0) return (size_t)-1;
	return how == DER ? (size_t)r.encoded : ((size_t)r.encoded + 7) / 8;
}

static void *
dec(const asn_TYPE_descriptor_t *td, int how, const uint8_t *buf, size_t sz) {
	void *s = 0;
	asn_dec_rval_t r;
	if(how == UPER) r = uper_decode_complete(0, td, &s, buf, sz);
	else if(how == APER) r = aper_decode_complete(0, td, &s, buf, sz);
	else r = ber_decode(0, td, &s, buf, sz);
	if(r.code != RC_OK) return 0;
	return s;
}

EOF_C
cat >"$tmp/dp.c" <<'EOF_C'
#include "common.h"
#include <P.h>

static void
test_p(int how, const char *name) {
	uint8_t b1[64], b2[64], b3[64];
	size_t l1, l2, l3;
	P_t p;
	P_t *d;
	char msg[96];

	memset(&p, 0, sizeof(p));
	p.n = 7;
	/* x = DEFAULT, y = DEFAULT (explicit pointers): both omitted */
	p.x = mkint(0, UINT64_C(18446744073709551615));
	p.y = mkint(0, UINT64_C(10000000000000000000));
	l1 = enc(&asn_DEF_P, &p, how, b1, sizeof(b1));
	/* x = 2^64-2: encoded */
	asn_uint642INTEGER(p.x, UINT64_C(18446744073709551614));
	l2 = enc(&asn_DEF_P, &p, how, b2, sizeof(b2));
	/* y = 10^19 + 1: encoded */
	asn_uint642INTEGER(p.x, UINT64_C(18446744073709551615));
	asn_uint642INTEGER(p.y, UINT64_C(10000000000000000001));
	l3 = enc(&asn_DEF_P, &p, how, b3, sizeof(b3));
	snprintf(msg, sizeof(msg), "%s: encode", name);
	CHECK(l1 != (size_t)-1 && l2 != (size_t)-1 && l3 != (size_t)-1, msg);
	snprintf(msg, sizeof(msg), "%s: DEFAULT omitted (%u vs %u vs %u octets)",
		name, (unsigned)l1, (unsigned)l2, (unsigned)l3);
	CHECK(l1 < l2 && l1 < l3, msg);

	d = dec(&asn_DEF_P, how, b1, l1);
	snprintf(msg, sizeof(msg), "%s: decode DEFAULT", name);
	CHECK(d && d->n == 7 && is_dflt(d->x, UINT64_C(18446744073709551615), how)
		&& is_dflt(d->y, UINT64_C(10000000000000000000), how), msg);
	ASN_STRUCT_FREE(asn_DEF_P, d);
	d = dec(&asn_DEF_P, how, b2, l2);
	snprintf(msg, sizeof(msg), "%s: decode 2^64-2", name);
	CHECK(d && is_u64(d->x, UINT64_C(18446744073709551614))
		&& is_dflt(d->y, UINT64_C(10000000000000000000), how), msg);
	ASN_STRUCT_FREE(asn_DEF_P, d);
	d = dec(&asn_DEF_P, how, b3, l3);
	snprintf(msg, sizeof(msg), "%s: decode y", name);
	CHECK(d && is_dflt(d->x, UINT64_C(18446744073709551615), how)
		&& is_u64(d->y, UINT64_C(10000000000000000001)), msg);
	ASN_STRUCT_FREE(asn_DEF_P, d);
	ASN_STRUCT_RESET(asn_DEF_P, &p);
}

int
main(void) {
	test_p(UPER, "UPER");
	test_p(APER, "APER");
	test_p(DER, "DER");
	if(!bad) printf("driver P OK\n");
	return bad;
}
EOF_C
cat >"$tmp/dq.c" <<'EOF_C'
#include "common.h"
#include <Q.h>

/* Q: the range holds -1; DER and OER (PER is refused for it) */
static void
test_q(int oer) {
	uint8_t b1[64], b2[64], b3[64];
	size_t l1, l2, l3;
	asn_enc_rval_t r;
	asn_dec_rval_t dr;
	Q_t q, *d = 0;
	const char *name = oer ? "OER" : "DER";

	memset(&q, 0, sizeof(q));
	q.n = 7;
	q.x = mkint(0, UINT64_C(18446744073709551615));
	if(oer) {
		r = oer_encode_to_buffer(&asn_DEF_Q, 0, &q, b1, sizeof(b1));
		l1 = (size_t)r.encoded;
	} else l1 = enc(&asn_DEF_Q, &q, DER, b1, sizeof(b1));
	asn_uint642INTEGER(q.x, UINT64_C(18446744073709551614));
	if(oer) {
		r = oer_encode_to_buffer(&asn_DEF_Q, 0, &q, b2, sizeof(b2));
		l2 = (size_t)r.encoded;
	} else l2 = enc(&asn_DEF_Q, &q, DER, b2, sizeof(b2));
	asn_int642INTEGER(q.x, -1);
	if(oer) {
		r = oer_encode_to_buffer(&asn_DEF_Q, 0, &q, b3, sizeof(b3));
		l3 = (size_t)r.encoded;
	} else l3 = enc(&asn_DEF_Q, &q, DER, b3, sizeof(b3));
	printf("%s Q octets: default %u, 2^64-2 %u, -1 %u\n", name,
		(unsigned)l1, (unsigned)l2, (unsigned)l3);
	CHECK(l1 < l2, "Q: DEFAULT omitted");
	CHECK(l1 < l3, "Q: -1 is not the DEFAULT (encoded)");

	if(oer) dr = oer_decode(0, &asn_DEF_Q, (void **)&d, b1, l1);
	else dr = ber_decode(0, &asn_DEF_Q, (void **)&d, b1, l1);
	CHECK(dr.code == RC_OK && d
		&& is_dflt(d->x, UINT64_C(18446744073709551615), oer ? UPER : DER),
		"Q: decode DEFAULT");
	ASN_STRUCT_FREE(asn_DEF_Q, d);
	d = 0;
	if(oer) dr = oer_decode(0, &asn_DEF_Q, (void **)&d, b3, l3);
	else dr = ber_decode(0, &asn_DEF_Q, (void **)&d, b3, l3);
	{
		int64_t v = 0;
		CHECK(dr.code == RC_OK && d && d->x && asn_INTEGER2int64(d->x, &v) == 0
			&& v == -1, "Q: decode -1");
	}
	ASN_STRUCT_FREE(asn_DEF_Q, d);
	ASN_STRUCT_RESET(asn_DEF_Q, &q);
}

int
main(void) {
	test_q(0);
	test_q(1);
	if(!bad) printf("driver Q OK\n");
	return bad;
}
EOF_C
fail=0
# P: PER and BER/DER; Q: OER and DER (generated without PER).
mkdir "$tmp/g" "$tmp/q"
(cd "$tmp/g" && "$asn1c" -S "$skel" -gen-PER ../p.asn1 >../gen.log 2>&1) || {
	echo "FAIL: asn1c P"; cat "$tmp/gen.log"; exit 1; }
# Q lives in its own module here: the PER-less generation of the same file
# would refuse nothing, but P's ranges are not the point of it.
cat >"$tmp/q2.asn1" <<'EOF_ASN'
DflQ DEFINITIONS AUTOMATIC TAGS ::= BEGIN
	Q ::= SEQUENCE {
		x INTEGER (-1..18446744073709551615) DEFAULT 18446744073709551615,
		n INTEGER (0..255)
	}
END
EOF_ASN
(cd "$tmp/q" && "$asn1c" -S "$skel" -gen-OER -no-gen-PER ../q2.asn1 >../genq.log 2>&1) || {
	echo "FAIL: asn1c Q"; cat "$tmp/genq.log"; exit 1; }

for f in P Q; do
	d=g; [ $f = Q ] && d=q
	$cc -std=gnu99 -Wall -Wextra -Wno-unused-parameter -Werror -I"$skel" -I"$tmp/$d" \
		-c "$tmp/$d/$f.c" -o "$tmp/$d/$f.o" 2>"$tmp/cc.err" || {
		echo "FAIL: $f.c does not compile with -std=gnu99 -Wall -Wextra -Werror"
		cat "$tmp/cc.err"; fail=1; }
	$cc -std=c89 -pedantic -Wall -Wextra -Wno-long-long -Wno-unused-parameter -Werror \
		-I"$skel" -I"$tmp/$d" -c "$tmp/$d/$f.c" -o "$tmp/$d/$f.o" 2>"$tmp/cc.err" || {
		echo "FAIL: $f.c does not compile with -std=c89 -pedantic -Werror"
		cat "$tmp/cc.err"; fail=1; }
done
[ $fail = 0 ] || exit 1

# The runtime.
srcs=$(cd "$tmp/g" && ls *.c | grep -v '^converter-example' | grep -v '^pdu_collection')
(cd "$tmp/g" && $cc -w -O1 -I. -I"$tmp" -o ../dp ../dp.c $srcs -lm) >"$tmp/cc.log" 2>&1 || {
	echo "FAIL: driver P does not build"; cat "$tmp/cc.log"; exit 1; }
srcs=$(cd "$tmp/q" && ls *.c | grep -v '^converter-example' | grep -v '^pdu_collection')
(cd "$tmp/q" && $cc -w -O1 -I. -I"$tmp" -o ../dq ../dq.c $srcs -lm) >"$tmp/cc.log" 2>&1 || {
	echo "FAIL: driver Q does not build"; cat "$tmp/cc.log"; exit 1; }
"$tmp/dp" >"$tmp/dp.out" 2>&1 || { echo "FAIL: driver P"; cat "$tmp/dp.out"; exit 1; }
"$tmp/dq" >"$tmp/dq.out" 2>&1 || { echo "FAIL: driver Q"; cat "$tmp/dq.out"; exit 1; }
cat "$tmp/dp.out" "$tmp/dq.out"
echo "OK"
