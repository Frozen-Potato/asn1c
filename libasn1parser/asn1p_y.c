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
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
#include <assert.h>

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
static void _fixup_anonymous_identifier(asn1p_expr_t *expr);

static asn1p_module_t *currentModule;
#define	NEW_EXPR()	(asn1p_expr_new(yylineno, currentModule))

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


#line 210 "asn1p_y.c"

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
  YYSYMBOL_TOK_number = 12,                /* "number"  */
  YYSYMBOL_TOK_number_negative = 13,       /* "negative number"  */
  YYSYMBOL_TOK_realnumber = 14,            /* TOK_realnumber  */
  YYSYMBOL_TOK_tuple = 15,                 /* TOK_tuple  */
  YYSYMBOL_TOK_quadruple = 16,             /* TOK_quadruple  */
  YYSYMBOL_TOK_typereference = 17,         /* TOK_typereference  */
  YYSYMBOL_TOK_capitalreference = 18,      /* TOK_capitalreference  */
  YYSYMBOL_TOK_typefieldreference = 19,    /* TOK_typefieldreference  */
  YYSYMBOL_TOK_valuefieldreference = 20,   /* TOK_valuefieldreference  */
  YYSYMBOL_TOK_Literal = 21,               /* TOK_Literal  */
  YYSYMBOL_TOK_ExtValue_BIT_STRING = 22,   /* TOK_ExtValue_BIT_STRING  */
  YYSYMBOL_TOK_ABSENT = 23,                /* TOK_ABSENT  */
  YYSYMBOL_TOK_ABSTRACT_SYNTAX = 24,       /* TOK_ABSTRACT_SYNTAX  */
  YYSYMBOL_TOK_ALL = 25,                   /* TOK_ALL  */
  YYSYMBOL_TOK_ANY = 26,                   /* TOK_ANY  */
  YYSYMBOL_TOK_APPLICATION = 27,           /* TOK_APPLICATION  */
  YYSYMBOL_TOK_AUTOMATIC = 28,             /* TOK_AUTOMATIC  */
  YYSYMBOL_TOK_BEGIN = 29,                 /* TOK_BEGIN  */
  YYSYMBOL_TOK_BIT = 30,                   /* TOK_BIT  */
  YYSYMBOL_TOK_BMPString = 31,             /* TOK_BMPString  */
  YYSYMBOL_TOK_BOOLEAN = 32,               /* TOK_BOOLEAN  */
  YYSYMBOL_TOK_BY = 33,                    /* TOK_BY  */
  YYSYMBOL_TOK_CHARACTER = 34,             /* TOK_CHARACTER  */
  YYSYMBOL_TOK_CHOICE = 35,                /* TOK_CHOICE  */
  YYSYMBOL_TOK_CLASS = 36,                 /* TOK_CLASS  */
  YYSYMBOL_TOK_COMPONENT = 37,             /* TOK_COMPONENT  */
  YYSYMBOL_TOK_COMPONENTS = 38,            /* TOK_COMPONENTS  */
  YYSYMBOL_TOK_CONSTRAINED = 39,           /* TOK_CONSTRAINED  */
  YYSYMBOL_TOK_CONTAINING = 40,            /* TOK_CONTAINING  */
  YYSYMBOL_TOK_DEFAULT = 41,               /* TOK_DEFAULT  */
  YYSYMBOL_TOK_DEFINITIONS = 42,           /* TOK_DEFINITIONS  */
  YYSYMBOL_TOK_DEFINED = 43,               /* TOK_DEFINED  */
  YYSYMBOL_TOK_EMBEDDED = 44,              /* TOK_EMBEDDED  */
  YYSYMBOL_TOK_ENCODED = 45,               /* TOK_ENCODED  */
  YYSYMBOL_TOK_ENCODING_CONTROL = 46,      /* TOK_ENCODING_CONTROL  */
  YYSYMBOL_TOK_END = 47,                   /* TOK_END  */
  YYSYMBOL_TOK_ENUMERATED = 48,            /* TOK_ENUMERATED  */
  YYSYMBOL_TOK_EXPLICIT = 49,              /* TOK_EXPLICIT  */
  YYSYMBOL_TOK_EXPORTS = 50,               /* TOK_EXPORTS  */
  YYSYMBOL_TOK_EXTENSIBILITY = 51,         /* TOK_EXTENSIBILITY  */
  YYSYMBOL_TOK_EXTERNAL = 52,              /* TOK_EXTERNAL  */
  YYSYMBOL_TOK_FALSE = 53,                 /* TOK_FALSE  */
  YYSYMBOL_TOK_FROM = 54,                  /* TOK_FROM  */
  YYSYMBOL_TOK_GeneralizedTime = 55,       /* TOK_GeneralizedTime  */
  YYSYMBOL_TOK_GeneralString = 56,         /* TOK_GeneralString  */
  YYSYMBOL_TOK_GraphicString = 57,         /* TOK_GraphicString  */
  YYSYMBOL_TOK_IA5String = 58,             /* TOK_IA5String  */
  YYSYMBOL_TOK_IDENTIFIER = 59,            /* TOK_IDENTIFIER  */
  YYSYMBOL_TOK_IMPLICIT = 60,              /* TOK_IMPLICIT  */
  YYSYMBOL_TOK_IMPLIED = 61,               /* TOK_IMPLIED  */
  YYSYMBOL_TOK_IMPORTS = 62,               /* TOK_IMPORTS  */
  YYSYMBOL_TOK_INCLUDES = 63,              /* TOK_INCLUDES  */
  YYSYMBOL_TOK_INSTANCE = 64,              /* TOK_INSTANCE  */
  YYSYMBOL_TOK_INSTRUCTIONS = 65,          /* TOK_INSTRUCTIONS  */
  YYSYMBOL_TOK_INTEGER = 66,               /* TOK_INTEGER  */
  YYSYMBOL_TOK_ISO646String = 67,          /* TOK_ISO646String  */
  YYSYMBOL_TOK_MAX = 68,                   /* TOK_MAX  */
  YYSYMBOL_TOK_MIN = 69,                   /* TOK_MIN  */
  YYSYMBOL_TOK_MINUS_INFINITY = 70,        /* TOK_MINUS_INFINITY  */
  YYSYMBOL_TOK_NULL = 71,                  /* TOK_NULL  */
  YYSYMBOL_TOK_NumericString = 72,         /* TOK_NumericString  */
  YYSYMBOL_TOK_OBJECT = 73,                /* TOK_OBJECT  */
  YYSYMBOL_TOK_ObjectDescriptor = 74,      /* TOK_ObjectDescriptor  */
  YYSYMBOL_TOK_OCTET = 75,                 /* TOK_OCTET  */
  YYSYMBOL_TOK_OF = 76,                    /* TOK_OF  */
  YYSYMBOL_TOK_OPTIONAL = 77,              /* TOK_OPTIONAL  */
  YYSYMBOL_TOK_PATTERN = 78,               /* TOK_PATTERN  */
  YYSYMBOL_TOK_PDV = 79,                   /* TOK_PDV  */
  YYSYMBOL_TOK_PLUS_INFINITY = 80,         /* TOK_PLUS_INFINITY  */
  YYSYMBOL_TOK_PRESENT = 81,               /* TOK_PRESENT  */
  YYSYMBOL_TOK_PrintableString = 82,       /* TOK_PrintableString  */
  YYSYMBOL_TOK_PRIVATE = 83,               /* TOK_PRIVATE  */
  YYSYMBOL_TOK_REAL = 84,                  /* TOK_REAL  */
  YYSYMBOL_TOK_RELATIVE_OID = 85,          /* TOK_RELATIVE_OID  */
  YYSYMBOL_TOK_SEQUENCE = 86,              /* TOK_SEQUENCE  */
  YYSYMBOL_TOK_SET = 87,                   /* TOK_SET  */
  YYSYMBOL_TOK_SIZE = 88,                  /* TOK_SIZE  */
  YYSYMBOL_TOK_STRING = 89,                /* TOK_STRING  */
  YYSYMBOL_TOK_SYNTAX = 90,                /* TOK_SYNTAX  */
  YYSYMBOL_TOK_T61String = 91,             /* TOK_T61String  */
  YYSYMBOL_TOK_TAGS = 92,                  /* TOK_TAGS  */
  YYSYMBOL_TOK_TeletexString = 93,         /* TOK_TeletexString  */
  YYSYMBOL_TOK_TRUE = 94,                  /* TOK_TRUE  */
  YYSYMBOL_TOK_TYPE_IDENTIFIER = 95,       /* TOK_TYPE_IDENTIFIER  */
  YYSYMBOL_TOK_UNIQUE = 96,                /* TOK_UNIQUE  */
  YYSYMBOL_TOK_UNIVERSAL = 97,             /* TOK_UNIVERSAL  */
  YYSYMBOL_TOK_UniversalString = 98,       /* TOK_UniversalString  */
  YYSYMBOL_TOK_UTCTime = 99,               /* TOK_UTCTime  */
  YYSYMBOL_TOK_UTF8String = 100,           /* TOK_UTF8String  */
  YYSYMBOL_TOK_VideotexString = 101,       /* TOK_VideotexString  */
  YYSYMBOL_TOK_VisibleString = 102,        /* TOK_VisibleString  */
  YYSYMBOL_TOK_WITH = 103,                 /* TOK_WITH  */
  YYSYMBOL_UTF8_BOM = 104,                 /* "UTF-8 byte order mark"  */
  YYSYMBOL_TOK_EXCEPT = 105,               /* TOK_EXCEPT  */
  YYSYMBOL_106_ = 106,                     /* '^'  */
  YYSYMBOL_TOK_INTERSECTION = 107,         /* TOK_INTERSECTION  */
  YYSYMBOL_108_ = 108,                     /* '|'  */
  YYSYMBOL_TOK_UNION = 109,                /* TOK_UNION  */
  YYSYMBOL_TOK_TwoDots = 110,              /* ".."  */
  YYSYMBOL_TOK_ThreeDots = 111,            /* "..."  */
  YYSYMBOL_TOK_jer_base64 = 112,           /* TOK_jer_base64  */
  YYSYMBOL_TOK_jer_instruction = 113,      /* TOK_jer_instruction  */
  YYSYMBOL_TOK_jer_control = 114,          /* TOK_jer_control  */
  YYSYMBOL_115_concrete_TypeDeclaration_ = 115, /* "concrete TypeDeclaration"  */
  YYSYMBOL_116_ = 116,                     /* '{'  */
  YYSYMBOL_117_ = 117,                     /* '}'  */
  YYSYMBOL_118_ = 118,                     /* '('  */
  YYSYMBOL_119_ = 119,                     /* ')'  */
  YYSYMBOL_120_ = 120,                     /* ';'  */
  YYSYMBOL_121_ = 121,                     /* ','  */
  YYSYMBOL_122_ = 122,                     /* ':'  */
  YYSYMBOL_123_ = 123,                     /* '['  */
  YYSYMBOL_124_ = 124,                     /* ']'  */
  YYSYMBOL_125_ = 125,                     /* '!'  */
  YYSYMBOL_126_ = 126,                     /* '.'  */
  YYSYMBOL_127_ = 127,                     /* '<'  */
  YYSYMBOL_128_ = 128,                     /* '@'  */
  YYSYMBOL_YYACCEPT = 129,                 /* $accept  */
  YYSYMBOL_ParsedGrammar = 130,            /* ParsedGrammar  */
  YYSYMBOL_ModuleList = 131,               /* ModuleList  */
  YYSYMBOL_ModuleDefinition = 132,         /* ModuleDefinition  */
  YYSYMBOL_133_1 = 133,                    /* $@1  */
  YYSYMBOL_optObjectIdentifier = 134,      /* optObjectIdentifier  */
  YYSYMBOL_ObjectIdentifier = 135,         /* ObjectIdentifier  */
  YYSYMBOL_ObjectIdentifierBody = 136,     /* ObjectIdentifierBody  */
  YYSYMBOL_ObjectIdentifierElement = 137,  /* ObjectIdentifierElement  */
  YYSYMBOL_optModuleDefinitionFlags = 138, /* optModuleDefinitionFlags  */
  YYSYMBOL_ModuleDefinitionFlags = 139,    /* ModuleDefinitionFlags  */
  YYSYMBOL_ModuleDefinitionFlag = 140,     /* ModuleDefinitionFlag  */
  YYSYMBOL_optModuleBody = 141,            /* optModuleBody  */
  YYSYMBOL_ModuleBody = 142,               /* ModuleBody  */
  YYSYMBOL_AssignmentList = 143,           /* AssignmentList  */
  YYSYMBOL_Assignment = 144,               /* Assignment  */
  YYSYMBOL_optImports = 145,               /* optImports  */
  YYSYMBOL_ImportsDefinition = 146,        /* ImportsDefinition  */
  YYSYMBOL_optImportsBundleSet = 147,      /* optImportsBundleSet  */
  YYSYMBOL_ImportsBundleSet = 148,         /* ImportsBundleSet  */
  YYSYMBOL_AssignedIdentifier = 149,       /* AssignedIdentifier  */
  YYSYMBOL_ImportsBundle = 150,            /* ImportsBundle  */
  YYSYMBOL_ImportsList = 151,              /* ImportsList  */
  YYSYMBOL_ImportsElement = 152,           /* ImportsElement  */
  YYSYMBOL_optExports = 153,               /* optExports  */
  YYSYMBOL_ExportsDefinition = 154,        /* ExportsDefinition  */
  YYSYMBOL_ExportsBody = 155,              /* ExportsBody  */
  YYSYMBOL_ExportsElement = 156,           /* ExportsElement  */
  YYSYMBOL_ValueSet = 157,                 /* ValueSet  */
  YYSYMBOL_ValueSetTypeAssignment = 158,   /* ValueSetTypeAssignment  */
  YYSYMBOL_DefinedType = 159,              /* DefinedType  */
  YYSYMBOL_DataTypeReference = 160,        /* DataTypeReference  */
  YYSYMBOL_ParameterArgumentList = 161,    /* ParameterArgumentList  */
  YYSYMBOL_ParameterArgumentName = 162,    /* ParameterArgumentName  */
  YYSYMBOL_ActualParameterList = 163,      /* ActualParameterList  */
  YYSYMBOL_ActualParameter = 164,          /* ActualParameter  */
  YYSYMBOL_165_2 = 165,                    /* $@2  */
  YYSYMBOL_optComponentTypeLists = 166,    /* optComponentTypeLists  */
  YYSYMBOL_ComponentTypeLists = 167,       /* ComponentTypeLists  */
  YYSYMBOL_ComponentType = 168,            /* ComponentType  */
  YYSYMBOL_AlternativeTypeLists = 169,     /* AlternativeTypeLists  */
  YYSYMBOL_AlternativeType = 170,          /* AlternativeType  */
  YYSYMBOL_ObjectClass = 171,              /* ObjectClass  */
  YYSYMBOL_optUNIQUE = 172,                /* optUNIQUE  */
  YYSYMBOL_FieldSpec = 173,                /* FieldSpec  */
  YYSYMBOL_ClassField = 174,               /* ClassField  */
  YYSYMBOL_optWithSyntax = 175,            /* optWithSyntax  */
  YYSYMBOL_WithSyntax = 176,               /* WithSyntax  */
  YYSYMBOL_177_3 = 177,                    /* $@3  */
  YYSYMBOL_WithSyntaxList = 178,           /* WithSyntaxList  */
  YYSYMBOL_WithSyntaxToken = 179,          /* WithSyntaxToken  */
  YYSYMBOL_ExtensionAndException = 180,    /* ExtensionAndException  */
  YYSYMBOL_Type = 181,                     /* Type  */
  YYSYMBOL_TaggedType = 182,               /* TaggedType  */
  YYSYMBOL_DefinedUntaggedType = 183,      /* DefinedUntaggedType  */
  YYSYMBOL_UntaggedType = 184,             /* UntaggedType  */
  YYSYMBOL_MaybeIndirectTaggedType = 185,  /* MaybeIndirectTaggedType  */
  YYSYMBOL_NSTD_IndirectMarker = 186,      /* NSTD_IndirectMarker  */
  YYSYMBOL_MaybeIndirectTypeDeclaration = 187, /* MaybeIndirectTypeDeclaration  */
  YYSYMBOL_TypeDeclaration = 188,          /* TypeDeclaration  */
  YYSYMBOL_ConcreteTypeDeclaration = 189,  /* ConcreteTypeDeclaration  */
  YYSYMBOL_ComplexTypeReference = 190,     /* ComplexTypeReference  */
  YYSYMBOL_ComplexTypeReferenceAmpList = 191, /* ComplexTypeReferenceAmpList  */
  YYSYMBOL_ComplexTypeReferenceElement = 192, /* ComplexTypeReferenceElement  */
  YYSYMBOL_PrimitiveFieldReference = 193,  /* PrimitiveFieldReference  */
  YYSYMBOL_FieldName = 194,                /* FieldName  */
  YYSYMBOL_DefinedObjectClass = 195,       /* DefinedObjectClass  */
  YYSYMBOL_ValueAssignment = 196,          /* ValueAssignment  */
  YYSYMBOL_Value = 197,                    /* Value  */
  YYSYMBOL_198_4 = 198,                    /* $@4  */
  YYSYMBOL_SimpleValue = 199,              /* SimpleValue  */
  YYSYMBOL_DefinedValue = 200,             /* DefinedValue  */
  YYSYMBOL_RestrictedCharacterStringValue = 201, /* RestrictedCharacterStringValue  */
  YYSYMBOL_Opaque = 202,                   /* Opaque  */
  YYSYMBOL_OpaqueFirstToken = 203,         /* OpaqueFirstToken  */
  YYSYMBOL_BasicTypeId = 204,              /* BasicTypeId  */
  YYSYMBOL_BasicTypeId_UniverationCompatible = 205, /* BasicTypeId_UniverationCompatible  */
  YYSYMBOL_BuiltinType = 206,              /* BuiltinType  */
  YYSYMBOL_BasicString = 207,              /* BasicString  */
  YYSYMBOL_UnionMark = 208,                /* UnionMark  */
  YYSYMBOL_IntersectionMark = 209,         /* IntersectionMark  */
  YYSYMBOL_optConstraint = 210,            /* optConstraint  */
  YYSYMBOL_optManyConstraints = 211,       /* optManyConstraints  */
  YYSYMBOL_optSizeOrConstraint = 212,      /* optSizeOrConstraint  */
  YYSYMBOL_Constraint = 213,               /* Constraint  */
  YYSYMBOL_ManyConstraints = 214,          /* ManyConstraints  */
  YYSYMBOL_ConstraintSpec = 215,           /* ConstraintSpec  */
  YYSYMBOL_SubtypeConstraint = 216,        /* SubtypeConstraint  */
  YYSYMBOL_ElementSetSpecs = 217,          /* ElementSetSpecs  */
  YYSYMBOL_ElementSetSpec = 218,           /* ElementSetSpec  */
  YYSYMBOL_Unions = 219,                   /* Unions  */
  YYSYMBOL_Intersections = 220,            /* Intersections  */
  YYSYMBOL_IntersectionElements = 221,     /* IntersectionElements  */
  YYSYMBOL_Elements = 222,                 /* Elements  */
  YYSYMBOL_SubtypeElements = 223,          /* SubtypeElements  */
  YYSYMBOL_PermittedAlphabet = 224,        /* PermittedAlphabet  */
  YYSYMBOL_SizeConstraint = 225,           /* SizeConstraint  */
  YYSYMBOL_PatternConstraint = 226,        /* PatternConstraint  */
  YYSYMBOL_ValueRange = 227,               /* ValueRange  */
  YYSYMBOL_LowerEndValue = 228,            /* LowerEndValue  */
  YYSYMBOL_UpperEndValue = 229,            /* UpperEndValue  */
  YYSYMBOL_SingleValue = 230,              /* SingleValue  */
  YYSYMBOL_BitStringValue = 231,           /* BitStringValue  */
  YYSYMBOL_ContainedSubtype = 232,         /* ContainedSubtype  */
  YYSYMBOL_InnerTypeConstraints = 233,     /* InnerTypeConstraints  */
  YYSYMBOL_SingleTypeConstraint = 234,     /* SingleTypeConstraint  */
  YYSYMBOL_MultipleTypeConstraints = 235,  /* MultipleTypeConstraints  */
  YYSYMBOL_FullSpecification = 236,        /* FullSpecification  */
  YYSYMBOL_PartialSpecification = 237,     /* PartialSpecification  */
  YYSYMBOL_TypeConstraints = 238,          /* TypeConstraints  */
  YYSYMBOL_NamedConstraint = 239,          /* NamedConstraint  */
  YYSYMBOL_optPresenceConstraint = 240,    /* optPresenceConstraint  */
  YYSYMBOL_PresenceConstraint = 241,       /* PresenceConstraint  */
  YYSYMBOL_GeneralConstraint = 242,        /* GeneralConstraint  */
  YYSYMBOL_UserDefinedConstraint = 243,    /* UserDefinedConstraint  */
  YYSYMBOL_244_5 = 244,                    /* $@5  */
  YYSYMBOL_ContentsConstraint = 245,       /* ContentsConstraint  */
  YYSYMBOL_ConstraintRangeSpec = 246,      /* ConstraintRangeSpec  */
  YYSYMBOL_TableConstraint = 247,          /* TableConstraint  */
  YYSYMBOL_SimpleTableConstraint = 248,    /* SimpleTableConstraint  */
  YYSYMBOL_ComponentRelationConstraint = 249, /* ComponentRelationConstraint  */
  YYSYMBOL_AtNotationList = 250,           /* AtNotationList  */
  YYSYMBOL_AtNotationElement = 251,        /* AtNotationElement  */
  YYSYMBOL_ComponentIdList = 252,          /* ComponentIdList  */
  YYSYMBOL_optMarker = 253,                /* optMarker  */
  YYSYMBOL_Marker = 254,                   /* Marker  */
  YYSYMBOL_IdentifierList = 255,           /* IdentifierList  */
  YYSYMBOL_IdentifierElement = 256,        /* IdentifierElement  */
  YYSYMBOL_NamedNumberList = 257,          /* NamedNumberList  */
  YYSYMBOL_NamedNumber = 258,              /* NamedNumber  */
  YYSYMBOL_NamedBitList = 259,             /* NamedBitList  */
  YYSYMBOL_NamedBit = 260,                 /* NamedBit  */
  YYSYMBOL_Enumerations = 261,             /* Enumerations  */
  YYSYMBOL_UniverationList = 262,          /* UniverationList  */
  YYSYMBOL_UniverationElement = 263,       /* UniverationElement  */
  YYSYMBOL_SignedNumber = 264,             /* SignedNumber  */
  YYSYMBOL_RealValue = 265,                /* RealValue  */
  YYSYMBOL_optTag = 266,                   /* optTag  */
  YYSYMBOL_optJerInstructions = 267,       /* optJerInstructions  */
  YYSYMBOL_Tag = 268,                      /* Tag  */
  YYSYMBOL_TagTypeValue = 269,             /* TagTypeValue  */
  YYSYMBOL_TagClass = 270,                 /* TagClass  */
  YYSYMBOL_TagPlicit = 271,                /* TagPlicit  */
  YYSYMBOL_TypeRefName = 272,              /* TypeRefName  */
  YYSYMBOL_optIdentifier = 273,            /* optIdentifier  */
  YYSYMBOL_Identifier = 274,               /* Identifier  */
  YYSYMBOL_IdentifierAsReference = 275,    /* IdentifierAsReference  */
  YYSYMBOL_IdentifierAsValue = 276         /* IdentifierAsValue  */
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
#define YYLAST   1042

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  129
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  148
/* YYNRULES -- Number of rules.  */
#define YYNRULES  361
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  565

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   368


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
       2,     2,     2,   125,     2,     2,     2,     2,     2,     2,
     118,   119,     2,     2,   121,     2,   126,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   122,   120,
     127,     2,     2,     2,   128,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   123,     2,   124,   106,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   116,   108,   117,     2,     2,     2,     2,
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
     105,   107,   109,   110,   111,   112,   113,   114,   115
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   454,   454,   457,   463,   468,   485,   485,   515,   516,
     520,   523,   529,   535,   544,   548,   552,   562,   563,   572,
     575,   584,   587,   590,   593,   597,   620,   621,   630,   643,
     646,   663,   670,   684,   691,   697,   709,   722,   723,   726,
     736,   742,   743,   746,   751,   758,   759,   770,   781,   786,
     793,   799,   805,   815,   816,   828,   831,   834,   842,   847,
     854,   860,   866,   875,   878,   885,   914,   924,   932,   958,
     991,   997,  1013,  1019,  1027,  1038,  1051,  1056,  1061,  1066,
    1072,  1081,  1086,  1093,  1094,  1102,  1110,  1124,  1124,  1152,
    1153,  1156,  1161,  1165,  1175,  1182,  1188,  1195,  1201,  1206,
    1213,  1218,  1221,  1228,  1238,  1239,  1243,  1250,  1260,  1269,
    1279,  1291,  1306,  1331,  1354,  1364,  1375,  1385,  1396,  1418,
    1430,  1431,  1438,  1437,  1446,  1450,  1457,  1461,  1464,  1468,
    1474,  1482,  1491,  1502,  1505,  1514,  1536,  1558,  1583,  1590,
    1609,  1610,  1613,  1614,  1620,  1626,  1632,  1644,  1656,  1662,
    1674,  1689,  1697,  1705,  1716,  1727,  1749,  1757,  1766,  1770,
    1775,  1784,  1789,  1794,  1802,  1825,  1835,  1836,  1837,  1845,
    1845,  1853,  1858,  1863,  1868,  1869,  1870,  1871,  1875,  1882,
    1896,  1914,  1918,  1923,  1931,  1940,  1955,  1956,  1962,  1963,
    1964,  1965,  1966,  1967,  1968,  1969,  1970,  1971,  1972,  1973,
    1974,  1981,  1982,  1983,  1987,  1993,  1998,  2003,  2008,  2013,
    2022,  2023,  2027,  2031,  2032,  2033,  2034,  2035,  2039,  2040,
    2041,  2042,  2046,  2047,  2054,  2054,  2055,  2055,  2059,  2060,
    2064,  2065,  2069,  2070,  2071,  2077,  2083,  2084,  2093,  2093,
    2095,  2098,  2102,  2103,  2109,  2120,  2121,  2127,  2128,  2134,
    2135,  2142,  2143,  2149,  2150,  2161,  2167,  2173,  2174,  2176,
    2177,  2178,  2183,  2188,  2193,  2198,  2210,  2219,  2220,  2226,
    2227,  2232,  2235,  2240,  2248,  2254,  2266,  2269,  2275,  2276,
    2276,  2277,  2279,  2292,  2297,  2303,  2317,  2318,  2322,  2325,
    2328,  2336,  2337,  2338,  2343,  2342,  2354,  2362,  2368,  2380,
    2381,  2382,  2383,  2386,  2389,  2398,  2414,  2420,  2426,  2440,
    2451,  2467,  2470,  2490,  2494,  2498,  2502,  2509,  2514,  2520,
    2529,  2534,  2541,  2549,  2559,  2564,  2571,  2579,  2589,  2604,
    2609,  2616,  2623,  2631,  2639,  2646,  2657,  2661,  2668,  2699,
    2700,  2704,  2709,  2717,  2718,  2723,  2731,  2738,  2744,  2745,
    2746,  2747,  2751,  2752,  2753,  2757,  2761,  2769,  2770,  2776,
    2783,  2790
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
  "\"number\"", "\"negative number\"", "TOK_realnumber", "TOK_tuple",
  "TOK_quadruple", "TOK_typereference", "TOK_capitalreference",
  "TOK_typefieldreference", "TOK_valuefieldreference", "TOK_Literal",
  "TOK_ExtValue_BIT_STRING", "TOK_ABSENT", "TOK_ABSTRACT_SYNTAX",
  "TOK_ALL", "TOK_ANY", "TOK_APPLICATION", "TOK_AUTOMATIC", "TOK_BEGIN",
  "TOK_BIT", "TOK_BMPString", "TOK_BOOLEAN", "TOK_BY", "TOK_CHARACTER",
  "TOK_CHOICE", "TOK_CLASS", "TOK_COMPONENT", "TOK_COMPONENTS",
  "TOK_CONSTRAINED", "TOK_CONTAINING", "TOK_DEFAULT", "TOK_DEFINITIONS",
  "TOK_DEFINED", "TOK_EMBEDDED", "TOK_ENCODED", "TOK_ENCODING_CONTROL",
  "TOK_END", "TOK_ENUMERATED", "TOK_EXPLICIT", "TOK_EXPORTS",
  "TOK_EXTENSIBILITY", "TOK_EXTERNAL", "TOK_FALSE", "TOK_FROM",
  "TOK_GeneralizedTime", "TOK_GeneralString", "TOK_GraphicString",
  "TOK_IA5String", "TOK_IDENTIFIER", "TOK_IMPLICIT", "TOK_IMPLIED",
  "TOK_IMPORTS", "TOK_INCLUDES", "TOK_INSTANCE", "TOK_INSTRUCTIONS",
  "TOK_INTEGER", "TOK_ISO646String", "TOK_MAX", "TOK_MIN",
  "TOK_MINUS_INFINITY", "TOK_NULL", "TOK_NumericString", "TOK_OBJECT",
  "TOK_ObjectDescriptor", "TOK_OCTET", "TOK_OF", "TOK_OPTIONAL",
  "TOK_PATTERN", "TOK_PDV", "TOK_PLUS_INFINITY", "TOK_PRESENT",
  "TOK_PrintableString", "TOK_PRIVATE", "TOK_REAL", "TOK_RELATIVE_OID",
  "TOK_SEQUENCE", "TOK_SET", "TOK_SIZE", "TOK_STRING", "TOK_SYNTAX",
  "TOK_T61String", "TOK_TAGS", "TOK_TeletexString", "TOK_TRUE",
  "TOK_TYPE_IDENTIFIER", "TOK_UNIQUE", "TOK_UNIVERSAL",
  "TOK_UniversalString", "TOK_UTCTime", "TOK_UTF8String",
  "TOK_VideotexString", "TOK_VisibleString", "TOK_WITH",
  "\"UTF-8 byte order mark\"", "TOK_EXCEPT", "'^'", "TOK_INTERSECTION",
  "'|'", "TOK_UNION", "\"..\"", "\"...\"", "TOK_jer_base64",
  "TOK_jer_instruction", "TOK_jer_control", "\"concrete TypeDeclaration\"",
  "'{'", "'}'", "'('", "')'", "';'", "','", "':'", "'['", "']'", "'!'",
  "'.'", "'<'", "'@'", "$accept", "ParsedGrammar", "ModuleList",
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
  "ComponentTypeLists", "ComponentType", "AlternativeTypeLists",
  "AlternativeType", "ObjectClass", "optUNIQUE", "FieldSpec", "ClassField",
  "optWithSyntax", "WithSyntax", "$@3", "WithSyntaxList",
  "WithSyntaxToken", "ExtensionAndException", "Type", "TaggedType",
  "DefinedUntaggedType", "UntaggedType", "MaybeIndirectTaggedType",
  "NSTD_IndirectMarker", "MaybeIndirectTypeDeclaration", "TypeDeclaration",
  "ConcreteTypeDeclaration", "ComplexTypeReference",
  "ComplexTypeReferenceAmpList", "ComplexTypeReferenceElement",
  "PrimitiveFieldReference", "FieldName", "DefinedObjectClass",
  "ValueAssignment", "Value", "$@4", "SimpleValue", "DefinedValue",
  "RestrictedCharacterStringValue", "Opaque", "OpaqueFirstToken",
  "BasicTypeId", "BasicTypeId_UniverationCompatible", "BuiltinType",
  "BasicString", "UnionMark", "IntersectionMark", "optConstraint",
  "optManyConstraints", "optSizeOrConstraint", "Constraint",
  "ManyConstraints", "ConstraintSpec", "SubtypeConstraint",
  "ElementSetSpecs", "ElementSetSpec", "Unions", "Intersections",
  "IntersectionElements", "Elements", "SubtypeElements",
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
  "optJerInstructions", "Tag", "TagTypeValue", "TagClass", "TagPlicit",
  "TypeRefName", "optIdentifier", "Identifier", "IdentifierAsReference",
  "IdentifierAsValue", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-391)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-357)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
     202,  -391,  -391,   293,    42,   293,  -391,  -391,   293,  -391,
    -391,   -17,    49,   109,  -391,  -391,  -391,  -391,    70,  -391,
      84,   233,  -391,  -391,   182,   159,   117,   145,   181,   176,
     242,   233,  -391,   154,  -391,  -391,  -391,  -391,  -391,   246,
    -391,  -391,   317,    83,   241,  -391,   218,  -391,   192,  -391,
     209,  -391,   183,  -391,  -391,   216,   863,  -391,  -391,  -391,
     248,   200,  -391,   203,   248,  -391,   -18,  -391,   239,  -391,
    -391,   329,  -391,  -391,  -391,  -391,  -391,  -391,  -391,  -391,
    -391,  -391,  -391,  -391,  -391,   863,  -391,  -391,  -391,  -391,
    -391,    16,   123,  -391,  -391,  -391,  -391,   293,   248,   257,
     281,  -391,    76,   123,   123,   804,   195,   350,  -391,   940,
     260,   103,   376,   -17,  -391,  -391,  -391,   283,  -391,  -391,
    -391,  -391,   155,   168,   289,   368,   327,  -391,   343,   318,
     354,   319,  -391,  -391,   364,   325,  -391,   384,   356,  -391,
    -391,   144,   153,  -391,  -391,   127,  -391,   324,   330,  -391,
      38,  -391,  -391,  -391,  -391,   940,  -391,  -391,  -391,  -391,
     435,   333,   328,   331,  -391,   260,   260,  -391,  -391,  -391,
    -391,   323,  -391,  -391,   358,   293,   390,    17,   417,   337,
    -391,    85,  -391,    67,   375,   444,  -391,  -391,   330,    30,
     373,   380,  -391,  -391,    30,   387,    37,   804,   248,  -391,
    -391,   330,  -391,  -391,   717,   336,   340,   503,  -391,  -391,
    -391,  -391,  -391,  -391,  -391,  -391,  -391,  -391,  -391,   334,
     342,  -391,  -391,  -391,  -391,  -391,  -391,  -391,  -391,  -391,
    -391,  -391,   344,  -391,  -391,   382,     8,   166,  -391,  -391,
    -391,  -391,   345,  -391,  -391,  -391,  -391,   169,  -391,  -391,
     444,   444,   347,   179,  -391,  -391,  -391,  -391,   123,  -391,
     348,   349,  -391,  -391,   351,  -391,   180,  -391,   355,  -391,
     398,   361,   360,  -391,  -391,    50,   123,   353,   357,   370,
     447,   123,   449,   330,   123,  -391,   220,   359,  -391,   293,
     524,   330,  -391,  -391,   366,  -391,  -391,   365,   294,   308,
    -391,   383,  -391,  -391,  -391,  -391,  -391,   -20,    -8,  -391,
    -391,  -391,  -391,  -391,  -391,   371,  -391,   444,   379,   444,
      76,   487,  -391,  -391,  -391,  -391,   374,  -391,   207,  -391,
    -391,  -391,  -391,   378,   248,  -391,   381,   444,   444,   339,
     323,   330,  -391,   123,  -391,    50,    -2,    50,   -49,   397,
      -2,    50,   394,   358,   400,  -391,   444,  -391,   231,  -391,
     386,   291,  -391,    85,   940,   330,  -391,  -391,    67,   291,
    -391,   444,   291,   123,  -391,    72,   323,  -391,  -391,  -391,
      50,   248,   236,   620,   385,   461,   323,  -391,  -391,  -391,
    -391,   330,   391,   392,   389,  -391,  -391,   411,  -391,  -391,
     620,  -391,  -391,   620,   620,   396,   415,   647,   399,   123,
    -391,  -391,   123,  -391,  -391,   333,   339,  -391,   717,   323,
    -391,  -391,  -391,  -391,  -391,  -391,   522,  -391,  -391,  -391,
     140,  -391,  -391,   402,  -391,  -391,    50,    -4,  -391,    50,
    -391,  -391,   440,  -391,  -391,  -391,  -391,  -391,  -391,   444,
     303,  -391,  -391,  -391,  -391,  -391,  -391,  -391,   424,   425,
    -391,   426,   427,  -391,   100,  -391,  -391,  -391,  -391,  -391,
     514,  -391,  -391,  -391,    34,  -391,  -391,  -391,  -391,  -391,
     429,   308,  -391,  -391,  -391,   421,  -391,  -391,  -391,     9,
     237,  -391,  -391,  -391,  -391,   522,  -391,  -391,  -391,  -391,
    -391,  -391,  -391,    50,  -391,   436,  -391,   432,   434,  -391,
    -391,  -391,  -391,    19,   339,   323,   433,   244,  -391,   330,
     524,  -391,   444,   437,  -391,  -391,   399,  -391,  -391,  -391,
    -391,  -391,  -391,  -391,   522,  -391,   444,  -391,   444,   149,
    -391,  -391,   437,   444,  -391,    68,   245,  -391,  -391,  -391,
    -391,  -391,  -391,  -391,  -391,  -391,    68,    44,  -391,  -391,
    -391,    51,  -391,  -391,  -391
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,   355,   356,     0,     0,     3,     4,     6,     2,     1,
       5,     8,     0,     0,     9,   359,    16,    11,     0,    12,
      14,    17,    10,    13,     0,     0,     0,     0,     0,     0,
       0,    18,    19,     0,    25,    23,    21,    24,    22,     0,
      20,    15,    53,     0,     0,    27,    37,    54,     0,    57,
       0,    58,    60,    62,     7,    41,     0,    38,    56,    55,
       0,     0,    40,     0,    42,    43,     0,    48,    50,    52,
     210,     0,   211,   212,   213,   214,   215,   223,   216,   217,
     218,   219,   220,   221,   222,    28,    29,    33,    31,    32,
      36,   339,   339,    59,    61,    39,    44,     0,     0,     0,
      35,    30,   339,   339,   339,     0,   348,     0,   133,     0,
     343,   352,     0,    45,    49,    51,    34,     0,    71,    70,
     341,   342,   151,   152,     0,   148,     0,   188,     0,     0,
       0,   202,   194,   198,     0,   201,   189,     0,     0,   190,
     193,   232,   232,   197,   141,     0,    74,     0,   230,   140,
      66,   204,   200,   142,   199,     0,    76,   350,   351,   349,
       0,     0,   151,   152,   134,   343,   343,   340,   354,   353,
     346,     0,    46,    47,     0,     0,     0,     0,     0,   203,
     196,   339,   195,     0,     0,     0,   192,   191,     0,   339,
       0,     0,   233,   234,   339,     0,   339,     0,     0,   136,
     236,   231,    68,    69,     0,     0,     0,     0,    64,   344,
     345,   272,   181,   273,   336,   337,   338,   182,   183,     0,
       0,   172,   171,   173,   169,   165,   166,   167,   176,   177,
     174,   175,   360,   361,   178,   339,   339,     0,   106,   153,
     159,   160,   155,   156,   158,   154,   209,     0,   317,   319,
       0,     0,   130,     0,    98,   101,   102,   138,   339,   335,
       0,   328,   329,   334,   331,   150,     0,   320,     0,   263,
       0,     0,    90,    91,    97,   313,   339,   151,   152,     0,
       0,   339,     0,     0,   339,   268,     0,     0,   241,   169,
       0,   230,   275,   271,     0,   238,   240,   242,   245,   247,
     249,   251,   253,   257,   258,   260,   261,     0,   255,   256,
     259,   239,   291,   293,   292,   303,   304,   357,     0,   357,
     339,     0,    75,    78,    77,   237,   171,    87,     0,    81,
      83,    84,    85,   360,     0,   347,     0,     0,     0,     0,
       0,   164,   161,   339,   109,   313,   313,   313,   164,   104,
     313,   313,   120,     0,     0,   208,     0,   149,     0,   324,
       0,     0,   143,   339,     0,   230,   100,   206,     0,     0,
     205,     0,     0,   339,   144,   339,     0,   315,    95,   314,
     313,     0,     0,     0,     0,   296,     0,   262,   274,   264,
     265,     0,     0,     0,     0,   135,   235,     0,   224,   225,
       0,   226,   227,     0,     0,   299,     0,     0,     0,   339,
     358,   145,   339,    73,    72,     0,     0,    67,     0,     0,
      80,    79,    63,   179,   180,   186,   170,   184,   187,   168,
     313,   110,   117,     0,   116,   119,   313,   104,   105,   313,
     114,   115,     0,   103,   121,   107,   157,   318,   207,     0,
       0,   131,   132,   360,    99,   139,   137,   330,     0,     0,
     321,     0,     0,    96,   339,    92,   316,    94,   246,   294,
       0,   297,   278,   276,     0,   277,   279,   280,   305,   254,
     243,   248,   250,   252,   300,   301,   270,   266,   269,     0,
       0,   307,   138,   138,    65,    88,    82,    86,   185,   118,
     162,   163,   112,   313,   111,     0,   325,     0,     0,   333,
     332,   323,   322,     0,     0,     0,     0,     0,   283,   228,
       0,   302,     0,   309,   311,   306,     0,   146,   147,   113,
     122,   326,   327,    93,   295,   298,     0,   281,     0,   286,
     229,   244,   310,     0,   308,     0,     0,   284,   289,   290,
     288,   285,   287,   312,   126,   127,     0,     0,   124,   128,
     282,     0,   123,   125,   129
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -391,  -391,   552,   110,  -391,  -391,   445,  -391,   541,  -391,
    -391,   529,  -391,  -391,  -391,   476,  -391,  -391,  -391,  -391,
    -391,   498,  -391,   466,  -391,  -391,  -391,   505,   152,  -391,
    -100,  -391,  -391,   372,  -391,   150,  -391,   377,   106,   198,
    -391,   212,   256,   142,  -391,   227,  -391,  -391,  -391,    26,
    -186,  -158,   -80,  -391,  -391,   -99,  -163,  -391,   -68,   219,
    -391,   401,  -391,   230,  -161,   352,   362,  -391,  -170,  -391,
    -190,  -193,  -391,  -381,  -391,  -391,  -391,  -391,    21,  -391,
    -391,  -391,  -240,   448,  -139,  -184,  -391,  -391,   393,  -277,
    -391,   186,   189,  -274,  -391,  -391,   287,  -391,  -391,  -391,
    -391,   187,  -391,  -391,  -391,  -391,  -391,  -391,  -391,    53,
      58,  -391,  -391,  -391,  -391,  -391,  -391,  -391,  -391,  -391,
    -391,  -391,    73,    79,  -313,  -391,  -391,   247,  -391,   234,
    -391,   158,  -391,  -391,   240,  -154,  -391,   -96,   265,   -75,
    -391,  -391,  -391,   -39,   285,   -12,  -391,  -390
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     4,     5,     6,    11,    13,    14,    18,    19,    30,
      31,    32,    44,    45,    85,    86,    56,    57,    63,    64,
     173,    65,    66,    67,    46,    47,    50,    51,   208,    87,
     291,    88,   145,   146,   328,   329,   416,   271,   272,   273,
     253,   254,   118,   439,   237,   238,   443,   444,   545,   557,
     558,   274,   107,   108,   292,   147,   275,   364,   365,   148,
     149,   150,   242,   243,   559,   346,   347,    89,   293,   339,
     226,   227,   228,   426,   427,   151,   152,   153,   154,   400,
     403,   539,   199,   191,   200,   201,   294,   295,   296,   297,
     298,   299,   300,   301,   302,   303,   304,   305,   306,   307,
     487,   308,   229,   309,   310,   473,   475,   476,   477,   517,
     518,   551,   552,   311,   312,   514,   313,   407,   314,   315,
     316,   490,   491,   523,   378,   379,   247,   248,   266,   267,
     358,   359,   260,   261,   262,   230,   231,   109,   167,   110,
     111,   160,   170,     7,   409,   232,   233,   234
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      20,   225,   192,   192,    52,   144,    20,   120,   121,   144,
     164,   332,   112,   394,   331,   244,    68,    91,   256,   102,
      15,    52,   119,   255,   533,    68,   348,   342,    15,   263,
     155,    53,   432,   434,   435,   495,    97,   440,   441,   376,
     320,    15,     9,    69,    92,    15,    91,   436,    53,   269,
     554,   395,    69,   202,   203,   144,   205,   554,   113,    68,
      15,    16,   325,   240,   241,   555,   156,   467,   270,   190,
     240,   241,   555,    92,   554,   377,   464,    90,    15,   214,
     215,    15,    16,    15,   519,   257,    69,   240,   241,   555,
     405,   376,   438,   257,    15,   366,    15,   144,   257,    12,
       1,     2,  -267,    98,   144,   330,    90,   406,    48,   468,
     270,    15,   117,   380,   190,    10,   321,   499,    10,  -267,
     103,   104,   155,   502,   433,   456,   504,   377,   103,   104,
     483,   106,   105,   534,   246,   522,   239,   245,   270,   106,
     375,   252,   103,   104,   387,   516,   519,   -89,   519,   103,
     104,    21,   168,   106,   204,   345,   349,   430,   156,   323,
     106,   562,   257,   169,   437,   249,    17,   556,   451,   258,
     429,   264,   548,   268,   556,   564,   458,   276,   259,   461,
     257,   376,   276,   252,   103,   104,   324,    22,   103,   104,
     529,   556,   333,   244,    33,   106,   252,   103,   104,   106,
     256,   385,    24,    49,   388,   255,   466,   452,   106,    35,
     463,   252,   103,   104,   263,   459,   471,   377,   462,     1,
       2,   244,   157,   106,    34,   332,   549,    15,   331,   389,
     550,    15,   188,     1,     2,   103,   104,    36,   357,   360,
     414,   188,    37,   541,   196,    39,   106,    15,   197,   497,
     393,    25,   472,     1,     2,   240,   241,   508,   190,    15,
     189,    26,   190,   431,   144,     1,     2,   257,    38,   194,
      62,   190,  -355,    41,   390,    42,  -355,   257,   158,   257,
      55,   175,    27,   352,    28,  -356,   355,   353,    54,  -356,
     356,   325,   159,    29,   176,   420,   362,   370,   325,    61,
     363,   371,    15,   214,   215,   410,     3,   410,   219,   220,
       1,     2,    58,   492,    15,   507,   493,    94,   144,   330,
     219,   220,   421,    95,   417,   423,   424,   428,   418,    59,
      60,   211,   212,   213,    15,   214,   215,   216,   217,   218,
     219,   220,   239,   245,   249,   535,   425,   100,   448,   453,
      15,   258,   449,   161,   525,    99,   264,   453,   526,   268,
     453,   537,   560,   276,   -26,   538,   538,    43,   257,   423,
     424,   563,   165,   166,   115,   563,   221,   235,   236,   171,
     540,   211,   212,   213,    15,   214,   215,   216,   217,   218,
     277,   278,   162,   163,   222,   116,   391,   392,   279,   174,
     341,   342,   398,   399,   428,   177,   333,     1,     2,   240,
     241,   178,   280,   281,   401,   402,   179,   223,   282,   240,
     241,   500,   501,   343,   527,   528,   221,   283,   193,   193,
     209,   210,   180,   182,   181,   183,   284,   360,   453,   224,
     184,   185,   285,   186,   222,   187,   198,   206,   190,   207,
     250,   286,   276,   251,   175,    15,   317,   176,   334,   344,
     337,   188,   453,   319,   335,   367,   340,   223,   338,   369,
     368,   354,   361,   372,   373,   383,   287,   524,   374,   381,
     384,   375,   386,   382,   288,   396,   397,   408,   404,   289,
     415,   290,  -189,   438,   103,   104,   411,   442,   422,  -108,
     419,   469,   428,  -108,   450,   106,   470,   474,   479,   478,
     524,   211,   212,   213,    15,   214,   215,   216,   217,   218,
     277,   278,   480,   484,   453,   485,   453,   489,   279,   498,
     505,   553,   211,   212,   213,    15,   214,   215,   216,   217,
     218,   277,   278,   509,   510,   511,   512,   515,   521,   279,
     520,   531,   530,   532,   536,     8,   221,   283,   172,    23,
      40,   101,    96,   543,   114,    93,   284,   494,   496,   322,
     513,   318,   285,   465,   222,   454,   413,   221,   283,   503,
     445,   286,   561,   455,   446,   265,   481,   284,   350,   546,
     195,   188,   482,   285,   488,   222,   547,   223,   351,   544,
     336,   542,   286,   447,   412,   460,   287,   506,   457,     0,
       0,     0,   188,     0,   288,     0,     0,     0,   223,   224,
       0,   290,     0,     0,     0,     0,     0,   287,   211,   212,
     213,    15,   214,   215,   216,   217,   218,   277,   278,     0,
     224,     0,   290,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   211,   212,   213,    15,   214,
     215,   216,   217,   218,   219,   220,     0,     0,     0,     0,
       0,     0,     0,   221,   283,     0,     0,     0,     0,     0,
       0,     0,     0,   284,     0,     0,     0,     0,     0,   285,
       0,   222,     0,     0,     0,     0,     0,     0,   286,     0,
     221,     0,     0,     0,     0,     0,     0,     0,   188,     0,
       0,     0,     0,     0,   223,   486,     0,     0,   222,     0,
       0,     0,     0,   287,     0,   211,   212,   213,    15,   214,
     215,   216,   217,   218,   277,   278,   224,     0,   290,   124,
       0,   223,     0,   125,     0,     0,     0,   126,    70,   127,
       0,   128,   129,     0,     0,     0,     0,     0,     0,     0,
       0,   130,     0,   224,     0,   131,     0,     0,     0,   132,
     221,     0,   133,    72,    73,    74,     0,     0,     0,     0,
       0,   134,     0,   135,    75,     0,     0,     0,   326,    76,
     137,    77,   138,     0,     0,     0,     0,     0,     0,    78,
       0,   139,   140,   141,   142,     0,     0,     0,    79,     0,
      80,   223,     0,     0,     0,    81,   143,    82,    83,    84,
       0,   122,   123,     0,     0,     0,   124,     0,     0,     0,
     125,     0,     0,   327,   126,    70,   127,     0,   128,   129,
       0,     0,     0,     0,     0,     0,     0,     0,   130,     0,
       0,     0,   131,     0,     0,     0,   132,     0,     0,   133,
      72,    73,    74,     0,     0,     0,     0,     0,   134,     0,
     135,    75,     0,     0,    15,   136,    76,   137,    77,   138,
       1,     2,     0,     0,     0,     0,    78,     0,   139,   140,
     141,   142,     0,     0,    70,    79,     0,    80,     0,     0,
       0,     0,    81,   143,    82,    83,    84,     0,     0,    71,
       0,     0,     0,     0,     0,     0,     0,     0,     0,    72,
      73,    74,     0,     0,     0,     0,     0,   106,     0,     0,
      75,     0,     0,     0,     0,    76,     0,    77,     0,     0,
       0,     0,     0,     0,     0,    78,     0,     0,     0,     0,
       0,     0,     0,     0,    79,     0,    80,   162,   163,     0,
       0,    81,   124,    82,    83,    84,   125,     0,     0,     0,
     126,    70,   127,     0,   128,   129,     0,     0,     0,     0,
       0,     0,     0,     0,   130,     0,     0,     0,   131,     0,
       0,     0,   132,     0,     0,   133,    72,    73,    74,     0,
       0,     0,     0,     0,   134,     0,   135,    75,     0,     0,
       0,   136,    76,   137,    77,   138,     0,     0,     0,     0,
       0,     0,    78,     0,   139,   140,   141,   142,     0,     0,
       0,    79,     0,    80,     0,     0,     0,     0,    81,   143,
      82,    83,    84
};

