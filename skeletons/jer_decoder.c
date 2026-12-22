/*
 * Copyright (c) 2004-2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <asn_application.h>

#if !defined(ASN_DISABLE_JER_SUPPORT)

#include <errno.h>
#include <jer_decoder.h>
#include <jer_support.h>		/* JER/JSON parsing support */


/*
 * Decode the jer encoding of a given type.
 */
asn_dec_rval_t
jer_decode(const asn_codec_ctx_t *opt_codec_ctx,
           const asn_TYPE_descriptor_t *td, void **struct_ptr,
           const void *buffer, size_t size) {
    asn_codec_ctx_t s_codec_ctx;

	/*
	 * Stack checker requires that the codec context
	 * must be allocated on the stack.
	 */
	if(opt_codec_ctx) {
		if(opt_codec_ctx->max_stack_size) {
			s_codec_ctx = *opt_codec_ctx;
			opt_codec_ctx = &s_codec_ctx;
		}
	} else {
		/* If context is not given, be security-conscious anyway */
		memset(&s_codec_ctx, 0, sizeof(s_codec_ctx));
		s_codec_ctx.max_stack_size = ASN__DEFAULT_STACK_MAX;
		opt_codec_ctx = &s_codec_ctx;
	}

	if(!td->op->jer_decoder) {
		errno = ENOENT;	/* JER is not defined for this type. */
		ASN__DECODE_FAILED;
	}

	/*
	 * Invoke type-specific decoder.
	 */
    return td->op->jer_decoder(opt_codec_ctx, td, 0, struct_ptr, buffer, size);
}



struct jer__cb_arg {
	pjson_chunk_type_e	chunk_type;
	size_t			chunk_size;
	const void		*chunk_buf;
	int callback_not_invoked;
};

static int
jer__token_cb(pjson_chunk_type_e type, const void *_chunk_data, size_t _chunk_size, void *key) {
	struct jer__cb_arg *arg = (struct jer__cb_arg *)key;
	arg->chunk_type = type;
	arg->chunk_size = _chunk_size;
	arg->chunk_buf = _chunk_data;
	arg->callback_not_invoked = 0;
	return -1;	/* Terminate the JSON parsing */
}

/*
 * Fetch the next token from the JER/JSON stream.
 */
ssize_t
jer_next_token(int *stateContext, const void *buffer, size_t size, pjer_chunk_type_e *ch_type) {
	struct jer__cb_arg arg;
	int new_stateContext = *stateContext;
	ssize_t ret;

	arg.callback_not_invoked = 1;
	ret = pjson_parse(&new_stateContext, buffer, size, jer__token_cb, &arg);
	if(ret < 0) return -1;
	if(arg.callback_not_invoked) {
		assert(ret == 0);	/* No data was consumed */
        *ch_type = PJER_WMORE;
		return 0;		/* Try again with more data */
	} else {
		if(arg.chunk_size == 0
		|| arg.chunk_size > size
		|| arg.chunk_buf != buffer)
			return -1;
	}

	/*
	 * Translate the JSON chunk types into more convenient ones.
	 */
	switch(arg.chunk_type) {
	case PJSON_TEXT:
		*ch_type = PJER_TEXT;
		break;
	case PJSON_KEY:
		*ch_type = PJER_WMORE;
        break;
    case PJSON_DLM:
        *ch_type = PJER_DLM;
        break;
	case PJSON_KEY_END:
		*ch_type = PJER_KEY;
        break;
	case PJSON_VALUE_END:
		*ch_type = PJER_VALUE;
        break;
    default:
		return 0;	/* Want more */
	}

	*stateContext = new_stateContext;
	return arg.chunk_size;
}

#define LCBRAC  0x7b    /* '{' */
#define RCBRAC  0x7d    /* '}' */
#define	CQUOTE	0x22	/* '"' */
#define	CCOMMA	0x2c	/* ',' */
#define	LSBRAC	0x5b	/* '[' */
#define	RSBRAC	0x5d	/* ']' */

