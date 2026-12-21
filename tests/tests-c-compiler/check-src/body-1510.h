/*
 * Row 546: an enumerator, a named number or a named bit whose C name would be
 * the name of the type's typedef, its function or an enumerator of another
 * type gets a trailing underscore; the ASN.1 name does not change.
 */
#undef NDEBUG
#include <assert.h>
#include <X.h>
#include <Ints.h>
#include <Bits.h>
#include <Fn.h>
#include <Pick.h>
#include <Y.h>
#include <Y-z.h>
#include <W.h>
#include <W-v.h>
#include <Ex.h>
#include <Hold.h>

#include "../check-src/rt-1470.h"

static void
text(const asn_TYPE_descriptor_t *td, enum asn_transfer_syntax s,
     const void *v, const char *want) {
	char buf[200];
	asn_enc_rval_t er = asn_encode_to_buffer(NULL, s, td, v, buf, sizeof(buf) - 1);
	assert(er.encoded > 0);
	buf[er.encoded] = '\0';
	assert(strstr(buf, want) != NULL);
}

int
main(void) {
	X_t x = X_t_;
	Ints_t ints = Ints_t_;
	Y_z_t yz = 2;
	enum Fn fn = Fn_free_;
	enum Bits bits = Bits_t_;
	asn_int_t dec = Fn_decode_ber_, zf = Y_z_free_;

	assert(X_s == 0 && X_t_ == 1);
	assert(Ints_t_ == 1 && Ints_free_ == 2 && Ints_s == 3);
	assert(Bits_t_ == 0 && Bits_print_ == 1 && Bits_s == 2);
	assert(Fn_constraint_ == 0 && Fn_decode_ber_ == 1 && Fn_encode_der_ == 2);
	assert(Fn_free_ == 3 && Fn_print_ == 4 && Fn_a == 5 && Fn_t_ == 6);
	assert(Pick_PR_t != Pick_PR_free);
	assert(Y_z_t_ == 0 && Y_z_free_ == 1 && Y_z_q == 2);
	assert(W_v_a == 0 && W_v_a_ == 1 && W_v_c == 0);
	assert(Ex_a == 0 && Ex_b == 1 && Ex_t_ == 2 && Ex_free_ == 3);
	(void)x; (void)ints; (void)yz; (void)fn; (void)bits;

	/* the ASN.1 names are the encoded ones */
	text(&asn_DEF_X, ATS_BASIC_XER, &x, "<t/>");
	text(&asn_DEF_X, ATS_JER, &x, "\"t\"");
	text(&asn_DEF_Fn, ATS_BASIC_XER, &dec, "<decode-ber/>");
	text(&asn_DEF_Y, ATS_BASIC_XER, &zf, "<z-free/>");

	assert(rt_values(&asn_DEF_X, 50) > 10);
	assert(rt_values(&asn_DEF_Ints, 50) > 10);
	assert(rt_values(&asn_DEF_Bits, 50) > 10);
	assert(rt_values(&asn_DEF_Fn, 50) > 10);
	assert(rt_values(&asn_DEF_Pick, 50) > 10);
	assert(rt_values(&asn_DEF_Y, 50) > 10);
	assert(rt_values(&asn_DEF_W, 50) > 10);
	assert(rt_values(&asn_DEF_W_v, 50) > 10);
	assert(rt_values(&asn_DEF_Ex, 50) > 10);
	assert(rt_values(&asn_DEF_Hold, 100) > 20);
	return 0;
}