static const yytype_int16 yycheck[] =
{
      12,   171,   141,   142,    43,   105,    18,   103,   104,   109,
     109,   204,    92,   290,   204,   176,    55,    56,   181,     3,
      11,    60,   102,   181,     5,    64,    18,    19,    11,   183,
     105,    43,   345,   346,   347,   416,    54,   350,   351,    41,
       3,    11,     0,    55,    56,    11,    85,    96,    60,   188,
       6,   291,    64,    15,    16,   155,   155,     6,    97,    98,
      11,    12,   201,    19,    20,    21,   105,   380,    38,   118,
      19,    20,    21,    85,     6,    77,     4,    56,    11,    12,
      13,    11,    12,    11,   474,   181,    98,    19,    20,    21,
     110,    41,    96,   189,    11,   258,    11,   197,   194,   116,
      17,    18,   110,   121,   204,   204,    85,   127,    25,   383,
      38,    11,    36,   276,   118,     5,   196,   430,     8,   127,
     112,   113,   197,   436,   126,   365,   439,    77,   112,   113,
     404,   123,   116,   514,   117,   126,   175,   176,    38,   123,
     121,   111,   112,   113,   283,   111,   536,   117,   538,   112,
     113,    42,    49,   123,   116,   235,   236,   341,   197,   198,
     123,   117,   258,    60,   348,   177,   117,   123,   361,   181,
     340,   183,    23,   185,   123,   124,   369,   189,   111,   372,
     276,    41,   194,   111,   112,   113,   198,   117,   112,   113,
     503,   123,   204,   354,    12,   123,   111,   112,   113,   123,
     363,   281,   118,   120,   284,   363,   376,   361,   123,    92,
     373,   111,   112,   113,   368,   369,   386,    77,   372,    17,
      18,   382,    27,   123,    65,   418,    77,    11,   418,     9,
      81,    11,    88,    17,    18,   112,   113,    92,   250,   251,
     320,    88,    61,   520,   117,     3,   123,    11,   121,   419,
     289,    18,   391,    17,    18,    19,    20,   450,   118,    11,
     116,    28,   118,   343,   364,    17,    18,   363,    92,   116,
      54,   118,   117,   119,   286,    29,   121,   373,    83,   375,
      62,   126,    49,   117,    51,   117,   117,   121,    47,   121,
     121,   430,    97,    60,   126,   334,   117,   117,   437,   116,
     121,   121,    11,    12,    13,   317,   104,   319,    17,    18,
      17,    18,   120,   409,    11,    12,   412,   117,   418,   418,
      17,    18,   334,   120,   117,   337,   338,   339,   121,   120,
     121,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,   381,   382,   356,   515,     7,    18,   117,   361,
      11,   363,   121,     3,   117,   116,   368,   369,   121,   371,
     372,   117,   117,   375,    47,   121,   121,    50,   464,   381,
     382,   557,   112,   113,   117,   561,    53,    19,    20,     3,
     519,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    17,    18,    71,   114,    37,    38,    25,   116,
      18,    19,   108,   109,   416,   116,   418,    17,    18,    19,
      20,    43,    39,    40,   106,   107,    89,    94,    45,    19,
      20,    19,    20,    41,   492,   493,    53,    54,   141,   142,
     165,   166,    89,    79,   116,   116,    63,   449,   450,   116,
      76,   116,    69,    59,    71,    89,   122,    12,   118,   116,
      33,    78,   464,   116,   126,    11,    76,   126,   122,    77,
     126,    88,   474,    76,   124,   117,   122,    94,   126,   118,
     121,   126,   125,   118,    76,   105,   103,   489,   117,   126,
      33,   121,    33,   126,   111,   119,   121,   116,   105,   116,
       3,   118,   118,    96,   112,   113,   117,   103,   117,   117,
     122,   116,   514,   121,   118,   123,    45,   116,   119,   117,
     522,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,   111,   127,   536,   110,   538,   128,    25,     7,
      90,   543,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,   119,   119,   119,   119,    33,   127,    25,
     121,   119,   116,   119,   121,     3,    53,    54,   113,    18,
      31,    85,    64,   126,    98,    60,    63,   415,   418,   197,
     464,   194,    69,   375,    71,   363,   320,    53,    54,   437,
     353,    78,   556,   364,   354,   184,   400,    63,   236,   536,
     142,    88,   403,    69,   407,    71,   538,    94,   236,   526,
     207,   522,    78,   356,   319,   371,   103,   449,   368,    -1,
      -1,    -1,    88,    -1,   111,    -1,    -1,    -1,    94,   116,
      -1,   118,    -1,    -1,    -1,    -1,    -1,   103,     8,     9,
      10,    11,    12,    13,    14,    15,    16,    17,    18,    -1,
     116,    -1,   118,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    53,    54,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    63,    -1,    -1,    -1,    -1,    -1,    69,
      -1,    71,    -1,    -1,    -1,    -1,    -1,    -1,    78,    -1,
      53,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    88,    -1,
      -1,    -1,    -1,    -1,    94,    68,    -1,    -1,    71,    -1,
      -1,    -1,    -1,   103,    -1,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,   116,    -1,   118,    22,
      -1,    94,    -1,    26,    -1,    -1,    -1,    30,    31,    32,
      -1,    34,    35,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    44,    -1,   116,    -1,    48,    -1,    -1,    -1,    52,
      53,    -1,    55,    56,    57,    58,    -1,    -1,    -1,    -1,
      -1,    64,    -1,    66,    67,    -1,    -1,    -1,    71,    72,
      73,    74,    75,    -1,    -1,    -1,    -1,    -1,    -1,    82,
      -1,    84,    85,    86,    87,    -1,    -1,    -1,    91,    -1,
      93,    94,    -1,    -1,    -1,    98,    99,   100,   101,   102,
      -1,    17,    18,    -1,    -1,    -1,    22,    -1,    -1,    -1,
      26,    -1,    -1,   116,    30,    31,    32,    -1,    34,    35,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    44,    -1,
      -1,    -1,    48,    -1,    -1,    -1,    52,    -1,    -1,    55,
      56,    57,    58,    -1,    -1,    -1,    -1,    -1,    64,    -1,
      66,    67,    -1,    -1,    11,    71,    72,    73,    74,    75,
      17,    18,    -1,    -1,    -1,    -1,    82,    -1,    84,    85,
      86,    87,    -1,    -1,    31,    91,    -1,    93,    -1,    -1,
      -1,    -1,    98,    99,   100,   101,   102,    -1,    -1,    46,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    56,
      57,    58,    -1,    -1,    -1,    -1,    -1,   123,    -1,    -1,
      67,    -1,    -1,    -1,    -1,    72,    -1,    74,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    82,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    91,    -1,    93,    17,    18,    -1,
      -1,    98,    22,   100,   101,   102,    26,    -1,    -1,    -1,
      30,    31,    32,    -1,    34,    35,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    44,    -1,    -1,    -1,    48,    -1,
      -1,    -1,    52,    -1,    -1,    55,    56,    57,    58,    -1,
      -1,    -1,    -1,    -1,    64,    -1,    66,    67,    -1,    -1,
      -1,    71,    72,    73,    74,    75,    -1,    -1,    -1,    -1,
      -1,    -1,    82,    -1,    84,    85,    86,    87,    -1,    -1,
      -1,    91,    -1,    93,    -1,    -1,    -1,    -1,    98,    99,
     100,   101,   102
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int16 yystos[] =
{
       0,    17,    18,   104,   130,   131,   132,   272,   131,     0,
     132,   133,   116,   134,   135,    11,    12,   117,   136,   137,
     274,    42,   117,   137,   118,    18,    28,    49,    51,    60,
     138,   139,   140,    12,    65,    92,    92,    61,    92,     3,
     140,   119,    29,    50,   141,   142,   153,   154,    25,   120,
     155,   156,   272,   274,    47,    62,   145,   146,   120,   120,
     121,   116,    54,   147,   148,   150,   151,   152,   272,   274,
      31,    46,    56,    57,    58,    67,    72,    74,    82,    91,
      93,    98,   100,   101,   102,   143,   144,   158,   160,   196,
     207,   272,   274,   156,   117,   120,   150,    54,   121,   116,
      18,   144,     3,   112,   113,   116,   123,   181,   182,   266,
     268,   269,   181,   272,   152,   117,   114,    36,   171,   181,
     266,   266,    17,    18,    22,    26,    30,    32,    34,    35,
      44,    48,    52,    55,    64,    66,    71,    73,    75,    84,
      85,    86,    87,    99,   159,   161,   162,   184,   188,   189,
     190,   204,   205,   206,   207,   268,   272,    27,    83,    97,
     270,     3,    17,    18,   184,   112,   113,   267,    49,    60,
     271,     3,   135,   149,   116,   126,   126,   116,    43,    89,
      89,   116,    79,   116,    76,   116,    59,    89,    88,   116,
     118,   212,   213,   225,   116,   212,   117,   121,   122,   211,
     213,   214,    15,    16,   116,   184,    12,   116,   157,   267,
     267,     8,     9,    10,    12,    13,    14,    15,    16,    17,
      18,    53,    71,    94,   116,   197,   199,   200,   201,   231,
     264,   265,   274,   275,   276,    19,    20,   173,   174,   272,
      19,    20,   191,   192,   193,   272,   117,   255,   256,   274,
      33,   116,   111,   169,   170,   180,   185,   266,   274,   111,
     261,   262,   263,   264,   274,   190,   257,   258,   274,   213,
      38,   166,   167,   168,   180,   185,   274,    17,    18,    25,
      39,    40,    45,    54,    63,    69,    78,   103,   111,   116,
     118,   159,   183,   197,   215,   216,   217,   218,   219,   220,
     221,   222,   223,   224,   225,   226,   227,   228,   230,   232,
     233,   242,   243,   245,   247,   248,   249,    76,   166,    76,
       3,   181,   162,   272,   274,   213,    71,   116,   163,   164,
     184,   199,   200,   274,   122,   124,   217,   126,   126,   198,
     122,    18,    19,    41,    77,   181,   194,   195,    18,   181,
     194,   195,   117,   121,   126,   117,   121,   274,   259,   260,
     274,   125,   117,   121,   186,   187,   185,   117,   121,   118,
     117,   121,   118,    76,   117,   121,    41,    77,   253,   254,
     185,   126,   126,   105,    33,   181,    33,   213,   181,     9,
     274,    37,    38,   272,   218,   211,   119,   121,   108,   109,
     208,   106,   107,   209,   105,   110,   127,   246,   116,   273,
     274,   117,   273,   171,   181,     3,   165,   117,   121,   122,
     272,   274,   117,   274,   274,     7,   202,   203,   274,   197,
     214,   181,   253,   126,   253,   253,    96,   214,    96,   172,
     253,   253,   103,   175,   176,   174,   192,   256,   117,   121,
     118,   200,   264,   274,   170,   188,   211,   263,   200,   264,
     258,   200,   264,   185,     4,   168,   197,   253,   222,   116,
      45,   197,   213,   234,   116,   235,   236,   237,   117,   119,
     111,   220,   221,   222,   127,   110,    68,   229,   230,   128,
     250,   251,   266,   266,   157,   202,   164,   197,     7,   253,
      19,    20,   253,   172,   253,    90,   260,    12,   200,   119,
     119,   119,   119,   167,   244,    33,   111,   238,   239,   276,
     121,   127,   126,   252,   274,   117,   121,   187,   187,   253,
     116,   119,   119,     5,   202,   197,   121,   117,   121,   210,
     213,   218,   252,   126,   251,   177,   238,   239,    23,    77,
      81,   240,   241,   274,     6,    21,   123,   178,   179,   193,
     117,   178,   117,   179,   124
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int16 yyr1[] =
{
       0,   129,   130,   130,   131,   131,   133,   132,   134,   134,
     135,   135,   136,   136,   137,   137,   137,   138,   138,   139,
     139,   140,   140,   140,   140,   140,   141,   141,   142,   143,
     143,   144,   144,   144,   144,   144,   144,   145,   145,   146,
     146,   147,   147,   148,   148,   149,   149,   150,   151,   151,
     152,   152,   152,   153,   153,   154,   154,   154,   155,   155,
     156,   156,   156,   157,   158,   158,   159,   159,   159,   159,
     160,   160,   160,   160,   161,   161,   162,   162,   162,   162,
     162,   163,   163,   164,   164,   164,   164,   165,   164,   166,
     166,   167,   167,   167,   168,   168,   168,   168,   169,   169,
     170,   170,   170,   171,   172,   172,   173,   173,   174,   174,
     174,   174,   174,   174,   174,   174,   174,   174,   174,   174,
     175,   175,   177,   176,   178,   178,   179,   179,   179,   179,
     180,   180,   180,   181,   182,   183,   184,   185,   186,   187,
     188,   188,   189,   189,   189,   189,   189,   189,   189,   189,
     189,   190,   190,   190,   190,   190,   191,   191,   192,   193,
     193,   194,   194,   194,   195,   196,   197,   197,   197,   198,
     197,   199,   199,   199,   199,   199,   199,   199,   200,   200,
     200,   201,   201,   201,   202,   202,   203,   203,   204,   204,
     204,   204,   204,   204,   204,   204,   204,   204,   204,   204,
     204,   205,   205,   205,   206,   206,   206,   206,   206,   206,
     207,   207,   207,   207,   207,   207,   207,   207,   207,   207,
     207,   207,   207,   207,   208,   208,   209,   209,   210,   210,
     211,   211,   212,   212,   212,   213,   214,   214,   215,   215,
     216,   217,   217,   217,   217,   218,   218,   219,   219,   220,
     220,   221,   221,   222,   222,   223,   223,   223,   223,   223,
     223,   223,   224,   225,   226,   226,   227,   228,   228,   229,
     229,   230,   231,   231,   232,   232,   233,   233,   234,   235,
     235,   236,   237,   238,   238,   239,   240,   240,   241,   241,
     241,   242,   242,   242,   244,   243,   245,   245,   245,   246,
     246,   246,   246,   247,   247,   248,   249,   250,   250,   251,
     251,   252,   252,   253,   253,   254,   254,   255,   255,   256,
     257,   257,   258,   258,   259,   259,   260,   260,   261,   262,
     262,   263,   263,   263,   263,   263,   264,   264,   265,   266,
     266,   266,   266,   267,   267,   267,   268,   269,   270,   270,
     270,   270,   271,   271,   271,   272,   272,   273,   273,   274,
     275,   276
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
       4,     1,     3,     1,     1,     1,     3,     0,     3,     0,
       1,     1,     3,     5,     3,     2,     3,     1,     1,     3,
       2,     1,     1,     5,     0,     1,     1,     3,     1,     2,
       3,     4,     4,     5,     3,     3,     3,     3,     4,     3,
       0,     1,     0,     6,     1,     2,     1,     1,     1,     3,
       1,     3,     3,     1,     2,     2,     2,     3,     0,     2,
       1,     1,     1,     4,     4,     4,     6,     6,     1,     4,
       3,     1,     1,     3,     3,     3,     1,     3,     1,     1,
       1,     1,     3,     3,     1,     4,     1,     1,     3,     0,
       3,     1,     1,     1,     1,     1,     1,     1,     1,     3,
       3,     1,     1,     1,     1,     2,     1,     1,     1,     1,
       1,     2,     2,     1,     1,     2,     2,     1,     1,     1,
       1,     1,     1,     2,     1,     4,     4,     5,     4,     3,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     0,     1,
       0,     1,     0,     1,     1,     3,     1,     2,     1,     1,
       1,     1,     1,     3,     5,     1,     3,     1,     3,     1,
       3,     1,     3,     1,     3,     1,     1,     1,     1,     1,
       1,     1,     2,     2,     2,     2,     3,     1,     1,     1,
       1,     1,     1,     1,     2,     1,     3,     3,     1,     1,
       1,     3,     5,     1,     3,     3,     0,     1,     1,     1,
       1,     1,     1,     1,     0,     5,     2,     3,     5,     1,
       2,     2,     3,     1,     1,     3,     4,     1,     3,     2,
       3,     1,     3,     0,     1,     1,     2,     1,     3,     1,
       1,     3,     4,     4,     1,     3,     4,     4,     1,     1,
       3,     1,     4,     4,     1,     1,     1,     1,     1,     0,
       2,     2,     2,     0,     2,     2,     2,     4,     0,     1,
       1,     1,     0,     1,     1,     1,     1,     0,     1,     1,
       1,     1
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
#line 305 "asn1p_y.y"
            { asn1p_jer_release(((*yyvaluep).jer_instruction)); }
#line 1796 "asn1p_y.c"
        break;

    case YYSYMBOL_TOK_jer_control: /* TOK_jer_control  */
#line 308 "asn1p_y.y"
            { asn1p_jer_targets_free(((*yyvaluep).jer_targets)); }
#line 1802 "asn1p_y.c"
        break;

    case YYSYMBOL_optTag: /* optTag  */
#line 306 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 1808 "asn1p_y.c"
        break;

    case YYSYMBOL_optJerInstructions: /* optJerInstructions  */
#line 306 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 1814 "asn1p_y.c"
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
#line 454 "asn1p_y.y"
                            {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2086 "asn1p_y.c"
    break;

  case 3: /* ParsedGrammar: ModuleList  */
#line 457 "asn1p_y.y"
                     {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2094 "asn1p_y.c"
    break;

  case 4: /* ModuleList: ModuleDefinition  */
#line 463 "asn1p_y.y"
                         {
		(yyval.a_grammar) = asn1p_new();
		checkmem((yyval.a_grammar));
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2104 "asn1p_y.c"
    break;

  case 5: /* ModuleList: ModuleList ModuleDefinition  */
#line 468 "asn1p_y.y"
                                      {
		(yyval.a_grammar) = (yyvsp[-1].a_grammar);
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2113 "asn1p_y.c"
    break;

  case 6: /* $@1: %empty  */
#line 485 "asn1p_y.y"
                    { currentModule = asn1p_module_new(); }
#line 2119 "asn1p_y.c"
    break;

  case 7: /* ModuleDefinition: TypeRefName $@1 optObjectIdentifier TOK_DEFINITIONS optModuleDefinitionFlags TOK_PPEQ TOK_BEGIN optModuleBody TOK_END  */
#line 490 "asn1p_y.y"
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
#line 2142 "asn1p_y.c"
    break;

  case 8: /* optObjectIdentifier: %empty  */
#line 515 "asn1p_y.y"
        { (yyval.a_oid) = 0; }
#line 2148 "asn1p_y.c"
    break;

  case 9: /* optObjectIdentifier: ObjectIdentifier  */
#line 516 "asn1p_y.y"
                           { (yyval.a_oid) = (yyvsp[0].a_oid); }
#line 2154 "asn1p_y.c"
    break;

  case 10: /* ObjectIdentifier: '{' ObjectIdentifierBody '}'  */
#line 520 "asn1p_y.y"
                                     {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
	}
#line 2162 "asn1p_y.c"
    break;

  case 11: /* ObjectIdentifier: '{' '}'  */
#line 523 "asn1p_y.y"
                  {
		(yyval.a_oid) = asn1p_oid_new();
	}
#line 2170 "asn1p_y.c"
    break;

  case 12: /* ObjectIdentifierBody: ObjectIdentifierElement  */
#line 529 "asn1p_y.y"
                                {
		(yyval.a_oid) = asn1p_oid_new();
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2181 "asn1p_y.c"
    break;

  case 13: /* ObjectIdentifierBody: ObjectIdentifierBody ObjectIdentifierElement  */
#line 535 "asn1p_y.y"
                                                       {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2192 "asn1p_y.c"
    break;

  case 14: /* ObjectIdentifierElement: Identifier  */
#line 544 "asn1p_y.y"
                   {					/* iso */
		(yyval.a_oid_arc).name = (yyvsp[0].tv_str);
		(yyval.a_oid_arc).number = -1;
	}
#line 2201 "asn1p_y.c"
    break;

  case 15: /* ObjectIdentifierElement: Identifier '(' "number" ')'  */
#line 548 "asn1p_y.y"
                                        {		/* iso(1) */
		(yyval.a_oid_arc).name = (yyvsp[-3].tv_str);
		(yyval.a_oid_arc).number = (yyvsp[-1].a_int);
	}
#line 2210 "asn1p_y.c"
    break;

  case 16: /* ObjectIdentifierElement: "number"  */
#line 552 "asn1p_y.y"
                     {					/* 1 */
		(yyval.a_oid_arc).name = 0;
		(yyval.a_oid_arc).number = (yyvsp[0].a_int);
	}
#line 2219 "asn1p_y.c"
    break;

  case 17: /* optModuleDefinitionFlags: %empty  */
#line 562 "asn1p_y.y"
        { (yyval.a_module_flags) = MSF_NOFLAGS; }
#line 2225 "asn1p_y.c"
    break;

  case 18: /* optModuleDefinitionFlags: ModuleDefinitionFlags  */
#line 563 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2233 "asn1p_y.c"
    break;

  case 19: /* ModuleDefinitionFlags: ModuleDefinitionFlag  */
#line 572 "asn1p_y.y"
                             {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2241 "asn1p_y.c"
    break;

  case 20: /* ModuleDefinitionFlags: ModuleDefinitionFlags ModuleDefinitionFlag  */
#line 575 "asn1p_y.y"
                                                     {
		(yyval.a_module_flags) = (yyvsp[-1].a_module_flags) | (yyvsp[0].a_module_flags);
	}
#line 2249 "asn1p_y.c"
    break;

  case 21: /* ModuleDefinitionFlag: TOK_EXPLICIT TOK_TAGS  */
#line 584 "asn1p_y.y"
                              {
		(yyval.a_module_flags) = MSF_EXPLICIT_TAGS;
	}
#line 2257 "asn1p_y.c"
    break;

  case 22: /* ModuleDefinitionFlag: TOK_IMPLICIT TOK_TAGS  */
#line 587 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = MSF_IMPLICIT_TAGS;
	}
#line 2265 "asn1p_y.c"
    break;

  case 23: /* ModuleDefinitionFlag: TOK_AUTOMATIC TOK_TAGS  */
#line 590 "asn1p_y.y"
                                 {
		(yyval.a_module_flags) = MSF_AUTOMATIC_TAGS;
	}
#line 2273 "asn1p_y.c"
    break;

  case 24: /* ModuleDefinitionFlag: TOK_EXTENSIBILITY TOK_IMPLIED  */
#line 593 "asn1p_y.y"
                                        {
		(yyval.a_module_flags) = MSF_EXTENSIBILITY_IMPLIED;
	}
#line 2281 "asn1p_y.c"
    break;

  case 25: /* ModuleDefinitionFlag: TOK_capitalreference TOK_INSTRUCTIONS  */
#line 597 "asn1p_y.y"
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
#line 2303 "asn1p_y.c"
    break;

  case 26: /* optModuleBody: %empty  */
#line 620 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2309 "asn1p_y.c"
    break;

  case 27: /* optModuleBody: ModuleBody  */
#line 621 "asn1p_y.y"
                     {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2317 "asn1p_y.c"
    break;

  case 28: /* ModuleBody: optExports optImports AssignmentList  */
#line 630 "asn1p_y.y"
                                             {
		(yyval.a_module) = asn1p_module_new();
		AL_IMPORT((yyval.a_module), exports, (yyvsp[-2].a_module), xp_next);
		AL_IMPORT((yyval.a_module), imports, (yyvsp[-1].a_module), xp_next);
		asn1p_module_move_members((yyval.a_module), (yyvsp[0].a_module));

		asn1p_module_free((yyvsp[-2].a_module));
		asn1p_module_free((yyvsp[-1].a_module));
		asn1p_module_free((yyvsp[0].a_module));
	}
#line 2332 "asn1p_y.c"
    break;

  case 29: /* AssignmentList: Assignment  */
#line 643 "asn1p_y.y"
                   {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2340 "asn1p_y.c"
    break;

  case 30: /* AssignmentList: AssignmentList Assignment  */
#line 646 "asn1p_y.y"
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
#line 2355 "asn1p_y.c"
    break;

  case 31: /* Assignment: DataTypeReference  */
#line 663 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2367 "asn1p_y.c"
    break;

  case 32: /* Assignment: ValueAssignment  */
#line 670 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2379 "asn1p_y.c"
    break;

  case 33: /* Assignment: ValueSetTypeAssignment  */
#line 684 "asn1p_y.y"
                                 {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2391 "asn1p_y.c"
    break;

  case 34: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference TOK_jer_control  */
#line 691 "asn1p_y.y"
                                                                {
        free((yyvsp[-1].tv_str));
        (yyval.a_module) = asn1p_module_new();
        checkmem((yyval.a_module));
        (yyval.a_module)->jer_targets = (yyvsp[0].jer_targets);
    }
#line 2402 "asn1p_y.c"
    break;

  case 35: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference  */
#line 697 "asn1p_y.y"
                                                    {
		fprintf(stderr,
			"WARNING: ENCODING-CONTROL %s "
			"specification at %s:%d ignored\n",
			(yyvsp[0].tv_str), ASN_FILENAME, yylineno);
		free((yyvsp[0].tv_str));
		(yyval.a_module) = 0;
	}
#line 2415 "asn1p_y.c"
    break;

  case 36: /* Assignment: BasicString  */
#line 709 "asn1p_y.y"
                      {
		return asn1p_report(
			"Attempt to redefine a standard basic string type, "
			"please comment out or remove this type redefinition.");
	}
#line 2425 "asn1p_y.c"
    break;

  case 37: /* optImports: %empty  */
#line 722 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2431 "asn1p_y.c"
    break;

  case 39: /* ImportsDefinition: TOK_IMPORTS optImportsBundleSet ';'  */
#line 726 "asn1p_y.y"
                                            {
		if(!saved_aid && 0)
			return asn1p_report("Unterminated IMPORTS FROM, "
					"expected semicolon ';'");
		saved_aid = 0;
		(yyval.a_module) = (yyvsp[-1].a_module);
	}
#line 2443 "asn1p_y.c"
    break;

  case 40: /* ImportsDefinition: TOK_IMPORTS TOK_FROM  */
#line 736 "asn1p_y.y"
                                         {
		return asn1p_report("Empty IMPORTS list");
	}
#line 2451 "asn1p_y.c"
    break;

  case 41: /* optImportsBundleSet: %empty  */
#line 742 "asn1p_y.y"
        { (yyval.a_module) = asn1p_module_new(); }
#line 2457 "asn1p_y.c"
    break;

  case 43: /* ImportsBundleSet: ImportsBundle  */
#line 746 "asn1p_y.y"
                      {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2467 "asn1p_y.c"
    break;

  case 44: /* ImportsBundleSet: ImportsBundleSet ImportsBundle  */
#line 751 "asn1p_y.y"
                                         {
		(yyval.a_module) = (yyvsp[-1].a_module);
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2476 "asn1p_y.c"
    break;

  case 45: /* AssignedIdentifier: %empty  */
#line 758 "asn1p_y.y"
        { memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid))); }
#line 2482 "asn1p_y.c"
    break;

  case 46: /* AssignedIdentifier: ObjectIdentifier  */
#line 759 "asn1p_y.y"
                           {
		if((yyvsp[0].a_oid) && (yyvsp[0].a_oid)->arcs_count == 0) {
			asn1p_oid_free((yyvsp[0].a_oid));
			(yyval.a_aid).oid = 0;
		} else {
			(yyval.a_aid).oid = (yyvsp[0].a_oid);
		}
	}
#line 2495 "asn1p_y.c"
    break;

  case 47: /* ImportsBundle: ImportsList TOK_FROM TypeRefName AssignedIdentifier  */
#line 770 "asn1p_y.y"
                                                            {
		(yyval.a_xports) = (yyvsp[-3].a_xports);
		(yyval.a_xports)->fromModuleName = (yyvsp[-1].tv_str);
		(yyval.a_xports)->identifier = (yyvsp[0].a_aid);
		/* This stupid thing is used for look-back hack. */
		saved_aid = (yyval.a_xports)->identifier.oid ? 0 : &((yyval.a_xports)->identifier);
		checkmem((yyval.a_xports));
	}
#line 2508 "asn1p_y.c"
    break;

  case 48: /* ImportsList: ImportsElement  */
#line 781 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2518 "asn1p_y.c"
    break;

  case 49: /* ImportsList: ImportsList ',' ImportsElement  */
#line 786 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2527 "asn1p_y.c"
    break;

  case 50: /* ImportsElement: TypeRefName  */
#line 793 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2538 "asn1p_y.c"
    break;

  case 51: /* ImportsElement: TypeRefName '{' '}'  */
#line 799 "asn1p_y.y"
                              {		/* Completely equivalent to above */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2549 "asn1p_y.c"
    break;

  case 52: /* ImportsElement: Identifier  */
#line 805 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2560 "asn1p_y.c"
    break;

  case 53: /* optExports: %empty  */
#line 815 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2566 "asn1p_y.c"
    break;

  case 54: /* optExports: ExportsDefinition  */
#line 816 "asn1p_y.y"
                            {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		if((yyvsp[0].a_xports)) {
			TQ_ADD(&((yyval.a_module)->exports), (yyvsp[0].a_xports), xp_next);
		} else {
			/* "EXPORTS ALL;" */
		}
	}
#line 2580 "asn1p_y.c"
    break;

  case 55: /* ExportsDefinition: TOK_EXPORTS ExportsBody ';'  */
#line 828 "asn1p_y.y"
                                    {
		(yyval.a_xports) = (yyvsp[-1].a_xports);
	}
#line 2588 "asn1p_y.c"
    break;

  case 56: /* ExportsDefinition: TOK_EXPORTS TOK_ALL ';'  */
#line 831 "asn1p_y.y"
                                  {
		(yyval.a_xports) = 0;
	}
#line 2596 "asn1p_y.c"
    break;

  case 57: /* ExportsDefinition: TOK_EXPORTS ';'  */
#line 834 "asn1p_y.y"
                          {
		/* Empty EXPORTS clause effectively prohibits export. */
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
	}
#line 2606 "asn1p_y.c"
    break;

  case 58: /* ExportsBody: ExportsElement  */
#line 842 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		assert((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2616 "asn1p_y.c"
    break;

  case 59: /* ExportsBody: ExportsBody ',' ExportsElement  */
#line 847 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2625 "asn1p_y.c"
    break;

  case 60: /* ExportsElement: TypeRefName  */
#line 854 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2636 "asn1p_y.c"
    break;

  case 61: /* ExportsElement: TypeRefName '{' '}'  */
#line 860 "asn1p_y.y"
                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2647 "asn1p_y.c"
    break;

  case 62: /* ExportsElement: Identifier  */
#line 866 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2658 "asn1p_y.c"
    break;

  case 63: /* ValueSet: '{' ElementSetSpecs '}'  */
#line 875 "asn1p_y.y"
                                  { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 2664 "asn1p_y.c"
    break;

  case 64: /* ValueSetTypeAssignment: TypeRefName Type TOK_PPEQ ValueSet  */
#line 878 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUESET;
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 2676 "asn1p_y.c"
    break;

  case 65: /* ValueSetTypeAssignment: TypeRefName '{' ParameterArgumentList '}' Type TOK_PPEQ ValueSet  */
#line 885 "asn1p_y.y"
                                                                           {
		/* X.680 16.8: the value set is a subtype constraint on Type. */
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-6].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-4].a_plist);
		(yyval.a_expr)->_mark |= TM_VALUESET_TEMPLATE;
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
#line 2697 "asn1p_y.c"
    break;

  case 66: /* DefinedType: ComplexTypeReference  */
#line 914 "asn1p_y.y"
                             {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2709 "asn1p_y.c"
    break;

  case 67: /* DefinedType: ComplexTypeReference '{' ActualParameterList '}'  */
#line 924 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[-3].a_ref);
		(yyval.a_expr)->rhs_pspecs = (yyvsp[-1].a_expr);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2722 "asn1p_y.c"
    break;

  case 68: /* DefinedType: ComplexTypeReference TOK_tuple  */
#line 932 "asn1p_y.y"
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
#line 2753 "asn1p_y.c"
    break;

  case 69: /* DefinedType: ComplexTypeReference TOK_quadruple  */
#line 958 "asn1p_y.y"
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
#line 2779 "asn1p_y.c"
    break;

  case 70: /* DataTypeReference: TypeRefName TOK_PPEQ Type  */
#line 991 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type);
		assert((yyval.a_expr)->meta_type);
	}
#line 2790 "asn1p_y.c"
    break;

  case 71: /* DataTypeReference: TypeRefName TOK_PPEQ ObjectClass  */
#line 997 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 2801 "asn1p_y.c"
    break;

  case 72: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ Type  */
#line 1013 "asn1p_y.y"
                                                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
	}
#line 2811 "asn1p_y.c"
    break;

  case 73: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ ObjectClass  */
#line 1019 "asn1p_y.y"
                                                                         {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
	}
#line 2821 "asn1p_y.c"
    break;

  case 74: /* ParameterArgumentList: ParameterArgumentName  */
#line 1027 "asn1p_y.y"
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
#line 2837 "asn1p_y.c"
    break;

  case 75: /* ParameterArgumentList: ParameterArgumentList ',' ParameterArgumentName  */
#line 1038 "asn1p_y.y"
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
#line 2852 "asn1p_y.c"
    break;

  case 76: /* ParameterArgumentName: TypeRefName  */
#line 1051 "asn1p_y.y"
                    {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = NULL;
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2862 "asn1p_y.c"
    break;

  case 77: /* ParameterArgumentName: UntaggedType ':' Identifier  */
#line 1056 "asn1p_y.y"
                                      {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2872 "asn1p_y.c"
    break;

  case 78: /* ParameterArgumentName: UntaggedType ':' TypeRefName  */
#line 1061 "asn1p_y.y"
                                       {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2882 "asn1p_y.c"
    break;

  case 79: /* ParameterArgumentName: Tag UntaggedType ':' Identifier  */
#line 1066 "asn1p_y.y"
                                          {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2893 "asn1p_y.c"
    break;

  case 80: /* ParameterArgumentName: Tag UntaggedType ':' TypeRefName  */
#line 1072 "asn1p_y.y"
                                           {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2904 "asn1p_y.c"
    break;

  case 81: /* ActualParameterList: ActualParameter  */
#line 1081 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2914 "asn1p_y.c"
    break;

  case 82: /* ActualParameterList: ActualParameterList ',' ActualParameter  */
#line 1086 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2923 "asn1p_y.c"
    break;

  case 84: /* ActualParameter: SimpleValue  */
#line 1094 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 2936 "asn1p_y.c"
    break;

  case 85: /* ActualParameter: DefinedValue  */
#line 1102 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 2949 "asn1p_y.c"
    break;

  case 86: /* ActualParameter: Identifier ':' Value  */
#line 1110 "asn1p_y.y"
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
#line 2968 "asn1p_y.c"
    break;

  case 87: /* $@2: %empty  */
#line 1124 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 2974 "asn1p_y.c"
    break;

  case 88: /* ActualParameter: '{' $@2 Opaque  */
#line 1124 "asn1p_y.y"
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
	}
#line 2990 "asn1p_y.c"
    break;

  case 89: /* optComponentTypeLists: %empty  */
#line 1152 "asn1p_y.y"
        { (yyval.a_expr) = NEW_EXPR(); }
#line 2996 "asn1p_y.c"
    break;

  case 90: /* optComponentTypeLists: ComponentTypeLists  */
#line 1153 "asn1p_y.y"
                             { (yyval.a_expr) = (yyvsp[0].a_expr); }
#line 3002 "asn1p_y.c"
    break;

  case 91: /* ComponentTypeLists: ComponentType  */
#line 1156 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3012 "asn1p_y.c"
    break;

  case 92: /* ComponentTypeLists: ComponentTypeLists ',' ComponentType  */
#line 1161 "asn1p_y.y"
                                               {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3021 "asn1p_y.c"
    break;

  case 93: /* ComponentTypeLists: ComponentTypeLists ',' TOK_VBracketLeft ComponentTypeLists TOK_VBracketRight  */
#line 1165 "asn1p_y.y"
                                                                                       {
		(yyval.a_expr) = (yyvsp[-4].a_expr);
		(yyvsp[-1].a_expr)->meta_type = AMT_TYPE;
		(yyvsp[-1].a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyvsp[-1].a_expr)->marker.flags |= EM_OPTIONAL;
		asn1p_expr_add((yyval.a_expr), (yyvsp[-1].a_expr));
	}
#line 3033 "asn1p_y.c"
    break;

  case 94: /* ComponentType: Identifier MaybeIndirectTaggedType optMarker  */
#line 1175 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3045 "asn1p_y.c"
    break;

  case 95: /* ComponentType: MaybeIndirectTaggedType optMarker  */
#line 1182 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3056 "asn1p_y.c"
    break;

  case 96: /* ComponentType: TOK_COMPONENTS TOK_OF MaybeIndirectTaggedType  */
#line 1188 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->meta_type = (yyvsp[0].a_expr)->meta_type;
		(yyval.a_expr)->expr_type = A1TC_COMPONENTS_OF;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3068 "asn1p_y.c"
    break;

  case 97: /* ComponentType: ExtensionAndException  */
#line 1195 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3076 "asn1p_y.c"
    break;

  case 98: /* AlternativeTypeLists: AlternativeType  */
#line 1201 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3086 "asn1p_y.c"
    break;

  case 99: /* AlternativeTypeLists: AlternativeTypeLists ',' AlternativeType  */
#line 1206 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3095 "asn1p_y.c"
    break;

  case 100: /* AlternativeType: Identifier MaybeIndirectTaggedType  */
#line 1213 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
	}
#line 3105 "asn1p_y.c"
    break;

  case 101: /* AlternativeType: ExtensionAndException  */
#line 1218 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3113 "asn1p_y.c"
    break;

  case 102: /* AlternativeType: MaybeIndirectTaggedType  */
#line 1221 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3122 "asn1p_y.c"
    break;

  case 103: /* ObjectClass: TOK_CLASS '{' FieldSpec '}' optWithSyntax  */
#line 1228 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		checkmem((yyval.a_expr));
		(yyval.a_expr)->with_syntax = (yyvsp[0].a_wsynt);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 3134 "asn1p_y.c"
    break;

  case 104: /* optUNIQUE: %empty  */
#line 1238 "asn1p_y.y"
        { (yyval.a_int) = 0; }
#line 3140 "asn1p_y.c"
    break;

  case 105: /* optUNIQUE: TOK_UNIQUE  */
#line 1239 "asn1p_y.y"
                     { (yyval.a_int) = 1; }
#line 3146 "asn1p_y.c"
    break;

  case 106: /* FieldSpec: ClassField  */
#line 1243 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_CLASSDEF;
		(yyval.a_expr)->meta_type = AMT_OBJECTCLASS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3158 "asn1p_y.c"
    break;

  case 107: /* FieldSpec: FieldSpec ',' ClassField  */
#line 1250 "asn1p_y.y"
                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3167 "asn1p_y.c"
    break;

  case 108: /* ClassField: TOK_typefieldreference  */
#line 1260 "asn1p_y.y"
                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_NOMARK;
		(yyval.a_expr)->marker.default_value = 0;
	}
#line 3181 "asn1p_y.c"
    break;

  case 109: /* ClassField: TOK_typefieldreference TOK_OPTIONAL  */
#line 1269 "asn1p_y.y"
                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_expr)->marker.default_value = 0;
	}
#line 3195 "asn1p_y.c"
    break;

  case 110: /* ClassField: TOK_typefieldreference TOK_DEFAULT Type  */
#line 1279 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_DEFAULT;
		(yyval.a_expr)->marker.default_value = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_expr)->marker.default_value);
	}
#line 3210 "asn1p_y.c"
    break;

  case 111: /* ClassField: TOK_valuefieldreference Type optUNIQUE optMarker  */
#line 1291 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		(yyval.a_expr)->unique = (yyvsp[-1].a_int);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		asn1p_expr_add((yyval.a_expr), (yyvsp[-2].a_expr));
	}
#line 3224 "asn1p_y.c"
    break;

  case 112: /* ClassField: TOK_valuefieldreference TOK_capitalreference TOK_UNIQUE optMarker  */
#line 1306 "asn1p_y.y"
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
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		(yyval.a_expr)->unique = 1;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		asn1p_expr_add((yyval.a_expr), tref);
	}
#line 3249 "asn1p_y.c"
    break;

  case 113: /* ClassField: TOK_valuefieldreference TOK_capitalreference ManyConstraints optUNIQUE optMarker  */
#line 1331 "asn1p_y.y"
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
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		(yyval.a_expr)->unique = (yyvsp[-1].a_int);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		asn1p_expr_add((yyval.a_expr), tref);
	}
#line 3275 "asn1p_y.c"
    break;

  case 114: /* ClassField: TOK_valuefieldreference FieldName optMarker  */
#line 1354 "asn1p_y.y"
                                                      {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3288 "asn1p_y.c"
    break;

  case 115: /* ClassField: TOK_valuefieldreference DefinedObjectClass optMarker  */
#line 1364 "asn1p_y.y"
                                                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_OFS;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3302 "asn1p_y.c"
    break;

  case 116: /* ClassField: TOK_typefieldreference FieldName optMarker  */
#line 1375 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVSFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3315 "asn1p_y.c"
    break;

  case 117: /* ClassField: TOK_typefieldreference Type optMarker  */
#line 1385 "asn1p_y.y"
                                                {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVSFS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[-1].a_expr));
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3329 "asn1p_y.c"
    break;

  case 118: /* ClassField: TOK_typefieldreference TOK_capitalreference ManyConstraints optMarker  */
#line 1396 "asn1p_y.y"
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
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVSFS;
		asn1p_expr_add((yyval.a_expr), tref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3354 "asn1p_y.c"
    break;

  case 119: /* ClassField: TOK_typefieldreference DefinedObjectClass optMarker  */
#line 1418 "asn1p_y.y"
                                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_OSFS;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3368 "asn1p_y.c"
    break;

  case 120: /* optWithSyntax: %empty  */
#line 1430 "asn1p_y.y"
        { (yyval.a_wsynt) = 0; }
#line 3374 "asn1p_y.c"
    break;

  case 121: /* optWithSyntax: WithSyntax  */
#line 1431 "asn1p_y.y"
                     {
		(yyval.a_wsynt) = (yyvsp[0].a_wsynt);
	}
#line 3382 "asn1p_y.c"
    break;

  case 122: /* $@3: %empty  */
#line 1438 "asn1p_y.y"
                { asn1p_lexer_hack_enable_with_syntax(); }
#line 3388 "asn1p_y.c"
    break;

  case 123: /* WithSyntax: TOK_WITH TOK_SYNTAX '{' $@3 WithSyntaxList '}'  */
#line 1440 "asn1p_y.y"
                    {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
	}
#line 3396 "asn1p_y.c"
    break;

  case 124: /* WithSyntaxList: WithSyntaxToken  */
#line 1446 "asn1p_y.y"
                        {
		(yyval.a_wsynt) = asn1p_wsyntx_new();
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3405 "asn1p_y.c"
    break;

  case 125: /* WithSyntaxList: WithSyntaxList WithSyntaxToken  */
#line 1450 "asn1p_y.y"
                                         {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3414 "asn1p_y.c"
    break;

  case 126: /* WithSyntaxToken: TOK_whitespace  */
#line 1457 "asn1p_y.y"
                       {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_opaque).buf, 0);
		(yyval.a_wchunk)->type = WC_WHITESPACE;
	}
#line 3423 "asn1p_y.c"
    break;

  case 127: /* WithSyntaxToken: TOK_Literal  */
#line 1461 "asn1p_y.y"
                      {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_str), 0);
	}
#line 3431 "asn1p_y.c"
    break;

  case 128: /* WithSyntaxToken: PrimitiveFieldReference  */
#line 1464 "asn1p_y.y"
                                  {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].a_refcomp).name, 0);
		(yyval.a_wchunk)->type = WC_FIELD;
	}
#line 3440 "asn1p_y.c"
    break;

  case 129: /* WithSyntaxToken: '[' WithSyntaxList ']'  */
#line 1468 "asn1p_y.y"
                                 {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromsyntax((yyvsp[-1].a_wsynt));
	}
#line 3448 "asn1p_y.c"
    break;

  case 130: /* ExtensionAndException: "..."  */
#line 1474 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3461 "asn1p_y.c"
    break;

  case 131: /* ExtensionAndException: "..." '!' DefinedValue  */
#line 1482 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3475 "asn1p_y.c"
    break;

  case 132: /* ExtensionAndException: "..." '!' SignedNumber  */
#line 1491 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3489 "asn1p_y.c"
    break;

  case 134: /* TaggedType: optTag UntaggedType  */
#line 1505 "asn1p_y.y"
                        {
        (yyval.a_expr) = (yyvsp[0].a_expr);
        (yyval.a_expr)->tag = (yyvsp[-1].a_prefix).tag;
        (yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
    }
#line 3500 "asn1p_y.c"
    break;

  case 135: /* DefinedUntaggedType: DefinedType optManyConstraints  */
#line 1514 "asn1p_y.y"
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
#line 3524 "asn1p_y.c"
    break;

  case 136: /* UntaggedType: TypeDeclaration optManyConstraints  */
#line 1536 "asn1p_y.y"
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
#line 3548 "asn1p_y.c"
    break;

  case 137: /* MaybeIndirectTaggedType: optTag MaybeIndirectTypeDeclaration optManyConstraints  */
#line 1558 "asn1p_y.y"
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
#line 3575 "asn1p_y.c"
    break;

  case 138: /* NSTD_IndirectMarker: %empty  */
#line 1583 "asn1p_y.y"
        {
		(yyval.a_int) = asn1p_as_pointer ? EM_INDIRECT : 0;
		asn1p_as_pointer = 0;
	}
#line 3584 "asn1p_y.c"
    break;

  case 139: /* MaybeIndirectTypeDeclaration: NSTD_IndirectMarker TypeDeclaration  */
#line 1590 "asn1p_y.y"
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
#line 3605 "asn1p_y.c"
    break;

  case 143: /* ConcreteTypeDeclaration: TOK_CHOICE '{' AlternativeTypeLists '}'  */
#line 1614 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_CHOICE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3616 "asn1p_y.c"
    break;

  case 144: /* ConcreteTypeDeclaration: TOK_SEQUENCE '{' optComponentTypeLists '}'  */
#line 1620 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3627 "asn1p_y.c"
    break;

  case 145: /* ConcreteTypeDeclaration: TOK_SET '{' optComponentTypeLists '}'  */
#line 1626 "asn1p_y.y"
                                                {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3638 "asn1p_y.c"
    break;

  case 146: /* ConcreteTypeDeclaration: TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1632 "asn1p_y.y"
                                                                                                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-4].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		(yyvsp[0].a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_expr)->tag = (yyvsp[-1].a_prefix).tag;
		(yyvsp[0].a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyvsp[0].a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3655 "asn1p_y.c"
    break;

  case 147: /* ConcreteTypeDeclaration: TOK_SET optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1644 "asn1p_y.y"
                                                                                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-4].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		(yyvsp[0].a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_expr)->tag = (yyvsp[-1].a_prefix).tag;
		(yyvsp[0].a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyvsp[0].a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3672 "asn1p_y.c"
    break;

  case 148: /* ConcreteTypeDeclaration: TOK_ANY  */
#line 1656 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = ASN_TYPE_ANY;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3683 "asn1p_y.c"
    break;

  case 149: /* ConcreteTypeDeclaration: TOK_ANY TOK_DEFINED TOK_BY Identifier  */
#line 1662 "asn1p_y.y"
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
#line 3700 "asn1p_y.c"
    break;

  case 150: /* ConcreteTypeDeclaration: TOK_INSTANCE TOK_OF ComplexTypeReference  */
#line 1674 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_INSTANCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3712 "asn1p_y.c"
    break;

  case 151: /* ComplexTypeReference: TOK_typereference  */
#line 1689 "asn1p_y.y"
                          {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		free((yyvsp[0].tv_str));
	}
#line 3725 "asn1p_y.c"
    break;

  case 152: /* ComplexTypeReference: TOK_capitalreference  */
#line 1697 "asn1p_y.y"
                               {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
		checkmem(ret == 0);
	}
#line 3738 "asn1p_y.c"
    break;

  case 153: /* ComplexTypeReference: TOK_typereference '.' TypeRefName  */
#line 1705 "asn1p_y.y"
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
#line 3754 "asn1p_y.c"
    break;

  case 154: /* ComplexTypeReference: TOK_capitalreference '.' TypeRefName  */
#line 1716 "asn1p_y.y"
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
#line 3770 "asn1p_y.c"
    break;

  case 155: /* ComplexTypeReference: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1727 "asn1p_y.y"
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
#line 3794 "asn1p_y.c"
    break;

  case 156: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceElement  */
#line 1749 "asn1p_y.y"
                                    {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 3807 "asn1p_y.c"
    break;

  case 157: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceAmpList '.' ComplexTypeReferenceElement  */
#line 1757 "asn1p_y.y"
                                                                      {
		int ret;
		(yyval.a_ref) = (yyvsp[-2].a_ref);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 3819 "asn1p_y.c"
    break;

  case 159: /* PrimitiveFieldReference: TOK_typefieldreference  */
#line 1770 "asn1p_y.y"
                               {
		(yyval.a_refcomp).lex_type = RLT_AmpUppercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 3828 "asn1p_y.c"
    break;

  case 160: /* PrimitiveFieldReference: TOK_valuefieldreference  */
#line 1775 "asn1p_y.y"
                                  {
		(yyval.a_refcomp).lex_type = RLT_Amplowercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 3837 "asn1p_y.c"
    break;

  case 161: /* FieldName: TOK_typefieldreference  */
#line 1784 "asn1p_y.y"
                               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 3847 "asn1p_y.c"
    break;

  case 162: /* FieldName: FieldName '.' TOK_typefieldreference  */
#line 1789 "asn1p_y.y"
                                               {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 3857 "asn1p_y.c"
    break;

  case 163: /* FieldName: FieldName '.' TOK_valuefieldreference  */
#line 1794 "asn1p_y.y"
                                                {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_Amplowercase);
		free((yyvsp[0].tv_str));
	}
#line 3867 "asn1p_y.c"
    break;

  case 164: /* DefinedObjectClass: TOK_capitalreference  */
#line 1802 "asn1p_y.y"
                             {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
	}
#line 3877 "asn1p_y.c"
    break;

  case 165: /* ValueAssignment: Identifier Type TOK_PPEQ Value  */
#line 1825 "asn1p_y.y"
                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3889 "asn1p_y.c"
    break;

  case 168: /* Value: Identifier ':' Value  */
#line 1837 "asn1p_y.y"
                               {
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CHOICE_IDENTIFIER;
		(yyval.a_value)->value.choice_identifier.identifier = (yyvsp[-2].tv_str);
		(yyval.a_value)->value.choice_identifier.value = (yyvsp[0].a_value);
	}
#line 3902 "asn1p_y.c"
    break;

  case 169: /* $@4: %empty  */
#line 1845 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 3908 "asn1p_y.c"
    break;

  case 170: /* Value: '{' $@4 Opaque  */
#line 1845 "asn1p_y.y"
                                                               {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_UNPARSED;
	}
#line 3918 "asn1p_y.c"
    break;

  case 171: /* SimpleValue: TOK_NULL  */
#line 1853 "asn1p_y.y"
                 {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_NULL;
	}
#line 3928 "asn1p_y.c"
    break;

  case 172: /* SimpleValue: TOK_FALSE  */
#line 1858 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_FALSE;
	}
#line 3938 "asn1p_y.c"
    break;

  case 173: /* SimpleValue: TOK_TRUE  */
#line 1863 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint(1);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TRUE;
	}
#line 3948 "asn1p_y.c"
    break;

  case 179: /* DefinedValue: TOK_typereference '.' Identifier  */
#line 1882 "asn1p_y.y"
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
#line 3967 "asn1p_y.c"
    break;

  case 180: /* DefinedValue: TOK_capitalreference '.' Identifier  */
#line 1896 "asn1p_y.y"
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
#line 3986 "asn1p_y.c"
    break;

  case 181: /* RestrictedCharacterStringValue: TOK_cstring  */
#line 1914 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
	}
#line 3995 "asn1p_y.c"
    break;

  case 182: /* RestrictedCharacterStringValue: TOK_tuple  */
#line 1918 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TUPLE;
	}
#line 4005 "asn1p_y.c"
    break;

  case 183: /* RestrictedCharacterStringValue: TOK_quadruple  */
#line 1923 "asn1p_y.y"
                        {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_QUADRUPLE;
	}
#line 4015 "asn1p_y.c"
    break;

  case 184: /* Opaque: OpaqueFirstToken  */
#line 1931 "asn1p_y.y"
                     {
		(yyval.tv_opaque).len = (yyvsp[0].tv_opaque).len + 1;
		(yyval.tv_opaque).buf = malloc(1 + (yyval.tv_opaque).len + 1);
		checkmem((yyval.tv_opaque).buf);
		(yyval.tv_opaque).buf[0] = '{';
		memcpy((yyval.tv_opaque).buf + 1, (yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len);
		(yyval.tv_opaque).buf[(yyval.tv_opaque).len] = '\0';
		free((yyvsp[0].tv_opaque).buf);
    }
#line 4029 "asn1p_y.c"
    break;

  case 185: /* Opaque: Opaque TOK_opaque  */
#line 1940 "asn1p_y.y"
                            {
		int newsize = (yyvsp[-1].tv_opaque).len + (yyvsp[0].tv_opaque).len;
		char *p = malloc(newsize + 1);
		checkmem(p);
		memcpy(p         , (yyvsp[-1].tv_opaque).buf, (yyvsp[-1].tv_opaque).len);
		memcpy(p + (yyvsp[-1].tv_opaque).len, (yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len);
		p[newsize] = '\0';
		free((yyvsp[-1].tv_opaque).buf);
		free((yyvsp[0].tv_opaque).buf);
		(yyval.tv_opaque).buf = p;
		(yyval.tv_opaque).len = newsize;
	}
#line 4046 "asn1p_y.c"
    break;

  case 187: /* OpaqueFirstToken: Identifier  */
#line 1956 "asn1p_y.y"
                 {
        (yyval.tv_opaque).len = strlen((yyvsp[0].tv_str));
        (yyval.tv_opaque).buf = (yyvsp[0].tv_str);
    }
#line 4055 "asn1p_y.c"
    break;

  case 188: /* BasicTypeId: TOK_BOOLEAN  */
#line 1962 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_BOOLEAN; }
#line 4061 "asn1p_y.c"
    break;

  case 189: /* BasicTypeId: TOK_NULL  */
#line 1963 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_NULL; }
#line 4067 "asn1p_y.c"
    break;

  case 190: /* BasicTypeId: TOK_REAL  */
#line 1964 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_REAL; }
#line 4073 "asn1p_y.c"
    break;

  case 191: /* BasicTypeId: TOK_OCTET TOK_STRING  */
#line 1965 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_OCTET_STRING; }
#line 4079 "asn1p_y.c"
    break;

  case 192: /* BasicTypeId: TOK_OBJECT TOK_IDENTIFIER  */
#line 1966 "asn1p_y.y"
                                    { (yyval.a_type) = ASN_BASIC_OBJECT_IDENTIFIER; }
#line 4085 "asn1p_y.c"
    break;

  case 193: /* BasicTypeId: TOK_RELATIVE_OID  */
#line 1967 "asn1p_y.y"
                           { (yyval.a_type) = ASN_BASIC_RELATIVE_OID; }
#line 4091 "asn1p_y.c"
    break;

  case 194: /* BasicTypeId: TOK_EXTERNAL  */
#line 1968 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_EXTERNAL; }
#line 4097 "asn1p_y.c"
    break;

  case 195: /* BasicTypeId: TOK_EMBEDDED TOK_PDV  */
#line 1969 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_EMBEDDED_PDV; }
#line 4103 "asn1p_y.c"
    break;

  case 196: /* BasicTypeId: TOK_CHARACTER TOK_STRING  */
#line 1970 "asn1p_y.y"
                                   { (yyval.a_type) = ASN_BASIC_CHARACTER_STRING; }
#line 4109 "asn1p_y.c"
    break;

  case 197: /* BasicTypeId: TOK_UTCTime  */
#line 1971 "asn1p_y.y"
                      { (yyval.a_type) = ASN_BASIC_UTCTime; }
#line 4115 "asn1p_y.c"
    break;

  case 198: /* BasicTypeId: TOK_GeneralizedTime  */
#line 1972 "asn1p_y.y"
                              { (yyval.a_type) = ASN_BASIC_GeneralizedTime; }
#line 4121 "asn1p_y.c"
    break;

  case 201: /* BasicTypeId_UniverationCompatible: TOK_INTEGER  */
#line 1981 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_INTEGER; }
#line 4127 "asn1p_y.c"
    break;

  case 202: /* BasicTypeId_UniverationCompatible: TOK_ENUMERATED  */
#line 1982 "asn1p_y.y"
                         { (yyval.a_type) = ASN_BASIC_ENUMERATED; }
#line 4133 "asn1p_y.c"
    break;

  case 203: /* BasicTypeId_UniverationCompatible: TOK_BIT TOK_STRING  */
#line 1983 "asn1p_y.y"
                             { (yyval.a_type) = ASN_BASIC_BIT_STRING; }
#line 4139 "asn1p_y.c"
    break;

  case 204: /* BuiltinType: BasicTypeId  */
#line 1987 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = (yyvsp[0].a_type);
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4150 "asn1p_y.c"
    break;

  case 205: /* BuiltinType: TOK_INTEGER '{' NamedNumberList '}'  */
#line 1993 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_INTEGER;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4160 "asn1p_y.c"
    break;

  case 206: /* BuiltinType: TOK_ENUMERATED '{' Enumerations '}'  */
#line 1998 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_ENUMERATED;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4170 "asn1p_y.c"
    break;

  case 207: /* BuiltinType: TOK_BIT TOK_STRING '{' NamedBitList '}'  */
#line 2003 "asn1p_y.y"
                                              {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4180 "asn1p_y.c"
    break;

  case 208: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' IdentifierList '}'  */
#line 2008 "asn1p_y.y"
                                                     {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4190 "asn1p_y.c"
    break;

  case 209: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' '}'  */
#line 2013 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4201 "asn1p_y.c"
    break;

  case 210: /* BasicString: TOK_BMPString  */
#line 2022 "asn1p_y.y"
                      { (yyval.a_type) = ASN_STRING_BMPString; }
#line 4207 "asn1p_y.c"
    break;

  case 211: /* BasicString: TOK_GeneralString  */
#line 2023 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GeneralString;
		fprintf(stderr, "WARNING: GeneralString is not fully supported\n");
	}
#line 4216 "asn1p_y.c"
    break;

  case 212: /* BasicString: TOK_GraphicString  */
#line 2027 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GraphicString;
		fprintf(stderr, "WARNING: GraphicString is not fully supported\n");
	}
#line 4225 "asn1p_y.c"
    break;

  case 213: /* BasicString: TOK_IA5String  */
#line 2031 "asn1p_y.y"
                        { (yyval.a_type) = ASN_STRING_IA5String; }
#line 4231 "asn1p_y.c"
    break;

  case 214: /* BasicString: TOK_ISO646String  */
#line 2032 "asn1p_y.y"
                           { (yyval.a_type) = ASN_STRING_ISO646String; }
#line 4237 "asn1p_y.c"
    break;

  case 215: /* BasicString: TOK_NumericString  */
#line 2033 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_NumericString; }
#line 4243 "asn1p_y.c"
    break;

  case 216: /* BasicString: TOK_PrintableString  */
#line 2034 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_PrintableString; }
#line 4249 "asn1p_y.c"
    break;

  case 217: /* BasicString: TOK_T61String  */
#line 2035 "asn1p_y.y"
                        {
		(yyval.a_type) = ASN_STRING_T61String;
		fprintf(stderr, "WARNING: T61String is not fully supported\n");
	}
#line 4258 "asn1p_y.c"
    break;

  case 218: /* BasicString: TOK_TeletexString  */
#line 2039 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_TeletexString; }
#line 4264 "asn1p_y.c"
    break;

  case 219: /* BasicString: TOK_UniversalString  */
#line 2040 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_UniversalString; }
#line 4270 "asn1p_y.c"
    break;

  case 220: /* BasicString: TOK_UTF8String  */
#line 2041 "asn1p_y.y"
                         { (yyval.a_type) = ASN_STRING_UTF8String; }
#line 4276 "asn1p_y.c"
    break;

  case 221: /* BasicString: TOK_VideotexString  */
#line 2042 "asn1p_y.y"
                             {
		(yyval.a_type) = ASN_STRING_VideotexString;
		fprintf(stderr, "WARNING: VideotexString is not fully supported\n");
	}
#line 4285 "asn1p_y.c"
    break;

  case 222: /* BasicString: TOK_VisibleString  */
#line 2046 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_VisibleString; }
#line 4291 "asn1p_y.c"
    break;

  case 223: /* BasicString: TOK_ObjectDescriptor  */
#line 2047 "asn1p_y.y"
                               { (yyval.a_type) = ASN_STRING_ObjectDescriptor; }
#line 4297 "asn1p_y.c"
    break;

  case 228: /* optConstraint: %empty  */
#line 2059 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4303 "asn1p_y.c"
    break;

  case 230: /* optManyConstraints: %empty  */
#line 2064 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4309 "asn1p_y.c"
    break;

  case 232: /* optSizeOrConstraint: %empty  */
#line 2069 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4315 "asn1p_y.c"
    break;

  case 234: /* optSizeOrConstraint: SizeConstraint  */
#line 2071 "asn1p_y.y"
                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[0].a_constr), 0);
	}
