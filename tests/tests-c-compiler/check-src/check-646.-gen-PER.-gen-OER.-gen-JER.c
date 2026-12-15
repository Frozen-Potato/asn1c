#undef NDEBUG
#include <assert.h>
#include <stdio.h>

#include <Aliases.h>
#include <MySequence1.h>
#include <OptionalNames.h>
#include <Pick.h>
#include <ReuseOld.h>
#include <Targeted.h>

static void
round_trip(const asn_TYPE_descriptor_t *td, const char *input, const char *expected) {
    void *value = NULL;
    char output[256];
    asn_dec_rval_t d = asn_decode(NULL, ATS_JER, td, &value, input, strlen(input));
    asn_enc_rval_t e;
    assert(d.code == RC_OK && d.consumed == strlen(input));
    e = asn_encode_to_buffer(NULL, ATS_JER_MINIFIED, td, value, output, sizeof(output));
    assert(e.encoded == (ssize_t)strlen(expected));
    assert(!memcmp(expected, output, (size_t)e.encoded));
    ASN_STRUCT_FREE(*td, value);
}

static void
refuse(const asn_TYPE_descriptor_t *td, const char *input) {
    void *value = NULL;
    assert(asn_decode(NULL, ATS_JER, td, &value, input, strlen(input)).code == RC_FAIL);
    ASN_STRUCT_FREE(*td, value);
}

int
main(void) {
    const char *present = "{\"_A_\":123,\"_B_\":true,\"_C_\":\"Hello\"}";
    const char *absent = "{\"_B_\":true,\"_C_\":\"Hello\"}";
    const char *keywords = "{\"First-Value\":42,\"SecondValue\":true,"
        "\"third-value\":false,\"fourthVALUE\":true,\"FIFTH-VALUE\":true,"
        "\"qué\\\"st\\\\ion\":true,\"inherited\":8,\"kept\":false}";
    round_trip(&asn_DEF_MySequence1, present, present);
    round_trip(&asn_DEF_MySequence1, absent, absent);
    round_trip(&asn_DEF_MySequence1, "{\"_C_\":\"Hello\",\"_B_\":true}", absent);
    puts("PASS: X.697 Annex B.4 MySequence1, both values and alternate order");
    round_trip(&asn_DEF_Aliases, keywords, keywords);
    round_trip(&asn_DEF_Pick, "{\"\\u006e\":42}", "{\"n\":42}");
    round_trip(&asn_DEF_Targeted, "{\"Item\":{\"positive\":true},\"ordinary\":false}",
               "{\"Item\":{\"positive\":true},\"ordinary\":false}");
    round_trip(&asn_DEF_ReuseOld, "{\"old\":true,\"new\":7}", "{\"new\":7,\"old\":true}");
    /* X.697 16.2 lets a later version name an addition "old": skipped */
    round_trip(&asn_DEF_OptionalNames, "{\"old\":4}", "{}");
    {
        /* Pick is extensible: "number" may name an alternative of a later
         * version (X.697 16.2), so it is skipped as unknown. */
        void *value = NULL;
        const char *later = "{\"number\":42}";
        assert(asn_decode(NULL, ATS_JER, &asn_DEF_Pick, &value, later,
                          strlen(later)).code == RC_OK);
        ASN_STRUCT_FREE(asn_DEF_Pick, value);
    }
    refuse(&asn_DEF_MySequence1, "{\"b\":true,\"_C_\":\"Hello\"}");
    return 0;
}