jer_check_sym_e
jer_check_sym(const void *buf_ptr, int size, const char *need_key) {
	const char *buf = (const char *)buf_ptr;
	const char *end;

    if(!need_key) { /* expected data end */
        switch(buf[size-1]) {
        case LCBRAC:
            return JCK_OSTART;
        case RCBRAC:
            return JCK_OEND;
        case LSBRAC:
            return JCK_ASTART;
        case RSBRAC:
            return JCK_AEND;
        case CCOMMA:
            return JCK_COMMA;
        default:
            return JCK_UNKNOWN;
        }
    } 

	if(size < 2 || 
            (buf[0] != CQUOTE || buf[size-1] != CQUOTE)) {
		if(size >= 2)
			ASN_DEBUG("Broken JSON key: \"%c...%c\"",
			buf[0], buf[size - 1]);
		return JCK_BROKEN;
	}

    buf++;		/* advance past first quote */
    size -= 2;	/* strip quotes */

	/*
	 * Determine the key name.
	 */
	for(end = buf + size; buf < end; buf++, need_key++) {
		int b = *buf, n = *need_key;
		if(b != n) {
			if(n == 0) {
				switch(b) {
				case 0x09: case 0x0a: case 0x0c: case 0x0d:
				case 0x20:
					/* "abc def": accept whitespace */
					return JCK_KEY;
				}
			}
			return JCK_UNKNOWN;
		}
		if(b == 0)
			return JCK_BROKEN;	/* Embedded 0 in buf?! */
	}
	if(*need_key)
		return JCK_UNKNOWN;

	return JCK_KEY;
}


#undef	ADVANCE
#define	ADVANCE(num_bytes)	do {				\
		size_t num = (num_bytes);			\
		buf_ptr = ((const char *)buf_ptr) + num;	\
		size -= num;					\
		consumed_myself += num;				\
	} while(0)

#undef	RETURN
#define	RETURN(_code)	do {					\
		rval.code = _code;				\
		rval.consumed = consumed_myself;		\
		if(rval.code != RC_OK)				\
			ASN_DEBUG("Failed with %d", rval.code);	\
		return rval;					\
	} while(0)

#define	JER_GOT_BODY(chunk_buf, chunk_size, size)	do {	\
		ssize_t converted_size = body_receiver		\
			(struct_key, chunk_buf, chunk_size,	\
				(size_t)chunk_size <= size);	\
		if(converted_size == -1) RETURN(RC_FAIL);	\
		if(converted_size == 0				\
			&& size == (size_t)chunk_size)		\
			RETURN(RC_WMORE);			\
		chunk_size = converted_size;			\
	} while(0)
#define	JER_GOT_EMPTY()	do {					\
	if(body_receiver(struct_key, 0, 0, size > 0) == -1)	\
			RETURN(RC_FAIL);			\
	} while(0)

/*
 * Generalized function for decoding the primitive values.
 */
asn_dec_rval_t
jer_decode_general(const asn_codec_ctx_t *opt_codec_ctx,
	asn_struct_ctx_t *ctx,	/* Type decoder context */
	void *struct_key,
	const void *buf_ptr, size_t size,
	int (*opt_unexpected_key_decoder)
		(void *struct_key, const void *chunk_buf, size_t chunk_size),
	ssize_t (*body_receiver)
		(void *struct_key, const void *chunk_buf, size_t chunk_size,
			int have_more)
	) {

	asn_dec_rval_t rval;
	ssize_t consumed_myself = 0;

	(void)opt_codec_ctx;
    (void)opt_unexpected_key_decoder;

	/*
	 * Phases of jer/JSON processing:
	 * Phase 0: Check that the opening key matches our expectations.
	 * Phase 1: Processing body and reacting on closing token.
	 */
	if(ctx->phase > 1) RETURN(RC_FAIL);
	for(;;) {
		pjer_chunk_type_e ch_type;	/* jer chunk type */
		ssize_t ch_size;		/* Chunk size */

		/*
		 * Get the next part of the JSON stream.
		 */
		ch_size = jer_next_token(&ctx->context, buf_ptr, size,
			&ch_type);
		if(ch_size == -1) {
            RETURN(RC_FAIL);
        } else {
			switch(ch_type) {
			case PJER_WMORE:
                RETURN(RC_WMORE);
			case PJER_TEXT:
                ADVANCE(ch_size);
				continue;
			case PJER_VALUE:
				JER_GOT_BODY(buf_ptr, ch_size, size);
				ADVANCE(ch_size);
                ADVANCE(jer_whitespace_span(buf_ptr, size)); /* skip whitespace */
                ch_size = 1;
            case PJER_KEY:
            case PJER_DLM:
                break;	/* Check the rest down there */
			}
		}

        if(consumed_myself == 0)
            RETURN(RC_FAIL);

        ctx->phase = 2;	/* Phase out */
        RETURN(RC_OK);

		break;	/* Dark and mysterious things have just happened */
	}

	RETURN(RC_FAIL);
}


