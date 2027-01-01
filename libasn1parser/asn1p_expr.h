/*
 * A collection of data members of unspecified types.
 */
#ifndef	ASN1_PARSER_EXPR_H
#define	ASN1_PARSER_EXPR_H

/*
 * Meta type of the ASN expression.
 */
typedef enum asn1p_expr_meta {
	AMT_INVALID,
	AMT_TYPE,		/* Type1 ::= INTEGER */
	AMT_TYPEREF,		/* Type2 ::= Type1 */
	AMT_VALUE,		/* value1 Type1 ::= 1 */
	AMT_VALUESET,		/* ValueSet Type1 ::= { value1 } */
	AMT_OBJECT,		/* object CLASS ::= {...} */
	AMT_OBJECTCLASS,	/* FUNCTION ::= CLASS {...} */
	AMT_OBJECTFIELD,	/* ... */
	AMT_EXPR_META_MAX
} asn1p_expr_meta_e;

/*
 * ASN type of the expression.
 */
typedef enum asn1p_expr_type {
	/*
	 * Internal types.
	 */
	A1TC_INVALID,		/* Invalid type */
	A1TC_REFERENCE,		/* Reference to the type defined elsewhere */
	A1TC_EXPORTVAR,		/* We're exporting this definition */
	A1TC_UNIVERVAL,		/* A value of an ENUMERATED, INTEGER or BS */
	A1TC_BITVECTOR,		/* A plain collection of bits */
	A1TC_OPAQUE,		/* Opaque data encoded as a bitvector */
	A1TC_EXTENSIBLE,	/* An extension marker "..." */
	A1TC_COMPONENTS_OF,	/* COMPONENTS OF clause */
	A1TC_VALUESET,		/* Value set definition */
	A1TC_CLASSDEF,		/* Information Object Class */
	A1TC_INSTANCE,		/* Instance of Object Class */

	/*
	 * ASN.1 Class field types
	 */
#define	ASN_CLASSFIELD_MASK	0x10	/* Every class field type */
	A1TC_CLASSFIELD_TFS	= ASN_CLASSFIELD_MASK,	/* TypeFieldSpec */
	A1TC_CLASSFIELD_FTVFS,		/* FixedTypeValueFieldSpec */
	A1TC_CLASSFIELD_VTVFS,		/* VariableTypeValueFieldSpec */
	A1TC_CLASSFIELD_FTVSFS,		/* FixedTypeValueSetFieldSpec */
	A1TC_CLASSFIELD_VTVSFS,		/* VariableTypeValueSetFieldSpec */
	A1TC_CLASSFIELD_OFS,		/* ObjectFieldSpec */
	A1TC_CLASSFIELD_OSFS,		/* ObjectSetFieldSpec */

	/*
	 * ASN.1 Constructed types
	 */
#define	ASN_CONSTR_MASK		0x20	/* Every constructed type */
	ASN_CONSTR_SEQUENCE	= ASN_CONSTR_MASK,	/* SEQUENCE */
	ASN_CONSTR_CHOICE,		/* CHOICE */
	ASN_CONSTR_SET,			/* SET */
	ASN_CONSTR_SEQUENCE_OF,		/* SEQUENCE OF */
	ASN_CONSTR_SET_OF,		/* SET OF */
	ASN_CONSTR_OPEN_TYPE,

	/*
	 * ASN.1 Basic types
	 */
#define	ASN_BASIC_MASK		0x40	/* Every basic type */
	ASN_TYPE_ANY		= ASN_BASIC_MASK,	/* ANY (deprecated) */
	ASN_BASIC_BOOLEAN,
	ASN_BASIC_NULL,
	ASN_BASIC_INTEGER,
	ASN_BASIC_REAL,
	ASN_BASIC_ENUMERATED,
	ASN_BASIC_BIT_STRING,
	ASN_BASIC_OCTET_STRING,
	ASN_BASIC_OBJECT_IDENTIFIER,
	ASN_BASIC_RELATIVE_OID,
	ASN_BASIC_EXTERNAL,
	ASN_BASIC_EMBEDDED_PDV,
	ASN_BASIC_CHARACTER_STRING,
	ASN_BASIC_UTCTime,
	ASN_BASIC_GeneralizedTime,
	/*
	 * The time types of X.680 clause 38. Their numbers keep
	 * ASN_BASIC_MASK and set neither ASN_CLASSFIELD_MASK nor
	 * ASN_CONSTR_MASK.
	 */
	ASN_BASIC_TIME		= ASN_BASIC_MASK | 0x80,
	ASN_BASIC_DATE,
	ASN_BASIC_TIME_OF_DAY,
	ASN_BASIC_DATE_TIME,
	ASN_BASIC_DURATION,

	/*
	 * ASN.1 String types
	 */
#define	ASN_STRING_KM_MASK	0x100	/* Known multiplier */
#define	ASN_STRING_NKM_MASK	0x200	/* Not a known multiplier */
#define	ASN_STRING_MASK		0x300	/* Every restricted string type */
	ASN_STRING_IA5String	= ASN_STRING_KM_MASK,
	ASN_STRING_PrintableString,
	ASN_STRING_VisibleString,
	ASN_STRING_ISO646String,	/* aka VisibleString */
	ASN_STRING_NumericString,
	ASN_STRING_UniversalString,
	ASN_STRING_BMPString,
	ASN_STRING_UTF8String	= ASN_STRING_NKM_MASK,
	ASN_STRING_GeneralString,
	ASN_STRING_GraphicString,
	ASN_STRING_TeletexString,
	ASN_STRING_T61String,
	ASN_STRING_VideotexString,
	ASN_STRING_ObjectDescriptor,
	ASN_EXPR_TYPE_MAX
} asn1p_expr_type_e;

