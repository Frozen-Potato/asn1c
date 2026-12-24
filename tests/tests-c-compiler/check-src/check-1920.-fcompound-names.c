/*
 * CANONICAL-XER writes an element with an empty value as the XML
 * empty-element tag (X.693 9.1.4, X.680 16.5 and 17.8); BASIC-XER keeps the
 * pair of tags (1920-xer-empty-element-OK). Both forms are read. An output
 * callback that fails at its n-th call, for every n until the encoder succeeds
 * without reaching it, gives encoded == -1 with the failed type and a
 * structure_ptr that can be printed.
 */
#undef  NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "Nil.h"
#include "Octets.h"
#include "Bits.h"
#include "Utf.h"
#include "Ascii.h"
#include "Bmp.h"
#include "Universal.h"
#include "Teletex.h"
#include "Numeric.h"
#include "Descriptor.h"
#include "Holder.h"
#include "Nulls.h"
#include "Strings.h"
#include "Numbers.h"
#include "NumberSet.h"
#include "OctetSet.h"
#include "UtfSet.h"
#include "ListSet.h"
#include "Seq.h"
#include "Unordered.h"
#include "Hollow.h"
#include "Pick.h"
#include "Picks.h"
#include "Nested.h"
#include "Grouped.h"
#include "GroupedDefaults.h"
#include "Defaults.h"
#include "Reference.h"
#include "Embedded.h"
#include "Open.h"

struct sink {
    char buf[1024];
    size_t len;
    int calls;
    int fail_at;    /* 0: never */
};

static int
sink_cb(const void *data, size_t size, void *key) {
    struct sink *s = key;

    s->calls++;
    if(s->calls == s->fail_at) return -1;
    assert(size < sizeof(s->buf) - s->len);
    if(size) memcpy(s->buf + s->len, data, size);
    s->len += size;
    s->buf[s->len] = '\0';
    return 0;
}

static int
discard_cb(const void *data, size_t size, void *key) {
    (void)data;
    (void)size;
    (void)key;
    return 0;
}

/*
 * The canonical and the basic encoding of the value which the (input) holds.
 * BASIC-XER is as it was before the empty-element tag was introduced.
 */
