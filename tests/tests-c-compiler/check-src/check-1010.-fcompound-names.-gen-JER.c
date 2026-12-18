#undef NDEBUG
#include <assert.h>
#include <Prm1010.h>
#include <One1010.h>
#include <Dir1010.h>
#include <Int1010.h>

#ifdef __has_include
#if __has_include("CP1010.h") || __has_include("CQ1010.h") \
    || __has_include("CR1010.h") || __has_include("CA1010.h") \
    || __has_include("CI1010.h")
#error Class assignments must not generate headers
#endif
#endif

int
main(void) {
    assert(asn_DEF_Prm1010.elements_count == 2);
    assert(asn_DEF_One1010.elements_count == 2);
    assert(asn_DEF_Dir1010.elements_count == 2);
    assert(asn_DEF_Int1010.elements_count == 2);
    return 0;
}
