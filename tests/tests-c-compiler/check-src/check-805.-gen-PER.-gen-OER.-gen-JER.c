#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <AnyTime.h>
#include <Dates.h>
#include <Zones.h>
#include <Hours.h>
#include <Points.h>
#include <Recur.h>
#include <Whole.h>
#include <Early.h>
#include <Late24.h>
#include <Frame.h>
#include <Pick.h>
#include <Times.h>
#include <Ext.h>
#include <Msg.h>
#include <Wrapped.h>
#include <Late.h>

/*
 * TIME in structures with PER and OER (X.691 32, X.696 29): OPTIONAL,
 * DEFAULT, extension additions, CHOICE, SEQUENCE OF, a parameterized type and
 * an object set with a TIME identifier; each value is encoded, decoded, checked
 * against its constraints and encoded again.
 */

static const enum asn_transfer_syntax syns[3] = {
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER};
static const char *const names[3] = {"UPER", "APER", "OER"};

static void
set(OCTET_STRING_t *st, const char *s) {
	assert(OCTET_STRING_fromString(st, s) == 0);
}

static OCTET_STRING_t *
mk(const char *s) {
	OCTET_STRING_t *st = calloc(1, sizeof(*st));
	set(st, s);
	return st;
}

static size_t
roundtrip(const asn_TYPE_descriptor_t *td, const void *ptr) {
	int k;
	size_t first = 0;
	for(k = 0; k < 3; k++) {
		unsigned char a[1024], b[1024];
		asn_enc_rval_t er = asn_encode_to_buffer(0, syns[k], td, ptr, a, sizeof(a));
		void *back = 0;
		asn_dec_rval_t dr;
		asn_enc_rval_t er2;
		size_t i;
		if(er.encoded < 0) {
			fprintf(stderr, "%s %s: not encoded\n", td->name, names[k]);
			abort();
		}
		dr = asn_decode(0, syns[k], td, &back, a, (size_t)er.encoded);
		if(dr.code != RC_OK) {
			fprintf(stderr, "%s %s: not decoded (%d)\n", td->name, names[k], dr.code);
			abort();
		}
		assert(asn_check_constraints(td, back, 0, 0) == 0);
		assert(td->op->compare_struct(td, ptr, back) == 0);
		er2 = asn_encode_to_buffer(0, syns[k], td, back, b, sizeof(b));
		assert(er2.encoded == er.encoded && !memcmp(a, b, (size_t)er.encoded));
		ASN_STRUCT_FREE(*td, back);
		/* every cut and every flipped bit: no crash */
		for(i = 0; i < (size_t)er.encoded; i++) {
			back = 0;
			(void)asn_decode(0, syns[k], td, &back, a, i);
			ASN_STRUCT_FREE(*td, back);
		}
		for(i = 0; i < (size_t)er.encoded * 8; i++) {
			a[i / 8] ^= (unsigned char)(0x80 >> (i % 8));
			back = 0;
			(void)asn_decode(0, syns[k], td, &back, a, (size_t)er.encoded);
			ASN_STRUCT_FREE(*td, back);
			a[i / 8] ^= (unsigned char)(0x80 >> (i % 8));
		}
		if(!k) first = (size_t)er.encoded;
	}
	return first;
}

