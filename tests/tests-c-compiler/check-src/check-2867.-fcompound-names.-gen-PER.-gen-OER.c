#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <T.h>
#include <S.h>
#include <D.h>
#include <R.h>

/*
 * The values named in constraints and DEFAULTs are those of the module
 * where they are written: max is 7 there, 5 here.
 */

static const enum asn_transfer_syntax syntax[] = {
	ATS_DER, ATS_UNALIGNED_CANONICAL_PER,
	ATS_ALIGNED_CANONICAL_PER, ATS_CANONICAL_OER
};

/* "valid": the value is in its constraints, and then comes back */
static void
value(const asn_TYPE_descriptor_t *td, const char *xml, int valid) {
	uint8_t buf[256];
	void *st = 0;
	unsigned int i;
	asn_dec_rval_t rv;

	rv = xer_decode(0, td, &st, xml, strlen(xml));
	assert(rv.code == RC_OK);
	assert((asn_check_constraints(td, st, 0, 0) == 0) == valid);
	for(i = 0; valid && i < sizeof(syntax) / sizeof(syntax[0]); i++) {
		asn_enc_rval_t er = asn_encode_to_buffer(0, syntax[i], td, st,
			buf, sizeof(buf));
		void *back = 0;
		assert(er.encoded > 0 && (size_t)er.encoded <= sizeof(buf));
		rv = asn_decode(0, syntax[i], td, &back, buf, er.encoded);
		assert(rv.code == RC_OK);
		assert(asn_check_constraints(td, back, 0, 0) == 0);
		assert(td->op->compare_struct(td, st, back) == 0);
		ASN_STRUCT_FREE(*td, back);
	}
	ASN_STRUCT_FREE(*td, st);
}

int
main(void) {
	/* COMPONENTS OF, two levels */
	value(&asn_DEF_T, "<T><s/><z/></T>", 1);
	value(&asn_DEF_T, "<T><a>7</a><b>abc</b><e><m/></e>"
		"<s><INTEGER>7</INTEGER></s><z/></T>", 1);
	value(&asn_DEF_T, "<T><a>8</a><s/><z/></T>", 0);
	value(&asn_DEF_T, "<T><s><INTEGER>8</INTEGER></s><z/></T>", 0);
	/* selection types */
	value(&asn_DEF_S, "<S><a>7</a><b/></S>", 1);
	value(&asn_DEF_S, "<S><a>6</a><b><x>7</x></b></S>", 1);
	value(&asn_DEF_S, "<S><a>8</a><b/></S>", 0);
	/* the DEFAULT type of a class field */
	value(&asn_DEF_D, "<D><i>1</i><a>7</a><d><INTEGER>7</INTEGER></d></D>", 1);
	value(&asn_DEF_D, "<D><i>1</i><a>7</a><d><INTEGER>8</INTEGER></d></D>", 0);
	/* types written as actual parameters */
	value(&asn_DEF_R, "<R><c><v>5</v></c><n><v>5</v></n><s><v>AA</v></s>"
		"<f><v>x</v></f><m><v/></m></R>", 1);
	value(&asn_DEF_R, "<R><c><v>5</v></c><n><v>5</v></n>"
		"<s><v>0011223344</v></s><f><v>zyx</v></f>"
		"<m><v><a>5</a><e><k/></e></v></m></R>", 1);
	value(&asn_DEF_R, "<R><c><v>2</v></c><n><v>5</v></n><s><v>AA</v></s>"
		"<f><v>x</v></f><m><v/></m></R>", 0);
	value(&asn_DEF_R, "<R><c><v>5</v></c><n><v>6</v></n><s><v>AA</v></s>"
		"<f><v>x</v></f><m><v/></m></R>", 0);
	return 0;
}
