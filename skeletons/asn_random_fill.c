/*
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>.
 * All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <asn_random_fill.h>
#include <constr_TYPE.h>
#include <asn_ioc.h>
#include <xer_decoder.h>

#ifdef	_WIN32
/* The Windows C runtime has no random(3), and its rand() has 15 bits only. */
static long
asn__win_random(void) {
    return (long)((((uint64_t)rand() << 30) ^ ((uint64_t)rand() << 15)
                   ^ (uint64_t)rand())
                  & 0x7fffffffU);
}
#define	random()	asn__win_random()
#define	ASN__RANDOM_MAX	0x7fffffff
#else
#define	ASN__RANDOM_MAX	RAND_MAX
#endif

static int
asn__ioc_count_cb(const void *buffer, size_t size, void *key) {
    (void)buffer;
    *(size_t *)key += size;
    return 0;
}

/* A cell that holds a value random filling can draw (see asn_ioc.h) */
static int
asn__ioc_drawable(const asn_ioc_cell_t *cell) {
    if(!cell->value_sptr) return 0;
    if(cell->cell_kind == aioc__xer_value) return 1;
    return cell->cell_kind == aioc__value && cell->type_descriptor;
}

/*
 * Make *sptr (a filled value of td) the value of the cell: the cell holds a
 * value laid out as td lays out the member, as the table checks compare them
 * (see asn1c_C.c, emit_table_key_function). It is encoded and decoded, which
 * needs no knowledge of the structure of td. Returns 0 if it is done.
 */
static int
asn__ioc_set_value(const asn_TYPE_descriptor_t *td, void *st,
                   const asn_ioc_cell_t *cell) {
    asn_enc_rval_t er;
    asn_dec_rval_t dr;
    uint8_t *buf;
    void *ptr = st;
    size_t size = 0;

    if(cell->cell_kind == aioc__xer_value) {
        /* The value is the XER document in the cell (a SEQUENCE, SET, ... id) */
        if(!td->op->xer_decoder) return -1;
        ASN_STRUCT_RESET(*td, st);
        dr = td->op->xer_decoder(&asn_xer_mark_base_ctx, td, &ptr, "d",
                                 cell->value_sptr,
                                 strlen((const char *)cell->value_sptr));
        return (dr.code == RC_OK && ptr == st) ? 0 : -1;
    }

    if(!td->op->der_encoder || !td->op->ber_decoder) return -1;
    er = der_encode(td, cell->value_sptr, asn__ioc_count_cb, &size);
    if(er.encoded <= 0) return -1;
    buf = (uint8_t *)MALLOC(size);
    if(!buf) return -1;
    er = der_encode_to_buffer(td, cell->value_sptr, buf, size);
    if(er.encoded != (ssize_t)size) {
        FREEMEM(buf);
        return -1;
    }
    ASN_STRUCT_RESET(*td, st);
    dr = ber_decode(0, td, &ptr, buf, size);
    FREEMEM(buf);
    if(dr.code != RC_OK || ptr != st || dr.consumed != size) return -1;
    return cell->type_descriptor->op->compare_struct(cell->type_descriptor, st,
                                                     cell->value_sptr)
           ? -1 : 0;
}

/*
 * Make st (a filled value of td) the value of the cell of the column of key
 * that holds value_sptr, which a type selector gave: the value of the row
 * a component relation constraint ({S}{@id}) selects. Returns 0 if it is done.
 */
int
asn_random_fill_cell(const asn_TYPE_descriptor_t *td, void *st,
                     const asn_ioc_key_t *key, const void *value_sptr) {
    size_t row;

    if(!key || !key->set || !value_sptr || !st) return -1;
    for(row = 0; row < key->set->rows_count; row++) {
        const asn_ioc_cell_t *cell =
            &key->set->rows[row * key->set->columns_count + key->column];
        if(cell->value_sptr == value_sptr && asn__ioc_drawable(cell))
            return asn__ioc_set_value(td, st, cell);
    }
    return -1;
}

const asn_encoding_constraints_t *
asn_random_fill_constraints(const asn_TYPE_descriptor_t *td,
                            const asn_encoding_constraints_t *constr,
                            asn_encoding_constraints_t *tmp) {
    if(!constr) return 0;
    if(constr->per_constraints
       || !td->encoding_constraints.per_constraints)
        return constr;
    *tmp = *constr;
    tmp->per_constraints = td->encoding_constraints.per_constraints;
    if(!tmp->oer_constraints)
        tmp->oer_constraints = td->encoding_constraints.oer_constraints;
    return tmp;
}

/* The first members of OCTET_STRING_t, whose header may not be there */
struct asn__rfill_octets {
    uint8_t *buf;
    size_t size;
};

/*
 * Where the constraint of a type or member lists its values (X.680 51.2),
 * make *sptr one of them and return 1.
 */
