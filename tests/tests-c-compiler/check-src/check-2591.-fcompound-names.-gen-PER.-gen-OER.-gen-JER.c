/*
 * X.682 10.19 b: a component typed by a value set field selects the objects
 * whose sets hold its value.
 */
#undef	NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <A.h>

static const struct {
	int valid;
	const char *xer;
} cases[] = {
	{ 1, "<A><v><k>01</k><v>5</v></v></A>" },
	{ 0, "<A><v><k>01</k><v>6</v></v></A>" },
	{ 1, "<A><v><k>02</k><v>5</v></v></A>" },
	{ 1, "<A><v><k>02</k><v>6</v></v></A>" },
	{ 1, "<A><v><k>03</k><v>6</v></v></A>" },
	{ 0, "<A><v><k>03</k><v>5</v></v></A>" },
	{ 0, "<A><v><k>04</k><v>5</v></v></A>" },
	{ 1, "<A><tt><k>01</k><t><INTEGER>1</INTEGER></t></tt></A>" },
	{ 1, "<A><tt><k>02</k><t><INTEGER>1</INTEGER></t></tt></A>" },
	{ 1, "<A><tt><k>02</k><t><BOOLEAN><true/></BOOLEAN></t></tt></A>" },
	{ 1, "<A><tt><k>03</k><t><BOOLEAN><true/></BOOLEAN></t></tt></A>" },
	{ 1, "<A><s><k>a</k><v>01</v></s></A>" },
	{ 0, "<A><s><k>b</k><v>02</v></s></A>" },
	{ 1, "<A><s><k>x</k><v>02</v></s></A>" },
	{ 1, "<A><s><k>yy</k><v>02</v></s></A>" },
	{ 0, "<A><s><k>yy</k><v>01</v></s></A>" },
	{ 1, "<A><b><k>10</k><v>1</v></b></A>" },
	{ 1, "<A><b><k>11</k><v>2</v></b></A>" },
	{ 0, "<A><b><k>10</k><v>2</v></b></A>" },
	{ 0, "<A><b><k>01</k><v>1</v></b></A>" },
	{ 1, "<A><e><k><true/></k><u><INTEGER>1</INTEGER></u></e></A>" },
	{ 1, "<A><e><k><false/></k><u><BOOLEAN><true/></BOOLEAN></u></e></A>" },
	{ 1, "<A><x><k>01</k><v>1</v></x></A>" },
	{ 0, "<A><x><k>01</k><v>2</v></x></A>" },
	{ 1, "<A><x><k>77</k><v>1</v></x></A>" },
	{ 1, "<A><x><k>02</k><v>2</v></x></A>" },
	{ 1, "<A><x><k>02</k><v>1</v></x></A>" },
};

int
main(void) {
	size_t i;

	for(i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
		A_t *a = 0;
		asn_dec_rval_t rv = xer_decode(0, &asn_DEF_A, (void **)&a,
			cases[i].xer, strlen(cases[i].xer));
		int valid;

		assert(rv.code == RC_OK);
		valid = asn_check_constraints(&asn_DEF_A, a, NULL, NULL) == 0;
		if(valid != cases[i].valid) {
			printf("%s: %d\n", cases[i].xer, valid);
			assert(valid == cases[i].valid);
		}
		ASN_STRUCT_FREE(asn_DEF_A, a);
	}

	/* random filling gives values which the check accepts */
	for(i = 0; i < 1000; i++) {
		A_t *a = 0;

		assert(asn_random_fill(&asn_DEF_A, (void **)&a, 256) == 0);
		assert(asn_check_constraints(&asn_DEF_A, a, NULL, NULL) == 0);
		ASN_STRUCT_FREE(asn_DEF_A, a);
	}

	return 0;
}