static const struct {
    const asn_TYPE_descriptor_t *td;
    const char *input;
    const char *canonical;
    const char *basic;
} cases[] = {
    {&asn_DEF_Nil, "<Nil></Nil>", "<Nil/>", "<Nil></Nil>\n"},
    {&asn_DEF_Octets, "<Octets></Octets>", "<Octets/>", "<Octets></Octets>\n"},
    {&asn_DEF_Octets, "<Octets>00</Octets>", "<Octets>00</Octets>",
     "<Octets>00</Octets>\n"},
    {&asn_DEF_Bits, "<Bits></Bits>", "<Bits/>", "<Bits>\n    \n</Bits>\n"},
    {&asn_DEF_Utf, "<Utf></Utf>", "<Utf/>", "<Utf></Utf>\n"},
    /* Content which is only white-space or only escapes is not empty */
    {&asn_DEF_Utf, "<Utf> </Utf>", "<Utf> </Utf>", "<Utf> </Utf>\n"},
    {&asn_DEF_Utf, "<Utf><nul/></Utf>", "<Utf><nul/></Utf>",
     "<Utf><nul/></Utf>\n"},
    {&asn_DEF_Ascii, "<Ascii></Ascii>", "<Ascii/>", "<Ascii></Ascii>\n"},
    {&asn_DEF_Ascii, "<Ascii><nul/><soh/></Ascii>",
     "<Ascii><nul/><soh/></Ascii>", "<Ascii><nul/><soh/></Ascii>\n"},
    {&asn_DEF_Bmp, "<Bmp></Bmp>", "<Bmp/>", "<Bmp></Bmp>\n"},
    {&asn_DEF_Universal, "<Universal></Universal>", "<Universal/>",
     "<Universal></Universal>\n"},
    {&asn_DEF_Teletex, "<Teletex></Teletex>", "<Teletex/>",
     "<Teletex></Teletex>\n"},
    {&asn_DEF_Numeric, "<Numeric></Numeric>", "<Numeric/>",
     "<Numeric></Numeric>\n"},
    {&asn_DEF_Descriptor, "<Descriptor></Descriptor>", "<Descriptor/>",
     "<Descriptor></Descriptor>\n"},
    {&asn_DEF_Holder, "<Holder><z></z></Holder>", "<Holder><z/></Holder>",
     "<Holder>\n    <z></z>\n</Holder>\n"},
    {&asn_DEF_Nulls, "<Nulls></Nulls>", "<Nulls/>", "<Nulls>\n</Nulls>\n"},
    {&asn_DEF_Nulls, "<Nulls><NULL/><NULL/></Nulls>",
     "<Nulls><NULL/><NULL/></Nulls>",
     "<Nulls>\n        <NULL/>\n        <NULL/>\n</Nulls>\n"},
    {&asn_DEF_Strings, "<Strings></Strings>", "<Strings/>",
     "<Strings>\n</Strings>\n"},
    {&asn_DEF_Strings,
     "<Strings><OCTET_STRING></OCTET_STRING>"
     "<OCTET_STRING>AB</OCTET_STRING></Strings>",
     "<Strings><OCTET_STRING/><OCTET_STRING>AB</OCTET_STRING></Strings>",
     "<Strings>\n    <OCTET_STRING></OCTET_STRING>\n"
     "    <OCTET_STRING>AB</OCTET_STRING>\n</Strings>\n"},
    {&asn_DEF_Numbers, "<Numbers></Numbers>", "<Numbers/>",
     "<Numbers>\n</Numbers>\n"},
    {&asn_DEF_NumberSet, "<NumberSet></NumberSet>", "<NumberSet/>",
     "<NumberSet>\n</NumberSet>\n"},
    /*
     * X.693 9.7: sorted as the encodings are written, "<o/>" before
     * "<o>00</o>" because '/' is below '>'.
     */
    {&asn_DEF_OctetSet, "<OctetSet><o>FF</o><o>00</o><o></o></OctetSet>",
     "<OctetSet><o/><o>00</o><o>FF</o></OctetSet>",
     "<OctetSet>\n    <o>FF</o>\n    <o>00</o>\n    <o></o>\n</OctetSet>\n"},
    {&asn_DEF_UtfSet,
     "<UtfSet><UTF8String>0</UTF8String><UTF8String></UTF8String>"
     "<UTF8String> </UTF8String></UtfSet>",
     "<UtfSet><UTF8String/><UTF8String> </UTF8String>"
     "<UTF8String>0</UTF8String></UtfSet>",
     "<UtfSet>\n    <UTF8String>0</UTF8String>\n"
     "    <UTF8String></UTF8String>\n    <UTF8String> </UTF8String>\n"
     "</UtfSet>\n"},
    {&asn_DEF_ListSet,
     "<ListSet><SEQUENCE_OF><INTEGER>1</INTEGER></SEQUENCE_OF>"
     "<SEQUENCE_OF></SEQUENCE_OF></ListSet>",
     "<ListSet><SEQUENCE_OF/>"
     "<SEQUENCE_OF><INTEGER>1</INTEGER></SEQUENCE_OF></ListSet>",
     "<ListSet>\n    <SEQUENCE_OF>\n        <INTEGER>1</INTEGER>\n"
     "    </SEQUENCE_OF>\n    <SEQUENCE_OF>\n    </SEQUENCE_OF>\n"
     "</ListSet>\n"},
    {&asn_DEF_Seq, "<Seq></Seq>", "<Seq/>", "<Seq>\n</Seq>\n"},
    {&asn_DEF_Seq, "<Seq><b></b></Seq>", "<Seq><b/></Seq>",
     "<Seq>\n    <b></b>\n</Seq>\n"},
    {&asn_DEF_Unordered, "<Unordered></Unordered>", "<Unordered/>",
     "<Unordered>\n</Unordered>\n"},
    {&asn_DEF_Unordered, "<Unordered><b></b></Unordered>",
     "<Unordered><b/></Unordered>",
     "<Unordered>\n    <b></b>\n</Unordered>\n"},
    {&asn_DEF_Hollow, "<Hollow></Hollow>", "<Hollow/>", "<Hollow>\n</Hollow>\n"},
    {&asn_DEF_Pick, "<Pick><z></z></Pick>", "<Pick><z/></Pick>",
     "<Pick>\n    <z></z>\n</Pick>\n"},
    {&asn_DEF_Pick, "<Pick><o></o></Pick>", "<Pick><o/></Pick>",
     "<Pick>\n    <o></o>\n</Pick>\n"},
    {&asn_DEF_Pick, "<Pick><c><y></y></c></Pick>", "<Pick><c><y/></c></Pick>",
     "<Pick>\n    <c>\n        <y></y>\n    </c>\n</Pick>\n"},
    {&asn_DEF_Pick, "<Pick><s></s></Pick>", "<Pick><s/></Pick>",
     "<Pick>\n    <s>\n    </s>\n</Pick>\n"},
    {&asn_DEF_Pick, "<Pick><l></l></Pick>", "<Pick><l/></Pick>",
     "<Pick>\n    <l>\n    </l>\n</Pick>\n"},
    {&asn_DEF_Picks, "<Picks></Picks>", "<Picks/>", "<Picks>\n</Picks>\n"},
    {&asn_DEF_Picks, "<Picks><z></z></Picks>", "<Picks><z/></Picks>",
     "<Picks>\n        <z></z>\n    \n</Picks>\n"},
    {&asn_DEF_Nested, "<Nested><s><l></l><t></t><e></e></s></Nested>",
     "<Nested><s><l/><t/><e/></s></Nested>",
     "<Nested>\n    <s>\n        <l>\n        </l>\n        <t>\n        </t>\n"
     "        <e>\n        </e>\n    </s>\n</Nested>\n"},
    {&asn_DEF_Nested,
     "<Nested><s><l><UTF8String></UTF8String></l><t><NULL/></t><e></e></s>"
     "</Nested>",
     "<Nested><s><l><UTF8String/></l><t><NULL/></t><e/></s></Nested>",
     "<Nested>\n    <s>\n        <l>\n            <UTF8String></UTF8String>\n"
     "        </l>\n        <t>\n                <NULL/>\n        </t>\n"
     "        <e>\n        </e>\n    </s>\n</Nested>\n"},
    {&asn_DEF_Grouped, "<Grouped></Grouped>", "<Grouped/>",
     "<Grouped>\n</Grouped>\n"},
    {&asn_DEF_Grouped, "<Grouped><c></c></Grouped>", "<Grouped><c/></Grouped>",
     "<Grouped>\n    <c></c>\n</Grouped>\n"},
    /* The absent group of DEFAULT components: their empty defaults */
    {&asn_DEF_GroupedDefaults, "<GroupedDefaults></GroupedDefaults>",
     "<GroupedDefaults><b/><c/></GroupedDefaults>",
     "<GroupedDefaults>\n</GroupedDefaults>\n"},
    {&asn_DEF_Defaults, "<Defaults></Defaults>",
     "<Defaults><s/><o/><b/></Defaults>",
     "<Defaults>\n    <s></s>\n    <o></o>\n    <b>\n        \n    </b>\n"
     "</Defaults>\n"},
    {&asn_DEF_Reference,
     "<Reference><direct-reference>1.2.3</direct-reference>"
     "<encoding><octet-aligned></octet-aligned></encoding></Reference>",
     "<Reference><direct-reference>1.2.3</direct-reference>"
     "<encoding><octet-aligned/></encoding></Reference>",
     "<Reference>\n    <direct-reference>1.2.3</direct-reference>\n"
     "    <encoding>\n        <octet-aligned></octet-aligned>\n"
     "    </encoding>\n</Reference>\n"},
    {&asn_DEF_Embedded,
     "<Embedded><identification><fixed></fixed></identification>"
     "<data-value></data-value></Embedded>",
     "<Embedded><identification><fixed/></identification><data-value/>"
     "</Embedded>",
     "<Embedded>\n    <identification>\n        <fixed></fixed>\n"
     "    </identification>\n    <data-value></data-value>\n</Embedded>\n"},
    {&asn_DEF_Open, "<Open><id>1</id><v><NULL></NULL></v></Open>",
     "<Open><id>1</id><v><NULL/></v></Open>",
     "<Open>\n    <id>1</id>\n    <v>\n        <NULL></NULL>\n    </v>\n"
     "</Open>\n"},
    {&asn_DEF_Open,
     "<Open><id>2</id><v><OCTET_STRING></OCTET_STRING></v></Open>",
     "<Open><id>2</id><v><OCTET_STRING/></v></Open>",
     "<Open>\n    <id>2</id>\n    <v>\n        <OCTET_STRING></OCTET_STRING>\n"
     "    </v>\n</Open>\n"},
    {&asn_DEF_Open, "<Open><id>3</id><v><SEQUENCE_OF></SEQUENCE_OF></v></Open>",
     "<Open><id>3</id><v><SEQUENCE_OF/></v></Open>",
     "<Open>\n    <id>3</id>\n    <v>\n        <SEQUENCE_OF>\n"
     "        </SEQUENCE_OF>\n    </v>\n</Open>\n"},
};

