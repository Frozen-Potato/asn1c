/*
 * A type without a decoder or an encoder of a transfer syntax (ANY has no OER
 * ones, an open type CHOICE no BER, XER or OER decoder) is refused cleanly:
 * the entry points do not call a NULL function pointer (KNOWN-ISSUES row 597).
 */
#undef	NDEBUG
#include <assert.h>
#include <errno.h>
#include <string.h>

#include <asn_application.h>
#include <ANY.h>
#include <OPEN_TYPE.h>
#include <oer_decoder.h>
#include <oer_encoder.h>
#include <ber_decoder.h>
#include <xer_decoder.h>

static void
refused(asn_dec_rval_t rv) {
    assert(rv.code == RC_FAIL);
    assert(rv.consumed == 0);
}

int
main(void) {
    static const uint8_t data[] = {0x02, 0x05, 0x00};
    uint8_t out[16];
    asn_TYPE_descriptor_t ot = asn_DEF_ANY;
    ANY_t any;
    void *s = 0;
    asn_enc_rval_t er;

    refused(asn_decode(0, ATS_CANONICAL_OER, &asn_DEF_ANY, &s, data,
                       sizeof(data)));
    refused(asn_decode(0, ATS_BASIC_OER, &asn_DEF_ANY, &s, data,
                       sizeof(data)));
    refused(oer_decode(0, &asn_DEF_ANY, &s, data, sizeof(data)));
    assert(oer_open_type_get(0, &asn_DEF_ANY, 0, &s, data, sizeof(data)) == -1);
    assert(!s);

    memset(&any, 0, sizeof(any));
    any.buf = (uint8_t *)data;
    any.size = sizeof(data);
    errno = 0;
    er = asn_encode_to_buffer(0, ATS_CANONICAL_OER, &asn_DEF_ANY, &any, out,
                              sizeof(out));
    assert(er.encoded == -1 && errno == ENOENT);
    er = oer_encode(&asn_DEF_ANY, &any, 0, 0);
    assert(er.encoded == -1 && er.failed_type == &asn_DEF_ANY);
    er = oer_encode_to_buffer(&asn_DEF_ANY, 0, &any, out, sizeof(out));
    assert(er.encoded == -1 && er.failed_type == &asn_DEF_ANY);
    assert(oer_open_type_put(&asn_DEF_ANY, 0, &any, 0, 0) == -1);

    ot.op = &asn_OP_OPEN_TYPE;
    refused(ber_decode(0, &ot, &s, data, sizeof(data)));
    refused(xer_decode(0, &ot, &s, data, sizeof(data)));
    assert(!s);

    return 0;
}
