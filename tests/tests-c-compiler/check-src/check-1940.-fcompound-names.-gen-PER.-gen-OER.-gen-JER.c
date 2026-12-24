/*
 * Objects of one set whose types are written with the same text in modules
 * that give its names different meanings (1940-open-type-object-module-OK):
 * each type has the constraints and tags of the module that writes it.
 * The expected octets are worked out by hand from X.691 (UPER, APER), X.696
 * (OER) and X.690 (DER).
 */
#undef  NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "PDU.h"

#define TEN "\x41\x42\x43\x44\x45\x46\x47\x48\x49\x4a"

struct vector {
    int id;
    int present;
    const char *der, *uper, *aper, *oer;    /* hexadecimal */
};

static const struct vector vectors[] = {
    {1, PDU__v_PR_INTEGER_0_max_, "3008800101A103020105",
     "010101A0", "010101A0", "01010105"},
    {2, PDU__v_PR_INTEGER_0_max_2, "3009800102A104020201F4",
     "0102027D00", "01020201F4", "01020201F4"},
    {3, PDU__v_PR_SEQUENCE_a_INTEGER_0_max_t_T_,
     "3010800103A10B3009800201F48103011170",
     "0103047D222E00", "01030601F48001" "1170", "01030601F400011170"},
    {4, PDU__v_PR_SEQUENCE_a_INTEGER_0_max_t_T_2,
     "300D800104A1083006800105810102",
     "010401B0", "010401B0", "0104020502"},
    {5, PDU__v_PR_OCTET_STRING_SIZE_1_max_, "3009800105A10404024142",
     "010503282840", "010503204142", "010503024142"},
    {6, PDU__v_PR_OCTET_STRING_SIZE_1_max_2,
     "3011800106A10C040A4142434445464748494A",
     "01060C025050" "90D1115191D2125280", "01060C00094142434445464748494A",
     "01060B0A4142434445464748494A"},
    {7, PDU__v_PR_ENUMERATED_x_y_max_, "3008800107A1030A0107",
     "01070180", "01070180", "01070107"},
    {8, PDU__v_PR_ENUMERATED_x_y_max_2, "3009800108A1040A0203E8",
     "01080180", "01080180", "0108038203E8"},
    {11, PDU__v_PR_SEQUENCE_n_INTEGER_f_BOOLEAN_,
     "300D80010BA10830068001058101FF",
     "010B03010580", "010B03010580", "010B030105FF"},
    {12, PDU__v_PR_SEQUENCE_n_INTEGER_f_BOOLEAN_2,
     "300D80010CA10830060201050101FF",
     "010C03010580", "010C03010580", "010C030105FF"},
    {13, PDU__v_PR_SEQUENCE_i_CLASSX_id_Inner_w_CLASSX_Type_Inner_i_,
     "300F80010DA10A300880010AA103020105",
     "010D04010A01A0", "010D04010A01A0", "010D04010A0105"},
    {14, PDU__v_PR_SEQUENCE_i_CLASSX_id_Inner_w_CLASSX_Type_Inner_i_2,
     "301080010EA10B300980010AA104020201F4",
     "010E05010A027D00", "010E05010A0201F4", "010E05010A0201F4"},
    /* the same type as that of the first object, in the same module */
    {15, PDU__v_PR_INTEGER_0_max_, "300880010FA103020105",
     "010F01A0", "010F01A0", "010F0105"},
};

static size_t
unhex(const char *hex, unsigned char *out) {
    size_t n = 0;
    unsigned int byte;

    for(; hex[0]; hex += 2) {
        assert(sscanf(hex, "%2x", &byte) == 1);
        out[n++] = (unsigned char)byte;
    }
    return n;
}

