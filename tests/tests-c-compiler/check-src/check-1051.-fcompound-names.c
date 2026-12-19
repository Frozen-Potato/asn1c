#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <Rec.h>

static void
chk(const char *name, const char *xer, int expect_ok) {
	void *st = NULL;
	char err[256];
	size_t el = sizeof(err);
	asn_dec_rval_t rv = asn_decode(NULL, ATS_CANONICAL_XER, &asn_DEF_Rec, &st,
				       xer, strlen(xer));
	assert(rv.code == RC_OK);
	{
		int rc = asn_check_constraints(&asn_DEF_Rec, st, err, &el);
		if(expect_ok && rc != 0) {
			fprintf(stderr, "%s: expected ok, got rc=%d: %s\n", name, rc, err);
			abort();
		}
		if(!expect_ok && rc == 0) {
			fprintf(stderr, "%s: expected fail, got ok\n", name);
			abort();
		}
	}
	ASN_STRUCT_FREE(asn_DEF_Rec, st);
}

int
main(void) {
	chk("row1-dflt-omitted",
	    "<Rec><id>1</id><sub><a>10</a></sub>"
	    "<bag><INTEGER>1</INTEGER><INTEGER>2</INTEGER></bag>"
	    "<lst><INTEGER>1</INTEGER><INTEGER>2</INTEGER></lst>"
	    "<cho><x>3</x></cho>"
	    "<inl><p>7</p><q><true/><false/></q></inl></Rec>", 1);
	chk("row1-dflt-explicit",
	    "<Rec><id>1</id><sub><a>10</a><d>5</d></sub>"
	    "<bag><INTEGER>1</INTEGER><INTEGER>2</INTEGER></bag>"
	    "<lst><INTEGER>1</INTEGER><INTEGER>2</INTEGER></lst>"
	    "<cho><x>3</x></cho>"
	    "<inl><p>7</p><q><true/><false/></q></inl></Rec>", 1);
	chk("row1-setof-reordered",
	    "<Rec><id>1</id><sub><a>10</a></sub>"
	    "<bag><INTEGER>2</INTEGER><INTEGER>1</INTEGER></bag>"
	    "<lst><INTEGER>1</INTEGER><INTEGER>2</INTEGER></lst>"
	    "<cho><x>3</x></cho>"
	    "<inl><p>7</p><q><false/><true/></q></inl></Rec>", 1);
	chk("row1-seqof-reordered",
	    "<Rec><id>1</id><sub><a>10</a></sub>"
	    "<bag><INTEGER>1</INTEGER><INTEGER>2</INTEGER></bag>"
	    "<lst><INTEGER>2</INTEGER><INTEGER>1</INTEGER></lst>"
	    "<cho><x>3</x></cho>"
	    "<inl><p>7</p><q><true/><false/></q></inl></Rec>", 0);
	chk("row1-dflt-wrong",
	    "<Rec><id>1</id><sub><a>10</a><d>6</d></sub>"
	    "<bag><INTEGER>1</INTEGER><INTEGER>2</INTEGER></bag>"
	    "<lst><INTEGER>1</INTEGER><INTEGER>2</INTEGER></lst>"
	    "<cho><x>3</x></cho>"
	    "<inl><p>7</p><q><true/><false/></q></inl></Rec>", 0);
	chk("row2-empty-cell-absent",
	    "<Rec><id>2</id>"
	    "<bag><INTEGER>3</INTEGER><INTEGER>4</INTEGER></bag>"
	    "<lst><INTEGER>4</INTEGER><INTEGER>5</INTEGER></lst>"
	    "<cho><y><true/></y></cho>"
	    "<inl><p>8</p><q><false/></q></inl></Rec>", 1);
	chk("row2-empty-cell-present",
	    "<Rec><id>2</id><sub><a>99</a></sub>"
	    "<bag><INTEGER>3</INTEGER><INTEGER>4</INTEGER></bag>"
	    "<lst><INTEGER>4</INTEGER><INTEGER>5</INTEGER></lst>"
	    "<cho><y><true/></y></cho>"
	    "<inl><p>8</p><q><false/></q></inl></Rec>", 1);
	chk("row2-wrong-inl",
	    "<Rec><id>2</id>"
	    "<bag><INTEGER>3</INTEGER><INTEGER>4</INTEGER></bag>"
	    "<lst><INTEGER>4</INTEGER><INTEGER>5</INTEGER></lst>"
	    "<cho><y><true/></y></cho>"
	    "<inl><p>99</p><q><false/></q></inl></Rec>", 0);
	return 0;
}
