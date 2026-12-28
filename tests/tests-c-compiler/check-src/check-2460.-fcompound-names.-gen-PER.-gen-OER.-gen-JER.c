/*
 * 2460: the types of all rows which a component relation with no UNIQUE
 * field selects are decoded, checked and encoded (X.682 10.19, 10.20).
 */
#undef NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <A.h>
#include <B.h>
#include <C.h>
#include <L.h>
#include <O.h>
#include <E.h>
#include <D.h>
#include <F.h>
#include <H.h>
#include <Rec.h>
#include <N.h>
#include <P.h>
#include <Ch.h>
#include <G.h>

static int bad;
struct S { enum asn_transfer_syntax s; const char *n; int split; };
static struct S S[] = { {ATS_DER, "DER", 1}, {ATS_CANONICAL_OER, "OER", 0},
  {ATS_UNALIGNED_CANONICAL_PER, "UPER", 0}, {ATS_ALIGNED_CANONICAL_PER, "APER", 0},
  {ATS_BASIC_XER, "XER", 1}, {ATS_CANONICAL_XER, "CXER", 1}, {ATS_JER_MINIFIED, "JER", 1} };

static char *cx(const asn_TYPE_descriptor_t *td, void *st) {
    asn_encode_to_new_buffer_result_t r = asn_encode_to_new_buffer(0, ATS_CANONICAL_XER, td, st);
    if(!r.buffer) return strdup("(unencodable)");
    char *s = strndup(r.buffer, r.result.encoded); free(r.buffer); return s;
}
static enum asn_transfer_syntax dsyn(enum asn_transfer_syntax s) { return s == ATS_DER ? ATS_BER : s; }
static int ws(const unsigned char *p, size_t n) { for(; n; n--) if(!strchr(" \t\r\n", p[n - 1])) return 0; return 1; }

/* DER to indefinite length */
static size_t indef(const unsigned char *p, size_t len, unsigned char *o) {
    size_t i = 0, w = 0;
    while(i < len) {
        size_t t = i++, l, j;
        if((p[t] & 0x1f) == 0x1f) { while(p[i] & 0x80) i++; i++; }
        size_t tl = i - t;
        l = p[i++];
        if(l & 0x80) { size_t n = l & 0x7f; for(l = 0, j = 0; j < n; j++) l = l << 8 | p[i++]; }
        memcpy(o + w, p + t, tl); w += tl;
        if(p[t] & 0x20) { o[w++] = 0x80; w += indef(p + i, l, o + w); o[w++] = 0; o[w++] = 0; }
        else { if(l > 127) { o[w++] = 0x82; o[w++] = l >> 8; o[w++] = l; } else o[w++] = l; memcpy(o + w, p + i, l); w += l; }
        i += l;
    }
    return w;
}

static void decode_all(const char *name, const struct S *s, const asn_TYPE_descriptor_t *td,
                       const unsigned char *buf, size_t len, const char *want) {
    void *st = 0;
    asn_dec_rval_t r = asn_decode(0, dsyn(s->s), td, &st, buf, len);
    char *got = r.code == RC_OK ? cx(td, st) : 0;
    char err[200]; size_t el = sizeof err;
    if(r.code != RC_OK || strcmp(got, want)) { bad++; printf("FAIL %s %s: rc %d got %s want %s\n", name, s->n, r.code, got ? got : "-", want); }
    else if(asn_check_constraints(td, st, err, &el)) { bad++; printf("FAIL %s %s: check %s\n", name, s->n, err); }
    free(got); ASN_STRUCT_FREE(*td, st);
    int nsplit = 0, first = -1;
    for(size_t n = 0; n < len; n++) {
        if(n && ws(buf + n, len - n)) break;
        st = 0;
        unsigned char *part = malloc(n ? n : 1); memcpy(part, buf, n);
        r = asn_decode(0, dsyn(s->s), td, &st, part, n);
        free(part);
        if(r.code == RC_OK) { bad++; printf("FAIL %s %s: %zu of %zu octets decode\n", name, s->n, n, len); }
        if(s->split && r.code == RC_WMORE) {
            size_t c = r.consumed, rest = len - c;
            unsigned char *q = malloc(rest); memcpy(q, buf + c, rest);
            r = asn_decode(0, dsyn(s->s), td, &st, q, rest);
            got = r.code == RC_OK ? cx(td, st) : 0;
            if(r.code != RC_OK || strcmp(got, want)) { if(first < 0) first = n; nsplit++; }
            free(got); free(q);
        }
        ASN_STRUCT_FREE(*td, st);
    }
    if(nsplit) bad++;
    if(nsplit) printf("SPLIT %s %s: %d of %zu split points fail (first %d)\n", name, s->n, nsplit, len, first);
}

