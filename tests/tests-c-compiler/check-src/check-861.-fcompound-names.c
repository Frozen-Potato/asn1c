#undef NDEBUG
#include <assert.h>
#include <string.h>
#include <Id.h>
#include <IdD.h>
#include <IdI.h>
#include <IdP.h>

/*
 * A CharacterStringList in the setting of an identifier field (X.680 41.8):
 * the table holds the string of the list, and the table constraint finds it.
 * o1 has the name { "a", "b" }, o2 { pre, fix, {0, 1} } with pre = "pre" and
 * fix = "fix" (the Tuple {0, 1} is the character 0x01), the third object
 * { "i", "n" }.
 */

static int
check_id(const asn_TYPE_descriptor_t *td, void *s, const char *id, size_t len) {
	char errbuf[128];
	size_t errlen = sizeof(errbuf);
	OCTET_STRING_t *os = (OCTET_STRING_t *)s;
	int ret;

	assert(OCTET_STRING_fromBuf(os, id, (int)len) == 0);
	ret = asn_check_constraints(td, s, errbuf, &errlen);
	ASN_STRUCT_RESET(*td, s);
	return ret;
}

int
main(void) {
	Id_t id;
	IdD_t idd;
	IdI_t idi;
	IdP_t idp;

	memset(&id, 0, sizeof(id));
	memset(&idd, 0, sizeof(idd));
	memset(&idi, 0, sizeof(idi));
	memset(&idp, 0, sizeof(idp));

	assert(check_id(&asn_DEF_Id, &id, "ab", 2) == 0);
	assert(check_id(&asn_DEF_Id, &id, "prefix\001", 7) == 0);
	assert(check_id(&asn_DEF_Id, &id, "in", 2) == 0);
	assert(check_id(&asn_DEF_Id, &id, "a", 1) != 0);
	assert(check_id(&asn_DEF_Id, &id, "abc", 3) != 0);
	assert(check_id(&asn_DEF_Id, &id, "prefix", 6) != 0);

	/* { "caf", {0,0,0,233} } is the UTF-8 text of "cafe" with an e acute */
	assert(check_id(&asn_DEF_IdD, &idd, "caf\303\251", 5) == 0);
	assert(check_id(&asn_DEF_IdD, &idd, "ef", 2) == 0);
	assert(check_id(&asn_DEF_IdD, &idd, "cafe", 4) != 0);

	assert(check_id(&asn_DEF_IdI, &idi, "ab", 2) == 0);
	assert(check_id(&asn_DEF_IdI, &idi, "pq", 2) == 0);
	assert(check_id(&asn_DEF_IdI, &idi, "in", 2) != 0);

	/* parameterized objects */
	assert(check_id(&asn_DEF_IdP, &idp, "kz", 2) == 0);
	assert(check_id(&asn_DEF_IdP, &idp, "cd", 2) == 0);
	assert(check_id(&asn_DEF_IdP, &idp, "k", 1) != 0);

	return 0;
}
