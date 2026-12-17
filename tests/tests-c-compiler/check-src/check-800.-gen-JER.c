#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <Calendar.h>
#include <ClockFace.h>
#include <Timestamp.h>
#include <Interval.h>
#include <FixedDate.h>
#include <ExtensibleDate.h>
#include <RangeDate.h>
#include <ContainedDate.h>
#include <FixedInterval.h>
#include <RangedInterval.h>
#include <Payload.h>
#include <TimesSet.h>
#include <TimeChoice.h>
#include <CalendarList.h>
#include <BoxedCalendar.h>
#include <TimeEvent.h>

static const enum asn_transfer_syntax packed[] = {
    ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_CANONICAL_OER
};

static const enum asn_transfer_syntax syntaxes[] = {
    ATS_UNALIGNED_BASIC_PER, ATS_ALIGNED_BASIC_PER, ATS_CANONICAL_OER,
    ATS_DER, ATS_BASIC_XER, ATS_CANONICAL_XER, ATS_JER
};

static size_t
encode(const asn_TYPE_descriptor_t *td, const void *v,
       enum asn_transfer_syntax syntax, uint8_t *buf, size_t size) {
    asn_enc_rval_t er = asn_encode_to_buffer(0, syntax, td, v, buf, size);
    if(er.encoded < 0) {
        fprintf(stderr, "%s encode failed in syntax %d: %s\n",
                td->name, syntax, er.failed_type ? er.failed_type->name : "?");
        abort();
    }
    return (size_t)er.encoded;
}

static size_t
read_hex(const char *hex, uint8_t *buf) {
    size_t n = strlen(hex) / 2, i;
    for(i = 0; i < n; i++) {
        unsigned octet;
        assert(sscanf(hex + i * 2, "%2x", &octet) == 1);
        buf[i] = (uint8_t)octet;
    }
    return n;
}

static int
decode(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
       const uint8_t *wire, size_t n, void **out) {
    return asn_decode(0, syntax, td, out, wire, n).code;
}

static OCTET_STRING_t
notation(const char *s) {
    OCTET_STRING_t v = {0};
    v.buf = (uint8_t *)(uintptr_t)s;
    v.size = strlen(s);
    return v;
}

