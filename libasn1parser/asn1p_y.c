/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison implementation for Yacc-like parsers in C

   Copyright (C) 1984, 1989-1990, 2000-2015, 2018-2021 Free Software Foundation,
   Inc.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.

   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

/* C LALR(1) parser skeleton written by Richard Stallman, by
   simplifying the original so-called "semantic" parser.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Identify Bison output, and Bison version.  */
#define YYBISON 30802

/* Bison version string.  */
#define YYBISON_VERSION "3.8.2"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 0

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1


/* Substitute the variable and function names.  */
#define yyparse         asn1p_parse
#define yylex           asn1p_lex
#define yyerror         asn1p_error
#define yydebug         asn1p_debug
#define yynerrs         asn1p_nerrs
#define yylval          asn1p_lval
#define yychar          asn1p_char

/* First part of user prologue.  */
#line 1 "asn1p_y.y"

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

/*
 * This temporary variable is used to solve the shortcomings of 1-lookahead
 * parser.
 */
static struct AssignedIdentifier *saved_aid;

static asn1p_value_t *_convert_bitstring2binary(char *str, int base);
static int check_version_number(const asn1p_expr_t *list,
				asn1c_integer_t number);
static void _fixup_anonymous_identifier(asn1p_expr_t *expr);
static int wsyntx_reserved_word(const char *word);

static asn1p_module_t *currentModule;
static asn1p_ref_t *qualified_class_field(char *mod, char *cls, asn1p_ref_t *fields);
static asn1p_ref_t *named_field_ref(char *name, enum asn1p_ref_lex_type_e lex,
	asn1p_ref_t *fields);
static int parameterized_set_text(const asn1p_constraint_t *ct);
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


#line 237 "asn1p_y.c"

# ifndef YY_CAST
#  ifdef __cplusplus
#   define YY_CAST(Type, Val) static_cast<Type> (Val)
#   define YY_REINTERPRET_CAST(Type, Val) reinterpret_cast<Type> (Val)
#  else
#   define YY_CAST(Type, Val) ((Type) (Val))
#   define YY_REINTERPRET_CAST(Type, Val) ((Type) (Val))
#  endif
# endif
# ifndef YY_NULLPTR
#  if defined __cplusplus
#   if 201103L <= __cplusplus
#    define YY_NULLPTR nullptr
#   else
#    define YY_NULLPTR 0
#   endif
#  else
#   define YY_NULLPTR ((void*)0)
#  endif
# endif

#include "asn1p_y.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_TOK_PPEQ = 3,                   /* TOK_PPEQ  */
  YYSYMBOL_TOK_VBracketLeft = 4,           /* TOK_VBracketLeft  */
  YYSYMBOL_TOK_VBracketRight = 5,          /* TOK_VBracketRight  */
  YYSYMBOL_TOK_whitespace = 6,             /* TOK_whitespace  */
  YYSYMBOL_TOK_opaque = 7,                 /* TOK_opaque  */
  YYSYMBOL_TOK_bstring = 8,                /* TOK_bstring  */
  YYSYMBOL_TOK_cstring = 9,                /* TOK_cstring  */
  YYSYMBOL_TOK_hstring = 10,               /* TOK_hstring  */
  YYSYMBOL_TOK_identifier = 11,            /* "identifier"  */
  YYSYMBOL_TOK_typefromobject = 12,        /* TOK_typefromobject  */
  YYSYMBOL_TOK_valuefromobject = 13,       /* TOK_valuefromobject  */
  YYSYMBOL_TOK_number = 14,                /* "number"  */
  YYSYMBOL_TOK_number_negative = 15,       /* "negative number"  */
  YYSYMBOL_TOK_realnumber = 16,            /* TOK_realnumber  */
  YYSYMBOL_TOK_tuple = 17,                 /* TOK_tuple  */
  YYSYMBOL_TOK_quadruple = 18,             /* TOK_quadruple  */
  YYSYMBOL_TOK_typereference = 19,         /* TOK_typereference  */
  YYSYMBOL_TOK_capitalreference = 20,      /* TOK_capitalreference  */
  YYSYMBOL_TOK_typefieldreference = 21,    /* TOK_typefieldreference  */
  YYSYMBOL_TOK_valuefieldreference = 22,   /* TOK_valuefieldreference  */
  YYSYMBOL_TOK_Literal = 23,               /* TOK_Literal  */
  YYSYMBOL_TOK_ExtValue_BIT_STRING = 24,   /* TOK_ExtValue_BIT_STRING  */
  YYSYMBOL_TOK_ABSENT = 25,                /* TOK_ABSENT  */
  YYSYMBOL_TOK_ABSTRACT_SYNTAX = 26,       /* TOK_ABSTRACT_SYNTAX  */
  YYSYMBOL_TOK_ALL = 27,                   /* TOK_ALL  */
  YYSYMBOL_TOK_ANY = 28,                   /* TOK_ANY  */
  YYSYMBOL_TOK_APPLICATION = 29,           /* TOK_APPLICATION  */
  YYSYMBOL_TOK_AUTOMATIC = 30,             /* TOK_AUTOMATIC  */
  YYSYMBOL_TOK_BEGIN = 31,                 /* TOK_BEGIN  */
  YYSYMBOL_TOK_BIT = 32,                   /* TOK_BIT  */
  YYSYMBOL_TOK_BMPString = 33,             /* TOK_BMPString  */
  YYSYMBOL_TOK_BOOLEAN = 34,               /* TOK_BOOLEAN  */
  YYSYMBOL_TOK_BY = 35,                    /* TOK_BY  */
  YYSYMBOL_TOK_CHARACTER = 36,             /* TOK_CHARACTER  */
  YYSYMBOL_TOK_CHOICE = 37,                /* TOK_CHOICE  */
  YYSYMBOL_TOK_CLASS = 38,                 /* TOK_CLASS  */
  YYSYMBOL_TOK_COMPONENT = 39,             /* TOK_COMPONENT  */
  YYSYMBOL_TOK_COMPONENTS = 40,            /* TOK_COMPONENTS  */
  YYSYMBOL_TOK_CONSTRAINED = 41,           /* TOK_CONSTRAINED  */
  YYSYMBOL_TOK_CONTAINING = 42,            /* TOK_CONTAINING  */
  YYSYMBOL_TOK_DEFAULT = 43,               /* TOK_DEFAULT  */
  YYSYMBOL_TOK_DEFINITIONS = 44,           /* TOK_DEFINITIONS  */
  YYSYMBOL_TOK_DATE = 45,                  /* TOK_DATE  */
  YYSYMBOL_TOK_DATE_TIME = 46,             /* TOK_DATE_TIME  */
  YYSYMBOL_TOK_DURATION = 47,              /* TOK_DURATION  */
  YYSYMBOL_TOK_DEFINED = 48,               /* TOK_DEFINED  */
  YYSYMBOL_TOK_EMBEDDED = 49,              /* TOK_EMBEDDED  */
  YYSYMBOL_TOK_ENCODED = 50,               /* TOK_ENCODED  */
  YYSYMBOL_TOK_ENCODING_CONTROL = 51,      /* TOK_ENCODING_CONTROL  */
  YYSYMBOL_TOK_END = 52,                   /* TOK_END  */
  YYSYMBOL_TOK_ENUMERATED = 53,            /* TOK_ENUMERATED  */
  YYSYMBOL_TOK_EXPLICIT = 54,              /* TOK_EXPLICIT  */
  YYSYMBOL_TOK_EXPORTS = 55,               /* TOK_EXPORTS  */
  YYSYMBOL_TOK_EXTENSIBILITY = 56,         /* TOK_EXTENSIBILITY  */
  YYSYMBOL_TOK_EXTERNAL = 57,              /* TOK_EXTERNAL  */
  YYSYMBOL_TOK_FALSE = 58,                 /* TOK_FALSE  */
  YYSYMBOL_TOK_FROM = 59,                  /* TOK_FROM  */
  YYSYMBOL_TOK_GeneralizedTime = 60,       /* TOK_GeneralizedTime  */
  YYSYMBOL_TOK_GeneralString = 61,         /* TOK_GeneralString  */
  YYSYMBOL_TOK_GraphicString = 62,         /* TOK_GraphicString  */
  YYSYMBOL_TOK_IA5String = 63,             /* TOK_IA5String  */
  YYSYMBOL_TOK_IDENTIFIER = 64,            /* TOK_IDENTIFIER  */
  YYSYMBOL_TOK_IMPLICIT = 65,              /* TOK_IMPLICIT  */
  YYSYMBOL_TOK_IMPLIED = 66,               /* TOK_IMPLIED  */
  YYSYMBOL_TOK_IMPORTS = 67,               /* TOK_IMPORTS  */
  YYSYMBOL_TOK_INCLUDES = 68,              /* TOK_INCLUDES  */
  YYSYMBOL_TOK_INSTANCE = 69,              /* TOK_INSTANCE  */
  YYSYMBOL_TOK_INSTRUCTIONS = 70,          /* TOK_INSTRUCTIONS  */
  YYSYMBOL_TOK_INTEGER = 71,               /* TOK_INTEGER  */
  YYSYMBOL_TOK_ISO646String = 72,          /* TOK_ISO646String  */
  YYSYMBOL_TOK_MAX = 73,                   /* TOK_MAX  */
  YYSYMBOL_TOK_MIN = 74,                   /* TOK_MIN  */
  YYSYMBOL_TOK_MINUS_INFINITY = 75,        /* TOK_MINUS_INFINITY  */
  YYSYMBOL_TOK_NULL = 76,                  /* TOK_NULL  */
  YYSYMBOL_TOK_NumericString = 77,         /* TOK_NumericString  */
  YYSYMBOL_TOK_OBJECT = 78,                /* TOK_OBJECT  */
  YYSYMBOL_TOK_ObjectDescriptor = 79,      /* TOK_ObjectDescriptor  */
  YYSYMBOL_TOK_OCTET = 80,                 /* TOK_OCTET  */
  YYSYMBOL_TOK_OF = 81,                    /* TOK_OF  */
  YYSYMBOL_TOK_OPTIONAL = 82,              /* TOK_OPTIONAL  */
  YYSYMBOL_TOK_PATTERN = 83,               /* TOK_PATTERN  */
  YYSYMBOL_TOK_PDV = 84,                   /* TOK_PDV  */
  YYSYMBOL_TOK_PLUS_INFINITY = 85,         /* TOK_PLUS_INFINITY  */
  YYSYMBOL_TOK_PRESENT = 86,               /* TOK_PRESENT  */
  YYSYMBOL_TOK_PrintableString = 87,       /* TOK_PrintableString  */
  YYSYMBOL_TOK_PRIVATE = 88,               /* TOK_PRIVATE  */
  YYSYMBOL_TOK_REAL = 89,                  /* TOK_REAL  */
  YYSYMBOL_TOK_RELATIVE_OID = 90,          /* TOK_RELATIVE_OID  */
  YYSYMBOL_TOK_SEQUENCE = 91,              /* TOK_SEQUENCE  */
  YYSYMBOL_TOK_SET = 92,                   /* TOK_SET  */
  YYSYMBOL_TOK_SETTINGS = 93,              /* TOK_SETTINGS  */
  YYSYMBOL_TOK_SIZE = 94,                  /* TOK_SIZE  */
  YYSYMBOL_TOK_STRING = 95,                /* TOK_STRING  */
  YYSYMBOL_TOK_SYNTAX = 96,                /* TOK_SYNTAX  */
  YYSYMBOL_TOK_T61String = 97,             /* TOK_T61String  */
  YYSYMBOL_TOK_TAGS = 98,                  /* TOK_TAGS  */
  YYSYMBOL_TOK_TeletexString = 99,         /* TOK_TeletexString  */
  YYSYMBOL_TOK_TIME = 100,                 /* TOK_TIME  */
  YYSYMBOL_TOK_TIME_OF_DAY = 101,          /* TOK_TIME_OF_DAY  */
  YYSYMBOL_TOK_TRUE = 102,                 /* TOK_TRUE  */
  YYSYMBOL_TOK_TYPE_IDENTIFIER = 103,      /* TOK_TYPE_IDENTIFIER  */
  YYSYMBOL_TOK_UNIQUE = 104,               /* TOK_UNIQUE  */
  YYSYMBOL_TOK_UNIVERSAL = 105,            /* TOK_UNIVERSAL  */
  YYSYMBOL_TOK_UniversalString = 106,      /* TOK_UniversalString  */
  YYSYMBOL_TOK_UTCTime = 107,              /* TOK_UTCTime  */
  YYSYMBOL_TOK_UTF8String = 108,           /* TOK_UTF8String  */
  YYSYMBOL_TOK_VideotexString = 109,       /* TOK_VideotexString  */
  YYSYMBOL_TOK_VisibleString = 110,        /* TOK_VisibleString  */
  YYSYMBOL_TOK_WITH = 111,                 /* TOK_WITH  */
  YYSYMBOL_UTF8_BOM = 112,                 /* "UTF-8 byte order mark"  */
  YYSYMBOL_TOK_EXCEPT = 113,               /* TOK_EXCEPT  */
  YYSYMBOL_114_ = 114,                     /* '^'  */
  YYSYMBOL_TOK_INTERSECTION = 115,         /* TOK_INTERSECTION  */
  YYSYMBOL_116_ = 116,                     /* '|'  */
  YYSYMBOL_TOK_UNION = 117,                /* TOK_UNION  */
  YYSYMBOL_TOK_TwoDots = 118,              /* ".."  */
  YYSYMBOL_TOK_ThreeDots = 119,            /* "..."  */
  YYSYMBOL_TOK_jer_base64 = 120,           /* TOK_jer_base64  */
  YYSYMBOL_TOK_jer_instruction = 121,      /* TOK_jer_instruction  */
  YYSYMBOL_TOK_jer_control = 122,          /* TOK_jer_control  */
  YYSYMBOL_123_concrete_TypeDeclaration_ = 123, /* "concrete TypeDeclaration"  */
  YYSYMBOL_124_ = 124,                     /* '{'  */
  YYSYMBOL_125_ = 125,                     /* '}'  */
  YYSYMBOL_126_ = 126,                     /* '('  */
  YYSYMBOL_127_ = 127,                     /* ')'  */
  YYSYMBOL_128_ = 128,                     /* ';'  */
  YYSYMBOL_129_ = 129,                     /* ','  */
  YYSYMBOL_130_ = 130,                     /* ':'  */
  YYSYMBOL_131_ = 131,                     /* '.'  */
  YYSYMBOL_132_ = 132,                     /* '['  */
  YYSYMBOL_133_ = 133,                     /* ']'  */
  YYSYMBOL_134_ = 134,                     /* '!'  */
  YYSYMBOL_135_ = 135,                     /* '<'  */
  YYSYMBOL_136_ = 136,                     /* '@'  */
  YYSYMBOL_YYACCEPT = 137,                 /* $accept  */
  YYSYMBOL_ParsedGrammar = 138,            /* ParsedGrammar  */
  YYSYMBOL_ModuleList = 139,               /* ModuleList  */
  YYSYMBOL_ModuleDefinition = 140,         /* ModuleDefinition  */
  YYSYMBOL_141_1 = 141,                    /* $@1  */
  YYSYMBOL_optObjectIdentifier = 142,      /* optObjectIdentifier  */
  YYSYMBOL_ObjectIdentifier = 143,         /* ObjectIdentifier  */
  YYSYMBOL_ObjectIdentifierBody = 144,     /* ObjectIdentifierBody  */
  YYSYMBOL_ObjectIdentifierElement = 145,  /* ObjectIdentifierElement  */
  YYSYMBOL_optModuleDefinitionFlags = 146, /* optModuleDefinitionFlags  */
  YYSYMBOL_ModuleDefinitionFlags = 147,    /* ModuleDefinitionFlags  */
  YYSYMBOL_ModuleDefinitionFlag = 148,     /* ModuleDefinitionFlag  */
  YYSYMBOL_optModuleBody = 149,            /* optModuleBody  */
  YYSYMBOL_ModuleBody = 150,               /* ModuleBody  */
  YYSYMBOL_AssignmentList = 151,           /* AssignmentList  */
  YYSYMBOL_Assignment = 152,               /* Assignment  */
  YYSYMBOL_optImports = 153,               /* optImports  */
  YYSYMBOL_ImportsDefinition = 154,        /* ImportsDefinition  */
  YYSYMBOL_optImportsBundleSet = 155,      /* optImportsBundleSet  */
  YYSYMBOL_ImportsBundleSet = 156,         /* ImportsBundleSet  */
  YYSYMBOL_AssignedIdentifier = 157,       /* AssignedIdentifier  */
  YYSYMBOL_ImportsBundle = 158,            /* ImportsBundle  */
  YYSYMBOL_ImportsList = 159,              /* ImportsList  */
  YYSYMBOL_ImportsElement = 160,           /* ImportsElement  */
  YYSYMBOL_optExports = 161,               /* optExports  */
  YYSYMBOL_ExportsDefinition = 162,        /* ExportsDefinition  */
  YYSYMBOL_ExportsBody = 163,              /* ExportsBody  */
  YYSYMBOL_ExportsElement = 164,           /* ExportsElement  */
  YYSYMBOL_ValueSet = 165,                 /* ValueSet  */
  YYSYMBOL_ValueSetTypeAssignment = 166,   /* ValueSetTypeAssignment  */
  YYSYMBOL_DefinedType = 167,              /* DefinedType  */
  YYSYMBOL_DataTypeReference = 168,        /* DataTypeReference  */
  YYSYMBOL_ParameterArgumentList = 169,    /* ParameterArgumentList  */
  YYSYMBOL_ParameterArgumentName = 170,    /* ParameterArgumentName  */
  YYSYMBOL_ActualParameterList = 171,      /* ActualParameterList  */
  YYSYMBOL_ActualParameter = 172,          /* ActualParameter  */
  YYSYMBOL_173_2 = 173,                    /* $@2  */
  YYSYMBOL_optComponentTypeLists = 174,    /* optComponentTypeLists  */
  YYSYMBOL_ComponentTypeLists = 175,       /* ComponentTypeLists  */
  YYSYMBOL_optVersionNumber = 176,         /* optVersionNumber  */
  YYSYMBOL_ComponentType = 177,            /* ComponentType  */
  YYSYMBOL_AlternativeTypeLists = 178,     /* AlternativeTypeLists  */
  YYSYMBOL_AlternativeGroupTypes = 179,    /* AlternativeGroupTypes  */
  YYSYMBOL_AlternativeType = 180,          /* AlternativeType  */
  YYSYMBOL_ObjectClass = 181,              /* ObjectClass  */
  YYSYMBOL_optUNIQUE = 182,                /* optUNIQUE  */
  YYSYMBOL_FieldSpec = 183,                /* FieldSpec  */
  YYSYMBOL_ClassField = 184,               /* ClassField  */
  YYSYMBOL_ClassFieldTypeRef = 185,        /* ClassFieldTypeRef  */
  YYSYMBOL_ClassFieldTypeRef0 = 186,       /* ClassFieldTypeRef0  */
  YYSYMBOL_optWithSyntax = 187,            /* optWithSyntax  */
  YYSYMBOL_WithSyntax = 188,               /* WithSyntax  */
  YYSYMBOL_189_3 = 189,                    /* $@3  */
  YYSYMBOL_WithSyntaxList = 190,           /* WithSyntaxList  */
  YYSYMBOL_WithSyntaxToken = 191,          /* WithSyntaxToken  */
  YYSYMBOL_ExtensionAndException = 192,    /* ExtensionAndException  */
  YYSYMBOL_Type = 193,                     /* Type  */
  YYSYMBOL_TaggedType = 194,               /* TaggedType  */
  YYSYMBOL_DefinedUntaggedType = 195,      /* DefinedUntaggedType  */
  YYSYMBOL_UntaggedType = 196,             /* UntaggedType  */
  YYSYMBOL_MaybeIndirectTaggedType = 197,  /* MaybeIndirectTaggedType  */
  YYSYMBOL_NSTD_IndirectMarker = 198,      /* NSTD_IndirectMarker  */
  YYSYMBOL_MaybeIndirectTypeDeclaration = 199, /* MaybeIndirectTypeDeclaration  */
  YYSYMBOL_TypeDeclaration = 200,          /* TypeDeclaration  */
  YYSYMBOL_ConcreteTypeDeclaration = 201,  /* ConcreteTypeDeclaration  */
  YYSYMBOL_ComplexTypeReference = 202,     /* ComplexTypeReference  */
  YYSYMBOL_ComplexTypeReferenceAmpList = 203, /* ComplexTypeReferenceAmpList  */
  YYSYMBOL_ComplexTypeReferenceElement = 204, /* ComplexTypeReferenceElement  */
  YYSYMBOL_PrimitiveFieldReference = 205,  /* PrimitiveFieldReference  */
  YYSYMBOL_FieldName = 206,                /* FieldName  */
  YYSYMBOL_DefinedObjectClass = 207,       /* DefinedObjectClass  */
  YYSYMBOL_ValueAssignment = 208,          /* ValueAssignment  */
  YYSYMBOL_Value = 209,                    /* Value  */
  YYSYMBOL_NonContainingValue = 210,       /* NonContainingValue  */
  YYSYMBOL_211_4 = 211,                    /* $@4  */
  YYSYMBOL_SimpleValue = 212,              /* SimpleValue  */
  YYSYMBOL_DefinedValue = 213,             /* DefinedValue  */
  YYSYMBOL_RestrictedCharacterStringValue = 214, /* RestrictedCharacterStringValue  */
  YYSYMBOL_Opaque = 215,                   /* Opaque  */
  YYSYMBOL_OpaqueFirstToken = 216,         /* OpaqueFirstToken  */
  YYSYMBOL_BasicTypeId = 217,              /* BasicTypeId  */
  YYSYMBOL_BasicTypeIdNotNull = 218,       /* BasicTypeIdNotNull  */
  YYSYMBOL_BasicTypeId_UniverationCompatible = 219, /* BasicTypeId_UniverationCompatible  */
  YYSYMBOL_BuiltinType = 220,              /* BuiltinType  */
  YYSYMBOL_BasicString = 221,              /* BasicString  */
  YYSYMBOL_UnionMark = 222,                /* UnionMark  */
  YYSYMBOL_IntersectionMark = 223,         /* IntersectionMark  */
  YYSYMBOL_optConstraint = 224,            /* optConstraint  */
  YYSYMBOL_optManyConstraints = 225,       /* optManyConstraints  */
  YYSYMBOL_optSizeOrConstraint = 226,      /* optSizeOrConstraint  */
  YYSYMBOL_Constraint = 227,               /* Constraint  */
  YYSYMBOL_ManyConstraints = 228,          /* ManyConstraints  */
  YYSYMBOL_ConstraintSpec = 229,           /* ConstraintSpec  */
  YYSYMBOL_SubtypeConstraint = 230,        /* SubtypeConstraint  */
  YYSYMBOL_ElementSetSpecs = 231,          /* ElementSetSpecs  */
  YYSYMBOL_ElementSetSpec = 232,           /* ElementSetSpec  */
  YYSYMBOL_Unions = 233,                   /* Unions  */
  YYSYMBOL_Intersections = 234,            /* Intersections  */
  YYSYMBOL_IntersectionElements = 235,     /* IntersectionElements  */
  YYSYMBOL_Elements = 236,                 /* Elements  */
  YYSYMBOL_SubtypeElements = 237,          /* SubtypeElements  */
  YYSYMBOL_VSElementSetSpecs = 238,        /* VSElementSetSpecs  */
  YYSYMBOL_VSElementSetSpec = 239,         /* VSElementSetSpec  */
  YYSYMBOL_VSUnions = 240,                 /* VSUnions  */
  YYSYMBOL_VSIntersections = 241,          /* VSIntersections  */
  YYSYMBOL_VSIntersectionElements = 242,   /* VSIntersectionElements  */
  YYSYMBOL_VSElements = 243,               /* VSElements  */
  YYSYMBOL_VSSubtypeElements = 244,        /* VSSubtypeElements  */
  YYSYMBOL_PermittedAlphabet = 245,        /* PermittedAlphabet  */
  YYSYMBOL_SizeConstraint = 246,           /* SizeConstraint  */
  YYSYMBOL_PatternConstraint = 247,        /* PatternConstraint  */
  YYSYMBOL_ValueRange = 248,               /* ValueRange  */
  YYSYMBOL_LowerEndValue = 249,            /* LowerEndValue  */
  YYSYMBOL_UpperEndValue = 250,            /* UpperEndValue  */
  YYSYMBOL_SingleValue = 251,              /* SingleValue  */
  YYSYMBOL_BitStringValue = 252,           /* BitStringValue  */
  YYSYMBOL_ContainedSubtype = 253,         /* ContainedSubtype  */
  YYSYMBOL_InnerTypeConstraints = 254,     /* InnerTypeConstraints  */
  YYSYMBOL_SingleTypeConstraint = 255,     /* SingleTypeConstraint  */
  YYSYMBOL_MultipleTypeConstraints = 256,  /* MultipleTypeConstraints  */
  YYSYMBOL_FullSpecification = 257,        /* FullSpecification  */
  YYSYMBOL_PartialSpecification = 258,     /* PartialSpecification  */
  YYSYMBOL_TypeConstraints = 259,          /* TypeConstraints  */
  YYSYMBOL_NamedConstraint = 260,          /* NamedConstraint  */
  YYSYMBOL_optPresenceConstraint = 261,    /* optPresenceConstraint  */
  YYSYMBOL_PresenceConstraint = 262,       /* PresenceConstraint  */
  YYSYMBOL_GeneralConstraint = 263,        /* GeneralConstraint  */
  YYSYMBOL_UserDefinedConstraint = 264,    /* UserDefinedConstraint  */
  YYSYMBOL_265_5 = 265,                    /* $@5  */
  YYSYMBOL_ContentsConstraint = 266,       /* ContentsConstraint  */
  YYSYMBOL_ConstraintRangeSpec = 267,      /* ConstraintRangeSpec  */
  YYSYMBOL_TableConstraint = 268,          /* TableConstraint  */
  YYSYMBOL_SimpleTableConstraint = 269,    /* SimpleTableConstraint  */
  YYSYMBOL_ComponentRelationConstraint = 270, /* ComponentRelationConstraint  */
  YYSYMBOL_AtNotationList = 271,           /* AtNotationList  */
  YYSYMBOL_AtNotationElement = 272,        /* AtNotationElement  */
  YYSYMBOL_ComponentIdList = 273,          /* ComponentIdList  */
  YYSYMBOL_optMarker = 274,                /* optMarker  */
  YYSYMBOL_Marker = 275,                   /* Marker  */
  YYSYMBOL_IdentifierList = 276,           /* IdentifierList  */
  YYSYMBOL_IdentifierElement = 277,        /* IdentifierElement  */
  YYSYMBOL_NamedNumberList = 278,          /* NamedNumberList  */
  YYSYMBOL_NamedNumber = 279,              /* NamedNumber  */
  YYSYMBOL_NamedBitList = 280,             /* NamedBitList  */
  YYSYMBOL_NamedBit = 281,                 /* NamedBit  */
  YYSYMBOL_Enumerations = 282,             /* Enumerations  */
  YYSYMBOL_UniverationList = 283,          /* UniverationList  */
  YYSYMBOL_UniverationElement = 284,       /* UniverationElement  */
  YYSYMBOL_SignedNumber = 285,             /* SignedNumber  */
  YYSYMBOL_RealValue = 286,                /* RealValue  */
  YYSYMBOL_optTag = 287,                   /* optTag  */
  YYSYMBOL_optJerInstructions = 288,       /* optJerInstructions  */
  YYSYMBOL_TagBeforeTag = 289,             /* TagBeforeTag  */
  YYSYMBOL_Tag = 290,                      /* Tag  */
  YYSYMBOL_TagTypeValue = 291,             /* TagTypeValue  */
  YYSYMBOL_TagClass = 292,                 /* TagClass  */
  YYSYMBOL_TagPlicit = 293,                /* TagPlicit  */
  YYSYMBOL_TypeRefName = 294,              /* TypeRefName  */
  YYSYMBOL_optIdentifier = 295,            /* optIdentifier  */
  YYSYMBOL_Identifier = 296,               /* Identifier  */
  YYSYMBOL_IdentifierAsReference = 297,    /* IdentifierAsReference  */
  YYSYMBOL_IdentifierAsValue = 298         /* IdentifierAsValue  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;




#ifdef short
# undef short
#endif

/* On compilers that do not define __PTRDIFF_MAX__ etc., make sure
   <limits.h> and (if available) <stdint.h> are included
   so that the code can choose integer types of a good width.  */

