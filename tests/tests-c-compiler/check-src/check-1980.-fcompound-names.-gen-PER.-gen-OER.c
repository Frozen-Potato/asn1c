/*
 * Types which nest in themselves (1980-nested-encode-once-OK): through an
 * extension addition or an open type in OER, through a SET OF in ALIGNED PER.
 * The encoders encoded such a component twice at every level, so that the
 * innermost one was encoded 2^depth times. The calls of the innermost encoder
 * are counted here, and the octets, worked out by hand from X.696 and X.691,
 * are checked. An allocation or the output callback that fails must give
 * encoded == -1 and leave nothing allocated.
 */
#undef  NDEBUG
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Seq.h"
#include "Set.h"
#include "Cho.h"
#include "Open.h"
#include "Pairs.h"
#include "Pair.h"
#include "Big.h"

#define DEPTH 24

/* The n-th allocation fails. Only glibc is known to have these functions. */
static long alloc_count, alloc_fail_at;

#ifdef __GLIBC__
#define HAVE_FAILING_ALLOCATOR
extern void *__libc_malloc(size_t);
extern void *__libc_calloc(size_t, size_t);
extern void *__libc_realloc(void *, size_t);
/* AddressSanitizer's allocator, in whose place the functions below stand */
extern void *__interceptor_malloc(size_t) __attribute__((weak));
extern void *__interceptor_calloc(size_t, size_t) __attribute__((weak));
extern void *__interceptor_realloc(void *, size_t) __attribute__((weak));

static int
alloc_fails(void) {
    if(!alloc_fail_at || ++alloc_count != alloc_fail_at) return 0;
    errno = ENOMEM;
    return 1;
}

void *
malloc(size_t size) {
    if(alloc_fails()) return NULL;
    if(__interceptor_malloc) return __interceptor_malloc(size);
    return __libc_malloc(size);
}

void *
calloc(size_t nmemb, size_t size) {
    if(alloc_fails()) return NULL;
    if(__interceptor_calloc) return __interceptor_calloc(nmemb, size);
    return __libc_calloc(nmemb, size);
}

void *
realloc(void *ptr, size_t size) {
    if(alloc_fails()) return NULL;
    if(__interceptor_realloc) return __interceptor_realloc(ptr, size);
    return __libc_realloc(ptr, size);
}
#endif /* __GLIBC__ */

/* Count the calls of the encoder of Leaf, the innermost type */
static long leaf_calls;
static asn_TYPE_operation_t counting_op;
static asn_TYPE_operation_t *leaf_op;

static asn_enc_rval_t
count_oer(const asn_TYPE_descriptor_t *td, const asn_oer_constraints_t *ct,
          const void *sptr, asn_app_consume_bytes_f *cb, void *key) {
    leaf_calls++;
    return leaf_op->oer_encoder(td, ct, sptr, cb, key);
}

static asn_enc_rval_t
count_aper(const asn_TYPE_descriptor_t *td, const asn_per_constraints_t *ct,
           const void *sptr, asn_per_outp_t *po) {
    leaf_calls++;
    return leaf_op->aper_encoder(td, ct, sptr, po);
}

struct sink {
    unsigned char *buf;
    size_t len, size;
    long calls, fail_call;
};

static int
sink_cb(const void *data, size_t size, void *key) {
    struct sink *s = key;
    if(++s->calls == s->fail_call) return -1;
    assert(size <= s->size - s->len);
    if(size) memcpy(s->buf + s->len, data, size);
    s->len += size;
    return 0;
}

static unsigned char out[200000];

static size_t
encode(enum asn_transfer_syntax how, const asn_TYPE_descriptor_t *td,
       const void *value) {
    struct sink s = {out, 0, sizeof(out), 0, 0};
    asn_enc_rval_t er = asn_encode(0, how, td, value, sink_cb, &s);
    if(er.encoded < 0) {
        fprintf(stderr, "%s: encoding failed at %s\n", td->name,
                er.failed_type ? er.failed_type->name : "?");
    }
    assert(er.encoded == (ssize_t)s.len);
    return s.len;
}

/* Encode, compare with the octets, decode them, encode again */
static void
check_octets(enum asn_transfer_syntax how, const asn_TYPE_descriptor_t *td,
             const void *value, const void *expected, size_t size) {
    size_t len = encode(how, td, value);
    void *decoded = 0;
    asn_dec_rval_t rv;
    size_t i;

    if(len != size || memcmp(out, expected, size)) {
        fprintf(stderr, "%s:", td->name);
        for(i = 0; i < len && i < 40; i++) fprintf(stderr, " %02x", out[i]);
        fprintf(stderr, " (%zu octets, %zu expected)\n", len, size);
    }
    assert(len == size && !memcmp(out, expected, size));

    rv = asn_decode(0, how, td, &decoded, expected, size);
    assert(rv.code == RC_OK && rv.consumed == size);
    assert(encode(how, td, decoded) == size && !memcmp(out, expected, size));
    ASN_STRUCT_FREE(*td, decoded);
}

