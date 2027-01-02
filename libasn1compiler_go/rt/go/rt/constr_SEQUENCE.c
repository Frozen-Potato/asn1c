/*
 * Copyright (c) 2003-2017 Lev Walkin <vlm@lionet.info>.
 * All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <constr_SEQUENCE.h>
#include <asn_ioc.h>
#include <OPEN_TYPE.h>
#include <constr_CHOICE.h>
#include <per_opentype.h>

static int SEQUENCE__fill_defaults(const asn_TYPE_descriptor_t *td, void *st);

/*
 * Number of bytes left for this structure.
 * (ctx->left) indicates the number of bytes _transferred_ for the structure.
 * (size) contains the number of bytes in the buffer passed.
 */
#define	LEFT	((size<(size_t)ctx->left)?size:(size_t)ctx->left)

/*
 * If the subprocessor function returns with an indication that it wants
 * more data, it may well be a fatal decoding problem, because the
 * size is constrained by the <TLV>'s L, even if the buffer size allows
 * reading more data.
 * For example, consider the buffer containing the following TLVs:
 * <T:5><L:1><V> <T:6>...
 * The TLV length clearly indicates that one byte is expected in V, but
 * if the V processor returns with "want more data" even if the buffer
 * contains way more data than the V processor have seen.
 */
#define	SIZE_VIOLATION	(ctx->left >= 0 && (size_t)ctx->left <= size)

/*
 * This macro "eats" the part of the buffer which is definitely "consumed",
 * i.e. was correctly converted into local representation or rightfully skipped.
 */
#undef	ADVANCE
#define	ADVANCE(num_bytes)	do {		\
		size_t num = num_bytes;		\
		ptr = ((const char *)ptr) + num; \
		size -= num;			\
		if(ctx->left >= 0)		\
			ctx->left -= num;	\
		consumed_myself += num;		\
	} while(0)

/*
 * Switch to the next phase of parsing.
 */
#undef	NEXT_PHASE
#undef	PHASE_OUT
#define	NEXT_PHASE(ctx)	do {			\
		ctx->phase++;			\
		ctx->step = 0;			\
	} while(0)
#define	PHASE_OUT(ctx)	do { ctx->phase = 10; } while(0)

/*
 * Return a standardized complex structure.
 */
#undef	RETURN
#define	RETURN(_code)	do {			\
		FREEMEM(pend);			\
		rval.code = _code;		\
		rval.consumed = consumed_myself;\
		return rval;			\
	} while(0)

/*
 * The trailing roots (root components after the second extension marker) of
 * a type, as the BER, DER and XER codecs see it: its view (see
 * SEQUENCE__textual()) has them, in the end of its members.
 */
static unsigned
SEQUENCE__tail_roots(const asn_TYPE_descriptor_t *td) {
	return td->op == &asn_OP_SEQUENCE_TAIL
	           ? ((const asn_SEQUENCE_tail_specifics_t *)td->specifics)
	                 ->tail_roots
	           : 0;
}

/*
 * Check whether we are inside the extensions group: when the members end with
 * trailing roots, these are not, and a SEQUENCE may end only if they are all
 * OPTIONAL or DEFAULT.
 */
#define IN_EXTENSION_GROUP(td, specs, memb_idx)                         \
    ((specs)->first_extension >= 0                                      \
     && (unsigned)(specs)->first_extension <= (memb_idx)                \
     && (SEQUENCE__tail_roots(td) == 0                                  \
         || ((memb_idx) < (td)->elements_count - SEQUENCE__tail_roots(td) \
             && (td)->elements[(td)->elements_count                     \
                    - SEQUENCE__tail_roots(td)].optional                \
                    == SEQUENCE__tail_roots(td))))

/*
 * Whether an unknown extension addition may stand before one of the members
 * (first_idx..last_idx): the insertion point of the extension additions
 * (X.680 3.8.35) is between the first addition and the first trailing root.
 */
#define AT_EXTENSION_POINT(td, specs, first_idx, last_idx)              \
    ((specs)->first_extension >= 0                                      \
     && (unsigned)(specs)->first_extension <= (last_idx)                \
     && (SEQUENCE__tail_roots(td) == 0                                  \
         || (first_idx) <= (td)->elements_count - SEQUENCE__tail_roots(td)))

/*
 * The descriptor with the members in the textual order, for the BER, DER and
 * XER codecs of a type that has trailing roots (the PER and OER order, the
 * one of (td), has them before the extension additions).
 */
static const asn_TYPE_descriptor_t *
SEQUENCE__textual(const asn_TYPE_descriptor_t *td,
                  asn_TYPE_descriptor_t *copy) {
	const asn_SEQUENCE_tail_specifics_t *tspecs =
		(const asn_SEQUENCE_tail_specifics_t *)td->specifics;
	*copy = *td;
	copy->elements = tspecs->view_elements;
	copy->specifics = &tspecs->view->spec;
	return copy;
}

/*
 * Tags are canonically sorted in the tag2element map.
 */
static int
_t2e_cmp(const void *ap, const void *bp) {
	const asn_TYPE_tag2member_t *a = (const asn_TYPE_tag2member_t *)ap;
	const asn_TYPE_tag2member_t *b = (const asn_TYPE_tag2member_t *)bp;

	int a_class = BER_TAG_CLASS(a->el_tag);
	int b_class = BER_TAG_CLASS(b->el_tag);

	if(a_class == b_class) {
		ber_tlv_tag_t a_value = BER_TAG_VALUE(a->el_tag);
		ber_tlv_tag_t b_value = BER_TAG_VALUE(b->el_tag);

		if(a_value == b_value) {
			if(a->el_no > b->el_no)
				return 1;
			/*
			 * Important: we do not check
			 * for a->el_no <= b->el_no!
			 */
			return 0;
		} else if(a_value < b_value)
			return -1;
		else
			return 1;
	} else if(a_class < b_class) {
		return -1;
	} else {
		return 1;
	}
}


/*
 * Extension addition groups in BER/DER/XER (see constr_SEQUENCE.h).
 */
#define IS_GROUP(elm) (((elm)->flags & ATF_EXTENSION_GROUP) != 0)

ssize_t
SEQUENCE_group_component_by_tag(const asn_TYPE_member_t *group,
								ber_tlv_tag_t tag) {
	const asn_SEQUENCE_specifics_t *gspecs =
		(const asn_SEQUENCE_specifics_t *)group->type->specifics;
	const asn_TYPE_tag2member_t *t2m;
	asn_TYPE_tag2member_t key = {0, 0, 0, 0};

	if(!gspecs || !gspecs->tag2el_count) return -1;
	key.el_tag = tag;
	key.el_no = 0;
	t2m = (const asn_TYPE_tag2member_t *)bsearch(
		&key, gspecs->tag2el, gspecs->tag2el_count, sizeof(gspecs->tag2el[0]),
		_t2e_cmp);
	if(!t2m) return -1;
	t2m += t2m->toff_first;    /* The first component with this tag */
	return t2m->el_no;
}

/*
 * The index of the group's component that the TLV with the tag belongs to, or
 * -1. Components which are not OPTIONAL may have equal tags (X.680 25.6): the
 * first one with the tag which is not decoded yet after the last decoded one,
 * else the first one not decoded yet; if all of them are decoded, one of them.
 * st is the structure holding the group, which is not allocated here.
 * An open type without a tag takes any TLV when it is the next component.
 */
static ssize_t
SEQUENCE_group_component_next(const asn_TYPE_member_t *group, const void *st,
							  ber_tlv_tag_t tag) {
	const void *gptr = (const char *)st + group->memb_offset;
	const asn_SEQUENCE_specifics_t *gspecs =
		(const asn_SEQUENCE_specifics_t *)group->type->specifics;
	const asn_TYPE_tag2member_t *t2m, *last;
	asn_TYPE_tag2member_t key = {0, 0, 0, 0};
	size_t i, after = 0;
	ssize_t found = -1;
	if(group->flags & ATF_POINTER) gptr = *(const void *const *)gptr;
	for(i = 0; gptr && i < group->type->elements_count; i++)
		if(!SEQUENCE_group_component_isdone(group, gptr, i)) break;
	if(i < group->type->elements_count
	   && OPEN_TYPE_takes_any_tag(&group->type->elements[i]))
		return (ssize_t)i;
	if(!gptr || !gspecs || !gspecs->tag2el_count)
		return SEQUENCE_group_component_by_tag(group, tag);
	key.el_tag = tag;
	t2m = (const asn_TYPE_tag2member_t *)bsearch(
		&key, gspecs->tag2el, gspecs->tag2el_count, sizeof(gspecs->tag2el[0]),
		_t2e_cmp);
	if(!t2m) return -1;
	last = t2m + t2m->toff_last;
	t2m += t2m->toff_first;    /* The first component with this tag */
	if(t2m == last) return t2m->el_no;
	for(i = group->type->elements_count; i > 0; i--) {
		if(SEQUENCE_group_component_isdone(group, gptr, i - 1)) {
			after = i;
			break;
		}
	}
	for(; t2m <= last; t2m++) {
		if(SEQUENCE_group_component_isdone(group, gptr, t2m->el_no))
			continue;
		if(t2m->el_no >= after) return t2m->el_no;
		if(found < 0) found = t2m->el_no;
	}
	return found >= 0 ? found : (ssize_t)last->el_no;
}

/* Whether a component after the group's component i is decoded. */
static int
SEQUENCE_group_passed(const asn_TYPE_member_t *group, const void *gptr,
					  size_t i) {
	for(i++; i < group->type->elements_count; i++)
		if(SEQUENCE_group_component_isdone(group, gptr, i)) return 1;
	return 0;
}

/* Whether the tag is one of those the member can start with. */
static int
SEQUENCE_member_has_tag(const asn_SEQUENCE_specifics_t *specs, size_t edx,
						ber_tlv_tag_t tag) {
	const asn_TYPE_tag2member_t *t2m, *last;
	asn_TYPE_tag2member_t key = {0, 0, 0, 0};

	if(!specs->tag2el_count) return 0;
	key.el_tag = tag;
	t2m = (const asn_TYPE_tag2member_t *)bsearch(
		&key, specs->tag2el, specs->tag2el_count, sizeof(specs->tag2el[0]),
		_t2e_cmp);
	if(!t2m) return 0;
	last = t2m + t2m->toff_last;
	for(t2m += t2m->toff_first; t2m <= last; t2m++)
		if(t2m->el_no == edx) return 1;
	return 0;
}

/*
 * The components come in the order of the definition (X.690 8.9.2), so one
 * which comes late or again is wrong, unless it is an addition of a later
 * version which has the same tag. Such an addition needs a mandatory one
 * after the component (X.680 25.6.3), which has to be present before it
 * (25.15): with none known, an unknown element comes first. So this tells
 * whether a member before (end) has the tag and no component from it to the
 * last addition is mandatory. An addition outside [[ ]] without a DEFAULT and
 * without ATF_OPTIONAL_ADDITION may be mandatory (the code of an older asn1c
 * does not tell it from OPTIONAL): it is taken to be.
 */
static int
SEQUENCE_no_later_tag(const asn_TYPE_descriptor_t *td, size_t end,
					  ber_tlv_tag_t tag) {
	const asn_SEQUENCE_specifics_t *specs =
		(const asn_SEQUENCE_specifics_t *)td->specifics;
	size_t edx = td->elements_count - SEQUENCE__tail_roots(td);

	while(edx > 0) {
		const asn_TYPE_member_t *elm = &td->elements[--edx];
		if(IS_GROUP(elm)) {
			const asn_SEQUENCE_specifics_t *gspecs =
				(const asn_SEQUENCE_specifics_t *)elm->type->specifics;
			size_t i;
			for(i = elm->type->elements_count; i > 0; i--) {
				if(!elm->type->elements[i - 1].optional) return 0;
				if(edx < end && SEQUENCE_member_has_tag(gspecs, i - 1, tag))
					return 1;
			}
		} else {
			if(specs->first_extension >= 0
			   && (size_t)specs->first_extension <= edx) {
				if(!(elm->flags & ATF_OPTIONAL_ADDITION)
				   && !elm->default_value_set)
					return 0;
			} else if(!elm->optional) {
				return 0;
			}
			if(edx < end && SEQUENCE_member_has_tag(specs, edx, tag))
				return 1;
		}
	}
	return 0;
}

/*
 * Whether a mandatory component of a [[ ]] group from member (edx) on is not
 * decoded yet: an addition of a later version cannot be there before it
 * (X.680 25.15).
 */
static int
SEQUENCE_group_missing(const asn_TYPE_descriptor_t *td, const void *st,
					   size_t edx) {
	for(; edx < td->elements_count; edx++) {
		const asn_TYPE_member_t *group = &td->elements[edx];
		const void *gptr = (const char *)st + group->memb_offset;
		size_t i;
		if(!IS_GROUP(group)) continue;
		if(group->flags & ATF_POINTER) gptr = *(const void *const *)gptr;
		for(i = 0; i < group->type->elements_count; i++) {
			if(!group->type->elements[i].optional
			   && !(gptr
					&& SEQUENCE_group_component_isdone(group, gptr, i)))
				return 1;
		}
	}
	return 0;
}

/*
 * Whether the group takes the TLV with the tag: 1, or -1 if the component
 * with the tag is decoded already (a later member may have the same tag), or
 * -2 if a later one is (it comes late, and is never stored: X.690 8.9.2), or
 * 0 if it has none.
 */
static int
SEQUENCE_group_takes(const asn_TYPE_member_t *group, const void *st,
					 ber_tlv_tag_t tag) {
	const void *gptr = (const char *)st + group->memb_offset;
	ssize_t i = SEQUENCE_group_component_next(group, st, tag);
	if(i < 0) return 0;
	if(group->flags & ATF_POINTER) gptr = *(const void *const *)gptr;
	if(!gptr) return 1;
	if(SEQUENCE_group_component_isdone(group, gptr, (size_t)i)) return -1;
	return SEQUENCE_group_passed(group, gptr, (size_t)i) ? -2 : 1;
}

ssize_t
SEQUENCE_group_component_xer(const asn_TYPE_member_t *group,
							 const void *tag_ptr, size_t tag_size) {
	size_t i;
	for(i = 0; i < group->type->elements_count; i++) {
		switch(xer_check_tag(tag_ptr, tag_size,
							 group->type->elements[i].name)) {
		case XCT_BOTH:
		case XCT_OPENING:
			return (ssize_t)i;
		default:
			break;
		}
	}
	return -1;
}

/*
 * The components a decoder found are recorded as bits of the left member
 * of the group structure's own decoder context (not used otherwise: the
 * group is never decoded as a whole).  A group with more components than
 * that member has value bits (63, or 31 where ssize_t has 32 bits) is not
 * checked beyond them.
 */
#define GROUP_MASK_BITS (8 * sizeof(ssize_t) - 1)

void
SEQUENCE_group_component_done(const asn_TYPE_member_t *group, void *gptr,
							  size_t i) {
	const asn_SEQUENCE_specifics_t *gspecs =
		(const asn_SEQUENCE_specifics_t *)group->type->specifics;
	asn_struct_ctx_t *gctx =
		(asn_struct_ctx_t *)((char *)gptr + gspecs->ctx_offset);
	if(i < GROUP_MASK_BITS) gctx->left |= ((ssize_t)1 << i);
}

int
SEQUENCE_groups_complete(const asn_TYPE_descriptor_t *td, const void *st) {
	size_t edx, i;
	for(edx = 0; edx < td->elements_count; edx++) {
		const asn_TYPE_member_t *group = &td->elements[edx];
		const asn_SEQUENCE_specifics_t *gspecs;
		const asn_struct_ctx_t *gctx;
		const void *gptr;
		if(!IS_GROUP(group)) continue;
		if(group->flags & ATF_POINTER) {
			gptr = *(const void *const *)((const char *)st
										  + group->memb_offset);
			if(!gptr) continue;    /* Absent */
		} else {
			gptr = (const char *)st + group->memb_offset;
		}
		gspecs = (const asn_SEQUENCE_specifics_t *)group->type->specifics;
		gctx = (const asn_struct_ctx_t *)((const char *)gptr
										  + gspecs->ctx_offset);
		for(i = 0; i < group->type->elements_count && i < GROUP_MASK_BITS;
			i++) {
			const asn_TYPE_member_t *elm = &group->type->elements[i];
			if(elm->optional || elm->default_value_set) continue;
			if(!(gctx->left & ((ssize_t)1 << i))) {
				ASN_DEBUG("%s: group %s lacks its component %s", td->name,
						  group->name, elm->name);
				return 0;
			}
		}
	}
	return 1;
}

int
SEQUENCE_is_default(const asn_TYPE_descriptor_t *td, const void *sptr,
					const asn_TYPE_member_t *elm, const void *memb_ptr) {
	asn_type_selector_result_t sel;

	if(!elm->default_value_cmp || elm->default_value_cmp(memb_ptr)) return 0;
	if(!(elm->flags & ATF_OPEN_TYPE) || !elm->type_selector) return 1;
	sel = elm->type_selector(td, sptr);
	return !sel.id_absent && sel.presence_index
		&& OPEN_TYPE_row_selected(td, sptr, elm, sel,
				CHOICE_variant_get_presence(elm->type, memb_ptr));
}

int
SEQUENCE_fill_default(const asn_TYPE_descriptor_t *td, const void *st,
					  const asn_TYPE_member_t *elm, void **memb_ptr2) {
	asn_type_selector_result_t sel;
	asn_type_rows_f *rows;
	size_t row = 0;

	if(!(elm->flags & ATF_OPEN_TYPE))
		return elm->default_value_set(memb_ptr2) ? -1 : 0;
	if(!elm->type_selector) return 0;
	sel = elm->type_selector(td, st);
	if(sel.id_absent || sel.late) return 0;
	rows = OPEN_TYPE_rows(elm->encoding_constraints.ioc_key);
	/* every row which the components referred to select (X.682 10.20) */
	while(sel.presence_index) {
		void *value = CALLOC(1,
			((const asn_CHOICE_specifics_t *)elm->type->specifics)
				->struct_size);
		int ret;
		if(!value
		   || CHOICE_variant_set_presence(elm->type, value,
										  sel.presence_index)) {
			FREEMEM(value);
			return -1;
		}
		ret = elm->default_value_set(&value);
		if(ret == 0) {
			*memb_ptr2 = value;
			return 0;
		}
		ASN_STRUCT_FREE(*elm->type, value);
		if(ret < 0) return -1;
		if(!rows) break;
		sel = rows(td, st, &row);
	}
	return 0;
}

int
SEQUENCE_fill_open_defaults(const asn_TYPE_descriptor_t *td, void *st) {
	size_t edx;

	if(!SEQUENCE_OPEN_DEFAULTS(td)) return 0;
	for(edx = 0; edx < td->elements_count; edx++) {
		const asn_TYPE_member_t *elm = &td->elements[edx];
		void **memb_ptr2;

		if(!(elm->flags & ATF_POINTER)) continue;
		memb_ptr2 = (void **)((char *)st + elm->memb_offset);
		if(IS_GROUP(elm)) {
			if(*memb_ptr2 && SEQUENCE_FILL_OPEN(elm->type, *memb_ptr2))
				return -1;
		} else if((elm->flags & ATF_OPEN_TYPE) && elm->default_value_set
				  && !*memb_ptr2) {
			if(SEQUENCE_fill_default(td, st, elm, memb_ptr2)) return -1;
		}
	}
	return 0;
}

const void *
SEQUENCE_encoded_member(const asn_TYPE_member_t *elm, const void *memb_ptr,
						const void *sptr, void **copy) {
	*copy = 0;
	if(!memb_ptr || !(elm->flags & (ATF_OUTER_REF | ATF_GROUP_OUTER))
	   || (elm->flags & ATF_OPEN_TYPE)
	   || !SEQUENCE_OPEN_DEFAULTS(elm->type))
		return memb_ptr;
	*copy = IS_GROUP(elm) ? SEQUENCE_group_with_outer(elm, memb_ptr, sptr)
						  : SEQUENCE_outer_ref_copy(elm, memb_ptr, sptr);
	return *copy;
}

const void *
SEQUENCE_outer_member(const asn_TYPE_member_t *elm, const void *memb_ptr,
					  const void *sptr) {
	void *copy;
	return SEQUENCE_encoded_member(elm, memb_ptr, sptr, &copy);
}

/*
 * A [[ ]] group whose components are all OPTIONAL or DEFAULT is the same
 * abstract value when absent and when each component is absent or equal to
 * its DEFAULT (X.680 25.12, 25.13).
 */
int
SEQUENCE_member_is_default(const asn_TYPE_descriptor_t *td, const void *sptr,
						   const asn_TYPE_member_t *elm,
						   const void *memb_ptr) {
	size_t i;
	void *copy = 0;
	int ret = 1;
	if(!memb_ptr) return 0;
	if(!IS_GROUP(elm))
		return SEQUENCE_IS_DEFAULT(td, sptr, elm, memb_ptr);
	memb_ptr = SEQUENCE_ENCODED(elm, memb_ptr, sptr, &copy);
	if(!memb_ptr) return 0;
	for(i = 0; ret && i < elm->type->elements_count; i++) {
		const asn_TYPE_member_t *gel = &elm->type->elements[i];
		const void *p;
		if(!gel->optional && !gel->default_value_set) {
			ret = 0;
			break;
		}
		if(gel->flags & ATF_POINTER) {
			p = *(const void *const *)((const char *)memb_ptr
									   + gel->memb_offset);
			if(!p) continue;
		} else {
			p = (const char *)memb_ptr + gel->memb_offset;
		}
		if(!SEQUENCE_IS_DEFAULT(elm->type, memb_ptr, gel, p))
			ret = 0;
	}
	if(copy) FREEMEM(copy);
	return ret;
}

void
SEQUENCE_group_set_outer(const asn_TYPE_member_t *group, void *gptr,
						 const void *st) {
	const asn_SEQUENCE_specifics_t *gspecs =
		(const asn_SEQUENCE_specifics_t *)group->type->specifics;
	const void **slot;
	if(!gptr || !(group->flags & ATF_GROUP_OUTER)) return;
	/* The structure has "const void *_asn_outer" right before _asn_ctx */
	slot = (const void **)((char *)gptr + gspecs->ctx_offset - sizeof(void *));
	*slot = st;
}

/*
 * The first two members of asn_SET_OF_specifics_t (constr_SET_OF.h, which
 * this file does not depend on) and of asn_SEQUENCE_specifics_t: the size of
 * the structure and the offset of its asn_struct_ctx_t.
 */
static void
SEQUENCE__outer_ref_layout(const asn_TYPE_member_t *elm, unsigned *size,
						   unsigned *ctx_offset) {
	const char *specs = (const char *)elm->type->specifics;
	memcpy(size, specs, sizeof(unsigned));
	memcpy(ctx_offset, specs + sizeof(unsigned), sizeof(unsigned));
}

int
SEQUENCE_outer_ref_set(const asn_TYPE_member_t *elm, void **memb_ptr2,
					   const void *st) {
	unsigned size, ctx_offset;
	if(!(elm->flags & ATF_OUTER_REF)) return 0;
	SEQUENCE__outer_ref_layout(elm, &size, &ctx_offset);
	if(!*memb_ptr2) {
		asn__struct_new(memb_ptr2, size);
		if(!*memb_ptr2) return -1;
	}
	/* "const void *_asn_outer" is right before the asn_struct_ctx_t */
	memcpy((char *)*memb_ptr2 + ctx_offset - sizeof(void *), &st, sizeof(st));
	return 0;
}

void
SEQUENCE_outer_late_mark(const asn_TYPE_member_t *elm, void **memb_ptr2) {
	unsigned size, ctx_offset;
	const void *mark = &OPEN_TYPE_outer_late;
	if(!(elm->flags & ATF_OUTER_LATE) || !*memb_ptr2) return;
	SEQUENCE__outer_ref_layout(elm, &size, &ctx_offset);
	memcpy((char *)*memb_ptr2 + ctx_offset - sizeof(void *), &mark,
		sizeof(mark));
}