#ifndef __PTRDIFF_MAX__
# include <limits.h> /* INFRINGES ON USER NAME SPACE */
# if defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stdint.h> /* INFRINGES ON USER NAME SPACE */
#  define YY_STDINT_H
# endif
#endif

/* Narrow types that promote to a signed type and that can represent a
   signed or unsigned integer of at least N bits.  In tables they can
   save space and decrease cache pressure.  Promoting to a signed type
   helps avoid bugs in integer arithmetic.  */

#ifdef __INT_LEAST8_MAX__
typedef __INT_LEAST8_TYPE__ yytype_int8;
#elif defined YY_STDINT_H
typedef int_least8_t yytype_int8;
#else
typedef signed char yytype_int8;
#endif

#ifdef __INT_LEAST16_MAX__
typedef __INT_LEAST16_TYPE__ yytype_int16;
#elif defined YY_STDINT_H
typedef int_least16_t yytype_int16;
#else
typedef short yytype_int16;
#endif

/* Work around bug in HP-UX 11.23, which defines these macros
   incorrectly for preprocessor constants.  This workaround can likely
   be removed in 2023, as HPE has promised support for HP-UX 11.23
   (aka HP-UX 11i v2) only through the end of 2022; see Table 2 of
   <https://h20195.www2.hpe.com/V2/getpdf.aspx/4AA4-7673ENW.pdf>.  */
#ifdef __hpux
# undef UINT_LEAST8_MAX
# undef UINT_LEAST16_MAX
# define UINT_LEAST8_MAX 255
# define UINT_LEAST16_MAX 65535
#endif

#if defined __UINT_LEAST8_MAX__ && __UINT_LEAST8_MAX__ <= __INT_MAX__
typedef __UINT_LEAST8_TYPE__ yytype_uint8;
#elif (!defined __UINT_LEAST8_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST8_MAX <= INT_MAX)
typedef uint_least8_t yytype_uint8;
#elif !defined __UINT_LEAST8_MAX__ && UCHAR_MAX <= INT_MAX
typedef unsigned char yytype_uint8;
#else
typedef short yytype_uint8;
#endif

#if defined __UINT_LEAST16_MAX__ && __UINT_LEAST16_MAX__ <= __INT_MAX__
typedef __UINT_LEAST16_TYPE__ yytype_uint16;
#elif (!defined __UINT_LEAST16_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST16_MAX <= INT_MAX)
typedef uint_least16_t yytype_uint16;
#elif !defined __UINT_LEAST16_MAX__ && USHRT_MAX <= INT_MAX
typedef unsigned short yytype_uint16;
#else
typedef int yytype_uint16;
#endif

#ifndef YYPTRDIFF_T
# if defined __PTRDIFF_TYPE__ && defined __PTRDIFF_MAX__
#  define YYPTRDIFF_T __PTRDIFF_TYPE__
#  define YYPTRDIFF_MAXIMUM __PTRDIFF_MAX__
# elif defined PTRDIFF_MAX
#  ifndef ptrdiff_t
#   include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  endif
#  define YYPTRDIFF_T ptrdiff_t
#  define YYPTRDIFF_MAXIMUM PTRDIFF_MAX
# else
#  define YYPTRDIFF_T long
#  define YYPTRDIFF_MAXIMUM LONG_MAX
# endif
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned
# endif
#endif

#define YYSIZE_MAXIMUM                                  \
  YY_CAST (YYPTRDIFF_T,                                 \
           (YYPTRDIFF_MAXIMUM < YY_CAST (YYSIZE_T, -1)  \
            ? YYPTRDIFF_MAXIMUM                         \
            : YY_CAST (YYSIZE_T, -1)))

#define YYSIZEOF(X) YY_CAST (YYPTRDIFF_T, sizeof (X))


/* Stored state numbers (used for stacks). */
typedef yytype_int16 yy_state_t;

/* State numbers in computations.  */
typedef int yy_state_fast_t;

#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(Msgid) dgettext ("bison-runtime", Msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(Msgid) Msgid
# endif
#endif


#ifndef YY_ATTRIBUTE_PURE
# if defined __GNUC__ && 2 < __GNUC__ + (96 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_PURE __attribute__ ((__pure__))
# else
#  define YY_ATTRIBUTE_PURE
# endif
#endif

#ifndef YY_ATTRIBUTE_UNUSED
# if defined __GNUC__ && 2 < __GNUC__ + (7 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_UNUSED __attribute__ ((__unused__))
# else
#  define YY_ATTRIBUTE_UNUSED
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YY_USE(E) ((void) (E))
#else
# define YY_USE(E) /* empty */
#endif

/* Suppress an incorrect diagnostic about yylval being uninitialized.  */
#if defined __GNUC__ && ! defined __ICC && 406 <= __GNUC__ * 100 + __GNUC_MINOR__
# if __GNUC__ * 100 + __GNUC_MINOR__ < 407
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")
# else
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")              \
    _Pragma ("GCC diagnostic ignored \"-Wmaybe-uninitialized\"")
# endif
# define YY_IGNORE_MAYBE_UNINITIALIZED_END      \
    _Pragma ("GCC diagnostic pop")
#else
# define YY_INITIAL_VALUE(Value) Value
#endif
#ifndef YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_END
#endif
#ifndef YY_INITIAL_VALUE
# define YY_INITIAL_VALUE(Value) /* Nothing. */
#endif

#if defined __cplusplus && defined __GNUC__ && ! defined __ICC && 6 <= __GNUC__
# define YY_IGNORE_USELESS_CAST_BEGIN                          \
    _Pragma ("GCC diagnostic push")                            \
    _Pragma ("GCC diagnostic ignored \"-Wuseless-cast\"")
# define YY_IGNORE_USELESS_CAST_END            \
    _Pragma ("GCC diagnostic pop")
#endif
#ifndef YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_END
#endif


#define YY_ASSERT(E) ((void) (0 && (E)))

#if !defined yyoverflow

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined EXIT_SUCCESS
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
      /* Use EXIT_SUCCESS as a witness for stdlib.h.  */
#     ifndef EXIT_SUCCESS
#      define EXIT_SUCCESS 0
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's 'empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (0)
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined EXIT_SUCCESS \
       && ! ((defined YYMALLOC || defined malloc) \
             && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef EXIT_SUCCESS
#    define EXIT_SUCCESS 0
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined EXIT_SUCCESS
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined EXIT_SUCCESS
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* !defined yyoverflow */

#if (! defined yyoverflow \
     && (! defined __cplusplus \
         || (defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE)) \
      + YYSTACK_GAP_MAXIMUM)

# define YYCOPY_NEEDED 1

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack_alloc, Stack)                           \
    do                                                                  \
      {                                                                 \
        YYPTRDIFF_T yynewbytes;                                         \
        YYCOPY (&yyptr->Stack_alloc, Stack, yysize);                    \
        Stack = &yyptr->Stack_alloc;                                    \
        yynewbytes = yystacksize * YYSIZEOF (*Stack) + YYSTACK_GAP_MAXIMUM; \
        yyptr += yynewbytes / YYSIZEOF (*yyptr);                        \
      }                                                                 \
    while (0)

#endif

