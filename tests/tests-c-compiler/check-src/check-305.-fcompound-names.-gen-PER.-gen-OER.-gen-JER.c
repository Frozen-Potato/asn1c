/*
 * The random fill of an identifier with a simple table constraint (X.682
 * 10.6, 10.7) draws one of the values of the object set, each object equally
 * likely, however wide the type of the identifier is (see
 * 305-table-id-random-fill-OK.asn1). A set of three objects over INTEGER
 * (0..65535) fills every time, the open type of the identifier is always
 * present, in nested types, groups, lists and for identifiers of other types
 * (OBJECT IDENTIFIER, IA5String, ENUMERATED).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <OBJECT_IDENTIFIER.h>
#include <Ai.h>
#include <Ax.h>
#include <Ao.h>
#include <As.h>
#include <Ae.h>
#include <St.h>
#include <Ni.h>
#include <Gi.h>
#include <Li.h>
#include <Ln.h>
#include <Pi.h>
#include <Px.h>
#include <Po.h>
#include <Pl.h>
#include <Pc.h>
#include <Ps.h>
#include <Pt.h>
#include <Dt.h>
#include <Dv.h>
#include <Dk.h>

#define NFILL 2500

/* the row (0..2) of an identifier, -1 when it is not one of the set's */
static int
row_int(asn_int_t id) {
	return id == 7 ? 0 : id == 40000 ? 1 : id == 65535 ? 2 : -1;
}

static int
row_enum(asn_int_t id) {
	return id == 0 ? 0 : id == 3 ? 1 : -1;
}

static int
row_oid(const OBJECT_IDENTIFIER_t *id) {
	static const asn_oid_arc_t a0[] = { 1, 3, 6, 1, 4, 1, 9363, 1 };
	static const asn_oid_arc_t a1[] = { 2, 5, 4, 3 };
	static const asn_oid_arc_t a2[] = { 1, 2, 3 };
	static const asn_oid_arc_t *const arcs[3] = { a0, a1, a2 };
	static const size_t n[3] = { 8, 4, 3 };
	int r;
	for(r = 0; r < 3; r++) {
		OBJECT_IDENTIFIER_t want;
		int same;
		memset(&want, 0, sizeof(want));
		assert(OBJECT_IDENTIFIER_set_arcs(&want, arcs[r], n[r]) == 0);
		same = asn_DEF_OBJECT_IDENTIFIER.op->compare_struct(
			&asn_DEF_OBJECT_IDENTIFIER, id, &want) == 0;
		ASN_STRUCT_RESET(asn_DEF_OBJECT_IDENTIFIER, &want);
		if(same) return r;
	}
	return -1;
}

static int
row_str(const IA5String_t *id) {
	static const char *const v[3] = { "abc", "zz", "hello" };
	int r;
	for(r = 0; r < 3; r++)
		if(id->size == strlen(v[r]) && !memcmp(id->buf, v[r], id->size))
			return r;
	return -1;
}

#define MAXIDS 8
/* the rows of the identifiers of a value, -1 ended; the open types must be
 * those of the rows (an open type is of the type its row has) */
typedef void (*rows_f)(const void *st, int *out);

#define ROWS_A(T, ROWEXPR, PRS) \
static void rows_##T(const void *p, int *o) { \
	const T##_t *s = (const T##_t *)p; \
	static const int prs[3] = PRS; \
	o[0] = ROWEXPR; \
	assert(o[0] >= 0 && (int)s->v.present == prs[o[0]]); \
	o[1] = -1; }

#define PR3(T) { T##__v_PR_BOOLEAN, T##__v_PR_INTEGER_0_9_, \
		 T##__v_PR_OCTET_STRING_SIZE_1_2_ }
#define PR3N(T) { T##__v_PR_BOOLEAN, T##__v_PR_INTEGER_0_9_, T##__v_PR_NULL }
ROWS_A(Ai, row_int(s->id), PR3(Ai))
ROWS_A(Ax, row_int(s->id), PR3(Ax))
ROWS_A(Ao, row_oid(&s->id), PR3N(Ao))
ROWS_A(As, row_str(&s->id), PR3N(As))

static void
rows_Ae(const void *p, int *o) {
	const Ae_t *s = (const Ae_t *)p;
	o[0] = row_enum(s->id);
	assert(o[0] == 0 ? s->v.present == Ae__v_PR_BOOLEAN
	       : o[0] == 1 && s->v.present == Ae__v_PR_INTEGER_0_9_);
	o[1] = -1;
}

