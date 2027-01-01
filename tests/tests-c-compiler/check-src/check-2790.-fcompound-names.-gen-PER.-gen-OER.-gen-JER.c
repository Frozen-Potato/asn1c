/*
 * A DEFAULT "Type : Value" of an open type which a component relation selects
 * a type for (module 2790). The member is filled, and left out by DER and the
 * canonical PER and OER (X.690 11.5, X.691 19.5, X.696 16), only where the
 * identifier selects the type of the DEFAULT by a row which permits its value
 * (X.680 25.12, X.682 10.20). CANONICAL-XER writes it there (X.693 9.6.3).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <T.h>
#include <U.h>
#include <V.h>
#include <W.h>
#include <X.h>
#include <Y.h>

static const enum asn_transfer_syntax syntaxes[] = {
    ATS_DER, ATS_UNALIGNED_CANONICAL_PER, ATS_ALIGNED_CANONICAL_PER,
    ATS_CANONICAL_OER, ATS_CANONICAL_XER, ATS_JER_MINIFIED};
#define SYNTAXES (sizeof(syntaxes) / sizeof(syntaxes[0]))

static int has_t(const void *p) { return ((const T_t *)p)->a != 0; }
static int has_u(const void *p) { return ((const U_t *)p)->a != 0; }
static int has_v(const void *p) { return ((const V_t *)p)->a != 0; }
static int has_w(const void *p) {
    const W_t *w = (const W_t *)p;
    return w->ext1 && w->ext1->a;
}
static int has_x(const void *p) { return ((const X_t *)p)->in.a != 0; }
static int has_y(const void *p) { return ((const Y_t *)p)->a != 0; }

struct vec {
    const asn_TYPE_descriptor_t *td;
    int (*has)(const void *);
    const char *ber;            /* what is decoded */
    int present;                /* whether the member then is there */
    const char *out[SYNTAXES];  /* hex for the binary ones */
};

#define VEC(T, t) &asn_DEF_##T, has_##t

