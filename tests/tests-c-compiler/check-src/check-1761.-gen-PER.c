/*
 * An extensible SIZE whose root has no upper bound below 64K: a length outside
 * the root was written with extension bit 0, and a SEQUENCE OF / SET OF with
 * no upper bound at all was written with bit 1 for a length inside the root.
 * X.691 16.6, 17.3, 20.4 and 30.4: the bit is 1 exactly if the length is not
 * within the range of the extension root, and the length is then encoded as
 * a semi-constrained whole number. See
 * 1761-per-extensible-size-wide-root-OK.asn1.
 * The expected octets are worked from the clauses of X.691 quoted above and
 * in the module; they were not taken from the library.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <T-NB.h>
#include <T-O7e.h>
#include <T-OXm.h>
#include <T-BXm.h>
#include <T-IXm.h>
#include <T-NXm.h>
#include <T-PXm.h>
#include <T-VXm.h>
#include <T-MXm.h>
#include <T-UXm.h>
#include <T-AXm.h>
#include <T-LXm.h>
#include <T-SXm.h>
#include <T-OX7.h>
#include <T-BX7.h>
#include <T-IX7.h>
#include <T-NX7.h>
#include <T-PX7.h>
#include <T-VX7.h>
#include <T-MX7.h>
#include <T-UX7.h>
#include <T-AX7.h>
#include <T-LX7.h>
#include <T-SX7.h>
#include <T-OX0.h>
#include <T-LX0.h>
#include <T-OXf.h>
#include <T-Om.h>
#include <T-Lm.h>
#include <T-O7.h>
#include <T-L7.h>

struct tc {
	const asn_TYPE_descriptor_t *td;
	const char *der;	/* the value */
	const char *uper;
	const char *aper;
};

