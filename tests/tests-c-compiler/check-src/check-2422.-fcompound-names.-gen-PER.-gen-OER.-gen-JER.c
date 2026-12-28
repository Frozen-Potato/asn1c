/*
 * 2422: a member "CL.&val ({S}{@id})" of a variable-type value field is an
 * open type by the type field (X.681 14.4). Its octets are those of the
 * twin type written with "CL.&T ({S}{@id})". A row which gives the type and
 * no value of &val permits none (X.682 10.6 NOTE), and the value is that of
 * the object (10.6 b, 10.20): decoded, then refused.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <A.h>
#include <B.h>
#include <X.h>
#include <L.h>
#include <H.h>
#include <Q.h>
#include <TA.h>
#include <TB.h>
#include <TX.h>
#include <TL.h>
#include <TH.h>

static const enum asn_transfer_syntax syntaxes[] = { ATS_DER,
	ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
	ATS_BASIC_XER, ATS_JER };

/* body: the XER between the tags of the type */
static void *
read_xer(const asn_TYPE_descriptor_t *td, const char *body) {
	char xer[512];
	void *st = 0;

	snprintf(xer, sizeof(xer), "<%s>%s</%s>", td->xml_tag, body,
	         td->xml_tag);
	assert(asn_decode(0, ATS_BASIC_XER, td, &st, xer, strlen(xer)).code
	       == RC_OK);
	return st;
}

static void
chk(const asn_TYPE_descriptor_t *td, const asn_TYPE_descriptor_t *twin,
    const char *body, int good) {
	void *st = read_xer(td, body);
	void *tw = twin ? read_xer(twin, body) : 0;
	char err[256];
	size_t len = sizeof(err);
	int ret = asn_check_constraints(td, st, err, &len);
	unsigned i;

	if((ret == 0) != good) {
		fprintf(stderr, "%s %s: check %d, %s\n", td->name, body, ret,
		        ret ? err : "");
		assert(!"check");
	}
	for(i = 0; i < sizeof(syntaxes) / sizeof(syntaxes[0]); i++) {
		enum asn_transfer_syntax ts = syntaxes[i];
		char buf[512], tbuf[512];
		void *back = 0;
		asn_enc_rval_t er, ter;

		er = asn_encode_to_buffer(0, ts, td, st, buf, sizeof(buf));
		assert(er.encoded > 0 && er.encoded <= (ssize_t)sizeof(buf));
		assert(asn_decode(0, ts, td, &back, buf, er.encoded).code == RC_OK);
		assert(!td->op->compare_struct(td, st, back));
		ASN_STRUCT_FREE(*td, back);
		/* XER and JER name the outer type: the octets of the others */
		if(tw && ts != ATS_BASIC_XER) {
			ter = asn_encode_to_buffer(0, ts, twin, tw, tbuf, sizeof(tbuf));
			assert(ter.encoded == er.encoded);
			assert(!memcmp(buf, tbuf, er.encoded));
		}
	}
	ASN_STRUCT_FREE(*td, st);
	if(tw) ASN_STRUCT_FREE(*twin, tw);
}

static void
draw(const asn_TYPE_descriptor_t *td) {
	int i, filled = 0;

	for(i = 0; i < 300; i++) {
		void *st = 0;
		if(asn_random_fill(td, &st, 64) == 0) {
			char err[256];
			size_t len = sizeof(err);
			filled++;
			if(asn_check_constraints(td, st, err, &len)) {
				fprintf(stderr, "%s: random value refused, %s\n",
				        td->name, err);
				assert(!"random fill");
			}
		}
		ASN_STRUCT_FREE(*td, st);
	}
	assert(filled > 100);
}

#define C(T, body, good) chk(&asn_DEF_##T, &asn_DEF_T##T, body, good)
#define V(t, x) "<v><" t ">" x "</" t "></v>"
#define E(x) "<OPEN_TYPE><INTEGER>" x "</INTEGER></OPEN_TYPE>"

int
main(void) {
	C(A, "<id>1</id>" V("INTEGER", "5"), 1);
	C(A, "<id>2</id>" V("BOOLEAN", "<true/>"), 1);
	C(A, "<id>4</id>" V("Str", "ab"), 1);
	C(A, "<id>5</id>" V("E", "<green/>"), 1);
	C(A, "<id>6</id><v><NULL></NULL></v>", 1);
	C(A, "<id>7</id>" V("OBJECT_IDENTIFIER", "1.2.3"), 1);
	C(A, "<id>8</id>" V("Rec", "<a>1</a><b><true/></b>"), 1);
	C(A, "<id>10</id>" V("OCTET_STRING", "AB"), 1);
	C(A, "<id>3</id>" V("INTEGER", "5"), 0);
	/* not the value of the object (X.682 10.6 b, 10.20) */
	C(A, "<id>1</id>" V("INTEGER", "6"), 0);
	C(A, "<id>2</id>" V("BOOLEAN", "<false/>"), 0);
	C(A, "<id>4</id>" V("Str", "cd"), 0);
	C(A, "<id>5</id>" V("E", "<red/>"), 0);
	C(A, "<id>7</id>" V("OBJECT_IDENTIFIER", "1.2.4"), 0);
	/* a constructed value is not compared */
	C(A, "<id>8</id>" V("Rec", "<a>9</a><b><false/></b>"), 1);
	C(X, "<id>1</id>" V("INTEGER", "7"), 0);
	C(L, "<id>1</id><l>" E("5") E("6") "</l>", 0);
	C(H, "<id>1</id><c><a><INTEGER>6</INTEGER></a></c>", 0);
	chk(&asn_DEF_Q, 0, "<id>1</id>" V("INTEGER", "6"), 0);
	C(B, "<id>3</id>", 1);
	C(B, "<id>3</id>" V("INTEGER", "5"), 0);
	C(X, "<id>1</id>" V("INTEGER", "-7"), 1);
	C(L, "<id>1</id><l>" E("5") E("5") "</l>", 1);
	C(L, "<id>3</id><l></l>", 1);
	C(L, "<id>3</id><l>" E("5") "</l>", 0);
	C(H, "<id>1</id><c><a><INTEGER>5</INTEGER></a></c>", 1);
	C(H, "<id>3</id><c><a><INTEGER>5</INTEGER></a></c>", 0);
	C(H, "<id>3</id><c><b><true/></b></c>", 1);
	chk(&asn_DEF_Q, 0, "<id>1</id>" V("INTEGER", "5"), 1);

	draw(&asn_DEF_A);
	draw(&asn_DEF_B);
	draw(&asn_DEF_X);
	draw(&asn_DEF_L);
	draw(&asn_DEF_H);
	draw(&asn_DEF_Q);
	return 0;
}
