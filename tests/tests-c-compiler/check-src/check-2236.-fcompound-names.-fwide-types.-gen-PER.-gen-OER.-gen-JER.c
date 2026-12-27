/*
 * KNOWN-ISSUES rows 811 and 801: defined types which name a class field
 * (X.681 14.3, X.680 50.1) and types which name them. Each is encoded in
 * DER, UPER, APER, OER, XER and JER as the type of the same shape written
 * without the class (module ModuleClassStoragePlain, the names with a Z),
 * and reads its own octets back.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <asn_application.h>
#include <N2.h>
#include <ZN2.h>
#include <N3.h>
#include <ZN3.h>
#include <NU.h>
#include <ZNU.h>
#include <NUu.h>
#include <ZNUu.h>
#include <NUc.h>
#include <ZNUc.h>
#include <NM.h>
#include <ZNM.h>
#include <NMx.h>
#include <ZNMx.h>
#include <NMc.h>
#include <ZNMc.h>
#include <NB.h>
#include <ZNB.h>
#include <NBc.h>
#include <ZNBc.h>
#include <E1.h>
#include <ZE1.h>
#include <E2.h>
#include <ZE2.h>
#include <E3.h>
#include <ZE3.h>
#include <R1.h>
#include <ZR1.h>
#include <R2.h>
#include <ZR2.h>
#include <R3.h>
#include <ZR3.h>
#include <V1.h>
#include <ZV1.h>
#include <V2.h>
#include <ZV2.h>
#include <W1.h>
#include <ZW1.h>
#include <W2.h>
#include <ZW2.h>
#include <C1.h>
#include <ZC1.h>
#include <C2.h>
#include <ZC2.h>
#include <S.h>
#include <ZS.h>
#include <T.h>
#include <ZT.h>
#include <Msg.h>
#include <ZMsg.h>

static const struct {
	const asn_TYPE_descriptor_t *td;
	const asn_TYPE_descriptor_t *plain;
	const char *xer; /* inside the outer element */
} values[] = {
	{ &asn_DEF_N2, &asn_DEF_ZN2, "1" },
	{ &asn_DEF_N2, &asn_DEF_ZN2, "2" },
	{ &asn_DEF_N2, &asn_DEF_ZN2, "4" },
	{ &asn_DEF_N2, &asn_DEF_ZN2, "6" },
	{ &asn_DEF_N3, &asn_DEF_ZN3, "1" },
	{ &asn_DEF_N3, &asn_DEF_ZN3, "2" },
	{ &asn_DEF_N3, &asn_DEF_ZN3, "4" },
	{ &asn_DEF_N3, &asn_DEF_ZN3, "6" },
	{ &asn_DEF_NU, &asn_DEF_ZNU, "0" },
	{ &asn_DEF_NU, &asn_DEF_ZNU, "1" },
	{ &asn_DEF_NU, &asn_DEF_ZNU, "3" },
	{ &asn_DEF_NU, &asn_DEF_ZNU, "5" },
	{ &asn_DEF_NU, &asn_DEF_ZNU, "2147483648" },
	{ &asn_DEF_NU, &asn_DEF_ZNU, "3000000000" },
	{ &asn_DEF_NU, &asn_DEF_ZNU, "4294967295" },
	{ &asn_DEF_NU, &asn_DEF_ZNU, "4294967296" },
	{ &asn_DEF_NU, &asn_DEF_ZNU, "9223372036854775807" },
	{ &asn_DEF_NU, &asn_DEF_ZNU, "9223372036854775808" },
	{ &asn_DEF_NU, &asn_DEF_ZNU, "18446744073709551615" },
	{ &asn_DEF_NUu, &asn_DEF_ZNUu, "0" },
	{ &asn_DEF_NUu, &asn_DEF_ZNUu, "1" },
	{ &asn_DEF_NUu, &asn_DEF_ZNUu, "3" },
	{ &asn_DEF_NUu, &asn_DEF_ZNUu, "5" },
	{ &asn_DEF_NUu, &asn_DEF_ZNUu, "2147483648" },
	{ &asn_DEF_NUu, &asn_DEF_ZNUu, "3000000000" },
	{ &asn_DEF_NUu, &asn_DEF_ZNUu, "4294967295" },
	{ &asn_DEF_NUu, &asn_DEF_ZNUu, "4294967296" },
	{ &asn_DEF_NUu, &asn_DEF_ZNUu, "9223372036854775807" },
	{ &asn_DEF_NUu, &asn_DEF_ZNUu, "9223372036854775808" },
	{ &asn_DEF_NUu, &asn_DEF_ZNUu, "18446744073709551615" },
	{ &asn_DEF_NUc, &asn_DEF_ZNUc, "0" },
	{ &asn_DEF_NUc, &asn_DEF_ZNUc, "1" },
	{ &asn_DEF_NUc, &asn_DEF_ZNUc, "3" },
	{ &asn_DEF_NUc, &asn_DEF_ZNUc, "5" },
	{ &asn_DEF_NUc, &asn_DEF_ZNUc, "2147483648" },
	{ &asn_DEF_NUc, &asn_DEF_ZNUc, "3000000000" },
	{ &asn_DEF_NUc, &asn_DEF_ZNUc, "4294967295" },
	{ &asn_DEF_NUc, &asn_DEF_ZNUc, "4294967296" },
	{ &asn_DEF_NUc, &asn_DEF_ZNUc, "9223372036854775807" },
	{ &asn_DEF_NUc, &asn_DEF_ZNUc, "9223372036854775808" },
	{ &asn_DEF_NUc, &asn_DEF_ZNUc, "18446744073709551615" },
	{ &asn_DEF_NM, &asn_DEF_ZNM, "0" },
	{ &asn_DEF_NM, &asn_DEF_ZNM, "1" },
	{ &asn_DEF_NM, &asn_DEF_ZNM, "3" },
	{ &asn_DEF_NM, &asn_DEF_ZNM, "5" },
	{ &asn_DEF_NM, &asn_DEF_ZNM, "2147483648" },
	{ &asn_DEF_NM, &asn_DEF_ZNM, "3000000000" },
	{ &asn_DEF_NM, &asn_DEF_ZNM, "4294967295" },
	{ &asn_DEF_NM, &asn_DEF_ZNM, "4294967296" },
	{ &asn_DEF_NM, &asn_DEF_ZNM, "9223372036854775807" },
	{ &asn_DEF_NM, &asn_DEF_ZNM, "9223372036854775808" },
	{ &asn_DEF_NM, &asn_DEF_ZNM, "18446744073709551615" },
	{ &asn_DEF_NMx, &asn_DEF_ZNMx, "0" },
	{ &asn_DEF_NMx, &asn_DEF_ZNMx, "1" },
	{ &asn_DEF_NMx, &asn_DEF_ZNMx, "3" },
	{ &asn_DEF_NMx, &asn_DEF_ZNMx, "5" },
	{ &asn_DEF_NMx, &asn_DEF_ZNMx, "2147483648" },
	{ &asn_DEF_NMx, &asn_DEF_ZNMx, "3000000000" },
	{ &asn_DEF_NMx, &asn_DEF_ZNMx, "4294967295" },
	{ &asn_DEF_NMx, &asn_DEF_ZNMx, "4294967296" },
	{ &asn_DEF_NMx, &asn_DEF_ZNMx, "9223372036854775807" },
	{ &asn_DEF_NMx, &asn_DEF_ZNMx, "9223372036854775808" },
	{ &asn_DEF_NMx, &asn_DEF_ZNMx, "18446744073709551615" },
	{ &asn_DEF_NMc, &asn_DEF_ZNMc, "0" },
	{ &asn_DEF_NMc, &asn_DEF_ZNMc, "1" },
	{ &asn_DEF_NMc, &asn_DEF_ZNMc, "3" },
	{ &asn_DEF_NMc, &asn_DEF_ZNMc, "5" },
	{ &asn_DEF_NMc, &asn_DEF_ZNMc, "2147483648" },
	{ &asn_DEF_NMc, &asn_DEF_ZNMc, "3000000000" },
	{ &asn_DEF_NMc, &asn_DEF_ZNMc, "4294967295" },
	{ &asn_DEF_NMc, &asn_DEF_ZNMc, "4294967296" },
	{ &asn_DEF_NMc, &asn_DEF_ZNMc, "9223372036854775807" },
	{ &asn_DEF_NMc, &asn_DEF_ZNMc, "9223372036854775808" },
	{ &asn_DEF_NMc, &asn_DEF_ZNMc, "18446744073709551615" },
	{ &asn_DEF_NB, &asn_DEF_ZNB, "0" },
	{ &asn_DEF_NB, &asn_DEF_ZNB, "1" },
	{ &asn_DEF_NB, &asn_DEF_ZNB, "3" },
	{ &asn_DEF_NB, &asn_DEF_ZNB, "5" },
	{ &asn_DEF_NB, &asn_DEF_ZNB, "2147483648" },
	{ &asn_DEF_NB, &asn_DEF_ZNB, "3000000000" },
	{ &asn_DEF_NB, &asn_DEF_ZNB, "4294967295" },
	{ &asn_DEF_NB, &asn_DEF_ZNB, "4294967296" },
	{ &asn_DEF_NB, &asn_DEF_ZNB, "9223372036854775807" },
	{ &asn_DEF_NB, &asn_DEF_ZNB, "9223372036854775808" },
	{ &asn_DEF_NB, &asn_DEF_ZNB, "18446744073709551615" },
	{ &asn_DEF_NBc, &asn_DEF_ZNBc, "0" },
	{ &asn_DEF_NBc, &asn_DEF_ZNBc, "1" },
	{ &asn_DEF_NBc, &asn_DEF_ZNBc, "3" },
	{ &asn_DEF_NBc, &asn_DEF_ZNBc, "5" },
	{ &asn_DEF_NBc, &asn_DEF_ZNBc, "2147483648" },
	{ &asn_DEF_NBc, &asn_DEF_ZNBc, "3000000000" },
	{ &asn_DEF_NBc, &asn_DEF_ZNBc, "4294967295" },
	{ &asn_DEF_NBc, &asn_DEF_ZNBc, "4294967296" },
	{ &asn_DEF_NBc, &asn_DEF_ZNBc, "9223372036854775807" },
	{ &asn_DEF_NBc, &asn_DEF_ZNBc, "9223372036854775808" },
	{ &asn_DEF_NBc, &asn_DEF_ZNBc, "18446744073709551615" },
	{ &asn_DEF_E1, &asn_DEF_ZE1, "<p/>" },
	{ &asn_DEF_E1, &asn_DEF_ZE1, "<q/>" },
	{ &asn_DEF_E1, &asn_DEF_ZE1, "<r/>" },
	{ &asn_DEF_E2, &asn_DEF_ZE2, "<p/>" },
	{ &asn_DEF_E2, &asn_DEF_ZE2, "<q/>" },
	{ &asn_DEF_E2, &asn_DEF_ZE2, "<r/>" },
	{ &asn_DEF_E3, &asn_DEF_ZE3, "<p/>" },
	{ &asn_DEF_E3, &asn_DEF_ZE3, "<q/>" },
	{ &asn_DEF_E3, &asn_DEF_ZE3, "<r/>" },
	{ &asn_DEF_R1, &asn_DEF_ZR1, "0" },
	{ &asn_DEF_R1, &asn_DEF_ZR1, "1" },
	{ &asn_DEF_R1, &asn_DEF_ZR1, "1.5" },
	{ &asn_DEF_R1, &asn_DEF_ZR1, "10" },
	{ &asn_DEF_R1, &asn_DEF_ZR1, "-2.5" },
	{ &asn_DEF_R1, &asn_DEF_ZR1, "0.1" },
	{ &asn_DEF_R1, &asn_DEF_ZR1, "1E300" },
	{ &asn_DEF_R2, &asn_DEF_ZR2, "0" },
	{ &asn_DEF_R2, &asn_DEF_ZR2, "1" },
	{ &asn_DEF_R2, &asn_DEF_ZR2, "1.5" },
	{ &asn_DEF_R2, &asn_DEF_ZR2, "10" },
	{ &asn_DEF_R2, &asn_DEF_ZR2, "-2.5" },
	{ &asn_DEF_R2, &asn_DEF_ZR2, "0.1" },
	{ &asn_DEF_R2, &asn_DEF_ZR2, "1E300" },
	{ &asn_DEF_R3, &asn_DEF_ZR3, "0" },
	{ &asn_DEF_R3, &asn_DEF_ZR3, "1" },
	{ &asn_DEF_R3, &asn_DEF_ZR3, "1.5" },
	{ &asn_DEF_R3, &asn_DEF_ZR3, "10" },
	{ &asn_DEF_R3, &asn_DEF_ZR3, "-2.5" },
	{ &asn_DEF_R3, &asn_DEF_ZR3, "0.1" },
	{ &asn_DEF_R3, &asn_DEF_ZR3, "1E300" },
	{ &asn_DEF_V1, &asn_DEF_ZV1, "<a>5</a>" },
	{ &asn_DEF_V2, &asn_DEF_ZV2, "<a>5</a>" },
	{ &asn_DEF_W1, &asn_DEF_ZW1, "<INTEGER>5</INTEGER><INTEGER>2</INTEGER>" },
	{ &asn_DEF_W2, &asn_DEF_ZW2, "<INTEGER>5</INTEGER><INTEGER>2</INTEGER>" },
	{ &asn_DEF_C1, &asn_DEF_ZC1, "<g>5</g>" },
	{ &asn_DEF_C1, &asn_DEF_ZC1, "<h><true/></h>" },
	{ &asn_DEF_C2, &asn_DEF_ZC2, "<g>5</g>" },
	{ &asn_DEF_C2, &asn_DEF_ZC2, "<h><true/></h>" },
	{ &asn_DEF_S, &asn_DEF_ZS, "" },
	{ &asn_DEF_S, &asn_DEF_ZS, "<a>3</a>" },
	{ &asn_DEF_S, &asn_DEF_ZS, "<a>4</a>" },
	{ &asn_DEF_S, &asn_DEF_ZS, "<b>3000000000</b>" },
	{ &asn_DEF_S, &asn_DEF_ZS, "<b>7</b>" },
	{ &asn_DEF_S, &asn_DEF_ZS, "<c>5</c>" },
	{ &asn_DEF_S, &asn_DEF_ZS, "<c>18446744073709551615</c>" },
	{ &asn_DEF_S, &asn_DEF_ZS, "<d><r/></d>" },
	{ &asn_DEF_S, &asn_DEF_ZS, "<d><p/></d>" },
	{ &asn_DEF_S, &asn_DEF_ZS, "<e>1</e>" },
	{ &asn_DEF_S, &asn_DEF_ZS, "<e>2.5</e>" },
	{ &asn_DEF_S, &asn_DEF_ZS, "<f>4</f>" },
	{ &asn_DEF_S, &asn_DEF_ZS, "<f>9223372036854775808</f>" },
	{ &asn_DEF_T, &asn_DEF_ZT, "<a>3</a><b>7</b><c>9</c><d><p/></d><e>1</e><f>5</f><l><NMc>1</NMc></l><h><p>1</p></h><i><a>1</a></i><j><INTEGER>1</INTEGER></j><k><g>1</g></k><m>3</m><n>4</n>" },
	{ &asn_DEF_T, &asn_DEF_ZT, "<a>4</a><b>7</b><c>9</c><d><p/></d><e>1</e><f>5</f><l><NMc>1</NMc></l><h><p>1</p></h><i><a>1</a></i><j><INTEGER>1</INTEGER></j><k><g>1</g></k><m>3</m><n>4</n>" },
	{ &asn_DEF_T, &asn_DEF_ZT, "<a>3</a><b>4294967295</b><c>9</c><d><p/></d><e>1</e><f>5</f><l><NMc>1</NMc></l><h><p>1</p></h><i><a>1</a></i><j><INTEGER>1</INTEGER></j><k><g>1</g></k><m>3</m><n>4</n>" },
	{ &asn_DEF_T, &asn_DEF_ZT, "<a>3</a><b>7</b><c>18446744073709551615</c><d><p/></d><e>1</e><f>5</f><l><NMc>1</NMc></l><h><p>1</p></h><i><a>1</a></i><j><INTEGER>1</INTEGER></j><k><g>1</g></k><m>3</m><n>4</n>" },
	{ &asn_DEF_T, &asn_DEF_ZT, "<a>3</a><b>7</b><c>9</c><d><r/></d><e>1</e><f>5</f><l><NMc>1</NMc></l><h><p>1</p></h><i><a>1</a></i><j><INTEGER>1</INTEGER></j><k><g>1</g></k><m>3</m><n>4</n>" },
	{ &asn_DEF_T, &asn_DEF_ZT, "<a>3</a><b>7</b><c>9</c><d><p/></d><e>2.5</e><f>5</f><l><NMc>1</NMc></l><h><p>1</p></h><i><a>1</a></i><j><INTEGER>1</INTEGER></j><k><g>1</g></k><m>3</m><n>4</n>" },
	{ &asn_DEF_T, &asn_DEF_ZT, "<a>3</a><b>7</b><c>9</c><d><p/></d><e>1</e><f>9</f><l><NMc>1</NMc></l><h><p>1</p></h><i><a>1</a></i><j><INTEGER>1</INTEGER></j><k><g>1</g></k><m>3</m><n>4</n>" },
	{ &asn_DEF_T, &asn_DEF_ZT, "<a>3</a><b>7</b><c>9</c><d><p/></d><e>1</e><f>10</f><l><NMc>1</NMc></l><h><p>1</p></h><i><a>1</a></i><j><INTEGER>1</INTEGER></j><k><g>1</g></k><m>3</m><n>4</n>" },
	{ &asn_DEF_T, &asn_DEF_ZT, "<a>3</a><b>7</b><c>9</c><d><p/></d><e>1</e><f>5</f><l><NMc>18446744073709551615</NMc><NMc>2</NMc></l><h><p>1</p></h><i><a>1</a></i><j><INTEGER>1</INTEGER></j><k><g>1</g></k><m>3</m><n>4</n>" },
	{ &asn_DEF_T, &asn_DEF_ZT, "<a>3</a><b>7</b><c>9</c><d><p/></d><e>1</e><f>5</f><l><NMc>1</NMc></l><h><p>9223372036854775808</p></h><i><a>1</a></i><j><INTEGER>1</INTEGER></j><k><g>1</g></k><m>3</m><n>4</n>" },
	{ &asn_DEF_T, &asn_DEF_ZT, "<a>3</a><b>7</b><c>9</c><d><p/></d><e>1</e><f>5</f><l><NMc>1</NMc></l><h><q>1.5</q></h><i><a>1</a></i><j><INTEGER>1</INTEGER></j><k><g>1</g></k><m>3</m><n>4</n>" },
	{ &asn_DEF_T, &asn_DEF_ZT, "<a>3</a><b>7</b><c>9</c><d><p/></d><e>1</e><f>5</f><l><NMc>1</NMc></l><h><r><r/></r></h><i><a>1</a></i><j><INTEGER>1</INTEGER></j><k><g>1</g></k><m>3</m><n>4</n>" },
	{ &asn_DEF_T, &asn_DEF_ZT, "<a>3</a><b>7</b><c>9</c><d><p/></d><e>1</e><f>5</f><l><NMc>1</NMc></l><h><s>4000000000</s></h><i><a>1</a></i><j><INTEGER>1</INTEGER></j><k><g>1</g></k><m>3</m><n>4</n>" },
	{ &asn_DEF_T, &asn_DEF_ZT, "<a>3</a><b>7</b><c>9</c><d><p/></d><e>1</e><f>5</f><l><NMc>1</NMc></l><h><p>1</p></h><i><a>1</a></i><j><INTEGER>1</INTEGER></j><k><g>1</g></k><m>18446744073709551615</m><n>4</n>" },
	{ &asn_DEF_T, &asn_DEF_ZT, "<a>3</a><b>7</b><c>9</c><d><p/></d><e>1</e><f>5</f><l><NMc>1</NMc></l><h><p>1</p></h><i><a>1</a></i><j><INTEGER>1</INTEGER></j><k><g>1</g></k><m>3</m><n>3000000000</n>" },
	{ &asn_DEF_Msg, &asn_DEF_ZMsg, "<id>1</id><val><BOOLEAN><true/></BOOLEAN></val>" },
	{ &asn_DEF_Msg, &asn_DEF_ZMsg, "<id>4000000000</id><val><NUc>5</NUc></val>" },
};

