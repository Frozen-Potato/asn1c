/*
 * BOOLEAN DEFAULT TRUE (1880-boolean-default-true-OK). A BOOLEAN_t holds
 * TRUE as any non-zero value (the BER and OER decoders store the octet they
 * received), but the comparison with the default was with 1: such a TRUE was
 * encoded although DER (X.690 11.5), PER (X.691 19.5, BASIC-PER too, the
 * type being simple) and CANONICAL-OER (X.696 31.9) leave the default out.
 * The expected octets are worked out from those clauses.
 */
#undef  NDEBUG
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "S.h"
#include "R.h"
#include "T.h"
#include "X.h"
#include "N.h"

struct bytes {
    const char *p;
    size_t len;
};
#define B(s) { s, sizeof(s) - 1 }

struct expected {
    struct bytes der, uper, aper, oer;
};

static const enum asn_transfer_syntax syntaxes[] = {
    ATS_DER,
    ATS_UNALIGNED_BASIC_PER, ATS_UNALIGNED_CANONICAL_PER,
    ATS_ALIGNED_BASIC_PER, ATS_ALIGNED_CANONICAL_PER,
    ATS_BASIC_OER, ATS_CANONICAL_OER,
};

static const struct bytes *
pick(const struct expected *e, enum asn_transfer_syntax syntax) {
    switch(syntax) {
    case ATS_DER: return &e->der;
    case ATS_UNALIGNED_BASIC_PER:
    case ATS_UNALIGNED_CANONICAL_PER: return &e->uper;
    case ATS_ALIGNED_BASIC_PER:
    case ATS_ALIGNED_CANONICAL_PER: return &e->aper;
    default: return &e->oer;
    }
}

static void
check_bytes(const asn_TYPE_descriptor_t *td, const void *value,
            enum asn_transfer_syntax syntax, const struct bytes *want) {
    unsigned char buf[64];
    asn_enc_rval_t er =
        asn_encode_to_buffer(NULL, syntax, td, value, buf, sizeof(buf));

    if(er.encoded != (ssize_t)want->len
       || memcmp(buf, want->p, want->len) != 0) {
        ssize_t i;
        fprintf(stderr, "%s, syntax %d, got:", td->name, (int)syntax);
        for(i = 0; i < er.encoded; i++) fprintf(stderr, " %02x", buf[i]);
        fprintf(stderr, "\n");
        assert(!"wrong encoding");
    }
}

/* Encode the value; decode what was written and encode that again */
static void
check(const asn_TYPE_descriptor_t *td, const void *value,
      const struct expected *e) {
    size_t i;

    for(i = 0; i < sizeof(syntaxes) / sizeof(syntaxes[0]); i++) {
        const struct bytes *want = pick(e, syntaxes[i]);
        void *back = 0;
        asn_dec_rval_t rv;

        check_bytes(td, value, syntaxes[i], want);
        rv = asn_decode(NULL, syntaxes[i], td, &back, want->p, want->len);
        assert(rv.code == RC_OK);
        assert(td->op->compare_struct(td, value, back) == 0);
        check_bytes(td, back, syntaxes[i], want);
        ASN_STRUCT_FREE(*td, back);
    }
}

/* A valid encoding with the default written, decoded and encoded again */
static void
check_reencode(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax from,
               struct bytes in, enum asn_transfer_syntax to,
               struct bytes want) {
    void *value = 0;
    asn_dec_rval_t rv = asn_decode(NULL, from, td, &value, in.p, in.len);

    assert(rv.code == RC_OK);
    assert(rv.consumed == in.len);
    check_bytes(td, value, to, &want);
    ASN_STRUCT_FREE(*td, value);
}

static const int trues[] = { 1, 0xff, -1, 2, 0x100, INT_MIN, INT_MAX };

static void
check_s(int t) {
    static const struct expected omitted = {
        B("\x30\x03\x81\x01\xff"), B("\x40"), B("\x40"), B("\x00\xff") };
    static const struct expected present = {
        B("\x30\x06\x80\x01\x00\x81\x01\xff"), B("\xa0"), B("\xa0"),
        B("\x80\x00\xff") };
    S_t s;
    BOOLEAN_t c = t;

    memset(&s, 0, sizeof(s));
    s.b = t;
    s.c = &c;
    check(&asn_DEF_S, &s, &omitted);
    c = 0;
    check(&asn_DEF_S, &s, &present);
}

