/*-
 * PER and OER encodings of the useful time types.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <asn_time.h>

#if !defined(ASN_DISABLE_PER_SUPPORT) || !defined(ASN_DISABLE_OER_SUPPORT)
#include <INTEGER.h>

enum time_codec { TIME_UPER, TIME_APER, TIME_OER };

struct time_wire {
    enum time_codec codec;
#ifndef ASN_DISABLE_PER_SUPPORT
    asn_per_data_t *pd;
    asn_per_outp_t *po;
#endif
    const uint8_t *buf;
    size_t size;
    asn_app_consume_bytes_f *cb;
    void *key;
    size_t count;
    enum asn_dec_rval_code_e status;
};

static int
wire_failed(struct time_wire *w, enum asn_dec_rval_code_e status) {
    w->status = status;
    return -1;
}

/* CHOICE index, presence bitmap, or constrained non-negative offset. */
static int
wire_put_bits(struct time_wire *w, unsigned value, int bits, int constrained) {
#ifndef ASN_DISABLE_PER_SUPPORT
    if(w->codec != TIME_OER) {
        if(w->codec == TIME_APER && constrained && bits >= 8) {
            if(aper_put_align(w->po) < 0) return -1;
            if(bits > 8) bits = 16;
        }
        return per_put_few_bits(w->po, value, bits);
    }
#endif
    {
        uint8_t octet = (uint8_t)value;
        (void)bits;
        (void)constrained;
        w->count++;
        return w->cb(&octet, 1, w->key) < 0 ? -1 : 0;
    }
}

static int
wire_get_bits(struct time_wire *w, int bits, int constrained) {
#ifndef ASN_DISABLE_PER_SUPPORT
    if(w->codec != TIME_OER) {
        int value;
        if(w->codec == TIME_APER && constrained && bits >= 8) {
            if(aper_get_align(w->pd) < 0)
                return wire_failed(w, RC_WMORE);
            if(bits > 8) bits = 16;
        }
        value = per_get_few_bits(w->pd, bits);
        return value < 0 ? wire_failed(w, RC_WMORE) : value;
    }
#endif
    (void)bits;
    (void)constrained;
    if(!w->size) return wire_failed(w, RC_WMORE);
    w->size--;
    return w->buf[w->count++];
}

/*
 * Multiply an arbitrary-length base-2^32 magnitude by 10^k and add the next
 * group of k decimal digits (k <= 9, the first group takes len % 9 digits).
 * Limbs are kept least significant first, then written out as a minimally
 * sized non-negative big-endian INTEGER.
 */
static int
decimal_to_integer(const char *s, size_t len, INTEGER_t *out) {
    size_t i, j, k, used = 0, nlimbs, size = 0;
    uint32_t *limbs;
    uint8_t *buf;

    if(len > (SIZE_MAX - 2) / 4 - 2) return -1;
    nlimbs = len / 9 + 1;
    limbs = (uint32_t *)MALLOC(nlimbs * sizeof(uint32_t));
    if(!limbs) return -1;
    buf = (uint8_t *)MALLOC(4 * nlimbs + 2);
    if(!buf) {
        FREEMEM(limbs);
        return -1;
    }
    i = 0;
    k = len % 9;
    if(!k) k = 9;
    while(i < len) {
        uint64_t carry = 0, mult = 1;
        for(j = 0; j < k; j++) {
            carry = carry * 10u + (uint64_t)(s[i + j] - '0');
            mult *= 10u;
        }
        i += k;
        for(j = 0; j < used; j++) {
            uint64_t acc = (uint64_t)limbs[j] * mult + carry;
            limbs[j] = (uint32_t)(acc & 0xffffffffu);
            carry = acc >> 32;
        }
        if(carry) limbs[used++] = (uint32_t)carry;
        k = 9;
    }
    if(!used) {
        buf[size++] = 0;
    } else {
        uint32_t top = limbs[used - 1];
        int shift = 24;
        while(shift > 0 && ((top >> shift) & 0xffu) == 0) shift -= 8;
        if(((top >> shift) & 0x80u) != 0) buf[size++] = 0;
        for(; shift >= 0; shift -= 8)
            buf[size++] = (uint8_t)((top >> shift) & 0xffu);
        for(j = used - 1; j > 0; j--) {
            uint32_t l = limbs[j - 1];
            buf[size++] = (uint8_t)(l >> 24);
            buf[size++] = (uint8_t)((l >> 16) & 0xffu);
            buf[size++] = (uint8_t)((l >> 8) & 0xffu);
            buf[size++] = (uint8_t)(l & 0xffu);
        }
    }
    FREEMEM(limbs);
    out->buf = buf;
    out->size = size;
    return 0;
}

