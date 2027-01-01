/*
 * A component with two table constraints through a link field: both are
 * checked (X.682 10.6, 10.19 to 10.21; X.681 12.9). Each value is set by hand,
 * checked, and (where the identifier selects its type) read again from DER.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <A0000.h>
#include <B0000.h>
#include <C0000.h>
#include <VA0000.h>
#include <VC0000.h>
#include <A0110.h>
#include <B0110.h>
#include <C0110.h>
#include <VA0110.h>
#include <VC0110.h>
#include <A1001.h>
#include <B1001.h>
#include <C1001.h>
#include <VA1001.h>
#include <VC1001.h>
#include <A1011.h>
#include <B1011.h>
#include <C1011.h>
#include <VA1011.h>
#include <VC1011.h>
#include <A1111.h>
#include <B1111.h>
#include <C1111.h>
#include <VA1111.h>
#include <VC1111.h>

struct row {
	int id;
	int alt;	/* the alternative, or the value */
	int valid;
	int decodable;
};

static void
verify(const asn_TYPE_descriptor_t *td, const void *v, const struct row *c) {
	uint8_t buf[64];
	void *got = 0;
	asn_enc_rval_t er;
	asn_dec_rval_t rv;

	if(!asn_check_constraints(td, v, 0, 0) != c->valid) {
		fprintf(stderr, "%s: id %d, %d: valid %d\n", td->name, c->id,
		        c->alt, c->valid);
		assert(!"check");
	}
	if(!c->decodable) return;
	er = asn_encode_to_buffer(0, ATS_DER, td, v, buf, sizeof(buf));
	assert(er.encoded > 0);
	rv = asn_decode(0, ATS_BER, td, &got, buf, (size_t)er.encoded);
	if(c->valid) {
		assert(rv.code == RC_OK);
		assert(!asn_check_constraints(td, got, 0, 0));
	} else {
		assert(rv.code != RC_OK || asn_check_constraints(td, got, 0, 0));
	}
	ASN_STRUCT_FREE(*td, got);
}

static void
check_A0000(void) {
	static const struct row rows[] = {
		{1, 'b', 0, 0}, {1, 'i', 1, 1}, {1, 'o', 0, 0}, {2, 'b', 0, 1},
		{2, 'i', 0, 0}, {2, 'o', 0, 0}, {3, 'b', 0, 0}, {3, 'i', 0, 0},
		{3, 'o', 0, 1}, {4, 'b', 0, 0}, {4, 'i', 0, 0}, {4, 'o', 0, 0},
		{5, 'b', 0, 1}, {5, 'i', 1, 1}, {5, 'o', 0, 0}, {9, 'b', 0, 0},
		{9, 'i', 0, 0}, {9, 'o', 0, 0} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		A0000_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		if(c->alt == 'b') {
			v.a.present = A0000__a_PR_BOOLEAN;
			v.a.choice.BOOLEAN = 1;
		}
		if(c->alt == 'i') {
			v.a.present = A0000__a_PR_INTEGER;
			v.a.choice.INTEGER = 5;
		}
		if(c->alt == 'o') {
			v.a.present = A0000__a_PR_OCTET_STRING;
			assert(!OCTET_STRING_fromBuf(&v.a.choice.OCTET_STRING, "AB", 2));
		}
		verify(&asn_DEF_A0000, &v, c);
		ASN_STRUCT_RESET(asn_DEF_A0000, &v);
	}
}

static void
check_B0000(void) {
	static const struct row rows[] = {
		{1, 'i', 1, 1}, {1, 'o', 0, 0}, {2, 'i', 0, 0}, {2, 'o', 0, 1},
		{3, 'i', 0, 0}, {3, 'o', 0, 0}, {4, 'i', 0, 1}, {4, 'o', 0, 0},
		{5, 'i', 1, 1}, {5, 'o', 0, 0}, {9, 'i', 0, 0}, {9, 'o', 0, 0} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		B0000_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		if(c->alt == 'i') {
			v.a.present = B0000__a_PR_INTEGER;
			v.a.choice.INTEGER = 5;
		}
		if(c->alt == 'o') {
			v.a.present = B0000__a_PR_OCTET_STRING;
			assert(!OCTET_STRING_fromBuf(&v.a.choice.OCTET_STRING, "AB", 2));
		}
		verify(&asn_DEF_B0000, &v, c);
		ASN_STRUCT_RESET(asn_DEF_B0000, &v);
	}
}