size_t
jer_whitespace_span(const void *chunk_buf, size_t chunk_size) {
	const char *p = (const char *)chunk_buf;
	const char *pend = (p == NULL)? NULL : p + chunk_size;

	for(; p < pend; p++) {
		switch(*p) {
		/* X.693, #8.1.4
		 * HORISONTAL TAB (9)
		 * LINE FEED (10) 
		 * CARRIAGE RETURN (13) 
		 * SPACE (32)
		 */
		case 0x09: case 0x0a: case 0x0d: case 0x20:
			continue;
		default:
			break;
		}
		break;
	}
	return (p - (const char *)chunk_buf);
}


int
jer_string_span(const void *buf, size_t size, const char **content,
                size_t *content_size) {
	const char *p = (const char *)buf;
	const char *end = p + size;
	const char *start;

	if(!buf) return -1;
	p += jer_whitespace_span(p, size);
	if(p >= end || *p != '"') return -1;
	start = ++p;
	for(; p < end; p++) {
		int ch = *(const unsigned char *)p;
		if(ch == '\\') {
			if(++p >= end) return -1;	/* Dangling backslash */
		} else if(ch == '"') {
			break;
		} else if(ch < 0x20) {
			return -1;	/* Raw control character */
		}
	}
	if(p >= end) return -1;	/* Unterminated */
	*content = start;
	*content_size = (size_t)(p - start);
	p++;
	if(jer_whitespace_span(p, (size_t)(end - p)) != (size_t)(end - p))
		return -1;	/* Garbage after the string */
	return 0;
}

static int
jer__hex4(const char *p, uint32_t *val) {
	uint32_t v = 0;
	int i;
	for(i = 0; i < 4; i++) {
		int ch = *(const unsigned char *)(p + i);
		if(ch >= '0' && ch <= '9') v = v * 16 + (ch - '0');
		else if(ch >= 'a' && ch <= 'f') v = v * 16 + (ch - 'a' + 10);
		else if(ch >= 'A' && ch <= 'F') v = v * 16 + (ch - 'A' + 10);
		else return -1;
	}
	*val = v;
	return 0;
}

static uint8_t *
jer__put_utf8(uint8_t *d, uint32_t v) {
	if(v < 0x80) {
		*d++ = (uint8_t)v;
	} else if(v < 0x800) {
		*d++ = (uint8_t)(0xc0 | (v >> 6));
		*d++ = (uint8_t)(0x80 | (v & 0x3f));
	} else if(v < 0x10000) {
		*d++ = (uint8_t)(0xe0 | (v >> 12));
		*d++ = (uint8_t)(0x80 | ((v >> 6) & 0x3f));
		*d++ = (uint8_t)(0x80 | (v & 0x3f));
	} else {
		*d++ = (uint8_t)(0xf0 | (v >> 18));
		*d++ = (uint8_t)(0x80 | ((v >> 12) & 0x3f));
		*d++ = (uint8_t)(0x80 | ((v >> 6) & 0x3f));
		*d++ = (uint8_t)(0x80 | (v & 0x3f));
	}
	return d;
}