void **
SEQUENCE_late_reset(const asn_TYPE_member_t *elm, void *st, void **tmp) {
	if(elm->flags & ATF_POINTER) {
		void **pp = (void **)((char *)st + elm->memb_offset);
		if(*pp) {
			ASN_STRUCT_FREE(*elm->type, *pp);
			*pp = NULL;
		}
		return pp;
	}
	*tmp = (char *)st + elm->memb_offset;
	ASN_STRUCT_RESET(*elm->type, *tmp);
	return tmp;
}

asn_dec_rval_t
SEQUENCE_late_redo(const asn_codec_ctx_t *opt_codec_ctx,
				   const asn_TYPE_member_t *elm, void *st, int xer,
				   const void *ptr, size_t size) {
	asn_dec_rval_t rv = {RC_FAIL, 0};
	void *tmp;
	void **mp2 = SEQUENCE_late_reset(elm, st, &tmp);
	if(SEQUENCE_outer_ref_set(elm, mp2, st)) return rv;
	return xer ? elm->type->op->xer_decoder(opt_codec_ctx, elm->type, mp2,
				elm->name, ptr, size)
	           : elm->type->op->ber_decoder(opt_codec_ctx, elm->type, mp2,
				ptr, size, elm->tag_mode);
}

int
SEQUENCE_has_late(const asn_TYPE_descriptor_t *td) {
	size_t edx;
	for(edx = 0; edx < td->elements_count; edx++)
		if(td->elements[edx].flags & ATF_OUTER_LATE) return 1;
	return 0;
}

void *
SEQUENCE_outer_ref_copy(const asn_TYPE_member_t *elm, const void *memb_ptr,
						const void *st) {
	unsigned size, ctx_offset;
	void *copy;
	SEQUENCE__outer_ref_layout(elm, &size, &ctx_offset);
	copy = MALLOC(size);
	if(!copy) return NULL;
	memcpy(copy, memb_ptr, size);
	memcpy((char *)copy + ctx_offset - sizeof(void *), &st, sizeof(st));
	return copy;
}

void *
SEQUENCE_group_with_outer(const asn_TYPE_member_t *group, const void *gptr,
						  const void *st) {
	const asn_SEQUENCE_specifics_t *gspecs =
		(const asn_SEQUENCE_specifics_t *)group->type->specifics;
	void *copy = MALLOC(gspecs->struct_size);
	if(!copy) return NULL;
	memcpy(copy, gptr, gspecs->struct_size);
	SEQUENCE_group_set_outer(group, copy, st);
	return copy;
}

int
SEQUENCE_group_needs_outer(const asn_TYPE_member_t *group) {
	return (group->flags & ATF_GROUP_OUTER) != 0;
}

void *
SEQUENCE_group_struct(const asn_TYPE_member_t *group, void *st) {
	const asn_SEQUENCE_specifics_t *gspecs =
		(const asn_SEQUENCE_specifics_t *)group->type->specifics;
	void **gptr2;
	void *gptr;
	if(!(group->flags & ATF_POINTER)) {
		gptr = (char *)st + group->memb_offset;
	} else {
		gptr2 = (void **)((char *)st + group->memb_offset);
		if(!*gptr2) *gptr2 = CALLOC(1, gspecs->struct_size);
		gptr = *gptr2;
	}
	SEQUENCE_group_set_outer(group, gptr, st);
	return gptr;
}

void *
SEQUENCE_group_struct_first(const asn_TYPE_member_t *group, void *st) {
	void *gptr = SEQUENCE_group_struct(group, st);
	const asn_SEQUENCE_specifics_t *gspecs =
		(const asn_SEQUENCE_specifics_t *)group->type->specifics;
	const void *mark = &OPEN_TYPE_outer_late;
	if(gptr && (group->flags & ATF_OUTER_LATE))
		memcpy((char *)gptr + gspecs->ctx_offset - sizeof(void *), &mark,
			sizeof(mark));
	return gptr;
}

int
SEQUENCE_group_redo_comp(const asn_TYPE_member_t *group, size_t i) {
	return i < group->type->elements_count
		&& (group->type->elements[i].flags & ATF_OUTER_REF)
		&& ((group->flags & ATF_OUTER_LATE)
		    || (group->type->elements[i].flags & ATF_OUTER_LATE));
}

asn_dec_rval_t
SEQUENCE_group_late_redo(const asn_codec_ctx_t *opt_codec_ctx,
						 const asn_TYPE_member_t *group, void *st, size_t i,
						 int xer, const void *ptr, size_t size) {
	asn_dec_rval_t rval = {RC_FAIL, 0};
	void *gptr = SEQUENCE_group_struct(group, st);
	if(!gptr || i >= group->type->elements_count) return rval;
	return SEQUENCE_late_redo(opt_codec_ctx, &group->type->elements[i], gptr,
							  xer, ptr, size);
}

int
SEQUENCE_group_defers_open(const asn_TYPE_member_t *group, int more) {
	size_t i;
	for(i = 0; i < group->type->elements_count; i++)
		if(((group->type->elements[i].flags & ATF_OPEN_TYPE)
		    && (more || i + 1 < group->type->elements_count))
		   || (group->type->elements[i].flags & ATF_OUTER_LATE))
			return 1;
	return 0;
}

size_t
SEQUENCE_open_slots(const asn_TYPE_descriptor_t *td) {
	size_t edx, n = 0;
	for(edx = 0; edx < td->elements_count; edx++)
		n += IS_GROUP(&td->elements[edx])
			? td->elements[edx].type->elements_count : 1;
	return n;
}

int
SEQUENCE_group_component_isdone(const asn_TYPE_member_t *group,
								const void *gptr, size_t i) {
	const asn_SEQUENCE_specifics_t *gspecs =
		(const asn_SEQUENCE_specifics_t *)group->type->specifics;
	const asn_struct_ctx_t *gctx =
		(const asn_struct_ctx_t *)((const char *)gptr + gspecs->ctx_offset);
	const asn_TYPE_member_t *elm;
	if(i >= group->type->elements_count) return 0;
	elm = &group->type->elements[i];
	if((elm->flags & ATF_POINTER)
	   && *(void *const *)((const char *)gptr + elm->memb_offset))
		return 1;
	return i < GROUP_MASK_BITS && (gctx->left & ((ssize_t)1 << i)) != 0;
}

asn_dec_rval_t
SEQUENCE_group_open_get(const asn_codec_ctx_t *opt_codec_ctx,
						const asn_TYPE_member_t *group, void *st, size_t i,
						const void *ptr, size_t size, int xer) {
	asn_dec_rval_t rval = {RC_FAIL, 0};
	void *gptr = SEQUENCE_group_struct(group, st);
	if(!gptr || i >= group->type->elements_count) return rval;
	if(xer)
		return OPEN_TYPE_xer_get(opt_codec_ctx, group->type, gptr,
								 &group->type->elements[i], ptr, size);
	return OPEN_TYPE_ber_get(opt_codec_ctx, group->type, gptr,
							 &group->type->elements[i], ptr, size);
}

asn_dec_rval_t
SEQUENCE_group_decode_ber(const asn_codec_ctx_t *opt_codec_ctx,
						  const asn_TYPE_member_t *group, void *st,
						  const void *ptr, size_t size, int more,
						  size_t *aside, int *redo) {
	const asn_TYPE_descriptor_t *gtd = group->type;
	const asn_SEQUENCE_specifics_t *gspecs =
		(const asn_SEQUENCE_specifics_t *)gtd->specifics;
	asn_dec_rval_t rval = {RC_FAIL, 0};
	const asn_TYPE_member_t *elm;
	asn_struct_ctx_t *gctx;
	void **gptr2;
	void *gptr;
	void *memb_ptr;
	void **memb_ptr2;
	ssize_t i;
	int fresh = 0;		/* A component starts in this call */

	*aside = 0;
	*redo = 0;
	gptr = SEQUENCE_group_struct_first(group, st);
	if(!gptr) return rval;
	gptr2 = &gptr;
	/* The step of the group's own context: 1 + the component being
	 * decoded (a constructed component may need more data) or 0. */
	gctx = (asn_struct_ctx_t *)((char *)*gptr2 + gspecs->ctx_offset);
	if(gctx->step > 0) {
		i = gctx->step - 1;
	} else {
		ber_tlv_tag_t tlv_tag;
		ssize_t tag_len = ber_fetch_tag(ptr, size, &tlv_tag);
		if(tag_len == 0) {
			rval.code = RC_WMORE;
			return rval;
		}
		if(tag_len < 0) return rval;
		i = SEQUENCE_group_component_next(group, st, tlv_tag);
		if(i < 0 || (size_t)i >= gtd->elements_count) return rval;
		/* A component may appear once */
		if(SEQUENCE_group_component_isdone(group, gptr, (size_t)i))
			return rval;
		fresh = 1;
	}
	elm = &gtd->elements[i];
	if(elm->flags & ATF_POINTER) {
		memb_ptr2 = (void **)((char *)*gptr2 + elm->memb_offset);
	} else {
		memb_ptr = (char *)*gptr2 + elm->memb_offset;
		memb_ptr2 = &memb_ptr;
	}
	gctx->step = (int)i + 1;
	if((elm->flags & ATF_OPEN_TYPE)
	   && (more || (size_t)i + 1 < gtd->elements_count
	       || (group->flags & ATF_OUTER_LATE))) {
		/*
		 * An open type of the group that the id selecting its type may
		 * follow (in the group or after it): set its TLV aside.
		 */
		ber_tlv_tag_t tlv_tag;
		ssize_t tag_len = ber_fetch_tag(ptr, size, &tlv_tag);
		ssize_t skip;
		if(tag_len == 0) {
			rval.code = RC_WMORE;
			return rval;
		}
		if(tag_len < 0) return rval;
		skip = ber_skip_length(opt_codec_ctx, BER_TLV_CONSTRUCTED(ptr),
							   (const char *)ptr + tag_len,
							   size - (size_t)tag_len);
		if(skip == 0) {
			rval.code = RC_WMORE;
			return rval;
		}
		if(skip < 0) return rval;
		rval.code = RC_OK;
		rval.consumed = (size_t)(tag_len + skip);
		gctx->step = 0;
		SEQUENCE_group_component_done(group, gptr, (size_t)i);
		*aside = (size_t)i + 1;
		return rval;
	}
	if(elm->flags & ATF_OPEN_TYPE) {
		/* An open type of the group, typed by a component read before */
		rval = OPEN_TYPE_ber_get(opt_codec_ctx, gtd, *gptr2, elm, ptr, size);
	} else {
		if(SEQUENCE_outer_ref_set(elm, memb_ptr2, *gptr2)) {
			rval.code = RC_FAIL;
			return rval;
		}
		SEQUENCE_outer_late_mark(elm, memb_ptr2);
		rval = elm->type->op->ber_decoder(opt_codec_ctx, elm->type, memb_ptr2,
										  ptr, size, elm->tag_mode);
		if(rval.code == RC_OK && SEQUENCE_group_redo_comp(group, (size_t)i)) {
			/* The group is a link that the holder decodes twice (the id
			 * may follow it): this component, with its open types
			 * skipped, is decoded again then */
			*aside = (size_t)i + 1;
			*redo = 1;
		}
	}
	/* A new component that takes no octets would be met again, and again */
	if(fresh && rval.code == RC_OK && rval.consumed == 0) rval.code = RC_FAIL;
	if(rval.code == RC_OK) {
		gctx->step = 0;
		SEQUENCE_group_component_done(group, gptr, (size_t)i);
	}
	return rval;
}

/*
 * The members of a SEQUENCE are read in order by BER, DER and XER, but an open
 * type that comes before the id that selects its type (X.682 10.10: "@id"
 * may name a later component, an extension addition or a component of a
 * group) cannot be decoded when it is met. Such a member (one with a member or
 * a group component after it) is skipped and set aside, to be decoded when all
 * the others are in, as SET does for every open type member.
 * The set aside encodings point into the input of one call: a SEQUENCE with
 * such a member is decoded from its beginning (consumed is 0) whenever more
 * input is needed.
 */
typedef struct {
	size_t edx;		/* The member (or the group) */
	size_t comp;		/* Component of the group plus one, else 0 */
	int redo;		/* A member with ATF_OUTER_LATE, to decode again */
	const void *ptr;	/* Its encoding (in the input of this call) */
	size_t size;		/* Its length */
} SEQUENCE__open_t;

static int
SEQUENCE__defers(const asn_TYPE_descriptor_t *td) {
	size_t edx;
	if(SEQUENCE_has_late(td)) return 1;
	for(edx = 0; edx < td->elements_count; edx++) {
		const asn_TYPE_member_t *elm = &td->elements[edx];
		int more = edx + 1 < td->elements_count;
		if(IS_GROUP(elm) ? SEQUENCE_group_defers_open(elm, more)
		                 : (more && (elm->flags & ATF_OPEN_TYPE)))
			return 1;
	}
	return 0;
}

static asn_dec_rval_t
SEQUENCE__restart(const asn_TYPE_descriptor_t *td, void *st,
				  asn_dec_rval_t rv) {
	if(rv.code == RC_WMORE && st && SEQUENCE__defers(td)) {
		SEQUENCE_free(td, st, ASFM_FREE_UNDERLYING_AND_RESET);
		rv.consumed = 0;
	}
	return rv;
}

/* Decode the members set aside, now that the ones they depend on are in. */
static int
SEQUENCE__decode_aside(const asn_codec_ctx_t *opt_codec_ctx,
					   const asn_TYPE_descriptor_t *td, void *st,
					   const SEQUENCE__open_t *pend, size_t npend, int xer) {
	size_t pdx;
	for(pdx = 0; pdx < npend; pdx++) {
		const asn_TYPE_member_t *elm = &td->elements[pend[pdx].edx];
		asn_dec_rval_t rv;
		if(pend[pdx].redo) {
			/* A member (or a component of a group) that holds open types
			 * selected by a member that came after it: decode it again,
			 * the id is in now */
			rv = pend[pdx].comp
				? SEQUENCE_group_late_redo(opt_codec_ctx, elm, st,
					pend[pdx].comp - 1, xer, pend[pdx].ptr, pend[pdx].size)
				: SEQUENCE_late_redo(opt_codec_ctx, elm, st, xer,
					pend[pdx].ptr, pend[pdx].size);
			if(rv.code != RC_OK) return -1;
			continue;
		}
		if(pend[pdx].comp) {
			rv = SEQUENCE_group_open_get(opt_codec_ctx, elm, st,
				pend[pdx].comp - 1, pend[pdx].ptr, pend[pdx].size, xer);
		} else if(xer) {
			rv = OPEN_TYPE_xer_get(opt_codec_ctx, td, st, elm, pend[pdx].ptr,
				pend[pdx].size);
		} else {
			rv = OPEN_TYPE_ber_get(opt_codec_ctx, td, st, elm, pend[pdx].ptr,
				pend[pdx].size);
		}
		if(rv.code != RC_OK) return -1;
	}
	return 0;
}

/* The size of the XML element at buf, for an open type to set aside (see
 * constr_SEQUENCE.h). */
ssize_t
SEQUENCE_xer_span(const void *buf, size_t size, int *state) {
	const char *b = (const char *)buf;
	size_t used = 0;
	ssize_t depth = 0;
	int st = *state;

	for(;;) {
		pxer_chunk_type_e ch_type;
		ssize_t ch_size = xer_next_token(&st, b + used, size - used,
			&ch_type);
		if(ch_size < 0) return -1;
		switch(ch_type) {
		case PXER_WMORE:
			return 0;
		case PXER_COMMENT:
		case PXER_TEXT:
			if(!depth) return -1;	/* Not inside the element */
			used += (size_t)ch_size;
			continue;
		case PXER_TAG:
			break;
		}
		switch(xer_check_tag(b + used, (int)ch_size, 0)) {
		case XCT_UNKNOWN_OP:
			depth++;
			break;
		case XCT_UNKNOWN_CL:
			if(--depth < 0) return -1;
			break;
		case XCT_UNKNOWN_BO:
			if(!depth) {
				*state = st;
				return (ssize_t)(used + (size_t)ch_size);
			}
			break;
		default:
			return -1;
		}
		used += (size_t)ch_size;
		if(!depth) {
			*state = st;
			return (ssize_t)used;
		}
	}
}

/*
 * The decoder of the SEQUENCE type.
 */
