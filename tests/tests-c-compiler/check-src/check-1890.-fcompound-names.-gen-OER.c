/*
 * OER SEQUENCE encoder and an output callback that fails
 * (1890-oer-failing-output-OK). The callback fails at its n-th call, for
 * every n until the encoder succeeds without reaching it. Every failing n
 * must give encoded == -1: no abort and no success with octets missing.
 * The expected octets are worked out from X.696 (16: SEQUENCE, 16.4: the
 * extension addition presence bitmap, 8.6: length determinant).
 */
#undef  NDEBUG
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "Ext.h"
#include "Opt.h"
#include "Nested.h"
#include "Wrap.h"
#include "List.h"
#include "Pick.h"
#include "Frame.h"
#include "Many.h"
#include "Wide.h"
#include "Adds1008.h"
#include "Adds1009.h"

struct sink {
    unsigned char buf[4096];
    size_t len;
    int calls;
    int fail_at;    /* 0: never */
};

static int
sink_cb(const void *data, size_t size, void *key) {
    struct sink *s = key;

    s->calls++;
    if(s->calls == s->fail_at) return -1;
    assert(size <= sizeof(s->buf) - s->len);
    if(size) memcpy(s->buf + s->len, data, size);
    s->len += size;
    return 0;
}

/*
 * (direct) calls oer_encode(), otherwise asn_encode(), which has its own
 * record of a failed callback.
 */
static void
fail_every_call(const asn_TYPE_descriptor_t *td, const void *value,
                enum asn_transfer_syntax syntax, int direct,
                const unsigned char *want, size_t want_len) {
    static struct sink s;
    int n;

    for(n = 1;; n++) {
        asn_enc_rval_t er;

        s.len = 0;
        s.calls = 0;
        s.fail_at = n;
        errno = 0;
        if(direct) {
            er = oer_encode(td, value, sink_cb, &s);
        } else {
            er = asn_encode(0, syntax, td, value, sink_cb, &s);
        }
        if(s.calls < n) {
            /* The callback did not get as far as its failing call */
            assert(er.encoded == (ssize_t)want_len);
            assert(s.len == want_len);
            assert(memcmp(s.buf, want, want_len) == 0);
            break;
        }
        if(er.encoded != -1) {
            fprintf(stderr,
                    "%s: callback failed at call %d, encoded=%ld, "
                    "%ld of %ld octets written\n",
                    td->name, n, (long)er.encoded, (long)s.len,
                    (long)want_len);
            assert(er.encoded == -1);
        }
        if(!direct) assert(errno == EIO);
    }
}

/*
 * The decoder reads the expected octets, also when it gets them one more
 * octet at a time, and the value encodes to the same octets again.
 */
static void
decode_back(const asn_TYPE_descriptor_t *td, const unsigned char *want,
            size_t want_len) {
    static struct sink s;
    void *st = 0;
    asn_dec_rval_t rval = {RC_WMORE, 0};
    asn_enc_rval_t er;
    size_t used = 0;
    size_t avail;

    for(avail = 1; avail <= want_len; avail++) {
        rval = oer_decode(0, td, &st, want + used, avail - used);
        used += rval.consumed;
        if(rval.code != RC_WMORE) break;
    }
    assert(rval.code == RC_OK);
    assert(used == want_len);

    s.len = 0;
    s.calls = 0;
    s.fail_at = 0;
    er = oer_encode(td, st, sink_cb, &s);
    assert(er.encoded == (ssize_t)want_len);
    assert(s.len == want_len);
    assert(memcmp(s.buf, want, want_len) == 0);
    ASN_STRUCT_FREE(*td, st);
}

static void
check(const asn_TYPE_descriptor_t *td, const void *value,
      const void *want, size_t want_len) {
    fprintf(stderr, "%s, %d octets\n", td->name, (int)want_len);
    fail_every_call(td, value, ATS_BASIC_OER, 1, want, want_len);
    fail_every_call(td, value, ATS_BASIC_OER, 0, want, want_len);
    fail_every_call(td, value, ATS_CANONICAL_OER, 0, want, want_len);
    decode_back(td, want, want_len);
}

