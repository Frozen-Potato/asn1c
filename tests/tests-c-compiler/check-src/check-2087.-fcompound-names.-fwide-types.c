/*
 * BER refuses an INTEGER or ENUMERATED whose first 9 bits are equal
 * (KNOWN-ISSUES row 674, X.690 8.3.2, 8.4). BASIC-OER still takes redundant
 * octets (X.696 10, 11.4).
 * As check-2083, with INTEGER_t.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <I.h>
#include <U.h>
#include <N.h>
#include <W.h>
#include <E.h>
#include <H.h>
#include <X.h>
#include <Q.h>

/* Octets as hex text */
static size_t
from_hex(const char *hex, unsigned char *out) {
    size_t n = 0;
    for(; *hex; hex += 2) {
        unsigned x;
        assert(sscanf(hex, "%2x", &x) == 1);
        out[n++] = (unsigned char)x;
    }
    return n;
}

static int failures;

static void
failed(const asn_TYPE_descriptor_t *td, const char *what, const char *hex) {
    printf("%s: %s: %s\n", td->name, what, hex);
    failures++;
}

/* BER in pieces of "step" octets: RC_OK with all of it used, or RC_FAIL */
static enum asn_dec_rval_code_e
ber_pieces(const asn_TYPE_descriptor_t *td, void **st, const unsigned char *buf,
           size_t size, size_t step) {
    size_t used = 0, avail = step;
    for(;;) {
        asn_dec_rval_t rv;
        if(avail > size) avail = size;
        rv = ber_decode(0, td, st, buf + used, avail - used);
        used += rv.consumed;
        if(rv.code == RC_OK) return used == size ? RC_OK : RC_FAIL;
        if(rv.code == RC_FAIL || avail == size) return rv.code;
        avail += step;
    }
}

/*
 * "in" is refused when "out" is NULL; else it is decoded and written as "out"
 * (in the same syntax; BER is written as DER). No shorter input is a value.
 */
static void
check(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
      const char *in, const char *out) {
    unsigned char buf[200], exp[200], got[200];
    size_t size = from_hex(in, buf), i;
    int ber = (syntax == ATS_BER);
    void *st;
    asn_dec_rval_t rv;

    for(i = ber ? 1 : size; i <= size; i++) {
        enum asn_dec_rval_code_e code;
        st = 0;
        if(ber) {
            code = ber_pieces(td, &st, buf, size, i);
        } else {
            rv = asn_decode(0, syntax, td, &st, buf, size);
            code = rv.code;
        }
        if(!out) {
            if(code != RC_FAIL) failed(td, "not refused", in);
        } else if(code != RC_OK) {
            failed(td, "not decoded", in);
        } else {
            asn_enc_rval_t er = asn_encode_to_buffer(
                0, ber ? ATS_DER : syntax, td, st, got, sizeof(got));
            size_t n = from_hex(out, exp);
            if(er.encoded != (ssize_t)n || memcmp(got, exp, n))
                failed(td, "written differently", in);
        }
        ASN_STRUCT_FREE(*td, st);
    }
    for(i = 0; i < size; i++) {
        st = 0;
        rv = asn_decode(0, syntax, td, &st, buf, i);
        if(rv.code == RC_OK) failed(td, "cut input accepted", in);
        ASN_STRUCT_FREE(*td, st);
    }
}

