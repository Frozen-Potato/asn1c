/*
 * A value of a SEQUENCE or a SET whose open type (the referencing component
 * of a component relation constraint) is present while a referenced
 * component, the identifier, is absent does not satisfy the constraint
 * (X.682 10.18: "If any referenced component is absent in a value of the
 * constrained type, that value does not satisfy the constraint unless the
 * referencing component is also absent, in which case the constraint is
 * always satisfied", 10.17: a referencing component that is absent always
 * satisfies it). See 256-absent-id-OK.asn1; this file is built with
 * -fopen-type-unknown, check-256.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
 * without it.
 *
 * The identifier is an OPTIONAL component that is not present, or is in an
 * extension addition group that is not present, behind an absent OPTIONAL
 * member or in an unchosen CHOICE alternative (a dotted path, X.682 10.8),
 * or the object set is extensible and empty. The open type is in the root,
 * in a group, or in an inline SEQUENCE or SET, or a value field (not an
 * open type) stands for it. SEQUENCE and SET, a closed and an extensible
 * object set. asn_check_constraints() refuses such a value. The encoders
 * do not run the constraint check (as for any value that fails a
 * constraint): they must not crash on it, and the check fails first.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Sq-Opt.h>
#include <Sq-Mand.h>
#include <Sq-Fld.h>
#include <Sq-GId.h>
#include <Sq-GVal.h>
#include <Sq-GTwo.h>
#include <Sq-GLater.h>
#include <Sq-Inl.h>
#include <Sq-XOpt.h>
#include <Sq-XGId.h>
#include <St-Opt.h>
#include <St-Mand.h>
#include <St-Fld.h>
#include <St-GId.h>
#include <St-GVal.h>
#include <St-GTwo.h>
#include <St-GLater.h>
#include <St-Inl.h>
#include <St-XOpt.h>
#include <St-XGId.h>
#include <Sq-DotOpt.h>
#include <Sq-DotId.h>
#include <Sq-Chs.h>
#include <Sq-EOpt.h>
#include <St-DotOpt.h>
#include <St-DotId.h>
#include <St-Chs.h>
#include <St-EOpt.h>

#define OK 0
#define BAD -1

static int
check(const asn_TYPE_descriptor_t *td, const void *st) {
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	int ret = asn_check_constraints(td, st, errbuf, &errlen);
	return ret ? BAD : OK;
}

#define EXPECT(td, st, want, what)                                         \
	do {                                                                   \
		int got_ = check(&(td), (st));                                     \
		if(got_ != (want)) {                                               \
			fprintf(stderr, "%s: %s: got %d, want %d\n", (td).name,        \
			        (what), got_, (want));                                 \
			assert(got_ == (want));                                        \
		}                                                                  \
	} while(0)

/* An open type member in the states of the tests. */
#define SET_BOOL(v, PFX)                                                   \
	do {                                                                   \
		(v).present = PFX##_PR_BOOLEAN;                                    \
		(v).choice.BOOLEAN = 1;                                            \
	} while(0)
#define SET_INT(v, PFX)                                                    \
	do {                                                                   \
		(v).present = PFX##_PR_INTEGER_0_255_;                             \
		(v).choice.INTEGER_0_255_ = 5;                                     \
	} while(0)

static asn_int_t *
new_int(asn_int_t v) {
	asn_int_t *p = (asn_int_t *)calloc(1, sizeof(*p));
	assert(p);
	*p = v;
	return p;
}

/* Probe what the encoders do with a value that fails the check: they must
 * not crash, and where they succeed the check must have failed first. */
static void
encoders_probe(const asn_TYPE_descriptor_t *td, const void *st) {
	static const enum asn_transfer_syntax syn[] = {
	    ATS_DER, ATS_BASIC_XER, ATS_UNALIGNED_BASIC_PER,
	    ATS_ALIGNED_BASIC_PER, ATS_BASIC_OER, ATS_JER_MINIFIED};
	size_t i;
	assert(check(td, st) == BAD);
	for(i = 0; i < sizeof(syn) / sizeof(syn[0]); i++) {
		asn_encode_to_new_buffer_result_t er =
		    asn_encode_to_new_buffer(0, syn[i], td, st);
		free(er.buffer);
	}
}

