#undef NDEBUG
#include <assert.h>
#include <Holder.h>
#include <Descr.h>

int
main(void) {
    int seed;
    for(seed = 0; seed < 300; seed++) {
        void *h = NULL, *d = NULL;
        srand(seed);
        assert(asn_random_fill(&asn_DEF_Holder, &h, 1) == 0);
        assert(((Holder_t *)h)->c.present == 1);
        assert(asn_check_constraints(&asn_DEF_Holder, h, NULL, NULL) == 0);
        ASN_STRUCT_FREE(asn_DEF_Holder, h);
        assert(asn_random_fill(&asn_DEF_Descr, &d, 64) == 0);
        assert(asn_check_constraints(&asn_DEF_Descr, d, NULL, NULL) == 0);
        ASN_STRUCT_FREE(asn_DEF_Descr, d);
    }
    return 0;
}
