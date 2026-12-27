/*
 * XER names of types whose names begin with "XML" (X.680 14.2): written with
 * a LOW LINE before them, and read also in the old form without it.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <XMLtop.h>
#include <XMLlist.h>
#include <XMLpick.h>

/* Made by hand: CANONICAL-XER of the values and their DER */
static const char top_xml[] =
	"<_XMLtop><one><a>5</a></one><list><_XMLnum>1</_XMLnum></list>"
	"<bound><_XMLnum>2</_XMLnum></bound><named><elem>3</elem></named>"
	"<plain><Xmlplain>4</Xmlplain></plain><id>1</id>"
	"<value><_XMLitem><a>6</a></_XMLitem></value></_XMLtop>";
static const unsigned char top_der[] = {
	0x30, 0x23, 0xa0, 0x03, 0x80, 0x01, 0x05,
	0xa1, 0x03, 0x02, 0x01, 0x01, 0xa2, 0x03, 0x02, 0x01, 0x02,
	0xa3, 0x03, 0x02, 0x01, 0x03, 0xa4, 0x03, 0x02, 0x01, 0x04,
	0x85, 0x01, 0x01, 0xa6, 0x05, 0x30, 0x03, 0x80, 0x01, 0x06 };
/* The form written before, and an unknown extension addition */
static const char top_old[] =
	"<XMLtop><one><a>5</a></one><list><XMLnum>1</XMLnum></list>"
	"<bound><XMLnum>2</XMLnum></bound><named><elem>3</elem></named>"
	"<plain><Xmlplain>4</Xmlplain></plain><id>1</id>"
	"<value><XMLitem><a>6</a></XMLitem></value></XMLtop>";
static const char top_ext[] =
	"<_XMLtop><one><a>5</a></one><list><_XMLnum>1</_XMLnum></list>"
	"<bound><_XMLnum>2</_XMLnum></bound><named><elem>3</elem></named>"
	"<plain><Xmlplain>4</Xmlplain></plain><id>1</id>"
	"<value><_XMLitem><a>6</a></_XMLitem></value>"
	"<later><_XMLnew>1</_XMLnew></later></_XMLtop>";

static const char list_xml[] =
	"<_XMLlist><_XMLitem><a>1</a></_XMLitem>"
	"<_XMLitem><a>2</a></_XMLitem></_XMLlist>";
static const char list_old[] =
	"<XMLlist><XMLitem><a>1</a></XMLitem><_XMLitem><a>2</a></_XMLitem>"
	"</XMLlist>";
static const unsigned char list_der[] = {
	0x30, 0x0a, 0x30, 0x03, 0x80, 0x01, 0x01, 0x30, 0x03, 0x80, 0x01, 0x02 };

static const char pick_xml[] = "<_XMLpick><alt>7</alt></_XMLpick>";
static const char pick_old[] = "<XMLpick><alt>7</alt></XMLpick>";
static const unsigned char pick_der[] = { 0x80, 0x01, 0x07 };

static void
check(const asn_TYPE_descriptor_t *td, const char *xml, const char *canonical,
	  const unsigned char *der, size_t der_size) {
	void *st = 0;
	unsigned char buf[1024];
	asn_dec_rval_t rv;
	asn_enc_rval_t er;

	printf("%s: %s\n", td->name, xml);
	rv = xer_decode(0, td, &st, xml, strlen(xml));
	assert(rv.code == RC_OK);
	assert(rv.consumed == strlen(xml));
	er = der_encode_to_buffer(td, st, buf, sizeof(buf));
	assert(er.encoded == (ssize_t)der_size);
	assert(memcmp(buf, der, der_size) == 0);
	er = asn_encode_to_buffer(0, ATS_CANONICAL_XER, td, st, buf, sizeof(buf));
	assert(er.encoded == (ssize_t)strlen(canonical));
	assert(memcmp(buf, canonical, er.encoded) == 0);
	ASN_STRUCT_FREE(*td, st);

	/* DER back to XER */
	st = 0;
	rv = ber_decode(0, td, &st, der, der_size);
	assert(rv.code == RC_OK);
	er = asn_encode_to_buffer(0, ATS_CANONICAL_XER, td, st, buf, sizeof(buf));
	assert(er.encoded == (ssize_t)strlen(canonical));
	assert(memcmp(buf, canonical, er.encoded) == 0);
	ASN_STRUCT_FREE(*td, st);
}

static void
refused(const asn_TYPE_descriptor_t *td, const char *xml) {
	void *st = 0;
	asn_dec_rval_t rv = xer_decode(0, td, &st, xml, strlen(xml));
	printf("%s: not read: %s\n", td->name, xml);
	assert(rv.code != RC_OK);
	ASN_STRUCT_FREE(*td, st);
}

int
main() {
	assert(strcmp(asn_DEF_XMLtop.name, "XMLtop") == 0);
	assert(strcmp(asn_DEF_XMLtop.xml_tag, "_XMLtop") == 0);

	check(&asn_DEF_XMLtop, top_xml, top_xml, top_der, sizeof(top_der));
	check(&asn_DEF_XMLtop, top_old, top_xml, top_der, sizeof(top_der));
	check(&asn_DEF_XMLtop, top_ext, top_xml, top_der, sizeof(top_der));
	check(&asn_DEF_XMLlist, list_xml, list_xml, list_der, sizeof(list_der));
	check(&asn_DEF_XMLlist, list_old, list_xml, list_der, sizeof(list_der));
	check(&asn_DEF_XMLpick, pick_xml, pick_xml, pick_der, sizeof(pick_der));
	check(&asn_DEF_XMLpick, pick_old, pick_xml, pick_der, sizeof(pick_der));

	refused(&asn_DEF_XMLpick, "<__XMLpick><alt>7</alt></__XMLpick>");
	refused(&asn_DEF_XMLpick, "<_XMpick><alt>7</alt></_XMpick>");
	refused(&asn_DEF_XMLpick, "<_alt><alt>7</alt></_alt>");

	return 0;
}
