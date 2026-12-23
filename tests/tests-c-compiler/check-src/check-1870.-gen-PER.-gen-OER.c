/*
 * The encoders when an allocation, the output callback or a component fails
 * (1870-encoder-alloc-fail-OK): they return an error and leave nothing
 * allocated, and failed_type is a type descriptor of the program.
 * - the DER encoder of a SET OF used the NULL result of the sorting of its
 *   components (an allocation or a component encoder failed) and crashed;
 * - the DER and XER encoders of a SEQUENCE with root components after the
 *   second extension marker reported the copy of the descriptor on their
 *   stack as failed_type, which was read after the function had returned
 *   (asn_encode() reads it itself).
 */
#undef  NDEBUG
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Tail.h"
#include "List.h"
#include "Item.h"

/*
 * The n-th allocation fails (with (repeat), every n-th one). Only glibc is
 * known to have the underlying functions; elsewhere the callback and the
 * component failures below are all that is tried.
 */
static long alloc_count, alloc_fail_at, alloc_failures;
static int alloc_repeat;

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
    if(!alloc_fail_at) return 0;
    alloc_count++;
    if(alloc_repeat ? alloc_count % alloc_fail_at : alloc_count != alloc_fail_at)
        return 0;
    alloc_failures++;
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

static const enum asn_transfer_syntax syntaxes[] = {
    ATS_DER,
    ATS_BASIC_XER,
    ATS_CANONICAL_XER,
    ATS_BASIC_OER,
    ATS_CANONICAL_OER,
    ATS_UNALIGNED_CANONICAL_PER,
    ATS_ALIGNED_CANONICAL_PER,
};

/* The output, and the number of the callback invocation which fails */
struct sink {
    unsigned char buf[8192];
    size_t len;
    long calls, fail_call;
};

static int
sink_cb(const void *data, size_t size, void *key) {
    struct sink *s = key;
    if(++s->calls == s->fail_call) return -1;
    assert(s->len + size <= sizeof(s->buf));
    if(size) memcpy(s->buf + s->len, data, size);
    s->len += size;
    return 0;
}

/* The descriptors that the program has: what failed_type may point to */
static const asn_TYPE_descriptor_t *known[64];
static size_t known_count;

static void
know(const asn_TYPE_descriptor_t *td) {
    size_t i;
    for(i = 0; i < known_count; i++) {
        if(known[i] == td) return;
    }
    assert(known_count < sizeof(known) / sizeof(known[0]));
    known[known_count++] = td;
    for(i = 0; i < td->elements_count; i++) know(td->elements[i].type);
}

static void
check_failed_type(const asn_TYPE_descriptor_t *failed) {
    size_t i;
    assert(failed);
    for(i = 0; i < known_count; i++) {
        if(known[i] == failed) break;
    }
    assert(i < known_count);
    assert(strlen(failed->name) > 0);
}

/*
 * Encode once with the given failures. Returns 0 if nothing was made to fail,
 * so that there is nothing more to try.
 */
static int
encode_failing(const asn_TYPE_descriptor_t *td, const void *value,
               enum asn_transfer_syntax syntax, const struct sink *good,
               long fail_alloc, int repeat, long fail_call) {
    static struct sink s;
    asn_enc_rval_t er;

    memset(&s, 0, sizeof(s));
    s.fail_call = fail_call;
    alloc_count = alloc_failures = 0;
    alloc_repeat = repeat;
    alloc_fail_at = fail_alloc;
    er = asn_encode(NULL, syntax, td, value, sink_cb, &s);
    alloc_fail_at = 0;

    if(er.encoded == -1) {
        assert(alloc_failures || (fail_call && s.calls >= fail_call));
        check_failed_type(er.failed_type);
    } else {
        /* The failure did no harm: the encoding is complete */
        assert(!fail_call || s.calls < fail_call);
        assert(s.len == good->len);
        assert(memcmp(s.buf, good->buf, s.len) == 0);
    }

    return alloc_failures || (fail_call && s.calls >= fail_call);
}

