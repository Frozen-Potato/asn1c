#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <SeqAllNull.h>
#include <SeqOpen.h>
#include <SetAllNull.h>
#include <SetOpen.h>

static void
check_seq_all_null(const char *json, int expect_grp1) {
    SeqAllNull_t *v = NULL;
    char out[512];
    asn_dec_rval_t d = asn_decode(NULL, ATS_JER, &asn_DEF_SeqAllNull, (void **)&v,
                                  json, strlen(json));
    asn_enc_rval_t e;
    assert(d.code == RC_OK && d.consumed == strlen(json));
    assert(v != NULL);
    assert(v->optInt == NULL);
    assert(v->defInt != NULL && *v->defInt == 7);
    assert(v->optBool == NULL);
    assert(v->defBool != NULL && *v->defBool != 0);
    assert(v->optStr == NULL);
    assert(v->defStr != NULL && v->defStr->size == 2
           && memcmp(v->defStr->buf, "hi", 2) == 0);
    assert(v->optSeq == NULL);
    assert(v->optSeqOf == NULL);
    assert(v->optChoice == NULL);
    assert(v->optEnum == NULL);
    assert(v->defEnum != NULL && *v->defEnum == InnerEnum_b);
    assert(v->optReal == NULL);
    assert(v->optBit == NULL);
    assert(v->optOct == NULL);
    assert(v->optNull != NULL);
    assert(v->mandInt == 42);
    assert(v->extOptInt == NULL);
    assert(v->extDefInt != NULL && *v->extDefInt == 9);
    if(expect_grp1) {
        assert(v->ext1 != NULL);
        assert(v->ext1->grpOptInt != NULL && *v->ext1->grpOptInt == 5);
        assert(v->ext1->grpDefInt != NULL && *v->ext1->grpDefInt == 11);
    } else {
        assert(v->ext1 == NULL);
    }
    assert(v->ext2 == NULL);

    e = asn_encode_to_buffer(NULL, ATS_JER_MINIFIED, &asn_DEF_SeqAllNull, v,
                             out, sizeof(out));
    assert(e.encoded > 0 && (size_t)e.encoded < sizeof(out));
    out[e.encoded] = '\0';
    if(expect_grp1) {
        assert(strcmp(out, "{\"optNull\":null,\"mandInt\":42,\"grpOptInt\":5}") == 0);
    } else {
        assert(strcmp(out, "{\"optNull\":null,\"mandInt\":42}") == 0);
    }
    ASN_STRUCT_FREE(asn_DEF_SeqAllNull, v);
}

static void
check_set_all_null(const char *json) {
    SetAllNull_t *v = NULL;
    char out[512];
    asn_dec_rval_t d = asn_decode(NULL, ATS_JER, &asn_DEF_SetAllNull, (void **)&v,
                                  json, strlen(json));
    asn_enc_rval_t e;
    assert(d.code == RC_OK && d.consumed == strlen(json));
    assert(v != NULL);
    assert(v->optInt == NULL);
    assert(v->defInt != NULL && *v->defInt == 7);
    assert(v->optBool == NULL);
    assert(v->optStr == NULL);
    assert(v->optSeq == NULL);
    assert(v->optChoice == NULL);
    assert(v->optEnum == NULL);
    assert(v->optNull != NULL);
    assert(v->mandInt == 42);
    assert(v->extOptInt == NULL);
    assert(v->extDefInt != NULL && *v->extDefInt == 9);

    e = asn_encode_to_buffer(NULL, ATS_JER_MINIFIED, &asn_DEF_SetAllNull, v,
                             out, sizeof(out));
    assert(e.encoded > 0 && (size_t)e.encoded < sizeof(out));
    out[e.encoded] = '\0';
    assert(strcmp(out, "{\"optNull\":null,\"mandInt\":42}") == 0);
    ASN_STRUCT_FREE(asn_DEF_SetAllNull, v);
}