static void *
decode(const asn_TYPE_descriptor_t *td, const char *xml) {
    void *value = 0;
    asn_dec_rval_t rval = xer_decode(0, td, &value, xml, strlen(xml));

    if(rval.code != RC_OK) {
        fprintf(stderr, "%s refused: %s\n", td->name, xml);
        assert(rval.code == RC_OK);
    }
    return value;
}

static void
check_same(const asn_TYPE_descriptor_t *td, const void *value,
           const char *xml) {
    void *again = decode(td, xml);

    assert(td->op->compare_struct(td, value, again) == 0);
    ASN_STRUCT_FREE(*td, again);
}

static void
check_encoding(const asn_TYPE_descriptor_t *td, const void *value,
               enum xer_encoder_flags_e flags, const char *expected) {
    static struct sink s;
    asn_enc_rval_t er;
    int n;

    memset(&s, 0, sizeof(s));
    er = xer_encode(td, value, flags, sink_cb, &s);
    if(er.encoded == -1 || strcmp(s.buf, expected)) {
        fprintf(stderr, "%s: \"%s\", expected \"%s\"\n", td->name, s.buf,
                expected);
    }
    assert(er.encoded != -1);
    assert(strcmp(s.buf, expected) == 0);
    assert((size_t)er.encoded == s.len);

    for(n = 1;; n++) {
        memset(&s, 0, sizeof(s));
        s.fail_at = n;
        er = xer_encode(td, value, flags, sink_cb, &s);
        if(s.calls < n) break;
        assert(er.encoded == -1);
        assert(er.failed_type && er.failed_type->name);
        if(er.structure_ptr) {
            er.failed_type->op->print_struct(er.failed_type, er.structure_ptr,
                                             1, discard_cb, 0);
        }
    }
    assert(er.encoded != -1 && strcmp(s.buf, expected) == 0);
}

int
main(void) {
    size_t i;

    for(i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        const asn_TYPE_descriptor_t *td = cases[i].td;
        void *value = decode(td, cases[i].input);

        check_encoding(td, value, XER_F_CANONICAL, cases[i].canonical);
        check_encoding(td, value, XER_F_BASIC, cases[i].basic);
        check_same(td, value, cases[i].canonical);
        check_same(td, value, cases[i].basic);

        ASN_STRUCT_FREE(*td, value);
    }

    printf("OK: %zu cases\n", sizeof(cases) / sizeof(cases[0]));
    return 0;
}