static const struct vector {
    const asn_TYPE_descriptor_t *td;
    const char *value;
    const char *wire[3];
} vectors[] = {
    {&asn_DEF_Calendar, "1985-04-12", {
        "bb0d60", "80ec3580", "0207c1040c"}},
    {&asn_DEF_Calendar, "2010-01-01", {
        "1400", "1400", "0207da0101"}},
    {&asn_DEF_Calendar, "2300-01-01", {
        "c0823f0000", "c00208fc0000", "0208fc0101"}},
    {&asn_DEF_ClockFace, "15:27:46", {
        "7b7700", "7b7700", "0f1b2e"}},
    {&asn_DEF_Timestamp, "1985-04-12T10:15:30", {
        "bb0d6a3de0", "80ec35a8f780", "0207c1040c0a0f1e"}},
    {&asn_DEF_Interval, "P1Y6M", {
        "c004c0", "c004c0", "c001010106"}},
    {&asn_DEF_Interval, "PT72H", {
        "0880a400", "08800148", "080148"}},
    {&asn_DEF_Interval, "PT1.5S", {
        "03020028", "0302000005", "03010101010105"}},
    {&asn_DEF_Interval, "P2W", {
        "2004", "2004", "200102"}},
    {&asn_DEF_Interval, "P1Y0M", {
        "c00400", "c00400", "c001010100"}},
    {&asn_DEF_Interval, "P32Y32DT64.1000S", {
        "93809040482028101048101f40", "93800120800120800140800104800203e8", "9301200120014001040203e8"}},
    {&asn_DEF_Interval, "PT0.0000000000000000000000000000000000000001S", {
        "030101280020", "03010128000001", "03010001280101"}},
    {&asn_DEF_Interval, "PT0.1234567890123456789012345678901234567890S", {
        "030101288881d064903ae06df9dc565e2fcb671f856900", "03010128801103a0c92075c0dbf3b8acbc5f96ce3f0ad2", "03010001281103a0c92075c0dbf3b8acbc5f96ce3f0ad2"}},
    {&asn_DEF_Interval, "PT1H1.5S", {
        "0b040800a0", "0b0408000005", "0b0101010101010105"}},
    {&asn_DEF_Interval, "PT1234567890123456789012345678901234567890S", {
        "028881d064903ae06df9dc565e2fcb671f856900", "02801103a0c92075c0dbf3b8acbc5f96ce3f0ad2", "021103a0c92075c0dbf3b8acbc5f96ce3f0ad2"}},
    {&asn_DEF_Interval, "P1Y", {
        "8004", "8004", "800101"}},
    {&asn_DEF_Interval, "P3M", {
        "4018", "4018", "400103"}},
    {&asn_DEF_Interval, "P4D", {
        "1010", "1010", "100104"}},
    {&asn_DEF_Interval, "PT5H", {
        "0814", "0814", "080105"}},
    {&asn_DEF_Interval, "PT6M", {
        "040c", "040c", "040106"}},
    {&asn_DEF_Interval, "PT7S", {
        "020e", "020e", "020107"}},
    {&asn_DEF_Interval, "P0D", {
        "1000", "1000", "100100"}},
    {&asn_DEF_Interval, "PT0S", {
        "0200", "0200", "020100"}},
    {&asn_DEF_Interval, "P1Y2M3D", {
        "d0044180", "d0044180", "d0010101020103"}},
    {&asn_DEF_Interval, "PT0.5S", {
        "03000028", "0300000005", "03010001010105"}},
    {&asn_DEF_Interval, "PT36H", {
        "08809200", "08800124", "080124"}},
    {&asn_DEF_Interval, "P1DT0H", {
        "180400", "180400", "1801010100"}},
    {&asn_DEF_Interval, "PT1,25M", {
        "050240c8", "0502400019", "05010101020119"}},
    {&asn_DEF_Interval, "P1Y2M3DT4H5M6.7S", {
        "df044188143000e0", "df0441881430000007", "df01010102010301040105010601010107"}},
    {&asn_DEF_Interval, "P100000000000D", {
        "10828ba43b740000", "108005174876e800", "1005174876e800"}},
    {&asn_DEF_Interval, "P0Y1DT0H", {
        "180400", "180400", "1801010100"}},
    {&asn_DEF_Interval, "PT0H1,50S", {
        "03024190", "0302400032", "03010101020132"}},
    {&asn_DEF_Interval, "PT1.50S", {
        "03024190", "0302400032", "03010101020132"}},
    {&asn_DEF_Interval, "P0.50W", {
        "21004190", "2100400032", "21010001020132"}},
    {&asn_DEF_Interval, "P31Y15M31DT31H63M63.999S", {
        "df7defbefdfa7ce0", "df7defbefdfa0003e7", "df011f010f011f011f013f013f01030203e7"}},
    {&asn_DEF_Interval, "P32Y16M32DT32H64M64.1000S", {
        "df8090404420241012080a04050202090203e8", "df800120800110800120800120800140800140800104800203e8", "df01200110012001200140014001040203e8"}},
    {&asn_DEF_Interval, "P63W", {
        "207e", "207e", "20013f"}},
    {&asn_DEF_Interval, "P64W", {
        "2080a000", "20800140", "200140"}},
    {&asn_DEF_Calendar, "1582-01-01", {
        "c0818b8000", "c002062e0000", "02062e0101"}},
    {&asn_DEF_Calendar, "1748-01-01", {
        "c081b50000", "c00206d40000", "0206d40101"}},
    {&asn_DEF_Calendar, "1749-01-01", {
        "800000", "80000000", "0206d50101"}},
    {&asn_DEF_Calendar, "2004-01-01", {
        "bfc000", "80ff0000", "0207d40101"}},
    {&asn_DEF_Calendar, "2005-01-01", {
        "0000", "0000", "0207d50101"}},
    {&asn_DEF_Calendar, "2020-01-01", {
        "3c00", "3c00", "0207e40101"}},
    {&asn_DEF_Calendar, "2021-01-01", {
        "400000", "40000000", "0207e50101"}},
    {&asn_DEF_Calendar, "2276-01-01", {
        "7fc000", "40ff0000", "0208e40101"}},
    {&asn_DEF_Calendar, "2277-01-01", {
        "c082394000", "c00208e50000", "0208e50101"}},
    {&asn_DEF_Calendar, "9999-01-01", {
        "c089c3c000", "c002270f0000", "02270f0101"}},
};

