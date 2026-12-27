/*-
 * See asn_time.h.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_ioc.h>
#include <asn_internal.h>
#include <asn_codecs_prim.h>
#include <asn_time.h>

char *
asn_time_canonical_value(asn_time_kind_e kind, const OCTET_STRING_t *st) {
    char *out;
    int n;

    if(!st || !st->buf) return 0;
    out = (char *)MALLOC((size_t)st->size + 1);
    if(!out) return 0;
    n = asn_time_canonical(kind, (const char *)st->buf, st->size, out);
    if(n < 0) {
        FREEMEM(out);
        return 0;
    }
    ASN__NUL_TERMINATE(out, n);
    return out;
}

void
asn_time_release(char *canonical) {
    FREEMEM(canonical);
}

int
asn_time_compare(asn_time_kind_e kind, const asn_TYPE_descriptor_t *td,
                 const void *aptr, const void *bptr) {
    const OCTET_STRING_t *a = (const OCTET_STRING_t *)aptr;
    const OCTET_STRING_t *b = (const OCTET_STRING_t *)bptr;
    char *ca, *cb;
    int ret;

    if(!a || !b) return a ? 1 : b ? -1 : 0;
    ca = asn_time_canonical_value(kind, a);
    cb = asn_time_canonical_value(kind, b);
    if(ca && cb) {
        ret = strcmp(ca, cb);
        ret = ret < 0 ? -1 : ret > 0;
    } else if(!ca && !cb) {
        ret = OCTET_STRING_compare(td, aptr, bptr);
    } else {
        ret = ca ? 1 : -1;
    }
    FREEMEM(ca);
    FREEMEM(cb);
    return ret;
}

int
asn_time_default_cmp(asn_time_kind_e kind, const OCTET_STRING_t *st,
                     const uint8_t *defv, size_t deflen) {
    OCTET_STRING_t def;
    char *a, *b;
    int ret;

    if(!st) return -1;
    memset(&def, 0, sizeof(def));
    def.buf = (uint8_t *)(uintptr_t)defv;
    def.size = deflen;
    a = asn_time_canonical_value(kind, st);
    b = asn_time_canonical_value(kind, &def);
    ret = !(a && b && strcmp(a, b) == 0);
    FREEMEM(a);
    FREEMEM(b);
    return ret;
}

int
asn_time_constraint(asn_time_kind_e kind, const asn_TYPE_descriptor_t *td,
                    const void *sptr, asn_app_constraint_failed_f *ctfailcb,
                    void *app_key) {
    char *c = asn_time_canonical_value(kind, (const OCTET_STRING_t *)sptr);

    if(!c) {
        ASN__CTFAIL(app_key, td, sptr, "%s: invalid value (%s:%d)",
                    td->name, __FILE__, __LINE__);
        return -1;
    }
    FREEMEM(c);
    return 0;
}

int
asn_time_equals(asn_time_kind_e kind, const void *sptr, const char *canon) {
    char *c = asn_time_canonical_value(kind, (const OCTET_STRING_t *)sptr);
    int ret = c && strcmp(c, canon) == 0;

    FREEMEM(c);
    return ret;
}

static int
asn__time_side(asn_time_kind_e kind, const void *sptr, const char *canon,
               int open, int sign) {
    char *c = asn_time_canonical_value(kind, (const OCTET_STRING_t *)sptr);
    int order = 0;
    int ret = 0;

    if(!c) return 0;
    if(kind == ASN_TIME_ANY) {
        /* X.680 51.11, 51.12: the same kind of value, in one time scale */
        if(c[0] == 'P' && canon[0] == 'P')
            ret = !asn_duration_order(c, strlen(c), canon, strlen(canon),
                                      &order);
        else
            ret = !asn_time_point_order(c, strlen(c), canon, strlen(canon),
                                        &order);
    } else if(kind != ASN_TIME_DURATION) {
        order = strcmp(c, canon);
        ret = 1;
    } else {
        ret = !asn_duration_order(c, strlen(c), canon, strlen(canon), &order);
    }
    FREEMEM(c);
    if(!ret) return 0;
    if(!order) return !open;
    return (order > 0) == (sign > 0);
}

