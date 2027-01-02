/*-
 * Copyright (c) 2003, 2004 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <errno.h>

static ssize_t der_write_TL(ber_tlv_tag_t tag, ber_tlv_len_t len,
	asn_app_consume_bytes_f *cb, void *app_key, int constructed);

struct asn__der_lengths {
    size_t *len;
    size_t count, size, next;
    int redo;         /* a failure is to be found without kept lengths */
    size_t local[16]; /* no allocation for small values */
};

int
asn__der_pass_cb(const void *buffer, size_t size, void *key) {
    asn__der_pass_t *pass = (asn__der_pass_t *)key;

    return pass->cb ? pass->cb(buffer, size, pass->key) : 0;
}

int
asn__der_length(asn__der_pass_t *pass, size_t *slot) {
    struct asn__der_lengths *l;

    if(!pass) return 0;
    l = pass->lengths;

    if(pass->cb) {
        if(l->next >= l->count) return -1;
        *slot = l->len[l->next++];
        return 1;
    }

    if(l->count == l->size) {
        size_t *len;
        len = l->size > ((size_t)-1) / (2 * sizeof(len[0]))
                  ? 0
                  : (size_t *)MALLOC(2 * l->size * sizeof(len[0]));
        if(!len) {
            l->redo = 1;
            return -1;
        }
        memcpy(len, l->len, l->count * sizeof(len[0]));
        if(l->len != l->local) FREEMEM(l->len);
        l->len = len;
        l->size *= 2;
    }
    *slot = l->count++;
    return 0;
}

void
asn__der_keep(asn__der_pass_t *pass, size_t place, size_t length) {
    if(pass && !pass->cb) pass->lengths->len[place] = length;
}

void
asn__der_redo(asn__der_pass_t *pass) {
    if(pass) pass->lengths->redo = 1;
}

int
asn__der_two_passes(der_type_encoder_f *encoder,
                    const asn_TYPE_descriptor_t *td, const void *sptr,
                    int tag_mode, ber_tlv_tag_t tag,
                    asn_app_consume_bytes_f *cb, void *app_key,
                    asn_enc_rval_t *erval) {
    struct asn__der_lengths lengths;
    asn__der_pass_t pass = {0, 0, 0};

    lengths.len = lengths.local;
    lengths.size = sizeof(lengths.local) / sizeof(lengths.local[0]);
    lengths.count = lengths.next = 0;
    lengths.redo = 0;
    pass.lengths = &lengths;

    *erval = encoder(td, sptr, tag_mode, tag, asn__der_pass_cb, &pass);
    if(erval->encoded >= 0) {
        pass.cb = cb;
        pass.key = app_key;
        *erval = encoder(td, sptr, tag_mode, tag, asn__der_pass_cb, &pass);
        lengths.redo = 0;
        /* the passes visit the same constructed values */
        if(erval->encoded >= 0 && lengths.next != lengths.count) {
            erval->encoded = -1;
            erval->failed_type = td;
            erval->structure_ptr = sptr;
        }
    }

    if(lengths.len != lengths.local) FREEMEM(lengths.len);
    return !lengths.redo;
}

/*
 * The DER encoder of any type.
 */
asn_enc_rval_t
der_encode(const asn_TYPE_descriptor_t *type_descriptor, const void *struct_ptr,
           asn_app_consume_bytes_f *consume_bytes, void *app_key) {
    ASN_DEBUG("DER encoder invoked for %s",
		type_descriptor->name);

	/*
	 * Invoke type-specific encoder.
	 */
    return type_descriptor->op->der_encoder(
        type_descriptor, struct_ptr, /* Pointer to the destination structure */
        0, 0, consume_bytes, app_key);
}

/*
 * Argument type and callback necessary for der_encode_to_buffer().
 */
typedef struct enc_to_buf_arg {
	void *buffer;
	size_t left;
} enc_to_buf_arg;
static int encode_to_buffer_cb(const void *buffer, size_t size, void *key) {
	enc_to_buf_arg *arg = (enc_to_buf_arg *)key;

	if(arg->left < size)
		return -1;	/* Data exceeds the available buffer size */

	if(size) memcpy(arg->buffer, buffer, size);
	arg->buffer = ((char *)arg->buffer) + size;
	arg->left -= size;

	return 0;
}

/*
 * A variant of the der_encode() which encodes the data into the provided buffer
 */
