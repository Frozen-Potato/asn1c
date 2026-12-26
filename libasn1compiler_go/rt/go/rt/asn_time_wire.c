/*-
 * PER and OER encodings of the useful time types.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <asn_time.h>

#if !defined(ASN_DISABLE_PER_SUPPORT) || !defined(ASN_DISABLE_OER_SUPPORT)
#include <INTEGER.h>
#ifndef ASN_DISABLE_OER_SUPPORT
#include <oer_support.h>
#endif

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
    asn_time_rowsel_t sel;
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
    ASN__NUL_TERMINATE(digits, n);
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
            if(n == ASN__PER_BAD_NUMBER) return wire_failed(w, RC_FAIL);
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
        if(!out->size || (positive == 1 && (out->buf[0] & 0x80))) return -1;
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

/*
 * The most digits of a fraction (of a DURATION or of a TIME): the count is a
 * number on the wire, and the decoder writes that many digits, so a larger
 * one is refused rather than allocated (KNOWN-ISSUES rows 442, 444).
 */
#define TIME_MAX_DIGITS ((size_t)1 << 24)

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
    if(v->fraction_len > TIME_MAX_DIGITS) return -1;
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
    for(i = 0; i <= last && i < ASN_DURATION_PARTS; i++) {
        if(!(mask & (0x80u >> i))) continue;
        if(duration_get_field(w, i, &number)) goto done;
        *(parts + i) = integer_to_decimal(&number, sizes + i);
        FREEMEM(number.buf);
        number.buf = 0;
        number.size = 0;
        if(!parts[i] || (i != last && parts[i][0] == '0')) goto done;
        if(sizes[i] >= SIZE_MAX - size) goto done;
        size += sizes[i] + 1;
    }
    if(mask & 1) {
        if(duration_get_field(w, ASN_DURATION_PARTS, &number)
           || integer_to_size(&number, &places) || !places
           || places > TIME_MAX_DIGITS)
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
        char *o = text;
        *o++ = 'P';
        for(i = 0; i <= last && i < ASN_DURATION_PARTS; i++) {
            if(!parts[i]) continue;
            if(i >= ASN_DURATION_HOURS && !in_time) {
                *o++ = 'T';
                in_time = 1;
            }
            memcpy(o, parts[i], sizes[i]);
            o += sizes[i];
            if(i == last && frac) {
                *o++ = '.';
                memset(o, '0', places - frac_len);
                o += places - frac_len;
                memcpy(o, frac, frac_len);
                o += frac_len;
            }
            *o++ = units[i];
        }
        *o = '\0';
        *length = (size_t)(o - text);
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
    if(year < 128) {
        /* X.691 11.3, X.696 8.2: the shortest two's complement octets */
        number.buf = bytes + 1;
        number.size = 1;
    }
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
    if(kind == ASN_TIME_ANY) return -1;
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
    char *text = 0;    /* allocated, becomes the value */
    size_t n = 0;
    int offset = w->codec != TIME_OER;
    asn_time_t parsed;
    OCTET_STRING_t *st = (OCTET_STRING_t *)*sptr;

    if(kind == ASN_TIME_ANY) return -1;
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
        snprintf(fixed, sizeof(fixed), "%04d-%02u-%02u%s", year,
                 (unsigned)(uint8_t)(month + offset),
                 (unsigned)(uint8_t)(day + offset),
                 kind == ASN_TIME_DATE_TIME ? "T" : "");
        n = kind == ASN_TIME_DATE_TIME ? 11 : 10;
    }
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

    if(asn_time_parse(kind, text ? text : fixed, n, &parsed)) goto failed;
    if(!text) {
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
    FREEMEM(text);
    return -1;
}


/* ======== TIME: the rows of X.691 Table 2 and the forms of X.696 29.1 ======== */

struct tbuf {
    char *p;
    size_t n, cap;
    int err;
};

static void
tb_put(struct tbuf *b, const char *s, size_t len) {
    if(b->err) return;
    if(len > SIZE_MAX - b->n - 1) {
        b->err = 1;
        return;
    }
    if(b->n + len + 1 > b->cap) {
        size_t nc = b->cap ? b->cap : 64;
        char *np;
        while(nc < b->n + len + 1) {
            if(nc > SIZE_MAX / 2) {
                b->err = 1;
                return;
            }
            nc *= 2;
        }
        np = (char *)REALLOC(b->p, nc);
        if(!np) {
            b->err = 1;
            return;
        }
        b->p = np;
        b->cap = nc;
    }
    memcpy(b->p + b->n, s, len);
    b->n += len;
    b->p[b->n] = '\0';
}

static void
tb_c(struct tbuf *b, char c) {
    tb_put(b, &c, 1);
}

static void
tb_zeros(struct tbuf *b, size_t count) {
    char z[16];
    memset(z, '0', sizeof(z));
    while(count && !b->err) {
        size_t k = count < sizeof(z) ? count : sizeof(z);
        tb_put(b, z, k);
        count -= k;
    }
}

static void
tb_num(struct tbuf *b, unsigned value, int digits) {
    char d[12];
    int i;
    for(i = digits - 1; i >= 0; i--) {
        d[i] = (char)('0' + value % 10);
        value /= 10;
    }
    tb_put(b, d, (size_t)digits);
}

