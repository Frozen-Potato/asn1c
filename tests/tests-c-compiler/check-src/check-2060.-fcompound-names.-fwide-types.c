/*
 * A BER value decoded into a structure that holds a value already
 * (2060-decode-into-filled-structure-OK): the new value takes the place of the
 * old one, and the octets of the old one are freed. They were lost for the
 * primitive types: INTEGER, OBJECT IDENTIFIER, RELATIVE-OID.
 */
#undef  NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "Int.h"
#include "Oid.h"
#include "Rel.h"

/* Counts the blocks. Only glibc is known to have these functions. */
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

void *
malloc(size_t size) {
    alloc_live++;
    if(__interceptor_malloc) return __interceptor_malloc(size);
    return __libc_malloc(size);
}

void *
calloc(size_t nmemb, size_t size) {
    alloc_live++;
    if(__interceptor_calloc) return __interceptor_calloc(nmemb, size);
    return __libc_calloc(nmemb, size);
}

void *
realloc(void *ptr, size_t size) {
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

static void
decode_twice(const asn_TYPE_descriptor_t *td, const char *first, size_t flen,
             const char *second, size_t slen) {
    unsigned char out[64];
    asn_enc_rval_t er;
    asn_dec_rval_t rv;
    void *st = 0;
    long live = alloc_live;

    rv = ber_decode(0, td, &st, first, flen);
    assert(rv.code == RC_OK && rv.consumed == flen);
    rv = ber_decode(0, td, &st, second, slen);
    assert(rv.code == RC_OK && rv.consumed == slen);

    er = der_encode_to_buffer(td, st, out, sizeof(out));
    assert(er.encoded == (ssize_t)slen);
    assert(memcmp(out, second, slen) == 0);

    ASN_STRUCT_FREE(*td, st);
    if(alloc_live != live)
        fprintf(stderr, "%s: %ld blocks left\n", td->name, alloc_live - live);
    assert(alloc_live == live);
}

#define TWICE(T, a, b) \
    decode_twice(&asn_DEF_##T, a, sizeof(a) - 1, b, sizeof(b) - 1)

int
main() {
    /* More than 64 bits, then a short one, and the other way round */
    TWICE(Int, "\x02\x0a\x01\x02\x03\x04\x05\x06\x07\x08\x09\x0a",
          "\x02\x01\x05");
    TWICE(Int, "\x02\x01\x05",
          "\x02\x0a\x01\x02\x03\x04\x05\x06\x07\x08\x09\x0a");
    TWICE(Oid, "\x06\x03\x2a\x03\x04", "\x06\x01\x2a");
    TWICE(Rel, "\x0d\x02\x03\x04", "\x0d\x03\x05\x06\x07");
    return 0;
}
