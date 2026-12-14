#undef NDEBUG
#include <assert.h>
#include <string.h>

#include <FromSet.h>
#include <T.h>
#include <U.h>
#include <Written.h>

static void
check_codec(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
            asn_int_t value) {
    uint8_t expected[128], actual[128];
    void *decoded = NULL;
    asn_enc_rval_t ref = asn_encode_to_buffer(
        NULL, syntax, &asn_DEF_Written, &value, expected, sizeof(expected));
    asn_enc_rval_t enc = asn_encode_to_buffer(
        NULL, syntax, td, &value, actual, sizeof(actual));
    assert(ref.encoded > 0 && enc.encoded > 0);

    /* XER's XML element is named after the descriptor. */
    if(syntax != ATS_BASIC_XER) {
        assert(enc.encoded == ref.encoded);
        assert(memcmp(expected, actual, (size_t)enc.encoded) == 0);
    }

    asn_dec_rval_t dec = asn_decode(
        NULL, syntax, td, &decoded, actual, (size_t)enc.encoded);
    assert(dec.code == RC_OK && decoded);
    assert(*(const asn_int_t *)decoded == value);
    assert(asn_check_constraints(td, decoded, NULL, NULL) == 0);
    ASN_STRUCT_FREE(*td, decoded);
}

int
main(void) {
    const asn_TYPE_descriptor_t *types[] = { &asn_DEF_T, &asn_DEF_U };
    const enum asn_transfer_syntax syntaxes[] = {
        ATS_BER, ATS_DER, ATS_BASIC_OER, ATS_UNALIGNED_BASIC_PER,
        ATS_ALIGNED_BASIC_PER, ATS_BASIC_XER, ATS_JER
    };
    const asn_int_t outside = 3;
    for(size_t i = 0; i < sizeof(types) / sizeof(types[0]); i++) {
        assert(asn_check_constraints(types[i], &outside, NULL, NULL) != 0);
        for(size_t j = 0; j < sizeof(syntaxes) / sizeof(syntaxes[0]); j++) {
            check_codec(types[i], syntaxes[j], 1);
            check_codec(types[i], syntaxes[j], 5);
        }
    }

    const asn_int_t from_actual = 4, from_body = 9;
    assert(asn_check_constraints(&asn_DEF_FromSet, &from_actual, NULL, NULL) == 0);
    assert(asn_check_constraints(&asn_DEF_FromSet, &from_body, NULL, NULL) == 0);
    assert(asn_check_constraints(&asn_DEF_FromSet, &outside, NULL, NULL) != 0);
    return 0;
}