static asn_dec_rval_t
SEQUENCE__decode_ber(const asn_codec_ctx_t *opt_codec_ctx,
                     const asn_TYPE_descriptor_t *td, void **struct_ptr,
                     const void *ptr, size_t size, int tag_mode) {
    /*
	 * Bring closer parts of structure description.
	 */
	const asn_SEQUENCE_specifics_t *specs = (const asn_SEQUENCE_specifics_t *)td->specifics;
    const asn_TYPE_member_t *elements = td->elements;

    /*
	 * Parts of the structure being constructed.
	 */
	void *st = *struct_ptr;	/* Target structure. */
	asn_struct_ctx_t *ctx;	/* Decoder context */

	ber_tlv_tag_t tlv_tag;	/* T from TLV */
	asn_dec_rval_t rval;	/* Return code from subparsers */

	ssize_t consumed_myself = 0;	/* Consumed bytes from ptr */
	size_t edx;			/* SEQUENCE element's index */
	SEQUENCE__open_t *pend = 0;	/* Open type members set aside */
	size_t npend = 0;

	ASN_DEBUG("Decoding %s as SEQUENCE", td->name);

	/*
	 * Create the target structure if it is not present already.
	 */
	if(st == 0) {
		st = asn__struct_new(struct_ptr, specs->struct_size);
		if(st == 0) {
			RETURN(RC_FAIL);
		}
	}

	/*
	 * Restore parsing context.
	 */
	ctx = (asn_struct_ctx_t *)((char *)st + specs->ctx_offset);

	/*
	 * Start to parse where left previously
	 */
	switch(ctx->phase) {
	case 0:
		/*
		 * PHASE 0.
		 * Check that the set of tags associated with given structure
		 * perfectly fits our expectations.
		 */

		rval = ber_check_tags_eoc(opt_codec_ctx, td, ctx, ptr, size,
			tag_mode, 1, &ctx->left, 0, &ctx->context);
		if(rval.code != RC_OK) {
			ASN_DEBUG("%s tagging check failed: %d",
				td->name, rval.code);
			return rval;
		}

		if(ctx->left >= 0)
			ctx->left += rval.consumed; /* ?Substracted below! */
		ADVANCE(rval.consumed);

		NEXT_PHASE(ctx);

		ASN_DEBUG("Structure consumes %ld bytes, buffer %ld",
			(long)ctx->left, (long)size);

		/* Fall through */
	case 1:
	case 2:	/* The same, an unknown element has been skipped */
		/*
		 * PHASE 1.
		 * From the place where we've left it previously,
		 * try to decode the next member from the list of
		 * this structure's elements.
		 * (ctx->step) stores the member being processed
		 * between invocations and the microphase {0,1} of parsing
		 * that member:
		 * 	step = (<member_number> * 2 + <microphase>).
		 */
	  for(edx = ((size_t)ctx->step >> 1); edx < td->elements_count;
			edx++, ctx->step = (ctx->step & ~1) + 2) {
		void *memb_ptr;		/* Pointer to the member */
		void **memb_ptr2;	/* Pointer to that pointer */
		ssize_t tag_len;	/* Length of TLV's T */
		size_t opt_edx_end;	/* Next non-optional element */
		size_t n;
		size_t done_group;  /* A group which has the tag, but decoded */
		int repeated;	/* The component with the tag is decoded */
		int use_bsearch;

	next_component:    /* The same member again: more of a [[ ]] group */
		if(ctx->step & 1)
			goto microphase2;

		/*
		 * MICROPHASE 1: Synchronize decoding.
		 */
		ASN_DEBUG("In %s SEQUENCE left %d, edx=%" ASN_PRI_SIZE " flags=%d"
				" opt=%d ec=%d",
			td->name, (int)ctx->left, edx,
			elements[edx].flags, elements[edx].optional,
			td->elements_count);

        if(ctx->left == 0 /* No more stuff is expected */
           && (
                  /* Explicit OPTIONAL specification reaches the end */
                  (edx + elements[edx].optional == td->elements_count) ||
                  /* All extensions are optional */
                  IN_EXTENSION_GROUP(td, specs, edx))) {
            ASN_DEBUG("End of SEQUENCE %s", td->name);
            /*
			 * Found the legitimate end of the structure
			 * (outer end-of-contents octets may follow).
             */
			goto phase3;
        }

		/*
		 * Fetch the T from TLV.
		 */
		tag_len = ber_fetch_tag(ptr, LEFT, &tlv_tag);
		ASN_DEBUG("Current tag in %s SEQUENCE for element %" ASN_PRI_SIZE " "
			"(%s) is %s encoded in %d bytes, of frame %ld",
			td->name, edx, elements[edx].name,
			ber_tlv_tag_string(tlv_tag), (int)tag_len, (long)LEFT);
		switch(tag_len) {
		case 0: if(!SIZE_VIOLATION) RETURN(RC_WMORE);
			/* Fall through */
		case -1: RETURN(RC_FAIL);
		}

        if(ctx->left < 0 && ((const uint8_t *)ptr)[0] == 0) {
            if(LEFT < 2) {
                if(SIZE_VIOLATION) {
                    RETURN(RC_FAIL);
                } else {
                    RETURN(RC_WMORE);
                }
            } else if(((const uint8_t *)ptr)[1] == 0) {
                ASN_DEBUG("edx = %" ASN_PRI_SIZE ", opt = %d, ec=%d", edx,
                          elements[edx].optional, td->elements_count);
                if((edx + elements[edx].optional == td->elements_count)
                   || IN_EXTENSION_GROUP(td, specs, edx)) {
                    /*
                     * Yeah, baby! Found the terminator
                     * of the indefinite length structure.
                     */
                    /*
                     * Proceed to the canonical
                     * finalization function.
                     * No advancing is necessary.
                     */
                    goto phase3;
                }
            }
        }

		/*
		 * Find the next available type with this tag.
		 */
		use_bsearch = 0;
		done_group = td->elements_count;
		repeated = 0;
		opt_edx_end = edx + elements[edx].optional + 1;
		if(opt_edx_end > td->elements_count)
			opt_edx_end = td->elements_count;	/* Cap */
		else if(opt_edx_end - edx > 8) {
			/* Limit the scope of linear search... */
			opt_edx_end = edx + 8;
			use_bsearch = 1;
			/* ... and resort to bsearch() */
		}
		for(n = edx; n < opt_edx_end; n++) {
			if(BER_TAGS_EQUAL(tlv_tag, elements[n].tag)
			   && !ASN_MEMBER_UNTAGGED(&elements[n])) {
				/*
				 * Found element corresponding to the tag
				 * being looked at.
				 * Reposition over the right element.
				 */
				edx = n;
				ctx->step = 1 + 2 * edx;	/* Remember! */
				goto microphase2;
			} else if(elements[n].flags & ATF_ANY_TYPE) {
				/*
				 * This is the ANY type, which may bear
				 * any flag whatsoever.
				 */
				edx = n;
				ctx->step = 1 + 2 * edx;	/* Remember! */
				goto microphase2;
			} else if(IS_GROUP(&elements[n])) {
				/* A component of the [[ ]] group, or none */
				int takes = SEQUENCE_group_takes(&elements[n], st, tlv_tag);
				if(takes > 0) {
					edx = n;
					ctx->step = 1 + 2 * edx;
					goto microphase2;
				}
				if(takes == -1) repeated = 1;
				if(takes < 0 && done_group == td->elements_count)
					done_group = n;
			} else if(n == edx && OPEN_TYPE_takes_any_tag(&elements[n])) {
				/*
				 * An open type without a tag: its position tells it
				 * (X.680 25.6, X.681 14.2 b), whatever the tag is.
				 */
				ctx->step = 1 + 2 * edx;	/* Remember! */
				goto microphase2;
			} else if(elements[n].tag == (ber_tlv_tag_t)-1) {
				use_bsearch = 1;
				break;
			}
		}
		if(use_bsearch) {
			/*
			 * Resort to a binary search over
			 * sorted array of tags.
			 */
			const asn_TYPE_tag2member_t *t2m;
			asn_TYPE_tag2member_t key = {0, 0, 0, 0};
			key.el_tag = tlv_tag;
			key.el_no = edx;
			t2m = (const asn_TYPE_tag2member_t *)bsearch(&key,
				specs->tag2el, specs->tag2el_count,
				sizeof(specs->tag2el[0]), _t2e_cmp);
			if(t2m) {
				const asn_TYPE_tag2member_t *best = 0;
				const asn_TYPE_tag2member_t *t2m_f, *t2m_l;
				size_t edx_max = edx + elements[edx].optional;
				/*
				 * Rewind to the first element with that tag,
				 * `cause bsearch() does not guarantee order.
				 */
				t2m_f = t2m + t2m->toff_first;
				t2m_l = t2m + t2m->toff_last;
				for(t2m = t2m_f; t2m <= t2m_l; t2m++) {
					if(t2m->el_no > edx_max) break;
					if(t2m->el_no < edx) continue;
					if(IS_GROUP(&elements[t2m->el_no])) {
						int takes = SEQUENCE_group_takes(
							&elements[t2m->el_no], st, tlv_tag);
						if(takes < 0) {
							if(takes == -1) repeated = 1;
							if(done_group == td->elements_count)
								done_group = t2m->el_no;
							continue;
						}
					}
					best = t2m;
					break;    /* The first of them */
				}
				if(best) {
					edx = best->el_no;
					ctx->step = 1 + 2 * edx;
					goto microphase2;
				}
			}
			n = opt_edx_end;
		}
		if(n == opt_edx_end && done_group < td->elements_count
		   && ((repeated && SEQUENCE_group_missing(td, st, done_group))
			   || !AT_EXTENSION_POINT(td, specs, edx,
					edx + elements[edx].optional)
			   || (ctx->phase == 1
				   && SEQUENCE_no_later_tag(td, done_group + 1, tlv_tag)))) {
			/* No later member has the tag, and the component comes
			 * again or no later addition can have it */
			RETURN(RC_FAIL);
		}
		if(n == opt_edx_end) {
			/*
			 * An open type without a tag of its own takes the TLV of
			 * an id its object set does not know, whatever its tag, when
			 * it has the unknown alternative (-fopen-type-unknown).
			 */
			size_t u;
			for(u = edx; u < opt_edx_end; u++) {
				if(ASN_MEMBER_UNTAGGED(&elements[u])
				   && (elements[u].flags & ATF_OPEN_TYPE)
				   && OPEN_TYPE_has_unknown(elements[u].type)) {
					edx = u;
					ctx->step = 1 + 2 * edx;
					goto microphase2;
				}
			}
		}
		if(n == opt_edx_end) {
			/*
			 * If tag is unknown, it may be either
			 * an unknown (thus, incorrect) tag,
			 * or an extension (...),
			 * or an end of the indefinite-length structure.
			 */
			if(!AT_EXTENSION_POINT(td, specs, edx,
				edx + elements[edx].optional)
			   || (ctx->phase == 1
				   && SEQUENCE_no_later_tag(td, edx, tlv_tag))) {
				ASN_DEBUG("Unexpected tag %s (at %" ASN_PRI_SIZE ")",
					ber_tlv_tag_string(tlv_tag), edx);
				ASN_DEBUG("Expected tag %s (%s)%s",
					ber_tlv_tag_string(elements[edx].tag),
					elements[edx].name,
					elements[edx].optional
						?" or alternatives":"");
				RETURN(RC_FAIL);
			} else {
				/* Skip this tag */
				ssize_t skip;
				ctx->phase = 2;
				edx += elements[edx].optional;
				if(SEQUENCE__tail_roots(td)
				   && edx > td->elements_count - SEQUENCE__tail_roots(td)) {
					/* The trailing roots may still come */
					edx = td->elements_count - SEQUENCE__tail_roots(td);
				}

				ASN_DEBUG("Skipping unexpected %s (at %" ASN_PRI_SIZE ")",
					ber_tlv_tag_string(tlv_tag), edx);
				skip = ber_skip_length(opt_codec_ctx,
					BER_TLV_CONSTRUCTED(ptr),
					(const char *)ptr + tag_len,
					LEFT - tag_len);
				ASN_DEBUG("Skip length %d in %s",
					(int)skip, td->name);
				switch(skip) {
				case 0: if(!SIZE_VIOLATION) RETURN(RC_WMORE);
					/* Fall through */
				case -1: RETURN(RC_FAIL);
				}

				ADVANCE(skip + tag_len);
				/* The next call, if more is needed, goes on here */
				ctx->step = 2 * (int)edx - 2;
				edx--;
				continue;  /* Try again with the next tag */
			}
		}

		/*
		 * MICROPHASE 2: Invoke the member-specific decoder.
		 */
		ctx->step |= 1;		/* Confirm entering next microphase */
	microphase2:
		ASN_DEBUG("Inside SEQUENCE %s MF2", td->name);

		/*
		 * Compute the position of the member inside a structure,
		 * and also a type of containment (it may be contained
		 * as pointer or using inline inclusion).
		 */
		if(elements[edx].flags & ATF_POINTER) {
			/* Member is a pointer to another structure */
			memb_ptr2 = (void **)((char *)st + elements[edx].memb_offset);
		} else {
			/*
			 * A pointer to a pointer
			 * holding the start of the structure
			 */
			memb_ptr = (char *)st + elements[edx].memb_offset;
			memb_ptr2 = &memb_ptr;
		}
		/*
		 * Invoke the member fetch routine according to member's type
		 */
		if(IS_GROUP(&elements[edx])) {
			/* One component of the group; then look for another */
			size_t aside;
			int gredo;
			rval = SEQUENCE_group_decode_ber(opt_codec_ctx,
					&elements[edx], st, ptr, LEFT,
					edx + 1 < td->elements_count, &aside, &gredo);
			if(rval.code == RC_OK) {
				if(aside) {
					/* An open type component, to decode later (or one
					 * to decode again) */
					if(!pend && !(pend = (SEQUENCE__open_t *)CALLOC(
							SEQUENCE_open_slots(td), sizeof(pend[0]))))
						RETURN(RC_FAIL);
					if(npend >= SEQUENCE_open_slots(td))
						RETURN(RC_FAIL);
					pend[npend].edx = edx;
					pend[npend].comp = aside;
					pend[npend].redo = gredo;
					pend[npend].ptr = ptr;
					pend[npend].size = rval.consumed;
					npend++;
				}
				ADVANCE(rval.consumed);
				ctx->step = 2 * edx;
				goto next_component;
			}
		} else if((elements[edx].flags & ATF_OPEN_TYPE)
		          && edx + 1 < td->elements_count) {
			/*
			 * An open type that a later member (the id, which may be an
			 * extension addition) may select the type of: set its TLV
			 * aside, to decode it when all the members are in.
			 */
			ssize_t skip;
			tag_len = ber_fetch_tag(ptr, LEFT, &tlv_tag);
			switch(tag_len) {
			case 0: if(!SIZE_VIOLATION) RETURN(RC_WMORE);
				/* Fall through */
			case -1: RETURN(RC_FAIL);
			}
			skip = ber_skip_length(opt_codec_ctx,
				BER_TLV_CONSTRUCTED(ptr),
				(const char *)ptr + tag_len, LEFT - tag_len);
			switch(skip) {
			case 0: if(!SIZE_VIOLATION) RETURN(RC_WMORE);
				/* Fall through */
			case -1: RETURN(RC_FAIL);
			}
			if(!pend && !(pend = (SEQUENCE__open_t *)CALLOC(
					SEQUENCE_open_slots(td), sizeof(pend[0]))))
				RETURN(RC_FAIL);
			pend[npend].edx = edx;
			pend[npend].comp = 0;
			pend[npend].ptr = ptr;
			pend[npend].size = (size_t)(tag_len + skip);
			npend++;
			rval.code = RC_OK;
			rval.consumed = (size_t)(tag_len + skip);
		} else if(elements[edx].flags & ATF_OPEN_TYPE) {
			rval = OPEN_TYPE_ber_get(opt_codec_ctx, td, st, &elements[edx], ptr, LEFT);
        } else {
			if(SEQUENCE_outer_ref_set(&elements[edx], memb_ptr2, st))
				RETURN(RC_FAIL);
			SEQUENCE_outer_late_mark(&elements[edx], memb_ptr2);
			rval = elements[edx].type->op->ber_decoder(opt_codec_ctx,
					elements[edx].type,
					memb_ptr2, ptr, LEFT,
					elements[edx].tag_mode);
			if(rval.code == RC_OK
			   && (elements[edx].flags & ATF_OUTER_LATE)) {
				/* Its open types were skipped: decode it again when
				 * the id is in */
				if(!pend && !(pend = (SEQUENCE__open_t *)CALLOC(
						SEQUENCE_open_slots(td), sizeof(pend[0]))))
					RETURN(RC_FAIL);
				pend[npend].edx = edx;
				pend[npend].comp = 0;
				pend[npend].redo = 1;
				pend[npend].ptr = ptr;
				pend[npend].size = rval.consumed;
				npend++;
			}
		}
		ASN_DEBUG("In %s SEQUENCE decoded %" ASN_PRI_SIZE " %s of %d "
			"in %d bytes rval.code %d, size=%d",
			td->name, edx, elements[edx].type->name,
			(int)LEFT, (int)rval.consumed, rval.code, (int)size);
		switch(rval.code) {
		case RC_OK:
			break;
		case RC_WMORE: /* More data expected */
			if(!SIZE_VIOLATION) {
				ADVANCE(rval.consumed);
				RETURN(RC_WMORE);
			}
			ASN_DEBUG("Size violation (c->l=%ld <= s=%ld)",
				(long)ctx->left, (long)size);
			/* Fall through */
		case RC_FAIL: /* Fatal error */
			RETURN(RC_FAIL);
		} /* switch(rval) */

		ADVANCE(rval.consumed);
	  }	/* for(all structure members) */

	phase3:
		/* Phase 3 has no use for (step): whether one was skipped */
		ctx->step = (ctx->phase == 2);
		ctx->phase = 3;
        /* Fall through */
	case 3:	/* 00 and other tags expected */
	case 4:	/* only 00's expected */

		ASN_DEBUG("SEQUENCE %s Leftover: %ld, size = %ld",
			td->name, (long)ctx->left, (long)size);

		/*
		 * Skip everything until the end of the SEQUENCE.
		 */
		while(ctx->left) {
			ssize_t tl, ll;

			tl = ber_fetch_tag(ptr, LEFT, &tlv_tag);
			switch(tl) {
			case 0: if(!SIZE_VIOLATION) RETURN(RC_WMORE);
				/* Fall through */
			case -1: RETURN(RC_FAIL);
			}

			/*
			 * If expected <0><0>...
			 */
			if(ctx->left < 0
				&& ((const uint8_t *)ptr)[0] == 0) {
				if(LEFT < 2) {
					if(SIZE_VIOLATION)
						RETURN(RC_FAIL);
					else
						RETURN(RC_WMORE);
				} else if(((const uint8_t *)ptr)[1] == 0) {
					/*
					 * Correctly finished with <0><0>.
					 */
					ADVANCE(2);
					ctx->left++;
					ctx->phase = 4;
					continue;
				}
			}

			if(!AT_EXTENSION_POINT(td, specs, td->elements_count,
				td->elements_count)
			|| ctx->phase == 4
			|| (!ctx->step && SEQUENCE_no_later_tag(td, td->elements_count,
					tlv_tag))) {
				ASN_DEBUG("Unexpected continuation "
					"of a non-extensible type "
					"%s (SEQUENCE): %s",
					td->name,
					ber_tlv_tag_string(tlv_tag));
				RETURN(RC_FAIL);
			}

			ll = ber_skip_length(opt_codec_ctx,
				BER_TLV_CONSTRUCTED(ptr),
				(const char *)ptr + tl, LEFT - tl);
			switch(ll) {
			case 0: if(!SIZE_VIOLATION) RETURN(RC_WMORE);
				/* Fall through */
			case -1: RETURN(RC_FAIL);
			}

			ADVANCE(tl + ll);
			ctx->step = 1;
		}

		/*
		 * The end-of-contents octets of the indefinite length TLVs enclosing
		 * the definite length one (ber_check_tags_eoc()). Not ADVANCE():
		 * they are outside of ctx->left.
		 */
		while(ctx->context > 0) {
			ssize_t eoc_len = ber_skip_eocs(ptr, size, 1);
			if(eoc_len < 0) RETURN(RC_FAIL);
			if(eoc_len == 0) RETURN(RC_WMORE);
			ptr = ((const char *)ptr) + eoc_len;
			size -= (size_t)eoc_len;
			consumed_myself += eoc_len;
			ctx->context--;
		}

		/*
		 * Decode the open type members set aside, now that the members
		 * their types depend on are known.
		 */
		if(SEQUENCE__decode_aside(opt_codec_ctx, td, st, pend, npend, 0))
			RETURN(RC_FAIL);
		npend = 0;

		PHASE_OUT(ctx);
		if(!SEQUENCE_groups_complete(td, st))
			RETURN(RC_FAIL);

		/* Fill the DEFAULT of the members that are absent. */
		if(SEQUENCE__fill_defaults(td, st)) RETURN(RC_FAIL);
	}

	RETURN(RC_OK);
}


asn_dec_rval_t
SEQUENCE_decode_ber(const asn_codec_ctx_t *opt_codec_ctx,
                    const asn_TYPE_descriptor_t *td, void **struct_ptr,
                    const void *ptr, size_t size, int tag_mode) {
	asn_dec_rval_t rval = SEQUENCE__decode_ber(opt_codec_ctx, td, struct_ptr,
		ptr, size, tag_mode);
	return SEQUENCE__restart(td, *struct_ptr, rval);
}

/*
 * Install the DEFAULT value of every member that is absent after the BER or
 * XER decoder has read the whole SEQUENCE, as the PER and OER decoders do.
 * A member is absent when its pointer is NULL (a SEQUENCE has no presence
 * map), so a member that was decoded is never overwritten. Only a member held
 * by a pointer is filled: a by-value member is a DEFAULT 0 scalar and the
 * zero-initialised structure already holds it. The members of a [[ ]] group
 * are not touched.
 */
static int
SEQUENCE__fill_defaults(const asn_TYPE_descriptor_t *td, void *st) {
	size_t edx;

	for(edx = 0; edx < td->elements_count; edx++) {
		const asn_TYPE_member_t *elm = &td->elements[edx];
		void **memb_ptr2;

		if(!elm->default_value_set || !(elm->flags & ATF_POINTER)
		   || IS_GROUP(elm) || (elm->flags & ATF_OPEN_TYPE))
			continue;
		memb_ptr2 = (void **)((char *)st + elm->memb_offset);
		if(*memb_ptr2) continue;
		if(elm->default_value_set(memb_ptr2)) return -1;
	}
	return SEQUENCE_FILL_OPEN(td, st) ? -1 : 0;
}

/*
 * The DER encoding of the members of a SEQUENCE (or of a [[ ]] group, whose
 * components are encoded as members of the SEQUENCE holding it): the
 * length of it, or -1.
 */
static ssize_t
SEQUENCE__encode_der_members(const asn_TYPE_descriptor_t *td,
							 const void *sptr, asn_app_consume_bytes_f *cb,
							 void *app_key) {
	size_t computed_size = 0;
	size_t edx;

	for(edx = 0; edx < td->elements_count; edx++) {
		asn_TYPE_member_t *elm = &td->elements[edx];
		const void *memb;
		void *copy;
		asn_enc_rval_t erval;
		const void *memb_ptr;		/* Pointer to the member */
        const void *const *memb_ptr2; /* Pointer to that pointer */

        if(elm->flags & ATF_POINTER) {
            memb_ptr2 =
                (const void *const *)((const char *)sptr + elm->memb_offset);
            if(!*memb_ptr2) {
				ASN_DEBUG("Element %s %" ASN_PRI_SIZE " not present",
					elm->name, edx);
				if(elm->optional)
					continue;
				/* Mandatory element is missing */
				return -1;
			}
		} else {
            memb_ptr = (const void *)((const char *)sptr + elm->memb_offset);
            memb_ptr2 = &memb_ptr;
		}

		/* Eliminate default values */
		if(SEQUENCE_IS_DEFAULT(td, sptr, elm, *memb_ptr2))
			continue;

		memb = SEQUENCE_ENCODED(elm, *memb_ptr2, sptr, &copy);
		if(!memb) return -1;
		if(IS_GROUP(elm)) {
			ssize_t gsize = SEQUENCE__encode_der_members(elm->type,
					memb, cb, app_key);
			if(copy) FREEMEM(copy);
			if(gsize < 0) return -1;
			computed_size += gsize;
			continue;
		}

		{
			asn_app_consume_bytes_f *mcb = cb;
			void *mkey = app_key;
			ASN__DER_FOR_MEMBER(elm->type, mcb, mkey);
			erval = elm->type->op->der_encoder(elm->type, memb,
				elm->tag_mode, elm->tag, mcb, mkey);
		}
		if(copy) FREEMEM(copy);
		if(erval.encoded == -1)
			return -1;
		computed_size += erval.encoded;
		ASN_DEBUG("Member %" ASN_PRI_SIZE " %s %s %ld bytes",
			edx, elm->name, cb ? "encoded in" : "estimated",
			(long)erval.encoded);
	}

	return (ssize_t)computed_size;
}

/*
 * The DER encoder of the SEQUENCE type.
 */
asn_enc_rval_t
SEQUENCE_encode_der(const asn_TYPE_descriptor_t *td, const void *sptr,
					int tag_mode, ber_tlv_tag_t tag,
					asn_app_consume_bytes_f *cb, void *app_key) {
	asn_enc_rval_t erval = {0,0,0};
	asn__der_pass_t *pass = ASN__DER_PASS(cb, app_key);
	size_t slot = 0; /* the kept length, or where to keep it */
	ssize_t computed_size;
	ssize_t ret;
	int kept;

	ASN_DEBUG("%s %s as SEQUENCE",
		ASN__DER_OUTPUT(pass, cb)?"Encoding":"Estimating", td->name);

	if(cb && !pass
	   && asn__der_two_passes(SEQUENCE_encode_der, td, sptr, tag_mode, tag,
	                          cb, app_key, &erval))
		return erval;

	/*
	 * Gather the length of the underlying members sequence.
	 */
	kept = asn__der_length(pass, &slot);
	if(kept < 0) ASN__ENCODE_FAILED;
	computed_size = kept ? (ssize_t)slot
		: SEQUENCE__encode_der_members(td, sptr, pass ? cb : 0,
			pass ? app_key : 0);
	if(computed_size < 0)
		ASN__ENCODE_FAILED;
	if(!kept) asn__der_keep(pass, slot, computed_size);

	/*
	 * Encode the TLV for the sequence itself.
	 */
	ret = der_write_tags(td, computed_size, tag_mode, 1, tag,
		ASN__DER_OUTPUT(pass, cb), app_key);
	ASN_DEBUG("Wrote tags: %ld (+%ld)", (long)ret, (long)computed_size);
	if(ret == -1)
		ASN__ENCODE_FAILED;
	erval.encoded = computed_size + ret;

	if(!ASN__DER_OUTPUT(pass, cb)) ASN__ENCODED_OK(erval);

	/*
	 * Encode all members.
	 */
	if(SEQUENCE__encode_der_members(td, sptr, cb, app_key) != computed_size)
		/*
		 * Encoded size is not equal to the computed size.
		 */
		ASN__ENCODE_FAILED;

	ASN__ENCODED_OK(erval);
}


#undef	XER_ADVANCE
#define XER_ADVANCE(num_bytes)           \
    do {                                 \
        size_t num = (num_bytes);        \
        ptr = ((const char *)ptr) + num; \
        size -= num;                     \
        consumed_myself += num;          \
    } while(0)

/* Whether a member before (end) has the name of the tag. */
static int
SEQUENCE_has_name(const asn_TYPE_descriptor_t *td, size_t end,
				  const void *tag_ptr, size_t tag_size) {
	size_t edx;
	for(edx = 0; edx < end && edx < td->elements_count; edx++) {
		const asn_TYPE_member_t *elm = &td->elements[edx];
		if(IS_GROUP(elm)) {
			if(SEQUENCE_group_component_xer(elm, tag_ptr, tag_size) >= 0)
				return 1;
		} else {
			xer_check_tag_e tcv = xer_check_tag(tag_ptr, tag_size, elm->name);
			if(tcv == XCT_OPENING || tcv == XCT_BOTH) return 1;
		}
	}
	return 0;
}

/*
 * Decode the XER (XML) data.
 */
