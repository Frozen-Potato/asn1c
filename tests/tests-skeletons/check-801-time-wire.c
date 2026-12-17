/* Long DURATION components cross the PER short length determinant boundary. */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <DURATION.h>

static const char *const expected[] = {
    "02c06a8e319a0aea60e91c6cc655c54bc5058f89c6583981d134cba422d38ea3"
    "584cde40b9a1d7d634df2d874a24bbae09b3399549d5d6f2594847707cafb1af"
    "42d48c9261fe034af3fe38a9994e2bd75fd1f6d64b70a7aede28fd97590d1791"
    "0f12e7f5381f6990d50ed0df947c399da23adabce444bb60ca732ba3a3620289"
    "e18f0d6cdc1d454baecb4bb7c7caa36e3bf93933fe367c007fffffffffffffff"
    "ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff"
    "ffffffffffffffffffffffffffffffffffffffffffffffff80",
    "028080d51c633415d4c1d238d98cab8a978a0b1f138cb07303a269974845a71d"
    "46b099bc817343afac69be5b0e9449775c1366732a93abade4b2908ee0f95f63"
    "5e85a91924c3fc0695e7fc7153329c57aebfa3edac96e14f5dbc51fb2eb21a2f"
    "221e25cfea703ed321aa1da1bf28f8733b4475b579c88976c194e6574746c405"
    "13c31e1ad9b83a8a975d96976f8f9546dc77f27267fc6cf800ffffffffffffff"
    "ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff"
    "ffffffffffffffffffffffffffffffffffffffffffffffffff",
    "0281d51c633415d4c1d238d98cab8a978a0b1f138cb07303a269974845a71d46"
    "b099bc817343afac69be5b0e9449775c1366732a93abade4b2908ee0f95f635e"
    "85a91924c3fc0695e7fc7153329c57aebfa3edac96e14f5dbc51fb2eb21a2f22"
    "1e25cfea703ed321aa1da1bf28f8733b4475b579c88976c194e6574746c40513"
    "c31e1ad9b83a8a975d96976f8f9546dc77f27267fc6cf800ffffffffffffffff"
    "ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff"
    "ffffffffffffffffffffffffffffffffffffffffffffffff",
};

static int
count_bytes(const void *buf, size_t len, void *key) {
    size_t *count = (size_t *)key;
    (void)buf;
    *count += len;
    return 1;  /* The encoder must accept any nonnegative result. */
}

int
main(void) {
    static const enum asn_transfer_syntax basic[] = {
        ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER
    };
    static const enum asn_transfer_syntax canonical[] = {
        ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER, ATS_CANONICAL_OER
    };
    DURATION_t duration = {0};
    char text[516];
    char hex[513];
    uint8_t buf[256], canonical_buf[256];
    size_t i, j, n, kind, delivered = 0;
    asn_enc_rval_t streamed;

    text[0] = 'P';
    text[1] = 'T';
    memset(text + 2, '9', 512);
    text[514] = 'S';
    text[515] = '\0';
    duration.buf = (uint8_t *)text;
    duration.size = strlen(text);

    /* Also check the shared entry point is present in the skeleton library. */
    assert(asn_time_encode_oer(ASN_TIME_DURATION, &asn_DEF_DURATION,
                               0, 0, 0).encoded < 0);
    for(i = 0; i < sizeof(basic) / sizeof(basic[0]); i++) {
        void *out = 0;
        asn_enc_rval_t plain = asn_encode_to_buffer(
            0, basic[i], &asn_DEF_DURATION, &duration, buf, sizeof(buf));
        asn_enc_rval_t canon = asn_encode_to_buffer(
            0, canonical[i], &asn_DEF_DURATION, &duration, canonical_buf,
            sizeof(canonical_buf));
        assert(plain.encoded > 0 && plain.encoded == canon.encoded);
        assert(!memcmp(buf, canonical_buf, plain.encoded));
        for(j = 0; j < (size_t)plain.encoded; j++)
            snprintf(hex + 2 * j, 3, "%02x", buf[j]);
        assert(strcmp(hex, expected[i]) == 0);
        assert(asn_decode(0, basic[i], &asn_DEF_DURATION, &out, buf,
                          plain.encoded).code == RC_OK);
        assert(asn_DEF_DURATION.op->compare_struct(&asn_DEF_DURATION, &duration,
                                                   out) == 0);
        ASN_STRUCT_FREE(asn_DEF_DURATION, out);
        printf("512-digit seconds %zu %s\n", i, hex);
    }
    /* Every digit count from 1 to 100 crosses each limb boundary. */
    for(n = 1; n <= 100; n++) {
        for(kind = 0; kind < 2; kind++) {
            char digits[102];
            DURATION_t d = {0};
            memset(digits, kind ? '0' : '9', n);
            digits[0] = kind ? '1' : '9';
            digits[n] = '\0';
            snprintf(text, sizeof(text), "PT%sS", digits);
            d.buf = (uint8_t *)text;
            d.size = strlen(text);
            for(i = 0; i < sizeof(basic) / sizeof(basic[0]); i++) {
                void *out = 0;
                DURATION_t *dec;
                asn_enc_rval_t er = asn_encode_to_buffer(
                    0, basic[i], &asn_DEF_DURATION, &d, buf, sizeof(buf));
                assert(er.encoded > 0);
                assert(asn_decode(0, basic[i], &asn_DEF_DURATION, &out, buf,
                                  er.encoded).code == RC_OK);
                dec = (DURATION_t *)out;
                assert(dec->size == d.size
                       && memcmp(dec->buf, d.buf, d.size) == 0);
                ASN_STRUCT_FREE(asn_DEF_DURATION, out);
            }
        }
    }
    text[0] = 'P';
    text[1] = 'T';
    memset(text + 2, '9', 512);
    text[514] = 'S';
    text[515] = '\0';
    duration.buf = (uint8_t *)text;
    duration.size = strlen(text);
    streamed = asn_time_encode_oer(ASN_TIME_DURATION, &asn_DEF_DURATION,
                                   &duration, count_bytes, &delivered);
    assert(streamed.encoded > 0 && (size_t)streamed.encoded == delivered);
    assert(delivered == strlen(expected[2]) / 2);
    puts("PASS: arbitrary-length DURATION and canonical packed encodings");
    return 0;
}
