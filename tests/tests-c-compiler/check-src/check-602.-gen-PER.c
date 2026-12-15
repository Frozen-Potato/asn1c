#undef NDEBUG
#include <assert.h>
#include <stdint.h>
#include <string.h>

#include <O1.h>
#include <O2.h>
#include <O3.h>
#include <O4.h>
#include <O5.h>
#include <O6.h>
#include <asn_application.h>

static void
check_per_bytes(const asn_TYPE_descriptor_t *td, asn_int_t val,
                enum asn_transfer_syntax syn,
                const uint8_t *expected, size_t exp_len) {
    asn_int_t v = val;
    asn_int_t *dec = NULL;
    asn_encode_to_new_buffer_result_t er;
    asn_dec_rval_t dr;

    er = asn_encode_to_new_buffer(NULL, syn, td, &v);
    assert(er.result.encoded == (ssize_t)exp_len && er.buffer != NULL);
    assert(memcmp(er.buffer, expected, exp_len) == 0);

    dr = asn_decode(NULL, syn, td, (void **)&dec, er.buffer, exp_len);
    assert(dr.code == RC_OK && dec != NULL);
    assert(*dec == val);

    ASN_STRUCT_FREE(*td, dec);
    FREEMEM(er.buffer);
}

int
main(void) {
    /* O1 ::= INTEGER (0<..10) -> lb 1, ub 10 (4 bits), 1 -> 0x00 */
    const uint8_t b00[] = { 0x00 };
    const uint8_t b_o2_10[] = { 0x80, 0x01, 0x0a }; /* ext bit 1 + len 1 + 0x0a (APER) */
    const uint8_t u_o2_10[] = { 0x80, 0x85, 0x00 }; /* ext bit 1 + len 1 + 0x0a (UPER) */

    check_per_bytes(&asn_DEF_O1, 1, ATS_UNALIGNED_BASIC_PER, b00, sizeof(b00));
    check_per_bytes(&asn_DEF_O1, 1, ATS_ALIGNED_BASIC_PER, b00, sizeof(b00));

    /* O2 ::= INTEGER (0<..<10, ...) -> root 1..9 */
    check_per_bytes(&asn_DEF_O2, 1, ATS_UNALIGNED_BASIC_PER, b00, sizeof(b00));
    check_per_bytes(&asn_DEF_O2, 10, ATS_UNALIGNED_BASIC_PER, u_o2_10, sizeof(u_o2_10));
    check_per_bytes(&asn_DEF_O2, 10, ATS_ALIGNED_BASIC_PER, b_o2_10, sizeof(b_o2_10));

    /* O3 ::= INTEGER (0..20 EXCEPT (0<..10)): 0 allowed, 1 refused */
    O3_t o3 = 0;
    assert(asn_check_constraints(&asn_DEF_O3, &o3, NULL, NULL) == 0);
    o3 = 1;
    assert(asn_check_constraints(&asn_DEF_O3, &o3, NULL, NULL) != 0);

    /* O4 ::= INTEGER (ALL EXCEPT (0<..10)): 0 allowed, 1 refused */
    O4_t o4 = 0;
    assert(asn_check_constraints(&asn_DEF_O4, &o4, NULL, NULL) == 0);
    o4 = 1;
    assert(asn_check_constraints(&asn_DEF_O4, &o4, NULL, NULL) != 0);

    /* O5 ::= INTEGER (0<..10 | 20): 0 refused, 1 and 20 allowed */
    O5_t o5 = 0;
    assert(asn_check_constraints(&asn_DEF_O5, &o5, NULL, NULL) != 0);
    o5 = 1;
    assert(asn_check_constraints(&asn_DEF_O5, &o5, NULL, NULL) == 0);
    o5 = 20;
    assert(asn_check_constraints(&asn_DEF_O5, &o5, NULL, NULL) == 0);

    /* O6 ::= INTEGER (V602) where V602 ::= { 0<..10 }: 0 refused, 1 allowed */
    O6_t o6 = 0;
    assert(asn_check_constraints(&asn_DEF_O6, &o6, NULL, NULL) != 0);
    o6 = 1;
    assert(asn_check_constraints(&asn_DEF_O6, &o6, NULL, NULL) == 0);

    return 0;
}