static asn_dec_rval_t
SEQUENCE__decode_xer(const asn_codec_ctx_t *opt_codec_ctx,
                     const asn_TYPE_descriptor_t *td, void **struct_ptr,
                     const char *opt_mname, const void *ptr, size_t size) {
    /*
	 * Bring closer parts of structure description.
	 */
	const asn_SEQUENCE_specifics_t *specs
		= (const asn_SEQUENCE_specifics_t *)td->specifics;
	asn_TYPE_member_t *elements = td->elements;
	const char *xml_tag = opt_mname ? opt_mname : td->xml_tag;

	/*
	 * ... and parts of the structure being constructed.
	 */
	void *st = *struct_ptr;	/* Target structure. */
	asn_struct_ctx_t *ctx;	/* Decoder context */

	asn_dec_rval_t rval;		/* Return value from a decoder */
	ssize_t consumed_myself = 0;	/* Consumed bytes from ptr */
	size_t edx;			/* Element index */
	SEQUENCE__open_t *pend = 0;	/* Open type members set aside */
	size_t npend = 0;

    if(ASN__STACK_OVERFLOW_CHECK(opt_codec_ctx))
        ASN__DECODE_FAILED;

	/*
	 * Create the target structure if it is not present already.
	 */
	if(st == 0) {
		st = asn__struct_new(struct_ptr, specs->struct_size);
		if(st == 0) RETURN(RC_FAIL);
	}

	/*
	 * Restore parsing context.
	 */
	ctx = (asn_struct_ctx_t *)((char *)st + specs->ctx_offset);


	/*
	 * Phases of XER/XML processing:
	 * Phase 0: Check that the opening tag matches our expectations.
	 * Phase 1: Processing body and reacting on closing tag.
	 * Phase 2: Processing inner type.
	 * Phase 3: Skipping unknown extensions.
	 * Phase 4: PHASED OUT
	 */
	for(edx = ctx->step; ctx->phase <= 3;) {
		pxer_chunk_type_e ch_type;	/* XER chunk type */
		ssize_t ch_size;		/* Chunk size */
		xer_check_tag_e tcv;		/* Tag check value */
		asn_TYPE_member_t *elm;

		/*
		 * Go inside the inner member of a sequence.
		 */
		if(ctx->phase == 2) {
			asn_dec_rval_t tmprval;
			void *memb_ptr_dontuse;		/* Pointer to the member */
			void **memb_ptr2;	/* Pointer to that pointer */

			elm = &td->elements[edx];

			if(IS_GROUP(elm)) {
				/* One component of the [[ ]] group (the group's
				 * own context step: 1 + its index); then back to
				 * the body, still at the group. */
				const asn_SEQUENCE_specifics_t *gspecs =
					(const asn_SEQUENCE_specifics_t *)elm->type->specifics;
				void *gptr = SEQUENCE_group_struct_first(elm, st);
				asn_struct_ctx_t *gctx;
				const asn_TYPE_member_t *gelm;
				if(!gptr) RETURN(RC_FAIL);
				gctx = (asn_struct_ctx_t *)((char *)gptr
					+ gspecs->ctx_offset);
				if(gctx->step <= 0
				   || (size_t)gctx->step > elm->type->elements_count)
					RETURN(RC_FAIL);
				gelm = &elm->type->elements[gctx->step - 1];
				if(gelm->flags & ATF_POINTER) {
					memb_ptr2 = (void **)((char *)gptr
						+ gelm->memb_offset);
				} else {
					memb_ptr_dontuse = (char *)gptr + gelm->memb_offset;
					memb_ptr2 = &memb_ptr_dontuse;
				}
				if((gelm->flags & ATF_OPEN_TYPE)
				   && ((size_t)gctx->step < elm->type->elements_count
				       || edx + 1 < td->elements_count
				       || (elm->flags & ATF_OUTER_LATE))) {
					/* An open type of the group that its id may follow:
					 * set it aside, to decode it when all are in */
					ssize_t span = SEQUENCE_xer_span(ptr, size,
						&ctx->context);
					if(span < 0) RETURN(RC_FAIL);
					if(span == 0) RETURN(RC_WMORE);
					if(!pend && !(pend = (SEQUENCE__open_t *)CALLOC(
							SEQUENCE_open_slots(td), sizeof(pend[0]))))
						RETURN(RC_FAIL);
					if(npend >= SEQUENCE_open_slots(td))
						RETURN(RC_FAIL);
					pend[npend].edx = edx;
					pend[npend].comp = (size_t)gctx->step;
					pend[npend].ptr = ptr;
					pend[npend].size = (size_t)span;
					npend++;
					XER_ADVANCE(span);
					tmprval.code = RC_OK;
					tmprval.consumed = 0;
				} else if(gelm->flags & ATF_OPEN_TYPE) {
					/* An open type of the group, typed by a component
					 * read before */
					tmprval = OPEN_TYPE_xer_get(opt_codec_ctx, elm->type,
							gptr, gelm, ptr, size);
				} else {
					if(SEQUENCE_outer_ref_set(gelm, memb_ptr2, gptr))
						RETURN(RC_FAIL);
					SEQUENCE_outer_late_mark(gelm, memb_ptr2);
					tmprval = gelm->type->op->xer_decoder(opt_codec_ctx,
							gelm->type, memb_ptr2, gelm->name,
							ptr, size);
					if(tmprval.code == RC_OK
					   && SEQUENCE_group_redo_comp(elm,
							(size_t)gctx->step - 1)) {
						/* The group is a link that is decoded twice (the
						 * id may follow it): this component, with its open
						 * types skipped, is decoded again then */
						if(!pend && !(pend = (SEQUENCE__open_t *)CALLOC(
								SEQUENCE_open_slots(td), sizeof(pend[0]))))
							RETURN(RC_FAIL);
						if(npend >= SEQUENCE_open_slots(td))
							RETURN(RC_FAIL);
						pend[npend].edx = edx;
						pend[npend].comp = (size_t)gctx->step;
						pend[npend].redo = 1;
						pend[npend].ptr = ptr;
						pend[npend].size = tmprval.consumed;
						npend++;
					}
				}
				XER_ADVANCE(tmprval.consumed);
				if(tmprval.code != RC_OK)
					RETURN(tmprval.code);
				SEQUENCE_group_component_done(elm, gptr,
					(size_t)gctx->step - 1);
				gctx->step = 0;
				ctx->phase = 1;    /* Back to body processing */
				ctx->step = edx;
				goto next_token;
			}

			if(elm->flags & ATF_POINTER) {
				/* Member is a pointer to another structure */
				memb_ptr2 = (void **)((char *)st + elm->memb_offset);
			} else {
				memb_ptr_dontuse = (char *)st + elm->memb_offset;
				memb_ptr2 = &memb_ptr_dontuse;  /* Only use of memb_ptr_dontuse */
			}

			if((elm->flags & ATF_OPEN_TYPE) && edx + 1 < td->elements_count) {
				/* An open type that a later member (its id, perhaps an
				 * extension addition) may select the type of: set it
				 * aside, to decode it when all the members are in */
				ssize_t span = SEQUENCE_xer_span(ptr, size, &ctx->context);
				if(span < 0) RETURN(RC_FAIL);
				if(span == 0) RETURN(RC_WMORE);
				if(!pend && !(pend = (SEQUENCE__open_t *)CALLOC(
						SEQUENCE_open_slots(td), sizeof(pend[0]))))
					RETURN(RC_FAIL);
				pend[npend].edx = edx;
				pend[npend].comp = 0;
				pend[npend].ptr = ptr;
				pend[npend].size = (size_t)span;
				npend++;
				XER_ADVANCE(span);
				tmprval.code = RC_OK;
				tmprval.consumed = 0;
			} else if(elm->flags & ATF_OPEN_TYPE) {
				tmprval = OPEN_TYPE_xer_get(opt_codec_ctx, td, st, elm, ptr, size);
			} else {
				if(SEQUENCE_outer_ref_set(elm, memb_ptr2, st))
					RETURN(RC_FAIL);
				SEQUENCE_outer_late_mark(elm, memb_ptr2);
				/* Invoke the inner type decoder, m.b. multiple times */
				tmprval = elm->type->op->xer_decoder(opt_codec_ctx,
						elm->type, memb_ptr2, elm->name,
						ptr, size);
				if(tmprval.code == RC_OK && (elm->flags & ATF_OUTER_LATE)) {
					/* Its open types were skipped: decode it again when
					 * the id is in */
					if(!pend && !(pend = (SEQUENCE__open_t *)CALLOC(
							SEQUENCE_open_slots(td), sizeof(pend[0]))))
						RETURN(RC_FAIL);
					pend[npend].edx = edx;
					pend[npend].comp = 0;
					pend[npend].redo = 1;
					pend[npend].ptr = ptr;
					pend[npend].size = tmprval.consumed;
					npend++;
				}
			}
			XER_ADVANCE(tmprval.consumed);
			if(tmprval.code != RC_OK)
				RETURN(tmprval.code);
			ctx->phase = 1;	/* Back to body processing */
			ctx->step = ++edx;
			ASN_DEBUG("XER/SEQUENCE phase => %d, step => %d",
				ctx->phase, ctx->step);
			/* Fall through */
		}

	next_token:
		/*
		 * Get the next part of the XML stream.
		 */
		ch_size = xer_next_token(&ctx->context, ptr, size,
			&ch_type);
		if(ch_size == -1) {
		    RETURN(RC_FAIL);
		} else {
			switch(ch_type) {
			case PXER_WMORE:
				RETURN(RC_WMORE);
			case PXER_COMMENT:	/* Got XML comment */
			case PXER_TEXT:		/* Ignore free-standing text */
				XER_ADVANCE(ch_size);	/* Skip silently */
				continue;
			case PXER_TAG:
				break;	/* Check the rest down there */
			}
		}

		tcv = xer_check_tag(ptr, ch_size, xml_tag);
		ASN_DEBUG("XER/SEQUENCE: tcv = %d, ph=%d [%s]",
			tcv, ctx->phase, xml_tag);

		/* Skip the extensions section */
		if(ctx->phase == 3) {
			switch(xer_skip_unknown(tcv, &ctx->left)) {
			case -1:
				ctx->phase = 4;
				RETURN(RC_FAIL);
			case 0:
				XER_ADVANCE(ch_size);
				continue;
			case 1:
				XER_ADVANCE(ch_size);
				ctx->phase = 1;
				continue;
			case 2:
				ctx->phase = 1;
				break;
			}
		}

		switch(tcv) {
		case XCT_CLOSING:
			if(ctx->phase == 0) break;
			ctx->phase = 0;
			/* Fall through */
		case XCT_BOTH:
            if(ctx->phase == 0) {
                if(edx >= td->elements_count ||
                   /* Explicit OPTIONAL specs reaches the end */
                   (edx + elements[edx].optional == td->elements_count) ||
                   /* All extensions are optional */
                   IN_EXTENSION_GROUP(td, specs, edx)) {
                    XER_ADVANCE(ch_size);
					ctx->phase = 4;	/* Phase out */
					/* The open types set aside, now that their ids are in */
					if(SEQUENCE__decode_aside(opt_codec_ctx, td, st, pend,
							npend, 1))
						RETURN(RC_FAIL);
					npend = 0;
					if(!SEQUENCE_groups_complete(td, st))
						RETURN(RC_FAIL);
					if(SEQUENCE__fill_defaults(td, st)) RETURN(RC_FAIL);
					RETURN(RC_OK);
				} else {
					ASN_DEBUG("Premature end of XER SEQUENCE");
					RETURN(RC_FAIL);
				}
			}
			/* Fall through */
		case XCT_OPENING:
			if(ctx->phase == 0) {
				XER_ADVANCE(ch_size);
				ctx->phase = 1;	/* Processing body phase */
				continue;
			}
			/* Fall through */
		case XCT_UNKNOWN_OP:
		case XCT_UNKNOWN_BO:

			ASN_DEBUG("XER/SEQUENCE: tcv=%d, ph=%d, edx=%" ASN_PRI_SIZE "",
				tcv, ctx->phase, edx);
			if(ctx->phase != 1) {
				break;	/* Really unexpected */
			}

			if(edx < td->elements_count) {
				/*
				 * Search which member corresponds to this tag.
				 */
				size_t n;
				size_t edx_end = edx + elements[edx].optional + 1;
				if(edx_end > td->elements_count)
					edx_end = td->elements_count;
				for(n = edx; n < edx_end; n++) {
					elm = &td->elements[n];
					if(IS_GROUP(elm)) {
						/* A component of the group? */
						ssize_t gi = SEQUENCE_group_component_xer(
							elm, ptr, ch_size);
						const asn_SEQUENCE_specifics_t *gspecs =
							(const asn_SEQUENCE_specifics_t *)
								elm->type->specifics;
						void *gptr;
						if(gi < 0) continue;
						gptr = SEQUENCE_group_struct(elm, st);
						if(!gptr) RETURN(RC_FAIL);
						/* A component may appear once, in its place */
						if(SEQUENCE_group_component_isdone(elm, gptr,
								(size_t)gi)
						   || SEQUENCE_group_passed(elm, gptr, (size_t)gi))
							RETURN(RC_FAIL);
						((asn_struct_ctx_t *)((char *)gptr
							+ gspecs->ctx_offset))->step = (int)gi + 1;
						ctx->step = edx = n;
						ctx->phase = 2;
						break;
					}
					tcv = xer_check_tag(ptr, ch_size, elm->name);
					switch(tcv) {
					case XCT_BOTH:
					case XCT_OPENING:
						/*
						 * Process this member.
						 */
						ctx->step = edx = n;
						ctx->phase = 2;
						break;
					case XCT_UNKNOWN_OP:
					case XCT_UNKNOWN_BO:
						continue;
					default:
						n = edx_end;
						break;	/* Phase out */
					}
					break;
				}
				if(n != edx_end)
					continue;
			} else {
				ASN_DEBUG("Out of defined members: %" ASN_PRI_SIZE "/%u",
					edx, td->elements_count);
			}

			/* An addition of a later version has a name of its own
			 * (X.680 25.14): a known one is late or comes again */
			if((tcv == XCT_UNKNOWN_OP || tcv == XCT_UNKNOWN_BO)
			   && SEQUENCE_has_name(td, edx, ptr, ch_size))
				break;

			/* It is expected extension */
			if(AT_EXTENSION_POINT(td, specs, edx,
				edx + (edx < td->elements_count
					? elements[edx].optional : 0))) {
				ASN_DEBUG("Got anticipated extension at %" ASN_PRI_SIZE "",
					edx);
				/*
				 * Check for (XCT_BOTH or XCT_UNKNOWN_BO)
				 * By using a mask. Only record a pure
				 * <opening> tags.
				 */
				if(tcv & XCT_CLOSING) {
					/* Found </extension> without body */
				} else {
					ctx->left = 1;
					ctx->phase = 3;	/* Skip ...'s */
				}
				XER_ADVANCE(ch_size);
				continue;
			}

			/* Fall through */
		default:
			break;
		}

		ASN_DEBUG("Unexpected XML tag in SEQUENCE [%c%c%c%c%c%c]",
			size>0?((const char *)ptr)[0]:'.',
			size>1?((const char *)ptr)[1]:'.',
			size>2?((const char *)ptr)[2]:'.',
			size>3?((const char *)ptr)[3]:'.',
			size>4?((const char *)ptr)[4]:'.',
			size>5?((const char *)ptr)[5]:'.');
		break;
	}

	ctx->phase = 4;	/* "Phase out" on hard failure */
	RETURN(RC_FAIL);
}

asn_dec_rval_t
SEQUENCE_decode_xer(const asn_codec_ctx_t *opt_codec_ctx,
                    const asn_TYPE_descriptor_t *td, void **struct_ptr,
                    const char *opt_mname, const void *ptr, size_t size) {
	asn_dec_rval_t rval = SEQUENCE__decode_xer(opt_codec_ctx, td, struct_ptr,
		opt_mname, ptr, size);
	return SEQUENCE__restart(td, *struct_ptr, rval);
}

/*
 * The components of a group are encoded like members of the SEQUENCE
 * holding it: SEQUENCE_encode_xer() of the group's type without the closing
 * indentation (which is the holder's).
 */
static asn_enc_rval_t SEQUENCE__encode_xer_members(
	const asn_TYPE_descriptor_t *td, const void *sptr, int ilevel,
	enum xer_encoder_flags_e flags, asn_app_consume_bytes_f *cb,
	void *app_key);

asn_enc_rval_t
SEQUENCE_group_encode_xer(const asn_TYPE_member_t *group, const void *gptr,
						  const void *st, int ilevel, enum xer_encoder_flags_e flags,
						  asn_app_consume_bytes_f *cb, void *app_key) {
	asn_enc_rval_t er;
	void *dflt;
	size_t i;

	if(gptr)
		return SEQUENCE__encode_xer_members(group->type, gptr, ilevel, flags,
											cb, app_key);

	/*
	 * An absent group whose components are all OPTIONAL or DEFAULT is the
	 * group of their defaults (X.680 25.12, 25.13; X.696 16.5.3), and the
	 * canonical encoding has a DEFAULT component's default present
	 * (X.693 9.5, 9.6.3). Nothing is written otherwise.
	 */
	er.encoded = 0;
	er.failed_type = 0;
	er.structure_ptr = 0;
	if(!(flags & XER_F_CANONICAL)) return er;
	for(i = 0; i < group->type->elements_count; i++) {
		const asn_TYPE_member_t *gel = &group->type->elements[i];
		if(!gel->optional && !gel->default_value_set) return er;
		/* A component stored inline has no absent state: its DEFAULT */
		if(!(gel->flags & ATF_POINTER) && !gel->default_value_set) return er;
	}
	dflt = CALLOC(1, ((const asn_SEQUENCE_specifics_t *)group->type->specifics)
						 ->struct_size);
	if(!dflt) {
		er.encoded = -1;
		er.failed_type = group->type;
		er.structure_ptr = gptr;
		return er;
	}
	for(i = 0; i < group->type->elements_count; i++) {
		const asn_TYPE_member_t *gel = &group->type->elements[i];
		void *p = (char *)dflt + gel->memb_offset;
		if((gel->flags & ATF_POINTER) || !gel->default_value_set) continue;
		if(gel->default_value_set(&p)) {
			FREEMEM(dflt);
			er.encoded = -1;
			er.failed_type = group->type;
			er.structure_ptr = gptr;
			return er;
		}
	}
	/* an open type: where an identifier outside the group selects it */
	SEQUENCE_group_set_outer(group, dflt, st);
	er = SEQUENCE__encode_xer_members(group->type, dflt, ilevel, flags, cb,
									  app_key);
	FREEMEM(dflt);
	/* the failure may point into dflt: the absent group has no value */
	if(er.encoded == -1) er.structure_ptr = gptr;
	return er;
}

asn_enc_rval_t
SEQUENCE_encode_xer(const asn_TYPE_descriptor_t *td, const void *sptr,
                    int ilevel, enum xer_encoder_flags_e flags,
                    asn_app_consume_bytes_f *cb, void *app_key) {
	asn_enc_rval_t er;
	int xcan = (flags & XER_F_CANONICAL);

	er = SEQUENCE__encode_xer_members(td, sptr, ilevel, flags, cb, app_key);
	if(er.encoded == -1) return er;

	if(!xcan) ASN__TEXT_INDENT(1, ilevel - 1);

	ASN__ENCODED_OK(er);
cb_failed:
	ASN__ENCODE_FAILED;
}

static asn_enc_rval_t
SEQUENCE__encode_xer_members(const asn_TYPE_descriptor_t *td,
							 const void *sptr, int ilevel,
							 enum xer_encoder_flags_e flags,
							 asn_app_consume_bytes_f *cb, void *app_key) {
    asn_enc_rval_t er = {0,0,0};
    int xcan = (flags & XER_F_CANONICAL);
    asn_TYPE_descriptor_t *tmp_def_val_td = 0;
    void *tmp_def_val = 0;
    size_t edx;

    if(!sptr) ASN__ENCODE_FAILED;

    er.encoded = 0;

    for(edx = 0; edx < td->elements_count; edx++) {
        asn_enc_rval_t tmper = {0,0,0};
        asn_TYPE_member_t *elm = &td->elements[edx];
        const void *memb_ptr;

        if(elm->flags & ATF_POINTER) {
            memb_ptr =
                *(const void *const *)((const char *)sptr + elm->memb_offset);
            if(!memb_ptr) {
                assert(tmp_def_val == 0);
                if(elm->default_value_set) {
                    if(SEQUENCE_fill_default(td, sptr, elm, &tmp_def_val)) {
                        /* it may have failed with the value half built */
                        if(tmp_def_val)
                            ASN_STRUCT_FREE(*elm->type, tmp_def_val);
                        ASN__ENCODE_FAILED;
                    } else if(!tmp_def_val) {
                        continue; /* the DEFAULT is of another type */
                    } else {
                        memb_ptr = tmp_def_val;
                        tmp_def_val_td = elm->type;
                    }
                } else if(IS_GROUP(elm) && xcan) {
                    /* Absent group: the defaults of its components */
                } else if(elm->optional) {
                    continue;
                } else {
                    /* Mandatory element is missing */
                    ASN__ENCODE_FAILED;
                }
            }
        } else {
            memb_ptr = (const void *)((const char *)sptr + elm->memb_offset);
        }

		if(IS_GROUP(elm)) {
			/* The components of the [[ ]] group, at this level */
			void *copy;
			const void *memb =
				SEQUENCE_ENCODED(elm, memb_ptr, sptr, &copy);
			if(memb_ptr && !memb) ASN__ENCODE_FAILED;
			tmper = SEQUENCE_group_encode_xer(elm, memb, sptr, ilevel, flags,
											  cb, app_key);
			if(copy) FREEMEM(copy);
			if(tmper.encoded == -1) return tmper;
			er.encoded += tmper.encoded;
			continue;
		}

        if(!xcan) ASN__TEXT_INDENT(1, ilevel);

        /* Print the member itself */
        {
            void *copy;
            const void *memb =
                SEQUENCE_ENCODED(elm, memb_ptr, sptr, &copy);
            if(memb) {
                tmper = xer_encode_element(td, sptr, elm->name, elm->type,
                                           memb, ilevel + 1, flags, cb,
                                           app_key);
            } else {
                tmper.encoded = -1;
                tmper.failed_type = elm->type;
            }
            if(copy) FREEMEM(copy);
        }
        if(tmp_def_val) {
            ASN_STRUCT_FREE(*tmp_def_val_td, tmp_def_val);
            tmp_def_val = 0;
            /* the failure may point into the temporary DEFAULT value */
            if(tmper.encoded == -1) ASN__ENCODE_FAILED;
        }
        if(tmper.encoded == -1) return tmper;
        er.encoded += tmper.encoded;
    }

    ASN__ENCODED_OK(er);
cb_failed:
    if(tmp_def_val) ASN_STRUCT_FREE(*tmp_def_val_td, tmp_def_val);
    ASN__ENCODE_FAILED;
}

int
SEQUENCE_print(const asn_TYPE_descriptor_t *td, const void *sptr, int ilevel,
               asn_app_consume_bytes_f *cb, void *app_key) {
    size_t edx;
	int ret;

	if(!sptr) return (cb("<absent>", 8, app_key) < 0) ? -1 : 0;

	/* Dump preamble */
	if(cb(td->name, strlen(td->name), app_key) < 0
	|| cb(" ::= {", 6, app_key) < 0)
		return -1;

	for(edx = 0; edx < td->elements_count; edx++) {
		asn_TYPE_member_t *elm = &td->elements[edx];
		const void *memb_ptr;

		if(elm->flags & ATF_POINTER) {
			memb_ptr = *(const void * const *)((const char *)sptr + elm->memb_offset);
			if(!memb_ptr) {
				if(elm->optional) continue;
				/* Print <absent> line */
				/* Fall through */
			}
		} else {
			memb_ptr = (const void *)((const char *)sptr + elm->memb_offset);
		}

		/* Indentation */
		_i_INDENT(1);

		/* Print the member's name and stuff */
		if(cb(elm->name, strlen(elm->name), app_key) < 0
		|| cb(": ", 2, app_key) < 0)
			return -1;

		/* Print the member itself */
		ret = elm->type->op->print_struct(elm->type, memb_ptr, ilevel + 1,
			cb, app_key);
		if(ret) return ret;
	}

	ilevel--;
	_i_INDENT(1);

	return (cb("}", 1, app_key) < 0) ? -1 : 0;
}

void
SEQUENCE_free(const asn_TYPE_descriptor_t *td, void *sptr,
              enum asn_struct_free_method method) {
    size_t edx;
    const asn_SEQUENCE_specifics_t *specs =
        (const asn_SEQUENCE_specifics_t *)td->specifics;
    asn_struct_ctx_t *ctx; /* Decoder context */

	if(!td || !sptr)
		return;

	ASN_DEBUG("Freeing %s as SEQUENCE", td->name);

	for(edx = 0; edx < td->elements_count; edx++) {
		asn_TYPE_member_t *elm = &td->elements[edx];
		void *memb_ptr;
		if(elm->flags & ATF_POINTER) {
			memb_ptr = *(void **)((char *)sptr + elm->memb_offset);
			if(memb_ptr)
				ASN_STRUCT_FREE(*elm->type, memb_ptr);
		} else {
			memb_ptr = (void *)((char *)sptr + elm->memb_offset);
			ASN_STRUCT_FREE_CONTENTS_ONLY(*elm->type, memb_ptr);
		}
	}

	/* Clean parsing context */
	ctx = (asn_struct_ctx_t *)((char *)sptr + specs->ctx_offset);
	FREEMEM(ctx->ptr);

    switch(method) {
    case ASFM_FREE_EVERYTHING:
        FREEMEM(sptr);
        break;
    case ASFM_FREE_UNDERLYING:
        break;
    case ASFM_FREE_UNDERLYING_AND_RESET:
        memset(
            sptr, 0,
            ((const asn_SEQUENCE_specifics_t *)(td->specifics))->struct_size);
        break;
    }
}

/*
 * A member constrained by a component relation ({Set}{@id}). An Open Type
 * must hold the alternative the id selects. Any other member: its value must
 * be the value of the same field in the row the referenced component selects (X.682 10.19, 10.20). A key that no row has
 * (an extensible set) or a row without the value cannot be checked: accepted.
 */
