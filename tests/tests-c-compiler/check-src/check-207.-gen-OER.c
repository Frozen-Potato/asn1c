/*
 * The OER encoder of a SET OF writes the components in the CANONICAL-OER
 * order (X.696 31.8: ascending as octet strings, the shorter padded with 0
 * octets); a SEQUENCE OF keeps the order of its components
 * (see 207-set-of-oer-sort-OK.asn1).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <O.h>
#include <Q.h>
#include <S.h>
#include <N.h>

/* The element of a SET OF INTEGER is an asn_int_t (64 bits, also on LLP64). */
static void
put_int(void *list, asn_int_t v) {
	asn_int_t *i = (asn_int_t *)calloc(1, sizeof(*i));
	assert(i);
	*i = v;
	assert(ASN_SEQUENCE_ADD(list, i) == 0);
}

static void
put_oct(void *list, const char *s, size_t len) {
	OCTET_STRING_t *o = OCTET_STRING_new_fromBuf(&asn_DEF_OCTET_STRING, s, (int)len);
	assert(o);
	assert(ASN_SEQUENCE_ADD(list, o) == 0);
}

static void
check_bytes(const asn_TYPE_descriptor_t *td, const void *st,
            const uint8_t *want, size_t want_size) {
	uint8_t buf[128];
	asn_enc_rval_t er = oer_encode_to_buffer(td, 0, st, buf, sizeof(buf));
	assert(er.encoded >= 0);
	assert((size_t)er.encoded == want_size);
	assert(memcmp(buf, want, want_size) == 0);

}

static int
collect(const void *data, size_t size, void *key) {
	uint8_t *buf = (uint8_t *)key;
	/* buf[0] holds the length so far */
	memcpy(buf + 1 + buf[0], data, size);
	buf[0] = (uint8_t)(buf[0] + size);
	return 0;
}

static void
check_cb(const asn_TYPE_descriptor_t *td, const void *st, const uint8_t *want,
         size_t want_size) {
	uint8_t acc[129];
	asn_enc_rval_t er;
	acc[0] = 0;
	er = oer_encode(td, st, collect, acc);
	assert(er.encoded == (ssize_t)want_size);
	assert(acc[0] == want_size);
	assert(memcmp(acc + 1, want, want_size) == 0);
}

