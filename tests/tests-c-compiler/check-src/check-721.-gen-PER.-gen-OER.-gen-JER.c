#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <SeqForms.h>
#include <EnumForms.h>
#include <SeqEC.h>

static void
round_trip(const asn_TYPE_descriptor_t *td, const char *input, const char *expected) {
    void *value = NULL;
    char output[512];
    asn_dec_rval_t d = asn_decode(NULL, ATS_JER, td, &value, input, strlen(input));
    asn_enc_rval_t e;
    assert(d.code == RC_OK && d.consumed == strlen(input));
    e = asn_encode_to_buffer(NULL, ATS_JER_MINIFIED, td, value, output, sizeof(output));
    assert(e.encoded == (ssize_t)strlen(expected));
    assert(memcmp(expected, output, (size_t)e.encoded) == 0);
    ASN_STRUCT_FREE(*td, value);
}

int
main(void) {
    const char *seq_json =
        "{\"Σ\":1,\"A\":true,\"\\n\":2,\"x-\\tB-Ω\":3,\"ref-Σ\":4}";
    const char *ec_json = "{\"p\":7,\"q\":\"b\\t1\"}";

    round_trip(&asn_DEF_SeqForms, seq_json, seq_json);
    round_trip(&asn_DEF_EnumForms, "\"Ω\"", "\"Ω\"");
    round_trip(&asn_DEF_EnumForms, "\"B\"", "\"B\"");
    round_trip(&asn_DEF_EnumForms, "\"t\\n3\"", "\"t\\n3\"");
    round_trip(&asn_DEF_EnumForms, "\"r-Σ\"", "\"r-Σ\"");
    round_trip(&asn_DEF_SeqEC, ec_json, ec_json);
    round_trip(&asn_DEF_SeqEC, "{\"p\":8,\"q\":\"Σ\"}", "{\"p\":8,\"q\":\"Σ\"}");

    puts("PASS: Row 410 JER NAME/TEXT RestrictedCharacterStringValue forms");
    return 0;
}