static void
rows_St(const void *p, int *o) {
	const St_t *s = (const St_t *)p;
	static const int prs[3] = PR3(St);
	o[0] = row_int(s->id);
	assert(o[0] >= 0 && (int)s->v.present == prs[o[0]]);
	o[1] = -1;
}

static void
rows_Ni(const void *p, int *o) {
	const Ni_t *s = (const Ni_t *)p;
	static const int prs[3] = PR3(Ni__inner);
	o[0] = row_int(s->id);
	assert(o[0] >= 0 && (int)s->inner.v.present == prs[o[0]]);
	o[1] = -1;
}

static void
rows_Gi(const void *p, int *o) {
	const Gi_t *s = (const Gi_t *)p;
	static const int prs[3] = PR3(Gi__ext1);
	o[0] = row_int(s->id);
	/* a group that is there has the open type of the row */
	assert(o[0] >= 0 && (!s->ext1 || (int)s->ext1->v.present == prs[o[0]]));
	o[1] = -1;
}

static void
rows_Li(const void *p, int *o) {
	const Li_t *s = (const Li_t *)p;
	int i, n = 0;
	for(i = 0; i < s->list.count && n < MAXIDS - 1; i++, n++)
		rows_Ai(s->list.array[i], &o[n]);
	/* rows_Ai ended the row with -1 at o[n+1]; end it here */
	o[n] = -1;
}

static void
rows_Ln(const void *p, int *o) {
	const Ln_t *s = (const Ln_t *)p;
	int i, n = 0;
	for(i = 0; i < s->list.count && n < MAXIDS - 1; i++, n++)
		rows_Ni(s->list.array[i], &o[n]);
	o[n] = -1;
}

#define ROWS_ID(T, EXPR) \
static void rows_##T(const void *p, int *o) { \
	const T##_t *s = (const T##_t *)p; \
	o[0] = EXPR; assert(o[0] >= 0); o[1] = -1; }
ROWS_ID(Pi, row_int(s->id))
ROWS_ID(Px, row_int(s->id))
ROWS_ID(Ps, row_oid(&s->id))
ROWS_ID(Pt, row_str(&s->id))

static void
rows_Dt(const void *p, int *o) {
	const Dt_t *s = (const Dt_t *)p;
	o[0] = row_int(s->t);
	o[1] = row_int(s->tx);
	assert(o[0] >= 0 && o[1] >= 0);
	o[2] = -1;
}

static void
rows_Dk(const void *p, int *o) {
	const Dk_t *s = (const Dk_t *)p;
	o[0] = row_oid(&s->o);
	o[1] = row_enum(s->e);
	assert(o[0] >= 0 && o[1] >= 0);
	o[2] = -1;
}

static void
rows_Dv(const void *p, int *o) {
	const Dv_t *s = (const Dv_t *)p;
	static const int prs[3] = PR3(Dv);
	o[0] = row_int(s->t);
	assert(o[0] >= 0 && (int)s->v.present == prs[o[0]]);
	o[1] = -1;
}

static void
rows_Po(const void *p, int *o) {
	const Po_t *s = (const Po_t *)p;
	if(s->id) { o[0] = row_int(*s->id); assert(o[0] >= 0); o[1] = -1; }
	else o[0] = -1;
}

static void
rows_Pl(const void *p, int *o) {
	const Pl_t *s = (const Pl_t *)p;
	int i, n = 0;
	for(i = 0; i < s->list.count && n < MAXIDS - 1; i++, n++) {
		o[n] = row_int(*s->list.array[i]);
		assert(o[n] >= 0);
	}
	o[n] = -1;
}

static void
rows_Pc(const void *p, int *o) {
	const Pc_t *s = (const Pc_t *)p;
	if(s->present == Pc_PR_a) { o[0] = row_int(s->choice.a); assert(o[0] >= 0); o[1] = -1; }
	else o[0] = -1;
}

/*
 * Fill n times: no fill fails, each value checks (the identifiers are of
 * the set, the open types of the rows), and every row is drawn about as
 * often as the others (at least an eighth of the draws).
 * When must_all, every value has an identifier.
 */