int
jer_unescape(const char *content, size_t n, enum jer_unescape_mode_e mode,
             uint8_t **out, size_t *out_size) {
	const char *p = content;
	const char *end = content + n;
	uint8_t *buf, *d;

	/* No escape or UTF-8 sequence is longer than its source text. */
	buf = (uint8_t *)MALLOC(n + 1);
	if(!buf) return -1;
	d = buf;

	while(p < end) {
		int ch = *(const unsigned char *)p;
		if(ch != '\\') {
			*d++ = (uint8_t)ch;
			p++;
			continue;
		}
		if(end - p < 2) goto fail;
		switch(p[1]) {
		case '"': *d++ = '"'; p += 2; break;
		case '\\': *d++ = '\\'; p += 2; break;
		case '/': *d++ = '/'; p += 2; break;
		case 'b': *d++ = 0x08; p += 2; break;
		case 'f': *d++ = 0x0c; p += 2; break;
		case 'n': *d++ = 0x0a; p += 2; break;
		case 'r': *d++ = 0x0d; p += 2; break;
		case 't': *d++ = 0x09; p += 2; break;
		case 'u': {
			uint32_t v, lo;
			if(end - p < 6 || jer__hex4(p + 2, &v)) goto fail;
			p += 6;
			if(v >= 0xd800 && v <= 0xdbff) {
				if(end - p < 6 || p[0] != '\\' || p[1] != 'u'
				   || jer__hex4(p + 2, &lo)
				   || lo < 0xdc00 || lo > 0xdfff)
					goto fail;
				v = 0x10000 + ((v - 0xd800) << 10) + (lo - 0xdc00);
				p += 6;
			} else if(v >= 0xdc00 && v <= 0xdfff) {
				goto fail;	/* Lone low surrogate */
			}
			d = jer__put_utf8(d, v);
			break;
		}
		default:
			goto fail;	/* Not a JSON escape */
		}
	}
	*d = 0;

	if(mode == JER_UNESC_LATIN1) {
		/* Narrow the UTF-8 text in place: each character <= U+00FF. */
		const uint8_t *s = buf;
		uint8_t *t = buf;
		while(s < d) {
			if(*s < 0x80) {
				*t++ = *s++;
			} else if((*s & 0xfe) == 0xc2 && s + 1 < d
			          && (s[1] & 0xc0) == 0x80) {
				*t++ = (uint8_t)(((s[0] & 0x03) << 6) | (s[1] & 0x3f));
				s += 2;
			} else {
				goto fail;	/* Beyond U+00FF or malformed */
			}
		}
		*t = 0;
		d = t;
	}

	*out = buf;
	*out_size = (size_t)(d - buf);
	return 0;
fail:
	FREEMEM(buf);
	return -1;
}

#define JER__SCALAR_CHAR(c)                                              \
    (((c) >= '0' && (c) <= '9') || ((c) >= 'a' && (c) <= 'z')          \
     || ((c) >= 'A' && (c) <= 'Z') || (c) == '-' || (c) == '+'         \
     || (c) == '.')

static int
jer__value_span(const void *buf, size_t size, size_t *vstart, size_t *vend,
                int match_delimiters) {
	const char *base = (const char *)buf;
	const char *p, *end = base ? base + size : base;    /* no NULL + 0 */
	const char *start;

	if(!buf) return 0;
	p = base + jer_whitespace_span(base, size);
	if(p >= end) return 0;
	start = p;

	if(*p == '"') {
		for(p++; p < end; p++) {
			int ch = *(const unsigned char *)p;
			if(ch == '\\') {
				if(++p >= end) return 0;
			} else if(ch == '"') {
				break;
			} else if(ch < 0x20) {
				return -1;
			}
		}
		if(p >= end) return 0;
		p++;
	} else if(*p == '{' || *p == '[') {
		char close[JER_MAX_NESTING];
		size_t depth = 0;
		int in_string = 0;
		for(; p < end; p++) {
			int ch = *(const unsigned char *)p;
			if(in_string) {
				if(ch == '\\') {
					if(++p >= end) return 0;
				} else if(ch == '"') {
					in_string = 0;
				} else if(ch < 0x20) {
					return -1;
				}
				continue;
			}
			if(ch == '"') in_string = 1;
			else if(ch == '{' || ch == '[') {
				if(depth == JER_MAX_NESTING) return -1;
				if(match_delimiters) close[depth] = ch == '{' ? '}' : ']';
				depth++;
			}
			else if(ch == '}' || ch == ']') {
				if(match_delimiters && close[depth - 1] != ch) return -1;
				if(--depth == 0) break;
			}
		}
		if(p >= end) return 0;
		p++;
	} else {
		for(; p < end && JER__SCALAR_CHAR(*(const unsigned char *)p); p++)
			;
		if(p == start) return -1;
		if(p >= end) return 0;	/* May continue in the next chunk */
	}

	*vstart = (size_t)(start - base);
	*vend = (size_t)(p - base);
	return 1;
}

int
jer_value_span(const void *buf, size_t size, size_t *vstart, size_t *vend) {
	return jer__value_span(buf, size, vstart, vend, 0);
}

