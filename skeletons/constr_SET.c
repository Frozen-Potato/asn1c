/*
 * Copyright (c) 2003-2017 Lev Walkin <vlm@lionet.info>.
 * All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <constr_SET.h>
#include <constr_SEQUENCE.h>    /* The [[ ]] group helpers */

#define IS_GROUP(elm) (((elm)->flags & ATF_EXTENSION_GROUP) != 0)
#include <OPEN_TYPE.h>
#include <per_opentype.h>

/*
 * A member governed by an information object class open type
 * (value C.&Value ({S}{@id})) is decoded by the type its table constraint
 * selects, from the value of a sibling member (@id). The members of a SET
 * may follow each other in any order (BER, XER), or the id may come after the
 * open type in the canonical order (PER, OER), so such a member is not
 * decoded when it is met: its encoding is set aside and decoded once all the
 * other members are in.
 */
typedef struct {
	size_t edx;		/* The member */
	const void *ptr;	/* Its encoding (in the input of this call) */
	size_t size;		/* Its length */
	int ext;		/* An extension addition (OER and PER), or 2: a [[ ]]
				 * group with a component typed by one outside it */
	size_t comp;		/* BER, XER: an open type component of the [[ ]]
				 * group edx (its index plus one), else 0 */
	int redo;		/* BER, XER: a member with ATF_OUTER_LATE, to
				 * decode again (ext is 3 in OER and PER, 4 for an
				 * extension addition) */
} SET__open_t;

static int
SET__has_open(const asn_TYPE_descriptor_t *td) {
	size_t edx;
	for(edx = 0; edx < td->elements_count; edx++)
		if((td->elements[edx].flags & (ATF_OPEN_TYPE | ATF_OUTER_LATE))
		   || (IS_GROUP(&td->elements[edx])
		       && (SEQUENCE_group_needs_outer(&td->elements[edx])
		           || SEQUENCE_group_defers_open(&td->elements[edx], 1))))
			return 1;
	return 0;
}

/*
 * A SET with an open type member is decoded from the beginning whenever
 * more data is needed (consumed is 0): the encodings set aside point into
 * the input of one call.
 */
static asn_dec_rval_t
SET__restart(const asn_TYPE_descriptor_t *td, void *st, asn_dec_rval_t rv) {
	if(rv.code == RC_WMORE && st && SET__has_open(td)) {
		SET_free(td, st, ASFM_FREE_UNDERLYING_AND_RESET);
		rv.consumed = 0;
	}
	return rv;
}

/* Check that all the mandatory members are present */
static int _SET_is_populated(const asn_TYPE_descriptor_t *td, const void *st);
static int SET__fill_defaults(const asn_TYPE_descriptor_t *td, void *st);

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
		ptr = ((const char *)ptr) + num;\
		size -= num;			\
		if(ctx->left >= 0)		\
			ctx->left -= num;	\
		consumed_myself += num;		\
	} while(0)

/*
 * Switch to the next phase of parsing.
 */
#undef	NEXT_PHASE
#define	NEXT_PHASE(ctx)	do {			\
		ctx->phase++;			\
		ctx->step = 0;			\
	} while(0)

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

		if(a_value == b_value)
			return 0;
		else if(a_value < b_value)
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
 * The decoder of the SET type.
 */
