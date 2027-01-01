%{
#include <stdlib.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
#include <stddef.h>
#include <assert.h>
#include <ctype.h>

#include "asn1parser.h"

#define YYERROR_VERBOSE
#define YYDEBUG 1
#define YYFPRINTF   prefixed_fprintf

/*
 * Prefix parser debug with "PARSER: " for easier human eye scanning.
 */
static int
__attribute__((format(ASN1_PRINTF, 2, 3)))
prefixed_fprintf(FILE *f, const char *fmt, ...) {
    static int line_ended = 1;
    va_list ap;
    va_start(ap, fmt);
    if(line_ended) {
        fprintf(f, "PARSER: ");
        line_ended = 0;
    }
    size_t len = strlen(fmt);
    if(len && fmt[len-1] == '\n') {
        line_ended = 1;
    }
    int ret = vfprintf(f, fmt, ap);
    va_end(ap);
    return ret;
}

int yylex(void);
static int asn1p_report(const char *msg);
static int yyerror(void **param, const char *msg);

#ifdef	YYBYACC
int yyparse(void **param);	/* byacc does not produce a prototype */
#endif
void asn1p_lexer_hack_push_opaque_state(void);
void asn1p_lexer_hack_enable_with_syntax(void);
void asn1p_lexer_hack_push_encoding_control(void);
#define	yylineno	asn1p_lineno
extern int asn1p_lineno;
const char *asn1p_parse_debug_filename;
#define ASN_FILENAME asn1p_parse_debug_filename

/*
 * Process directives as <ASN1C:RepresentAsPointer>
 */
extern int asn1p_as_pointer;


static asn1p_value_t *_convert_bitstring2binary(char *str, int base);
static asn1p_value_t *open_type_value(asn1p_expr_t *type,
	asn1p_value_t *value);
static asn1p_expr_t *open_type_actual(asn1p_expr_t *type,
	asn1p_value_t *value);
static asn1p_constraint_t *open_type_value_element(asn1p_expr_t *type,
	asn1p_value_t *value);
static int check_version_number(const asn1p_expr_t *list,
				asn1c_integer_t number);
int asn1p_buffer_tags; /* see A1P_IMPLICIT_TAGS */
int asn1p_quiet; /* see A1P_QUIET */
static int tag_around(struct asn1p_type_tag_s *tag,
		struct asn1p_type_tag_s *outer);
static void _fixup_anonymous_identifier(asn1p_expr_t *expr);
static void _name_selection(asn1p_expr_t *expr);
static char *_add_selection(asn1p_expr_t *expr, char *name);
static int wsyntx_reserved_word(const char *word);

static asn1p_module_t *currentModule;
static int append_fields(asn1p_ref_t *ref, asn1p_ref_t *fields);
static asn1p_expr_t *field_of_actuals(asn1p_ref_t *base, asn1p_ref_t *fields,
		asn1p_expr_t *actuals);
static asn1p_ref_t *qualified_class_field(char *mod, char *cls, asn1p_ref_t *fields);
static asn1p_ref_t *named_field_ref(char *name, enum asn1p_ref_lex_type_e lex,
	asn1p_ref_t *fields);
static int parameterized_set_text(const asn1p_constraint_t *ct);
static int exception_specs_allowed(const asn1p_expr_t *assignment);
extern const char *asn1p_lex_wrap_peeked(int *line);
static asn1p_ref_t *object_field_ref(int line, asn1p_module_t *module,
	char *modname, char *text);
static asn1p_value_t *external_pvalue(int line, asn1p_module_t *module,
		char *mod, char *name, asn1p_expr_t *actuals);
#define	NEW_EXPR()	(asn1p_expr_new(yylineno, currentModule))

extern int asn1p_name_line(const char *);
/*
 * The expression of an assignment, a member or a class field is made after
 * tokens that follow its name are read (the one after `T ::= INTEGER`, the
 * first member of a SEQUENCE): its line is the one of the name.
 */
static void
name_line(asn1p_expr_t *expr, const char *name) {
	int line = asn1p_name_line(name);
	if(line > 0)
		expr->_lineno = line;
}

#define	checkmem(ptr)	do {						\
		if(!(ptr))						\
		return asn1p_report("Memory failure");			\
	} while(0)

#define	CONSTRAINT_INSERT(root, constr_type, arg1, arg2) do {		\
		if(arg1->type != constr_type) {				\
			int __ret;					\
			root = asn1p_constraint_new(yylineno, currentModule);	\
			checkmem(root);					\
			root->type = constr_type;			\
			__ret = asn1p_constraint_insert(root,		\
				arg1);					\
			checkmem(__ret == 0);				\
		} else {						\
			root = arg1;					\
		}							\
		if(arg2) {						\
			int __ret					\
			= asn1p_constraint_insert(root, arg2);		\
			checkmem(__ret == 0);				\
		}							\
	} while(0)

/*
 * Attach the constraint list c (possibly empty) that trails a SEQUENCE OF /
 * SET OF to its element type e; for nested lists (SEQUENCE OF SEQUENCE OF
 * INTEGER (0..7)) that is the innermost element. The element may already
 * carry constraints of its own, in which case the two are combined; with no
 * trailing constraint it is left alone.
 */
#define	ASSIGN_INNER_CONSTRAINTS(e, c) do {				\
		asn1p_expr_t *__e = (e);				\
		while((__e->expr_type == ASN_CONSTR_SEQUENCE_OF		\
		    || __e->expr_type == ASN_CONSTR_SET_OF)		\
		    && TQ_FIRST(&__e->members))				\
			__e = TQ_FIRST(&__e->members);			\
		asn1p_constraint_t *__c = (c);				\
		if(__c) {						\
			if(__e->constraints) {				\
				asn1p_constraint_t *__old = __e->constraints;	\
				CONSTRAINT_INSERT(__e->constraints,	\
					ACT_CA_SET, __old, __c);	\
			} else {					\
				__e->constraints = __c;			\
			}						\
		}							\
	} while(0)

#ifdef	AL_IMPORT
#error	AL_IMPORT DEFINED ELSEWHERE!
#endif
#define AL_IMPORT(to, where, from, field)                                      \
    do {                                                                       \
        if(!(from)) break;                                                     \
        while(TQ_FIRST(&((from)->where))) {                                    \
            TQ_ADD(&((to)->where), TQ_REMOVE(&((from)->where), field), field); \
        }                                                                      \
        assert(TQ_FIRST(&((from)->where)) == 0);                               \
    } while(0)

%}

%parse-param { void **param }

/*
 * Token value definition.
 * a_*:   ASN-specific types.
 * tv_*:  Locally meaningful types.
 */
%union {
	asn1p_t			*a_grammar;
	asn1p_module_flags_e	 a_module_flags;
	asn1p_module_t		*a_module;
	asn1p_expr_type_e	 a_type;	/* ASN.1 Type */
	asn1p_expr_t		*a_expr;	/* Constructed collection */
	asn1p_constraint_t	*a_constr;	/* Constraint */
	enum asn1p_constraint_type_e	a_ctype;/* Constraint type */
	asn1p_xports_t		*a_xports;	/* IMports/EXports */
	struct AssignedIdentifier a_aid;	/* Assigned Identifier */
	asn1p_oid_t		*a_oid;		/* Object Identifier */
	asn1p_oid_arc_t		 a_oid_arc;	/* Single OID's arc */
	struct asn1p_type_tag_s	 a_tag;		/* A tag */
    struct {
        struct asn1p_type_tag_s tag;
        enum asn1p_jer_base64 base64;
        struct asn1p_jer_prefix jer;
    } a_prefix;
    struct asn1p_jer_target *jer_targets;
    struct asn1p_jer_instruction *jer_instruction;
	asn1p_ref_t		*a_ref;		/* Reference to custom type */
	asn1p_wsyntx_t		*a_wsynt;	/* WITH SYNTAX contents */
	asn1p_wsyntx_chunk_t	*a_wchunk;	/* WITH SYNTAX chunk */
	struct asn1p_ref_component_s a_refcomp;	/* Component of a reference */
	asn1p_value_t		*a_value;	/* Number, DefinedValue, etc */
	struct asn1p_param_s	 a_parg;	/* A parameter argument */
	asn1p_paramlist_t	*a_plist;	/* A pargs list */
	struct asn1p_expr_marker_s a_marker;	/* OPTIONAL/DEFAULT */
	enum asn1p_constr_pres_e a_pres;	/* PRESENT/ABSENT/OPTIONAL */
	asn1c_integer_t		 a_int;
	double			 a_dbl;
	char	*tv_str;
	struct {
		char *buf;
		int len;
		size_t capacity;
		int folded;	/* a "cstring": it had an end of line */
	}	tv_opaque;
	struct {
		char *name;
		struct asn1p_type_tag_s tag;
	} tv_nametag;
};

/*
 * Token types returned by scanner.
 */
%token			TOK_PPEQ	/* "::=", Pseudo Pascal EQuality */
%token			TOK_VBracketLeft TOK_VBracketRight	/* "[[", "]]" */
%token	<tv_opaque>	TOK_whitespace	/* A span of whitespace */
%token	<tv_opaque>	TOK_opaque	/* opaque data (driven from .y) */
%token	<tv_str>	TOK_bstring
%token	<tv_opaque>	TOK_cstring
%token	<tv_str>	TOK_hstring
%token	<tv_str>	TOK_identifier "identifier"
%token	<tv_str>	TOK_typefromobject	/* "obj.&Type" */
%token	<tv_str>	TOK_valuefromobject	/* "obj.&value" */
/* "p" of "p{...}.&Type" (asn1p_lex_wrap.c) */
%token	<tv_str>	TOK_parobject
%token	<a_int>		TOK_number "number"
%token	<a_int>		TOK_number_negative "negative number"
%token	<a_dbl>		TOK_realnumber
%token	<a_int>		TOK_tuple
%token	<a_int>		TOK_quadruple
%token	<tv_str>	TOK_typereference
%token	<tv_str>	TOK_capitalreference		/* "CLASS1" */
%token	<tv_str>	TOK_typefieldreference		/* "&Pork" */
%token	<tv_str>	TOK_valuefieldreference		/* "&id" */
%token	<tv_str>	TOK_Literal			/* "BY" */

/*
 * Tokens available with asn1p_lexer_hack_push_extended_values().
 */
%token              TOK_ExtValue_BIT_STRING

/*
 * Token types representing ASN.1 standard keywords.
 */
%token			TOK_ABSENT
%token			TOK_ABSTRACT_SYNTAX
%token			TOK_ALL
%token			TOK_ANY
%token			TOK_APPLICATION
%token			TOK_AUTOMATIC
%token			TOK_BEGIN
%token			TOK_BIT
%token			TOK_BMPString
%token			TOK_BOOLEAN
%token			TOK_BY
%token			TOK_CHARACTER
%token			TOK_CHOICE
%token			TOK_CLASS
%token			TOK_COMPONENT
%token			TOK_COMPONENTS
%token			TOK_CONSTRAINED
%token			TOK_CONTAINING
%token			TOK_DEFAULT
%token			TOK_DEFINITIONS
%token			TOK_DATE
%token			TOK_DATE_TIME
%token			TOK_DURATION
%token			TOK_DEFINED
%token			TOK_EMBEDDED
%token			TOK_ENCODED
%token			TOK_ENCODING_CONTROL
%token			TOK_END
%token			TOK_ENUMERATED
%token			TOK_EXPLICIT
%token			TOK_EXPORTS
%token			TOK_EXTENSIBILITY
%token			TOK_EXTERNAL
%token			TOK_FALSE
%token			TOK_FROM
%token			TOK_GeneralizedTime
%token			TOK_GeneralString
%token			TOK_GraphicString
%token			TOK_IA5String
%token			TOK_IDENTIFIER
%token			TOK_IMPLICIT
%token			TOK_IMPLIED
%token			TOK_IMPORTS
%token			TOK_INCLUDES
%token			TOK_INSTANCE
%token			TOK_INSTRUCTIONS
%token			TOK_INTEGER
%token			TOK_ISO646String
%token			TOK_MAX
%token			TOK_MIN
%token			TOK_MINUS_INFINITY
%token			TOK_NULL
%token			TOK_NumericString
%token			TOK_OBJECT
%token			TOK_ObjectDescriptor
%token			TOK_OCTET
%token			TOK_OF
%token			TOK_OPTIONAL
%token			TOK_PATTERN
%token			TOK_PDV
%token			TOK_PLUS_INFINITY
%token			TOK_PRESENT
%token			TOK_PrintableString
%token			TOK_PRIVATE
%token			TOK_REAL
%token			TOK_RELATIVE_OID
%token			TOK_SEQUENCE
%token			TOK_SET
%token			TOK_SETTINGS
%token			TOK_SIZE
%token			TOK_STRING
%token			TOK_SYNTAX
%token			TOK_T61String
%token			TOK_TAGS
%token			TOK_TeletexString
%token			TOK_TIME
%token			TOK_TIME_OF_DAY
%token			TOK_TRUE
%token			TOK_TYPE_IDENTIFIER
%token			TOK_UNIQUE
%token			TOK_UNIVERSAL
%token			TOK_UniversalString
%token			TOK_UTCTime
%token			TOK_UTF8String
%token			TOK_VideotexString
%token			TOK_VisibleString
%token			TOK_WITH
%token			UTF8_BOM    "UTF-8 byte order mark"

%nonassoc		TOK_EXCEPT
%left			'^' TOK_INTERSECTION
%left			'|' TOK_UNION

/* Misc tags */
%token			TOK_TwoDots		".."
%token			TOK_ThreeDots	"..."
%token <tv_str> TOK_modulevaluereference	/* DefinedValue after FROM M */
%token <a_int> TOK_jer_base64
%token <jer_instruction> TOK_jer_instruction
%destructor { asn1p_jer_release($$); } TOK_jer_instruction
%destructor { asn1p_jer_clear(&$$.jer); } <a_prefix>
%token <jer_targets> TOK_jer_control
%destructor { asn1p_jer_targets_free($$); } TOK_jer_control


/*
 * Types defined herein.
 */
%type	<a_grammar>		ModuleList
%type	<a_module>		ModuleDefinition
%type	<a_module>		ModuleBody
%type	<a_module>		AssignmentList
%type	<a_module>		Assignment
%type	<a_module>		optModuleBody	/* Optional */
%type	<a_module_flags>	optModuleDefinitionFlags
%type	<a_module_flags>	ModuleDefinitionFlags	/* Set of FL */
%type	<a_module_flags>	ModuleDefinitionFlag		/* Single FL */
%type	<a_module>		optImports
%type	<a_module>		optExports
%type	<a_module>		ImportsDefinition
%type	<a_module>		optImportsBundleSet
%type	<a_module>		ImportsBundleSet
%type	<a_xports>		ImportsBundle
%type	<a_xports>		ImportsList
%type	<a_xports>		ExportsDefinition
%type	<a_xports>		ExportsBody
%type	<a_expr>		ImportsElement
%type	<a_expr>		ExportsElement
%type	<a_expr>		ExtensionAndException
%type	<a_expr>		Type
%type	<a_expr>		TaggedType
%type	<a_expr>		SelectionType ElementSelection
%type	<a_expr>		MaybeIndirectTaggedType
%type	<a_expr>		UntaggedType
%type	<a_expr>		DefinedUntaggedType
%type	<a_expr>		ConcreteTypeDeclaration "concrete TypeDeclaration"
%type	<a_expr>		TypeDeclaration
%type	<a_expr>		MaybeIndirectTypeDeclaration
%type	<a_ref>			ComplexTypeReference
%type	<a_ref>			ComplexTypeReferenceAmpList
%type	<a_refcomp>		ComplexTypeReferenceElement
%type	<a_refcomp>		PrimitiveFieldReference
%type	<a_expr>		FieldSpec
%type	<a_ref>			FieldName
%type	<a_ref>			DefinedObjectClass
%type	<a_expr>		ClassField
%type	<a_expr>		ClassFieldTypeRef
%type	<a_expr>		ClassFieldTypeRef0
%type	<a_expr>		ObjectClass
%type	<a_expr>		DataTypeReference	/* Type1 ::= Type2 */
%type	<a_expr>		DefinedType
%type	<a_constr>		ValueSet		/* {a|b|c}*/
%type	<a_expr>		ValueSetTypeAssignment  /* Val INTEGER ::= {1|2} */
%type	<a_expr>		ValueAssignment		/* val INTEGER ::= 1*/
%type	<a_value>		Value
%type	<a_value>		NonContainingValue
%type	<a_value>		SimpleValue
%type	<a_value>		DefinedValue
%type	<a_value>		ExceptionIdentification
%type	<a_value>		SignedNumber
%type	<a_value>		RealValue
%type	<a_value>		BitStringValue
%type	<a_expr>		optComponentTypeLists
%type	<a_expr>		ComponentTypeLists
%type	<a_expr>		ComponentType
%type	<a_expr>		AlternativeTypeLists
%type	<a_expr>		AlternativeType
%type	<a_expr>		AlternativeGroupTypes
%type	<a_int>			optVersionNumber
%type	<a_expr>		UniverationList
%type	<a_expr>		Enumerations
%type	<a_expr>		NamedBitList
%type	<a_expr>		NamedBit
%type	<a_expr>		NamedNumberList
%type	<a_expr>		NamedNumber
%type	<a_expr>		IdentifierList
%type	<a_expr>		IdentifierElement
%type	<a_expr>		UniverationElement
%type	<tv_str>		TypeRefName
%type	<tv_str>		Identifier
%type	<a_ref>		    IdentifierAsReference
%type	<a_value>		IdentifierAsValue
%type	<tv_str>		optIdentifier
%type	<a_parg>		ParameterArgumentName
%type	<a_plist>		ParameterArgumentList
%type	<a_expr>		ActualParameter
%type	<a_expr>		ActualParameterList
%type	<a_aid>			AssignedIdentifier	/* OID/DefinedValue */
%type	<a_int>			SelectionOption
%type	<a_oid>			ObjectIdentifier	/* OID */
%type	<a_oid>			optObjectIdentifier	/* Optional OID */
%type	<a_oid>			ObjectIdentifierBody
%type	<a_oid_arc>		ObjectIdentifierElement
%type	<a_expr>		BuiltinType
%type	<a_expr>		NamedBuiltinType
%type	<a_expr>		ConstructedType
%type	<a_expr>		OpenTypeValueType
%type	<a_expr>		WrittenType
%type	<a_expr>		ValueActuals
%type	<a_value>		ModuleValueReference
%type	<a_value>		TypedValue
%type	<a_type>		BasicTypeId
%type	<a_type>		BasicTypeIdNotNull
%type	<a_type>		BasicTypeId_UniverationCompatible
%type	<a_type>		BasicString
%type	<tv_opaque>		Opaque
%type	<tv_opaque>		OpaqueFirstToken
%type	<a_tag>			Tag 		/* [UNIVERSAL 0] IMPLICIT */
%type	<a_tag>			TagClass TagTypeValue TagPlicit
%type <a_prefix> optTag
%type	<a_constr>		optConstraint
%type	<a_constr>		optManyConstraints  /* Only for Type */
%type	<a_constr>		ManyConstraints
%type	<a_constr>		optSizeOrConstraint
%type	<a_constr>		Constraint
%type	<a_constr>		PermittedAlphabet
%type	<a_constr>		SizeConstraint
%type	<a_constr>		SingleTypeConstraint
%type	<a_constr>		MultipleTypeConstraints
%type	<a_constr>		NamedConstraint
%type	<a_constr>		FullSpecification
%type	<a_constr>		PartialSpecification
%type	<a_constr>		TypeConstraints
%type	<a_constr>		ConstraintSpec
%type	<a_constr>		SubtypeConstraint
%type	<a_constr>		GeneralConstraint
%type	<a_constr>		ElementSetSpecs		/* 1..2,...,3 */
%type	<a_constr>		ElementSetSpec		/* 1..2 */
%type	<a_constr>		Unions
%type	<a_constr>		Intersections
%type	<a_constr>		IntersectionElements
%type	<a_constr>		Elements
%type	<a_constr>		SubtypeElements
%type	<a_constr>		VSElementSetSpecs
%type	<a_constr>		VSElementSetSpec
%type	<a_constr>		VSUnions
%type	<a_constr>		VSIntersections
%type	<a_constr>		VSIntersectionElements
%type	<a_constr>		VSElements
%type	<a_constr>		VSSubtypeElements /* 1..2 */
%type	<a_constr>		SimpleTableConstraint
%type	<a_constr>		UserDefinedConstraint
%type	<a_constr>		TableConstraint
%type	<a_constr>		ContentsConstraint
%type	<a_constr>		PatternConstraint
%type	<a_constr>		InnerTypeConstraints
%type	<a_constr>		ValueRange
%type	<a_constr>		ComponentRelationConstraint
%type	<a_constr>		AtNotationList
%type	<a_ref>			AtNotationElement
%type	<a_value>		SingleValue
%type	<a_value>		LowerEndValue
%type	<a_value>		UpperEndValue
%type	<a_value>		ContainedSubtype
%type	<a_ctype>		ConstraintRangeSpec
%type	<a_value>		RestrictedCharacterStringValue
%type	<a_wsynt>		optWithSyntax
%type	<a_wsynt>		WithSyntax
%type	<a_wsynt>		WithSyntaxList
%type	<a_wchunk>		WithSyntaxToken
%type	<a_marker>		optMarker Marker
%type	<a_int>			optUNIQUE
%type	<a_pres>		optPresenceConstraint PresenceConstraint
%type	<tv_str>		ComponentIdList
%type	<a_int>			NSTD_IndirectMarker

