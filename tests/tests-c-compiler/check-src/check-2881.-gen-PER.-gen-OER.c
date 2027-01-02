#undef	NDEBUG
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <Tree.h>
#include <Mid.h>
#include <Others.h>

/*
 * The DER encoder keeps the lengths of the constructed values (X.690 8.1.3)
 * of its first pass for the second one. Nested values of every constructed
 * type, own encoders in the middle and failures.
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

/* Every constructed length covers its components exactly */
static void
check_tlv(const uint8_t *p, size_t size) {
    while(size) {
        ber_tlv_tag_t tag;
        ber_tlv_len_t len;
        int constr = p[0] & 0x20;
        ssize_t t = ber_fetch_tag(p, size, &tag);
        ssize_t l;
        assert(t > 0);
        l = ber_fetch_length(constr, p + t, size - t, &len);
        assert(l > 0 && len >= 0 && (size_t)len <= size - t - l);
        if(constr) check_tlv(p + t + l, len);
        p += t + l + len;
        size -= t + l + len;
    }
}

/* A value with every constructed type, depth levels of it */
static Tree_t *
make(int depth, int wide) {
    Tree_t *t = calloc(1, sizeof(*t));
    int i;

    assert(t);
    t->v = depth * 1000;
    if(depth == 0) return t;
    t->pick = calloc(1, sizeof(*t->pick));
    switch(depth % 3) {
    case 0:
        t->pick->present = Pick_PR_tree;
        t->pick->choice.tree = make(0, 0);
        break;
    case 1:
        t->pick->present = Pick_PR_number;
        t->pick->choice.number = depth;
        break;
    default:
        t->pick->present = Pick_PR_other;
        t->pick->choice.other = calloc(1, sizeof(*t->pick->choice.other));
        t->pick->choice.other->present = Other_PR_flag;
        t->pick->choice.other->choice.flag = 1;
        break;
    }
    for(i = 0; i < wide; i++)
        assert(ASN_SEQUENCE_ADD(&t->list, make(0, 0)) == 0);
    t->bag = calloc(1, sizeof(*t->bag));
    /* two elements, the second one sorts first */
    assert(ASN_SET_ADD(&t->bag->many, make(depth - 1, wide)) == 0);
    assert(ASN_SET_ADD(&t->bag->many, make(0, 0)) == 0);
    t->bag->mid = calloc(1, sizeof(*t->bag->mid));
    t->bag->mid->tree = make(0, 0);
    t->bag->mid->n = depth;
    return t;
}

static void
encode(const Tree_t *t, struct sink *s) {
    asn_enc_rval_t er;
    Tree_t *back = 0;
    asn_dec_rval_t rv;

    memset(s, 0, sizeof(*s));
    s->fail_at = -1;
    er = der_encode(&asn_DEF_Tree, t, sink_cb, s);
    assert(er.encoded == (ssize_t)s->size);
    check_tlv(s->buf, s->size);
    er = der_encode(&asn_DEF_Tree, t, 0, 0);
    assert(er.encoded == (ssize_t)s->size);
    rv = ber_decode(0, &asn_DEF_Tree, (void **)&back, s->buf, s->size);
    assert(rv.code == RC_OK && rv.consumed == s->size);
    assert(asn_DEF_Tree.op->compare_struct(&asn_DEF_Tree, t, back) == 0);
    ASN_STRUCT_FREE(asn_DEF_Tree, back);
}

/*
 * Own encoders of Mid. Each is given what it was given without kept lengths:
 * the callback and key of the application, those of the buffer of a SET OF
 * element, or 0 when only the size is asked for; never those of the passes.
 */
static struct sink *app_key_expected;
static int own_calls;

static void
own_arguments(asn_app_consume_bytes_f *cb, void *app_key) {
    own_calls++;
    assert(cb != asn__der_pass_cb);
    if(cb == sink_cb)
        assert(app_key == app_key_expected);
    else if(!cb)
        assert(app_key == 0);
}

static asn_enc_rval_t
own_passes_on(const asn_TYPE_descriptor_t *td, const void *sptr, int tag_mode,
              ber_tlv_tag_t tag, asn_app_consume_bytes_f *cb, void *app_key) {
    own_arguments(cb, app_key);
    return SEQUENCE_encode_der(td, sptr, tag_mode, tag, cb, app_key);
}