/* The components of one point of the value */
struct tw_pt {
    int date, century, time, local;
    char ysign;
    const char *ydig;
    size_t ylen;
    int month, day, yday, week, wday;
    int hh, mm, ss;
    const char *frac;
    size_t flen;
    char zsign;
    int zhh, zmm;
};

static int
tw_two(const char *s, size_t pos) {
    return (s[pos] - '0') * 10 + (s[pos + 1] - '0');
}

static void
tw_extract(const char *s, const asn_time_point_t *p, struct tw_pt *t) {
    size_t pos;
    memset(t, 0, sizeof(*t));
    t->date = p->date;
    t->century = p->century;
    t->ysign = p->ysign;
    t->ydig = s + p->year;
    t->ylen = p->ylen;
    if(p->date) {
        pos = p->year + p->ylen;
        switch(p->date) {
        case ASN_TIMED_YM:
            t->month = tw_two(s, pos + 1);
            break;
        case ASN_TIMED_YMD:
            t->month = tw_two(s, pos + 1);
            t->day = tw_two(s, pos + 4);
            break;
        case ASN_TIMED_YD:
            t->yday = (s[pos + 1] - '0') * 100 + tw_two(s, pos + 2);
            break;
        case ASN_TIMED_YW:
            t->week = tw_two(s, pos + 2);
            break;
        case ASN_TIMED_YWD:
            t->week = tw_two(s, pos + 2);
            t->wday = s[pos + 5] - '0';
            break;
        default:
            break;
        }
    }
    if(p->time) {
        t->time = p->time;
        t->hh = tw_two(s, p->tstart);
        if(p->time >= ASN_TIMET_HM) t->mm = tw_two(s, p->tstart + 3);
        if(p->time >= ASN_TIMET_HMS) t->ss = tw_two(s, p->tstart + 6);
        t->frac = s + p->zpos - p->flen;
        t->flen = p->flen;
        t->local = p->local;
        t->zsign = p->zsign;
        t->zhh = p->zhh;
        t->zmm = p->zmm;
    }
}

/* Two's complement negation of a big-endian number, then the shortest form */
static void
integer_negate(INTEGER_t *n) {
    size_t i;
    unsigned carry = 1;
    for(i = n->size; i > 0; i--) {
        unsigned v = (unsigned)(uint8_t)~n->buf[i - 1] + carry;
        n->buf[i - 1] = (uint8_t)(v & 0xffu);
        carry = v >> 8;
    }
    while(n->size > 1 && n->buf[0] == 0xff && (n->buf[1] & 0x80)) {
        memmove(n->buf, n->buf + 1, n->size - 1);
        n->size--;
    }
}

static int
signed_from_decimal(char sign, const char *digits, size_t len, INTEGER_t *out) {
    if(decimal_to_integer(digits, len, out)) return -1;
    if(sign == '-') integer_negate(out);
    return 0;
}

/* The digits (no leading zeros) and the sign of a signed INTEGER */
static char *
signed_to_decimal(const INTEGER_t *in, int *neg, size_t *len) {
    INTEGER_t m;
    char *ret;
    size_t i;
    *neg = 0;
    if(!in->size) return 0;
    m.buf = (uint8_t *)MALLOC(in->size);
    if(!m.buf) return 0;
    m.size = in->size;
    memcpy(m.buf, in->buf, in->size);
    if(in->buf[0] & 0x80) {
        unsigned carry = 1;
        *neg = 1;
        for(i = m.size; i > 0; i--) {
            unsigned v = (unsigned)(uint8_t)~m.buf[i - 1] + carry;
            m.buf[i - 1] = (uint8_t)(v & 0xffu);
            carry = v >> 8;
        }
    }
    ret = integer_to_decimal(&m, len);
    FREEMEM(m.buf);
    return ret;
}

static int
put_any_integer(struct time_wire *w, char sign, const char *digits, size_t len) {
    INTEGER_t in = {0, 0};
    int ret;
    if(signed_from_decimal(sign, digits, len, &in)) return -1;
    ret = wire_put_integer(w, &in, 0);
    FREEMEM(in.buf);
    return ret;
}

static int
put_unsigned_decimal(struct time_wire *w, const char *digits, size_t len,
                     int positive) {
    INTEGER_t in = {0, 0};
    int ret;
    if(decimal_to_integer(digits, len, &in)) return -1;
    ret = wire_put_integer(w, &in, positive);
    FREEMEM(in.buf);
    return ret;
}

/* INTEGER (1..MAX): the semi-constrained whole number of X.691 11.7 */
static int
put_semi1(struct time_wire *w, size_t n) {
    uint8_t bytes[sizeof(size_t)];
    INTEGER_t in;
    size_t v = n - 1, k = sizeof(bytes), i;
    for(i = 0; i < sizeof(bytes); i++) {
        bytes[sizeof(bytes) - 1 - i] = (uint8_t)(v & 0xffu);
        v >>= 8;
    }
    while(k > 1 && bytes[sizeof(bytes) - k] == 0) k--;
    in.buf = bytes + sizeof(bytes) - k;
    in.size = k;
    return wire_put_integer(w, &in, 1);
}

