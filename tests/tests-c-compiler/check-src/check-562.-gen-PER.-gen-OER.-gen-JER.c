#undef NDEBUG
#include <assert.h>
#include <string.h>

#include <SeqGClosed.h>
#include <SeqGExt.h>
#include <SeqGOrder.h>
#include <SeqU.h>
#include <asn_application.h>

static void
check_seq_gclosed(enum asn_transfer_syntax syn) {
    SeqGClosed_t s;
    SeqGClosed_t *dst = NULL;
    asn_encode_to_new_buffer_result_t er, er2;
    asn_dec_rval_t dr;

    memset(&s, 0, sizeof(s));
    assert(OCTET_STRING_fromBuf(&s.id, "20240315123456+0100", -1) == 0);
    s.vc.present = vc_PR_BOOLEAN;
    s.vc.choice.BOOLEAN = 1;
    assert(asn_check_constraints(&asn_DEF_SeqGClosed, &s, NULL, NULL) == 0);

    er = asn_encode_to_new_buffer(NULL, syn, &asn_DEF_SeqGClosed, &s);
    assert(er.result.encoded > 0 && er.buffer != NULL);

    dr = asn_decode(NULL, syn, &asn_DEF_SeqGClosed, (void **)&dst,
                    er.buffer, (size_t)er.result.encoded);
    assert(dr.code == RC_OK && dst != NULL);
    assert(dst->vc.present == vc_PR_BOOLEAN);
    assert(dst->vc.choice.BOOLEAN != 0);
    assert(asn_check_constraints(&asn_DEF_SeqGClosed, dst, NULL, NULL) == 0);

    er2 = asn_encode_to_new_buffer(NULL, syn, &asn_DEF_SeqGClosed, dst);
    assert(er2.result.encoded == er.result.encoded && er2.buffer != NULL);
    assert(memcmp(er2.buffer, er.buffer, (size_t)er.result.encoded) == 0);

    FREEMEM(er2.buffer);
    ASN_STRUCT_FREE(asn_DEF_SeqGClosed, dst);
    FREEMEM(er.buffer);
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_SeqGClosed, &s);

    /* Fraction of an hour id: 2024031512.5Z == 20240315123000Z */
    memset(&s, 0, sizeof(s));
    assert(OCTET_STRING_fromBuf(&s.id, "20240315123000Z", -1) == 0);
    s.vc.present = vc_PR_INTEGER_0_100_;
    s.vc.choice.INTEGER_0_100_ = 42;
    assert(asn_check_constraints(&asn_DEF_SeqGClosed, &s, NULL, NULL) == 0);

    er = asn_encode_to_new_buffer(NULL, syn, &asn_DEF_SeqGClosed, &s);
    assert(er.result.encoded > 0 && er.buffer != NULL);
    dst = NULL;
    dr = asn_decode(NULL, syn, &asn_DEF_SeqGClosed, (void **)&dst,
                    er.buffer, (size_t)er.result.encoded);
    assert(dr.code == RC_OK && dst != NULL);
    assert(dst->vc.present == vc_PR_INTEGER_0_100_);
    assert(dst->vc.choice.INTEGER_0_100_ == 42);
    ASN_STRUCT_FREE(asn_DEF_SeqGClosed, dst);
    FREEMEM(er.buffer);
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_SeqGClosed, &s);
}

static void
check_seq_gext(enum asn_transfer_syntax syn) {
    SeqGExt_t s;
    SeqGExt_t *dst = NULL;
    asn_encode_to_new_buffer_result_t er;
    asn_dec_rval_t dr;

    memset(&s, 0, sizeof(s));
    assert(OCTET_STRING_fromBuf(&s.id, "20240315113456.1234567891234Z", -1) == 0);
    s.ve.present = ve_PR_INTEGER_0_100_;
    s.ve.choice.INTEGER_0_100_ = 77;
    er = asn_encode_to_new_buffer(NULL, syn, &asn_DEF_SeqGExt, &s);
    assert(er.result.encoded > 0 && er.buffer != NULL);
    dr = asn_decode(NULL, syn, &asn_DEF_SeqGExt, (void **)&dst,
                    er.buffer, (size_t)er.result.encoded);
    assert(dr.code == RC_OK && dst != NULL);
    assert(dst->ve.present == ve_PR_INTEGER_0_100_);
    assert(dst->ve.choice.INTEGER_0_100_ == 77);
    ASN_STRUCT_FREE(asn_DEF_SeqGExt, dst);
    FREEMEM(er.buffer);
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_SeqGExt, &s);
}

