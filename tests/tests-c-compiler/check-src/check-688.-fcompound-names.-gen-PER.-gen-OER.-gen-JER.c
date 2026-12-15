#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <Cancelled.h>
#include <Group.h>
#include <Holder.h>
#include <Inherited.h>
#include <List.h>
#include <Map.h>
#include <Pair.h>
#include <Plain.h>
#include <Settled.h>
#include <Unarrayed.h>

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
    ASN_STRUCT_FREE(asn_DEF_Plain, round_trip(&asn_DEF_Plain, "7", "7"));
    ASN_STRUCT_FREE(asn_DEF_Plain, round_trip(&asn_DEF_Plain, "\"s\"", "\"s\""));
    ASN_STRUCT_FREE(asn_DEF_Inherited, round_trip(&asn_DEF_Inherited, "\"s\"", "\"s\""));
    ASN_STRUCT_FREE(asn_DEF_Cancelled, round_trip(&asn_DEF_Cancelled, "{\"a\":7}", "{\"a\":7}"));
    ASN_STRUCT_FREE(asn_DEF_Pair, round_trip(&asn_DEF_Pair, "[1,true]", "[1,true]"));
    ASN_STRUCT_FREE(asn_DEF_Unarrayed, round_trip(&asn_DEF_Unarrayed, "{\"a\":1,\"b\":true}", "{\"a\":1,\"b\":true}"));
    ASN_STRUCT_FREE(asn_DEF_Settled, round_trip(&asn_DEF_Settled, "{\"a\":1,\"b\":true}", "{\"a\":1,\"b\":true}"));
    /* The extension group is no SEQUENCE of its own (X.680 25.3) */
    ASN_STRUCT_FREE(asn_DEF_Group, round_trip(&asn_DEF_Group, "[1,2,true]", "[1,2,true]"));
    ASN_STRUCT_FREE(asn_DEF_Group, round_trip(&asn_DEF_Group, "[1,null,null]", "[1]"));
    ASN_STRUCT_FREE(asn_DEF_Map, round_trip(&asn_DEF_Map, "{\"k\":[1,false]}", "{\"k\":[1,false]}"));
    ASN_STRUCT_FREE(asn_DEF_List, round_trip(&asn_DEF_List, "[[\"k\",[1,false]]]", "[[\"k\",[1,false]]]"));
    {
        const char *text = "[true,{\"b\":\"s\"},[3],{\"k\":5},{\"z\":4}]";
        ASN_STRUCT_FREE(asn_DEF_Holder, round_trip(&asn_DEF_Holder, text, text));
    }
    puts("PASS: UNWRAPPED, ARRAY and OBJECT from an encoding control section");
    return 0;
}
