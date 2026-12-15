#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <Mandatory.h>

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
    Mandatory_t *m;

    m = round_trip(&asn_DEF_Mandatory, "[null,5,1,42]", "[null,5,1,42]");
    assert(m->u.present == u_PR_a);
    ASN_STRUCT_FREE(asn_DEF_Mandatory, m);
    m = round_trip(&asn_DEF_Mandatory, "[null,null,2,\"text\",true]", "[null,null,2,\"text\",true]");
    assert(m->u.present == u_PR_b && m->last);
    ASN_STRUCT_FREE(asn_DEF_Mandatory, m);
    /* The open type value comes before its identifier: the identifier is
     * element 2, the value element 3; a wrong type fails */
    {
        void *value = NULL;
        const char *bad = "[null,5,1,\"text\"]";
        asn_dec_rval_t d = asn_decode(NULL, ATS_JER, &asn_DEF_Mandatory, &value, bad, strlen(bad));
        assert(d.code != RC_OK);
        ASN_STRUCT_FREE(asn_DEF_Mandatory, value);
    }
    puts("PASS: ARRAY with a mandatory NULL, extensible UNWRAPPED choice and open type");
    return 0;
}