static const struct vec vectors[] = {
    {VEC(T, t), "3003800101", 1,
     {"3003800101", "008080", "000101", "000101",
      "<T><id>1</id><a><INTEGER>5</INTEGER></a></T>",
      "{\"id\":1}"}},
    {VEC(T, t), "3008800101A103020105", 1,
     {"3003800101", "008080", "000101", "000101",
      "<T><id>1</id><a><INTEGER>5</INTEGER></a></T>",
      "{\"id\":1}"}},
    {VEC(T, t), "3008800101A103020106", 1,
     {"3008800101a103020106", "808080e000", "80010101c0", "8001010106",
      "<T><id>1</id><a><INTEGER>6</INTEGER></a></T>",
      "{\"id\":1,\"a\":6}"}},
    {VEC(T, t), "3003800102", 0,
     {"3003800102", "008100", "000102", "000102",
      "<T><id>2</id></T>",
      "{\"id\":2}"}},
    {VEC(T, t), "3008800102A10302010C", 1,
     {"3008800102a10302010c", "8081009000", "8001020120", "800102010c",
      "<T><id>2</id><a><INTEGER>12</INTEGER></a></T>",
      "{\"id\":2,\"a\":12}"}},
    {VEC(T, t), "3003800103", 1,
     {"3003800103", "008180", "000103", "000103",
      "<T><id>3</id><a><INTEGER>5</INTEGER></a></T>",
      "{\"id\":3}"}},
    {VEC(T, t), "3008800103A103020106", 1,
     {"3008800103a103020106", "808181008300", "800103020106", "800103020106",
      "<T><id>3</id><a><INTEGER>6</INTEGER></a></T>",
      "{\"id\":3,\"a\":6}"}},
    {VEC(T, t), "3003800104", 0,
     {"3003800104", "008200", "000104", "000104",
      "<T><id>4</id></T>",
      "{\"id\":4}"}},
    {VEC(T, t), "3008800104A1030101FF", 1,
     {"3008800104a1030101ff", "808200c000", "8001040180", "80010401ff",
      "<T><id>4</id><a><BOOLEAN><true/></BOOLEAN></a></T>",
      "{\"id\":4,\"a\":true}"}},
    {VEC(T, t), "3003800105", 0,
     {"3003800105", "008280", "000105", "000105",
      "<T><id>5</id></T>",
      "{\"id\":5}"}},
    {VEC(T, t), "3003800109", 0,
     {"3003800109", "008480", "000109", "000109",
      "<T><id>9</id></T>",
      "{\"id\":9}"}},
    {VEC(U, u), "3003800105", 1,
     {"3003800105", "008280", "000105", "000105",
      "<U><id>5</id><a><Sq><x>3</x><y><true/></y></Sq></a></U>",
      "{\"id\":5}"}},
    {VEC(U, u), "300A800105A1053003800103", 1,
     {"3003800105", "008280", "000105", "000105",
      "<U><id>5</id><a><Sq><x>3</x><y><true/></y></Sq></a></U>",
      "{\"id\":5}"}},
    {VEC(U, u), "300D800105A1083006800103810100", 1,
     {"300d800105a1083006800103810100", "808281c040c000", "8001050480010300", "8001050480010300",
      "<U><id>5</id><a><Sq><x>3</x><y><false/></y></Sq></a></U>",
      "{\"id\":5,\"a\":{\"x\":3,\"y\":false}}"}},
    {VEC(U, u), "3003800103", 0,
     {"3003800103", "008180", "000103", "000103",
      "<U><id>3</id></U>",
      "{\"id\":3}"}},
    {VEC(V, v), "3003810101", 1,
     {"3003810101", "008080", "000101", "000101",
      "<V><a><INTEGER>5</INTEGER></a><id>1</id></V>",
      "{\"id\":1}"}},
    {VEC(V, v), "3008A003020105810101", 1,
     {"3003810101", "008080", "000101", "000101",
      "<V><a><INTEGER>5</INTEGER></a><id>1</id></V>",
      "{\"id\":1}"}},
    {VEC(V, v), "3008A003020106810101", 1,
     {"3008a003020106810101", "80e0008080", "8001c00101", "8001060101",
      "<V><a><INTEGER>6</INTEGER></a><id>1</id></V>",
      "{\"a\":6,\"id\":1}"}},
    {VEC(V, v), "3003810104", 0,
     {"3003810104", "008200", "000104", "000104",
      "<V><id>4</id></V>",
      "{\"id\":4}"}},
    {VEC(W, w), "3003800101", 0,
     {"3003800101", "008080", "000101", "000101",
      "<W><id>1</id><a><INTEGER>5</INTEGER></a></W>",
      "{\"id\":1}"}},
    {VEC(W, w), "30068001018101FF", 1,
     {"30068001018101ff", "80808080d000", "8001010101a0", "8001010207800280ff",
      "<W><id>1</id><b><true/></b><a><INTEGER>5</INTEGER></a></W>",
      "{\"id\":1,\"b\":true}"}},
    {VEC(W, w), "300B8001018101FFA203020106", 1,
     {"300b8001018101ffa203020106", "80808081f01c0000", "8001010103e001c0", "80010102078004c0ff0106",
      "<W><id>1</id><b><true/></b><a><INTEGER>6</INTEGER></a></W>",
      "{\"id\":1,\"b\":true,\"a\":6}"}},
    {VEC(W, w), "30068001048101FF", 0,
     {"30068001048101ff", "80820080d000", "8001040101a0", "8001040207800280ff",
      "<W><id>4</id><b><true/></b></W>",
      "{\"id\":4,\"b\":true}"}},
    {VEC(X, x), "3005800101A100", 1,
     {"3005800101a100", "010100", "010100", "010100",
      "<X><id>1</id><in><a><INTEGER>5</INTEGER></a></in></X>",
      "{\"id\":1,\"in\":{}}"}},
    {VEC(X, x), "300A800101A105A003020106", 1,
     {"300a800101a105a003020106", "010180e000", "01018001c0", "0101800106",
      "<X><id>1</id><in><a><INTEGER>6</INTEGER></a></in></X>",
      "{\"id\":1,\"in\":{\"a\":6}}"}},
    {VEC(X, x), "3005800104A100", 0,
     {"3005800104a100", "010400", "010400", "010400",
      "<X><id>4</id><in/></X>",
      "{\"id\":4,\"in\":{}}"}},
    {VEC(Y, y), "3103810101", 1,
     {"3103810101", "008080", "000101", "000101",
      "<Y><a><INTEGER>5</INTEGER></a><id>1</id></Y>",
      "{\"id\":1}"}},
    {VEC(Y, y), "3108A003020106810101", 1,
     {"3108a003020106810101", "80e0008080", "8001c00101", "8001060101",
      "<Y><a><INTEGER>6</INTEGER></a><id>1</id></Y>",
      "{\"a\":6,\"id\":1}"}},
    {VEC(Y, y), "3103810104", 0,
     {"3103810104", "008200", "000104", "000104",
      "<Y><id>4</id></Y>",
      "{\"id\":4}"}},
};

