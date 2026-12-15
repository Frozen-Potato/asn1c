/*
 * X.697 27.3.4: a JSON null is read as an absent OPTIONAL member only when
 * the type of the member cannot take null itself. An UNWRAPPED choice with
 * a NULL alternative, and an extensible UNWRAPPED choice, read the null as
 * their own value; a wrapped choice and an INTEGER read it as absent.
 */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <S.h>
#include <T.h>

static S_t *
decode_S(const char *json) {
    S_t *v = NULL;
    asn_dec_rval_t d = asn_decode(NULL, ATS_JER, &asn_DEF_S, (void **)&v,
                                  json, strlen(json));
    assert(d.code == RC_OK && d.consumed == strlen(json));
    assert(v && v->m == 1);
    return v;
}

int
main(void) {
    S_t *s;
    T_t *t = NULL;
    asn_dec_rval_t d;
    char out[128];
    asn_enc_rval_t e;
    const char *tin = "{\"u\":null,\"w\":null,\"m\":1}";

    /* u: the null is the NULL alternative, kept and written again. */
    s = decode_S("{\"u\":null,\"m\":1}");
    assert(s->u && s->u->present == U_PR_n);
    e = asn_encode_to_buffer(NULL, ATS_JER_MINIFIED, &asn_DEF_S, s, out, sizeof(out));
    assert(e.encoded == (ssize_t)strlen("{\"u\":null,\"m\":1}"));
    assert(memcmp(out, "{\"u\":null,\"m\":1}", (size_t)e.encoded) == 0);
    ASN_STRUCT_FREE(asn_DEF_S, s);

    /* ue: extensible UNWRAPPED, null may be a later alternative: present. */
    s = decode_S("{\"ue\":null,\"m\":1}");
    assert(s->ue != NULL);
    ASN_STRUCT_FREE(asn_DEF_S, s);

    /* w (wrapped choice) and x (INTEGER): null means absent. */
    s = decode_S("{\"w\":null,\"x\":null,\"m\":1}");
    assert(s->w == NULL && s->x == NULL && s->u == NULL);
    ASN_STRUCT_FREE(asn_DEF_S, s);

    /* The same in a SET. */
    d = asn_decode(NULL, ATS_JER, &asn_DEF_T, (void **)&t, tin, strlen(tin));
    assert(d.code == RC_OK);
    assert(t->u && t->u->present == U_PR_n && t->w == NULL && t->m == 1);
    ASN_STRUCT_FREE(asn_DEF_T, t);

    printf("PASS: X.697 27.3.4 null of an UNWRAPPED choice member\n");
    return 0;
}