/*
 * Multiply an arbitrary-length base-10^9 magnitude by 2^(8k) and add the
 * next group of k octets (k <= 4, the first group takes size % 4 octets).
 * Limbs are kept least significant first, then printed, the top one
 * without leading zeros and the others as nine digits.
 */
static char *
integer_to_decimal(const INTEGER_t *in, size_t *len) {
    size_t i = 0, j, k, used = 0, nlimbs, n = 0;
    uint32_t *limbs;
    char *digits;

    while(i + 1 < in->size && in->buf[i] == 0) i++;
    if(in->size - i > (SIZE_MAX - 1) / 3 - 64) return 0;
    nlimbs = (in->size - i) / 3 + 2;
    limbs = (uint32_t *)MALLOC(nlimbs * sizeof(uint32_t));
    if(!limbs) return 0;
    digits = (char *)MALLOC(9 * nlimbs + 1);
    if(!digits) {
        FREEMEM(limbs);
        return 0;
    }
    k = (in->size - i) % 4;
    if(!k) k = 4;
    while(i < in->size) {
        uint64_t carry = 0, mult = 1;
        for(j = 0; j < k; j++) {
            carry = carry * 256u + (uint64_t)in->buf[i + j];
            mult *= 256u;
        }
        i += k;
        for(j = 0; j < used; j++) {
            uint64_t acc = (uint64_t)limbs[j] * mult + carry;
            limbs[j] = (uint32_t)(acc % 1000000000u);
            carry = acc / 1000000000u;
        }
        while(carry) {
            limbs[used++] = (uint32_t)(carry % 1000000000u);
            carry /= 1000000000u;
        }
        k = 4;
    }
    if(!used) {
        digits[n++] = '0';
    } else {
        char tmp[10];
        uint32_t top = limbs[used - 1];
        int t = 0;
        while(top) {
            tmp[t++] = (char)('0' + top % 10u);
            top /= 10u;
        }
        while(t > 0) digits[n++] = tmp[--t];
        for(j = used - 1; j > 0; j--) {
            uint32_t l = limbs[j - 1];
            int d;
            for(d = 8; d >= 0; d--) {
                digits[n + (size_t)d] = (char)('0' + l % 10u);
                l /= 10u;
            }
            n += 9;
        }
    }
    FREEMEM(limbs);
    digits[n] = '\0';
    *len = n;
    return digits;
}

#ifndef ASN_DISABLE_OER_SUPPORT
static const asn_oer_constraints_t unsigned_oer = {{0, 1}, -1};
#endif

static int
wire_put_integer(struct time_wire *w, const INTEGER_t *in, int positive) {
#ifndef ASN_DISABLE_OER_SUPPORT
    if(w->codec == TIME_OER) {
        asn_enc_rval_t rv = INTEGER_encode_oer(
            &asn_DEF_INTEGER, positive ? &unsigned_oer : 0, in, w->cb, w->key);
        if(rv.encoded < 0) return -1;
        w->count += rv.encoded;
        return 0;
    }
#endif
#ifndef ASN_DISABLE_PER_SUPPORT
    {
        size_t used = 0;
        (void)positive;
        if(w->codec == TIME_APER && aper_put_align(w->po) < 0) return -1;
        while(used < in->size) {
            int end_marker = 0;
            ssize_t n = uper_put_length(w->po, in->size - used, &end_marker);
            if(n <= 0 || per_put_many_bits(w->po, in->buf + used, 8 * n))
                return -1;
            used += n;
            if(end_marker && uper_put_length(w->po, 0, 0) < 0) return -1;
        }
        return 0;
    }
#endif
    return -1;
}

