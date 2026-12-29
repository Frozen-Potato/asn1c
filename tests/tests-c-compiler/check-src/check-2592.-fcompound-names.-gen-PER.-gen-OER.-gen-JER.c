/*
 * X.682 10.6 c: a value set field with a simple table constraint holds a value
 * of the set of some object.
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
	{ 1, "<A><oc><v>01</v></oc></A>" },
	{ 1, "<A><oc><v>03</v></oc></A>" },
	{ 0, "<A><oc><v>09</v></oc></A>" },
	{ 1, "<A><bs><v>1010</v></bs></A>" },
	{ 1, "<A><bs><v>1</v></bs></A>" },
	{ 0, "<A><bs><v>0</v></bs></A>" },
	{ 1, "<A><oi><v>1.2.3</v></oi></A>" },
	{ 1, "<A><oi><v>2.100</v></oi></A>" },
	{ 0, "<A><oi><v>1.3</v></oi></A>" },
	{ 1, "<A><ro><v>1.2</v></ro></A>" },
	{ 1, "<A><ro><v>3</v></ro></A>" },
	{ 0, "<A><ro><v>4</v></ro></A>" },
	{ 1, "<A><nu><v></v></nu></A>" },
	{ 1, "<A><sq><v><p>1</p></v></sq></A>" },
	{ 1, "<A><sq><v><p>2</p></v></sq></A>" },
	{ 0, "<A><sq><v><p>9</p></v></sq></A>" },
	{ 1, "<A><ch><v><i>1</i></v></ch></A>" },
	{ 1, "<A><ch><v><b><true/></b></v></ch></A>" },
	{ 0, "<A><ch><v><i>9</i></v></ch></A>" },
	{ 1, "<A><ls><v><INTEGER>3</INTEGER></v></ls></A>" },
	{ 0, "<A><ls><v><INTEGER>9</INTEGER></v></ls></A>" },
	{ 1, "<A><so><v><INTEGER>2</INTEGER><INTEGER>1</INTEGER></v></so></A>" },
	{ 0, "<A><so><v><INTEGER>9</INTEGER></v></so></A>" },
	{ 1, "<A><ia><v>a</v></ia></A>" },
	{ 1, "<A><ia><v>b</v></ia></A>" },
	{ 0, "<A><ia><v>z</v></ia></A>" },
	{ 1, "<A><en><v><a/></v></en></A>" },
	{ 1, "<A><en><v><b/></v></en></A>" },
	{ 0, "<A><en><v><c/></v></en></A>" },
	{ 1, "<A><bo><v><true/></v></bo></A>" },
	{ 0, "<A><bo><v><false/></v></bo></A>" },
	{ 1, "<A><re><v>1</v></re></A>" },
	{ 1, "<A><re><v>2</v></re></A>" },
	{ 0, "<A><re><v>3</v></re></A>" },
	{ 1, "<A><in><v>1</v></in></A>" },
	{ 1, "<A><in><v>2</v></in></A>" },
	{ 0, "<A><in><v>3</v></in></A>" },
	{ 1, "<A><dt><v>2020-01-01</v></dt></A>" },
	{ 0, "<A><dt><v>2022-01-01</v></dt></A>" },
	{ 1, "<A><lst><OCTET_STRING>01</OCTET_STRING></lst></A>" },
	{ 0, "<A><lst><OCTET_STRING>09</OCTET_STRING></lst></A>" },
	{ 1, "<A><alt>02</alt></A>" },
	{ 0, "<A><alt>09</alt></A>" },
	{ 1, "<A><opt></opt></A>" },
	{ 0, "<A><opt><v>09</v></opt></A>" },
	{ 1, "<A><set><v>02</v></set></A>" },
	{ 0, "<A><set><v>09</v></set></A>" },
	{ 1, "<A><ext><v>09</v></ext></A>" },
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