static Leaf_t *
new_leaf(void) {
    Leaf_t *leaf = calloc(1, sizeof(*leaf));
    assert(leaf);
    *leaf = 1;
    return leaf;
}

/* depth times a value nested in itself, the Leaf in the innermost */
static Seq_t *
make_seq(int depth) {
    Seq_t *st = calloc(1, sizeof(*st));
    assert(st);
    if(depth) st->n = make_seq(depth - 1);
    else st->l = new_leaf();
    return st;
}

static Set_t *
make_set(int depth) {
    Set_t *st = calloc(1, sizeof(*st));
    assert(st);
    if(depth) st->n = make_set(depth - 1);
    else st->l = new_leaf();
    return st;
}

static Cho_t *
make_cho(int depth) {
    Cho_t *st = calloc(1, sizeof(*st));
    assert(st);
    if(depth) {
        st->present = Cho_PR_n;
        st->choice.n = make_cho(depth - 1);
    } else {
        st->present = Cho_PR_l;
        st->choice.l = 1;
    }
    return st;
}

static Open_t *
make_open(int depth) {
    Open_t *st = calloc(1, sizeof(*st));
    assert(st);
    if(depth) {
        st->id = 2;
        st->v.present = Open__v_PR_Open;
        st->v.choice.Open = make_open(depth - 1);
    } else {
        st->id = 1;
        st->v.present = Open__v_PR_Leaf;
        st->v.choice.Leaf = 1;
    }
    return st;
}

static void
add_leaf(Pairs_t *st, long count) {
    while(count--) {
        Pair_t *pair = calloc(1, sizeof(*pair));
        assert(pair);
        pair->present = Pair_PR_l;
        pair->choice.l = 1;
        assert(ASN_SET_ADD(&st->list, pair) == 0);
    }
}

/* Each level: { l TRUE, n: the next level }; the innermost: { l TRUE } */
static Pairs_t *
make_pairs(int depth) {
    Pairs_t *st = calloc(1, sizeof(*st));
    assert(st);
    if(depth) {
        Pair_t *pair = calloc(1, sizeof(*pair));
        assert(pair);
        pair->present = Pair_PR_n;
        pair->choice.n = make_pairs(depth - 1);
        assert(ASN_SET_ADD(&st->list, pair) == 0);
    }
    add_leaf(st, 1);
    return st;
}

static void
nested_octets(void) {
    /*
     * X.696 16.2: the preamble is the extension bit (80). 16.4: the presence
     * bitmap of the additions is a length (02), the number of unused bits
     * (06) and the bits of l and n. 16.5, 30: each addition is a length and
     * the encoding of its value.
     */
    static const unsigned char seq2[] = {
        0x80, 0x02, 0x06, 0x40, 0x0b,
        0x80, 0x02, 0x06, 0x40, 0x06,
        0x80, 0x02, 0x06, 0x80, 0x01, 0xff};
    /* X.696 20: the tag; an extension alternative is in an open type */
    static const unsigned char cho3[] = {
        0x81, 0x06, 0x81, 0x04, 0x81, 0x02, 0x80, 0xff};
    /* id INTEGER: length, value; the open type: length, value */
    static const unsigned char open2[] = {
        0x01, 0x02, 0x07,
        0x01, 0x02, 0x04,
        0x01, 0x01, 0x01, 0xff};
    /*
     * X.691 22: a length, the components in the order of their encodings.
     * The index of the alternative is one bit: l TRUE is 01, and the length
     * of the SET OF inside n starts at the next octet.
     */
    static const unsigned char pairs0[] = {0x01, 0x40};
    static const unsigned char pairs1[] = {0x02, 0x60, 0x01, 0x40};
    static const unsigned char pairs2[] = {0x02, 0x60, 0x02, 0x60, 0x01, 0x40};
    Seq_t *seq = make_seq(2);
    Set_t *set = make_set(2);
    Cho_t *cho = make_cho(3);
    Open_t *open = make_open(2);
    int i;

    check_octets(ATS_CANONICAL_OER, &asn_DEF_Seq, seq, seq2, sizeof(seq2));
    check_octets(ATS_CANONICAL_OER, &asn_DEF_Set, set, seq2, sizeof(seq2));
    check_octets(ATS_CANONICAL_OER, &asn_DEF_Cho, cho, cho3, sizeof(cho3));
    check_octets(ATS_CANONICAL_OER, &asn_DEF_Open, open, open2, sizeof(open2));
    for(i = 0; i < 3; i++) {
        const unsigned char *expected = i == 0 ? pairs0 : i == 1 ? pairs1 : pairs2;
        size_t size = 2 + 2 * i;
        Pairs_t *pairs = make_pairs(i);
        check_octets(ATS_ALIGNED_BASIC_PER, &asn_DEF_Pairs, pairs, expected,
                     size);
        check_octets(ATS_ALIGNED_CANONICAL_PER, &asn_DEF_Pairs, pairs,
                     expected, size);
        ASN_STRUCT_FREE(asn_DEF_Pairs, pairs);
    }
    ASN_STRUCT_FREE(asn_DEF_Seq, seq);
    ASN_STRUCT_FREE(asn_DEF_Set, set);
    ASN_STRUCT_FREE(asn_DEF_Cho, cho);
    ASN_STRUCT_FREE(asn_DEF_Open, open);
}