static int
wire_get_integer(struct time_wire *w, INTEGER_t *out, int positive) {
#ifndef ASN_DISABLE_OER_SUPPORT
    if(w->codec == TIME_OER) {
        void *ptr = out;
        size_t length;
        asn_dec_rval_t rv;
        ssize_t prefix;
        if(!w->size) return wire_failed(w, RC_WMORE);
        prefix = oer_fetch_length(w->buf + w->count, w->size, &length);
        if(prefix < 0) return wire_failed(w, RC_FAIL);
        if(prefix == 0 || length > w->size - (size_t)prefix)
            return wire_failed(w, RC_WMORE);
        /* An INTEGER needs at least one contents octet. */
        if(length == 0 || length > SIZE_MAX - 2) return -1;
        rv = INTEGER_decode_oer(0, &asn_DEF_INTEGER,
                positive ? &unsigned_oer : 0, &ptr, w->buf + w->count, w->size);
        if(rv.code != RC_OK) return wire_failed(w, rv.code);
        w->count += rv.consumed;
        w->size -= rv.consumed;
        return 0;
    }
#endif
#ifndef ASN_DISABLE_PER_SUPPORT
    {
        int repeat;
        if(w->codec == TIME_APER && aper_get_align(w->pd) < 0)
            return wire_failed(w, RC_WMORE);
        do {
            ssize_t n = uper_get_length(w->pd, -1, 0, &repeat);
            uint8_t *buf;
            if(n < 0) return wire_failed(w, RC_WMORE);
            if(n == 0) break;
            if((size_t)n > SIZE_MAX - out->size) return -1;
            buf = (uint8_t *)REALLOC(out->buf, out->size + (size_t)n);
            if(!buf) return -1;
            out->buf = buf;
            if(per_get_many_bits(w->pd, buf + out->size, 0, 8 * n) < 0)
                return wire_failed(w, RC_WMORE);
            out->size += n;
        } while(repeat);
        if(!out->size || (positive && (out->buf[0] & 0x80))) return -1;
        return 0;
    }
#endif
    return -1;
}

static int
integer_to_size(const INTEGER_t *in, size_t *value) {
    size_t i;
    *value = 0;
    if(!in->size || (in->buf[0] & 0x80)) return -1;
    for(i = 0; i < in->size; i++) {
        if(*value > (SIZE_MAX - in->buf[i]) / 256) return -1;
        *value = *value * 256 + in->buf[i];
    }
    return 0;
}

struct duration_field {
    unsigned lower, upper;
    int bits;
};

static const struct duration_field duration_fields[] = {
    {0, 31, 5}, {0, 15, 4}, {0, 63, 6}, {0, 31, 5},
    {0, 31, 5}, {0, 63, 6}, {0, 63, 6},
    {1, 3, 2}, {0, 999, 10}
};

static int
duration_put_field(struct time_wire *w, int field, const INTEGER_t *in) {
    const struct duration_field *f = &duration_fields[field];
    size_t value;
    if(w->codec != TIME_OER) {
        int extended = integer_to_size(in, &value)
                       || value < f->lower || value > f->upper;
        if(wire_put_bits(w, extended, 1, 0)) return -1;
        if(!extended) return wire_put_bits(w, (unsigned)value - f->lower, f->bits, 1);
    }
    return wire_put_integer(w, in, 1);
}

static int
duration_get_field(struct time_wire *w, int field, INTEGER_t *out) {
    const struct duration_field *f = &duration_fields[field];
    if(w->codec != TIME_OER) {
        int extended = wire_get_bits(w, 1, 0);
        if(extended < 0) return -1;
        if(!extended) {
            int value = wire_get_bits(w, f->bits, 1);
            if(value < 0 || (unsigned)value > f->upper - f->lower) return -1;
            return asn_int642INTEGER(out, value + f->lower);
        }
        if(wire_get_integer(w, out, 1)) return -1;
        {
            size_t value;
            if(!integer_to_size(out, &value) && value <= f->upper) return -1;
        }
        return 0;
    }
    return wire_get_integer(w, out, 1);
}