static int
get_semi1(struct time_wire *w, size_t *n) {
    INTEGER_t in = {0, 0};
    size_t i, v = 0;
    int ret = wire_get_integer(w, &in, 2);
    if(!ret) {
        for(i = 0; i < in.size && !ret; i++) {
            if(v > (SIZE_MAX - in.buf[i]) / 256) ret = -1;
            else v = v * 256 + in.buf[i];
        }
        if(!ret && (v >= TIME_MAX_DIGITS)) ret = -1;
    }
    FREEMEM(in.buf);
    if(ret) return -1;
    *n = v + 1;
    return 0;
}

/* The year of a Date row, from a signed number (the ANY- rows) */
static int
year_text(struct tbuf *b, int neg, const char *dig, size_t len, int century,
          int any) {
    size_t pad = century ? 2 : 4;
    if(!any) {
        if(neg || len > pad) return -1;
        tb_zeros(b, pad - len);
        tb_put(b, dig, len);
        return 0;
    }
    if(neg) {
        if(len == 1 && dig[0] == '0') return -1;
        tb_c(b, '-');
        if(len <= pad) tb_zeros(b, pad - len);
        tb_put(b, dig, len);
        return 0;
    }
    if(len <= pad) return -1;
    tb_c(b, '+');
    tb_put(b, dig, len);
    return 0;
}

static int
put_date_row(struct time_wire *w, int row, const struct tw_pt *t) {
    int idx = (row - 1) / 2;
    int any = !(row & 1);
    if(any) {
        if(put_any_integer(w, t->ysign, t->ydig, t->ylen)) return -1;
    } else if(idx == 0) {
        if(wire_put_bits(w, (unsigned)(t->ydig[0] - '0') * 10
                         + (unsigned)(t->ydig[1] - '0'), 7, 1))
            return -1;
    } else {
        int year = (t->ydig[0] - '0') * 1000 + (t->ydig[1] - '0') * 100
                   + (t->ydig[2] - '0') * 10 + (t->ydig[3] - '0');
        if(year_put(w, year)) return -1;
    }
    switch(idx) {
    case 2:
        return wire_put_bits(w, (unsigned)t->month - 1, 4, 1);
    case 3:
        if(wire_put_bits(w, (unsigned)t->month - 1, 4, 1)) return -1;
        return wire_put_bits(w, (unsigned)t->day - 1, 5, 1);
    case 4:
        return wire_put_bits(w, (unsigned)t->yday - 1, 9, 1);
    case 5:
        return wire_put_bits(w, (unsigned)t->week - 1, 6, 1);
    case 6:
        if(wire_put_bits(w, (unsigned)t->week - 1, 6, 1)) return -1;
        return wire_put_bits(w, (unsigned)t->wday - 1, 3, 1);
    default:
        return 0;
    }
}

static int
get_date_row(struct time_wire *w, int row, struct tbuf *b) {
    int idx = (row - 1) / 2;
    int any = !(row & 1);
    int century = idx == 0;
    int v;

    if(any) {
        INTEGER_t in = {0, 0};
        int neg;
        size_t len;
        char *dig;
        if(wire_get_integer(w, &in, 0)) {
            FREEMEM(in.buf);
            return -1;
        }
        dig = signed_to_decimal(&in, &neg, &len);
        FREEMEM(in.buf);
        if(!dig) return -1;
        v = year_text(b, neg, dig, len, century, 1);
        FREEMEM(dig);
        if(v) return -1;
    } else if(century) {
        v = wire_get_bits(w, 7, 1);
        if(v < 0 || v > 99) return -1;
        tb_num(b, (unsigned)v, 2);
    } else {
        v = year_get(w);
        if(v < 0) return -1;
        tb_num(b, (unsigned)v, 4);
    }
    if(century) {
        tb_c(b, 'C');
        return b->err ? -1 : 0;
    }
    switch(idx) {
    case 2:
    case 3:
        v = wire_get_bits(w, 4, 1);
        if(v < 0 || v + 1 > 12) return -1;
        tb_c(b, '-');
        tb_num(b, (unsigned)v + 1, 2);
        if(idx == 3) {
            v = wire_get_bits(w, 5, 1);
            if(v < 0 || v + 1 > 31) return -1;
            tb_c(b, '-');
            tb_num(b, (unsigned)v + 1, 2);
        }
        break;
    case 4:
        v = wire_get_bits(w, 9, 1);
        if(v < 0 || v + 1 > 366) return -1;
        tb_c(b, '-');
        tb_num(b, (unsigned)v + 1, 3);
        break;
    case 5:
    case 6:
        v = wire_get_bits(w, 6, 1);
        if(v < 0 || v + 1 > 53) return -1;
        tb_put(b, "-W", 2);
        tb_num(b, (unsigned)v + 1, 2);
        if(idx == 6) {
            v = wire_get_bits(w, 3, 1);
            if(v < 0 || v + 1 > 7) return -1;
            tb_c(b, '-');
            tb_num(b, (unsigned)v + 1, 1);
        }
        break;
    default:
        break;
    }
    return b->err ? -1 : 0;
}

/* TIME-DIFFERENCE of X.691 32.3.3 */
static int
put_time_diff(struct time_wire *w, const struct tw_pt *t) {
    if(wire_put_bits(w, t->zmm != 0, 1, 0)
       || wire_put_bits(w, t->zsign == '-', 1, 0)
       || wire_put_bits(w, (unsigned)t->zhh, 4, 1))
        return -1;
    if(t->zmm) return wire_put_bits(w, (unsigned)t->zmm - 1, 6, 1);
    return 0;
}