static void
check_vector(const struct vector *v, unsigned which) {
    uint8_t expected[128], buf[128];
    enum asn_transfer_syntax syntax = packed[which];
    OCTET_STRING_t in = notation(v->value);
    void *out = 0;
    size_t i, j, n = read_hex(v->wire[which], expected);
    size_t len = encode(v->td, &in, syntax, buf, sizeof(buf));
    char *canonical;

    if(len != n || memcmp(buf, expected, n)) {
        fprintf(stderr, "%s packed codec %u: expected %s, got ",
                v->value, which, v->wire[which]);
        for(i = 0; i < len; i++) fprintf(stderr, "%02x", buf[i]);
        abort();
    }
    printf("%s %u %s\n", v->value, which, v->wire[which]);
    assert(decode(v->td, syntax, expected, n, &out) == RC_OK);
    assert(v->td->op->compare_struct(v->td, &in, out) == 0);
    if(v->td == &asn_DEF_Interval) {
        canonical = asn_time_canonical_value(ASN_TIME_DURATION, &in);
        assert(canonical && !strcmp(canonical, (const char *)((OCTET_STRING_t *)out)->buf));
        asn_time_release(canonical);
    }
    ASN_STRUCT_FREE(*v->td, out);
    for(i = 0; i < n; i++) {
        uint8_t *prefix = malloc(i ? i : 1);
        assert(prefix);
        memcpy(prefix, expected, i);
        out = 0;
        assert(decode(v->td, syntax, prefix, i, &out) != RC_OK);
        ASN_STRUCT_FREE(*v->td, out);
        free(prefix);
    }
    for(i = 0; i < n; i++) {
        static const uint8_t mutations[] = {0, 0x40, 0x80, 0xff};
        uint8_t *corrupt = malloc(n);
        assert(corrupt);
        memcpy(corrupt, expected, n);
        for(j = 0; j < sizeof(mutations); j++) {
            corrupt[i] = mutations[j];
            out = 0;
            if(decode(v->td, syntax, corrupt, n, &out) == RC_OK)
                assert(encode(v->td, out, syntax, buf, sizeof(buf)) > 0);
            ASN_STRUCT_FREE(*v->td, out);
        }
        free(corrupt);
    }
}

static void
invalid_wire(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax syntax,
             const char *hex) {
    uint8_t buf[64];
    void *out = 0;
    size_t n = read_hex(hex, buf);
    assert(decode(td, syntax, buf, n, &out) == RC_FAIL);
    ASN_STRUCT_FREE(*td, out);
}

static void
check_invalid(void) {
    invalid_wire(&asn_DEF_Calendar, ATS_CANONICAL_OER, "0207c1021f");
    invalid_wire(&asn_DEF_Calendar, ATS_CANONICAL_OER, "0207c10001");
    invalid_wire(&asn_DEF_Calendar, ATS_CANONICAL_OER, "0207c10d01");
    invalid_wire(&asn_DEF_Calendar, ATS_CANONICAL_OER, "0207c10100");
    invalid_wire(&asn_DEF_Calendar, ATS_CANONICAL_OER, "0203e80101");
    invalid_wire(&asn_DEF_Calendar, ATS_CANONICAL_OER, "00");
    invalid_wire(&asn_DEF_Calendar, ATS_UNALIGNED_BASIC_PER, "bb07c0");
    invalid_wire(&asn_DEF_Calendar, ATS_ALIGNED_BASIC_PER, "80ec1f00");
    invalid_wire(&asn_DEF_ClockFace, ATS_CANONICAL_OER, "190000");
    invalid_wire(&asn_DEF_ClockFace, ATS_CANONICAL_OER, "180001");
    invalid_wire(&asn_DEF_ClockFace, ATS_UNALIGNED_BASIC_PER, "c80000");
    invalid_wire(&asn_DEF_ClockFace, ATS_ALIGNED_BASIC_PER, "c80000");
    invalid_wire(&asn_DEF_Interval, ATS_UNALIGNED_BASIC_PER, "30004100");
    invalid_wire(&asn_DEF_Interval, ATS_ALIGNED_BASIC_PER, "30004100");
    invalid_wire(&asn_DEF_Interval, ATS_CANONICAL_OER, "3001010101");
    invalid_wire(&asn_DEF_Interval, ATS_CANONICAL_OER, "c001000101");
    invalid_wire(&asn_DEF_Interval, ATS_CANONICAL_OER, "03010101000105");
    invalid_wire(&asn_DEF_Interval, ATS_CANONICAL_OER, "03010101010164");
    invalid_wire(&asn_DEF_Interval, ATS_CANONICAL_OER, "0200");
}

static void
check_constraints(void) {
    const asn_TYPE_descriptor_t *dates[] = {
        &asn_DEF_FixedDate, &asn_DEF_ExtensibleDate,
        &asn_DEF_RangeDate, &asn_DEF_ContainedDate
    };
    const asn_TYPE_descriptor_t *intervals[] = {
        &asn_DEF_FixedInterval, &asn_DEF_RangedInterval
    };
    OCTET_STRING_t values[] = {notation("1985-04-12"), notation("P1Y6M")};
    size_t i, j;
    uint8_t baseline[32], constrained[32];

    for(i = 0; i < sizeof(packed) / sizeof(packed[0]); i++) {
        size_t n = encode(&asn_DEF_Calendar, &values[0], packed[i], baseline, sizeof(baseline));
        for(j = 0; j < sizeof(dates) / sizeof(dates[0]); j++) {
            assert(encode(dates[j], &values[0], packed[i], constrained, sizeof(constrained)) == n);
            assert(!memcmp(baseline, constrained, n));
        }
        n = encode(&asn_DEF_Interval, &values[1], packed[i], baseline, sizeof(baseline));
        for(j = 0; j < sizeof(intervals) / sizeof(intervals[0]); j++) {
            assert(encode(intervals[j], &values[1], packed[i], constrained, sizeof(constrained)) == n);
            assert(!memcmp(baseline, constrained, n));
        }
    }
}