static asn_dec_rval_t
SET__decode_ber(const asn_codec_ctx_t *opt_codec_ctx,
                const asn_TYPE_descriptor_t *td, void **struct_ptr,
                const void *ptr, size_t size, int tag_mode) {
    /*
	 * Bring closer parts of structure description.
	 */
	const asn_SET_specifics_t *specs = (const asn_SET_specifics_t *)td->specifics;
	const asn_TYPE_member_t *elements = td->elements;

	/*
	 * Parts of the structure being constructed.
	 */
	void *st = *struct_ptr;	/* Target structure. */
	asn_struct_ctx_t *ctx;	/* Decoder context */

	ber_tlv_tag_t tlv_tag;	/* T from TLV */
	asn_dec_rval_t rval;	/* Return code from subparsers */

	ssize_t consumed_myself = 0;	/* Consumed bytes from ptr */
	size_t edx;			/* SET element's index */
	SET__open_t *pend = 0;		/* Open type members set aside */
	size_t npend = 0;
	size_t pdx;

	ASN_DEBUG("Decoding %s as SET", td->name);

	if(ASN__STACK_OVERFLOW_CHECK(opt_codec_ctx))
		ASN__DECODE_FAILED;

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

		ASN_DEBUG("Structure advertised %ld bytes, "
			"buffer contains %ld", (long)ctx->left, (long)size);

		/* Fall through */
	case 1:
		/*
		 * PHASE 1.
		 * From the place where we've left it previously,
		 * try to decode the next member from the list of
		 * this structure's elements.
		 * Note that elements in BER may arrive out of
		 * order, yet DER mandates that they shall arive in the
		 * canonical order of their tags. So, there is a room
		 * for optimization.
		 */
	  for(;; ctx->step = 0) {
		const asn_TYPE_tag2member_t *t2m;
		asn_TYPE_tag2member_t key;
		void *memb_ptr;		/* Pointer to the member */
		void **memb_ptr2;	/* Pointer to that pointer */
		ssize_t tag_len;	/* Length of TLV's T */

		if(ctx->step & 1) {
			edx = ctx->step >> 1;
			goto microphase2;
		}

		/*
		 * MICROPHASE 1: Synchronize decoding.
		 */

		if(ctx->left == 0)
			/*
			 * No more things to decode.
			 * Exit out of here and check whether all mandatory
			 * elements have been received (in the next phase).
			 */
			break;

		/*
		 * Fetch the T from TLV.
		 */
		tag_len = ber_fetch_tag(ptr, LEFT, &tlv_tag);
		switch(tag_len) {
		case 0: if(!SIZE_VIOLATION) RETURN(RC_WMORE);
			/* Fall through */
		case -1: RETURN(RC_FAIL);
		}

		if(ctx->left < 0 && ((const uint8_t *)ptr)[0] == 0) {
			if(LEFT < 2) {
				if(SIZE_VIOLATION)
					RETURN(RC_FAIL);
				else
					RETURN(RC_WMORE);
			} else if(((const uint8_t *)ptr)[1] == 0) {
				/*
				 * Found the terminator of the
				 * indefinite length structure.
				 * Invoke the generic finalization function.
				 */
				goto phase3;
			}
		}

		key.el_tag = tlv_tag;
		/* An empty SET has no tag2el map: bsearch() needs a base. */
		t2m = specs->tag2el_count
			? (const asn_TYPE_tag2member_t *)bsearch(&key,
				specs->tag2el, specs->tag2el_count,
				sizeof(specs->tag2el[0]), _t2e_cmp)
			: 0;
		if(t2m) {
			/*
			 * Found the element corresponding to the tag.
			 */
			edx = t2m->el_no;
			ctx->step = (edx << 1) + 1;
			ASN_DEBUG("Got tag %s (%s), edx %" ASN_PRI_SSIZE "",
				ber_tlv_tag_string(tlv_tag), td->name, edx);
		} else if(specs->extensible == 0) {
			ASN_DEBUG("Unexpected tag %s "
				"in non-extensible SET %s",
				ber_tlv_tag_string(tlv_tag), td->name);
			RETURN(RC_FAIL);
		} else {
			/* Skip this tag */
			ssize_t skip;

			ASN_DEBUG("Skipping unknown tag %s",
				ber_tlv_tag_string(tlv_tag));

			skip = ber_skip_length(opt_codec_ctx,
				BER_TLV_CONSTRUCTED(ptr),
				(const char *)ptr + tag_len, LEFT - tag_len);

			switch(skip) {
			case 0: if(!SIZE_VIOLATION) RETURN(RC_WMORE);
				/* Fall through */
			case -1: RETURN(RC_FAIL);
			}

			ADVANCE(skip + tag_len);
			continue;  /* Try again with the next tag */
		}

		/*
		 * MICROPHASE 2: Invoke the member-specific decoder.
		 */
	microphase2:

		/*
		 * A component of a [[ ]] group (each once; the group is
		 * present with its first one).
		 */
		if(IS_GROUP(&elements[edx])) {
			size_t aside;
			int gredo;
			rval = SEQUENCE_group_decode_ber(opt_codec_ctx,
					&elements[edx], st, ptr, LEFT, 1, &aside, &gredo);
			switch(rval.code) {
			case RC_OK:
				if(aside) {
					/* An open type component: decode it after the rest
					 * (or a component to decode again) */
					if(!pend && !(pend = (SET__open_t *)CALLOC(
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
				ASN_SET_MKPRESENT((char *)st + specs->pres_offset, edx);
				break;
			case RC_WMORE:
				if(!SIZE_VIOLATION) {
					ADVANCE(rval.consumed);
					RETURN(RC_WMORE);
				}
				/* Fall through */
			case RC_FAIL:
				RETURN(RC_FAIL);
			}
			ADVANCE(rval.consumed);
			continue;
		}

		/*
		 * Check for duplications: must not overwrite
		 * already decoded elements.
		 */
		if(ASN_SET_ISPRESENT2((char *)st + specs->pres_offset, edx)) {
			ASN_DEBUG("SET %s: Duplicate element %s (%" ASN_PRI_SSIZE ")",
				td->name, elements[edx].name, edx);
			RETURN(RC_FAIL);
		}
		
		/*
		 * An open type member: set its TLV aside, to decode it
		 * after the member it depends on.
		 */
		if(elements[edx].flags & ATF_OPEN_TYPE) {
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
			if(!pend) {
				pend = (SET__open_t *)CALLOC(SEQUENCE_open_slots(td),
					sizeof(pend[0]));
				if(!pend) RETURN(RC_FAIL);
			}
			pend[npend].edx = edx;
			pend[npend].comp = 0;
			pend[npend].ptr = ptr;
			pend[npend].size = (size_t)(tag_len + skip);
			npend++;
			ASN_SET_MKPRESENT((char *)st + specs->pres_offset, edx);
			ADVANCE(tag_len + skip);
			continue;
		}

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
		if(SEQUENCE_outer_ref_set(&elements[edx], memb_ptr2, st))
			RETURN(RC_FAIL);
		SEQUENCE_outer_late_mark(&elements[edx], memb_ptr2);
		rval = elements[edx].type->op->ber_decoder(opt_codec_ctx,
				elements[edx].type,
				memb_ptr2, ptr, LEFT,
				elements[edx].tag_mode);
		switch(rval.code) {
		case RC_OK:
			ASN_SET_MKPRESENT((char *)st + specs->pres_offset, edx);
			if(elements[edx].flags & ATF_OUTER_LATE) {
				/* Its open types were skipped (the identifier may
				 * come later, in any order): decode it again when
				 * all the members are in */
				if(!pend) {
					pend = (SET__open_t *)CALLOC(SEQUENCE_open_slots(td),
						sizeof(pend[0]));
					if(!pend) RETURN(RC_FAIL);
				}
				pend[npend].edx = edx;
				pend[npend].comp = 0;
				pend[npend].redo = 1;
				pend[npend].ptr = ptr;
				pend[npend].size = rval.consumed;
				npend++;
			}
			break;
		case RC_WMORE: /* More data expected */
			if(!SIZE_VIOLATION) {
				ADVANCE(rval.consumed);
				RETURN(RC_WMORE);
			}
			/* Fall through */
		case RC_FAIL: /* Fatal error */
			RETURN(RC_FAIL);
		} /* switch(rval) */
		
		ADVANCE(rval.consumed);
	  }	/* for(all structure members) */

	phase3:
		ctx->phase = 3;
		/* Fall through */
	case 3:
	case 4:	/* Only 00 is expected */
		ASN_DEBUG("SET %s Leftover: %ld, size = %ld",
			td->name, (long)ctx->left, (long)size);

		/*
		 * Skip everything until the end of the SET.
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

			if(specs->extensible == 0 || ctx->phase == 4) {
				ASN_DEBUG("Unexpected continuation "
					"of a non-extensible type %s "
					"(ptr=%02x)",
					td->name, *(const uint8_t *)ptr);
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
		}

		ctx->phase = 5;
        /* Fall through */
	case 5:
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
		 * Decode the open type members, now that the members
		 * their types depend on are known.
		 */
		for(pdx = 0; pdx < npend; pdx++) {
			if(pend[pdx].redo && pend[pdx].comp)
				rval = SEQUENCE_group_late_redo(opt_codec_ctx,
					&elements[pend[pdx].edx], st, pend[pdx].comp - 1, 0,
					pend[pdx].ptr, pend[pdx].size);
			else if(pend[pdx].redo)
				rval = SEQUENCE_late_redo(opt_codec_ctx,
					&elements[pend[pdx].edx], st, 0, pend[pdx].ptr,
					pend[pdx].size);
			else if(pend[pdx].comp)
				rval = SEQUENCE_group_open_get(opt_codec_ctx,
					&elements[pend[pdx].edx], st, pend[pdx].comp - 1,
					pend[pdx].ptr, pend[pdx].size, 0);
			else
				rval = OPEN_TYPE_ber_get(opt_codec_ctx, td, st,
					&elements[pend[pdx].edx], pend[pdx].ptr,
					pend[pdx].size);
			if(rval.code != RC_OK) RETURN(RC_FAIL);
		}

		/* Check that all mandatory elements are present, also in the
		 * [[ ]] groups (whose components BER decodes one by one). */
		if(!_SET_is_populated(td, st) || !SEQUENCE_groups_complete(td, st))
			RETURN(RC_FAIL);

		/* Fill the DEFAULT of the members that are absent. */
		if(SET__fill_defaults(td, st)) RETURN(RC_FAIL);

		NEXT_PHASE(ctx);
	}
	
	RETURN(RC_OK);
}

asn_dec_rval_t
SET_decode_ber(const asn_codec_ctx_t *opt_codec_ctx,
               const asn_TYPE_descriptor_t *td, void **struct_ptr,
               const void *ptr, size_t size, int tag_mode) {
	asn_dec_rval_t rval = SET__decode_ber(opt_codec_ctx, td, struct_ptr,
		ptr, size, tag_mode);
	return SET__restart(td, *struct_ptr, rval);
}

/*
 * Install the DEFAULT value of every member that is absent after the BER or
 * XER decoder has read the whole SET, as the PER and OER decoders do. Only a
 * member held by a pointer is filled: a by-value member is a DEFAULT 0 scalar
 * and the zero-initialised structure already holds it. The members of a
 * [[ ]] group are not touched.
 */
static int
SET__fill_defaults(const asn_TYPE_descriptor_t *td, void *st) {
	const asn_SET_specifics_t *specs = (const asn_SET_specifics_t *)td->specifics;
	size_t edx;

	for(edx = 0; edx < td->elements_count; edx++) {
		const asn_TYPE_member_t *elm = &td->elements[edx];
		void **memb_ptr2;

		if(!elm->default_value_set || !(elm->flags & ATF_POINTER)
		   || (elm->flags & ATF_OPEN_TYPE)
		   || IS_GROUP(elm))
			continue;
		if(ASN_SET_ISPRESENT2((char *)st + specs->pres_offset, edx))
			continue;
		memb_ptr2 = (void **)((char *)st + elm->memb_offset);
		if(*memb_ptr2) continue;
		if(elm->default_value_set(memb_ptr2)) return -1;
	}
	return SEQUENCE_FILL_OPEN(td, st) ? -1 : 0;
}

static int
_SET_is_populated(const asn_TYPE_descriptor_t *td, const void *st) {
    const asn_SET_specifics_t *specs = (const asn_SET_specifics_t *)td->specifics;
	size_t edx, midx;

	/*
	 * Check that all mandatory elements are present.
	 */
	for(edx = 0, midx = 0; edx < td->elements_count;
		edx += (8 * sizeof(specs->_mandatory_elements[0])), midx++) {
		unsigned int pres, must;

        pres = ((const unsigned int *)((const char *)st
                                       + specs->pres_offset))[midx];
        must = sys_ntohl(specs->_mandatory_elements[midx]);

		if((pres & must) == must) {
			/*
			 * Yes, everything seems to be in place.
			 */
		} else {
			ASN_DEBUG("One or more mandatory elements "
				"of a SET %s %" ASN_PRI_SIZE " (%08x.%08x)=%08x "
				"are not present",
				td->name,
				midx,
				pres,
				must,
				(~(pres & must) & must)
			);
			return 0;
		}
	}

	return 1;
}

/*
 * The DER encoder of the SET type.
 */

/* One component to encode: a member, or a component of a [[ ]] group. */
typedef struct {
	const asn_TYPE_member_t *elm;
	const void *ptr;    /* Its value */
	ber_tlv_tag_t tag;    /* Its outmost tag */
	size_t ord;        /* Its position, to keep the sort stable */
} SET__der_comp_t;

static int
SET__der_comp_cmp(const void *ap, const void *bp) {
	const SET__der_comp_t *a = (const SET__der_comp_t *)ap;
	const SET__der_comp_t *b = (const SET__der_comp_t *)bp;
	int a_class = BER_TAG_CLASS(a->tag);
	int b_class = BER_TAG_CLASS(b->tag);
	ber_tlv_tag_t a_value = BER_TAG_VALUE(a->tag);
	ber_tlv_tag_t b_value = BER_TAG_VALUE(b->tag);

	if(a_class != b_class) return a_class < b_class ? -1 : 1;
	if(a_value != b_value) return a_value < b_value ? -1 : 1;
	return a->ord < b->ord ? -1 : (a->ord > b->ord);
}

/*
 * Collect the components of the structure at sptr of type td to encode
 * (absent and default-valued ones left out, a group's components in place
 * of the group): 0, or -1 when a mandatory one is missing.
 */
/* Keep a copy made by SEQUENCE_OUTER_MEMBER() until the SET is encoded */
static int
SET__der_keep(void ***copies, size_t *ncopies, void *copy) {
	void **p = (void **)REALLOC(*copies, (*ncopies + 1) * sizeof(p[0]));
	if(!p) {
		FREEMEM(copy);
		return -1;
	}
	p[(*ncopies)++] = copy;
	*copies = p;
	return 0;
}

static int
SET__der_collect(const asn_TYPE_descriptor_t *td, const void *sptr,
				 SET__der_comp_t *comps, size_t *n,
				 void ***copies, size_t *ncopies) {
	size_t edx;

	for(edx = 0; edx < td->elements_count; edx++) {
		const asn_TYPE_member_t *elm = &td->elements[edx];
		const void *memb_ptr;

		if(elm->flags & ATF_POINTER) {
			memb_ptr = *(const void *const *)((const char *)sptr
				+ elm->memb_offset);
			if(!memb_ptr) {
				if(elm->optional) continue;
				return -1;    /* Mandatory element missing */
			}
		} else {
			memb_ptr = (const void *)((const char *)sptr
				+ elm->memb_offset);
		}

		/* Eliminate default values */
		if(SEQUENCE_IS_DEFAULT(td, sptr, elm, memb_ptr))
			continue;

		{
			const void *holder_memb = memb_ptr;
			memb_ptr = SEQUENCE_OUTER_MEMBER(elm, holder_memb, sptr);
			if(!memb_ptr) return -1;
			if(memb_ptr != holder_memb
			   && SET__der_keep(copies, ncopies,
					(void *)(uintptr_t)memb_ptr))
				return -1;
			if(IS_GROUP(elm)) {
				if(SET__der_collect(elm->type, memb_ptr, comps, n,
						copies, ncopies))
					return -1;
				continue;
			}
		}

		comps[*n].elm = elm;
		comps[*n].ptr = memb_ptr;
		comps[*n].tag = asn_TYPE_outmost_tag(elm->type, memb_ptr,
			elm->tag_mode, elm->tag);
		comps[*n].ord = *n;
		(*n)++;
	}
	return 0;
}

/* The number of components of td, a group's counted as its own. */
static size_t
SET__der_max_comps(const asn_TYPE_descriptor_t *td) {
	size_t edx, n = 0;
	for(edx = 0; edx < td->elements_count; edx++) {
		if(IS_GROUP(&td->elements[edx]))
			n += SET__der_max_comps(td->elements[edx].type);
		else
			n++;
	}
	return n;
}

/*
 * Encode the n components collected in comps[], which the caller owns.
 */
static asn_enc_rval_t
SET__encode_der_comps(const asn_TYPE_descriptor_t *td, const void *sptr,
                      SET__der_comp_t *comps, size_t n, int tag_mode,
                      ber_tlv_tag_t tag, asn_app_consume_bytes_f *cb,
                      void *app_key) {
	size_t computed_size = 0;
	asn_enc_rval_t er = {0,0,0};
	asn__der_pass_t *pass = ASN__DER_PASS(cb, app_key);
	asn_app_consume_bytes_f *out = ASN__DER_OUTPUT(pass, cb);
	size_t slot = 0; /* the kept length, or where to keep it */
	ssize_t ret;
	size_t i;
	int kept;

	/* the passes with kept lengths visit the components in one order */
	if(pass) qsort(comps, n, sizeof(comps[0]), SET__der_comp_cmp);

	/*
	 * Gather the length of the underlying members sequence.
	 */
	kept = asn__der_length(pass, &slot);
	if(kept < 0) ASN__ENCODE_FAILED;
	if(kept) computed_size = slot;
	if(!kept) {
		for(i = 0; i < n; i++) {
			asn_app_consume_bytes_f *mcb = pass ? cb : 0;
			void *mkey = pass ? app_key : 0;
			asn_enc_rval_t tmper;
			ASN__DER_FOR_MEMBER(comps[i].elm->type, mcb, mkey);
			tmper = comps[i].elm->type->op->der_encoder(
				comps[i].elm->type, comps[i].ptr,
				comps[i].elm->tag_mode, comps[i].elm->tag,
				mcb, mkey);
			if(tmper.encoded == -1) {
				/* sorted here: maybe not the first to fail */
				asn__der_redo(pass);
				return tmper;
			}
			computed_size += tmper.encoded;
		}
		asn__der_keep(pass, slot, computed_size);
	}

	/*
	 * DER puts the components in the canonical order of their tags
	 * (X.690 10.3), those of a [[ ]] group among the others.
	 */
	if(!pass) qsort(comps, n, sizeof(comps[0]), SET__der_comp_cmp);

	/*
	 * Encode the TLV for the sequence itself.
	 */
	ret = der_write_tags(td, computed_size, tag_mode, 1, tag,
		out, app_key);
	if(ret == -1) {
		ASN__ENCODE_FAILED;
	}
	er.encoded = computed_size + ret;

	if(!out) {
		ASN__ENCODED_OK(er);
	}

	/*
	 * Encode all members.
	 */
	for(i = 0; i < n; i++) {
		asn_app_consume_bytes_f *mcb = cb;
		void *mkey = app_key;
		asn_enc_rval_t tmper;
		ASN__DER_FOR_MEMBER(comps[i].elm->type, mcb, mkey);
		tmper = comps[i].elm->type->op->der_encoder(
			comps[i].elm->type, comps[i].ptr, comps[i].elm->tag_mode,
			comps[i].elm->tag, mcb, mkey);
		if(tmper.encoded == -1) {
			return tmper;
		}
		computed_size -= tmper.encoded;
	}

	if(computed_size != 0) {
		/*
		 * Encoded size is not equal to the computed size.
		 */
		ASN__ENCODE_FAILED;
	}

	ASN__ENCODED_OK(er);
}

asn_enc_rval_t
SET_encode_der(const asn_TYPE_descriptor_t *td, const void *sptr, int tag_mode,
			   ber_tlv_tag_t tag, asn_app_consume_bytes_f *cb, void *app_key) {
	asn_enc_rval_t er = {-1, td, sptr};
	SET__der_comp_t *comps;
	size_t n = 0;
	void **copies = 0;	/* seldom any */
	size_t ncopies = 0;

	if(!sptr) ASN__ENCODE_FAILED;

	if(cb && cb != asn__der_pass_cb) {
		asn_enc_rval_t passed = {0,0,0}; /* keeps the loops as they were */
		if(asn__der_two_passes(SET_encode_der, td, sptr, tag_mode, tag, cb,
		                       app_key, &passed))
			return passed;
	}

	comps = (SET__der_comp_t *)CALLOC(SET__der_max_comps(td) + 1,
		sizeof(SET__der_comp_t));
	if(!comps) ASN__ENCODE_FAILED;
	if(SET__der_collect(td, sptr, comps, &n, &copies, &ncopies) == 0) {
		er = SET__encode_der_comps(td, sptr, comps, n, tag_mode, tag, cb,
			app_key);
		/* a failure may point into a temporary copy */
		if(er.encoded == -1 && ncopies) {
			er.failed_type = td;
			er.structure_ptr = sptr;
		}
	}
	while(ncopies) FREEMEM(copies[--ncopies]);
	if(copies) FREEMEM(copies);
	FREEMEM(comps);
	return er;
}

#undef	XER_ADVANCE
#define	XER_ADVANCE(num_bytes)	do {			\
		size_t num = num_bytes;			\
		buf_ptr = ((const char *)buf_ptr) + num;\
		size -= num;				\
		consumed_myself += num;			\
	} while(0)

/*
 * Decode the XER (XML) data.
 */
static asn_dec_rval_t
SET__decode_xer(const asn_codec_ctx_t *opt_codec_ctx,
                const asn_TYPE_descriptor_t *td, void **struct_ptr,
                const char *opt_mname, const void *buf_ptr, size_t size) {
    /*
	 * Bring closer parts of structure description.
	 */
	const asn_SET_specifics_t *specs = (const asn_SET_specifics_t *)td->specifics;
	const asn_TYPE_member_t *elements = td->elements;
	const char *xml_tag = opt_mname ? opt_mname : td->xml_tag;

	/*
	 * ... and parts of the structure being constructed.
	 */
	void *st = *struct_ptr;	/* Target structure. */
	asn_struct_ctx_t *ctx;	/* Decoder context */

	asn_dec_rval_t rval;		/* Return value from a decoder */
	ssize_t consumed_myself = 0;	/* Consumed bytes from ptr */
	size_t edx;			/* Element index */
	SET__open_t *pend = 0;		/* Open type members set aside */
	size_t npend = 0;
	size_t pdx;
	asn_dec_rval_t otrval;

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
		const asn_TYPE_member_t *elm;

		/*
		 * Go inside the inner member of a set.
		 */
		if(ctx->phase == 2 && IS_GROUP(&elements[edx])) {
			/* One component of the [[ ]] group (the group's own
			 * context step: 1 + its index) */
			asn_dec_rval_t tmprval;
			const asn_SEQUENCE_specifics_t *gspecs =
				(const asn_SEQUENCE_specifics_t *)
					elements[edx].type->specifics;
			void *gptr = SEQUENCE_group_struct_first(&elements[edx], st);
			asn_struct_ctx_t *gctx;
			const asn_TYPE_member_t *gelm;
			void *memb_ptr_dontuse;
			void **memb_ptr2;
			if(!gptr) RETURN(RC_FAIL);
			gctx = (asn_struct_ctx_t *)((char *)gptr + gspecs->ctx_offset);
			if(gctx->step <= 0
			   || (size_t)gctx->step > elements[edx].type->elements_count)
				RETURN(RC_FAIL);
			gelm = &elements[edx].type->elements[gctx->step - 1];
			if(gelm->flags & ATF_POINTER) {
				memb_ptr2 = (void **)((char *)gptr + gelm->memb_offset);
			} else {
				memb_ptr_dontuse = (char *)gptr + gelm->memb_offset;
				memb_ptr2 = &memb_ptr_dontuse;
			}
			if(gelm->flags & ATF_OPEN_TYPE) {
				/* An open type of the group: set it aside, to decode it
				 * after the component its type depends on */
				ssize_t span = SEQUENCE_xer_span(buf_ptr, size,
					&ctx->context);
				if(span < 0) RETURN(RC_FAIL);
				if(span == 0) RETURN(RC_WMORE);
				if(!pend && !(pend = (SET__open_t *)CALLOC(
						SEQUENCE_open_slots(td), sizeof(pend[0]))))
					RETURN(RC_FAIL);
				if(npend >= SEQUENCE_open_slots(td))
					RETURN(RC_FAIL);
				pend[npend].edx = edx;
				pend[npend].comp = (size_t)gctx->step;
				pend[npend].ptr = buf_ptr;
				pend[npend].size = (size_t)span;
				npend++;
				XER_ADVANCE(span);
				tmprval.code = RC_OK;
				tmprval.consumed = 0;
			} else {
				if(SEQUENCE_outer_ref_set(gelm, memb_ptr2, gptr))
					RETURN(RC_FAIL);
				SEQUENCE_outer_late_mark(gelm, memb_ptr2);
				tmprval = gelm->type->op->xer_decoder(opt_codec_ctx,
						gelm->type, memb_ptr2, gelm->name,
						buf_ptr, size);
				if(tmprval.code == RC_OK
				   && SEQUENCE_group_redo_comp(&elements[edx],
						(size_t)gctx->step - 1)) {
					/* The group is a link that is decoded twice (the id
					 * may follow it): this component, with its open types
					 * skipped, is decoded again then */
					if(!pend && !(pend = (SET__open_t *)CALLOC(
							SEQUENCE_open_slots(td), sizeof(pend[0]))))
						RETURN(RC_FAIL);
					if(npend >= SEQUENCE_open_slots(td))
						RETURN(RC_FAIL);
					pend[npend].edx = edx;
					pend[npend].comp = (size_t)gctx->step;
					pend[npend].redo = 1;
					pend[npend].ptr = buf_ptr;
					pend[npend].size = tmprval.consumed;
					npend++;
				}
			}
			XER_ADVANCE(tmprval.consumed);
			if(tmprval.code != RC_OK)
				RETURN(tmprval.code);
			SEQUENCE_group_component_done(&elements[edx], gptr,
				(size_t)gctx->step - 1);
			gctx->step = 0;
			ctx->phase = 1;    /* Back to body processing */
			ASN_SET_MKPRESENT((char *)st + specs->pres_offset, edx);
		} else if(ctx->phase == 2) {
			asn_dec_rval_t tmprval;
			void *memb_ptr_dontuse; /* Pointer to the member */
			void **memb_ptr2;	/* Pointer to that pointer */

			if(ASN_SET_ISPRESENT2((char *)st + specs->pres_offset,
					edx)) {
				ASN_DEBUG("SET %s: Duplicate element %s (%" ASN_PRI_SSIZE ")",
				td->name, elements[edx].name, edx);
				RETURN(RC_FAIL);
			}

			elm = &elements[edx];

			if(elm->flags & ATF_POINTER) {
				/* Member is a pointer to another structure */
				memb_ptr2 = (void **)((char *)st + elm->memb_offset);
			} else {
				memb_ptr_dontuse = (char *)st + elm->memb_offset;
				memb_ptr2 = &memb_ptr_dontuse; /* Only use of memb_ptr_dontuse */
			}

			if(elm->flags & ATF_OPEN_TYPE) {
				/* Set it aside, to decode it after the member
				 * its type depends on */
				ssize_t span = SEQUENCE_xer_span(buf_ptr, size,
					&ctx->context);
				if(span < 0) RETURN(RC_FAIL);
				if(span == 0) RETURN(RC_WMORE);
				if(!pend) {
					pend = (SET__open_t *)CALLOC(
						SEQUENCE_open_slots(td),
						sizeof(pend[0]));
					if(!pend) RETURN(RC_FAIL);
				}
				pend[npend].edx = edx;
				pend[npend].comp = 0;
				pend[npend].ptr = buf_ptr;
				pend[npend].size = (size_t)span;
				npend++;
				XER_ADVANCE(span);
			} else {
			/* Invoke the inner type decoder, m.b. multiple times */
			if(SEQUENCE_outer_ref_set(elm, memb_ptr2, st))
				RETURN(RC_FAIL);
			SEQUENCE_outer_late_mark(elm, memb_ptr2);
			tmprval = elm->type->op->xer_decoder(opt_codec_ctx,
					elm->type, memb_ptr2, elm->name,
					buf_ptr, size);
			if(tmprval.code == RC_OK && (elm->flags & ATF_OUTER_LATE)) {
				/* Its open types were skipped (the identifier may
				 * come later, in any order): decode it again when
				 * all the members are in */
				if(!pend) {
					pend = (SET__open_t *)CALLOC(
						SEQUENCE_open_slots(td),
						sizeof(pend[0]));
					if(!pend) RETURN(RC_FAIL);
				}
				pend[npend].edx = edx;
				pend[npend].comp = 0;
				pend[npend].redo = 1;
				pend[npend].ptr = buf_ptr;
				pend[npend].size = tmprval.consumed;
				npend++;
			}
			XER_ADVANCE(tmprval.consumed);
			if(tmprval.code != RC_OK)
				RETURN(tmprval.code);
			}
			ctx->phase = 1;	/* Back to body processing */
			ASN_SET_MKPRESENT((char *)st + specs->pres_offset, edx);
			ASN_DEBUG("XER/SET phase => %d", ctx->phase);
			/* Fall through */
		}

		/*
		 * Get the next part of the XML stream.
		 */
		ch_size = xer_next_token(&ctx->context,
			buf_ptr, size, &ch_type);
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

		tcv = xer_check_tag(buf_ptr, ch_size, xml_tag);
		ASN_DEBUG("XER/SET: tcv = %d, ph=%d", tcv, ctx->phase);

		/* Skip the extensions section */
		if(ctx->phase == 3) {
			switch(xer_skip_unknown(tcv, &ctx->left)) {
			case -1:
				ctx->phase = 4;
				RETURN(RC_FAIL);
			case 1:
				ctx->phase = 1;
				/* Fall through */
			case 0:
				XER_ADVANCE(ch_size);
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
				/* Decode the open type members, now that
				 * the members they depend on are known */
				for(pdx = 0; pdx < npend; pdx++) {
					if(pend[pdx].redo && pend[pdx].comp)
						otrval = SEQUENCE_group_late_redo(opt_codec_ctx,
							&elements[pend[pdx].edx], st, pend[pdx].comp - 1,
							1, pend[pdx].ptr, pend[pdx].size);
					else if(pend[pdx].redo)
						otrval = SEQUENCE_late_redo(opt_codec_ctx,
							&elements[pend[pdx].edx], st, 1,
							pend[pdx].ptr, pend[pdx].size);
					else if(pend[pdx].comp)
						otrval = SEQUENCE_group_open_get(opt_codec_ctx,
							&elements[pend[pdx].edx], st,
							pend[pdx].comp - 1, pend[pdx].ptr,
							pend[pdx].size, 1);
					else
						otrval = OPEN_TYPE_xer_get(opt_codec_ctx,
							td, st, &elements[pend[pdx].edx],
							pend[pdx].ptr, pend[pdx].size);
					if(otrval.code != RC_OK) RETURN(RC_FAIL);
				}
				npend = 0;
				if(_SET_is_populated(td, st)
				   && SEQUENCE_groups_complete(td, st)) {
					XER_ADVANCE(ch_size);
					ctx->phase = 4;	/* Phase out */
					if(SET__fill_defaults(td, st)) RETURN(RC_FAIL);
					RETURN(RC_OK);
				} else {
					ASN_DEBUG("Premature end of XER SET");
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

			ASN_DEBUG("XER/SET: tcv=%d, ph=%d", tcv, ctx->phase);
			if(ctx->phase != 1)
				break;	/* Really unexpected */

			/*
			 * Search which member corresponds to this tag.
			 */
			for(edx = 0; edx < td->elements_count; edx++) {
				if(IS_GROUP(&elements[edx])) {
					/* A component of the group? (each once) */
					const asn_SEQUENCE_specifics_t *gspecs =
						(const asn_SEQUENCE_specifics_t *)
							elements[edx].type->specifics;
					ssize_t gi = SEQUENCE_group_component_xer(
						&elements[edx], buf_ptr, ch_size);
					void *gptr;
					if(gi < 0) continue;
					gptr = SEQUENCE_group_struct(&elements[edx], st);
					if(!gptr) RETURN(RC_FAIL);
					/* A component may appear once */
					if(SEQUENCE_group_component_isdone(&elements[edx], gptr,
							(size_t)gi))
						RETURN(RC_FAIL);    /* Duplicate */
					((asn_struct_ctx_t *)((char *)gptr
						+ gspecs->ctx_offset))->step = (int)gi + 1;
					ctx->step = edx;
					ctx->phase = 2;
					break;
				}
				switch(xer_check_tag(buf_ptr, ch_size,
					elements[edx].name)) {
				case XCT_BOTH:
				case XCT_OPENING:
					/*
					 * Process this member.
					 */
					ctx->step = edx;
					ctx->phase = 2;
					break;
				case XCT_UNKNOWN_OP:
				case XCT_UNKNOWN_BO:
					continue;
				default:
					edx = td->elements_count;
					break;	/* Phase out */
				}
				break;
			}
			if(edx != td->elements_count)
				continue;

			/* It is expected extension */
			if(specs->extensible) {
				ASN_DEBUG("Got anticipated extension");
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

		ASN_DEBUG("Unexpected XML tag in SET, expected \"%s\"",
			xml_tag);
		break;
	}

	ctx->phase = 4;	/* "Phase out" on hard failure */
	RETURN(RC_FAIL);
}

asn_dec_rval_t
SET_decode_xer(const asn_codec_ctx_t *opt_codec_ctx,
               const asn_TYPE_descriptor_t *td, void **struct_ptr,
               const char *opt_mname, const void *buf_ptr, size_t size) {
	asn_dec_rval_t rval = SET__decode_xer(opt_codec_ctx, td, struct_ptr,
		opt_mname, buf_ptr, size);
	return SET__restart(td, *struct_ptr, rval);
}

/*
 * A member which may be typed by a component outside the SET: print what
 * SEQUENCE_outer_member() gives for it.
 */
static SEQUENCE_OUTER_FN asn_enc_rval_t
SET__xer_outer(const asn_TYPE_descriptor_t *td, const void *sptr,
               const asn_TYPE_member_t *elm, const void *memb_ptr, int ilevel,
               enum xer_encoder_flags_e flags, asn_app_consume_bytes_f *cb,
               void *app_key) {
	const void *memb = SEQUENCE_outer_member(elm, memb_ptr, sptr);
	asn_enc_rval_t er;
	if(!memb) ASN__ENCODE_FAILED;
	er = xer_encode_element(td, sptr, elm->name, elm->type, memb, ilevel,
		flags, cb, app_key);
	if(memb != memb_ptr) {
		SEQUENCE_OUTER_FREE(memb);
		/* a failure may point into the temporary copy */
		if(er.encoded == -1) ASN__ENCODE_FAILED;
	}
	return er;
}

asn_enc_rval_t
SET_encode_xer(const asn_TYPE_descriptor_t *td, const void *sptr, int ilevel,
               enum xer_encoder_flags_e flags, asn_app_consume_bytes_f *cb,
               void *app_key) {
    const asn_SET_specifics_t *specs = (const asn_SET_specifics_t *)td->specifics;
	asn_enc_rval_t er;
	int xcan = (flags & XER_F_CANONICAL);
	const asn_TYPE_tag2member_t *t2m = specs->tag2el_cxer;
	size_t t2m_count = specs->tag2el_cxer_count;
	size_t edx;

	size_t last = (size_t)-1;
	asn_TYPE_descriptor_t *tmp_def_val_td = 0;
	void *tmp_def_val = 0;

	if(!sptr)
		ASN__ENCODE_FAILED;

	er.encoded = 0;

	for(edx = 0; edx < t2m_count; edx++) {
		asn_enc_rval_t tmper;
		asn_TYPE_member_t *elm;
        const void *memb_ptr;

		/* A [[ ]] group appears once per component in the map: once */
		if(t2m[edx].el_no == last) continue;
		last = t2m[edx].el_no;
		elm = &td->elements[t2m[edx].el_no];

		if(elm->flags & ATF_POINTER) {
            memb_ptr =
                *(const void *const *)((const char *)sptr + elm->memb_offset);
            if(!memb_ptr && xcan && elm->default_value_set) {
				/* An absent DEFAULT component has the encoding of its
				 * default value textually present (X.693 9.6.3) */
				assert(tmp_def_val == 0);
				if(SEQUENCE_fill_default(td, sptr, elm, &tmp_def_val)) {
					/* it may have failed with the value half built */
					if(tmp_def_val)
						ASN_STRUCT_FREE(*elm->type, tmp_def_val);
					ASN__ENCODE_FAILED;
				}
				if(!tmp_def_val)
					continue; /* the DEFAULT is of another type */
				memb_ptr = tmp_def_val;
				tmp_def_val_td = elm->type;
			} else if(!memb_ptr && !(IS_GROUP(elm) && xcan)) {
				if(elm->optional)
					continue;
				/* Mandatory element missing */
				ASN__ENCODE_FAILED;
			}
		} else {
            memb_ptr = (const void *)((const char *)sptr + elm->memb_offset);
        }

		if(IS_GROUP(elm)) {
			/* The components of the group, at this level (an absent group
			 * of OPTIONAL and DEFAULT components: their defaults) */
			tmper = SEQUENCE_group_encode_xer(elm, memb_ptr, sptr, ilevel,
				flags, cb, app_key);
			if(tmper.encoded == -1) return tmper;
			er.encoded += tmper.encoded;
			continue;
		}

		if(!xcan)
			ASN__TEXT_INDENT(1, ilevel);

		/* Print the member itself */
		tmper = SEQUENCE_OUTER(elm)
			? SET__xer_outer(td, sptr, elm, memb_ptr, ilevel + 1, flags,
				cb, app_key)
			: xer_encode_element(td, sptr, elm->name, elm->type,
				memb_ptr, ilevel + 1, flags, cb, app_key);
		if(tmp_def_val) {
			ASN_STRUCT_FREE(*tmp_def_val_td, tmp_def_val);
			tmp_def_val = 0;
			/* the failure may point into the temporary DEFAULT value */
			if(tmper.encoded == -1) ASN__ENCODE_FAILED;
		}
		if(tmper.encoded == -1) return tmper;
		er.encoded += tmper.encoded;
	}

	if(!xcan) ASN__TEXT_INDENT(1, ilevel - 1);

	ASN__ENCODED_OK(er);
cb_failed:
	if(tmp_def_val) ASN_STRUCT_FREE(*tmp_def_val_td, tmp_def_val);
	ASN__ENCODE_FAILED;
}

int
SET_print(const asn_TYPE_descriptor_t *td, const void *sptr, int ilevel,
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
SET_free(const asn_TYPE_descriptor_t *td, void *ptr,
         enum asn_struct_free_method method) {
    size_t edx;
    asn_struct_ctx_t *ctx; /* Decoder context */

	if(!td || !ptr)
		return;

	ASN_DEBUG("Freeing %s as SET", td->name);

	for(edx = 0; edx < td->elements_count; edx++) {
		asn_TYPE_member_t *elm = &td->elements[edx];
		void *memb_ptr;
		if(elm->flags & ATF_POINTER) {
			memb_ptr = *(void **)((char *)ptr + elm->memb_offset);
			if(memb_ptr)
				ASN_STRUCT_FREE(*elm->type, memb_ptr);
		} else {
			memb_ptr = (void *)((char *)ptr + elm->memb_offset);
			ASN_STRUCT_FREE_CONTENTS_ONLY(*elm->type, memb_ptr);
		}
	}

    /* Clean parsing context (OER keeps a presence bitmap there) */
    ctx = (asn_struct_ctx_t *)((char *)ptr
        + ((const asn_SET_specifics_t *)(td->specifics))->ctx_offset);
    FREEMEM(ctx->ptr);

    switch(method) {
    case ASFM_FREE_EVERYTHING:
        FREEMEM(ptr);
        break;
    case ASFM_FREE_UNDERLYING:
        break;
    case ASFM_FREE_UNDERLYING_AND_RESET:
        memset(ptr, 0,
               ((const asn_SET_specifics_t *)(td->specifics))->struct_size);
        break;
    }
}

int
SET_constraint(const asn_TYPE_descriptor_t *td, const void *sptr,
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
			/* A member typed by a component outside it: check a copy that
			 * has this SET */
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

int
SET_compare(const asn_TYPE_descriptor_t *td, const void *aptr,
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
SET_default_cmp(const asn_TYPE_descriptor_t *td, const void *aptr,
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
                if(SEQUENCE_member_is_default(td, bptr, elm, bmemb)) continue;
                return -1;
            } else if(!bmemb) {
                if(SEQUENCE_member_is_default(td, aptr, elm, amemb)) continue;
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

#if !defined(ASN_DISABLE_PER_SUPPORT) || !defined(ASN_DISABLE_OER_SUPPORT)

/*
 * PER (X.691 clause 21) and OER (X.696 clause 18): a SET is encoded like a
 * SEQUENCE whose root components are in canonical tag order (X.680 8.6).
 * Extension additions keep their textual order.
 */

static int
SET__is_root(const asn_SET_specifics_t *specs, size_t edx) {
    return specs->first_extension < 0 || edx < (size_t)specs->first_extension
           || edx >= specs->ext_end;
}

static size_t
SET__ext_end(const asn_TYPE_descriptor_t *td,
             const asn_SET_specifics_t *specs) {
    return specs->ext_end < td->elements_count ? specs->ext_end
                                               : td->elements_count;
}

/*
 * Fill order[] with the root member indices in canonical order: each root
 * member at its first appearance in the canonical XER map, which has the
 * root members sorted, an untagged CHOICE by the smallest tag of its root
 * alternatives only (X.691 21, X.696 18.2). The tag2el map has all tags.
 * Returns the number of root members, or -1 if some root member is not
 * reachable through the map.
 */
static int
SET__canonical_order(const asn_TYPE_descriptor_t *td,
                     const asn_SET_specifics_t *specs, size_t *order,
                     uint8_t *seen) {
    size_t i, n = 0, roots = 0;

    for(i = 0; i < td->elements_count; i++) {
        seen[i] = 0;
        if(SET__is_root(specs, i)) roots++;
    }
    for(i = 0; i < specs->tag2el_cxer_count; i++) {
        size_t el = specs->tag2el_cxer[i].el_no;
        if(el >= td->elements_count || seen[el] || !SET__is_root(specs, el))
            continue;
        seen[el] = 1;
        order[n++] = el;
    }
    return n == roots ? (int)n : -1;
}

/* Canonical root order; NULL on failure (allocation, unmapped member). */
static size_t *
SET__root_order(const asn_TYPE_descriptor_t *td, size_t *nroots) {
    const asn_SET_specifics_t *specs =
        (const asn_SET_specifics_t *)td->specifics;
    size_t *order;
    uint8_t *seen;
    int n;

    order = (size_t *)MALLOC((td->elements_count + 1) * sizeof(size_t));
    seen = (uint8_t *)MALLOC(td->elements_count + 1);
    if(!order || !seen) {
        FREEMEM(order);
        FREEMEM(seen);
        return 0;
    }
    n = SET__canonical_order(td, specs, order, seen);
    FREEMEM(seen);
    if(n < 0) {
        FREEMEM(order);
        return 0;
    }
    *nroots = (size_t)n;
    return order;
}

/*
 * An open type that is an extension addition is encoded as the value of an
 * open type field (X.691 19.9, X.696 16.4) whose value is itself an open
 * type field: two length determinants. The decoders below take the outer
 * one with uper_open_type_get(), aper_open_type_get() or
 * oer_open_type_get() and a descriptor of this kind, whose decoder reads
 * the inner one and chooses the type with the identifier, which is decoded
 * by then.
 */
typedef struct {
	const asn_TYPE_descriptor_t *td;	/* The SET */
	void *st;				/* Its structure */
	asn_TYPE_member_t *elm;			/* The open type member */
} SET__ext_open_t;

#endif /* !ASN_DISABLE_PER_SUPPORT || !ASN_DISABLE_OER_SUPPORT */

#ifndef ASN_DISABLE_PER_SUPPORT

static int
SET__extensions(const asn_TYPE_descriptor_t *td, const void *sptr,
                asn_per_outp_t *po1, asn_per_outp_t *po2, int aper,
                size_t count) {
    const asn_SET_specifics_t *specs =
        (const asn_SET_specifics_t *)td->specifics;
    int exts_present = 0;
    int exts_count = 0;
    size_t edx;

    if(specs->first_extension < 0) return 0;

    for(edx = specs->first_extension; edx < SET__ext_end(td, specs); edx++) {
        asn_TYPE_member_t *elm = &td->elements[edx];
        const void *memb_ptr;
        const void *const *memb_ptr2;
        int present;

        if(elm->flags & ATF_POINTER) {
            memb_ptr2 =
                (const void *const *)((const char *)sptr + elm->memb_offset);
            present = (*memb_ptr2 != 0);
        } else {
            memb_ptr = (const void *)((const char *)sptr + elm->memb_offset);
            memb_ptr2 = &memb_ptr;
            present = 1;
        }
        if(present && SEQUENCE_member_is_default(td, sptr, elm, *memb_ptr2))
            present = 0;

        exts_count++;
        exts_present += present;

        if(po1 && per_put_extension_bit(po1, aper, present, exts_count - 1,
                                        count))
            return -1;
        if(po2 && present) {
            const void *memb =
                SEQUENCE_OUTER_MEMBER(elm, *memb_ptr2, sptr);
            int ret = memb ? (aper ? aper_open_type_put : uper_open_type_put)(
                                 elm->type,
                                 elm->encoding_constraints.per_constraints,
                                 memb, po2)
                           : -1;
            if(memb != *memb_ptr2) SEQUENCE_OUTER_FREE(memb);
            if(ret) return -1;
        }
    }

    return exts_present ? exts_count : 0;
}

/*
 * Encode the SET with its nroots root members in the order of order[], which
 * the caller owns.
 */
static asn_enc_rval_t
SET__encode_per_ordered(const asn_TYPE_descriptor_t *td, const void *sptr,
                        asn_per_outp_t *po, int aper, const size_t *order,
                        size_t nroots) {
    const asn_SET_specifics_t *specs =
        (const asn_SET_specifics_t *)td->specifics;
    asn_enc_rval_t er = {0, 0, 0};
    int n_extensions = 0;
    size_t i, bit = 0, roms = 0;

    if(specs->first_extension >= 0) {
        n_extensions = SET__extensions(td, sptr, 0, 0, aper, 0);
        if(n_extensions < 0
           || per_put_few_bits(po, n_extensions ? 1 : 0, 1)) {
            ASN__ENCODE_FAILED;
        }
    }

    /* Presence bitmap of the optional root members, canonical order. */
    for(i = 0; i < nroots; i++)
        if(td->elements[order[i]].optional) roms++;
    for(i = 0; i < nroots; i++) {
        asn_TYPE_member_t *elm = &td->elements[order[i]];
        const void *memb_ptr;
        const void *const *memb_ptr2;
        int present;

        if(!elm->optional) continue;
        if(elm->flags & ATF_POINTER) {
            memb_ptr2 =
                (const void *const *)((const char *)sptr + elm->memb_offset);
            present = (*memb_ptr2 != 0);
        } else {
            memb_ptr = (const void *)((const char *)sptr + elm->memb_offset);
            memb_ptr2 = &memb_ptr;
            present = 1;
        }
        if(present && SEQUENCE_member_is_default(td, sptr, elm, *memb_ptr2))
            present = 0;
        if(per_put_preamble_bit(po, aper, present, bit++, roms)) {
            ASN__ENCODE_FAILED;
        }
    }

    for(i = 0; i < nroots; i++) {
        asn_TYPE_member_t *elm = &td->elements[order[i]];
        const void *memb_ptr;
        const void *const *memb_ptr2;

        if(elm->flags & ATF_POINTER) {
            memb_ptr2 =
                (const void *const *)((const char *)sptr + elm->memb_offset);
            if(!*memb_ptr2) {
                if(elm->optional) continue;
                ASN__ENCODE_FAILED; /* Mandatory member is missing */
            }
        } else {
            memb_ptr = (const void *)((const char *)sptr + elm->memb_offset);
            memb_ptr2 = &memb_ptr;
        }
        if(SEQUENCE_IS_DEFAULT(td, sptr, elm, *memb_ptr2))
            continue;

        {
            const void *memb =
                SEQUENCE_OUTER_MEMBER(elm, *memb_ptr2, sptr);
            int copied = memb != *memb_ptr2;
            if(!memb) ASN__ENCODE_FAILED;
            er = aper ? elm->type->op->aper_encoder(
                            elm->type,
                            elm->encoding_constraints.per_constraints, memb, po)
                      : elm->type->op->uper_encoder(
                            elm->type,
                            elm->encoding_constraints.per_constraints, memb, po);
            if(copied) SEQUENCE_OUTER_FREE(memb);
            if(er.encoded == -1 && copied) ASN__ENCODE_FAILED;
        }
        if(er.encoded == -1) {
            return er;
        }
    }

    if(!n_extensions) ASN__ENCODED_OK(er);

    if((aper ? aper_put_nslength(po, n_extensions)
             : uper_put_nslength(po, n_extensions)))
        ASN__ENCODE_FAILED;
    if(SET__extensions(td, sptr, po, 0, aper, n_extensions) != n_extensions)
        ASN__ENCODE_FAILED;
    if(SET__extensions(td, sptr, 0, po, aper, 0) != n_extensions)
        ASN__ENCODE_FAILED;

    ASN__ENCODED_OK(er);
}

static asn_enc_rval_t
SET__encode_per(const asn_TYPE_descriptor_t *td, const void *sptr,
                asn_per_outp_t *po, int aper) {
    asn_enc_rval_t er;
    size_t *order;
    size_t nroots = 0;

    if(!sptr) ASN__ENCODE_FAILED;
    order = SET__root_order(td, &nroots);
    if(!order) ASN__ENCODE_FAILED;
    er = SET__encode_per_ordered(td, sptr, po, aper, order, nroots);
    FREEMEM(order);
    return er;
}

/* The decoders of SET__ext_open_t for the PER sub-decoder. */
static asn_dec_rval_t
SET__ext_open_uper(const asn_codec_ctx_t *opt_codec_ctx,
                   const asn_TYPE_descriptor_t *std,
                   const asn_per_constraints_t *constraints, void **sptr,
                   asn_per_data_t *pd) {
    SET__ext_open_t *c = (SET__ext_open_t *)*sptr;
    (void)std;
    (void)constraints;
    return OPEN_TYPE_uper_get(opt_codec_ctx, c->td, c->st, c->elm, pd);
}

static asn_dec_rval_t
SET__ext_open_aper(const asn_codec_ctx_t *opt_codec_ctx,
                   const asn_TYPE_descriptor_t *std,
                   const asn_per_constraints_t *constraints, void **sptr,
                   asn_per_data_t *pd) {
    SET__ext_open_t *c = (SET__ext_open_t *)*sptr;
    (void)std;
    (void)constraints;
    return OPEN_TYPE_aper_get(opt_codec_ctx, c->td, c->st, c->elm, pd);
}

/* Decode the extension addition elm, an open type, from pd (at its outer
 * length determinant). */
static asn_dec_rval_t
SET__ext_open_get_per(const asn_codec_ctx_t *opt_codec_ctx,
                      const asn_TYPE_descriptor_t *td, void *st,
                      asn_TYPE_member_t *elm, asn_per_data_t *pd, int aper) {
    asn_TYPE_descriptor_t std;
    asn_TYPE_operation_t sop;
    SET__ext_open_t c;
    void *cp = &c;

    memset(&std, 0, sizeof(std));
    memset(&sop, 0, sizeof(sop));
    std.name = td->name;
    std.xml_tag = td->xml_tag;
    std.op = &sop;
    sop.uper_decoder = SET__ext_open_uper;
    sop.aper_decoder = SET__ext_open_aper;
    c.td = td;
    c.st = st;
    c.elm = elm;
    return aper ? aper_open_type_get(opt_codec_ctx, &std, 0, &cp, pd)
                : uper_open_type_get(opt_codec_ctx, &std, 0, &cp, pd);
}

/* A member set aside by the PER decoder */
typedef struct {
    size_t edx;
    int ext;              /* An extension addition (two lengths), or 2: a [[ ]] group,
                           * or 3: a member with ATF_OUTER_LATE, to decode again,
                           * or 4: an extension addition with ATF_OUTER_LATE */
    asn_per_data_t pd;    /* Positioned at the open type */
} SET__per_open_t;

/*
 * The buffers of the PER decoder. SET__decode_per() owns them:
 * SET__decode_per_work() allocates them, returns at any point and never frees
 * them.
 */
typedef struct {
    size_t *order;            /* Canonical order of the root members */
    uint8_t *seen;            /* Work space of SET__canonical_order() */
    uint8_t *opres;           /* Presence of optional root members */
    uint8_t *epres;           /* Presence of extension additions */
    SET__per_open_t *pend;    /* Open type members set aside */
} SET__per_work_t;

static asn_dec_rval_t
SET__decode_per_work(const asn_codec_ctx_t *opt_codec_ctx,
                     const asn_TYPE_descriptor_t *td, void **sptr,
                     asn_per_data_t *pd, int aper, SET__per_work_t *w) {
    const asn_SET_specifics_t *specs =
        (const asn_SET_specifics_t *)td->specifics;
    void *st = *sptr;
    int extpresent = 0;
    asn_per_data_t opmd;
    asn_dec_rval_t rv;
    size_t edx, i, roms = 0;
    int nroots;
    size_t npend = 0;
    asn_per_data_t late_pd;

    if(ASN__STACK_OVERFLOW_CHECK(opt_codec_ctx)) ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_STACK, td, pd);

    if(!st) {
        st = asn__struct_new(sptr, specs->struct_size);
        if(!st) ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
    }

    w->order = (size_t *)MALLOC((td->elements_count + 1) * sizeof(size_t));
    w->seen = (uint8_t *)MALLOC(td->elements_count + 1);
    if(!w->order || !w->seen) {
        ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
    }
    nroots = SET__canonical_order(td, specs, w->order, w->seen);
    if(nroots < 0) {
        ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_UNSUPPORTED, td, pd);
    }

    if(specs->first_extension >= 0) {
        extpresent = per_get_few_bits(pd, 1);
        if(extpresent < 0) ASN__PER_STARVED(opt_codec_ctx, td, pd);
    }

    for(i = 0; i < (size_t)nroots; i++)
        if(td->elements[w->order[i]].optional) roms++;

    memset(&opmd, 0, sizeof(opmd));
    if(roms) {
        w->opres = (uint8_t *)MALLOC(((roms + 7) >> 3) + 1);
        if(!w->opres) {
            ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
        }
        {
            int rc = per_get_preamble(pd, aper, w->opres, roms);
            if(rc == ASN__PER_BAD_NUMBER)
                ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_LENGTH, td, pd);
            if(rc) ASN__PER_STARVED(opt_codec_ctx, td, pd);
        }
        opmd.buffer = w->opres;
        opmd.nbits = roms;
    }

    for(i = 0; i < (size_t)nroots; i++) {
        asn_TYPE_member_t *elm;
        void *memb_ptr;
        void **memb_ptr2;

        edx = w->order[i];
        elm = &td->elements[edx];
        if(elm->flags & ATF_POINTER) {
            memb_ptr2 = (void **)((char *)st + elm->memb_offset);
        } else {
            memb_ptr = (char *)st + elm->memb_offset;
            memb_ptr2 = &memb_ptr;
        }

        if(elm->optional) {
            int present = per_get_few_bits(&opmd, 1);
            if(present == 0) {
                if(elm->default_value_set && !(elm->flags & ATF_OPEN_TYPE)
                   && elm->default_value_set(memb_ptr2)) {
                    ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
                }
                continue;
            }
        }

        if(elm->flags & ATF_OPEN_TYPE) {
            /* Set it aside (a length-prefixed encoding), to decode it after
             * the member its type depends on. */
            if(pd->refill) {
                ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_UNSUPPORTED, td, pd);
            }
            if(!w->pend) {
                w->pend = (SET__per_open_t *)CALLOC(td->elements_count,
                                                      sizeof(w->pend[0]));
                if(!w->pend) {
                    ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
                }
            }
            w->pend[npend].edx = edx;
            w->pend[npend].ext = 0;
            w->pend[npend].pd = *pd;
            npend++;
            ASN__PER_SKIP_CHECK(aper ? aper_open_type_skip(opt_codec_ctx, pd)
                    : uper_open_type_skip(opt_codec_ctx, pd), opt_codec_ctx, td, pd);
            continue;
        }

        late_pd = *pd;
        if(SEQUENCE_outer_ref_set(elm, memb_ptr2, st)) {
            ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
        }
        if(elm->flags & ATF_OUTER_LATE) {
            /* Its open types are skipped, it is decoded again from here
             * when the members its types depend on are in */
            if(pd->refill
               || (!w->pend && !(w->pend = (SET__per_open_t *)CALLOC(
                                  td->elements_count, sizeof(w->pend[0]))))) {
                ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_OTHER, td, pd);
            }
            SEQUENCE_outer_late_mark(elm, memb_ptr2);
        }
        rv = aper ? elm->type->op->aper_decoder(
                        opt_codec_ctx, elm->type,
                        elm->encoding_constraints.per_constraints, memb_ptr2,
                        pd)
                  : elm->type->op->uper_decoder(
                        opt_codec_ctx, elm->type,
                        elm->encoding_constraints.per_constraints, memb_ptr2,
                        pd);
        if(rv.code != RC_OK) {
            return rv;
        }
        if(elm->flags & ATF_OUTER_LATE) {
            w->pend[npend].edx = edx;
            w->pend[npend].ext = 3;
            w->pend[npend].pd = late_pd;
            npend++;
        }
        ASN_SET_MKPRESENT((char *)st + specs->pres_offset, edx);
    }

    if(extpresent) {
        ssize_t bmlength;
        asn_per_data_t epmd;

        bmlength = per_get_extension_map(pd, aper, &w->epres);
        if(bmlength == ASN__PER_BAD_NUMBER)
            ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_LENGTH, td, pd);
        if(bmlength == ASN__PER_NO_MEMORY) {
            ASN__DIAG_SET(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
            ASN__DECODE_STARVED;
        }
        if(bmlength < 0) {
            ASN__PER_STARVED(opt_codec_ctx, td, pd);
        }

        memset(&epmd, 0, sizeof(epmd));
        epmd.buffer = w->epres;
        epmd.nbits = bmlength;

        for(edx = specs->first_extension; edx < SET__ext_end(td, specs);
            edx++) {
            asn_TYPE_member_t *elm = &td->elements[edx];
            void *memb_ptr;
            void **memb_ptr2;
            int present;
            asn_per_data_t late_pd;

            if(elm->flags & ATF_POINTER) {
                memb_ptr2 = (void **)((char *)st + elm->memb_offset);
            } else {
                memb_ptr = (char *)st + elm->memb_offset;
                memb_ptr2 = &memb_ptr;
            }
            present = per_get_few_bits(&epmd, 1);
            if(present <= 0) {
                if(present < 0) break;
                continue;
            }
            if(IS_GROUP(elm) && SEQUENCE_group_needs_outer(elm)
               && pd->refill) {
                /* Streaming: decode the group now */
                if(!SEQUENCE_group_struct(elm, st)) {
                    ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
                }
            }
            if((elm->flags & ATF_OPEN_TYPE)
               || (IS_GROUP(elm) && SEQUENCE_group_needs_outer(elm)
                   && !pd->refill)) {
                /* Set it aside, to decode it after the members its type
                 * depends on (any of them may follow it). A [[ ]] group
                 * with a component typed by one outside it likewise
                 * (X.682 10.10). */
                if(pd->refill || (!w->pend && !(w->pend = (SET__per_open_t *)
                       CALLOC(td->elements_count, sizeof(w->pend[0]))))) {
                    ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_UNSUPPORTED, td,
                                    pd);
                }
                w->pend[npend].edx = edx;
                w->pend[npend].ext = (elm->flags & ATF_OPEN_TYPE) ? 1 : 2;
                w->pend[npend].pd = *pd;
                npend++;
                ASN__PER_SKIP_CHECK(aper ? aper_open_type_skip(opt_codec_ctx, pd)
                        : uper_open_type_skip(opt_codec_ctx, pd), opt_codec_ctx, td, pd);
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
                   || (!w->pend && !(w->pend = (SET__per_open_t *)CALLOC(
                                      td->elements_count, sizeof(w->pend[0]))))) {
                    ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_OTHER, td, pd);
                }
                SEQUENCE_outer_late_mark(elm, memb_ptr2);
            }
            rv = aper ? aper_open_type_get(
                            opt_codec_ctx, elm->type,
                            elm->encoding_constraints.per_constraints,
                            memb_ptr2, pd)
                      : uper_open_type_get(
                            opt_codec_ctx, elm->type,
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
            ASN_SET_MKPRESENT((char *)st + specs->pres_offset, edx);
        }

        /* Skip overflow extensions unknown to this version. */
        for(;;) {
            int bit = per_get_few_bits(&epmd, 1);
            if(bit < 0) break;
            if(bit == 0) continue;
            ASN__PER_SKIP_CHECK(aper ? aper_open_type_skip(opt_codec_ctx, pd)
                    : uper_open_type_skip(opt_codec_ctx, pd), opt_codec_ctx, td, pd);
        }

    }

    /*
     * The open type members, now that all the members they depend on are in
     * (an identifier may be an extension addition, or come after the open
     * type in the canonical order).
     */
    /* The groups first: they may hold the identifier of an open type. */
    for(i = 0; i < npend; i++) {
        asn_TYPE_member_t *elm = &td->elements[w->pend[i].edx];
        asn_per_data_t opd = w->pend[i].pd;
        void *gptr;
        void **gptr2;
        if(w->pend[i].ext != 2) continue;
        /* ATF_OUTER_LATE: skips its open types the first time */
        gptr = SEQUENCE_group_struct_first(elm, st);
        if(!gptr) {
            ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
        }
        gptr2 = (elm->flags & ATF_POINTER)
                    ? (void **)((char *)st + elm->memb_offset)
                    : &gptr;
        rv = aper ? aper_open_type_get(
                        opt_codec_ctx, elm->type,
                        elm->encoding_constraints.per_constraints, gptr2, &opd)
                  : uper_open_type_get(
                        opt_codec_ctx, elm->type,
                        elm->encoding_constraints.per_constraints, gptr2, &opd);
        if(rv.code != RC_OK) {
            return rv;
        }
        ASN_SET_MKPRESENT((char *)st + specs->pres_offset, w->pend[i].edx);
    }
    /* The groups that skipped their open types, again, now that the
     * identifiers of all the groups are in (X.682 10.10). */
    for(i = 0; i < npend; i++) {
        asn_TYPE_member_t *elm = &td->elements[w->pend[i].edx];
        asn_per_data_t opd = w->pend[i].pd;
        void *gptr;
        void *tmp;
        void **gptr2;
        if(w->pend[i].ext != 2 || !(elm->flags & ATF_OUTER_LATE)) continue;
        SEQUENCE_late_reset(elm, st, &tmp);
        gptr = SEQUENCE_group_struct(elm, st);
        if(!gptr) {
            ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
        }
        gptr2 = (elm->flags & ATF_POINTER)
                    ? (void **)((char *)st + elm->memb_offset)
                    : &gptr;
        rv = aper ? aper_open_type_get(
                        opt_codec_ctx, elm->type,
                        elm->encoding_constraints.per_constraints, gptr2, &opd)
                  : uper_open_type_get(
                        opt_codec_ctx, elm->type,
                        elm->encoding_constraints.per_constraints, gptr2, &opd);
        if(rv.code != RC_OK) {
            return rv;
        }
    }
    /* The members that hold open types selected by a member that came after
     * them, now that the ids are in. */
    for(i = 0; i < npend; i++) {
        asn_TYPE_member_t *elm = &td->elements[w->pend[i].edx];
        asn_per_data_t opd = w->pend[i].pd;
        void *tmp;
        void **mp2;
        if(w->pend[i].ext != 3 && w->pend[i].ext != 4) continue;
        mp2 = SEQUENCE_late_reset(elm, st, &tmp);
        if(SEQUENCE_outer_ref_set(elm, mp2, st)) {
            ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
        }
        /* 4: an extension addition, wrapped as an open type */
        if(w->pend[i].ext == 4)
            rv = aper ? aper_open_type_get(
                            opt_codec_ctx, elm->type,
                            elm->encoding_constraints.per_constraints, mp2,
                            &opd)
                      : uper_open_type_get(
                            opt_codec_ctx, elm->type,
                            elm->encoding_constraints.per_constraints, mp2,
                            &opd);
        else
            rv = aper ? elm->type->op->aper_decoder(
                            opt_codec_ctx, elm->type,
                            elm->encoding_constraints.per_constraints, mp2,
                            &opd)
                      : elm->type->op->uper_decoder(
                            opt_codec_ctx, elm->type,
                            elm->encoding_constraints.per_constraints, mp2,
                            &opd);
        if(rv.code != RC_OK) {
            return rv;
        }
    }
    for(i = 0; i < npend; i++) {
        asn_TYPE_member_t *elm = &td->elements[w->pend[i].edx];
        asn_per_data_t opd = w->pend[i].pd;
        if(w->pend[i].ext == 2 || w->pend[i].ext == 3 || w->pend[i].ext == 4)
            continue;
        rv = w->pend[i].ext
                 ? SET__ext_open_get_per(opt_codec_ctx, td, st, elm, &opd,
                                         aper)
                 : (aper ? OPEN_TYPE_aper_get(opt_codec_ctx, td, st, elm,
                                              &opd)
                         : OPEN_TYPE_uper_get(opt_codec_ctx, td, st, elm,
                                              &opd));
        if(rv.code != RC_OK) {
            return rv;
        }
        ASN_SET_MKPRESENT((char *)st + specs->pres_offset, w->pend[i].edx);
    }

    if(specs->first_extension >= 0) {
        /* Fill DEFAULT in absent extension additions (they are pointers). */
        for(edx = specs->first_extension; edx < SET__ext_end(td, specs);
            edx++) {
            asn_TYPE_member_t *elm = &td->elements[edx];
            void **memb_ptr2;

            if(!elm->default_value_set || !(elm->flags & ATF_POINTER)
               || (elm->flags & ATF_OPEN_TYPE))
                continue;
            memb_ptr2 = (void **)((char *)st + elm->memb_offset);
            if(*memb_ptr2) continue;
            if(elm->default_value_set(memb_ptr2)) ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);
        }
    }

    if(!_SET_is_populated(td, st)) ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_EXTENSION, td, pd);

    if(SEQUENCE_FILL_OPEN(td, st))
        ASN__PER_FAILED(opt_codec_ctx, ASN_DDR_ALLOC, td, pd);

    rv.consumed = 0;
    rv.code = RC_OK;
    return rv;
}