static int
asn__rfill_listed(const asn_TYPE_descriptor_t *td, void **sptr,
                  const asn_encoding_constraints_t *constr,
                  size_t max_length) {
    asn_constr_check_f *check = td->encoding_constraints.general_constraints;
    asn_value_fill_t fill = {0, 0, 0, 0, 0};
    size_t fit = 0;
    asn_codec_ctx_t codec_ctx;
    asn_dec_rval_t dr;
    const char *text;
    void *st = *sptr;
    size_t i, first;

    if(!td->op->xer_decoder) return 0;
    if(constr && constr->general_constraints)
        constr->general_constraints(td, 0, asn_value_fill_request, &fill);
    if(!fill.count && check)
        check(td, 0, asn_value_fill_request, &fill);
    if(!fill.count) return 0;
    for(i = 0; i < fill.others; i++)
        if(fill.least[i] <= max_length) fit++;
    if(fit && (size_t)asn_random_between(1, fill.count + fit) > fill.count)
        return 0;    /* Another part of the union */

    /*
     * A listed value may be excluded by the rest of the constraint (EXCEPT,
     * an intersection, SIZE): from a random one on, the first which passes.
     */
    first = asn_random_between(0, fill.count - 1);
    for(i = 0; i < fill.count; i++) {
        text = fill.values[(first + i) % fill.count];
        if(st) ASN_STRUCT_RESET(*td, st);
        memset(&codec_ctx, 0, sizeof(codec_ctx));
        dr = td->op->xer_decoder(&codec_ctx, td, &st, "d", text,
                                 strlen(text));
        if(dr.code == RC_OK
           && (!constr || !constr->general_constraints
               || constr->general_constraints(td, st, 0, 0) == 0)
           && (!check || check(td, st, 0, 0) == 0)
           /* Beside other parts (of strings only): within the limit */
           && (!fit
               || ((const struct asn__rfill_octets *)st)->size / fill.unit
                      <= max_length))
            break;
    }
    if(i == fill.count) {
        if(*sptr)
            ASN_STRUCT_RESET(*td, st);
        else
            ASN_STRUCT_FREE(*td, st);
        return 0;
    }
    *sptr = st;
    return 1;
}

int
asn_random_fill_listed(const asn_TYPE_descriptor_t *td, void *sptr,
                       asn_constr_check_f *listing) {
    asn_encoding_constraints_t constr;
    void *st = sptr;

    memset(&constr, 0, sizeof(constr));
    constr.general_constraints = listing;
    return asn__rfill_listed(td, &st, &constr, 0);
}

/*
 * A draw which fails its inner constraints: give the components listed
 * values where they need one. The rest of the value (a table constraint
 * on an identifier) need not agree with them, so all of it is checked.
 */
static int
asn__rfill_inner_listed(const asn_TYPE_descriptor_t *td, void *sptr,
                        const asn_encoding_constraints_t *constr,
                        asn_constr_check_f *inner) {
    asn_constr_check_f *member = constr ? constr->general_constraints : 0;

    (void)inner(td, sptr, asn_inner_fill_request, 0);
    return inner(td, sptr, 0, 0) == 0
           && (!member || member(td, sptr, 0, 0) == 0)
           && asn_check_constraints(td, sptr, 0, 0) == 0;
}

/*
 * The state of one random fill, from asn_random_fill() down to the last
 * member. The random_fill operation of a type has no argument for it: it goes
 * with the constraints, which are then the first member of an
 * asn__rfill_constr_t. Its inner_constraints is asn__rfill_mark, which tells
 * it from the constraints of a generated table (a fill started by a direct call
 * of the operation has no state yet, see asn_random_fill_start()).
 */

/* A type for the search of the least value, see asn__rfill_search() */
typedef struct asn__rfill_node_s {
    const asn_TYPE_descriptor_t *td;
    const struct asn_per_constraints_s *per;    /* The SIZE of a list */
    enum asn_random_fill_kind_e kind;
    size_t least;       /* Of the least value; ASN__RFILL_NONE: no value */
    size_t next;        /* Same bucket: index + 1, 0 at the end */
} asn__rfill_node_t;

/* A component that did not get a value although its type seemed to have one */
typedef struct asn__rfill_bad_s {
    const asn_TYPE_descriptor_t *td;
    const asn_encoding_constraints_t *constr;
} asn__rfill_bad_t;

#define	ASN__TABLE_RETRIES	4096
#define	ASN__RFILL_UNFIT	16
/* Fewer once a value has no chance: it may be so in every row */
#define	ASN__UNFIT_RETRIES	256
#define	ASN__AGAIN	1024
#define	ASN__RFILL_BUCKETS	509
#define	ASN__RFILL_NONE		(~(size_t)0)

struct asn_random_fill_ctx_s {
    unsigned depth;     /* The constructed values being filled */
    unsigned cut;       /* The depth of one that recurs too often, or 0 */
    const asn_TYPE_descriptor_t *path[ASN__RFILL_DEPTH];    /* Their types */
    size_t made;        /* Constructed values and list elements so far */
    size_t made_soft;   /* So many: finish */
    size_t made_hard;   /* So many: give up */
    size_t work;        /* All draws so far, also those that were dropped */
    size_t work_hard;   /* So many: give up */
    size_t redraws;     /* Draws left that repeat one for its constraint */
    int refused;        /* ARFILL_SKIPPED for the depth, not for the type */
    unsigned finish;    /* Nonzero: choose what ends the value soonest */
    unsigned spare;     /* Choices in this mode that need not do that */
    unsigned open_spare;    /* The same for the rows an id selects */
    int query;          /* Only tell the kind of the type */
    enum asn_random_fill_kind_e kind;
    /* The types looked at by asn__rfill_search() */
    asn__rfill_node_t *nodes;
    size_t nodes_count;
    size_t nodes_size;
    size_t *buckets;    /* Index + 1 of a node */
    asn__rfill_bad_t *bad;
    size_t bad_count;
    int redo;           /* bad[] has grown since the last search */
    size_t key_row;     /* See asn_random_fill_key_row() */
    size_t outer_row;   /* See asn_random_fill_set_outer_row() */
    size_t retries;     /* See asn_random_fill_retry() */
    int replaced;       /* See asn_random_fill_replaced() */
    struct {            /* See asn_random_fill_unfit() */
        const void *check;
        unsigned alternative, row;
    } unfit[ASN__RFILL_UNFIT];
    size_t unfit_count;
    size_t fit_tries;   /* See asn_random_fill_fit_draw() */
    unsigned fitting;   /* The searches of it which are going on */
    size_t again;       /* See asn_random_fill_again() */
};

typedef struct asn__rfill_constr_s {
    asn_encoding_constraints_t constr;      /* First */
    const asn_encoding_constraints_t *orig; /* What it was made from */
    asn_random_fill_ctx_t *ctx;
} asn__rfill_constr_t;

