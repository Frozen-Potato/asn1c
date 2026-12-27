/*
 * TypeFromObject and ValueFromObject (X.681 15.1).
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <asn_application.h>
#include <A.h>
#include <B.h>
#include <C.h>
#include <D.h>
#include <E.h>
#include <L.h>
#include <LF.h>
#include <N.h>
#include <G.h>
#include <I.h>
#include <K.h>

#define TABLE \
 { &asn_DEF_A, "<A>5</A>", 0, "A0", "A0", "05" }, \
 { &asn_DEF_A, "<A>8</A>", 1, NULL,NULL,NULL }, \
 { &asn_DEF_B, "<B>5</B>", 0, "A0", "A0", "05" }, \
 { &asn_DEF_C, "<C>2</C>", 0, "80", "80", "02" }, \
 { &asn_DEF_C, "<C>4</C>", 1, NULL,NULL,NULL }, \
 { &asn_DEF_D, "<D>9</D>", 0, "12", "12", "09" }, \
 { &asn_DEF_E, "<E><true/></E>", 0, "80", "80", "FF" }, \
 { &asn_DEF_L, "<L><INTEGER>1</INTEGER><INTEGER>2</INTEGER></L>", 0, "0228", "0228", "01020102" }, \
 { &asn_DEF_LF, "<LF><Foo>9</Foo></LF>", 0, "0112", "0112", "010109" }, \
 { &asn_DEF_N, "<N><a>5</a><c><x>9</x></c></N>", 0, "A9", "A9", "050009" }, \
 { &asn_DEF_G, "<G><b>3</b></G>", 0, "30", "30", "0003" }, \
 { &asn_DEF_G, "<G><a>6</a><b>3</b></G>", 0, "808330", "80010660", "80010603" }, \
 { &asn_DEF_G, "<G><b>6</b></G>", 1, NULL,NULL,NULL }, \
 { &asn_DEF_I, "<I><a>5</a><n>2</n></I>", 0, "A8", "A8", "0502" }, \
 { &asn_DEF_K, "<K><a>5</a></K>", 0, "A0", "A0", "05" },

struct tv { const asn_TYPE_descriptor_t *td; const char *xml; int bad; const char *uper, *aper, *oer; };
static const struct tv tvs[] = { TABLE };
static int fails;
static const struct { enum asn_transfer_syntax s; const char *n; } syn[] = {
    { ATS_UNALIGNED_BASIC_PER, "uper" }, { ATS_ALIGNED_BASIC_PER, "aper" },
    { ATS_BASIC_OER, "oer" }, { ATS_DER, "der" }, { ATS_BASIC_XER, "xer" }, { ATS_JER, "jer" } };
int main(int ac, char **av) {
    (void)ac;
    (void)av;
    for(size_t i = 0; i < sizeof(tvs)/sizeof(tvs[0]); i++) {
        const struct tv *t = &tvs[i];
        void *st = NULL;
        asn_dec_rval_t r = asn_decode(0, ATS_BASIC_XER, t->td, &st, t->xml, strlen(t->xml));
        if(r.code != RC_OK) { printf("%zu xer input %s\n", i, t->xml); fails++; continue; }
        int bad = asn_check_constraints(t->td, st, 0, 0) != 0;
        if(bad != t->bad) { printf("%zu constraint %s: %d\n", i, t->xml, bad); fails++; }
        for(int k = 0; !t->bad && k < 6; k++) {
#ifdef ASN_DISABLE_JER_SUPPORT
            if(syn[k].s == ATS_JER) continue;
#endif
            unsigned char buf[512]; char hex[1100] = "";
            asn_enc_rval_t e = asn_encode_to_buffer(0, syn[k].s, t->td, st, buf, sizeof(buf));
            if(e.encoded < 0 || e.encoded > (ssize_t)sizeof(buf)) { printf("%zu %s encode %s\n", i, syn[k].n, t->xml); fails++; continue; }
            for(ssize_t n = 0; n < e.encoded; n++) sprintf(hex + 2*n, "%02X", buf[n]);
            const char *want = k == 0 ? t->uper : k == 1 ? t->aper : k == 2 ? t->oer : NULL;
            if(want && strcmp(want, hex)) { printf("%zu %s %s: got %s want %s\n", i, syn[k].n, t->xml, hex, want); fails++; }
            void *back = NULL;
            r = asn_decode(0, syn[k].s, t->td, &back, buf, e.encoded);
            if(r.code != RC_OK || t->td->op->compare_struct(t->td, st, back)) { printf("%zu %s decode %s (%s)\n", i, syn[k].n, t->xml, hex); fails++; }
            else if(asn_check_constraints(t->td, back, 0, 0)) { printf("%zu %s constraint after decode %s\n", i, syn[k].n, t->xml); fails++; }
            ASN_STRUCT_FREE(*t->td, back);
        }
        ASN_STRUCT_FREE(*t->td, st);
    }
    printf("%zu values, %d failures\n", sizeof(tvs)/sizeof(tvs[0]), fails);
    assert(fails == 0);
    return 0;
}
