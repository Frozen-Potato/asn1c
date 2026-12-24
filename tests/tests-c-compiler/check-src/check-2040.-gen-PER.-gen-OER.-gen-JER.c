/*
 * 2040-choice-ext-groups-OK: the alternatives in the [[ ]] groups of a
 * CHOICE are encoded as those of the same CHOICE written without brackets,
 * in every encoding, with automatic and with written tags (X.680 29.1,
 * X.691 #23.8, X.696 #20).
 */
#undef  NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include "G.h"
#include "F.h"
#include "EG.h"
#include "EF.h"

static const enum asn_transfer_syntax syntaxes[] = {
    ATS_DER, ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER,
    ATS_CANONICAL_OER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER,
    ATS_JER_MINIFIED
};

/* The XER of a value without the name of its type, which differs */
static void
strip_xer(char **p, size_t *n) {
    char *start = memchr(*p, '>', *n);
    char *end = *p + *n;
    assert(start);
    start++;
    while(end > start && *--end != '<') {}
    assert(end > start);
    *p = start;
    *n = end - start;
}

/*
 * `g` of type `gt` and `f` of type `ft`, the same value: the same bytes in
 * every encoding, and each decodes what the other wrote.
 */
static void
same(const asn_TYPE_descriptor_t *gt, const void *g,
     const asn_TYPE_descriptor_t *ft, const void *f) {
    size_t i;
    for(i = 0; i < sizeof(syntaxes) / sizeof(syntaxes[0]); i++) {
        enum asn_transfer_syntax ats = syntaxes[i];
        asn_encode_to_new_buffer_result_t x, y;
        char *xp, *yp;
        size_t xn, yn;
        void *back = 0;
        asn_dec_rval_t rv;

        x = asn_encode_to_new_buffer(0, ats, gt, g);
        y = asn_encode_to_new_buffer(0, ats, ft, f);
        assert(x.result.encoded > 0 && y.result.encoded > 0);
        xp = x.buffer;
        yp = y.buffer;
        xn = x.result.encoded;
        yn = y.result.encoded;
        if(ats == ATS_BASIC_XER || ats == ATS_CANONICAL_XER) {
            strip_xer(&xp, &xn);
            strip_xer(&yp, &yn);
        }
        assert(xn == yn && memcmp(xp, yp, xn) == 0);

        rv = asn_decode(0, ats, ft, &back, y.buffer, y.result.encoded);
        assert(rv.code == RC_OK);
        assert(ft->op->compare_struct(ft, back, f) == 0);
        ASN_STRUCT_FREE(*ft, back);
        back = 0;
        rv = asn_decode(0, ats, gt, &back, x.buffer, x.result.encoded);
        assert(rv.code == RC_OK);
        assert(gt->op->compare_struct(gt, back, g) == 0);
        ASN_STRUCT_FREE(*gt, back);

        free(x.buffer);
        free(y.buffer);
    }
}

static void
bytes(const asn_TYPE_descriptor_t *td, const void *v,
      enum asn_transfer_syntax ats, const void *want, size_t len) {
    uint8_t buf[64];
    asn_enc_rval_t er = asn_encode_to_buffer(0, ats, td, v, buf, sizeof(buf));
    assert(er.encoded == (ssize_t)len);
    assert(memcmp(buf, want, len) == 0);
}

#define VALUES(T, U) do {                                               \
        T##_t g;                                                        \
        U##_t f;                                                        \
        memset(&g, 0, sizeof(g));                                       \
        memset(&f, 0, sizeof(f));                                       \
        g.present = T##_PR_a;                                           \
        f.present = U##_PR_a;                                           \
        same(&asn_DEF_##T, &g, &asn_DEF_##U, &f);                       \
        g.present = T##_PR_b;                                           \
        f.present = U##_PR_b;                                           \
        g.choice.b = f.choice.b = 5;                                    \
        same(&asn_DEF_##T, &g, &asn_DEF_##U, &f);                       \
        g.present = T##_PR_c;                                           \
        f.present = U##_PR_c;                                           \
        g.choice.c = f.choice.c = 1;                                    \
        same(&asn_DEF_##T, &g, &asn_DEF_##U, &f);                       \
        g.present = T##_PR_d;                                           \
        f.present = U##_PR_d;                                           \
        g.choice.d = f.choice.d = 200;                                  \
        same(&asn_DEF_##T, &g, &asn_DEF_##U, &f);                       \
        memset(&g.choice, 0, sizeof(g.choice));                         \
        memset(&f.choice, 0, sizeof(f.choice));                         \
        g.present = T##_PR_e;                                           \
        f.present = U##_PR_e;                                           \
        assert(OCTET_STRING_fromString(&g.choice.e, "hi") == 0);        \
        assert(OCTET_STRING_fromString(&f.choice.e, "hi") == 0);        \
        same(&asn_DEF_##T, &g, &asn_DEF_##U, &f);                       \
        ASN_STRUCT_RESET(asn_DEF_##T, &g);                              \
        ASN_STRUCT_RESET(asn_DEF_##U, &f);                              \
    } while(0)

int
main() {
    G_t g;
    EG_t eg;

    VALUES(G, F);
    VALUES(EG, EF);

    /*
     * d = 200, the second extension addition. PER (X.691 #23.5, #23.8,
     * #11.2): extension bit 1, normally small number 1 (0 000001), then an
     * open type of one octet. OER (X.696 #20): the tag [3] of d in one
     * octet (#8.7), then an open type.
     */
    memset(&g, 0, sizeof(g));
    g.present = G_PR_d;
    g.choice.d = 200;
    bytes(&asn_DEF_G, &g, ATS_UNALIGNED_BASIC_PER, "\x81\x01\xc8", 3);
    bytes(&asn_DEF_G, &g, ATS_ALIGNED_BASIC_PER, "\x81\x01\xc8", 3);
    bytes(&asn_DEF_G, &g, ATS_CANONICAL_OER, "\x83\x01\xc8", 3);
    bytes(&asn_DEF_G, &g, ATS_DER, "\x83\x02\x00\xc8", 4);

    memset(&eg, 0, sizeof(eg));
    eg.present = EG_PR_d;
    eg.choice.d = 200;
    bytes(&asn_DEF_EG, &eg, ATS_UNALIGNED_BASIC_PER, "\x81\x01\xc8", 3);
    bytes(&asn_DEF_EG, &eg, ATS_CANONICAL_OER, "\x88\x01\xc8", 3);

    return 0;
}
