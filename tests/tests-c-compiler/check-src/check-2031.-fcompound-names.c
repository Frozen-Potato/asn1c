/*
 * 2031-value-names-comments-OK: the value "t", whose name V_t is that of the
 * type, is written V_t_; other values keep their names.
 */
#undef  NDEBUG
#include <assert.h>

#include "V.h"
#include "E.h"
#include "S.h"
#include "F.h"

int
main() {
    V_t v = V_t_;
    E_t e = E_u;

    assert(v == 128 && e == 1);
    assert(V_other == 7);
    return asn_DEF_S.op->free_struct && asn_DEF_F.op->free_struct ? 0 : 1;
}
