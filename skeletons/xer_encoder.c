/*-
 * Copyright (c) 2003, 2004 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <stdio.h>
#include <errno.h>

/*
 * CANONICAL-XER: the ">" of a start tag waits for the first content octet,
 * so that an element which turns out to be empty is written "<name/>"
 * (X.693 9.1.4). One of these serves all the elements nested in each other:
 * any octet written inside an element is written after its ">".
 */
struct xer_start_tag {
    asn_app_consume_bytes_f *cb; /* The caller's */
    void *app_key;
    int is_open; /* The ">" is still to be written */
};

static int
xer__start_tag_cb(const void *buffer, size_t size, void *app_key) {
    struct xer_start_tag *tag = app_key;

    if(tag->is_open && size) {
        if(tag->cb(">", 1, tag->app_key) < 0) return -1;
        tag->is_open = 0;
    }

    return tag->cb(buffer, size, tag->app_key);
}

/*
 * Write the element "name" around the encoding of (cptr) as (ctd).
 * (td) and (sptr) are reported if a tag cannot be written.
 */
asn_enc_rval_t
xer_encode_element(const asn_TYPE_descriptor_t *td, const void *sptr,
                   const char *name, const asn_TYPE_descriptor_t *ctd,
                   const void *cptr, int ilevel,
                   enum xer_encoder_flags_e flags, asn_app_consume_bytes_f *cb,
                   void *app_key) {
    asn_enc_rval_t er = {0, 0, 0};
    asn_enc_rval_t content;
    struct xer_start_tag own_tag = {0, 0, 0};
    struct xer_start_tag *tag = 0; /* Stays 0 in BASIC-XER */
    size_t len = strlen(name);

    if(flags & XER_F_CANONICAL) {
        if(cb == xer__start_tag_cb) {
            tag = app_key;
        } else {
            own_tag.cb = cb;
            own_tag.app_key = app_key;
            tag = &own_tag;
            cb = xer__start_tag_cb;
            app_key = tag;
        }
    }

    ASN__CALLBACK2("<", 1, name, len);
    if(tag) {
        tag->is_open = 1;
    } else {
        ASN__CALLBACK(">", 1);
    }

    content = ctd->op->xer_encoder(ctd, cptr, ilevel, flags, cb, app_key);
    if(content.encoded == -1) return content;
    er.encoded += content.encoded;

    if(tag && tag->is_open) {
        tag->is_open = 0;
        ASN__CALLBACK("/>", 2);
    } else {
        if(tag) er.encoded++; /* The ">" written before the content */
        ASN__CALLBACK3("</", 2, name, len, ">", 1);
    }

    ASN__ENCODED_OK(er);
cb_failed:
    ASN__ENCODE_FAILED;
}

/*
 * The XER encoder of any type. May be invoked by the application.
 */
asn_enc_rval_t
xer_encode(const asn_TYPE_descriptor_t *td, const void *sptr,
           enum xer_encoder_flags_e xer_flags, asn_app_consume_bytes_f *cb,
           void *app_key) {
    asn_enc_rval_t er = {0, 0, 0};

    if(!td || !sptr) goto cb_failed;

    er = xer_encode_element(td, sptr, td->xml_tag, td, sptr, 1, xer_flags, cb,
                            app_key);
    if(er.encoded == -1) return er;

    if(!(xer_flags & XER_F_CANONICAL)) ASN__CALLBACK("\n", 1);

    ASN__ENCODED_OK(er);
cb_failed:
    ASN__ENCODE_FAILED;
}

/*
 * This is a helper function for xer_fprint, which directs all incoming data
 * into the provided file descriptor.
 */
static int
xer__print2fp(const void *buffer, size_t size, void *app_key) {
	FILE *stream = (FILE *)app_key;

	if(fwrite(buffer, 1, size, stream) != size)
		return -1;

	return 0;
}

int
xer_fprint(FILE *stream, const asn_TYPE_descriptor_t *td, const void *sptr) {
	asn_enc_rval_t er = {0,0,0};

	if(!stream) stream = stdout;
	if(!td || !sptr)
		return -1;

	er = xer_encode(td, sptr, XER_F_BASIC, xer__print2fp, stream);
	if(er.encoded == -1)
		return -1;

	return fflush(stream);
}

struct xer_buffer {
    char *buffer;
    size_t buffer_size;
    size_t allocated_size;
};

static int
xer__buffer_append(const void *buffer, size_t size, void *app_key) {
    struct xer_buffer *xb = app_key;

    while(xb->buffer_size + size + 1 > xb->allocated_size) {
        size_t new_size = 2 * (xb->allocated_size ? xb->allocated_size : 64);
        char *new_buf = MALLOC(new_size);
        if(!new_buf) return -1;
        if (xb->buffer) {
            memcpy(new_buf, xb->buffer, xb->buffer_size);
        }
        FREEMEM(xb->buffer);
        xb->buffer = new_buf;
        xb->allocated_size = new_size;
    }

    if(size) memcpy(xb->buffer + xb->buffer_size, buffer, size);
    xb->buffer_size += size;
    xb->buffer[xb->buffer_size] = '\0';
    return 0;
}

/*
 * The work of xer_equivalent(), which owns the buffers and the structure
 * decoded into sptr.
 */