#if defined YYCOPY_NEEDED && YYCOPY_NEEDED
/* Copy COUNT objects from SRC to DST.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(Dst, Src, Count) \
      __builtin_memcpy (Dst, Src, YY_CAST (YYSIZE_T, (Count)) * sizeof (*(Src)))
#  else
#   define YYCOPY(Dst, Src, Count)              \
      do                                        \
        {                                       \
          YYPTRDIFF_T yyi;                      \
          for (yyi = 0; yyi < (Count); yyi++)   \
            (Dst)[yyi] = (Src)[yyi];            \
        }                                       \
      while (0)
#  endif
# endif
#endif /* !YYCOPY_NEEDED */

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  9
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   1793

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  137
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  162
/* YYNRULES -- Number of rules.  */
#define YYNRULES  424
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  686

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   376


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_uint8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   134,     2,     2,     2,     2,     2,     2,
     126,   127,     2,     2,   129,     2,   131,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   130,   128,
     135,     2,     2,     2,   136,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   132,     2,   133,   114,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   124,   116,   125,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
      55,    56,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      75,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      85,    86,    87,    88,    89,    90,    91,    92,    93,    94,
      95,    96,    97,    98,    99,   100,   101,   102,   103,   104,
     105,   106,   107,   108,   109,   110,   111,   112,   113,   115,
     117,   118,   119,   120,   121,   122,   123
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   503,   503,   506,   512,   517,   534,   534,   564,   565,
     569,   572,   578,   584,   593,   597,   601,   611,   612,   621,
     624,   633,   636,   639,   642,   646,   669,   670,   679,   692,
     695,   712,   719,   733,   740,   746,   758,   771,   772,   775,
     785,   791,   792,   795,   800,   807,   808,   819,   830,   835,
     842,   848,   854,   864,   865,   877,   880,   883,   891,   896,
     903,   909,   915,   924,   927,   935,   965,   975,   983,  1009,
    1042,  1049,  1066,  1073,  1082,  1093,  1106,  1111,  1116,  1121,
    1127,  1136,  1141,  1148,  1149,  1155,  1158,  1166,  1174,  1188,
    1188,  1217,  1218,  1221,  1226,  1233,  1247,  1248,  1252,  1260,
    1266,  1274,  1280,  1285,  1296,  1316,  1327,  1339,  1345,  1348,
    1355,  1365,  1366,  1370,  1377,  1387,  1397,  1408,  1421,  1437,
    1463,  1492,  1505,  1516,  1528,  1539,  1551,  1574,  1586,  1599,
    1600,  1607,  1627,  1635,  1652,  1653,  1660,  1659,  1668,  1672,
    1679,  1683,  1692,  1696,  1702,  1710,  1719,  1730,  1733,  1742,
    1764,  1786,  1811,  1818,  1837,  1838,  1841,  1842,  1848,  1854,
    1860,  1874,  1888,  1894,  1906,  1921,  1929,  1937,  1948,  1963,
    1967,  1972,  1977,  2002,  2006,  2014,  2018,  2022,  2029,  2037,
    2046,  2050,  2055,  2064,  2069,  2074,  2082,  2088,  2103,  2112,
    2124,  2125,  2134,  2135,  2136,  2144,  2144,  2153,  2158,  2163,
    2168,  2169,  2170,  2171,  2175,  2177,  2184,  2192,  2198,  2216,
    2240,  2254,  2272,  2276,  2284,  2289,  2294,  2301,  2312,  2326,
    2327,  2333,  2334,  2339,  2340,  2341,  2342,  2343,  2344,  2345,
    2346,  2347,  2348,  2349,  2350,  2351,  2352,  2353,  2354,  2355,
    2362,  2363,  2364,  2368,  2374,  2379,  2384,  2389,  2394,  2403,
    2404,  2408,  2412,  2413,  2414,  2415,  2416,  2420,  2421,  2422,
    2423,  2427,  2428,  2435,  2435,  2436,  2436,  2440,  2441,  2445,
    2446,  2450,  2451,  2452,  2458,  2464,  2465,  2474,  2474,  2476,
    2479,  2483,  2484,  2490,  2501,  2502,  2508,  2509,  2515,  2516,
    2523,  2524,  2530,  2531,  2542,  2548,  2554,  2555,  2561,  2575,
    2576,  2577,  2579,  2589,  2593,  2594,  2600,  2609,  2618,  2619,
    2625,  2626,  2632,  2633,  2639,  2640,  2646,  2647,  2658,  2659,
    2673,  2678,  2683,  2688,  2700,  2709,  2710,  2716,  2717,  2722,
    2725,  2730,  2738,  2744,  2750,  2767,  2770,  2776,  2777,  2777,
    2778,  2780,  2793,  2798,  2804,  2818,  2819,  2823,  2826,  2829,
    2837,  2838,  2839,  2844,  2843,  2855,  2863,  2869,  2881,  2882,
    2883,  2884,  2887,  2890,  2899,  2913,  2932,  2940,  2965,  2971,
    2985,  2996,  3012,  3015,  3035,  3039,  3043,  3047,  3054,  3059,
    3065,  3074,  3079,  3086,  3094,  3104,  3109,  3116,  3124,  3134,
    3149,  3154,  3161,  3168,  3176,  3184,  3191,  3202,  3206,  3213,
    3244,  3245,  3249,  3253,  3258,  3266,  3267,  3272,  3284,  3296,
    3303,  3309,  3310,  3311,  3312,  3316,  3317,  3318,  3322,  3326,
    3334,  3335,  3341,  3348,  3355
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if YYDEBUG || 0
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "\"end of file\"", "error", "\"invalid token\"", "TOK_PPEQ",
  "TOK_VBracketLeft", "TOK_VBracketRight", "TOK_whitespace", "TOK_opaque",
  "TOK_bstring", "TOK_cstring", "TOK_hstring", "\"identifier\"",
  "TOK_typefromobject", "TOK_valuefromobject", "\"number\"",
  "\"negative number\"", "TOK_realnumber", "TOK_tuple", "TOK_quadruple",
  "TOK_typereference", "TOK_capitalreference", "TOK_typefieldreference",
  "TOK_valuefieldreference", "TOK_Literal", "TOK_ExtValue_BIT_STRING",
  "TOK_ABSENT", "TOK_ABSTRACT_SYNTAX", "TOK_ALL", "TOK_ANY",
  "TOK_APPLICATION", "TOK_AUTOMATIC", "TOK_BEGIN", "TOK_BIT",
  "TOK_BMPString", "TOK_BOOLEAN", "TOK_BY", "TOK_CHARACTER", "TOK_CHOICE",
  "TOK_CLASS", "TOK_COMPONENT", "TOK_COMPONENTS", "TOK_CONSTRAINED",
  "TOK_CONTAINING", "TOK_DEFAULT", "TOK_DEFINITIONS", "TOK_DATE",
  "TOK_DATE_TIME", "TOK_DURATION", "TOK_DEFINED", "TOK_EMBEDDED",
  "TOK_ENCODED", "TOK_ENCODING_CONTROL", "TOK_END", "TOK_ENUMERATED",
  "TOK_EXPLICIT", "TOK_EXPORTS", "TOK_EXTENSIBILITY", "TOK_EXTERNAL",
  "TOK_FALSE", "TOK_FROM", "TOK_GeneralizedTime", "TOK_GeneralString",
  "TOK_GraphicString", "TOK_IA5String", "TOK_IDENTIFIER", "TOK_IMPLICIT",
  "TOK_IMPLIED", "TOK_IMPORTS", "TOK_INCLUDES", "TOK_INSTANCE",
  "TOK_INSTRUCTIONS", "TOK_INTEGER", "TOK_ISO646String", "TOK_MAX",
  "TOK_MIN", "TOK_MINUS_INFINITY", "TOK_NULL", "TOK_NumericString",
  "TOK_OBJECT", "TOK_ObjectDescriptor", "TOK_OCTET", "TOK_OF",
  "TOK_OPTIONAL", "TOK_PATTERN", "TOK_PDV", "TOK_PLUS_INFINITY",
  "TOK_PRESENT", "TOK_PrintableString", "TOK_PRIVATE", "TOK_REAL",
  "TOK_RELATIVE_OID", "TOK_SEQUENCE", "TOK_SET", "TOK_SETTINGS",
  "TOK_SIZE", "TOK_STRING", "TOK_SYNTAX", "TOK_T61String", "TOK_TAGS",
  "TOK_TeletexString", "TOK_TIME", "TOK_TIME_OF_DAY", "TOK_TRUE",
  "TOK_TYPE_IDENTIFIER", "TOK_UNIQUE", "TOK_UNIVERSAL",
  "TOK_UniversalString", "TOK_UTCTime", "TOK_UTF8String",
  "TOK_VideotexString", "TOK_VisibleString", "TOK_WITH",
  "\"UTF-8 byte order mark\"", "TOK_EXCEPT", "'^'", "TOK_INTERSECTION",
  "'|'", "TOK_UNION", "\"..\"", "\"...\"", "TOK_jer_base64",
  "TOK_jer_instruction", "TOK_jer_control", "\"concrete TypeDeclaration\"",
  "'{'", "'}'", "'('", "')'", "';'", "','", "':'", "'.'", "'['", "']'",
  "'!'", "'<'", "'@'", "$accept", "ParsedGrammar", "ModuleList",
  "ModuleDefinition", "$@1", "optObjectIdentifier", "ObjectIdentifier",
  "ObjectIdentifierBody", "ObjectIdentifierElement",
  "optModuleDefinitionFlags", "ModuleDefinitionFlags",
  "ModuleDefinitionFlag", "optModuleBody", "ModuleBody", "AssignmentList",
  "Assignment", "optImports", "ImportsDefinition", "optImportsBundleSet",
  "ImportsBundleSet", "AssignedIdentifier", "ImportsBundle", "ImportsList",
  "ImportsElement", "optExports", "ExportsDefinition", "ExportsBody",
  "ExportsElement", "ValueSet", "ValueSetTypeAssignment", "DefinedType",
  "DataTypeReference", "ParameterArgumentList", "ParameterArgumentName",
  "ActualParameterList", "ActualParameter", "$@2", "optComponentTypeLists",
  "ComponentTypeLists", "optVersionNumber", "ComponentType",
  "AlternativeTypeLists", "AlternativeGroupTypes", "AlternativeType",
  "ObjectClass", "optUNIQUE", "FieldSpec", "ClassField",
  "ClassFieldTypeRef", "ClassFieldTypeRef0", "optWithSyntax", "WithSyntax",
  "$@3", "WithSyntaxList", "WithSyntaxToken", "ExtensionAndException",
  "Type", "TaggedType", "DefinedUntaggedType", "UntaggedType",
  "MaybeIndirectTaggedType", "NSTD_IndirectMarker",
  "MaybeIndirectTypeDeclaration", "TypeDeclaration",
  "ConcreteTypeDeclaration", "ComplexTypeReference",
  "ComplexTypeReferenceAmpList", "ComplexTypeReferenceElement",
  "PrimitiveFieldReference", "FieldName", "DefinedObjectClass",
  "ValueAssignment", "Value", "NonContainingValue", "$@4", "SimpleValue",
  "DefinedValue", "RestrictedCharacterStringValue", "Opaque",
  "OpaqueFirstToken", "BasicTypeId", "BasicTypeIdNotNull",
  "BasicTypeId_UniverationCompatible", "BuiltinType", "BasicString",
  "UnionMark", "IntersectionMark", "optConstraint", "optManyConstraints",
  "optSizeOrConstraint", "Constraint", "ManyConstraints", "ConstraintSpec",
  "SubtypeConstraint", "ElementSetSpecs", "ElementSetSpec", "Unions",
  "Intersections", "IntersectionElements", "Elements", "SubtypeElements",
  "VSElementSetSpecs", "VSElementSetSpec", "VSUnions", "VSIntersections",
  "VSIntersectionElements", "VSElements", "VSSubtypeElements",
  "PermittedAlphabet", "SizeConstraint", "PatternConstraint", "ValueRange",
  "LowerEndValue", "UpperEndValue", "SingleValue", "BitStringValue",
  "ContainedSubtype", "InnerTypeConstraints", "SingleTypeConstraint",
  "MultipleTypeConstraints", "FullSpecification", "PartialSpecification",
  "TypeConstraints", "NamedConstraint", "optPresenceConstraint",
  "PresenceConstraint", "GeneralConstraint", "UserDefinedConstraint",
  "$@5", "ContentsConstraint", "ConstraintRangeSpec", "TableConstraint",
  "SimpleTableConstraint", "ComponentRelationConstraint", "AtNotationList",
  "AtNotationElement", "ComponentIdList", "optMarker", "Marker",
  "IdentifierList", "IdentifierElement", "NamedNumberList", "NamedNumber",
  "NamedBitList", "NamedBit", "Enumerations", "UniverationList",
  "UniverationElement", "SignedNumber", "RealValue", "optTag",
  "optJerInstructions", "TagBeforeTag", "Tag", "TagTypeValue", "TagClass",
  "TagPlicit", "TypeRefName", "optIdentifier", "Identifier",
  "IdentifierAsReference", "IdentifierAsValue", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-549)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-420)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
     126,  -549,  -549,   418,    65,   418,  -549,  -549,   418,  -549,
    -549,     8,    76,   103,  -549,  -549,  -549,  -549,   116,  -549,
      59,   307,  -549,  -549,   189,   155,   159,   164,   206,   179,
     286,   307,  -549,   172,  -549,  -549,  -549,  -549,  -549,   275,
    -549,  -549,   187,    84,   265,  -549,   257,  -549,   211,  -549,
     366,  -549,   245,  -549,  -549,   285,   490,  -549,  -549,  -549,
     367,   255,  -549,   262,   367,  -549,    -8,  -549,   259,  -549,
    -549,   375,  -549,  -549,  -549,  -549,  -549,  -549,  -549,  -549,
    -549,  -549,  -549,  -549,  -549,   490,  -549,  -549,  -549,  -549,
    -549,    36,    16,  -549,  -549,  -549,  -549,   418,   367,   276,
     284,  -549,   209,   191,   191,   702,   145,   445,  -549,  1683,
    -549,   427,   194,   702,   448,     8,  -549,  -549,  -549,   294,
    -549,  -549,  -549,  -549,  -549,   222,   330,   304,   382,   359,
    -549,   365,   344,  -549,  -549,  -549,   403,   398,  -549,  -549,
     450,   413,  -549,   491,   468,  -549,  -549,   -24,   169,  -549,
    -549,  -549,  -549,   150,  -549,   428,   475,  -549,   102,  -549,
    -549,  -549,  -549,  -549,  1683,  -549,  -549,  -549,  -549,   562,
     471,   457,   478,  -549,   427,   427,   474,  -549,  -549,  -549,
     246,  1611,  -549,  -549,   544,   458,   492,    48,   577,   506,
    -549,    88,  -549,   127,    94,   603,  -549,  -549,   475,   315,
     897,   534,  -549,  -549,   315,   535,    44,   702,   367,  -549,
    -549,   475,  -549,  -549,   609,   501,   499,  1016,  -549,  -549,
    -549,  -549,   191,  -549,  -549,  -549,  -549,  -549,  -549,  -549,
    -549,  -549,   503,   504,  1611,  -549,  -549,  -549,  -549,  -549,
    -549,  -549,  -549,  -549,  -549,  -549,  -549,   509,   214,  -549,
     371,   123,   278,  -549,  -549,   516,   517,  -549,  -549,   518,
    -549,  -549,  -549,  -549,   520,   522,   518,  -549,  -549,   290,
    -549,  -549,   603,   603,   523,   360,  -549,  -549,  -549,  -549,
     191,  -549,   515,   521,  -549,  -549,   537,  -549,   361,  -549,
     538,  -549,   578,   536,   531,  -549,  -549,    -1,   191,   543,
     545,   546,   552,   573,   640,   191,   644,  -549,   475,   191,
    -549,  -549,   387,   673,   533,  -549,   418,  1254,   475,  -549,
    -549,   475,   556,  -549,  -549,   555,   464,   469,  -549,   579,
    -549,  -549,  -549,  -549,  -549,   -47,    99,  -549,  -549,  -549,
     566,  -549,  -549,   567,  -549,   603,   568,   603,   209,   691,
    -549,  -549,  -549,  -549,   569,  -549,   368,  -549,  -549,  -549,
    -549,  -549,   427,   574,   367,  -549,   584,  1611,   576,  1135,
    -549,   582,   591,   464,   469,  -549,   589,  -549,   700,   414,
     603,  -549,   495,  1611,  -549,  -549,   609,   219,  -549,   191,
    -549,    -1,   475,    -1,    69,    -1,   166,   608,   608,    69,
      -1,   602,   544,   572,   572,   572,   572,   572,  -549,   603,
    -549,   396,  -549,   597,   519,  -549,    78,  1683,   475,  -549,
    -549,   127,   519,  -549,   603,   519,   191,  -549,    34,  1611,
    -549,  -549,  -549,    -1,   572,   462,   507,  1492,  -549,   600,
     675,  1611,  -549,  -549,  -549,  -549,  -549,   475,   604,   183,
     605,  -549,  -549,  -549,   610,  -549,  -549,  1492,  -549,  -549,
    1492,  1492,   592,   613,  1624,   601,   601,   191,  -549,  -549,
     191,  -549,  -549,   471,   495,  -549,   609,   794,  1611,  -549,
    -549,  1373,  -549,  1135,   615,  -549,   621,  1373,  1373,  1373,
    1611,  -549,   619,   620,  -549,   738,  -549,  -549,  -549,   415,
     609,   570,   228,  -549,  -549,   475,  -549,   583,  -549,  -549,
      -1,   -28,  -549,    -1,    -1,  -549,  -549,   650,  -549,  -549,
    -549,   518,   518,  -549,   518,   518,  -549,  -549,   603,   345,
    -549,  -549,  -549,   736,  -549,  -549,  -549,  -549,   625,   626,
    -549,   627,   629,  -549,   736,  -549,  -549,  -549,   518,  -549,
    -549,   722,  -549,  -549,  -549,    96,  -549,  -549,  -549,  -549,
     418,  -549,   631,   469,  -549,  -549,  -549,   623,  -549,  -549,
    -549,    49,   417,  -549,   420,  -549,  -549,  -549,   738,  -549,
    -549,  -549,  -549,  -549,  -549,   632,   469,  -549,  -549,  -549,
     609,   609,  -549,  -549,   425,   635,   518,  -549,  -549,  -549,
    -549,    -1,  -549,  -549,   643,  -549,   641,   642,   645,    88,
    -549,  -549,  -549,  -549,   337,   495,  1611,   647,   431,  -549,
    -549,   475,   652,  1254,  -549,   603,   639,  -549,  -549,   601,
    -549,  -549,  -549,  1135,   432,   439,  -549,   572,  -549,  -549,
    -549,  -549,  -549,    29,  -549,    41,   738,  -549,   603,  -549,
     603,   233,  -549,  -549,  -549,   639,   603,  -549,  -549,  -549,
    -549,   518,    95,  -549,    88,  -549,   446,  -549,  -549,  -549,
    -549,  -549,  -549,  -549,  -549,  -549,    95,    57,  -549,  -549,
    -549,  -549,    62,  -549,  -549,  -549
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,   418,   419,     0,     0,     3,     4,     6,     2,     1,
       5,     8,     0,     0,     9,   422,    16,    11,     0,    12,
      14,    17,    10,    13,     0,     0,     0,     0,     0,     0,
       0,    18,    19,     0,    25,    23,    21,    24,    22,     0,
      20,    15,    53,     0,     0,    27,    37,    54,     0,    57,
       0,    58,    60,    62,     7,    41,     0,    38,    56,    55,
       0,     0,    40,     0,    42,    43,     0,    48,    50,    52,
     249,     0,   250,   251,   252,   253,   254,   262,   255,   256,
     257,   258,   259,   260,   261,    28,    29,    33,    31,    32,
      36,   400,   400,    59,    61,    39,    44,     0,     0,     0,
      35,    30,   400,   400,   400,     0,   411,     0,   147,     0,
     402,   405,   415,     0,     0,    45,    49,    51,    34,     0,
      71,    70,   403,   404,   175,   165,   166,     0,   162,     0,
     223,     0,     0,   234,   236,   237,     0,   241,   228,   232,
       0,   240,   221,     0,     0,   224,   227,   271,   271,   233,
     235,   231,   155,     0,    74,     0,   269,   154,    66,   243,
     222,   239,   156,   238,     0,    76,   413,   414,   412,     0,
       0,   165,   166,   148,   405,   405,   401,   417,   416,   409,
       0,     0,    46,    47,     0,     0,     0,     0,     0,   242,
     230,   400,   229,     0,     0,     0,   226,   225,     0,   400,
       0,     0,   272,   273,   400,     0,   400,     0,     0,   150,
     275,   270,    68,    69,     0,     0,     0,     0,    64,   406,
     407,   408,   400,   330,   214,   331,   205,   397,   398,   399,
     215,   216,     0,     0,     0,   198,   197,   199,   195,   188,
     190,   192,   193,   202,   203,   200,   201,   423,   424,   204,
     400,   400,     0,   113,   176,   418,   419,   181,   182,   169,
     178,   180,   167,   177,   418,   419,   172,   168,   248,     0,
     378,   380,     0,     0,   144,     0,   102,   108,   109,   152,
     400,   396,     0,   389,   390,   395,   392,   164,     0,   381,
       0,   321,     0,     0,    92,    93,   101,   374,   400,   422,
     165,   166,     0,     0,     0,   400,     0,   241,     0,   400,
     240,   326,     0,     0,     0,   280,   195,     0,   269,   333,
     329,   269,     0,   277,   279,   281,   284,   286,   288,   290,
     292,   296,   297,   300,   301,     0,   294,   295,   299,   278,
     350,   352,   351,   362,   363,   420,     0,   420,   400,     0,
      75,    78,    77,   276,   197,    89,     0,    81,    83,    86,
      87,    85,   405,   423,     0,   410,     0,     0,   303,     0,
     318,     0,   304,   308,   310,   312,   314,   316,     0,     0,
       0,   191,     0,     0,   208,   209,     0,   186,   183,   400,
     116,   374,   129,   374,   374,   374,   186,   111,   111,   374,
     374,   134,     0,     0,     0,     0,     0,     0,   247,     0,
     163,     0,   385,     0,     0,   157,   400,     0,   269,   107,
     245,     0,     0,   244,     0,     0,   400,   158,   400,     0,
     376,    99,   375,   374,     0,     0,     0,     0,   242,     0,
     355,     0,   320,   332,   322,   323,   302,     0,     0,     0,
       0,   149,   334,   274,     0,   263,   264,     0,   265,   266,
       0,     0,   358,     0,     0,     0,     0,   400,   421,   159,
     400,    73,    72,     0,     0,    67,     0,     0,     0,    80,
      79,     0,   319,     0,     0,    63,     0,     0,     0,     0,
       0,   206,   210,   211,   219,   196,   217,   220,   194,     0,
       0,     0,   374,   117,   127,   130,   125,     0,   124,   128,
     374,   111,   112,   374,   374,   122,   123,     0,   110,   135,
     114,   171,   173,   179,   170,   174,   379,   246,     0,     0,
     145,   146,   423,    96,   103,   153,   151,   391,     0,     0,
     382,     0,     0,   100,    96,    94,   377,    98,   298,   285,
     353,     0,   356,   337,   335,     0,   336,   338,   339,   364,
       0,   293,   282,   287,   289,   291,   359,   360,   328,   324,
     327,     0,     0,   368,     0,   152,   152,    65,    90,    82,
      84,    88,   309,   307,   317,   305,   311,   313,   315,   189,
       0,     0,   218,   207,     0,   187,   131,   126,   184,   185,
     119,   374,   121,   118,     0,   386,     0,     0,     0,   400,
     394,   393,   384,   383,   400,     0,     0,     0,     0,   342,
     424,   267,     0,     0,   361,     0,   370,   372,   367,     0,
     366,   160,   161,     0,     0,     0,   133,     0,   120,   136,
     387,   388,    97,     0,   105,     0,   354,   357,     0,   340,
       0,   345,   268,   365,   283,   371,     0,   369,   306,   212,
     213,   132,     0,   104,   400,    95,     0,   343,   348,   349,
     347,   344,   346,   373,   140,   141,     0,     0,   138,   142,
     106,   341,     0,   137,   139,   143
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -549,  -549,   769,   341,  -549,  -549,   668,  -549,   766,  -549,
    -549,   754,  -549,  -549,  -549,   701,  -549,  -549,  -549,  -549,
    -549,   723,  -549,   690,  -549,  -549,  -549,   730,   322,  -549,
     -92,  -549,   683,   590,  -361,   324,  -549,   594,   190,   261,
     379,  -549,  -549,  -398,   467,  -323,  -549,   419,   565,  -549,
    -549,  -549,  -549,   141,  -548,  -188,    31,  -549,  -549,   -72,
    -172,  -549,    32,   402,  -549,   630,  -185,   424,  -233,   581,
     585,  -549,  -205,  -177,  -549,  -202,  -209,  -549,  -448,  -549,
    -549,   -55,  -549,  -549,    11,   447,  -351,  -549,  -227,   677,
    -145,    54,  -549,  -549,  -549,  -302,  -549,   376,   363,  -397,
    -192,  -549,  -355,  -549,   348,   349,  -320,  -549,  -549,   463,
    -549,  -549,  -549,  -549,   374,  -549,  -549,  -549,  -549,  -549,
    -549,  -549,   196,   192,  -549,  -549,  -549,  -549,  -549,  -549,
    -549,  -549,  -549,  -549,   380,   216,   223,    72,  -549,  -549,
     440,  -549,   426,  -549,   325,  -549,  -549,   437,  -138,  -549,
     -94,  -139,  -158,   -83,  -549,  -549,  -549,   -36,   505,   -12,
    -362,  -341
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     4,     5,     6,    11,    13,    14,    18,    19,    30,
      31,    32,    44,    45,    85,    86,    56,    57,    63,    64,
     183,    65,    66,    67,    46,    47,    50,    51,   218,    87,
     318,    88,   153,   154,   356,   357,   474,   293,   294,   609,
     295,   275,   643,   276,   120,   513,   252,   253,   391,   392,
     518,   519,   662,   677,   678,   277,   107,   108,   319,   358,
     278,   417,   418,   156,   157,   158,   259,   260,   261,   394,
     395,    89,   239,   320,   382,   241,   242,   243,   495,   496,
     159,   321,   161,   162,   163,   457,   460,   651,   209,   201,
     210,   211,   322,   323,   324,   325,   326,   327,   328,   329,
     370,   371,   372,   373,   374,   375,   376,   377,   331,   332,
     333,   334,   335,   569,   336,   244,   337,   338,   554,   556,
     557,   558,   618,   619,   671,   672,   339,   340,   615,   341,
     464,   342,   343,   344,   572,   573,   626,   431,   432,   269,
     270,   288,   289,   411,   412,   282,   283,   284,   245,   246,
     109,   176,   110,   111,   112,   169,   179,     7,   467,   247,
     248,   249
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      20,   266,   202,   202,   240,   360,    20,    52,   330,   122,
     123,   296,   359,   152,   484,   450,   296,   152,   534,    68,
      91,   152,   164,   488,    52,   499,   578,   297,    68,   381,
     164,    53,   297,   155,   663,   219,   220,   173,   544,   102,
     549,   155,   429,    69,    92,    15,   665,   348,    53,    91,
     160,    97,    69,   291,   160,   285,   361,   240,   160,    15,
      15,   115,    68,   674,   565,     9,   353,    90,   674,   165,
     198,   462,   152,    92,   292,   514,   512,   165,   257,   258,
     675,   430,   533,   257,   258,   675,    69,    15,   463,    15,
      16,   451,   215,   221,   452,    15,    90,   279,   200,    15,
     199,   674,   200,     1,     2,   279,   124,    15,   419,   160,
     279,    48,   429,   171,   172,   152,   257,   258,   675,   212,
     213,    98,   152,   114,   164,   330,   433,    15,   583,   684,
      16,   362,    12,   121,   684,   155,   103,   104,    15,   594,
     113,   227,   228,   396,   388,     1,     2,    21,   106,   262,
     267,   430,   160,   274,   103,   104,   103,   104,   664,   160,
     105,   582,   482,   442,   103,   104,   106,   646,   106,   588,
     428,   165,   351,   268,   166,   271,   106,   360,   498,   280,
     625,   286,   683,   290,   359,    24,   279,   298,   601,   676,
     240,   536,   298,   620,   676,   685,   352,   274,   103,   104,
     507,    17,   363,    33,   279,   530,   240,   274,   103,   104,
     106,   644,    49,   538,   621,   617,   541,  -325,   521,   522,
     106,   524,   525,   477,   546,    34,   214,   676,   361,   634,
     635,   384,   385,   167,  -325,   488,   552,   349,     3,   -26,
     296,    22,    43,   103,   104,   330,   281,   119,   177,   548,
     168,   266,   240,   378,   543,   106,   297,    35,   668,   178,
     410,   413,    36,   198,   240,   330,   680,   360,   330,   330,
     510,   429,    37,   581,   359,   206,   531,    38,   658,   207,
     449,   393,   398,   285,   539,   589,   620,   542,   620,    39,
     500,   360,   200,   204,   152,   200,    15,   501,   359,    41,
     445,   240,   553,   362,     1,     2,    42,   621,   559,   621,
     430,   103,   104,   240,   560,   669,   596,    54,   361,   670,
     607,   654,   279,   106,    55,   152,    15,    25,   479,   103,
     104,   160,   279,   468,   279,   468,   440,    26,   386,    58,
     443,   106,   361,   500,    62,   200,    10,  -418,    15,    10,
     501,  -418,   480,   185,   200,   292,    15,   353,   226,   606,
     353,    27,   160,    28,   232,   233,   353,   492,   493,    61,
     497,   222,    29,   575,   363,   207,   576,   292,    15,   472,
      94,   360,   360,    99,   152,   152,     1,     2,   359,   359,
      95,   387,   388,   362,   221,   100,   444,   271,    15,   262,
     267,   117,   532,   401,   280,   580,   118,   402,   152,   286,
     532,   647,   290,   532,   389,   408,   298,   362,   184,   409,
     503,   160,   160,   492,   493,    15,   296,   491,   187,   679,
     188,   330,   361,   361,   274,   103,   104,     1,     2,   240,
     -91,   502,   297,   679,   679,   160,   505,   106,   170,   679,
     511,   181,   661,   390,   189,  -419,   274,   103,   104,  -419,
     190,   186,   497,   504,   363,   506,   508,   509,   191,   106,
     254,   515,   516,    15,   254,   491,   652,   255,   256,   257,
     258,   255,   256,   257,   258,   415,   423,   192,   363,   416,
     424,   103,   104,   475,    59,    60,  -115,   476,   152,   152,
    -115,    15,   494,   106,   263,   547,    15,   362,   362,     1,
       2,   264,   265,   257,   258,   279,   413,   532,    15,   263,
     279,   527,   193,    70,   622,   528,   264,   265,   257,   258,
      15,   194,   226,   227,   228,   160,   160,   195,   232,   233,
     593,    71,   628,   532,   476,   630,   629,   174,   175,   629,
     636,    72,    73,    74,   476,   196,   649,   659,   208,   627,
     650,   476,    75,   197,   660,   250,   251,    76,   476,    77,
     279,   681,   447,   448,   597,   650,   216,    78,   363,   363,
     455,   456,   600,   458,   459,   602,   603,    79,   185,    80,
     595,   257,   258,   257,   258,   217,    81,   280,    82,    83,
      84,   200,   298,   497,   598,   599,   106,   631,   632,   186,
     203,   203,   272,   627,    15,   345,   347,   223,   224,   225,
      15,   124,   226,   227,   228,   229,   230,   231,   300,   301,
     273,   364,   365,   127,   379,   380,   532,   128,   532,   383,
     420,   129,    70,   130,   673,   131,   132,   403,   404,   405,
     421,   406,   280,   407,   133,   134,   135,   414,   136,   426,
     428,   427,   137,   422,   425,   437,   138,   235,   438,   139,
      72,    73,    74,   638,   434,   439,   435,   436,   140,   441,
     141,    75,   446,   453,   454,   354,    76,   143,    77,   144,
     465,   466,   461,   469,   473,  -221,    78,   481,   145,   146,
     147,   148,   489,   490,   478,   483,    79,   485,    80,   149,
     150,   237,   512,   517,   124,    81,   151,    82,    83,    84,
     486,   125,   126,   529,   550,   551,   127,   566,   555,   562,
     128,   567,   561,   355,   129,    70,   130,   571,   131,   132,
     585,   106,   584,   590,   591,   592,   604,   133,   134,   135,
     608,   136,   610,   611,   612,   137,   613,   616,   624,   138,
     623,   633,   139,    72,    73,    74,   637,   639,   640,   641,
     656,   140,     8,   141,    75,   642,   648,   653,   142,    76,
     143,    77,   144,   182,    23,    40,   101,    96,   116,    78,
      93,   145,   146,   147,   148,   577,   180,   350,   346,    79,
     579,    80,   149,   150,   645,   614,   124,   545,    81,   151,
      82,    83,    84,   171,   172,   471,   397,   682,   127,   535,
     487,   520,   128,   564,   287,   205,   129,    70,   130,   523,
     131,   132,   399,   563,   106,   586,   400,   587,   570,   133,
     134,   135,   667,   136,   666,   657,   574,   137,   655,   526,
     540,   138,   470,   605,   139,    72,    73,    74,   537,     0,
       0,     0,     0,   140,     0,   141,    75,     0,     0,     0,
     142,    76,   143,    77,   144,     0,     0,     0,     0,     0,
       0,    78,     0,   145,   146,   147,   148,     0,     0,     0,
       0,    79,     0,    80,   149,   150,     0,     0,     0,     0,
      81,   151,    82,    83,    84,   223,   224,   225,   299,   124,
     226,   227,   228,   229,   230,   231,   300,   301,     0,     0,
       0,     0,     0,     0,   302,     0,   106,     0,     0,   303,
      70,   130,     0,   131,     0,     0,     0,     0,   304,   305,
       0,     0,   133,   134,   135,     0,   136,   306,     0,     0,
     307,     0,     0,     0,   138,   235,   308,   139,    72,    73,
      74,     0,     0,     0,     0,   309,     0,     0,   310,    75,
       0,   311,     0,   236,    76,   143,    77,   144,     0,     0,
     312,     0,     0,     0,    78,     0,   145,   146,     0,     0,
     313,   198,     0,     0,    79,     0,    80,   149,   150,   237,
       0,     0,     0,    81,   151,    82,    83,    84,   314,     0,
       0,     0,     0,     0,     0,     0,   315,     0,     0,     0,
       0,   316,     0,   317,   223,   224,   225,   299,   124,   226,
     227,   228,   229,   230,   231,   300,   301,     0,     0,     0,
       0,     0,     0,   366,     0,     0,     0,     0,   303,    70,
     130,     0,   131,     0,     0,     0,     0,     0,   367,     0,
       0,   133,   134,   135,     0,   136,     0,     0,     0,   307,
       0,     0,     0,   138,   235,   308,   139,    72,    73,    74,
       0,     0,     0,     0,   309,     0,     0,   310,    75,     0,
     311,     0,   236,    76,   143,    77,   144,     0,     0,   312,
       0,     0,     0,    78,     0,   145,   146,     0,     0,   313,
     198,     0,     0,    79,     0,    80,   149,   150,   237,     0,
       0,     0,    81,   151,    82,    83,    84,   314,     0,     0,
       0,     0,     0,     0,     0,   368,     0,     0,     0,     0,
     238,     0,   369,   223,   224,   225,   299,   124,   226,   227,
     228,   229,   230,   231,   300,   301,     0,     0,     0,     0,
       0,     0,   366,     0,     0,     0,     0,   303,    70,   130,
       0,   131,     0,     0,     0,     0,     0,   367,     0,     0,
     133,   134,   135,     0,   136,     0,     0,     0,   307,     0,
       0,     0,   138,   235,   308,   139,    72,    73,    74,     0,
       0,     0,     0,   309,     0,     0,   310,    75,     0,   311,
       0,   236,    76,   143,    77,   144,     0,     0,   312,     0,
       0,     0,    78,     0,   145,   146,     0,     0,   313,   198,
       0,     0,    79,     0,    80,   149,   150,   237,     0,     0,
       0,    81,   151,    82,    83,    84,   314,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   238,
       0,   369,   223,   224,   225,   299,   124,   226,   227,   228,
     229,   230,   231,   300,   301,     0,     0,     0,     0,     0,
       0,   302,     0,     0,     0,     0,   303,    70,   130,     0,
     131,     0,     0,     0,     0,     0,     0,     0,     0,   133,
     134,   135,     0,   136,     0,     0,     0,   307,     0,     0,
       0,   138,   235,   308,   139,    72,    73,    74,     0,     0,
       0,     0,   309,     0,     0,   310,    75,     0,   311,     0,
     236,    76,   143,    77,   144,     0,     0,   312,     0,     0,
       0,    78,     0,   145,   146,     0,     0,   313,   198,     0,
       0,    79,     0,    80,   149,   150,   237,     0,     0,     0,
      81,   151,    82,    83,    84,   314,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   238,     0,
     317,   223,   224,   225,   299,   124,   226,   227,   228,   229,
     230,   231,   300,   301,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   303,    70,   130,     0,   131,
       0,     0,     0,     0,     0,   367,     0,     0,   133,   134,
     135,     0,   136,     0,     0,     0,   307,     0,     0,     0,
     138,   235,   308,   139,    72,    73,    74,     0,     0,     0,
       0,   309,     0,     0,   310,    75,     0,   311,     0,   236,
      76,   143,    77,   144,     0,     0,   312,     0,     0,     0,
      78,     0,   145,   146,     0,     0,   313,   198,     0,     0,
      79,     0,    80,   149,   150,   237,     0,     0,     0,    81,
     151,    82,    83,    84,   314,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   238,     0,   369,
     223,   224,   225,   299,   124,   226,   227,   228,   229,   230,
     231,   300,   301,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   303,    70,   130,     0,   131,     0,
       0,     0,     0,     0,     0,     0,     0,   133,   134,   135,
       0,   136,     0,     0,     0,   307,     0,     0,     0,   138,
     235,   308,   139,    72,    73,    74,     0,     0,     0,     0,
     309,     0,     0,   310,    75,     0,   311,     0,   236,    76,
     143,    77,   144,     0,     0,   312,     0,     0,     0,    78,
       0,   145,   146,     0,     0,   313,   198,     0,     0,    79,
       0,    80,   149,   150,   237,     0,     0,     0,    81,   151,
      82,    83,    84,   314,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   238,     0,   317,   223,
     224,   225,    15,     0,   226,   227,   228,   229,   230,   231,
     232,   233,   223,   224,   225,    15,     0,   226,   227,   228,
     229,   230,   231,   232,   233,     0,     0,     0,     0,     0,
       0,     0,     0,   234,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   235,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   235,     0,     0,     0,     0,   236,     0,     0,
       0,     0,     0,     0,     0,   124,     0,   568,     0,     0,
     236,     0,   171,   172,     0,     0,     0,   127,     0,     0,
       0,   128,     0,   237,     0,   129,    70,   130,     0,   131,
     132,     0,     0,     0,     0,     0,   237,     0,   133,   134,
     135,     0,   136,     0,     0,   238,   137,     0,     0,     0,
     138,     0,     0,   139,    72,    73,    74,     0,   238,     0,
       0,     0,   140,     0,   141,    75,     0,     0,     0,   142,
      76,   143,    77,   144,     0,     0,     0,     0,     0,     0,
      78,     0,   145,   146,   147,   148,     0,     0,     0,     0,
      79,     0,    80,   149,   150,     0,     0,     0,     0,    81,
     151,    82,    83,    84
};