#line 4323 "asn1p_y.c"
    break;

  case 235: /* Constraint: '(' ConstraintSpec ')'  */
#line 2077 "asn1p_y.y"
                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), 0);
    }
#line 4331 "asn1p_y.c"
    break;

  case 237: /* ManyConstraints: ManyConstraints Constraint  */
#line 2084 "asn1p_y.y"
                                     {
        if((yyvsp[0].a_constr)->type == ACT_CA_SET && (yyvsp[0].a_constr)->el_count == 1) {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr)->elements[0]);
        } else {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr));
        }
	}
#line 4343 "asn1p_y.c"
    break;

  case 241: /* ElementSetSpecs: "..."  */
#line 2098 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 4352 "asn1p_y.c"
    break;

  case 243: /* ElementSetSpecs: ElementSetSpec ',' "..."  */
#line 2103 "asn1p_y.y"
                                      {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
   }
#line 4363 "asn1p_y.c"
    break;

  case 244: /* ElementSetSpecs: ElementSetSpec ',' "..." ',' ElementSetSpec  */
#line 2109 "asn1p_y.y"
                                                         {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
       ct = (yyval.a_constr);
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
   }
#line 4376 "asn1p_y.c"
    break;

  case 246: /* ElementSetSpec: TOK_ALL TOK_EXCEPT Elements  */
