/*
 * A Module definition structure used by the ASN.1 parser.
 */
#ifndef	ASN1_PARSER_MODULE_H
#define	ASN1_PARSER_MODULE_H

struct asn1p_module_s;

/*
 * A simple container for several modules.
 */
typedef struct asn1p_s {
	TQ_HEAD(struct asn1p_module_s)	modules;
} asn1p_t;

asn1p_t *asn1p_new(void);
void asn1p_delete(asn1p_t *asn);

enum asn1p_jer_target_kind {
    A1J_TARGET_ALL,
    A1J_TARGET_CHOICE,
    A1J_TARGET_ENUMERATED,
    A1J_TARGET_OCTET_STRING,
    A1J_TARGET_SEQUENCE,
    A1J_TARGET_SET_OF,
    A1J_TARGET_IMPORTS
};

enum asn1p_jer_kind {
    A1J_NAME, A1J_TEXT, A1J_UNWRAPPED, A1J_ARRAY, A1J_OBJECT, A1J_KIND_COUNT
};
enum asn1p_jer_case {
    A1J_LITERAL, A1J_CAPITALIZED, A1J_UPPERCASED, A1J_UPPERCAMELCASED,
    A1J_LOWERCASED, A1J_LOWERCAMELCASED
};

struct asn1p_ref_s;

struct asn1p_jer_strpart {
    char *literal;
    struct asn1p_ref_s *ref;
    struct asn1p_jer_strpart *next;
};

struct asn1p_jer_change {
    enum asn1p_jer_case casing;
    char *literal;
    struct asn1p_jer_strpart *parts;
    char *identifier;  /* NULL is ALL in TEXT, or the component for NAME. */
    struct asn1p_jer_change *next;
};

struct asn1p_jer_instruction {
    unsigned refs;
    enum asn1p_jer_kind kind;
    int negate;
    struct asn1p_jer_change *changes;
};

struct asn1p_jer_prefix {
    struct asn1p_jer_instruction *instructions[A1J_KIND_COUNT];
};

/* The kinds of JSON value that a type can produce (X.697 19.2.2). */
#define A1JK_NULL   0x01u
#define A1JK_FALSE  0x02u
#define A1JK_TRUE   0x04u
#define A1JK_NUMBER 0x08u
#define A1JK_STRING 0x10u
#define A1JK_ARRAY  0x20u
#define A1JK_OBJECT 0x40u

struct asn1p_jer_instruction *asn1p_jer_retain(struct asn1p_jer_instruction *);
void asn1p_jer_release(struct asn1p_jer_instruction *);
void asn1p_jer_set(struct asn1p_jer_prefix *, struct asn1p_jer_instruction *);
void asn1p_jer_clear(struct asn1p_jer_prefix *);
extern const char *const asn1p_jer_case_names[];
extern const char *const asn1p_jer_instruction_names[];

struct asn1p_jer_target {
    enum asn1p_jer_target_kind kind;
    int base64;
    struct asn1p_jer_instruction *instruction;
    char *from_module;
    struct asn1p_jer_target *next;
};

void asn1p_jer_targets_free(struct asn1p_jer_target *);

struct genhash_s;   /* Forward declaration */

/*
 * Flags specific to a module.
 */
typedef enum asn1p_module_flags {
	MSF_NOFLAGS,
	MSF_unk_INSTRUCTIONS		= 0x001,
	MSF_TAG_INSTRUCTIONS		= 0x002,
	MSF_XER_INSTRUCTIONS		= 0x004,
	MSF_JER_INSTRUCTIONS		= 0x008,
	MSF_EXPLICIT_TAGS		= 0x010,
	MSF_IMPLICIT_TAGS		= 0x020,
	MSF_AUTOMATIC_TAGS		= 0x040,
	MSF_EXTENSIBILITY_IMPLIED	= 0x100,
} asn1p_module_flags_e;
#define	MSF_MASK_INSTRUCTIONS		0x0f
#define	MSF_MASK_TAGS			0xf0

/*
 * === EXAMPLE ===
 * MySyntax DEFINITIONS AUTOMATIC TAGS ::=
 * BEGIN
 * ...
 * END
 * === EOF ===
 */
typedef struct asn1p_module_s {

	/*
	 * Human-readable module reference.
	 */
	char *ModuleName;   /* Must be the first field */

	/*
	 * The name of the module in the names which the compiler gives, when
	 * it is not ModuleName: another module has that name, with another
	 * OID.  NULL: ModuleName.
	 */
	char *OutputName;
	/* ModuleName as written, while OutputName stands in for it (Go) */
	char *WrittenName;

	/*
	 * Name of the source file.
	 */
	char *source_file_name;

	/*
	 * Unique module identifier, OID.
	 */
	asn1p_oid_t *module_oid;	/* Optional OID of the module */

	/*
	 * Module flags.
	 */
    struct asn1p_jer_target *jer_targets;
    int has_jer_prefix;
	asn1p_module_flags_e module_flags;	/* AUTOMATIC TAGS? */

	/*
	 * List of everything that this module EXPORTS.
	 */
	TQ_HEAD(struct asn1p_xports_s)	exports;

	/*
	 * List of everything that this module IMPORTS.
	 */
	TQ_HEAD(struct asn1p_xports_s)	imports;

	/*
	 * List of everything that this module defines itself.
	 */
	TQ_HEAD(struct asn1p_expr_s)	members;   /* Do not access directly */
    struct genhash_s *members_hash;

	/*
	 * Next module in the list.
	 */
	TQ_ENTRY(struct asn1p_module_s)
		mod_next;

	/* All modules */
	asn1p_t *asn1p;

	/*
	 * Internally useful properties.
	 */
	enum {
	  MT_STANDARD_MODULE = 0x01,	/* Module came from standard-modules */
	} _tags;
} asn1p_module_t;

/* The name by which ASN.1 text refers to the module */
static inline const char *
asn1p_module_written_name(const asn1p_module_t *mod) {
	return mod->WrittenName ? mod->WrittenName : mod->ModuleName;
}

/* The name of the module in the names which the compiler gives (OutputName) */
static inline const char *
asn1p_module_name_of(const asn1p_module_t *mod) {
	return mod->OutputName ? mod->OutputName : mod->ModuleName;
}

/*
 * Constructor and destructor.
 */
asn1p_module_t *asn1p_module_new(void);
void asn1p_module_free(asn1p_module_t *mod);

void asn1p_module_move_members(asn1p_module_t *to, asn1p_module_t *from);
void asn1p_module_member_add(asn1p_module_t *mod, struct asn1p_expr_s *expr);


#endif	/* ASN1_PARSER_MODULE_H */
