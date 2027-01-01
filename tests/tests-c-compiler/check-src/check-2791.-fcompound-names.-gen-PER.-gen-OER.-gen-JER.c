/*
 * A DEFAULT of an open type without a table constraint (module 2791). The C
 * value holds bytes, which do not say what type they are of but by the
 * universal tag in DER: only there is a value equal to the DEFAULT left out
 * (X.690 11.5). All else is written as it is, and nothing is filled in.
 */
#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <T.h>

/* Encode in syntax s: the bytes are in out, their number returned */
static size_t encode(enum asn_transfer_syntax s, const T_t *t,
                     unsigned char *out, size_t size) {
    asn_enc_rval_t er = asn_encode_to_buffer(0, s, &asn_DEF_T, t, out, size);
    assert(er.encoded >= 0 && (size_t)er.encoded <= size);
    return er.encoded;
}

/* The DER of the value which ber[] holds is der[] */
static void check_der(const void *ber, size_t n, const void *der, size_t m) {
    unsigned char out[128];
    T_t *t = 0;
    asn_dec_rval_t rv = ber_decode(0, &asn_DEF_T, (void **)&t, ber, n);

    assert(rv.code == RC_OK && rv.consumed == n);
    assert(encode(ATS_DER, t, out, sizeof(out)) == m && !memcmp(out, der, m));
    ASN_STRUCT_FREE(asn_DEF_T, t);
}

#define DER(in, out) check_der(in, sizeof(in) - 1, out, sizeof(out) - 1)

int main(void) {
    static const enum asn_transfer_syntax binary[] = {
        ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
        ATS_CANONICAL_OER};
    unsigned char buf[256], again[256];
    char octets[2] = {0x01, 0x05}; /* INTEGER 5, or OCTET STRING '05'H */
    T_t t, *q = 0;
    asn_dec_rval_t rv;
    size_t i, n;

    /* absent stays absent */
    DER("\x30\x00", "\x30\x00");
    /* INTEGER 5 is the DEFAULT of i, 6 and another type are not */
    DER("\x30\x05\xa0\x03\x02\x01\x05", "\x30\x00");
    DER("\x30\x05\xa0\x03\x02\x01\x06", "\x30\x05\xa0\x03\x02\x01\x06");
    DER("\x30\x05\xa0\x03\x0a\x01\x05", "\x30\x05\xa0\x03\x0a\x01\x05");
    DER("\x30\x05\xa0\x03\x04\x01\x05", "\x30\x05\xa0\x03\x04\x01\x05");
    /* every ENUMERATED has the same tag, every SEQUENCE too */
    DER("\x30\x05\xa1\x03\x0a\x01\x05", "\x30\x05\xa1\x03\x0a\x01\x05");
    DER("\x30\x07\xa2\x05\x30\x03\x80\x01\x05",
        "\x30\x07\xa2\x05\x30\x03\x80\x01\x05");
    /* OCTET STRING has a tag of its own */
    DER("\x30\x05\xa3\x03\x04\x01\x05", "\x30\x00");

    /* PER and OER: the octets do not say their type, they are written */
    for(i = 0; i < sizeof(binary) / sizeof(binary[0]); i++) {
        OPEN_TYPE_raw_t raw;
        memset(&t, 0, sizeof(t));
        memset(&raw, 0, sizeof(raw));
        raw.codec = binary[i] == ATS_CANONICAL_OER ? OPEN_TYPE_RAW_OER
                    : binary[i] == ATS_ALIGNED_CANONICAL_PER
                        ? OPEN_TYPE_RAW_APER
                        : OPEN_TYPE_RAW_UPER;
        raw.raw.buf = (uint8_t *)octets;
        raw.raw.size = sizeof(octets);
        t.i = &raw;
        n = encode(binary[i], &t, buf, sizeof(buf));
        rv = asn_decode(0, binary[i], &asn_DEF_T, (void **)&q, buf, n);
        assert(rv.code == RC_OK);
        assert(q->i && q->i->raw.size == sizeof(octets)
               && !memcmp(q->i->raw.buf, octets, sizeof(octets)));
        assert(encode(binary[i], q, again, sizeof(again)) == n
               && !memcmp(again, buf, n));
        ASN_STRUCT_FREE(asn_DEF_T, q);
        q = 0;
    }

    /* XER and JER write what they hold */
    {
        static const char xer[] = "<T><i><INTEGER>5</INTEGER></i></T>";
        static const char jer[] = "{\"i\":5}";
        rv = asn_decode(0, ATS_CANONICAL_XER, &asn_DEF_T, (void **)&q, xer,
                        sizeof(xer) - 1);
        assert(rv.code == RC_OK);
        assert(encode(ATS_CANONICAL_XER, q, buf, sizeof(buf))
                   == sizeof(xer) - 1
               && !memcmp(buf, xer, sizeof(xer) - 1));
        ASN_STRUCT_FREE(asn_DEF_T, q);
        q = 0;
        rv = asn_decode(0, ATS_JER_MINIFIED, &asn_DEF_T, (void **)&q, jer,
                        sizeof(jer) - 1);
        assert(rv.code == RC_OK);
        assert(encode(ATS_JER_MINIFIED, q, buf, sizeof(buf))
                   == sizeof(jer) - 1
               && !memcmp(buf, jer, sizeof(jer) - 1));
        ASN_STRUCT_FREE(asn_DEF_T, q);
    }
    return 0;
}