static int
duration_put_decimal(struct time_wire *w, int field, const char *s, size_t len) {
    INTEGER_t in = {0, 0};
    int ret;
    if(decimal_to_integer(s, len, &in)) return -1;
    ret = duration_put_field(w, field, &in);
    FREEMEM(in.buf);
    return ret;
}

static int
duration_put(struct time_wire *w, const asn_time_t *v) {
    unsigned mask = v->fraction_len ? 1 : 0;
    int i, last;
    for(last = ASN_DURATION_PARTS - 1; !v->part[last].digits; last--) {}
    for(i = 0; i <= last; i++) {
        if(v->part[i].digits && (i == last || v->part[i].digits[0] != '0'))
            mask |= 0x80u >> i;
    }
    if(wire_put_bits(w, mask, 8, 0)) return -1;
    for(i = 0; i <= last; i++) {
        if((mask & (0x80u >> i))
           && duration_put_decimal(w, i, v->part[i].digits, v->part[i].len))
            return -1;
    }
    if(v->fraction_len) {
        /* Decimal precision is a string length, which already fits size_t. */
        char count[3 * sizeof(size_t) + 1];
        size_t n = sizeof(count), value = v->fraction_len;
        do {
            count[--n] = (char)('0' + value % 10);
            value /= 10;
        } while(value);
        if(duration_put_decimal(w, ASN_DURATION_PARTS, count + n, sizeof(count) - n)
           || duration_put_decimal(w, ASN_DURATION_PARTS + 1,
                                   v->fraction, v->fraction_len))
            return -1;
    }
    return 0;
}

static char *
duration_get(struct time_wire *w, size_t *length) {
    static const char units[] = "YMWDHMS";
    char *parts[ASN_DURATION_PARTS] = {0};
    size_t sizes[ASN_DURATION_PARTS] = {0};
    INTEGER_t number = {0, 0};
    char *frac = 0, *text = 0;
    size_t places = 0, frac_len = 0, size = 3;
    int mask = wire_get_bits(w, 8, 0);
    int i, last = -1, in_time = 0;

    if(mask <= 1 || ((mask & 0x20) && (mask & 0xde))) return 0;
    for(i = 0; i < ASN_DURATION_PARTS; i++) {
        if(mask & (0x80u >> i)) last = i;
    }
    for(i = 0; i <= last; i++) {
        if(!(mask & (0x80u >> i))) continue;
        if(duration_get_field(w, i, &number)) goto done;
        parts[i] = integer_to_decimal(&number, &sizes[i]);
        FREEMEM(number.buf);
        number.buf = 0;
        number.size = 0;
        if(!parts[i] || (i != last && parts[i][0] == '0')) goto done;
        if(sizes[i] >= SIZE_MAX - size) goto done;
        size += sizes[i] + 1;
    }
    if(mask & 1) {
        if(duration_get_field(w, ASN_DURATION_PARTS, &number)
           || integer_to_size(&number, &places) || !places)
            goto done;
        FREEMEM(number.buf);
        number.buf = 0;
        number.size = 0;
        if(duration_get_field(w, ASN_DURATION_PARTS + 1, &number)) goto done;
        frac = integer_to_decimal(&number, &frac_len);
        if(!frac || frac_len > places || places >= SIZE_MAX - size) goto done;
        size += places + 1;
    }

    if(size > PTRDIFF_MAX) goto done;
    text = (char *)MALLOC(size);
    if(text) {
        size_t n = 0;
        text[n++] = 'P';
        for(i = 0; i <= last; i++) {
            if(!parts[i]) continue;
            if(i >= ASN_DURATION_HOURS && !in_time) {
                text[n++] = 'T';
                in_time = 1;
            }
            memcpy(text + n, parts[i], sizes[i]);
            n += sizes[i];
            if(i == last && frac) {
                text[n++] = '.';
                memset(text + n, '0', places - frac_len);
                n += places - frac_len;
                memcpy(text + n, frac, frac_len);
                n += frac_len;
            }
            text[n++] = units[i];
        }
        text[n] = '\0';
        *length = n;
    }
done:
    for(i = 0; i < ASN_DURATION_PARTS; i++) FREEMEM(parts[i]);
    FREEMEM(number.buf);
    FREEMEM(frac);
    return text;
}