static asn_dec_rval_t
SET__decode_per(const asn_codec_ctx_t *opt_codec_ctx,
                const asn_TYPE_descriptor_t *td, void **sptr,
                asn_per_data_t *pd, int aper) {
    SET__per_work_t w = {0, 0, 0, 0, 0};
    asn_dec_rval_t rv;

    rv = SET__decode_per_work(opt_codec_ctx, td, sptr, pd, aper, &w);
    FREEMEM(w.order);
    FREEMEM(w.seen);
    FREEMEM(w.opres);
    FREEMEM(w.epres);
    FREEMEM(w.pend);
    return rv;
}

asn_dec_rval_t
SET_decode_uper(const asn_codec_ctx_t *opt_codec_ctx,
                const asn_TYPE_descriptor_t *td,
                const asn_per_constraints_t *constraints, void **sptr,
                asn_per_data_t *pd) {
    (void)constraints;
    return SET__decode_per(opt_codec_ctx, td, sptr, pd, 0);
}

asn_enc_rval_t
SET_encode_uper(const asn_TYPE_descriptor_t *td,
                const asn_per_constraints_t *constraints, const void *sptr,
                asn_per_outp_t *po) {
    (void)constraints;
    return SET__encode_per(td, sptr, po, 0);
}

asn_dec_rval_t
SET_decode_aper(const asn_codec_ctx_t *opt_codec_ctx,
                const asn_TYPE_descriptor_t *td,
                const asn_per_constraints_t *constraints, void **sptr,
                asn_per_data_t *pd) {
    (void)constraints;
    return SET__decode_per(opt_codec_ctx, td, sptr, pd, 1);
}