#line 2121 "asn1p_y.y"
                                      {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 4384 "asn1p_y.c"
    break;

  case 248: /* Unions: Unions UnionMark Intersections  */
#line 2128 "asn1p_y.y"
                                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4392 "asn1p_y.c"
    break;

  case 250: /* Intersections: Intersections IntersectionMark IntersectionElements  */
#line 2135 "asn1p_y.y"
                                                               {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4400 "asn1p_y.c"
    break;

  case 252: /* IntersectionElements: Elements TOK_EXCEPT Elements  */
#line 2143 "asn1p_y.y"
                                       {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4408 "asn1p_y.c"
    break;

  case 254: /* Elements: '(' ElementSetSpec ')'  */
#line 2150 "asn1p_y.y"
                             {
        int ret;
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_CA_SET;
        ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        checkmem(ret == 0);
    }
#line 4421 "asn1p_y.c"
    break;

  case 255: /* SubtypeElements: SingleValue  */
#line 2161 "asn1p_y.y"
                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = (yyvsp[0].a_value);
	}
#line 4432 "asn1p_y.c"
    break;

  case 256: /* SubtypeElements: ContainedSubtype  */
#line 2167 "asn1p_y.y"
                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_TYPE;
		(yyval.a_constr)->containedSubtype = (yyvsp[0].a_value);
	}
#line 4443 "asn1p_y.c"
    break;

  case 262: /* PermittedAlphabet: TOK_FROM Constraint  */
#line 2183 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_FROM, (yyvsp[0].a_constr), 0);
	}