int
main() {
	/* SET OF INTEGER: 300, 5, -1 is written 5, -1, 300 */
	{
		static const uint8_t canon[] = {0x01, 0x03, 0x01, 0x05,
		                                0x01, 0xff, 0x02, 0x01, 0x2c};
		O_t *o = (O_t *)calloc(1, sizeof(*o));
		O_t *back = 0;
		asn_dec_rval_t rv;
		assert(o);
		put_int(o, 300);
		put_int(o, 5);
		put_int(o, -1);
		check_bytes(&asn_DEF_O, o, canon, sizeof(canon));
		check_cb(&asn_DEF_O, o, canon, sizeof(canon));
		/* The value in memory is not reordered by encoding */
		{
			assert(*o->list.array[0] == 300);
			assert(*o->list.array[2] == -1);
		}

		rv = oer_decode(0, &asn_DEF_O, (void **)&back, canon, sizeof(canon));
		assert(rv.code == RC_OK);
		assert(rv.consumed == sizeof(canon));
		assert(back->list.count == 3);
		{
			assert(*back->list.array[0] == 5);
			assert(*back->list.array[1] == -1);
			assert(*back->list.array[2] == 300);
		}
		/* A decoded value encodes to the same bytes */
		check_bytes(&asn_DEF_O, back, canon, sizeof(canon));
		/* The unsorted wire form still decodes (the receiver may accept it) */
		{
			static const uint8_t unsorted[] = {0x01, 0x03, 0x02, 0x01, 0x2c,
			                                   0x01, 0x05, 0x01, 0xff};
			O_t *u = 0;
			rv = oer_decode(0, &asn_DEF_O, (void **)&u, unsorted,
			                sizeof(unsorted));
			assert(rv.code == RC_OK);
			assert(u->list.count == 3);
			check_bytes(&asn_DEF_O, u, canon, sizeof(canon));
			ASN_STRUCT_FREE(asn_DEF_O, u);
		}
		ASN_STRUCT_FREE(asn_DEF_O, back);
		ASN_STRUCT_FREE(asn_DEF_O, o);
	}

	/* SEQUENCE OF INTEGER with the same values keeps its order */
	{
		static const uint8_t keep[] = {0x01, 0x03, 0x02, 0x01, 0x2c,
		                               0x01, 0x05, 0x01, 0xff};
		Q_t *q = (Q_t *)calloc(1, sizeof(*q));
		Q_t *back = 0;
		asn_dec_rval_t rv;
		assert(q);
		put_int(q, 300);
		put_int(q, 5);
		put_int(q, -1);
		check_bytes(&asn_DEF_Q, q, keep, sizeof(keep));
		check_cb(&asn_DEF_Q, q, keep, sizeof(keep));
		rv = oer_decode(0, &asn_DEF_Q, (void **)&back, keep, sizeof(keep));
		assert(rv.code == RC_OK);
		check_bytes(&asn_DEF_Q, back, keep, sizeof(keep));
		ASN_STRUCT_FREE(asn_DEF_Q, back);
		ASN_STRUCT_FREE(asn_DEF_Q, q);
	}

	/*
	 * SET OF OCTET STRING: encodings of different lengths. The shorter
	 * is padded with 0 octets, so 01 00 (one octet 00) is before 01 41
	 * and both are before 02 41 42; the empty string (00) is first.
	 */
	{
		static const uint8_t canon[] = {0x01, 0x04, 0x00, 0x01, 0x00,
		                                0x01, 0x41, 0x02, 0x41, 0x42};
		S_t *s = (S_t *)calloc(1, sizeof(*s));
		S_t *back = 0;
		asn_dec_rval_t rv;
		assert(s);
		put_oct(s, "AB", 2);
		put_oct(s, "A", 1);
		put_oct(s, "", 0);
		put_oct(s, "\0", 1);
		check_bytes(&asn_DEF_S, s, canon, sizeof(canon));
		check_cb(&asn_DEF_S, s, canon, sizeof(canon));
		rv = oer_decode(0, &asn_DEF_S, (void **)&back, canon, sizeof(canon));
		assert(rv.code == RC_OK);
		assert(back->list.count == 4);
		assert(back->list.array[0]->size == 0);
		assert(back->list.array[1]->size == 1 && back->list.array[1]->buf[0] == 0);
		assert(back->list.array[3]->size == 2);
		ASN_STRUCT_FREE(asn_DEF_S, back);
		ASN_STRUCT_FREE(asn_DEF_S, s);
	}

	/* An empty SET OF and an empty SEQUENCE OF: just the quantity */
	{
		static const uint8_t empty[] = {0x01, 0x00};
		O_t *o = (O_t *)calloc(1, sizeof(*o));
		Q_t *q = (Q_t *)calloc(1, sizeof(*q));
		assert(o && q);
		check_bytes(&asn_DEF_O, o, empty, sizeof(empty));
		check_cb(&asn_DEF_O, o, empty, sizeof(empty));
		check_bytes(&asn_DEF_Q, q, empty, sizeof(empty));
		ASN_STRUCT_FREE(asn_DEF_O, o);
		ASN_STRUCT_FREE(asn_DEF_Q, q);
	}

	/* A SET OF inside a SEQUENCE OF: the inner one is sorted, the outer not */
	{
		static const uint8_t want[] = {0x01, 0x02,
		                               0x01, 0x02, 0x01, 0x01, 0x01, 0x02,
		                               0x01, 0x01, 0x01, 0x07};
		N_t *n = (N_t *)calloc(1, sizeof(*n));
		O_t *a = (O_t *)calloc(1, sizeof(*a));
		O_t *b = (O_t *)calloc(1, sizeof(*b));
		assert(n && a && b);
		put_int(a, 2);
		put_int(a, 1);
		put_int(b, 7);
		assert(ASN_SEQUENCE_ADD(n, a) == 0);
		assert(ASN_SEQUENCE_ADD(n, b) == 0);
		check_bytes(&asn_DEF_N, n, want, sizeof(want));
		ASN_STRUCT_FREE(asn_DEF_N, n);
	}

	return 0;
}