#include "asn1p_expr_str.h"
#include "asn1p_expr2uclass.h"

struct asn1p_module_s;	/* Forward declaration */
struct asn1p_ioc_table_s;	/* Forward declaration */

/*
 * A named collection of types.
 */
enum asn1p_jer_base64 {
    A1J_BASE64_UNSET,
    A1J_BASE64_ENABLE,
    A1J_BASE64_CANCEL
};

typedef struct asn1p_expr_s {

	/*
	 * Human readable name.
	 */
	char *Identifier;

	/*
	 * SelectionType (X.680 30): the identifiers of "a < b < Type", spaces
	 * between them; the other fields are those of Type, until the fixer
	 * puts the type of the alternative in their place.
	 */
	char *selection;

	/*
	 * Meta type of the expression (type, value, value set, etc).
	 */
	asn1p_expr_meta_e meta_type;

	/*
	 * ASN type of the expression.
	 */
	asn1p_expr_type_e expr_type;

	/*
	 * Referenced type, defined elsewhere.
	 * (If expr_type == A1TC_REFERENCE)
	 */
	asn1p_ref_t	*reference;

	/*
	 * Constraints for the type.
	 */
	asn1p_constraint_t *constraints;

	/*
	 * This field is holding the transformed constraints, with all the
	 * parent constraints taken into account.
	 */
	asn1p_constraint_t *combined_constraints;
	/* "Vs T (C) ::= { E }": the (C), see asn1fix.c (X.680 16.8) */
	asn1p_constraint_t *type_constraints;

	/*
	 * A REAL component whose base is fixed by an inner type constraint of
	 * a type that holds it (X.680 51.8): its own constraints and those,
	 * for the choice of the base only (asn1c_mark_outer_real_base()).
	 */
	asn1p_constraint_t *outer_real_constraints;
	/*
	 * A constraint on a reference to a constructed type may fix the base of
	 * REAL components which the type's own tables do not have: the type
	 * then has another member table (asn1c_mark_outer_real_base()).
	 * real_variant: the table this expression uses (0: the type's own);
	 * real_variants: the tables made for this type; real_desc_index: the
	 * index of this member's descriptor in such a table.
	 */
	int real_variant;
	int real_desc_index;
	void *real_variants;
	/*
	 * A member CL.&f of a constructed type written in the class: the
	 * constraints of its holders which apply to the copy of that type.
	 */
	void *real_field_parts;

	/*
	 * Left hand side parameters for parametrized type declaration
	 * Type{Param1, Param2} ::= SEQUENCE { a Param1, b Param2 }
	 */
	asn1p_paramlist_t *lhs_params;
	/*
	 * Right hand type specialization.
	 * Type2 ::= Type{Param1}
	 */
	struct asn1p_expr_s *rhs_pspecs;	/* ->members */
	/*
	 * If lhs_params is defined, this structure represents all possible
	 * specializations of the parent expression.
	 */
	struct {
		struct asn1p_pspec_s {
			struct asn1p_expr_s *rhs_pspecs;
			struct asn1p_expr_s *my_clone;
		} *pspec;
		int pspecs_count;	/* Number of specializations */
	} specializations;
	int spec_index;	/* -1, or 0-based specialization index in the parent */
	/* Of a [[ ]] group of a SEQUENCE or SET: its version number
	 * (X.680 25.1), or -1 without one. Of an alternative of a numbered
	 * group of a CHOICE: that number. Else 0. */
	asn1c_integer_t ext_version;
	/* An alternative of a [[ ]] group of a CHOICE: 1 the first of the
	 * group, 2 a following one; else 0. For -E (X.680 29.1). */
	int choice_group;
	/* The number of "..." among the members, counted by asn1p_expr_add() */
	unsigned ext_markers;
	/* Tells this expression from every other one ever made, also from one
	 * freed before, whose address a new one may get. Not cloned. */
	unsigned long serial;
	/* The specialization being fixed when this one was made, or NULL */
	struct asn1p_expr_s *spec_parent;

	/*
	 * The actual value (DefinedValue or inlined value).
	 */
	asn1p_value_t *value;

	/* of "..." where it is not in "value" (X.680 53.4) */
	asn1p_value_t *exception;

	/*
	 * The WITH SYNTAX clause.
	 */
	asn1p_wsyntx_t *with_syntax;

	/* Information Object Class table, specific for a class or object set */
    struct asn1p_ioc_table_s *ioc_table;
    /* The object sets made for this type with the columns "&o.&x" which it
     * names (X.681 13.2 b); each has the set which it was made from in
     * "path_of" and the next one in "path_set" */
    struct asn1p_expr_s *path_of, *path_set;

	/*
	 * A tag.
	 */
	struct asn1p_type_tag_s {
		enum asn1p_tag_class_e {
			TC_NOCLASS,
			TC_UNIVERSAL,
			TC_APPLICATION,
			TC_CONTEXT_SPECIFIC,
			TC_PRIVATE,
		} tag_class;
		enum asn1p_tag_mode_e {
			TM_DEFAULT,
			TM_IMPLICIT,
			TM_EXPLICIT,
		} tag_mode;
		asn1c_integer_t tag_value;
		/*
		 * "[n]": the DefinedValue written as ClassNumber (X.680
		 * 31.2.1). The fixer puts its number into tag_value and
		 * clears this; a dummy reference keeps it until the type is
		 * instantiated. Shared by the copies of the tag, never freed.
		 */
		struct asn1p_value_s *number_ref;
		/*
		 * The further tags of "[1] [2] Type" (X.680 31.2.1), outermost
		 * first. Every tag which has one inside is EXPLICIT: an
		 * IMPLICIT one takes its place (X.690 8.14.4).
		 */
#define	ASN1P_INNER_TAGS_MAX	7
		unsigned char inner_count;
		struct asn1p_inner_tag_s {
			enum asn1p_tag_class_e tag_class;
			enum asn1p_tag_mode_e tag_mode;
			asn1c_integer_t tag_value;
			struct asn1p_value_s *number_ref;
		} inner[ASN1P_INNER_TAGS_MAX];
	} tag;
    enum asn1p_jer_base64 jer_base64;
    enum asn1p_jer_base64 jer_base64_final;
    struct asn1p_jer_prefix jer_prefix;
    char *jer_name;
    const struct asn1p_jer_instruction *jer_text_final;
    char **jer_text_names;  /* In the terminal ENUMERATED's declaration order. */
    size_t jer_text_count;
    /* Final UNWRAPPED, ARRAY and OBJECT instructions (X.697 14, 17, 19):
     * ENABLE, or CANCEL when a negating instruction left none. */
    enum asn1p_jer_base64 jer_unwrapped_final;
    enum asn1p_jer_base64 jer_array_final;
    enum asn1p_jer_base64 jer_object_final;
    /* For a final UNWRAPPED choice: the kinds of JSON value (A1JK_ bits)
     * each alternative can produce, in the order of the alternatives. */
    unsigned int *jer_alt_kinds;
    size_t jer_alt_count;

	struct asn1p_expr_marker_s {
		enum asn1p_expr_marker_e {
		  EM_NOMARK,
		  EM_INDIRECT	= 0x01,	/* 00001 Represent as pointer */
		  EM_OMITABLE	= 0x02,	/* 00010 May be absent in encoding */
		  EM_OPTIONAL	= 0x07,	/* 00111 Optional member */
		  EM_DEFAULT	= 0x0F,	/* 01111 default_value */
		  EM_UNRECURSE	= 0x10,	/* 10000 Use safe naming */
		  EM_EXTENSION_GROUP = 0x20, /* [[ ]] group (named ext<N>) */
		} flags;
		asn1p_value_t *default_value;	/* For EM_DEFAULT case */
	} marker;
	int unique;	/* UNIQUE */
	int ref_cnt;	/* reference count */

	/*
	 * Whether automatic tagging may be applied for subtypes.
	 */
	int auto_tags_OK;

	/*
	 * Members of the constructed type.
	 */
	TQ_HEAD(struct asn1p_expr_s)	members;

	/*
	 * Next expression in the list.
	 */
	TQ_ENTRY(struct asn1p_expr_s)	next;

	struct asn1p_expr_s *parent_expr;	/* optional */

	struct asn1p_module_s *module;	/* Defined in module */
	/* The module whose name TM_NAMECLASH puts in front of the C name,
	 * if not (module): a type written CL.&f is generated from a copy of
	 * the field, which belongs to the module of the class */
	struct asn1p_module_s *name_module;
	/* The module whose tagging mode, AUTOMATIC TAGS and EXTENSIBILITY
	 * IMPLIED govern this expression, when it was copied to where other
	 * defaults hold. NULL for all others; (module) keeps its meaning for
	 * names and messages. */
	struct asn1p_module_s *defaults_of;

	/*
	 * Line number where this structure is defined in the original
	 * grammar source.
	 */
	int _lineno;

	/*
	 * Marks are used for various purposes.
	 * Here are some predefined ones.
	 */
	enum {
	  TM_NOMARK	= 0,
	  TM_RECURSION	= (1<<0), /* Used to break recursion */
	  TM_BROKEN	= (1<<1), /* A warning was already issued */
	  TM_PERFROMCT	= (1<<2), /* PER FROM() constraint tables emitted */
	  TM_NAMECLASH	= (1<<3), /* Name clash found, need to add module name to resolve */
	  TM_NAMEGIVEN  = (1<<4), /* The expression has already yielded a name */
	  TM_OTUNKNOWN  = (1<<5), /* Open type CHOICE: add <T>_PR_unknown */
	  TM_TAILROOT   = (1<<6), /* Root component written after the second
	                           * extension marker (X.680 25.1): the type
	                           * lists it before the first marker */
	  TM_PSPECS_INHERITED = (1<<7), /* In a rhs_pspecs: the actual parameters
	                           * of the instance, given to a member for
	                           * resolving parameter names, not written
	                           * after the member's own type reference */
	  TM_PERFROMFN	= (1<<8), /* PER FROM() uses interval v2c/c2v functions */
	  TM_VALUESET_TEMPLATE = (1<<9), /* A parameterized value set assignment */
	  TM_OID_CHECKED = (1<<10), /* OID arcs already checked */
	  TM_TYPE_DUMMY = (1<<11), /* Substituted ungoverned type parameter */
	  TM_STD_UNUSED = (1<<12), /* A type of a standard module that nothing imports */
	  TM_CLASS_ALIAS = (1<<13) /* Set by asn1fix: an assignment whose terminal
				    * is a class (alias of a class or an instance
				    * of a parameterized class) */
	  /* 1<<14 and 1<<15 are taken by asn1fix.c (specializations) */
	  , TM_INSTANCE_OF = (1<<16) /* A SEQUENCE made from INSTANCE OF
				    * (X.681 C.7): UNIVERSAL 8, and no
				    * "..." of EXTENSIBILITY IMPLIED */
	  , TM_FROM_COMPONENTS_OF = (1<<17) /* A component which
				    * COMPONENTS OF has copied */
	  , TM_COPIED_FOREIGN = (1<<18) /* A type written inside a component
				    * which COMPONENTS OF has copied from
				    * another module: that module (->module)
				    * decides about its automatic tags and
				    * EXTENSIBILITY IMPLIED (X.680 13.4,
				    * 25.3) */
	  , TM_AUTOTAG_EXPLICIT = (1<<19) /* An EXPLICIT tag which automatic
				    * tagging itself chose (X.680 31.2.7):
				    * not one of a written tag */
	  , TM_SELECTED = (1<<21) /* The type of a selected alternative
		* (X.680 30): its tag is not one written here */
	  , TM_MADE_ACTUAL = (1<<20) /* Set by asn1fix: an assignment made
				    * of an actual parameter, appended to its
				    * module, which may have been fixed */
	  , TM_HOISTED_SET = (1<<21) /* Set by asn1fix: an object set made
				    * of one written in place, which -E
				    * prints in its place (X.682 10.3) */
	  , TM_VS_COMPOSED = (1<<22) /* Set by asn1fix: the constraints of
				    * "Vs T (C) ::= { E }" are (C) (E)
				    * (X.680 16.8) */
	  , TM_INSTANCE_FAILED = (1<<23) /* A parameterized value
				    * assignment: an instance of it was
				    * refused, and it was said */
	  , TM_INSTANCE_FIELD = (1<<24) /* Set by asn1c: the copy of a class
					* field's type made for "P{...}" */
	  , TM_OPEN_DEFAULT = (1<<25) /* Set by asn1c: an open type member
					* whose DEFAULT callbacks are made */
	  , TM_OPEN_DEFAULT_ONE = (1<<26) /* Set by asn1c: ... and one
					* alternative only permits the DEFAULT */
	  , TM_NAMES_HOME = (1<<27) /* Set by asn1fix: a copy of a type
				    * written in (module), whose value names
				    * are searched there */
	} _mark;

	/*
	 * Some tags used by the compiler.
	 */
	int _anonymous_type;	/* This type is unnamed */
	/* The type written as an actual parameter, under a name of the
	 * compiler ("Actual-n", "TaggedActual-n") */
	int _actual;
	int _type_unique_index;	/* A per top-level-type unique index */
	int _type_referenced;	/* This type is referenced from another place */
	/* Set by the generator before it emits a member table */
	char optional_addition;

	/* "CL.&val" of a variable-type value field (X.681 14.4): the field
	 * as written, the reference names its type field instead */
	const char *value_field;

	/*
	 * Opaque data may be attached to this structure,
	 * probably by compiler.
	 */
	void *data;
	void (*data_free)(void *data);
} asn1p_expr_t;


