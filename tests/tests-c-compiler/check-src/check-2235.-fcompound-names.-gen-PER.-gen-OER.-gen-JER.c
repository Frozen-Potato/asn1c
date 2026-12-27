/*
 * KNOWN-ISSUES row 668: instances of one template in three modules, whose
 * actual parameters have the same generated names. Each instance is encoded
 * in DER, UPER, APER, OER, XER and JER as the type of the same shape written
 * without parameters (module ModuleSharedActualCRef), and reads its own
 * octets back.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <asn_application.h>
#include <QcA.h>
#include <QcB.h>
#include <QcC.h>
#include <QcRefA.h>
#include <QcRefB.h>
#include <QcRefC.h>

static const enum asn_transfer_syntax rules[] = {
	ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER,
	ATS_CANONICAL_OER, ATS_CANONICAL_XER, ATS_JER_MINIFIED
};

/* The components w<name> and v<name> in XER */
static const struct {
	const char *seq, *set, *cho, *enu, *lst, *par;
} values[3][2] = {
	{ { "<x>2</x>", "<x>1</x>", "<x>3</x>", "<b/>", "<INTEGER>1</INTEGER>",
		"<z>2</z>" },
	  { "<x>0</x>", "<x>3</x>", "<y><true/></y>", "<a/>", "", "<z>0</z>" } },
	{ { "<x>200</x>", "<x>100</x>", "<x>250</x>", "<e/>",
		"<INTEGER>255</INTEGER>", "<z>128</z>" },
	  { "<x>2</x>", "<x>0</x>", "<y><false/></y>", "<c/>",
		"<INTEGER>4</INTEGER><INTEGER>77</INTEGER>", "<z>1</z>" } },
	{ { "<x><true/></x>", "<x><false/></x>", "<x><true/></x>", "<r/>",
		"<true/><false/>", "<z><true/></z>" },
	  { "<x><false/></x>", "<x><true/></x>", "<y>9</y>", "<p/>", "",
		"<z><false/></z>" } }
};

/* UPER of the first value of each module */
static const char *const pinned[3] = {
	"9701697016",
	"c8647d401ff80c8647d401ff80",
	"980acc0540"
};

static void
value_xml(char *buf, size_t size, const char *root, int m, int n) {
	int len = snprintf(buf, size,
		"<%s><wseq>%s</wseq><wset>%s</wset><wcho>%s</wcho><wenu>%s</wenu>"
		"<wlst>%s</wlst><wpar>%s</wpar><vseq>%s</vseq><vset>%s</vset>"
		"<vcho>%s</vcho><venu>%s</venu><vlst>%s</vlst><vpar>%s</vpar></%s>",
		root,
		values[m][n].seq, values[m][n].set, values[m][n].cho,
		values[m][n].enu, values[m][n].lst, values[m][n].par,
		values[m][n].seq, values[m][n].set, values[m][n].cho,
		values[m][n].enu, values[m][n].lst, values[m][n].par,
		root);
	assert(len > 0 && (size_t)len < size);
}

static void *
decode(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax rule,
	   const void *buf, size_t size) {
	void *st = 0;
	asn_dec_rval_t rv = asn_decode(0, rule, td, &st, buf, size);
	if(rv.code != RC_OK) {
		printf("%s: rule %d: not decoded (%d at %zu)\n", td->name,
			(int)rule, (int)rv.code, rv.consumed);
		assert(rv.code == RC_OK);
	}
	return st;
}

static asn_encode_to_new_buffer_result_t
encode(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax rule,
	   const void *st) {
	asn_encode_to_new_buffer_result_t r =
		asn_encode_to_new_buffer(0, rule, td, st);
	if(!r.buffer) {
		printf("%s: rule %d: not encoded\n", td->name, (int)rule);
		assert(r.buffer);
	}
	return r;
}

/* XER names the whole value after its type: leave the outer element out */
static void
inner(enum asn_transfer_syntax rule, const char **buf, size_t *size) {
	if(rule == ATS_CANONICAL_XER) {
		const char *b = memchr(*buf, '>', *size);
		const char *e = *buf + *size;
		assert(b);
		b++;
		while(e > b && e[-1] != '<') e--;
		assert(e > b);
		*size = (size_t)(e - 1 - b);
		*buf = b;
	}
}

static void
check(const asn_TYPE_descriptor_t *td, const asn_TYPE_descriptor_t *ref,
	  int m, int n) {
	char xml[1024], rxml[1024], err[256];
	size_t errlen = sizeof(err);
	void *st, *rst;
	unsigned i;

	value_xml(xml, sizeof(xml), td->xml_tag, m, n);
	value_xml(rxml, sizeof(rxml), ref->xml_tag, m, n);
	st = decode(td, ATS_CANONICAL_XER, xml, strlen(xml));
	rst = decode(ref, ATS_CANONICAL_XER, rxml, strlen(rxml));
	if(asn_check_constraints(td, st, err, &errlen)) {
		printf("%s value %d: %s\n", td->name, n, err);
		assert(!"constraints");
	}

	for(i = 0; i < sizeof(rules) / sizeof(rules[0]); i++) {
		asn_encode_to_new_buffer_result_t got = encode(td, rules[i], st);
		asn_encode_to_new_buffer_result_t want = encode(ref, rules[i], rst);
		const char *g = got.buffer, *w = want.buffer;
		size_t gs = (size_t)got.result.encoded;
		size_t ws = (size_t)want.result.encoded;
		void *back;
		asn_encode_to_new_buffer_result_t again;

		inner(rules[i], &g, &gs);
		inner(rules[i], &w, &ws);
		if(gs != ws || memcmp(g, w, gs)) {
			printf("%s value %d: rule %d differs from %s\n", td->name, n,
				(int)rules[i], ref->name);
			assert(!"same encoding");
		}
		if(n == 0 && rules[i] == ATS_UNALIGNED_BASIC_PER) {
			char hex[256];
			size_t k;
			assert(2 * gs < sizeof(hex));
			for(k = 0; k < gs; k++)
				snprintf(hex + 2 * k, 3, "%02x", (unsigned char)g[k]);
			printf("%s: %s\n", td->name, hex);
			assert(!strcmp(hex, pinned[m]));
		}
		back = decode(td, rules[i], got.buffer, (size_t)got.result.encoded);
		again = encode(td, rules[i], back);
		assert(again.result.encoded == got.result.encoded);
		assert(!memcmp(again.buffer, got.buffer, (size_t)got.result.encoded));
		ASN_STRUCT_FREE(*td, back);
		free(again.buffer);
		free(got.buffer);
		free(want.buffer);
	}
	ASN_STRUCT_FREE(*td, st);
	ASN_STRUCT_FREE(*ref, rst);
}

int
main() {
	int n;
	for(n = 0; n < 2; n++) {
		check(&asn_DEF_QcA, &asn_DEF_QcRefA, 0, n);
		check(&asn_DEF_QcB, &asn_DEF_QcRefB, 1, n);
		check(&asn_DEF_QcC, &asn_DEF_QcRefC, 2, n);
	}
	return 0;
}