int
SEQUENCE_check_relation(const asn_TYPE_descriptor_t *td, const void *sptr,
                        const asn_TYPE_member_t *elm, const void *memb_ptr,
                        asn_app_constraint_failed_f *ctfailcb, void *app_key) {
    asn_type_selector_result_t selected;
    const asn_TYPE_descriptor_t *vtd;

    if(OPEN_TYPE_check_tables(td, sptr, elm, memb_ptr, ctfailcb, app_key))
        return -1;
    if(!elm->type_selector)
        return 0;
    selected = elm->type_selector(td, sptr);
    if(selected.id_absent) {
        /* The member is present (the caller skips an absent one, X.682
         * 10.17), a referenced component is not (X.682 10.18). */
        ASN__CTFAIL(app_key, td, sptr,
            "%s: component relation constraint failed, %s is present and "
            "the component it refers to is absent (%s:%d)",
            td->name, *elm->name ? elm->name : "an element", __FILE__,
            __LINE__);
        return -1;
    }
    if(selected.value_cmp == asn_no_permitted_value) {
        ASN__CTFAIL(app_key, td, sptr,
            "%s: component relation constraint failed, %s is present and the "
            "object set permits no value of it for the referenced components "
            "(%s:%d)",
            td->name, *elm->name ? elm->name : "an element", __FILE__,
            __LINE__);
        return -1;
    }
    if(elm->flags & ATF_OPEN_TYPE) {
        /*
         * An Open Type: the alternative present must be the one the id
         * selects, as the decoders select it. An id that selects nothing
         * cannot be compared: a closed set refuses it at the id member
         * (the key check, X.682 10.6), an extensible set allows it
         * (X.681 14.10); with -fopen-type-unknown such an id of an
         * extensible set selects the unknown alternative, which is compared.
         */
#ifdef ASN1CGO_OPEN_KEY_STRICT
        /* The Go runtime cannot decode such a value: refused (X.681 12.9
         * only allows generating it) */
        if(!selected.presence_index && !CHOICE_has_unknown(elm->type)) {
            ASN__CTFAIL(app_key, td, sptr,
                "%s: unknown IE id, no row of the object set gives the type "
                "of %s (%s:%d)", td->name, elm->name, __FILE__, __LINE__);
            return -1;
        }
#endif
        if(selected.value_cmp == asn_xer_value_differs
           && selected.presence_index
                  == CHOICE_variant_get_presence(elm->type, memb_ptr)) {
            const asn_TYPE_descriptor_t *atd = 0;
            const void *value = asn_open_type_value(elm, memb_ptr, selected, &atd);
            if(value && asn_xer_value_differs(atd, value, selected.value_sptr)) {
                ASN__CTFAIL(app_key, td, sptr,
                    "%s: component relation constraint failed, %s is not the value "
                    "of the object selected by the referenced component (%s:%d)",
                    td->name, *elm->name ? elm->name : "an element", __FILE__,
                    __LINE__);
                return -1;
            }
        }
#ifndef ASN1CGO_OPEN_KEY_STRICT
        /* E.2 permits another type too; the Go runtime could not decode it */
        if(selected.value_cmp == asn_any_permitted_value) return 0;
#endif
        if(!selected.presence_index
           || OPEN_TYPE_row_selected(
                  td, sptr, elm, selected,
                  CHOICE_variant_get_presence(elm->type, memb_ptr)))
            return 0;
        ASN__CTFAIL(app_key, td, sptr,
            "%s: open type constraint failed, %s is not the alternative "
            "the referenced component selects (%s:%d)",
            td->name, elm->name, __FILE__, __LINE__);
        return -1;
    }
    vtd = selected.type_descriptor;
    if(!vtd || !selected.value_sptr)
        return 0;
    if(selected.value_cmp) {
        if(selected.value_cmp(vtd, memb_ptr, selected.value_sptr) == 0)
            return 0;
    } else if(!vtd->op->compare_struct) {
        return 0;
    } else if(vtd->op->compare_struct(vtd, memb_ptr, selected.value_sptr) == 0) {
        return 0;
    }
    ASN__CTFAIL(app_key, td, sptr,
        "%s: component relation constraint failed, %s is not the value of the "
        "object selected by the referenced component (%s:%d)",
        td->name, *elm->name ? elm->name : "an element", __FILE__, __LINE__);
    return -1;
}

int
SEQUENCE_constraint(const asn_TYPE_descriptor_t *td, const void *sptr,
                    asn_app_constraint_failed_f *ctfailcb, void *app_key) {
    size_t edx;

	if(!sptr) {
		ASN__CTFAIL(app_key, td, sptr,
			"%s: value not given (%s:%d)",
			td->name, __FILE__, __LINE__);
		return -1;
	}

	/*
	 * Iterate over structure members and check their validity.
	 */
	for(edx = 0; edx < td->elements_count; edx++) {
		asn_TYPE_member_t *elm = &td->elements[edx];
		const void *memb_ptr;
		asn_constr_check_f *constr;
		int ret;

		if(elm->flags & ATF_POINTER) {
			memb_ptr = *(const void * const *)((const char *)sptr + elm->memb_offset);
			if(!memb_ptr) {
				if(elm->optional)
					continue;
				ASN__CTFAIL(app_key, td, sptr,
				"%s: mandatory element %s absent (%s:%d)",
				td->name, elm->name, __FILE__, __LINE__);
				return -1;
			}
		} else {
			memb_ptr = (const void *)((const char *)sptr + elm->memb_offset);
		}

		constr = elm->encoding_constraints.general_constraints;
		if(!constr)
			constr = elm->type->encoding_constraints.general_constraints;

		/* The type selector of a component of a [[ ]] group may need the
		 * holder: check a shallow copy of the group that has it (the
		 * value being checked is never written). */
		if(IS_GROUP(elm) && SEQUENCE_group_needs_outer(elm)) {
			void *gcopy = SEQUENCE_group_with_outer(elm, memb_ptr, sptr);
			if(!gcopy) return -1;
			ret = constr ? constr(elm->type, gcopy, ctfailcb, app_key) : 0;
			FREEMEM(gcopy);
		} else if(elm->flags & ATF_OUTER_REF) {
			/* A SET OF whose elements are typed by a component of this
			 * SEQUENCE: check a shallow copy that has this SEQUENCE. */
			void *ccopy = SEQUENCE_outer_ref_copy(elm, memb_ptr, sptr);
			if(!ccopy) return -1;
			ret = constr ? constr(elm->type, ccopy, ctfailcb, app_key) : 0;
			FREEMEM(ccopy);
		} else {
			ret = constr ? constr(elm->type, memb_ptr, ctfailcb, app_key) : 0;
		}
		if(ret) return ret;

		ret = SEQUENCE_check_relation(td, sptr, elm, memb_ptr, ctfailcb,
		                              app_key);
		if(ret) return ret;
	}

	return 0;
}

#ifndef ASN_DISABLE_PER_SUPPORT

/*
 * An open type that is an extension addition is encoded as the value of an
 * open type field (X.691 19.9, X.696 16.5.1) whose value is itself an open
 * type field (X.691 11.2): two length determinants. The decoders take the
 * outer one with uper_open_type_get() or aper_open_type_get() and a
 * descriptor of this kind, whose decoder reads the inner one and chooses
 * the type with the identifier, which is decoded by then.
 */
typedef struct {
	const asn_TYPE_descriptor_t *td;	/* The SEQUENCE */
	void *st;				/* Its structure */
	asn_TYPE_member_t *elm;			/* The open type member */
} SEQUENCE__ext_open_t;

/* An open type member set aside, to decode after the other members. */
typedef struct {
	size_t edx;
	int ext;		/* An extension addition (two lengths), or 2: a [[ ]] group
				 * with a component typed by one outside it, or 3: a
				 * member with ATF_OUTER_LATE, to decode again, or 4: an
				 * extension addition with ATF_OUTER_LATE */
	asn_per_data_t pd;	/* Positioned at the open type or the group */
} SEQUENCE__per_open_t;

static asn_dec_rval_t
SEQUENCE__ext_open_uper(const asn_codec_ctx_t *opt_codec_ctx,
                        const asn_TYPE_descriptor_t *std,
                        const asn_per_constraints_t *constraints, void **sptr,
                        asn_per_data_t *pd) {
	SEQUENCE__ext_open_t *c = (SEQUENCE__ext_open_t *)*sptr;
	(void)std;
	(void)constraints;
	return OPEN_TYPE_uper_get(opt_codec_ctx, c->td, c->st, c->elm, pd);
}

static asn_dec_rval_t
SEQUENCE__ext_open_aper(const asn_codec_ctx_t *opt_codec_ctx,
                        const asn_TYPE_descriptor_t *std,
                        const asn_per_constraints_t *constraints, void **sptr,
                        asn_per_data_t *pd) {
	SEQUENCE__ext_open_t *c = (SEQUENCE__ext_open_t *)*sptr;
	(void)std;
	(void)constraints;
	return OPEN_TYPE_aper_get(opt_codec_ctx, c->td, c->st, c->elm, pd);
}

/* Decode the extension addition elm, an open type, from pd (at its outer
 * length determinant). */
static asn_dec_rval_t
SEQUENCE__ext_open_get_per(const asn_codec_ctx_t *opt_codec_ctx,
                           const asn_TYPE_descriptor_t *td, void *st,
                           asn_TYPE_member_t *elm, asn_per_data_t *pd,
                           int aper) {
	asn_TYPE_descriptor_t std;
	asn_TYPE_operation_t sop;
	SEQUENCE__ext_open_t c;
	void *cp = &c;

	memset(&std, 0, sizeof(std));
	memset(&sop, 0, sizeof(sop));
	std.name = td->name;
	std.xml_tag = td->xml_tag;
	std.op = &sop;
	sop.uper_decoder = SEQUENCE__ext_open_uper;
	sop.aper_decoder = SEQUENCE__ext_open_aper;
	c.td = td;
	c.st = st;
	c.elm = elm;
	return aper ? aper_open_type_get(opt_codec_ctx, &std, 0, &cp, pd)
	            : uper_open_type_get(opt_codec_ctx, &std, 0, &cp, pd);
}

/* Decode the open type members set aside, now that all the others are in. */
static asn_dec_rval_t
SEQUENCE__decode_pending(const asn_codec_ctx_t *opt_codec_ctx,
                         const asn_TYPE_descriptor_t *td, void *st,
                         SEQUENCE__per_open_t *pend, size_t npend, int aper) {
	asn_dec_rval_t rv;
	size_t i;

	rv.consumed = 0;
	rv.code = RC_OK;
	/* The groups first: they may hold the identifier of an open type. */
	for(i = 0; i < npend; i++) {
		asn_TYPE_member_t *elm = &td->elements[pend[i].edx];
		asn_per_data_t opd = pend[i].pd;
		void *gptr;
		void **gptr2;
		if(pend[i].ext != 2) continue;
		/* A group that may need an identifier of a group that follows it
		 * (ATF_OUTER_LATE) skips its open types the first time. */
		gptr = SEQUENCE_group_struct_first(elm, st);
		if(!gptr) {
			rv.code = RC_FAIL;
			return rv;
		}
		gptr2 = (elm->flags & ATF_POINTER)
		            ? (void **)((char *)st + elm->memb_offset)
		            : &gptr;
		rv = aper ? aper_open_type_get(opt_codec_ctx, elm->type,
		                elm->encoding_constraints.per_constraints, gptr2, &opd)
		          : uper_open_type_get(opt_codec_ctx, elm->type,
		                elm->encoding_constraints.per_constraints, gptr2, &opd);
		if(rv.code != RC_OK) return rv;
	}
	/* The groups that skipped their open types, again, now that the
	 * identifiers of all the groups are in (X.682 10.10). */
	for(i = 0; i < npend; i++) {
		asn_TYPE_member_t *elm = &td->elements[pend[i].edx];
		asn_per_data_t opd = pend[i].pd;
		void *gptr;
		void *tmp;
		void **gptr2;
		if(pend[i].ext != 2 || !(elm->flags & ATF_OUTER_LATE)) continue;
		SEQUENCE_late_reset(elm, st, &tmp);
		gptr = SEQUENCE_group_struct(elm, st);
		if(!gptr) {
			rv.code = RC_FAIL;
			return rv;
		}
		gptr2 = (elm->flags & ATF_POINTER)
		            ? (void **)((char *)st + elm->memb_offset)
		            : &gptr;
		rv = aper ? aper_open_type_get(opt_codec_ctx, elm->type,
		                elm->encoding_constraints.per_constraints, gptr2, &opd)
		          : uper_open_type_get(opt_codec_ctx, elm->type,
		                elm->encoding_constraints.per_constraints, gptr2, &opd);
		if(rv.code != RC_OK) return rv;
	}
	/* The members that hold open types selected by a member that came after
	 * them, now that the ids are in. */
	for(i = 0; i < npend; i++) {
		asn_TYPE_member_t *elm = &td->elements[pend[i].edx];
		asn_per_data_t opd = pend[i].pd;
		void *tmp;
		void **mp2;
		if(pend[i].ext != 3 && pend[i].ext != 4) continue;
		mp2 = SEQUENCE_late_reset(elm, st, &tmp);
		if(SEQUENCE_outer_ref_set(elm, mp2, st)) {
			rv.code = RC_FAIL;
			return rv;
		}
		/* 4: an extension addition, wrapped as an open type */
		if(pend[i].ext == 4)
			rv = aper ? aper_open_type_get(opt_codec_ctx, elm->type,
			                elm->encoding_constraints.per_constraints, mp2, &opd)
			          : uper_open_type_get(opt_codec_ctx, elm->type,
			                elm->encoding_constraints.per_constraints, mp2, &opd);
		else
			rv = aper ? elm->type->op->aper_decoder(opt_codec_ctx, elm->type,
			                elm->encoding_constraints.per_constraints, mp2, &opd)
			          : elm->type->op->uper_decoder(opt_codec_ctx, elm->type,
			                elm->encoding_constraints.per_constraints, mp2, &opd);
		if(rv.code != RC_OK) return rv;
	}
	for(i = 0; i < npend; i++) {
		asn_TYPE_member_t *elm = &td->elements[pend[i].edx];
		asn_per_data_t opd = pend[i].pd;
		if(pend[i].ext == 2 || pend[i].ext == 3 || pend[i].ext == 4) continue;
		rv = pend[i].ext
		         ? SEQUENCE__ext_open_get_per(opt_codec_ctx, td, st, elm,
		                                      &opd, aper)
		         : (aper ? OPEN_TYPE_aper_get(opt_codec_ctx, td, st, elm, &opd)
		                 : OPEN_TYPE_uper_get(opt_codec_ctx, td, st, elm, &opd));
		if(rv.code != RC_OK) return rv;
	}
	rv.consumed = 0;
	rv.code = RC_OK;
	return rv;
}

/*
 * The buffers of the PER decoders. SEQUENCE_decode_uper() and
 * SEQUENCE_decode_aper() own them: the functions that do the work allocate
 * them, return at any point and never free them.
 */
typedef struct {
	uint8_t *opres;		/* Presence of optional root members */
	uint8_t *epres;		/* Presence of extension members */
	SEQUENCE__per_open_t *pend;	/* Open type members set aside */
} SEQUENCE__per_work_t;

static asn_dec_rval_t
SEQUENCE__decode_uper(const asn_codec_ctx_t *opt_codec_ctx,
                      const asn_TYPE_descriptor_t *td, void **sptr,
                      asn_per_data_t *pd, SEQUENCE__per_work_t *w) {
    const asn_SEQUENCE_specifics_t *specs = (const asn_SEQUENCE_specifics_t *)td->specifics;
	void *st = *sptr;	/* Target structure. */
	int extpresent;		/* Extension additions are present */
	asn_per_data_t opmd;
	asn_dec_rval_t rv;
	size_t edx;
	size_t npend = 0;

	if(ASN__STACK_OVERFLOW_CHECK(opt_codec_ctx))
		ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_STACK, td, pd);

	if(!st) {
		st = asn__struct_new(sptr, specs->struct_size);
		if(!st) ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
	}

	ASN_DEBUG("Decoding %s as SEQUENCE (UPER)", td->name);

	/* Handle extensions */
	if(specs->first_extension < 0) {
		extpresent = 0;
	} else {
		extpresent = per_get_few_bits(pd, 1);
		if(extpresent < 0) ASN__PER_STARVED(opt_codec_ctx, td, pd);
	}

	/* Prepare a place and read-in the presence bitmap */
	memset(&opmd, 0, sizeof(opmd));
	if(specs->roms_count) {
		w->opres = (uint8_t *)MALLOC(((specs->roms_count + 7) >> 3) + 1);
		if(!w->opres) ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
		/* Get the presence map */
		int rc = per_get_preamble(pd, 0, w->opres, specs->roms_count);
		if(rc == ASN__PER_BAD_NUMBER)
			ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_LENGTH, td, pd);
		if(rc) ASN__PER_STARVED(opt_codec_ctx, td, pd);
		opmd.buffer = w->opres;
		opmd.nbits = specs->roms_count;
		ASN_DEBUG("Read in presence bitmap for %s of %d bits (%x..)",
			td->name, specs->roms_count, *w->opres);
	}

	/*
	 * Get the sequence ROOT elements.
	 */
    for(edx = 0;
        edx < (specs->first_extension < 0 ? td->elements_count
                                          : (size_t)specs->first_extension);
        edx++) {
        asn_TYPE_member_t *elm = &td->elements[edx];
		void *memb_ptr;		/* Pointer to the member */
		void **memb_ptr2;	/* Pointer to that pointer */

		assert(!IN_EXTENSION_GROUP(td, specs, edx));

		/* Fetch the pointer to this member */
		if(elm->flags & ATF_POINTER) {
			memb_ptr2 = (void **)((char *)st + elm->memb_offset);
		} else {
			memb_ptr = (char *)st + elm->memb_offset;
			memb_ptr2 = &memb_ptr;
		}

		/* Deal with optionality */
		if(elm->optional) {
			int present = per_get_few_bits(&opmd, 1);
			ASN_DEBUG("Member %s->%s is optional, p=%d (%d->%d)",
				td->name, elm->name, present,
				(int)opmd.nboff, (int)opmd.nbits);
			if(present == 0) {
				/* This element is not present */
				if(elm->default_value_set
				   && !(elm->flags & ATF_OPEN_TYPE)) {
					/* Fill-in DEFAULT */
					if(elm->default_value_set(memb_ptr2)) {
						ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
					}
					ASN_DEBUG("Filled-in default");
				}
				/* The member is just not present */
				continue;
			}
			/* Fall through */
		}

		/* Fetch the member from the stream */
		ASN_DEBUG("Decoding member \"%s\" in %s", elm->name, td->name);

		if((elm->flags & ATF_OPEN_TYPE) && !pd->refill) {
			/* Set it aside, to decode it after the members its type
			 * depends on (any of them may follow it). */
			if(!w->pend && !(w->pend = (SEQUENCE__per_open_t *)CALLOC(
			                  td->elements_count, sizeof(w->pend[0])))) {
				ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
			}
			w->pend[npend].edx = edx;
			w->pend[npend].ext = 0;
			w->pend[npend].pd = *pd;
			npend++;
			ASN__PER_SKIP_CHECK(uper_open_type_skip(opt_codec_ctx, pd), opt_codec_ctx, td, pd);
			continue;
		}
		if(elm->flags & ATF_OPEN_TYPE) {
			rv = OPEN_TYPE_uper_get(opt_codec_ctx, td, st, elm, pd);
		} else {
			asn_per_data_t late_pd = *pd;
			if(SEQUENCE_outer_ref_set(elm, memb_ptr2, st)) {
				ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
			}
			if(elm->flags & ATF_OUTER_LATE) {
				/* Its open types are skipped, it is decoded again from
				 * here when the members its types depend on are in */
				if(pd->refill
				   || (!w->pend && !(w->pend = (SEQUENCE__per_open_t *)CALLOC(
				                      td->elements_count, sizeof(w->pend[0]))))) {
					ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_OTHER, td, pd);
				}
				SEQUENCE_outer_late_mark(elm, memb_ptr2);
			}
			rv = elm->type->op->uper_decoder(opt_codec_ctx, elm->type,
					elm->encoding_constraints.per_constraints, memb_ptr2, pd);
			if(rv.code == RC_OK && (elm->flags & ATF_OUTER_LATE)) {
				w->pend[npend].edx = edx;
				w->pend[npend].ext = 3;
				w->pend[npend].pd = late_pd;
				npend++;
			}
		}
		if(rv.code != RC_OK) {
			ASN_DEBUG("Failed decode %s in %s",
				elm->name, td->name);
			return rv;
		}
	}

	/*
	 * Deal with extensions.
	 */
	if(extpresent) {
		ssize_t bmlength;
		asn_per_data_t epmd;

		bmlength = per_get_extension_map(pd, 0, &w->epres);
		if(bmlength == ASN__PER_BAD_NUMBER)
			ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_LENGTH, td, pd);
		if(bmlength == ASN__PER_NO_MEMORY) {
			ASN__DIAG_SET(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
			ASN__DECODE_STARVED;
		}
		if(bmlength < 0) {
			ASN__PER_STARVED(opt_codec_ctx, td, pd);
		}

		ASN_DEBUG("Extensions %" ASN_PRI_SSIZE " present in %s", bmlength, td->name);

		memset(&epmd, 0, sizeof(epmd));
		epmd.buffer = w->epres;
		epmd.nbits = bmlength;
		ASN_DEBUG("Read in extensions bitmap for %s of %ld bits (%x..)",
			td->name, (long)bmlength, *w->epres);

	    /* Go over extensions and read them in */
        for(edx = specs->first_extension; edx < td->elements_count; edx++) {
            asn_TYPE_member_t *elm = &td->elements[edx];
            void *memb_ptr;   /* Pointer to the member */
            void **memb_ptr2; /* Pointer to that pointer */
            int present;
            asn_per_data_t late_pd;

            /* Fetch the pointer to this member */
            if(elm->flags & ATF_POINTER) {
                memb_ptr2 = (void **)((char *)st + elm->memb_offset);
            } else {
                memb_ptr = (void *)((char *)st + elm->memb_offset);
                memb_ptr2 = &memb_ptr;
            }

            present = per_get_few_bits(&epmd, 1);
            if(present <= 0) {
                if(present < 0) break; /* No more extensions */
                continue;
            }

            ASN_DEBUG("Decoding member %s in %s %p", elm->name, td->name,
                      *memb_ptr2);
            if(IS_GROUP(elm) && SEQUENCE_group_needs_outer(elm)) {
                /* A component of the group is typed by one outside it
                 * (X.682 10.10): decode the group after the other members
                 * (the identifier may follow it), or now when streaming. */
                if(pd->refill) {
                    if(!SEQUENCE_group_struct(elm, st)) {
                        ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
                    }
                } else {
                    if(!w->pend && !(w->pend = (SEQUENCE__per_open_t *)CALLOC(
                                      td->elements_count, sizeof(w->pend[0])))) {
                        ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
                    }
                    w->pend[npend].edx = edx;
                    w->pend[npend].ext = 2;
                    w->pend[npend].pd = *pd;
                    npend++;
                    ASN__PER_SKIP_CHECK(uper_open_type_skip(opt_codec_ctx, pd), opt_codec_ctx, td, pd);
                    continue;
                }
            }
            if(elm->flags & ATF_OPEN_TYPE) {
                /* Set it aside, to decode it after the members its type
                 * depends on (any of them may follow it). */
                if(pd->refill) {
                    /* Streaming input: decode it now */
                    rv = SEQUENCE__ext_open_get_per(opt_codec_ctx, td, st, elm, pd,
                                                    0);
                    if(rv.code != RC_OK) {
                        return rv;
                    }
                    continue;
                }
                if(!w->pend && !(w->pend = (SEQUENCE__per_open_t *)CALLOC(
                                  td->elements_count, sizeof(w->pend[0])))) {
                    ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
                }
                w->pend[npend].edx = edx;
                w->pend[npend].ext = 1;
                w->pend[npend].pd = *pd;
                npend++;
                ASN__PER_SKIP_CHECK(uper_open_type_skip(opt_codec_ctx, pd), opt_codec_ctx, td, pd);
                continue;
            }
            late_pd = *pd;
            if(SEQUENCE_outer_ref_set(elm, memb_ptr2, st)) {
                ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
            }
            if((elm->flags & ATF_OUTER_LATE) && !IS_GROUP(elm)) {
                /* Its open types are skipped, it is decoded again from
                 * here when the members its types depend on are in */
                if(pd->refill
                   || (!w->pend && !(w->pend = (SEQUENCE__per_open_t *)CALLOC(
                                      td->elements_count, sizeof(w->pend[0]))))) {
                    ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_OTHER, td, pd);
                }
                SEQUENCE_outer_late_mark(elm, memb_ptr2);
            }
            rv = uper_open_type_get(opt_codec_ctx, elm->type,
                                    elm->encoding_constraints.per_constraints,
                                    memb_ptr2, pd);
            if(rv.code != RC_OK) {
                return rv;
            }
            if((elm->flags & ATF_OUTER_LATE) && !IS_GROUP(elm)) {
                w->pend[npend].edx = edx;
                w->pend[npend].ext = 4;
                w->pend[npend].pd = late_pd;
                npend++;
            }
	    }

		/* Skip over overflow extensions which aren't present
		 * in this system's version of the protocol */
		for(;;) {
			ASN_DEBUG("Getting overflow extensions");
			switch(per_get_few_bits(&epmd, 1)) {
			case -1: break;
			case 0: continue;
			default:
				ASN__PER_SKIP_CHECK(uper_open_type_skip(opt_codec_ctx, pd), opt_codec_ctx, td, pd);
                ASN_DEBUG("Skipped overflow extension");
                continue;
			}
			break;
		}

	}

	/*
	 * The open type members, now that all the members they depend on are
	 * in (an identifier may be an extension addition, or come after the
	 * open type).
	 */
	if(npend) {
		rv = SEQUENCE__decode_pending(opt_codec_ctx, td, st, w->pend, npend,
		                              0);
		if(rv.code != RC_OK) return rv;
	}

    if(specs->first_extension >= 0) {
        unsigned i;
        /* Fill DEFAULT members in extensions */
        for(i = specs->roms_count; i < specs->roms_count + specs->aoms_count;
            i++) {
            asn_TYPE_member_t *elm;
            void **memb_ptr2; /* Pointer to member pointer */

            edx = specs->oms[i];
            elm = &td->elements[edx];

            if(!elm->default_value_set || (elm->flags & ATF_OPEN_TYPE))
                continue;

            /* Fetch the pointer to this member */
            if(elm->flags & ATF_POINTER) {
                memb_ptr2 = (void **)((char *)st + elm->memb_offset);
                if(*memb_ptr2) continue;
            } else {
                /*
                 * Extensions are all optionals. A by-value addition can only
                 * be a DEFAULT 0 scalar, and the decoder's struct is
                 * zero-initialised, so the slot already holds the default.
                 */
                continue;
            }

            /* Set default value */
            if(elm->default_value_set(memb_ptr2)) {
                ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
            }
        }
    }

	if(SEQUENCE_FILL_OPEN(td, st))
		ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);

	rv.consumed = 0;
	rv.code = RC_OK;
	return rv;
}

