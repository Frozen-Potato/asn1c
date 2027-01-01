/*
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <OPEN_TYPE_raw.h>
#include <ber_tlv_tag.h>
#include <ber_tlv_length.h>
#include <asn_application.h>
#include <errno.h>
#include <constraints.h>
#include <xer_decoder.h>
#include <ctype.h>
#if !defined(ASN_DISABLE_PER_SUPPORT)
#include <per_support.h>
#include <per_opentype.h>
#endif  /* !defined(ASN_DISABLE_PER_SUPPORT) */
#if !defined(ASN_DISABLE_OER_SUPPORT)
#include <oer_decoder.h>
#include <oer_encoder.h>
#endif  /* !defined(ASN_DISABLE_OER_SUPPORT) */
#if !defined(ASN_DISABLE_JER_SUPPORT)
#include <jer_decoder.h>
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */

/*
 * The value of an open type whose identifier the object set does not know
 * (see OPEN_TYPE_raw.h). Every decoder keeps the octets it is given as
 * they are and notes its codec; every encoder writes them back, but only
 * for the codec that decoded them.
 */

asn_TYPE_operation_t asn_OP_OPEN_TYPE_raw = {
	OPEN_TYPE_raw_free,
	OPEN_TYPE_raw_print,
	OPEN_TYPE_raw_compare,
	OPEN_TYPE_raw_decode_ber,
	OPEN_TYPE_raw_encode_der,
	OPEN_TYPE_raw_decode_xer,
	OPEN_TYPE_raw_encode_xer,
#if !defined(ASN_DISABLE_OER_SUPPORT)
	OPEN_TYPE_raw_decode_oer,
	OPEN_TYPE_raw_encode_oer,
#else
	0,
	0,
#endif  /* !defined(ASN_DISABLE_OER_SUPPORT) */
#if !defined(ASN_DISABLE_PER_SUPPORT)
	OPEN_TYPE_raw_decode_uper,
	OPEN_TYPE_raw_encode_uper,
	OPEN_TYPE_raw_decode_aper,
	OPEN_TYPE_raw_encode_aper,
#else
	0, 0, 0, 0,
#endif  /* !defined(ASN_DISABLE_PER_SUPPORT) */
	0,	/* No random fill: there is no type to fill */
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	OPEN_TYPE_raw_decode_jer,
	OPEN_TYPE_raw_encode_jer
#else
	0,
	0
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
};

asn_TYPE_descriptor_t asn_DEF_OPEN_TYPE_raw = {
	"OPEN_TYPE_raw",
	"OPEN_TYPE_raw",
	&asn_OP_OPEN_TYPE_raw,
	0, 0, 0, 0,	/* No tags: the value is not a type of its own */
	{ 0, 0, OPEN_TYPE_raw_constraint, 0, 0, 0 },
	0, 0,	/* No members */
	0	/* No specifics */
};