/* YEAR-ENCODING CHOICE, in alternative order. */
static const int year_low[] = {2005, 2021, 1749};
static const int year_high[] = {2020, 2276, 2004};
static const int year_bits[] = {4, 8, 8};

static int
year_put(struct time_wire *w, int year) {
    int i = 3;
    uint8_t bytes[2];
    INTEGER_t number = {bytes, sizeof(bytes)};
    if(w->codec != TIME_OER) {
        for(i = 0; i < 3; i++) {
            if(year >= year_low[i] && year <= year_high[i]) break;
        }
        /* The two-bit CHOICE index is never aligned. */
        if(wire_put_bits(w, i, 2, 0)) return -1;
        if(i < 3) return wire_put_bits(w, year - year_low[i], year_bits[i], 1);
    }
    bytes[0] = (uint8_t)(year >> 8);
    bytes[1] = (uint8_t)year;
    return wire_put_integer(w, &number, 0);
}

static int
year_get(struct time_wire *w) {
    int alternative = 3;
    size_t year;
    INTEGER_t number = {0, 0};
    int ret;
    if(w->codec != TIME_OER) {
        alternative = wire_get_bits(w, 2, 0);
        if(alternative < 0) return -1;
        if(alternative < 3) {
            int offset = wire_get_bits(w, year_bits[alternative], 1);
            return offset < 0 ? -1 : year_low[alternative] + offset;
        }
    }
    ret = wire_get_integer(w, &number, 0);
    if(!ret) ret = integer_to_size(&number, &year);
    FREEMEM(number.buf);
    if(ret || year > 9999) return -1;
    if(w->codec != TIME_OER && year >= 1749 && year <= 2276) return -1;
    return (int)year;
}

static int
time_put(struct time_wire *w, asn_time_kind_e kind, const void *sptr) {
    const OCTET_STRING_t *st = (const OCTET_STRING_t *)sptr;
    asn_time_t parsed;
    int offset = w->codec != TIME_OER;
    if(!st || !st->buf
       || asn_time_parse(kind, (const char *)st->buf, st->size, &parsed))
        return -1;

    if(kind == ASN_TIME_DURATION) return duration_put(w, &parsed);
    if(kind == ASN_TIME_DATE || kind == ASN_TIME_DATE_TIME) {
        if(year_put(w, parsed.year)
           || wire_put_bits(w, parsed.month - offset, 4, 1)
           || wire_put_bits(w, parsed.day - offset, 5, 1))
            return -1;
    }
    if(kind == ASN_TIME_TIME_OF_DAY || kind == ASN_TIME_DATE_TIME) {
        if(wire_put_bits(w, parsed.hour, 5, 1)
           || wire_put_bits(w, parsed.minute, 6, 1)
           || wire_put_bits(w, parsed.second, 6, 1))
            return -1;
    }
    return 0;
}