int
asn_time_above(asn_time_kind_e kind, const void *sptr, const char *canon,
               int open) {
    return asn__time_side(kind, sptr, canon, open, 1);
}

int
asn_time_below(asn_time_kind_e kind, const void *sptr, const char *canon,
               int open) {
    return asn__time_side(kind, sptr, canon, open, -1);
}

int
asn_time_part(const void *sptr, int part, const char *bound, int side,
              int open) {
    char *c = asn_time_canonical_value(ASN_TIME_ANY, sptr);
    int result = c && asn_time_part_test(c, part, bound, side, open);
    FREEMEM(c);
    return result;
}

int
asn_time_in_settings(asn_time_kind_e kind, const void *sptr, const char *set) {
    char *c = asn_time_canonical_value(kind, (const OCTET_STRING_t *)sptr);
    int ret = c && asn_time_text_in_settings(c, strlen(c), set, strlen(set));

    FREEMEM(c);
    return ret;
}

void
asn_time_random_probe(void *app_key, const asn_TYPE_descriptor_t *td,
                      const void *sptr, const char *errfmt, ...) {
    (void)app_key;
    (void)td;
    (void)sptr;
    (void)errfmt;
}

void
asn_time_seed_request(void *app_key, const asn_TYPE_descriptor_t *td,
                      const void *sptr, const char *errfmt, ...) {
    (void)app_key;
    (void)td;
    (void)sptr;
    (void)errfmt;
}

/*
 * The characters that the BER contents leave out (X.690 8.26.2 - 8.26.5),
 * as positions of the notation of a fixed layout.
 */
static const char *
asn__time_layout(asn_time_kind_e kind) {
    switch(kind) {
    case ASN_TIME_DATE: return "0000-00-00";
    case ASN_TIME_TIME_OF_DAY: return "00:00:00";
    case ASN_TIME_DATE_TIME: return "0000-00-00T00:00:00";
    default: return 0;
    }
}

asn_dec_rval_t
asn_time_decode_ber(asn_time_kind_e kind,
                    const asn_codec_ctx_t *opt_codec_ctx,
                    const asn_TYPE_descriptor_t *td, void **sptr,
                    const void *buf_ptr, size_t size, int tag_mode) {
    OCTET_STRING_t *st = (OCTET_STRING_t *)*sptr;
    ASN__PRIMITIVE_TYPE_t prim;
    void *pptr = &prim;
    const char *layout = asn__time_layout(kind);
    asn_dec_rval_t rv;
    asn_time_t parsed;
    char *text;
    size_t n = 0;

    memset(&prim, 0, sizeof(prim));
    /* Refuses the constructed form (X.690 8.26.1) */
    rv = ber_decode_primitive(opt_codec_ctx, td, &pptr, buf_ptr, size,
                              tag_mode);
    if(rv.code != RC_OK) return rv;

    if(layout) {
        size_t i;
        size_t used = 0;    /* contents octets taken */
        text = (char *)MALLOC(strlen(layout) + 1);
        if(!text) goto failed;
        for(i = 0; layout[i]; i++) {
            if(layout[i] != '0')
                text[n++] = layout[i];
            else if(used < (size_t)prim.size)
                text[n++] = (char)prim.buf[used++];
            else
                goto bad;
        }
        /* the contents are exactly the digits */
        if(used != (size_t)prim.size) goto bad;
    } else if(kind == ASN_TIME_ANY) {
        /* X.690 8.26.1.2: the contents are the notation as it is */
        text = (char *)MALLOC((size_t)prim.size + 1);
        if(!text) goto failed;
        memcpy(text, prim.buf, prim.size);
        n = prim.size;
    } else {
        text = (char *)MALLOC((size_t)prim.size + 2);
        if(!text) goto failed;
        text[n++] = 'P';
        memcpy(text + n, prim.buf, prim.size);
        n += prim.size;
    }
    ASN__NUL_TERMINATE(text, n);
    if(asn_time_parse(kind, text, n, &parsed)) goto bad;

    if(!st) {
        st = (OCTET_STRING_t *)CALLOC(1, sizeof(*st));
        if(!st) goto bad;
        *sptr = st;
    }
    FREEMEM(st->buf);
    st->buf = (uint8_t *)text;
    st->size = n;
    FREEMEM(prim.buf);
    return rv;

bad:
    FREEMEM(text);
failed:
    FREEMEM(prim.buf);
    ASN__DECODE_FAILED;
}

