/*
 * The bytes of a type which the object set does not know are kept as they are:
 * they are not the DEFAULT of the member (module 2792).
 */
#undef	NDEBUG
#include <string.h>
#include <assert.h>
#include <T.h>

static void check(const char *ber, size_t n, int present) {
    unsigned char out[64];
    T_t *t = 0;
    asn_dec_rval_t rv = ber_decode(0, &asn_DEF_T, (void **)&t, ber, n);
    asn_enc_rval_t er;

    assert(rv.code == RC_OK && rv.consumed == n);
    assert(!!t->a == present);
    er = der_encode_to_buffer(&asn_DEF_T, t, out, sizeof(out));
    assert(er.encoded == (ssize_t)n && !memcmp(out, ber, n));
    ASN_STRUCT_FREE(asn_DEF_T, t);
}

int main(void) {
    /* id 9 is in no row: INTEGER 5 under it is written, absent stays so */
    check("\x30\x08\x80\x01\x09\xa1\x03\x02\x01\x05", 10, 1);
    check("\x30\x03\x80\x01\x09", 5, 0);
    return 0;
}