static asn_enc_rval_t
own_sizes_first(const asn_TYPE_descriptor_t *td, const void *sptr,
                int tag_mode, ber_tlv_tag_t tag, asn_app_consume_bytes_f *cb,
                void *app_key) {
    asn_enc_rval_t size;

    own_arguments(cb, app_key);
    size = SEQUENCE_encode_der(td, sptr, tag_mode, tag, 0, 0);
    if(cb && size.encoded >= 0) {
        asn_enc_rval_t er =
            SEQUENCE_encode_der(td, sptr, tag_mode, tag, cb, app_key);
        assert(er.encoded == size.encoded);
    }
    return size;
}

static void
check_own_encoders(const Tree_t *t) {
    static struct sink plain, own;
    der_type_encoder_f *encoders[] = {own_passes_on, own_sizes_first, 0};
    asn_TYPE_operation_t *op = asn_DEF_Mid.op;
    asn_TYPE_operation_t copy;
    size_t i;

    encode(t, &plain);
    for(i = 0; i < sizeof(encoders) / sizeof(encoders[0]); i++) {
        copy = *op;
        if(encoders[i])
            copy.der_encoder = encoders[i];
        else /* a table which leaves the new field out */
            copy.der_lengths_encoder = 0;
        asn_DEF_Mid.op = &copy;
        app_key_expected = &own;
        own_calls = 0;
        memset(&own, 0, sizeof(own));
        own.fail_at = -1;
        assert(der_encode(&asn_DEF_Tree, t, sink_cb, &own).encoded
               == (ssize_t)plain.size);
        assert(own.size == plain.size && own.calls == plain.calls);
        assert(memcmp(own.buf, plain.buf, own.size) == 0);
        assert(!encoders[i] || own_calls > 0);
        asn_DEF_Mid.op = op;
    }
}

/* The n-th call of the callback fails: so does the encoder */
static void
check_failing_callback(const Tree_t *t, int calls) {
    static struct sink s;
    int n;

    for(n = 0; n < calls; n += n < 40 ? 1 : 7) {
        memset(&s, 0, sizeof(s));
        s.fail_at = n;
        assert(der_encode(&asn_DEF_Tree, t, sink_cb, &s).encoded == -1);
        assert(s.calls == n + 1);
    }
}

/* A CHOICE without a value, deep inside: nothing is written */
static void
check_failing_value(Tree_t *t) {
    static struct sink s;
    Tree_t *deep = t->bag->many.list.array[0]->bag->many.list.array[0];
    Pick_PR present = deep->pick->present;
    asn_enc_rval_t er;

    deep->pick->present = Pick_PR_NOTHING;
    memset(&s, 0, sizeof(s));
    s.fail_at = -1;
    er = der_encode(&asn_DEF_Tree, t, sink_cb, &s);
    assert(er.encoded == -1 && er.failed_type && s.size == 0);
    deep->pick->present = present;
}

/* The remaining constructed types, as random values */
static void
check_others(void) {
    static struct sink s;
    int seed, values = 0;

    for(seed = 0; seed < 200; seed++) {
        void *v = 0;
        asn_enc_rval_t er;
        srand(seed);
        if(asn_random_fill(&asn_DEF_Others, &v, 64) == 0) {
            memset(&s, 0, sizeof(s));
            s.fail_at = -1;
            er = der_encode(&asn_DEF_Others, v, sink_cb, &s);
            if(er.encoded >= 0) {
                assert(er.encoded == (ssize_t)s.size);
                assert(der_encode(&asn_DEF_Others, v, 0, 0).encoded
                       == er.encoded);
                check_tlv(s.buf, s.size);
                values++;
            }
        }
        ASN_STRUCT_FREE(asn_DEF_Others, v);
    }
    assert(values > 50);
}

int
main(void) {
    static struct sink s;
    int depth;
    Tree_t *t;

    for(depth = 0; depth < 12; depth++) {
        t = make(depth, depth % 3);
        encode(t, &s);
        ASN_STRUCT_FREE(asn_DEF_Tree, t);
    }

    t = make(5, 20);
    encode(t, &s);
    check_failing_callback(t, s.calls);
    check_own_encoders(t);
    check_failing_value(t);
    ASN_STRUCT_FREE(asn_DEF_Tree, t);
    check_others();

    return 0;
}