static int
asn__rfill_mark(const asn_TYPE_descriptor_t *td, const void *sptr,
                asn_app_constraint_failed_f *cb, void *key) {
    (void)td;
    (void)sptr;
    (void)cb;
    (void)key;
    return 0;
}

static const asn__rfill_constr_t *
asn__rfill_carrier(const asn_encoding_constraints_t *constr) {
    if(!constr || constr->inner_constraints != asn__rfill_mark) return 0;
    return (const asn__rfill_constr_t *)(const void *)constr;
}

asn_random_fill_ctx_t *
asn_random_fill_ctx(const asn_encoding_constraints_t *constr) {
    const asn__rfill_constr_t *carrier = asn__rfill_carrier(constr);
    return carrier ? carrier->ctx : 0;
}

void
asn_random_fill_key_row(asn_random_fill_ctx_t *ctx, size_t row) {
    if(ctx) ctx->key_row = row;
}

void
asn_random_fill_set_outer_row(asn_random_fill_ctx_t *ctx, size_t row) {
    if(ctx) ctx->outer_row = row;
}

int
asn_random_fill_retry(asn_random_fill_ctx_t *ctx) {
    if(!ctx) return 1;
    if(ctx->retries >= (ctx->unfit_count ? ASN__UNFIT_RETRIES
                                          : ASN__TABLE_RETRIES))
        return 0;
    ctx->retries++;
    return 1;
}

/*
 * Another attempt at the values of a constructed type with table checks. They
 * nest: where no value of one inside passes, the attempts would multiply with
 * the levels, so once a value was not found (asn_random_fill_unfit()) those of
 * the whole fill are counted. 0: no more.
 */
int
asn_random_fill_again(asn_random_fill_ctx_t *ctx) {
    if(!ctx || !ctx->unfit_count) return 1;
    if(ctx->again >= ASN__AGAIN) return 0;
    ctx->again++;
    return 1;
}

int
asn_random_fill_unfit(asn_random_fill_ctx_t *ctx, const void *check,
                      unsigned alternative, unsigned row, int add) {
    size_t i;

    if(!ctx) return 0;
    for(i = 0; i < ctx->unfit_count; i++)
        if(ctx->unfit[i].check == check
           && ctx->unfit[i].alternative == alternative
           && ctx->unfit[i].row == row)
            return 1;
    if(add && ctx->unfit_count < ASN__RFILL_UNFIT) {
        ctx->unfit[i].check = check;
        ctx->unfit[i].alternative = alternative;
        ctx->unfit[i].row = row;
        ctx->unfit_count++;
    }
    return 0;
}

void
asn_random_fill_replaced(asn_random_fill_ctx_t *ctx, int replaced) {
    if(ctx) ctx->replaced = replaced;
}

size_t
asn_random_fill_outer_row(const asn_random_fill_ctx_t *ctx) {
    return ctx ? ctx->outer_row : 0;
}

/* Call the operation of the type with the state of the fill */
static asn_random_fill_result_t
asn__rfill_call(asn_random_fill_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
                void **sptr, const asn_encoding_constraints_t *constr,
                size_t max_length) {
    asn__rfill_constr_t carrier;

    carrier.constr = constr ? *constr : td->encoding_constraints;
    carrier.constr.inner_constraints = asn__rfill_mark;
    carrier.orig = constr;
    carrier.ctx = ctx;
    return td->op->random_fill(td, sptr, &carrier.constr, max_length);
}

static void
asn__rfill_init(asn_random_fill_ctx_t *ctx, size_t max_length) {
    size_t lim = max_length < ((~(size_t)0) >> 4) ? max_length
                                                  : ((~(size_t)0) >> 4);
    memset(ctx, 0, sizeof(*ctx));
    ctx->made_soft = 1000 + 4 * lim;
    ctx->made_hard = 2 * ASN__RFILL_LEAST_MAX + 4 * lim;
    ctx->work_hard = ASN__RFILL_WORK + 8 * lim;
    ctx->redraws = ASN__RFILL_REDRAWS + lim;
    ctx->open_spare = 64;
}

static void
asn__rfill_done(asn_random_fill_ctx_t *ctx) {
    FREEMEM(ctx->nodes);
    FREEMEM(ctx->buckets);
    FREEMEM(ctx->bad);
}

asn_random_fill_result_t
asn_random_fill_start(const asn_TYPE_descriptor_t *td, void **sptr,
                      const asn_encoding_constraints_t *constr,
                      size_t max_length) {
    asn_random_fill_ctx_t ctx;
    asn_random_fill_result_t res;

    asn__rfill_init(&ctx, max_length);
    res = asn__rfill_call(&ctx, td, sptr, constr, max_length);
    asn__rfill_done(&ctx);
    return res;
}

int
asn_random_fill_finishing(const asn_random_fill_ctx_t *ctx) {
    return ctx->finish || ctx->cut || ctx->depth >= ASN__RFILL_DEPTH
           || ctx->made >= ctx->made_soft;
}

/* Too much was made: the fill ends as fast as it can, without a value */
static int
asn__rfill_stopped(const asn_random_fill_ctx_t *ctx) {
    return ctx->made >= ctx->made_hard || ctx->work >= ctx->work_hard;
}

int
asn_random_fill_count(asn_random_fill_ctx_t *ctx) {
    if(asn__rfill_stopped(ctx)) return -1;
    ctx->made++;
    return 0;
}