static void
refuse_jer(const asn_TYPE_descriptor_t *td, const char *json) {
    void *v = NULL;
    asn_dec_rval_t d = asn_decode(NULL, ATS_JER, td, &v, json, strlen(json));
    assert(d.code == RC_FAIL);
    ASN_STRUCT_FREE(*td, v);
}

int
main(void) {
    const char *seq_min =
        "{\"optInt\":null,\"defInt\":null,\"optBool\":null,\"defBool\":null,"
        "\"optStr\":null,\"defStr\":null,\"optSeq\":null,\"optSeqOf\":null,"
        "\"optChoice\":null,\"optEnum\":null,\"defEnum\":null,\"optReal\":null,"
        "\"optBit\":null,\"optOct\":null,\"optNull\":null,\"mandInt\":42,"
        "\"extOptInt\":null,\"extDefInt\":null,\"grpOptInt\":null,"
        "\"grpDefInt\":null,\"grp2OptInt\":null}";
    const char *seq_ind =
        "{\n"
        "  \"optInt\": null,\n"
        "  \"defInt\": null,\n"
        "  \"optNull\": null,\n"
        "  \"mandInt\": 42,\n"
        "  \"grpOptInt\": 5,\n"
        "  \"grpDefInt\": null\n"
        "}\n";
    const char *set_min =
        "{\"optInt\":null,\"defInt\":null,\"optBool\":null,\"optStr\":null,"
        "\"optSeq\":null,\"optChoice\":null,\"optEnum\":null,\"optNull\":null,"
        "\"mandInt\":42,\"extOptInt\":null,\"extDefInt\":null}";
    const char *set_ind =
        "{\n"
        "  \"mandInt\" : 42 ,\n"
        "  \"optInt\" : null ,\n"
        "  \"defInt\" : null ,\n"
        "  \"optNull\" : null\n"
        "}";

    check_seq_all_null(seq_min, 0);
    check_seq_all_null(seq_ind, 1);
    check_set_all_null(set_min);
    check_set_all_null(set_ind);

    /* Open type: NULL alternative accepts null; INTEGER alternative refuses null. */
    {
        SeqOpen_t *so = NULL;
        const char *j = "{\"id\":1,\"val\":null}";
        assert(asn_decode(NULL, ATS_JER, &asn_DEF_SeqOpen, (void **)&so,
                          j, strlen(j)).code == RC_OK);
        assert(so->val != NULL && so->val->present == val_PR_NULL);
        ASN_STRUCT_FREE(asn_DEF_SeqOpen, so);
    }
    refuse_jer(&asn_DEF_SeqOpen, "{\"id\":2,\"val\":null}");

    {
        SetOpen_t *so = NULL;
        const char *j = "{\"sid\":1,\"sval\":null}";
        assert(asn_decode(NULL, ATS_JER, &asn_DEF_SetOpen, (void **)&so,
                          j, strlen(j)).code == RC_OK);
        assert(so->sval != NULL && so->sval->present == sval_PR_NULL);
        ASN_STRUCT_FREE(asn_DEF_SetOpen, so);
    }
    refuse_jer(&asn_DEF_SetOpen, "{\"sid\":2,\"sval\":null}");

    /* Mandatory member as null must fail; duplicate keys with null must fail. */
    refuse_jer(&asn_DEF_SeqAllNull, "{\"mandInt\":null}");
    refuse_jer(&asn_DEF_SeqAllNull, "{\"mandInt\":42,\"optInt\":null,\"optInt\":1}");
    refuse_jer(&asn_DEF_SeqAllNull, "{\"mandInt\":42,\"optInt\":null,\"optInt\":null}");
    refuse_jer(&asn_DEF_SetAllNull, "{\"mandInt\":null}");
    refuse_jer(&asn_DEF_SetAllNull, "{\"mandInt\":42,\"optInt\":null,\"optInt\":1}");
    refuse_jer(&asn_DEF_SetAllNull, "{\"mandInt\":42,\"optInt\":null,\"optInt\":null}");

    puts("PASS: Row 411 JER null for absent OPTIONAL/DEFAULT members (SEQUENCE & SET)");
    return 0;
}