static void
check_C0000(void) {
	static const struct row rows[] = {
		{1, 'b', 0, 0}, {1, 'i', 1, 1}, {1, 'o', 0, 0}, {2, 'b', 0, 1},
		{2, 'i', 0, 0}, {2, 'o', 0, 0}, {3, 'b', 0, 0}, {3, 'i', 0, 0},
		{3, 'o', 1, 1}, {4, 'b', 0, 0}, {4, 'i', 0, 0}, {4, 'o', 0, 0},
		{5, 'b', 0, 1}, {5, 'i', 1, 1}, {5, 'o', 0, 0}, {9, 'b', 0, 0},
		{9, 'i', 0, 0}, {9, 'o', 0, 0} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		C0000_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		if(c->alt == 'b') {
			v.a.present = C0000__a_PR_BOOLEAN;
			v.a.choice.BOOLEAN = 1;
		}
		if(c->alt == 'i') {
			v.a.present = C0000__a_PR_INTEGER;
			v.a.choice.INTEGER = 5;
		}
		if(c->alt == 'o') {
			v.a.present = C0000__a_PR_OCTET_STRING;
			assert(!OCTET_STRING_fromBuf(&v.a.choice.OCTET_STRING, "AB", 2));
		}
		verify(&asn_DEF_C0000, &v, c);
		ASN_STRUCT_RESET(asn_DEF_C0000, &v);
	}
}

static void
check_VA0000(void) {
	static const struct row rows[] = {
		{1, 10, 1, 1}, {1, 20, 0, 1}, {1, 21, 0, 1}, {1, 30, 0, 1},
		{1, 40, 0, 1}, {1, 50, 0, 1}, {1, 51, 0, 1}, {2, 10, 0, 1},
		{2, 20, 0, 1}, {2, 21, 0, 1}, {2, 30, 0, 1}, {2, 40, 0, 1},
		{2, 50, 0, 1}, {2, 51, 0, 1}, {3, 10, 0, 1}, {3, 20, 0, 1},
		{3, 21, 0, 1}, {3, 30, 0, 1}, {3, 40, 0, 1}, {3, 50, 0, 1},
		{3, 51, 0, 1}, {4, 10, 0, 1}, {4, 20, 0, 1}, {4, 21, 0, 1},
		{4, 30, 0, 1}, {4, 40, 0, 1}, {4, 50, 0, 1}, {4, 51, 0, 1},
		{5, 10, 0, 1}, {5, 20, 0, 1}, {5, 21, 0, 1}, {5, 30, 0, 1},
		{5, 40, 0, 1}, {5, 50, 1, 1}, {5, 51, 0, 1}, {9, 10, 0, 1},
		{9, 20, 0, 1}, {9, 21, 0, 1}, {9, 30, 0, 1}, {9, 40, 0, 1},
		{9, 50, 0, 1}, {9, 51, 0, 1} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		VA0000_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		v.a = c->alt;
		verify(&asn_DEF_VA0000, &v, c);
		ASN_STRUCT_RESET(asn_DEF_VA0000, &v);
	}
}

static void
check_VC0000(void) {
	static const struct row rows[] = {
		{1, 10, 1, 1}, {1, 20, 0, 1}, {1, 21, 0, 1}, {1, 30, 0, 1},
		{1, 40, 0, 1}, {1, 50, 0, 1}, {1, 51, 0, 1}, {2, 10, 0, 1},
		{2, 20, 0, 1}, {2, 21, 0, 1}, {2, 30, 0, 1}, {2, 40, 0, 1},
		{2, 50, 0, 1}, {2, 51, 0, 1}, {3, 10, 0, 1}, {3, 20, 0, 1},
		{3, 21, 0, 1}, {3, 30, 0, 1}, {3, 40, 0, 1}, {3, 50, 0, 1},
		{3, 51, 0, 1}, {4, 10, 0, 1}, {4, 20, 0, 1}, {4, 21, 0, 1},
		{4, 30, 0, 1}, {4, 40, 0, 1}, {4, 50, 0, 1}, {4, 51, 0, 1},
		{5, 10, 0, 1}, {5, 20, 0, 1}, {5, 21, 0, 1}, {5, 30, 0, 1},
		{5, 40, 0, 1}, {5, 50, 1, 1}, {5, 51, 0, 1}, {9, 10, 0, 1},
		{9, 20, 0, 1}, {9, 21, 0, 1}, {9, 30, 0, 1}, {9, 40, 0, 1},
		{9, 50, 0, 1}, {9, 51, 0, 1} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		VC0000_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		v.a = c->alt;
		verify(&asn_DEF_VC0000, &v, c);
		ASN_STRUCT_RESET(asn_DEF_VC0000, &v);
	}
}

