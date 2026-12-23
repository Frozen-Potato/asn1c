/*-
 * The CHARACTER STRING type (X.680 44, [UNIVERSAL 29]).
 * Redistribution and modifications are permitted subject to BSD license.
 * See CHARACTER_STRING.h.
 */
#include <asn_internal.h>
#include <CHARACTER_STRING.h>

#ifndef ASN_DISABLE_OER_SUPPORT
static asn_oer_constraints_t asn_OER_CHARACTER_STRING_identification_constr CC_NOTUSED = {
    { 0, 0 },
    -1};
#define CHARACTER_STRING__OER_identification &asn_OER_CHARACTER_STRING_identification_constr
#else
#define CHARACTER_STRING__OER_identification 0
#endif
#ifndef ASN_DISABLE_PER_SUPPORT
static asn_per_constraints_t asn_PER_CHARACTER_STRING_identification_constr CC_NOTUSED = {
    { APC_CONSTRAINED,   3,  3,  0,  5 }    /* (0..5) */,
    { APC_UNCONSTRAINED,    -1, -1,  0,  0 },
    0, 0    /* No PER value map */
};
#define CHARACTER_STRING__PER_identification &asn_PER_CHARACTER_STRING_identification_constr
#else
#define CHARACTER_STRING__PER_identification 0
#endif
static asn_TYPE_member_t asn_MBR_CHARACTER_STRING_syntaxes[] = {
    { ATF_NOFLAGS, 0, offsetof(struct CHARACTER_STRING__identification__syntaxes, abstract),
        (ASN_TAG_CLASS_CONTEXT | (0 << 2)),
        -1, /* IMPLICIT tag at current level */
        &asn_DEF_OBJECT_IDENTIFIER,
        0,
        { 0, 0, 0, 0, 0, 0 },
        0, 0, /* No default value */
        "abstract"
        },
    { ATF_NOFLAGS, 0, offsetof(struct CHARACTER_STRING__identification__syntaxes, transfer),
        (ASN_TAG_CLASS_CONTEXT | (1 << 2)),
        -1, /* IMPLICIT tag at current level */
        &asn_DEF_OBJECT_IDENTIFIER,
        0,
        { 0, 0, 0, 0, 0, 0 },
        0, 0, /* No default value */
        "transfer"
        },
};
static const ber_tlv_tag_t asn_DEF_CHARACTER_STRING_syntaxes_tags[] = {
    (ASN_TAG_CLASS_CONTEXT | (0 << 2)),
    (ASN_TAG_CLASS_UNIVERSAL | (16 << 2))
};
static const asn_TYPE_tag2member_t asn_MAP_CHARACTER_STRING_syntaxes_tag2el[] = {
    { (ASN_TAG_CLASS_CONTEXT | (0 << 2)), 0, 0, 0 }, /* abstract */
    { (ASN_TAG_CLASS_CONTEXT | (1 << 2)), 1, 0, 0 } /* transfer */
};
static asn_SEQUENCE_specifics_t asn_SPC_CHARACTER_STRING_syntaxes_specs = {
    sizeof(struct CHARACTER_STRING__identification__syntaxes),
    offsetof(struct CHARACTER_STRING__identification__syntaxes, _asn_ctx),
    asn_MAP_CHARACTER_STRING_syntaxes_tag2el,
    2,  /* Count of tags in the map */
    0, 0, 0,    /* Optional elements (not needed) */
    -1, /* First extension addition */
};
static asn_TYPE_descriptor_t asn_DEF_CHARACTER_STRING_syntaxes = {
    "syntaxes",
    "syntaxes",
    &asn_OP_SEQUENCE,
    asn_DEF_CHARACTER_STRING_syntaxes_tags,
    sizeof(asn_DEF_CHARACTER_STRING_syntaxes_tags)
        /sizeof(asn_DEF_CHARACTER_STRING_syntaxes_tags[0]) - 1, /* 1 */
    asn_DEF_CHARACTER_STRING_syntaxes_tags,   /* Same as above */
    sizeof(asn_DEF_CHARACTER_STRING_syntaxes_tags)
        /sizeof(asn_DEF_CHARACTER_STRING_syntaxes_tags[0]), /* 2 */
    { 0, 0, SEQUENCE_constraint, 0, 0, 0 },
    asn_MBR_CHARACTER_STRING_syntaxes,
    2,  /* Elements count */
    &asn_SPC_CHARACTER_STRING_syntaxes_specs  /* Additional specs */
};

