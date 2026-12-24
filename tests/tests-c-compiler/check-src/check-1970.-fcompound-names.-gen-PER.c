/*
 * ANY_fromType() and ANY_fromType_aper() with no value (NULL) make the ANY
 * empty. They must not leave a pointer to the freed buffer in it: the next
 * call, or freeing the structure, would free the buffer again.
 * See 1970-any-from-null-OK.asn1.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <ANY.h>
#include <Value.h>
#include <Holder.h>

typedef int from_type_f(ANY_t *, asn_TYPE_descriptor_t *, void *);
typedef int to_type_f(ANY_t *, asn_TYPE_descriptor_t *, void **);

static void
empty(const ANY_t *any) {
	assert(any->buf == NULL);
	assert(any->size == 0);
}

static void
check(from_type_f *from_type, to_type_f *to_type, const uint8_t *bytes,
      size_t size) {
	Holder_t *holder = (Holder_t *)calloc(1, sizeof(*holder));
	Value_t value;
	void *back = &value;

	assert(holder);
	memset(&value, 0, sizeof(value));
	assert(OCTET_STRING_fromBuf(&value, "\xab\xcd", 2) == 0);

	/* An ANY without a buffer stays empty */
	assert(from_type(&holder->v, &asn_DEF_Value, NULL) == 0);
	empty(&holder->v);

	assert(from_type(&holder->v, &asn_DEF_Value, &value) == 0);
	assert((size_t)holder->v.size == size);
	assert(memcmp(holder->v.buf, bytes, size) == 0);

	/* The buffer is freed once, however often the ANY is emptied */
	assert(from_type(&holder->v, &asn_DEF_Value, NULL) == 0);
	empty(&holder->v);
	assert(from_type(&holder->v, &asn_DEF_Value, NULL) == 0);
	empty(&holder->v);
	assert(to_type(&holder->v, &asn_DEF_Value, &back) == 0);
	assert(back == NULL);

	/* It can be set again */
	assert(from_type(&holder->v, &asn_DEF_Value, &value) == 0);
	assert((size_t)holder->v.size == size);
	assert(from_type(&holder->v, &asn_DEF_Value, NULL) == 0);
	empty(&holder->v);

	ASN_STRUCT_FREE(asn_DEF_Holder, holder);
	ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF_Value, &value);
}

int
main() {
	/* X.690 8.7: tag 4, length 2; X.691 17.8: length 2 */
	static const uint8_t der[] = { 0x04, 0x02, 0xab, 0xcd };
	static const uint8_t aper[] = { 0x02, 0xab, 0xcd };

	check(ANY_fromType, ANY_to_type, der, sizeof(der));
	check(ANY_fromType_aper, ANY_to_type_aper, aper, sizeof(aper));
	printf("Finished %s\n", __FILE__);
	return 0;
}
