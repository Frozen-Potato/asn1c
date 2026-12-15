#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <Container.h>
#include <Extensible.h>
#include <Kinds.h>
#include <Kinds2.h>
#include <MyChoice1.h>
#include <MyChoice2.h>
#include <MyChoice3.h>
#include <MyChoice4.h>
#include <MyChoice5.h>
#include <Named.h>
#include <Outer.h>

/* Decode, check the alternative, encode again: the same text */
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
    MyChoice2_t *c2;
    MyChoice3_t *c3;
    MyChoice5_t *c5;
    Outer_t *outer;
    Named_t *named;
    Extensible_t *ext;

    /* X.697 B.5: MyChoice1 is wrapped, MyChoice2 is not */
    ASN_STRUCT_FREE(asn_DEF_MyChoice1, round_trip(&asn_DEF_MyChoice1, "{\"b\":\"mouse\"}", "{\"b\":\"mouse\"}"));
    c2 = round_trip(&asn_DEF_MyChoice2, "\"mouse\"", "\"mouse\"");
    assert(c2->present == MyChoice1_PR_b);
    ASN_STRUCT_FREE(asn_DEF_MyChoice2, c2);
    c2 = round_trip(&asn_DEF_MyChoice2, " { \"q\" : true } ", "{\"q\":true}");
    assert(c2->present == MyChoice1_PR_a && c2->choice.a.q);
    ASN_STRUCT_FREE(asn_DEF_MyChoice2, c2);
    refuse(&asn_DEF_MyChoice2, "{\"b\":\"mouse\"}");
    refuse(&asn_DEF_MyChoice2, "12");
    refuse(&asn_DEF_MyChoice2, "null");
    puts("PASS: X.697 B.5 MyChoice1 and MyChoice2");

    /* X.697 B.5: MyChoice3, one alternative of each kind */
    c3 = round_trip(&asn_DEF_MyChoice3, "14", "14");
    assert(c3->present == MyChoice3_PR_a);
    ASN_STRUCT_FREE(asn_DEF_MyChoice3, c3);
    c3 = round_trip(&asn_DEF_MyChoice3, "null", "null");
    assert(c3->present == MyChoice3_PR_b);
    ASN_STRUCT_FREE(asn_DEF_MyChoice3, c3);
    c3 = round_trip(&asn_DEF_MyChoice3, "true", "true");
    assert(c3->present == MyChoice3_PR_c && c3->choice.c);
    ASN_STRUCT_FREE(asn_DEF_MyChoice3, c3);
    c3 = round_trip(&asn_DEF_MyChoice3, "false", "false");
    assert(c3->present == MyChoice3_PR_c && !c3->choice.c);
    ASN_STRUCT_FREE(asn_DEF_MyChoice3, c3);
    c3 = round_trip(&asn_DEF_MyChoice3, "\"ASN.1\"", "\"ASN.1\"");
    assert(c3->present == MyChoice3_PR_d);
    ASN_STRUCT_FREE(asn_DEF_MyChoice3, c3);
    c3 = round_trip(&asn_DEF_MyChoice3, "[ -13, 16 ]", "[-13,16]");
    assert(c3->present == MyChoice3_PR_e && c3->choice.e.list.count == 2);
    ASN_STRUCT_FREE(asn_DEF_MyChoice3, c3);
    c3 = round_trip(&asn_DEF_MyChoice3, "{ \"w\" : \"enabled\" }", "{\"w\":\"enabled\"}");
    assert(c3->present == MyChoice3_PR_f && c3->choice.f.w);
    ASN_STRUCT_FREE(asn_DEF_MyChoice3, c3);
    c3 = round_trip(&asn_DEF_MyChoice3, "{}", "{}");
    assert(c3->present == MyChoice3_PR_f && !c3->choice.f.w);
    ASN_STRUCT_FREE(asn_DEF_MyChoice3, c3);
    refuse(&asn_DEF_MyChoice3, "{\"a\":14}");
    refuse(&asn_DEF_MyChoice3, "[\"x\"]");
    refuse(&asn_DEF_MyChoice3, "\"x");
    puts("PASS: X.697 B.5 MyChoice3");

    /* X.697 B.5: MyChoice4 is wrapped */
    ASN_STRUCT_FREE(asn_DEF_MyChoice4, round_trip(&asn_DEF_MyChoice4,
        "{\"s1\":{\"a\":77,\"b\":false}}", "{\"s1\":{\"a\":77,\"b\":false}}"));
    ASN_STRUCT_FREE(asn_DEF_MyChoice4, round_trip(&asn_DEF_MyChoice4,
        "{\"s2\":{\"a\":154,\"b\":true,\"c\":false}}", "{\"s2\":{\"a\":154,\"b\":true,\"c\":false}}"));
    puts("PASS: X.697 B.5 MyChoice4");

    /* X.697 B.5: MyChoice5, an object and an array */
    c5 = round_trip(&asn_DEF_MyChoice5, "{ \"a\" : 77, \"b\" : false }", "{\"a\":77,\"b\":false}");
    assert(c5->present == MyChoice5_PR_s1);
    ASN_STRUCT_FREE(asn_DEF_MyChoice5, c5);
    c5 = round_trip(&asn_DEF_MyChoice5, "[ 154, true, false ]", "[154,true,false]");
    assert(c5->present == MyChoice5_PR_s2);
    ASN_STRUCT_FREE(asn_DEF_MyChoice5, c5);
    puts("PASS: X.697 B.5 MyChoice5");

    /* A choice in a choice */
    outer = round_trip(&asn_DEF_Outer, "7", "7");
    assert(outer->present == Outer_PR_n);
    ASN_STRUCT_FREE(asn_DEF_Outer, outer);
    outer = round_trip(&asn_DEF_Outer, "true", "true");
    assert(outer->present == Outer_PR_n);
    ASN_STRUCT_FREE(asn_DEF_Outer, outer);
    outer = round_trip(&asn_DEF_Outer, "\"s\"", "\"s\"");
    assert(outer->present == Outer_PR_s);
    ASN_STRUCT_FREE(asn_DEF_Outer, outer);
    outer = round_trip(&asn_DEF_Outer, "{\"x\":1}", "{\"x\":1}");
    assert(outer->present == Outer_PR_o);
    ASN_STRUCT_FREE(asn_DEF_Outer, outer);
    refuse(&asn_DEF_Outer, "null");

    /* Object alternatives told apart by the member names (19.2.3) */
    named = round_trip(&asn_DEF_Named, "{\"left\":1}", "{\"left\":1}");
    assert(named->present == Named_PR_p);
    ASN_STRUCT_FREE(asn_DEF_Named, named);
    named = round_trip(&asn_DEF_Named, "{\"shared\":true,\"left\":1}", "{\"left\":1,\"shared\":true}");
    assert(named->present == Named_PR_p);
    ASN_STRUCT_FREE(asn_DEF_Named, named);
    named = round_trip(&asn_DEF_Named, "{\"left2\":1}", "{\"left2\":1}");
    assert(named->present == Named_PR_q);
    ASN_STRUCT_FREE(asn_DEF_Named, named);
    refuse(&asn_DEF_Named, "{\"shared\":true}");
    refuse(&asn_DEF_Named, "{\"left\":1,\"left2\":1}");
    puts("PASS: UNWRAPPED choice in a choice, and objects told apart by names");

    /* An extensible choice: a value of an unknown kind is kept (X.680 6 b) */
    ext = round_trip(&asn_DEF_Extensible, "5", "5");
    assert(ext->present == Extensible_PR_a);
    ASN_STRUCT_FREE(asn_DEF_Extensible, ext);
    ext = round_trip(&asn_DEF_Extensible, "true", "true");
    ASN_STRUCT_FREE(asn_DEF_Extensible, ext);
    ext = round_trip(&asn_DEF_Extensible, "{\"later\":[1,2]}", "{\"later\":[1,2]}");
    assert(ext->present == Extensible_PR_unknown);
    ASN_STRUCT_FREE(asn_DEF_Extensible, ext);
    ext = round_trip(&asn_DEF_Extensible, "\"text\"", "\"text\"");
    ASN_STRUCT_FREE(asn_DEF_Extensible, ext);
    puts("PASS: extensible UNWRAPPED choice keeps a value of a later version");

    /* Kinds of the other types */
    ASN_STRUCT_FREE(asn_DEF_Kinds, round_trip(&asn_DEF_Kinds, "\"A5\"", "\"A5\""));
    ASN_STRUCT_FREE(asn_DEF_Kinds, round_trip(&asn_DEF_Kinds, "null", "null"));
    ASN_STRUCT_FREE(asn_DEF_Kinds, round_trip(&asn_DEF_Kinds, "false", "false"));
    ASN_STRUCT_FREE(asn_DEF_Kinds, round_trip(&asn_DEF_Kinds, "1.5", "1.5"));
    ASN_STRUCT_FREE(asn_DEF_Kinds2, round_trip(&asn_DEF_Kinds2, "{\"value\":\"a0\",\"length\":5}", "{\"value\":\"A0\",\"length\":5}"));
    ASN_STRUCT_FREE(asn_DEF_Kinds2, round_trip(&asn_DEF_Kinds2, "\"0a0b\"", "\"0A0B\""));
    ASN_STRUCT_FREE(asn_DEF_Kinds2, round_trip(&asn_DEF_Kinds2, "[3]", "[3]"));
    puts("PASS: the kinds of BIT STRING, REAL, OCTET STRING and NULL");

    {
        const char *text =
            "{\"v\":[1,2],\"o\":\"s\",\"l\":[3,null,\"t\",{\"w\":\"enabled\"}],"
            "\"five\":[1,true,false],\"w\":{\"b\":\"s\"}}";
        Container_t *cont = round_trip(&asn_DEF_Container, text, text);
        assert(cont->v.present == MyChoice3_PR_e);
        assert(cont->o && cont->o->present == MyChoice1_PR_b);
        assert(cont->l.list.count == 4);
        assert(cont->p.present == MyChoice5_PR_s2);
        assert(cont->w.present == MyChoice1_PR_b);
        ASN_STRUCT_FREE(asn_DEF_Container, cont);
        text = "{\"v\":null,\"l\":[],\"five\":{\"a\":1,\"b\":true},\"w\":{\"b\":\"s\"}}";
        cont = round_trip(&asn_DEF_Container, text, text);
        assert(!cont->o);
        ASN_STRUCT_FREE(asn_DEF_Container, cont);
    }
    puts("PASS: UNWRAPPED choices as components, in a SEQUENCE OF, NAME and NOT UNWRAPPED");
    return 0;
}