static void
fill(const asn_TYPE_descriptor_t *td, rows_f rows, int n, int must_all) {
	int seen[3] = {0, 0, 0};
	int total = 0;
	int k, i;
	for(k = 0; k < n; k++) {
		void *st = 0;
		char errbuf[256];
		size_t errlen = sizeof(errbuf);
		int v[MAXIDS];
		if(asn_random_fill(td, &st, 64) != 0) {
			fprintf(stderr, "%s: random fill failed\n", td->name);
			abort();
		}
		assert(st);
		if(asn_check_constraints(td, st, errbuf, &errlen) != 0) {
			fprintf(stderr, "%s: random value fails: %s\n",
				td->name, errbuf);
			abort();
		}
		rows(st, v);
		if(must_all) assert(v[0] >= 0);
		for(i = 0; v[i] >= 0; i++) {
			seen[v[i]]++;
			total++;
		}
		ASN_STRUCT_FREE(*td, st);
	}
	for(i = 0; i < 3; i++) {
		/* the sets of two objects have no third row */
		if(td == &asn_DEF_Ae && i == 2) {
			assert(!seen[2]);
			continue;
		}
		if(seen[i] * 8 < total) {
			fprintf(stderr, "%s: row %d is drawn %d times of %d\n",
				td->name, i, seen[i], total);
			abort();
		}
	}
}

/* the values the draw makes round-trip in the encodings */
static void
round_trip(const asn_TYPE_descriptor_t *td) {
	int k;
	for(k = 0; k < 200; k++) {
		void *st = 0, *back = 0;
		asn_encode_to_new_buffer_result_t r;
		asn_dec_rval_t rv;
		assert(asn_random_fill(td, &st, 64) == 0);
		r = asn_encode_to_new_buffer(0, ATS_BER, td, st);
		assert(r.buffer && r.result.encoded > 0);
		rv = asn_decode(0, ATS_BER, td, &back, r.buffer,
				(size_t)r.result.encoded);
		assert(rv.code == RC_OK);
		assert(td->op->compare_struct(td, st, back) == 0);
		ASN_STRUCT_FREE(*td, back);
		free(r.buffer);
		r = asn_encode_to_new_buffer(0, ATS_UNALIGNED_BASIC_PER, td, st);
		assert(r.buffer && r.result.encoded > 0);
		back = 0;
		rv = asn_decode(0, ATS_UNALIGNED_BASIC_PER, td, &back, r.buffer,
				(size_t)r.result.encoded);
		assert(rv.code == RC_OK);
		assert(td->op->compare_struct(td, st, back) == 0);
		ASN_STRUCT_FREE(*td, back);
		free(r.buffer);
		ASN_STRUCT_FREE(*td, st);
	}
}

int
main(void) {
	/* the identifier and the open type it selects, mandatory */
	fill(&asn_DEF_Ai, rows_Ai, NFILL, 1);
	fill(&asn_DEF_Ax, rows_Ax, NFILL, 1);    /* extensible set */
	fill(&asn_DEF_Ao, rows_Ao, NFILL, 1);    /* OBJECT IDENTIFIER */
	fill(&asn_DEF_As, rows_As, NFILL, 1);    /* IA5String */
	fill(&asn_DEF_Ae, rows_Ae, NFILL, 1);    /* ENUMERATED */
	fill(&asn_DEF_St, rows_St, NFILL, 1);    /* SET, id after the type */
	fill(&asn_DEF_Ni, rows_Ni, NFILL, 1);    /* id outside the nested type */
	fill(&asn_DEF_Gi, rows_Gi, NFILL, 1);    /* open type in a [[ ]] group */
	fill(&asn_DEF_Li, rows_Li, NFILL, 0);    /* lists of them */
	fill(&asn_DEF_Ln, rows_Ln, NFILL, 0);
	/* identifiers alone */
	fill(&asn_DEF_Pi, rows_Pi, NFILL, 1);
	fill(&asn_DEF_Px, rows_Px, NFILL, 1);
	fill(&asn_DEF_Po, rows_Po, NFILL, 0);
	fill(&asn_DEF_Pl, rows_Pl, NFILL, 0);
	fill(&asn_DEF_Pc, rows_Pc, NFILL, 0);
	fill(&asn_DEF_Ps, rows_Ps, NFILL, 1);
	fill(&asn_DEF_Pt, rows_Pt, NFILL, 1);
	/* a defined type with the table constraint, and an open type for it */
	fill(&asn_DEF_Dt, rows_Dt, NFILL, 1);
	fill(&asn_DEF_Dv, rows_Dv, NFILL, 1);
	fill(&asn_DEF_Dk, rows_Dk, NFILL, 1);
	round_trip(&asn_DEF_Ai);
	round_trip(&asn_DEF_Ao);
	round_trip(&asn_DEF_Gi);
	round_trip(&asn_DEF_Li);
	printf("OK\n");
	return 0;
}
