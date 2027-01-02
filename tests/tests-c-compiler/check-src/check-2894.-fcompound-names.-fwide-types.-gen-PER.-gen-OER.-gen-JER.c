#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <Old.h>
#include <OldHolder.h>
#include <New.h>
#include <NewHolder.h>
#include <Fixed.h>
#include <Taken.h>
#include <Later.h>
#include <NativeEnumerated.h>

/* The rules which have the name or the index of an enumeration alone */
static const enum asn_transfer_syntax names[] = {
    ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
    ATS_CANONICAL_XER, ATS_JER_MINIFIED
};
static const enum asn_transfer_syntax numbers[] = {
    ATS_DER, ATS_CANONICAL_OER
};
#define NELEM(a) (sizeof(a) / sizeof(a[0]))

static size_t
encode(enum asn_transfer_syntax syntax, const asn_TYPE_descriptor_t *td,
       const void *sv, uint8_t *buf, size_t size) {
    asn_enc_rval_t er = asn_encode_to_buffer(0, syntax, td, sv, buf, size);
    assert(er.encoded > 0 && (size_t)er.encoded <= size);
    return (size_t)er.encoded;
}

static void
not_encoded(const asn_TYPE_descriptor_t *td, const void *sv) {
    uint8_t buf[1024];
    size_t i;
    for(i = 0; i < NELEM(names) + NELEM(numbers); i++) {
        enum asn_transfer_syntax syntax =
            i < NELEM(names) ? names[i] : numbers[i - NELEM(names)];
        asn_enc_rval_t er =
            asn_encode_to_buffer(0, syntax, td, sv, buf, sizeof(buf));
        assert(er.encoded < 0);
        assert(er.failed_type);
    }
}

static asn_int_t
value_of(const void *sv) {
    if(asn_DEF_Old.op == &asn_OP_NativeEnumerated) {
        return *(const asn_int_t *)sv;
    } else {
        asn_int_t v;
        assert(asn_INTEGER2int64((const INTEGER_t *)sv, &v) == 0);
        return v;
    }
}

static void
set_value(const asn_TYPE_descriptor_t *td, void **sptr, asn_int_t value) {
    char xer[64];
    asn_dec_rval_t rv;
    /* Through BER, which takes any number */
    uint8_t ber[10] = {0x0a, 0x08};
    int i;
    (void)xer;
    for(i = 0; i < 8; i++) ber[2 + i] = (uint8_t)((uint64_t)value >> (56 - 8 * i));
    if(value >= -128 && value < 128) {
        ber[1] = 1;
        ber[2] = (uint8_t)value;
    }
    rv = asn_decode(0, ATS_BER, td, sptr, ber, 2 + ber[1]);
    assert(rv.code == RC_OK);
}

/* An enumeration of New, number n, decoded as Old */
static void
one(asn_int_t n) {
    uint8_t buf[256];
    void *sv = 0;
    size_t i, len;

    set_value(&asn_DEF_New, &sv, n);
    for(i = 0; i < NELEM(names); i++) {
        void *st = 0;
        asn_dec_rval_t rv;
        len = encode(names[i], &asn_DEF_New, sv, buf, sizeof(buf));
        if(names[i] == ATS_CANONICAL_XER) {
            /* <New><x0/></New> as <Old><x0/></Old> */
            char xml[256];
            char *body;
            buf[len] = 0;
            body = strchr((char *)buf, '>') + 1;
            *strchr(body, '>') = 0;
            snprintf(xml, sizeof(xml), "<Old>%s></Old>", body);
            rv = asn_decode(0, names[i], &asn_DEF_Old, &st, xml, strlen(xml));
        } else {
            rv = asn_decode(0, names[i], &asn_DEF_Old, &st, buf, len);
            assert(rv.code != RC_OK || rv.consumed == len);
        }
        assert(rv.code == RC_OK);
        assert(value_of(st) == ASN_ENUMERATED_UNKNOWN);
        not_encoded(&asn_DEF_Old, st);
        assert(asn_check_constraints(&asn_DEF_Old, st, 0, 0) == 0);
        ASN_STRUCT_FREE(asn_DEF_Old, st);
    }
    /* BER and OER give the number */
    for(i = 0; i < NELEM(numbers); i++) {
        void *st = 0;
        len = encode(numbers[i], &asn_DEF_New, sv, buf, sizeof(buf));
        assert(asn_decode(0, numbers[i], &asn_DEF_Old, &st, buf, len).code
               == RC_OK);
        assert(value_of(st) == n);
        ASN_STRUCT_FREE(asn_DEF_Old, st);
    }
    ASN_STRUCT_FREE(asn_DEF_New, sv);
}

