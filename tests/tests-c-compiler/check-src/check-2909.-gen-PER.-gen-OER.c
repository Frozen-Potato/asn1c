#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <V.h>
#include <Num.h>
#include <Q.h>
#include <Nl.h>
#include <B.h>
#include <Un.h>
#include <Cls.h>
#include <Rep.h>
#include <Word.h>
#include <Sent.h>
#include <Nest.h>
#include <Ref.h>
#include <Sized.h>
#include <Derived.h>
#include <Either.h>
#include <OrSize.h>
#include <Except.h>
#include <NotAbc.h>
#include <Others.h>
#include <OthersU.h>
#include <Ext.h>
#include <Nam.h>
#include <NamX.h>
#include <Tel.h>
#include <Seq.h>
#include <asn_pattern.h>

/* Values which match and values which do not, each list ended by NULL */
static void
check(asn_TYPE_descriptor_t *td, const char *const *values) {
    int expected = 0;
    for(;;) {
        char buf[256];
        void *st = 0;
        asn_dec_rval_t rv;
        const char *v = *values++;
        if(!v) {
            if(expected) return;
            expected = -1;
            continue;
        }
        snprintf(buf, sizeof(buf), "<%s>%s</%s>", td->xml_tag, v,
                 td->xml_tag);
        rv = asn_decode(0, ATS_BASIC_XER, td, &st, buf, strlen(buf));
        assert(rv.code == RC_OK);
        if(asn_check_constraints(td, st, 0, 0) != expected) {
            fprintf(stderr, "%s \"%s\": not %d\n", td->name, v, expected);
            assert(!"constraint check");
        }
        ASN_STRUCT_FREE(*td, st);
    }
}

#define CHECK(type, ...)                                  \
    do {                                                  \
        static const char *const v_[] = {__VA_ARGS__, 0}; \
        check(&asn_DEF_##type, v_);                       \
    } while(0)

int
main(void) {
    static char big[20000];

    CHECK(V, "abc", 0, "", "abd", "ab", "abcd", "xabc");
    CHECK(Num, "1234", "12345", "  ", 0, "123456", "123", "123 4");
    CHECK(Q, "a\"b", 0, "a\"\"b", "ab");
    CHECK(Nl, "abcd", 0, "ab cd", "ab\ncd");
    CHECK(B, "\xd0\x90", "\xd1\x8f\xd0\xb0", 0, "a", "\xd1\x90");
    CHECK(Un, "ab", "\xf0\x9f\x98\x80x", 0, "a", "abc", "a\n");
    CHECK(Cls, "1^.-", "]y", "xy", "bz", "^z", 0, "a", "]z1", "az", "5z");
    CHECK(Rep, "ababgg", "abababcddefggg", 0, "abgg", "ababababgg", "ababg",
          "ababeeegg");
    CHECK(Word, "fred", "I am fred the first", 0, "My name is freddy",
          "afred", "");
    CHECK(Sent, "a.", "one two\t3.", 0, "one two .", "one  two.", "a");
    CHECK(Nest, "ab", "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaab", 0, "b",
          "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", "abab");
    CHECK(Ref, "z", "zzz", 0, "", "y");
    CHECK(Sized, "a", "aaa", 0, "aaaa", "b", "");
    CHECK(Derived, "abc", 0, "abd", "ab");
    CHECK(Either, "a", "bbb", 0, "ab", "c", "");
    CHECK(OrSize, "x", "ab", 0, "a", "abc", "");
    CHECK(Except, "b", "ba", 0, "a", "abc", "1");
    CHECK(NotAbc, "abd", "ab", 0, "abc", "AB", "");
    CHECK(Others, "", "b", "ab", 0, "a", "aaa");
    CHECK(OthersU, "", "b", 0, "a", "aaa");
    {
        UTF8String_t broken = {(uint8_t *)"\xc0\x80", 2, {0, 0, 0, 0}};
        assert(asn_check_constraints(&asn_DEF_OthersU, &broken, 0, 0) == -1);
    }
    CHECK(Ext, "a", "b", "", 0);
    CHECK(Nam, "a", "1", "", 0);
    CHECK(NamX, "A", "ab", 0, "abc");
    CHECK(Tel, "a", "b", 0);
    CHECK(Seq, "<m>x</m><l></l>", "<m>xx</m><l><IA5String>y</IA5String></l>",
          0, "<m>y</m><l></l>", "<m>x</m><l><IA5String>x</IA5String></l>");

    /* The stack and the time do not grow with the number of repetitions */
    memset(big, 'a', sizeof(big));
    big[sizeof(big) - 1] = 'b';
    assert(asn_pattern_match("(a+)+b", 6, big, sizeof(big), 1) == 1);
    assert(asn_pattern_match("(a|aa)*", 7, big, sizeof(big), 1) == 0);
    assert(asn_pattern_match("(a*)*", 5, big, sizeof(big) - 1, 1) == 1);
    /* Not decided */
    assert(asn_pattern_match("a#(1,20000)", 11, "a", 1, 1) == -1);
    assert(asn_pattern_match("a(", 2, "a", 1, 1) == -1);
    assert(asn_pattern_match("a**", 3, "a", 1, 1) == -1);
    assert(asn_pattern_match("()", 2, "", 0, 1) == -1);
    assert(asn_pattern_match("a|", 2, "a", 1, 1) == -1);
    assert(asn_pattern_match("\\N{x}", 5, "a", 1, 1) == -1);
    assert(asn_pattern_match("a#(0)b", 6, "b", 1, 1) == 1);
    /* Malformed strings match nothing */
    assert(asn_pattern_match(".*", 2, "\xc0\x80", 2, 0) == 0);
    assert(asn_pattern_match(".*", 2, "a", 1, 2) == 0);

    printf("OK\n");
    return 0;
}