#define CHECK(type, value, octets) \
    check(&asn_DEF_##type, value, octets, sizeof(octets) - 1)

static asn_int_t three = 3, five = 5, eight = 8, nine = 9;
static BOOLEAN_t yes = 1, no = 0;
static uint8_t hi_buf[] = "hi";

static void
check_small_types(void) {
    OCTET_STRING_t hi;
    Ext_t plain, full, only_b, only_c;
    Opt_t opt, opt_default;
    Nested_t nested, nested_short;
    Wrap_t wrap, wrap_plain;
    Ext_t *items[2];
    List_t list;
    Pick_t pick_opt, pick_ext;
    Frame_t frame_ext, frame_opt;
    Many_t many;

    memset(&hi, 0, sizeof(hi));
    hi.buf = hi_buf;
    hi.size = 2;

    /* preamble (extension bit), a; presence bitmap; open types */
    memset(&plain, 0, sizeof(plain));
    plain.a = 7;
    CHECK(Ext, &plain, "\x00\x07");
    only_b = plain;
    only_b.b = &nine;
    CHECK(Ext, &only_b, "\x80\x07\x02\x06\x80\x01\x09");
    only_c = plain;
    only_c.c = &hi;
    CHECK(Ext, &only_c, "\x80\x07\x02\x06\x40\x03\x02hi");
    full = only_b;
    full.c = &hi;
    CHECK(Ext, &full, "\x80\x07\x02\x06\xc0\x01\x09\x03\x02hi");

    /* no extension marker: the preamble has the OPTIONAL and DEFAULT bits */
    memset(&opt, 0, sizeof(opt));
    opt.a = &three;
    opt.b = &eight;
    opt.c = 0xff;
    CHECK(Opt, &opt, "\xc0\x03\x08\xff");
    memset(&opt_default, 0, sizeof(opt_default));
    opt_default.b = &five;
    opt_default.c = 0xff;
    CHECK(Opt, &opt_default, "\x00\xff");

    memset(&nested, 0, sizeof(nested));
    nested.o = opt;
    nested.e = &full;
    CHECK(Nested, &nested,
          "\x80" "\xc0\x03\x08\xff"
          "\x80\x07\x02\x06\xc0\x01\x09\x03\x02hi" "\x00");
    memset(&nested_short, 0, sizeof(nested_short));
    nested_short.o = opt_default;
    CHECK(Nested, &nested_short, "\x00" "\x00\xff" "\x00");

    /* a SEQUENCE with additions as an addition (open type) */
    memset(&wrap_plain, 0, sizeof(wrap_plain));
    wrap_plain.x = 0xff;
    CHECK(Wrap, &wrap_plain, "\x00\xff");
    wrap = wrap_plain;
    wrap.y = &only_b;
    CHECK(Wrap, &wrap,
          "\x80\xff\x02\x06\x80" "\x07\x80\x07\x02\x06\x80\x01\x09");

    /* SEQUENCE OF: quantity field, then the two values */
    items[0] = &plain;
    items[1] = &only_b;
    memset(&list, 0, sizeof(list));
    list.list.array = items;
    list.list.count = 2;
    list.list.size = 2;
    CHECK(List, &list,
          "\x01\x02" "\x00\x07" "\x80\x07\x02\x06\x80\x01\x09");

    /* CHOICE: tag, then the value; an addition is an open type */
    memset(&pick_opt, 0, sizeof(pick_opt));
    pick_opt.present = Pick_PR_o;
    pick_opt.choice.o = opt_default;
    CHECK(Pick, &pick_opt, "\x80" "\x00\xff");
    memset(&pick_ext, 0, sizeof(pick_ext));
    pick_ext.present = Pick_PR_e;
    pick_ext.choice.e = only_b;
    CHECK(Pick, &pick_ext, "\x81" "\x07\x80\x07\x02\x06\x80\x01\x09");

    /* open type: id, length, value */
    memset(&frame_ext, 0, sizeof(frame_ext));
    frame_ext.id = 1;
    frame_ext.val.present = Frame__val_PR_Ext;
    frame_ext.val.choice.Ext = only_b;
    CHECK(Frame, &frame_ext, "\x01" "\x07\x80\x07\x02\x06\x80\x01\x09");
    memset(&frame_opt, 0, sizeof(frame_opt));
    frame_opt.id = 2;
    frame_opt.val.present = Frame__val_PR_Opt;
    frame_opt.val.choice.Opt = opt;
    CHECK(Frame, &frame_opt, "\x02" "\x04\xc0\x03\x08\xff");

    /* ten OPTIONAL: m1, m9 and m10 are present */
    memset(&many, 0, sizeof(many));
    many.m1 = &yes;
    many.m9 = &yes;
    many.m10 = &no;
    CHECK(Many, &many, "\x80\xc0\xff\xff\x00");
}

/* Set the pointer of the member number (edx) of a SEQUENCE to TRUE */
static void
set_member(const asn_TYPE_descriptor_t *td, void *value, size_t edx) {
    void **ptr =
        (void **)((char *)value + td->elements[edx].memb_offset);
    *ptr = &yes;
}

/*
 * 300 OPTIONAL: the presence bitmap (38 octets) does not fit the encoder's
 * output buffer, so a part of it is written before the rest is ready.
 */
static void
check_wide(void) {
    static const size_t present[] = {1, 256, 257, 300};
    unsigned char want[38 + 4];
    Wide_t wide;
    size_t i;

    memset(&wide, 0, sizeof(wide));
    memset(want, 0, sizeof(want));
    for(i = 0; i < 4; i++) {
        size_t bit = present[i] - 1;
        set_member(&asn_DEF_Wide, &wide, bit);
        want[bit / 8] |= 0x80 >> (bit % 8);
        want[38 + i] = 0xff;
    }
    check(&asn_DEF_Wide, &wide, want, sizeof(want));
}

/*
 * A SEQUENCE with a BOOLEAN root component and (additions) BOOLEAN
 * extension additions, of which those from (first) on are present.
 * (length) is the length determinant of the presence bitmap.
 */
static void
check_additions(const asn_TYPE_descriptor_t *td, void *value,
                size_t additions, size_t first, const char *length,
                size_t length_len) {
    static unsigned char want[2500];
    size_t bitmap_len = (additions + 7) / 8;
    size_t len = 0;
    size_t i;

    want[len++] = 0x80;         /* preamble: additions are present */
    want[len++] = 0xff;         /* the root component */
    memcpy(want + len, length, length_len);
    len += length_len;
    want[len++] = bitmap_len * 8 - additions;   /* unused bits */
    memset(want + len, 0, bitmap_len);
    for(i = first; i <= additions; i++) {
        size_t bit = i - 1;
        set_member(td, value, i);       /* member 0 is the root one */
        want[len + bit / 8] |= 0x80 >> (bit % 8);
    }
    len += bitmap_len;
    for(i = first; i <= additions; i++) {
        want[len++] = 0x01;     /* open type: one octet, TRUE */
        want[len++] = 0xff;
    }
    check(td, value, want, len);
}

static void
check_many_additions(void) {
    static Adds1008_t a8;
    static Adds1009_t a9;

    a8.r = 0xff;
    a9.r = 0xff;
    CHECK(Adds1008, &a8, "\x00\xff");
    CHECK(Adds1009, &a9, "\x00\xff");
    /* 1 + 126 = 127: the last length of one octet */
    check_additions(&asn_DEF_Adds1008, &a8, 1008, 1008, "\x7f", 1);
    check_additions(&asn_DEF_Adds1008, &a8, 1008, 1, "\x7f", 1);
    /* 1 + 127 = 128: the long form */
    check_additions(&asn_DEF_Adds1009, &a9, 1009, 1009, "\x81\x80", 2);
    check_additions(&asn_DEF_Adds1009, &a9, 1009, 1, "\x81\x80", 2);
}

int
main(void) {
    check_small_types();
    check_wide();
    check_many_additions();
    return 0;
}
