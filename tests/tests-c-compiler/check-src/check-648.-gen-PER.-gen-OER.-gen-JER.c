#undef NDEBUG
#include <assert.h>
#include <stdio.h>

#include <Container.h>
#include <MyEnumerated.h>
#include <MyEnumerated2.h>
#include <MyEnumerated3.h>

static void
round_trip(const asn_TYPE_descriptor_t *td, const char *input, const char *expected) {
    void *value = NULL;
    char output[128];
    asn_dec_rval_t d = asn_decode(NULL, ATS_JER, td, &value, input, strlen(input));
    asn_enc_rval_t e;
    assert(d.code == RC_OK && d.consumed == strlen(input));
    e = asn_encode_to_buffer(NULL, ATS_JER_MINIFIED, td, value, output, sizeof(output));
    assert(e.encoded == (ssize_t)strlen(expected));
    assert(!memcmp(expected, output, (size_t)e.encoded));
    ASN_STRUCT_FREE(*td, value);
}

int
main(void) {
    void *value = NULL;
    const char *nested = "{\"class\":\"r\\\"é\\\\\\\\d\",\"inherited\":\"GREEN\","
                         "\"plain\":\"red\",\"extra\":\"green\"}";
    round_trip(&asn_DEF_MyEnumerated, "\"Red\"", "\"Red\"");
    round_trip(&asn_DEF_MyEnumerated2, "\"R\\u0045D\"", "\"RED\"");
    round_trip(&asn_DEF_MyEnumerated3, "\"red\"", "\"red\"");
    puts("PASS: X.697 Annex B.4 MyEnumerated, MyEnumerated2 and MyEnumerated3");
    round_trip(&asn_DEF_Container, nested, nested);
    assert(asn_decode(NULL, ATS_JER, &asn_DEF_MyEnumerated2, &value,
                      "\"red\"", 5).code == RC_FAIL);
    ASN_STRUCT_FREE(asn_DEF_MyEnumerated2, value);
    return 0;
}
