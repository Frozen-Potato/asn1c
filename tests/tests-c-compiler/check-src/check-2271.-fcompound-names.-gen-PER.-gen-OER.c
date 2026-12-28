#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <Q.h>
#include <S.h>
#include <QT.h>
#include <ST.h>
#include <I7.h>
#include <I8.h>
#include <J5.h>
#include <J6.h>
#include <Jx.h>

/* v encodes to want */
static void
encodes(const asn_TYPE_descriptor_t *td, const void *v,
        enum asn_transfer_syntax syntax, const uint8_t *want, size_t len) {
	uint8_t buf[64];
	asn_enc_rval_t er = asn_encode_to_buffer(0, syntax, td, v, buf, sizeof(buf));
	if(er.encoded != (ssize_t)len || memcmp(buf, want, len)) {
		size_t i;
		fprintf(stderr, "%s syntax %d: %zd:", td->name, (int)syntax, er.encoded);
		for(i = 0; er.encoded > 0 && i < (size_t)er.encoded; i++)
			fprintf(stderr, " %02X", buf[i]);
		fprintf(stderr, "\n");
		assert(!"encoding");
	}
}

/* in decodes, all of it, and encodes to the same octets */
static void
again(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
      const uint8_t *in, size_t len) {
	void *v = 0;
	asn_dec_rval_t rv = asn_decode(0, syntax, td, &v, in, len);
	if(rv.code != RC_OK || rv.consumed != len) {
		fprintf(stderr, "%s syntax %d, id %d: not decoded\n", td->name,
			(int)syntax, (int)len);
		assert(!"decoding");
	}
	encodes(td, v, syntax, in, len);
	ASN_STRUCT_FREE(*td, v);
}

static void
refused(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
        const uint8_t *in, size_t len) {
	void *v = 0;
	asn_dec_rval_t rv = asn_decode(0, syntax, td, &v, in, len);
	assert(rv.code != RC_OK);
	ASN_STRUCT_FREE(*td, v);
}

#define	UPER	ATS_UNALIGNED_BASIC_PER
#define	OER	ATS_BASIC_OER
#define	O(...)	(const uint8_t[]){__VA_ARGS__}, sizeof((const uint8_t[]){__VA_ARGS__})

/* the table constraint of the id takes `ok' and not `no' */
static void
ids(const asn_TYPE_descriptor_t *td, asn_int_t *id, void *v, asn_int_t ok,
    asn_int_t no) {
	char err[128];
	size_t len = sizeof(err);
	*id = ok;
	assert(asn_check_constraints(td, v, err, &len) == 0);
	*id = no;
	len = sizeof(err);
	assert(asn_check_constraints(td, v, err, &len) != 0);
}

int
main(void) {
	Q_t q;
	S_t s;
	QT_t qt;
	ST_t st;
	static uint8_t per[] = { 0xA0 }, oer[] = { 5 };
	I7_t i7;
	I8_t i8;
	J5_t j5;
	J6_t j6;
	Jx_t jx;

	/* the member v of QT and ST has the one type of its set: 0..7 */
	memset(&qt, 0, sizeof(qt));
	qt.id = 1;
	qt.v.present = 1;
	qt.v.choice.INTEGER_0_7_ = 5;
	encodes(&asn_DEF_QT, &qt, UPER, O(1, 1, 1, 0xA0));
	encodes(&asn_DEF_QT, &qt, OER, O(1, 1, 1, 5));
	memset(&st, 0, sizeof(st));
	st.id = 1;
	st.v.present = 1;
	st.v.choice.INTEGER_0_7_ = 5;
	encodes(&asn_DEF_ST, &st, UPER, O(1, 1, 1, 0xA0));
	encodes(&asn_DEF_ST, &st, OER, O(1, 1, 1, 5));

	/* v of Q and S is kept as its encoding: the same octets */
	memset(&q, 0, sizeof(q));
	q.v.codec = OPEN_TYPE_RAW_UPER;
	q.v.raw.buf = per;
	q.v.raw.size = sizeof(per);
	encodes(&asn_DEF_Q, &q, UPER, O(1, 0xA0));
	q.v.codec = OPEN_TYPE_RAW_OER;
	q.v.raw.buf = oer;
	encodes(&asn_DEF_Q, &q, OER, O(1, 5));
	memset(&s, 0, sizeof(s));
	s.v.codec = OPEN_TYPE_RAW_UPER;
	s.v.raw.buf = per;
	s.v.raw.size = sizeof(per);
	encodes(&asn_DEF_S, &s, UPER, O(1, 0xA0));
	s.v.codec = OPEN_TYPE_RAW_OER;
	s.v.raw.buf = oer;
	encodes(&asn_DEF_S, &s, OER, O(1, 5));

	ids(&asn_DEF_I7, &i7.id, &i7, 7, 999);
	ids(&asn_DEF_I8, &i8.id, &i8, 8, 7);
	ids(&asn_DEF_J5, &j5.id, &j5, 5, 999);
	ids(&asn_DEF_J6, &j6.s.id, &j6, 6, 5);
	/* here the actual parameter is the value of the module */
	ids(&asn_DEF_Jx, &jx.id, &jx, 999, 5);

	return 0;
}