#line 4451 "asn1p_y.c"
    break;

  case 263: /* SizeConstraint: TOK_SIZE Constraint  */
#line 2188 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_SIZE, (yyvsp[0].a_constr), 0);
	}
#line 4459 "asn1p_y.c"
    break;

  case 264: /* PatternConstraint: TOK_PATTERN TOK_cstring  */
#line 2193 "asn1p_y.y"
                                {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
	}
#line 4469 "asn1p_y.c"
    break;

  case 265: /* PatternConstraint: TOK_PATTERN Identifier  */
#line 2198 "asn1p_y.y"
                                 {
		asn1p_ref_t *ref;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_lowercase);
		(yyval.a_constr)->value = asn1p_value_fromref(ref, 0);
		free((yyvsp[0].tv_str));
	}
#line 4483 "asn1p_y.c"
    break;

  case 266: /* ValueRange: LowerEndValue ConstraintRangeSpec UpperEndValue  */
#line 2210 "asn1p_y.y"
                                                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = (yyvsp[-1].a_ctype);
		(yyval.a_constr)->range_start = (yyvsp[-2].a_value);
		(yyval.a_constr)->range_stop = (yyvsp[0].a_value);
    }
#line 4495 "asn1p_y.c"
    break;

  case 268: /* LowerEndValue: TOK_MIN  */
