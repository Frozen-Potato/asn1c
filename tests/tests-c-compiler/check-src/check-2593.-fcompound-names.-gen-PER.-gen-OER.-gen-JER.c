/*
 * X.680 51.6.2, X.682 10.7: the type constraint of an open type with a
 * component relation: the value is one of the type also.
 */
#undef	NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <A.h>
#include <U1.h>
#include <U2.h>
#include <U3.h>
#include <U4.h>
#include <U5.h>

static const struct {
	int valid;
	const char *xer;
} cases[] = {
	{ 1, "<A><plain><id>1</id><v><INTEGER>7</INTEGER></v></plain></A>" },
	{ 0, "<A><plain><id>2</id><v><BOOLEAN><true/></BOOLEAN></v></plain></A>" },
	{ 1, "<A><plain><id>3</id><v><MyInt>7</MyInt></v></plain></A>" },
	{ 1, "<A><plain><id>4</id><v><Tagged>7</Tagged></v></plain></A>" },
	{ 1, "<A><range><id>1</id><v><INTEGER>5</INTEGER></v></range></A>" },
	{ 0, "<A><range><id>1</id><v><INTEGER>6</INTEGER></v></range></A>" },
	{ 1, "<A><range><id>3</id><v><MyInt>3</MyInt></v></range></A>" },
	{ 0, "<A><range><id>3</id><v><MyInt>9</MyInt></v></range></A>" },
	{ 1, "<A><range><id>4</id><v><Tagged>5</Tagged></v></range></A>" },
	{ 0, "<A><range><id>4</id><v><Tagged>6</Tagged></v></range></A>" },
	{ 0, "<A><range><id>2</id><v><BOOLEAN><true/></BOOLEAN></v></range></A>" },
	{ 1, "<A><my><id>1</id><v><INTEGER>10</INTEGER></v></my></A>" },
	{ 0, "<A><my><id>1</id><v><INTEGER>11</INTEGER></v></my></A>" },
	{ 1, "<A><my><id>3</id><v><MyInt>3</MyInt></v></my></A>" },
	{ 1, "<A><small><id>1</id><v><INTEGER>3</INTEGER></v></small></A>" },
	{ 0, "<A><small><id>1</id><v><INTEGER>5</INTEGER></v></small></A>" },
	{ 1, "<A><small><id>3</id><v><MyInt>3</MyInt></v></small></A>" },
	{ 0, "<A><small><id>3</id><v><MyInt>5</MyInt></v></small></A>" },
	{ 1, "<A><val><id>1</id><v><INTEGER>5</INTEGER></v></val></A>" },
	{ 1, "<A><val><id>1</id><v><INTEGER>4</INTEGER></v></val></A>" },
	{ 1, "<A><val><id>3</id><v><MyInt>5</MyInt></v></val></A>" },
	{ 1, "<A><val><id>2</id><v><BOOLEAN><true/></BOOLEAN></v></val></A>" },
	{ 1, "<A><uni><id>1</id><v><INTEGER>1</INTEGER></v></uni></A>" },
	{ 0, "<A><uni><id>1</id><v><INTEGER>2</INTEGER></v></uni></A>" },
	{ 1, "<A><uni><id>2</id><v><BOOLEAN><true/></BOOLEAN></v></uni></A>" },
	{ 1, "<A><seq><id>5</id><v><Sq><x>1</x></Sq></v></seq></A>" },
	{ 0, "<A><seq><id>1</id><v><INTEGER>1</INTEGER></v></seq></A>" },
	{ 1, "<A><seq2><id>5</id><v><Sq><x>1</x></Sq></v></seq2></A>" },
	{ 0, "<A><seq2><id>1</id><v><INTEGER>1</INTEGER></v></seq2></A>" },
	{ 1, "<A><str><id>6</id><v><IA5String>ab</IA5String></v></str></A>" },
	{ 0, "<A><str><id>6</id><v><IA5String>abc</IA5String></v></str></A>" },
	{ 0, "<A><str><id>1</id><v><INTEGER>1</INTEGER></v></str></A>" },
	{ 1, "<A><en><id>8</id><v><En><a/></En></v></en></A>" },
	{ 0, "<A><en><id>1</id><v><INTEGER>1</INTEGER></v></en></A>" },
	{ 1, "<A><oct><id>7</id><v><OCTET_STRING>01</OCTET_STRING></v></oct></A>" },
	{ 0, "<A><oct><id>7</id><v><OCTET_STRING>0102</OCTET_STRING></v></oct></A>" },
	{ 0, "<A><oct><id>2</id><v><BOOLEAN><true/></BOOLEAN></v></oct></A>" },
	{ 1, "<A><opt><id>1</id><v><INTEGER>1</INTEGER></v></opt></A>" },
	{ 1, "<A><opt><id>2</id></opt></A>" },
	{ 0, "<A><opt><id>2</id><v><BOOLEAN><true/></BOOLEAN></v></opt></A>" },
	{ 1, "<A><lst><id>1</id><w><OPEN_TYPE><INTEGER>1</INTEGER></OPEN_TYPE><OPEN_TYPE><INTEGER>2</INTEGER></OPEN_TYPE></w></lst></A>" },
	{ 0, "<A><lst><id>2</id><w><OPEN_TYPE><BOOLEAN><true/></BOOLEAN></OPEN_TYPE></w></lst></A>" },
	{ 1, "<A><lst><id>2</id><w></w></lst></A>" },
	{ 1, "<A><ext><id>1</id><v><INTEGER>1</INTEGER></v></ext></A>" },
	{ 0, "<A><ext><id>2</id><v><BOOLEAN><true/></BOOLEAN></v></ext></A>" },
	{ 0, "<A><none><id>1</id><v><BOOLEAN><true/></BOOLEAN></v></none></A>" },
	{ 1, "<A><nu><id>1</id><v><INTEGER>1</INTEGER></v></nu></A>" },
	{ 0, "<A><nu><id>1</id><v><BOOLEAN><true/></BOOLEAN></v></nu></A>" },
};