static void roundtrip(const char *name, const asn_TYPE_descriptor_t *td, void *st) {
    char *want = cx(td, st);
    for(size_t i = 0; i < sizeof S / sizeof S[0]; i++) {
        asn_encode_to_new_buffer_result_t e = asn_encode_to_new_buffer(0, S[i].s, td, st);
        if(!e.buffer) { bad++; printf("FAIL %s %s: does not encode\n", name, S[i].n); continue; }
        decode_all(name, &S[i], td, e.buffer, e.result.encoded, want);
        if(S[i].s == ATS_DER) {
            unsigned char ind[4096];
            size_t n = indef(e.buffer, e.result.encoded, ind);
            static struct S B = { ATS_DER, "BER-indef", 1 };
            decode_all(name, &B, td, ind, n, want);
        }
        free(e.buffer);
    }
    free(want);
}

static void val(const char *name, const asn_TYPE_descriptor_t *td, const char *xer, int ok) {
    void *st = 0;
    asn_dec_rval_t r = asn_decode(0, ATS_BASIC_XER, td, &st, xer, strlen(xer));
    if(!ok) {
        char err[200]; size_t el = sizeof err;
        if(r.code == RC_OK && !asn_check_constraints(td, st, err, &el)) { char *g = cx(td, st); bad++; printf("FAIL %s: accepted %s\n", name, g); free(g); }
    } else if(r.code != RC_OK) { bad++; printf("FAIL %s: XER input not decoded\n", name); }
    else roundtrip(name, td, st);
    ASN_STRUCT_FREE(*td, st);
}
#define V(T, name, body) val(name, &asn_DEF_##T, "<" #T ">" body "</" #T ">", 1)
#define N(T, name, body) val(name, &asn_DEF_##T, "<" #T ">" body "</" #T ">", 0)

/* BER and JER inputs of no selected type are refused */
static void
refused(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax s,
        const void *p, size_t n) {
    void *st = 0;
    asn_dec_rval_t r = asn_decode(0, s, td, &st, p, n);
    assert(r.code != RC_OK);
    ASN_STRUCT_FREE(*td, st);
}