static const yytype_int16 yycheck[] =
{
      12,   186,   147,   148,   181,   214,    18,    43,   200,   103,
     104,   199,   214,   105,   369,   317,   204,   109,   416,    55,
      56,   113,   105,   374,    60,   386,   474,   199,    64,   234,
     113,    43,   204,   105,     5,   174,   175,   109,     4,     3,
     437,   113,    43,    55,    56,    11,     5,     3,    60,    85,
     105,    59,    64,   198,   109,   193,   214,   234,   113,    11,
      11,    97,    98,     6,   461,     0,   211,    56,     6,   105,
      94,   118,   164,    85,    40,   398,   104,   113,    21,    22,
      23,    82,     4,    21,    22,    23,    98,    11,   135,    11,
      14,   318,   164,   176,   321,    11,    85,   191,   126,    11,
     124,     6,   126,    19,    20,   199,    12,    11,   280,   164,
     204,    27,    43,    19,    20,   207,    21,    22,    23,    17,
      18,   129,   214,    92,   207,   317,   298,    11,   483,   677,
      14,   214,   124,   102,   682,   207,   120,   121,    11,   500,
     124,    14,    15,    20,    21,    19,    20,    44,   132,   185,
     186,    82,   207,   119,   120,   121,   120,   121,   129,   214,
     124,   481,   367,   308,   120,   121,   132,   615,   132,   489,
     129,   207,   208,   125,    29,   187,   132,   386,   383,   191,
     131,   193,   125,   195,   386,   126,   280,   199,   511,   132,
     367,   418,   204,   555,   132,   133,   208,   119,   120,   121,
     131,   125,   214,    14,   298,   414,   383,   119,   120,   121,
     132,   609,   128,   422,   555,   119,   425,   118,   403,   404,
     132,   406,   407,   362,   429,    70,   124,   132,   386,   590,
     591,    17,    18,    88,   135,   586,   441,   206,   112,    52,
     428,   125,    55,   120,   121,   437,   119,    38,    54,   434,
     105,   436,   429,   222,   426,   132,   428,    98,    25,    65,
     272,   273,    98,    94,   441,   457,   664,   476,   460,   461,
     104,    43,    66,   478,   476,   125,   414,    98,   633,   129,
     316,   250,   251,   421,   422,   490,   648,   425,   650,     3,
     124,   500,   126,   124,   386,   126,    11,   131,   500,   127,
     312,   478,   447,   386,    19,    20,    31,   648,   125,   650,
      82,   120,   121,   490,   131,    82,   501,    52,   476,    86,
     529,   623,   416,   132,    67,   417,    11,    20,   364,   120,
     121,   386,   426,   345,   428,   347,   305,    30,   124,   128,
     309,   132,   500,   124,    59,   126,     5,   125,    11,     8,
     131,   129,   364,   131,   126,    40,    11,   502,    13,    14,
     505,    54,   417,    56,    19,    20,   511,   379,   380,   124,
     382,   125,    65,   467,   386,   129,   470,    40,    11,   348,
     125,   590,   591,   124,   476,   477,    19,    20,   590,   591,
     128,    20,    21,   476,   477,    20,     9,   409,    11,   435,
     436,   125,   414,   125,   416,   477,   122,   129,   500,   421,
     422,   616,   424,   425,    43,   125,   428,   500,   124,   129,
     389,   476,   477,   435,   436,    11,   614,    13,   124,   662,
      48,   623,   590,   591,   119,   120,   121,    19,    20,   616,
     125,   387,   614,   676,   677,   500,   392,   132,     3,   682,
     396,     3,   637,    82,    95,   125,   119,   120,   121,   129,
      95,   131,   474,   391,   476,   393,   394,   395,   124,   132,
      12,   399,   400,    11,    12,    13,   621,    19,    20,    21,
      22,    19,    20,    21,    22,   125,   125,    84,   500,   129,
     129,   120,   121,   125,   128,   129,   125,   129,   590,   591,
     129,    11,     7,   132,    12,   433,    11,   590,   591,    19,
      20,    19,    20,    21,    22,   609,   528,   529,    11,    12,
     614,   125,   124,    33,   560,   129,    19,    20,    21,    22,
      11,    81,    13,    14,    15,   590,   591,   124,    19,    20,
     125,    51,   125,   555,   129,   125,   129,   120,   121,   129,
     125,    61,    62,    63,   129,    64,   125,   125,   130,   571,
     129,   129,    72,    95,   125,    21,    22,    77,   129,    79,
     664,   125,    39,    40,   502,   129,    14,    87,   590,   591,
     116,   117,   510,   114,   115,   513,   514,    97,   131,    99,
      20,    21,    22,    21,    22,   124,   106,   609,   108,   109,
     110,   126,   614,   615,    21,    22,   132,   575,   576,   131,
     147,   148,    35,   625,    11,    81,    81,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
     124,   130,   133,    24,   131,   131,   648,    28,   650,   130,
     125,    32,    33,    34,   656,    36,    37,   131,   131,   131,
     129,   131,   664,   131,    45,    46,    47,   134,    49,    81,
     129,   125,    53,   126,   126,   113,    57,    58,    95,    60,
      61,    62,    63,   601,   131,    35,   131,   131,    69,    35,
      71,    72,     9,   127,   129,    76,    77,    78,    79,    80,
     124,   124,   113,   125,     3,   126,    87,   113,    89,    90,
      91,    92,   113,     3,   130,   129,    97,   125,    99,   100,
     101,   102,   104,   111,    12,   106,   107,   108,   109,   110,
     129,    19,    20,   126,   124,    50,    24,   135,   124,   119,
      28,   118,   127,   124,    32,    33,    34,   136,    36,    37,
     119,   132,   127,   124,   124,     7,    96,    45,    46,    47,
      14,    49,   127,   127,   127,    53,   127,    35,   135,    57,
     129,   129,    60,    61,    62,    63,   131,   124,   127,   127,
     131,    69,     3,    71,    72,   130,   129,   125,    76,    77,
      78,    79,    80,   115,    18,    31,    85,    64,    98,    87,
      60,    89,    90,    91,    92,   473,   113,   207,   204,    97,
     476,    99,   100,   101,   614,   544,    12,   428,   106,   107,
     108,   109,   110,    19,    20,   348,   251,   676,    24,   417,
     373,   402,    28,   460,   194,   148,    32,    33,    34,   405,
      36,    37,   251,   457,   132,   487,   251,   488,   464,    45,
      46,    47,   650,    49,   648,   629,   466,    53,   625,   409,
     424,    57,   347,   528,    60,    61,    62,    63,   421,    -1,
      -1,    -1,    -1,    69,    -1,    71,    72,    -1,    -1,    -1,
      76,    77,    78,    79,    80,    -1,    -1,    -1,    -1,    -1,
      -1,    87,    -1,    89,    90,    91,    92,    -1,    -1,    -1,
      -1,    97,    -1,    99,   100,   101,    -1,    -1,    -1,    -1,
     106,   107,   108,   109,   110,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    -1,    -1,
      -1,    -1,    -1,    -1,    27,    -1,   132,    -1,    -1,    32,
      33,    34,    -1,    36,    -1,    -1,    -1,    -1,    41,    42,
      -1,    -1,    45,    46,    47,    -1,    49,    50,    -1,    -1,
      53,    -1,    -1,    -1,    57,    58,    59,    60,    61,    62,
      63,    -1,    -1,    -1,    -1,    68,    -1,    -1,    71,    72,
      -1,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      83,    -1,    -1,    -1,    87,    -1,    89,    90,    -1,    -1,
      93,    94,    -1,    -1,    97,    -1,    99,   100,   101,   102,
      -1,    -1,    -1,   106,   107,   108,   109,   110,   111,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   119,    -1,    -1,    -1,
      -1,   124,    -1,   126,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,    19,    20,    -1,    -1,    -1,
      -1,    -1,    -1,    27,    -1,    -1,    -1,    -1,    32,    33,
      34,    -1,    36,    -1,    -1,    -1,    -1,    -1,    42,    -1,
      -1,    45,    46,    47,    -1,    49,    -1,    -1,    -1,    53,
      -1,    -1,    -1,    57,    58,    59,    60,    61,    62,    63,
      -1,    -1,    -1,    -1,    68,    -1,    -1,    71,    72,    -1,
      74,    -1,    76,    77,    78,    79,    80,    -1,    -1,    83,
      -1,    -1,    -1,    87,    -1,    89,    90,    -1,    -1,    93,
      94,    -1,    -1,    97,    -1,    99,   100,   101,   102,    -1,
      -1,    -1,   106,   107,   108,   109,   110,   111,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   119,    -1,    -1,    -1,    -1,
     124,    -1,   126,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    -1,    -1,    -1,    -1,
      -1,    -1,    27,    -1,    -1,    -1,    -1,    32,    33,    34,
      -1,    36,    -1,    -1,    -1,    -1,    -1,    42,    -1,    -1,
      45,    46,    47,    -1,    49,    -1,    -1,    -1,    53,    -1,
      -1,    -1,    57,    58,    59,    60,    61,    62,    63,    -1,
      -1,    -1,    -1,    68,    -1,    -1,    71,    72,    -1,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    83,    -1,
      -1,    -1,    87,    -1,    89,    90,    -1,    -1,    93,    94,
      -1,    -1,    97,    -1,    99,   100,   101,   102,    -1,    -1,
      -1,   106,   107,   108,   109,   110,   111,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   124,
      -1,   126,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    -1,    -1,    -1,    -1,    -1,
      -1,    27,    -1,    -1,    -1,    -1,    32,    33,    34,    -1,
      36,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    45,
      46,    47,    -1,    49,    -1,    -1,    -1,    53,    -1,    -1,
      -1,    57,    58,    59,    60,    61,    62,    63,    -1,    -1,
      -1,    -1,    68,    -1,    -1,    71,    72,    -1,    74,    -1,
      76,    77,    78,    79,    80,    -1,    -1,    83,    -1,    -1,
      -1,    87,    -1,    89,    90,    -1,    -1,    93,    94,    -1,
      -1,    97,    -1,    99,   100,   101,   102,    -1,    -1,    -1,
     106,   107,   108,   109,   110,   111,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   124,    -1,
     126,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    32,    33,    34,    -1,    36,
      -1,    -1,    -1,    -1,    -1,    42,    -1,    -1,    45,    46,
      47,    -1,    49,    -1,    -1,    -1,    53,    -1,    -1,    -1,
      57,    58,    59,    60,    61,    62,    63,    -1,    -1,    -1,
      -1,    68,    -1,    -1,    71,    72,    -1,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    83,    -1,    -1,    -1,
      87,    -1,    89,    90,    -1,    -1,    93,    94,    -1,    -1,
      97,    -1,    99,   100,   101,   102,    -1,    -1,    -1,   106,
     107,   108,   109,   110,   111,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   124,    -1,   126,
       8,     9,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    19,    20,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    32,    33,    34,    -1,    36,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    45,    46,    47,
      -1,    49,    -1,    -1,    -1,    53,    -1,    -1,    -1,    57,
      58,    59,    60,    61,    62,    63,    -1,    -1,    -1,    -1,
      68,    -1,    -1,    71,    72,    -1,    74,    -1,    76,    77,
      78,    79,    80,    -1,    -1,    83,    -1,    -1,    -1,    87,
      -1,    89,    90,    -1,    -1,    93,    94,    -1,    -1,    97,
      -1,    99,   100,   101,   102,    -1,    -1,    -1,   106,   107,
     108,   109,   110,   111,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   124,    -1,   126,     8,
       9,    10,    11,    -1,    13,    14,    15,    16,    17,    18,
      19,    20,     8,     9,    10,    11,    -1,    13,    14,    15,
      16,    17,    18,    19,    20,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    42,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    58,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    58,    -1,    -1,    -1,    -1,    76,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    12,    -1,    73,    -1,    -1,
      76,    -1,    19,    20,    -1,    -1,    -1,    24,    -1,    -1,
      -1,    28,    -1,   102,    -1,    32,    33,    34,    -1,    36,
      37,    -1,    -1,    -1,    -1,    -1,   102,    -1,    45,    46,
      47,    -1,    49,    -1,    -1,   124,    53,    -1,    -1,    -1,
      57,    -1,    -1,    60,    61,    62,    63,    -1,   124,    -1,
      -1,    -1,    69,    -1,    71,    72,    -1,    -1,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    -1,    -1,    -1,    -1,
      87,    -1,    89,    90,    91,    92,    -1,    -1,    -1,    -1,
      97,    -1,    99,   100,   101,    -1,    -1,    -1,    -1,   106,
     107,   108,   109,   110
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int16 yystos[] =
{
       0,    19,    20,   112,   138,   139,   140,   294,   139,     0,
     140,   141,   124,   142,   143,    11,    14,   125,   144,   145,
     296,    44,   125,   145,   126,    20,    30,    54,    56,    65,
     146,   147,   148,    14,    70,    98,    98,    66,    98,     3,
     148,   127,    31,    55,   149,   150,   161,   162,    27,   128,
     163,   164,   294,   296,    52,    67,   153,   154,   128,   128,
     129,   124,    59,   155,   156,   158,   159,   160,   294,   296,
      33,    51,    61,    62,    63,    72,    77,    79,    87,    97,
      99,   106,   108,   109,   110,   151,   152,   166,   168,   208,
     221,   294,   296,   164,   125,   128,   158,    59,   129,   124,
      20,   152,     3,   120,   121,   124,   132,   193,   194,   287,
     289,   290,   291,   124,   193,   294,   160,   125,   122,    38,
     181,   193,   287,   287,    12,    19,    20,    24,    28,    32,
      34,    36,    37,    45,    46,    47,    49,    53,    57,    60,
      69,    71,    76,    78,    80,    89,    90,    91,    92,   100,
     101,   107,   167,   169,   170,   196,   200,   201,   202,   217,
     218,   219,   220,   221,   290,   294,    29,    88,   105,   292,
       3,    19,    20,   196,   120,   121,   288,    54,    65,   293,
     169,     3,   143,   157,   124,   131,   131,   124,    48,    95,
      95,   124,    84,   124,    81,   124,    64,    95,    94,   124,
     126,   226,   227,   246,   124,   226,   125,   129,   130,   225,
     227,   228,    17,    18,   124,   196,    14,   124,   165,   288,
     288,   290,   125,     8,     9,    10,    13,    14,    15,    16,
      17,    18,    19,    20,    42,    58,    76,   102,   124,   209,
     210,   212,   213,   214,   252,   285,   286,   296,   297,   298,
      21,    22,   183,   184,    12,    19,    20,    21,    22,   203,
     204,   205,   294,    12,    19,    20,   203,   294,   125,   276,
     277,   296,    35,   124,   119,   178,   180,   192,   197,   287,
     296,   119,   282,   283,   284,   285,   296,   202,   278,   279,
     296,   227,    40,   174,   175,   177,   192,   197,   296,    11,
      19,    20,    27,    32,    41,    42,    50,    53,    59,    68,
      71,    74,    83,    93,   111,   119,   124,   126,   167,   195,
     210,   218,   229,   230,   231,   232,   233,   234,   235,   236,
     237,   245,   246,   247,   248,   249,   251,   253,   254,   263,
     264,   266,   268,   269,   270,    81,   174,    81,     3,   193,
     170,   294,   296,   227,    76,   124,   171,   172,   196,   212,
     213,   289,   290,   296,   130,   133,    27,    42,   119,   126,
     237,   238,   239,   240,   241,   242,   243,   244,   193,   131,
     131,   209,   211,   130,    17,    18,   124,    20,    21,    43,
      82,   185,   186,   193,   206,   207,    20,   185,   193,   206,
     207,   125,   129,   131,   131,   131,   131,   131,   125,   129,
     296,   280,   281,   296,   134,   125,   129,   198,   199,   197,
     125,   129,   126,   125,   129,   126,    81,   125,   129,    43,
      82,   274,   275,   197,   131,   131,   131,   113,    95,    35,
     193,    35,   227,   193,     9,   296,     9,    39,    40,   294,
     232,   225,   225,   127,   129,   116,   117,   222,   114,   115,
     223,   113,   118,   135,   267,   124,   124,   295,   296,   125,
     295,   181,   193,     3,   173,   125,   129,   288,   130,   294,
     296,   113,   209,   129,   239,   125,   129,   222,   223,   113,
       3,    13,   296,   296,     7,   215,   216,   296,   209,   171,
     124,   131,   228,   193,   274,   228,   274,   131,   274,   274,
     104,   228,   104,   182,   182,   274,   274,   111,   187,   188,
     184,   203,   203,   204,   203,   203,   277,   125,   129,   126,
     213,   285,   296,     4,   180,   200,   225,   284,   213,   285,
     279,   213,   285,   197,     4,   177,   209,   274,   203,   236,
     124,    50,   209,   227,   255,   124,   256,   257,   258,   125,
     131,   127,   119,   234,   235,   236,   135,   118,    73,   250,
     251,   136,   271,   272,   271,   287,   287,   165,   215,   172,
     196,   209,   243,   239,   127,   119,   241,   242,   243,   209,
     124,   124,     7,   125,   171,    20,   203,   274,    21,    22,
     274,   182,   274,   274,    96,   281,    14,   213,    14,   176,
     127,   127,   127,   127,   176,   265,    35,   119,   259,   260,
     297,   298,   294,   129,   135,   131,   273,   296,   125,   129,
     125,   199,   199,   129,   171,   171,   125,   131,   274,   124,
     127,   127,   130,   179,   180,   175,   215,   209,   129,   125,
     129,   224,   227,   125,   232,   273,   131,   272,   239,   125,
     125,   203,   189,     5,   129,     5,   259,   260,    25,    82,
      86,   261,   262,   296,     6,    23,   132,   190,   191,   205,
     180,   125,   190,   125,   191,   133
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int16 yyr1[] =
{
       0,   137,   138,   138,   139,   139,   141,   140,   142,   142,
     143,   143,   144,   144,   145,   145,   145,   146,   146,   147,
     147,   148,   148,   148,   148,   148,   149,   149,   150,   151,
     151,   152,   152,   152,   152,   152,   152,   153,   153,   154,
     154,   155,   155,   156,   156,   157,   157,   158,   159,   159,
     160,   160,   160,   161,   161,   162,   162,   162,   163,   163,
     164,   164,   164,   165,   166,   166,   167,   167,   167,   167,
     168,   168,   168,   168,   169,   169,   170,   170,   170,   170,
     170,   171,   171,   172,   172,   172,   172,   172,   172,   173,
     172,   174,   174,   175,   175,   175,   176,   176,   177,   177,
     177,   177,   178,   178,   178,   179,   179,   180,   180,   180,
     181,   182,   182,   183,   183,   184,   184,   184,   184,   184,
     184,   184,   184,   184,   184,   184,   184,   184,   184,   185,
     185,   186,   186,   186,   187,   187,   189,   188,   190,   190,
     191,   191,   191,   191,   192,   192,   192,   193,   194,   195,
     196,   197,   198,   199,   200,   200,   201,   201,   201,   201,
     201,   201,   201,   201,   201,   202,   202,   202,   202,   202,
     202,   202,   202,   202,   202,   202,   202,   202,   203,   203,
     204,   205,   205,   206,   206,   206,   207,   207,   208,   208,
     209,   209,   210,   210,   210,   211,   210,   212,   212,   212,
     212,   212,   212,   212,   213,   213,   213,   213,   213,   213,
     213,   213,   213,   213,   214,   214,   214,   215,   215,   216,
     216,   217,   217,   218,   218,   218,   218,   218,   218,   218,
     218,   218,   218,   218,   218,   218,   218,   218,   218,   218,
     219,   219,   219,   220,   220,   220,   220,   220,   220,   221,
     221,   221,   221,   221,   221,   221,   221,   221,   221,   221,
     221,   221,   221,   222,   222,   223,   223,   224,   224,   225,
     225,   226,   226,   226,   227,   228,   228,   229,   229,   230,
     231,   231,   231,   231,   232,   232,   233,   233,   234,   234,
     235,   235,   236,   236,   237,   237,   237,   237,   237,   237,
     237,   237,   237,   238,   238,   238,   238,   238,   239,   239,
     240,   240,   241,   241,   242,   242,   243,   243,   244,   244,
     245,   246,   247,   247,   248,   249,   249,   250,   250,   251,
     252,   252,   253,   253,   253,   254,   254,   255,   256,   256,
     257,   258,   259,   259,   260,   261,   261,   262,   262,   262,
     263,   263,   263,   265,   264,   266,   266,   266,   267,   267,
     267,   267,   268,   268,   269,   269,   270,   270,   271,   271,
     272,   272,   273,   273,   274,   274,   275,   275,   276,   276,
     277,   278,   278,   279,   279,   280,   280,   281,   281,   282,
     283,   283,   284,   284,   284,   284,   284,   285,   285,   286,
     287,   287,   287,   287,   287,   288,   288,   288,   289,   290,
     291,   292,   292,   292,   292,   293,   293,   293,   294,   294,
     295,   295,   296,   297,   298
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     2,     1,     1,     2,     0,     9,     0,     1,
       3,     2,     1,     2,     1,     4,     1,     0,     1,     1,
       2,     2,     2,     2,     2,     2,     0,     1,     3,     1,
       2,     1,     1,     1,     3,     2,     1,     0,     1,     3,
       2,     0,     1,     1,     2,     0,     1,     4,     1,     3,
       1,     3,     1,     0,     1,     3,     3,     2,     1,     3,
       1,     3,     1,     3,     4,     7,     1,     4,     2,     2,
       3,     3,     6,     6,     1,     3,     1,     3,     3,     4,
       4,     1,     3,     1,     3,     1,     1,     1,     3,     0,
       3,     0,     1,     1,     3,     6,     0,     2,     3,     2,
       3,     1,     1,     3,     6,     1,     3,     2,     1,     1,
       5,     0,     1,     1,     3,     1,     2,     3,     4,     4,
       5,     4,     3,     3,     3,     3,     4,     3,     3,     1,
       2,     3,     5,     4,     0,     1,     0,     6,     1,     2,
       1,     1,     1,     3,     1,     3,     3,     1,     2,     2,
       2,     3,     0,     2,     1,     1,     1,     4,     4,     4,
       6,     6,     1,     4,     3,     1,     1,     3,     3,     3,
       5,     5,     3,     5,     5,     1,     3,     3,     1,     3,
       1,     1,     1,     1,     3,     3,     1,     3,     4,     7,
       1,     2,     1,     1,     3,     0,     3,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     3,     4,     2,     2,
       3,     3,     6,     6,     1,     1,     1,     1,     2,     1,
       1,     1,     1,     1,     1,     2,     2,     1,     1,     2,
       2,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     2,     1,     4,     4,     5,     4,     3,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     0,     1,     0,
       1,     0,     1,     1,     3,     1,     2,     1,     1,     1,
       1,     1,     3,     5,     1,     3,     1,     3,     1,     3,
       1,     3,     1,     3,     1,     1,     1,     1,     3,     1,
       1,     1,     2,     1,     1,     3,     5,     3,     1,     3,
       1,     3,     1,     3,     1,     3,     1,     3,     1,     2,
       2,     2,     2,     2,     3,     1,     1,     1,     1,     1,
       1,     1,     2,     1,     2,     3,     3,     1,     1,     1,
       3,     5,     1,     3,     3,     0,     1,     1,     1,     1,
       1,     1,     1,     0,     5,     2,     3,     5,     1,     2,
       2,     3,     1,     1,     3,     5,     4,     4,     1,     3,
       2,     3,     1,     3,     0,     1,     1,     2,     1,     3,
       1,     1,     3,     4,     4,     1,     3,     4,     4,     1,
       1,     3,     1,     4,     4,     1,     1,     1,     1,     1,
       0,     2,     1,     2,     2,     0,     2,     2,     3,     2,
       4,     0,     1,     1,     1,     0,     1,     1,     1,     1,
       0,     1,     1,     1,     1
};


enum { YYENOMEM = -2 };

#define yyerrok         (yyerrstatus = 0)
#define yyclearin       (yychar = YYEMPTY)

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab
#define YYNOMEM         goto yyexhaustedlab


#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)                                    \
  do                                                              \
    if (yychar == YYEMPTY)                                        \
      {                                                           \
        yychar = (Token);                                         \
        yylval = (Value);                                         \
        YYPOPSTACK (yylen);                                       \
        yystate = *yyssp;                                         \
        goto yybackup;                                            \
      }                                                           \
    else                                                          \
      {                                                           \
        yyerror (param, YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Backward compatibility with an undocumented macro.
   Use YYerror or YYUNDEF. */
#define YYERRCODE YYUNDEF


/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)                        \
do {                                            \
  if (yydebug)                                  \
    YYFPRINTF Args;                             \
} while (0)




# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value, param); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, void **param)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  YY_USE (param);
  if (!yyvaluep)
    return;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/*---------------------------.
| Print this symbol on YYO.  |
`---------------------------*/

static void
yy_symbol_print (FILE *yyo,
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, void **param)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  yy_symbol_value_print (yyo, yykind, yyvaluep, param);
  YYFPRINTF (yyo, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

static void
yy_stack_print (yy_state_t *yybottom, yy_state_t *yytop)
{
  YYFPRINTF (stderr, "Stack now");
  for (; yybottom <= yytop; yybottom++)
    {
      int yybot = *yybottom;
      YYFPRINTF (stderr, " %d", yybot);
    }
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)                            \
do {                                                            \
  if (yydebug)                                                  \
    yy_stack_print ((Bottom), (Top));                           \
} while (0)


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

static void
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp,
                 int yyrule, void **param)
{
  int yylno = yyrline[yyrule];
  int yynrhs = yyr2[yyrule];
  int yyi;
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %d):\n",
             yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      YYFPRINTF (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr,
                       YY_ACCESSING_SYMBOL (+yyssp[yyi + 1 - yynrhs]),
                       &yyvsp[(yyi + 1) - (yynrhs)], param);
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, Rule, param); \
} while (0)

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args) ((void) 0)
# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif






/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

static void
yydestruct (const char *yymsg,
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep, void **param)
{
  YY_USE (yyvaluep);
  YY_USE (param);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  switch (yykind)
    {
    case YYSYMBOL_TOK_jer_instruction: /* TOK_jer_instruction  */
#line 341 "asn1p_y.y"
            { asn1p_jer_release(((*yyvaluep).jer_instruction)); }
#line 2060 "asn1p_y.c"
        break;

    case YYSYMBOL_TOK_jer_control: /* TOK_jer_control  */
#line 344 "asn1p_y.y"
            { asn1p_jer_targets_free(((*yyvaluep).jer_targets)); }
#line 2066 "asn1p_y.c"
        break;

    case YYSYMBOL_optTag: /* optTag  */
#line 342 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 2072 "asn1p_y.c"
        break;

    case YYSYMBOL_optJerInstructions: /* optJerInstructions  */
#line 342 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 2078 "asn1p_y.c"
        break;

      default:
        break;
    }
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/* Lookahead token kind.  */
int yychar;

/* The semantic value of the lookahead symbol.  */
YYSTYPE yylval;
/* Number of syntax errors so far.  */
int yynerrs;




/*----------.
| yyparse.  |
`----------*/

int
yyparse (void **param)
{
    yy_state_fast_t yystate = 0;
    /* Number of tokens to shift before error messages enabled.  */
    int yyerrstatus = 0;

    /* Refer to the stacks through separate pointers, to allow yyoverflow
       to reallocate them elsewhere.  */

    /* Their size.  */
    YYPTRDIFF_T yystacksize = YYINITDEPTH;

    /* The state stack: array, bottom, top.  */
    yy_state_t yyssa[YYINITDEPTH];
    yy_state_t *yyss = yyssa;
    yy_state_t *yyssp = yyss;

    /* The semantic value stack: array, bottom, top.  */
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs = yyvsa;
    YYSTYPE *yyvsp = yyvs;

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;



#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY; /* Cause a token to be read.  */

  goto yysetstate;


/*------------------------------------------------------------.
| yynewstate -- push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
yynewstate:
  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;


/*--------------------------------------------------------------------.
| yysetstate -- set current state (the top of the stack) to yystate.  |
`--------------------------------------------------------------------*/
yysetstate:
  YYDPRINTF ((stderr, "Entering state %d\n", yystate));
  YY_ASSERT (0 <= yystate && yystate < YYNSTATES);
  YY_IGNORE_USELESS_CAST_BEGIN
  *yyssp = YY_CAST (yy_state_t, yystate);
  YY_IGNORE_USELESS_CAST_END
  YY_STACK_PRINT (yyss, yyssp);

  if (yyss + yystacksize - 1 <= yyssp)
#if !defined yyoverflow && !defined YYSTACK_RELOCATE
    YYNOMEM;
#else
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYPTRDIFF_T yysize = yyssp - yyss + 1;

# if defined yyoverflow
      {
        /* Give user a chance to reallocate the stack.  Use copies of
           these so that the &'s don't force the real ones into
           memory.  */
        yy_state_t *yyss1 = yyss;
        YYSTYPE *yyvs1 = yyvs;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
      }
# else /* defined YYSTACK_RELOCATE */
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
        YYNOMEM;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
        yystacksize = YYMAXDEPTH;

      {
        yy_state_t *yyss1 = yyss;
        union yyalloc *yyptr =
          YY_CAST (union yyalloc *,
                   YYSTACK_ALLOC (YY_CAST (YYSIZE_T, YYSTACK_BYTES (yystacksize))));
        if (! yyptr)
          YYNOMEM;
        YYSTACK_RELOCATE (yyss_alloc, yyss);
        YYSTACK_RELOCATE (yyvs_alloc, yyvs);
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;

      YY_IGNORE_USELESS_CAST_BEGIN
      YYDPRINTF ((stderr, "Stack size increased to %ld\n",
                  YY_CAST (long, yystacksize)));
      YY_IGNORE_USELESS_CAST_END

      if (yyss + yystacksize - 1 <= yyssp)
        YYABORT;
    }
#endif /* !defined yyoverflow && !defined YYSTACK_RELOCATE */


  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;


/*-----------.
| yybackup.  |
`-----------*/
yybackup:
  /* Do appropriate processing given the current state.  Read a
     lookahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to lookahead token.  */
  yyn = yypact[yystate];
  if (yypact_value_is_default (yyn))
    goto yydefault;

  /* Not known => get a lookahead token if don't already have one.  */

  /* YYCHAR is either empty, or end-of-input, or a valid lookahead.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token\n"));
      yychar = yylex ();
    }

  if (yychar <= YYEOF)
    {
      yychar = YYEOF;
      yytoken = YYSYMBOL_YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else if (yychar == YYerror)
    {
      /* The scanner already issued an error message, process directly
         to error recovery.  But do not keep the error token as
         lookahead, it is too special and may lead us to an endless
         loop in error recovery. */
      yychar = YYUNDEF;
      yytoken = YYSYMBOL_YYerror;
      goto yyerrlab1;
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yytable_value_is_error (yyn))
        goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the lookahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);
  yystate = yyn;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  /* Discard the shifted token.  */
  yychar = YYEMPTY;
  goto yynewstate;


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     '$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];


  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 2: /* ParsedGrammar: "UTF-8 byte order mark" ModuleList  */
