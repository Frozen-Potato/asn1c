#undef NDEBUG
#include <assert.h>
#include <A.h>
#include <B.h>
#include <C.h>
#include <D.h>
#include <Bits.h>
#include <Bytes.h>
#include <Text.h>

static void
check(asn_TYPE_descriptor_t *td, void *src, int n, int octets,
      enum asn_transfer_syntax syntax) {
    int blocks = n / 16384;
    int tail = n % 16384;
    int payload = octets ? n : (n + 7) / 8;
    void *dst = NULL;
    asn_encode_to_new_buffer_result_t er =
        asn_encode_to_new_buffer(NULL, syntax, td, src);
    unsigned char *p = er.buffer;
    asn_dec_rval_t dr;
    assert(p && er.result.encoded == payload + 2);
    assert(p[0] == 0xc0 + blocks);
    assert(p[1 + blocks * (octets ? 16384 : 2048)] == tail);
    dr = asn_decode(NULL, syntax, td, &dst, p, er.result.encoded);
    assert(dr.code == RC_OK && dr.consumed == (size_t)er.result.encoded);
    assert(td->op->compare_struct(td, src, dst) == 0);
    ASN_STRUCT_FREE(*td, dst);
    free(p);
}

int
main(void) {
    int ns[] = {16384, 32768, 49152, 65536, 65537};
    asn_TYPE_descriptor_t *lists[] = {&asn_DEF_A, &asn_DEF_B,
                                      &asn_DEF_C, &asn_DEF_D};
    size_t i, j;
    for(i = 0; i < sizeof(ns) / sizeof(ns[0]); i++) {
        int n = ns[i];
        Bits_t bits = {0};
        Text_t text = {0};
        bits.size = (n + 7) / 8;
        bits.bits_unused = bits.size * 8 - n;
        bits.buf = calloc(bits.size, 1);
        text.size = n;
        text.buf = malloc(n);
        assert(bits.buf && text.buf);
        memset(text.buf, 'a', n);
        check(&asn_DEF_Bits, &bits, n, 0, ATS_ALIGNED_BASIC_PER);
        check(&asn_DEF_Bytes, &text, n, 1, ATS_ALIGNED_BASIC_PER);
        check(&asn_DEF_Text, &text, n, 1, ATS_ALIGNED_BASIC_PER);
        free(text.buf);
        free(bits.buf);
        for(j = 0; j < 4; j++) {
            A_t a = {0};
            int k;
            for(k = 0; k < n; k++) {
                BOOLEAN_t *b = malloc(sizeof(*b));
                assert(b);
                *b = 1;
                assert(ASN_SEQUENCE_ADD(&a.list, b) == 0);
            }
            check(lists[j], &a, n, 0, ATS_UNALIGNED_BASIC_PER);
            check(lists[j], &a, n, 0, ATS_ALIGNED_BASIC_PER);
            ASN_STRUCT_RESET(asn_DEF_A, &a);
        }
    }
    return 0;
}
