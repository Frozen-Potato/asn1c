#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn_application.h>
#include <Nest.h>
#include <NestS.h>
#include <Deep.h>
#include <Lst.h>
#include <Cho.h>
#include <Opt.h>
#include <Aft.h>
#include <AftS.h>
#include <Opn.h>
#include <Wq.h>

static const enum asn_transfer_syntax codecs[] = {
	ATS_BER, ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER,
	ATS_BASIC_OER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER
};

static void *
from_xer(const char *name, const asn_TYPE_descriptor_t *td, const char *xer) {
	void *dec = NULL;
	asn_dec_rval_t dr = asn_decode(NULL, ATS_BASIC_XER, td, &dec, xer,
				       strlen(xer));
	if(dr.code != RC_OK) {
		fprintf(stderr, "%s: xer decode code=%d\n", name, dr.code);
		abort();
	}
	return dec;
}

/* The value passes the check, in every codec: it is decoded and checked */
static void
valid(const char *name, const asn_TYPE_descriptor_t *td, const char *xer) {
	void *src = from_xer(name, td, xer);
	size_t i;
	if(asn_check_constraints(td, src, NULL, NULL) != 0) {
		fprintf(stderr, "%s: constraints\n", name);
		abort();
	}
	for(i = 0; i < sizeof(codecs) / sizeof(codecs[0]); i++) {
		asn_encode_to_new_buffer_result_t er =
			asn_encode_to_new_buffer(NULL, codecs[i], td, src);
		void *dec = NULL;
		asn_dec_rval_t dr;
		if(er.result.encoded < 0 || !er.buffer) {
			fprintf(stderr, "%s codec %zu encode failed\n", name, i);
			abort();
		}
		dr = asn_decode(NULL, codecs[i], td, &dec, er.buffer,
				(size_t)er.result.encoded);
		if(dr.code != RC_OK
		   || asn_check_constraints(td, dec, NULL, NULL) != 0) {
			fprintf(stderr, "%s codec %zu decode code=%d\n", name, i, dr.code);
			abort();
		}
		ASN_STRUCT_FREE(*td, dec);
		free(er.buffer);
	}
	ASN_STRUCT_FREE(*td, src);
}

/* The value of the member is not the one of the row the id selects */
static void
wrong(const char *name, const asn_TYPE_descriptor_t *td, const char *xer) {
	void *dec = NULL;
	asn_dec_rval_t dr = asn_decode(NULL, ATS_BASIC_XER, td, &dec, xer,
				       strlen(xer));
	if(dr.code == RC_OK && asn_check_constraints(td, dec, NULL, NULL) == 0) {
		fprintf(stderr, "%s: accepted\n", name);
		abort();
	}
	ASN_STRUCT_FREE(*td, dec);
}

int
main(void) {
	valid("Nest", &asn_DEF_Nest, "<Nest><id>1</id><inn><n>5</n></inn></Nest>");
	valid("Nest2", &asn_DEF_Nest, "<Nest><id>2</id><inn><n>6</n></inn></Nest>");
	wrong("Nest-bad", &asn_DEF_Nest, "<Nest><id>1</id><inn><n>6</n></inn></Nest>");
	wrong("Nest-bad2", &asn_DEF_Nest, "<Nest><id>2</id><inn><n>5</n></inn></Nest>");

	valid("NestS", &asn_DEF_NestS, "<NestS><id>1</id><inn><n>5</n></inn></NestS>");
	wrong("NestS-bad", &asn_DEF_NestS, "<NestS><id>1</id><inn><n>6</n></inn></NestS>");

	valid("Deep", &asn_DEF_Deep,
	      "<Deep><id>2</id><a><b><n>6</n></b></a></Deep>");
	wrong("Deep-bad", &asn_DEF_Deep,
	      "<Deep><id>2</id><a><b><n>5</n></b></a></Deep>");

	valid("Lst", &asn_DEF_Lst,
	      "<Lst><id>1</id><l><SEQUENCE><n>5</n></SEQUENCE>"
	      "<SEQUENCE><n>5</n></SEQUENCE></l></Lst>");
	wrong("Lst-bad", &asn_DEF_Lst,
	      "<Lst><id>1</id><l><SEQUENCE><n>5</n></SEQUENCE>"
	      "<SEQUENCE><n>6</n></SEQUENCE></l></Lst>");

	valid("Cho", &asn_DEF_Cho, "<Cho><id>2</id><c><y><n>6</n></y></c></Cho>");
	valid("Cho-x", &asn_DEF_Cho, "<Cho><id>2</id><c><x>9</x></c></Cho>");
	wrong("Cho-bad", &asn_DEF_Cho, "<Cho><id>2</id><c><y><n>5</n></y></c></Cho>");

	valid("Opt", &asn_DEF_Opt, "<Opt><id>1</id><inn><n>5</n></inn></Opt>");
	wrong("Opt-bad", &asn_DEF_Opt, "<Opt><id>1</id><inn><n>6</n></inn></Opt>");

	/* the id follows the member */
	valid("Aft", &asn_DEF_Aft, "<Aft><inn><n>5</n></inn><id>1</id></Aft>");
	wrong("Aft-bad", &asn_DEF_Aft, "<Aft><inn><n>6</n></inn><id>1</id></Aft>");
	valid("AftS", &asn_DEF_AftS, "<AftS><inn><n>5</n></inn><id>1</id></AftS>");
	wrong("AftS-bad", &asn_DEF_AftS, "<AftS><inn><n>6</n></inn><id>1</id></AftS>");

	valid("Wq", &asn_DEF_Wq,
	      "<Wq><id>2</id><inn><n><a>12</a></n></inn></Wq>");
	wrong("Wq-bad", &asn_DEF_Wq,
	      "<Wq><id>2</id><inn><n><a>11</a></n></inn></Wq>");

	valid("Opn", &asn_DEF_Opn,
	      "<Opn><id>1</id><inn><t><BOOLEAN><true/></BOOLEAN></t></inn></Opn>");
	wrong("Opn-bad", &asn_DEF_Opn,
	      "<Opn><id>1</id><inn><t><INTEGER>3</INTEGER></t></inn></Opn>");

	/*
	 * A value that the application built has no link to the structure that
	 * holds the member (_asn_outer is NULL): the check makes it, so the
	 * member is compared with the row of the id all the same.
	 */
	{
		Nest_t n;
		Deep_t d;
		asn_int_t id;
		for(id = 1; id <= 2; id++) {
			memset(&n, 0, sizeof(n));
			memset(&d, 0, sizeof(d));
			n.id = d.id = id;
			n.inn.n = d.a.b.n = id == 1 ? 5 : 6;
			assert(asn_check_constraints(&asn_DEF_Nest, &n, NULL, NULL) == 0);
			assert(asn_check_constraints(&asn_DEF_Deep, &d, NULL, NULL) == 0);
			n.inn.n = d.a.b.n = id == 1 ? 6 : 5;
			assert(asn_check_constraints(&asn_DEF_Nest, &n, NULL, NULL) != 0);
			assert(asn_check_constraints(&asn_DEF_Deep, &d, NULL, NULL) != 0);
		}
	}

	printf("OK\n");
	return 0;
}