static int
get_time_diff(struct time_wire *w, struct tbuf *b) {
    int minutes = wire_get_bits(w, 1, 0);
    int sign, hours, mm = 0;
    if(minutes < 0) return -1;
    sign = wire_get_bits(w, 1, 0);
    if(sign < 0) return -1;
    hours = wire_get_bits(w, 4, 1);
    if(hours < 0) return -1;
    if(minutes) {
        mm = wire_get_bits(w, 6, 1);
        if(mm < 0 || mm + 1 > 59) return -1;
        mm++;
    }
    tb_c(b, sign ? '-' : '+');
    tb_num(b, (unsigned)hours, 2);
    if(mm) {
        tb_c(b, ':');
        tb_num(b, (unsigned)mm, 2);
    }
    return b->err ? -1 : 0;
}

static int
put_fraction(struct time_wire *w, const struct tw_pt *t) {
    INTEGER_t in = {0, 0};
    int ret;
    if(decimal_to_integer(t->frac, t->flen, &in)) return -1;
    ret = duration_put_field(w, ASN_DURATION_PARTS + 1, &in);
    FREEMEM(in.buf);
    return ret;
}

static int
get_fraction(struct time_wire *w, size_t digits, struct tbuf *b) {
    INTEGER_t in = {0, 0};
    char *dec;
    size_t len;
    if(duration_get_field(w, ASN_DURATION_PARTS + 1, &in)) {
        FREEMEM(in.buf);
        return -1;
    }
    dec = integer_to_decimal(&in, &len);
    FREEMEM(in.buf);
    if(!dec) return -1;
    if(len > digits) {
        FREEMEM(dec);
        return -1;
    }
    tb_c(b, '.');
    tb_zeros(b, digits - len);
    tb_put(b, dec, len);
    FREEMEM(dec);
    return b->err ? -1 : 0;
}

/* The rows 15 to 32: hours, minutes, seconds, fraction, time difference */
static int
put_time_row(struct time_wire *w, int row, const struct tw_pt *t) {
    int base = row < 24 ? 15 : 24;
    int unit = (row - base) / 3;
    int local = (row - base) % 3;
    if(wire_put_bits(w, (unsigned)t->hh, 5, 1)) return -1;
    if(unit >= 1 && wire_put_bits(w, (unsigned)t->mm, 6, 1)) return -1;
    if(unit >= 2 && wire_put_bits(w, (unsigned)t->ss, 6, 1)) return -1;
    if(row >= 24 && put_fraction(w, t)) return -1;
    if(local == 2) return put_time_diff(w, t);
    return 0;
}

static int
get_time_row(struct time_wire *w, int row, size_t digits, struct tbuf *b) {
    int base = row < 24 ? 15 : 24;
    int unit = (row - base) / 3;
    int local = (row - base) % 3;
    int v = wire_get_bits(w, 5, 1);
    if(v < 0 || v > 24) return -1;
    tb_num(b, (unsigned)v, 2);
    if(unit >= 1) {
        v = wire_get_bits(w, 6, 1);
        if(v < 0 || v > 59) return -1;
        tb_c(b, ':');
        tb_num(b, (unsigned)v, 2);
    }
    if(unit >= 2) {
        v = wire_get_bits(w, 6, 1);
        if(v < 0 || v > 60) return -1;
        tb_c(b, ':');
        tb_num(b, (unsigned)v, 2);
    }
    if(row >= 24 && get_fraction(w, digits, b)) return -1;
    if(local == 1) tb_c(b, 'Z');
    if(local == 2 && get_time_diff(w, b)) return -1;
    return b->err ? -1 : 0;
}

/* A date, a time of day or both, in DATE-TYPE and TIME-TYPE (32.11) or fixed */
static int
put_point(struct time_wire *w, const char *s, const asn_time_point_t *p,
          int kind, const asn_time_rowsel_t *r, int mixed) {
    struct tw_pt t;
    tw_extract(s, p, &t);
    if(kind != 1) {
        if(mixed && wire_put_bits(w, (unsigned)r->per_drow - 1, 4, 0))
            return -1;
        if(put_date_row(w, r->per_drow, &t)) return -1;
    }
    if(kind != 0) {
        if(mixed) {
            int frac = r->per_trow >= 24;
            if(wire_put_bits(w, (unsigned)frac, 1, 0)) return -1;
            if(frac && put_semi1(w, r->per_n)) return -1;
            if(wire_put_bits(w, (unsigned)r->per_trow - 15, 5, 0)) return -1;
        }
        if(put_time_row(w, r->per_trow, &t)) return -1;
    }
    return 0;
}

/* Reads the notation of one point; `row` values are filled when mixed */
static int
get_point(struct time_wire *w, int kind, const asn_time_rowsel_t *r, int mixed,
          struct tbuf *b) {
    int drow = r->per_drow, trow = r->per_trow;
    size_t digits = r->per_n;
    if(kind != 1) {
        if(mixed) {
            drow = wire_get_bits(w, 4, 0);
            if(drow < 0 || drow > 13) return -1;
            drow++;
        }
        if(get_date_row(w, drow, b)) return -1;
    }
    if(kind != 0) {
        if(mixed) {
            int frac = wire_get_bits(w, 1, 0);
            if(frac < 0) return -1;
            if(frac && get_semi1(w, &digits)) return -1;
            trow = wire_get_bits(w, 5, 0);
            if(trow < 0 || trow > 17 || (trow + 15 >= 24) != frac) return -1;
            trow += 15;
        }
        if(kind == 2) tb_c(b, 'T');
        if(get_time_row(w, trow, digits, b)) return -1;
    }
    return 0;
}