/* The calls of the Leaf encoder while the value is encoded */
static long
count_calls(enum asn_transfer_syntax how, const asn_TYPE_descriptor_t *td,
            const void *value) {
    leaf_calls = 0;
    encode(how, td, value);
    fprintf(stderr, "%s at depth %d: %ld calls of the Leaf encoder\n",
            td->name, DEPTH, leaf_calls);
    return leaf_calls;
}

static void
nested_calls(void) {
    Seq_t *seq = make_seq(DEPTH);
    Set_t *set = make_set(DEPTH);
    Cho_t *cho = make_cho(DEPTH);
    Open_t *open = make_open(DEPTH);
    Pairs_t *pairs = make_pairs(DEPTH);

    leaf_op = asn_DEF_Leaf.op;
    counting_op = *leaf_op;
    counting_op.oer_encoder = count_oer;
    counting_op.aper_encoder = count_aper;
    asn_DEF_Leaf.op = &counting_op;

    /* One Leaf in the value: one call */
    assert(count_calls(ATS_CANONICAL_OER, &asn_DEF_Seq, seq) == 1);
    assert(count_calls(ATS_CANONICAL_OER, &asn_DEF_Set, set) == 1);
    assert(count_calls(ATS_CANONICAL_OER, &asn_DEF_Cho, cho) == 1);
    assert(count_calls(ATS_CANONICAL_OER, &asn_DEF_Open, open) == 1);
    /* One Leaf at each level */
    assert(count_calls(ATS_ALIGNED_BASIC_PER, &asn_DEF_Pairs, pairs)
           == DEPTH + 1);
    assert(count_calls(ATS_ALIGNED_CANONICAL_PER, &asn_DEF_Pairs, pairs)
           == DEPTH + 1);

    asn_DEF_Leaf.op = leaf_op;
    ASN_STRUCT_FREE(asn_DEF_Seq, seq);
    ASN_STRUCT_FREE(asn_DEF_Set, set);
    ASN_STRUCT_FREE(asn_DEF_Cho, cho);
    ASN_STRUCT_FREE(asn_DEF_Open, open);
    ASN_STRUCT_FREE(asn_DEF_Pairs, pairs);
}

/*
 * The contents of an open type with a length of one, two, three and four
 * octets (X.696 8.6): the OCTET STRING of n octets is its own length and n.
 */
static void
open_type_lengths(void) {
    static const struct {
        size_t n;
        const char *open;   /* The length of the open type */
        const char *octets; /* The length of the OCTET STRING */
    } cases[] = {
        {0, "\x01", "\x00"},
        {126, "\x7f", "\x7e"},
        {127, "\x81\x80", "\x7f"},
        {128, "\x81\x82", "\x81\x80"},
        {253, "\x81\xff", "\x81\xfd"},
        {254, "\x82\x01\x00", "\x81\xfe"},
        {65532, "\x82\xff\xff", "\x82\xff\xfc"},
        {65533, "\x83\x01\x00\x00", "\x82\xff\xfd"},
    };
    static unsigned char expected[70000];
    size_t i;

    for(i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        Big_t *big = calloc(1, sizeof(*big));
        /* X.696 16.2, 16.4: one addition, present */
        size_t len = 4, ol, sl;

        assert(big);
        big->o = calloc(1, sizeof(*big->o));
        assert(big->o);
        big->o->buf = calloc(1, cases[i].n + 1);
        assert(big->o->buf);
        big->o->size = cases[i].n;
        memset(big->o->buf, 'o', cases[i].n);

        memcpy(expected, "\x80\x02\x07\x80", len);
        ol = cases[i].open[0] & 0x80 ? 1 + (cases[i].open[0] & 0x7f) : 1;
        sl = cases[i].octets[0] & 0x80 ? 1 + (cases[i].octets[0] & 0x7f) : 1;
        memcpy(expected + len, cases[i].open, ol);
        len += ol;
        memcpy(expected + len, cases[i].octets, sl);
        len += sl;
        memset(expected + len, 'o', cases[i].n);
        len += cases[i].n;

        check_octets(ATS_CANONICAL_OER, &asn_DEF_Big, big, expected, len);
        ASN_STRUCT_FREE(asn_DEF_Big, big);
    }
}

