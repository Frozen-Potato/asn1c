#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <asn_application.h>
#include <asn_ioc.h>
#include <Plain.h>
#include <Rel.h>
#include <Rel2.h>

/* The cell of the column `field` in row `row` of the table behind the id */
static const asn_ioc_cell_t *
cell_of(const asn_TYPE_descriptor_t *td, size_t row, const char *field) {
	const asn_ioc_key_t *key = td->elements[0].encoding_constraints.ioc_key;
	size_t col;
	assert(key && key->set);
	for(col = 0; col < key->set->columns_count; col++) {
		const asn_ioc_cell_t *c =
			&key->set->rows[row * key->set->columns_count + col];
		if(strcmp(c->field_name, field) == 0) return c;
	}
	assert(!"column");
	return NULL;
}

static void
kept(const asn_TYPE_descriptor_t *td, size_t row, const char *field,
     const char *text, int has_desc) {
	const asn_ioc_cell_t *c = cell_of(td, row, field);
	if(c->cell_kind != aioc__xer_value || !c->value_sptr
	   || strcmp((const char *)c->value_sptr, text) != 0
	   || (c->type_descriptor != NULL) != has_desc) {
		fprintf(stderr, "%s row %zu: kind %d text %s\n", field, row,
			(int)c->cell_kind,
			c->value_sptr ? (const char *)c->value_sptr : "(none)");
		abort();
	}
}

static void
chk(const char *name, const asn_TYPE_descriptor_t *td, const char *xer,
    int expect_ok) {
	void *st = NULL;
	char err[256];
	size_t el = sizeof(err);
	asn_dec_rval_t rv = asn_decode(NULL, ATS_CANONICAL_XER, td, &st, xer,
				       strlen(xer));
	int rc;
	assert(rv.code == RC_OK);
	rc = asn_check_constraints(td, st, err, &el);
	if(expect_ok != (rc == 0)) {
		fprintf(stderr, "%s: expected %s, got rc=%d: %s\n", name,
			expect_ok ? "ok" : "fail", rc, err);
		abort();
	}
	ASN_STRUCT_FREE(*td, st);
}

