/*
 * Instance names of two modules; a defined value type.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <asn_application.h>
#include <A.h>
#include <P.h>
#include <Q.h>
#include <TG1.h>

#define TABLE \
 { &asn_DEF_A, "<A><type>1</type><func><INTEGER>50</INTEGER></func></A>", 0, "010164", "010164", "010132" }, \
 { &asn_DEF_A, "<A><type>2</type><func><BOOLEAN><true/></BOOLEAN></func></A>", 0, "020180", "020180", "0201FF" }, \
 { &asn_DEF_A, "<A><type>1</type><func><INTEGER>101</INTEGER></func></A>", 1, NULL,NULL,NULL }, \
 { &asn_DEF_TG1, "<TG1><id>2</id></TG1>", 0, "02", "02", "02" }, \
 { &asn_DEF_TG1, "<TG1><id>3</id></TG1>", 1, NULL,NULL,NULL }, \
 { &asn_DEF_P, "<P><id>1</id><c><reject/></c><v><INTEGER>5</INTEGER></v></P>", 0, NULL,NULL,NULL }, \
 { &asn_DEF_P, "<P><id>2</id><c><ignore/></c><v><BOOLEAN><true/></BOOLEAN></v></P>", 0, NULL,NULL,NULL }, \
 { &asn_DEF_P, "<P><id>1</id><c><ignore/></c><v><INTEGER>5</INTEGER></v></P>", 1, NULL,NULL,NULL }, \
 { &asn_DEF_Q, "<Q><id>1</id><c><reject/></c></Q>", 0, NULL,NULL,NULL }, \
 { &asn_DEF_Q, "<Q><id>2</id></Q>", 0, NULL,NULL,NULL }, \
 { &asn_DEF_Q, "<Q><id>2</id><c><reject/></c></Q>", 1, NULL,NULL,NULL },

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
