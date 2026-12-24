/*
 * Every allocation which the encoders make is failed in turn
 * (1991-failing-allocation-defaults-OK): the result is encoded == -1 and
 * nothing is left allocated, which LeakSanitizer sees. So do the allocations
 * of the constraint check, which builds default values.
 */
#undef  NDEBUG
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "T.h"
#include "Tree.h"
#include "U.h"
#include "W.h"

/* The n-th allocation fails. Only glibc is known to have these functions. */
static long alloc_count, alloc_fail_at;

#ifdef __GLIBC__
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
#endif  /* __GLIBC__ */

static unsigned char out[4096], want[4096];

static void
fail_each_allocation(const asn_TYPE_descriptor_t *td, const void *v,
                     enum asn_transfer_syntax syntax) {
    asn_enc_rval_t er =
        asn_encode_to_buffer(0, syntax, td, v, want, sizeof(want));
    ssize_t size = er.encoded;
    long n;

    assert(size > 0 && size <= (ssize_t)sizeof(want));
    for(n = 1;; n++) {
        assert(n < 2000);
        alloc_count = 0;
        alloc_fail_at = n;
        er = asn_encode_to_buffer(0, syntax, td, v, out, sizeof(out));
        alloc_fail_at = 0;
        if(er.encoded == -1) {
            assert(er.failed_type != 0);
            continue;
        }
        assert(er.encoded == size && !memcmp(out, want, size));
        if(alloc_count < n) break;
    }
}

static void
fail_each_allocation_of_check(const asn_TYPE_descriptor_t *td, const void *v) {
    long n;

    assert(asn_check_constraints(td, v, 0, 0) == 0);
    for(n = 1;; n++) {
        assert(n < 2000);
        alloc_count = 0;
        alloc_fail_at = n;
        (void)asn_check_constraints(td, v, 0, 0);
        alloc_fail_at = 0;
        if(alloc_count < n) break;
    }
}

static const enum asn_transfer_syntax syntaxes[] = {
    ATS_DER, ATS_CANONICAL_OER, ATS_UNALIGNED_CANONICAL_PER,
    ATS_ALIGNED_CANONICAL_PER, ATS_BASIC_XER, ATS_CANONICAL_XER};

int
main() {
    static const char tree[] =
        "<Tree><sub>"
        "<Tree><sub><Tree><sub/><value>1</value></Tree>"
        "<Tree><sub/><value>2</value></Tree></sub><value>3</value></Tree>"
        "<Tree><sub/><value>4</value></Tree>"
        "</sub><value>5</value></Tree>";
    T_t t;
    U_t u;
    W_t w;
    Tree_t *v = 0;
    asn_dec_rval_t rv;
    size_t i;

    memset(&t, 0, sizeof(t));
    memset(&u, 0, sizeof(u));
    memset(&w, 0, sizeof(w));
    rv = asn_decode(0, ATS_BASIC_XER, &asn_DEF_Tree, (void **)&v, tree,
                    strlen(tree));
    assert(rv.code == RC_OK);

    for(i = 0; i < sizeof(syntaxes) / sizeof(syntaxes[0]); i++) {
        fprintf(stderr, "syntax %d\n", syntaxes[i]);
        fail_each_allocation(&asn_DEF_T, &t, syntaxes[i]);
        fail_each_allocation(&asn_DEF_Tree, v, syntaxes[i]);
        fail_each_allocation(&asn_DEF_U, &u, syntaxes[i]);
    }
    fail_each_allocation_of_check(&asn_DEF_W, &w);

    ASN_STRUCT_FREE(asn_DEF_Tree, v);
    return 0;
}
