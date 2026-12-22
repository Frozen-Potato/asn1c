/*
 * A REAL held in a float and written in place as a member, a CHOICE
 * alternative or an element with an EXPLICIT tag has the tag once in BER and
 * DER (X.690 8.14.2). OER, PER and XER are not affected. The doubled form of
 * an older release is refused, as for INTEGER and ENUMERATED (check 832).
 * See 1631-real-explicit-tag-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <S.h>
#include <Ch.h>
#include <PI.h>
#include <L.h>
#include <TF.h>

static const enum asn_transfer_syntax syntaxes[4] = {
	ATS_DER, ATS_CANONICAL_OER, ATS_UNALIGNED_BASIC_PER,
	ATS_ALIGNED_BASIC_PER };

/* the octets of a value in the four codecs; wide[0] is 0 when -fwide-types
 * writes the same as the default */
static const struct row {
	asn_TYPE_descriptor_t *td;
	const char *xer;
	const char *der_oer_uper_aper[4];
	const char *doubled;	/* the DER with the tag twice, "" if none was */
} rows[] = {
	{ &asn_DEF_S,
	  "<S><e>1.5</e><o>1.5</o><d>1.5</d><i>1.5</i><r>1.5</r><c>1.5</c><x>1.5</x></S>",
	  { "3031a005090380ff03a105090380ff03a205090380ff03830380ff03a407a805090380ff03a505090380ff03a605090380ff03",
	    "e03fc000003fc000003fc000003fc000003fc000003fc00000020780043fc00000",
	    "e0701fe060701fe060701fe060701fe060701fe060701fe0602080701fe060",
	    "e00380ff030380ff030380ff030380ff030380ff030380ff0301040380ff03" },
	  "3039a007a005090380ff03a107a105090380ff03a207a205090380ff03830380ff03a407a805090380ff03a505090380ff03a607a605090380ff03" },
	{ &asn_DEF_S,
	  "<S><e>1.5</e><i>1.5</i><r>1.5</r><c>1.5</c></S>",
	  { "301ca005090380ff03830380ff03a407a805090380ff03a505090380ff03",
	    "003fc000003fc000003fc000003fc00000",
	    "00701fe060701fe060701fe060701fe060",
	    "000380ff030380ff030380ff030380ff03" },
	  "301ea007a005090380ff03830380ff03a407a805090380ff03a505090380ff03" },
	{ &asn_DEF_Ch,
	  "<Ch><a>1.5</a></Ch>",
	  { "a005090380ff03",
	    "803fc00000",
	    "00e03fc0c0",
	    "000380ff03" },
	  "a007a005090380ff03" },
	{ &asn_DEF_Ch,
	  "<Ch><n>1.5</n></Ch>",
	  { "a107a805090380ff03",
	    "813fc00000",
	    "40e03fc0c0",
	    "400380ff03" },
	  "" },
	{ &asn_DEF_PI,
	  "<PI><p>1.5</p><q>3</q></PI>",
	  { "300aa705090380ff03890103",
	    "3fc0000003",
	    "0380ff0360",
	    "0380ff0360" },
	  "300ca707a705090380ff03890103" },
	{ &asn_DEF_L,
	  "<L><REAL>1.5</REAL><REAL>2.5</REAL></L>",
	  { "300ea305090380ff03a305090380ff05",
	    "01023fc0000040200000",
	    "020380ff030380ff05",
	    "020380ff030380ff05" },
	  "" },
};

static void
to_hex(const uint8_t *b, size_t n, char *out) {
	size_t i;
	for(i = 0; i < n; i++) sprintf(out + 2 * i, "%02x", b[i]);
	out[2 * n] = 0;
}

static size_t
from_hex(const char *h, uint8_t *out) {
	size_t i, n = strlen(h) / 2;
	for(i = 0; i < n; i++) {
		unsigned int v;
		sscanf(h + 2 * i, "%2x", &v);
		out[i] = (uint8_t)v;
	}
	return n;
}

static size_t
encode(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
       const void *p, uint8_t *buf, size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, ats, td, p, buf, size);
	asn_enc_rval_t len;
	assert(er.encoded >= 0 && (size_t)er.encoded <= size);
	/* the length is the same when nothing is written */
	len = asn_encode_to_buffer(0, ats, td, p, 0, 0);
	assert(len.encoded == er.encoded);
	return (size_t)er.encoded;
}

static void *
decode(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
       const void *buf, size_t n) {
	void *p = 0;
	asn_dec_rval_t rv = asn_decode(0, ats, td, &p, buf, n);
	assert(rv.code == RC_OK);
	return p;
}

static void
check_row(const struct row *r) {
	void *p, *q;
	uint8_t buf[1024], old[1024];
	char hex[2049];
	size_t n;
	int i;

	p = decode(r->td, ATS_BASIC_XER, r->xer, strlen(r->xer));
	for(i = 0; i < 4; i++) {
		n = encode(r->td, syntaxes[i], p, buf, sizeof(buf));
		to_hex(buf, n, hex);
		if(strcmp(hex, r->der_oer_uper_aper[i])) {
			fprintf(stderr, "%s %d: %s, not %s\n", r->xer, i, hex,
				r->der_oer_uper_aper[i]);
			assert(!"octets");
		}
		q = decode(r->td, syntaxes[i], buf, n);
		assert(r->td->op->compare_struct(r->td, p, q) == 0);
		ASN_STRUCT_FREE(*r->td, q);
	}
	if(r->doubled[0]) {
		void *d = 0;
		asn_dec_rval_t rv;
		n = from_hex(r->doubled, old);
		rv = asn_decode(0, ATS_BER, r->td, &d, old, n);
		assert(rv.code != RC_OK);
		ASN_STRUCT_FREE(*r->td, d);
	}
	ASN_STRUCT_FREE(*r->td, p);
}

/* what random filling makes is read back in all four codecs */
static void
check_random(const asn_TYPE_descriptor_t *td) {
	uint8_t buf[4096];
	int round, i;

	for(round = 0; round < 500; round++) {
		void *p = 0;
		if(asn_random_fill(td, &p, 64) != 0) {
			ASN_STRUCT_FREE(*td, p);
			continue;
		}
		for(i = 0; i < 4; i++) {
			asn_enc_rval_t er = asn_encode_to_buffer(0, syntaxes[i], td,
				p, buf, sizeof(buf));
			void *q;
			if(er.encoded < 0 && i > 1)
				continue;	/* outside the PER-visible size */
			assert(er.encoded >= 0 && (size_t)er.encoded <= sizeof(buf));
			q = decode(td, syntaxes[i], buf, (size_t)er.encoded);
			assert(td->op->compare_struct(td, p, q) == 0);
			ASN_STRUCT_FREE(*td, q);
		}
		ASN_STRUCT_FREE(*td, p);
	}
}

int
main(void) {
	size_t i;

	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++)
		check_row(&rows[i]);
	check_random(&asn_DEF_S);
	check_random(&asn_DEF_Ch);
	check_random(&asn_DEF_PI);
	check_random(&asn_DEF_L);

	printf("OK\n");
	return 0;
}
