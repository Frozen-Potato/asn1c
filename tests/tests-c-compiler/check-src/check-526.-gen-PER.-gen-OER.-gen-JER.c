#undef NDEBUG
#include <assert.h>

#include <Alias.h>
#include <Bits.h>
#include <FixedBits.h>
#include <Inst.h>
#include <Message.h>
#include <Octets.h>
#include <Opaque.h>
#include <OpaqueBits.h>
#include <Plain.h>
#include <PlainBits.h>
#include <Sized.h>
#include <Tagged.h>
#include <jer_decoder.h>

static asn_dec_rval_t
decode(const asn_TYPE_descriptor_t *td, void **value, const char *json,
       size_t size) {
    return asn_decode(NULL, ATS_JER, td, value, json, size);
}

static void
check_octets(const OCTET_STRING_t *value, const char *text) {
    assert(value && value->size == strlen(text));
    assert(memcmp(value->buf, text, value->size) == 0);
}

static void
check_bits(const BIT_STRING_t *value, const char *text) {
    assert(value && value->size == strlen(text));
    assert(memcmp(value->buf, text, value->size) == 0);
    assert(value->bits_unused == 0);
}

static void *
read_value(const asn_TYPE_descriptor_t *td, const char *json) {
    void *value = NULL;
    assert(decode(td, &value, json, strlen(json)).code == RC_OK);
    return value;
}

static void
check_stream(const asn_TYPE_descriptor_t *td, const char *json) {
    size_t size = strlen(json);
    char input[128];
    void *value = NULL;

    assert(size <= sizeof(input));
    for(size_t i = 0; i < size; i++) {
        asn_dec_rval_t r = decode(td, &value, json, i);
        assert(r.code == RC_WMORE && r.consumed == 0 && !value);
        r = decode(td, &value, json, size);
        assert(r.code == RC_OK && r.consumed == size && value);
        ASN_STRUCT_FREE(*td, value);
        value = NULL;
    }
    for(size_t i = 0; i < size; i++) {
        asn_dec_rval_t r;
        input[i] = json[i];
        r = decode(td, &value, input, i + 1);
        if(i + 1 < size) {
            assert(r.code == RC_WMORE && r.consumed == 0 && !value);
        } else {
            assert(r.code == RC_OK && r.consumed == size && value);
        }
    }
    ASN_STRUCT_FREE(*td, value);
}

static void
check_bad(const asn_TYPE_descriptor_t *td, const char *normal, const char *bad,
          enum asn_dec_rval_code_e code) {
    void *value = read_value(td, normal);
    void *previous = read_value(td, normal);
    void *empty = NULL;
    asn_dec_rval_t r = decode(td, &value, bad, strlen(bad));

    assert(r.code == code && r.consumed == 0);
    assert(td->op->compare_struct(td, previous, value) == 0);
    r = decode(td, &empty, bad, strlen(bad));
    assert(r.code == code && r.consumed == 0 && !empty);
    ASN_STRUCT_FREE(*td, previous);
    ASN_STRUCT_FREE(*td, value);
}

static void
check_ordinary(const asn_TYPE_descriptor_t *td, const void *value) {
    static const enum asn_transfer_syntax syntaxes[] = {
        ATS_BER, ATS_DER, ATS_BASIC_OER, ATS_CANONICAL_OER,
        ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_XER, ATS_JER
    };
    uint8_t buf[256];
    for(size_t i = 0; i < sizeof(syntaxes) / sizeof(syntaxes[0]); i++) {
        void *decoded = NULL;
        asn_enc_rval_t enc = asn_encode_to_buffer(NULL, syntaxes[i], td, value,
                                                 buf, sizeof(buf));
        assert(enc.encoded > 0);
        assert(asn_decode(NULL, syntaxes[i], td, &decoded, buf,
                          (size_t)enc.encoded).code == RC_OK);
        assert(td->op->compare_struct(td, value, decoded) == 0);
        ASN_STRUCT_FREE(*td, decoded);
    }
}