int
main(void) {
    {
        L_t *l = calloc(1, sizeof *l);
        struct L__l__Member *e = calloc(1, sizeof *e);
        l->k = 5; e->present = L__l__Member_PR_INTEGER;
        e->choice.INTEGER = 2;
        ASN_SEQUENCE_ADD(&l->l.list, e);
        roundtrip("L-program", &asn_DEF_L, l);
        ASN_STRUCT_FREE(asn_DEF_L, l);
    }
    V(A, "A-bool", "<k>5</k><t><BOOLEAN><true/></BOOLEAN></t>");
    V(A, "A-int", "<k>5</k><t><INTEGER>3</INTEGER></t>");
    V(A, "A-null", "<k>6</k><t><NULL/></t>");
    N(A, "A-none", "<k>5</k><t><NULL/></t>");
    N(A, "A-badkey", "<k>7</k><t><NULL/></t>");
    N(A, "A-other", "<k>6</k><t><INTEGER>3</INTEGER></t>");
    {
        A_t a; memset(&a, 0, sizeof a);
        a.k = 5; a.t.present = A__t_PR_INTEGER;
        a.t.choice.INTEGER = 3;
        char err[200]; size_t el = sizeof err;
        if(asn_check_constraints(&asn_DEF_A, &a, err, &el)) { bad++; printf("FAIL program fill: %s\n", err); }
        roundtrip("A-program", &asn_DEF_A, &a);
        /* a type of no selected row */
        a.t.present = A__t_PR_NULL;
        el = sizeof err;
        if(!asn_check_constraints(&asn_DEF_A, &a, err, &el)) { bad++; printf("FAIL program NULL passes\n"); }
        /* the selector: signature and result as before, the first row */
        asn_type_selector_result_t s = asn_DEF_A.elements[1].type_selector(&asn_DEF_A, &a);
        if(s.presence_index != A__t_PR_BOOLEAN) { bad++; printf("FAIL selector %u\n", s.presence_index); }
    }
    V(B, "B-3", "<k>1</k><t><INTEGER>3</INTEGER></t>");
    V(B, "B-15", "<k>1</k><t><INTEGER>15</INTEGER></t>");
    V(C, "C-s1", "<k>1</k><t><S1><a>AABB</a><b/></S1></t>");
    V(C, "C-s2", "<k>1</k><t><S2><a>AABB</a><b><c>CCDD</c></b></S2></t>");
    V(C, "C-s3", "<k>1</k><t><S3><a>AABB</a><b><UTF8String>xy</UTF8String><UTF8String>z</UTF8String></b></S3></t>");
    N(C, "C-none", "<k>1</k><t><S4><a>AABB</a></S4></t>");
    V(L, "L-bool", "<k>5</k><l><OPEN_TYPE><BOOLEAN><true/></BOOLEAN></OPEN_TYPE></l><m><OPEN_TYPE><BOOLEAN><false/></BOOLEAN></OPEN_TYPE></m>");
    V(L, "L-int", "<k>5</k><l><OPEN_TYPE><INTEGER>1</INTEGER></OPEN_TYPE><OPEN_TYPE><INTEGER>2</INTEGER></OPEN_TYPE></l><m><OPEN_TYPE><INTEGER>7</INTEGER></OPEN_TYPE></m>");
    V(L, "L-mix", "<k>5</k><l><OPEN_TYPE><BOOLEAN><true/></BOOLEAN></OPEN_TYPE><OPEN_TYPE><INTEGER>2</INTEGER></OPEN_TYPE></l><m><OPEN_TYPE><INTEGER>7</INTEGER></OPEN_TYPE><OPEN_TYPE><BOOLEAN><true/></BOOLEAN></OPEN_TYPE></m>");
    N(L, "L-none", "<k>5</k><l><OPEN_TYPE><NULL/></OPEN_TYPE></l><m></m>");
    V(O, "O-int", "<k>5</k><t><INTEGER>3</INTEGER></t><z>9</z>");
    V(O, "O-bool", "<k>5</k><t><BOOLEAN><true/></BOOLEAN></t>");
    V(O, "O-absent", "<k>5</k><z>9</z>");
    V(E, "E-int", "<k>5</k><t><INTEGER>3</INTEGER></t>");
    V(E, "E-bool", "<k>5</k><t><BOOLEAN><false/></BOOLEAN></t>");
    V(D, "D-bool", "<a>1</a><b>2</b><t><BOOLEAN><true/></BOOLEAN></t>");
    V(D, "D-int", "<a>1</a><b>2</b><t><INTEGER>4</INTEGER></t>");
    N(D, "D-none", "<a>1</a><b>2</b><t><NULL/></t>");
    V(F, "F-2b", "<k>2</k><t><BOOLEAN><true/></BOOLEAN></t>");
    V(F, "F-4b", "<k>4</k><t><BOOLEAN><true/></BOOLEAN></t>");
    V(F, "F-4i", "<k>4</k><t><INTEGER>6</INTEGER></t>");
    V(F, "F-8i", "<k>8</k><t><INTEGER>6</INTEGER></t>");
    V(F, "F-8n", "<k>8</k><t><NULL/></t>");
    N(F, "F-4n", "<k>4</k><t><NULL/></t>");
    V(H, "H-bool", "<u>1</u><j>7</j><t><BOOLEAN><true/></BOOLEAN></t>");
    V(H, "H-int", "<u>2</u><j>7</j><t><INTEGER>5</INTEGER></t>");
    N(H, "H-bad", "<u>3</u><j>7</j><t><NULL/></t>");
    V(Rec, "R-bool", "<k>1</k><t><BOOLEAN><true/></BOOLEAN></t>");
    V(Rec, "R-rec", "<k>1</k><t><Rec><k>1</k><t><Rec><k>1</k><t><BOOLEAN><true/></BOOLEAN></t></Rec></t></Rec></t>");
    V(Rec, "R-rec0", "<k>1</k><t><Rec><k>1</k></Rec></t>");
    V(N, "N-int", "<inner><t><INTEGER>3</INTEGER></t></inner><k>5</k>");
    V(N, "N-bool", "<inner><t><BOOLEAN><true/></BOOLEAN></t></inner><k>5</k>");
    V(P, "P-mix", "<l><OPEN_TYPE><INTEGER>3</INTEGER></OPEN_TYPE><OPEN_TYPE><BOOLEAN><true/></BOOLEAN></OPEN_TYPE></l><k>5</k>");
    V(Ch, "Ch-int", "<k>5</k><c><t><INTEGER>3</INTEGER></t></c>");
    V(G, "G-int", "<k>5</k><t><INTEGER>3</INTEGER></t>");
    refused(&asn_DEF_A, ATS_BER, "\x30\x07\x80\x01\x05\xa1\x02\x05\x00", 9);
    refused(&asn_DEF_A, ATS_BER, "\x30\x08\x80\x01\x05\xa1\x03\x04\x01\x00", 10);
    refused(&asn_DEF_A, ATS_JER, "{\"k\":5,\"t\":\"x\"}", 13);
    assert(bad == 0);
    return 0;
}