#line 503 "asn1p_y.y"
                            {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2350 "asn1p_y.c"
    break;

  case 3: /* ParsedGrammar: ModuleList  */
#line 506 "asn1p_y.y"
                     {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2358 "asn1p_y.c"
    break;

  case 4: /* ModuleList: ModuleDefinition  */
#line 512 "asn1p_y.y"
                         {
		(yyval.a_grammar) = asn1p_new();
		checkmem((yyval.a_grammar));
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2368 "asn1p_y.c"
    break;

  case 5: /* ModuleList: ModuleList ModuleDefinition  */
#line 517 "asn1p_y.y"
                                      {
		(yyval.a_grammar) = (yyvsp[-1].a_grammar);
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2377 "asn1p_y.c"
    break;

  case 6: /* $@1: %empty  */
#line 534 "asn1p_y.y"
                    { currentModule = asn1p_module_new(); }
#line 2383 "asn1p_y.c"
    break;

  case 7: /* ModuleDefinition: TypeRefName $@1 optObjectIdentifier TOK_DEFINITIONS optModuleDefinitionFlags TOK_PPEQ TOK_BEGIN optModuleBody TOK_END  */
#line 539 "asn1p_y.y"
                        {

		(yyval.a_module) = currentModule;

		if((yyvsp[-1].a_module)) {
			asn1p_module_t tmp = *((yyval.a_module));
			*((yyval.a_module)) = *((yyvsp[-1].a_module));
            (yyval.a_module)->has_jer_prefix = tmp.has_jer_prefix;
			*((yyvsp[-1].a_module)) = tmp;
			asn1p_module_free((yyvsp[-1].a_module));
		} else {
			/* There's a chance that a module is just plain empty */
		}

		(yyval.a_module)->ModuleName = (yyvsp[-8].tv_str);
		(yyval.a_module)->module_oid = (yyvsp[-6].a_oid);
		(yyval.a_module)->module_flags = (yyvsp[-4].a_module_flags);
	}
#line 2406 "asn1p_y.c"
    break;

  case 8: /* optObjectIdentifier: %empty  */
#line 564 "asn1p_y.y"
        { (yyval.a_oid) = 0; }
#line 2412 "asn1p_y.c"
    break;

  case 9: /* optObjectIdentifier: ObjectIdentifier  */
#line 565 "asn1p_y.y"
                           { (yyval.a_oid) = (yyvsp[0].a_oid); }
#line 2418 "asn1p_y.c"
    break;

  case 10: /* ObjectIdentifier: '{' ObjectIdentifierBody '}'  */
#line 569 "asn1p_y.y"
                                     {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
	}
#line 2426 "asn1p_y.c"
    break;

  case 11: /* ObjectIdentifier: '{' '}'  */
#line 572 "asn1p_y.y"
                  {
		(yyval.a_oid) = asn1p_oid_new();
	}
#line 2434 "asn1p_y.c"
    break;

  case 12: /* ObjectIdentifierBody: ObjectIdentifierElement  */
#line 578 "asn1p_y.y"
                                {
		(yyval.a_oid) = asn1p_oid_new();
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2445 "asn1p_y.c"
    break;

  case 13: /* ObjectIdentifierBody: ObjectIdentifierBody ObjectIdentifierElement  */
#line 584 "asn1p_y.y"
                                                       {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2456 "asn1p_y.c"
    break;

  case 14: /* ObjectIdentifierElement: Identifier  */
#line 593 "asn1p_y.y"
                   {					/* iso */
		(yyval.a_oid_arc).name = (yyvsp[0].tv_str);
		(yyval.a_oid_arc).number = -1;
	}
#line 2465 "asn1p_y.c"
    break;

  case 15: /* ObjectIdentifierElement: Identifier '(' "number" ')'  */
#line 597 "asn1p_y.y"
                                        {		/* iso(1) */
		(yyval.a_oid_arc).name = (yyvsp[-3].tv_str);
		(yyval.a_oid_arc).number = (yyvsp[-1].a_int);
	}
#line 2474 "asn1p_y.c"
    break;

  case 16: /* ObjectIdentifierElement: "number"  */
#line 601 "asn1p_y.y"
                     {					/* 1 */
		(yyval.a_oid_arc).name = 0;
		(yyval.a_oid_arc).number = (yyvsp[0].a_int);
	}
#line 2483 "asn1p_y.c"
    break;

  case 17: /* optModuleDefinitionFlags: %empty  */
#line 611 "asn1p_y.y"
        { (yyval.a_module_flags) = MSF_NOFLAGS; }
#line 2489 "asn1p_y.c"
    break;

  case 18: /* optModuleDefinitionFlags: ModuleDefinitionFlags  */
#line 612 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2497 "asn1p_y.c"
    break;

  case 19: /* ModuleDefinitionFlags: ModuleDefinitionFlag  */
#line 621 "asn1p_y.y"
                             {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2505 "asn1p_y.c"
    break;

  case 20: /* ModuleDefinitionFlags: ModuleDefinitionFlags ModuleDefinitionFlag  */
#line 624 "asn1p_y.y"
                                                     {
		(yyval.a_module_flags) = (yyvsp[-1].a_module_flags) | (yyvsp[0].a_module_flags);
	}
#line 2513 "asn1p_y.c"
    break;

  case 21: /* ModuleDefinitionFlag: TOK_EXPLICIT TOK_TAGS  */
#line 633 "asn1p_y.y"
                              {
		(yyval.a_module_flags) = MSF_EXPLICIT_TAGS;
	}
#line 2521 "asn1p_y.c"
    break;

  case 22: /* ModuleDefinitionFlag: TOK_IMPLICIT TOK_TAGS  */
#line 636 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = MSF_IMPLICIT_TAGS;
	}
#line 2529 "asn1p_y.c"
    break;

  case 23: /* ModuleDefinitionFlag: TOK_AUTOMATIC TOK_TAGS  */
#line 639 "asn1p_y.y"
                                 {
		(yyval.a_module_flags) = MSF_AUTOMATIC_TAGS;
	}
#line 2537 "asn1p_y.c"
    break;

  case 24: /* ModuleDefinitionFlag: TOK_EXTENSIBILITY TOK_IMPLIED  */
#line 642 "asn1p_y.y"
                                        {
		(yyval.a_module_flags) = MSF_EXTENSIBILITY_IMPLIED;
	}
#line 2545 "asn1p_y.c"
    break;

  case 25: /* ModuleDefinitionFlag: TOK_capitalreference TOK_INSTRUCTIONS  */
#line 646 "asn1p_y.y"
                                                {
		/* X.680Amd1 specifies TAG and XER */
		if(strcmp((yyvsp[-1].tv_str), "TAG") == 0) {
		 	(yyval.a_module_flags) = MSF_TAG_INSTRUCTIONS;
		} else if(strcmp((yyvsp[-1].tv_str), "XER") == 0) {
		 	(yyval.a_module_flags) = MSF_XER_INSTRUCTIONS;
		} else if(strcmp((yyvsp[-1].tv_str), "JER") == 0) {
		 	(yyval.a_module_flags) = MSF_JER_INSTRUCTIONS;
		} else {
			fprintf(stderr,
				"WARNING: %s INSTRUCTIONS at %s:%d: "
				"Unrecognized encoding reference\n",
				(yyvsp[-1].tv_str), ASN_FILENAME, yylineno);
		 	(yyval.a_module_flags) = MSF_unk_INSTRUCTIONS;
		}
		free((yyvsp[-1].tv_str));
	}
#line 2567 "asn1p_y.c"
    break;

  case 26: /* optModuleBody: %empty  */
#line 669 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2573 "asn1p_y.c"
    break;

  case 27: /* optModuleBody: ModuleBody  */
#line 670 "asn1p_y.y"
                     {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2581 "asn1p_y.c"
    break;

  case 28: /* ModuleBody: optExports optImports AssignmentList  */
#line 679 "asn1p_y.y"
                                             {
		(yyval.a_module) = asn1p_module_new();
		AL_IMPORT((yyval.a_module), exports, (yyvsp[-2].a_module), xp_next);
		AL_IMPORT((yyval.a_module), imports, (yyvsp[-1].a_module), xp_next);
		asn1p_module_move_members((yyval.a_module), (yyvsp[0].a_module));

		asn1p_module_free((yyvsp[-2].a_module));
		asn1p_module_free((yyvsp[-1].a_module));
		asn1p_module_free((yyvsp[0].a_module));
	}
#line 2596 "asn1p_y.c"
    break;

  case 29: /* AssignmentList: Assignment  */
#line 692 "asn1p_y.y"
                   {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2604 "asn1p_y.c"
    break;

  case 30: /* AssignmentList: AssignmentList Assignment  */
#line 695 "asn1p_y.y"
                                    {
		if((yyvsp[-1].a_module)) {
			(yyval.a_module) = (yyvsp[-1].a_module);
		} else {
			(yyval.a_module) = (yyvsp[0].a_module);
			break;
		}
        asn1p_module_move_members((yyval.a_module), (yyvsp[0].a_module));
		asn1p_module_free((yyvsp[0].a_module));
	}
#line 2619 "asn1p_y.c"
    break;

  case 31: /* Assignment: DataTypeReference  */
#line 712 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2631 "asn1p_y.c"
    break;

  case 32: /* Assignment: ValueAssignment  */
#line 719 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2643 "asn1p_y.c"
    break;

  case 33: /* Assignment: ValueSetTypeAssignment  */
#line 733 "asn1p_y.y"
                                 {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2655 "asn1p_y.c"
    break;

  case 34: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference TOK_jer_control  */
#line 740 "asn1p_y.y"
                                                                {
        free((yyvsp[-1].tv_str));
        (yyval.a_module) = asn1p_module_new();
        checkmem((yyval.a_module));
        (yyval.a_module)->jer_targets = (yyvsp[0].jer_targets);
    }
#line 2666 "asn1p_y.c"
    break;

  case 35: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference  */
#line 746 "asn1p_y.y"
                                                    {
		fprintf(stderr,
			"WARNING: ENCODING-CONTROL %s "
			"specification at %s:%d ignored\n",
			(yyvsp[0].tv_str), ASN_FILENAME, yylineno);
		free((yyvsp[0].tv_str));
		(yyval.a_module) = 0;
	}
#line 2679 "asn1p_y.c"
    break;

  case 36: /* Assignment: BasicString  */
#line 758 "asn1p_y.y"
                      {
		return asn1p_report(
			"Attempt to redefine a standard basic string type, "
			"please comment out or remove this type redefinition.");
	}
#line 2689 "asn1p_y.c"
    break;

  case 37: /* optImports: %empty  */
#line 771 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2695 "asn1p_y.c"
    break;

  case 39: /* ImportsDefinition: TOK_IMPORTS optImportsBundleSet ';'  */
#line 775 "asn1p_y.y"
                                            {
		if(!saved_aid && 0)
			return asn1p_report("Unterminated IMPORTS FROM, "
					"expected semicolon ';'");
		saved_aid = 0;
		(yyval.a_module) = (yyvsp[-1].a_module);
	}
#line 2707 "asn1p_y.c"
    break;

  case 40: /* ImportsDefinition: TOK_IMPORTS TOK_FROM  */
#line 785 "asn1p_y.y"
                                         {
		return asn1p_report("Empty IMPORTS list");
	}
#line 2715 "asn1p_y.c"
    break;

  case 41: /* optImportsBundleSet: %empty  */
#line 791 "asn1p_y.y"
        { (yyval.a_module) = asn1p_module_new(); }
#line 2721 "asn1p_y.c"
    break;

  case 43: /* ImportsBundleSet: ImportsBundle  */
#line 795 "asn1p_y.y"
                      {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2731 "asn1p_y.c"
    break;

  case 44: /* ImportsBundleSet: ImportsBundleSet ImportsBundle  */
#line 800 "asn1p_y.y"
                                         {
		(yyval.a_module) = (yyvsp[-1].a_module);
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2740 "asn1p_y.c"
    break;

  case 45: /* AssignedIdentifier: %empty  */
#line 807 "asn1p_y.y"
        { memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid))); }
#line 2746 "asn1p_y.c"
    break;

  case 46: /* AssignedIdentifier: ObjectIdentifier  */
#line 808 "asn1p_y.y"
                           {
		if((yyvsp[0].a_oid) && (yyvsp[0].a_oid)->arcs_count == 0) {
			asn1p_oid_free((yyvsp[0].a_oid));
			(yyval.a_aid).oid = 0;
		} else {
			(yyval.a_aid).oid = (yyvsp[0].a_oid);
		}
	}
#line 2759 "asn1p_y.c"
    break;

  case 47: /* ImportsBundle: ImportsList TOK_FROM TypeRefName AssignedIdentifier  */
#line 819 "asn1p_y.y"
                                                            {
		(yyval.a_xports) = (yyvsp[-3].a_xports);
		(yyval.a_xports)->fromModuleName = (yyvsp[-1].tv_str);
		(yyval.a_xports)->identifier = (yyvsp[0].a_aid);
		/* This stupid thing is used for look-back hack. */
		saved_aid = (yyval.a_xports)->identifier.oid ? 0 : &((yyval.a_xports)->identifier);
		checkmem((yyval.a_xports));
	}
#line 2772 "asn1p_y.c"
    break;

  case 48: /* ImportsList: ImportsElement  */
#line 830 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2782 "asn1p_y.c"
    break;

  case 49: /* ImportsList: ImportsList ',' ImportsElement  */
#line 835 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2791 "asn1p_y.c"
    break;

  case 50: /* ImportsElement: TypeRefName  */
#line 842 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2802 "asn1p_y.c"
    break;

  case 51: /* ImportsElement: TypeRefName '{' '}'  */
#line 848 "asn1p_y.y"
                              {		/* Completely equivalent to above */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2813 "asn1p_y.c"
    break;

  case 52: /* ImportsElement: Identifier  */
#line 854 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2824 "asn1p_y.c"
    break;

  case 53: /* optExports: %empty  */
#line 864 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2830 "asn1p_y.c"
    break;

  case 54: /* optExports: ExportsDefinition  */
#line 865 "asn1p_y.y"
                            {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		if((yyvsp[0].a_xports)) {
			TQ_ADD(&((yyval.a_module)->exports), (yyvsp[0].a_xports), xp_next);
		} else {
			/* "EXPORTS ALL;" */
		}
	}
#line 2844 "asn1p_y.c"
    break;

  case 55: /* ExportsDefinition: TOK_EXPORTS ExportsBody ';'  */
#line 877 "asn1p_y.y"
                                    {
		(yyval.a_xports) = (yyvsp[-1].a_xports);
	}
#line 2852 "asn1p_y.c"
    break;

  case 56: /* ExportsDefinition: TOK_EXPORTS TOK_ALL ';'  */
#line 880 "asn1p_y.y"
                                  {
		(yyval.a_xports) = 0;
	}
#line 2860 "asn1p_y.c"
    break;

  case 57: /* ExportsDefinition: TOK_EXPORTS ';'  */
#line 883 "asn1p_y.y"
                          {
		/* Empty EXPORTS clause effectively prohibits export. */
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
	}
#line 2870 "asn1p_y.c"
    break;

  case 58: /* ExportsBody: ExportsElement  */
#line 891 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		assert((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2880 "asn1p_y.c"
    break;

  case 59: /* ExportsBody: ExportsBody ',' ExportsElement  */
#line 896 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2889 "asn1p_y.c"
    break;

  case 60: /* ExportsElement: TypeRefName  */
#line 903 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2900 "asn1p_y.c"
    break;

  case 61: /* ExportsElement: TypeRefName '{' '}'  */
#line 909 "asn1p_y.y"
                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2911 "asn1p_y.c"
    break;

  case 62: /* ExportsElement: Identifier  */
#line 915 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2922 "asn1p_y.c"
    break;

  case 63: /* ValueSet: '{' VSElementSetSpecs '}'  */
#line 924 "asn1p_y.y"
                                    { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 2928 "asn1p_y.c"
    break;

  case 64: /* ValueSetTypeAssignment: TypeRefName Type TOK_PPEQ ValueSet  */
#line 927 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUESET;
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
	}
#line 2941 "asn1p_y.c"
    break;

  case 65: /* ValueSetTypeAssignment: TypeRefName '{' ParameterArgumentList '}' Type TOK_PPEQ ValueSet  */
#line 935 "asn1p_y.y"
                                                                           {
		/* X.680 16.8: the value set is a subtype constraint on Type. */
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-6].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-4].a_plist);
		(yyval.a_expr)->_mark |= TM_VALUESET_TEMPLATE;
		name_line((yyval.a_expr), (yyvsp[-6].tv_str));
		if((yyval.a_expr)->constraints) {
			asn1p_constraint_t *prior = (yyval.a_expr)->constraints;
			CONSTRAINT_INSERT((yyval.a_expr)->constraints, ACT_CA_SET, prior, (yyvsp[0].a_constr));
		} else {
			(yyval.a_expr)->constraints = asn1p_constraint_new(yylineno, currentModule);
			checkmem((yyval.a_expr)->constraints);
			(yyval.a_expr)->constraints->type = ACT_CA_SET;
			checkmem(asn1p_constraint_insert((yyval.a_expr)->constraints, (yyvsp[0].a_constr)) == 0);
		}
	}
#line 2963 "asn1p_y.c"
    break;

  case 66: /* DefinedType: ComplexTypeReference  */
#line 965 "asn1p_y.y"
                             {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2975 "asn1p_y.c"
    break;

  case 67: /* DefinedType: ComplexTypeReference '{' ActualParameterList '}'  */
#line 975 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[-3].a_ref);
		(yyval.a_expr)->rhs_pspecs = (yyvsp[-1].a_expr);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2988 "asn1p_y.c"
    break;

  case 68: /* DefinedType: ComplexTypeReference TOK_tuple  */
#line 983 "asn1p_y.y"
                                         {
		asn1p_expr_t *list = NEW_EXPR();
		asn1p_expr_t *p1 = NEW_EXPR();
		asn1p_expr_t *p2 = NEW_EXPR();
		checkmem(list);
		checkmem(p1);
		checkmem(p2);
		p1->Identifier = strdup("?");
		p1->expr_type = A1TC_REFERENCE;
		p1->meta_type = AMT_VALUE;
		p1->value = asn1p_value_fromint(((yyvsp[0].a_int) >> 4) & 0x7);
		checkmem(p1->value);
		p2->Identifier = strdup("?");
		p2->expr_type = A1TC_REFERENCE;
		p2->meta_type = AMT_VALUE;
		p2->value = asn1p_value_fromint((yyvsp[0].a_int) & 0xf);
		checkmem(p2->value);
		asn1p_expr_add(list, p1);
		asn1p_expr_add(list, p2);
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->rhs_pspecs = list;
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3019 "asn1p_y.c"
    break;

  case 69: /* DefinedType: ComplexTypeReference TOK_quadruple  */
#line 1009 "asn1p_y.y"
                                             {
		asn1p_expr_t *list = NEW_EXPR();
		int i;
		checkmem(list);
		for(i = 3; i >= 0; i--) {
			asn1p_expr_t *p = NEW_EXPR();
			checkmem(p);
			p->Identifier = strdup("?");
			p->expr_type = A1TC_REFERENCE;
			p->meta_type = AMT_VALUE;
			p->value = asn1p_value_fromint(((yyvsp[0].a_int) >> (i * 8)) & 0xff);
			checkmem(p->value);
			asn1p_expr_add(list, p);
		}
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->rhs_pspecs = list;
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3045 "asn1p_y.c"
    break;

  case 70: /* DataTypeReference: TypeRefName TOK_PPEQ Type  */
#line 1042 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type);
		assert((yyval.a_expr)->meta_type);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3057 "asn1p_y.c"
    break;

  case 71: /* DataTypeReference: TypeRefName TOK_PPEQ ObjectClass  */
#line 1049 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3069 "asn1p_y.c"
    break;

  case 72: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ Type  */
#line 1066 "asn1p_y.y"
                                                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
		name_line((yyval.a_expr), (yyvsp[-5].tv_str));
	}
#line 3080 "asn1p_y.c"
    break;

  case 73: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ ObjectClass  */
#line 1073 "asn1p_y.y"
                                                                         {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
		name_line((yyval.a_expr), (yyvsp[-5].tv_str));
	}
#line 3091 "asn1p_y.c"
    break;

  case 74: /* ParameterArgumentList: ParameterArgumentName  */
#line 1082 "asn1p_y.y"
                              {
		int ret;
		(yyval.a_plist) = asn1p_paramlist_new(yylineno);
		checkmem((yyval.a_plist));
		ret = asn1p_paramlist_add_param_expr((yyval.a_plist),
			(yyvsp[0].a_parg).governor, (yyvsp[0].a_parg).governor_expr, (yyvsp[0].a_parg).argument);
		checkmem(ret == 0);
		asn1p_ref_free((yyvsp[0].a_parg).governor);
		asn1p_expr_free((yyvsp[0].a_parg).governor_expr);
		free((yyvsp[0].a_parg).argument);
	}
#line 3107 "asn1p_y.c"
    break;

  case 75: /* ParameterArgumentList: ParameterArgumentList ',' ParameterArgumentName  */
#line 1093 "asn1p_y.y"
                                                          {
		int ret;
		(yyval.a_plist) = (yyvsp[-2].a_plist);
		ret = asn1p_paramlist_add_param_expr((yyval.a_plist),
			(yyvsp[0].a_parg).governor, (yyvsp[0].a_parg).governor_expr, (yyvsp[0].a_parg).argument);
		checkmem(ret == 0);
		asn1p_ref_free((yyvsp[0].a_parg).governor);
		asn1p_expr_free((yyvsp[0].a_parg).governor_expr);
		free((yyvsp[0].a_parg).argument);
	}
#line 3122 "asn1p_y.c"
    break;

  case 76: /* ParameterArgumentName: TypeRefName  */
#line 1106 "asn1p_y.y"
                    {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = NULL;
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3132 "asn1p_y.c"
    break;

  case 77: /* ParameterArgumentName: UntaggedType ':' Identifier  */
#line 1111 "asn1p_y.y"
                                      {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3142 "asn1p_y.c"
    break;

  case 78: /* ParameterArgumentName: UntaggedType ':' TypeRefName  */
#line 1116 "asn1p_y.y"
                                       {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3152 "asn1p_y.c"
    break;

  case 79: /* ParameterArgumentName: Tag UntaggedType ':' Identifier  */
#line 1121 "asn1p_y.y"
                                          {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3163 "asn1p_y.c"
    break;

  case 80: /* ParameterArgumentName: Tag UntaggedType ':' TypeRefName  */
#line 1127 "asn1p_y.y"
                                           {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3174 "asn1p_y.c"
    break;

  case 81: /* ActualParameterList: ActualParameter  */
#line 1136 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3184 "asn1p_y.c"
    break;

  case 82: /* ActualParameterList: ActualParameterList ',' ActualParameter  */
#line 1141 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3193 "asn1p_y.c"
    break;

  case 84: /* ActualParameter: Tag optJerInstructions UntaggedType  */
#line 1149 "asn1p_y.y"
                                              {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->tag = (yyvsp[-2].a_tag);
		(yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
	}
#line 3204 "asn1p_y.c"
    break;

  case 85: /* ActualParameter: TagBeforeTag  */
#line 1155 "asn1p_y.y"
                       {
		YYABORT;
	}
#line 3212 "asn1p_y.c"
    break;

  case 86: /* ActualParameter: SimpleValue  */
#line 1158 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3225 "asn1p_y.c"
    break;

  case 87: /* ActualParameter: DefinedValue  */
#line 1166 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3238 "asn1p_y.c"
    break;

  case 88: /* ActualParameter: Identifier ':' Value  */
#line 1174 "asn1p_y.y"
                               {
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		asn1p_value_t *cv = asn1p_value_fromint(0);
		checkmem(cv);
		cv->type = ATV_CHOICE_IDENTIFIER;
		cv->value.choice_identifier.identifier = (yyvsp[-2].tv_str);
		cv->value.choice_identifier.value = (yyvsp[0].a_value);
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = cv;
	}
#line 3257 "asn1p_y.c"
    break;

  case 89: /* $@2: %empty  */
#line 1188 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 3263 "asn1p_y.c"
    break;

  case 90: /* ActualParameter: '{' $@2 Opaque  */
#line 1188 "asn1p_y.y"
                                                               {
		/* Value (constructed) or ValueSet / ObjectSet: resolved by governor */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_expr)->value);
		(yyval.a_expr)->value->type = ATV_UNPARSED;
		checkmem(asn1p_value_blank_comments((yyval.a_expr)->value) == 0);
	}
#line 3280 "asn1p_y.c"
    break;

  case 91: /* optComponentTypeLists: %empty  */
#line 1217 "asn1p_y.y"
        { (yyval.a_expr) = NEW_EXPR(); }
#line 3286 "asn1p_y.c"
    break;

  case 92: /* optComponentTypeLists: ComponentTypeLists  */
#line 1218 "asn1p_y.y"
                             { (yyval.a_expr) = (yyvsp[0].a_expr); }
#line 3292 "asn1p_y.c"
    break;

  case 93: /* ComponentTypeLists: ComponentType  */
#line 1221 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3302 "asn1p_y.c"
    break;

  case 94: /* ComponentTypeLists: ComponentTypeLists ',' ComponentType  */
#line 1226 "asn1p_y.y"
                                               {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type != A1TC_EXTENSIBLE
		   && check_version_number((yyval.a_expr), -1))
			YYABORT;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3314 "asn1p_y.c"
    break;

  case 95: /* ComponentTypeLists: ComponentTypeLists ',' TOK_VBracketLeft optVersionNumber ComponentTypeLists TOK_VBracketRight  */
#line 1233 "asn1p_y.y"
                                                                                                        {
		(yyval.a_expr) = (yyvsp[-5].a_expr);
		if(check_version_number((yyval.a_expr), (yyvsp[-2].a_int)))
			YYABORT;
		(yyvsp[-1].a_expr)->meta_type = AMT_TYPE;
		(yyvsp[-1].a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyvsp[-1].a_expr)->marker.flags |= EM_OPTIONAL;
		(yyvsp[-1].a_expr)->ext_version = (yyvsp[-2].a_int) < 0 ? -1 : (yyvsp[-2].a_int);
		asn1p_expr_add((yyval.a_expr), (yyvsp[-1].a_expr));
	}
#line 3329 "asn1p_y.c"
    break;

  case 96: /* optVersionNumber: %empty  */
#line 1247 "asn1p_y.y"
        { (yyval.a_int) = -1; }
#line 3335 "asn1p_y.c"
    break;

  case 97: /* optVersionNumber: "number" ':'  */
#line 1248 "asn1p_y.y"
                         { (yyval.a_int) = (yyvsp[-1].a_int); }
#line 3341 "asn1p_y.c"
    break;

  case 98: /* ComponentType: Identifier MaybeIndirectTaggedType optMarker  */
#line 1252 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3354 "asn1p_y.c"
    break;

  case 99: /* ComponentType: MaybeIndirectTaggedType optMarker  */
#line 1260 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3365 "asn1p_y.c"
    break;

  case 100: /* ComponentType: TOK_COMPONENTS TOK_OF MaybeIndirectTaggedType  */
#line 1266 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->meta_type = (yyvsp[0].a_expr)->meta_type;
		(yyval.a_expr)->expr_type = A1TC_COMPONENTS_OF;
		(yyval.a_expr)->_lineno = (yyvsp[0].a_expr)->_lineno = (yyvsp[-1].a_int);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3378 "asn1p_y.c"
    break;

  case 101: /* ComponentType: ExtensionAndException  */
#line 1274 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3386 "asn1p_y.c"
    break;

  case 102: /* AlternativeTypeLists: AlternativeType  */
#line 1280 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3396 "asn1p_y.c"
    break;

  case 103: /* AlternativeTypeLists: AlternativeTypeLists ',' AlternativeType  */
#line 1285 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type != A1TC_EXTENSIBLE
		   && check_version_number((yyval.a_expr), -1))
			YYABORT;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3408 "asn1p_y.c"
    break;

  case 104: /* AlternativeTypeLists: AlternativeTypeLists ',' TOK_VBracketLeft optVersionNumber AlternativeGroupTypes TOK_VBracketRight  */
#line 1296 "asn1p_y.y"
                                                                                                             {
		asn1p_expr_t *m;
		(yyval.a_expr) = (yyvsp[-5].a_expr);
		if((yyval.a_expr)->ext_markers != 1) {
			fprintf(stderr, "ERROR: a [[ ]] group of a CHOICE at "
				"line %d is not among the extension additions "
				"(X.680 29.1)\n", (yyvsp[-1].a_expr)->_lineno);
			YYABORT;
		}
		if(check_version_number((yyval.a_expr), (yyvsp[-2].a_int)))
			YYABORT;
		while((m = TQ_REMOVE(&((yyvsp[-1].a_expr)->members), next))) {
			m->ext_version = (yyvsp[-2].a_int) < 0 ? 0 : (yyvsp[-2].a_int);
			asn1p_expr_add((yyval.a_expr), m);
		}
		asn1p_expr_free((yyvsp[-1].a_expr));
	}
#line 3430 "asn1p_y.c"
    break;

  case 105: /* AlternativeGroupTypes: AlternativeType  */
#line 1316 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		if((yyvsp[0].a_expr)->expr_type == A1TC_EXTENSIBLE) {
			fprintf(stderr, "ERROR: \"...\" in a [[ ]] group at "
				"line %d (X.680 29.1)\n", (yyvsp[0].a_expr)->_lineno);
			YYABORT;
		}
		(yyval.a_expr)->_lineno = (yyvsp[0].a_expr)->_lineno;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3446 "asn1p_y.c"
    break;

  case 106: /* AlternativeGroupTypes: AlternativeGroupTypes ',' AlternativeType  */
#line 1327 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type == A1TC_EXTENSIBLE) {
			fprintf(stderr, "ERROR: \"...\" in a [[ ]] group at "
				"line %d (X.680 29.1)\n", (yyvsp[0].a_expr)->_lineno);
			YYABORT;
		}
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3460 "asn1p_y.c"
    break;

  case 107: /* AlternativeType: Identifier MaybeIndirectTaggedType  */
#line 1339 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		name_line((yyval.a_expr), (yyvsp[-1].tv_str));
	}
#line 3471 "asn1p_y.c"
    break;

  case 108: /* AlternativeType: ExtensionAndException  */
#line 1345 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3479 "asn1p_y.c"
    break;

  case 109: /* AlternativeType: MaybeIndirectTaggedType  */
#line 1348 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3488 "asn1p_y.c"
    break;

  case 110: /* ObjectClass: TOK_CLASS '{' FieldSpec '}' optWithSyntax  */
#line 1355 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		checkmem((yyval.a_expr));
		(yyval.a_expr)->with_syntax = (yyvsp[0].a_wsynt);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 3500 "asn1p_y.c"
    break;

  case 111: /* optUNIQUE: %empty  */
#line 1365 "asn1p_y.y"
        { (yyval.a_int) = 0; }
#line 3506 "asn1p_y.c"
    break;

  case 112: /* optUNIQUE: TOK_UNIQUE  */
#line 1366 "asn1p_y.y"
                     { (yyval.a_int) = 1; }
#line 3512 "asn1p_y.c"
    break;

  case 113: /* FieldSpec: ClassField  */
#line 1370 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_CLASSDEF;
		(yyval.a_expr)->meta_type = AMT_OBJECTCLASS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3524 "asn1p_y.c"
    break;

  case 114: /* FieldSpec: FieldSpec ',' ClassField  */
#line 1377 "asn1p_y.y"
                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3533 "asn1p_y.c"
    break;

  case 115: /* ClassField: TOK_typefieldreference  */
#line 1387 "asn1p_y.y"
                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		name_line((yyval.a_expr), (yyvsp[0].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_NOMARK;
		(yyval.a_expr)->marker.default_value = 0;
	}
#line 3548 "asn1p_y.c"
    break;

  case 116: /* ClassField: TOK_typefieldreference TOK_OPTIONAL  */
#line 1397 "asn1p_y.y"
                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		name_line((yyval.a_expr), (yyvsp[-1].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_expr)->marker.default_value = 0;
	}
#line 3563 "asn1p_y.c"
    break;

  case 117: /* ClassField: TOK_typefieldreference TOK_DEFAULT Type  */
#line 1408 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_DEFAULT;
		(yyval.a_expr)->marker.default_value = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_expr)->marker.default_value);
	}
#line 3579 "asn1p_y.c"
    break;

  case 118: /* ClassField: TOK_valuefieldreference Type optUNIQUE optMarker  */
#line 1421 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		(yyval.a_expr)->unique = (yyvsp[-1].a_int);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		asn1p_expr_add((yyval.a_expr), (yyvsp[-2].a_expr));
	}
#line 3594 "asn1p_y.c"
    break;

  case 119: /* ClassField: TOK_valuefieldreference TOK_capitalreference TOK_UNIQUE optMarker  */
#line 1437 "asn1p_y.y"
                                                                            {
		int ret;
		asn1p_expr_t *tref = NEW_EXPR();
		checkmem(tref);
		tref->reference = asn1p_ref_new(yylineno, currentModule);
		checkmem(tref->reference);
		ret = asn1p_ref_add_component(tref->reference, (yyvsp[-2].tv_str), RLT_CAPITALS);
		checkmem(ret == 0);
		free((yyvsp[-2].tv_str));
		tref->expr_type = A1TC_REFERENCE;
		tref->meta_type = AMT_TYPEREF;
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		(yyval.a_expr)->unique = 1;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		asn1p_expr_add((yyval.a_expr), tref);
	}
#line 3620 "asn1p_y.c"
    break;

  case 120: /* ClassField: TOK_valuefieldreference TOK_capitalreference ManyConstraints optUNIQUE optMarker  */
#line 1463 "asn1p_y.y"
                                                                                           {
		int ret;
		asn1p_expr_t *tref = NEW_EXPR();
		checkmem(tref);
		tref->reference = asn1p_ref_new(yylineno, currentModule);
		checkmem(tref->reference);
		ret = asn1p_ref_add_component(tref->reference, (yyvsp[-3].tv_str), RLT_CAPITALS);
		checkmem(ret == 0);
		free((yyvsp[-3].tv_str));
		tref->expr_type = A1TC_REFERENCE;
		tref->meta_type = AMT_TYPEREF;
		tref->constraints = (yyvsp[-2].a_constr);
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-4].tv_str);
		name_line((yyval.a_expr), (yyvsp[-4].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		(yyval.a_expr)->unique = (yyvsp[-1].a_int);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		asn1p_expr_add((yyval.a_expr), tref);
	}
#line 3647 "asn1p_y.c"
    break;

  case 121: /* ClassField: TOK_valuefieldreference ClassFieldTypeRef optUNIQUE optMarker  */
#line 1492 "asn1p_y.y"
                                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		(yyval.a_expr)->unique = (yyvsp[-1].a_int);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		asn1p_expr_add((yyval.a_expr), (yyvsp[-2].a_expr));
	}
#line 3663 "asn1p_y.c"
    break;

  case 122: /* ClassField: TOK_valuefieldreference FieldName optMarker  */
#line 1505 "asn1p_y.y"
                                                      {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3677 "asn1p_y.c"
    break;

  case 123: /* ClassField: TOK_valuefieldreference DefinedObjectClass optMarker  */
#line 1516 "asn1p_y.y"
                                                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_OFS;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3692 "asn1p_y.c"
    break;

  case 124: /* ClassField: TOK_typefieldreference FieldName optMarker  */
#line 1528 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVSFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3706 "asn1p_y.c"
    break;

  case 125: /* ClassField: TOK_typefieldreference Type optMarker  */
#line 1539 "asn1p_y.y"
                                                {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVSFS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[-1].a_expr));
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3721 "asn1p_y.c"
    break;

  case 126: /* ClassField: TOK_typefieldreference TOK_capitalreference ManyConstraints optMarker  */
#line 1551 "asn1p_y.y"
                                                                                {
		int ret;
		asn1p_expr_t *tref = NEW_EXPR();
		checkmem(tref);
		tref->reference = asn1p_ref_new(yylineno, currentModule);
		checkmem(tref->reference);
		ret = asn1p_ref_add_component(tref->reference, (yyvsp[-2].tv_str), RLT_CAPITALS);
		checkmem(ret == 0);
		free((yyvsp[-2].tv_str));
		tref->expr_type = A1TC_REFERENCE;
		tref->meta_type = AMT_TYPEREF;
		tref->constraints = (yyvsp[-1].a_constr);
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVSFS;
		asn1p_expr_add((yyval.a_expr), tref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3747 "asn1p_y.c"
    break;

  case 127: /* ClassField: TOK_typefieldreference ClassFieldTypeRef optMarker  */
#line 1574 "asn1p_y.y"
                                                             {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVSFS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[-1].a_expr));
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3762 "asn1p_y.c"
    break;

  case 128: /* ClassField: TOK_typefieldreference DefinedObjectClass optMarker  */
#line 1586 "asn1p_y.y"
                                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_OSFS;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3777 "asn1p_y.c"
    break;

  case 130: /* ClassFieldTypeRef: ClassFieldTypeRef0 ManyConstraints  */
#line 1600 "asn1p_y.y"
                                             {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 3786 "asn1p_y.c"
    break;

  case 131: /* ClassFieldTypeRef0: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1607 "asn1p_y.y"
                                                             {
		int ret;
		asn1p_ref_t *ref = (yyvsp[0].a_ref);
		ret = asn1p_ref_add_component(ref, (yyvsp[-2].tv_str), RLT_CAPITALS);
		free((yyvsp[-2].tv_str));
		checkmem(ret == 0);
		/* Move the last element in front, as ComplexTypeReference does */
		{
			struct asn1p_ref_component_s tmp_comp;
			tmp_comp = ref->components[ref->comp_count-1];
			memmove(&ref->components[1], &ref->components[0],
				sizeof(ref->components[0]) * (ref->comp_count - 1));
			ref->components[0] = tmp_comp;
		}
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = ref;
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3811 "asn1p_y.c"
    break;

  case 132: /* ClassFieldTypeRef0: TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1627 "asn1p_y.y"
                                                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_expr)->reference);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3824 "asn1p_y.c"
    break;

  case 133: /* ClassFieldTypeRef0: TOK_capitalreference '{' ActualParameterList '}'  */
#line 1635 "asn1p_y.y"
                                                           {
		int ret;
		asn1p_ref_t *ref = asn1p_ref_new(yylineno, currentModule);
		checkmem(ref);
		ret = asn1p_ref_add_component(ref, (yyvsp[-3].tv_str), RLT_CAPITALS);
		free((yyvsp[-3].tv_str));
		checkmem(ret == 0);
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = ref;
		(yyval.a_expr)->rhs_pspecs = (yyvsp[-1].a_expr);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3843 "asn1p_y.c"
    break;

  case 134: /* optWithSyntax: %empty  */
#line 1652 "asn1p_y.y"
        { (yyval.a_wsynt) = 0; }
#line 3849 "asn1p_y.c"
    break;

  case 135: /* optWithSyntax: WithSyntax  */
#line 1653 "asn1p_y.y"
                     {
		(yyval.a_wsynt) = (yyvsp[0].a_wsynt);
	}
#line 3857 "asn1p_y.c"
    break;

  case 136: /* $@3: %empty  */
#line 1660 "asn1p_y.y"
                { asn1p_lexer_hack_enable_with_syntax(); }
#line 3863 "asn1p_y.c"
    break;

  case 137: /* WithSyntax: TOK_WITH TOK_SYNTAX '{' $@3 WithSyntaxList '}'  */
#line 1662 "asn1p_y.y"
                    {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
	}
#line 3871 "asn1p_y.c"
    break;

  case 138: /* WithSyntaxList: WithSyntaxToken  */
#line 1668 "asn1p_y.y"
                        {
		(yyval.a_wsynt) = asn1p_wsyntx_new();
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3880 "asn1p_y.c"
    break;

  case 139: /* WithSyntaxList: WithSyntaxList WithSyntaxToken  */
#line 1672 "asn1p_y.y"
                                         {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3889 "asn1p_y.c"
    break;

  case 140: /* WithSyntaxToken: TOK_whitespace  */
#line 1679 "asn1p_y.y"
                       {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_opaque).buf, 0);
		(yyval.a_wchunk)->type = WC_WHITESPACE;
	}
#line 3898 "asn1p_y.c"
    break;

  case 141: /* WithSyntaxToken: TOK_Literal  */
#line 1683 "asn1p_y.y"
                      {
		if(wsyntx_reserved_word((yyvsp[0].tv_str)))
		{
			fprintf(stderr, "ERROR: \"%s\" at line %d is a reserved word which "
				"must not be a literal of WITH SYNTAX\n", (yyvsp[0].tv_str), yylineno);
			return asn1p_report("Forbidden WITH SYNTAX literal (X.681 10.6)");
		}
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_str), 0);
	}
#line 3912 "asn1p_y.c"
    break;

  case 142: /* WithSyntaxToken: PrimitiveFieldReference  */
#line 1692 "asn1p_y.y"
                                  {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].a_refcomp).name, 0);
		(yyval.a_wchunk)->type = WC_FIELD;
	}
#line 3921 "asn1p_y.c"
    break;

  case 143: /* WithSyntaxToken: '[' WithSyntaxList ']'  */
#line 1696 "asn1p_y.y"
                                 {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromsyntax((yyvsp[-1].a_wsynt));
	}
#line 3929 "asn1p_y.c"
    break;

  case 144: /* ExtensionAndException: "..."  */
#line 1702 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3942 "asn1p_y.c"
    break;

  case 145: /* ExtensionAndException: "..." '!' DefinedValue  */
#line 1710 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3956 "asn1p_y.c"
    break;

  case 146: /* ExtensionAndException: "..." '!' SignedNumber  */
#line 1719 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3970 "asn1p_y.c"
    break;

  case 148: /* TaggedType: optTag UntaggedType  */
#line 1733 "asn1p_y.y"
                        {
        (yyval.a_expr) = (yyvsp[0].a_expr);
        (yyval.a_expr)->tag = (yyvsp[-1].a_prefix).tag;
        (yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
    }
#line 3981 "asn1p_y.c"
    break;

  case 149: /* DefinedUntaggedType: DefinedType optManyConstraints  */
#line 1742 "asn1p_y.y"
                                       {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		/*
		 * Outer constraint for SEQUENCE OF and SET OF applies
		 * to the inner type.
		 */
		if((yyval.a_expr)->expr_type == ASN_CONSTR_SEQUENCE_OF
		|| (yyval.a_expr)->expr_type == ASN_CONSTR_SET_OF) {
			ASSIGN_INNER_CONSTRAINTS(TQ_FIRST(&((yyval.a_expr)->members)), (yyvsp[0].a_constr));
		} else {
			if((yyval.a_expr)->constraints) {
				assert(!(yyvsp[0].a_constr));
				/* Check this : optManyConstraints is not used ?! */
				asn1p_constraint_free((yyvsp[0].a_constr));
			} else {
				(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
			}
		}
	}
#line 4005 "asn1p_y.c"
    break;

  case 150: /* UntaggedType: TypeDeclaration optManyConstraints  */
#line 1764 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		/*
		 * Outer constraint for SEQUENCE OF and SET OF applies
		 * to the inner type.
		 */
		if((yyval.a_expr)->expr_type == ASN_CONSTR_SEQUENCE_OF
		|| (yyval.a_expr)->expr_type == ASN_CONSTR_SET_OF) {
			ASSIGN_INNER_CONSTRAINTS(TQ_FIRST(&((yyval.a_expr)->members)), (yyvsp[0].a_constr));
		} else {
			if((yyval.a_expr)->constraints) {
				assert(!(yyvsp[0].a_constr));
				/* Check this : optManyConstraints is not used ?! */
				asn1p_constraint_free((yyvsp[0].a_constr));
			} else {
				(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
			}
		}
	}
#line 4029 "asn1p_y.c"
    break;

  case 151: /* MaybeIndirectTaggedType: optTag MaybeIndirectTypeDeclaration optManyConstraints  */
#line 1786 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyval.a_expr)->tag = (yyvsp[-2].a_prefix).tag;
        (yyval.a_expr)->jer_base64 = (yyvsp[-2].a_prefix).base64;
        (yyval.a_expr)->jer_prefix = (yyvsp[-2].a_prefix).jer;
		/*
		 * Outer constraint for SEQUENCE OF and SET OF applies
		 * to the inner type.
		 */
		if((yyval.a_expr)->expr_type == ASN_CONSTR_SEQUENCE_OF
		|| (yyval.a_expr)->expr_type == ASN_CONSTR_SET_OF) {
			ASSIGN_INNER_CONSTRAINTS(TQ_FIRST(&((yyval.a_expr)->members)), (yyvsp[0].a_constr));
		} else {
			if((yyval.a_expr)->constraints) {
				assert(!(yyvsp[-1].a_expr));
				/* Check this : optManyConstraints is not used ?! */
				asn1p_constraint_free((yyvsp[0].a_constr));
			} else {
				(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
			}
		}
	}
#line 4056 "asn1p_y.c"
    break;

  case 152: /* NSTD_IndirectMarker: %empty  */
#line 1811 "asn1p_y.y"
        {
		(yyval.a_int) = asn1p_as_pointer ? EM_INDIRECT : 0;
		asn1p_as_pointer = 0;
	}
#line 4065 "asn1p_y.c"
    break;

  case 153: /* MaybeIndirectTypeDeclaration: NSTD_IndirectMarker TypeDeclaration  */
#line 1818 "asn1p_y.y"
                                        {
        (yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->marker.flags |= (yyvsp[-1].a_int);

		if(((yyval.a_expr)->marker.flags & EM_INDIRECT)
		&& ((yyval.a_expr)->marker.flags & EM_OPTIONAL) != EM_OPTIONAL) {
			fprintf(stderr,
				"INFO: Directive <ASN1C:RepresentAsPointer> "
				"applied to %s at %s:%d\n",
				ASN_EXPR_TYPE2STR((yyval.a_expr)->expr_type)
					?  ASN_EXPR_TYPE2STR((yyval.a_expr)->expr_type)
					: "member",
				ASN_FILENAME, (yyval.a_expr)->_lineno
			);
		}
    }
#line 4086 "asn1p_y.c"
    break;

  case 157: /* ConcreteTypeDeclaration: TOK_CHOICE '{' AlternativeTypeLists '}'  */
#line 1842 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_CHOICE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4097 "asn1p_y.c"
    break;

  case 158: /* ConcreteTypeDeclaration: TOK_SEQUENCE '{' optComponentTypeLists '}'  */
#line 1848 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4108 "asn1p_y.c"
    break;

  case 159: /* ConcreteTypeDeclaration: TOK_SET '{' optComponentTypeLists '}'  */
#line 1854 "asn1p_y.y"
                                                {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4119 "asn1p_y.c"
    break;

  case 160: /* ConcreteTypeDeclaration: TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1860 "asn1p_y.y"
                                                                                                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-4].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		/* The element begins at OF: its type is read further. */
		(yyvsp[0].a_expr)->_lineno = (yyvsp[-3].a_int);
		(yyvsp[0].a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_expr)->tag = (yyvsp[-1].a_prefix).tag;
		(yyvsp[0].a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyvsp[0].a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4138 "asn1p_y.c"
    break;

  case 161: /* ConcreteTypeDeclaration: TOK_SET optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1874 "asn1p_y.y"
                                                                                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-4].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		/* The element begins at OF: its type is read further. */
		(yyvsp[0].a_expr)->_lineno = (yyvsp[-3].a_int);
		(yyvsp[0].a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_expr)->tag = (yyvsp[-1].a_prefix).tag;
		(yyvsp[0].a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyvsp[0].a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4157 "asn1p_y.c"
    break;

  case 162: /* ConcreteTypeDeclaration: TOK_ANY  */
#line 1888 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = ASN_TYPE_ANY;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4168 "asn1p_y.c"
    break;

  case 163: /* ConcreteTypeDeclaration: TOK_ANY TOK_DEFINED TOK_BY Identifier  */
#line 1894 "asn1p_y.y"
                                                        {
		int ret;
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = asn1p_ref_new(yylineno, currentModule);
		ret = asn1p_ref_add_component((yyval.a_expr)->reference,
			(yyvsp[0].tv_str), RLT_lowercase);
		checkmem(ret == 0);
		(yyval.a_expr)->expr_type = ASN_TYPE_ANY;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		free((yyvsp[0].tv_str));
	}
#line 4185 "asn1p_y.c"
    break;

  case 164: /* ConcreteTypeDeclaration: TOK_INSTANCE TOK_OF ComplexTypeReference  */
#line 1906 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_INSTANCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4197 "asn1p_y.c"
    break;

  case 165: /* ComplexTypeReference: TOK_typereference  */
#line 1921 "asn1p_y.y"
                          {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		free((yyvsp[0].tv_str));
	}
#line 4210 "asn1p_y.c"
    break;

  case 166: /* ComplexTypeReference: TOK_capitalreference  */
#line 1929 "asn1p_y.y"
                               {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
		checkmem(ret == 0);
	}
#line 4223 "asn1p_y.c"
    break;

  case 167: /* ComplexTypeReference: TOK_typereference '.' TypeRefName  */
#line 1937 "asn1p_y.y"
                                            {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[-2].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		free((yyvsp[-2].tv_str));
		free((yyvsp[0].tv_str));
	}
#line 4239 "asn1p_y.c"
    break;

  case 168: /* ComplexTypeReference: TOK_capitalreference '.' TypeRefName  */
#line 1948 "asn1p_y.y"
                                               {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[-2].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		free((yyvsp[-2].tv_str));
		free((yyvsp[0].tv_str));
	}
#line 4255 "asn1p_y.c"
    break;

  case 169: /* ComplexTypeReference: TOK_typereference '.' ComplexTypeReferenceAmpList  */
#line 1963 "asn1p_y.y"
                                                            {
		(yyval.a_ref) = named_field_ref((yyvsp[-2].tv_str), RLT_UNKNOWN, (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4264 "asn1p_y.c"
    break;

  case 170: /* ComplexTypeReference: TOK_capitalreference '.' TOK_typereference '.' ComplexTypeReferenceAmpList  */
#line 1967 "asn1p_y.y"
                                                                                     {
		(yyval.a_ref) = named_field_ref((yyvsp[-4].tv_str), RLT_UNKNOWN,
			named_field_ref((yyvsp[-2].tv_str), RLT_UNKNOWN, (yyvsp[0].a_ref)));
		checkmem((yyval.a_ref));
	}
#line 4274 "asn1p_y.c"
    break;

  case 171: /* ComplexTypeReference: TOK_typereference '.' TOK_typereference '.' ComplexTypeReferenceAmpList  */
#line 1972 "asn1p_y.y"
                                                                                  {
		(yyval.a_ref) = named_field_ref((yyvsp[-4].tv_str), RLT_UNKNOWN,
			named_field_ref((yyvsp[-2].tv_str), RLT_UNKNOWN, (yyvsp[0].a_ref)));
		checkmem((yyval.a_ref));
	}
#line 4284 "asn1p_y.c"
    break;

  case 172: /* ComplexTypeReference: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1977 "asn1p_y.y"
                                                               {
		int ret;
		(yyval.a_ref) = (yyvsp[0].a_ref);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[-2].tv_str), RLT_CAPITALS);
		free((yyvsp[-2].tv_str));
		checkmem(ret == 0);
		/*
		 * Move the last element infront.
		 */
		{
			struct asn1p_ref_component_s tmp_comp;
			tmp_comp = (yyval.a_ref)->components[(yyval.a_ref)->comp_count-1];
			memmove(&(yyval.a_ref)->components[1],
				&(yyval.a_ref)->components[0],
				sizeof((yyval.a_ref)->components[0])
				* ((yyval.a_ref)->comp_count - 1));
			(yyval.a_ref)->components[0] = tmp_comp;
		}
	}
#line 4308 "asn1p_y.c"
    break;

  case 173: /* ComplexTypeReference: TOK_typereference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 2002 "asn1p_y.y"
                                                                                     {
		(yyval.a_ref) = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4317 "asn1p_y.c"
    break;

  case 174: /* ComplexTypeReference: TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 2006 "asn1p_y.y"
                                                                                        {
		(yyval.a_ref) = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4326 "asn1p_y.c"
    break;

  case 175: /* ComplexTypeReference: TOK_typefromobject  */
#line 2014 "asn1p_y.y"
                             {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, NULL, (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4335 "asn1p_y.c"
    break;

  case 176: /* ComplexTypeReference: TOK_typereference '.' TOK_typefromobject  */
#line 2018 "asn1p_y.y"
                                                   {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, (yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4344 "asn1p_y.c"
    break;

  case 177: /* ComplexTypeReference: TOK_capitalreference '.' TOK_typefromobject  */
#line 2022 "asn1p_y.y"
                                                      {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, (yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4353 "asn1p_y.c"
    break;

  case 178: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceElement  */
#line 2029 "asn1p_y.y"
                                    {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4366 "asn1p_y.c"
    break;

  case 179: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceAmpList '.' ComplexTypeReferenceElement  */
#line 2037 "asn1p_y.y"
                                                                      {
		int ret;
		(yyval.a_ref) = (yyvsp[-2].a_ref);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4378 "asn1p_y.c"
    break;

  case 181: /* PrimitiveFieldReference: TOK_typefieldreference  */
#line 2050 "asn1p_y.y"
                               {
		(yyval.a_refcomp).lex_type = RLT_AmpUppercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4387 "asn1p_y.c"
    break;

  case 182: /* PrimitiveFieldReference: TOK_valuefieldreference  */
#line 2055 "asn1p_y.y"
                                  {
		(yyval.a_refcomp).lex_type = RLT_Amplowercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4396 "asn1p_y.c"
    break;

  case 183: /* FieldName: TOK_typefieldreference  */
#line 2064 "asn1p_y.y"
                               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4406 "asn1p_y.c"
    break;

  case 184: /* FieldName: FieldName '.' TOK_typefieldreference  */
#line 2069 "asn1p_y.y"
                                               {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4416 "asn1p_y.c"
    break;

  case 185: /* FieldName: FieldName '.' TOK_valuefieldreference  */
#line 2074 "asn1p_y.y"
                                                {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_Amplowercase);
		free((yyvsp[0].tv_str));
	}
#line 4426 "asn1p_y.c"
    break;

  case 186: /* DefinedObjectClass: TOK_capitalreference  */
#line 2082 "asn1p_y.y"
                             {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
	}
#line 4436 "asn1p_y.c"
    break;

  case 187: /* DefinedObjectClass: TOK_capitalreference '.' TOK_capitalreference  */
#line 2088 "asn1p_y.y"
                                                        {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		(yyval.a_ref)->via_module = (yyvsp[-2].tv_str);
		free((yyvsp[0].tv_str));
	}
#line 4447 "asn1p_y.c"
    break;

  case 188: /* ValueAssignment: Identifier Type TOK_PPEQ Value  */
#line 2103 "asn1p_y.y"
                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
	}
#line 4460 "asn1p_y.c"
    break;

  case 189: /* ValueAssignment: Identifier '{' ParameterArgumentList '}' Type TOK_PPEQ Value  */
#line 2112 "asn1p_y.y"
                                                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-6].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-4].a_plist);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		name_line((yyval.a_expr), (yyvsp[-6].tv_str));
	}
#line 4474 "asn1p_y.c"
    break;

  case 191: /* Value: TOK_CONTAINING Value  */
#line 2125 "asn1p_y.y"
                               {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CONTAINING;
		(yyval.a_value)->value.v_value = (yyvsp[0].a_value);
	}
#line 4485 "asn1p_y.c"
    break;

  case 194: /* NonContainingValue: Identifier ':' Value  */
#line 2136 "asn1p_y.y"
                               {
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CHOICE_IDENTIFIER;
		(yyval.a_value)->value.choice_identifier.identifier = (yyvsp[-2].tv_str);
		(yyval.a_value)->value.choice_identifier.value = (yyvsp[0].a_value);
	}
#line 4498 "asn1p_y.c"
    break;

  case 195: /* $@4: %empty  */
#line 2144 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 4504 "asn1p_y.c"
    break;

  case 196: /* NonContainingValue: '{' $@4 Opaque  */
#line 2144 "asn1p_y.y"
                                                               {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_UNPARSED;
		checkmem(asn1p_value_blank_comments((yyval.a_value)) == 0);
	}
#line 4515 "asn1p_y.c"
    break;

  case 197: /* SimpleValue: TOK_NULL  */
#line 2153 "asn1p_y.y"
                 {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_NULL;
	}
#line 4525 "asn1p_y.c"
    break;

  case 198: /* SimpleValue: TOK_FALSE  */
#line 2158 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_FALSE;
	}
#line 4535 "asn1p_y.c"
    break;

  case 199: /* SimpleValue: TOK_TRUE  */
#line 2163 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint(1);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TRUE;
	}
#line 4545 "asn1p_y.c"
    break;

  case 205: /* DefinedValue: TOK_valuefromobject  */
#line 2177 "asn1p_y.y"
                              {
		asn1p_ref_t *ref = object_field_ref(yylineno, currentModule,
			NULL, (yyvsp[0].tv_str));
		checkmem(ref);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
	}
#line 4557 "asn1p_y.c"
    break;

  case 206: /* DefinedValue: TOK_typereference '.' TOK_valuefromobject  */
#line 2184 "asn1p_y.y"
                                                    {
		asn1p_ref_t *ref = object_field_ref(yylineno, currentModule,
			(yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem(ref);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
	}
#line 4569 "asn1p_y.c"
    break;

  case 207: /* DefinedValue: IdentifierAsReference '{' ActualParameterList '}'  */
#line 2192 "asn1p_y.y"
                                                            {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[-3].a_ref), 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = (yyvsp[-1].a_expr);
	}
#line 4579 "asn1p_y.c"
    break;

  case 208: /* DefinedValue: IdentifierAsReference TOK_tuple  */
#line 2198 "asn1p_y.y"
                                          {
		asn1p_expr_t *list = NEW_EXPR();
		int i;
		checkmem(list);
		for(i = 1; i >= 0; i--) {
			asn1p_expr_t *p = NEW_EXPR();
			checkmem(p);
			p->Identifier = strdup("?");
			p->expr_type = A1TC_REFERENCE;
			p->meta_type = AMT_VALUE;
			p->value = asn1p_value_fromint(i ? (((yyvsp[0].a_int) >> 4) & 0x7) : ((yyvsp[0].a_int) & 0xf));
			checkmem(p->value);
			asn1p_expr_add(list, p);
		}
		(yyval.a_value) = asn1p_value_fromref((yyvsp[-1].a_ref), 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = list;
	}
#line 4602 "asn1p_y.c"
    break;

  case 209: /* DefinedValue: IdentifierAsReference TOK_quadruple  */
#line 2216 "asn1p_y.y"
                                              {
		asn1p_expr_t *list = NEW_EXPR();
		int i;
		checkmem(list);
		for(i = 3; i >= 0; i--) {
			asn1p_expr_t *p = NEW_EXPR();
			checkmem(p);
			p->Identifier = strdup("?");
			p->expr_type = A1TC_REFERENCE;
			p->meta_type = AMT_VALUE;
			p->value = asn1p_value_fromint(((yyvsp[0].a_int) >> (i * 8)) & 0xff);
			checkmem(p->value);
			asn1p_expr_add(list, p);
		}
		(yyval.a_value) = asn1p_value_fromref((yyvsp[-1].a_ref), 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = list;
	}
#line 4625 "asn1p_y.c"
    break;

  case 210: /* DefinedValue: TOK_typereference '.' Identifier  */
#line 2240 "asn1p_y.y"
                                           {
		asn1p_ref_t *ref;
		int ret;
		ref = asn1p_ref_new(yylineno, currentModule);
		checkmem(ref);
		ret = asn1p_ref_add_component(ref, (yyvsp[-2].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		ret = asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_lowercase);
		checkmem(ret == 0);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
		free((yyvsp[-2].tv_str));
		free((yyvsp[0].tv_str));
	}
#line 4644 "asn1p_y.c"
    break;

  case 211: /* DefinedValue: TOK_capitalreference '.' Identifier  */
#line 2254 "asn1p_y.y"
                                              {
		asn1p_ref_t *ref;
		int ret;
		ref = asn1p_ref_new(yylineno, currentModule);
		checkmem(ref);
		ret = asn1p_ref_add_component(ref, (yyvsp[-2].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		ret = asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_lowercase);
		checkmem(ret == 0);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
		free((yyvsp[-2].tv_str));
		free((yyvsp[0].tv_str));
	}
#line 4663 "asn1p_y.c"
    break;

  case 212: /* DefinedValue: TOK_typereference '.' Identifier '{' ActualParameterList '}'  */
#line 2272 "asn1p_y.y"
                                                                       {
		(yyval.a_value) = external_pvalue(yylineno, currentModule, (yyvsp[-5].tv_str), (yyvsp[-3].tv_str), (yyvsp[-1].a_expr));
		checkmem((yyval.a_value));
	}
#line 4672 "asn1p_y.c"
    break;

  case 213: /* DefinedValue: TOK_capitalreference '.' Identifier '{' ActualParameterList '}'  */
#line 2276 "asn1p_y.y"
                                                                          {
		(yyval.a_value) = external_pvalue(yylineno, currentModule, (yyvsp[-5].tv_str), (yyvsp[-3].tv_str), (yyvsp[-1].a_expr));
		checkmem((yyval.a_value));
	}
#line 4681 "asn1p_y.c"
    break;

  case 214: /* RestrictedCharacterStringValue: TOK_cstring  */
#line 2284 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->string_folded = (yyvsp[0].tv_opaque).folded;
	}
#line 4691 "asn1p_y.c"
    break;

  case 215: /* RestrictedCharacterStringValue: TOK_tuple  */
#line 2289 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TUPLE;
	}
#line 4701 "asn1p_y.c"
    break;

  case 216: /* RestrictedCharacterStringValue: TOK_quadruple  */
#line 2294 "asn1p_y.y"
                        {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_QUADRUPLE;
	}
#line 4711 "asn1p_y.c"
    break;

  case 217: /* Opaque: OpaqueFirstToken  */
#line 2301 "asn1p_y.y"
                     {
		checkmem((yyvsp[0].tv_opaque).len < INT_MAX);
		(yyval.tv_opaque).len = (yyvsp[0].tv_opaque).len + 1;
		(yyval.tv_opaque).capacity = (size_t)(yyval.tv_opaque).len + 1;
		(yyval.tv_opaque).buf = malloc((yyval.tv_opaque).capacity);
		checkmem((yyval.tv_opaque).buf);
		(yyval.tv_opaque).buf[0] = '{';
		memcpy((yyval.tv_opaque).buf + 1, (yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len);
		(yyval.tv_opaque).buf[(yyval.tv_opaque).len] = '\0';
		free((yyvsp[0].tv_opaque).buf);
    }
#line 4727 "asn1p_y.c"
    break;

  case 218: /* Opaque: Opaque TOK_opaque  */
#line 2312 "asn1p_y.y"
                            {
		checkmem((yyvsp[0].tv_opaque).len <= INT_MAX - (yyvsp[-1].tv_opaque).len);
		(yyval.tv_opaque).len = (yyvsp[-1].tv_opaque).len + (yyvsp[0].tv_opaque).len;
		if((size_t)(yyval.tv_opaque).len >= (yyval.tv_opaque).capacity) {
			(yyval.tv_opaque).capacity = 2 * (size_t)(yyval.tv_opaque).len + 1;
			(yyval.tv_opaque).buf = realloc((yyvsp[-1].tv_opaque).buf, (yyval.tv_opaque).capacity);
			checkmem((yyval.tv_opaque).buf);
		}
		memcpy((yyval.tv_opaque).buf + (yyvsp[-1].tv_opaque).len, (yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len);
		(yyval.tv_opaque).buf[(yyval.tv_opaque).len] = '\0';
		free((yyvsp[0].tv_opaque).buf);
	}
#line 4744 "asn1p_y.c"
    break;

  case 220: /* OpaqueFirstToken: Identifier  */
#line 2327 "asn1p_y.y"
                 {
        (yyval.tv_opaque).len = strlen((yyvsp[0].tv_str));
        (yyval.tv_opaque).buf = (yyvsp[0].tv_str);
    }
#line 4753 "asn1p_y.c"
    break;

  case 221: /* BasicTypeId: TOK_NULL  */
#line 2333 "asn1p_y.y"
                 { (yyval.a_type) = ASN_BASIC_NULL; }
#line 4759 "asn1p_y.c"
    break;

  case 223: /* BasicTypeIdNotNull: TOK_BOOLEAN  */
#line 2339 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_BOOLEAN; }
#line 4765 "asn1p_y.c"
    break;

  case 224: /* BasicTypeIdNotNull: TOK_REAL  */
#line 2340 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_REAL; }
#line 4771 "asn1p_y.c"
    break;

  case 225: /* BasicTypeIdNotNull: TOK_OCTET TOK_STRING  */
#line 2341 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_OCTET_STRING; }
#line 4777 "asn1p_y.c"
    break;

  case 226: /* BasicTypeIdNotNull: TOK_OBJECT TOK_IDENTIFIER  */
#line 2342 "asn1p_y.y"
                                    { (yyval.a_type) = ASN_BASIC_OBJECT_IDENTIFIER; }
#line 4783 "asn1p_y.c"
    break;

  case 227: /* BasicTypeIdNotNull: TOK_RELATIVE_OID  */
#line 2343 "asn1p_y.y"
                           { (yyval.a_type) = ASN_BASIC_RELATIVE_OID; }
#line 4789 "asn1p_y.c"
    break;

  case 228: /* BasicTypeIdNotNull: TOK_EXTERNAL  */
#line 2344 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_EXTERNAL; }
#line 4795 "asn1p_y.c"
    break;

  case 229: /* BasicTypeIdNotNull: TOK_EMBEDDED TOK_PDV  */
#line 2345 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_EMBEDDED_PDV; }
#line 4801 "asn1p_y.c"
    break;

  case 230: /* BasicTypeIdNotNull: TOK_CHARACTER TOK_STRING  */
#line 2346 "asn1p_y.y"
                                   { (yyval.a_type) = ASN_BASIC_CHARACTER_STRING; }
#line 4807 "asn1p_y.c"
    break;

  case 231: /* BasicTypeIdNotNull: TOK_UTCTime  */
#line 2347 "asn1p_y.y"
                      { (yyval.a_type) = ASN_BASIC_UTCTime; }
#line 4813 "asn1p_y.c"
    break;

  case 232: /* BasicTypeIdNotNull: TOK_GeneralizedTime  */
#line 2348 "asn1p_y.y"
                              { (yyval.a_type) = ASN_BASIC_GeneralizedTime; }
#line 4819 "asn1p_y.c"
    break;

  case 233: /* BasicTypeIdNotNull: TOK_TIME  */
#line 2349 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_TIME; }
#line 4825 "asn1p_y.c"
    break;

  case 234: /* BasicTypeIdNotNull: TOK_DATE  */
#line 2350 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_DATE; }
#line 4831 "asn1p_y.c"
    break;

  case 235: /* BasicTypeIdNotNull: TOK_TIME_OF_DAY  */
#line 2351 "asn1p_y.y"
                          { (yyval.a_type) = ASN_BASIC_TIME_OF_DAY; }
#line 4837 "asn1p_y.c"
    break;

  case 236: /* BasicTypeIdNotNull: TOK_DATE_TIME  */
#line 2352 "asn1p_y.y"
                        { (yyval.a_type) = ASN_BASIC_DATE_TIME; }
#line 4843 "asn1p_y.c"
    break;

  case 237: /* BasicTypeIdNotNull: TOK_DURATION  */
#line 2353 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_DURATION; }
#line 4849 "asn1p_y.c"
    break;

  case 240: /* BasicTypeId_UniverationCompatible: TOK_INTEGER  */
#line 2362 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_INTEGER; }
#line 4855 "asn1p_y.c"
    break;

  case 241: /* BasicTypeId_UniverationCompatible: TOK_ENUMERATED  */
#line 2363 "asn1p_y.y"
                         { (yyval.a_type) = ASN_BASIC_ENUMERATED; }
#line 4861 "asn1p_y.c"
    break;

  case 242: /* BasicTypeId_UniverationCompatible: TOK_BIT TOK_STRING  */
#line 2364 "asn1p_y.y"
                             { (yyval.a_type) = ASN_BASIC_BIT_STRING; }
#line 4867 "asn1p_y.c"
    break;

  case 243: /* BuiltinType: BasicTypeId  */
#line 2368 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = (yyvsp[0].a_type);
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4878 "asn1p_y.c"
    break;

  case 244: /* BuiltinType: TOK_INTEGER '{' NamedNumberList '}'  */
#line 2374 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_INTEGER;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4888 "asn1p_y.c"
    break;

  case 245: /* BuiltinType: TOK_ENUMERATED '{' Enumerations '}'  */
#line 2379 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_ENUMERATED;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4898 "asn1p_y.c"
    break;

  case 246: /* BuiltinType: TOK_BIT TOK_STRING '{' NamedBitList '}'  */
#line 2384 "asn1p_y.y"
                                              {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4908 "asn1p_y.c"
    break;

  case 247: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' IdentifierList '}'  */
#line 2389 "asn1p_y.y"
                                                     {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4918 "asn1p_y.c"
    break;

  case 248: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' '}'  */
#line 2394 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4929 "asn1p_y.c"
    break;

  case 249: /* BasicString: TOK_BMPString  */
#line 2403 "asn1p_y.y"
                      { (yyval.a_type) = ASN_STRING_BMPString; }
#line 4935 "asn1p_y.c"
    break;

  case 250: /* BasicString: TOK_GeneralString  */
#line 2404 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GeneralString;
		fprintf(stderr, "WARNING: GeneralString is not fully supported\n");
	}
#line 4944 "asn1p_y.c"
    break;

  case 251: /* BasicString: TOK_GraphicString  */
#line 2408 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GraphicString;
		fprintf(stderr, "WARNING: GraphicString is not fully supported\n");
	}
#line 4953 "asn1p_y.c"
    break;

  case 252: /* BasicString: TOK_IA5String  */
#line 2412 "asn1p_y.y"
                        { (yyval.a_type) = ASN_STRING_IA5String; }
#line 4959 "asn1p_y.c"
    break;

  case 253: /* BasicString: TOK_ISO646String  */
#line 2413 "asn1p_y.y"
                           { (yyval.a_type) = ASN_STRING_ISO646String; }
#line 4965 "asn1p_y.c"
    break;

  case 254: /* BasicString: TOK_NumericString  */
#line 2414 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_NumericString; }
#line 4971 "asn1p_y.c"
    break;

  case 255: /* BasicString: TOK_PrintableString  */
#line 2415 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_PrintableString; }
#line 4977 "asn1p_y.c"
    break;

  case 256: /* BasicString: TOK_T61String  */
#line 2416 "asn1p_y.y"
                        {
		(yyval.a_type) = ASN_STRING_T61String;
		fprintf(stderr, "WARNING: T61String is not fully supported\n");
	}
#line 4986 "asn1p_y.c"
    break;

  case 257: /* BasicString: TOK_TeletexString  */
#line 2420 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_TeletexString; }
#line 4992 "asn1p_y.c"
    break;

  case 258: /* BasicString: TOK_UniversalString  */
#line 2421 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_UniversalString; }
#line 4998 "asn1p_y.c"
    break;

  case 259: /* BasicString: TOK_UTF8String  */
#line 2422 "asn1p_y.y"
                         { (yyval.a_type) = ASN_STRING_UTF8String; }
#line 5004 "asn1p_y.c"
    break;

  case 260: /* BasicString: TOK_VideotexString  */
#line 2423 "asn1p_y.y"
                             {
		(yyval.a_type) = ASN_STRING_VideotexString;
		fprintf(stderr, "WARNING: VideotexString is not fully supported\n");
	}
#line 5013 "asn1p_y.c"
    break;

  case 261: /* BasicString: TOK_VisibleString  */
#line 2427 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_VisibleString; }
#line 5019 "asn1p_y.c"
    break;

  case 262: /* BasicString: TOK_ObjectDescriptor  */
#line 2428 "asn1p_y.y"
                               { (yyval.a_type) = ASN_STRING_ObjectDescriptor; }
#line 5025 "asn1p_y.c"
    break;

  case 267: /* optConstraint: %empty  */
#line 2440 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5031 "asn1p_y.c"
    break;

  case 269: /* optManyConstraints: %empty  */
#line 2445 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5037 "asn1p_y.c"
    break;

  case 271: /* optSizeOrConstraint: %empty  */
#line 2450 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5043 "asn1p_y.c"
    break;

  case 273: /* optSizeOrConstraint: SizeConstraint  */
#line 2452 "asn1p_y.y"
                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[0].a_constr), 0);
	}
#line 5051 "asn1p_y.c"
    break;

  case 274: /* Constraint: '(' ConstraintSpec ')'  */
#line 2458 "asn1p_y.y"
                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), 0);
    }
#line 5059 "asn1p_y.c"
    break;

  case 276: /* ManyConstraints: ManyConstraints Constraint  */
#line 2465 "asn1p_y.y"
                                     {
        if((yyvsp[0].a_constr)->type == ACT_CA_SET && (yyvsp[0].a_constr)->el_count == 1) {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr)->elements[0]);
        } else {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr));
        }
	}
#line 5071 "asn1p_y.c"
    break;

  case 280: /* ElementSetSpecs: "..."  */
#line 2479 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 5080 "asn1p_y.c"
    break;

  case 282: /* ElementSetSpecs: ElementSetSpec ',' "..."  */
#line 2484 "asn1p_y.y"
                                      {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
   }
#line 5091 "asn1p_y.c"
    break;

  case 283: /* ElementSetSpecs: ElementSetSpec ',' "..." ',' ElementSetSpec  */
#line 2490 "asn1p_y.y"
                                                         {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
       ct = (yyval.a_constr);
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
   }
#line 5104 "asn1p_y.c"
    break;

  case 285: /* ElementSetSpec: TOK_ALL TOK_EXCEPT Elements  */
#line 2502 "asn1p_y.y"
                                      {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 5112 "asn1p_y.c"
    break;

  case 287: /* Unions: Unions UnionMark Intersections  */
#line 2509 "asn1p_y.y"
                                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5120 "asn1p_y.c"
    break;

  case 289: /* Intersections: Intersections IntersectionMark IntersectionElements  */
#line 2516 "asn1p_y.y"
                                                               {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5128 "asn1p_y.c"
    break;

  case 291: /* IntersectionElements: Elements TOK_EXCEPT Elements  */
#line 2524 "asn1p_y.y"
                                       {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5136 "asn1p_y.c"
    break;

  case 293: /* Elements: '(' ElementSetSpec ')'  */
#line 2531 "asn1p_y.y"
                             {
        int ret;
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_CA_SET;
        ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        checkmem(ret == 0);
    }
#line 5149 "asn1p_y.c"
    break;

  case 294: /* SubtypeElements: SingleValue  */
#line 2542 "asn1p_y.y"
                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = (yyvsp[0].a_value);
	}
#line 5160 "asn1p_y.c"
    break;

  case 295: /* SubtypeElements: ContainedSubtype  */
#line 2548 "asn1p_y.y"
                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_TYPE;
		(yyval.a_constr)->containedSubtype = (yyvsp[0].a_value);
	}
#line 5171 "asn1p_y.c"
    break;

  case 298: /* SubtypeElements: "identifier" '.' ComplexTypeReferenceAmpList  */
#line 2561 "asn1p_y.y"
                                                         {
		asn1p_expr_t *t = NEW_EXPR();
		checkmem(t);
		t->reference = named_field_ref((yyvsp[-2].tv_str), RLT_lowercase, (yyvsp[0].a_ref));
		checkmem(t->reference);
		t->expr_type = A1TC_REFERENCE;
		t->meta_type = AMT_TYPEREF;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_TYPE;
		(yyval.a_constr)->containedSubtype = asn1p_value_fromtype(t);
		checkmem((yyval.a_constr)->containedSubtype);
		asn1p_expr_free(t);
	}
#line 5190 "asn1p_y.c"
    break;

  case 302: /* SubtypeElements: TOK_SETTINGS TOK_cstring  */
#line 2579 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_SETTINGS;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
	}
#line 5202 "asn1p_y.c"
    break;

  case 303: /* VSElementSetSpecs: "..."  */
#line 2589 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 5211 "asn1p_y.c"
    break;

  case 305: /* VSElementSetSpecs: VSElementSetSpec ',' "..."  */
#line 2594 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 5222 "asn1p_y.c"
    break;

  case 306: /* VSElementSetSpecs: VSElementSetSpec ',' "..." ',' VSElementSetSpec  */
#line 2600 "asn1p_y.y"
                                                                  {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
		ct = (yyval.a_constr);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 5235 "asn1p_y.c"
    break;

  case 307: /* VSElementSetSpecs: "..." ',' VSElementSetSpec  */
#line 2609 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 5246 "asn1p_y.c"
    break;

  case 309: /* VSElementSetSpec: TOK_ALL TOK_EXCEPT VSElements  */
#line 2619 "asn1p_y.y"
                                        {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 5254 "asn1p_y.c"
    break;

  case 311: /* VSUnions: VSUnions UnionMark VSIntersections  */
#line 2626 "asn1p_y.y"
                                             {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5262 "asn1p_y.c"
    break;

  case 313: /* VSIntersections: VSIntersections IntersectionMark VSIntersectionElements  */
#line 2633 "asn1p_y.y"
                                                                  {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5270 "asn1p_y.c"
    break;

  case 315: /* VSIntersectionElements: VSElements TOK_EXCEPT VSElements  */
#line 2640 "asn1p_y.y"
                                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5278 "asn1p_y.c"
    break;

  case 317: /* VSElements: '(' VSElementSetSpec ')'  */
#line 2647 "asn1p_y.y"
                                   {
		int ret;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CA_SET;
		ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
		checkmem(ret == 0);
	}
#line 5291 "asn1p_y.c"
    break;

  case 319: /* VSSubtypeElements: TOK_CONTAINING Value  */
#line 2659 "asn1p_y.y"
                               {
		asn1p_value_t *v = asn1p_value_fromint(0);
		checkmem(v);
		v->type = ATV_CONTAINING;
		v->value.v_value = (yyvsp[0].a_value);
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = v;
	}
#line 5306 "asn1p_y.c"
    break;

  case 320: /* PermittedAlphabet: TOK_FROM Constraint  */
#line 2673 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_FROM, (yyvsp[0].a_constr), 0);
	}
#line 5314 "asn1p_y.c"
    break;

  case 321: /* SizeConstraint: TOK_SIZE Constraint  */
#line 2678 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_SIZE, (yyvsp[0].a_constr), 0);
	}
#line 5322 "asn1p_y.c"
    break;

  case 322: /* PatternConstraint: TOK_PATTERN TOK_cstring  */
#line 2683 "asn1p_y.y"
                                {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
	}
#line 5332 "asn1p_y.c"
    break;

  case 323: /* PatternConstraint: TOK_PATTERN Identifier  */
#line 2688 "asn1p_y.y"
                                 {
		asn1p_ref_t *ref;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_lowercase);
		(yyval.a_constr)->value = asn1p_value_fromref(ref, 0);
		free((yyvsp[0].tv_str));
	}
#line 5346 "asn1p_y.c"
    break;

  case 324: /* ValueRange: LowerEndValue ConstraintRangeSpec UpperEndValue  */
#line 2700 "asn1p_y.y"
                                                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = (yyvsp[-1].a_ctype);
		(yyval.a_constr)->range_start = (yyvsp[-2].a_value);
		(yyval.a_constr)->range_stop = (yyvsp[0].a_value);
    }
#line 5358 "asn1p_y.c"
    break;

  case 326: /* LowerEndValue: TOK_MIN  */
#line 2710 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(-123);
		(yyval.a_value)->type = ATV_MIN;
    }
#line 5367 "asn1p_y.c"
    break;

  case 328: /* UpperEndValue: TOK_MAX  */
#line 2717 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(321);
		(yyval.a_value)->type = ATV_MAX;
    }
#line 5376 "asn1p_y.c"
    break;

  case 330: /* BitStringValue: TOK_bstring  */
#line 2725 "asn1p_y.y"
                    {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'B');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 5386 "asn1p_y.c"
    break;

  case 331: /* BitStringValue: TOK_hstring  */
#line 2730 "asn1p_y.y"
                      {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'H');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 5396 "asn1p_y.c"
    break;

  case 332: /* ContainedSubtype: TOK_INCLUDES Type  */
#line 2738 "asn1p_y.y"
                      {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 5406 "asn1p_y.c"
    break;

  case 333: /* ContainedSubtype: DefinedUntaggedType  */
#line 2744 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 5416 "asn1p_y.c"
    break;

  case 334: /* ContainedSubtype: BasicTypeIdNotNull optManyConstraints  */
#line 2750 "asn1p_y.y"
                                            {
		asn1p_expr_t *t = NEW_EXPR();
		checkmem(t);
		t->expr_type = (yyvsp[-1].a_type);
		t->meta_type = AMT_TYPE;
		t->constraints = (yyvsp[0].a_constr);
		(yyval.a_value) = asn1p_value_fromtype(t);
		checkmem((yyval.a_value));
		asn1p_expr_free(t);
    }
#line 5431 "asn1p_y.c"
    break;

  case 335: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENT SingleTypeConstraint  */
#line 2767 "asn1p_y.y"
                                                    {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_WCOMP, (yyvsp[0].a_constr), 0);
	}
#line 5439 "asn1p_y.c"
    break;

  case 336: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENTS MultipleTypeConstraints  */
#line 2770 "asn1p_y.y"
                                                          {
        assert((yyvsp[0].a_constr)->type == ACT_CA_CSV);
        (yyvsp[0].a_constr)->type = ACT_CT_WCOMPS;
        (yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5449 "asn1p_y.c"
    break;

  case 340: /* FullSpecification: '{' TypeConstraints '}'  */
#line 2778 "asn1p_y.y"
                                           { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 5455 "asn1p_y.c"
    break;

  case 341: /* PartialSpecification: '{' "..." ',' TypeConstraints '}'  */
#line 2780 "asn1p_y.y"
                                              {
        assert((yyvsp[-1].a_constr)->type == ACT_CA_CSV);
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        (yyval.a_constr)->type = ACT_CA_CSV;
		asn1p_constraint_t *ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		ct->type = ACT_EL_EXT;
        asn1p_constraint_insert((yyval.a_constr), ct);
        for(unsigned i = 0; i < (yyvsp[-1].a_constr)->el_count; i++) {
            asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr)->elements[i]);
        }
    }
#line 5472 "asn1p_y.c"
    break;

  case 342: /* TypeConstraints: NamedConstraint  */
#line 2793 "asn1p_y.y"
                    {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        (yyval.a_constr)->type = ACT_CA_CSV;
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
    }
#line 5482 "asn1p_y.c"
    break;

  case 343: /* TypeConstraints: TypeConstraints ',' NamedConstraint  */
#line 2798 "asn1p_y.y"
                                          {
        (yyval.a_constr) = (yyvsp[-2].a_constr);
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
	}
#line 5491 "asn1p_y.c"
    break;

  case 344: /* NamedConstraint: IdentifierAsValue optConstraint optPresenceConstraint  */
#line 2804 "asn1p_y.y"
                                                              {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_EL_VALUE;
        (yyval.a_constr)->value = (yyvsp[-2].a_value);
        if((yyvsp[-1].a_constr)) asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        (yyval.a_constr)->presence = (yyvsp[0].a_pres);
    }
#line 5504 "asn1p_y.c"
    break;

  case 345: /* optPresenceConstraint: %empty  */
#line 2818 "asn1p_y.y"
        { (yyval.a_pres) = ACPRES_DEFAULT; }
#line 5510 "asn1p_y.c"
    break;

  case 346: /* optPresenceConstraint: PresenceConstraint  */
#line 2819 "asn1p_y.y"
                             { (yyval.a_pres) = (yyvsp[0].a_pres); }
#line 5516 "asn1p_y.c"
    break;

  case 347: /* PresenceConstraint: TOK_PRESENT  */
#line 2823 "asn1p_y.y"
                    {
		(yyval.a_pres) = ACPRES_PRESENT;
	}
#line 5524 "asn1p_y.c"
    break;

  case 348: /* PresenceConstraint: TOK_ABSENT  */
#line 2826 "asn1p_y.y"
                     {
		(yyval.a_pres) = ACPRES_ABSENT;
	}
#line 5532 "asn1p_y.c"
    break;

  case 349: /* PresenceConstraint: TOK_OPTIONAL  */
#line 2829 "asn1p_y.y"
                       {
		(yyval.a_pres) = ACPRES_OPTIONAL;
	}
#line 5540 "asn1p_y.c"
    break;

  case 353: /* $@5: %empty  */
#line 2844 "asn1p_y.y"
                { asn1p_lexer_hack_push_opaque_state(); }
#line 5546 "asn1p_y.c"
    break;

  case 354: /* UserDefinedConstraint: TOK_CONSTRAINED TOK_BY '{' $@5 Opaque  */
#line 2844 "asn1p_y.y"
                                                                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTDBY;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->value->type = ATV_UNPARSED;
	}
#line 5559 "asn1p_y.c"
    break;

  case 355: /* ContentsConstraint: TOK_CONTAINING Type  */
#line 2855 "asn1p_y.y"
                            {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[0].a_expr));
		asn1p_expr_free((yyvsp[0].a_expr));
		checkmem((yyval.a_constr)->value);
	}
#line 5572 "asn1p_y.c"
    break;

  case 356: /* ContentsConstraint: TOK_ENCODED TOK_BY Value  */
#line 2863 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 5583 "asn1p_y.c"
    break;

  case 357: /* ContentsConstraint: TOK_CONTAINING Type TOK_ENCODED TOK_BY Value  */
#line 2869 "asn1p_y.y"
                                                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[-3].a_expr));
		asn1p_expr_free((yyvsp[-3].a_expr));
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 5597 "asn1p_y.c"
    break;

  case 358: /* ConstraintRangeSpec: ".."  */
