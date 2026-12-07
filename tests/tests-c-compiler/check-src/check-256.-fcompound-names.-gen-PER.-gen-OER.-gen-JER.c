/*
 * The same as check-256.-fcompound-names.-fopen-type-unknown.-gen-PER.-gen-OER.-gen-JER.c,
 * built without -fopen-type-unknown (see 256-absent-id-OK.asn1): an
 * identifier that is present but that no object of an EXTENSIBLE object set
 * has selects nothing, and the value is accepted (X.681 12.9: an encoding
 * may use other objects of the class for such an identifier), while an
 * identifier that is ABSENT is refused when the open type is present
 * (X.682 10.18) and accepted when it is absent too (X.682 10.17). A closed
 * set refuses the unknown identifier (X.681 12.8).
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <Sq-Opt.h>
#include <Sq-XOpt.h>
#include <Sq-XGId.h>
#include <St-Opt.h>
#include <St-XOpt.h>
#include <St-XGId.h>
#include <Sq-DotOpt.h>
#include <Sq-DotId.h>
#include <Sq-Chs.h>
#include <St-DotOpt.h>
#include <St-DotId.h>
#include <St-Chs.h>

#define OK 0
#define BAD -1

static int
check(const asn_TYPE_descriptor_t *td, const void *st) {
	char errbuf[256];
	size_t errlen = sizeof(errbuf);
	return asn_check_constraints(td, st, errbuf, &errlen) ? BAD : OK;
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

static asn_int_t *
new_int(asn_int_t v) {
	asn_int_t *p = (asn_int_t *)calloc(1, sizeof(*p));
	assert(p);
	*p = v;
	return p;
}

#define SHAPES(P)                                                          \
static void                                                                \
shapes_##P(void) {                                                         \
	{                                                                      \
		P##_XOpt_t v;                                                      \
		memset(&v, 0, sizeof(v));                                          \
		EXPECT(asn_DEF_##P##_XOpt, &v, OK, "both absent (10.17)");         \
		v.val = (struct P##_XOpt__val *)calloc(1, sizeof(*v.val));         \
		v.val->present = P##_XOpt__val_PR_BOOLEAN;                         \
		v.val->choice.BOOLEAN = 1;                                         \
		EXPECT(asn_DEF_##P##_XOpt, &v, BAD, "id absent (10.18)");          \
		v.id = new_int(99);                                                \
		EXPECT(asn_DEF_##P##_XOpt, &v, OK, "id 99 of an extensible set");  \
		*v.id = 1;                                                         \
		EXPECT(asn_DEF_##P##_XOpt, &v, OK, "id 1, BOOLEAN");               \
		v.val->present = P##_XOpt__val_PR_INTEGER_0_255_;                  \
		EXPECT(asn_DEF_##P##_XOpt, &v, BAD, "id 1, INTEGER (wrong alt)");  \
		free(v.id);                                                        \
		v.id = 0;                                                          \
		free(v.val);                                                       \
		v.val = 0;                                                         \
		v.id = new_int(99);                                                \
		EXPECT(asn_DEF_##P##_XOpt, &v, OK, "id 99, open type absent");     \
		free(v.id);                                                        \
	}                                                                      \
	{                                                                      \
		P##_XGId_t v;                                                      \
		struct P##_XGId__ext1 g;                                           \
		memset(&v, 0, sizeof(v));                                          \
		memset(&g, 0, sizeof(g));                                          \
		v.val = (struct P##_XGId__val *)calloc(1, sizeof(*v.val));         \
		v.val->present = P##_XGId__val_PR_BOOLEAN;                         \
		EXPECT(asn_DEF_##P##_XGId, &v, BAD, "id group absent (10.18)");    \
		v.ext1 = &g;                                                       \
		g.gid = 99;                                                        \
		EXPECT(asn_DEF_##P##_XGId, &v, OK, "id 99 in the group");          \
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
        (*v.val).present = P##_DotOpt__val_PR_BOOLEAN;                     \
        EXPECT(asn_DEF_##P##_DotOpt, &v, BAD, "n absent, val present");    \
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
        (*v.val).present = P##_DotId__val_PR_BOOLEAN;                      \
        EXPECT(asn_DEF_##P##_DotId, &v, BAD, "n.id absent, val present");  \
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
        (*v.val).present = P##_Chs__val_PR_BOOLEAN;                        \
        EXPECT(asn_DEF_##P##_Chs, &v, BAD, "sel y, val present (10.18)");  \
        v.sel.present = P##_Chs__sel_PR_x;                                 \
        memset(&v.sel.choice, 0, sizeof(v.sel.choice));                    \
        v.sel.choice.x.id = 1;                                             \
        EXPECT(asn_DEF_##P##_Chs, &v, OK, "sel x id 1, BOOLEAN");          \
        v.sel.choice.x.id = 2;                                             \
        EXPECT(asn_DEF_##P##_Chs, &v, BAD, "sel x id 2, BOOLEAN (wrong alt)");\
        free(v.val);                                                       \
    }                                                                      \
}

SHAPES(Sq)
SHAPES(St)

int
main(void) {
	Sq_Opt_t c;
	shapes_Sq();
	shapes_St();
	/* a closed set refuses the unknown id (X.681 12.8), present or not */
	memset(&c, 0, sizeof(c));
	c.id = new_int(99);
	EXPECT(asn_DEF_Sq_Opt, &c, BAD, "id 99 of a closed set");
	free(c.id);
	printf("check-256: PASS\n");
	return 0;
}
