#undef NDEBUG
#include <assert.h>
#include <string.h>

#include <S.h>
#include <asn_application.h>

static void
check_roundtrip(enum asn_transfer_syntax syn) {
    S_t src;
    S_t *dst = NULL;
    asn_encode_to_new_buffer_result_t er;
    asn_dec_rval_t dr;

    memset(&src, 0, sizeof(src));
    /* Leave b and o NULL (absent): encoder omits them, decoder fills DEFAULT ''B / ''H. */
    er = asn_encode_to_new_buffer(NULL, syn, &asn_DEF_S, &src);
    assert(er.result.encoded > 0 && er.buffer != NULL);

    dr = asn_decode(NULL, syn, &asn_DEF_S, (void **)&dst, er.buffer, er.result.encoded);
    assert(dr.code == RC_OK && dst != NULL);
    assert(dst->b != NULL && dst->b->size == 0 && dst->b->bits_unused == 0);
    assert(dst->o != NULL && dst->o->size == 0);
    ASN_STRUCT_FREE(asn_DEF_S, dst);
    FREEMEM(er.buffer);

    /* Explicit zero-length values equal the DEFAULT: also roundtrip to zero-length. */
    src.b = CALLOC(1, sizeof(*src.b));
    src.o = CALLOC(1, sizeof(*src.o));
    assert(src.b && src.o);
    src.b->buf = MALLOC(1);
    src.o->buf = MALLOC(1);
    assert(src.b->buf && src.o->buf);
    src.b->buf[0] = 0;
    src.o->buf[0] = 0;
    src.b->size = 0;
    src.b->bits_unused = 0;
    src.o->size = 0;

    er = asn_encode_to_new_buffer(NULL, syn, &asn_DEF_S, &src);
    assert(er.result.encoded > 0 && er.buffer != NULL);

    dst = NULL;
    dr = asn_decode(NULL, syn, &asn_DEF_S, (void **)&dst, er.buffer, er.result.encoded);
    assert(dr.code == RC_OK && dst != NULL);
    assert(dst->b != NULL && dst->b->size == 0 && dst->b->bits_unused == 0);
    assert(dst->o != NULL && dst->o->size == 0);
    ASN_STRUCT_FREE(asn_DEF_S, dst);
    FREEMEM(er.buffer);

    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_S, &src);
}

int
main(void) {
    check_roundtrip(ATS_DER);
    check_roundtrip(ATS_CANONICAL_OER);
    check_roundtrip(ATS_UNALIGNED_BASIC_PER);
    check_roundtrip(ATS_ALIGNED_BASIC_PER);
    check_roundtrip(ATS_BASIC_XER);
    check_roundtrip(ATS_JER);
    return 0;
}