#line 2881 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RANGE; }
#line 5603 "asn1p_y.c"
    break;

  case 359: /* ConstraintRangeSpec: ".." '<'  */
#line 2882 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RLRANGE; }
#line 5609 "asn1p_y.c"
    break;

  case 360: /* ConstraintRangeSpec: '<' ".."  */
#line 2883 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_LLRANGE; }
#line 5615 "asn1p_y.c"
    break;

  case 361: /* ConstraintRangeSpec: '<' ".." '<'  */
#line 2884 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_ULRANGE; }
#line 5621 "asn1p_y.c"
    break;

  case 362: /* TableConstraint: SimpleTableConstraint  */
#line 2887 "asn1p_y.y"
                              {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5629 "asn1p_y.c"
    break;

  case 363: /* TableConstraint: ComponentRelationConstraint  */
#line 2890 "asn1p_y.y"
                                      {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5637 "asn1p_y.c"
    break;

  case 364: /* SimpleTableConstraint: '{' TypeRefName '}'  */
#line 2899 "asn1p_y.y"
                            {
		asn1p_ref_t *ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_constraint_t *ct;
		int ret;
		ret = asn1p_ref_add_component(ref, (yyvsp[-1].tv_str), 0);
		checkmem(ret == 0);
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref(ref, 0);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, ct, 0);
		free((yyvsp[-1].tv_str));
	}
#line 5655 "asn1p_y.c"
    break;

  case 365: /* SimpleTableConstraint: '{' TypeRefName '.' TypeRefName '}'  */
#line 2913 "asn1p_y.y"
                                              {
		asn1p_ref_t *ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_constraint_t *ct;
		int ret;
		ret = asn1p_ref_add_component(ref, (yyvsp[-3].tv_str), 0);
		checkmem(ret == 0);
		ret = asn1p_ref_add_component(ref, (yyvsp[-1].tv_str), 0);
		checkmem(ret == 0);
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem(ct);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref(ref, 0);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, ct, 0);
		free((yyvsp[-3].tv_str));
		free((yyvsp[-1].tv_str));
	}