asn_enc_rval_t
SET_encode_aper(const asn_TYPE_descriptor_t *td,
                const asn_per_constraints_t *constraints, const void *sptr,
                asn_per_outp_t *po) {
    (void)constraints;
    return SET__encode_per(td, sptr, po, 1);
}

#endif /* ASN_DISABLE_PER_SUPPORT */

#ifndef ASN_DISABLE_OER_SUPPORT

/*
 * OER (X.696 clause 18): a SET is encoded like a SEQUENCE whose root
 * components are in canonical tag order (X.680 8.6), the same order as PER
 * above. Extension additions keep their textual order.
 */

static const void *
SET__oer_member(const void *sptr, const asn_TYPE_member_t *elm) {
    if(elm->flags & ATF_POINTER)
        return *(const void *const *)((const char *)sptr + elm->memb_offset);
    return (const void *)((const char *)sptr + elm->memb_offset);
}

static void **
SET__oer_member_ptrptr(void *st, const asn_TYPE_member_t *elm, void **tmp) {
    if(elm->flags & ATF_POINTER)
        return (void **)((char *)st + elm->memb_offset);
    *tmp = (char *)st + elm->memb_offset;
    return tmp;
}

/* The value to encode, or NULL when absent or equal to its DEFAULT. */
static const void *
SET__oer_value(const asn_TYPE_descriptor_t *td, const void *sptr,
               const asn_TYPE_member_t *elm) {
    const void *memb_ptr = SET__oer_member(sptr, elm);
    if(memb_ptr && SEQUENCE_member_is_default(td, sptr, elm, memb_ptr))
        return 0;
    return memb_ptr;
}