asn_enc_rval_t
asn_time_encode_der(asn_time_kind_e kind, const asn_TYPE_descriptor_t *td,
                    const void *sptr, int tag_mode, ber_tlv_tag_t tag,
                    asn_app_consume_bytes_f *cb, void *app_key) {
    asn_enc_rval_t er = {0, 0, 0};
    char *text = asn_time_canonical_value(kind, (const OCTET_STRING_t *)sptr);
    size_t n = 0;
    size_t i;

    if(!text) ASN__ENCODE_FAILED;
    for(i = 0; text[i]; i++) {
        char c = text[i];
        /* X.690 8.26: DATE -, TIME-OF-DAY :, DATE-TIME - : T, DURATION P */
        if(kind != ASN_TIME_ANY
           && (c == '-' || c == ':'
               || (kind == ASN_TIME_DATE_TIME && c == 'T')
               || (kind == ASN_TIME_DURATION && c == 'P')))
            continue;
        text[n++] = c;
    }
    er.encoded = der_write_tags(td, n, tag_mode, 0, tag, cb, app_key);
    if(er.encoded != -1 && cb && cb(text, n, app_key) < 0) er.encoded = -1;
    FREEMEM(text);
    if(er.encoded == -1) ASN__ENCODE_FAILED;
    er.encoded += n;
    ASN__ENCODED_OK(er);
}

/* A decoder of the text form has stored *sptr: is it a value of the type? */
static asn_dec_rval_t
asn__time_decoded(asn_time_kind_e kind, asn_dec_rval_t rv, void **sptr) {
    const OCTET_STRING_t *st = (const OCTET_STRING_t *)*sptr;
    asn_time_t parsed;

    if(rv.code == RC_OK
       && (!st || asn_time_parse(kind, (const char *)st->buf, st->size,
                                 &parsed))) {
        rv.code = RC_FAIL;
    }
    return rv;
}

asn_dec_rval_t
asn_time_decode_xer(asn_time_kind_e kind,
                    const asn_codec_ctx_t *opt_codec_ctx,
                    const asn_TYPE_descriptor_t *td, void **sptr,
                    const char *opt_mname, const void *buf_ptr, size_t size) {
    return asn__time_decoded(
        kind,
        OCTET_STRING_decode_xer_utf8(opt_codec_ctx, td, sptr, opt_mname,
                                     buf_ptr, size),
        sptr);
}

asn_enc_rval_t
asn_time_encode_xer(asn_time_kind_e kind, const asn_TYPE_descriptor_t *td,
                    const void *sptr, int ilevel,
                    enum xer_encoder_flags_e flags,
                    asn_app_consume_bytes_f *cb, void *app_key) {
    char *text = asn_time_canonical_value(kind, (const OCTET_STRING_t *)sptr);
    OCTET_STRING_t canonical;
    asn_enc_rval_t er;

    if(!text) ASN__ENCODE_FAILED;
    memset(&canonical, 0, sizeof(canonical));
    canonical.buf = (uint8_t *)text;
    canonical.size = strlen(text);
    /* BASIC-XER writes the value as it is, CXER canonical (X.693 9.13) */
    er = OCTET_STRING_encode_xer_utf8(
        td, (flags & XER_F_CANONICAL) ? &canonical : sptr, ilevel, flags, cb,
        app_key);
    if(er.structure_ptr == &canonical) er.structure_ptr = sptr;
    FREEMEM(text);
    return er;
}

/* Two digits */
static void
asn__time_two(char *p, int v) {
    p[0] = (char)('0' + v / 10);
    p[1] = (char)('0' + v % 10);
}