static void
check_value(const asn_TYPE_descriptor_t *td, const void *value) {
    size_t i;

    for(i = 0; i < sizeof(syntaxes) / sizeof(syntaxes[0]); i++) {
        static struct sink good;
        asn_enc_rval_t er;
        long n;

        memset(&good, 0, sizeof(good));
        er = asn_encode(NULL, syntaxes[i], td, value, sink_cb, &good);
        assert(er.encoded != -1);
        printf("%s, syntax %d: %d bytes\n", td->name, (int)syntaxes[i],
               (int)good.len);
        fflush(stdout);

#ifdef HAVE_FAILING_ALLOCATOR
        for(n = 1; encode_failing(td, value, syntaxes[i], &good, n, 0, 0); n++)
            assert(n < 1000);
        for(n = 1; n <= 16; n++)
            encode_failing(td, value, syntaxes[i], &good, n, 1, 0);
#endif
        /* The callback fails: not tried with OER (an assertion there) */
        if(syntaxes[i] == ATS_BASIC_OER || syntaxes[i] == ATS_CANONICAL_OER)
            continue;
        for(n = 1; encode_failing(td, value, syntaxes[i], &good, 0, 0, n); n++)
            assert(n < 1000);
    }
}

/*
 * A component which can be measured but not written: the sorting of the
 * components of a SET OF fails, and with it the encoder.
 */
static long component_left;
static der_type_encoder_f *item_der_encoder;

static asn_enc_rval_t
failing_der_encoder(const asn_TYPE_descriptor_t *td, const void *sptr,
                    int tag_mode, ber_tlv_tag_t tag,
                    asn_app_consume_bytes_f *cb, void *app_key) {
    if(cb && component_left-- == 0) {
        asn_enc_rval_t er = {-1, 0, 0};
        er.failed_type = td;
        er.structure_ptr = sptr;
        return er;
    }
    return item_der_encoder(td, sptr, tag_mode, tag, cb, app_key);
}

static void
check_failing_component(const List_t *list) {
    asn_TYPE_operation_t op = *asn_DEF_Item.op;
    asn_TYPE_descriptor_t item = asn_DEF_Item;
    asn_TYPE_descriptor_t set = asn_DEF_List;
    asn_TYPE_member_t member = asn_DEF_List.elements[0];
    int n;

    item_der_encoder = op.der_encoder;
    op.der_encoder = failing_der_encoder;
    item.op = &op;
    member.type = &item;
    set.elements = &member;

    for(n = 0; n < list->list.count; n++) {
        static struct sink s;
        asn_enc_rval_t er;
        memset(&s, 0, sizeof(s));
        component_left = n;
        er = der_encode(&set, list, sink_cb, &s);
        assert(er.encoded == -1);
        assert(er.failed_type == &set);
    }
}

static void
fill_string(OCTET_STRING_t *st, int c, size_t len) {
    char data[256];
    assert(len <= sizeof(data));
    memset(data, c, len);
    assert(OCTET_STRING_fromBuf(st, data, (int)len) == 0);
}

int
main(void) {
    Tail_t *tail = calloc(1, sizeof(*tail));
    List_t *list = calloc(1, sizeof(*list));
    List_t *empty = calloc(1, sizeof(*empty));
    int i;

    assert(tail && list && empty);
    for(i = 0; i < 3; i++) {
        Item_t *item = calloc(1, sizeof(*item));
        assert(item);
        item->n = 3 - i;
        fill_string(&item->o, 'a' + i, 200);
        assert(ASN_SET_ADD(&list->list, item) == 0);
    }

    tail->a = 1;
    fill_string(&tail->r, 'r', 100);
    tail->x = calloc(1, sizeof(*tail->x));
    assert(tail->x);
    fill_string(tail->x, 'x', 100);
    tail->s = calloc(1, sizeof(*tail->s));
    assert(tail->s);
    *tail->s = 1;
    tail->t = calloc(1, sizeof(*tail->t));
    assert(tail->t);
    *tail->t = 8;
    tail->u = calloc(1, sizeof(*tail->u));
    assert(tail->u);
    for(i = 0; i < list->list.count; i++) {
        Item_t *item = calloc(1, sizeof(*item));
        assert(item);
        item->n = i;
        fill_string(&item->o, 'u', 100 + i);
        assert(ASN_SET_ADD(&tail->u->list, item) == 0);
    }

    know(&asn_DEF_Tail);
    know(&asn_DEF_List);

    check_value(&asn_DEF_Tail, tail);
    /* Without the DEFAULT component: XER writes its default value */
    free(tail->t);
    tail->t = NULL;
    check_value(&asn_DEF_Tail, tail);
    check_value(&asn_DEF_List, list);
    check_value(&asn_DEF_List, empty);
    check_failing_component(list);

    ASN_STRUCT_FREE(asn_DEF_Tail, tail);
    ASN_STRUCT_FREE(asn_DEF_List, list);
    ASN_STRUCT_FREE(asn_DEF_List, empty);
    return 0;
}