/*
 * Encode the SET with its nroots root members in the order of order[], which
 * the caller owns.
 */
static asn_enc_rval_t
SET__encode_oer_ordered(const asn_TYPE_descriptor_t *td, const void *sptr,
                        asn_app_consume_bytes_f *cb, void *app_key,
                        const size_t *order, size_t nroots) {
    const asn_SET_specifics_t *specs =
        (const asn_SET_specifics_t *)td->specifics;
    int has_extensions_bit = (specs->first_extension >= 0);
    size_t first_ext = has_extensions_bit ? (size_t)specs->first_extension : 0;
    size_t ext_end = has_extensions_bit ? SET__ext_end(td, specs) : 0;
    size_t computed_size = 0;
    size_t preamble_bits;
    int has_extensions = 0;
    size_t i, edx;

    for(edx = first_ext; edx < ext_end; edx++) {
        if(SET__oer_value(td, sptr, &td->elements[edx])) {
            has_extensions = 1;
            break;
        }
    }

    /* X.696 16.2, 16.3: extension bit, then one bit per OPTIONAL root. */
    preamble_bits = has_extensions_bit;
    for(i = 0; i < nroots; i++)
        if(td->elements[order[i]].optional) preamble_bits++;
    if(preamble_bits) {
        asn_bit_outp_t preamble;

        memset(&preamble, 0, sizeof(preamble));
        preamble.output = cb;
        preamble.op_key = app_key;

        if(has_extensions_bit
           && asn_put_few_bits(&preamble, has_extensions, 1) < 0)
            ASN__ENCODE_FAILED;
        for(i = 0; i < nroots; i++) {
            const asn_TYPE_member_t *elm = &td->elements[order[i]];
            if(!elm->optional) continue;
            if(asn_put_few_bits(&preamble, SET__oer_value(td, sptr, elm) ? 1 : 0,
                                1)
               < 0)
                ASN__ENCODE_FAILED;
        }
        if(asn_put_aligned_flush(&preamble) < 0) ASN__ENCODE_FAILED;
        computed_size += preamble.flushed_bytes;
    }

    /* Root components, canonical order. */
    for(i = 0; i < nroots; i++) {
        const asn_TYPE_member_t *elm = &td->elements[order[i]];
        const void *memb_ptr = SET__oer_member(sptr, elm);
        asn_enc_rval_t er;

        if(!memb_ptr) {
            if(elm->optional) continue;
            ASN__ENCODE_FAILED; /* Mandatory member is missing */
        }
        if(SEQUENCE_IS_DEFAULT(td, sptr, elm, memb_ptr))
            continue;
        if(!elm->type->op->oer_encoder) {
            ASN_DEBUG("OER encoder is not defined for type %s",
                      elm->type->name);
            ASN__ENCODE_FAILED;
        }
        {
            const void *memb =
                SEQUENCE_OUTER_MEMBER(elm, memb_ptr, sptr);
            int copied = memb != memb_ptr;
            if(!memb) ASN__ENCODE_FAILED;
            er = elm->type->op->oer_encoder(
                elm->type, elm->encoding_constraints.oer_constraints, memb, cb,
                app_key);
            if(copied) SEQUENCE_OUTER_FREE(memb);
            if(er.encoded == -1 && copied) ASN__ENCODE_FAILED;
        }
        if(er.encoded == -1) {
            return er;
        }
        computed_size += er.encoded;
    }

    if(has_extensions) {
        /* X.696 16.4: presence bitmap of all additions, then open types. */
        size_t nbits = ext_end - first_ext;
        size_t nbytes = (nbits + 7) >> 3;
        asn_bit_outp_t extadds;
        ssize_t wrote;

        wrote = oer_serialize_length(1 + nbytes, cb, app_key);
        if(wrote < 0) ASN__ENCODE_FAILED;
        computed_size += wrote;

        memset(&extadds, 0, sizeof(extadds));
        extadds.output = cb;
        extadds.op_key = app_key;
        if(asn_put_few_bits(&extadds, (8 - (nbits & 7)) & 7, 8) < 0)
            ASN__ENCODE_FAILED;
        for(edx = first_ext; edx < ext_end; edx++) {
            if(asn_put_few_bits(&extadds,
                                SET__oer_value(td, sptr, &td->elements[edx]) ? 1
                                                                         : 0,
                                1)
               < 0)
                ASN__ENCODE_FAILED;
        }
        if(asn_put_aligned_flush(&extadds) < 0) ASN__ENCODE_FAILED;
        computed_size += extadds.flushed_bytes;

        for(edx = first_ext; edx < ext_end; edx++) {
            const asn_TYPE_member_t *elm = &td->elements[edx];
            const void *memb_ptr = SET__oer_value(td, sptr, elm);
            if(!memb_ptr) continue;
            {
                const void *memb =
                    SEQUENCE_OUTER_MEMBER(elm, memb_ptr, sptr);
                if(!memb) ASN__ENCODE_FAILED;
                wrote = oer_open_type_put(
                    elm->type, elm->encoding_constraints.oer_constraints, memb,
                    cb, app_key);
                if(memb != memb_ptr) SEQUENCE_OUTER_FREE(memb);
            }
            if(wrote < 0) ASN__ENCODE_FAILED;
            computed_size += wrote;
        }
    }

    {
        asn_enc_rval_t er = {0, 0, 0};
        er.encoded = computed_size;
        ASN__ENCODED_OK(er);
    }
}

