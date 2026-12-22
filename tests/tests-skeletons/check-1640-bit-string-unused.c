/*
 * A BIT_STRING_t that describes no value (unused bits on an empty string, or
 * outside 0..7, or a size without a buffer): no decoder may produce one from
 * its input (X.690 8.6.2.3, X.696 13.3.4), and no encoder or helper may read
 * outside the buffer or write octets for one. The buffers have their exact
 * size, so ASan sees an over-read.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <asn_internal.h>
#include <asn_application.h>
#include <BIT_STRING.h>
#include <OCTET_STRING.h>
#include <INTEGER.h>
#include <OBJECT_IDENTIFIER.h>
#include <RELATIVE-OID.h>
#include <REAL.h>
#include <ANY.h>
#include <UTF8String.h>
#include <per_encoder.h>

static uint8_t out[64];
static size_t out_len;

static int
sink(const void *p, size_t n, void *key) {
    (void)key;
    if(n > sizeof(out) - out_len) return -1;    /* stop a runaway encoder */
    if(n) memcpy(out + out_len, p, n);
    out_len += n;
    return 0;
}

static const enum asn_transfer_syntax syntaxes[] = {
    ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER,
#ifdef ASN_ENABLE_JER_SUPPORT
    ATS_JER_MINIFIED,
#endif
#ifndef ASN_DISABLE_OER_SUPPORT
    ATS_CANONICAL_OER,
#endif
#ifndef ASN_DISABLE_PER_SUPPORT
    ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
#endif
};
#define NSYNTAXES (sizeof(syntaxes) / sizeof(syntaxes[0]))

#ifndef ASN_DISABLE_PER_SUPPORT
/* SIZE(8), SIZE(0..20), SIZE(1..20,...), SIZE(1..MAX) */
static const asn_per_constraints_t per_cts[] = {
    {{APC_UNCONSTRAINED, -1, -1, 0, 0}, {APC_CONSTRAINED, 0, 0, 8, 8}, 0, 0},
    {{APC_UNCONSTRAINED, -1, -1, 0, 0}, {APC_CONSTRAINED, 5, 5, 0, 20}, 0, 0},
    {{APC_UNCONSTRAINED, -1, -1, 0, 0},
     {APC_CONSTRAINED | APC_EXTENSIBLE, 5, 5, 1, 20}, 0, 0},
    {{APC_UNCONSTRAINED, -1, -1, 0, 0}, {APC_SEMI_CONSTRAINED, -1, -1, 1, 0},
     0, 0},
};
#endif

/* Every encoder refuses the value */
static void
refused(const asn_TYPE_descriptor_t *td, const void *sptr, int only_binary) {
    size_t i;
    for(i = 0; i < NSYNTAXES; i++) {
        asn_enc_rval_t er;
        if(only_binary && (syntaxes[i] == ATS_BASIC_XER
                           || syntaxes[i] == ATS_CANONICAL_XER
#ifdef ASN_ENABLE_JER_SUPPORT
                           || syntaxes[i] == ATS_JER_MINIFIED
#endif
                           ))
            continue;
        out_len = 0;
        er = asn_encode(0, syntaxes[i], td, sptr, sink, 0);
        if(er.encoded >= 0) {
            fprintf(stderr, "%s: syntax %d encoded %ld octets\n", td->name,
                    (int)syntaxes[i], (long)er.encoded);
            assert(!"a malformed value was encoded");
        }
    }
}

static BIT_STRING_t
bits(size_t size, int unused, int with_buf) {
    BIT_STRING_t st;
    memset(&st, 0, sizeof(st));
    st.size = size;
    st.bits_unused = unused;
    if(with_buf) {
        st.buf = (uint8_t *)malloc(size ? size : 1);
        assert(st.buf);
        memset(st.buf, 0xff, size ? size : 1);
    }
    return st;
}