#line 2220 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(-123);
		(yyval.a_value)->type = ATV_MIN;
    }
#line 4504 "asn1p_y.c"
    break;

  case 270: /* UpperEndValue: TOK_MAX  */
#line 2227 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(321);
		(yyval.a_value)->type = ATV_MAX;
    }
#line 4513 "asn1p_y.c"
    break;

  case 272: /* BitStringValue: TOK_bstring  */
#line 2235 "asn1p_y.y"
                    {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'B');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 4523 "asn1p_y.c"
    break;

  case 273: /* BitStringValue: TOK_hstring  */
#line 2240 "asn1p_y.y"
                      {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'H');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 4533 "asn1p_y.c"
    break;

  case 274: /* ContainedSubtype: TOK_INCLUDES Type  */
#line 2248 "asn1p_y.y"
                      {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 4543 "asn1p_y.c"
    break;

  case 275: /* ContainedSubtype: DefinedUntaggedType  */
#line 2254 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 4553 "asn1p_y.c"
    break;

  case 276: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENT SingleTypeConstraint  */
#line 2266 "asn1p_y.y"
                                                    {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_WCOMP, (yyvsp[0].a_constr), 0);
	}
#line 4561 "asn1p_y.c"
    break;

  case 277: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENTS MultipleTypeConstraints  */