static void
check_A0110(void) {
	static const struct row rows[] = {
		{1, 'i', 1, 1}, {2, 'b', 0, 1}, {3, 'o', 1, 1}, {4, 'b', 0, 0},
		{4, 'i', 0, 0}, {4, 'o', 0, 0}, {5, 'b', 0, 1}, {5, 'i', 1, 1},
		{9, 'b', 0, 0}, {9, 'i', 0, 0}, {9, 'o', 0, 0} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		A0110_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		if(c->alt == 'b') {
			v.a.present = A0110__a_PR_BOOLEAN;
			v.a.choice.BOOLEAN = 1;
		}
		if(c->alt == 'i') {
			v.a.present = A0110__a_PR_INTEGER;
			v.a.choice.INTEGER = 5;
		}
		if(c->alt == 'o') {
			v.a.present = A0110__a_PR_OCTET_STRING;
			assert(!OCTET_STRING_fromBuf(&v.a.choice.OCTET_STRING, "AB", 2));
		}
		verify(&asn_DEF_A0110, &v, c);
		ASN_STRUCT_RESET(asn_DEF_A0110, &v);
	}
}

static void
check_B0110(void) {
	static const struct row rows[] = {
		{1, 'i', 1, 1}, {1, 'o', 0, 0}, {2, 'i', 0, 0}, {2, 'o', 1, 1},
		{3, 'i', 1, 0}, {3, 'o', 1, 0}, {4, 'i', 0, 1}, {4, 'o', 0, 0},
		{5, 'i', 1, 1}, {5, 'o', 0, 0}, {9, 'i', 0, 0}, {9, 'o', 0, 0} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		B0110_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		if(c->alt == 'i') {
			v.a.present = B0110__a_PR_INTEGER;
			v.a.choice.INTEGER = 5;
		}
		if(c->alt == 'o') {
			v.a.present = B0110__a_PR_OCTET_STRING;
			assert(!OCTET_STRING_fromBuf(&v.a.choice.OCTET_STRING, "AB", 2));
		}
		verify(&asn_DEF_B0110, &v, c);
		ASN_STRUCT_RESET(asn_DEF_B0110, &v);
	}
}

static void
check_C0110(void) {
	static const struct row rows[] = {
		{1, 'i', 1, 1}, {2, 'b', 1, 1}, {3, 'o', 1, 1}, {4, 'b', 0, 0},
		{4, 'i', 0, 0}, {4, 'o', 0, 0}, {5, 'b', 1, 1}, {5, 'i', 1, 1},
		{9, 'b', 0, 0}, {9, 'i', 0, 0}, {9, 'o', 0, 0} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		C0110_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		if(c->alt == 'b') {
			v.a.present = C0110__a_PR_BOOLEAN;
			v.a.choice.BOOLEAN = 1;
		}
		if(c->alt == 'i') {
			v.a.present = C0110__a_PR_INTEGER;
			v.a.choice.INTEGER = 5;
		}
		if(c->alt == 'o') {
			v.a.present = C0110__a_PR_OCTET_STRING;
			assert(!OCTET_STRING_fromBuf(&v.a.choice.OCTET_STRING, "AB", 2));
		}
		verify(&asn_DEF_C0110, &v, c);
		ASN_STRUCT_RESET(asn_DEF_C0110, &v);
	}
}

static void
check_VA0110(void) {
	static const struct row rows[] = {
		{1, 10, 1, 1}, {1, 20, 0, 1}, {1, 21, 0, 1}, {1, 30, 0, 1},
		{1, 40, 0, 1}, {1, 50, 0, 1}, {1, 51, 0, 1}, {2, 10, 0, 1},
		{2, 20, 0, 1}, {2, 21, 1, 1}, {2, 30, 0, 1}, {2, 40, 0, 1},
		{2, 50, 0, 1}, {2, 51, 0, 1}, {3, 10, 1, 1}, {3, 20, 1, 1},
		{3, 21, 1, 1}, {3, 30, 1, 1}, {3, 40, 1, 1}, {3, 50, 1, 1},
		{3, 51, 1, 1}, {4, 10, 0, 1}, {4, 20, 0, 1}, {4, 21, 0, 1},
		{4, 30, 0, 1}, {4, 40, 0, 1}, {4, 50, 0, 1}, {4, 51, 0, 1},
		{5, 10, 0, 1}, {5, 20, 0, 1}, {5, 21, 0, 1}, {5, 30, 0, 1},
		{5, 40, 0, 1}, {5, 50, 1, 1}, {5, 51, 0, 1}, {9, 10, 0, 1},
		{9, 20, 0, 1}, {9, 21, 0, 1}, {9, 30, 0, 1}, {9, 40, 0, 1},
		{9, 50, 0, 1}, {9, 51, 0, 1} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		VA0110_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		v.a = c->alt;
		verify(&asn_DEF_VA0110, &v, c);
		ASN_STRUCT_RESET(asn_DEF_VA0110, &v);
	}
}

