/*
 * Copyright (c) 2003-2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
/*
 * This file contains the declaration structure called "ASN.1 Type Definition",
 * which holds all information necessary for encoding and decoding routines.
 * This structure even contains pointer to these encoding and decoding routines
 * for each defined ASN.1 type.
 */
#ifndef	_CONSTR_TYPE_H_
#define	_CONSTR_TYPE_H_

#include <ber_tlv_length.h>
#include <ber_tlv_tag.h>

#ifdef __cplusplus
extern "C" {
#endif

struct asn_TYPE_descriptor_s;	/* Forward declaration */
struct asn_TYPE_member_s;	/* Forward declaration */

/*
 * This type provides the context information for various ASN.1 routines,
 * primarily ones doing decoding. A member _asn_ctx of this type must be
 * included into certain target language's structures, such as compound types.
 */
typedef struct asn_struct_ctx_s {
	signed int phase : 6;	/* Decoding phase */
	/* Elementary step of a phase: up to twice the number of members */
	signed int step : 26;
	int context;		/* Other context information */
	void *ptr;		/* Decoder-specific stuff (stack elements) */
	ber_tlv_len_t left;	/* Number of bytes left, -1 for indefinite */
} asn_struct_ctx_t;

#include <ber_decoder.h>	/* Basic Encoding Rules decoder */
#include <der_encoder.h>	/* Distinguished Encoding Rules encoder */
#include <xer_decoder.h>	/* Decoder of XER (XML, text) */
#include <xer_encoder.h>	/* Encoder into XER (XML, text) */
#include <per_decoder.h>	/* Packet Encoding Rules decoder */
#include <per_encoder.h>	/* Packet Encoding Rules encoder */
#include <constraints.h>	/* Subtype constraints support */
#include <asn_random_fill.h>	/* Random structures support */

#ifdef  ASN_DISABLE_OER_SUPPORT
typedef void (oer_type_decoder_f)(void);
typedef void (oer_type_encoder_f)(void);
typedef void asn_oer_constraints_t;
#else
#include <oer_decoder.h>	/* Octet Encoding Rules encoder */
#include <oer_encoder.h>	/* Octet Encoding Rules encoder */
#endif

/*
 * JER (X.697) type-operation declarations. They are UNCONDITIONAL, so that
 * asn_TYPE_operation_t and asn_encoding_constraints_t have the same layout
 * whether or not JER is compiled in (objects built either way can be mixed).
 * Hence no JER header is included here: jer_encoder.h and jer_decoder.h are
 * only present in builds that were generated with JER support.
 */

/*
 * Pre-computed JER constraints. Unconditional, so that generated tables
 * compile whether or not JER is enabled.
 */
typedef struct asn_jer_enum_text_s {
    asn_int_t value;
    const char *text;
} asn_jer_enum_text_t;

typedef struct asn_jer_constraints_s {
    ssize_t size;    /* -1 (no constraint) or >= 0 */
    const char *wire_name; /* Optional JER NAME override for members */
    unsigned int flags;    /* Instruction-specific flags */
    const asn_jer_enum_text_t *enum_text; /* TEXT map, terminated by a NULL text */
    /* UNWRAPPED CHOICE: for each alternative, the kinds of JSON value it
     * produces (ASN_JER_K_* bits), X.697 19.2.2. NULL otherwise. */
    const unsigned int *alt_kinds;
} asn_jer_constraints_t;

/* X.697 7.2.1 e): plain CONTAINING, with no ENCODED BY. */
#define ASN_JER_CONTAINING 0x04u
#define ASN_JER_BASE64 0x08u
/* The final UNWRAPPED (X.697 19), ARRAY (14) and OBJECT (17) instructions. */
#define ASN_JER_UNWRAPPED 0x10u
#define ASN_JER_ARRAY 0x20u
#define ASN_JER_OBJECT 0x40u
/* The kinds of JSON value (the bits of asn_jer_constraints_t.alt_kinds). */
#define ASN_JER_K_NULL 0x01u
#define ASN_JER_K_FALSE 0x02u
#define ASN_JER_K_TRUE 0x04u
#define ASN_JER_K_NUMBER 0x08u
#define ASN_JER_K_STRING 0x10u
#define ASN_JER_K_ARRAY 0x20u
#define ASN_JER_K_OBJECT 0x40u

/* Flags used by the jer_encode() and (*jer_type_encoder_f) */
enum jer_encoder_flags_e {
	/* Mode of encoding */
	JER_F	        = 0x01,	/* JER (pretty-printing) */
	JER_F_MINIFIED	= 0x02	/* JER (minified) */
};

/* Type of the type-specific JER decoder function. */
typedef asn_dec_rval_t(jer_type_decoder_f)(
    const asn_codec_ctx_t *opt_codec_ctx,
    const struct asn_TYPE_descriptor_s *type_descriptor,
    const struct asn_jer_constraints_s *constraints,
    void **struct_ptr,
    const void *buf_ptr, size_t size);

/* Type of the type-specific JER encoder function. */
typedef asn_enc_rval_t(jer_type_encoder_f)(
    const struct asn_TYPE_descriptor_s *type_descriptor,
    const struct asn_jer_constraints_s *constraints,
    const void *struct_ptr, /* Structure to be encoded */
    int ilevel,             /* Level of indentation */
    enum jer_encoder_flags_e jer_flags,
    asn_app_consume_bytes_f *consume_bytes_cb, /* Callback */
    void *app_key                              /* Arbitrary callback argument */
);

/*
 * Free the structure according to its specification.
 * Use one of ASN_STRUCT_{FREE,RESET,CONTENTS_ONLY} macros instead.
 * Do not use directly.
 */
enum asn_struct_free_method {
    ASFM_FREE_EVERYTHING,   /* free(struct_ptr) and underlying members */
    ASFM_FREE_UNDERLYING,   /* free underlying members */
    ASFM_FREE_UNDERLYING_AND_RESET   /* FREE_UNDERLYING + memset(0) */
};
typedef void (asn_struct_free_f)(
		const struct asn_TYPE_descriptor_s *type_descriptor,
		void *struct_ptr, enum asn_struct_free_method);

/*
 * Free the structure including freeing the memory pointed to by ptr itself.
 */
#define ASN_STRUCT_FREE(asn_DEF, ptr) \
    (asn_DEF).op->free_struct(&(asn_DEF), (ptr), ASFM_FREE_EVERYTHING)

/*
 * Free the memory used by the members of the structure without freeing the
 * the structure pointer itself.
 * ZERO-OUT the structure to the safe clean state.
 * (Retaining the pointer may be useful in case the structure is allocated
 *  statically or arranged on the stack, yet its elements are dynamic.)
 */
#define ASN_STRUCT_RESET(asn_DEF, ptr) \
    (asn_DEF).op->free_struct(&(asn_DEF), (ptr), ASFM_FREE_UNDERLYING_AND_RESET)

/*
 * Free memory used by the members of the structure without freeing
 * the structure pointer itself.
 * (Retaining the pointer may be useful in case the structure is allocated
 *  statically or arranged on the stack, yet its elements are dynamic.)
 * AVOID using it in the application code;
 * Use a safer ASN_STRUCT_RESET() instead.
 */
#define ASN_STRUCT_FREE_CONTENTS_ONLY(asn_DEF, ptr) \
    (asn_DEF).op->free_struct(&(asn_DEF), (ptr), ASFM_FREE_UNDERLYING)

/*
 * Print the structure according to its specification.
 */
typedef int(asn_struct_print_f)(
    const struct asn_TYPE_descriptor_s *type_descriptor,
    const void *struct_ptr,
    int level, /* Indentation level */
    asn_app_consume_bytes_f *callback, void *app_key);

/*
 * Compare two structs between each other.
 * Returns <0 if struct_A is "smaller" than struct_B, >0 if "greater",
 * and =0 if "equal to", for some type-specific, stable definition of
 * "smaller", "greater" and "equal to".
 */
typedef int (asn_struct_compare_f)(
		const struct asn_TYPE_descriptor_s *type_descriptor,
		const void *struct_A,
		const void *struct_B);

/*
 * Return the outmost tag of the type.
 * If the type is untagged CHOICE, the dynamic operation is performed.
 * NOTE: This function pointer type is only useful internally.
 * Do not use it in your application.
 */
typedef ber_tlv_tag_t (asn_outmost_tag_f)(
		const struct asn_TYPE_descriptor_s *type_descriptor,
		const void *struct_ptr, int tag_mode, ber_tlv_tag_t tag);
/* The instance of the above function type; used internally. */
asn_outmost_tag_f asn_TYPE_outmost_tag;

/*
 * Fetch the desired type of the Open Type based on the
 * Information Object Set driven constraints.
 */
typedef struct asn_type_selector_result_s {
    const struct asn_TYPE_descriptor_s *type_descriptor; /* Type encoded. */
    unsigned presence_index; /* Associated choice variant. */
    /* Selector of a value field (not an Open Type): the value the selected
     * row holds (asn_ioc_cell_t.value_sptr, of type_descriptor's type), the
     * constraint check compares the member with it. 0 when not known. With
     * a value_cmp of its own, what that needs as its second value. */
    const void *value_sptr;
    /* Set by the selector when a component it needs to read, the referenced
     * id, is absent (an OPTIONAL id not present, the extension addition
     * group, the OPTIONAL component or the CHOICE alternative on its path
     * not present). It tells "absent" from "an id that selects nothing"; a
     * value with the referencing component present and a referenced one
     * absent does not satisfy the constraint (X.682 10.18).
     * Appended last: initialisers of the older shape {0, 0, 0} still work. */
    unsigned id_absent;
    /* Set by the selector when the chain of structures from the open type up
     * to the one with the id reaches a link that is being decoded for the
     * first time (its _asn_outer holds OPEN_TYPE_outer_late, see
     * ATF_OUTER_LATE): the id may follow, the open type decoders skip the
     * value, to be decoded when the link is decoded again.
     * Appended last: initialisers of the older shapes still work. */
    unsigned late;
    /* Set by the selector when value_sptr requires a table-specific
     * comparator (e.g. an aioc__xer_value cell for a constructed value field,
     * or a REAL column with +/-0 / base-2 semantics). 0 means use
     * type_descriptor->op->compare_struct.
     * Appended last: initialisers of the older shapes still work. */
    int (*value_cmp)(const struct asn_TYPE_descriptor_s *td,
                     const void *a, const void *b);
} asn_type_selector_result_t;
/*
 * A selector gives this as value_cmp, with no value_sptr, when the rows it
 * selects have nothing for the field: no value of the member is permitted
 * (X.682 10.6 NOTE, 10.20). Never equal.
 */
int asn_no_permitted_value(const struct asn_TYPE_descriptor_s *td,
                           const void *a, const void *b);

/*
 * value_cmp of a selector whose constraint the member cannot violate: of an
 * extensible object set with no value of a UNIQUE field found in it (X.681
 * 12.9, E.2). For an open type presence_index still says what to decode.
 * Always equal.
 */
int asn_any_permitted_value(const struct asn_TYPE_descriptor_s *td,
                            const void *a, const void *b);

typedef asn_type_selector_result_t(asn_type_selector_f)(
    const struct asn_TYPE_descriptor_s *parent_type_descriptor,
    const void *parent_structure_ptr);

/*
 * value_cmp of an open type "CL.&val ({S}{@id})": value_sptr of its selector
 * is the value of the selected object in XER (X.682 10.6 b, 10.20). Non-zero
 * if the value of type td differs from it; 0 also if it cannot be read.
 */
int asn_xer_value_differs(const struct asn_TYPE_descriptor_s *td,
                          const void *value, const void *xer);

/*
 * The alternative of the open type member elm which the structure choice
 * holds, or 0: the one the selector sel names.
 */
void *asn_open_type_value(const struct asn_TYPE_member_s *elm,
                          const void *choice, asn_type_selector_result_t sel,
                          const struct asn_TYPE_descriptor_s **td);

/* Random filling: make the alternative the value of the object. 0 if done. */
int asn_open_type_set_value(const struct asn_TYPE_member_s *elm, void *choice,
                            asn_type_selector_result_t sel);

/*
 * A further table constraint of a component: the list of a component ends
 * with an entry of zeros. It has a component relation constraint (selector),
 * and for an open type `allowed`: a table of `alternatives` lines, one for each
 * alternative of the open type, of `rows` entries, one for each row of the
 * object set which has a type and which the selector can select (one entry
 * without a selector: a simple table constraint). 0: a value of this
 * alternative is refused. `key`: of a relation of a value field, the column of
 * the values which it selects from, for random filling. A further simple table
 * constraint of a value field is part of general_constraints.
 */
typedef struct asn_table_check_s {
    asn_type_selector_f *selector;
    const unsigned char *allowed;
    unsigned alternatives;
    unsigned rows;
    const struct asn_ioc_key_s *key;
    /* Whether the value v of the alternative satisfies the constraints of the
     * type of the row (X.682 10.20); absent: every value does */
    int (*is)(unsigned alternative, unsigned row,
              const struct asn_TYPE_descriptor_s *vtd, const void *v);
} asn_table_check_t;

/*
 * In `alternative` of asn_table_check_t.is, from random filling: first give
 * v what a check of a constructed type or an ENUMERATED can draw.
 */
#define ASN_TABLE_FILL 0x80000000u

/*
 * In asn_table_check_t.alternatives, -fopen-type-unknown: one more entry per
 * row follows allowed[], whether the row has a type which is no alternative.
 * Without it a value kept as received is not judged.
 */
#define ASN_TABLE_OTHER 0x80000000u

/*
 * Generalized functions for dealing with the speciic type.
 * May be directly invoked by applications.
 */
typedef struct asn_TYPE_operation_s {
    asn_struct_free_f *free_struct;     /* Free the structure */
    asn_struct_print_f *print_struct;   /* Human readable output */
    asn_struct_compare_f *compare_struct; /* Compare two structures */
    ber_type_decoder_f *ber_decoder;      /* Generic BER decoder */
    der_type_encoder_f *der_encoder;      /* Canonical DER encoder */
    xer_type_decoder_f *xer_decoder;      /* Generic XER decoder */
    xer_type_encoder_f *xer_encoder;      /* [Canonical] XER encoder */
    oer_type_decoder_f *oer_decoder;      /* Generic OER decoder */
    oer_type_encoder_f *oer_encoder;      /* Canonical OER encoder */
    per_type_decoder_f *uper_decoder;     /* Unaligned PER decoder */
    per_type_encoder_f *uper_encoder;     /* Unaligned PER encoder */
    per_type_decoder_f *aper_decoder;     /* Aligned PER decoder */
    per_type_encoder_f *aper_encoder;     /* Aligned PER encoder */
    asn_random_fill_f *random_fill;       /* Initialize with a random value */
    asn_outmost_tag_f *outmost_tag;       /* <optional, internal> */
    /* Added after outmost_tag to keep the layout of the members above. */
    jer_type_decoder_f *jer_decoder;      /* Generic JER decoder */
    jer_type_encoder_f *jer_encoder;      /* Generic JER encoder */
    asn_struct_compare_f *default_cmp;    /* Compare value against DEFAULT */
    unsigned jer_produces_null : 1;       /* Produces JSON null (X.697 27.3.4) */
    /*
     * Equal to der_encoder in the tables whose encoder knows
     * asn__der_pass_cb (der_encoder.h), else 0.
     */
    der_type_encoder_f *der_lengths_encoder;
} asn_TYPE_operation_t;

/*
 * A constraints tuple specifying both the OER and PER constraints.
 */
typedef struct asn_encoding_constraints_s {
    const struct asn_oer_constraints_s *oer_constraints;
    const struct asn_per_constraints_s *per_constraints;
    asn_constr_check_f *general_constraints;
    /* Added after general_constraints to keep the layout above. */
    const struct asn_jer_constraints_s *jer_constraints;
    /* Added after jer_constraints, left out (zero) when there is none: the
     * column of an object set that the value of a component with a simple
     * table constraint is drawn from by random filling. */
    const struct asn_ioc_key_s *ioc_key;
    /* Added after ioc_key, left out (zero) when there is none: the part of
     * general_constraints that checks the WITH COMPONENT(S) constraints
     * (X.680 51.8) of the type, which random filling repeats a draw for
     * (it draws the components one by one, a value that breaks them is not
     * a value of the type). */
    asn_constr_check_f *inner_constraints;
} asn_encoding_constraints_t;

/*
 * The definitive description of the destination language's structure.
 */
typedef struct asn_TYPE_descriptor_s {
    const char *name;       /* A name of the ASN.1 type. "" in some cases. */
    const char *xml_tag;    /* Name used in XML tag */

    /*
     * Generalized functions for dealing with the specific type.
     * May be directly invoked by applications.
     */
    asn_TYPE_operation_t *op;

    /***********************************************************************
     * Internally useful members. Not to be used by applications directly. *
     **********************************************************************/

    /*
     * Tags that are expected to occur.
     */
    const ber_tlv_tag_t *tags;      /* Effective tags sequence for this type */
    unsigned tags_count;            /* Number of tags which are expected */
    const ber_tlv_tag_t *all_tags;  /* Every tag for BER/containment */
    unsigned all_tags_count;        /* Number of tags */

    /* OER, PER, and general constraints */
    asn_encoding_constraints_t encoding_constraints;

    /*
     * An ASN.1 production type members (members of SEQUENCE, SET, CHOICE).
     */
    struct asn_TYPE_member_s *elements;
    unsigned elements_count;

    /*
     * Additional information describing the type, used by appropriate
     * functions above.
     */
    const void *specifics;
} asn_TYPE_descriptor_t;

/*
 * This type describes an element of the constructed type,
 * i.e. SEQUENCE, SET, CHOICE, etc.
 */
  enum asn_TYPE_flags_e {
    ATF_NOFLAGS,
    ATF_POINTER = 0x01,   /* Represented by the pointer */
    ATF_OPEN_TYPE = 0x02, /* Open Type */
    ATF_ANY_TYPE = 0x04,  /* ANY type (deprecated!) */
    ATF_EXTENSION_GROUP = 0x08, /* A [[ ]] group: its components are encoded as
                                  components of the holder (BER, DER, XER, JER) */
    ATF_GROUP_OUTER = 0x10, /* With ATF_EXTENSION_GROUP: a component of the
                              group has its type selected by a component
                              outside it (X.682 10.10); see
                              SEQUENCE_group_set_outer() */
    ATF_OUTER_REF = 0x20, /* The member's type is a SEQUENCE, SET, CHOICE,
                              SET OF or SEQUENCE OF that lies between an open
                              type and the type that has the component its
                              type is selected by (X.682 10.10): its structure
                              has the member "const void *_asn_outer" right
                              before its asn_struct_ctx_t, set by the decoder
                              of the type that holds it before it decodes this
                              member, see SEQUENCE_outer_ref_set() */
    ATF_OUTER_LATE = 0x40, /* With ATF_OUTER_REF: the type selected by a
                              component of the holder that may follow this
                              member (declared after it, or a SET) holds an
                              open type below this member. The decoder of the
                              holder decodes the member twice: first with
                              _asn_outer = OPEN_TYPE_outer_late (the open
                              types below are skipped), and again, from the
                              same encoding, when all the members are in */
    ATF_OPTIONAL_ADDITION = 0x80, /* A single extension addition marked
                              OPTIONAL: it may be absent while a later one is
                              present (X.680 25.15). Without the flag (also
                              in the code of an older asn1c) the random fill
                              takes it to be possibly mandatory */
    ATF_OPEN_DEFAULTS = 0x100 /* On the first member of a SEQUENCE or SET:
                              an open type of it, or of a type written in
                              it, has a DEFAULT which decoders fill in.
                              Without the flag nothing is looked for */
  };
typedef struct asn_TYPE_member_s {
    enum asn_TYPE_flags_e flags; /* Element's presentation flags */
    unsigned optional;      /* Following optional members, including current */
    unsigned memb_offset;   /* Offset of the element */
    ber_tlv_tag_t tag;      /* Outmost (most immediate) tag */
    int tag_mode;           /* IMPLICIT/no/EXPLICIT tag at current level */
    asn_TYPE_descriptor_t *type;            /* Member type descriptor */
    asn_type_selector_f *type_selector;     /* IoS runtime type selector */
    asn_encoding_constraints_t encoding_constraints;
    int (*default_value_cmp)(const void *sptr); /* Compare DEFAULT <value> */
    int (*default_value_set)(void **sptr);      /* Set DEFAULT <value> */
    const char *name; /* ASN.1 identifier of the element */
} asn_TYPE_member_t;

/*
 * BER tag to element number mapping.
 */
/*
 * A tag of -1 marks a member without a tag of its own (untagged CHOICE, ANY,
 * open type). [PRIVATE 4611686018427387903] has the same bits: such a member
 * has a tagging mode, or its type has the tag.
 */
#define ASN_MEMBER_UNTAGGED(elm)                        \
    ((elm)->tag == (ber_tlv_tag_t)-1 && !(elm)->tag_mode \
     && !(elm)->type->tags_count)

typedef struct asn_TYPE_tag2member_s {
    ber_tlv_tag_t el_tag;   /* Outmost tag of the member */
    unsigned el_no;         /* Index of the associated member, base 0 */
    int toff_first;         /* First occurence of the el_tag, relative */
    int toff_last;          /* Last occurence of the el_tag, relative */
} asn_TYPE_tag2member_t;

/*
 * This function prints out the contents of the target language's structure
 * (struct_ptr) into the file pointer (stream) in human readable form.
 * RETURN VALUES:
 * 	 0: The structure is printed.
 * 	-1: Problem dumping the structure.
 * (See also xer_fprint() in xer_encoder.h)
 */
int asn_fprint(FILE *stream, /* Destination stream descriptor */
               const asn_TYPE_descriptor_t *td, /* ASN.1 type descriptor */
               const void *struct_ptr);         /* Structure to be printed */

/*
 * Compare a structure against a DEFAULT value built from module text,
 * applying GeneralizedTime_default_cmp / UTCTime_default_cmp to any time
 * values inside it.
 */
int asn_default_cmp(const asn_TYPE_descriptor_t *td, const void *vptr,
                    const void *def_ptr);

#ifdef __cplusplus
}
#endif

#endif	/* _CONSTR_TYPE_H_ */
