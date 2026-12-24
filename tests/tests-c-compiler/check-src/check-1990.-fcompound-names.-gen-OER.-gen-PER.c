/*
 * Small values at the edges of the C runtime (1990-small-runtime-values-OK):
 * BIT STRING 23 00, XER of an empty value without a buffer, comparison of
 * named-bit values, a fixed-size named-bit BIT STRING with too many octets in
 * OER, a SET OF element which fails to encode, an empty XER element.
 * The expected octets are worked out by hand from X.690 and X.696.
 */
#undef  NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Bits.h"
#include "Flags.h"
#include "Fixed.h"
#include "Items.h"
#include "Text.h"
#include "Wide.h"
#include "Str.h"

static unsigned char out[512];

static void
expect(const asn_TYPE_descriptor_t *td, const void *v,
       enum asn_transfer_syntax syntax, const void *bytes, ssize_t len) {
    asn_enc_rval_t er =
        asn_encode_to_buffer(0, syntax, td, v, out, sizeof(out));
    if(er.encoded != len || (len > 0 && memcmp(out, bytes, len))) {
        fprintf(stderr, "%s syntax %d: encoded %zd \"%.*s\"\n", td->name,
                syntax, er.encoded, (int)(er.encoded > 0 ? er.encoded : 0),
                out);
        assert(!"Unexpected encoding");
    }
    if(len < 0) {
        assert(er.failed_type != 0);
        assert(er.structure_ptr != 0);
    }
}

static void *
decode(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
       const void *bytes, size_t len) {
    void *v = 0;
    asn_dec_rval_t rv = asn_decode(0, syntax, td, &v, bytes, len);
    assert(rv.code == RC_OK && rv.consumed == len);
    return v;
}

/* X.690 8.6.4: an empty constructed BIT STRING is the empty value */
static void
check_empty_constructed(void) {
    static const unsigned char definite[] = {0x23, 0x00};
    static const unsigned char indefinite[] = {0x23, 0x80, 0x00, 0x00};
    static const unsigned char der[] = {0x03, 0x01, 0x00};
    int i;

    for(i = 0; i < 2; i++) {
        Bits_t *v = decode(&asn_DEF_Bits, ATS_BER,
                           i ? indefinite : definite, i ? 4 : 2);
        assert(v->buf && v->size == 0 && v->bits_unused == 0);
        assert(asn_check_constraints(&asn_DEF_Bits, v, 0, 0) == 0);
        expect(&asn_DEF_Bits, v, ATS_DER, der, 3);
        expect(&asn_DEF_Bits, v, ATS_CANONICAL_XER, "<Bits/>", 7);
        ASN_STRUCT_FREE(asn_DEF_Bits, v);
    }
}

/* An empty value without a buffer is written as one with a buffer */
static void
check_empty_without_buffer(const asn_TYPE_descriptor_t *td, void *with,
                           const void *without) {
    static const enum asn_transfer_syntax syntax[] = {
        ATS_BASIC_XER, ATS_CANONICAL_XER};
    unsigned char want[128];
    int i;

    for(i = 0; i < 2; i++) {
        asn_enc_rval_t er = asn_encode_to_buffer(0, syntax[i], td, with, want,
                                                 sizeof(want));
        assert(er.encoded > 0);
        expect(td, without, syntax[i], want, er.encoded);
    }
}

static void
check_empty_values(void) {
    static uint8_t none[1];
    Bits_t bits, bits_with;
    BMPString_t text, text_with;
    UniversalString_t wide, wide_with;

    memset(&bits, 0, sizeof(bits));
    memset(&text, 0, sizeof(text));
    memset(&wide, 0, sizeof(wide));
    bits_with = bits;
    text_with = text;
    wide_with = wide;
    bits_with.buf = text_with.buf = wide_with.buf = none;

    check_empty_without_buffer(&asn_DEF_Bits, &bits_with, &bits);
    check_empty_without_buffer(&asn_DEF_Text, &text_with, &text);
    check_empty_without_buffer(&asn_DEF_Wide, &wide_with, &wide);
    expect(&asn_DEF_Bits, &bits, ATS_CANONICAL_XER, "<Bits/>", 7);
    expect(&asn_DEF_Text, &text, ATS_CANONICAL_XER, "<Text/>", 7);
    expect(&asn_DEF_Wide, &wide, ATS_CANONICAL_XER, "<Wide/>", 7);

    /* A value with octets and without a buffer stays an error */
    bits.size = 1;
    text.size = 2;
    wide.size = 4;
    expect(&asn_DEF_Bits, &bits, ATS_CANONICAL_XER, "", -1);
    expect(&asn_DEF_Text, &text, ATS_CANONICAL_XER, "", -1);
    expect(&asn_DEF_Wide, &wide, ATS_CANONICAL_XER, "", -1);
}

