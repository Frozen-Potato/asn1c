#undef	NDEBUG
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <assert.h>

#include <Chain.h>
#include <Node.h>

/*
 * A SET OF with one element is encoded where it belongs. Open types which
 * alternate with SET OFs of two elements, each of them sorted in a buffer,
 * are encoded in a time which does not double at every level.
 */
struct sink {
    uint8_t buf[65536];
    size_t size;
    int calls;
    int fail_at;
};

static int
sink_cb(const void *data, size_t size, void *key) {
    struct sink *s = key;
    if(s->calls++ == s->fail_at) return -1;
    assert(s->size + size <= sizeof(s->buf));
    if(size) memcpy(s->buf + s->size, data, size);
    s->size += size;
    return 0;
}

/* count elements in the SET OF at each level, and an open type in it */
static Chain_t *
make(int depth, int count, size_t text) {
    Chain_t *t = calloc(1, sizeof(*t));
    int i;

    assert(t);
    t->text.buf = calloc(1, text + 1);
    t->text.size = text;
    memset(t->text.buf, 'a' + depth % 26, text);
    if(depth == 0) return t;
    for(i = 0; i < count; i++)
        assert(ASN_SET_ADD(&t->set, make(i ? 0 : depth - 1, count, text)) == 0);
    t->next = make(0, count, text);
    t->pick = calloc(1, sizeof(*t->pick));
    if(depth % 3 == 0) {
        t->pick->present = Pick_PR_chain;
        t->pick->choice.chain = make(depth - 1 > 2 ? 2 : depth - 1, 1, text);
    } else if(depth % 3 == 1) {
        BIT_STRING_t *b = calloc(1, sizeof(*b));
        t->pick->present = Pick_PR_bits;
        b->buf = calloc(1, 1);
        b->buf[0] = 0xa0;
        b->size = 1;
        b->bits_unused = 5;
        assert(ASN_SET_ADD(&t->pick->choice.bits, b) == 0);
    } else {
        t->pick->present = Pick_PR_none;
        assert(ASN_SET_ADD(&t->pick->choice.none, calloc(1, sizeof(NULL_t)))
               == 0);
    }
    return t;
}

static const enum asn_transfer_syntax syntax[] = {
    ATS_DER, ATS_CANONICAL_OER, ATS_UNALIGNED_CANONICAL_PER,
    ATS_ALIGNED_CANONICAL_PER, ATS_CANONICAL_XER};

static void
check(const Chain_t *t) {
    static struct sink s;
    size_t i;

    for(i = 0; i < sizeof(syntax) / sizeof(syntax[0]); i++) {
        Chain_t *back = 0;
        asn_enc_rval_t er;
        asn_dec_rval_t rv;
        int calls, n;

        memset(&s, 0, sizeof(s));
        s.fail_at = -1;
        er = asn_encode(0, syntax[i], &asn_DEF_Chain, t, sink_cb, &s);
        assert(er.encoded == (ssize_t)s.size);
        calls = s.calls;
        rv = asn_decode(0, syntax[i], &asn_DEF_Chain, (void **)&back, s.buf,
                        s.size);
        assert(rv.code == RC_OK && rv.consumed == s.size);
        assert(asn_DEF_Chain.op->compare_struct(&asn_DEF_Chain, t, back) == 0);
        ASN_STRUCT_FREE(asn_DEF_Chain, back);

        /* the n-th call of the callback fails: so does the encoder */
        for(n = 0; n < calls; n += n < 30 ? 1 : 11) {
            memset(&s, 0, sizeof(s));
            s.fail_at = n;
            er = asn_encode(0, syntax[i], &asn_DEF_Chain, t, sink_cb, &s);
            assert(er.encoded == -1);
        }
    }
}

/* depth levels of a SET OF of two elements, each level in an open type */
static Node_t *
make_node(int depth) {
    Node_t *t = calloc(1, sizeof(*t));

    assert(t);
    t->v = depth;
    if(depth) {
        t->kids = calloc(1, sizeof(*t->kids));
        assert(ASN_SET_ADD(&t->kids->list, make_node(depth - 1)) == 0);
        assert(ASN_SET_ADD(&t->kids->list, make_node(0)) == 0);
    }
    return t;
}

/* Twice the work at every level would not end: the time is looked at often */
static void
check_alternating(void) {
    static const enum asn_transfer_syntax how[] = {ATS_CANONICAL_OER, ATS_DER};
    static struct sink s;
    clock_t start = clock();
    size_t i;
    int depth;

    for(depth = 4; depth <= 60; depth += 4) {
        Node_t *t = make_node(depth);
        for(i = 0; i < sizeof(how) / sizeof(how[0]); i++) {
            asn_enc_rval_t er;
            memset(&s, 0, sizeof(s));
            s.fail_at = -1;
            er = asn_encode(0, how[i], &asn_DEF_Node, t, sink_cb, &s);
            assert(er.encoded == (ssize_t)s.size && s.size > (size_t)depth);
            assert(clock() - start < 20 * CLOCKS_PER_SEC);
        }
        ASN_STRUCT_FREE(asn_DEF_Node, t);
    }
}

int
main(void) {
    static const size_t text[] = {0, 1, 100, 300};
    size_t i;
    int depth, count;

    for(i = 0; i < sizeof(text) / sizeof(text[0]); i++)
        for(count = 1; count <= 2; count++)
            for(depth = 0; depth < 8; depth += 1 + (i > 1)) {
                Chain_t *t = make(depth, count, text[i]);
                check(t);
                ASN_STRUCT_FREE(asn_DEF_Chain, t);
            }

    check_alternating();

    return 0;
}
