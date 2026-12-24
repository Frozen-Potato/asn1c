/*
 * Every allocation which the PER and OER decoders make is failed in turn
 * (2050-failing-allocation-decoding-OK): decoding fails and, once the
 * structure is freed, nothing is left allocated. The SET decoder of PER left
 * the open types which it had set aside when a default value could not be
 * built.
 */
#undef  NDEBUG
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Q.h"
#include "S.h"

/* The n-th allocation fails. Only glibc is known to have these functions. */
static long alloc_count, alloc_fail_at;
static long alloc_live;    /* Blocks allocated and not freed */

#ifdef __GLIBC__
extern void *__libc_malloc(size_t);
extern void *__libc_calloc(size_t, size_t);
extern void *__libc_realloc(void *, size_t);
extern void __libc_free(void *);
/* AddressSanitizer's allocator, in whose place the functions below stand */
extern void *__interceptor_malloc(size_t) __attribute__((weak));
extern void *__interceptor_calloc(size_t, size_t) __attribute__((weak));
extern void *__interceptor_realloc(void *, size_t) __attribute__((weak));
extern void __interceptor_free(void *) __attribute__((weak));

static int
alloc_fails(void) {
    if(!alloc_fail_at || ++alloc_count != alloc_fail_at) return 0;
    errno = ENOMEM;
    return 1;
}

void *
malloc(size_t size) {
    if(alloc_fails()) return NULL;
    alloc_live++;
    if(__interceptor_malloc) return __interceptor_malloc(size);
    return __libc_malloc(size);
}

void *
calloc(size_t nmemb, size_t size) {
    if(alloc_fails()) return NULL;
    alloc_live++;
    if(__interceptor_calloc) return __interceptor_calloc(nmemb, size);
    return __libc_calloc(nmemb, size);
}

void *
realloc(void *ptr, size_t size) {
    if(alloc_fails()) return NULL;
    if(!ptr) alloc_live++;
    if(__interceptor_realloc) return __interceptor_realloc(ptr, size);
    return __libc_realloc(ptr, size);
}

void
free(void *ptr) {
    if(ptr) alloc_live--;
    if(__interceptor_free) {
        __interceptor_free(ptr);
    } else {
        __libc_free(ptr);
    }
}
#endif  /* __GLIBC__ */

static const enum asn_transfer_syntax syntaxes[] = {
    ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
    ATS_CANONICAL_OER};

static void
fail_each_allocation(const asn_TYPE_descriptor_t *td, const void *v) {
    size_t i;

    for(i = 0; i < sizeof(syntaxes) / sizeof(syntaxes[0]); i++) {
        unsigned char buf[256];
        asn_enc_rval_t er =
            asn_encode_to_buffer(0, syntaxes[i], td, v, buf, sizeof(buf));
        long n;

        assert(er.encoded > 0 && er.encoded <= (ssize_t)sizeof(buf));
        for(n = 1;; n++) {
            void *st = 0;
            asn_dec_rval_t rv;
            long live = alloc_live;

            assert(n < 1000);
            alloc_count = 0;
            alloc_fail_at = n;
            rv = asn_decode(0, syntaxes[i], td, &st, buf, er.encoded);
            alloc_fail_at = 0;
            if(alloc_count < n) {
                /* Nothing failed: the value is back */
                assert(rv.code == RC_OK);
                assert(td->op->compare_struct(td, st, v) == 0);
            } else {
                assert(rv.code != RC_OK);
            }
            ASN_STRUCT_FREE(*td, st);
            if(alloc_live != live) {
                fprintf(stderr, "%s, syntax %d, allocation %ld: %ld left\n",
                        td->name, (int)syntaxes[i], n, alloc_live - live);
            }
            assert(alloc_live == live);
            if(alloc_count < n) break;
        }
        fprintf(stderr, "%s, syntax %d: %ld allocations\n", td->name,
                (int)syntaxes[i], n - 1);
    }
}

#define FILL(T, st)                                                       \
    do {                                                                  \
        memset(&st, 0, sizeof(st));                                       \
        st.id = 1;                                                        \
        st.v.present = T##__v_PR_Pt;                                      \
        st.v.choice.Pt.x = 5;                                             \
        assert(OCTET_STRING_fromBuf(&st.v.choice.Pt.y, "abc", 3) == 0);   \
    } while(0)

int
main() {
    S_t s;
    Q_t q;

    FILL(S, s);
    ASN_SET_MKPRESENT(&s._presence_map, S_PR_v);
    ASN_SET_MKPRESENT(&s._presence_map, S_PR_id);
    fail_each_allocation(&asn_DEF_S, &s);
    ASN_STRUCT_RESET(asn_DEF_S, &s);

    FILL(Q, q);
    fail_each_allocation(&asn_DEF_Q, &q);
    ASN_STRUCT_RESET(asn_DEF_Q, &q);
    return 0;
}