static size_t unhex(const char *s, unsigned char *out) {
    size_t n = 0;
    unsigned v;
    for(; *s; s += 2) {
        assert(sscanf(s, "%2x", &v) == 1);
        out[n++] = v;
    }
    return n;
}

static void encode(const asn_TYPE_descriptor_t *td, const void *p,
                   size_t s, char *out, size_t size) {
    unsigned char buf[1024];
    asn_enc_rval_t er =
        asn_encode_to_buffer(0, syntaxes[s], td, p, buf, sizeof(buf));
    ssize_t i;

    assert(er.encoded >= 0 && (size_t)er.encoded < sizeof(buf));
    assert((size_t)er.encoded * 2 < size);
    if(syntaxes[s] == ATS_CANONICAL_XER || syntaxes[s] == ATS_JER_MINIFIED) {
        memcpy(out, buf, er.encoded);
        out[er.encoded] = 0;
    } else {
        for(i = 0; i < er.encoded; i++) sprintf(out + 2 * i, "%02x", buf[i]);
    }
}

static void check_vector(const struct vec *v) {
    unsigned char in[256];
    size_t n = unhex(v->ber, in);
    void *p = 0;
    asn_dec_rval_t rv = ber_decode(0, v->td, &p, in, n);
    char text[2048];
    size_t s, r;

    assert(rv.code == RC_OK && rv.consumed == n);
    if(v->has(p) != v->present) {
        fprintf(stderr, "%s %s: present %d\n", v->td->name, v->ber,
                v->has(p));
        assert(0);
    }
    assert(asn_check_constraints(v->td, p, 0, 0) == 0);
    for(s = 0; s < SYNTAXES; s++) {
        unsigned char buf[1024];
        void *q = 0;
        asn_enc_rval_t er;

        encode(v->td, p, s, text, sizeof(text));
        if(strcmp(text, v->out[s])) {
            fprintf(stderr, "%s %s [%zu]: %s, expected %s\n", v->td->name,
                    v->ber, s, text, v->out[s]);
            assert(0);
        }
        /* its decoder gives the same value, the DEFAULT filled in */
        er = asn_encode_to_buffer(0, syntaxes[s], v->td, p, buf, sizeof(buf));
        rv = asn_decode(0, syntaxes[s], v->td, &q, buf, er.encoded);
        assert(rv.code == RC_OK);
        /* (CANONICAL-XER has the absent [[ ]] group's DEFAULT present) */
        assert(v->has(q) == v->present
               || (syntaxes[s] == ATS_CANONICAL_XER && v->td == &asn_DEF_W));
        assert(v->td->op->compare_struct(v->td, p, q) == 0);
        for(r = 0; r < SYNTAXES; r++) {
            char again[2048];
            encode(v->td, q, r, again, sizeof(again));
            assert(!strcmp(again, v->out[r]));
        }
        ASN_STRUCT_FREE(*v->td, q);
    }
    ASN_STRUCT_FREE(*v->td, p);
}

/* Every value the generator makes is encoded and read back the same */
static void check_random(const asn_TYPE_descriptor_t *td) {
    int i, made = 0;

    for(i = 0; i < 100; i++) {
        void *p = 0;
        size_t s;

        if(asn_random_fill(td, &p, 64) || asn_check_constraints(td, p, 0, 0)) {
            ASN_STRUCT_FREE(*td, p);
            continue;
        }
        made++;
        for(s = 0; s < SYNTAXES; s++) {
            unsigned char buf[2048];
            void *q = 0;
            asn_enc_rval_t er = asn_encode_to_buffer(0, syntaxes[s], td, p,
                                                     buf, sizeof(buf));
            asn_dec_rval_t rv;
            assert(er.encoded >= 0);
            rv = asn_decode(0, syntaxes[s], td, &q, buf, er.encoded);
            assert(rv.code == RC_OK);
            assert(td->op->compare_struct(td, p, q) == 0);
            ASN_STRUCT_FREE(*td, q);
        }
        assert(asn_fprint(stderr, td, p) == 0 || i);
        ASN_STRUCT_FREE(*td, p);
    }
    assert(made > 50);
}

int main(void) {
    size_t i;

    for(i = 0; i < sizeof(vectors) / sizeof(vectors[0]); i++)
        check_vector(&vectors[i]);
    check_random(&asn_DEF_T);
    check_random(&asn_DEF_U);
    check_random(&asn_DEF_V);
    check_random(&asn_DEF_W);
    check_random(&asn_DEF_X);
    check_random(&asn_DEF_Y);
    return 0;
}
