#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <AllExcepted.h>
#include <Alphabet.h>
#include <Extra.h>
#include <Good.h>
#include <Literal.h>
#include <Referenced.h>
#include <Single.h>
#include <UnknownExcepted.h>
#include <UnknownUnion.h>

static int
allows(const asn_TYPE_descriptor_t *td, const char *text) {
    OCTET_STRING_t value = {0};
    int result;

    assert(OCTET_STRING_fromString(&value, text) == 0);
    result = asn_check_constraints(td, &value, NULL, NULL);
    ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_OCTET_STRING, &value);
    return result == 0;
}

int
main(void) {
    const char *samples[] = {"ab", "a", "x", "abx", ""};
    size_t i;

    for(i = 0; i < sizeof(samples) / sizeof(samples[0]); ++i)
        assert(allows(&asn_DEF_Single, samples[i]) == allows(&asn_DEF_Literal, samples[i]));
    assert(allows(&asn_DEF_Single, "ab") && !allows(&asn_DEF_Single, "cd"));
    assert(allows(&asn_DEF_Good, "ab") && allows(&asn_DEF_Good, "x"));
    assert(!allows(&asn_DEF_Good, "abc"));
    assert(allows(&asn_DEF_Referenced, "12") && !allows(&asn_DEF_Referenced, "21"));
    assert(allows(&asn_DEF_Alphabet, "baba") && !allows(&asn_DEF_Alphabet, "c"));
    assert(allows(&asn_DEF_Extra, "1") && allows(&asn_DEF_Extra, "2"));
    assert(!allows(&asn_DEF_Extra, "3"));
    assert(allows(&asn_DEF_AllExcepted, "abd") && !allows(&asn_DEF_AllExcepted, "abc"));
    assert(allows(&asn_DEF_UnknownExcepted, "unknown"));
    assert(allows(&asn_DEF_UnknownUnion, "unknown"));
    puts("PASS: generated CharacterStringList value and alphabet constraints");
    return 0;
}
