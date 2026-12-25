/*
 * A segment of a constructed BIT STRING with no bits and unused bits above 0
 * is refused (KNOWN-ISSUES row 675, X.690 8.6.2.3, 8.6.4).
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <B.h>
#include <S.h>
#include <T.h>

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
    check(&asn_DEF_B, ATS_BER, "2307030200ff030103", NULL);
    check(&asn_DEF_B, ATS_BER, "2380030200ff0301030000", NULL);
    check(&asn_DEF_B, ATS_BER, "23092307030200ff030103", NULL);
    check(&asn_DEF_B, ATS_BER, "230b030200ff23052303030103", NULL);
    check(&asn_DEF_B, ATS_BER, "2380030200ff238003010700000000", NULL);
    check(&asn_DEF_B, ATS_BER, "2303030101", NULL);
    check(&asn_DEF_B, ATS_BER, "2303030103", NULL);
    check(&asn_DEF_B, ATS_BER, "2307030200ff030101", NULL);
    check(&asn_DEF_B, ATS_BER, "2307030200ff030107", NULL);
    check(&asn_DEF_B, ATS_BER, "2307030200ff030108", NULL);
    check(&asn_DEF_B, ATS_BER, "2303030108", NULL);
    check(&asn_DEF_B, ATS_BER, "030103", NULL);
    check(&asn_DEF_B, ATS_BER, "030101", NULL);
    check(&asn_DEF_B, ATS_BER, "2307030103030200ff", NULL);
    check(&asn_DEF_B, ATS_BER, "2308030203f8030200ff", NULL);
    check(&asn_DEF_B, ATS_BER, "2307030203f8030100", NULL);
    check(&asn_DEF_B, ATS_BER, "2300", "030100");
    check(&asn_DEF_B, ATS_BER, "2303030100", "030100");
    check(&asn_DEF_B, ATS_BER, "2307030200ff030100", "030200ff");
    check(&asn_DEF_B, ATS_BER, "2306030100030100", "030100");
    check(&asn_DEF_B, ATS_BER, "2307030100030200ff", "030200ff");
    check(&asn_DEF_B, ATS_BER, "2308030200ff030203f8", "030303fff8");
    check(&asn_DEF_B, ATS_BER, "2380030200ff0301000000", "030200ff");
    check(&asn_DEF_B, ATS_BER, "2380030100030203f80000", "030203f8");
    check(&asn_DEF_B, ATS_BER, "030100", "030100");
    check(&asn_DEF_B, ATS_BER, "030203f8", "030203f8");
    check(&asn_DEF_S, ATS_BER, "300c2307030200ff030103020101", NULL);
    check(&asn_DEF_S, ATS_BER, "300c2307030200ff030100020101", "3007030200ff020101");
    check(&asn_DEF_T, ATS_BER, "a2802307030200ff0301030000", NULL);
    check(&asn_DEF_T, ATS_BER, "a2802307030200ff0301000000", "a204030200ff");

    printf("%d failures\n", failures);
    return failures != 0;
}
