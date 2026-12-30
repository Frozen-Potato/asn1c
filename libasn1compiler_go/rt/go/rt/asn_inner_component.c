/*
 * See asn_inner_component.h.
 */
#include <asn_internal.h>
#include <asn_inner_component.h>
#include <asn_random_fill.h>
#include <constr_SEQUENCE.h>
#include <constr_CHOICE.h>
#include <asn_SEQUENCE_OF.h>

static const void *
inner_member_ptr(const asn_TYPE_member_t *elm, const void *sptr) {
	if(!sptr) return NULL;
	if(elm->flags & ATF_POINTER)
		return *(const void *const *)((const char *)sptr
					      + elm->memb_offset);
	return (const void *)((const char *)sptr + elm->memb_offset);
}

static int
inner_find(const asn_TYPE_descriptor_t *td, const void *sptr, const char *name,
	   int is_choice, const asn_TYPE_member_t **elmp, const void **ptrp) {
	unsigned i;
	unsigned present = 0;

	if(!td || !td->elements) return ASN_INNER_NONE;
	if(is_choice && sptr)
		present = CHOICE_variant_get_presence(td, sptr);

	for(i = 0; i < td->elements_count; i++) {
		const asn_TYPE_member_t *elm = &td->elements[i];
		const void *mp;

		if(!is_choice && (elm->flags & ATF_EXTENSION_GROUP)) {
			int r = inner_find(elm->type, inner_member_ptr(elm, sptr),
					   name, 0, elmp, ptrp);
			if(r != ASN_INNER_NONE) return r;
			continue;
		}
		if(!elm->name || strcmp(elm->name, name) != 0) continue;
		*elmp = elm;
		*ptrp = NULL;
		if(!sptr) return ASN_INNER_NO_HOLDER;
		if(is_choice) {
			if(present != i + 1) return ASN_INNER_ABSENT;
			/* a CHOICE alternative that is a pointer is there if set */
		}
		mp = inner_member_ptr(elm, sptr);
		if(!mp) return ASN_INNER_ABSENT;
		*ptrp = mp;
		return ASN_INNER_PRESENT;
	}
	return ASN_INNER_NONE;
}

int
asn_inner_component(const asn_TYPE_descriptor_t *td, const void *sptr,
		    const char *name, int is_choice,
		    const asn_TYPE_member_t **elmp, const void **ptrp) {
	*elmp = NULL;
	*ptrp = NULL;
	if(!name) return ASN_INNER_NONE;
	return inner_find(td, sptr, name, is_choice, elmp, ptrp);
}

int
asn_inner_default(const asn_TYPE_member_t *elm, void **valp) {
	void *val = NULL;

	*valp = NULL;
	if(!elm || !elm->default_value_set) return -1;
	if(elm->default_value_set(&val)) {
		/* it may have failed with the value half built */
		if(val) ASN_STRUCT_FREE(*elm->type, val);
		return -1;
	}
	if(!val) return -1;
	*valp = val;
	return 0;
}

void
asn_inner_default_free(const asn_TYPE_member_t *elm, void *val) {
	if(elm && val) ASN_STRUCT_FREE(*elm->type, val);
}

void
asn_inner_fill(const asn_TYPE_descriptor_t *td, const void *ptr,
	       asn_constr_check_f *check, int sized) {
	size_t i;

	if(!ptr || !check(td, ptr, 0, 0)) return;
	/* the value is the caller's own, being filled */
	(void)check(td, ptr, asn_inner_fill_request, 0);
	if(!check(td, ptr, 0, 0)) return;
	if(asn_random_fill_listed(td, (void *)(uintptr_t)ptr, check)
	   || !sized || td->elements_count)
		return;
	/*
	 * A string is drawn alone, with short lengths first: a SIZE of the
	 * inner constraint seldom holds for all elements of a list at once.
	 */
	for(i = 1; i <= 8 && check(td, ptr, 0, 0); i++) {
		void *st = (void *)(uintptr_t)ptr;

		ASN_STRUCT_RESET(*td, st);
		(void)asn_random_fill(td, &st, i);
	}
}

size_t
asn_inner_list_count(const void *sptr) {
	if(!sptr) return 0;
	return (size_t)(_A_CSEQUENCE_FROM_VOID(sptr)->count > 0
			    ? _A_CSEQUENCE_FROM_VOID(sptr)->count
			    : 0);
}

const void *
asn_inner_list_element(const void *sptr, size_t i) {
	if(i >= asn_inner_list_count(sptr)) return NULL;
	return _A_CSEQUENCE_FROM_VOID(sptr)->array[i];
}
