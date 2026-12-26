/*
 * KNOWN-ISSUES row 739: the identifier of an object written with a value name
 * in the body of a parameterized object set of another module.
 */
#undef NDEBUG
#include <assert.h>
#include <asn_application.h>
#include <PDU.h>
#include <PDUO.h>

static int
reads(const asn_TYPE_descriptor_t *td, const unsigned char *buf, size_t size) {
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, ATS_BER, td, &st, buf, size);
	ASN_STRUCT_FREE(*td, st);
	return rv.code == RC_OK;
}

int
main(void) {
	/* id 7 (red of the body's module) BOOLEAN, id 9 (of the user's) none */
	static const unsigned char id7[] = {
		0x30, 0x08, 0x80, 0x01, 0x07, 0xa1, 0x03, 0x01, 0x01, 0xff };
	static const unsigned char id9[] = {
		0x30, 0x08, 0x80, 0x01, 0x09, 0xa1, 0x03, 0x01, 0x01, 0xff };
	/* blue, written in an actual parameter in the body: 3, not 8 */
	static const unsigned char id3[] = {
		0x30, 0x07, 0x80, 0x01, 0x03, 0xa1, 0x02, 0x05, 0x00 };
	static const unsigned char id8[] = {
		0x30, 0x07, 0x80, 0x01, 0x08, 0xa1, 0x02, 0x05, 0x00 };
	/* { iso 7 1 } and { iso 9 1 } */
	static const unsigned char oid7[] = {
		0x30, 0x09, 0x80, 0x02, 0x2f, 0x01, 0xa1, 0x03, 0x01, 0x01, 0xff };
	static const unsigned char oid9[] = {
		0x30, 0x09, 0x80, 0x02, 0x31, 0x01, 0xa1, 0x03, 0x01, 0x01, 0xff };

	assert(reads(&asn_DEF_PDU, id7, sizeof(id7)));
	assert(!reads(&asn_DEF_PDU, id9, sizeof(id9)));
	assert(reads(&asn_DEF_PDU, id3, sizeof(id3)));
	assert(!reads(&asn_DEF_PDU, id8, sizeof(id8)));
	assert(reads(&asn_DEF_PDUO, oid7, sizeof(oid7)));
	assert(!reads(&asn_DEF_PDUO, oid9, sizeof(oid9)));
	return 0;
}