/*
 * X.691 11.9.3.8: a SET OF of 16K components and more is written in
 * fragments. All l TRUE sort before n, whose SET OF of one l TRUE follows
 * at a bit offset in an octet.
 */
static void
fragments(void) {
    static unsigned char expected[20000];
    Pairs_t *st;
    size_t len;

    /* 16K components: C1, 4096 octets of 01 01 01 01, then 00 */
    st = calloc(1, sizeof(*st));
    assert(st);
    add_leaf(st, 16384);
    len = 0;
    expected[len++] = 0xc1;
    memset(expected + len, 0x55, 4096);
    len += 4096;
    expected[len++] = 0x00;
    check_octets(ATS_ALIGNED_CANONICAL_PER, &asn_DEF_Pairs, st, expected, len);
    ASN_STRUCT_FREE(asn_DEF_Pairs, st);

    /* 16K + 2: the rest is l TRUE, then n */
    st = make_pairs(1);
    add_leaf(st, 16384);
    len = 0;
    expected[len++] = 0xc1;
    memset(expected + len, 0x55, 4096);
    len += 4096;
    memcpy(expected + len, "\x02\x60\x01\x40", 4);
    len += 4;
    check_octets(ATS_ALIGNED_CANONICAL_PER, &asn_DEF_Pairs, st, expected, len);
    ASN_STRUCT_FREE(asn_DEF_Pairs, st);

    /* 64K components: C4, then 00 */
    st = calloc(1, sizeof(*st));
    assert(st);
    add_leaf(st, 65536);
    len = 0;
    expected[len++] = 0xc4;
    memset(expected + len, 0x55, 16384);
    len += 16384;
    expected[len++] = 0x00;
    check_octets(ATS_ALIGNED_CANONICAL_PER, &asn_DEF_Pairs, st, expected, len);
    ASN_STRUCT_FREE(asn_DEF_Pairs, st);
}

/*
 * Every n-th allocation and every n-th call of the output callback fails in
 * turn. A leak is seen by LeakSanitizer.
 */
static void
failures(enum asn_transfer_syntax how, const asn_TYPE_descriptor_t *td,
         const void *value) {
    long n;
    int what;

#ifdef HAVE_FAILING_ALLOCATOR
    for(what = 0; what < 2; what++) {
#else
    for(what = 1; what < 2; what++) {
#endif
        for(n = 1;; n++) {
            struct sink s = {out, 0, sizeof(out), 0, 0};
            asn_enc_rval_t er;

            if(what) s.fail_call = n;
            else alloc_fail_at = n, alloc_count = 0;
            er = asn_encode(0, how, td, value, sink_cb, &s);
            alloc_fail_at = 0;
            if(er.encoded >= 0) {
                assert((size_t)er.encoded == s.len);
                /* The failure was not reached */
                assert(what ? s.calls < n : alloc_count < n);
                break;
            }
            assert(er.failed_type && strlen(er.failed_type->name));
            assert(er.structure_ptr);
        }
    }
}

static void
all_failures(void) {
    Seq_t *seq = make_seq(3);
    Set_t *set = make_set(3);
    Cho_t *cho = make_cho(3);
    Open_t *open = make_open(3);
    Pairs_t *pairs = make_pairs(3);

    failures(ATS_CANONICAL_OER, &asn_DEF_Seq, seq);
    failures(ATS_CANONICAL_OER, &asn_DEF_Set, set);
    failures(ATS_CANONICAL_OER, &asn_DEF_Cho, cho);
    failures(ATS_CANONICAL_OER, &asn_DEF_Open, open);
    failures(ATS_ALIGNED_BASIC_PER, &asn_DEF_Pairs, pairs);
    failures(ATS_ALIGNED_CANONICAL_PER, &asn_DEF_Pairs, pairs);

    ASN_STRUCT_FREE(asn_DEF_Seq, seq);
    ASN_STRUCT_FREE(asn_DEF_Set, set);
    ASN_STRUCT_FREE(asn_DEF_Cho, cho);
    ASN_STRUCT_FREE(asn_DEF_Open, open);
    ASN_STRUCT_FREE(asn_DEF_Pairs, pairs);
}

int
main(void) {
    nested_octets();
    open_type_lengths();
    fragments();
    all_failures();
    nested_calls();
    return 0;
}
