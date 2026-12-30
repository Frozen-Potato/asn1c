/*
 * CANONICAL-XER of values of unknown types, which are kept as they were
 * received (X.693 9.1.2, 9.1.3, 9.1.4; X.680 12.15). BASIC-XER writes them
 * back as they are.
 */
#undef	NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <Item.h>
#include <Items.h>
#include <Pick.h>
#include <Loose.h>

static char out[4096];
static size_t out_len;

static int
keep(const void *buf, size_t size, void *key) {
	(void)key;
	assert(out_len + size < sizeof(out));
	memcpy(out + out_len, buf, size);
	out_len += size;
	out[out_len] = '\0';
	return 0;
}

static void
encode(const asn_TYPE_descriptor_t *td, const void *st,
       enum xer_encoder_flags_e flags) {
	asn_enc_rval_t er;

	out_len = 0;
	out[0] = '\0';
	er = xer_encode(td, (void *)st, flags, keep, 0);
	assert(er.encoded == (ssize_t)out_len);
}

/* The element given as received, and in CANONICAL-XER */
static const char *const cases[][2] = {
	/* empty elements, white-space in tags, comments */
	{"<u> <v></v> </u>", "<u><v/></u>"},
	{"<u />", "<u/>"},
	{"<u></u>", "<u/>"},
	{"<u >1</u >", "<u>1</u>"},
	{"<u\n><v\t/></u\r>", "<u><v/></u>"},
	{"<u><!-- c --></u>", "<u/>"},
	{"<u><!-- <a> --><a>1</a><!----></u>", "<u><a>1</a></u>"},
	{"<u>1<!-- c -->2</u>", "<u>12</u>"},
	/* white-space between elements */
	{"<u> <a> 1 </a>\r\n\t<b> <c/> </b> </u>",
	 "<u><a> 1 </a><b><c/></b></u>"},
	{"<u>&#32;<a/>&#x0a;</u>", "<u><a/></u>"},
	/* text: it may be a string */
	{"<u> </u>", "<u> </u>"},
	{"<u> <!-- c --> </u>", "<u>  </u>"},
	{"<u> text </u>", "<u> text </u>"},
	{"<u>a <b/> </u>", "<u>a <b/> </u>"},
	/* X.680 12.15.5: a string of control characters and spaces */
	{"<s> <bel/> </s>", "<s> <bel/> </s>"},
	{"<s> <bel />\t<is4></is4> </s>", "<s> <bel/>\t<is4/> </s>"},
	{"<s> <nul><!--c--></nul> </s>", "<s> <nul/> </s>"},
	/* components named as control characters */
	{"<s> <so/> <si/> <em/> </s>", "<s> <so/> <si/> <em/> </s>"},
	{"<s> <can/> <x/> </s>", "<s> <can/> <x/> </s>"},
	{"<s> <so>1</so> <sub> <em>2</em> </sub> </s>",
	 "<s><so>1</so><sub><em>2</em></sub></s>"},
	/* X.693 9.1.3: no numeric escapes */
	{"<s>&#65;&#x42;&#x00e9;&#8364;&#x10000;</s>",
	 "<s>AB\xc3\xa9\xe2\x82\xac\xf0\x90\x80\x80</s>"},
	{"<s>&#38;&#60;&#62;>&amp;&lt;&gt;</s>",
	 "<s>&amp;&lt;&gt;&gt;&amp;&lt;&gt;</s>"},
	{"<s>&#9;&#10;&#13;&#32;&#127;&quot;&apos;</s>", "<s>\t\n\r \x7f\"'</s>"},
	/* not understood: written as received */
	{"<u a='1'> <v></v> </u>", "<u a='1'> <v></v> </u>"},
	{"<u> <v></w> </u>", "<u> <v></w> </u>"},
	{"<u> <?pi?> </u>", "<u> <?pi?> </u>"},
	{"<u> <![CDATA[x]]> </u>", "<u> <![CDATA[x]]> </u>"},
	{"<u> <v></v>&#0;</u>", "<u> <v></v>&#0;</u>"},
	{"<u> <v></v>&#1;</u>", "<u> <v></v>&#1;</u>"},
	{"<u> <v></v>&#xD800;</u>", "<u> <v></v>&#xD800;</u>"},
	{"<u> <v></v>&#1114112;</u>", "<u> <v></v>&#1114112;</u>"},
	{"<u> <v></v>&#4294967361;</u>", "<u> <v></v>&#4294967361;</u>"},
	{"<u> <v></v>&#;</u>", "<u> <v></v>&#;</u>"},
	{"<u> <v></v>&x;</u>", "<u> <v></v>&x;</u>"},
	{"<u> <v></v>\x07</u>", "<u> <v></v>\x07</u>"},
};

