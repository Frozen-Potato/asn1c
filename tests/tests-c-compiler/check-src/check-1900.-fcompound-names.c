/*
 * DER encoding of NULL values and an output callback that fails
 * (1900-der-failing-output-OK). The callback fails at its n-th call, for
 * every n until the encoder succeeds without reaching it. Every failing n
 * must give encoded == -1 with the failed type set: no abort.
 * The expected octets are worked out from X.690 (8.8: NULL, 8.14: tags,
 * 8.10 and 8.12: SEQUENCE OF and SET OF, 8.13: CHOICE).
 */
#undef  NDEBUG
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "Nothing.h"
#include "ImpNothing.h"
#include "ExpNothing.h"
#include "SeqNothing.h"
#include "SetNothing.h"
#include "ListNothing.h"
#include "BagNothing.h"
#include "PickNothing.h"
#include "WrapNothing.h"

struct sink {
    unsigned char buf[128];
    size_t len;
    int calls;
    int fail_at;    /* 0: never */
};

static int
sink_cb(const void *data, size_t size, void *key) {
    struct sink *s = key;

    s->calls++;
    if(s->calls == s->fail_at) return -1;
    assert(size <= sizeof(s->buf) - s->len);
    if(size) memcpy(s->buf + s->len, data, size);
    s->len += size;
    return 0;
}

/* der_encode() and asn_encode(); how is 0 for the former */
static void
fail_every_call(const asn_TYPE_descriptor_t *td, const void *value,
                enum asn_transfer_syntax how,
                const unsigned char *want, size_t want_len) {
    static struct sink s;
    int n;

    for(n = 1;; n++) {
        asn_enc_rval_t er;

        s.len = 0;
        s.calls = 0;
        s.fail_at = n;
        errno = 0;
        if(how) {
            er = asn_encode(0, how, td, value, sink_cb, &s);
        } else {
            er = der_encode(td, value, sink_cb, &s);
        }
        if(s.calls < n) {
            /* The callback did not get as far as its failing call */
            assert(er.encoded == (ssize_t)want_len);
            assert(s.len == want_len);
            assert(memcmp(s.buf, want, want_len) == 0);
            break;
        }
        assert(er.encoded == -1);
        assert(er.failed_type);
        assert(er.failed_type->op->der_encoder);
        assert(er.structure_ptr);
        if(how) assert(errno == EIO);
    }
    assert(n > 1);
}

static void
check(const asn_TYPE_descriptor_t *td, const void *value,
      const void *want, size_t want_len) {
    fprintf(stderr, "%s, %d octets\n", td->name, (int)want_len);
    fail_every_call(td, value, (enum asn_transfer_syntax)0, want, want_len);
    fail_every_call(td, value, ATS_DER, want, want_len);
    fail_every_call(td, value, ATS_BER, want, want_len);
}

#define CHECK(type, value, octets) \
    check(&asn_DEF_##type, value, octets, sizeof(octets) - 1)

int
main(void) {
    NULL_t nothing = 0;
    NULL_t *two[3];
    SeqNothing_t seq;
    SetNothing_t set;
    ListNothing_t list;
    BagNothing_t bag;
    PickNothing_t pick;

    /* the NULL type of the skeletons, then the tagged ones */
    CHECK(NULL, &nothing, "\x05\x00");
    CHECK(Nothing, &nothing, "\x05\x00");
    CHECK(ImpNothing, &nothing, "\x45\x00");
    CHECK(ExpNothing, &nothing, "\xa3\x02\x05\x00");

    memset(&seq, 0, sizeof(seq));
    CHECK(SeqNothing, &seq,
          "\x30\x08" "\x05\x00" "\x80\x00" "\xa1\x02\x05\x00");
    seq.d = &nothing;
    CHECK(SeqNothing, &seq,
          "\x30\x0a" "\x05\x00" "\x80\x00" "\xa1\x02\x05\x00" "\x82\x00");

    /* SET: the components in the order of their tags */
    memset(&set, 0, sizeof(set));
    CHECK(SetNothing, &set, "\x31\x04" "\x05\x00" "\x80\x00");

    two[0] = two[1] = two[2] = &nothing;
    memset(&list, 0, sizeof(list));
    list.list.array = two;
    list.list.count = 3;
    list.list.size = 3;
    CHECK(ListNothing, &list, "\x30\x06" "\x05\x00\x05\x00\x05\x00");
    memset(&bag, 0, sizeof(bag));
    bag.list.array = two;
    bag.list.count = 2;
    bag.list.size = 2;
    CHECK(BagNothing, &bag, "\x31\x04" "\x05\x00\x05\x00");

    memset(&pick, 0, sizeof(pick));
    pick.present = PickNothing_PR_n;
    CHECK(PickNothing, &pick, "\x05\x00");
    CHECK(WrapNothing, &pick, "\xa4\x02\x05\x00");
    pick.present = PickNothing_PR_t;
    CHECK(PickNothing, &pick, "\x80\x00");
    CHECK(WrapNothing, &pick, "\xa4\x02\x80\x00");
    pick.present = PickNothing_PR_e;
    CHECK(PickNothing, &pick, "\xa1\x02\x05\x00");
    CHECK(WrapNothing, &pick, "\xa4\x04\xa1\x02\x05\x00");

    return 0;
}