static const enum asn_transfer_syntax rules[] = {
	ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER,
	ATS_CANONICAL_OER, ATS_CANONICAL_XER, ATS_JER_MINIFIED
};

/* The plain types have a Z before their names, in element names too */
static void
xer_of(char *out, size_t size, const asn_TYPE_descriptor_t *td,
	   const char *in, int plain) {
	size_t n = snprintf(out, size, "<%s>", td->xml_tag);
	while(*in && n + 3 < size) {
		out[n++] = *in;
		if(*in++ == '<' && plain) {
			if(*in == '/') out[n++] = *in++;
			if(in[0] == 'N' && (in[1] == 'M' || in[1] == 'U'))
				out[n++] = 'Z';
		}
	}
	n += snprintf(out + n, size - n, "</%s>", td->xml_tag);
	assert(n < size);
}

static size_t
strip_z(char *buf, size_t size) {
	size_t i, n = 0;
	for(i = 0; i < size; i++)
		if(buf[i] != 'Z') buf[n++] = buf[i];
	return n;
}

/* Encodes; returns -1 if the value is refused */
static ssize_t
encode(enum asn_transfer_syntax rule, const asn_TYPE_descriptor_t *td,
	   const void *st, char *buf, size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, rule, td, st, buf, size);
	if(er.encoded < 0) return -1;
	assert((size_t)er.encoded < size);
	return er.encoded;
}

