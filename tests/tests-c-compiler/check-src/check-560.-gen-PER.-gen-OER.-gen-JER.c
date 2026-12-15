#undef NDEBUG
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <T.h>
#include <asn_application.h>

static void
set_zone(const char *zone) {
    int ret;
#ifdef _WIN32
    ret = _putenv_s("TZ", zone);
    _tzset();
#else
    ret = setenv("TZ", zone, 1);
    tzset();
#endif
    assert(ret == 0);
    (void)ret;
}

static const struct {
    const char *input;
    const char *expected;
} byte_table[] = {
    { "20240315123456.1234567891234Z", "20240315123456.1234567891234Z" },
    { "20240315123456.0000000001Z",    "20240315123456.0000000001Z" },
    { "20240315123456.1000000000000Z", "20240315123456.1Z" },
    { "20240315123456,50+0100",        "20240315113456.5Z" },
    { "2024031512.333333333333Z",      "20240315121959.9999999988Z" },
    { "202403151234.1234567890123Z",   "20240315123407.407407340738Z" },
    { "2024031523.9999999999999-0100", "20240316005959.99999999964Z" },
    { "2024031512.5Z",                 "20240315123000Z" },
    { "20161231235960Z",               "20161231235960Z" },
    { "20161231235960.5Z",             "20161231235960.5Z" },
};

static void
check_encode_decode(const char *input, const char *expected,
                    enum asn_transfer_syntax syn) {
    T_t v;
    T_t *dec = NULL;
    asn_encode_to_new_buffer_result_t er, er2;
    asn_dec_rval_t dr;
    size_t exp_len = strlen(expected);

    memset(&v, 0, sizeof(v));
    assert(OCTET_STRING_fromBuf(&v, input, -1) == 0);

    er = asn_encode_to_new_buffer(NULL, syn, &asn_DEF_T, &v);
    assert(er.result.encoded > 0 && er.buffer != NULL);

    dr = asn_decode(NULL, syn, &asn_DEF_T, (void **)&dec,
                    er.buffer, (size_t)er.result.encoded);
    assert(dr.code == RC_OK && dec != NULL);
    assert(dec->size == exp_len);
    assert(memcmp(dec->buf, expected, exp_len) == 0);

    /* Re-encode must produce the exact same bytes */
    er2 = asn_encode_to_new_buffer(NULL, syn, &asn_DEF_T, dec);
    assert(er2.result.encoded == er.result.encoded && er2.buffer != NULL);
    assert(memcmp(er2.buffer, er.buffer, (size_t)er.result.encoded) == 0);

    FREEMEM(er2.buffer);
    ASN_STRUCT_FREE(asn_DEF_T, dec);
    FREEMEM(er.buffer);
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_T, &v);
}

static void
check_tz_cases(const char *tz, const char *local_expected) {
    static const enum asn_transfer_syntax syns[] = {
        ATS_DER, ATS_CANONICAL_XER,
        ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_CANONICAL_OER
    };
    size_t i;

    set_zone(tz);

    for(i = 0; i < sizeof(syns) / sizeof(syns[0]); i++) {
        check_encode_decode("20240315123456.1234567891234",
                            local_expected, syns[i]);
        check_encode_decode("20161231235960+0000",
                            "20170101000000Z", syns[i]);
    }
}

static void
check_long_digits(void) {
    size_t n = 100000;
    char *in = malloc(15 + n + 2);
    char *exp = malloc(15 + n + 2);
    T_t v;
    T_t *dec = NULL;
    asn_encode_to_new_buffer_result_t er;
    asn_dec_rval_t dr;
    size_t i;

    assert(in && exp);
    memcpy(in, "20240315123456.", 15);
    for(i = 0; i < n; i++) in[15 + i] = (char)('1' + (i % 9));
    in[15 + n] = 'Z';
    in[15 + n + 1] = '\0';

    memset(&v, 0, sizeof(v));
    assert(OCTET_STRING_fromBuf(&v, in, (int)(15 + n + 1)) == 0);
    er = asn_encode_to_new_buffer(NULL, ATS_DER, &asn_DEF_T, &v);
    assert(er.result.encoded > 0 && er.buffer != NULL);
    dr = asn_decode(NULL, ATS_DER, &asn_DEF_T, (void **)&dec,
                    er.buffer, (size_t)er.result.encoded);
    assert(dr.code == RC_OK && dec != NULL);
    assert(dec->size == 15 + n + 1);
    assert(memcmp(dec->buf, in, 15 + n + 1) == 0);
    ASN_STRUCT_FREE(asn_DEF_T, dec);
    FREEMEM(er.buffer);
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_T, &v);

    /* 100000-digit hour fraction: 0.5000...0 * 3600 = 1800s */
    memcpy(in, "2024031512.5", 12);
    memset(in + 12, '0', n - 1);
    in[12 + n - 1] = 'Z';
    in[12 + n] = '\0';
    memcpy(exp, "20240315123000Z", 16);

    memset(&v, 0, sizeof(v));
    assert(OCTET_STRING_fromBuf(&v, in, (int)(12 + n)) == 0);
    er = asn_encode_to_new_buffer(NULL, ATS_DER, &asn_DEF_T, &v);
    assert(er.result.encoded > 0 && er.buffer != NULL);
    dec = NULL;
    dr = asn_decode(NULL, ATS_DER, &asn_DEF_T, (void **)&dec,
                    er.buffer, (size_t)er.result.encoded);
    assert(dr.code == RC_OK && dec != NULL);
    assert(dec->size == 15 && memcmp(dec->buf, exp, 15) == 0);
    ASN_STRUCT_FREE(asn_DEF_T, dec);
    FREEMEM(er.buffer);
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_T, &v);

    free(in);
    free(exp);
}

int
main(void) {
    static const enum asn_transfer_syntax syns[] = {
        ATS_DER,
        ATS_CANONICAL_XER,
        ATS_UNALIGNED_BASIC_PER,
        ATS_ALIGNED_BASIC_PER,
        ATS_CANONICAL_OER
    };
    size_t i, j;

    for(i = 0; i < sizeof(byte_table) / sizeof(byte_table[0]); i++) {
        for(j = 0; j < sizeof(syns) / sizeof(syns[0]); j++) {
            check_encode_decode(byte_table[i].input,
                                byte_table[i].expected, syns[j]);
        }
    }

    check_tz_cases("UTC", "20240315123456.1234567891234Z");
    check_tz_cases("ICT-7", /* Asia/Bangkok, POSIX form: UCRT knows no Olson names */ "20240315053456.1234567891234Z");
    check_tz_cases("EST5EDT", /* America/New_York; DST on 2024-03-15 */ "20240315163456.1234567891234Z");

    check_long_digits();
    return 0;
}