int
main(void) {
	/* no component is typed by the field: the value is in the cell */
	kept(&asn_DEF_Plain, 0, "&s", "<d><a>1</a></d>", 0);
	kept(&asn_DEF_Plain, 0, "&t", "<d><a>2</a><b><true/></b></d>", 0);
	kept(&asn_DEF_Plain, 0, "&c", "<d><x>3</x></d>", 0);
	kept(&asn_DEF_Plain, 0, "&l",
	     "<d><INTEGER>1</INTEGER><INTEGER>2</INTEGER></d>", 0);
	kept(&asn_DEF_Plain, 0, "&m",
	     "<d><INTEGER>4</INTEGER><INTEGER>5</INTEGER></d>", 0);
	kept(&asn_DEF_Plain, 0, "&n", "<d><in><z>6</z></in></d>", 0);
	kept(&asn_DEF_Plain, 0, "&o", "<d><a>7</a></d>", 0);
	kept(&asn_DEF_Plain, 0, "&nm", "<d><a>8</a></d>", 1);
	kept(&asn_DEF_Plain, 1, "&c", "<d><y><false/></y></d>", 0);
	kept(&asn_DEF_Plain, 1, "&l", "<d></d>", 0);
	assert(cell_of(&asn_DEF_Plain, 1, "&o")->cell_kind == aioc__undefined);
	/* with a component typed by the field it has the descriptor */
	kept(&asn_DEF_Rel, 0, "&s", "<d><a>1</a></d>", 1);
	kept(&asn_DEF_Rel, 0, "&t", "<d><a>2</a><b><true/></b></d>", 0);
	kept(&asn_DEF_Rel, 0, "&o", "<d><a>7</a></d>", 1);

	/* Rel: SEQUENCE, CHOICE, OPTIONAL SEQUENCE, named SEQUENCE */
	chk("rel-1", &asn_DEF_Rel,
	    "<Rel><id>1</id><s><a>1</a></s><c><x>3</x></c><o><a>7</a></o>"
	    "<nm><a>8</a></nm></Rel>", 1);
	chk("rel-1-no-o", &asn_DEF_Rel,
	    "<Rel><id>1</id><s><a>1</a></s><c><x>3</x></c><nm><a>8</a></nm></Rel>", 1);
	chk("rel-1-wrong-s", &asn_DEF_Rel,
	    "<Rel><id>1</id><s><a>2</a></s><c><x>3</x></c><o><a>7</a></o>"
	    "<nm><a>8</a></nm></Rel>", 0);
	chk("rel-1-wrong-c", &asn_DEF_Rel,
	    "<Rel><id>1</id><s><a>1</a></s><c><y><true/></y></c><o><a>7</a></o>"
	    "<nm><a>8</a></nm></Rel>", 0);
	chk("rel-1-wrong-o", &asn_DEF_Rel,
	    "<Rel><id>1</id><s><a>1</a></s><c><x>3</x></c><o><a>8</a></o>"
	    "<nm><a>8</a></nm></Rel>", 0);
	chk("rel-1-wrong-nm", &asn_DEF_Rel,
	    "<Rel><id>1</id><s><a>1</a></s><c><x>3</x></c><o><a>7</a></o>"
	    "<nm><a>9</a></nm></Rel>", 0);
	chk("rel-2", &asn_DEF_Rel,
	    "<Rel><id>2</id><s><a>11</a></s><c><y><false/></y></c>"
	    "<nm><a>18</a></nm></Rel>", 1);
	chk("rel-2-wrong-s", &asn_DEF_Rel,
	    "<Rel><id>2</id><s><a>1</a></s><c><y><false/></y></c>"
	    "<nm><a>18</a></nm></Rel>", 0);
	/* the object has no value of the field: none is permitted
	 * (X.682 10.6 NOTE) */
	chk("rel-2-no-value", &asn_DEF_Rel,
	    "<Rel><id>2</id><s><a>11</a></s><c><y><false/></y></c>"
	    "<o><a>99</a></o><nm><a>18</a></nm></Rel>", 0);

	/* Rel2: SET, SEQUENCE OF, SET OF, nested SEQUENCE */
	chk("rel2-1", &asn_DEF_Rel2,
	    "<Rel2><id>1</id><t><a>2</a><b><true/></b></t>"
	    "<l><INTEGER>1</INTEGER><INTEGER>2</INTEGER></l>"
	    "<m><INTEGER>5</INTEGER><INTEGER>4</INTEGER></m>"
	    "<n><in><z>6</z></in></n></Rel2>", 1);
	chk("rel2-1-wrong-t", &asn_DEF_Rel2,
	    "<Rel2><id>1</id><t><a>2</a></t>"
	    "<l><INTEGER>1</INTEGER><INTEGER>2</INTEGER></l>"
	    "<m><INTEGER>5</INTEGER><INTEGER>4</INTEGER></m>"
	    "<n><in><z>6</z></in></n></Rel2>", 0);
	chk("rel2-1-wrong-l", &asn_DEF_Rel2,
	    "<Rel2><id>1</id><t><a>2</a><b><true/></b></t>"
	    "<l><INTEGER>2</INTEGER><INTEGER>1</INTEGER></l>"
	    "<m><INTEGER>5</INTEGER><INTEGER>4</INTEGER></m>"
	    "<n><in><z>6</z></in></n></Rel2>", 0);
	chk("rel2-1-wrong-m", &asn_DEF_Rel2,
	    "<Rel2><id>1</id><t><a>2</a><b><true/></b></t>"
	    "<l><INTEGER>1</INTEGER><INTEGER>2</INTEGER></l>"
	    "<m><INTEGER>5</INTEGER></m>"
	    "<n><in><z>6</z></in></n></Rel2>", 0);
	chk("rel2-1-wrong-n", &asn_DEF_Rel2,
	    "<Rel2><id>1</id><t><a>2</a><b><true/></b></t>"
	    "<l><INTEGER>1</INTEGER><INTEGER>2</INTEGER></l>"
	    "<m><INTEGER>5</INTEGER><INTEGER>4</INTEGER></m>"
	    "<n><in><z>7</z></in></n></Rel2>", 0);
	chk("rel2-2", &asn_DEF_Rel2,
	    "<Rel2><id>2</id><t><a>12</a></t><l></l>"
	    "<m><INTEGER>14</INTEGER></m><n><in><z>16</z></in></n></Rel2>", 1);
	chk("rel2-2-wrong-l", &asn_DEF_Rel2,
	    "<Rel2><id>2</id><t><a>12</a></t><l><INTEGER>1</INTEGER></l>"
	    "<m><INTEGER>14</INTEGER></m><n><in><z>16</z></in></n></Rel2>", 0);
	return 0;
}