%%


ParsedGrammar:
	UTF8_BOM ModuleList {
		*(void **)param = $2;
	}
	| ModuleList {
		*(void **)param = $1;
	}
	;

ModuleList:
	ModuleDefinition {
		$$ = asn1p_new();
		checkmem($$);
		TQ_ADD(&($$->modules), $1, mod_next);
	}
	| ModuleList ModuleDefinition {
		$$ = $1;
		TQ_ADD(&($$->modules), $2, mod_next);
	}
	;

/*
 * ASN module definition.
 * === EXAMPLE ===
 * MySyntax DEFINITIONS AUTOMATIC TAGS ::=
 * BEGIN
 * ...
 * END 
 * === EOF ===
 */

ModuleDefinition:
	TypeRefName { currentModule = asn1p_module_new(); }
	optObjectIdentifier TOK_DEFINITIONS
		optModuleDefinitionFlags
		TOK_PPEQ TOK_BEGIN
			/* (the tags written in the body need the default) */
			{ currentModule->module_flags = $5 | asn1p_buffer_tags; }
		optModuleBody
		TOK_END {

		$$ = currentModule;

		if($9) {
			asn1p_module_t tmp = *($$);
			*($$) = *($9);
            $$->has_jer_prefix = tmp.has_jer_prefix;
			*($9) = tmp;
			asn1p_module_free($9);
		} else {
			/* There's a chance that a module is just plain empty */
		}

		$$->ModuleName = $1;
		$$->module_oid = $3;
		$$->module_flags = $5;
	}
	;

/*
 * Object Identifier Definition
 * { iso member-body(2) 3 }
 */
optObjectIdentifier:
	{ $$ = 0; }
	| ObjectIdentifier { $$ = $1; }
	;
	
ObjectIdentifier:
	'{' ObjectIdentifierBody '}' {
		$$ = $2;
	}
	| '{' '}' {
		$$ = asn1p_oid_new();
	}
	;

ObjectIdentifierBody:
	ObjectIdentifierElement {
		$$ = asn1p_oid_new();
		asn1p_oid_add_arc($$, &$1);
		if($1.name)
			free($1.name);
	}
	| ObjectIdentifierBody ObjectIdentifierElement {
		$$ = $1;
		asn1p_oid_add_arc($$, &$2);
		if($2.name)
			free($2.name);
	}
	;

ObjectIdentifierElement:
	Identifier {					/* iso */
		$$.name = $1;
		$$.number = -1;
	}
	| Identifier '(' TOK_number ')' {		/* iso(1) */
		$$.name = $1;
		$$.number = $3;
	}
	| TOK_number {					/* 1 */
		$$.name = 0;
		$$.number = $1;
	}
	;
	
/*
 * Optional module flags.
 */
optModuleDefinitionFlags:
	{ $$ = MSF_NOFLAGS; }
	| ModuleDefinitionFlags {
		$$ = $1;
	}
	;

/*
 * Module flags.
 */
ModuleDefinitionFlags:
	ModuleDefinitionFlag {
		$$ = $1;
	}
	| ModuleDefinitionFlags ModuleDefinitionFlag {
		$$ = $1 | $2;
	}
	;

/*
 * Single module flag.
 */
ModuleDefinitionFlag:
	TOK_EXPLICIT TOK_TAGS {
		$$ = MSF_EXPLICIT_TAGS;
	}
	| TOK_IMPLICIT TOK_TAGS {
		$$ = MSF_IMPLICIT_TAGS;
	}
	| TOK_AUTOMATIC TOK_TAGS {
		$$ = MSF_AUTOMATIC_TAGS;
	}
	| TOK_EXTENSIBILITY TOK_IMPLIED {
		$$ = MSF_EXTENSIBILITY_IMPLIED;
	}
	/* EncodingReferenceDefault */
	| TOK_capitalreference TOK_INSTRUCTIONS {
		/* X.680Amd1 specifies TAG and XER */
		if(strcmp($1, "TAG") == 0) {
		 	$$ = MSF_TAG_INSTRUCTIONS;
		} else if(strcmp($1, "XER") == 0) {
		 	$$ = MSF_XER_INSTRUCTIONS;
		} else if(strcmp($1, "JER") == 0) {
		 	$$ = MSF_JER_INSTRUCTIONS;
		} else {
			fprintf(stderr,
				"WARNING: %s INSTRUCTIONS at %s:%d: "
				"Unrecognized encoding reference\n",
				$1, ASN_FILENAME, yylineno);
		 	$$ = MSF_unk_INSTRUCTIONS;
		}
		free($1);
	}
	;

/*
 * Optional module body.
 */
optModuleBody:
	{ $$ = 0; }
	| ModuleBody {
		$$ = $1;
	}
	;

/*
 * ASN.1 Module body.
 */
ModuleBody:
	optExports optImports AssignmentList {
		$$ = asn1p_module_new();
		AL_IMPORT($$, exports, $1, xp_next);
		AL_IMPORT($$, imports, $2, xp_next);
		asn1p_module_move_members($$, $3);

		asn1p_module_free($1);
		asn1p_module_free($2);
		asn1p_module_free($3);
	}
	;

AssignmentList:
	Assignment {
		$$ = $1;
	}
	| AssignmentList Assignment {
		if($1) {
			$$ = $1;
		} else {
			$$ = $2;
			break;
		}
        asn1p_module_move_members($$, $2);
		asn1p_module_free($2);
	}
	;


/*
 * One of the elements of ASN.1 module specification.
 */
Assignment:
	DataTypeReference {
		$$ = asn1p_module_new();
		checkmem($$);
		assert($1->expr_type != A1TC_INVALID);
		assert($1->meta_type != AMT_INVALID);
		if(!exception_specs_allowed($1)) YYABORT;
		asn1p_module_member_add($$, $1);
	}
	| ValueAssignment {
		$$ = asn1p_module_new();
		checkmem($$);
		assert($1->expr_type != A1TC_INVALID);
		assert($1->meta_type != AMT_INVALID);
		if(!exception_specs_allowed($1)) YYABORT;
		asn1p_module_member_add($$, $1);
	}
	/*
	 * Value set definition
	 * === EXAMPLE ===
	 * EvenNumbers INTEGER ::= { 2 | 4 | 6 | 8 }
	 * === EOF ===
	 * Also ObjectClassSet.
	 */
	| ValueSetTypeAssignment {
		$$ = asn1p_module_new();
		checkmem($$);
		assert($1->expr_type != A1TC_INVALID);
		assert($1->meta_type != AMT_INVALID);
		if(!exception_specs_allowed($1)) YYABORT;
		asn1p_module_member_add($$, $1);
	}
    | TOK_ENCODING_CONTROL TOK_capitalreference TOK_jer_control {
        free($2);
        $$ = asn1p_module_new();
        checkmem($$);
        $$->jer_targets = $3;
    }
	| TOK_ENCODING_CONTROL TOK_capitalreference {
		fprintf(stderr,
			"WARNING: ENCODING-CONTROL %s "
			"specification at %s:%d ignored\n",
			$2, ASN_FILENAME, yylineno);
		free($2);
		$$ = 0;
	}

	/*
	 * Erroneous attemps
	 */
	| BasicString {
		return asn1p_report(
			"Attempt to redefine a standard basic string type, "
			"please comment out or remove this type redefinition.");
	}
	;

/*
 * === EXAMPLE ===
 * IMPORTS Type1, value FROM Module { iso standard(0) } ;
 * === EOF ===
 */
optImports:
	{ $$ = 0; }
	| ImportsDefinition;

ImportsDefinition:
	TOK_IMPORTS optImportsBundleSet ';' {
		$$ = $2;
	}
	/*
	 * Some error cases.
	 */
	| TOK_IMPORTS TOK_FROM /* ... */ {
		return asn1p_report("Empty IMPORTS list");
	}
	;

optImportsBundleSet:
	{ $$ = asn1p_module_new(); }
	| ImportsBundleSet;

ImportsBundleSet:
	ImportsBundle {
		$$ = asn1p_module_new();
		checkmem($$);
		TQ_ADD(&($$->imports), $1, xp_next);
	}
	| ImportsBundleSet ImportsBundle {
		$$ = $1;
		TQ_ADD(&($$->imports), $2, xp_next);
	}
	;

AssignedIdentifier:
	{ memset(&$$, 0, sizeof($$)); }
	| ObjectIdentifier {
		asn1p_oid_t *oid = $1;
		/* the other members too: the value on the stack has only $1 */
		memset(&$$, 0, sizeof($$));
		if(oid && oid->arcs_count == 0)
			asn1p_oid_free(oid);
		else
			$$.oid = oid;
	}
	/*
	 * DefinedValue: "id" or "Module.id", told from the first symbol of
	 * the next clause by the token after it (asn1p_lex_wrap.c).
	 */
	| ModuleValueReference {
		memset(&$$, 0, sizeof($$));
		$$.value = $1;
	}
	/* ParameterizedValue: id{ ActualParameterList } (X.683 9.2) */
	| ModuleValueReference ValueActuals {
		memset(&$$, 0, sizeof($$));
		$$.value = $1;
		$$.value->pspecs = $2;
	}
	;

ModuleValueReference:
	TOK_modulevaluereference {
		asn1p_ref_t *ref = asn1p_ref_new(yylineno, currentModule);
		char *name = strchr($1, '.');
		checkmem(ref);
		if(name) *name++ = '\0';
		if(name) checkmem(!asn1p_ref_add_component(ref, $1, RLT_UNKNOWN));
		checkmem(!asn1p_ref_add_component(ref, name ? name : $1,
			RLT_lowercase));
		$$ = asn1p_value_fromref(ref, 0);
		checkmem($$);
		free($1);
	}
	;

/* SUCCESSORS and DESCENDANTS are no reserved words (X.680 12.38) */
SelectionOption:
	{ $$ = XPS_NONE; }
	| TOK_WITH TOK_capitalreference {
		if(!strcmp($2, "SUCCESSORS")) $$ = XPS_SUCCESSORS;
		else if(!strcmp($2, "DESCENDANTS")) $$ = XPS_DESCENDANTS;
		else {
			free($2);
			return asn1p_report("SUCCESSORS or DESCENDANTS "
					"expected after WITH (X.680 13.1)");
		}
		free($2);
	}
	;

ImportsBundle:
	ImportsList TOK_FROM TypeRefName AssignedIdentifier SelectionOption {
		$$ = $1;
		$$->fromModuleName = $3;
		$$->identifier = $4;
		$$->selection = $5;
		checkmem($$);
		if($$->selection != XPS_NONE
		   && !$$->identifier.oid && !$$->identifier.value)
			return asn1p_report("WITH SUCCESSORS and WITH "
					"DESCENDANTS need the object identifier "
					"of the module (X.680 13.16 f)");
	}
	;

ImportsList:
	ImportsElement {
		$$ = asn1p_xports_new();
		checkmem($$);
		TQ_ADD(&($$->xp_members), $1, next);
	}
	| ImportsList ',' ImportsElement {
		$$ = $1;
		TQ_ADD(&($$->xp_members), $3, next);
	}
	;

ImportsElement:
	TypeRefName {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = $1;
		$$->expr_type = A1TC_REFERENCE;
	}
	| TypeRefName '{' '}' {		/* Completely equivalent to above */
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = $1;
		$$->expr_type = A1TC_REFERENCE;
	}
	| Identifier {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = $1;
		$$->expr_type = A1TC_REFERENCE;
	}
	| Identifier '{' '}' {		/* ParameterizedReference, X.683 9.1 */
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = $1;
		$$->expr_type = A1TC_REFERENCE;
	}
	;


optExports:
	{ $$ = 0; }
	| ExportsDefinition {
		$$ = asn1p_module_new();
		checkmem($$);
		if($1) {
			TQ_ADD(&($$->exports), $1, xp_next);
		} else {
			/* "EXPORTS ALL;" */
		}
	}
	;

ExportsDefinition:
	TOK_EXPORTS ExportsBody ';' {
		$$ = $2;
	}
	| TOK_EXPORTS TOK_ALL ';' {
		$$ = 0;
	}
	| TOK_EXPORTS ';' {
		/* Empty EXPORTS clause effectively prohibits export. */
		$$ = asn1p_xports_new();
		checkmem($$);
	}
	;

ExportsBody:
	ExportsElement {
		$$ = asn1p_xports_new();
		assert($$);
		TQ_ADD(&($$->xp_members), $1, next);
	}
	| ExportsBody ',' ExportsElement {
		$$ = $1;
		TQ_ADD(&($$->xp_members), $3, next);
	}
	;

ExportsElement:
	TypeRefName {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = $1;
		$$->expr_type = A1TC_EXPORTVAR;
	}
	| TypeRefName '{' '}' {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = $1;
		$$->expr_type = A1TC_EXPORTVAR;
	}
	| Identifier {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = $1;
		$$->expr_type = A1TC_EXPORTVAR;
	}
	| Identifier '{' '}' {		/* ParameterizedReference, X.683 9.1 */
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = $1;
		$$->expr_type = A1TC_EXPORTVAR;
	}
	;


ValueSet: '{' VSElementSetSpecs '}' { $$ = $2; };

ValueSetTypeAssignment:
	TypeRefName Type TOK_PPEQ ValueSet {
		$$ = $2;
		assert($$->Identifier == 0);
		$$->Identifier = $1;
		$$->meta_type = AMT_VALUESET;
		/* X.680 16.8: kept for a value set used as a type */
		$$->type_constraints = $$->constraints;
		$$->constraints = $4;
		name_line($$, $1);
	}
	| TypeRefName '{' ParameterArgumentList '}' Type TOK_PPEQ ValueSet {
		/* X.680 16.8: the value set is a subtype constraint on Type. */
		$$ = $5;
		$$->Identifier = $1;
		$$->lhs_params = $3;
		$$->_mark |= TM_VALUESET_TEMPLATE;
		name_line($$, $1);
		if($$->constraints) {
			asn1p_constraint_t *prior = $$->constraints;
			CONSTRAINT_INSERT($$->constraints, ACT_CA_SET, prior, $7);
		} else {
			$$->constraints = asn1p_constraint_new(yylineno, currentModule);
			checkmem($$->constraints);
			$$->constraints->type = ACT_CA_SET;
			checkmem(asn1p_constraint_insert($$->constraints, $7) == 0);
		}
	}
	;