static void
check(const asn_TYPE_descriptor_t *td, const char *before, const char *after) {
	size_t n;

	for(n = 0; n < sizeof(cases) / sizeof(cases[0]); n++) {
		char in[512], canonical[512], again[512];
		void *st = 0;
		asn_dec_rval_t rv;

		snprintf(in, sizeof(in), "%s%s%s", before, cases[n][0], after);
		snprintf(canonical, sizeof(canonical), "%s%s%s",
		         before, cases[n][1], after);
		rv = xer_decode(0, td, &st, in, strlen(in));
		/* a decoder may refuse some of the input */
		if(rv.code != RC_OK) {
			assert(strcmp(cases[n][0], cases[n][1]) == 0);
			ASN_STRUCT_FREE(*td, st);
			continue;
		}
		encode(td, st, XER_F_CANONICAL);
		if(strcmp(out, canonical)) {
			printf("%s: %s\n  got %s\n", td->name, in, out);
			assert(!"CANONICAL-XER");
		}
		encode(td, st, XER_F_BASIC);
		assert(strstr(out, cases[n][0]));
		ASN_STRUCT_FREE(*td, st);

		/* canonical of canonical is the same */
		st = 0;
		rv = xer_decode(0, td, &st, canonical, strlen(canonical));
		assert(rv.code == RC_OK);
		encode(td, st, XER_F_CANONICAL);
		snprintf(again, sizeof(again), "%s", out);
		assert(strcmp(again, canonical) == 0);
		ASN_STRUCT_FREE(*td, st);
	}
}

/* A value set by the application may be no XML: it is written as it is */
static void
check_set_by_hand(void) {
	static const char *const values[] = {
		"no XML at all", "<u>", "</u>", "<u></u></u>", "<a/><b/>",
		"<", "<u> <!-- ", "3 < 4", "<<<<<<<<", "<u>&</u>", "<u><a </u>"};
	size_t n;

	for(n = 0; n < sizeof(values) / sizeof(values[0]); n++) {
		Item_t st;
		char expect[128];

		memset(&st, 0, sizeof(st));
		st.id = 9;
		st.v.present = Item__v_PR_unknown;
		st.v.choice.unknown.codec = OPEN_TYPE_RAW_XER;
		st.v.choice.unknown.raw.buf = (uint8_t *)values[n];
		st.v.choice.unknown.raw.size = strlen(values[n]);
		encode(&asn_DEF_Item, &st, XER_F_CANONICAL);
		snprintf(expect, sizeof(expect), "<Item><id>9</id><v>%s</v></Item>",
		         values[n]);
		assert(strcmp(out, expect) == 0);
	}
}

/* Without a table the content of the component may be several elements */
static const char *const contents[][2] = {
	{"<a> </a> <b></b>\n<!-- c --> <c />", "<a> </a><b/><c/>"},
	{"<bel/> <bel />", "<bel/> <bel/>"},
	{"<so>1</so> <em>&#65;</em>", "<so>1</so><em>A</em>"},
	{"<so/> <x></x>", "<so/> <x/>"},
	{"<true />", "<true/>"},
};

static void
check_content(void) {
	size_t n;

	for(n = 0; n < sizeof(contents) / sizeof(contents[0]); n++) {
		char in[128], expect[128];
		Loose_t *st = 0;
		asn_dec_rval_t rv;

		snprintf(in, sizeof(in), "<Loose><v>%s</v></Loose>", contents[n][0]);
		snprintf(expect, sizeof(expect), "<Loose><v>%s</v></Loose>",
		         contents[n][1]);
		rv = xer_decode(0, &asn_DEF_Loose, (void **)&st, in, strlen(in));
		assert(rv.code == RC_OK);
		encode(&asn_DEF_Loose, st, XER_F_CANONICAL);
		assert(strcmp(out, expect) == 0);
		ASN_STRUCT_FREE(asn_DEF_Loose, st);
	}
}

/* CANONICAL-XER sorts the elements of a SET OF as they are written */
static void
check_order(void) {
	static const char in[] =
		"<Items><Item><id>9</id><v><u>\n<z/></u></v></Item>"
		"<Item><id>9</id><v><u><a></a></u></v></Item></Items>";
	Items_t *st = 0;
	asn_dec_rval_t rv;

	rv = xer_decode(0, &asn_DEF_Items, (void **)&st, in, strlen(in));
	assert(rv.code == RC_OK);
	encode(&asn_DEF_Items, st, XER_F_CANONICAL);
	assert(strcmp(out, "<Items><Item><id>9</id><v><u><a/></u></v></Item>"
	                   "<Item><id>9</id><v><u><z/></u></v></Item></Items>")
	       == 0);
	ASN_STRUCT_FREE(asn_DEF_Items, st);
}

int
main(void) {
	check(&asn_DEF_Item, "<Item><id>9</id><v>", "</v></Item>");
	check(&asn_DEF_Pick, "<Pick><c>", "</c></Pick>");
	check(&asn_DEF_Loose, "<Loose><v>", "</v></Loose>");
	check_set_by_hand();
	check_content();
	check_order();
	return 0;
}
