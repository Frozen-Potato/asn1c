#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <MyEnumerated.h>
#include <MyEnumerated2.h>
#include <MyEnumerated3.h>
#include <MyOctetString.h>
#include <MyReal.h>
#include <MySequence1.h>
#include <MySequence2.h>
#include <MySetOf.h>
#include <MySetOf2.h>

static void *
round_trip(const asn_TYPE_descriptor_t *td, const char *input,
           const char *expected) {
    void *value = NULL;
    char output[512];
    asn_dec_rval_t d = asn_decode(NULL, ATS_JER, td, &value, input, strlen(input));
    asn_enc_rval_t e;
    if(d.code != RC_OK || d.consumed != strlen(input)) {
        fprintf(stderr, "decode of %s failed\n", input);
        assert(d.code == RC_OK && d.consumed == strlen(input));
    }
    e = asn_encode_to_buffer(NULL, ATS_JER_MINIFIED, td, value, output, sizeof(output));
    if(e.encoded != (ssize_t)strlen(expected) || memcmp(expected, output, (size_t)e.encoded)) {
        fprintf(stderr, "encoded %.*s, expected %s\n", (int)e.encoded, output, expected);
        assert(0);
    }
    return value;
}

int
main(void) {
    MySequence1_t *s1;
    MySequence2_t *s2;
    MySetOf_t *set;
    MySetOf2_t *set2;

    ASN_STRUCT_FREE(asn_DEF_MyEnumerated, round_trip(&asn_DEF_MyEnumerated, "\"Red\"", "\"Red\""));
    ASN_STRUCT_FREE(asn_DEF_MyEnumerated2, round_trip(&asn_DEF_MyEnumerated2, "\"RED\"", "\"RED\""));
    ASN_STRUCT_FREE(asn_DEF_MyEnumerated3, round_trip(&asn_DEF_MyEnumerated3, "\"red\"", "\"red\""));
    ASN_STRUCT_FREE(asn_DEF_MyOctetString, round_trip(&asn_DEF_MyOctetString,
        "\"AQIDBAX/7oiqzA==\"", "\"AQIDBAX/7oiqzA==\""));
    puts("PASS: X.697 B.4 enumerated and octet string values");

    s1 = round_trip(&asn_DEF_MySequence1, "{ \"_A_\" : 123, \"_B_\" : true, \"_C_\" : \"Hello\" }",
                    "{\"_A_\":123,\"_B_\":true,\"_C_\":\"Hello\"}");
    assert(s1->a && *s1->a == 123 && s1->b);
    ASN_STRUCT_FREE(asn_DEF_MySequence1, s1);
    s1 = round_trip(&asn_DEF_MySequence1, "{ \"_B_\" : true, \"_C_\" : \"Hello\" }",
                    "{\"_B_\":true,\"_C_\":\"Hello\"}");
    assert(!s1->a);
    ASN_STRUCT_FREE(asn_DEF_MySequence1, s1);
    /* The members in a different order */
    s1 = round_trip(&asn_DEF_MySequence1, "{ \"_C_\" : \"Hello\", \"_B_\" : true }",
                    "{\"_B_\":true,\"_C_\":\"Hello\"}");
    ASN_STRUCT_FREE(asn_DEF_MySequence1, s1);
    puts("PASS: X.697 B.4 MySequence1");

    s2 = round_trip(&asn_DEF_MySequence2, "[ -3.1415,      { \"_B_\" : true, \"_C_\" : \"Hello\" }]",
                    "[-3.1415,{\"_B_\":true,\"_C_\":\"Hello\"}]");
    assert(s2->y.b && !s2->y.a);
    ASN_STRUCT_FREE(asn_DEF_MySequence2, s2);
    /* MyReal restricts the base to 10: a JSON number (23.1.4, Annex A.4) */
    ASN_STRUCT_FREE(asn_DEF_MyReal, round_trip(&asn_DEF_MyReal, "14.56", "14.56"));
    puts("PASS: X.697 B.4 MySequence2");

    {
        const char *text =
            "[{ \"key\" : \"XDHASD\", \"value\" : { \"a\" : -3716, \"b\" : true }},"
            "{ \"key\" : \"JJHAATU\", \"value\" : { \"a\" : 916 }},"
            "{ \"key\" : \"EEULZWI\", \"value\" : { \"a\" :4515, \"b\" : false}}]";
        const char *min =
            "[{\"key\":\"XDHASD\",\"value\":{\"a\":-3716,\"b\":true}},"
            "{\"key\":\"JJHAATU\",\"value\":{\"a\":916}},"
            "{\"key\":\"EEULZWI\",\"value\":{\"a\":4515,\"b\":false}}]";
        set = round_trip(&asn_DEF_MySetOf, text, min);
        assert(set->list.count == 3);
        ASN_STRUCT_FREE(asn_DEF_MySetOf, set);
        puts("PASS: X.697 B.4 MySetOf");
    }
    {
        const char *text =
            "{ \"XDHASD\" : { \"a\" : -3716, \"b\" : true },"
            "\"JJHAATU\" : { \"a\" : 916 },"
            "\"EEULZWI\" : { \"a\" :4515, \"b\" : false} }";
        const char *min =
            "{\"XDHASD\":{\"a\":-3716,\"b\":true},"
            "\"JJHAATU\":{\"a\":916},"
            "\"EEULZWI\":{\"a\":4515,\"b\":false}}";
        set2 = round_trip(&asn_DEF_MySetOf2, text, min);
        assert(set2->list.count == 3);
        ASN_STRUCT_FREE(asn_DEF_MySetOf2, set2);
        puts("PASS: X.697 B.4 MySetOf2");
    }
    return 0;
}