static asn_TYPE_member_t asn_MBR_CHARACTER_STRING_context_negotiation[] = {
    { ATF_NOFLAGS, 0, offsetof(struct CHARACTER_STRING__identification__context_negotiation, presentation_context_id),
        (ASN_TAG_CLASS_CONTEXT | (0 << 2)),
        -1, /* IMPLICIT tag at current level */
        &asn_DEF_INTEGER,
        0,
        { 0, 0, 0, 0, 0, 0 },
        0, 0, /* No default value */
        "presentation-context-id"
        },
    { ATF_NOFLAGS, 0, offsetof(struct CHARACTER_STRING__identification__context_negotiation, transfer_syntax),
        (ASN_TAG_CLASS_CONTEXT | (1 << 2)),
        -1, /* IMPLICIT tag at current level */
        &asn_DEF_OBJECT_IDENTIFIER,
        0,
        { 0, 0, 0, 0, 0, 0 },
        0, 0, /* No default value */
        "transfer-syntax"
        },
};
static const ber_tlv_tag_t asn_DEF_CHARACTER_STRING_context_negotiation_tags[] = {
    (ASN_TAG_CLASS_CONTEXT | (3 << 2)),
    (ASN_TAG_CLASS_UNIVERSAL | (16 << 2))
};
static const asn_TYPE_tag2member_t asn_MAP_CHARACTER_STRING_context_negotiation_tag2el[] = {
    { (ASN_TAG_CLASS_CONTEXT | (0 << 2)), 0, 0, 0 }, /* presentation-context-id */
    { (ASN_TAG_CLASS_CONTEXT | (1 << 2)), 1, 0, 0 } /* transfer-syntax */
};
static asn_SEQUENCE_specifics_t asn_SPC_CHARACTER_STRING_context_negotiation_specs = {
    sizeof(struct CHARACTER_STRING__identification__context_negotiation),
    offsetof(struct CHARACTER_STRING__identification__context_negotiation, _asn_ctx),
    asn_MAP_CHARACTER_STRING_context_negotiation_tag2el,
    2,  /* Count of tags in the map */
    0, 0, 0,    /* Optional elements (not needed) */
    -1, /* First extension addition */
};
static asn_TYPE_descriptor_t asn_DEF_CHARACTER_STRING_context_negotiation = {
    "context-negotiation",
    "context-negotiation",
    &asn_OP_SEQUENCE,
    asn_DEF_CHARACTER_STRING_context_negotiation_tags,
    sizeof(asn_DEF_CHARACTER_STRING_context_negotiation_tags)
        /sizeof(asn_DEF_CHARACTER_STRING_context_negotiation_tags[0]) - 1, /* 1 */
    asn_DEF_CHARACTER_STRING_context_negotiation_tags,    /* Same as above */
    sizeof(asn_DEF_CHARACTER_STRING_context_negotiation_tags)
        /sizeof(asn_DEF_CHARACTER_STRING_context_negotiation_tags[0]), /* 2 */
    { 0, 0, SEQUENCE_constraint, 0, 0, 0 },
    asn_MBR_CHARACTER_STRING_context_negotiation,
    2,  /* Elements count */
    &asn_SPC_CHARACTER_STRING_context_negotiation_specs   /* Additional specs */
};