/*
 * Constructor and destructor.
 */
asn1p_expr_t *asn1p_expr_new(int _lineno, struct asn1p_module_s *);
asn1p_expr_t *asn1p_expr_clone(asn1p_expr_t *, int skip_extensions);
asn1p_expr_t *asn1p_expr_clone_with_actuals(asn1p_expr_t *, int skip_extensions);
asn1p_expr_t *asn1p_expr_clone_with_resolver(asn1p_expr_t *,
	asn1p_expr_t *(*resolver)(asn1p_expr_t *to_resolve, void *resolver_arg),
	void *resolver_arg);
void asn1p_expr_add(asn1p_expr_t *to, asn1p_expr_t *what);
void asn1p_expr_add_many(asn1p_expr_t *to, asn1p_expr_t *from_what);
asn1p_expr_t *asn1p_lookup_child(asn1p_expr_t *tc, const char *name);
int asn1p_expr_compare(const asn1p_expr_t *, const asn1p_expr_t *);
void asn1p_expr_free(asn1p_expr_t *expr);
void asn1p_expr_set_source(asn1p_expr_t *, asn1p_module_t *, int lineno);

asn1p_paramlist_t *asn1p_get_namespace(asn1p_expr_t *);

#define	TAG2STRING_BUFFER_SIZE	64	/* buf should be at least this big */
const char *asn1p_tag2string(const struct asn1p_type_tag_s *tag, char *opt_buf);

