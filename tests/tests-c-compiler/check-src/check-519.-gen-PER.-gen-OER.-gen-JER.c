#undef NDEBUG
#include <assert.h>

#include <B.h>
#include <E.h>
#include <O.h>

static void
round_trip(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
           const void *input) {
    uint8_t buffer[128];
    void *decoded = NULL;

    assert(asn_check_constraints(td, input, NULL, NULL) == 0);
    asn_enc_rval_t encoded =
        asn_encode_to_buffer(NULL, syntax, td, input, buffer, sizeof(buffer));
    assert(encoded.encoded > 0);

    asn_dec_rval_t result = asn_decode(NULL, syntax, td, &decoded, buffer,
                                      (size_t)encoded.encoded);
    assert(result.code == RC_OK && decoded);
    assert(td->op->compare_struct(td, input, decoded) == 0);
    assert(asn_check_constraints(td, decoded, NULL, NULL) == 0);
    ASN_STRUCT_FREE(*td, decoded);
}

int
main(void) {
    const enum asn_transfer_syntax syntaxes[] = {
        ATS_BER, ATS_DER, ATS_BASIC_OER, ATS_CANONICAL_OER,
        ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_XER, ATS_JER
    };
    /* The contents deliberately do not encode an INTEGER. */
    uint8_t payload[] = { 0xff, 0x00, 0x80 };
    uint8_t bit_payload[] = { 0xa0 };
    O_t octets = { 0 };
    E_t encoding_only = { 0 };
    B_t bits = { 0 };

    octets.buf = payload;
    octets.size = sizeof(payload);
    encoding_only.buf = payload;
    encoding_only.size = sizeof(payload);
    bits.buf = bit_payload;
    bits.size = sizeof(bit_payload);
    bits.bits_unused = 5;

    for(size_t i = 0; i < sizeof(syntaxes) / sizeof(syntaxes[0]); ++i) {
        round_trip(&asn_DEF_O, syntaxes[i], &octets);
        round_trip(&asn_DEF_E, syntaxes[i], &encoding_only);
        round_trip(&asn_DEF_B, syntaxes[i], &bits);
    }
    return 0;
}
