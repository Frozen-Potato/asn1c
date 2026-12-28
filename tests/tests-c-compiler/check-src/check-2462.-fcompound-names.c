/*
 * 2462: the BER decoder refuses a BOOLEAN whose contents are not one octet
 * and a NULL with contents (X.690 8.2.1, 8.8.2).
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <B.h>
#include <N.h>
#include <EB.h>
#include <EN.h>
#include <IB.h>
#include <S.h>
#include <O.h>
#include <P.h>

/* The result code; *value is the BOOLEAN read by B, EB or IB */
static enum asn_dec_rval_code_e
decode(const asn_TYPE_descriptor_t *td, const unsigned char *buf, size_t size,
       int *value) {
    void *st = 0;
    asn_dec_rval_t rv = ber_decode(0, td, &st, buf, size);

    if(rv.code == RC_OK) {
        assert(rv.consumed == size);
        if(value) *value = *(BOOLEAN_t *)st;
    }
    ASN_STRUCT_FREE(*td, st);
    return rv.code;
}

/* A valid value: every shorter part of it asks for more data */
static void
valid(const asn_TYPE_descriptor_t *td, const unsigned char *buf, size_t size) {
    size_t i;

    assert(decode(td, buf, size, 0) == RC_OK);
    for(i = 0; i < size; i++) {
        unsigned char part[64];
        memcpy(part, buf, i);
        assert(decode(td, part, i, 0) == RC_WMORE);
    }
}

#define VALID(t, ...)                              \
    do {                                           \
        const unsigned char x[] = {__VA_ARGS__};   \
        valid(&asn_DEF_##t, x, sizeof(x));         \
    } while(0)
#define INVALID(t, ...)                                       \
    do {                                                      \
        const unsigned char x[] = {__VA_ARGS__};              \
        assert(decode(&asn_DEF_##t, x, sizeof(x), 0) == RC_FAIL); \
    } while(0)

/* Which of the two types of one key value is read */
static void
open_types(const unsigned char *buf, size_t size, int present) {
    O_t *o = 0;
    asn_dec_rval_t rv = ber_decode(0, &asn_DEF_O, (void **)&o, buf, size);

    assert(rv.code == RC_OK && rv.consumed == size);
    assert((int)o->t.present == present);
    if(present == O__t_PR_SEQUENCE_a_OCTET_STRING_) {
        OCTET_STRING_t *a = &o->t.choice.SEQUENCE_a_OCTET_STRING_.a;
        assert(a->size == 2 && memcmp(a->buf, "AB", 2) == 0);
    }
    ASN_STRUCT_FREE(asn_DEF_O, o);
}

int
main(void) {
    static const unsigned char t[] = {0x01, 0x01, 0x02};
    static const unsigned char os[] = {0x30, 0x0b, 0x80, 0x01, 0x06, 0xa1,
                                       0x06, 0x30, 0x04, 0x80, 0x02, 0x41,
                                       0x42};
    static const unsigned char os_indef[] = {
        0x30, 0x80, 0x80, 0x01, 0x06, 0xa1, 0x80, 0x30, 0x80, 0x80,
        0x02, 0x41, 0x42, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    static const unsigned char bo[] = {0x30, 0x0a, 0x80, 0x01, 0x06, 0xa1,
                                       0x05, 0x30, 0x03, 0x80, 0x01, 0xff};
    int v = 0;
    P_t *p = 0;
    asn_dec_rval_t rv;

    /* Any octet which is not zero is TRUE (8.2.2) */
    assert(decode(&asn_DEF_B, t, sizeof(t), &v) == RC_OK && v);
    VALID(B, 0x01, 0x01, 0x00);
    VALID(B, 0x01, 0x81, 0x01, 0xff);
    VALID(N, 0x05, 0x00);
    VALID(N, 0x05, 0x81, 0x00);
    VALID(IB, 0x83, 0x01, 0xff);
    VALID(S, 0x30, 0x05, 0x80, 0x01, 0xff, 0x81, 0x00);
    VALID(S, 0x30, 0x80, 0x80, 0x01, 0xff, 0x81, 0x00, 0x00, 0x00);

    /* EXPLICIT tags */
    VALID(EB, 0xa1, 0x03, 0x01, 0x01, 0xff);
    VALID(EB, 0xa1, 0x80, 0x01, 0x01, 0xff, 0x00, 0x00);
    VALID(EN, 0xa2, 0x02, 0x05, 0x00);
    VALID(EN, 0xa2, 0x80, 0x05, 0x00, 0x00, 0x00);

    INVALID(B, 0x01, 0x00);
    INVALID(B, 0x01, 0x02, 0x00, 0x00);
    INVALID(B, 0x01, 0x02, 0x00, 0x01);
    INVALID(N, 0x05, 0x01, 0x41);
    INVALID(IB, 0x83, 0x00);
    INVALID(IB, 0x83, 0x02, 0x00, 0x00);
    INVALID(S, 0x30, 0x02, 0x80, 0x00);
    INVALID(S, 0x30, 0x04, 0x80, 0x02, 0x41, 0x42);
    INVALID(S, 0x30, 0x06, 0x80, 0x01, 0xff, 0x81, 0x01, 0x41);
    INVALID(EB, 0xa1, 0x80, 0x01, 0x00, 0x00, 0x00);
    INVALID(EB, 0xa1, 0x80, 0x01, 0x02, 0x00, 0x00, 0x00, 0x00);
    INVALID(EN, 0xa2, 0x80, 0x05, 0x01, 0x41, 0x00, 0x00);
    /* The length tells: the contents are not waited for */
    INVALID(B, 0x01, 0x02);
    INVALID(N, 0x05, 0x01);

    /* The encodings are primitive (8.2.1, 8.8.1) */
    INVALID(B, 0x21, 0x03, 0x01, 0x01, 0xff);
    INVALID(B, 0x21, 0x80, 0x01, 0x01, 0xff, 0x00, 0x00);
    INVALID(N, 0x25, 0x00);
    INVALID(N, 0x25, 0x80, 0x00, 0x00);

    /* A value of the second type is not read as one of the first */
    open_types(os, sizeof(os), O__t_PR_SEQUENCE_a_OCTET_STRING_);
    open_types(os_indef, sizeof(os_indef), O__t_PR_SEQUENCE_a_OCTET_STRING_);
    open_types(bo, sizeof(bo), O__t_PR_SEQUENCE_a_BOOLEAN_);

    {
        static const unsigned char in[] = {0x30, 0x0a, 0x80, 0x01, 0x07, 0xa1,
                                           0x05, 0x30, 0x03, 0x80, 0x01, 0x41};
        rv = ber_decode(0, &asn_DEF_P, (void **)&p, in, sizeof(in));
        assert(rv.code == RC_OK && rv.consumed == sizeof(in));
        assert(p->t.present == P__t_PR_SEQUENCE_a_INTEGER_);
        ASN_STRUCT_FREE(asn_DEF_P, p);
    }

    return 0;
}