static asn_TYPE_member_t asn_MBR_CHARACTER_STRING_identification[] = {
    { ATF_NOFLAGS, 0, offsetof(struct CHARACTER_STRING__identification, choice.syntaxes),
        (ASN_TAG_CLASS_CONTEXT | (0 << 2)),
        0,
        &asn_DEF_CHARACTER_STRING_syntaxes,
        0,
        { 0, 0, 0, 0, 0, 0 },
        0, 0, /* No default value */
        "syntaxes"
        },
    { ATF_NOFLAGS, 0, offsetof(struct CHARACTER_STRING__identification, choice.syntax),
        (ASN_TAG_CLASS_CONTEXT | (1 << 2)),
        -1, /* IMPLICIT tag at current level */
        &asn_DEF_OBJECT_IDENTIFIER,
        0,
        { 0, 0, 0, 0, 0, 0 },
        0, 0, /* No default value */
        "syntax"
        },
    { ATF_NOFLAGS, 0, offsetof(struct CHARACTER_STRING__identification, choice.presentation_context_id),
        (ASN_TAG_CLASS_CONTEXT | (2 << 2)),
        -1, /* IMPLICIT tag at current level */
        &asn_DEF_INTEGER,
        0,
        { 0, 0, 0, 0, 0, 0 },
        0, 0, /* No default value */
        "presentation-context-id"
        },
    { ATF_NOFLAGS, 0, offsetof(struct CHARACTER_STRING__identification, choice.context_negotiation),
        (ASN_TAG_CLASS_CONTEXT | (3 << 2)),
        0,
        &asn_DEF_CHARACTER_STRING_context_negotiation,
        0,
        { 0, 0, 0, 0, 0, 0 },
        0, 0, /* No default value */
        "context-negotiation"
        },
    { ATF_NOFLAGS, 0, offsetof(struct CHARACTER_STRING__identification, choice.transfer_syntax),
        (ASN_TAG_CLASS_CONTEXT | (4 << 2)),
        -1, /* IMPLICIT tag at current level */
        &asn_DEF_OBJECT_IDENTIFIER,
        0,
        { 0, 0, 0, 0, 0, 0 },
        0, 0, /* No default value */
        "transfer-syntax"
        },
    { ATF_NOFLAGS, 0, offsetof(struct CHARACTER_STRING__identification, choice.fixed),
        (ASN_TAG_CLASS_CONTEXT | (5 << 2)),
        -1, /* IMPLICIT tag at current level */
        &asn_DEF_NULL,
        0,
        { 0, 0, 0, 0, 0, 0 },
        0, 0, /* No default value */
        "fixed"
        },
};
static const asn_TYPE_tag2member_t asn_MAP_CHARACTER_STRING_identification_tag2el[] = {
    { (ASN_TAG_CLASS_CONTEXT | (0 << 2)), 0, 0, 0 }, /* syntaxes */
    { (ASN_TAG_CLASS_CONTEXT | (1 << 2)), 1, 0, 0 }, /* syntax */
    { (ASN_TAG_CLASS_CONTEXT | (2 << 2)), 2, 0, 0 }, /* presentation-context-id */
    { (ASN_TAG_CLASS_CONTEXT | (3 << 2)), 3, 0, 0 }, /* context-negotiation */
    { (ASN_TAG_CLASS_CONTEXT | (4 << 2)), 4, 0, 0 }, /* transfer-syntax */
    { (ASN_TAG_CLASS_CONTEXT | (5 << 2)), 5, 0, 0 } /* fixed */
};
static asn_CHOICE_specifics_t asn_SPC_CHARACTER_STRING_identification_specs = {
    sizeof(struct CHARACTER_STRING__identification),
    offsetof(struct CHARACTER_STRING__identification, _asn_ctx),
    offsetof(struct CHARACTER_STRING__identification, present),
    sizeof(((struct CHARACTER_STRING__identification *)0)->present),
    asn_MAP_CHARACTER_STRING_identification_tag2el,
    6,  /* Count of tags in the map */
    0, 0,
    -1  /* Extensions start */
};
static asn_TYPE_descriptor_t asn_DEF_CHARACTER_STRING_identification = {
    "identification",
    "identification",
    &asn_OP_CHOICE,
    0,  /* No effective tags (pointer) */
    0,  /* No effective tags (count) */
    0,  /* No tags (pointer) */
    0,  /* No tags (count) */
    { CHARACTER_STRING__OER_identification, CHARACTER_STRING__PER_identification, CHOICE_constraint, 0, 0, 0 },
    asn_MBR_CHARACTER_STRING_identification,
    6,  /* Elements count */
    &asn_SPC_CHARACTER_STRING_identification_specs    /* Additional specs */
};