/* The components behind an unknown enumeration are not lost */
static void
holder(void) {
    /* e, d, l and s all hold x65, n is 5 */
    static const char *xml =
        "<NewHolder><e><x65/></e><d><x64/></d><l><a/><x0/><b/></l>"
        "<s><x1/></s><n>5</n></NewHolder>";
    uint8_t buf[512];
    void *sv = 0;
    size_t i, len;

    assert(asn_decode(0, ATS_BASIC_XER, &asn_DEF_NewHolder, &sv, xml,
                      strlen(xml)).code == RC_OK);
    for(i = 0; i < NELEM(names); i++) {
        OldHolder_t *st = 0;
        if(names[i] == ATS_CANONICAL_XER) {
            static const char *old =
                "<OldHolder><e><x65/></e><d><x64/></d><l><a/><x0/><b/></l>"
                "<s><x1/></s><n>5</n></OldHolder>";
            assert(asn_decode(0, names[i], &asn_DEF_OldHolder, (void **)&st,
                              old, strlen(old)).code == RC_OK);
        } else {
            len = encode(names[i], &asn_DEF_NewHolder, sv, buf, sizeof(buf));
            assert(asn_decode(0, names[i], &asn_DEF_OldHolder, (void **)&st,
                              buf, len).code == RC_OK);
        }
        assert(value_of(&st->e) == ASN_ENUMERATED_UNKNOWN);
        assert(st->d && value_of(st->d) == ASN_ENUMERATED_UNKNOWN);
        assert(st->l.list.count == 3);
        assert(value_of(st->l.list.array[1]) == ASN_ENUMERATED_UNKNOWN);
        assert(value_of(st->l.list.array[2]) == 5);
        assert(st->s.list.count == 1);
        assert(value_of(st->s.list.array[0]) == ASN_ENUMERATED_UNKNOWN);
        assert(st->n == 5);
        not_encoded(&asn_DEF_OldHolder, st);
        ASN_STRUCT_FREE(asn_DEF_OldHolder, st);
    }
    ASN_STRUCT_FREE(asn_DEF_NewHolder, sv);
}

static void
rejected(enum asn_transfer_syntax syntax, const asn_TYPE_descriptor_t *td,
         const void *data, size_t size) {
    void *st = 0;
    assert(asn_decode(0, syntax, td, &st, data, size).code != RC_OK);
    ASN_STRUCT_FREE(*td, st);
}

static void
rejected_text(enum asn_transfer_syntax syntax, const asn_TYPE_descriptor_t *td,
              const char *text) {
    rejected(syntax, td, text, strlen(text));
}

int
main(void) {
    static const char *bad_xer[] = {
        "<Old><1x/></Old>", "<Old><x-/></Old>", "<Old><X/></Old>",
        "<Old><x y/></Old>", "<Old><x></x></Old>", "<Old>x</Old>",
        "<Old/>", "<Old></Old>", "<Old><x/><a/></Old>",
        "<Old><a/><x/></Old>", "<Old><x/><x/></Old>", "<Old><x/>y</Old>"
    };
    static const char *bad_jer[] = {
        "\"1x\"", "\"x y\"", "\"\"", "\"X\"", "5", "null", "true", "{}", "[]"
    };
    /* extension bit, then index 0 */
    static const uint8_t addition[] = {0x80};
    size_t i;

    one(8);    /* x0, index 1 */
    one(70);   /* x62, index 63: six bits */
    one(73);   /* x65, index 66: with a length */
    holder();

    for(i = 0; i < NELEM(bad_xer); i++)
        rejected_text(ATS_BASIC_XER, &asn_DEF_Old, bad_xer[i]);
    for(i = 0; i < NELEM(bad_jer); i++)
        rejected_text(ATS_JER_MINIFIED, &asn_DEF_Old, bad_jer[i]);

    rejected_text(ATS_BASIC_XER, &asn_DEF_Fixed, "<Fixed><c/></Fixed>");
    rejected_text(ATS_JER_MINIFIED, &asn_DEF_Fixed, "\"c\"");
    rejected_text(ATS_BASIC_XER, &asn_DEF_Taken, "<Taken><c/></Taken>");
    rejected_text(ATS_JER_MINIFIED, &asn_DEF_Taken, "\"c\"");
    rejected(ATS_UNALIGNED_CANONICAL_PER, &asn_DEF_Taken, addition, 1);
    rejected(ATS_ALIGNED_CANONICAL_PER, &asn_DEF_Taken, addition, 1);

    /* INT64_MIN which is listed is a value like any other */
    {
        void *st = 0;
        uint8_t buf[64];
        set_value(&asn_DEF_Taken, &st, INT64_MIN);
        for(i = 0; i < NELEM(names); i++)
            encode(names[i], &asn_DEF_Taken, st, buf, sizeof(buf));
        for(i = 0; i < NELEM(numbers); i++)
            encode(numbers[i], &asn_DEF_Taken, st, buf, sizeof(buf));
        ASN_STRUCT_FREE(asn_DEF_Taken, st);
    }

    /* asn_random_fill() does not make it */
    for(i = 0; i < 1000; i++) {
        void *st = 0;
        assert(asn_random_fill(&asn_DEF_Old, &st, 100) == 0);
        assert(value_of(st) != ASN_ENUMERATED_UNKNOWN);
        ASN_STRUCT_FREE(asn_DEF_Old, st);
    }

    printf("OK\n");
    return 0;
}