static int
put_duration_text(struct time_wire *w, const char *s, size_t len) {
    asn_time_t d;
    if(asn_time_parse(ASN_TIME_DURATION, s, len, &d)) return -1;
    return duration_put(w, &d);
}

static int
get_duration_text(struct time_wire *w, struct tbuf *b) {
    size_t n = 0;
    char *text = duration_get(w, &n);
    if(!text) return -1;
    tb_put(b, text, n);
    FREEMEM(text);
    return b->err ? -1 : 0;
}

/* INTEGER OPTIONAL: the number of recurrences (32.8.1) */
static int
put_recurrence(struct time_wire *w, const char *s, const asn_time_value_t *v) {
    int present = v->recur == ASN_TIMER_N;
    if(wire_put_bits(w, (unsigned)present, 1, 0)) return -1;
    if(present) return put_unsigned_decimal(w, s + 1, v->rlen, 0);
    return 0;
}

static int
get_recurrence(struct time_wire *w, struct tbuf *b) {
    int present = wire_get_bits(w, 1, 0);
    INTEGER_t in = {0, 0};
    char *dec;
    size_t len;
    if(present < 0) return -1;
    tb_c(b, 'R');
    if(present) {
        if(wire_get_integer(w, &in, 1)) {
            FREEMEM(in.buf);
            return -1;
        }
        dec = integer_to_decimal(&in, &len);
        FREEMEM(in.buf);
        if(!dec) return -1;
        tb_put(b, dec, len);
        FREEMEM(dec);
    }
    tb_c(b, '/');
    return b->err ? -1 : 0;
}

/* The layout of the rows 33 to 53 */
static void
interval_layout(int main, int *rec, int *form, int *kind) {
    int m = main - 34;
    *rec = m >= 10;
    if(m >= 10) m -= 10;
    if(m <= 2) {
        *form = 0;          /* start and end */
        *kind = m;
    } else if(m == 3) {
        *form = 1;          /* duration */
        *kind = 0;
    } else if(m <= 6) {
        *form = 2;          /* start and duration */
        *kind = m - 4;
    } else {
        *form = 3;          /* duration and end */
        *kind = m - 7;
    }
}

static int
put_main(struct time_wire *w, const char *s, const asn_time_value_t *v,
         const asn_time_rowsel_t *r, int mixed) {
    int main = r->per_row;
    struct tw_pt t;
    int rec, form, kind;

    if(main <= 14) {
        tw_extract(s, &v->point[0], &t);
        return put_date_row(w, main, &t);
    }
    if(main <= 32) {
        tw_extract(s, &v->point[0], &t);
        if(mixed && main >= 24 && put_semi1(w, r->per_n)) return -1;
        return put_time_row(w, main, &t);
    }
    if(main == 33) return put_point(w, s, &v->point[0], 2, r, mixed);
    interval_layout(main, &rec, &form, &kind);
    if(rec && put_recurrence(w, s, v)) return -1;
    if(form == 0) {
        return put_point(w, s, &v->point[0], kind, r, mixed)
               || put_point(w, s, &v->point[1], kind, r, mixed);
    }
    if(form == 2 && put_point(w, s, &v->point[0], kind, r, mixed)) return -1;
    if(put_duration_text(w, s + v->dstart, v->dlen)) return -1;
    if(form == 3) return put_point(w, s, &v->point[0], kind, r, mixed);
    return 0;
}

static int
get_main(struct time_wire *w, const asn_time_rowsel_t *r, int mixed,
         struct tbuf *b) {
    int main = r->per_row;
    int rec, form, kind;
    size_t digits = r->per_n;

    if(main <= 14) return get_date_row(w, main, b);
    if(main <= 32) {
        if(mixed && main >= 24 && get_semi1(w, &digits)) return -1;
        return get_time_row(w, main, digits, b);
    }
    if(main == 33) return get_point(w, 2, r, mixed, b);
    interval_layout(main, &rec, &form, &kind);
    if(rec && get_recurrence(w, b)) return -1;
    if(form == 0) {
        if(get_point(w, kind, r, mixed, b)) return -1;
        tb_c(b, '/');
        return get_point(w, kind, r, mixed, b);
    }
    if(form == 2) {
        if(get_point(w, kind, r, mixed, b)) return -1;
        tb_c(b, '/');
    }
    if(get_duration_text(w, b)) return -1;
    if(form == 3) {
        tb_c(b, '/');
        return get_point(w, kind, r, mixed, b);
    }
    return b->err ? -1 : 0;
}

#ifndef ASN_DISABLE_OER_SUPPORT
/* ---- X.696 29.1.2 to 29.1.5 ---- */