static int
compare(const void *a, const void *b) {
    return asn_DEF_Flags.op->compare_struct(&asn_DEF_Flags, a, b);
}

/* Unused bits are not value bits; trailing 0 bits of named bits neither */
static void
check_compare(void) {
    uint8_t ones[] = {0xff, 0x00}, high[] = {0xf0, 0x00}, one[] = {0x80};
    Flags_t a, b, c, d;

    memset(&a, 0, sizeof(a));
    b = c = d = a;
    a.buf = ones, a.size = 1, a.bits_unused = 4;
    b.buf = high, b.size = 1, b.bits_unused = 4;
    c.buf = high, c.size = 2, c.bits_unused = 3;
    d.buf = one, d.size = 1, d.bits_unused = 7;
    assert(compare(&a, &b) == 0);
    assert(compare(&b, &a) == 0);
    assert(compare(&a, &c) == 0);
    assert(compare(&d, &a) < 0);
    assert(compare(&a, &d) > 0);
}

/* X.696 13.2.4: 0 bits are removed to satisfy the fixed size of 12 bits */
static void
check_oer_fixed_size(void) {
    static const unsigned char want[] = {0xe0, 0x00};
    uint8_t buf[4] = {0xe0, 0x00, 0x00, 0x00};
    Fixed_t v;

    memset(&v, 0, sizeof(v));
    v.buf = buf;
    v.size = 2, v.bits_unused = 4;
    expect(&asn_DEF_Fixed, &v, ATS_CANONICAL_OER, want, 2);
    v.size = 3, v.bits_unused = 0;
    expect(&asn_DEF_Fixed, &v, ATS_CANONICAL_OER, want, 2);
    v.size = 4, v.bits_unused = 7;
    expect(&asn_DEF_Fixed, &v, ATS_BASIC_OER, want, 2);
    /* The unused bits of the last octet are not value bits */
    buf[2] = 0x7f;
    v.size = 3, v.bits_unused = 7;
    expect(&asn_DEF_Fixed, &v, ATS_CANONICAL_OER, want, 2);
    /* A 1 bit beyond the size stays an error */
    v.bits_unused = 0;
    expect(&asn_DEF_Fixed, &v, ATS_CANONICAL_OER, "", -1);
    buf[2] = 0;
    buf[1] = 0x08;  /* bit 12 */
    expect(&asn_DEF_Fixed, &v, ATS_CANONICAL_OER, "", -1);
}

/* A failing element must not leak the encodings set aside (LeakSanitizer) */
static void
check_set_of_failure(void) {
    static const unsigned char ber[] = {0x31, 0x06, 0x03, 0x02,
                                        0x00, 0xff, 0x23, 0x00};
    Items_t *v = decode(&asn_DEF_Items, ATS_BER, ber, sizeof(ber));
    BIT_STRING_t *bad = v->list.array[1];
    uint8_t *keep = bad->buf;

    assert(v->list.count == 2);
    bad->buf = 0;
    bad->size = 1;
    expect(&asn_DEF_Items, v, ATS_CANONICAL_XER, "", -1);
    expect(&asn_DEF_Items, v, ATS_BASIC_XER, "", -1);
    bad->buf = keep;
    bad->size = 0;
    ASN_STRUCT_FREE(asn_DEF_Items, v);
}

static void
check_empty_element(void) {
    static const char *xml[] = {"<Str><s/></Str>", "<Str><s></s></Str>"};
    int i;

    for(i = 0; i < 2; i++) {
        Str_t *v = decode(&asn_DEF_Str, ATS_BASIC_XER, xml[i], strlen(xml[i]));
        assert(v->s.size == 0);
        ASN_STRUCT_FREE(asn_DEF_Str, v);
    }
}

int
main() {
    check_empty_constructed();
    check_empty_values();
    check_compare();
    check_oer_fixed_size();
    check_set_of_failure();
    check_empty_element();
    return 0;
}
