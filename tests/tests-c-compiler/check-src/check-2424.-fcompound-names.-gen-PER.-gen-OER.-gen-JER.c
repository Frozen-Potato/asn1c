/*
 * 2424: what closed and extensible object sets permit (X.681 12.8, 12.9,
 * E.2; X.682 10.19, 10.20). In each list: the values of the object, another
 * value, an object without the field, keys of two objects, keys of none.
 */
#undef NDEBUG
#include <stdio.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <OneUc.h>
#include <TwoUc.h>
#include <VsUc.h>
#include <VmUc.h>
#include <FuUc.h>
#include <VaUc.h>
#include <VbUc.h>
#include <OpUc.h>
#include <OmUc.h>
#include <LiUc.h>
#include <SiUc.h>
#include <SsUc.h>
#include <OneUx.h>
#include <TwoUx.h>
#include <VsUx.h>
#include <VmUx.h>
#include <FuUx.h>
#include <VaUx.h>
#include <VbUx.h>
#include <OpUx.h>
#include <OmUx.h>
#include <LiUx.h>
#include <SiUx.h>
#include <SsUx.h>
#include <OneNc.h>
#include <TwoNc.h>
#include <VsNc.h>
#include <VmNc.h>
#include <FuNc.h>
#include <VaNc.h>
#include <VbNc.h>
#include <OpNc.h>
#include <OmNc.h>
#include <LiNc.h>
#include <SiNc.h>
#include <SsNc.h>
#include <OneNx.h>
#include <TwoNx.h>
#include <VsNx.h>
#include <VmNx.h>
#include <FuNx.h>
#include <VaNx.h>
#include <VbNx.h>
#include <OpNx.h>
#include <OmNx.h>
#include <LiNx.h>
#include <SiNx.h>
#include <SsNx.h>

static int wrong;

static void *
read_value(const asn_TYPE_descriptor_t *td, const char *body) {
	char xer[300];
	void *st = 0;

	snprintf(xer, sizeof(xer), "<%s>%s</%s>", td->xml_tag, body, td->xml_tag);
	assert(asn_decode(0, ATS_BASIC_XER, td, &st, xer, strlen(xer)).code
	       == RC_OK);
	return st;
}

/* want: 1 accepted, 0 refused */
static void
check(const asn_TYPE_descriptor_t *td, void *st, const char *what, int want) {
	int got = asn_check_constraints(td, st, 0, 0) == 0;

	if(got != want) {
		fprintf(stderr, "%s %s: %s\n", td->name, what,
		        got ? "accepted" : "refused");
		wrong++;
	}
	ASN_STRUCT_FREE(*td, st);
}

static void
chk(const asn_TYPE_descriptor_t *td, const char *body, int want) {
	check(td, read_value(td, body), body, want);
}

static void
draw(const asn_TYPE_descriptor_t *td) {
	int i, filled = 0;

	for(i = 0; i < 200; i++) {
		void *st = 0;
		if(asn_random_fill(td, &st, 64) == 0) {
			filled++;
			check(td, st, "random value", 1);
		} else {
			ASN_STRUCT_FREE(*td, st);
		}
	}
	assert(filled);
}

#define K(a, b) "<a>" #a "</a><b>" #b "</b>"
#define N(x) "<n>" x "</n>"
#define I(x) "<n><INTEGER>" x "</INTEGER></n>"
#define B "<n><BOOLEAN><true/></BOOLEAN></n>"
#define L(x) "<n><INTEGER>" x "</INTEGER></n>"

/* an open type value which its keys do not select: they are set after it */
#define OPEN(T, v, ka, kb, value, want)                           \
	do {                                                      \
		T##v##_t *p = read_value(&asn_DEF_##T##v, value); \
		p->a = ka;                                        \
		p->b = kb;                                        \
		check(&asn_DEF_##T##v, p, "keys " #ka " " #kb     \
		      " with " value, want);                      \
	} while(0)