void
OPEN_TYPE_raw_free(const asn_TYPE_descriptor_t *td, void *sptr,
                   enum asn_struct_free_method method) {
	OPEN_TYPE_raw_t *st = (OPEN_TYPE_raw_t *)sptr;

	(void)td;
	if(!st) return;
	FREEMEM(st->raw.buf);
	st->raw.buf = 0;
	st->raw.size = 0;
	st->codec = OPEN_TYPE_RAW_NONE;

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
raw_codec_name(asn_int_t codec) {
	switch(codec) {
	case OPEN_TYPE_RAW_BER:  return "BER";
	case OPEN_TYPE_RAW_OER:  return "OER";
	case OPEN_TYPE_RAW_UPER: return "UPER";
	case OPEN_TYPE_RAW_APER: return "APER";
	case OPEN_TYPE_RAW_JER:  return "JER";
	case OPEN_TYPE_RAW_XER:  return "XER";
	default:                 return "?";
	}
}

static int
raw_print(const void *sptr, const char *what, asn_app_consume_bytes_f *cb,
          void *app_key) {
	const char * const h2c = "0123456789ABCDEF";
	const OPEN_TYPE_raw_t *st = (const OPEN_TYPE_raw_t *)sptr;
	const char *name;
	char scratch[3];
	size_t i;

	if(!st) return (cb("<absent>", 8, app_key) < 0) ? -1 : 0;

	name = raw_codec_name(st->codec);
	if(cb(what, strlen(what), app_key) < 0
	   || cb(name, strlen(name), app_key) < 0
	   || cb(":", 1, app_key) < 0)
		return -1;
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
OPEN_TYPE_raw_print(const asn_TYPE_descriptor_t *td, const void *sptr,
                    int ilevel, asn_app_consume_bytes_f *cb, void *app_key) {
	(void)td;
	(void)ilevel;
	return raw_print(sptr, "<unknown ", cb, app_key);
}

int
OPEN_TYPE_value_print(const asn_TYPE_descriptor_t *td, const void *sptr,
                      int ilevel, asn_app_consume_bytes_f *cb, void *app_key) {
	(void)td;
	(void)ilevel;
	return raw_print(sptr, "<", cb, app_key);
}

int
OPEN_TYPE_raw_compare(const asn_TYPE_descriptor_t *td, const void *aptr,
                      const void *bptr) {
	const OPEN_TYPE_raw_t *a = (const OPEN_TYPE_raw_t *)aptr;
	const OPEN_TYPE_raw_t *b = (const OPEN_TYPE_raw_t *)bptr;
	size_t common;
	int ret;

	(void)td;
	if(a == b) return 0;
	if(!a) return -1;
	if(!b) return 1;
	if(a->codec != b->codec) return (a->codec < b->codec) ? -1 : 1;
	common = a->raw.size < b->raw.size ? a->raw.size : b->raw.size;
	ret = common ? memcmp(a->raw.buf, b->raw.buf, common) : 0;
	if(ret) return ret < 0 ? -1 : 1;
	if(a->raw.size == b->raw.size) return 0;
	return (a->raw.size < b->raw.size) ? -1 : 1;
}

int
OPEN_TYPE_raw_default_cmp(const asn_TYPE_descriptor_t *td, const char *xml,
                          const void *sptr) {
	const OPEN_TYPE_raw_t *st = (const OPEN_TYPE_raw_t *)sptr;
	void *value = 0;
	void *dflt = 0;
	asn_dec_rval_t rv;
	int ret = 1;

	if(!st || st->codec != OPEN_TYPE_RAW_BER) return 1;
	rv = asn_decode(0, ATS_BER, td, &value, st->raw.buf, st->raw.size);
	if(rv.code == RC_OK && rv.consumed == (size_t)st->raw.size) {
		asn_codec_ctx_t ctx;
		memset(&ctx, 0, sizeof(ctx));
		rv = td->op->xer_decoder(&ctx, td, &dflt, "d", xml, strlen(xml));
		if(rv.code == RC_OK) ret = asn_default_cmp(td, value, dflt);
	}
	ASN_STRUCT_FREE(*td, value);
	ASN_STRUCT_FREE(*td, dflt);
	return ret;
}

int
OPEN_TYPE_raw_constraint(const asn_TYPE_descriptor_t *td, const void *sptr,
                         asn_app_constraint_failed_f *ctfailcb,
                         void *app_key) {
	const OPEN_TYPE_raw_t *st = (const OPEN_TYPE_raw_t *)sptr;

	if(!st) {
		ASN__CTFAIL(app_key, td, sptr, "%s: value not given (%s:%d)",
			td->name, __FILE__, __LINE__);
		return -1;
	}
	if(st->codec < OPEN_TYPE_RAW_BER || st->codec > OPEN_TYPE_RAW_XER) {
		ASN__CTFAIL(app_key, td, sptr, "%s: codec not set (%s:%d)",
			td->name, __FILE__, __LINE__);
		return -1;
	}
	if((!st->raw.buf && st->raw.size)
	   || (!st->raw.size && st->codec != OPEN_TYPE_RAW_OER)) {
		ASN__CTFAIL(app_key, td, sptr, "%s: no octets (%s:%d)",
			td->name, __FILE__, __LINE__);
		return -1;
	}
	return 0;
}

/*
 * Keep a copy of buf[0..size) in *sptr (allocated if NULL), noting codec.
 * Returns 0 on success, -1 on memory failure.
 */
static int
raw_keep(void **sptr, OPEN_TYPE_raw_codec_e codec, const void *buf,
         size_t size) {
	OPEN_TYPE_raw_t *st = (OPEN_TYPE_raw_t *)*sptr;
	uint8_t *copy;

	copy = (uint8_t *)MALLOC(size + 1);
	if(!copy) return -1;
	if(size) memcpy(copy, buf, size);
	copy[size] = '\0';

	if(!st) {
		st = (OPEN_TYPE_raw_t *)CALLOC(1, sizeof(*st));
		if(!st) {
			FREEMEM(copy);
			return -1;
		}
		*sptr = st;
	}
	FREEMEM(st->raw.buf);
	st->raw.buf = copy;
	st->raw.size = size;
	st->codec = codec;
	return 0;
}

/*
 * The octets to write for codec, or NULL when they were decoded by another
 * codec or cannot be a value of it: only OER has empty open type contents
 * (the encoding of NULL); a BER TLV, PER contents and a JSON value never
 * are empty.
 */
static const OPEN_TYPE_raw_t *
raw_for(const void *sptr, OPEN_TYPE_raw_codec_e codec) {
	const OPEN_TYPE_raw_t *st = (const OPEN_TYPE_raw_t *)sptr;
	if(!st || st->codec != codec || (!st->raw.buf && st->raw.size)
	   || (!st->raw.size && codec != OPEN_TYPE_RAW_OER))
		return NULL;
	return st;
}

/*
 * The length of the one TLV at buf, or 0 (more data needed) or -1 (also
 * for a bare end-of-contents 00 00).
 */
static ssize_t
raw_ber_tlv_size(const asn_codec_ctx_t *opt_codec_ctx, const void *buf,
                 size_t size) {
	ber_tlv_tag_t tag;
	ssize_t tag_len;
	ssize_t rest_len;

	tag_len = ber_fetch_tag(buf, size, &tag);
	if(tag_len <= 0) return tag_len;
	/* Universal tag 0 is the end-of-contents octets, never a value. */
	if(tag == 0) return -1;
	rest_len = ber_skip_length(opt_codec_ctx, BER_TLV_CONSTRUCTED(buf),
	                           (const char *)buf + tag_len, size - tag_len);
	if(rest_len <= 0) return rest_len;
	return tag_len + rest_len;
}

/*
 * BER: one complete TLV, of any tag, definite or indefinite length. With
 * an EXPLICIT member tag (tag_mode 1, e.g. AUTOMATIC TAGS) the TLV is the
 * one inside it: the enclosing CHOICE writes that tag again on encoding.
 */
asn_dec_rval_t
OPEN_TYPE_raw_decode_ber(const asn_codec_ctx_t *opt_codec_ctx,
                         const asn_TYPE_descriptor_t *td, void **sptr,
                         const void *buf_ptr, size_t size, int tag_mode) {
	asn_dec_rval_t rv = {RC_OK, 0};
	const uint8_t *p = (const uint8_t *)buf_ptr;
	size_t outer = 0;	/* the EXPLICIT tag and length before the TLV */
	size_t eoc = 0;		/* the 00 00 after it (indefinite outer length) */
	ber_tlv_len_t outer_len = 0;
	ssize_t tlv_len;

	(void)td;
	if(tag_mode < 0) {
		rv.code = RC_FAIL;	/* an open type is never IMPLICIT */
		return rv;
	}
	if(tag_mode > 0) {
		ber_tlv_tag_t tag;
		ssize_t tl, ll;
		tl = ber_fetch_tag(p, size, &tag);
		if(tl <= 0) {
			rv.code = tl ? RC_FAIL : RC_WMORE;
			return rv;
		}
		if(!BER_TLV_CONSTRUCTED(p)) {
			rv.code = RC_FAIL;
			return rv;
		}
		ll = ber_fetch_length(1, p + tl, size - tl, &outer_len);
		if(ll <= 0) {
			rv.code = ll ? RC_FAIL : RC_WMORE;
			return rv;
		}
		outer = tl + ll;
		if(outer_len < 0) eoc = 2;
	}

	tlv_len = raw_ber_tlv_size(opt_codec_ctx, p + outer, size - outer);
	if(tlv_len <= 0) {
		rv.code = tlv_len ? RC_FAIL : RC_WMORE;
		return rv;
	}
	if(tag_mode > 0) {
		if(eoc) {
			if(size - outer - tlv_len < 2) {
				rv.code = RC_WMORE;
				return rv;
			}
			if(p[outer + tlv_len] || p[outer + tlv_len + 1]) {
				rv.code = RC_FAIL;
				return rv;
			}
		} else if(outer_len != tlv_len) {
			rv.code = RC_FAIL;	/* not exactly one TLV inside */
			return rv;
		}
	}
	if(raw_keep(sptr, OPEN_TYPE_RAW_BER, p + outer, tlv_len)) {
		rv.code = RC_FAIL;
		return rv;
	}
	rv.consumed = outer + tlv_len + eoc;
	return rv;
}

asn_enc_rval_t
OPEN_TYPE_raw_encode_der(const asn_TYPE_descriptor_t *td, const void *sptr,
                         int tag_mode, ber_tlv_tag_t tag,
                         asn_app_consume_bytes_f *cb, void *app_key) {
	const OPEN_TYPE_raw_t *st = raw_for(sptr, OPEN_TYPE_RAW_BER);
	asn_enc_rval_t er = {0, 0, 0};

	(void)tag_mode;
	(void)tag;
	if(!st) ASN__ENCODE_FAILED;
	if(cb && st->raw.size && cb(st->raw.buf, st->raw.size, app_key) < 0)
		ASN__ENCODE_FAILED;
	er.encoded = st->raw.size;
	ASN__ENCODED_OK(er);
}

/*
 * CANONICAL-XER of a value of an unknown type, kept as it was received.
 * Only what is the same for every type can be made canonical: no XML
 * comments (X.693 8.1), no white-space inside of tags, <x/> for an empty
 * element (9.1.4), the character itself instead of an escape sequence
 * (9.1.3, X.680 12.15) and no white-space between elements (9.1.2).
 */

#define RX_CHILD 1	/* has child elements */
#define RX_DATA 2	/* has characters which are no white-space */
#define RX_CONTROL 4	/* has a child which stands for a control character */
#define RX_CONTENT 8	/* is not empty */

typedef struct {
	const char *name;
	size_t len;
	int flags;
} rx_elem_t;

typedef struct {
	asn_app_consume_bytes_f *cb;	/* NULL: only count */
	void *app_key;
	size_t written;
	int failed;
} rx_out_t;

/* X.680 12.15.5, Table 3 */
static const char *const rx_controls[] = {
	"nul", "soh", "stx", "etx", "eot", "enq", "ack", "bel", "bs",
	"vt", "ff", "so", "si", "dle", "dc1", "dc2", "dc3", "dc4", "nak",
	"syn", "etb", "can", "em", "sub", "esc", "is4", "is3", "is2", "is1"};

static int
rx_is_control(const rx_elem_t *e) {
	size_t i;
	for(i = 0; i < sizeof(rx_controls) / sizeof(rx_controls[0]); i++) {
		if(strlen(rx_controls[i]) == e->len
		   && memcmp(rx_controls[i], e->name, e->len) == 0)
			return 1;
	}
	return 0;
}

static int
rx_space(int c) {
	return c == 0x09 || c == 0x0a || c == 0x0d || c == 0x20;
}

static void
rx_put(rx_out_t *out, const void *buf, size_t size) {
	if(out->failed || !size) return;
	if(out->cb && out->cb(buf, size, out->app_key) < 0) out->failed = 1;
	out->written += size;
}

/*
 * The character which the reference at p (p[0] is '&') stands for.
 * Returns the length of the reference, or 0 if it is not one of XML or
 * stands for a character which no "xmlcstring" can have directly.
 */
static size_t
rx_reference(const char *p, size_t size, uint32_t *code) {
	static const struct {
		const char *ref;
		uint32_t code;
	} named[] = {{"&amp;", '&'}, {"&lt;", '<'}, {"&gt;", '>'},
	             {"&quot;", '"'}, {"&apos;", '\''}};
	uint32_t v = 0;
	uint32_t base = 10;
	size_t i, digits;

	for(i = 0; i < sizeof(named) / sizeof(named[0]); i++) {
		size_t n = strlen(named[i].ref);
		if(size >= n && memcmp(p, named[i].ref, n) == 0) {
			*code = named[i].code;
			return n;
		}
	}
	if(size < 3 || p[1] != '#') return 0;
	i = 2;
	if(p[i] == 'x') {
		base = 16;
		i++;
	}
	for(digits = 0; i < size && p[i] != ';'; i++, digits++) {
		int c = (unsigned char)p[i];
		uint32_t d;
		if(c >= '0' && c <= '9') d = c - '0';
		else if(base == 16 && c >= 'a' && c <= 'f') d = c - 'a' + 10;
		else if(base == 16 && c >= 'A' && c <= 'F') d = c - 'A' + 10;
		else return 0;
		if(v <= 0x10ffff) v = v * base + d;	/* no overflow */
	}
	if(!digits || i >= size) return 0;
	/* X.680 12.15.1 */
	if(!(rx_space(v) || (v > 0x20 && v <= 0xd7ff)
	     || (v >= 0xe000 && v <= 0xfffd)
	     || (v >= 0x10000 && v <= 0x10ffff)))
		return 0;
	*code = v;
	return i + 1;
}

/* The text of an element: look at it (out is NULL), or write it */
static int
rx_text(const char *p, size_t size, rx_elem_t *e, rx_out_t *out) {
	size_t i = 0;

	while(i < size) {
		unsigned char c = p[i];
		uint32_t code = c;
		size_t n = 1;

		if(c == '&') {
			n = rx_reference(p + i, size - i, &code);
			if(!n) return -1;
		} else if(c == '<' || (c < 0x20 && !rx_space(c))) {
			return -1;
		}
		if(!out) {
			if(!rx_space(code)) e->flags |= RX_DATA;
		} else if(code == '&') {
			rx_put(out, "&amp;", 5);
		} else if(code == '<') {
			rx_put(out, "&lt;", 4);
		} else if(code == '>') {
			rx_put(out, "&gt;", 4);
		} else if(c != '&') {
			rx_put(out, p + i, 1);
		} else {
			uint8_t u[4];
			size_t len = 0;
			if(code < 0x80) {
				u[len++] = code;
			} else if(code < 0x800) {
				u[len++] = 0xc0 | (code >> 6);
				u[len++] = 0x80 | (code & 0x3f);
			} else if(code < 0x10000) {
				u[len++] = 0xe0 | (code >> 12);
				u[len++] = 0x80 | ((code >> 6) & 0x3f);
				u[len++] = 0x80 | (code & 0x3f);
			} else {
				u[len++] = 0xf0 | (code >> 18);
				u[len++] = 0x80 | ((code >> 12) & 0x3f);
				u[len++] = 0x80 | ((code >> 6) & 0x3f);
				u[len++] = 0x80 | (code & 0x3f);
			}
			rx_put(out, u, len);
		}
		i += n;
	}
	return 0;
}

/*
 * A start, end or empty-element tag with nothing but its name and
 * white-space in it: XCT_OPENING, XCT_CLOSING or XCT_BOTH, else -1.
 */
static int
rx_tag(const char *p, size_t size, rx_elem_t *e) {
	int kind = XCT_OPENING;
	size_t i = 1;

	if(size < 3 || p[0] != '<' || p[size - 1] != '>') return -1;
	size--;
	if(p[i] == '/') {
		kind = XCT_CLOSING;
		i++;
	} else if(p[size - 1] == '/') {
		kind = XCT_BOTH;
		size--;
	}
	e->name = p + i;
	for(; i < size; i++) {
		unsigned char c = p[i];
		if(isalpha(c) || c == '_') continue;
		if(p + i > e->name && (isdigit(c) || c == '-' || c == '.')) continue;
		break;
	}
	e->len = p + i - e->name;
	e->flags = 0;
	if(!e->len) return -1;
	for(; i < size; i++)
		if(!rx_space((unsigned char)p[i])) return -1;
	return kind;
}

/*
 * One pass over the element, or (base 1) over the content of an element,
 * which is elems[0] then. Without out the elements are collected in
 * elems[] (in the order of their start tags) with their flags; with out the
 * canonical form is written.
 */
static int
rx_walk(const char *buf, size_t size, rx_elem_t *elems, size_t *stack,
        size_t base, rx_out_t *out) {
	size_t pos = 0;
	size_t count = base;
	size_t depth = base;
	int state = 0;

	if(base && !out) {
		memset(&elems[0], 0, sizeof(elems[0]));
		stack[0] = 0;
	}

	while(pos < size) {
		const char *p = buf + pos;
		pxer_chunk_type_e type;
		ssize_t n = xer_next_token(&state, p, size - pos, &type);
		rx_elem_t tag;
		rx_elem_t *e;
		int kind;

		if(n <= 0) return -1;
		pos += n;
		if(type == PXER_COMMENT) {
			if(n < 7 || memcmp(p, "<!--", 4) || memcmp(p + n - 3, "-->", 3))
				return -1;
			continue;
		}
		if(type == PXER_TEXT) {
			if(!depth) {
				ssize_t i;
				for(i = 0; i < n; i++)
					if(!rx_space((unsigned char)p[i])) return -1;
				continue;
			}
			e = &elems[stack[depth - 1]];
			if(!out) {
				e->flags |= RX_CONTENT;
				if(rx_text(p, n, e, 0)) return -1;
			} else if(!(e->flags & RX_CHILD)
			          || (e->flags & (RX_DATA | RX_CONTROL))) {
				rx_text(p, n, e, out);
			}
			continue;
		}
		if(type != PXER_TAG) return -1;
		kind = rx_tag(p, n, &tag);
		if(kind == XCT_CLOSING) {
			if(depth <= base) return -1;
			e = &elems[stack[--depth]];
			if(e->len != tag.len || memcmp(e->name, tag.name, tag.len))
				return -1;
			if(!out) {
				if(depth && !(e->flags & RX_CONTENT) && rx_is_control(e))
					elems[stack[depth - 1]].flags |= RX_CONTROL;
			} else if(e->flags & RX_CONTENT) {
				rx_put(out, "</", 2);
				rx_put(out, e->name, e->len);
				rx_put(out, ">", 1);
			}
			continue;
		}
		if(kind != XCT_OPENING && kind != XCT_BOTH) return -1;
		if(!depth && count) return -1;	/* a second element */
		e = &elems[count];
		if(!out) {
			*e = tag;
			if(depth) {
				rx_elem_t *parent = &elems[stack[depth - 1]];
				parent->flags |= RX_CHILD | RX_CONTENT;
				if(kind == XCT_BOTH && rx_is_control(e))
					parent->flags |= RX_CONTROL;
			}
		} else {
			rx_put(out, "<", 1);
			rx_put(out, e->name, e->len);
			if(kind == XCT_OPENING && (e->flags & RX_CONTENT))
				rx_put(out, ">", 1);
			else
				rx_put(out, "/>", 2);
		}
		if(kind == XCT_OPENING) stack[depth++] = count;
		count++;
	}
	return (depth != base || count == base) ? -1 : 0;
}

ssize_t
OPEN_TYPE_raw_canonical_xer(const void *buf_ptr, size_t size, int content,
                            asn_app_consume_bytes_f *cb, void *app_key) {
	const char *buf = (const char *)buf_ptr;
	rx_out_t out = {0, 0, 0, 0};
	rx_elem_t *elems = 0;
	size_t *stack = 0;
	size_t base = content ? 1 : 0;
	size_t tags = base;
	size_t i;

	out.cb = cb;
	out.app_key = app_key;
	for(i = 0; i < size; i++)
		if(buf[i] == '<') tags++;
	if(tags > base && tags <= (~(size_t)0) / sizeof(elems[0])) {
		elems = (rx_elem_t *)MALLOC(tags * sizeof(elems[0]));
		stack = (size_t *)MALLOC(tags * sizeof(stack[0]));
		if(!elems || !stack) {
			FREEMEM(elems);
			FREEMEM(stack);
			return -1;
		}
	}
	if(elems && rx_walk(buf, size, elems, stack, base, 0) == 0) {
		(void)rx_walk(buf, size, elems, stack, base, &out);
	} else {
		/* Not an element which is understood: as it is */
		rx_put(&out, buf, size);
	}
	FREEMEM(elems);
	FREEMEM(stack);
	return out.failed ? -1 : (ssize_t)out.written;
}


/*
 * XER: the XML element of the value, from its opening tag to the closing one
 * (or the one empty-element tag), kept as it was read and written back as it
 * is. What the received element is made of is not known (X.693 8.5: the
 * open type holds the XML value of its type, which is not known here), so
 * it is only checked to be well-formed. The element is looked at again from
 * its start every time more data comes: it is returned in one piece. The
 * white space and the comments before it are skipped.
 */
asn_dec_rval_t
OPEN_TYPE_raw_decode_xer(const asn_codec_ctx_t *opt_codec_ctx,
                         const asn_TYPE_descriptor_t *td, void **sptr,
                         const char *opt_mname, const void *buf_ptr,
                         size_t size) {
	asn_dec_rval_t rv = {RC_FAIL, 0};
	const char *p = (const char *)buf_ptr;
	size_t pos = 0;
	size_t start = 0;
	int state = 0;
	int depth = 0;
	int done = 0;
	int started = 0;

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
			if(depth == 0) {
				size_t k;
				if(ch_type == PXER_TEXT) {
					for(k = 0; k < (size_t)ch_size; k++)
						if(!isspace((unsigned char)p[pos + k])) return rv;
				}
				/* Not part of the element */
				pos += ch_size;
				continue;
			}
			pos += ch_size;
			continue;
		}
		tcv = xer_check_tag(p + pos, (int)ch_size, "");
		if(!started) {
			start = pos;
			started = 1;
		}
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

	if(raw_keep(sptr, OPEN_TYPE_RAW_XER, p + start, pos - start)) return rv;
	rv.code = RC_OK;
	rv.consumed = pos;
	return rv;
}

asn_enc_rval_t
OPEN_TYPE_raw_encode_xer(const asn_TYPE_descriptor_t *td, const void *sptr,
                         int ilevel, enum xer_encoder_flags_e flags,
                         asn_app_consume_bytes_f *cb, void *app_key) {
	const OPEN_TYPE_raw_t *st = (const OPEN_TYPE_raw_t *)sptr;
	asn_enc_rval_t er = {0, 0, 0};

	(void)td;
	(void)ilevel;
	if(!st || st->codec != OPEN_TYPE_RAW_XER || !st->raw.buf
	   || !st->raw.size)
		ASN__ENCODE_FAILED;
	if(flags & XER_F_CANONICAL) {
		er.encoded = OPEN_TYPE_raw_canonical_xer(st->raw.buf, st->raw.size,
		                                         0, cb, app_key);
		if(er.encoded < 0) ASN__ENCODE_FAILED;
		ASN__ENCODED_OK(er);
	}
	if(cb && cb(st->raw.buf, st->raw.size, app_key) < 0)
		ASN__ENCODE_FAILED;
	er.encoded = st->raw.size;
	ASN__ENCODED_OK(er);
}

#if !defined(ASN_DISABLE_OER_SUPPORT)

/*
 * OER: the open type contents (oer_open_type_get passes exactly them).
 */
asn_dec_rval_t
OPEN_TYPE_raw_decode_oer(const asn_codec_ctx_t *opt_codec_ctx,
                         const asn_TYPE_descriptor_t *td,
                         const asn_oer_constraints_t *constraints, void **sptr,
                         const void *ptr, size_t size) {
	asn_dec_rval_t rv = {RC_OK, 0};

	(void)opt_codec_ctx;
	(void)td;
	(void)constraints;
	if(raw_keep(sptr, OPEN_TYPE_RAW_OER, ptr, size)) {
		rv.code = RC_FAIL;
		return rv;
	}
	rv.consumed = size;
	return rv;
}

asn_enc_rval_t
OPEN_TYPE_raw_encode_oer(const asn_TYPE_descriptor_t *td,
                         const asn_oer_constraints_t *constraints,
                         const void *sptr, asn_app_consume_bytes_f *cb,
                         void *app_key) {
	const OPEN_TYPE_raw_t *st = raw_for(sptr, OPEN_TYPE_RAW_OER);
	asn_enc_rval_t er = {0, 0, 0};

	(void)constraints;
	if(!st) ASN__ENCODE_FAILED;
	if(cb && st->raw.size && cb(st->raw.buf, st->raw.size, app_key) < 0)
		ASN__ENCODE_FAILED;
	er.encoded = st->raw.size;
	ASN__ENCODED_OK(er);
}

#endif  /* !defined(ASN_DISABLE_OER_SUPPORT) */

#if !defined(ASN_DISABLE_PER_SUPPORT)

/*
 * PER: the open type contents, every remaining octet (uper_open_type_get /
 * aper_open_type_get pass exactly them, padding included).
 */
static asn_dec_rval_t
raw_decode_per(const asn_codec_ctx_t *opt_codec_ctx,
               const asn_TYPE_descriptor_t *td,
               OPEN_TYPE_raw_codec_e codec, void **sptr,
               asn_per_data_t *pd) {
	asn_dec_rval_t rv = {RC_OK, 0};
	size_t nbits;
	uint8_t *buf;

	if(pd->nbits < pd->nboff || ((pd->nbits - pd->nboff) & 7)) {
		ASN__DIAG_SET(opt_codec_ctx, ASN_DDR_EXTENSION, td, pd);
		rv.code = RC_FAIL;
		return rv;
	}
	nbits = pd->nbits - pd->nboff;
	buf = (uint8_t *)MALLOC((nbits >> 3) + 1);
	if(!buf) {
		ASN__DIAG_SET(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
		rv.code = RC_FAIL;
		return rv;
	}
	if(nbits && per_get_many_bits(pd, buf, 0, nbits)) {
		FREEMEM(buf);
		ASN__DIAG_SET(opt_codec_ctx, ASN_DDR_TRUNCATED, td, pd);
		rv.code = RC_FAIL;
		return rv;
	}
	if(raw_keep(sptr, codec, buf, nbits >> 3)) {
		ASN__DIAG_SET(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
		rv.code = RC_FAIL;
	}
	FREEMEM(buf);
	return rv;
}

static asn_enc_rval_t
raw_encode_per(const asn_TYPE_descriptor_t *td, const void *sptr,
               OPEN_TYPE_raw_codec_e codec, asn_per_outp_t *po) {
	const OPEN_TYPE_raw_t *st = raw_for(sptr, codec);
	asn_enc_rval_t er = {0, 0, 0};

	if(!st) ASN__ENCODE_FAILED;
	if(st->raw.size && per_put_many_bits(po, st->raw.buf, st->raw.size * 8))
		ASN__ENCODE_FAILED;
	ASN__ENCODED_OK(er);
}

asn_dec_rval_t
OPEN_TYPE_raw_decode_uper(const asn_codec_ctx_t *opt_codec_ctx,
                          const asn_TYPE_descriptor_t *td,
                          const asn_per_constraints_t *constraints,
                          void **sptr, asn_per_data_t *pd) {
	(void)constraints;
	return raw_decode_per(opt_codec_ctx, td, OPEN_TYPE_RAW_UPER, sptr, pd);
}

asn_enc_rval_t
OPEN_TYPE_raw_encode_uper(const asn_TYPE_descriptor_t *td,
                          const asn_per_constraints_t *constraints,
                          const void *sptr, asn_per_outp_t *po) {
	(void)constraints;
	return raw_encode_per(td, sptr, OPEN_TYPE_RAW_UPER, po);
}

asn_dec_rval_t
OPEN_TYPE_raw_decode_aper(const asn_codec_ctx_t *opt_codec_ctx,
                          const asn_TYPE_descriptor_t *td,
                          const asn_per_constraints_t *constraints,
                          void **sptr, asn_per_data_t *pd) {
	(void)constraints;
	return raw_decode_per(opt_codec_ctx, td, OPEN_TYPE_RAW_APER, sptr, pd);
}

asn_enc_rval_t
OPEN_TYPE_raw_encode_aper(const asn_TYPE_descriptor_t *td,
                          const asn_per_constraints_t *constraints,
                          const void *sptr, asn_per_outp_t *po) {
	(void)constraints;
	return raw_encode_per(td, sptr, OPEN_TYPE_RAW_APER, po);
}

#endif  /* !defined(ASN_DISABLE_PER_SUPPORT) */

#if !defined(ASN_DISABLE_JER_SUPPORT)

/*
 * JER: the JSON text of one value (OPEN_TYPE_jer_get passes exactly the
 * member's value, already checked by the enclosing object's parser); JSON
 * whitespace around it is not kept.
 */
asn_dec_rval_t
OPEN_TYPE_raw_decode_jer(const asn_codec_ctx_t *opt_codec_ctx,
                         const asn_TYPE_descriptor_t *td,
                         const asn_jer_constraints_t *constraints, void **sptr,
                         const void *buf_ptr, size_t size) {
	asn_dec_rval_t rv = {RC_OK, 0};
	const char *p = (const char *)buf_ptr;
	size_t vs, ve = size;

	(void)opt_codec_ctx;
	(void)td;
	(void)constraints;
	if(!p) {
		rv.code = RC_FAIL;
		return rv;
	}
	vs = jer_whitespace_span(p, size);
	while(ve > vs && (p[ve - 1] == ' ' || p[ve - 1] == '\t'
	                  || p[ve - 1] == '\n' || p[ve - 1] == '\r'))
		ve--;
	if(ve == vs || raw_keep(sptr, OPEN_TYPE_RAW_JER, p + vs, ve - vs)) {
		rv.code = RC_FAIL;
		return rv;
	}
	rv.consumed = size;
	return rv;
}

asn_enc_rval_t
OPEN_TYPE_raw_encode_jer(const asn_TYPE_descriptor_t *td,
                         const asn_jer_constraints_t *constraints,
                         const void *sptr, int ilevel,
                         enum jer_encoder_flags_e flags,
                         asn_app_consume_bytes_f *cb, void *app_key) {
	const OPEN_TYPE_raw_t *st = raw_for(sptr, OPEN_TYPE_RAW_JER);
	asn_enc_rval_t er = {0, 0, 0};

	(void)constraints;
	(void)ilevel;
	(void)flags;
	if(!st) ASN__ENCODE_FAILED;
	if(cb(st->raw.buf, st->raw.size, app_key) < 0) ASN__ENCODE_FAILED;
	er.encoded = st->raw.size;
	ASN__ENCODED_OK(er);
}

#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */

/*
 * asn_DEF_OPEN_TYPE_value: the value with the wrapper of its component.
 */

static int
hex_digit(int c) {
	if(c >= '0' && c <= '9') return c - '0';
	if(c >= 'A' && c <= 'F') return c - 'A' + 10;
	if(c >= 'a' && c <= 'f') return c - 'a' + 10;
	return -1;
}

/* A value received in XER as an xmlhstring, not as an XML element */
static int
value_is_hex(const OPEN_TYPE_raw_t *st) {
	return st && st->codec == OPEN_TYPE_RAW_XER
	       && (!st->raw.size || (st->raw.buf && st->raw.buf[0] != '<'));
}

/*
 * What a binary encoder of codec writes for sptr, or NULL. A value received
 * in XER as an xmlhstring is the octets which it spells (X.693 8.5 NOTE:
 * which rules made them is not known, the application is responsible for
 * them); they are put into *tmp, which the caller frees with FREEMEM(
 * tmp->raw.buf). BER, DER and CER take them only when they are one complete
 * TLV (X.690 8.15), else the surrounding encoding could not be read.
 */
static const OPEN_TYPE_raw_t *
value_for(const void *sptr, OPEN_TYPE_raw_codec_e codec,
          OPEN_TYPE_raw_t *tmp) {
	const OPEN_TYPE_raw_t *st = (const OPEN_TYPE_raw_t *)sptr;
	size_t i, n = 0;
	int high = -1;

	memset(tmp, 0, sizeof(*tmp));
	if(!value_is_hex(st)) return raw_for(sptr, codec);

	tmp->codec = codec;
	tmp->raw.buf = (uint8_t *)MALLOC(st->raw.size / 2 + 1);
	if(!tmp->raw.buf) return NULL;
	for(i = 0; i < st->raw.size; i++) {
		int d = hex_digit(st->raw.buf[i]);
		if(d < 0) {
			if(!isspace(st->raw.buf[i])) return NULL;
		} else if(high < 0) {
			high = d;
		} else {
			tmp->raw.buf[n++] = (uint8_t)((high << 4) | d);
			high = -1;
		}
	}
	tmp->raw.size = n;
	if(high >= 0) return NULL;
	if(codec == OPEN_TYPE_RAW_BER) {
		if(!n || raw_ber_tlv_size(0, tmp->raw.buf, n) != (ssize_t)n)
			return NULL;
	} else if(codec != OPEN_TYPE_RAW_OER && !n) {
		return NULL;	/* X.691 11.1, 11.2.1: at least one octet */
	}
	return tmp;
}

/*
 * An xmlhstring is an even number of hexadecimal digits and white space, and
 * may be empty; every other value has octets (raw_for()).
 */
int
OPEN_TYPE_value_constraint(const asn_TYPE_descriptor_t *td, const void *sptr,
                           asn_app_constraint_failed_f *ctfailcb,
                           void *app_key) {
	const OPEN_TYPE_raw_t *st = (const OPEN_TYPE_raw_t *)sptr;
	size_t i, digits = 0;

	if(!value_is_hex(st) || (!st->raw.buf && st->raw.size))
		return OPEN_TYPE_raw_constraint(td, sptr, ctfailcb, app_key);
	for(i = 0; i < st->raw.size; i++) {
		if(hex_digit(st->raw.buf[i]) >= 0) digits++;
		else if(!isspace(st->raw.buf[i])) break;
	}
	if(i < st->raw.size || (digits & 1)) {
		ASN__CTFAIL(app_key, td, sptr,
			"%s: not an xmlhstring (%s:%d)",
			td->name, __FILE__, __LINE__);
		return -1;
	}
	return 0;
}

/*
 * BER: one TLV inside the tags of the descriptor (a tagged defined type) and
 * of the component. All are EXPLICIT around the open type (X.680 31.2.7 c);
 * an IMPLICIT tag of the component replaces the first of the type's.
 */
asn_dec_rval_t
OPEN_TYPE_value_decode_ber(const asn_codec_ctx_t *opt_codec_ctx,
                           const asn_TYPE_descriptor_t *td, void **sptr,
                           const void *buf_ptr, size_t size, int tag_mode) {
	const uint8_t *p = (const uint8_t *)buf_ptr;
	asn_dec_rval_t rv;
	ber_tlv_len_t length = 0;
	ssize_t tlv_len;
	size_t tags, rest;
	int outer_eocs = 0;
	int eocs;
	int i;

	if(!td->tags_count)
		return OPEN_TYPE_raw_decode_ber(opt_codec_ctx, td, sptr, buf_ptr,
		                                size, tag_mode);

	rv = ber_check_tags_eoc(opt_codec_ctx, td, 0, p, size, tag_mode, 1,
	                        &length, 0, &outer_eocs);
	if(rv.code != RC_OK) return rv;
	tags = rv.consumed;
	rest = size - tags;
	rv.consumed = 0;
	if(length >= 0 && (size_t)length < rest) rest = length;
	tlv_len = raw_ber_tlv_size(opt_codec_ctx, p + tags, rest);
	if(tlv_len <= 0) {
		/* the TLV does not fit into the definite length around it */
		rv.code = tlv_len || (length >= 0 && rest == (size_t)length)
		              ? RC_FAIL
		              : RC_WMORE;
		return rv;
	}
	if(length >= 0 && tlv_len != length) {
		rv.code = RC_FAIL;	/* not exactly one TLV inside */
		return rv;
	}
	eocs = outer_eocs + (length < 0 ? (int)-length : 0);
	rest = size - tags - tlv_len;
	for(i = 0; i < eocs; i++) {
		if(rest < 2 * (size_t)i + 2) {
			rv.code = RC_WMORE;
			return rv;
		}
		if(p[tags + tlv_len + 2 * i] || p[tags + tlv_len + 2 * i + 1]) {
			rv.code = RC_FAIL;
			return rv;
		}
	}
	if(raw_keep(sptr, OPEN_TYPE_RAW_BER, p + tags, tlv_len)) {
		rv.code = RC_FAIL;
		return rv;
	}
	rv.code = RC_OK;
	rv.consumed = tags + tlv_len + 2 * (size_t)eocs;
	return rv;
}

/* DER: the TLV as it is, inside the tags of the type and the component */
asn_enc_rval_t
OPEN_TYPE_value_encode_der(const asn_TYPE_descriptor_t *td, const void *sptr,
                           int tag_mode, ber_tlv_tag_t tag,
                           asn_app_consume_bytes_f *cb, void *app_key) {
	OPEN_TYPE_raw_t tmp;
	const OPEN_TYPE_raw_t *st = value_for(sptr, OPEN_TYPE_RAW_BER, &tmp);
	asn_enc_rval_t er = {0, 0, 0};
	ssize_t tags = 0;

	if(!st || (tag_mode < 0 && !td->tags_count)) goto fail;
	if(tag_mode || td->tags_count) {
		tags = der_write_tags(td, st->raw.size, tag_mode, 1, tag, cb, app_key);
		if(tags < 0) goto fail;
	}
	er = OPEN_TYPE_raw_encode_der(td, st, 0, 0, cb, app_key);
	if(er.encoded >= 0) er.encoded += tags;
	FREEMEM(tmp.raw.buf);
	return er;
fail:
	FREEMEM(tmp.raw.buf);
	ASN__ENCODE_FAILED;
}

/*
 * XER (X.693 8.5): the content of the element of the component is the XML
 * value of the type (elements, kept as received without the white space
 * around them; only their nesting is checked) or an xmlhstring (hexadecimal
 * digits and white space, an even number of digits, comments dropped).
 */
asn_dec_rval_t
OPEN_TYPE_value_decode_xer(const asn_codec_ctx_t *opt_codec_ctx,
                           const asn_TYPE_descriptor_t *td, void **sptr,
                           const char *opt_mname, const void *buf_ptr,
                           size_t size) {
	const char *mname = opt_mname ? opt_mname : td->xml_tag;
	const char *p = (const char *)buf_ptr;
	asn_dec_rval_t rv = {RC_FAIL, 0};
	size_t pos = 0;
	size_t start = 0, end = 0;
	int state = 0;
	int depth = -1;	/* -1 before the element of the component */
	int elements = 0, other = 0, not_hex = 0;
	size_t digits = 0;
	char *hex = NULL;	/* the xmlhstring, without the comments */
	size_t nhex = 0;

	(void)opt_codec_ctx;

	for(;;) {
		pxer_chunk_type_e ch_type;
		ssize_t ch_size;
		xer_check_tag_e tcv;

		ch_size = xer_next_token(&state, p + pos, size - pos, &ch_type);
		if(ch_size < 0) goto done;
		if(ch_type == PXER_WMORE) {
			rv.code = RC_WMORE;
			goto done;
		}
		if(ch_type != PXER_TAG) {
			if(ch_type == PXER_TEXT && depth <= 0) {
				size_t k;
				for(k = 0; k < (size_t)ch_size; k++) {
					int c = (unsigned char)p[pos + k];
					if(hex_digit(c) >= 0) digits++;
					else if(isspace(c)) continue;
					else not_hex = 1;
					if(depth < 0) goto done;
					other = 1;
				}
				if(depth == 0) {
					char *n = (char *)REALLOC(hex, nhex + ch_size);
					if(!n) goto done;
					hex = n;
					memcpy(hex + nhex, p + pos, ch_size);
					nhex += ch_size;
				}
			}
			pos += ch_size;
			continue;
		}
		tcv = xer_check_tag(p + pos, (int)ch_size, mname);
		if(depth < 0) {
			/* an element of a list is <OPEN_TYPE> (X.681 14.11);
			 * <ANY>, as it was written before, is read too */
			if(tcv != XCT_OPENING && !strcmp(mname, "OPEN_TYPE")
			   && xer_check_tag(p + pos, (int)ch_size, "ANY")
			      == XCT_OPENING) {
				mname = "ANY";
				tcv = XCT_OPENING;
			}
			if(tcv != XCT_OPENING) goto done;	/* no value */
			depth = 0;
			start = pos + ch_size;
		} else if(tcv == XCT_OPENING || tcv == XCT_UNKNOWN_OP) {
			depth++;
			elements = 1;
		} else if(tcv == XCT_CLOSING || tcv == XCT_UNKNOWN_CL) {
			if(depth == 0) {
				if(tcv != XCT_CLOSING) goto done;
				end = pos;
				pos += ch_size;
				break;
			}
			depth--;
		} else if(tcv == XCT_BOTH || tcv == XCT_UNKNOWN_BO) {
			elements = 1;
		} else {
			goto done;
		}
		pos += ch_size;
	}

	if(elements) {
		if(other) goto done;	/* text beside an element */
		while(start < end && isspace((unsigned char)p[start])) start++;
		while(end > start && isspace((unsigned char)p[end - 1])) end--;
		if(raw_keep(sptr, OPEN_TYPE_RAW_XER, p + start, end - start))
			goto done;
	} else {
		size_t a = 0;
		if(not_hex || (digits & 1)) goto done;
		while(a < nhex && isspace((unsigned char)hex[a])) a++;
		while(nhex > a && isspace((unsigned char)hex[nhex - 1])) nhex--;
		if(raw_keep(sptr, OPEN_TYPE_RAW_XER, hex ? hex + a : "", nhex - a))
			goto done;
	}
	rv.code = RC_OK;
	rv.consumed = pos;
done:
	FREEMEM(hex);
	return rv;
}

/*
 * The content; the caller writes the element of the component around it. An
 * element or an xmlhstring as received in XER is written back. A value held
 * from BER, PER or OER is written as an xmlhstring (X.693 8.5 NOTE), which
 * CANONICAL-XER does not permit (X.693 9.12).
 */
asn_enc_rval_t
OPEN_TYPE_value_encode_xer(const asn_TYPE_descriptor_t *td, const void *sptr,
                           int ilevel, enum xer_encoder_flags_e flags,
                           asn_app_consume_bytes_f *cb, void *app_key) {
	const OPEN_TYPE_raw_t *st = (const OPEN_TYPE_raw_t *)sptr;
	asn_enc_rval_t er = {0, 0, 0};
	int canonical = flags & XER_F_CANONICAL;

	if(!st || st->codec == OPEN_TYPE_RAW_NONE) ASN__ENCODE_FAILED;
	if(value_is_hex(st)) {
		if(canonical) ASN__ENCODE_FAILED;
		if(st->raw.size) ASN__CALLBACK(st->raw.buf, st->raw.size);
		ASN__ENCODED_OK(er);
	}
	if(st->codec != OPEN_TYPE_RAW_XER) {
		if(canonical || st->codec == OPEN_TYPE_RAW_JER
		   || !raw_for(sptr, (OPEN_TYPE_raw_codec_e)st->codec))
			ASN__ENCODE_FAILED;
		return OCTET_STRING_encode_xer(td, &st->raw, ilevel, flags, cb,
		                               app_key);
	}
	if(!st->raw.buf) ASN__ENCODE_FAILED;
	if(canonical) {
		/* the content of the element of the component */
		er.encoded = OPEN_TYPE_raw_canonical_xer(st->raw.buf, st->raw.size,
		                                         1, cb, app_key);
		if(er.encoded < 0) ASN__ENCODE_FAILED;
		ASN__ENCODED_OK(er);
	}
	/* an element on its own line, as the value of a known type is */
	ASN__TEXT_INDENT(1, ilevel);
	ASN__CALLBACK(st->raw.buf, st->raw.size);
	ASN__TEXT_INDENT(1, ilevel - 1);
	ASN__ENCODED_OK(er);
cb_failed:
	ASN__ENCODE_FAILED;
}

#if !defined(ASN_DISABLE_OER_SUPPORT)

asn_dec_rval_t
OPEN_TYPE_value_decode_oer(const asn_codec_ctx_t *opt_codec_ctx,
                           const asn_TYPE_descriptor_t *td,
                           const asn_oer_constraints_t *constraints,
                           void **sptr, const void *ptr, size_t size) {
	asn_dec_rval_t rv = {RC_OK, 0};
	ssize_t got;

	(void)td;
	(void)constraints;
	got = oer_open_type_get(opt_codec_ctx, &asn_DEF_OPEN_TYPE_raw, 0, sptr,
	                        ptr, size);
	if(got > 0) {
		rv.consumed = got;
	} else {
		rv.code = got ? RC_FAIL : RC_WMORE;
	}
	return rv;
}

asn_enc_rval_t
OPEN_TYPE_value_encode_oer(const asn_TYPE_descriptor_t *td,
                           const asn_oer_constraints_t *constraints,
                           const void *sptr, asn_app_consume_bytes_f *cb,
                           void *app_key) {
	OPEN_TYPE_raw_t tmp;
	const OPEN_TYPE_raw_t *st = value_for(sptr, OPEN_TYPE_RAW_OER, &tmp);
	asn_enc_rval_t er = {0, 0, 0};

	(void)constraints;
	er.encoded = st ? oer_open_type_put(&asn_DEF_OPEN_TYPE_raw, 0, st, cb,
	                                    app_key)
	                : -1;
	FREEMEM(tmp.raw.buf);
	if(er.encoded < 0) ASN__ENCODE_FAILED;
	ASN__ENCODED_OK(er);
}

#endif  /* !defined(ASN_DISABLE_OER_SUPPORT) */

#if !defined(ASN_DISABLE_PER_SUPPORT)

asn_dec_rval_t
OPEN_TYPE_value_decode_uper(const asn_codec_ctx_t *opt_codec_ctx,
                            const asn_TYPE_descriptor_t *td,
                            const asn_per_constraints_t *constraints,
                            void **sptr, asn_per_data_t *pd) {
	(void)td;
	(void)constraints;
	return uper_open_type_get(opt_codec_ctx, &asn_DEF_OPEN_TYPE_raw, 0, sptr,
	                          pd);
}

asn_enc_rval_t
OPEN_TYPE_value_encode_uper(const asn_TYPE_descriptor_t *td,
                            const asn_per_constraints_t *constraints,
                            const void *sptr, asn_per_outp_t *po) {
	OPEN_TYPE_raw_t tmp;
	const OPEN_TYPE_raw_t *st = value_for(sptr, OPEN_TYPE_RAW_UPER, &tmp);
	asn_enc_rval_t er = {0, 0, 0};
	int ret;

	(void)constraints;
	ret = st ? uper_open_type_put(&asn_DEF_OPEN_TYPE_raw, 0, st, po) : -1;
	FREEMEM(tmp.raw.buf);
	if(ret) ASN__ENCODE_FAILED;
	ASN__ENCODED_OK(er);
}

asn_dec_rval_t
OPEN_TYPE_value_decode_aper(const asn_codec_ctx_t *opt_codec_ctx,
                            const asn_TYPE_descriptor_t *td,
                            const asn_per_constraints_t *constraints,
                            void **sptr, asn_per_data_t *pd) {
	(void)td;
	(void)constraints;
	return aper_open_type_get(opt_codec_ctx, &asn_DEF_OPEN_TYPE_raw, 0, sptr,
	                          pd);
}

asn_enc_rval_t
OPEN_TYPE_value_encode_aper(const asn_TYPE_descriptor_t *td,
                            const asn_per_constraints_t *constraints,
                            const void *sptr, asn_per_outp_t *po) {
	OPEN_TYPE_raw_t tmp;
	const OPEN_TYPE_raw_t *st = value_for(sptr, OPEN_TYPE_RAW_APER, &tmp);
	asn_enc_rval_t er = {0, 0, 0};
	int ret;

	(void)constraints;
	ret = st ? aper_open_type_put(&asn_DEF_OPEN_TYPE_raw, 0, st, po) : -1;
	FREEMEM(tmp.raw.buf);
	if(ret) ASN__ENCODE_FAILED;
	ASN__ENCODED_OK(er);
}

#endif  /* !defined(ASN_DISABLE_PER_SUPPORT) */

#if !defined(ASN_DISABLE_JER_SUPPORT)

/*
 * JER: the one JSON value of the component (X.697 41). A component is given
 * exactly its value; a PDU of its own may be followed by white space.
 */
asn_dec_rval_t
OPEN_TYPE_value_decode_jer(const asn_codec_ctx_t *opt_codec_ctx,
                           const asn_TYPE_descriptor_t *td,
                           const asn_jer_constraints_t *constraints,
                           void **sptr, const void *buf_ptr, size_t size) {
	const char *p = (const char *)buf_ptr;
	asn_dec_rval_t rv = {RC_FAIL, 0};
	size_t vs = 0, ve = 0;
	int ret = jer_value_span(buf_ptr, size, &vs, &ve);

	if(ret == 0) {
		/* a number or a literal may end with the data */
		vs = jer_whitespace_span(p, size);
		if(vs == size || p[vs] == '{' || p[vs] == '[' || p[vs] == '"') {
			rv.code = RC_WMORE;
			return rv;
		}
	}
	if(ret < 0) return rv;
	if(ret == 1) size = ve + jer_whitespace_span(p + ve, size - ve);
	if(OPEN_TYPE_raw_decode_jer(opt_codec_ctx, td, constraints, sptr,
	                            p + vs, size - vs).code != RC_OK)
		return rv;
	rv.code = RC_OK;
	rv.consumed = size;
	return rv;
}

#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */

asn_TYPE_operation_t asn_OP_OPEN_TYPE_value = {
	OPEN_TYPE_raw_free,
	OPEN_TYPE_value_print,
	OPEN_TYPE_raw_compare,
	OPEN_TYPE_value_decode_ber,
	OPEN_TYPE_value_encode_der,
	OPEN_TYPE_value_decode_xer,
	OPEN_TYPE_value_encode_xer,
#if !defined(ASN_DISABLE_OER_SUPPORT)
	OPEN_TYPE_value_decode_oer,
	OPEN_TYPE_value_encode_oer,
#else
	0,
	0,
#endif  /* !defined(ASN_DISABLE_OER_SUPPORT) */
#if !defined(ASN_DISABLE_PER_SUPPORT)
	OPEN_TYPE_value_decode_uper,
	OPEN_TYPE_value_encode_uper,
	OPEN_TYPE_value_decode_aper,
	OPEN_TYPE_value_encode_aper,
#else
	0, 0, 0, 0,
#endif  /* !defined(ASN_DISABLE_PER_SUPPORT) */
	0,	/* No random fill: there is no type to fill */
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	OPEN_TYPE_value_decode_jer,
	OPEN_TYPE_raw_encode_jer
#else
	0,
	0
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
};

asn_TYPE_descriptor_t asn_DEF_OPEN_TYPE_value = {
	"OPEN_TYPE",	/* X.681 14.11 */
	"OPEN_TYPE",
	&asn_OP_OPEN_TYPE_value,
	0, 0, 0, 0,	/* No tags: the value is not a type of its own */
	{ 0, 0, OPEN_TYPE_value_constraint, 0, 0, 0 },
	0, 0,	/* No members */
	0	/* No specifics */
};

/*
 * As ANY_fromType() and ANY_to_type(), in the rules asked for.
 */
static int
raw_codec_of(enum asn_transfer_syntax syntax) {
	switch(syntax) {
	case ATS_BER:
	case ATS_DER:
	case ATS_CER:
		return OPEN_TYPE_RAW_BER;
	case ATS_BASIC_OER:
	case ATS_CANONICAL_OER:
		return OPEN_TYPE_RAW_OER;
	case ATS_UNALIGNED_BASIC_PER:
	case ATS_UNALIGNED_CANONICAL_PER:
		return OPEN_TYPE_RAW_UPER;
	case ATS_ALIGNED_BASIC_PER:
	case ATS_ALIGNED_CANONICAL_PER:
		return OPEN_TYPE_RAW_APER;
	case ATS_BASIC_XER:
	case ATS_CANONICAL_XER:
		return OPEN_TYPE_RAW_XER;
	case ATS_JER:
	case ATS_JER_MINIFIED:
		return OPEN_TYPE_RAW_JER;
	default:
		return OPEN_TYPE_RAW_NONE;
	}
}

int
OPEN_TYPE_raw_fromType(OPEN_TYPE_raw_t *st, enum asn_transfer_syntax syntax,
                       const asn_TYPE_descriptor_t *td, const void *sptr) {
	asn_encode_to_new_buffer_result_t res;
	int codec = raw_codec_of(syntax);
	size_t size;

	if(!st || !td || !sptr || codec == OPEN_TYPE_RAW_NONE) {
		errno = EINVAL;
		return -1;
	}
	res = asn_encode_to_new_buffer(0, syntax, td, sptr);
	if(!res.buffer || res.result.encoded < 0) {
		FREEMEM(res.buffer);
		return -1;
	}
	size = res.result.encoded;
	/* the new line after a document is no part of the value */
	while((codec == OPEN_TYPE_RAW_XER || codec == OPEN_TYPE_RAW_JER) && size
	      && ((char *)res.buffer)[size - 1] == '\n')
		size--;
	FREEMEM(st->raw.buf);
	st->raw.buf = (uint8_t *)res.buffer;
	st->raw.size = size;
	st->codec = codec;
	return 0;
}

int
OPEN_TYPE_raw_toType(const OPEN_TYPE_raw_t *st,
                     const asn_TYPE_descriptor_t *td, void **struct_ptr) {
	enum asn_transfer_syntax syntax;
	asn_dec_rval_t rval;
	void *newst = 0;

	if(!st || !td || !struct_ptr) {
		errno = EINVAL;
		return -1;
	}
	switch(st->codec) {
	case OPEN_TYPE_RAW_BER:  syntax = ATS_BER; break;
	case OPEN_TYPE_RAW_OER:  syntax = ATS_BASIC_OER; break;
	case OPEN_TYPE_RAW_UPER: syntax = ATS_UNALIGNED_BASIC_PER; break;
	case OPEN_TYPE_RAW_APER: syntax = ATS_ALIGNED_BASIC_PER; break;
	case OPEN_TYPE_RAW_XER:  syntax = ATS_BASIC_XER; break;
	case OPEN_TYPE_RAW_JER:  syntax = ATS_JER; break;
	default:
		errno = EINVAL;
		return -1;
	}
	if(value_is_hex(st)) {
		errno = EINVAL;	/* which rules made the octets is not known */
		return -1;
	}
	rval = asn_decode(0, syntax, td, &newst, st->raw.buf, st->raw.size);
	if(rval.code != RC_OK) {
		ASN_STRUCT_FREE(*td, newst);
		return -1;
	}
	*struct_ptr = newst;
	return 0;
}

int
OPEN_TYPE_value_is(const void *sptr, const asn_TYPE_descriptor_t *td,
                   asn_constr_check_f *check, const char *xer,
                   size_t xer_size, int later) {
	const OPEN_TYPE_raw_t *st = (const OPEN_TYPE_raw_t *)sptr;
	enum asn_transfer_syntax syntax;
	const uint8_t *buf, *end;
	asn_value_octets_t der = {0, 0, 0};
	uint8_t *xml = 0;
	asn_dec_rval_t rv;
	size_t size;
	void *value = 0;
	int ret = 0;

	if(!st || !st->raw.buf || !st->raw.size || value_is_hex(st)) return 1;
	buf = st->raw.buf;
	size = st->raw.size;
	switch(st->codec) {
	case OPEN_TYPE_RAW_BER:  syntax = ATS_BER; break;
#if !defined(ASN_DISABLE_XER_SUPPORT)
	case OPEN_TYPE_RAW_XER: {
		/* the element is named after the type of the value: the
		 * content is decoded, whatever the name */
		size_t n = strlen(td->xml_tag);
		const uint8_t *open, *close;
		int empty;

		end = buf + size;
		open = (const uint8_t *)memchr(buf, '<', size);
		if(!open) return 1;
		open = (const uint8_t *)memchr(open, '>', end - open);
		if(!open) return 1;
		empty = open[-1] == '/';
		for(close = end; close > open + 1 && close[-1] != '<'; close--);
		if(!empty && close <= open + 1) return 1;
		size = empty ? 0 : (size_t)(close - 1 - (open + 1));
		xml = (uint8_t *)MALLOC(size + 2 * n + 6);
		if(!xml) return 1;
		xml[0] = '<';
		memcpy(xml + 1, td->xml_tag, n);
		xml[n + 1] = '>';
		memcpy(xml + n + 2, open + 1, size);
		memcpy(xml + n + 2 + size, "</", 2);
		memcpy(xml + n + 4 + size, td->xml_tag, n);
		xml[2 * n + 4 + size] = '>';
		buf = xml;
		size += 2 * n + 5;
		syntax = ATS_BASIC_XER;
		break;
	}
#endif
#if !defined(ASN_DISABLE_JER_SUPPORT)
	case OPEN_TYPE_RAW_JER:
		syntax = ATS_JER;
		while(size && isspace(buf[size - 1])) size--;
		break;
#endif
	default:
		return 1;
	}

	rv = asn_decode(0, syntax, td, &value, buf, size);
	if(rv.code != RC_OK || (syntax != ATS_BASIC_XER && rv.consumed != size)) {
		ret = later && syntax != ATS_BER;
	} else if(asn_check_constraints(td, value, 0, 0) == 0
	          && (!check || check(td, value, 0, 0) == 0)) {
		ret = !xer || asn_single_value(td, value, &der, xer, xer_size);
		asn_value_octets_free(&der);
	}
	ASN_STRUCT_FREE(*td, value);
	FREEMEM(xml);
	return ret != 0;
}
