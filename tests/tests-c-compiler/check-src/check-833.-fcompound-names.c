#undef NDEBUG
#include <assert.h>
#include <Defaults.h>
#include <ParamDefault.h>

static void
check_default(const asn_TYPE_member_t *member) {
    void *value = NULL;
    assert(member->default_value_set(&value) == 0);
    assert(value && *(const double *)value == 1.5);
    assert(member->default_value_cmp(value) == 0);
    ASN_STRUCT_FREE(*member->type, value);
}

int
main(void) {
    check_default(&asn_DEF_Defaults.elements[0]);
    check_default(&asn_DEF_Defaults.elements[1]);
    check_default(&asn_DEF_ParamDefault.elements[0]);
    return 0;
}
