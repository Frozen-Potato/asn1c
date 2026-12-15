#undef NDEBUG
#include <assert.h>
#include <stdio.h>

#include <Alias.h>
#include <Box.h>
#include <Cancelled.h>
#include <HexOctets.h>
#include <ImportedOctets.h>
#include <Instance.h>
#include <MyOctetString.h>
#include <Record.h>
#include <Remote.h>
#include <Restored.h>
#include <TargetOnly.h>

static const uint8_t certificate[] = {
    1, 2, 3, 4, 5, 255, 238, 136, 170, 204
};
static const char base64[] = "\"AQIDBAX/7oiqzA==\"";
static const char hex[] = "\"0102030405FFEE88AACC\"";

static void *
check_json(const asn_TYPE_descriptor_t *td, const char *json,
           const char *canonical) {
    void *value = NULL;
    char output[256];
    asn_dec_rval_t decoded =
        asn_decode(NULL, ATS_JER, td, &value, json, strlen(json));
    asn_enc_rval_t encoded;
    assert(decoded.code == RC_OK && decoded.consumed == strlen(json));
    encoded = asn_encode_to_buffer(NULL, ATS_JER_MINIFIED, td, value,
                                   output, sizeof(output));
    assert(encoded.encoded == (ssize_t)strlen(canonical));
    assert(memcmp(output, canonical, strlen(canonical)) == 0);
    return value;
}

static void
check_octets(const asn_TYPE_descriptor_t *td, const char *json,
             const char *canonical, const uint8_t *expected, size_t size) {
    OCTET_STRING_t *value = check_json(td, json, canonical);
    assert(value->size == size);
    if(size) assert(memcmp(value->buf, expected, size) == 0);
    ASN_STRUCT_FREE(*td, value);
}

static void
check_other_codecs(void) {
    static const enum asn_transfer_syntax codecs[] = {
        ATS_BER, ATS_DER, ATS_BASIC_OER, ATS_CANONICAL_OER,
        ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_XER
    };
    OCTET_STRING_t *value = check_json(&asn_DEF_MyOctetString, base64, base64);
    asn_TYPE_descriptor_t plain_type = asn_DEF_HexOctets;
    size_t i;

    plain_type.xml_tag = asn_DEF_MyOctetString.xml_tag;

    for(i = 0; i < sizeof(codecs) / sizeof(codecs[0]); i++) {
        void *copy = NULL;
        uint8_t annotated[256], plain[256];
        asn_enc_rval_t a = asn_encode_to_buffer(NULL, codecs[i],
            &asn_DEF_MyOctetString, value, annotated, sizeof(annotated));
        asn_enc_rval_t b = asn_encode_to_buffer(NULL, codecs[i],
            &plain_type, value, plain, sizeof(plain));
        assert(a.encoded > 0 && a.encoded == b.encoded);
        assert(memcmp(annotated, plain, (size_t)a.encoded) == 0);
        assert(asn_decode(NULL, codecs[i], &asn_DEF_MyOctetString, &copy,
            annotated, (size_t)a.encoded).code == RC_OK);
        assert(asn_DEF_MyOctetString.op->compare_struct(
            &asn_DEF_MyOctetString, value, copy) == 0);
        ASN_STRUCT_FREE(asn_DEF_MyOctetString, copy);
    }
    ASN_STRUCT_FREE(asn_DEF_MyOctetString, value);
}

int
main(void) {
    static const char *const bad[] = {
        "\"AQ=\"", "\"=Q==\"", "\"AQ=A\"", "\"AQ==AAAA\"", "{}", "\"AR==\"", "\"AQJ=\"",
        "\"AQ ==\"", "\"AQ==\\r\"", "\"AQ==\\n\"", "\"AQ==!\""
    };
    static const uint8_t one[] = {1};
    static const uint8_t two[] = {1, 2};
    static const uint8_t three[] = {1, 2, 3};
    uint8_t long_value[60] = {0};
    char long_json[83];
    const char *record_json = "{\"certificate\":\"AQIDBAX/7oiqzA==\"}";
    const char *extended_json =
        "{\"certificate\":\"AQIDBAX/7oiqzA==\",\"overridden\":\"01\",\"tail\":[\"AQ==\"]}";
    void *value;
    size_t i;

    check_octets(&asn_DEF_MyOctetString, base64, base64,
                 certificate, sizeof(certificate));
    puts("PASS: X.697 Annex B.4 MyOctetString");
    memset(long_json, 'A', sizeof(long_json));
    long_json[0] = long_json[81] = '"';
    long_json[82] = 0;
    check_octets(&asn_DEF_MyOctetString, long_json, long_json,
                 long_value, sizeof(long_value));
    check_octets(&asn_DEF_MyOctetString,
                 "\"AQIDBAX\\/7o\\u0069qzA==\"", base64,
                 certificate, sizeof(certificate));
    check_octets(&asn_DEF_MyOctetString, "\"\"", "\"\"", NULL, 0);
    check_octets(&asn_DEF_MyOctetString, "\"AQ==\"", "\"AQ==\"", one, 1);
    check_octets(&asn_DEF_MyOctetString, "\"AQI=\"", "\"AQI=\"", two, 2);
    check_octets(&asn_DEF_MyOctetString, "\"AQID\"", "\"AQID\"", three, 3);
    check_octets(&asn_DEF_Alias, base64, base64, certificate, sizeof(certificate));
    check_octets(&asn_DEF_Restored, base64, base64, certificate, sizeof(certificate));
    check_octets(&asn_DEF_TargetOnly, base64, base64, certificate, sizeof(certificate));
    check_octets(&asn_DEF_ImportedOctets, base64, base64, certificate, sizeof(certificate));
    check_octets(&asn_DEF_Remote, hex, hex, certificate, sizeof(certificate));
    check_octets(&asn_DEF_Cancelled, hex, hex, certificate, sizeof(certificate));
    check_octets(&asn_DEF_HexOctets, hex, hex, certificate, sizeof(certificate));

    value = check_json(&asn_DEF_Record, record_json, record_json);
    ASN_STRUCT_FREE(asn_DEF_Record, value);
    puts("PASS: X.697 Annex B.3 certificate member");
    value = check_json(&asn_DEF_Record, extended_json, extended_json);
    ASN_STRUCT_FREE(asn_DEF_Record, value);
    value = check_json(&asn_DEF_Box, record_json, record_json);
    ASN_STRUCT_FREE(asn_DEF_Box, value);
    value = check_json(&asn_DEF_Instance, "{\"item\":\"AQ==\"}", "{\"item\":\"AQ==\"}");
    ASN_STRUCT_FREE(asn_DEF_Instance, value);
    for(i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        OCTET_STRING_t *previous;
        value = check_json(&asn_DEF_MyOctetString, base64, base64);
        assert(asn_decode(NULL, ATS_JER, &asn_DEF_MyOctetString, &value,
                          bad[i], strlen(bad[i])).code == RC_FAIL);
        previous = value;
        assert(previous->size == sizeof(certificate));
        assert(memcmp(previous->buf, certificate, sizeof(certificate)) == 0);
        ASN_STRUCT_FREE(asn_DEF_MyOctetString, value);
    }
    check_other_codecs();
    return 0;
}
