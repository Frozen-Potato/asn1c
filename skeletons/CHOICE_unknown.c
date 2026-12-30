/*
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <CHOICE_unknown.h>
#include <ber_tlv_tag.h>
#include <xer_decoder.h>

/*
 * An alternative of an extensible CHOICE that is not known (see
 * CHOICE_unknown.h). The BER, OER, PER and JER octets are kept and written
 * by the OPEN_TYPE_raw functions (the first two members of CHOICE_unknown_t
 * are there too, the others are CHOICE_unknown's own); XER keeps the
 * element text.
 */

static asn_outmost_tag_f CHOICE_unknown_outmost_tag;

asn_TYPE_operation_t asn_OP_CHOICE_unknown = {
	CHOICE_unknown_free,
	CHOICE_unknown_print,
	CHOICE_unknown_compare,
	CHOICE_unknown_decode_ber,
	CHOICE_unknown_encode_der,
	CHOICE_unknown_decode_xer,
	CHOICE_unknown_encode_xer,
#if !defined(ASN_DISABLE_OER_SUPPORT)
	CHOICE_unknown_decode_oer,
	CHOICE_unknown_encode_oer,
#else
	0,
	0,
#endif  /* !defined(ASN_DISABLE_OER_SUPPORT) */
#if !defined(ASN_DISABLE_PER_SUPPORT)
	CHOICE_unknown_decode_uper,
	CHOICE_unknown_encode_uper,
	CHOICE_unknown_decode_aper,
	CHOICE_unknown_encode_aper,
#else
	0, 0, 0, 0,
#endif  /* !defined(ASN_DISABLE_PER_SUPPORT) */
	0,	/* No random fill: there is no type to fill */
	CHOICE_unknown_outmost_tag,
#if !defined(ASN_DISABLE_JER_SUPPORT)
	CHOICE_unknown_decode_jer,
	CHOICE_unknown_encode_jer
#else
	0,
	0
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
};

asn_TYPE_descriptor_t asn_DEF_CHOICE_unknown = {
	"CHOICE_unknown",
	"CHOICE_unknown",
	&asn_OP_CHOICE_unknown,
	0, 0, 0, 0,	/* No tags: the value is not a type of its own */
	{ 0, 0, CHOICE_unknown_constraint, 0, 0, 0 },
	0, 0,	/* No members */
	0	/* No specifics */
};

/* The tag of the TLV of a BER alternative, for DER's ordering in a SET OF */
static ber_tlv_tag_t
CHOICE_unknown_outmost_tag(const asn_TYPE_descriptor_t *td, const void *sptr,
                           int tag_mode, ber_tlv_tag_t tag) {
	const CHOICE_unknown_t *st = (const CHOICE_unknown_t *)sptr;
	ber_tlv_tag_t t;

	(void)td;
	(void)tag_mode;
	(void)tag;
	if(!st || st->codec != CHOICE_UNKNOWN_BER || !st->raw.buf
	   || ber_fetch_tag(st->raw.buf, st->raw.size, &t) <= 0)
		return (ber_tlv_tag_t)-1;
	return t;
}

/* The first part of the value, as OPEN_TYPE_raw_t (the codec and the octets) */
static void
as_raw(const CHOICE_unknown_t *st, OPEN_TYPE_raw_t *raw) {
	raw->codec = st->codec;
	raw->raw = st->raw;	/* shallow: the octets stay owned by st */
}

/*
 * Take over what a decoder of OPEN_TYPE_raw kept in *raw, into *sptr
 * (allocated if NULL). The octets of *raw are freed on failure.
 */
static int
take_raw(void **sptr, OPEN_TYPE_raw_t *raw, asn_int_t index) {
	CHOICE_unknown_t *st = (CHOICE_unknown_t *)*sptr;

	if(!st) {
		st = (CHOICE_unknown_t *)CALLOC(1, sizeof(*st));
		if(!st) {
			OPEN_TYPE_raw_free(&asn_DEF_OPEN_TYPE_raw, raw,
			                   ASFM_FREE_UNDERLYING);
			return -1;
		}
		*sptr = st;
	}
	FREEMEM(st->raw.buf);
	st->raw = raw->raw;
	st->codec = raw->codec;
	st->index = index;
	return 0;
}

