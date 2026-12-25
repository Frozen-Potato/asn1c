/*
 * OER, UPER and APER refuse contents whose last subidentifier is not finished
 * (KNOWN-ISSUES row 676, X.690 8.19.2, 8.20.2).
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <asn_application.h>
#include <O.h>
#include <R.h>
#include <L.h>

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
    check(&asn_DEF_O, ATS_CANONICAL_OER, "02829f", NULL);
    check(&asn_DEF_O, ATS_UNALIGNED_CANONICAL_PER, "02829f", NULL);
    check(&asn_DEF_O, ATS_ALIGNED_CANONICAL_PER, "02829f", NULL);
    check(&asn_DEF_R, ATS_CANONICAL_OER, "02829f", NULL);
    check(&asn_DEF_R, ATS_UNALIGNED_CANONICAL_PER, "02829f", NULL);
    check(&asn_DEF_R, ATS_ALIGNED_CANONICAL_PER, "02829f", NULL);
    check(&asn_DEF_O, ATS_BER, "0602829f", NULL);
    check(&asn_DEF_R, ATS_BER, "0d02829f", NULL);
    check(&asn_DEF_O, ATS_CANONICAL_OER, "0181", NULL);
    check(&asn_DEF_O, ATS_UNALIGNED_CANONICAL_PER, "0181", NULL);
    check(&asn_DEF_O, ATS_ALIGNED_CANONICAL_PER, "0181", NULL);
    check(&asn_DEF_R, ATS_CANONICAL_OER, "0181", NULL);
    check(&asn_DEF_R, ATS_UNALIGNED_CANONICAL_PER, "0181", NULL);
    check(&asn_DEF_R, ATS_ALIGNED_CANONICAL_PER, "0181", NULL);
    check(&asn_DEF_O, ATS_BER, "060181", NULL);
    check(&asn_DEF_R, ATS_BER, "0d0181", NULL);
    check(&asn_DEF_O, ATS_CANONICAL_OER, "0180", NULL);
    check(&asn_DEF_O, ATS_UNALIGNED_CANONICAL_PER, "0180", NULL);
    check(&asn_DEF_O, ATS_ALIGNED_CANONICAL_PER, "0180", NULL);
    check(&asn_DEF_R, ATS_CANONICAL_OER, "0180", NULL);
    check(&asn_DEF_R, ATS_UNALIGNED_CANONICAL_PER, "0180", NULL);
    check(&asn_DEF_R, ATS_ALIGNED_CANONICAL_PER, "0180", NULL);
    check(&asn_DEF_O, ATS_BER, "060180", NULL);
    check(&asn_DEF_R, ATS_BER, "0d0180", NULL);
    check(&asn_DEF_O, ATS_CANONICAL_OER, "022a81", NULL);
    check(&asn_DEF_O, ATS_UNALIGNED_CANONICAL_PER, "022a81", NULL);
    check(&asn_DEF_O, ATS_ALIGNED_CANONICAL_PER, "022a81", NULL);
    check(&asn_DEF_R, ATS_CANONICAL_OER, "022a81", NULL);
    check(&asn_DEF_R, ATS_UNALIGNED_CANONICAL_PER, "022a81", NULL);
    check(&asn_DEF_R, ATS_ALIGNED_CANONICAL_PER, "022a81", NULL);
    check(&asn_DEF_O, ATS_BER, "06022a81", NULL);
    check(&asn_DEF_R, ATS_BER, "0d022a81", NULL);
    check(&asn_DEF_O, ATS_CANONICAL_OER, "042a8837ff", NULL);
    check(&asn_DEF_O, ATS_UNALIGNED_CANONICAL_PER, "042a8837ff", NULL);
    check(&asn_DEF_O, ATS_ALIGNED_CANONICAL_PER, "042a8837ff", NULL);
    check(&asn_DEF_R, ATS_CANONICAL_OER, "042a8837ff", NULL);
    check(&asn_DEF_R, ATS_UNALIGNED_CANONICAL_PER, "042a8837ff", NULL);
    check(&asn_DEF_R, ATS_ALIGNED_CANONICAL_PER, "042a8837ff", NULL);
    check(&asn_DEF_O, ATS_BER, "06042a8837ff", NULL);
    check(&asn_DEF_R, ATS_BER, "0d042a8837ff", NULL);
    check(&asn_DEF_O, ATS_CANONICAL_OER, "012a", "012a");
    check(&asn_DEF_O, ATS_UNALIGNED_CANONICAL_PER, "012a", "012a");
    check(&asn_DEF_O, ATS_ALIGNED_CANONICAL_PER, "012a", "012a");
    check(&asn_DEF_R, ATS_CANONICAL_OER, "012a", "012a");
    check(&asn_DEF_R, ATS_UNALIGNED_CANONICAL_PER, "012a", "012a");
    check(&asn_DEF_R, ATS_ALIGNED_CANONICAL_PER, "012a", "012a");
    check(&asn_DEF_O, ATS_CANONICAL_OER, "02821f", "02821f");
    check(&asn_DEF_O, ATS_UNALIGNED_CANONICAL_PER, "02821f", "02821f");
    check(&asn_DEF_O, ATS_ALIGNED_CANONICAL_PER, "02821f", "02821f");
    check(&asn_DEF_R, ATS_CANONICAL_OER, "02821f", "02821f");
    check(&asn_DEF_R, ATS_UNALIGNED_CANONICAL_PER, "02821f", "02821f");
    check(&asn_DEF_R, ATS_ALIGNED_CANONICAL_PER, "02821f", "02821f");
    check(&asn_DEF_O, ATS_CANONICAL_OER, "042a883703", "042a883703");
    check(&asn_DEF_O, ATS_UNALIGNED_CANONICAL_PER, "042a883703", "042a883703");
    check(&asn_DEF_O, ATS_ALIGNED_CANONICAL_PER, "042a883703", "042a883703");
    check(&asn_DEF_R, ATS_CANONICAL_OER, "042a883703", "042a883703");
    check(&asn_DEF_R, ATS_UNALIGNED_CANONICAL_PER, "042a883703", "042a883703");
    check(&asn_DEF_R, ATS_ALIGNED_CANONICAL_PER, "042a883703", "042a883703");
    check(&asn_DEF_L, ATS_UNALIGNED_CANONICAL_PER, "010181", NULL);
    check(&asn_DEF_L, ATS_ALIGNED_CANONICAL_PER, "010181", NULL);
    check(&asn_DEF_L, ATS_CANONICAL_OER, "01010181", NULL);

    printf("%d failures\n", failures);
    return failures != 0;
}
