/*
 * The types of 2655-bit-union-values-sizes-OK.asn1: a union of values and
 * sizes of a BIT STRING is checked, and random filling makes its values.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <asn_application.h>
#include <asn_random_fill.h>
#include <T1.h>
#include <T2.h>
#include <T3.h>
#include <T4.h>
#include <T5.h>
#include <T6.h>
#include <T7.h>
#include <T8.h>
#include <T9.h>
#include <T10.h>
#include <T11.h>
#include <T12.h>
#include <T13.h>
#include <T14.h>
#include <T15.h>
#include <T16.h>
#include <T17.h>

/* The bit strings of `good` pass the check, those of `bad` do not */
static void
values(const asn_TYPE_descriptor_t *td, const char *good, const char *bad) {
	const char *list = good;
	int want;

	for(want = 1; want >= 0; want--, list = bad) {
		while(list && *list) {
			uint8_t buf[8] = {0};
			BIT_STRING_t st;
			size_t n = strcspn(list, ",");
			size_t bits = (*list == '-') ? 0 : n;
			size_t i;

			memset(&st, 0, sizeof(st));
			for(i = 0; i < bits; i++)
				if(list[i] == '1') buf[i / 8] |= 0x80 >> (i % 8);
			st.buf = buf;
			st.size = (bits + 7) / 8;
			st.bits_unused = st.size * 8 - bits;
			if((asn_check_constraints(td, &st, 0, 0) == 0) != want) {
				fprintf(stderr, "%s: '%.*s'B is %s\n", td->name,
					(int)n, list, want ? "refused" : "accepted");
				assert(0);
			}
			list += n;
			if(*list == ',') list++;
		}
	}
}

static void
filled(const asn_TYPE_descriptor_t *td) {
	int i;

	for(i = 0; i < 200; i++) {
		void *st = 0;

		assert(asn_random_fill(td, &st, 100) == 0);
		assert(asn_check_constraints(td, st, 0, 0) == 0);
		ASN_STRUCT_FREE(*td, st);
	}
}

int
main(void) {
	values(&asn_DEF_T1, "101,000000,111111,101010101",
		"-,1,111,1010,10100,1010101010");
	values(&asn_DEF_T2, "101,000000,111111111", "-,111,10100,1111111111");
	values(&asn_DEF_T3, "101,000000,1010100", "111,1010101,11111");
	values(&asn_DEF_T4, "101,00,11", "-,1,111,1010");
	values(&asn_DEF_T5, "101,000,000000,111111111", "-,111,00,1111");
	values(&asn_DEF_T6, "-,111,1010,1111111111", "101,000000,111111111");
	values(&asn_DEF_T7, "000,111,0000", "-,0,1,00,11,00000,111111");
	values(&asn_DEF_T8, "-,1,10,100000000000,11,111,1110000",
		"1111,0001,0000001");
	values(&asn_DEF_T9, "-,1,100000,111,011,0000000", "0001,1111,00001");
	values(&asn_DEF_T10, "1,100,100000000,11111,111110000",
		"-,11,111,000001");
	values(&asn_DEF_T11, "-,0,000000,11,110000", "1,01,111");
	values(&asn_DEF_T12, "-,101,111,1010101010", "");
	values(&asn_DEF_T13, "1,000,111", "-,11,0000");

	filled(&asn_DEF_T1);
	filled(&asn_DEF_T2);
	filled(&asn_DEF_T3);
	filled(&asn_DEF_T4);
	filled(&asn_DEF_T5);
	filled(&asn_DEF_T6);
	filled(&asn_DEF_T7);
	filled(&asn_DEF_T8);
	filled(&asn_DEF_T9);
	filled(&asn_DEF_T10);
	filled(&asn_DEF_T11);
	filled(&asn_DEF_T12);
	filled(&asn_DEF_T13);
	filled(&asn_DEF_T14);
	filled(&asn_DEF_T15);
	filled(&asn_DEF_T16);
	filled(&asn_DEF_T17);

	return 0;
}