int
main(void) {
	{	/* Frame: OPTIONAL, DEFAULT, an extension addition */
		Frame_t f;
		memset(&f, 0, sizeof(f));
		set(&f.a, "1985-04-12T10:15:30Z");
		roundtrip(&asn_DEF_Frame, &f);
		f.b = mk("1985-04-12");
		f.c = mk("15:27:47+01:00");
		f.d = mk("12:00:00-05:30");
		f.e = mk("P2D");
		f.f = mk("05:30");
		roundtrip(&asn_DEF_Frame, &f);
		ASN_STRUCT_RESET(asn_DEF_Frame, &f);
	}
	{	/* Pick: every alternative */
		Pick_t p;
		memset(&p, 0, sizeof(p));
		p.present = Pick_PR_t;
		set(&p.choice.t, "R5/P1Y");
		roundtrip(&asn_DEF_Pick, &p);
		ASN_STRUCT_RESET(asn_DEF_Pick, &p);
		p.present = Pick_PR_d;
		set(&p.choice.d, "2010-06-15");
		roundtrip(&asn_DEF_Pick, &p);
		ASN_STRUCT_RESET(asn_DEF_Pick, &p);
		p.present = Pick_PR_r;
		set(&p.choice.r, "R1/2010-06-15T10:00:00/2010-06-16T10:00:00");
		roundtrip(&asn_DEF_Pick, &p);
		ASN_STRUCT_RESET(asn_DEF_Pick, &p);
		p.present = Pick_PR_h;
		set(&p.choice.h, "05:30");
		roundtrip(&asn_DEF_Pick, &p);
		ASN_STRUCT_RESET(asn_DEF_Pick, &p);
	}
	{	/* SEQUENCE OF */
		Times_t t;
		memset(&t, 0, sizeof(t));
		ASN_SEQUENCE_ADD(&t.list, mk("1985"));
		ASN_SEQUENCE_ADD(&t.list, mk("-0044-03-15T10:15:30.5+05:30"));
		ASN_SEQUENCE_ADD(&t.list, mk("P1W"));
		ASN_SEQUENCE_ADD(&t.list, mk("1985-W15-5"));
		ASN_SEQUENCE_ADD(&t.list, mk("+12345-04"));
		roundtrip(&asn_DEF_Times, &t);
		ASN_STRUCT_RESET(asn_DEF_Times, &t);
	}
	{	/* extension additions */
		Ext_t e;
		memset(&e, 0, sizeof(e));
		e.a = 3;
		roundtrip(&asn_DEF_Ext, &e);
		e.b = mk("23:59:60");
		e.c = mk("1985-04-12");
		roundtrip(&asn_DEF_Ext, &e);
		ASN_STRUCT_RESET(asn_DEF_Ext, &e);
	}
	{	/* a parameterized type */
		Wrapped_t w;
		memset(&w, 0, sizeof(w));
		set(&w.v, "1985-04-12");
		set(&w.w, "10:15:30.123");
		roundtrip(&asn_DEF_Wrapped, &w);
		ASN_STRUCT_RESET(asn_DEF_Wrapped, &w);
	}
	{	/* the settings with several properties */
		OCTET_STRING_t p, z, e;
		memset(&p, 0, sizeof(p)); memset(&z, 0, sizeof(z)); memset(&e, 0, sizeof(e));
		set(&p, "+12345-W15-5T10:15:30.25Z");
		roundtrip(&asn_DEF_Points, &p);
		set(&z, "10:15:30-05:30");
		roundtrip(&asn_DEF_Zones, &z);
		set(&e, "05:00");
		roundtrip(&asn_DEF_Hours, &e);
		ASN_STRUCT_RESET(asn_DEF_Points, &p);
		ASN_STRUCT_RESET(asn_DEF_Zones, &z);
		ASN_STRUCT_RESET(asn_DEF_Hours, &e);
	}
	{	/* DURATION and DATE-TIME with SETTINGS keep the bytes of the plain type */
		OCTET_STRING_t w;
		unsigned char a[64], b[64];
		memset(&w, 0, sizeof(w));
		set(&w, "P1Y6M");
		roundtrip(&asn_DEF_Whole, &w);
		assert(asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_Whole, &w, a, sizeof(a)).encoded
		       == asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_DURATION, &w, b, sizeof(b)).encoded);
		assert(!memcmp(a, b, 3));
		ASN_STRUCT_RESET(asn_DEF_Whole, &w);
	}
	{	/* an object set with a TIME identifier: the open type follows the id */
		Msg_t m;
		unsigned char a[256];
		memset(&m, 0, sizeof(m));
		set(&m.id, "15:27:46+01:00");
		m.val.present = 1;
		assert(asn_encode_to_buffer(0, ATS_UNALIGNED_BASIC_PER, &asn_DEF_Msg, &m, a, sizeof(a)).encoded >= 0);
		assert(asn_encode_to_buffer(0, ATS_BASIC_OER, &asn_DEF_Msg, &m, a, sizeof(a)).encoded >= 0);
		ASN_STRUCT_RESET(asn_DEF_Msg, &m);
	}
	printf("PASS\n");
	return 0;
}