static void
check_VC0110(void) {
	static const struct row rows[] = {
		{1, 10, 1, 1}, {1, 20, 1, 1}, {1, 21, 1, 1}, {1, 30, 1, 1},
		{1, 40, 1, 1}, {1, 50, 1, 1}, {1, 51, 1, 1}, {2, 10, 1, 1},
		{2, 20, 1, 1}, {2, 21, 1, 1}, {2, 30, 1, 1}, {2, 40, 1, 1},
		{2, 50, 1, 1}, {2, 51, 1, 1}, {3, 10, 1, 1}, {3, 20, 1, 1},
		{3, 21, 1, 1}, {3, 30, 1, 1}, {3, 40, 1, 1}, {3, 50, 1, 1},
		{3, 51, 1, 1}, {4, 10, 0, 1}, {4, 20, 0, 1}, {4, 21, 0, 1},
		{4, 30, 0, 1}, {4, 40, 0, 1}, {4, 50, 0, 1}, {4, 51, 0, 1},
		{5, 10, 1, 1}, {5, 20, 1, 1}, {5, 21, 1, 1}, {5, 30, 1, 1},
		{5, 40, 1, 1}, {5, 50, 1, 1}, {5, 51, 1, 1}, {9, 10, 0, 1},
		{9, 20, 0, 1}, {9, 21, 0, 1}, {9, 30, 0, 1}, {9, 40, 0, 1},
		{9, 50, 0, 1}, {9, 51, 0, 1} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		VC0110_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		v.a = c->alt;
		verify(&asn_DEF_VC0110, &v, c);
		ASN_STRUCT_RESET(asn_DEF_VC0110, &v);
	}
}

static void
check_A1001(void) {
	static const struct row rows[] = {
		{1, 'b', 0, 0}, {1, 'i', 1, 1}, {1, 'o', 0, 0}, {2, 'b', 1, 1},
		{2, 'i', 0, 0}, {2, 'o', 0, 0}, {3, 'b', 0, 0}, {3, 'i', 0, 0},
		{3, 'o', 0, 1}, {4, 'b', 1, 0}, {4, 'i', 1, 0}, {4, 'o', 1, 0},
		{5, 'b', 1, 1}, {5, 'i', 1, 1}, {5, 'o', 0, 0}, {9, 'b', 0, 0},
		{9, 'i', 0, 0}, {9, 'o', 0, 0} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		A1001_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		if(c->alt == 'b') {
			v.a.present = A1001__a_PR_BOOLEAN;
			v.a.choice.BOOLEAN = 1;
		}
		if(c->alt == 'i') {
			v.a.present = A1001__a_PR_INTEGER;
			v.a.choice.INTEGER = 5;
		}
		if(c->alt == 'o') {
			v.a.present = A1001__a_PR_OCTET_STRING;
			assert(!OCTET_STRING_fromBuf(&v.a.choice.OCTET_STRING, "AB", 2));
		}
		verify(&asn_DEF_A1001, &v, c);
		ASN_STRUCT_RESET(asn_DEF_A1001, &v);
	}
}

static void
check_B1001(void) {
	static const struct row rows[] = {
		{1, 'i', 1, 1}, {2, 'o', 0, 1}, {3, 'i', 0, 0}, {3, 'o', 0, 0},
		{4, 'i', 1, 1}, {5, 'i', 1, 1}, {9, 'i', 0, 0}, {9, 'o', 0, 0} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		B1001_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		if(c->alt == 'i') {
			v.a.present = B1001__a_PR_INTEGER;
			v.a.choice.INTEGER = 5;
		}
		if(c->alt == 'o') {
			v.a.present = B1001__a_PR_OCTET_STRING;
			assert(!OCTET_STRING_fromBuf(&v.a.choice.OCTET_STRING, "AB", 2));
		}
		verify(&asn_DEF_B1001, &v, c);
		ASN_STRUCT_RESET(asn_DEF_B1001, &v);
	}
}

