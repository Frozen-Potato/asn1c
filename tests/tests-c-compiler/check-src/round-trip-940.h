/* Decode canonical XER, round-trip through each codec and compare. */
static void
to_xer(asn_TYPE_descriptor_t *td, const void *st, char *out, size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(NULL, ATS_CANONICAL_XER, td,
		st, out, size - 1);
	assert(er.encoded > 0 && (size_t)er.encoded < size);
	out[er.encoded] = '\0';
}

static void
round_trip(asn_TYPE_descriptor_t *td, const void *st, const char *xer) {
	static const struct {
		const char *name;
		enum asn_transfer_syntax enc, dec;
	} codecs[] = {
		{ "DER", ATS_DER, ATS_BER },
		{ "UPER", ATS_UNALIGNED_CANONICAL_PER, ATS_UNALIGNED_CANONICAL_PER },
		{ "APER", ATS_ALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER },
		{ "OER", ATS_CANONICAL_OER, ATS_CANONICAL_OER },
		{ "XER", ATS_CANONICAL_XER, ATS_CANONICAL_XER },
		{ "JER", ATS_JER, ATS_JER },
	};
	size_t i;

	for(i = 0; i < sizeof(codecs) / sizeof(codecs[0]); i++) {
		char buf[4096], text[4096];
		void *back = NULL;
		asn_dec_rval_t rv;
		asn_enc_rval_t er = asn_encode_to_buffer(NULL, codecs[i].enc,
			td, st, buf, sizeof(buf));
		fprintf(stderr, "%s %s: %d bytes\n", td->name, codecs[i].name,
			(int)er.encoded);
		assert(er.encoded > 0 && (size_t)er.encoded < sizeof(buf));
		rv = asn_decode(NULL, codecs[i].dec, td, &back, buf,
			(size_t)er.encoded);
		assert(rv.code == RC_OK);
		assert(asn_check_constraints(td, back, NULL, NULL) == 0);
		to_xer(td, back, text, sizeof(text));
		assert(strcmp(text, xer) == 0);
		ASN_STRUCT_FREE(*td, back);
	}
}

static void
check(asn_TYPE_descriptor_t *td, const char *xer) {
	char text[4096];
	void *st = NULL;
	asn_dec_rval_t rv = asn_decode(NULL, ATS_CANONICAL_XER, td, &st, xer,
		strlen(xer));
	assert(rv.code == RC_OK);
	to_xer(td, st, text, sizeof(text));
	fprintf(stderr, "%s\n", text);
	assert(strcmp(text, xer) == 0);
	round_trip(td, st, xer);
	ASN_STRUCT_FREE(*td, st);
}
