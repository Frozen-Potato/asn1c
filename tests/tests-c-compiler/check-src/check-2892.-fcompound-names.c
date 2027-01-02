#undef	NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <Word.h>
#include <Narrowed.h>
#include <Holder.h>
#include <Many.h>

static int
check(const asn_TYPE_descriptor_t *td, const void *sptr) {
    return asn_check_constraints(td, sptr, 0, 0);
}

int
main(void) {
    static const asn_uint_t good[] = {0, 1, 2147483648u, 4294967295u};
    static const asn_uint_t bad[] = {4294967296u, (asn_uint_t)INT64_MAX,
                                     UINT64_MAX};
    size_t i;

    for(i = 0; i < sizeof(good) / sizeof(good[0]); i++) {
        Word_t w = good[i];
        Narrowed_t n = (asn_int_t)good[i];
        Holder_t h;

        assert(check(&asn_DEF_Word, &w) == 0);
        assert(check(&asn_DEF_Narrowed, &n) == 0);
        h.a = good[i];
        h.b = (asn_int_t)good[i];
        h.c = good[i];
        assert(check(&asn_DEF_Holder, &h) == 0);
    }

    for(i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        Word_t w = bad[i];
        Narrowed_t n = (asn_int_t)bad[i];   /* UINT64_MAX is -1 here */
        Holder_t h;
        Many_t m;
        asn_uint_t *element = &w;

        assert(check(&asn_DEF_Word, &w) == -1);
        assert(check(&asn_DEF_Narrowed, &n) == -1);
        memset(&h, 0, sizeof(h));
        h.a = bad[i];
        assert(check(&asn_DEF_Holder, &h) == -1);
        h.a = 0;
        h.b = (asn_int_t)bad[i];
        assert(check(&asn_DEF_Holder, &h) == -1);
        h.b = 0;
        h.c = bad[i];
        assert(check(&asn_DEF_Holder, &h) == -1);

        memset(&m, 0, sizeof(m));
        assert(ASN_SEQUENCE_ADD(&m.list, element) == 0);
        assert(check(&asn_DEF_Many, &m) == -1);
        asn_sequence_empty(&m.list);
    }

    printf("OK\n");
    return 0;
}