DefinedType:
	/*
	 * A DefinedType reference.
	 * "CLASS1.&id.&id2"
	 * or
	 * "Module.Type"
	 * or
	 * "Module.identifier"
	 * or
	 * "Type"
	 */
	ComplexTypeReference {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->reference = $1;
		$$->expr_type = A1TC_REFERENCE;
		$$->meta_type = AMT_TYPEREF;
	}
	/*
	 * A parameterized assignment.
	 */
	| ComplexTypeReference '{' ActualParameterList '}' {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->reference = $1;
		$$->rhs_pspecs = $3;
		$$->expr_type = A1TC_REFERENCE;
		$$->meta_type = AMT_TYPEREF;
	}
	/*
	 * InformationFromObjects of a ParameterizedObjectSet (X.681 15.1,
	 * X.683 9.2), ObjectClassFieldType of a ParameterizedObjectClass
	 * (X.681 14.1): "PS{a}.&v", "PC{T}.&id".
	 */
	| ComplexTypeReference ValueActuals '.' ComplexTypeReferenceAmpList {
		if($1->comp_count > 2 || $1->components[$1->comp_count-1].name[0] == '&') {
			asn1p_ref_free($1);
			asn1p_ref_free($4);
			asn1p_expr_free($2);
			return asn1p_report("Actual parameters follow the name "
				"of what is parameterized (X.683 9.2)");
		}
		$$ = field_of_actuals($1, $4, $2);
		checkmem($$);
	}
	/* TypeFromObject of a ParameterizedObject: "p{a}.&Type" */
	| TOK_parobject ValueActuals '.' ComplexTypeReferenceAmpList {
		asn1p_ref_t *ref = named_field_ref($1, RLT_lowercase, $4);
		checkmem(ref);
		$$ = field_of_actuals(NULL, ref, $2);
		checkmem($$);
	}
	| TOK_typereference '.' TOK_parobject ValueActuals '.' ComplexTypeReferenceAmpList {
		asn1p_ref_t *ref = named_field_ref($3, RLT_lowercase, $6);
		checkmem(ref);
		ref = named_field_ref($1, RLT_UNKNOWN, ref);
		checkmem(ref);
		$$ = field_of_actuals(NULL, ref, $4);
		checkmem($$);
	}
	| TOK_capitalreference '.' TOK_parobject ValueActuals '.' ComplexTypeReferenceAmpList {
		asn1p_ref_t *ref = named_field_ref($3, RLT_lowercase, $6);
		checkmem(ref);
		ref = named_field_ref($1, RLT_UNKNOWN, ref);
		checkmem(ref);
		$$ = field_of_actuals(NULL, ref, $4);
		checkmem($$);
	}
	| ComplexTypeReference TOK_tuple {
		asn1p_expr_t *list = NEW_EXPR();
		asn1p_expr_t *p1 = NEW_EXPR();
		asn1p_expr_t *p2 = NEW_EXPR();
		checkmem(list);
		checkmem(p1);
		checkmem(p2);
		p1->Identifier = strdup("?");
		p1->expr_type = A1TC_REFERENCE;
		p1->meta_type = AMT_VALUE;
		p1->value = asn1p_value_fromint(($2 >> 4) & 0x7);
		checkmem(p1->value);
		p2->Identifier = strdup("?");
		p2->expr_type = A1TC_REFERENCE;
		p2->meta_type = AMT_VALUE;
		p2->value = asn1p_value_fromint($2 & 0xf);
		checkmem(p2->value);
		asn1p_expr_add(list, p1);
		asn1p_expr_add(list, p2);
		$$ = NEW_EXPR();
		checkmem($$);
		$$->reference = $1;
		$$->rhs_pspecs = list;
		$$->expr_type = A1TC_REFERENCE;
		$$->meta_type = AMT_TYPEREF;
	}
	| ComplexTypeReference TOK_quadruple {
		asn1p_expr_t *list = NEW_EXPR();
		int i;
		checkmem(list);
		for(i = 3; i >= 0; i--) {
			asn1p_expr_t *p = NEW_EXPR();
			checkmem(p);
			p->Identifier = strdup("?");
			p->expr_type = A1TC_REFERENCE;
			p->meta_type = AMT_VALUE;
			p->value = asn1p_value_fromint(($2 >> (i * 8)) & 0xff);
			checkmem(p->value);
			asn1p_expr_add(list, p);
		}
		$$ = NEW_EXPR();
		checkmem($$);
		$$->reference = $1;
		$$->rhs_pspecs = list;
		$$->expr_type = A1TC_REFERENCE;
		$$->meta_type = AMT_TYPEREF;
	}
	;

/*
 * Data Type Reference.
 * === EXAMPLE ===
 * Type3 ::= CHOICE { a Type1,  b Type 2 }
 * === EOF ===
 */
DataTypeReference:
	/*
	 * Optionally tagged type definition.
	 */
	TypeRefName TOK_PPEQ Type {
		$$ = $3;
		$$->Identifier = $1;
		assert($$->expr_type);
		assert($$->meta_type);
		name_line($$, $1);
	}
	| TypeRefName TOK_PPEQ ObjectClass {
		$$ = $3;
		$$->Identifier = $1;
		assert($$->expr_type == A1TC_CLASSDEF);
		assert($$->meta_type == AMT_OBJECTCLASS);
		name_line($$, $1);
	}
	/*
	 * Parameterized <Type> declaration:
	 * === EXAMPLE ===
	 *   SIGNED { ToBeSigned } ::= SEQUENCE {
	 *      toBeSigned  ToBeSigned,
	 *      algorithm   AlgorithmIdentifier,
	 *      signature   BIT STRING
	 *   }
	 * === EOF ===
	 */
	| TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ Type {
		$$ = $6;
		$$->Identifier = $1;
		$$->lhs_params = $3;
		name_line($$, $1);
	}
	/* Parameterized CLASS declaration */
	| TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ ObjectClass {
		$$ = $6;
		$$->Identifier = $1;
		$$->lhs_params = $3;
		name_line($$, $1);
	}
	;

ParameterArgumentList:
	ParameterArgumentName {
		int ret;
		$$ = asn1p_paramlist_new(yylineno);
		checkmem($$);
		ret = asn1p_paramlist_add_param_expr($$,
			$1.governor, $1.governor_expr, $1.argument);
		checkmem(ret == 0);
		asn1p_ref_free($1.governor);
		asn1p_expr_free($1.governor_expr);
		free($1.argument);
	}
	| ParameterArgumentList ',' ParameterArgumentName {
		int ret;
		$$ = $1;
		ret = asn1p_paramlist_add_param_expr($$,
			$3.governor, $3.governor_expr, $3.argument);
		checkmem(ret == 0);
		asn1p_ref_free($3.governor);
		asn1p_expr_free($3.governor_expr);
		free($3.argument);
	}
	;
	
ParameterArgumentName:
	TypeRefName {
		$$.governor = NULL;
		$$.governor_expr = NULL;
		$$.argument = $1;
	}
	| UntaggedType ':' Identifier {
		$$.governor = NULL;
		$$.governor_expr = $1;
		$$.argument = $3;
	}
	| UntaggedType ':' TypeRefName {
		$$.governor = NULL;
		$$.governor_expr = $1;
		$$.argument = $3;
	}
	| Tag UntaggedType ':' Identifier {
		$$.governor = NULL;
		$$.governor_expr = $2;
		$$.governor_expr->tag = $1;
		$$.argument = $4;
	}
	| Tag UntaggedType ':' TypeRefName {
		$$.governor = NULL;
		$$.governor_expr = $2;
		$$.governor_expr->tag = $1;
		$$.argument = $4;
	}
	;

ActualParameterList:
	ActualParameter {
		$$ = NEW_EXPR();
		checkmem($$);
		asn1p_expr_add($$, $1);
	}
	| ActualParameterList ',' ActualParameter {
		$$ = $1;
		asn1p_expr_add($$, $3);
	}
	;

ActualParameter:
	UntaggedType    /* act. Type */
	| SelectionType
	| Tag optTag UntaggedType {
		if(tag_around(&$2.tag, &$1)) YYABORT;
		$$ = $3;
		$$->tag = $2.tag;
		$$->jer_base64 = $2.base64;
		$$->jer_prefix = $2.jer;
	}
	| SimpleValue {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = strdup("?");
		$$->expr_type = A1TC_REFERENCE;
		$$->meta_type = AMT_VALUE;
		$$->value = $1;
	}
	| DefinedValue {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = strdup("?");
		$$->expr_type = A1TC_REFERENCE;
		$$->meta_type = AMT_VALUE;
		$$->value = $1;
	}
	/* an open type value, Type ":" Value (X.681 14.6, X.683 9.5) */
	| UntaggedType ':' TypedValue {
		$$ = open_type_actual($1, $3);
		checkmem($$);
	}
	| SelectionType ':' TypedValue {
		$$ = open_type_actual($1, $3);
		checkmem($$);
	}
	/* (the tag is part of the type of the value) */
	| Tag optTag UntaggedType ':' TypedValue {
		if(tag_around(&$2.tag, &$1)) YYABORT;
		$3->tag = $2.tag;
		$3->jer_base64 = $2.base64;
		$3->jer_prefix = $2.jer;
		$$ = open_type_actual($3, $5);
		checkmem($$);
	}
	| Identifier ':' Value {
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		asn1p_value_t *cv = asn1p_value_fromint(0);
		checkmem(cv);
		cv->type = ATV_CHOICE_IDENTIFIER;
		cv->value.choice_identifier.identifier = $1;
		cv->value.choice_identifier.value = $3;
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = strdup("?");
		$$->expr_type = A1TC_REFERENCE;
		$$->meta_type = AMT_VALUE;
		$$->value = cv;
	}
	| '{' { asn1p_lexer_hack_push_opaque_state(); } Opaque {
		/* Value (constructed) or ValueSet / ObjectSet: resolved by governor */
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = strdup("?");
		$$->expr_type = A1TC_REFERENCE;
		$$->meta_type = AMT_VALUE;
		$$->value = asn1p_value_frombuf($3.buf, $3.len, 0);
		checkmem($$->value);
		$$->value->type = ATV_UNPARSED;
		checkmem(asn1p_value_blank_comments($$->value) == 0);
	}
	;

/*
	| '{' ActualParameter '}' {
		$$ = NEW_EXPR();
		checkmem($$);
		asn1p_expr_add($$, $2);
		$$->expr_type = A1TC_PARAMETRIZED;
		$$->meta_type = AMT_TYPE;
	}
	;
*/

/*
 * A collection of constructed data type members.
 */
optComponentTypeLists:
	{ $$ = NEW_EXPR(); }
	| ComponentTypeLists { $$ = $1; };

ComponentTypeLists:
	ComponentType {
		$$ = NEW_EXPR();
		checkmem($$);
		asn1p_expr_add($$, $1);
	}
	| ComponentTypeLists ',' ComponentType {
		$$ = $1;
		if($3->expr_type != A1TC_EXTENSIBLE
		   && check_version_number($$, -1))
			YYABORT;
		asn1p_expr_add($$, $3);
	}
	| ComponentTypeLists ',' TOK_VBracketLeft optVersionNumber ComponentTypeLists TOK_VBracketRight {
		$$ = $1;
		if(check_version_number($$, $4))
			YYABORT;
		$5->meta_type = AMT_TYPE;
		$5->expr_type = ASN_CONSTR_SEQUENCE;
		$5->marker.flags |= EM_OPTIONAL;
		$5->ext_version = $4 < 0 ? -1 : $4;
		asn1p_expr_add($$, $5);
	}
	;

/* The "VersionNumber" of a [[ ]] group, -1 when there is none */
optVersionNumber:
	{ $$ = -1; }
	| TOK_number ':' { $$ = $1; }
	;

ComponentType:
	Identifier MaybeIndirectTaggedType optMarker {
		$$ = $2;
		assert($$->Identifier == 0);
		$$->Identifier = $1;
		$3.flags |= $$->marker.flags;
		$$->marker = $3;
		name_line($$, $1);
	}
	| Identifier SelectionType optMarker {
		$$ = $2;
		assert($$->Identifier == 0);
		$$->Identifier = $1;
		$3.flags |= $$->marker.flags;
		$$->marker = $3;
		name_line($$, $1);
	}
	| SelectionType optMarker {
		$$ = $1;
		$2.flags |= $$->marker.flags;
		$$->marker = $2;
		_name_selection($$);
	}
	| MaybeIndirectTaggedType optMarker {
		$$ = $1;
		$2.flags |= $$->marker.flags;
		$$->marker = $2;
		_fixup_anonymous_identifier($$);
	}
	| TOK_COMPONENTS TOK_OF MaybeIndirectTaggedType {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->meta_type = $3->meta_type;
		$$->expr_type = A1TC_COMPONENTS_OF;
		$$->_lineno = $3->_lineno = $<a_int>2;
		asn1p_expr_add($$, $3);
	}
	| ExtensionAndException {
		$$ = $1;
	}
	;

AlternativeTypeLists:
	AlternativeType {
		$$ = NEW_EXPR();
		checkmem($$);
		asn1p_expr_add($$, $1);
	}
	| AlternativeTypeLists ',' AlternativeType {
		$$ = $1;
		if($3->expr_type != A1TC_EXTENSIBLE
		   && check_version_number($$, -1))
			YYABORT;
		asn1p_expr_add($$, $3);
	}
	/*
	 * X.680 29.1: the brackets of a CHOICE only group alternatives for
	 * the reader, each of which stays an alternative of the CHOICE.
	 */
	| AlternativeTypeLists ',' TOK_VBracketLeft optVersionNumber AlternativeGroupTypes TOK_VBracketRight {
		asn1p_expr_t *m;
		int group = 1;
		$$ = $1;
		if($$->ext_markers != 1) {
			fprintf(stderr, "ERROR: a [[ ]] group of a CHOICE at "
				"line %d is not among the extension additions "
				"(X.680 29.1)\n", $5->_lineno);
			YYABORT;
		}
		if(check_version_number($$, $4))
			YYABORT;
		while((m = TQ_REMOVE(&($5->members), next))) {
			m->ext_version = $4 < 0 ? 0 : $4;
			m->choice_group = group;
			group = 2;
			asn1p_expr_add($$, m);
		}
		asn1p_expr_free($5);
	}
	;

AlternativeGroupTypes:
	AlternativeType {
		$$ = NEW_EXPR();
		checkmem($$);
		if($1->expr_type == A1TC_EXTENSIBLE) {
			fprintf(stderr, "ERROR: \"...\" in a [[ ]] group at "
				"line %d (X.680 29.1)\n", $1->_lineno);
			YYABORT;
		}
		$$->_lineno = $1->_lineno;
		asn1p_expr_add($$, $1);
	}
	| AlternativeGroupTypes ',' AlternativeType {
		$$ = $1;
		if($3->expr_type == A1TC_EXTENSIBLE) {
			fprintf(stderr, "ERROR: \"...\" in a [[ ]] group at "
				"line %d (X.680 29.1)\n", $3->_lineno);
			YYABORT;
		}
		asn1p_expr_add($$, $3);
	}
	;

AlternativeType:
	Identifier MaybeIndirectTaggedType {
		$$ = $2;
		assert($$->Identifier == 0);
		$$->Identifier = $1;
		name_line($$, $1);
	}
	| Identifier SelectionType {
		$$ = $2;
		assert($$->Identifier == 0);
		$$->Identifier = $1;
		name_line($$, $1);
	}
	| SelectionType {
		$$ = $1;
		_name_selection($$);
	}
	| ExtensionAndException {
		$$ = $1;
	}
	| MaybeIndirectTaggedType {
		$$ = $1;
		_fixup_anonymous_identifier($$);
	}
	;

ObjectClass:
	TOK_CLASS '{' FieldSpec '}' optWithSyntax {
		$$ = $3;
		checkmem($$);
		$$->with_syntax = $5;
		assert($$->expr_type == A1TC_CLASSDEF);
		assert($$->meta_type == AMT_OBJECTCLASS);
	}
	;

optUNIQUE:
	{ $$ = 0; }
	| TOK_UNIQUE { $$ = 1; }
	;

FieldSpec:
	ClassField {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->expr_type = A1TC_CLASSDEF;
		$$->meta_type = AMT_OBJECTCLASS;
		asn1p_expr_add($$, $1);
	}
	| FieldSpec ',' ClassField {
		$$ = $1;
		asn1p_expr_add($$, $3);
	}
	;

	/* X.681 */
