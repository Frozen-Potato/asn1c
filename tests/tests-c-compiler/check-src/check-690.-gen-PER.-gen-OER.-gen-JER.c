#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <Again.h>
#include <Alias.h>
#include <Choice.h>
#include <Ext.h>
#include <Opt.h>
#include <OnlyNull.h>
#include <TrailNull.h>
#include <Outer.h>
#include <Pair.h>
#include <Plain.h>
#include <Tail.h>
#include <WithNull.h>

static void *
round_trip(const asn_TYPE_descriptor_t *td, const char *input,
           const char *expected) {
    void *value = NULL;
    char output[512];
    asn_dec_rval_t d = asn_decode(NULL, ATS_JER, td, &value, input, strlen(input));
    asn_enc_rval_t e;
    if(d.code != RC_OK || d.consumed != strlen(input)) {
        fprintf(stderr, "decode of %s failed\n", input);
        assert(d.code == RC_OK && d.consumed == strlen(input));
    }
    e = asn_encode_to_buffer(NULL, ATS_JER_MINIFIED, td, value, output, sizeof(output));
    if(e.encoded != (ssize_t)strlen(expected) || memcmp(expected, output, (size_t)e.encoded)) {
        fprintf(stderr, "encoded %.*s, expected %s\n", (int)e.encoded, output, expected);
        assert(0);
    }
    return value;
}

static void
refuse(const asn_TYPE_descriptor_t *td, const char *input) {
    void *value = NULL;
    asn_dec_rval_t d = asn_decode(NULL, ATS_JER, td, &value, input, strlen(input));
    if(d.code == RC_OK) fprintf(stderr, "accepted %s\n", input);
    assert(d.code != RC_OK);
    ASN_STRUCT_FREE(*td, value);
}