asn_TYPE_member_t asn_MBR_CHARACTER_STRING[2] = {
    { ATF_NOFLAGS, 0, offsetof(struct CHARACTER_STRING, identification),
        (ASN_TAG_CLASS_CONTEXT | (0 << 2)),
        +1, /* EXPLICIT tag at current level */
        &asn_DEF_CHARACTER_STRING_identification,
        0,
        { 0, 0, 0, 0, 0, 0 },
        0, 0, /* No default value */
        "identification"
        },
    { ATF_NOFLAGS, 0, offsetof(struct CHARACTER_STRING, string_value),
        (ASN_TAG_CLASS_CONTEXT | (2 << 2)),
        -1, /* IMPLICIT tag at current level */
        &asn_DEF_OCTET_STRING,
        0,
        { 0, 0, 0, 0, 0, 0 },
        0, 0, /* No default value */
        "string-value"
        },
};
static const ber_tlv_tag_t asn_DEF_CHARACTER_STRING_tags[] = {
    (ASN_TAG_CLASS_UNIVERSAL | (29 << 2))
};
static const asn_TYPE_tag2member_t asn_MAP_CHARACTER_STRING_tag2el[] = {
    { (ASN_TAG_CLASS_CONTEXT | (0 << 2)), 0, 0, 0 }, /* identification */
    { (ASN_TAG_CLASS_CONTEXT | (2 << 2)), 1, 0, 0 } /* string-value */
};
asn_SEQUENCE_specifics_t asn_SPC_CHARACTER_STRING_specs = {
    sizeof(struct CHARACTER_STRING),
    offsetof(struct CHARACTER_STRING, _asn_ctx),
    asn_MAP_CHARACTER_STRING_tag2el,
    2,  /* Count of tags in the map */
    0, 0, 0,    /* Optional elements (not needed) */
    -1, /* First extension addition */
};
asn_TYPE_operation_t asn_OP_CHARACTER_STRING = {
    SEQUENCE_free,
    SEQUENCE_print,
    SEQUENCE_compare,
    SEQUENCE_decode_ber,
    SEQUENCE_encode_der,
    SEQUENCE_decode_xer,
    SEQUENCE_encode_xer,
#ifdef ASN_DISABLE_OER_SUPPORT
    0,
    0,
#else
    SEQUENCE_decode_oer,
    SEQUENCE_encode_oer,
#endif  /* ASN_DISABLE_OER_SUPPORT */
#ifdef ASN_DISABLE_PER_SUPPORT
    0, 0, 0, 0,
#else
    SEQUENCE_decode_uper,
    SEQUENCE_encode_uper,
    SEQUENCE_decode_aper,
    SEQUENCE_encode_aper,
#endif  /* ASN_DISABLE_PER_SUPPORT */
    SEQUENCE_random_fill,
    0,  /* Use generic outmost tag fetcher */
#if !defined(ASN_DISABLE_JER_SUPPORT)
    SEQUENCE_decode_jer,
    SEQUENCE_encode_jer
#else
    0,
    0
#endif  /* !defined(ASN_DISABLE_JER_SUPPORT) */
};

/* The XML tag name of CHARACTER STRING without a name is SEQUENCE (X.680 12.36) */
asn_TYPE_descriptor_t asn_DEF_CHARACTER_STRING = {
    "CHARACTER STRING",
    "SEQUENCE",
    &asn_OP_CHARACTER_STRING,
    asn_DEF_CHARACTER_STRING_tags,
    1,
    asn_DEF_CHARACTER_STRING_tags,
    1,
    { 0, 0, SEQUENCE_constraint, 0, 0, 0 },
    asn_MBR_CHARACTER_STRING,
    2,  /* Elements count */
    &asn_SPC_CHARACTER_STRING_specs
};