asn_enc_rval_t
SET_encode_oer(const asn_TYPE_descriptor_t *td,
               const asn_oer_constraints_t *constraints, const void *sptr,
               asn_app_consume_bytes_f *cb, void *app_key) {
    asn_enc_rval_t er;
    size_t *order;
    size_t nroots = 0;

    (void)constraints;

    if(!sptr) ASN__ENCODE_FAILED;
    order = SET__root_order(td, &nroots);
    if(!order) ASN__ENCODE_FAILED;
    er = SET__encode_oer_ordered(td, sptr, cb, app_key, order, nroots);
    FREEMEM(order);
    return er;
}

/*
 * The decoder can be resumed (RC_WMORE): ctx->phase is the stage, ctx->step
 * the position (roots: canonical index * 2 + "member decoder entered"),
 * ctx->ptr the presence bitmap being read.
 */
#undef  SET__OER_RETURN
#define SET__OER_RETURN(_code)          \
    do {                                \
        FREEMEM(order);                 \
        FREEMEM(pend);                  \
        rval.code = _code;              \
        rval.consumed = consumed_myself;\
        return rval;                    \
    } while(0)

#undef  SET__OER_ADVANCE
#define SET__OER_ADVANCE(num_bytes)     \
    do {                                \
        size_t num = num_bytes;         \
        ptr = ((const char *)ptr) + num;\
        size -= num;                    \
        consumed_myself += num;         \
    } while(0)

