#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <U.h>
#include <Us.h>
#include <Uf.h>
#include <Bm.h>
#include <Un.h>

static int
check(asn_TYPE_descriptor_t *td, const char *s, size_t size) {
    UTF8String_t st;
    memset(&st, 0, sizeof(st));
    st.buf = (uint8_t *)(uintptr_t)s;
    st.size = size;
    return asn_check_constraints(td, &st, 0, 0);
}

/* The XML or JSON text of one string value */
static enum asn_dec_rval_code_e
decode(enum asn_transfer_syntax syntax, asn_TYPE_descriptor_t *td,
       const char *s) {
    char buf[64];
    void *st = 0;
    asn_dec_rval_t rv;
    if(syntax == ATS_BASIC_XER)
        snprintf(buf, sizeof(buf), "<%s>%s</%s>", td->xml_tag, s, td->xml_tag);
    else
        snprintf(buf, sizeof(buf), "\"%s\"", s);
    rv = asn_decode(0, syntax, td, &st, buf, strlen(buf));
    ASN_STRUCT_FREE(*td, st);
    return rv.code;
}

int
main(void) {
    static const char *good[] = {"", "a", "\xc2\x80", "\xed\x9f\xbf",
                                 "\xee\x80\x80", "\xef\xbf\xbd",
                                 "\xf0\x90\x80\x80", "\xf4\x8f\xbf\xbf"};
    static const char *bad[] = {"\xed\xa0\x80", "\xed\xbf\xbf",
                                "\xf4\x90\x80\x80", "\xf7\xbf\xbf\xbf",
                                "\xf8\x88\x80\x80\x80"};
    size_t i;

    for(i = 0; i < sizeof(good) / sizeof(good[0]); i++) {
        assert(check(&asn_DEF_U, good[i], strlen(good[i])) == 0);
        assert(decode(ATS_BASIC_XER, &asn_DEF_Un, good[i]) == RC_OK);
        assert(decode(ATS_JER, &asn_DEF_Un, good[i]) == RC_OK);
        /* BMPString: the basic plane only */
        if((unsigned char)good[i][0] < 0xf0) {
            assert(decode(ATS_BASIC_XER, &asn_DEF_Bm, good[i]) == RC_OK);
            assert(decode(ATS_JER, &asn_DEF_Bm, good[i]) == RC_OK);
        }
        if(good[i][0]) assert(check(&asn_DEF_Us, good[i], strlen(good[i])) == 0);
    }

    for(i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        assert(check(&asn_DEF_U, bad[i], strlen(bad[i])) == -1);
        assert(check(&asn_DEF_Us, bad[i], strlen(bad[i])) == -1);
        assert(check(&asn_DEF_Uf, bad[i], strlen(bad[i])) == -1);
        assert(decode(ATS_BASIC_XER, &asn_DEF_Un, bad[i]) == RC_FAIL);
        assert(decode(ATS_BASIC_XER, &asn_DEF_Bm, bad[i]) == RC_FAIL);
        assert(decode(ATS_JER, &asn_DEF_Un, bad[i]) == RC_FAIL);
        assert(decode(ATS_JER, &asn_DEF_Bm, bad[i]) == RC_FAIL);
    }
    /* Not minimal: this gave an empty string */
    assert(decode(ATS_BASIC_XER, &asn_DEF_Bm, "\xc0\x80" "A") == RC_FAIL);
    assert(decode(ATS_BASIC_XER, &asn_DEF_Un, "\xc0\x80" "A") == RC_FAIL);

    printf("OK\n");
    return 0;
}