ClassField:

	/* TypeFieldSpec ::= typefieldreference TypeOptionalitySpec? */
	TOK_typefieldreference {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = $1;
		name_line($$, $1);
		$$->meta_type = AMT_OBJECTFIELD;
		$$->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		$$->marker.flags = EM_NOMARK;
		$$->marker.default_value = 0;
	}
	| TOK_typefieldreference TOK_OPTIONAL {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = $1;
		name_line($$, $1);
		$$->meta_type = AMT_OBJECTFIELD;
		$$->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		$$->marker.flags = EM_OPTIONAL | EM_INDIRECT;
		$$->marker.default_value = 0;
	}
	/* TypeOptionalitySpec ::= OPTIONAL | DEFAULT Type (X.681 9.3) */
	| TOK_typefieldreference TOK_DEFAULT Type {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = $1;
		name_line($$, $1);
		$$->meta_type = AMT_OBJECTFIELD;
		$$->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		$$->marker.flags = EM_DEFAULT;
		$$->marker.default_value = asn1p_value_fromtype($3);
		checkmem($$->marker.default_value);
	}

	/* FixedTypeValueFieldSpec ::= valuefieldreference Type UNIQUE ? ValueOptionalitySpec ? */
	| TOK_valuefieldreference Type optUNIQUE optMarker {
		$$ = NEW_EXPR();
		$$->Identifier = $1;
		name_line($$, $1);
		$$->meta_type = AMT_OBJECTFIELD;
		$$->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		$$->unique = $3;
		$$->marker = $4;
		asn1p_expr_add($$, $2);
	}

	/*
	 * A type named by capital letters only (E) is lexically also an object
	 * class reference: with UNIQUE it can only be the type of a value field
	 * (X.681 9.2, X.680 12.1, 12.2).
	 */
	| TOK_valuefieldreference TOK_capitalreference TOK_UNIQUE optMarker {
		int ret;
		asn1p_expr_t *tref = NEW_EXPR();
		checkmem(tref);
		tref->reference = asn1p_ref_new(yylineno, currentModule);
		checkmem(tref->reference);
		ret = asn1p_ref_add_component(tref->reference, $2, RLT_CAPITALS);
		checkmem(ret == 0);
		free($2);
		tref->expr_type = A1TC_REFERENCE;
		tref->meta_type = AMT_TYPEREF;
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = $1;
		name_line($$, $1);
		$$->meta_type = AMT_OBJECTFIELD;
		$$->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		$$->unique = 1;
		$$->marker = $4;
		asn1p_expr_add($$, tref);
	}

	/*
	 * The same with a constraint: E (a) is a constrained type, never an
	 * object class (X.681 9.2, X.680 12.1, 12.2, 49.6).
	 */
	| TOK_valuefieldreference TOK_capitalreference ManyConstraints optUNIQUE optMarker {
		int ret;
		asn1p_expr_t *tref = NEW_EXPR();
		checkmem(tref);
		tref->reference = asn1p_ref_new(yylineno, currentModule);
		checkmem(tref->reference);
		ret = asn1p_ref_add_component(tref->reference, $2, RLT_CAPITALS);
		checkmem(ret == 0);
		free($2);
		tref->expr_type = A1TC_REFERENCE;
		tref->meta_type = AMT_TYPEREF;
		tref->constraints = $3;
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = $1;
		name_line($$, $1);
		$$->meta_type = AMT_OBJECTFIELD;
		$$->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		$$->unique = $4;
		$$->marker = $5;
		asn1p_expr_add($$, tref);
	}

	/*
	 * The type of a field written with a reference of capital letters only
	 * (an ObjectClassFieldType CL.&x, X.681 14.1, or a parameterized type
	 * PT{INTEGER}, X.683 9.2): the reference is lexically also an object
	 * class, which the rules above and below take.
	 */
	| TOK_valuefieldreference ClassFieldTypeRef optUNIQUE optMarker {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = $1;
		name_line($$, $1);
		$$->meta_type = AMT_OBJECTFIELD;
		$$->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		$$->unique = $3;
		$$->marker = $4;
		asn1p_expr_add($$, $2);
	}

	/* VariableTypeValueFieldSpec ::= valuefieldreference FieldName ValueOptionalitySpec ? */
	| TOK_valuefieldreference FieldName optMarker {
		$$ = NEW_EXPR();
		$$->Identifier = $1;
		name_line($$, $1);
		$$->meta_type = AMT_OBJECTFIELD;
		$$->expr_type = A1TC_CLASSFIELD_VTVFS;
		$$->reference = $2;
		$$->marker = $3;
	}

	/*  ObjectFieldSpec ::= objectfieldreference DefinedObjectClass ObjectOptionalitySpec ? */
	| TOK_valuefieldreference DefinedObjectClass optMarker {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = $1;
		name_line($$, $1);
		$$->reference = $2;
		$$->meta_type = AMT_OBJECTFIELD;
		$$->expr_type = A1TC_CLASSFIELD_OFS;
		$$->marker = $3;
	}

	/* VariableTypeValueSetFieldSpec ::= valuesetfieldreference FieldName ValueOptionalitySpec ? */
	| TOK_typefieldreference FieldName optMarker {
		$$ = NEW_EXPR();
		$$->Identifier = $1;
		name_line($$, $1);
		$$->meta_type = AMT_OBJECTFIELD;
		$$->expr_type = A1TC_CLASSFIELD_VTVSFS;
		$$->reference = $2;
		$$->marker = $3;
	}

	/* FixedTypeValueSetFieldSpec ::= valuesetfieldreference Type ValueSetOptionalitySpec ? */
	| TOK_typefieldreference Type optMarker {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = $1;
		name_line($$, $1);
		$$->meta_type = AMT_OBJECTFIELD;
		$$->expr_type = A1TC_CLASSFIELD_FTVSFS;
		asn1p_expr_add($$, $2);
		$$->marker = $3;
	}

	/* The same, a value set field of the type E (a) (X.681 9.2) */
	| TOK_typefieldreference TOK_capitalreference ManyConstraints optMarker {
		int ret;
		asn1p_expr_t *tref = NEW_EXPR();
		checkmem(tref);
		tref->reference = asn1p_ref_new(yylineno, currentModule);
		checkmem(tref->reference);
		ret = asn1p_ref_add_component(tref->reference, $2, RLT_CAPITALS);
		checkmem(ret == 0);
		free($2);
		tref->expr_type = A1TC_REFERENCE;
		tref->meta_type = AMT_TYPEREF;
		tref->constraints = $3;
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = $1;
		name_line($$, $1);
		$$->meta_type = AMT_OBJECTFIELD;
		$$->expr_type = A1TC_CLASSFIELD_FTVSFS;
		asn1p_expr_add($$, tref);
		$$->marker = $4;
	}

	/* The same, a value set field (X.681 9.9) */
	| TOK_typefieldreference ClassFieldTypeRef optMarker {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = $1;
		name_line($$, $1);
		$$->meta_type = AMT_OBJECTFIELD;
		$$->expr_type = A1TC_CLASSFIELD_FTVSFS;
		asn1p_expr_add($$, $2);
		$$->marker = $3;
	}

	/*  ObjectSetFieldSpec ::= objectsetfieldreference DefinedObjectClass ObjectOptionalitySpec ? */
	| TOK_typefieldreference DefinedObjectClass optMarker {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = $1;
		name_line($$, $1);
		$$->reference = $2;
		$$->meta_type = AMT_OBJECTFIELD;
		$$->expr_type = A1TC_CLASSFIELD_OSFS;
		$$->marker = $3;
	}
	;

ClassFieldTypeRef:
	ClassFieldTypeRef0
	| ClassFieldTypeRef0 ManyConstraints {
		$$ = $1;
		$$->constraints = $2;
	}
	;

ClassFieldTypeRef0:
	TOK_capitalreference '.' ComplexTypeReferenceAmpList {
		int ret;
		asn1p_ref_t *ref = $3;
		ret = asn1p_ref_add_component(ref, $1, RLT_CAPITALS);
		free($1);
		checkmem(ret == 0);
		/* Move the last element in front, as ComplexTypeReference does */
		{
			struct asn1p_ref_component_s tmp_comp;
			tmp_comp = ref->components[ref->comp_count-1];
			memmove(&ref->components[1], &ref->components[0],
				sizeof(ref->components[0]) * (ref->comp_count - 1));
			ref->components[0] = tmp_comp;
		}
		$$ = NEW_EXPR();
		checkmem($$);
		$$->reference = ref;
		$$->expr_type = A1TC_REFERENCE;
		$$->meta_type = AMT_TYPEREF;
	}
	| TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->reference = qualified_class_field($1, $3, $5);
		checkmem($$->reference);
		$$->expr_type = A1TC_REFERENCE;
		$$->meta_type = AMT_TYPEREF;
	}
	| TOK_capitalreference '{' ActualParameterList '}' {
		int ret;
		asn1p_ref_t *ref = asn1p_ref_new(yylineno, currentModule);
		checkmem(ref);
		ret = asn1p_ref_add_component(ref, $1, RLT_CAPITALS);
		free($1);
		checkmem(ret == 0);
		$$ = NEW_EXPR();
		checkmem($$);
		$$->reference = ref;
		$$->rhs_pspecs = $3;
		$$->expr_type = A1TC_REFERENCE;
		$$->meta_type = AMT_TYPEREF;
	}
	;

optWithSyntax:
	{ $$ = 0; }
	| WithSyntax {
		$$ = $1;
	}
	;

WithSyntax:
	TOK_WITH TOK_SYNTAX '{'
		{ asn1p_lexer_hack_enable_with_syntax(); }
		WithSyntaxList
		'}' {
		$$ = $5;
	}
	;

WithSyntaxList:
	WithSyntaxToken {
		$$ = asn1p_wsyntx_new();
		TQ_ADD(&($$->chunks), $1, next);
	}
	| WithSyntaxList WithSyntaxToken {
		$$ = $1;
		TQ_ADD(&($$->chunks), $2, next);
	}
	;

WithSyntaxToken:
	TOK_whitespace {
		$$ = asn1p_wsyntx_chunk_fromstring($1.buf, 0);
		$$->type = WC_WHITESPACE;
	}
	| TOK_Literal {
		if(wsyntx_reserved_word($1))
		{
			fprintf(stderr, "ERROR: \"%s\" at line %d is a reserved word which "
				"must not be a literal of WITH SYNTAX\n", $1, yylineno);
			return asn1p_report("Forbidden WITH SYNTAX literal (X.681 10.6)");
		}
		$$ = asn1p_wsyntx_chunk_fromstring($1, 0);
	}
	| PrimitiveFieldReference {
		$$ = asn1p_wsyntx_chunk_fromstring($1.name, 0);
		$$->type = WC_FIELD;
	}
	| '[' WithSyntaxList ']' {
		$$ = asn1p_wsyntx_chunk_fromsyntax($2);
	}
	;

ExtensionAndException:
	TOK_ThreeDots {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = strdup("...");
		checkmem($$->Identifier);
		$$->expr_type = A1TC_EXTENSIBLE;
		$$->meta_type = AMT_TYPE;
	}
	| TOK_ThreeDots '!' ExceptionIdentification {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = strdup("...");
		checkmem($$->Identifier);
		if($3 && $3->type == ATV_OPEN_TYPE)
			$$->exception = $3;
		else
			$$->value = $3;
		$$->expr_type = A1TC_EXTENSIBLE;
		$$->meta_type = AMT_TYPE;
	}
	;

/*
 * X.680 53.4: ExceptionIdentification ::= SignedNumber | DefinedValue
 * | Type ":" Value. It adds nothing to the code (53.3); the fixer checks
 * the value.
 */
ExceptionIdentification:
	DefinedValue
	| SignedNumber
	| UntaggedType ':' Value {
		$$ = open_type_value($1, $3);
		checkmem($$);
	}
	| SelectionType ':' Value {
		$$ = open_type_value($1, $3);
		checkmem($$);
	}
	/* a tagged type is a Type too; its tag says nothing of the value */
	| Tag optTag UntaggedType ':' Value {
		$$ = open_type_value($3, $5);
		checkmem($$);
	}
	;

Type: TaggedType | SelectionType;

/*
 * SelectionType (X.680 30.1); the fixer puts the type of the alternative in
 * its place.
 */
SelectionType:
	TOK_identifier '<' Type {
		$$ = $3;
		checkmem($$);
		checkmem(_add_selection($$, $1));
	}
	| Tag optTag TOK_identifier '<' Type {
		$$ = $5;
		checkmem($$);
		checkmem(_add_selection($$, $3));
		$$->jer_base64 = $2.base64;
		$$->jer_prefix = $2.jer;
		/* (tags written after "<" are those of the CHOICE type) */
		if(tag_around(&$2.tag, &$1)) YYABORT;
		if(tag_around(&$$->tag, &$2.tag)) YYABORT;
	};

TaggedType:
    optTag UntaggedType {
        $$ = $2;
        $$->tag = $1.tag;
        $$->jer_base64 = $1.base64;
        $$->jer_prefix = $1.jer;
    }
    ;

DefinedUntaggedType:
	DefinedType optManyConstraints {
		$$ = $1;
		/*
		 * Outer constraint for SEQUENCE OF and SET OF applies
		 * to the inner type.
		 */
		if($$->expr_type == ASN_CONSTR_SEQUENCE_OF
		|| $$->expr_type == ASN_CONSTR_SET_OF) {
			ASSIGN_INNER_CONSTRAINTS(TQ_FIRST(&($$->members)), $2);
		} else {
			if($$->constraints) {
				assert(!$2);
				/* Check this : optManyConstraints is not used ?! */
				asn1p_constraint_free($2);
			} else {
				$$->constraints = $2;
			}
		}
	}
	;

UntaggedType:
	TypeDeclaration optManyConstraints {
		$$ = $1;
		/*
		 * Outer constraint for SEQUENCE OF and SET OF applies
		 * to the inner type.
		 */
		if($$->expr_type == ASN_CONSTR_SEQUENCE_OF
		|| $$->expr_type == ASN_CONSTR_SET_OF) {
			ASSIGN_INNER_CONSTRAINTS(TQ_FIRST(&($$->members)), $2);
		} else {
			if($$->constraints) {
				assert(!$2);
				/* Check this : optManyConstraints is not used ?! */
				asn1p_constraint_free($2);
			} else {
				$$->constraints = $2;
			}
		}
	}
	;

MaybeIndirectTaggedType:
    optTag MaybeIndirectTypeDeclaration optManyConstraints {
		$$ = $2;
		$$->tag = $1.tag;
        $$->jer_base64 = $1.base64;
        $$->jer_prefix = $1.jer;
		/*
		 * Outer constraint for SEQUENCE OF and SET OF applies
		 * to the inner type.
		 */
		if($$->expr_type == ASN_CONSTR_SEQUENCE_OF
		|| $$->expr_type == ASN_CONSTR_SET_OF) {
			ASSIGN_INNER_CONSTRAINTS(TQ_FIRST(&($$->members)), $3);
		} else {
			if($$->constraints) {
				assert(!$2);
				/* Check this : optManyConstraints is not used ?! */
				asn1p_constraint_free($3);
			} else {
				$$->constraints = $3;
			}
		}
	}
    ;

NSTD_IndirectMarker:
	{
		$$ = asn1p_as_pointer ? EM_INDIRECT : 0;
		asn1p_as_pointer = 0;
	}
	;

/*
 * A selection type as the element of a list (X.680 26.1, 28.1): constraints
 * after it are read as those of any element.
 */
ElementSelection:
	TOK_identifier '<' MaybeIndirectTypeDeclaration {
		$$ = $3;
		checkmem(_add_selection($$, $1));
	}
	| TOK_identifier '<' ElementSelection {
		$$ = $3;
		checkmem(_add_selection($$, $1));
	}
	;

MaybeIndirectTypeDeclaration:
    NSTD_IndirectMarker TypeDeclaration {
        $$ = $2;
		$$->marker.flags |= $1;

		if(($$->marker.flags & EM_INDIRECT)
		&& ($$->marker.flags & EM_OPTIONAL) != EM_OPTIONAL) {
			fprintf(stderr,
				"INFO: Directive <ASN1C:RepresentAsPointer> "
				"applied to %s at %s:%d\n",
				ASN_EXPR_TYPE2STR($$->expr_type)
					?  ASN_EXPR_TYPE2STR($$->expr_type)
					: "member",
				ASN_FILENAME, $$->_lineno
			);
		}
    }
    ;

TypeDeclaration:
    ConcreteTypeDeclaration
    | DefinedType;

ConcreteTypeDeclaration:
	BuiltinType
	| ConstructedType
	;

ConstructedType:
	TOK_CHOICE '{' AlternativeTypeLists '}' {
		$$ = $3;
		assert($$->expr_type == A1TC_INVALID);
		$$->expr_type = ASN_CONSTR_CHOICE;
		$$->meta_type = AMT_TYPE;
	}
	| TOK_SEQUENCE '{' optComponentTypeLists '}' {
		$$ = $3;
		assert($$->expr_type == A1TC_INVALID);
		$$->expr_type = ASN_CONSTR_SEQUENCE;
		$$->meta_type = AMT_TYPE;
	}
	| TOK_SET '{' optComponentTypeLists '}' {
		$$ = $3;
		assert($$->expr_type == A1TC_INVALID);
		$$->expr_type = ASN_CONSTR_SET;
		$$->meta_type = AMT_TYPE;
	}
	| TOK_SEQUENCE optSizeOrConstraint TOK_OF ElementSelection {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->constraints = $2;
		$$->expr_type = ASN_CONSTR_SEQUENCE_OF;
		$$->meta_type = AMT_TYPE;
		$4->_lineno = $<a_int>3;
		$4->Identifier = 0;
		asn1p_expr_add($$, $4);
	}
	| TOK_SEQUENCE optSizeOrConstraint TOK_OF Identifier ElementSelection {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->constraints = $2;
		$$->expr_type = ASN_CONSTR_SEQUENCE_OF;
		$$->meta_type = AMT_TYPE;
		$5->_lineno = $<a_int>3;
		$5->Identifier = $4;
		asn1p_expr_add($$, $5);
	}
	| TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier Tag optTag ElementSelection {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->constraints = $2;
		$$->expr_type = ASN_CONSTR_SEQUENCE_OF;
		$$->meta_type = AMT_TYPE;
		$7->_lineno = $<a_int>3;
		$7->Identifier = $4;
		if(tag_around(&$6.tag, &$5)) YYABORT;
		$7->tag = $6.tag;
		$7->jer_base64 = $6.base64;
		$7->jer_prefix = $6.jer;
		asn1p_expr_add($$, $7);
	}
	| TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->constraints = $2;
		$$->expr_type = ASN_CONSTR_SEQUENCE_OF;
		$$->meta_type = AMT_TYPE;
		/* The element begins at OF: its type is read further. */
		$6->_lineno = $<a_int>3;
		$6->Identifier = $4;
		$6->tag = $5.tag;
		$6->jer_base64 = $5.base64;
        $6->jer_prefix = $5.jer;
		asn1p_expr_add($$, $6);
	}
	| TOK_SET optSizeOrConstraint TOK_OF ElementSelection {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->constraints = $2;
		$$->expr_type = ASN_CONSTR_SET_OF;
		$$->meta_type = AMT_TYPE;
		$4->_lineno = $<a_int>3;
		$4->Identifier = 0;
		asn1p_expr_add($$, $4);
	}
	| TOK_SET optSizeOrConstraint TOK_OF Identifier ElementSelection {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->constraints = $2;
		$$->expr_type = ASN_CONSTR_SET_OF;
		$$->meta_type = AMT_TYPE;
		$5->_lineno = $<a_int>3;
		$5->Identifier = $4;
		asn1p_expr_add($$, $5);
	}
	| TOK_SET optSizeOrConstraint TOK_OF optIdentifier Tag optTag ElementSelection {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->constraints = $2;
		$$->expr_type = ASN_CONSTR_SET_OF;
		$$->meta_type = AMT_TYPE;
		$7->_lineno = $<a_int>3;
		$7->Identifier = $4;
		if(tag_around(&$6.tag, &$5)) YYABORT;
		$7->tag = $6.tag;
		$7->jer_base64 = $6.base64;
		$7->jer_prefix = $6.jer;
		asn1p_expr_add($$, $7);
	}
	| TOK_SET optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->constraints = $2;
		$$->expr_type = ASN_CONSTR_SET_OF;
		$$->meta_type = AMT_TYPE;
		/* The element begins at OF: its type is read further. */
		$6->_lineno = $<a_int>3;
		$6->Identifier = $4;
		$6->tag = $5.tag;
		$6->jer_base64 = $5.base64;
        $6->jer_prefix = $5.jer;
		asn1p_expr_add($$, $6);
	}
	| TOK_ANY 					{
		$$ = NEW_EXPR();
		checkmem($$);
		$$->expr_type = ASN_TYPE_ANY;
		$$->meta_type = AMT_TYPE;
	}
	| TOK_ANY TOK_DEFINED TOK_BY Identifier		{
		int ret;
		$$ = NEW_EXPR();
		checkmem($$);
		$$->reference = asn1p_ref_new(yylineno, currentModule);
		ret = asn1p_ref_add_component($$->reference,
			$4, RLT_lowercase);
		checkmem(ret == 0);
		$$->expr_type = ASN_TYPE_ANY;
		$$->meta_type = AMT_TYPE;
		free($4);
	}
	| TOK_INSTANCE TOK_OF ComplexTypeReference {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->reference = $3;
		$$->expr_type = A1TC_INSTANCE;
		$$->meta_type = AMT_TYPE;
	}
	;