static void
check_bad_bit_strings(void) {
    static const struct { size_t size; int unused; int with_buf; } bad[] = {
        {0, 3, 1}, {0, 3, 0}, {0, 7, 1}, {1, 8, 1}, {1, 9, 1}, {1, 100, 1},
        {1, -1, 1}, {1, -3, 1}, {1, -8, 1}, {4, 0, 0}, {4, 3, 0},
    };
    const asn_TYPE_descriptor_t *types[] = {&asn_DEF_BIT_STRING,
                                            &asn_DEF_BIT_STRING_named};
    BIT_STRING_t good = bits(1, 0, 1);
    size_t i, t;

    for(i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        BIT_STRING_t st = bits(bad[i].size, bad[i].unused, bad[i].with_buf);
        for(t = 0; t < 2; t++) {
            const asn_TYPE_descriptor_t *td = types[t];
            fprintf(stderr, "%s size=%d unused=%d buf=%d\n",
                    t ? "named" : "plain", (int)bad[i].size, bad[i].unused,
                    bad[i].with_buf);
            refused(td, &st, 0);
#ifndef ASN_DISABLE_PER_SUPPORT
            {
                size_t c;
                for(c = 0; c < sizeof(per_cts) / sizeof(per_cts[0]); c++) {
                    out_len = 0;
                    assert(uper_encode(td, &per_cts[c], &st, sink, 0).encoded
                           < 0);
                    out_len = 0;
                    assert(aper_encode(td, &per_cts[c], &st, sink, 0).encoded
                           < 0);
                }
            }
#endif
            /* the helpers only must not read outside */
            (void)td->op->compare_struct(td, &st, &st);
            (void)td->op->compare_struct(td, &st, &good);
            (void)td->op->compare_struct(td, &good, &st);
            out_len = 0;
            (void)td->op->print_struct(td, &st, 0, sink, 0);
            (void)asn_check_constraints(td, &st, 0, 0);
        }
        free(st.buf);
    }
    free(good.buf);
}

/* A size without a buffer in the other types that hold octets */
static void
check_null_buffers(void) {
    const asn_TYPE_descriptor_t *types[] = {
        &asn_DEF_OCTET_STRING, &asn_DEF_UTF8String, &asn_DEF_INTEGER,
        &asn_DEF_OBJECT_IDENTIFIER, &asn_DEF_RELATIVE_OID, &asn_DEF_REAL,
        &asn_DEF_ANY};
    size_t t;

    for(t = 0; t < sizeof(types) / sizeof(types[0]); t++) {
        const asn_TYPE_descriptor_t *td = types[t];
        OCTET_STRING_t st;
        OCTET_STRING_t good;
        uint8_t one[2] = {1, 0};    /* with the terminating 0 */

        memset(&st, 0, sizeof(st));
        st.size = 4;
        memset(&good, 0, sizeof(good));
        good.buf = one;
        good.size = 1;

        fprintf(stderr, "%s without a buffer\n", td->name);
        /* the text encoders of some of these types already refuse */
        refused(td, &st, 1);
        (void)td->op->compare_struct(td, &st, &st);
        (void)td->op->compare_struct(td, &st, &good);
        (void)td->op->compare_struct(td, &good, &st);
    }
}

/* Valid values keep their octets */
static void
encodes(const BIT_STRING_t *st, enum asn_transfer_syntax syntax,
        const char *expect, size_t len) {
    asn_enc_rval_t er;
    out_len = 0;
    er = asn_encode(0, syntax, &asn_DEF_BIT_STRING, st, sink, 0);
    assert(er.encoded == (ssize_t)len);
    assert(out_len == len && memcmp(out, expect, len) == 0);
}