static const struct tc cases[] = {
	{ &asn_DEF_T_OXm,
	  "30088001ff81008201ff",
	  "c020", "c00080" },
	{ &asn_DEF_T_OXm,
	  "30098001ff81013c8201ff",
	  "c04f20", "c0013c80" },
	{ &asn_DEF_T_OXm,
	  "300a8001ff81023c3d8201ff",
	  "c08f0f60", "c0023c3d80" },
	{ &asn_DEF_T_OXm,
	  "300b8001ff81033c3d3e8201ff",
	  "80cf0f4fa0", "80033c3d3e80" },
	{ &asn_DEF_T_OXm,
	  "300d8001ff81053c3d3e3f408201ff",
	  "814f0f4f8fd020", "80053c3d3e3f4080" },
	{ &asn_DEF_T_BXm,
	  "30098001ff8101008201ff",
	  "c020", "c00080" },
	{ &asn_DEF_T_BXm,
	  "300a8001ff810207808201ff",
	  "c070", "c001c0" },
	{ &asn_DEF_T_BXm,
	  "300a8001ff810205a08201ff",
	  "80ec", "8003b0" },
	{ &asn_DEF_T_BXm,
	  "300b8001ff810304a5a08201ff",
	  "83296a", "800ca5a8" },
	{ &asn_DEF_T_IXm,
	  "30098001ff8101618201ff",
	  "c070c0", "c0016180" },
	{ &asn_DEF_T_IXm,
	  "300c8001ff8104616263648201ff",
	  "8130e2c792", "80046162636480" },
	{ &asn_DEF_T_NXm,
	  "300a8001ff810230318201ff",
	  "c084a0", "c0021280" },
	{ &asn_DEF_T_NXm,
	  "300b8001ff81033031328201ff",
	  "80c48e", "80031238" },
	{ &asn_DEF_T_PXm,
	  "30098001ff8101618201ff",
	  "c070c0", "c0016180" },
	{ &asn_DEF_T_VXm,
	  "300a8001ff810261628201ff",
	  "c0b0e280", "c002616280" },
	{ &asn_DEF_T_MXm,
	  "300a8001ff810200618201ff",
	  "c0401860", "c001006180" },
	{ &asn_DEF_T_MXm,
	  "300e8001ff81060061006200638201ff",
	  "80c01840188018e0", "800300610062006380" },
	{ &asn_DEF_T_UXm,
	  "30148001ff810c0000006100000062000000618201ff",
	  "80c0000018400000188000001860", "800300000061000000620000006180" },
	{ &asn_DEF_T_AXm,
	  "30098001ff8101618201ff",
	  "c044", "c00108" },
	{ &asn_DEF_T_AXm,
	  "300c8001ff8104616263648201ff",
	  "81014e", "8004012380" },
	{ &asn_DEF_T_LXm,
	  "30088001ffa1008201ff",
	  "c020", "c00080" },
	{ &asn_DEF_T_LXm,
	  "300e8001ffa1060101000101ff8201ff",
	  "c098", "c00260" },
	{ &asn_DEF_T_LXm,
	  "30118001ffa1090101000101ff0101008201ff",
	  "80d4", "800350" },
	{ &asn_DEF_T_LXm,
	  "30178001ffa10f0101000101ff0101000101ff0101008201ff",
	  "8155", "800554" },
	{ &asn_DEF_T_SXm,
	  "300b8001ffa1030101008201ff",
	  "c050", "c00140" },
	{ &asn_DEF_T_SXm,
	  "30148001ffa10c0101000101000101ff0101ff8201ff",
	  "810e", "800438" },
	{ &asn_DEF_T_OX7,
	  "30088001ff81008201ff",
	  "c020", "c00080" },
	{ &asn_DEF_T_OX7,
	  "30098001ff81013c8201ff",
	  "c04f20", "c0013c80" },
	{ &asn_DEF_T_OX7,
	  "300a8001ff81023c3d8201ff",
	  "c08f0f60", "c0023c3d80" },
	{ &asn_DEF_T_OX7,
	  "300b8001ff81033c3d3e8201ff",
	  "80cf0f4fa0", "80033c3d3e80" },
	{ &asn_DEF_T_OX7,
	  "300d8001ff81053c3d3e3f408201ff",
	  "814f0f4f8fd020", "80053c3d3e3f4080" },
	{ &asn_DEF_T_BX7,
	  "30098001ff8101008201ff",
	  "c020", "c00080" },
	{ &asn_DEF_T_BX7,
	  "300a8001ff810207808201ff",
	  "c070", "c001c0" },
	{ &asn_DEF_T_BX7,
	  "300a8001ff810205a08201ff",
	  "80ec", "8003b0" },
	{ &asn_DEF_T_BX7,
	  "300b8001ff810304a5a08201ff",
	  "83296a", "800ca5a8" },
	{ &asn_DEF_T_IX7,
	  "30098001ff8101618201ff",
	  "c070c0", "c0016180" },
	{ &asn_DEF_T_IX7,
	  "300c8001ff8104616263648201ff",
	  "8130e2c792", "80046162636480" },
	{ &asn_DEF_T_NX7,
	  "300a8001ff810230318201ff",
	  "c084a0", "c0021280" },
	{ &asn_DEF_T_NX7,
	  "300b8001ff81033031328201ff",
	  "80c48e", "80031238" },
	{ &asn_DEF_T_PX7,
	  "30098001ff8101618201ff",
	  "c070c0", "c0016180" },
	{ &asn_DEF_T_VX7,
	  "300a8001ff810261628201ff",
	  "c0b0e280", "c002616280" },
	{ &asn_DEF_T_MX7,
	  "300a8001ff810200618201ff",
	  "c0401860", "c001006180" },
	{ &asn_DEF_T_MX7,
	  "300e8001ff81060061006200638201ff",
	  "80c01840188018e0", "800300610062006380" },
	{ &asn_DEF_T_UX7,
	  "30148001ff810c0000006100000062000000618201ff",
	  "80c0000018400000188000001860", "800300000061000000620000006180" },
	{ &asn_DEF_T_AX7,
	  "30098001ff8101618201ff",
	  "c044", "c00108" },
	{ &asn_DEF_T_AX7,
	  "300c8001ff8104616263648201ff",
	  "81014e", "8004012380" },
	{ &asn_DEF_T_LX7,
	  "30088001ffa1008201ff",
	  "c020", "c00080" },
	{ &asn_DEF_T_LX7,
	  "300e8001ffa1060101000101ff8201ff",
	  "c098", "c00260" },
	{ &asn_DEF_T_LX7,
	  "30118001ffa1090101000101ff0101008201ff",
	  "80d4", "800350" },
	{ &asn_DEF_T_LX7,
	  "30178001ffa10f0101000101ff0101000101ff0101008201ff",
	  "8155", "800554" },
	{ &asn_DEF_T_SX7,
	  "300b8001ffa1030101008201ff",
	  "c050", "c00140" },
	{ &asn_DEF_T_SX7,
	  "30148001ffa10c0101000101000101ff0101ff8201ff",
	  "810e", "800438" },
	{ &asn_DEF_T_OX0,
	  "30088001ff81008201ff",
	  "8020", "800080" },
	{ &asn_DEF_T_OX0,
	  "300b8001ff81033c3d3e8201ff",
	  "80cf0f4fa0", "80033c3d3e80" },
	{ &asn_DEF_T_LX0,
	  "30088001ffa1008201ff",
	  "8020", "800080" },
	{ &asn_DEF_T_LX0,
	  "30118001ffa1090101000101ff0101008201ff",
	  "80d4", "800350" },
	{ &asn_DEF_T_OXf,
	  "30098001ff81013c8201ff",
	  "c04f20", "c0013c80" },
	{ &asn_DEF_T_Om,
	  "300b8001ff81033c3d3e8201ff",
	  "819e1e9f40", "80033c3d3e80" },
	{ &asn_DEF_T_Lm,
	  "30118001ffa1090101000101ff0101008201ff",
	  "81a8", "800350" },
	{ &asn_DEF_T_O7,
	  "300b8001ff81033c3d3e8201ff",
	  "819e1e9f40", "80033c3d3e80" },
	{ &asn_DEF_T_L7,
	  "30118001ffa1090101000101ff0101008201ff",
	  "81a8", "800350" },
};