void
CHOICE_unknown_free(const asn_TYPE_descriptor_t *td, void *sptr,
                    enum asn_struct_free_method method) {
	CHOICE_unknown_t *st = (CHOICE_unknown_t *)sptr;

	(void)td;
	if(!st) return;
	FREEMEM(st->raw.buf);
	st->raw.buf = 0;
	st->raw.size = 0;
	st->codec = CHOICE_UNKNOWN_NONE;
	st->index = 0;

	switch(method) {
	case ASFM_FREE_EVERYTHING:
		FREEMEM(st);
		break;
	case ASFM_FREE_UNDERLYING:
		break;
	case ASFM_FREE_UNDERLYING_AND_RESET:
		memset(st, 0, sizeof(*st));
		break;
	}
}

static const char *
codec_name(asn_int_t codec) {
	switch(codec) {
	case CHOICE_UNKNOWN_BER:  return "BER";
	case CHOICE_UNKNOWN_OER:  return "OER";
	case CHOICE_UNKNOWN_UPER: return "UPER";
	case CHOICE_UNKNOWN_APER: return "APER";
	case CHOICE_UNKNOWN_JER:  return "JER";
	case CHOICE_UNKNOWN_XER:  return "XER";
	default:                  return "?";
	}
}

int
CHOICE_unknown_print(const asn_TYPE_descriptor_t *td, const void *sptr,
                     int ilevel, asn_app_consume_bytes_f *cb, void *app_key) {
	const char * const h2c = "0123456789ABCDEF";
	const CHOICE_unknown_t *st = (const CHOICE_unknown_t *)sptr;
	const char *name;
	char scratch[3];
	size_t i;

	(void)td;
	(void)ilevel;
	if(!st) return (cb("<absent>", 8, app_key) < 0) ? -1 : 0;

	name = codec_name(st->codec);
	if(cb("<unknown ", 9, app_key) < 0
	   || cb(name, strlen(name), app_key) < 0
	   || cb(":", 1, app_key) < 0)
		return -1;
	if((st->codec == CHOICE_UNKNOWN_UPER || st->codec == CHOICE_UNKNOWN_APER)
	   && st->index >= 0 && st->index < 10) {
		char d = (char)('0' + (int)st->index);
		if(cb("[", 1, app_key) < 0 || cb(&d, 1, app_key) < 0
		   || cb("]:", 2, app_key) < 0)
			return -1;
	}
	for(i = 0; i < st->raw.size; i++) {
		scratch[0] = h2c[(st->raw.buf[i] >> 4) & 0x0F];
		scratch[1] = h2c[st->raw.buf[i] & 0x0F];
		scratch[2] = ' ';
		if(cb(scratch, (i + 1 < st->raw.size) ? 3 : 2, app_key) < 0)
			return -1;
	}
	return (cb(">", 1, app_key) < 0) ? -1 : 0;
}

int
CHOICE_unknown_compare(const asn_TYPE_descriptor_t *td, const void *aptr,
                       const void *bptr) {
	const CHOICE_unknown_t *a = (const CHOICE_unknown_t *)aptr;
	const CHOICE_unknown_t *b = (const CHOICE_unknown_t *)bptr;
	size_t common;
	int ret;

	(void)td;
	if(a == b) return 0;
	if(!a) return -1;
	if(!b) return 1;
	if(a->codec != b->codec) return (a->codec < b->codec) ? -1 : 1;
	if(a->index != b->index) return (a->index < b->index) ? -1 : 1;
	common = a->raw.size < b->raw.size ? a->raw.size : b->raw.size;
	ret = common ? memcmp(a->raw.buf, b->raw.buf, common) : 0;
	if(ret) return ret < 0 ? -1 : 1;
	if(a->raw.size == b->raw.size) return 0;
	return (a->raw.size < b->raw.size) ? -1 : 1;
}