static void
check_r(int t) {
    static const struct expected f_true = {
        B("\x30\x03\x83\x01\xff"), B("\x18"), B("\x18"), B("\x10\xff") };
    static const struct expected all_default = {
        B("\x30\x00"), B("\x00"), B("\x00"), B("\x00") };
    static const struct expected all_false = {
        B("\x30\x09\x80\x01\x00\x81\x01\x00\x82\x01\x00"), B("\xe0"),
        B("\xe0"), B("\xe0\x00\x00\x00") };
    R_t r;
    Flag_t c = t;
    BOOLEAN_t d = t, e = t;

    memset(&r, 0, sizeof(r));
    r.c = &c;
    r.d = &d;
    r.e = &e;
    r.f = t;
    check(&asn_DEF_R, &r, &f_true);
    r.f = 0;
    check(&asn_DEF_R, &r, &all_default);
    c = 0;
    d = 0;
    e = 0;
    check(&asn_DEF_R, &r, &all_false);
}

static void
check_t(int t) {
    static const struct expected omitted = {
        B("\x31\x03\x81\x01\xff"), B("\x40"), B("\x40"), B("\x00\xff") };
    T_t v;
    BOOLEAN_t c = t;

    memset(&v, 0, sizeof(v));
    v.b = t;
    v.c = &c;
    check(&asn_DEF_T, &v, &omitted);
}

static void
check_x(int t) {
    static const struct expected omitted = {
        B("\x30\x03\x80\x01\xff"), B("\x40"), B("\x40"), B("\x00\xff") };
    static const struct expected x_false = {
        B("\x30\x06\x80\x01\xff\x81\x01\x00"), B("\xc0\xc0\x20\x00"),
        B("\xc0\xc0\x01\x00"), B("\x80\xff\x02\x06\x80\x01\x00") };
    X_t v;
    BOOLEAN_t x = t, y = t;
    memset(&v, 0, sizeof(v));
    v.b = t;
    v.x = &x;
    check(&asn_DEF_X, &v, &omitted);

    /* The group whose components are absent or equal their default */
    v.ext1 = calloc(1, sizeof(*v.ext1));
    assert(v.ext1);
    v.ext1->y = &y;
    check_bytes(&asn_DEF_X, &v, ATS_DER, &omitted.der);
    check_bytes(&asn_DEF_X, &v, ATS_UNALIGNED_CANONICAL_PER, &omitted.uper);
    check_bytes(&asn_DEF_X, &v, ATS_ALIGNED_CANONICAL_PER, &omitted.aper);
    check_bytes(&asn_DEF_X, &v, ATS_CANONICAL_OER, &omitted.oer);
    free(v.ext1);
    v.ext1 = 0;

    x = 0;
    check(&asn_DEF_X, &v, &x_false);
}

static void
check_n(void) {
    static const struct expected present = {
        B("\x30\x07\x80\x02\x00\xff\x81\x01\x02"), B("\xff\xe0"),
        B("\xc0\xff\x80"), B("\xc0\xff\x02") };
    N_t n;
    asn_int_t i = 255, e = 2;

    memset(&n, 0, sizeof(n));
    n.i = &i;
    n.e = &e;
    check(&asn_DEF_N, &n, &present);
}

int
main(void) {
    static const struct bytes s_der = B("\x30\x03\x81\x01\xff");
    size_t i;

    for(i = 0; i < sizeof(trues) / sizeof(trues[0]); i++) {
        check_s(trues[i]);
        check_r(trues[i]);
        check_t(trues[i]);
        check_x(trues[i]);
    }
    check_n();

    /* BER and BASIC-OER allow the default to be written */
    check_reencode(&asn_DEF_S, ATS_BER,
                   (struct bytes)B("\x30\x06\x80\x01\xff\x81\x01\xff"),
                   ATS_DER, s_der);
    check_reencode(&asn_DEF_S, ATS_BER,
                   (struct bytes)B("\x30\x06\x80\x01\x01\x81\x01\x01"),
                   ATS_DER, s_der);
    check_reencode(&asn_DEF_S, ATS_BASIC_OER, (struct bytes)B("\x80\xff\xff"),
                   ATS_CANONICAL_OER, (struct bytes)B("\x00\xff"));

    return 0;
}
