/*
 * 2570: the single values (X.680 51.2) written in the assignment of a
 * SEQUENCE, SET, CHOICE, SEQUENCE OF or SET OF type itself.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Seq.h>
#include <SeqOf.h>
#include <SetT.h>
#include <SetOf.h>
#include <Cho.h>
#include <Except.h>
#include <Minus.h>
#include <Extended.h>
#include <SizeOr.h>
#include <Inner.h>
#include <ByRef.h>
#include <Holder.h>

#define I(n) "<INTEGER>" #n "</INTEGER>"

static const struct test {
	const asn_TYPE_descriptor_t *td;
	const char *value;
	int valid;
} tests[] = {
	{&asn_DEF_Seq, "<a>1</a>", 1},
	{&asn_DEF_Seq, "<a>900</a>", 1},
	{&asn_DEF_Seq, "<a>2</a>", 0},
	{&asn_DEF_SeqOf, I(1), 1},
	{&asn_DEF_SeqOf, I(2) I(3), 1},
	{&asn_DEF_SeqOf, I(3) I(2), 0},
	{&asn_DEF_SeqOf, I(2), 0},
	{&asn_DEF_SeqOf, "", 0},
	{&asn_DEF_SetT, "<a>1</a><b><true/></b>", 1},
	{&asn_DEF_SetT, "<a>1</a><b><false/></b>", 0},
	{&asn_DEF_SetOf, I(2) I(1), 1},
	{&asn_DEF_SetOf, I(1) I(1), 0},
	{&asn_DEF_Cho, "<x>1</x>", 1},
	{&asn_DEF_Cho, "<y><true/></y>", 1},
	{&asn_DEF_Cho, "<x>2</x>", 0},
	{&asn_DEF_Cho, "<y><false/></y>", 0},
	{&asn_DEF_Except, "<a>2</a>", 1},
	{&asn_DEF_Except, "<a>1</a>", 0},
	{&asn_DEF_Minus, "<a>1</a>", 1},
	{&asn_DEF_Minus, "<a>2</a>", 0},
	{&asn_DEF_Extended, "<a>7</a>", 1},
	{&asn_DEF_SizeOr, I(1), 1},
	{&asn_DEF_SizeOr, I(7) I(8) I(9), 1},
	{&asn_DEF_SizeOr, I(2), 0},
	{&asn_DEF_Inner, "<a>2</a>", 1},
	{&asn_DEF_Inner, "<a>3</a>", 0},
	{&asn_DEF_Inner, "<a>2</a><b>1</b>", 0},
	{&asn_DEF_ByRef, "<a>900</a>", 1},
	{&asn_DEF_ByRef, "<a>2</a>", 0},
	{&asn_DEF_Holder, "<s><a>1</a></s><l>" I(1) "</l>", 1},
	{&asn_DEF_Holder, "<s><a>2</a></s><l>" I(1) "</l>", 0},
	{&asn_DEF_Holder, "<s><a>1</a></s><l>" I(2) "</l>", 0},
};

int
main(void) {
	static const enum asn_transfer_syntax syntax[] = {
		ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER,
		ATS_BASIC_OER, ATS_BASIC_XER, ATS_JER};
	size_t i, s;

	for(i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
		const struct test *t = &tests[i];
		char xml[256];
		void *st = 0;
		asn_dec_rval_t rv;
		int ret;

		snprintf(xml, sizeof(xml), "<%s>%s</%s>", t->td->xml_tag,
			 t->value, t->td->xml_tag);
		rv = asn_decode(0, ATS_BASIC_XER, t->td, &st, xml, strlen(xml));
		assert(rv.code == RC_OK);
		ret = asn_check_constraints(t->td, st, 0, 0);
		if(ret != (t->valid ? 0 : -1)) {
			printf("%s %s: %d\n", t->td->name, t->value, ret);
			assert(0);
		}
		/* the same answer after each transfer syntax */
		for(s = 0; s < sizeof(syntax) / sizeof(syntax[0]); s++) {
			char buf[512];
			void *back = 0;
			asn_enc_rval_t er = asn_encode_to_buffer(
				0, syntax[s], t->td, st, buf, sizeof(buf));
			if(er.encoded < 0) {	/* the encoder checks too */
				assert(!t->valid);
				continue;
			}
			rv = asn_decode(0, syntax[s], t->td, &back, buf,
					(size_t)er.encoded);
			if(rv.code == RC_OK)
				assert(asn_check_constraints(t->td, back, 0, 0)
				       == ret);
			else
				assert(!t->valid);
			ASN_STRUCT_FREE(*t->td, back);
		}
		ASN_STRUCT_FREE(*t->td, st);
	}
	return 0;
}