asn_dec_rval_t
SEQUENCE_decode_uper(const asn_codec_ctx_t *opt_codec_ctx,
                     const asn_TYPE_descriptor_t *td,
                     const asn_per_constraints_t *constraints, void **sptr,
                     asn_per_data_t *pd) {
	SEQUENCE__per_work_t w = {0, 0, 0};
	asn_dec_rval_t rv;

	(void)constraints;

	rv = SEQUENCE__decode_uper(opt_codec_ctx, td, sptr, pd, &w);
	FREEMEM(w.opres);
	FREEMEM(w.epres);
	FREEMEM(w.pend);
	return rv;
}

static int
SEQUENCE__handle_extensions(const asn_TYPE_descriptor_t *td, const void *sptr,
                            asn_per_outp_t *po1, asn_per_outp_t *po2, size_t count) {
    const asn_SEQUENCE_specifics_t *specs =
        (const asn_SEQUENCE_specifics_t *)td->specifics;
    int exts_present = 0;
    int exts_count = 0;
    size_t edx;

    if(specs->first_extension < 0) {
        return 0;
    }

    /* Find out which extensions are present */
    for(edx = specs->first_extension; edx < td->elements_count; edx++) {
        asn_TYPE_member_t *elm = &td->elements[edx];
        const void *memb_ptr;         /* Pointer to the member */
        const void *const *memb_ptr2; /* Pointer to that pointer */
        int present;

        /* Fetch the pointer to this member */
        if(elm->flags & ATF_POINTER) {
            memb_ptr2 =
                (const void *const *)((const char *)sptr + elm->memb_offset);
            present = (*memb_ptr2 != 0);
        } else {
            memb_ptr = (const void *)((const char *)sptr + elm->memb_offset);
            memb_ptr2 = &memb_ptr;
			present = 1;
		}

        /* A member equal to its DEFAULT is omitted, as in the root. */
        if(present && SEQUENCE_member_is_default(td, sptr, elm, *memb_ptr2))
            present = 0;

        ASN_DEBUG("checking %s:%s (@%" ASN_PRI_SIZE ") present => %d", elm->name,
                  elm->type->name, edx, present);
        exts_count++;
        exts_present += present;

        /* Encode as presence marker */
        if(po1 && per_put_extension_bit(po1, 0, present, exts_count - 1,
                                        count)) {
            return -1;
        }
		/* Encode as open type field */
		if(po2 && present) {
			void *copy;
			const void *memb =
				SEQUENCE_ENCODED(elm, *memb_ptr2, sptr, &copy);
			int ret = memb ? uper_open_type_put(elm->type,
					elm->encoding_constraints.per_constraints, memb, po2)
						   : -1;
			if(copy) FREEMEM(copy);
			if(ret) return -1;
		}
    }

    return exts_present ? exts_count : 0;
}

asn_enc_rval_t
SEQUENCE_encode_uper(const asn_TYPE_descriptor_t *td,
                     const asn_per_constraints_t *constraints, const void *sptr,
                     asn_per_outp_t *po) {
    const asn_SEQUENCE_specifics_t *specs
		= (const asn_SEQUENCE_specifics_t *)td->specifics;
	asn_enc_rval_t er = {0,0,0};
	int n_extensions;
	size_t edx;
	size_t i;

	(void)constraints;

	if(!sptr)
		ASN__ENCODE_FAILED;

	er.encoded = 0;

	ASN_DEBUG("Encoding %s as SEQUENCE (UPER)", td->name);

	/*
	 * X.691#18.1 Whether structure is extensible
	 * and whether to encode extensions
	 */
    if(specs->first_extension < 0) {
        n_extensions = 0; /* There are no extensions to encode */
    } else {
        n_extensions = SEQUENCE__handle_extensions(td, sptr, 0, 0, 0);
        if(n_extensions < 0) ASN__ENCODE_FAILED;
        if(per_put_few_bits(po, n_extensions ? 1 : 0, 1)) {
            ASN__ENCODE_FAILED;
        }
    }

	/* Encode a presence bitmap */
	for(i = 0; i < specs->roms_count; i++) {
		asn_TYPE_member_t *elm;
		const void *memb_ptr;		/* Pointer to the member */
        const void *const *memb_ptr2; /* Pointer to that pointer */
        int present;

		edx = specs->oms[i];
		elm = &td->elements[edx];

		/* Fetch the pointer to this member */
		if(elm->flags & ATF_POINTER) {
            memb_ptr2 =
                (const void *const *)((const char *)sptr + elm->memb_offset);
            present = (*memb_ptr2 != 0);
		} else {
            memb_ptr = (const void *)((const char *)sptr + elm->memb_offset);
            memb_ptr2 = &memb_ptr;
			present = 1;
		}

		/* Eliminate default values */
        if(present && SEQUENCE_member_is_default(td, sptr, elm, *memb_ptr2))
            present = 0;

		ASN_DEBUG("Element %s %s %s->%s is %s",
			elm->flags & ATF_POINTER ? "ptr" : "inline",
			elm->default_value_cmp ? "def" : "wtv",
			td->name, elm->name, present ? "present" : "absent");
		if(per_put_preamble_bit(po, 0, present, i, specs->roms_count))
			ASN__ENCODE_FAILED;
	}

	/*
	 * Encode the sequence ROOT elements.
	 */
    ASN_DEBUG("first_extension = %d, elements = %d", specs->first_extension,
              td->elements_count);
	for(edx = 0;
		edx < ((specs->first_extension < 0) ? td->elements_count
                                            : (size_t)specs->first_extension);
		edx++) {
		asn_TYPE_member_t *elm = &td->elements[edx];
		const void *memb_ptr;         /* Pointer to the member */
		const void *const *memb_ptr2; /* Pointer to that pointer */

		ASN_DEBUG("About to encode %s", elm->type->name);

		/* Fetch the pointer to this member */
		if(elm->flags & ATF_POINTER) {
            memb_ptr2 =
                (const void *const *)((const char *)sptr + elm->memb_offset);
            if(!*memb_ptr2) {
				ASN_DEBUG("Element %s %" ASN_PRI_SIZE " not present",
					elm->name, edx);
				if(elm->optional)
					continue;
				/* Mandatory element is missing */
				ASN__ENCODE_FAILED;
			}
		} else {
            memb_ptr = (const void *)((const char *)sptr + elm->memb_offset);
            memb_ptr2 = &memb_ptr;
		}

		/* Eliminate default values */
		if(SEQUENCE_IS_DEFAULT(td, sptr, elm, *memb_ptr2))
			continue;

        ASN_DEBUG("Encoding %s->%s:%s", td->name, elm->name, elm->type->name);
        {
            void *copy;
            const void *memb =
                SEQUENCE_ENCODED(elm, *memb_ptr2, sptr, &copy);
            if(!memb) ASN__ENCODE_FAILED;
            er = elm->type->op->uper_encoder(
                elm->type, elm->encoding_constraints.per_constraints, memb, po);
            if(copy) FREEMEM(copy);
        }
        if(er.encoded == -1) return er;
    }

	/* No extensions to encode */
	if(!n_extensions) ASN__ENCODED_OK(er);

	ASN_DEBUG("Length of extensions %d bit-map", n_extensions);
	/* #18.8. Write down the presence bit-map length. */
	if(uper_put_nslength(po, n_extensions))
		ASN__ENCODE_FAILED;

	ASN_DEBUG("Bit-map of %d elements", n_extensions);
	/* #18.7. Encoding the extensions presence bit-map. */
	/* TODO: act upon NOTE in #18.7 for canonical PER */
	if(SEQUENCE__handle_extensions(td, sptr, po, 0, n_extensions) != n_extensions)
		ASN__ENCODE_FAILED;

	ASN_DEBUG("Writing %d extensions", n_extensions);
	/* #18.9. Encode extensions as open type fields. */
	if(SEQUENCE__handle_extensions(td, sptr, 0, po, 0) != n_extensions)
		ASN__ENCODE_FAILED;

	ASN__ENCODED_OK(er);
}

static asn_dec_rval_t
SEQUENCE__decode_aper(const asn_codec_ctx_t *opt_codec_ctx,
                      const asn_TYPE_descriptor_t *td, void **sptr,
                      asn_per_data_t *pd, SEQUENCE__per_work_t *w) {
	const asn_SEQUENCE_specifics_t *specs = (const asn_SEQUENCE_specifics_t *)td->specifics;
	void *st = *sptr;	/* Target structure. */
	int extpresent;		/* Extension additions are present */
	asn_per_data_t opmd;
	asn_dec_rval_t rv;
	size_t edx;
	size_t i;
	size_t npend = 0;

	if(ASN__STACK_OVERFLOW_CHECK(opt_codec_ctx))
		ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_STACK, td, pd);

	if(!st) {
		st = asn__struct_new(sptr, specs->struct_size);
		if(!st) ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
	}

	ASN_DEBUG("Decoding %s as SEQUENCE (APER)", td->name);

	/* Handle extensions */
	if(specs->first_extension < 0) {
		extpresent = 0;
	} else {
		extpresent = per_get_few_bits(pd, 1);
		if(extpresent < 0) ASN__PER_STARVED(opt_codec_ctx, td, pd);
	}

	/* Prepare a place and read-in the presence bitmap */
	memset(&opmd, 0, sizeof(opmd));
	if(specs->roms_count) {
		w->opres = (uint8_t *)MALLOC(((specs->roms_count + 7) >> 3) + 1);
		if(!w->opres) ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
		/* Get the presence map */
		int rc = per_get_preamble(pd, 1, w->opres, specs->roms_count);
		if(rc == ASN__PER_BAD_NUMBER)
			ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_LENGTH, td, pd);
		if(rc) ASN__PER_STARVED(opt_codec_ctx, td, pd);
		opmd.buffer = w->opres;
		opmd.nbits = specs->roms_count;
		ASN_DEBUG("Read in presence bitmap for %s of %d bits (%x..)",
		          td->name, specs->roms_count, *w->opres);
	}

	/*
	 * Get the sequence ROOT elements.
	 */
	for(edx = 0; edx < td->elements_count; edx++) {
		asn_TYPE_member_t *elm = &td->elements[edx];
		void *memb_ptr;		/* Pointer to the member */
		void **memb_ptr2;	/* Pointer to that pointer */
#if 0
		int padding;
#endif

		if(IN_EXTENSION_GROUP(td, specs, edx))
			continue;

		/* Fetch the pointer to this member */
		if(elm->flags & ATF_POINTER) {
			memb_ptr2 = (void **)((char *)st + elm->memb_offset);
		} else {
			memb_ptr = (char *)st + elm->memb_offset;
			memb_ptr2 = &memb_ptr;
		}
#if 0
		/* Get Padding */
		padding = (8 - (pd->moved % 8)) % 8;
		if(padding > 0)
			ASN_DEBUG("For element %s,offset= %ld Padding bits = %d", td->name, pd->moved, padding);
#if 0 /* old way of removing padding */
		per_get_few_bits(pd, padding);
#else /* Experimental fix proposed by @mhanna123 */
		if(edx != (td->elements_count-1))
			per_get_few_bits(pd, padding);
		else {
			if(specs->roms_count && (padding > 0))
				ASN_DEBUG(">>>>> not skipping padding of %d bits for element:%ld out of %d", padding, edx, td->elements_count);
			else
				per_get_few_bits(pd, padding);
		}
#endif /* dealing with padding */
#endif
		/* Deal with optionality */
		if(elm->optional) {
			int present = per_get_few_bits(&opmd, 1);
			ASN_DEBUG("Member %s->%s is optional, p=%d (%d->%d)",
			          td->name, elm->name, present,
			          (int)opmd.nboff, (int)opmd.nbits);
			if(present == 0) {
				/* This element is not present */
				if(elm->default_value_set
				   && !(elm->flags & ATF_OPEN_TYPE)) {
					/* Fill-in DEFAULT */
					if(elm->default_value_set(memb_ptr2)) {
						ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
					}
					ASN_DEBUG("Filled-in default");
				}
				/* The member is just not present */
				continue;
			}
			/* Fall through */
		}

		/* Fetch the member from the stream */
		ASN_DEBUG("Decoding member \"%s\" in %s", elm->name, td->name);

		if((elm->flags & ATF_OPEN_TYPE) && !pd->refill) {
			/* Set it aside, to decode it after the members its type
			 * depends on (any of them may follow it). */
			if(!w->pend && !(w->pend = (SEQUENCE__per_open_t *)CALLOC(
			                  td->elements_count, sizeof(w->pend[0])))) {
				ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
			}
			w->pend[npend].edx = edx;
			w->pend[npend].ext = 0;
			w->pend[npend].pd = *pd;
			npend++;
			ASN__PER_SKIP_CHECK(aper_open_type_skip(opt_codec_ctx, pd), opt_codec_ctx, td, pd);
			continue;
		}
		if(elm->flags & ATF_OPEN_TYPE) {
			rv = OPEN_TYPE_aper_get(opt_codec_ctx, td, st, elm, pd);
		} else {
			asn_per_data_t late_pd = *pd;
			if(SEQUENCE_outer_ref_set(elm, memb_ptr2, st)) {
				ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
			}
			if(elm->flags & ATF_OUTER_LATE) {
				/* Its open types are skipped, it is decoded again from
				 * here when the members its types depend on are in */
				if(pd->refill
				   || (!w->pend && !(w->pend = (SEQUENCE__per_open_t *)CALLOC(
				                      td->elements_count, sizeof(w->pend[0]))))) {
					ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_OTHER, td, pd);
				}
				SEQUENCE_outer_late_mark(elm, memb_ptr2);
			}
			rv = elm->type->op->aper_decoder(opt_codec_ctx, elm->type,
					elm->encoding_constraints.per_constraints, memb_ptr2, pd);
			if(rv.code == RC_OK && (elm->flags & ATF_OUTER_LATE)) {
				w->pend[npend].edx = edx;
				w->pend[npend].ext = 3;
				w->pend[npend].pd = late_pd;
				npend++;
			}
		}
		if(rv.code != RC_OK) {
			ASN_DEBUG("Failed decode %s in %s",
			          elm->name, td->name);
			return rv;
		}
	}

	/*
	 * Deal with extensions.
	 */
	if(extpresent) {
		ssize_t bmlength;
		asn_per_data_t epmd;

		bmlength = per_get_extension_map(pd, 1, &w->epres);
		if(bmlength == ASN__PER_BAD_NUMBER)
			ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_LENGTH, td, pd);
		if(bmlength == ASN__PER_NO_MEMORY) {
			ASN__DIAG_SET(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
			ASN__DECODE_STARVED;
		}
		if(bmlength < 0) {
			ASN__PER_STARVED(opt_codec_ctx, td, pd);
		}

		ASN_DEBUG("Extensions %" ASN_PRI_SSIZE " present in %s", bmlength, td->name);

		memset(&epmd, 0, sizeof(epmd));
		epmd.buffer = w->epres;
		epmd.nbits = bmlength;
		ASN_DEBUG("Read in extensions bitmap for %s of %ld bits (%x..)",
		          td->name, (long)bmlength, *w->epres);

		/* Go over extensions and read them in */
		for(edx = specs->first_extension; edx < td->elements_count; edx++) {
			asn_TYPE_member_t *elm = &td->elements[edx];
			void *memb_ptr;		/* Pointer to the member */
			void **memb_ptr2;	/* Pointer to that pointer */
			int present;
			asn_per_data_t late_pd;

			if(!IN_EXTENSION_GROUP(td, specs, edx)) {
				ASN_DEBUG("%ld is not extension", (long)edx);
				continue;
			}

			/* Fetch the pointer to this member */
			if(elm->flags & ATF_POINTER) {
				memb_ptr2 = (void **)((char *)st + elm->memb_offset);
			} else {
				memb_ptr = (void *)((char *)st + elm->memb_offset);
				memb_ptr2 = &memb_ptr;
			}

			present = per_get_few_bits(&epmd, 1);
			if(present <= 0) {
				if(present < 0) break;	/* No more extensions */
				continue;
			}

			ASN_DEBUG("Decoding member %s in %s %p", elm->name, td->name, *memb_ptr2);
			if(IS_GROUP(elm) && SEQUENCE_group_needs_outer(elm)) {
				/* A component of the group is typed by one outside it
				 * (X.682 10.10): decode the group after the other members
				 * (the identifier may follow it), or now when streaming. */
				if(pd->refill) {
					if(!SEQUENCE_group_struct(elm, st)) {
						ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
					}
				} else {
					if(!w->pend && !(w->pend = (SEQUENCE__per_open_t *)CALLOC(
					                  td->elements_count, sizeof(w->pend[0])))) {
						ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
					}
					w->pend[npend].edx = edx;
					w->pend[npend].ext = 2;
					w->pend[npend].pd = *pd;
					npend++;
					ASN__PER_SKIP_CHECK(aper_open_type_skip(opt_codec_ctx, pd), opt_codec_ctx, td, pd);
					continue;
				}
			}
			if(elm->flags & ATF_OPEN_TYPE) {
				/* Set it aside, to decode it after the members its type
				 * depends on (any of them may follow it). */
				if(pd->refill) {
					/* Streaming input: decode it now */
					rv = SEQUENCE__ext_open_get_per(opt_codec_ctx, td, st, elm, pd,
					                                1);
					if(rv.code != RC_OK) {
						return rv;
					}
					continue;
				}
				if(!w->pend && !(w->pend = (SEQUENCE__per_open_t *)CALLOC(
				                  td->elements_count, sizeof(w->pend[0])))) {
					ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
				}
				w->pend[npend].edx = edx;
				w->pend[npend].ext = 1;
				w->pend[npend].pd = *pd;
				npend++;
				ASN__PER_SKIP_CHECK(aper_open_type_skip(opt_codec_ctx, pd), opt_codec_ctx, td, pd);
				continue;
			}
			late_pd = *pd;
			if(SEQUENCE_outer_ref_set(elm, memb_ptr2, st)) {
				ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
			}
			if((elm->flags & ATF_OUTER_LATE) && !IS_GROUP(elm)) {
				/* Its open types are skipped, it is decoded again from
				 * here when the members its types depend on are in */
				if(pd->refill
				   || (!w->pend && !(w->pend = (SEQUENCE__per_open_t *)CALLOC(
				                      td->elements_count, sizeof(w->pend[0]))))) {
					ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_OTHER, td, pd);
				}
				SEQUENCE_outer_late_mark(elm, memb_ptr2);
			}
			rv = aper_open_type_get(opt_codec_ctx, elm->type,
			                        elm->encoding_constraints.per_constraints, memb_ptr2, pd);
			if(rv.code != RC_OK) {
				return rv;
			}
			if((elm->flags & ATF_OUTER_LATE) && !IS_GROUP(elm)) {
				w->pend[npend].edx = edx;
				w->pend[npend].ext = 4;
				w->pend[npend].pd = late_pd;
				npend++;
			}
		}

		/* Skip over overflow extensions which aren't present
		 * in this system's version of the protocol */
		for(;;) {
			ASN_DEBUG("Getting overflow extensions");
			switch(per_get_few_bits(&epmd, 1)) {
			case -1:
				break;
			case 0:
				continue;
			default:
				ASN__PER_SKIP_CHECK(aper_open_type_skip(opt_codec_ctx, pd), opt_codec_ctx, td, pd);
				ASN_DEBUG("Skipped overflow extension");
				/* Every unknown addition is skipped (X.691 19.9). */
				continue;
			}
			break;
		}

	}

	/*
	 * The open type members, now that all the members they depend on are
	 * in (an identifier may be an extension addition, or come after the
	 * open type).
	 */
	if(npend) {
		rv = SEQUENCE__decode_pending(opt_codec_ctx, td, st, w->pend, npend,
		                              1);
		if(rv.code != RC_OK) return rv;
	}

	/* Fill DEFAULT members in extensions */
	for(i = specs->roms_count; i < specs->roms_count
	        + specs->aoms_count; i++) {
		asn_TYPE_member_t *elm;
		void **memb_ptr2;	/* Pointer to member pointer */

		edx = specs->oms[i];	/* oms[] maps the optional-member index */
		elm = &td->elements[edx];

		if(!elm->default_value_set || (elm->flags & ATF_OPEN_TYPE))
			continue;

		/* Fetch the pointer to this member */
		if(elm->flags & ATF_POINTER) {
			memb_ptr2 = (void **)((char *)st
			                      + elm->memb_offset);
			if(*memb_ptr2) continue;
		} else {
			/*
			 * Extensions are all optionals. A by-value addition can
			 * only be a DEFAULT 0 scalar, and the decoder's struct is
			 * zero-initialised, so the slot already holds the default.
			 */
			continue;
		}

		/* Set default value */
		if(elm->default_value_set(memb_ptr2)) {
			ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
		}
	}

	if(SEQUENCE_FILL_OPEN(td, st))
		ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);

	rv.consumed = 0;
	rv.code = RC_OK;
	return rv;
}

asn_dec_rval_t
SEQUENCE_decode_aper(const asn_codec_ctx_t *opt_codec_ctx,
                     const asn_TYPE_descriptor_t *td,
                     const asn_per_constraints_t *constraints, void **sptr,
                     asn_per_data_t *pd) {
	SEQUENCE__per_work_t w = {0, 0, 0};
	asn_dec_rval_t rv;

	(void)constraints;

	rv = SEQUENCE__decode_aper(opt_codec_ctx, td, sptr, pd, &w);
	FREEMEM(w.opres);
	FREEMEM(w.epres);
	FREEMEM(w.pend);
	return rv;
}