int
main(void) {
	size_t i, r;
	unsigned done = 0, refused = 0;

	for(i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
		const asn_TYPE_descriptor_t *td = values[i].td;
		const asn_TYPE_descriptor_t *pt = values[i].plain;
		char xer[1024], pxer[1024];
		void *st = 0, *pst = 0;
		asn_dec_rval_t rv, prv;

		xer_of(xer, sizeof(xer), td, values[i].xer, 0);
		xer_of(pxer, sizeof(pxer), pt, values[i].xer, 1);
		rv = asn_decode(0, ATS_BASIC_XER, td, &st, xer, strlen(xer));
		prv = asn_decode(0, ATS_BASIC_XER, pt, &pst, pxer, strlen(pxer));
		if(rv.code != prv.code) {
			fprintf(stderr, "%s %s: XER input %d, plain %d\n", td->name,
				values[i].xer, (int)rv.code, (int)prv.code);
			assert(rv.code == prv.code);
		}
		if(rv.code == RC_OK) {
			char ebuf[128], pebuf[128];
			size_t elen = sizeof(ebuf), pelen = sizeof(pebuf);
			int cc = asn_check_constraints(td, st, ebuf, &elen);
			int pcc = asn_check_constraints(pt, pst, pebuf, &pelen);
			assert(!cc == !pcc);
			for(r = 0; r < sizeof(rules) / sizeof(rules[0]); r++) {
				char buf[1024], pbuf[1024], again[1024];
				ssize_t n = encode(rules[r], td, st, buf, sizeof(buf));
				ssize_t pn = encode(rules[r], pt, pst, pbuf, sizeof(pbuf));
				void *back = 0;

				if(pn >= 0
				   && (rules[r] == ATS_CANONICAL_XER
					   || rules[r] == ATS_JER_MINIFIED))
					pn = strip_z(pbuf, pn);
				if(n != pn || (n > 0 && memcmp(buf, pbuf, n))) {
					fprintf(stderr, "%s %s rule %d: %d octets, plain %d\n",
						td->name, values[i].xer, (int)rules[r], (int)n,
						(int)pn);
					assert(!"differs from the type without the class");
				}
				if(n < 0) {
					refused++;
					continue;
				}
				rv = asn_decode(0, rules[r], td, &back, buf, n);
				if(rv.code == RC_OK) {
					assert(encode(rules[r], td, back, again,
							sizeof(again)) == n);
					assert(!memcmp(buf, again, n));
					done++;
				} else {
					/* DER and XER write values outside of the
					 * constraints: the decoder may refuse them */
					assert(cc);
				}
				ASN_STRUCT_FREE(*td, back);
			}
		}
		ASN_STRUCT_FREE(*td, st);
		ASN_STRUCT_FREE(*pt, pst);
	}
	fprintf(stderr, "%u encodings read back, %u refused\n", done, refused);
	assert(done > 500);
	return 0;
}