static int
oer_put_signed_minutes(struct time_wire *w, const struct tw_pt *t) {
    int m = t->zhh * 60 + t->zmm;
    unsigned u;
    if(t->zsign == '-') m = -m;
    u = (unsigned)(m < 0 ? 65536 + m : m);     /* two octets, signed */
    return wire_put_bits(w, u >> 8, 8, 0) || wire_put_bits(w, u & 0xffu, 8, 0);
}

static int
oer_put_date(struct time_wire *w, int date, const struct tw_pt *t) {
    if(put_any_integer(w, t->ysign, t->ydig, t->ylen)) return -1;
    if(date >= ASN_TIMED_YM && wire_put_bits(w, (unsigned)t->month, 8, 0))
        return -1;
    if(date == ASN_TIMED_YMD && wire_put_bits(w, (unsigned)t->day, 8, 0))
        return -1;
    return 0;
}

static int
oer_put_time(struct time_wire *w, int unit, int local, const struct tw_pt *t) {
    if(wire_put_bits(w, (unsigned)t->hh, 8, 0)) return -1;
    if(unit >= 2 && wire_put_bits(w, (unsigned)t->mm, 8, 0)) return -1;
    if(unit >= 3 && wire_put_bits(w, (unsigned)t->ss, 8, 0)) return -1;
    if(unit == 4 && put_unsigned_decimal(w, t->frac, t->flen, 1)) return -1;
    if(local == ASN_TIMEL_LD) return oer_put_signed_minutes(w, t);
    return 0;
}

static int
oer_get_byte(struct time_wire *w, int max) {
    int v = wire_get_bits(w, 8, 0);
    return v < 0 || v > max ? -1 : v;
}

static int
oer_get_date(struct time_wire *w, int date, struct tbuf *b) {
    INTEGER_t in = {0, 0};
    int neg;
    size_t len;
    char *dig;
    int v;
    if(wire_get_integer(w, &in, 0)) {
        FREEMEM(in.buf);
        return -1;
    }
    dig = signed_to_decimal(&in, &neg, &len);
    FREEMEM(in.buf);
    if(!dig) return -1;
    /* a year of four digits or less is Basic, Proleptic or Negative */
    if(neg ? year_text(b, 1, dig, len, 0, 1)
           : year_text(b, 0, dig, len, 0, len > 4)) {
        FREEMEM(dig);
        return -1;
    }
    FREEMEM(dig);
    if(date >= ASN_TIMED_YM) {
        v = oer_get_byte(w, 12);
        if(v < 1) return -1;
        tb_c(b, '-');
        tb_num(b, (unsigned)v, 2);
    }
    if(date == ASN_TIMED_YMD) {
        v = oer_get_byte(w, 31);
        if(v < 1) return -1;
        tb_c(b, '-');
        tb_num(b, (unsigned)v, 2);
    }
    return b->err ? -1 : 0;
}

static int
oer_get_time(struct time_wire *w, int unit, int local, size_t digits,
             struct tbuf *b) {
    int v = oer_get_byte(w, 24);
    if(v < 0) return -1;
    tb_num(b, (unsigned)v, 2);
    if(unit >= 2) {
        v = oer_get_byte(w, 59);
        if(v < 0) return -1;
        tb_c(b, ':');
        tb_num(b, (unsigned)v, 2);
    }
    if(unit >= 3) {
        v = oer_get_byte(w, 60);
        if(v < 0) return -1;
        tb_c(b, ':');
        tb_num(b, (unsigned)v, 2);
    }
    if(unit == 4) {
        INTEGER_t in = {0, 0};
        char *dec;
        size_t len;
        if(wire_get_integer(w, &in, 1)) {
            FREEMEM(in.buf);
            return -1;
        }
        dec = integer_to_decimal(&in, &len);
        FREEMEM(in.buf);
        if(!dec) return -1;
        if(len > digits) {
            FREEMEM(dec);
            return -1;
        }
        tb_c(b, '.');
        tb_zeros(b, digits - len);
        tb_put(b, dec, len);
        FREEMEM(dec);
    }
    if(local == ASN_TIMEL_Z) tb_c(b, 'Z');
    if(local == ASN_TIMEL_LD) {
        int hi = oer_get_byte(w, 255), lo, m;
        if(hi < 0) return -1;
        lo = oer_get_byte(w, 255);
        if(lo < 0) return -1;
        m = hi * 256 + lo;
        if(m >= 32768) m -= 65536;
        if(m < -900 || m > 900) return -1;
        tb_c(b, m < 0 ? '-' : '+');
        if(m < 0) m = -m;
        tb_num(b, (unsigned)(m / 60), 2);
        if(m % 60) {
            tb_c(b, ':');
            tb_num(b, (unsigned)(m % 60), 2);
        }
    }
    return b->err ? -1 : 0;
}