#define SHAPES(P)                                                          \
static void                                                                \
shapes_##P(void) {                                                         \
	/* the id and the open type OPTIONAL in the root */                    \
	{                                                                      \
		P##_Opt_t v;                                                       \
		memset(&v, 0, sizeof(v));                                          \
		EXPECT(asn_DEF_##P##_Opt, &v, OK, "both absent (10.17)");          \
		v.id = new_int(1);                                                 \
		EXPECT(asn_DEF_##P##_Opt, &v, OK, "id present, open type absent"); \
		v.val = (struct P##_Opt__val *)calloc(1, sizeof(*v.val));          \
		SET_BOOL(*v.val, P##_Opt__val);                                    \
		EXPECT(asn_DEF_##P##_Opt, &v, OK, "id 1, BOOLEAN");                \
		SET_INT(*v.val, P##_Opt__val);                                     \
		EXPECT(asn_DEF_##P##_Opt, &v, BAD, "id 1, INTEGER (wrong alt)");   \
		*v.id = 99;                                                        \
		EXPECT(asn_DEF_##P##_Opt, &v, BAD, "id 99 of a closed set");       \
		free(v.id);                                                        \
		v.id = 0;                                                          \
		SET_BOOL(*v.val, P##_Opt__val);                                    \
		EXPECT(asn_DEF_##P##_Opt, &v, BAD, "id absent, BOOLEAN (10.18)");  \
		encoders_probe(&asn_DEF_##P##_Opt, &v);                            \
		SET_INT(*v.val, P##_Opt__val);                                     \
		EXPECT(asn_DEF_##P##_Opt, &v, BAD, "id absent, INTEGER (10.18)");  \
		free(v.val);                                                       \
	}                                                                      \
	/* the id OPTIONAL, the open type mandatory */                         \
	{                                                                      \
		P##_Mand_t v;                                                      \
		memset(&v, 0, sizeof(v));                                          \
		SET_BOOL(v.val, P##_Mand__val);                                    \
		EXPECT(asn_DEF_##P##_Mand, &v, BAD, "id absent, mandatory val");   \
		encoders_probe(&asn_DEF_##P##_Mand, &v);                           \
		v.id = new_int(1);                                                 \
		EXPECT(asn_DEF_##P##_Mand, &v, OK, "id 1, BOOLEAN");               \
		free(v.id);                                                        \
	}                                                                      \
	/* a value field (not an open type) of the object */                   \
	{                                                                      \
		P##_Fld_t v;                                                       \
		Crit_t crit = Crit_reject;                                         \
		memset(&v, 0, sizeof(v));                                          \
		EXPECT(asn_DEF_##P##_Fld, &v, OK, "both absent");                  \
		v.crit = &crit;                                                    \
		EXPECT(asn_DEF_##P##_Fld, &v, BAD, "id absent, crit present");     \
		encoders_probe(&asn_DEF_##P##_Fld, &v);                            \
		v.id = new_int(1);                                                 \
		EXPECT(asn_DEF_##P##_Fld, &v, OK, "id 1, crit reject");            \
		crit = Crit_ignore;                                                \
		EXPECT(asn_DEF_##P##_Fld, &v, BAD, "id 1, crit ignore (wrong)");   \
		v.crit = 0;                                                        \
		EXPECT(asn_DEF_##P##_Fld, &v, OK, "id 1, crit absent");            \
		free(v.id);                                                        \
	}                                                                      \
	/* the id in an extension addition group, the open type in the root */ \
	{                                                                      \
		P##_GId_t v;                                                       \
		struct P##_GId__ext1 g;                                            \
		memset(&v, 0, sizeof(v));                                          \
		memset(&g, 0, sizeof(g));                                          \
		EXPECT(asn_DEF_##P##_GId, &v, OK, "nothing present");             \
		v.val = (struct P##_GId__val *)calloc(1, sizeof(*v.val));          \
		SET_BOOL(*v.val, P##_GId__val);                                    \
		EXPECT(asn_DEF_##P##_GId, &v, BAD, "id group absent (10.18)");     \
		encoders_probe(&asn_DEF_##P##_GId, &v);                            \
		v.ext1 = &g;                                                       \
		g.gid = 1;                                                         \
		EXPECT(asn_DEF_##P##_GId, &v, OK, "id 1 in the group, BOOLEAN");   \
		SET_INT(*v.val, P##_GId__val);                                     \
		EXPECT(asn_DEF_##P##_GId, &v, BAD, "id 1 in the group, INTEGER");  \
		v.ext1 = 0;                                                        \
		free(v.val);                                                       \
		v.val = 0;                                                         \
		v.ext1 = &g;                                                       \
		EXPECT(asn_DEF_##P##_GId, &v, OK, "group, open type absent");      \
	}                                                                      \
	/* the id OPTIONAL in the root, the open type in a group */            \
	{                                                                      \
		P##_GVal_t v;                                                      \
		struct P##_GVal__ext1 g;                                           \
		memset(&v, 0, sizeof(v));                                          \
		memset(&g, 0, sizeof(g));                                          \
		SET_BOOL(g.val, P##_GVal__ext1__val);                              \
		EXPECT(asn_DEF_##P##_GVal, &v, OK, "group absent");                \
		v.ext1 = &g;                                                       \
		EXPECT(asn_DEF_##P##_GVal, &v, BAD, "id absent, group (10.18)");   \
		encoders_probe(&asn_DEF_##P##_GVal, &v);                           \
		v.id = new_int(1);                                                 \
		EXPECT(asn_DEF_##P##_GVal, &v, OK, "id 1, BOOLEAN in the group");  \
		free(v.id);                                                        \
	}                                                                      \
	/* the id in one group, the open type in the next */                   \
	{                                                                      \
		P##_GTwo_t v;                                                      \
		struct P##_GTwo__ext1 g1;                                          \
		struct P##_GTwo__ext2 g2;                                          \
		memset(&v, 0, sizeof(v));                                          \
		memset(&g1, 0, sizeof(g1));                                        \
		memset(&g2, 0, sizeof(g2));                                        \
		SET_BOOL(g2.tval, P##_GTwo__ext2__tval);                           \
		EXPECT(asn_DEF_##P##_GTwo, &v, OK, "no group");                    \
		v.ext2 = &g2;                                                      \
		EXPECT(asn_DEF_##P##_GTwo, &v, BAD, "id group absent (10.18)");    \
		encoders_probe(&asn_DEF_##P##_GTwo, &v);                           \
		v.ext1 = &g1;                                                      \
		g1.tid = 1;                                                        \
		EXPECT(asn_DEF_##P##_GTwo, &v, OK, "id 1, BOOLEAN");               \
		g1.tid = 2;                                                        \
		EXPECT(asn_DEF_##P##_GTwo, &v, BAD, "id 2, BOOLEAN (wrong alt)");  \
		v.ext2 = 0;                                                        \
		EXPECT(asn_DEF_##P##_GTwo, &v, OK, "id group only");               \
	}                                                                      \
	/* the open type in a group, its id an OPTIONAL addition after it */   \
	{                                                                      \
		P##_GLater_t v;                                                    \
		struct P##_GLater__ext1 g;                                         \
		memset(&v, 0, sizeof(v));                                          \
		memset(&g, 0, sizeof(g));                                          \
		SET_BOOL(g.lval, P##_GLater__ext1__lval);                          \
		EXPECT(asn_DEF_##P##_GLater, &v, OK, "no group");                  \
		v.ext1 = &g;                                                       \
		EXPECT(asn_DEF_##P##_GLater, &v, BAD, "id absent (10.18)");        \
		encoders_probe(&asn_DEF_##P##_GLater, &v);                         \
		v.lid = new_int(1);                                                \
		EXPECT(asn_DEF_##P##_GLater, &v, OK, "id 1, BOOLEAN");             \
		free(v.lid);                                                       \
	}                                                                      \
	/* an inline SEQUENCE or SET with the id and the open type */          \
	{                                                                      \
		P##_Inl_t v;                                                       \
		memset(&v, 0, sizeof(v));                                          \
		EXPECT(asn_DEF_##P##_Inl, &v, OK, "both absent");                  \
		v.inl.ival = (struct P##_Inl__inl__ival *)calloc(1, sizeof(*v.inl.ival)); \
		SET_BOOL(*v.inl.ival, P##_Inl__inl__ival);                         \
		EXPECT(asn_DEF_##P##_Inl, &v, BAD, "inline, id absent (10.18)");   \
		encoders_probe(&asn_DEF_##P##_Inl, &v);                            \
		v.inl.iid = new_int(1);                                            \
		EXPECT(asn_DEF_##P##_Inl, &v, OK, "inline, id 1, BOOLEAN");        \
		free(v.inl.iid);                                                   \
		free(v.inl.ival);                                                  \
	}                                                                      \
	/* an extensible object set: the id absent is still refused, an id */  \
	/* no object has (X.681 12.9) selects the unknown alternative */       \
	{                                                                      \
		P##_XOpt_t v;                                                      \
		memset(&v, 0, sizeof(v));                                          \
		EXPECT(asn_DEF_##P##_XOpt, &v, OK, "both absent");                 \
		v.val = (struct P##_XOpt__val *)calloc(1, sizeof(*v.val));         \
		SET_BOOL(*v.val, P##_XOpt__val);                                   \
		EXPECT(asn_DEF_##P##_XOpt, &v, BAD, "extensible, id absent");      \
		encoders_probe(&asn_DEF_##P##_XOpt, &v);                           \
		v.id = new_int(1);                                                 \
		EXPECT(asn_DEF_##P##_XOpt, &v, OK, "extensible, id 1, BOOLEAN");   \
		*v.id = 99;                                                        \
		v.val->present = P##_XOpt__val_PR_unknown;                         \
		memset(&v.val->choice, 0, sizeof(v.val->choice));                  \
		v.val->choice.unknown.codec = OPEN_TYPE_RAW_BER;                   \
		assert(OCTET_STRING_fromBuf(&v.val->choice.unknown.raw,            \
		                            "\x01\x01\xff", 3) == 0);               \
		EXPECT(asn_DEF_##P##_XOpt, &v, OK, "extensible, id 99, unknown");  \
		free(v.id);                                                        \
		v.id = 0;                                                          \
		EXPECT(asn_DEF_##P##_XOpt, &v, BAD, "extensible, id absent, unknown"); \
		OCTET_STRING_free(&asn_DEF_OCTET_STRING, &v.val->choice.unknown.raw, ASFM_FREE_UNDERLYING); \
		free(v.val);                                                       \
	}                                                                      \
	{                                                                      \
		P##_XGId_t v;                                                      \
		memset(&v, 0, sizeof(v));                                          \
		v.val = (struct P##_XGId__val *)calloc(1, sizeof(*v.val));         \
		SET_BOOL(*v.val, P##_XGId__val);                                   \
		EXPECT(asn_DEF_##P##_XGId, &v, BAD, "extensible, id group absent"); \
		free(v.val);                                                       \
	}                                                                      \
    /* the id behind an OPTIONAL member on a dotted path (X.682 10.8) */   \
    {                                                                      \
        P##_DotOpt_t v;                                                    \
        struct P##_DotOpt__n n;                                            \
        memset(&v, 0, sizeof(v));                                          \
        memset(&n, 0, sizeof(n));                                          \
        EXPECT(asn_DEF_##P##_DotOpt, &v, OK, "n and val absent");          \
        v.val = (struct P##_DotOpt__val *)calloc(1, sizeof(*v.val));       \
        SET_BOOL(*v.val, P##_DotOpt__val);                                 \
        EXPECT(asn_DEF_##P##_DotOpt, &v, BAD, "n absent, val present");    \
        encoders_probe(&asn_DEF_##P##_DotOpt, &v);                         \
        v.n = &n;                                                          \
        n.id = 1;                                                          \
        EXPECT(asn_DEF_##P##_DotOpt, &v, OK, "n.id 1, BOOLEAN");           \
        n.id = 2;                                                          \
        EXPECT(asn_DEF_##P##_DotOpt, &v, BAD, "n.id 2, BOOLEAN (wrong alt)");\
        free(v.val);                                                       \
    }                                                                      \
    /* an OPTIONAL id inside a member on a dotted path */                  \
    {                                                                      \
        P##_DotId_t v;                                                     \
        memset(&v, 0, sizeof(v));                                          \
        EXPECT(asn_DEF_##P##_DotId, &v, OK, "val absent");                 \
        v.val = (struct P##_DotId__val *)calloc(1, sizeof(*v.val));        \
        SET_BOOL(*v.val, P##_DotId__val);                                  \
        EXPECT(asn_DEF_##P##_DotId, &v, BAD, "n.id absent, val present");  \
        encoders_probe(&asn_DEF_##P##_DotId, &v);                          \
        v.n.id = new_int(1);                                               \
        EXPECT(asn_DEF_##P##_DotId, &v, OK, "n.id 1, BOOLEAN");            \
        free(v.n.id);                                                      \
        free(v.val);                                                       \
    }                                                                      \
    /* the id in a CHOICE alternative that is not the chosen one */        \
    {                                                                      \
        P##_Chs_t v;                                                       \
        memset(&v, 0, sizeof(v));                                          \
        v.sel.present = P##_Chs__sel_PR_y;                                 \
        v.sel.choice.y = 1;                                                \
        EXPECT(asn_DEF_##P##_Chs, &v, OK, "sel y, val absent (10.17)");    \
        v.val = (struct P##_Chs__val *)calloc(1, sizeof(*v.val));          \
        SET_BOOL(*v.val, P##_Chs__val);                                    \
        EXPECT(asn_DEF_##P##_Chs, &v, BAD, "sel y, val present (10.18)");  \
        encoders_probe(&asn_DEF_##P##_Chs, &v);                            \
        v.sel.present = P##_Chs__sel_PR_x;                                 \
        memset(&v.sel.choice, 0, sizeof(v.sel.choice));                    \
        v.sel.choice.x.id = 1;                                             \
        EXPECT(asn_DEF_##P##_Chs, &v, OK, "sel x id 1, BOOLEAN");          \
        v.sel.choice.x.id = 2;                                             \
        EXPECT(asn_DEF_##P##_Chs, &v, BAD, "sel x id 2, BOOLEAN (wrong alt)");\
        free(v.val);                                                       \
    }                                                                      \
    /* an extensible set without an object: an absent id is not unknown */ \
    {                                                                      \
        P##_EOpt_t v;                                                      \
        memset(&v, 0, sizeof(v));                                          \
        EXPECT(asn_DEF_##P##_EOpt, &v, OK, "both absent");                 \
        v.val = (struct P##_EOpt__val *)calloc(1, sizeof(*v.val));         \
        v.val->present = P##_EOpt__val_PR_unknown;                         \
        v.val->choice.unknown.codec = OPEN_TYPE_RAW_BER;                   \
        assert(OCTET_STRING_fromBuf(&v.val->choice.unknown.raw,            \
                                    "\x01\x01\xff", 3) == 0);              \
        EXPECT(asn_DEF_##P##_EOpt, &v, BAD, "empty set, id absent (10.18)");\
        v.id = new_int(7);                                                 \
        EXPECT(asn_DEF_##P##_EOpt, &v, OK, "empty set, id 7, unknown");    \
        free(v.id);                                                        \
        OCTET_STRING_free(&asn_DEF_OCTET_STRING, &v.val->choice.unknown.raw, ASFM_FREE_UNDERLYING);\
        free(v.val);                                                       \
    }                                                                      \
}

SHAPES(Sq)
SHAPES(St)

int
main(void) {
	shapes_Sq();
	shapes_St();
	printf("check-256: PASS\n");
	return 0;
}
