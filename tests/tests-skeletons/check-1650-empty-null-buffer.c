/*
 * An empty value may have no buffer (buf NULL, size 0). No encoder or helper
 * may do pointer arithmetic on that NULL (undefined behaviour: the clang
 * UndefinedBehaviorSanitizer stops on "NULL + 0"), and where both forms of the
 * empty value are encoded, the octets are the same.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <asn_internal.h>
#include <asn_application.h>
#include <ANY.h>
#include <BIT_STRING.h>
#include <BMPString.h>
#include <EXTERNAL_type.h>
#include <GeneralString.h>
#include <GeneralizedTime.h>
#include <GraphicString.h>
#include <IA5String.h>
#include <INTEGER.h>
#include <ISO646String.h>
#include <NumericString.h>
#include <OBJECT_IDENTIFIER.h>
#include <OCTET_STRING.h>
#include <ObjectDescriptor.h>
#include <PrintableString.h>
#include <REAL.h>
#include <RELATIVE-OID.h>
#include <T61String.h>
#include <TeletexString.h>
#include <UTCTime.h>
#include <UTF8String.h>
#include <UniversalString.h>
#include <VideotexString.h>
#include <VisibleString.h>
#include <per_encoder.h>

static uint8_t out[512];
static size_t out_len;

static int
sink(const void *p, size_t n, void *key) {
    (void)key;
    if(n > sizeof(out) - out_len) return -1;
    if(n) memcpy(out + out_len, p, n);
    out_len += n;
    return 0;
}

static const enum asn_transfer_syntax syntaxes[] = {
    ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER,
#ifdef ASN_ENABLE_JER_SUPPORT
    ATS_JER, ATS_JER_MINIFIED,
#endif
#ifndef ASN_DISABLE_OER_SUPPORT
    ATS_BASIC_OER, ATS_CANONICAL_OER,
#endif
#ifndef ASN_DISABLE_PER_SUPPORT
    ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
#endif
};
#define NSYNTAXES (sizeof(syntaxes) / sizeof(syntaxes[0]))

#ifndef ASN_DISABLE_PER_SUPPORT
/* unconstrained, SIZE(0), SIZE(0..20), SIZE(1..20,...), SIZE(0..MAX) */
static const asn_per_constraints_t per_cts[] = {
    {{APC_UNCONSTRAINED, -1, -1, 0, 0}, {APC_UNCONSTRAINED, -1, -1, 0, 0},
     0, 0},
    {{APC_UNCONSTRAINED, -1, -1, 0, 0}, {APC_CONSTRAINED, 0, 0, 0, 0}, 0, 0},
    {{APC_UNCONSTRAINED, -1, -1, 0, 0}, {APC_CONSTRAINED, 5, 5, 0, 20}, 0, 0},
    {{APC_UNCONSTRAINED, -1, -1, 0, 0},
     {APC_CONSTRAINED | APC_EXTENSIBLE, 5, 5, 1, 20}, 0, 0},
    {{APC_UNCONSTRAINED, -1, -1, 0, 0}, {APC_SEMI_CONSTRAINED, -1, -1, 0, 0},
     0, 0},
};
#endif

/*
 * Encode both forms of the empty value. Where the form without a buffer is
 * encoded, the form with one is too, to the same octets. Some encoders refuse
 * the form without a buffer (INTEGER, REAL, some text encoders).
 */
static void
compare_outputs(const char *type, int what, asn_enc_rval_t with,
                const uint8_t *with_out, size_t with_len,
                asn_enc_rval_t without) {
    if(without.encoded < 0) return;
    if(with.encoded != without.encoded || with_len != out_len
       || memcmp(with_out, out, out_len) != 0) {
        fprintf(stderr, "%s, case %d: %ld octets with a buffer, %ld without\n",
                type, what, (long)with.encoded, (long)without.encoded);
        assert(!"the empty value has two encodings");
    }
}