int
asn_random_fill_enter(asn_random_fill_ctx_t *ctx,
                      const asn_TYPE_descriptor_t *td,
                      enum asn_random_fill_kind_e kind, size_t max_length) {
    unsigned i;
    unsigned same = 1;

    if(ctx->query) {
        ctx->kind = kind;
        return -1;
    }
    if(max_length == 0 && !asn_random_fill_finishing(ctx)) return -1;
    for(i = 0; i < ctx->depth && i < ASN__RFILL_DEPTH; i++)
        if(ctx->path[i] == td) same++;
    if(ctx->depth >= ASN__RFILL_DEPTH_MAX || same >= ASN__RFILL_RECURSION_MAX) {
        ctx->refused = 1;
        return -1;
    }
    if(asn_random_fill_count(ctx)) return -1;
    if(ctx->depth < ASN__RFILL_DEPTH) ctx->path[ctx->depth] = td;
    ctx->depth++;
    if(same >= ASN__RFILL_RECURSION && !ctx->cut) ctx->cut = ctx->depth;
    return 0;
}

void
asn_random_fill_leave(asn_random_fill_ctx_t *ctx) {
    if(ctx->cut == ctx->depth) ctx->cut = 0;
    ctx->depth--;
}

int
asn_random_fill_refused(const asn_random_fill_ctx_t *ctx) {
    return ctx->refused;
}

void
asn_random_fill_absent(asn_random_fill_ctx_t *ctx) {
    ctx->refused = 0;
}

int
asn_random_fill_spare(asn_random_fill_ctx_t *ctx) {
    if(!ctx->spare || asn_random_between(0, 1)) return 0;
    ctx->spare--;
    return 1;
}

/*
 * The least value of a type: the number of constructed values and list
 * elements that its smallest value is made of, with the OPTIONAL components
 * absent (0 for a primitive type). It is less for every component of such a
 * value than for the whole, so a fill that always takes the least value ends.
 * It is also the size of what is made, so that the value stays small.
 */

/* Ask the operation whether the type is a constructed one */
static enum asn_random_fill_kind_e
asn__rfill_kind(asn_random_fill_ctx_t *ctx, const asn_TYPE_descriptor_t *td) {
    void *ptr = 0;

    if(!td->elements_count) return ASN_RFILL_PRIMITIVE;
    ctx->query = 1;
    ctx->kind = ASN_RFILL_PRIMITIVE;
    /* Without a length no operation makes a value, whatever it is */
    (void)asn__rfill_call(ctx, td, &ptr, 0, 0);
    ctx->query = 0;
    if(ptr) ASN_STRUCT_FREE(*td, ptr);
    return ctx->kind;
}

static size_t
asn__rfill_bucket(const asn_TYPE_descriptor_t *td) {
    uintptr_t p = (uintptr_t)(const void *)td;
    return (size_t)(((p >> 4) ^ (p >> 13)) % ASN__RFILL_BUCKETS);
}

static int
asn__rfill_is_bad(const asn_random_fill_ctx_t *ctx,
                  const asn_TYPE_descriptor_t *td,
                  const asn_encoding_constraints_t *constr) {
    size_t i;
    for(i = 0; i < ctx->bad_count; i++)
        if(ctx->bad[i].td == td && ctx->bad[i].constr == constr) return 1;
    return 0;
}

static int
asn__rfill_bad_add(asn_random_fill_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
                   const asn_encoding_constraints_t *constr) {
    asn__rfill_bad_t *bad;

    if(asn__rfill_is_bad(ctx, td, constr)) return 0;
    bad = (asn__rfill_bad_t *)REALLOC(ctx->bad,
                                      (ctx->bad_count + 1) * sizeof(*bad));
    if(!bad) return -1;
    ctx->bad = bad;
    bad[ctx->bad_count].td = td;
    bad[ctx->bad_count].constr = constr;
    ctx->bad_count++;
    ctx->redo = 1;
    return 0;
}

/*
 * The node of a type with the constraints of the component (index + 1), which
 * is made if there is none yet. 0: the type is primitive, -1: no memory.
 */
static ssize_t
asn__rfill_node(asn_random_fill_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
                const asn_encoding_constraints_t *constr, int open) {
    const struct asn_per_constraints_s *per =
        (constr && constr->per_constraints)
            ? constr->per_constraints
            : td->encoding_constraints.per_constraints;
    enum asn_random_fill_kind_e kind;
    asn__rfill_node_t *node;
    size_t bucket = asn__rfill_bucket(td);
    size_t i;

    if(!td->elements_count) return 0;
    if(!ctx->buckets) {
        ctx->buckets = (size_t *)CALLOC(ASN__RFILL_BUCKETS, sizeof(size_t));
        if(!ctx->buckets) return -1;
    }
    for(i = ctx->buckets[bucket]; i; i = ctx->nodes[i - 1].next) {
        node = &ctx->nodes[i - 1];
        if(node->td == td
           && (node->kind != ASN_RFILL_LIST || node->per == per))
            return node->kind == ASN_RFILL_PRIMITIVE ? 0 : (ssize_t)i;
    }
    kind = open ? ASN_RFILL_OPEN : asn__rfill_kind(ctx, td);

    if(ctx->nodes_count == ctx->nodes_size) {
        size_t size = ctx->nodes_size ? 2 * ctx->nodes_size : 32;
        node = (asn__rfill_node_t *)REALLOC(ctx->nodes, size * sizeof(*node));
        if(!node) return -1;
        ctx->nodes = node;
        ctx->nodes_size = size;
    }
    node = &ctx->nodes[ctx->nodes_count++];
    node->td = td;
    node->per = per;
    node->kind = kind;
    node->least = ASN__RFILL_NONE;
    node->next = ctx->buckets[bucket];
    ctx->buckets[bucket] = ctx->nodes_count;
    return kind == ASN_RFILL_PRIMITIVE ? 0 : (ssize_t)ctx->nodes_count;
}

/*
 * What is known of the least value of the component elm of a type of this kind.
 * Makes the node of its type when there is none; -1 in *err: no memory.
 */