static void
check_C1001(void) {
	static const struct row rows[] = {
		{1, 'b', 0, 0}, {1, 'i', 1, 1}, {1, 'o', 0, 0}, {2, 'b', 1, 1},
		{2, 'i', 0, 0}, {2, 'o', 0, 0}, {3, 'b', 0, 0}, {3, 'i', 0, 0},
		{3, 'o', 1, 1}, {4, 'b', 1, 0}, {4, 'i', 1, 0}, {4, 'o', 1, 0},
		{5, 'b', 1, 1}, {5, 'i', 1, 1}, {5, 'o', 0, 0}, {9, 'b', 1, 0},
		{9, 'i', 1, 0}, {9, 'o', 1, 0} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		C1001_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		if(c->alt == 'b') {
			v.a.present = C1001__a_PR_BOOLEAN;
			v.a.choice.BOOLEAN = 1;
		}
		if(c->alt == 'i') {
			v.a.present = C1001__a_PR_INTEGER;
			v.a.choice.INTEGER = 5;
		}
		if(c->alt == 'o') {
			v.a.present = C1001__a_PR_OCTET_STRING;
			assert(!OCTET_STRING_fromBuf(&v.a.choice.OCTET_STRING, "AB", 2));
		}
		verify(&asn_DEF_C1001, &v, c);
		ASN_STRUCT_RESET(asn_DEF_C1001, &v);
	}
}

static void
check_VA1001(void) {
	static const struct row rows[] = {
		{1, 10, 1, 1}, {1, 20, 0, 1}, {1, 21, 0, 1}, {1, 30, 0, 1},
		{1, 40, 0, 1}, {1, 50, 0, 1}, {1, 51, 0, 1}, {2, 10, 0, 1},
		{2, 20, 1, 1}, {2, 21, 0, 1}, {2, 30, 0, 1}, {2, 40, 0, 1},
		{2, 50, 0, 1}, {2, 51, 0, 1}, {3, 10, 0, 1}, {3, 20, 0, 1},
		{3, 21, 0, 1}, {3, 30, 0, 1}, {3, 40, 0, 1}, {3, 50, 0, 1},
		{3, 51, 0, 1}, {4, 10, 1, 1}, {4, 20, 1, 1}, {4, 21, 1, 1},
		{4, 30, 1, 1}, {4, 40, 1, 1}, {4, 50, 1, 1}, {4, 51, 1, 1},
		{5, 10, 0, 1}, {5, 20, 0, 1}, {5, 21, 0, 1}, {5, 30, 0, 1},
		{5, 40, 0, 1}, {5, 50, 1, 1}, {5, 51, 1, 1}, {9, 10, 0, 1},
		{9, 20, 0, 1}, {9, 21, 0, 1}, {9, 30, 0, 1}, {9, 40, 0, 1},
		{9, 50, 0, 1}, {9, 51, 0, 1} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		VA1001_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		v.a = c->alt;
		verify(&asn_DEF_VA1001, &v, c);
		ASN_STRUCT_RESET(asn_DEF_VA1001, &v);
	}
}

static void
check_VC1001(void) {
	static const struct row rows[] = {
		{1, 10, 1, 1}, {1, 20, 0, 1}, {1, 21, 0, 1}, {1, 30, 0, 1},
		{1, 40, 0, 1}, {1, 50, 0, 1}, {1, 51, 0, 1}, {2, 10, 0, 1},
		{2, 20, 1, 1}, {2, 21, 0, 1}, {2, 30, 0, 1}, {2, 40, 0, 1},
		{2, 50, 0, 1}, {2, 51, 0, 1}, {3, 10, 0, 1}, {3, 20, 0, 1},
		{3, 21, 0, 1}, {3, 30, 1, 1}, {3, 40, 0, 1}, {3, 50, 0, 1},
		{3, 51, 0, 1}, {4, 10, 1, 1}, {4, 20, 1, 1}, {4, 21, 1, 1},
		{4, 30, 1, 1}, {4, 40, 1, 1}, {4, 50, 1, 1}, {4, 51, 1, 1},
		{5, 10, 0, 1}, {5, 20, 0, 1}, {5, 21, 0, 1}, {5, 30, 0, 1},
		{5, 40, 0, 1}, {5, 50, 1, 1}, {5, 51, 1, 1}, {9, 10, 1, 1},
		{9, 20, 1, 1}, {9, 21, 1, 1}, {9, 30, 1, 1}, {9, 40, 1, 1},
		{9, 50, 1, 1}, {9, 51, 1, 1} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		VC1001_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		v.a = c->alt;
		verify(&asn_DEF_VC1001, &v, c);
		ASN_STRUCT_RESET(asn_DEF_VC1001, &v);
	}
}