static int
time_get(struct time_wire *w, asn_time_kind_e kind, void **sptr) {
    char fixed[20];
    char *text = fixed;
    size_t n = 0;
    int offset = w->codec != TIME_OER;
    asn_time_t parsed;
    OCTET_STRING_t *st = (OCTET_STRING_t *)*sptr;

    if(kind == ASN_TIME_DURATION) {
        text = duration_get(w, &n);
        if(!text) return -1;
    }
    if(kind == ASN_TIME_DATE || kind == ASN_TIME_DATE_TIME) {
        int year = year_get(w);
        int month, day;
        if(year < 0) return -1;
        month = wire_get_bits(w, 4, 1);
        if(month < 0) return -1;
        day = wire_get_bits(w, 5, 1);
        if(day < 0 || month + offset > 12 || day + offset > 31) return -1;
        snprintf(fixed, sizeof(fixed), "%04d-%02u-%02u", year,
                 (unsigned)(uint8_t)(month + offset),
                 (unsigned)(uint8_t)(day + offset));
        n = 10;
    }
    if(kind == ASN_TIME_DATE_TIME) fixed[n++] = 'T';
    if(kind == ASN_TIME_TIME_OF_DAY || kind == ASN_TIME_DATE_TIME) {
        int hours = wire_get_bits(w, 5, 1);
        int minutes, seconds;
        if(hours < 0) return -1;
        minutes = wire_get_bits(w, 6, 1);
        if(minutes < 0) return -1;
        seconds = wire_get_bits(w, 6, 1);
        if(seconds < 0 || hours > 24 || minutes > 59 || seconds > 60)
            return -1;
        snprintf(fixed + n, sizeof(fixed) - n, "%02d:%02d:%02d",
                 hours, minutes, seconds);
        n += 8;
    }

    if(asn_time_parse(kind, text, n, &parsed)) goto failed;
    if(text == fixed) {
        text = (char *)MALLOC(n + 1);
        if(!text) return -1;
        memcpy(text, fixed, n + 1);
    }
    if(!st) {
        st = (OCTET_STRING_t *)CALLOC(1, sizeof(*st));
        if(!st) goto failed;
        *sptr = st;
    }
    FREEMEM(st->buf);
    st->buf = (uint8_t *)text;
    st->size = n;
    return 0;

failed:
    if(text != fixed) FREEMEM(text);
    return -1;
}

#ifndef ASN_DISABLE_PER_SUPPORT
asn_enc_rval_t
asn_time_encode_per(asn_time_kind_e kind, int aligned,
                    const asn_TYPE_descriptor_t *td, const void *sptr,
                    asn_per_outp_t *po) {
    struct time_wire w = {0};
    asn_enc_rval_t er = {0, 0, 0};
    w.codec = aligned ? TIME_APER : TIME_UPER;
    w.po = po;
    if(time_put(&w, kind, sptr)) ASN__ENCODE_FAILED;
    ASN__ENCODED_OK(er);
}

asn_dec_rval_t
asn_time_decode_per(asn_time_kind_e kind, int aligned, void **sptr,
                    asn_per_data_t *pd) {
    struct time_wire w = {0};
    asn_dec_rval_t rv = {RC_OK, 0};
    w.codec = aligned ? TIME_APER : TIME_UPER;
    w.pd = pd;
    w.status = RC_FAIL;
    if(time_get(&w, kind, sptr)) rv.code = w.status;
    return rv;
}
#endif

#ifndef ASN_DISABLE_OER_SUPPORT
asn_enc_rval_t
asn_time_encode_oer(asn_time_kind_e kind, const asn_TYPE_descriptor_t *td,
                    const void *sptr, asn_app_consume_bytes_f *cb, void *key) {
    struct time_wire w = {0};
    asn_enc_rval_t er = {0, 0, 0};
    w.codec = TIME_OER;
    w.cb = cb;
    w.key = key;
    if(time_put(&w, kind, sptr)) ASN__ENCODE_FAILED;
    er.encoded = w.count;
    ASN__ENCODED_OK(er);
}

asn_dec_rval_t
asn_time_decode_oer(asn_time_kind_e kind, void **sptr, const void *buf,
                    size_t size) {
    struct time_wire w = {0};
    asn_dec_rval_t rv = {RC_OK, 0};
    w.codec = TIME_OER;
    w.buf = buf;
    w.size = size;
    w.status = RC_FAIL;
    if(time_get(&w, kind, sptr)) rv.code = w.status;
    else rv.consumed = w.count;
    return rv;
}
#endif
#endif