/* The decoder of SET__ext_open_t for oer_open_type_get(). */
static asn_dec_rval_t
SET__ext_open_oer(const asn_codec_ctx_t *opt_codec_ctx,
                  const asn_TYPE_descriptor_t *std,
                  const asn_oer_constraints_t *constraints, void **sptr,
                  const void *ptr, size_t size) {
    SET__ext_open_t *c = (SET__ext_open_t *)*sptr;
    (void)std;
    (void)constraints;
    return OPEN_TYPE_oer_get(opt_codec_ctx, c->td, c->st, c->elm, ptr, size);
}

static void
SET__ext_open_free(const asn_TYPE_descriptor_t *std, void *sptr,
                   enum asn_struct_free_method method) {
    (void)std;
    (void)sptr;
    (void)method;
}

/* Decode the extension addition elm, an open type, from ptr (at its outer
 * length determinant); as oer_open_type_get(). */
static ssize_t
SET__ext_open_get_oer(const asn_codec_ctx_t *opt_codec_ctx,
                      const asn_TYPE_descriptor_t *td, void *st,
                      asn_TYPE_member_t *elm, const void *ptr, size_t size) {
    asn_TYPE_descriptor_t std;
    asn_TYPE_operation_t sop;
    SET__ext_open_t c;
    void *cp = &c;

    memset(&std, 0, sizeof(std));
    memset(&sop, 0, sizeof(sop));
    std.name = td->name;
    std.xml_tag = td->xml_tag;
    std.op = &sop;
    sop.oer_decoder = SET__ext_open_oer;
    sop.free_struct = SET__ext_open_free;
    c.td = td;
    c.st = st;
    c.elm = elm;
    return oer_open_type_get(opt_codec_ctx, &std, 0, &cp, ptr, size);
}

