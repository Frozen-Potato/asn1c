#undef NDEBUG
#include <assert.h>
#include <Named.h>
#include <Zero.h>
#include <Via.h>
#include <Box.h>

int
main(void) {
    const asn_int_t values[] = {-5, 2, 3, 9};
    size_t i;
    for(i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
        asn_int_t v = values[i];
        Box_t box = {0};
        box.a = v;
        assert((asn_check_constraints(&asn_DEF_Named, &v, 0, 0) == 0) == (v >= 3));
        assert((asn_check_constraints(&asn_DEF_Zero, &v, 0, 0) == 0) == (v >= 0));
        assert((asn_check_constraints(&asn_DEF_Via, &v, 0, 0) == 0) == (v >= 3));
        assert((asn_check_constraints(&asn_DEF_Box, &box, 0, 0) == 0) == (v >= 3));
    }
    return 0;
}
