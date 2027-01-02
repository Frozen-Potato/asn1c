#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <Wide.h>
#include <Open.h>
#include <High.h>
#include <Holder.h>
#include <Many.h>
#include <Pick.h>
#include <Signed.h>
#include <SignedHolder.h>
#include <SignedMany.h>
#include <SignedPick.h>

static const enum asn_transfer_syntax rules[] = {
    ATS_DER, ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
    ATS_CANONICAL_OER, ATS_CANONICAL_XER
};
#define NRULES (sizeof(rules) / sizeof(rules[0]))

/* Encode sv as svtd, decode the octets as td */
static enum asn_dec_rval_code_e
transcode(enum asn_transfer_syntax syntax, const asn_TYPE_descriptor_t *svtd,
          const void *sv, const asn_TYPE_descriptor_t *td, void **st) {
    uint8_t buf[256];
    asn_enc_rval_t er =
        asn_encode_to_buffer(0, syntax, svtd, sv, buf, sizeof(buf));
    assert(er.encoded > 0 && (size_t)er.encoded <= sizeof(buf));
    return asn_decode(0, syntax, td, st, buf, er.encoded).code;
}

static void
same(const asn_TYPE_descriptor_t *td, const void *sv) {
    size_t i;
    for(i = 0; i < NRULES; i++) {
        void *st = 0;
        assert(transcode(rules[i], td, sv, td, &st) == RC_OK);
        assert(td->op->compare_struct(td, sv, st) == 0);
        ASN_STRUCT_FREE(*td, st);
    }
}

static void
refused(const asn_TYPE_descriptor_t *svtd, const void *sv,
        const asn_TYPE_descriptor_t *td) {
    size_t i;
    for(i = 0; i < NRULES; i++) {
        void *st = 0;
        assert(transcode(rules[i], svtd, sv, td, &st) == RC_FAIL);
        ASN_STRUCT_FREE(*td, st);
    }
}

int
main(void) {
    static const asn_uint_t values[] = {
        0, 10, 127, 128, 255, 300, 65535, 2147483648u, 4294967295u,
        4294967296u, (asn_uint_t)INT64_MAX, (asn_uint_t)INT64_MAX + 1,
        UINT64_MAX
    };
    static const asn_int_t negative[] = {-1, -128, -129, -65536, INT64_MIN};
    size_t i;

    for(i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
        Wide_t w = values[i];
        asn_uint_t *element;
        Holder_t h;
        Many_t m;
        Pick_t p;

        same(&asn_DEF_Wide, &w);
        same(&asn_DEF_Open, &w);
        same(&asn_DEF_High, &w);

        memset(&h, 0, sizeof(h));
        h.a = values[i];
        h.b = &w;
        same(&asn_DEF_Holder, &h);

        memset(&m, 0, sizeof(m));
        element = &w;
        assert(ASN_SEQUENCE_ADD(&m.list, element) == 0);
        same(&asn_DEF_Many, &m);
        asn_sequence_empty(&m.list);

        memset(&p, 0, sizeof(p));
        p.present = Pick_PR_a;
        p.choice.a = values[i];
        same(&asn_DEF_Pick, &p);
    }

    for(i = 0; i < sizeof(negative) / sizeof(negative[0]); i++) {
        Signed_t s = negative[i];
        asn_int_t *element = &s;
        SignedHolder_t h;
        SignedMany_t m;
        SignedPick_t p;

        refused(&asn_DEF_Signed, &s, &asn_DEF_Wide);
        refused(&asn_DEF_Signed, &s, &asn_DEF_Open);
        refused(&asn_DEF_Signed, &s, &asn_DEF_High);

        memset(&h, 0, sizeof(h));
        h.a = negative[i];
        refused(&asn_DEF_SignedHolder, &h, &asn_DEF_Holder);
        h.a = 11;   /* outside both roots */
        h.b = &s;
        refused(&asn_DEF_SignedHolder, &h, &asn_DEF_Holder);

        memset(&m, 0, sizeof(m));
        assert(ASN_SEQUENCE_ADD(&m.list, element) == 0);
        refused(&asn_DEF_SignedMany, &m, &asn_DEF_Many);
        asn_sequence_empty(&m.list);

        memset(&p, 0, sizeof(p));
        p.present = SignedPick_PR_a;
        p.choice.a = negative[i];
        refused(&asn_DEF_SignedPick, &p, &asn_DEF_Pick);
    }

    printf("OK\n");
    return 0;
}