#define BUFSZ	20000

static size_t
unhex(const char *h, uint8_t *out) {
	size_t n = 0;
	for(; h[0]; h += 2) {
		unsigned int v;
		assert(n < BUFSZ);
		assert(sscanf(h, "%2x", &v) == 1);
		out[n++] = v;
	}
	return n;
}

static void
decode_is(const struct tc *t, enum asn_transfer_syntax syntax,
          const uint8_t *in, size_t len, const char *what) {
	uint8_t want[BUFSZ], got[BUFSZ];
	size_t want_len = unhex(t->der, want);
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, syntax, t->td, &st, in, len);
	asn_enc_rval_t er;

	if(rv.code != RC_OK || rv.consumed != len) {
		printf("%s %s: decode code %d, consumed %u of %u\n", t->td->name,
		       what, (int)rv.code, (unsigned)rv.consumed, (unsigned)len);
		assert(!"decode");
	}
	er = asn_encode_to_buffer(0, ATS_DER, t->td, st, got, sizeof(got));
	if(er.encoded != (ssize_t)want_len || memcmp(got, want, want_len)) {
		printf("%s %s: another value decoded\n", t->td->name, what);
		assert(!"value");
	}
	ASN_STRUCT_FREE(*t->td, st);
}

static void
check(const struct tc *t, enum asn_transfer_syntax syntax, const char *hex,
      const char *what) {
	uint8_t der[BUFSZ], want[BUFSZ], got[BUFSZ];
	size_t der_len = unhex(t->der, der);
	size_t want_len = unhex(hex, want);
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, ATS_DER, t->td, &st, der, der_len);
	asn_enc_rval_t er;

	assert(rv.code == RC_OK && rv.consumed == der_len);
	er = asn_encode_to_buffer(0, syntax, t->td, st, got, sizeof(got));
	if(er.encoded != (ssize_t)want_len || memcmp(got, want, want_len)) {
		ssize_t i;
		printf("%s %s %s: got ", t->td->name, what, t->der);
		for(i = 0; i < er.encoded && i < 40; i++) printf("%02x", got[i]);
		printf(", expected %s\n", hex);
		assert(!"encode");
	}
	ASN_STRUCT_FREE(*t->td, st);
	decode_is(t, syntax, want, want_len, what);
}