int
CHOICE_unknown_constraint(const asn_TYPE_descriptor_t *td, const void *sptr,
                          asn_app_constraint_failed_f *ctfailcb,
                          void *app_key) {
	const CHOICE_unknown_t *st = (const CHOICE_unknown_t *)sptr;

	if(!st) {
		ASN__CTFAIL(app_key, td, sptr, "%s: value not given (%s:%d)",
			td->name, __FILE__, __LINE__);
		return -1;
	}
	if(st->codec < CHOICE_UNKNOWN_BER || st->codec > CHOICE_UNKNOWN_XER) {
		ASN__CTFAIL(app_key, td, sptr, "%s: codec not set (%s:%d)",
			td->name, __FILE__, __LINE__);
		return -1;
	}
	if(st->index < 0 || !st->raw.buf || !st->raw.size) {
		ASN__CTFAIL(app_key, td, sptr, "%s: no octets (%s:%d)",
			td->name, __FILE__, __LINE__);
		return -1;
	}
	return 0;
}

asn_dec_rval_t
CHOICE_unknown_decode_ber(const asn_codec_ctx_t *opt_codec_ctx,
                          const asn_TYPE_descriptor_t *td, void **sptr,
                          const void *buf_ptr, size_t size, int tag_mode) {
	OPEN_TYPE_raw_t raw;
	void *rawp = &raw;
	asn_dec_rval_t rv;

	memset(&raw, 0, sizeof(raw));
	rv = OPEN_TYPE_raw_decode_ber(opt_codec_ctx, td, &rawp, buf_ptr, size,
	                              tag_mode);
	if(rv.code == RC_OK && take_raw(sptr, &raw, 0)) rv.code = RC_FAIL;
	return rv;
}

asn_enc_rval_t
CHOICE_unknown_encode_der(const asn_TYPE_descriptor_t *td, const void *sptr,
                          int tag_mode, ber_tlv_tag_t tag,
                          asn_app_consume_bytes_f *cb, void *app_key) {
	OPEN_TYPE_raw_t raw;
	asn_enc_rval_t er;

	if(!sptr) ASN__ENCODE_FAILED;
	as_raw((const CHOICE_unknown_t *)sptr, &raw);
	er = OPEN_TYPE_raw_encode_der(td, &raw, tag_mode, tag, cb, app_key);
	/* a failure names the caller's structure, not the one on this stack */
	if(er.structure_ptr == &raw) er.structure_ptr = sptr;
	return er;
}

/*
 * XER: the whole element as it was read, from its opening tag to the
 * closing one (or the one <empty/> tag). The element is looked at again
 * from its start every time more data comes: it is returned in one piece.
 */
asn_dec_rval_t
CHOICE_unknown_decode_xer(const asn_codec_ctx_t *opt_codec_ctx,
                          const asn_TYPE_descriptor_t *td, void **sptr,
                          const char *opt_mname, const void *buf_ptr,
                          size_t size) {
	asn_dec_rval_t rv = {RC_FAIL, 0};
	const char *p = (const char *)buf_ptr;
	size_t pos = 0;
	int state = 0;
	int depth = 0;
	int done = 0;
	OPEN_TYPE_raw_t raw;
	uint8_t *copy;

	(void)opt_codec_ctx;
	(void)td;
	(void)opt_mname;

	while(!done) {
		pxer_chunk_type_e ch_type;
		ssize_t ch_size;
		xer_check_tag_e tcv;

		ch_size = xer_next_token(&state, p + pos, size - pos, &ch_type);
		if(ch_size < 0) return rv;
		if(ch_type == PXER_WMORE) {
			rv.code = RC_WMORE;
			return rv;
		}
		if(ch_type != PXER_TAG) {
			/* Text and comments before the element are not part of it */
			if(depth == 0) return rv;
			pos += ch_size;
			continue;
		}
		tcv = xer_check_tag(p + pos, (int)ch_size, "");
		switch(tcv) {
		case XCT_UNKNOWN_BO:
			if(depth == 0) done = 1;
			break;
		case XCT_UNKNOWN_OP:
			depth++;
			break;
		case XCT_UNKNOWN_CL:
			if(depth <= 0) return rv;
			if(--depth == 0) done = 1;
			break;
		default:
			return rv;
		}
		pos += ch_size;
	}

	copy = (uint8_t *)MALLOC(pos + 1);
	if(!copy) return rv;
	memcpy(copy, p, pos);
	copy[pos] = '\0';
	memset(&raw, 0, sizeof(raw));
	raw.codec = CHOICE_UNKNOWN_XER;
	raw.raw.buf = copy;
	raw.raw.size = pos;
	if(take_raw(sptr, &raw, 0)) return rv;
	rv.code = RC_OK;
	rv.consumed = pos;
	return rv;
}

