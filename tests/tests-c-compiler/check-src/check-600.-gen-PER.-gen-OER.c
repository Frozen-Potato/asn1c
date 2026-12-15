#undef NDEBUG
#include <assert.h>
#include <stdint.h>
#include <string.h>

#include <I1.h>
#include <I2.h>
#include <I3.h>
#include <I4.h>
#include <I5.h>
#include <I7.h>
#include <E1.h>
#include <O1.h>
#include <B1.h>
#include <S1.h>
#include <Q1.h>
#include <A1.h>
#include <A1Ref.h>
#include <SF.h>
#include <PASet.h>
#include <T1.h>
#include <T2.h>
#include <Seq600.h>
#include <Chc600.h>
#include <asn_application.h>

static void
check_int_bytes(const asn_TYPE_descriptor_t *td, asn_int_t val,
                enum asn_transfer_syntax syn,
                const uint8_t *expected, size_t exp_len) {
    asn_int_t v = val;
    asn_int_t *dec = NULL;
    asn_encode_to_new_buffer_result_t er, er2;
    asn_dec_rval_t dr;

    er = asn_encode_to_new_buffer(NULL, syn, td, &v);
    assert(er.result.encoded == (ssize_t)exp_len && er.buffer != NULL);
    assert(memcmp(er.buffer, expected, exp_len) == 0);

    dr = asn_decode(NULL, syn, td, (void **)&dec, er.buffer, exp_len);
    assert(dr.code == RC_OK && dec != NULL);
    assert(*dec == val);

    er2 = asn_encode_to_new_buffer(NULL, syn, td, dec);
    assert(er2.result.encoded == (ssize_t)exp_len && er2.buffer != NULL);
    assert(memcmp(er2.buffer, expected, exp_len) == 0);

    ASN_STRUCT_FREE(*td, dec);
    FREEMEM(er.buffer);
    FREEMEM(er2.buffer);
}

static void
check_int_oer_rt(const asn_TYPE_descriptor_t *td, asn_int_t val) {
    asn_int_t v = val;
    asn_int_t *dec = NULL;
    asn_encode_to_new_buffer_result_t er;
    asn_dec_rval_t dr;

    er = asn_encode_to_new_buffer(NULL, ATS_CANONICAL_OER, td, &v);
    assert(er.result.encoded > 0 && er.buffer != NULL);
    dr = asn_decode(NULL, ATS_CANONICAL_OER, td, (void **)&dec,
                    er.buffer, er.result.encoded);
    assert(dr.code == RC_OK && dec != NULL);
    assert(*dec == val);

    ASN_STRUCT_FREE(*td, dec);
    FREEMEM(er.buffer);
}

static void
check_octs_bytes(const asn_TYPE_descriptor_t *td, const uint8_t *data, size_t len,
                 enum asn_transfer_syntax syn,
                 const uint8_t *expected, size_t exp_len) {
    OCTET_STRING_t os;
    OCTET_STRING_t *dec = NULL;
    asn_encode_to_new_buffer_result_t er, er2;
    asn_dec_rval_t dr;

    memset(&os, 0, sizeof(os));
    assert(OCTET_STRING_fromBuf(&os, (const char *)data, len) == 0);

    er = asn_encode_to_new_buffer(NULL, syn, td, &os);
    assert(er.result.encoded == (ssize_t)exp_len && er.buffer != NULL);
    assert(memcmp(er.buffer, expected, exp_len) == 0);

    dr = asn_decode(NULL, syn, td, (void **)&dec, er.buffer, exp_len);
    assert(dr.code == RC_OK && dec != NULL);
    assert(dec->size == len && memcmp(dec->buf, data, len) == 0);

    er2 = asn_encode_to_new_buffer(NULL, syn, td, dec);
    assert(er2.result.encoded == (ssize_t)exp_len && er2.buffer != NULL);
    assert(memcmp(er2.buffer, expected, exp_len) == 0);

    ASN_STRUCT_FREE(*td, dec);
    FREEMEM(er.buffer);
    FREEMEM(er2.buffer);
    ASN_STRUCT_FREE_CONTENTS_ONLY(*td, &os);
}