/*
 * A type name consisting of several components.
 * === EXAMPLE ===
 * === EOF ===
 */
ComplexTypeReference:
	TOK_typereference {
		int ret;
		$$ = asn1p_ref_new(yylineno, currentModule);
		checkmem($$);
		ret = asn1p_ref_add_component($$, $1, RLT_UNKNOWN);
		checkmem(ret == 0);
		free($1);
	}
	| TOK_capitalreference {
		int ret;
		$$ = asn1p_ref_new(yylineno, currentModule);
		checkmem($$);
		ret = asn1p_ref_add_component($$, $1, RLT_CAPITALS);
		free($1);
		checkmem(ret == 0);
	}
	| TOK_typereference '.' TypeRefName {
		int ret;
		$$ = asn1p_ref_new(yylineno, currentModule);
		checkmem($$);
		ret = asn1p_ref_add_component($$, $1, RLT_UNKNOWN);
		checkmem(ret == 0);
		ret = asn1p_ref_add_component($$, $3, RLT_UNKNOWN);
		checkmem(ret == 0);
		free($1);
		free($3);
	}
	| TOK_capitalreference '.' TypeRefName {
		int ret;
		$$ = asn1p_ref_new(yylineno, currentModule);
		checkmem($$);
		ret = asn1p_ref_add_component($$, $1, RLT_UNKNOWN);
		checkmem(ret == 0);
		ret = asn1p_ref_add_component($$, $3, RLT_UNKNOWN);
		checkmem(ret == 0);
		free($1);
		free($3);
	}
	/*
	 * "Set.&v": ValueSetFromObjects (X.681 15.1),
	 * told apart by the fixer. The name goes in front of the fields.
	 */
	| TOK_typereference '.' ComplexTypeReferenceAmpList {
		$$ = named_field_ref($1, RLT_UNKNOWN, $3);
		checkmem($$);
	}
	| TOK_capitalreference '.' TOK_typereference '.' ComplexTypeReferenceAmpList {
		$$ = named_field_ref($1, RLT_UNKNOWN,
			named_field_ref($3, RLT_UNKNOWN, $5));
		checkmem($$);
	}
	| TOK_typereference '.' TOK_typereference '.' ComplexTypeReferenceAmpList {
		$$ = named_field_ref($1, RLT_UNKNOWN,
			named_field_ref($3, RLT_UNKNOWN, $5));
		checkmem($$);
	}
	| TOK_capitalreference '.' ComplexTypeReferenceAmpList {
		int ret;
		$$ = $3;
		ret = asn1p_ref_add_component($$, $1, RLT_CAPITALS);
		free($1);
		checkmem(ret == 0);
		/*
		 * Move the last element infront.
		 */
		{
			struct asn1p_ref_component_s tmp_comp;
			tmp_comp = $$->components[$$->comp_count-1];
			memmove(&$$->components[1],
				&$$->components[0],
				sizeof($$->components[0])
				* ($$->comp_count - 1));
			$$->components[0] = tmp_comp;
		}
	}
	/*
	 * An ObjectClassFieldType with the class of another module
	 * (X.681 14.1, X.680 13.20): "M.CL.&id". The reference keeps CL and
	 * the fields; the module is in via_module, where the lookup of the
	 * class takes it.
	 */
	| TOK_typereference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList {
		$$ = qualified_class_field($1, $3, $5);
		checkmem($$);
	}
	| TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList {
		$$ = qualified_class_field($1, $3, $5);
		checkmem($$);
	}
	/*
	 * TypeFromObject (X.680 17.3, X.681 15.1), also of an object of
	 * another module: "M.obj.&Type".
	 */
	| TOK_typefromobject {
		$$ = object_field_ref(yylineno, currentModule, NULL, $1);
		checkmem($$);
	}
	| TOK_typereference '.' TOK_typefromobject {
		$$ = object_field_ref(yylineno, currentModule, $1, $3);
		checkmem($$);
	}
	| TOK_capitalreference '.' TOK_typefromobject {
		$$ = object_field_ref(yylineno, currentModule, $1, $3);
		checkmem($$);
	}
	;

ComplexTypeReferenceAmpList:
	ComplexTypeReferenceElement {
		int ret;
		$$ = asn1p_ref_new(yylineno, currentModule);
		checkmem($$);
		ret = asn1p_ref_add_component($$, $1.name, $1.lex_type);
		free($1.name);
		checkmem(ret == 0);
	}
	| ComplexTypeReferenceAmpList '.' ComplexTypeReferenceElement {
		int ret;
		$$ = $1;
		ret = asn1p_ref_add_component($$, $3.name, $3.lex_type);
		free($3.name);
		checkmem(ret == 0);
	}
	;

ComplexTypeReferenceElement:	PrimitiveFieldReference;

PrimitiveFieldReference:
	/* "&Type1" */
	TOK_typefieldreference {
		$$.lex_type = RLT_AmpUppercase;
		$$.name = $1;
	}
	/* "&id" */
	| TOK_valuefieldreference {
		$$.lex_type = RLT_Amplowercase;
		$$.name = $1;
	}
	;


FieldName:
	/* "&Type1" */
	TOK_typefieldreference {
		$$ = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component($$, $1, RLT_AmpUppercase);
		free($1);
	}
	| FieldName '.' TOK_typefieldreference {
		$$ = $$;
		asn1p_ref_add_component($$, $3, RLT_AmpUppercase);
		free($3);
	}
	| FieldName '.' TOK_valuefieldreference {
		$$ = $$;
		asn1p_ref_add_component($$, $3, RLT_Amplowercase);
		free($3);
	}
	;

DefinedObjectClass:
	TOK_capitalreference {
		$$ = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component($$, $1, RLT_CAPITALS);
		free($1);
	}
	/* ExternalObjectClassReference (X.681 9.2, X.680 13.20): "M.CL" */
	| TOK_capitalreference '.' TOK_capitalreference {
		$$ = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component($$, $3, RLT_CAPITALS);
		$$->via_module = $1;
		free($3);
	}
	;


/*
 * === EXAMPLE ===
 * value INTEGER ::= 1
 * === EOF ===
 */
ValueAssignment:
	Identifier Type TOK_PPEQ TypedValue {
		$$ = $2;
		assert($$->Identifier == NULL);
		$$->Identifier = $1;
		$$->meta_type = AMT_VALUE;
		$$->value = $4;
		name_line($$, $1);
	}
	/* ParameterizedValueAssignment (X.683 8.2) */
	| Identifier '{' ParameterArgumentList '}' Type TOK_PPEQ TypedValue {
		$$ = $5;
		assert($$->Identifier == NULL);
		$$->Identifier = $1;
		$$->lhs_params = $3;
		$$->meta_type = AMT_VALUE;
		$$->value = $7;
		name_line($$, $1);
	}
	;

Value:
	NonContainingValue
	| TOK_CONTAINING Value {
		$$ = asn1p_value_fromint(0);
		checkmem($$);
		$$->type = ATV_CONTAINING;
		$$->value.v_value = $2;
	}
	;

NonContainingValue:
	SimpleValue
	| DefinedValue
	| Identifier ':' Value {
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		$$ = asn1p_value_fromint(0);
		checkmem($$);
		$$->type = ATV_CHOICE_IDENTIFIER;
		$$->value.choice_identifier.identifier = $1;
		$$->value.choice_identifier.value = $3;
	}
	| '{' { asn1p_lexer_hack_push_opaque_state(); } Opaque {
		$$ = asn1p_value_frombuf($3.buf, $3.len, 0);
		checkmem($$);
		$$->type = ATV_UNPARSED;
		checkmem(asn1p_value_blank_comments($$) == 0);
	}
    ;

SimpleValue:
	TOK_NULL {
		$$ = asn1p_value_fromint(0);
		checkmem($$);
		$$->type = ATV_NULL;
	}
	| TOK_FALSE {
		$$ = asn1p_value_fromint(0);
		checkmem($$);
		$$->type = ATV_FALSE;
	}
	| TOK_TRUE {
		$$ = asn1p_value_fromint(1);
		checkmem($$);
		$$->type = ATV_TRUE;
	}
	| SignedNumber
	| RealValue
	| RestrictedCharacterStringValue
	| BitStringValue
	;

/* The actual parameters of a parameterized value */
ValueActuals:
	'{' ActualParameterList '}' { $$ = $2; }
	/* p{1, 2} and p{1, 2, 3, 4} are scanned as a tuple or a quadruple */
	| TOK_tuple {
		$$ = NEW_EXPR();
		int i;
		checkmem($$);
		for(i = 1; i >= 0; i--) {
			asn1p_expr_t *p = NEW_EXPR();
			checkmem(p);
			p->Identifier = strdup("?");
			p->expr_type = A1TC_REFERENCE;
			p->meta_type = AMT_VALUE;
			p->value = asn1p_value_fromint(i ? (($1 >> 4) & 0x7) : ($1 & 0xf));
			checkmem(p->value);
			asn1p_expr_add($$, p);
		}
	}
	| TOK_quadruple {
		$$ = NEW_EXPR();
		int i;
		checkmem($$);
		for(i = 3; i >= 0; i--) {
			asn1p_expr_t *p = NEW_EXPR();
			checkmem(p);
			p->Identifier = strdup("?");
			p->expr_type = A1TC_REFERENCE;
			p->meta_type = AMT_VALUE;
			p->value = asn1p_value_fromint(($1 >> (i * 8)) & 0xff);
			checkmem(p->value);
			asn1p_expr_add($$, p);
		}
	}
	;

DefinedValue:
	IdentifierAsValue
	/* ValueFromObject (X.681 15.1): "obj.&value", "M.obj.&value" */
	| TOK_valuefromobject {
		asn1p_ref_t *ref = object_field_ref(yylineno, currentModule,
			NULL, $1);
		checkmem(ref);
		$$ = asn1p_value_fromref(ref, 0);
		checkmem($$);
	}
	| TOK_typereference '.' TOK_valuefromobject {
		asn1p_ref_t *ref = object_field_ref(yylineno, currentModule,
			$1, $3);
		checkmem(ref);
		$$ = asn1p_value_fromref(ref, 0);
		checkmem($$);
	}
	/* a module whose name is all capitals (X.680 14.6) */
	| TOK_capitalreference '.' TOK_valuefromobject {
		asn1p_ref_t *ref = object_field_ref(yylineno, currentModule,
			$1, $3);
		checkmem(ref);
		$$ = asn1p_value_fromref(ref, 0);
		checkmem($$);
	}
	/* ParameterizedValue (X.683 9.2): p{ ActualParameterList } */
	| IdentifierAsReference ValueActuals {
		$$ = asn1p_value_fromref($1, 0);
		checkmem($$);
		$$->pspecs = $2;
	}
	/*
	 * ValueFromObject of a ParameterizedObject (X.681 15.1, X.683 9.2):
	 * "p{a}.&v", "M.p{a}.&v".
	 */
	| IdentifierAsReference ValueActuals '.' ComplexTypeReferenceAmpList {
		asn1p_ref_t *ref = $1;
		checkmem(append_fields(ref, $4) == 0);
		$$ = asn1p_value_fromref(ref, 0);
		checkmem($$);
		$$->pspecs = $2;
	}
	| TOK_typereference '.' Identifier ValueActuals '.' ComplexTypeReferenceAmpList {
		asn1p_ref_t *ref = named_field_ref($3, RLT_lowercase, $6);
		checkmem(ref);
		ref = named_field_ref($1, RLT_UNKNOWN, ref);
		checkmem(ref);
		$$ = asn1p_value_fromref(ref, 0);
		checkmem($$);
		$$->pspecs = $4;
	}
	| TOK_capitalreference '.' Identifier ValueActuals '.' ComplexTypeReferenceAmpList {
		asn1p_ref_t *ref = named_field_ref($3, RLT_lowercase, $6);
		checkmem(ref);
		ref = named_field_ref($1, RLT_UNKNOWN, ref);
		checkmem(ref);
		$$ = asn1p_value_fromref(ref, 0);
		checkmem($$);
		$$->pspecs = $4;
	}
	/*
	 * ExternalValueReference ::= modulereference "." valuereference. The
	 * modulereference is a token here, not TypeRefName, so that the same
	 * prefix is shared with the Module.Type of ComplexTypeReference:
	 * an object written as Module.object in an object set (X.681 12.3).
	 */
	| TOK_typereference '.' Identifier {
		asn1p_ref_t *ref;
		int ret;
		ref = asn1p_ref_new(yylineno, currentModule);
		checkmem(ref);
		ret = asn1p_ref_add_component(ref, $1, RLT_UNKNOWN);
		checkmem(ret == 0);
		ret = asn1p_ref_add_component(ref, $3, RLT_lowercase);
		checkmem(ret == 0);
		$$ = asn1p_value_fromref(ref, 0);
		checkmem($$);
		free($1);
		free($3);
	}
	| TOK_capitalreference '.' Identifier {
		asn1p_ref_t *ref;
		int ret;
		ref = asn1p_ref_new(yylineno, currentModule);
		checkmem(ref);
		ret = asn1p_ref_add_component(ref, $1, RLT_UNKNOWN);
		checkmem(ret == 0);
		ret = asn1p_ref_add_component(ref, $3, RLT_lowercase);
		checkmem(ret == 0);
		$$ = asn1p_value_fromref(ref, 0);
		checkmem($$);
		free($1);
		free($3);
	}
	/*
	 * ParameterizedValue (X.683 9.2) named by an ExternalValueReference:
	 * M.p{ ActualParameterList }
	 */
	| TOK_typereference '.' Identifier '{' ActualParameterList '}' {
		$$ = external_pvalue(yylineno, currentModule, $1, $3, $5);
		checkmem($$);
	}
	| TOK_capitalreference '.' Identifier '{' ActualParameterList '}' {
		$$ = external_pvalue(yylineno, currentModule, $1, $3, $5);
		checkmem($$);
	}
	;


RestrictedCharacterStringValue:
	TOK_cstring {
		$$ = asn1p_value_frombuf($1.buf, $1.len, 0);
		checkmem($$);
		$$->string_folded = $1.folded;
	}
	| TOK_tuple {
		$$ = asn1p_value_fromint($1);
		checkmem($$);
		$$->type = ATV_TUPLE;
	}
	| TOK_quadruple {
		$$ = asn1p_value_fromint($1);
		checkmem($$);
		$$->type = ATV_QUADRUPLE;
	}
	;
Opaque:
    OpaqueFirstToken {
		checkmem($1.len < INT_MAX);
		$$.len = $1.len + 1;
		$$.capacity = (size_t)$$.len + 1;
		$$.buf = malloc($$.capacity);
		checkmem($$.buf);
		$$.buf[0] = '{';
		memcpy($$.buf + 1, $1.buf, $1.len);
		$$.buf[$$.len] = '\0';
		free($1.buf);
    }
	| Opaque TOK_opaque {
		checkmem($2.len <= INT_MAX - $1.len);
		$$.len = $1.len + $2.len;
		if((size_t)$$.len >= $$.capacity) {
			$$.capacity = 2 * (size_t)$$.len + 1;
			$$.buf = realloc($1.buf, $$.capacity);
			checkmem($$.buf);
		}
		memcpy($$.buf + $1.len, $2.buf, $2.len);
		$$.buf[$$.len] = '\0';
		free($2.buf);
	}
	;
OpaqueFirstToken:
    TOK_opaque
    | Identifier {
        $$.len = strlen($1);
        $$.buf = $1;
    };

BasicTypeId:
	TOK_NULL { $$ = ASN_BASIC_NULL; }
	| BasicTypeIdNotNull
	;

/* every one but NULL, which is also the value of the null type (X.680 51.3.1) */
BasicTypeIdNotNull:
	TOK_BOOLEAN { $$ = ASN_BASIC_BOOLEAN; }
	| TOK_REAL { $$ = ASN_BASIC_REAL; }
	| TOK_OCTET TOK_STRING { $$ = ASN_BASIC_OCTET_STRING; }
	| TOK_OBJECT TOK_IDENTIFIER { $$ = ASN_BASIC_OBJECT_IDENTIFIER; }
	| TOK_RELATIVE_OID { $$ = ASN_BASIC_RELATIVE_OID; }
	| TOK_EXTERNAL { $$ = ASN_BASIC_EXTERNAL; }
	| TOK_EMBEDDED TOK_PDV { $$ = ASN_BASIC_EMBEDDED_PDV; }
	| TOK_CHARACTER TOK_STRING { $$ = ASN_BASIC_CHARACTER_STRING; }
	| TOK_UTCTime { $$ = ASN_BASIC_UTCTime; }
	| TOK_GeneralizedTime { $$ = ASN_BASIC_GeneralizedTime; }
	| TOK_TIME { $$ = ASN_BASIC_TIME; }
	| TOK_DATE { $$ = ASN_BASIC_DATE; }
	| TOK_TIME_OF_DAY { $$ = ASN_BASIC_TIME_OF_DAY; }
	| TOK_DATE_TIME { $$ = ASN_BASIC_DATE_TIME; }
	| TOK_DURATION { $$ = ASN_BASIC_DURATION; }
	| BasicString
	| BasicTypeId_UniverationCompatible
	;

/*
 * A type identifier which may be used with "{ a(1), b(2) }" clause.
 */