static size_t
asn__time_random_text(asn_time_kind_e kind, char *out, size_t cap) {
    size_t n = 0;

    if(kind == ASN_TIME_ANY) {
        asn_time_settings_t none;
        int r;
        memset(&none, 0, sizeof(none));
        r = asn_time_sample(&none, (unsigned)asn_random_between(0, 65535), out,
                            cap);
        return r < 0 ? 0 : (size_t)r;
    }

    if(kind == ASN_TIME_DATE || kind == ASN_TIME_DATE_TIME) {
        int year = (int)asn_random_between(1582, 9999);
        asn__time_two(out, year / 100);
        asn__time_two(out + 2, year % 100);
        out[4] = '-';
        asn__time_two(out + 5, (int)asn_random_between(1, 12));
        out[7] = '-';
        asn__time_two(out + 8, (int)asn_random_between(1, 28));
        n = 10;
    }
    if(kind == ASN_TIME_DATE_TIME) out[n++] = 'T';
    if(kind == ASN_TIME_TIME_OF_DAY || kind == ASN_TIME_DATE_TIME) {
        asn__time_two(out + n, (int)asn_random_between(0, 23));
        out[n + 2] = ':';
        asn__time_two(out + n + 3, (int)asn_random_between(0, 59));
        out[n + 5] = ':';
        asn__time_two(out + n + 6, (int)asn_random_between(0, 60));
        n += 8;
    }
    if(kind == ASN_TIME_DURATION) {
        static const char *const values[] = {
            "P0D", "P1Y", "P2W", "P1Y2M3D", "PT0.5S", "PT36H", "P1DT0H",
            "P3M", "PT1,25M", "P1Y2M3DT4H5M6.7S", "PT0S", "P100000000000D"};
        const char *v = ASN__RANDOM_OF(values);
        n = strlen(v);
        memcpy(out, v, n);
    }
    return n;
}

asn_random_fill_result_t
asn_time_random_fill(asn_time_kind_e kind, const asn_TYPE_descriptor_t *td,
                     void **sptr,
                     const asn_encoding_constraints_t *constraints,
                     size_t max_length) {
    asn_random_fill_result_t result_ok = {ARFILL_OK, 1};
    asn_random_fill_result_t result_failed = {ARFILL_FAILED, 0};
    asn_random_fill_result_t result_skipped = {ARFILL_SKIPPED, 0};
    asn_constr_check_f *check;
    asn_time_seeds_t seeds = {0};
    OCTET_STRING_t st;
    char text[160];
    int tries;

    if(max_length == 0 && !*sptr) return result_skipped;
    if(!constraints || !constraints->general_constraints)
        constraints = &td->encoding_constraints;
    check = constraints->general_constraints;
    /* An identifier of an object set: the column is drawn from next */
    if(asn_draw_key(constraints->ioc_key)
       || asn_draw_key(td->encoding_constraints.ioc_key))
        check = 0;

    memset(&st, 0, sizeof(st));
    st.buf = (uint8_t *)text;
    for(tries = 0; tries < 20; tries++) {
        st.size = asn__time_random_text(kind, text, sizeof(text));
        if(!check || !check(td, &st, asn_time_random_probe, 0)) break;
    }
    if(tries == 20) {
        /* Draw from the values that the subtype was written with */
        size_t count = 0;
        check(td, &st, asn_time_seed_request, &seeds);
        while(seeds.values && seeds.values[count]) count++;
        if(!count) return result_skipped;
        st.buf = (uint8_t *)(uintptr_t)seeds.values[asn_random_between(
            0, count - 1)];
        st.size = strlen((const char *)st.buf);
    }

    if(*sptr) {
        if(OCTET_STRING_fromBuf((OCTET_STRING_t *)*sptr, (const char *)st.buf,
                                st.size))
            return result_failed;
    } else {
        *sptr = OCTET_STRING_new_fromBuf(td, (const char *)st.buf, st.size);
        if(!*sptr) return result_failed;
    }
    result_ok.length = st.size;
    return result_ok;
}
