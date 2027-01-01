/*
 * Table constraints on a value set field taken through link fields (X.682
 * 10.6 c, 10.19 b; X.681 13.4): 'o' is a permitted value, 'x' a refused one.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <T.h>
#include <U.h>
#include <W.h>

static int ok(const asn_TYPE_descriptor_t *td, long i, long n, int has) {
	char x[200]; void *st = 0; int r;
	int l = td == &asn_DEF_U ? snprintf(x, sizeof x, "<U><n>%ld</n></U>", n)
		: has ? snprintf(x, sizeof x, "<%s><i>%ld</i><n>%ld</n></%s>", td->xml_tag, i, n, td->xml_tag)
		: snprintf(x, sizeof x, "<%s><i>%ld</i></%s>", td->xml_tag, i, td->xml_tag);
	if(xer_decode(0, td, &st, x, l).code != RC_OK) r = 'd';
	else r = asn_check_constraints(td, st, 0, 0) ? 'x' : 'o';
	ASN_STRUCT_FREE(*td, st);
	return r;
}
/* for i from 1 to 5: without n, then n from 0 to 10; of T, then of W */
static const char *const want[] = {
	"oxoooxxxxxxx",
	"oxoooxxxoxox",
	"oxxxxxxxoxox",
	"oxxxxxxxxxxx",
	"oxxxxxxxxxxx",
	"oxxxxxxxxxxx",
	"oxxxxxxxxxxx",
	"oxxxxxxxxxxx",
	"xxxxxxxxxxxx",
	"xxxxxxxxxxxx",
};

int
main() {
	long i, n;
	char got[16];

	for(n = 0; n <= 10; n++)
		got[n] = ok(&asn_DEF_U, 0, n, 1);
	got[n] = 0;
	assert(!strcmp(got, "xoooxxxoxox"));

	for(i = 0; i < 10; i++) {
		const asn_TYPE_descriptor_t *td = i % 2 ? &asn_DEF_W : &asn_DEF_T;

		got[0] = ok(td, i / 2 + 1, 0, 0);
		for(n = 0; n <= 10; n++)
			got[n + 1] = ok(td, i / 2 + 1, n, 1);
		got[12] = 0;
		assert(!strcmp(got, want[i]));
	}
	return 0;
}
