#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include <B.h>
#include <N.h>
#include <I.h>
#include <E.h>
#include <R.h>
#include <Bs.h>
#include <O.h>
#include <U.h>
#include <V.h>
#include <Bm.h>
#include <Us.h>
#include <Oid.h>
#include <S.h>
#include <X.h>

static enum asn_dec_rval_code_e
decode(asn_TYPE_descriptor_t *td, const uint8_t *buf, size_t size) {
    void *st = 0;
    asn_dec_rval_t rv = ber_decode(0, td, &st, buf, size);
    if(rv.code == RC_OK) assert(rv.consumed == size);
    ASN_STRUCT_FREE(*td, st);
    return rv.code;
}

/* X.690 8.1.3.2 a): a primitive encoding has a definite length */
static void
primitive(asn_TYPE_descriptor_t *td, uint8_t tag) {
    uint8_t buf[] = {0, 0x80, 0, 0};
    buf[0] = tag;
    assert(decode(td, buf, 2) == RC_FAIL);
    assert(decode(td, buf, 4) == RC_FAIL);
}

#define OK(td, ...)                                           \
    do {                                                      \
        const uint8_t b_[] = {__VA_ARGS__};                   \
        assert(decode(&asn_DEF_##td, b_, sizeof(b_)) == RC_OK); \
    } while(0)
#define BAD(td, ...)                                            \
    do {                                                        \
        const uint8_t b_[] = {__VA_ARGS__};                     \
        assert(decode(&asn_DEF_##td, b_, sizeof(b_)) == RC_FAIL); \
    } while(0)

int
main(void) {
    primitive(&asn_DEF_B, 0x01);
    primitive(&asn_DEF_I, 0x02);
    primitive(&asn_DEF_Bs, 0x03);
    primitive(&asn_DEF_O, 0x04);
    primitive(&asn_DEF_N, 0x05);
    primitive(&asn_DEF_Oid, 0x06);
    primitive(&asn_DEF_R, 0x09);
    primitive(&asn_DEF_E, 0x0a);
    primitive(&asn_DEF_U, 0x0c);
    primitive(&asn_DEF_V, 0x1a);
    primitive(&asn_DEF_Us, 0x1c);
    primitive(&asn_DEF_Bm, 0x1e);

    /* Definite lengths, short and long */
    OK(N, 0x05, 0x00);
    OK(N, 0x05, 0x81, 0x00);
    OK(O, 0x04, 0x00);
    OK(O, 0x04, 0x81, 0x01, 'a');
    OK(O, 0x04, 0x82, 0x00, 0x01, 'a');
    OK(R, 0x09, 0x00);
    OK(U, 0x0c, 0x00);

    /* Constructed strings may be indefinite (8.7) */
    OK(O, 0x24, 0x80, 0x04, 0x01, 'a', 0x00, 0x00);
    OK(O, 0x24, 0x80, 0x24, 0x80, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00);
    OK(U, 0x2c, 0x80, 0x04, 0x01, 'a', 0x00, 0x00);
    /* ... but their primitive segments may not */
    BAD(O, 0x24, 0x80, 0x04, 0x80, 0x00, 0x00, 0x00, 0x00);
    BAD(O, 0x24, 0x04, 0x04, 0x80, 0x00, 0x00);

    /* EXPLICIT tag, ANY and an unknown extension, which is skipped */
    OK(X, 0x30, 0x80, 0xa0, 0x80, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00);
    OK(X, 0x30, 0x08, 0xa0, 0x02, 0x04, 0x00, 0xa1, 0x02, 0x05, 0x00);
    BAD(X, 0x30, 0x06, 0xa0, 0x02, 0x04, 0x80, 0x00, 0x00);
    BAD(X, 0x30, 0x80, 0xa0, 0x02, 0x04, 0x00,
        0xa1, 0x80, 0x05, 0x80, 0x00, 0x00, 0x00, 0x00);
    OK(S, 0x30, 0x80, 0x00, 0x00);
    OK(S, 0x30, 0x04, 0x81, 0x02, 0x00, 0x00);
    OK(S, 0x30, 0x06, 0xa1, 0x80, 0x05, 0x00, 0x00, 0x00);
    BAD(S, 0x30, 0x02, 0x81, 0x80);
    BAD(S, 0x30, 0x80, 0x81, 0x80, 0x00, 0x00, 0x00, 0x00);
    BAD(S, 0x30, 0x06, 0xa1, 0x80, 0x05, 0x80, 0x00, 0x00);

    printf("OK\n");
    return 0;
}