static int
any_oer_form_ok(const asn_time_rowsel_t *sel, const asn_time_rowsel_t *vr,
                const asn_time_settings_t *set) {
    unsigned d = set->v[ASN_TIMEP_DATE], t = set->v[ASN_TIMEP_TIME];
    switch(sel->oer_form) {
    case ASN_OERF_DATE:
        return set->v[ASN_TIMEP_BASIC] == ASN_TIMEB_DATE && d == sel->oer_date;
    case ASN_OERF_TIME:
    case ASN_OERF_DATE_TIME:
        if(sel->oer_form == ASN_OERF_TIME
           ? set->v[ASN_TIMEP_BASIC] != ASN_TIMEB_TIME
           : set->v[ASN_TIMEP_BASIC] != ASN_TIMEB_DATE_TIME || d != ASN_TIMED_YMD)
            return 0;
        if(set->v[ASN_TIMEP_LOCAL] != sel->oer_local) return 0;
        if(sel->oer_time == 4)
            return t == ASN_TIMET_HMSF && set->n[ASN_TIMEP_TIME] == sel->oer_n;
        return t == sel->oer_time;
    case ASN_OERF_DURATION:
        return set->v[ASN_TIMEP_BASIC] == ASN_TIMEB_INTERVAL
               && set->v[ASN_TIMEP_ITYPE] == ASN_TIMEI_D;
    default:
        (void)vr;
        return 1;
    }
}

#endif /* OER */

static int
any_put(struct time_wire *w, const OCTET_STRING_t *st) {
    asn_time_value_t v;
    asn_time_settings_t set;
    asn_time_rowsel_t vr;
    const char *s;
    int per = w->codec != TIME_OER;

    if(!st || !st->buf
       || asn_time_value_parse((const char *)st->buf, st->size, &v))
        return -1;
    s = (const char *)st->buf;
    asn_time_value_settings(&v, &set);
    asn_time_value_rows(&set, &vr);

    if(per) {
        if(w->sel.per_row) {
            if(vr.per_row != w->sel.per_row || vr.per_drow != w->sel.per_drow
               || vr.per_trow != w->sel.per_trow || vr.per_n != w->sel.per_n)
                return -1;
            return put_main(w, s, &v, &w->sel, 0);
        }
        if(!vr.per_row || wire_put_bits(w, (unsigned)vr.per_row - 1, 6, 0))
            return -1;
        return put_main(w, s, &v, &vr, 1);
    }

#ifdef ASN_DISABLE_OER_SUPPORT
    return -1;
#else
    /* OER */
    if(w->sel.oer_form && !any_oer_form_ok(&w->sel, &vr, &set)) return -1;
    {
        struct tw_pt t;
        switch(w->sel.oer_form) {
        case ASN_OERF_DATE:
            tw_extract(s, &v.point[0], &t);
            return oer_put_date(w, w->sel.oer_date, &t);
        case ASN_OERF_TIME:
            tw_extract(s, &v.point[0], &t);
            return oer_put_time(w, w->sel.oer_time, w->sel.oer_local, &t);
        case ASN_OERF_DATE_TIME:
            tw_extract(s, &v.point[0], &t);
            return oer_put_date(w, ASN_TIMED_YMD, &t)
                   || oer_put_time(w, w->sel.oer_time, w->sel.oer_local, &t);
        case ASN_OERF_DURATION:
            return put_duration_text(w, s + v.dstart, v.dlen);
        default: {
            /* 29.1.6: a length and the contents octets of the DER encoding */
            char *canon = (char *)MALLOC(st->size + 1);
            int n, ret = -1;
            ssize_t prefix;
            if(!canon) return -1;
            n = asn_time_canonical(ASN_TIME_ANY, s, st->size, canon);
            if(n >= 0
               && (prefix = oer_serialize_length((size_t)n, w->cb, w->key)) >= 0
               && w->cb(canon, (size_t)n, w->key) >= 0) {
                w->count += (size_t)prefix + (size_t)n;
                ret = 0;
            }
            FREEMEM(canon);
            return ret;
        }
        }
    }
#endif
}

static int
any_store(struct time_wire *w, struct tbuf *b, void **sptr) {
    asn_time_value_t v;
    OCTET_STRING_t *st = (OCTET_STRING_t *)*sptr;
    char *canon;
    int n;

    if(b->err || !b->p || asn_time_value_parse(b->p, b->n, &v)) return -1;
    (void)w;
    canon = (char *)MALLOC(b->n + 2);
    if(!canon) return -1;
    n = asn_time_canonical(ASN_TIME_ANY, b->p, b->n, canon);
    if(n < 0) {
        FREEMEM(canon);
        return -1;
    }
    ASN__NUL_TERMINATE(canon, n);
    if(!st) {
        st = (OCTET_STRING_t *)CALLOC(1, sizeof(*st));
        if(!st) {
            FREEMEM(canon);
            return -1;
        }
        *sptr = st;
    }
    FREEMEM(st->buf);
    st->buf = (uint8_t *)canon;
    st->size = (size_t)n;
    return 0;
}

