#undef NDEBUG
#include <assert.h>
#include <string.h>

#include <H1.h>
#include <H4.h>
#include <H5a.h>
#include <H5b.h>
#include <H6.h>
#include <H7.h>
#include <H8a.h>
#include <H8b.h>
#include <H10.h>
#include <HClash.h>
#include <HObjSet.h>
#include <asn_application.h>

static void
roundtrip(asn_TYPE_descriptor_t *td, void *src, void **dst_out) {
    enum asn_transfer_syntax syns[] = {
        ATS_DER,
        ATS_UNALIGNED_BASIC_PER,
        ATS_CANONICAL_OER,
        ATS_BASIC_XER
    };
    size_t i;
    for(i = 0; i < sizeof(syns) / sizeof(syns[0]); i++) {
        asn_encode_to_new_buffer_result_t er =
            asn_encode_to_new_buffer(NULL, syns[i], td, src);
        asn_dec_rval_t dr;
        void *dst = NULL;
        assert(er.result.encoded > 0 && er.buffer != NULL);
        dr = asn_decode(NULL, syns[i], td, &dst, er.buffer, er.result.encoded);
        assert(dr.code == RC_OK && dst != NULL);
        if(i == 0 && dst_out) {
            *dst_out = dst;
        } else {
            ASN_STRUCT_FREE(*td, dst);
        }
        FREEMEM(er.buffer);
    }
}

int
main(void) {
    {
        H1_t v;
        H1_t *dec = NULL;
        memset(&v, 0, sizeof(v));
        v.r.x.x = 42;
        roundtrip(&asn_DEF_H1, &v, (void **)&dec);
        assert(dec->r.x.x == 42);
        ASN_STRUCT_FREE(asn_DEF_H1, dec);
    }
    {
        H4_t v;
        H4_t *dec = NULL;
        memset(&v, 0, sizeof(v));
        v.x.x = 17;
        roundtrip(&asn_DEF_H4, &v, (void **)&dec);
        assert(dec->x.x == 17);
        ASN_STRUCT_FREE(asn_DEF_H4, dec);
    }
    {
        H5a_t v;
        H5b_t vb;
        struct P_P1 *itema;
        struct P_P2 *itemb;
        H5a_t *deca = NULL;
        H5b_t *decb = NULL;
        memset(&v, 0, sizeof(v));
        memset(&vb, 0, sizeof(vb));
        itema = CALLOC(1, sizeof(*itema));
        itemb = CALLOC(1, sizeof(*itemb));
        assert(itema && itemb);
        itema->x.x = 99;
        itemb->x.x = 1;
        assert(ASN_SEQUENCE_ADD(&v.list, itema) == 0);
        assert(ASN_SEQUENCE_ADD(&vb.list, itemb) == 0);
        roundtrip(&asn_DEF_H5a, &v, (void **)&deca);
        roundtrip(&asn_DEF_H5b, &vb, (void **)&decb);
        assert(deca->list.count == 1 && deca->list.array[0]->x.x == 99);
        assert(decb->list.count == 1 && decb->list.array[0]->x.x != 0);
        ASN_STRUCT_FREE(asn_DEF_H5a, deca);
        ASN_STRUCT_FREE(asn_DEF_H5b, decb);
        ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_H5a, &v);
        ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_H5b, &vb);
    }
    {
        H6_t v;
        H6_t *dec = NULL;
        memset(&v, 0, sizeof(v));
        v.r.x.x.x = 123;
        roundtrip(&asn_DEF_H6, &v, (void **)&dec);
        assert(dec->r.x.x.x == 123);
        ASN_STRUCT_FREE(asn_DEF_H6, dec);
    }
    {
        H7_t v;
        H7_t *dec = NULL;
        struct PSZ_P1 *inner;
        asn_int_t *elem;
        memset(&v, 0, sizeof(v));
        inner = CALLOC(1, sizeof(*inner));
        elem = CALLOC(1, sizeof(*elem));
        assert(inner && elem);
        *elem = 55;
        assert(ASN_SEQUENCE_ADD(&inner->list, elem) == 0);
        assert(ASN_SEQUENCE_ADD(&v.r.list, inner) == 0);
        roundtrip(&asn_DEF_H7, &v, (void **)&dec);
        assert(dec->r.list.count == 1);
        assert(dec->r.list.array[0]->list.count == 1);
        assert(*dec->r.list.array[0]->list.array[0] == 55);
        ASN_STRUCT_FREE(asn_DEF_H7, dec);
        ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_H7, &v);
    }
    {
        H8a_t va;
        H8b_t vb;
        H8a_t *deca = NULL;
        H8b_t *decb = NULL;
        memset(&va, 0, sizeof(va));
        memset(&vb, 0, sizeof(vb));
        va.present = Q8_P0_PR_r;
        va.choice.r.x.x = 77;
        vb.present = Q8_P1_PR_r;
        vb.choice.r.x.x.x = 1;
        roundtrip(&asn_DEF_H8a, &va, (void **)&deca);
        roundtrip(&asn_DEF_H8b, &vb, (void **)&decb);
        assert(deca->present == Q8_P0_PR_r && deca->choice.r.x.x == 77);
        assert(decb->present == Q8_P1_PR_r && decb->choice.r.x.x.x != 0);
        ASN_STRUCT_FREE(asn_DEF_H8a, deca);
        ASN_STRUCT_FREE(asn_DEF_H8b, decb);
    }
    {
        H10_t v;
        H10_t *dec = NULL;
        memset(&v, 0, sizeof(v));
        v.r.x.p.x = 88;
        roundtrip(&asn_DEF_H10, &v, (void **)&dec);
        assert(dec->r.x.p.x == 88);
        ASN_STRUCT_FREE(asn_DEF_H10, dec);
    }
    {
        HClash_t v;
        HClash_t *dec = NULL;
        memset(&v, 0, sizeof(v));
        v.r.x.x = 33;
        roundtrip(&asn_DEF_HClash, &v, (void **)&dec);
        assert(dec->r.x.x == 33);
        ASN_STRUCT_FREE(asn_DEF_HClash, dec);
    }
    {
        HObjSet_t v;
        HObjSet_t *dec = NULL;
        memset(&v, 0, sizeof(v));
        v.f.i = 1;
        v.f.v.present = v_PR_INTEGER;
        v.f.v.choice.INTEGER = 5;
        roundtrip(&asn_DEF_HObjSet, &v, (void **)&dec);
        assert(dec->f.i == 1);
        assert(dec->f.v.present == v_PR_INTEGER);
        assert(dec->f.v.choice.INTEGER == 5);
        ASN_STRUCT_FREE(asn_DEF_HObjSet, dec);
    }
    return 0;
}