static void
check_str_matches_ref(const asn_TYPE_descriptor_t *td,
                      const asn_TYPE_descriptor_t *ref_td,
                      const char *s, enum asn_transfer_syntax syn) {
    OCTET_STRING_t v, ref;
    OCTET_STRING_t *dec = NULL;
    asn_encode_to_new_buffer_result_t er, er_ref;
    asn_dec_rval_t dr;

    memset(&v, 0, sizeof(v));
    memset(&ref, 0, sizeof(ref));
    assert(OCTET_STRING_fromString(&v, s) == 0);
    assert(OCTET_STRING_fromString(&ref, s) == 0);

    er = asn_encode_to_new_buffer(NULL, syn, td, &v);
    er_ref = asn_encode_to_new_buffer(NULL, syn, ref_td, &ref);
    assert(er.result.encoded > 0 && er.buffer != NULL);
    assert(er.result.encoded == er_ref.result.encoded);
    assert(memcmp(er.buffer, er_ref.buffer, er.result.encoded) == 0);

    dr = asn_decode(NULL, syn, td, (void **)&dec, er.buffer, er.result.encoded);
    assert(dr.code == RC_OK && dec != NULL);
    assert(dec->size == strlen(s) && memcmp(dec->buf, s, dec->size) == 0);

    ASN_STRUCT_FREE(*td, dec);
    FREEMEM(er.buffer);
    FREEMEM(er_ref.buffer);
    ASN_STRUCT_FREE_CONTENTS_ONLY(*td, &v);
    ASN_STRUCT_FREE_CONTENTS_ONLY(*ref_td, &ref);
}

