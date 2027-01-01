/*
 * Instances of one parameterized type whose sets hold the same inline type:
 * each member keeps the constraints which its own set gives it (X.682 10).
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <H1.h>
#include <H2.h>
#include <H3.h>
#include <H4.h>

#define	ROW(id, v)	"<id>" id "</id><v>" v "</v>"
#define	SEQ(a)		"<SEQUENCE><a>" a "</a></SEQUENCE>"
#define	DEEP(b)		SEQ("<b>" b "</b>")

/*
 * Whether the value is in its constraints. If it is, every encoding of it
 * reads back the same.
 */
static int
ok(const asn_TYPE_descriptor_t *td, const char *body) {
	static const enum asn_transfer_syntax rules[] = {
		ATS_DER, ATS_UNALIGNED_CANONICAL_PER,
		ATS_ALIGNED_CANONICAL_PER, ATS_CANONICAL_OER };
	char xml[512];
	void *st = NULL;
	asn_dec_rval_t rv;
	size_t i;
	int good;

	snprintf(xml, sizeof(xml), "<%s>%s</%s>", td->xml_tag, body,
		td->xml_tag);
	rv = xer_decode(NULL, td, &st, xml, strlen(xml));
	assert(rv.code == RC_OK);
	good = asn_check_constraints(td, st, NULL, NULL) == 0;
	for(i = 0; good && i < sizeof(rules) / sizeof(rules[0]); i++) {
		unsigned char buf[128];
		void *back = NULL;
		asn_enc_rval_t er;

		er = asn_encode_to_buffer(NULL, rules[i], td, st,
			buf, sizeof(buf));
		assert(er.encoded > 0 && (size_t)er.encoded <= sizeof(buf));
		rv = asn_decode(NULL, rules[i], td, &back, buf,
			(size_t)er.encoded);
		assert(rv.code == RC_OK);
		assert(td->op->compare_struct(td, st, back) == 0);
		ASN_STRUCT_FREE(*td, back);
	}
	ASN_STRUCT_FREE(*td, st);
	return good;
}

#define	H(n, t, v)	ok(&asn_DEF_H##n, "<t>" t "</t><v>" v "</v>")

int
main() {
	/* a (0..3) in both */
	assert(H(1, ROW("1", SEQ("3")), ROW("1", SEQ("3"))));
	assert(!H(1, ROW("1", SEQ("4")), ROW("1", SEQ("3"))));
	assert(!H(1, ROW("1", SEQ("3")), ROW("1", SEQ("4"))));
	/* a (0..3) in t, (0..7) in v */
	assert(H(2, ROW("1", SEQ("3")), ROW("1", SEQ("7"))));
	assert(!H(2, ROW("1", SEQ("4")), ROW("1", SEQ("7"))));
	assert(!H(2, ROW("1", SEQ("3")), ROW("1", SEQ("8"))));
	assert(ok(&asn_DEF_H3,
		"<t><x>3</x>" ROW("1", SEQ("3")) "</t>"
		"<v><x>4</x>" ROW("1", SEQ("3")) "</v>"));
	assert(!ok(&asn_DEF_H3,
		"<t><x>3</x>" ROW("1", SEQ("3")) "</t>"
		"<v><x>4</x>" ROW("1", SEQ("4")) "</v>"));
	/* b (0..3) in t, (0..7) in v; w and y are one object */
#define	H4(t, v, w)	ok(&asn_DEF_H4, "<t>" ROW("1", DEEP(t)) "</t>"	\
		"<v>" ROW("1", DEEP(v)) "</v><w>" ROW("1", SEQ(w)) "</w>" \
		"<y>" ROW("2", "<NULL/>") "</y>")
	assert(H4("3", "7", "3"));
	assert(!H4("4", "7", "3"));
	assert(!H4("3", "8", "3"));
	assert(!H4("3", "7", "4"));
	return 0;
}
