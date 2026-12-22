/*
 * One object set used by two types and by a list element: each use is decoded
 * with the descriptor of an open type member (KNOWN-ISSUES row 595).
 * See 1661-object-set-own-descriptor-twice-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Second.h>

static const enum asn_transfer_syntax syntaxes[4] = {
	ATS_DER, ATS_CANONICAL_OER, ATS_UNALIGNED_CANONICAL_PER,
	ATS_ALIGNED_CANONICAL_PER };

static const struct row {
	const char *value;	/* the XER of the open type */
} rows[] = {
	{ "<id>1</id><v><REAL>1.5E0</REAL></v>" },
	{ "<id>2</id><v><INTEGER>4294967295</INTEGER></v>" },
	{ "<id>3</id><v><INTEGER>18446744073709551615</INTEGER></v>" },
	{ "<id>4</id><v><REAL>1.5E0</REAL></v>" },
	{ "<id>5</id><v><INTEGER>4294967295</INTEGER></v>" },
	{ "<id>6</id><v><Flags>1</Flags></v>" },
};

static void
flags_padded(size_t row, const BIT_STRING_t *bs) {
	if(row == 5) assert(bs->size * 8 - bs->bits_unused == 3);
}

static size_t
encode(enum asn_transfer_syntax ts, asn_TYPE_descriptor_t *td,
	   const void *s, unsigned char *buf, size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, ts, td, s, buf, size);
	assert(er.encoded > 0 && (size_t)er.encoded <= size);
	return er.encoded;
}

static void *
decode(enum asn_transfer_syntax ts, asn_TYPE_descriptor_t *td,
	   const void *buf, size_t size) {
	void *s = 0;
	asn_dec_rval_t rv = asn_decode(0, ts, td, &s, buf, size);
	assert(rv.code == RC_OK);
	assert(rv.consumed == size);
	return s;
}

static void
untouched(const void *ctx, size_t size) {
	const unsigned char *p = ctx;
	size_t i;
	for(i = 0; i < size; i++) assert(p[i] == 0);
}

static void
check_xer(asn_TYPE_descriptor_t *td, const void *s, const char *want) {
	unsigned char buf[1024];
	size_t n = encode(ATS_CANONICAL_XER, td, s, buf, sizeof(buf));
	if(n != strlen(want) || memcmp(buf, want, n)) {
		printf("XER %.*s, want %s\n", (int)n, buf, want);
		fflush(stdout);
		assert(!"the value came back changed");
	}
}

int
main(void) {
	size_t i, k;

	for(i = 0; i < sizeof(rows) / sizeof(rows[0]); i++) {
		printf("row %zu: %s\n", i, rows[i].value);
		/* an OPTIONAL open type, and one in a list element */
		{
			const char *v = strstr(rows[i].value, "<v>") + 3;
			int vlen = (int)(strlen(v) - strlen("</v>"));
			char list[600];
			unsigned char enc[128];
			Second_t *s, *d;

			snprintf(list, sizeof(list),
				"<Second>%s<l><SEQUENCE><k>%zu</k><w>%.*s</w>"
				"</SEQUENCE></l></Second>",
				rows[i].value, i + 1, vlen, v);
			s = decode(ATS_CANONICAL_XER, &asn_DEF_Second,
				list, strlen(list));
			check_xer(&asn_DEF_Second, s, list);
			for(k = 0; k < 4; k++) {
				size_t n = encode(syntaxes[k], &asn_DEF_Second, s,
					enc, sizeof(enc));
				d = decode(syntaxes[k], &asn_DEF_Second, enc, n);
				assert(d->v);
				untouched(&d->v->_asn_ctx, sizeof(d->v->_asn_ctx));
				flags_padded(i, (const BIT_STRING_t *)&d->v->choice.Flags);
				assert(d->l.list.count == 1);
				flags_padded(i, (const BIT_STRING_t *)
					&d->l.list.array[0]->w.choice.Flags);
				untouched(&d->l.list.array[0]->w._asn_ctx,
					sizeof(d->l.list.array[0]->w._asn_ctx));
				check_xer(&asn_DEF_Second, d, list);
				ASN_STRUCT_FREE(asn_DEF_Second, d);
			}
			ASN_STRUCT_FREE(asn_DEF_Second, s);
		}
	}

	return 0;
}
