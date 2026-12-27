/*
 * Each id of the open type uses its own constraint (octets by X.691, X.696).
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <asn_application.h>
#include <T.h>

#define TABLE \
 { &asn_DEF_T, "<T><id>1</id><v><INTEGER>3</INTEGER></v></T>", 0, "01010160", "01010160", "01010103" }, \
 { &asn_DEF_T, "<T><id>1</id><v><INTEGER>6</INTEGER></v></T>", 1, NULL, NULL, NULL }, \
 { &asn_DEF_T, "<T><id>2</id><v><INTEGER>5</INTEGER></v></T>", 0, "010201A0", "010201A0", "01020105" }, \
 { &asn_DEF_T, "<T><id>2</id><v><INTEGER>3</INTEGER></v></T>", 1, NULL, NULL, NULL }, \
 { &asn_DEF_T, "<T><id>3</id><v><INTEGER>5</INTEGER></v></T>", 0, "01030150", "01030150", "0103020105" }, \
 { &asn_DEF_T, "<T><id>4</id><v><INTEGER>0</INTEGER></v></T>", 0, "010401A0", "010401A0", "01040100" }, \
 { &asn_DEF_T, "<T><id>4</id><v><INTEGER>5</INTEGER></v></T>", 1, NULL, NULL, NULL }, \
 { &asn_DEF_T, "<T><id>5</id><v><INTEGER>0</INTEGER></v></T>", 0, "01050100", "01050100", "01050100" }, \
 { &asn_DEF_T, "<T><id>5</id><v><INTEGER>3</INTEGER></v></T>", 1, NULL, NULL, NULL }, \
 { &asn_DEF_T, "<T><id>6</id><v><INTEGER>3</INTEGER></v></T>", 0, "01060160", "01060160", "01060103" }, \
 { &asn_DEF_T, "<T><id>6</id><v><INTEGER>6</INTEGER></v></T>", 1, NULL, NULL, NULL }, \
 { &asn_DEF_T, "<T><id>7</id><v><ENUMERATED><b/></ENUMERATED></v></T>", 0, "01070180", "01070180", "01070101" }, \
 { &asn_DEF_T, "<T><id>8</id><v><ENUMERATED><b/></ENUMERATED></v></T>", 0, "01080140", "01080140", "01080101" }, \
 { &asn_DEF_T, "<T><id>9</id><v><OCTET_STRING>AB</OCTET_STRING></v></T>", 0, "0109025580", "01090200AB", "01090201AB" }, \
 { &asn_DEF_T, "<T><id>9</id><v><OCTET_STRING>ABCDEF</OCTET_STRING></v></T>", 1, NULL, NULL, NULL }, \
 { &asn_DEF_T, "<T><id>10</id><v><OCTET_STRING>AB</OCTET_STRING></v></T>", 0, "010A022AC0", "010A0200AB", "010A0201AB" }, \
 { &asn_DEF_T, "<T><id>11</id><v><BIT_STRING>101</BIT_STRING></v></T>", 0, "010B01A0", "010B01A0", "010B01A0" }, \
 { &asn_DEF_T, "<T><id>11</id><v><BIT_STRING>1</BIT_STRING></v></T>", 1, NULL, NULL, NULL }, \
 { &asn_DEF_T, "<T><id>12</id><v><BIT_STRING>101</BIT_STRING></v></T>", 0, "010C0150", "010C0150", NULL }, \
 { &asn_DEF_T, "<T><id>13</id><v><IA5String>b</IA5String></v></T>", 0, NULL, NULL, "010D020162" }, \
 { &asn_DEF_T, "<T><id>13</id><v><IA5String>c</IA5String></v></T>", 1, NULL, NULL, NULL }, \
 { &asn_DEF_T, "<T><id>14</id><v><IA5String>b</IA5String></v></T>", 0, NULL, NULL, "010E020162" }, \
 { &asn_DEF_T, "<T><id>14</id><v><IA5String>c</IA5String></v></T>", 1, NULL, NULL, NULL },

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