static void
round_trip(const asn_TYPE_descriptor_t *td, const void *v, enum asn_transfer_syntax syntax) {
    uint8_t buf[256];
    void *out = 0;
    size_t n = encode(td, v, syntax, buf, sizeof(buf));
    enum asn_transfer_syntax decoder = syntax == ATS_DER ? ATS_BER : syntax;
    assert(decode(td, decoder, buf, n, &out) == RC_OK);
    assert(td->op->compare_struct(td, v, out) == 0);
    ASN_STRUCT_FREE(*td, out);
}

static void
check_construction(void) {
    Payload_t payload = {0};
    TimesSet_t set = {0};
    TimeChoice_t choice = {0};
    CalendarList_t list = {0};
    BoxedCalendar_t box = {0};
    Calendar_t date = notation("1985-04-12");
    ClockFace_t clock = notation("24:00:00");
    Timestamp_t stamp = notation("1985-04-12T23:59:60");
    Interval_t default_value = notation("PT0H1,50S");
    Interval_t present_value = notation("PT72H");
    size_t i;
    TimeEvent_t event = {0};

    payload.start = date;
    payload.clock = &clock;
    payload.stamp = &stamp;
    set.date = date;
    set.clock = &clock;
    choice.present = TimeChoice_PR_interval;
    choice.choice.interval = present_value;
    box.item = date;
    assert(ASN_SEQUENCE_ADD(&list.list, &date) == 0);
    event.id = date;
    event.body.present = body_PR_INTEGER;
    event.body.choice.INTEGER = 17;

    for(i = 0; i < sizeof(packed) / sizeof(packed[0]); i++) {
        uint8_t omitted[64], same[64];
        size_t n;
        payload.elapsed = 0;
        n = encode(&asn_DEF_Payload, &payload, packed[i], omitted, sizeof(omitted));
        payload.elapsed = &default_value;
        assert(encode(&asn_DEF_Payload, &payload, packed[i], same, sizeof(same)) == n);
        assert(!memcmp(omitted, same, n));
        round_trip(&asn_DEF_Payload, &payload, packed[i]);
        payload.elapsed = &present_value;
        round_trip(&asn_DEF_Payload, &payload, packed[i]);
        round_trip(&asn_DEF_TimesSet, &set, packed[i]);
        round_trip(&asn_DEF_TimeChoice, &choice, packed[i]);
        round_trip(&asn_DEF_CalendarList, &list, packed[i]);
        round_trip(&asn_DEF_BoxedCalendar, &box, packed[i]);
        round_trip(&asn_DEF_TimeEvent, &event, packed[i]);
    }
    free(list.list.array);
}

static void
check_random(void) {
    const asn_TYPE_descriptor_t *types[] = {
        &asn_DEF_Calendar, &asn_DEF_ClockFace, &asn_DEF_Timestamp, &asn_DEF_Interval
    };
    size_t i, j, k;
    for(i = 0; i < sizeof(types) / sizeof(types[0]); i++) {
        const asn_TYPE_descriptor_t *td = types[i];
        OCTET_STRING_t invalid = notation("invalid");
        for(j = 0; j < sizeof(packed) / sizeof(packed[0]); j++) {
            uint8_t buf[32];
            asn_enc_rval_t er = asn_encode_to_buffer(0, packed[j], td, &invalid, buf, sizeof(buf));
            assert(er.encoded < 0 && er.failed_type == td);
        }
        for(j = 0; j < 50; j++) {
            void *v = 0;
            assert(td->op->random_fill(td, &v, 0, 64).code == ARFILL_OK);
            for(k = 0; k < sizeof(syntaxes) / sizeof(syntaxes[0]); k++)
                round_trip(td, v, syntaxes[k]);
            ASN_STRUCT_FREE(*td, v);
        }
    }
}

int
main(void) {
    size_t i;
    unsigned j;
    for(i = 0; i < sizeof(vectors) / sizeof(vectors[0]); i++)
        for(j = 0; j < sizeof(packed) / sizeof(packed[0]); j++)
            check_vector(&vectors[i], j);
    check_invalid();
    check_constraints();
    check_construction();
    check_random();
    puts("PASS: useful time vectors, constraints, constructed values and random round trips");
    return 0;
}
