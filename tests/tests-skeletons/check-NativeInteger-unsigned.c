/*
 * A native INTEGER held in an unsigned type (specifics->field_unsigned) must
 * reject a negative value in BER, XER and JER, and still read every magnitude
 * in 0..2^64-1. A signed native type must still read negative values.
 */
#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>

#include <asn_internal.h>
#include <asn_application.h>
#include <NativeInteger.h>

#ifdef ASN_DISABLE_JER_SUPPORT
#error This test must be built with ASN_ENABLE_JER_SUPPORT
#endif

static const asn_INTEGER_specifics_t uspecs = {0, 0, 0, 0, 0, 8, 1};
static const asn_INTEGER_specifics_t sspecs = {0, 0, 0, 0, 0, 8, 0};

static asn_TYPE_descriptor_t utd;
static asn_TYPE_descriptor_t std_;

static int
dec(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats, const void *buf,
    size_t len, uint64_t *out) {
    void *p = 0;
    asn_dec_rval_t rv = asn_decode(0, ats, td, &p, buf, len);
    if(rv.code == RC_OK) {
        *out = *(const uint64_t *)p;
    }
    if(p) ASN_STRUCT_FREE(*td, p);
    return rv.code == RC_OK;
}

static void
ber_ok(asn_TYPE_descriptor_t *td, const char *hex_bytes, size_t n,
       uint64_t expect) {
    uint64_t v = 0;
    int ok = dec(td, ATS_BER, hex_bytes, n, &v);
    printf("BER len %lu: ok=%d value=%" PRIu64 "\n", (unsigned long)n, ok, v);
    assert(ok && v == expect);
}

static void
ber_bad(asn_TYPE_descriptor_t *td, const char *bytes, size_t n) {
    uint64_t v = 0;
    int ok = dec(td, ATS_BER, bytes, n, &v);
    printf("BER len %lu: expected failure, ok=%d\n", (unsigned long)n, ok);
    assert(!ok);
}

static void
text_ok(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
        const char *text, uint64_t expect) {
    uint64_t v = 0;
    int ok = dec(td, ats, text, strlen(text), &v);
    printf("text [%s]: ok=%d value=%" PRIu64 "\n", text, ok, v);
    assert(ok && v == expect);
}

static void
text_bad(asn_TYPE_descriptor_t *td, enum asn_transfer_syntax ats,
         const char *text) {
    uint64_t v = 0;
    int ok = dec(td, ats, text, strlen(text), &v);
    printf("text [%s]: expected failure, ok=%d\n", text, ok);
    assert(!ok);
}

int
main(void) {
    /* The bytes are written as char arrays: octets above 0x7f are fine. */
    static const char m1[] = {0x02, 0x01, (char)0xFF};
    static const char m256[] = {0x02, 0x02, (char)0xFF, 0x00};
    static const char mmin[] = {0x02, 0x08, (char)0x80, 0, 0, 0, 0, 0, 0, 0};
    static const char z[] = {0x02, 0x01, 0x00};
    static const char v127[] = {0x02, 0x01, 0x7F};
    static const char v128[] = {0x02, 0x02, 0x00, (char)0x80};
    static const char v255[] = {0x02, 0x02, 0x00, (char)0xFF};
    static const char v2p63[] = {0x02, 0x09, 0x00, (char)0x80, 0, 0, 0, 0, 0,
                                 0, 0};
    static const char vmax[] = {0x02, 0x09, 0x00, (char)0xFF, (char)0xFF,
                                (char)0xFF, (char)0xFF, (char)0xFF,
                                (char)0xFF, (char)0xFF, (char)0xFF};
    static const char big[] = {0x02, 0x0A, 0x01, 0, 0, 0, 0, 0, 0, 0, 0, 0};

    utd = asn_DEF_NativeInteger;
    utd.specifics = &uspecs;
    std_ = asn_DEF_NativeInteger;
    std_.specifics = &sspecs;

    /* BER, unsigned native */
    ber_bad(&utd, m1, sizeof m1);
    ber_bad(&utd, m256, sizeof m256);
    ber_bad(&utd, mmin, sizeof mmin);
    ber_bad(&utd, big, sizeof big);
    ber_ok(&utd, z, sizeof z, 0);
    ber_ok(&utd, v127, sizeof v127, 127);
    ber_ok(&utd, v128, sizeof v128, 128);
    ber_ok(&utd, v255, sizeof v255, 255);
    ber_ok(&utd, v2p63, sizeof v2p63, UINT64_C(1) << 63);
    ber_ok(&utd, vmax, sizeof vmax, UINT64_MAX);

    /* BER, signed native: negative values are fine */
    ber_ok(&std_, m1, sizeof m1, (uint64_t)INT64_C(-1));
    ber_ok(&std_, m256, sizeof m256, (uint64_t)INT64_C(-256));
    ber_ok(&std_, mmin, sizeof mmin, (uint64_t)INT64_MIN);
    ber_ok(&std_, v128, sizeof v128, 128);
    ber_bad(&std_, v2p63, sizeof v2p63);

    /* JER and XER, unsigned native */
    text_bad(&utd, ATS_JER, "-1");
    text_bad(&utd, ATS_JER, "-256");
    text_bad(&utd, ATS_JER, "-9223372036854775808");
    text_bad(&utd, ATS_JER, "18446744073709551616");
    text_ok(&utd, ATS_JER, "0", 0);
    text_ok(&utd, ATS_JER, "127", 127);
    text_ok(&utd, ATS_JER, "128", 128);
    text_ok(&utd, ATS_JER, "255", 255);
    text_ok(&utd, ATS_JER, "9223372036854775808", UINT64_C(1) << 63);
    text_ok(&utd, ATS_JER, "18446744073709551615", UINT64_MAX);
    text_bad(&utd, ATS_BASIC_XER, "<INTEGER>-1</INTEGER>");
    text_bad(&utd, ATS_BASIC_XER, "<INTEGER>-256</INTEGER>");
    text_ok(&utd, ATS_BASIC_XER, "<INTEGER>0</INTEGER>", 0);
    text_ok(&utd, ATS_BASIC_XER, "<INTEGER>255</INTEGER>", 255);
    text_ok(&utd, ATS_BASIC_XER, "<INTEGER>18446744073709551615</INTEGER>",
            UINT64_MAX);

    /* JER and XER, signed native */
    text_ok(&std_, ATS_JER, "-1", (uint64_t)INT64_C(-1));
    text_ok(&std_, ATS_JER, "-256", (uint64_t)INT64_C(-256));
    text_ok(&std_, ATS_BASIC_XER, "<INTEGER>-1</INTEGER>",
            (uint64_t)INT64_C(-1));

    /* Encoding of the valid magnitudes is unchanged. */
    {
        uint64_t val = UINT64_MAX;
        uint8_t out[16];
        asn_enc_rval_t er = asn_encode_to_buffer(0, ATS_DER, &utd, &val, out,
                                                 sizeof out);
        assert(er.encoded == 11);
        assert(memcmp(out, vmax, 11) == 0);
        val = 128;
        er = asn_encode_to_buffer(0, ATS_DER, &utd, &val, out, sizeof out);
        assert(er.encoded == 4);
        assert(memcmp(out, v128, 4) == 0);
    }

    printf("OK\n");
    return 0;
}