static int
jer__open(jer_cursor_t *c, const void *buf, size_t size, char open) {
	size_t vs, ve;

	if(jer_value_span(buf, size, &vs, &ve) != 1) return -1;
	if(((const char *)buf)[vs] != open) return -1;
	c->p = (const char *)buf + vs + 1;
	c->end = (const char *)buf + ve;
	c->first = 1;
	return 0;
}

int
jer_object_open(jer_cursor_t *c, const void *buf, size_t size) {
	return jer__open(c, buf, size, '{');
}

int
jer_array_open(jer_cursor_t *c, const void *buf, size_t size) {
	return jer__open(c, buf, size, '[');
}

/* The value at the cursor, exactly delimited. */
static int
jer__cursor_value(jer_cursor_t *c, const char **val, size_t *val_size) {
	size_t vs, ve;

	if(jer_value_span(c->p, (size_t)(c->end - c->p), &vs, &ve) != 1)
		return -1;
	*val = c->p + vs;
	*val_size = ve - vs;
	c->p += ve;
	return 0;
}

/* Skip whitespace; then the closing bracket, a comma or neither. */
static int
jer__cursor_sep(jer_cursor_t *c, char close) {
	c->p += jer_whitespace_span(c->p, (size_t)(c->end - c->p));
	if(c->p >= c->end) return -1;
	if(*c->p == close) {
		c->p++;
		return 0;	/* The end of the container */
	}
	if(!c->first) {
		if(*c->p != ',') return -1;
		c->p++;
	}
	return 1;
}

int
jer_object_next(jer_cursor_t *c, const char **key, size_t *key_size,
                const char **val, size_t *val_size) {
	int sep = jer__cursor_sep(c, '}');
	if(sep != 1) return sep;
	c->first = 0;

	c->p += jer_whitespace_span(c->p, (size_t)(c->end - c->p));
	if(c->p >= c->end || *c->p != '"') return -1;
	{
		const char *k = ++c->p;
		for(; c->p < c->end; c->p++) {
			int ch = *(const unsigned char *)c->p;
			if(ch == '\\') {
				if(++c->p >= c->end) return -1;
			} else if(ch == '"') {
				break;
			} else if(ch < 0x20) {
				return -1;
			}
		}
		if(c->p >= c->end) return -1;
		*key = k;
		*key_size = (size_t)(c->p - k);
		c->p++;
	}
	c->p += jer_whitespace_span(c->p, (size_t)(c->end - c->p));
	if(c->p >= c->end || *c->p != ':') return -1;
	c->p++;
	if(jer__cursor_value(c, val, val_size)) return -1;
	return 1;
}

int
jer_array_next(jer_cursor_t *c, const char **val, size_t *val_size) {
	int sep = jer__cursor_sep(c, ']');
	if(sep != 1) return sep;
	c->first = 0;
	if(jer__cursor_value(c, val, val_size)) return -1;
	return 1;
}

int
jer_key_equals(const char *key, size_t key_size, const char *name) {
	size_t nlen = strlen(name);

	if(!memchr(key, '\\', key_size))
		return key_size == nlen && memcmp(key, name, nlen) == 0;
	{
		uint8_t *un = 0;
		size_t un_size = 0;
		int equal;
		if(jer_unescape(key, key_size, JER_UNESC_UTF8, &un, &un_size))
			return 0;
		equal = (un_size == nlen && memcmp(un, name, nlen) == 0);
		FREEMEM(un);
		return equal;
	}
}

static const char *
jer__digits(const char *p, const char *end) {
	while(p < end && *p >= '0' && *p <= '9') p++;
	return p;
}

static int
jer__valid_scalar(const char *p, const char *end) {
	size_t n = (size_t)(end - p);
	if((n == 4 && (!memcmp(p, "true", 4) || !memcmp(p, "null", 4)))
	   || (n == 5 && !memcmp(p, "false", 5))) return 1;
	if(p < end && *p == '-') p++;
	if(p == end || *p < '0' || *p > '9') return 0;
	p = *p == '0' ? p + 1 : jer__digits(p, end);
	if(p < end && *p == '.') {
		const char *digits = p + 1;
		p = jer__digits(digits, end);
		if(p == digits) return 0;
	}
	if(p < end && (*p == 'e' || *p == 'E')) {
		const char *digits = p + 1;
		if(digits < end && (*digits == '-' || *digits == '+')) digits++;
		p = jer__digits(digits, end);
		if(p == digits) return 0;
	}
	return p == end;
}