#line 2269 "asn1p_y.y"
                                                          {
        assert((yyvsp[0].a_constr)->type == ACT_CA_CSV);
        (yyvsp[0].a_constr)->type = ACT_CT_WCOMPS;
        (yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 4571 "asn1p_y.c"
    break;

  case 281: /* FullSpecification: '{' TypeConstraints '}'  */
#line 2277 "asn1p_y.y"
                                           { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 4577 "asn1p_y.c"
    break;

  case 282: /* PartialSpecification: '{' "..." ',' TypeConstraints '}'  */
#line 2279 "asn1p_y.y"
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
#line 4594 "asn1p_y.c"
    break;

  case 283: /* TypeConstraints: NamedConstraint  */
#line 2292 "asn1p_y.y"
                    {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        (yyval.a_constr)->type = ACT_CA_CSV;
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
    }
#line 4604 "asn1p_y.c"
    break;

  case 284: /* TypeConstraints: TypeConstraints ',' NamedConstraint  */
#line 2297 "asn1p_y.y"
                                          {
        (yyval.a_constr) = (yyvsp[-2].a_constr);
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
	}
#line 4613 "asn1p_y.c"
    break;

  case 285: /* NamedConstraint: IdentifierAsValue optConstraint optPresenceConstraint  */
#line 2303 "asn1p_y.y"
                                                              {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_EL_VALUE;
        (yyval.a_constr)->value = (yyvsp[-2].a_value);
        if((yyvsp[-1].a_constr)) asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        (yyval.a_constr)->presence = (yyvsp[0].a_pres);
    }
#line 4626 "asn1p_y.c"
    break;

  case 286: /* optPresenceConstraint: %empty  */
#line 2317 "asn1p_y.y"
        { (yyval.a_pres) = ACPRES_DEFAULT; }
#line 4632 "asn1p_y.c"
    break;

  case 287: /* optPresenceConstraint: PresenceConstraint  */
#line 2318 "asn1p_y.y"
                             { (yyval.a_pres) = (yyvsp[0].a_pres); }
#line 4638 "asn1p_y.c"
    break;

  case 288: /* PresenceConstraint: TOK_PRESENT  */
#line 2322 "asn1p_y.y"
                    {
		(yyval.a_pres) = ACPRES_PRESENT;
	}
#line 4646 "asn1p_y.c"
    break;

  case 289: /* PresenceConstraint: TOK_ABSENT  */
#line 2325 "asn1p_y.y"
                     {
		(yyval.a_pres) = ACPRES_ABSENT;
	}
#line 4654 "asn1p_y.c"
    break;

  case 290: /* PresenceConstraint: TOK_OPTIONAL  */
#line 2328 "asn1p_y.y"
                       {
		(yyval.a_pres) = ACPRES_OPTIONAL;
	}
#line 4662 "asn1p_y.c"
    break;

  case 294: /* $@5: %empty  */
#line 2343 "asn1p_y.y"
                { asn1p_lexer_hack_push_opaque_state(); }
#line 4668 "asn1p_y.c"
    break;

  case 295: /* UserDefinedConstraint: TOK_CONSTRAINED TOK_BY '{' $@5 Opaque  */
#line 2343 "asn1p_y.y"
                                                                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTDBY;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->value->type = ATV_UNPARSED;
	}
#line 4681 "asn1p_y.c"
    break;

  case 296: /* ContentsConstraint: TOK_CONTAINING Type  */
#line 2354 "asn1p_y.y"
                            {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[0].a_expr));
		asn1p_expr_free((yyvsp[0].a_expr));
		checkmem((yyval.a_constr)->value);
	}