BasicTypeId_UniverationCompatible:
	TOK_INTEGER { $$ = ASN_BASIC_INTEGER; }
	| TOK_ENUMERATED { $$ = ASN_BASIC_ENUMERATED; }
	| TOK_BIT TOK_STRING { $$ = ASN_BASIC_BIT_STRING; }
	;

BuiltinType:
	BasicTypeId {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->expr_type = $1;
		$$->meta_type = AMT_TYPE;
	}
    | NamedBuiltinType
	;

NamedBuiltinType:
    TOK_INTEGER '{' NamedNumberList '}' {
        $$ = $3;
        $$->expr_type = ASN_BASIC_INTEGER;
        $$->meta_type = AMT_TYPE;
    }
    | TOK_ENUMERATED '{' Enumerations '}' {
        $$ = $3;
        $$->expr_type = ASN_BASIC_ENUMERATED;
        $$->meta_type = AMT_TYPE;
    }
    | TOK_BIT TOK_STRING '{' NamedBitList '}' {
        $$ = $4;
        $$->expr_type = ASN_BASIC_BIT_STRING;
        $$->meta_type = AMT_TYPE;
    }
    | TOK_ExtValue_BIT_STRING '{' IdentifierList '}' {
        $$ = $3;
        $$->expr_type = ASN_BASIC_BIT_STRING;
        $$->meta_type = AMT_TYPE;
    }
    | TOK_ExtValue_BIT_STRING '{' '}' {
		$$ = NEW_EXPR();
		checkmem($$);
        $$->expr_type = ASN_BASIC_BIT_STRING;
        $$->meta_type = AMT_TYPE;
    }
	;

BasicString:
	TOK_BMPString { $$ = ASN_STRING_BMPString; }
	| TOK_GeneralString {
		$$ = ASN_STRING_GeneralString;
		fprintf(stderr, "WARNING: GeneralString is not fully supported\n");
	}
	| TOK_GraphicString {
		$$ = ASN_STRING_GraphicString;
		fprintf(stderr, "WARNING: GraphicString is not fully supported\n");
	}
	| TOK_IA5String { $$ = ASN_STRING_IA5String; }
	| TOK_ISO646String { $$ = ASN_STRING_ISO646String; }
	| TOK_NumericString { $$ = ASN_STRING_NumericString; }
	| TOK_PrintableString { $$ = ASN_STRING_PrintableString; }
	| TOK_T61String {
		$$ = ASN_STRING_T61String;
		fprintf(stderr, "WARNING: T61String is not fully supported\n");
	}
	| TOK_TeletexString { $$ = ASN_STRING_TeletexString; }
	| TOK_UniversalString { $$ = ASN_STRING_UniversalString; }
	| TOK_UTF8String { $$ = ASN_STRING_UTF8String; }
	| TOK_VideotexString {
		$$ = ASN_STRING_VideotexString;
		fprintf(stderr, "WARNING: VideotexString is not fully supported\n");
	}
	| TOK_VisibleString { $$ = ASN_STRING_VisibleString; }
	| TOK_ObjectDescriptor { $$ = ASN_STRING_ObjectDescriptor; }
	;


/*
 * Data type constraints.
 */
UnionMark:		'|' | TOK_UNION;
IntersectionMark:	'^' | TOK_INTERSECTION;

/* empty | Constraint */
optConstraint:
	{ $$ = 0; }
	| Constraint;

/* empty | Constraint... */
optManyConstraints:
	{ $$ = 0; }
	| ManyConstraints;

/* empty | Constraint | SIZE(...) */
optSizeOrConstraint:
	{ $$ = 0; }
	| Constraint
	| SizeConstraint {
		CONSTRAINT_INSERT($$, ACT_CA_SET, $1, 0);
	}
	;

Constraint:
    '(' ConstraintSpec ')' {
		CONSTRAINT_INSERT($$, ACT_CA_SET, $2, 0);
    }
	/* X.680 49.6: a Constraint may end with an ExceptionSpec. */
	| '(' ConstraintSpec '!' ExceptionIdentification ')' {
		/* Where it may stand is checked with the assignment. */
		$2->_exception = 1;
		asn1p_value_free($2->exception);
		$2->exception = $4;
		CONSTRAINT_INSERT($$, ACT_CA_SET, $2, 0);
    }
    ;

ManyConstraints:
    Constraint
	| ManyConstraints Constraint {
        if($2->type == ACT_CA_SET && $2->el_count == 1) {
            CONSTRAINT_INSERT($$, ACT_CA_SET, $1, $2->elements[0]);
        } else {
            CONSTRAINT_INSERT($$, ACT_CA_SET, $1, $2);
        }
	}
	;

ConstraintSpec: SubtypeConstraint | GeneralConstraint;

SubtypeConstraint: ElementSetSpecs;

ElementSetSpecs:
	TOK_ThreeDots  {
		$$ = asn1p_constraint_new(yylineno, currentModule);
		$$->type = ACT_EL_EXT;
	}
   | ElementSetSpec
   | ElementSetSpec ',' TOK_ThreeDots {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT($$, ACT_CA_CSV, $1, ct);
   }
   | ElementSetSpec ',' TOK_ThreeDots ',' ElementSetSpec {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT($$, ACT_CA_CSV, $1, ct);
       ct = $$;
       CONSTRAINT_INSERT($$, ACT_CA_CSV, ct, $5);
   }
;

ElementSetSpec:
	Unions
	| TOK_ALL TOK_EXCEPT Elements {
		CONSTRAINT_INSERT($$, ACT_CA_AEX, $3, 0);
	}
	;

Unions:
	Intersections
	| Unions UnionMark Intersections {
		CONSTRAINT_INSERT($$, ACT_CA_UNI, $1, $3);
	}
	;

Intersections:
	IntersectionElements
	|  Intersections IntersectionMark IntersectionElements {
		CONSTRAINT_INSERT($$, ACT_CA_INT, $1, $3);
	}
	;


IntersectionElements:
	Elements
	| Elements TOK_EXCEPT Elements {
		CONSTRAINT_INSERT($$, ACT_CA_EXC, $1, $3);
	}
	;

Elements:
    SubtypeElements
    | '(' ElementSetSpec ')' {
        int ret;
        $$ = asn1p_constraint_new(yylineno, currentModule);
        checkmem($$);
        $$->type = ACT_CA_SET;
        ret = asn1p_constraint_insert($$, $2);
        checkmem(ret == 0);
    }
    ;

SubtypeElements:
	SingleValue {
		$$ = asn1p_constraint_new(yylineno, currentModule);
		checkmem($$);
		$$->type = ACT_EL_VALUE;
		$$->value = $1;
	}
	| ContainedSubtype {
		$$ = asn1p_constraint_new(yylineno, currentModule);
		checkmem($$);
		$$->type = ACT_EL_TYPE;
		$$->containedSubtype = $1;
	}
    | PermittedAlphabet /* FROM ... */
    | SizeConstraint    /* SIZE ... */
    /* | TypeConstraint is via ContainedSubtype */
	/*
	 * OpenTypeFieldVal ::= Type ":" Value (X.681 14.6). The references have
	 * an alternative of their own: ContainedSubtype begins with them too.
	 */
	| DefinedUntaggedType ':' TypedValue {
		$$ = open_type_value_element($1, $3);
		checkmem($$);
	}
	| OpenTypeValueType ':' TypedValue {
		$$ = open_type_value_element($1, $3);
		checkmem($$);
	}
	/*
	 * "obj.&Set" right after "{", where the scanner does not join it to
	 * one token (asn1p_lex_wrap.c, object_field_token()).
	 */
	| TOK_identifier '.' ComplexTypeReferenceAmpList {
		asn1p_expr_t *t = NEW_EXPR();
		checkmem(t);
		t->reference = named_field_ref($1, RLT_lowercase, $3);
		checkmem(t->reference);
		t->expr_type = A1TC_REFERENCE;
		t->meta_type = AMT_TYPEREF;
		$$ = asn1p_constraint_new(yylineno, currentModule);
		checkmem($$);
		$$->type = ACT_EL_TYPE;
		$$->containedSubtype = asn1p_value_fromtype(t);
		checkmem($$->containedSubtype);
		asn1p_expr_free(t);
	}
	| InnerTypeConstraints  /* WITH COMPONENT[S] ... */
	| PatternConstraint     /* PATTERN ... */
	| ValueRange
	/* X.680 51.10.1 PropertySettings */
	| TOK_SETTINGS TOK_cstring {
		$$ = asn1p_constraint_new(yylineno, currentModule);
		checkmem($$);
		$$->type = ACT_CT_SETTINGS;
		$$->value = asn1p_value_frombuf($2.buf, $2.len, 0);
		checkmem($$->value);
	}
	;

VSElementSetSpecs:
	TOK_ThreeDots  {
		$$ = asn1p_constraint_new(yylineno, currentModule);
		$$->type = ACT_EL_EXT;
	}
	| VSElementSetSpec
	| VSElementSetSpec ',' TOK_ThreeDots {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT($$, ACT_CA_CSV, $1, ct);
	}
	| VSElementSetSpec ',' TOK_ThreeDots ',' VSElementSetSpec {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT($$, ACT_CA_CSV, $1, ct);
		ct = $$;
		CONSTRAINT_INSERT($$, ACT_CA_CSV, ct, $5);
	}
	/* X.681 12.3: ObjectSetSpec ::= "..." "," AdditionalElementSetSpec */
	| TOK_ThreeDots ',' VSElementSetSpec {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT($$, ACT_CA_CSV, ct, $3);
	}
	;

VSElementSetSpec:
	VSUnions
	| TOK_ALL TOK_EXCEPT VSElements {
		CONSTRAINT_INSERT($$, ACT_CA_AEX, $3, 0);
	}
	;

VSUnions:
	VSIntersections
	| VSUnions UnionMark VSIntersections {
		CONSTRAINT_INSERT($$, ACT_CA_UNI, $1, $3);
	}
	;

VSIntersections:
	VSIntersectionElements
	| VSIntersections IntersectionMark VSIntersectionElements {
		CONSTRAINT_INSERT($$, ACT_CA_INT, $1, $3);
	}
	;

VSIntersectionElements:
	VSElements
	| VSElements TOK_EXCEPT VSElements {
		CONSTRAINT_INSERT($$, ACT_CA_EXC, $1, $3);
	}
	;

VSElements:
	VSSubtypeElements
	| '(' VSElementSetSpec ')' {
		int ret;
		$$ = asn1p_constraint_new(yylineno, currentModule);
		checkmem($$);
		$$->type = ACT_CA_SET;
		ret = asn1p_constraint_insert($$, $2);
		checkmem(ret == 0);
	}
	;

VSSubtypeElements:
	SubtypeElements
	| TOK_CONTAINING Value {
		asn1p_value_t *v = asn1p_value_fromint(0);
		checkmem(v);
		v->type = ATV_CONTAINING;
		v->value.v_value = $2;
		$$ = asn1p_constraint_new(yylineno, currentModule);
		checkmem($$);
		$$->type = ACT_EL_VALUE;
		$$->value = v;
	}
	;


PermittedAlphabet:
	TOK_FROM Constraint {
		CONSTRAINT_INSERT($$, ACT_CT_FROM, $2, 0);
	};

SizeConstraint:
	TOK_SIZE Constraint {
		CONSTRAINT_INSERT($$, ACT_CT_SIZE, $2, 0);
	};

PatternConstraint:
	TOK_PATTERN TOK_cstring {
		$$ = asn1p_constraint_new(yylineno, currentModule);
		$$->type = ACT_CT_PATTERN;
		$$->value = asn1p_value_frombuf($2.buf, $2.len, 0);
	}
	| TOK_PATTERN Identifier {
		asn1p_ref_t *ref;
		$$ = asn1p_constraint_new(yylineno, currentModule);
		$$->type = ACT_CT_PATTERN;
		ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component(ref, $2, RLT_lowercase);
		$$->value = asn1p_value_fromref(ref, 0);
		free($2);
	}
	;

ValueRange:
    LowerEndValue ConstraintRangeSpec UpperEndValue {
		$$ = asn1p_constraint_new(yylineno, currentModule);
		checkmem($$);
		$$->type = $2;
		$$->range_start = $1;
		$$->range_stop = $3;
    };

LowerEndValue:
    SingleValue
    | TOK_MIN {
		$$ = asn1p_value_fromint(-123);
		$$->type = ATV_MIN;
    };

UpperEndValue:
    SingleValue
    | TOK_MAX {
		$$ = asn1p_value_fromint(321);
		$$->type = ATV_MAX;
    };

SingleValue: NonContainingValue;

/* The value after ":": in an open type it may be an open type value again */
TypedValue:
	Value
	| DefinedUntaggedType ':' TypedValue {
		$$ = open_type_value($1, $3);
		checkmem($$);
	}
	| OpenTypeValueType ':' TypedValue {
		$$ = open_type_value($1, $3);
		checkmem($$);
	}
	;

/* The other types which may stand before ":" in an open type value */
OpenTypeValueType:
	BasicTypeIdNotNull optManyConstraints {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->expr_type = $1;
		$$->meta_type = AMT_TYPE;
		$$->constraints = $2;
	}
	| WrittenType
	| TOK_NULL {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->expr_type = ASN_BASIC_NULL;
		$$->meta_type = AMT_TYPE;
	}
	;

/*
 * The types which are not a name alone: they may stand before ":" and as the
 * type of a type constraint or contained subtype (X.680 51.3.1, 51.6.1).
 */
WrittenType:
	NamedBuiltinType optManyConstraints {
		$$ = $1;
		$$->constraints = $2;
	}
	| ConstructedType optManyConstraints {
		$$ = $1;
		/* After SEQUENCE OF they constrain the element, as elsewhere */
		if($$->expr_type == ASN_CONSTR_SEQUENCE_OF
		|| $$->expr_type == ASN_CONSTR_SET_OF) {
			ASSIGN_INNER_CONSTRAINTS(TQ_FIRST(&($$->members)), $2);
		} else if($$->constraints) {
			asn1p_constraint_free($2);
		} else {
			$$->constraints = $2;
		}
	}
	| Tag optTag UntaggedType {
		if(tag_around(&$2.tag, &$1)) YYABORT;
		$$ = $3;
		$$->tag = $2.tag;
		$$->jer_base64 = $2.base64;
		$$->jer_prefix = $2.jer;
	}
	;

BitStringValue:
	TOK_bstring {
		$$ = _convert_bitstring2binary($1, 'B');
		checkmem($$);
		free($1);
	}
	| TOK_hstring {
		$$ = _convert_bitstring2binary($1, 'H');
		checkmem($$);
		free($1);
	}
	;

ContainedSubtype:
    TOK_INCLUDES Type {
		$$ = asn1p_value_fromtype($2);
		checkmem($$);
		asn1p_expr_free($2);
    }
    /* Can't put Type here because of conflicts. Simplified subset */
    | DefinedUntaggedType {
		$$ = asn1p_value_fromtype($1);
		checkmem($$);
		asn1p_expr_free($1);
    }
    /* Includes is empty for a built-in type that is not NULL (X.680 51.3.1) */
    | BasicTypeIdNotNull optManyConstraints {
		asn1p_expr_t *t = NEW_EXPR();
		checkmem(t);
		t->expr_type = $1;
		t->meta_type = AMT_TYPE;
		t->constraints = $2;
		$$ = asn1p_value_fromtype(t);
		checkmem($$);
		asn1p_expr_free(t);
    }
    | WrittenType {
		$$ = asn1p_value_fromtype($1);
		checkmem($$);
		asn1p_expr_free($1);
    }
	;

/*
 * X.680 08/2015
 * #51.8.5
 */
InnerTypeConstraints:
	TOK_WITH TOK_COMPONENT SingleTypeConstraint {
		CONSTRAINT_INSERT($$, ACT_CT_WCOMP, $3, 0);
	}
	| TOK_WITH TOK_COMPONENTS MultipleTypeConstraints {
        assert($3->type == ACT_CA_CSV);
        $3->type = ACT_CT_WCOMPS;
        $$ = $3;
	}
	;
SingleTypeConstraint: Constraint;
MultipleTypeConstraints: FullSpecification | PartialSpecification;
FullSpecification: '{' TypeConstraints '}' { $$ = $2; };
PartialSpecification:
    '{' TOK_ThreeDots ',' TypeConstraints '}' {
        assert($4->type == ACT_CA_CSV);
		$$ = asn1p_constraint_new(yylineno, currentModule);
        $$->type = ACT_CA_CSV;
		asn1p_constraint_t *ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem($$);
		ct->type = ACT_EL_EXT;
        asn1p_constraint_insert($$, ct);
        for(unsigned i = 0; i < $4->el_count; i++) {
            asn1p_constraint_insert($$, $4->elements[i]);
        }
    };
TypeConstraints:
    NamedConstraint {
        $$ = asn1p_constraint_new(yylineno, currentModule);
        $$->type = ACT_CA_CSV;
        asn1p_constraint_insert($$, $1);
    }
    | TypeConstraints ',' NamedConstraint {
        $$ = $1;
        asn1p_constraint_insert($$, $3);
	}
	;
NamedConstraint:
	IdentifierAsValue optConstraint optPresenceConstraint {
        $$ = asn1p_constraint_new(yylineno, currentModule);
        checkmem($$);
        $$->type = ACT_EL_VALUE;
        $$->value = $1;
        if($2) asn1p_constraint_insert($$, $2);
        $$->presence = $3;
    }
    ;

/*
 * presence constraint for NamedConstraint
 */
optPresenceConstraint:
	{ $$ = ACPRES_DEFAULT; }
	| PresenceConstraint { $$ = $1; }
	;

PresenceConstraint:
	TOK_PRESENT {
		$$ = ACPRES_PRESENT;
	}
	| TOK_ABSENT {
		$$ = ACPRES_ABSENT;
	}
	| TOK_OPTIONAL {
		$$ = ACPRES_OPTIONAL;
	}
	;


/* X.682 */
GeneralConstraint:
	UserDefinedConstraint
	| TableConstraint
	| ContentsConstraint
	;

UserDefinedConstraint:
	TOK_CONSTRAINED TOK_BY '{'
		{ asn1p_lexer_hack_push_opaque_state(); } Opaque /* '}' */ {
		$$ = asn1p_constraint_new(yylineno, currentModule);
		checkmem($$);
		$$->type = ACT_CT_CTDBY;
		$$->value = asn1p_value_frombuf($5.buf, $5.len, 0);
		checkmem($$->value);
		$$->value->type = ATV_UNPARSED;
	}
	;