static enum xer_equivalence_e
xer__equivalent(const struct asn_TYPE_descriptor_s *td, const void *struct1,
                const void *struct2, FILE *opt_debug_stream,
                struct xer_buffer *xb1, struct xer_buffer *xb2,
                struct xer_buffer *xb3, void **sptr) {
    asn_enc_rval_t e1, e2;
    asn_dec_rval_t rval;

    e1 = xer_encode(td, struct1, XER_F_BASIC, xer__buffer_append, xb1);
    if(e1.encoded == -1) {
        if(opt_debug_stream) {
            fprintf(stderr, "XER Encoding of %s failed\n", td->name);
        }
        return XEQ_ENCODE1_FAILED;
    }

    e2 = xer_encode(td, struct2, XER_F_BASIC, xer__buffer_append, xb2);
    if(e2.encoded == -1) {
        if(opt_debug_stream) {
            fprintf(stderr, "XER Encoding of %s failed\n", td->name);
        }
        return XEQ_ENCODE1_FAILED;
    }

    if(xb1->buffer_size != xb2->buffer_size
       || memcmp(xb1->buffer, xb2->buffer, xb1->buffer_size) != 0) {
        if(opt_debug_stream) {
            fprintf(opt_debug_stream,
                    "Structures XER-encoded into different byte streams:\n=== "
                    "Structure 1 ===\n%s\n=== Structure 2 ===\n%s\n",
                    xb1->buffer, xb2->buffer);
        }
        return XEQ_DIFFERENT;
    } else {
        if(opt_debug_stream) {
            fprintf(opt_debug_stream,
                    "Both structures encoded into the same XER byte stream "
                    "of size %" ASN_PRI_SIZE ":\n%s",
                    xb1->buffer_size, xb1->buffer);
        }
    }

    rval = xer_decode(NULL, td, sptr, xb1->buffer,
               xb1->buffer_size);
    switch(rval.code) {
    case RC_OK:
        break;
    case RC_WMORE:
        if(opt_debug_stream) {
            fprintf(opt_debug_stream,
                    "Structure %s XER decode unexpectedly requires "
                    "more data:\n%s\n",
                    td->name, xb1->buffer);
        }
        /* Fall through */
    case RC_FAIL:
    default:
        if(opt_debug_stream) {
            fprintf(opt_debug_stream,
                    "Structure %s XER decoding resulted in failure.\n",
                    td->name);
        }
        return XEQ_DECODE_FAILED;
    }

    if(rval.consumed != xb1->buffer_size
       && ((rval.consumed > xb1->buffer_size)
           || xer_whitespace_span(xb1->buffer + rval.consumed,
                                  xb1->buffer_size - rval.consumed)
                  != (xb1->buffer_size - rval.consumed))) {
        if(opt_debug_stream) {
            fprintf(opt_debug_stream,
                    "Round-trip decode of %s required less bytes (%" ASN_PRI_SIZE ") than "
                    "encoded (%" ASN_PRI_SIZE ")\n",
                    td->name, rval.consumed, xb1->buffer_size);
        }
        return XEQ_ROUND_TRIP_FAILED;
    }

    e2 = xer_encode(td, *sptr, XER_F_BASIC, xer__buffer_append, xb3);
    if(e2.encoded == -1) {
        if(opt_debug_stream) {
            fprintf(stderr, "XER Encoding of round-trip decode of %s failed\n",
                    td->name);
        }
        return XEQ_ROUND_TRIP_FAILED;
    }

    if(xb1->buffer_size != xb3->buffer_size
       || memcmp(xb1->buffer, xb3->buffer, xb1->buffer_size) != 0) {
        if(opt_debug_stream) {
            fprintf(opt_debug_stream,
                    "XER Encoding of round-trip decode of %s resulted in "
                    "different byte stream:\n"
                    "=== Original ===\n%s\n"
                    "=== Round-tripped ===\n%s\n",
                    td->name, xb1->buffer, xb3->buffer);
        }
        return XEQ_ROUND_TRIP_FAILED;
    }

	return XEQ_SUCCESS;
}

enum xer_equivalence_e
xer_equivalent(const struct asn_TYPE_descriptor_s *td, const void *struct1,
               const void *struct2, FILE *opt_debug_stream) {
    struct xer_buffer xb1 = {0, 0, 0};
    struct xer_buffer xb2 = {0, 0, 0};
    struct xer_buffer xb3 = {0, 0, 0};
    enum xer_equivalence_e result;
    void *sptr = NULL;

    if(!td || !struct1 || !struct2) {
        if(opt_debug_stream) {
            if(!td) fprintf(opt_debug_stream, "Type descriptor missing\n");
            if(!struct1) fprintf(opt_debug_stream, "Structure 1 missing\n");
            if(!struct2) fprintf(opt_debug_stream, "Structure 2 missing\n");
        }
        return XEQ_FAILURE;
    }

    result = xer__equivalent(td, struct1, struct2, opt_debug_stream, &xb1, &xb2,
                             &xb3, &sptr);
    ASN_STRUCT_FREE(*td, sptr);
    FREEMEM(xb1.buffer);
    FREEMEM(xb2.buffer);
    FREEMEM(xb3.buffer);
    return result;
}