static int
jer__valid_string(const char *p, size_t n) {
	uint8_t *text;
	size_t size;
	if(jer_unescape(p, n, JER_UNESC_UTF8, &text, &size)) return 0;
	/* Check UTF-8 as well as the JSON escapes. */
	for(size_t i = 0; i < size;) {
		unsigned lead = text[i++];
		size_t rest;
		if(lead < 0x80) continue;
		if(lead < 0xc2 || lead > 0xf4) goto invalid;
		rest = lead < 0xe0 ? 1 : lead < 0xf0 ? 2 : 3;
		if(size - i < rest) goto invalid;
		if((lead == 0xe0 && text[i] < 0xa0)
		   || (lead == 0xed && text[i] >= 0xa0)
		   || (lead == 0xf0 && text[i] < 0x90)
		   || (lead == 0xf4 && text[i] >= 0x90)) goto invalid;
		while(rest) {
			if((text[i++] & 0xc0) != 0x80) goto invalid;
			rest--;
		}
	}
	FREEMEM(text);
	return 1;
invalid:
	FREEMEM(text);
	return 0;
}

/* Validate the opaque value's JSON syntax without interpreting its ASN.1 type. */
static const char *
jer__validate_value(const char *p, const char *end, unsigned depth) {
	size_t start, finish;
	p += jer_whitespace_span(p, (size_t)(end - p));
	if(p == end) return NULL;
	if(*p == '{' || *p == '[') {
		int object = *p == '{';
		char close = object ? '}' : ']';
		if(depth >= JER_MAX_NESTING) return NULL;
		p++;
		p += jer_whitespace_span(p, (size_t)(end - p));
		if(p < end && *p == close) return p + 1;
		for(;;) {
			if(object) {
				p += jer_whitespace_span(p, (size_t)(end - p));
				if(p == end || *p != '"'
				   || jer_value_span(p, (size_t)(end - p),
				                     &start, &finish) != 1
				   || !jer__valid_string(p + 1, finish - 2))
					return NULL;
				p += finish;
				p += jer_whitespace_span(p, (size_t)(end - p));
				if(p == end || *p++ != ':') return NULL;
			}
			p = jer__validate_value(p, end, depth + 1);
			if(!p) return NULL;
			p += jer_whitespace_span(p, (size_t)(end - p));
			if(p == end) return NULL;
			if(*p == close) return p + 1;
			if(*p++ != ',') return NULL;
		}
	}
	if(jer_value_span(p, (size_t)(end - p), &start, &finish) != 1)
		return NULL;
	if(*p == '"') {
		if(!jer__valid_string(p + 1, finish - 2)) return NULL;
	} else if(!jer__valid_scalar(p, p + finish)) {
		return NULL;
	}
	return p + finish;
}

int
jer_containing_span(const void *buf, size_t size, const char **value,
                    size_t *value_size, size_t *consumed) {
	const char *key, *extra_key, *extra_value;
	size_t start, finish, key_size, extra_key_size, extra_value_size;
	jer_cursor_t cursor;
	int r = jer__value_span(buf, size, &start, &finish, 1);
	if(r != 1) return r;
	/* The first span already found the bounds of the complete object. */
	if(((const char *)buf)[start] != '{') return -1;
	cursor.p = (const char *)buf + start + 1;
	cursor.end = (const char *)buf + finish;
	cursor.first = 1;
	if(jer_object_next(&cursor, &key, &key_size, value, value_size) != 1)
		return -1;
	if(!jer_key_equals(key, key_size, "containing")) return 2;
	if(jer__validate_value(*value, cursor.end, 1) != *value + *value_size
	   || jer_object_next(&cursor, &extra_key, &extra_key_size,
	                      &extra_value, &extra_value_size) != 0)
		return -1;
	*consumed = finish;
	return 1;
}

/*
 * This is a vastly simplified, non-validating JSON tree skipper. [TODO]
 */
int
jer_skip_unknown(jer_check_sym_e scv, ber_tlv_len_t *depth) {
	assert(*depth > 0);
	switch(scv) {
	case JCK_KEY:
		++(*depth);
		return 0;
	case JCK_COMMA:
	case JCK_OEND:
	case JCK_UNKNOWN:
		if(--(*depth) == 0)
			return (scv == JCK_OEND) ? 2 : 1;
		return 0;
	default:
		return -1;
	}
}

#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