int
main(void) {
    /* I1: INTEGER (5..10, ..., 3) -> root 5..10 (3 bits + ext bit) */
    const uint8_t uper_i1_5[] = { 0x00 };
    const uint8_t uper_i1_3[] = { 0x80, 0x81, 0x80 };
    const uint8_t aper_i1_5[] = { 0x00 };
    const uint8_t aper_i1_3[] = { 0x80, 0x01, 0x03 };
    check_int_bytes(&asn_DEF_I1, 5, ATS_UNALIGNED_BASIC_PER, uper_i1_5, sizeof(uper_i1_5));
    check_int_bytes(&asn_DEF_I1, 3, ATS_UNALIGNED_BASIC_PER, uper_i1_3, sizeof(uper_i1_3));
    check_int_bytes(&asn_DEF_I1, 5, ATS_ALIGNED_BASIC_PER, aper_i1_5, sizeof(aper_i1_5));
    check_int_bytes(&asn_DEF_I1, 3, ATS_ALIGNED_BASIC_PER, aper_i1_3, sizeof(aper_i1_3));
    check_int_oer_rt(&asn_DEF_I1, 5);
    check_int_oer_rt(&asn_DEF_I1, 3);

    /* I2: INTEGER (5..10, ..., 3..20) -> root 5..10 */
    check_int_bytes(&asn_DEF_I2, 5, ATS_UNALIGNED_BASIC_PER, uper_i1_5, sizeof(uper_i1_5));
    check_int_bytes(&asn_DEF_I2, 3, ATS_UNALIGNED_BASIC_PER, uper_i1_3, sizeof(uper_i1_3));

    /* I3: INTEGER (1..10, ..., 20) -> root 1..10 (4 bits + ext bit), 1 -> 0x00, 20 -> ext */
    const uint8_t uper_i3_1[] = { 0x00 };
    const uint8_t uper_i3_20[] = { 0x80, 0x8a, 0x00 };
    check_int_bytes(&asn_DEF_I3, 1, ATS_UNALIGNED_BASIC_PER, uper_i3_1, sizeof(uper_i3_1));
    check_int_bytes(&asn_DEF_I3, 20, ATS_UNALIGNED_BASIC_PER, uper_i3_20, sizeof(uper_i3_20));

    /* I4: INTEGER (5..10 | 20, ..., 3) -> root 5..20 (ext bit 0 for 20!) */
    const uint8_t uper_i4_20[] = { 0x78 }; /* ext=0, 20-5=15 -> 0 1111 000 = 0x78 */
    check_int_bytes(&asn_DEF_I4, 20, ATS_UNALIGNED_BASIC_PER, uper_i4_20, sizeof(uper_i4_20));
    check_int_bytes(&asn_DEF_I4, 3, ATS_UNALIGNED_BASIC_PER, uper_i1_3, sizeof(uper_i1_3));

    /* I5, I7, T1: root 5..10, ext */
    check_int_bytes(&asn_DEF_I5, 5, ATS_UNALIGNED_BASIC_PER, uper_i1_5, sizeof(uper_i1_5));
    check_int_bytes(&asn_DEF_I7, 5, ATS_UNALIGNED_BASIC_PER, uper_i1_5, sizeof(uper_i1_5));
    check_int_bytes(&asn_DEF_T1, 5, ATS_UNALIGNED_BASIC_PER, uper_i1_5, sizeof(uper_i1_5));

    /* E1: INTEGER (5..10, ..., 3) (5..10) -> inextensible 5..10 (3 bits), 5 -> 0x00 */
    check_int_bytes(&asn_DEF_E1, 5, ATS_UNALIGNED_BASIC_PER, uper_i1_5, sizeof(uper_i1_5));
    /* T2: T1 (6..8) -> inextensible 6..8 (2 bits), 7 -> 0x40 */
    const uint8_t uper_t2_7[] = { 0x40 };
    check_int_bytes(&asn_DEF_T2, 7, ATS_UNALIGNED_BASIC_PER, uper_t2_7, sizeof(uper_t2_7));

    /* O1: OCTET STRING (SIZE (5..10, ..., 3)) */
    const uint8_t o5_data[] = { 0x11, 0x22, 0x33, 0x44, 0x55 };
    const uint8_t uper_o1_5[] = { 0x01, 0x12, 0x23, 0x34, 0x45, 0x50 };
    const uint8_t aper_o1_5[] = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55 };
    const uint8_t o3_data[] = { 0xaa, 0xbb, 0xcc };
    const uint8_t uper_o1_3[] = { 0x81, 0xd5, 0x5d, 0xe6, 0x00 };
    const uint8_t aper_o1_3[] = { 0x80, 0x03, 0xaa, 0xbb, 0xcc };
    check_octs_bytes(&asn_DEF_O1, o5_data, sizeof(o5_data), ATS_UNALIGNED_BASIC_PER, uper_o1_5, sizeof(uper_o1_5));
    check_octs_bytes(&asn_DEF_O1, o5_data, sizeof(o5_data), ATS_ALIGNED_BASIC_PER, aper_o1_5, sizeof(aper_o1_5));
    check_octs_bytes(&asn_DEF_O1, o3_data, sizeof(o3_data), ATS_UNALIGNED_BASIC_PER, uper_o1_3, sizeof(uper_o1_3));
    check_octs_bytes(&asn_DEF_O1, o3_data, sizeof(o3_data), ATS_ALIGNED_BASIC_PER, aper_o1_3, sizeof(aper_o1_3));

    /* A1: IA5String (FROM ("a".."c", ..., "z")) -> 7 bits like plain IA5String */
    const uint8_t uper_a1_abc[] = { 0x03, 0xc3, 0x8b, 0x18 };
    check_octs_bytes(&asn_DEF_A1, (const uint8_t *)"abc", 3, ATS_UNALIGNED_BASIC_PER, uper_a1_abc, sizeof(uper_a1_abc));
    check_str_matches_ref(&asn_DEF_A1, &asn_DEF_A1Ref, "abc", ATS_UNALIGNED_BASIC_PER);
    check_str_matches_ref(&asn_DEF_A1, &asn_DEF_A1Ref, "abc", ATS_ALIGNED_BASIC_PER);
    check_str_matches_ref(&asn_DEF_A1, &asn_DEF_A1Ref, "abcz", ATS_UNALIGNED_BASIC_PER);
    check_str_matches_ref(&asn_DEF_A1, &asn_DEF_A1Ref, "abcz", ATS_CANONICAL_OER);
    check_str_matches_ref(&asn_DEF_PASet, &asn_DEF_A1Ref, "abc", ATS_UNALIGNED_BASIC_PER);

    /* SF: SIZE(5..10,...,3) ^ FROM("a".."c",...,"z") */
    const uint8_t uper_sf[] = { 0x0c, 0x38, 0xb1, 0xe1, 0xc4 };
    check_octs_bytes(&asn_DEF_SF, (const uint8_t *)"abcab", 5, ATS_UNALIGNED_BASIC_PER, uper_sf, sizeof(uper_sf));

    return 0;
}