asn_enc_rval_t
CHOICE_unknown_encode_xer(const asn_TYPE_descriptor_t *td, const void *sptr,
                          int ilevel, enum xer_encoder_flags_e flags,
                          asn_app_consume_bytes_f *cb, void *app_key) {
	const CHOICE_unknown_t *st = (const CHOICE_unknown_t *)sptr;
	asn_enc_rval_t er = {0, 0, 0};

	(void)td;
	(void)ilevel;
	if(!st || st->codec != CHOICE_UNKNOWN_XER || !st->raw.buf
	   || !st->raw.size)
		ASN__ENCODE_FAILED;
	if(flags & XER_F_CANONICAL) {
		er.encoded = OPEN_TYPE_raw_canonical_xer(st->raw.buf, st->raw.size,
		                                         0, cb, app_key);
		if(er.encoded < 0) ASN__ENCODE_FAILED;
		ASN__ENCODED_OK(er);
	}
	if(cb(st->raw.buf, st->raw.size, app_key) < 0) ASN__ENCODE_FAILED;
	er.encoded = st->raw.size;
	ASN__ENCODED_OK(er);
}

#if !defined(ASN_DISABLE_OER_SUPPORT)

/* The CHOICE gives the tag, the length determinant and the contents. */
asn_dec_rval_t
CHOICE_unknown_decode_oer(const asn_codec_ctx_t *opt_codec_ctx,
                          const asn_TYPE_descriptor_t *td,
                          const asn_oer_constraints_t *constraints,
                          void **sptr, const void *ptr, size_t size) {
	OPEN_TYPE_raw_t raw;
	void *rawp = &raw;
	asn_dec_rval_t rv;

	memset(&raw, 0, sizeof(raw));
	rv = OPEN_TYPE_raw_decode_oer(opt_codec_ctx, td, constraints, &rawp,
	                              ptr, size);
	if(rv.code == RC_OK && take_raw(sptr, &raw, 0)) rv.code = RC_FAIL;
	return rv;
}

asn_enc_rval_t
CHOICE_unknown_encode_oer(const asn_TYPE_descriptor_t *td,
                          const asn_oer_constraints_t *constraints,
                          const void *sptr, asn_app_consume_bytes_f *cb,
                          void *app_key) {
	OPEN_TYPE_raw_t raw;
	asn_enc_rval_t er;

	if(!sptr) ASN__ENCODE_FAILED;
	as_raw((const CHOICE_unknown_t *)sptr, &raw);
	er = OPEN_TYPE_raw_encode_oer(td, constraints, &raw, cb, app_key);
	/* a failure names the caller's structure, not the one on this stack */
	if(er.structure_ptr == &raw) er.structure_ptr = sptr;
	return er;
}

#endif  /* !defined(ASN_DISABLE_OER_SUPPORT) */

#if !defined(ASN_DISABLE_PER_SUPPORT)

/* The index is set by the CHOICE, which has read it. */
asn_dec_rval_t
CHOICE_unknown_decode_uper(const asn_codec_ctx_t *opt_codec_ctx,
                           const asn_TYPE_descriptor_t *td,
                           const asn_per_constraints_t *constraints,
                           void **sptr, asn_per_data_t *pd) {
	OPEN_TYPE_raw_t raw;
	void *rawp = &raw;
	asn_dec_rval_t rv;

	memset(&raw, 0, sizeof(raw));
	rv = OPEN_TYPE_raw_decode_uper(opt_codec_ctx, td, constraints, &rawp,
	                               pd);
	if(rv.code == RC_OK && take_raw(sptr, &raw, 0)) rv.code = RC_FAIL;
	return rv;
}

