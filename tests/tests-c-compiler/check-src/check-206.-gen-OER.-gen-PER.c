/*
 * A SEQUENCE decoded from BER, DER or XER gets the DEFAULT value in an absent
 * member, as it does from PER and OER (see 206-seq-default-ber-OK.asn1). A
 * member that is present keeps its value, also when it is not the default.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <Q1.h>
#include <Q2.h>

static void
check_s1_default(const Q1_t *s) {
	assert(s->b && *s->b);
	assert(s->a && *s->a == 7);
	assert(s->n == 2);
}

static void
check_s2_default(const Q2_t *s) {
	assert(s->a && *s->a == 7);
	assert(s->n == 2);
	assert(s->c && *s->c);
}

/* Decode a whole buffer, one byte at a time too (restartable decoder). */
static void *
ber_all(const asn_TYPE_descriptor_t *td, const uint8_t *buf, size_t size,
        int by_byte) {
	void *p = 0;
	asn_dec_rval_t rv;

	if(!by_byte) {
		rv = ber_decode(0, td, &p, buf, size);
		assert(rv.code == RC_OK);
		assert(rv.consumed == size);
	} else {
		size_t i, used = 0;
		/* Feed one more octet each time, from the first unused one */
		for(i = 1; i <= size; i++) {
			rv = ber_decode(0, td, &p, buf + used, i - used);
			used += rv.consumed;
			if(rv.code == RC_OK) break;
			assert(rv.code == RC_WMORE);
		}
		assert(rv.code == RC_OK);
		assert(used == size);
	}
	assert(p);
	return p;
}

static void
der_equals(const asn_TYPE_descriptor_t *td, const void *st,
           const uint8_t *want, size_t want_size) {
	uint8_t buf[64];
	asn_enc_rval_t er = der_encode_to_buffer(td, st, buf, sizeof(buf));
	assert(er.encoded == (ssize_t)want_size);
	assert(memcmp(buf, want, want_size) == 0);
}

static void *
xer_str(const asn_TYPE_descriptor_t *td, const char *s) {
	void *p = 0;
	asn_dec_rval_t rv = xer_decode(0, td, &p, s, strlen(s));
	assert(rv.code == RC_OK);
	assert(p);
	return p;
}

/* Encode a structure left with NULL DEFAULT members, decode it back. */
static void
per_oer_fills(const asn_TYPE_descriptor_t *td, const void *st,
              void **got_aper, void **got_oer) {
	uint8_t buf[64];
	asn_enc_rval_t er;
	asn_dec_rval_t rv;

	*got_aper = 0;
	er = aper_encode_to_buffer(td, 0, st, buf, sizeof(buf));
	assert(er.encoded > 0);
	rv = aper_decode(0, td, got_aper, buf, sizeof(buf), 0, 0);
	assert(rv.code == RC_OK);

	*got_oer = 0;
	er = oer_encode_to_buffer(td, 0, st, buf, sizeof(buf));
	assert(er.encoded > 0);
	rv = oer_decode(0, td, got_oer, buf, (size_t)er.encoded);
	assert(rv.code == RC_OK);
}