static size_t
asn__rfill_least_elm(asn_random_fill_ctx_t *ctx, const asn_TYPE_member_t *elm,
                     enum asn_random_fill_kind_e holder, int *err) {
    int open = 0;
    ssize_t n;

    if(!elm->type->op->random_fill) {
        /* A CHOICE alternative can read the id through _asn_outer. */
        if(!(elm->flags & ATF_OPEN_TYPE) || holder == ASN_RFILL_OPEN)
            return ASN__RFILL_NONE;
        open = 1;
    }
    if(ctx->bad_count
       && asn__rfill_is_bad(ctx, elm->type, &elm->encoding_constraints))
        return ASN__RFILL_NONE;
    n = asn__rfill_node(ctx, elm->type, &elm->encoding_constraints, open);
    if(n < 0) *err = -1;
    if(n <= 0) return 0;
    return ctx->nodes[n - 1].least;
}

/* a + b * c, or no value when that is too much to make */
static size_t
asn__rfill_sum(size_t a, size_t b, size_t c) {
    if(a > ASN__RFILL_LEAST_MAX || c > ASN__RFILL_LEAST_MAX
       || (c && b > (ASN__RFILL_LEAST_MAX - a) / c))
        return ASN__RFILL_NONE;
    return a + b * c;
}

/* The least value of the node as far as the nodes it refers to are known */
static size_t
asn__rfill_least_node(asn_random_fill_ctx_t *ctx, size_t idx, int *err) {
    const asn__rfill_node_t node = ctx->nodes[idx]; /* The array may move */
    size_t least = 1;
    size_t i;

    switch(node.kind) {
    case ASN_RFILL_SEQUENCE:
        for(i = 0; i < node.td->elements_count; i++) {
            const asn_TYPE_member_t *elm = &node.td->elements[i];
            if(elm->optional) continue;
            least = asn__rfill_sum(
                least, 1, asn__rfill_least_elm(ctx, elm, node.kind, err));
            /* The others still have to get their nodes */
        }
        return least;
    case ASN_RFILL_CHOICE:
    case ASN_RFILL_OPEN:
        least = ASN__RFILL_NONE;
        for(i = 0; i < node.td->elements_count; i++) {
            size_t one = asn__rfill_least_elm(ctx, &node.td->elements[i],
                                              node.kind, err);
            if(one < least) least = one;
        }
        return asn__rfill_sum(1, 1, least);
    case ASN_RFILL_LIST:
        if(node.per
           && (node.per->size.flags & (APC_CONSTRAINED | APC_SEMI_CONSTRAINED))
           && node.per->size.lower_bound > 0
           && !((node.per->size.flags & APC_EXTENSIBLE)
                && ASN__SIZE_UNREACHABLE(&node.per->size)))
            return asn__rfill_sum(
                1, (size_t)node.per->size.lower_bound,
                asn__rfill_sum(1, 1,
                               asn__rfill_least_elm(ctx, node.td->elements,
                                                    node.kind, err)));
        return 1;
    case ASN_RFILL_PRIMITIVE:
        break;
    }
    return 0;
}

/*
 * Look at the types that the nodes from number first on need (not at those of
 * OPTIONAL components and of lists that can be empty, which a large module has
 * the most of), and repeat the sums until they do not change: a recursive
 * type first has no value. -1: no memory.
 */
static int
asn__rfill_search(asn_random_fill_ctx_t *ctx, size_t first) {
    int err = 0;
    int change;
    size_t i;

    if(ctx->redo) {
        first = 0;
        for(i = 0; i < ctx->nodes_count; i++)
            ctx->nodes[i].least = ASN__RFILL_NONE;
        ctx->redo = 0;
    }
    for(i = first; i < ctx->nodes_count && !err; i++) {
        /* Makes the nodes of the components, which the loop then reaches */
        size_t least = asn__rfill_least_node(ctx, i, &err);
        ctx->nodes[i].least = least;
    }
    do {
        change = 0;
        /* A type mostly comes before those it is made of */
        for(i = ctx->nodes_count; i > first && !err; i--) {
            size_t least = asn__rfill_least_node(ctx, i - 1, &err);
            if(least != ctx->nodes[i - 1].least) {
                ctx->nodes[i - 1].least = least;
                change = 1;
            }
        }
    } while(change && !err);
    return err;
}

/* The least value of a component; its node, if it has one, in *np */
static size_t
asn__rfill_least(asn_random_fill_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
                 const asn_encoding_constraints_t *constr, int open,
                 ssize_t *np) {
    size_t before = ctx->nodes_count;
    ssize_t n;

    *np = 0;
    if(!td->op->random_fill && !open) return ASN__RFILL_NONE;
    if(asn__rfill_is_bad(ctx, td, constr)) return ASN__RFILL_NONE;
    n = asn__rfill_node(ctx, td, constr, open);
    if(n < 0) return ASN__RFILL_NONE;
    if(n == 0) return 0;
    if((ctx->redo || ctx->nodes_count != before)
       && asn__rfill_search(ctx, before))
        return ASN__RFILL_NONE;
    *np = n;
    return ctx->nodes[n - 1].least;
}

unsigned
asn_random_fill_least_alternative(asn_random_fill_ctx_t *ctx,
                                  const asn_TYPE_descriptor_t *td) {
    int any = asn_random_fill_spare(ctx);
    size_t least = ASN__RFILL_NONE;
    unsigned count = 0;
    unsigned present = 0;
    unsigned open = 0;
    unsigned i;

    /* Each of those that qualify is as likely */
    for(i = 0; i < td->elements_count; i++) {
        const asn_TYPE_member_t *elm = &td->elements[i];
        ssize_t n;
        size_t one = asn__rfill_least(ctx, elm->type,
                                      &elm->encoding_constraints,
                                      (elm->flags & ATF_OPEN_TYPE) != 0, &n);
        if(one == ASN__RFILL_NONE) continue;
        /* Only the holder knows whether its id selects a usable row.
         * Prefer an independent way to finish when there is one. */
        if(elm->flags & ATF_OPEN_TYPE) {
            if(!open || asn_random_between(0, 1)) open = i + 1;
            continue;
        }
        if(any) {
            count++;
        } else if(one < least) {
            least = one;
            count = 1;
        } else if(one == least) {
            count++;
        } else {
            continue;
        }
        if(count == 1 || asn_random_between(1, count) == 1) present = i + 1;
    }
    return present ? present : open;
}