static int
SEQUENCE_handle_extensions_aper(const asn_TYPE_descriptor_t *td,
                                const void *sptr,
                                asn_per_outp_t *po1, asn_per_outp_t *po2, size_t count) {
	const asn_SEQUENCE_specifics_t *specs
	    = (const asn_SEQUENCE_specifics_t *)td->specifics;
	int exts_present = 0;
	int exts_count = 0;
	size_t edx;

	if(specs->first_extension < 0) {
		return 0;
	}

	/* Find out which extensions are present */
	for(edx = specs->first_extension; edx < td->elements_count; edx++) {
		asn_TYPE_member_t *elm = &td->elements[edx];
		const void *memb_ptr;           /* Pointer to the member */
		const void * const *memb_ptr2;  /* Pointer to that pointer */
		int present;

		if(!IN_EXTENSION_GROUP(td, specs, edx)) {
			ASN_DEBUG("%s (@%ld) is not extension", elm->type->name, (long)edx);
			continue;
		}

		/* Fetch the pointer to this member */
		if(elm->flags & ATF_POINTER) {
			memb_ptr2 = (const void * const *)((const char *)sptr + elm->memb_offset);
			present = (*memb_ptr2 != 0);
		} else {
			memb_ptr = (const void *)((const char *)sptr + elm->memb_offset);
			memb_ptr2 = &memb_ptr;
			present = 1;
		}

		/* A member equal to its DEFAULT is omitted, as in the root. */
		if(present && SEQUENCE_member_is_default(td, sptr, elm, *memb_ptr2))
			present = 0;

		ASN_DEBUG("checking %s (@%ld) present => %d",
		          elm->type->name, (long)edx, present);
		exts_count++;
		exts_present += present;

		/* Encode as presence marker */
		if(po1 && per_put_extension_bit(po1, 1, present, exts_count - 1,
		                                count))
			return -1;
		/* Encode as open type field */
		if(po2 && present) {
			void *copy;
			const void *memb =
				SEQUENCE_ENCODED(elm, *memb_ptr2, sptr, &copy);
			int ret = memb ? aper_open_type_put(elm->type,
					elm->encoding_constraints.per_constraints, memb, po2)
						   : -1;
			if(copy) FREEMEM(copy);
			if(ret) return -1;
		}

	}

	return exts_present ? exts_count : 0;
}

asn_enc_rval_t
SEQUENCE_encode_aper(const asn_TYPE_descriptor_t *td,
                     const asn_per_constraints_t *constraints,
                     const void *sptr, asn_per_outp_t *po) {
	const asn_SEQUENCE_specifics_t *specs
	    = (const asn_SEQUENCE_specifics_t *)td->specifics;
	asn_enc_rval_t er = {0,0,0};
	int n_extensions;
	size_t edx;
	size_t i;

	(void)constraints;

	if(!sptr)
		ASN__ENCODE_FAILED;

	er.encoded = 0;

	ASN_DEBUG("Encoding %s as SEQUENCE (APER)", td->name);

	/*
	 * X.691#18.1 Whether structure is extensible
	 * and whether to encode extensions
	 */
	if(specs->first_extension < 0) {
		n_extensions = 0; /* There are no extensions to encode */
	} else {
		n_extensions = SEQUENCE_handle_extensions_aper(td, sptr, 0, 0, 0);
		if(n_extensions < 0) ASN__ENCODE_FAILED;
		if(per_put_few_bits(po, n_extensions ? 1 : 0, 1)) {
			ASN__ENCODE_FAILED;
		}
	}

	/* Encode a presence bitmap */
	for(i = 0; i < specs->roms_count; i++) {
		asn_TYPE_member_t *elm;
		const void *memb_ptr;	 /* Pointer to the member */
		const void * const *memb_ptr2;       /* Pointer to that pointer */
		int present;

		edx = specs->oms[i];
		elm = &td->elements[edx];

		/* Fetch the pointer to this member */
		if(elm->flags & ATF_POINTER) {
			memb_ptr2 = (const void * const *)((const char *)sptr + elm->memb_offset);
			present = (*memb_ptr2 != 0);
		} else {
			memb_ptr = (const void *)((const char *)sptr + elm->memb_offset);
			memb_ptr2 = &memb_ptr;
			present = 1;
		}

		/* Eliminate default values */
		/* Eliminate default values (cmp returns 0 when equal to DEFAULT;
		 * the callback takes the member itself, not its slot) */
		if(present && SEQUENCE_member_is_default(td, sptr, elm, *memb_ptr2))
			present = 0;

		ASN_DEBUG("Element %s %s %s->%s is %s",
		          elm->flags & ATF_POINTER ? "ptr" : "inline",
		          elm->default_value_cmp ? "def" : "wtv",
		          td->name, elm->name, present ? "present" : "absent");
		if(per_put_preamble_bit(po, 1, present, i, specs->roms_count))
			ASN__ENCODE_FAILED;
	}

	/*
	 * Encode the sequence ROOT elements.
	 */
	ASN_DEBUG("first_extension = %d, elements = %d", specs->first_extension,
              td->elements_count);
	for(edx = 0;
		edx < ((specs->first_extension < 0) ? td->elements_count
                                            : (size_t)specs->first_extension);
		edx++) {
		asn_TYPE_member_t *elm = &td->elements[edx];
		const void *memb_ptr;          /* Pointer to the member */
		const void * const *memb_ptr2; /* Pointer to that pointer */

		if(IN_EXTENSION_GROUP(td, specs, edx))
			continue;

		ASN_DEBUG("About to encode %s", elm->type->name);

		/* Fetch the pointer to this member */
		if(elm->flags & ATF_POINTER) {
			memb_ptr2 = (const void * const *)((const char *)sptr + elm->memb_offset);
			if(!*memb_ptr2) {
				ASN_DEBUG("Element %s %ld not present",
				          elm->name, (long)edx);
				if(elm->optional)
					continue;
				/* Mandatory element is missing */
				ASN__ENCODE_FAILED;
			}
		} else {
			memb_ptr = (const void *)((const char *)sptr + elm->memb_offset);
			memb_ptr2 = &memb_ptr;
		}

		/* Eliminate default values */
		if(SEQUENCE_IS_DEFAULT(td, sptr, elm, *memb_ptr2))
			continue;

		ASN_DEBUG("Encoding %s->%s", td->name, elm->name);
		{
			void *copy;
			const void *memb =
				SEQUENCE_ENCODED(elm, *memb_ptr2, sptr, &copy);
			if(!memb) ASN__ENCODE_FAILED;
			er = elm->type->op->aper_encoder(elm->type,
					elm->encoding_constraints.per_constraints, memb, po);
			if(copy) FREEMEM(copy);
		}
		if(er.encoded == -1)
			return er;
	}

	/* No extensions to encode */
	if(!n_extensions) ASN__ENCODED_OK(er);

	ASN_DEBUG("Length of %d bit-map", n_extensions);
	/* #18.8. Write down the presence bit-map length. */
	if(aper_put_nslength(po, n_extensions))
		ASN__ENCODE_FAILED;

	ASN_DEBUG("Bit-map of %d elements", n_extensions);
	/* #18.7. Encoding the extensions presence bit-map. */
	/* TODO: act upon NOTE in #18.7 for canonical PER */
	if(SEQUENCE_handle_extensions_aper(td, sptr, po, 0, n_extensions) != n_extensions)
		ASN__ENCODE_FAILED;

	ASN_DEBUG("Writing %d extensions", n_extensions);
	/* #18.9. Encode extensions as open type fields. */
	if(SEQUENCE_handle_extensions_aper(td, sptr, 0, po, 0) != n_extensions)
		ASN__ENCODE_FAILED;

	ASN__ENCODED_OK(er);
}

#endif  /* ASN_DISABLE_PER_SUPPORT */

/*
 * The order of an absent member against the present value *memb. A member
 * with a DEFAULT has that value when absent (X.680 25.12), so both forms of
 * it compare alike: else the order of the elements of a SET OF, and with it
 * the equality of two SET OFs, depends on the form. A [[ ]] group whose
 * components may all be absent compares as one with all absent (25.13).
 * An absent OPTIONAL member comes first.
 */
int
SEQUENCE_compare_absent(const asn_TYPE_descriptor_t *td, const void *sptr,
                        const asn_TYPE_member_t *elm, const void *memb) {
	void *value = 0;
	int ret = -1;
	size_t i;

	if(SEQUENCE_member_is_default(td, sptr, elm, memb)) return 0;
	if(IS_GROUP(elm)) {
		const asn_SEQUENCE_specifics_t *specs =
			(const asn_SEQUENCE_specifics_t *)elm->type->specifics;
		for(i = 0; i < elm->type->elements_count; i++) {
			const asn_TYPE_member_t *gel = &elm->type->elements[i];
			if(!gel->optional && !gel->default_value_set) return -1;
		}
		value = CALLOC(1, specs->struct_size);
		if(value)
			ret = elm->type->op->compare_struct(elm->type, value, memb);
		FREEMEM(value);
	} else if(elm->default_value_set) {
		if(!elm->default_value_set(&value))
			ret = elm->type->op->compare_struct(elm->type, value, memb);
		ASN_STRUCT_FREE(*elm->type, value);
		/* not the DEFAULT, as found above, where compare_struct does
		 * not tell them apart */
		if(!ret) ret = -1;
	}
	return ret;
}

int
SEQUENCE_compare(const asn_TYPE_descriptor_t *td, const void *aptr,
                 const void *bptr) {
    size_t edx;

	for(edx = 0; edx < td->elements_count; edx++) {
		asn_TYPE_member_t *elm = &td->elements[edx];
		const void *amemb;
		const void *bmemb;
        int ret;

		if(elm->flags & ATF_POINTER) {
            amemb =
                *(const void *const *)((const char *)aptr + elm->memb_offset);
            bmemb =
                *(const void *const *)((const char *)bptr + elm->memb_offset);
            if(!amemb) {
                if(!bmemb) continue;
                ret = SEQUENCE_compare_absent(td, bptr, elm, bmemb);
                if(ret) return ret;
                continue;
            } else if(!bmemb) {
                ret = SEQUENCE_compare_absent(td, aptr, elm, amemb);
                if(ret) return -ret;
                continue;
            }
		} else {
            amemb = (const void *)((const char *)aptr + elm->memb_offset);
            bmemb = (const void *)((const char *)bptr + elm->memb_offset);
		}

        ret = elm->type->op->compare_struct(elm->type, amemb, bmemb);
        if(ret != 0) return ret;
    }

    return 0;
}

static int
SEQUENCE_default_cmp(const asn_TYPE_descriptor_t *td, const void *aptr,
                     const void *bptr) {
    size_t edx;

    for(edx = 0; edx < td->elements_count; edx++) {
        asn_TYPE_member_t *elm = &td->elements[edx];
        const void *amemb;
        const void *bmemb;
        int ret;

        if(elm->flags & ATF_POINTER) {
            amemb =
                *(const void *const *)((const char *)aptr + elm->memb_offset);
            bmemb =
                *(const void *const *)((const char *)bptr + elm->memb_offset);
            if(!amemb) {
                if(!bmemb) continue;
                if(SEQUENCE_member_is_default(td, bptr, elm, bmemb)) {
                    continue;
                }
                return -1;
            } else if(!bmemb) {
                if(SEQUENCE_member_is_default(td, aptr, elm, amemb)) {
                    continue;
                }
                return 1;
            }
        } else {
            amemb = (const void *)((const char *)aptr + elm->memb_offset);
            bmemb = (const void *)((const char *)bptr + elm->memb_offset);
        }

        ret = asn_default_cmp(elm->type, amemb, bmemb);
        if(ret != 0) return ret;
    }

    return 0;
}

/*
 * The BER, DER and XER codecs of a type with trailing roots: they take the
 * members in the textual order (see asn_SEQUENCE_tail_specifics_t).
 */
static asn_dec_rval_t
SEQUENCE_tail_decode_ber(const asn_codec_ctx_t *opt_codec_ctx,
                         const asn_TYPE_descriptor_t *td, void **struct_ptr,
                         const void *ptr, size_t size, int tag_mode) {
	asn_TYPE_descriptor_t copy;
	asn_dec_rval_t rval =
		SEQUENCE__decode_ber(opt_codec_ctx, SEQUENCE__textual(td, &copy),
		                     struct_ptr, ptr, size, tag_mode);
	return SEQUENCE__restart(td, *struct_ptr, rval);
}

/*
 * The DER and XER encoders report the descriptor they were given as
 * failed_type: not the view on the stack of the two functions below, which
 * is gone when they return.
 */
static asn_enc_rval_t
SEQUENCE__tail_encoded(asn_enc_rval_t er, const asn_TYPE_descriptor_t *td,
                       const asn_TYPE_descriptor_t *copy) {
	if(er.failed_type == copy) er.failed_type = td;
	return er;
}

static asn_enc_rval_t
SEQUENCE_tail_encode_der(const asn_TYPE_descriptor_t *td, const void *sptr,
                         int tag_mode, ber_tlv_tag_t tag,
                         asn_app_consume_bytes_f *cb, void *app_key) {
	asn_TYPE_descriptor_t copy;
	asn_enc_rval_t er = SEQUENCE_encode_der(SEQUENCE__textual(td, &copy), sptr,
	                                        tag_mode, tag, cb, app_key);
	return SEQUENCE__tail_encoded(er, td, &copy);
}

static asn_dec_rval_t
SEQUENCE_tail_decode_xer(const asn_codec_ctx_t *opt_codec_ctx,
                         const asn_TYPE_descriptor_t *td, void **struct_ptr,
                         const char *opt_mname, const void *ptr,
                         size_t size) {
	asn_TYPE_descriptor_t copy;
	asn_dec_rval_t rval =
		SEQUENCE__decode_xer(opt_codec_ctx, SEQUENCE__textual(td, &copy),
		                     struct_ptr, opt_mname, ptr, size);
	return SEQUENCE__restart(td, *struct_ptr, rval);
}

static asn_enc_rval_t
SEQUENCE_tail_encode_xer(const asn_TYPE_descriptor_t *td, const void *sptr,
                         int ilevel, enum xer_encoder_flags_e flags,
                         asn_app_consume_bytes_f *cb, void *app_key) {
	asn_TYPE_descriptor_t copy;
	asn_enc_rval_t er = SEQUENCE_encode_xer(SEQUENCE__textual(td, &copy), sptr,
	                                        ilevel, flags, cb, app_key);
	return SEQUENCE__tail_encoded(er, td, &copy);
}

asn_TYPE_operation_t asn_OP_SEQUENCE = {
	SEQUENCE_free,
	SEQUENCE_print,
	SEQUENCE_compare,
	SEQUENCE_decode_ber,
	SEQUENCE_encode_der,
	SEQUENCE_decode_xer,
	SEQUENCE_encode_xer,
#ifdef	ASN_DISABLE_OER_SUPPORT
	0,
	0,
#else
	SEQUENCE_decode_oer,
	SEQUENCE_encode_oer,
#endif  /* ASN_DISABLE_OER_SUPPORT */
#ifdef ASN_DISABLE_PER_SUPPORT
	0,
	0,
	0,
	0,
#else
	SEQUENCE_decode_uper,
	SEQUENCE_encode_uper,
	SEQUENCE_decode_aper,
	SEQUENCE_encode_aper,
#endif /* ASN_DISABLE_PER_SUPPORT */
	SEQUENCE_random_fill,
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	SEQUENCE_decode_jer,
	SEQUENCE_encode_jer,
#else
	0,
	0,
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
	SEQUENCE_default_cmp,
	0,	/* jer_produces_null */
	SEQUENCE_encode_der
};

asn_TYPE_operation_t asn_OP_SEQUENCE_TAIL = {
	SEQUENCE_free,
	SEQUENCE_print,
	SEQUENCE_compare,
	SEQUENCE_tail_decode_ber,
	SEQUENCE_tail_encode_der,
	SEQUENCE_tail_decode_xer,
	SEQUENCE_tail_encode_xer,
#ifdef	ASN_DISABLE_OER_SUPPORT
	0,
	0,
#else
	SEQUENCE_decode_oer,
	SEQUENCE_encode_oer,
#endif  /* ASN_DISABLE_OER_SUPPORT */
#ifdef ASN_DISABLE_PER_SUPPORT
	0,
	0,
	0,
	0,
#else
	SEQUENCE_decode_uper,
	SEQUENCE_encode_uper,
	SEQUENCE_decode_aper,
	SEQUENCE_encode_aper,
#endif /* ASN_DISABLE_PER_SUPPORT */
	SEQUENCE_random_fill,
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	SEQUENCE_decode_jer,
	SEQUENCE_encode_jer,
#else
	0,
	0,
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
	SEQUENCE_default_cmp,
	0,	/* jer_produces_null */
	SEQUENCE_encode_der
};


/*
 * An open type member has no random_fill of its own (its type is selected by
 * the id component it refers to). It is filled after the other members:
 * the selector reads the id they got, and the alternative of the row it
 * selects is filled and made present. Left absent when no row is selected
 * (X.682 9.6, 10.12, 10.18: the value must be of the type the id selects).
 * Returns 1 when filled, 0 when left absent, -1 on failure.
 */
static void
SEQUENCE__open_clear(const asn_TYPE_member_t *elm, void *st) {
    void *base = (char *)st + elm->memb_offset;
    if(elm->flags & ATF_POINTER) {
        void **slot = (void **)base;
        if(*slot) ASN_STRUCT_FREE(*elm->type, *slot);
        *slot = NULL;
    } else {
        ASN_STRUCT_RESET(*elm->type, base);
    }
}

/*
 * Fill the alternative presence of the open type base (a CHOICE struct that
 * is allocated) of the member elm. Returns 1 when filled, 0 when not.
 */
int
SEQUENCE_open_alt_fill(asn_random_fill_ctx_t *ctx, const asn_TYPE_member_t *elm,
                       void *base, unsigned presence, size_t max_length) {
    const asn_TYPE_member_t *alt = &elm->type->elements[presence - 1];
    asn_random_fill_result_t res;
    void *inner;
    void **inner2 = &inner;

    if(!alt->type->op->random_fill) return 0;
    if((max_length == 0 || asn_random_fill_finishing(ctx))
       && !asn_random_fill_open_ok(ctx, elm, presence))
        return 0;
    if(alt->flags & ATF_POINTER)    /* A type that refers to itself */
        inner2 = (void **)((char *)base + alt->memb_offset);
    else
        inner = (char *)base + alt->memb_offset;
    /* the alternative has no constraints of its own: those of its type */
    res = asn_random_fill_component(ctx, alt->type, inner2,
                                    &alt->encoding_constraints, max_length, 1,
                                    0);
    asn_random_fill_absent(ctx);    /* The holder draws another id */
    return res.code == ARFILL_OK
           && CHOICE_variant_set_presence(elm->type, base, presence) == 0;
}

int
SEQUENCE_open_fill(asn_random_fill_ctx_t *ctx,
                    const asn_TYPE_descriptor_t *td, void *st,
                    const asn_TYPE_member_t *elm, size_t max_length) {
    asn_type_selector_result_t sel;
    void *base;

    if(!elm->type_selector) return 0;
    sel = elm->type_selector(td, st);
    if(!sel.presence_index || sel.presence_index > elm->type->elements_count
       || sel.id_absent || sel.late)
        return 0;
    /* the object permits no value: as no row, the id is drawn again */
    if(sel.value_cmp == asn_no_permitted_value)
        return 0;

    if(elm->flags & ATF_POINTER) {
        const asn_CHOICE_specifics_t *cspecs =
            (const asn_CHOICE_specifics_t *)elm->type->specifics;
        void **slot = (void **)((char *)st + elm->memb_offset);
        asn__struct_new(slot, cspecs->struct_size);
        if(!*slot) return -1;
        base = *slot;
    } else {
        base = (char *)st + elm->memb_offset;
    }
    /* The member's constraint may refuse the value, as a type constraint
     * (X.680 51.6) does: the id and the value are drawn again */
    if(SEQUENCE_open_alt_fill(ctx, elm, base, sel.presence_index, max_length)
       && !asn_open_type_set_value(elm, base, sel)
       && (!elm->encoding_constraints.general_constraints
           || !elm->encoding_constraints.general_constraints(elm->type, base,
                                                             0, 0))
       /* a further table may limit the value more (X.682 10.20) */
       && (!OPEN_TYPE_fit_row_value(ctx, td, st, elm, base)
           || (SEQUENCE_open_alt_fill(ctx, elm, base, sel.presence_index,
                                      max_length)
               && !asn_open_type_set_value(elm, base, sel))))
        return 1;
    SEQUENCE__open_clear(elm, st);
    return 0;
}

/*
 * A member typed by a value field with a component relation constraint
 * ({S}{@id}): its value is that of the row the id selects (its ioc_key says
 * the column), so it is filled after the id.
 */
static int
SEQUENCE__fill_rel_value(const asn_TYPE_member_t *elm) {
    return elm->type_selector && !(elm->flags & ATF_OPEN_TYPE)
           && asn_draw_key(elm->encoding_constraints.ioc_key);
}

/*
 * A member that needs the structure holding it while it is filled: an open
 * type, a [[ ]] group whose components are selected by an id outside it,
 * and a member typed by a component outside it (each reads the holder
 * through _asn_outer, as the decoders set it). These are filled after the
 * other members, the ids.
 */
static int
SEQUENCE__fill_deferred(const asn_TYPE_member_t *elm) {
    return (elm->flags & (ATF_OPEN_TYPE | ATF_OUTER_REF))
           || SEQUENCE__fill_rel_value(elm)
           || ((elm->flags & ATF_EXTENSION_GROUP)
               && (elm->flags & ATF_GROUP_OUTER));
}

asn_random_fill_result_t
SEQUENCE_random_fill_component(asn_random_fill_ctx_t *ctx,
                               const asn_TYPE_member_t *elm, void **memb_ptr2,
                               const void *st, size_t max_length,
                               int required) {
    asn_random_fill_holder_t holder;

    holder.prepare = SEQUENCE_outer_ref_set;
    holder.elm = elm;
    holder.st = st;
    return asn_random_fill_component(
        ctx, elm->type, memb_ptr2, &elm->encoding_constraints, max_length,
        required, (elm->flags & ATF_OUTER_REF) ? &holder : 0);
}

/*
 * Whether the member is to get a value although no length is left: when it is
 * mandatory, or when SEQUENCE__fill_leave_out() let it through nevertheless.
 */
static int
SEQUENCE__fill_required(asn_random_fill_ctx_t *ctx, const asn_TYPE_member_t *elm,
                        size_t room) {
    return !elm->optional || !room || asn_random_fill_finishing(ctx);
}

/*
 * Fill a member of the second kind with _asn_outer set to st.
 * Returns 1 when filled, 0 when left absent, -1 on failure.
 */
static int
SEQUENCE__outer_fill(asn_random_fill_ctx_t *ctx, const asn_TYPE_member_t *elm,
                     void *st, size_t max_length) {
    asn_random_fill_result_t res;
    void *memb_ptr;
    void **memb_ptr2;

    if(elm->flags & ATF_EXTENSION_GROUP) {
        void *gptr = SEQUENCE_group_struct(elm, st);
        if(!gptr) return -1;
        if(elm->flags & ATF_POINTER) {
            memb_ptr2 = (void **)((char *)st + elm->memb_offset);
        } else {
            memb_ptr = gptr;
            memb_ptr2 = &memb_ptr;
        }
    } else {
        if(elm->flags & ATF_POINTER) {
            memb_ptr2 = (void **)((char *)st + elm->memb_offset);
        } else {
            memb_ptr = (char *)st + elm->memb_offset;
            memb_ptr2 = &memb_ptr;
        }
    }
    res = SEQUENCE_random_fill_component(
        ctx, elm, memb_ptr2, st, max_length,
        SEQUENCE__fill_required(ctx, elm, max_length));
    if(res.code == ARFILL_OK) return 1;
    SEQUENCE__open_clear(elm, st);
    asn_random_fill_absent(ctx);
    return (res.code == ARFILL_FAILED || !elm->optional) ? -1 : 0;
}

/*
 * Make value the value of the row which sel selects. Where value_sptr is no
 * cell of the column (value_cmp looks for the selected rows itself), try each
 * cell of it. Returns 0 if it is done.
 */