/* useful time types beside the types which they are tagged from */
static const struct {
	const asn_TYPE_descriptor_t *td;
	int valid;
	const char *xer;
} useful[] = {
	{ &asn_DEF_U1, 1,
	  "<U1><id>1</id><v><DATE>2001-01-01</DATE></v></U1>" },
	{ &asn_DEF_U1, 1,
	  "<U1><id>2</id><v><TIME>2001-01-01</TIME></v></U1>" },
	{ &asn_DEF_U1, 0,
	  "<U1><id>3</id><v><INTEGER>5</INTEGER></v></U1>" },
	{ &asn_DEF_U2, 1,
	  "<U2><id>1</id><v><DATE>2001-01-01</DATE></v></U2>" },
	{ &asn_DEF_U3, 1,
	  "<U3><id>1</id><v><GeneralizedTime>20010101120000Z</GeneralizedTime></v></U3>" },
	{ &asn_DEF_U3, 1,
	  "<U3><id>2</id><v><VisibleString>a</VisibleString></v></U3>" },
	{ &asn_DEF_U3, 1,
	  "<U3><id>3</id><v><UTCTime>010101120000Z</UTCTime></v></U3>" },
	{ &asn_DEF_U4, 1,
	  "<U4><id>1</id><v><DATE>2001-01-01</DATE></v></U4>" },
	{ &asn_DEF_U4, 1,
	  "<U4><id>2</id><v><TIME>2001-01-01</TIME></v></U4>" },
	{ &asn_DEF_U4, 0,
	  "<U4><id>3</id><v><INTEGER>5</INTEGER></v></U4>" },
	{ &asn_DEF_U5, 1,
	  "<U5><id>1</id><v><GeneralizedTime>20010101120000Z</GeneralizedTime></v></U5>" },
	{ &asn_DEF_U5, 1,
	  "<U5><id>2</id><v><VisibleString>010101120000Z</VisibleString></v></U5>" },
	{ &asn_DEF_U5, 1,
	  "<U5><id>3</id><v><UTCTime>010101120000Z</UTCTime></v></U5>" },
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

	{
		size_t n;

		for(n = 0; n < sizeof(useful) / sizeof(useful[0]); n++) {
			void *st = 0;
			asn_dec_rval_t rv = xer_decode(0, useful[n].td, &st,
				useful[n].xer, strlen(useful[n].xer));

			printf("%s\n", useful[n].xer);
			assert(rv.code == RC_OK);
			assert(!asn_check_constraints(useful[n].td, st, 0, 0)
			       == useful[n].valid);
			ASN_STRUCT_FREE(*useful[n].td, st);
		}
	}

	return 0;
}
