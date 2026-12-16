#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <EnumMap.h>
#include <Inner.h>
#include <InnerArray.h>
#include <MapChoice.h>
#include <MapSet.h>
#include <NestedMap.h>
#include <Outer.h>
#include <OuterList.h>
#include <TextMap.h>

static void *
decode(const asn_TYPE_descriptor_t *td, const char *text) {
    void *value = NULL;
    size_t size = strlen(text);
    asn_dec_rval_t d = asn_decode(NULL, ATS_JER, td, &value, text, size);

    if(d.code != RC_OK || d.consumed != size)
        fprintf(stderr, "%s decode failed: %s\n", td->name, text);
    assert(d.code == RC_OK && d.consumed == size);
    return value;
}

static void
refuse(const asn_TYPE_descriptor_t *td, const char *text) {
    void *value = NULL;
    asn_dec_rval_t d = asn_decode(NULL, ATS_JER, td, &value, text, strlen(text));

    assert(d.code == RC_FAIL);
    ASN_STRUCT_FREE(*td, value);
}

static int
bounded_output(const void *data, size_t size, void *key) {
    size_t *left = key;
    (void)data;
    if(size > *left) return -1;
    *left -= size;
    return 0;
}

static void *
round_trip(const asn_TYPE_descriptor_t *td, const char *text, const char *want) {
    void *value = decode(td, text);
    void *indented;
    char out[512];
    size_t i;
    asn_enc_rval_t e =
        asn_encode_to_buffer(NULL, ATS_JER_MINIFIED, td, value, out, sizeof(out));

    if(e.encoded < 0) fprintf(stderr, "%s minified encode failed\n", td->name);
    assert(e.encoded >= 0 && (size_t)e.encoded < sizeof(out));
    out[e.encoded] = '\0';
    assert(strcmp(out, want) == 0);

    e = asn_encode_to_buffer(NULL, ATS_JER, td, value, out, sizeof(out));
    assert(e.encoded >= 0 && (size_t)e.encoded < sizeof(out));
    out[e.encoded] = '\0';
    indented = decode(td, out);
    e = asn_encode_to_buffer(NULL, ATS_JER_MINIFIED, td, indented, out, sizeof(out));
    assert(e.encoded >= 0 && (size_t)e.encoded < sizeof(out));
    out[e.encoded] = '\0';
    assert(strcmp(out, want) == 0);
    ASN_STRUCT_FREE(*td, indented);

    /* The callback fails in turn at every part of the encoding. */
    for(i = 0; i < strlen(want); ++i) {
        size_t left = i;
        e = asn_encode(NULL, ATS_JER_MINIFIED, td, value, bounded_output, &left);
        assert(e.encoded == -1);
    }
    return value;
}

static void
check(const asn_TYPE_descriptor_t *td, const char *text) {
    void *value = round_trip(td, text, text);
    ASN_STRUCT_FREE(*td, value);
}

int
main(int argc, char **argv) {
    Inner_t *inner;
    Outer_t *outer;
    OuterList_t *outer_list;
    char buffer[128];

    if(argc > 1) {
        /* Run each shape independently on the baseline to show every gap. */
        if(strcmp(argv[1], "inner") == 0)
            check(&asn_DEF_Inner, "{\"n\":4}");
        if(strcmp(argv[1], "outer") == 0)
            check(&asn_DEF_Outer, "{\"id\":\"n\",\"m\":{\"item\":4}}");
        if(strcmp(argv[1], "outer-list") == 0)
            check(&asn_DEF_OuterList, "{\"id\":\"n\",\"m\":{\"item\":[4]}}");
        return 0;
    }

    check(&asn_DEF_Inner, "{}");
    check(&asn_DEF_Inner, "{\"n\":4,\"a\\\"b\":{\"a\":7,\"b\":true},\"z\":null}");
    inner = round_trip(&asn_DEF_Inner, "{\"n\":4}", "{\"n\":4}");
    inner->list.array[0]->key.buf[0] = 'z';
    assert(asn_encode_to_buffer(NULL, ATS_JER_MINIFIED, &asn_DEF_Inner,
                                inner, buffer, sizeof(buffer)).encoded == -1);
    ASN_STRUCT_FREE(asn_DEF_Inner, inner);

    check(&asn_DEF_Outer, "{\"id\":\"n\",\"m\":{\"item\":4}}");
    outer = round_trip(&asn_DEF_Outer, "{\"m\":{\"item\":4,\"other\":5},\"id\":\"n\"}",
                       "{\"id\":\"n\",\"m\":{\"item\":4,\"other\":5}}");
    outer->id.buf[0] = 'z';
    assert(asn_encode_to_buffer(NULL, ATS_JER_MINIFIED, &asn_DEF_Outer,
                                outer, buffer, sizeof(buffer)).encoded == -1);
    ASN_STRUCT_FREE(asn_DEF_Outer, outer);

    check(&asn_DEF_OuterList, "{\"id\":\"n\",\"m\":{\"item\":[4]}}");
    outer_list = round_trip(&asn_DEF_OuterList, "{\"m\":{\"item\":[4,5],\"empty\":[]},\"id\":\"n\"}",
                            "{\"id\":\"n\",\"m\":{\"item\":[4,5],\"empty\":[]}}");
    outer_list->id.buf[0] = 'z';
    assert(asn_encode_to_buffer(NULL, ATS_JER_MINIFIED, &asn_DEF_OuterList,
                                outer_list, buffer, sizeof(buffer)).encoded == -1);
    ASN_STRUCT_FREE(asn_DEF_OuterList, outer_list);
    puts("PASS: OBJECT open types selected by the pair or an enclosing sequence");

#ifdef CHECK_740_OPEN_TYPE_UNKNOWN
    check(&asn_DEF_Inner, "{\"unknown\":7}");
    check(&asn_DEF_InnerArray, "[{\"key\":\"unknown\",\"value\":7}]");
    puts("PASS: OBJECT and ARRAY preserve the same unknown JER value");
#else
    refuse(&asn_DEF_Inner, "{\"unknown\":7}");
    refuse(&asn_DEF_InnerArray, "[{\"key\":\"unknown\",\"value\":7}]");
    puts("PASS: OBJECT and ARRAY both refuse an unknown key in strict mode");
#endif
    refuse(&asn_DEF_Outer, "{\"m\":{\"item\":\"wrong type\"},\"id\":\"n\"}");
    refuse(&asn_DEF_OuterList, "{\"id\":\"n\",\"m\":{\"item\":[4,\"wrong type\"]}}");
    check(&asn_DEF_EnumMap, "{\"red\":4,\"blue\":null}");
    check(&asn_DEF_TextMap, "{\"RED\":4,\"BLUE\":null}");
    check(&asn_DEF_MapSet, "{\"m\":{\"n\":4}}");
    check(&asn_DEF_MapChoice, "{\"m\":{\"n\":4}}");
    check(&asn_DEF_NestedMap, "{\"nested\":{\"n\":4}}");
    puts("PASS: OBJECT open types with ENUMERATED keys, nested maps and failure paths");
    return 0;
}
