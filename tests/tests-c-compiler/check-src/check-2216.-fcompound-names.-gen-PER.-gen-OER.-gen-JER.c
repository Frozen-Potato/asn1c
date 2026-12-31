/*
 * The XML element of an open type value for the kinds of types an object may
 * give (X.681 14.12, X.680 14.2); the names written before are still read.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <M.h>
#include <L.h>

/* The canonical XML of the value read from `in` is `want`; reading that, and
 * the basic XML, gives the same DER */
static void
xml(const asn_TYPE_descriptor_t *td, const char *in, const char *want) {
	const enum asn_transfer_syntax syn[] = { ATS_CANONICAL_XER, ATS_BASIC_XER, ATS_DER };
	unsigned char out[3][1024], again[1024];
	ssize_t len[3];
	void *p = 0;
	asn_dec_rval_t rv = asn_decode(0, ATS_BASIC_XER, td, &p, in, strlen(in));
	int i;

	if(rv.code != RC_OK) fprintf(stderr, "%s: cannot read %s\n", td->name, in);
	assert(rv.code == RC_OK);
	for(i = 0; i < 3; i++) {
		asn_enc_rval_t er = asn_encode_to_buffer(0, syn[i], td, p, out[i], sizeof(out[i]));
		assert(er.encoded > 0 && (size_t)er.encoded < sizeof(out[i]));
		len[i] = er.encoded;
	}
	if((size_t)len[0] != strlen(want) || memcmp(out[0], want, len[0])) {
		fprintf(stderr, "%s: %.*s, not %s\n", td->name, (int)len[0], out[0], want);
		assert(!"XML");
	}
	ASN_STRUCT_FREE(*td, p);
	for(i = 0; i < 2; i++) {
		asn_enc_rval_t er;
		p = 0;
		rv = asn_decode(0, ATS_BASIC_XER, td, &p, out[i], len[i]);
		assert(rv.code == RC_OK);
		er = asn_encode_to_buffer(0, ATS_DER, td, p, again, sizeof(again));
		assert(er.encoded == len[2] && !memcmp(again, out[2], len[2]));
		ASN_STRUCT_FREE(*td, p);
	}
}

int
main() {
	xml(&asn_DEF_M, "<M><id>1</id><v><S><k>1</k></S></v></M>",
		"<M><id>1</id><v><S><k>1</k></S></v></M>");
	xml(&asn_DEF_M, "<M><id>2</id><v><S><k>1</k></S></v></M>",
		"<M><id>2</id><v><S><k>1</k></S></v></M>");
	xml(&asn_DEF_M, "<M><id>2</id><v><S_2><k>1</k></S_2></v></M>",
		"<M><id>2</id><v><S><k>1</k></S></v></M>");
	xml(&asn_DEF_M, "<M><id>3</id><v><S><k>1</k></S></v></M>",
		"<M><id>3</id><v><S><k>1</k></S></v></M>");
	xml(&asn_DEF_M, "<M><id>3</id><v><S_3><k>1</k></S_3></v></M>",
		"<M><id>3</id><v><S><k>1</k></S></v></M>");
	xml(&asn_DEF_M, "<M><id>4</id><v><I>1</I></v></M>",
		"<M><id>4</id><v><I>1</I></v></M>");
	xml(&asn_DEF_M, "<M><id>5</id><v><I>1</I></v></M>",
		"<M><id>5</id><v><I>1</I></v></M>");
	xml(&asn_DEF_M, "<M><id>5</id><v><I_2>1</I_2></v></M>",
		"<M><id>5</id><v><I>1</I></v></M>");
	/* X.680 14.2: a LOW LINE before "XML"; the form without it is read */
	xml(&asn_DEF_M, "<M><id>6</id><v><XMLthing>1</XMLthing></v></M>",
		"<M><id>6</id><v><_XMLthing>1</_XMLthing></v></M>");
	xml(&asn_DEF_M, "<M><id>6</id><v><_XMLthing>1</_XMLthing></v></M>",
		"<M><id>6</id><v><_XMLthing>1</_XMLthing></v></M>");
	xml(&asn_DEF_M, "<M><id>7</id><v><Far><k>1</k></Far></v></M>",
		"<M><id>7</id><v><Far><k>1</k></Far></v></M>");
	xml(&asn_DEF_M, "<M><id>8</id><v><Far><k>1</k></Far></v></M>",
		"<M><id>8</id><v><Far><k>1</k></Far></v></M>");
	xml(&asn_DEF_M, "<M><id>8</id><v><Far_2><k>1</k></Far_2></v></M>",
		"<M><id>8</id><v><Far><k>1</k></Far></v></M>");
	xml(&asn_DEF_M, "<M><id>9</id><v><SEQUENCE><p>1</p></SEQUENCE></v></M>",
		"<M><id>9</id><v><SEQUENCE><p>1</p></SEQUENCE></v></M>");
	xml(&asn_DEF_M, "<M><id>10</id><v><SEQUENCE><p>1</p></SEQUENCE></v></M>",
		"<M><id>10</id><v><SEQUENCE><p>1</p></SEQUENCE></v></M>");
	xml(&asn_DEF_M, "<M><id>10</id><v><Par_2><p>1</p></Par_2></v></M>",
		"<M><id>10</id><v><SEQUENCE><p>1</p></SEQUENCE></v></M>");
	xml(&asn_DEF_M, "<M><id>11</id><v><INTEGER>1</INTEGER></v></M>",
		"<M><id>11</id><v><INTEGER>1</INTEGER></v></M>");
	xml(&asn_DEF_M, "<M><id>12</id><v><INTEGER>1</INTEGER></v></M>",
		"<M><id>12</id><v><INTEGER>1</INTEGER></v></M>");
	xml(&asn_DEF_M, "<M><id>13</id><v><SEQUENCE_OF><INTEGER>1</INTEGER></SEQUENCE_OF></v></M>",
		"<M><id>13</id><v><SEQUENCE_OF><INTEGER>1</INTEGER></SEQUENCE_OF></v></M>");
	xml(&asn_DEF_M, "<M><id>14</id><v><SEQUENCE_OF><INTEGER>1</INTEGER></SEQUENCE_OF></v></M>",
		"<M><id>14</id><v><SEQUENCE_OF><INTEGER>1</INTEGER></SEQUENCE_OF></v></M>");
	xml(&asn_DEF_M, "<M><id>15</id><v><My-Type><k>1</k></My-Type></v></M>",
		"<M><id>15</id><v><My-Type><k>1</k></My-Type></v></M>");
	xml(&asn_DEF_M, "<M><id>16</id><v><My-Type><k>1</k></My-Type></v></M>",
		"<M><id>16</id><v><My-Type><k>1</k></My-Type></v></M>");
	xml(&asn_DEF_M, "<M><id>16</id><v><My-Type_2><k>1</k></My-Type_2></v></M>",
		"<M><id>16</id><v><My-Type><k>1</k></My-Type></v></M>");
	return 0;
}