int
main(void) {
    Pair_t *pair;
    Opt_t *opt;
    Ext_t *ext;
    Tail_t *tail;

    pair = round_trip(&asn_DEF_Pair, " [ 1 , \"x\" ] ", "[1,\"x\"]");
    assert(pair->a == 1 && pair->b.size == 1);
    ASN_STRUCT_FREE(asn_DEF_Pair, pair);
    refuse(&asn_DEF_Pair, "{\"a\":1,\"b\":\"x\"}");
    refuse(&asn_DEF_Pair, "[1]");
    refuse(&asn_DEF_Pair, "[1,\"x\",3]");
    refuse(&asn_DEF_Pair, "[1,null]");
    refuse(&asn_DEF_Pair, "[null,\"x\"]");
    puts("PASS: ARRAY of mandatory components");

    /* Absent components are null (27.2.1), nulls at the end may go (27.2.2) */
    opt = round_trip(&asn_DEF_Opt, "[1]", "[1]");
    assert(!opt->b && !opt->c && opt->d && *opt->d == 5);
    ASN_STRUCT_FREE(asn_DEF_Opt, opt);
    opt = round_trip(&asn_DEF_Opt, "[1,null,null,null]", "[1]");
    ASN_STRUCT_FREE(asn_DEF_Opt, opt);
    opt = round_trip(&asn_DEF_Opt, "[1,null,\"z\"]", "[1,null,\"z\"]");
    assert(!opt->b && opt->c);
    ASN_STRUCT_FREE(asn_DEF_Opt, opt);
    opt = round_trip(&asn_DEF_Opt, "[1,false,null,7]", "[1,false,null,7]");
    assert(opt->b && !*opt->b && opt->d && *opt->d == 7);
    ASN_STRUCT_FREE(asn_DEF_Opt, opt);
    opt = round_trip(&asn_DEF_Opt, "[1,null,null,5]", "[1]");
    ASN_STRUCT_FREE(asn_DEF_Opt, opt);
    refuse(&asn_DEF_Opt, "[1,null,null,5,null]");
    puts("PASS: ARRAY of OPTIONAL and DEFAULT components, null elements");

    /* Extension additions and groups, and elements of a later version */
    ext = round_trip(&asn_DEF_Ext, "[1]", "[1]");
    assert(!ext->b && !ext->ext1);
    ASN_STRUCT_FREE(asn_DEF_Ext, ext);
    ext = round_trip(&asn_DEF_Ext, "[1,true,3,\"x\"]", "[1,true,3,\"x\"]");
    assert(ext->b && ext->ext1);
    ASN_STRUCT_FREE(asn_DEF_Ext, ext);
    ext = round_trip(&asn_DEF_Ext, "[1,null,3]", "[1,null,3]");
    assert(!ext->b && ext->ext1 && !ext->ext1->d);
    ASN_STRUCT_FREE(asn_DEF_Ext, ext);
    ext = round_trip(&asn_DEF_Ext, "[1,true,null,null,99,\"later\"]", "[1,true]");
    ASN_STRUCT_FREE(asn_DEF_Ext, ext);
    ext = round_trip(&asn_DEF_Ext, "[1,null,null,null]", "[1]");
    assert(!ext->ext1);
    ASN_STRUCT_FREE(asn_DEF_Ext, ext);
    refuse(&asn_DEF_Ext, "[1,null,null,\"x\"]");
    puts("PASS: ARRAY with extension additions, a group, and later elements");

    tail = round_trip(&asn_DEF_Tail, "[1,\"s\",true]", "[1,\"s\",true]");
    assert(tail->b && tail->c.size == 1);
    ASN_STRUCT_FREE(asn_DEF_Tail, tail);
    tail = round_trip(&asn_DEF_Tail, "[1,\"s\"]", "[1,\"s\"]");
    assert(!tail->b);
    ASN_STRUCT_FREE(asn_DEF_Tail, tail);
    refuse(&asn_DEF_Tail, "[1]");
    puts("PASS: ARRAY puts a trailing root component before the additions");

    /* A mandatory NULL component is the element null */
    ASN_STRUCT_FREE(asn_DEF_WithNull, round_trip(&asn_DEF_WithNull, "[null,3]", "[null,3]"));
    refuse(&asn_DEF_WithNull, "[3]");

    /* Inheritance (9.9), cancellation (13.2), the prefix of a reference */
    ASN_STRUCT_FREE(asn_DEF_Alias, round_trip(&asn_DEF_Alias, "[1,\"x\"]", "[1,\"x\"]"));
    ASN_STRUCT_FREE(asn_DEF_Plain, round_trip(&asn_DEF_Plain, "{\"a\":1,\"b\":\"x\"}", "{\"a\":1,\"b\":\"x\"}"));
    ASN_STRUCT_FREE(asn_DEF_Again, round_trip(&asn_DEF_Again, "[1,\"x\"]", "[1,\"x\"]"));
    {
        const char *text =
            "{\"p\":[1,\"a\"],\"q\":[2,true],\"r\":[[3,\"b\"],[4,\"c\"]],"
            "\"inner\":[5,[false]],\"t\":{\"a\":6,\"b\":\"d\"}}";
        void *value = round_trip(&asn_DEF_Outer, text, text);
        ASN_STRUCT_FREE(asn_DEF_Outer, value);
        text = "{\"p\":[1,\"a\"],\"r\":[],\"inner\":[5],\"t\":{\"a\":6,\"b\":\"d\"}}";
        value = round_trip(&asn_DEF_Outer, text, text);
        ASN_STRUCT_FREE(asn_DEF_Outer, value);
    }
    ASN_STRUCT_FREE(asn_DEF_Choice, round_trip(&asn_DEF_Choice, "[{\"s\":\"x\"}]", "[{\"s\":\"x\"}]"));
    ASN_STRUCT_FREE(asn_DEF_Choice, round_trip(&asn_DEF_Choice, "[{\"i\":1},\"t\"]", "[{\"i\":1},\"t\"]"));
    puts("PASS: ARRAY inherited, cancelled, nested and with choice components");

    /* X.697 27.2.2: the null of a present mandatory component is left out at
     * the end; the elements missing are read as nulls. An addition (e) is never
     * mandatory for the decoder. */
    {
        TrailNull_t *t;
        t = round_trip(&asn_DEF_TrailNull, "[1,null,null]", "[1,null,null]");
        assert(t->c.present == NullChoice_PR_d && !t->b && !t->d);
        ASN_STRUCT_FREE(asn_DEF_TrailNull, t);
        t = round_trip(&asn_DEF_TrailNull, "[1,null]", "[1,null,null]");
        assert(t->c.present == NullChoice_PR_d && !t->b);
        ASN_STRUCT_FREE(asn_DEF_TrailNull, t);
        t = round_trip(&asn_DEF_TrailNull, "[1]", "[1,null,null]");
        assert(t->c.present == NullChoice_PR_d);
        ASN_STRUCT_FREE(asn_DEF_TrailNull, t);
        t = round_trip(&asn_DEF_TrailNull, "[1,true,5]", "[1,true,5]");
        ASN_STRUCT_FREE(asn_DEF_TrailNull, t);
        refuse(&asn_DEF_TrailNull, "[]");
        ASN_STRUCT_FREE(asn_DEF_OnlyNull, round_trip(&asn_DEF_OnlyNull, "[5]", "[5,null]"));
        refuse(&asn_DEF_OnlyNull, "[]");
        /* a type that does not accept null is still a missing component */
        refuse(&asn_DEF_Pair, "[1]");
    }
    puts("PASS: ARRAY reads a missing trailing mandatory component as null");

    /* The pretty form */
    {
        Pair_t *p2 = round_trip(&asn_DEF_Pair, "[1,\"x\"]", "[1,\"x\"]");
        char output[128];
        asn_enc_rval_t e = asn_encode_to_buffer(NULL, ATS_JER, &asn_DEF_Pair, p2, output, sizeof(output));
        assert(e.encoded == (ssize_t)strlen("[\n    1,\n    \"x\"\n]"));
        assert(!memcmp(output, "[\n    1,\n    \"x\"\n]", (size_t)e.encoded));
        ASN_STRUCT_FREE(asn_DEF_Pair, p2);
    }
    puts("PASS: ARRAY in the indented form");
    return 0;
}