int
asn_random_fill_open_ok(asn_random_fill_ctx_t *ctx,
                        const asn_TYPE_member_t *elm, unsigned presence) {
    const asn_TYPE_member_t *alt = &elm->type->elements[presence - 1];
    ssize_t n;
    size_t one = asn__rfill_least(ctx, alt->type, &alt->encoding_constraints,
                                  0, &n);
    if(one == ASN__RFILL_NONE) return 0;
    /* The node of the open type counts one more than its alternative */
    if(one + 1 == asn__rfill_least(ctx, elm->type, &elm->encoding_constraints,
                                   1, &n))
        return 1;
    if(!ctx->open_spare || ctx->cut || ctx->depth >= ASN__RFILL_DEPTH)
        return 0;
    ctx->open_spare--;
    return 1;
}

/* Whether the column of key has rows and no value in any of them */
static int
asn__ioc_no_value(const asn_ioc_key_t *key) {
    size_t row;

    for(row = 0; row < key->set->rows_count; row++)
        if(key->set->rows[row * key->set->columns_count + key->column]
               .cell_kind != aioc__undefined)
            return 0;
    return key->set->rows_count != 0;
}

static asn_random_fill_result_t
asn__rfill_keyed(asn_random_fill_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
                void **sptr, const asn_encoding_constraints_t *constr,
                size_t max_length) {
    asn_encoding_constraints_t merged;
    const asn_ioc_key_t *key = constr ? asn_draw_key(constr->ioc_key) : 0;
    asn_random_fill_result_t res;
    size_t row, nrows = 0, pick;
    const asn_ioc_cell_t *chosen = 0;

    const void *given = *sptr;

    if(!td->op->random_fill) {
        res.code = ARFILL_SKIPPED;
        res.length = 0;
        return res;
    }
    if(!key) key = asn_draw_key(td->encoding_constraints.ioc_key);
    if(key && key->set && asn__ioc_no_value(key)) {
        /* No object has the field: there is no value (X.682 10.6 NOTE),
         * none is made */
        if(given) ASN_STRUCT_RESET(*td, *sptr);
        res.code = ARFILL_SKIPPED;
        res.length = 0;
        return res;
    }
    constr = asn_random_fill_constraints(td, constr, &merged);
    if(!key && asn__rfill_listed(td, sptr, constr, max_length)) {
        res.code = ARFILL_OK;
        res.length = 1;
        return res;
    }
    res = asn__rfill_call(ctx, td, sptr, constr, max_length);
    if(!key || !key->set || res.code != ARFILL_OK || !*sptr) return res;

    /* The objects that have a value in the column, each as likely */
    for(row = 0; row < key->set->rows_count; row++) {
        const asn_ioc_cell_t *cell =
            &key->set->rows[row * key->set->columns_count + key->column];
        if(asn__ioc_drawable(cell))
            nrows++;
    }
    if(!nrows) return res;
    pick = (size_t)asn_random_between(0, (intmax_t)nrows - 1);
    if(ctx->key_row) {
        const asn_ioc_cell_t *cell;
        row = (ctx->key_row - 1) % key->set->rows_count;
        cell = &key->set->rows[row * key->set->columns_count + key->column];
        if(asn__ioc_drawable(cell)) chosen = cell;
    }
    for(row = 0; !chosen && row < key->set->rows_count; row++) {
        const asn_ioc_cell_t *cell =
            &key->set->rows[row * key->set->columns_count + key->column];
        if(asn__ioc_drawable(cell)) {
            if(!pick) {
                chosen = cell;
                break;
            }
            pick--;
        }
    }
    if(!chosen) return res;
    if(chosen->cell_kind == aioc__xer_value || !ctx->key_row) {
        /*
         * The value of a row may be outside of the rest of the constraint:
         * from the chosen one on, the first which passes.  (The row which a
         * component relation has selected is kept.)
         */
        asn_constr_check_f *check =
            (constr && constr->general_constraints)
                ? constr->general_constraints
                : td->encoding_constraints.general_constraints;
        size_t n = key->set->rows_count, i;

        row = (size_t)(chosen - key->set->rows - key->column)
              / key->set->columns_count;
        for(i = 0; i < n; i++) {
            const asn_ioc_cell_t *cell =
                &key->set->rows[(row + i) % n * key->set->columns_count
                                + key->column];
            if(asn__ioc_drawable(cell)
               && asn__ioc_set_value(td, *sptr, cell) == 0
               && (!check || check(td, *sptr, 0, 0) == 0))
                return res;
        }
    } else if(asn__ioc_set_value(td, *sptr, chosen) == 0) {
        return res;
    }

    /* Not a value this can set: a plain random value again */
    ASN_STRUCT_RESET(*td, *sptr);
    return asn__rfill_call(ctx, td, sptr, constr, max_length);
}

/*
 * A value field with several table constraints (X.682 10.21) is drawn from
 * the object set of one of them: again, when it is not in the others. So is
 * a simple value which its constraint refuses, as the draw knows the bounds
 * only, not what EXCEPT takes out (X.680 50). The last one stays when no
 * draw passes.
 */