int
main(void) {
	/* n = 2 only; the DER omits the DEFAULT members (X.690 11.5) */
	static const uint8_t s1_min[] = { 0x30, 0x03, 0x80, 0x01, 0x02 };
	/* b = FALSE, a = 9, n = 2 in the order of the SEQUENCE */
	static const uint8_t s1_all[] = { 0x30, 0x09, 0x83, 0x01, 0x00,
	                                  0x41, 0x01, 0x09, 0x80, 0x01, 0x02 };
	/* the same, indefinite length */
	static const uint8_t s1_other[] = { 0x30, 0x80, 0x83, 0x01, 0x00,
	                                    0x41, 0x01, 0x09, 0x80, 0x01, 0x02,
	                                    0x00, 0x00 };
	static const uint8_t s2_min[] = { 0x30, 0x03, 0x81, 0x01, 0x02 };
	static const uint8_t s2_all[] = { 0x30, 0x09, 0x80, 0x01, 0x09,
	                                  0x81, 0x01, 0x02, 0x82, 0x01, 0x00 };
	int by_byte;
	Q1_t *s1;
	Q2_t *s2;
	void *pa, *po;

	for(by_byte = 0; by_byte <= 1; by_byte++) {
		/* absent members: BER and DER */
		s1 = ber_all(&asn_DEF_Q1, s1_min, sizeof(s1_min), by_byte);
		check_s1_default(s1);
		der_equals(&asn_DEF_Q1, s1, s1_min, sizeof(s1_min));
		ASN_STRUCT_FREE(asn_DEF_Q1, s1);

		/* present members keep their non-default values */
		s1 = ber_all(&asn_DEF_Q1, s1_all, sizeof(s1_all), by_byte);
		assert(s1->b && !*s1->b);
		assert(s1->a && *s1->a == 9);
		assert(s1->n == 2);
		der_equals(&asn_DEF_Q1, s1, s1_all, sizeof(s1_all));
		ASN_STRUCT_FREE(asn_DEF_Q1, s1);

		s1 = ber_all(&asn_DEF_Q1, s1_other, sizeof(s1_other), by_byte);
		assert(s1->b && !*s1->b);
		assert(s1->a && *s1->a == 9);
		assert(s1->n == 2);
		ASN_STRUCT_FREE(asn_DEF_Q1, s1);

		/* an extensible SEQUENCE with a DEFAULT in the addition */
		s2 = ber_all(&asn_DEF_Q2, s2_min, sizeof(s2_min), by_byte);
		check_s2_default(s2);
		ASN_STRUCT_FREE(asn_DEF_Q2, s2);

		s2 = ber_all(&asn_DEF_Q2, s2_all, sizeof(s2_all), by_byte);
		assert(s2->a && *s2->a == 9);
		assert(s2->n == 2);
		assert(s2->c && !*s2->c);
		ASN_STRUCT_FREE(asn_DEF_Q2, s2);
	}

	/* XER */
	s1 = xer_str(&asn_DEF_Q1, "<Q1><n>2</n></Q1>");
	check_s1_default(s1);
	ASN_STRUCT_FREE(asn_DEF_Q1, s1);

	s1 = xer_str(&asn_DEF_Q1,
	             "<Q1><b><false/></b><a>9</a><n>2</n></Q1>");
	assert(s1->b && !*s1->b);
	assert(s1->a && *s1->a == 9);
	assert(s1->n == 2);
	ASN_STRUCT_FREE(asn_DEF_Q1, s1);

	s2 = xer_str(&asn_DEF_Q2, "<Q2><n>2</n></Q2>");
	check_s2_default(s2);
	ASN_STRUCT_FREE(asn_DEF_Q2, s2);

	s2 = xer_str(&asn_DEF_Q2,
	             "<Q2><a>9</a><n>2</n><c><false/></c></Q2>");
	assert(s2->a && *s2->a == 9);
	assert(s2->n == 2);
	assert(s2->c && !*s2->c);
	ASN_STRUCT_FREE(asn_DEF_Q2, s2);

	/* APER and OER give the same structure (for comparison) */
	{
		Q1_t v1;
		Q2_t v2;

		memset(&v1, 0, sizeof(v1));
		v1.n = 2;
		per_oer_fills(&asn_DEF_Q1, &v1, &pa, &po);
		check_s1_default((const Q1_t *)pa);
		check_s1_default((const Q1_t *)po);
		ASN_STRUCT_FREE(asn_DEF_Q1, pa);
		ASN_STRUCT_FREE(asn_DEF_Q1, po);

		memset(&v2, 0, sizeof(v2));
		v2.n = 2;
		per_oer_fills(&asn_DEF_Q2, &v2, &pa, &po);
		check_s2_default((const Q2_t *)pa);
		/* OER with the extension bit 0 fills the addition too (row 118) */
		check_s2_default((const Q2_t *)po);
		ASN_STRUCT_FREE(asn_DEF_Q2, pa);
		ASN_STRUCT_FREE(asn_DEF_Q2, po);

		/* the extension bit 1: a present addition keeps its value */
		{
			BOOLEAN_t c_false = 0;

			memset(&v2, 0, sizeof(v2));
			v2.n = 2;
			v2.c = &c_false;
			per_oer_fills(&asn_DEF_Q2, &v2, &pa, &po);
			assert(((const Q2_t *)pa)->c && !*((const Q2_t *)pa)->c);
			assert(((const Q2_t *)po)->c && !*((const Q2_t *)po)->c);
			assert(((const Q2_t *)po)->a && *((const Q2_t *)po)->a == 7);
			assert(((const Q2_t *)po)->n == 2);
			ASN_STRUCT_FREE(asn_DEF_Q2, pa);
			ASN_STRUCT_FREE(asn_DEF_Q2, po);
		}
	}

	return 0;
}