static void
check_type(const asn_TYPE_descriptor_t *td, int octets) {
    uint8_t buf[4] = {0, 0, 0, 0};
    uint8_t with_out[sizeof(out)];
    size_t with_len;
    OCTET_STRING_t with, without;
    BIT_STRING_t bit_with, bit_without;
    const void *w, *n;
    size_t i;

    memset(&with, 0, sizeof(with));
    memset(&without, 0, sizeof(without));
    memset(&bit_with, 0, sizeof(bit_with));
    memset(&bit_without, 0, sizeof(bit_without));
    with.buf = buf;
    bit_with.buf = buf;
    if(td->op == &asn_OP_BIT_STRING) {
        w = &bit_with;
        n = &bit_without;
    } else {
        w = &with;
        n = &without;
    }
    fprintf(stderr, "%s\n", td->name);

    for(i = 0; i < NSYNTAXES; i++) {
        asn_enc_rval_t a, b;
        out_len = 0;
        a = asn_encode(0, syntaxes[i], td, w, sink, 0);
        with_len = out_len;
        memcpy(with_out, out, out_len);
        out_len = 0;
        b = asn_encode(0, syntaxes[i], td, n, sink, 0);
        /* a string type refuses neither form; BIT STRING does in XER */
        if(octets && a.encoded >= 0
           && !(td->op == &asn_OP_BIT_STRING
                && (syntaxes[i] == ATS_BASIC_XER
                    || syntaxes[i] == ATS_CANONICAL_XER)))
            assert(b.encoded >= 0);
        compare_outputs(td->name, (int)syntaxes[i], a, with_out, with_len, b);
    }
#ifndef ASN_DISABLE_PER_SUPPORT
    for(i = 0; i < 2 * sizeof(per_cts) / sizeof(per_cts[0]); i++) {
        const asn_per_constraints_t *ct = &per_cts[i / 2];
        asn_enc_rval_t a, b;
        out_len = 0;
        a = (i & 1) ? aper_encode(td, ct, w, sink, 0)
                    : uper_encode(td, ct, w, sink, 0);
        with_len = out_len;
        memcpy(with_out, out, out_len);
        out_len = 0;
        b = (i & 1) ? aper_encode(td, ct, n, sink, 0)
                    : uper_encode(td, ct, n, sink, 0);
        if(octets && a.encoded >= 0) assert(b.encoded >= 0);
        compare_outputs(td->name, 100 + (int)i, a, with_out, with_len, b);
    }
#endif

    (void)td->op->compare_struct(td, n, n);
    (void)td->op->compare_struct(td, n, w);
    (void)td->op->compare_struct(td, w, n);
    out_len = 0;
    (void)td->op->print_struct(td, n, 0, sink, 0);
    (void)asn_check_constraints(td, n, 0, 0);
}

int
main(void) {
    /* every encoder that takes the buffered empty value takes these */
    const asn_TYPE_descriptor_t *strings[] = {
        &asn_DEF_OCTET_STRING,    &asn_DEF_BIT_STRING,
        &asn_DEF_ANY,             &asn_DEF_UTF8String,
        &asn_DEF_GeneralString,   &asn_DEF_GraphicString,
        &asn_DEF_IA5String,       &asn_DEF_ISO646String,
        &asn_DEF_NumericString,   &asn_DEF_ObjectDescriptor,
        &asn_DEF_PrintableString, &asn_DEF_T61String,
        &asn_DEF_TeletexString,   &asn_DEF_VideotexString,
        &asn_DEF_VisibleString};
    /* these have encoders that refuse a value without a buffer */
    const asn_TYPE_descriptor_t *others[] = {
        &asn_DEF_BMPString,         &asn_DEF_UniversalString,
        &asn_DEF_INTEGER,           &asn_DEF_REAL,
        &asn_DEF_OBJECT_IDENTIFIER, &asn_DEF_RELATIVE_OID,
        &asn_DEF_GeneralizedTime,   &asn_DEF_UTCTime};
    OCTET_STRING_t *copy;
    size_t i;

    for(i = 0; i < sizeof(strings) / sizeof(strings[0]); i++)
        check_type(strings[i], 1);
    for(i = 0; i < sizeof(others) / sizeof(others[0]); i++)
        check_type(others[i], 0);

    /* a copy of no octets */
    copy = OCTET_STRING_new_fromBuf(&asn_DEF_OCTET_STRING, 0, 0);
    assert(copy && copy->size == 0);
    assert(OCTET_STRING_fromBuf(copy, 0, 0) == 0);
    ASN_STRUCT_FREE(asn_DEF_OCTET_STRING, copy);

    /* the text decoders take an empty input without a buffer */
    for(i = 0; i < NSYNTAXES; i++) {
        void *st = 0;
        if(syntaxes[i] != ATS_BASIC_XER && syntaxes[i] != ATS_CANONICAL_XER
#ifdef ASN_ENABLE_JER_SUPPORT
           && syntaxes[i] != ATS_JER && syntaxes[i] != ATS_JER_MINIFIED
#endif
        )
            continue;
        assert(asn_decode(0, syntaxes[i], &asn_DEF_OCTET_STRING, &st, 0, 0)
                   .code
               == RC_WMORE);
        ASN_STRUCT_FREE(asn_DEF_OCTET_STRING, st);
        /* a constructed type, decoded from JER by another path */
        st = 0;
        assert(asn_decode(0, syntaxes[i], &asn_DEF_EXTERNAL, &st, 0, 0).code
               == RC_WMORE);
        ASN_STRUCT_FREE(asn_DEF_EXTERNAL, st);
    }
    return 0;
}
