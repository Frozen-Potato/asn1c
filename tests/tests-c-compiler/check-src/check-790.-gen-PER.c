/*
 * A CharacterStringList DEFAULT of a character string member gets the default
 * callbacks of the quoted string with the same characters, so the member is
 * omitted when it equals the default (X.680 25.12, X.690 11.5, X.691 19.5) and
 * an absent member takes the default (see 790-default-charlist-callbacks-OK.asn1).
 */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <S.h>

static OCTET_STRING_t *
new_string(const char *buf, size_t size) {
    OCTET_STRING_t *os = OCTET_STRING_new_fromBuf(&asn_DEF_OCTET_STRING, buf, (int)size);
    assert(os != 0);
    return os;
}

static int
is_string(const OCTET_STRING_t *os, const char *buf, size_t size) {
    return os && os->size == (size_t)size && memcmp(os->buf, buf, size) == 0;
}

int
main(void) {
    S_t s;
    S_t *back = 0;
    uint8_t buf[64];
    asn_enc_rval_t er;
    asn_dec_rval_t dr;
    /* the SEQUENCE with n = 5 and every other member at its default */
    static const uint8_t omitted[] = { 0x30, 0x03, 0x85, 0x01, 0x05 };
    static const uint8_t present[] = { 0x30, 0x07, 0x80, 0x02, 'z', 'z', 0x85, 0x01, 0x05 };
    int i;

    /* all five members have the callbacks */
    for(i = 0; i < 5; i++) {
        assert(asn_DEF_S.elements[i].default_value_cmp != 0);
        assert(asn_DEF_S.elements[i].default_value_set != 0);
    }
    assert(asn_DEF_S.elements[5].default_value_cmp == 0);

    memset(&s, 0, sizeof(s));
    s.a = new_string("abx", 3);
    s.b = new_string("abx", 3);
    s.c = new_string("abx", 3);
    s.d = new_string("\0a\1\1", 4);
    s.e = new_string("aba", 3);
    s.n = 5;

    /* each member equal to its default is omitted */
    er = der_encode_to_buffer(&asn_DEF_S, &s, buf, sizeof(buf));
    assert(er.encoded == (ssize_t)sizeof(omitted));
    assert(memcmp(buf, omitted, sizeof(omitted)) == 0);

    /* one that differs is encoded */
    ASN_STRUCT_FREE(asn_DEF_UTF8String, s.a);
    s.a = new_string("zz", 2);
    er = der_encode_to_buffer(&asn_DEF_S, &s, buf, sizeof(buf));
    assert(er.encoded == (ssize_t)sizeof(present));
    assert(memcmp(buf, present, sizeof(present)) == 0);
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_S, &s);

    /* an absent member takes the default */
    dr = ber_decode(0, &asn_DEF_S, (void **)&back, omitted, sizeof(omitted));
    assert(dr.code == RC_OK);
    assert(is_string(back->a, "abx", 3));
    assert(is_string(back->b, "abx", 3));
    assert(is_string(back->c, "abx", 3));
    assert(is_string(back->d, "\0a\1\1", 4));
    assert(is_string(back->e, "aba", 3));
    ASN_STRUCT_FREE(asn_DEF_S, back);

    puts("PASS: CharacterStringList DEFAULT callbacks");
    return 0;
}
