/*
 * A value without contents octets has no encoding (1996-no-contents-octets-OK):
 * INTEGER and ENUMERATED (X.690 8.3.1) and OBJECT IDENTIFIER (8.19.2). The
 * encoders fail and name the type. A RELATIVE-OID may be empty (8.20.2).
 */
#undef  NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "Num.h"
#include "Color.h"
#include "Oid.h"
#include "Rel.h"
#include "Seq.h"
#include "Nums.h"
#include "Oids.h"
#include "Cho.h"

static const enum asn_transfer_syntax syntaxes[] = {
    ATS_DER, ATS_BASIC_OER, ATS_CANONICAL_OER, ATS_UNALIGNED_BASIC_PER,
    ATS_ALIGNED_BASIC_PER};

/*
 * The first "count" of the syntaxes: DER and OER refuse all of these; PER
 * refuses an INTEGER, but not an ENUMERATED or OBJECT IDENTIFIER like this.
 */
#define DER_OER 3
#define ALL (sizeof(syntaxes) / sizeof(syntaxes[0]))

static void
refused(const asn_TYPE_descriptor_t *td, const void *v, size_t count) {
    unsigned char out[64];
    size_t i;

    for(i = 0; i < count; i++) {
        asn_enc_rval_t er =
            asn_encode_to_buffer(0, syntaxes[i], td, v, out, sizeof(out));
        if(er.encoded != -1) {
            fprintf(stderr, "%s syntax %d: encoded %zd\n", td->name,
                    syntaxes[i], er.encoded);
            assert(!"Must be refused");
        }
        assert(er.failed_type != 0);
        assert(er.structure_ptr != 0);
    }
}

/* The empty INTEGER_t / OBJECT_IDENTIFIER_t forms */
static void
check_empty(INTEGER_t *i, ENUMERATED_t *c, OBJECT_IDENTIFIER_t *o) {
    static uint8_t one[2] = {0x2b, 0};
    int form;

    for(form = 0; form < 3; form++) {
        /* zeroed; a buffer of size 0; a size without a buffer */
        uint8_t *buf = form == 1 ? one : 0;
        size_t size = form == 2 ? 1 : 0;
        INTEGER_t keep_i = *i;
        ENUMERATED_t keep_c = *c;
        OBJECT_IDENTIFIER_t keep_o = *o;
        Seq_t seq;
        Cho_t cho;
        Nums_t nums;
        Oids_t oids;
        INTEGER_t *pn;
        OBJECT_IDENTIFIER_t *po;

        i->buf = c->buf = o->buf = buf;
        i->size = c->size = o->size = size;
        refused(&asn_DEF_Num, i, ALL);
        refused(&asn_DEF_Color, c, DER_OER);
        refused(&asn_DEF_Oid, o, DER_OER);

        /* one bad component at a time */
        memset(&seq, 0, sizeof(seq));
        seq.i = *i;
        seq.c = keep_c;
        seq.o = keep_o;
        refused(&asn_DEF_Seq, &seq, ALL);
        seq.i = keep_i;
        seq.c = *c;
        refused(&asn_DEF_Seq, &seq, DER_OER);
        seq.c = keep_c;
        seq.o = *o;
        refused(&asn_DEF_Seq, &seq, DER_OER);

        memset(&cho, 0, sizeof(cho));
        cho.present = Cho_PR_i;
        cho.choice.i = *i;
        refused(&asn_DEF_Cho, &cho, ALL);
        cho.present = Cho_PR_c;
        cho.choice.c = *c;
        refused(&asn_DEF_Cho, &cho, DER_OER);
        cho.present = Cho_PR_o;
        cho.choice.o = *o;
        refused(&asn_DEF_Cho, &cho, DER_OER);

        memset(&nums, 0, sizeof(nums));
        pn = i;
        nums.list.array = &pn;
        nums.list.count = nums.list.size = 1;
        refused(&asn_DEF_Nums, &nums, ALL);

        memset(&oids, 0, sizeof(oids));
        po = o;
        oids.list.array = &po;
        oids.list.count = oids.list.size = 1;
        refused(&asn_DEF_Oids, &oids, DER_OER);

        *i = keep_i;
        *c = keep_c;
        *o = keep_o;
    }
}

int
main() {
    static uint8_t one[1] = {0x01}, arc[1] = {0x2b};
    static const unsigned char der[] = {0x0d, 0x00};
    INTEGER_t i;
    ENUMERATED_t c;
    OBJECT_IDENTIFIER_t o;
    RELATIVE_OID_t r;
    unsigned char out[16];
    asn_enc_rval_t er;

    memset(&i, 0, sizeof(i));
    memset(&c, 0, sizeof(c));
    memset(&o, 0, sizeof(o));
    memset(&r, 0, sizeof(r));
    i.buf = one, i.size = 1;
    c.buf = one, c.size = 1;
    o.buf = arc, o.size = 1;
    check_empty(&i, &c, &o);

    er = asn_encode_to_buffer(0, ATS_DER, &asn_DEF_Rel, &r, out, sizeof(out));
    assert(er.encoded == 2 && !memcmp(out, der, 2));
    er = asn_encode_to_buffer(0, ATS_CANONICAL_OER, &asn_DEF_Rel, &r, out,
                              sizeof(out));
    assert(er.encoded == 1 && out[0] == 0);
    return 0;
}