asn_enc_rval_t
der_encode_to_buffer(const asn_TYPE_descriptor_t *type_descriptor,
                     const void *struct_ptr, void *buffer, size_t buffer_size) {
    enc_to_buf_arg arg;
	asn_enc_rval_t ec;

	arg.buffer = buffer;
	arg.left = buffer_size;

	ec = type_descriptor->op->der_encoder(type_descriptor,
		struct_ptr,	/* Pointer to the destination structure */
		0, 0, encode_to_buffer_cb, &arg);
	if(ec.encoded != -1) {
		assert(ec.encoded == (ssize_t)(buffer_size - arg.left));
		/* Return the encoded contents size */
	}
	return ec;
}


/*
 * The i-th tag of the chain der_write_tags() writes. With tag_mode the first
 * one is the given EXPLICIT or IMPLICIT tag; an IMPLICIT one replaces the
 * outmost tag of the type.
 */
static ber_tlv_tag_t
der_chain_tag(const asn_TYPE_descriptor_t *sd, int tag_mode, ber_tlv_tag_t tag,
              size_t i) {
    if(!tag_mode) return sd->tags[i];
    if(i == 0) return tag;
    return sd->tags[i - (tag_mode == -1 ? 0 : 1)];
}

/*
 * Write out leading TL[v] sequence according to the type definition.
 */
ssize_t
der_write_tags(const asn_TYPE_descriptor_t *sd, size_t struct_length,
               int tag_mode, int last_tag_form,
               ber_tlv_tag_t tag, /* EXPLICIT or IMPLICIT tag */
               asn_app_consume_bytes_f *cb, void *app_key) {
    /* X.690 8.14 has no limit: a longer chain takes memory from the heap */
    ssize_t lens_scratch[4];
    ssize_t *lens = lens_scratch;
    size_t tags_count; /* Number of tags */
    size_t overall_length;
    ssize_t result = -1;
    size_t i;

    tags_count = tag_mode
        ? (size_t)sd->tags_count
            + 1 /* EXPLICIT or IMPLICIT tag is given */
            - ((tag_mode == -1) && sd->tags_count)
        : (size_t)sd->tags_count;

    ASN_DEBUG("Writing tags (%s, tm=%d, tc=%d, tag=%s, mtc=%d)",
        sd->name, tag_mode, sd->tags_count, ber_tlv_tag_string(tag),
        (int)tags_count);

    /* No tags to write */
    if(tags_count == 0)
        return 0;

    if(tags_count > sizeof(lens_scratch) / sizeof(lens_scratch[0])) {
        lens = (ssize_t *)MALLOC(tags_count * sizeof(lens[0]));
        if(!lens) return -1;
    }

    /*
     * Compute the size of the TLV pairs, from right to left.
     */
    overall_length = struct_length;
    for(i = tags_count; i > 0; i--) {
        ssize_t tl = der_write_TL(der_chain_tag(sd, tag_mode, tag, i - 1),
                                  overall_length, 0, 0, 0);
        if(tl == -1) goto done;
        lens[i - 1] = overall_length;
        overall_length += tl;
    }

    if(cb) {
        ASN_DEBUG("Encoding %s TL sequence (%d elements)", sd->name,
                  (int)tags_count);

        /*
         * Encode the TL sequence for real.
         */
        for(i = 0; i < tags_count; i++) {
            /* Check if this tag happens to be constructed */
            int _constr = (last_tag_form || i < (tags_count - 1));

            if(der_write_TL(der_chain_tag(sd, tag_mode, tag, i), lens[i], cb,
                            app_key, _constr) == -1)
                goto done;
        }
    }
    result = overall_length - struct_length;

done:
    if(lens != lens_scratch) FREEMEM(lens);
    return result;
}

static ssize_t
der_write_TL(ber_tlv_tag_t tag, ber_tlv_len_t len,
		asn_app_consume_bytes_f *cb, void *app_key,
		int constructed) {
	uint8_t buf[32];
	size_t size = 0;
	int buf_size = cb?sizeof(buf):0;
	ssize_t tmp;

	/* Serialize tag (T from TLV) into possibly zero-length buffer */
	tmp = ber_tlv_tag_serialize(tag, buf, buf_size);
	if(tmp == -1 || tmp > (ssize_t)sizeof(buf)) return -1;
	size += tmp;

	/* Serialize length (L from TLV) into possibly zero-length buffer */
	tmp = der_tlv_length_serialize(len, buf+size, buf_size?buf_size-size:0);
	if(tmp == -1) return -1;
	size += tmp;

	if(size > sizeof(buf))
		return -1;

	/*
	 * If callback is specified, invoke it, and check its return value.
	 */
	if(cb) {
		if(constructed) *buf |= 0x20;
		if(cb(buf, size, app_key) < 0)
			return -1;
	}

	return size;
}