static void
check_A1011(void) {
	static const struct row rows[] = {
		{1, 'i', 1, 1}, {2, 'b', 1, 1}, {3, 'o', 0, 1}, {4, 'b', 1, 0},
		{4, 'i', 1, 0}, {4, 'o', 1, 0}, {5, 'b', 1, 1}, {5, 'i', 1, 1},
		{9, 'b', 0, 0}, {9, 'i', 0, 0}, {9, 'o', 0, 0} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		A1011_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		if(c->alt == 'b') {
			v.a.present = A1011__a_PR_BOOLEAN;
			v.a.choice.BOOLEAN = 1;
		}
		if(c->alt == 'i') {
			v.a.present = A1011__a_PR_INTEGER;
			v.a.choice.INTEGER = 5;
		}
		if(c->alt == 'o') {
			v.a.present = A1011__a_PR_OCTET_STRING;
			assert(!OCTET_STRING_fromBuf(&v.a.choice.OCTET_STRING, "AB", 2));
		}
		verify(&asn_DEF_A1011, &v, c);
		ASN_STRUCT_RESET(asn_DEF_A1011, &v);
	}
}

static void
check_B1011(void) {
	static const struct row rows[] = {
		{1, 'i', 1, 1}, {2, 'o', 1, 1}, {3, 'i', 0, 0}, {3, 'o', 0, 0},
		{4, 'i', 1, 1}, {5, 'i', 1, 1}, {9, 'i', 0, 0}, {9, 'o', 0, 0} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		B1011_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		if(c->alt == 'i') {
			v.a.present = B1011__a_PR_INTEGER;
			v.a.choice.INTEGER = 5;
		}
		if(c->alt == 'o') {
			v.a.present = B1011__a_PR_OCTET_STRING;
			assert(!OCTET_STRING_fromBuf(&v.a.choice.OCTET_STRING, "AB", 2));
		}
		verify(&asn_DEF_B1011, &v, c);
		ASN_STRUCT_RESET(asn_DEF_B1011, &v);
	}
}

static void
check_C1011(void) {
	static const struct row rows[] = {
		{1, 'i', 1, 1}, {2, 'b', 1, 1}, {3, 'o', 1, 1}, {4, 'b', 1, 0},
		{4, 'i', 1, 0}, {4, 'o', 1, 0}, {5, 'b', 1, 1}, {5, 'i', 1, 1},
		{9, 'b', 1, 0}, {9, 'i', 1, 0}, {9, 'o', 1, 0} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		C1011_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		if(c->alt == 'b') {
			v.a.present = C1011__a_PR_BOOLEAN;
			v.a.choice.BOOLEAN = 1;
		}
		if(c->alt == 'i') {
			v.a.present = C1011__a_PR_INTEGER;
			v.a.choice.INTEGER = 5;
		}
		if(c->alt == 'o') {
			v.a.present = C1011__a_PR_OCTET_STRING;
			assert(!OCTET_STRING_fromBuf(&v.a.choice.OCTET_STRING, "AB", 2));
		}
		verify(&asn_DEF_C1011, &v, c);
		ASN_STRUCT_RESET(asn_DEF_C1011, &v);
	}
}

static void
check_VA1011(void) {
	static const struct row rows[] = {
		{1, 10, 1, 1}, {1, 20, 1, 1}, {1, 21, 1, 1}, {1, 30, 1, 1},
		{1, 40, 1, 1}, {1, 50, 1, 1}, {1, 51, 1, 1}, {2, 10, 1, 1},
		{2, 20, 1, 1}, {2, 21, 1, 1}, {2, 30, 1, 1}, {2, 40, 1, 1},
		{2, 50, 1, 1}, {2, 51, 1, 1}, {3, 10, 0, 1}, {3, 20, 0, 1},
		{3, 21, 0, 1}, {3, 30, 0, 1}, {3, 40, 0, 1}, {3, 50, 0, 1},
		{3, 51, 0, 1}, {4, 10, 1, 1}, {4, 20, 1, 1}, {4, 21, 1, 1},
		{4, 30, 1, 1}, {4, 40, 1, 1}, {4, 50, 1, 1}, {4, 51, 1, 1},
		{5, 10, 1, 1}, {5, 20, 1, 1}, {5, 21, 1, 1}, {5, 30, 1, 1},
		{5, 40, 1, 1}, {5, 50, 1, 1}, {5, 51, 1, 1}, {9, 10, 0, 1},
		{9, 20, 0, 1}, {9, 21, 0, 1}, {9, 30, 0, 1}, {9, 40, 0, 1},
		{9, 50, 0, 1}, {9, 51, 0, 1} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		VA1011_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		v.a = c->alt;
		verify(&asn_DEF_VA1011, &v, c);
		ASN_STRUCT_RESET(asn_DEF_VA1011, &v);
	}
}