#line 5676 "asn1p_y.c"
    break;

  case 366: /* ComponentRelationConstraint: SimpleTableConstraint '{' AtNotationList '}'  */
#line 2932 "asn1p_y.y"
                                                     {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, (yyvsp[-3].a_constr), (yyvsp[-1].a_constr));
	}
#line 5684 "asn1p_y.c"
    break;

  case 367: /* ComponentRelationConstraint: UserDefinedConstraint '{' AtNotationList '}'  */
#line 2940 "asn1p_y.y"
                                                       {
		if(!parameterized_set_text((yyvsp[-3].a_constr))) {
			fprintf(stderr,
				"ASN.1 grammar error: a component relation "
				"constraint takes a defined object set, not "
				"an object set expression: "
				"ComponentRelationConstraint ::= \"{\" "
				"DefinedObjectSet \"}\" \"{\" AtNotation "
				"\",\" + \"}\" (X.682 10.3)\n");
			asn1p_constraint_free((yyvsp[-3].a_constr));
			asn1p_constraint_free((yyvsp[-1].a_constr));
			YYABORT;
		}
		{
			asn1p_constraint_t *ct;
			ct = asn1p_constraint_new(yylineno, currentModule);
			checkmem(ct);
			ct->type = ACT_CA_CRC;
			checkmem(!asn1p_constraint_insert(ct, (yyvsp[-3].a_constr)));
			CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, ct, (yyvsp[-1].a_constr));
		}
	}