int
main(void) {
    check(&asn_DEF_I, ATS_BER, "02020000", NULL);
    check(&asn_DEF_U, ATS_BER, "02020000", NULL);
    check(&asn_DEF_N, ATS_BER, "02020000", NULL);
    check(&asn_DEF_W, ATS_BER, "02020000", NULL);
    check(&asn_DEF_E, ATS_BER, "0a020000", NULL);
    check(&asn_DEF_H, ATS_BER, "0a020000", NULL);
    check(&asn_DEF_I, ATS_BER, "02020001", NULL);
    check(&asn_DEF_U, ATS_BER, "02020001", NULL);
    check(&asn_DEF_N, ATS_BER, "02020001", NULL);
    check(&asn_DEF_W, ATS_BER, "02020001", NULL);
    check(&asn_DEF_E, ATS_BER, "0a020001", NULL);
    check(&asn_DEF_H, ATS_BER, "0a020001", NULL);
    check(&asn_DEF_I, ATS_BER, "0202007f", NULL);
    check(&asn_DEF_U, ATS_BER, "0202007f", NULL);
    check(&asn_DEF_N, ATS_BER, "0202007f", NULL);
    check(&asn_DEF_W, ATS_BER, "0202007f", NULL);
    check(&asn_DEF_E, ATS_BER, "0a02007f", NULL);
    check(&asn_DEF_H, ATS_BER, "0a02007f", NULL);
    check(&asn_DEF_I, ATS_BER, "0202ff80", NULL);
    check(&asn_DEF_U, ATS_BER, "0202ff80", NULL);
    check(&asn_DEF_N, ATS_BER, "0202ff80", NULL);
    check(&asn_DEF_W, ATS_BER, "0202ff80", NULL);
    check(&asn_DEF_E, ATS_BER, "0a02ff80", NULL);
    check(&asn_DEF_H, ATS_BER, "0a02ff80", NULL);
    check(&asn_DEF_I, ATS_BER, "0202ffff", NULL);
    check(&asn_DEF_U, ATS_BER, "0202ffff", NULL);
    check(&asn_DEF_N, ATS_BER, "0202ffff", NULL);
    check(&asn_DEF_W, ATS_BER, "0202ffff", NULL);
    check(&asn_DEF_E, ATS_BER, "0a02ffff", NULL);
    check(&asn_DEF_H, ATS_BER, "0a02ffff", NULL);
    check(&asn_DEF_I, ATS_BER, "0203000001", NULL);
    check(&asn_DEF_U, ATS_BER, "0203000001", NULL);
    check(&asn_DEF_N, ATS_BER, "0203000001", NULL);
    check(&asn_DEF_W, ATS_BER, "0203000001", NULL);
    check(&asn_DEF_E, ATS_BER, "0a03000001", NULL);
    check(&asn_DEF_H, ATS_BER, "0a03000001", NULL);
    check(&asn_DEF_I, ATS_BER, "0203ffff80", NULL);
    check(&asn_DEF_U, ATS_BER, "0203ffff80", NULL);
    check(&asn_DEF_N, ATS_BER, "0203ffff80", NULL);
    check(&asn_DEF_W, ATS_BER, "0203ffff80", NULL);
    check(&asn_DEF_E, ATS_BER, "0a03ffff80", NULL);
    check(&asn_DEF_H, ATS_BER, "0a03ffff80", NULL);
    check(&asn_DEF_I, ATS_BER, "020400000080", NULL);
    check(&asn_DEF_U, ATS_BER, "020400000080", NULL);
    check(&asn_DEF_N, ATS_BER, "020400000080", NULL);
    check(&asn_DEF_W, ATS_BER, "020400000080", NULL);
    check(&asn_DEF_E, ATS_BER, "0a0400000080", NULL);
    check(&asn_DEF_H, ATS_BER, "0a0400000080", NULL);
    check(&asn_DEF_I, ATS_BER, "020100", "020100");
    check(&asn_DEF_I, ATS_BER, "020101", "020101");
    check(&asn_DEF_I, ATS_BER, "02017f", "02017f");
    check(&asn_DEF_I, ATS_BER, "02020080", "02020080");
    check(&asn_DEF_I, ATS_BER, "020200ff", "020200ff");
    check(&asn_DEF_I, ATS_BER, "02020100", "02020100");
    check(&asn_DEF_I, ATS_BER, "02047fffffff", "02047fffffff");
    check(&asn_DEF_I, ATS_BER, "020180", "020180");
    check(&asn_DEF_I, ATS_BER, "0201ff", "0201ff");
    check(&asn_DEF_I, ATS_BER, "0202ff7f", "0202ff7f");
    check(&asn_DEF_I, ATS_BER, "0202ff00", "0202ff00");
    check(&asn_DEF_I, ATS_BER, "020480000000", "020480000000");
    check(&asn_DEF_N, ATS_BER, "020500ffffffff", "020500ffffffff");
    check(&asn_DEF_U, ATS_BER, "020200ff", "020200ff");
    check(&asn_DEF_W, ATS_BER, "020900ffffffffffffffff", "020900ffffffffffffffff");
    check(&asn_DEF_E, ATS_BER, "0a0101", "0a0101");
    check(&asn_DEF_H, ATS_BER, "0a01ff", "0a01ff");
    check(&asn_DEF_H, ATS_BER, "0a0203e8", "0a0203e8");
    check(&asn_DEF_X, ATS_BER, "a380020200010000", NULL);
    check(&asn_DEF_X, ATS_BER, "a3800201010000", "a303020101");
    check(&asn_DEF_Q, ATS_BER, "300402020001", NULL);
    check(&asn_DEF_Q, ATS_BER, "300702010102020007", NULL);
    check(&asn_DEF_Q, ATS_BER, "300902010130040a020001", NULL);
    check(&asn_DEF_Q, ATS_BER, "300802010130030a0101", "300802010130030a0101");
    check(&asn_DEF_I, ATS_CANONICAL_OER, "020001", "0101");
    check(&asn_DEF_E, ATS_CANONICAL_OER, "820001", "01");

    printf("%d failures\n", failures);
    return failures != 0;
}
