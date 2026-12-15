#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <Local.h>
#include <Use.h>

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
    /* a is unwrapped by the importing module, b is not, c is by its module */
    ASN_STRUCT_FREE(asn_DEF_Use, round_trip(&asn_DEF_Use,
        "{\"a\":\"x\",\"b\":{\"s\":\"y\"},\"c\":true}", "{\"a\":\"x\",\"b\":{\"s\":\"y\"},\"c\":true}"));
    ASN_STRUCT_FREE(asn_DEF_Use, round_trip(&asn_DEF_Use,
        "{\"a\":3,\"b\":{\"n\":4},\"c\":\"t\"}", "{\"a\":3,\"b\":{\"n\":4},\"c\":\"t\"}"));
    /* the exporting module: Plain is wrapped there, Wrapped is not */
    ASN_STRUCT_FREE(asn_DEF_Local, round_trip(&asn_DEF_Local,
        "{\"a\":{\"n\":1},\"b\":false}", "{\"a\":{\"n\":1},\"b\":false}"));
    puts("PASS: ALL IMPORTS FROM assigns UNWRAPPED in the importing module only");
    return 0;
}
