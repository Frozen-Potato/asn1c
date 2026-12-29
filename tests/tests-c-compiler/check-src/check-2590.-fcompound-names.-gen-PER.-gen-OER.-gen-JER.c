/*
 * X.682 10.19, 10.20: a value set field (CL.&Vals) with a component relation
 * holds a value of the sets of the selected objects only.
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
	{ 1, "<A><ref><id>1</id><v>01</v></ref></A>" },
	{ 1, "<A><ref><id>1</id><v>02</v></ref></A>" },
	{ 0, "<A><ref><id>1</id><v>03</v></ref></A>" },
	{ 1, "<A><ref><id>2</id><v>05</v></ref></A>" },
	{ 1, "<A><ref><id>2</id><v>02</v></ref></A>" },
	{ 0, "<A><ref><id>2</id><v>03</v></ref></A>" },
	{ 1, "<A><ref><id>3</id><v>09</v></ref></A>" },
	{ 0, "<A><ref><id>3</id><v>00</v></ref></A>" },
	{ 1, "<A><par><id>4</id><v>07</v></par></A>" },
	{ 0, "<A><par><id>4</id><v>08</v></par></A>" },
	{ 1, "<A><par><id>5</id><v>08</v></par></A>" },
	{ 0, "<A><par><id>5</id><v>07</v></par></A>" },
	{ 1, "<A><imp><id>1</id><v>11</v></imp></A>" },
	{ 1, "<A><imp><id>1</id><v>12</v></imp></A>" },
	{ 0, "<A><imp><id>1</id><v>13</v></imp></A>" },
	{ 1, "<A><imp><id>2</id><v>13</v></imp></A>" },
	{ 1, "<A><def><id>1</id><v>AA</v></def></A>" },
	{ 0, "<A><def><id>1</id><v>BB</v></def></A>" },
	{ 1, "<A><def><id>2</id><v>BB</v></def></A>" },
	{ 0, "<A><def><id>2</id><v>AA</v></def></A>" },
	{ 0, "<A><opt><id>1</id><v>BB</v></opt></A>" },
	{ 1, "<A><opt><id>2</id><v>BB</v></opt></A>" },
	{ 0, "<A><opt><id>2</id><v>01</v></opt></A>" },
	{ 1, "<A><nu><id>1</id><v>01</v></nu></A>" },
	{ 1, "<A><nu><id>1</id><v>02</v></nu></A>" },
	{ 0, "<A><nu><id>1</id><v>03</v></nu></A>" },
	{ 1, "<A><nu><id>2</id><v>03</v></nu></A>" },
	{ 0, "<A><nu><id>2</id><v>01</v></nu></A>" },
	{ 1, "<A><ia><id>1</id><v>a</v></ia></A>" },
	{ 1, "<A><ia><id>1</id><v>abc</v></ia></A>" },
	{ 0, "<A><ia><id>1</id><v>abca</v></ia></A>" },
	{ 0, "<A><ia><id>1</id><v></v></ia></A>" },
	{ 0, "<A><ia><id>1</id><v>zz</v></ia></A>" },
	{ 1, "<A><ia><id>2</id><v>zz</v></ia></A>" },
	{ 0, "<A><ia><id>2</id><v>a</v></ia></A>" },
	{ 1, "<A><u8><id>1</id><v>a</v></u8></A>" },
	{ 1, "<A><u8><id>1</id><v>xy</v></u8></A>" },
	{ 0, "<A><u8><id>1</id><v>q</v></u8></A>" },
	{ 1, "<A><u8><id>2</id><v>q</v></u8></A>" },
	{ 0, "<A><u8><id>2</id><v>a</v></u8></A>" },
	{ 1, "<A><bmp><id>1</id><v>a</v></bmp></A>" },
	{ 1, "<A><bmp><id>1</id><v>xy</v></bmp></A>" },
	{ 0, "<A><bmp><id>1</id><v>q</v></bmp></A>" },
	{ 1, "<A><bmp><id>2</id><v>q</v></bmp></A>" },
	{ 0, "<A><bmp><id>2</id><v>a</v></bmp></A>" },
	{ 1, "<A><bit><id>1</id><v>1</v></bit></A>" },
	{ 1, "<A><bit><id>1</id><v>100</v></bit></A>" },
	{ 1, "<A><bit><id>1</id><v>011</v></bit></A>" },
	{ 1, "<A><bit><id>1</id><v>01100000</v></bit></A>" },
	{ 0, "<A><bit><id>1</id><v>01</v></bit></A>" },
	{ 1, "<A><bit><id>2</id><v>1</v></bit></A>" },
	{ 1, "<A><bit><id>2</id><v>1000</v></bit></A>" },
	{ 0, "<A><bit><id>2</id><v>01</v></bit></A>" },
	{ 1, "<A><bit><id>3</id><v></v></bit></A>" },
	{ 1, "<A><bit><id>3</id><v>0</v></bit></A>" },
	{ 0, "<A><bit><id>3</id><v>1</v></bit></A>" },
	{ 1, "<A><pb><id>1</id><v>1010</v></pb></A>" },
	{ 0, "<A><pb><id>1</id><v>101</v></pb></A>" },
	{ 1, "<A><pb><id>2</id><v>1</v></pb></A>" },
	{ 0, "<A><pb><id>2</id><v>10</v></pb></A>" },
	{ 1, "<A><re><id>1</id><v>0</v></re></A>" },
	{ 1, "<A><re><id>1</id><v>1</v></re></A>" },
	{ 0, "<A><re><id>1</id><v>2</v></re></A>" },
	{ 0, "<A><re><id>1</id><v>-0</v></re></A>" },
	{ 0, "<A><re><id>1</id><v><NOT-A-NUMBER/></v></re></A>" },
	{ 1, "<A><re><id>2</id><v><NOT-A-NUMBER/></v></re></A>" },
	{ 1, "<A><re><id>2</id><v>-0</v></re></A>" },
	{ 0, "<A><re><id>2</id><v>0</v></re></A>" },
	{ 0, "<A><re><id>2</id><v>1</v></re></A>" },
	{ 1, "<A><oid><id>1</id><v>1.2.3</v></oid></A>" },
	{ 1, "<A><oid><id>1</id><v>1.3</v></oid></A>" },
	{ 0, "<A><oid><id>1</id><v>2.100</v></oid></A>" },
	{ 1, "<A><oid><id>2</id><v>2.100</v></oid></A>" },
	{ 0, "<A><oid><id>2</id><v>1.2.3</v></oid></A>" },
	{ 1, "<A><ro><id>1</id><v>1.2</v></ro></A>" },
	{ 1, "<A><ro><id>1</id><v>3</v></ro></A>" },
	{ 0, "<A><ro><id>1</id><v>4</v></ro></A>" },
	{ 1, "<A><ro><id>2</id><v>4</v></ro></A>" },
	{ 0, "<A><ro><id>2</id><v>3</v></ro></A>" },
	{ 1, "<A><nl><id>1</id><v></v></nl></A>" },
	{ 1, "<A><en><id>1</id><v><a/></v></en></A>" },
	{ 0, "<A><en><id>1</id><v><b/></v></en></A>" },
	{ 1, "<A><en><id>2</id><v><b/></v></en></A>" },
	{ 1, "<A><en><id>2</id><v><c/></v></en></A>" },
	{ 0, "<A><en><id>2</id><v><a/></v></en></A>" },
	{ 1, "<A><en><id>3</id><v><b/></v></en></A>" },
	{ 1, "<A><sq><id>1</id><v><p>1</p></v></sq></A>" },
	{ 1, "<A><sq><id>1</id><v><p>2</p><q><true/></q></v></sq></A>" },
	{ 0, "<A><sq><id>1</id><v><p>2</p></v></sq></A>" },
	{ 0, "<A><sq><id>1</id><v><p>3</p></v></sq></A>" },
	{ 1, "<A><sq><id>2</id><v><p>3</p></v></sq></A>" },
	{ 0, "<A><sq><id>2</id><v><p>1</p></v></sq></A>" },
	{ 1, "<A><ch><id>1</id><v><i>1</i></v></ch></A>" },
	{ 1, "<A><ch><id>1</id><v><b><true/></b></v></ch></A>" },
	{ 0, "<A><ch><id>1</id><v><i>2</i></v></ch></A>" },
	{ 1, "<A><ch><id>2</id><v><i>2</i></v></ch></A>" },
	{ 0, "<A><ch><id>2</id><v><i>1</i></v></ch></A>" },
	{ 1, "<A><ls><id>1</id><v><INTEGER>1</INTEGER><INTEGER>2</INTEGER></v></ls></A>" },
	{ 1, "<A><ls><id>1</id><v></v></ls></A>" },
	{ 0, "<A><ls><id>1</id><v><INTEGER>3</INTEGER></v></ls></A>" },
	{ 1, "<A><ls><id>2</id><v><INTEGER>3</INTEGER></v></ls></A>" },
	{ 0, "<A><ls><id>2</id><v></v></ls></A>" },
	{ 1, "<A><ext><id>1</id><v>01</v></ext></A>" },
	{ 0, "<A><ext><id>1</id><v>02</v></ext></A>" },
	{ 1, "<A><ext><id>9</id><v>77</v></ext></A>" },
	{ 1, "<A><ext><id>9</id><v>01</v></ext></A>" },
	{ 1, "<A><op><id>1</id></op></A>" },
	{ 1, "<A><op><id>1</id><v>01</v></op></A>" },
	{ 0, "<A><op><id>1</id><v>03</v></op></A>" },
	{ 1, "<A><ex2><id>1</id><v>77</v></ex2></A>" },
	{ 1, "<A><ex2><id>2</id><v>02</v></ex2></A>" },
	{ 0, "<A><ex2><id>2</id><v>77</v></ex2></A>" },
	{ 1, "<A><ex2><id>3</id><v>03</v></ex2></A>" },
	{ 0, "<A><ex2><id>3</id><v>77</v></ex2></A>" },
	{ 1, "<A><da><id>1</id><v>2020-01-01</v></da></A>" },
	{ 0, "<A><da><id>1</id><v>2021-01-01</v></da></A>" },
	{ 1, "<A><da><id>2</id><v>2021-01-01</v></da></A>" },
	{ 1, "<A><tu><id>1</id><v><s>q</s></v></tu></A>" },
	{ 1, "<A><tu><id>2</id><v><s>b</s></v></tu></A>" },
	{ 0, "<A><tu><id>2</id><v><s>q</s></v></tu></A>" },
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
