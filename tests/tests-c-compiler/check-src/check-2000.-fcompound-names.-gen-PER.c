/*
 * 2000-components-of-order-OK: COMPONENTS OF a type defined later, in another
 * module, which has a COMPONENTS OF of its own; and permitted alphabets
 * written as ALL EXCEPT.
 *
 * Outer is tagged automatically (X.680 25.3); the tag written inside the
 * component "inner" keeps the IMPLICIT mode of its module (31.2.7).
 */
#undef  NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "Outer.h"
#include "NumericNoZero.h"
#include "PrintableNoZero.h"
#include "VisibleNoZero.h"
#include "Ia5NoZero.h"

static void
check_outer(void) {
    /* X.690 8.9, 8.14.3: the five components in textual order */
    static const unsigned char want[] = {
        0x30, 0x0e,
        0x80, 0x01, 0xff,               /* first [0] BOOLEAN */
        0x81, 0x01, 0x05,               /* second [1] INTEGER */
        0xa2, 0x03, 0x83, 0x01, 0x07,   /* inner [2] { item [3] IMPLICIT } */
        0x83, 0x01, 0x09                /* last [3] INTEGER */
    };
    unsigned char buf[64];
    Outer_t value;
    Outer_t *decoded = 0;
    asn_enc_rval_t er;
    asn_dec_rval_t rv;

    memset(&value, 0, sizeof(value));
    value.first = 1;
    value.second = 5;
    value.inner.item = 7;
    value.last = 9;

    er = der_encode_to_buffer(&asn_DEF_Outer, &value, buf, sizeof(buf));
    assert(er.encoded == sizeof(want));
    assert(!memcmp(buf, want, sizeof(want)));

    rv = ber_decode(0, &asn_DEF_Outer, (void **)&decoded, buf, er.encoded);
    assert(rv.code == RC_OK);
    assert(decoded->second == 5 && decoded->inner.item == 7
           && decoded->last == 9);
    ASN_STRUCT_FREE(asn_DEF_Outer, decoded);
}

static int
permitted(const asn_TYPE_descriptor_t *td, int ch) {
    uint8_t buf[2];
    OCTET_STRING_t st;

    memset(&st, 0, sizeof(st));
    buf[0] = ch;
    buf[1] = 0;
    st.buf = buf;
    st.size = 1;
    return asn_check_constraints(td, &st, 0, 0) == 0;
}

/* The characters of the type (X.680 41), "0" taken away */
static void
check_alphabet(const asn_TYPE_descriptor_t *td, const char *set) {
    int ch;
    int i;

    for(ch = 0; ch < 256; ch++) {
        int want = ch && ch != '0' && strchr(set, ch) != 0;
        if(permitted(td, ch) != want) {
            fprintf(stderr, "%s: character %d\n", td->name, ch);
            assert(!"permitted alphabet");
        }
    }

    for(i = 0; i < 100; i++) {
        void *value = 0;
        if(asn_random_fill(td, &value, 64) != 0) continue;
        assert(asn_check_constraints(td, value, 0, 0) == 0);
        ASN_STRUCT_FREE(*td, value);
    }
}

int
main(void) {
    char visible[128];
    int ch;
    int i;

    check_outer();

    check_alphabet(&asn_DEF_NumericNoZero, " 0123456789");
    check_alphabet(&asn_DEF_PrintableNoZero,
                   " '()+,-./:=?0123456789"
                   "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                   "abcdefghijklmnopqrstuvwxyz");
    for(i = 0, ch = ' '; ch <= '~'; ch++) visible[i++] = ch;
    visible[i] = 0;
    check_alphabet(&asn_DEF_VisibleNoZero, visible);
    /* IA5String also has the character 0 and the controls */
    for(ch = 0; ch < 256; ch++) {
        assert(permitted(&asn_DEF_Ia5NoZero, ch) == (ch < 128 && ch != '0'));
    }

    return 0;
}