static int
SEQUENCE__set_selected(const asn_TYPE_descriptor_t *td, void *value,
                       const asn_ioc_key_t *key,
                       asn_type_selector_result_t sel) {
    size_t rows, row, first;

    if(!asn_random_fill_cell(td, value, key, sel.value_sptr)) return 0;
    if(!sel.value_cmp || !key || !key->set || !key->set->rows_count) return -1;
    rows = key->set->rows_count;
    first = asn_random_between(0, rows - 1);
    for(row = 0; row < rows; row++) {
        const asn_ioc_cell_t *cell =
            &key->set->rows[(first + row) % rows * key->set->columns_count
                            + key->column];
        if(cell->value_sptr
           && !asn_random_fill_cell(td, value, key, cell->value_sptr)
           && !sel.value_cmp(sel.type_descriptor, value, sel.value_sptr))
            return 0;
    }
    return -1;
}

/*
 * Fill a member typed by a value field with a component relation constraint
 * with the value of the row that the id selects. When no row is selected (an
 * extensible set, a row without a value in the column), no value is required
 * and the plain random value stays.
 * Returns 1 when filled, 0 when left absent or not yet possible (the id is
 * absent), -1 on failure.
 */
static int
SEQUENCE__rel_fill(asn_random_fill_ctx_t *ctx, const asn_TYPE_descriptor_t *td,
                   void *st, const asn_TYPE_member_t *elm, size_t max_length) {
    asn_type_selector_result_t sel;
    asn_random_fill_result_t res;
    void *memb_ptr;
    void **memb_ptr2;

    sel = elm->type_selector(td, st);
    if(sel.id_absent || sel.late) return 0;
    /* a row without the field: absent, or the id is drawn again */
    if(sel.value_cmp == asn_no_permitted_value) return 0;

    if(elm->flags & ATF_POINTER) {
        memb_ptr2 = (void **)((char *)st + elm->memb_offset);
    } else {
        memb_ptr = (char *)st + elm->memb_offset;
        memb_ptr2 = &memb_ptr;
    }
    asn_random_fill_replaced(ctx, sel.type_descriptor && sel.value_sptr);
    res = SEQUENCE_random_fill_component(
        ctx, elm, memb_ptr2, st, max_length,
        SEQUENCE__fill_required(ctx, elm, max_length));
    asn_random_fill_replaced(ctx, 0);
    asn_random_fill_absent(ctx);
    if(res.code == ARFILL_FAILED) return -1;
    if(res.code != ARFILL_OK) return 0;
    if(sel.type_descriptor && sel.value_sptr && *memb_ptr2) {
        if(SEQUENCE__set_selected(elm->type, *memb_ptr2,
                asn_draw_key(elm->encoding_constraints.ioc_key), sel)) {
            /* Not a value that can be set: a plain random value again */
            ASN_STRUCT_RESET(*elm->type, *memb_ptr2);
            res = SEQUENCE_random_fill_component(
                ctx, elm, memb_ptr2, st, max_length,
                SEQUENCE__fill_required(ctx, elm, max_length));
            if(res.code == ARFILL_FAILED) return -1;
            /* One which the constraint refuses: not made, the ids are
             * drawn again (as of a UNIQUE field which another object of
             * the set has, X.681 12.9) */
            if(res.code == ARFILL_OK && sel.value_cmp && *memb_ptr2
               && sel.value_cmp(sel.type_descriptor, *memb_ptr2,
                                sel.value_sptr)) {
                SEQUENCE__open_clear(elm, st);
                return 0;
            }
        }
    }
    return 1;
}

/*
 * Whether a component relation selects what the member may be: its own, or
 * one of its further table constraints. Its holder is then known to it.
 */
int
SEQUENCE_has_selector(const asn_TYPE_member_t *elm) {
    const asn_table_check_t *tc =
        asn_table_checks(elm->encoding_constraints.ioc_key);

    if(elm->type_selector) return 1;
    for(; tc && (tc->selector || tc->allowed); tc++)
        if(tc->selector) return 1;
    return 0;
}

/*
 * Give value, a random value of the alternative or element elm which is a
 * value field with a component relation, the value of the row selected in
 * holder. Returns -1 when the component it refers to is absent, else 0.
 */
int
SEQUENCE_rel_value_set(const asn_TYPE_descriptor_t *td, const void *holder,
                       const asn_TYPE_member_t *elm, void *value) {
    const asn_table_check_t *tc =
        asn_table_checks(elm->encoding_constraints.ioc_key);
    /* a defined type of the field keeps its own column to draw from */
    const asn_ioc_key_t *key = asn_draw_key(elm->encoding_constraints.ioc_key);
    asn_type_selector_f *selector = elm->type_selector;
    asn_type_selector_result_t sel;

    if(!key) key = asn_draw_key(elm->type->encoding_constraints.ioc_key);
    /* the relation may be one of the further constraints */
    for(; !selector && tc && (tc->selector || tc->allowed); tc++) {
        if(tc->allowed) continue;
        selector = tc->selector;
        if(tc->key) key = tc->key;
    }
    if(!selector) return 0;
    sel = selector(td, holder);
    if(sel.id_absent || sel.value_cmp == asn_no_permitted_value) return -1;
    if(sel.value_sptr && value && key
       && SEQUENCE__set_selected(elm->type, value, key, sel)
       && sel.value_cmp
       && sel.value_cmp(sel.type_descriptor, value, sel.value_sptr))
        return -1;    /* the random value is not permitted */
    return 0;
}

/*
 * Whether an OPTIONAL member for which there is no length left is left out.
 */
static int
SEQUENCE__fill_leave_out(asn_random_fill_ctx_t *ctx, size_t room) {
    if(room && !asn_random_fill_finishing(ctx)) return 0;
    return !asn_random_fill_spare(ctx);
}

/*
 * Whether the absence of the extension addition elm ends the version of the
 * value, so that no later addition may be present (X.680 25). One without a
 * DEFAULT and without ATF_OPTIONAL_ADDITION may be mandatory (the code of an
 * older asn1c does not tell it from OPTIONAL). A [[ ]] group ends none when
 * all its components are OPTIONAL or DEFAULT.
 */
static int
SEQUENCE__fill_ends_version(const asn_TYPE_member_t *elm) {
    size_t i;

    if(elm->default_value_set) return 0;
    if(elm->flags & ATF_OPTIONAL_ADDITION) return 0;
    if(!(elm->flags & ATF_EXTENSION_GROUP)) return 1;
    for(i = 0; i < elm->type->elements_count; i++) {
        const asn_TYPE_member_t *gelm = &elm->type->elements[i];
        if(!gelm->optional && !gelm->default_value_set) return 1;
    }
    return 0;
}

/*
 * Whether a component of td, or of a type inside it which looks outside of
 * itself, has several table constraints.
 */
static int
SEQUENCE__has_table_checks(const asn_TYPE_descriptor_t *td, int depth) {
    size_t i;
    for(i = 0; i < td->elements_count; i++) {
        const asn_TYPE_member_t *elm = &td->elements[i];
        if(asn_table_checks(elm->encoding_constraints.ioc_key)) return 1;
        if((elm->flags & (ATF_OUTER_REF | ATF_GROUP_OUTER)) && depth < 8
           && SEQUENCE__has_table_checks(elm->type, depth + 1))
            return 1;
    }
    return 0;
}

/*
 * Whether the value which the row of its set gives a component relation of
 * td, or of a type inside it which looks outside of itself, is in the other
 * tables of that component too (X.682 10.6 b, 10.19). *set is the set of
 * those relations, 0 while none is seen. *unknown is set where the rows do
 * not tell it. all 0: only of what is in every value of td.
 */
static int
SEQUENCE__row_fits(const asn_TYPE_descriptor_t *td, size_t row,
                   const asn_ioc_set_t **set, int *unknown, int all,
                   int depth) {
    int fits = 1;
    size_t i;

    for(i = 0; i < td->elements_count; i++) {
        const asn_TYPE_member_t *elm = &td->elements[i];
        const asn_table_check_t *tc =
            asn_table_checks(elm->encoding_constraints.ioc_key);
        const asn_ioc_key_t *key = 0;
        int relations = 0;

        if(!all && (elm->optional || td->op != &asn_OP_SEQUENCE)) continue;
        if((elm->flags & (ATF_OUTER_REF | ATF_GROUP_OUTER)) && depth < 8
           && !SEQUENCE__row_fits(elm->type, row, set, unknown, all,
                                  depth + 1))
            fits = 0;
        if(!tc) continue;    /* No further tables */
        if(elm->type_selector) {
            relations = 1;
            key = asn_draw_key(elm->encoding_constraints.ioc_key);
        }
        for(; tc->selector || tc->allowed; tc++) {
            if(!tc->selector || tc->allowed) continue;
            relations++;
            key = tc->key;
        }
        if(!relations) continue;
        if(relations > 1 || (elm->flags & ATF_OPEN_TYPE) || !key || !key->set
           || (*set && *set != key->set)) {
            *unknown = 1;
            continue;
        }
        *set = key->set;
        if(row < key->set->rows_count) {
            const asn_ioc_cell_t *cell =
                &key->set->rows[row * key->set->columns_count + key->column];
            asn_constr_check_f *check =
                elm->encoding_constraints.general_constraints
                    ? elm->encoding_constraints.general_constraints
                    : elm->type->encoding_constraints.general_constraints;
            if(cell->cell_kind == aioc__value && cell->value_sptr) {
                if(check(elm->type, cell->value_sptr, 0, 0)) fits = 0;
            } else if(cell->cell_kind == aioc__xer_value && cell->value_sptr
                      && elm->type->op->xer_decoder) {
                void *value = 0;
                asn_dec_rval_t dr = elm->type->op->xer_decoder(
                    &asn_xer_mark_base_ctx, elm->type, &value, "d",
                    cell->value_sptr, strlen((const char *)cell->value_sptr));
                if(dr.code != RC_OK || check(elm->type, value, 0, 0)) fits = 0;
                if(value) ASN_STRUCT_FREE(*elm->type, value);
            } else {
                *unknown = 1;
            }
        }
    }
    return fits;
}

/*
 * One of the rows which fit, each as likely, as a key row (its number plus 1,
 * see asn_random_fill_key_row()); given if that is one. 0: not known. *none
 * is set where no row fits a component which every value of td has.
 */
static size_t
SEQUENCE__fitting_row(const asn_TYPE_descriptor_t *td, size_t given,
                      int *none) {
    const asn_ioc_set_t *set = 0;
    int unknown = 0;
    size_t row, rows, count = 0, pick = 0;

    (void)SEQUENCE__row_fits(td, ~(size_t)0, &set, &unknown, 1, 0);
    if(!set || unknown) return 0;
    rows = set->rows_count;
    if(given && SEQUENCE__row_fits(td, (given - 1) % rows, &set, &unknown,
                                   1, 0))
        return given;
    for(row = 0; row < rows; row++) {
        if(SEQUENCE__row_fits(td, row, &set, &unknown, 1, 0)
           && asn_random_between(1, ++count) == 1)
            pick = row + 1;
    }
    if(!count) {
        for(row = 0; row < rows; row++)
            if(SEQUENCE__row_fits(td, row, &set, &unknown, 0, 0)) break;
        if(row == rows) *none = 1;
    }
    return unknown ? 0 : pick;
}

/*
 * The value of a component whose further component relation selects one
 * value (X.682 10.19) is that value.
 */
static void
SEQUENCE__fill_further_values(const asn_TYPE_descriptor_t *td, void *st) {
    size_t i;
    for(i = 0; i < td->elements_count; i++) {
        const asn_TYPE_member_t *elm = &td->elements[i];
        const asn_table_check_t *tc =
            asn_table_checks(elm->encoding_constraints.ioc_key);
        void *memb_ptr;

        if(!tc) continue;
        memb_ptr = (char *)st + elm->memb_offset;
        if(elm->flags & ATF_POINTER) memb_ptr = *(void **)memb_ptr;
        if(!memb_ptr) continue;
        for(; tc->selector || tc->allowed; tc++) {
            asn_type_selector_result_t sel;
            if(!tc->selector || tc->allowed) continue;
            sel = tc->selector(td, st);
            if(sel.value_sptr)
                (void)SEQUENCE__set_selected(elm->type, memb_ptr, tc->key,
                                             sel);
        }
    }
}

/* The extension additions are the members [first, end). */
static asn_random_fill_result_t
SEQUENCE__fill_members(asn_random_fill_ctx_t *ctx,
                       const asn_TYPE_descriptor_t *td, void *st,
                       size_t max_length, unsigned char *done, size_t first,
                       size_t end) {
    asn_random_fill_result_t result_ok = {ARFILL_OK, 0};
    asn_random_fill_result_t result_failed = {ARFILL_FAILED, 0};
    size_t edx;
    int has_open = 0;
    int has_outer = 0;  /* A relation below refers to a component here */
    size_t fitting = 0; /* A row which fits the relations with other tables */
    int no_row = 0;     /* No row does: there is no value to look for */
    int attempt;
    int attempts = 1;
    size_t ndeferred = 0;
    int checked = SEQUENCE__has_table_checks(td, 0);
    int had_value = 0;
    /* The row the holder took the keys from, which a relation here names */
    size_t given = asn_random_fill_outer_row(ctx);

    for(edx = 0; edx < td->elements_count; edx++)
        if(SEQUENCE__fill_deferred(&td->elements[edx])) {
            has_open = 1;
            ndeferred++;
            if(td->elements[edx].flags & (ATF_OUTER_REF | ATF_GROUP_OUTER))
                has_outer = 1;
        }

    /* With open types, the id is drawn again when it selects no row, or (in
     * the finishing mode) one of a type that does not finish the value */
    if(has_open)
        attempts = (max_length == 0 || asn_random_fill_finishing(ctx)) ? 64
                                                                       : 16;
    /* With several table constraints on a component, the values are drawn
     * until all hold; the last one stays when none does */
    if(checked) attempts = 64;
    /* A value of a relation is that of the row of its ids (X.682 10.19), and
     * only few rows may be in its other tables: the ids are of such a row */
    if(checked) {
        fitting = SEQUENCE__fitting_row(td, given, &no_row);
        if(no_row) attempts = has_open ? 16 : 1;
    }
    for(attempt = 0; attempt < attempts; attempt++) {
        if(attempt && checked && !asn_random_fill_again(ctx))
            return result_failed;
        size_t key_row = 0;
        int complete = 1;
        size_t ndone = 0;
        size_t round;
        size_t cut = end;    /* The additions before it may be filled */

        /* The value of an earlier version: half of the time */
        if(end > first && asn_random_between(0, 1))
            cut = first + (size_t)asn_random_between(0, end - first - 1);

        if(has_open) memset(done, 0, td->elements_count);
        result_ok.length = 0;
        /* Several ids may select one row (X.682 10.7) and independent ones
         * then rarely name one: every other attempt takes them from a row */
        if(given)
            key_row = given;
        else if(has_open)
            key_row = (attempt & 1) || (has_outer && !(attempt & 2))
                          ? (size_t)asn_random_between(1, 1 << 20)
                          : 0;
        /* (Not every time: the ids of other sets may be of other rows) */
        if(fitting && !(attempt & 1)) key_row = fitting;
        for(edx = 0; edx < td->elements_count; edx++) {
            const asn_TYPE_member_t *elm = &td->elements[edx];
            void *memb_ptr;   /* Pointer to the member */
            void **memb_ptr2; /* Pointer to that pointer */
            asn_random_fill_result_t tmpres;

            size_t room;
            int addition = edx >= first && edx < end;

            if(SEQUENCE__fill_deferred(elm)) continue;    /* After the ids */
            /* What an earlier attempt made (a list would get longer) */
            if(attempt) SEQUENCE__open_clear(elm, st);

            if(addition && edx >= cut) continue;
            if(elm->optional
               && !(addition && SEQUENCE__fill_ends_version(elm))
               && asn_random_between(0, 4) == 2) {
                /* Sometimes decide not to fill the optional value */
                continue;
            }
            room = max_length > result_ok.length
                       ? max_length - result_ok.length : 0;
            if(elm->optional && SEQUENCE__fill_leave_out(ctx, room)) continue;

            if(elm->flags & ATF_POINTER) {
                /* Member is a pointer to another structure */
                memb_ptr2 = (void **)((char *)st + elm->memb_offset);
            } else {
                memb_ptr = (char *)st + elm->memb_offset;
                memb_ptr2 = &memb_ptr;
            }

            if(has_open || given || fitting)
                asn_random_fill_key_row(ctx, key_row);
            /* Only what refers outside of itself takes the holder's row */
            asn_random_fill_set_outer_row(ctx, 0);
            /* A mandatory one is not left empty for want of room */
            tmpres = SEQUENCE_random_fill_component(
                ctx, elm, memb_ptr2, st, room,
                SEQUENCE__fill_required(ctx, elm, room));
            switch(tmpres.code) {
            case ARFILL_OK:
                result_ok.length += tmpres.length;
                continue;
            case ARFILL_SKIPPED:
                assert(!(elm->flags & ATF_POINTER) || *memb_ptr2 == NULL);
                if(!elm->optional) return tmpres;    /* td has no value */
                asn_random_fill_absent(ctx);
                continue;
            case ARFILL_FAILED:
                return tmpres;
            }
        }
        if(!has_open) goto check;
        asn_random_fill_key_row(ctx, 0);

        /*
         * The deferred members, in rounds: one that needs an id (its own
         * open type, or a member of its group) that another deferred
         * member holds, a [[ ]] group later in the SEQUENCE, finds it not
         * yet there and is tried again after the others. A round that makes
         * no progress ends them. What is left is absent if OPTIONAL, else
         * the ids are drawn again.
         */
        for(round = 0; round <= ndeferred && ndone < ndeferred; round++) {
            int progress = 0;
            for(edx = 0; edx < td->elements_count; edx++) {
                const asn_TYPE_member_t *elm = &td->elements[edx];
                int r;
                size_t room;
                int addition = edx >= first && edx < end;

                if(!SEQUENCE__fill_deferred(elm) || done[edx]) continue;
                room = max_length > result_ok.length
                           ? max_length - result_ok.length : 0;
                if(round == 0) {
                    SEQUENCE__open_clear(elm, st);    /* Earlier attempt */
                    /* An absent member with a DEFAULT is the DEFAULT, which
                     * the row of the id may not have */
                    if((addition && edx >= cut)
                       || (elm->optional
                           && !(SEQUENCE__fill_rel_value(elm)
                                && elm->default_value_set)
                           && !(addition && SEQUENCE__fill_ends_version(elm))
                           && asn_random_between(0, 4) == 2)) {
                        done[edx] = 1;
                        ndone++;
                        progress = 1;
                        continue;
                    }
                    if(elm->optional && SEQUENCE__fill_leave_out(ctx, room)) {
                        done[edx] = 1;
                        ndone++;
                        progress = 1;
                        continue;
                    }
                }
                if(elm->flags & ATF_OPEN_TYPE) {
                    r = SEQUENCE_open_fill(ctx, td, st, elm, room);
                    if(r < 0) return result_failed;
                } else if(SEQUENCE__fill_rel_value(elm)
                          && !(elm->flags & ATF_OUTER_REF)) {
                    r = SEQUENCE__rel_fill(ctx, td, st, elm, room);
                    if(r < 0) return result_failed;
                } else {
                    /* The keys it holds: of the row of those outside */
                    asn_random_fill_key_row(ctx, key_row);
                    asn_random_fill_set_outer_row(ctx, key_row);
                    r = SEQUENCE__outer_fill(ctx, elm, st, room);
                    asn_random_fill_key_row(ctx, 0);
                    asn_random_fill_set_outer_row(ctx, 0);
                    /* Its own open type selected no row */
                    if(r < 0) r = 0;
                    else if(r == 0) r = 1;    /* skipped: nothing to add */
                }
                if(r) {
                    done[edx] = 1;
                    ndone++;
                    progress = 1;
                }
            }
            if(!progress) break;
        }
        for(edx = 0; edx < td->elements_count; edx++) {
            if(SEQUENCE__fill_deferred(&td->elements[edx]) && !done[edx]) {
                if(td->elements[edx].optional)
                    SEQUENCE__open_clear(&td->elements[edx], st);
                else
                    complete = 0;
            }
        }
    check:
        if(complete) {
            if(!checked) break;
            SEQUENCE__fill_further_values(td, st);
            had_value = 1;
            if(attempt == attempts - 1 || no_row
               || !td->encoding_constraints.general_constraints(td, st, 0, 0)
               || !asn_random_fill_retry(ctx))
                break;
        } else if(had_value && attempt == attempts - 1 && attempts < 192) {
            attempts += 16;    /* not to fail where a value was made */
        }
    }
    if(attempt == attempts) return result_failed;

    /* No room, or no row for an id, may have left an addition out: then
     * the later ones are not filled either */
    for(edx = first; edx < end; edx++) {
        const asn_TYPE_member_t *elm = &td->elements[edx];
        if((elm->flags & ATF_POINTER)
           && !*(void *const *)((const char *)st + elm->memb_offset)
           && SEQUENCE__fill_ends_version(elm))
            break;
    }
    for(edx++; edx < end; edx++)
        SEQUENCE__open_clear(&td->elements[edx], st);
    return result_ok;
}

/*
 * Fill the members of the structure st of td (SEQUENCE or SET); its extension
 * additions are the members [first, end).
 */
asn_random_fill_result_t
SEQUENCE_random_fill_versions(asn_random_fill_ctx_t *ctx,
                              const asn_TYPE_descriptor_t *td, void *st,
                              size_t max_length, size_t first, size_t end) {
    asn_random_fill_result_t res;
    unsigned char *done = (unsigned char *)CALLOC(
        td->elements_count ? td->elements_count : 1, 1);
    asn_random_fill_result_t result_failed = {ARFILL_FAILED, 0};
    if(!done) return result_failed;
    res = SEQUENCE__fill_members(ctx, td, st, max_length, done, first, end);
    FREEMEM(done);
    return res;
}

/* The same for a SEQUENCE: all from its first addition on are additions. */
asn_random_fill_result_t
SEQUENCE_random_fill_members(asn_random_fill_ctx_t *ctx,
                             const asn_TYPE_descriptor_t *td, void *st,
                             size_t max_length) {
    const asn_SEQUENCE_specifics_t *specs =
        (const asn_SEQUENCE_specifics_t *)td->specifics;
    size_t first = specs->first_extension < 0 ? td->elements_count
                                              : (size_t)specs->first_extension;

    return SEQUENCE_random_fill_versions(ctx, td, st, max_length, first,
                                         td->elements_count);
}

asn_random_fill_result_t
SEQUENCE_random_fill(const asn_TYPE_descriptor_t *td, void **sptr,
                   const asn_encoding_constraints_t *constr,
                   size_t max_length) {
    const asn_SEQUENCE_specifics_t *specs =
        (const asn_SEQUENCE_specifics_t *)td->specifics;
    asn_random_fill_result_t result_ok;
    asn_random_fill_result_t result_failed = {ARFILL_FAILED, 0};
    asn_random_fill_result_t result_skipped = {ARFILL_SKIPPED, 0};
    void *st = *sptr;
    asn_random_fill_ctx_t *ctx = asn_random_fill_ctx(constr);

    if(!ctx) return asn_random_fill_start(td, sptr, constr, max_length);
    if(asn_random_fill_enter(ctx, td, ASN_RFILL_SEQUENCE, max_length))
        return result_skipped;

    if(st == NULL) {
        if(asn__struct_new(&st, specs->struct_size) == NULL) {
            asn_random_fill_leave(ctx);
            return result_failed;
        }
    }

    result_ok = SEQUENCE_random_fill_members(ctx, td, st, max_length);
    asn_random_fill_leave(ctx);
    if(result_ok.code != ARFILL_OK) {
        if(st == *sptr) {
            ASN_STRUCT_RESET(*td, st);
        } else {
            ASN_STRUCT_FREE(*td, st);
        }
        return result_ok;
    }

    *sptr = st;

    return result_ok;
}