ContentsConstraint:
	TOK_CONTAINING Type {
		$$ = asn1p_constraint_new(yylineno, currentModule);
		checkmem($$);
		$$->type = ACT_CT_CTNG;
		$$->value = asn1p_value_fromtype($2);
		asn1p_expr_free($2);
		checkmem($$->value);
	}
	| TOK_ENCODED TOK_BY Value {
		$$ = asn1p_constraint_new(yylineno, currentModule);
		checkmem($$);
		$$->type = ACT_CT_CTNG;
		$$->encoding = $3;
	}
	| TOK_CONTAINING Type TOK_ENCODED TOK_BY Value {
		$$ = asn1p_constraint_new(yylineno, currentModule);
		checkmem($$);
		$$->type = ACT_CT_CTNG;
		$$->value = asn1p_value_fromtype($2);
		asn1p_expr_free($2);
		checkmem($$->value);
		$$->encoding = $5;
	}
	;

ConstraintRangeSpec:
	TOK_TwoDots		{ $$ = ACT_EL_RANGE; }
	| TOK_TwoDots '<'	{ $$ = ACT_EL_RLRANGE; }
	| '<' TOK_TwoDots	{ $$ = ACT_EL_LLRANGE; }
	| '<' TOK_TwoDots '<'	{ $$ = ACT_EL_ULRANGE; }
	;
TableConstraint:
	SimpleTableConstraint {
		$$ = $1;
	}
	| ComponentRelationConstraint {
		$$ = $1;
	}
	;

/*
 * "{ExtensionSet}"
 */
SimpleTableConstraint:
	'{' TypeRefName '}' {
		asn1p_ref_t *ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_constraint_t *ct;
		int ret;
		ret = asn1p_ref_add_component(ref, $2, 0);
		checkmem(ret == 0);
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem($$);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref(ref, 0);
		CONSTRAINT_INSERT($$, ACT_CA_CRC, ct, 0);
		free($2);
	}
	/* an object set of another module (X.682 10.3, X.680 13.20) */
	| '{' TypeRefName '.' TypeRefName '}' {
		asn1p_ref_t *ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_constraint_t *ct;
		int ret;
		ret = asn1p_ref_add_component(ref, $2, 0);
		checkmem(ret == 0);
		ret = asn1p_ref_add_component(ref, $4, 0);
		checkmem(ret == 0);
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem(ct);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref(ref, 0);
		CONSTRAINT_INSERT($$, ACT_CA_CRC, ct, 0);
		free($2);
		free($4);
	}
	;

ComponentRelationConstraint:
	SimpleTableConstraint '{' AtNotationList '}' {
		CONSTRAINT_INSERT($$, ACT_CA_CRC, $1, $3);
	}
	/*
	 * "{P{a}}{@id}": a parameterized object set is a DefinedObjectSet
	 * too (X.683 9.2, X.682 10.7). The scanner hands "{P{a}}" over as
	 * it does an object set expression (asn1p_lex_wrap.c).
	 */
	| UserDefinedConstraint '{' AtNotationList '}' {
		if(!parameterized_set_text($1)) {
			fprintf(stderr,
				"ASN.1 grammar error: a component relation "
				"constraint takes a defined object set, not "
				"an object set expression: "
				"ComponentRelationConstraint ::= \"{\" "
				"DefinedObjectSet \"}\" \"{\" AtNotation "
				"\",\" + \"}\" (X.682 10.3)\n");
			asn1p_constraint_free($1);
			asn1p_constraint_free($3);
			YYABORT;
		}
		{
			asn1p_constraint_t *ct;
			ct = asn1p_constraint_new(yylineno, currentModule);
			checkmem(ct);
			ct->type = ACT_CA_CRC;
			checkmem(!asn1p_constraint_insert(ct, $1));
			CONSTRAINT_INSERT($$, ACT_CA_CRC, ct, $3);
		}
	}
	;

AtNotationList:
	AtNotationElement {
		$$ = asn1p_constraint_new(yylineno, currentModule);
		checkmem($$);
		$$->type = ACT_EL_VALUE;
		$$->value = asn1p_value_fromref($1, 0);
	}
	| AtNotationList ',' AtNotationElement {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem(ct);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref($3, 0);
		CONSTRAINT_INSERT($$, ACT_CA_CSV, $1, ct);
	}
	;

/*
 * @blah
 */
AtNotationElement:
	'@' ComponentIdList {
		char *p = malloc(strlen($2) + 2);
		int ret;
		*p = '@';
		strcpy(p + 1, $2);
		$$ = asn1p_ref_new(yylineno, currentModule);
		ret = asn1p_ref_add_component($$, p, 0);
		checkmem(ret == 0);
		free(p);
		free($2);
	}
	| '@' '.' ComponentIdList {
		char *p = malloc(strlen($3) + 3);
		int ret;
		p[0] = '@';
		p[1] = '.';
		strcpy(p + 2, $3);
		$$ = asn1p_ref_new(yylineno, currentModule);
		ret = asn1p_ref_add_component($$, p, 0);
		checkmem(ret == 0);
		free(p);
		free($3);
	}
	;

/* identifier "." ... */
ComponentIdList:
	Identifier {
		$$ = $1;
	}
	| ComponentIdList '.' Identifier {
		int l1 = strlen($1);
		int l3 = strlen($3);
		$$ = malloc(l1 + 1 + l3 + 1);
		memcpy($$, $1, l1);
		$$[l1] = '.';
		memcpy($$ + l1 + 1, $3, l3);
		$$[l1 + 1 + l3] = '\0';
		free($1);
		free($3);
	}
	;



/*
 * MARKERS
 */

optMarker:
	{
		$$.flags = EM_NOMARK;
		$$.default_value = 0;
	}
	| Marker { $$ = $1; }
	;

Marker:
	TOK_OPTIONAL {
		$$.flags = EM_OPTIONAL | EM_INDIRECT;
		$$.default_value = 0;
	}
	| TOK_DEFAULT Value {
		$$.flags = EM_DEFAULT;
		$$.default_value = $2;
	}
	/*
	 * Type ":" Value, the value of an open type (X.681 14.6): read so
	 * that the fixer can say it is not supported as a DEFAULT.
	 */
	| TOK_DEFAULT DefinedUntaggedType ':' TypedValue {
		memset(&$$, 0, sizeof($$));
		$$.flags = EM_DEFAULT;
		$$.default_value = open_type_value($2, $4);
		checkmem($$.default_value);
	}
	| TOK_DEFAULT OpenTypeValueType ':' TypedValue {
		memset(&$$, 0, sizeof($$));
		$$.flags = EM_DEFAULT;
		$$.default_value = open_type_value($2, $4);
		checkmem($$.default_value);
	}
	| TOK_DEFAULT SelectionType ':' TypedValue {
		memset(&$$, 0, sizeof($$));
		$$.flags = EM_DEFAULT;
		$$.default_value = open_type_value($2, $4);
		checkmem($$.default_value);
	}
	;

IdentifierList:
    IdentifierElement {
		$$ = NEW_EXPR();
		checkmem($$);
		asn1p_expr_add($$, $1);
    }
    | IdentifierList ',' IdentifierElement {
		$$ = $1;
		asn1p_expr_add($$, $3);
    };

IdentifierElement:
    Identifier {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->expr_type = A1TC_UNIVERVAL;
		$$->meta_type = AMT_VALUE;
		$$->Identifier = $1;
    }

NamedNumberList:
	NamedNumber {
		$$ = NEW_EXPR();
		checkmem($$);
		asn1p_expr_add($$, $1);
	}
	| NamedNumberList ',' NamedNumber {
		$$ = $1;
		asn1p_expr_add($$, $3);
	}
	;

NamedNumber:
	Identifier '(' SignedNumber ')' {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->expr_type = A1TC_UNIVERVAL;
		$$->meta_type = AMT_VALUE;
		$$->Identifier = $1;
		$$->value = $3;
	}
	| Identifier '(' DefinedValue ')' {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->expr_type = A1TC_UNIVERVAL;
		$$->meta_type = AMT_VALUE;
		$$->Identifier = $1;
		$$->value = $3;
	};

NamedBitList:
	NamedBit {
		$$ = NEW_EXPR();
		checkmem($$);
		asn1p_expr_add($$, $1);
	}
	| NamedBitList ',' NamedBit {
		$$ = $1;
		asn1p_expr_add($$, $3);
	}
	;

NamedBit:
	Identifier '(' TOK_number ')' {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->expr_type = A1TC_UNIVERVAL;
		$$->meta_type = AMT_VALUE;
		$$->Identifier = $1;
		$$->value = asn1p_value_fromint($3);
	}
	| Identifier '(' DefinedValue ')' {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->expr_type = A1TC_UNIVERVAL;
		$$->meta_type = AMT_VALUE;
		$$->Identifier = $1;
		$$->value = $3;
	};

Enumerations:
    UniverationList {
		$$ = $1;
        asn1p_expr_t *first_memb = TQ_FIRST(&($$->members));
        if(first_memb) {
            if(first_memb->expr_type == A1TC_EXTENSIBLE) {
                return asn1p_report(
                    "The ENUMERATION cannot start with extension (...).");
            }
        } else {
            return asn1p_report(
                "The ENUMERATION list cannot be empty.");
        }
    }

UniverationList:
	UniverationElement {
		$$ = NEW_EXPR();
		checkmem($$);
		asn1p_expr_add($$, $1);
	}
	| UniverationList ',' UniverationElement {
		$$ = $1;
		asn1p_expr_add($$, $3);
	}
	;

UniverationElement:
	Identifier {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->expr_type = A1TC_UNIVERVAL;
		$$->meta_type = AMT_VALUE;
		$$->Identifier = $1;
	}
	| Identifier '(' SignedNumber ')' {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->expr_type = A1TC_UNIVERVAL;
		$$->meta_type = AMT_VALUE;
		$$->Identifier = $1;
		$$->value = $3;
	}
	| Identifier '(' DefinedValue ')' {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->expr_type = A1TC_UNIVERVAL;
		$$->meta_type = AMT_VALUE;
		$$->Identifier = $1;
		$$->value = $3;
	}
	| SignedNumber {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->expr_type = A1TC_UNIVERVAL;
		$$->meta_type = AMT_VALUE;
		$$->value = $1;
	}
	| TOK_ThreeDots {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = strdup("...");
		checkmem($$->Identifier);
		$$->expr_type = A1TC_EXTENSIBLE;
		$$->meta_type = AMT_VALUE;
	}
	/* X.680 20.1: "..." ExceptionSpec. It adds nothing (53.3). */
	| TOK_ThreeDots '!' ExceptionIdentification {
		$$ = NEW_EXPR();
		checkmem($$);
		$$->Identifier = strdup("...");
		checkmem($$->Identifier);
		$$->expr_type = A1TC_EXTENSIBLE;
		$$->meta_type = AMT_VALUE;
		$$->exception = $3;
	}
	;

SignedNumber:
	TOK_number {
		$$ = asn1p_value_fromint($1);
		checkmem($$);
	}
	| TOK_number_negative {
		$$ = asn1p_value_fromint($1);
		checkmem($$);
	}
	;

RealValue:
	TOK_realnumber {
		$$ = asn1p_value_fromdouble($1);
		checkmem($$);
	}
	;

/*
 * SEQUENCE definition.
 * === EXAMPLE ===
 * Struct1 ::= SEQUENCE {
 * 	memb1 Struct2,
 * 	memb2 SEQUENCE OF {
 * 		memb2-1 Struct 3
 * 	}
 * }
 * === EOF ===
 */



/*
 * SET definition.
 * === EXAMPLE ===
 * Person ::= SET {
 * 	name [0] PrintableString (SIZE(1..20)),
 * 	country [1] PrintableString (SIZE(1..20)) DEFAULT default-country,
 * }
 * === EOF ===
 */

optTag:
    { memset(&$$, 0, sizeof($$)); }
    | Tag optTag {
        $$ = $2;
        if(tag_around(&$$.tag, &$1)) YYABORT;
    }
    | TOK_jer_base64 optTag {
        currentModule->has_jer_prefix = 1;
        $$ = $2;
        $$.base64 = $1;
    }
    | TOK_jer_instruction optTag {
        currentModule->has_jer_prefix = 1;
        $$ = $2;
        asn1p_jer_set(&$$.jer, $1);
    }
    ;

Tag:
	TagTypeValue TagPlicit {
		$$ = $1;
		$$.tag_mode = $2.tag_mode;
	}
	;

TagTypeValue:
	'[' TagClass TOK_number ']' {
		memset(&$$, 0, sizeof($$));
		$$.tag_class = $2.tag_class;
		$$.tag_value = $3;
	}
	/* ClassNumber ::= number | DefinedValue (X.680 31.2.1) */
	| '[' TagClass DefinedValue ']' {
		memset(&$$, 0, sizeof($$));
		$$.tag_class = $2.tag_class;
		$$.number_ref = $3;
	};

TagClass:
	{ $$.tag_class = TC_CONTEXT_SPECIFIC; }
	| TOK_UNIVERSAL { $$.tag_class = TC_UNIVERSAL; }
	| TOK_APPLICATION { $$.tag_class = TC_APPLICATION; }
	| TOK_PRIVATE { $$.tag_class = TC_PRIVATE; }
	;

TagPlicit:
	{ $$.tag_mode = TM_DEFAULT; }
	| TOK_IMPLICIT { $$.tag_mode = TM_IMPLICIT; }
	| TOK_EXPLICIT { $$.tag_mode = TM_EXPLICIT; }
	;

TypeRefName:
	TOK_typereference {
		checkmem($1);
		$$ = $1;
	}
	| TOK_capitalreference {
		checkmem($1);
		$$ = $1;
	}
	;


optIdentifier:
	{ $$ = 0; }
	| Identifier {
		$$ = $1;
	}
	;

Identifier:
	TOK_identifier {
		checkmem($1);
		$$ = $1;
	}
	;

IdentifierAsReference:
    Identifier {
		$$ = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component($$, $1, RLT_lowercase);
		free($1);
    };

IdentifierAsValue:
    IdentifierAsReference {
		$$ = asn1p_value_fromref($1, 0);
    };

%%


/* M.p{ actuals }: takes over mod, name and the list */
static asn1p_value_t *
external_pvalue(int line, asn1p_module_t *module, char *mod, char *name,
		asn1p_expr_t *actuals) {
	asn1p_ref_t *ref = asn1p_ref_new(line, module);
	asn1p_value_t *v;
	if(!ref || asn1p_ref_add_component(ref, mod, RLT_UNKNOWN)
	   || asn1p_ref_add_component(ref, name, RLT_lowercase))
		return NULL;
	v = asn1p_value_fromref(ref, 0);
	if(!v) return NULL;
	v->pspecs = actuals;
	free(mod);
	free(name);
	return v;
}

/* Appends the field names to ref and frees them. */
static int
append_fields(asn1p_ref_t *ref, asn1p_ref_t *fields) {
	size_t i;
	for(i = 0; i < fields->comp_count; i++)
		if(asn1p_ref_add_component(ref, fields->components[i].name,
				fields->components[i].lex_type))
			return -1;
	asn1p_ref_free(fields);
	return 0;
}

/*
 * The type "name{actuals}.&field": base is the reference of the name ("PS",
 * "PC", "M.PS"), or NULL when fields has the name already.  A class of
 * another module goes to via_module, as in "M.CL.&f".
 */
static asn1p_expr_t *
field_of_actuals(asn1p_ref_t *base, asn1p_ref_t *fields,
		asn1p_expr_t *actuals) {
	asn1p_expr_t *expr = NEW_EXPR();
	if(!expr) return NULL;
	if(base) {
		if(base->comp_count == 2
		   && !strpbrk(base->components[1].name,
				"abcdefghijklmnopqrstuvwxyz")) {
			base->via_module = strdup(base->components[0].name);
			if(!base->via_module) return NULL;
			free(base->components[0].name);
			base->components[0] = base->components[1];
			base->components[0].lex_type = RLT_CAPITALS;
			base->comp_count = 1;
		}
		if(append_fields(base, fields)) return NULL;
		fields = base;
	}
	expr->reference = fields;
	expr->rhs_pspecs = actuals;
	expr->expr_type = A1TC_REFERENCE;
	expr->meta_type = AMT_TYPEREF;
	return expr;
}

/*
 * M.CL.&f1.&f2: the reference CL.&f1.&f2 of the class of the module M.
 * Takes over mod, cls and fields.
 */
static asn1p_ref_t *
qualified_class_field(char *mod, char *cls, asn1p_ref_t *ref) {
	int ret;
	struct asn1p_ref_component_s tmp_comp;
	ret = asn1p_ref_add_component(ref, cls, RLT_CAPITALS);
	if(ret) return NULL;
	/* Move the last element in front, as ComplexTypeReference does */
	tmp_comp = ref->components[ref->comp_count-1];
	memmove(&ref->components[1], &ref->components[0],
		sizeof(ref->components[0]) * (ref->comp_count - 1));
	ref->components[0] = tmp_comp;
	ref->via_module = mod;
	free(cls);
	return ref;
}

/*
 * The reference "name.&field...": name is put in front of the fields.
 * Takes over name and fields.
 */
static asn1p_ref_t *
named_field_ref(char *name, enum asn1p_ref_lex_type_e lex, asn1p_ref_t *ref) {
	struct asn1p_ref_component_s tmp_comp;
	if(!ref || asn1p_ref_add_component(ref, name, lex)) return NULL;
	tmp_comp = ref->components[ref->comp_count-1];
	memmove(&ref->components[1], &ref->components[0],
		sizeof(ref->components[0]) * (ref->comp_count - 1));
	ref->components[0] = tmp_comp;
	free(name);
	return ref;
}

/*
 * Convert Xstring ('0101'B or '5'H) to the binary vector.
 */