int
main(void) {
	chk(&asn_DEF_OneUc, K(1,1) N("7"), 1);
	chk(&asn_DEF_OneUc, K(1,1) N("8"), 0);
	chk(&asn_DEF_OneUc, K(2,2) N("8"), 0);
	chk(&asn_DEF_OneUc, K(1,1) N("7"), 1);
	chk(&asn_DEF_OneUc, K(9,9) N("8"), 0);
	chk(&asn_DEF_TwoUc, K(1,1) N("7"), 1);
	chk(&asn_DEF_TwoUc, K(1,1) N("8"), 0);
	chk(&asn_DEF_TwoUc, K(2,2) N("8"), 0);
	chk(&asn_DEF_TwoUc, K(1,2) N("7"), 0);
	chk(&asn_DEF_TwoUc, K(9,9) N("8"), 0);
	chk(&asn_DEF_FuUc, K(1,1) N("7"), 1);
	chk(&asn_DEF_FuUc, K(1,1) N("8"), 0);
	chk(&asn_DEF_FuUc, K(2,2) N("8"), 0);
	chk(&asn_DEF_FuUc, K(1,2) N("7"), 0);
	chk(&asn_DEF_FuUc, K(9,9) N("8"), 0);
	chk(&asn_DEF_VsUc, K(1,1) N("2"), 1);
	chk(&asn_DEF_VsUc, K(1,1) N("3"), 0);
	chk(&asn_DEF_VsUc, K(2,2) N("3"), 0);
	chk(&asn_DEF_VsUc, K(1,1) N("1"), 1);
	chk(&asn_DEF_VsUc, K(9,9) N("3"), 0);
	chk(&asn_DEF_VmUc, K(1,1) N("2"), 1);
	chk(&asn_DEF_VmUc, K(1,1) N("3"), 0);
	chk(&asn_DEF_VmUc, K(2,2) N("2"), 0);
	chk(&asn_DEF_VmUc, K(1,2) N("2"), 0);
	chk(&asn_DEF_VmUc, K(9,9) N("2"), 0);
	chk(&asn_DEF_LiUc, K(1,1) L("7"), 1);
	chk(&asn_DEF_LiUc, K(1,1) L("8"), 0);
	chk(&asn_DEF_LiUc, K(2,2) L("8"), 0);
	chk(&asn_DEF_LiUc, K(1,2) L("7"), 0);
	chk(&asn_DEF_LiUc, K(9,9) L("8"), 0);
	chk(&asn_DEF_SiUc, N("7"), 1);
	chk(&asn_DEF_SiUc, N("8"), 0);
	chk(&asn_DEF_SiUc, N("7"), 1);
	chk(&asn_DEF_SiUc, N("7"), 1);
	chk(&asn_DEF_SiUc, N("7"), 1);
	chk(&asn_DEF_SsUc, N("2"), 1);
	chk(&asn_DEF_SsUc, N("3"), 0);
	chk(&asn_DEF_SsUc, N("1"), 1);
	chk(&asn_DEF_SsUc, N("2"), 1);
	chk(&asn_DEF_SsUc, N("1"), 1);
	chk(&asn_DEF_VaUc, K(1,1) I("5"), 1);
	chk(&asn_DEF_VaUc, K(1,1) I("6"), 0);
	chk(&asn_DEF_VbUc, K(1,1) I("5"), 1);
	chk(&asn_DEF_VbUc, K(1,1) I("6"), 0);
	chk(&asn_DEF_OpUc, K(1,1) I("5"), 1);
	chk(&asn_DEF_OpUc, K(2,2) B, 1);
	OPEN(Op, Uc, 1, 1, K(2,2) B, 0);
	chk(&asn_DEF_OmUc, K(1,1) I("5"), 1);
	chk(&asn_DEF_OmUc, K(2,2) B, 1);
	OPEN(Om, Uc, 1, 1, K(2,2) B, 0);
	OPEN(Om, Uc, 1, 2, K(1,1) I("5"), 0);
	OPEN(Vb, Uc, 1, 2, K(1,1) I("5"), 0);
	OPEN(Om, Uc, 9, 9, K(1,1) I("5"), 0);
	chk(&asn_DEF_OneUx, K(1,1) N("7"), 1);
	chk(&asn_DEF_OneUx, K(1,1) N("8"), 0);
	chk(&asn_DEF_OneUx, K(2,2) N("8"), 0);
	chk(&asn_DEF_OneUx, K(1,1) N("7"), 1);
	chk(&asn_DEF_OneUx, K(9,9) N("8"), 1);
	chk(&asn_DEF_TwoUx, K(1,1) N("7"), 1);
	chk(&asn_DEF_TwoUx, K(1,1) N("8"), 0);
	chk(&asn_DEF_TwoUx, K(2,2) N("8"), 0);
	chk(&asn_DEF_TwoUx, K(1,2) N("7"), 0);
	chk(&asn_DEF_TwoUx, K(9,9) N("8"), 1);
	chk(&asn_DEF_FuUx, K(1,1) N("7"), 1);
	chk(&asn_DEF_FuUx, K(1,1) N("8"), 0);
	chk(&asn_DEF_FuUx, K(2,2) N("8"), 0);
	chk(&asn_DEF_FuUx, K(1,2) N("7"), 0);
	chk(&asn_DEF_FuUx, K(9,9) N("8"), 1);
	chk(&asn_DEF_VsUx, K(1,1) N("2"), 1);
	chk(&asn_DEF_VsUx, K(1,1) N("3"), 0);
	chk(&asn_DEF_VsUx, K(2,2) N("3"), 0);
	chk(&asn_DEF_VsUx, K(1,1) N("1"), 1);
	chk(&asn_DEF_VsUx, K(9,9) N("3"), 1);
	chk(&asn_DEF_VmUx, K(1,1) N("2"), 1);
	chk(&asn_DEF_VmUx, K(1,1) N("3"), 0);
	chk(&asn_DEF_VmUx, K(2,2) N("2"), 0);
	chk(&asn_DEF_VmUx, K(1,2) N("2"), 0);
	chk(&asn_DEF_VmUx, K(9,9) N("2"), 1);
	chk(&asn_DEF_LiUx, K(1,1) L("7"), 1);
	chk(&asn_DEF_LiUx, K(1,1) L("8"), 0);
	chk(&asn_DEF_LiUx, K(2,2) L("8"), 0);
	chk(&asn_DEF_LiUx, K(1,2) L("7"), 0);
	chk(&asn_DEF_LiUx, K(9,9) L("8"), 1);
	chk(&asn_DEF_SiUx, N("7"), 1);
	chk(&asn_DEF_SiUx, N("8"), 1);
	chk(&asn_DEF_SiUx, N("7"), 1);
	chk(&asn_DEF_SiUx, N("7"), 1);
	chk(&asn_DEF_SiUx, N("7"), 1);
	chk(&asn_DEF_SsUx, N("2"), 1);
	chk(&asn_DEF_SsUx, N("3"), 1);
	chk(&asn_DEF_SsUx, N("1"), 1);
	chk(&asn_DEF_SsUx, N("2"), 1);
	chk(&asn_DEF_SsUx, N("1"), 1);
	chk(&asn_DEF_VaUx, K(1,1) I("5"), 1);
	chk(&asn_DEF_VaUx, K(1,1) I("6"), 0);
	chk(&asn_DEF_VbUx, K(1,1) I("5"), 1);
	chk(&asn_DEF_VbUx, K(1,1) I("6"), 0);
	chk(&asn_DEF_OpUx, K(1,1) I("5"), 1);
	chk(&asn_DEF_OpUx, K(2,2) B, 1);
	OPEN(Op, Ux, 1, 1, K(2,2) B, 0);
	chk(&asn_DEF_OmUx, K(1,1) I("5"), 1);
	chk(&asn_DEF_OmUx, K(2,2) B, 1);
	OPEN(Om, Ux, 1, 1, K(2,2) B, 0);
	OPEN(Om, Ux, 1, 2, K(1,1) I("5"), 0);
	OPEN(Vb, Ux, 1, 2, K(1,1) I("5"), 0);
	OPEN(Om, Ux, 9, 9, K(1,1) I("5"), 1);
	chk(&asn_DEF_OneNc, K(1,1) N("7"), 1);
	chk(&asn_DEF_OneNc, K(1,1) N("8"), 0);
	chk(&asn_DEF_OneNc, K(2,2) N("8"), 0);
	chk(&asn_DEF_OneNc, K(1,1) N("7"), 1);
	chk(&asn_DEF_OneNc, K(9,9) N("8"), 0);
	chk(&asn_DEF_TwoNc, K(1,1) N("7"), 1);
	chk(&asn_DEF_TwoNc, K(1,1) N("8"), 0);
	chk(&asn_DEF_TwoNc, K(2,2) N("8"), 0);
	chk(&asn_DEF_TwoNc, K(1,2) N("7"), 0);
	chk(&asn_DEF_TwoNc, K(9,9) N("8"), 0);
	chk(&asn_DEF_FuNc, K(1,1) N("7"), 1);
	chk(&asn_DEF_FuNc, K(1,1) N("8"), 0);
	chk(&asn_DEF_FuNc, K(2,2) N("8"), 0);
	chk(&asn_DEF_FuNc, K(1,2) N("7"), 0);
	chk(&asn_DEF_FuNc, K(9,9) N("8"), 0);
	chk(&asn_DEF_VsNc, K(1,1) N("2"), 1);
	chk(&asn_DEF_VsNc, K(1,1) N("3"), 0);
	chk(&asn_DEF_VsNc, K(2,2) N("3"), 0);
	chk(&asn_DEF_VsNc, K(1,1) N("1"), 1);
	chk(&asn_DEF_VsNc, K(9,9) N("3"), 0);
	chk(&asn_DEF_VmNc, K(1,1) N("2"), 1);
	chk(&asn_DEF_VmNc, K(1,1) N("3"), 0);
	chk(&asn_DEF_VmNc, K(2,2) N("2"), 0);
	chk(&asn_DEF_VmNc, K(1,2) N("2"), 0);
	chk(&asn_DEF_VmNc, K(9,9) N("2"), 0);
	chk(&asn_DEF_LiNc, K(1,1) L("7"), 1);
	chk(&asn_DEF_LiNc, K(1,1) L("8"), 0);
	chk(&asn_DEF_LiNc, K(2,2) L("8"), 0);
	chk(&asn_DEF_LiNc, K(1,2) L("7"), 0);
	chk(&asn_DEF_LiNc, K(9,9) L("8"), 0);
	chk(&asn_DEF_SiNc, N("7"), 1);
	chk(&asn_DEF_SiNc, N("8"), 0);
	chk(&asn_DEF_SiNc, N("7"), 1);
	chk(&asn_DEF_SiNc, N("7"), 1);
	chk(&asn_DEF_SiNc, N("7"), 1);
	chk(&asn_DEF_SsNc, N("2"), 1);
	chk(&asn_DEF_SsNc, N("3"), 0);
	chk(&asn_DEF_SsNc, N("1"), 1);
	chk(&asn_DEF_SsNc, N("2"), 1);
	chk(&asn_DEF_SsNc, N("1"), 1);
	chk(&asn_DEF_VaNc, K(1,1) I("5"), 1);
	chk(&asn_DEF_VaNc, K(1,1) I("6"), 1);
	chk(&asn_DEF_VbNc, K(1,1) I("5"), 1);
	chk(&asn_DEF_VbNc, K(1,1) I("6"), 1);
	chk(&asn_DEF_OpNc, K(1,1) I("5"), 1);
	chk(&asn_DEF_OpNc, K(2,2) B, 1);
	OPEN(Op, Nc, 1, 1, K(2,2) B, 0);
	chk(&asn_DEF_OmNc, K(1,1) I("5"), 1);
	chk(&asn_DEF_OmNc, K(2,2) B, 1);
	OPEN(Om, Nc, 1, 1, K(2,2) B, 0);
	OPEN(Om, Nc, 1, 2, K(1,1) I("5"), 0);
	OPEN(Vb, Nc, 1, 2, K(1,1) I("5"), 0);
	OPEN(Om, Nc, 9, 9, K(1,1) I("5"), 0);
	chk(&asn_DEF_OneNx, K(1,1) N("7"), 1);
	chk(&asn_DEF_OneNx, K(1,1) N("8"), 1);
	chk(&asn_DEF_OneNx, K(2,2) N("8"), 1);
	chk(&asn_DEF_OneNx, K(1,1) N("7"), 1);
	chk(&asn_DEF_OneNx, K(9,9) N("8"), 1);
	chk(&asn_DEF_TwoNx, K(1,1) N("7"), 1);
	chk(&asn_DEF_TwoNx, K(1,1) N("8"), 1);
	chk(&asn_DEF_TwoNx, K(2,2) N("8"), 1);
	chk(&asn_DEF_TwoNx, K(1,2) N("7"), 1);
	chk(&asn_DEF_TwoNx, K(9,9) N("8"), 1);
	chk(&asn_DEF_FuNx, K(1,1) N("7"), 1);
	chk(&asn_DEF_FuNx, K(1,1) N("8"), 1);
	chk(&asn_DEF_FuNx, K(2,2) N("8"), 1);
	chk(&asn_DEF_FuNx, K(1,2) N("7"), 1);
	chk(&asn_DEF_FuNx, K(9,9) N("8"), 1);
	chk(&asn_DEF_VsNx, K(1,1) N("2"), 1);
	chk(&asn_DEF_VsNx, K(1,1) N("3"), 1);
	chk(&asn_DEF_VsNx, K(2,2) N("3"), 1);
	chk(&asn_DEF_VsNx, K(1,1) N("1"), 1);
	chk(&asn_DEF_VsNx, K(9,9) N("3"), 1);
	chk(&asn_DEF_VmNx, K(1,1) N("2"), 1);
	chk(&asn_DEF_VmNx, K(1,1) N("3"), 1);
	chk(&asn_DEF_VmNx, K(2,2) N("2"), 1);
	chk(&asn_DEF_VmNx, K(1,2) N("2"), 1);
	chk(&asn_DEF_VmNx, K(9,9) N("2"), 1);
	chk(&asn_DEF_LiNx, K(1,1) L("7"), 1);
	chk(&asn_DEF_LiNx, K(1,1) L("8"), 1);
	chk(&asn_DEF_LiNx, K(2,2) L("8"), 1);
	chk(&asn_DEF_LiNx, K(1,2) L("7"), 1);
	chk(&asn_DEF_LiNx, K(9,9) L("8"), 1);
	chk(&asn_DEF_SiNx, N("7"), 1);
	chk(&asn_DEF_SiNx, N("8"), 1);
	chk(&asn_DEF_SiNx, N("7"), 1);
	chk(&asn_DEF_SiNx, N("7"), 1);
	chk(&asn_DEF_SiNx, N("7"), 1);
	chk(&asn_DEF_SsNx, N("2"), 1);
	chk(&asn_DEF_SsNx, N("3"), 1);
	chk(&asn_DEF_SsNx, N("1"), 1);
	chk(&asn_DEF_SsNx, N("2"), 1);
	chk(&asn_DEF_SsNx, N("1"), 1);
	chk(&asn_DEF_VaNx, K(1,1) I("5"), 1);
	chk(&asn_DEF_VaNx, K(1,1) I("6"), 1);
	chk(&asn_DEF_VbNx, K(1,1) I("5"), 1);
	chk(&asn_DEF_VbNx, K(1,1) I("6"), 1);
	chk(&asn_DEF_OpNx, K(1,1) I("5"), 1);
	chk(&asn_DEF_OpNx, K(2,2) B, 1);
	OPEN(Op, Nx, 1, 1, K(2,2) B, 1);
	chk(&asn_DEF_OmNx, K(1,1) I("5"), 1);
	chk(&asn_DEF_OmNx, K(2,2) B, 1);
	OPEN(Om, Nx, 1, 1, K(2,2) B, 1);
	OPEN(Om, Nx, 1, 2, K(1,1) I("5"), 1);
	OPEN(Vb, Nx, 1, 2, K(1,1) I("5"), 1);
	OPEN(Om, Nx, 9, 9, K(1,1) I("5"), 1);

	draw(&asn_DEF_OneUc);
	draw(&asn_DEF_TwoUc);
	draw(&asn_DEF_VsUc);
	draw(&asn_DEF_VmUc);
	draw(&asn_DEF_FuUc);
	draw(&asn_DEF_VaUc);
	draw(&asn_DEF_VbUc);
	draw(&asn_DEF_OpUc);
	draw(&asn_DEF_OmUc);
	draw(&asn_DEF_LiUc);
	draw(&asn_DEF_SiUc);
	draw(&asn_DEF_SsUc);
	draw(&asn_DEF_OneUx);
	draw(&asn_DEF_TwoUx);
	draw(&asn_DEF_VsUx);
	draw(&asn_DEF_VmUx);
	draw(&asn_DEF_FuUx);
	draw(&asn_DEF_VaUx);
	draw(&asn_DEF_VbUx);
	draw(&asn_DEF_OpUx);
	draw(&asn_DEF_OmUx);
	draw(&asn_DEF_LiUx);
	draw(&asn_DEF_SiUx);
	draw(&asn_DEF_SsUx);
	draw(&asn_DEF_OneNc);
	draw(&asn_DEF_TwoNc);
	draw(&asn_DEF_VsNc);
	draw(&asn_DEF_VmNc);
	draw(&asn_DEF_FuNc);
	draw(&asn_DEF_VaNc);
	draw(&asn_DEF_VbNc);
	draw(&asn_DEF_OpNc);
	draw(&asn_DEF_OmNc);
	draw(&asn_DEF_LiNc);
	draw(&asn_DEF_SiNc);
	draw(&asn_DEF_SsNc);
	draw(&asn_DEF_OneNx);
	draw(&asn_DEF_TwoNx);
	draw(&asn_DEF_VsNx);
	draw(&asn_DEF_VmNx);
	draw(&asn_DEF_FuNx);
	draw(&asn_DEF_VaNx);
	draw(&asn_DEF_VbNx);
	draw(&asn_DEF_OpNx);
	draw(&asn_DEF_OmNx);
	draw(&asn_DEF_LiNx);
	draw(&asn_DEF_SiNx);
	draw(&asn_DEF_SsNx);

	assert(!wrong);
	return 0;
}