asn_enc_rval_t
CHOICE_unknown_encode_uper(const asn_TYPE_descriptor_t *td,
                           const asn_per_constraints_t *constraints,
                           const void *sptr, asn_per_outp_t *po) {
	OPEN_TYPE_raw_t raw;
	asn_enc_rval_t er;

	if(!sptr) ASN__ENCODE_FAILED;
	as_raw((const CHOICE_unknown_t *)sptr, &raw);
	er = OPEN_TYPE_raw_encode_uper(td, constraints, &raw, po);
	/* a failure names the caller's structure, not the one on this stack */
	if(er.structure_ptr == &raw) er.structure_ptr = sptr;
	return er;
}

asn_dec_rval_t
CHOICE_unknown_decode_aper(const asn_codec_ctx_t *opt_codec_ctx,
                           const asn_TYPE_descriptor_t *td,
                           const asn_per_constraints_t *constraints,
                           void **sptr, asn_per_data_t *pd) {
	OPEN_TYPE_raw_t raw;
	void *rawp = &raw;
	asn_dec_rval_t rv;

	memset(&raw, 0, sizeof(raw));
	rv = OPEN_TYPE_raw_decode_aper(opt_codec_ctx, td, constraints, &rawp,
	                               pd);
	if(rv.code == RC_OK && take_raw(sptr, &raw, 0)) rv.code = RC_FAIL;
	return rv;
}

asn_enc_rval_t
CHOICE_unknown_encode_aper(const asn_TYPE_descriptor_t *td,
                           const asn_per_constraints_t *constraints,
                           const void *sptr, asn_per_outp_t *po) {
	OPEN_TYPE_raw_t raw;
	asn_enc_rval_t er;

	if(!sptr) ASN__ENCODE_FAILED;
	as_raw((const CHOICE_unknown_t *)sptr, &raw);
	er = OPEN_TYPE_raw_encode_aper(td, constraints, &raw, po);
	/* a failure names the caller's structure, not the one on this stack */
	if(er.structure_ptr == &raw) er.structure_ptr = sptr;
	return er;
}

#endif  /* !defined(ASN_DISABLE_PER_SUPPORT) */

#if !defined(ASN_DISABLE_JER_SUPPORT)

/* The CHOICE gives the whole object text {"name": value}. */
asn_dec_rval_t
CHOICE_unknown_decode_jer(const asn_codec_ctx_t *opt_codec_ctx,
                          const asn_TYPE_descriptor_t *td,
                          const asn_jer_constraints_t *constraints,
                          void **sptr, const void *buf_ptr, size_t size) {
	OPEN_TYPE_raw_t raw;
	void *rawp = &raw;
	asn_dec_rval_t rv;

	memset(&raw, 0, sizeof(raw));
	rv = OPEN_TYPE_raw_decode_jer(opt_codec_ctx, td, constraints, &rawp,
	                              buf_ptr, size);
	if(rv.code == RC_OK && take_raw(sptr, &raw, 0)) rv.code = RC_FAIL;
	return rv;
}

asn_enc_rval_t
CHOICE_unknown_encode_jer(const asn_TYPE_descriptor_t *td,
                          const asn_jer_constraints_t *constraints,
                          const void *sptr, int ilevel,
                          enum jer_encoder_flags_e flags,
                          asn_app_consume_bytes_f *cb, void *app_key) {
	OPEN_TYPE_raw_t raw;
	asn_enc_rval_t er;

	if(!sptr) ASN__ENCODE_FAILED;
	as_raw((const CHOICE_unknown_t *)sptr, &raw);
	er = OPEN_TYPE_raw_encode_jer(td, constraints, &raw, ilevel, flags, cb,
	                              app_key);
	/* a failure names the caller's structure, not the one on this stack */
	if(er.structure_ptr == &raw) er.structure_ptr = sptr;
	return er;
}

#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
