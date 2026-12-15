#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <Again.h>
#include <Alias.h>
#include <ByColor.h>
#include <Choice.h>
#include <Holder.h>
#include <Map.h>
#include <Names.h>
#include <Nested.h>
#include <Plain.h>
#include <Referenced.h>
#include <Sized.h>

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

static void
refuse(const asn_TYPE_descriptor_t *td, const char *input) {
    void *value = NULL;
    asn_dec_rval_t d = asn_decode(NULL, ATS_JER, td, &value, input, strlen(input));
    if(d.code == RC_OK) fprintf(stderr, "accepted %s\n", input);
    assert(d.code != RC_OK);
    ASN_STRUCT_FREE(*td, value);
}

/* Decodes, but the SIZE constraint refuses it */
static void
constraint_fails(const asn_TYPE_descriptor_t *td, const char *input) {
    void *value = NULL;
    char errbuf[128];
    size_t errlen = sizeof(errbuf);
    asn_dec_rval_t d = asn_decode(NULL, ATS_JER, td, &value, input, strlen(input));
    assert(d.code == RC_OK);
    assert(asn_check_constraints(td, value, errbuf, &errlen) != 0);
    ASN_STRUCT_FREE(*td, value);
}

int
main(void) {
    Map_t *map;

    map = round_trip(&asn_DEF_Map, " { \"one\" : 1 , \"two\" : 2 } ", "{\"one\":1,\"two\":2}");
    assert(map->list.count == 2);
    ASN_STRUCT_FREE(asn_DEF_Map, map);
    map = round_trip(&asn_DEF_Map, "{}", "{}");
    assert(map->list.count == 0);
    ASN_STRUCT_FREE(asn_DEF_Map, map);
    /* The name is a JSON string with its escapes (30.3.2 a)) */
    map = round_trip(&asn_DEF_Map, "{\"a\\\"b\\u00e9\\n\":3}", "{\"a\\\"b\xc3\xa9\\n\":3}");
    ASN_STRUCT_FREE(asn_DEF_Map, map);
    /* 30.3.1 does not make the names distinct: each member is one item */
    map = round_trip(&asn_DEF_Map, "{\"k\":1,\"k\":2}", "{\"k\":1,\"k\":2}");
    assert(map->list.count == 2);
    ASN_STRUCT_FREE(asn_DEF_Map, map);
    refuse(&asn_DEF_Map, "[]");
    refuse(&asn_DEF_Map, "[{\"key\":\"a\",\"value\":1}]");
    refuse(&asn_DEF_Map, "{\"one\":\"1\"}");
    refuse(&asn_DEF_Map, "{\"one\":1,}");
    refuse(&asn_DEF_Map, "{1:1}");
    puts("PASS: OBJECT with string keys");

    ASN_STRUCT_FREE(asn_DEF_Names, round_trip(&asn_DEF_Names,
        "{\"XDHASD\":{\"a\":-3716,\"b\":true},\"JJHAATU\":{\"a\":916},\"EEULZWI\":{\"a\":4515,\"b\":false}}",
        "{\"XDHASD\":{\"a\":-3716,\"b\":true},\"JJHAATU\":{\"a\":916},\"EEULZWI\":{\"a\":4515,\"b\":false}}"));
    puts("PASS: OBJECT with structured values");

    /* An enumerated key: its text, which TEXT changed */
    ASN_STRUCT_FREE(asn_DEF_ByColor, round_trip(&asn_DEF_ByColor,
        "{\"RED\":\"a\",\"BLUE\":\"b\"}", "{\"RED\":\"a\",\"BLUE\":\"b\"}"));
    refuse(&asn_DEF_ByColor, "{\"red\":\"a\"}");
    refuse(&asn_DEF_ByColor, "{\"PINK\":\"a\"}");
    puts("PASS: OBJECT with an enumerated key and the TEXT instruction");

    ASN_STRUCT_FREE(asn_DEF_Nested, round_trip(&asn_DEF_Nested,
        "{\"x\":{\"p\":true,\"q\":false},\"y\":{}}", "{\"x\":{\"p\":true,\"q\":false},\"y\":{}}"));
    ASN_STRUCT_FREE(asn_DEF_Sized, round_trip(&asn_DEF_Sized, "{\"1\":null,\"22\":null}", "{\"1\":null,\"22\":null}"));
    constraint_fails(&asn_DEF_Sized, "{}");
    constraint_fails(&asn_DEF_Sized, "{\"1\":null,\"2\":null,\"3\":null}");
    constraint_fails(&asn_DEF_Sized, "{\"x\":null}");
    ASN_STRUCT_FREE(asn_DEF_Referenced, round_trip(&asn_DEF_Referenced,
        "{\"a\":[1,\"b\"],\"c\":[2,\"d\"]}", "{\"a\":[1,\"b\"],\"c\":[2,\"d\"]}"));
    puts("PASS: OBJECT nested, constrained and with a component by reference");

    ASN_STRUCT_FREE(asn_DEF_Alias, round_trip(&asn_DEF_Alias, "{\"a\":1}", "{\"a\":1}"));
    ASN_STRUCT_FREE(asn_DEF_Plain, round_trip(&asn_DEF_Plain, "[{\"key\":\"a\",\"value\":1}]", "[{\"key\":\"a\",\"value\":1}]"));
    ASN_STRUCT_FREE(asn_DEF_Again, round_trip(&asn_DEF_Again, "{\"a\":1}", "{\"a\":1}"));
    {
        const char *text = "{\"m\":{\"a\":1},\"names\":{\"b\":{\"a\":2}},\"o\":[{\"key\":\"c\",\"value\":3}]}";
        void *value = round_trip(&asn_DEF_Holder, text, text);
        ASN_STRUCT_FREE(asn_DEF_Holder, value);
        text = "[{\"a\":1},{}]";
        value = round_trip(&asn_DEF_Choice, "{\"l\":[{\"a\":1},{}]}", "{\"l\":[{\"a\":1},{}]}");
        ASN_STRUCT_FREE(asn_DEF_Choice, value);
        value = round_trip(&asn_DEF_Choice, "{\"m\":{\"a\":1}}", "{\"m\":{\"a\":1}}");
        ASN_STRUCT_FREE(asn_DEF_Choice, value);
    }
    puts("PASS: OBJECT inherited, cancelled and as a component");

    /* The pretty form */
    map = round_trip(&asn_DEF_Map, "{\"a\":1,\"b\":2}", "{\"a\":1,\"b\":2}");
    {
        char output[128];
        const char *want = "{\n    \"a\": 1,\n    \"b\": 2\n}";
        asn_enc_rval_t e = asn_encode_to_buffer(NULL, ATS_JER, &asn_DEF_Map, map, output, sizeof(output));
        assert(e.encoded == (ssize_t)strlen(want));
        assert(!memcmp(output, want, (size_t)e.encoded));
    }
    ASN_STRUCT_FREE(asn_DEF_Map, map);
    puts("PASS: OBJECT in the indented form");
    return 0;
}