#line 4694 "asn1p_y.c"
    break;

  case 297: /* ContentsConstraint: TOK_ENCODED TOK_BY Value  */
#line 2362 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 4705 "asn1p_y.c"
    break;

  case 298: /* ContentsConstraint: TOK_CONTAINING Type TOK_ENCODED TOK_BY Value  */
#line 2368 "asn1p_y.y"
                                                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[-3].a_expr));
		asn1p_expr_free((yyvsp[-3].a_expr));
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 4719 "asn1p_y.c"
    break;

  case 299: /* ConstraintRangeSpec: ".."  */
#line 2380 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RANGE; }
#line 4725 "asn1p_y.c"
    break;

  case 300: /* ConstraintRangeSpec: ".." '<'  */
#line 2381 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RLRANGE; }
#line 4731 "asn1p_y.c"
    break;

  case 301: /* ConstraintRangeSpec: '<' ".."  */
#line 2382 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_LLRANGE; }
#line 4737 "asn1p_y.c"
    break;

  case 302: /* ConstraintRangeSpec: '<' ".." '<'  */
#line 2383 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_ULRANGE; }
#line 4743 "asn1p_y.c"
    break;

  case 303: /* TableConstraint: SimpleTableConstraint  */
#line 2386 "asn1p_y.y"
                              {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 4751 "asn1p_y.c"
    break;

  case 304: /* TableConstraint: ComponentRelationConstraint  */
#line 2389 "asn1p_y.y"
                                      {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 4759 "asn1p_y.c"
    break;

  case 305: /* SimpleTableConstraint: '{' TypeRefName '}'  */
#line 2398 "asn1p_y.y"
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
#line 4777 "asn1p_y.c"
    break;

  case 306: /* ComponentRelationConstraint: SimpleTableConstraint '{' AtNotationList '}'  */
#line 2414 "asn1p_y.y"
                                                     {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, (yyvsp[-3].a_constr), (yyvsp[-1].a_constr));
	}
#line 4785 "asn1p_y.c"
    break;

  case 307: /* AtNotationList: AtNotationElement  */
#line 2420 "asn1p_y.y"
                          {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
	}
#line 4796 "asn1p_y.c"
    break;

  case 308: /* AtNotationList: AtNotationList ',' AtNotationElement  */
#line 2426 "asn1p_y.y"
                                               {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem(ct);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 4809 "asn1p_y.c"
    break;

  case 309: /* AtNotationElement: '@' ComponentIdList  */
#line 2440 "asn1p_y.y"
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
#line 4825 "asn1p_y.c"
    break;

  case 310: /* AtNotationElement: '@' '.' ComponentIdList  */
#line 2451 "asn1p_y.y"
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
#line 4842 "asn1p_y.c"
    break;

  case 311: /* ComponentIdList: Identifier  */
#line 2467 "asn1p_y.y"
                   {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 4850 "asn1p_y.c"
    break;

  case 312: /* ComponentIdList: ComponentIdList '.' Identifier  */
#line 2470 "asn1p_y.y"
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
#line 4866 "asn1p_y.c"
    break;

  case 313: /* optMarker: %empty  */
#line 2490 "asn1p_y.y"
        {
		(yyval.a_marker).flags = EM_NOMARK;
		(yyval.a_marker).default_value = 0;
	}
#line 4875 "asn1p_y.c"
    break;

  case 314: /* optMarker: Marker  */
#line 2494 "asn1p_y.y"
                 { (yyval.a_marker) = (yyvsp[0].a_marker); }
#line 4881 "asn1p_y.c"
    break;

  case 315: /* Marker: TOK_OPTIONAL  */
#line 2498 "asn1p_y.y"
                     {
		(yyval.a_marker).flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_marker).default_value = 0;
	}
#line 4890 "asn1p_y.c"
    break;

  case 316: /* Marker: TOK_DEFAULT Value  */
#line 2502 "asn1p_y.y"
                            {
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = (yyvsp[0].a_value);
	}
#line 4899 "asn1p_y.c"
    break;

  case 317: /* IdentifierList: IdentifierElement  */
#line 2509 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 4909 "asn1p_y.c"
    break;

  case 318: /* IdentifierList: IdentifierList ',' IdentifierElement  */
#line 2514 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 4918 "asn1p_y.c"
    break;

  case 319: /* IdentifierElement: Identifier  */
#line 2520 "asn1p_y.y"
               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
    }
#line 4930 "asn1p_y.c"
    break;

  case 320: /* NamedNumberList: NamedNumber  */
#line 2529 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4940 "asn1p_y.c"
    break;

  case 321: /* NamedNumberList: NamedNumberList ',' NamedNumber  */
#line 2534 "asn1p_y.y"
                                          {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4949 "asn1p_y.c"
    break;

  case 322: /* NamedNumber: Identifier '(' SignedNumber ')'  */
#line 2541 "asn1p_y.y"
                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 4962 "asn1p_y.c"
    break;

  case 323: /* NamedNumber: Identifier '(' DefinedValue ')'  */
#line 2549 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 4975 "asn1p_y.c"
    break;

  case 324: /* NamedBitList: NamedBit  */
#line 2559 "asn1p_y.y"
                 {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4985 "asn1p_y.c"
    break;

  case 325: /* NamedBitList: NamedBitList ',' NamedBit  */
#line 2564 "asn1p_y.y"
                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4994 "asn1p_y.c"
    break;

  case 326: /* NamedBit: Identifier '(' "number" ')'  */
#line 2571 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = asn1p_value_fromint((yyvsp[-1].a_int));
	}
#line 5007 "asn1p_y.c"
    break;

  case 327: /* NamedBit: Identifier '(' DefinedValue ')'  */
#line 2579 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5020 "asn1p_y.c"
    break;

  case 328: /* Enumerations: UniverationList  */
#line 2589 "asn1p_y.y"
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
#line 5038 "asn1p_y.c"
    break;

  case 329: /* UniverationList: UniverationElement  */
#line 2604 "asn1p_y.y"
                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5048 "asn1p_y.c"
    break;

  case 330: /* UniverationList: UniverationList ',' UniverationElement  */
#line 2609 "asn1p_y.y"
                                                 {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5057 "asn1p_y.c"
    break;

  case 331: /* UniverationElement: Identifier  */
#line 2616 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
	}
#line 5069 "asn1p_y.c"
    break;

  case 332: /* UniverationElement: Identifier '(' SignedNumber ')'  */
#line 2623 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5082 "asn1p_y.c"
    break;

  case 333: /* UniverationElement: Identifier '(' DefinedValue ')'  */
#line 2631 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5095 "asn1p_y.c"
    break;

  case 334: /* UniverationElement: SignedNumber  */
#line 2639 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 5107 "asn1p_y.c"
    break;

  case 335: /* UniverationElement: "..."  */
#line 2646 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
	}
#line 5120 "asn1p_y.c"
    break;

  case 336: /* SignedNumber: "number"  */
#line 2657 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 5129 "asn1p_y.c"
    break;

  case 337: /* SignedNumber: "negative number"  */
#line 2661 "asn1p_y.y"
                              {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 5138 "asn1p_y.c"
    break;

  case 338: /* RealValue: TOK_realnumber  */
#line 2668 "asn1p_y.y"
                       {
		(yyval.a_value) = asn1p_value_fromdouble((yyvsp[0].a_dbl));
		checkmem((yyval.a_value));
	}
#line 5147 "asn1p_y.c"
    break;

  case 339: /* optTag: %empty  */
#line 2699 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 5153 "asn1p_y.c"
    break;

  case 340: /* optTag: Tag optJerInstructions  */
#line 2700 "asn1p_y.y"
                             {
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).tag = (yyvsp[-1].a_tag);
    }
#line 5162 "asn1p_y.c"
    break;

  case 341: /* optTag: TOK_jer_base64 optTag  */
#line 2704 "asn1p_y.y"
                            {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 5172 "asn1p_y.c"
    break;

  case 342: /* optTag: TOK_jer_instruction optTag  */
#line 2709 "asn1p_y.y"
                                 {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 5182 "asn1p_y.c"
    break;

  case 343: /* optJerInstructions: %empty  */
#line 2717 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 5188 "asn1p_y.c"
    break;

  case 344: /* optJerInstructions: TOK_jer_base64 optJerInstructions  */
#line 2718 "asn1p_y.y"
                                        {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 5198 "asn1p_y.c"
    break;

  case 345: /* optJerInstructions: TOK_jer_instruction optJerInstructions  */
#line 2723 "asn1p_y.y"
                                             {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 5208 "asn1p_y.c"
    break;

  case 346: /* Tag: TagTypeValue TagPlicit  */
#line 2731 "asn1p_y.y"
                               {
		(yyval.a_tag) = (yyvsp[-1].a_tag);
		(yyval.a_tag).tag_mode = (yyvsp[0].a_tag).tag_mode;
	}
#line 5217 "asn1p_y.c"
    break;

  case 347: /* TagTypeValue: '[' TagClass "number" ']'  */
#line 2738 "asn1p_y.y"
                                    {
		(yyval.a_tag) = (yyvsp[-2].a_tag);
		(yyval.a_tag).tag_value = (yyvsp[-1].a_int);
	}
#line 5226 "asn1p_y.c"
    break;

  case 348: /* TagClass: %empty  */
#line 2744 "asn1p_y.y"
        { (yyval.a_tag).tag_class = TC_CONTEXT_SPECIFIC; }
#line 5232 "asn1p_y.c"
    break;

  case 349: /* TagClass: TOK_UNIVERSAL  */
#line 2745 "asn1p_y.y"
                        { (yyval.a_tag).tag_class = TC_UNIVERSAL; }
#line 5238 "asn1p_y.c"
    break;

  case 350: /* TagClass: TOK_APPLICATION  */
#line 2746 "asn1p_y.y"
                          { (yyval.a_tag).tag_class = TC_APPLICATION; }
#line 5244 "asn1p_y.c"
    break;

  case 351: /* TagClass: TOK_PRIVATE  */
#line 2747 "asn1p_y.y"
                      { (yyval.a_tag).tag_class = TC_PRIVATE; }
#line 5250 "asn1p_y.c"
    break;

  case 352: /* TagPlicit: %empty  */
#line 2751 "asn1p_y.y"
        { (yyval.a_tag).tag_mode = TM_DEFAULT; }
#line 5256 "asn1p_y.c"
    break;

  case 353: /* TagPlicit: TOK_IMPLICIT  */
#line 2752 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_IMPLICIT; }
#line 5262 "asn1p_y.c"
    break;

  case 354: /* TagPlicit: TOK_EXPLICIT  */
#line 2753 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_EXPLICIT; }
#line 5268 "asn1p_y.c"
    break;

  case 355: /* TypeRefName: TOK_typereference  */
#line 2757 "asn1p_y.y"
                          {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5277 "asn1p_y.c"
    break;

  case 356: /* TypeRefName: TOK_capitalreference  */
#line 2761 "asn1p_y.y"
                               {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5286 "asn1p_y.c"
    break;

  case 357: /* optIdentifier: %empty  */
#line 2769 "asn1p_y.y"
        { (yyval.tv_str) = 0; }
#line 5292 "asn1p_y.c"
    break;

  case 358: /* optIdentifier: Identifier  */
#line 2770 "asn1p_y.y"
                     {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5300 "asn1p_y.c"
    break;

  case 359: /* Identifier: "identifier"  */
#line 2776 "asn1p_y.y"
                       {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5309 "asn1p_y.c"
    break;

  case 360: /* IdentifierAsReference: Identifier  */
#line 2783 "asn1p_y.y"
               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_lowercase);
		free((yyvsp[0].tv_str));
    }
#line 5319 "asn1p_y.c"
    break;

  case 361: /* IdentifierAsValue: IdentifierAsReference  */
#line 2790 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[0].a_ref), 0);
    }
#line 5327 "asn1p_y.c"
    break;


#line 5331 "asn1p_y.c"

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

#line 2794 "asn1p_y.y"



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

static int
yyerror(void **param, const char *msg) {
	(void)param;
	return asn1p_report(msg);
}

static int
asn1p_report(const char *msg) {
	extern char *asn1p_text;
	fprintf(stderr,
		"ASN.1 grammar parse error "
		"near %s:%d (token \"%s\"): %s\n",
		ASN_FILENAME, yylineno, asn1p_text, msg);
	return -1;
}