static asn_random_fill_result_t
asn__rfill_once(asn_random_fill_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
                void **sptr, const asn_encoding_constraints_t *constr,
                size_t max_length) {
    asn_constr_check_f *check =
        (constr && constr->general_constraints)
            ? constr->general_constraints
            : td->encoding_constraints.general_constraints;
    int again = !ctx->replaced
                && (!td->elements_count
                    || (constr && asn_table_checks(constr->ioc_key))
                    || asn_table_checks(td->encoding_constraints.ioc_key));
    asn_random_fill_result_t res =
        asn__rfill_keyed(ctx, td, sptr, constr, max_length);
    int tries;

    for(tries = 0; again && check && tries < 64 && res.code == ARFILL_OK
                   && *sptr && check(td, *sptr, 0, 0); tries++) {
        ASN_STRUCT_RESET(*td, *sptr);
        /* The only values which pass may be longer than a short limit */
        if(tries == 32 && max_length < 8) max_length = 8;
        res = asn__rfill_keyed(ctx, td, sptr, constr, max_length);
    }
    return res;
}

/*
 * A value that breaks a WITH COMPONENT(S) constraint (X.680 51.8) is not a
 * value of the type (51.8.2), and drawing the components one by one can
 * make one: draw again, a bounded number of times. When no draw was a value,
 * the component is taken for one without a value in the rest of the fill: the
 * constraint may ask for a value that never ends, NX ::= SEQUENCE {
 * n NX (WITH COMPONENTS { n PRESENT }) OPTIONAL }. The search of the least
 * value does not know that. The innermost n finds it out, and the ones
 * around it need not.
 */
static asn_random_fill_result_t
asn__rfill_draw(asn_random_fill_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
                void **sptr, const asn_encoding_constraints_t *constr,
                size_t max_length, const asn_random_fill_holder_t *holder) {
    asn_constr_check_f *inner = constr ? constr->inner_constraints : 0;
    asn_random_fill_result_t res;
    asn_random_fill_result_t result_failed = {ARFILL_FAILED, 0};
    asn_random_fill_result_t result_skipped = {ARFILL_SKIPPED, 0};
    unsigned spare = ctx->spare;
    unsigned finish = ctx->finish;
    size_t made = ctx->made;
    int given = (*sptr != 0);
    int tries;

    if(!inner) inner = td->encoding_constraints.inner_constraints;
    for(tries = 0; ; tries++) {
        /* (A draw may find out that the component has no value at all) */
        if(asn__rfill_stopped(ctx) || asn__rfill_is_bad(ctx, td, constr)) {
            res = result_skipped;
            break;
        }
        ctx->work++;
        if(holder && holder->prepare(holder->elm, sptr, holder->st)) {
            res = result_failed;
            break;
        }
        res = asn__rfill_once(ctx, td, sptr, constr, max_length);
        if(res.code == ARFILL_OK && *sptr) {
            if(!inner || inner(td, *sptr, 0, 0) == 0
               || asn__rfill_inner_listed(td, *sptr, constr, inner)) {
                ctx->spare = spare;
                ctx->finish = finish;
                return res;
            }
            ASN_STRUCT_RESET(*td, *sptr);
        } else if(inner && res.code == ARFILL_SKIPPED && ctx->refused) {
            /* Another draw may end before the limit of the depth */
            ctx->refused = 0;
            if(*sptr) ASN_STRUCT_RESET(*td, *sptr);
        } else {
            break;
        }
        res = result_skipped;
        if(tries >= ASN__INNER_REDRAWS) {
            /* No draw was a value of the type */
            if(asn__rfill_bad_add(ctx, td, constr)) res = result_failed;
            break;
        }
        if(!ctx->redraws) break;
        ctx->redraws--;
        ctx->made = made;
        if(tries < ASN__INNER_REDRAWS / 10) continue;
        /* The constraint may need what is left out for want of length: some
         * length in spite of the limit (what ends a recursive type stays), or
         * choices that do not finish the value */
        ctx->spare = 1 + (unsigned)(tries % 16);
        if(tries % 2) {
            if(max_length < ASN__RFILL_INNER_ROOM)
                max_length = ASN__RFILL_INNER_ROOM;
            ctx->finish = 0;
        } else {
            ctx->finish = finish;
        }
    }
    ctx->spare = spare;
    ctx->finish = finish;
    if(!given && *sptr) {
        ASN_STRUCT_FREE(*td, *sptr);
        *sptr = 0;
    }
    return res;
}

/*
 * The draws of one fill with which values are searched for (see
 * OPEN_TYPE_fit_row_value()). A search may search inside, level by level, so
 * the draws of the whole fill are counted; a search which no other one holds
 * and which finds a value gives its draws back.
 */
#define ASN__FIT_TRIES 2048

size_t
asn_random_fill_fit_begin(asn_random_fill_ctx_t *ctx) {
    ctx->fitting++;
    return ctx->fit_tries;
}

void
asn_random_fill_fit_end(asn_random_fill_ctx_t *ctx, size_t before, int found) {
    if(!--ctx->fitting && found) ctx->fit_tries = before;
}

/*
 * One draw of a search, in this fill: its limits of the depth hold. 0 if a
 * value was drawn, 1 if not, -1 if the fill has no draws left.
 */
int
asn_random_fill_fit_draw(asn_random_fill_ctx_t *ctx,
                         const asn_TYPE_descriptor_t *td, void **sptr,
                         size_t max_length) {
    asn_random_fill_ctx_t saved;
    asn_random_fill_result_t res;

    /* (max_length 0: the draw of a value which stays, always made) */
    if(max_length && ctx->fit_tries >= ASN__FIT_TRIES) return -1;
    ctx->fit_tries++;
    saved.made = ctx->made;
    saved.work = ctx->work;
    saved.cut = ctx->cut;
    saved.refused = ctx->refused;
    saved.key_row = ctx->key_row;
    saved.outer_row = ctx->outer_row;
    saved.replaced = ctx->replaced;
    res = asn__rfill_draw(ctx, td, sptr, 0, max_length, 0);
    ctx->made = saved.made;    /* the values of a search are not counted */
    ctx->work = saved.work;
    ctx->cut = saved.cut;
    ctx->refused = saved.refused;
    ctx->key_row = saved.key_row;
    ctx->outer_row = saved.outer_row;
    ctx->replaced = saved.replaced;
    return res.code == ARFILL_OK && *sptr ? 0 : 1;
}