static void
check_VC1011(void) {
	static const struct row rows[] = {
		{1, 10, 1, 1}, {1, 20, 1, 1}, {1, 21, 1, 1}, {1, 30, 1, 1},
		{1, 40, 1, 1}, {1, 50, 1, 1}, {1, 51, 1, 1}, {2, 10, 1, 1},
		{2, 20, 1, 1}, {2, 21, 1, 1}, {2, 30, 1, 1}, {2, 40, 1, 1},
		{2, 50, 1, 1}, {2, 51, 1, 1}, {3, 10, 1, 1}, {3, 20, 1, 1},
		{3, 21, 1, 1}, {3, 30, 1, 1}, {3, 40, 1, 1}, {3, 50, 1, 1},
		{3, 51, 1, 1}, {4, 10, 1, 1}, {4, 20, 1, 1}, {4, 21, 1, 1},
		{4, 30, 1, 1}, {4, 40, 1, 1}, {4, 50, 1, 1}, {4, 51, 1, 1},
		{5, 10, 1, 1}, {5, 20, 1, 1}, {5, 21, 1, 1}, {5, 30, 1, 1},
		{5, 40, 1, 1}, {5, 50, 1, 1}, {5, 51, 1, 1}, {9, 10, 1, 1},
		{9, 20, 1, 1}, {9, 21, 1, 1}, {9, 30, 1, 1}, {9, 40, 1, 1},
		{9, 50, 1, 1}, {9, 51, 1, 1} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		VC1011_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		v.a = c->alt;
		verify(&asn_DEF_VC1011, &v, c);
		ASN_STRUCT_RESET(asn_DEF_VC1011, &v);
	}
}

static void
check_A1111(void) {
	static const struct row rows[] = {
		{1, 'i', 1, 1}, {2, 'b', 1, 1}, {3, 'o', 1, 1}, {4, 'b', 1, 0},
		{4, 'i', 1, 0}, {4, 'o', 1, 0}, {5, 'b', 1, 1}, {5, 'i', 1, 1},
		{9, 'b', 1, 0}, {9, 'i', 1, 0}, {9, 'o', 1, 0} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		A1111_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		if(c->alt == 'b') {
			v.a.present = A1111__a_PR_BOOLEAN;
			v.a.choice.BOOLEAN = 1;
		}
		if(c->alt == 'i') {
			v.a.present = A1111__a_PR_INTEGER;
			v.a.choice.INTEGER = 5;
		}
		if(c->alt == 'o') {
			v.a.present = A1111__a_PR_OCTET_STRING;
			assert(!OCTET_STRING_fromBuf(&v.a.choice.OCTET_STRING, "AB", 2));
		}
		verify(&asn_DEF_A1111, &v, c);
		ASN_STRUCT_RESET(asn_DEF_A1111, &v);
	}
}

static void
check_B1111(void) {
	static const struct row rows[] = {
		{1, 'i', 1, 1}, {2, 'o', 1, 1}, {3, 'i', 1, 0}, {3, 'o', 1, 0},
		{4, 'i', 1, 1}, {5, 'i', 1, 1}, {9, 'i', 1, 0}, {9, 'o', 1, 0} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		B1111_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		if(c->alt == 'i') {
			v.a.present = B1111__a_PR_INTEGER;
			v.a.choice.INTEGER = 5;
		}
		if(c->alt == 'o') {
			v.a.present = B1111__a_PR_OCTET_STRING;
			assert(!OCTET_STRING_fromBuf(&v.a.choice.OCTET_STRING, "AB", 2));
		}
		verify(&asn_DEF_B1111, &v, c);
		ASN_STRUCT_RESET(asn_DEF_B1111, &v);
	}
}

static void
check_C1111(void) {
	static const struct row rows[] = {
		{1, 'i', 1, 1}, {2, 'b', 1, 1}, {3, 'o', 1, 1}, {4, 'b', 1, 0},
		{4, 'i', 1, 0}, {4, 'o', 1, 0}, {5, 'b', 1, 1}, {5, 'i', 1, 1},
		{9, 'b', 1, 0}, {9, 'i', 1, 0}, {9, 'o', 1, 0} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		C1111_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		if(c->alt == 'b') {
			v.a.present = C1111__a_PR_BOOLEAN;
			v.a.choice.BOOLEAN = 1;
		}
		if(c->alt == 'i') {
			v.a.present = C1111__a_PR_INTEGER;
			v.a.choice.INTEGER = 5;
		}
		if(c->alt == 'o') {
			v.a.present = C1111__a_PR_OCTET_STRING;
			assert(!OCTET_STRING_fromBuf(&v.a.choice.OCTET_STRING, "AB", 2));
		}
		verify(&asn_DEF_C1111, &v, c);
		ASN_STRUCT_RESET(asn_DEF_C1111, &v);
	}
}