/* Type ":" Value (X.681 14.6) */
static asn1p_value_t *
open_type_value(asn1p_expr_t *type, asn1p_value_t *value) {
	asn1p_value_t *v = asn1p_value_fromint(0);

	if(!v) return NULL;
	v->type = ATV_OPEN_TYPE;
	memset(&v->value, 0, sizeof(v->value));
	v->value.open_type.type = asn1p_value_fromtype(type);
	v->value.open_type.value = value;
	asn1p_expr_free(type);
	return v->value.open_type.type ? v : NULL;
}

/* The same as an actual parameter */
static asn1p_expr_t *
open_type_actual(asn1p_expr_t *type, asn1p_value_t *value) {
	asn1p_expr_t *e = NEW_EXPR();

	if(!e) return NULL;
	e->Identifier = strdup("?");
	e->expr_type = A1TC_REFERENCE;
	e->meta_type = AMT_VALUE;
	e->value = open_type_value(type, value);
	return e->value ? e : NULL;
}

/* The same as a single value of a constraint */
static asn1p_constraint_t *
open_type_value_element(asn1p_expr_t *type, asn1p_value_t *value) {
	asn1p_constraint_t *ct = asn1p_constraint_new(yylineno, currentModule);

	if(!ct) return NULL;
	ct->type = ACT_EL_VALUE;
	ct->value = open_type_value(type, value);
	return ct->value ? ct : NULL;
}

static asn1p_value_t *
_convert_bitstring2binary(char *str, int base) {
	asn1p_value_t *val;
	int slen;
	int memlen;
	int baselen;
	int bits;
	uint8_t *binary_vector;
	uint8_t *bv_ptr;
	uint8_t cur_val;

	assert(str);
	assert(str[0] == '\'');

	switch(base) {
	case 'B':
		baselen = 1;
		break;
	case 'H':
		baselen = 4;
		break;
	default:
		assert(base == 'B' || base == 'H');
		errno = EINVAL;
		return NULL;
	}

	slen = strlen(str);
	assert(str[slen - 1] == base);
	assert(str[slen - 2] == '\'');

	memlen = slen / (8 / baselen);	/* Conservative estimate */

	bv_ptr = binary_vector = malloc(memlen + 1);
	if(bv_ptr == NULL)
		/* ENOMEM */
		return NULL;

	cur_val = 0;
	bits = 0;
	while(*(++str) != '\'') {
		switch(baselen) {
		case 1:
			switch(*str) {
			case '1':
				cur_val |= 1 << (7 - (bits % 8));
			case '0':
				break;
			default:
				assert(!"_y UNREACH1");
			case ' ': case '\t': case '\r': case '\v': case '\f': case '\n':
				continue;
			}
			break;
		case 4:
			switch(*str) {
			case '0': case '1': case '2': case '3': case '4':
			case '5': case '6': case '7': case '8': case '9':
				cur_val |= (*str - '0') << (4 - (bits % 8));
				break;
			case 'A': case 'B': case 'C':
			case 'D': case 'E': case 'F':
				cur_val |= ((*str - 'A') + 10)
					<< (4 - (bits % 8));
				break;
			default:
				assert(!"_y UNREACH2");
			case ' ': case '\t': case '\r': case '\v': case '\f': case '\n':
				continue;
			}
			break;
		}

		bits += baselen;
		if((bits % 8) == 0) {
			*bv_ptr++ = cur_val;
			cur_val = 0;
		}
	}

	*bv_ptr = cur_val;
	assert((bv_ptr - binary_vector) <= memlen);

	val = asn1p_value_frombits(binary_vector, bits, 0);
	if(val == NULL) {
		free(binary_vector);
	}

	return val;
}

/*
 * For unnamed types (used in old X.208 compliant modules)
 * generate some sort of interim names, to not to force human being to fix
 * the specification's compliance to modern ASN.1 standards.
 */
/* An unnamed selection type keeps the identifier selected (X.680 30.4) */
/* "a < b < T" is kept as "a b"; takes over the name */
static char *
_add_selection(asn1p_expr_t *expr, char *name) {
	if(expr->selection) {
		size_t n = strlen(name) + strlen(expr->selection) + 2;
		char *both = malloc(n);
		if(both)
			snprintf(both, n, "%s %s", name, expr->selection);
		free(name);
		free(expr->selection);
		expr->selection = both;
	} else {
		expr->selection = name;
	}
	return expr->selection;
}

static void
_name_selection(asn1p_expr_t *expr) {
	assert(expr->Identifier == 0);
	expr->Identifier = strdup(expr->selection);
	if(expr->Identifier)
		expr->Identifier[strcspn(expr->Identifier, " ")] = '\0';
}

static void
_fixup_anonymous_identifier(asn1p_expr_t *expr) {
	char *p;
	assert(expr->Identifier == 0);

	/*
	 * Try to figure out the type name
	 * without going too much into details
	 */
	expr->Identifier = ASN_EXPR_TYPE2STR(expr->expr_type);
	if(expr->reference && expr->reference->comp_count > 0)
		expr->Identifier = expr->reference->components[0].name;

	fprintf(stderr,
		"WARNING: Line %d: expected lower-case member identifier, "
		"found an unnamed %s.\n"
		"WARNING: Obsolete X.208 syntax detected, "
		"please give the member a name.\n",
		yylineno, expr->Identifier ? expr->Identifier : "type");

	if(!expr->Identifier)
		expr->Identifier = "unnamed";
	expr->Identifier = strdup(expr->Identifier);
	assert(expr->Identifier);
	/* Make a lowercase identifier from the type name */
	for(p = expr->Identifier; *p; p++) {
		switch(*p) {
		case 'A' ... 'Z': *p += 32; break;
		case ' ': *p = '_'; break;
		case '-': *p = '_'; break;
		}
	}
	fprintf(stderr, "NOTE: Assigning temporary identifier \"%s\". "
			"Name clash may occur later.\n",
		expr->Identifier);
}

/* The last member of a list, or NULL, without a walk through it */
static const asn1p_expr_t *
last_member(const asn1p_expr_t *list) {
	if(!TQ_FIRST(&(list->members))) return NULL;
	/* tq_tail is the address of the tq_next of the last one */
	return (const asn1p_expr_t *)((const char *)list->members.tq_tail
		- offsetof(asn1p_expr_t, next.tq_next));
}

/*
 * A component or alternative is about to be added to `list`, a [[ ]] group
 * with the version number `number`, or (-1) without one. The number is at
 * least two and greater than the one before, and the additions of a list
 * that uses numbers are all numbered groups (X.680 25.16). All members were
 * checked when they were added, so that the last one tells it for all; do not
 * walk the list here, it may have 100000 members.
 */
static int
check_version_number(const asn1p_expr_t *list, asn1c_integer_t number) {
	const asn1p_expr_t *last = last_member(list);
	const char *error = NULL;

	if(list->ext_markers != 1) {
		if(number >= 0)
			error = "a version number outside the extension "
				"additions";
	} else if(number >= 0 && number < 2) {
		error = "a version number is less than 2";
	} else if(!last || last->expr_type == A1TC_EXTENSIBLE) {
		/* the first of the extension additions */
	} else if(number < 0) {
		if(last->ext_version > 0)
			error = "an extension addition without a version number "
				"follows one with a version number";
	} else if(last->ext_version <= 0) {
		error = "a version number follows an extension addition "
			"without one";
	} else if(last->ext_version >= number) {
		error = "the version number is not greater than the one "
			"before";
	}
	if(!error) return 0;
	fprintf(stderr, "ERROR: %s at line %d (X.680 25.16)\n", error,
		asn1p_lineno);
	return -1;
}

static int
yyerror(void **param, const char *msg) {
	extern char *asn1p_text;
	(void)param;
	if(asn1p_quiet) return -1;
	/*
	 * The words of the time types are reserved (X.680 12.38): a
	 * module written before, which defines a type of that name, is
	 * told why it does not parse.
	 */
	if(asn1p_text && (!strcmp(asn1p_text, "TIME")
	   || !strcmp(asn1p_text, "DATE")
	   || !strcmp(asn1p_text, "TIME-OF-DAY")
	   || !strcmp(asn1p_text, "DATE-TIME")
	   || !strcmp(asn1p_text, "DURATION")
	   || !strcmp(asn1p_text, "SETTINGS"))) {
		fprintf(stderr,
			"%s is a reserved word (X.680 12.38) and cannot be the "
			"name of a type, class, module or other reference "
			"(X.680 12.2.2)\n", asn1p_text);
	}
	return asn1p_report(msg);
}

/* The words which X.681 10.6 bars from the "Literal"s of a defined syntax */
static int
wsyntx_reserved_word(const char *word) {
	static const char *const reserved[] = {
		"ABSTRACT-SYNTAX", "BIT", "BOOLEAN", "CHARACTER", "CHOICE",
		"CONTAINING", "DATE", "DATE-TIME", "DURATION", "EMBEDDED",
		"END", "ENUMERATED", "EXTERNAL", "FALSE", "INSTANCE",
		"INTEGER", "MINUS-INFINITY", "NOT-A-NUMBER", "NULL",
		"OBJECT", "OCTET", "OID-IRI", "PLUS-INFINITY", "REAL",
		"RELATIVE-OID", "RELATIVE-OID-IRI", "SEQUENCE", "SET",
		"TIME", "TIME-OF-DAY", "TRUE", "TYPE-IDENTIFIER"
	};
	size_t i;
	for(i = 0; i < sizeof(reserved) / sizeof(reserved[0]); i++)
		if(strcmp(word, reserved[i]) == 0) return 1;
	return 0;
}

static int
asn1p_report(const char *msg) {
	extern char *asn1p_text;
	const char *text = asn1p_text;
	int line = yylineno;
	/* the scanner may be one token past the one in error */
	const char *peeked = asn1p_lex_wrap_peeked(&line);
	if(asn1p_quiet) return -1;
	if(peeked) text = peeked;
	fprintf(stderr,
		"ASN.1 grammar parse error "
		"near %s:%d (token \"%s\"): %s\n",
		ASN_FILENAME, line, text, msg);
	return -1;
}

/*
 * The reference of "obj.&object.&Type" (X.681 15.1), "M.obj.&Type" with
 * modname: the object, then the field names. text and modname are freed.
 */
static asn1p_ref_t *
object_field_ref(int line, asn1p_module_t *module, char *modname,
		char *text) {
	asn1p_ref_t *ref = asn1p_ref_new(line, module);
	const char *p = text;
	int first = 1;
	int ret = 0;

	if(!ref) goto done;
	if(modname)
		ret = asn1p_ref_add_component(ref, modname, RLT_UNKNOWN);
	while(!ret && *p) {
		size_t len = strcspn(p, ". \t\r\v\f\n");
		if(len) {
			char *name = strndup(p, len);
			ret = !name || asn1p_ref_add_component(ref, name,
				first ? RLT_lowercase
				: isupper((unsigned char)name[1])
					? RLT_AmpUppercase : RLT_Amplowercase);
			free(name);
			first = 0;
			p += len;
		} else {
			p++;
		}
	}
	if(ret) {
		asn1p_ref_free(ref);
		ref = NULL;
	}
done:
	free(modname);
	free(text);
	return ref;
}

/*
 * X.680 49.6: without an extension marker, an ExceptionSpec of a
 * constraint is allowed only if the ConstraintSpec has a DummyReference
 * (X.683 8.3) or is a UserDefinedConstraint (X.682 9).
 */
#define	FIND_DUMMY	0	/* a DummyReference */
#define	FIND_EXTENSION	1	/* an extension marker */
#define	FIND_WRONG	2	/* an ExceptionSpec which is not allowed */

static int find_in_expr(const asn1p_expr_t *, int,
	const asn1p_paramlist_t *, int *);
static int find_in_constraint(const asn1p_constraint_t *, int,
	const asn1p_paramlist_t *, int *);

static int
is_dummy(const char *name, size_t len, const asn1p_paramlist_t *params) {
	int i;

	for(i = 0; params && i < params->params_count; i++)
		if(strlen(params->params[i].argument) == len
		   && !memcmp(params->params[i].argument, name, len))
			return 1;
	return 0;
}

static int
find_in_ref(const asn1p_ref_t *ref, int what,
		const asn1p_paramlist_t *params) {
	return what == FIND_DUMMY && ref && ref->comp_count
		&& is_dummy(ref->components[0].name,
			strlen(ref->components[0].name), params);
}

static int
find_in_value(const asn1p_value_t *v, int what,
		const asn1p_paramlist_t *params, int *line) {
	const char *p, *end, *word;

	if(!v) return 0;
	switch(v->type) {
	case ATV_REFERENCED:
		return find_in_ref(v->value.reference, what, params)
			|| find_in_expr(v->pspecs, what, params, line);
	case ATV_TYPE:
		return find_in_expr(v->value.v_type, what, params, line);
	case ATV_VALUESET:
		return find_in_constraint(v->value.constraint,
			what, params, line);
	case ATV_CHOICE_IDENTIFIER:
		return find_in_value(v->value.choice_identifier.value,
			what, params, line);
	case ATV_CONTAINING:
		return find_in_value(v->value.v_value, what, params, line);
	case ATV_UNPARSED:
		/* "{ ... }" not read yet: look for the names in it. */
		if(what != FIND_DUMMY) return 0;
		p = (const char *)v->value.string.buf;
		end = p + v->value.string.size;
		while(p < end) {
			for(word = p; p < end
				&& (isalnum((unsigned char)*p) || *p == '-'); p++);
			if(p == word) p++;
			else if(is_dummy(word, p - word, params)) return 1;
		}
		return 0;
	default:
		return 0;
	}
}

static int
find_in_constraint(const asn1p_constraint_t *ct, int what,
		const asn1p_paramlist_t *params, int *line) {
	unsigned int i;

	if(!ct) return 0;
	/* The "..." of WITH COMPONENTS is not an extension marker. */
	if(what == FIND_EXTENSION && ct->type == ACT_CT_WCOMPS) return 0;
	if(what == FIND_EXTENSION && ct->type == ACT_EL_EXT) return 1;
	if(what == FIND_WRONG && ct->_exception
	   /* "{P{a}}" comes as a CONSTRAINED BY text: it is not one. */
	   && !(ct->type == ACT_CT_CTDBY && !parameterized_set_text(ct))
	   && !find_in_constraint(ct, FIND_EXTENSION, params, line)
	   && !find_in_constraint(ct, FIND_DUMMY, params, line)) {
		*line = ct->_lineno;
		return 1;
	}
	if(find_in_value(ct->containedSubtype, what, params, line)
	   || find_in_value(ct->value, what, params, line)
	   || find_in_value(ct->encoding, what, params, line)
	   || find_in_value(ct->range_start, what, params, line)
	   || find_in_value(ct->range_stop, what, params, line))
		return 1;
	for(i = 0; i < ct->el_count; i++)
		if(find_in_constraint(ct->elements[i], what, params, line))
			return 1;
	return 0;
}

static int
find_in_expr(const asn1p_expr_t *expr, int what,
		const asn1p_paramlist_t *params, int *line) {
	const asn1p_expr_t *memb;
	int i;

	if(!expr) return 0;
	if(find_in_ref(expr->reference, what, params)
	   || find_in_constraint(expr->constraints, what, params, line)
	   || find_in_value(expr->value, what, params, line)
	   || find_in_expr(expr->rhs_pspecs, what, params, line))
		return 1;
	for(i = 0; what == FIND_WRONG && expr->lhs_params
			&& i < expr->lhs_params->params_count; i++)
		if(find_in_expr(expr->lhs_params->params[i].governor_expr,
				what, params, line))
			return 1;
	TQ_FOR(memb, &expr->members, next)
		if(find_in_expr(memb, what, params, line))
			return 1;
	return 0;
}

static int
exception_specs_allowed(const asn1p_expr_t *assignment) {
	int line = 0;

	if(!find_in_expr(assignment, FIND_WRONG, assignment->lhs_params, &line))
		return 1;
	fprintf(stderr,
		"ASN.1 grammar error: an exception specification at line %d: "
		"a constraint may end with one only if it has an extension "
		"marker or a dummy reference, or is a CONSTRAINED BY "
		"(X.680 49.6)\n", line);
	return 0;
}

/*
 * Is this the hand-over of "{Name{...}}" or "{M.Name{...}}", one
 * parameterized object set and nothing else (asn1p_lex_wrap.c)?
 */
static int
parameterized_set_text(const asn1p_constraint_t *ct) {
	const char *p, *end;
	int depth = 0;

	if(!ct->value || !ct->value->value.string.buf
	   || ct->value->value.string.size <= 14
	   || strncmp((const char *)ct->value->value.string.buf + 1,
			" --OBJSET-- ", 12) != 0)
		return 0;
	p = (const char *)ct->value->value.string.buf + 13;
	end = (const char *)ct->value->value.string.buf
		+ ct->value->value.string.size - 1;	/* the last "}" */
	while(p < end && isspace((unsigned char)*p)) p++;
	if(p == end || !isupper((unsigned char)*p)) return 0;
	while(p < end && (isalnum((unsigned char)*p) || *p == '-' || *p == '.'
			|| isspace((unsigned char)*p)))
		p++;
	if(p == end || *p != '{') return 0;
	for(; p < end; p++) {
		if(*p == '"') {
			for(p++; p < end && *p != '"'; p++);
		} else if(*p == '{') {
			depth++;
		} else if(*p == '}' && !--depth) {
			break;
		}
	}
	if(p >= end) return 0;
	for(p++; p < end; p++)
		if(!isspace((unsigned char)*p)) return 0;
	return 1;
}

/*
 * Puts the tag "outer", written before "tag", around it. A tag before a tag
 * (X.680 31.2.1): the Type of the outer one is a tagged type, so it takes the
 * default of the module (31.2.7).
 */
static int
tag_around(struct asn1p_type_tag_s *tag, struct asn1p_type_tag_s *outer) {
	if(tag->tag_class != TC_NOCLASS && outer->tag_mode == TM_DEFAULT) {
		outer->tag_mode = (currentModule->module_flags
				& (MSF_IMPLICIT_TAGS | MSF_AUTOMATIC_TAGS))
			? TM_IMPLICIT : TM_EXPLICIT;
	}
	if(asn1p_tag_wrap(tag, outer)) {
		fprintf(stderr, "FATAL: %s:%d: more than %d tags on one type "
			"are not supported\n", ASN_FILENAME, yylineno,
			ASN1P_INNER_TAGS_MAX + 1);
		return -1;
	}
	return 0;
}