static void
check_valid_values(void) {
    BIT_STRING_t empty = bits(0, 0, 1);
    BIT_STRING_t empty_null = bits(0, 0, 0);
    BIT_STRING_t v = bits(1, 5, 1);
    const BIT_STRING_t *e[2];
    int i;
    e[0] = &empty;
    e[1] = &empty_null;
    v.buf[0] = 0xa0;

    encodes(&v, ATS_DER, "\003\002\005\240", 4);
    for(i = 0; i < 2; i++) encodes(e[i], ATS_DER, "\003\001\000", 3);
#ifndef ASN_DISABLE_OER_SUPPORT
    encodes(&v, ATS_CANONICAL_OER, "\002\005\240", 3);
    for(i = 0; i < 2; i++) encodes(e[i], ATS_CANONICAL_OER, "\001\000", 2);
#endif
#ifndef ASN_DISABLE_PER_SUPPORT
    encodes(&v, ATS_UNALIGNED_CANONICAL_PER, "\003\240", 2);
    encodes(&v, ATS_ALIGNED_CANONICAL_PER, "\003\240", 2);
    for(i = 0; i < 2; i++) {
        encodes(e[i], ATS_UNALIGNED_CANONICAL_PER, "\000", 1);
        encodes(e[i], ATS_ALIGNED_CANONICAL_PER, "\000", 1);
    }
#endif
    free(empty.buf);
    free(v.buf);
}

#ifndef ASN_DISABLE_OER_SUPPORT
/*
 * OER: feed the input one octet longer at a time. Until the last one the
 * decoder asks for more and leaves the structure alone.
 */
static void
oer_decodes(const asn_oer_constraints_t *cts, const char *in, size_t len,
            int ok, size_t size, int unused) {
    BIT_STRING_t *st = 0;
    asn_dec_rval_t rv = {RC_WMORE, 0};
    uint8_t *copy = 0;
    size_t n;

    for(n = 0; n <= len; n++) {
        free(copy);
        copy = (uint8_t *)malloc(n ? n : 1);
        assert(copy);
        memcpy(copy, in, n);
        rv = BIT_STRING_decode_oer(0, &asn_DEF_BIT_STRING, cts, (void **)&st,
                                   copy, n);
        if(n < len) {
            assert(rv.code == RC_WMORE);
            assert(!st || (!st->buf && !st->size && !st->bits_unused));
        }
    }
    if(ok) {
        assert(rv.code == RC_OK && rv.consumed == len);
        assert(st->size == size && st->bits_unused == unused);
    } else {
        assert(rv.code == RC_FAIL);
        assert(!st || (!st->buf && !st->size && !st->bits_unused));
    }
    free(copy);
    ASN_STRUCT_FREE(asn_DEF_BIT_STRING, st);
}

static void
check_oer_decoder(void) {
    static const asn_oer_constraints_t size5 = {{0, 0}, 5};
    static const asn_oer_constraints_t size8 = {{0, 0}, 8};
    static const asn_oer_constraints_t size0 = {{0, 0}, 0};
    int u;

    /* length determinant, initial octet, octets */
    for(u = 1; u < 256; u++) {
        char in[2];
        in[0] = 1;
        in[1] = (char)u;
        oer_decodes(0, in, 2, 0, 0, 0);
    }
    oer_decodes(0, "\001\000", 2, 1, 0, 0);
    oer_decodes(0, "\201\001\003", 3, 0, 0, 0);     /* long length form */
    oer_decodes(0, "\002\003\377", 3, 1, 1, 3);
    oer_decodes(0, "\002\010\377", 3, 0, 0, 0);
    /* a fixed size has no initial octet */
    oer_decodes(&size5, "\377", 1, 1, 1, 3);
    oer_decodes(&size8, "\377", 1, 1, 1, 0);
    oer_decodes(&size0, "", 0, 1, 0, 0);
}
#endif

/* BER refuses the same input */
static void
check_ber_decoder(void) {
    BIT_STRING_t *st = 0;
    asn_dec_rval_t rv = ber_decode(0, &asn_DEF_BIT_STRING, (void **)&st,
                                   "\003\001\003", 3);
    assert(rv.code == RC_FAIL);
    ASN_STRUCT_FREE(asn_DEF_BIT_STRING, st);
}

int
main(void) {
    check_ber_decoder();
#ifndef ASN_DISABLE_OER_SUPPORT
    check_oer_decoder();
#endif
    check_valid_values();
    check_bad_bit_strings();
    check_null_buffers();
    return 0;
}