/* The mode of the tag next to the type: the only one which may not be fixed */
enum asn1p_tag_mode_e *asn1p_tag_type_mode(struct asn1p_type_tag_s *tag);
/* The n-th tag, from the outermost (0), without the ones inside it */
struct asn1p_type_tag_s asn1p_tag_nth(const struct asn1p_type_tag_s *tag, int n);
/*
 * Puts "outer" around "tag". The modes of the tags of "outer" which get one
 * inside them shall be known. Returns -1 if there are too many tags.
 */
int asn1p_tag_wrap(struct asn1p_type_tag_s *tag,
		const struct asn1p_type_tag_s *outer);
int asn1p_tag_equal(const struct asn1p_type_tag_s *a,
		const struct asn1p_type_tag_s *b);

#define MODULE_NAME_OF(expr) \
		((!expr) ? "" : \
			(!(expr->_mark & TM_NAMECLASH) ? "" : \
				(expr->name_module \
					? asn1p_module_name_of(expr->name_module) : \
				 !expr->module ? "" \
					: asn1p_module_name_of(expr->module)))), \
		((!expr) ? "" : \
			(!(expr->_mark & TM_NAMECLASH) ? "" : "_"))

/* The module flags which govern expr: of (defaults_of), else of fallback. */
int asn1p_expr_module_flags(const asn1p_expr_t *expr,
		const struct asn1p_module_s *fallback);

#endif	/* ASN1_PARSER_EXPR_H */