static void
check_VA1111(void) {
	static const struct row rows[] = {
		{1, 10, 1, 1}, {1, 20, 1, 1}, {1, 21, 1, 1}, {1, 30, 1, 1},
		{1, 40, 1, 1}, {1, 50, 1, 1}, {1, 51, 1, 1}, {2, 10, 1, 1},
		{2, 20, 1, 1}, {2, 21, 1, 1}, {2, 30, 1, 1}, {2, 40, 1, 1},
		{2, 50, 1, 1}, {2, 51, 1, 1}, {3, 10, 1, 1}, {3, 20, 1, 1},
		{3, 21, 1, 1}, {3, 30, 1, 1}, {3, 40, 1, 1}, {3, 50, 1, 1},
		{3, 51, 1, 1}, {4, 10, 1, 1}, {4, 20, 1, 1}, {4, 21, 1, 1},
		{4, 30, 1, 1}, {4, 40, 1, 1}, {4, 50, 1, 1}, {4, 51, 1, 1},
		{5, 10, 1, 1}, {5, 20, 1, 1}, {5, 21, 1, 1}, {5, 30, 1, 1},
		{5, 40, 1, 1}, {5, 50, 1, 1}, {5, 51, 1, 1}, {9, 10, 1, 1},
		{9, 20, 1, 1}, {9, 21, 1, 1}, {9, 30, 1, 1}, {9, 40, 1, 1},
		{9, 50, 1, 1}, {9, 51, 1, 1} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		VA1111_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		v.a = c->alt;
		verify(&asn_DEF_VA1111, &v, c);
		ASN_STRUCT_RESET(asn_DEF_VA1111, &v);
	}
}

static void
check_VC1111(void) {
	static const struct row rows[] = {
		{1, 10, 1, 1}, {1, 20, 1, 1}, {1, 21, 1, 1}, {1, 30, 1, 1},
		{1, 40, 1, 1}, {1, 50, 1, 1}, {1, 51, 1, 1}, {2, 10, 1, 1},
		{2, 20, 1, 1}, {2, 21, 1, 1}, {2, 30, 1, 1}, {2, 40, 1, 1},
		{2, 50, 1, 1}, {2, 51, 1, 1}, {3, 10, 1, 1}, {3, 20, 1, 1},
		{3, 21, 1, 1}, {3, 30, 1, 1}, {3, 40, 1, 1}, {3, 50, 1, 1},
		{3, 51, 1, 1}, {4, 10, 1, 1}, {4, 20, 1, 1}, {4, 21, 1, 1},
		{4, 30, 1, 1}, {4, 40, 1, 1}, {4, 50, 1, 1}, {4, 51, 1, 1},
		{5, 10, 1, 1}, {5, 20, 1, 1}, {5, 21, 1, 1}, {5, 30, 1, 1},
		{5, 40, 1, 1}, {5, 50, 1, 1}, {5, 51, 1, 1}, {9, 10, 1, 1},
		{9, 20, 1, 1}, {9, 21, 1, 1}, {9, 30, 1, 1}, {9, 40, 1, 1},
		{9, 50, 1, 1}, {9, 51, 1, 1} };
	size_t i;
	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		const struct row *c = &rows[i];
		VC1111_t v;
		memset(&v, 0, sizeof(v));
		v.id = c->id;
		v.a = c->alt;
		verify(&asn_DEF_VC1111, &v, c);
		ASN_STRUCT_RESET(asn_DEF_VC1111, &v);
	}
}

int
main(void) {
	check_A0000();
	check_B0000();
	check_C0000();
	check_VA0000();
	check_VC0000();
	check_A0110();
	check_B0110();
	check_C0110();
	check_VA0110();
	check_VC0110();
	check_A1001();
	check_B1001();
	check_C1001();
	check_VA1001();
	check_VC1001();
	check_A1011();
	check_B1011();
	check_C1011();
	check_VA1011();
	check_VC1011();
	check_A1111();
	check_B1111();
	check_C1111();
	check_VA1111();
	check_VC1111();
	return 0;
}