static int
any_get(struct time_wire *w, void **sptr) {
    struct tbuf b = {0, 0, 0, 0};
    int ret = -1;

    if(w->codec != TIME_OER) {
        if(w->sel.per_row) {
            ret = get_main(w, &w->sel, 0, &b);
        } else {
            int row = wire_get_bits(w, 6, 0);
            if(row < 0 || row > 52) {
                ret = -1;
            } else {
                asn_time_rowsel_t r;
                memset(&r, 0, sizeof(r));
                r.per_row = (unsigned char)(row + 1);
                ret = get_main(w, &r, 1, &b);
            }
        }
    } else {
#ifdef ASN_DISABLE_OER_SUPPORT
        ret = -1;
#else
        const asn_time_rowsel_t *sel = &w->sel;
        switch(sel->oer_form) {
        case ASN_OERF_DATE:
            ret = oer_get_date(w, sel->oer_date, &b);
            break;
        case ASN_OERF_TIME:
            ret = oer_get_time(w, sel->oer_time, sel->oer_local, sel->oer_n, &b);
            break;
        case ASN_OERF_DATE_TIME:
            ret = oer_get_date(w, ASN_TIMED_YMD, &b);
            if(!ret) {
                tb_c(&b, 'T');
                ret = oer_get_time(w, sel->oer_time, sel->oer_local,
                                   sel->oer_n, &b);
            }
            break;
        case ASN_OERF_DURATION:
            ret = get_duration_text(w, &b);
            break;
        default: {
            size_t length;
            ssize_t prefix;
            if(!w->size) return wire_failed(w, RC_WMORE);
            prefix = oer_fetch_length(w->buf + w->count, w->size, &length);
            if(prefix < 0) return wire_failed(w, RC_FAIL);
            if(prefix == 0 || length > w->size - (size_t)prefix)
                return wire_failed(w, RC_WMORE);
            if(!length) return -1;
            tb_put(&b, (const char *)w->buf + w->count + prefix, length);
            w->count += (size_t)prefix + length;
            w->size -= (size_t)prefix + length;
            ret = 0;
        }
        }
#endif
    }
    if(!ret) ret = any_store(w, &b, sptr);
    FREEMEM(b.p);
    return ret;
}

static void
any_select(struct time_wire *w, const void *constraints, int per) {
    memset(&w->sel, 0, sizeof(w->sel));
    if(!constraints) return;
    if(per) {
#ifndef ASN_DISABLE_PER_SUPPORT
        const asn_per_constraints_t *pc = (const asn_per_constraints_t *)constraints;
        if(pc->value.upper_bound == ASN_TIME_CT_MAGIC) {
            w->sel.per_row = (unsigned char)pc->value.range_bits;
            w->sel.per_drow = (unsigned char)(pc->value.effective_bits & 0xff);
            w->sel.per_trow = (unsigned char)((pc->value.effective_bits >> 8) & 0xff);
            w->sel.per_n = (size_t)pc->value.lower_bound;
        }
#endif
    } else {
#ifndef ASN_DISABLE_OER_SUPPORT
        const asn_oer_constraints_t *oc = (const asn_oer_constraints_t *)constraints;
        if(oc->value.positive == ASN_TIME_CT_MAGIC) {
            w->sel.oer_form = (unsigned char)(oc->value.width & 0xf);
            w->sel.oer_date = (unsigned char)((oc->value.width >> 4) & 0xf);
            w->sel.oer_time = (unsigned char)((oc->value.width >> 8) & 0xf);
            w->sel.oer_local = (unsigned char)((oc->value.width >> 12) & 0xf);
            w->sel.oer_n = oc->size < 0 ? 0 : (size_t)oc->size;
        }
#endif
    }
}

#ifndef ASN_DISABLE_PER_SUPPORT
asn_enc_rval_t
asn_time_any_encode_per(int aligned, const asn_TYPE_descriptor_t *td,
                        const asn_per_constraints_t *ct,
                        const void *sptr, asn_per_outp_t *po) {
    struct time_wire w = {0};
    asn_enc_rval_t er = {0, 0, 0};
    w.codec = aligned ? TIME_APER : TIME_UPER;
    w.po = po;
    any_select(&w, ct, 1);
    if(any_put(&w, (const OCTET_STRING_t *)sptr)) ASN__ENCODE_FAILED;
    ASN__ENCODED_OK(er);
}

asn_dec_rval_t
asn_time_any_decode_per(int aligned, const asn_per_constraints_t *ct,
                        void **sptr, asn_per_data_t *pd) {
    struct time_wire w = {0};
    asn_dec_rval_t rv = {RC_OK, 0};
    w.codec = aligned ? TIME_APER : TIME_UPER;
    w.pd = pd;
    w.status = RC_FAIL;
    any_select(&w, ct, 1);
    if(any_get(&w, sptr)) rv.code = w.status;
    return rv;
}
#endif

#ifndef ASN_DISABLE_OER_SUPPORT
asn_enc_rval_t
asn_time_any_encode_oer(const asn_TYPE_descriptor_t *td,
                        const asn_oer_constraints_t *ct, const void *sptr,
                        asn_app_consume_bytes_f *cb, void *key) {
    struct time_wire w = {0};
    asn_enc_rval_t er = {0, 0, 0};
    w.codec = TIME_OER;
    w.cb = cb;
    w.key = key;
    any_select(&w, ct, 0);
    if(any_put(&w, (const OCTET_STRING_t *)sptr)) ASN__ENCODE_FAILED;
    er.encoded = (ssize_t)w.count;
    ASN__ENCODED_OK(er);
}

asn_dec_rval_t
asn_time_any_decode_oer(const asn_oer_constraints_t *ct, void **sptr,
                        const void *buf, size_t size) {
    struct time_wire w = {0};
    asn_dec_rval_t rv = {RC_OK, 0};
    w.codec = TIME_OER;
    w.buf = (const uint8_t *)buf;
    w.size = size;
    w.status = RC_FAIL;
    any_select(&w, ct, 0);
    if(any_get(&w, sptr)) rv.code = w.status;
    else rv.consumed = w.count;
    return rv;
}
#endif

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