static void
run(const struct tc *t, size_t n) {
	size_t i;
	for(i = 0; i < n; i++) {
		check(&t[i], ATS_UNALIGNED_BASIC_PER, t[i].uper, "UPER");
		check(&t[i], ATS_ALIGNED_BASIC_PER, t[i].aper, "APER");
	}
}

/* What asn1c wrote before; a decoder takes it as the same value */
static const struct tc old[] = {
	{ &asn_DEF_T_OXm,
	  "30098001ff8101568201ff",
	  "8055a0", "80015680" },
	{ &asn_DEF_T_OX7,
	  "30098001ff81013c8201ff",
	  "804f20", "80013c80" },
	{ &asn_DEF_T_BXm,
	  "300a8001ff810207008201ff",
	  "8050", "800140" },
	{ &asn_DEF_T_IXm,
	  "30098001ff8101388201ff",
	  "805c40", "80013880" },
	{ &asn_DEF_T_LXm,
	  "30118001ffa1090101ff0101ff0101008201ff",
	  "c0f4", "c003d0" },
	{ &asn_DEF_T_SXm,
	  "30178001ffa10f0101000101000101000101ff0101ff8201ff",
	  "c147", "c0051c" },
	{ &asn_DEF_T_LX0,
	  "300e8001ffa1060101000101ff8201ff",
	  "c098", "c00260" },
};

/* A named bit list: 16.3 adds 0 bits up to the lower bound of the root */
static const struct tc named[] = {
	{ &asn_DEF_T_NB,
	  "03020780",	/* {a} */
	  "01c0", "000380" },
};

/* The upper end of the root: 70000 is in it, 70001 is not (16.6 / 17.3) */
static void
upper_end(size_t len, int outside) {
	T_O7e_t st, *t = 0;
	static uint8_t value[70001], out[70100];
	int aligned;

	memset(&st, 0, sizeof(st));
	st.buf = value;
	st.size = len;
	for(aligned = 0; aligned < 2; aligned++) {
		enum asn_transfer_syntax syntax = aligned
			? ATS_ALIGNED_BASIC_PER : ATS_UNALIGNED_BASIC_PER;
		asn_enc_rval_t er = asn_encode_to_buffer(0, syntax,
			&asn_DEF_T_O7e, &st, out, sizeof(out));
		asn_dec_rval_t rv;

		assert(er.encoded > 0 && er.encoded <= (ssize_t)sizeof(out));
		assert((out[0] >> 7) == outside);
		rv = asn_decode(0, syntax, &asn_DEF_T_O7e, (void **)&t,
		                out, er.encoded);
		assert(rv.code == RC_OK && rv.consumed == (size_t)er.encoded);
		assert(t->size == len);
		ASN_STRUCT_FREE(asn_DEF_T_O7e, t);
		t = 0;
	}
}

int
main(void) {
	run(cases, sizeof(cases) / sizeof(cases[0]));
	{
		size_t i;
		for(i = 0; i < sizeof(old) / sizeof(old[0]); i++) {
			uint8_t in[BUFSZ];
			decode_is(&old[i], ATS_UNALIGNED_BASIC_PER, in,
			          unhex(old[i].uper, in), "old UPER");
			decode_is(&old[i], ATS_ALIGNED_BASIC_PER, in,
			          unhex(old[i].aper, in), "old APER");
		}
	}
	run(named, sizeof(named) / sizeof(named[0]));
	upper_end(70000, 0);
	upper_end(70001, 1);
	return 0;
}