static void
check_seq_u(enum asn_transfer_syntax syn) {
    SeqU_t s;
    SeqU_t *dst = NULL;
    asn_encode_to_new_buffer_result_t er;
    asn_dec_rval_t dr;

    memset(&s, 0, sizeof(s));
    assert(OCTET_STRING_fromBuf(&s.id, "2403151234+0100", -1) == 0);
    s.vu.present = vu_PR_BOOLEAN;
    s.vu.choice.BOOLEAN = 1;
    assert(asn_check_constraints(&asn_DEF_SeqU, &s, NULL, NULL) == 0);
    er = asn_encode_to_new_buffer(NULL, syn, &asn_DEF_SeqU, &s);
    assert(er.result.encoded > 0 && er.buffer != NULL);
    dr = asn_decode(NULL, syn, &asn_DEF_SeqU, (void **)&dst,
                    er.buffer, (size_t)er.result.encoded);
    assert(dr.code == RC_OK && dst != NULL);
    assert(dst->vu.present == vu_PR_BOOLEAN);
    assert(dst->vu.choice.BOOLEAN != 0);
    ASN_STRUCT_FREE(asn_DEF_SeqU, dst);
    FREEMEM(er.buffer);
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_SeqU, &s);
}

static void
check_order(void) {
    /* Row 0 is "20240315113456Z" (BOOLEAN), Row 1 is "20240315123456+0100" (INTEGER).
     * Under Basic XER (preserves spelling), "20240315123456+0100" must select Row 1!
     * Under DER ("20240315113456Z"), it must select Row 0! */
    SeqGOrder_t s;
    SeqGOrder_t *dst = NULL;
    asn_encode_to_new_buffer_result_t er;
    asn_dec_rval_t dr;

    memset(&s, 0, sizeof(s));
    assert(OCTET_STRING_fromBuf(&s.id, "20240315123456+0100", -1) == 0);
    s.vo.present = vo_PR_INTEGER_0_100_;
    s.vo.choice.INTEGER_0_100_ = 13;
    er = asn_encode_to_new_buffer(NULL, ATS_BASIC_XER, &asn_DEF_SeqGOrder, &s);
    assert(er.result.encoded > 0 && er.buffer != NULL);
    dr = asn_decode(NULL, ATS_BASIC_XER, &asn_DEF_SeqGOrder, (void **)&dst,
                    er.buffer, (size_t)er.result.encoded);
    assert(dr.code == RC_OK && dst != NULL);
    assert(dst->vo.present == vo_PR_INTEGER_0_100_);
    assert(dst->vo.choice.INTEGER_0_100_ == 13);
    ASN_STRUCT_FREE(asn_DEF_SeqGOrder, dst);
    FREEMEM(er.buffer);
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_SeqGOrder, &s);
}

int
main(void) {
    static const enum asn_transfer_syntax syns[] = {
        ATS_DER,
        ATS_CANONICAL_XER,
        ATS_UNALIGNED_BASIC_PER,
        ATS_ALIGNED_BASIC_PER,
        ATS_CANONICAL_OER,
        ATS_JER
    };
    size_t i;

    for(i = 0; i < sizeof(syns) / sizeof(syns[0]); i++) {
        check_seq_gclosed(syns[i]);
        check_seq_gext(syns[i]);
        check_seq_u(syns[i]);
    }
    check_order();
    return 0;
}