static asn_dec_rval_t
SET__decode_oer(const asn_codec_ctx_t *opt_codec_ctx,
                const asn_TYPE_descriptor_t *td,
                const asn_oer_constraints_t *constraints, void **struct_ptr,
                const void *ptr, size_t size) {
    const asn_SET_specifics_t *specs =
        (const asn_SET_specifics_t *)td->specifics;
    int has_extensions_bit = (specs->first_extension >= 0);
    size_t first_ext = has_extensions_bit ? (size_t)specs->first_extension : 0;
    size_t ext_end = has_extensions_bit ? SET__ext_end(td, specs) : 0;
    asn_dec_rval_t rval = {RC_OK, 0};
    size_t consumed_myself = 0;
    void *st = *struct_ptr;
    asn_struct_ctx_t *ctx;
    size_t *order = 0;
    size_t nroots = 0;
    size_t i;
    SET__open_t *pend = 0;    /* Open type members set aside */
    size_t npend = 0;

    (void)constraints;

    if(ASN__STACK_OVERFLOW_CHECK(opt_codec_ctx)) ASN__DECODE_FAILED;

    if(st == 0) {
        st = asn__struct_new(struct_ptr, specs->struct_size);
        if(st == 0) ASN__DECODE_FAILED;
    }
    ctx = (asn_struct_ctx_t *)((char *)st + specs->ctx_offset);
    asn__oer_budget_enter(opt_codec_ctx, struct_ptr, ctx);

    order = SET__root_order(td, &nroots);
    if(!order) ASN__DECODE_FAILED;

    switch(ctx->phase) {
    case 0: {
        /* X.696 16.2, 16.3: the preamble. */
        size_t preamble_bits = has_extensions_bit;
        asn_bit_data_t *preamble;

        for(i = 0; i < nroots; i++)
            if(td->elements[order[i]].optional) preamble_bits++;
        if(((preamble_bits + 7) >> 3) > size) SET__OER_RETURN(RC_WMORE);
        preamble = asn_bit_data_new_contiguous(ptr, preamble_bits);
        if(!preamble) SET__OER_RETURN(RC_FAIL);
        preamble->nboff = has_extensions_bit;
        ctx->ptr = preamble;
        SET__OER_ADVANCE((preamble_bits + 7) >> 3);
        ctx->phase = 1;
        ctx->step = 0;
    }
        /* Fall through */
    case 1:
        /* Root components, canonical order. */
        for(i = (size_t)ctx->step >> 1; i < nroots;
            i++, ctx->step = (ctx->step & ~1) + 2) {
            size_t edx = order[i];
            asn_TYPE_member_t *elm = &td->elements[edx];
            void *tmp_memb_ptr;
            void **memb_ptr2 = SET__oer_member_ptrptr(st, elm, &tmp_memb_ptr);

            if(!(ctx->step & 1)) {
                if(elm->optional) {
                    int32_t present = asn_get_few_bits(ctx->ptr, 1);
                    if(present < 0) SET__OER_RETURN(RC_FAIL);
                    if(present == 0) {
                        if(elm->default_value_set
                           && !(elm->flags & ATF_OPEN_TYPE)
                           && elm->default_value_set(memb_ptr2))
                            SET__OER_RETURN(RC_FAIL);
                        continue;
                    }
                }
                ctx->step |= 1; /* The member decoder is entered */
            }

            if(elm->flags & ATF_OPEN_TYPE) {
                /* Set it aside (a length-prefixed encoding), to decode it
                 * after the member its type depends on. */
                ssize_t skipped = oer_open_type_skip(ptr, size);
                if(skipped < 0) SET__OER_RETURN(RC_FAIL);
                if(skipped == 0) SET__OER_RETURN(RC_WMORE);
                if(!pend) {
                    pend = (SET__open_t *)CALLOC(td->elements_count,
                                                 sizeof(pend[0]));
                    if(!pend) SET__OER_RETURN(RC_FAIL);
                }
                pend[npend].edx = edx;
                pend[npend].ptr = ptr;
                pend[npend].size = (size_t)skipped;
                pend[npend].ext = 0;
                npend++;
                SET__OER_ADVANCE((size_t)skipped);
                ASN_SET_MKPRESENT((char *)st + specs->pres_offset, edx);
                continue;
            }

            if(SEQUENCE_outer_ref_set(elm, memb_ptr2, st)) SET__OER_RETURN(RC_FAIL);
            SEQUENCE_outer_late_mark(elm, memb_ptr2);
            if(!elm->type->op->oer_decoder) SET__OER_RETURN(RC_FAIL);
            rval = elm->type->op->oer_decoder(
                opt_codec_ctx, elm->type,
                elm->encoding_constraints.oer_constraints, memb_ptr2, ptr,
                size);
            switch(rval.code) {
            case RC_OK:
                if(elm->flags & ATF_OUTER_LATE) {
                    /* Its open types were skipped (the identifier may come
                     * later, in any order): decode it again when all the
                     * members are in */
                    if(!pend) {
                        pend = (SET__open_t *)CALLOC(td->elements_count,
                                                     sizeof(pend[0]));
                        if(!pend) SET__OER_RETURN(RC_FAIL);
                    }
                    pend[npend].edx = edx;
                    pend[npend].ptr = ptr;
                    pend[npend].size = rval.consumed;
                    pend[npend].ext = 3;
                    npend++;
                }
                SET__OER_ADVANCE(rval.consumed);
                ASN_SET_MKPRESENT((char *)st + specs->pres_offset, edx);
                break;
            case RC_WMORE:
                SET__OER_ADVANCE(rval.consumed);
                SET__OER_RETURN(RC_WMORE);
            default:
                SET__OER_RETURN(RC_FAIL);
            }
        }
        ctx->phase = 2;
        ctx->step = 0;
        /* Fall through */
    case 2: {
        /* X.696 16.4: the extension addition presence bitmap. */
        asn_bit_data_t *preamble = ctx->ptr;
        asn_bit_data_t *extadds;
        uint8_t unused_bits;
        size_t len = 0;
        ssize_t len_len;

        /* X.696 16.2.2 (18.1): the extension bit is bit 8 of the first
         * octet of the preamble. Reading the presence bits after it moved
         * ->buffer past whole octets; go back to the first one. */
        if(!has_extensions_bit
           || !(preamble->buffer[-(ptrdiff_t)((has_extensions_bit
                                               + preamble->moved
                                               - preamble->nboff) >> 3)]
                & 0x80)) {
            FREEMEM(ctx->ptr);
            ctx->ptr = 0;
            ctx->phase = 5;
            break;
        }

        len_len = oer_fetch_length(ptr, size, &len);
        if(len_len < 0) SET__OER_RETURN(RC_FAIL);
        if(len_len == 0) SET__OER_RETURN(RC_WMORE);
        if(len == 0) SET__OER_RETURN(RC_FAIL); /* 16.4.1 */
        if(len > size - len_len) SET__OER_RETURN(RC_WMORE);

        unused_bits = *((const uint8_t *)ptr + len_len);
        if(unused_bits > 7 || (unused_bits && len == 1))
            SET__OER_RETURN(RC_FAIL);
        extadds = asn_bit_data_new_contiguous((const uint8_t *)ptr + len_len
                                                  + 1,
                                              (len - 1) * 8 - unused_bits);
        if(!extadds) SET__OER_RETURN(RC_FAIL);
        FREEMEM(ctx->ptr);
        ctx->ptr = extadds;
        SET__OER_ADVANCE(len_len + len);
        ctx->phase = 3;
        ctx->step = (int)first_ext;
    }
        /* Fall through */
    case 3:
        /* Known extension additions, textual order. */
        for(; (size_t)ctx->step < ext_end; ctx->step++) {
            size_t edx = (size_t)ctx->step;
            asn_TYPE_member_t *elm = &td->elements[edx];
            void *tmp_memb_ptr;
            void **memb_ptr2 = SET__oer_member_ptrptr(st, elm, &tmp_memb_ptr);
            ssize_t ot_size;
            void *shell = 0; /* the member's structure before the call */

            switch(asn_get_few_bits(ctx->ptr, 1)) {
            case -1: /* The sender knows fewer additions */
            case 0:
                continue;
            case 1:
                break;
            default:
                SET__OER_RETURN(RC_FAIL);
            }
            if((elm->flags & ATF_OPEN_TYPE)
               || (IS_GROUP(elm) && SEQUENCE_group_needs_outer(elm))) {
                /* Set it aside, to decode it after the members its type
                 * depends on (any of them may follow it). A [[ ]] group
                 * with a component typed by one outside it likewise
                 * (X.682 10.10). */
                ssize_t skipped = oer_open_type_skip(ptr, size);
                if(skipped < 0) SET__OER_RETURN(RC_FAIL);
                if(skipped == 0) {
                    asn_get_undo(ctx->ptr, 1);
                    SET__OER_RETURN(RC_WMORE);
                }
                if(!pend) {
                    pend = (SET__open_t *)CALLOC(td->elements_count,
                                                 sizeof(pend[0]));
                    if(!pend) SET__OER_RETURN(RC_FAIL);
                }
                pend[npend].edx = edx;
                pend[npend].ptr = ptr;
                pend[npend].size = (size_t)skipped;
                pend[npend].ext = (elm->flags & ATF_OPEN_TYPE) ? 1 : 2;
                npend++;
                SET__OER_ADVANCE((size_t)skipped);
                ASN_SET_MKPRESENT((char *)st + specs->pres_offset, edx);
                continue;
            }
            if(SEQUENCE_outer_ref_set(elm, memb_ptr2, st))
                SET__OER_RETURN(RC_FAIL);
            if(elm->flags & ATF_POINTER) shell = *memb_ptr2;
            if((elm->flags & ATF_OUTER_LATE) && !IS_GROUP(elm)) {
                /* Its open types are skipped, it is decoded again when the
                 * id is in */
                if(!pend) {
                    pend = (SET__open_t *)CALLOC(td->elements_count,
                                                 sizeof(pend[0]));
                    if(!pend) SET__OER_RETURN(RC_FAIL);
                }
                SEQUENCE_outer_late_mark(elm, memb_ptr2);
            }
            ot_size = oer_open_type_get(
                opt_codec_ctx, elm->type,
                elm->encoding_constraints.oer_constraints, memb_ptr2, ptr,
                size);
            if(ot_size < 0) {
                /* If its decoder ran, it emptied the structure and dropped
                 * the pointer: the block is left to us. Otherwise the member
                 * keeps it. */
                if(!*memb_ptr2) {
                    FREEMEM(shell);
                    shell = 0;
                }
                SET__OER_RETURN(RC_FAIL);
            }
            if(ot_size == 0) {
                asn_get_undo(ctx->ptr, 1);
                SET__OER_RETURN(RC_WMORE);
            }
            if((elm->flags & ATF_OUTER_LATE) && !IS_GROUP(elm)) {
                pend[npend].edx = edx;
                pend[npend].ptr = ptr;
                pend[npend].size = (size_t)ot_size;
                pend[npend].ext = 4;
                npend++;
            }
            SET__OER_ADVANCE(ot_size);
            ASN_SET_MKPRESENT((char *)st + specs->pres_offset, edx);
        }
        ctx->phase = 4;
        ctx->step = 0;
        /* Fall through */
    case 4:
        /* Skip additions unknown to this version. */
        for(;;) {
            int bit = asn_get_few_bits(ctx->ptr, 1);
            ssize_t skipped;
            if(bit < 0) break;
            if(bit == 0) continue;
            skipped = oer_open_type_skip(ptr, size);
            if(skipped < 0) SET__OER_RETURN(RC_FAIL);
            if(skipped == 0) {
                asn_get_undo(ctx->ptr, 1);
                SET__OER_RETURN(RC_WMORE);
            }
            SET__OER_ADVANCE(skipped);
        }
        FREEMEM(ctx->ptr);
        ctx->ptr = 0;
        ctx->phase = 5;
        break;
    default:
        break;
    }

    /*
     * The open type members, now that all the members they depend on are in
     * (an identifier may be an extension addition, or come after the open
     * type in the canonical order).
     */
    /* The groups first: they may hold the identifier of an open type. */
    for(i = 0; i < npend; i++) {
        asn_TYPE_member_t *elm = &td->elements[pend[i].edx];
        void *gptr;
        void **gptr2;
        if(pend[i].ext != 2) continue;
        /* ATF_OUTER_LATE: skips its open types the first time */
        gptr = SEQUENCE_group_struct_first(elm, st);
        if(!gptr) SET__OER_RETURN(RC_FAIL);
        gptr2 = (elm->flags & ATF_POINTER)
                    ? (void **)((char *)st + elm->memb_offset)
                    : &gptr;
        if(oer_open_type_get(opt_codec_ctx, elm->type,
                             elm->encoding_constraints.oer_constraints, gptr2,
                             pend[i].ptr, pend[i].size) <= 0) {
            /* If its decoder ran, it emptied the group and dropped its
             * pointer (then the block is left to us) */
            if((elm->flags & ATF_POINTER) && !*gptr2) {
                FREEMEM(gptr);
                gptr = 0;
            }
            SET__OER_RETURN(RC_FAIL);
        }
    }
    /* The groups that skipped their open types, again, now that the
     * identifiers of all the groups are in (X.682 10.10). */
    for(i = 0; i < npend; i++) {
        asn_TYPE_member_t *elm = &td->elements[pend[i].edx];
        void *gptr;
        void *tmp;
        void **gptr2;
        if(pend[i].ext != 2 || !(elm->flags & ATF_OUTER_LATE)) continue;
        SEQUENCE_late_reset(elm, st, &tmp);
        gptr = SEQUENCE_group_struct(elm, st);
        if(!gptr) SET__OER_RETURN(RC_FAIL);
        gptr2 = (elm->flags & ATF_POINTER)
                    ? (void **)((char *)st + elm->memb_offset)
                    : &gptr;
        if(oer_open_type_get(opt_codec_ctx, elm->type,
                             elm->encoding_constraints.oer_constraints, gptr2,
                             pend[i].ptr, pend[i].size) <= 0) {
            /* If its decoder ran, it emptied the group and dropped its
             * pointer (then the block is left to us) */
            if((elm->flags & ATF_POINTER) && !*gptr2) {
                FREEMEM(gptr);
                gptr = 0;
            }
            SET__OER_RETURN(RC_FAIL);
        }
    }
    /* The members that hold open types selected by a member that came after
     * them, now that the ids are in. */
    for(i = 0; i < npend; i++) {
        asn_TYPE_member_t *elm = &td->elements[pend[i].edx];
        void *tmp;
        void **mp2;
        if(pend[i].ext != 3 && pend[i].ext != 4) continue;
        mp2 = SEQUENCE_late_reset(elm, st, &tmp);
        if(SEQUENCE_outer_ref_set(elm, mp2, st)) SET__OER_RETURN(RC_FAIL);
        if(pend[i].ext == 4) {
            /* An extension addition: wrapped as an open type */
            void *shell = (elm->flags & ATF_POINTER) ? *mp2 : 0;
            if(oer_open_type_get(opt_codec_ctx, elm->type,
                                 elm->encoding_constraints.oer_constraints,
                                 mp2, pend[i].ptr, pend[i].size) <= 0) {
                /* If its decoder ran, it emptied the structure and
                 * dropped the pointer: the block is left to us. Otherwise
                 * the member keeps it, to be freed with its holder. */
                if(!*mp2) {
                    FREEMEM(shell);
                    shell = 0;
                }
                SET__OER_RETURN(RC_FAIL);
            }
            continue;
        }
        rval = elm->type->op->oer_decoder(
            opt_codec_ctx, elm->type, elm->encoding_constraints.oer_constraints,
            mp2, pend[i].ptr, pend[i].size);
        if(rval.code != RC_OK) SET__OER_RETURN(RC_FAIL);
    }
    for(i = 0; i < npend; i++) {
        asn_TYPE_member_t *elm = &td->elements[pend[i].edx];
        if(pend[i].ext == 2 || pend[i].ext == 3 || pend[i].ext == 4)
            continue;
        if(pend[i].ext) {
            if(SET__ext_open_get_oer(opt_codec_ctx, td, st, elm, pend[i].ptr,
                                     pend[i].size) <= 0)
                SET__OER_RETURN(RC_FAIL);
        } else {
            rval = OPEN_TYPE_oer_get(opt_codec_ctx, td, st, elm, pend[i].ptr,
                                     pend[i].size);
            if(rval.code != RC_OK) SET__OER_RETURN(RC_FAIL);
        }
    }
    npend = 0;

    /* Fill DEFAULT in absent extension additions (they are pointers). */
    for(i = first_ext; i < ext_end; i++) {
        asn_TYPE_member_t *elm = &td->elements[i];
        void **memb_ptr2;
        if(!elm->default_value_set || !(elm->flags & ATF_POINTER)
           || (elm->flags & ATF_OPEN_TYPE))
            continue;
        memb_ptr2 = (void **)((char *)st + elm->memb_offset);
        if(*memb_ptr2) continue;
        if(elm->default_value_set(memb_ptr2)) SET__OER_RETURN(RC_FAIL);
    }

    if(!_SET_is_populated(td, st)) SET__OER_RETURN(RC_FAIL);

    if(SEQUENCE_FILL_OPEN(td, st)) SET__OER_RETURN(RC_FAIL);

    SET__OER_RETURN(RC_OK);
}

#undef SET__OER_RETURN
#undef SET__OER_ADVANCE

asn_dec_rval_t
SET_decode_oer(const asn_codec_ctx_t *opt_codec_ctx,
               const asn_TYPE_descriptor_t *td,
               const asn_oer_constraints_t *constraints, void **struct_ptr,
               const void *ptr, size_t size) {
    struct asn__oer_budget_s *budget =
        opt_codec_ctx ? opt_codec_ctx->oer_budget : 0;
    const size_t used = budget ? budget->used : 0;
    asn_dec_rval_t rval = SET__decode_oer(opt_codec_ctx, td, constraints,
                                          struct_ptr, ptr, size);
    /* What a restart gives up is not counted */
    if(rval.code == RC_WMORE && budget && SET__has_open(td))
        budget->used = used;
    return SET__restart(td, *struct_ptr, rval);
}

#endif /* ASN_DISABLE_OER_SUPPORT */


asn_TYPE_operation_t asn_OP_SET = {
	SET_free,
	SET_print,
	SET_compare,
	SET_decode_ber,
	SET_encode_der,
	SET_decode_xer,
	SET_encode_xer,
#ifdef ASN_DISABLE_OER_SUPPORT
    0,
    0,
#else
    SET_decode_oer,
    SET_encode_oer,
#endif /* ASN_DISABLE_OER_SUPPORT */
#ifdef ASN_DISABLE_PER_SUPPORT
	0,
	0,
	0,
	0,
#else
	SET_decode_uper,
	SET_encode_uper,
	SET_decode_aper,
	SET_encode_aper,
#endif /* ASN_DISABLE_PER_SUPPORT */
	SET_random_fill,
	0,	/* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
	SET_decode_jer,
	SET_encode_jer,
#else
	0,
	0,
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
	SET_default_cmp,
	0,	/* jer_produces_null */
	SET_encode_der
};


asn_random_fill_result_t
SET_random_fill(const asn_TYPE_descriptor_t *td, void **sptr,
                   const asn_encoding_constraints_t *constr,
                   size_t max_length) {
    const asn_SET_specifics_t *specs =
        (const asn_SET_specifics_t *)td->specifics;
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

    result_ok = SEQUENCE_random_fill_versions(
        ctx, td, st, max_length,
        specs->first_extension < 0 ? 0 : (size_t)specs->first_extension,
        specs->first_extension < 0 ? 0
        : specs->ext_end < td->elements_count ? specs->ext_end
                                              : td->elements_count);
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

