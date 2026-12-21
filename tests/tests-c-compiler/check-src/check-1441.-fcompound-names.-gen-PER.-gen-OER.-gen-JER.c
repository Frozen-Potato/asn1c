#undef NDEBUG
#include <assert.h>
#include <L.h>

static der_type_encoder_f *original;
static unsigned calls;

static asn_enc_rval_t
count(const asn_TYPE_descriptor_t *td, const void *ptr, int mode,
      ber_tlv_tag_t tag, asn_app_consume_bytes_f *cb, void *key) {
    calls++;
    return original(td, ptr, mode, tag, cb, key);
}

int
main(void) {
    L_t chain[27] = {0};
    int i;
    asn_TYPE_operation_t *leaf = asn_DEF_L.elements[0].type->op;
    original = leaf->der_encoder;
    leaf->der_encoder = count;
    chain[0].present = L_PR_i;
    for(i = 1; i <= 26; i++) {
        unsigned char buf[64];
        asn_enc_rval_t er;
        int j;
        chain[i].present = L_PR_n;
        chain[i].choice.n = &chain[i - 1];
        calls = 0;
        er = der_encode(&asn_DEF_L, &chain[i], NULL, NULL);
        assert(er.encoded == 2 * i + 3 && calls == 1);
        calls = 0;
        er = der_encode_to_buffer(&asn_DEF_L, &chain[i], buf, sizeof(buf));
        assert(er.encoded == 2 * i + 3 && calls == 2);
        for(j = 0; j < i; j++) {
            assert(buf[2*j] == 0xa1 && buf[2*j+1] == 2*(i-j) + 1);
        }
        assert(!memcmp(buf + 2*i, "\200\001\000", 3));
    }
    leaf->der_encoder = original;
    return 0;
}