int
main(void) {
    static const struct { const char *json; const char *text; } cases[] = {
        { "{\"containing\":5}", "5" },
        { " { \"cont\\u0061ining\" : -12.5e+09 }", "-12.5e+09" },
        { "{\"containing\": \"a\\\"{}[]\"}", "\"a\\\"{}[]\"" },
        { "{\"containing\": [true, false, null, {\"a\":[0, {}]}] }",
          "[true, false, null, {\"a\":[0, {}]}]" },
        { "{\"containing\":true}", "true" },
        { "{\"containing\":false}", "false" },
        { "{\"containing\":null}", "null" }
    };
    static const char *const bad[] = {
        "{}", "{\"different\":5}", "{\"containing\":5,\"containing\":5}",
        "{\"containing\":5,\"extra\":5}", "{\"containing\":5,}",
        "{\"containing\": [1,]}", "{\"containing\": [1 2]}",
        "{\"containing\": [1}}", "{\"containing\": [1}", "{\"containing\": {\"x\" 1}}",
        "{\"containing\": tru}", "{\"containing\": 05}",
        "{\"containing\": 1e+}", "{\"containing\": \"\\q\"}",
        "{\"containing\": \"\xC0\x80\"}"
    };
    const char *json = cases[0].json;
    const char *normal_bits = "{\"value\":\"35\",\"length\":8}";
    void *octets = read_value(&asn_DEF_Octets, json);
    void *bits = read_value(&asn_DEF_Bits, json);
    void *alias = read_value(&asn_DEF_Alias, json);
    void *tagged = read_value(&asn_DEF_Tagged, json);
    void *inst = read_value(&asn_DEF_Inst, json);
    void *sized = read_value(&asn_DEF_Sized, json);
    void *message = read_value(&asn_DEF_Message,
        "{\"octets\":{\"containing\":5},\"bits\":{\"containing\":5},"
        "\"own\":{\"containing\":5},\"list\":[{\"containing\":5}],"
        "\"inst\":{\"containing\":5}}");
    const Message_t *m = (const Message_t *)message;
    char hex[16];
    asn_enc_rval_t er;

    check_octets(octets, "5");
    check_bits(bits, "5");
    check_octets(alias, "5");
    check_bits(tagged, "5");
    check_octets(inst, "5");
    check_octets(sized, "5");
    check_octets(&m->octets, "5");
    check_bits(m->bits, "5");
    check_octets(&m->own, "5");
    assert(m->list.list.count == 1);
    check_octets(m->list.list.array[0], "5");
    check_octets(&m->inst, "5");

    er = asn_encode_to_buffer(NULL, ATS_JER, &asn_DEF_Octets, octets, hex,
                              sizeof(hex));
    assert(er.encoded == 4 && !memcmp(hex, "\"35\"", 4));
    check_ordinary(&asn_DEF_Octets, octets);
    check_ordinary(&asn_DEF_Bits, bits);

    for(size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        void *o = read_value(&asn_DEF_Octets, cases[i].json);
        void *b = read_value(&asn_DEF_Bits, cases[i].json);
        check_octets(o, cases[i].text);
        check_bits(b, cases[i].text);
        check_stream(&asn_DEF_Octets, cases[i].json);
        check_stream(&asn_DEF_Bits, cases[i].json);
        ASN_STRUCT_FREE(asn_DEF_Octets, o);
        ASN_STRUCT_FREE(asn_DEF_Bits, b);
    }

    for(size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        check_bad(&asn_DEF_Octets, "\"35\"", bad[i], RC_FAIL);
        check_bad(&asn_DEF_Bits, normal_bits, bad[i], RC_FAIL);
    }
    check_bad(&asn_DEF_Octets, "\"35\"", "{\"containing\":[1", RC_WMORE);
    check_bad(&asn_DEF_Bits, normal_bits, "{\"containing\":[1", RC_WMORE);
    check_bad(&asn_DEF_Plain, "\"35\"", json, RC_FAIL);
    check_bad(&asn_DEF_Opaque, "\"35\"", json, RC_FAIL);
    check_bad(&asn_DEF_PlainBits, normal_bits, json, RC_FAIL);
    check_bad(&asn_DEF_OpaqueBits, normal_bits, json, RC_FAIL);
    check_bad(&asn_DEF_FixedBits, "\"35\"", json, RC_FAIL);

    {
        char large[8192];
        char deep[JER_MAX_NESTING * 2 + 32];
        size_t prefix = strlen("{\"containing\":");
        void *value;
        memcpy(large, "{\"containing\":", prefix);
        large[prefix] = '"';
        memset(large + prefix + 1, 'x', sizeof(large) - prefix - 4);
        memcpy(large + sizeof(large) - 3, "\"}", 3);
        value = read_value(&asn_DEF_Octets, large);
        assert(((OCTET_STRING_t *)value)->size == sizeof(large) - prefix - 2);
        ASN_STRUCT_FREE(asn_DEF_Octets, value);

        memcpy(deep, large, prefix);
        memset(deep + prefix, '[', JER_MAX_NESTING);
        memset(deep + prefix + JER_MAX_NESTING, ']', JER_MAX_NESTING);
        memcpy(deep + prefix + JER_MAX_NESTING * 2, "}", 2);
        check_bad(&asn_DEF_Octets, "\"35\"", deep, RC_FAIL);
        check_bad(&asn_DEF_Bits, normal_bits, deep, RC_FAIL);
    }

    ASN_STRUCT_FREE(asn_DEF_Message, message);
    ASN_STRUCT_FREE(asn_DEF_Sized, sized);
    ASN_STRUCT_FREE(asn_DEF_Inst, inst);
    ASN_STRUCT_FREE(asn_DEF_Tagged, tagged);
    ASN_STRUCT_FREE(asn_DEF_Alias, alias);
    ASN_STRUCT_FREE(asn_DEF_Bits, bits);
    ASN_STRUCT_FREE(asn_DEF_Octets, octets);
    return 0;
}
