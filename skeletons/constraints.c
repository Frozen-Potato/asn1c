#include <asn_internal.h>
#include <constraints.h>

int
asn_generic_no_constraint(const asn_TYPE_descriptor_t *type_descriptor,
                          const void *struct_ptr,
                          asn_app_constraint_failed_f *cb, void *key) {
    (void)type_descriptor;	/* Unused argument */
	(void)struct_ptr;	/* Unused argument */
	(void)cb;	/* Unused argument */
	(void)key;	/* Unused argument */

	/* Nothing to check */
	return 0;
}

int
asn_generic_unknown_constraint(const asn_TYPE_descriptor_t *type_descriptor,
                               const void *struct_ptr,
                               asn_app_constraint_failed_f *cb, void *key) {
    (void)type_descriptor;	/* Unused argument */
	(void)struct_ptr;	/* Unused argument */
	(void)cb;	/* Unused argument */
	(void)key;	/* Unused argument */

	/* Unknown how to check */
	return 0;
}

struct errbufDesc {
    const asn_TYPE_descriptor_t *failed_type;
    const void *failed_struct_ptr;
	char *errbuf;
	size_t errlen;
};

static void
_asn_i_ctfailcb(void *key, const asn_TYPE_descriptor_t *td, const void *sptr,
                const char *fmt, ...) {
    struct errbufDesc *arg = key;
	va_list ap;
	ssize_t vlen;
	ssize_t maxlen;

	arg->failed_type = td;
	arg->failed_struct_ptr = sptr;

	maxlen = arg->errlen;
	if(maxlen <= 0)
		return;

	va_start(ap, fmt);
	vlen = vsnprintf(arg->errbuf, maxlen, fmt, ap);
	va_end(ap);
	if(vlen >= maxlen) {
		arg->errbuf[maxlen-1] = '\0';	/* Ensuring libc correctness */
		arg->errlen = maxlen - 1;	/* Not counting termination */
		return;
	} else if(vlen >= 0) {
		arg->errbuf[vlen] = '\0';	/* Ensuring libc correctness */
		arg->errlen = vlen;		/* Not counting termination */
	} else {
		/*
		 * The libc on this system is broken.
		 */
		vlen = sizeof("<broken vsnprintf>") - 1;
		maxlen--;
		arg->errlen = vlen < maxlen ? vlen : maxlen;
		memcpy(arg->errbuf, "<broken vsnprintf>", arg->errlen);
		arg->errbuf[arg->errlen] = 0;
	}

	return;
}

int
asn_check_constraints(const asn_TYPE_descriptor_t *type_descriptor,
                      const void *struct_ptr, char *errbuf, size_t *errlen) {
    struct errbufDesc arg;
    int ret;

    arg.failed_type = 0;
    arg.failed_struct_ptr = 0;
    arg.errbuf = errbuf;
    arg.errlen = errlen ? *errlen : 0;

    /* A type generated with -fno-constraints has no constraint function:
     * nothing is checked, which is a success. */
    if(!type_descriptor->encoding_constraints.general_constraints)
        return 0;

    ret = type_descriptor->encoding_constraints.general_constraints(
        type_descriptor, struct_ptr, _asn_i_ctfailcb, &arg);
    if(ret == -1 && errlen) *errlen = arg.errlen;

    return ret;
}


static int
asn__value_append(const void *data, size_t size, void *key) {
    asn_value_octets_t *o = key;

    if(size) memcpy(o->buf + o->size, data, size);    /* none: no data */
    o->size += size;
    return 0;
}

/* The DER octets of *sptr into the empty *o */
static int
asn__value_der(const asn_TYPE_descriptor_t *td, const void *sptr,
               asn_value_octets_t *o) {
    asn_enc_rval_t er =
        td->op->der_encoder(td, sptr, 0, 0, 0, 0); /* the length */

    if(er.encoded < 0) return -1;
    o->buf = MALLOC(er.encoded + 1);
    if(!o->buf) return -1;
    er = td->op->der_encoder(td, sptr, 0, 0, asn__value_append, o);
    return er.encoded < 0 ? -1 : 0;
}

int
asn_single_value(const asn_TYPE_descriptor_t *td, const void *sptr,
                 asn_value_octets_t *der, const char *xer, size_t xer_size) {
    asn_value_octets_t value = {0, 0, 0};
    asn_codec_ctx_t ctx;
    asn_dec_rval_t rv;
    void *vptr = 0;
    int ret = -1;

    if(!td->op->xer_decoder || !td->op->der_encoder) return -1;
    if(!der->state) der->state = asn__value_der(td, sptr, der) ? -1 : 1;
    if(der->state < 0) return -1;

    memset(&ctx, 0, sizeof(ctx));
    rv = td->op->xer_decoder(&ctx, td, &vptr, "d", xer, xer_size);
    if(rv.code == RC_OK && !asn__value_der(td, vptr, &value))
        ret = value.size == der->size
              && !memcmp(value.buf, der->buf, value.size);
    FREEMEM(value.buf);
    ASN_STRUCT_FREE(*td, vptr);
    return ret;
}

void
asn_value_octets_free(asn_value_octets_t *der) {
    FREEMEM(der->buf);
    der->buf = 0;
}

/* A marker: it reports nothing */
void
asn_value_fill_request(void *key, const asn_TYPE_descriptor_t *td,
                       const void *sptr, const char *fmt, ...) {
    (void)key;
    (void)td;
    (void)sptr;
    (void)fmt;
}

void
asn_inner_fill_request(void *key, const asn_TYPE_descriptor_t *td,
                       const void *sptr, const char *fmt, ...) {
    (void)key;
    (void)td;
    (void)sptr;
    (void)fmt;
}

void
asn_size_fill_request(void *key, const asn_TYPE_descriptor_t *td,
                      const void *sptr, const char *fmt, ...) {
    (void)key;
    (void)td;
    (void)sptr;
    (void)fmt;
}
