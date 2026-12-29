/*
 * 2550: a constraint with an open type value (X.681 14.6) is not checked; a
 * table constraint beside it is, for UNIQUE and other class fields and for
 * closed and extensible object sets (X.682 10.19, 10.20; X.681 12.9).
 */
#undef NDEBUG
#include <stdio.h>
#include <assert.h>

#include <asn_application.h>

#include <A.h>
#include <B.h>
#include <C.h>
#include <D.h>

/*
 * { id, v INTEGER 7 } in DER. 7 is no value of the constraint on v, which is
 * not checked. `ok` is what the table constraint says of the id.
 */
static void
check(const asn_TYPE_descriptor_t *td, int id, int ok) {
	unsigned char buf[] = {0x30, 0x08, 0x80, 0x01, 0x00,
			       0xa1, 0x03, 0x02, 0x01, 0x07};
	void *st = 0;
	asn_dec_rval_t rv;
	int valid = 0;

	buf[4] = id;
	rv = asn_decode(0, ATS_DER, td, &st, buf, sizeof(buf));
	if(rv.code == RC_OK)
		valid = !asn_check_constraints(td, st, 0, 0);
	fprintf(stderr, "%s id %d: %s\n", td->name, id, valid ? "valid" : "refused");
	assert(valid == ok);
	ASN_STRUCT_FREE(*td, st);
}

int
main(void) {
	const asn_TYPE_descriptor_t *tds[] = {&asn_DEF_A, &asn_DEF_B,
					      &asn_DEF_C, &asn_DEF_D};
	size_t i;

	for(i = 0; i < sizeof(tds) / sizeof(tds[0]); i++) {
		check(tds[i], 1, 1);	/* INTEGER, the type of the row */
		check(tds[i], 2, 0);	/* the row of 2 has BOOLEAN */
		/* no row: the C structure holds no value of an unknown type */
		check(tds[i], 3, 0);
	}

	return 0;
}