#line 5711 "asn1p_y.c"
    break;

  case 368: /* AtNotationList: AtNotationElement  */
#line 2965 "asn1p_y.y"
                          {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
	}
#line 5722 "asn1p_y.c"
    break;

  case 369: /* AtNotationList: AtNotationList ',' AtNotationElement  */
#line 2971 "asn1p_y.y"
                                               {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem(ct);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 5735 "asn1p_y.c"
    break;

  case 370: /* AtNotationElement: '@' ComponentIdList  */
#line 2985 "asn1p_y.y"
                            {
		char *p = malloc(strlen((yyvsp[0].tv_str)) + 2);
		int ret;
		*p = '@';
		strcpy(p + 1, (yyvsp[0].tv_str));
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		ret = asn1p_ref_add_component((yyval.a_ref), p, 0);
		checkmem(ret == 0);
		free(p);
		free((yyvsp[0].tv_str));
	}
#line 5751 "asn1p_y.c"
    break;

  case 371: /* AtNotationElement: '@' '.' ComponentIdList  */
#line 2996 "asn1p_y.y"
                                  {
		char *p = malloc(strlen((yyvsp[0].tv_str)) + 3);
		int ret;
		p[0] = '@';
		p[1] = '.';
		strcpy(p + 2, (yyvsp[0].tv_str));
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		ret = asn1p_ref_add_component((yyval.a_ref), p, 0);
		checkmem(ret == 0);
		free(p);
		free((yyvsp[0].tv_str));
	}
#line 5768 "asn1p_y.c"
    break;

  case 372: /* ComponentIdList: Identifier  */
#line 3012 "asn1p_y.y"
                   {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5776 "asn1p_y.c"
    break;

  case 373: /* ComponentIdList: ComponentIdList '.' Identifier  */
#line 3015 "asn1p_y.y"
                                         {
		int l1 = strlen((yyvsp[-2].tv_str));
		int l3 = strlen((yyvsp[0].tv_str));
		(yyval.tv_str) = malloc(l1 + 1 + l3 + 1);
		memcpy((yyval.tv_str), (yyvsp[-2].tv_str), l1);
		(yyval.tv_str)[l1] = '.';
		memcpy((yyval.tv_str) + l1 + 1, (yyvsp[0].tv_str), l3);
		(yyval.tv_str)[l1 + 1 + l3] = '\0';
		free((yyvsp[-2].tv_str));
		free((yyvsp[0].tv_str));
	}
#line 5792 "asn1p_y.c"
    break;

  case 374: /* optMarker: %empty  */
#line 3035 "asn1p_y.y"
        {
		(yyval.a_marker).flags = EM_NOMARK;
		(yyval.a_marker).default_value = 0;
	}
#line 5801 "asn1p_y.c"
    break;

  case 375: /* optMarker: Marker  */
#line 3039 "asn1p_y.y"
                 { (yyval.a_marker) = (yyvsp[0].a_marker); }
#line 5807 "asn1p_y.c"
    break;

  case 376: /* Marker: TOK_OPTIONAL  */
#line 3043 "asn1p_y.y"
                     {
		(yyval.a_marker).flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_marker).default_value = 0;
	}
#line 5816 "asn1p_y.c"
    break;

  case 377: /* Marker: TOK_DEFAULT Value  */
#line 3047 "asn1p_y.y"
                            {
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = (yyvsp[0].a_value);
	}
#line 5825 "asn1p_y.c"
    break;

  case 378: /* IdentifierList: IdentifierElement  */
#line 3054 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 5835 "asn1p_y.c"
    break;

  case 379: /* IdentifierList: IdentifierList ',' IdentifierElement  */
#line 3059 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 5844 "asn1p_y.c"
    break;

  case 380: /* IdentifierElement: Identifier  */
#line 3065 "asn1p_y.y"
               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
    }
#line 5856 "asn1p_y.c"
    break;

  case 381: /* NamedNumberList: NamedNumber  */
#line 3074 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5866 "asn1p_y.c"
    break;

  case 382: /* NamedNumberList: NamedNumberList ',' NamedNumber  */
#line 3079 "asn1p_y.y"
                                          {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5875 "asn1p_y.c"
    break;

  case 383: /* NamedNumber: Identifier '(' SignedNumber ')'  */
#line 3086 "asn1p_y.y"
                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5888 "asn1p_y.c"
    break;

  case 384: /* NamedNumber: Identifier '(' DefinedValue ')'  */
#line 3094 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5901 "asn1p_y.c"
    break;

  case 385: /* NamedBitList: NamedBit  */
#line 3104 "asn1p_y.y"
                 {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5911 "asn1p_y.c"
    break;

  case 386: /* NamedBitList: NamedBitList ',' NamedBit  */
#line 3109 "asn1p_y.y"
                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5920 "asn1p_y.c"
    break;

  case 387: /* NamedBit: Identifier '(' "number" ')'  */
#line 3116 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = asn1p_value_fromint((yyvsp[-1].a_int));
	}
#line 5933 "asn1p_y.c"
    break;

  case 388: /* NamedBit: Identifier '(' DefinedValue ')'  */
#line 3124 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5946 "asn1p_y.c"
    break;

  case 389: /* Enumerations: UniverationList  */
#line 3134 "asn1p_y.y"
                    {
		(yyval.a_expr) = (yyvsp[0].a_expr);
        asn1p_expr_t *first_memb = TQ_FIRST(&((yyval.a_expr)->members));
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
#line 5964 "asn1p_y.c"
    break;

  case 390: /* UniverationList: UniverationElement  */
#line 3149 "asn1p_y.y"
                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5974 "asn1p_y.c"
    break;

  case 391: /* UniverationList: UniverationList ',' UniverationElement  */
#line 3154 "asn1p_y.y"
                                                 {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5983 "asn1p_y.c"
    break;

  case 392: /* UniverationElement: Identifier  */
#line 3161 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
	}
#line 5995 "asn1p_y.c"
    break;

  case 393: /* UniverationElement: Identifier '(' SignedNumber ')'  */
#line 3168 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6008 "asn1p_y.c"
    break;

  case 394: /* UniverationElement: Identifier '(' DefinedValue ')'  */
#line 3176 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6021 "asn1p_y.c"
    break;

  case 395: /* UniverationElement: SignedNumber  */
#line 3184 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 6033 "asn1p_y.c"
    break;

  case 396: /* UniverationElement: "..."  */
#line 3191 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
	}
#line 6046 "asn1p_y.c"
    break;

  case 397: /* SignedNumber: "number"  */
#line 3202 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 6055 "asn1p_y.c"
    break;

  case 398: /* SignedNumber: "negative number"  */
#line 3206 "asn1p_y.y"
                              {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 6064 "asn1p_y.c"
    break;

  case 399: /* RealValue: TOK_realnumber  */
#line 3213 "asn1p_y.y"
                       {
		(yyval.a_value) = asn1p_value_fromdouble((yyvsp[0].a_dbl));
		checkmem((yyval.a_value));
	}
#line 6073 "asn1p_y.c"
    break;

  case 400: /* optTag: %empty  */
#line 3244 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 6079 "asn1p_y.c"
    break;

  case 401: /* optTag: Tag optJerInstructions  */
#line 3245 "asn1p_y.y"
                             {
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).tag = (yyvsp[-1].a_tag);
    }
#line 6088 "asn1p_y.c"
    break;

  case 402: /* optTag: TagBeforeTag  */
#line 3249 "asn1p_y.y"
                   {
        memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix)));
        YYABORT;
    }
#line 6097 "asn1p_y.c"
    break;

  case 403: /* optTag: TOK_jer_base64 optTag  */
#line 3253 "asn1p_y.y"
                            {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 6107 "asn1p_y.c"
    break;

  case 404: /* optTag: TOK_jer_instruction optTag  */
#line 3258 "asn1p_y.y"
                                 {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 6117 "asn1p_y.c"
    break;

  case 405: /* optJerInstructions: %empty  */
#line 3266 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 6123 "asn1p_y.c"
    break;

  case 406: /* optJerInstructions: TOK_jer_base64 optJerInstructions  */
#line 3267 "asn1p_y.y"
                                        {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 6133 "asn1p_y.c"
    break;

  case 407: /* optJerInstructions: TOK_jer_instruction optJerInstructions  */
#line 3272 "asn1p_y.y"
                                             {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 6143 "asn1p_y.c"
    break;

  case 408: /* TagBeforeTag: Tag optJerInstructions Tag  */
#line 3284 "asn1p_y.y"
                                   {
		fprintf(stderr,
			"FATAL: %s:%d: a tag written directly before another "
			"tag (X.680 31.2.1) is not supported: give the inner "
			"tagged type a name of its own, T ::= [1] U with "
			"U ::= [2] INTEGER\n",
			ASN_FILENAME, yylineno);
		asn1p_jer_clear(&(yyvsp[-1].a_prefix).jer);
	}
#line 6157 "asn1p_y.c"
    break;

  case 409: /* Tag: TagTypeValue TagPlicit  */
#line 3296 "asn1p_y.y"
                               {
		(yyval.a_tag) = (yyvsp[-1].a_tag);
		(yyval.a_tag).tag_mode = (yyvsp[0].a_tag).tag_mode;
	}
#line 6166 "asn1p_y.c"
    break;

  case 410: /* TagTypeValue: '[' TagClass "number" ']'  */
#line 3303 "asn1p_y.y"
                                    {
		(yyval.a_tag) = (yyvsp[-2].a_tag);
		(yyval.a_tag).tag_value = (yyvsp[-1].a_int);
	}
#line 6175 "asn1p_y.c"
    break;

  case 411: /* TagClass: %empty  */
#line 3309 "asn1p_y.y"
        { (yyval.a_tag).tag_class = TC_CONTEXT_SPECIFIC; }
#line 6181 "asn1p_y.c"
    break;

  case 412: /* TagClass: TOK_UNIVERSAL  */
#line 3310 "asn1p_y.y"
                        { (yyval.a_tag).tag_class = TC_UNIVERSAL; }
#line 6187 "asn1p_y.c"
    break;

  case 413: /* TagClass: TOK_APPLICATION  */
#line 3311 "asn1p_y.y"
                          { (yyval.a_tag).tag_class = TC_APPLICATION; }
#line 6193 "asn1p_y.c"
    break;

  case 414: /* TagClass: TOK_PRIVATE  */
#line 3312 "asn1p_y.y"
                      { (yyval.a_tag).tag_class = TC_PRIVATE; }
#line 6199 "asn1p_y.c"
    break;

  case 415: /* TagPlicit: %empty  */
#line 3316 "asn1p_y.y"
        { (yyval.a_tag).tag_mode = TM_DEFAULT; }
#line 6205 "asn1p_y.c"
    break;

  case 416: /* TagPlicit: TOK_IMPLICIT  */
#line 3317 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_IMPLICIT; }
#line 6211 "asn1p_y.c"
    break;

  case 417: /* TagPlicit: TOK_EXPLICIT  */
#line 3318 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_EXPLICIT; }
#line 6217 "asn1p_y.c"
    break;

  case 418: /* TypeRefName: TOK_typereference  */
#line 3322 "asn1p_y.y"
                          {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6226 "asn1p_y.c"
    break;

  case 419: /* TypeRefName: TOK_capitalreference  */
#line 3326 "asn1p_y.y"
                               {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6235 "asn1p_y.c"
    break;

  case 420: /* optIdentifier: %empty  */
#line 3334 "asn1p_y.y"
        { (yyval.tv_str) = 0; }
#line 6241 "asn1p_y.c"
    break;

  case 421: /* optIdentifier: Identifier  */
#line 3335 "asn1p_y.y"
                     {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6249 "asn1p_y.c"
    break;

  case 422: /* Identifier: "identifier"  */
#line 3341 "asn1p_y.y"
                       {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6258 "asn1p_y.c"
    break;

  case 423: /* IdentifierAsReference: Identifier  */
#line 3348 "asn1p_y.y"
               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_lowercase);
		free((yyvsp[0].tv_str));
    }
#line 6268 "asn1p_y.c"
    break;

  case 424: /* IdentifierAsValue: IdentifierAsReference  */
#line 3355 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[0].a_ref), 0);
    }
#line 6276 "asn1p_y.c"
    break;


#line 6280 "asn1p_y.c"

      default: break;
    }
  /* User semantic actions sometimes alter yychar, and that requires
     that yytoken be updated with the new translation.  We take the
     approach of translating immediately before every use of yytoken.
     One alternative is translating here after every semantic action,
     but that translation would be missed if the semantic action invokes
     YYABORT, YYACCEPT, or YYERROR immediately after altering yychar or
     if it invokes YYBACKUP.  In the case of YYABORT or YYACCEPT, an
     incorrect destructor might then be invoked immediately.  In the
     case of YYERROR or YYBACKUP, subsequent parser actions might lead
     to an incorrect destructor call or verbose syntax error message
     before the lookahead is translated.  */
  YY_SYMBOL_PRINT ("-> $$ =", YY_CAST (yysymbol_kind_t, yyr1[yyn]), &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;

  *++yyvsp = yyval;

  /* Now 'shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */
  {
    const int yylhs = yyr1[yyn] - YYNTOKENS;
    const int yyi = yypgoto[yylhs] + *yyssp;
    yystate = (0 <= yyi && yyi <= YYLAST && yycheck[yyi] == *yyssp
               ? yytable[yyi]
               : yydefgoto[yylhs]);
  }

  goto yynewstate;


/*--------------------------------------.
| yyerrlab -- here on detecting error.  |
`--------------------------------------*/
yyerrlab:
  /* Make sure we have latest lookahead translation.  See comments at
     user semantic actions for why this is necessary.  */
  yytoken = yychar == YYEMPTY ? YYSYMBOL_YYEMPTY : YYTRANSLATE (yychar);
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
      yyerror (param, YY_("syntax error"));
    }

  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
         error, discard it.  */

      if (yychar <= YYEOF)
        {
          /* Return failure if at end of input.  */
          if (yychar == YYEOF)
            YYABORT;
        }
      else
        {
          yydestruct ("Error: discarding",
                      yytoken, &yylval, param);
          yychar = YYEMPTY;
        }
    }

  /* Else will try to reuse lookahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:
  /* Pacify compilers when the user code never invokes YYERROR and the
     label yyerrorlab therefore never appears in user code.  */
  if (0)
    YYERROR;
  ++yynerrs;

  /* Do not reclaim the symbols of the rule whose action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;      /* Each real token shifted decrements this.  */

  /* Pop stack until we find a state that shifts the error token.  */
  for (;;)
    {
      yyn = yypact[yystate];
      if (!yypact_value_is_default (yyn))
        {
          yyn += YYSYMBOL_YYerror;
          if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYSYMBOL_YYerror)
            {
              yyn = yytable[yyn];
              if (0 < yyn)
                break;
            }
        }

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
        YYABORT;


      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp, param);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END


  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", YY_ACCESSING_SYMBOL (yyn), yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturnlab;


/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturnlab;


/*-----------------------------------------------------------.
| yyexhaustedlab -- YYNOMEM (memory exhaustion) comes here.  |
`-----------------------------------------------------------*/
yyexhaustedlab:
  yyerror (param, YY_("memory exhausted"));
  yyresult = 2;
  goto yyreturnlab;


/*----------------------------------------------------------.
| yyreturnlab -- parsing is finished, clean up and return.  |
`----------------------------------------------------------*/
yyreturnlab:
  if (yychar != YYEMPTY)
    {
      /* Make sure we have latest lookahead translation.  See comments at
         user semantic actions for why this is necessary.  */
      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval, param);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp, param);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif

  return yyresult;
}

#line 3359 "asn1p_y.y"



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