asn_random_fill_result_t
asn_random_fill_component(asn_random_fill_ctx_t *ctx,
                          const asn_TYPE_descriptor_t *td, void **sptr,
                          const asn_encoding_constraints_t *constr,
                          size_t max_length, int required,
                          const asn_random_fill_holder_t *holder) {
    asn_random_fill_result_t res;
    asn_random_fill_result_t result_skipped = {ARFILL_SKIPPED, 0};
    size_t room;
    ssize_t n;

    if(!required)
        return asn__rfill_draw(ctx, td, sptr, constr, max_length, holder);

    if(max_length && !asn_random_fill_finishing(ctx)) {
        res = asn__rfill_draw(ctx, td, sptr, constr, max_length, holder);
        if(res.code != ARFILL_SKIPPED || ctx->refused) return res;
    }

    /* No length left for it, or not enough: the least that is a value */
    if(asn__rfill_least(ctx, td, constr, 0, &n) == ASN__RFILL_NONE)
        return result_skipped;
    ctx->finish++;
    for(room = 0; ; room = room ? room * 4 : 1) {
        res = asn__rfill_draw(ctx, td, sptr, constr, room, holder);
        /* A primitive type may need some length (an OBJECT IDENTIFIER), a
         * constructed one does not look at it in this mode */
        if(res.code != ARFILL_SKIPPED || n || room >= ((size_t)1 << 26)) break;
    }
    ctx->finish--;
    /* A different holder id can make this very same type fillable. */
    if(!holder && res.code == ARFILL_SKIPPED && !ctx->refused
       && !asn__rfill_stopped(ctx) && asn__rfill_bad_add(ctx, td, constr))
        res.code = ARFILL_FAILED;
    return res;
}

asn_random_fill_result_t
asn_random_fill_once(const asn_TYPE_descriptor_t *td, void **sptr,
                     const asn_encoding_constraints_t *constr,
                     size_t max_length) {
    const asn__rfill_constr_t *carrier = asn__rfill_carrier(constr);
    asn_random_fill_ctx_t ctx;
    asn_random_fill_result_t res;

    if(carrier)
        return asn__rfill_once(carrier->ctx, td, sptr, carrier->orig,
                               max_length);
    asn__rfill_init(&ctx, max_length);
    res = asn__rfill_once(&ctx, td, sptr, constr, max_length);
    asn__rfill_done(&ctx);
    return res;
}

asn_random_fill_result_t
asn_random_fill_member(const asn_TYPE_descriptor_t *td, void **sptr,
                       const asn_encoding_constraints_t *constr,
                       size_t max_length) {
    const asn__rfill_constr_t *carrier = asn__rfill_carrier(constr);
    asn_random_fill_ctx_t ctx;
    asn_random_fill_result_t res;

    if(carrier)
        return asn__rfill_draw(carrier->ctx, td, sptr, carrier->orig,
                               max_length, 0);
    asn__rfill_init(&ctx, max_length);
    res = asn__rfill_draw(&ctx, td, sptr, constr, max_length, 0);
    asn__rfill_done(&ctx);
    return res;
}

int
asn_random_fill(const struct asn_TYPE_descriptor_s *td, void **struct_ptr,
                size_t length) {

    if(td && td->op->random_fill) {
        asn_random_fill_result_t res =
            asn_random_fill_member(td, struct_ptr, 0, length);
        return (res.code == ARFILL_OK) ? 0 : -1;
    } else {
        return -1;
    }
}

/*
 * A random offset in 0..range, range may be 2^64-1. No unsigned operation
 * here wraps around.
 */
static uintmax_t
asn_random_offset(uintmax_t range) {
    uintmax_t value = 0;
    uintmax_t got_entropy = 0;

    assert(ASN__RANDOM_MAX > 0xffffff);    /* Seen 7ffffffd! */

    for(; got_entropy < range;) {
        got_entropy = (got_entropy << 24) | 0xffffff;
        value = (value << 24) | (random() % 0xffffff);
    }

    /* range + 1 would wrap to zero for the full range. */
    if(range != ~(uintmax_t)0) {
        uintmax_t count = range + 1;
        if(count > 0) value %= count;
    }

    return value;
}

intmax_t
asn_random_between(intmax_t lb, intmax_t rb) {
    if(lb == rb) {
        return lb;
    } else {
        uintmax_t range;
        uintmax_t value;
        uintmax_t below;    /* The number of values lb..-1 less one: -lb-1 */

        assert(lb < rb);

        if(lb >= 0 || rb < 0) {
            /* The same sign: the signed difference does not overflow. */
            range = (uintmax_t)(rb - lb);
        } else {
            /* rb - lb + 1 summed in unsigned; it may be 2^64-1. */
            range = (uintmax_t)rb + (uintmax_t)(-(lb + 1)) + 1;
        }

        value = asn_random_offset(range);

        if(lb >= 0) {
            return (intmax_t)((uintmax_t)lb + value);   /* <= rb */
        }
        below = (uintmax_t)(-(lb + 1));
        if(value <= below) {
            return lb + (intmax_t)value;                /* <= -1 */
        }
        return (intmax_t)(value - below - 1);           /* 0..rb */
    }
}

uintmax_t
asn_random_between_unsigned(uintmax_t lb, uintmax_t rb) {
    assert(lb <= rb);
    if(lb >= rb) return lb;
    return lb + asn_random_offset(rb - lb);     /* <= rb, no wrap */
}
