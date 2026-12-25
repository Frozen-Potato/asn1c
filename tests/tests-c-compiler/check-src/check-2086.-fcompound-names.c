/*
 * UPER and APER refuse an OBJECT IDENTIFIER or INTEGER of length 0
 * (KNOWN-ISSUES row 677, X.690 8.19.2, X.691 11.3, 11.4, 13.2.6, 24).
 * A last fragment of length 0 after 16K octets is still taken.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <O.h>
#include <R.h>
#include <I.h>
#include <S.h>
#include <L.h>
#include <A.h>
#include <W.h>
#include <G.h>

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
    int i;

    check(&asn_DEF_O, ATS_UNALIGNED_CANONICAL_PER, "00", NULL);
    check(&asn_DEF_O, ATS_ALIGNED_CANONICAL_PER, "00", NULL);
    check(&asn_DEF_I, ATS_UNALIGNED_CANONICAL_PER, "00", NULL);
    check(&asn_DEF_I, ATS_ALIGNED_CANONICAL_PER, "00", NULL);
    check(&asn_DEF_S, ATS_UNALIGNED_CANONICAL_PER, "00", NULL);
    check(&asn_DEF_S, ATS_ALIGNED_CANONICAL_PER, "00", NULL);
    check(&asn_DEF_L, ATS_UNALIGNED_CANONICAL_PER, "00", NULL);
    check(&asn_DEF_L, ATS_ALIGNED_CANONICAL_PER, "00", NULL);
    check(&asn_DEF_A, ATS_UNALIGNED_CANONICAL_PER, "00", NULL);
    check(&asn_DEF_A, ATS_ALIGNED_CANONICAL_PER, "00", NULL);
    check(&asn_DEF_W, ATS_UNALIGNED_CANONICAL_PER, "8000", NULL);
    check(&asn_DEF_W, ATS_ALIGNED_CANONICAL_PER, "8000", NULL);
    check(&asn_DEF_G, ATS_UNALIGNED_CANONICAL_PER, "0000", NULL);
    check(&asn_DEF_G, ATS_ALIGNED_CANONICAL_PER, "0000", NULL);
    check(&asn_DEF_R, ATS_UNALIGNED_CANONICAL_PER, "00", "00");
    check(&asn_DEF_R, ATS_ALIGNED_CANONICAL_PER, "00", "00");
    check(&asn_DEF_O, ATS_UNALIGNED_CANONICAL_PER, "012a", "012a");
    check(&asn_DEF_O, ATS_ALIGNED_CANONICAL_PER, "012a", "012a");
    check(&asn_DEF_I, ATS_UNALIGNED_CANONICAL_PER, "0100", "0100");
    check(&asn_DEF_I, ATS_ALIGNED_CANONICAL_PER, "0100", "0100");
    check(&asn_DEF_I, ATS_UNALIGNED_CANONICAL_PER, "0180", "0180");
    check(&asn_DEF_I, ATS_ALIGNED_CANONICAL_PER, "0180", "0180");
    check(&asn_DEF_S, ATS_UNALIGNED_CANONICAL_PER, "0100", "0100");
    check(&asn_DEF_S, ATS_ALIGNED_CANONICAL_PER, "0100", "0100");
    check(&asn_DEF_L, ATS_UNALIGNED_CANONICAL_PER, "010a", "010a");
    check(&asn_DEF_L, ATS_ALIGNED_CANONICAL_PER, "010a", "010a");
    check(&asn_DEF_A, ATS_UNALIGNED_CANONICAL_PER, "0100", "0100");
    check(&asn_DEF_A, ATS_ALIGNED_CANONICAL_PER, "0100", "0100");

    /* 16384 octets: one fragment, then a length of 0 (X.691 11.9.3.8) */
    for(i = 0; i < 2; i++) {
        static unsigned char in[16386];
        enum asn_transfer_syntax syntax =
            i ? ATS_ALIGNED_CANONICAL_PER : ATS_UNALIGNED_CANONICAL_PER;
        INTEGER_t *st = 0;
        asn_dec_rval_t rv;
        memset(in, 0x55, sizeof(in));
        in[0] = 0xc1;
        in[16385] = 0;
        rv = asn_decode(0, syntax, &asn_DEF_INTEGER, (void **)&st, in,
                        sizeof(in));
        assert(rv.code == RC_OK && rv.consumed == sizeof(in));
        assert(st->size == 16384 && !memcmp(st->buf, in + 1, st->size));
        ASN_STRUCT_FREE(asn_DEF_INTEGER, st);
    }

    printf("%d failures\n", failures);
    return failures != 0;
}