/* The value of the object with `v->id` */
static void
fill(PDU_t *pdu, const struct vector *v) {
    static uint8_t octets[] = TEN;

    memset(pdu, 0, sizeof(*pdu));
    pdu->id = v->id;
    pdu->v.present = v->present;
    switch(v->id) {
    case 1: case 15:
        pdu->v.choice.INTEGER_0_max_ = 5;
        break;
    case 2:
        pdu->v.choice.INTEGER_0_max_2 = 500;
        break;
    case 3:
        pdu->v.choice.SEQUENCE_a_INTEGER_0_max_t_T_.a = 500;
        pdu->v.choice.SEQUENCE_a_INTEGER_0_max_t_T_.t = 70000;
        break;
    case 4:
        pdu->v.choice.SEQUENCE_a_INTEGER_0_max_t_T_2.a = 5;
        pdu->v.choice.SEQUENCE_a_INTEGER_0_max_t_T_2.t = 2;
        break;
    case 5:
        pdu->v.choice.OCTET_STRING_SIZE_1_max_.buf = octets;
        pdu->v.choice.OCTET_STRING_SIZE_1_max_.size = 2;
        break;
    case 6:
        pdu->v.choice.OCTET_STRING_SIZE_1_max_2.buf = octets;
        pdu->v.choice.OCTET_STRING_SIZE_1_max_2.size = 10;
        break;
    case 7:
        pdu->v.choice.ENUMERATED_x_y_max_ = 7;
        break;
    case 8:
        pdu->v.choice.ENUMERATED_x_y_max_2 = 1000;
        break;
    case 11:
        pdu->v.choice.SEQUENCE_n_INTEGER_f_BOOLEAN_.n = 5;
        pdu->v.choice.SEQUENCE_n_INTEGER_f_BOOLEAN_.f = 1;
        break;
    case 12:
        pdu->v.choice.SEQUENCE_n_INTEGER_f_BOOLEAN_2.n = 5;
        pdu->v.choice.SEQUENCE_n_INTEGER_f_BOOLEAN_2.f = 1;
        break;
    case 13:
        pdu->v.choice.SEQUENCE_i_CLASSX_id_Inner_w_CLASSX_Type_Inner_i_.i = 10;
        pdu->v.choice.SEQUENCE_i_CLASSX_id_Inner_w_CLASSX_Type_Inner_i_.w.present =
            PDU__v__SEQUENCE_i_CLASSX_id_Inner_w_CLASSX_Type_Inner_i___w_PR_INTEGER_0_max_;
        pdu->v.choice.SEQUENCE_i_CLASSX_id_Inner_w_CLASSX_Type_Inner_i_.w.choice
            .INTEGER_0_max_ = 5;
        break;
    case 14:
        pdu->v.choice.SEQUENCE_i_CLASSX_id_Inner_w_CLASSX_Type_Inner_i_2.i = 10;
        pdu->v.choice.SEQUENCE_i_CLASSX_id_Inner_w_CLASSX_Type_Inner_i_2.w.present =
            PDU__v__SEQUENCE_i_CLASSX_id_Inner_w_CLASSX_Type_Inner_i_2__w_PR_INTEGER_0_max_;
        pdu->v.choice.SEQUENCE_i_CLASSX_id_Inner_w_CLASSX_Type_Inner_i_2.w.choice
            .INTEGER_0_max_ = 500;
        break;
    default:
        assert(!"unknown id");
    }
}

/* Encode, compare with `want` (if any), decode and encode as DER again */
static void
round_trip(const PDU_t *pdu, enum asn_transfer_syntax how, const char *want,
           const char *want_der) {
    unsigned char buf[1024], expected[128], der[128];
    size_t der_len = unhex(want_der, der);
    unsigned char again[128];
    PDU_t *decoded = 0;
    asn_enc_rval_t er;
    asn_dec_rval_t dr;

    er = asn_encode_to_buffer(0, how, &asn_DEF_PDU, pdu, buf, sizeof(buf));
    assert(er.encoded > 0);
    if(want) {
        size_t len = unhex(want, expected);
        assert(er.encoded == (ssize_t)len);
        assert(memcmp(buf, expected, len) == 0);
    }
    dr = asn_decode(0, how, &asn_DEF_PDU, (void **)&decoded, buf, er.encoded);
    assert(dr.code == RC_OK);
    /* the XER decoder leaves the final newline */
    assert(dr.consumed + (how == ATS_BASIC_XER) == (size_t)er.encoded);
    assert(decoded->v.present == pdu->v.present);
    er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_PDU, decoded, again,
                              sizeof(again));
    assert(er.encoded == (ssize_t)der_len);
    assert(memcmp(again, der, der_len) == 0);
    ASN_STRUCT_FREE(asn_DEF_PDU, decoded);
}

static int
valid(const PDU_t *pdu) {
    char errbuf[128];
    size_t errlen = sizeof(errbuf);

    return asn_check_constraints(&asn_DEF_PDU, pdu, errbuf, &errlen) == 0;
}

int
main(void) {
    size_t i;
    PDU_t pdu;

    for(i = 0; i < sizeof(vectors) / sizeof(vectors[0]); i++) {
        const struct vector *v = &vectors[i];
        printf("id %d\n", v->id);
        fill(&pdu, v);
        assert(valid(&pdu));
        round_trip(&pdu, ATS_DER, v->der, v->der);
        round_trip(&pdu, ATS_UNALIGNED_BASIC_PER, v->uper, v->der);
        round_trip(&pdu, ATS_ALIGNED_BASIC_PER, v->aper, v->der);
        round_trip(&pdu, ATS_CANONICAL_OER, v->oer, v->der);
        round_trip(&pdu, ATS_BASIC_XER, 0, v->der);
        round_trip(&pdu, ATS_JER, 0, v->der);
    }

    /* The bounds are those of each module's `max` */
    fill(&pdu, &vectors[0]);
    pdu.v.choice.INTEGER_0_max_ = 8;
    assert(!valid(&pdu));
    fill(&pdu, &vectors[1]);
    pdu.v.choice.INTEGER_0_max_2 = 1000;
    assert(valid(&pdu));
    pdu.v.choice.INTEGER_0_max_2 = 1001;
    assert(!valid(&pdu));
    fill(&pdu, &vectors[4]);
    pdu.v.choice.OCTET_STRING_SIZE_1_max_.size = 8;
    assert(!valid(&pdu));

    return 0;
}
